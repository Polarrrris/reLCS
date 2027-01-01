// Automobile.cpp: CAutomobile. Functions in address order (0x122170 ... 0x13C9F0)
#include "illegalcopy.h"
#include "tostring.h"
#include "vehicle.h"
#include "ped.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "stats.h"
#include "dmaudio.h"
#include "streaming.h"
#include "modelindices.h"
#include "carctrl.h"
#include "pathfind.h"
#include "eventlist.h"
#include "particle.h"
#include "surface.h"
#include "handling.h"
#include "waterlevel.h"
#include "camera.h"
#include "glass.h"
#include "object.h"
#include "animation.h"
#include "weather.h"
#include "pad.h"
#include "explosion.h"
#include "fire.h"
#include "darkel.h"
#include "game.h"
#include "garages.h"
#include "script.h"
#include "weapon.h"
#include "buoyancy.h"
#include "timecycle.h"
#include "particleobject.h"
#include "carai.h"
#include "rubbish.h"
#include "clock.h"
#include "coronas.h"
#include "pointlights.h"
#include "shadows.h"
#include "specialfx.h"
#include "skidmarks.h"
#include "playerinfo.h"
#include "ZoneCull.h"
#include "sampman.h"
#include "radiostations.h"
#ifdef LCS_LIBRW
#include "../extras/mouselook.h"
#endif

// inline in the original (CCollision::TestSphereBox in Vice City)
static inline bool
TestSphereBox(const CSphere &sph, const CBox &box)
{
	if (sph.center.x + sph.radius < box.min.x || sph.center.x - sph.radius > box.max.x)
		return false;
	if (sph.center.y + sph.radius < box.min.y || sph.center.y - sph.radius > box.max.y)
		return false;
	if (sph.center.z + sph.radius < box.min.z || sph.center.z - sph.radius > box.max.z)
		return false;
	return true;
}
class CWindModifiers {
public:
	static void RegisterOne(CVector pos, int32 power);
};

class CAntennas {
public:
	static void RegisterOne(uintptr id, CVector dir, CVector position, float length);
};
class CRemote {
public:
	static void TakeRemoteControlledCarFromPlayer(bool blowUp);
};
enum { NUMTEMPOBJECTS = 40 };
extern bool gMultiplayerSuperBrakeOnPause;

float fSpeedMult[] = { 0.8f, 0.75f, 0.85f, 0.9f, 0.85f, 0.85f };
CVector vecDAMAGE_ENGINE_POS_BIG(-0.5f, -0.3f, 0.0f);
CVector vecDAMAGE_ENGINE_POS_SMALL(-0.1f, -0.1f, 0.0f);
CVector vecHunterGunPos(0.0f, 4.8f, -1.3f);
CVector vecHunterRocketPos(2.5f, 1.0f, -0.5f);
CVector vecSeaSparrowGunPos(-0.5f, 2.4f, -0.785f);
float HELI_ROTOR_DOTPROD_LIMIT = 0.95f;
float CAR_BALANCE_MULT = 0.3f;
uint8 CAutomobile::m_sAllTaxiLights = false;
float fTrainKillSpeed = 0.00001f; // squared; name ours
CVector vecHeadLightColour(0.86f, 0.82f, 1.0f);
CVector vecTaxiLightColour(1.0f, 1.0f, 0.5f);
extern float fWheelspinOnGround, fWheelspinInAir, fWheelspinRise, fWheelspinDecay;

static RslObject *
SetVehicleElementVisibilityCB(RslObject *object, void *data)
{
	uint32 flags = (uintptr)data;
	if ((CVisibilityComponents::GetElementId((RslElement *)object) & (ELEMENT_FLAG_OK | ELEMENT_FLAG_DAM)) == flags)
		RslElementSetFlags((RslElement *)object, 4);
	else
		RslElementSetFlags((RslElement *)object, 0);
	return object;
}

static RslObject *
GetCurrentElementObjectCB(RslObject *object, void *data)
{
	if (RslElementGetFlags((RslElement *)object) & 4)
		*(RslObject **)data = object;
	return object;
}

CAutomobile::CAutomobile(int32 id, uint8 CreatedBy) : CVehicle(CreatedBy)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(id);
	int32 handlingId = mi->m_handlingId;
	m_vehType = VEHICLE_TYPE_CAR;
	m_fFireBlowUpTimer = 0.0f;
	m_doingBurnout = 0;
	if (m_sAllTaxiLights)
		bTaxiLight = true;
	else
		bTaxiLight = false;
	bFixedColour = false;
	bBigWheels = false;
	bWaterTight = false;

	SetModelIndex(id);

	switch (id) {
	case MI_ANGEL:
	case MI_FREEWAY:
	case MI_AVENGER:
	case MI_HUNTER: m_nRadioStation = RADIO_LIPS_106; break;
	case MI_RCBANDIT:
	case MI_RCRAIDER:
	case MI_RCGOBLIN:
	case MI_TOYZ:
	case MI_RCBARON:
	case MI_CADDY:
	case MI_BAGGAGE: m_nRadioStation = RADIO_OFF; break;
	}

	pHandling = pmod_HandlingManager->GetHandlingData((uint8)handlingId);
	pFlyingHandling = pmod_HandlingManager->GetFlyingPointer(handlingId);

	m_auto_unused1 = 20.0f;
	unk_614 = 0;
	unk_618 = 0;
	m_auto_unused2 = 0;

	mi->ChooseVehicleColour(m_currentColour1, m_currentColour2);

	if (pHandling->Flags & HANDLING_IS_VAN)
		bIsVan = true;
	else
		bIsVan = false;
	if (pHandling->Flags & HANDLING_IS_BIG)
		bIsBig = true;
	else
		bIsBig = false;
	if (pHandling->Flags & HANDLING_IS_BUS)
		bIsBus = true;
	else
		bIsBus = false;
	if (pHandling->Flags & HANDLING_IS_LOW)
		bLowVehicle = true;
	else
		bLowVehicle = false;

	// Doors
	if (bIsBus) {
		Doors[DOOR_FRONT_LEFT].Init(-HALFPI, 0.0f, 0, 2);
		Doors[DOOR_FRONT_RIGHT].Init(0.0f, HALFPI, 1, 2);
	} else {
		Doors[DOOR_FRONT_LEFT].Init(-PI * 0.4f, 0.0f, 0, 2);
		Doors[DOOR_FRONT_RIGHT].Init(0.0f, PI * 0.4f, 1, 2);
	}
	if (bIsVan) {
		Doors[DOOR_REAR_LEFT].Init(-HALFPI, 0.0f, 1, 2);
		Doors[DOOR_REAR_RIGHT].Init(0.0f, HALFPI, 0, 2);
	} else {
		Doors[DOOR_REAR_LEFT].Init(-PI * 0.4f, 0.0f, 0, 2);
		Doors[DOOR_REAR_RIGHT].Init(0.0f, PI * 0.4f, 1, 2);
	}
	if (pHandling->Flags & HANDLING_REV_BONNET)
		Doors[DOOR_BONNET].Init(-PI * 0.3f, 0.0f, 1, 0);
	else
		Doors[DOOR_BONNET].Init(0.0f, PI * 0.3f, 1, 0);
	if (pHandling->Flags & HANDLING_HANGING_BOOT)
		Doors[DOOR_BOOT].Init(-PI * 0.4f, 0.0f, 0, 0);
	else if (pHandling->Flags & HANDLING_TAILGATE_BOOT)
		Doors[DOOR_BOOT].Init(0.0f, HALFPI, 1, 0);
	else
		Doors[DOOR_BOOT].Init(-PI * 0.3f, 0.0f, 1, 0);
	if (pHandling->Flags & HANDLING_NO_DOORS) {
		Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_MISSING);
		Damage.SetDoorStatus(DOOR_FRONT_RIGHT, DOOR_STATUS_MISSING);
		Damage.SetDoorStatus(DOOR_REAR_LEFT, DOOR_STATUS_MISSING);
		Damage.SetDoorStatus(DOOR_REAR_RIGHT, DOOR_STATUS_MISSING);
	}

	for (int32 i = 0; i < 6; i++)
		m_randomValues[i] = CGeneral::GetRandomNumberInRange(-0.15f, 0.15f);

	m_fMass = pHandling->GetMass();
	m_fTurnMass = pHandling->GetTurnMass();
	m_vecCentreOfMass = pHandling->CentreOfMass;
	if (pHandling->fDragMult > 0.01f)
		m_fAirResistance = pHandling->fDragMult * 0.0005f;
	else
		m_fAirResistance = pHandling->fDragMult;
	m_fElasticity = 0.05f;
	m_fBuoyancy = pHandling->fBuoyancy;

	m_fOrientation = m_fPlaneSteer = 0.0f;

	m_nBusDoorTimerEnd = 0;
	m_nBusDoorTimerStart = 0;

	m_fSteerAngle = 0.0f;
	m_fGasPedal = 0.0f;
	m_fBrakePedal = 0.0f;
	m_pSetOnFireEntity = nil;
	m_fGasPedalAudio = 0.0f;
	bNotDamagedUpsideDown = false;
	bMoreResistantToDamage = false;
	bTankDetonateCars = true;
	bStuckInSand = false;
	bHeliDestroyed = false;
	m_fVelocityChangeForAudio = 0.0f;
	m_hydraulicState = 0;

	for (int32 i = 0; i < 4; i++) {
		m_aGroundPhysical[i] = nil;
		m_aGroundOffset[i] = CVector(0.0f, 0.0f, 0.0f);
		m_aSuspensionSpringRatio[i] = 1.0f;
		m_aSuspensionSpringRatioPrev[i] = 1.0f;
		m_aWheelTimer[i] = 0.0f;
		m_aWheelRotation[i] = 0.0f;
		m_aWheelSpeed[i] = 0.0f;
		m_aWheelState[i] = WHEEL_STATE_NORMAL;
		m_aWheelSkidmarkType[i] = 0;
		m_aWheelSkidmarkBloody[i] = false;
	}

	m_nWheelsOnGround = 0;
	m_nDriveWheelsOnGround = 0;
	m_nDriveWheelsOnGroundPrev = 0;
	m_fHeightAboveRoad = 0.0f;
	m_fTraction = 1.0f;
	m_fTireTemperature = 1.0f;

	SetupSuspensionLines();

	SetStatus(STATUS_SIMPLE);
	SetUseCollisionRecords(true);

	m_nNumPassengers = 0;

	m_bombType = CARBOMB_NONE;
	bUnk678_44 = false;
	m_pBombRigger = nil;

	if (m_nDoorLock == CARLOCK_UNLOCKED && (id == MI_POLICE || id == MI_ENFORCER || id == MI_RHINO))
		m_nDoorLock = CARLOCK_LOCKED_INITIALLY;

	m_fCarGunLR = 0.0f;
	m_fCarGunUD = 0.05f;
	m_fPropellerRotation = 0.0f;
	m_fHeliOrientation = -1.0f;
	m_weaponDoorTimerLeft = m_weaponDoorTimerRight = 0.0f;

	if (GetModelIndex() == MI_DODO) {
		RslElementSetFlags((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_LF]), 0);
		CMatrix mat1;
		mat1.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_RF]), false);
		CMatrix mat2(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_LF]));
		CVector pos = mat2.GetPosition();
		pos.y = 0.0f;
		pos.x += 0.1f;
		mat1.Translate(pos);
		mat1.UpdateRW();
	} else if (GetModelIndex() == MI_HUNTER) {
		RslElementSetFlags((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_LB]), 0);
		RslElementSetFlags((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_RB]), 0);
	} else if (pHandling->Flags & HANDLING_IS_HELI) {
		RslElementSetFlags((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_LF]), 0);
		RslElementSetFlags((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_RF]), 0);
		RslElementSetFlags((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_LB]), 0);
		RslElementSetFlags((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_RB]), 0);
	} else if (GetModelIndex() == MI_RHINO) {
		bExplosionProof = true;
		bBulletProof = true;
	}
	unk_2A3 = -1;
}

void
CAutomobile::SetModelIndex(uint32 id)
{
	CVehicle::SetModelIndex(id);
	SetupModelNodes();
}

void
CAutomobile::SetupModelNodes()
{
	for (int i = 0; i < NUM_CAR_NODES; i++)
		m_aCarNodes[i] = nil;
	CElementGroupModelInfo::FillNodeArray((RslElementGroup *)m_rslObject, m_aCarNodes);
}

void
CAutomobile::SetupSuspensionLines()
{
	int16 i;
	CVector posn;
	CVehicleModelInfo *mi = GetModelInfo();
	CColModel *colModel = mi->GetColModel();
	bool newLines = false;

	if (colModel->lines == nil) {
		colModel->numLines = 4;
		colModel->lines = new CColLine[4];
		newLines = true;
	}

	// Each suspension line starts at the uppermost wheel position
	// and extends down to the lowermost point on the tyre
	for (i = 0; i < 4; i++) {
		mi->GetWheelPosn(i, posn);
		m_aWheelPosition[i] = posn.z;

		// uppermost wheel position
		posn.z += pHandling->fSuspensionUpperLimit;
		colModel->lines[i].p0 = posn;

		// lowermost wheel position, lowest point on tyre
		float upper = pHandling->fSuspensionUpperLimit;
		float lower = pHandling->fSuspensionLowerLimit;
		float scale = mi->m_wheelScale;
		posn.z += lower - upper - scale * 0.5f;
		colModel->lines[i].p1 = posn;

		// this is length of the spring at rest
		m_aSuspensionSpringLength[i] = pHandling->fSuspensionUpperLimit - pHandling->fSuspensionLowerLimit;
		m_aSuspensionLineLength[i] = colModel->lines[i].p0.z - colModel->lines[i].p1.z;
	}

	// Compress spring somewhat to get normal height on road
	float radius = m_aSuspensionSpringLength[0] * (1.0f - 1.0f / (4.0f * pHandling->fSuspensionForceLevel));
	m_fHeightAboveRoad = radius - colModel->lines[0].p0.z + mi->m_wheelScale * 0.5f;
	for (i = 0; i < 4; i++)
		m_aWheelPosition[i] = mi->m_wheelScale * 0.5f - m_fHeightAboveRoad;

	// adjust col model to include suspension lines
	if (colModel->boundingBox.min.z > colModel->lines[0].p1.z)
		colModel->boundingBox.min.z = colModel->lines[0].p1.z;
	float minRadius = colModel->boundingBox.min.Magnitude();
	float maxRadius = colModel->boundingBox.max.Magnitude();
	radius = MaxF(maxRadius, minRadius);
	if (colModel->boundingSphere.radius < radius)
		colModel->boundingSphere.radius = radius;

	if (GetModelIndex() == MI_RCBANDIT) {
		colModel->boundingSphere.radius = 2.0f;
		for (i = 0; i < colModel->numSpheres; i++)
			colModel->spheres[i].radius = 0.3f;
	}

	// lift the collision spheres of low cars off the ground
	if (pHandling->Flags & 0x10000000 && newLines) {
		float minZ = 0.25f - m_fHeightAboveRoad;
		for (int32 i = 0; i < colModel->numSpheres; i++) {
			if (colModel->spheres[i].center.z - colModel->spheres[i].radius < minZ) {
				if (colModel->spheres[i].radius > 0.4f)
					colModel->spheres[i].radius = MaxF(colModel->spheres[i].center.z - minZ, 0.4f);
				colModel->spheres[i].center.z = minZ + colModel->spheres[i].radius;
			}
		}
	}
}

#define HYDRAULIC_UPPER_EXT (-0.16f)
#define HYDRAULIC_LOWER_EXT (0.16f)

void
CAutomobile::HydraulicControl()
{
	float upperLimit;
	float wheelPositions[4];
	CVector pos;
	float suspChange[4];
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex());
	CColModel *normalColModel = mi->GetColModel();
	float wheelRadius = mi->m_wheelScale * 0.5f;
	CPlayerInfo *playerInfo = &CWorld::Players[CWorld::PlayerInFocus];

	if (GetStatus() != STATUS_PLAYER) {
		// reset hydraulics for non-player cars
		if (!bUsingSpecialColModel)
			return;
		CColModel *specialColModel = &playerInfo->m_ColModel;
		if (specialColModel) // this is always true
			for (uint16 i = 0; i < 4; i++)
				wheelPositions[i] =
					specialColModel->lines[i].p0.z - m_aSuspensionSpringRatio[i] * m_aSuspensionLineLength[i];
		for (uint16 i = 0; i < 4; i++) {
			m_aSuspensionSpringLength[i] = pHandling->fSuspensionUpperLimit - pHandling->fSuspensionLowerLimit;
			m_aSuspensionLineLength[i] = normalColModel->lines[i].p0.z - normalColModel->lines[i].p1.z;
			m_aSuspensionSpringRatio[i] =
				(normalColModel->lines[i].p0.z - wheelPositions[i]) / m_aSuspensionLineLength[i];
			if (m_aSuspensionSpringRatio[i] > 1.0f)
				m_aSuspensionSpringRatio[i] = 1.0f;
		}

		if (m_hydraulicState == 0)
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
		else if (m_hydraulicState >= 100)
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);

		if (playerInfo->m_pVehicleEx == this)
			playerInfo->m_pVehicleEx = 0;
		bUsingSpecialColModel = false;
		m_hydraulicState = 0;
		return;
	}

	// Player car
	uint16 i;
	float normalUpperLimit = pHandling->fSuspensionUpperLimit;
	float normalLowerLimit = pHandling->fSuspensionLowerLimit;
	float extendedUpperLimit = normalUpperLimit - 0.2f;
	float extendedLowerLimit = normalLowerLimit - 0.2f;
	float normalSpringLength = normalUpperLimit - normalLowerLimit;
	float extendedSpringLength = extendedUpperLimit - extendedLowerLimit;

	if (!bUsingSpecialColModel) {
		// Init special col model
		if (playerInfo->m_pVehicleEx && playerInfo->m_pVehicleEx != this)
			playerInfo->m_pVehicleEx->bUsingSpecialColModel = false;
		playerInfo->m_pVehicleEx = this;
		playerInfo->m_ColModel = *normalColModel;
		bUsingSpecialColModel = true;
		CColModel *specialColModel = &playerInfo->m_ColModel;

		if (m_fVelocityChangeForAudio > 0.1f)
			m_hydraulicState = 20;
		else {
			m_hydraulicState = 0;
			normalUpperLimit += HYDRAULIC_UPPER_EXT;
			normalLowerLimit += HYDRAULIC_LOWER_EXT;
			normalSpringLength = normalUpperLimit - normalLowerLimit;
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
		}

		// Setup suspension
		for (i = 0; i < 4; i++) {
			wheelPositions[i] =
				normalColModel->lines[i].p0.z - m_aSuspensionSpringRatio[i] * m_aSuspensionLineLength[i];
			mi->GetWheelPosn(i, pos);
			pos.z += normalUpperLimit;
			specialColModel->lines[i].p0 = pos;
			pos.z -= normalSpringLength + wheelRadius;
			specialColModel->lines[i].p1 = pos;
			m_aSuspensionSpringLength[i] = normalSpringLength;
			m_aSuspensionLineLength[i] = normalSpringLength + wheelRadius;

			if (m_aSuspensionSpringRatio[i] < 1.0f) {
				m_aSuspensionSpringRatio[i] =
					(specialColModel->lines[i].p0.z - wheelPositions[i]) / m_aSuspensionLineLength[i];
				if (m_aSuspensionSpringRatio[i] > 1.0f)
					m_aSuspensionSpringRatio[i] = 1.0f;
			}
		}
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);

		// Adjust col model
		mi->GetWheelPosn(0, pos);
		float minz = pos.z + extendedLowerLimit - wheelRadius;
		if (minz < specialColModel->boundingBox.min.z)
			specialColModel->boundingBox.min.z = minz;
		float radius =
			Sqrt(Max(specialColModel->boundingBox.min.MagnitudeSqr(), specialColModel->boundingBox.max.MagnitudeSqr()));
		if (specialColModel->boundingSphere.radius < radius)
			specialColModel->boundingSphere.radius = radius;
		return;
	}

	if (playerInfo->m_WBState != WBSTATE_PLAYING)
		return;

	bool setPrevRatio = false;
	CColModel *specialColModel = &playerInfo->m_ColModel;
	if (m_hydraulicState < 20 && m_fVelocityChangeForAudio > 0.2f) {
		if (m_hydraulicState == 0) {
			m_hydraulicState = 20;
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
			setPrevRatio = true;
		} else
			m_hydraulicState++;
	} else if (m_hydraulicState != 0 && m_hydraulicState < 21 && m_fVelocityChangeForAudio < 0.1f) {
		m_hydraulicState--;
		if (m_hydraulicState == 0)
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
	}

	if (CPad::GetPad(0)->HornJustDown()) {
		// Switch between normal and extended
		if (m_hydraulicState < 100)
			m_hydraulicState = 100;
		else if (m_fVelocityChangeForAudio > 0.1f)
			m_hydraulicState = 20;
		else
			m_hydraulicState = 0;

		if (m_hydraulicState >= 100) {
			// Reset suspension to extended
			for (i = 0; i < 4; i++) {
				wheelPositions[i] =
					specialColModel->lines[i].p0.z - m_aSuspensionSpringRatio[i] * m_aSuspensionLineLength[i];
				mi->GetWheelPosn(i, pos);
				pos.z += extendedUpperLimit;
				specialColModel->lines[i].p0 = pos;
				pos.z -= extendedSpringLength + wheelRadius;
				specialColModel->lines[i].p1 = pos;
				m_aSuspensionSpringLength[i] = extendedSpringLength;
				m_aSuspensionLineLength[i] = extendedSpringLength + wheelRadius;

				if (m_aSuspensionSpringRatio[i] < 1.0f) {
					m_aSuspensionSpringRatio[i] =
						(specialColModel->lines[i].p0.z - wheelPositions[i]) / m_aSuspensionLineLength[i];
					if (m_aSuspensionSpringRatio[i] > 1.0f)
						m_aSuspensionSpringRatio[i] = 1.0f;
				}

				setPrevRatio = true;
			}
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
		} else {
			if (m_hydraulicState == 0) {
				normalUpperLimit += HYDRAULIC_UPPER_EXT;
				normalLowerLimit += HYDRAULIC_LOWER_EXT;
				normalSpringLength = normalUpperLimit - normalLowerLimit;
			}

			// Reset suspension to normal
			for (i = 0; i < 4; i++) {
				wheelPositions[i] =
					specialColModel->lines[i].p0.z - m_aSuspensionSpringRatio[i] * m_aSuspensionLineLength[i];
				mi->GetWheelPosn(i, pos);
				pos.z += normalUpperLimit;
				specialColModel->lines[i].p0 = pos;
				pos.z -= normalSpringLength + wheelRadius;
				specialColModel->lines[i].p1 = pos;
				m_aSuspensionSpringLength[i] = normalSpringLength;
				m_aSuspensionLineLength[i] = normalSpringLength + wheelRadius;

				if (m_aSuspensionSpringRatio[i] < 1.0f) {
					m_aSuspensionSpringRatio[i] =
						(specialColModel->lines[i].p0.z - wheelPositions[i]) / m_aSuspensionLineLength[i];
					if (m_aSuspensionSpringRatio[i] > 1.0f)
						m_aSuspensionSpringRatio[i] = 1.0f;
				}
			}
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
		}
	} else {
		float maxDelta = 0.0f;
		float leftRight = CPad::GetPad(0)->GetCarGunLeftRight(false);
		float upDown = CPad::GetPad(0)->GetCarGunUpDown();
		float right = leftRight / 128.0f;
		float front = upDown / -128.0f;
		float rear = upDown / 128.0f;
		suspChange[CARWHEEL_FRONT_LEFT] = MaxR(front - right, 0.0f);
		suspChange[CARWHEEL_REAR_LEFT] = MaxR(rear - right, 0.0f);
		suspChange[CARWHEEL_FRONT_RIGHT] = MaxR(front + right, 0.0f);
		suspChange[CARWHEEL_REAR_RIGHT] = MaxR(rear + right, 0.0f);

		if (m_hydraulicState >= 100) {
			if (m_hydraulicState < 104)
				m_hydraulicState++;

			if (m_fVelocityChangeForAudio < 0.1f) {
				normalUpperLimit += HYDRAULIC_UPPER_EXT;
				normalLowerLimit += HYDRAULIC_LOWER_EXT;
				normalSpringLength = normalUpperLimit - normalLowerLimit;
			}

			// Set suspension
			for (i = 0; i < 4; i++) {
				if (suspChange[i] > 1.0f)
					suspChange[i] = 1.0f;

				upperLimit = extendedUpperLimit + suspChange[i] * (normalUpperLimit - extendedUpperLimit);
				float springLength = extendedSpringLength + suspChange[i] * (normalSpringLength - extendedSpringLength);

				wheelPositions[i] =
					specialColModel->lines[i].p0.z - m_aSuspensionSpringRatio[i] * m_aSuspensionLineLength[i];
				mi->GetWheelPosn(i, pos);
				pos.z += upperLimit;
				specialColModel->lines[i].p0 = pos;
				pos.z -= springLength + wheelRadius;
				float delta = pos.z - specialColModel->lines[i].p1.z;
				if (Abs(delta) > Abs(maxDelta))
					maxDelta = delta;
				specialColModel->lines[i].p1 = pos;
				m_aSuspensionSpringLength[i] = springLength;
				m_aSuspensionLineLength[i] = springLength + wheelRadius;

				if (m_aSuspensionSpringRatio[i] < 1.0f) {
					m_aSuspensionSpringRatio[i] =
						(specialColModel->lines[i].p0.z - wheelPositions[i]) / m_aSuspensionLineLength[i];
					if (m_aSuspensionSpringRatio[i] > 1.0f)
						m_aSuspensionSpringRatio[i] = 1.0f;
				}
			}
		} else {
			// Lowered, move wheels up
			if (m_hydraulicState == 0) {
				normalUpperLimit += HYDRAULIC_UPPER_EXT;
				normalLowerLimit += HYDRAULIC_LOWER_EXT;
				normalSpringLength = normalUpperLimit - normalLowerLimit;
			}

			// Set suspension
			for (i = 0; i < 4; i++) {
				if (suspChange[i] > 1.0f)
					suspChange[i] = 1.0f;

				upperLimit = normalUpperLimit + suspChange[i] * (extendedUpperLimit - normalUpperLimit);
				float springLength = normalSpringLength + suspChange[i] * (extendedSpringLength - normalSpringLength);

				wheelPositions[i] =
					specialColModel->lines[i].p0.z - m_aSuspensionSpringRatio[i] * m_aSuspensionLineLength[i];
				mi->GetWheelPosn(i, pos);
				pos.z += upperLimit;
				specialColModel->lines[i].p0 = pos;
				pos.z -= springLength + wheelRadius;
				float delta = pos.z - specialColModel->lines[i].p1.z;
				if (AbsRef(delta) > Abs(maxDelta))
					maxDelta = delta;
				specialColModel->lines[i].p1 = pos;
				m_aSuspensionSpringLength[i] = springLength;
				m_aSuspensionLineLength[i] = springLength + wheelRadius;

				if (m_aSuspensionSpringRatio[i] < 1.0f) {
					m_aSuspensionSpringRatio[i] =
						(specialColModel->lines[i].p0.z - wheelPositions[i]) / m_aSuspensionLineLength[i];
					if (m_aSuspensionSpringRatio[i] > 1.0f)
						m_aSuspensionSpringRatio[i] = 1.0f;
				}
			}
		}

		float limitDiff = extendedLowerLimit - normalLowerLimit;
		if (limitDiff != 0.0f && Abs(maxDelta / limitDiff) > 0.01f) {
			maxDelta = (limitDiff + maxDelta) * 0.5f / limitDiff;
			if (maxDelta < 0.0f)
				maxDelta = 0.0f;
			else if (maxDelta > 1.0f)
				maxDelta = 1.0f;
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_3, maxDelta);
			if (maxDelta < 0.4f || maxDelta > 0.6f)
				setPrevRatio = true;
			if (maxDelta < 0.25f)
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_2, 0.0f);
			else if (maxDelta > 0.75f)
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
		}
	}

	if (setPrevRatio)
		for (i = 0; i < 4; i++) {
			// wheel radius in relation to suspension line
			float radius = 1.0f - m_aSuspensionSpringLength[i] / m_aSuspensionLineLength[i];
			m_aSuspensionSpringRatioPrev[i] = (m_aSuspensionSpringRatio[i] - radius) / (1.0f - radius);
		}
}

void
CAutomobile::GetComponentWorldPosition(int32 component, CVector &pos)
{
	if (m_aCarNodes[component]) {
		RslMatrix *ltm = RslNodeGetLTM(m_aCarNodes[component]);
		RslV3 &p = ltm->pos;
		CVector v;
		v.x = p.x;
		v.y = p.y;
		v.z = p.z;
		pos = v;
	} else
		debug("CarNode missing: %d %d\n", GetModelIndex(), component);
}

bool
CAutomobile::IsComponentPresent(int32 component)
{
	return m_aCarNodes[component] != nil;
}

void
CAutomobile::SetComponentRotation(int32 component, CVector rotation)
{
	CMatrix mat(RslNodeGetMatrix(m_aCarNodes[component]));
	CVector pos = mat.GetPosition();
	//! @bug all these set the whole matrix
	mat.SetRotateX(DEGTORAD(rotation.x));
	mat.SetRotateY(DEGTORAD(rotation.y));
	mat.SetRotateZ(DEGTORAD(rotation.z));
	mat.Translate(pos);
	mat.UpdateRW();
}

void
CAutomobile::OpenDoor(int32 component, eDoors door, float openRatio)
{
	if (m_aCarNodes[component] == nil)
		return;
	CMatrix mat(RslNodeGetMatrix(m_aCarNodes[component]));
	CVector pos = mat.GetPosition();
	float axes[3] = { 0.0f, 0.0f, 0.0f };
	bool wasClosed = false;

	if (Doors[door].IsClosed()) {
		// enable angle cull for closed doors
		RslNodeForAllObjects(
			m_aCarNodes[component], CVehicleModelInfo::ClearElementFlagCB, (void *)ELEMENT_FLAG_NOCULL);
		wasClosed = true;
	}

	Doors[door].Open(openRatio);

	if (wasClosed && Doors[door].GetAngle() != Doors[door].RetAngleWhenClosed()) {
		// door opened
		HideAllComps();
		// turn off angle cull for swinging door
		RslNodeForAllObjects(m_aCarNodes[component], CVehicleModelInfo::SetElementFlagCB, (void *)ELEMENT_FLAG_NOCULL);
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_DOOR_OPEN_BONNET + door, 0.0f);
	}

	if (!wasClosed && openRatio == 0.0f) {
		// door closed
		if (Damage.GetDoorStatus(door) == DOOR_STATUS_SWINGING)
			Damage.SetDoorStatus(door, DOOR_STATUS_OK); // huh?
		ShowAllComps();
		if (component != CAR_DOOR_LR || IsDoorReady(DOOR_REAR_RIGHT))
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_DOOR_CLOSE_BONNET + door, 0.0f);
	}

	axes[Doors[door].GetAxis()] = Doors[door].GetAngle();
	mat.SetRotate(axes[0], axes[1], axes[2]);
	mat.Translate(pos);
	mat.UpdateRW();
}

static inline void
ProcessDoorOpenAnimation(CAutomobile *car, uint32 component, eDoors door, float time, float start, float end)
{
	if (time > start && time < end) {
		float ratio = (time - start) / (end - start);
		if (car->Doors[door].GetAngleOpenRatio() < ratio)
			car->OpenDoor(component, door, ratio);
	} else if (time > end)
		car->OpenDoor(component, door, 1.0f);
}

static inline void
ProcessDoorCloseAnimation(CAutomobile *car, uint32 component, eDoors door, float time, float start, float end)
{
	if (time > start && time < end) {
		float ratio = 1.0f - (time - start) / (end - start);
		if (car->Doors[door].GetAngleOpenRatio() > ratio)
			car->OpenDoor(component, door, ratio);
	} else if (time > end)
		car->OpenDoor(component, door, 0.0f);
}

static inline void
ProcessDoorOpenCloseAnimation(
	CAutomobile *car, uint32 component, eDoors door, float time, float start, float openEnd, float mid, float end)
{
	if (time < mid && time > start) {
		float ratio = (time - start) / (openEnd - start);
		if (car->Doors[door].GetAngleOpenRatio() < ratio)
			car->OpenDoor(component, door, ratio);
	} else if (time > mid && time < end) {
		float ratio = 1.0f - (time - mid) / (end - mid);
		if (car->Doors[door].GetAngleOpenRatio() > ratio)
			car->OpenDoor(component, door, ratio);
	} else if (time > end)
		car->OpenDoor(component, door, 0.0f);
}

// the doors of vans and coaches follow the animation without looking at the current angle
//! MAYBE: this helper and the next one are ours, whether the original had them is not known
static inline void
ProcessVanDoorOpenAnimation(CAutomobile *car, uint32 component, eDoors door, float time, float start, float end)
{
	if (time > start && time < end)
		car->OpenDoor(component, door, (time - start) / (end - start));
	else if (time > end)
		car->OpenDoor(component, door, 1.0f);
}

static inline void
ProcessVanDoorCloseAnimation(CAutomobile *car, uint32 component, eDoors door, float time, float start, float end)
{
	if (time > start && time < end)
		car->OpenDoor(component, door, 1.0f - (time - start) / (end - start));
	else if (time > end)
		car->OpenDoor(component, door, 0.0f);
}

