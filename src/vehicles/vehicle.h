// CVehicle and the classes derived from it. Offsets in comments; "ok" = proven by matching code
#pragma once
#include "physical.h"
#include "autopilot.h"
#include "handling.h"
#include "door.h"
#include "damagemanager.h"
#include "crime.h"
#include "modelinfo.h"
#include "weapon.h"
#include "animation.h"
#include "modelindices.h"
class CPed;
class CPlayerPed;
class CCopPed;
class CFire;
enum { RANDOM_VEHICLE = 1, MISSION_VEHICLE = 2, PARKED_VEHICLE = 3, PERMANENT_VEHICLE = 4 };
enum {
	HANDLING_NEUTRALHANDLING = 0x1000,
	HANDLING_HAS_NO_ROOF = 0x2000,
	HANDLING_IS_BIG = 0x4000,
	HANDLING_HALOGEN_LIGHTS = 0x8000,
	HANDLING_IS_BIKE = 0x10000,
	HANDLING_IS_HELI = 0x20000,
	HANDLING_IS_PLANE = 0x40000,
	HANDLING_IS_BOAT = 0x80000,
	HANDLING_1G_BOOST = 1,
	HANDLING_2G_BOOST = 2,
	HANDLING_REV_BONNET = 4,
	HANDLING_HANGING_BOOT = 8,
	HANDLING_NO_DOORS = 0x10,
	HANDLING_IS_VAN = 0x20,
	HANDLING_IS_BUS = 0x40,
	HANDLING_IS_LOW = 0x80,
	HANDLING_DBL_EXHAUST = 0x100,
	HANDLING_TAILGATE_BOOT = 0x200,
	HANDLING_NOSWING_BOOT = 0x400,
	HANDLING_NONPLAYER_STABILISER = 0x800,
	HANDLING_NO_EXHAUST = 0x100000,
	HANDLING_REARWHEEL_1ST = 0x200000,
	HANDLING_HANDBRAKE_TYRE = 0x400000,
	HANDLING_SIT_IN_BOAT = 0x800000,
	HANDLING_FAT_REARW = 0x1000000,
	HANDLING_NARROW_FRONTW = 0x2000000,
	HANDLING_GOOD_INSAND = 0x4000000,
	HANDLING_UNKNOWN = 0x8000000
};
enum eCarNodes {
	CAR_WHEEL_RF = 1,
	CAR_WHEEL_RM,
	CAR_WHEEL_RB,
	CAR_WHEEL_LF,
	CAR_WHEEL_LM,
	CAR_WHEEL_LB,
	CAR_BUMP_FRONT,
	CAR_BUMP_REAR,
	CAR_WING_RF,
	CAR_WING_RR, // CAR_DOOR_RF = 11, _LF = 15, _LR = 16 ok
	CAR_DOOR_RF,
	CAR_DOOR_RR,
	CAR_WING_LF,
	CAR_WING_LR,
	CAR_DOOR_LF,
	CAR_DOOR_LR,
	CAR_BONNET,
	CAR_BOOT,
	CAR_WINDSCREEN,
	NUM_CAR_NODES
};
enum {
	CAR_DOOR_FLAG_UNKNOWN = 0,
	CAR_DOOR_FLAG_LF = 1,
	CAR_DOOR_FLAG_LR = 2,
	CAR_DOOR_FLAG_RF = 4,
	CAR_DOOR_FLAG_RR = 8
};
enum eCarLock {
	CARLOCK_NOT_USED,
	CARLOCK_UNLOCKED,
	CARLOCK_LOCKED,
	CARLOCK_LOCKOUT_PLAYER_ONLY,
	CARLOCK_LOCKED_PLAYER_INSIDE,
	CARLOCK_LOCKED_INITIALLY,
	CARLOCK_FORCE_SHUT_DOORS,
	CARLOCK_7,
	CARLOCK_8,
	CARLOCK_LOCKED_BUT_CAN_BE_DAMAGED = 9
}; // 9 ok
enum eBombType {
	CARBOMB_NONE,
	CARBOMB_TIMED,
	CARBOMB_ONIGNITION,
	CARBOMB_REMOTE,
	CARBOMB_TIMEDACTIVE,
	CARBOMB_ONIGNITIONACTIVE
};
enum eDoors { DOOR_BONNET, DOOR_BOOT, DOOR_FRONT_LEFT, DOOR_FRONT_RIGHT, DOOR_REAR_LEFT, DOOR_REAR_RIGHT };
enum ePanels {
	VEHPANEL_FRONT_LEFT,
	VEHPANEL_FRONT_RIGHT,
	VEHPANEL_REAR_LEFT,
	VEHPANEL_REAR_RIGHT,
	VEHPANEL_WINDSCREEN,
	VEHBUMPER_FRONT,
	VEHBUMPER_REAR
};
enum {
	CAR_PIECE_BONNET = 1,
	CAR_PIECE_BOOT,
	CAR_PIECE_BUMP_FRONT,
	CAR_PIECE_BUMP_REAR,
	CAR_PIECE_DOOR_LF,
	CAR_PIECE_DOOR_RF,
	CAR_PIECE_DOOR_LR,
	CAR_PIECE_DOOR_RR,
	CAR_PIECE_WING_LF,
	CAR_PIECE_WING_RF,
	CAR_PIECE_WING_LR,
	CAR_PIECE_WING_RR,
	CAR_PIECE_WHEEL_LF,
	CAR_PIECE_WHEEL_RF,
	CAR_PIECE_WHEEL_LR,
	CAR_PIECE_WHEEL_RR,
	CAR_PIECE_WINDSCREEN
}; // 13 to 16 ok: LF, RF, LR, RR
enum tWheelState { WHEEL_STATE_NORMAL, WHEEL_STATE_SPINNING, WHEEL_STATE_SKIDDING, WHEEL_STATE_FIXED };
enum eFlightModel {
	FLIGHT_MODEL_DODO,
	FLIGHT_MODEL_RCPLANE,
	FLIGHT_MODEL_RCHELI,
	FLIGHT_MODEL_SEAPLANE,
	FLIGHT_MODEL_PLANE_UNUSED,
	FLIGHT_MODEL_PLANE,
	FLIGHT_MODEL_HELI
};
enum eVehicleAppearance {
	VEHICLE_APPEARANCE_NONE,
	VEHICLE_APPEARANCE_CAR,
	VEHICLE_APPEARANCE_BIKE,
	VEHICLE_APPEARANCE_HELI,
	VEHICLE_APPEARANCE_BOAT,
	VEHICLE_APPEARANCE_PLANE
}; // ok
enum {
	CARWHEEL_FRONT_LEFT,
	CARWHEEL_REAR_LEFT,
	CARWHEEL_FRONT_RIGHT,
	CARWHEEL_REAR_RIGHT,
	BIKEWHEEL_FRONT = 0,
	BIKEWHEEL_REAR
};
enum eBikeWheelSpecial { BIKE_WHEELSPEC_0, BIKE_WHEELSPEC_1, BIKE_WHEELSPEC_2, BIKE_WHEELSPEC_3 };
enum {
	ROTOR_BOTTOM = -3,
	ROTOR_BACK,
	ROTOR_LEFT,
	ROTOR_RIGHT = 1,
	ROTOR_FRONT,
	ROTOR_TOP
}; // jump tables 0x3C8430, 0x3C8450; the numbers differ from Vice City
// Vehicle models. Names in the order of the game's default.ide; the values from 0xFFFFFC00 up are Vice City models that
// LCS does not have
enum {
	MI_LANDSTAL = 131,
	MI_IDAHO,
	MI_STINGER,
	MI_LINERUN,
	MI_PEREN,
	MI_SENTINEL,
	MI_PATRIOT,
	MI_FIRETRUCK,
	MI_TRASH,
	MI_STRETCH,
	MI_MANANA,
	MI_INFERNUS,
	MI_BLISTA,
	MI_PONY,
	MI_MULE,
	MI_CHEETAH,
	MI_AMBULAN,
	MI_FBICAR,
	MI_MOONBEAM,
	MI_ESPERANT,
	MI_TAXI,
	MI_KURUMA,
	MI_BOBCAT,
	MI_MRWHOOP,
	MI_BFINJECT,
	MI_HEARSE,
	MI_POLICE,
	MI_ENFORCER,
	MI_SECURICA,
	MI_BANSHEE,
	MI_BUS,
	MI_RHINO,
	MI_BARRACKS,
	MI_DODO,
	MI_COACH,
	MI_CABBIE,
	MI_STALLION,
	MI_RUMPO,
	MI_BELLYUP = 170,
	MI_MRWONGS,
	MI_MAFIA,
	MI_YARDIE,
	MI_YAKUZA,
	MI_DIABLOS,
	MI_COLUMB,
	MI_HOODS,
	MI_PANLANT,
	MI_FLATBED,
	MI_YANKEE,
	MI_BORGNINE,
	MI_TOYZ,
	MI_CAMPVAN,
	MI_BALLOT,
	MI_SHELBY,
	MI_PONTIAC,
	MI_ESPRIT,
	MI_AMMOTRUCK,
	MI_HOTROD,
	MI_SINDACCO,
	MI_FORELLI,
	MI_FERRY,
	MI_GHOST,
	MI_SPEEDER,
	MI_REEFER,
	MI_PREDATOR,
	MI_ESCAPE = 198,
	MI_CHOPPER,
	MI_AIRTRAIN,
	MI_DEADDODO,
	MI_ANGEL,
	MI_PIZZABOY,
	MI_NOODLEBOY,
	MI_PCJ600,
	MI_FAGGIO,
	MI_FREEWAY,
	MI_AVENGER,
	MI_MANCHEZ,
	MI_SANCHEZ,
	MI_RCGOBLIN,
	MI_RCRAIDER,
	MI_HUNTER,
	MI_MAVERICK,
	MI_POLMAV,
	MI_VCNMAV,
	MI_SKIMMER = -1000,
	MI_CADDY = -999,
	MI_TROPIC = -992,
	MI_COASTG = -991,
	MI_MARQUIS = -990,
	MI_JETMAX = -989,
	MI_RIO = -988,
	MI_DINGHY = -987,
	MI_SQUALO = -974,
	MI_FBIRANCH = -982,
	MI_LOVEFIST = -968,
	MI_KAUFMAN = -967,
	MI_SEASPAR = -986,
	MI_SPARROW = -985,
	MI_VOODOO = -984,
	MI_SANDKING = -981,
	MI_BAGGAGE = -963,
	MI_TOPFUN = -955,
	MI_RCBARON = -955,
	MI_VICECHEE = -954,
	MI_PHEONIX = -973
};
class CVehicle : public CPhysical {
public:
	static bool bWheelsOnlyCheat, bAllDodosCheat, bCheat3, bCheat4, bCheat5, bAllTaxisHaveNitro, bHoverCheat, bCheat8,
		bCheat9, bCheat10; // 3d88b8..3d88dc
	tHandlingData *pHandling; // 0x150 ok
	tFlyingHandlingData *pFlyingHandling; // 0x154
	CAutoPilot AutoPilot; // 0x160 ok
	uint8 m_currentColour1; // 0x1F0
	uint8 m_currentColour2; // 0x1F1
	int8 m_aExtras[2]; // 0x1F2 ok
	uint16 m_nAlarmState; // 0x1F4 ok
	uint16 m_nRouteSeed; // 0x1F6 ok
	CPed *pDriver; // 0x1F8 ok
	CPed *pPassengers[8]; // 0x1FC ok
	CPed *GetPassenger(int32 n) { return pPassengers[n]; } // Vice City Stories has it as a function
	uint8 m_nNumPassengers; // 0x21C ok
	uint8 m_nNumGettingIn; // 0x21D ok
	uint8 m_nGettingInFlags; // 0x21E ok
	uint8 m_nGettingOutFlags; // 0x21F ok
	uint8 m_nNumMaxPassengers; // 0x220 ok
	uint8 unk_224[0x1C];
	CEntity *m_pCurGroundEntity; // 0x240
	CFire *m_pCarFire; // 0x244 ok
	float m_fSteerAngle; // 0x248
	float m_fGasPedal; // 0x24C ok
	float m_fBrakePedal; // 0x250 ok
	uint8 VehicleCreatedBy; // 0x254 ok
	uint32 bIsLawEnforcer : 1; // 0x255, bit 40 of the 64-bit word at 0x250 ok
	uint32 bIsAmbulanceOnDuty : 1; // 41 ok
	uint32 bIsFireTruckOnDuty : 1; // 42 ok
	uint32 bIsLocked : 1; // 43 ok
	uint32 bEngineOn : 1; // 44
	bool bIsHandbrakeOn : 1; // 45, the only one read by shift (notes/flagbits.py)
	uint32 bLightsOn : 1; // 46
	uint32 bFreebies : 1; // 47 ok
	uint32 bIsVan : 1; // 48
	uint32 bIsBus : 1; // 49 ok
	uint32 bIsBig : 1; // 50
	uint32 bLowVehicle : 1; // 51
	uint32 bComedyControls : 1; // 52
	uint32 bWarnedPeds : 1; // 53
	uint32 bCraneMessageDone : 1; // 54
	uint32 bExtendedRange : 1; // 55
	uint32 bTakeLessDamage : 1; // 56
	uint32 bIsDamaged : 1; // 57
	uint32 bHasBeenOwnedByPlayer : 1; // 58
	uint32 bFadeOut : 1; // 59 ok
	uint32 bIsBeingCarJacked : 1; // 60
	uint32 bCreateRoadBlockPeds : 1; // 61
	uint32 bCanBeDamaged : 1; // 62
	uint32 bUsingSpecialColModel : 1; // 63
	uint32 bUnk258_0 : 1; // 0x258 bit 0, cleared by SetDriver
	int8 unk_259; // 0x259, -1 when there is no driver
	uint32 bOccupantsHaveBeenGenerated : 1; // 0x25A, bit 16
	uint32 bGunSwitchedOff : 1; // 17 ok
	uint32 bVehicleColProcessed : 1; // 18 ok
	uint32 bIsCarParkVehicle : 1; // 19
	uint32 bHasAlreadyBeenRecorded : 1; // 20
	uint32 bPartOfConvoy : 1; // 21
	uint32 bHeliMinimumTilt : 1; // 22
	uint32 bAudioChangingGear : 1; // 23
	uint32 bIsDrowning : 1; // 24
	uint32 bTyresDontBurst : 1; // 25
	uint32 bCreatedAsPoliceVehicle : 1; // 26
	uint32 bRestingOnPhysical : 1; // 27 ok
	uint32 bParking : 1; // 28
	uint32 bCanPark : 1; // 29
	uint32 bIsReward : 1; // 30, cleared first in the constructor
	uint8 m_numPedsUseItAsCover; // 0x25C
	uint8 m_nAmmoInClip; // 0x25D ok
	int8 m_nPacManPickupsCarried; // 0x25E
	uint8 m_nRoadblockType; // 0x25F
	uint8 m_bGarageTurnedLightsOff; // 0x260, set while a respray or bomb shop closes
	float m_fWheelspinShake; // 0x264, name ours: averaged over the wheels that spin
	float m_fHealth; // 0x268 ok
	float unk_26C; // 0x26C, 0.0
	uint8 m_nCurrentGear; // 0x270 ok
	float m_fChangeGearTime; // 0x274
	uint32 m_nSetPieceExtendedRangeTime; // 0x278
	uint32 m_nGunFiringTime; // 0x27C ok
	uint32 m_nTimeOfDeath; // 0x280
	uint16 m_nTimeBlocked; // 0x284
	uint16 m_nBombTimer; // 0x286 ok
	CEntity *m_pBlowUpEntity; // 0x288 ok
	float m_fMapObjectHeightAhead; // 0x28C
	float m_fMapObjectHeightBehind; // 0x290
	eCarLock m_nDoorLock; // 0x294 ok
	CEntity *m_pLastDamageEntity; // 0x298 ok
	uint16 unk_29C;
	uint8 unk_29E;
	int8 m_nLastWeaponDamage; // 0x29F ok
	uint8 m_nRadioStation; // 0x2A0 ok
	uint8 m_bRainAudioCounter; // 0x2A1
	uint8 m_bRainSamplesCounter; // 0x2A2
	int8 unk_2A3; // -1
	int8 unk_2A4; // a countdown
	uint32 m_nCarHornTimer; // 0x2A8 ok
	uint8 m_nCarHornPattern; // 0x2AC
	uint8 m_bSirenOrAlarm; // 0x2AD
	uint8 m_nCarHornDelay; // 0x2AE
	uint8 m_comedyControlState; // 0x2AF
	int32 unk_2B0, unk_2B4;
	CStoredCollPoly m_aCollPolys[2]; // 0x2C0 ok, valid at 0x2F0 and 0x330
	float m_fSteerInput; // 0x340
	int32 m_vehType; // 0x344 ok
	int32 unk_348; // 0x348

