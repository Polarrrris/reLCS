// Replay.cpp : more pictures than ticks. The game goes on counting, moving and drawing 30 times a second, exactly as on
// the PS2; it is not told about this. What it draws in a tick is kept as a list. At the end of the tick the list is
// drawn several times, each time a little further on the way from the last tick to this one: the camera, the models
// with their bones, shadows, lights, particles, the horizon. So the picture is one tick late, as in every game that
// does this (the user's reVC: docs/fixed30.md there). The displays (HUD) are the same in all pictures of a tick,
// except for the radar.
// How things of two ticks find each other: a model by its element and mesh; what the game draws from vertices by a key
// that it gives (ReplayKey ..., platform.h); without one it only follows the camera. Whatever jumps is not moved in
// between, and with a cut of the camera nothing is.
#include "vumath.h"
#include "rsl.h"
#include "replay.h"
#include "shadows.h"
#include "../skel/skel.h"
#include "../skel/situation.h"
#include "../extras/settings.h"
#include "../extras/mouselook.h"
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <math.h>
#include <stdlib.h>
#include <string.h>

void WaitForVBlank();
void PlatformSpend(uint64 cycles);
extern bool gRealTime;
extern uint32 gNumPictures;

struct sMeshDraw {
	gfx::State state;
	gfx::Constants constants;
	cVuMatrix world;
	float toScreen[16];
	gfx::Mesh *mesh;
	uint32 stages, part, key;
	int32 view, bones, from;
	uintptr thing;
	float pivot[3], scale[3];
}; // from: of sTick::movers, -1. pivot: where the frame of the model lies in it, scale: of the model in the frame, see
   // SetDrawnThing
struct sCityDraw {
	gfx::Mesh *mesh;
	gfx::Range range;
	int32 look, place, constants;
	sCityPlace at;
	float centre[3], half[3];
}; // a part of the world that does not move
struct sPlace {
	cVuMatrix world;
	float toScreen[16];
	int32 view;
	float width, height;
}; // width, height: of the target
struct sCityConstants {
	float rows[gfx::CITY_ROWS][4];
};
struct sScreenDraw {
	gfx::State state;
	gfx::Primitive primitive;
	uint32 first, num, firstIndex, numIndices, key;
	int32 sprites, tile;
	uint32 perSprite;
	bool indexed;
}; // tile: of the map on the radar, -1
struct sRadar {
	bool there;
	float origin[2], angle, range, centre[2], half[2];
}; // what the radar shows (ReplayRadar), and where its circle lies in the picture. half: y goes down
struct sRadarTile {
	float world[4][2], uv[4][2];
}; // a whole piece of the map; the game draws what is left of it in the square around the circle
struct sWorldDraw {
	gfx::State state;
	gfx::Constants constants;
	cVuMatrix world;
	uint32 primitive, first, num, key;
	int32 view, before;
	bool moves;
	float position[3];
	int32 ground;
}; // ground: of sTick::grounds, -1: none. before: the same vertices in the last tick, from this one of sTick::points
   // on; -1: see the links
struct sClearing {
	gfx::Surface *surface;
	bool colour, depth;
};
struct sSprite {
	float world[3], x, y, w, flare, visible;
	uintptr key;
}; // a point of the world and where it lies on the screen; w 0: none, w -1: only x and y count (ReplayFlat). flare 1:
   // the sprite goes with it. visible: see FadeCloud
enum { DRAW_MESH, DRAW_CITY, DRAW_SCREEN, DRAW_WORLD, CLEAR, DRAW_JOINED, DRAW_KEPT };
struct sJoined {
	int32 look, place, constants, page;
	uint32 first, num;
}; // many parts of the city that look the same; first, num: of the indices of the tick
struct sKeptDraw {
	int32 look;
	const uint16 *indices;
	uint32 num;
	bool free;
	float centre[3], half[3];
}; // free: may be drawn in any order. The box lies in the coordinates of the page
struct sKeptModel {
	gfx::Mesh *mesh;
	uint32 resource;
	cVuMatrix world;
	CVuVector offset; // what it was made from
	int32 base;
	uint32 slot, slotVersion, looksVersion, texturesVersion, tried; // tried: tick
	int32 page;
	uint32 first, *tick;
	std::vector<sKeptDraw> draws; // empty: not kept
};
struct sKeptUse {
	const sKeptModel *model;
	int32 place, constants;
};
struct sWater {
	gfx::Mesh *mesh;
	uint32 first, num;
}; // of sTick::waterVertices
struct sCommand {
	uint32 kind, index;
};
struct sEntry {
	uintptr key;
	int32 index;
	bool operator<(const sEntry &b) const { return key != b.key ? key < b.key : index < b.index; }
};
struct sTick {
	std::vector<sCommand> commands;
	std::vector<sMeshDraw> meshes;
	std::vector<sCityDraw> city;
	std::vector<sKeptUse> kept;
	std::vector<cVuMatrix>
		movers; // where models of the city that move were in the last tick, in the coordinates of this one
	std::vector<sPlace> places;
	std::vector<sCityConstants> cityConstants;
	std::vector<sScreenDraw> screens;
	std::vector<sWorldDraw> worlds;
	std::vector<CStoredShadow> grounds;
	std::vector<sClearing> clears;
	std::vector<sView> views;
	std::vector<float> bones; // 16 for each
	std::vector<gfx::ScreenVertex> vertices;
	std::vector<uint16> indices;
	std::vector<cVertex3D> points;
	std::vector<sSprite> sprites;
	std::vector<sWater> water;
	std::vector<gfx::WaterVertex> waterVertices;
	std::vector<sRadarTile> tiles;
	sRadar radar;
	std::vector<sEntry> meshKeys, screenKeys, worldKeys, spriteKeys; // sorted, for the next tick
	int32 camera; // view of the world, -1: none was drawn
	bool map; // the map of the menu was drawn, see ReplayMap
	void Clear()
	{
		commands.clear();
		meshes.clear();
		city.clear();
		kept.clear();
		movers.clear();
		places.clear();
		cityConstants.clear();
		screens.clear();
		worlds.clear();
		grounds.clear();
		clears.clear();
		views.clear();
		bones.clear();
		vertices.clear();
		indices.clear();
		points.clear();
		sprites.clear();
		water.clear();
		waterVertices.clear();
		tiles.clear();
		radar.there = false;
		meshKeys.clear();
		screenKeys.clear();
		worldKeys.clear();
		spriteKeys.clear();
		camera = -1;
		map = false;
	}
};
static sTick gTicks[2], *gNew = &gTicks[0], *gOld = &gTicks[1];
static std::vector<int32> gMeshLinks, gScreenLinks, gWorldLinks, gSpriteLinks; // new -> old, -1
static bool gRecording, gCut;
bool gReplaying;

static const float JUMP = 5.0f; // units in a tick (150 a second): not a movement
static const float CAMERA_JUMP = 20.0f, CAMERA_TURN = 0.45f; // the same for the camera; radians
// The player can turn it faster with the mouse. That is no cut, but half a turn has no way between
static const float MOUSE_TURN_MOST = 2.2f;

static float
DistanceSqr(const float *a, const float *b)
{
	float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
	return x * x + y * y + z * z;
}

// ----- keeping
static std::vector<gfx::Mesh *> gOldMeshes;
static std::vector<gfx::Texture *> gOldTextures;
static std::vector<gfx::Surface *> gOldSurfaces;
void
LaterDestroyMesh(gfx::Mesh *mesh)
{
	if (mesh == nil)
		return;
	if (gRecording)
		gOldMeshes.push_back(mesh);
	else {
		CityForgetModel(mesh);
		gfx::DestroyMesh(mesh);
	}
}
void
LaterDestroyTexture(gfx::Texture *texture)
{
	if (texture == nil)
		return;
	if (gRecording)
		gOldTextures.push_back(texture);
	else
		gfx::DestroyTexture(texture);
}
void
LaterDestroySurface(gfx::Surface *surface)
{
	if (surface == nil)
		return;
	if (gRecording)
		gOldSurfaces.push_back(surface);
	else
		gfx::DestroySurface(surface);
}

static uintptr gThing, gKey;
static bool gMoves;
static int32 gGround = -1;
static float gMovePosition[3];
static sSprite gProjected[2],
	gBuffered[256]; // the last two points (a trail projects its end as well); the sprites in the buffer of CSprite
static uint32 gNumWaiting, gFirstWaiting; // of gBuffered: belong to the next draws
static float gFlare;
static bool gFixed;
static uintptr gFlat;

static float gPivot[3], gScale[3];
static int32 gFrom = -1; // the model that is drawn now, of gNew->movers

void
SetDrawnThing(const void *element, const float *position, const float *scale)
{
	gThing = (uintptr)element;
	for (int32 i = 0; i < 3; i++) {
		gPivot[i] = position && scale[i] != 0.0f ? -position[i] / scale[i] : 0.0f;
		gScale[i] = position ? scale[i] : 0.0f;
	}
}
void
ReplayKey(uintptr key)
{
	gKey = key;
	gMoves = false;
	gGround = -1;
}
void
ReplayMoves(uintptr key, const float *position)
{
	gKey = key;
	gMoves = true;
	gGround = -1;
	memcpy(gMovePosition, position, sizeof(gMovePosition));
}
void
ReplayGround(const CStoredShadow &shadow)
{
	if (!gRecording)
		return;
	gGround = gNew->grounds.size();
	gNew->grounds.push_back(shadow);
}
void
ReplayFlare(float factor)
{
	gFlare = factor;
}
void
ReplayFlat(uintptr key)
{
	gFlat = key;
}
void
ReplayFixed()
{
	gFixed = true;
}

// The radar turns with the camera. Its map is drawn again for each picture, from the whole tiles; what lies on it goes
// from its old place to the new one (ReplayKey)
const uintptr KEY_BLIPS = 0x700, NUM_BLIP_KEYS = 0x80; // and the number of the blip, see ReplayBlip
static bool gRadarNext, gTileNext, gRadarMoves, gMapMoves;
void
ReplayRadar(const float *origin, float angle, float range)
{
	if (!gRecording)
		return;
	sRadar &r = gNew->radar;
	r.origin[0] = origin[0];
	r.origin[1] = origin[1];
	r.angle = angle;
	r.range = range;
	gRadarNext = true;
}
void
ReplayRadarTile(const float *world, const float *uv)
{
	if (!gRecording || !gNew->radar.there)
		return;
	sRadarTile t;
	memcpy(t.world, world, sizeof(t.world));
	memcpy(t.uv, uv, sizeof(t.uv));
	gNew->tiles.push_back(t);
	gTileNext = true;
}
void
ReplayMap() // without a camera: only what has a key moves
{
	if (gReplaying)
		gNew->map = true;
}

void
ReplayBlip(int32 blip, uint32 version)
{
	ReplayKey(version << 16 | (KEY_BLIPS + blip));
}

void
ReplayProjected(const float *world, const float *screen) // CSprite::CalcScreenCoors
{
	sSprite &p = gProjected[0];
	gProjected[1] = p;
	memcpy(p.world, world, sizeof(p.world));
	p.x = screen[0];
	p.y = screen[1];
	p.w = screen[2];
	p.key = gKey;
}

void
ReplayFlush(int32 num)
{
	gNumWaiting = num;
	gFirstWaiting = 0;
}

void
ReplaySprite(float x, float y,
	int32 index) // CSprite: a sprite with this centre is the next one of the buffer; index -1: is drawn at once
{
	sSprite &s = gBuffered[index < 0 ? 0 : index];
	if (gFlat) {
		memset(&s, 0, sizeof(s));
		s.x = x;
		s.y = y;
		s.w = -1.0f;
		s.key = gFlat;
		gFlat = 0;
		gFlare = 0.0f;
		if (index < 0)
			ReplayFlush(1);
		return;
	}
	if (gFixed) {
		gFixed = false;
		gFlare = 0.0f;
		memset(&s, 0, sizeof(s));
		if (index < 0)
			ReplayFlush(1);
		return;
	}
	const bool second = gFlare == 0.0f && (x != gProjected[0].x || y != gProjected[0].y);
	s = gProjected[second];
	s.flare = gFlare != 0.0f ? gFlare : 1.0f;
	if (second && (x != s.x || y != s.y)) { // belongs to no point (the picture of the weapon). Without its key too:
											// that of a cloud made it fade in between two ticks
		s.w = 0.0f;
		s.key = 0;
	}
	gFlare = 0.0f;
	if (index < 0)
		ReplayFlush(1);
}

