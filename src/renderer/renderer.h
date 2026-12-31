// CRenderer. Offsets and types proven by Renderer.cpp unless noted
#pragma once
#include "entity.h"
#include "ptrlist.h"
#include "linklist.h"
class CVehicle;
enum { NUMVISIBLEENTITIES = 2000, NUMINVISIBLEENTITIES = 150 };
enum { VIS_INVISIBLE, VIS_VISIBLE, VIS_OFFSCREEN, VIS_STREAMME };
struct EntityInfo {
	CEntity *ent;
	float sort;
	bool operator>=(const EntityInfo &other) const { return sort >= other.sort; }
};
class CRenderer {
public:
	static CVector ms_vecCameraPosition;
	static CVehicle *m_pFirstPersonVehicle;
	static bool m_loadingPriority;
	static float ms_lodDistScale; // 0x3D7578

	static void Init(); // 2c8d78
	static void ClearLists(); // 2c8da0, name ours
	static void ConstructRenderList(); // 2c8de0, after Vice City
	static void PreRender();
	static void RenderRoads();
	static void RenderFadingInEntities();
	static void RenderEverythingBarRoads();
	static void RenderVehicles();
	static void RenderBoats();
	static void RenderFirstPersonVehicle();
	static void RenderOneRoad(CEntity *ent);
	static void RenderOneNonRoad(CEntity *ent);
	static void RemoveVehiclePedLights(CEntity *ent, bool reset);
	static void ScanSectorPoly(RslV2 *poly, int32 numVertices, void (*scanfunc)(CPtrList *));
	static void ScanWorld();
	static int32 SetupEntityVisibility(CEntity *ent);
	static bool ShouldModelBeStreamed(CEntity *ent, const CVector &campos);
	static void ScanSectorList(CPtrList *lists);
	static void ScanSectorList_Priority(CPtrList *lists);
	static void ScanSectorList_Subway(CPtrList *lists);
	static void ScanSectorList_RequestModels(CPtrList *lists);
	static void RequestObjectsInFrustum();
	static void InsertEntityIntoList(CEntity *ent); // inline in the callers
};
