// Bike.cpp: CBike. Functions in address order (0x154A88 ... 0x1623F0)
#include "tostring.h"
#include "vehicle.h"
#include "ped.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "dmaudio.h"
#include "modelindices.h"
#include "carctrl.h"
#include "handling.h"
#include "camera.h"
#include "animation.h"
#include "explosion.h"
#include "darkel.h"
#include "surface.h"
#include "timecycle.h"
#include "waterlevel.h"
#include "particleobject.h"
#include "buoyancy.h"
#include "stats.h"
#include "weather.h"
#include "pad.h"
#include "carai.h"
#include "game.h"
#include "garages.h"
#include "script.h"
#include "rubbish.h"
#include "weapon.h"
#include "particle.h"
#include "clock.h"
#include "coronas.h"
#include "pointlights.h"
#include "shadows.h"
#include "specialfx.h"
#include "skidmarks.h"

#define FAKESUSPENSION (99999.992f)

float fSubwayKillSpeed = 0.00001f; // squared; name ours
float fKnockOffForceMult = -0.6f; // names ours
float fKnockOffMinForceZ = 8.0f;
float fKnockOffMaxForceZ = 15.0f;
CVector vecTestResistance(0.9995f, 0.9f, 0.95f);
float fDAxisX = 1.0f, fDAxisXExtra = 100.0f, fInAirXRes = 0.98f, fDAxisY = 1000.0f;
float fMinWheelDirtSize = 0.02f;
float fMaxWheelDirtSize = 0.04f;
extern bool gMultiplayerSuperBrakeOnPause;
extern float gBikeWheelCheat;

inline void
GetRelativeMatrix(RslMatrix *mat, RslNode *node, RslNode *end)
{
	*mat = *RslNodeGetMatrix(node);
	node = RslNodeGetParent(node);
	while (node) {
		RslMatrixTransform(mat, RslNodeGetMatrix(node), rslCOMBINEPOSTCONCAT);
		node = RslNodeGetParent(node);
		if (node == end)
			node = nil;
	}
}

CBike::CBike(int32 id, uint8 CreatedBy) : CVehicle(CreatedBy)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(id);
	int32 handlingId = mi->m_handlingId;

	switch (id) {
	case MI_PIZZABOY:
	case MI_NOODLEBOY:
	case MI_FAGGIO: m_bikeAnimType = ASSOCGRP_BIKE_VESPA; break;
	case MI_ANGEL:
	case MI_FREEWAY:
	case MI_AVENGER: m_bikeAnimType = ASSOCGRP_BIKE_HARLEY; break;
	case MI_MANCHEZ:
	case MI_SANCHEZ: m_bikeAnimType = ASSOCGRP_BIKE_DIRT; break;
	case MI_PCJ600: m_bikeAnimType = ASSOCGRP_BIKE_STANDARD; break;
	}
	m_vehType = VEHICLE_TYPE_BIKE;

	m_fFireBlowUpTimer = 0.0f;
	m_doingBurnout = 0;
	m_bike_flag01 = false;

	SetModelIndex(id);

	pHandling = pmod_HandlingManager->GetHandlingData((uint8)handlingId);
	pBikeHandling = pmod_HandlingManager->GetBikePointer(handlingId);
	pFlyingHandling = pmod_HandlingManager->GetFlyingPointer(handlingId);

	m_bike_unused1 = 20.0f;
	m_bike_unused2 = 0;

	mi->ChooseVehicleColour(m_currentColour1, m_currentColour2);

	m_fRearForkLength = 0.0f;
	m_fFrontForkY = 0.0f;
	m_fFrontForkZ = 0.0f;
	m_fFrontForkSlope = Tan(DEGTORAD(mi->m_bikeSteerAngle));

	m_fMass = pHandling->GetMass();
	m_fTurnMass = pHandling->GetTurnMass();
	m_vecCentreOfMass = pHandling->CentreOfMass;
	m_vecCentreOfMass.z = 0.1f;
	if (pHandling->fDragMult > 0.01f)
		m_fAirResistance = pHandling->fDragMult * 0.0005f;
	else
		m_fAirResistance = pHandling->fDragMult;
	m_fElasticity = 0.05f;
	m_fBuoyancy = pHandling->fBuoyancy;

	m_fSteerAngle = 0.0f;
	m_fWheelAngle = 0.0f;
	m_fLeanLRAngle = 0.0f;
	m_fLeanLRAngle2 = 0.0f;
	m_fGasPedal = 0.0f;
	m_fBrakePedal = 0.0f;
	m_fLeanInput = 0.0f;
	m_fPedLeanAmountLR = 0.0f;
	m_fPedLeanAmountUD = 0.0f;
	m_pSetOnFireEntity = nil;
	m_fGasPedalAudio = 0.0f;
	m_bike_flag02 = false;
	bWaterTight = false;
	bIsBeingPickedUp = false;
	bIsStanding = false;
	bExtraSpeed = false;
	bIsOnFire = false;
	bWheelieCam = false;

	m_fTireTemperature = 1.0f;
	m_fBrakeDestabilization = 0.0f;
	m_fVelocityChangeForAudio = 0.0f;
	unk_634 = 0;

	for (int32 i = 0; i < 2; i++) {
		m_aWheelRotation[i] = 0.0f;
		m_aWheelSpeed[i] = 0.0f;
		m_aWheelState[i] = WHEEL_STATE_NORMAL;
		m_aWheelSkidmarkType[i] = 0;
		m_aWheelSkidmarkBloody[i] = false;
		m_aWheelSkidmarkUnk[i] = false;
		m_wheelStatus[i] = WHEEL_STATUS_OK;
	}

	for (int32 i = 0; i < 4; i++) {
		m_aGroundPhysical[i] = nil;
		m_aGroundOffset[i] = CVector(0.0f, 0.0f, 0.0f);
		m_aSuspensionSpringRatio[i] = 1.0f;
		m_aSuspensionSpringRatioPrev[i] = 1.0f;
		m_aWheelTimer[i] = 0.0f;
	}

	m_fHeightAboveRoad = 0.0f;
	m_fTraction = 1.0f;
	m_nWheelsOnGround = 0;
	m_nDriveWheelsOnGround = 0;
	m_nDriveWheelsOnGroundPrev = 0;

	CColModel *colModel = mi->GetColModel();
	if (colModel->lines == nil) {
		colModel->numLines = 4;
		colModel->lines = new CColLine[4];
	}
	//! @bug probably: this would make more sense in the if above
	colModel->lines[0].p0.z = FAKESUSPENSION;

	SetupSuspensionLines();

	AutoPilot.m_nCarMission = MISSION_NONE;
	AutoPilot.m_nTempAction = TEMPACT_NONE;
	AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	AutoPilot.m_bStayInCurrentLevel = false;

	SetStatus(STATUS_SIMPLE);
	SetUseCollisionRecords(true);

	m_nNumPassengers = 0;

	bIsVan = false;
	bIsBig = false;
	bIsBus = false;
	bLowVehicle = false;

	m_bombType = CARBOMB_NONE;
	bUnk5C0_3 = false;
	m_pBombRigger = nil;

	bPedPhysics = false;

	bLeanMatrixClean = false;
	m_leanMatrix = GetMatrix();
}

void
CBike::SetModelIndex(uint32 id)
{
	CVehicle::SetModelIndex(id);
	SetupModelNodes();
}

void
CBike::SetupModelNodes()
{
	for (int i = 0; i < NUM_BIKE_NODES; i++)
		m_aBikeNodes[i] = nil;
	CElementGroupModelInfo::FillNodeArray((RslElementGroup *)m_rslObject, m_aBikeNodes);
}

//! MAYBE: this helper and the next two are ours, whether the original had them is not known
static inline RslNode * //! MAYBE: this helper and the next two are ours, whether the original had them is not known
GetSuspensionNode(CBike *bike, CVehicleModelInfo *mi, int16 i, RslNode *node, float &suspOffset)
{
	switch (i) {
	case BIKESUSP_F1: suspOffset = 0.25f * mi->m_wheelScale; return bike->m_aBikeNodes[BIKE_WHEEL_FRONT];
	case BIKESUSP_F2: suspOffset = -0.25f * mi->m_wheelScale; return bike->m_aBikeNodes[BIKE_WHEEL_FRONT];
	case BIKESUSP_R1: suspOffset = 0.25f * mi->m_wheelScale; return bike->m_aBikeNodes[BIKE_WHEEL_REAR];
	case BIKESUSP_R2: suspOffset = -0.25f * mi->m_wheelScale; return bike->m_aBikeNodes[BIKE_WHEEL_REAR];
	}
	return node;
}

static inline RslNode *
StartRelativeMatrix(RslMatrix *mat, RslNode *node)
{
	*mat = *RslNodeGetMatrix(node);
	return RslNodeGetParent(node);
}

static inline RslNode *
TransformParent(RslMatrix *mat, RslNode *node)
{
	RslMatrixTransform(mat, RslNodeGetMatrix(node), rslCOMBINEPOSTCONCAT);
	return RslNodeGetParent(node);
}

void
CBike::SetupSuspensionLines()
{
	CVehicleModelInfo *mi = GetModelInfo();
	CColModel *colModel = mi->GetColModel();
	CVector posn;
	RslMatrix matrix;
	int16 i = 0;
	float suspOffset = 0.0f;
	RslNode *node = nil;
	RslNode *end;
	RslMatrix *mat = &matrix;
	bool initialized = colModel->lines[0].p0.z != FAKESUSPENSION;

	for (; i < 4; i++) {
		if (initialized) {
			posn = colModel->lines[i].p0;
			if (i < 2)
				posn.z = m_aWheelBasePosition[BIKEWHEEL_FRONT];
			else
				posn.z = m_aWheelBasePosition[BIKEWHEEL_REAR];
		} else {
			node = GetSuspensionNode(this, mi, i, node, suspOffset);

			end = node;
			node = StartRelativeMatrix(mat, node);
			while (node) {
				node = TransformParent(mat, node);
				if (node == end)
					node = nil;
			}
			posn = CVector(mat->pos);
			if (i == BIKESUSP_F1)
				m_aWheelBasePosition[BIKEWHEEL_FRONT] = posn.z;
			else if (i == BIKESUSP_R1) {
				m_aWheelBasePosition[BIKEWHEEL_REAR] = posn.z;

				node = m_aBikeNodes[BIKE_FORKS_REAR];
				end = node;
				node = StartRelativeMatrix(mat, node);
				while (node) {
					node = TransformParent(mat, node);
					if (node == end)
						node = nil;
				}
				float dy = posn.y - mat->pos.y;
				float dz = posn.z - mat->pos.z;
				m_fRearForkLength = Sqrt(dy * dy + dz * dz);
			}
			posn.y += suspOffset;
		}

		// uppermost wheel position
		posn.z += pHandling->fSuspensionUpperLimit;
		colModel->lines[i].p0 = posn;

		// lowermost wheel position, lowest point on tyre
		float upper = pHandling->fSuspensionUpperLimit;
		float lower = pHandling->fSuspensionLowerLimit;
		posn.z += lower - upper - mi->m_wheelScale * 0.5f;
		colModel->lines[i].p1 = posn;

		// this is length of the spring at rest
		m_aSuspensionSpringLength[i] = pHandling->fSuspensionUpperLimit - pHandling->fSuspensionLowerLimit;
		m_aSuspensionLineLength[i] = colModel->lines[i].p0.z - colModel->lines[i].p1.z;
	}

	if (!initialized) {
		node = m_aBikeNodes[BIKE_FORKS_FRONT];
		end = node;
		node = StartRelativeMatrix(mat, node);
		while (node) {
			node = TransformParent(mat, node);
			if (node == end)
				node = nil;
		}
		m_fFrontForkY = mat->pos.y;
		m_fFrontForkZ = mat->pos.z;
	}

	// Compress spring somewhat to get normal height on road
	float radius = m_aSuspensionSpringLength[0] * (1.0f - 1.0f / (4.0f * pHandling->fSuspensionForceLevel));
	m_fHeightAboveRoad = radius - colModel->lines[0].p0.z + mi->m_wheelScale * 0.5f;
	for (i = 0; i < 2; i++)
		m_aWheelPosition[i] = mi->m_wheelScale * 0.5f - m_fHeightAboveRoad;

	// adjust col model to include suspension lines
	if (colModel->boundingBox.min.z > colModel->lines[0].p1.z)
		colModel->boundingBox.min.z = colModel->lines[0].p1.z;
	float minRadius = colModel->boundingBox.min.Magnitude();
	float maxRadius = colModel->boundingBox.max.Magnitude();
	radius = MaxF(maxRadius, minRadius);
	if (colModel->boundingSphere.radius < radius)
		colModel->boundingSphere.radius = radius;
}

void
CBike::GetComponentWorldPosition(int32 component, CVector &pos)
{
	if (m_aBikeNodes[component]) {
		RslMatrix *ltm = RslNodeGetLTM(m_aBikeNodes[component]);
		RslV3 &p = ltm->pos;
		CVector v;
		v.x = p.x;
		v.y = p.y;
		v.z = p.z;
		pos = v;
	} else
		debug("BikeNode missing: %d %d\n", GetModelIndex(), component);
}

bool
CBike::IsComponentPresent(int32 component)
{
	return m_aBikeNodes[component] != nil;
}

void
CBike::SetComponentRotation(int32 component, CVector rotation)
{
	CMatrix mat(RslNodeGetMatrix(m_aBikeNodes[component]));
	CVector pos = mat.GetPosition();
	//! @bug all these set the whole matrix
	mat.SetRotateX(DEGTORAD(rotation.x));
	mat.SetRotateY(DEGTORAD(rotation.y));
	mat.SetRotateZ(DEGTORAD(rotation.z));
	mat.Translate(pos);
	mat.UpdateRW();
}