void
CAutomobile::ProcessOpenDoor(uint32 component, uint32 anim, float time)
{
	eDoors door;
	//! MAYBE: probably a macro in the original, it is written out for every animation here
	float openStart, openEnd, closeStart, closeEnd, openDuration, closeDuration, ratio;

	// both rear doors of a van move together
	if (bIsVan) {
		if (component == CAR_DOOR_RR &&
			(anim == ANIM_STD_VAN_OPEN_DOOR_REAR_RHS || anim == ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS) &&
			IsDoorReady(DOOR_REAR_LEFT))
			ProcessOpenDoor(CAR_DOOR_LR, anim, time);
		if (component == CAR_DOOR_LR &&
			(anim == ANIM_STD_VAN_OPEN_DOOR_REAR_LHS || anim == ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS) &&
			IsDoorReady(DOOR_REAR_RIGHT))
			ProcessOpenDoor(CAR_DOOR_RR, anim, time);
	}

	switch (component) {
	case CAR_DOOR_RF: door = DOOR_FRONT_RIGHT; break;
	case CAR_DOOR_LR: door = DOOR_REAR_LEFT; break;
	case CAR_DOOR_LF: door = DOOR_FRONT_LEFT; break;
	case CAR_DOOR_RR: door = DOOR_REAR_RIGHT; break;
	}

	if (IsDoorMissing(door))
		return;

	switch (anim) {
	case ANIM_STD_COACH_GET_OUT_LHS:
		openStart = 0.0f;
		openEnd = 0.3f;
		if (time > openStart && time < openEnd) {
			openDuration = openEnd - openStart;
			ratio = (time - openStart) / openDuration;
			OpenDoor(component, door, ratio);
		} else if (time > openEnd)
			OpenDoor(component, door, 1.0f);
		break;
	case ANIM_STD_COACH_GET_IN_LHS:
	case ANIM_STD_COACH_GET_IN_RHS:
		closeStart = 1.0f;
		closeEnd = 1.13f;
		if (time > closeStart && time < closeEnd) {
			closeDuration = closeEnd - closeStart;
			ratio = 1.0f - (time - closeStart) / closeDuration;
			if (Doors[door].GetAngleOpenRatio() > ratio)
				OpenDoor(component, door, ratio);
		} else if (time > closeEnd)
			OpenDoor(component, door, 0.0f);
		break;
	case ANIM_STD_VAN_OPEN_DOOR_REAR_LHS:
	case ANIM_STD_VAN_OPEN_DOOR_REAR_RHS:
		openStart = 0.37f;
		openEnd = 0.55f;
		if (time > openStart && time < openEnd) {
			openDuration = openEnd - openStart;
			ratio = (time - openStart) / openDuration;
			OpenDoor(component, door, ratio);
		} else if (time > openEnd)
			OpenDoor(component, door, 1.0f);
		break;
	case ANIM_STD_QUICKJACK:
	case ANIM_STD_CAR_OPEN_DOOR_LHS:
	case ANIM_STD_CAR_OPEN_DOOR_RHS:
		openStart = 0.41f;
		openEnd = 0.89f;
		if (time > openStart && time < openEnd) {
			openDuration = openEnd - openStart;
			ratio = (time - openStart) / openDuration;
			if (Doors[door].GetAngleOpenRatio() < ratio)
				OpenDoor(component, door, ratio);
		} else if (time > openEnd)
			OpenDoor(component, door, 1.0f);
		break;
	case ANIM_STD_COACH_OPEN_LHS:
	case ANIM_STD_COACH_OPEN_RHS:
		openStart = 0.66f;
		openEnd = 0.8f;
		if (time > openStart && time < openEnd) {
			openDuration = openEnd - openStart;
			ratio = (time - openStart) / openDuration;
			OpenDoor(component, door, ratio);
		} else if (time > openEnd)
			OpenDoor(component, door, 1.0f);
		break;
	case ANIM_STD_CAR_CLOSE_DOOR_LHS:
	case ANIM_STD_CAR_CLOSE_DOOR_LO_LHS:
	case ANIM_STD_CAR_CLOSE_DOOR_RHS:
	case ANIM_STD_CAR_CLOSE_DOOR_LO_RHS:
		closeStart = 0.2f;
		closeEnd = 0.63f;
		if (time > closeStart && time < closeEnd) {
			closeDuration = closeEnd - closeStart;
			ratio = 1.0f - (time - closeStart) / closeDuration;
			if (Doors[door].GetAngleOpenRatio() > ratio)
				OpenDoor(component, door, ratio);
		} else if (time > closeEnd)
			OpenDoor(component, door, 0.0f);
		break;
	case ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS:
	case ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS:
		openStart = 0.1f;
		openEnd = 0.4f;
		closeStart = 0.6f;
		closeEnd = 0.95f;
		if (time < closeStart && time > openStart) {
			openDuration = openEnd - openStart;
			ratio = (time - openStart) / openDuration;
			if (Doors[door].GetAngleOpenRatio() < ratio)
				OpenDoor(component, door, ratio);
		} else if (time > closeStart && time < closeEnd) {
			closeDuration = closeEnd - closeStart;
			ratio = 1.0f - (time - closeStart) / closeDuration;
			if (Doors[door].GetAngleOpenRatio() > ratio)
				OpenDoor(component, door, ratio);
		} else if (time > closeEnd)
			OpenDoor(component, door, 0.0f);
		break;
	case ANIM_STD_GETOUT_LHS:
	case ANIM_STD_GETOUT_LO_LHS:
	case ANIM_STD_GETOUT_RHS:
	case ANIM_STD_GETOUT_LO_RHS:
		openStart = 0.06f;
		openEnd = 0.43f;
		if (time > openStart && time < openEnd) {
			openDuration = openEnd - openStart;
			ratio = (time - openStart) / openDuration;
			if (Doors[door].GetAngleOpenRatio() < ratio)
				OpenDoor(component, door, ratio);
		} else if (time > openEnd)
			OpenDoor(component, door, 1.0f);
		break;
	case ANIM_STD_CAR_CLOSE_LHS:
	case ANIM_STD_CAR_CLOSE_RHS:
		closeStart = 0.35f;
		closeEnd = 0.5f;
		if (time > closeStart && time < closeEnd) {
			closeDuration = closeEnd - closeStart;
			ratio = 1.0f - (time - closeStart) / closeDuration;
			OpenDoor(component, door, ratio);
		} else if (time > closeEnd)
			OpenDoor(component, door, 0.0f);
		break;
	case ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS:
	case ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS:
		closeStart = 0.5f;
		closeEnd = 0.8f;
		if (time > closeStart && time < closeEnd) {
			closeDuration = closeEnd - closeStart;
			ratio = 1.0f - (time - closeStart) / closeDuration;
			OpenDoor(component, door, ratio);
		} else if (time > closeEnd)
			OpenDoor(component, door, 0.0f);
		break;
	case ANIM_STD_VAN_GET_OUT_REAR_LHS:
	case ANIM_STD_VAN_GET_OUT_REAR_RHS:
		openStart = 0.5f;
		openEnd = 0.6f;
		if (time > openStart && time < openEnd) {
			openDuration = openEnd - openStart;
			ratio = (time - openStart) / openDuration;
			OpenDoor(component, door, ratio);
		} else if (time > openEnd)
			OpenDoor(component, door, 1.0f);
		break;
	case ANIM_STD_CAR_PULL_OUT_PED_RHS:
	case ANIM_STD_CAR_PULL_OUT_PED_LO_RHS: OpenDoor(component, door, 1.0f); break;
	case ANIM_STD_NUM: OpenDoor(component, door, time); break;
	}
}

bool
CAutomobile::IsDoorReady(eDoors door)
{
	if (Doors[door].IsClosed() || IsDoorMissing(door))
		return true;
	int doorflag = 0;
	switch (door) {
	case DOOR_FRONT_LEFT: doorflag = CAR_DOOR_FLAG_LF; break;
	case DOOR_REAR_LEFT: doorflag = CAR_DOOR_FLAG_LR; break;
	case DOOR_FRONT_RIGHT: doorflag = CAR_DOOR_FLAG_RF; break;
	case DOOR_REAR_RIGHT: doorflag = CAR_DOOR_FLAG_RR; break;
	}
	return (m_nGettingInFlags & doorflag) == 0;
}

bool
CAutomobile::IsDoorFullyOpen(eDoors door)
{
	if (Doors[door].IsFullyOpen() || IsDoorMissing(door))
		return true;
	return false;
}

bool
CAutomobile::IsDoorClosed(eDoors door)
{
	return Doors[door].IsClosed() != 0;
}

bool
CAutomobile::IsDoorMissing(eDoors door)
{
	uint8 status = Damage.GetDoorStatus(door);
	return status == DOOR_STATUS_MISSING;
}

bool
CAutomobile::IsOpenTopCar()
{
	if (GetModelIndex() == MI_STINGER || GetModelIndex() == -972 && m_aExtras[0] != 0 && m_aExtras[1] != 0 ||
		GetModelIndex() == MI_STALLION && m_aExtras[0] != 0 && m_aExtras[1] != 0)
		return true;
	return false;
}

void
CAutomobile::dmgDrawCarCollidingParticles(const CVector &pos, float amount)
{
	int n;

	if (!GetIsOnScreen())
		return;

	n = (int)amount;
	CVector speed = FindPlayerSpeed(); // unused
	CVector v1;

	int numSparks = n / 20 + 4;
	numSparks &= 0x1F;
	for (int32 i = 0; i < numSparks; i++) {
		CVector v2;
		CVector &vec = v2; // the original has the address in a register, for z and for the dust
		v2.x = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
		v2.y = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
		vec.z = 0.006f;
		v1 = v2;
		CParticle::AddParticle(PARTICLE_SPARK_SMALL, pos, v1);
	}

	int num = n / 20 + 2;
	if (num > 15)
		num = 15;
	for (int32 i = 0; i < num; i++) {
		CVector v2 = pos;
		CVector &vec = v2;
		v2.x += CGeneral::GetRandomNumberInRange(-1.2f, 1.2f);
		v2.y += CGeneral::GetRandomNumberInRange(-1.2f, 1.2f);
		v1 = v2;
		v2.x = 0.0f;
		v2.y = 0.0f;
		v2.z = 0.0f;
		CParticle::AddParticle(PARTICLE_CARCOLLISION_DUST, v1, vec, nil, 0.5f);
	}

	num = n / 50 + 1;
	if (num > 10)
		num = 10;
	RslRGBA col = CVehicleModelInfo::mspInfo->vehicleColourTable[m_currentColour1];
	for (int32 i = 0; i < num; i++) {
		v1.x = CGeneral::GetRandomNumberInRange(-0.25f, 0.25f);
		v1.y = CGeneral::GetRandomNumberInRange(-0.25f, 0.25f);
		v1.z = CGeneral::GetRandomNumberInRange(0.1f, 0.25f);
		int frame = CGeneral::GetRandomNumberInRange(0, 4);
		int rotSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
		CParticle::AddParticle(
			PARTICLE_CAR_DEBRIS, pos, v1, nil, CGeneral::GetRandomNumberInRange(0.02f, 0.08f), col, rotSpeed, 0, frame);
	}
}

void
CAutomobile::VehicleDamage(float impulse, uint16 damagedPiece)
{
	float damageMultiplier = 0.333f;

	if (impulse == 0.0f) {
		impulse = m_fDamageImpulse;
		damagedPiece = m_nDamagePieceType;
		damageMultiplier = 1.0f;
	}

	if (GetStatus() == STATUS_PLAYER && CStats::GetPercentageProgress() >= 100.0f)
		impulse *= 0.5f;

	CVector pos(0.0f, 0.0f, 0.0f);
	int32 oldLightStatus[4];

	if (!bCanBeDamaged)
		return;

	if (m_pDamageEntity && m_pDamageEntity->IsPed() && ((CPed *)m_pDamageEntity)->bIsStanding) {
		CPed *ped = (CPed *)m_pDamageEntity;
		float speed = DotProduct(ped->m_vecAnimMoveDelta.y * ped->GetForward(), m_vecDamageNormal);
		if (speed < 0.0f)
			impulse = MaxR(impulse + speed * ped->m_fMass, 0.0f);
	}

	// damage flipped over car
	if (GetUp().z < 0.0f && this != FindPlayerVehicle()) {
		if (bNotDamagedUpsideDown || bIsInWater)
			return;
		if (GetStatus() != STATUS_WRECKED)
			m_fHealth = MaxR(m_fHealth - 4.0f * CTimer::GetTimeStep(), 0.0f);
	}

	float minImpulse = 25.0f;
	if (m_modelIndex == MI_RCRAIDER || m_modelIndex == MI_RCGOBLIN)
		minImpulse = 1.0f;
	if (impulse > minImpulse && GetStatus() != STATUS_WRECKED) {
		if (bIsLawEnforcer && FindPlayerVehicle()) {
			CEntity *pEntity = m_pDamageEntity;
			if (pEntity == FindPlayerVehicle() && GetStatus() != STATUS_ABANDONED &&
				m_vecMoveSpeed.Magnitude() <= FindPlayerVehicle()->m_vecMoveSpeed.Magnitude() &&
				FindPlayerVehicle()->m_vecMoveSpeed.Magnitude() > 0.1f)
				FindPlayerPed()->SetWantedLevelNoDrop(1);
		}

		if (GetStatus() == STATUS_PLAYER && impulse > 50.0f) {
			uint8 freq = Min(250.0f, impulse * 800.0f / m_fMass + 100.0f);
			uint16 dur = 40000 / freq;
			CPad::GetPad(0)->StartShake(dur, freq);
		}

		if (GetStatus() != STATUS_PLAYER && bOnlyDamagedByPlayer) {
			CEntity *pPed = m_pDamageEntity;
			if (pPed != FindPlayerPed()) {
				CEntity *pVehicle = m_pDamageEntity;
				if (pVehicle != FindPlayerVehicle())
					return;
			}
		}

		if (m_pDamageEntity && m_pDamageEntity->IsVehicle()) {
			m_pLastDamageEntity = m_pDamageEntity;
			m_nLastWeaponDamage = WEAPONTYPE_RAMMEDBYCAR;
		}

		if (bCollisionProof)
			return;

		if (m_pDamageEntity && m_pDamageEntity->IsBuilding() && DotProduct(m_vecDamageNormal, GetUp()) > 0.6f)
			return;

		float impulseOver = impulse - minImpulse;
		for (int32 i = 0; i < 4; i++)
			oldLightStatus[i] = Damage.GetLightStatus((eLights)i);

		if (GetUp().z > 0.0f || m_vecMoveSpeed.MagnitudeSqr() > 0.1f) {
			float impulseMult = 4.0f;
			if (bMoreResistantToDamage)
				impulseMult = 0.5f;

			switch (damagedPiece) {
			case CAR_PIECE_BUMP_FRONT:
				GetComponentWorldPosition(CAR_BUMP_FRONT, pos);
				dmgDrawCarCollidingParticles(pos, impulse * damageMultiplier);
				if (Damage.ApplyDamage(
						COMPONENT_BUMPER_FRONT, impulse * impulseMult, pHandling->GetCollisionDamageMultiplier()))
					SetBumperDamage(CAR_BUMP_FRONT, VEHBUMPER_FRONT);
				if (m_aCarNodes[CAR_BONNET] && Damage.GetPanelStatus(VEHBUMPER_FRONT) == PANEL_STATUS_MISSING) {
				case CAR_PIECE_BONNET:
					GetComponentWorldPosition(CAR_BONNET, pos);
					dmgDrawCarCollidingParticles(pos, impulse * damageMultiplier);
					if (CEntity::GetModelIndex() != MI_DODO)
						if (Damage.ApplyDamage(COMPONENT_DOOR_BONNET, impulse * impulseMult,
								pHandling->GetCollisionDamageMultiplier()))
							SetDoorDamage(CAR_BONNET, DOOR_BONNET);
				}
				break;

			case CAR_PIECE_BUMP_REAR:
				GetComponentWorldPosition(CAR_BUMP_REAR, pos);
				dmgDrawCarCollidingParticles(pos, impulse * damageMultiplier);
				if (Damage.ApplyDamage(
						COMPONENT_BUMPER_REAR, impulse * impulseMult, pHandling->GetCollisionDamageMultiplier()))
					SetBumperDamage(CAR_BUMP_REAR, VEHBUMPER_REAR);
				if (m_aCarNodes[CAR_BOOT] && Damage.GetPanelStatus(VEHBUMPER_REAR) == PANEL_STATUS_MISSING) {
				case CAR_PIECE_BOOT:
					GetComponentWorldPosition(CAR_BOOT, pos);
					dmgDrawCarCollidingParticles(pos, impulse * damageMultiplier);
					if (Damage.ApplyDamage(
							COMPONENT_DOOR_BOOT, impulse * impulseMult, pHandling->GetCollisionDamageMultiplier()))
						SetDoorDamage(CAR_BOOT, DOOR_BOOT);
				}
				break;

			case CAR_PIECE_DOOR_LF:
				GetComponentWorldPosition(CAR_DOOR_LF, pos);
				dmgDrawCarCollidingParticles(pos, impulse * damageMultiplier);
				if (Damage.ApplyDamage(
						COMPONENT_DOOR_FRONT_LEFT, impulse * impulseMult, pHandling->GetCollisionDamageMultiplier()))
					SetDoorDamage(CAR_DOOR_LF, DOOR_FRONT_LEFT);
				break;
			case CAR_PIECE_DOOR_RF:
				GetComponentWorldPosition(CAR_DOOR_RF, pos);
				dmgDrawCarCollidingParticles(pos, impulse * damageMultiplier);
				if (Damage.ApplyDamage(
						COMPONENT_DOOR_FRONT_RIGHT, impulse * impulseMult, pHandling->GetCollisionDamageMultiplier()))
					SetDoorDamage(CAR_DOOR_RF, DOOR_FRONT_RIGHT);
				break;
			case CAR_PIECE_DOOR_LR:
				GetComponentWorldPosition(CAR_DOOR_LR, pos);
				dmgDrawCarCollidingParticles(pos, impulse * damageMultiplier);
				if (Damage.ApplyDamage(
						COMPONENT_DOOR_REAR_LEFT, impulse * impulseMult, pHandling->GetCollisionDamageMultiplier()))
					SetDoorDamage(CAR_DOOR_LR, DOOR_REAR_LEFT);
				break;
			case CAR_PIECE_DOOR_RR:
				GetComponentWorldPosition(CAR_DOOR_RR, pos);
				dmgDrawCarCollidingParticles(pos, impulse * damageMultiplier);
				if (Damage.ApplyDamage(
						COMPONENT_DOOR_REAR_RIGHT, impulse * impulseMult, pHandling->GetCollisionDamageMultiplier()))
					SetDoorDamage(CAR_DOOR_RR, DOOR_REAR_RIGHT);
				break;
			case CAR_PIECE_WING_LF:
				GetComponentWorldPosition(CAR_WING_LF, pos);
				dmgDrawCarCollidingParticles(pos, impulse * damageMultiplier);
				if (Damage.ApplyDamage(
						COMPONENT_PANEL_FRONT_LEFT, impulse * impulseMult, pHandling->GetCollisionDamageMultiplier()))
					SetPanelDamage(CAR_WING_LF, VEHPANEL_FRONT_LEFT);
				break;
			case CAR_PIECE_WING_RF:
				GetComponentWorldPosition(CAR_WING_RF, pos);
				dmgDrawCarCollidingParticles(pos, impulse * damageMultiplier);
				if (Damage.ApplyDamage(
						COMPONENT_PANEL_FRONT_RIGHT, impulse * impulseMult, pHandling->GetCollisionDamageMultiplier()))
					SetPanelDamage(CAR_WING_RF, VEHPANEL_FRONT_RIGHT);
				break;
			case CAR_PIECE_WING_LR:
				GetComponentWorldPosition(CAR_WING_LR, pos);
				dmgDrawCarCollidingParticles(pos, impulse * damageMultiplier);
				if (Damage.ApplyDamage(
						COMPONENT_PANEL_REAR_LEFT, impulse * impulseMult, pHandling->GetCollisionDamageMultiplier()))
					SetPanelDamage(CAR_WING_LR, VEHPANEL_REAR_LEFT);
				break;
			case CAR_PIECE_WING_RR:
				GetComponentWorldPosition(CAR_WING_RR, pos);
				dmgDrawCarCollidingParticles(pos, impulse * damageMultiplier);
				if (Damage.ApplyDamage(
						COMPONENT_PANEL_REAR_RIGHT, impulse * impulseMult, pHandling->GetCollisionDamageMultiplier()))
					SetPanelDamage(CAR_WING_RR, VEHPANEL_REAR_RIGHT);
				break;

			case CAR_PIECE_WINDSCREEN:
				if (Damage.ApplyDamage(
						COMPONENT_PANEL_WINDSCREEN, impulse * impulseMult, pHandling->GetCollisionDamageMultiplier())) {
					uint8 oldStatus = Damage.GetPanelStatus(VEHPANEL_WINDSCREEN);
					SetPanelDamage(CAR_WINDSCREEN, VEHPANEL_WINDSCREEN);
					if (oldStatus != Damage.GetPanelStatus(VEHPANEL_WINDSCREEN)) {
						// nothing left here
					}
				}
				break;
			}
		}

		impulse = impulseOver;
		impulse *= pHandling->GetCollisionDamageMultiplier();
		impulse *= 0.6f;
		impulse *= damageMultiplier;

		if (CEntity::GetModelIndex() == MI_SECURICA && m_pDamageEntity && m_pDamageEntity->GetStatus() == STATUS_PLAYER)
			impulse *= 7.0f;

		if (m_modelIndex == MI_RCGOBLIN || m_modelIndex == MI_RCRAIDER)
			impulse *= 30.0f;

		if (impulse > 0.0f) {
			if (impulse > 5.0f && pDriver) {
				CVehicle *pOther = (CVehicle *)m_pDamageEntity;
				if (pOther && pOther->IsVehicle() &&
					(FindPlayerVehicle() != this || pOther->VehicleCreatedBy != MISSION_VEHICLE) && pOther->pDriver) {
					if (GetVehicleAppearance() == VEHICLE_APPEARANCE_CAR)
						pDriver->Say(SOUND_PED_CRASH_CAR);
					else
						pDriver->Say(SOUND_PED_CRASH_VEHICLE);
				}
			}

			int16 oldHealth = m_fHealth;
			if (this == FindPlayerVehicle()) {
				if (!bTakeLessDamage)
					m_fHealth -= impulse / 2.0f;
				else
					m_fHealth -= impulse / 6.0f;
			} else if (!bTakeLessDamage) {
				CEntity *pOther = m_pDamageEntity;
				if (pOther && pOther == FindPlayerVehicle())
					m_fHealth -= impulse / 1.5f;
				else
					m_fHealth -= impulse / 4.0f;
			} else
				m_fHealth -= impulse / 12.0f;
			if (m_fHealth <= 0.0f && oldHealth > 0)
				m_fHealth = 1.0f;
		}

		// play sound if a light broke
		for (int32 i = 0; i < 4; i++)
			if (oldLightStatus[i] != 1 && Damage.GetLightStatus((eLights)i) == 1) {
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_LIGHT_BREAK, i);
				break;
			}
	}

	if (m_fHealth < 250.0f) {
		// Car is on fire
		if (Damage.GetEngineStatus() < ENGINE_STATUS_ON_FIRE) {
			// Set engine on fire and remember who did this
			Damage.SetEngineStatus(ENGINE_STATUS_ON_FIRE);
			m_fFireBlowUpTimer = 0.0f;
			m_pSetOnFireEntity = m_pDamageEntity;
			if (m_pSetOnFireEntity)
				m_pSetOnFireEntity->RegisterReference(&m_pSetOnFireEntity);
		}
	} else {
		if (CEntity::GetModelIndex() == MI_BFINJECT) {
			if (m_fHealth < 400.0f)
				Damage.SetEngineStatus(200);
			else if (m_fHealth < 600.0f)
				Damage.SetEngineStatus(100);
		}
	}

	if (bHitByTrain) {
		for (int32 i = 0; i < PHYSICAL_MAX_COLLISIONRECORDS; i++) {
			CPhysical *pTrain = (CPhysical *)m_aCollisionRecords[i];
			if (pTrain && pTrain->IsVehicle() && pTrain->CEntity::GetModelIndex() == MI_TRAIN) {
				CVector speed = pTrain->GetSpeed();
				bool bMoving = speed.MagnitudeSqr() > fTrainKillSpeed;
				if (bMoving) {
					CPed *ped = KnockPedOutCar(WEAPONTYPE_RAMMEDBYCAR, CAR_DOOR_LF, pDriver);
					if (ped) {
						ped->NailToSubwayTracks();
						ped->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f);
					}
					BlowUpCar(m_aCollisionRecords[i]);
					break;
				}
			}
		}
	}

	if (pDriver && pDriver->IsPlayer()) {
		for (int32 i = 0; i < PHYSICAL_MAX_COLLISIONRECORDS; i++) {
			CEntity *pEntity = m_aCollisionRecords[i];
			if (pEntity && pEntity->IsVehicle() && pEntity->GetModelIndex() == MI_AIRTRAIN) {
				CPed *ped = KnockPedOutCar(WEAPONTYPE_RAMMEDBYCAR, CAR_DOOR_LF, pDriver);
				if (ped)
					ped->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f);
				BlowUpCar(m_aCollisionRecords[i]);
				break;
			}
		}
	}
}

void
CAutomobile::TellHeliToGoToCoors(float x, float y, float z, uint8 speed)
{
	AutoPilot.m_nCarMission = MISSION_HELI_FLYTOCOORS;
	AutoPilot.m_vecDestinationCoors.x = x;
	AutoPilot.m_vecDestinationCoors.y = y;
	AutoPilot.m_vecDestinationCoors.z = z;
	AutoPilot.m_nCruiseSpeed = speed;
	SetStatus(STATUS_PHYSICS);

	if (m_fOrientation == 0.0f) {
		m_fOrientation = CGeneral::GetATanOfXY(GetForward().x, GetForward().y) + PI;
		while (m_fOrientation > TWOPI)
			m_fOrientation -= TWOPI;
	}
}

void
CAutomobile::SetHeliOrientation(float orient)
{
	m_fHeliOrientation = orient;
}
void
CAutomobile::ClearHeliOrientation()
{
	m_fHeliOrientation = -1.0f;
}

void
CAutomobile::TellPlaneToGoToCoors(float x, float y, float z, uint8 speed)
{
	AutoPilot.m_nCarMission = MISSION_PLANE_FLYTOCOORS;
	AutoPilot.m_vecDestinationCoors.x = x;
	AutoPilot.m_vecDestinationCoors.y = y;
	AutoPilot.m_vecDestinationCoors.z = z;
	AutoPilot.m_nCruiseSpeed = speed;
	SetStatus(STATUS_PHYSICS);

	if (m_fOrientation == 0.0f)
		m_fOrientation = CGeneral::GetATanOfXY(GetForward().x, GetForward().y);
}

void
CAutomobile::HideAllComps()
{
	// empty
}

void
CAutomobile::ShowAllComps()
{
	// empty
}

void
CAutomobile::SetComponentVisibility(RslNode *node, uint32 flags)
{
	HideAllComps();
	bIsDamaged = true;
	RslNodeForAllObjects(node, SetVehicleElementVisibilityCB, (void *)(uintptr)flags);
}

void
CAutomobile::SetBumperDamage(int32 component, ePanels panel, bool noFlyingComponents)
{
	uint8 status = Damage.GetPanelStatus(panel);
	if (m_aCarNodes[component] == nil)
		return;
	if (status == PANEL_STATUS_SMASHED1) {
		// show damaged part
		SetComponentVisibility(m_aCarNodes[component], ELEMENT_FLAG_DAM);
	} else if (status == PANEL_STATUS_MISSING) {
		if (!noFlyingComponents)
			SpawnFlyingComponent(component, COMPGROUP_BUMPER);
		// hide both
		SetComponentVisibility(m_aCarNodes[component], ELEMENT_FLAG_NONE);
	}
}

void
CAutomobile::SetPanelDamage(int32 component, ePanels panel, bool noFlyingComponents)
{
	uint8 status = Damage.GetPanelStatus(panel);
	if (m_aCarNodes[component] == nil)
		return;
	if (status == PANEL_STATUS_SMASHED1) {
		if (panel == VEHPANEL_WINDSCREEN)
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_WINDSHIELD_CRACK, 0.0f);
		// show damaged part
		SetComponentVisibility(m_aCarNodes[component], ELEMENT_FLAG_DAM);
	} else if (status == PANEL_STATUS_MISSING) {
		if (!noFlyingComponents)
			SpawnFlyingComponent(component, COMPGROUP_PANEL);
		else if (panel == VEHPANEL_WINDSCREEN)
			CGlass::CarWindscreenShatters(this, false);
		// hide both
		SetComponentVisibility(m_aCarNodes[component], ELEMENT_FLAG_NONE);
	}
}

void
CAutomobile::SetDoorDamage(int32 component, eDoors door, bool noFlyingComponents)
{
	uint8 status = Damage.GetDoorStatus(door);
	if (m_aCarNodes[component] == nil) {
		debug("Trying to damage component %d of modelid %d\n", component, GetModelIndex());
		return;
	}

	if (!CanDoorsBeDamaged() && status > DOOR_STATUS_SMASHED && door != DOOR_BONNET && door != DOOR_BOOT) {
		status = DOOR_STATUS_SMASHED;
		Damage.SetDoorStatus(door, DOOR_STATUS_SMASHED);
	}

	if (door == DOOR_BOOT && status == DOOR_STATUS_SWINGING && pHandling->Flags & HANDLING_NOSWING_BOOT) {
		Damage.SetDoorStatus(DOOR_BOOT, DOOR_STATUS_MISSING);
		status = DOOR_STATUS_MISSING;
	}

	if (status == DOOR_STATUS_SMASHED) {
		// show damaged part
		SetComponentVisibility(m_aCarNodes[component], ELEMENT_FLAG_DAM);
	} else if (status == DOOR_STATUS_MISSING) {
		if (!noFlyingComponents) {
			if (door == DOOR_BONNET)
				SpawnFlyingComponent(component, COMPGROUP_BONNET);
			else if (door == DOOR_BOOT)
				SpawnFlyingComponent(component, COMPGROUP_BOOT);
			else
				SpawnFlyingComponent(component, COMPGROUP_DOOR);
		}
		// hide both
		SetComponentVisibility(m_aCarNodes[component], ELEMENT_FLAG_NONE);
	} else if (status == DOOR_STATUS_SWINGING) {
		// turn off angle cull for swinging doors
		RslNodeForAllObjects(m_aCarNodes[component], CVehicleModelInfo::SetElementFlagCB, (void *)ELEMENT_FLAG_NOCULL);
	}
}

