// CRenderer, and the lighting of the entities, which stands in the same object file
#include "world.h"
#include "renderer.h"
#include "occlusion.h"
#include "visibility.h"
#include "modelinfo.h"
#include "camera.h"
#include "vehicle.h"
#include "ped.h"
#include "object.h"
#include "playerinfo.h"
#include "streaming.h"
#include "worldstream.h"
#include "clock.h"
#include "timer.h"
#include "render.h"
#include "pointlights.h"
#include "shadows.h"
#include "picture.h"
#include "coronas.h"
#include "lights.h"

bool DrawVertices2D(
	uint32 type, uint32 flags, uint32 num, uint16 *indices, cVertex2D *vertices, int32 context, int32 inPixels);

class CHeli {
public:
	static void SpecialHeliPreRender();
};
class CFerry {
public:
	static void RenderAllRemaning();
};
class CPlane {
public:
	static void RenderAllRemaning();
};
class CMattRenderer : public base::cSingleton<CMattRenderer> {
public:
	void ResetRenderStates();
};
CVehicle *FindPlayerTrain();
RslElement *RslElementSetGeometry(RslElement *element, RslGeometry *geometry, uint32 flags);
RslV2 *RslCameraGetViewWindow(const RslCamera *camera);
RslNode *RslCameraGetNode(const RslCamera *camera);
void ActivateDirectional();
void DeActivateDirectional();
void SetAmbientColours();
void SetFullAmbient();
void SetAmbientColoursForPedsCarsAndObjects();
void SetAmbientAndDirectionalColours(float mult);
void ReSetAmbientAndDirectionalColours();
void WorldReplaceNormalLightsWithScorched(float level);
void PS2VehicleAlphaFunc(); // 0x2C9700, name from the table; draws the environment map of the vehicles
extern bool4 gbLighting;
extern bool gbForceEnvOff;
extern void *gpGlobalEnvironmentMap;

#define LOD_DISTANCE 300.0f
#define FADE_DISTANCE 20.0f
#define STREAM_DISTANCE 30.0f
#define SQR(x) ((x) * (x))
enum { NUMRENDERLISTS = 9 }; // the two lists of the buildings, which cWorldStream draws, are left out

int32 ms_nNoOfVisibleEntities; // names as in Vice City, members of CRenderer there
int32 ms_nNoOfVisibleVehicles;
int32 ms_nNoOfInVisibleEntities;
CEntity *ms_aVisibleEntityPtrs[NUMVISIBLEENTITIES];
CEntity *ms_aVisibleVehiclePtrs[NUMVISIBLEENTITIES];
CEntity *ms_aInVisibleEntityPtrs[NUMINVISIBLEENTITIES];
CLinkList<EntityInfo> gSortedVehiclesAndPeds;
CVector CRenderer::ms_vecCameraPosition;
CVehicle *CRenderer::m_pFirstPersonVehicle;
bool CRenderer::m_loadingPriority;
bool smallMovement; // 0x3D9A24, name as in Vice City (a static in ScanWorld there); only written

// names of the inline functions as in Vice City
#define IsRoad(ent) \
	((ent)->IsBuilding() && \
		((CSimpleModelInfo *)CModelInfo::GetModelInfo((ent)->GetModelIndex()))->m_flags & \
			CSimpleModelInfo::FLAG_WET_ROAD_REFLECTION)
inline bool
PutIntoSortedVehicleList(CVehicle *veh)
{
	bool sorted = false;
	if (veh->m_vehType == VEHICLE_TYPE_BOAT) {
		int32 mode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
		if (!(mode == CCam::MODE_WHEELCAM ||
				mode == CCam::MODE_1STPERSON && TheCamera.GetLookDirection() != LOOKING_FORWARD &&
					TheCamera.GetLookDirection() != LOOKING_BEHIND))
			if (CVisibilityComponents::GetElementGroupAlpha((RslElementGroup *)veh->m_rslObject) == 255)
				sorted = true;
	} else if (veh->bTouchingWater == true)
		sorted = true;
	return sorted;
}
inline void
CRenderer::InsertEntityIntoList(CEntity *ent)
{
	if (ent->IsVehicle() || ent->bUnk17 || ent->IsPed() || ent->bUnk18)
		ms_aVisibleVehiclePtrs[ms_nNoOfVisibleVehicles++] = ent;
	else
		ms_aVisibleEntityPtrs[ms_nNoOfVisibleEntities++] = ent;
}

void
CRenderer::Init()
{
	gSortedVehiclesAndPeds.Init(40);
}

void
CRenderer::ClearLists()
{
	ms_nNoOfVisibleEntities = 0;
	ms_nNoOfVisibleVehicles = 0;
	ms_nNoOfInVisibleEntities = 0;
	gSortedVehiclesAndPeds.Clear();
}

int16 gUnk3D9A20, gUnk3D9A22; // never read

void
CRenderer::ConstructRenderList()
{
	COcclusion::ProcessBeforeRendering();
	ms_vecCameraPosition = TheCamera.GetPosition();
	gUnk3D9A22 = 0;
	gUnk3D9A20 = 0;
	ScanWorld();
}

void
CRenderer::PreRender()
{
	int32 i;
	for (i = 0; i < ms_nNoOfVisibleEntities; i++)
		ms_aVisibleEntityPtrs[i]->PreRender();
	for (i = 0; i < ms_nNoOfVisibleVehicles; i++)
		ms_aVisibleVehiclePtrs[i]->PreRender();
	for (i = 0; i < ms_nNoOfInVisibleEntities; i++)
		ms_aInVisibleEntityPtrs[i]->PreRender();
	for (CLink<CVisibilityComponents::AlphaObjectInfo> *node = CVisibilityComponents::m_alphaEntityList.head.next;
		node != &CVisibilityComponents::m_alphaEntityList.tail; node = node->next)
		node->item.entity->PreRender();

	CHeli::SpecialHeliPreRender();
	CShadows::RenderExtraPlayerShadows();
}

void
CRenderer::RenderRoads()
{
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)true);
	DeActivateDirectional();
	SetAmbientColours();
	for (int32 i = 0; i < ms_nNoOfVisibleEntities; i++) {
		CEntity *ent = ms_aVisibleEntityPtrs[i];
		if (IsRoad(ent))
			RenderOneRoad(ent);
	}
}

void
CRenderer::RenderFadingInEntities()
{
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)true);
	DeActivateDirectional();
	SetAmbientColours();
	CVisibilityComponents::RenderFadingEntities();
}