void
CBike::VehicleDamage(float damageImpulse)
{
	float impulse;
	if (damageImpulse == 0.0f)
		impulse = m_fDamageImpulse;
	else
		impulse = damageImpulse;
	float colSpeed = 800.0f * impulse / m_fMass;
	if (GetStatus() == STATUS_PLAYER)
		colSpeed *= 0.65f;
	else if (VehicleCreatedBy == MISSION_VEHICLE)
		colSpeed *= 0.4f;

	if (!bCanBeDamaged)
		return;

	if (GetStatus() == STATUS_PLAYER && CStats::GetPercentageProgress() >= 100.0f)
		impulse *= 0.5f;

	if (bIsStanding && impulse > 20.0f)
		bIsStanding = false;

	CVector2D damageDir(-m_vecDamageNormal.x, -m_vecDamageNormal.y);
	CPed *pKnockedOff = pDriver;
	bool bKnockedOff = false;

	// Inflict damage on the driver and passenger
	if (pDriver && pDriver->GetPedState() == PED_DRIVING && colSpeed > 10.0f) {
		float fwd;
		if (Abs(DotProduct(m_vecDamageNormal, GetForward())) > 0.85f) {
			//! MAYBE: a variable of its own is needed for the match
			float zero = 0.0f;
			CVector zAxis(zero, zero, 1.0f);
			fwd = MaxR(DotProduct(m_vecDamageNormal, zAxis), 0.0f);
			if (fwd < 0.85f)
				fwd = 0.0f;
			fwd = 7.0f * fwd * fwd + 0.6f;
		} else
			fwd = 0.6f;
		float up = 0.05f;

		if (CEntity::GetModelIndex() == MI_SANCHEZ || CEntity::GetModelIndex() == MI_MANCHEZ ||
			CEntity::GetModelIndex() == MI_FREEWAY || CEntity::GetModelIndex() == MI_ANGEL ||
			CEntity::GetModelIndex() == MI_AVENGER) {
			fwd *= 0.65f;
			up *= 0.75f;
		}

		float upNormal = DotProduct(m_vecDamageNormal, GetUp());
		colSpeed *= fwd * Abs(DotProduct(m_vecDamageNormal, GetForward())) +
			0.45f * Abs(DotProduct(m_vecDamageNormal, GetRight())) + up * MaxR(upNormal, 0.0f) -
			1.5f * MinF(upNormal, 0.0f);

		if (colSpeed > 75.0f) {
			int32 dir = -10;
			if (pDriver) {
				dir = pDriver->GetLocalDirection(damageDir);
				if (pDriver->m_fHealth > 0.0f)
					pDriver->InflictDamage(
						m_pDamageEntity, WEAPONTYPE_RAMMEDBYCAR, 0.05f * colSpeed, PEDPIECE_TORSO, dir);
				if (pDriver && pDriver->GetPedState() == PED_DRIVING) {
					pKnockedOff = KnockOffRider(WEAPONTYPE_RAMMEDBYCAR, dir, pDriver, false);
					bKnockedOff = true;
				}
			}
			if (pPassengers[0]) {
				if (dir == -10)
					dir = pPassengers[0]->GetLocalDirection(damageDir);
				if (pPassengers[0]->m_fHealth > 0.0f)
					pPassengers[0]->InflictDamage(
						m_pDamageEntity, WEAPONTYPE_RAMMEDBYCAR, 0.05f * colSpeed, PEDPIECE_TORSO, dir);
				if (pPassengers[0] && pPassengers[0]->GetPedState() == PED_DRIVING)
					KnockOffRider(WEAPONTYPE_RAMMEDBYCAR, dir, pPassengers[0], false);
			}
		}
	}

	if (bHitByTrain) {
		for (int32 i = 0; i < PHYSICAL_MAX_COLLISIONRECORDS; i++) {
			CPhysical *pTrain = (CPhysical *)m_aCollisionRecords[i];
			if (pTrain && pTrain->IsVehicle() && pTrain->CEntity::GetModelIndex() == MI_TRAIN) {
				CVector speed = pTrain->GetSpeed();
				bool bMoving = speed.MagnitudeSqr() > fSubwayKillSpeed;
				if (bMoving) {
					if (!bKnockedOff && pDriver)
						pKnockedOff = KnockOffRider(
							WEAPONTYPE_RAMMEDBYCAR, pDriver->GetLocalDirection(damageDir), pDriver, false);
					if (pKnockedOff) {
						pKnockedOff->NailToSubwayTracks();
						pKnockedOff = 0;
					}
					BlowUpCar(m_aCollisionRecords[i]);
					break;
				}
			}
		}
	}

	if (pKnockedOff && pKnockedOff->IsPlayer()) {
		for (int32 i = 0; i < PHYSICAL_MAX_COLLISIONRECORDS; i++) {
			CEntity *pEntity = m_aCollisionRecords[i];
			if (pEntity && pEntity->IsVehicle() && pEntity->GetModelIndex() == MI_AIRTRAIN) {
				if (!bKnockedOff && pDriver)
					KnockOffRider(WEAPONTYPE_RAMMEDBYCAR, pDriver->GetLocalDirection(damageDir), pDriver, false);
				BlowUpCar(m_aCollisionRecords[i]);
				break;
			}
		}
	}

	if (impulse > 25.0f && GetStatus() != STATUS_WRECKED) {
		impulse -= 25.0f;
		impulse *= pHandling->GetCollisionDamageMultiplier();
		if (impulse > 0.0f) {
			if (impulse > 5.0f && pDriver) {
				CVehicle *pOther = (CVehicle *)m_pDamageEntity;
				if (pOther && pOther->IsVehicle() &&
					(FindPlayerVehicle() != this || pOther->VehicleCreatedBy != MISSION_VEHICLE) && pOther->pDriver)
					pDriver->Say(SOUND_PED_CRASH_VEHICLE);
			}

			if (bCollisionProof)
				return;

			float oldHealth = m_fHealth;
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
			if (m_fHealth <= 1.0f && oldHealth > 1.0f)
				m_fHealth = 1.0f;
		}
	}

	if (m_fHealth < 250.0f) {
		// Car is on fire
		if (!bIsOnFire) {
			// Set engine on fire and remember who did this
			bIsOnFire = true;
			m_fFireBlowUpTimer = 0.0f;
			m_pSetOnFireEntity = m_pDamageEntity;
			if (m_pSetOnFireEntity)
				m_pSetOnFireEntity->RegisterReference(&m_pSetOnFireEntity);
		}
	}
}

CPed *
CBike::KnockOffRider(eWeaponType weapon, uint8 direction, CPed *ped, bool bGetBackOn)
{
	AnimationId anim = ANIM_STD_KO_FRONT;
	if (ped) {
		if (!ped->IsPlayer()) {
			if (!bGetBackOn) {
				if (ped->m_leader == nil) {
					if (pDriver == ped)
						ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, this);
					else
						ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, this);
				}
			} else {
				if (ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
					ped->m_pMyVehicle->VehicleCreatedBy != MISSION_VEHICLE &&
					FindPlayerPed()->m_carInObjective == ped->m_pMyVehicle && !CTheScripts::IsPlayerOnAMission())
					ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
				else if (ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
					ped->m_pMyVehicle->VehicleCreatedBy != MISSION_VEHICLE && !CTheScripts::IsPlayerOnAMission())
					ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
				else if (ped->m_pedStats->m_temper <= ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
					ped->m_pMyVehicle->VehicleCreatedBy != MISSION_VEHICLE && !CTheScripts::IsPlayerOnAMission()) {
					ped->SetObjective(OBJECTIVE_WANDER);
					ped->m_nPathDir = CGeneral::GetRandomNumberInRange(0, 8);
				}
			}
		}

		SetRemoveAnimFlags(ped);

		ped->SetPedState(PED_IDLE);
		CAnimManager::BlendAnimation((RslElementGroup *)ped->m_rslObject, ped->m_animGroup, ANIM_STD_IDLE, 100.0f);
		ped->m_vehDoor = CAR_DOOR_LF;
		CPed::PedSetOutCarCB(nil, ped);
		ped->SetMoveState(PEDMOVE_STILL);
		if (GetUp().z < 0.0f)
			ped->SetHeading(CGeneral::LimitRadianAngle(Atan2(-fx, fy) + PI));
		else
			ped->SetHeading(Atan2(-fx, fy));
		float massRatio = ped->m_fMass / m_fMass;

		switch (weapon) {
		case WEAPONTYPE_FALL: {
			ped->m_vecMoveSpeed = ped->m_pMyVehicle->m_vecMoveSpeed;
			float forceXY = massRatio * fKnockOffForceMult * m_fDamageImpulse;
			ped->ApplyMoveForce(forceXY * m_vecDamageNormal.x, forceXY * m_vecDamageNormal.y,
				CGeneral::GetRandomNumberInRange(3.0f, 7.0f));
			ped->m_pCollidingEntity = this;
			switch (direction) {
			case 0: anim = ANIM_STD_HIGHIMPACT_BACK; break;
			case 1: anim = ANIM_STD_SPINFORWARD_RIGHT; break;
			case 2: anim = ANIM_STD_BIKE_FALLBACK; break;
			case 3: anim = ANIM_STD_SPINFORWARD_LEFT; break;
			}
			if (m_nWheelsOnGround == 0)
				ped->bKnockedOffBike = true;
			break;
		}

		case WEAPONTYPE_RAMMEDBYCAR: {
			ped->m_vecMoveSpeed = ped->m_pMyVehicle->m_vecMoveSpeed;
			float forceXY = massRatio * fKnockOffForceMult * m_fDamageImpulse;
			float minForceZ = fKnockOffMinForceZ;
			float maxForceZ = fKnockOffMaxForceZ;
			ped->ApplyMoveForce(forceXY * m_vecDamageNormal.x, forceXY * m_vecDamageNormal.y,
				CGeneral::GetRandomNumberInRange(minForceZ, maxForceZ));
			ped->m_pCollidingEntity = this;
			switch (direction) {
			case 0: anim = ANIM_STD_HIGHIMPACT_BACK; break;
			case 1: anim = ANIM_STD_SPINFORWARD_RIGHT; break;
			case 2: anim = ANIM_STD_HIGHIMPACT_FRONT; break;
			case 3: anim = ANIM_STD_SPINFORWARD_LEFT; break;
			}
			ped->bKnockedOffBike = true;
			if (ped->IsPlayer())
				ped->Say(SOUND_PED_DAMAGE);
			break;
		}

		case WEAPONTYPE_UNARMED:
		case WEAPONTYPE_UNIDENTIFIED:
			anim = ANIM_STD_NUM;
			ped->m_vecMoveSpeed = m_vecMoveSpeed;
			ped->m_pCollidingEntity = this;
			break;

		case WEAPONTYPE_DROWNING: {
			anim = ANIM_STD_FALL;
			ped->m_vecMoveSpeed = m_vecMoveSpeed * 0.2f;
			ped->m_vecMoveSpeed.z = 0.0f;
			ped->m_pCollidingEntity = this;
			float red = (pTimeCycle->m_fCurrentAmbientRed_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalRed) * 255.0f;
			float green =
				(pTimeCycle->m_fCurrentAmbientGreen_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalGreen) * 255.0f;
			float blue =
				(pTimeCycle->m_fCurrentAmbientBlue_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalBlue) * 255.0f;
			red *= 0.5f;
			green *= 0.5f;
			blue *= 0.5f;
			uint8 r = red, g = green, b = blue, a = CGeneral::GetRandomNumberInRange(48, 96);
			RslRGBA color = { r, g, b, a };
			DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_SPLASH, 0.0f);
			CVector splashPos = ped->GetPosition() + 2.2f * ped->m_vecMoveSpeed;
			float waterZ = 0.0f;
			if (CWaterLevel::GetWaterLevel(splashPos.x, splashPos.y, splashPos.z, &waterZ, false))
				splashPos.z = waterZ;
			CParticleObject::AddObject(
				POBJECT_PED_WATER_SPLASH, splashPos, CVector(0.0f, 0.0f, 0.1f), 0.0f, 200, color, true);
			break;
		}

		default:
			switch (direction) {
			case 0:
				ped->SetMoveSpeed(0.0f, 0.0f, 0.1f);
				anim = ANIM_STD_BIKE_FALLBACK;
				if (m_vecMoveSpeed.MagnitudeSqr() < SQR(0.3f))
					ped->ApplyMoveForce(-6.0f * GetForward() + 5.0f * GetUp());
				ped->m_pCollidingEntity = this;
				break;
			case 1:
			case 2:
				if (m_vecMoveSpeed.MagnitudeSqr() > SQR(0.3f)) {
					anim = ANIM_STD_HIGHIMPACT_LEFT;
					ped->m_vecMoveSpeed = 0.3f * m_vecMoveSpeed;
					ped->ApplyMoveForce(6.0f * GetRight() + 5.0f * GetUp());
				} else {
					anim = ANIM_STD_SPINFORWARD_LEFT;
					ped->m_vecMoveSpeed = m_vecMoveSpeed;
					ped->ApplyMoveForce(8.0f * GetRight() + 4.0f * GetUp());
				}
				break;
			case 3:
				if (m_vecMoveSpeed.MagnitudeSqr() > SQR(0.3f)) {
					anim = ANIM_STD_HIGHIMPACT_RIGHT;
					ped->m_vecMoveSpeed = 0.3f * m_vecMoveSpeed;
					ped->ApplyMoveForce(-6.0f * GetRight() + 5.0f * GetUp());
				} else {
					anim = ANIM_STD_SPINFORWARD_RIGHT;
					ped->m_vecMoveSpeed = m_vecMoveSpeed;
					ped->ApplyMoveForce(-8.0f * GetRight() + 4.0f * GetUp());
				}
				break;
			}
			break;
		}

		if (weapon == WEAPONTYPE_DROWNING) {
			ped->bIsStanding = false;
			ped->bWasStanding = false;
			ped->bIsInTheAir = true;
			ped->bIsInWater = true;
			ped->bTouchingWater = true;
			CAnimManager::BlendAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_FALL, 4.0f);
		} else if (weapon != WEAPONTYPE_UNARMED) {
			if (ped->m_fHealth > 0.0f)
				ped->SetFall(1000, anim, 0);
			else
				ped->SetDie(anim);
			ped->bIsStanding = false;
		}

		CEntity *ent = CWorld::TestSphereAgainstWorld(
			ped->GetPosition() + 0.5f * CVector(0.0f, 0.0f, 1.0f), 0.4f, nil, true, false, false, false, false, false);
		if (ent == nil)
			ent = CWorld::TestSphereAgainstWorld(ped->GetPosition() + 0.8f * CVector(0.0f, 0.0f, 1.0f), 0.4f, nil, true,
				false, false, false, false, false);
		if (ent == nil)
			ent = CWorld::TestSphereAgainstWorld(
				ped->GetPosition() + CTimer::GetTimeStep() * ped->m_vecMoveSpeed + 0.5f * CVector(0.0f, 0.0f, 1.0f),
				0.4f, nil, true, false, false, false, false, false);
		if (ent == nil)
			ent = CWorld::TestSphereAgainstWorld(
				ped->GetPosition() + CTimer::GetTimeStep() * ped->m_vecMoveSpeed + 0.8f * CVector(0.0f, 0.0f, 1.0f),
				0.4f, nil, true, false, false, false, false, false);
		if (ent) {
			CColPoint point;
			CVector pos = ped->GetPosition();
			ent = nil;
			if (CWorld::ProcessVerticalLine(
					pos, pos.z - 2.0f, point, ent, true, false, false, false, false, false, nil)) {
				if (ped->m_pMyVehicle)
					ped->PositionPedOutOfCollision();
				else {
					ped->m_pMyVehicle = this;
					ped->PositionPedOutOfCollision();
					ped->m_pMyVehicle = nil;
				}
			} else {
				float x = GetPosition().x;
				float y = GetPosition().y;
				float z = GetPosition().z - 2.0f;
				ped->px = x;
				ped->py = y;
				ped->pz = z;
			}
			ped->m_pCollidingEntity = ped->m_pMyVehicle;
			ped->bKnockedOffBike = true;
			ped->bHeadStuckInCollision = true;
		} else if (CWorld::TestSphereAgainstWorld(ped->GetPosition() + CVector(0.0f, 0.0f, 1.3f), 0.6f, nil, true,
					   false, false, false, false, false) == nil)
			ped->SetPosition(ped->GetPosition() + CVector(0.0f, 0.0f, 0.5f));
		ped->m_pMyVehicle = nil;
	}
	return ped;
}

void
CBike::SetRemoveAnimFlags(CPed *ped)
{
	if (ped->IsPed()) {
		CAnimBlendAssociation *assoc;
		for (assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)ped->m_rslObject, ASSOC_DRIVING);
			assoc; assoc = RslAnimBlendGetNextAssociation(assoc, ASSOC_DRIVING))
			assoc->flags |= ASSOC_DELETEFADEDOUT;
	}
}

void
CBike::ReduceHornCounter()
{
	if (m_nCarHornTimer != 0)
		m_nCarHornTimer--;
}

