// CShadows
#include "shadows.h"
#include "render.h"
#include "camera.h"
#include "collision.h"
#include "game.h"
#include "clock.h"
#include "timer.h"
#include "timecycle.h"
#include "world.h"
#include "modelindices.h"
#include "pointlights.h"
#include "texlist.h"
#include "3dmarkers.h"
#include "entityext.h"
#include "display.h"

bool Draw3DPrimitive(uint32 type);

// as RwMatrixSetIdentityMacro
#define SETIDENTITY(m) \
	(m)->right.x = (m)->up.y = (m)->at.z = 1.0f; \
	(m)->right.y = (m)->right.z = (m)->up.x = 0.0f; \
	(m)->up.z = (m)->at.x = (m)->at.y = 0.0f; \
	(m)->pos.x = (m)->pos.y = (m)->pos.z = 0.0f

RslTexture *gpShadowCarTex = nil;
RslTexture *gpShadowPedTex = nil;
RslTexture *gpShadowHeliTex = nil;
RslTexture *gpShadowBikeTex = nil;
RslTexture *gpShadowBaronTex = nil;
RslTexture *gpShadowExplosionTex = nil;
RslTexture *gpShadowHeadLightsTex = nil;
RslTexture *gpOutline1Tex = nil;
RslTexture *gpOutline2Tex = nil;
RslTexture *gpOutline3Tex = nil;
RslTexture *gpBloodPoolTex = nil;
RslTexture *gpReflectionTex = nil;
RslTexture *gpWalkDontTex = nil;
RslTexture *gpPostShadowTex = nil;

CStoredShadow CShadows::asShadowsStored[MAX_STOREDSHADOWS];
CStaticShadow CShadows::aStaticShadows[MAX_STATICSHADOWS];
CPermanentShadow CShadows::aPermanentShadows[MAX_PERMAMENTSHADOWS];
CVector gCurrentViewOffs(0.0f, 0.0f, 0.0f); // subtracted from all positions when shadows are drawn; stands here: the
											// static constructor of this file clears it
uint16 CShadows::ShadowsStoredToBeRendered;

sVertexLong gShadowVertexBuffer[2048];  // 0x6199D0
static CSphere gShadowSphere;   // 0x6239D0, name ours; while vertices are stored the radius is squared
sVertexLong *gpFirstStoredVert, *gpNextStoredVert;

void
StartStoringShadow(const CVector &base)
{
	gpFirstStoredVert = gShadowVertexBuffer;
	gpNextStoredVert = gShadowVertexBuffer;
	gShadowSphere.center = base;
	gShadowSphere.radius = 0.0f;
}

void
StoreShadowVert(const CVector &texture, const CVector &pos)
{
	float distSqr = (pos - CVector(gShadowSphere.center)).MagnitudeSqr();
	gShadowSphere.radius = MaxF(distSqr, gShadowSphere.radius);
	gpNextStoredVert->u = texture.x;
	gpNextStoredVert->v = texture.y;
	gpNextStoredVert->x = pos.x + gCurrentViewOffs.x;
	gpNextStoredVert->y = pos.y + gCurrentViewOffs.y;
	gpNextStoredVert->z = pos.z + gCurrentViewOffs.z + 0.03f;
	gpNextStoredVert++;
}

void
FinishStoringShadow(CStaticShadow *shadow)
{
	if (gpNextStoredVert != gpFirstStoredVert) {
		gShadowSphere.radius = Sqrt(gShadowSphere.radius);
		*(CSphere *)&shadow->m_BoundingSphere = gShadowSphere;
		shadow->m_nNumVertices = gpNextStoredVert - gpFirstStoredVert;
		shadow->m_pVertices = new sVertexLong[shadow->m_nNumVertices];
		shadow->m_vecBase = gCurrentViewOffs;
		memcpy(shadow->m_pVertices, gpFirstStoredVert, (uint8 *)gpNextStoredVert - (uint8 *)gpFirstStoredVert);
	}
}

void
FinishStoringShadowAndRender(uint32 colour, float scale, bool unk1, float unk2)
{
	if (gpNextStoredVert != gpFirstStoredVert) {
		uint32 num = gpNextStoredVert - gpFirstStoredVert;
		gShadowSphere.radius = SqrtAsm(gShadowSphere.radius);
		RenderShadow(nil, gpFirstStoredVert, num, colour, gShadowSphere, scale, false, unk1, unk2);
	}
}

void
SetShadowRenderStates()
{
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	RslRenderStateSet((RslRenderState)2, (void *)1);
}

void
RestoreShadowRenderStates()
{
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)TRUE);
	RslRenderStateSet((RslRenderState)2, (void *)0);
}

void
SetShadowViewOffset(const CVector &offset)
{
}

void
PrepareStaticShadow(CVector *base, sVertexLong **vertices, uint32 numVertices)
{
}

// base: the vertices are relative to it, nil for those of this frame. scale: of the texture. offset: moves the texture
// (9.9: does not); then a second layer with offset 0 can follow. sphere and unk1 are not used
void
RenderShadow(CVector *base, sVertexLong *vertices, uint32 numVertices, uint32 colour, const CSphere &sphere,
	float scale, bool unk1, bool secondLayer, float offset)
{
	static RslMatrix matrix; // 0x60E690
	static cVertex3D gShadowVertices3D[1024]; // 0x60E6D0, name ours
	if (numVertices == 0)
		return;
	SETIDENTITY(&matrix);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)FALSE);
	if (numVertices >= 1024)
		return;
	CVector offset3D; //! GUESS: unused, inferred from the size of the frame; type, number and place found by trying
	CRGBA full; //! GUESS: unused, inferred from the size of the frame; type, number and place found by trying
	CRGBA quarter;
	quarter.r = (uint8)colour >> 2;
	quarter.g = (uint8)(colour >> 8) >> 2;
	quarter.b = (uint8)(colour >> 16) >> 2;
	quarter.a = (uint8)(colour >> 24) >> 2;
	for (uint32 i = 0; i < numVertices; i++) {
		gShadowVertices3D[i].SetPos(vertices[i].x, vertices[i].y, vertices[i].z);
		gShadowVertices3D[i].u = vertices[i].u;
		gShadowVertices3D[i].v = vertices[i].v;
		gShadowVertices3D[i].SetRGBA(quarter.r, quarter.g, quarter.b, quarter.a);
	}
	if (base) {
		matrix.pos.x = gCurrentViewOffs.x - base->x;
		matrix.pos.y = gCurrentViewOffs.y - base->y;
		matrix.pos.z = gCurrentViewOffs.z - base->z;
	}
	matrix.pos.x -= gCurrentViewOffs.x;
	matrix.pos.y -= gCurrentViewOffs.y;
	matrix.pos.z -= gCurrentViewOffs.z;
	if (offset != 0.0f) {
		Draw3DBegin(gShadowVertices3D, numVertices, &matrix, 0);
		gGSDevice.SetWrap(1, 1);
		static cTextureMatrix textureMatrix; // 0x6166D0
		if (offset != 9.9f)
			textureMatrix.Set(scale, offset, 1.0f, 0.0f);
		else
			textureMatrix.Set(scale, 0.0f, 1.0f, 0.0f);
		Draw3DSetTextureMatrix(&textureMatrix);
		Draw3DPrimitive(4);
		Draw3DEnd();
		textureMatrix.Set(1.0f, 0.0f, 1.0f, 0.0f);
		if (secondLayer) {
			Draw3DBegin(gShadowVertices3D, numVertices, &matrix, 0);
			textureMatrix.Set(scale, 0.0f, 1.0f, 0.0f);
			Draw3DSetTextureMatrix(&textureMatrix);
			Draw3DPrimitive(4);
			Draw3DEnd();
		}
		gGSDevice.Flush();
		gGSDevice.SetWrap(0, 0);
		gGSDevice.SetTextureScale(1.0f, 1.0f);
	} else {
		gGSDevice.SetTextureScale(scale, scale);
		Draw3DBegin(gShadowVertices3D, numVertices, &matrix, 0);
		Draw3DPrimitive(4);
		Draw3DEnd();
		gGSDevice.Flush();
	}
}

