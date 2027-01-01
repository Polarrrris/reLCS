// WorldModels.cpp : the models and textures of the level, native objects made from the resources in the stream buffer.
// Replaces RenderModel and RenderInstance of game/WorldStream.cpp; the choice of what is drawn, the passes and the
// order stay there. The original records a display list when a resource is drawn first and keeps it in the main heap
// until the resource leaves (sResource::allocation). That block stays, with the size of the original, because the free
// space of the heap decides what is loaded and thrown out; it holds the native object
#include "rsllib.h"
#include "matrix.h"
#include "camera.h"
#include "draw.h"
#include "worldstream.h"
#include "wholecity.h"
#include "singleton.h"
#include "animblend.h"
#include "native.h"
#include "../rw/mesh.h"
#include "replay.h"
#include "../skel/skel.h"
#include "../extras/settings.h"
#include <vector>
#include <algorithm>
#include <unordered_map>

void ScaleV4(RslV4 *v, float f);
void SetTextureScale(float u, float v); // WorldStream.cpp
bool IsMipmapBiasNew();   // Display.cpp

// Neighbouring sectors have many models and textures in common, and the game makes all of them again when the sector
// changes, in one tick. So the native objects are found by what they are made of, stay for a while when nobody uses
// them, and those of a sector that waits in its buffer are made before their time. Nothing here points to the data of
// the game
struct sKeptObject {
	uint64 hash;
	RslRaster *raster; // one of the two
	RslGeometry *geometry;
	int32 refs;
	uint32 bytes, tick; // tick: when it was made or let go
};
static std::unordered_map<uint64, sKeptObject> gKeptObjects; // the places of the elements do not change
static const uint32 MAX_UNUSED = 24 * 1024 * 1024;
static uint32 gUnused, gTick; // gUnused: bytes of those without refs

static uint64
Hash(uint64 h, const void *data, uint32 size)
{
	const uint8 *p = (const uint8 *)data;
	for (; size >= 8; size -= 8, p += 8) {
		uint64 word;
		memcpy(&word, p, 8);
		h = (h ^ word) * 0x9E3779B97F4A7C15ull;
		h ^= h >> 32;
	}
	uint64 word = size;
	for (; size > 0; size--)
		word = word << 8 | *p++;
	h = (h ^ word) * 0x9E3779B97F4A7C15ull;
	return h ^ h >> 29;
}

static void
DropUnused()
{
	while (gUnused > MAX_UNUSED) {
		sKeptObject *oldest = nil;
		for (std::unordered_map<uint64, sKeptObject>::iterator it = gKeptObjects.begin(); it != gKeptObjects.end();
			++it)
			if (it->second.refs == 0 && gTick - it->second.tick > 4 &&
				(oldest == nil ||
					gTick - it->second.tick > gTick - oldest->tick)) // not what a kept draw may still need
				oldest = &it->second;
		if (oldest == nil)
			return;
		if (oldest->raster)
			LaterDestroyTexture(oldest->raster);
		if (oldest->geometry)
			oldest->geometry->destroy();
		gUnused -= oldest->bytes;
		gKeptObjects.erase(oldest->hash);
	}
}

struct sNativeBlock {  // at the start of sResource::allocation
	union {
		RslRaster *raster;
		RslGeometry *geometry; // a part for each strip
	};
	sKeptObject *object;
	float mipmapFactor; // as it was when the original records the list
};

static sNativeBlock *
MakeBlock(sResource *resource, uint32 size)
{
	cWorldStream *stream = cWorldStream::Instance();
	if (IsOfWholeCity(resource)) // nothing that the original has: not from the memory of the game
		return (sNativeBlock *)(resource->allocation = calloc(1, sizeof(sNativeBlock)));
	if (size < sizeof(sNativeBlock)) // 64 bits: a model without strips has 16 bytes in the original
		size = sizeof(sNativeBlock);
	sNativeBlock *block = (sNativeBlock *)cMainMemoryManager::Instance()->Allocate(size);
	memset(block, 0, sizeof(*block));
	resource->allocation = block;
	stream->m_memoryUsed += cMainMemoryManager::Instance()->GetBlockSize(block);
	return block;
}

