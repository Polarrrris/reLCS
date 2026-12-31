// Vehicle.cpp: CVehicle. Functions in address order (0x3270B0 ... 0x32F134)
#include "world.h"
#include "timer.h"
#include "general.h"
#include "pools.h"
#include "stats.h"
#include "dmaudio.h"
#include "streaming.h"
#include "modelindices.h"
#include "carctrl.h"
#include "darkel.h"
#include "fire.h"
#include "radar.h"
#include "population.h"
#include "pad.h"
#include "particle.h"
#include "surface.h"
#include "modelinfo.h"
#include "handling.h"
#include "waterlevel.h"
#include "timecycle.h"
#include "radiostations.h"

#define GAME_SPEED_TO_CARAI_SPEED 60.0f
#define DAMAGE_FLEE_IN_CAR_PROBABILITY_VALUE 35000
#define DAMAGE_HEALTH_TO_CATCH_FIRE 250.0f
RslGeometry *RslGeometryForAllMaterials(
	RslGeometry *geometry, RslMaterial *(*callback)(RslMaterial *, void *), void *data);

float CVehicle::rcHeliHeightLimit = 60.0f;
bool CVehicle::bCheat5 = false;

static inline bool
IsTaxi(int32 model)
{
	return model == MI_TAXI || model == MI_CABBIE || model == MI_BORGNINE || model == (int32)MI_KAUFMAN;
}
static inline bool
IsLimo(int32 model)
{
	return model == MI_STRETCH || model == (int32)MI_LOVEFIST;
}
//! MAYBE: a helper of ours, whether the original had one is not known
static inline CPlayerInfo *
CurrentPlayerInfo()
{
	return &CWorld::Players[CWorld::PlayerInFocus];
}

CVehicle::CVehicle(uint8 CreatedBy)
	: m_fGasPedal(0.0f), m_fBrakePedal(0.0f), bIsReward(false), m_fWheelspinShake(0.0f), m_nCurrentGear(1),
	  m_fChangeGearTime(0.0f), unk_29C(0), unk_29E(0), unk_2A3(-1)
{
	int i;

	unk_348 = 0;
	m_fSteerInput = 0.0f;
	m_type = ENTITY_TYPE_VEHICLE;
	VehicleCreatedBy = CreatedBy;
	m_nRouteSeed = 0;
	bIsLocked = false;
	bIsLawEnforcer = false;
	bIsAmbulanceOnDuty = false;
	bIsFireTruckOnDuty = false;
	CCarCtrl::UpdateCarCount(this, false);
	m_fHealth = 1000.0f;
	bEngineOn = true;
	bFreebies = true;
	pDriver = nil;
	m_nNumPassengers = 0;
	m_nNumGettingIn = 0;
	m_nGettingInFlags = 0;
	m_nGettingOutFlags = 0;
	m_nNumMaxPassengers = 8;
	for (i = 0; i < m_nNumMaxPassengers; i++)
		pPassengers[i] = nil;
	unk_259 = -1;
	m_nBombTimer = 0;
	m_pBlowUpEntity = nil;
	m_nPacManPickupsCarried = 0;
	bComedyControls = false;
	bCraneMessageDone = false;
	bExtendedRange = false;
	bTakeLessDamage = false;
	bIsDamaged = false;
	bFadeOut = false;
	bIsBeingCarJacked = false;
	m_nTimeOfDeath = 0;
	m_pCarFire = nil;
	bHasBeenOwnedByPlayer = false;
	bCreateRoadBlockPeds = false;
	bCanBeDamaged = true;
	bUsingSpecialColModel = false;
	bOccupantsHaveBeenGenerated = false;
	bGunSwitchedOff = false;
	m_nGunFiringTime = 0;
	m_nTimeBlocked = 0;
	bLightsOn = false;
	bVehicleColProcessed = false;
	m_numPedsUseItAsCover = 0;
	bIsCarParkVehicle = false;
	bHasAlreadyBeenRecorded = false;
	m_bSirenOrAlarm = false;
	m_nCarHornTimer = 0;
	m_nCarHornPattern = 0;
	m_nCarHornDelay = 0;
	bPartOfConvoy = false;
	bHeliMinimumTilt = false;
	bAudioChangingGear = false;
	bIsDrowning = false;
	bTyresDontBurst = false;
	bCreatedAsPoliceVehicle = false;
	bRestingOnPhysical = false;
	bParking = false;
	bCanPark = CGeneral::GetRandomNumberInRange(0.0f, 1.0f) < 0.0f; //! @bug never true
	bIsVan = false;
	bIsBig = false;
	bIsBus = false;
	bLowVehicle = false;
	unk_26C = 0.0f;
	unk_2B0 = 0;
	unk_2B4 = 0;
	m_nSetPieceExtendedRangeTime = 0;
	m_nAlarmState = 0;
	m_bGarageTurnedLightsOff = 0;
	m_nDoorLock = CARLOCK_UNLOCKED;
	m_nLastWeaponDamage = -1;
	m_pLastDamageEntity = nil;
	m_fMapObjectHeightAhead = m_fMapObjectHeightBehind = 0.0f;
	m_audioEntityId = DMAudio.CreateEntity(AUDIOTYPE_PHYSICAL, this);
	if (m_audioEntityId >= 0)
		DMAudio.SetEntityStatus(m_audioEntityId, true);
	m_nRadioStation = CGeneral::GetRandomNumber() % NUM_RADIOS;
	switch (GetModelIndex()) {
	case MI_ANGEL:
	case MI_FREEWAY:
	case MI_AVENGER:
	case MI_HUNTER: m_nRadioStation = RADIO_LIPS_106; break;
	case MI_RCBANDIT:
	case MI_TOYZ:
	case MI_RCGOBLIN:
	case MI_RCRAIDER:
	case MI_CADDY:
	case MI_BAGGAGE:
	case MI_RCBARON: m_nRadioStation = RADIO_OFF; break;
	default: m_nRadioStation = CGeneral::GetRandomNumber() % NUM_RADIOS; break;
	}
	m_pCurGroundEntity = nil;
	m_bRainAudioCounter = 0;
	m_bRainSamplesCounter = 0;
	m_comedyControlState = 0;
	m_aCollPolys[0].valid = false;
	m_aCollPolys[1].valid = false;
	AutoPilot.m_nCarMission = MISSION_NONE;
	AutoPilot.m_nTempAction = TEMPACT_NONE;
	AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	AutoPilot.m_bStayInCurrentLevel = false;
	AutoPilot.m_bIgnorePathfinding = false;
	AutoPilot.m_nSwitchDistance = 20;
}

CVehicle::~CVehicle()
{
	m_nAlarmState = 0;
	if (m_audioEntityId >= 0) {
		DMAudio.DestroyEntity(m_audioEntityId);
		m_audioEntityId = -5;
	}
	CRadar::ClearBlipForEntity(BLIP_CAR, CPools::GetVehiclePool()->GetIndex(this));
	if (pDriver)
		pDriver->FlagToDestroyWhenNextProcessed();
	for (uint16 i = 0; i < m_nNumMaxPassengers; i++)
		if (pPassengers[i])
			pPassengers[i]->FlagToDestroyWhenNextProcessed();
	if (m_pCarFire)
		m_pCarFire->Extinguish();
	CCarCtrl::UpdateCarCount(this, true);
	if (bIsAmbulanceOnDuty) {
		CCarCtrl::NumAmbulancesOnDuty--;
		bIsAmbulanceOnDuty = false;
	}
	if (bIsFireTruckOnDuty) {
		CCarCtrl::NumFiretrucksOnDuty--;
		bIsFireTruckOnDuty = false;
	}
}

void *
CVehicle::operator new(size_t size)
{
	return CPools::GetVehiclePool()->New();
}

void
CVehicle::operator delete(void *p)
{
	CPools::GetVehiclePool()->Delete((CVehicle *)p);
}

int32
CVehicle::GetVehicleAppearance()
{
	switch (pHandling->Flags & (HANDLING_IS_BIKE | HANDLING_IS_HELI | HANDLING_IS_PLANE | HANDLING_IS_BOAT)) {
	case 0: return VEHICLE_APPEARANCE_CAR;
	case HANDLING_IS_BIKE: return VEHICLE_APPEARANCE_BIKE;
	case HANDLING_IS_HELI: return VEHICLE_APPEARANCE_HELI;
	case HANDLING_IS_PLANE: return VEHICLE_APPEARANCE_PLANE;
	case HANDLING_IS_BOAT: return VEHICLE_APPEARANCE_BOAT;
	}
	return VEHICLE_APPEARANCE_NONE;
}

void
CVehicle::SetModelIndex(uint32 id)
{
	CEntity::SetModelIndex(id);
	m_aExtras[0] = CVehicleModelInfo::mspInfo->m_compsUsed[0];
	m_aExtras[1] = CVehicleModelInfo::mspInfo->m_compsUsed[1];
	m_nNumMaxPassengers = CVehicleModelInfo::GetMaximumNumberOfPassengersFromNumberOfDoors(id);
}

bool
CVehicle::CanBeDeleted()
{
	if (m_nNumGettingIn)
		return false;
	if (m_nGettingOutFlags)
		return false;

	if (pDriver) {
		if (pDriver->CharCreatedBy == MISSION_CHAR)
			return false;
		if (pDriver->GetPedState() != PED_DRIVING && pDriver->GetPedState() != PED_DEAD)
			return false;
	}

	for (uint16 i = 0; i < 8; i++) {
		if (pPassengers[i]) {
			if (pPassengers[i]->CharCreatedBy == MISSION_CHAR ||
				(pPassengers[i]->GetPedState() != PED_DRIVING && pPassengers[i]->GetPedState() != PED_DEAD))
				return false;
		}
		// and once more
		if (pPassengers[i] && pPassengers[i]->GetPedState() != PED_DRIVING && pPassengers[i]->GetPedState() != PED_DEAD)
			return false;
	}

	switch (VehicleCreatedBy) {
	case RANDOM_VEHICLE: return true;
	case MISSION_VEHICLE: return false;
	case PARKED_VEHICLE: return true;
	case PERMANENT_VEHICLE: return false;
	case 0: break;
	}
	return true;
}

float
CVehicle::ProcessWheelRotation(tWheelState state, const CVector &fwd, const CVector &speed, float radius)
{
	float angularVelocity;
	switch (state) {
	case WHEEL_STATE_SPINNING: angularVelocity = -1.1f; break;
	case WHEEL_STATE_FIXED: angularVelocity = 0.0f; break;
	default: angularVelocity = -DotProduct(speed, fwd) / radius; break;
	}
	return angularVelocity * CTimer::GetTimeStep();
}

// name ours; like CVector::Normalise, with the length already known
//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
NormaliseWithLength(CVector &v, float length)
{
	if (length <= 0.0f)
		v.x = 1.0f;
	else
		v = 1.0f / length * v;
}

float fBurstTyreMod = 0.13f;
float fBurstSpeedMax = 0.2f;
float fWheelSpinLimit = 0.3f; // name ours
float fWheelSpinPedalLoss = 0.2f; // name ours