void
CShadows::Init()
{
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("particle"));
	gpShadowCarTex = RslTextureRead("shad_car", nil);
	gpShadowPedTex = RslTextureRead("shad_ped", nil);
	gpShadowHeliTex = RslTextureRead("shad_heli", nil);
	gpShadowBikeTex = RslTextureRead("shad_bike", nil);
	gpShadowBaronTex = RslTextureRead("shad_rcbaron", nil);
	gpShadowExplosionTex = RslTextureRead("shad_exp", nil);
	gpShadowHeadLightsTex = RslTextureRead("headlight_single", nil);
	gpOutline1Tex = RslTextureRead("outline_64", nil);
	gpOutline2Tex = RslTextureRead("outline2_64", nil);
	gpOutline3Tex = RslTextureRead("outline3_64", nil);
	gpBloodPoolTex = RslTextureRead("bloodpool_64", nil);
	gpWalkDontTex = RslTextureRead("walk_dont", nil);
	gpPostShadowTex = RslTextureRead("lamp_shad_64", nil);
	CTexListStore::PopCurrentTexList();

	for (int32 i = 0; i < MAX_STATICSHADOWS; i++) {
		aStaticShadows[i].m_nId = 0;
		aStaticShadows[i].m_pVertices = nil;
	}
	for (int32 i = 0; i < MAX_PERMAMENTSHADOWS; i++)
		aPermanentShadows[i].m_nType = SHADOWTYPE_NONE;
}

void
CShadows::AddPermanentShadow(uint8 type, RslTexture *tex, CVector *pos, float frontX, float frontY, float sideX,
	float sideY, int16 intensity, uint8 r, uint8 g, uint8 b, float z, uint32 time, float scale)
{
	int32 slot = 0;
	while (slot < MAX_PERMAMENTSHADOWS && aPermanentShadows[slot].m_nType != SHADOWTYPE_NONE)
		slot++;
	if (slot < MAX_PERMAMENTSHADOWS) {
		aPermanentShadows[slot].m_nType = type;
		aPermanentShadows[slot].m_pTexture = tex;
		aPermanentShadows[slot].m_vecPos = *pos;
		aPermanentShadows[slot].m_vecFront.x = frontX;
		aPermanentShadows[slot].m_vecFront.y = frontY;
		aPermanentShadows[slot].m_vecSide.x = sideX;
		aPermanentShadows[slot].m_vecSide.y = sideY;
		aPermanentShadows[slot].m_nIntensity = intensity;
		aPermanentShadows[slot].m_nRed = r;
		aPermanentShadows[slot].m_nGreen = g;
		aPermanentShadows[slot].m_nBlue = b;
		aPermanentShadows[slot].m_fZDistance = z;
		aPermanentShadows[slot].m_nLifeTime = time;
		aPermanentShadows[slot].m_nTimeCreated = CTimer::GetTimeInMilliseconds();
	}
}

bool
CShadows::StoreStaticShadow(uintptr id, uint8 type, RslTexture *tex, CVector *pos, float frontX, float frontY,
	float sideX, float sideY, int16 intensity, uint8 r, uint8 g, uint8 b, float z, float scale, float drawDist,
	bool temporary, float upDist, bool unk1, float unk2)
{
	float distSqr = SQR(pos->x - TheCamera.GetPosition().x) + SQR(pos->y - TheCamera.GetPosition().y);
	if (distSqr < SQR(drawDist) || drawDist == 0.0f) {
		if (drawDist != 0.0f) {
			float dist = Sqrt(distSqr);
			if (dist < drawDist * 0.75f)
				;
			else {
				float mult = 1.0f - (dist - drawDist * 0.75f) * (4.0f / drawDist);
				intensity = (int32)(intensity * mult);
				r = (int32)(r * mult);
				g = (int32)(g * mult);
				b = (int32)(b * mult);
			}
		}

		int16 slot = 0;
		while (
			slot < MAX_STATICSHADOWS && !(id == aStaticShadows[slot].m_nId && aStaticShadows[slot].m_pVertices != nil))
			slot++;
		if (slot < MAX_STATICSHADOWS) {
			if (Abs(pos->x - aStaticShadows[slot].m_vecPosn.x) < upDist &&
					Abs(pos->y - aStaticShadows[slot].m_vecPosn.y) < upDist ||
				Abs(pos->x - aStaticShadows[slot].m_vecPosn.x) < 0.05f &&
					Abs(pos->y - aStaticShadows[slot].m_vecPosn.y) < 0.05f &&
					Abs(pos->z - aStaticShadows[slot].m_vecPosn.z) < 2.0f &&
					frontX == aStaticShadows[slot].m_vecFront.x && frontY == aStaticShadows[slot].m_vecFront.y &&
					sideX == aStaticShadows[slot].m_vecSide.x && sideY == aStaticShadows[slot].m_vecSide.y) {
				aStaticShadows[slot].m_bJustCreated = true;
				aStaticShadows[slot].m_nType = type;
				aStaticShadows[slot].m_pTexture = tex;
				aStaticShadows[slot].m_nIntensity = intensity;
				aStaticShadows[slot].m_nRed = r;
				aStaticShadows[slot].m_nGreen = g;
				aStaticShadows[slot].m_nBlue = b;
				aStaticShadows[slot].m_fZDistance = z;
				aStaticShadows[slot].m_fScale = scale;
				aStaticShadows[slot].m_bTemp = temporary;
				aStaticShadows[slot].m_nTimeCreated = CTimer::GetTimeInMilliseconds();
				aStaticShadows[slot].unk_70 = unk1;
				aStaticShadows[slot].unk_64 = unk2;
				return true;
			}
			aStaticShadows[slot].Free();
		} else {
			slot = 0;
			while (slot < MAX_STATICSHADOWS && aStaticShadows[slot].m_pVertices != nil)
				slot++;
			if (slot == MAX_STATICSHADOWS)
				return true;
		}
		aStaticShadows[slot].m_nId = id;
		aStaticShadows[slot].m_nType = type;
		aStaticShadows[slot].m_pTexture = tex;
		aStaticShadows[slot].m_nIntensity = intensity;
		aStaticShadows[slot].m_nRed = r;
		aStaticShadows[slot].m_nGreen = g;
		aStaticShadows[slot].m_nBlue = b;
		aStaticShadows[slot].m_fZDistance = z;
		aStaticShadows[slot].m_fScale = scale;
		aStaticShadows[slot].m_vecPosn = *pos;
		aStaticShadows[slot].m_vecFront.x = frontX;
		aStaticShadows[slot].m_vecFront.y = frontY;
		aStaticShadows[slot].m_vecSide.x = sideX;
		aStaticShadows[slot].m_vecSide.y = sideY;
		aStaticShadows[slot].m_bJustCreated = true;
		aStaticShadows[slot].m_bTemp = temporary;
		aStaticShadows[slot].m_nTimeCreated = CTimer::GetTimeInMilliseconds();
		aStaticShadows[slot].unk_70 = unk1;
		aStaticShadows[slot].unk_64 = unk2;
		GeneratePolysForStaticShadow(slot);
		if (aStaticShadows[slot].m_pVertices == nil)
			return false;
	}
	return true;
}

