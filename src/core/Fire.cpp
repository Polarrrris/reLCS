// CFire, CFireManager (0x306920-0x3080A0)
#include "types.h"
#include "ped.h"
#include "vehicle.h"
#include "fire.h"
#include "carai.h"
#include "damagemanager.h"
#include "eventlist.h"
#include "general.h"
#include "modelinfo.h"
#include "particle.h"
#include "playerinfo.h"
#include "pointlights.h"
#include "shadows.h"
#include "timer.h"
#include "world.h"

// squared distance, written out in the original (no CVector on the stack)
#define DIST_SQR(a, b) \
	(((a).x - (b).x) * ((a).x - (b).x) + ((a).y - (b).y) * ((a).y - (b).y) + ((a).z - (b).z) * ((a).z - (b).z))

CFireManager gFireManager;

CFire::CFire()
{
	m_bIsOngoing = false;
	m_bIsScriptFire = false;
	m_bPropagationFlag = true;
	m_bAudioSet = true;
	m_vecPos = CVector(0.0f, 0.0f, 0.0f);
	m_nExtinguishTime = 0;
	m_nStartTime = 0;
	m_pEntity = nil;
	m_pSource = nil;
	m_fStrength = 0.8f;
	m_fWaterExtinguishCountdown = 1.0f;
	m_bExtinguishedWithWater = false;
}

CFireManager::CFireManager() { m_nTotalFires = 0; }

int32
CFireManager::GetNextFreeFire()
{
	for (int i = 0; i < NUM_FIRES; i++) {
		if (m_aFires[i].m_bIsOngoing)
			continue;
		if (m_aFires[i].m_bIsScriptFire)
			continue;
		return i;
	}
	return -1;
}

void
CFireManager::Update()
{
	CVector pos; //! GUESS: unused, inferred from the size of the frame
	for (int i = 0; i < NUM_FIRES; i++) {
		if (m_aFires[i].m_bIsOngoing)
			m_aFires[i].ProcessFire();
	}
}

CFire *
CFireManager::FindNearestFire(CVector vecPos, float *pDistance)
{
	int fireId = -1;
	float minDistance = 999999.0f;
	for (int j = 0; j < NUM_FIRES; j++) {
		if (!m_aFires[j].m_bIsOngoing)
			continue;
		if (m_aFires[j].m_bIsScriptFire)
			continue;
		CVector2D dist;
		dist = CVector2D(m_aFires[j].m_vecPos) - CVector2D(vecPos);
		float distance = dist.Magnitude();
		if (distance < minDistance) {
			minDistance = distance;
			fireId = j;
		}
	}
	*pDistance = minDistance;
	if (fireId != -1)
		return &m_aFires[fireId];
	return nil;
}

CFire *
CFireManager::FindFurthestFire_NeverMindFireMen(CVector coords, float minRange, float maxRange)
{
	int furthestFire = -1;
	float lastFireDist = 0.0f;
	for (int i = 0; i < NUM_FIRES; i++) {
		if (!m_aFires[i].m_bIsOngoing)
			continue;
		if (m_aFires[i].m_bIsScriptFire)
			continue;
		CVector2D dist;
		dist = CVector2D(m_aFires[i].m_vecPos) - CVector2D(coords);
		float fireDist = dist.Magnitude();
		if (fireDist > minRange && fireDist < maxRange && fireDist > lastFireDist) {
			lastFireDist = fireDist;
			furthestFire = i;
		}
	}
	if (furthestFire != -1)
		return &m_aFires[furthestFire];
	return nil;
}

void
CFireManager::StartFire(CVector pos, float size, uint8 propagation, bool)
{
	int32 index = GetNextFreeFire();
	if (index != -1) {
		CFire *fire = &m_aFires[index];
		fire->m_bIsOngoing = true;
		fire->m_bIsScriptFire = false;
		fire->m_bPropagationFlag = propagation;
		fire->m_bAudioSet = true;
		fire->m_vecPos = pos;
		fire->m_nExtinguishTime = CTimer::GetTimeInMilliseconds() + 10000;
		fire->m_nStartTime = CTimer::GetTimeInMilliseconds() + 400;
		fire->m_pEntity = nil;
		fire->m_pSource = nil;
		fire->m_nNextTimeToAddFlames = 0;
		fire->ReportThisFire();
		fire->m_fStrength = size;
		fire->m_bExtinguishedWithWater = false;
	}
}

