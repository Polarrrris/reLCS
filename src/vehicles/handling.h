// Handling data: cHandlingDataMgr, tHandlingData, cTransmission. Offsets in comments; "ok" = proven by matching code
#pragma once
#include "vector.h"
class CVehicle;
enum tVehicleType { // only the borders are known; names after the Vice City list
	HANDLING_RCBANDIT = 39,
	HANDLING_BIKE = 65,
	HANDLING_LASTBIKE = 71,
	HANDLING_FIRSTBOAT = 72,
	HANDLING_LASTBOAT = 74,
	HANDLING_FIRSTFLYING = 75,
	HANDLING_LASTFLYING = 80,
	NUMHANDLINGS = 81,
	NUMBIKEHANDLINGS = HANDLING_LASTBIKE + 1 - HANDLING_BIKE,
	NUMBOATHANDLINGS = HANDLING_LASTBOAT + 1 - HANDLING_FIRSTBOAT,
	NUMFLYINGHANDLINGS = HANDLING_LASTFLYING + 1 - HANDLING_FIRSTFLYING
};
enum tField { // order of the cases in cHandlingDataMgr::ModifyHandlingValue
	FIELD_HANDLING_ID,
	FIELD_MASS,
	FIELD_COM_X,
	FIELD_COM_Y,
	FIELD_COM_Z,
	FIELD_TRACTION_MULTIPLIER,
	FIELD_TRACTION_LOSS,
	FIELD_TRACTION_BIAS,
	FIELD_DRIVE_TYPE,
	FIELD_ENGINE_TYPE,
	FIELD_ENGINE_ACCELERATION,
	FIELD_MAX_VELOCITY,
	FIELD_GEARS,
	FIELD_BRAKE_DECELERATION,
	FIELD_BRAKE_BIAS,
	FIELD_ABS,
	FIELD_SUSPENSION_FORCE,
	FIELD_SUSPENSION_DAMPING,
	FIELD_SUSPENSION_UPPER,
	FIELD_SUSPENSION_LOWER,
	FIELD_SEAT_OFFSET,
	FIELD_SUSPENSION_BIAS,
	FIELD_STEERING_LOCK,
	FIELD_COLLISION_DAMAGE,
	FIELD_PERCENT_SUBMERGED,
	FIELD_25,
	NUMFIELDS
};
enum { TRANSMISSION_FLAG_1 = 1, TRANSMISSION_FLAG_2 = 2 };
struct cGear {
	float fMaxVelocity, fShiftUpVelocity, fShiftDownVelocity;
};
class cTransmission {
public: // size 0x64
	cGear Gears[6];  // 0x00 ok
	int8 nDriveType; // 0x48 ok: '4', 'F', 'R'
	int8 nEngineType; // 0x49 ok: 'P', 'D', 'E'
	uint8 nNumberOfGears; // 0x4A ok
	uint8 Flags;  // 0x4B ok
	float fEngineAcceleration; // 0x4C ok
	float fEngineInertia; // 0x50 ok
	float fMaxVelocity; // 0x54 ok
	float fMaxCruiseVelocity; // 0x58 ok
	float fMaxReverseVelocity; // 0x5C ok
	float fCurVelocity; // 0x60 ok
	void InitGearRatios();
	float CalculateDriveAcceleration(const float &gasPedal, uint8 &currentGear, float &gearChangeCount,
		const float &velocity, float *acceleration1, float *acceleration2, uint8 nDriveWheels, uint8 cheat);
	void CalculateGearForSimpleCar(float speed, uint8 &currentGear);
	bool HasFrontWheelDrive() { return nDriveType != 'R'; }
	bool HasRearWheelDrive() { return nDriveType != 'F'; }
};
struct tHandlingData { // size 0xF0 ok
	float fMass;  // 0x00 ok
	float fTurnMass; // 0x04 ok
	float fTractionMultiplier; // 0x08 ok
	float fCollisionDamageMultiplier; // 0x0C ok
	int32 nIdentifier; // 0x10 ok
	float fInvMass;  // 0x14 ok
	float fDragMult; // 0x18 ok, name ours
	CVector CentreOfMass; // 0x20 ok
	uint8 nPercentSubmerged; // 0x30 ok
	float fBuoyancy; // 0x34 ok
	cTransmission Transmission; // 0x38 ok
	float fBrakeDeceleration; // 0x9C ok
	float fBrakeBias; // 0xA0 ok
	bool4 bABS;  // 0xA4 ok
	float fSteeringLock; // 0xA8 ok
	float fTractionLoss; // 0xAC ok
	float fTractionBias; // 0xB0 ok
	float unk_B4;
	float fSuspensionForceLevel; // 0xB8 ok
	float fSuspensionDampingLevel; // 0xBC ok
	float fSuspensionUpperLimit; // 0xC0 ok
	float fSuspensionLowerLimit; // 0xC4 ok
	float fSuspensionBias; // 0xC8 ok
	float fSuspensionAntidiveMultiplier; // 0xCC
	uint32 Flags;  // 0xD0
	float fSeatOffsetDistance; // 0xD4 ok
	uint32 nMonetaryValue; // 0xD8 ok (CGarage::Update: money for a crushed car)
	uint8 FrontLights, RearLights; // 0xDC ok
	uint8 unk_DE[0x12];
	float GetMass() const;
	float GetTractionMultiplier() const;
	float GetTurnMass() const;
	float GetCollisionDamageMultiplier() const;
	void SetMass(float mass) { fMass = mass; }
	void SetTractionMultiplier(float mult) { fTractionMultiplier = mult; }
	void SetCollisionDamageMultiplier(float mult) { fCollisionDamageMultiplier = mult; }
};
struct tBikeHandlingData { // size 0x44, one word more than in Vice City
	int32 nIdentifier; // 0x00
	float fLeanFwdCOM, fLeanFwdForce; // 0x04 ok
	float fLeanBakCOM, fLeanBackForce; // 0x0C ok
	float fMaxLean, fFullAnimLean, fDesLean; // 0x14 ok
	float fSpeedSteer, fSlipSteer; // 0x20 ok
	float fNoPlayerCOMz; // 0x28 ok
	float fWheelieAng, fStoppieAng, fWheelieSteer; // 0x2C ok
	float fWheelieStabMult, fStoppieStabMult; // 0x38 ok
	float unk_40;
};
struct tFlyingHandlingData { // size 0x70 ok
	int32 nIdentifier; // 0x00
	float fThrust;  // 0x04
	float fThrustFallOff; // 0x08
	float fYaw;  // 0x0C
	float fYawStab;  // 0x10
	float fSideSlip; // 0x14
	float fRoll;  // 0x18
	float fRollStab; // 0x1C
	float fPitch;  // 0x20
	float fPitchStab; // 0x24
	float fFormLift; // 0x28
	float fAttackLift; // 0x2C
	float fMoveRes;  // 0x30
	CVector vecTurnRes; // 0x40
	CVector vecSpeedRes; // 0x50
	float unk_60[4];
};
struct tBoatHandlingData { // size 0x60 ok
	int32 handlingId; // 0x00
	float fThrustY, fThrustZ, fThrustAppZ; // 0x04
	float fAqPlaneForce, fAqPlaneLimit, fAqPlaneOffset, fWaveAudioMult; // 0x10
	float fLook_L_R_BehindCamHeight; // 0x20 ok (CCam::GetBoatLook_L_R_HeightOffset)
	float unk_24[3];
	CVector vecMoveRes; // 0x30 ok
	CVector vecTurnRes; // 0x40
	float unk_50; // 0x50
};
class cHandlingDataMgr {
public:
	float unk_0;
	float fWheelFriction; // 0x04 ok
	float unk_8[3];
	tHandlingData HandlingData[NUMHANDLINGS]; // 0x20 ok
	tBikeHandlingData BikeHandlingData[NUMBIKEHANDLINGS]; // 0x4C10
	tFlyingHandlingData FlyingHandlingData[NUMFLYINGHANDLINGS]; // 0x4DF0 ok
	tBoatHandlingData BoatHandlingData[NUMBOATHANDLINGS]; // 0x5090 ok
	int8 m_currentHandling; // 0x51B0 ok, name ours
	int8 m_currentField; // 0x51B1 ok, name ours
	void ConvertDataToWorldUnits(tHandlingData *handling);
	void ConvertDataToGameUnits(tHandlingData *handling);
	tHandlingData *GetHandlingData(uint8 id) { return &HandlingData[id]; }
	tHandlingData *GetHandlingData(tVehicleType id)
	{
		return &HandlingData[id];
	} // HandlingMgr.cpp needs this one, the vehicle constructors the other
	bool HasRearWheelDrive(uint8 id) { return HandlingData[id].Transmission.nDriveType != 'F'; }
	bool HasFrontWheelDrive(uint8 id) { return HandlingData[id].Transmission.nDriveType != 'R'; }
	tBikeHandlingData *GetBikePointer(uint8 id) { return &BikeHandlingData[id - HANDLING_BIKE]; }
	tFlyingHandlingData *GetFlyingPointer(uint8 id);
	tBoatHandlingData *GetBoatPointer(uint8 id);
	void ModifyHandlingValue(
		CVehicle *vehicle, const tVehicleType &handlingId, const tField &field, const bool &increase);
};
extern cHandlingDataMgr *pmod_HandlingManager;