void
CVehicle::ProcessWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed, CVector &wheelContactPoint,
	int32 wheelsOnGround, float thrust, float brake, float adhesion, int8 wheelId, float *wheelSpeed,
	tWheelState *wheelState, uint16 wheelStatus)
{
	static bool bBraking;
	static bool bDriving;
	static bool bAlreadySkidding = false; // never reset
	float contactSpeedFwd = DotProduct(wheelContactSpeed, wheelFwd);
	float fwd = 0.0f;
	float right = 0.0f;

	bBraking = brake != 0.0f;
	if (bBraking)
		bDriving = false;
	else
		bDriving = thrust != 0.0f;

	adhesion *= CTimer::GetTimeStep();
	if (*wheelState != WHEEL_STATE_NORMAL) {
		bAlreadySkidding = true;
		adhesion *= pHandling->fTractionLoss;
		if (*wheelState == WHEEL_STATE_SPINNING &&
			(GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PLAYER_REMOTE))
			adhesion *= 1.0f - Abs(m_fGasPedal) * fWheelSpinPedalLoss;
	}
	*wheelState = WHEEL_STATE_NORMAL;

	float contactSpeedRight = DotProduct(wheelContactSpeed, wheelRight);
	if (contactSpeedRight != 0.0f) {
		right = -contactSpeedRight / wheelsOnGround;
		if (wheelStatus == WHEEL_STATUS_BURST) {
			float fwdspeed = MinF(fBurstSpeedMax, contactSpeedFwd);
			float mod = fBurstTyreMod;
			right += fwdspeed * CGeneral::GetRandomNumberInRange(-mod, mod);
		}
	}

	if (bDriving) {
		fwd = thrust;
		if (right > 0.0f) {
			if (right > adhesion)
				right = adhesion;
		} else {
			if (right < -adhesion)
				right = -adhesion;
		}
	} else if (contactSpeedFwd != 0.0f) {
		fwd = -contactSpeedFwd / wheelsOnGround;
		if (!bBraking && Abs(m_fGasPedal) < 0.01f) {
			if (m_vehType == VEHICLE_TYPE_BIKE)
				brake = 0.6f * pmod_HandlingManager->fWheelFriction / (pHandling->GetMass() + 200.0f);
			else if (m_vehType == VEHICLE_TYPE_PLANE)
				brake = 0.0f;
			else if (pHandling->GetMass() < 500.0f)
				brake = 0.1f * pmod_HandlingManager->fWheelFriction / pHandling->GetMass();
			else if (GetModelIndex() == MI_RCBANDIT)
				brake = 0.2f * pmod_HandlingManager->fWheelFriction / pHandling->GetMass();
			else
				brake = pmod_HandlingManager->fWheelFriction / pHandling->GetMass();
		}
		if (brake <= adhesion) {
			if (fwd > 0.0f) {
				if (fwd > brake)
					fwd = brake;
			} else {
				if (fwd < -brake)
					fwd = -brake;
			}
		} else if (Abs(contactSpeedFwd) > 0.005f)
			*wheelState = WHEEL_STATE_FIXED;
	}

	float speedSq = fwd * fwd + right * right;
	if (adhesion * adhesion < speedSq) {
		if (*wheelState != WHEEL_STATE_FIXED) {
			float limit = fWheelSpinLimit;
			if (contactSpeedFwd > 0.15f && (wheelId == CARWHEEL_FRONT_LEFT || wheelId == CARWHEEL_FRONT_RIGHT))
				limit *= 2.0f;
			if (bDriving && Abs(fwd) > limit * adhesion)
				*wheelState = WHEEL_STATE_SPINNING;
			else
				*wheelState = WHEEL_STATE_SKIDDING;
		}
		float tractionLoss = pHandling->fTractionLoss;
		if (bAlreadySkidding)
			tractionLoss = 1.0f;
		else if (*wheelState == WHEEL_STATE_SPINNING &&
			(GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PLAYER_REMOTE))
			tractionLoss *= 1.0f - Abs(m_fGasPedal) * fWheelSpinPedalLoss;
		float l = adhesion / Sqrt(speedSq) * tractionLoss;
		fwd *= l;
		right *= l;
	}

	if (fwd != 0.0f || right != 0.0f) {
		CVector totalSpeed = right * wheelRight + fwd * wheelFwd;
		CVector turnForce = totalSpeed;
		bool separateTurnForce = false;
		if (pHandling->fSuspensionAntidiveMultiplier > 0.0f) {
			if (bBraking) {
				separateTurnForce = true;
				turnForce -= pHandling->fSuspensionAntidiveMultiplier * wheelFwd * fwd;
			} else if (bDriving) {
				separateTurnForce = true;
				turnForce -= 0.5f * pHandling->fSuspensionAntidiveMultiplier * wheelFwd * fwd;
			}
		}
		CVector direction = totalSpeed;
		CVector turnDirection = turnForce;
		float turnSpeed = totalSpeed.Magnitude();
		float speed = turnSpeed;
		if (separateTurnForce)
			turnSpeed = turnForce.Magnitude();
		NormaliseWithLength(direction, speed);
		if (!separateTurnForce)
			turnDirection = direction;
		else
			NormaliseWithLength(turnDirection, turnSpeed);

		float mass = m_fMass;
		CVector com = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
		float turnMass = GetMassAt(wheelContactPoint, turnDirection, com);
		float impulse = speed * mass;
		float turnImpulse = turnSpeed * turnMass;
		CVector vImpulse = impulse * direction;
		CVector vTurnImpulse = turnImpulse * turnDirection;
		ApplyMoveForce(vImpulse);
		ApplyTurnForce(vTurnImpulse, wheelContactPoint);
	}
}

float fBurstBikeTyreMod = 0.05f;
float fBurstBikeSpeedMax = 0.08f;
float fTweakBikeWheelTurnForce = 2.0f;

void
CVehicle::ProcessBikeWheel(CVector &wheelFwd, CVector &wheelRight, CVector &wheelContactSpeed,
	CVector &wheelContactPoint, int32 wheelsOnGround, float thrust, float brake, float adhesion, float destabTraction,
	int8 wheelId, float *wheelSpeed, tWheelState *wheelState, eBikeWheelSpecial special, uint16 wheelStatus)
{
	static bool bBraking;
	static bool bDriving;
	static bool bReversing;
	static bool bAlreadySkidding = false; // never reset
	float contactSpeedFwd = DotProduct(wheelContactSpeed, wheelFwd);
	float fwd = 0.0f;
	float right = 0.0f;

	bBraking = brake != 0.0f;
	if (bBraking) {
		bDriving = false;
		bReversing = false;
	} else {
		bDriving = thrust != 0.0f;
		bReversing = thrust < 0.0f;
	}

	float contactSpeedRight;
	if (*wheelState != WHEEL_STATE_NORMAL)
		bAlreadySkidding = true;
	*wheelState = WHEEL_STATE_NORMAL;
	adhesion *= CTimer::GetTimeStep();
	if (bAlreadySkidding)
		adhesion *= pHandling->fTractionLoss;

	if (special == BIKE_WHEELSPEC_2 || special == BIKE_WHEELSPEC_3)
		contactSpeedRight = 0.0f;
	else
		contactSpeedRight = DotProduct(wheelContactSpeed, wheelRight);
	if (contactSpeedRight != 0.0f) {
		right = -contactSpeedRight / wheelsOnGround;
		if (wheelStatus == WHEEL_STATUS_BURST) {
			float fwdspeed = MinF(fBurstBikeSpeedMax, contactSpeedFwd);
			float mod = fBurstBikeTyreMod;
			right += fwdspeed * CGeneral::GetRandomNumberInRange(-mod, mod);
		}
	}

	if (bDriving) {
		fwd = thrust;
		if (right > 0.0f) {
			if (right > adhesion)
				right = adhesion;
		} else {
			if (right < -adhesion)
				right = -adhesion;
		}
	} else if (contactSpeedFwd != 0.0f) {
		fwd = -contactSpeedFwd / wheelsOnGround;
		if (!bBraking && Abs(m_fGasPedal) < 0.01f) {
			if (m_vehType == VEHICLE_TYPE_BIKE)
				brake = 0.6f * pmod_HandlingManager->fWheelFriction / (pHandling->GetMass() + 200.0f);
			else if (pHandling->GetMass() < 500.0f)
				brake = 0.2f * pmod_HandlingManager->fWheelFriction / pHandling->GetMass();
			else if (GetModelIndex() == MI_RCBANDIT)
				brake = 0.2f * pmod_HandlingManager->fWheelFriction / pHandling->GetMass();
			else
				brake = pmod_HandlingManager->fWheelFriction / pHandling->GetMass();
		}
		if (brake <= adhesion) {
			if (fwd > 0.0f) {
				if (fwd > brake)
					fwd = brake;
			} else {
				if (fwd < -brake)
					fwd = -brake;
			}
		} else if (Abs(contactSpeedFwd) > 0.005f)
			*wheelState = WHEEL_STATE_FIXED;
	}

	float speedSq = fwd * fwd + right * right;
	if (adhesion * adhesion < speedSq) {
		if (*wheelState != WHEEL_STATE_FIXED) {
			if (bDriving && contactSpeedFwd < 0.2f)
				*wheelState = WHEEL_STATE_SPINNING;
			else
				*wheelState = WHEEL_STATE_SKIDDING;
		}
		float tractionLoss = pHandling->fTractionLoss;
		if (bAlreadySkidding)
			tractionLoss = 1.0f;
		float l = adhesion / Sqrt(speedSq) * tractionLoss;
		fwd *= l;
		right *= l;
		if (destabTraction < 1.0f)
			right *= destabTraction;
	} else if (destabTraction < 1.0f) {
		if (!bAlreadySkidding)
			destabTraction *= pHandling->fTractionLoss;
		if (adhesion * adhesion * destabTraction * destabTraction < speedSq)
			right *= destabTraction * adhesion / Sqrt(speedSq);
	}

	if (fwd != 0.0f || right != 0.0f) {
		CVector totalSpeed = right * wheelRight + fwd * wheelFwd;
		CVector direction = totalSpeed;
		direction.Normalise();
		float speed = totalSpeed.Magnitude();
		float mass = m_fMass;
		float turnMass = GetMassAt(wheelContactPoint, direction);
		float impulse = speed * mass;
		float turnImpulse = speed * turnMass;
		CVector vImpulse = impulse * direction;
		CVector vTurnImpulse = turnImpulse * direction;
		ApplyMoveForce(vImpulse);

		float turnRight = DotProduct(vTurnImpulse, GetRight());
		float contactRight = DotProduct(wheelContactPoint, GetRight());
		float contactFwd = DotProduct(wheelContactPoint, GetForward());
		if (wheelId != BIKEWHEEL_REAR || !bBraking && !bReversing)
			ApplyTurnForce(fTweakBikeWheelTurnForce * (vTurnImpulse - turnRight * GetRight()),
				wheelContactPoint - contactRight * GetRight());
		ApplyTurnForce(turnRight * GetRight(), contactFwd * GetForward());
	}
}

int32
CVehicle::FindTyreNearestPoint(float x, float y)
{
	CVector pos(x - GetPosition().x, y - GetPosition().y, 0.0f);
	float fwd = DotProduct(pos, GetForward());
	float right = DotProduct(pos, GetRight());
	int32 piece = CAR_PIECE_WHEEL_LF;

	if (m_vehType == VEHICLE_TYPE_BIKE) {
		if (fwd > 0.0f)
			piece = CAR_PIECE_WHEEL_LF;
		else
			piece = CAR_PIECE_WHEEL_LR;
	} else if (fwd > 0.0f) {
		if (right > 0.0f)
			piece = CAR_PIECE_WHEEL_RF;
	} else {
		if (right > 0.0f)
			piece = CAR_PIECE_WHEEL_RR;
		else
			piece = CAR_PIECE_WHEEL_LR;
	}
	return piece - CAR_PIECE_WHEEL_LF;
}