static void
AddCommand(uint32 kind, uint32 index)
{
	sCommand c = { kind, index };
	gNew->commands.push_back(c);
}

static int32
CurrentView()
{
	sView v;
	memset((void *)&v, 0, sizeof(v));
	GetView(&v);
	if (gNew->views.empty() || memcmp((void *)&v, (void *)&gNew->views.back(), sizeof(v)) != 0)
		gNew->views.push_back(v);
	return gNew->views.size() - 1;
}

// Clouds are pictures as well, 40 metres above the camera or more. When the camera turns, one comes near its plane and
// would be tens of thousands of pixels large: the sky flashes for one picture. The GS cannot draw more than 2048
// pixels, so nobody saw that on the PS2. Here such a cloud fades away. Between two ticks it can be small although it is
// too large in both or was behind the camera: there it is never more visible than on the way from the one to the other
const uintptr KEY_CLOUDS = 0x620, KEY_FLUFFY = 0x640, KEY_HIGHLIGHTS = 0x680, KEY_CLOUDS_END = 0x6C0; // Clouds.cpp

static float
CloudVisible(const gfx::ScreenVertex *v, uint32 num)
{
	const float MOST = 2048.0f;
	float left = v[0].x, right = left, top = v[0].y, bottom = top;
	for (uint32 i = 1; i < num; i++) {
		left = Min(left, v[i].x);
		right = Max(right, v[i].x);
		top = Min(top, v[i].y);
		bottom = Max(bottom, v[i].y);
	}
	return Clamp(2.0f - Max(right - left, bottom - top) / MOST, 0.0f, 1.0f);
}

static void
FadeCloud(gfx::ScreenVertex *v, uint32 num, uintptr key, float visible)
{
	if (visible >= 1.0f)
		return;
	const bool mixed = key >= KEY_FLUFFY && key < KEY_HIGHLIGHTS; // by their alpha; the others are added
	for (uint32 i = 0; i < num; i++) {
		if (mixed)
			v[i].colour[3] = (gfx::Byte)(v[i].colour[3] * visible);
		else
			for (int32 k = 0; k < 3; k++)
				v[i].colour[k] = (gfx::Byte)(v[i].colour[k] * visible);
		if (visible == 0.0f)
			v[i].x = v[i].y = -100.0f;
	}
}

void
SubmitScreen(const gfx::State &state, gfx::Primitive primitive, const gfx::ScreenVertex *vertices, uint32 numVertices,
	const uint16 *indices, uint32 numIndices)
{
	if (!gRecording) {
		gfx::DrawScreen(state, primitive, vertices, numVertices, indices, numIndices);
		return;
	}
	if (numVertices == 0)
		return;
	sScreenDraw d;
	d.state = state;
	d.primitive = primitive;
	d.key = gKey;
	d.first = gNew->vertices.size();
	d.num = numVertices;
	d.firstIndex = gNew->indices.size();
	d.numIndices = numIndices;
	d.indexed = indices != nil;
	d.sprites = d.tile = -1;
	d.perSprite = 0;
	if (gRadarNext && numVertices == 8) { // the corner at the lower right: (1, -1), (1, 0) ... (0, -1)
		sRadar &r = gNew->radar;
		r.centre[0] = vertices[7].x;
		r.centre[1] = vertices[1].y;
		r.half[0] = vertices[0].x - r.centre[0];
		r.half[1] = vertices[0].y - r.centre[1];
		r.there = true;
	}
	gRadarNext = false;
	if (gTileNext)
		d.tile = gNew->tiles.size() - 1;
	gTileNext = false;
	gNew->vertices.insert(gNew->vertices.end(), vertices, vertices + numVertices);
	if (indices)
		gNew->indices.insert(gNew->indices.end(), indices, indices + numIndices);
	if (gNumWaiting && !indices) {
		d.perSprite = primitive == gfx::TRIANGLE_FAN ? 4 : 6;
		d.sprites = gNew->sprites.size();
		d.key = 0;
		for (uint32 i = 0; i < numVertices / d.perSprite; i++) {
			sSprite none;
			memset(&none, 0, sizeof(none));
			gNew->sprites.push_back(i < gNumWaiting ? gBuffered[gFirstWaiting + i] : none);
			gNew->sprites.back().visible = CloudVisible(&vertices[i * d.perSprite], d.perSprite);
		}
		const uint32 taken = Min(gNumWaiting, numVertices / d.perSprite);
		gFirstWaiting += taken;
		gNumWaiting -= taken;
	}
	gNew->screens.push_back(d);
	AddCommand(DRAW_SCREEN, gNew->screens.size() - 1);
}

// The city is drawn in small pieces. Their state is worked out here, once for all pictures of
// the tick, and those of one model that look the same become one draw
static void
SetCityPlace(sCityStart *start, const gfx::State &state, const gfx::Constants &constants)
{
	if (gNew->places.empty() ||
		memcmp(gNew->places.back().toScreen, constants.toScreen, sizeof(constants.toScreen)) != 0 ||
		memcmp((void *)&gNew->places.back().world, (void *)&GetWorldMatrix(), 64) != 0) {
		sPlace p;
		p.world = GetWorldMatrix();
		memcpy(p.toScreen, constants.toScreen, sizeof(p.toScreen));
		p.view = CurrentView();
		gfx::Word width, height;
		gfx::GetSurfaceSize(state.target, &width, &height);
		p.width = width;
		p.height = height;
		gNew->places.push_back(p);
	}
	sCityConstants c;
	gfx::GetLookConstants(c.rows, state, constants);
	if (gNew->cityConstants.empty() || memcmp(&gNew->cityConstants.back(), &c, sizeof(c)) != 0)
		gNew->cityConstants.push_back(c);
	start->place = gNew->places.size() - 1;
	start->constants = gNew->cityConstants.size() - 1;
}

static void
AddCity(gfx::Mesh *mesh, const gfx::Range &range, int32 look, const sCityStart &start)
{
	const uint32 numCommands = gNew->commands.size(), num = gNew->city.size();
	for (uint32 i = 1; i <= num && i <= numCommands; i++) { // back to the first one of this model
		sCityDraw &o = gNew->city[num - i];
		if (gNew->commands[numCommands - i].kind != DRAW_CITY || o.mesh != mesh || o.place != start.place ||
			o.constants != start.constants)
			break;
		if (o.look == look &&
			(i == 1 || (o.range.solid && range.solid && o.range.group && o.range.group == range.group)) &&
			gfx::JoinRange(&o.range, range))
			return;
		if (!o.range.solid || !range.solid)
			break;
	}
	sCityDraw d = { mesh, range, look, start.place, start.constants, { -1 } };
	if (num && gNew->city[num - 1].mesh == mesh && gNew->city[num - 1].place == start.place)
		d.at = gNew->city[num - 1].at;
	else {
		const sPlace &place = gNew->places[start.place];
		if (!CityFindPlace(&d.at, mesh, place.world, gNew->views[place.view].offset))
			d.at.page = -1;
	}
	gNew->city.push_back(d);
	AddCommand(DRAW_CITY, num);
}

// The box of a part, in the coordinates of its page
static void
GetPageBox(float *centre, float *half, const gfx::Range &r, const cVuMatrix &world, const CVuVector &offset, int32 page)
{
	const float *w = &world.right.x, *o = &offset.x;
	float origin[3], c[3], h[3];
	CityPage(page, origin);
	for (int32 k = 0; k < 3; k++) {
		c[k] = (r.low[k] + r.high[k]) * (0.5f / 32768.0f);
		h[k] = (r.high[k] - r.low[k]) * (0.5f / 32768.0f);
	}
	for (int32 k = 0; k < 3; k++) {
		centre[k] = w[k] * c[0] + w[4 + k] * c[1] + w[8 + k] * c[2] + w[12 + k] - o[k] - origin[k];
		half[k] = fabsf(w[k]) * h[0] + fabsf(w[4 + k]) * h[1] + fabsf(w[8 + k]) * h[2];
	}
}

// ----- models of the city that can move: street lights and all else that can be knocked over, garage doors, the
// bridge, cranes
struct sMover {
	cVuMatrix world, old;
	CVuVector offset, oldOffset;
	uint32 tick;
	bool moved;
};
static std::unordered_map<const void *, sMover> gMovers;

// While one stands it is drawn like the rest of the city. In a tick in which it moves its parts are drawn alone and go
// from the old place to the new one
void
ReplayMover(const void *thing, const float *matrix, const float *centre, const float *scale)
{
	gFrom = -1;
	gThing = 0;
	if (matrix == nil || !gRecording)
		return;
	const CVuVector offset = gNew->views[CurrentView()].offset;
	const uint32 tick = CityTick();
	std::unordered_map<const void *, sMover>::iterator it = gMovers.find(thing);
	if (it == gMovers.end()) {
		if (gMovers.size() > 2048)
			gMovers.clear();
		it = gMovers.emplace(thing, sMover()).first;
		it->second.tick = tick - 2;
	}
	sMover &m = it->second;
	if (m.tick != tick) { // else drawn for the second time in this tick: its transparent part
		const bool known = m.tick + 1 == tick;
		m.old = m.world;
		m.oldOffset = m.offset;
		memcpy((void *)&m.world, matrix, 64);
		m.offset = offset;
		m.tick = tick;
		m.moved = false;
		if (known) {
			const float *a = &m.world.pos.x, *b = &m.old.pos.x, *p = &m.offset.x, *q = &m.oldOffset.x;
			for (int32 i = 0; i < 3; i++)
				m.moved = m.moved || fabsf((a[i] - p[i]) - (b[i] - q[i])) > 0.0005f; // the origin may be another one
			m.moved = m.moved || memcmp((const void *)&m.world, (const void *)&m.old, 48) != 0;
		}
	}
	if (!m.moved)
		return;
	cVuMatrix from = m.old;
	from.pos.x += offset.x - m.oldOffset.x;
	from.pos.y += offset.y - m.oldOffset.y;
	from.pos.z += offset.z - m.oldOffset.z;
	gFrom = gNew->movers.size();
	gNew->movers.push_back(from);
	gThing = (uintptr)thing;
	for (int32 i = 0; i < 3; i++)
		gPivot[i] = centre && scale[i] != 0.0f ? -centre[i] / scale[i] : 0.0f;
}

// ----- models that do not move
static std::unordered_map<const void *, sKeptModel> gKept;
static uint32 gTexturesVersion;
static struct {
	bool any;
	sCityStart start;
} gRun; // the last model of the city that was worked out in this tick: what follows with the same state has the same
		// base and constants

void
CityTexturesGone()
{
	gTexturesVersion++;
}

static bool
IsFresh(const sKeptModel &m)
{
	return CityIsThere(m.slot, m.slotVersion) && m.looksVersion == gfx::LooksVersion() &&
		m.texturesVersion == gTexturesVersion;
}

bool
DrawKeptModel(const void *instance, uint32 resource, gfx::Mesh *mesh, const cVuMatrix &world)
{
	if (!gRecording || gThing || !gRun.any)
		return false;
	std::unordered_map<const void *, sKeptModel>::iterator it = gKept.find(instance);
	if (it == gKept.end())
		return false;
	const sKeptModel &m = it->second;
	if (m.draws.empty() || !IsFresh(m) || m.mesh != mesh || m.resource != resource || m.base != gRun.start.base ||
		memcmp((const void *)&m.world, (const void *)&world, 64) != 0 || !IsSameCityState(false) ||
		memcmp((const void *)&m.offset, (const void *)&gNew->views[gNew->places[gRun.start.place].view].offset, 12) !=
			0)
		return false;
	*m.tick = CityTick();
	const sKeptUse use = { &m, gRun.start.place, gRun.start.constants };
	gNew->kept.push_back(use);
	AddCommand(DRAW_KEPT, gNew->kept.size() - 1);
	return true;
}

bool
IsKeepingModel(const void *instance)
{
	if (!gRecording || gThing || !gRun.any)
		return false;
	std::unordered_map<const void *, sKeptModel>::iterator it = gKept.find(instance);
	return it == gKept.end() || (!it->second.draws.empty() && it->second.tried != CityTick()) ||
		CityTick() - it->second.tried >= 8;
}