void
CShadows::StoreShadowToBeRendered(uint8 texture, CVector *pos, float frontX, float frontY, float sideX, float sideY,
	int16 intensity, uint8 r, uint8 g, uint8 b)
{
	switch (texture) {
	case SHADOWTEX_NONE: break;
	case SHADOWTEX_CAR:
		StoreShadowToBeRendered(
			SHADOWTYPE_DARK, gpShadowCarTex, pos, frontX, frontY, sideX, sideY, intensity, r, g, b, 15.0f, false, 1.0f);
		break;
	case SHADOWTEX_PED:
		StoreShadowToBeRendered(
			SHADOWTYPE_DARK, gpShadowPedTex, pos, frontX, frontY, sideX, sideY, intensity, r, g, b, 15.0f, false, 1.0f);
		break;
	case SHADOWTEX_EXPLOSION:
		StoreShadowToBeRendered(SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, pos, frontX, frontY, sideX, sideY, intensity,
			r, g, b, 15.0f, false, 1.0f);
		break;
	case SHADOWTEX_HELI:
		StoreShadowToBeRendered(SHADOWTYPE_DARK, gpShadowHeliTex, pos, frontX, frontY, sideX, sideY, intensity, r, g, b,
			15.0f, false, 1.0f);
		break;
	case SHADOWTEX_HEADLIGHTS:
		StoreShadowToBeRendered(SHADOWTYPE_ADDITIVE, gpShadowHeadLightsTex, pos, frontX, frontY, sideX, sideY,
			intensity, r, g, b, 15.0f, false, 1.0f);
		break;
	case SHADOWTEX_BLOOD:
		StoreShadowToBeRendered(
			SHADOWTYPE_DARK, gpBloodPoolTex, pos, frontX, frontY, sideX, sideY, intensity, r, g, b, 15.0f, false, 1.0f);
		break;
	}
}

void
CShadows::StoreShadowToBeRendered(uint8 type, RslTexture *tex, CVector *pos, float frontX, float frontY, float sideX,
	float sideY, int16 intensity, uint8 r, uint8 g, uint8 b, float z, bool drawOnWater, float scale,
	bool drawOnBuildings, bool unk2, float unk3)
{
	if (ShadowsStoredToBeRendered < MAX_STOREDSHADOWS) {
		CStoredShadow &shadow = asShadowsStored[ShadowsStoredToBeRendered];
		shadow.m_ShadowType = type;
		shadow.m_pTexture = tex;
		shadow.m_vecPos = *pos;
		shadow.m_vecFront.x = frontX;
		shadow.m_vecFront.y = frontY;
		shadow.m_vecSide.x = sideX;
		shadow.m_vecSide.y = sideY;
		shadow.m_nIntensity = intensity;
		shadow.m_nRed = r;
		shadow.m_nGreen = g;
		shadow.m_nBlue = b;
		shadow.m_fZDistance = z;
		shadow.bDrawOnWater = drawOnWater;
		shadow.bDrawOnBuildings = drawOnBuildings;
		shadow.m_fScale = scale;
		shadow.unk_37 = unk2;
		shadow.unk_28 = unk3;
		ShadowsStoredToBeRendered++;
	}
}

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
static inline float
ATan2(float y, float x)
{
	if (y == 0.0f && x == 0.0f)
		return 0.0f;
	return atan2f(y, x);
}
static inline float
GetHeading(CPlaceable *placeable)
{
	return ATan2(-placeable->fx, placeable->fy);
}

void
CShadows::StoreShadowForVehicle(CVehicle *vehicle, VEH_SHD_TYPE type)
{
	RslTexture *tex = gpShadowCarTex;
	if (pTimeCycle->GetShadowStrength() != 0) {
		CVector carPos = vehicle->GetPosition();
		CVector camPos = TheCamera.GetPosition();
		float distSqr = SQR(carPos.x - camPos.x) + SQR(carPos.y - camPos.y);
		if (CCutsceneMgr::IsRunning())
			distSqr /= SQR(TheCamera.LODDistMultiplier) * 4.0f;

		float drawDist;
		bool inRange = false;
		switch (type) {
		case VEH_SHD_TYPE_HELI:
			if (distSqr < SQR(144.0f))
				inRange = true;
			drawDist = 144.0f;
			break;
		case VEH_SHD_TYPE_SEAPLANE:
		case VEH_SHD_TYPE_RCPLANE:
			if (distSqr < SQR(144.0f))
				inRange = true;
			drawDist = 144.0f;
			break;
		default:
			if (distSqr < SQR(18.0f))
				inRange = true;
			drawDist = 18.0f;
			break;
		}

		if (inRange) {
			float dist = Sqrt(distSqr);
			int16 strength;
			if (dist < drawDist * 0.75f)
				strength = pTimeCycle->GetShadowStrength();
			else
				strength =
					pTimeCycle->m_nCurrentShadowStrength * (1.0f - (dist - drawDist * 0.75f) / (drawDist * 0.25f));

			uint32 model = vehicle->GetModelIndex();
			CColModel *colModel = CModelInfo::GetColModel(model);
			const CVector &max = colModel->boundingBox.max;
			const CVector &min = colModel->boundingBox.min;
			float length = max.y - min.y;
			float width = max.x - min.x;
			float height = max.z - min.z;
			float size = 1.0f;
			switch (model) {
			case MI_DODO:
				length *= 0.9f;
				width *= 0.4f;
				break;
			case MI_RCGOBLIN:
			case MI_RCRAIDER:
				length *= 1.5f;
				width *= 2.0f;
				size = 0.2f;
				break;
			case MI_HUNTER:
			case MI_MAVERICK:
			case MI_POLMAV:
			case MI_VCNMAV:
			case (uint32)-985:
			case (uint32)-986:
				width *= 3.0f;
				length *= 1.4f;
				size *= 0.5f;
				break;
			case MI_PIZZABOY:
			case MI_NOODLEBOY:
			case MI_PCJ600:
			case MI_FAGGIO:
				length *= 1.2f;
				size = 0.05f;
				break;
			case MI_ANGEL:
			case MI_FREEWAY:
			case MI_AVENGER:
			case MI_MANCHEZ:
			case MI_SANCHEZ:
				length *= 1.5f;
				size = 0.03f;
				break;
			}

			float offset = (length / 2 - colModel->boundingBox.max.y) * size;
			carPos.x -= vehicle->GetForward().x * offset;
			carPos.y -= vehicle->GetForward().y * offset;

			switch (type) {
			case VEH_SHD_TYPE_BIKE: {
				float lean = Abs(((CBike *)vehicle)->m_fLeanLRAngle);
				float mul = 1.0f;
				mul += 5.092958f * lean;
				if (vehicle->GetStatus() == STATUS_ABANDONED) {
					float z = Abs(vehicle->GetRight().z);
					if (z > 0.6f)
						mul += 4.0f * z;
				}
				width *= mul;
				tex = gpShadowBikeTex;
				break;
			}
			case VEH_SHD_TYPE_HELI: tex = gpShadowHeliTex; break;
			case VEH_SHD_TYPE_SEAPLANE:
				strength = pTimeCycle->GetShadowStrength();
				tex = gpShadowBaronTex;
				break;
			case VEH_SHD_TYPE_RCPLANE:
				tex = gpShadowBaronTex;
				length *= 1.5f;
				width *= 2.2f;
				break;
			case VEH_SHD_TYPE_CAR: tex = gpShadowCarTex; break;
			}

			CVector front, side;
			front.x = vehicle->GetForward().x;
			front.y = vehicle->GetForward().y;
			side.x = vehicle->GetRight().x;
			side.y = vehicle->GetRight().y;
			switch (type) {
			case VEH_SHD_TYPE_BIKE:
				if (Abs(vehicle->GetRight().z) > 0.6f) {
					side.x = vehicle->GetUp().x;
					side.y = vehicle->GetUp().y;
				}
				break;
			case VEH_SHD_TYPE_HELI:
				if (Abs(vehicle->GetRight().z) > 0.57f) {
					side.x = vehicle->GetUp().x;
					side.y = vehicle->GetUp().y;
				}
				if (Abs(vehicle->GetForward().z) > 0.57f) {
					front.x = vehicle->GetUp().x;
					front.y = vehicle->GetUp().y;
				}
				break;
			default: {
				CVector forward(-Sin(GetHeading(vehicle)), Cos(GetHeading(vehicle)), 0.0f);
				CVector right = CrossProduct(forward, CVector(0.0f, 0.0f, 1.0f));
				float minFront = height / length;
				if (front.Magnitude2D() < minFront) {
					front.x = forward.x * minFront;
					front.y = forward.y * minFront;
				}
				float minSide = height / width;
				if (side.Magnitude2D() < 0.5f) {
					side.x = right.x * minSide;
					side.y = right.y * minSide;
				}
				break;
			}
			}

			bool drawOnBuildings;
			switch (model) {
			case MI_RCBANDIT:
			case MI_RCGOBLIN:
			case MI_RCRAIDER:
			case (uint32)-955: drawOnBuildings = true; break;
			default: drawOnBuildings = vehicle == FindPlayerVehicle(); break;
			}

			if (vehicle->GetUp().z > 0.0f)
				StoreShadowToBeRendered(SHADOWTYPE_DARK, tex, &carPos, front.x * (length / 2), front.y * (length / 2),
					side.x * (width / 2), side.y * (width / 2), strength, strength, strength, strength, 4.5f, false,
					1.0f, drawOnBuildings);
			else
				StoreShadowToBeRendered(SHADOWTYPE_DARK, tex, &carPos, front.x * (length / 2), front.y * (length / 2),
					-side.x * (width / 2), -side.y * (width / 2), strength, strength, strength, strength, 4.5f, false,
					1.0f, drawOnBuildings);
		}
	}
}