void
CVehicle::InflictDamage(CEntity *damagedBy, eWeaponType weaponType, float damage, CVector pos)
{
	if (!bCanBeDamaged)
		return;
	if (GetStatus() == STATUS_PLAYER && CStats::GetPercentageProgress() >= 100.0f)
		damage *= 0.5f;
	if (GetStatus() != STATUS_PLAYER && bOnlyDamagedByPlayer && damagedBy != FindPlayerPed() &&
		damagedBy != FindPlayerVehicle())
		return;

	if (damage > 10.0f && (damagedBy == FindPlayerPed() || damagedBy == FindPlayerVehicle())) {
		CurrentPlayerInfo()->m_nHavocLevel += 2;
		CurrentPlayerInfo()->m_fMediaAttention += 1.0f;
		CStats::PropertyDestroyed += 5 + CGeneral::GetRandomNumber() % 20;
	}

	bool bFrightensDriver = false;
	switch (weaponType) {
	case WEAPONTYPE_UNARMED:
	case WEAPONTYPE_BRASSKNUCKLE:
	case WEAPONTYPE_SCREWDRIVER:
	case WEAPONTYPE_GOLFCLUB:
	case WEAPONTYPE_NIGHTSTICK:
	case WEAPONTYPE_KNIFE:
	case WEAPONTYPE_BASEBALLBAT:
	case WEAPONTYPE_HAMMER:
	case WEAPONTYPE_CLEAVER:
	case WEAPONTYPE_MACHETE:
	case WEAPONTYPE_KATANA:
	case WEAPONTYPE_CHAINSAW:
		if (bMeleeProof)
			return;
		break;
	case WEAPONTYPE_COLT45:
	case WEAPONTYPE_PYTHON:
	case WEAPONTYPE_SHOTGUN:
	case WEAPONTYPE_SPAS12_SHOTGUN:
	case WEAPONTYPE_STUBBY_SHOTGUN:
	case WEAPONTYPE_TEC9:
	case WEAPONTYPE_UZI:
	case WEAPONTYPE_SILENCED_INGRAM:
	case WEAPONTYPE_MP5:
	case WEAPONTYPE_M4:
	case WEAPONTYPE_RUGER:
	case WEAPONTYPE_SNIPERRIFLE:
	case WEAPONTYPE_LASERSCOPE:
	case WEAPONTYPE_M60:
	case WEAPONTYPE_MINIGUN:
	case WEAPONTYPE_HELICANNON:
	case WEAPONTYPE_UZI_DRIVEBY:
		if (bBulletProof)
			return;
		bFrightensDriver = true;
		break;
	case WEAPONTYPE_FLAMETHROWER:
		if (bFireProof)
			return;
		break;
	case WEAPONTYPE_GRENADE:
	case WEAPONTYPE_MOLOTOV:
	case WEAPONTYPE_ROCKET:
	case WEAPONTYPE_EXPLOSION:
		if (GetExplosionProof())
			return;
		bFrightensDriver = true;
		break;
	case WEAPONTYPE_RAMMEDBYCAR:
		if (bCollisionProof)
			return;
		break;
	default: break;
	}

	if (bFrightensDriver && GetStatus() == STATUS_PLAYER && m_fHealth < DAMAGE_HEALTH_TO_CATCH_FIRE)
		return;

	// Pop tires
	if (damagedBy && damagedBy->IsPed() && (IsCar() || m_vehType == VEHICLE_TYPE_BIKE)) {
		int32 accuracy = 0;
		switch (weaponType) {
		case WEAPONTYPE_COLT45: accuracy = 10; break;
		case WEAPONTYPE_TEC9:
		case WEAPONTYPE_UZI:
		case WEAPONTYPE_SILENCED_INGRAM:
		case WEAPONTYPE_MP5:
		case WEAPONTYPE_UZI_DRIVEBY: accuracy = 15; break;
		case WEAPONTYPE_SHOTGUN:
		case WEAPONTYPE_STUBBY_SHOTGUN:
		case WEAPONTYPE_M60:
		case WEAPONTYPE_HELICANNON: accuracy = 25; break;
		case WEAPONTYPE_PYTHON: accuracy = 64; break;
		case WEAPONTYPE_M4:
		case WEAPONTYPE_RUGER:
			if (!((CPed *)damagedBy)->IsPlayer())
				accuracy = 15;
			break;
		default: break;
		}

		int32 range = FindPlayerPed() == damagedBy ? 127 : 255;
		if (accuracy != 0 && !bTyresDontBurst && (CGeneral::GetRandomNumber() & range) < accuracy) {
			if (m_vehType == VEHICLE_TYPE_BIKE)
				BurstTyre(FindTyreNearestPoint(pos.x, pos.y) + CAR_PIECE_WHEEL_LF, false);
			else
				BurstTyre(FindTyreNearestPoint(pos.x, pos.y) + CAR_PIECE_WHEEL_LF, false);
		}
	}

	if (m_fHealth > 0.0f) {
		if (VehicleCreatedBy == RANDOM_VEHICLE && pDriver &&
			(GetStatus() == STATUS_SIMPLE || GetStatus() == STATUS_PHYSICS) &&
			AutoPilot.m_nCarMission == MISSION_CRUISE) {
			if (m_randomSeed < DAMAGE_FLEE_IN_CAR_PROBABILITY_VALUE) {
				CCarCtrl::SwitchVehicleToRealPhysics(this);
				AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
				AutoPilot.m_nCruiseSpeed = GAME_SPEED_TO_CARAI_SPEED * pHandling->Transmission.fMaxCruiseVelocity;
				SetStatus(STATUS_PHYSICS);
			}
		}
		m_nLastWeaponDamage = weaponType;
		m_pLastDamageEntity = damagedBy;
		float oldHealth = m_fHealth;
		if (m_fHealth > damage) {
			m_fHealth -= damage;
			OccupantsReactToDamage(damagedBy);
			if (oldHealth >= DAMAGE_HEALTH_TO_CATCH_FIRE && m_fHealth < DAMAGE_HEALTH_TO_CATCH_FIRE) {
				if (IsCar()) {
					CAutomobile *automobile = (CAutomobile *)this;
					automobile->Damage.SetEngineStatus(ENGINE_STATUS_ON_FIRE);
					automobile->m_pSetOnFireEntity = damagedBy;
					if (damagedBy)
						damagedBy->RegisterReference((CEntity **)&automobile->m_pSetOnFireEntity);
				}
			}
		} else {
			m_fHealth = 0.0f;
			if (weaponType == WEAPONTYPE_EXPLOSION) {
				// between 1000 and 3047
				m_nBombTimer = 1000 + (CGeneral::GetRandomNumber() & 0x7FF);
				m_pBlowUpEntity = damagedBy;
				if (damagedBy)
					damagedBy->RegisterReference((CEntity **)&m_pBlowUpEntity);
			} else
				BlowUpCar(damagedBy);
		}
	}
}

void
CVehicle::ProcessDelayedExplosion()
{
	if (m_nBombTimer == 0)
		return;

	uint16 prev = m_nBombTimer;
	uint32 tick = CTimer::GetTimeStep() * (1000.0f / 60.0f);
	if (tick >= m_nBombTimer)
		m_nBombTimer = 0;
	else
		m_nBombTimer -= tick;

	if (m_vehType == VEHICLE_TYPE_CAR && ((CAutomobile *)this)->m_bombType == CARBOMB_TIMEDACTIVE &&
		(m_nBombTimer >> 9 << 9) != (prev >> 9 << 9))
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_BOMB_TICK, 0.0f);

	if (m_nBombTimer == 0)
		BlowUpCar(m_pBlowUpEntity);
}

bool
CVehicle::AddPassenger(CPed *passenger)
{
	if (m_vehType == VEHICLE_TYPE_BIKE)
		ApplyTurnForce(-0.02f * passenger->m_fMass * GetUp(), -0.1f * GetForward());
	else
		ApplyTurnForce(0.0f, 0.0f, -0.2f * passenger->m_fMass, passenger->GetPosition().x - GetPosition().x,
			passenger->GetPosition().y - GetPosition().y, 0.0f);

	for (int i = 0; i < m_nNumMaxPassengers; i++)
		if (pPassengers[i] == nil) {
			pPassengers[i] = passenger;
			m_nNumPassengers++;
			return true;
		}
	return false;
}

bool
CVehicle::AddPassenger(CPed *passenger, uint8 n)
{
	if (bIsBus)
		return AddPassenger(passenger);

	if (m_vehType == VEHICLE_TYPE_BIKE)
		ApplyTurnForce(-0.02f * passenger->m_fMass * GetUp(), -0.1f * GetForward());
	else
		ApplyTurnForce(0.0f, 0.0f, -0.2f * passenger->m_fMass, passenger->GetPosition().x - GetPosition().x,
			passenger->GetPosition().y - GetPosition().y, 0.0f);

	if (n < m_nNumMaxPassengers && pPassengers[n] == nil) {
		pPassengers[n] = passenger;
		m_nNumPassengers++;
		return true;
	}
	return false;
}

void
CVehicle::RemovePassenger(CPed *p)
{
	if (m_vehType == VEHICLE_TYPE_TRAIN) {
		for (int i = 0; i < 8; i++)
			if (pPassengers[i] == p) {
				pPassengers[i] = nil;
				m_nNumPassengers--;
				return;
			}
	} else {
		for (int i = 0; i < m_nNumMaxPassengers; i++)
			if (pPassengers[i] == p) {
				pPassengers[i] = nil;
				m_nNumPassengers--;
				return;
			}
	}
}

void
CVehicle::SetDriver(CPed *driver)
{
	pDriver = driver;
	bUnk258_0 = false;
	bCraneMessageDone = false;
	pDriver->RegisterReference((CEntity **)&pDriver);

	if (bFreebies && driver == FindPlayerPed()) {
		bFreebies = false;
		switch (GetModelIndex()) {
		case MI_POLICE:
			CStreaming::RequestModel(MI_SHOTGUN, 1);
			bFreebies = true;
			break;
		case MI_TAXI:
		case MI_CABBIE:
		case MI_BORGNINE: CurrentPlayerInfo()->m_nMoney += 12; break;
		case MI_AMBULAN:
			FindPlayerPed()->m_fHealth =
				(uint8)MinF(FindPlayerPed()->m_fHealth + 20.0f, CWorld::Players[0].m_nMaxHealth);
			break;
		case MI_ENFORCER: driver->m_fArmour = (uint8)MaxF(driver->m_fArmour, CWorld::Players[0].m_nMaxArmour); break;
		case MI_CADDY:
			if (!driver->IsPlayer() || ((CPlayerPed *)driver)->DoesPlayerWantNewWeapon(WEAPONTYPE_GOLFCLUB, true))
				CStreaming::RequestModel(MI_GOLFCLUB, 1);
			break;
		}
	}

	if (m_vehType == VEHICLE_TYPE_BIKE)
		ApplyMoveForce(-0.02f * driver->m_fMass * GetUp());
	else
		ApplyTurnForce(0.0f, 0.0f, -0.02f * driver->m_fMass, driver->GetPosition().x - GetPosition().x,
			driver->GetPosition().y - GetPosition().y, 0.0f);
}

