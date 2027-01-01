// WholeCity.cpp : the near models of a whole island, instead of those of one sector after the other. Each sector of the
// level has everything that is seen from it, with simple models from about 150 m on, and all of it is exchanged when
// the camera goes to the next one: houses change while one drives past. The PS2 has no memory for anything else; all
// near models of an island are 8 to 19 MB with their textures. So they are collected once from the sectors and
// cWorldStream::Render draws them wherever the camera is (SETTING_WHOLECITY). The streaming goes on as before: the game
// depends on it, and the places inside buildings are drawn as in the original.
// Resources and instances have the same number in all sectors. A model is a near one if the sector it stands in has it;
// the simple ones are not in that sector, and have their own numbers when they stand for a whole block. The few that
// have nothing near in their place (other islands, hills) are drawn from the sectors that have them, as in the
// original.
#include "worldstream.h"
#include "camera.h"
#include "clock.h"
#include "zones.h"
#include "settings.h"
#include "animblend.h"
#include "wholecity.h"
#include "draw.h"
#include "../rw/DiscObjects.h"
#include "../skel/skel.h"
#include <stdio.h>
#include <vector>
#include <algorithm>
#include <unordered_map>

void DestroyNativeResource(void *allocation); // WorldModels.cpp

enum { MODEL_BYTES = 32 * 1024 * 1024, ON_DISC = sizeof(base::sChunkHeader), INSTANCE_SIZE = 0x50 };
// in our own data: the addresses in the textures have 32 bits (cDiscObjects::Address)
static uint8 gModelData[MODEL_BYTES] __attribute__((aligned(64)));
static uint32 gModelsEnd;

// what the disc has
struct sDiscResource {
	uint32 id, data;
};
struct sDiscSector {
	uint32 resources, numResources, passes[WORLDSTREAM_NUM_PASSES + 1], numSwaps, swaps;
};

// one of these must be so for the model to be there: the type and the state of a sBuildingSwap
struct sCondition {
	int32 instance;
	uint8 type, state;
	bool hides; // of the level: the instance is hidden if it is not so
};
// drawn while the camera is in one of these sectors (y << 8 | x)
struct sSeenFrom {
	int32 instance;
	std::vector<uint16> sectors;
};
static struct sWholeCity {
	const sLevelData *level; // of which it was made
	std::vector<sResource> resources; // by number, those of the level that are not here are nil
	std::vector<sInstance> instances; // by pass, then by number
	std::vector<RslV4> bounds;
	std::vector<sCondition> conditions; // by instance
	std::vector<sSeenFrom> seenFrom;
	int32 passes[WORLDSTREAM_NUM_PASSES + 1];
	bool good;
} gCity;
static std::vector<sResource> gLevelResources; // as the level itself has them, before a sector is there

static float
Bound(const sInstance &instance, int32 i) // centre and radius
{
	return HalfToFloat(instance.bound[i]);
}

struct sCityFile {
	FILE *file;
	sCityFile() : file(nil) {}
	~sCityFile()
	{
		if (file)
			fclose(file);
	}
	bool Read(uint32 position, void *to, uint32 size)
	{
		return size == 0 || (fseek(file, position, SEEK_SET) == 0 && fread(to, 1, size, file) == size);
	}
	template<class T> bool Array(uint32 position, std::vector<T> *to, uint32 num)
	{
		to->resize(num);
		return num == 0 || Read(position, &(*to)[0], num * sizeof(T));
	}
};

static uint8 *
TakeModelMemory(uint32 size)
{
	size = (size + 63) & ~63;
	if (size > MODEL_BYTES - gModelsEnd)
		return nil;
	uint8 *p = gModelData + gModelsEnd;
	gModelsEnd += size;
	return p;
}

static uint32
SizeOfPixels(uint32 flags) // as in GetTexture (WorldModels.cpp)
{
	const uint32 depth = flags >> 12 & 63, first = (depth << ((flags & 63) + (flags >> 6 & 63))) >> 3;
	uint32 size = depth == 8 ? 1024 : 64;
	for (uint32 i = 0; i < Max(flags >> 20 & 15, 1u); i++)
		size += first >> 2 * i;
	return size;
}