CObject *
CAutomobile::SpawnFlyingComponent(int32 component, uint32 type)
{
	RslElement *element;
	RslNode *node;
	RslMatrix *matrix;
	CObject *obj;

	if (CObject::nNoTempObjects >= NUMTEMPOBJECTS)
		return nil;

	element = nil;
	RslNodeForAllObjects(m_aCarNodes[component], GetCurrentElementObjectCB, &element);
	if (element == nil)
		return nil;

	obj = new CObject();
	if (obj == nil)
		return nil;

	obj->unk_144 = 0;
	if (component == CAR_WINDSCREEN) {
		obj->SetModelIndexNoCreate(MI_CAR_BONNET);
	} else
		switch (type) {
		case COMPGROUP_WHEEL: obj->SetModelIndexNoCreate(MI_CAR_BOOT + 1); break;
		case COMPGROUP_BONNET:
			obj->SetModelIndexNoCreate(MI_CAR_BONNET);
			obj->m_vecCentreOfMass = CVector(0.0f, 0.4f, 0.0f);
			break;
		case COMPGROUP_BOOT:
			obj->SetModelIndexNoCreate(MI_CAR_BOOT);
			obj->m_vecCentreOfMass = CVector(0.0f, -0.3f, 0.0f);
			break;
		case COMPGROUP_DOOR:
			obj->SetModelIndexNoCreate(MI_CAR_DOOR);
			obj->m_vecCentreOfMass = CVector(0.0f, -0.5f, 0.0f);
			obj->bDrawLast = true;
			break;
		case COMPGROUP_BUMPER: obj->SetModelIndexNoCreate(MI_CAR_BUMPER); break;
		case COMPGROUP_PANEL:
		default: obj->SetModelIndexNoCreate(MI_CAR_PANEL); break;
		}

	// object needs base model
	obj->RefModelInfo(GetModelIndex());

	// create new element
	matrix = RslNodeGetLTM(m_aCarNodes[component]);
	node = RslNodeCreate();
	element = RslElementDuplicate(element);
	*RslNodeGetMatrix(node) = *matrix;
	RslElementSetNode(element, node);
	CVisibilityComponents::SetElementRenderCallback(element, nil);
	CStreaming::RegisterInstance(element, nil);
	obj->AttachToRslObject((RslObject *)element);
	obj->bDontStream = true;

	// init object
	obj->m_fMass = 10.0f;
	obj->m_fTurnMass = 25.0f;
	obj->m_fAirResistance = 0.97f;
	obj->m_fElasticity = 0.1f;
	obj->m_fBuoyancy = obj->m_fMass * GRAVITY / 0.75f;
	obj->ObjectCreatedBy = TEMP_OBJECT;
	obj->SetIsStatic(false);
	obj->bIsPickup = false;
	obj->bUseVehicleColours = true;
	obj->m_colour1 = m_currentColour1;
	obj->m_colour2 = m_currentColour2;

	// life time - the more objects the are, the shorter this one will live
	CObject::nNoTempObjects++;
	if (CObject::nNoTempObjects > 20)
		obj->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000 / 5.0f;
	else if (CObject::nNoTempObjects > 10)
		obj->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000 / 2.0f;
	else
		obj->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000;

	obj->m_vecMoveSpeed = m_vecMoveSpeed;
	if (obj->m_vecMoveSpeed.z > 0.0f) {
		obj->m_vecMoveSpeed.z *= 1.5f;
	} else if (GetUp().z > 0.0f &&
		(type == COMPGROUP_BONNET || type == COMPGROUP_BOOT || component == CAR_WINDSCREEN)) {
		obj->m_vecMoveSpeed.z *= -1.5f;
		obj->m_vecMoveSpeed.z += 0.04f;
	} else {
		obj->m_vecMoveSpeed.z *= 0.25f;
	}
	obj->m_vecMoveSpeed.x *= 0.75f;
	obj->m_vecMoveSpeed.y *= 0.75f;

	obj->m_vecTurnSpeed = m_vecTurnSpeed * 2.0f;

	// push component away from car
	CVector dist = obj->GetPosition() - GetPosition();
	dist.Normalise();
	if (type == COMPGROUP_BONNET || type == COMPGROUP_BOOT || component == CAR_WINDSCREEN) {
		// push these up some
		dist += GetUp();
		if (uz > 0.0f) {
			// simulate fast upward movement if going fast
			float speed = Sqrt(SQR(m_vecMoveSpeed.x) + SQR(m_vecMoveSpeed.y));
			obj->GetMatrix().Translate(GetUp() * speed);
		}
	}
	obj->ApplyMoveForce(dist);

	if (type == COMPGROUP_WHEEL) {
		obj->m_fTurnMass = 5.0f;
		obj->m_vecTurnSpeed.x = 0.5f;
		obj->m_fAirResistance = 0.99f;
	}

	if (GetStatus() == STATUS_WRECKED) {
		if (IsVisible() && DotProduct(dist, TheCamera.GetPosition() - GetPosition()) > -0.5f) {
			dist = TheCamera.GetPosition() - GetPosition();
			dist.Normalise();
			dist.z += 0.3f;
			obj->ApplyMoveForce(dist * 5.0f);
		}
	}

	obj->m_pCollidingEntity = this;

	if (bRenderScorched)
		obj->bRenderScorched = true;

	CWorld::Add(obj);

	return obj;
}

void
CAutomobile::ReduceHornCounter()
{
	if (m_nCarHornTimer != 0)
		m_nCarHornTimer--;
}

void
CAutomobile::ProcessBuoyancy()
{
	CVector point, impulse;

	if (mod_Buoyancy.ProcessBuoyancy(this, m_fBuoyancy, &point, &impulse)) {
		bTouchingWater = true;
		float impulseRatio;
		if (bIsHeavy)
			impulseRatio = impulse.z / (GRAVITY / 3.0f * m_fMass * MaxR(CTimer::GetTimeStep(), 0.5f));
		else
			impulseRatio = impulse.z / (GRAVITY * m_fMass * MaxR(CTimer::GetTimeStep(), 0.5f));
		float waterResistance = Pow(1.0f - 0.05f * impulseRatio, CTimer::GetTimeStep());
		m_vecMoveSpeed *= waterResistance;
		m_vecTurnSpeed *= waterResistance;

		bool heliHitWaterHard = false;
		if (pHandling->Flags & HANDLING_IS_HELI && m_aWheelSpeed[1] > 0.15f) {
			if (GetModelIndex() != MI_SEASPAR) {
				float strength = 1.0f / MaxR(8.0f * impulseRatio, 1.0f);
				ApplyMoveForce(strength * (-2.0f * impulse));
				ApplyTurnForce(strength * -impulse, point);
				if (impulseRatio > 0.9f) {
					m_aWheelSpeed[1] = 0.0f;
					heliHitWaterHard = true;
				} else
					return;
			} else if (impulseRatio > 3.0f) {
				m_aWheelSpeed[1] = 0.0f;
				heliHitWaterHard = true;
			}
		}

		bTouchingWater = true;
		ApplyMoveForce(impulse);
		ApplyTurnForce(impulse, point);
		CVector initialSpeed = m_vecMoveSpeed;

		if (GetModelIndex() == MI_SEASPAR && impulseRatio < 3.0f && (GetUp().z > -0.5f || impulseRatio < 0.6f) ||
			CVehicle::bHoverCheat && GetStatus() == STATUS_PLAYER && GetUp().z > 0.1f) {
			bIsInWater = false;
			bIsDrowning = false;
		} else if (heliHitWaterHard || impulseRatio > 1.0f ||
			impulseRatio > 0.6f &&
				(m_aSuspensionSpringRatio[0] == 1.0f || m_aSuspensionSpringRatio[1] == 1.0f ||
					m_aSuspensionSpringRatio[2] == 1.0f || m_aSuspensionSpringRatio[3] == 1.0f)) {
			bIsInWater = true;
			bIsDrowning = true;
			if (m_vecMoveSpeed.z < -0.1f)
				m_vecMoveSpeed.z = -0.1f;

			if (pDriver) {
				pDriver->bTouchingWater = true;
				if (pDriver->IsPlayer() || !bWaterTight) {
					if (pDriver->m_fHealth < 30.0f)
						SampleManager.SetMusicFadeVolume(
							SampleManager.m_nMusicFadeVolume - 4 >= 0 ? SampleManager.m_nMusicFadeVolume - 4 : 0);
					pDriver->InflictDamage(0, WEAPONTYPE_DROWNING, CTimer::GetTimeStep(), PEDPIECE_TORSO, 0);
				}
			}
			for (int32 i = 0; i < m_nNumMaxPassengers; i++)
				if (pPassengers[i]) {
					pPassengers[i]->bTouchingWater = true;
					if (pPassengers[i]->IsPlayer() || !bWaterTight)
						pPassengers[i]->InflictDamage(0, WEAPONTYPE_DROWNING, CTimer::GetTimeStep(), PEDPIECE_TORSO, 0);
				}
		} else {
			bIsInWater = false;
			bIsDrowning = false;
		}

		static uint32 nGenerateRaindrops = 0;
		static uint32 nGenerateWaterCircles = 0;

		if (initialSpeed.z < -0.1f && impulseRatio > 0.3f || heliHitWaterHard) {
			float red =
				(pTimeCycle->m_fCurrentAmbientRed_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalRed) * 0.45f * 255.0f;
			float green = (pTimeCycle->m_fCurrentAmbientGreen_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalGreen) *
				0.45f * 255.0f;
			float blue =
				(pTimeCycle->m_fCurrentAmbientBlue_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalBlue) * 0.45f * 255.0f;
			uint8 r = red, g = green, b = blue;
			int32 a = CGeneral::GetRandomNumberInRange(0, 32) + 128;
			RslRGBA color = { r, g, b, (uint8)a };
			CVector pos = GetPosition();
			CVector target(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(0.15f, 0.45f));
			CParticleObject::AddObject(POBJECT_CAR_WATER_SPLASH, pos, target, 0.0f, 75, color, true);

			nGenerateRaindrops = CTimer::GetTimeInMilliseconds() + 300;
			nGenerateWaterCircles = CTimer::GetTimeInMilliseconds() + 60;

			if (heliHitWaterHard) {
				CVector right = CrossProduct(GetForward(), CVector(0.0f, 0.0f, 1.0f));
				CParticleObject::AddObject(POBJECT_CAR_WATER_SPLASH, pos + right, target, 0.0f, 75, color, true);
				CParticleObject::AddObject(POBJECT_CAR_WATER_SPLASH, pos - right, target, 0.0f, 75, color, true);
			}

			if (m_vecMoveSpeed.z < -0.2f)
				m_vecMoveSpeed.z = -0.2f;
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_WATER_FALL, 0.0f);
		}

		RslRGBA black = { 0, 0, 0, 0 };
		if (nGenerateWaterCircles > 0 && nGenerateWaterCircles <= CTimer::GetTimeInMilliseconds()) {
			CVector pos = GetPosition();
			float waterLevel = 0.0f;
			if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &waterLevel, false))
				pos.z = waterLevel;
			if (pos.z != 0.0f) {
				nGenerateWaterCircles = 0;
				pos.z += 1.0f;
				for (int32 i = 0; i < 4; i++) {
					CVector p = pos;
					p.x += CGeneral::GetRandomNumberInRange(-2.5f, 2.5f);
					p.y += CGeneral::GetRandomNumberInRange(-2.5f, 2.5f);
					CParticle::AddParticle(
						PARTICLE_RAIN_SPLASH_BIGGROW, p, CVector(0.0f, 0.0f, 0.0f), 0, 0.0f, black, 0, 0, 0, 0);
				}
			}
		}

		if (nGenerateRaindrops > 0 && nGenerateRaindrops <= CTimer::GetTimeInMilliseconds()) {
			CVector pos = GetPosition();
			float waterLevel = 0.0f;
			if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &waterLevel, false))
				pos.z = waterLevel;
			if (pos.z >= 0.0f) {
				nGenerateRaindrops = 0;
				pos.z += 0.5f;
				CParticleObject::AddObject(
					POBJECT_SPLASHES_AROUND, pos, CVector(0.0f, 0.0f, 0.0f), 6.5f, 2500, black, true);
			}
		}
	} else {
		bIsInWater = false;
		bIsDrowning = false;
		bTouchingWater = false;

		RslRGBA splashCol = { 155, 155, 185, 196 };
		RslRGBA smokeCol = { 255, 255, 255, 255 };

		for (int32 i = 0; i < 4; i++) {
			if (m_aSuspensionSpringRatio[i] < 1.0f && m_aWheelColPoints[i].surfaceB.type == SURFACE_WATER) {
				CVector vSpeed, pos;
				pos = m_aWheelColPoints[i].point + 0.3f * GetUp() - GetPosition();
				vSpeed = GetSpeed(pos);
				vSpeed.z = 0.0f;
				float fSpeed = vSpeed.x * vSpeed.x + vSpeed.y * vSpeed.y;
				if (fSpeed > sq(0.05f)) {
					fSpeed = Sqrt(fSpeed);

					float size;
					if (fSpeed < 0.15f)
						size = 0.25f * fSpeed;
					else
						size = 0.75f * fSpeed;
					if (size > 0.6f)
						size = 0.6f;
					vSpeed = 0.2f * vSpeed + fSpeed * (0.2f * GetRight());

					CParticle::AddParticle(PARTICLE_PED_SPLASH, pos + GetPosition(), -0.5f * vSpeed, 0, size, splashCol,
						CGeneral::GetRandomNumberInRange(0.0f, 10.0f), CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1,
						0);

					CParticle::AddParticle(
						PARTICLE_RUBBER_SMOKE, pos + GetPosition(), -0.6f * vSpeed, 0, size, smokeCol, 0, 0, 0, 0);

					if ((CTimer::GetFrameCounter() & 0xF) == 0)
						DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_SPLASH, 2000.0f * fSpeed);
				}
			}
		}
	}
}

