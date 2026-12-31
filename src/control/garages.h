// Garages: resprays, bomb shops, hideouts, crusher, collection garages
#pragma once
#include "types.h"
#include "vector.h"
#include "rsl.h"
class CObject;
class CPtrList;
class CEntity;
class CVehicle;
class CPed;
class CAutomobile;

enum {
	NUM_GARAGES = 32,
	NUM_GARAGE_STORED_CARS = 4,
	TOTAL_HIDEOUT_GARAGES = 12,
	TOTAL_COLLECTCARS_GARAGES = 4,
	TOTAL_COLLECTCARS_CARS = 16
};
enum eGarageState {
	GS_FULLYCLOSED,
	GS_OPENED,
	GS_CLOSING,
	GS_OPENING,
	GS_OPENEDCONTAINSCAR,
	GS_CLOSEDCONTAINSCAR,
	GS_AFTERDROPOFF,
	GS_ABOUTTOCRUSH  // new in LCS, name ours: the crusher waits 3 seconds with the car inside
};
enum eGarageType {
	GARAGE_NONE,
	GARAGE_MISSION,
	GARAGE_BOMBSHOP1,
	GARAGE_BOMBSHOP2,
	GARAGE_BOMBSHOP3,
	GARAGE_RESPRAY,
	GARAGE_COLLECTORSITEMS,
	GARAGE_COLLECTSPECIFICCARS,
	GARAGE_COLLECTCARS_1,
	GARAGE_COLLECTCARS_2,
	GARAGE_COLLECTCARS_3,
	GARAGE_FORCARTOCOMEOUTOF,
	GARAGE_60SECONDS,
	GARAGE_CRUSHER,
	GARAGE_MISSION_KEEPCAR,
	GARAGE_FOR_SCRIPT_TO_OPEN,
	GARAGE_HIDEOUT_ONE,
	GARAGE_HIDEOUT_TWO,
	GARAGE_HIDEOUT_THREE,
	GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE,
	GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR,
	GARAGE_MISSION_KEEPCAR_REMAINCLOSED,
	GARAGE_COLLECTCARS_4,
	GARAGE_FOR_SCRIPT_TO_OPEN_FOR_CAR,
	GARAGE_HIDEOUT_FOUR,
	GARAGE_HIDEOUT_FIVE,
	GARAGE_HIDEOUT_SIX,
	GARAGE_HIDEOUT_SEVEN,
	GARAGE_HIDEOUT_EIGHT,
	GARAGE_HIDEOUT_NINE,
	GARAGE_HIDEOUT_TEN,
	GARAGE_HIDEOUT_ELEVEN,
	GARAGE_HIDEOUT_TWELVE
};

class CStoredCar {
public:
	enum {
		FLAG_BULLETPROOF = 0x1,
		FLAG_FIREPROOF = 0x2,
		FLAG_EXPLOSIONPROOF = 0x4,
		FLAG_COLLISIONPROOF = 0x8,
		FLAG_MELEEPROOF = 0x10,
		FLAG_TYRESDONTBURST = 0x20,
		FLAG_TAKELESSDAMAGE = 0x40,
		FLAG_HEAVY = 0x80,
		FLAG_FIXEDCOLOUR = 0x100, // of a bike: m_bike_flag01
		FLAG_BOMB = 0x200,
		FLAG_NOTDAMAGEDUPSIDEDOWN = 0x400,
		FLAG_REWARD = 0x8000
	};
	int32 m_nModelIndex; // 0x0
	RslV3 m_vecPos; // 0x4
	RslV3 m_vecAngle; // 0x10
	float m_fTraction; // 0x1C
	uint32 m_nFlags; // 0x20
	uint8 m_nPrimaryColor; // 0x24
	uint8 m_nSecondaryColor; // 0x25
	uint8 m_nRadioStation; // 0x26
	int8 m_nVariationA; // 0x27
	int8 m_nVariationB; // 0x28
	void Init() { m_nModelIndex = 0; }
	bool HasCar() { return m_nModelIndex != 0; }
	void StoreCar(CVehicle *pVehicle);
	CVehicle *RestoreCar();
}; // size 0x2C