void
CVehicle::RemoveDriver()
{
	unk_259 = -1;
	SetStatus(STATUS_ABANDONED);
	if (pDriver == FindPlayerPed()) {
		if (GetModelIndex() == MI_POLICE && CStreaming::HasModelLoaded(MI_SHOTGUN)) {
			if (bFreebies) {
				if (((CPlayerPed *)pDriver)->DoesPlayerWantNewWeapon(WEAPONTYPE_SHOTGUN, true))
					pDriver->GiveWeapon(WEAPONTYPE_SHOTGUN, 5, true);
				else
					pDriver->GrantAmmo(WEAPONTYPE_SHOTGUN, 5);
				bFreebies = false;
			}
			CStreaming::SetModelIsDeletable(MI_SHOTGUN);
		} else if (GetModelIndex() == MI_CADDY && CStreaming::HasModelLoaded(MI_GOLFCLUB)) {
			if (((CPlayerPed *)pDriver)->DoesPlayerWantNewWeapon(WEAPONTYPE_GOLFCLUB, true))
				pDriver->GiveWeapon(WEAPONTYPE_GOLFCLUB, 1, true);
			CStreaming::SetModelIsDeletable(MI_GOLFCLUB);
		}
	}
	pDriver = nil;
}

CPed *
CVehicle::SetUpDriver()
{
	if (pDriver)
		return pDriver;
	if (VehicleCreatedBy != RANDOM_VEHICLE)
		return nil;

	pDriver = CPopulation::AddPedInCar(this, true);
	pDriver->m_pMyVehicle = this;
	RegisterReference((CEntity **)&pDriver->m_pMyVehicle);
	pDriver->bInVehicle = true;
	pDriver->SetPedState(PED_DRIVING);
	if (bIsBus)
		pDriver->bRenderPedInCar = false;
	return pDriver;
}

CPed *
CVehicle::SetupPassenger(int32 n)
{
	if (pPassengers[n])
		return pPassengers[n];

	bool isTaxi = ::IsTaxi(GetModelIndex());
	bool isLimo = IsLimo(GetModelIndex());
	if ((isTaxi || isLimo) && n == 0)
		pPassengers[0] = nil;
	else {
		CPed *ped = CPopulation::AddPedInCar(this, false);
		int16 model = ped->GetModelIndex();
		pPassengers[n] = ped;
		ped->m_pMyVehicle = this;
		pPassengers[n]->m_pMyVehicle->RegisterReference((CEntity **)&pPassengers[n]->m_pMyVehicle);
		ped->bInVehicle = true;
		ped->SetPedState(PED_DRIVING);
		if (ped->GetPedType() == PEDTYPE_CIVMALE || ped->GetPedType() == PEDTYPE_CIVFEMALE) {
			// no two passengers of the same model
			if (pDriver && pDriver->GetModelIndex() == model) {
				pPassengers[n] = nil;
				CPopulation::RemovePed(ped);
			} else
				for (int i = 0; i < n; i++)
					if (pPassengers[i] && pPassengers[n] &&
						(pPassengers[i]->GetPedType() == PEDTYPE_CIVMALE ||
							pPassengers[i]->GetPedType() == PEDTYPE_CIVFEMALE) &&
						pPassengers[i]->GetModelIndex() == model) {
						pPassengers[n] = nil;
						CPopulation::RemovePed(ped);
					}
		}
	}

	if (bIsBus && pPassengers[n])
		pPassengers[n]->bRenderPedInCar = false;
	m_nNumPassengers++;
	return pPassengers[n];
}

bool
CVehicle::IsPassenger(CPed *ped)
{
	if (ped == nil)
		return false;
	for (int i = 0; i < 8; i++)
		if (pPassengers[i] == ped)
			return true;
	return false;
}

bool
CVehicle::IsPassenger(int32 model) // 0x32A160
{
	for (int32 i = 0; i < 8; i++)
		if (pPassengers[i] && pPassengers[i]->GetModelIndex() == model)
			return true;
	return false;
}

bool
CVehicle::IsDriver(CPed *ped)
{
	if (ped == nil)
		return false;
	return ped == pDriver;
}

bool
CVehicle::IsDriver(int32 model)
{
	if (pDriver && pDriver->GetModelIndex() == model)
		return true;
	return false;
}

void
CVehicle::KillPedsInVehicle(CEntity *culprit)
{
	if (pDriver) {
		CDarkel::RegisterKillByPlayer(pDriver, WEAPONTYPE_EXPLOSION, false);
		if (pDriver) {
			if (pDriver->GetPedState() == PED_DRIVING) {
				pDriver->SetDead();
				if (!pDriver->IsPlayer())
					pDriver->FlagToDestroyWhenNextProcessed();
			} else
				pDriver->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f);
		}
	}
	for (int i = 0; i < m_nNumMaxPassengers; i++)
		if (pPassengers[i]) {
			CDarkel::RegisterKillByPlayer(pPassengers[i], WEAPONTYPE_EXPLOSION, false);
			if (pPassengers[i]->GetPedState() == PED_DRIVING) {
				pPassengers[i]->SetDead();
				if (!pPassengers[i]->IsPlayer())
					pPassengers[i]->FlagToDestroyWhenNextProcessed();
			} else
				pPassengers[i]->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f);
		}
}

bool
CVehicle::AreThereAnyPassengers()
{
	for (int i = 0; i < m_nNumMaxPassengers; i++)
		if (pPassengers[i])
			return true;
	return false;
}

bool
CVehicle::UsesSiren()
{
	switch (GetModelIndex()) {
	case MI_FIRETRUCK:
	case MI_AMBULAN:
	case MI_FBICAR:
	case MI_MRWHOOP:
	case MI_POLICE:
	case MI_ENFORCER:
	case MI_PREDATOR:
	case MI_FBIRANCH:
	case MI_VICECHEE: return true;
	}
	return false;
}

bool
CVehicle::PedsShouldScreamOnDisembarking()
{
	switch (GetModelIndex()) {
	case MI_AMBULAN:
	case MI_TAXI:
	case MI_CABBIE: return false;
	}
	return true;
}

bool
CVehicle::IsUpsideDown()
{
	CVector up = GetUp();
	if (up.z <= -0.9f)
		return true;
	return false;
}

bool
CVehicle::IsOnItsSide()
{
	//! GUESS: unused, inferred from the size of the frame
	CVector up;
	CVector right = GetRight();
	if (right.z >= 0.8f || right.z <= -0.8f)
		return true;
	return false;
}

bool
CVehicle::CanPedOpenLocks(const CPed *ped)
{
	if (m_nDoorLock == CARLOCK_LOCKED || m_nDoorLock == CARLOCK_LOCKED_INITIALLY ||
		m_nDoorLock == CARLOCK_LOCKED_PLAYER_INSIDE || m_nDoorLock == CARLOCK_LOCKED_BUT_CAN_BE_DAMAGED)
		return false;
	return true;
}

bool
CVehicle::CanDoorsBeDamaged()
{
	if (m_nDoorLock == CARLOCK_NOT_USED || m_nDoorLock == CARLOCK_UNLOCKED ||
		m_nDoorLock == CARLOCK_LOCKED_BUT_CAN_BE_DAMAGED)
		return true;
	return false;
}

bool
CVehicle::CanPedEnterCar()
{
	CVector up = GetUp();
	// can't enter when car is on side
	if (m_vehType != VEHICLE_TYPE_BIKE && up.z <= 0.1f && up.z >= -0.1f)
		return false;
	// also when car is moving too fast
	if (m_vecMoveSpeed.MagnitudeSqr() > SQR(0.2f))
		return false;
	if (m_vecTurnSpeed.MagnitudeSqr() > SQR(0.2f))
		return false;
	return true;
}

bool
CVehicle::CanPedExitCar(bool jumpExit)
{
	CVector up = GetUp();
	if (up.z <= 0.1f && up.z >= -0.1f) {
		// on its side
		if (m_vecMoveSpeed.MagnitudeSqr() < 0.005f && Abs(m_vecTurnSpeed.x) < 0.01f && Abs(m_vecTurnSpeed.y) < 0.01f &&
			Abs(m_vecTurnSpeed.z) < 0.01f)
			return true;
		return false;
	}
	if (m_vehType == VEHICLE_TYPE_BOAT)
		return true;
	// can't exit when car is moving too fast
	if (m_vecMoveSpeed.MagnitudeSqr() > 0.005f && !jumpExit)
		return false;
	// if car is slow enough, check turn speed
	if (Abs(m_vecTurnSpeed.x) > 0.01f || Abs(m_vecTurnSpeed.y) > 0.01f || Abs(m_vecTurnSpeed.z) > 0.01f)
		return false;
	return true;
}

bool
CVehicle::CanPedJumpOffBike()
{
	if (pPassengers[0])
		return false;
	if (m_vecMoveSpeed.MagnitudeSqr() < 0.07f)
		return false;
	return true;
}

bool
CVehicle::CanPedJumpOutCar()
{
	if (GetUp().z < 0.3f)
		return false;
	float speed = m_vecMoveSpeed.MagnitudeSqr();
	if (speed < 0.1f || speed > 0.5f)
		return false;
	return true;
}

void
CVehicle::ProcessCarAlarm()
{
	if (m_nAlarmState == 0 || m_nAlarmState == 0xFFFF)
		return;

	if (m_nAlarmState < CTimer::GetTimeStepInMilliseconds()) {
		m_nAlarmState = 0;
		m_nCarHornTimer = 0;
	} else
		m_nAlarmState -= CTimer::GetTimeStepInMilliseconds();
}

bool
CVehicle::IsSphereTouchingVehicle(float sx, float sy, float sz, float radius)
{
	float x, y, z;
	// quick and dirty check
	CVector dist(sx - GetPosition().x, sy - GetPosition().y, sz - GetPosition().z);

	x = DotProduct(dist, GetRight());
	if (x < GetColModel()->boundingBox.GetMin().x - radius)
		return false;
	if (x > GetColModel()->boundingBox.GetMax().x + radius)
		return false;
	x = DotProduct(dist, GetForward());
	if (x < GetColModel()->boundingBox.GetMin().y - radius)
		return false;
	if (x > GetColModel()->boundingBox.GetMax().y + radius)
		return false;
	x = DotProduct(dist, GetUp());
	if (x < GetColModel()->boundingBox.GetMin().z - radius)
		return false;
	if (x > GetColModel()->boundingBox.GetMax().z + radius)
		return false;
	return true;
}

void
DestroyVehicleAndDriverAndPassengers(CVehicle *vehicle)
{
	if (vehicle->pDriver) {
		CDarkel::RegisterKillByPlayer(vehicle->pDriver, WEAPONTYPE_UNIDENTIFIED, false);
		vehicle->pDriver->FlagToDestroyWhenNextProcessed();
	}
	for (int i = 0; i < vehicle->m_nNumMaxPassengers; i++)
		if (vehicle->pPassengers[i]) {
			CDarkel::RegisterKillByPlayer(vehicle->pPassengers[i], WEAPONTYPE_UNIDENTIFIED, false);
			vehicle->pPassengers[i]->FlagToDestroyWhenNextProcessed();
		}
	CWorld::Remove(vehicle);
	delete vehicle;
}

bool
IsVehiclePointerValid(CVehicle *vehicle)
{
	if (!IsVehiclePointerValid_NotInWorld(vehicle))
		return false;
	return vehicle->m_vehType == VEHICLE_TYPE_PLANE || vehicle->m_entryInfoList.first;
}

bool
IsVehiclePointerValid_NotInWorld(CVehicle *vehicle)
{
	if (vehicle == nil)
		return false;
#ifdef LCS_LIBRW // with the reserve of pools.h
	return (uint32)CPools::GetVehiclePool()->GetJustIndex_NoFreeAssert(vehicle) <
		(uint32)CPools::GetVehiclePool()->GetSize() + 1;
#else
	return (uint32)CPools::GetVehiclePool()->GetJustIndex_NoFreeAssert(vehicle) < 71;
#endif
}