	static float rcHeliHeightLimit;
	static bool bDisableRemoteDetonation, bDisableRemoteDetonationOnContact;

	static void *operator new(size_t size);
	static void operator delete(void *p);
	CVehicle(uint8 CreatedBy);
	~CVehicle();
	void SetModelIndex(uint32 id);
	void PreRender();
	bool SetupLighting();
	void RemoveLighting(bool reset);
	void FlagToDestroyWhenNextProcessed() {}
	virtual void ProcessControlInputs(uint8 pad) {} // vtable 0xB8
	virtual void GetComponentWorldPosition(int32 component, CVector &pos) {} // 0xC0
	virtual bool IsComponentPresent(int32 component) { return false; } // 0xC8
	virtual void SetComponentRotation(int32 component, CVector rotation) {} // 0xD0
	virtual void OpenDoor(int32 component, eDoors door, float ratio) {} // 0xD8
	virtual void ProcessOpenDoor(uint32 door, uint32 anim, float time) {} // 0xE0
	virtual bool IsDoorReady(eDoors door) { return false; } // 0xE8
	virtual bool IsDoorFullyOpen(eDoors door) { return false; } // 0xF0
	virtual bool IsDoorClosed(eDoors door) { return false; } // 0xF8
	virtual bool IsDoorMissing(eDoors door) { return false; } // 0x100
	virtual bool IsOpenTopCar() { return false; } // 0x108
	virtual void RemoveRefsToVehicle(CEntity *ent) {} // 0x110
	virtual void BlowUpCar(CEntity *culprit) {} // 0x118 ok
	virtual bool SetUpWheelColModel(CColModel *colModel) { return false; } // 0x120
	virtual void BurstTyre(uint8 tyre, bool applyForces) {} // 0x128
	virtual bool IsRoomForPedToLeaveCar(uint32 component, CVector *forcedDoorPos) { return false; } // 0x130 ok
	virtual bool IsClearToDriveAway(); // 0x138
	virtual float GetHeightAboveRoad(); // 0x140
	virtual void PlayCarHorn() {} // 0x148

