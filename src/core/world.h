// CWorld, sectors, CPlayerInfo
#pragma once
#include "ped.h"
#include "vehicle.h"
#include "playerinfo.h"
enum {
	ENTITYLIST_BUILDINGS,
	ENTITYLIST_BUILDINGS_OVERLAP,
	ENTITYLIST_2,
	ENTITYLIST_OBJECTS,
	ENTITYLIST_OBJECTS_OVERLAP,
	ENTITYLIST_VEHICLES,
	ENTITYLIST_VEHICLES_OVERLAP,
	ENTITYLIST_PEDS,
	ENTITYLIST_PEDS_OVERLAP,
	ENTITYLIST_DUMMIES,
	ENTITYLIST_DUMMIES_OVERLAP,
	NUMSECTORENTITYLISTS
};
class CSector {
public:
	CPtrList m_lists[NUMSECTORENTITYLISTS];
}; // size 0x2C ok
// 40 m sectors, the world starts at -2000. Macros: the compiler folded the constants into those of the argument
#define GetSectorIndexX(f) ((int)((f) / 40.0f + 50.0f))
#define GetSectorIndexY(f) ((int)((f) / 40.0f + 50.0f))
#define NUMSECTORS_X 100
#define NUMSECTORS_Y 100
enum { NUMSECTORS = 100 * 100, NUMPLAYERS = 1, MAX_SIRENS = 20 };
class CWorld {
public:
	static CPtrList *ms_bigBuildingsList; // one list per level, allocated
	static CPtrList ms_listMovingEntityPtrs;
	static CSector *ms_aSectors;
	static uint16 ms_nCurrentScanCode;
	static uint8 PlayerInFocus;
	static CPlayerInfo Players[];
	static CEntity *pIgnoreEntity;
	static uint8 bDoingCarCollisions, bNoMoreCollisionTorque, bForceProcessControl, bIncludeCarTyres, bIncludeDeadPeds,
		bIncludeBikers, bProcessCutsceneOnly, bSecondShift;
	static CColPoint m_aTempColPts[]; // 0x408FD0
	static int32 ms_nNumSirens; // name ours

	static CPtrList &GetBigBuildingList(int32 level) { return ms_bigBuildingsList[level]; }
	static CPtrList &GetMovingEntityList() { return ms_listMovingEntityPtrs; }
	static CSector *GetSector(int32 x, int32 y) { return &ms_aSectors[x + y * NUMSECTORS_X]; }
	static float GetSectorX(float f) { return f * (1.0f / 40.0f) + 50.0f; }
	static float GetWorldX(int32 x) { return (x - 50) * 40.0f; }
	static int32 GetSectorIndex(float f) { return (int32)GetSectorX(f); }
	static int32 GetSectorIndexMid(float a, float b) { return (int32)((a + b) * (0.5f / 40.0f) + 50.0f); }
	static uint16 GetCurrentScanCode() { return ms_nCurrentScanCode; }
	static void AdvanceCurrentScanCode()
	{
		uint16 &code = ms_nCurrentScanCode;
		if (code < 65535)
			code++;
		else {
			ClearScanCodes();
			code = 1;
		}
	}