CFire *
CFireManager::StartFire(CEntity *entityOnFire, CEntity *fleeFrom, float strength, uint8 propagation, bool)
{
	CPed *ped = (CPed *)entityOnFire;
	CVehicle *veh = (CVehicle *)entityOnFire;
	CFire *fire = nil;

	if (entityOnFire->IsPed()) {
		if (ped->m_pFire)
			return nil;
		if (!ped->IsPedInControl())
			return nil;
	} else if (entityOnFire->IsVehicle()) {
		if (veh->m_pCarFire)
			return nil;
		if (veh->IsCar() && ((CAutomobile *)veh)->Damage.GetEngineStatus() >= 225u)
			return nil;
	}

	int32 index = GetNextFreeFire();
	if (index != -1) {
		CVector pos;
		fire = &m_aFires[index];
		if (entityOnFire->IsPed()) {
			ped->m_pFire = fire;
			if (ped != FindPlayerPed()) {
				if (fleeFrom)
					ped->SetFlee(fleeFrom, 10000);
				else {
					ped->SetFlee(CVector2D(entityOnFire->GetPosition().x, entityOnFire->GetPosition().y), 10000);
					ped->m_fleeFrom = nil;
				}
				ped->SetObjective(OBJECTIVE_NONE);
				ped->m_pSeekTarget = nil;
				ped->m_fleeTimer = CTimer::GetTimeInMilliseconds() + 10000;
				ped->bUsePedNodeSeek = false;
				ped->SetMoveState(PEDMOVE_SPRINT);
				ped->SetMoveAnim();
				ped->SetPedState(PED_ON_FIRE);
			}
			if (fleeFrom) {
				if (ped->m_nPedType == PEDTYPE_COP)
					CEventList::RegisterEvent(
						EVENT_COP_SET_ON_FIRE, EVENT_ENTITY_PED, entityOnFire, (CPed *)fleeFrom, 10000);
				else
					CEventList::RegisterEvent(
						EVENT_PED_SET_ON_FIRE, EVENT_ENTITY_PED, entityOnFire, (CPed *)fleeFrom, 10000);
			}
		} else if (entityOnFire->IsVehicle()) {
			veh->m_pCarFire = fire;
			if (CModelInfo::IsBikeModel(veh->GetModelIndex()) || CModelInfo::IsCarModel(veh->GetModelIndex()))
				CCarAI::TellOccupantsToFleeCar(veh);
			if (fleeFrom)
				CEventList::RegisterEvent(
					EVENT_CAR_SET_ON_FIRE, EVENT_ENTITY_VEHICLE, entityOnFire, (CPed *)fleeFrom, 10000);
		}

		pos = entityOnFire->GetPosition();
		fire->m_bIsOngoing = true;
		fire->m_bExtinguishedWithWater = false;
		fire->m_bIsScriptFire = false;
		fire->m_vecPos = pos;

		if (entityOnFire && entityOnFire->IsPed() && ped->IsPlayer())
			fire->m_nExtinguishTime = CTimer::GetTimeInMilliseconds() + 3333;
		else if (entityOnFire->GetType() == ENTITY_TYPE_VEHICLE)
			fire->m_nExtinguishTime = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(4000, 5000);
		else
			fire->m_nExtinguishTime = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(10000, 11000);
		fire->m_nStartTime = CTimer::GetTimeInMilliseconds() + 400;
		fire->m_pEntity = entityOnFire;
		entityOnFire->RegisterReference(&fire->m_pEntity);
		fire->m_pSource = fleeFrom;
		if (fleeFrom)
			fleeFrom->RegisterReference(&fire->m_pSource);
		fire->ReportThisFire();
		fire->m_nNextTimeToAddFlames = 0;
		fire->m_fStrength = strength;
		fire->m_bPropagationFlag = propagation;
		fire->m_bAudioSet = true;
	}
	return fire;
}

void
CFire::ReportThisFire()
{
	gFireManager.m_nTotalFires++;
	CEventList::RegisterEvent(EVENT_FIRE, m_vecPos, 1000);
}