void
CRenderer::RenderEverythingBarRoads()
{
	for (int32 i = 0; i < ms_nNoOfVisibleEntities; i++) {
		CEntity *ent = ms_aVisibleEntityPtrs[i];
		if (IsRoad(ent))
			continue;
		if (ent->IsPed() && CVisibilityComponents::GetElementGroupAlpha((RslElementGroup *)ent->m_rslObject) != 255) {
			if (!CVisibilityComponents::InsertEntityIntoSortedList(
					ent, (ms_vecCameraPosition - ent->GetPosition()).Magnitude())) {
				debug("Ran out of space in alpha entity list");
				RenderOneNonRoad(ent);
			}
		} else
			RenderOneNonRoad(ent);
	}
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
SetVertexColour(cVertex2D *v, uint32 rgba)
{
	v->r = rgba >> 24;
	v->g = rgba >> 16;
	v->b = rgba >> 8;
	v->a = rgba;
}

static void
DrawTexturedRectangle(int32 left, int32 top, int32 u1, int32 v1, int32 right, int32 bottom, int32 u2,
	int32 v2) // 0x2C9288: does not use the texture coordinates, always the whole texture
{
	cVertex2D vertices[4];
	left += 0x800;
	top += 0x800;
	right += 0x800;
	bottom += 0x800;
	int16 x1 = left;
	int16 x2 = right;
	int16 y1 = top;
	int16 y2 = bottom;
	vertices[2].x = vertices[0].x = x1;
	vertices[3].x = vertices[1].x = x2;
	vertices[1].y = vertices[0].y = y1;
	vertices[3].y = vertices[2].y = y2;
	vertices[0].u = 0;
	vertices[0].v = 0;
	vertices[1].u = 0x8000;
	vertices[1].v = 0;
	vertices[2].u = 0;
	vertices[2].v = 0x8000;
	vertices[3].u = 0x8000;
	vertices[3].v = 0x8000;
	for (int32 i = 0; i != 4; i++) {
		cVertex2D *v = &vertices[i];
		SetVertexColour(v, 0xFFFFFFFF);
		v->z = 0;
	}
	DrawVertices2D(4, 0, 4, 0, vertices, 1, 1);
}

#ifndef LCS_LIBRW // else in fakersl/PictureEffects.cpp
static float gReflectionLight1X =
	0.20000002f; // 3D757C, position and size of the two lights, 1.0 is the width of the texture
static float gReflectionLight1Y = 0.0f; // 3D7580
static float gReflectionLight1Size = 0.7f; // 3D7584
static float gReflectionLight2X = 0.9f; // 3D7588
static float gReflectionLight2Y = 0.1f; // 3D758C
static float gReflectionLight2Size = 0.3f; // 3D7590

// Makes the texture that the cars reflect: a small copy of the last picture (128 x 128) and two coronas, which move
// with the direction of the camera
void
MakeEnvironmentTexture() // 0x2C9378
{
	int32 picture = GetDrawnPictureAddress();
	int32 width = GetScreenWidth();
	int32 height = GetScreenHeight();
	uint32 format = GetPictureFormat();
	int32 depth = GetScreenX();
	uint32 depthFormat = GetDepthFormat();
	GetDisplayState()->environment->MakeTexture(
		picture << 11, format, width, height, depth, depthFormat, gVideoMemoryStart, 7, 7, 2);

	float angle = Atan2(-TheCamera.GetForward().x, TheCamera.GetForward().y);
	int32 shift = (int32)((angle * (1.0f / TWOPI) + 0.5f) * 128.0f);
	int32 x = gReflectionLight1X * 128.0f;
	int32 y = gReflectionLight1Y * 128.0f;
	int32 size = gReflectionLight1Size * 128.0f;
	int32 shift2 = shift - 128;
	C_Texture *texture = *(C_Texture **)gpCoronaTexture[0];
	gGSDevice.SetTextureStage(texture, 1, 0);
	SetGSRegister(&gDisplayList, GS_ALPHA_2, (uint64)0xFF << 32 | 0x68); // add
	DrawTexturedRectangle(
		shift + x, y, 0, 0, shift + x + size, y + size, 1 << texture->logWidth, 1 << texture->logHeight);
	DrawTexturedRectangle(
		shift2 + x, y, 0, 0, shift2 + x + size, y + size, 1 << texture->logWidth, 1 << texture->logHeight);
	x = gReflectionLight2X * 128.0f;
	y = gReflectionLight2Y * 128.0f;
	size = gReflectionLight2Size * 128.0f;
	DrawTexturedRectangle(
		shift + x, y, 0, 0, shift + x + size, y + size, 1 << texture->logWidth, 1 << texture->logHeight);
	DrawTexturedRectangle(
		shift2 + x, y, 0, 0, shift2 + x + size, y + size, 1 << texture->logWidth, 1 << texture->logHeight);

	SetFrameBuffer(1, picture << 11, width, height, format, 0);
	SetZBuffer(1, depth << 11, depthFormat, 0);
	SetGSRegister(GS_XYOFFSET_2,
		(uint64)(uint32)((0x800 - (height >> 1)) << 4) << 32 | (uint64)(uint32)((0x800 - (width >> 1)) << 4));
	SetGSRegister(GS_TEST_2, 0x50002);
	gGSDevice.FlushTextures();
}

void
unk_2C9700()
{
	MakeEnvironmentTexture();
} // 0x2C9700, does nothing else
#endif

void
CRenderer::RenderVehicles()
{
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	PS2VehicleAlphaFunc();
	gbLighting = true;
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)true);
	CVisibilityComponents::InitAlphaEntityList();
	for (int32 i = 0; i < ms_nNoOfVisibleVehicles; i++) {
		CEntity *ent = ms_aVisibleVehiclePtrs[i];
		bool sorted = false; // boats and vehicles in the water are drawn by RenderBoats
		bool lookingForward = false;
		if (ent->bUnk18 && ((CPed *)ent)->m_nPedState == PED_DRIVING)
			if (TheCamera.GetLookDirection() == LOOKING_FORWARD)
				lookingForward = true;
		if ((ent->IsPed() || ent->bUnk18) && ((CPed *)ent)->m_nPedState != PED_DRIVING && !lookingForward)
			RenderOneNonRoad(ent);
		else {
			if (((CVehicle *)ent)->m_vehType == VEHICLE_TYPE_BOAT) {
				int32 mode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
				if (!(mode == CCam::MODE_WHEELCAM ||
						mode == CCam::MODE_1STPERSON && TheCamera.GetLookDirection() != LOOKING_FORWARD &&
							TheCamera.GetLookDirection() != LOOKING_BEHIND))
					if (CVisibilityComponents::GetElementGroupAlpha((RslElementGroup *)ent->m_rslObject) == 255)
						sorted = true;
			} else if (ent->bTouchingWater == true)
				sorted = true;
			if (!sorted)
				if (!CVisibilityComponents::InsertEntityIntoSortedList(
						ent, (ms_vecCameraPosition - ent->GetPosition()).Magnitude())) {
					debug("Ran out of space in alpha entity list");
					RenderOneNonRoad(ent);
				}
		}
	}
	CVisibilityComponents::RenderFadingEntities();
	CFerry::RenderAllRemaning();
	CPlane::RenderAllRemaning();
	gpGlobalEnvironmentMap = nil;
	CMattRenderer::Instance()->ResetRenderStates();
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
	gbLighting = false;
}