void
CBike::ProcessBuoyancy()
{
	CVector point, impulse;

	if (mod_Buoyancy.ProcessBuoyancy(this, m_fBuoyancy, &point, &impulse)) {
		bTouchingWater = true;
		ApplyMoveForce(impulse);
		ApplyTurnForce(impulse, point);

		float timeStep = MaxR(CTimer::GetTimeStep(), 0.5f);
		CVector prevSpeed = m_vecMoveSpeed; // not used
		float impulseRatio = impulse.z / (GRAVITY * m_fMass * timeStep);
		float waterResistance = Pow(1.0f - 0.05f * impulseRatio, CTimer::GetTimeStep());
		m_vecMoveSpeed *= waterResistance;
		m_vecTurnSpeed *= waterResistance;

		if (impulseRatio > 0.8f ||
			impulseRatio > 0.4f &&
				(m_aSuspensionSpringRatio[0] == 1.0f || m_aSuspensionSpringRatio[1] == 1.0f ||
					m_aSuspensionSpringRatio[2] == 1.0f || m_aSuspensionSpringRatio[3] == 1.0f)) {
			bIsInWater = true;
			bIsDrowning = true;
			if (m_vecMoveSpeed.z < -0.1f)
				m_vecMoveSpeed.z = -0.1f;

			if (pDriver) {
				pDriver->bTouchingWater = true;
				if (pDriver->IsPlayer() || !bWaterTight) {
					if (m_aSuspensionSpringRatio[0] < 1.0f || m_aSuspensionSpringRatio[1] < 1.0f ||
						m_aSuspensionSpringRatio[2] < 1.0f || m_aSuspensionSpringRatio[3] < 1.0f)
						pDriver->InflictDamage(0, WEAPONTYPE_DROWNING, CTimer::GetTimeStep(), PEDPIECE_TORSO, 0);
					else
						KnockOffRider(WEAPONTYPE_DROWNING, 0, pDriver, false);
				}
			} else if (unk_634 == 0) {
				unk_634 = 1;
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WATER_FALL, 0.0f);
			}
			for (int32 i = 0; i < m_nNumMaxPassengers; i++)
				if (pPassengers[i]) {
					pPassengers[i]->bTouchingWater = true;
					if (pPassengers[i]->IsPlayer() || !bWaterTight) {
						if (m_aSuspensionSpringRatio[0] < 1.0f || m_aSuspensionSpringRatio[1] < 1.0f ||
							m_aSuspensionSpringRatio[2] < 1.0f || m_aSuspensionSpringRatio[3] < 1.0f)
							pPassengers[i]->InflictDamage(
								0, WEAPONTYPE_DROWNING, CTimer::GetTimeStep(), PEDPIECE_TORSO, 0);
						else
							KnockOffRider(WEAPONTYPE_DROWNING, 0, pPassengers[i], false);
					}
				}
		} else {
			bIsInWater = false;
			bIsDrowning = false;
		}
	} else {
		bIsInWater = false;
		bIsDrowning = false;
		bTouchingWater = false;
		unk_634 = 0;
	}
}