void
CShadows::StoreCarLightShadow(CVehicle *vehicle, uintptr id, RslTexture *tex, CVector *pos, float frontX, float frontY,
	float sideX, float sideY, uint8 r, uint8 g, uint8 b, float maxViewAngle, bool unk1, float unk2, float scale)
{
	CVector camPos = TheCamera.GetPosition();
	float distSqr = SQR(pos->x - camPos.x) + SQR(pos->y - camPos.y);
	bool specialCam;
	if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN ||
		TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED || CCutsceneMgr::IsRunning() ||
		vehicle == FindPlayerVehicle())
		specialCam = true;
	else
		specialCam = false;
	if (distSqr < SQR(27.0f) || specialCam) {
		if (specialCam ||
			(pos->x - TheCamera.GetPosition().x) * TheCamera.CamFrontXNorm +
					(pos->y - TheCamera.GetPosition().y) * TheCamera.CamFrontYNorm >
				-maxViewAngle) {
			float dist = Sqrt(distSqr);
			if (dist < 20.25f || specialCam)
				;
			else {
				float mult = 1.0f - (dist - 18.0f) * (3.0f / 27.0f);
				r = (int32)(r * mult);
				g = (int32)(g * mult);
				b = (int32)(b * mult);
			}
			StoreShadowToBeRendered(SHADOWTYPE_ADDITIVE, tex, pos, frontX, frontY, sideX, sideY, 128, r, g, b, 6.0f,
				false, scale, vehicle == FindPlayerVehicle(), unk1, unk2);
		}
	}
}

void
CShadows::StoreShadowForPed(
	CPed *ped, float displacementX, float displacementY, float frontX, float frontY, float sideX, float sideY)
{
	if (ped->bIsVisible == true) {
		if (!(ped->bInVehicle && ped->m_nPedState != PED_DRAG_FROM_CAR && ped->m_nPedState != PED_EXIT_CAR)) {
			if (pTimeCycle->GetShadowStrength() != 0)
				StoreShadowForPedObject(ped, displacementX, displacementY, frontX, frontY, sideX, sideY);
		}
	}
}

void
CShadows::StoreShadowForPedObject(
	CEntity *ped, float displacementX, float displacementY, float frontX, float frontY, float sideX, float sideY)
{
	CVector pedPos = ped->GetPosition();
	float distSqr = SQR(pedPos.x - TheCamera.GetPosition().x) + SQR(pedPos.y - TheCamera.GetPosition().y);
	if (distSqr < SQR(13.0f)) {
		CPlayerPed *player = FindPlayerPed();
		bool isPlayer = player == ped;
		if (ped == player || TheCamera.IsSphereVisible(ped->GetPosition(), 2.0f)) {
			float dist = Sqrt(distSqr);
			int16 strength;
			if (dist < 6.5f)
				strength = pTimeCycle->GetShadowStrength();
			else
				strength = pTimeCycle->GetShadowStrength() * (1.0f - (dist - 6.5f) * (4.0f / 26.0f));
			pedPos.x += displacementX;
			pedPos.y += displacementY;
			int32 state = ((CPed *)ped)->m_nPedState;
			if (state == 58 || state == PED_EXIT_CAR || state == 47 || state == 48) {
				RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup((RslElementGroup *)ped->m_rslObject);
				int32 idx = RslTAnimIDGetIndex(tree, ((CPed *)ped)->m_pFrames[1]->nodeID);
				RslMatrix *matrix = RslTAnimTreeGetMatrixArray(tree) + idx;
				CMatrix mat(matrix, false);
				CVector offset = mat.GetPosition() - ped->GetPosition();
				pedPos.x += offset.x;
				pedPos.y += offset.y;
			}
			StoreShadowToBeRendered(SHADOWTYPE_DARK, gpShadowPedTex, &pedPos, frontX, frontY, sideX, sideY, strength,
				strength, strength, strength, 4.0f, false, 1.0f, isPlayer);
		}
	}
}

void
CShadows::StoreShadowForPole(
	CEntity *entity, float offsetX, float offsetY, float offsetZ, float poleHeight, float poleWidth, uintptr id)
{
	if (pTimeCycle->m_nCurrentPoleShadowStrength != 0) {
		if (entity->GetUp().z < 0.5f)
			return;
		int32 strength = pTimeCycle->m_nCurrentPoleShadowStrength * (entity->GetUp().z - 0.5f) * 2.0f;
		CVector polePos = entity->GetPosition();
		polePos.x += offsetY * entity->GetForward().x + offsetX * entity->GetRight().x;
		polePos.y += offsetY * entity->GetForward().y + offsetX * entity->GetRight().y;
		polePos.z += offsetZ;
		float frontX = -pTimeCycle->GetSunDirection().x * (poleHeight / 2);
		float frontY = -pTimeCycle->GetSunDirection().y * (poleHeight / 2);
		polePos.x += frontX;
		polePos.y += frontY;
		uint32 shadowId = id + 51;
		StoreStaticShadow((uintptr)entity + shadowId, SHADOWTYPE_DARK, gpPostShadowTex, &polePos, frontX, frontY,
			pTimeCycle->m_fShadowSideX[pTimeCycle->m_CurrentStoredValue] * poleWidth,
			pTimeCycle->m_fShadowSideY[pTimeCycle->m_CurrentStoredValue] * poleWidth, 2 * strength / 3, 0, 0, 0, 15.0f,
			1.0f, 40.0f, false, 0.0f);
	}
}