void
CRenderer::RenderBoats()
{
	gbLighting = true;
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)true);
	gSortedVehiclesAndPeds.Clear();
	for (int32 i = 0; i < ms_nNoOfVisibleVehicles; i++) {
		CEntity *ent = ms_aVisibleVehiclePtrs[i];
		if (PutIntoSortedVehicleList((CVehicle *)ent)) {
			EntityInfo info;
			info.ent = ent;
			info.sort = (ms_vecCameraPosition - ent->GetPosition()).MagnitudeSqr();
			gSortedVehiclesAndPeds.InsertSorted(info);
		}
	}
	for (CLink<EntityInfo> *node = gSortedVehiclesAndPeds.tail.prev; node != &gSortedVehiclesAndPeds.head;
		node = node->prev)
		RenderOneNonRoad(node->item.ent);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
	gbLighting = false;
}

void
CRenderer::RenderFirstPersonVehicle()
{
	if (m_pFirstPersonVehicle == nil)
		return;
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RenderOneNonRoad(m_pFirstPersonVehicle);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
}

void
CRenderer::RenderOneRoad(CEntity *ent)
{
	ent->Render();
}

void
CRenderer::RenderOneNonRoad(CEntity *ent)
{
	if ((ent->IsPed() || ent->bUnk18) && ((CPed *)ent)->m_nPedState == PED_DRIVING)
		return;

	bool resetLights = ent->SetupLighting();
	bool isVehicle = ent->IsVehicle();
	if (isVehicle) {
		CVisibilityComponents::SetupVehicleVariables((RslElementGroup *)ent->m_rslObject);
		CVisibilityComponents::InitAlphaElementList();
	}

	// the peds in a vehicle before the vehicle itself
	if (ent->IsVehicle()) {
		CVehicle *veh = (CVehicle *)ent;
		if (veh->pDriver && veh->pDriver->m_nPedState == PED_DRIVING)
			veh->pDriver->Render();
		for (int32 i = 0; i < 8; i++)
			if (veh->pPassengers[i] && veh->pPassengers[i]->m_nPedState == PED_DRIVING)
				veh->pPassengers[i]->Render();
	}
	ent->Render();
	if (isVehicle)
		CVisibilityComponents::RenderAlphaElements();
	ent->RemoveLighting(resetLights);
}

bool
CEntity::SetupLighting()
{
	return false;
}
void
CEntity::RemoveLighting(bool reset)
{
}

bool
CObject::SetupLighting()
{
	gbForceEnvOff = false;
	if (bRenderScorched == true) {
		WorldReplaceNormalLightsWithScorched(0.1f);
		gbForceEnvOff = true;
		return true;
	}
	if (bIsPickup == true) {
		SetFullAmbient();
		return true;
	}
	if (bIsWeapon == true) {
		ActivateDirectional();
		SetAmbientColoursForPedsCarsAndObjects();
		return true;
	}
	return false;
}

void
CObject::RemoveLighting(bool reset)
{
	if (reset) {
		SetAmbientColours();
		DeActivateDirectional();
	}
	gbForceEnvOff = false;
}

void
CRenderer::RemoveVehiclePedLights(CEntity *ent, bool reset)
{
	if (ent->bRenderScorched == false) {
		CPointLights::RemoveLightsAffectingObject();
		if (reset)
			ReSetAmbientAndDirectionalColours();
	}
	gbForceEnvOff = false;
}

bool
CPed::SetupLighting()
{
	ActivateDirectional();
	SetAmbientColoursForPedsCarsAndObjects();
	gbForceEnvOff = false;
	if (bRenderScorched == false) {
		CVector pos = GetPosition();
		float lighting = CPointLights::GenerateLightsAffectingObject(&pos);
		if (lighting != 1.0f) {
			SetAmbientAndDirectionalColours(lighting);
			return true;
		}
	} else {
		WorldReplaceNormalLightsWithScorched(0.1f);
		gbForceEnvOff = true;
	}
	return false;
}

void
CPed::RemoveLighting(bool reset)
{
	CRenderer::RemoveVehiclePedLights(this, reset);
	SetAmbientColours();
	DeActivateDirectional();
}

bool
CVehicle::SetupLighting()
{
	ActivateDirectional();
	SetAmbientColoursForPedsCarsAndObjects();
	gbForceEnvOff = false;
	if (bRenderScorched == false) {
		CVector pos = GetPosition();
		float lighting = CPointLights::GenerateLightsAffectingObject(&pos);
		if (lighting != 1.0f) {
			SetAmbientAndDirectionalColours(lighting);
			return true;
		}
	} else {
		WorldReplaceNormalLightsWithScorched(0.1f);
		gbForceEnvOff = true;
	}
	return false;
}

void
CVehicle::RemoveLighting(bool reset)
{
	CRenderer::RemoveVehiclePedLights(this, reset);
	SetAmbientColours();
	DeActivateDirectional();
}

bool
CCutsceneObject::SetupLighting()
{
	ActivateDirectional();
	SetAmbientColoursForPedsCarsAndObjects();
	gbForceEnvOff = false;
	if (bRenderScorched == false) {
		CVector pos = GetPosition();
		float lighting = CPointLights::GenerateLightsAffectingObject(&pos);
		if (lighting != 1.0f) {
			SetAmbientAndDirectionalColours(lighting);
			return true;
		}
	} else {
		WorldReplaceNormalLightsWithScorched(0.1f);
		gbForceEnvOff = true;
	}
	return false;
}

void
CCutsceneObject::RemoveLighting(bool reset)
{
	CRenderer::RemoveVehiclePedLights(this, reset);
	SetAmbientColours();
	DeActivateDirectional();
}