void
CBike::ProcessControl()
{
	bool skipPhysics;
	bool strongGrip1 = false; // never set
	bool bBalancedByRider = false;
	bool bStuckInSand = false;
	float acceleration = 0.0f;
	float brake = 0.0f;
	CColModel *colModel = GetColModel();
	float wheelScale = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_wheelScale;
	bWarnedPeds = false;
	bLeanMatrixClean = false;
	m_doingBurnout = 0;
	bExtraSpeed = false;
	bRestingOnPhysical = false;

	if (unk_2A3 >= 0 && --unk_2A4 == 0)
		unk_2A3 = -1;

	ProcessCarAlarm();

	// Arm the bomb that goes off when somebody gets on
	if (pDriver) {
		if (m_bombType == CARBOMB_ONIGNITIONACTIVE && !bUnk5C0_3) {
			m_nBombTimer = 1000;
			m_pBlowUpEntity = m_pBombRigger;
			if (m_pBlowUpEntity)
				m_pBlowUpEntity->RegisterReference(&m_pBlowUpEntity);
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_BOMB_TICK, 1.0f);
		}
		bUnk5C0_3 = true;
	} else
		bUnk5C0_3 = false;

	CRubbish::StirUp(this);

	UpdateElementGroupAlpha();

	AutoPilot.m_bSlowedDownBecauseOfCars = false;
	AutoPilot.m_bSlowedDownBecauseOfPeds = false;

	switch (GetStatus()) {
	case STATUS_PLAYER:
		bBalancedByRider = true;
		bIsBeingPickedUp = false;
		if (FindPlayerPed()->m_nPedState != PED_EXIT_CAR && FindPlayerPed()->m_nPedState != PED_DRAG_FROM_CAR) {
			ProcessControlInputs(0);

			float force = 0.0f;
			if (m_fLeanInput < 0.0f) {
				m_vecCentreOfMass.y = pHandling->CentreOfMass.y + m_fLeanInput * pBikeHandling->fLeanBakCOM;
				if (m_fBrakePedal == 0.0f && !bIsHandbrakeOn || m_nWheelsOnGround == 0) {
					if (GetModelIndex() == MI_SANCHEZ)
						force = (0.7f * m_fGasPedal + 0.3f) * m_fLeanInput * m_fTurnMass *
							pBikeHandling->fLeanBackForce * MinF(m_vecMoveSpeed.Magnitude(), 0.1f);
					else
						force = (0.5f * m_fGasPedal + 0.5f) * m_fLeanInput * m_fTurnMass *
							pBikeHandling->fLeanBackForce * MinF(m_vecMoveSpeed.Magnitude(), 0.1f);
					ApplyTurnForce(-force * CTimer::GetTimeStep() * GetUp(), m_vecCentreOfMass + GetForward());
				}
			} else {
				m_vecCentreOfMass.y = pHandling->CentreOfMass.y + m_fLeanInput * pBikeHandling->fLeanFwdCOM;
				if (m_fBrakePedal < 0.0f || m_nWheelsOnGround == 0) {
					force = m_fLeanInput * m_fTurnMass * pBikeHandling->fLeanFwdForce *
						MinF(m_vecMoveSpeed.Magnitude(), 0.1f);
					ApplyTurnForce(-force * CTimer::GetTimeStep() * GetUp(), m_vecCentreOfMass + GetForward());
				}
			}

			PruneReferences();

			if (GetStatus() == STATUS_PLAYER && CRecordDataForChase::Status != RECORDSTATE_1 && m_fGasPedal >= 0.0f)
				DoDriveByShootings();

			if (m_aSuspensionSpringRatio[0] < 1.0f &&
					CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[0].surfaceB.type) == ADHESIVE_SAND ||
				m_aSuspensionSpringRatio[1] < 1.0f &&
					CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[1].surfaceB.type) == ADHESIVE_SAND ||
				m_aSuspensionSpringRatio[2] < 1.0f &&
					CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[2].surfaceB.type) == ADHESIVE_SAND ||
				m_aSuspensionSpringRatio[3] < 1.0f &&
					CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[3].surfaceB.type) == ADHESIVE_SAND) {
				CVector parallelSpeed = m_vecMoveSpeed - DotProduct(m_vecMoveSpeed, GetUp()) * GetUp();
				if (m_fGasPedal > 0.3f) {
					if (parallelSpeed.MagnitudeSqr() < SQR(0.3f))
						bStuckInSand = true;
					parallelSpeed -= DotProduct(parallelSpeed, GetForward()) * GetForward();
				}
				ApplyMoveForce(-0.02f * m_fMass * CTimer::GetTimeStep() * parallelSpeed);
			}
		}
		break;

	case STATUS_PLAYER_PLAYBACKFROMBUFFER: bBalancedByRider = true; break;

	case STATUS_SIMPLE:
		CCarAI::UpdateCarAI(this);
		CPhysical::ProcessControl();
		CCarCtrl::UpdateCarOnRails(this);

		m_nWheelsOnGround = 2;
		m_nDriveWheelsOnGroundPrev = m_nDriveWheelsOnGround;
		m_nDriveWheelsOnGround = 2;

		pHandling->Transmission.CalculateGearForSimpleCar(AutoPilot.m_fMaxTrafficSpeed / 50.0f, m_nCurrentGear);

		{
			float wheelRot = ProcessWheelRotation(WHEEL_STATE_NORMAL, GetForward(), m_vecMoveSpeed, 0.5f * wheelScale);
			m_aWheelRotation[BIKEWHEEL_FRONT] += wheelRot;
			m_aWheelRotation[BIKEWHEEL_REAR] += wheelRot;
		}

		PlayHornIfNecessary();
		ReduceHornCounter();
		bVehicleColProcessed = false;
		bAudioChangingGear = false;
		bWheelieCam = false;
		// that's all we do for simple vehicles
		return;

	case STATUS_PHYSICS:
		CCarAI::UpdateCarAI(this);
		CCarCtrl::SteerAICarWithPhysics(this);
		PlayHornIfNecessary();

		bBalancedByRider = true;
		bWheelieCam = false;

		if (bIsBeingCarJacked) {
			m_fGasPedal = 0.0f;
			m_fBrakePedal = 1.0f;
			SetHandbrake(true);
		} else
			bIsBeingPickedUp = false;
		break;

	case STATUS_ABANDONED:
		m_fBrakePedal = 0.0f;
		if (m_vecMoveSpeed.MagnitudeSqr() < 0.01f || bIsStanding)
			SetHandbrake(true);
		else
			SetHandbrake(false);

		m_fGasPedal = 0.0f;
		m_nCarHornTimer = 0;

		if ((pDriver || pPassengers[0] || bIsBeingCarJacked || unk_259 >= 0) && !bIsStanding)
			bBalancedByRider = true;
		else
			bBalancedByRider = false;
		m_fPedLeanAmountLR = 0.0f;
		m_fPedLeanAmountUD = 0.0f;
		bWheelieCam = false;

		if (bIsBeingCarJacked) {
			m_fGasPedal = 0.0f;
			m_fBrakePedal = 1.0f;
			SetHandbrake(true);
		}
		break;

	case STATUS_PLAYER_DISABLED:
		if (m_vecMoveSpeed.MagnitudeSqr() < 0.01f) {
			m_fBrakePedal = 1.0f;
			SetHandbrake(true);
		} else {
			m_fBrakePedal = 0.0f;
			SetHandbrake(false);
		}

		m_fSteerAngle = 0.0f;
		m_fGasPedal = 0.0f;
		m_nCarHornTimer = 0;

		bBalancedByRider = true;
		bWheelieCam = false;
		break;

	case STATUS_WRECKED:
		m_fBrakePedal = 0.05f;
		SetHandbrake(true);

		m_fSteerAngle = 0.0f;
		m_fGasPedal = 0.0f;
		m_nCarHornTimer = 0;

		bBalancedByRider = false;
		bWheelieCam = false;
		m_fPedLeanAmountLR = 0.0f;
		m_fPedLeanAmountUD = 0.0f;
		CWeapon::RemovePlayersRemoteDetonatorForThisVehicle(m_pBombRigger);
		m_pBombRigger = nil;
		break;
	}

	if (bIsStanding)
		if (Abs(GetRight().z) > 0.35f || Abs(GetForward().z) > 0.5f)
			bIsStanding = false;

	if (bBalancedByRider || bIsBeingPickedUp || bIsStanding) {
		float fDx = fDAxisX;
		CVector res = vecTestResistance;
		CVector localTurnSpeed = Multiply3x3(m_vecTurnSpeed, GetMatrix());

		if (GetStatus() == STATUS_PLAYER) {
			if (m_aWheelTimer[BIKESUSP_F1] == 0.0f && m_aWheelTimer[BIKESUSP_F2] == 0.0f) {
				fDx = fDAxisXExtra;
				if (!(m_aWheelTimer[BIKESUSP_R1] == 0.0f && m_aWheelTimer[BIKESUSP_R2] == 0.0f) &&
					GetForward().z > 0.0f)
					res.x -= MinF(0.25f * Abs(pBikeHandling->fWheelieAng - GetForward().z), 0.07f);
				else
					res.x = fInAirXRes;
			} else if (m_aWheelTimer[BIKESUSP_R1] == 0.0f && m_aWheelTimer[BIKESUSP_R2] == 0.0f) {
				fDx = fDAxisXExtra;
				if (GetForward().z < 0.0f)
					res.x *= Min(0.1f, 0.3f * Abs(pBikeHandling->fStoppieAng - GetForward().z)) + 0.9f;
			}
		}

		res.x *= 1.0f / (fDx * localTurnSpeed.x * localTurnSpeed.x + 1.0f);
		res.y *= 1.0f / (fDAxisY * localTurnSpeed.y * localTurnSpeed.y + 1.0f);
		res.x = Pow(res.x, CTimer::GetTimeStep());
		res.y = Pow(res.y, CTimer::GetTimeStep());
		float turnX = localTurnSpeed.x * res.x - localTurnSpeed.x;
		float turnY = localTurnSpeed.y * res.y - localTurnSpeed.y;

		res = -GetUp() * turnY * m_fTurnMass;
		CVector point = GetRight() + Multiply3x3(GetMatrix(), m_vecCentreOfMass);
		ApplyTurnForce(res, point);

		res = GetUp() * turnX * m_fTurnMass;
		point = GetForward() + Multiply3x3(GetMatrix(), m_vecCentreOfMass);
		ApplyTurnForce(res, point);

		if (GetStatus() != STATUS_PLAYER)
			m_vecCentreOfMass = pHandling->CentreOfMass;
	} else {
		m_vecCentreOfMass.x = pHandling->CentreOfMass.x;
		m_vecCentreOfMass.y = pHandling->CentreOfMass.y;
		m_vecCentreOfMass.z = pBikeHandling->fNoPlayerCOMz;
	}

	// Skip physics if object is found to have been static recently
	skipPhysics = false;
	if (!bIsStuck && (GetStatus() == STATUS_ABANDONED || GetStatus() == STATUS_WRECKED) && !bIsBeingPickedUp) {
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
				m_fDistanceTravelled < distanceLimit ||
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
	}

	// Postpone
	for (int32 i = 0; i < 4; i++)
		if (m_aGroundPhysical[i]) {
			bRestingOnPhysical = true;
			if (CWorld::bForceProcessControl && m_aGroundPhysical[i]->bIsInSafePosition) {
				SetWasPostponed(true);
				return;
			}
		}

	if (bRestingOnPhysical) {
		skipPhysics = false;
		m_nStaticFrames = 0;
	}

	VehicleDamage(0.0f);

	// Bikes inside this interior never move
	CVector pos = GetPosition();
	if (CGame::currArea != 0) {
		float minX = 1156.725f - 10.0f, maxX = 1156.725f + 10.0f;
		float minY = -249.062f - 25.0f, maxY = -249.062f + 25.0f;
		float minZ = 17.307f - 10.0f, maxZ = 17.307f + 10.0f;
		if (pos.x >= minX && pos.x <= maxX && pos.y >= minY && pos.y <= maxY && pos.z >= minZ && pos.z <= maxZ)
			skipPhysics = true;
	}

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
		//! @bug probably: this is missing
		//		m_fTireTemperature = 1.0f;

		if (bIsStanding && m_fWheelAngle < DEGTORAD(20.0f))
			m_fWheelAngle += DEGTORAD(1.0f) * CTimer::GetTimeStep();
		if (bIsStanding) {
			float f = Pow(0.97f, CTimer::GetTimeStep());
			m_fLeanLRAngle2 =
				f * m_fLeanLRAngle2 - (1.0f - f) * (Asin(MaxF(MinF(GetRight().z, 1.0f), -1.0f)) + DEGTORAD(15.0f));
			m_fLeanLRAngle = m_fLeanLRAngle2;
		}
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

		if (!(bBalancedByRider || bIsBeingPickedUp || bIsStanding)) {
			if (GetRight().z < 0.0f) {
				if (m_fSteerAngle > -DEGTORAD(25.0f))
					m_fSteerAngle -= DEGTORAD(0.5f) * CTimer::GetTimeStep();
			} else {
				if (m_fSteerAngle < DEGTORAD(25.0f))
					m_fSteerAngle += DEGTORAD(0.5f) * CTimer::GetTimeStep();
			}
		}

		// Lean forward speed up
		float savedAirResistance = m_fAirResistance;
		if (GetStatus() == STATUS_PLAYER && pDriver) {
			CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetAssociation(pDriver->GetClump(), ANIM_BIKE_LEANF);
			if (assoc && assoc->blendAmount > 0.5f && assoc->currentTime > 0.06f && assoc->currentTime < 0.14f) {
				m_fAirResistance *= 0.6f;
				if (m_fGasPedal > 0.5f && DotProduct(m_vecMoveSpeed, GetForward()) > 0.25f) {
					ApplyMoveForce(0.2f * m_fMass * GRAVITY * CTimer::GetTimeStep() * GetForward());
					bExtraSpeed = true;
				}
			}
		}

		CPhysical::ProcessControl();
		m_fAirResistance = savedAirResistance;

		ProcessBuoyancy();

		// Rescale spring ratios, i.e. subtract wheel radius
		for (int32 i = 0; i < 4; i++) {
			// wheel radius in relation to suspension line
			float wheelRadius = 1.0f - m_aSuspensionSpringLength[i] / m_aSuspensionLineLength[i];
			// rescale such that 0.0 is fully compressed and 1.0 is fully extended
			m_aSuspensionSpringRatio[i] = (m_aSuspensionSpringRatio[i] - wheelRadius) / (1.0f - wheelRadius);
		}

		CVector springDirections[4]; // normalized, in model space
		CVector contactSpeeds[4]; // speed at contact points
		float springImpulse[4];
		CVector contactPoints[4]; // relative to model
		memset(springImpulse, 0, sizeof(springImpulse));

		uint8 rnd = 0;
		float speed = Abs(DotProduct(m_vecMoveSpeed, GetForward()));

		for (uint16 i = 0; i < 4; i++) {
			// Set spring under certain circumstances
			if (m_wheelStatus[i / 2] == WHEEL_STATUS_MISSING)
				m_aSuspensionSpringRatio[i] = 1.0f;
			else if (m_wheelStatus[i / 2] == WHEEL_STATUS_BURST) {
				// wheel more bumpy the faster we are
				if (i == BIKESUSP_F1 || i == BIKESUSP_R1)
					if (CGeneral::GetRandomNumberInRange(0, (uint16)(40 * speed) + 98) < 100)
						rnd = true;
					else
						rnd = false;
				if (rnd) {
					m_aSuspensionSpringRatio[i] += 0.3f * (m_aSuspensionLineLength[i] - m_aSuspensionSpringLength[i]) /
						m_aSuspensionSpringLength[i];
					if (m_aSuspensionSpringRatio[i] > 1.0f)
						m_aSuspensionSpringRatio[i] = 1.0f;
				}
			}

			// get points and directions if spring is compressed
			if (m_aSuspensionSpringRatio[i] < 1.0f) {
				contactPoints[i] = m_aWheelColPoints[i].point - GetPosition();
				CColLine &line = colModel->lines[i];
				springDirections[i] = Multiply3x3(GetMatrix(), colModel->lines[i].p1 - colModel->lines[i].p0);
				springDirections[i].Normalise();
			}
		}

		m_aWheelSkidmarkType[0] = m_aWheelSkidmarkType[1] = SKIDMARK_NORMAL;
		m_aWheelSkidmarkUnk[0] = m_aWheelSkidmarkUnk[1] = false;

		// Make springs push up vehicle
		for (int32 i = 0; i < 4; i++) {
			if (m_aSuspensionSpringRatio[i] < 1.0f) {
				float bias = pHandling->fSuspensionBias;
				if (i == BIKESUSP_R1 || i == BIKESUSP_R2)
					bias = 1.0f - bias;

				if (m_aWheelColPoints[i].normal.z > 0.35f)
					ApplySpringCollisionAlt(pHandling->fSuspensionForceLevel, springDirections[i], contactPoints[i],
						m_aSuspensionSpringRatio[i], bias, m_aWheelColPoints[i].normal, springImpulse[i]);
				else
					ApplySpringCollision(pHandling->fSuspensionForceLevel, springDirections[i], contactPoints[i],
						m_aSuspensionSpringRatio[i], bias, springImpulse[i]);

				switch (m_aWheelColPoints[i].GetSurfaceB()) {
				case SURFACE_SAND:
				case SURFACE_SAND_BEACH:
					if (i < 2) {
						m_aWheelSkidmarkType[0] = SKIDMARK_SANDY;
						m_aWheelSkidmarkUnk[0] = true;
					} else {
						m_aWheelSkidmarkType[1] = SKIDMARK_SANDY;
						m_aWheelSkidmarkUnk[1] = true;
					}
					break;
				case SURFACE_GRASS:
				case SURFACE_MUD_DRY:
					if (i < 2)
						m_aWheelSkidmarkType[0] = SKIDMARK_MUDDY;
					else
						m_aWheelSkidmarkType[1] = SKIDMARK_MUDDY;
					break;
				}
			} else {
				contactPoints[i] = Multiply3x3(GetMatrix(), colModel->lines[i].p1);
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
		}

		CVector normal;
		if (m_aSuspensionSpringRatio[0] < 1.0f || m_aSuspensionSpringRatio[1] < 1.0f) {
			if (m_aSuspensionSpringRatio[0] < 1.0f)
				normal = m_aWheelColPoints[0].GetNormal();
			else
				normal = m_aWheelColPoints[1].GetNormal();
			if (normal.z > 0.35f)
				springDirections[0] = -normal;
			if (m_aSuspensionSpringRatio[1] < 1.0f)
				normal = m_aWheelColPoints[1].GetNormal();
			else
				normal = m_aWheelColPoints[0].GetNormal();
			if (normal.z > 0.35f)
				springDirections[1] = -normal;
		}
		if (m_aSuspensionSpringRatio[2] < 1.0f || m_aSuspensionSpringRatio[3] < 1.0f) {
			if (m_aSuspensionSpringRatio[2] < 1.0f)
				normal = m_aWheelColPoints[2].GetNormal();
			else
				normal = m_aWheelColPoints[3].GetNormal();
			if (normal.z > 0.35f)
				springDirections[2] = -normal;
			if (m_aSuspensionSpringRatio[3] < 1.0f)
				normal = m_aWheelColPoints[3].GetNormal();
			else
				normal = m_aWheelColPoints[2].GetNormal();
			if (normal.z > 0.35f)
				springDirections[3] = -normal;
		}

		//! GUESS: the game has code here that never runs. Vice City has some as well, for speeds below 0.01f; what it
		//! does is a guess, its size is right
		if (strongGrip1)
			for (int32 i = 0; i < 4; i++) {
				contactSpeeds[i] = GetSpeed(contactPoints[i]);
				if (GetSpeed(contactPoints[i]).Magnitude() < 0.01f)
					contactSpeeds[i] = CVector(0.0f, 0.0f, 0.0f);
			}

		// dampen springs
		for (uint16 i = 0; i < 4; i++)
			if (m_aSuspensionSpringRatio[i] < 1.0f)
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
		uint8 gripCheat = CVehicle::bCheat3 ? 1 : 0;
		acceleration = pHandling->Transmission.CalculateDriveAcceleration(
			m_fGasPedal, m_nCurrentGear, m_fChangeGearTime, fwdSpeed, nil, nil, m_nDriveWheelsOnGround, gripCheat);
		acceleration /= m_fForceMultiplier;

		brake = m_fBrakePedal * pHandling->fBrakeDeceleration * CTimer::GetTimeStep();
		bool neutralHandling = GetStatus() != STATUS_PLAYER && GetStatus() != STATUS_PLAYER_REMOTE &&
			(pHandling->Flags & HANDLING_NEUTRALHANDLING);
		float brakeBiasFront = neutralHandling ? 1.0f : 2.0f * pHandling->fBrakeBias;
		float brakeBiasRear = neutralHandling ? 1.0f : 2.0f * (1.0f - pHandling->fBrakeBias);
		float tractionBiasFront = neutralHandling ? 1.0f : 2.0f * pHandling->fTractionBias;
		float tractionBiasRear = neutralHandling ? 1.0f : 2.0f - tractionBiasFront;

		// Count how many wheels are touching the ground

		m_nWheelsOnGround = 0;
		m_nDriveWheelsOnGroundPrev = m_nDriveWheelsOnGround;
		m_nDriveWheelsOnGround = 0;

		if (Abs(acceleration) > 0.0f)
			unk_26C += Abs(acceleration);
		else
			unk_26C = 0.0f;

		for (int32 i = 0; i < 4; i++) {
			if (m_aSuspensionSpringRatio[i] < 1.0f)
				m_aWheelTimer[i] = 4.0f;
			else
				m_aWheelTimer[i] = MaxF(0.0f, m_aWheelTimer[i] - CTimer::GetTimeStep());

			if (m_aWheelTimer[i] > 0.0f) {
				m_nWheelsOnGround++;
				if (i == BIKESUSP_R1 || i == BIKESUSP_R2)
					m_nDriveWheelsOnGround = 1;
				if (m_nWheelsOnGround == 1)
					m_vecAvgSurfaceNormal = m_aWheelColPoints[i].normal;
				else
					m_vecAvgSurfaceNormal += m_aWheelColPoints[i].normal;
			}
		}

		if (m_nWheelsOnGround != 0) {
			m_vecAvgSurfaceNormal = 1.0f / m_nWheelsOnGround * m_vecAvgSurfaceNormal;
			if (DotProduct(m_vecAvgSurfaceNormal, GetUp()) < -0.5f)
				m_vecAvgSurfaceNormal *= -1.0f;
		} else
			m_vecAvgSurfaceNormal = CVector(0.0f, 0.0f, 1.0f);

		// Find contact points for wheel processing
		CVector wheelContact[2];
		CVector contactSpeed;
		int32 frontLine;
		if (m_aSuspensionSpringRatio[BIKESUSP_F1] < m_aSuspensionSpringRatio[BIKESUSP_F2])
			frontLine = BIKESUSP_F1;
		else
			frontLine = BIKESUSP_F2;
		wheelContact[BIKEWHEEL_FRONT].x = 0.0f;
		wheelContact[BIKEWHEEL_FRONT].y = colModel->lines[BIKESUSP_F1].p0.y;
		wheelContact[BIKEWHEEL_FRONT].z = colModel->lines[BIKESUSP_F1].p0.z -
			m_aSuspensionSpringRatio[frontLine] * m_aSuspensionSpringLength[BIKESUSP_F1] - 0.5f * wheelScale;
		wheelContact[BIKEWHEEL_FRONT] = Multiply3x3(GetMatrix(), wheelContact[BIKEWHEEL_FRONT]);

		int32 rearLine;
		if (m_aSuspensionSpringRatio[BIKESUSP_R1] < m_aSuspensionSpringRatio[BIKESUSP_R2])
			rearLine = BIKESUSP_R1;
		else
			rearLine = BIKESUSP_R2;
		wheelContact[BIKEWHEEL_REAR].x = 0.0f;
		wheelContact[BIKEWHEEL_REAR].y = colModel->lines[BIKESUSP_R2].p0.y;
		wheelContact[BIKEWHEEL_REAR].z = colModel->lines[BIKESUSP_R1].p0.z -
			m_aSuspensionSpringRatio[rearLine] * m_aSuspensionSpringLength[BIKESUSP_R1] - 0.5f * wheelScale;
		wheelContact[BIKEWHEEL_REAR] = Multiply3x3(GetMatrix(), wheelContact[BIKEWHEEL_REAR]);

		float baseTraction = 0.0004f * 10.0f * pHandling->GetTractionMultiplier();
		float traction = m_fTraction * baseTraction * 0.25f;

		// Turn wheel
		if (GetStatus() != STATUS_PLAYER && !bIsBeingPickedUp && bIsStanding) {
			if (m_fWheelAngle < DEGTORAD(20.0f))
				m_fWheelAngle += DEGTORAD(1.5f) * CTimer::GetTimeStep();
		} else if (Abs(m_vecMoveSpeed.x) < 0.01f && Abs(m_vecMoveSpeed.y) < 0.01f && m_fSteerAngle == 0.0f) {
			m_fWheelAngle *= Pow(0.96f, CTimer::GetTimeStep());
		} else {
			float f, limit;
			if (fwdSpeed > 0.01f && (m_aWheelTimer[BIKESUSP_F1] > 0.0f || m_aWheelTimer[BIKESUSP_F2] > 0.0f) &&
				GetStatus() == STATUS_PLAYER) {
				CColPoint point;
				point.surfaceA.type = SURFACE_WHEELBASE;
				point.surfaceB.type = SURFACE_TARMAC;
				float adhesion = CSurfaceTable::GetAdhesiveLimit(point);
				float wheelTraction = traction * 4.0f;
				float steer = pBikeHandling->fSpeedSteer * wheelTraction * adhesion;
				if (CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[rearLine].GetSurfaceB()) == ADHESIVE_LOOSE ||
					CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[rearLine].GetSurfaceB()) == ADHESIVE_SAND)
					steer *= pBikeHandling->fSlipSteer;
				f = MinF(steer / SQR(fwdSpeed), 1.0f);
				f = Asin(f) / DEGTORAD(pHandling->fSteeringLock);
				limit = f;
				if (m_fSteerAngle < 0.0f && m_fLeanLRAngle < 0.0f || m_fSteerAngle > 0.0f && m_fLeanLRAngle > 0.0f)
					f = 2.0f * limit;
				f = Min(1.0f, f);
			} else {
				f = 1.0f;
			}
			if (GetStatus() != STATUS_PLAYER)
				f = 1.0f;
			m_fWheelAngle = m_fSteerAngle * f;
		}

		static float fThrust;
		static tWheelState WheelState[4];
		CVector initialMoveSpeed = m_vecMoveSpeed;
		bool rearWheelsFirst = !!(pHandling->Flags & HANDLING_REARWHEEL_1ST);

		// Process front wheel - first try

		if (!rearWheelsFirst) {
			if (m_aWheelTimer[BIKESUSP_F1] > 0.0f || m_aWheelTimer[BIKESUSP_F2] > 0.0f) {
				// Wheel on ground
				eBikeWheelSpecial spec;
				if (m_aWheelTimer[BIKESUSP_R1] <= 0.0f && m_aWheelTimer[BIKESUSP_R2] <= 0.0f)
					spec = BIKE_WHEELSPEC_2;
				else
					spec = BIKE_WHEELSPEC_0;
				CVector wheelFwd, wheelRight;
				float s = Sin(m_fWheelAngle), c = Cos(m_fWheelAngle);
				wheelFwd = Multiply3x3(GetMatrix(), CVector(-s, c, 0.0f));
				wheelFwd -= DotProduct(wheelFwd, m_aWheelColPoints[frontLine].GetNormal()) *
					m_aWheelColPoints[frontLine].GetNormal();
				wheelFwd.Normalise();
				wheelRight = CrossProduct(wheelFwd, m_aWheelColPoints[frontLine].GetNormal());
				wheelRight.Normalise();

				fThrust = 0.0f;
				m_aWheelColPoints[frontLine].SetSurfaceA(SURFACE_WHEELBASE);
				float adhesion = traction * CSurfaceTable::GetAdhesiveLimit(m_aWheelColPoints[frontLine]);
				float adhesionDestab = 1.0f;
				if (m_fBrakeDestabilization > 0.0f)
					switch (CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[frontLine].GetSurfaceB())) {
					case ADHESIVE_ROAD: adhesionDestab = 0.7f; break;
					case ADHESIVE_HARD:
					case ADHESIVE_LOOSE: adhesionDestab = 0.9f; break;
					}
				if (IsPlayerStatus())
					adhesion *= CSurfaceTable::GetWetMultiplier(m_aWheelColPoints[frontLine].GetSurfaceB());
				if (m_wheelStatus[BIKEWHEEL_FRONT] == WHEEL_STATUS_BURST)
					adhesion *= 0.6f;
				WheelState[BIKEWHEEL_FRONT] = m_aWheelState[BIKEWHEEL_FRONT];
				contactSpeed = GetSpeed(wheelContact[BIKEWHEEL_FRONT]);
				ProcessBikeWheel(wheelFwd, wheelRight, contactSpeed, wheelContact[BIKEWHEEL_FRONT], 2, fThrust,
					brake * brakeBiasFront, adhesion * tractionBiasFront, adhesionDestab, BIKEWHEEL_FRONT,
					&m_aWheelSpeed[BIKEWHEEL_FRONT], &WheelState[BIKEWHEEL_FRONT], spec,
					m_wheelStatus[BIKEWHEEL_FRONT]);
				if (bStuckInSand &&
					(WheelState[BIKEWHEEL_FRONT] == WHEEL_STATE_SPINNING ||
						WheelState[BIKEWHEEL_FRONT] == WHEEL_STATE_SKIDDING))
					WheelState[BIKEWHEEL_FRONT] = WHEEL_STATE_NORMAL;
			} else {
				// Wheel in the air
				m_aWheelSpeed[BIKEWHEEL_FRONT] *= 0.95f;
				m_aWheelRotation[BIKEWHEEL_FRONT] += m_aWheelSpeed[BIKEWHEEL_FRONT];
			}
		}

		// Process rear wheel

		if (m_aWheelTimer[BIKESUSP_R1] > 0.0f || m_aWheelTimer[BIKESUSP_R2] > 0.0f) {
			// Wheel on ground
			eBikeWheelSpecial spec = BIKE_WHEELSPEC_1;
			float rearTraction = traction;
			float rearBrake = brake;

			CVector wheelFwd = GetForward();
			CVector wheelRight = GetRight();
			wheelFwd -=
				DotProduct(wheelFwd, m_aWheelColPoints[rearLine].GetNormal()) * m_aWheelColPoints[rearLine].GetNormal();
			wheelFwd.Normalise();
			wheelRight = CrossProduct(wheelFwd, m_aWheelColPoints[rearLine].GetNormal());
			wheelRight.Normalise();

			if (bIsHandbrakeOn) {
				rearBrake = 20000.0f;
				m_fTireTemperature = 1.0f;
			} else if (m_doingBurnout) {
				rearBrake = 0.0f;
				rearTraction = 0.0f;
				//! @bug this clamp makes no sense and the arguments seem swapped too
				ApplyTurnForce(contactPoints[BIKESUSP_R1], m_fSteerAngle * m_fTurnMass * -0.003f * GetRight());
			} else if (m_fTireTemperature < 1.0f && m_fGasPedal > 0.75f) {
				rearTraction *= m_fTireTemperature;
				ApplyTurnForce(contactPoints[BIKESUSP_R1],
					(1.0f - m_fTireTemperature) * m_fSteerAngle * m_fTurnMass * -0.003f * GetRight());
			}

			if (fThrust > 0.0f && brake > 0.0f)
				brake = 0.0f; // only affects next front wheel. is this intended?
			fThrust = acceleration;
			m_aWheelColPoints[rearLine].SetSurfaceA(SURFACE_WHEELBASE);
			float adhesion = rearTraction * CSurfaceTable::GetAdhesiveLimit(m_aWheelColPoints[rearLine]);
			float adhesionDestab = 1.0f;
			if (m_fBrakeDestabilization > 0.0f)
				switch (CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[rearLine].GetSurfaceB())) {
				case ADHESIVE_ROAD: adhesionDestab = 0.7f; break;
				case ADHESIVE_HARD:
				case ADHESIVE_LOOSE: adhesionDestab = 0.9f; break;
				}
			if (IsPlayerStatus())
				adhesion *= CSurfaceTable::GetWetMultiplier(m_aWheelColPoints[rearLine].GetSurfaceB());
			if (m_wheelStatus[BIKEWHEEL_REAR] == WHEEL_STATUS_BURST)
				adhesion *= 0.6f;
			WheelState[BIKEWHEEL_REAR] = m_aWheelState[BIKEWHEEL_REAR];
			contactSpeed = GetSpeed(wheelContact[BIKEWHEEL_REAR]);
			ProcessBikeWheel(wheelFwd, wheelRight, contactSpeed, wheelContact[BIKEWHEEL_REAR], 2, fThrust,
				rearBrake * brakeBiasRear, adhesion * tractionBiasRear, adhesionDestab, BIKEWHEEL_REAR,
				&m_aWheelSpeed[BIKEWHEEL_REAR], &WheelState[BIKEWHEEL_REAR], spec, m_wheelStatus[BIKEWHEEL_REAR]);
			if (bStuckInSand &&
				(WheelState[BIKEWHEEL_REAR] == WHEEL_STATE_SPINNING ||
					WheelState[BIKEWHEEL_REAR] == WHEEL_STATE_SKIDDING))
				WheelState[BIKEWHEEL_REAR] = WHEEL_STATE_NORMAL;
		} else {
			// Wheel in the air
			if (bIsHandbrakeOn)
				m_aWheelSpeed[BIKEWHEEL_REAR] = 0.0f;
			else if (acceleration != 0.0f) {
				if (acceleration > 0.0f) {
					if (m_aWheelSpeed[BIKEWHEEL_REAR] < 2.0f)
						m_aWheelSpeed[BIKEWHEEL_REAR] -= 0.2f;
				} else {
					if (m_aWheelSpeed[BIKEWHEEL_REAR] > -2.0f)
						m_aWheelSpeed[BIKEWHEEL_REAR] += 0.1f;
				}
			}
			m_aWheelRotation[BIKEWHEEL_REAR] += m_aWheelSpeed[BIKEWHEEL_REAR];
		}

		if (m_doingBurnout && m_aWheelState[BIKEWHEEL_REAR] == WHEEL_STATE_SPINNING) {
			m_fTireTemperature -= 0.002f * CTimer::GetTimeStep();
			if (m_fTireTemperature < 0.0f)
				m_fTireTemperature = 0.0f;
		} else if (m_fTireTemperature < 1.0f)
			m_fTireTemperature += 0.005f * CTimer::GetTimeStep();

		// Process front wheel - second try

		if (rearWheelsFirst) {
			if (m_aWheelTimer[BIKESUSP_F1] > 0.0f || m_aWheelTimer[BIKESUSP_F2] > 0.0f) {
				// Wheel on ground
				eBikeWheelSpecial spec;
				if (m_aWheelTimer[BIKESUSP_R1] <= 0.0f && m_aWheelTimer[BIKESUSP_R2] <= 0.0f)
					spec = BIKE_WHEELSPEC_2;
				else
					spec = BIKE_WHEELSPEC_0;
				CVector wheelFwd, wheelRight;
				float s = Sin(m_fWheelAngle), c = Cos(m_fWheelAngle);
				wheelFwd = Multiply3x3(GetMatrix(), CVector(-s, c, 0.0f));
				wheelFwd -= DotProduct(wheelFwd, m_aWheelColPoints[frontLine].GetNormal()) *
					m_aWheelColPoints[frontLine].GetNormal();
				wheelFwd.Normalise();
				wheelRight = CrossProduct(wheelFwd, m_aWheelColPoints[frontLine].GetNormal());
				wheelRight.Normalise();

				fThrust = 0.0f;
				m_aWheelColPoints[frontLine].SetSurfaceA(SURFACE_WHEELBASE);
				float adhesion = traction * CSurfaceTable::GetAdhesiveLimit(m_aWheelColPoints[frontLine]);
				float adhesionDestab = 1.0f;
				if (m_fBrakeDestabilization > 0.0f)
					switch (CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[frontLine].GetSurfaceB())) {
					case ADHESIVE_ROAD: adhesionDestab = 0.7f; break;
					case ADHESIVE_HARD:
					case ADHESIVE_LOOSE: adhesionDestab = 0.9f; break;
					}
				if (IsPlayerStatus())
					adhesion *= CSurfaceTable::GetWetMultiplier(m_aWheelColPoints[frontLine].GetSurfaceB());
				if (m_wheelStatus[BIKEWHEEL_FRONT] == WHEEL_STATUS_BURST)
					adhesion *= 0.6f;
				WheelState[BIKEWHEEL_FRONT] = m_aWheelState[BIKEWHEEL_FRONT];
				contactSpeed = GetSpeed(wheelContact[BIKEWHEEL_FRONT]);
				ProcessBikeWheel(wheelFwd, wheelRight, contactSpeed, wheelContact[BIKEWHEEL_FRONT], 2, fThrust,
					brake * brakeBiasFront, adhesion * tractionBiasFront, adhesionDestab, BIKEWHEEL_FRONT,
					&m_aWheelSpeed[BIKEWHEEL_FRONT], &WheelState[BIKEWHEEL_FRONT], spec,
					m_wheelStatus[BIKEWHEEL_FRONT]);
				if (bStuckInSand &&
					(WheelState[BIKEWHEEL_FRONT] == WHEEL_STATE_SPINNING ||
						WheelState[BIKEWHEEL_FRONT] == WHEEL_STATE_SKIDDING))
					WheelState[BIKEWHEEL_FRONT] = WHEEL_STATE_NORMAL;
			} else {
				// Wheel in the air
				m_aWheelSpeed[BIKEWHEEL_FRONT] *= 0.95f;
				m_aWheelRotation[BIKEWHEEL_FRONT] += m_aWheelSpeed[BIKEWHEEL_FRONT];
			}
		}

		// Process leaning
		float f;
		float idleAngle = 0.0f;
		CAnimBlendAssociation *assoc = nil;
		if (pDriver)
			assoc = RslAnimBlendElementGroupGetAssociation(pDriver->GetClump(), ANIM_BIKE_READY);
		if (assoc)
			idleAngle = DEGTORAD(10.0f) * assoc->blendAmount;
		if (bBalancedByRider || bIsBeingPickedUp) {
			m_vecAvgSurfaceRight = CrossProduct(GetForward(), m_vecAvgSurfaceNormal);
			float lean = 0.0f;
			m_vecAvgSurfaceRight.Normalise();
			if (m_nWheelsOnGround == 0)
				lean = -(m_fSteerAngle / DEGTORAD(pHandling->fSteeringLock)) * 0.5f * GRAVITY * CTimer::GetTimeStep();
			else {
				initialMoveSpeed = m_vecMoveSpeed - initialMoveSpeed;
				lean = DotProduct(initialMoveSpeed, m_vecAvgSurfaceRight);
			}
			lean /= GRAVITY * MaxF(CTimer::GetTimeStep(), 0.5f);
			if (m_wheelStatus[BIKEWHEEL_FRONT] == WHEEL_STATUS_BURST) {
				if (lean > 0.6f * pBikeHandling->fMaxLean)
					lean = 0.6f * pBikeHandling->fMaxLean;
				else if (lean < 0.6f * -pBikeHandling->fMaxLean)
					lean = 0.6f * -pBikeHandling->fMaxLean;
			} else {
				if (lean > pBikeHandling->fMaxLean)
					lean = pBikeHandling->fMaxLean;
				else if (lean < -pBikeHandling->fMaxLean)
					lean = -pBikeHandling->fMaxLean;
			}
			f = Pow(pBikeHandling->fDesLean, CTimer::GetTimeStep());
			m_fLeanLRAngle2 = f * m_fLeanLRAngle2 + (1.0f - f) * (Asin(lean) - idleAngle);
		} else {
			if (bIsStanding) {
				f = Pow(0.97f, CTimer::GetTimeStep());
				m_fLeanLRAngle2 = f * m_fLeanLRAngle2 - (1.0f - f) * (Asin(GetRight().z) + DEGTORAD(15.0f) + idleAngle);
			} else {
				f = Pow(0.95f, CTimer::GetTimeStep());
				m_fLeanLRAngle2 = f * m_fLeanLRAngle2;
			}
		}
		m_fLeanLRAngle = m_fLeanLRAngle2;

		// Destabilize steering when braking
		if ((m_aSuspensionSpringRatio[BIKESUSP_F1] < 1.0f || m_aSuspensionSpringRatio[BIKESUSP_F2] < 1.0f) &&
			m_fBrakePedal - m_fGasPedal > 0.9f && fwdSpeed > 0.02f && !bIsHandbrakeOn) {
			m_fBrakeDestabilization += CGeneral::GetRandomNumberInRange(0.5f, 1.0f) * 0.2f * CTimer::GetTimeStep();
			if (m_aSuspensionSpringRatio[BIKESUSP_R1] < 1.0f || m_aSuspensionSpringRatio[BIKESUSP_R2] < 1.0f) {
				//! @bug this clamp makes no sense and the arguments seem swapped too
				ApplyTurnForce(contactPoints[BIKESUSP_R1],
					MinF(MaxF(fwdSpeed, 0.5f), 0.2f) * Sin(m_fBrakeDestabilization) * m_fTurnMass * 0.03f * GetRight());
			} else {
				//! @bug this clamp makes no sense and the arguments seem swapped too
				ApplyTurnForce(contactPoints[BIKESUSP_R1],
					MinF(MaxF(fwdSpeed, 0.5f), 0.2f) * Sin(m_fBrakeDestabilization) * m_fTurnMass * 0.007f *
						GetRight());
			}
		} else
			m_fBrakeDestabilization = 0.0f;

		// Update wheel positions from suspension
		float wheelPos = colModel->lines[frontLine].p0.z;
		if (m_aSuspensionSpringRatio[frontLine] > 0.0f)
			wheelPos -= m_aSuspensionSpringRatio[frontLine] * m_aSuspensionSpringLength[frontLine];
		m_aWheelPosition[BIKEWHEEL_FRONT] += (wheelPos - m_aWheelPosition[BIKEWHEEL_FRONT]) * 0.75f;

		wheelPos = colModel->lines[rearLine].p0.z;
		if (m_aSuspensionSpringRatio[rearLine] > 0.0f)
			wheelPos -= m_aSuspensionSpringRatio[rearLine] * m_aSuspensionSpringLength[rearLine];
		m_aWheelPosition[BIKEWHEEL_REAR] += (wheelPos - m_aWheelPosition[BIKEWHEEL_REAR]) * 0.75f;

		for (int32 i = 0; i < 2; i++)
			m_aWheelState[i] = WheelState[i];
		// never spin when moving backwards
		if (m_fGasPedal < 0.0f && m_aWheelState[BIKEWHEEL_REAR] == WHEEL_STATE_SPINNING)
			m_aWheelState[BIKEWHEEL_REAR] = WHEEL_STATE_NORMAL;

		// Process horn

		if (GetStatus() == STATUS_PLAYER) {
			if (Pads[0].GetHorn())
				m_nCarHornTimer = 1;
			else
				m_nCarHornTimer = 0;
		} else
			ReduceHornCounter();
	}

	if (m_fHealth < 250.0f && GetStatus() != STATUS_WRECKED) {
		// Car is on fire

		CVector damagePos, fireDir;

		// move fire forward if in first person
		if (this == FindPlayerVehicle() && TheCamera.GetLookingForwardFirstPerson()) {
			damagePos = CVector(0.0f, 1.2f, -0.4f);
			fireDir.x = 0.0f;
			fireDir.y = 0.0f;
			fireDir.z = CGeneral::GetRandomNumberInRange(2.25f * 0.005f, 2.25f * 0.04f);
		} else {
			damagePos = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_positions[CAR_POS_BACKSEAT];
			damagePos.z -= 0.3f;
			fireDir = CGeneral::GetRandomNumberInRange(2.25f * 0.009f, 2.25f * 0.04f) * GetRight();
			fireDir -= CGeneral::GetRandomNumberInRange(2.25f * 0.009f, 2.25f * 0.08f) * GetForward();
			fireDir.z = CGeneral::GetRandomNumberInRange(0.00225f, 0.018f);
		}

		damagePos = GetMatrix() * damagePos;
		CParticle::AddParticle(PARTICLE_CARFLAME, damagePos, fireDir, nil, 0.9f);

		CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, damagePos, CVector(0.0f, 0.0f, 0.0f), nil, 0.5f);

		damagePos.x += CGeneral::GetRandomNumberInRange(-0.5625f, 0.5625f);
		damagePos.y += CGeneral::GetRandomNumberInRange(-0.5625f, 0.5625f);
		damagePos.z += CGeneral::GetRandomNumberInRange(0.5625f, 2.25f);
		CParticle::AddParticle(PARTICLE_CARFLAME_SMOKE, damagePos, CVector(0.0f, 0.0f, 0.0f));

		// Blow up car after 5 seconds
		m_fFireBlowUpTimer += CTimer::GetTimeStepInMilliseconds();
		if (m_fFireBlowUpTimer > 5000.0f)
			BlowUpCar(m_pSetOnFireEntity);
	} else
		m_fFireBlowUpTimer = 0.0f;

	ProcessDelayedExplosion();

	// Find out how much to shake the pad depending on suspension and ground surface

	float suspShake = 0.0f;
	float surfShake = 0.0f;
	float speedsq = m_vecMoveSpeed.MagnitudeSqr();
	for (int32 i = 0; i < 4; i++) {
		float suspChange = m_aSuspensionSpringRatioPrev[i] - m_aSuspensionSpringRatio[i];
		if (suspChange > 0.3f && (i == BIKESUSP_F1 || i == BIKESUSP_R1) && speedsq > SQR(0.2f)) {
			if (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PHYSICS) {
				if (m_wheelStatus[i PC_ONLY(/ 2)] == WHEEL_STATUS_BURST) // i counts the springs, two for each wheel
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_JUMP_2, 0.5f * suspChange);
				else
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_JUMP, 0.5f * suspChange);
				if (suspChange > suspShake)
					suspShake = suspChange;
			}
		}

		if (this == FindPlayerVehicle()) {
			if (m_aWheelColPoints[i].GetSurfaceB() == SURFACE_GRAVEL ||
				m_aWheelColPoints[i].GetSurfaceB() == SURFACE_WATER ||
				m_aWheelColPoints[i].GetSurfaceB() == SURFACE_HEDGE) {
				if (surfShake < 0.2f)
					surfShake = 0.3f;
			} else if (m_aWheelColPoints[i].surfaceB.type == SURFACE_MUD_DRY ||
				m_aWheelColPoints[i].surfaceB.type == SURFACE_SAND ||
				m_aWheelColPoints[i].surfaceB.type == SURFACE_SAND_BEACH) {
				if (surfShake < 0.1f)
					surfShake = 0.2f;
			} else if (m_aWheelColPoints[i].surfaceB.type == SURFACE_GRASS) {
				if (surfShake < 0.05f)
					surfShake = 0.1f;
			}

			//! @bug this only observes one of the wheels
			if (AbsRef(suspChange) > 0.05f)
				TheCamera.m_bVehicleSuspenHigh = true;
			else
				TheCamera.m_bVehicleSuspenHigh = false;
		}

		m_aSuspensionSpringRatioPrev[i] = m_aSuspensionSpringRatio[i];
		m_aSuspensionSpringRatio[i] = 1.0f;
	}

	// Shake pad

	float speed = 0.0f;
	if (suspShake > 0.0f || surfShake > 0.0f)
		if (GetStatus() == STATUS_PLAYER) {
			speed = m_vecMoveSpeed.MagnitudeSqr();
			if (speed > sq(0.1f)) {
				speed = Sqrt(speed);
				if (suspShake > 0.0f) {
					uint8 freq = MinF(200.0f * suspShake * speed * 2000.0f / m_fMass + 100.0f, 250.0f);
					uint16 time = 20000.0f * CTimer::GetTimeStep() / freq;
					CPad::GetPad(0)->StartShake(time, freq);
				} else {
					uint8 freq = MinF(200.0f * surfShake * speed * 2000.0f / m_fMass + 40.0f, 150.0f);
					uint16 time = 5000.0f * CTimer::GetTimeStep() / freq;
					CPad::GetPad(0)->StartShake(time, freq);
				}
			}
		}

	bVehicleColProcessed = false;
	bAudioChangingGear = false;

	if (!bWarnedPeds)
		CCarCtrl::ScanForPedDanger(this);

	if (bInfiniteMass) {
		m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
		m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
		m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
	} else if (!skipPhysics && (acceleration == 0.0f && brake == 0.0f || GetStatus() == STATUS_WRECKED)) {
		if (Abs(m_vecMoveSpeed.x) < 0.005f && Abs(m_vecMoveSpeed.y) < 0.005f && Abs(m_vecMoveSpeed.z) < 0.005f) {
			m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			m_vecTurnSpeed.z = 0.0f;
		}
	}

	// Balance bike
	if (bBalancedByRider || bIsBeingPickedUp || bIsStanding) {
		float onSideness = DotProduct(GetRight(), m_vecAvgSurfaceNormal);
		if (onSideness > 1.0f)
			onSideness = 1.0f;
		else if (onSideness < -1.0f)
			onSideness = -1.0f;
		CVector worldCOM = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
		// Keep bike upright
		if (bBalancedByRider) {
			ApplyTurnForce(-0.1f * onSideness * m_fTurnMass * GetUp(), worldCOM + GetRight());
			bIsStanding = false;
		} else
			ApplyTurnForce(-0.15f * onSideness * m_fTurnMass * GetUp(), worldCOM + GetRight());

		// Wheelie/Stoppie stabilization
		if (GetStatus() == STATUS_PLAYER) {
			float stab = 0.0f;
			if (m_aWheelTimer[BIKESUSP_F1] == 0.0f && m_aWheelTimer[BIKESUSP_F2] == 0.0f && GetForward().z > 0.0f &&
				!(m_aWheelTimer[BIKESUSP_R1] == 0.0f && m_aWheelTimer[BIKESUSP_R2] == 0.0f)) {
				// Wheelie
				stab = pBikeHandling->fWheelieAng - GetForward().z;
				if (stab > 0.15f)
					// below stab angle
					stab = MaxF(0.3f - stab, 0.0f);
				else if (stab < -0.08f)
					// above stab angle
					stab = MinF(-0.14f - stab, 0.0f);
				stab *= pBikeHandling->fWheelieStabMult * MinF(m_vecMoveSpeed.Magnitude(), 0.1f);
				ApplyTurnForce(0.5f * CTimer::GetTimeStep() * stab * m_fTurnMass * GetUp(), worldCOM + GetForward());
				ApplyTurnForce(0.5f * CTimer::GetTimeStep() * m_fWheelAngle * pBikeHandling->fWheelieSteer *
						m_fTurnMass * GetRight(),
					worldCOM + GetForward());
			} else if (m_aWheelTimer[BIKESUSP_R1] == 0.0f && m_aWheelTimer[BIKESUSP_R2] == 0.0f &&
				GetForward().z < 0.0f && !(m_aWheelTimer[BIKESUSP_F1] == 0.0f && m_aWheelTimer[BIKESUSP_F2] == 0.0f)) {
				// Stoppie
				stab = pBikeHandling->fStoppieAng - GetForward().z;
				if (stab > 0.15f)
					// below stab angle
					stab = MaxF(0.3f - stab, 0.0f);
				else if (stab < -0.15f)
					// above stab angle
					stab = MinF(-0.3f - stab, 0.0f);
				float speed = m_vecMoveSpeed.Magnitude();
				stab *= pBikeHandling->fStoppieStabMult * MinF(speed, 0.1f);
				ApplyTurnForce(0.5f * CTimer::GetTimeStep() * stab * m_fTurnMass * GetUp(), worldCOM + GetForward());
				ApplyTurnForce(0.5f * MinF(5.0f * speed, 1.0f) * CTimer::GetTimeStep() * m_fWheelAngle *
						pBikeHandling->fWheelieSteer * m_fTurnMass * GetRight(),
					worldCOM + GetForward());
			}
		}
	}
}