	uint32 GetModelIndex() const
	{
		return m_modelIndex;
	} // CVehicle code wants uint32, Physical.cpp the int16 of CEntity; how the original spelled it is open
	int32 GetVehicleAppearance();
	bool IsCar() { return m_vehType == VEHICLE_TYPE_CAR; }
	CPed *GetDriver() { return pDriver; } // read before a call on the other side of a comparison
	bool IsTaxi()
	{
		return GetModelIndex() == MI_TAXI || GetModelIndex() == MI_CABBIE || GetModelIndex() == MI_BORGNINE ||
			GetModelIndex() == MI_KAUFMAN;
	}
	bool IsBoat() { return m_vehType == VEHICLE_TYPE_BOAT; }
	bool IsTrain() { return m_vehType == VEHICLE_TYPE_TRAIN; }
	bool IsHeli() { return m_vehType == VEHICLE_TYPE_HELI; }
	bool IsPlane() { return m_vehType == VEHICLE_TYPE_PLANE; }
	bool IsRealHeli() { return (pHandling->Flags & HANDLING_IS_HELI) != 0; }
	void SetMoveSpeed(float x, float y, float z) { m_vecMoveSpeed = CVector(x, y, z); }
	void SetMoveSpeed(const CVector &v) { m_vecMoveSpeed = v; }
	void SetTurnSpeed(float x, float y, float z) { m_vecTurnSpeed = CVector(x, y, z); }
	void SetHandbrake(bool on) { bIsHandbrakeOn = on; } // name ours
	bool IsRealPlane() { return (pHandling->Flags & HANDLING_IS_PLANE) != 0; }
	bool IsBike() { return m_vehType == VEHICLE_TYPE_BIKE; }
	int8 GetCurrentDirection() { return AutoPilot.m_nCurrentDirection; } // name ours (CCarCtrl::GenerateOneRandomCar)
	void FlyingControl(eFlightModel flightModel);
	bool DoBladeCollision(CVector pos, CMatrix &matrix, int16 rotorType, float radius, float damageMult);
	bool BladeColSectorList(
		CPtrList &list, CColModel &rotorColModel, CMatrix &matrix, int16 rotorType, float damageMult);
	void ProcessWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed, CVector &wheelContactPoint,
		int32 wheelsOnGround, float thrust, float brake, float adhesion, int8 wheelId, float *wheelSpeed,
		tWheelState *wheelState, uint16 wheelStatus);
	void ProcessBikeWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed,
		CVector &wheelContactPoint, int32 wheelsOnGround, float thrust, float brake, float adhesion,
		float destabTraction, int8 wheelId, float *wheelSpeed, tWheelState *wheelState, eBikeWheelSpecial special,
		uint16 wheelStatus);
	void ExtinguishCarFire();
	void SetCanBeDamaged(bool value) { bCanBeDamaged = value; } // name ours
	void ProcessDelayedExplosion();
	float ProcessWheelRotation(tWheelState state, const CVector &fwd, const CVector &speed, float radius);
	int32 FindTyreNearestPoint(float x, float y);
	bool IsLawEnforcementVehicle();
	void ChangeLawEnforcerState(uint8 enable);
	bool UsesSiren();
	bool PedsShouldScreamOnDisembarking();
	bool IsVehicleNormal();
	bool CarHasRoof();
	bool IsUpsideDown();
	bool IsOnItsSide();
	bool CanBeDeleted();
	bool CanPedOpenLocks(const CPed *ped);
	bool CanDoorsBeDamaged();
	bool CanPedEnterCar();
	bool CanPedExitCar(bool jumpExit);
	bool CanPedJumpOutCar();
	bool CanPedJumpOffBike();
	CPed *SetUpDriver();
	CPed *SetupPassenger(int32 n);
	void SetDriver(CPed *driver);
	bool AddPassenger(CPed *passenger);
	bool AddPassenger(CPed *passenger, uint8 n);
	void RemovePassenger(CPed *passenger);
	void RemoveDriver();
	bool IsDriver(CPed *ped);
	bool IsDriver(int32 model);
	bool IsPassenger(CPed *ped);
	bool IsPassenger(int32 model); // 0x32A160, not in the tables
	bool AreThereAnyPassengers();
	void UpdatePassengerList();
	void ProcessCarAlarm();
	bool IsSphereTouchingVehicle(float sx, float sy, float sz, float radius);
	bool ShufflePassengersToMakeSpace();
	void MakeNonDraggedPedsLeaveVehicle(CPed *ped1, CPed *ped2, CPlayerPed *&player, CCopPed *&cop);
	void InflictDamage(CEntity *damagedBy, eWeaponType weaponType, float damage, CVector pos);
	void OccupantsReactToDamage(CEntity *damagedBy);
	void DoFixedMachineGuns();
	void FireFixedMachineGuns();
	void ActivateBomb();
	void KillPedsInVehicle(CEntity *culprit);
	void SetComponentElementAlpha(RslElement *element, int32 alpha);
	void UpdateElementGroupAlpha();
	static void HeliDustGenerate(CEntity *heli, float radius, float ground, int32 rnd);
	CVehicleModelInfo *GetModelInfo() { return (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_modelIndex); }
	bool IsAlarmOn() { return m_nAlarmState != 0 && m_nAlarmState != 0xFFFF && GetStatus() != STATUS_WRECKED; }
	CAutoPilot *GetAutoPilot() { return &AutoPilot; }
	int32 GetVehicleType() { return m_vehType; }
	int32 GetVehicleType() const { return m_vehType; }
	void SetRadioStation(int8 station) { m_nRadioStation = station; }
}; // size 0x350

