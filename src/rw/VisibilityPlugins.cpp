// CVisibilityComponents (CVisibilityPlugins in Vice City): what is visible of an element, and the sorted lists of
// transparent things
#include "world.h"
#include "renderer.h"
#include "visibility.h"
#include "modelinfo.h"
#include "camera.h"
#include "render.h"
#ifdef LCS_LIBRW
#include "settings.h"
#endif

namespace base {
void RegisterRelocatableChunkFunc(const void *func);
}
RslElement *ElementDefaultRenderCallBack(RslElement *element);
RslElement *RslElementSetGeometry(RslElement *element, RslGeometry *geometry, uint32 flags);
RslMatrix *RslNodeGetLTM(RslNode *node);
RslNode *RslCameraGetNode(const RslCamera *camera);
RslGeometry *RslGeometryForAllMaterials(
	RslGeometry *geometry, RslMaterial *(*callback)(RslMaterial *, void *), void *data);

#define RENDERCALLBACK ElementDefaultRenderCallBack
#define SQR(x) ((x) * (x))
enum { NUMMODELS = 4900, NUMALPHALIST = 20, NUMALPHAENTITYLIST = 200 };

CLinkList<CVisibilityComponents::AlphaObjectInfo> CVisibilityComponents::m_alphaList;
CLinkList<CVisibilityComponents::AlphaObjectInfo> CVisibilityComponents::m_alphaEntityList;
RslCamera *CVisibilityComponents::ms_pCamera = nil;
RslV3 *CVisibilityComponents::ms_pCameraPosn = nil;
float CVisibilityComponents::ms_vehicleLod0Dist;
float CVisibilityComponents::ms_cullCompsDist;
float CVisibilityComponents::ms_bigVehicleLod1Dist;
float CVisibilityComponents::ms_bigVehicleLod0Dist;
float CVisibilityComponents::ms_pedLodDist;
float CVisibilityComponents::ms_vehicleLod1Dist;
float CVisibilityComponents::ms_vehicleFadeDist;
float CVisibilityComponents::ms_pedFadeDist;
float DistToCameraSq; // names as in Vice City
float PitchToCamera;

void
CVisibilityComponents::Initialise()
{
	m_alphaList.Init(NUMALPHALIST);
	m_alphaList.head.item.sort = 0.0f;
	m_alphaList.tail.item.sort = 100000000.0f;

	m_alphaEntityList.Init(NUMALPHAENTITYLIST);
	m_alphaEntityList.head.item.sort = 0.0f;
	m_alphaEntityList.tail.item.sort = 100000000.0f;

	base::RegisterRelocatableChunkFunc((void *)ElementDefaultRenderCallBack);
	base::RegisterRelocatableChunkFunc((void *)RenderVehicleReallyLowDetailCB);
	base::RegisterRelocatableChunkFunc((void *)RenderVehicleHiDetailCB);
	base::RegisterRelocatableChunkFunc((void *)RenderVehicleHiDetailAlphaCB);
	base::RegisterRelocatableChunkFunc((void *)RenderTrainHiDetailCB);
	base::RegisterRelocatableChunkFunc((void *)RenderTrainHiDetailAlphaCB);
	base::RegisterRelocatableChunkFunc((void *)RenderWheelElementCB);
	base::RegisterRelocatableChunkFunc((void *)RenderVehicleRotorAlphaCB);
	base::RegisterRelocatableChunkFunc((void *)RenderVehicleTailRotorAlphaCB);
	base::RegisterRelocatableChunkFunc((void *)RenderVehicleReallyLowDetailCB_BigVehicle);
	base::RegisterRelocatableChunkFunc((void *)RenderVehicleLowDetailCB_BigVehicle);
	base::RegisterRelocatableChunkFunc((void *)RenderVehicleHiDetailCB_BigVehicle);
	base::RegisterRelocatableChunkFunc((void *)RenderVehicleLowDetailAlphaCB_BigVehicle);
	base::RegisterRelocatableChunkFunc((void *)RenderVehicleHiDetailAlphaCB_BigVehicle);
	base::RegisterRelocatableChunkFunc((void *)RenderVehicleHiDetailCB_Boat);
	base::RegisterRelocatableChunkFunc((void *)RenderVehicleLoDetailCB_Boat);
	base::RegisterRelocatableChunkFunc((void *)RenderVehicleHiDetailCB_Boat_Far);
	base::RegisterRelocatableChunkFunc((void *)RenderVehicleLoDetailCB_Boat_Far);
	base::RegisterRelocatableChunkFunc((void *)RenderPedCB);
}