void
DestroyNativeResource(void *allocation) // before the block is freed
{
	sNativeBlock *block = (sNativeBlock *)allocation;
	CityTexturesGone();
	if (block->object && --block->object->refs == 0) {
		block->object->tick = gTick;
		gUnused += block->object->bytes;
		DropUnused();
	}
}

// The strips repeat vertices, those of the same strip as well (a batch of the VU1 starts with the last two of the one
// before), and are tied together with triangles without area. The card would work out all of them
static void
JoinVertices(std::vector<gfx::PlainVertex> *vertices, std::vector<uint16> *indices, std::vector<gfx::Part> *parts)
{
	const uint32 num = vertices->size();
	uint32 size = 1;
	while (size < num * 2)
		size *= 2;
	std::vector<int32> table(size, -1);
	std::vector<uint16> to(num), left;
	std::vector<gfx::PlainVertex> all;
	all.reserve(num);
	left.reserve(indices->size());
	for (uint32 i = 0; i < num; i++) {
		uint32 words[sizeof(gfx::PlainVertex) / 4], h = 0;
		memcpy(words, &(*vertices)[i], sizeof(words));
		for (uint32 k = 0; k < sizeof(words) / 4; k++)
			h = (h ^ words[k]) * 0x9E3779B1, h ^= h >> 15;
		uint32 at = h & (size - 1);
		while (table[at] >= 0 && memcmp(&all[table[at]], words, sizeof(words)) != 0)
			at = (at + 1) & (size - 1);
		if (table[at] < 0) {
			table[at] = all.size();
			all.push_back((*vertices)[i]);
		}
		to[i] = table[at];
	}
	std::vector<uint32> order(parts->size()); // the parts do not lie in their own order
	for (uint32 i = 0; i < order.size(); i++)
		order[i] = i;
	std::stable_sort(order.begin(), order.end(),
		[&](uint32 a, uint32 b) { return (*parts)[a].firstIndex < (*parts)[b].firstIndex; });
	for (uint32 n = 0; n < order.size(); n++) {
		gfx::Part &part = (*parts)[order[n]];
		const uint32 first = left.size();
		for (uint32 k = part.firstIndex; k < part.firstIndex + part.numIndices; k += 3) {
			const uint16 a = to[(*indices)[k]], b = to[(*indices)[k + 1]], c = to[(*indices)[k + 2]];
			const int16 *p = all[a].v.position, *q = all[b].v.position, *r = all[c].v.position;
			if (memcmp(p, q, 6) == 0 || memcmp(q, r, 6) == 0 || memcmp(p, r, 6) == 0)
				continue;
			left.push_back(a);
			left.push_back(b);
			left.push_back(c);
		}
		part.firstIndex = first;
		part.numIndices = left.size() - first;
	}
	vertices->swap(all);
	indices->swap(left);
}

void CityKeepModel(
	gfx::Mesh *mesh, std::vector<gfx::PlainVertex> &vertices, std::vector<uint16> &indices); // CityPages.cpp