class CObject;
class CAutomobile : public CVehicle {
public:
	CDamageManager Damage; // 0x350 ok
	CDoor Doors[6]; // 0x370 ok
	RslNode *m_aCarNodes[NUM_CAR_NODES]; // 0x490 ok
	CColPoint m_aWheelColPoints[4]; // 0x4E0 ok
	float m_aSuspensionSpringRatio[4]; // 0x5E0 ok
	float m_aSuspensionSpringRatioPrev[4]; // 0x5F0 ok
	float m_aWheelTimer[4]; // 0x600 ok, set to 4.0 when the wheel is touching ground, then decremented
	float m_auto_unused1; // 0x610
	float unk_614, unk_618; // 0x614
	int32 m_aWheelSkidmarkType[4]; // 0x61C
	bool m_aWheelSkidmarkBloody[4]; // 0x62C
	bool m_aWheelSkidmarkUnk[4]; // 0x63C
	float m_aWheelRotation[4]; // 0x64C ok
	float m_aWheelPosition[4]; // 0x65C ok
	float m_aWheelSpeed[4]; // 0x66C ok
	uint8 m_auto_unused2; // 0x67C
	uint8 m_bombType : 3; // 0x67D, bits 40 to 42 of the 64-bit word at 0x678 ok, uint8: dsrl32 8/andi 0xff/andi 7 in
						  // cAudioManager::ProcessCarBombTick
	uint32 bTaxiLight : 1; // 43 ok
	uint32 bUnk678_44 : 1; // 44, new in LCS
	uint32 bFixedColour : 1; // 45
	uint32 bBigWheels : 1; // 46
	uint32 bWaterTight : 1; // 47, no damage for non-player peds
	uint32 bNotDamagedUpsideDown : 1; // 48
	uint32 bMoreResistantToDamage : 1; // 49
	uint32 bTankDetonateCars : 1; // 50 ok
	uint32 bStuckInSand : 1; // 51
	uint32 bHeliDestroyed : 1; // 52
	CEntity *m_pBombRigger; // 0x680
	uint16 m_doingBurnout; // 0x684
	uint16 m_hydraulicState; // 0x686
	uint32 m_nBusDoorTimerEnd; // 0x688 ok
	uint32 m_nBusDoorTimerStart; // 0x68C ok
	float m_aSuspensionSpringLength[4]; // 0x690 ok
	float m_aSuspensionLineLength[4]; // 0x6A0 ok
	float m_fHeightAboveRoad; // 0x6B0 ok
	float m_fTraction; // 0x6B4
	float m_fTireTemperature; // 0x6B8
	float m_fOrientation; // 0x6BC ok, for heli and plane go-to
	float m_fPlaneSteer; // 0x6C0, related to the above
	float m_fVelocityChangeForAudio; // 0x6C4
	float m_randomValues[6]; // 0x6C8
	float m_fFireBlowUpTimer; // 0x6E0 ok
	CPhysical *m_aGroundPhysical[4]; // 0x6E4 ok, physicals touching wheels
	CVector m_aGroundOffset[4]; // 0x700 ok, from ground object to colpoint
	CEntity *m_pSetOnFireEntity; // 0x740 ok
	float m_weaponDoorTimerLeft; // 0x744
	float m_weaponDoorTimerRight; // 0x748
	float m_fCarGunLR; // 0x74C
	float m_fCarGunUD; // 0x750
	float m_fHeliOrientation; // 0x754 ok
	float m_fPropellerRotation; // 0x758
	uint8 stuff4[4]; // 0x75C
	uint8 m_nWheelsOnGround; // 0x760
	uint8 m_nDriveWheelsOnGround; // 0x761
	uint8 m_nDriveWheelsOnGroundPrev; // 0x762
	float m_fGasPedalAudio; // 0x764
	tWheelState m_aWheelState[4]; // 0x768 ok