void
CAutomobile::ProcessControl()
{
	bool strongGrip1, strongGrip2;
	CColModel *colModel;
	bool skipPhysics;

	if (TheCamera.m_WideScreenOn) {
		if (bIsAmbulanceOnDuty) {
			bIsAmbulanceOnDuty = false;
			CCarCtrl::NumAmbulancesOnDuty--;
		}
		if (bIsFireTruckOnDuty) {
			bIsFireTruckOnDuty = false;
			CCarCtrl::NumFiretrucksOnDuty--;
		}
	}

	if (unk_2A3 >= 0 && --unk_2A4 == 0)
		unk_2A3 = -1;

	float brake = 0.0f;
	if (bUsingSpecialColModel)
		colModel = &CWorld::Players[CWorld::PlayerInFocus].m_ColModel;
	else
		colModel = GetColModel();
	bool drivingInSand = false;
	bWarnedPeds = false;
	m_doingBurnout = 0;
	bStuckInSand = false;
	bRestingOnPhysical = false;

	bool carHasNitro = false;
	if (bAllTaxisHaveNitro && GetStatus() == STATUS_PLAYER &&
		(CEntity::GetModelIndex() == MI_TAXI || CEntity::GetModelIndex() == MI_CABBIE ||
			CEntity::GetModelIndex() == MI_BORGNINE || GetModelIndex() == MI_KAUFMAN))
		carHasNitro = true;

	// Heli wind
	if (pHandling->Flags & HANDLING_IS_HELI) {
		if ((GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PHYSICS) && m_aWheelSpeed[1] > 0.075f)
			CWindModifiers::RegisterOne(GetPosition(), 1);
		else if (GetStatus() == STATUS_SIMPLE)
			CWindModifiers::RegisterOne(GetPosition(), 1);
	}

	UpdatePassengerList();

	// Improve grip of vehicles in certain cases
	strongGrip2 = false;
	strongGrip1 = false;
	if (FindPlayerVehicle() && this != FindPlayerVehicle() && FindPlayerPed()->m_Wanted.m_nWantedLevel > 3 &&
		(AutoPilot.m_nCarMission == MISSION_RAMPLAYER_FARAWAY ||
			AutoPilot.m_nCarMission == MISSION_BLOCKPLAYER_FARAWAY ||
			AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE ||
			AutoPilot.m_nCarMission == MISSION_BLOCKPLAYER_CLOSE) &&
		FindPlayerSpeed().Magnitude() > 0.3f) {
		strongGrip1 = true;
		if (FindPlayerSpeed().Magnitude() > 0.4f && m_vecMoveSpeed.Magnitude() < 0.3f)
			strongGrip2 = true;
		else if ((GetPosition() - FindPlayerCoors()).Magnitude() > 50.0f)
			strongGrip2 = true;
	} else if (CEntity::GetModelIndex() == MI_RCBANDIT && GetStatus() != STATUS_PLAYER_REMOTE)
		strongGrip1 = true;

	if (bIsBus)
		ProcessAutoBusDoors();

	ProcessCarAlarm();

	// Scan if this car sees the player committing any crimes
	if (GetStatus() != STATUS_ABANDONED && GetStatus() != STATUS_WRECKED && GetStatus() != STATUS_PLAYER &&
		GetStatus() != STATUS_PLAYER_REMOTE && GetStatus() != STATUS_PLAYER_DISABLED) {
		if (CEntity::GetModelIndex() == MI_FBICAR || CEntity::GetModelIndex() == MI_POLICE ||
			CEntity::GetModelIndex() == MI_ENFORCER || CEntity::GetModelIndex() == MI_SECURICA ||
			CEntity::GetModelIndex() == MI_RHINO || CEntity::GetModelIndex() == MI_BARRACKS)
			ScanForCrimes();
	}

	// Process driver
	if (pDriver) {
		// Arm the bomb that goes off when somebody gets in
		if (m_bombType == CARBOMB_ONIGNITIONACTIVE && !bUnk678_44) {
			m_nBombTimer = 1000;
			m_pBlowUpEntity = m_pBombRigger;
			if (m_pBlowUpEntity)
				m_pBlowUpEntity->RegisterReference(&m_pBlowUpEntity);
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_BOMB_TICK, 1.0f);
		}
		bUnk678_44 = true;
		if (IsUpsideDown() && CanPedEnterCar()) {
			if (!pDriver->IsPlayer() && !(pDriver->m_leader && pDriver->m_leader->bInVehicle) &&
				pDriver->CharCreatedBy != MISSION_CHAR)
				pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, this);
		}
	} else
		bUnk678_44 = false;

	// Process passengers
	if (m_nNumPassengers != 0 && IsUpsideDown() && CanPedEnterCar()) {
		for (int32 i = 0; i < m_nNumMaxPassengers; i++)
			if (pPassengers[i])
				if (!pPassengers[i]->IsPlayer() &&
					!(pPassengers[i]->m_leader && pPassengers[i]->m_leader->bInVehicle) &&
					pPassengers[i]->CharCreatedBy != MISSION_CHAR)
					pPassengers[i]->SetObjective(OBJECTIVE_LEAVE_CAR, this);
	}

	CRubbish::StirUp(this);

	UpdateElementGroupAlpha();

	AutoPilot.m_bSlowedDownBecauseOfCars = false;
	AutoPilot.m_bSlowedDownBecauseOfPeds = false;

	// Set Center of Mass to make car more stable
	if (strongGrip1 || bCheat3)
		m_vecCentreOfMass.z = 0.3f * m_aSuspensionSpringLength[0] - m_fHeightAboveRoad;
	else if (pHandling->Flags & HANDLING_NONPLAYER_STABILISER && GetStatus() == STATUS_PHYSICS)
		m_vecCentreOfMass.z =
			pHandling->CentreOfMass.z + (colModel->boundingBox.min.z - pHandling->CentreOfMass.z) * 0.4f;
	else
		m_vecCentreOfMass = pHandling->CentreOfMass;

	// Park car
	if (bCanPark)
		if (!bParking && VehicleCreatedBy != MISSION_VEHICLE && AutoPilot.m_nCarMission == MISSION_CRUISE &&
			((CTimer::GetFrameCounter() + m_randomSeed) & 0xF) == 0 &&
			!(CEntity::GetModelIndex() == MI_TAXI || CEntity::GetModelIndex() == MI_CABBIE ||
				CEntity::GetModelIndex() == MI_BORGNINE || GetModelIndex() == MI_KAUFMAN)) {
			CVector parkPosition = GetPosition() + 10.0f * GetForward() + 3.0f * GetRight();
			CEntity *ent = nil;
			CColPoint colpoint;
			if (CWorld::ProcessLineOfSight(
					GetPosition(), parkPosition, colpoint, ent, true, true, true, false, false, false)) {
				if (ent == this)
					CCarAI::GetCarToParkAtCoors(this, &parkPosition);
			} else
				CCarAI::GetCarToParkAtCoors(this, &parkPosition);
		}

	// Process depending on status

	static bool bAllCarCheat = false;
	bool playerRemote = false;
	switch (GetStatus()) {
	case STATUS_PLAYER_REMOTE:
		// remote controlled
		if (CPad::GetPad(0)->CarGunJustDown() && !bDisableRemoteDetonation) {
			BlowUpCar(FindPlayerPed());
			CRemote::TakeRemoteControlledCarFromPlayer(true);
		}

		if (CEntity::GetModelIndex() == MI_RCBANDIT && !bDisableRemoteDetonationOnContact) {
			CVector pos = GetPosition();
			FindPlayerCoors();
			if (RcbanditCheckHitWheels() || bIsInWater) {
				CRemote::TakeRemoteControlledCarFromPlayer(true);
				BlowUpCar(FindPlayerPed());
			}
		}

		playerRemote = CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle == this;
		// fall through
	case STATUS_PLAYER:
		if (playerRemote ||
			pDriver && pDriver->m_nPedState != PED_EXIT_CAR && pDriver->m_nPedState != PED_DRAG_FROM_CAR &&
				pDriver->m_nPedState != PED_ARRESTED && pDriver->m_nPedState != 64) {
			// process control input if controlled by player
			if (playerRemote || pDriver->m_nPedType == PEDTYPE_PLAYER1)
				ProcessControlInputs(0);

			PruneReferences();

			if (GetStatus() == STATUS_PLAYER && CRecordDataForChase::Status != RECORDSTATE_1)
				DoDriveByShootings();

			// Tweak center on mass when driving on two wheels
			uint32 twoWheelTime = CWorld::Players[CWorld::PlayerInFocus].m_nTimeNotFullyOnGround;
			if (twoWheelTime > 500 && !(pHandling->Flags & HANDLING_IS_HELI) &&
				!(pHandling->Flags & HANDLING_IS_PLANE)) {
				float tweak = Min<uint32>(twoWheelTime - 500, 1000) / 500.0f;
				if (GetUp().z > 0.0f) {
					// positive when on left wheels, negative on right wheels
					if (GetRight().z > 0.0f)
						tweak = tweak;
					else
						tweak = -tweak;
					m_vecCentreOfMass.z = pHandling->CentreOfMass.z +
						CAR_BALANCE_MULT * tweak * (CPad::GetPad(0)->GetSteeringLeftRight() / 128.0f) *
							colModel->boundingBox.max.z;
				}
			} else
				m_vecCentreOfMass.z = pHandling->CentreOfMass.z;

			// Air control
			if (m_nWheelsOnGround == 0 && GetVehicleAppearance() != VEHICLE_APPEARANCE_PLANE &&
				GetVehicleAppearance() != VEHICLE_APPEARANCE_HELI) {
				static float fAirControlForce = 0.0007f; // names ours
				static float fAirControlMaxTurnSpeed = 0.02f;
				float force = fAirControlForce;
				force *= m_fTurnMass * MinF(3000.0f / m_fTurnMass, 1.0f);
				if (CPad::GetPad(0)->GetHandBrake()) {
					float turnSpeed = DotProduct(m_vecTurnSpeed, GetUp());
					if (turnSpeed < fAirControlMaxTurnSpeed && CPad::GetPad(0)->GetSteeringLeftRight() < 0.0f ||
						turnSpeed > -fAirControlMaxTurnSpeed && CPad::GetPad(0)->GetSteeringLeftRight() > 0.0f)
						ApplyTurnForce(CPad::GetPad(0)->GetSteeringLeftRight() / 128.0f * CTimer::GetTimeStep() *
								force * GetRight(),
							m_vecCentreOfMass + GetForward());
				} else if (!CPad::GetPad(0)->GetAccelerate()) {
					float turnSpeed = DotProduct(m_vecTurnSpeed, GetForward());
					if (turnSpeed < fAirControlMaxTurnSpeed && CPad::GetPad(0)->GetSteeringLeftRight() < 0.0f ||
						turnSpeed > -fAirControlMaxTurnSpeed && CPad::GetPad(0)->GetSteeringLeftRight() > 0.0f)
						ApplyTurnForce(CPad::GetPad(0)->GetSteeringLeftRight() / 128.0f * CTimer::GetTimeStep() *
								force * GetRight(),
							m_vecCentreOfMass + GetUp());
				}
				if (!CPad::GetPad(0)->GetAccelerate()) {
					float turnSpeed = DotProduct(m_vecTurnSpeed, GetRight());
					if (turnSpeed < fAirControlMaxTurnSpeed && CPad::GetPad(0)->GetSteeringUpDown() < 0.0f ||
						turnSpeed > -fAirControlMaxTurnSpeed && CPad::GetPad(0)->GetSteeringUpDown() > 0.0f)
						ApplyTurnForce(
							CPad::GetPad(0)->GetSteeringUpDown() / 128.0f * CTimer::GetTimeStep() * force * GetUp(),
							m_vecCentreOfMass + GetForward());
				}
			}

			if (bHoverCheat)
				DoHoverSuspensionRatios();

			if (m_aSuspensionSpringRatio[0] < 1.0f &&
					CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[0].surfaceB.type) == ADHESIVE_SAND ||
				m_aSuspensionSpringRatio[1] < 1.0f &&
					CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[1].surfaceB.type) == ADHESIVE_SAND ||
				m_aSuspensionSpringRatio[2] < 1.0f &&
					CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[2].surfaceB.type) == ADHESIVE_SAND ||
				m_aSuspensionSpringRatio[3] < 1.0f &&
					CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[3].surfaceB.type) == ADHESIVE_SAND) {
				if (CEntity::GetModelIndex() != MI_RCBANDIT && CEntity::GetModelIndex() != MI_RHINO) {
					CVector parallelSpeed = m_vecMoveSpeed - DotProduct(m_vecMoveSpeed, GetUp()) * GetUp();
					float fSpeed = parallelSpeed.MagnitudeSqr();
					if (fSpeed > SQR(0.3f)) {
						fSpeed = Sqrt(fSpeed);
						parallelSpeed = (1.0f / fSpeed) * (0.3f * parallelSpeed);
						fSpeed = 0.01f * Max(0.2f, 1.0f - 2.0f * fSpeed);
					} else {
						bStuckInSand = true;
						fSpeed = 0.01f;
					}
					if (pHandling->Flags & HANDLING_GOOD_INSAND)
						fSpeed *= 0.5f;
					if (CWeather::WetRoads > 0.2f)
						fSpeed *= (1.2f - CWeather::WetRoads);
					ApplyMoveForce(-fSpeed * m_fMass * CTimer::GetTimeStep() * parallelSpeed);
					drivingInSand = true;
				}
			}
		} else if (pDriver && pDriver->IsPlayer() &&
			(pDriver->m_nPedState == PED_ARRESTED || pDriver->m_nPedState == PED_DRAG_FROM_CAR ||
				(pDriver->m_nPedState == PED_EXIT_CAR || pDriver->m_objective == OBJECTIVE_LEAVE_CAR) &&
					!CanPedJumpOutCar())) {
			m_fGasPedal = 0.0f;
			SetHandbrake(true);
			m_fBrakePedal = 1.0f;
		}
		break;

	case STATUS_SIMPLE:
		CCarAI::UpdateCarAI(this);
		CPhysical::ProcessControl();
		CCarCtrl::UpdateCarOnRails(this);

		m_nWheelsOnGround = 4;
		m_nDriveWheelsOnGroundPrev = m_nDriveWheelsOnGround;
		m_nDriveWheelsOnGround = 4;

		pHandling->Transmission.CalculateGearForSimpleCar(AutoPilot.m_fMaxTrafficSpeed / 50.0f, m_nCurrentGear);

		{
			float wheelRot = ProcessWheelRotation(WHEEL_STATE_NORMAL, GetForward(), m_vecMoveSpeed, 0.35f);
			m_aWheelRotation[0] += wheelRot;
			m_aWheelRotation[1] += wheelRot;
			m_aWheelRotation[2] += wheelRot;
			m_aWheelRotation[3] += wheelRot;
		}

		PlayHornIfNecessary();
		ReduceHornCounter();
		bVehicleColProcessed = false;
		bAudioChangingGear = false;
		// that's all we do for simple vehicles
		return;

	case STATUS_PHYSICS:
		CCarAI::UpdateCarAI(this);
		CCarCtrl::SteerAICarWithPhysics(this);
		PlayHornIfNecessary();

		if (bIsBeingCarJacked) {
			m_fGasPedal = 0.0f;
			m_fBrakePedal = 1.0f;
			SetHandbrake(true);
		}

		if (m_aSuspensionSpringRatio[0] < 1.0f &&
				CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[0].GetSurfaceB()) == ADHESIVE_SAND ||
			m_aSuspensionSpringRatio[1] < 1.0f &&
				CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[1].GetSurfaceB()) == ADHESIVE_SAND ||
			m_aSuspensionSpringRatio[2] < 1.0f &&
				CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[2].GetSurfaceB()) == ADHESIVE_SAND ||
			m_aSuspensionSpringRatio[3] < 1.0f &&
				CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[3].GetSurfaceB()) == ADHESIVE_SAND) {
			if (CEntity::GetModelIndex() != MI_RCBANDIT && GetModelIndex() != MI_SANDKING &&
				CEntity::GetModelIndex() != MI_BFINJECT) {
				bStuckInSand = true;
				if (CWeather::WetRoads > 0.0f)
					ApplyMoveForce(
						-0.01f * (1.0f - CWeather::WetRoads) * m_fMass * CTimer::GetTimeStep() * GetMoveSpeed());
				else
					ApplyMoveForce(-0.01f * m_fMass * CTimer::GetTimeStep() * GetMoveSpeed());
			}
		}
		break;

	case STATUS_ABANDONED:
		if (m_vecMoveSpeed.MagnitudeSqr() < 0.01f)
			m_fBrakePedal = 0.2f;
		else
			m_fBrakePedal = 0.0f;
		SetHandbrake(false);

		m_fSteerAngle = 0.0f;
		m_fGasPedal = 0.0f;
		if (!IsAlarmOn())
			m_nCarHornTimer = 0;

		if (bIsBeingCarJacked) {
			m_fGasPedal = 0.0f;
			SetHandbrake(true);
			m_fBrakePedal = 1.0f;
		}
		break;

	case STATUS_PLAYER_DISABLED:
		if (m_vecMoveSpeed.MagnitudeSqr() < 0.01f ||
			(pDriver && pDriver->IsPlayer() &&
				(pDriver->m_nPedState == PED_ARRESTED || pDriver->m_nPedState == PED_DRAG_FROM_CAR ||
					(pDriver->m_nPedState == PED_EXIT_CAR || pDriver->m_objective == OBJECTIVE_LEAVE_CAR) &&
						!CanPedJumpOutCar()))) {
			m_fGasPedal = 0.0f;
			SetHandbrake(true);
			m_fBrakePedal = 1.0f;
		} else {
			m_fBrakePedal = 0.0f;
			SetHandbrake(false);
		}

		m_fSteerAngle = 0.0f;
		m_fGasPedal = 0.0f;
		if (!IsAlarmOn())
			m_nCarHornTimer = 0;
		break;

	case STATUS_WRECKED:
		m_fBrakePedal = 0.05f;
		SetHandbrake(true);

		m_fSteerAngle = 0.0f;
		m_fGasPedal = 0.0f;
		if (!IsAlarmOn())
			m_nCarHornTimer = 0;
		CWeapon::RemovePlayersRemoteDetonatorForThisVehicle(m_pBombRigger);
		m_pBombRigger = nil;
		break;
	}

	// Skip physics if object is found to have been static recently
	skipPhysics = false;
	if (!bIsStuck && (GetStatus() == STATUS_ABANDONED || GetStatus() == STATUS_WRECKED)) {
		bool makeStatic = false;
		float moveSpeedLimit, turnSpeedLimit, distanceLimit;

		if (!bVehicleColProcessed && m_vecMoveSpeed.x == 0.0f && m_vecMoveSpeed.y == 0.0f && m_vecMoveSpeed.z == 0.0f &&
			//! @bug only wheel 3 is looked at, the other wheels may still be moving
			m_aSuspensionSpringRatioPrev[3] != 1.0f)
			makeStatic = true;

		if (GetStatus() == STATUS_WRECKED) {
			moveSpeedLimit = 0.006f;
			turnSpeedLimit = 0.0015f;
			distanceLimit = 0.015f;
		} else {
			moveSpeedLimit = 0.003f;
			turnSpeedLimit = 0.0015f * 0.6f;
			distanceLimit = 0.005f;
		}

		m_vecMoveSpeedAvg = (m_vecMoveSpeedAvg + m_vecMoveSpeed) / 2.0f;
		m_vecTurnSpeedAvg = (m_vecTurnSpeedAvg + m_vecTurnSpeed) / 2.0f;

		if (m_vecMoveSpeedAvg.MagnitudeSqr() <= sq(moveSpeedLimit * CTimer::GetTimeStep()) &&
				m_vecTurnSpeedAvg.MagnitudeSqr() <= sq(turnSpeedLimit * CTimer::GetTimeStep()) &&
				m_fDistanceTravelled < distanceLimit &&
				!(m_fDamageImpulse > 0.0f && m_pDamageEntity && m_pDamageEntity->IsPed()) ||
			makeStatic) {
			m_nStaticFrames++;

			if (m_nStaticFrames > 10 || makeStatic)
				if (!CCarCtrl::MapCouldMoveInThisArea(GetPosition().x, GetPosition().y)) {
					if (!makeStatic || m_nStaticFrames > 10)
						m_nStaticFrames = 10;

					skipPhysics = true;

					m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
					m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
				}
		} else
			m_nStaticFrames = 0;
		if ((pHandling->Flags & HANDLING_IS_HELI) && m_aWheelSpeed[1] > 0.0f) {
			skipPhysics = false;
			m_nStaticFrames = 0;
		}
	}

	// Postpone
	for (int32 i = 0; i < 4; i++)
		if (m_aGroundPhysical[i]) {
			bRestingOnPhysical = true;
			if (!CWorld::bForceProcessControl && m_aGroundPhysical[i]->bIsInSafePosition) {
				SetWasPostponed(true);
				return;
			}
		}

	if (bRestingOnPhysical) {
		skipPhysics = false;
		m_nStaticFrames = 0;
	}

	VehicleDamage(0.0f, 0);

	// special control
	if (CEntity::GetModelIndex() == MI_RHINO) {
		TankControl();
		BlowUpCarsInPath();
	} else if (GetModelIndex() == MI_VOODOO)
		HydraulicControl();
	else if (CVehicle::bCheat3 || carHasNitro) {
		// Make vehicle jump when horn is sounded
		if (GetStatus() == STATUS_PLAYER && m_vecMoveSpeed.MagnitudeSqr() > sq(0.2f) &&
			//! @bug game checks [0] four times, instead of all wheels
			m_aSuspensionSpringRatio[0] < 1.0f && CPad::GetPad(0)->HornJustDown()) {
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_HYDRAULIC_1, 0.0f);
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_JUMP, 1.0f);

			CParticle::AddParticle(
				PARTICLE_ENGINE_STEAM, m_aWheelColPoints[0].point + 0.5f * GetUp(), 1.3f * m_vecMoveSpeed, nil, 2.5f);
			CParticle::AddParticle(
				PARTICLE_ENGINE_SMOKE, m_aWheelColPoints[0].point + 0.5f * GetUp(), 1.2f * m_vecMoveSpeed, nil, 2.0f);

			CParticle::AddParticle(
				PARTICLE_ENGINE_STEAM, m_aWheelColPoints[2].point + 0.5f * GetUp(), 1.3f * m_vecMoveSpeed, nil, 2.5f);
			CParticle::AddParticle(
				PARTICLE_ENGINE_SMOKE, m_aWheelColPoints[2].point + 0.5f * GetUp(), 1.2f * m_vecMoveSpeed, nil, 2.0f);

			CParticle::AddParticle(PARTICLE_ENGINE_STEAM, m_aWheelColPoints[0].point + 0.5f * GetUp() - GetForward(),
				1.3f * m_vecMoveSpeed, nil, 2.5f);
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE, m_aWheelColPoints[0].point + 0.5f * GetUp() - GetForward(),
				1.2f * m_vecMoveSpeed, nil, 2.0f);

			CParticle::AddParticle(PARTICLE_ENGINE_STEAM, m_aWheelColPoints[2].point + 0.5f * GetUp() - GetForward(),
				1.3f * m_vecMoveSpeed, nil, 2.5f);
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE, m_aWheelColPoints[2].point + 0.5f * GetUp() - GetForward(),
				1.2f * m_vecMoveSpeed, nil, 2.0f);

			ApplyMoveForce(m_fMass * 0.4f * CVector(0.0f, 0.0f, 1.0f));
			ApplyTurnForce(m_fTurnMass * 0.01f * GetUp(), 1.0f * GetForward());
		}
	}

	if (GetStatus() == STATUS_PHYSICS || GetStatus() == STATUS_SIMPLE)
		if (AutoPilot.m_nCarMission == MISSION_HELI_FLYTOCOORS || AutoPilot.m_nCarMission == MISSION_PLANE_FLYTOCOORS)
			skipPhysics = true;

	if (skipPhysics) {
		bHasContacted = false;
		bIsInSafePosition = false;
		bWasPostponed = false;
		bHasHitWall = false;
		m_nCollisionRecords = 0;
		bHasCollided = false;
		bVehicleColProcessed = false;
		bAudioChangingGear = false;
		m_nDamagePieceType = 0;
		m_fDamageImpulse = 0.0f;
		m_pDamageEntity = nil;
		m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
		m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
		m_fTireTemperature = 1.0f;
	} else {
		// This has to be done if ProcessEntityCollision wasn't called
		if (!bVehicleColProcessed) {
			CMatrix mat(GetMatrix());
			bIsStuck = false;
			bHasContacted = false;
			bIsInSafePosition = false;
			bWasPostponed = false;
			bHasHitWall = false;
			m_fDistanceTravelled = 0.0f;
			m_bIsVehicleBeingShifted = false;
			bSkipLineCol = false;
			ApplyMoveSpeed();
			ApplyTurnSpeed();
			uint16 i = 0;
			while (CheckCollision() && i++ < 5) {
				GetMatrix() = mat;
				ApplyMoveSpeed();
				ApplyTurnSpeed();
			}
			SetIsInSafePosition(true);
			bIsStuck = false;
		}

		CPhysical::ProcessControl();

		ProcessBuoyancy();

		// Rescale spring ratios, i.e. subtract wheel radius
		for (int32 i = 0; i < 4; i++) {
			// wheel radius in relation to suspension line
			float wheelRadius = 1.0f - m_aSuspensionSpringLength[i] / m_aSuspensionLineLength[i];
			// rescale such that 0.0 is fully compressed and 1.0 is fully extended
			m_aSuspensionSpringRatio[i] = (m_aSuspensionSpringRatio[i] - wheelRadius) / (1.0f - wheelRadius);
		}

		CVector springDirections[4]; // normalized, in world space
		CVector contactSpeeds[4]; // speed at contact points
		CVector contactPoints[4]; // relative to model
		float springImpulse[4];
		memset(springImpulse, 0, sizeof(springImpulse));
		float speed = Abs(DotProduct(m_vecMoveSpeed, GetForward()));

		for (int32 i = 0; i < 4; i++) {
			// Set spring under certain circumstances
			if (Damage.GetWheelStatus(i) == WHEEL_STATUS_MISSING)
				m_aSuspensionSpringRatio[i] = 1.0f;
			else if (Damage.GetWheelStatus(i) == WHEEL_STATUS_BURST) {
				// wheel more bumpy the faster we are
				if (CGeneral::GetRandomNumberInRange(0, (uint16)(40 * speed) + 98) < 100) {
					m_aSuspensionSpringRatio[i] += 0.3f * (m_aSuspensionLineLength[i] - m_aSuspensionSpringLength[i]) /
						m_aSuspensionSpringLength[i];
					if (m_aSuspensionSpringRatio[i] > 1.0f)
						m_aSuspensionSpringRatio[i] = 1.0f;
				}
			} else if (CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[i].surfaceB.type) == ADHESIVE_SAND &&
				CEntity::GetModelIndex() != MI_RHINO) {
				float f = 0.4f;
				f = Max(f, 1.0f - speed * 0.7f / 0.3f - 0.7f * CWeather::WetRoads);
				m_aSuspensionSpringRatio[i] += f * 0.35f * (m_aSuspensionLineLength[i] - m_aSuspensionSpringLength[i]) /
					m_aSuspensionSpringLength[i];
				if (m_aSuspensionSpringRatio[i] > 1.0f)
					m_aSuspensionSpringRatio[i] = 1.0f;
			}

			// get points and directions if spring is compressed
			springDirections[i] = -GetUp();
			if (m_aSuspensionSpringRatio[i] < 1.0f)
				contactPoints[i] = m_aWheelColPoints[i].point - GetPosition();
			else
				contactPoints[i] = CVector(0.0f, 0.0f, 0.0f);
		}

		// Make springs push up vehicle
		for (int32 i = 0; i < 4; i++) {
			if (m_aSuspensionSpringRatio[i] < 1.0f) {
				float bias = pHandling->fSuspensionBias;
				if (i == CARWHEEL_REAR_LEFT || i == CARWHEEL_REAR_RIGHT)
					bias = 1.0f - bias;

				ApplySpringCollisionAlt(pHandling->fSuspensionForceLevel, springDirections[i], contactPoints[i],
					m_aSuspensionSpringRatio[i], bias, m_aWheelColPoints[i].normal, springImpulse[i]);

				m_aWheelSkidmarkUnk[i] = false;
				switch (m_aWheelColPoints[i].GetSurfaceB()) {
				case SURFACE_SAND:
				case SURFACE_SAND_BEACH:
					m_aWheelSkidmarkType[i] = SKIDMARK_SANDY;
					m_aWheelSkidmarkUnk[i] = true;
					break;
				case SURFACE_GRASS:
				case SURFACE_MUD_DRY: m_aWheelSkidmarkType[i] = SKIDMARK_MUDDY; break;
				default: m_aWheelSkidmarkType[i] = SKIDMARK_NORMAL; break;
				}
			}
		}

		// Get speed at contact points
		for (uint16 i = 0; i < 4; i++) {
			contactSpeeds[i] = GetSpeed(contactPoints[i]);
			if (m_aGroundPhysical[i]) {
				// subtract movement of physical we're standing on
				contactSpeeds[i] -= m_aGroundPhysical[i]->GetSpeed(m_aGroundOffset[i]);
				// this shouldn't be reset because we still need it below
				m_aGroundPhysical[i] = nil;
			}
			if (m_aSuspensionSpringRatio[i] < 1.0f && m_aWheelColPoints[i].GetNormal().z > 0.35f)
				springDirections[i] = -m_aWheelColPoints[i].GetNormal();
		}

		// dampen springs
		for (uint16 i = 0; i < 4; i++)
			if (m_aSuspensionSpringRatio[i] < 0.99999f)
				ApplySpringDampening(pHandling->fSuspensionDampingLevel, springImpulse[i], springDirections[i],
					contactPoints[i], contactSpeeds[i]);

		// Get speed at contact points again
		for (int32 i = 0; i < 4; i++) {
			contactSpeeds[i] = GetSpeed(contactPoints[i]);
			if (m_aGroundPhysical[i]) {
				// subtract movement of physical we're standing on
				contactSpeeds[i] -= m_aGroundPhysical[i]->GetSpeed(m_aGroundOffset[i]);
				m_aGroundPhysical[i] = nil;
			}
		}

		float fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward());

		// Count how many wheels are touching the ground

		m_nWheelsOnGround = 0;
		m_nDriveWheelsOnGroundPrev = m_nDriveWheelsOnGround;
		m_nDriveWheelsOnGround = 0;

		for (int32 i = 0; i < 4; i++) {
			if (m_aSuspensionSpringRatio[i] < 1.0f)
				m_aWheelTimer[i] = 4.0f;
			else
				m_aWheelTimer[i] = MaxF(0.0f, m_aWheelTimer[i] - CTimer::GetTimeStep());

			if (m_aWheelTimer[i] > 0.0f) {
				m_nWheelsOnGround++;
				switch (pHandling->Transmission.nDriveType) {
				case '4': m_nDriveWheelsOnGround++; break;
				case 'R':
					if (i == CARWHEEL_REAR_LEFT || i == CARWHEEL_REAR_RIGHT)
						m_nDriveWheelsOnGround++;
					break;
				case 'F':
					if (i == CARWHEEL_FRONT_LEFT || i == CARWHEEL_FRONT_RIGHT)
						m_nDriveWheelsOnGround++;
					break;
				}
			}
		}

		float acceleration = pHandling->Transmission.CalculateDriveAcceleration(m_fGasPedal, m_nCurrentGear,
			m_fChangeGearTime, fwdSpeed, &unk_614, &unk_618, m_nDriveWheelsOnGround, strongGrip1 || CVehicle::bCheat3);
		acceleration /= m_fForceMultiplier;

		if ((pHandling->Flags & HANDLING_IS_HELI) || (pHandling->Flags & HANDLING_IS_PLANE))
			acceleration = 0.0f;

		if (Abs(acceleration) > 0.0f)
			unk_26C += Abs(acceleration);
		else
			unk_26C = 0.0f;

		brake = m_fBrakePedal * pHandling->fBrakeDeceleration * CTimer::GetTimeStep();

		float traction;
		//! GUESS: a test about here has no effect; which statuses it names and what it sets are not known
		if (GetStatus() != STATUS_PLAYER && GetStatus() != STATUS_PLAYER_REMOTE)
			traction = fwdSpeed; // overwritten below
		if (GetStatus() == STATUS_PHYSICS) {
			float baseTraction = 0.0004f * 10.0f * pHandling->GetTractionMultiplier();
			traction = m_fTraction * baseTraction * 0.25f;
		} else
			traction = 0.0004f * 10.0f * pHandling->GetTractionMultiplier() * 0.25f;
		traction /= m_fForceMultiplier;
		if (CVehicle::bCheat3)
			traction *= 4.0f;

		if (FindPlayerVehicle() && FindPlayerVehicle() == this) {
			if (CPad::GetPad(0)->CarGunJustDown()) {
				if (m_bombType == CARBOMB_TIMED) {
					m_bombType = CARBOMB_TIMEDACTIVE;
					m_nBombTimer = 7000;
					m_pBlowUpEntity = FindPlayerPed();
					CGarages::TriggerMessage("GA_12", -1, 3000, -1);
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_BOMB_TIMED_ACTIVATED, 1.0f);
				} else if (m_bombType == CARBOMB_ONIGNITION) {
					m_bombType = CARBOMB_ONIGNITIONACTIVE;
					CGarages::TriggerMessage("GA_12", -1, 3000, -1);
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_BOMB_ONIGNITION_ACTIVATED, 1.0f);
				}
			}
		} else if (strongGrip1 || CVehicle::bCheat3) {
			traction *= 1.2f;
			acceleration *= 1.4f;
			if (strongGrip2 || CVehicle::bCheat3) {
				traction *= 1.3f;
				acceleration *= 1.4f;
			}
		}

		// Limit the steering of the player's car at high speed
		static float fSteerLimitMult = 4.0f; // name ours
		if (fSteerLimitMult > 0.0f) {
			float f;
			if (fwdSpeed > 0.01f && (m_aWheelTimer[0] > 0.0f || m_aWheelTimer[1] > 0.0f) &&
				GetStatus() == STATUS_PLAYER) {
				CColPoint point;
				float sideSpeed = DotProduct(m_vecMoveSpeed, GetRight());
				point.surfaceA.type = SURFACE_WHEELBASE;
				point.surfaceB.type = SURFACE_TARMAC;
				float adhesion = CSurfaceTable::GetAdhesiveLimit(point);
				float wheelTraction = traction * 4.0f;
				float sideForce = fSteerLimitMult * wheelTraction * adhesion;
				f = Min(1.0f, sideForce / SQR(fwdSpeed));
				f = Asin(f) / DEGTORAD(pHandling->fSteeringLock);
				if (m_fSteerAngle < 0.0f && sideSpeed > 0.05f || m_fSteerAngle > 0.0f && sideSpeed < -0.05f ||
					bIsHandbrakeOn)
					f = 1.0f;
				f = Min(1.0f, f);
			} else
				f = 1.0f;
			m_fSteerAngle *= f;
		}

		// Process the wheels

		bool rearWheelsFirst = (pHandling->Flags & HANDLING_REARWHEEL_1ST) != 0;
		if (!rearWheelsFirst)
			ProcessCarWheelPair(CARWHEEL_FRONT_LEFT, CARWHEEL_FRONT_RIGHT, m_fSteerAngle, contactSpeeds, contactPoints,
				traction, acceleration, brake, true);
		ProcessCarWheelPair(CARWHEEL_REAR_LEFT, CARWHEEL_REAR_RIGHT, -999.0f, contactSpeeds, contactPoints, traction,
			acceleration, brake, false);
		if (rearWheelsFirst)
			ProcessCarWheelPair(CARWHEEL_FRONT_LEFT, CARWHEEL_FRONT_RIGHT, m_fSteerAngle, contactSpeeds, contactPoints,
				traction, acceleration, brake, true);

		for (int32 i = 0; i < 4; i++) {
			float wheelPos = colModel->lines[i].p0.z;
			if (m_aSuspensionSpringRatio[i] > 0.0f)
				wheelPos -= m_aSuspensionSpringRatio[i] * m_aSuspensionSpringLength[i];
			if (CEntity::GetModelIndex() == MI_VOODOO && bUsingSpecialColModel)
				m_aWheelPosition[i] = wheelPos;
			else
				m_aWheelPosition[i] += (wheelPos - m_aWheelPosition[i]) * 0.75f;
		}

		// Process horn

		if (GetStatus() == STATUS_PLAYER) {
			if (UsesSiren()) {
				if (!Pads[0].bHornHistory[Pads[0].iCurrHornHistory]) {
					if (Pads[0].bHornHistory[(Pads[0].iCurrHornHistory + CPad::HORNHISTORY_SIZE - 1) %
							CPad::HORNHISTORY_SIZE] &&
						!Pads[0].bHornHistory[(Pads[0].iCurrHornHistory + 1) % CPad::HORNHISTORY_SIZE]) {
						m_nCarHornTimer = 0;
						if (m_bSirenOrAlarm)
							m_bSirenOrAlarm = false;
						else
							m_bSirenOrAlarm = true;
					} else
						m_nCarHornTimer = 0;
				} else if (Pads[0].bHornHistory[(Pads[0].iCurrHornHistory + CPad::HORNHISTORY_SIZE - 1) %
							   CPad::HORNHISTORY_SIZE] &&
					Pads[0].bHornHistory[(Pads[0].iCurrHornHistory + 1) % CPad::HORNHISTORY_SIZE])
					m_nCarHornTimer = 1;
				else
					m_nCarHornTimer = 0;
			} else if (CEntity::GetModelIndex() != MI_VOODOO && !CVehicle::bCheat3 && !carHasNitro) {
				if (!IsAlarmOn()) {
					if (Pads[0].GetHorn())
						m_nCarHornTimer = 1;
					else
						m_nCarHornTimer = 0;
				}
			}
		} else if (!IsAlarmOn())
			ReduceHornCounter();

		// Flying

		bool playRotorSound = false;
		if (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PLAYER_REMOTE || GetStatus() == STATUS_PHYSICS) {
			if ((GetModelIndex() == MI_DODO || bAllDodosCheat) && m_vecMoveSpeed.Magnitude() > 0.0f &&
				CTimer::GetTimeStep() > 0.0f) {
				if (GetModelIndex() == MI_DODO)
					FlyingControl(FLIGHT_MODEL_DODO);
				else
					FlyingControl(FLIGHT_MODEL_PLANE);
			} else if (CEntity::GetModelIndex() == MI_RCBARON) {
				FlyingControl(FLIGHT_MODEL_RCPLANE);
			} else if ((pHandling->Flags & HANDLING_IS_HELI) || bAllCarCheat) {
				{
					// Speed up rotor
					if (m_aWheelSpeed[1] < 0.22f && !bIsInWater) {
						if (GetModelIndex() == MI_RCRAIDER || GetModelIndex() == MI_RCGOBLIN)
							m_aWheelSpeed[1] += 0.003f;
						else
							m_aWheelSpeed[1] += 0.001f;
					}

					// Fly
					if (m_aWheelSpeed[1] > 0.15f) {
						if (GetModelIndex() == MI_RCRAIDER || GetModelIndex() == MI_RCGOBLIN)
							FlyingControl(FLIGHT_MODEL_RCHELI);
						else if (m_nWheelsOnGround < 4 && !(GetModelIndex() == MI_SEASPAR && bTouchingWater != false) ||
							CPad::GetPad(0)->GetAccelerate() != 0 || CPad::GetPad(0)->GetCarGunUpDown() > 1.0f ||
							Abs(m_vecMoveSpeed.x) > 0.02f || Abs(m_vecMoveSpeed.y) > 0.02f ||
							Abs(m_vecMoveSpeed.z) > 0.02f)
							FlyingControl(FLIGHT_MODEL_HELI);
					}
				}

				// Blade collision
				if (m_aWheelSpeed[1] > 0.1f * 0.15f && m_aCarNodes[CAR_BONNET]) {
					CMatrix mat;
					mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_BONNET]));
					if (GetModelIndex() == MI_RCRAIDER || GetModelIndex() == MI_RCGOBLIN)
						DoBladeCollision(mat.GetPosition(), GetMatrix(), ROTOR_TOP, 0.72f, 0.9f);
					else if (GetModelIndex() == MI_SPARROW || GetModelIndex() == MI_SEASPAR)
						DoBladeCollision(mat.GetPosition(), GetMatrix(), ROTOR_TOP, 5.15f, 0.8f);
					else if (GetModelIndex() == MI_HUNTER)
						DoBladeCollision(mat.GetPosition(), GetMatrix(), ROTOR_TOP, 6.15f, 0.5f);
					else
						DoBladeCollision(mat.GetPosition(), GetMatrix(), ROTOR_TOP, 6.15f, 1.0f);
				}

				// Heli weapons
				if (GetModelIndex() == MI_HUNTER && GetStatus() == STATUS_PLAYER) {
					// Hunter rockets
					if (CPad::GetPad(0)->CarGunJustDown() && CTimer::GetTimeInMilliseconds() > m_nGunFiringTime + 350) {
						CWeapon gun(WEAPONTYPE_ROCKETLAUNCHER, 100);
						CVector source = vecHunterRocketPos;
						source = GetMatrix() * source +
							Max(0.0f, DotProduct(m_vecMoveSpeed, GetForward())) * GetForward() * CTimer::GetTimeStep();
						gun.FireProjectile(this, &source, 0.0f);

						source = vecHunterRocketPos;
						source.x = -source.x;
						source = GetMatrix() * source +
							Max(0.0f, DotProduct(m_vecMoveSpeed, GetForward())) * GetForward() * CTimer::GetTimeStep();
						gun.FireProjectile(this, &source, 0.0f);

						DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
						m_nGunFiringTime = CTimer::GetTimeInMilliseconds();
						// Hunter gun
					} else if (CPad::GetPad(0)->GetHandBrake() &&
						CTimer::GetTimeInMilliseconds() > m_nGunFiringTime + 60) {
						CWeapon gun(WEAPONTYPE_HELICANNON, 5000);
						CVector source = vecHunterGunPos;
						source = GetMatrix() * source + m_vecMoveSpeed * CTimer::GetTimeStep();
						gun.FireInstantHit(this, &source);
						CWeapon::AddGunshell(this, source, CVector2D(0.0f, 0.1f), 0.025f);
						DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
						m_nGunFiringTime = CTimer::GetTimeInMilliseconds();
					}
				} else if (GetModelIndex() == MI_SEASPAR && GetStatus() == STATUS_PLAYER) {
					// Sea sparrow gun
					if (CPad::GetPad(0)->GetHandBrake() && CTimer::GetTimeInMilliseconds() > m_nGunFiringTime + 40) {
						CWeapon gun(WEAPONTYPE_M4, 5000);
						CVector source = vecSeaSparrowGunPos;
						source = GetMatrix() * source + m_vecMoveSpeed * CTimer::GetTimeStep();
						gun.FireInstantHit(this, &source);
						CWeapon::AddGunshell(this, source, CVector2D(0.0f, 0.1f), 0.025f);
						DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
						m_nGunFiringTime = CTimer::GetTimeInMilliseconds();
					}
				}

				if (GetModelIndex() != MI_RCRAIDER && GetModelIndex() != MI_RCGOBLIN)
					if (m_aWheelSpeed[1] < 0.154f && m_aWheelSpeed[1] > 0.0044f)
						playRotorSound = true;
			}
		} else {
			if ((pHandling->Flags & HANDLING_IS_HELI)) {
				bEngineOn = false;
				if (GetStatus() != STATUS_WRECKED) {
					if (m_aWheelSpeed[1] > 0.0005f)
						m_aWheelSpeed[1] -= 0.0005f;
					else
						m_aWheelSpeed[1] = 0.0f;
				} else
					m_aWheelSpeed[1] = 0.0f;
				if (GetModelIndex() != MI_RCRAIDER && GetModelIndex() != MI_RCGOBLIN)
					if (m_aWheelSpeed[1] < 0.154f && m_aWheelSpeed[1] > 0.0044f)
						playRotorSound = true;
			}
		}

		// Play rotor sound
		if (playRotorSound && m_aCarNodes[CAR_BONNET]) {
			CVector camDist = TheCamera.GetPosition() - GetPosition();
			float distSq = camDist.MagnitudeSqr();
			if (distSq < SQR(20.0f) && Abs(m_fPropellerRotation - m_aWheelRotation[1]) > DEGTORAD(30.0f)) {
				CMatrix mat;
				CMatrix unused; //! GUESS: unused, inferred from the size of the frame
				mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_BONNET]));
				CVector blade = mat.GetRight();
				blade = Multiply3x3(GetMatrix(), blade);
				float dist = Max(0.01f, Sqrt(distSq));
				camDist *= 1.0f / dist;
				if (Abs(DotProduct(camDist, blade)) > HELI_ROTOR_DOTPROD_LIMIT) {
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_HELI_BLADE, 0.0f);
					m_fPropellerRotation = m_aWheelRotation[1];
				}
			}
		}
	}

	// Process car on fire
	// A similar calculation of damagePos is done elsewhere for smoke

	uint8 engineStatus = Damage.GetEngineStatus();
#ifndef LCS_LIBRW
	//! FAKE: assigned twice
	CVector damagePos = damagePos =
		((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_positions[CAR_POS_HEADLIGHTS];
#else // new compilers may lose what is assigned before the variable begins: the fire was inside the car
	CVector damagePos =
		((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_positions[CAR_POS_HEADLIGHTS];
#endif

	switch (Damage.GetDoorStatus(DOOR_BONNET)) {
	case DOOR_STATUS_OK:
	case DOOR_STATUS_SMASHED:
		// Bonnet is still there, smoke comes out at the edge
		damagePos += vecDAMAGE_ENGINE_POS_SMALL;
		break;
	case DOOR_STATUS_SWINGING:
	case DOOR_STATUS_MISSING:
		// Bonnet is gone, smoke comes out at the engine
		damagePos += vecDAMAGE_ENGINE_POS_BIG;
		break;
	}

	// move fire forward if in first person
	if (this == FindPlayerVehicle() && TheCamera.GetLookingForwardFirstPerson())
		if (m_fHealth < 250.0f && GetStatus() != STATUS_WRECKED) {
			if (CEntity::GetModelIndex() == MI_FIRETRUCK)
				damagePos += CVector(0.0f, 3.0f, -0.2f);
			else
				damagePos += CVector(0.0f, 1.2f, -0.8f);
		}

	damagePos = GetMatrix() * damagePos;
	damagePos.z += 0.15f;

	if (m_fHealth < 250.0f && GetStatus() != STATUS_WRECKED) {
		// Car is on fire

		CVector coors = damagePos;
		CVector fireDir;
		fireDir.x = 0.0f;
		fireDir.y = 0.0f;
		fireDir.z = CGeneral::GetRandomNumberInRange(2.25f * 0.005f, 2.25f * 0.04f);
		CParticle::AddParticle(PARTICLE_CARFLAME, coors, fireDir, nil, 0.63f);

		CVector smokePos = coors;
		smokePos.x += CGeneral::GetRandomNumberInRange(-0.5625f, 0.5625f);
		smokePos.y += CGeneral::GetRandomNumberInRange(-0.5625f, 0.5625f);
		smokePos.z += CGeneral::GetRandomNumberInRange(0.5625f, 2.25f);
		CParticle::AddParticle(PARTICLE_CARFLAME_SMOKE, smokePos, CVector(0.0f, 0.0f, 0.0f));

		CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, damagePos, CVector(0.0f, 0.0f, 0.0f), nil, 0.5f);

		// Blow up car after 5 seconds
		m_fFireBlowUpTimer += CTimer::GetTimeStepInMilliseconds();
		if (m_fFireBlowUpTimer > 5000.0f)
			BlowUpCar(m_pSetOnFireEntity);
	} else
		m_fFireBlowUpTimer = 0.0f;

	// Decrease car health if engine is damaged badly
	if (engineStatus > ENGINE_STATUS_ON_FIRE && m_fHealth > 250.0f)
		m_fHealth -= 2.0f;

	ProcessDelayedExplosion();

	if (m_bSirenOrAlarm && (CTimer::GetFrameCounter() & 7) == 5 && UsesSiren() &&
		CEntity::GetModelIndex() != MI_MRWHOOP)
		CCarAI::MakeWayForCarWithSiren(this);

	// Find out how much to shake the pad depending on suspension and ground surface

	float suspShake = 0.0f;
	float surfShake = 0.0f;
	float wheelspin = 0.0f;
	float speedsq = m_vecMoveSpeed.MagnitudeSqr();
	for (int32 i = 0; i < 4; i++) {
		float suspChange = m_aSuspensionSpringRatioPrev[i] - m_aSuspensionSpringRatio[i];
		if (suspChange > 0.1f && !drivingInSand && speedsq > SQR(0.2f)) {
			if (Damage.GetWheelStatus(i) == WHEEL_STATUS_BURST)
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_JUMP_2, suspChange);
			else
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_JUMP, suspChange);
			if (suspChange > suspShake)
				suspShake = suspChange;
		}

		if (m_aWheelColPoints[i].GetSurfaceB() == SURFACE_GRAVEL ||
			m_aWheelColPoints[i].GetSurfaceB() == SURFACE_WATER ||
			m_aWheelColPoints[i].GetSurfaceB() == SURFACE_HEDGE) {
			if (surfShake < 0.2f)
				surfShake = 0.3f;
		} else if (m_aWheelColPoints[i].GetSurfaceB() == SURFACE_MUD_DRY) {
			if (surfShake < 0.1f)
				surfShake = 0.2f;
		} else if (m_aWheelColPoints[i].GetSurfaceB() == SURFACE_GRASS) {
			if (surfShake < 0.05f)
				surfShake = 0.1f;
		}

		if (this == FindPlayerVehicle()) {
			//! @bug this only observes one of the wheels
			if (Abs(suspChange) > 0.05f)
				TheCamera.m_bVehicleSuspenHigh = true;
			else
				TheCamera.m_bVehicleSuspenHigh = false;
		}

		if (m_aWheelTimer[i] <= 0.0f && (m_fGasPedal > 0.5f || m_fGasPedal < -0.5f) &&
			((i == CARWHEEL_FRONT_LEFT || i == CARWHEEL_FRONT_RIGHT) &&
					pmod_HandlingManager->HasFrontWheelDrive(pHandling->nIdentifier) ||
				(i == CARWHEEL_REAR_LEFT || i == CARWHEEL_REAR_RIGHT) &&
					pmod_HandlingManager->HasRearWheelDrive(pHandling->nIdentifier)))
			wheelspin += fWheelspinInAir;
		else if (m_aWheelState[i] == WHEEL_STATE_SPINNING)
			wheelspin += fWheelspinOnGround;

		m_aSuspensionSpringRatioPrev[i] = m_aSuspensionSpringRatio[i];
		m_aSuspensionSpringRatio[i] = 1.0f;
	}

	if (pHandling->Transmission.nDriveType == '4')
		wheelspin *= 0.25f;
	else
		wheelspin *= 0.5f;
	float f;
	if (wheelspin < m_fWheelspinShake)
		f = Pow(fWheelspinDecay, CTimer::GetTimeStep());
	else
		f = Pow(fWheelspinRise, CTimer::GetTimeStep());
	m_fWheelspinShake = f * m_fWheelspinShake + (1.0f - f) * wheelspin;

	// Shake pad

	float speed = 0.0f;
	if (!drivingInSand && (suspShake > 0.0f || surfShake > 0.0f) && GetStatus() == STATUS_PLAYER) {
		speed = m_vecMoveSpeed.MagnitudeSqr();
		if (speed > sq(0.1f)) {
			speed = Sqrt(speed);
			if (suspShake > 0.0f) {
				uint8 freq = Min(250.0f, 200.0f * suspShake * speed * 2000.0f / m_fMass + 100.0f);
				uint16 time = 20000.0f * CTimer::GetTimeStep() / freq;
				CPad::GetPad(0)->StartShake(time, freq);
			} else {
				uint8 freq = Min(150.0f, 200.0f * surfShake * speed * 2000.0f / m_fMass + 40.0f);
				uint16 time = 5000.0f * CTimer::GetTimeStep() / freq;
				CPad::GetPad(0)->StartShake(time, freq);
			}
		}
	}

	bVehicleColProcessed = false;
	bAudioChangingGear = false;

	if (!bWarnedPeds && GetVehicleAppearance() != VEHICLE_APPEARANCE_HELI &&
		GetVehicleAppearance() != VEHICLE_APPEARANCE_PLANE)
		CCarCtrl::ScanForPedDanger(this);

	// Turn around at the edge of the world
	// TODO: make the numbers defines

	float heading = 0.0f;
	if (px > 1950.0f) {
		if (m_vecMoveSpeed.x > 0.0f)
			m_vecMoveSpeed.x = -m_vecMoveSpeed.x;
		heading = GetHeading();
		if (heading < 0.0f) // going east
			SetHeading(-heading);
	} else if (px < -1950.0f) {
		if (m_vecMoveSpeed.x < 0.0f)
			m_vecMoveSpeed.x = -m_vecMoveSpeed.x;
		heading = GetHeading();
		if (heading > 0.0f) // going west
			SetHeading(-heading);
	}
	if (py > 1950.0f) {
		if (m_vecMoveSpeed.y > 0.0f)
			m_vecMoveSpeed.y = -m_vecMoveSpeed.y;
		heading = GetHeading();
		if (heading < HALFPI && heading > 0.0f)
			SetHeading(PI - heading);
		else if (heading < -HALFPI && heading < 0.0f)
			SetHeading(-PI - heading);
	} else if (py < -1950.0f) {
		if (m_vecMoveSpeed.y < 0.0f)
			m_vecMoveSpeed.y = -m_vecMoveSpeed.y;
		heading = GetHeading();
		if (heading > HALFPI)
			SetHeading(PI - heading);
		else if (heading < -HALFPI)
			SetHeading(-PI - heading);
	}

	if (bInfiniteMass) {
		m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
		m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
		m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
	} else if (!skipPhysics && (m_fGasPedal == 0.0f && brake == 0.0f || GetStatus() == STATUS_WRECKED)) {
		if (Abs(m_vecMoveSpeed.x) < 0.005f && Abs(m_vecMoveSpeed.y) < 0.005f && Abs(m_vecMoveSpeed.z) < 0.005f &&
			!(m_fDamageImpulse > 0.0f && GetDamageEntity() == FindPlayerPed()) &&
			(m_aSuspensionSpringRatioPrev[0] < 1.0f || m_aSuspensionSpringRatioPrev[1] < 1.0f ||
				m_aSuspensionSpringRatioPrev[2] < 1.0f || m_aSuspensionSpringRatioPrev[3] < 1.0f)) {
			m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			m_vecTurnSpeed.z = 0.0f;
		}
	}

	if ((pHandling->Flags & HANDLING_IS_HELI) && bHeliDestroyed && !bRenderScorched) {
		ApplyMoveForce(0.0f, 0.0f, -2.0f * CTimer::GetTimeStep());
		m_vecTurnSpeed.z += -0.002f * CTimer::GetTimeStep();
		m_vecTurnSpeed.x += -0.0002f * CTimer::GetTimeStep();

		RslRGBA colour = { 84, 84, 84, 255 };
		CParticle::AddParticle(PARTICLE_ENGINE_SMOKE, GetMatrix() * CVector(0.0f, -10.0f, 0.0f),
			CVector(0.0f, 0.0f, 0.0f), nil, 0.7f, colour, 0, 0, 0, 3000);

		if ((CWorld::TestSphereAgainstWorld(GetPosition(), 10.0f, this, true, false, false, false, false, false) ||
				GetPosition().z < 0.0f) &&
			!bRenderScorched) {
			CExplosion::AddExplosion(this, nil, EXPLOSION_CAR, GetPosition(), 0, true, true, false);
			bRenderScorched = true;
		}
	}

	bool isHeli = false;
	if ((pHandling->Flags & HANDLING_IS_HELI)) {
		isHeli = true;
		m_aWheelRotation[1] += m_aWheelSpeed[1] * CTimer::GetTimeStep();
		m_aWheelRotation[1] = fmodf(m_aWheelRotation[1], TWOPI);
		m_aWheelRotation[3] += -2.3f * m_aWheelSpeed[1] * CTimer::GetTimeStep();
		m_aWheelRotation[3] = fmodf(m_aWheelRotation[3], TWOPI);
	}

	// Turn the wheels
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
	CVector unused[4]; //! GUESS: unused, inferred from the size of the frame
	CVector contactSpeeds[4];
	CVector contactPoints[4];
	float s = Sin(m_fSteerAngle);
	float c = Cos(m_fSteerAngle);
	CVector steerFwd = Multiply3x3(GetMatrix(), CVector(-s, c, 0.0f));
	CVector wheelFwd = GetForward();
	for (uint16 i = 0; i < 4; i++) {
		if (m_aWheelTimer[i] > 0.0f && (!isHeli || i == CARWHEEL_FRONT_LEFT || i == CARWHEEL_FRONT_RIGHT)) {
			contactPoints[i] = m_aWheelColPoints[i].point - GetPosition();
			contactSpeeds[i] = GetSpeed(contactPoints[i]);
			if (i == CARWHEEL_FRONT_LEFT || i == CARWHEEL_FRONT_RIGHT)
				m_aWheelSpeed[i] =
					ProcessWheelRotation(m_aWheelState[i], steerFwd, contactSpeeds[i], 0.5f * mi->m_wheelScale);
			else
				m_aWheelSpeed[i] =
					ProcessWheelRotation(m_aWheelState[i], wheelFwd, contactSpeeds[i], 0.5f * mi->m_wheelScale);
			m_aWheelRotation[i] += m_aWheelSpeed[i];
		}
	}

	if (CEntity::GetModelIndex() == MI_DODO) {
		ProcessSwingingDoor(CAR_DOOR_LF, DOOR_FRONT_LEFT);
		ProcessSwingingDoor(CAR_DOOR_RF, DOOR_FRONT_RIGHT);
	} else if (CEntity::GetModelIndex() != MI_RHINO && !(pHandling->Flags & HANDLING_IS_HELI)) {
		ProcessSwingingDoor(CAR_DOOR_LF, DOOR_FRONT_LEFT);
		ProcessSwingingDoor(CAR_DOOR_RF, DOOR_FRONT_RIGHT);
		ProcessSwingingDoor(CAR_DOOR_LR, DOOR_REAR_LEFT);
		ProcessSwingingDoor(CAR_DOOR_RR, DOOR_REAR_RIGHT);
		ProcessSwingingDoor(CAR_BONNET, DOOR_BONNET);
		ProcessSwingingDoor(CAR_BOOT, DOOR_BOOT);
	}
}
float fDamagePosSpeedShift = 0.4f;
float fHeadLightRadius = 25.0f;
float fTaxiLightRadius = 1.1f;