void
CFire::ProcessFire()
{
	CVector lightpos;

	m_fWaterExtinguishCountdown = Min(1.0f, m_fWaterExtinguishCountdown + CTimer::GetTimeStep() * 0.002f);

	if (m_pEntity) {
		m_vecPos = m_pEntity->GetPosition();

		CPed *ped = (CPed *)m_pEntity;
		if (ped->GetType() == ENTITY_TYPE_PED) {
			if (ped->m_pFire != this) {
				Extinguish();
				return;
			}
			if (ped->m_nMoveState != PEDMOVE_RUN)
				m_vecPos.z -= 1.0f;
			if (ped->bInVehicle && ped->m_pMyVehicle) {
				if (ped->m_pMyVehicle->IsCar())
					ped->m_pMyVehicle->m_fHealth = 75.0f;
			} else if (ped == FindPlayerPed())
				ped->InflictDamage(m_pSource, WEAPONTYPE_FLAMETHROWER, CTimer::GetTimeStep() * 1.2f, PEDPIECE_TORSO, 0);
			else if (ped->InflictDamage(
						 m_pSource, WEAPONTYPE_FLAMETHROWER, CTimer::GetTimeStep() * 1.2f, PEDPIECE_TORSO, 0))
				ped->bRenderScorched = true;
		} else if (ped->GetType() == ENTITY_TYPE_VEHICLE) {
			if (((CVehicle *)ped)->m_pCarFire != this) {
				Extinguish();
				return;
			}
			if (!m_bIsScriptFire)
				((CVehicle *)ped)
					->InflictDamage(
						m_pSource, WEAPONTYPE_FLAMETHROWER, CTimer::GetTimeStep() * 1.2f, CVector(0.0f, 0.0f, 0.0f));
		}
	}

	if (!FindPlayerVehicle() && !FindPlayerPed()->m_pFire && FindPlayerPed()->bFireProof == 0) {
		CVector dist;
		dist = FindPlayerPed()->GetPosition() - m_vecPos;
		if (dist.MagnitudeSqr() < 2.0f) {
			FindPlayerPed()->DoStuffToGoOnFire();
			gFireManager.StartFire(FindPlayerPed(), m_pSource, 0.8f, true, true);
		}
	}

	if (CTimer::GetTimeInMilliseconds() > m_nNextTimeToAddFlames) {
		if (m_fWaterExtinguishCountdown < 0.3f)
			m_nNextTimeToAddFlames = CTimer::GetTimeInMilliseconds() + 400;
		else if (m_fWaterExtinguishCountdown < 0.7f)
			m_nNextTimeToAddFlames = CTimer::GetTimeInMilliseconds() + 200;
		else
			m_nNextTimeToAddFlames = CTimer::GetTimeInMilliseconds() + 80;
		CVector firePos = m_vecPos;
		float strength = m_fStrength;

		if (m_pEntity && m_pEntity->IsVehicle() && ((CVehicle *)m_pEntity)->IsCar()) {
			CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_pEntity->GetModelIndex());
			firePos = mi->m_positions[CAR_POS_HEADLIGHTS];
			CVector pos = m_pEntity->GetMatrix() * firePos;
			firePos = pos;
			firePos.z += 0.15f;
		}

		CVector speed;
		speed.x = 0.0f;
		speed.y = 0.0f;
		speed.z = CGeneral::GetRandomNumberInRange(strength * 0.0125f, strength * 0.1f);
		CParticle::AddParticle(PARTICLE_CARFLAME, firePos, speed, nil, strength, 0, 0, 0, 0);

		CVector smokePos = firePos; // not used, in the original too
		smokePos.x += CGeneral::GetRandomNumberInRange(-strength * 0.625f, strength * 0.625f);
		smokePos.y += CGeneral::GetRandomNumberInRange(-strength * 0.625f, strength * 0.625f);
		smokePos.z += CGeneral::GetRandomNumberInRange(strength * 0.625f, strength * 2.5f);
		CParticle::AddParticle(PARTICLE_CARFLAME_SMOKE, firePos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);
	}

	if (CTimer::GetTimeInMilliseconds() < m_nExtinguishTime || m_bIsScriptFire) {
		if (CTimer::GetTimeInMilliseconds() > m_nStartTime)
			m_nStartTime = CTimer::GetTimeInMilliseconds() + 400;

		int16 nRandNumber = CGeneral::GetRandomNumber() & 127;
		lightpos = m_vecPos;
		lightpos.z += 5.0f;
		if (!m_pEntity)
			CShadows::StoreStaticShadow((uintptr)this, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &lightpos, 7.0f, 0.0f,
				0.0f, -7.0f, 0, nRandNumber / 2, nRandNumber / 2, 0, 10.0f, 1.0f, 40.0f, false, 0.0f);

		float colour = nRandNumber / 128.0f;
		CPointLights::AddLight(
			CPointLights::LIGHT_POINT, m_vecPos, CVector(0.0f, 0.0f, 0.0f), 12.0f, colour, colour, 0.0f, 0, false);
	} else
		Extinguish();
}

void
CFire::Extinguish()
{
	if (m_bIsOngoing) {
		if (!m_bIsScriptFire)
			gFireManager.m_nTotalFires--;

		m_nExtinguishTime = 0;
		m_bIsOngoing = false;
		m_bExtinguishedWithWater = false;

		CPed *ped = (CPed *)m_pEntity;
		if (ped) {
			if (ped->GetType() == ENTITY_TYPE_PED) {
				if (ped->CanSetPedState() && ped->GetPedState() != PED_DRIVING && ped->GetPedState() != PED_FALL) {
					if (ped->IsPlayer())
						ped->SetIdle();
					else {
						ped->m_nLastPedState = PED_NONE;
						ped->SetWanderPath(0);
						ped->SetWaitState(WAITSTATE_FINISH_FLEE, nil, false);
					}
				}
				ped->m_pFire = nil;
			} else if (ped->GetType() == ENTITY_TYPE_VEHICLE)
				((CVehicle *)ped)->m_pCarFire = nil;
			m_pEntity = nil;
		}
	}
}