// from, base: where it is in the file, and what its addresses count from
static void *
ReadModel(sCityFile &file, uint32 from)
{
	uint16 head[2];
	if (!file.Read(from, head, 4))
		return nil;
	std::vector<sModelStrip> strips;
	if (!file.Array(from + 4, &strips, head[0]))
		return nil;
	uint32 size = 4 + head[1];
	for (uint32 i = 0; i < strips.size(); i++)
		size += strips[i].GetSize();
	uint8 *to = size < MODEL_BYTES ? TakeModelMemory(size) : nil;
	return to && file.Read(from, to, size) ? to : nil;
}

static void *
ReadTexture(sCityFile &file, uint32 from, uint32 base)
{
	uint32 texture[2]; // C_Texture: data, flags
	if (!file.Read(from, texture, sizeof(texture)))
		return nil;
	const uint32 size = SizeOfPixels(texture[1]);
	uint8 *to = size < MODEL_BYTES ? TakeModelMemory(64 + size) : nil;
	if (to == nil || !file.Read(base + texture[0], to + 64, size))
		return nil;
	texture[0] = cDiscObjects::Address(to + 64);
	memcpy(to, texture, sizeof(texture));
	return to;
}

// where a resource stands in the file
struct sPlaceInFile {
	uint32 from, base;
};
typedef std::unordered_map<uint32, sPlaceInFile> tPlaces;

static bool
ReadPlaces(sCityFile &file, tPlaces *places, uint32 base, uint32 table, uint32 num)
{
	std::vector<sDiscResource> resources;
	if (!file.Array(base + table, &resources, num))
		return false;
	for (uint32 i = 0; i < num; i++) {
		const sPlaceInFile place = { base + resources[i].data, base };
		places->insert(std::make_pair(resources[i].id & 0xFFFF, place));
	}
	return true;
}

static bool
IsSwapOn(uint8 type, uint8 state) // as in cWorldStream::QueueBuildingSwaps
{
	if (type == SWAP_BY_TIME_ALWAYS)
		return true;
	if (type & SWAP_BY_TIME)
		return CClock::GetIsTimeInRange(state, type & 0x7F);
	return cWorldStream::Instance()->m_swapStates[type] == state;
}

static CVector
MiddleOfSector(int32 x, int32 y) // as GetSectorPosition of WorldStream.cpp, without the height
{
	return CVector((x + 0.5f - (y & 1) * 0.5f) * 100.0f + -2000.0f, (y + 0.5f) * 86.6f + -2000.0f, 0.0f);
}

struct sFound {
	int32 pass;
	sInstance instance;
	std::vector<sCondition> conditions;
	std::vector<uint16> sectors; // not empty: only seen from these
	bool operator<(const sFound &o) const
	{
		if (pass != o.pass)
			return pass < o.pass;
		if (instance.GetId() != o.instance.GetId())
			return instance.GetId() < o.instance.GetId();
		return instance.resource < o.instance.resource;
	}
};

static int32
SectorAt(sLevelData *level, float x, float y) // the nearest one: y << 8 | x
{
	float nearest = 1.0e10f;
	int32 sector = -1;
	for (int32 j = 0; j < WORLDSTREAM_SECTORS_Y; j++) {
		const sSectorRow &row = level->rows[j];
		for (int32 k = 0, num = level->rows[j + 1].sectors - row.sectors; k < num; k++) {
			const CVector middle = MiddleOfSector(row.start + k, j);
			const float distance = SQR(middle.x - x) + SQR(middle.y - y);
			if (row.sectors[k].fileSize != 0 && distance < nearest) {
				nearest = distance;
				sector = j << 8 | (row.start + k);
			}
		}
	}
	return sector;
}

// what sectors have that it does not stand in, by number of the instance
struct sElsewhere {
	sFound found;
	bool inSector; // the sector has the model, it is not one that is always there
};
typedef std::unordered_map<uint32, sElsewhere> tElsewhere;