static RslGeometry *
NativeModel(const sModelData *model)
{
	RslGeometry *geometry = RslGeometry::create(0, 0, RslGeometry::NATIVE);
	const sModelStrip *strip = model->strips;
	const uint8 *data = (const uint8 *)strip + model->stripsSize;
	const int32 num = model->numStrips;
	gfx::MeshData all;
	std::vector<gfx::MeshData> strips(num);
	std::vector<gfx::Part> parts(num);
	std::vector<uint32> firstVertex(num), group(num);
	std::vector<int32> order(num);
	for (int32 i = 0; i < num; data += strip[i].GetSize(), i++) {
		order[i] = i;
		if (!gfx::DecodeStrip(data, strip[i].GetSize(), &strips[i])) {
			DebugPrintf("BAD STRIP IN THE WORLD: %i of %i\n", i, num);
			strips[i].vertices.clear();
			strips[i].indices.clear();
		}
		uint32 least = 255;
		for (uint32 j = 0; j < strips[i].vertices.size(); j++)
			least = Min(least, (uint32)strips[i].vertices[j].colour[3]);
		group[i] = strip[i].texture == 0xFFFF ? 0 : strip[i].texture * 2 + 1 + (least >= 128);
	}
	if (gfx::IsSimple()) // strips that look the same lie together, so they can be one draw (Replay.cpp)
		std::stable_sort(order.begin(), order.end(), [&](int32 a, int32 b) { return group[a] < group[b]; });
	for (int32 k = 0; k < num; k++) {
		const int32 i = order[k];
		gfx::Part &part = parts[i];
		part.firstIndex = all.indices.size();
		part.numIndices = 0;
		part.material = nil;
		part.group = gfx::IsSimple() ? group[i] : 0;
		uint32 first = firstVertex[i] = all.vertices.size();
		if (first + strips[i].vertices.size() > 0xFFFF)
			continue;
		all.vertices.insert(all.vertices.end(), strips[i].vertices.begin(), strips[i].vertices.end());
		for (uint32 j = 0; j < strips[i].indices.size(); j++)
			all.indices.push_back(strips[i].indices[j] + first);
		part.numIndices = strips[i].indices.size();
	}
	if (gfx::IsSimple() && !all.indices.empty()) { // each strip has its own scale of the texture coordinates:
												   // multiplied here, so the strips with one texture are one draw
		std::vector<gfx::PlainVertex> plain(all.vertices.size());
		for (int32 i = 0; i < model->numStrips; i++) {
			cTextureMatrix m;
			m.Set(HalfToFloat(strip[i].uvScale[0]) * 2.0f, 0.0f, HalfToFloat(strip[i].uvScale[1]) * 2.0f, 0.0f);
			const uint32 end = parts[i].numIndices ? firstVertex[i] + strips[i].vertices.size() : firstVertex[i];
			for (uint32 j = firstVertex[i]; j < end; j++) {
				const float *row = (const float *)m.m;
				const float u = all.vertices[j].uv[0] / 255.0f, v = all.vertices[j].uv[1] / 255.0f;
				plain[j].v = all.vertices[j];
				plain[j].uv[0] = row[0] * u + row[4] * v + row[8];
				plain[j].uv[1] = row[1] * u + row[5] * v + row[9];
			}
		}
		JoinVertices(&plain, &all.indices, &parts);
		if (!all.indices.empty()) {
			geometry->instData =
				gfx::CreateMesh(&plain[0], plain.size(), &all.indices[0], all.indices.size(), &parts[0], parts.size());
			CityKeepModel((gfx::Mesh *)geometry->instData, plain, all.indices);
		}
	} else if (!all.indices.empty())
		geometry->instData = gfx::CreateMesh(
			&all.vertices[0], all.vertices.size(), &all.indices[0], all.indices.size(), &parts[0], parts.size());
	return geometry;
}

static sKeptObject *
KeepObject(uint64 hash, RslRaster *raster, RslGeometry *geometry, uint32 bytes)
{
	sKeptObject object = { hash, raster, geometry, 0, bytes, gTick };
	gUnused += bytes;
	return &(gKeptObjects[hash] = object);
}

// The next sector is known before it is drawn: its data need not be read through a second time in the tick of the
// change, or for each house of the same model. quick: a few words of the data, in case something else lies there now
struct sKnownHash {
	uint64 hash, quick;
};
static std::unordered_map<const void *, sKnownHash> gKnownHashes;
static bool gMakingReady; // only then they are written

static uint64
FindHash(const void *key, uint64 seed, const void *data, uint32 size)
{
	const uint8 *bytes = (const uint8 *)data;
	uint64 quick = Hash(seed, bytes, Min(size, (uint32)64));
	if (size > 192)
		quick = Hash(Hash(quick, bytes + (size / 2 & ~7), 64), bytes + (size - 64 & ~7), 64);
	std::unordered_map<const void *, sKnownHash>::iterator it = gKnownHashes.find(key);
	if (it != gKnownHashes.end() && it->second.quick == quick)
		return it->second.hash;
	const sKnownHash known = { Hash(seed, data, size), quick };
	if (gMakingReady)
		gKnownHashes[key] = known;
	return known.hash;
}