void
CBike::Teleport(CVector pos)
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
CBike::ResetSuspension()
{
	int i;
	for (i = 0; i < 2; i++) {
		m_aWheelRotation[i] = 0.0f;
		m_aWheelState[i] = WHEEL_STATE_NORMAL;
	}
	for (i = 0; i < 4; i++) {
		m_aSuspensionSpringRatio[i] = 1.0f;
		m_aWheelTimer[i] = 0.0f;
	}
}

void
CBike::AddDamagedVehicleParticles()
{
	if (this == FindPlayerVehicle() && TheCamera.GetLookingForwardFirstPerson())
		return;
	if (this != FindPlayerVehicle() && (CTimer::GetFrameCounter() + m_randomSeed) & 1)
		return;
	if (m_fHealth < 650.0f) {
		CVector direction = 0.5f * m_vecMoveSpeed;
		CVector damagePos =
			((CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex()))->GetFrontSeatPosn();

		damagePos.z -= 0.4f;
		damagePos = GetMatrix() * damagePos;

		CalculateLeanMatrix();

		if (m_fHealth < 250.0f) {
			// fire, done in ProcessControl
		} else if (m_fHealth < 320.0f) {
			direction = direction * 0.2f;
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, damagePos, direction + 0.02f * m_leanMatrix.GetRight());
		} else if (m_fHealth < 390.0f) {
			if (((CTimer::GetFrameCounter() + m_randomSeed) & 3) == 0 ||
				((CTimer::GetFrameCounter() + m_randomSeed) & 3) == 2)
				CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos, direction + 0.05f * m_leanMatrix.GetRight());
			direction = direction * 0.3f;
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE, damagePos, direction + 0.04f * m_leanMatrix.GetRight());
		} else if (m_fHealth < 460.0f) {
			if (((CTimer::GetFrameCounter() + m_randomSeed) & 3) == 0 ||
				((CTimer::GetFrameCounter() + m_randomSeed) & 3) == 2)
				CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos + 0.06f * m_leanMatrix.GetRight(), direction);
		} else {
			int32 seed = m_randomSeed;
			int32 rnd = (CTimer::GetFrameCounter() + seed) & 0xFF;
			if (rnd < 10 || rnd < 70 && rnd > 25 || rnd < 160 && rnd > 100 || rnd < 200 && rnd > 175 || rnd > 235)
				return;
			direction.z += 0.05f;
			if (TheCamera.GetLookDirection() != LOOKING_FORWARD) {
				CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos, direction + 0.08f * m_leanMatrix.GetRight(),
					nil, 0.1f, 0, 0, 0, 1000);
			} else if (((CTimer::GetFrameCounter() + m_randomSeed) & 1) == 0) {
				direction = 0.8f * m_vecMoveSpeed;
				CParticle::AddParticle(PARTICLE_ENGINE_STEAM, damagePos, direction + 0.07f * m_leanMatrix.GetRight(),
					nil, 0.1f, 0, 0, 0, 1000);
			}
		}
	}
}