	static uint8 m_sAllTaxiLights;

	CAutomobile(int32 id, uint8 CreatedBy);
	virtual ~CAutomobile() {}
	virtual void SetModelIndex(uint32 id);
	virtual void ProcessControl();
	virtual void Teleport(CVector pos);
	virtual void PreRender();
	virtual void Render();
	virtual int32 ProcessEntityCollision(CEntity *ent, CColPoint *colpoints);
	virtual void ProcessControlInputs(uint8 pad);
	virtual void GetComponentWorldPosition(int32 component, CVector &pos);
	virtual bool IsComponentPresent(int32 component);
	virtual void SetComponentRotation(int32 component, CVector rotation);
	virtual void OpenDoor(int32 component, eDoors door, float openRatio);
	virtual void ProcessOpenDoor(uint32 door, uint32 anim, float time);
	virtual bool IsDoorReady(eDoors door);
	virtual bool IsDoorFullyOpen(eDoors door);
	virtual bool IsDoorClosed(eDoors door);
	virtual bool IsDoorMissing(eDoors door);
	virtual bool IsOpenTopCar();
	virtual void RemoveRefsToVehicle(CEntity *ent);
	virtual void BlowUpCar(CEntity *culprit);
	virtual bool SetUpWheelColModel(CColModel *colModel);
	virtual void BurstTyre(uint8 wheel, bool applyForces);
	virtual bool IsRoomForPedToLeaveCar(uint32 component, CVector *doorOffset);
	virtual float GetHeightAboveRoad() { return m_fHeightAboveRoad; }
	virtual void PlayCarHorn();