float
CalcNewDelta(RslV2 *a, RslV2 *b)
{
	return (b->x - a->x) / (b->y - a->y);
}

#define TOINT(x) ((int32)(x))
// Calls scanfunc for the sectors that a convex polygon (in sector coordinates) covers
void
CRenderer::ScanSectorPoly(RslV2 *poly, int32 numVertices, void (*scanfunc)(CPtrList *))
{
	float miny, maxy;
	int32 y, yend;
	int32 xstart, xend;
	int32 i;
	int32 a1, a2, b1, b2; // b1 is also used as a plain index (first loop and scan)
	float deltaA, deltaB;
	float xA, xB;
	float dy;

	miny = poly[0].y;
	maxy = poly[0].y;
	int32 first = 0;
	xstart = 9999;
	xend = -9999;

	for (b1 = 1; b1 < numVertices; b1++) {
		if (poly[b1].y < miny) {
			miny = poly[b1].y;
			first = b1;
		} else if (poly[b1].y > maxy)
			maxy = poly[b1].y;
	}
	y = TOINT(miny);
	yend = TOINT(maxy);
	a2 = first;

	b2 = a2;
	i = 0;
	do {
		i++;
		b1 = b2--;
		if (b2 < 0)
			b2 = numVertices - 1;
		if (poly[b1].x < xstart)
			xstart = TOINT(poly[b1].x);
	} while (TOINT(poly[b1].y) == TOINT(poly[b2].y) && i < numVertices);
	i = 0;
	do {
		i++;
		a1 = a2++;
		if (a2 == numVertices)
			a2 = 0;
		if (poly[a1].x > xend)
			xend = TOINT(poly[a1].x);
	} while (TOINT(poly[a1].y) == TOINT(poly[a2].y) && i < numVertices);
	// prestep x1 and x2 to next integer y
	dy = ceilf(poly[a1].y) - poly[a1].y;
	xA = poly[a1].x;
	deltaA = CalcNewDelta(&poly[a1], &poly[a2]);
	xA += deltaA * dy;
	dy = ceilf(poly[b1].y) - poly[b1].y;
	xB = poly[b1].x;
	deltaB = CalcNewDelta(&poly[b1], &poly[b2]);
	xB += deltaB * dy;

	if (y != yend) {
		if (deltaB < 0.0f && TOINT(xB) < xstart)
			xstart = TOINT(xB);
		if (deltaA >= 0.0f && TOINT(xA) > xend)
			xend = TOINT(xA);
	}

	while (y <= yend && y < NUMSECTORS_Y) {
		// scan one x-line
		if (y >= 0 && xstart < NUMSECTORS_X) {
			CSector *sector = xstart >= 0 ? CWorld::GetSector(xstart, y) : CWorld::GetSector(0, y);
			for (b1 = xstart; b1 <= xend && b1 != NUMSECTORS_X; b1++)
				if (b1 >= 0) {
					scanfunc(sector->m_lists);
					sector++;
				}
		}

		// advance one scan line
		xA += deltaA;
		xB += deltaB;
		y++;

		// update left side
		if (y == TOINT(poly[b2].y)) {
			// reached end of edge
			if (y != yend) {
				// switch edges
				if (deltaB < 0.0f)
					xstart = TOINT(poly[b2].x);
				else
					xstart = TOINT(xB - deltaB);
				do {
					b1 = b2--;
					if (b2 < 0)
						b2 = numVertices - 1;
					xB = poly[b1].x;
					if (TOINT(xB) < xstart)
						xstart = TOINT(xB);
				} while (y == TOINT(poly[b2].y));
				deltaB = CalcNewDelta(&poly[b1], &poly[b2]);
				dy = ceilf(poly[b1].y) - poly[b1].y;
				xB += deltaB * dy;
				if (deltaB < 0.0f && TOINT(xB) < xstart)
					xstart = TOINT(xB);
			} else if (deltaB < 0.0f) {
				do {
					xstart = TOINT(poly[b2--].x);
					if (b2 < 0)
						b2 = numVertices - 1;
				} while (xstart > TOINT(poly[b2].x));
			} else
				xstart = TOINT(xB - deltaB);
		} else {
			if (deltaB < 0.0f)
				xstart = TOINT(xB);
			else
				xstart = TOINT(xB - deltaB);
		}

		// update right side
		if (y == TOINT(poly[a2].y)) {
			// reached end of edge
			if (y != yend) {
				// switch edges
				if (deltaA >= 0.0f)
					xend = TOINT(poly[a2].x);
				else
					xend = TOINT(xA - deltaA);
				do {
					a1 = a2++;
					if (a2 == numVertices)
						a2 = 0;
					xA = poly[a1].x;
					if (TOINT(xA) > xend)
						xend = TOINT(xA);
				} while (y == TOINT(poly[a2].y));
				deltaA = CalcNewDelta(&poly[a1], &poly[a2]);
				dy = ceilf(poly[a1].y) - poly[a1].y;
				xA += deltaA * dy;
				if (deltaA >= 0.0f && TOINT(xA) > xend)
					xend = TOINT(xA);
			} else if (deltaA >= 0.0f) {
				do {
					xend = TOINT(poly[a2++].x);
					if (a2 == numVertices)
						a2 = 0;
				} while (xend < TOINT(poly[a2].x));
			} else
				xend = TOINT(xA - deltaA);
		} else {
			if (deltaA >= 0.0f)
				xend = TOINT(xA);
			else
				xend = TOINT(xA - deltaA);
		}
	}
}

void
LimitFrustumVector(CVector &vec1, const CVector &vec2, float l)
{
	float f = (l - vec2.z) / (vec1.z - vec2.z);
	vec1 = vec2 + f * (vec1 - vec2);
}

enum Corners {
	CORNER_CAM,
	CORNER_FAR_TOPLEFT,
	CORNER_FAR_TOPRIGHT,
	CORNER_FAR_BOTRIGHT,
	CORNER_FAR_BOTLEFT,
	CORNER_LOD_LEFT,
	CORNER_LOD_RIGHT,
	CORNER_PRIO_LEFT,
	CORNER_PRIO_RIGHT
};

