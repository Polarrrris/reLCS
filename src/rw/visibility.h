// CVisibilityComponents (CVisibilityPlugins in Vice City). Return types as in Vice City
#pragma once
#include "rsl.h"
#include "linklist.h"
class CEntity;
class CBaseModelInfo;
enum { // flags of an element, as in Vice City; the ones used in VisibilityPlugins.cpp are ok
	ELEMENT_FLAG_NONE = 0,
	ELEMENT_FLAG_OK = 1,
	ELEMENT_FLAG_DAM = 2,
	ELEMENT_FLAG_LEFT = 4,
	ELEMENT_FLAG_RIGHT = 8,
	ELEMENT_FLAG_FRONT = 0x10,
	ELEMENT_FLAG_REAR = 0x20,
	ELEMENT_FLAG_DRAWLAST = 0x40,
	ELEMENT_FLAG_WINDSCREEN = 0x80,
	ELEMENT_FLAG_ANGLECULL = 0x100,
	ELEMENT_FLAG_REARDOOR = 0x200,
	ELEMENT_FLAG_FRONTDOOR = 0x400,
	ELEMENT_FLAG_NOCULL = 0x800
};
class CVisibilityComponents {
public:
	struct AlphaObjectInfo { // size 0x8 ok
		union {
			CEntity *entity;
			RslElement *element;
		};
		float sort;
		bool operator>=(const AlphaObjectInfo &other) const { return sort >= other.sort; }
	};
	static CLinkList<AlphaObjectInfo> m_alphaList; // 0x60E3C0
	static CLinkList<AlphaObjectInfo> m_alphaEntityList; // 0x60E408
	static RslCamera *ms_pCamera;
	static RslV3 *ms_pCameraPosn;
	static float ms_cullCompsDist, ms_vehicleLod0Dist, ms_vehicleLod1Dist, ms_vehicleFadeDist, ms_bigVehicleLod0Dist,
		ms_bigVehicleLod1Dist, ms_pedLodDist, ms_pedFadeDist;

	static void Initialise();
	static void SetElementModelInfo(RslElement *element, CBaseModelInfo *modelInfo);
	static CBaseModelInfo *GetElementModelInfo(RslElement *element);
	static void SetElementFlag(RslElement *element, int32 flag);
	static void ClearElementFlag(RslElement *element, int32 flag);
	static int32 GetElementId(RslElement *element);
	static void SetupVehicleVariables(RslElementGroup *vehicle);
	static RslElement *RenderWheelElementCB(RslElement *element);
	static void RenderAlphaElement(RslElement *element, int32 alpha);
	static RslElement *RenderVehicleReallyLowDetailCB(RslElement *element);
	static float GetDotProductWithCameraVector(RslMatrix *elementMat, RslMatrix *groupMat, uint32 flags);
	static RslElement *RenderVehicleHiDetailCB(RslElement *element);
	static RslElement *RenderTrainHiDetailCB(RslElement *element);
	static RslElement *RenderVehicleHiDetailAlphaCB(RslElement *element);
	static RslElement *RenderVehicleRotorAlphaCB(RslElement *element);
	static RslElement *RenderVehicleTailRotorAlphaCB(RslElement *element);
	static RslElement *RenderVehicleHiDetailCB_BigVehicle(RslElement *element);
	static RslElement *RenderVehicleHiDetailAlphaCB_BigVehicle(RslElement *element);
	static RslElement *RenderVehicleReallyLowDetailCB_BigVehicle(RslElement *element);
	static RslElement *RenderVehicleLowDetailCB_BigVehicle(RslElement *element);
	static RslElement *RenderVehicleLowDetailAlphaCB_BigVehicle(RslElement *element);
	static RslElement *RenderTrainHiDetailAlphaCB(RslElement *element);
	static RslElement *RenderVehicleHiDetailCB_Boat(RslElement *element);
	static RslElement *RenderVehicleLoDetailCB_Boat(RslElement *element);
	static RslElement *RenderVehicleLoDetailCB_Boat_Far(RslElement *element);
	static RslElement *RenderVehicleHiDetailCB_Boat_Far(RslElement *element);
	static RslElement *RenderPedCB(RslElement *element);
	static void SetElementRenderCallback(RslElement *element, RslElement *(*callback)(RslElement *));
	static void SetRslCamera(RslCamera *camera);
	static int32 GetNodeTreeId(RslNode *node);
	static void SetElementGroupAlpha(RslElementGroup *group, int32 alpha);
	static int32 GetElementGroupAlpha(RslElementGroup *group);
	static void InitAlphaElementList(); // 0x2D7A40
	static void InitAlphaEntityList();
	static bool InsertElementIntoSortedList(RslElement *element, float dist); // 0x2D7A80
	static bool InsertEntityIntoSortedList(CEntity *entity, float dist);
	static void RenderAlphaElements();
	static void RenderFadingEntities(CLinkList<AlphaObjectInfo> &list);
	static void RenderFadingEntities();
	static float GetDistanceSquaredFromCamera(RslNode *node);
	static float GetDistanceSquaredFromCamera(RslV3 *pos);
};