	static void Initialise();
	static void ClearForRestart();
	static void Add(CEntity *ent);
	static void Remove(CEntity *ent);
	static bool GetIsLineOfSightClear(const CVector &point1, const CVector &point2, bool checkBuildings,
		bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough,
		bool ignoreSomeObjects = false, bool ignoreFallenLights = false);
	static bool ProcessLineOfSight(const CVector &point1, const CVector &point2, CColPoint &point, CEntity *&entity,
		bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
		bool ignoreSeeThrough, bool ignoreSomeObjects = false, bool ignoreShootThrough = false, bool unk = false);
	static bool ProcessLineOfSightSector(CSector &sector, const CColLine &line, CColPoint &point, float &dist,
		CEntity *&entity, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
		bool ignoreSeeThrough, bool ignoreSomeObjects = false, bool ignoreShootThrough = false, bool unk = false);
	static bool ProcessLineOfSightSectorList(CPtrList &list, const CColLine &line, CColPoint &point, float &dist,
		CEntity *&entity, bool ignoreSeeThrough, bool ignoreSomeObjects, bool ignoreShootThrough);
	static bool ProcessVerticalLine(const CVector &point1, float z2, CColPoint &point, CEntity *&entity,
		bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
		bool ignoreSeeThrough, CStoredCollPoly *poly, bool ignoreFallenLights = false);
	static bool ProcessVerticalLineSector(CSector &sector, const CColLine &line, CColPoint &point, CEntity *&entity,
		bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
		bool ignoreSeeThrough, CStoredCollPoly *poly, bool ignoreFallenLights);
	static bool ProcessVerticalLineSectorList(CPtrList &list, const CColLine &line, CColPoint &point, float &dist,
		CEntity *&entity, bool ignoreSeeThrough, CStoredCollPoly *poly, bool ignoreFallenLights);
	static void TriggerExplosion(
		const CVector &position, float radius, float power, CEntity *creator, bool processVehicleBombTimer, bool unk);
	static void TriggerExplosionSectorList(CPtrList &list, const CVector &position, float radius, float power,
		CEntity *creator, bool processVehicleBombTimer, bool unk);
	static void Process();
	static CVehicle *GetClosestSirenVehicle(int32 i);
	static void MakeSirenList();
	static void ClearScanCodes();
	static bool GetIsLineOfSightSectorClear(CSector &sector, const CColLine &line, bool checkBuildings,
		bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough,
		bool ignoreSomeObjects, bool ignoreFallenLights);
	static bool GetIsLineOfSightSectorListClear(
		CPtrList &list, const CColLine &line, bool ignoreSeeThrough, bool ignoreSomeObjects, bool ignoreFallenLights);
	static void FindObjectsInRange(const CVector &centre, float radius, bool ignoreZ, int16 *numObjects,
		int16 lastObject, CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
		bool checkDummies,
		bool unk = false); // sixth bool in the symbol table and in the call in CCam::GetLookFromLampPostPos
	static void FindObjectsInRangeSectorList(CPtrList &list, const CVector &centre, float radius, bool ignoreZ,
		int16 *numObjects, int16 lastObject, CEntity **objects);
	static void FindObjectsOfTypeInRange(uint32 modelId, const CVector &position, float radius, bool check2DOnly,
		int16 *numObjects, int16 lastObject, CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds,
		bool checkObjects, bool checkDummies);
	static void FindObjectsOfTypeInRangeSectorList(uint32 modelId, CPtrList &list, const CVector &position,
		float radius, bool check2DOnly, int16 *numObjects, int16 lastObject, CEntity **objects);
	static void FindObjectsKindaColliding(const CVector &position, float radius, bool check2DOnly, int16 *numObjects,
		int16 lastObject, CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
		bool checkDummies);
	static void FindObjectsKindaCollidingSectorList(CPtrList &list, const CVector &position, float radius,
		bool check2DOnly, int16 *numObjects, int16 lastObject, CEntity **objects);
	static void FindObjectsIntersectingCube(const CVector &start, const CVector &end, int16 *numObjects,
		int16 lastObject, CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
		bool checkDummies);
	static void FindObjectsIntersectingCubeSectorList(CPtrList &list, const CVector &start, const CVector &end,
		int16 *numObjects, int16 lastObject, CEntity **objects);
	static void FindObjectsIntersectingAngledCollisionBox(const CBox &box, const CMatrix &matrix,
		const CVector &position, float startX, float startY, float endX, float endY, int16 *numObjects,
		int16 lastObject, CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
		bool checkDummies);
	static void FindObjectsIntersectingAngledCollisionBoxSectorList(CPtrList &list, const CBox &box,
		const CMatrix &matrix, const CVector &position, int16 *numObjects, int16 lastObject, CEntity **objects);
	static void FindMissionEntitiesIntersectingCube(const CVector &start, const CVector &end, int16 *numObjects,
		int16 lastObject, CEntity **objects, bool checkVehicles, bool checkPeds, bool checkObjects);
	static void FindMissionEntitiesIntersectingCubeSectorList(CPtrList &list, const CVector &start, const CVector &end,
		int16 *numObjects, int16 lastObject, CEntity **objects, bool isVehicleList, bool isPedList, bool isObjectList);
	static float FindGroundZForCoord(float x, float y);
	static float FindGroundZFor3DCoord(float x, float y, float z, bool *found);
	static float FindRoofZFor3DCoord(float x, float y, float z, bool *found);
	static void RemoveReferencesToDeletedObject(CEntity *deletedObject);
	static void SetPedsOnFire(float x, float y, float z, float radius, CEntity *reason);
	static void SetPedsChoking(float x, float y, float z, float radius, CEntity *reason);
	static void SetCarsOnFire(float x, float y, float z, float radius, CEntity *reason);
	static void CheckObjectsEffectedByFire(float x, float y, float z, float radius, CEntity *reason);
	static void RemoveFallenPeds();
	static void RemoveFallenCars();
	static void UseDetonator(CEntity *entity);
	static CEntity *TestSphereAgainstWorld(CVector centre, float radius, CEntity *entityToIgnore, bool checkBuildings,
		bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSomeObjects,
		bool unk = false, bool ignoreFallenLights = false);
	static CEntity *TestSphereAgainstSectorList(CPtrList &list, CVector spherePos, float radius,
		CEntity *entityToIgnore, bool ignoreSomeObjects, bool ignoreFallenLights);
	static void RemoveEntityInsteadOfProcessingIt(CEntity *ent);
	static void ClearExcitingStuffFromArea(const CVector &pos, float radius, uint8 removeProjectilesAndTidyUpShadows);
	static void ClearCarsFromArea(float x1, float y1, float z1, float x2, float y2, float z2);
	static void ClearPedsFromArea(float x1, float y1, float z1, float x2, float y2, float z2);
	static void SetAllCarsCanBeDamaged(bool toggle);
	static void ExtinguishAllCarFiresInArea(CVector point, float range);
	static void CallOffChaseForArea(float x1, float y1, float x2, float y2);
	static void CallOffChaseForAreaSectorListVehicles(
		CPtrList &list, float x1, float y1, float x2, float y2, float startX, float startY, float endX, float endY);
	static void CallOffChaseForAreaSectorListPeds(
		CPtrList &list, float x1, float y1, float x2, float y2, float startX, float startY, float endX, float endY);
	static bool IsWanderPathClear(const CVector &point1, const CVector &point2, float distance, int32 maxSteps);
	static void StopAllLawEnforcersInTheirTracks();
	static bool CameraToIgnoreThisObject(CEntity *ent);
};
CEntity *FindPlayerEntity();
extern CColPoint gaTempSphereColPoints[]; // 0x4097D0
const CVector &FindPlayerCentreOfWorld_NoSniperShift();
const CVector &FindPlayerCentreOfWorld(int32 player);