void
CRenderer::ScanWorld()
{
	static CVector prevPos;
	static CVector prevFwd;

	RslV2 *vw = RslCameraGetViewWindow(TheCamera.m_pRslCamera);
	REPLAY(RslV2 wide = { ReplayWiden(vw->x), ReplayWiden(vw->y) }; vw = &wide;)
	float f = RslCameraGetFarClipPlane(TheCamera.m_pRslCamera);
	CVector vectors[9] = { CVector(0.0f, 0.0f, 0.0f), CVector(-vw->x * f, vw->y * f, f),
		CVector(vw->x * f, vw->y * f, f), CVector(vw->x * f, -vw->y * f, f), CVector(-vw->x * f, -vw->y * f, f) };
	RslV2 poly[3];

	RslMatrix *cammatrix = RslNodeGetMatrix(RslCameraGetNode(TheCamera.m_pRslCamera));

	m_pFirstPersonVehicle = nil;
	CVisibilityComponents::InitAlphaEntityList();
	CWorld::AdvanceCurrentScanCode();

	// not used
	if (((TheCamera.GetPosition() - prevPos).MagnitudeSqr() < SQR(4.0f) &&
			DotProduct(TheCamera.GetForward(), prevFwd) > 0.98f) != false)
		smallMovement = true;
	else
		smallMovement = false;
	prevPos = TheCamera.GetPosition();
	prevFwd = TheCamera.GetForward();

	if (cammatrix->at.z <= 0.0f) {
		// looking down, top corners are further away
		vectors[CORNER_LOD_LEFT] = 1.0f / f * (vectors[CORNER_FAR_TOPLEFT] * LOD_DISTANCE);
		vectors[CORNER_LOD_RIGHT] = 1.0f / f * (vectors[CORNER_FAR_TOPRIGHT] * LOD_DISTANCE);
	} else {
		// looking up, bottom corners are further away
		vectors[CORNER_LOD_LEFT] = 1.0f / f * (vectors[CORNER_FAR_BOTLEFT] * LOD_DISTANCE);
		vectors[CORNER_LOD_RIGHT] = 1.0f / f * (vectors[CORNER_FAR_BOTRIGHT] * LOD_DISTANCE);
	}
	vectors[CORNER_PRIO_LEFT] = vectors[CORNER_LOD_LEFT];
	vectors[CORNER_PRIO_RIGHT] = vectors[CORNER_LOD_RIGHT];
	vectors[CORNER_PRIO_LEFT].x *= 0.2f;
	vectors[CORNER_PRIO_RIGHT].x *= 0.2f;
	vectors[CORNER_PRIO_LEFT].y *= 0.2f;
	vectors[CORNER_PRIO_RIGHT].y *= 0.2f;
	RslV3TransformPoints(vectors, vectors, 9, cammatrix);

	m_loadingPriority = false;
	if (TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_TOPDOWN &&
		TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED) {
		CVehicle *train = FindPlayerTrain();
		if (train && train->GetPosition().z < 0.0f) {
			poly[0].x = CWorld::GetSectorX(vectors[CORNER_CAM].x);
			poly[0].y = CWorld::GetSectorX(vectors[CORNER_CAM].y);
			poly[1].x = CWorld::GetSectorX(vectors[CORNER_LOD_LEFT].x);
			poly[1].y = CWorld::GetSectorX(vectors[CORNER_LOD_LEFT].y);
			poly[2].x = CWorld::GetSectorX(vectors[CORNER_LOD_RIGHT].x);
			poly[2].y = CWorld::GetSectorX(vectors[CORNER_LOD_RIGHT].y);
			ScanSectorPoly(poly, 3, ScanSectorList_Subway);
		} else if (f > LOD_DISTANCE) {
			// priority
			poly[0].x = CWorld::GetSectorX(vectors[CORNER_CAM].x);
			poly[0].y = CWorld::GetSectorX(vectors[CORNER_CAM].y);
			poly[1].x = CWorld::GetSectorX(vectors[CORNER_PRIO_LEFT].x);
			poly[1].y = CWorld::GetSectorX(vectors[CORNER_PRIO_LEFT].y);
			poly[2].x = CWorld::GetSectorX(vectors[CORNER_PRIO_RIGHT].x);
			poly[2].y = CWorld::GetSectorX(vectors[CORNER_PRIO_RIGHT].y);
			ScanSectorPoly(poly, 3, ScanSectorList_Priority);

			// below LOD
			poly[0].x = CWorld::GetSectorX(vectors[CORNER_CAM].x);
			poly[0].y = CWorld::GetSectorX(vectors[CORNER_CAM].y);
			poly[1].x = CWorld::GetSectorX(vectors[CORNER_LOD_LEFT].x);
			poly[1].y = CWorld::GetSectorX(vectors[CORNER_LOD_LEFT].y);
			poly[2].x = CWorld::GetSectorX(vectors[CORNER_LOD_RIGHT].x);
			poly[2].y = CWorld::GetSectorX(vectors[CORNER_LOD_RIGHT].y);
			ScanSectorPoly(poly, 3, ScanSectorList);
		} else {
			poly[0].x = CWorld::GetSectorX(vectors[CORNER_CAM].x);
			poly[0].y = CWorld::GetSectorX(vectors[CORNER_CAM].y);
			poly[1].x = CWorld::GetSectorX(vectors[CORNER_FAR_TOPLEFT].x);
			poly[1].y = CWorld::GetSectorX(vectors[CORNER_FAR_TOPLEFT].y);
			poly[2].x = CWorld::GetSectorX(vectors[CORNER_FAR_TOPRIGHT].x);
			poly[2].y = CWorld::GetSectorX(vectors[CORNER_FAR_TOPRIGHT].y);
			ScanSectorPoly(poly, 3, ScanSectorList);
		}
	} else {
		CRect rect;
		LimitFrustumVector(vectors[CORNER_FAR_TOPLEFT], vectors[CORNER_CAM], -100.0f);
		rect.ContainPoint(vectors[CORNER_FAR_TOPLEFT]);
		LimitFrustumVector(vectors[CORNER_FAR_TOPRIGHT], vectors[CORNER_CAM], -100.0f);
		rect.ContainPoint(vectors[CORNER_FAR_TOPRIGHT]);
		LimitFrustumVector(vectors[CORNER_FAR_BOTRIGHT], vectors[CORNER_CAM], -100.0f);
		rect.ContainPoint(vectors[CORNER_FAR_BOTRIGHT]);
		LimitFrustumVector(vectors[CORNER_FAR_BOTLEFT], vectors[CORNER_CAM], -100.0f);
		rect.ContainPoint(vectors[CORNER_FAR_BOTLEFT]);
		uint32 x1 = Max(CWorld::GetSectorIndex(rect.left), 0);
		uint32 x2 = Min(CWorld::GetSectorIndex(rect.right), NUMSECTORS_X - 1);
		uint32 y1 = Max(CWorld::GetSectorIndex(rect.top), 0);
		uint32 y2 = Min(CWorld::GetSectorIndex(rect.bottom), NUMSECTORS_Y - 1);
		for (; x1 <= x2; x1++)
			for (uint32 y = y1; y <= y2; y++)
				ScanSectorList(CWorld::GetSector(x1, y)->m_lists);
	}
}