class CGarage {
public:
	uint8 m_eGarageType; // 0x0
	uint8 m_eGarageState; // 0x1
	uint8 m_nMaxStoredCars; // 0x2
	bool4 unk_4;  // 0x4, cleared by CGarages::AddOne
	bool4 m_bClosingWithoutTargetCar; // 0x8
	bool4 m_bDeactivated; // 0xC
	bool4 m_bResprayHappened; // 0x10
	int32 m_nTargetModelIndex; // 0x14
#ifdef LCS_PC
	bool IsDoorThere(int32 n) const; // not deleted since the pointer was found
#endif
	CEntity *m_pDoor1; // 0x18
	CEntity *m_pDoor2; // 0x1C
	uint8 m_bDoor1PoolIndex; // 0x20
	uint8 m_bDoor2PoolIndex; // 0x21
	bool4 m_bDoor1IsDummy; // 0x24
	bool4 m_bDoor2IsDummy; // 0x28
	bool4 m_bRecreateDoorOnNextRefresh; // 0x2C
	bool4 m_bRotatedDoor; // 0x30
	bool4 m_bCameraFollowsPlayer; // 0x34
	RslV3 m_vecCorner1; // 0x38
	RslV2 m_vDir1; // 0x44
	RslV2 m_vDir2; // 0x4C
	float m_fSupZ;  // 0x54
	uint8 unk_58[0x1C];
	float m_fDir1Len; // 0x74
	float m_fDir2Len; // 0x78
	float m_fInfX;  // 0x7C
	float m_fSupX;  // 0x80
	float m_fInfY;  // 0x84
	float m_fSupY;  // 0x88
	uint32 m_nTimeCarEntered; // 0x8C, crusher only, name ours
	uint8 unk_90[4];
	float m_fDoorPos; // 0x94
	float m_fDoorHeight; // 0x98
	float m_fDoor1X, m_fDoor1Y; // 0x9C
	float m_fDoor2X, m_fDoor2Y; // 0xA4
	float m_fDoor1Z; // 0xAC
	float m_fDoor2Z; // 0xB0
	uint32 m_nTimeToStartAction; // 0xB4
	uint8 m_bCollectedCarsState; // 0xB8
	CVehicle *m_pTarget; // 0xBC
	CStoredCar m_sStoredCar; // 0xC0, never used
	uint8 m_bDoorsInitialised; // 0xEC, name ours
	bool4 unk_F0;  // 0xF0, cleared by CGarages::AddOne
	bool4 m_bLocked;  // 0xF4
	uint8 unk_F8[4];
	bool4 unk_FC;  // 0xFC, cleared by CGarages::AddOne

	CGarage() {}
	float GetGarageCenterX() { return (m_fInfX + m_fSupX) / 2.0f; }
	float GetGarageCenterY() { return (m_fInfY + m_fSupY) / 2.0f; }

	void Update();
	bool IsStaticPlayerCarEntirelyInside();
	bool IsEntityEntirelyInside3D(CEntity *pEntity, float fMargin);
	bool IsEntityEntirelyOutside(CEntity *pEntity, float fMargin);
	bool IsGarageEmpty();
	bool IsPlayerOutsideGarage();
	bool IsEntityTouching3D(CEntity *pEntity);
	bool EntityHasASphereWayOutsideGarage(CEntity *pEntity, float fMargin);
	bool IsAnyOtherCarTouchingGarage(CVehicle *pException);
	void ThrowCarsNearDoorOutOfGarage(CVehicle *pException);
	bool IsAnyOtherPedTouchingGarage(CPed *pException);
	bool IsAnyCarBlockingDoor();
	int32 CountCarsWithCenterPointWithinGarage(CEntity *pException);
	void RemoveCarsBlockingDoorNotInside();
	void UpdateDoorsHeight();
	void BuildRotatedDoorMatrix(CEntity *pDoor, float fPosition);
	void UpdateCrusherAngle();
	void UpdateCrusherShake(float, float);
	void RefreshDoorPointers(bool bCreate);
	bool HasCraigCollectedThisCar(int32 mi);
	bool MarkThisCarAsCollectedForCraig(int32 mi);
	void OpenThisGarage();
	void CloseThisGarage();
	float CalcDistToGarageRectangleSquared(float X, float Y);
	float CalcSmallestDistToGarageDoorSquared(float X, float Y);
	void FindDoorsEntities();
	void FindDoorsEntitiesSectorList(CPtrList &list, bool dummy);
	void StoreAndRemoveCarsForThisHideOut(CStoredCar *aCars, int32 nMax);
	bool RestoreCarsForThisHideOut(CStoredCar *aCars);
	void TidyUpGarage();
	void TidyUpGarageClose();
	void PlayerArrestedOrDied();
	void CenterCarInGarage(CVehicle *pVehicle);
	bool IsPointInsideGarage(CVector pos);
	bool IsPointInsideGarage(CVector pos, float fMargin);
	int32 FindMaxNumStoredCarsForGarage();
}; // size 0x100