void
CVisibilityComponents::SetElementModelInfo(RslElement *element, CBaseModelInfo *modelInfo)
{
	if (modelInfo)
		for (int32 i = 0; i < NUMMODELS; i++)
			if (modelInfo == CModelInfo::GetModelInfo(i)) {
				RslElementSetModelId(element, i);
				return;
			}
	RslElementSetModelId(element, -1);
}

CBaseModelInfo *
CVisibilityComponents::GetElementModelInfo(RslElement *element)
{
	if (RslElementGetModelId(element) == -1)
		return nil;
	return CModelInfo::GetModelInfo(RslElementGetModelId(element));
}

void
CVisibilityComponents::SetElementFlag(RslElement *element, int32 flag)
{
	RslElementSetVisibilityFlags(element, RslElementGetVisibilityFlags(element) | flag);
}

void
CVisibilityComponents::ClearElementFlag(RslElement *element, int32 flag)
{
	RslElementSetVisibilityFlags(element, RslElementGetVisibilityFlags(element) & ~flag);
}

int32
CVisibilityComponents::GetElementId(RslElement *element)
{
	return (int16)RslElementGetVisibilityFlags(element);
}

void
CVisibilityComponents::SetupVehicleVariables(RslElementGroup *vehicle)
{
	if (RslElementGroupGetType(vehicle) != RSL_ELEMENTGROUP)
		return;
	RslNode *node = RslElementGroupGetNode(vehicle);
	DistToCameraSq = GetDistanceSquaredFromCamera(node);
	RslV3 distToCam;
	RslV3Sub(&distToCam, ms_pCameraPosn, &RslNodeGetMatrix(node)->pos);
	float dist2d = Sqrt(SQR(distToCam.x) + SQR(distToCam.y));
	PitchToCamera = Atan2(distToCam.z, dist2d);
}

RslMaterial *
SetAlphaCB(RslMaterial *material, void *data)
{
	RslMaterialSetAlpha(material, (uint8)(uintptr)data);
	return material;
}

RslElement *
CVisibilityComponents::RenderWheelElementCB(RslElement *element)
{
	CSimpleModelInfo *mi = (CSimpleModelInfo *)GetElementModelInfo(element);
	RslElement *lodElement = mi->GetElementFromDistance(Sqrt(DistToCameraSq));
#ifdef LCS_LIBRW
	if (DistToCameraSq < ms_vehicleLod0Dist) { // the car is drawn in full
		if (GetSetting(SETTING_WHOLECITY))
			lodElement = mi->GetElementFromDistance(0.0f);
		else if (lodElement == nil)
			lodElement = mi->m_elements[mi->m_numElements - 1];
		else { // back to the nearer model only a little later: else a car that keeps its distance changes all the time
			RslElement *farther = mi->GetElementFromDistance(Sqrt(DistToCameraSq) * 1.1f);
			if (farther && RslElementGetGeometry(farther) == RslElementGetGeometry(element))
				lodElement = farther;
		}
	}
#endif
	if (lodElement) {
		if (RslElementGetGeometry(lodElement) != RslElementGetGeometry(element))
			RslElementSetGeometry(element, RslElementGetGeometry(lodElement), 4);
		RENDERCALLBACK(element);
	}
	return element;
}

void
CVisibilityComponents::RenderAlphaElement(RslElement *element, int32 alpha)
{
	RslGeometry *geometry = RslElementGetGeometry(element);
	uint8 flags = RslGeometryGetFlags(geometry);
	RslGeometrySetFlags(geometry, flags | rslGEOMETRYMODULATEMATERIALCOLOR);
	RslGeometryForAllMaterials(geometry, SetAlphaCB, (void *)(intptr)alpha);
	RENDERCALLBACK(element);
	RslGeometryForAllMaterials(geometry, SetAlphaCB, (void *)255);
	RslGeometrySetFlags(geometry, flags);
}

RslElement *
CVisibilityComponents::RenderVehicleReallyLowDetailCB(RslElement *element)
{
	if (DistToCameraSq >= ms_vehicleLod0Dist)
		RenderAlphaElement(element, GetElementGroupAlpha(RslElementGetGroup(element)));
	return element;
}