void
CShadows::SetRenderModeForShadowType(uint8 type)
{
	switch (type) {
	case SHADOWTYPE_DARK:
		RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		break;
	case SHADOWTYPE_ADDITIVE:
		RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
		break;
	case SHADOWTYPE_INVCOLOR:
		RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDZERO);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCCOLOR);
		break;
	}
}

void
CShadows::RenderStoredShadows()
{
	SetShadowRenderStates();
	SetShadowViewOffset(gCurrentViewOffs);
	for (int32 i = 0; i < ShadowsStoredToBeRendered; i++)
		asShadowsStored[i].bRendered = false;
	for (int32 i = 0; i < ShadowsStoredToBeRendered; i++) {
		if (!asShadowsStored[i].bRendered) {
			SetRenderModeForShadowType(asShadowsStored[i].m_ShadowType);
			RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(asShadowsStored[i].m_pTexture));
			for (int32 j = i; j < ShadowsStoredToBeRendered; j++) {
				if (asShadowsStored[i].m_ShadowType == asShadowsStored[j].m_ShadowType &&
					asShadowsStored[i].m_pTexture == asShadowsStored[j].m_pTexture) {
					float width = Abs(asShadowsStored[j].m_vecFront.x) + Abs(asShadowsStored[j].m_vecSide.x);
					float height = Abs(asShadowsStored[j].m_vecFront.y) + Abs(asShadowsStored[j].m_vecSide.y);
					CVector &shadowPos = asShadowsStored[j].m_vecPos;
					float fStartX = shadowPos.x - width;
					float fEndX = shadowPos.x + width;
					float fStartY = shadowPos.y - height;
					float fEndY = shadowPos.y + height;
					int32 nStartX = Max(CWorld::GetSectorIndex(fStartX), 0);
					int32 nStartY = Max(CWorld::GetSectorIndex(fStartY), 0);
					int32 nEndX = Min(CWorld::GetSectorIndex(fEndX), NUMSECTORS_X - 1);
					int32 nEndY = Min(CWorld::GetSectorIndex(fEndY), NUMSECTORS_X - 1);
					CWorld::AdvanceCurrentScanCode();
					StartStoringShadow(shadowPos);
					for (int32 y = nStartY; y <= nEndY; y++) {
						for (int32 x = nStartX; x <= nEndX; x++) {
							CSector *sector = CWorld::GetSector(x, y);
							if ((&asShadowsStored[j])->bDrawOnBuildings) {
								CastPlayerShadowSectorList(sector->m_lists[ENTITYLIST_BUILDINGS], fStartX, fStartY,
									fEndX, fEndY, &shadowPos, asShadowsStored[j].m_vecFront.x,
									asShadowsStored[j].m_vecFront.y, asShadowsStored[j].m_vecSide.x,
									asShadowsStored[j].m_vecSide.y, asShadowsStored[j].m_fZDistance);
								CastPlayerShadowSectorList(sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], fStartX,
									fStartY, fEndX, fEndY, &shadowPos, asShadowsStored[j].m_vecFront.x,
									asShadowsStored[j].m_vecFront.y, asShadowsStored[j].m_vecSide.x,
									asShadowsStored[j].m_vecSide.y, asShadowsStored[j].m_fZDistance);
							} else {
								CastShadowSectorList(sector->m_lists[ENTITYLIST_BUILDINGS], fStartX, fStartY, fEndX,
									fEndY, &shadowPos, asShadowsStored[j].m_vecFront.x, asShadowsStored[j].m_vecFront.y,
									asShadowsStored[j].m_vecSide.x, asShadowsStored[j].m_vecSide.y,
									asShadowsStored[j].m_fZDistance);
								CastShadowSectorList(sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], fStartX, fStartY,
									fEndX, fEndY, &shadowPos, asShadowsStored[j].m_vecFront.x,
									asShadowsStored[j].m_vecFront.y, asShadowsStored[j].m_vecSide.x,
									asShadowsStored[j].m_vecSide.y, asShadowsStored[j].m_fZDistance);
							}
						}
					}
					asShadowsStored[j].bRendered = true;
					REPLAY(ReplayMoves((uintptr)asShadowsStored[j].m_pTexture, &shadowPos.x);
						ReplayGround(asShadowsStored[j]);)
					FinishStoringShadowAndRender(asShadowsStored[j].m_nIntensity << 24 |
							asShadowsStored[j].m_nBlue << 16 | asShadowsStored[j].m_nGreen << 8 |
							asShadowsStored[j].m_nRed,
						asShadowsStored[j].m_fScale, asShadowsStored[j].unk_37 != 0, asShadowsStored[j].unk_28);
				}
			}
		}
	}
	REPLAY(ReplayKey(0);)
	RestoreShadowRenderStates();
	ShadowsStoredToBeRendered = 0;
}

#ifdef LCS_LIBRW
// The shadow or the light of a lamp at a place between two ticks, a: 0 the first, 1 the second. Moved with its thing in
// one piece it would sink into the ground where that rises. Gives the number of vertices, as RenderShadow takes them
uint32
CShadows::CastBetween(const CStoredShadow &from, const CStoredShadow &to, float a, const sVertexLong **vertices)
{
	CVector pos = from.m_vecPos + (to.m_vecPos - from.m_vecPos) * a;
	const CVector2D front = from.m_vecFront + (to.m_vecFront - from.m_vecFront) * a;
	const CVector2D side = from.m_vecSide + (to.m_vecSide - from.m_vecSide) * a;
	const float width = Abs(front.x) + Abs(side.x), height = Abs(front.y) + Abs(side.y);
	const float startX = pos.x - width, endX = pos.x + width, startY = pos.y - height, endY = pos.y + height;
	const int32 firstX = Max(CWorld::GetSectorIndex(startX), 0), firstY = Max(CWorld::GetSectorIndex(startY), 0);
	const int32 lastX = Min(CWorld::GetSectorIndex(endX), NUMSECTORS_X - 1);
	const int32 lastY = Min(CWorld::GetSectorIndex(endY), NUMSECTORS_X - 1);
	CWorld::AdvanceCurrentScanCode();
	StartStoringShadow(pos);
	for (int32 y = firstY; y <= lastY; y++)
		for (int32 x = firstX; x <= lastX; x++) {
			CPtrList *lists = CWorld::GetSector(x, y)->m_lists;
			const int32 kinds[2] = { ENTITYLIST_BUILDINGS, ENTITYLIST_BUILDINGS_OVERLAP };
			for (int32 i = 0; i < 2; i++)
				(to.bDrawOnBuildings ? CastPlayerShadowSectorList : CastShadowSectorList)(lists[kinds[i]], startX,
					startY, endX, endY, &pos, front.x, front.y, side.x, side.y, to.m_fZDistance);
		}
	*vertices = gpFirstStoredVert;
	const uint32 num = gpNextStoredVert - gpFirstStoredVert;
	return num < 1024 ? num : 0;
}
#endif