// The instances that stand in this sector. places: the resources of all sectors
static bool
ReadSector(sCityFile &file, sLevelData *level, int32 x, int32 y, tPlaces *places,
	std::unordered_map<uint32, int32> *homes, std::vector<sFound> *found, tElsewhere *elsewhere)
{
	const base::sChunkHeader *header = level->GetSector(x, y);
	if (header == nil || header->fileSize == 0)
		return true;
	const uint32 base = header->globalTab - ON_DISC; // the header is in the level
	sDiscSector sector;
	if (!file.Read(header->globalTab, &sector, sizeof(sector)))
		return false;
	tPlaces here;
	if (!ReadPlaces(file, &here, base, sector.resources, sector.numResources & 0xFFFF))
		return false;
	std::vector<sBuildingSwap> swaps;
	if (!file.Array(base + sector.swaps, &swaps, sector.numSwaps & 0xFFFF))
		return false;
	std::unordered_map<uint32, std::vector<sCondition> > conditions; // of the resources that a swap brings
	for (const sBuildingSwap &swap : swaps) {
		const base::sChunkHeader *extra = &level->rows[0].sectors[swap.id];
		const uint32 extraBase = extra->globalTab - ON_DISC;
		uint32 table[2];
		tPlaces brought;
		if (!file.Read(extra->globalTab, table, sizeof(table)) ||
			!ReadPlaces(file, &brought, extraBase, table[0], table[1] & 0xFFFF))
			return false;
		for (const auto &b : brought) {
			const sCondition condition = { 0, swap.type, swap.state, false };
			conditions[b.first].push_back(condition);
			places->insert(b);
		}
	}
	places->insert(here.begin(), here.end());
	const uint32 num = (sector.passes[WORLDSTREAM_NUM_PASSES] - sector.passes[0]) / INSTANCE_SIZE;
	std::vector<uint8> all;
	if (!file.Array(base + sector.passes[0], &all, num * INSTANCE_SIZE))
		return false;
	const CVector middle = MiddleOfSector(x, y);
	for (uint32 i = 0, pass = 0; i < num; i++) {
		while (sector.passes[0] + i * INSTANCE_SIZE >= sector.passes[pass + 1])
			pass++;
		const uint8 *disc = &all[i * INSTANCE_SIZE];
		sFound f;
		memset((void *)&f.instance, 0, sizeof(f.instance));
		memcpy((void *)&f.instance, disc, 12); // number, resource, bound
		memcpy(f.instance.ownMatrix, disc + 16, 64);
		std::unordered_map<uint32, int32>::const_iterator home = homes->find(f.instance.GetId());
		if (home == homes->end())
			home = homes
					   ->insert(std::make_pair(
						   (uint32)f.instance.GetId(), SectorAt(level, Bound(f.instance, 0), Bound(f.instance, 1))))
					   .first;
		const uint32 id = f.instance.resource;
		f.pass = pass;
		f.instance.hidden = false;
		f.instance.matrix = nil;
		f.instance.ownMatrix[12] += middle.x;
		f.instance.ownMatrix[13] += middle.y;
		if (home->second != (y << 8 | x)) {
			sElsewhere &e = (*elsewhere)[f.instance.GetId()];
			if (e.found.sectors.empty()) {
				f.sectors.push_back(y << 8 | x);
				e.found = f;
				e.inSector = here.find(id) != here.end();
			} else if (e.found.sectors.back() != (y << 8 | x))
				e.found.sectors.push_back(y << 8 | x);
			continue;
		}
		if (here.find(id) == here.end() && gLevelResources[id].data == nil) {
			if (conditions.find(id) == conditions.end())
				continue; // only seen from other sectors: a simple one
			f.conditions = conditions[id];
		}
		found->push_back(f);
	}
	return true;
}

// Those that have nothing near in their place
static void
AddFromElsewhere(const tElsewhere &elsewhere, std::vector<sFound> *found)
{
	std::vector<bool> isThere(0x8000);
	const uint32 num = found->size();
	for (uint32 i = 0; i < num; i++)
		isThere[(*found)[i].instance.GetId()] = true;
	for (const auto &e : elsewhere) {
		const sInstance &instance = e.second.found.instance;
		if (isThere[e.first])
			continue;
		const float radius = Bound(instance, 3), around = Max(radius * 0.8f, 15.0f);
		bool replaced = false;
		for (uint32 i = 0; i < num && !replaced; i++) {
			const sInstance &near = (*found)[i].instance;
			replaced = Bound(near, 3) > 2.0f &&
				SQR(Bound(near, 0) - Bound(instance, 0)) + SQR(Bound(near, 1) - Bound(instance, 1)) < SQR(around);
		}
		if (!replaced || (e.second.inSector && radius > 130.0f))
			found->push_back(e.second.found);
	}
}