bool
CVehicle::IsVehicleNormal()
{
	return pDriver && m_nNumPassengers == 0 && GetStatus() != STATUS_WRECKED &&
		((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_vehicleClass != -1;
}

void
CVehicle::ChangeLawEnforcerState(uint8 enable)
{
	if (enable) {
		if (!bIsLawEnforcer) {
			bIsLawEnforcer = true;
			CCarCtrl::NumLawEnforcerCars++;
		}
	} else {
		if (bIsLawEnforcer) {
			bIsLawEnforcer = false;
			CCarCtrl::NumLawEnforcerCars--;
		}
	}
}

bool
CVehicle::IsLawEnforcementVehicle()
{
	switch (GetModelIndex()) {
	case MI_FBICAR:
	case MI_POLICE:
	case MI_ENFORCER:
	case MI_RHINO:
	case MI_BARRACKS:
	case MI_PREDATOR:
	case MI_VICECHEE: return true;
	}
	return false;
}

bool
CVehicle::ShufflePassengersToMakeSpace()
{
	bool moved = false;
	if (m_nNumPassengers < m_nNumMaxPassengers) {
		if (pPassengers[1] && !(m_nGettingInFlags & CAR_DOOR_FLAG_LR) && !(m_nGettingOutFlags & CAR_DOOR_FLAG_LR) &&
			IsRoomForPedToLeaveCar(CAR_DOOR_LR, nil)) {
			if (pPassengers[2] == nil && !(m_nGettingInFlags & CAR_DOOR_FLAG_RR)) {
				pPassengers[2] = pPassengers[1];
				pPassengers[1] = nil;
				pPassengers[2]->m_vehDoor = CAR_DOOR_RR;
				moved = true;
			} else if (pPassengers[0] == nil && !pPassengers[1]->bNotAllowedToSitInFront &&
				!(m_nGettingInFlags & CAR_DOOR_FLAG_RF)) {
				pPassengers[0] = pPassengers[1];
				pPassengers[1] = nil;
				pPassengers[0]->m_vehDoor = CAR_DOOR_RF;
				moved = true;
			}
		} else if (pPassengers[2] && !(m_nGettingInFlags & CAR_DOOR_FLAG_RR) &&
			!(m_nGettingOutFlags & CAR_DOOR_FLAG_RR) && IsRoomForPedToLeaveCar(CAR_DOOR_RR, nil)) {
			if (pPassengers[1] == nil && !(m_nGettingInFlags & CAR_DOOR_FLAG_LR)) {
				pPassengers[1] = pPassengers[2];
				pPassengers[2] = nil;
				pPassengers[1]->m_vehDoor = CAR_DOOR_LR;
				moved = true;
			} else if (pPassengers[0] == nil && !pPassengers[2]->bNotAllowedToSitInFront &&
				!(m_nGettingInFlags & CAR_DOOR_FLAG_RF)) {
				pPassengers[0] = pPassengers[2];
				pPassengers[2] = nil;
				pPassengers[0]->m_vehDoor = CAR_DOOR_RF;
				moved = true;
			}
		} else if (pPassengers[0] && !pPassengers[0]->bOnlyAllowedToSitInFront &&
			!(m_nGettingInFlags & CAR_DOOR_FLAG_RF) && !(m_nGettingOutFlags & CAR_DOOR_FLAG_RF) &&
			IsRoomForPedToLeaveCar(CAR_DOOR_RF, nil)) {
			if (pPassengers[1] == nil && !(m_nGettingInFlags & CAR_DOOR_FLAG_LR)) {
				pPassengers[1] = pPassengers[0];
				pPassengers[0] = nil;
				pPassengers[1]->m_vehDoor = CAR_DOOR_LR;
				moved = true;
			} else if (pPassengers[2] == nil && !(m_nGettingInFlags & CAR_DOOR_FLAG_RR)) {
				pPassengers[2] = pPassengers[0];
				pPassengers[0] = nil;
				pPassengers[2]->m_vehDoor = CAR_DOOR_RR;
				moved = true;
			}
		}
	}
	return moved;
}

void
CVehicle::ExtinguishCarFire()
{
	m_fHealth = MaxF(300.0f, m_fHealth);
	if (m_pCarFire)
		m_pCarFire->Extinguish();
	if (IsCar()) {
		CAutomobile *car = (CAutomobile *)this;
		if (car->Damage.GetEngineStatus() >= ENGINE_STATUS_ON_FIRE)
			car->Damage.SetEngineStatus(ENGINE_STATUS_ON_FIRE - 10);
		car->m_fFireBlowUpTimer = 0.0f;
	}
}

bool
CVehicle::CarHasRoof()
{
	if (pHandling->Flags & HANDLING_HAS_NO_ROOF) {
		if (m_aExtras[0] == 0 || m_aExtras[1] == 0)
			return true;
		return false;
	}
	return true;
}

static CColModel rotorColModel;
static CColSphere rotorColSphere;
float ROTOR_SEMI_THICKNESS = 0.05f;
float ROTOR_TURN_SPEED = 0.2f;
float ROTOR_DISGUARD_MULT = 0.3f;
float ROTOR_COL_ELASTICITY = 1.0f;
float ROTOR_COL_TURNMULT = -0.001f;
float ROTOR_DEFAULT_DAMAGE = 100.0f;

void
CVehicle::FlyingControl(eFlightModel flightModel)
{
	tFlyingHandlingData *flyingHandling = pFlyingHandling;
	if (flyingHandling == nil)
		return;

	switch (flightModel) {
	case FLIGHT_MODEL_DODO: {
		// Move left/right
		float slip = -DotProduct(m_vecMoveSpeed, GetRight()) / m_vecMoveSpeed.Magnitude();
		CVector tail = GetForward();
		float magic = DotProduct(m_vecMoveSpeed, tail);
		magic = magic * (m_vecMoveSpeed.MagnitudeSqr() * magic);
		tail *= -4.0f;
		CVector force = GetRight();
		force *= (m_fSteerAngle * 0.001f + slip * 0.003f) * magic * m_fTurnMass * CTimer::GetTimeStep();
		ApplyTurnForce(force, tail);

		force = GetRight();
		force *= 0.2f * slip * magic * m_fMass * CTimer::GetTimeStep();
		ApplyMoveForce(force);
		ApplyTurnForce(force, 2.0f * GetUp());

		// Move up/down
		slip = -DotProduct(m_vecMoveSpeed, GetUp()) / m_vecMoveSpeed.Magnitude();
		float steer = CPad::GetPad(0)->GetSteeringUpDown() / -128.0f;
		float turnImpulse = (steer * 0.001f + slip * 0.002f) * magic * m_fTurnMass * CTimer::GetTimeStep();
		force = GetUp();
		force *= turnImpulse;
		ApplyTurnForce(force, tail);

		magic = 0.05f * (slip * 3.5f + 0.5f) * magic * m_fMass * CTimer::GetTimeStep();
		if (CTimer::GetTimeStep() * GRAVITY * m_fMass < magic && GetPosition().z > 100.0f)
			magic = CTimer::GetTimeStep() * (0.9f * GRAVITY) * m_fMass;
		force = magic * GetUp();
		tail = 2.0f * GetUp() + Multiply3x3(GetMatrix(), m_vecCentreOfMass);
		ApplyMoveForce(force);
		ApplyTurnForce(force, tail);

		m_vecTurnSpeed.y *= Pow(0.9f, CTimer::GetTimeStep());

		float moveSpeedSq = m_vecMoveSpeed.MagnitudeSqr();
		if (moveSpeedSq > SQR(1.5f))
			m_vecMoveSpeed = 1.5f * m_vecMoveSpeed * RecipSqrt(moveSpeedSq);

		moveSpeedSq = m_vecTurnSpeed.MagnitudeSqr();
		if (moveSpeedSq > 0.04f)
			m_vecTurnSpeed = 0.2f * m_vecTurnSpeed * RecipSqrt(moveSpeedSq);
		break;
	}

	case FLIGHT_MODEL_RCPLANE:
	case FLIGHT_MODEL_SEAPLANE:
	case FLIGHT_MODEL_PLANE_UNUSED:
	case FLIGHT_MODEL_PLANE: {
		float fSteerLR = CPad::GetPad(0)->GetSteeringLeftRight() / 128.0f;
		float fSteerUD = CPad::GetPad(0)->GetSteeringUpDown() / 128.0f;

		float fSteerAngle = Atan2(fSteerUD, fSteerLR);
		//! @bug not set for exactly -45 degrees (32b894: smaller, not smaller or equal)
		float fSteerMult PC_ONLY(= 1.41421354f);
		if (fSteerAngle > -PI / 4.0f && fSteerAngle <= PI / 4.0f)
			fSteerMult = 1.0f / Cos(fSteerAngle);
		else if (fSteerAngle > PI / 4.0f && fSteerAngle <= PI * 3.0f / 4.0f)
			fSteerMult = 1.0f / Cos(fSteerAngle - HALFPI);
		else if (fSteerAngle > PI * 3.0f / 4.0f)
			fSteerMult = 1.0f / Cos(fSteerAngle - PI);
		else if (fSteerAngle <= -PI * 3.0f / 4.0f)
			fSteerMult = 1.0f / Cos(fSteerAngle + PI);
		else if (fSteerAngle > -PI * 3.0f / 4.0f && fSteerAngle < -PI / 4.0f)
			fSteerMult = 1.0f / Cos(fSteerAngle + HALFPI);

		fSteerLR *= fSteerMult;
		fSteerUD *= -fSteerMult;

		// thrust
		CVector fwd = GetForward();
		CVector vecTail = GetColModel()->boundingBox.min.y * fwd;
		float fForwSpeed = DotProduct(m_vecMoveSpeed, fwd);
		float fForwSpeedSq = SQR(fForwSpeed);
		float fPedalState = (CPad::GetPad(0)->GetAccelerate() - CPad::GetPad(0)->GetBrake()) / 255.0f;
		float fThrustAccel;
		if (fForwSpeed > 0.0f || fPedalState > 0.0f)
			fThrustAccel = pFlyingHandling->fThrust * (fPedalState - pFlyingHandling->fThrustFallOff * fForwSpeed);
		else
			fThrustAccel = pFlyingHandling->fThrust *
				MinF(fPedalState - pFlyingHandling->fThrustFallOff * 8.0f * fForwSpeed, 0.0f);
		if (flightModel == FLIGHT_MODEL_PLANE_UNUSED)
			fThrustAccel *= 0.3f;
		else if (flightModel == FLIGHT_MODEL_PLANE)
			fThrustAccel *= 0.1f;
		ApplyMoveForce(fThrustAccel * GetForward() * m_fMass * CTimer::GetTimeStep());

		// left/right
		float fSideSpeed = -DotProduct(m_vecMoveSpeed, GetRight());
		CVector force = GetRight();
		force *= pFlyingHandling->fSideSlip * fSideSpeed * Abs(fSideSpeed);
		ApplyMoveForce(m_fMass * force * CTimer::GetTimeStep());

		force = GetRight();
		fSideSpeed = -DotProduct(GetSpeed(vecTail), GetRight());
		force *=
			(pFlyingHandling->fYaw * fSteerLR * fForwSpeed + pFlyingHandling->fYawStab * fSideSpeed * Abs(fSideSpeed)) *
			m_fTurnMass * CTimer::GetTimeStep();
		ApplyTurnForce(force, vecTail);

		force = GetRight();
		if (flightModel == FLIGHT_MODEL_RCPLANE) {
			float fDirectionMultiplier = CPad::GetPad(0)->GetLookRight();
			if (CPad::GetPad(0)->GetLookLeft())
				fDirectionMultiplier = -1.0f;
			force *= pFlyingHandling->fRoll * (fSteerLR + fDirectionMultiplier * 0.5f) * fForwSpeed * m_fTurnMass *
				CTimer::GetTimeStep();
		} else
			force *= pFlyingHandling->fRoll * fSteerLR * fForwSpeed * m_fTurnMass * CTimer::GetTimeStep();
		ApplyTurnForce(force, GetUp());

		float fStabiliseDirection = 1.0f;
		force = CrossProduct(GetForward(), CVector(0.0f, 0.0f, 1.0f));
		if (GetUp().z > 0.0f) {
			if (GetRight().z > 0.0f)
				fStabiliseDirection = -1.0f;
		} else {
			force.x = -force.x;
			force.y = -force.y;
			force.z = -force.z;
			if (GetRight().z > 0.0f)
				fStabiliseDirection = -1.0f;
		}
		fStabiliseDirection *= (1.0f - DotProduct(GetRight(), force));
		fStabiliseDirection *= (1.0f - Abs(GetForward().z));
		float fStabiliseSpeed = pFlyingHandling->fRollStab * fStabiliseDirection * m_fTurnMass;
		ApplyTurnForce(fStabiliseSpeed * GetRight(), GetUp());

		// up/down
		force = GetUp();
		float fTail = -DotProduct(GetSpeed(vecTail), GetUp());
		force *= (pFlyingHandling->fPitch * fSteerUD * fForwSpeed + pFlyingHandling->fPitchStab * fTail * Abs(fTail)) *
			m_fTurnMass * CTimer::GetTimeStep();
		ApplyTurnForce(force, vecTail);

		float fLift = -DotProduct(m_vecMoveSpeed, GetUp()) / MaxR(m_vecMoveSpeed.Magnitude(), 0.01f);
		float fLiftImpulse = (pFlyingHandling->fFormLift + pFlyingHandling->fAttackLift * fLift) * fForwSpeedSq *
			m_fMass * CTimer::GetTimeStep();
		if (GRAVITY * CTimer::GetTimeStep() * m_fMass < fLiftImpulse) {
			if (flightModel == FLIGHT_MODEL_RCPLANE && GetPosition().z > 50.0f)
				fLiftImpulse = (0.9f * GRAVITY) * CTimer::GetTimeStep() * m_fMass;
			else if (flightModel == FLIGHT_MODEL_SEAPLANE && GetPosition().z > 80.0f)
				fLiftImpulse = (0.9f * GRAVITY) * CTimer::GetTimeStep() * m_fMass;
		}
		force = fLiftImpulse * GetUp();
		ApplyMoveForce(force);

		CVector vecResistance = pFlyingHandling->vecTurnRes;
		vecResistance.x = Pow(vecResistance.x, CTimer::GetTimeStep());
		vecResistance.y = Pow(vecResistance.y, CTimer::GetTimeStep());
		vecResistance.z = Pow(vecResistance.z, CTimer::GetTimeStep());
		CVector vecTurnSpeed = Multiply3x3(m_vecTurnSpeed, GetMatrix());
		vecResistance.y *= 1.0f / (pFlyingHandling->vecSpeedRes.y * vecTurnSpeed.y * vecTurnSpeed.y + 1.0f);
		float fResistance = vecTurnSpeed.y * vecResistance.y - vecTurnSpeed.y;
		vecTurnSpeed.x *= vecResistance.x;
		vecTurnSpeed.z *= vecResistance.z;
		m_vecTurnSpeed = Multiply3x3(GetMatrix(), vecTurnSpeed);
		vecResistance = m_fTurnMass * (fResistance * -GetUp());
		ApplyTurnForce(vecResistance, GetRight() + Multiply3x3(GetMatrix(), m_vecCentreOfMass));
		break;
	}

	case FLIGHT_MODEL_RCHELI:
	case FLIGHT_MODEL_HELI: {
		float fMoveRes = Pow(flyingHandling->fMoveRes, CTimer::GetTimeStep());
		m_vecMoveSpeed.x *= fMoveRes;
		m_vecMoveSpeed.y *= fMoveRes;
		m_vecMoveSpeed.z *= fMoveRes;
		if (GetStatus() != STATUS_PLAYER && GetStatus() != STATUS_PLAYER_REMOTE)
			return;

		float fUpSpeed = DotProduct(m_vecMoveSpeed, GetUp());
		float fThrust = (CPad::GetPad(0)->GetAccelerate() - CPad::GetPad(0)->GetBrake()) / 255.0f;
		if (Abs((float)CPad::GetPad(0)->GetCarGunUpDown()) > 1.0f)
			fThrust = CPad::GetPad(0)->GetCarGunUpDown() / 128.0f;
		if (fThrust < 0.0f)
			fThrust *= 2.0f;
		if (flightModel == FLIGHT_MODEL_RCHELI) {
			fThrust = pFlyingHandling->fThrust * fThrust + 0.45f;
			ApplyMoveForce(GRAVITY * (0.5f * CVector(0.0f, 0.0f, 1.0f)) * m_fMass * CTimer::GetTimeStep());
		} else
			fThrust = pFlyingHandling->fThrust * fThrust + 0.95f;
		fThrust -= pFlyingHandling->fThrustFallOff * fUpSpeed;
		if (flightModel == FLIGHT_MODEL_RCHELI && GetPosition().z > rcHeliHeightLimit)
			fThrust *= 10.0f / (GetPosition().z - rcHeliHeightLimit - 10.0f);
		else if (GetPosition().z > 80.0f)
			fThrust *= 10.0f / (GetPosition().z - 70.0f);
		ApplyMoveForce(GRAVITY * GetUp() * fThrust * m_fMass * CTimer::GetTimeStep());

		float upRight = 0.0f;
		if (GetUp().z > upRight) {
			upRight = -MinF(MaxF(GetRight().z, -pFlyingHandling->fFormLift), pFlyingHandling->fFormLift);
			ApplyTurnForce(
				pFlyingHandling->fAttackLift * upRight * m_fTurnMass * CTimer::GetTimeStep() * GetUp(), GetRight());

			upRight = -MinF(MaxOp(fz, -pFlyingHandling->fFormLift), pFlyingHandling->fFormLift);
			ApplyTurnForce(
				pFlyingHandling->fAttackLift * upRight * m_fTurnMass * CTimer::GetTimeStep() * GetUp(), GetForward());
		} else {
			if (GetRight().z < 0.0f)
				upRight = pFlyingHandling->fFormLift;
			else
				upRight = -pFlyingHandling->fFormLift;
			ApplyTurnForce(
				pFlyingHandling->fAttackLift * upRight * m_fTurnMass * CTimer::GetTimeStep() * GetUp(), GetRight());

			//! FAKE: the pointer is set again in both branches, only for the register
			if (GetForward().z < 0.0f) {
				upRight = pFlyingHandling->fFormLift;
				flyingHandling = pFlyingHandling;
			} else {
				upRight = -pFlyingHandling->fFormLift;
				flyingHandling = pFlyingHandling;
			}
			ApplyTurnForce(
				flyingHandling->fAttackLift * upRight * m_fTurnMass * CTimer::GetTimeStep() * GetUp(), GetForward());
		}

		float fRoll, fPitch, fYaw;
		if (!bCheat5) {
			fPitch = CPad::GetPad(0)->GetSteeringUpDown() / 128.0f;
			fRoll = -CPad::GetPad(0)->GetSteeringLeftRight() / 128.0f;
			fYaw = CPad::GetPad(0)->GetLookRight();
			if (CPad::GetPad(0)->GetLookLeft())
				fYaw = -1.0f;
			if (Abs((float)CPad::GetPad(0)->GetCarGunLeftRight(false)) > 1.0f)
				fYaw = CPad::GetPad(0)->GetCarGunLeftRight(false) / 128.0f;
		} else {
			fPitch = CPad::GetPad(0)->GetSteeringUpDown() / 128.0f;
			fRoll = CPad::GetPad(0)->GetLookLeft();
			if (CPad::GetPad(0)->GetLookRight())
				fRoll = -1.0f;
			fYaw = CPad::GetPad(0)->GetSteeringLeftRight() / 128.0f;
		}
		if (CPad::GetPad(0)->GetHorn()) {
			// hold the position
			fYaw = 0.0f;
			fPitch = MaxF(MinF(DotProduct(m_vecMoveSpeed, GetForward()) * pFlyingHandling->fPitchStab, 1.3f), -200.0f);
			fRoll = MaxF(MinF(DotProduct(m_vecMoveSpeed, GetRight()) * pFlyingHandling->fRollStab, 1.3f), -200.0f);
		}
		ApplyTurnForce(fPitch * GetUp() * pFlyingHandling->fPitch * m_fTurnMass * CTimer::GetTimeStep(), GetForward());
		ApplyTurnForce(fRoll * GetUp() * pFlyingHandling->fRoll * m_fTurnMass * CTimer::GetTimeStep(), GetRight());

		float fSideSpeed = -DotProduct(m_vecMoveSpeed, GetRight());
		CVector force = GetRight();
		force *= pFlyingHandling->fSideSlip * fSideSpeed * Abs(fSideSpeed);
		ApplyMoveForce(m_fMass * force * CTimer::GetTimeStep());

		force = GetRight();
		force *= (pFlyingHandling->fYaw * fYaw + pFlyingHandling->fYawStab * fSideSpeed * Abs(fSideSpeed)) *
			m_fTurnMass * CTimer::GetTimeStep();
		ApplyTurnForce(force, -GetForward());

		ApplyTurnForce(fYaw * GetForward() * pFlyingHandling->fYaw * m_fTurnMass * CTimer::GetTimeStep(), GetRight());

		CVector vecResistance;
		vecResistance.x = Pow(pFlyingHandling->vecTurnRes.x, CTimer::GetTimeStep());
		vecResistance.y = Pow(pFlyingHandling->vecTurnRes.y, CTimer::GetTimeStep());
		vecResistance.z = Pow(pFlyingHandling->vecTurnRes.z, CTimer::GetTimeStep());
		CVector vecTurnSpeed = Multiply3x3(m_vecTurnSpeed, GetMatrix());
		vecResistance.z *= 1.0f / (pFlyingHandling->vecSpeedRes.z * vecTurnSpeed.z * vecTurnSpeed.z + 1.0f);
		vecResistance.z = Pow(vecResistance.z, CTimer::GetTimeStep());
		float fResistance = vecTurnSpeed.z * vecResistance.z - vecTurnSpeed.z;
		vecTurnSpeed.x *= vecResistance.x;
		vecTurnSpeed.y *= vecResistance.y;
		vecTurnSpeed.z *= vecResistance.z;
		m_vecTurnSpeed = Multiply3x3(GetMatrix(), vecTurnSpeed);
		vecResistance = m_fTurnMass * (fResistance * -GetRight());
		ApplyTurnForce(vecResistance, GetForward() + Multiply3x3(GetMatrix(), m_vecCentreOfMass));
		break;
	}
	}
}

bool
CVehicle::DoBladeCollision(CVector pos, CMatrix &matrix, int16 rotorType, float radius, float damageMult)
{
	CVector min(-radius, -radius, -radius);
	CVector max(radius, radius, radius);
	switch (rotorType) {
	case ROTOR_RIGHT:
	case ROTOR_LEFT:
		min.x = -ROTOR_SEMI_THICKNESS;
		max.x = ROTOR_SEMI_THICKNESS;
		break;
	case ROTOR_FRONT:
	case ROTOR_BACK:
		min.y = -ROTOR_SEMI_THICKNESS;
		max.y = ROTOR_SEMI_THICKNESS;
		break;
	case ROTOR_TOP:
	case ROTOR_BOTTOM:
		min.z = -ROTOR_SEMI_THICKNESS;
		max.z = ROTOR_SEMI_THICKNESS;
		break;
	}
	min += pos;
	max += pos;
	rotorColModel.boundingBox.Set(min, max);
	rotorColModel.boundingSphere.Set(radius, pos);
	rotorColSphere.Set(radius, pos, 0, 0);
	rotorColModel.spheres = &rotorColSphere;
	rotorColModel.numSpheres = 1;

	CVector worldPos = matrix * pos;
	bool hadCollision = false;
	int32 minX = MaxR(0, GetSectorIndexX(worldPos.x - radius));
	int32 minY = MaxR(0, GetSectorIndexY(worldPos.y - radius));
	int32 maxX = MinR(GetSectorIndexX(worldPos.x + radius), NUMSECTORS_X);
	int32 maxY = MinR(GetSectorIndexY(worldPos.y + radius), NUMSECTORS_Y); //! @bug one sector too many

	if (CWorld::ms_nCurrentScanCode <= 65534)
		CWorld::ms_nCurrentScanCode++;
	else {
		CWorld::ClearScanCodes();
		CWorld::ms_nCurrentScanCode = 1;
	}
	for (int32 y = minY; y <= maxY; y++)
		for (int32 x = minX; x <= maxX; x++) {
			CSector *sector = CWorld::GetSector(x, y);
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_BUILDINGS], rotorColModel, matrix, rotorType, damageMult))
				hadCollision = true;
			if (BladeColSectorList(
					sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], rotorColModel, matrix, rotorType, damageMult))
				hadCollision = true;
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_VEHICLES], rotorColModel, matrix, rotorType, damageMult))
				hadCollision = true;
			if (BladeColSectorList(
					sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], rotorColModel, matrix, rotorType, damageMult))
				hadCollision = true;
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_PEDS], rotorColModel, matrix, rotorType, 0.0f))
				hadCollision = true;
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_PEDS_OVERLAP], rotorColModel, matrix, rotorType, 0.0f))
				hadCollision = true;
			if (BladeColSectorList(sector->m_lists[ENTITYLIST_OBJECTS], rotorColModel, matrix, rotorType, damageMult))
				hadCollision = true;
			if (BladeColSectorList(
					sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], rotorColModel, matrix, rotorType, damageMult))
				hadCollision = true;
		}
	rotorColModel.spheres = nil;
	rotorColModel.numSpheres = 0;
	return hadCollision;
}