float
CVisibilityComponents::GetDotProductWithCameraVector(RslMatrix *elementMat, RslMatrix *groupMat, uint32 flags)
{
	RslV3 dist;
	float dot, dotdoor;

	// Vehicle forward is the y axis (RslMatrix.up)
	// Vehicle right is the x axis (RslMatrix.right)

	const RslV3 *pos = &elementMat->pos;
	const RslV3 *camPos = ms_pCameraPosn;
	float x = pos->x, y = pos->y, z = pos->z;
	dist.x = x - camPos->x;
	dist.y = y - camPos->y;
	dist.z = z - camPos->z;
	// forward/backward facing
	if (flags & (ELEMENT_FLAG_FRONT | ELEMENT_FLAG_REAR))
		dot = RslV3DotProduct(&dist, &groupMat->up);
	// left/right facing
	else if (flags & (ELEMENT_FLAG_LEFT | ELEMENT_FLAG_RIGHT))
		dot = RslV3DotProduct(&dist, &groupMat->right);
	else
		dot = 0.0f;
	if (flags & (ELEMENT_FLAG_LEFT | ELEMENT_FLAG_REAR))
		dot = -dot;

	if (flags & (ELEMENT_FLAG_REARDOOR | ELEMENT_FLAG_FRONTDOOR)) {
		if (flags & ELEMENT_FLAG_REARDOOR)
			dotdoor = -RslV3DotProduct(&dist, &groupMat->up);
		else if (flags & ELEMENT_FLAG_FRONTDOOR)
			dotdoor = RslV3DotProduct(&dist, &groupMat->up);

		if (dot < 0.0f && dotdoor < 0.0f)
			dot += dotdoor;
		if (dot > 0.0f && dotdoor > 0.0f)
			dot += dotdoor;
	}

	return dot;
}

RslElement *
CVisibilityComponents::RenderVehicleHiDetailCB(RslElement *element)
{
	if (DistToCameraSq < ms_vehicleLod0Dist) {
		RslNode *groupNode = RslElementGroupGetNode(RslElementGetGroup(element));
		uint32 flags = GetElementId(element);
		if (DistToCameraSq > ms_cullCompsDist && (flags & ELEMENT_FLAG_NOCULL) == 0 && PitchToCamera < 0.2f) {
			RslMatrix *elementMat = RslNodeGetLTM(RslElementGetNode(element));
			float dot = GetDotProductWithCameraVector(elementMat, RslNodeGetLTM(groupNode), flags);
			if (dot > 0.0f && ((flags & ELEMENT_FLAG_ANGLECULL) || 0.1f * DistToCameraSq < dot * dot))
				return element;
		}
		RENDERCALLBACK(element);
	}
	return element;
}

RslElement *
CVisibilityComponents::RenderVehicleHiDetailAlphaCB(RslElement *element)
{
	if (DistToCameraSq < ms_vehicleLod0Dist) {
		RslNode *groupNode = RslElementGroupGetNode(RslElementGetGroup(element));
		RslMatrix *elementMat = RslNodeGetLTM(RslElementGetNode(element));
		uint32 flags = GetElementId(element);
		float dot = GetDotProductWithCameraVector(elementMat, RslNodeGetLTM(groupNode), flags);
		if (DistToCameraSq > ms_cullCompsDist && (flags & ELEMENT_FLAG_NOCULL) == 0 && PitchToCamera < 0.2f)
			if (dot > 0.0f && ((flags & ELEMENT_FLAG_ANGLECULL) || 0.1f * DistToCameraSq < dot * dot))
				return element;

		if (!(flags & ELEMENT_FLAG_DRAWLAST ? InsertElementIntoSortedList(element, DistToCameraSq - 0.0001f)
											: InsertElementIntoSortedList(element, DistToCameraSq + dot)))
			RENDERCALLBACK(element);
	}
	return element;
}

RslElement *
CVisibilityComponents::RenderVehicleRotorAlphaCB(RslElement *element)
{
	if (DistToCameraSq < ms_bigVehicleLod1Dist) {
		RslNode *groupNode = RslElementGroupGetNode(RslElementGetGroup(element));
		RslMatrix *elementMat = RslNodeGetLTM(RslElementGetNode(element));
		RslMatrix *groupMat = RslNodeGetLTM(groupNode);
		RslV3 dist;
		RslV3Sub(&dist, &elementMat->pos, ms_pCameraPosn);
		float dot = RslV3DotProduct(&dist, &groupMat->at);
		if (!InsertElementIntoSortedList(element, DistToCameraSq + dot))
			RENDERCALLBACK(element);
	}
	return element;
}