void
KeepModel(
	const void *instance, uint32 resource, gfx::Mesh *mesh, const cVuMatrix &world, const sKeptPart *parts, uint32 num)
{
	extern uint32 gCityKept;
	extern double gCityKeptMs;
	static const bool log = getenv(GAME_ENV "CITY") != nil;
	struct sTime {
		double from;
		~sTime()
		{
			if (log) {
				gCityKept++;
				gCityKeptMs += ThreadTime() - from;
			}
		}
	} time = { log ? ThreadTime() : 0.0 };
	sKeptModel &m = gKept[instance];
	for (uint32 i = 0; i < gNew->kept.size(); i++)
		if (gNew->kept[i].model == &m) // drawn in this tick already, with another state
			return;
	m.draws.clear();
	m.tried = CityTick();
	m.mesh = mesh;
	m.resource = resource;
	m.world = world;
	m.offset = gNew->views[gNew->places[gRun.start.place].view].offset;
	m.base = gRun.start.base;
	sCityPlace at;
	if (!CityFindPlace(&at, mesh, world, m.offset))
		return;
	struct sPart {
		int look;
		gfx::Range range;
	};
	static std::vector<sPart> all;
	all.clear();
	for (uint32 i = 0; i < num; i++) {
		if (mesh->inst[parts[i].part].numIndex == 0)
			continue;
		sPart p;
		if (!gfx::FindPart(mesh, parts[i].part, m.base, parts[i].texture, &p.look, &p.range))
			return;
		bool joined = false;
		for (uint32 k = all.size(); k-- > 0 && !joined;) { // as in AddCity
			sPart &o = all[k];
			joined = o.look == p.look &&
				(k + 1 == all.size() ||
					(o.range.solid && p.range.solid && o.range.group && o.range.group == p.range.group)) &&
				gfx::JoinRange(&o.range, p.range);
			if (!o.range.solid || !p.range.solid)
				break;
		}
		if (!joined)
			all.push_back(p);
	}
	m.page = at.page;
	m.first = at.first;
	m.tick = at.tick;
	m.slot = at.slot;
	m.slotVersion = at.version;
	m.looksVersion = gfx::LooksVersion();
	m.texturesVersion = gTexturesVersion;
	for (uint32 i = 0; i < all.size(); i++) {
		const gfx::Range &r = all[i].range;
		sKeptDraw d = { all[i].look, at.indices + r.firstIndex, r.numIndices, r.solid && !r.layer };
		GetPageBox(d.centre, d.half, r, world, m.offset, at.page);
		m.draws.push_back(d);
	}
}

static bool
SubmitCity(const gfx::State &given, uint32 stages, const gfx::Constants &constants, gfx::Mesh *mesh, uint32 part)
{
	if (stages & gfx::STAGE_SKIN)
		return false;
	gfx::State state = given;
	const gfx::Range range = gfx::GetRange(&state, stages, constants, mesh, part);
	if (range.numIndices == 0)
		return true;
	const int32 look = gfx::MakeLook(state, stages, constants, mesh, range.full);
	if (look < 0)
		return false;
	const int32 base = gfx::FindBase(given, stages, constants);
	if (base >= 0)
		gfx::KeepPart(mesh, part, base, given.texture, look, range);
	sCityStart start;
	SetCityPlace(&start, state, constants);
	AddCity(mesh, range, look, start);
	return true;
}

// The same for a model of the world: its parts share everything but the texture, so that is looked at once. The
// original calls the display list that it recorded at the first time
bool
StartCity(sCityStart *start, const gfx::State &state, uint32 stages, const gfx::Constants &constants)
{
	if (!gRecording || gThing || (start->base = gfx::FindBase(state, stages, constants)) < 0)
		return false;
	SetCityPlace(start, state, constants);
	gRun.any = true;
	gRun.start = *start;
	return true;
}

bool
SubmitKept(
	const sCityStart &start, gfx::Mesh *mesh, uint32 part, gfx::Texture *texture) // false: not drawn like this before
{
	int look;
	gfx::Range range;
	if (!gfx::FindPart(mesh, part, start.base, texture, &look, &range))
		return false;
	AddCity(mesh, range, look, start);
	return true;
}

void
SubmitMesh(const gfx::State &state, uint32 stages, const gfx::Constants &constants, gfx::Mesh *mesh, uint32 part)
{
	if (!gRecording) {
		gfx::DrawMesh(state, stages, constants, mesh, part);
		return;
	}
	if (gThing == 0 && SubmitCity(state, stages, constants, mesh, part))
		return;
	gNew->meshes.emplace_back();
	sMeshDraw &d = gNew->meshes.back();
	d.state = state;
	d.constants = constants;
	d.mesh = mesh;
	memcpy(d.toScreen, constants.toScreen, sizeof(d.toScreen));
	d.stages = stages;
	d.part = part;
	d.world = GetWorldMatrix();
	memcpy(d.pivot, gPivot, sizeof(d.pivot));
	memcpy(d.scale, gScale, sizeof(d.scale));
	d.thing = gThing;
	d.view = CurrentView();
	d.key = gThing && gFrom < 0 ? (gThing * 31 + (uintptr)mesh) * 31 + (part << 8 | stages) | 1 : 0;
	d.bones = -1;
	d.from = gFrom;
	if (constants.bones && constants.numBones && (stages & gfx::STAGE_SKIN)) {
		d.bones = gNew->bones.size();
		gNew->bones.insert(gNew->bones.end(), constants.bones, constants.bones + constants.numBones * 16);
	}
	AddCommand(DRAW_MESH, gNew->meshes.size() - 1);
}

// Many small things that move by themselves in one draw (paper in the wind, broken glass, rain). first: the corner in
// the list of the draw, not the vertex: DrawVertices3D has already written out the indices when the draw comes here (a
// sheet: 4 vertices, 6 corners). There are two lists because the game fills two draws at the same time for glass
const uint32 MOST_CORNERS = 12;
struct sPart {
	uintptr key;
	uint32 first;
};
struct sPartBefore {
	uint32 tick, num;
	cVertex3D now[MOST_CORNERS];
};
static std::vector<sPart> gParts[2];
static int32 gPartList;
static std::unordered_map<uintptr, sPartBefore> gPartsBefore;

void
ReplayPart(uintptr key, int32 first, int32 list)
{
	if (first == 0)
		gParts[list].clear();
	if (key && gRecording) {
		const sPart p = { key, (uint32)first };
		gParts[list].push_back(p);
	}
}
void
ReplayPartList(int32 list)
{
	gPartList = list;
}

// Where the vertices of the draw were in the last tick
static void
GetPartsBefore(
	std::vector<cVertex3D> *out, const std::vector<sPart> &parts, const cVertex3D *vertices, uint32 numVertices)
{
	const uint32 tick = CityTick();
	out->assign(vertices, vertices + numVertices);
	if (gPartsBefore.size() > 1024)
		gPartsBefore.clear();
	for (uint32 i = 0; i < parts.size(); i++) {
		const uint32 first = parts[i].first, num = (i + 1 < parts.size() ? parts[i + 1].first : numVertices) - first;
		if (first >= numVertices || num > MOST_CORNERS)
			continue;
		sPartBefore &b = gPartsBefore[parts[i].key];
		const bool known =
			b.tick + 1 == tick && b.num == num && DistanceSqr(&b.now[0].x, &vertices[first].x) < JUMP * JUMP;
		if (known)
			for (uint32 k = 0; k < num; k++)
				(*out)[first + k] = b.now[k];
		for (uint32 k = 0; k < num; k++)
			b.now[k] = vertices[first + k];
		b.tick = tick;
		b.num = num;
	}
}

void
SubmitWorld(const gfx::State &state, const gfx::Constants &constants, uint32 primitive, const cVertex3D *vertices,
	uint32 numVertices, const uint16 *indices, uint32 numIndices)
{
	if (!gRecording) {
		DrawWorldNow(state, constants, primitive, vertices, numVertices, indices, numIndices);
		return;
	}
	sWorldDraw d;
	d.state = state;
	d.constants = constants;
	d.primitive = primitive;
	d.key = gKey;
	d.world = GetWorldMatrix();
	d.view = CurrentView();
	d.moves = gMoves;
	d.ground = gGround;
	memcpy(d.position, gMovePosition, sizeof(d.position));
	d.first = gNew->points.size();
	d.num = indices ? numIndices : numVertices;
	for (uint32 i = 0; i < d.num; i++)
		gNew->points.push_back(vertices[indices ? indices[i] : i]);
	d.before = -1;
	if (!gParts[gPartList].empty() && indices == nil) {
		static std::vector<cVertex3D> before;
		GetPartsBefore(&before, gParts[gPartList], vertices, numVertices);
		d.before = gNew->points.size();
		for (uint32 i = 0; i < d.num; i++)
			gNew->points.push_back(before[i]);
	}
	gNew->worlds.push_back(d);
	AddCommand(DRAW_WORLD, gNew->worlds.size() - 1);
}

void
KeepWater(gfx::Mesh *mesh, const gfx::WaterVertex *vertices, uint32 num)
{
	if (!gReplaying)
		return;
	const sWater w = { mesh, (uint32)gNew->waterVertices.size(), num };
	gNew->water.push_back(w);
	gNew->waterVertices.insert(gNew->waterVertices.end(), vertices, vertices + num);
}

static void
Clear(const sClearing &c)
{
	if (c.colour)
		gfx::ClearSurface(c.surface, 0, c.depth);
	else if (c.depth)
		gfx::ClearDepth(c.surface);
}

void
SubmitClear(gfx::Surface *surface, bool colour, bool depth)
{
	sClearing c = { surface, colour, depth };
	if (!gRecording) {
		Clear(c);
		return;
	}
	gNew->clears.push_back(c);
	AddCommand(CLEAR, gNew->clears.size() - 1);
}

// ----- the camera
struct sPose {
	cVuMatrix axes;
	float position[3];
}; // columns: the three axes

static void
GetPose(sPose *p, const sView &v)
{
	p->axes.SetIdentity();
	p->axes.right = v.axes[0];
	p->axes.up = v.axes[1];
	p->axes.at = v.axes[2];
	p->position[0] = v.position.x - v.offset.x;
	p->position[1] = v.position.y - v.offset.y;
	p->position[2] = v.position.z - v.offset.z;
}

