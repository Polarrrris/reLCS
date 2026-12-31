// CCrane, CCranes (Cranes.cpp)
#pragma once
#include "types.h"
#include "vector.h"
class CVehicle;
class CEntity;
class CObject;
class CPtrList;
enum { NUM_CRANES = 11 }; // ok: CCranes::AddThisOneCrane
class CCrane {
public: // size 0x8C ok
	enum CraneState {
		IDLE,
		GOING_TOWARDS_TARGET,
		LIFTING_TARGET,
		GOING_TOWARDS_TARGET_ONLY_HEIGHT,
		ROTATING_TARGET,
		DROPPING_TARGET
	};
	enum CraneStatus { NONE, ACTIVATED, DEACTIVATED };
	CEntity *m_pCraneEntity; // 0x00
	CObject *m_pHook;  // 0x04
	float m_fPickupX1, m_fPickupX2, m_fPickupY1, m_fPickupY2; // 0x08
	RslV3 m_vecDropoffTarget; // 0x18
	float m_fDropoffHeading; // 0x24
	float m_fPickupAngle;  // 0x28
	float m_fDropoffAngle;  // 0x2C
	float m_fPickupDistance; // 0x30
	float m_fDropoffDistance; // 0x34
	float m_fPickupHeight;  // 0x38
	float m_fDropoffHeight;  // 0x3C
	float m_fHookAngle;  // 0x40
	float m_fHookOffset;  // 0x44
	float m_fHookHeight;  // 0x48
	RslV3 m_vecHookInitPos; // 0x4C
	RslV3 m_vecHookCurPos;  // 0x58
	RslV2 m_vecHookVelocity; // 0x64
	CVehicle *m_pVehiclePickedUp; // 0x6C
	uint32 m_nTimeForNextCheck; // 0x70
	uint8 m_nCraneStatus;  // 0x74
	uint8 m_nCraneState;  // 0x75
	uint8 m_nVehiclesCollected; // 0x76
	bool m_bIsCrusher;  // 0x78
	bool m_bIsMilitaryCrane; // 0x7C
	bool m_bWasMilitaryCrane; // 0x80
	bool m_bIsTop;   // 0x84
	uint8 m_nSavedStatus;  // 0x88, new in LCS, name ours: SetupForSinglePlayer puts it back
	uint8 m_nSavedState;  // 0x89, name ours

	void InitialiseHook();
	void Update();
	bool RotateCarriedCarProperly();
	void FindCarInSectorList(CPtrList *list);
	bool DoesCranePickUpThisCarType(uint32 mi);
	bool GoTowardsTarget(float angleToTarget, float distanceToTarget, float targetHeight, float speedMultiplier = 1.0f);
	bool GoTowardsHeightTarget(float targetHeight, float speedMultiplier = 1.0f);
	void FindParametersForTarget(float x, float y, float z, float *angle, float *distance, float *height);
	void CalcHookCoordinates(float *x, float *y, float *z);
	void SetHookMatrix();

	float GetHeightToPickup() { return 4.0f + m_fPickupHeight + (m_bIsCrusher ? 4.5f : 0.0f); }
	float GetHeightToDropoff() { return m_bIsCrusher ? (2.0f + m_fDropoffHeight + 3.0f) : (2.0f + m_fDropoffHeight); }
	float GetHeightToPickupHeight() { return m_fPickupHeight + (m_bIsCrusher ? 7.0f : 4.0f); }
	float GetHeightToDropoffHeight() { return m_fDropoffHeight + (m_bIsCrusher ? 7.0f : 2.0f); }
};
class CCranes {
public:
	static uint32 CarsCollectedMilitaryCrane;
	static int32 NumCranes;
	static CCrane aCranes[NUM_CRANES];
	static void SetupForSinglePlayer();
	static void InitCranes();
	static void AddThisOneCrane(CEntity *craneEntity);
	static void ActivateCrane(float infX, float supX, float infY, float supY, float dropOffX, float dropOffY,
		float dropOffZ, float heading, bool isCrusher, bool isMilitary, float posX, float posY);
	static void DeActivateCrane(float x, float y);
	static bool IsThisCarPickedUp(float x, float y, CVehicle *vehicle);
	static void UpdateCranes();
	static void RenderCables();
	static bool DoesMilitaryCraneHaveThisOneAlready(uint32 mi);
	static bool RegisterCarForMilitaryCrane(uint32 mi);
	static bool HaveAllCarsBeenCollectedByMilitaryCrane();
	static bool IsThisCarBeingCarriedByAnyCrane(CVehicle *vehicle);
	static bool IsThisCarBeingTargettedByAnyCrane(CVehicle *vehicle);
};