static sKeptObject *
GetModel(const sModelData *model)
{
	uint32 size = model->stripsSize;
	for (int32 i = 0; i < model->numStrips; i++)
		size += model->strips[i].GetSize();
	const uint64 hash = FindHash(model, (uint64)model->numStrips << 32 | model->stripsSize, model->strips, size);
	std::unordered_map<uint64, sKeptObject>::iterator it = gKeptObjects.find(hash);
	if (it != gKeptObjects.end())
		return &it->second;
	const uint64 from = StopClock();
	RslGeometry *geometry = NativeModel(model);
	gStops.models += StopClock() - from;
	gStops.numModels++;
	return KeepObject(hash, nil, geometry, size * 2);
}

static sKeptObject *
GetTexture(const uint32 *texture) // C_Texture in the file: data, flags
{
	const uint8 *pixels = FromDisc(texture[0]);
	const uint32 flags = texture[1], depth = flags >> 12 & 63,
				 first = (depth << ((flags & 63) + (flags >> 6 & 63))) >> 3;
	uint32 size = 0;
	for (uint32 i = 0; i < Max(flags >> 20 & 15, 1u); i++)
		size += first >> 2 * i;
	size += depth == 8 ? 1024 : 64; // the palette
	const uint64 hash = FindHash(texture, ~(uint64)flags, pixels, size);
	std::unordered_map<uint64, sKeptObject>::iterator it = gKeptObjects.find(hash);
	if (it != gKeptObjects.end())
		return &it->second;
	return KeepObject(hash, NativeRaster(pixels, flags), nil, (4u << ((flags & 63) + (flags >> 6 & 63))) * 4 / 3);
}

static sKeptObject *
Use(sKeptObject *object)
{
	if (object->refs++ == 0)
		gUnused -= object->bytes;
	return object;
}

// A sector lies in its buffer for some seconds before it is the nearest one: its objects are made then, a few in each
// tick
struct sJob {
	const void *data;
	bool model;
};
static std::vector<sJob> gJobs; // the last one is next
static struct {
	sSector *sector;
	void *buffer;
	int32 x, y;
	uint32 num;
} gJobsFor;
static int32 gWaited; // ticks
struct sPlaceJob {
	const sModelData *model;
	const sInstance *instance;
}; // model nil: not in the sector, all sectors have it
static std::vector<sPlaceJob> gPlaceJobs; // after the objects: the models at their places in the pages of
										  // CityPages.cpp, or they are drawn one by one after the change

static CVector
GetSectorMiddle(int32 x, int32 y) // as GetSectorPosition of WorldStream.cpp, without the height
{
	return CVector((x + 0.5f - (y & 1) * 0.5f) * 100.0f + -2000.0f, (y + 0.5f) * 86.6f + -2000.0f, 0.0f);
}

static void
FindJobs(sSector *const *sectors, uint32 num)
{
	std::unordered_map<int32, const void *> data;
	for (uint32 i = 0; i < num; i++)
		if (sectors[i])
			for (int32 k = 0; k < sectors[i]->numResources; k++)
				data[sectors[i]->resources[k].id] = sectors[i]->resources[k].data;
	std::unordered_map<int32, bool> seen;
	const sInstance *end = sectors[0]->passes[WORLDSTREAM_NUM_PASSES];
	for (const sInstance *instance = sectors[0]->passes[0]; instance != end; instance++) {
		std::unordered_map<int32, const void *>::iterator found = data.find(instance->resource);
		if (instance->GetId() >= WORLDSTREAM_NUM_ANIMATED && (found == data.end() || found->second)) {
			const sPlaceJob place = { found == data.end() ? nil : (const sModelData *)found->second, instance };
			gPlaceJobs.push_back(place);
		}
		if (found == data.end() || found->second == nil || seen[instance->resource])
			continue;
		seen[instance->resource] = true;
		const sModelData *model = (const sModelData *)found->second;
		const sJob job = { model, true };
		gJobs.push_back(job);
		for (int32 i = 0; i < model->numStrips; i++) {
			const int32 id = model->strips[i].texture;
			if (id == 0xFFFF || seen[id] || (found = data.find(id)) == data.end() ||
				found->second == nil) // others are there already
				continue;
			seen[id] = true;
			const sJob texture = { found->second, false };
			gJobs.push_back(texture);
		}
	}
}