void
CAutomobile::Teleport(CVector pos)
{
	CWorld::Remove(this);

	SetPosition(pos);
	SetOrientation(0.0f, 0.0f, 0.0f);
	SetMoveSpeed(0.0f, 0.0f, 0.0f);
	SetTurnSpeed(0.0f, 0.0f, 0.0f);

	ResetSuspension();

	CWorld::Add(this);
}

void
CAutomobile::ProcessSwingingDoor(int32 component, eDoors door)
{
	uint8 status = Damage.GetDoorStatus(door);
	if (status != DOOR_STATUS_SWINGING)
		return;

	if (m_aCarNodes[component] == nil)
		return;

	CMatrix mat(RslNodeGetMatrix(m_aCarNodes[component]));
	CVector pos = mat.GetPosition();
	float axes[3] = { 0.0f, 0.0f, 0.0f };

	Doors[door].Process(this);
	axes[Doors[door].GetAxis()] = Doors[door].GetAngle();
	mat.SetRotate(axes[0], axes[1], axes[2]);
	mat.Translate(pos);
	mat.UpdateRW();

	// make wind rip off bonnet
	if (door == DOOR_BONNET && Doors[DOOR_BONNET].m_nDoorState == DOORST_OPEN &&
		DotProduct(m_vecMoveSpeed, GetForward()) > 0.4f) {
		CObject *comp = SpawnFlyingComponent(CAR_BONNET, COMPGROUP_DOOR);
		// make both doors invisible on car
		SetComponentVisibility(m_aCarNodes[CAR_BONNET], ELEMENT_FLAG_NONE);
		Damage.SetDoorStatus(DOOR_BONNET, DOOR_STATUS_MISSING);

		if (comp) {
			if (CGeneral::GetRandomNumber() & 1)
				comp->m_vecMoveSpeed = 0.4f * m_vecMoveSpeed + 0.1f * GetRight() + 0.5f * GetUp();
			else
				comp->m_vecMoveSpeed = 0.4f * m_vecMoveSpeed - 0.1f * GetRight() + 0.5f * GetUp();
			comp->ApplyTurnForce(10.0f * GetUp(), GetForward());
		}
	}
}

CObject *
CAutomobile::RemoveBonnetInPedCollision()
{
	if (Damage.GetDoorStatus(DOOR_BONNET) == DOOR_STATUS_SWINGING) {
		CDoor &bonnet = Doors[DOOR_BONNET];
		float angle = bonnet.GetAngle();
		if (angle > bonnet.RetAngleWhenOpen() * 0.4f) {
			CObject *obj = SpawnFlyingComponent(CAR_BONNET, COMPGROUP_DOOR);
			// make both doors invisible on car
			SetComponentVisibility(m_aCarNodes[CAR_BONNET], ELEMENT_FLAG_NONE);
			Damage.SetDoorStatus(DOOR_BONNET, DOOR_STATUS_MISSING);
			return obj;
		}
	}
	return nil;
}

void
CAutomobile::ResetSuspension()
{
	int i;
	for (i = 0; i < 4; i++) {
		m_aSuspensionSpringRatio[i] = 1.0f;
		m_aWheelTimer[i] = 0.0f;
		m_aWheelRotation[i] = 0.0f;
		m_aWheelState[i] = WHEEL_STATE_NORMAL;
	}
}

void
CAutomobile::AddDamagedVehicleParticles()
{
	if (this == FindPlayerVehicle() && TheCamera.GetLookingForwardFirstPerson())
		return;
	if (this != FindPlayerVehicle() && (CTimer::GetFrameCounter() + m_randomSeed) & 1)
		return;
	if (m_fHealth < 650.0f) {
		CVector direction = fSpeedMult[5] * m_vecMoveSpeed;
		CVector damagePos =
			((CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex()))->m_positions[CAR_POS_HEADLIGHTS];

		switch (Damage.GetDoorStatus(DOOR_BONNET)) {
		case DOOR_STATUS_OK:
		case DOOR_STATUS_SMASHED:
			// Bonnet is still there, smoke comes out at the edge
			damagePos += vecDAMAGE_ENGINE_POS_SMALL;
			break;
		case DOOR_STATUS_SWINGING:
		case DOOR_STATUS_MISSING:
			// Bonnet is gone, smoke comes out at the engine
			damagePos += vecDAMAGE_ENGINE_POS_BIG;
			break;
		}

		if (CEntity::GetModelIndex() == MI_BFINJECT)
			damagePos = CVector(0.3f, -1.5f, -0.1f);
		else if (CEntity::GetModelIndex() == MI_CADDY)
			damagePos = CVector(0.6f, -1.0f, -0.25f);
		else if (pHandling->Flags & HANDLING_IS_HELI) {
			damagePos.x = 0.4f * GetColModel()->boundingBox.max.x;
			damagePos.y = 0.2f * GetColModel()->boundingBox.min.y;
			damagePos.z = 0.3f * GetColModel()->boundingBox.max.z;
		} else
			damagePos.z += fDamagePosSpeedShift * (GetColModel()->boundingBox.max.z - damagePos.z) *
				DotProduct(m_vecMoveSpeed, GetForward());
		damagePos = GetMatrix() * damagePos;
		damagePos.z += 0.15f;

		bool electric = pHandling->Transmission.nEngineType == 'E';

		if (electric && m_fHealth < 320.0f && m_fHealth > 1.0f) {
			float speed = m_vecMoveSpeed.Magnitude();
			direction = 0.85f * m_vecMoveSpeed;
			direction += GetRight() * ((1.0f - 2.0f * speed) * CGeneral::GetRandomNumberInRange(0.0f, 0.04f));
			direction.z += 0.001f;
			int32 n = (CGeneral::GetRandomNumber() & 7) + 2;
			for (int16 i = 0; i < n; i++)
				CParticle::AddParticle(PARTICLE_SPARK_SMALL, damagePos, direction);
			if (((CTimer::GetFrameCounter() + m_randomSeed) & 7) == 0) {
				direction = 0.8f * m_vecMoveSpeed;
				CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, damagePos, direction, 0, 0.1f, 0, 0, 0, 1000);
			}
		} else if (electric && m_fHealth < 460.0f) {
			float speed = m_vecMoveSpeed.Magnitude();
			direction = 0.85f * m_vecMoveSpeed;
			direction += GetRight() * ((1.0f - 2.0f * speed) * CGeneral::GetRandomNumberInRange(0.0f, 0.04f));
			direction.z += 0.001f;
			int32 n = (CGeneral::GetRandomNumber() & 3) + 1;
			for (int16 i = 0; i < n; i++)
				CParticle::AddParticle(PARTICLE_SPARK_SMALL, damagePos, direction);
			if (((CTimer::GetFrameCounter() + m_randomSeed) & 0xF) == 0) {
				direction = 0.8f * m_vecMoveSpeed;
				CParticle::AddParticle(PARTICLE_ENGINE_SMOKE, damagePos, direction, 0, 0.1f, 0, 0, 0, 1000);
			}
		} else if (m_fHealth < 250.0f) {
			// fire, done in ProcessControl
		} else if (m_fHealth < 320.0f) {
			direction = fSpeedMult[0] * direction;
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, damagePos, direction);
		} else if (m_fHealth < 390.0f) {
			CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos, fSpeedMult[1] * direction);
			direction = fSpeedMult[2] * direction;
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE, damagePos, direction);
		} else if (m_fHealth < 460.0f) {
			if (((CTimer::GetFrameCounter() + m_randomSeed) & 3) == 0 ||
				((CTimer::GetFrameCounter() + m_randomSeed) & 3) == 2)
				CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos, fSpeedMult[3] * direction);
		} else {
			int32 seed = m_randomSeed;
			int32 rnd = (CTimer::GetFrameCounter() + seed) & 0xFF;
			if (rnd < 10 || rnd < 70 && rnd > 25 || rnd < 160 && rnd > 100 || rnd < 200 && rnd > 175 || rnd > 235)
				return;
			float speed = m_vecMoveSpeed.Magnitude();
			direction.z += 0.05f * MaxR(1.0f - 1.6f * speed, 0.0f);
			if (electric) {
				direction = 0.85f * m_vecMoveSpeed;
				direction += GetRight() * ((1.0f - 2.0f * speed) * CGeneral::GetRandomNumberInRange(0.0f, 0.04f));
				direction.z += 0.001f;
				int32 n = (CGeneral::GetRandomNumber() & 2) + 2;
				for (int16 i = 0; i < n; i++)
					CParticle::AddParticle(PARTICLE_SPARK_SMALL, damagePos, direction);
				if (((CTimer::GetFrameCounter() + m_randomSeed) & 0xF) == 0) {
					direction = 0.8f * m_vecMoveSpeed;
					CParticle::AddParticle(PARTICLE_ENGINE_SMOKE, damagePos, direction, 0, 0.1f, 0, 0, 0, 1000);
				}
			} else {
				if (TheCamera.GetLookDirection() != LOOKING_FORWARD)
					CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos, direction, 0, 0.1f, 0, 0, 0, 1000);
				else if (((CTimer::GetFrameCounter() + m_randomSeed) & 1) == 0) {
					direction = fSpeedMult[4] * m_vecMoveSpeed;
					CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos, direction, 0, 0.1f, 0, 0, 0, 1000);
				}
			}
		}
	}
}

int32
CAutomobile::AddWheelDirtAndWater(CColPoint &colpoint, uint32 belowEffectSpeed)
{
	if (!belowEffectSpeed && colpoint.surfaceB.type != SURFACE_SAND && colpoint.surfaceB.type != SURFACE_SAND_BEACH)
		return 0;

	switch (colpoint.surfaceB.type) {
	case SURFACE_GRASS: {
		CVector pos = colpoint.point;
		CVector dir;
		dir.x = -0.05f * m_vecMoveSpeed.x;
		dir.y = -0.05f * m_vecMoveSpeed.y;
		RslRGBA colour = { 8, 24, 8, 255 };
		for (int32 i = 0; i < 4; i++) {
			float size = CGeneral::GetRandomNumberInRange(0.02f, 0.1f);
			dir.z = CGeneral::GetRandomNumberInRange(0.03f, 0.06f);
			CParticle::AddParticle(PARTICLE_WHEEL_DIRT, pos, dir, 0, size, colour);
		}
		return 0;
	}
	case SURFACE_GRAVEL: {
		CVector pos = colpoint.point;
		CVector dir;
		dir.x = -0.05f * m_vecMoveSpeed.x;
		dir.y = -0.05f * m_vecMoveSpeed.y;
		RslRGBA colour = { 64, 64, 64, 255 };
		for (int32 i = 0; i < 4; i++) {
			float size = CGeneral::GetRandomNumberInRange(0.04f, 0.09f);
			dir.z = CGeneral::GetRandomNumberInRange(0.03f, 0.06f);
			CParticle::AddParticle(PARTICLE_WHEEL_DIRT, pos, dir, 0, size, colour);
		}
		return 1;
	}
	case SURFACE_MUD_DRY: {
		CVector pos = colpoint.point;
		CVector dir;
		dir.x = -0.05f * m_vecMoveSpeed.x;
		dir.y = -0.05f * m_vecMoveSpeed.y;
		RslRGBA colour = { 64, 32, 16, 255 };
		for (int32 i = 0; i < 4; i++) {
			float size = CGeneral::GetRandomNumberInRange(0.02f, 0.06f);
			dir.z = CGeneral::GetRandomNumberInRange(0.03f, 0.06f);
			CParticle::AddParticle(PARTICLE_WHEEL_DIRT, pos, dir, 0, size, colour);
		}
		return 0;
	}
	case SURFACE_SAND:
	case SURFACE_SAND_BEACH: {
		float wetRoads;
		if (CTimer::GetFrameCounter() & 2 ||
			(wetRoads = CWeather::WetRoads) > 0.0f && CGeneral::GetRandomNumberInRange(wetRoads, 1.01f) > 0.5f)
			return 0;
		CVector pos = colpoint.point;
		CVector dir;
		dir.x = 0.5f * m_vecMoveSpeed.x;
		dir.y = 0.5f * m_vecMoveSpeed.y;
		RslRGBA colour = { 170, 165, 140, 255 };
		for (int32 i = 0; i < 1; i++) {
			float size = 2.0f * m_vecMoveSpeed.Magnitude();
			dir.z = CGeneral::GetRandomNumberInRange(0.02f, 0.055f);
			CParticle::AddParticle(PARTICLE_SAND, pos, dir, 0, size, colour);
		}
		return 0;
	}
	default:
		if (CWeather::WetRoads > 0.01f) {
			CVector pos = colpoint.point;
			pos.z += 0.25f;
			RslRGBA colour = { 48, 48, 64, 0 };
			if (CTimer::GetFrameCounter() & 1) {
				CVector sprayPos = pos;
				sprayPos.z += 0.25f;
				CVector dir(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(0.005f, 0.04f));
				CParticle::AddParticle(
					PARTICLE_WATERSPRAY, sprayPos, dir, 0, CGeneral::GetRandomNumberInRange(0.1f, 0.5f), colour);
			}
			return 0;
		}
		return 1;
	}
}