class CGarages {
public:
	static int32 CrushedCarId; // 0x3D9D30
	static uint8 CrushedCarReward; // 0x3D9D34, name ours: the money for a crushed car is multiplied by it, always 1
	static uint32 NumGarages; // 0x3D9D38
	static uint32 MessageEndTime; // 0x3D9D3C
	static uint32 MessageStartTime; // 0x3D9D40
	static bool PlayerInGarage; // 0x3D9D44
	static bool BombsAreFree; // 0x3D9D48
	static int32 CarsCollected; // 0x3D9D4C
	static int32 BankVansCollected; // 0x3D9D50
	static int32 PoliceCarsCollected; // 0x3D9D54
	static uint32 LastTimeHelpMessage; // 0x3D9D58
	static bool bCamShouldBeOutside; // 0x3D9D5C
	static bool RespraysAreFree; // 0x3D9D60
	static int32 MessageNumberInString2; // 0x3D9D64
	static char MessageIDString[8]; // 0x3D9D68
	static int32 MessageNumberInString; // 0x3D9D70
	static int32 CarTypesCollected[TOTAL_COLLECTCARS_GARAGES]; // 0x661990
	static CStoredCar aCarsInSafeHouse[TOTAL_HIDEOUT_GARAGES][NUM_GARAGE_STORED_CARS]; // 0x6619A0
	static CGarage aGarages[NUM_GARAGES]; // 0x40A870

	static void Init();
	static void Shutdown();
	static void Update();
	static int16 AddOne(
		float X1, float Y1, float Z1, float X2, float Y2, float X3, float Y3, float Z2, uint8 type, uint32 targetId);
	static uint8 InitDoorGubbins(uint32 garage, uint8 type);
	static void SetupAnyGaragesForThisIsland();
	static void ChangeGarageType(int16 garage, uint8 type, uint32 mi);
	static void LockGarage(int16 garage, bool bLock);
	static void PrintMessages();
	static bool IsCarSprayable(CAutomobile *pVehicle);
	static void TriggerMessage(const char *text, int16 num1, uint16 time, int16 num2);
	static void SetTargetCarForMissionGarage(int16 garage, CAutomobile *pVehicle);
	static bool HasCarBeenDroppedOffYet(int16 garage);
	static bool HasImportExportGarageCollectedThisCar(int16 garage, int32 car);
	static bool IsGarageOpen(int16 garage);
	static bool IsGarageClosed(int16 garage);
	static bool HasResprayHappened(int16 garage);
	static void SetGarageDoorToRotate(int16 garage);
	static void SetLeaveCameraForThisGarage(int16 garage);
	static bool IsThisCarWithinGarageArea(int16 garage, CEntity *pCar);
	static bool HasCarBeenCrushed(int32 handle);
	static bool IsPointInAGarageCameraZone(CVector point);
	static bool CameraShouldBeOutside();
	static void GivePlayerDetonator();
	static float FindDoorHeightForMI(uint32 mi);
	static void PlayerArrestedOrDied();
	static void CloseHideOutGaragesBeforeSave();
	static int32 CountCarsInHideoutGarage(uint8 type);
	static bool IsPointWithinHideOutGarage(CVector &point);
	static bool IsPointWithinAnyGarage(CVector &point);
	static void SetAllDoorsBackToOriginalHeight();
	static int32 FindSafeHouseIndexForGarageType(int32 type);
	static void Save(uint8 *buf, uint32 *size);
	static void Load(uint8 *buf, uint32 size);
	static bool IsModelIndexADoor(uint32 id);

	static void SetFreeBombs(bool bValue) { BombsAreFree = bValue; }
	static void SetFreeResprays(bool bValue) { RespraysAreFree = bValue; }
	static void ActivateGarage(int16 garage)
	{
		aGarages[garage].m_bDeactivated = false;
		if (aGarages[garage].m_eGarageType == GARAGE_FORCARTOCOMEOUTOF &&
			aGarages[garage].m_eGarageState == GS_FULLYCLOSED)
			aGarages[garage].m_eGarageState = GS_OPENING;
	}
	static void DeActivateGarage(int16 garage) { aGarages[garage].m_bDeactivated = true; }
};