inline void
IncreaseAlpha(CSimpleModelInfo *mi)
{
	if (mi->m_alpha >= 0xEF)
		mi->m_alpha = 0xFF;
	else
		mi->m_alpha += 0x10;
}

int32
CRenderer::SetupEntityVisibility(CEntity *ent)
{
	CSimpleModelInfo *mi = (CSimpleModelInfo *)CModelInfo::GetModelInfo(ent->m_modelIndex);
	float dist;

	// objects that are in the data of the level are drawn by cWorldStream
	if (mi->GetModelType() == MITYPE_SIMPLE && (ent->IsDummy() || ent->IsObject())) {
		int32 damaged = 0;
		if (ent->IsObject() && ent->bRenderDamaged == true)
			damaged = ((CSimpleModelInfo *)CModelInfo::GetModelInfo(ent->m_modelIndex))->m_flags &
				CSimpleModelInfo::FLAG_FIRST_DAMAGED;
		const sDynamic *dynamic = cWorldStream::Instance()->HasInstanceOfModel(ent->m_modelIndex, damaged);
		if (dynamic) {
			if (!ent->bIsVisible)
				return VIS_INVISIBLE;
			if (ent->GetIsOnScreen()) {
				cWorldStream::Instance()->AddDynamic(dynamic, ent);
				return VIS_VISIBLE;
			}
			return VIS_OFFSCREEN;
		}
	}

	bool request = true;
	if (mi->GetModelType() == MITYPE_TIME) {
		CTimeModelInfo *ti = (CTimeModelInfo *)mi;
		int32 other = ti->GetOtherTimeModel();
		if (!CClock::GetIsTimeInRange(ti->GetTimeOn(), ti->GetTimeOff())) {
			// Hide if possible
			if (other == -1 || CModelInfo::GetModelInfo(other)->GetRslObject()) {
				ent->DeleteRslObject();
				return VIS_INVISIBLE;
			}
			// can't cull, so we'll try to draw this one, but don't request
			// it since what we really want is the other one.
			request = false;
		} else {
			// don't fade in, or between time objects
			if (other != -1 && CModelInfo::GetModelInfo(other)->GetRslObject())
				mi->m_alpha = 255;
		}
	} else if (mi->GetModelType() != MITYPE_SIMPLE && mi->GetModelType() != MITYPE_WEAPON) {
		CCam *cam;
		if (FindPlayerVehicle() == ent && (cam = &TheCamera.Cams[TheCamera.ActiveCam])->Mode == CCam::MODE_1STPERSON &&
			CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle == nil) {
			// Player's vehicle in first person mode
			int32 direction = cam->DirectionWasLooking;
			if (FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_BIKE || !((CBike *)FindPlayerVehicle())->bWheelieCam) {
				CVehicle *veh = (CVehicle *)ent;
				uint32 model;
				if (direction == LOOKING_FORWARD || (model = ent->GetModelIndex(), model == MI_RHINO) ||
					model == MI_COACH || model == MI_BUS || TheCamera.m_bInATunnelAndABigVehicle ||
					direction == LOOKING_BEHIND && veh->pHandling->Flags & HANDLING_UNKNOWN) {
					ent->bNoBrightHeadLights = true;
					return VIS_OFFSCREEN;
				}
				if (direction != LOOKING_BEHIND || veh->m_vehType != VEHICLE_TYPE_BOAT || model == MI_REEFER ||
					model == MI_TROPIC || model == MI_PREDATOR || model == MI_SKIMMER) {
					m_pFirstPersonVehicle = veh;
					ent->bNoBrightHeadLights = false;
					return VIS_OFFSCREEN;
				}
			}
		}

		// All sorts of element groups
		if (ent->m_rslObject == nil || ent->bIsVisible == false)
			return VIS_INVISIBLE;
		if (!ent->GetIsOnScreen() || ent->IsEntityOccluded())
			return VIS_OFFSCREEN;
		if (ent->bDrawLast == true) {
			CVisibilityComponents::InsertEntityIntoSortedList(
				ent, (ent->GetPosition() - ms_vecCameraPosition).Magnitude());
			ent->bDistanceFade = false;
			return VIS_INVISIBLE;
		}
		return VIS_VISIBLE;
	} else if (ent->bDontStream == true) {
		if (ent->m_rslObject == nil || ent->bIsVisible == false)
			return VIS_INVISIBLE;
		if (!ent->GetIsOnScreen() || ent->IsEntityOccluded())
			return VIS_OFFSCREEN;
		if (ent->bDrawLast == true) {
			CVisibilityComponents::InsertEntityIntoSortedList(
				ent, (ent->GetPosition() - ms_vecCameraPosition).Magnitude());
			ent->bDistanceFade = false;
			return VIS_INVISIBLE;
		}
		return VIS_VISIBLE;
	}

	// Simple ModelInfo
	CVector delta = ent->GetPosition();
	delta -= ms_vecCameraPosition;
	dist = delta.Magnitude();
	if (LOD_DISTANCE + STREAM_DISTANCE < dist && dist < mi->GetLargestLodDistance())
		dist = mi->GetLargestLodDistance();

	if (ent->IsObject() && ent->bRenderDamaged == true)
		mi->m_flags |= CSimpleModelInfo::FLAG_IS_DAMAGED;

	RslElement *element = mi->GetElementFromDistance(dist);
	if (element) {
		mi->m_flags &= ~CSimpleModelInfo::FLAG_IS_DAMAGED;
		if (ent->m_rslObject == nil)
			ent->CreateRslObject();
		RslElement *obj = (RslElement *)ent->m_rslObject;
		// the geometry has to be that of this draw distance
		if (RslElementGetGeometry(element) != RslElementGetGeometry(obj))
			RslElementSetGeometry(obj, RslElementGetGeometry(element), 4);
		IncreaseAlpha(mi);
		if (ent->m_rslObject == nil || ent->bIsVisible == false)
			return VIS_INVISIBLE;
		if (ent->GetIsOnScreen() && !ent->IsEntityOccluded()) {
			if (mi->m_alpha != 255) {
				CVisibilityComponents::InsertEntityIntoSortedList(ent, dist);
				ent->bDistanceFade = true;
				return VIS_INVISIBLE;
			}
			if (mi->m_flags & CSimpleModelInfo::FLAG_DRAW_LAST || ent->bDrawLast == true) {
				CVisibilityComponents::InsertEntityIntoSortedList(ent, dist);
				ent->bDistanceFade = false;
				return VIS_INVISIBLE;
			}
			return VIS_VISIBLE;
		}
		mi->m_alpha = 255;
		return VIS_OFFSCREEN;
	}

	// Object is not loaded, figure out what to do
	if (mi->m_flags & CSimpleModelInfo::FLAG_NO_FADE) {
		mi->m_flags &= ~CSimpleModelInfo::FLAG_IS_DAMAGED;
		// request model
		if (mi->GetLargestLodDistance() > dist - STREAM_DISTANCE)
			if (request)
				return VIS_STREAMME;
	} else {
		// We might be fading
		element = mi->GetLastElement(dist - FADE_DISTANCE);
		mi->m_flags &= ~CSimpleModelInfo::FLAG_IS_DAMAGED;
		if (element) {
			if (ent->m_rslObject == nil)
				ent->CreateRslObject();
			RslElement *obj = (RslElement *)ent->m_rslObject;
			if (RslElementGetGeometry(element) != RslElementGetGeometry(obj))
				RslElementSetGeometry(obj, RslElementGetGeometry(element), 4);
			IncreaseAlpha(mi);
			if (ent->m_rslObject == nil || ent->bIsVisible == false)
				return VIS_INVISIBLE;
			if (ent->GetIsOnScreen() && !ent->IsEntityOccluded()) {
				CVisibilityComponents::InsertEntityIntoSortedList(ent, dist);
				ent->bDistanceFade = true;
			} else
				mi->m_alpha = 255;
			return VIS_OFFSCREEN;
		}

		// request model
		if (mi->GetLargestLodDistance() > dist - (FADE_DISTANCE + STREAM_DISTANCE))
			if (request)
				return VIS_STREAMME;
	}
	return VIS_INVISIBLE;
}