bool
CVehicle::BladeColSectorList(
	CPtrList &list, CColModel &rotorColModel, CMatrix &matrix, int16 rotorType, float damageMult)
{
	CPtrNode *node = list.first;
	//! GUESS: unused, inferred from the size of the frame
	CColPoint point; // never used; the original frame has room for one here
	CVector turnSpeed(0.0f, 0.0f, 0.0f);
	CVector axis;
	CVector center;
	switch (rotorType) {
	case ROTOR_RIGHT:
		turnSpeed.x = ROTOR_TURN_SPEED;
		axis = matrix.GetRight();
		break;
	case ROTOR_LEFT:
		turnSpeed.x = -ROTOR_TURN_SPEED;
		axis = -matrix.GetRight();
		break;
	case ROTOR_FRONT:
		turnSpeed.y = ROTOR_TURN_SPEED;
		axis = matrix.GetForward();
		break;
	case ROTOR_BACK:
		turnSpeed.y = -ROTOR_TURN_SPEED;
		axis = -matrix.GetForward();
		break;
	case ROTOR_TOP:
		turnSpeed.z = ROTOR_TURN_SPEED;
		axis = matrix.GetUp();
		break;
	case ROTOR_BOTTOM:
		turnSpeed.z = -ROTOR_TURN_SPEED;
		axis = -matrix.GetUp();
		break;
	}
	turnSpeed = Multiply3x3(matrix, turnSpeed);
	center = rotorColModel.boundingSphere.center;
	center = matrix * center;

	while (node) {
		CEntity *entity = (CEntity *)node->item;
		node = node->next;
		if (entity == this || !entity->bUsesCollision || entity->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		entity->m_scanCode = CWorld::GetCurrentScanCode();

		int32 numCollisions;
		CColModel *col;
		if (entity->IsPed())
			col = ((CPedModelInfo *)CModelInfo::GetModelInfo(entity->m_modelIndex))
					  ->AnimatePedColModelSkinned((RslElementGroup *)entity->m_rslObject);
		else
			col = entity->GetColModel();
		if (col)
			numCollisions = CCollision::ProcessColModels(
				matrix, rotorColModel, entity->GetMatrix(), *col, CWorld::m_aTempColPts, nil, nil);
		else
			numCollisions = 0;
		if (numCollisions <= 0)
			continue;

		if (entity->IsPed()) {
			CPed *ped = (CPed *)entity;
			CVector2D dir = GetPosition() - ped->GetPosition();
			dir.Normalise();
			int32 localDir = ped->GetLocalDirection(dir);
			if (ped->m_attachedTo == nil) {
				ped->bIsStanding = false;
				CVector force(-5.0f * dir.x, -5.0f * dir.y, 5.0f);
				ped->ApplyMoveForce(force);
			}
			ped->InflictDamage(this, WEAPONTYPE_RUNOVERBYCAR, 1000.0f, PEDPIECE_TORSO, localDir);
			CVector bloodDir;
			bloodDir.x = dir.x * 0.01f;
			bloodDir.y = dir.y * 0.01f;
			bloodDir.z = 0.01f;
			CVector bloodPos = ped->GetPosition();
			if (ped->GetIsOnScreen()) {
				for (uint8 i = 0; i < 16; i++)
					CParticle::AddParticle(PARTICLE_BLOOD_SMALL, bloodPos, bloodDir);
				CParticle::AddParticle(PARTICLE_TEST, bloodPos, CVector(0.0f, 0.0f, 0.02f), nil, 0.1f);
				CParticle::AddParticle(
					PARTICLE_TEST, bloodPos + CVector(0.0f, 0.0f, 0.2f), CVector(0.0f, 0.0f, -0.01f), nil, 0.1f);
			}
		} else if (entity->m_modelIndex != MI_MISSILE) {
			bool hadCollision = false;
			float impulse = 0.0f;
			float savedElasticity = m_fElasticity;
			m_fElasticity = ROTOR_COL_ELASTICITY;
			for (int16 i = 0; i < numCollisions; i++) {
				CVector tangentSpeed;
				CVector colpos = CWorld::m_aTempColPts[i].point;
				float axisDir = DotProduct(colpos - center, axis);
				float colDir = DotProduct(colpos - center, CWorld::m_aTempColPts[i].GetNormal());
				if (2.0f * ROTOR_SEMI_THICKNESS < Abs(axisDir) && ROTOR_DISGUARD_MULT * Abs(colDir) < Abs(axisDir))
					continue;
				hadCollision = true;
				colpos -= axisDir * axis;
				tangentSpeed = colpos - center;
				tangentSpeed = CrossProduct(turnSpeed, tangentSpeed);
				for (int16 j = 0; j < 4; j++) {
					CParticle::AddParticle(PARTICLE_SPARK_SMALL, colpos, 0.5f * (tangentSpeed + m_vecMoveSpeed));
					CParticle::AddParticle(PARTICLE_SPARK, colpos, 0.1f * CWorld::m_aTempColPts[i].GetNormal());
				}
				if (m_vehType == VEHICLE_TYPE_CAR) {
					CAutomobile *heli = (CAutomobile *)this;
					if (heli->m_aWheelSpeed[1] > 0.15f) {
						ApplyCollision(CWorld::m_aTempColPts[i], impulse);
						ApplyTurnForce(m_fTurnMass * ROTOR_COL_TURNMULT * tangentSpeed, colpos - center);
						heli->m_aWheelSpeed[1] = 0.15f;
					} else if (heli->m_aWheelSpeed[1] < 0.075f && heli->m_aWheelSpeed[1] > 0.0f)
						heli->m_aWheelSpeed[1] = -heli->m_aWheelSpeed[1];
				}
				float damageImpulse = MaxF(impulse, ROTOR_DEFAULT_DAMAGE * m_fMass / 3000.0f) * damageMult;
				SetDamagedPieceRecord(0, damageImpulse, entity, CWorld::m_aTempColPts[i].GetNormal());
			}
			if (hadCollision && !entity->IsPed())
				DMAudio.ReportCollision(this, entity, SURFACE_CAR_PANEL, SURFACE_TARMAC, 50.0f, 0.09f);
			m_fElasticity = savedElasticity;
		}
	}
	return false;
}

static RslMaterial *
SetCompAlphaCB(RslMaterial *material, void *data)
{
	RslMaterialSetAlpha(material, (uintptr)data);
	return material;
}

void
CVehicle::SetComponentElementAlpha(RslElement *element, int32 alpha)
{
	RslGeometry *geometry = RslElementGetGeometry(element);
	RslGeometryAddFlags(geometry, rslGEOMETRYMODULATEMATERIALCOLOR);
	RslGeometryForAllMaterials(geometry, SetCompAlphaCB, (void *)(intptr)alpha);
}

void
CVehicle::UpdateElementGroupAlpha()
{
	int32 clumpAlpha = CVisibilityComponents::GetElementGroupAlpha((RslElementGroup *)m_rslObject);
	if (bFadeOut) {
		clumpAlpha -= 8;
		if (clumpAlpha < 0)
			clumpAlpha = 0;
	} else if (clumpAlpha < 255) {
		clumpAlpha += 16;
		if (clumpAlpha > 255)
			clumpAlpha = 255;
	}
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)m_rslObject, clumpAlpha);
}