RslElement *
CVisibilityComponents::RenderVehicleTailRotorAlphaCB(RslElement *element)
{
	if (DistToCameraSq < ms_vehicleLod0Dist) {
		RslNode *groupNode = RslElementGroupGetNode(RslElementGetGroup(element));
		RslMatrix *elementMat = RslNodeGetLTM(RslElementGetNode(element));
		RslMatrix *groupMat = RslNodeGetLTM(groupNode);
		RslV3 dist;
		RslV3Sub(&dist, &elementMat->pos, ms_pCameraPosn);
		float dot = RslV3DotProduct(&dist, &groupMat->right);
		if (!InsertElementIntoSortedList(element, DistToCameraSq - dot))
			RENDERCALLBACK(element);
	}
	return element;
}

RslElement *
CVisibilityComponents::RenderTrainHiDetailCB(RslElement *element)
{
	if (DistToCameraSq < ms_bigVehicleLod1Dist) {
		RslNode *groupNode = RslElementGroupGetNode(RslElementGetGroup(element));
		uint32 flags = GetElementId(element);
		if (DistToCameraSq > ms_cullCompsDist && (flags & ELEMENT_FLAG_NOCULL) == 0 && PitchToCamera < 0.2f) {
			RslMatrix *elementMat = RslNodeGetLTM(RslElementGetNode(element));
			float dot = GetDotProductWithCameraVector(elementMat, RslNodeGetLTM(groupNode), flags);
			if (dot > 0.0f && ((flags & ELEMENT_FLAG_ANGLECULL) || 0.1f * DistToCameraSq < dot * dot))
				return element;
		}
		RENDERCALLBACK(element);
	}
	return element;
}

RslElement *
CVisibilityComponents::RenderTrainHiDetailAlphaCB(RslElement *element)
{
	if (DistToCameraSq < ms_bigVehicleLod1Dist) {
		RslNode *groupNode = RslElementGroupGetNode(RslElementGetGroup(element));
		RslMatrix *elementMat = RslNodeGetLTM(RslElementGetNode(element));
		uint32 flags = GetElementId(element);
		float dot = GetDotProductWithCameraVector(elementMat, RslNodeGetLTM(groupNode), flags);
		if (DistToCameraSq > ms_cullCompsDist && (flags & ELEMENT_FLAG_NOCULL) == 0 && PitchToCamera < 0.2f)
			if (dot > 0.0f && ((flags & ELEMENT_FLAG_ANGLECULL) || 0.1f * DistToCameraSq < dot * dot))
				return element;

		if (!(flags & ELEMENT_FLAG_DRAWLAST ? InsertElementIntoSortedList(element, DistToCameraSq)
											: InsertElementIntoSortedList(element, DistToCameraSq + dot)))
			RENDERCALLBACK(element);
	}
	return element;
}

RslElement *
CVisibilityComponents::RenderVehicleReallyLowDetailCB_BigVehicle(RslElement *element)
{
	if (DistToCameraSq >= ms_bigVehicleLod1Dist)
		RENDERCALLBACK(element);
	return element;
}

RslElement *
CVisibilityComponents::RenderVehicleLowDetailCB_BigVehicle(RslElement *element)
{
	if (DistToCameraSq >= ms_bigVehicleLod0Dist && DistToCameraSq < ms_bigVehicleLod1Dist) {
		RslNode *groupNode = RslElementGroupGetNode(RslElementGetGroup(element));
		if (DistToCameraSq > ms_cullCompsDist && (GetElementId(element) & ELEMENT_FLAG_NOCULL) == 0 &&
			PitchToCamera < 0.2f) {
			RslMatrix *elementMat = RslNodeGetLTM(RslElementGetNode(element));
			RslMatrix *groupMat = RslNodeGetLTM(groupNode);
			if (GetDotProductWithCameraVector(elementMat, groupMat, GetElementId(element)) > 0.0f)
				return element;
		}
		RENDERCALLBACK(element);
	}
	return element;
}

RslElement *
CVisibilityComponents::RenderVehicleHiDetailCB_BigVehicle(RslElement *element)
{
	if (DistToCameraSq < ms_bigVehicleLod0Dist) {
		RslNode *groupNode = RslElementGroupGetNode(RslElementGetGroup(element));
		if (DistToCameraSq > ms_cullCompsDist && (GetElementId(element) & ELEMENT_FLAG_NOCULL) == 0 &&
			PitchToCamera < 0.2f) {
			RslMatrix *elementMat = RslNodeGetLTM(RslElementGetNode(element));
			RslMatrix *groupMat = RslNodeGetLTM(groupNode);
			if (GetDotProductWithCameraVector(elementMat, groupMat, GetElementId(element)) > 0.0f)
				return element;
		}
		RENDERCALLBACK(element);
	}
	return element;
}