bool
CRenderer::ShouldModelBeStreamed(CEntity *ent, const CVector &campos)
{
	CSimpleModelInfo *mi = (CSimpleModelInfo *)CModelInfo::GetModelInfo(ent->GetModelIndex());
	if (mi->GetModelType() == MITYPE_SIMPLE && (ent->IsDummy() || ent->IsObject()))
		if (cWorldStream::Instance()->HasInstanceOfModel(ent->GetModelIndex(), 0))
			return false;
	if (mi->GetModelType() == MITYPE_TIME)
		if (!CClock::GetIsTimeInRange(((CTimeModelInfo *)mi)->GetTimeOn(), ((CTimeModelInfo *)mi)->GetTimeOff()))
			return false;
	CVector delta = ent->GetPosition();
	delta -= campos;
	float dist = delta.Magnitude();
	if (mi->m_flags & CSimpleModelInfo::FLAG_NO_FADE) {
		if (mi->GetLargestLodDistance() > dist - STREAM_DISTANCE)
			return true;
	} else {
		if (mi->GetLargestLodDistance() > dist - (FADE_DISTANCE + STREAM_DISTANCE))
			return true;
	}
	return false;
}

void
CRenderer::ScanSectorList(CPtrList *lists)
{
	lists += ENTITYLIST_2;
	int32 i = NUMRENDERLISTS;
	while (i--) {
		CPtrNode *node = lists->first;
		lists++;
		while (node) {
			CEntity *ent = (CEntity *)node->item;
			node = node->next;
			if (ent->m_scanCode == CWorld::GetCurrentScanCode())
				continue; // already seen
			ent->m_scanCode = CWorld::GetCurrentScanCode();
			ent->bOffscreen = false;
			int32 visibility = SetupEntityVisibility(ent);
			if (ent->bUnk19 == true) {
				ent->bUnk19 = false;
				ent->bIsVisible = true;
			}
			switch (visibility) {
			case VIS_STREAMME:
				if (!CStreaming::ms_disableStreaming)
					if (!m_loadingPriority || CStreaming::ms_numModelsRequested < 10)
						CStreaming::RequestModel(ent->GetModelIndex(), 0);
				break;
			case VIS_VISIBLE: InsertEntityIntoList(ent); break;
			case VIS_INVISIBLE:
				if (!IsGlass(ent->GetModelIndex()))
					break;
				// fall through
			case VIS_OFFSCREEN: {
				ent->bOffscreen = true;
				float dx = ms_vecCameraPosition.x - ent->GetPosition().x;
				if (dx > -30.0f && dx < 30.0f) {
					float dy = ms_vecCameraPosition.y - ent->GetPosition().y;
					if (dy > -30.0f && dy < 30.0f && ms_nNoOfInVisibleEntities < NUMINVISIBLEENTITIES - 1)
						ms_aInVisibleEntityPtrs[ms_nNoOfInVisibleEntities++] = ent;
				}
				break;
			}
			}
		}
	}
}

void
CRenderer::ScanSectorList_Priority(CPtrList *lists)
{
	lists += ENTITYLIST_2;
	int32 i = NUMRENDERLISTS;
	while (i--) {
		CPtrNode *node = lists->first;
		lists++;
		while (node) {
			CEntity *ent = (CEntity *)node->item;
			node = node->next;
			if (ent->m_scanCode == CWorld::GetCurrentScanCode())
				continue; // already seen
			ent->m_scanCode = CWorld::GetCurrentScanCode();
			ent->bOffscreen = false;
			int32 visibility = SetupEntityVisibility(ent);
			if (ent->bUnk19 == true) {
				ent->bUnk19 = false;
				ent->bIsVisible = true;
			}
			switch (visibility) {
			case VIS_STREAMME:
				if (!CStreaming::ms_disableStreaming) {
					CStreaming::RequestModel(ent->GetModelIndex(), 0);
					if (!CStreaming::HasModelLoaded(ent->GetModelIndex()))
						m_loadingPriority = true;
				}
				break;
			case VIS_VISIBLE: InsertEntityIntoList(ent); break;
			case VIS_INVISIBLE:
				if (!IsGlass(ent->GetModelIndex()))
					break;
				// fall through
			case VIS_OFFSCREEN: {
				ent->bOffscreen = true;
				float dx = ms_vecCameraPosition.x - ent->GetPosition().x;
				if (dx > -30.0f && dx < 30.0f) {
					float dy = ms_vecCameraPosition.y - ent->GetPosition().y;
					if (dy > -30.0f && dy < 30.0f && ms_nNoOfInVisibleEntities < NUMINVISIBLEENTITIES - 1)
						ms_aInVisibleEntityPtrs[ms_nNoOfInVisibleEntities++] = ent;
				}
				break;
			}
			}
		}
	}
}