bool
CVehicle::IsClearToDriveAway()
{
	const CBox &box = GetColModel()->boundingBox;
	float dist = (box.max.y - box.min.y) * 0.5f + 3.0f;
	CVector front = GetForward();
	front *= dist;
	CColPoint point;
	CEntity *ent = nil;
	bool blocked = CWorld::ProcessLineOfSight(
		GetPosition() + front, GetPosition(), point, ent, true, true, false, false, false, true, true, false, false);
	if (blocked && ent != this)
		return false;
	return true;
}

void
CVehicle::MakeNonDraggedPedsLeaveVehicle(CPed *ped1, CPed *ped2, CPlayerPed *&player, CCopPed *&cop)
{
	player = nil;
	cop = nil;

	if (ped1->IsPlayer() && ped2->m_nPedType == PEDTYPE_COP && ((CPlayerPed *)ped1)->m_Wanted.m_nWantedLevel > 0 &&
		ped2->m_pedInObjective == ped1) {
		player = (CPlayerPed *)ped1;
		cop = (CCopPed *)ped2;
		return;
	}

	int i;
	bool ped1IsDriver = ped1 == pDriver;

	CPed *peds[9];
	CPed *peds2[9];
	int numPeds, numPeds2;
	for (i = 0, numPeds = 0, numPeds2 = 0; i < m_nNumMaxPassengers; i++) {
		CPed *p = pPassengers[i];
		if (p && p != ped1 && !p->bStayInCarOnJack) {
			peds[numPeds++] = p;
			if (i > 0)
				peds2[numPeds2++] = p;
			else if (ped1IsDriver)
				peds2[numPeds2++] = p;
		}
	}

	CPed *peds3[9];
	int numPeds3 = 0;
	for (i = 0; i < numPeds; i++) {
		CPed *p = peds[i];
		if (p->IsPlayer() && ped2->m_nPedType == PEDTYPE_COP && ((CPlayerPed *)p)->m_Wanted.m_nWantedLevel > 0 &&
			ped2->m_pedInObjective == p) {
			player = (CPlayerPed *)p;
			cop = (CCopPed *)ped2;
			return;
		}
		peds3[numPeds3++] = p;
	}

	int time = 1800;
	for (i = 0; i < numPeds3; i++) {
		CPed *p = peds3[i];
		p->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + time;
		p->SetObjective(OBJECTIVE_LEAVE_CAR, this);
		time += CGeneral::GetRandomNumberInRange(300, 600);
	}

	if (IsCar() && numPeds2 > 0 && CGeneral::GetRandomOneInTwo())
		for (i = 0; i < numPeds2; i++) {
			CPed *p = peds2[i];
			if (p->IsFemale() || CGeneral::GetRandomOneInTwo()) {
				p->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 10000;
				if (p->bUnk1A4_1)
					p->bHeldHostageInCar = true;
				p->bFleeAfterExitingCar = true;
			}
		}
}

