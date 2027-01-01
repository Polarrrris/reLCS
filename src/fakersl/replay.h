// replay.h : between the parts of fakersl. What it does: Replay.cpp. The functions that game code calls are declared in
// platform.h
#pragma once
#include "draw.h"

// Instead of the functions of gfx with the same names: done at once, or kept for the end of the tick
void SubmitScreen(const gfx::State &state, gfx::Primitive primitive, const gfx::ScreenVertex *vertices,
	uint32 numVertices, const uint16 *indices, uint32 numIndices);
void SubmitMesh(const gfx::State &state, uint32 stages, const gfx::Constants &constants, gfx::Mesh *mesh, uint32 part);
struct sCityStart {
	int32 base, place, constants;
}; // what the parts of a model have in common
bool StartCity(sCityStart *start, const gfx::State &state, uint32 stages,
	const gfx::Constants &constants); // false: SubmitMesh for each part
bool SubmitKept(const sCityStart &start, gfx::Mesh *mesh, uint32 part, gfx::Texture *texture);
void SubmitWorld(const gfx::State &state, const gfx::Constants &constants, uint32 primitive, const cVertex3D *vertices,
	uint32 numVertices, const uint16 *indices, uint32 numIndices);
void SubmitClear(gfx::Surface *surface, bool colour, bool depth);
// What a kept draw may still need is destroyed when it has been drawn for the last time
void LaterDestroyMesh(gfx::Mesh *mesh);
void LaterDestroyTexture(gfx::Texture *texture);
void LaterDestroySurface(gfx::Surface *surface);

// Waves: the mesh is another one in each tick, with the same vertices at other heights
gfx::Mesh *MakeWaterMesh(const gfx::WaterVertex *vertices, uint32 num); // VertexList.cpp
void KeepWater(gfx::Mesh *mesh, const gfx::WaterVertex *vertices, uint32 num);

void SetDrawnThing(const void *element, const float *position = nil,
	const float *scale = nil); // the model that the next meshes belong to, nil: one that does not move. position,
							   // scale: of the model in its frame
void BeginRecording(); // a new picture starts
bool ReplayTick(); // the end of a tick: shows its pictures until the next one is due. false: no world in it, to be
				   // shown once
void ReplayOnce(); // draws what was kept as it is
void ShowPicture(int32 part = -1); // PictureManager.cpp: copy for the trails, file, window
void NextPicture();
void PrepareNextSector(); // WorldModels.cpp

// CityPages.cpp: the models of the city at their places, all in one system of coordinates
struct sCityPlace {
	int32 page;
	uint32 first;
	const uint16 *indices;
	uint32 *tick, slot, version;
}; // page -1: not there. first: is added to the indices of the mesh. tick: when it was drawn last. slot, version: for
   // CityIsThere
void CityStartTick();
bool CityFindPlace(sCityPlace *out, gfx::Mesh *mesh, const cVuMatrix &world, const CVuVector &offset);
void CityPrepare(); // for another sector now
bool CityPreparePlace(gfx::Mesh *mesh, const cVuMatrix &world,
	const CVuVector &offset); // before it is drawn. false: enough for this tick
gfx::Mesh *CityPage(int32 page, float *origin);
int32 CityNumPages();
void CityForgetModel(gfx::Mesh *mesh); // before it is destroyed
bool CityIsThere(uint32 slot, uint32 version); // still at the place that was found before
uint32 CityTick();
bool IsSameCityState(bool keep); // Display.cpp

// Replay.cpp: a model of the city that does not move is worked out once, and is one entry of the list as long as its
// textures and the state stay. instance: only to find it again
bool DrawKeptModel(const void *instance, uint32 resource, gfx::Mesh *mesh, const cVuMatrix &world); // false: draw it
struct sKeptPart {
	uint32 part;
	gfx::Texture *texture;
};
void KeepModel(const void *instance, uint32 resource, gfx::Mesh *mesh, const cVuMatrix &world, const sKeptPart *parts,
	uint32 num); // after it was drawn, all its parts
bool IsKeepingModel(const void *instance); // is it time to try that?
void CityTexturesGone(); // a native object of the level is destroyed