int32
CBike::AddWheelDirtAndWater(CColPoint &colpoint, uint32 belowEffectSpeed)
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
			float minSize = fMinWheelDirtSize;
			float maxSize = fMaxWheelDirtSize;
			float size = CGeneral::GetRandomNumberInRange(minSize, maxSize);
			dir.z = CGeneral::GetRandomNumberInRange(0.03f, 0.04f);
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
			float minSize = fMinWheelDirtSize;
			float maxSize = fMaxWheelDirtSize;
			float size = CGeneral::GetRandomNumberInRange(minSize, maxSize);
			dir.z = CGeneral::GetRandomNumberInRange(0.03f, 0.04f);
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
			float minSize = fMinWheelDirtSize;
			float size = CGeneral::GetRandomNumberInRange(minSize, minSize);
			dir.z = CGeneral::GetRandomNumberInRange(0.03f, 0.04f);
			CParticle::AddParticle(PARTICLE_WHEEL_DIRT, pos, dir, 0, size, colour);
		}
		return 0;
	}
	case SURFACE_SAND:
	case SURFACE_SAND_BEACH: {
		if (CTimer::GetFrameCounter() & 2)
			return 0;
		CVector pos = colpoint.point;
		CVector dir;
		dir.x = 0.75f * m_vecMoveSpeed.x;
		dir.y = 0.75f * m_vecMoveSpeed.y;
		RslRGBA colour = { 170, 165, 140, 255 };
		for (int32 i = 0; i < 1; i++) {
			float size = 0.8f * m_vecMoveSpeed.Magnitude();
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
			CVector sprayPos = pos;
			sprayPos.z += 0.25f;
			CVector dir(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(0.005f, 0.04f));
			CParticle::AddParticle(
				PARTICLE_WATERSPRAY, sprayPos, dir, 0, CGeneral::GetRandomNumberInRange(0.1f, 0.5f), colour);
			return 0;
		}
		return 1;
	}
}