static bool
FindNextSector(bool *waits) // waits: the sector that was read last, not yet taken over; otherwise the second one, the
							// game changes back to it without reading. false: neither
{
	cWorldStream *stream = cWorldStream::Instance();
	*waits = false;
	if (!gfx::IsSimple() || stream->m_level == nil) {
		gJobs.clear();
		gPlaceJobs.clear();
		gJobsFor.sector = nil;
		return false;
	}
	*waits = stream->m_streamLoaded && stream->m_numStreamedSectors && stream->m_streamedSectors[0] &&
		stream->IsStreamingComplete();
	if (!*waits &&
		(!stream->m_nextLoaded || stream->mFade != 0 || stream->m_nextSectors.empty() ||
			stream->m_nextSectors.front() == nil)) {
		gJobs.clear();
		gPlaceJobs.clear();
		gJobsFor.sector = nil;
		return false;
	}
	sSector *const *sectors = *waits ? stream->m_streamedSectors : &stream->m_nextSectors.front();
	const uint32 num = *waits ? stream->m_numStreamedSectors : stream->m_nextSectors.size();
	void *buffer = *waits ? stream->m_streamBuffer : stream->m_nextData;
	const int32 x = *waits ? stream->m_streamX : stream->m_nextX, y = *waits ? stream->m_streamY : stream->m_nextY;
	if (gJobsFor.sector != sectors[0] || gJobsFor.buffer != buffer || gJobsFor.x != x || gJobsFor.y != y ||
		gJobsFor.num != num) {
		gJobsFor.sector = sectors[0];
		gJobsFor.buffer = buffer;
		gJobsFor.x = x;
		gJobsFor.y = y;
		gJobsFor.num = num;
		gJobs.clear();
		gPlaceJobs.clear();
		CityPrepare();
		gKnownHashes.clear();
		FindJobs(sectors, num);
		gWaited = 0;
	}
	return true;
}

// cWorldStream::Update asks before it changes to the new sector: the old one stays for up to a second and a half until
// the objects are made. Not if the picture is dark or has just jumped, and never with the virtual clock
bool
IsNextSectorReady()
{
	bool waits;
	if (!gRealTime || !SettingHighRate() || !FindNextSector(&waits) || !waits ||
		(gJobs.empty() && gPlaceJobs.empty()) || !cWorldStream::Instance()->m_currentLoaded ||
		TheCamera.GetScreenFadeStatus() != 0 || TheCamera.Get_Just_Switched_Status())
		return true;
	return ++gWaited > 45;
}

int32
CitySector()
{
	return cWorldStream::Instance()->m_currentX << 8 | cWorldStream::Instance()->m_currentY;
}

void
PrepareNextSector() // once a tick
{
	gTick++;
	bool waits;
	if (!FindNextSector(&waits))
		return;
	const uint64 most = gWaited ? 4000 : 2000; // microseconds
	gMakingReady = true;
	uint64 from = 0;
	for (int32 done = 0; !gJobs.empty() && (gRealTime ? done == 0 || from == 0 || StopClock() - from < most : done < 6);
		done++) {
		const sJob job = gJobs.back();
		gJobs.pop_back();
		if (job.model)
			GetModel((const sModelData *)job.data);
		else
			GetTexture((const uint32 *)job.data);
		if (done == 0) // the first one may have to wait for the card
			from = StopClock();
	}
	if (gJobs.empty() && !gPlaceJobs.empty()) {
		cWorldStream *stream = cWorldStream::Instance();
		const CVector at =
			GetSectorMiddle(waits ? stream->m_streamX : stream->m_nextX, waits ? stream->m_streamY : stream->m_nextY);
		const CVuVector offset(-at.x, -at.y, -(waits ? stream->m_streamHeight : stream->m_nextHeight), 0.0f);
		if (from == 0)
			from = StopClock();
		while (!gPlaceJobs.empty() && (!gRealTime || StopClock() - from < most)) {
			const sPlaceJob &job = gPlaceJobs.back();
			const sModelData *model =
				job.model ? job.model : (const sModelData *)stream->m_level->GetResource(job.instance->resource)->data;
			if (model == nil) {
				gPlaceJobs.pop_back();
				continue;
			}
			const RslGeometry *geometry = GetModel(model)->geometry;
			cVuMatrix world;
			memcpy((void *)&world, job.instance->ownMatrix, 64);
			if (geometry->instData && !CityPreparePlace((gfx::Mesh *)geometry->instData, world, offset))
				break;
			gPlaceJobs.pop_back();
		}
	}
	gMakingReady = false;
	DropUnused();
}