void
CRenderer::ScanSectorList_Subway(CPtrList *lists)
{
	lists += ENTITYLIST_2;
	int32 i = NUMRENDERLISTS;
	while (i--) {
		CPtrNode *node = lists->first;
		lists++;
		while (node) {
			CEntity *ent = (CEntity *)node->item;
			node = node->next;
			if (ent->m_scanCode == CWorld::GetCurrentScanCode())
				continue; // already seen
			ent->m_scanCode = CWorld::GetCurrentScanCode();
			if (ent->bIsSubway == true || ent->IsVehicle() || ent->IsPed() || ent->bUnk18) {
				switch (SetupEntityVisibility(ent)) {
				case VIS_VISIBLE: InsertEntityIntoList(ent); break;
				case VIS_OFFSCREEN: {
					float dx = ms_vecCameraPosition.x - ent->GetPosition().x;
					if (dx > -65.0f && dx < 65.0f) {
						float dy = ms_vecCameraPosition.y - ent->GetPosition().y;
						if (dy > -65.0f && dy < 65.0f && ms_nNoOfInVisibleEntities < NUMINVISIBLEENTITIES - 1)
							ms_aInVisibleEntityPtrs[ms_nNoOfInVisibleEntities++] = ent;
					}
					break;
				}
				}
			}
		}
	}
}

void
CRenderer::ScanSectorList_RequestModels(CPtrList *lists)
{
	lists += ENTITYLIST_2;
	int32 i = NUMRENDERLISTS;
	while (i--) {
		CPtrNode *node = lists->first;
		lists++;
		while (node) {
			CEntity *ent = (CEntity *)node->item;
			node = node->next;
			if (ent->m_scanCode != CWorld::GetCurrentScanCode()) {
				ent->m_scanCode = CWorld::GetCurrentScanCode();
				if (ShouldModelBeStreamed(ent, ms_vecCameraPosition))
					CStreaming::RequestModel(ent->GetModelIndex(), 0);
			}
		}
	}
}

void
CRenderer::RequestObjectsInFrustum()
{
	RslV2 *vw = RslCameraGetViewWindow(TheCamera.m_pRslCamera);
	REPLAY(RslV2 wide = { ReplayWiden(vw->x), ReplayWiden(vw->y) }; vw = &wide;)
	float f = RslCameraGetFarClipPlane(TheCamera.m_pRslCamera);
	RslV3 vectors[9] = { { 0.0f, 0.0f, 0.0f }, { -vw->x * f, vw->y * f, f }, { vw->x * f, vw->y * f, f },
		{ vw->x * f, -vw->y * f, f }, { -vw->x * f, -vw->y * f, f } };
	RslV2 poly[3];

	RslMatrix *cammatrix = RslNodeGetMatrix(RslCameraGetNode(TheCamera.m_pRslCamera));
	CWorld::AdvanceCurrentScanCode();
	ms_vecCameraPosition = TheCamera.GetPosition();

	if (cammatrix->at.z <= 0.0f) {
		// looking down, top corners are further away
		vectors[CORNER_LOD_LEFT] = 1.0f / f * (CVector(vectors[CORNER_FAR_TOPLEFT]) * LOD_DISTANCE);
		vectors[CORNER_LOD_RIGHT] = 1.0f / f * (CVector(vectors[CORNER_FAR_TOPRIGHT]) * LOD_DISTANCE);
	} else {
		// looking up, bottom corners are further away
		vectors[CORNER_LOD_LEFT] = 1.0f / f * (CVector(vectors[CORNER_FAR_BOTLEFT]) * LOD_DISTANCE);
		vectors[CORNER_LOD_RIGHT] = 1.0f / f * (CVector(vectors[CORNER_FAR_BOTRIGHT]) * LOD_DISTANCE);
	}
	RslV3TransformPoints(vectors, vectors, 9, cammatrix);

	if (TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_TOPDOWN &&
		TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED) {
		poly[0].x = CWorld::GetSectorX(vectors[CORNER_CAM].x);
		poly[0].y = CWorld::GetSectorX(vectors[CORNER_CAM].y);
		poly[1].x = CWorld::GetSectorX(vectors[CORNER_LOD_LEFT].x);
		poly[1].y = CWorld::GetSectorX(vectors[CORNER_LOD_LEFT].y);
		poly[2].x = CWorld::GetSectorX(vectors[CORNER_LOD_RIGHT].x);
		poly[2].y = CWorld::GetSectorX(vectors[CORNER_LOD_RIGHT].y);
		ScanSectorPoly(poly, 3, ScanSectorList_RequestModels);
	} else {
		CRect rect;
		LimitFrustumVector((CVector &)vectors[CORNER_FAR_TOPLEFT], (CVector &)vectors[CORNER_CAM], -100.0f);
		rect.ContainPoint((CVector &)vectors[CORNER_FAR_TOPLEFT]);
		LimitFrustumVector((CVector &)vectors[CORNER_FAR_TOPRIGHT], (CVector &)vectors[CORNER_CAM], -100.0f);
		rect.ContainPoint((CVector &)vectors[CORNER_FAR_TOPRIGHT]);
		LimitFrustumVector((CVector &)vectors[CORNER_FAR_BOTRIGHT], (CVector &)vectors[CORNER_CAM], -100.0f);
		rect.ContainPoint((CVector &)vectors[CORNER_FAR_BOTRIGHT]);
		LimitFrustumVector((CVector &)vectors[CORNER_FAR_BOTLEFT], (CVector &)vectors[CORNER_CAM], -100.0f);
		rect.ContainPoint((CVector &)vectors[CORNER_FAR_BOTLEFT]);
		uint32 x1 = Max(CWorld::GetSectorIndex(rect.left), 0);
		uint32 x2 = Min(CWorld::GetSectorIndex(rect.right), NUMSECTORS_X - 1);
		uint32 y1 = Max(CWorld::GetSectorIndex(rect.top), 0);
		uint32 y2 = Min(CWorld::GetSectorIndex(rect.bottom), NUMSECTORS_Y - 1);
		for (; x1 <= x2; x1++)
			for (uint32 y = y1; y <= y2; y++)
				ScanSectorList_RequestModels(CWorld::GetSector(x1, y)->m_lists);
	}
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
bool4 gbLighting; // 0x3D0B38
float CRenderer::ms_lodDistScale = 1.0f; // 0x3D7578
void *gpGlobalEnvironmentMap; // 0x3D7C40