void
CAutomobile::PreRender()
{
	CVector sirenPos1, sirenPos2, sirenPos;
	uint8 r1, g1, b1;
	uint8 r2, g2, b2;

	if (CEntity::GetModelIndex() == MI_FIRETRUCK)
		FireTruckControl();
	CVehicle::PreRender();

	if (GetModelIndex() == MI_RCBANDIT) {
		CAntennas::RegisterOne((uintptr)this, GetUp(), GetMatrix() * CVector(0.218f, -0.3f, 0.0f), 1.0f);
	}

	float fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward()) * 179.99986f;

	// Wheel particles

	if (GetModelIndex() == MI_DODO) {
		; // nothing
	} else if (GetModelIndex() == MI_RCBANDIT) {
		for (int32 i = 0; i < 4; i++) {
			switch (m_aWheelState[i]) {
			case WHEEL_STATE_SPINNING:
				CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.05f),
					CVector(0.0f, 0.0f, 0.0f), nil, 0.1f);
				break;
			case WHEEL_STATE_SKIDDING:
				CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.05f),
					CVector(0.0f, 0.0f, 0.0f), nil, 0.1f);
				break;
			case WHEEL_STATE_FIXED:
				CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.05f),
					CVector(0.0f, 0.0f, 0.0f), nil, 0.1f);
				break;
			default: break;
			}
		}
	} else {
		if (GetStatus() == STATUS_SIMPLE) {
			CMatrix mat;
			CVector pos, point;

			mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_RB]));
			pos = mat.GetPosition();
			pos.z = 1.5f * m_aWheelPosition[CARWHEEL_REAR_RIGHT];
			point = GetMatrix() * pos;
			m_aWheelColPoints[CARWHEEL_REAR_RIGHT].SetPoint(point);
			m_aWheelColPoints[CARWHEEL_REAR_RIGHT].SetSurfaceB(SURFACE_DEFAULT);

			mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_LB]));
			pos = mat.GetPosition();
			pos.z = 1.5f * m_aWheelPosition[CARWHEEL_REAR_LEFT];
			point = GetMatrix() * pos;
			m_aWheelColPoints[CARWHEEL_REAR_LEFT].SetPoint(point);
			m_aWheelColPoints[CARWHEEL_REAR_LEFT].SetSurfaceB(SURFACE_DEFAULT);

			mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_RF]));
			pos = mat.GetPosition();
			pos.z = 1.5f * m_aWheelPosition[CARWHEEL_FRONT_RIGHT];
			point = GetMatrix() * pos;
			m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].SetPoint(point);
			m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].SetSurfaceB(SURFACE_DEFAULT);

			mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_LF]));
			pos = mat.GetPosition();
			pos.z = 1.5f * m_aWheelPosition[CARWHEEL_FRONT_LEFT];
			point = GetMatrix() * pos;
			m_aWheelColPoints[CARWHEEL_FRONT_LEFT].SetPoint(point);
			m_aWheelColPoints[CARWHEEL_FRONT_LEFT].SetSurfaceB(SURFACE_DEFAULT);
		}

		int drawParticles = Abs(fwdSpeed) < 90.0f;
		if (GetStatus() == STATUS_PHYSICS || GetStatus() == STATUS_PLAYER ||
			GetStatus() == STATUS_PLAYER_PLAYBACKFROMBUFFER || GetStatus() == STATUS_SIMPLE) {
			bool rearSkidding = false;
			if (m_aWheelState[CARWHEEL_REAR_LEFT] == WHEEL_STATE_SKIDDING ||
				m_aWheelState[CARWHEEL_REAR_RIGHT] == WHEEL_STATE_SKIDDING)
				rearSkidding = true;

			for (int32 i = 0; i < 4; i++) {
				if (m_aSuspensionSpringRatioPrev[i] < 1.0f && m_aWheelColPoints[i].GetSurfaceB() != SURFACE_WATER)
					switch (m_aWheelState[i]) {
					case WHEEL_STATE_SPINNING:
						if (AddWheelDirtAndWater(m_aWheelColPoints[i], drawParticles)) {
							CParticle::AddParticle(PARTICLE_BURNINGRUBBER_SMOKE,
								m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.25f), CVector(0.0f, 0.0f, 0.0f));

							CParticle::AddParticle(PARTICLE_BURNINGRUBBER_SMOKE,
								m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.25f), CVector(0.0f, 0.0f, 0.05f));
						}

						CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
							m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.25f), CVector(0.0f, 0.0f, 0.0f));

						if (m_aWheelTimer[i] > 0.0f)
							CSkidmarks::RegisterOne((uintptr)this + i, m_aWheelColPoints[i].GetPoint(), GetForward().x,
								GetForward().y, (eSkidmarkType)m_aWheelSkidmarkType[i], &m_aWheelSkidmarkBloody[i]);
						break;

					case WHEEL_STATE_SKIDDING:
						if (i == CARWHEEL_REAR_LEFT || i == CARWHEEL_REAR_RIGHT || rearSkidding) {
							// same as below

							if (5.0f < AbsRef(fwdSpeed)) {
								AddWheelDirtAndWater(m_aWheelColPoints[i], drawParticles);

								CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
									m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.25f), CVector(0.0f, 0.0f, 0.0f));
							}

							if (m_aWheelTimer[i] > 0.0f)
								CSkidmarks::RegisterOne((uintptr)this + i, m_aWheelColPoints[i].GetPoint(),
									GetForward().x, GetForward().y, (eSkidmarkType)m_aWheelSkidmarkType[i],
									&m_aWheelSkidmarkBloody[i]);
						}
						break;

					case WHEEL_STATE_FIXED:
						if (5.0f < AbsRef(fwdSpeed)) {
							AddWheelDirtAndWater(m_aWheelColPoints[i], drawParticles);

							CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
								m_aWheelColPoints[i].point + CVector(0.0f, 0.0f, 0.25f), CVector(0.0f, 0.0f, 0.0f));
						}

						if (m_aWheelTimer[i] > 0.0f)
							CSkidmarks::RegisterOne((uintptr)this + i, m_aWheelColPoints[i].GetPoint(), GetForward().x,
								GetForward().y, (eSkidmarkType)m_aWheelSkidmarkType[i], &m_aWheelSkidmarkBloody[i]);
						break;

					default:
						if (5.0f < AbsRef(fwdSpeed))
							AddWheelDirtAndWater(m_aWheelColPoints[i], drawParticles);
						if ((m_aWheelSkidmarkBloody[i] || m_aWheelSkidmarkUnk[i]) && m_aWheelTimer[i] > 0.0f)
							CSkidmarks::RegisterOne((uintptr)this + i, m_aWheelColPoints[i].GetPoint(), GetForward().x,
								GetForward().y, (eSkidmarkType)m_aWheelSkidmarkType[i], &m_aWheelSkidmarkBloody[i]);
					}

				// Sparks for friction of burst wheels
				if (Damage.GetWheelStatus(i) == WHEEL_STATUS_BURST && m_aSuspensionSpringRatioPrev[i] < 1.0f) {
					static float speedSq;
					speedSq = GetMoveSpeed().MagnitudeSqr();
					if (speedSq > 0.01f) {
						uint8 surface = m_aWheelColPoints[i].GetSurfaceB();
						if (surface != SURFACE_GRASS && surface != SURFACE_MUD_DRY && surface != SURFACE_SAND &&
							surface != SURFACE_SAND_BEACH && surface != SURFACE_WATER) {
							CVector frictionSpeed = m_vecMoveSpeed -
								DotProduct(m_aWheelColPoints[i].normal, m_vecMoveSpeed) * m_aWheelColPoints[i].normal;
							CVector sparkPos = m_aWheelColPoints[i].GetPoint();
							if (i == CARWHEEL_FRONT_LEFT || i == CARWHEEL_REAR_LEFT) {
								frictionSpeed -= 0.05f * GetRight();
								sparkPos -= 0.15f * GetRight();
							} else {
								frictionSpeed += 0.05f * GetRight();
								sparkPos += 0.15f * GetRight();
							}
							CParticle::AddParticle(
								PARTICLE_SPARK_SMALL, m_aWheelColPoints[i].GetPoint(), 0.25f * frictionSpeed);

							if (speedSq > 0.04f)
								CParticle::AddParticle(
									PARTICLE_SPARK_SMALL, m_aWheelColPoints[i].GetPoint(), 0.25f * frictionSpeed);
							if (speedSq > 0.16f) {
								CParticle::AddParticle(
									PARTICLE_SPARK_SMALL, m_aWheelColPoints[i].GetPoint(), 0.25f * frictionSpeed);
								CParticle::AddParticle(
									PARTICLE_SPARK_SMALL, m_aWheelColPoints[i].GetPoint(), 0.25f * frictionSpeed);
							}
						}
					}
				}
			}
		}
	}

	if (m_aCarNodes[CAR_WHEEL_RM]) {
		// assume middle wheels are two units before rear ones
		CVector offset;
		offset = GetForward() * 2.0f;

		switch (m_aWheelState[CARWHEEL_REAR_LEFT]) {
		case WHEEL_STATE_SPINNING:
			CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
				m_aWheelColPoints[CARWHEEL_REAR_LEFT].point + CVector(0.0f, 0.0f, 0.25f) + offset,
				CVector(0.0f, 0.0f, 0.0f));

			if (m_aWheelTimer[CARWHEEL_REAR_LEFT] > 0.0f)
				CSkidmarks::RegisterOne((uintptr)this + 5, m_aWheelColPoints[CARWHEEL_REAR_LEFT].point + offset,
					GetForward().x, GetForward().y, (eSkidmarkType)m_aWheelSkidmarkType[CARWHEEL_REAR_LEFT],
					&m_aWheelSkidmarkBloody[CARWHEEL_REAR_LEFT]);
			break;
		case WHEEL_STATE_SKIDDING:
			CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
				m_aWheelColPoints[CARWHEEL_REAR_LEFT].point + CVector(0.0f, 0.0f, 0.25f) + offset,
				CVector(0.0f, 0.0f, 0.0f));

			if (m_aWheelTimer[CARWHEEL_REAR_LEFT] > 0.0f)
				CSkidmarks::RegisterOne((uintptr)this + 5, m_aWheelColPoints[CARWHEEL_REAR_LEFT].point + offset,
					GetForward().x, GetForward().y, (eSkidmarkType)m_aWheelSkidmarkType[CARWHEEL_REAR_LEFT],
					&m_aWheelSkidmarkBloody[CARWHEEL_REAR_LEFT]);
			break;
		case WHEEL_STATE_FIXED:
			CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
				m_aWheelColPoints[CARWHEEL_REAR_LEFT].point + CVector(0.0f, 0.0f, 0.25f) + offset,
				CVector(0.0f, 0.0f, 0.0f));

			if (m_aWheelTimer[CARWHEEL_REAR_LEFT] > 0.0f)
				CSkidmarks::RegisterOne((uintptr)this + 5, m_aWheelColPoints[CARWHEEL_REAR_LEFT].point + offset,
					GetForward().x, GetForward().y, (eSkidmarkType)m_aWheelSkidmarkType[CARWHEEL_REAR_LEFT],
					&m_aWheelSkidmarkBloody[CARWHEEL_REAR_LEFT]);
			break;
		}

		switch (m_aWheelState[CARWHEEL_REAR_RIGHT]) {
		case WHEEL_STATE_SPINNING:
			CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
				m_aWheelColPoints[CARWHEEL_REAR_RIGHT].point + CVector(0.0f, 0.0f, 0.25f) + offset,
				CVector(0.0f, 0.0f, 0.0f));

			if (m_aWheelTimer[CARWHEEL_REAR_RIGHT] > 0.0f)
				CSkidmarks::RegisterOne((uintptr)this + 6, m_aWheelColPoints[CARWHEEL_REAR_RIGHT].point + offset,
					GetForward().x, GetForward().y, (eSkidmarkType)m_aWheelSkidmarkType[CARWHEEL_REAR_RIGHT],
					&m_aWheelSkidmarkBloody[CARWHEEL_REAR_RIGHT]);
			break;
		case WHEEL_STATE_SKIDDING:
			CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
				m_aWheelColPoints[CARWHEEL_REAR_RIGHT].point + CVector(0.0f, 0.0f, 0.25f) + offset,
				CVector(0.0f, 0.0f, 0.0f));

			if (m_aWheelTimer[CARWHEEL_REAR_RIGHT] > 0.0f)
				CSkidmarks::RegisterOne((uintptr)this + 6, m_aWheelColPoints[CARWHEEL_REAR_RIGHT].point + offset,
					GetForward().x, GetForward().y, (eSkidmarkType)m_aWheelSkidmarkType[CARWHEEL_REAR_RIGHT],
					&m_aWheelSkidmarkBloody[CARWHEEL_REAR_RIGHT]);
			break;
		case WHEEL_STATE_FIXED:
			CParticle::AddParticle(PARTICLE_RUBBER_SMOKE,
				m_aWheelColPoints[CARWHEEL_REAR_RIGHT].point + CVector(0.0f, 0.0f, 0.25f) + offset,
				CVector(0.0f, 0.0f, 0.0f));

			if (m_aWheelTimer[CARWHEEL_REAR_RIGHT] > 0.0f)
				CSkidmarks::RegisterOne((uintptr)this + 6, m_aWheelColPoints[CARWHEEL_REAR_RIGHT].point + offset,
					GetForward().x, GetForward().y, (eSkidmarkType)m_aWheelSkidmarkType[CARWHEEL_REAR_RIGHT],
					&m_aWheelSkidmarkBloody[CARWHEEL_REAR_RIGHT]);
			break;
		}
	}

	// Rain on roof
	if (!CCullZones::CamNoRain() && !CCullZones::PlayerNoRain() && !CCullZones::CamNoRain() &&
		!CCullZones::PlayerNoRain() && AbsRef(fwdSpeed) < 20.0f && CWeather::Rain > 0.02f) {
		CColModel *colModel = GetColModel();
		int32 numTriangles = colModel->numTriangles;

		for (int32 i = 0; i < numTriangles; i++) {
			CVector p1, p2, p3;
			CColTriangle *tri = colModel->triangles;
			CompressedVector *verts = colModel->vertices;

			GetVertex(verts, tri[i].a).Get(p1);
			GetVertex(verts, tri[i].b).Get(p2);
			GetVertex(verts, tri[i].c).Get(p3);
			CVector v1 = GetMatrix() * p1;
			CVector v2 = GetMatrix() * p2;
			CVector v3 = GetMatrix() * p3;
			CVector c = (v1 + v2 + v3) * 0.3333f;

			int32 n = 4.5f * CWeather::Rain;
			for (int32 j = 0; j < n + 1; j++) {
				CVector pos = c;
				pos.x += CGeneral::GetRandomNumberInRange(-0.4f, 0.4f);
				pos.y += CGeneral::GetRandomNumberInRange(-0.4f, 0.4f);
				CParticle::AddParticle(PARTICLE_RAIN_SPLASHUP, pos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0,
					CGeneral::GetRandomNumber() & 1);
			}
		}
	}

	AddDamagedVehicleParticles();

	// Exhaust smoke
	if (bEngineOn && !(pHandling->Flags & HANDLING_NO_EXHAUST) && fwdSpeed < 130.0f) {
		CVector exhaustPos =
			((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_positions[CAR_POS_EXHAUST];

		if (exhaustPos != CVector(0.0f, 0.0f, 0.0f)) {
			CVector dir1, dir2;
			dir1.z = dir2.z = 0.0f;
			if (fwdSpeed < 10.0f) {
				float s = Sin(m_fSteerAngle);
				float c = Cos(m_fSteerAngle);
				CVector steerFwd = Multiply3x3(GetMatrix(), CVector(-s, c, 0.0f));
				float r = CGeneral::GetRandomNumberInRange(-0.06f, -0.03f);
				dir1.x = r * steerFwd.x;
				dir1.y = r * steerFwd.y;
			} else {
				dir1.x = m_vecMoveSpeed.x;
				dir1.y = m_vecMoveSpeed.y;
			}

			CVector pos1, pos2;
			pos1 = GetMatrix() * exhaustPos;
			if (pHandling->Flags & HANDLING_DBL_EXHAUST) {
				CVector otherPos = exhaustPos;
				otherPos.x = -otherPos.x;
				pos2 = GetMatrix() * otherPos;
				dir2 = dir1;
			}

			static float fumesLimit = 2.0f;
			float gas = m_fGasPedal;
			float fumes = (gas + 1.1f) * CGeneral::GetRandomNumberInRange(1.0f, 3.0f);
			if (fumes > fumesLimit) {
				CParticle::AddParticle(PARTICLE_EXHAUST_FUMES, pos1, dir1);
				if (pHandling->Flags & HANDLING_DBL_EXHAUST)
					//! GUESS: a macro, shown by the padding behind the call
					do {
						CParticle::AddParticle(PARTICLE_EXHAUST_FUMES, pos2, dir2);
					} while (0);

				static float extraFumesLimit = 0.5f;
				if (m_fGasPedal > extraFumesLimit && m_nCurrentGear < 3) {
					if (CGeneral::GetRandomNumber() & 1)
						CParticle::AddParticle(PARTICLE_EXHAUST_FUMES, pos1, dir1);
					else if (pHandling->Flags & HANDLING_DBL_EXHAUST)
						CParticle::AddParticle(PARTICLE_EXHAUST_FUMES, pos2, dir2);
				}
			}
		}
	}

	// Siren and taxi lights
	switch (GetModelIndex()) {
	case MI_FIRETRUCK:
	case MI_AMBULAN:
	case MI_POLICE:
	case MI_ENFORCER:
		if (m_bSirenOrAlarm) {
			uint8 r, g, b;

			switch (GetModelIndex()) {
			case MI_POLICE:
				sirenPos1 = CVector(0.47f, -0.4f, 1.0f);
				sirenPos2 = CVector(-0.47f, -0.4f, 1.0f);
				r1 = 255;
				g1 = 0;
				b1 = 0;
				r2 = 0;
				g2 = 0;
				b2 = 255;
				break;
			case MI_ENFORCER:
				sirenPos1 = CVector(0.7f, 0.98f, 1.55f);
				sirenPos2 = CVector(-0.7f, 0.98f, 1.55f);
				r1 = 255;
				g1 = 0;
				b1 = 0;
				r2 = 0;
				g2 = 0;
				b2 = 255;
				break;
			case MI_AMBULAN:
				sirenPos1 = CVector(0.95f, 0.64f, 1.6f);
				sirenPos2 = CVector(-0.95f, 0.64f, 1.6f);
				r1 = 255;
				g1 = 0;
				b1 = 0;
				r2 = 255;
				g2 = 255;
				b2 = 255;
				break;
			case MI_FIRETRUCK:
				sirenPos1 = CVector(0.91f, 1.7f, 1.86f);
				sirenPos2 = CVector(-0.91f, 1.7f, 1.86f);
				r1 = 255;
				g1 = 0;
				b1 = 0;
				r2 = 255;
				g2 = 255;
				b2 = 0;
				break;
			}

			uint32 t = CTimer::GetTimeInMilliseconds() & 0x3FF; // 1023
			if (t < 512) {
				r = r1 / 6;
				g = g1 / 6;
				b = b1 / 6;
			} else {
				r = r2 / 6;
				g = g2 / 6;
				b = b2 / 6;
			}

			t &= 0x1FF; // 511
			if (t < 100) {
				float r0 = r * 0.01f;
				r = r0 * t;
				float g0 = g * 0.01f;
				g = g0 * t;
				float b0 = b * 0.01f;
				b = b0 * t;
			} else if (t > (512 - 100)) {
				float r0 = r * 0.01f;
				r = r0 * (512 - t);
				float g0 = g * 0.01f;
				g = g0 * (512 - t);
				float b0 = b * 0.01f;
				b = b0 * (512 - t);
			}

			CVector pos = GetPosition();
			float angle = (CTimer::GetTimeInMilliseconds() & 0x3FF) * 6.28f / 1024;
			float s = 8.0f * Sin(angle);
			float c = 8.0f * Cos(angle);
			CPointLights::AddLight(CPointLights::LIGHT_POINT, pos + GetUp() * 2.0f, CVector(0.0f, 0.0f, 0.0f), 12.0f,
				r * 0.02f, g * 0.02f, b * 0.02f, CPointLights::FOG_NONE, true);

			sirenPos1 = GetMatrix() * sirenPos1;
			sirenPos2 = GetMatrix() * sirenPos2;

			for (uint8 i = 0; i < 4; i++) {
				uint8 sirenTimer = ((CTimer::GetTimeInMilliseconds() + (i << 6)) >> 8) & 3;
				sirenPos = (sirenPos1 * i + sirenPos2 * (3.0f - i)) / 3.0f;

				switch (sirenTimer) {
				case 0:
					CCoronas::RegisterCorona((uintptr)this + 21 + i, r1, g1, b1, 255, sirenPos, 0.4f, 50.0f,
						CCoronas::TYPE_STAR, i == 1 ? CCoronas::FLARE_HEADLIGHTS : CCoronas::FLARE_NONE,
						CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
					break;
				case 2:
					CCoronas::RegisterCorona((uintptr)this + 21 + i, r2, g2, b2, 255, sirenPos, 0.4f, 50.0f,
						CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF,
						CCoronas::STREAK_OFF, 0.0f);
					break;
				default: CCoronas::UpdateCoronaCoors((uintptr)this + 21 + i, sirenPos, 50.0f, 0.0f); break;
				}
			}
		}
		break;

	case MI_TAXI:
		if (bTaxiLight) {
			CVector pos = GetPosition() + GetUp() * 0.9f + GetForward() * -0.3f;
			CCoronas::RegisterCorona((uintptr)this + 17, 128, 128, 0, 255, pos, 0.8f, 50.0f, CCoronas::TYPE_NORMAL,
				CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
			CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f), fTaxiLightRadius,
				vecTaxiLightColour.x, vecTaxiLightColour.y, vecTaxiLightColour.z, CPointLights::FOG_NONE, true);
		}
		break;

	case MI_CABBIE:
		if (bTaxiLight) {
			CVector pos = GetPosition() + GetUp() * 0.9f + GetForward() * -0.0f;
			CCoronas::RegisterCorona((uintptr)this + 17, 128, 128, 0, 255, pos, 0.8f, 50.0f, CCoronas::TYPE_NORMAL,
				CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
			CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f), fTaxiLightRadius,
				vecTaxiLightColour.x, vecTaxiLightColour.y, vecTaxiLightColour.z, CPointLights::FOG_NONE, true);
		}
		break;

	case MI_BORGNINE:
	case MI_KAUFMAN:
		if (bTaxiLight) {
			CVector pos = GetPosition() + GetUp() * 0.85f + GetForward() * -0.3f;
			CCoronas::RegisterCorona((uintptr)this + 17, 128, 128, 0, 255, pos, 0.8f, 50.0f, CCoronas::TYPE_NORMAL,
				CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
			CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f), fTaxiLightRadius,
				vecTaxiLightColour.x, vecTaxiLightColour.y, vecTaxiLightColour.z, CPointLights::FOG_NONE, true);
		}
		break;

	case MI_FBICAR:
	case MI_VICECHEE:
		if (m_bSirenOrAlarm) {
			sirenPos = GetMatrix() * CVector(0.4f, 0.6f, 0.3f);
			if (CTimer::GetTimeInMilliseconds() & 0x100 &&
				DotProduct(GetForward(), GetPosition() - TheCamera.GetPosition()) < 0.0f)
				if (GetModelIndex() == MI_VICECHEE)
					CCoronas::RegisterCorona((uintptr)this + 21, 255, 70, 70, 255, sirenPos, 0.4f, 50.0f,
						CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF,
						CCoronas::STREAK_OFF, 0.0f);
				else
					CCoronas::RegisterCorona((uintptr)this + 21, 255, 0, 0, 255, sirenPos, 0.4f, 50.0f,
						CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF,
						CCoronas::STREAK_OFF, 0.0f);
			else
				CCoronas::UpdateCoronaCoors((uintptr)this + 21, sirenPos, 50.0f, 0.0f);
		}
		break;
	}

	if (GetModelIndex() != MI_RCBANDIT && GetModelIndex() != MI_DODO && GetModelIndex() != MI_RHINO &&
		GetModelIndex() != MI_RCBARON && GetVehicleAppearance() != VEHICLE_APPEARANCE_HELI) {
		// Process lights

		// Turn lights on/off
		bool shouldLightsBeOn = CClock::GetHours() > 20 ||
			CClock::GetHours() > 19 && CClock::GetMinutes() > (m_randomSeed & 0x3F) || CClock::GetHours() < 6 ||
			CClock::GetHours() < 7 && CClock::GetMinutes() < (m_randomSeed & 0x3F) ||
			m_randomSeed / 50000.0f < CWeather::Foggyness || m_randomSeed / 50000.0f < CWeather::WetRoads;
		if (shouldLightsBeOn != bLightsOn && GetStatus() != STATUS_WRECKED) {
			if (GetStatus() != STATUS_ABANDONED)
				bLightsOn = shouldLightsBeOn;
			else if (bLightsOn &&
				Abs(TheCamera.GetPosition().x - GetPosition().x) + Abs(TheCamera.GetPosition().y - GetPosition().y) >
					100.0f)
				bLightsOn = false; // only when far away
		}

		// Actually render the lights
		bool alarmOff = false;
		bool alarmOn = false;
		if (IsAlarmOn()) {
			if (CTimer::GetTimeInMilliseconds() & 0x100)
				alarmOn = true;
			else
				alarmOff = true;
		}
		bool inRemote = false; // name ours
		if (FindPlayerVehicle() == this)
			inRemote = CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle != nil;
		if ((bEngineOn && bLightsOn && m_bGarageTurnedLightsOff == 0 || alarmOn || alarmOff) && !inRemote) {
			CVector lightL, lightR, pos, lookVector, headLightPos, tailLightPos;
			float intensity, size;

			lookVector = GetPosition() - TheCamera.GetPosition();
			float camDist = lookVector.Magnitude();
			if (!(camDist == 0.0f))
				lookVector *= 1.0f / camDist;
			else
				lookVector = CVector(1.0f, 0.0f, 0.0f);

			// 1.0 if directly behind car, -1.0 if in front
			float behindness = DotProduct(lookVector, GetForward());
			if (behindness > 1.0f)
				behindness = 1.0f;
			else if (behindness < -1.0f)
				behindness = -1.0f;
			// 0.0 if behind car, PI if in front
			// Abs not necessary
			float angle = Abs(Acos(behindness));

			// Headlights

			headLightPos = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex()))
							   ->m_positions[CAR_POS_HEADLIGHTS];
			lightR = GetMatrix() * headLightPos;
			lightL = lightR;
			lightL -= 2.0f * headLightPos.x * GetRight();

			// Headlight coronas
			if (DotProduct(lightR - TheCamera.GetPosition(), GetForward()) < 0.0f &&
				(TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_1STPERSON || this != FindPlayerVehicle())) {
				// In front of car
				float front = -behindness;
				intensity = front * 0.5f + 0.3f;
				size = front + 1.0f;

				if (behindness < -0.97f && camDist < 30.0f) {
					// Directly in front and not too far away
					if (pHandling->Flags & HANDLING_HALOGEN_LIGHTS) {
						if (Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this + 6, 150, 150, 195, 255, lightL, 1.2f,
								45.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_HEADLIGHT, CCoronas::FLARE_NONE,
								CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, angle);
						if (Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this + 7, 150, 150, 195, 255, lightR, 1.2f,
								45.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_HEADLIGHT, CCoronas::FLARE_NONE,
								CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, angle);
					} else {
						if (Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this + 6, 160, 160, 140, 255, lightL, 1.2f,
								45.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_HEADLIGHT, CCoronas::FLARE_NONE,
								CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, angle);
						if (Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this + 7, 160, 160, 140, 255, lightR, 1.2f,
								45.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_HEADLIGHT, CCoronas::FLARE_NONE,
								CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, angle);
					}
				}

				if (!alarmOff) {
					if (pHandling->Flags & HANDLING_HALOGEN_LIGHTS) {
						if (Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this, 190 * intensity, 190 * intensity, 255 * intensity,
								255, lightL, size, 50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STREAK,
								CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF,
								CCoronas::STREAK_ON, angle);
						if (Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this + 1, 190 * intensity, 190 * intensity,
								255 * intensity, 255, lightR, size, 50.0f * TheCamera.LODDistMultiplier,
								CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
								CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, angle);
					} else {
						if (Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this, 210 * intensity, 210 * intensity, 195 * intensity,
								255, lightL, size, 50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STREAK,
								CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF,
								CCoronas::STREAK_ON, angle);
						if (Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this + 1, 210 * intensity, 210 * intensity,
								195 * intensity, 255, lightR, size, 50.0f * TheCamera.LODDistMultiplier,
								CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
								CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, angle);
					}
				} else {
					if (Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
						CCoronas::RegisterCorona((uintptr)this, 0, 0, 0, 0, lightL, size, 0.0f, CCoronas::TYPE_STREAK,
							CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON,
							angle);
					if (Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
						CCoronas::RegisterCorona((uintptr)this + 1, 0, 0, 0, 0, lightR, size, 0.0f,
							CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
							CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, angle);
				}
			} else {
				// Behind car
				if (Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
					CCoronas::UpdateCoronaCoors((uintptr)this, lightL, 50.0f * TheCamera.LODDistMultiplier, angle);
				if (Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
					CCoronas::UpdateCoronaCoors((uintptr)this + 1, lightR, 50.0f * TheCamera.LODDistMultiplier, angle);
			}

			// bright lights
			if (Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK && !bNoBrightHeadLights)
				CBrightLights::RegisterOne(lightL, GetUp(), GetRight(), GetForward(),
					pHandling->FrontLights + BRIGHTLIGHT_FRONT_LONG, 0, 0, 0);
			if (Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK && !bNoBrightHeadLights)
				CBrightLights::RegisterOne(lightR, GetUp(), GetRight(), GetForward(),
					pHandling->FrontLights + BRIGHTLIGHT_FRONT_LONG, 0, 0, 0);

			// Taillights

			tailLightPos = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex()))
							   ->m_positions[CAR_POS_TAILLIGHTS];
			lightR = GetMatrix() * tailLightPos;
			lightL = lightR;
			lightL -= 2.0f * tailLightPos.x * GetRight();

			// Taillight coronas
			if (DotProduct(lightR - TheCamera.GetPosition(), GetForward()) > 0.0f) {
				// Behind car
				intensity = behindness * 0.4f + 0.4f;
				size = (behindness + 1.0f) * 0.5f;

				if (m_fGasPedal < 0.0f) {
					// reversing
					intensity += 0.4f;
					size += 0.3f;
					//! @bug probably: LODDistMultiplier is missing (in front of the car)
					if (Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
						CCoronas::RegisterCorona((uintptr)this + 14, 128 * intensity, 128 * intensity, 128 * intensity,
							255, lightL, size, 50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STREAK,
							CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON,
							angle);
					if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
						CCoronas::RegisterCorona((uintptr)this + 15, 128 * intensity, 128 * intensity, 128 * intensity,
							255, lightR, size, 50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STREAK,
							CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON,
							angle);
				} else {
					if (m_fBrakePedal > 0.0f) {
						intensity += 0.4f;
						size += 0.3f;
					}

					if (!alarmOff) {
						if (Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this + 14, 128 * intensity, 0, 0, 255, lightL, size,
								50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE,
								CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, angle);
						if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this + 15, 128 * intensity, 0, 0, 255, lightR, size,
								50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE,
								CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, angle);
					} else {
						if (Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this + 14, 0, 0, 0, 0, lightL, size, 0.0f,
								CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
								CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, angle);
						if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this + 15, 0, 0, 0, 0, lightR, size, 0.0f,
								CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
								CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, angle);
					}
				}
			} else {
				// In front of car
				//! @bug the distance is not multiplied by TheCamera.LODDistMultiplier
				if (Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
					CCoronas::UpdateCoronaCoors((uintptr)this + 14, lightL, 50.0f, angle);
				if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
					CCoronas::UpdateCoronaCoors((uintptr)this + 15, lightR, 50.0f, angle);
			}

			// bright lights
			if (Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
				CBrightLights::RegisterOne(
					lightL, GetUp(), GetRight(), GetForward(), pHandling->RearLights + BRIGHTLIGHT_REAR_LONG, 0, 0, 0);
			if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
				CBrightLights::RegisterOne(
					lightR, GetUp(), GetRight(), GetForward(), pHandling->RearLights + BRIGHTLIGHT_REAR_LONG, 0, 0, 0);

			// Light shadows
			if (!alarmOff) {
				pos = GetPosition();
				float fwdX = GetForward().x;
				float fwdY = GetForward().y;
				float invMag = SQR(fwdX) + SQR(fwdY);
				if (invMag != 0.0f)
					invMag = 1.0f / Sqrt(invMag);
				fwdX *= invMag;
				fwdY *= invMag;
				float f;
				pos.x += (headLightPos.y + 7.0f) * fwdX;
				pos.y += (headLightPos.y + 7.0f) * fwdY;
				pos.z += 2.0f;
				if (Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK &&
					Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
					CShadows::StoreCarLightShadow(this, (uintptr)this + 22, gpShadowHeadLightsTex, &pos, 7.0f * fwdX,
						7.0f * fwdY, 3.5f * -fwdY, -3.5f * -fwdX, 145, 145, 145, 7.0f, true, -0.4f, 1.4f);
				else if (Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK)
					CShadows::StoreCarLightShadow(this, (uintptr)this + 22, gpShadowHeadLightsTex, &pos, 7.0f * fwdX,
						7.0f * fwdY, 3.5f * -fwdY, -3.5f * -fwdX, 145, 145, 145, 7.0f, false, 9.9f, 1.4f);
				else if (Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK)
					CShadows::StoreCarLightShadow(this, (uintptr)this + 22, gpShadowHeadLightsTex, &pos, 7.0f * fwdX,
						7.0f * fwdY, 3.5f * -fwdY, -3.5f * -fwdX, 145, 145, 145, 7.0f, false, -0.4f, 1.4f);

				f = headLightPos.y + 9.1f - tailLightPos.y;
				pos.x -= f * fwdX;
				pos.y -= f * fwdY;
				if (m_fGasPedal < 0.0f) {
					// reversing
					if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK &&
						Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
						CShadows::StoreCarLightShadow(this, (uintptr)this + 25, gpShadowHeadLightsTex, &pos,
							2.0f * -fwdX, 2.0f * -fwdY, 1.5f * fwdY, -1.5f * fwdX, 58, 58, 58, 4.0f, true, -0.5f, 1.5f);
					else if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
						CShadows::StoreCarLightShadow(this, (uintptr)this + 25, gpShadowHeadLightsTex, &pos,
							2.0f * -fwdX, 2.0f * -fwdY, 1.5f * fwdY, -1.5f * fwdX, 58, 58, 58, 4.0f, false, 9.9f, 1.5f);
					else if (Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
						CShadows::StoreCarLightShadow(this, (uintptr)this + 25, gpShadowHeadLightsTex, &pos,
							2.0f * -fwdX, 2.0f * -fwdY, 1.5f * fwdY, -1.5f * fwdX, 58, 58, 58, 4.0f, false, -0.5f,
							1.5f);
				} else {
					if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK &&
						Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
						CShadows::StoreCarLightShadow(this, (uintptr)this + 25, gpShadowHeadLightsTex, &pos,
							2.0f * -fwdX, 2.0f * -fwdY, 1.5f * fwdY, -1.5f * fwdX, 56, 0, 0, 4.0f, true, -0.5f, 1.5f);
					else if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
						CShadows::StoreCarLightShadow(this, (uintptr)this + 25, gpShadowHeadLightsTex, &pos,
							2.0f * -fwdX, 2.0f * -fwdY, 1.5f * fwdY, -1.5f * fwdX, 56, 0, 0, 4.0f, false, 9.9f, 1.5f);
					else if (Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
						CShadows::StoreCarLightShadow(this, (uintptr)this + 25, gpShadowHeadLightsTex, &pos,
							2.0f * -fwdX, 2.0f * -fwdY, 1.5f * fwdY, -1.5f * fwdX, 56, 0, 0, 4.0f, false, -0.5f, 1.5f);
				}
			}

			if (this == FindPlayerVehicle() && !alarmOff) {
				CVector pos;
				if (Damage.GetLightStatus(VEHLIGHT_FRONT_LEFT) == LIGHT_STATUS_OK ||
					Damage.GetLightStatus(VEHLIGHT_FRONT_RIGHT) == LIGHT_STATUS_OK) {
					if (FindPlayerVehicle()->GetMoveSpeed().x * FindPlayerVehicle()->GetMoveSpeed().x +
							FindPlayerVehicle()->GetMoveSpeed().y * FindPlayerVehicle()->GetMoveSpeed().y <
						SQR(0.45f))
						CPointLights::AddLight(CPointLights::LIGHT_DIRECTIONAL, GetPosition(), GetForward(),
							fHeadLightRadius, vecHeadLightColour.x, vecHeadLightColour.y, vecHeadLightColour.z,
							CPointLights::FOG_NORMAL, false);
					else
						CPointLights::AddLight(CPointLights::LIGHT_DIRECTIONAL, GetPosition(), GetForward(),
							fHeadLightRadius, vecHeadLightColour.x, vecHeadLightColour.y, vecHeadLightColour.z,
							CPointLights::FOG_NONE, false);
				}
				pos = GetPosition() - 4.0f * GetForward();
				if (Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK ||
					Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK) {
					if (m_fBrakePedal > 0.0f)
						CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f), 8.39f, 1.0f,
							0.0f, 0.0f, CPointLights::FOG_NONE, false);
					else
						CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f), 5.13f, 0.64f,
							0.0f, 0.0f, CPointLights::FOG_NONE, false);
				}
			}
		} else if (GetStatus() != STATUS_ABANDONED && GetStatus() != STATUS_WRECKED && m_bGarageTurnedLightsOff == 0 &&
			!inRemote) {
			// Lights off

			CVector lightL, lightR, lightPos;
			lightPos = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex()))
						   ->m_positions[CAR_POS_TAILLIGHTS];
			lightR = GetMatrix() * lightPos;
			lightL = lightR;
			lightL -= 2.0f * lightPos.x * GetRight();

			if (m_fBrakePedal > 0.0f || m_fGasPedal < 0.0f) {
				CVector lookVector;
				lookVector = GetPosition() - TheCamera.GetPosition();
				lookVector.Normalise();
				float behindness = DotProduct(lookVector, GetForward());
				if (behindness > 0.0f) {
					if (m_fGasPedal < 0.0f) {
						// reversing
						if (Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this + 14, 120, 120, 120, 255, lightL, 1.2f,
								50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STAR, CCoronas::FLARE_NONE,
								CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
						if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this + 15, 120, 120, 120, 255, lightR, 1.2f,
								50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STAR, CCoronas::FLARE_NONE,
								CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
						if (Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
							CBrightLights::RegisterOne(lightL, GetUp(), GetRight(), GetForward(),
								pHandling->RearLights + BRIGHTLIGHT_FRONT_LONG, 0, 0, 0);
						if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
							CBrightLights::RegisterOne(lightR, GetUp(), GetRight(), GetForward(),
								pHandling->RearLights + BRIGHTLIGHT_FRONT_LONG, 0, 0, 0);
					} else {
						// braking
						if (Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this + 14, 120, 0, 0, 255, lightL, 1.2f,
								50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STAR, CCoronas::FLARE_NONE,
								CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
						if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
							CCoronas::RegisterCorona((uintptr)this + 15, 120, 0, 0, 255, lightR, 1.2f,
								50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STAR, CCoronas::FLARE_NONE,
								CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
						if (Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
							CBrightLights::RegisterOne(lightL, GetUp(), GetRight(), GetForward(),
								pHandling->RearLights + BRIGHTLIGHT_REAR_LONG, 0, 0, 0);
						if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
							CBrightLights::RegisterOne(lightR, GetUp(), GetRight(), GetForward(),
								pHandling->RearLights + BRIGHTLIGHT_REAR_LONG, 0, 0, 0);
					}
				} else {
					if (Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
						CCoronas::UpdateCoronaCoors(
							(uintptr)this + 14, lightL, 50.0f * TheCamera.LODDistMultiplier, 0.0f);
					if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
						CCoronas::UpdateCoronaCoors(
							(uintptr)this + 15, lightR, 50.0f * TheCamera.LODDistMultiplier, 0.0f);
				}
			} else {
				if (Damage.GetLightStatus(VEHLIGHT_REAR_LEFT) == LIGHT_STATUS_OK)
					CCoronas::UpdateCoronaCoors((uintptr)this + 14, lightL, 50.0f * TheCamera.LODDistMultiplier, 0.0f);
				if (Damage.GetLightStatus(VEHLIGHT_REAR_RIGHT) == LIGHT_STATUS_OK)
					CCoronas::UpdateCoronaCoors((uintptr)this + 15, lightR, 50.0f * TheCamera.LODDistMultiplier, 0.0f);
			}
		}
		// end of lights
	}

	if (pHandling->Flags & HANDLING_IS_HELI)
		CShadows::StoreShadowForVehicle(this, VEH_SHD_TYPE_HELI);
	else if (GetModelIndex() == MI_RCBARON)
		CShadows::StoreShadowForVehicle(this, VEH_SHD_TYPE_RCPLANE);
	else
		CShadows::StoreShadowForVehicle(this, VEH_SHD_TYPE_CAR);

	// Heli dust
	if ((pHandling->Flags & HANDLING_IS_HELI) && m_aWheelSpeed[1] > 0.15f * 0.75f && GetPosition().z < 30.0f) {
		bool foundGround = false;
		float waterZ = -1000.0f;
		float groundZ = CWorld::FindGroundZFor3DCoord(GetPosition().x, GetPosition().y, GetPosition().z, &foundGround);
		if (!CWaterLevel::GetWaterLevel(GetPosition().x, GetPosition().y, GetPosition().z, &waterZ, false))
			waterZ = 0.0f;
		if (groundZ < waterZ)
			groundZ = waterZ;
		int32 rnd = MaxF(16.0f - 4.0f * CTimer::GetTimeStep(), 2.0f);
		rnd = ceilf(rnd * (m_aWheelSpeed[1] - 0.15f * 0.75f) / (0.22f - 0.15f * 0.75f));
		float radius = 10.0f;
		if (GetModelIndex() == MI_RCGOBLIN || GetModelIndex() == MI_RCRAIDER)
			radius = 3.0f;
		if (GetPosition().z - groundZ < radius)
			HeliDustGenerate(this, radius - (GetPosition().z - groundZ), groundZ, rnd);
	}

	CMatrix mat;
	CVector pos;

	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());

	if (CEntity::GetModelIndex() == MI_RHINO && m_aCarNodes[CAR_BONNET]) {
		// Rotate Rhino turret
		CMatrix m;
		m.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_BONNET]));
		CVector p = m.GetPosition();
		m.SetRotateZ(m_fCarGunLR);
		m.Translate(p);
		m.UpdateRW();
	}

	RslRGBA hoverParticleCol = { 255, 255, 255, 32 };

	// Rear right wheel
	mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_RB]));
	pos = mat.GetPosition();
	pos.z = m_aWheelPosition[CARWHEEL_REAR_RIGHT];
	if (Damage.GetWheelStatus(CARWHEEL_REAR_RIGHT) == WHEEL_STATUS_BURST)
		mat.SetRotate(m_aWheelRotation[CARWHEEL_REAR_RIGHT], 0.0f, 0.3f * Sin(m_aWheelRotation[CARWHEEL_REAR_RIGHT]));
	else
		mat.SetRotateX(m_aWheelRotation[CARWHEEL_REAR_RIGHT]);
	if (GetStatus() == STATUS_PLAYER) {
		if (bHoverCheat && m_aSuspensionSpringRatioPrev[CARWHEEL_REAR_RIGHT] < 1.0f &&
			m_aWheelColPoints[CARWHEEL_REAR_RIGHT].GetSurfaceB() == SURFACE_WATER) {
			// hovering on water
			mat.RotateY(-HALFPI);
			if ((CTimer::GetFrameCounter() + CARWHEEL_REAR_RIGHT) & 1) {
				CParticle::AddParticle(PARTICLE_STEAM_NY_SLOWMOTION, m_aWheelColPoints[CARWHEEL_REAR_RIGHT].GetPoint(),
					0.5f * m_vecMoveSpeed + 0.1f * GetRight(), nil, 0.4f, hoverParticleCol);
			} else {
				CParticle::AddParticle(PARTICLE_CAR_SPLASH, m_aWheelColPoints[CARWHEEL_REAR_RIGHT].GetPoint(),
					0.3f * m_vecMoveSpeed + 0.15f * GetRight() + CVector(0.0f, 0.0f, 0.1f), nil, 0.15f,
					hoverParticleCol, CGeneral::GetRandomNumberInRange(0.0f, 10.0f),
					CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1);
			}
		} else {
			// tilt wheel depending oh how much it presses on ground
			float wheelScale = mi->m_wheelScale;
			float groundOffset = pos.z + m_fHeightAboveRoad - 0.5f * wheelScale;
			if (GetModelIndex() == MI_VOODOO)
				groundOffset *= 0.6f;
			mat.RotateY(Asin(MinF(MaxF(-groundOffset, -1.0f), 1.0f)));
		}
	}
	if (pHandling->Flags & HANDLING_FAT_REARW)
		mat.Scale(1.15f * mi->m_wheelScale, mi->m_wheelScale, mi->m_wheelScale);
	else
		mat.Scale(mi->m_wheelScale);
	mat.Translate(pos);
	mat.UpdateRW();

	// Rear left wheel
	mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_LB]));
	pos = mat.GetPosition();
	pos.z = m_aWheelPosition[CARWHEEL_REAR_LEFT];
	if (Damage.GetWheelStatus(CARWHEEL_REAR_LEFT) == WHEEL_STATUS_BURST)
		mat.SetRotate(
			-m_aWheelRotation[CARWHEEL_REAR_LEFT], 0.0f, PI + 0.3f * Sin(-m_aWheelRotation[CARWHEEL_REAR_LEFT]));
	else
		mat.SetRotate(-m_aWheelRotation[CARWHEEL_REAR_LEFT], 0.0f, PI);
	if (GetStatus() == STATUS_PLAYER) {
		if (bHoverCheat && m_aSuspensionSpringRatioPrev[CARWHEEL_REAR_LEFT] < 1.0f &&
			m_aWheelColPoints[CARWHEEL_REAR_LEFT].GetSurfaceB() == SURFACE_WATER) {
			// hovering on water
			mat.RotateY(HALFPI);
			if ((CTimer::GetFrameCounter() + CARWHEEL_REAR_LEFT) & 1) {
				CParticle::AddParticle(PARTICLE_STEAM_NY_SLOWMOTION, m_aWheelColPoints[CARWHEEL_REAR_LEFT].GetPoint(),
					0.5f * m_vecMoveSpeed - 0.1f * GetRight(), nil, 0.4f, hoverParticleCol);
			} else {
				CParticle::AddParticle(PARTICLE_CAR_SPLASH, m_aWheelColPoints[CARWHEEL_REAR_LEFT].GetPoint(),
					0.3f * m_vecMoveSpeed - 0.15f * GetRight() + CVector(0.0f, 0.0f, 0.1f), nil, 0.15f,
					hoverParticleCol, CGeneral::GetRandomNumberInRange(0.0f, 10.0f),
					CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1);
			}
		} else {
			// tilt wheel depending oh how much it presses on ground
			float wheelScale = mi->m_wheelScale;
			float groundOffset = pos.z + m_fHeightAboveRoad - 0.5f * wheelScale;
			if (GetModelIndex() == MI_VOODOO)
				groundOffset *= 0.6f;
			mat.RotateY(Asin(MinF(MaxF(groundOffset, -1.0f), 1.0f)));
		}
	}
	if (pHandling->Flags & HANDLING_FAT_REARW)
		mat.Scale(1.15f * mi->m_wheelScale, mi->m_wheelScale, mi->m_wheelScale);
	else
		mat.Scale(mi->m_wheelScale);
	mat.Translate(pos);
	mat.UpdateRW();

	// Mid right wheel
	if (m_aCarNodes[CAR_WHEEL_RM]) {
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_RM]));
		pos = mat.GetPosition();
		pos.z = m_aWheelPosition[CARWHEEL_REAR_RIGHT];
		if (Damage.GetWheelStatus(CARWHEEL_REAR_RIGHT) == WHEEL_STATUS_BURST)
			mat.SetRotate(
				m_aWheelRotation[CARWHEEL_REAR_RIGHT], 0.0f, 0.3f * Sin(m_aWheelRotation[CARWHEEL_REAR_RIGHT]));
		else
			mat.SetRotateX(m_aWheelRotation[CARWHEEL_REAR_RIGHT]);
		if (GetStatus() == STATUS_PLAYER) {
			if (bHoverCheat && m_aSuspensionSpringRatioPrev[CARWHEEL_REAR_RIGHT] < 1.0f &&
				m_aWheelColPoints[CARWHEEL_REAR_RIGHT].GetSurfaceB() == SURFACE_WATER) {
				// hovering on water
				mat.RotateY(-HALFPI);
			} else {
				// tilt wheel depending oh how much it presses on ground
				float wheelScale = mi->m_wheelScale;
				float groundOffset = pos.z + m_fHeightAboveRoad - 0.5f * wheelScale;
				if (GetModelIndex() == MI_VOODOO)
					groundOffset *= 0.6f;
				mat.RotateY(Asin(MinF(MaxF(-groundOffset, -1.0f), 1.0f)));
			}
		}
		if (pHandling->Flags & HANDLING_FAT_REARW)
			mat.Scale(1.15f * mi->m_wheelScale, mi->m_wheelScale, mi->m_wheelScale);
		else
			mat.Scale(mi->m_wheelScale);
		mat.Translate(pos);
		mat.UpdateRW();
	}

	// Mid left wheel
	if (m_aCarNodes[CAR_WHEEL_LM]) {
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_LM]));
		pos = mat.GetPosition();
		pos.z = m_aWheelPosition[CARWHEEL_REAR_LEFT];
		if (Damage.GetWheelStatus(CARWHEEL_REAR_LEFT) == WHEEL_STATUS_BURST)
			mat.SetRotate(
				-m_aWheelRotation[CARWHEEL_REAR_LEFT], 0.0f, PI + 0.3f * Sin(-m_aWheelRotation[CARWHEEL_REAR_LEFT]));
		else
			mat.SetRotate(-m_aWheelRotation[CARWHEEL_REAR_LEFT], 0.0f, PI);
		if (GetStatus() == STATUS_PLAYER) {
			if (bHoverCheat && m_aSuspensionSpringRatioPrev[CARWHEEL_REAR_LEFT] < 1.0f &&
				m_aWheelColPoints[CARWHEEL_REAR_LEFT].GetSurfaceB() == SURFACE_WATER) {
				// hovering on water
				mat.RotateY(HALFPI);
			} else {
				// tilt wheel depending oh how much it presses on ground
				float wheelScale = mi->m_wheelScale;
				float groundOffset = pos.z + m_fHeightAboveRoad - 0.5f * wheelScale;
				if (GetModelIndex() == MI_VOODOO)
					groundOffset *= 0.6f;
				mat.RotateY(Asin(MinF(MaxF(groundOffset, -1.0f), 1.0f)));
			}
		}
		if (pHandling->Flags & HANDLING_FAT_REARW)
			mat.Scale(1.15f * mi->m_wheelScale, mi->m_wheelScale, mi->m_wheelScale);
		else
			mat.Scale(mi->m_wheelScale);
		mat.Translate(pos);
		mat.UpdateRW();
	}

	if (GetModelIndex() == MI_DODO) {
		// Front wheel
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_RF]));
		pos = mat.GetPosition();
		pos.z = m_aWheelPosition[CARWHEEL_FRONT_RIGHT];
		if (Damage.GetWheelStatus(CARWHEEL_FRONT_RIGHT) == WHEEL_STATUS_BURST)
			mat.SetRotate(m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f,
				m_fSteerAngle + 0.3f * Sin(m_aWheelRotation[CARWHEEL_FRONT_RIGHT]));
		else
			mat.SetRotate(m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f, m_fSteerAngle);
		mat.Scale(mi->m_wheelScale);
		mat.Translate(pos);
		mat.UpdateRW();

		// Rotate propeller
		if (m_aCarNodes[CAR_WINDSCREEN]) {
			mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WINDSCREEN]));
			pos = mat.GetPosition();
			mat.SetRotateY(m_fPropellerRotation);
			mat.Translate(pos);
			mat.UpdateRW();

			if (m_fGasPedal != 0.0f)
				m_fPropellerRotation += Quotient(6.28f, 13.0f);
			else
				m_fPropellerRotation += 6.28f / 27.0f;
			if (m_fPropellerRotation > 6.28f)
				m_fPropellerRotation -= 6.28f;
		}

		// Rudder
		if (Damage.GetDoorStatus(DOOR_BOOT) != DOOR_STATUS_MISSING && m_aCarNodes[CAR_BOOT]) {
			float angle = Sin(m_fSteerAngle) * DEGTORAD(22.0f);
			mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_BOOT]));
			pos = mat.GetPosition();
			mat.SetRotate(0.0f, 0.0f, -m_fSteerAngle);
			mat.Rotate(0.0f, angle, 0.0f);
			mat.Translate(pos);
			mat.UpdateRW();
		}

	} else if (GetModelIndex() == MI_RHINO) {
		// Front right wheel
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_RF]));
		pos = mat.GetPosition();
		pos.z = m_aWheelPosition[CARWHEEL_FRONT_RIGHT];
		// no damaged wheels or steering
		mat.SetRotate(m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f, 0.0f);
		mat.Scale(mi->m_wheelScale);
		mat.Translate(pos);
		mat.UpdateRW();

		// Front left wheel
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_LF]));
		pos = mat.GetPosition();
		pos.z = m_aWheelPosition[CARWHEEL_FRONT_LEFT];
		// no damaged wheels or steering
		mat.SetRotate(-m_aWheelRotation[CARWHEEL_FRONT_LEFT], 0.0f, PI);
		mat.Scale(mi->m_wheelScale);
		mat.Translate(pos);
		mat.UpdateRW();
	} else if (pHandling->Flags & HANDLING_IS_HELI) {
		// Top rotor
		if (m_aCarNodes[CAR_BONNET]) {
			mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_BONNET]));
			pos = mat.GetPosition();
			mat.SetRotateZ(m_aWheelRotation[1]);
			mat.Translate(pos);
			mat.UpdateRW();
		}
		// Blurred top rotor
		if (m_aCarNodes[CAR_WINDSCREEN]) {
			mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WINDSCREEN]));
			pos = mat.GetPosition();
			mat.SetRotateZ(-m_aWheelRotation[1]);
			mat.Translate(pos);
			mat.UpdateRW();
		}
		// Rear rotor
		if (m_aCarNodes[CAR_BOOT]) {
			mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_BOOT]));
			pos = mat.GetPosition();
			mat.SetRotateX(m_aWheelRotation[3]);
			mat.Translate(pos);
			mat.UpdateRW();
		}
		// Blurred rear rotor
		if (m_aCarNodes[CAR_BUMP_REAR]) {
			mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_BUMP_REAR]));
			pos = mat.GetPosition();
			mat.SetRotateX(-m_aWheelRotation[3]);
			mat.Translate(pos);
			mat.UpdateRW();
		}
	} else {
		// Front right wheel
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_RF]));
		pos = mat.GetPosition();
		pos.z = m_aWheelPosition[CARWHEEL_FRONT_RIGHT];
		float steerAngle = m_fSteerAngle;
		if (steerAngle > 0.0f)
			steerAngle *= 0.6f;
		if (Damage.GetWheelStatus(CARWHEEL_FRONT_RIGHT) == WHEEL_STATUS_BURST)
			mat.SetRotate(m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f,
				steerAngle + 0.3f * Sin(m_aWheelRotation[CARWHEEL_FRONT_RIGHT]));
		else
			mat.SetRotate(m_aWheelRotation[CARWHEEL_FRONT_RIGHT], 0.0f, steerAngle);
		if (GetStatus() == STATUS_PLAYER) {
			if (bHoverCheat && m_aSuspensionSpringRatioPrev[CARWHEEL_FRONT_RIGHT] < 1.0f &&
				m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].GetSurfaceB() == SURFACE_WATER) {
				// hovering on water
				mat.RotateY(-HALFPI);
				if ((CTimer::GetFrameCounter() + CARWHEEL_FRONT_RIGHT) & 1) {
					CParticle::AddParticle(PARTICLE_STEAM_NY_SLOWMOTION,
						m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].GetPoint(), 0.5f * m_vecMoveSpeed + 0.1f * GetRight(),
						nil, 0.4f, hoverParticleCol);
				} else {
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, m_aWheelColPoints[CARWHEEL_FRONT_RIGHT].GetPoint(),
						0.3f * m_vecMoveSpeed + 0.15f * GetRight() + CVector(0.0f, 0.0f, 0.1f), nil, 0.15f,
						hoverParticleCol, CGeneral::GetRandomNumberInRange(0.0f, 10.0f),
						CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1);
				}
			} else {
				// tilt wheel depending oh how much it presses on ground
				float wheelScale = mi->m_wheelScale;
				float groundOffset = pos.z + m_fHeightAboveRoad - 0.5f * wheelScale;
				if (GetModelIndex() == MI_VOODOO)
					groundOffset *= 0.6f;
				mat.RotateY(Asin(MinF(MaxF(-groundOffset, -1.0f), 1.0f)));
			}
		}
		if (pHandling->Flags & HANDLING_NARROW_FRONTW)
			mat.Scale(0.7f * mi->m_wheelScale, mi->m_wheelScale, mi->m_wheelScale);
		else
			mat.Scale(mi->m_wheelScale);
		mat.Translate(pos);
		mat.UpdateRW();

		// Front left wheel
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_LF]));
		pos = mat.GetPosition();
		pos.z = m_aWheelPosition[CARWHEEL_FRONT_LEFT];
		if (m_fSteerAngle < 0.0f)
			steerAngle *= 0.6f;
		if (Damage.GetWheelStatus(CARWHEEL_FRONT_LEFT) == WHEEL_STATUS_BURST)
			mat.SetRotate(-m_aWheelRotation[CARWHEEL_FRONT_LEFT], 0.0f,
				PI + steerAngle + 0.3f * Sin(-m_aWheelRotation[CARWHEEL_FRONT_LEFT]));
		else
			mat.SetRotate(-m_aWheelRotation[CARWHEEL_FRONT_LEFT], 0.0f, PI + steerAngle);
		if (GetStatus() == STATUS_PLAYER) {
			if (bHoverCheat && m_aSuspensionSpringRatioPrev[CARWHEEL_FRONT_LEFT] < 1.0f &&
				m_aWheelColPoints[CARWHEEL_FRONT_LEFT].GetSurfaceB() == SURFACE_WATER) {
				// hovering on water
				mat.RotateY(HALFPI);
				if ((CTimer::GetFrameCounter() + CARWHEEL_FRONT_LEFT) & 1) {
					CParticle::AddParticle(PARTICLE_STEAM_NY_SLOWMOTION,
						m_aWheelColPoints[CARWHEEL_FRONT_LEFT].GetPoint(), 0.5f * m_vecMoveSpeed - 0.1f * GetRight(),
						nil, 0.4f, hoverParticleCol);
				} else {
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, m_aWheelColPoints[CARWHEEL_FRONT_LEFT].GetPoint(),
						0.3f * m_vecMoveSpeed - 0.15f * GetRight() + CVector(0.0f, 0.0f, 0.1f), nil, 0.15f,
						hoverParticleCol, CGeneral::GetRandomNumberInRange(0.0f, 10.0f),
						CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1);
				}
			} else {
				// tilt wheel depending oh how much it presses on ground
				float wheelScale = mi->m_wheelScale;
				float groundOffset = pos.z + m_fHeightAboveRoad - 0.5f * wheelScale;
				if (GetModelIndex() == MI_VOODOO)
					groundOffset *= 0.6f;
				mat.RotateY(Asin(MinF(MaxF(groundOffset, -1.0f), 1.0f)));
			}
		}
		if (pHandling->Flags & HANDLING_NARROW_FRONTW)
			mat.Scale(0.7f * mi->m_wheelScale, mi->m_wheelScale, mi->m_wheelScale);
		else
			mat.Scale(mi->m_wheelScale);
		mat.Translate(pos);
		mat.UpdateRW();
	}

	if ((GetModelIndex() == MI_PHEONIX || GetModelIndex() == MI_BFINJECT) && GetStatus() == STATUS_PLAYER &&
		m_aCarNodes[CAR_WING_LR]) {
		float rotation = 0.0f;

		if (GetModelIndex() == MI_BFINJECT)
			if (m_fPropellerRotation > TWOPI)
				m_fPropellerRotation -= TWOPI;

		if (Abs(m_fGasPedal) > 0.0f) {
			if (GetModelIndex() == MI_BFINJECT) {
				m_fPropellerRotation += 0.2f * CTimer::GetTimeStep();
				rotation = m_fPropellerRotation;
			} else {
				if (m_fPropellerRotation < 1.3f) {
					m_fPropellerRotation = Min(1.3f, m_fPropellerRotation + 0.1f * CTimer::GetTimeStep());
					rotation = m_fPropellerRotation;
				} else {
					float wave = Sin((CTimer::GetTimeInMilliseconds() % 10000) / 70.0f);
					rotation = m_fPropellerRotation + 0.13f * wave;
				}
			}
		} else {
			if (GetModelIndex() == MI_BFINJECT) {
				m_fPropellerRotation += 0.1f * CTimer::GetTimeStep();
				rotation = m_fPropellerRotation;
			} else {
				if (m_fPropellerRotation > 0.0f) {
					m_fPropellerRotation = Max(0.0f, m_fPropellerRotation - 0.05f * CTimer::GetTimeStep());
					rotation = m_fPropellerRotation;
				}
			}
		}

		mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WING_LR]));
		pos = mat.GetPosition();
		if (GetModelIndex() == MI_BFINJECT)
			mat.SetRotateY(rotation);
		else
			mat.SetRotateX(rotation);
		mat.Translate(pos);
		mat.UpdateRW();
	}
}
int16 nLastControlInput = 0;
float fBurstForceMult = 0.03f;