void
CVehicle::UpdatePassengerList()
{
	bool hasPassengers = false;
	if (m_nNumPassengers)
		for (int i = 0; i < 8; i++)
			if (pPassengers[i]) {
				hasPassengers = true;
				break;
			}
	if (!hasPassengers)
		m_nNumPassengers = 0;
}

void
CVehicle::HeliDustGenerate(CEntity *heli, float radius, float ground, int32 rnd)
{
	CColPoint point;
	CEntity *entity;
	CVector pos, dir;

	if (heli == nil)
		return;

	uint8 frm = CTimer::GetFrameCounter() & 7;
	float testLowZ = ground - 10.0f;
	float dustSize = 0.0f;
	float angleStep = TWOPI / 32.0f;
	float baseSize = 1.0f;
	float offset = 1.0f; // when the heli is tilted
	uint8 surface = SURFACE_TARMAC;
	float particleZ = -101.0f;
	uint8 n = 0;

	if (heli->GetModelIndex() == (int32)MI_RCGOBLIN || heli->GetModelIndex() == (int32)MI_RCRAIDER) {
		radius = 3.0f;
		dustSize = 0.04f;
		baseSize = 0.07f;
		offset = 0.3f;
	}

	CVector heliPos = heli->GetPosition();
	if (heli->IsVehicle() && ((CVehicle *)heli)->m_vehType == VEHICLE_TYPE_CAR) {
		float height = heliPos.z - ground;
		heliPos.x -= heli->GetUp().x * height * offset * 0.5f;
		heliPos.y -= heli->GetUp().y * height * offset * 0.5f;
	}

	for (uint8 i = 0; i < 32 + rnd; i++) {
		float angle = i * angleStep;
		pos.x = radius * Cos(angle);
		pos.y = radius * Sin(angle);
		pos.z = 0.0f;
		dir.x = pos.x * 0.01f;
		dir.y = pos.y * 0.01f;
		dir.z = 0.01f;
		pos = pos + heliPos;

		if (i < 32 && i == 4 * frm) {
			if (CWorld::ProcessVerticalLine(
					pos, testLowZ, point, entity, true, false, false, false, true, false, nil)) {
				n = rnd;
				particleZ = point.GetPoint().z;
				surface = point.GetSurfaceB();
			} else
				n = 0;

			float waterLevel = 0.0f;
			if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &waterLevel, false) && waterLevel > particleZ) {
				particleZ = waterLevel;
				surface = SURFACE_WATER;
				n = rnd;
			}
		}

		if (n) {
			pos.z = particleZ;
			if (surface == SURFACE_WATER) {
				float maxColour = 255.0f;
				float red = (pTimeCycle->m_fCurrentAmbientRed_Obj + pTimeCycle->m_fCurrentDirectionalRed * 0.3f) *
					maxColour * 0.25f;
				float green = (pTimeCycle->m_fCurrentAmbientGreen_Obj + pTimeCycle->m_fCurrentDirectionalGreen * 0.3f) *
					maxColour * 0.25f;
				float blue = (pTimeCycle->m_fCurrentAmbientBlue_Obj + pTimeCycle->m_fCurrentDirectionalBlue * 0.3f) *
					maxColour * 0.25f;
				if (red < 0.0f)
					red = 0.0f;
				else if (red > 255.0f)
					red = 255.0f;
				if (green < 0.0f)
					green = 0.0f;
				else if (green > 255.0f)
					green = 255.0f;
				if (blue < 0.0f)
					blue = 0.0f;
				else if (blue > 255.0f)
					blue = 255.0f;
				float alpha = CGeneral::GetRandomNumberInRange(8, 32);
				RslRGBA steamColour = { 255, 255, 255, 32 };
				RslRGBA splashColour = { (uint8)red, (uint8)green, (uint8)blue, (uint8)alpha };
				if (n & 1)
					CParticle::AddParticle(
						PARTICLE_STEAM_NY_SLOWMOTION, pos, dir, nil, radius * baseSize * 0.25f, steamColour);
				else {
					dir.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
					dir.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
					dir.z += 0.5f;
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, pos, dir, nil, radius * baseSize * 0.3f, splashColour,
						CGeneral::GetRandomNumberInRange(0.0f, 10.0f), CGeneral::GetRandomNumberInRange(0.0f, 90.0f),
						1);
				}
			} else {
				uint8 r, g, b;
				switch (surface) {
				case SURFACE_GRASS:
					r = 10;
					g = 10;
					b = 3;
					break;
				case SURFACE_GRAVEL:
					r = 10;
					g = 8;
					b = 7;
					break;
				case SURFACE_MUD_DRY:
					r = 10;
					g = 6;
					b = 3;
					break;
				case SURFACE_SAND:
				case SURFACE_SAND_BEACH:
					r = 10;
					g = 10;
					b = 7;
					break;
				default:
				case SURFACE_TARMAC:
					r = 10;
					g = 10;
					b = 10;
					break;
				}
				RslRGBA col = { r, g, b, 32 };
				if (heliPos.z - pos.z < 20.0f)
					CParticle::AddParticle(PARTICLE_HELI_DUST, pos, dir, nil, dustSize, col);
			}
			n--;
		}
	}
}

void
CVehicle::PreRender()
{
}

void
CVehicle::OccupantsReactToDamage(CEntity *damagedBy)
{
	bool isRandomCar = false;
	if (VehicleCreatedBy == RANDOM_VEHICLE && m_vehType != VEHICLE_TYPE_BOAT)
		isRandomCar = true;
	if (!isRandomCar)
		return;
	if (GetStatus() != STATUS_SIMPLE && GetStatus() != STATUS_PHYSICS)
		return;

	if ((bIsLawEnforcer || GetModelIndex() == MI_CHOPPER || GetModelIndex() == MI_PREDATOR ||
			GetModelIndex() == MI_POLICE || GetModelIndex() == MI_ENFORCER) &&
		damagedBy == FindPlayerPed()) {
		FindPlayerPed()->SetWantedLevelNoDrop(1);
		return;
	}

	if (pDriver && pDriver->CharCreatedBy != MISSION_CHAR &&
		(pDriver->GetPedType() == PEDTYPE_GANG1 || pDriver->GetPedType() == PEDTYPE_GANG2 ||
			pDriver->GetPedType() == PEDTYPE_GANG3 || pDriver->GetPedType() == PEDTYPE_GANG4 ||
			pDriver->GetPedType() == PEDTYPE_GANG5 || pDriver->GetPedType() == PEDTYPE_GANG6 ||
			pDriver->GetPedType() == PEDTYPE_GANG7 || pDriver->GetPedType() == PEDTYPE_GANG8 ||
			pDriver->GetPedType() == PEDTYPE_GANG9) &&
		damagedBy == FindPlayerPed()) {
		SetStatus(STATUS_ABANDONED);
		pDriver->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, damagedBy);
		int time = 200;
		for (int i = 0; i < m_nNumMaxPassengers; i++)
			if (pPassengers[i] && pPassengers[i]->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT &&
				pPassengers[i]->CharCreatedBy != MISSION_CHAR) {
				pPassengers[i]->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, damagedBy);
				pPassengers[i]->m_objectiveTimer = CTimer::GetTimeInMilliseconds() + time;
				time += 200;
			}
		return;
	}

	if (AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_PLOUGH_THROUGH ||
		(base::RandomReal() > 0.5f && AutoPilot.m_nCarMission == MISSION_CRUISE)) {
		// Drive away like a maniac
		if (pDriver && pDriver->m_objective != OBJECTIVE_LEAVE_CAR) {
			if (AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_PLOUGH_THROUGH)
				AutoPilot.m_nCruiseSpeed *= 1.5f;
			AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_PLOUGH_THROUGH;
		}
	} else {
		// Leave vehicle
		CPed *driver = pDriver;
		if (driver && driver->CharCreatedBy != MISSION_CHAR) {
			SetStatus(STATUS_ABANDONED);
			driver->bFleeAfterExitingCar = true;
			driver->SetObjective(OBJECTIVE_LEAVE_CAR, this);
			driver->Say(SOUND_PED_FLEE_SPRINT);
		}
		int time = 200;
		for (int i = 0; i < m_nNumMaxPassengers; i++)
			if (pPassengers[i] && pPassengers[i]->m_objective != OBJECTIVE_LEAVE_CAR &&
				pPassengers[i]->CharCreatedBy != MISSION_CHAR) {
				pPassengers[i]->bFleeAfterExitingCar = true;
				pPassengers[i]->SetObjective(OBJECTIVE_LEAVE_CAR, this);
				pPassengers[i]->m_objectiveTimer = CTimer::GetTimeInMilliseconds() + time;
				pPassengers[i]->Say(SOUND_PED_FLEE_SPRINT);
				time += 200;
			}
	}
}

float
CVehicle::GetHeightAboveRoad()
{
	return -CModelInfo::ms_modelInfoPtrs[GetModelIndex()]->GetColModel()->boundingBox.min.z;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
float fWheelspinDecay = 0.7f; // 0x3D88B0
float fWheelspinInAir = 10.0f; // 0x3D88A8
float fWheelspinOnGround = 1.0f; // 0x3D88A4
float fWheelspinRise = 0.95f; // 0x3D88AC
bool CVehicle::bWheelsOnlyCheat; // 0x3D88B8
bool CVehicle::bAllDodosCheat; // 0x3D88BC
bool CVehicle::bCheat3; // 0x3D88C0
bool CVehicle::bCheat4; // 0x3D88C4
bool CVehicle::bAllTaxisHaveNitro; // 0x3D88CC
bool CVehicle::bHoverCheat; // 0x3D88D0
bool CVehicle::bCheat8; // 0x3D88D4
bool CVehicle::bCheat9; // 0x3D88D8
bool CVehicle::bCheat10; // 0x3D88DC
bool CVehicle::bDisableRemoteDetonation; // 0x3D88E0
bool CVehicle::bDisableRemoteDetonationOnContact; // 0x3D88E4
bool gMultiplayerSuperBrakeOnPause = true; // 0x3D920C