	void FireTruckControl();
	void TankControl();
	void HydraulicControl();
	void VehicleDamage(float impulse, uint16 damagedPiece);
	void ProcessBuoyancy();
	void DoDriveByShootings();
	void DoHoverSuspensionRatios();
	void ProcessCarWheelPair(int32 leftWheel, int32 rightWheel, float steerAngle, CVector *contactSpeeds,
		CVector *contactPoints, float traction, float acceleration, float brake, bool bFront);
	int32 RcbanditCheckHitWheels();
	int32 RcbanditCheck1CarWheels(CPtrList &list);
	void PlaceOnRoadProperly();
	void dmgDrawCarCollidingParticles(const CVector &pos, float amount);
	void AddDamagedVehicleParticles();
	int32 AddWheelDirtAndWater(CColPoint &colpoint, uint32 belowEffectSpeed);
	void PlayHornIfNecessary();
	void ResetSuspension();
	void SetupSuspensionLines();
	void ScanForCrimes();
	void BlowUpCarsInPath();
	bool HasCarStoppedBecauseOfLight();
	void SetBusDoorTimer(uint32 timer, uint8 type);
	void ProcessAutoBusDoors();
	void ProcessSwingingDoor(int32 component, eDoors door);
	void SetupDamageAfterLoad();
	CObject *SpawnFlyingComponent(int32 component, uint32 type);
	CObject *RemoveBonnetInPedCollision();
	void SetPanelDamage(int32 component, ePanels panel, bool noFlyingComponents = false);
	void SetBumperDamage(int32 component, ePanels panel, bool noFlyingComponents = false);
	void SetDoorDamage(int32 component, eDoors door, bool noFlyingComponents = false);
	void TellHeliToGoToCoors(float x, float y, float z, uint8 speed);
	void TellPlaneToGoToCoors(float x, float y, float z, uint8 speed);
	void SetHeliOrientation(float orient);
	void ClearHeliOrientation();
	void Fix();
	void SetComponentVisibility(RslNode *node, uint32 flags);
	void SetupModelNodes();
	void SetTaxiLight(bool light);
	static void SetAllTaxiLights(bool set);
	void HideAllComps();
	void ShowAllComps();
	void ReduceHornCounter();
	void PopBoot();
	void PopBootUsingPhysics();
	void CloseAllDoors();
	CPed *KnockPedOutCar(eWeaponType weapon, uint16 door, CPed *ped);
}; // size 0x780
enum eBikeNodes {
	BIKE_CHASSIS = 1,
	BIKE_FORKS_FRONT,
	BIKE_FORKS_REAR,
	BIKE_WHEEL_FRONT,
	BIKE_WHEEL_REAR,
	BIKE_MUDGUARD,
	BIKE_HANDLEBARS,
	NUM_BIKE_NODES
};
#include "skidmarks.h"
enum { BIKESUSP_F1, BIKESUSP_F2, BIKESUSP_R1, BIKESUSP_R2 };
class CBike : public CVehicle {
public: // size 0x650
	RslNode *m_aBikeNodes[NUM_BIKE_NODES]; // 0x350 ok
	bool bLeanMatrixClean; // 0x370 ok
	int32 unk_374[3]; // never used, perhaps only alignment
	CMatrix m_leanMatrix; // 0x380 ok
	CVector m_vecAvgSurfaceNormal; // 0x3D0
	CVector m_vecAvgSurfaceRight; // 0x3E0
	tBikeHandlingData *pBikeHandling; // 0x3F0 ok
	AssocGroupId m_bikeAnimType; // 0x3F4 ok
	uint8 m_wheelStatus[2]; // 0x3F8 ok
	CColPoint m_aWheelColPoints[4]; // 0x400 ok
	float m_aSuspensionSpringRatio[4]; // 0x500 ok
	float m_aSuspensionSpringRatioPrev[4]; // 0x510 ok
	float m_aWheelTimer[4]; // 0x520 ok
	float m_bike_unused1; // 0x530
	int32 m_aWheelSkidmarkType[2]; // 0x534
	bool m_aWheelSkidmarkBloody[2]; // 0x53C
	bool m_aWheelSkidmarkUnk[2]; // 0x544
	float m_aWheelRotation[2]; // 0x54C ok
	float m_aWheelSpeed[2]; // 0x554 ok
	float m_aWheelPosition[2]; // 0x55C ok
	float m_aWheelBasePosition[2]; // 0x564 ok
	float m_aSuspensionSpringLength[4]; // 0x56C ok
	float m_aSuspensionLineLength[4]; // 0x57C ok
	float m_fHeightAboveRoad; // 0x58C ok
	float m_fTraction; // 0x590
	float m_fRearForkLength; // 0x594 ok
	float m_fFrontForkY; // 0x598 ok
	float m_fFrontForkZ; // 0x59C ok
	float m_fFrontForkSlope; // 0x5A0 ok
	float m_fWheelAngle; // 0x5A4
	float m_fLeanLRAngle; // 0x5A8 ok
	float m_fLeanLRAngle2; // 0x5AC
	float m_fLeanInput; // 0x5B0
	float m_fPedLeanAmountLR; // 0x5B4
	float m_fPedLeanAmountUD; // 0x5B8
	uint8 m_bike_unused2, unk_5BD[3]; // 0x5BC
	uint8 m_bombType : 3; // 0x5C0 ok, uint8: read with lbu/andi 0xff in cAudioManager::ProcessCarBombTick
	uint32 bUnk5C0_3 : 1;
	uint32 m_bike_flag01 : 1; // bit 4
	uint32 m_bike_flag02 : 1;
	uint32 bWaterTight : 1;
	uint32 bIsBeingPickedUp : 1;
	uint32 bIsStanding : 1; // bit 8 ok
	uint32 bExtraSpeed : 1; // leaning forward
	uint32 bIsOnFire : 1; // bit 10 ok
	uint32 bWheelieCam : 1;
	CEntity *m_pBombRigger; // 0x5C4
	uint16 m_doingBurnout; // 0x5C8
	float m_fTireTemperature; // 0x5CC
	float m_fBrakeDestabilization; // 0x5D0
	float m_fVelocityChangeForAudio; // 0x5D4
	float m_fFireBlowUpTimer; // 0x5D8
	CPhysical *m_aGroundPhysical[4]; // 0x5DC ok
	CVector m_aGroundOffset[4]; // 0x5F0 ok
	CEntity *m_pSetOnFireEntity; // 0x630
	int32 unk_634; // 0x634
	uint8 m_nWheelsOnGround; // 0x638
	uint8 m_nDriveWheelsOnGround; // 0x639
	uint8 m_nDriveWheelsOnGroundPrev; // 0x63A
	float m_fGasPedalAudio; // 0x63C
	tWheelState m_aWheelState[2]; // 0x640 ok