void
CBike::PreRender()
{
	CVector sirenPos1, sirenPos2, sirenPos; // used in CAutomobile::PreRender only

	CVehicle::PreRender();

	// Wheel particles

	if (m_aWheelState[BIKEWHEEL_REAR] != WHEEL_STATE_NORMAL &&
		m_aWheelColPoints[BIKESUSP_R2].GetSurfaceB() != SURFACE_WATER) {
		if (m_aWheelTimer[BIKESUSP_R2] > 0.0f) {
			static float smokeSize = 0.2f;
			const CVector &boxMin = GetColModel()->boundingBox.min;
			float lean = Sin(m_fLeanLRAngle) * 0.8f;
			float leanOffset = boxMin.z * lean;
			CVector groundPos = m_aWheelColPoints[BIKESUSP_R2].GetPoint();
			if (m_aSuspensionSpringRatioPrev[BIKESUSP_R1] < 1.0f)
				groundPos = (groundPos + m_aWheelColPoints[BIKESUSP_R1].GetPoint()) / 2.0f;
			groundPos += leanOffset * GetRight();
			CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, groundPos + CVector(0.0f, 0.0f, 0.25f),
				CVector(0.0f, 0.0f, 0.0f), nil, smokeSize);

			CSkidmarks::RegisterOne((uintptr)this, groundPos, GetForward().x, GetForward().y,
				(eSkidmarkType)m_aWheelSkidmarkType[BIKEWHEEL_REAR], &m_aWheelSkidmarkBloody[BIKEWHEEL_REAR]);

			if (m_aWheelState[BIKEWHEEL_REAR] == WHEEL_STATE_SPINNING &&
				(CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[BIKESUSP_R2].GetSurfaceB()) == ADHESIVE_HARD ||
					CSurfaceTable::GetAdhesionGroup(m_aWheelColPoints[BIKESUSP_R2].GetSurfaceB()) == ADHESIVE_ROAD)) {
				CParticle::AddParticle(
					PARTICLE_BURNINGRUBBER_SMOKE, groundPos + CVector(0.0f, 0.0f, 0.25f), CVector(0.0f, 0.0f, 0.0f));
				CParticle::AddParticle(
					PARTICLE_BURNINGRUBBER_SMOKE, groundPos + CVector(0.0f, 0.0f, 0.25f), CVector(0.0f, 0.0f, 0.05f));
			}
		}
	} else if (m_aWheelSkidmarkBloody[BIKEWHEEL_REAR] || m_aWheelSkidmarkUnk[BIKEWHEEL_REAR]) {
		const CVector &boxMin = GetColModel()->boundingBox.min;
		float lean = Sin(m_fLeanLRAngle) * 0.8f;
		float leanOffset = boxMin.z * lean;
		CVector groundPos = m_aWheelColPoints[BIKESUSP_R2].point + leanOffset * GetRight();

		CSkidmarks::RegisterOne((uintptr)this, groundPos, GetForward().x, GetForward().y,
			(eSkidmarkType)m_aWheelSkidmarkType[BIKEWHEEL_REAR], &m_aWheelSkidmarkBloody[BIKEWHEEL_REAR]);
	}

	// Process lights

	// Turn lights on/off
	bool shouldLightsBeOn = CClock::GetHours() > 20 ||
		CClock::GetHours() > 19 && CClock::GetMinutes() > (m_randomSeed & 0x3F) || CClock::GetHours() < 7 ||
		CClock::GetHours() < 8 && CClock::GetMinutes() < (m_randomSeed & 0x3F) ||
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
	if (bEngineOn && bLightsOn && m_bGarageTurnedLightsOff == 0 || alarmOn || alarmOff) {
		CVector pos, lookVector, headLight, tailLight, headLightPos, tailLightPos;
		float intensity, size;

		CalculateLeanMatrix();
		lookVector = GetPosition() - TheCamera.GetPosition();
		float camDist = lookVector.Magnitude();
		if (!(camDist == 0.0f))
			lookVector *= 1.0f / camDist;
		else
			lookVector = CVector(1.0f, 0.0f, 0.0f);

		// 1.0 if directly behind the bike, -1.0 if in front
		float behindness = DotProduct(lookVector, GetForward());
		float angle = Abs(Acos(Abs(behindness)));

		// Headlight

		headLightPos =
			((CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex()))->m_positions[CAR_POS_HEADLIGHTS];
		CMatrix mat;
		if (CEntity::GetModelIndex() == MI_KURUMA) { // 152, a scooter with a light on the handlebars in Vice City
			mat.SetUnity();
			mat.RotateZ(m_fWheelAngle);
			mat = m_leanMatrix * mat;
		} else
			mat = m_leanMatrix;
		headLight = mat * headLightPos;
		if (behindness < 0.0f) {
			// In front of bike
			float front = -behindness;
			intensity = front * 0.5f + 0.3f;
			size = front + 1.0f;

			if (behindness < -0.97f && camDist < 30.0f) {
				// Directly in front and not too far away
				if (pHandling->Flags & HANDLING_HALOGEN_LIGHTS)
					CCoronas::RegisterCorona((uintptr)this + 6, 150, 150, 195, 255, headLight, 1.2f,
						45.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_HEADLIGHT, CCoronas::FLARE_NONE,
						CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, angle);
				else
					CCoronas::RegisterCorona((uintptr)this + 6, 160, 160, 140, 255, headLight, 1.2f,
						45.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_HEADLIGHT, CCoronas::FLARE_NONE,
						CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, angle);
			}

			if (!alarmOff) {
				if (pHandling->Flags & HANDLING_HALOGEN_LIGHTS)
					CCoronas::RegisterCorona((uintptr)this, 190 * intensity, 190 * intensity, 255 * intensity, 255,
						headLight, size, 50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STREAK,
						CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON,
						angle);
				else
					CCoronas::RegisterCorona((uintptr)this, 210 * intensity, 210 * intensity, 195 * intensity, 255,
						headLight, size, 50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STREAK,
						CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON,
						angle);
			} else {
				CCoronas::RegisterCorona((uintptr)this, 0, 0, 0, 0, headLight, size, 0.0f, CCoronas::TYPE_STREAK,
					CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, angle);
			}
		} else {
			CCoronas::UpdateCoronaCoors((uintptr)this, headLight, 50.0f * TheCamera.LODDistMultiplier, angle);
		}

		// bright light
		if (TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_1STPERSON || this != FindPlayerVehicle())
			CBrightLights::RegisterOne(headLight, mat.GetUp(), mat.GetRight(), mat.GetForward(),
				pHandling->FrontLights + BRIGHTLIGHT_FRONT_LONG, 0, 0, 0);

		// Taillight

		tailLightPos =
			((CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex()))->m_positions[CAR_POS_TAILLIGHTS];
		tailLight = m_leanMatrix * tailLightPos;

		// Taillight corona
		if (behindness > 0.0f) {
			// Behind bike
			intensity = behindness * 0.4f + 0.4f;
			size = (behindness + 1.0f) * 0.5f;

			if (m_fGasPedal < 0.0f) {
				// reversing: no lights
			} else {
				if (m_fBrakePedal > 0.0f) {
					intensity += 0.4f;
					size += 0.3f;
				}

				if (!alarmOff) {
					CCoronas::RegisterCorona((uintptr)this + 14, 128 * intensity, 0, 0, 255, tailLight, size,
						50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE,
						CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, angle);
				} else {
					CCoronas::RegisterCorona((uintptr)this + 14, 0, 0, 0, 0, tailLight, size, 0.0f,
						CCoronas::TYPE_STREAK, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF,
						CCoronas::STREAK_ON, angle);
				}
			}
		} else {
			CCoronas::UpdateCoronaCoors((uintptr)this + 14, tailLight, 50.0f, angle);
		}

		// bright light
		CBrightLights::RegisterOne(tailLight, m_leanMatrix.GetUp(), m_leanMatrix.GetRight(), m_leanMatrix.GetForward(),
			pHandling->RearLights + BRIGHTLIGHT_REAR_LONG, 0, 0, 0);

		// Light shadows
		if (!alarmOff) {
			pos = GetPosition();
			float fwdX = mat.GetForward().x;
			float fwdY = mat.GetForward().y;
			float invMag = SQR(fwdX) + SQR(fwdY);
			if (invMag != 0.0f)
				invMag = 1.0f / Sqrt(invMag);
			fwdX *= invMag;
			fwdY *= invMag;
			float f;
			pos.x += (headLightPos.y + 6.0f) * fwdX;
			pos.y += (headLightPos.y + 6.0f) * fwdY;
			pos.z += 2.0f;
			CShadows::StoreCarLightShadow(this, (uintptr)this + 22, gpShadowHeadLightsTex, &pos, 4.5f * fwdX,
				4.5f * fwdY, 2.0f * fwdY, -2.0f * fwdX, 145, 145, 145, 7.0f, false, 0.0f, 1.0f);

			f = headLightPos.y + 8.0f - tailLightPos.y;
			pos.x -= f * fwdX;
			pos.y -= f * fwdY;
			CShadows::StoreCarLightShadow(this, (uintptr)this + 25, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f, -2.0f,
				34, 0, 0, 4.0f, false, 0.0f, 1.0f);
		}

		if (this == FindPlayerVehicle() && !alarmOff) {
			CVector pos;
			if (FindPlayerVehicle()->GetMoveSpeed().x * FindPlayerVehicle()->GetMoveSpeed().x +
					FindPlayerVehicle()->GetMoveSpeed().y * FindPlayerVehicle()->GetMoveSpeed().y <
				SQR(0.45f))
				CPointLights::AddLight(CPointLights::LIGHT_DIRECTIONAL, GetPosition(), GetForward(), 20.0f, 1.0f, 1.0f,
					1.0f, CPointLights::FOG_NORMAL, false);
			else
				CPointLights::AddLight(CPointLights::LIGHT_DIRECTIONAL, GetPosition(), GetForward(), 20.0f, 1.0f, 1.0f,
					1.0f, CPointLights::FOG_NONE, false);
			pos = GetPosition() - 4.0f * GetForward();
			if (m_fBrakePedal > 0.0f)
				CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f), 10.0f, 1.0f, 0.0f,
					0.0f, CPointLights::FOG_NONE, false);
			else
				CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f), 7.0f, 0.6f, 0.0f,
					0.0f, CPointLights::FOG_NONE, false);
		}
	} else if (GetStatus() != STATUS_ABANDONED && GetStatus() != STATUS_WRECKED && m_bGarageTurnedLightsOff == 0) {
		// Lights off
		CalculateLeanMatrix();

		CVector light =
			((CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex()))->m_positions[CAR_POS_TAILLIGHTS];
		light = m_leanMatrix * light;

		if (m_fBrakePedal > 0.0f || m_fGasPedal < 0.0f) {
			CVector lookVector;
			lookVector = GetPosition() - TheCamera.GetPosition();
			lookVector.Normalise();
			float behindness = DotProduct(lookVector, GetForward());
			if (behindness > 0.0f) {
				if (m_fGasPedal < 0.0f) {
					// reversing: no lights
				} else {
					// braking
					CCoronas::RegisterCorona((uintptr)this + 14, 120, 0, 0, 255, light, 1.2f,
						50.0f * TheCamera.LODDistMultiplier, CCoronas::TYPE_STAR, CCoronas::FLARE_NONE,
						CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
					CBrightLights::RegisterOne(light, m_leanMatrix.GetUp(), m_leanMatrix.GetRight(),
						m_leanMatrix.GetForward(), pHandling->RearLights + BRIGHTLIGHT_REAR_LONG, 0, 0, 0);
				}
			} else {
				CCoronas::UpdateCoronaCoors((uintptr)this + 14, light, 50.0f * TheCamera.LODDistMultiplier, 0.0f);
			}
		} else {
			CCoronas::UpdateCoronaCoors((uintptr)this + 14, light, 50.0f * TheCamera.LODDistMultiplier, 0.0f);
		}
	}

	// Wheel particles

	float fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward()) * 179.99986f;
	int32 drawParticles = Abs(fwdSpeed) < 90.0f;
	for (int8 i = 0, susp = BIKESUSP_F1; i < 2; i++) {
		if (i == BIKEWHEEL_REAR)
			susp = BIKESUSP_R1;

		static float speedSq;
		// Sparks for friction of burst wheels
		if (m_wheelStatus[i] == WHEEL_STATUS_BURST && m_aSuspensionSpringRatioPrev[susp] < 1.0f &&
			(speedSq = m_vecMoveSpeed.MagnitudeSqr(), speedSq > 0.01f) &&
			m_aWheelColPoints[susp].GetSurfaceB() != SURFACE_GRASS &&
			m_aWheelColPoints[susp].GetSurfaceB() != SURFACE_MUD_DRY &&
			m_aWheelColPoints[susp].GetSurfaceB() != SURFACE_SAND &&
			m_aWheelColPoints[susp].GetSurfaceB() != SURFACE_SAND_BEACH) {
			CVector frictionSpeed = m_vecMoveSpeed -
				DotProduct(m_aWheelColPoints[susp].GetNormal(), m_vecMoveSpeed) * m_aWheelColPoints[susp].GetNormal();
			CVector sparkPos = m_aWheelColPoints[susp].point; // not used
			CParticle::AddParticle(PARTICLE_SPARK_SMALL, m_aWheelColPoints[susp].GetPoint(), 0.25f * frictionSpeed);

			if (speedSq > 0.04f)
				CParticle::AddParticle(PARTICLE_SPARK_SMALL, m_aWheelColPoints[susp].GetPoint(), 0.25f * frictionSpeed);
			if (speedSq > 0.16f) {
				CParticle::AddParticle(PARTICLE_SPARK_SMALL, m_aWheelColPoints[susp].GetPoint(), 0.25f * frictionSpeed);
				CParticle::AddParticle(PARTICLE_SPARK_SMALL, m_aWheelColPoints[susp].GetPoint(), 0.25f * frictionSpeed);
			}
		} else if (m_aSuspensionSpringRatioPrev[susp] < 1.0f &&
			(fwdSpeed > 0.2f || m_aWheelState[i] == WHEEL_STATE_SPINNING)) {
			if (m_aWheelColPoints[susp].GetSurfaceB() == SURFACE_GRASS ||
				m_aWheelColPoints[susp].GetSurfaceB() == SURFACE_MUD_DRY ||
				m_aWheelColPoints[susp].GetSurfaceB() == SURFACE_SAND ||
				m_aWheelColPoints[susp].GetSurfaceB() == SURFACE_SAND_BEACH)
				AddWheelDirtAndWater(m_aWheelColPoints[susp], drawParticles);
		}
	}

	AddDamagedVehicleParticles();
	CShadows::StoreShadowForVehicle(this, VEH_SHD_TYPE_BIKE);

	CMatrix mat;
	CVector pos;
	CVector contactSpeed, contactPoint;
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex());
	CColModel *colModel = mi->GetColModel();

	// Wheel rotation
	float s = Sin(m_fSteerAngle);
	float c = Cos(m_fSteerAngle);
	CVector frontWheelFwd = Multiply3x3(GetMatrix(), CVector(-s, c, 0.0f));
	CVector rearWheelFwd = GetForward();
	if (m_aWheelTimer[BIKESUSP_F1] > 0.0f || m_aWheelTimer[BIKESUSP_F2] > 0.0f) {
		float springRatio = MinF(m_aSuspensionSpringRatioPrev[BIKESUSP_F2], m_aSuspensionSpringRatioPrev[BIKESUSP_F1]);
		contactPoint.x = 0.0f;
		contactPoint.y = (colModel->lines[BIKESUSP_F1].p0.y + colModel->lines[BIKESUSP_F2].p0.y) * 0.5f;
		contactPoint.z = colModel->lines[BIKESUSP_F1].p0.z - springRatio * m_aSuspensionSpringLength[BIKESUSP_F1] -
			0.5f * mi->m_wheelScale;
		contactSpeed = GetSpeed(contactPoint);
		// Why is wheel state always normal?
		m_aWheelSpeed[BIKEWHEEL_FRONT] =
			ProcessWheelRotation(WHEEL_STATE_NORMAL, frontWheelFwd, contactSpeed, 0.5f * mi->m_wheelScale);
		m_aWheelRotation[BIKEWHEEL_FRONT] += m_aWheelSpeed[BIKEWHEEL_FRONT];
	}
	if (m_aWheelTimer[BIKESUSP_R1] > 0.0f || m_aWheelTimer[BIKESUSP_R2] > 0.0f) {
		float springRatio = MinF(m_aSuspensionSpringRatioPrev[BIKESUSP_R2], m_aSuspensionSpringRatioPrev[BIKESUSP_R1]);
		contactPoint.x = 0.0f;
		contactPoint.y = (colModel->lines[BIKESUSP_R1].p0.y + colModel->lines[BIKESUSP_R2].p0.y) * 0.5f;
		contactPoint.z = colModel->lines[BIKESUSP_R1].p0.z - springRatio * m_aSuspensionSpringLength[BIKESUSP_R1] -
			0.5f * mi->m_wheelScale;
		contactSpeed = GetSpeed(contactPoint);
		m_aWheelSpeed[BIKEWHEEL_REAR] =
			ProcessWheelRotation(m_aWheelState[BIKEWHEEL_REAR], rearWheelFwd, contactSpeed, 0.5f * mi->m_wheelScale);
		m_aWheelRotation[BIKEWHEEL_REAR] += m_aWheelSpeed[BIKEWHEEL_REAR];
	}

	// Front fork
	if (m_aBikeNodes[BIKE_FORKS_FRONT]) {
		mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BIKE_FORKS_FRONT]));
		pos = mat.GetPosition();

		CMatrix rot;
		CQuaternion quat;
		CVector forkAxis;
		RslMatrix rslRot;
		rot.m_attachment = &rslRot;
		rot.SetUnity();
		rot.UpdateRW();

		// Make rotation matrix with front fork as axis
		float s = Sin(DEGTORAD(mi->m_bikeSteerAngle));
		float c = Cos(DEGTORAD(mi->m_bikeSteerAngle));
		forkAxis.x = 0.0f;
		forkAxis.y = s;
		forkAxis.z = -c;
		forkAxis.Normalise();
		quat.Set(&forkAxis, -m_fWheelAngle);
		quat.Get(rot.m_attachment);
		rot.Update();

		// Transform fork
		mat.SetUnity();
		mat *= rot;
		mat.Translate(pos);
		mat.UpdateRW();

		if (m_aBikeNodes[BIKE_HANDLEBARS]) {
			// Transform handle
			mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BIKE_HANDLEBARS]));
			pos = mat.GetPosition();
			if (GetStatus() == STATUS_ABANDONED || GetStatus() == STATUS_WRECKED) {
				mat.SetUnity();
				mat *= rot;
				mat.Translate(pos);
			} else
				mat.SetTranslate(pos);
			mat.UpdateRW();
		}
	}

	// Rear fork
	if (m_aBikeNodes[BIKE_FORKS_REAR]) {
		float angle =
			-asinf(Clamp((m_aWheelPosition[BIKEWHEEL_REAR] - m_aWheelBasePosition[BIKEWHEEL_REAR]) / m_fRearForkLength,
				-1.0f, 1.0f));
		mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BIKE_FORKS_REAR]));
		pos = mat.GetPosition();
		mat.SetRotate(angle, 0.0f, 0.0f);
		mat.Translate(pos);
		mat.UpdateRW();
	}

	// Front wheel
	mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BIKE_WHEEL_FRONT]));
	pos = mat.GetPosition();
	pos.z = m_aWheelPosition[BIKEWHEEL_FRONT] - m_fFrontForkZ;
	pos.y = (colModel->lines[BIKESUSP_F1].p0.y + colModel->lines[BIKESUSP_F2].p0.y) * 0.5f - m_fFrontForkY -
		(m_aWheelPosition[BIKEWHEEL_FRONT] - m_aWheelBasePosition[BIKEWHEEL_FRONT]) * m_fFrontForkSlope;
	if (m_wheelStatus[BIKEWHEEL_FRONT] == WHEEL_STATUS_BURST)
		mat.SetRotate(m_aWheelRotation[BIKEWHEEL_FRONT], 0.0f, 0.05f * Sin(m_aWheelRotation[BIKEWHEEL_FRONT]));
	else
		mat.SetRotateX(m_aWheelRotation[BIKEWHEEL_FRONT]);
	if (gBikeWheelCheat != 1.0f)
		mat.Scale(1.0f, gBikeWheelCheat, gBikeWheelCheat);
	mat.Translate(pos);
	mat.UpdateRW();

	// and mudguard
	mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BIKE_MUDGUARD]));
	mat.SetUnity();
	if (CEntity::GetModelIndex() == MI_PCJ600) { // turned by 90 degrees twice
		mat.rx = 0.0f;
		mat.ry = -1.0f;
		mat.fy = 0.0f;
		mat.fz = 1.0f;
		mat.ux = -1.0f;
		mat.uz = 0.0f;
	}
	mat.px = pos.x;
	mat.py = pos.y;
	mat.pz = pos.z;
	mat.UpdateRW();

	// Rear wheel
	mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BIKE_WHEEL_REAR]));
	pos = mat.GetPosition();
	if (m_wheelStatus[BIKEWHEEL_REAR] == WHEEL_STATUS_BURST)
		mat.SetRotate(m_aWheelRotation[BIKEWHEEL_REAR], 0.0f, 0.07f * Sin(m_aWheelRotation[BIKEWHEEL_REAR]));
	else
		mat.SetRotateX(m_aWheelRotation[BIKEWHEEL_REAR]);
	if (gBikeWheelCheat != 1.0f)
		mat.Scale(1.0f, gBikeWheelCheat, gBikeWheelCheat);
	mat.Translate(pos);
	mat.UpdateRW();

	// Chassis
	if (m_aBikeNodes[BIKE_CHASSIS]) {
		mat.Attach(RslNodeGetMatrix(m_aBikeNodes[BIKE_CHASSIS]));
		pos = mat.GetPosition();
		const CVector &boxMin = colModel->boundingBox.min;
		float lift = (1.0f - Cos(m_fLeanLRAngle)) * 0.9f;
		pos.z = boxMin.z * lift;
		mat.SetRotateX(-0.05f * Abs(m_fLeanLRAngle));
		mat.RotateY(m_fLeanLRAngle);
		mat.Translate(pos);
		mat.UpdateRW();
	}

	// Exhaust smoke
	if (bEngineOn && !(pHandling->Flags & HANDLING_NO_EXHAUST)) {
		float speed = DotProduct(m_vecMoveSpeed, GetForward()) * 179.99986f;
		if (speed < 130.0f) {
			CVector exhaustPos =
				((CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex()))->m_positions[CAR_POS_EXHAUST];

			if (exhaustPos != CVector(0.0f, 0.0f, 0.0f)) {
				CVector dir;
				dir.z = 0.0f;
				if (speed < 10.0f) {
					float s = Sin(m_fSteerAngle);
					float c = Cos(m_fSteerAngle);
					CVector steerFwd = Multiply3x3(GetMatrix(), CVector(-s, c, 0.0f));
					float r = CGeneral::GetRandomNumberInRange(-0.06f, -0.03f);
					dir.x = r * steerFwd.x;
					dir.y = r * steerFwd.y;
				} else {
					dir.x = m_vecMoveSpeed.x;
					dir.y = m_vecMoveSpeed.y;
				}

				CVector pos1, pos2;
				bool dblExhaust = false;
				pos1 = GetMatrix() * exhaustPos;
				if (pHandling->Flags & HANDLING_DBL_EXHAUST) {
					CVector otherPos = exhaustPos;
					otherPos.x = -otherPos.x;
					pos2 = GetMatrix() * otherPos;
					dblExhaust = true;
				}

				static float fumesLimit = 2.0f;
				float gas = m_fGasPedal;
				float fumes = (gas + 1.1f) * CGeneral::GetRandomNumberInRange(1.0f, 3.0f);
				if (fumes > fumesLimit) {
					CParticle::AddParticle(PARTICLE_EXHAUST_FUMES, pos1, dir);
					if (dblExhaust)
						CParticle::AddParticle(PARTICLE_EXHAUST_FUMES, pos2, dir);
				}
			}
		}
	}
}
float fBikeBurstForceMult = 0.02f;
float fBikeBurstFallSpeed = 0.4f;
float fBikeBurstFallSpeedPlayer = 0.55f;