void
CShadows::RenderStaticShadows()
{
	SetShadowRenderStates();
	for (int32 i = 0; i < MAX_STATICSHADOWS; i++)
		aStaticShadows[i].m_bRendered = false;
	CStaticShadow *shadow = aStaticShadows;
	CStaticShadow *end = shadow + MAX_STATICSHADOWS;
	for (; shadow != end; shadow++) {
		if (shadow->m_pVertices && !shadow->m_bRendered) {
			SetRenderModeForShadowType(shadow->m_nType);
			RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(shadow->m_pTexture));
			// all shadows with the same state and texture together
			for (CStaticShadow *other = shadow; other != end; other++) {
				if (other->m_pVertices && other->m_nType == shadow->m_nType &&
					other->m_pTexture == shadow->m_pTexture) {
					PrepareStaticShadow(&other->m_vecBase, &other->m_pVertices, other->m_nNumVertices);
					REPLAY(ReplayMoves(other->m_nId, &other->m_vecPosn.x);)
					RenderShadow(&other->m_vecBase, other->m_pVertices, other->m_nNumVertices,
						other->m_nIntensity << 24 | other->m_nBlue << 16 | other->m_nGreen << 8 | other->m_nRed,
						(const CSphere &)other->m_BoundingSphere, other->m_fScale, false, other->unk_70, other->unk_64);
					other->m_bRendered = true;
				}
			}
		}
	}
	REPLAY(ReplayKey(0);)
	RestoreShadowRenderStates();
}

void
CShadows::GeneratePolysForStaticShadow(int16 id)
{
	float width = Abs(aStaticShadows[id].m_vecFront.x) + Abs(aStaticShadows[id].m_vecSide.x);
	float height = Abs(aStaticShadows[id].m_vecFront.y) + Abs(aStaticShadows[id].m_vecSide.y);
	CVector shadowPos = aStaticShadows[id].m_vecPosn;
	float fStartX = shadowPos.x - width;
	float fEndX = shadowPos.x + width;
	float fStartY = shadowPos.y - height;
	float fEndY = shadowPos.y + height;
	int32 nStartX = Max(CWorld::GetSectorIndex(fStartX), 0);
	int32 nStartY = Max(CWorld::GetSectorIndex(fStartY), 0);
	int32 nEndX = Min(CWorld::GetSectorIndex(fEndX), NUMSECTORS_X - 1);
	int32 nEndY = Min(CWorld::GetSectorIndex(fEndY), NUMSECTORS_X - 1);
	CWorld::AdvanceCurrentScanCode();
	StartStoringShadow(shadowPos);
	for (int32 y = nStartY; y <= nEndY; y++) {
		for (int32 x = nStartX; x <= nEndX; x++) {
			CSector *sector = CWorld::GetSector(x, y);
			CastShadowSectorList(sector->m_lists[ENTITYLIST_BUILDINGS], fStartX, fStartY, fEndX, fEndY, &shadowPos,
				aStaticShadows[id].m_vecFront.x, aStaticShadows[id].m_vecFront.y, aStaticShadows[id].m_vecSide.x,
				aStaticShadows[id].m_vecSide.y, aStaticShadows[id].m_fZDistance);
			CastShadowSectorList(sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], fStartX, fStartY, fEndX, fEndY,
				&shadowPos, aStaticShadows[id].m_vecFront.x, aStaticShadows[id].m_vecFront.y,
				aStaticShadows[id].m_vecSide.x, aStaticShadows[id].m_vecSide.y, aStaticShadows[id].m_fZDistance);
		}
	}
	FinishStoringShadow(&aStaticShadows[id]);
}

#define CAST_SHADOW_SECTOR_LIST(CONDITION) \
	CPtrNode *node = list.first; \
	while (node) { \
		CEntity *entity = (CEntity *)node->item; \
		uint16 scanCode = entity->m_scanCode; \
		node = node->next; \
		if (scanCode != CWorld::GetCurrentScanCode()) { \
			entity->m_scanCode = CWorld::GetCurrentScanCode(); \
			if (CONDITION && entity->GetUp().z > 0.97f) { \
				CRect bound = entity->GetBoundRect(); \
				if (startX < bound.right && endX > bound.left && startY < bound.bottom && endY > bound.top) { \
					if (pos->z - z < entity->GetPosition().z + entity->GetColModel()->boundingBox.max.z && \
						entity->GetPosition().z + entity->GetColModel()->boundingBox.min.z < pos->z) \
						CastShadowEntityXY(entity, startX, startY, endX, endY, pos, frontX, frontY, sideX, sideY, z); \
				} \
			} \
		} \
	}

void
CShadows::CastShadowSectorList(CPtrList &list, float startX, float startY, float endX, float endY, CVector *pos,
	float frontX, float frontY, float sideX, float sideY, float z)
{
	CAST_SHADOW_SECTOR_LIST(entity->GetUsesCollision() && entity->bDontCastShadowsOn == false)
}

void
CShadows::CastPlayerShadowSectorList(CPtrList &list, float startX, float startY, float endX, float endY, CVector *pos,
	float frontX, float frontY, float sideX, float sideY,
	float z){ CAST_SHADOW_SECTOR_LIST(entity -> GetUsesCollision()) }

// Cuts the polygon List[in] along the line from START to END and leaves the part on one side in List[out]
// distance of point p from the edge that starts at a, times the length of the edge
#define CROSS(p, a) (((p).x - (a).x) * distY - ((p).y - (a).y) * distX)
#define COPY_VERTEX(n, j) \
	outTex[n].x = inTex[j].x; \
	outTex[n].y = inTex[j].y; \
	outList[n].x = inList[j].x; \
	outList[n++].y = inList[j].y;

static inline float Interpolate(float cur, float prev, const float &scale, const float &rest)
{
	return cur * scale + prev * rest;
}

#define SPLIT_EDGE(n, prev, cur) \
	outTex[n].x = Interpolate(inTex[cur].x, inTex[prev].x, scale, rest); \
	outTex[n].y = Interpolate(inTex[cur].y, inTex[prev].y, scale, rest); \
	outList[n].x = Interpolate(inList[cur].x, inList[prev].x, scale, rest); \
	outList[n++].y = Interpolate(inList[cur].y, inList[prev].y, scale, rest);
// clip the polygon at the edge from START to END: in and out swap their places every time
#define CLIP_POLYGON(START, END) \
	{ \
		outList = List[out]; \
		inList = List[in]; \
		outTex = Texture[out]; \
		inTex = Texture[in]; \
		numIn = numVerts; \
		numVerts = 0; \
		state = 0; \
		for (int32 j = 0; j < numIn; j++) { \
			distX = END.x - START.x; \
			distY = END.y - START.y; \
			cp = CROSS(inList[j], START); \
			if (cp > 0.0f) { \
				switch (state) { \
				case 0: COPY_VERTEX(numVerts, j) break; \
				case 1: COPY_VERTEX(numVerts, j) break; \
				case 2: { \
					int32 prev = j - 1; \
					prevcp = CROSS(inList[prev], START); \
					scale = Abs(prevcp) / (Abs(prevcp) + Abs(cp)); \
					float rest = 1.0f - scale; \
					SPLIT_EDGE(numVerts, prev, j) \
					COPY_VERTEX(numVerts, j) \
					break; \
				} \
				} \
				state = 1; \
			} else { \
				switch (state) { \
				case 1: { \
					int32 prev = j - 1; \
					prevcp = CROSS(inList[prev], START); \
					scale = Abs(prevcp) / (Abs(prevcp) + Abs(cp)); \
					float rest = 1.0f - scale; \
					SPLIT_EDGE(numVerts, prev, j) \
					break; \
				} \
				} \
				state = 2; \
			} \
		} \
		cp = CROSS(inList[0], START); \
		if (cp > 0.0f && state == 2 || cp <= 0.0f && state == 1) { \
			prevcp = CROSS(inList[numIn - 1], START); \
			scale = Abs(prevcp) / (Abs(prevcp) + Abs(cp)); \
			float rest = 1.0f - scale; \
			SPLIT_EDGE(numVerts, numIn - 1, 0) \
		} \
	}