	CBike(int32 id, uint8 CreatedBy);
	virtual ~CBike() {}
	virtual void SetModelIndex(uint32 id);
	virtual void ProcessControl();
	virtual void Teleport(CVector pos);
	virtual void PreRender();
	virtual void Render();
	virtual int32 ProcessEntityCollision(CEntity *ent, CColPoint *colpoints);
	virtual void ProcessControlInputs(uint8 pad);
	virtual void GetComponentWorldPosition(int32 component, CVector &pos);
	virtual bool IsComponentPresent(int32 component);
	virtual void SetComponentRotation(int32 component, CVector rotation);
	virtual bool IsDoorReady(eDoors door) { return true; }
	virtual bool IsDoorFullyOpen(eDoors door) { return false; }
	virtual bool IsDoorClosed(eDoors door) { return false; }
	virtual bool IsDoorMissing(eDoors door) { return true; }
	virtual void RemoveRefsToVehicle(CEntity *ent);
	virtual void BlowUpCar(CEntity *culprit);
	virtual bool SetUpWheelColModel(CColModel *colModel);
	virtual void BurstTyre(uint8 wheel, bool applyForces);
	virtual bool IsRoomForPedToLeaveCar(uint32 component, CVector *doorOffset);
	virtual float GetHeightAboveRoad() { return m_fHeightAboveRoad; }
	virtual void PlayCarHorn();