RslElement *
CVisibilityComponents::RenderVehicleLowDetailAlphaCB_BigVehicle(RslElement *element)
{
	if (DistToCameraSq >= ms_bigVehicleLod0Dist && DistToCameraSq < ms_bigVehicleLod1Dist) {
		RslNode *groupNode = RslElementGroupGetNode(RslElementGetGroup(element));
		RslMatrix *elementMat = RslNodeGetLTM(RslElementGetNode(element));
		uint32 flags = GetElementId(element);
		float dot = GetDotProductWithCameraVector(elementMat, RslNodeGetLTM(groupNode), flags);
		if (dot > 0.0f)
			if (DistToCameraSq > ms_cullCompsDist && (flags & ELEMENT_FLAG_NOCULL) == 0 && PitchToCamera < 0.2f)
				return element;

		if (!InsertElementIntoSortedList(element, DistToCameraSq + dot))
			RENDERCALLBACK(element);
	}
	return element;
}

RslElement *
CVisibilityComponents::RenderVehicleHiDetailAlphaCB_BigVehicle(RslElement *element)
{
	if (DistToCameraSq < ms_bigVehicleLod0Dist) {
		RslNode *groupNode = RslElementGroupGetNode(RslElementGetGroup(element));
		RslMatrix *elementMat = RslNodeGetLTM(RslElementGetNode(element));
		uint32 flags = GetElementId(element);
		float dot = GetDotProductWithCameraVector(elementMat, RslNodeGetLTM(groupNode), flags);
		if (DistToCameraSq > ms_cullCompsDist && (flags & ELEMENT_FLAG_NOCULL) == 0 && PitchToCamera < 0.2f)
			if (dot > 0.0f && ((flags & ELEMENT_FLAG_ANGLECULL) || 0.1f * DistToCameraSq < dot * dot))
				return element;

		if (!InsertElementIntoSortedList(element, DistToCameraSq + dot))
			RENDERCALLBACK(element);
	}
	return element;
}

RslElement *
CVisibilityComponents::RenderVehicleLoDetailCB_Boat(RslElement *element)
{
	if (DistToCameraSq >= ms_vehicleLod0Dist)
		RenderAlphaElement(element, GetElementGroupAlpha(RslElementGetGroup(element)));
	return element;
}

RslElement *
CVisibilityComponents::RenderVehicleHiDetailCB_Boat(RslElement *element)
{
	if (DistToCameraSq < ms_vehicleLod0Dist)
		RENDERCALLBACK(element);
	return element;
}

RslElement *
CVisibilityComponents::RenderVehicleLoDetailCB_Boat_Far(RslElement *element)
{
	if (DistToCameraSq >= ms_bigVehicleLod1Dist)
		RenderAlphaElement(element, GetElementGroupAlpha(RslElementGetGroup(element)));
	return element;
}

RslElement *
CVisibilityComponents::RenderVehicleHiDetailCB_Boat_Far(RslElement *element)
{
	if (DistToCameraSq < ms_bigVehicleLod1Dist)
		RENDERCALLBACK(element);
	return element;
}

RslElement *
CVisibilityComponents::RenderPedCB(RslElement *element)
{
	RslElementGroup *group = RslElementGetGroup(element);
	if (GetDistanceSquaredFromCamera(RslElementGroupGetNode(group)) < ms_pedLodDist)
		RenderAlphaElement(element, GetElementGroupAlpha(group));
	return element;
}

void
CVisibilityComponents::SetElementRenderCallback(RslElement *element, RslElement *(*callback)(RslElement *))
{
	if (callback == nil)
		callback = RENDERCALLBACK; // not necessary
	RslElementSetRenderCallBack(element, callback);
}