static void
FreeCity()
{
	for (sResource &r : gCity.resources)
		if (r.allocation) {
			DestroyNativeResource(r.allocation);
			free(r.allocation);
		}
	gCity = sWholeCity();
	gModelsEnd = 0;
}

static bool
MakeCity(cWorldStream *stream)
{
	sLevelData *level = stream->m_level;
	const char *const images[] = { "\\MODELS\\INDUST.IMG;1", "\\MODELS\\COMMER.IMG;1", "\\MODELS\\SUBURB.IMG;1" };
	const char *path = DiscPath(images[stream->m_currentLevel - LEVEL_INDUSTRIAL]);
	sCityFile file;
	if (path == nil || (file.file = fopen(path, "rb")) == nil)
		return false;
	std::vector<sFound> found;
	tPlaces places;
	tElsewhere elsewhere;
	std::unordered_map<uint32, int32> homes; // by number of the instance
	for (int32 y = 0; y < WORLDSTREAM_SECTORS_Y; y++)
		for (int32 k = 0, num = level->rows[y + 1].sectors - level->rows[y].sectors; k < num; k++) {
			if (!ReadSector(file, level, level->rows[y].start + k, y, &places, &homes, &found, &elsewhere))
				return false;
		}
	AddFromElsewhere(elsewhere, &found);
	std::sort(found.begin(), found.end());

	gCity.resources.resize(level->numResources);
	auto read = [&](uint32 id, bool texture) -> void * {
		sResource &r = gCity.resources[id];
		if (r.data)
			return r.data;
		r.data = gLevelResources[id].data;
		tPlaces::const_iterator at = places.find(id);
		if (r.data == nil && at != places.end())
			r.data = texture ? ReadTexture(file, at->second.from, at->second.base) : ReadModel(file, at->second.from);
		return r.data;
	};
	int32 pass = 0;
	for (const sFound &f : found) {
		while (pass <= f.pass)
			gCity.passes[pass++] = gCity.instances.size();
		const sModelData *model = (const sModelData *)read(f.instance.resource, false);
		if (model == nil)
			continue;
		for (int32 i = 0; i < model->numStrips; i++)
			if (model->strips[i].texture != 0xFFFF && !read(model->strips[i].texture, true))
				return false;
		const int32 number = gCity.instances.size();
		for (sCondition c : f.conditions) {
			c.instance = number;
			gCity.conditions.push_back(c);
		}
		if (!f.sectors.empty()) {
			const sSeenFrom seen = { number, f.sectors };
			gCity.seenFrom.push_back(seen);
		}
		for (int32 i = 0; i < level->numSwaps; i++)
			if (level->swaps[i].id == f.instance.GetId()) {
				const sCondition c = { number, level->swaps[i].type, level->swaps[i].state, true };
				gCity.conditions.push_back(c);
			}
		gCity.instances.push_back(f.instance);
		RslV4 bound;
		bound.x = Bound(f.instance, 0);
		bound.y = Bound(f.instance, 1);
		bound.z = Bound(f.instance, 2);
		bound.w = Bound(f.instance, 3);
		gCity.bounds.push_back(bound);
	}
	while (pass <= WORLDSTREAM_NUM_PASSES)
		gCity.passes[pass++] = gCity.instances.size();
	return true;
}

void
WholeCityLevel(cWorldStream *stream) // a level was loaded
{
	FreeCity();
	gLevelResources.assign(stream->m_level->resources, stream->m_level->resources + stream->m_level->numResources);
}