void
CAutomobile::Render()
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex());

	m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 3000;
	mi->SetVehicleColour(m_currentColour1, m_currentColour2);

	if (pHandling->Flags & HANDLING_IS_HELI) {
		int32 rotorAlpha = (1.5f - MinF(1.7f * Max(0.0f, m_aWheelSpeed[1]) / 0.22f, 1.5f)) * 255.0f;
		if (rotorAlpha > 255)
			rotorAlpha = 255;
		int32 blurAlpha = MaxF(1.5f * m_aWheelSpeed[1] / 0.22f - 0.4f, 0.0f) * 150.0f;
		if (blurAlpha > 150)
			blurAlpha = 150;

		// top rotor, rear rotor and their blurred versions
		RslElement *element = 0;
		RslElement **pElement = &element;
		if (m_aCarNodes[CAR_BONNET]) {
			RslNodeForAllObjects(m_aCarNodes[CAR_BONNET], GetCurrentElementObjectCB, pElement);
			if (element)
				SetComponentElementAlpha(element, rotorAlpha);
		}
		element = 0;
		if (m_aCarNodes[CAR_BOOT]) {
			RslNodeForAllObjects(m_aCarNodes[CAR_BOOT], GetCurrentElementObjectCB, pElement);
			if (element)
				SetComponentElementAlpha(element, rotorAlpha);
		}
		element = 0;
		if (m_aCarNodes[CAR_WINDSCREEN]) {
			RslNodeForAllObjects(m_aCarNodes[CAR_WINDSCREEN], GetCurrentElementObjectCB, pElement);
			if (element)
				SetComponentElementAlpha(element, blurAlpha);
		}
		element = 0;
		if (m_aCarNodes[CAR_BUMP_REAR]) {
			RslNodeForAllObjects(m_aCarNodes[CAR_BUMP_REAR], GetCurrentElementObjectCB, pElement);
			if (element)
				SetComponentElementAlpha(element, blurAlpha);
		}
	}

	if (CVehicle::bWheelsOnlyCheat) {
		RslElementRender((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_RB]));
		RslElementRender((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_LB]));
		RslElementRender((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_RF]));
		RslElementRender((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_LF]));
		if (m_aCarNodes[CAR_WHEEL_RM])
			RslElementRender((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_RM]));
		if (m_aCarNodes[CAR_WHEEL_LM])
			RslElementRender((RslElement *)GetFirstObject(m_aCarNodes[CAR_WHEEL_LM]));
	} else
		CEntity::Render();
}

int32
CAutomobile::ProcessEntityCollision(CEntity *ent, CColPoint *colpoints)
{
	int i;
	CColModel *colModel;

	if (GetStatus() != STATUS_SIMPLE)
		bVehicleColProcessed = true;

	if (bUsingSpecialColModel)
		colModel = &CWorld::Players[CWorld::PlayerInFocus].m_ColModel;
	else
		colModel = GetColModel();

	int numCollisions;
	int numWheelCollisions = 0;
	float prevRatios[4] = { m_aSuspensionSpringRatio[0], m_aSuspensionSpringRatio[1], m_aSuspensionSpringRatio[2],
		m_aSuspensionSpringRatio[3] };

	if (m_bIsVehicleBeingShifted || bSkipLineCol || ent->IsPed() || GetModelIndex() == MI_DODO && ent->IsVehicle())
		colModel->numLines = 0;

	numCollisions = CCollision::ProcessColModels(GetMatrix(), *colModel, ent->GetMatrix(), *ent->GetColModel(),
		colpoints, m_aWheelColPoints, m_aSuspensionSpringRatio);

	// m_aSuspensionSpringRatio are now set to the point where the tyre touches ground.
	// In ProcessControl these will be re-normalized to ignore the tyre radius.

	if (colModel->numLines == 0)
		colModel->numLines = 4;
	else {
		for (i = 0; i < 4; i++)
			if (m_aSuspensionSpringRatio[i] < 1.0f && m_aSuspensionSpringRatio[i] < prevRatios[i]) {
				numWheelCollisions++;

				// wheel is touching a physical
				if (ent->IsVehicle() || ent->IsObject()) {
					CPhysical *phys = (CPhysical *)ent;

					m_aGroundPhysical[i] = phys;
					phys->RegisterReference((CEntity **)&m_aGroundPhysical[i]);
					m_aGroundOffset[i] = m_aWheelColPoints[i].point - phys->GetPosition();
				}

				m_nSurfaceTouched = m_aWheelColPoints[i].GetSurfaceB();
				if (ent->IsBuilding())
					m_pCurGroundEntity = ent;
			}
	}

	if (numCollisions > 0 || numWheelCollisions > 0) {
		AddCollisionRecord(ent);
		if (!ent->IsBuilding())
			((CPhysical *)ent)->AddCollisionRecord(this);

		if (numCollisions > 0)
			if (ent->IsBuilding() || ent->IsObject() && ((CPhysical *)ent)->bInfiniteMass)
				SetHasHitWall(true);
	}

	return numCollisions;
}

void
CAutomobile::ProcessControlInputs(uint8 pad)
{
	if (FindPlayerVehicle() == this && CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle)
		return;

	float speed = DotProduct(m_vecMoveSpeed, GetForward());

	if (CPad::GetPad(pad)->GetExitVehicle() &&
		!(pDriver && pDriver->m_pVehicleAnim &&
			(pDriver->m_pVehicleAnim->GetAnimId() == ANIM_STD_ROLLOUT_LHS ||
				pDriver->m_pVehicleAnim->GetAnimId() == ANIM_STD_ROLLOUT_RHS)))
		SetHandbrake(true);
	else
		SetHandbrake(CPad::GetPad(pad)->GetHandBrake() != 0);

	m_fSteerInput +=
		(-CPad::GetPad(pad)->GetSteeringLeftRight() / 128.0f - m_fSteerInput) * 0.2f * CTimer::GetTimeStep();
	nLastControlInput = 0;
	m_fSteerInput = MinF(1.0f, MaxF(-1.0f, m_fSteerInput));

	float acceleration = (CPad::GetPad(pad)->GetAccelerate() - CPad::GetPad(pad)->GetBrake()) / 255.0f;
	if (CEntity::GetModelIndex() == MI_DODO && acceleration < 0.0f)
		acceleration *= 0.3f;
	if (Abs(speed) < 0.01f) {
		// standing still, go into direction we want
		if (CPad::GetPad(pad)->GetAccelerate() > 150.0f && CPad::GetPad(pad)->GetBrake() > 150.0f) {
			m_fGasPedal = CPad::GetPad(pad)->GetAccelerate() / 255.0f;
			m_fBrakePedal = CPad::GetPad(pad)->GetBrake() / 255.0f;
			m_doingBurnout = 1;
		} else {
			m_fGasPedal = acceleration;
			m_fBrakePedal = 0.0f;
		}
	} else {
		if (speed >= 0.0f) {
			// moving forwards
			if (acceleration >= 0.0f) {
				m_fGasPedal = acceleration;
				m_fBrakePedal = 0.0f;
			} else {
				m_fGasPedal = 0.0f;
				m_fBrakePedal = -acceleration;
			}
		} else {
			// moving backwards
			if (acceleration >= 0.0f) {
				m_fGasPedal = 0.0f;
				m_fBrakePedal = acceleration;
			} else {
				m_fGasPedal = acceleration;
				m_fBrakePedal = 0.0f;
			}
		}
	}

	// actually turn the wheels
	static float fValue;
	if (m_fSteerInput >= 0.0f)
		fValue = sq(m_fSteerInput);
	else
		fValue = -m_fSteerInput * m_fSteerInput;
	m_fSteerAngle = fValue * DEGTORAD(pHandling->fSteeringLock);

	if (bComedyControls) {
		uint16 rnd = CGeneral::GetRandomNumber() % 10;
		switch (m_comedyControlState) {
		case 0:
			if (rnd < 2)
				m_comedyControlState = 1;
			else if (rnd < 4)
				m_comedyControlState = 2;
			break;
		case 1:
			m_fSteerAngle += 0.05f;
			if (rnd < 2)
				m_comedyControlState = 0;
			break;
		case 2:
			m_fSteerAngle -= 0.05f;
			if (rnd < 2)
				m_comedyControlState = 0;
			break;
		}
	} else
		m_comedyControlState = 0;

	// brake if the player isn't in control
	if (CPad::GetPad(0)->DisablePlayerControls || CPad::GetPad(0)->unk_84 || unk_348)
		if (gMultiplayerSuperBrakeOnPause || unk_348) {
			m_fBrakePedal = 1.0f;
			SetHandbrake(true);
			m_fGasPedal = 0.0f;

			FindPlayerPed()->KeepAreaAroundPlayerClear();

			// slow down car immediately
			float moveSpeed = m_vecMoveSpeed.Magnitude();
			if (moveSpeed > 0.28f)
				m_vecMoveSpeed = m_vecMoveSpeed * (0.28f / moveSpeed);
		}
}

void
CAutomobile::BlowUpCar(CEntity *culprit)
{
	if (!bCanBeDamaged || GetStatus() == STATUS_WRECKED)
		return;

	if (culprit == FindPlayerPed() || culprit == FindPlayerVehicle()) {
		CWorld::Players[CWorld::PlayerInFocus].m_nHavocLevel += 20;
		CWorld::Players[CWorld::PlayerInFocus].m_fMediaAttention += 10.0f;
		CStats::PropertyDestroyed += CGeneral::GetRandomNumber() % 6000 + 4000;
	}

	// explosion pushes vehicle up
	m_vecMoveSpeed.z += 0.13f;
	SetStatus(STATUS_WRECKED);
	bRenderScorched = true;
	m_nTimeOfDeath = CTimer::GetTimeInMilliseconds();
	Damage.FuckCarCompletely();

	if (CEntity::GetModelIndex() != MI_RCBANDIT) {
		SetBumperDamage(CAR_BUMP_FRONT, VEHBUMPER_FRONT);
		SetBumperDamage(CAR_BUMP_REAR, VEHBUMPER_REAR);
		SetDoorDamage(CAR_BONNET, DOOR_BONNET);
		SetDoorDamage(CAR_BOOT, DOOR_BOOT);
		SetDoorDamage(CAR_DOOR_LF, DOOR_FRONT_LEFT);
		SetDoorDamage(CAR_DOOR_RF, DOOR_FRONT_RIGHT);
		SetDoorDamage(CAR_DOOR_LR, DOOR_REAR_LEFT);
		SetDoorDamage(CAR_DOOR_RR, DOOR_REAR_RIGHT);
		SpawnFlyingComponent(CAR_WHEEL_LF, COMPGROUP_WHEEL);
		RslNode *node = m_aCarNodes[CAR_WHEEL_LF];
		RslElement *element = 0;
		RslNodeForAllObjects(node, GetCurrentElementObjectCB, &element);
		if (element)
			RslElementSetFlags(element, 0);
	}

	m_fHealth = 0.0f;
	m_nBombTimer = 0;
	m_bombType = CARBOMB_NONE;

	TheCamera.CamShake(0.7f, GetPosition().x, GetPosition().y, GetPosition().z);

	CVector pos = GetPosition();
	KillPedsInVehicle(culprit);

	bEngineOn = false;
	bLightsOn = false;
	bTaxiLight = false;
	m_bSirenOrAlarm = false;
	if (bIsAmbulanceOnDuty) {
		bIsAmbulanceOnDuty = false;
		CCarCtrl::NumAmbulancesOnDuty--;
	}
	if (bIsFireTruckOnDuty) {
		bIsFireTruckOnDuty = false;
		CCarCtrl::NumFiretrucksOnDuty--;
	}
	ChangeLawEnforcerState(false);

	gFireManager.StartFire(this, culprit, 0.8f, true, true);
	CDarkel::RegisterCarBlownUpByPlayer(this);
	if (CEntity::GetModelIndex() == MI_RCBANDIT)
		CExplosion::AddExplosion(this, culprit, EXPLOSION_CAR_QUICK, GetPosition(), 0, true, true, false);
	else
		CExplosion::AddExplosion(this, culprit, EXPLOSION_CAR, GetPosition(), 0, true, true, false);
}

void
CAutomobile::RemoveRefsToVehicle(CEntity *ent)
{
	int i;
	for (i = 0; i < 4; i++)
		if (m_aGroundPhysical[i] == ent)
			m_aGroundPhysical[i] = nil;
}

bool
CAutomobile::SetUpWheelColModel(CColModel *colModel)
{
	CVehicleModelInfo *mi = GetModelInfo();
	CColModel *vehColModel = mi->GetColModel();

	if (GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI || GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE)
		return false;

	colModel->boundingSphere = vehColModel->boundingSphere;
	colModel->boundingBox = vehColModel->boundingBox;

	CMatrix mat;
	mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_LF]), false);
	colModel->spheres[0].Set(mi->m_wheelScale / 2, mat.GetPosition(), SURFACE_RUBBER, CAR_PIECE_WHEEL_LF);
	mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_LB]), false);
	colModel->spheres[1].Set(mi->m_wheelScale / 2, mat.GetPosition(), SURFACE_RUBBER, CAR_PIECE_WHEEL_LR);
	mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_RF]), false);
	colModel->spheres[2].Set(mi->m_wheelScale / 2, mat.GetPosition(), SURFACE_RUBBER, CAR_PIECE_WHEEL_RF);
	mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_RB]), false);
	colModel->spheres[3].Set(mi->m_wheelScale / 2, mat.GetPosition(), SURFACE_RUBBER, CAR_PIECE_WHEEL_RR);

	if (m_aCarNodes[CAR_WHEEL_LM] != nil && m_aCarNodes[CAR_WHEEL_RM] != nil) {
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_LM]), false);
		colModel->spheres[4].Set(mi->m_wheelScale / 2, mat.GetPosition(), SURFACE_RUBBER, CAR_PIECE_WHEEL_LR);
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WHEEL_RM]), false);
		colModel->spheres[5].Set(mi->m_wheelScale / 2, mat.GetPosition(), SURFACE_RUBBER, CAR_PIECE_WHEEL_RR);
		colModel->numSpheres = 6;
	} else
		colModel->numSpheres = 4;

	return true;
}

void
CAutomobile::BurstTyre(uint8 wheel, bool applyForces)
{
	if (GetModelIndex() == MI_RHINO || bTyresDontBurst)
		return;

	switch (wheel) {
	case CAR_PIECE_WHEEL_LF: wheel = CARWHEEL_FRONT_LEFT; break;
	case CAR_PIECE_WHEEL_LR: wheel = CARWHEEL_REAR_LEFT; break;
	case CAR_PIECE_WHEEL_RF: wheel = CARWHEEL_FRONT_RIGHT; break;
	case CAR_PIECE_WHEEL_RR: wheel = CARWHEEL_REAR_RIGHT; break;
	}

	int status = Damage.GetWheelStatus(wheel);
	if (status == WHEEL_STATUS_OK) {
		Damage.SetWheelStatus(wheel, WHEEL_STATUS_BURST);
		CStats::TyresPopped++;
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_TYRE_POP, 0.0f);

		if (GetStatus() == STATUS_SIMPLE) {
			SetStatus(STATUS_PHYSICS);
			CCarCtrl::SwitchVehicleToRealPhysics(this);
		}

		if (applyForces) {
			float force = fBurstForceMult;
			ApplyMoveForce(CGeneral::GetRandomNumberInRange(-force, force) * m_fMass * GetRight());
			force = fBurstForceMult;
			ApplyTurnForce(CGeneral::GetRandomNumberInRange(-force, force) * m_fTurnMass * GetRight(), GetForward());
		}
	}
}

void
CAutomobile::Fix()
{
	int component;

	Damage.ResetDamageStatus();

	if (pHandling->Flags & HANDLING_NO_DOORS) {
		Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_MISSING);
		Damage.SetDoorStatus(DOOR_FRONT_RIGHT, DOOR_STATUS_MISSING);
		Damage.SetDoorStatus(DOOR_REAR_LEFT, DOOR_STATUS_MISSING);
		Damage.SetDoorStatus(DOOR_REAR_RIGHT, DOOR_STATUS_MISSING);
	}

	bIsDamaged = false;
	RslElementGroupForAllElements(
		(RslElementGroup *)m_rslObject, CVehicleModelInfo::HideAllComponentsElementCB, (void *)ELEMENT_FLAG_DAM);

	for (component = CAR_BUMP_FRONT; component < NUM_CAR_NODES; component++) {
		if (m_aCarNodes[component]) {
			CMatrix mat(RslNodeGetMatrix(m_aCarNodes[component]));
			mat.SetTranslate(mat.GetPosition().x, mat.GetPosition().y, mat.GetPosition().z);
			mat.UpdateRW();
		}
	}

	Damage.SetWheelStatus(CARWHEEL_FRONT_LEFT, WHEEL_STATUS_OK);
	Damage.SetWheelStatus(CARWHEEL_REAR_LEFT, WHEEL_STATUS_OK);
	Damage.SetWheelStatus(CARWHEEL_FRONT_RIGHT, WHEEL_STATUS_OK);
	Damage.SetWheelStatus(CARWHEEL_REAR_RIGHT, WHEEL_STATUS_OK);
}

void
CAutomobile::SetTaxiLight(bool light)
{
	bTaxiLight = light;
}

void
CAutomobile::PlayCarHorn()
{
	uint32 r;

	if (IsAlarmOn() || FindPlayerVehicle() == this && CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle ||
		m_nCarHornTimer != 0)
		return;

	if (m_nCarHornDelay) {
		m_nCarHornDelay--;
		return;
	}

	m_nCarHornDelay = (CGeneral::GetRandomNumber() & 0x7F) + 150;
	r = m_nCarHornDelay & 7;
	if (r < 2) {
		m_nCarHornTimer = 45;
	} else if (r < 4) {
		if (pDriver)
			pDriver->Say(SOUND_PED_ANNOYED_DRIVER);
		m_nCarHornTimer = 45;
	} else {
		if (pDriver)
			pDriver->Say(SOUND_PED_ANNOYED_DRIVER);
	}
}

void
CAutomobile::PlayHornIfNecessary()
{
	if (AutoPilot.m_bSlowedDownBecauseOfPeds || AutoPilot.m_bSlowedDownBecauseOfCars)
		if (!HasCarStoppedBecauseOfLight())
			PlayCarHorn();
}

void
CAutomobile::ScanForCrimes()
{
	if (FindPlayerVehicle() && FindPlayerVehicle()->IsCar())
		if (FindPlayerVehicle()->IsAlarmOn()) {
			// if player's alarm is on, increase wanted level
			CVector unused, dist; //! GUESS: unused: inferred from the size of the frame
			dist = FindPlayerVehicle()->GetPosition() - GetPosition();
			if (dist.MagnitudeSqr() < sq(20.0f))
				CWorld::Players[CWorld::PlayerInFocus].m_pPed->SetWantedLevelNoDrop(1);
		}
}

bool
CAutomobile::IsRoomForPedToLeaveCar(uint32 component, CVector *doorOffset)
{
	CVector seatOffset, seatPos, doorPos, offset, pedPos, dist, off;
	CColPoint colpoint;
	CVehicleModelInfo *mi = GetModelInfo();
	CEntity *ent = nil;
	colpoint.point.x = 0.0f;
	colpoint.point.y = 0.0f;
	colpoint.point.z = 0.0f;

	switch (component) {
	case CAR_DOOR_LF:
		seatOffset = mi->GetFrontSeatPosn();
		seatOffset.x = -seatOffset.x;
		break;
	case CAR_DOOR_RF: seatOffset = mi->GetFrontSeatPosn(); break;
	case CAR_DOOR_LR:
		seatOffset = mi->m_positions[CAR_POS_BACKSEAT];
		seatOffset.x = -seatOffset.x;
		break;
	case CAR_DOOR_RR: seatOffset = mi->m_positions[CAR_POS_BACKSEAT]; break;
	}
	seatPos = GetMatrix() * seatOffset;

	doorPos = CPed::GetPositionToOpenCarDoor(this, component);
	if (doorOffset) {
		off = *doorOffset;
		if (component == CAR_DOOR_RF || component == CAR_DOOR_RR)
			off.x = -off.x;
		offset = Multiply3x3(GetMatrix(), off);
		doorPos += offset;
	}

	if (GetUp().z < 0.0f) {
		seatPos.z += 0.5f;
		doorPos.z += 0.5f;
	}

	dist = doorPos - seatPos;

	// Removing that makes this func. return false for van doors.
	doorPos.z += 0.5f;
	float length = dist.Magnitude();
	pedPos = seatPos + dist * ((length + 0.6f) / length);

	if (!CWorld::GetIsLineOfSightClear(seatPos, pedPos, true, false, false, true, false, false, false, true))
		return false;
	if (CWorld::TestSphereAgainstWorld(doorPos, 0.6f, this, true, true, false, true, false, false, false, true))
		return false;
	bool found =
		CWorld::ProcessVerticalLine(doorPos, 1000.0f, colpoint, ent, true, false, false, true, false, false, nil, true);
	float upperZ = colpoint.GetPoint().z;
	if (found && upperZ > doorPos.z && upperZ < doorPos.z + 0.6f)
		return false;
	if (!CWorld::ProcessVerticalLine(
			doorPos, -1000.0f, colpoint, ent, true, false, false, true, false, false, nil, true))
		return false;
	float lowerZ = colpoint.GetPoint().z;
	if (upperZ != 0.0f && upperZ < lowerZ)
		return false;
	return true;
}