// Sizes of the lists of the original, measured: 16 and 160 for each strip; a texture 224 and 32 for each level (one
// more register if the bias of the mipmaps changed), and the list in which a texture is drawn first has the commands
// for that as well
static uint32 sFirstTextures;

static void
SetWorldTexture(sResource *resource, const sModelStrip *strip)
{
	cGSDevice *device = &gGSDevice;
	const uint32 *from = (const uint32 *)resource->data; // C_Texture in the file: data, flags
	device->SetShaderConstantArrayVec4F(strip->unk_8);
	sNativeBlock *block = (sNativeBlock *)resource->allocation;
	device->Flush();
	if (block == nil) {
		sKeptObject *object = Use(GetTexture(from));
		RslRaster *raster = object->raster;
		uint32 size = 224 + 32 * gfx::GetTextureInfo(raster)->numLevels;
		if (IsMipmapBiasNew())
			size += 16;
		block = MakeBlock(resource, size);
		block->raster = raster;
		block->object = object;
		sFirstTextures += size - 96;
	}
	const gfx::TextureInfo *info = gfx::GetTextureInfo(block->raster);
	device->SetWrap(info->wrapU, info->wrapV);
	SetTextureScale(HalfToFloat(strip->uvScale[0]) * 2.0f, HalfToFloat(strip->uvScale[1]) * 2.0f);
	SetTexture((C_Texture *)block->raster, 1.0f);
	TakeGSRegisters(); // a model can have more than a hundred strips
}

static RslGeometry *gDrawnGeometry;

void
cWorldStream::RenderModel(
	sModelData *model, bool clip) // model: only the strips are read, the vertices are in the mesh of gDrawnGeometry
{
	const sModelStrip *strip = model->strips, *skipped = nil; // skipped: its texture is not set yet
	gfx::Mesh *mesh = (gfx::Mesh *)gDrawnGeometry->instData;
	sCityStart start;
	int32 state = 0; // of start. 0: not known, 1: good, -1: not possible
	for (int32 i = 0; i < model->numStrips; i++, strip++) {
		if (clip) {
			RslV4 bound[2];
			bound[0].x = strip->boundMin[0];
			bound[0].y = strip->boundMin[1];
			bound[0].z = strip->boundMin[2];
			bound[1].x = strip->boundMax[0];
			bound[1].y = strip->boundMax[1];
			bound[1].z = strip->boundMax[2];
			ScaleV4(&bound[0], 1.0f / 32768.0f);
			ScaleV4(&bound[1], 1.0f / 32768.0f);
			bound[0].w = 1.0f;
			bound[1].w = 1.0f;
			if (TestBound(bound, 1) == 0)
				continue;
		}
		sResource *resource;
		if (strip->texture != 0xFFFF && (resource = m_level->GetResource(strip->texture))->data) {
			if (state > 0 && resource->allocation &&
				SubmitKept(start, mesh, i, ((sNativeBlock *)resource->allocation)->raster)) {
				skipped = strip;
				continue;
			}
			SetWorldTexture(resource, strip);
			skipped = nil;
			if (state == 0 && mesh) {
				sShaderStages stages = GetShaderStages(GetCurrentShader());
				state = -1;
				if (!stages.environment) {
					gfx::Constants constants;
					FillConstants(&constants, stages);
					if (StartCity(
							&start, MakeGfxState(0, GetPrimitiveBits(0)), stages.bits & ~gfx::STAGE_FADE, constants)) {
						state = 1;
						IsSameCityState(true);
					}
				}
				if (state > 0 && SubmitKept(start, mesh, i, ((sNativeBlock *)resource->allocation)->raster))
					continue;
			}
		} else if (skipped) {
			SetWorldTexture(m_level->GetResource(skipped->texture), skipped);
			skipped = nil;
		}
		if (mesh) // without a texture the last one stays, as in the original
			DrawMeshPart(mesh, i);
	}
	if (skipped)
		SetWorldTexture(m_level->GetResource(skipped->texture), skipped);
}