bool
IsWholeCityDrawn(cWorldStream *stream)
{
	if (!GetSetting(SETTING_WHOLECITY) || stream->m_level == nil || stream->m_interior ||
		stream->m_currentLevel < LEVEL_INDUSTRIAL || stream->m_currentLevel > LEVEL_SUBURBAN)
		return false;
	if (gCity.level != stream->m_level || gCity.instances.empty()) {
		if (gCity.level == stream->m_level)
			return false; // it could not be made
		const uint64 from = StopClock();
		gCity.good = MakeCity(stream);
		if (!gCity.good)
			FreeCity();
		gCity.level = stream->m_level;
		PlatformLog("whole city: %u models at their places, %u KB, %.0f ms\n", (uint32)gCity.instances.size(),
			gModelsEnd / 1024, (StopClock() - from) / 1000.0);
	}
	return !gCity.instances.empty();
}

// What the time and the game have changed
void
UpdateWholeCity(cWorldStream *stream)
{
	for (uint32 i = 0; i < gCity.conditions.size();) {
		const int32 number = gCity.conditions[i].instance;
		bool any = false, needed = false, hidden = false;
		for (; i < gCity.conditions.size() && gCity.conditions[i].instance == number; i++) {
			const sCondition &c = gCity.conditions[i];
			if (c.hides) // as in cWorldStream::SwapToStreamedSector
				hidden = c.type == SWAP_BY_TIME_ALWAYS || !IsSwapOn(c.type, c.state);
			else {
				needed = true;
				any |= IsSwapOn(c.type, c.state);
			}
		}
		gCity.instances[number].hidden = hidden || (needed && !any);
	}
	const uint16 sector = stream->m_currentY << 8 | stream->m_currentX;
	for (const sSeenFrom &seen : gCity.seenFrom)
		gCity.instances[seen.instance].hidden =
			std::find(seen.sectors.begin(), seen.sectors.end(), sector) == seen.sectors.end();
	for (int32 pass = 0; pass < WORLDSTREAM_NUM_PASSES; pass++)
		for (int32 i = gCity.passes[pass];
			i < gCity.passes[pass + 1] && gCity.instances[i].GetId() < WORLDSTREAM_NUM_ANIMATED; i++) {
			sInstance &instance = gCity.instances[i];
			const sAnimatedMatrix &anim = stream->m_animated[instance.GetId()];
			if (!anim.changed)
				continue;
			// as in cWorldStream::Render
			CMatrix matrix(anim.original);
			matrix.GetPosition() = anim.original * CVector(stream->m_level->animatedCentres[instance.GetId()]);
			matrix.GetRight() *= anim.scale.x;
			matrix.GetForward() *= anim.scale.y;
			matrix.GetUp() *= anim.scale.z;
			matrix.rw = matrix.fw = matrix.uw = 0.0f;
			matrix.pw = 1.0f;
			memcpy(instance.ownMatrix, (const void *)&matrix, 64);
			const CVector centre = anim.original * CVector(anim.centre);
			gCity.bounds[i].x = centre.x;
			gCity.bounds[i].y = centre.y;
			gCity.bounds[i].z = centre.z;
			gCity.bounds[i].w = anim.sphere.w;
		}
}

sResource *
SetWholeCityResources(cWorldStream *stream, sResource *old)
{
	sResource *before = stream->m_level->resources;
	stream->m_level->resources = old ? old : &gCity.resources[0];
	return before;
}

bool
IsOfWholeCity(const sResource *resource)
{
	return !gCity.resources.empty() && resource >= &gCity.resources[0] &&
		resource < &gCity.resources[0] + gCity.resources.size();
}

// Small things are left out where they would be a few pixels
static bool
IsLargeEnough(const RslV4 &bound)
{
	const float far = Max(bound.w * 250.0f, 300.0f) * TheCamera.LODDistMultiplier;
	return (CVector(bound.x, bound.y, bound.z) - TheCamera.GetPosition()).MagnitudeSqr() < SQR(far + bound.w);
}

sInstance *
NextOfWholeCity(int32 pass, int32 *i, RslV4 *bound)
{
	int32 k = *i < 0 ? gCity.passes[pass] : *i;
	for (; k < gCity.passes[pass + 1]; k++) {
		const RslV4 &b = gCity.bounds[k];
		if (!gCity.instances[k].hidden && IsLargeEnough(b) && TheCamera.IsSphereVisible(CVector(b.x, b.y, b.z), b.w)) {
			*i = k + 1;
			*bound = b;
			return &gCity.instances[k];
		}
	}
	return nil;
}