int32
CAutomobile::RcbanditCheckHitWheels()
{
	int x, xmin, xmax;
	int y, ymin, ymax;

	int x1 = CWorld::GetSectorIndex(GetPosition().x - 2.0f);
	int y1 = CWorld::GetSectorIndex(GetPosition().y - 2.0f);
	int x2 = CWorld::GetSectorIndex(GetPosition().x + 2.0f);
	int y2 = CWorld::GetSectorIndex(GetPosition().y + 2.0f);
	xmin = Max(x1, 0);
	ymin = Max(y1, 0);
	xmax = Min(x2, NUMSECTORS_X - 1);
	ymax = Min(y2, NUMSECTORS_Y - 1);

	CWorld::AdvanceCurrentScanCode();

	for (y = ymin; y <= ymax; y++)
		for (x = xmin; x <= xmax; x++) {
			CSector *s = CWorld::GetSector(x, y);
			if (RcbanditCheck1CarWheels(s->m_lists[ENTITYLIST_VEHICLES]))
				return 1;
			if (RcbanditCheck1CarWheels(s->m_lists[ENTITYLIST_VEHICLES_OVERLAP]))
				return 1;
		}
	return 0;
}

int32
CAutomobile::RcbanditCheck1CarWheels(CPtrList &list)
{
	int i;
	CPtrNode *node;
	CAutomobile *car;
	CColModel *colModel = GetColModel();
	CVehicleModelInfo *mi;

	node = list.first;
	static CMatrix matW2B;
	while (node) {
		car = (CAutomobile *)node->item;
		node = node->next;
		if (car != this && car->IsCar() && car->GetModelIndex() != MI_RCBANDIT &&
			car->m_scanCode != CWorld::GetCurrentScanCode()) {
			car->m_scanCode = CWorld::GetCurrentScanCode();

			bool isNear = Abs(this->GetPosition().x - car->GetPosition().x) < 10.0f &&
				Abs(this->GetPosition().y - car->GetPosition().y) < 10.0f;
			if (isNear) {
				mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(car->GetModelIndex());

				for (i = 0; i < 4; i++) {
					if (car->m_aSuspensionSpringRatioPrev[i] < 1.0f || car->GetStatus() == STATUS_SIMPLE) {
						CVector wheelPos;
						CColSphere sph;
						mi->GetWheelPosn(i, wheelPos);
						matW2B = Invert(GetMatrix(), matW2B);
						sph.center = matW2B * (car->GetMatrix() * wheelPos);
						sph.radius = mi->m_wheelScale * 0.25f;
						if (TestSphereBox(sph, colModel->boundingBox))
							return 1;
					}
				}
			}
		}
	}
	return 0;
}

void
CPed::DeadPedMakesTyresBloody()
{
	int32 minX = GetSectorIndexX(GetPosition().x - 2.0f);
	int32 minY = GetSectorIndexY(GetPosition().y - 2.0f);
	int32 maxX = GetSectorIndexX(GetPosition().x + 2.0f);
	int32 maxY = GetSectorIndexY(GetPosition().y + 2.0f);
	minX = Max(minX, 0);
	minY = Max(minY, 0);
	maxX = Min(maxX, NUMSECTORS_X - 1);
	maxY = Min(maxY, NUMSECTORS_Y - 1);

	CWorld::AdvanceCurrentScanCode();

	for (int32 y = minY; y <= maxY; y++)
		for (int32 x = minX; x <= maxX; x++) {
			CSector *sector = CWorld::GetSector(x, y);
			MakeTyresMuddySectorList(sector->m_lists[ENTITYLIST_VEHICLES]);
			MakeTyresMuddySectorList(sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP]);
		}
}

void
CPed::MakeTyresMuddySectorList(CPtrList &list)
{
	CAutomobile *car = 0;
	CBike *bike = 0;

	for (CPtrNode *node = list.first; node;) {
		CVehicle *veh = (CVehicle *)node->item;
		node = node->next;
		if (veh->m_scanCode != CWorld::GetCurrentScanCode()) {
			veh->m_scanCode = CWorld::GetCurrentScanCode();

			bool isNear = false;
			if (Abs(GetPosition().x - veh->GetPosition().x) < 10.0f &&
				Abs(GetPosition().y - veh->GetPosition().y) < 10.0f)
				isNear = true;
			if (isNear) {
				if (veh->m_vehType == VEHICLE_TYPE_CAR) {
					car = (CAutomobile *)veh;
					bike = 0;
				} else if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
					car = 0;
					bike = (CBike *)veh;
				}
				if (veh->m_vecMoveSpeed.MagnitudeSqr2D() > 0.05f) {
					int32 i;
					float distSqr;
					if (car) {
						for (i = 0; i < 4; i++) {
							if (!car->m_aWheelSkidmarkBloody[i] && car->m_aSuspensionSpringRatio[i] < 1.0f) {
								CVector wheelPos, pos;
								switch (i) {
								case 0:
									wheelPos = CVector(-car->GetColModel()->boundingBox.max.x,
										car->GetColModel()->boundingBox.max.y, 0.0f);
									break;
								case 1:
									wheelPos = CVector(-car->GetColModel()->boundingBox.max.x,
										car->GetColModel()->boundingBox.min.y, 0.0f);
									break;
								case 2:
									wheelPos = CVector(car->GetColModel()->boundingBox.max.x,
										car->GetColModel()->boundingBox.max.y, 0.0f);
									break;
								case 3:
									wheelPos = CVector(car->GetColModel()->boundingBox.max.x,
										car->GetColModel()->boundingBox.min.y, 0.0f);
									break;
								}
								pos = *car * wheelPos;
								if (Abs(pos.z - GetPosition().z) < 2.0f) {
									distSqr = sq(pos.x - GetPosition().x) + sq(pos.y - GetPosition().y);
									if (distSqr < 1.0f) {
										if (CGame::nastyGame) {
											car->m_aWheelSkidmarkBloody[i] = true;
											DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_SPLATTER, 0.0f);
										}
										if (car->m_fMass > 500.0f) {
											car->ApplyMoveForce(0.0f, 0.0f, 50.0f * Min(1.0f, m_fMass * 0.001f));
											car->ApplyTurnForce(0.0f, 0.0f, 50.0f * Min(1.0f, m_fTurnMass * 0.0005f),
												pos.x - car->GetPosition().x, pos.y - car->GetPosition().y,
												pos.z - car->GetPosition().z);
											if (car == FindPlayerVehicle())
												CPad::GetPad(0)->StartShake(300, 70);
										}
									}
								}
							}
						}
					} else if (bike) {
						for (i = 0; i < 2; i++) {
							if (!bike->m_aWheelSkidmarkBloody[i] && bike->m_aSuspensionSpringRatio[i * 2] < 1.0f) {
								CVector wheelPos, pos;
								switch (i) {
								case 0:
									wheelPos = CVector(0.0f, 0.8f * bike->GetColModel()->boundingBox.max.y, 0.0f);
									break;
								case 1:
									wheelPos = CVector(0.0f, 0.8f * bike->GetColModel()->boundingBox.min.y, 0.0f);
									break;
								}
								pos = *bike * wheelPos;
								if (Abs(pos.z - GetPosition().z) < 2.0f) {
									distSqr = sq(pos.x - GetPosition().x) + sq(pos.y - GetPosition().y);
									if (distSqr < 1.0f) {
										if (CGame::nastyGame) {
											bike->m_aWheelSkidmarkBloody[i] = true;
											DMAudio.PlayOneShot(bike->m_audioEntityId, SOUND_SPLATTER, 0.0f);
										}
										if (bike->m_fMass > 100.0f) {
											bike->ApplyMoveForce(0.0f, 0.0f, 10.0f);
											bike->ApplyTurnForce(0.0f, 0.0f, 10.0f, pos.x - bike->GetPosition().x,
												pos.y - bike->GetPosition().y, pos.z - bike->GetPosition().z);
											if (bike == FindPlayerVehicle())
												CPad::GetPad(0)->StartShake(300, 70);
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
}

void
CAutomobile::SetBusDoorTimer(uint32 timer, uint8 type)
{
	if (timer < 1000)
		timer = 1000;
	if (type == 0)
		// open and close
		m_nBusDoorTimerStart = CTimer::GetTimeInMilliseconds();
	else
		// only close
		m_nBusDoorTimerStart = CTimer::GetTimeInMilliseconds() - 500;
	m_nBusDoorTimerEnd = m_nBusDoorTimerStart + timer;
}

void
CAutomobile::ProcessAutoBusDoors()
{
	if (CTimer::GetTimeInMilliseconds() < m_nBusDoorTimerEnd) {
		if (m_nBusDoorTimerEnd != 0 && CTimer::GetTimeInMilliseconds() > m_nBusDoorTimerEnd - 500) {
			// close door
			if (!IsDoorMissing(DOOR_FRONT_LEFT) && !(m_nGettingInFlags & CAR_DOOR_FLAG_LF)) {
				float ratio;
				if (!IsDoorClosed(DOOR_FRONT_LEFT))
					ratio = 1.0f - (CTimer::GetTimeInMilliseconds() - (m_nBusDoorTimerEnd - 500)) / 500.0f;
				else {
					m_nBusDoorTimerEnd = CTimer::GetTimeInMilliseconds();
					ratio = 0.0f;
				}
				OpenDoor(CAR_DOOR_LF, DOOR_FRONT_LEFT, ratio);
			}

			if (!IsDoorMissing(DOOR_FRONT_RIGHT) && !(m_nGettingInFlags & CAR_DOOR_FLAG_RF)) {
				float ratio;
				if (!IsDoorClosed(DOOR_FRONT_RIGHT))
					ratio = 1.0f - (CTimer::GetTimeInMilliseconds() - (m_nBusDoorTimerEnd - 500)) / 500.0f;
				else {
					m_nBusDoorTimerEnd = CTimer::GetTimeInMilliseconds();
					ratio = 0.0f;
				}
				OpenDoor(CAR_DOOR_RF, DOOR_FRONT_RIGHT, ratio);
			}
		}
	} else {
		// ended
		if (m_nBusDoorTimerStart) {
			if (!IsDoorMissing(DOOR_FRONT_LEFT) && !(m_nGettingInFlags & CAR_DOOR_FLAG_LF))
				OpenDoor(CAR_DOOR_LF, DOOR_FRONT_LEFT, 0.0f);
			if (!IsDoorMissing(DOOR_FRONT_RIGHT) && !(m_nGettingInFlags & CAR_DOOR_FLAG_RF))
				OpenDoor(CAR_DOOR_RF, DOOR_FRONT_RIGHT, 0.0f);
			m_nBusDoorTimerStart = 0;
			m_nBusDoorTimerEnd = 0;
		}
	}
}

void
CAutomobile::TankControl()
{
	// These coords are 1 unit higher then they should be relative to model center
	CVector turrentBase(0.0f, -1.394f, 2.296f);
	CVector gunEnd(0.0f, 2.95f, 2.97f);
	CVector baseToEnd = gunEnd - turrentBase;

	if (this != FindPlayerVehicle())
		return;
	if (CWorld::Players[CWorld::PlayerInFocus].m_WBState != WBSTATE_PLAYING)
		return;

	// Rotate turret
	float prevAngle = m_fCarGunLR;
	float timeStep = CTimer::GetTimeStep();
	float turn = CPad::GetPad(0)->GetCarGunLeftRight(true) * 0.00015f;
	m_fCarGunLR -= timeStep * turn;
	REPLAY(MouseTurnsTurret(this, &m_fCarGunLR, timeStep * 0.0192f);) // as fast as the stick

	if (m_fCarGunLR < 0.0f)
		m_fCarGunLR += TWOPI;
	if (m_fCarGunLR > TWOPI)
		m_fCarGunLR -= TWOPI;
	if (prevAngle != m_fCarGunLR)
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_TANK_TURRET_ROTATE, AbsRef(m_fCarGunLR - prevAngle));

	// Shoot
	if (CPad::GetPad(0)->CarGunJustUp() &&
		CTimer::GetTimeInMilliseconds() > CWorld::Players[CWorld::PlayerInFocus].m_nTimeTankShotGun + 800) {
		CWorld::Players[CWorld::PlayerInFocus].m_nTimeTankShotGun = CTimer::GetTimeInMilliseconds();

		// more like -sin(angle), cos(angle), i.e. rotated (0,1,0)
		CVector turretDir(Sin(-m_fCarGunLR), Cos(-m_fCarGunLR), 0.0f);
		turretDir = Multiply3x3(GetMatrix(), turretDir);

		float s = Sin(m_fCarGunLR);
		float c = Cos(m_fCarGunLR);
		CVector rotatedEnd(baseToEnd.x * c - baseToEnd.y * s, baseToEnd.x * s + baseToEnd.y * c,
			baseToEnd.z - 1.0f); // correct offset here
		rotatedEnd += turrentBase;

		CVector point1 = GetMatrix() * rotatedEnd;
		m_vecMoveSpeed -= 0.06f * turretDir;
		CVector point2 = point1 + 60.0f * turretDir;
		m_vecMoveSpeed.z += 0.05f;

		CWeapon::DoTankDoomAiming(FindPlayerVehicle(), FindPlayerPed(), &point1, &point2);
		CColPoint colpoint;
		CEntity *entity = 0;
		CWorld::ProcessLineOfSight(point1, point2, colpoint, entity, true, true, true, true, true, true, false);
		//! MAYBE: two equal branches, needed for the match
		if (entity) {
			point2 = colpoint.GetPoint();
			point2 -= 0.04f * (point2 - point1);
			CExplosion::AddExplosion(0, FindPlayerPed(), EXPLOSION_TANK_GRENADE, point2, 0, true, true, false);
		} else
			CExplosion::AddExplosion(0, FindPlayerPed(), EXPLOSION_TANK_GRENADE, point2, 0, true, true, false);

		// Add particles on the way to the explosion;
		RslRGBA black = { 0, 0, 0, 0 };
		float shotDist = (point2 - point1).Magnitude();
		int32 n = shotDist / 4.0f;
		for (int32 i = 0; i < n; i++) {
			float f = (float)i / n;
			CVector pos = point1 + f * (point2 - point1);
			CParticle::AddParticle(PARTICLE_HELI_DUST, pos, CVector(0.0f, 0.0f, 0.0f), 0, 0.1f, black);
		}

		// More particles
		CVector shotDir = point2 - point1;
		shotDir.Normalise();
		for (int32 i = 0; i < 15; i++) {
			float f = i / 15.0f;
			CVector pos = point1;
			CVector dir = CGeneral::GetRandomNumberInRange(0.7f, 1.0f) * shotDir;
			dir *= f;
			CParticle::AddParticle(
				PARTICLE_GUNSMOKE2, pos, dir, 0, CGeneral::GetRandomNumberInRange(1.0f, 1.5f) * f, black, 0, 0, 3);
		}

		// And some gun flashes near the gun
		CVector nullDir(0.0f, 0.0f, 0.0f);
		CVector flashPos = point1;
		int32 lifeSpan = 250;
		if (m_vecMoveSpeed.Magnitude() > 0.08f) {
			lifeSpan = 125;
			flashPos.x += 5.0f * m_vecMoveSpeed.x;
			flashPos.y += 5.0f * m_vecMoveSpeed.y;
		}
		CParticle::AddParticle(PARTICLE_GUNFLASH, flashPos, nullDir, 0, 0.4f, black, 0, 0, 0, lifeSpan);
		flashPos += 0.3f * shotDir;
		CParticle::AddParticle(PARTICLE_GUNFLASH, flashPos, nullDir, 0, 0.2f, black, 0, 0, 0, lifeSpan);
		flashPos += 0.1f * shotDir;
		CParticle::AddParticle(PARTICLE_GUNFLASH, flashPos, nullDir, 0, 0.15f, black, 0, 0, 0, lifeSpan);
	}

	if (m_aCarNodes[CAR_WINDSCREEN]) {
		CMatrix mat;
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_WINDSCREEN]), false);
		CVector pos = mat.GetPosition();
		mat.SetRotateZ(m_fCarGunLR);
		mat.Translate(pos);
		mat.UpdateRW();
	}
}

void
CAutomobile::BlowUpCarsInPath()
{
	int i;

	if (m_vecMoveSpeed.Magnitude() > 0.1f && bTankDetonateCars)
		for (i = 0; i < m_nCollisionRecords; i++)
			if (m_aCollisionRecords[i] && m_aCollisionRecords[i]->IsVehicle() &&
				IsVehiclePointerValid((CVehicle *)m_aCollisionRecords[i]) &&
				m_aCollisionRecords[i]->GetModelIndex() != MI_RHINO && !m_aCollisionRecords[i]->bRenderScorched) {
				if (this == FindPlayerVehicle())
					CEventList::RegisterEvent(
						EVENT_EXPLOSION, EVENT_ENTITY_VEHICLE, m_aCollisionRecords[i], FindPlayerPed(), 2000);
				((CVehicle *)m_aCollisionRecords[i])->BlowUpCar(this);
			}
}

void
CAutomobile::PlaceOnRoadProperly()
{
	CVector front, rear, fwd, pos;
	CColPoint point;
	CVector start, up;
	CEntity *entity;
	CColModel *colModel = GetColModel();
	float lenFwd = colModel->boundingBox.max.y;
	float lenBack = -colModel->boundingBox.min.y;

	fwd = GetForward();
	front.x = GetPosition().x + fwd.x * lenFwd;
	front.y = GetPosition().y + fwd.y * lenFwd;
	front.z = GetPosition().z - 5.0f;
	rear.x = GetPosition().x - fwd.x * lenBack;
	rear.y = GetPosition().y - fwd.y * lenBack;
	start = front;
	start.z = GetPosition().z + 5.0f;
	if (CWorld::ProcessVerticalLine(start, front.z, point, entity, true, false, false, false, false, false, nil)) {
		front.z = point.GetPoint().z;
		m_pCurGroundEntity = entity;
	} else {
		front.z = m_fMapObjectHeightAhead;
	}

	rear.z = GetPosition().z - 5.0f;
	start = rear;
	start.z = GetPosition().z + 5.0f;
	if (CWorld::ProcessVerticalLine(start, rear.z, point, entity, true, false, false, false, false, false, nil)) {
		rear.z = point.GetPoint().z;
		m_pCurGroundEntity = entity;
	} else {
		rear.z = m_fMapObjectHeightBehind;
	}

	float len = lenFwd + lenBack;
	float angle = Atan((front.z - rear.z) / len);
	float c = Cos(angle);
	float s = Sin(angle);

	rx = (front.y - rear.y) / len;
	ry = -(front.x - rear.x) / len;
	rz = 0.0f;
	fx = -c * ry;
	fy = c * rx;
	fz = s;
	up = CrossProduct(GetRight(), GetForward());
	ux = up.x;
	uy = up.y;
	uz = up.z;
	pos = (front + rear) * 0.5f;
	pos.z += GetHeightAboveRoad();
	SetPosition(pos);
}

CPed *
CAutomobile::KnockPedOutCar(eWeaponType weapon, uint16 door, CPed *ped)
{
	AnimationId anim = ANIM_STD_KO_FRONT;
	if (ped) {
		ped->m_vehDoor = door;
		ped->SetPedState(PED_IDLE);
		CAnimManager::BlendAnimation((RslElementGroup *)ped->m_rslObject, ped->m_animGroup, ANIM_STD_IDLE, 100.0f);
		CPed::PedSetOutCarCB(nil, ped);
		ped->SetMoveState(PEDMOVE_STILL);
		if (GetUp().z < 0.0f)
			ped->SetHeading(CGeneral::LimitRadianAngle(GetForward().Heading() + PI));
		else
			ped->SetHeading(GetForward().Heading());

		switch (weapon) {
		case WEAPONTYPE_BASEBALLBAT:
		case WEAPONTYPE_RAMMEDBYCAR:
		case WEAPONTYPE_FALL:
			ped->m_vecMoveSpeed = m_vecMoveSpeed;
			anim = ANIM_STD_SPINFORWARD_LEFT;
			ped->ApplyMoveForce(8.0f * GetRight() + 4.0f * GetUp());
			break;

		case WEAPONTYPE_UNARMED:
		case WEAPONTYPE_UNIDENTIFIED:
			ped->m_vecMoveSpeed = m_vecMoveSpeed;
			ped->m_pCollidingEntity = this;
			anim = ANIM_STD_NUM;
			break;
		}

		if (weapon != WEAPONTYPE_UNARMED) {
			ped->SetFall(1000, anim, 0);
			ped->bIsStanding = false;
			ped->m_headingRate = 0.0f;
		}
		ped->m_pMyVehicle = nil;
	}
	return ped;
}

void
CAutomobile::PopBoot()
{
	switch (Damage.GetDoorStatus(DOOR_BOOT)) {
	case DOOR_STATUS_OK:
	case DOOR_STATUS_SMASHED:
		Doors[DOOR_BOOT].m_fAngle = Doors[DOOR_BOOT].m_fMinAngle;
		CMatrix mat(RslNodeGetMatrix(m_aCarNodes[CAR_BOOT]));
		CVector pos = mat.GetPosition();
		float axes[3] = { 0.0f, 0.0f, 0.0f };
		CDoor &boot = Doors[DOOR_BOOT];
		axes[boot.GetAxis()] = boot.GetAngle();
		mat.SetRotate(axes[0], axes[1], axes[2]);
		mat.Translate(pos);
		mat.UpdateRW();
	}
}

void
CAutomobile::PopBootUsingPhysics()
{
	switch (Damage.GetDoorStatus(DOOR_BOOT)) {
	case DOOR_STATUS_OK:
	case DOOR_STATUS_SMASHED: Damage.SetDoorStatus(DOOR_BOOT, DOOR_STATUS_SWINGING);
	}
	Doors[DOOR_BOOT].m_fAngVel = -2.0f;
}

void
CAutomobile::CloseAllDoors()
{
	CVehicleModelInfo *mi = GetModelInfo();
	if (!IsDoorMissing(DOOR_FRONT_LEFT))
		OpenDoor(CAR_DOOR_LF, DOOR_FRONT_LEFT, 0.0f);
	if (mi->m_numDoors > 1) {
		if (!IsDoorMissing(DOOR_FRONT_RIGHT))
			OpenDoor(CAR_DOOR_RF, DOOR_FRONT_RIGHT, 0.0f);
		if (mi->m_numDoors > 2) {
			if (!IsDoorMissing(DOOR_REAR_LEFT))
				OpenDoor(CAR_DOOR_LR, DOOR_REAR_LEFT, 0.0f);
			if (!IsDoorMissing(DOOR_REAR_RIGHT))
				OpenDoor(CAR_DOOR_RR, DOOR_REAR_RIGHT, 0.0f);
		}
	}
}

void
CAutomobile::DoHoverSuspensionRatios()
{
	int i;

	if (GetUp().z < 0.1f)
		return;

	CColModel *colModel = GetModelInfo()->GetColModel();
	CVector upper, lower;
	for (i = 0; i < 4; i++) {
		upper = GetMatrix() * colModel->lines[i].p0;
		lower = GetMatrix() * colModel->lines[i].p1;
		float z = -100.0f;
		if (m_aSuspensionSpringRatio[i] < 1.0f)
			z = m_aWheelColPoints[i].GetPoint().z;

		float waterZ;
		if (CWaterLevel::GetWaterLevel(lower.x, lower.y, lower.z, &waterZ, false) && waterZ > z &&
			waterZ > lower.z - 1.0f) {
			if (waterZ <= lower.z)
				m_aSuspensionSpringRatio[i] = 0.99999f;
			else if (waterZ > upper.z)
				m_aSuspensionSpringRatio[i] = 0.0f;
			else
				m_aSuspensionSpringRatio[i] = (upper.z - waterZ) / (upper.z - lower.z);

			lower = upper + (lower - upper) * m_aSuspensionSpringRatio[i];
			lower.z = waterZ;
			m_aWheelColPoints[i].point = lower;
			m_aWheelColPoints[i].normal = CVector(0.0f, 0.0f, 1.0f);
			m_aWheelColPoints[i].SetSurfaceB(SURFACE_WATER);
		}
	}
}

void
CAutomobile::ProcessCarWheelPair(int32 leftWheel, int32 rightWheel, float steerAngle, CVector *contactSpeeds,
	CVector *contactPoints, float traction, float acceleration, float brake, bool bFront)
{
	tWheelState wheelState;
	bool bDriven;

	if (bFront)
		bDriven = pmod_HandlingManager->HasFrontWheelDrive(pHandling->nIdentifier);
	else
		bDriven = pmod_HandlingManager->HasRearWheelDrive(pHandling->nIdentifier);

	float suspensionBias = 2.0f * pHandling->fSuspensionBias;
	if (!bFront) {
		suspensionBias = 2.0f - suspensionBias;
		float fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward());
		if (bIsHandbrakeOn && Abs(fwdSpeed) > 0.01f)
			brake = 20000.0f;
		else if (bDriven && m_doingBurnout) {
			brake = 0.0f;
			traction = 0.0f;
			float fix = MinF(3000.0f / m_fTurnMass, 1.0f) * -0.003f;
			CVector force = m_fSteerAngle * (m_fTurnMass * fix) * GetRight();
			ApplyTurnForce(contactPoints[leftWheel], force);
		} else if (pmod_HandlingManager->HasRearWheelDrive(pHandling->nIdentifier))
			traction *= m_fTireTemperature;
	}

	if (m_aWheelTimer[leftWheel] > 0.0f || m_aWheelTimer[rightWheel] > 0.0f) {
		float s, c;
		float thrust;
		bool bSteer = false;
		if (steerAngle > -100.0f) {
			bSteer = true;
			s = Sin(steerAngle);
			c = Cos(steerAngle);
		}

		bool neutralHandling = GetStatus() != STATUS_PLAYER && GetStatus() != STATUS_PLAYER_REMOTE &&
			(pHandling->Flags & HANDLING_NEUTRALHANDLING);
		float brakeBias, tractionBias;
		if (bFront) {
			brakeBias = neutralHandling ? 1.0f : 2.0f * pHandling->fBrakeBias;
			tractionBias = neutralHandling ? 1.0f : 2.0f * pHandling->fTractionBias;
		} else {
			brakeBias = neutralHandling ? 1.0f : 2.0f - 2.0f * pHandling->fBrakeBias;
			tractionBias = neutralHandling ? 1.0f : 2.0f - 2.0f * pHandling->fTractionBias;
		}

		if (m_aWheelTimer[leftWheel] > 0.0f) {
			CVector wheelFwd, wheelRight, tmp;
			thrust = 0.0f;
			if (bDriven)
				thrust = acceleration;

			wheelFwd = GetForward();
			wheelFwd -= DotProduct(wheelFwd, m_aWheelColPoints[leftWheel].GetNormal()) *
				m_aWheelColPoints[leftWheel].GetNormal();
			wheelFwd.Normalise();
			wheelRight = CrossProduct(wheelFwd, m_aWheelColPoints[leftWheel].GetNormal());
			wheelRight.Normalise();
			if (bSteer) {
				tmp = c * wheelFwd - s * wheelRight;
				wheelRight = s * wheelFwd + c * wheelRight;
				wheelFwd = tmp;
			}

			m_aWheelColPoints[leftWheel].SetSurfaceA(SURFACE_WHEELBASE);
			float adhesion = traction * CSurfaceTable::GetAdhesiveLimit(m_aWheelColPoints[leftWheel]);
			if (IsPlayerStatus()) {
				adhesion *= CSurfaceTable::GetWetMultiplier(m_aWheelColPoints[leftWheel].GetSurfaceB());
				adhesion *= MinF((1.0f - m_aSuspensionSpringRatio[leftWheel]) * 4.0f *
						pHandling->fSuspensionForceLevel * suspensionBias,
					2.0f);
			}

			wheelState = m_aWheelState[leftWheel];
			if (Damage.GetWheelStatus(leftWheel) == WHEEL_STATUS_BURST)
				ProcessWheel(wheelFwd, wheelRight, contactSpeeds[leftWheel], contactPoints[leftWheel],
					m_nWheelsOnGround, thrust, brake * brakeBias, adhesion * Damage.m_fWheelDamageEffect * tractionBias,
					leftWheel, &m_aWheelRotation[leftWheel], &wheelState, WHEEL_STATUS_BURST);
			else
				ProcessWheel(wheelFwd, wheelRight, contactSpeeds[leftWheel], contactPoints[leftWheel],
					m_nWheelsOnGround, thrust, brake * brakeBias, adhesion * tractionBias, leftWheel,
					&m_aWheelRotation[leftWheel], &wheelState, WHEEL_STATUS_OK);

			if (bDriven && m_fGasPedal < 0.0f && wheelState == WHEEL_STATE_SPINNING)
				m_aWheelState[leftWheel] = WHEEL_STATE_NORMAL;
			else
				m_aWheelState[leftWheel] = wheelState;
		}

		if (m_aWheelTimer[rightWheel] > 0.0f) {
			CVector wheelFwd, wheelRight, tmp;
			thrust = 0.0f;
			if (bDriven)
				thrust = acceleration;

			wheelFwd = GetForward();
			wheelFwd -= DotProduct(wheelFwd, m_aWheelColPoints[rightWheel].GetNormal()) *
				m_aWheelColPoints[rightWheel].GetNormal();
			wheelFwd.Normalise();
			wheelRight = CrossProduct(wheelFwd, m_aWheelColPoints[rightWheel].GetNormal());
			wheelRight.Normalise();
			if (bSteer) {
				tmp = c * wheelFwd - s * wheelRight;
				wheelRight = s * wheelFwd + c * wheelRight;
				wheelFwd = tmp;
			}

			m_aWheelColPoints[rightWheel].SetSurfaceA(SURFACE_WHEELBASE);
			float adhesion = traction * CSurfaceTable::GetAdhesiveLimit(m_aWheelColPoints[rightWheel]);
			if (IsPlayerStatus()) {
				adhesion *= CSurfaceTable::GetWetMultiplier(m_aWheelColPoints[rightWheel].GetSurfaceB());
				adhesion *= MinF((1.0f - m_aSuspensionSpringRatio[rightWheel]) * 4.0f *
						pHandling->fSuspensionForceLevel * suspensionBias,
					2.0f);
			}

			wheelState = m_aWheelState[rightWheel];
			if (Damage.GetWheelStatus(rightWheel) == WHEEL_STATUS_BURST)
				ProcessWheel(wheelFwd, wheelRight, contactSpeeds[rightWheel], contactPoints[rightWheel],
					m_nWheelsOnGround, thrust, brake * brakeBias, adhesion * Damage.m_fWheelDamageEffect * tractionBias,
					rightWheel, &m_aWheelRotation[rightWheel], &wheelState, WHEEL_STATUS_BURST);
			else
				ProcessWheel(wheelFwd, wheelRight, contactSpeeds[rightWheel], contactPoints[rightWheel],
					m_nWheelsOnGround, thrust, brake * brakeBias, adhesion * tractionBias, rightWheel,
					&m_aWheelRotation[rightWheel], &wheelState, WHEEL_STATUS_OK);

			if (bDriven && m_fGasPedal < 0.0f && wheelState == WHEEL_STATE_SPINNING)
				m_aWheelState[rightWheel] = WHEEL_STATE_NORMAL;
			else
				m_aWheelState[rightWheel] = wheelState;
		}
	}

	// the tyres heat up while the wheels spin
	if (!bFront) {
		if (m_doingBurnout && bDriven &&
			(m_aWheelState[CARWHEEL_REAR_LEFT] == WHEEL_STATE_SPINNING ||
				m_aWheelState[CARWHEEL_REAR_RIGHT] == WHEEL_STATE_SPINNING)) {
			m_fTireTemperature += CTimer::GetTimeStep() * 0.001f;
			if (m_fTireTemperature > 3.0f)
				m_fTireTemperature = 3.0f;
		} else if (m_fTireTemperature > 1.0f)
			m_fTireTemperature = (m_fTireTemperature - 1.0f) * Pow(0.995f, CTimer::GetTimeStep()) + 1.0f;
	}

	// wheels in the air
	if (!(pHandling->Flags & HANDLING_IS_HELI)) {
		if (m_aWheelTimer[leftWheel] <= 0.0f) {
			if (bDriven && acceleration != 0.0f) {
				if (acceleration > 0.0f) {
					if (m_aWheelSpeed[leftWheel] < 1.0f)
						m_aWheelSpeed[leftWheel] -= 0.1f;
				} else {
					if (m_aWheelSpeed[leftWheel] > -1.0f)
						m_aWheelSpeed[leftWheel] += 0.05f;
				}
				m_aWheelRotation[leftWheel] += m_aWheelSpeed[leftWheel] * CTimer::GetTimeStep();
			} else {
				m_aWheelSpeed[leftWheel] *= 0.95f;
				m_aWheelRotation[leftWheel] += m_aWheelSpeed[leftWheel] * CTimer::GetTimeStep();
			}
		}
		if (m_aWheelTimer[rightWheel] <= 0.0f) {
			if (bDriven && acceleration != 0.0f) {
				if (acceleration > 0.0f) {
					if (m_aWheelSpeed[rightWheel] < 1.0f)
						m_aWheelSpeed[rightWheel] -= 0.1f;
				} else {
					if (m_aWheelSpeed[rightWheel] > -1.0f)
						m_aWheelSpeed[rightWheel] += 0.05f;
				}
				m_aWheelRotation[rightWheel] += m_aWheelSpeed[rightWheel] * CTimer::GetTimeStep();
			} else {
				m_aWheelSpeed[rightWheel] *= 0.95f;
				m_aWheelRotation[rightWheel] += m_aWheelSpeed[rightWheel] * CTimer::GetTimeStep();
			}
		}
	}
}