void
cWorldStream::RenderInstance(sInstance *instance, bool clip)
{
	sResource *resource = m_level->GetResource(instance->resource);
	sModelData *model = (sModelData *)resource->data;
	sNativeBlock *block = (sNativeBlock *)resource->allocation;
	bool first = block == nil;
	sKeptObject *object = first ? Use(GetModel(model)) : block->object;
	RslGeometry *geometry = object->geometry;
	float mipmapFactor = first ? gMipmapFactor : block->mipmapFactor, oldFactor = gMipmapFactor;
	const bool still = !first && instance->matrix == nil && geometry->instData; // has its own matrix
	cVuMatrix own;
	if (still) {
		memcpy((void *)&own, instance->ownMatrix, 64);
		if (instance->GetId() < WORLDSTREAM_NUM_ANIMATED) // bridge, cranes
			ReplayMover(instance, instance->ownMatrix, nil, nil);
		if (DrawKeptModel(instance, instance->resource, (gfx::Mesh *)geometry->instData, own))
			return;
	}
	gGSDevice.Flush();
	SetWorldMatrix(instance->matrix ? instance->matrix : (RslMatrix *)instance->ownMatrix);
	if (first) { // the textures get their blocks before the model, the original records them on the way
		sFirstTextures = 0;
		const sModelStrip *strip = model->strips;
		for (int32 i = 0; i < model->numStrips; i++, strip++)
			if (strip->texture != 0xFFFF && m_level->GetResource(strip->texture)->data)
				SetWorldTexture(m_level->GetResource(strip->texture), strip);
		block = MakeBlock(resource, 16 + 160 * model->numStrips + sFirstTextures);
		block->geometry = geometry;
		block->object = object;
		block->mipmapFactor = mipmapFactor;
	}
	bool byStrip = false;
	if (clip) {
		RslV4 bound[2];
		bound[0].x = -1.0f;
		bound[0].y = -1.0f;
		bound[0].z = -1.0f;
		bound[0].w = 1.0f;
		bound[1].x = 1.0f;
		bound[1].y = 1.0f;
		bound[1].z = 1.0f;
		bound[1].w = 1.0f;
		int32 visible = TestBound(bound, 1);
		if (visible == 0) {
			ReplayMover(nil, nil, nil, nil);
			return;
		}
		byStrip = visible == 2;
	}
	gDrawnGeometry = geometry;
	if (!byStrip && CDraw::ms_fFOV >= 60.0f) // the original calls the recorded list here
		gMipmapFactor = mipmapFactor;
	RenderModel(model, byStrip);
	if (still && instance->GetId() < WORLDSTREAM_NUM_ANIMATED)
		ReplayMover(nil, nil, nil, nil);
	if (still && IsKeepingModel(instance)) {
		static std::vector<sKeptPart> parts;
		parts.clear();
		const sModelStrip *strip = model->strips;
		int32 i;
		for (i = 0; i < model->numStrips; i++, strip++) {
			sResource *texture = strip->texture != 0xFFFF ? m_level->GetResource(strip->texture) : nil;
			if (texture == nil || texture->data == nil || texture->allocation == nil)
				break;
			const sKeptPart part = { (uint32)i, ((sNativeBlock *)texture->allocation)->raster };
			parts.push_back(part);
		}
		if (i == model->numStrips && i > 0)
			KeepModel(instance, instance->resource, (gfx::Mesh *)geometry->instData, own, &parts[0], i);
	}
	gMipmapFactor = oldFactor;
	gGSDevice.Flush();
}