void
CFireManager::ExtinguishPoint(CVector point, float range)
{
	for (int i = 0; i < NUM_FIRES; i++) {
		if (m_aFires[i].m_bIsOngoing) {
			if (DIST_SQR(point, m_aFires[i].m_vecPos) < range * range)
				m_aFires[i].Extinguish();
		}
	}
}

bool
CFireManager::ExtinguishPointWithWater(CVector point, float range)
{
	for (int i = 0; i < NUM_FIRES; i++) {
		if (m_aFires[i].m_bIsOngoing && DIST_SQR(point, m_aFires[i].m_vecPos) < range * range) {
			CVector steamPos = m_aFires[i].m_vecPos;
			m_aFires[i].m_fWaterExtinguishCountdown -= CTimer::GetTimeStep() * 0.012f;
			steamPos.x += ((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.015f;
			steamPos.y += ((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.015f;
			steamPos.z += (CGeneral::GetRandomNumber() & 0xFF) * 0.005f;
			CParticle::AddParticle(
				PARTICLE_STEAM_NY_SLOWMOTION, steamPos, CVector(0.0f, 0.0f, 0.2f), nil, 0.5f, 0, 0, 0, 0);
			CParticle::AddParticle(
				PARTICLE_STEAM_NY_SLOWMOTION, steamPos, CVector(0.0f, 0.0f, 0.1f), nil, 0.8f, 0, 0, 0, 0);
			m_aFires[i].m_bExtinguishedWithWater = true;
			if (m_aFires[i].m_fWaterExtinguishCountdown < 0.0f)
				m_aFires[i].Extinguish();
			return true;
		}
	}
	return false;
}

int16
CFireManager::StartScriptFire(const CVector &pos, CEntity *target, float strength, uint8 propagation)
{
	CPed *ped = (CPed *)target;
	CVehicle *veh = (CVehicle *)target;

	if (target) {
		if (target->IsPed()) {
			if (ped->m_pFire)
				ped->m_pFire->Extinguish();
		} else if (target->IsVehicle()) {
			if (veh->m_pCarFire)
				veh->m_pCarFire->Extinguish();
			if (veh->IsCar() && ((CAutomobile *)veh)->Damage.GetEngineStatus() >= 225u)
				((CAutomobile *)veh)->Damage.SetEngineStatus(215);
		}
	}

	CFire *fire = &m_aFires[GetNextFreeFire()]; //! @bug not checked for -1
	fire->m_bIsOngoing = true;
	fire->m_bIsScriptFire = true;
	fire->m_bPropagationFlag = propagation;
	fire->m_bAudioSet = true;
	fire->m_vecPos = pos;
	fire->m_nStartTime = CTimer::GetTimeInMilliseconds() + 400;
	fire->m_pEntity = target;
	fire->m_bExtinguishedWithWater = false;
	if (target)
		target->RegisterReference(&fire->m_pEntity);
	fire->m_pSource = nil;
	fire->m_nNextTimeToAddFlames = 0;
	fire->m_fStrength = strength;
	fire->m_fWaterExtinguishCountdown = 1.0f;
	if (target) {
		if (target->IsPed()) {
			ped->m_pFire = fire;
			if (target != FindPlayerPed()) {
				CVector2D from;
				from.x = target->GetPosition().x;
				from.y = target->GetPosition().y;
				ped->SetFlee(from, 10000);
				ped->SetMoveAnim();
				ped->SetPedState(PED_ON_FIRE);
			}
		} else if (target->IsVehicle())
			veh->m_pCarFire = fire;
	}
	return fire - m_aFires;
}

bool
CFireManager::IsScriptFireExtinguished(int16 index)
{
	return !m_aFires[index].m_bIsOngoing;
}

void
CFireManager::RemoveScriptFire(int16 index)
{
	m_aFires[index].Extinguish();
	m_aFires[index].m_bIsScriptFire = false;
}

void
CFireManager::RemoveAllScriptFires()
{
	for (int i = 0; i < NUM_FIRES; i++) {
		if (m_aFires[i].m_bIsScriptFire) {
			m_aFires[i].Extinguish();
			m_aFires[i].m_bIsScriptFire = false;
		}
	}
}