	CPed *KnockOffRider(eWeaponType weapon, uint8 direction, CPed *ped, bool bGetBackOn);
	void SetRemoveAnimFlags(CPed *ped);
	void VehicleDamage(float impulse);
	void ProcessBuoyancy();
	void DoDriveByShootings();
	void AddDamagedVehicleParticles();
	int32 AddWheelDirtAndWater(CColPoint &colpoint, uint32 belowEffectSpeed);
	void PlayHornIfNecessary();
	void ResetSuspension();
	void SetupSuspensionLines();
	void CalculateLeanMatrix();
	CMatrix &GetLeanMatrix() { return m_leanMatrix; }
	void GetCorrectedWorldDoorPosition(CVector &pos, CVector p1, CVector p2);
	void Fix();
	void SetupModelNodes();
	void ReduceHornCounter();
};
enum eBoatNodes {
	BOAT_NONE,
	BOAT_MOVING,
	BOAT_WINDSCREEN,
	BOAT_RUDDER,
	BOAT_FLAP_LEFT,
	BOAT_FLAP_RIGHT,
	BOAT_REARFLAP_LEFT,
	BOAT_REARFLAP_RIGHT,
	NUM_BOAT_NODES
};
class CBoat : public CVehicle {
public: // size 0x590
	float m_fMovingRotation; // 0x350 ok
	float m_fMovingSpeed; // 0x354 ok
	int32 m_boat_unused1;
	RslNode *m_aBoatNodes[NUM_BOAT_NODES]; // 0x35C ok
	CDoor m_boom; // 0x380 ok
	tBoatHandlingData *pBoatHandling; // 0x3B0 ok
	uint32 bBoatInWater : 1; // 0x3B4
	uint32 bPropellerInWater : 1;
	bool m_bIsAnchored; // 0x3B8
	float m_fOrientation; // 0x3BC
	uint32 m_nPoliceShoutTimer; // 0x3C0
	int32 m_boat_unused2; // 0x3C4
	float m_fDamage; // 0x3C8
	CEntity *m_pSetOnFireEntity; // 0x3CC
	float m_skimmerThingTimer; // 0x3D0
	uint8 m_boat_unused3; // 0x3D4
	float m_fAccelerate; // 0x3D8 ok
	float m_fBrake; // 0x3DC ok
	float m_fSteeringLeftRight; // 0x3E0 ok
	uint8 m_nPadID; // 0x3E4 ok
	int32 m_boat_unused4;
	float m_fVolumeUnderWater; // 0x3EC ok
	CVector m_vecBuoyancePoint; // 0x3F0
	float m_fPrevVolumeUnderWater; // 0x400
	int16 m_nDeltaVolumeUnderWater; // 0x404
	uint16 m_nNumWakePoints; // 0x406 ok
	CVector2D m_avec2dWakePoints[32]; // 0x408 ok
	float m_afWakePointLifeTime[32]; // 0x508 ok

	static float MAX_WAKE_LENGTH, MIN_WAKE_INTERVAL, WAKE_LIFETIME;
	static CBoat *apNodeWakeGeneratingBoats[4];

	CBoat(int32 id, uint8 CreatedBy);
	virtual ~CBoat() {}
	virtual void SetModelIndex(uint32 id);
	virtual void ProcessControl();
	virtual void Teleport(CVector pos);
	virtual void PreRender();
	virtual void Render();
	virtual void ProcessControlInputs(uint8 pad);
	virtual void GetComponentWorldPosition(int32 component, CVector &pos);
	virtual bool IsComponentPresent(int32 component);
	virtual void BlowUpCar(CEntity *culprit);
	void RenderWaterOutPolys();
	void ApplyWaterResistance();
	void SetupModelNodes();
	void PruneWakeTrail();
	void AddWakePoint(CVector point);
	void DoDriveByShootings();
	static void FillBoatList();
};
CVehicle *FindPlayerVehicle();
const CVector &FindPlayerCentreOfWorld(int32 player);
CVector &FindPlayerSpeed();
float FindPlayerHeading();
bool IsVehiclePointerValid(CVehicle *vehicle);
bool IsVehiclePointerValid_NotInWorld(CVehicle *vehicle);
void DestroyVehicleAndDriverAndPassengers(CVehicle *vehicle);
inline uint8
GetCarDoorFlag(int32 carnode) // ok
{
	switch (carnode) {
	case CAR_DOOR_LF: return CAR_DOOR_FLAG_LF;
	case CAR_DOOR_LR: return CAR_DOOR_FLAG_LR;
	case CAR_DOOR_RF: return CAR_DOOR_FLAG_RF;
	case CAR_DOOR_RR: return CAR_DOOR_FLAG_RR;
	default: return CAR_DOOR_FLAG_UNKNOWN;
	}
}

// Bike.h / Vehicle.h of Vice City
inline uint8
GetBikeDoorFlag(int32 carnode) // ok (CPed::QuitEnteringCar)
{
	switch (carnode) {
	case CAR_DOOR_LF:
	case CAR_DOOR_RF: return CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
	case CAR_DOOR_LR:
	case CAR_DOOR_RR: return CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
	default: return CAR_DOOR_FLAG_UNKNOWN;
	}
}
inline uint8
GetBikeDoorFlagInclJumpInFromFront(int32 carnode) // ok (CPed::SetBeingDraggedFromCar)
{
	switch (carnode) {
	case CAR_DOOR_LF:
	case CAR_DOOR_RF:
	case CAR_WINDSCREEN: return CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
	case CAR_DOOR_LR:
	case CAR_DOOR_RR: return CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
	default: return CAR_DOOR_FLAG_UNKNOWN;
	}
}
inline uint8
GetEnterCarDoorFlag(int32 carnode, uint8 numMaxPassengers)
{
	switch (carnode) {
	case CAR_DOOR_RF: return CAR_DOOR_FLAG_RF;
	case CAR_DOOR_RR: return CAR_DOOR_FLAG_RR;
	case CAR_DOOR_LF: return numMaxPassengers != 0 ? CAR_DOOR_FLAG_LF : CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
	case CAR_DOOR_LR: return numMaxPassengers != 0 ? CAR_DOOR_FLAG_LR : CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
	default: return CAR_DOOR_FLAG_UNKNOWN;
	}
}