void
CBike::Render()
{
	CVehicleModelInfo *mi = GetModelInfo();
	m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 3000;
	mi->SetVehicleColour(m_currentColour1, m_currentColour2);
	CEntity::Render();
}

int32
CBike::ProcessEntityCollision(CEntity *ent, CColPoint *colpoints)
{
	int i;
	CColModel *colModel;

	if (GetStatus() != STATUS_SIMPLE)
		bVehicleColProcessed = true;

	if (GetIsTouching(ent)) {
		colModel = GetColModel();
		CColModel *entColModel = ent->GetColModel();

		int numCollisions;
		int numWheelCollisions = 0;
		float prevRatios[4] = { m_aSuspensionSpringRatio[0], m_aSuspensionSpringRatio[1], m_aSuspensionSpringRatio[2],
			m_aSuspensionSpringRatio[3] };

		if (m_bIsVehicleBeingShifted || bSkipLineCol || ent->IsPed() || GetModelIndex() == MI_DODO && ent->IsVehicle())
			colModel->numLines = 0;

		numCollisions = CCollision::ProcessColModels(GetMatrix(), *colModel, ent->GetMatrix(), *entColModel, colpoints,
			m_aWheelColPoints, m_aSuspensionSpringRatio);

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
	return 0;
}

void
CBike::ProcessControlInputs(uint8 pad)
{
	float speed = DotProduct(m_vecMoveSpeed, GetForward());

	if (CPad::GetPad(pad)->GetExitVehicle())
		SetHandbrake(true);
	else
		SetHandbrake(CPad::GetPad(pad)->GetHandBrake() != 0);

	m_fSteerInput +=
		(-CPad::GetPad(pad)->GetSteeringLeftRight() / 128.0f - m_fSteerInput) * 0.2f * CTimer::GetTimeStep();
	m_fSteerInput = MinF(1.0f, MaxF(-1.0f, m_fSteerInput));

	// Lean forward/backward
	m_fLeanInput += (-CPad::GetPad(pad)->GetSteeringUpDown() / 128.0f - m_fLeanInput) * 0.2f * CTimer::GetTimeStep();
	m_fLeanInput = MinF(1.0f, MaxF(-1.0f, m_fLeanInput));

	float acceleration = (CPad::GetPad(pad)->GetAccelerate() - CPad::GetPad(pad)->GetBrake()) / 255.0f;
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

	// Actually turn wheels
	static float fValue;
	if (m_fSteerInput >= 0.0f)
		fValue = sq(m_fSteerInput);
	else
		fValue = -m_fSteerInput * m_fSteerInput;
	m_fSteerAngle = fValue * DEGTORAD(pHandling->fSteeringLock);

	if (bComedyControls) {
		if (((CTimer::GetTimeInMilliseconds() >> 10) & 0xF) < 12)
			m_fGasPedal = 1.0f;
		if ((((CTimer::GetTimeInMilliseconds() >> 10) + 6) & 0xF) < 12)
			m_fBrakePedal = 0.0f;
		SetHandbrake(false);
		if (CTimer::GetTimeInMilliseconds() & 0x800)
			m_fSteerAngle += 0.08f;
		else
			m_fSteerAngle -= 0.03f;
	}

	// brake if the player isn't in control
	if (CPad::GetPad(0)->DisablePlayerControls || CPad::GetPad(0)->unk_84 || unk_348)
		if (gMultiplayerSuperBrakeOnPause || unk_348) {
			m_fBrakePedal = 1.0f;
			SetHandbrake(true);
			m_fGasPedal = 0.0f;

			FindPlayerPed()->KeepAreaAroundPlayerClear();

			// slow down car immediately
			float moveSpeed = GetMoveSpeed().Magnitude();
			if (moveSpeed > 0.28f)
				GetMoveSpeed() = GetMoveSpeed() * (0.28f / moveSpeed);
		}
}

void
CBike::BlowUpCar(CEntity *culprit)
{
	if (!bCanBeDamaged || GetStatus() == STATUS_WRECKED)
		return;

	// explosion pushes vehicle up
	m_vecMoveSpeed.z += 0.13f;
	SetStatus(STATUS_WRECKED);
	bRenderScorched = true;
	bIsStanding = false;

	m_fHealth = 0.0f;
	m_nBombTimer = 0;

	TheCamera.CamShake(0.7f, GetPosition().x, GetPosition().y, GetPosition().z);

	KillPedsInVehicle(culprit);

	bEngineOn = false;
	bLightsOn = false;
	ChangeLawEnforcerState(false);

	CVector offset(0.0f, 0.0f, 0.0f);
	offset.x = CGeneral::GetRandomNumberInRange(0.1f, 0.2f);
	offset.y = CGeneral::GetRandomNumberInRange(0.1f, 0.2f);
	if (CGeneral::GetRandomChance(0.5f))
		offset.x = -offset.x;
	if (CGeneral::GetRandomChance(0.5f))
		offset.y = -offset.y;
	CExplosion::AddExplosion(this, culprit, EXPLOSION_CAR, GetPosition() + offset, 0, true, true, false);
	CDarkel::RegisterCarBlownUpByPlayer(this);
}

void
CBike::RemoveRefsToVehicle(CEntity *ent)
{
	int i;
	for (i = 0; i < 4; i++)
		if (m_aGroundPhysical[i] == ent)
			m_aGroundPhysical[i] = nil;
}

bool
CBike::SetUpWheelColModel(CColModel *colModel)
{
	CVector unused; //! GUESS: unused, inferred from the size of the frame
	RslMatrix matrix;
	RslMatrix *mat = &matrix;
	RslNode *chassis = m_aBikeNodes[BIKE_CHASSIS];
	CVehicleModelInfo *mi = GetModelInfo();
	CColModel *vehColModel = mi->GetColModel();

	colModel->boundingSphere = vehColModel->boundingSphere;
	colModel->boundingBox = vehColModel->boundingBox;

	GetRelativeMatrix(mat, m_aBikeNodes[BIKE_WHEEL_FRONT], chassis);
	colModel->spheres[0].Set(0.5f * mi->m_wheelScale, CVector(mat->pos), SURFACE_RUBBER, CAR_PIECE_WHEEL_LF);
	GetRelativeMatrix(mat, m_aBikeNodes[BIKE_WHEEL_REAR], chassis);
	colModel->spheres[1].Set(0.5f * mi->m_wheelScale, CVector(mat->pos), SURFACE_RUBBER, CAR_PIECE_WHEEL_LR);
	colModel->numSpheres = 2;
	return true;
}

void
CBike::BurstTyre(uint8 wheel, bool applyForces)
{
	if (bTyresDontBurst)
		return;

	switch (wheel) {
	case CAR_PIECE_WHEEL_LF: wheel = BIKEWHEEL_FRONT; break;
	case CAR_PIECE_WHEEL_LR: wheel = BIKEWHEEL_REAR; break;
	}

	if (m_wheelStatus[wheel] == WHEEL_STATUS_OK) {
		m_wheelStatus[wheel] = WHEEL_STATUS_BURST;
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_TYRE_POP, 0.0f);

		if (GetStatus() == STATUS_SIMPLE) {
			SetStatus(STATUS_PHYSICS);
			CCarCtrl::SwitchVehicleToRealPhysics(this);
		}

		if (applyForces) {
			float force = fBikeBurstForceMult;
			ApplyMoveForce(CGeneral::GetRandomNumberInRange(-force, force) * m_fMass * GetRight());
			force = fBikeBurstForceMult;
			ApplyTurnForce(CGeneral::GetRandomNumberInRange(-force, force) * m_fTurnMass * GetRight(), GetForward());
		}
	}

	//! @bug wheel is no longer one of these after the switch above
	if (pDriver) {
		if (wheel == CAR_PIECE_WHEEL_LF &&
				(m_aSuspensionSpringRatioPrev[BIKESUSP_F1] < 1.0f ||
					m_aSuspensionSpringRatioPrev[BIKESUSP_F2] < 1.0f) ||
			wheel == CAR_PIECE_WHEEL_RF &&
				(m_aSuspensionSpringRatioPrev[BIKESUSP_R1] < 1.0f ||
					m_aSuspensionSpringRatioPrev[BIKESUSP_R2] < 1.0f)) {
			float speed = m_vecMoveSpeed.Magnitude();
			if (speed > fBikeBurstFallSpeed && (GetStatus() != STATUS_PLAYER || speed > fBikeBurstFallSpeedPlayer)) {
				if (wheel == CAR_PIECE_WHEEL_LF) {
					KnockOffRider(WEAPONTYPE_RAMMEDBYCAR, 0, pDriver, false);
					if (pPassengers[0])
						KnockOffRider(WEAPONTYPE_RAMMEDBYCAR, 0, pPassengers[0], false);
				} else
					ApplyTurnForce(2.0f * fBikeBurstForceMult * m_fTurnMass * GetRight(), GetForward());
			}
		}
	}
}

void
CBike::Fix()
{
	bIsDamaged = false;
	bIsOnFire = false;
	m_wheelStatus[BIKEWHEEL_FRONT] = WHEEL_STATUS_OK;
	m_wheelStatus[BIKEWHEEL_REAR] = WHEEL_STATUS_OK;
}

void
CBike::PlayCarHorn()
{
	uint32 r;

	if (IsAlarmOn() || m_nCarHornTimer != 0)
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
CBike::PlayHornIfNecessary()
{
	if (AutoPilot.m_bSlowedDownBecauseOfPeds || AutoPilot.m_bSlowedDownBecauseOfCars)
		PlayCarHorn();
}

void
CBike::CalculateLeanMatrix()
{
	if (bLeanMatrixClean)
		return;

	CMatrix mat;
	mat.SetRotateX(-0.05f * Abs(m_fLeanLRAngle));
	mat.RotateY(m_fLeanLRAngle);
	m_leanMatrix = GetMatrix();
	m_leanMatrix *= mat;
	// place wheel back on ground
	CVector offset = GetColModel()->boundingBox.min.z * GetUp() * (1.0f - Cos(m_fLeanLRAngle));
	m_leanMatrix.px += offset.x;
	m_leanMatrix.py += offset.y;
	m_leanMatrix.pz += offset.z;
	bLeanMatrixClean = true;
}

bool
CBike::IsRoomForPedToLeaveCar(uint32 component, CVector *doorOffset)
{
	CVector seatOffset, seatPos, doorPos, offset, pedPos, dist, off;
	CColPoint colpoint;
	CVehicleModelInfo *mi = GetModelInfo();
	CEntity *ent = nil;
	colpoint.point.x = 0.0f;
	colpoint.point.y = 0.0f;
	colpoint.point.z = 0.0f;

	seatOffset = mi->GetFrontSeatPosn();
	if (component == CAR_DOOR_LR || component == CAR_DOOR_RR)
		seatOffset = mi->m_positions[CAR_POS_BACKSEAT];
	if (component == CAR_DOOR_LF || component == CAR_DOOR_LR)
		seatOffset.x = -seatOffset.x;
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

void
CBike::GetCorrectedWorldDoorPosition(CVector &pos, CVector p1, CVector p2)
{
	CVector &fwd = GetForward();
	CVector rightWorld = CrossProduct(fwd, CVector(0.0f, 0.0f, 1.0f));
	CVector upWorld = CrossProduct(rightWorld, fwd);
	CColModel *colModel = GetColModel();
	float onSide = DotProduct(GetUp(), rightWorld);
	float height = colModel->boundingBox.max.z;
	float halfWidth = colModel->boundingBox.max.x;
	float diff = 0.0f;
	if (height > halfWidth)
		diff = height - halfWidth;
	pos = CVector(0.0f, 0.0f, 0.0f);
	float y = p2.y - p1.y;
	pos += y * fwd;
	float x = p2.x + p1.x + onSide * diff;
	pos += x * rightWorld;
	float z = p2.z - p1.z;
	pos += z * upWorld;
	pos += GetPosition();
}