// The address is worked out as a number, in two steps on one variable: the original multiplies t * 10 twice, so the
// first product is overwritten. Name ours
static inline CColTrianglePlane *
GetTrianglePlane(CColModel *colModel, int32 i)
{
	uintptr address = i * sizeof(CColTrianglePlane);
	address += (uintptr)colModel->trianglePlanes;
	return (CColTrianglePlane *)address;
}

void
CShadows::CastShadowEntityXY(CEntity *entity, float startX, float startY, float endX, float endY, CVector *pos,
	float frontX, float frontY, float sideX, float sideY, float z)
{
	static CVector List[2][10];
	static CVector Texture[2][10];
	static CVector Points[4];

	CColModel *colModel = entity->GetColModel();
	CCollision::CalculateTrianglePlanes(colModel);

	float frontRight = frontX * entity->GetRight().x + frontY * entity->GetRight().y;
	float frontForward = frontX * entity->GetForward().x + frontY * entity->GetForward().y;
	float sideRight = sideX * entity->GetRight().x + sideY * entity->GetRight().y;
	float sideForward = sideX * entity->GetForward().x + sideY * entity->GetForward().y;
	float lengthRight = (pos->x - entity->GetPosition().x) * entity->GetRight().x +
		(pos->y - entity->GetPosition().y) * entity->GetRight().y;
	float lengthForward = (pos->x - entity->GetPosition().x) * entity->GetForward().x +
		(pos->y - entity->GetPosition().y) * entity->GetForward().y;

	Points[0].x = (lengthRight + frontRight) - sideRight;
	Points[0].y = (lengthForward + frontForward) - sideForward;
	Points[1].x = (lengthRight + frontRight) + sideRight;
	Points[1].y = (lengthForward + frontForward) + sideForward;
	Points[2].x = (lengthRight - frontRight) + sideRight;
	Points[2].y = (lengthForward - frontForward) + sideForward;
	Points[3].x = (lengthRight - frontRight) - sideRight;
	Points[3].y = (lengthForward - frontForward) - sideForward;

	float minX = Min(Min(Points[0].x, Points[1].x), Min(Points[2].x, Points[3].x));
	float maxX = Max(Max(Points[0].x, Points[1].x), Max(Points[2].x, Points[3].x));
	float minY = Min(Min(Points[0].y, Points[1].y), Min(Points[2].y, Points[3].y));
	float maxY = Max(Max(Points[0].y, Points[1].y), Max(Points[2].y, Points[3].y));
	float maxZ = pos->z - entity->GetPosition().z;

	if (colModel->numTriangles == 0)
		return;
	int32 numDisks = colModel->numDisks;
	for (int32 i = 0; i < numDisks; i++) {
		CColDisk &disk = colModel->disks[i];
		if (minX <= disk.max.x && minY <= disk.max.y && disk.min.x <= maxX && disk.min.y <= maxY) {
			for (int32 t = disk.firstTriangle; t <= disk.lastTriangle; t++) {
				if (Abs(GetTrianglePlane(colModel, t)->normal.z * (1.0f / 4096)) > 0.1f) {
					CVector pointA, pointB, pointC, normal;
					CompressedVector *vertices = colModel->vertices;
					CColTriangle &tri = colModel->triangles[t];
					GetVertex(vertices, tri.a).Get(pointA);
					GetVertex(vertices, tri.b).Get(pointB);
					GetVertex(vertices, tri.c).Get(pointC);
					colModel->trianglePlanes[t].GetNormal(normal);
					if ((pointA.x > minX || pointB.x > minX || pointC.x > minX) &&
						(pointA.x < maxX || pointB.x < maxX || pointC.x < maxX) &&
						(pointA.y > minY || pointB.y > minY || pointC.y > minY) &&
						(pointA.y < maxY || pointB.y < maxY || pointC.y < maxY) &&
						(pointA.z < maxZ || pointB.z < maxZ || pointC.z < maxZ) &&
						(pointA.z > maxZ - z || pointB.z > maxZ - z || pointC.z > maxZ - z)) {
						List[0][0].x = Points[0].x;
						List[0][0].y = Points[0].y;
						List[0][1].x = Points[1].x;
						List[0][1].y = Points[1].y;
						List[0][2].x = Points[2].x;
						List[0][2].y = Points[2].y;
						List[0][3].x = Points[3].x;
						List[0][3].y = Points[3].y;
						Texture[0][0].x = 0.0f;
						Texture[0][0].y = 0.0f;
						Texture[0][1].x = 1.0f;
						Texture[0][1].y = 0.0f;
						Texture[0][2].x = 1.0f;
						Texture[0][2].y = 1.0f;
						Texture[0][3].x = 0.0f;
						Texture[0][3].y = 1.0f;

						int16 numVerts = 4;
						int16 in = 0, out = 1;
						CVector *inList, *inTex, *outList, *outTex;
						int16 numIn;
						int32 state;
						float distX, distY, scale, cp, prevcp;
						CLIP_POLYGON(pointA, pointB);
						in = (in + 1) % 2;
						out = (out + 1) % 2;
						CLIP_POLYGON(pointB, pointC);
						in = (in + 1) % 2;
						out = (out + 1) % 2;
						CLIP_POLYGON(pointC, pointA);

						if (numVerts >= 3) {
							float d = normal.x * pointA.x + normal.y * pointA.y + normal.z * pointA.z;
							for (int32 j = 0; j < numVerts; j++)
								outList[j].z = (d - (outList[j].x * normal.x + outList[j].y * normal.y)) / normal.z;
							for (int32 j = 0; j < numVerts; j++) {
								float x = outList[j].x;
								float zz = outList[j].z;
								outList[j].x = x * entity->GetRight().x + outList[j].y * entity->GetForward().x +
									entity->GetPosition().x;
								outList[j].y = x * entity->GetRight().y + outList[j].y * entity->GetForward().y +
									entity->GetPosition().y;
								outList[j].z = zz + entity->GetPosition().z;
							}

							// one strip: joined to the one before with two extra vertices
							bool join = gpNextStoredVert != gpFirstStoredVert;
							if (join) {
								*gpNextStoredVert = gpNextStoredVert[-1];
								gpNextStoredVert++;
							}
							StoreShadowVert(outTex[1], outList[1]);
							if (join) {
								*gpNextStoredVert = gpNextStoredVert[-1];
								gpNextStoredVert++;
							}
							int32 last = numVerts - 1;
							sVertexLong *first = gpNextStoredVert;
							StoreShadowVert(outTex[0], outList[0]);
							int32 j;
							for (j = 2; j < last; j++) {
								StoreShadowVert(outTex[j], outList[j]);
								*gpNextStoredVert++ = *first;
							}
							StoreShadowVert(outTex[j], outList[j]);
						}
					}
				}
			}
		}
	}
}