void
CVisibilityComponents::SetRslCamera(RslCamera *camera)
{
	ms_pCamera = camera;
	ms_pCameraPosn = &RslNodeGetMatrix(RslCameraGetNode(camera))->pos;

	if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN ||
		TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED)
		ms_cullCompsDist = 1000000.0f;
	else
		ms_cullCompsDist = SQR(TheCamera.LODDistMultiplier * 20.0f);

	ms_vehicleLod0Dist = SQR(70.0f * TheCamera.GenerationDistMultiplier);
	ms_vehicleLod1Dist = SQR(90.0f * TheCamera.GenerationDistMultiplier);
	ms_vehicleFadeDist = SQR(100.0f * TheCamera.GenerationDistMultiplier);
	ms_bigVehicleLod0Dist = SQR(60.0f * TheCamera.GenerationDistMultiplier);
	ms_bigVehicleLod1Dist = SQR(150.0f * TheCamera.GenerationDistMultiplier);
#ifdef LCS_LIBRW // "draw distance" of the menu
	const float farther = SQR(CRenderer::ms_lodDistScale);
	ms_vehicleLod0Dist *= farther;
	ms_vehicleLod1Dist *= farther;
	ms_vehicleFadeDist *= farther;
	ms_bigVehicleLod0Dist *= farther;
	ms_bigVehicleLod1Dist *= farther;
	if (GetSetting(SETTING_WHOLECITY)) { // the simple models only for vehicles that fade out
		ms_vehicleLod0Dist = ms_vehicleFadeDist;
		ms_bigVehicleLod0Dist = ms_bigVehicleLod1Dist;
	}
#endif
	ms_pedLodDist = SQR(70.0f * TheCamera.LODDistMultiplier);
	ms_pedFadeDist = SQR(70.0f * TheCamera.LODDistMultiplier);
}

int32
CVisibilityComponents::GetNodeTreeId(RslNode *node)
{
	return RslNodeGetTreeId(node);
}

bool
DefaultElementGroupVisibilityCB(RslElementGroup *group)
{
	return true;
} // 0x2D7A10

void
CVisibilityComponents::SetElementGroupAlpha(RslElementGroup *group, int32 alpha)
{
	RslElementGroupSetAlpha(group, alpha);
}

int32
CVisibilityComponents::GetElementGroupAlpha(RslElementGroup *group)
{
	return RslElementGroupGetAlpha(group);
}

void
CVisibilityComponents::InitAlphaElementList()
{
	m_alphaList.Clear();
}

void
CVisibilityComponents::InitAlphaEntityList()
{
	m_alphaEntityList.Clear();
}

bool
CVisibilityComponents::InsertElementIntoSortedList(RslElement *element, float dist)
{
	AlphaObjectInfo item;
	item.element = element;
	item.sort = dist;
	return !!m_alphaList.InsertSorted(item);
}

bool
CVisibilityComponents::InsertEntityIntoSortedList(CEntity *entity, float dist)
{
	AlphaObjectInfo item;
	item.entity = entity;
	item.sort = dist;
	return !!m_alphaEntityList.InsertSorted(item);
}

void
CVisibilityComponents::RenderAlphaElements()
{
	for (CLink<AlphaObjectInfo> *node = m_alphaList.tail.prev; node != &m_alphaList.head; node = node->prev)
		RENDERCALLBACK(node->item.element);
}

void
CVisibilityComponents::RenderFadingEntities(CLinkList<AlphaObjectInfo> &list)
{
	for (CLink<AlphaObjectInfo> *node = list.tail.prev; node != &list.head; node = node->prev) {
		CEntity *entity = node->item.entity;
		if (entity->m_rslObject == nil)
			continue;
		CSimpleModelInfo *mi = (CSimpleModelInfo *)CModelInfo::GetModelInfo(entity->GetModelIndex());
		if (mi->GetModelType() == MITYPE_SIMPLE && mi->m_flags & CSimpleModelInfo::FLAG_NO_ZWRITE)
			RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
		CRenderer::RenderOneNonRoad(entity);
		if (mi->GetModelType() == MITYPE_SIMPLE && mi->m_flags & CSimpleModelInfo::FLAG_NO_ZWRITE)
			RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	}
}

void
CVisibilityComponents::RenderFadingEntities()
{
	RenderFadingEntities(m_alphaEntityList);
}

float
CVisibilityComponents::GetDistanceSquaredFromCamera(RslNode *node)
{
	RslMatrix *matrix = RslNodeGetLTM(node);
	RslV3 dist;
	RslV3Sub(&dist, &matrix->pos, ms_pCameraPosn);
	return RslV3DotProduct(&dist, &dist);
}

float
CVisibilityComponents::GetDistanceSquaredFromCamera(RslV3 *pos)
{
	RslV3 dist;
	RslV3Sub(&dist, pos, ms_pCameraPosn);
	return RslV3DotProduct(&dist, &dist);
}