static float
Dot3(const CVuVector &a, const CVuVector &b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

static bool
IsCut(const sView &from, const sView &to)
{
	sPose a, b;
	GetPose(&a, from);
	GetPose(&b, to);
	const float most = cosf(Min(CAMERA_TURN + GetMouseTurn() * 1.2f, MOUSE_TURN_MOST));
	return DistanceSqr(a.position, b.position) > CAMERA_JUMP * CAMERA_JUMP || Dot3(a.axes.at, b.axes.at) < most ||
		Dot3(a.axes.up, b.axes.up) < most;
}

// The game leaves out what its camera does not see. In between the camera still looks a little to where it came from,
// so more has to be there
static float gTurn;

float
ReplayWiden(float window)
{
	return gTurn == 0.0f ? window : tanf(Min(atanf(window) + gTurn, 1.5f));
}

static void
SetTurn(float turn)
{
	if (turn != gTurn) {
		gTurn = turn;
		RefreshCulling();
	}
}

void
ReplayScene()
{
	if (!gReplaying)
		return;
	gNew->camera = CurrentView();
	float turn = 0.0f;
	if (gOld->camera >= 0) {
		const sView &from = gOld->views[gOld->camera], &to = gNew->views[gNew->camera];
		if (!IsCut(from, to)) {
			sPose a, b;
			GetPose(&a, from);
			GetPose(&b, to);
			const float least = Min(Dot3(a.axes.at, b.axes.at), Dot3(a.axes.up, b.axes.up));
			turn = acosf(Clamp(least, -1.0f, 1.0f)) + 0.03f; // and a little for its way
		}
	}
	SetTurn(turn);
}

// ----- which draw of the last tick is the same
template<class T, class GetKey> static void
SortKeys(std::vector<sEntry> *out, const std::vector<T> &from, GetKey key)
{
	out->clear();
	for (uint32 i = 0; i < from.size(); i++)
		if (uint32 k = key(from[i])) {
			sEntry e = { k, (int32)i };
			out->push_back(e);
		}
	std::sort(out->begin(), out->end());
}

// As many with the same key as before: in their order. Otherwise, or if order says nothing (byPlace): the nearest pairs
// first, each only once
template<class Distance> static void
LinkKeys(std::vector<int32> *links, uint32 num, const std::vector<sEntry> &to, const std::vector<sEntry> &from,
	bool byPlace, Distance distance)
{
	struct sPair {
		float distance;
		int32 to, from;
		bool operator<(const sPair &b) const { return distance < b.distance; }
	};
	static std::vector<sPair> pairs;
	links->assign(num, -1);
	uint32 f = 0;
	for (uint32 t = 0, end; t < to.size(); t = end) {
		for (end = t; end < to.size() && to[end].key == to[t].key; end++)
			;
		while (f < from.size() && from[f].key < to[t].key)
			f++;
		uint32 last = f;
		while (last < from.size() && from[last].key == to[t].key)
			last++;
		if (last == f)
			continue;
		if (!byPlace && last - f == end - t) {
			for (uint32 i = 0; i < end - t; i++)
				(*links)[to[t + i].index] = from[f + i].index;
			continue;
		}
		if ((last - f) * (end - t) > 10000)
			continue;
		pairs.clear();
		for (uint32 i = t; i < end; i++)
			for (uint32 k = f; k < last; k++) {
				sPair p = { distance(to[i].index, from[k].index), to[i].index, from[k].index };
				if (p.distance < JUMP * JUMP)
					pairs.push_back(p);
			}
		std::sort(pairs.begin(), pairs.end());
		static std::vector<int32> used;
		used.clear();
		for (uint32 i = 0; i < pairs.size(); i++)
			if ((*links)[pairs[i].to] < 0 && std::find(used.begin(), used.end(), pairs[i].from) == used.end()) {
				(*links)[pairs[i].to] = pairs[i].from;
				used.push_back(pairs[i].from);
			}
	}
}

static const CVuVector &
MeshPosition(const sTick &t, int32 i)
{
	const sMeshDraw &d = t.meshes[i];
	return d.bones >= 0 ? *(const CVuVector *)&t.bones[d.bones + 12] : d.world.pos;
}

// A thing that is drawn with another model than in the last tick (a wheel at 20 m) still goes on from its old place.
// Without it the wheel stands for a tick where its car is only at the end of it
static void
LinkOtherModels()
{
	static std::vector<std::pair<uintptr, int32> > before;
	before.clear();
	for (uint32 i = 0; i < gNew->meshes.size(); i++) {
		const sMeshDraw &d = gNew->meshes[i];
		if (d.key == 0 || gMeshLinks[i] >= 0 || d.bones >= 0 || d.scale[0] * d.scale[1] * d.scale[2] == 0.0f)
			continue;
		if (before.empty()) {
			for (uint32 k = 0; k < gOld->meshes.size(); k++) {
				const sMeshDraw &old = gOld->meshes[k];
				if (old.key && old.bones < 0 && old.scale[0] * old.scale[1] * old.scale[2] != 0.0f)
					before.push_back(std::make_pair(old.thing, (int32)k));
			}
			std::sort(before.begin(), before.end());
		}
		const auto at = std::lower_bound(before.begin(), before.end(), std::make_pair(d.thing, (int32)0));
		if (at != before.end() && at->first == d.thing)
			gMeshLinks[i] = at->second;
	}
}

static void
Link()
{
	SortKeys(&gNew->meshKeys, gNew->meshes, [](const sMeshDraw &d) { return d.key; });
	SortKeys(&gNew->screenKeys, gNew->screens, [](const sScreenDraw &d) { return d.key; });
	SortKeys(&gNew->worldKeys, gNew->worlds, [](const sWorldDraw &d) { return d.key; });
	SortKeys(&gNew->spriteKeys, gNew->sprites, [](const sSprite &s) { return s.w != 0.0f ? s.key : (uintptr)0; });
	gRadarMoves = false;
	gCut = gNew->camera < 0 || gOld->camera < 0 || IsCut(gOld->views[gOld->camera], gNew->views[gNew->camera]);
	gMapMoves = gNew->map && gOld->map && gNew->camera < 0 && gOld->camera < 0;
	if (gMapMoves)
		LinkKeys(&gScreenLinks, gNew->screens.size(), gNew->screenKeys, gOld->screenKeys, false,
			[](int32, int32) { return 1e30f; });
	if (gCut)
		return;
	const sRadar &from = gOld->radar, &to = gNew->radar;
	gRadarMoves = from.there && to.there && memcmp(from.centre, to.centre, sizeof(to.centre)) == 0 &&
		memcmp(from.half, to.half, sizeof(to.half)) == 0 && fabsf(from.origin[0] - to.origin[0]) < CAMERA_JUMP &&
		fabsf(from.origin[1] - to.origin[1]) < CAMERA_JUMP && cosf(to.angle - from.angle) > cosf(MOUSE_TURN_MOST);
	LinkKeys(&gMeshLinks, gNew->meshes.size(), gNew->meshKeys, gOld->meshKeys, false,
		[](int32 a, int32 b) { return DistanceSqr(&MeshPosition(*gNew, a).x, &MeshPosition(*gOld, b).x); });
	LinkOtherModels();
	LinkKeys(&gScreenLinks, gNew->screens.size(), gNew->screenKeys, gOld->screenKeys, false,
		[](int32, int32) { return 1e30f; });
	LinkKeys(&gSpriteLinks, gNew->sprites.size(), gNew->spriteKeys, gOld->spriteKeys, false,
		[](int32 a, int32 b) { return DistanceSqr(gNew->sprites[a].world, gOld->sprites[b].world); });
	LinkKeys(&gWorldLinks, gNew->worlds.size(), gNew->worldKeys, gOld->worldKeys, true, [](int32 a, int32 b) {
		const sWorldDraw &x = gNew->worlds[a], &y = gOld->worlds[b];
		if (x.moves && y.moves)
			return DistanceSqr(x.position, y.position);
		if (x.moves != y.moves || x.num != y.num || x.primitive != y.primitive)
			return 1e30f;
		return DistanceSqr(&gNew->points[x.first].x, &gOld->points[y.first].x);
	});
}

// ----- in between. a: 0 the last tick, 1 this one
static float
Mix(float from, float to, float a)
{
	return from + (to - from) * a;
}

// The turn in a matrix whose columns do not stand at right angles, and the stretch that comes after it (matrix =
// stretch * turn): a wide wheel is turned, tilted and only then stretched along the axle
static bool
SplitStretch(cVuMatrix *turn, float (*stretch)[3], const cVuMatrix &m)
{
	const CVuVector *from[3] = { &m.right, &m.up, &m.at };
	CVuVector *to[3] = { &turn->right, &turn->up, &turn->at };
	float q[3][3], c[3][3];
	for (int32 i = 0; i < 3; i++) {
		q[i][0] = from[i]->x;
		q[i][1] = from[i]->y;
		q[i][2] = from[i]->z;
	}
	for (int32 step = 0;; step++) {
		// halfway to the matrix's inverse, transposed, until both are the same: the nearest turn
		for (int32 i = 0; i < 3; i++) {
			const float *u = q[(i + 1) % 3], *v = q[(i + 2) % 3];
			c[i][0] = u[1] * v[2] - u[2] * v[1];
			c[i][1] = u[2] * v[0] - u[0] * v[2];
			c[i][2] = u[0] * v[1] - u[1] * v[0];
		}
		const float volume = q[0][0] * c[0][0] + q[0][1] * c[0][1] + q[0][2] * c[0][2];
		if (!(fabsf(volume) > 1e-9f))
			return false; // flat
		float change = 0.0f;
		for (int32 i = 0; i < 3; i++)
			for (int32 k = 0; k < 3; k++) {
				const float next = 0.5f * (q[i][k] + c[i][k] / volume);
				change = Max(change, fabsf(next - q[i][k]));
				q[i][k] = next;
			}
		if (change < 1e-5f)
			break;
		if (step == 20)
			return false;
	}
	for (int32 i = 0; i < 3; i++) {
		to[i]->x = q[i][0];
		to[i]->y = q[i][1];
		to[i]->z = q[i][2];
		to[i]->w = 0.0f;
		for (int32 k = 0; k < 3; k++)
			stretch[i][k] = (&from[0]->x)[i] * q[0][k] + (&from[1]->x)[i] * q[1][k] + (&from[2]->x)[i] * q[2][k];
	}
	return true;
}

// Turns and moves; the lengths of the columns are kept. Columns that do not stand at right angles: the turn and the
// stretch each for itself
static void
MixRotation(cVuMatrix *out, const cVuMatrix &from, const cVuMatrix &to, float a, bool split = true)
{
	const CVuVector *columns[2][3] = { { &from.right, &from.up, &from.at }, { &to.right, &to.up, &to.at } };
	CVuVector *result[3] = { &out->right, &out->up, &out->at };
	float unit[2][3][3], length[2][3], q[2][4];
	bool good = true;
	for (int32 m = 0; m < 2; m++) {
		float (*u)[3] = unit[m];
		for (int32 c = 0; c < 3; c++) {
			const CVuVector &v = *columns[m][c];
			length[m][c] = sqrtf(Dot3(v, v));
			if (!(length[m][c] > 1e-8f)) {
				good = false;
				break;
			}
			u[c][0] = v.x / length[m][c];
			u[c][1] = v.y / length[m][c];
			u[c][2] = v.z / length[m][c];
		}
		if (!good)
			break;
#define DOT(p, r) (u[p][0] * u[r][0] + u[p][1] * u[r][1] + u[p][2] * u[r][2])
		if (fabsf(DOT(0, 1)) > 0.02f || fabsf(DOT(0, 2)) > 0.02f || fabsf(DOT(1, 2)) > 0.02f) {
			good = false;
			break;
		}
		float side = u[0][0] * (u[1][1] * u[2][2] - u[1][2] * u[2][1]) -
			u[0][1] * (u[1][0] * u[2][2] - u[1][2] * u[2][0]) + u[0][2] * (u[1][0] * u[2][1] - u[1][1] * u[2][0]);
		if (side < 0.0f) { // a mirror: the first axis the other way round
			length[m][0] = -length[m][0];
			for (int32 k = 0; k < 3; k++)
				u[0][k] = -u[0][k];
		}
		// u[column][row] -> quaternion
		float trace = u[0][0] + u[1][1] + u[2][2], *p = q[m];
		if (trace > 0.0f) {
			float s = sqrtf(trace + 1.0f) * 2.0f;
			p[3] = s * 0.25f;
			p[0] = (u[1][2] - u[2][1]) / s;
			p[1] = (u[2][0] - u[0][2]) / s;
			p[2] = (u[0][1] - u[1][0]) / s;
		} else {
			int32 i = u[0][0] > u[1][1] ? (u[0][0] > u[2][2] ? 0 : 2) : (u[1][1] > u[2][2] ? 1 : 2), j = (i + 1) % 3,
				  k = (i + 2) % 3;
			float s = sqrtf(Max(1.0f + u[i][i] - u[j][j] - u[k][k], 1e-12f)) * 2.0f;
			p[i] = s * 0.25f;
			p[3] = (u[j][k] - u[k][j]) / s;
			p[j] = (u[i][j] + u[j][i]) / s;
			p[k] = (u[i][k] + u[k][i]) / s;
		}
	}
	cVuMatrix turns[2];
	float stretch[2][3][3];
	if (!good && split && SplitStretch(&turns[0], stretch[0], from) && SplitStretch(&turns[1], stretch[1], to)) {
		cVuMatrix turn;
		MixRotation(&turn, turns[0], turns[1], a, false);
		const CVuVector *t[3] = { &turn.right, &turn.up, &turn.at };
		for (int32 c = 0; c < 3; c++) {
			for (int32 i = 0; i < 3; i++)
				(&result[c]->x)[i] = Mix(stretch[0][i][0], stretch[1][i][0], a) * t[c]->x +
					Mix(stretch[0][i][1], stretch[1][i][1], a) * t[c]->y +
					Mix(stretch[0][i][2], stretch[1][i][2], a) * t[c]->z;
			result[c]->w = columns[1][c]->w;
		}
		return;
	}
	if (!good || (length[0][0] < 0.0f) != (length[1][0] < 0.0f)) {
		for (int32 c = 0; c < 3; c++) {
			result[c]->x = Mix(columns[0][c]->x, columns[1][c]->x, a);
			result[c]->y = Mix(columns[0][c]->y, columns[1][c]->y, a);
			result[c]->z = Mix(columns[0][c]->z, columns[1][c]->z, a);
			result[c]->w = columns[1][c]->w;
		}
		return;
	}
	float cosine = q[0][0] * q[1][0] + q[0][1] * q[1][1] + q[0][2] * q[1][2] + q[0][3] * q[1][3], sign = 1.0f;
	if (cosine < 0.0f) {
		cosine = -cosine;
		sign = -1.0f;
	}
	float w0 = 1.0f - a, w1 = a;
	if (cosine < 0.999f) {
		float angle = acosf(cosine), s = sinf(angle);
		w0 = sinf(angle * w0) / s;
		w1 = sinf(angle * w1) / s;
	}
	float p[4], size = 0.0f;
	for (int32 i = 0; i < 4; i++) {
		p[i] = q[0][i] * w0 + q[1][i] * w1 * sign;
		size += p[i] * p[i];
	}
	size = 1.0f / sqrtf(size);
	const float x = p[0] * size, y = p[1] * size, z = p[2] * size, w = p[3] * size;
	const float r[3][3] = { { 1.0f - 2.0f * (y * y + z * z), 2.0f * (x * y + z * w), 2.0f * (x * z - y * w) },
		{ 2.0f * (x * y - z * w), 1.0f - 2.0f * (x * x + z * z), 2.0f * (y * z + x * w) },
		{ 2.0f * (x * z + y * w), 2.0f * (y * z - x * w), 1.0f - 2.0f * (x * x + y * y) } };
	for (int32 c = 0; c < 3; c++) {
		const float l = Mix(length[0][c], length[1][c], a);
		result[c]->x = r[c][0] * l;
		result[c]->y = r[c][1] * l;
		result[c]->z = r[c][2] * l;
		result[c]->w = columns[1][c]->w;
	}
}

static std::vector<sView> gViews; // those of the new tick, for the picture that is drawn
static std::vector<cVuMatrix> gViewMatrices;

static void
MultiplyScreen(float *out, const cVuMatrix &view, const cVuMatrix &world)
{
	const float *a = &view.right.x, *b = &world.right.x;
	for (int32 i = 0; i < 16; i += 4)
		for (int32 k = 0; k < 4; k++)
			out[i + k] = a[k] * b[i] + a[4 + k] * b[i + 1] + a[8 + k] * b[i + 2] + a[12 + k] * b[i + 3];
}

static void
SetScreenMatrix(gfx::Constants *c, int32 view, const cVuMatrix &world)
{
	MultiplyScreen(c->toScreen, gViewMatrices[view], world);
}

// A camera that turns about the player goes along an arc. On the straight way between two ticks it would come closer to
// him and go away again with every quick turn. How far along its axis is the point that it turns about? 0: straight
static float
GetTurningDistance(const sPose &p, const sPose &q)
{
	static const float LEAST = 0.01f, FAREST = 15.0f; // 0.01: 6 degrees
	float turned = 0.0f, moved = 0.0f;
	for (int32 i = 0; i < 3; i++) {
		const float d = (&q.axes.at.x)[i] - (&p.axes.at.x)[i];
		turned += d * d;
		moved += d * (q.position[i] - p.position[i]);
	}
	const float distance = turned > LEAST ? -moved / turned : 0.0f;
	return fabsf(distance) < FAREST ? distance : 0.0f;
}

static void
MoveViews(float a)
{
	const sView &from = gOld->views[gOld->camera], &to = gNew->views[gNew->camera];
	sPose p, q, r;
	GetPose(&p, from);
	GetPose(&q, to);
	MixRotation(&r.axes, p.axes, q.axes, a);
	const float distance = GetTurningDistance(p, q);
	for (int32 i = 0; i < 3; i++)
		r.position[i] =
			Mix(p.position[i] + (&p.axes.at.x)[i] * distance, q.position[i] + (&q.axes.at.x)[i] * distance, a) -
			(&r.axes.at.x)[i] * distance;
	for (uint32 i = 0; i < gViews.size(); i++) {
		sView &v = gViews[i];
		sPose own;
		GetPose(&own, v);
		if (DistanceSqr(own.position, q.position) > 0.01f || Dot3(own.axes.at, q.axes.at) < 0.9999f ||
			Dot3(own.axes.up, q.axes.up) < 0.9999f)
			continue; // another camera
		v.axes[0] = r.axes.right;
		v.axes[1] = r.axes.up;
		v.axes[2] = r.axes.at;
		v.position =
			CVuVector(r.position[0] + v.offset.x, r.position[1] + v.offset.y, r.position[2] + v.offset.z, 1.0f);
		if (v.width == to.width && v.height == to.height && from.width < to.width * 1.5f &&
			to.width < from.width * 1.5f)
			v.width = Mix(from.width, to.width, a);
	}
}

static void
MixViews(float a)
{
	gViews = gNew->views;
	if (!(gCut || a >= 1.0f))
		MoveViews(a);
	gViewMatrices.resize(gViews.size());
	for (uint32 i = 0; i < gViews.size(); i++)
		GetScreenMatrix(&gViewMatrices[i], gViews[i]);
}

static void
GetPivot(float *out, const cVuMatrix &world, const float *p)
{
	out[0] = world.right.x * p[0] + world.up.x * p[1] + world.at.x * p[2] + world.pos.x;
	out[1] = world.right.y * p[0] + world.up.y * p[1] + world.at.y * p[2] + world.pos.y;
	out[2] = world.right.z * p[0] + world.up.z * p[1] + world.at.z * p[2] + world.pos.z;
}

// The place of the old draw for the model of the new one: models have their own scale and middle
static cVuMatrix
GetOldWorld(const sMeshDraw &old, const sMeshDraw &d)
{
	cVuMatrix world = old.world;
	if (old.mesh == d.mesh || d.bones >= 0)
		return world;
	CVuVector *columns[3] = { &world.right, &world.up, &world.at };
	for (int32 i = 0; i < 3; i++) {
		const float factor = d.scale[i] / old.scale[i];
		columns[i]->x *= factor;
		columns[i]->y *= factor;
		columns[i]->z *= factor;
	}
	float from[3], to[3];
	GetPivot(from, old.world, old.pivot);
	GetPivot(to, world, d.pivot);
	world.pos.x += from[0] - to[0];
	world.pos.y += from[1] - to[1];
	world.pos.z += from[2] - to[2];
	return world;
}

// The waves between two ticks. mesh: of this tick; any other one is returned as it is
static std::vector<gfx::Mesh *> gWaterNow; // those of the picture that is drawn, for each of gNew->water
static gfx::Mesh *
WaterBetween(gfx::Mesh *mesh, float a)
{
	uint32 n = 0;
	while (n < gNew->water.size() && gNew->water[n].mesh != mesh)
		n++;
	if (n == gNew->water.size() || gOld->water.size() != gNew->water.size() || gOld->water[n].num != gNew->water[n].num)
		return mesh;
	if (gWaterNow[n])
		return gWaterNow[n];
	static std::vector<gfx::WaterVertex> vertices;
	const uint32 num = gNew->water[n].num;
	const gfx::WaterVertex *from = &gOld->waterVertices[gOld->water[n].first],
						   *to = &gNew->waterVertices[gNew->water[n].first];
	float shift[2];
	for (int32 k = 0; k < 2; k++) { // the texture goes on by a little, and back by 1 from time to time
		const float step = to->uv[k] - from->uv[k];
		shift[k] = (step - roundf(step)) * (a - 1.0f);
	}
	vertices.assign(to, to + num);
	for (uint32 i = 0; i < num; i++) {
		for (int32 k = 0; k < 3; k++) {
			vertices[i].position[k] = Mix(from[i].position[k], to[i].position[k], a);
			vertices[i].normal[k] = Mix(from[i].normal[k], to[i].normal[k], a);
		}
		for (int32 k = 0; k < 2; k++)
			vertices[i].uv[k] += shift[k];
	}
	gWaterNow[n] = MakeWaterMesh(&vertices[0], num);
	LaterDestroyMesh(gWaterNow[n]); // after this tick
	return gWaterNow[n];
}

static void
ReplayMesh(sMeshDraw &d, int32 link, float a)
{
	static float bones[gfx::MAX_BONES * 16];
	gfx::Constants &c = d.constants; // not copied, there are thousands: toScreen and bones are set each time
	if (d.bones >= 0)
		c.bones = &gNew->bones[d.bones];
	if (gCut || a >= 1.0f)
		memcpy(c.toScreen, d.toScreen, sizeof(c.toScreen));
	else {
		const sView &view = gNew->views[d.view];
		cVuMatrix world = d.world;
		if (link >= 0 || d.from >= 0) {
			const sMeshDraw &old = d.from >= 0 ? d : gOld->meshes[link];
			const cVuMatrix oldWorld = d.from >= 0 ? gNew->movers[d.from] : GetOldWorld(old, d);
			const CVuVector &offset = d.from >= 0 ? view.offset : gOld->views[old.view].offset;
			const float shift[3] = { view.offset.x - offset.x, view.offset.y - offset.y,
				view.offset.z - offset.z }; // the origin of the coordinates may have changed
			if (d.bones >= 0) {
				const float *to = c.bones, *from = &gOld->bones[old.bones];
				const float first[3] = { from[12] + shift[0], from[13] + shift[1], from[14] + shift[2] };
				if (old.constants.numBones == c.numBones && DistanceSqr(first, to + 12) < JUMP * JUMP) {
					// every vertex goes straight from one place to the other, so the parts of the body stay together
					const uint32 num = Min(c.numBones, (uint32)gfx::MAX_BONES);
					for (uint32 i = 0; i < num * 16; i++)
						bones[i] =
							Mix(from[i] + ((i & 15) >= 12 && (i & 15) < 15 ? shift[(i & 15) - 12] : 0.0f), to[i], a);
					c.bones = bones;
				}
			} else {
				// the frame goes straight, the model turns around it: its own middle may lie beside (wheels of bikes)
				float from[3], to[3], turned[3];
				GetPivot(from, oldWorld, d.pivot);
				GetPivot(to, d.world, d.pivot);
				for (int32 i = 0; i < 3; i++)
					from[i] += shift[i];
				if (DistanceSqr(from, to) < JUMP * JUMP) {
					if (memcmp((void *)&oldWorld, (void *)&d.world, 48) != 0)
						MixRotation(&world, oldWorld, d.world, a);
					world.pos.x = world.pos.y = world.pos.z = 0.0f;
					GetPivot(turned, world, d.pivot);
					world.pos.x = Mix(from[0], to[0], a) - turned[0];
					world.pos.y = Mix(from[1], to[1], a) - turned[1];
					world.pos.z = Mix(from[2], to[2], a) - turned[2];
				}
			}
		}
		SetScreenMatrix(&c, d.view, world);
	}
	gfx::DrawMesh(d.state, d.stages, c, !gCut && a < 1.0f && d.key == 0 ? WaterBetween(d.mesh, a) : d.mesh, d.part);
}

static void
MixColour(cVertex3D *out, const cVertex3D &from, const cVertex3D &to, float a)
{
	out->r = (uint8)(Mix(from.r, to.r, a) + 0.5f);
	out->g = (uint8)(Mix(from.g, to.g, a) + 0.5f);
	out->b = (uint8)(Mix(from.b, to.b, a) + 0.5f);
	out->a = (uint8)(Mix(from.a, to.a, a) + 0.5f);
}

static void
ReplayWorld(const sWorldDraw &d, int32 link, float a)
{
	static std::vector<cVertex3D> moved;
	const cVertex3D *points = &gNew->points[d.first];
	uint32 num = d.num;
	gfx::Constants c = d.constants;
	if (!gCut && a < 1.0f) {
		cVuMatrix world = d.world;
		if (d.before >= 0) {
			const cVertex3D *from = &gNew->points[d.before];
			moved.assign(points, points + d.num);
			for (uint32 i = 0; i < d.num; i++) {
				moved[i].x = Mix(from[i].x, points[i].x, a);
				moved[i].y = Mix(from[i].y, points[i].y, a);
				moved[i].z = Mix(from[i].z, points[i].z, a);
				MixColour(&moved[i], from[i], points[i], a);
			}
			points = &moved[0];
		} else if (link >= 0) {
			const sWorldDraw &old = gOld->worlds[link];
			if (!d.moves && memcmp((void *)&old.world, (void *)&d.world, sizeof(d.world)) != 0 &&
				DistanceSqr(&old.world.pos.x, &d.world.pos.x) < JUMP * JUMP) {
				MixRotation(&world, old.world, d.world, a);
				world.pos.x = Mix(old.world.pos.x, d.world.pos.x, a);
				world.pos.y = Mix(old.world.pos.y, d.world.pos.y, a);
				world.pos.z = Mix(old.world.pos.z, d.world.pos.z, a);
			}
			moved.assign(points, points + d.num);
			if (d.ground >= 0 && old.ground >= 0) {
				const sVertexLong *v;
				num = CShadows::CastBetween(gOld->grounds[old.ground], gNew->grounds[d.ground], a, &v);
				if (num == 0)
					return;
				moved.assign(num, points[0]); // all have the same colour
				for (uint32 i = 0; i < num; i++) {
					moved[i].SetPos(v[i].x, v[i].y, v[i].z);
					moved[i].u = v[i].u;
					moved[i].v = v[i].v;
				}
			} else if (d.moves) {
				const float x = (old.position[0] - d.position[0]) * (1.0f - a),
							y = (old.position[1] - d.position[1]) * (1.0f - a),
							z = (old.position[2] - d.position[2]) * (1.0f - a);
				for (uint32 i = 0; i < d.num; i++) {
					moved[i].x += x;
					moved[i].y += y;
					moved[i].z += z;
				}
			} else {
				const cVertex3D *from = &gOld->points[old.first];
				for (uint32 i = 0; i < d.num; i++) {
					if (DistanceSqr(&from[i].x, &points[i].x) > JUMP * JUMP)
						continue;
					moved[i].x = Mix(from[i].x, points[i].x, a);
					moved[i].y = Mix(from[i].y, points[i].y, a);
					moved[i].z = Mix(from[i].z, points[i].z, a);
					MixColour(&moved[i], from[i], points[i], a);
				}
			}
			points = &moved[0];
		}
		SetScreenMatrix(&c, d.view, world);
	}
	DrawWorldNow(d.state, c, d.primitive, points, num, nil, 0);
}

// A sprite was made for the place of its point on the screen: goes with it and gets larger or smaller with the distance
static void
MoveSprite(gfx::ScreenVertex *v, uint32 num, const sSprite &s, int32 link, const cVuMatrix &toScreen, float limit,
	float factor, float a)
{
	if (s.w < 0.0f) {
		if (link < 0 || gOld->sprites[link].w >= 0.0f)
			return;
		const float x = gOld->sprites[link].x - s.x, y = gOld->sprites[link].y - s.y;
		if (fabsf(x) < 100.0f && fabsf(y) < 100.0f) // else another drop in the same place of the memory
			for (uint32 i = 0; i < num; i++) {
				v[i].x += x * (1.0f - a);
				v[i].y += y * (1.0f - a);
			}
		return;
	}
	float p[3] = { s.world[0], s.world[1], s.world[2] };
	if (link >= 0 && gOld->sprites[link].w > 0.0f) {
		const float *from = gOld->sprites[link].world;
		if (DistanceSqr(from, p) < JUMP * JUMP)
			for (int32 i = 0; i < 3; i++)
				p[i] = Mix(from[i], p[i], a);
	}
	const CVuVector q = toScreen * CVuVector(p[0], p[1], p[2], 1.0f);
	if (q.w < 0.2f || s.w < 0.2f)
		return;
	const float x = q.x / q.w, y = q.y / q.w, size = s.flare == 1.0f ? s.w / q.w : 1.0f;
	const float centreX = FAKERSL_PICTURE_WIDTH * 0.5f, centreY = FAKERSL_PICTURE_HEIGHT * 0.5f;
	const float oldX = centreX + (s.x - centreX) * s.flare, oldY = centreY + (s.y - centreY) * s.flare;
	const float newX = centreX + (x - centreX) * s.flare, newY = centreY + (y - centreY) * s.flare;
	for (uint32 i = 0; i < num; i++) {
		v[i].x = newX + (v[i].x - oldX) * size;
		v[i].y = newY + (v[i].y - oldY) * size;
		const float inverse = (v[i].z * 16.0f - limit) /
			factor; // 1 / distance that the depth was made from: not always that of the point
		if (inverse > 1e-6f && inverse < 10.0f) {
			const float distance = Max(1.0f / inverse + q.w - s.w, 0.1f);
			v[i].z = Clamp((limit + factor / distance) * (1.0f / 16.0f), 0.0f, 16777215.0f);
		}
	}
}

struct sRadarPoint {
	float x, y, s, t;
}; // in the circle with the radius 1; y goes up

// What is left of a tile in the square that the game itself cuts it to (GetDistToPlane)
static uint32
CutTile(sRadarPoint *out, const sRadarPoint *tile) // room for 8
{
	const float EDGE = 0.99f;
	sRadarPoint buffers[2][8];
	memcpy(buffers[0], tile, 4 * sizeof(*tile));
	uint32 num = 4;
	for (int32 side = 0; side < 4; side++) {
		const sRadarPoint *in = buffers[side & 1];
		sRadarPoint *to = buffers[~side & 1];
		uint32 n = 0;
		for (uint32 i = 0; i < num; i++) {
			const sRadarPoint &p = in[i], &q = in[(i + 1) % num];
			const float sign = side & 1 ? -1.0f : 1.0f;
			const float dp = EDGE - sign * (side < 2 ? p.x : p.y), dq = EDGE - sign * (side < 2 ? q.x : q.y);
			if (dp >= 0.0f)
				to[n++] = p;
			if ((dp >= 0.0f) != (dq >= 0.0f)) {
				const float t = dp / (dp - dq);
				const sRadarPoint cut = { Mix(p.x, q.x, t), Mix(p.y, q.y, t), Mix(p.s, q.s, t), Mix(p.t, q.t, t) };
				to[n++] = cut;
			}
		}
		num = n;
	}
	memcpy(out, buffers[0], num * sizeof(*out));
	return num;
}

static void
ReplayTile(const sScreenDraw &d, float a)
{
	const sRadar &from = gOld->radar, &to = gNew->radar;
	const sRadarTile &tile = gNew->tiles[d.tile];
	const float turn = to.angle - from.angle, angle = to.angle - atan2f(sinf(turn), cosf(turn)) * (1.0f - a);
	const float s = sinf(angle), c = cosf(angle), scale = 1.0f / Mix(from.range, to.range, a);
	sRadarPoint corners[4], points[8];
	for (int32 i = 0; i < 4; i++) { // as CRadar::TransformRealWorldPointToRadarSpace
		const float x = (tile.world[i][0] - Mix(from.origin[0], to.origin[0], a)) * scale;
		const float y = (tile.world[i][1] - Mix(from.origin[1], to.origin[1], a)) * scale;
		corners[i].x = c * x + s * y;
		corners[i].y = -s * x + c * y;
		corners[i].s = tile.uv[i][0];
		corners[i].t = tile.uv[i][1];
	}
	const uint32 num = CutTile(points, corners);
	if (num < 3)
		return;
	gfx::ScreenVertex vertices[8];
	for (uint32 i = 0; i < num; i++) {
		vertices[i] = gNew->vertices[d.first];
		vertices[i].x = to.centre[0] + points[i].x * to.half[0];
		vertices[i].y = to.centre[1] - points[i].y * to.half[1];
		vertices[i].s = points[i].s;
		vertices[i].t = points[i].t;
	}
	gfx::DrawScreen(d.state, d.primitive, vertices, num, nil, 0);
}

static float
	gSpriteLayers; // how often the sprites cover the whole picture, all pictures of the tick together, for Report

static void
ReplayScreen(const sScreenDraw &d, int32 link, float a, const cVuMatrix &toScreen, float limit, float factor)
{
	static std::vector<gfx::ScreenVertex> moved;
	const gfx::ScreenVertex *vertices = &gNew->vertices[d.first];
	if (link >= 0 && (d.key & 0xFFFF) >= KEY_BLIPS && (d.key & 0xFFFF) < KEY_BLIPS + NUM_BLIP_KEYS) {
		const sScreenDraw &old = gOld->screens[link];
		const float *half = gNew->radar.half;
		if (!gMapMoves &&
			(!gRadarMoves || fabsf(gOld->vertices[old.first].x - vertices->x) > 0.5f * half[0] ||
				fabsf(gOld->vertices[old.first].y - vertices->y) > 0.5f * half[1])) // has got another target
			link = -1;
	}
	const bool clouds =
		d.sprites >= 0 && gNew->sprites[d.sprites].key >= KEY_CLOUDS && gNew->sprites[d.sprites].key < KEY_CLOUDS_END;
	const bool moves = a < 1.0f && (gCut ? gMapMoves && link >= 0 : d.sprites >= 0 || link >= 0);
	if (moves || clouds)
		moved.assign(vertices, vertices + d.num);
	if (moves) {
		if (d.sprites >= 0) {
			for (uint32 i = 0; i < d.num / d.perSprite; i++) {
				const sSprite &s = gNew->sprites[d.sprites + i];
				if (s.w != 0.0f)
					MoveSprite(&moved[i * d.perSprite], d.perSprite, s, gSpriteLinks[d.sprites + i], toScreen, limit,
						factor, a);
			}
		} else if (gOld->screens[link].num == d.num) {
			const gfx::ScreenVertex *from = &gOld->vertices[gOld->screens[link].first];
			for (uint32 i = 0; i < d.num; i++) {
				moved[i].x = Mix(from[i].x, vertices[i].x, a);
				moved[i].y = Mix(from[i].y, vertices[i].y, a);
				for (int32 k = 0; k < 4; k++)
					moved[i].colour[k] = (gfx::Byte)(Mix(from[i].colour[k], vertices[i].colour[k], a) + 0.5f);
			}
		}
	}
	if (clouds)
		for (uint32 i = 0; i < d.num / d.perSprite; i++) {
			const sSprite &s = gNew->sprites[d.sprites + i];
			float visible = s.visible;
			if (moves) {
				const int32 before = gSpriteLinks[d.sprites + i];
				visible = Min(CloudVisible(&moved[i * d.perSprite], d.perSprite),
					Mix(before >= 0 ? gOld->sprites[before].visible : 0.0f, s.visible, a));
			}
			FadeCloud(&moved[i * d.perSprite], d.perSprite, s.key, visible);
		}
	if (moves || clouds)
		vertices = &moved[0];
	if (d.sprites >= 0)
		for (uint32 i = 0; i + d.perSprite <= d.num; i += d.perSprite) {
			float left = vertices[i].x, right = left, top = vertices[i].y, bottom = top;
			for (uint32 k = 1; k < d.perSprite; k++) {
				left = Min(left, vertices[i + k].x);
				right = Max(right, vertices[i + k].x);
				top = Min(top, vertices[i + k].y);
				bottom = Max(bottom, vertices[i + k].y);
			}
			const float width = Min(right, FAKERSL_PICTURE_WIDTH * 1.0f) - Max(left, 0.0f),
						height = Min(bottom, FAKERSL_PICTURE_HEIGHT * 1.0f) - Max(top, 0.0f);
			if (width > 0.0f && height > 0.0f)
				gSpriteLayers += width * height / (FAKERSL_PICTURE_WIDTH * FAKERSL_PICTURE_HEIGHT * 1.0f);
		}
	gfx::DrawScreen(
		d.state, d.primitive, vertices, d.num, d.indexed ? &gNew->indices[d.firstIndex] : nil, d.numIndices);
}

// The game leaves out whole models. Of those that remain many parts do not lie in the picture: the box of each one is
// compared with the edges of the picture and with the near plane
struct sEdges {
	float plane[5][4], size[5][3];
}; // inside: plane * (x, y, z, 1) >= 0. size: its absolute values

static void
GetEdges(sEdges *e, const float *m, float width, float height)
{
	for (int32 i = 0; i < 4; i++) {
		const float x = m[i * 4], y = m[i * 4 + 1], w = m[i * 4 + 3];
		e->plane[0][i] = x + 2.0f * w; // two pixels of room
		e->plane[1][i] = (width + 2.0f) * w - x;
		e->plane[2][i] = y + 2.0f * w;
		e->plane[3][i] = (height + 2.0f) * w - y;
		e->plane[4][i] = w;
	}
	for (int32 k = 0; k < 5; k++)
		for (int32 i = 0; i < 3; i++)
			e->size[k][i] = fabsf(e->plane[k][i]);
}

static bool
IsOutside(const sEdges &e, const float *centre, const float *half)
{
	for (int32 k = 0; k < 5; k++) {
		const float *p = e.plane[k], *s = e.size[k];
		if (p[0] * centre[0] + p[1] * centre[1] + p[2] * centre[2] + p[3] + s[0] * half[0] + s[1] * half[1] +
				s[2] * half[2] <
			0.0f)
			return true;
	}
	return false;
}

static void
GetBoxes() // once for all pictures of the tick
{
	for (uint32 i = 0; i < gNew->city.size(); i++) {
		sCityDraw &d = gNew->city[i];
		const float (*rows)[4] = gNew->cityConstants[d.constants].rows; // scale, offset
		for (int32 k = 0; k < 3; k++) {
			d.centre[k] = (d.range.low[k] + d.range.high[k]) * 0.5f * rows[0][k] + rows[1][k];
			d.half[k] = (d.range.high[k] - d.range.low[k]) * 0.5f * fabsf(rows[0][k]);
		}
	}
}

// The city: the order counts only for what is mixed with the picture and for layers. All others with one look become
// one draw, where the first of them was. Once for all pictures of the tick
static std::vector<sCommand> gCommands; // what is drawn, in this order
static std::vector<sJoined> gJoined;
static std::vector<int32>
	gSameView; // views of one camera that differ only in the origin of the coordinates: the first of them
static std::vector<float> gPageMatrices; // 16 for each page of each view
struct sItem {
	const uint16 *indices;
	uint32 num, base;
	int32 joined;
};
static std::vector<sItem> gItems;

static bool
IsSameCamera(const sView &a, const sView &b)
{
	return memcmp((const void *)&a.viewport, (const void *)&b.viewport, sizeof(a.viewport)) == 0 &&
		memcmp((const void *)a.axes, (const void *)b.axes, sizeof(a.axes)) == 0 &&
		memcmp(&a.width, &b.width, 4 * sizeof(float)) == 0 &&
		fabsf(a.position.x - a.offset.x - b.position.x + b.offset.x) < 0.01f &&
		fabsf(a.position.y - a.offset.y - b.position.y + b.offset.y) < 0.01f &&
		fabsf(a.position.z - a.offset.z - b.position.z + b.offset.z) < 0.01f;
}

static void
GetPageMatrices() // for gViewMatrices
{
	const uint32 numPages = CityNumPages(), numViews = gNew->views.size();
	gPageMatrices.resize(numViews * numPages * 16);
	for (uint32 v = 0; v < numViews; v++) {
		if (gSameView[v] != (int32)v)
			continue;
		const CVuVector &offset = gNew->views[v].offset;
		for (uint32 k = 0; k < numPages; k++) {
			float origin[3];
			CityPage(k, origin);
			cVuMatrix page;
			page.right = CVuVector(1.0f, 0.0f, 0.0f, 0.0f);
			page.up = CVuVector(0.0f, 1.0f, 0.0f, 0.0f);
			page.at = CVuVector(0.0f, 0.0f, 1.0f, 0.0f);
			page.pos = CVuVector(origin[0] + offset.x, origin[1] + offset.y, origin[2] + offset.z, 1.0f);
			MultiplyScreen(&gPageMatrices[(v * numPages + k) * 16], gViewMatrices[v], page);
		}
	}
}

enum { NUM_SLOTS = 4096 };
static struct sSlot {
	uint64 key;
	uint32 turn;
	int32 joined;
} gSlots[NUM_SLOTS]; // look, page, camera, constants -> gJoined
static uint32 gSlotTurn;
static int32 gInsertAt; // where the joined ones come in: with the first of them after a clearing

static sSlot *
FindSlot(uint64 key)
{
	uint32 at = (key * 0x9E3779B97F4A7C15ull) >> 52;
	for (uint32 i = 0; i < 32; i++, at = (at + 1) % NUM_SLOTS)
		if (gSlots[at].turn != gSlotTurn || gSlots[at].key == key)
			return &gSlots[at];
	return nil; // full: this one is drawn alone
}

static void
AddItem(int32 look, int32 place, int32 constants, int32 view, int32 page, bool free, const sItem &from)
{
	int32 number = -1;
	sSlot *slot = nil;
	if (free) {
		const uint64 key = (uint64)look << 32 | (uint64)(constants & 0xFFF) << 16 | (view & 0xFF) << 8 | page;
		slot = FindSlot(key);
		if (slot && slot->turn == gSlotTurn)
			number = slot->joined;
		else if (slot) {
			slot->key = key;
			slot->turn = gSlotTurn;
			slot->joined = gJoined.size();
		}
	} else if (!gCommands.empty() && gCommands.back().kind == DRAW_JOINED) {
		const sJoined &j = gJoined[gCommands.back().index];
		if (j.first == 0 && j.look == look && j.page == page && j.constants == constants &&
			gSameView[gNew->places[j.place].view] == view)
			number = gCommands.back().index; // first is 1 for those that are free, until all are known
	}
	if (number < 0) {
		number = gJoined.size();
		const sJoined j = { look, place, constants, page, free ? 1u : 0u, 0 };
		gJoined.push_back(j);
		const sCommand joined = { DRAW_JOINED, (uint32)number };
		if (free) {
			if (gInsertAt < 0)
				gInsertAt = gCommands.size();
			gCommands.insert(gCommands.begin() + gInsertAt++, joined);
		} else
			gCommands.push_back(joined);
	}
	gJoined[number].num += from.num;
	gItems.push_back(from);
	gItems.back().joined = number;
}

static uint16 *AddIndices(uint16 *to, const uint16 *from, uint32 num, uint32 base);

static void
JoinCity()
{
	gCommands.clear();
	gJoined.clear();
	gItems.clear();
	gSameView.clear();
	if (CityNumPages() == 0) {
		gCommands = gNew->commands;
		return;
	}
	const uint32 numPages = CityNumPages(), numViews = gNew->views.size();
	for (uint32 i = 0; i < numViews; i++) {
		uint32 k = 0;
		while (k < i && !(gSameView[k] == (int32)k && IsSameCamera(gNew->views[k], gNew->views[i])))
			k++;
		gSameView.push_back(k);
	}
	// What is outside of the picture at the start, in the middle and at the end of the way of the camera is left out
	// for all pictures
	static std::vector<float> widths; // and heights
	widths.assign(numViews * 2, 0.0f);
	for (uint32 i = 0; i < gNew->places.size(); i++) {
		float *w = &widths[gSameView[gNew->places[i].view] * 2];
		w[0] = Max(w[0], gNew->places[i].width);
		w[1] = Max(w[1], gNew->places[i].height);
	}
	static std::vector<sEdges> edges;
	const int32 numTimes = gCut ? 1 : 3;
	edges.resize(numViews * numPages * 3);
	for (int32 t = 0; t < numTimes; t++) {
		MixViews(1.0f - t * 0.5f);
		GetPageMatrices();
		for (uint32 v = 0; v < numViews; v++)
			for (uint32 k = 0; k < numPages && gSameView[v] == (int32)v; k++)
				GetEdges(&edges[(v * numPages + k) * 3 + t], &gPageMatrices[(v * numPages + k) * 16], widths[v * 2],
					widths[v * 2 + 1]);
	}
	gInsertAt = -1;
	gSlotTurn++;
	for (uint32 i = 0; i < gNew->commands.size(); i++) {
		const sCommand &c = gNew->commands[i];
		if (c.kind == CLEAR) {
			gInsertAt = -1;
			gSlotTurn++;
		}
		if (c.kind == DRAW_KEPT) {
			const sKeptUse &use = gNew->kept[c.index];
			const sKeptModel &m = *use.model;
			const int32 view = gSameView[gNew->places[use.place].view];
			const sEdges *e = &edges[(view * numPages + m.page) * 3];
			for (uint32 k = 0; k < m.draws.size(); k++) {
				const sKeptDraw &d = m.draws[k];
				int32 t = 0;
				while (t < numTimes && IsOutside(e[t], d.centre, d.half))
					t++;
				if (t == numTimes)
					continue;
				const sItem item = { d.indices, d.num, m.first, 0 };
				AddItem(d.look, use.place, use.constants, view, m.page, d.free, item);
			}
		} else if (c.kind == DRAW_CITY && gNew->city[c.index].at.page >= 0) {
			const sCityDraw &d = gNew->city[c.index];
			const sPlace &place = gNew->places[d.place];
			const int32 view = gSameView[place.view];
			const sEdges *e = &edges[(view * numPages + d.at.page) * 3];
			float centre[3], half[3];
			GetPageBox(centre, half, d.range, place.world, gNew->views[place.view].offset, d.at.page);
			int32 t = 0;
			while (t < numTimes && IsOutside(e[t], centre, half))
				t++;
			if (t == numTimes)
				continue;
			const sItem item = { d.at.indices + d.range.firstIndex, d.range.numIndices, d.at.first, 0 };
			AddItem(d.look, d.place, d.constants, view, d.at.page, d.range.solid && !d.range.layer, item);
		} else
			gCommands.push_back(c);
	}
	uint32 num = 0;
	for (uint32 i = 0; i < gJoined.size(); i++) {
		gJoined[i].first = num;
		num += gJoined[i].num;
		gJoined[i].num = 0;
	}
	if (num == 0)
		return;
	static std::vector<uint16> indices;
	indices.resize(num);
	for (uint32 i = 0; i < gItems.size(); i++) {
		sJoined &j = gJoined[gItems[i].joined];
		AddIndices(&indices[j.first + j.num], gItems[i].indices, gItems[i].num, gItems[i].base);
		j.num += gItems[i].num;
	}
	gfx::SetWorldIndices(&indices[0], num);
}

static uint16 *
AddIndices(
	uint16 *to, const uint16 *from, uint32 num, uint32 base) // four at a time: a sum never needs more than 16 bits
{
	const uint64 all = (uint64)base * 0x0001000100010001ull;
	uint32 i = 0;
	for (; i + 4 <= num; i += 4) {
		uint64 four;
		memcpy(&four, from + i, 8);
		four += all;
		memcpy(to + i, &four, 8);
	}
	for (; i < num; i++)
		to[i] = from[i] + base;
	return to + num;
}

static void
Replay(float a)
{
	cVuMatrix toScreen;
	float limit = 0.0f, factor = 1.0f;
	MixViews(a);
	if (gNew->camera >= 0)
		GetPointMatrix(&toScreen, &limit, &factor, gViews[gNew->camera]);
	const bool linked = !gCut && a < 1.0f;
	gWaterNow.assign(gNew->water.size(), nil);
	static std::vector<float> gPlaces; // 16 for each
	gPlaces.resize(gNew->places.size() * 16);
	for (uint32 i = 0; i < gNew->places.size(); i++)
		if (linked)
			MultiplyScreen(&gPlaces[i * 16], gViewMatrices[gNew->places[i].view], gNew->places[i].world);
		else
			memcpy(&gPlaces[i * 16], gNew->places[i].toScreen, 64);
	static std::vector<sEdges> gEdges;
	gEdges.resize(gNew->places.size());
	for (uint32 i = 0; i < gNew->places.size(); i++)
		GetEdges(&gEdges[i], &gPlaces[i * 16], gNew->places[i].width, gNew->places[i].height);
	if (!gJoined.empty())
		GetPageMatrices();
	for (uint32 i = 0; i < gCommands.size(); i++) {
		const uint32 n = gCommands[i].index;
		switch (gCommands[i].kind) {
		case DRAW_JOINED: {
			const sJoined &j = gJoined[n];
			float origin[3];
			gfx::DrawLookOfPage(j.look,
				&gPageMatrices[(gSameView[gNew->places[j.place].view] * CityNumPages() + j.page) * 16],
				gNew->cityConstants[j.constants].rows, CityPage(j.page, origin), j.first, j.num);
			break;
		}
		case DRAW_CITY: {
			const sCityDraw &d = gNew->city[n];
			if (IsOutside(gEdges[d.place], d.centre, d.half))
				break;
			gfx::DrawLook(d.look, &gPlaces[d.place * 16], gNew->cityConstants[d.constants].rows,
				linked && d.at.page < 0 ? WaterBetween(d.mesh, a) : d.mesh, d.range);
			break;
		}
		case DRAW_MESH: ReplayMesh(gNew->meshes[n], linked ? gMeshLinks[n] : -1, a); break;
		case DRAW_WORLD: ReplayWorld(gNew->worlds[n], linked ? gWorldLinks[n] : -1, a); break;
		case DRAW_SCREEN:
			if (linked && gRadarMoves && gNew->screens[n].tile >= 0) {
				ReplayTile(gNew->screens[n], a);
				break;
			}
			ReplayScreen(
				gNew->screens[n], linked || (gMapMoves && a < 1.0f) ? gScreenLinks[n] : -1, a, toScreen, limit, factor);
			break;
		case CLEAR: Clear(gNew->clears[n]); break;
		}
	}
}

static int32
TestParts() // LCS_REPLAY=n with the virtual clock: n pictures for each tick, at 1/n, 2/n ... 1. 1: the same pictures as
			// without this file
{
	static int32 parts = -1;
	if (parts < 0) {
		const char *s = getenv(GAME_ENV "REPLAY");
		parts = s ? atoi(s) : 0;
	}
	return parts;
}

void
BeginRecording()
{
	for (uint32 i = 0; i < gOldMeshes.size(); i++) {
		CityForgetModel(gOldMeshes[i]);
		gfx::DestroyMesh(gOldMeshes[i]);
	}
	for (uint32 i = 0; i < gOldTextures.size(); i++)
		gfx::DestroyTexture(gOldTextures[i]);
	for (uint32 i = 0; i < gOldSurfaces.size(); i++)
		gfx::DestroySurface(gOldSurfaces[i]);
	gOldMeshes.clear();
	gOldTextures.clear();
	gOldSurfaces.clear();
	SetTurn(0.0f);
	std::swap(gNew, gOld);
	gNew->Clear();
	gfx::StartLooks();
	CityStartTick();
	gRun.any = false;
	if (gKept.size() > 4096) // those of sectors that are gone
		gKept.clear();
	gKey = gThing = 0;
	gFrom = -1;
	gMoves = false;
	gGround = -1;
	gNumWaiting = 0;
	gRadarNext = gTileNext = false;
	gFlat = 0;
	gFlare = 0.0f;
	memset(gProjected, 0, sizeof(gProjected));
	gRecording = SettingHighRate() && (gRealTime || TestParts() > 0);
	gReplaying = gRecording && (gRealTime || TestParts() > 1);
}

void
ReplayOnce()
{
	if (gRecording) {
		gCut = true;
		GetBoxes();
		JoinCity();
		Replay(1.0f);
	}
}

// ----- the time. A tick is two vertical blanks of the PS2. The pictures follow each other at the pace of the screen:
// gNext is the time for which the next one is made. It goes on by the mean time between two pictures and not by the
// clock, because the queue of the screen takes them faster or slower for a moment.
static const double TICK = 2.0 * (double)CYCLES_PER_VBLANK,
					LONGEST = 60.0 * (double)CYCLES_PER_MS; // the game itself never counts more than 60 ms
static bool gRunning, gHaveLength;
static double gStart, gLength = TICK, gNext, gPeriod = (double)CYCLES_PER_VBLANK;
enum { NUM_TIMES = 64 };
static double gTimes[NUM_TIMES], gSum, gLastTime;
static uint32 gNumTimes;

static void
Measure(double now)
{
	const double time = now - gLastTime;
	gLastTime = now;
	if (time <= 0.0 || time > 3.0 * TICK)
		return;
	double &place = gTimes[gNumTimes % NUM_TIMES];
	if (gNumTimes >= NUM_TIMES)
		gSum -= place;
	place = time;
	gSum += time;
	gNumTimes++;
	if (gNumTimes >= NUM_TIMES / 2)
		gPeriod = gSum / Min(gNumTimes, (uint32)NUM_TIMES);
}

// LCS_RATE=1: a line in the log every ten seconds, and one for every stop
static uint32 gNumStops;
static void
Report(double game, double draw, double show, uint32 pictures, double gameWork,
	double drawWork) // ...Work: ms without waiting
{
	static const bool wanted = getenv(GAME_ENV "RATE") != nil;
	static double games, draws, shows, longest, start, gameWorks, drawWorks;
	static uint32 numPictures, ticks, drawsBefore, copiesBefore, marksBefore;
	if (!wanted)
		return;
	const uint32 draws1 = (gfx::gCounters.draws - drawsBefore) / Max(pictures, (uint32)1);
	const uint32 copies1 = (gfx::gCounters.copies - copiesBefore) / Max(pictures, (uint32)1),
				 marks1 = (gfx::gCounters.marks - marksBefore) / Max(pictures, (uint32)1);
	static float pipelines;
	const float pipelines1 = gfx::PipelineTime();
	const double ms = CYCLES_PER_MS;
	if (gNumStops < 400 && (game > 45.0 * ms || draw / pictures > 35.0 * ms) && start != 0.0) {
		gNumStops++;
		PlatformLog(
			"stop: picture %u game %.0f ms: %u reads, waited %.1f (longest read %.1f), sound %.1f, %u models %.1f, %u textures %.1f; %u pictures: drawing %.0f (worked %.0f), %u draws, %.1f layers of sprites, pipelines %.1f, showing %.0f\n",
			gNumPictures, game / ms, gStops.numReads, gStops.disc / 1000.0, gStops.longestRead / 1000.0,
			gStops.sound / 1000.0, gStops.numModels, gStops.models / 1000.0, gStops.numTextures,
			gStops.textures / 1000.0, pictures, draw / ms, drawWork, draws1, gSpriteLayers / pictures,
			pipelines1 - pipelines, show / ms);
	}
	pipelines = pipelines1;
	gSpriteLayers = 0.0f;
	memset(&gStops, 0, sizeof(gStops));
	drawsBefore = gfx::gCounters.draws;
	copiesBefore = gfx::gCounters.copies;
	marksBefore = gfx::gCounters.marks;
	const double now = (double)WindowClock(), second = 1000.0 * (double)CYCLES_PER_MS;
	gameWorks += gameWork;
	drawWorks += drawWork;
	if (ticks % 32 == 0)
		DeviceLook();
	games += game;
	draws += draw;
	shows += show;
	numPictures += pictures;
	ticks++;
	longest = Max(longest, game);
	if (start == 0.0 || now - start > 20.0 * second) {
		start = now;
		games = draws = shows = longest = gameWorks = drawWorks = 0.0;
		numPictures = ticks = 0;
	} else if (now - start > 10.0 * second) {
		const double seconds = (now - start) / second;
		PlatformLog(
			"rate: %.1f ticks and %.1f pictures a second; ms: game %.2f a tick (longest %.1f), drawing %.2f and showing %.2f a picture, %u draws, %u copies, %u marks in the last\n",
			ticks / seconds, numPictures / seconds, games / ticks / CYCLES_PER_MS, longest / CYCLES_PER_MS,
			draws / numPictures / CYCLES_PER_MS, shows / numPictures / CYCLES_PER_MS, draws1, copies1, marks1);
		float place[3];
		int hour, weather;
		GamePlace(place, &hour, &weather);
		PlatformLog("work: game %.2f a tick, pictures %.2f each; at %.0f %.0f %.0f, %d o'clock, weather %d; %s\n",
			gameWorks / ticks, drawWorks / numPictures, place[0], place[1], place[2], hour, weather, DeviceState());
		start = now;
		games = draws = shows = longest = gameWorks = drawWorks = 0.0;
		numPictures = ticks = 0;
	}
}

// The player may want fewer pictures than the screen can show (menu, "FRAME RATE")
static void
WaitForWantedRate(double *now)
{
	static double due;
	float rate = GetSetting(SETTING_FRAMERATE);
	const float screen = gfx::GetScreenRate();
	const bool waits = GetSetting(SETTING_VSYNC) != 0; // ShowPicture has waited
	if (rate == 0.0f && !waits)
		rate = screen;
	if (rate <= 0.0f)
		return;
	// The screen sets the pace then. Not every desktop holds us up, so the limit stays, a little higher: it must not
	// get in the way of a screen that does
	if (waits && screen > 0.0f && rate >= screen - 1.0f)
		rate *= 1.05f;
	const double period = 1000.0 * (double)CYCLES_PER_MS / rate;
	due += period;
	if (due < *now - period || due > *now + 2.0 * period) // a stop, or another rate before
		due = *now;
	while (due - *now >= (double)CYCLES_PER_MS) {
		WindowSleep((uint64)(due - *now));
		*now = (double)WindowClock();
	}
}

bool
ReplayTick()
{
	extern double gCityMark[3];
	gCityMark[0] = ThreadTime();
	if (!gRecording || (gNew->camera < 0 && !gNew->map)) {
		gRunning = gHaveLength = false;
		return false;
	}
	Link();
	GetBoxes();
	JoinCity();
	PrepareNextSector();
	gCityMark[1] = ThreadTime();
	if (!gRealTime) {
		do
			WaitForVBlank();
		while ((uint32)gDisplayList.m_vblanks < 2);
		const int32 parts = TestParts();
		for (int32 i = 1; i <= parts; i++) {
			Replay((float)i / parts);
			ShowPicture(i < parts ? i : -1);
		}
		gCityMark[2] = ThreadTime();
		return true;
	}
	double now = (double)WindowClock();
	static double lastEnd;
	const double game = now - lastEnd;
	static double lastWork;
	const double work = ThreadTime(), gameWork = work - lastWork;
	double draw = 0.0, show = 0.0;
	uint32 pictures = 0;
	if (!gRunning || now > gNext + 3.0 * TICK || gNext > now + 6.0 * TICK) { // after a menu, a pause or loading
		gStart = gNext = now;
		gLength = TICK;
		gLastTime = now;
		gRunning = true;
	}
	do {
		const double from = (double)WindowClock();
		Replay((float)Min((gNext - gStart) / gLength, 1.0));
		const double drawn = (double)WindowClock();
		ShowPicture();
		now = (double)WindowClock();
		draw += drawn - from;
		show += now - drawn;
		pictures++;
		// a screen that does not hold us up
		const double least = GetSetting(SETTING_FRAMERATE) < 0 ? CYCLES_PER_MS : 4.0 * CYCLES_PER_MS;
		if (now - gLastTime < least && gNumTimes > NUM_TIMES && gPeriod < least) {
			WindowSleep((uint64)(gLastTime + least - now) + CYCLES_PER_MS);
			now = (double)WindowClock();
		}
		WaitForWantedRate(&now);
		Measure(now);
		gNext += gPeriod;
		PlatformSpend(0); // sound, disc and vertical blank go on
	} while (gNext < gStart + gLength);
	gStart += gLength;
	double late = gNext - gStart;
	if (late > 2.0 * TICK) { // too slow even with the longest ticks: the game gets slower, as the original does
		gStart = gNext - TICK;
		late = TICK;
	}
	// With fewer than 60 pictures a second a tick has two of them or one, but it stays as long as always: 30 ticks a
	// second. Only a tick that no picture would fall into is longer, or pictures that take longer than a tick each.
	// (Longer ticks from half a tick on, as before: 24 to 27 in a second, 33 and 55 ms by turns)
	gLength = Max(TICK, gPeriod);
	if (late > TICK * 0.98)
		gLength = Max(gLength, late + gPeriod * 0.25);
	gLength = Min(gLength, LONGEST);
	gHaveLength = true;
	lastEnd = (double)WindowClock();
	gCityMark[2] = ThreadTime();
	lastWork = ThreadTime();
	Report(game, draw, show, pictures, gameWork, lastWork - work);
	return true;
}

void
ReplayFrameTime(uint32
		*cycles) // CTimer::Update: a tick counts as long as its pictures are shown, not as long as it happened to take
{
	if (gHaveLength)
		*cycles = (uint32)gLength;
	gHaveLength = false;
}