void
CShadows::UpdateStaticShadows()
{
	for (int32 i = 0; i < MAX_STATICSHADOWS; i++) {
		if (aStaticShadows[i].m_pVertices != nil && !aStaticShadows[i].m_bJustCreated &&
			(!aStaticShadows[i].m_bTemp || CTimer::GetTimeInMilliseconds() > aStaticShadows[i].m_nTimeCreated + 5000))
			aStaticShadows[i].Free();
		aStaticShadows[i].m_bJustCreated = false;
	}
}

void
CShadows::UpdatePermanentShadows()
{
	for (int32 i = 0; i < MAX_PERMAMENTSHADOWS; i++) {
		if (aPermanentShadows[i].m_nType != SHADOWTYPE_NONE) {
			uint32 timePassed = CTimer::GetTimeInMilliseconds() - aPermanentShadows[i].m_nTimeCreated;
			if (timePassed >= aPermanentShadows[i].m_nLifeTime)
				aPermanentShadows[i].m_nType = SHADOWTYPE_NONE;
			else {
				if (timePassed < aPermanentShadows[i].m_nLifeTime * 3 / 4) {
					if (!StoreStaticShadow((uintptr)&aPermanentShadows[i], aPermanentShadows[i].m_nType,
							aPermanentShadows[i].m_pTexture, &aPermanentShadows[i].m_vecPos,
							aPermanentShadows[i].m_vecFront.x, aPermanentShadows[i].m_vecFront.y,
							aPermanentShadows[i].m_vecSide.x, aPermanentShadows[i].m_vecSide.y,
							aPermanentShadows[i].m_nIntensity, aPermanentShadows[i].m_nRed,
							aPermanentShadows[i].m_nGreen, aPermanentShadows[i].m_nBlue,
							aPermanentShadows[i].m_fZDistance, 1.0f, 40.0f, false, 0.0f))
						aPermanentShadows[i].m_nType = SHADOWTYPE_NONE;
				} else {
					float mult = 1.0f -
						(timePassed - aPermanentShadows[i].m_nLifeTime * 0.75f) /
							(aPermanentShadows[i].m_nLifeTime * 0.25f);
					if (!StoreStaticShadow((uintptr)&aPermanentShadows[i], aPermanentShadows[i].m_nType,
							aPermanentShadows[i].m_pTexture, &aPermanentShadows[i].m_vecPos,
							aPermanentShadows[i].m_vecFront.x, aPermanentShadows[i].m_vecFront.y,
							aPermanentShadows[i].m_vecSide.x, aPermanentShadows[i].m_vecSide.y,
							(int32)(aPermanentShadows[i].m_nIntensity * mult),
							(int32)(aPermanentShadows[i].m_nRed * mult), (int32)(aPermanentShadows[i].m_nGreen * mult),
							(int32)(aPermanentShadows[i].m_nBlue * mult), aPermanentShadows[i].m_fZDistance, 1.0f,
							40.0f, false, 0.0f))
						aPermanentShadows[i].m_nType = SHADOWTYPE_NONE;
				}
			}
		}
	}
}

void
CStaticShadow::Free()
{
	if (m_pVertices)
		delete[] m_pVertices;
	m_pVertices = nil;
	m_nId = 0;
}

void
CShadows::CalcPedShadowValues(CVector sunPos, float *frontX, float *frontY, float *sideX, float *sideY,
	float *displacementX, float *displacementY)
{
	*frontX = -sunPos.x;
	*frontY = -sunPos.y;
	float dist = Sqrt(*frontX * *frontX + *frontY * *frontY);
	float mult = (dist + 1.0f) / dist;
	*frontX *= mult;
	*frontY *= mult;
	*sideX = -sunPos.y / dist;
	*sideY = sunPos.x / dist;
	*displacementX = -sunPos.x;
	*displacementY = -sunPos.y;
	*frontX /= 2;
	*frontY /= 2;
	*sideX /= 2;
	*sideY /= 2;
	*displacementX /= 2;
	*displacementY /= 2;
}

void
CShadows::RenderExtraPlayerShadows()
{
	if (pTimeCycle->m_nCurrentLightShadowStrength != 0) {
		CVehicle *vehicle = FindPlayerVehicle();
		if (vehicle && vehicle->GetModelIndex() != MI_RCBANDIT &&
			vehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_BIKE && vehicle->m_vehType != VEHICLE_TYPE_BIKE &&
			vehicle->m_vehType != VEHICLE_TYPE_PLANE && vehicle->m_vehType != VEHICLE_TYPE_BOAT) {
			for (int32 i = 0; i < CPointLights::NumLights; i++) {
				if (CPointLights::aLights[i].type == CPointLights::LIGHT_POINT &&
					CPointLights::aLights[i].castExtraShadows &&
					(CPointLights::aLights[i].red != 0.0f || CPointLights::aLights[i].green != 0.0f ||
						CPointLights::aLights[i].blue != 0.0f)) {
					CVector light = CPointLights::aLights[i].coors - FindPlayerCoors();
					float dist = light.Magnitude();
					float radius = CPointLights::aLights[i].radius;
					if (dist < radius) {
						int16 strength;
						if (dist < radius * 0.5f)
							strength = 5 * pTimeCycle->m_nCurrentLightShadowStrength / 8;
						else
							strength = (int32)((1.0f - (2.0f * dist - radius) / radius) *
								(5 * pTimeCycle->m_nCurrentLightShadowStrength / 8));
						light *= 1.0f / dist;
						CVector shadowPos = FindPlayerVehicle()->GetPosition();
						shadowPos.x -= light.x * 1.2f;
						shadowPos.y -= light.y * 1.2f;
						CColModel *colModel = vehicle->GetColModel();
						float length = colModel->GetLength();
						float width = colModel->GetWidth();
						float offset = length / 2 - colModel->boundingBox.max.y;
						shadowPos.x -= vehicle->GetForward().x * offset;
						shadowPos.y -= vehicle->GetForward().y * offset;
						if (vehicle->GetUp().z > 0.0f)
							StoreShadowToBeRendered(SHADOWTYPE_DARK, gpShadowCarTex, &shadowPos,
								vehicle->GetForward().x * (length / 2), vehicle->GetForward().y * (length / 2),
								vehicle->GetRight().x * (width / 2), vehicle->GetRight().y * (width / 2), strength, 0,
								0, 0, 4.5f, false, 1.0f);
						else
							StoreShadowToBeRendered(SHADOWTYPE_DARK, gpShadowCarTex, &shadowPos,
								vehicle->GetForward().x * (length / 2), vehicle->GetForward().y * (length / 2),
								-vehicle->GetRight().x * (width / 2), -vehicle->GetRight().y * (width / 2), strength, 0,
								0, 0, 4.5f, false, 1.0f);
					}
				}
			}
		}
	}
}

void
CShadows::TidyUpShadows()
{
	for (int32 i = 0; i < MAX_PERMAMENTSHADOWS; i++)
		aPermanentShadows[i].m_nType = SHADOWTYPE_NONE;
}

void
CShadows::RenderIndicatorShadow(uintptr id, uint8 type, RslTexture *tex, CVector *pos, float frontX, float frontY,
	float sideX, float sideY, int16 intensity)
{
	CVector unused, position; //! MAYBE: the second vector and the reference are chosen for the match
	CVector &center = position;
	center = *pos;
	C3dMarkers::PlaceMarkerSet(id, MARKERTYPE_CYLINDER, position, Max(frontX, -sideY), SphereMarkerColour[0],
		SphereMarkerColour[1], SphereMarkerColour[2], SPHERE_MARKER_A, SPHERE_MARKER_PULSE_PERIOD, 0.2f, 0);
}
