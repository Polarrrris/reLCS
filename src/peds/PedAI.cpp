// PedAI.cpp. Follows Vice City, adapted to the LCS code
#include "ped.h"
#include "animation.h"
#include "modelinfo.h"
#include "world.h"
#include "vehicle.h"
#include "object.h"
#include "general.h"
#include "timer.h"
#include "pools.h"
#include "streaming.h"
#include "camera.h"
#include "dmaudio.h"
#include "surface.h"
#include "weather.h"
#include "stats.h"
#include "pad.h"
#include "pathfind.h"
#include "population.h"
#include "fire.h"
#include "pickups.h"
#include "phones.h"
#include "accident.h"
#include "explosion.h"
#include "particle.h"
#include "script.h"
#include "carctrl.h"
#include "radar.h"
#include "waterlevel.h"
#include "pointlights.h"
#include "shotinfo.h"
#include "bulletinfo.h"
#include "projectileinfo.h"
#include "darkel.h"
#include "pedplacement.h"
#include "particleobject.h"
#include "glass.h"
#include "carai.h"
#include "collision.h"
#include "coronas.h"
#include "shadows.h"
#include "timecycle.h"
#include "effect2d.h"
#include "pedattractor.h"
#include "pedmisc.h"
#include "render.h"
#include "trafficlights.h"
#include "clock.h"
#include "zones.h"
#include "garages.h"

// variables of this file (read through $gp)
CPedAnimInfo *PedAnimInfo = NULL; // 0x3D8624
int16 nEnterCarRangeMultiplier = 1; // 0x3D8628
float fGetInBlendTime = 0.5f; // 0x3D8638, name ours
float fJackedBlendTime = 0.3f; // 0x3D863C, name ours

void
CPed::SetObjectiveTimer(uint32 time)
{
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (time != 0) {
		if (m_objectiveTimer < now)
			m_objectiveTimer = now + time;
	} else
		m_objectiveTimer = 0;
}

void
CPed::SetStoredObjective()
{
	if (m_prevObjective == m_objective)
		return;
	switch (m_objective) {
	case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
	case OBJECTIVE_KILL_CHAR_ON_FOOT:
	case OBJECTIVE_KILL_CHAR_ANY_MEANS:
	case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
	case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
	case OBJECTIVE_GOTO_CHAR_ON_FOOT:
	case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
	case OBJECTIVE_HASSLE_CHAR:
	case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
	case OBJECTIVE_LEAVE_CAR:
	case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
	case OBJECTIVE_ENTER_CAR_AS_DRIVER:
	case OBJECTIVE_GOTO_AREA_ON_FOOT:
	case OBJECTIVE_RUN_TO_AREA:
	case OBJECTIVE_GOTO_SEAT_ON_FOOT:
	case OBJECTIVE_GOTO_ATM_ON_FOOT:
	case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
	case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
	case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
	case OBJECTIVE_SPRINT_TO_AREA:
	case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT: return;
	default: m_prevObjective = m_objective;
	}
}

void
CPed::ForceStoredObjective(eObjective objective)
{
	if (objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		switch (m_objective) {
		case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
		case OBJECTIVE_HASSLE_CHAR:
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_RUN_TO_AREA:
		case OBJECTIVE_GOTO_SEAT_ON_FOOT:
		case OBJECTIVE_GOTO_ATM_ON_FOOT:
		case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
		case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
		case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
		case OBJECTIVE_SPRINT_TO_AREA:
		case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT: return;
		default: break;
		}
	}
	m_prevObjective = m_objective;
}

bool
CPed::IsTemporaryObjective(eObjective objective)
{
	if (objective == OBJECTIVE_LEAVE_CAR || objective == OBJECTIVE_SET_LEADER ||
		objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER ||
		objective == OBJECTIVE_LEAVE_CAR_AND_DIE)
		return true;
	return false;
}

void
CPed::SetObjective(eObjective newObj)
{
	if (m_carInObjective)
		m_carInObjective->bUnk258_0 = false;
	if (DyingOrDead())
		return;
	if (m_attachedTo)
		return;
	if (newObj == OBJECTIVE_NONE) {
		switch (m_objective) {
		case OBJECTIVE_LEAVE_CAR:
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
		case OBJECTIVE_LEAVE_CAR_AND_DIE:
			if (!IsPedInControl() && !IsPlayer()) {
				bStartWanderPathOnFoot = true;
				return;
			}
			// fall through
		//! GUESS: a third case value above 38 must exist here (shape of the tree), which one is a guess
		case OBJECTIVE_FLEE_CAR:
		default:
			m_objective = newObj;
			m_prevObjective = OBJECTIVE_NONE;
			return;
		}
	}
	if (m_prevObjective == newObj && newObj != OBJECTIVE_NONE)
		return;
	SetObjectiveTimer(0);
	if (m_objective == newObj)
		return;
	if (IsTemporaryObjective(m_objective))
		m_prevObjective = newObj;
	else {
		if (m_objective != newObj)
			SetStoredObjective();
		m_objective = newObj;
	}
	bObjectiveCompleted = false;
	switch (newObj) {
	case OBJECTIVE_HAIL_TAXI:
		m_nWaitTimer = 0;
		SetIdle();
		SetMoveState(PEDMOVE_STILL);
		break;
	case OBJECTIVE_NONE: m_prevObjective = OBJECTIVE_NONE; break;
	case OBJECTIVE_WAIT_ON_FOOT:
	case OBJECTIVE_WAIT_ON_FOOT_FOR_COP:
	case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
	case OBJECTIVE_GUARD_SPOT:
	case OBJECTIVE_GUARD_AREA:
	case OBJECTIVE_WAIT_IN_CAR:
	case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:
	case OBJECTIVE_KILL_CHAR_ON_FOOT:
	case OBJECTIVE_KILL_CHAR_ANY_MEANS:
	case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
	case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
	case OBJECTIVE_GOTO_CHAR_ON_FOOT:
	case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
	case OBJECTIVE_HASSLE_CHAR:
	case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
	case OBJECTIVE_LEAVE_CAR:
	case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
	case OBJECTIVE_ENTER_CAR_AS_DRIVER:
	case OBJECTIVE_FOLLOW_CAR_IN_CAR:
	case OBJECTIVE_FIRE_AT_OBJECT_FROM_VEHICLE:
	case OBJECTIVE_DESTROY_OBJECT:
	case OBJECTIVE_DESTROY_CAR:
	case OBJECTIVE_GOTO_AREA_ANY_MEANS:
	case OBJECTIVE_GOTO_AREA_ON_FOOT:
	case OBJECTIVE_RUN_TO_AREA:
	case OBJECTIVE_GOTO_AREA_IN_CAR:
	case OBJECTIVE_FOLLOW_CAR_ON_FOOT_WITH_OFFSET:
	case OBJECTIVE_GUARD_ATTACK:
	case OBJECTIVE_SET_LEADER:
	case OBJECTIVE_FOLLOW_ROUTE:
	case OBJECTIVE_SOLICIT_VEHICLE:
	case OBJECTIVE_CATCH_TRAIN:
	case OBJECTIVE_BUY_ICE_CREAM:
	case OBJECTIVE_STEAL_ANY_CAR:
	case OBJECTIVE_STEAL_ANY_MISSION_CAR:
	case OBJECTIVE_MUG_CHAR:
	case OBJECTIVE_LEAVE_CAR_AND_DIE:
	case OBJECTIVE_GOTO_SEAT_ON_FOOT:
	case OBJECTIVE_GOTO_ATM_ON_FOOT:
	case OBJECTIVE_FLEE_CAR:
	case OBJECTIVE_SUN_BATHE:
	case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
	case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
	case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
	case OBJECTIVE_AIM_GUN_AT:
	case OBJECTIVE_WANDER:
	case OBJECTIVE_WAIT_ON_FOOT_AT_SHELTER:
	case OBJECTIVE_SPRINT_TO_AREA:
	case OBJECTIVE_KILL_CHAR_ON_BOAT:
	case OBJECTIVE_SOLICIT_FOOT:
	case OBJECTIVE_WAIT_ON_FOOT_AT_BUS_STOP:
	case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT:
	case OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN:
	default: break;
	}
}

void
CPed::SetObjective(eObjective newObj, void *entity)
{
	if (DyingOrDead())
		return;
	if (m_nPedState == (PedState)32)
		return;
	if (m_prevObjective == newObj && newObj != OBJECTIVE_NONE)
		return;
	if (entity == (void *)this)
		return;
	if (m_attachedTo && newObj != OBJECTIVE_KILL_CHAR_ON_FOOT && newObj != OBJECTIVE_KILL_CHAR_ANY_MEANS &&
		newObj != OBJECTIVE_DESTROY_OBJECT && newObj != OBJECTIVE_DESTROY_CAR)
		return;
	if (m_objective == newObj) {
		switch (newObj) {
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
		case OBJECTIVE_ENTER_CAR_AS_DRIVER:
		case OBJECTIVE_DESTROY_CAR:
		case OBJECTIVE_SOLICIT_VEHICLE:
		case OBJECTIVE_BUY_ICE_CREAM:
			if ((void *)m_carInObjective == entity)
				return;
			if (newObj == OBJECTIVE_BUY_ICE_CREAM && bBoughtIceCream)
				return;
			break;
		case OBJECTIVE_SET_LEADER:
			if ((void *)m_leader == entity)
				return;
			break;
		case OBJECTIVE_KILL_CHAR_ON_FOOT:
		case OBJECTIVE_KILL_CHAR_ANY_MEANS:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
		case OBJECTIVE_HASSLE_CHAR:
		case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
		case OBJECTIVE_GOTO_AREA_ANY_MEANS:
		case OBJECTIVE_GUARD_ATTACK:
		case OBJECTIVE_AIM_GUN_AT:
		case OBJECTIVE_KILL_CHAR_ON_BOAT:
		case OBJECTIVE_SOLICIT_FOOT:
			if ((void *)m_pedInObjective == entity)
				return;
			break;
		case OBJECTIVE_LEAVE_CAR:
		case OBJECTIVE_LEAVE_CAR_AND_DIE:
		case OBJECTIVE_FLEE_CAR: return;
		case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:
		default: break;
		}
	} else {
		switch (newObj) {
		case OBJECTIVE_LEAVE_CAR:
		case OBJECTIVE_LEAVE_CAR_AND_DIE:
			if (!bInVehicle)
				return;
			break;
		case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT: //! GUESS: a third case value below 16, which one is a guess
		default: break;
		}
	}
	bObjectiveCompleted = false;
	ClearPointGunAt();
	SetObjectiveTimer(0);
	if (IsTemporaryObjective(m_objective) && !IsTemporaryObjective(newObj))
		m_prevObjective = newObj;
	else {
		if (m_objective != newObj) {
			if (IsTemporaryObjective(newObj))
				ForceStoredObjective(newObj);
			else
				SetStoredObjective();
		}
		m_objective = newObj;
	}
	switch (newObj) {
	case OBJECTIVE_DESTROY_OBJECT: SetWeaponLockOnTarget((CEntity *)entity); break;
	case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
	case OBJECTIVE_ENTER_CAR_AS_DRIVER:
		if (m_nMoveState == PEDMOVE_STILL)
			SetMoveState(PEDMOVE_RUN);
		if (((CVehicle *)entity)->m_vehType == VEHICLE_TYPE_BOAT && m_pCurrentPhysSurface != entity && !IsPlayer()) {
			RestorePreviousObjective();
			break;
		}
		// fall through
	case OBJECTIVE_DESTROY_CAR:
	case OBJECTIVE_SOLICIT_VEHICLE:
	case OBJECTIVE_BUY_ICE_CREAM:
		m_carInObjective = (CVehicle *)entity;
		m_carInObjective->RegisterReference((CEntity **)&m_carInObjective);
		m_pSeekTarget = m_carInObjective;
		m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
		m_pSeekTarget->RegisterReference((CEntity **)&m_pSeekTarget);
		if (newObj == OBJECTIVE_SOLICIT_VEHICLE)
			m_objectiveTimer = CTimer::GetTimeInMilliseconds() + 10000;
		else if (m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER && CharCreatedBy == MISSION_CHAR &&
			(m_carInObjective->GetStatus() == STATUS_PLAYER_DISABLED ||
				CPad::GetPad(CWorld::PlayerInFocus)->ArePlayerControlsDisabled()))
			SetObjectiveTimer(14000);
		else
			m_objectiveTimer = 0;
		break;
	case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
		m_pedInObjective = (CPed *)entity;
		m_pedInObjective->RegisterReference((CEntity **)&m_pedInObjective);
		m_pedFormation = FORMATION_REAR;
		break;
	case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT:
		SetObjectiveTimer((uintptr)entity); // a time here
		break;
	case OBJECTIVE_SET_LEADER:
		SetLeader((CPed *)entity);
		RestorePreviousObjective();
		break;
	case OBJECTIVE_LEAVE_CAR:
	case OBJECTIVE_LEAVE_CAR_AND_DIE:
	case OBJECTIVE_FLEE_CAR:
		m_carInObjective = (CVehicle *)entity;
		m_carInObjective->RegisterReference((CEntity **)&m_carInObjective);
		if (m_carInObjective->bIsBus && m_leaveCarTimer == 0) {
			for (int i = 0; i < m_carInObjective->m_nNumMaxPassengers; i++) {
				if (m_carInObjective->pPassengers[i] == this) {
					m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + i * 1200;
					break;
				}
			}
		}
		break;
	case OBJECTIVE_KILL_CHAR_ON_FOOT:
	case OBJECTIVE_KILL_CHAR_ANY_MEANS:
	case OBJECTIVE_MUG_CHAR:
	case OBJECTIVE_KILL_CHAR_ON_BOAT:
		m_pNextPathNode = NULL;
		bUsePedNodeSeek = false;
		if (m_pedInObjective)
			m_pedInObjective->CleanUpOldReference((CEntity **)&m_pedInObjective);
		if (m_pLookTarget)
			m_pLookTarget->CleanUpOldReference((CEntity **)&m_pLookTarget);
		do { //! FAKE: the loop has no effect; perhaps a macro stood here that sets both references
			m_pedInObjective = (CPed *)entity;
			m_pLookTarget = (CEntity *)entity;
			m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
			m_pedInObjective->RegisterReference((CEntity **)&m_pedInObjective);
			m_pLookTarget = (CEntity *)entity;
		} while (0);
		m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
		break;
	case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
	case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS:
	case OBJECTIVE_GOTO_CHAR_ON_FOOT:
	case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
	case OBJECTIVE_HASSLE_CHAR:
	case OBJECTIVE_GUARD_ATTACK:
		if (m_pedInObjective)
			m_pedInObjective->CleanUpOldReference((CEntity **)&m_pedInObjective);
		m_pedInObjective = (CPed *)entity;
		m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
		m_pedInObjective->RegisterReference((CEntity **)&m_pedInObjective);
		break;
	case OBJECTIVE_AIM_GUN_AT:
	case OBJECTIVE_SOLICIT_FOOT:
		m_pedInObjective = (CPed *)entity;
		m_pedInObjective->RegisterReference((CEntity **)&m_pedInObjective);
		break;
	case OBJECTIVE_WAIT_ON_FOOT_FOR_COP:
		m_pedInObjective = (CPed *)entity;
		m_pedInObjective->RegisterReference((CEntity **)&m_pedInObjective);
		SetIdle();
		SetLook(m_pedInObjective);
		break;
	default: break;
	}
}

void
CPed::SetObjective(eObjective newObj, CVector dest, float safeDist)
{
	if (DyingOrDead())
		return;
	if (m_prevObjective == newObj && newObj != OBJECTIVE_NONE)
		return;
	if (m_objective == newObj) {
		switch (newObj) {
		case OBJECTIVE_GOTO_AREA_ANY_MEANS:
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_RUN_TO_AREA:
		case OBJECTIVE_SPRINT_TO_AREA:
			if (m_nextRoutePointPos == dest && m_distanceToCountSeekDone == safeDist)
				return;
			break;
		case OBJECTIVE_GUARD_SPOT:
			if (m_vecSpotToGuard == dest && m_radiusToGuard == safeDist)
				return;
			break;
		default: break;
		}
	}
	ClearPointGunAt();
	SetObjectiveTimer(0);
	bObjectiveCompleted = false;
	if (IsTemporaryObjective(m_objective)) {
		m_prevObjective = newObj;
	} else {
		if (m_objective != newObj)
			SetStoredObjective();
		m_objective = newObj;
	}
	switch (newObj) {
	case OBJECTIVE_GOTO_AREA_ANY_MEANS:
	case OBJECTIVE_GOTO_AREA_ON_FOOT:
	case OBJECTIVE_RUN_TO_AREA:
	case OBJECTIVE_SPRINT_TO_AREA:
		m_pNextPathNode = NULL;
		m_nextRoutePointPos = dest;
		m_vecSeekPos = m_nextRoutePointPos;
		bUsePedNodeSeek = true;
		break;
	case OBJECTIVE_GUARD_SPOT:
		m_vecSpotToGuard = dest;
		m_radiusToGuard = safeDist;
		break;
	default: break;
	}
}

void
CPed::SetObjective(eObjective newObj, int16 routePoint, int16 routeType)
{
	if (m_nPedState == PED_DIE || m_nPedState == PED_DEAD)
		return;
	if (m_prevObjective == newObj && newObj != OBJECTIVE_NONE)
		return;
	if (m_objective == newObj && newObj == OBJECTIVE_FOLLOW_ROUTE && m_routeLastPoint == routePoint &&
		m_routeType == routeType)
		return;
	ClearPointGunAt();
	SetObjectiveTimer(0);
	bObjectiveCompleted = false;
	if (IsTemporaryObjective(m_objective))
		m_prevObjective = newObj;
	else {
		if (m_objective != newObj)
			SetStoredObjective();
		m_objective = newObj;
	}
	if (newObj == OBJECTIVE_FOLLOW_ROUTE)
		SetFollowRoute(routePoint, routeType);
}

void
CPed::SetObjective(eObjective newObj, CVector dest)
{
	//! MAYBE: a variable of its own is needed for the match
	float guardRadius = 5.0f;
	if (DyingOrDead())
		return;
	if (m_prevObjective == newObj && newObj != OBJECTIVE_NONE)
		return;
	if (m_objective == newObj) {
		switch (newObj) {
		case OBJECTIVE_GOTO_AREA_ANY_MEANS:
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_RUN_TO_AREA:
		case OBJECTIVE_SPRINT_TO_AREA:
			if (m_nextRoutePointPos == dest)
				return;
			break;
		case OBJECTIVE_GUARD_SPOT:
			if (m_vecSpotToGuard == dest)
				return;
			break;
		default: break;
		}
	}
	ClearPointGunAt();
	SetObjectiveTimer(0);
	bObjectiveCompleted = false;
	switch (newObj) {
	case OBJECTIVE_RUN_TO_AREA:
	case OBJECTIVE_SPRINT_TO_AREA: {
		bIsRunning = true;
		m_pNextPathNode = NULL;
		m_nextRoutePointPos = dest;
		m_vecSeekPos = m_nextRoutePointPos;
		m_distanceToCountSeekDone = 0.5f;
		bUsePedNodeSeek = true;
		CVector dist;
		dist = m_nextRoutePointPos - GetPosition();
		dist.z = 0.0f;
		if (dist.MagnitudeSqr() < sq(m_distanceToCountSeekDone))
			return;
		break;
	}
	case OBJECTIVE_GOTO_AREA_ANY_MEANS:
	case OBJECTIVE_GOTO_AREA_ON_FOOT:
	case OBJECTIVE_GOTO_SEAT_ON_FOOT:
	case OBJECTIVE_GOTO_ATM_ON_FOOT:
	case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
	case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
	case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
	case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT: {
		bIsRunning = false;
		m_pNextPathNode = NULL;
		m_nextRoutePointPos = dest;
		m_vecSeekPos = m_nextRoutePointPos;
		m_distanceToCountSeekDone = 0.5f;
		if (newObj == OBJECTIVE_GOTO_SEAT_ON_FOOT) {
			m_distanceToCountSeekDone = m_attractor->GetDistanceToCountSeekDone();
			m_acceptableHeadingOffset = m_attractor->GetAcceptableHeading();
		}
		if (newObj == OBJECTIVE_GOTO_ATM_ON_FOOT) {
			m_distanceToCountSeekDone = m_attractor->GetDistanceToCountSeekDone();
			m_acceptableHeadingOffset = m_attractor->GetAcceptableHeading();
		}
		if (newObj == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT) {
			m_distanceToCountSeekDone = m_attractor->GetDistanceToCountSeekDone();
			m_acceptableHeadingOffset = m_attractor->GetAcceptableHeading();
		}
		if (newObj == OBJECTIVE_GOTO_PIZZA_ON_FOOT) {
			m_distanceToCountSeekDone = m_attractor->GetDistanceToCountSeekDone();
			m_acceptableHeadingOffset = m_attractor->GetAcceptableHeading();
		}
		if (newObj == OBJECTIVE_GOTO_SHELTER_ON_FOOT) {
			bIsRunning = true;
			m_distanceToCountSeekDone = m_attractor->GetDistanceToCountSeekDone();
			m_acceptableHeadingOffset = m_attractor->GetAcceptableHeading();
		}
		if (newObj == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT) {
			bIsRunning = true;
			m_distanceToCountSeekDone = m_attractor->GetDistanceToCountSeekDone();
			m_acceptableHeadingOffset = m_attractor->GetAcceptableHeading();
		}
		bUsePedNodeSeek = false;
		CVector dist;
		dist = m_nextRoutePointPos - GetPosition();
		dist.z = 0.0f;
		if (dist.MagnitudeSqr() < sq(m_distanceToCountSeekDone)) {
			if (newObj != OBJECTIVE_GOTO_SEAT_ON_FOOT && newObj != OBJECTIVE_GOTO_ATM_ON_FOOT &&
				newObj != OBJECTIVE_GOTO_BUS_STOP_ON_FOOT && newObj != OBJECTIVE_GOTO_PIZZA_ON_FOOT &&
				newObj != OBJECTIVE_GOTO_SHELTER_ON_FOOT && newObj != OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT)
				return;
			if (Abs(m_fRotationCur - m_attractorHeading) < m_acceptableHeadingOffset)
				return;
		}
		break;
	}
	case OBJECTIVE_GUARD_SPOT:
		m_vecSpotToGuard = dest;
		m_radiusToGuard = guardRadius;
		SetMoveState(PEDMOVE_STILL);
		break;
	default: break;
	}
	if (IsTemporaryObjective(m_objective))
		m_prevObjective = newObj;
	else {
		if (m_objective != newObj)
			SetStoredObjective();
		m_objective = newObj;
	}
}

void
CPed::SetObjective(eObjective newObj, float heading, const CVector &pos)
{
	if (newObj == OBJECTIVE_GOTO_ATM_ON_FOOT || newObj == OBJECTIVE_GOTO_SEAT_ON_FOOT ||
		newObj == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT || newObj == OBJECTIVE_GOTO_PIZZA_ON_FOOT ||
		newObj == OBJECTIVE_GOTO_SHELTER_ON_FOOT || newObj == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT) {
		ClearPointGunAt();
		SetObjective(newObj, pos);
		m_attractorHeading = heading;
	}
}

void
CPed::ClearObjective()
{
	if (IsPedInControl() || m_nPedState == PED_DRIVING) {
		m_objective = OBJECTIVE_NONE;
		m_pedInObjective = NULL;
		m_carInObjective = NULL;
		if (m_nPedState == PED_DRIVING && m_pMyVehicle) {
			if (m_pMyVehicle->pDriver != this) {
				if ((m_fHealth < 1.0f && !IsPedHeadAbovePos(-0.3f)) || bBodyPartJustCameOff) {
					SetObjective(OBJECTIVE_LEAVE_CAR_AND_DIE, m_pMyVehicle);
					if (!IsPlayer())
						bWanderPathAfterExitingCar = false;
				} else {
					SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
					if (!IsPlayer())
						bWanderPathAfterExitingCar = true;
				}
			}
			m_nLastPedState = PED_NONE;
		} else {
			SetIdle();
			SetMoveState(PEDMOVE_STILL);
		}
	} else {
		bClearObjective = true;
	}
}

void
CPed::ClearLeader()
{
	if (!m_leader)
		return;
	m_leader = NULL;
	if (IsPedInControl()) {
		SetObjective(OBJECTIVE_NONE);
		if (CharCreatedBy == MISSION_CHAR) {
			SetIdle();
		} else {
			SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
		}
	} else if (m_objective != OBJECTIVE_NONE) {
		bClearObjective = true;
	}
}

void
CPed::UpdateFromLeader()
{
	if (CTimer::GetTimeInMilliseconds() <= m_objectiveTimer)
		return;
	if (!m_leader)
		return;
	CVector leaderDist;
	if (!m_leader->bInVehicle || !m_leader->m_pMyVehicle)
		leaderDist = m_leader->GetPosition() - GetPosition();
	else
		leaderDist = m_leader->m_pMyVehicle->GetPosition() - GetPosition();
	if (leaderDist.Magnitude() > 30.0f) {
		if (bWaitForLeaderToComeCloser) {
			if (IsPedInControl()) {
				SetObjective(OBJECTIVE_NONE);
				SetIdle();
				SetMoveState(PEDMOVE_STILL);
			}
			return;
		}
		bWaitForLeaderToComeCloser = true;
	} else
		bWaitForLeaderToComeCloser = false;
	if (IsPedInControl()) {
		if (m_nWaitState == WAITSTATE_PLAYANIM_TAXI)
			WarpPedToNearLeaderOffScreen();
		if (m_leader->m_nPedState == PED_DEAD) {
			SetLeader(NULL);
			SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
			return;
		}
		if (!m_leader->bInVehicle) {
			if (m_leader->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
				if (bInVehicle) {
					if (m_objective != OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT && m_objective != OBJECTIVE_LEAVE_CAR)
						SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
					return;
				}
				if (m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
					RestorePreviousObjective();
					RestorePreviousState();
				}
			}
			if (m_nPedType == PEDTYPE_PROSTITUTE && CharCreatedBy == RANDOM_CHAR) {
				SetLeader(NULL);
				return;
			}
		}
		if (!bInVehicle && m_leader->bInVehicle && m_leader->m_nPedState == PED_DRIVING) {
			if (m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER && m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
				if (m_leader->m_pMyVehicle->m_nNumPassengers < m_leader->m_pMyVehicle->m_nNumMaxPassengers)
					SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_leader->m_pMyVehicle);
			}
		} else if (m_leader->m_objective == OBJECTIVE_NONE ||
			(m_leader->IsPlayer() && m_leader->m_objective == OBJECTIVE_WAIT_ON_FOOT)) {
			if (m_leader->m_nPedState == PED_ATTACK && !bDontFight) {
				CEntity *lookTarget = m_leader->m_pLookTarget;
				if (lookTarget && m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT &&
					lookTarget->GetType() == ENTITY_TYPE_PED && lookTarget != this) {
					SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, lookTarget);
					SetObjectiveTimer(8000);
					SetLookFlag(m_leader->m_pLookTarget, false);
					SetLookTimer(500);
				}
			} else {
				if (IsPedInControl() && m_nPedState != PED_ATTACK) {
					if (m_leader->m_objective == OBJECTIVE_NONE && m_objective == OBJECTIVE_NONE &&
						m_leader->m_nPedState == PED_CHAT && m_nPedState == PED_CHAT)
						SetObjective(OBJECTIVE_NONE);
					else {
						SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, m_leader);
						SetObjectiveTimer(0);
					}
				}
				if (m_nPedState == PED_IDLE && m_leader->IsPlayer() && !bDontFight) {
					if (ScanForThreats() && m_threatEntity) {
						m_pLookTarget = m_threatEntity;
						m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
						TurnBody();
						if (m_attackTimer < CTimer::GetTimeInMilliseconds() && !GetWeapon()->IsTypeMelee()) {
							SetWeaponLockOnTarget(m_threatEntity);
							SetAttack(m_threatEntity);
						}
					}
				}
			}
		} else if (m_objective != m_leader->m_objective) {
			switch (m_leader->m_objective) {
			case OBJECTIVE_HAIL_TAXI:
				m_leader = NULL;
				SetObjective(OBJECTIVE_NONE);
				break;
			case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
			case OBJECTIVE_ENTER_CAR_AS_DRIVER:
				if (m_leader->m_carInObjective) {
					m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 150;
					SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_leader->m_carInObjective);
					CVector dist = GetPosition() - m_leader->m_carInObjective->GetPosition();
					if (dist.MagnitudeSqr() < sq(10.0f)) {
						if (m_leader->GetPedState() == PED_ENTER_CAR || m_leader->GetPedState() == PED_CARJACK) {
							m_carInObjective = m_leader->m_carInObjective;
							SetPedState(PED_SEEK_CAR);
						}
					}
				}
				break;
			case OBJECTIVE_WAIT_ON_FOOT:
			case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
			case OBJECTIVE_WAIT_IN_CAR:
			case OBJECTIVE_FOLLOW_ROUTE:
				SetObjective(m_leader->m_objective);
				m_objectiveTimer = m_leader->m_objectiveTimer;
				break;
			case OBJECTIVE_GUARD_SPOT:
				SetObjective(OBJECTIVE_GUARD_SPOT, CVector(m_leader->m_vecSpotToGuard));
				m_objectiveTimer = m_leader->m_objectiveTimer;
				break;
			case OBJECTIVE_KILL_CHAR_ON_FOOT:
			case OBJECTIVE_KILL_CHAR_ANY_MEANS:
			case OBJECTIVE_GOTO_CHAR_ON_FOOT:
			case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
			case OBJECTIVE_HASSLE_CHAR:
				if (m_leader->m_pedInObjective) {
					SetObjective(m_leader->m_objective, m_leader->m_pedInObjective);
					m_objectiveTimer = m_leader->m_objectiveTimer;
				}
				break;
			case OBJECTIVE_GUARD_ATTACK: break;
			case OBJECTIVE_NONE:
			default:
				SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, m_leader);
				SetObjectiveTimer(0);
				break;
			}
		}
	} else if (bInVehicle) {
		if ((!m_leader->bInVehicle || m_leader->m_nPedState == PED_EXIT_CAR) &&
			m_objective != OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT) {
			switch (m_leader->m_objective) {
			case OBJECTIVE_ENTER_CAR_AS_PASSENGER:
			case OBJECTIVE_ENTER_CAR_AS_DRIVER:
				if (m_pMyVehicle == m_leader->m_pMyVehicle || m_pMyVehicle == m_leader->m_carInObjective)
					break;
				// fall through
			default:
				if (m_pMyVehicle && m_objective != OBJECTIVE_LEAVE_CAR) {
					m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 250;
					SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
				}
				break;
			}
		}
	}
}

void
CPed::RestorePreviousObjective()
{
	if (m_objective == OBJECTIVE_NONE)
		return;
	if (m_objective != OBJECTIVE_LEAVE_CAR && m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER &&
		m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		if (m_nPedState != PED_CARJACK)
			m_pedInObjective = NULL;
	}
	if (m_objective == OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT) {
		m_objective = OBJECTIVE_NONE;
		if (m_pMyVehicle)
			SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
	} else {
		m_objective = m_prevObjective;
		m_prevObjective = OBJECTIVE_NONE;
	}
	bObjectiveCompleted = false;
}

void
CPed::ProcessObjective()
{
	if (bClearObjective && (IsPedInControl() || GetPedState() == PED_DRIVING)) {
		ClearObjective();
		bClearObjective = false;
	}
	UpdateFromLeader();
	CVector distWithTarget;
	CVector targetCarOrHisPos;
	CVector carOrOurPos;
	if (GetObjective() != OBJECTIVE_NONE && (IsPedInControl() || GetPedState() == PED_DRIVING)) {
		if (bInVehicle) {
			if (m_pMyVehicle) {
				carOrOurPos = m_pMyVehicle->GetPosition();
			} else {
				bInVehicle = false;
				return;
			}
		} else {
			carOrOurPos = GetPosition();
		}
		if (m_pedInObjective) {
			if (m_pedInObjective->bInVehicle && m_pedInObjective->GetPedState() != PED_DRAG_FROM_CAR &&
				m_pedInObjective->m_pMyVehicle) {
				targetCarOrHisPos = m_pedInObjective->m_pMyVehicle->GetPosition();
			} else {
				targetCarOrHisPos = m_pedInObjective->GetPosition();
			}
			distWithTarget = targetCarOrHisPos - carOrOurPos;
		} else if (m_carInObjective) {
			targetCarOrHisPos = m_carInObjective->GetPosition();
			distWithTarget = targetCarOrHisPos - carOrOurPos;
		}
		switch (GetObjective()) {
		case OBJECTIVE_NONE: break;
		case OBJECTIVE_DESTROY_OBJECT:
			if (m_pPointGunAt) {
				if (m_nPedState != PED_ATTACK)
					SetAttack(m_pPointGunAt);
			} else {
				SetScriptObjectiveCompleted(true);
				RestorePreviousObjective();
			}
			break;
		case OBJECTIVE_STEAL_ANY_CAR:
		case OBJECTIVE_STEAL_ANY_MISSION_CAR: {
			if (bInVehicle) {
				SetScriptObjectiveCompleted(true);
				RestorePreviousObjective();
			} else if (m_carJackTimer < CTimer::GetTimeInMilliseconds()) {
				CVehicle *carToSteal = NULL;
				float closestCarDist = nEnterCarRangeMultiplier * ENTER_CAR_MAX_DIST;
				CVector vehDistVec;
				int16 lastVehicle;
				CEntity *vehicles[8];
				CWorld::FindObjectsInRange(CVector(GetPosition()), closestCarDist, true, &lastVehicle, 6, vehicles,
					false, true, false, false, false);
				for (int16 i = 0; i < lastVehicle; i++) {
					CVehicle *nearVeh = (CVehicle *)vehicles[i];
					if (GetObjective() != OBJECTIVE_STEAL_ANY_MISSION_CAR &&
						nearVeh->VehicleCreatedBy == MISSION_VEHICLE)
						continue;
					if (nearVeh->m_vecMoveSpeed.Magnitude() > 0.1f)
						continue;
					if (nearVeh->CanPedOpenLocks(this)) {
						vehDistVec = GetPosition() - nearVeh->GetPosition();
						float vehDist = vehDistVec.Magnitude();
						if (vehDist < closestCarDist) {
							closestCarDist = vehDist;
							carToSteal = nearVeh;
						}
					}
				}
				if (carToSteal == NULL) {
					RestorePreviousObjective();
					RestorePreviousState();
				} else {
					SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, carToSteal);
					m_carJackTimer = CTimer::GetTimeInMilliseconds() + 5000;
				}
			}
			break;
		}
		case OBJECTIVE_HAIL_TAXI:
			if (!RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_HAILTAXI) &&
				CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
				Say(SOUND_PED_TAXI_WAIT);
				CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HAILTAXI, 4.0f);
				m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 2000;
			}
			break;
		case OBJECTIVE_WAIT_IN_CAR:
			if (!bInVehicle) {
				m_objective = OBJECTIVE_NONE;
				break;
			}
			SetPedState(PED_DRIVING);
			break;
		case OBJECTIVE_WAIT_ON_FOOT:
			if (GetPedState() == PED_DRIVING)
				m_objective = OBJECTIVE_NONE;
			else {
				SetIdle();
				if (m_attractor) {
					if (m_objectiveTimer && CTimer::GetTimeInMilliseconds() > m_objectiveTimer) {
						GetPedAttractorManager()->BroadcastDeparture(this, m_attractor);
						m_objectiveTimer = 0;
					}
				} else {
					m_objective = OBJECTIVE_NONE;
					SetMoveState(PEDMOVE_STILL);
				}
			}
			break;
		case OBJECTIVE_WAIT_ON_FOOT_FOR_COP:
			if (!m_pedInObjective) {
				m_objective = OBJECTIVE_NONE;
				SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
			} else if (m_pedInObjective->m_nPedType == PEDTYPE_COP && m_pedInObjective->m_nPedState == PED_DEAD) {
				m_objective = OBJECTIVE_NONE;
				SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
				m_pedInObjective = NULL;
			}
			break;
		case OBJECTIVE_WAIT_ON_FOOT_AT_SHELTER:
			SetIdle();
			if (m_attractor && CWeather::Rain < 0.2f && CWeather::Snow < 0.2f)
				GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
			break;
		case OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN: {
			SetIdle();
			CVehicle *pIceCreamVan = GetPedAttractorManager()->GetIceCreamVanForEffect(m_attractor->GetEffect());
			if (m_attractor && m_nWaitState != WAITSTATE_PLAYANIM_CHAT && pIceCreamVan && pIceCreamVan->pDriver &&
				pIceCreamVan->pDriver->IsPlayer()) {
				int time = 5000;
				SetWaitState(WAITSTATE_PLAYANIM_CHAT, &time);
				break;
			}
			if (!m_attractor)
				break;
			CVehicle *pVan = GetPedAttractorManager()->GetIceCreamVanForEffect(m_attractor->GetEffect());
			if (!pVan)
				break;
			if (pVan->m_fDistanceTravelled > CTimer::GetTimeStep() * (5.0f * 0.01f)) {
				GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
				break;
			}
			if (!pVan->pDriver || !pVan->pDriver->IsPlayer() ||
				(pVan->pDriver &&
					(pVan->pDriver->GetPedState() == PED_ARRESTED || pVan->pDriver->GetPedState() == PED_DEAD))) {
				GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
				break;
			}
			if (!pVan->m_bSirenOrAlarm) {
				GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
				return; // Why?
			}
			if (pVan->GetStatus() == STATUS_WRECKED) {
				GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
				return; // Why?
			}
			break;
		}
		case OBJECTIVE_WAIT_ON_FOOT_AT_BUS_STOP:
			SetIdle();
			if (m_attractor) {
				int32 xstart = Max(CWorld::GetSectorIndex(GetPosition().x - 10.0f), 0);
				int32 ystart = Max(CWorld::GetSectorIndex(GetPosition().y - 10.0f), 0);
				int32 xend = Min(CWorld::GetSectorIndex(GetPosition().x + 10.0f), NUMSECTORS_X - 1);
				int32 yend = Min(CWorld::GetSectorIndex(GetPosition().y + 10.0f), NUMSECTORS_Y - 1);
				CVehicle *pBus = NULL;
				float minDistance = SQR(10.0f);
				for (int y = ystart; y <= yend; y++) {
					for (int x = xstart; x <= xend; x++) {
						CSector *s = CWorld::GetSector(x, y);
						for (CPtrNode *pNode = s->m_lists[ENTITYLIST_VEHICLES].first; pNode != NULL;) {
							CEntity *pEntity = (CEntity *)pNode->item;
							pNode = pNode->next;
							if (pEntity->GetType() == ENTITY_TYPE_VEHICLE) {
								CVehicle *pVehicle = (CVehicle *)pEntity;
								if (pVehicle->bIsBus && pVehicle->GetMoveSpeed().MagnitudeSqr() < SQR(0.005f)) {
									float distanceSq = (GetPosition() - pVehicle->GetPosition()).MagnitudeSqr();
									if (distanceSq < minDistance) {
										minDistance = distanceSq;
										pBus = pVehicle;
									}
								}
							}
						}
					}
				}
				if (pBus) {
					if (pBus->m_nNumPassengers < pBus->m_nNumMaxPassengers - 1) {
						GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
						SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, pBus);
						bDontDragMeOutCar = true;
						bRemoveMeWhenIGotIntoCar = true;
						CPlayerPed *player = FindPlayerPed();
						if (pBus->IsPassenger(player) || pBus->IsDriver(player))
							bCollectBusFare = true;
					} else {
						SetObjective(OBJECTIVE_WAIT_ON_FOOT);
					}
				}
			}
			break;
		case OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE:
			if (m_leaveCarTimer >= CTimer::GetTimeInMilliseconds())
				break;
			if (bInVehicle && m_pMyVehicle) {
				SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
				bFleeAfterExitingCar = true;
			} else if (m_nPedState != PED_FLEE_POS) {
				CVector2D fleePos = GetPosition();
				SetFlee(fleePos, 10000);
				bUsePedNodeSeek = true;
				m_pNextPathNode = NULL;
			}
			break;
		case OBJECTIVE_BUY_ICE_CREAM:
			if (m_carInObjective) {
				if (m_nPedState != PED_BUY_ICECREAM && m_nPedState != PED_FLEE_ENTITY && m_nPedState != PED_CHAT)
					SetSeekCar(m_carInObjective, 0);
			}
			break;
		case OBJECTIVE_SOLICIT_VEHICLE:
			if (m_carInObjective) {
				if (CTimer::GetTimeInMilliseconds() < m_objectiveTimer) {
					if (m_nPedState != PED_SOLICIT && m_nPedState != PED_FLEE_ENTITY)
						SetSeekCar(m_carInObjective, 0);
				} else if (!bInVehicle) {
					SetObjective(OBJECTIVE_NONE);
					SetWanderPath(CGeneral::GetRandomNumber() & 7);
					m_objectiveTimer = CTimer::GetTimeInMilliseconds() + 10000;
					if (IsPedInControl())
						m_pMyVehicle = NULL;
				}
			} else {
				RestorePreviousObjective();
				RestorePreviousState();
				if (IsPedInControl())
					m_pMyVehicle = NULL;
			}
			break;
		case OBJECTIVE_SOLICIT_FOOT:
			if (m_pedInObjective) {
				if (m_objectiveTimer < CTimer::GetTimeInMilliseconds())
					SetScriptObjectiveCompleted(true);
			} else {
				SetScriptObjectiveCompleted(true);
			}
			break;
		case OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT: SetPedState(PED_DRIVING); break;
		case OBJECTIVE_FOLLOW_ROUTE:
			if (!HaveReachedNextPointOnRoute(1.0f)) {
				SetSeek(m_nextRoutePointPos, 0.8f);
			} else {
				m_nextRoutePointPos = CRouteNode::GetPointPosition(GetNextPointOnRoute());
			}
			break;
		case OBJECTIVE_ENTER_CAR_AS_PASSENGER: {
			if (m_carInObjective) {
				if (!bInVehicle && m_carInObjective->m_nNumPassengers >= m_carInObjective->m_nNumMaxPassengers) {
					RestorePreviousObjective();
					RestorePreviousState();
					if (IsPedInControl())
						m_pMyVehicle = NULL;
					break;
				}
				if (m_prevObjective == OBJECTIVE_HAIL_TAXI && !((CAutomobile *)m_carInObjective)->bTaxiLight) {
					RestorePreviousObjective();
					ClearObjective();
					SetWanderPath(CGeneral::GetRandomNumber() & 7);
					bIsRunning = false;
					break;
				}
				if (m_objectiveTimer && m_objectiveTimer < CTimer::GetTimeInMilliseconds()) {
					if (GetPedState() != PED_ENTER_CAR && GetPedState() != PED_CARJACK) {
						bool foundSeat = false;
						// bit 9: must not sit in front, bit 10: must not sit in the back
						if (!bNotAllowedToSitInFront && !m_carInObjective->pPassengers[0] &&
							!(m_carInObjective->m_nGettingInFlags & CAR_DOOR_FLAG_RF)) {
							m_vehDoor = CAR_DOOR_RF;
							foundSeat = true;
						} else if (!bOnlyAllowedToSitInFront) {
							if (!m_carInObjective->pPassengers[1] &&
								!(m_carInObjective->m_nGettingInFlags & CAR_DOOR_FLAG_LR)) {
								m_vehDoor = CAR_DOOR_LR;
								foundSeat = true;
							} else if (!m_carInObjective->pPassengers[2] &&
								!(m_carInObjective->m_nGettingInFlags & CAR_DOOR_FLAG_RR)) {
								m_vehDoor = CAR_DOOR_RR;
								foundSeat = true;
							}
						}
						for (int i = 2; i < m_carInObjective->m_nNumMaxPassengers; ++i) {
							if (!m_carInObjective->pPassengers[i] &&
								!(m_carInObjective->m_nGettingInFlags & CAR_DOOR_FLAG_RF)) {
								m_vehDoor = CAR_DOOR_RF;
								foundSeat = true;
							}
						}
						if (foundSeat) {
							CVector doorPos;
							doorPos = GetPositionToOpenCarDoor(m_carInObjective, m_vehDoor, this);
							SetPosition(doorPos);
							SetEnterCar(m_carInObjective, m_vehDoor);
						}
					}
					m_objectiveTimer = 0;
				}
			}
			// fall through
		}
		case OBJECTIVE_ENTER_CAR_AS_DRIVER: {
			if (m_carInObjective && !bInVehicle) {
				if (m_carInObjective->Is6())
					break;
				if (m_leaveCarTimer > CTimer::GetTimeInMilliseconds()) {
					SetMoveState(PEDMOVE_STILL);
					break;
				}
				if (IsPedInControl()) {
					if (m_prevObjective == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
						if (distWithTarget.Magnitude() < 20.0f) {
							RestorePreviousObjective();
							RestorePreviousState();
							return;
						}
						if (GetObjective() == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
							if (m_carInObjective->pDriver && !IsPlayer()) {
								if (m_carInObjective->pDriver->GetObjective() == OBJECTIVE_KILL_CHAR_ANY_MEANS &&
									m_carInObjective->pDriver != m_pedInObjective) {
									SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_carInObjective);
									m_carInObjective->bIsBeingCarJacked = false;
								}
							}
						}
					} else if (m_carInObjective && m_carInObjective->pDriver &&
						GetObjective() != OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
						if (m_carInObjective->pDriver->m_nPedType == m_nPedType &&
							(CharCreatedBy != MISSION_CHAR ||
								m_carInObjective->pDriver->CharCreatedBy != RANDOM_CHAR)) {
							SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_carInObjective);
							m_carInObjective->bIsBeingCarJacked = false;
						}
					}
					if (m_carInObjective->IsUpsideDown() && m_carInObjective->GetVehicleType() != VEHICLE_TYPE_BIKE) {
						RestorePreviousObjective();
						RestorePreviousState();
						return;
					}
					if (m_carInObjective->GetVehicleType() == VEHICLE_TYPE_BOAT && GetPedState() != PED_SEEK_IN_BOAT) {
						SetSeekBoatPosition(m_carInObjective);
					} else {
						if (GetPedState() != PED_SEEK_CAR)
							SetSeekCar(m_carInObjective, 0);
					}
					if (GetMoveState() == PEDMOVE_STILL && !bVehEnterDoorIsBlocked)
						SetMoveState(PEDMOVE_RUN);
					if (m_carInObjective && m_carInObjective->m_fHealth > 0.0f) {
						distWithTarget = m_carInObjective->GetPosition() - GetPosition();
						if (!bInVehicle) {
							if (distWithTarget.Magnitude() > nEnterCarRangeMultiplier * ENTER_CAR_MAX_DIST) {
								if (!m_carInObjective->pDriver && !m_carInObjective->GetIsOnScreen() &&
									!GetIsOnScreen())
									WarpPedToNearEntityOffScreen(m_carInObjective);
								if (CharCreatedBy == MISSION_CHAR && m_prevObjective != OBJECTIVE_KILL_CHAR_ANY_MEANS &&
									(!IsPlayer() || CPad::GetPad(0)->ArePlayerControlsDisabled())) {
									SetIdle();
									SetMoveState(PEDMOVE_STILL);
								} else {
									DebugPrintf("HERE\n");
									RestorePreviousObjective();
									RestorePreviousState();
									if (IsPedInControl())
										m_pMyVehicle = NULL;
								}
							}
						}
					} else if (!bInVehicle) {
						DebugPrintf("Car no longer exists\n");
						RestorePreviousObjective();
						RestorePreviousState();
						if (IsPedInControl())
							m_pMyVehicle = NULL;
					}
				}
			} else if (bInVehicle && m_pMyVehicle != m_carInObjective) {
				SetExitCar(m_pMyVehicle, 0);
			} else {
				bObjectiveCompleted = true;
				SetScriptObjectiveCompleted(true);
				RestorePreviousState();
			}
			break;
		}
		case OBJECTIVE_FLEE_CAR:
			if (!bInVehicle) {
				if (m_nPedState != PED_FLEE_ENTITY && m_pMyVehicle) {
					RestorePreviousObjective();
					SetFlee(m_pMyVehicle, 6000);
				}
				break;
			}
			// fall through
		case OBJECTIVE_LEAVE_CAR:
			if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
				CPlayerPed *player = FindPlayerPed();
				if (m_pMyVehicle &&
					((bInVehicle && (player != this || !CPad::GetPad(0)->GetAccelerate())) ||
						(player->m_pMyVehicle && player->m_pMyVehicle->pDriver != player))) {
					if (m_nPedState != PED_EXIT_CAR && m_nPedState != PED_DRAG_FROM_CAR &&
						m_nPedState != PED_EXIT_TRAIN &&
						(m_nPedType != PEDTYPE_COP || m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT ||
							m_pMyVehicle->m_vecMoveSpeed.MagnitudeSqr2D() < SQR(0.005f))) {
						if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_TRAIN)
							SetExitTrain(m_pMyVehicle);
						else if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT)
							SetExitBoat(m_pMyVehicle);
						else
							SetExitCar(m_pMyVehicle, 0);
					}
				} else {
					RestorePreviousObjective();
				}
			}
			if (CTheScripts::IsPlayerOnAMission() && FindPlayerVehicle() && FindPlayerVehicle()->IsPassenger(this)) {
				if (m_leaveCarTimer != 0)
					m_leaveCarTimer = 0;
			}
			break;
		case OBJECTIVE_LEAVE_CAR_AND_DIE: {
			if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
				if (bInVehicle && m_pMyVehicle) {
					if (m_nPedState != PED_EXIT_CAR && m_nPedState != PED_DRAG_FROM_CAR &&
						m_nPedState != PED_EXIT_TRAIN) {
						if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_TRAIN)
							SetExitTrain(m_pMyVehicle);
						else if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT)
							SetExitBoat(m_pMyVehicle);
						else if (m_pMyVehicle->bIsBus)
							SetExitCar(m_pMyVehicle, 0);
						else {
							eCarNodes doorNode = CAR_DOOR_LF;
							if (m_pMyVehicle->pDriver != this) {
								if (m_pMyVehicle->pPassengers[0] == this) {
									doorNode = CAR_DOOR_RF;
								} else if (m_pMyVehicle->pPassengers[1] == this) {
									doorNode = CAR_DOOR_LR;
								} else if (m_pMyVehicle->pPassengers[2] == this) {
									doorNode = CAR_DOOR_RR;
								}
							}
							SetBeingDraggedFromCar(m_pMyVehicle, doorNode, false);
						}
					}
				}
			}
			break;
		}
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE:
		case OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS: {
			if (bInVehicle == true && m_pMyVehicle) {
				if (GetPedState() == PED_DRIVING)
					SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
			} else if (GetPedState() != PED_FLEE_ENTITY) {
				if (GetObjective() == OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS)
					SetFlee(m_pedInObjective, 0);
				else
					SetFlee(m_pedInObjective, 6000);
				bUsePedNodeSeek = true;
				m_pNextPathNode = NULL;
				if (m_pedStats == CPedStats::ms_apPedStats[PEDSTAT_COWARD])
					bMakeFleeScream = true;
			}
			break;
		}
		case OBJECTIVE_GUARD_ATTACK: {
			if (m_pedInObjective) {
				SetLookFlag(m_pedInObjective, true);
				m_pLookTarget = m_pedInObjective;
				m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
				m_lookTimer = m_attackTimer;
				TurnBody();
				float distWithTargetSc = distWithTarget.Magnitude();
				if (distWithTargetSc < 20.0f) {
					if (m_attackTimer < CTimer::GetTimeInMilliseconds()) {
						if (m_nPedState == PED_SEEK_ENTITY || distWithTargetSc < 2.0f) {
							SetAttack(m_pedInObjective);
							SetShootTimer(CGeneral::GetRandomNumberInRange(500, 1500));
						} else {
							SetSeek(m_pedInObjective, 1.0f);
						}
						SetAttackTimer(1000);
					}
				} else {
					RestorePreviousObjective();
				}
			} else {
				RestorePreviousObjective();
			}
			break;
		}
		case OBJECTIVE_GUARD_SPOT: {
			distWithTarget = m_vecSpotToGuard - GetPosition();
			if (m_pedInObjective) {
				SetLookFlag(m_pedInObjective, true);
				m_pLookTarget = m_pedInObjective;
				m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
				TurnBody();
			}
			float distWithTargetSc = distWithTarget.Magnitude();
			if (distWithTargetSc > 2.0f * m_radiusToGuard) {
				SetSeek(m_vecSpotToGuard, m_radiusToGuard);
			} else {
				if (!m_pedInObjective || m_pedInObjective->GetPedState() == PED_DEAD) {
					if (CTimer::GetTimeInMilliseconds() > m_lookTimer) {
						int threatType = ScanForThreats();
						SetLookTimer(CGeneral::GetRandomNumberInRange(500, 1500));
						if (threatType == PED_FLAG_GUN || (threatType == PED_FLAG_EXPLOSION && m_threatEntity) ||
							m_threatEntity) {
							if (m_threatEntity->GetType() == ENTITY_TYPE_PED)
								SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, m_threatEntity);
						}
					}
				} else if (distWithTargetSc > m_radiusToGuard)
					SetSeek(m_vecSpotToGuard, m_radiusToGuard);
				else
					SetIdle();
			}
			break;
		}
		case OBJECTIVE_GOTO_AREA_ANY_MEANS: {
			distWithTarget = m_nextRoutePointPos - GetPosition();
			distWithTarget.z = 0.0f;
			if (bInVehicle == true && m_pMyVehicle) {
				CCarAI::GetCarToGoToCoors(m_pMyVehicle, &m_nextRoutePointPos);
				CCarCtrl::RegisterVehicleOfInterest(m_pMyVehicle);
				if (distWithTarget.MagnitudeSqr() < SQR(20.0f)) {
					m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
					ForceStoredObjective(OBJECTIVE_GOTO_AREA_ANY_MEANS);
					SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
				}
				break;
			}
			if (distWithTarget.Magnitude() > ENTER_CAR_MAX_DIST) {
				if (!m_pMyVehicle) {
					float closestVehDist = SQR(60.0f);
					int16 lastVehicle;
					CEntity *vehicles[8];
					CVector vehDistVec;
					//! @bug probably: 25.0f looks like a forgotten setting, all other places use 50.0f
					//! (ENTER_CAR_MAX_DIST)
					CWorld::FindObjectsInRange(CVector(GetPosition()), 25.0f, true, &lastVehicle, 6, vehicles, false,
						true, false, false, false);
					CVehicle *foundVeh = NULL;
					for (int16 i = 0; i < lastVehicle; i++) {
						CVehicle *nearVeh = (CVehicle *)vehicles[i];
						/*
						Not used.
						CVector vehSpeed = nearVeh->GetSpeed();
						CVector ourSpeed = GetSpeed();
						*/
						vehDistVec = nearVeh->GetPosition() - GetPosition();
						if (vehDistVec.MagnitudeSqr() < closestVehDist && m_pedInObjective->m_pMyVehicle != nearVeh) {
							foundVeh = nearVeh;
							closestVehDist = vehDistVec.MagnitudeSqr();
						}
					}
					m_pMyVehicle = foundVeh;
					if (m_pMyVehicle) {
						m_pMyVehicle->RegisterReference((CEntity **)&m_pMyVehicle);
						m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
						SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
					}
				} else {
					m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
				}
				break;
			}
			// fall through
		}
		case OBJECTIVE_GOTO_SEAT_ON_FOOT:
		case OBJECTIVE_GOTO_ATM_ON_FOOT:
		case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
		case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
		case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
		case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT:
			if (m_objectiveTimer < CTimer::GetTimeInMilliseconds()) {
				m_objectiveTimer = 0;
				if (m_attractor)
					GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
			} else {
				distWithTarget = m_nextRoutePointPos - GetPosition();
				distWithTarget.z = 0.0f;
				if (GetObjective() == OBJECTIVE_GOTO_SHELTER_ON_FOOT) {
					if (GetMoveState() == PEDMOVE_RUN && distWithTarget.MagnitudeSqr() < SQR(2.0f)) {
						SetMoveState(PEDMOVE_WALK);
						bIsRunning = false;
					}
					if (CWeather::Rain < 0.2f && CWeather::Snow < 0.2f && m_attractor) {
						GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
						return;
					}
				} else if (GetObjective() == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT) {
					if (GetMoveState() == PEDMOVE_RUN && distWithTarget.MagnitudeSqr() < SQR(4.0f)) {
						SetMoveState(PEDMOVE_WALK);
						bIsRunning = false;
					}
					CVehicle *pIceCreamVan =
						GetPedAttractorManager()->GetIceCreamVanForEffect(m_attractor->GetEffect());
					if (pIceCreamVan) {
						if (pIceCreamVan->m_fDistanceTravelled > CTimer::GetTimeStep() * (5.0f * 0.01f)) {
							GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
							return;
						}
						if (!pIceCreamVan->pDriver || !pIceCreamVan->pDriver->IsPlayer() ||
							(pIceCreamVan->pDriver &&
								(pIceCreamVan->pDriver->GetPedState() == PED_ARRESTED ||
									pIceCreamVan->pDriver->GetPedState() == PED_DEAD))) {
							GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
							return;
						}
						if (!pIceCreamVan->m_bSirenOrAlarm) {
							GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
							return;
						}
						if (pIceCreamVan->GetStatus() == STATUS_WRECKED) {
							GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
							return;
						}
					}
				}
				if (distWithTarget.MagnitudeSqr() <= SQR(m_distanceToCountSeekDone)) {
					if (!bReachedAttractorHeadingTarget) {
						float fHeadingDistance = m_fRotationCur - m_attractorHeading;
						float fSinHeading = Sin(fHeadingDistance);
						if (fSinHeading > 0.0f) {
							float fCosHeading = Cos(fHeadingDistance);
							if (fCosHeading > 0.0f)
								m_attractorHeading = m_fRotationCur - Asin(fSinHeading);
							else
								m_attractorHeading = m_fRotationCur - Acos(fCosHeading);
						} else if (fSinHeading <= 0.0f) {
							float fCosHeading = Cos(fHeadingDistance);
							if (fCosHeading > 0.0f)
								m_attractorHeading = m_fRotationCur - Asin(fSinHeading);
							else
								m_attractorHeading = m_fRotationCur + Acos(fCosHeading);
						}
						m_fRotationDest = m_attractorHeading;
						m_headingRate = 3.5f;
						bReachedAttractorHeadingTarget = true;
						bTurnedAroundOnAttractor = false;
					}
					if (Abs(m_fRotationCur - m_attractorHeading) < m_acceptableHeadingOffset ||
						Abs(m_fRotationCur - m_attractorHeading + TWOPI) < m_acceptableHeadingOffset ||
						Abs(m_fRotationCur - m_attractorHeading - TWOPI) < m_acceptableHeadingOffset) {
						m_fRotationDest = m_fRotationCur;
						bReachedAttractorHeadingTarget = false;
						bObjectiveCompleted = true;
						SetScriptObjectiveCompleted(true);
						RestoreHeadingRate();
						GetPedAttractorManager()->BroadcastArrival(this, m_attractor);
						if (GetPedAttractorManager()->IsAtHeadOfQueue(this, m_attractor)) {
							if (GetObjective() == OBJECTIVE_GOTO_SEAT_ON_FOOT) {
								if (bTurnedAroundOnAttractor) {
									ClearObjective();
									SetWaitState(WAITSTATE_SIT_DOWN_RVRS, 0);
								} else {
									ClearObjective();
									SetWaitState(WAITSTATE_SIT_DOWN, 0);
								}
							} else if (GetObjective() == OBJECTIVE_GOTO_ATM_ON_FOOT) {
								ClearObjective();
								SetWaitState(WAITSTATE_USE_ATM, 0);
							} else if (GetObjective() == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT) {
								ClearObjective();
								SetObjective(OBJECTIVE_WAIT_ON_FOOT_AT_BUS_STOP);
							} else if (GetObjective() == OBJECTIVE_GOTO_PIZZA_ON_FOOT) {
								ClearObjective();
								m_prevObjective = OBJECTIVE_NONE;
								SetObjective(OBJECTIVE_WAIT_ON_FOOT);
								float waitTime = m_attractor->GetHeadOfQueueWaitTime();
								m_objectiveTimer = CTimer::GetTimeInMilliseconds() + waitTime;
							} else if (GetObjective() == OBJECTIVE_GOTO_SHELTER_ON_FOOT) {
								m_prevObjective = OBJECTIVE_NONE;
								SetObjective(OBJECTIVE_WAIT_ON_FOOT_AT_SHELTER);
							} else if (GetObjective() == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT) {
								m_prevObjective = OBJECTIVE_NONE;
								SetObjective(OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN);
							}
						} else {
							m_prevObjective = OBJECTIVE_NONE;
							SetObjective(OBJECTIVE_WAIT_ON_FOOT);
							m_objectiveTimer = 0;
						}
					} else
						SetMoveState(PEDMOVE_STILL);
				} else if (CTimer::GetTimeInMilliseconds() > m_nPedStateTimer || GetPedState() != PED_SEEK_POS) {
					m_vecSeekPos = m_nextRoutePointPos;
					SetSeek(m_vecSeekPos, m_distanceToCountSeekDone);
				}
			}
			return;
		case OBJECTIVE_GOTO_AREA_ON_FOOT:
		case OBJECTIVE_RUN_TO_AREA:
		case OBJECTIVE_SPRINT_TO_AREA: {
			if (bInVehicle == true && m_pMyVehicle) {
				SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
			} else {
				distWithTarget = m_nextRoutePointPos - GetPosition();
				distWithTarget.z = 0.0f;
				if (distWithTarget.MagnitudeSqr() > SQR(m_distanceToCountSeekDone)) {
					if (CTimer::GetTimeInMilliseconds() > m_nPedStateTimer || GetPedState() != PED_SEEK_POS) {
						if (bUsePedNodeSeek) {
							CVector bestCoords(0.0f, 0.0f, 0.0f);
							m_vecSeekPos = m_nextRoutePointPos;
							if (!m_pNextPathNode) {
								bool found = FindBestCoordsFromNodes(m_vecSeekPos, &bestCoords);
								if (m_pNextPathNode) {
									// Because it already does that if it finds better coords.
									if (!found)
										bestCoords =
											CPathFind::TakeWidthIntoAccountForWandering(m_pNextPathNode, m_randomSeed);
									if ((bestCoords - GetPosition()).Magnitude2D() < m_distanceToCountSeekDone) {
										m_pNextPathNode = NULL;
										bUsePedNodeSeek = false;
									}
								}
							}
							if (m_pNextPathNode)
								m_vecSeekPos =
									CPathFind::TakeWidthIntoAccountForWandering(m_pNextPathNode, m_randomSeed);
						}
						SetSeek(m_vecSeekPos, m_distanceToCountSeekDone);
					}
				} else {
					bObjectiveCompleted = true;
					SetScriptObjectiveCompleted(true);
					SetMoveState(PEDMOVE_STILL);
				}
			}
			break;
		}
		case OBJECTIVE_KILL_CHAR_ANY_MEANS: {
			if (m_pedInObjective) {
				if (m_pedInObjective->IsPlayer() && CharCreatedBy != MISSION_CHAR && m_nPedType != PEDTYPE_COP &&
					FindPlayerPed()->m_Wanted.m_CurrentCops != 0 && !bKindaStayInSamePlace) {
					SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
					break;
				}
				if (bInVehicle == true && m_pMyVehicle) {
					if (distWithTarget.Magnitude() < 20.0f &&
						m_pMyVehicle->m_vecMoveSpeed.MagnitudeSqr() < SQR(0.02f)) {
						if (!m_pedInObjective->bInVehicle ||
							(m_pedInObjective->bInVehicle && m_pedInObjective->m_pMyVehicle->CanPedExitCar(false))) {
							m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
							m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
							SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
						}
					} else {
						if (((m_pMyVehicle->pDriver == this && m_pMyVehicle->AutoPilot.m_nCarMission == MISSION_NONE) ||
								m_pMyVehicle->AutoPilot.m_nCarMission == MISSION_CRUISE) &&
							!m_pMyVehicle->m_nGettingInFlags) {
							m_pMyVehicle->SetStatus(STATUS_PHYSICS);
							m_pMyVehicle->AutoPilot.m_nPrevRouteNode = 0;
							if (m_nPedType == PEDTYPE_COP) {
								m_pMyVehicle->AutoPilot.m_nCruiseSpeed =
									(m_pMyVehicle->pHandling->Transmission.fMaxCruiseVelocity *
										GAME_SPEED_TO_CARAI_SPEED) *
									(CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.GetWantedLevel() * 0.1f +
										0.6f);
								m_pMyVehicle->AutoPilot.m_nCarMission = CCarAI::FindPoliceCarMissionForWantedLevel();
							} else {
								m_pMyVehicle->AutoPilot.m_nCruiseSpeed =
									m_pMyVehicle->pHandling->Transmission.fMaxCruiseVelocity *
									(0.8f * GAME_SPEED_TO_CARAI_SPEED);
								m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_FARAWAY;
							}
							m_pMyVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
						}
					}
					break;
				}
				if (distWithTarget.Magnitude() > ENTER_CAR_MAX_DIST && !bKindaStayInSamePlace) {
					if (!m_pMyVehicle) {
						float closestVehDist = 60.0f;
						int16 lastVehicle;
						CEntity *vehicles[8];
						CVector vehDistVec;
						CWorld::FindObjectsInRange(CVector(GetPosition()), ENTER_CAR_MAX_DIST, true, &lastVehicle, 6,
							vehicles, false, true, false, false, false);
						CVehicle *foundVeh = NULL;
						for (int16 i = 0; i < lastVehicle; i++) {
							CVehicle *nearVeh = (CVehicle *)vehicles[i];
							/*
							Not used.
							CVector vehSpeed = nearVeh->GetSpeed();
							CVector ourSpeed = GetSpeed();
							*/
							vehDistVec = nearVeh->GetPosition() - GetPosition();
							if (Sqrt(vehDistVec.MagnitudeSqr()) < closestVehDist &&
								m_pedInObjective->m_pMyVehicle != nearVeh && nearVeh->CanPedOpenLocks(this) &&
								nearVeh->m_fHealth > 250.0f) {
								foundVeh = nearVeh;
								closestVehDist = Sqrt(vehDistVec.MagnitudeSqr());
							}
						}
						m_pMyVehicle = foundVeh;
						if (m_pMyVehicle) {
							m_pMyVehicle->RegisterReference((CEntity **)&m_pMyVehicle);
							m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
							SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
						} else {
							if (!GetIsOnScreen()) {
								CZoneInfo zoneInfo;
								CVector ourPos = GetPosition();
								int closestNode = gpThePaths->FindNodeClosestToCoors(
									ourPos, PATH_CAR, 20.0f, false, false, false, false);
								if (closestNode >= 0) {
									int16 colliding;
									CWorld::FindObjectsKindaColliding(
										gpThePaths->m_pathNodes[closestNode].GetPosition(), 10.0f, true, &colliding, 2,
										NULL, false, true, true, false, false);
									if (!colliding) {
										int32 chosenCarClass;
										gpTheZones->GetZoneInfoForTimeOfDay(&ourPos, &zoneInfo);
										int chosenModel = CCarCtrl::ChooseModel(&zoneInfo, &chosenCarClass);
										CVehicle *newVeh = NULL;
										if (chosenModel != -1) {
											if (CModelInfo::IsBikeModel(chosenModel)) {
												newVeh = new CBike(chosenModel, RANDOM_VEHICLE);
											} else {
												newVeh = new CAutomobile(chosenModel, RANDOM_VEHICLE);
											}
										}
										if (newVeh) {
											CVector nodePos;
											gpThePaths->m_pathNodes[closestNode].GetPosition(nodePos);
											newVeh->SetPosition(nodePos + CVector(0.0f, 0.0f, 4.0f));
											newVeh->SetOrientation(0.0f, 0.0f, DEGTORAD(200.0f));
											newVeh->SetStatus(STATUS_ABANDONED);
											newVeh->m_nDoorLock = CARLOCK_UNLOCKED;
											CWorld::Add(newVeh);
											m_pMyVehicle = newVeh;
											if (m_pMyVehicle) {
												m_pMyVehicle->RegisterReference((CEntity **)&m_pMyVehicle);
												m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
												SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
											}
										}
									}
								}
							}
						}
					} else {
						m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
						SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
					}
					break;
				}
			} else {
				ClearLookFlag();
				bObjectiveCompleted = true;
			}
		}
		case OBJECTIVE_KILL_CHAR_ON_FOOT: {
			if (GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT && (bInVehicle == true && m_pMyVehicle)) {
				SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
				break;
			}
			if (!m_pedInObjective || m_pedInObjective->GetPedState() == PED_DIE ||
				m_pedInObjective->GetPedState() == PED_DEAD) {
				bObjectiveCompleted = true;
				ClearLookFlag();
				SetMoveAnim();
				break;
			}
			if (m_pedInObjective) {
				int status;
				if (GetWeapon()->IsTypeMelee())
					status = KillCharOnFootMelee(carOrOurPos, targetCarOrHisPos, distWithTarget);
				else
					status = KillCharOnFootArmed(carOrOurPos, targetCarOrHisPos, distWithTarget);
				if (status == WATCH_UNTIL_HE_DISAPPEARS)
					return;
				else if (status == CANT_ATTACK)
					break;
			}
			SetMoveAnim();
			break;
		}
		case OBJECTIVE_KILL_CHAR_ON_BOAT:
			SetPedStats(PEDSTAT_TOUGH_GUY);
			if (bInVehicle) {
				if (m_pedInObjective && m_pedInObjective->m_pCurrentPhysSurface != m_pMyVehicle) {
					bObjectiveCompleted = true;
					ClearObjective();
					CCarCtrl::SwitchVehicleToRealPhysics(m_pMyVehicle);
					m_pMyVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
					m_pMyVehicle->AutoPilot.m_nCruiseSpeed =
						m_pMyVehicle->pHandling->Transmission.fMaxCruiseVelocity * GAME_SPEED_TO_CARAI_SPEED;
					m_pMyVehicle->SetStatus(STATUS_PHYSICS);
				} else {
					SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
				}
			} else if (!m_pedInObjective || m_pedInObjective->GetPedState() == PED_DIE ||
				m_pedInObjective->GetPedState() == PED_DEAD ||
				(m_pCurrentPhysSurface && m_pedInObjective->m_pCurrentPhysSurface &&
					m_pedInObjective->m_pCurrentPhysSurface != m_pCurrentPhysSurface && !bInVehicle)) {
				ClearLookFlag();
				SetMoveAnim();
				if (m_pCurrentPhysSurface && m_pCurrentPhysSurface->IsVehicle())
					SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pCurrentPhysSurface);
			} else {
				CBoat *boatWeAreOn = NULL;
				if (m_pCurrentPhysSurface && m_pCurrentPhysSurface->GetType() == ENTITY_TYPE_VEHICLE &&
					((CVehicle *)m_pCurrentPhysSurface)->GetVehicleType() == VEHICLE_TYPE_BOAT)
					boatWeAreOn = (CBoat *)m_pCurrentPhysSurface;
				if (boatWeAreOn) {
					CVector runTo = boatWeAreOn->GetPosition() - boatWeAreOn->GetForward() * 10.0f;
					SetObjective(OBJECTIVE_RUN_TO_AREA, runTo);
				} else if (m_pedInObjective) {
					SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, m_pedInObjective);
				}
				SetMoveAnim();
			}
			break;
		case OBJECTIVE_GOTO_CHAR_ON_FOOT:
		case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
		case OBJECTIVE_HASSLE_CHAR: {
			if (m_pedInObjective) {
				float safeDistance = 2.0f;
				if (m_pedInObjective->bInVehicle)
					safeDistance = 3.0f;
				if (GetObjective() == OBJECTIVE_HASSLE_CHAR)
					safeDistance = 1.0f;
				float distWithTargetSc = distWithTarget.Magnitude();
				if (m_nPedStateTimer < CTimer::GetTimeInMilliseconds()) {
					if (distWithTargetSc > safeDistance) {
						SetSeek(m_pedInObjective, safeDistance);
						if (distWithTargetSc < 5.0f) {
							if (m_leader && m_leader->GetMoveState() != PEDMOVE_STILL &&
								m_leader->GetMoveState() != PEDMOVE_NONE) {
								if (m_leader->IsPlayer()) {
									if (distWithTargetSc < 3.0f || FindPlayerPed()->m_fMoveSpeed < 1.3f)
										SetMoveState(PEDMOVE_WALK);
									else
										SetMoveState(PEDMOVE_RUN);
								} else {
									SetMoveState(m_leader->GetMoveState());
								}
							} else if (distWithTargetSc > 3.0f) {
								SetMoveState(PEDMOVE_RUN);
							} else {
								SetMoveState(PEDMOVE_WALK);
							}
						} else if (m_leader && m_leader->GetMoveState() == PEDMOVE_SPRINT) {
							SetMoveState(PEDMOVE_SPRINT);
						} else {
							SetMoveState(PEDMOVE_RUN);
						}
					} else {
						SetScriptObjectiveCompleted(true);
						if (GetPedState() != PED_ATTACK) {
							SetIdle();
							if (m_pLookTarget)
								m_pLookTarget->CleanUpOldReference(&m_pLookTarget);
							m_pLookTarget = m_pedInObjective;
							m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
							TurnBody();
						}
						if (distWithTargetSc <= 2.0f)
							SetMoveState(PEDMOVE_STILL);
						else
							SetMoveState(m_pedInObjective->GetMoveState());
						if (GetObjective() == OBJECTIVE_HASSLE_CHAR) {
							Say(SOUND_PED_COP_ASK_FOR_ID);
							m_pedInObjective->Say(SOUND_PED_INNOCENT);
							m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 3000;
							m_pedInObjective->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 3000;
							SetObjective(OBJECTIVE_WANDER);
							m_pedInObjective->SetObjective(OBJECTIVE_WANDER);
							float distX = GetPosition().x - m_pedInObjective->GetPosition().x;
							float distY = GetPosition().y - m_pedInObjective->GetPosition().y;
							m_nPathDir = CGeneral::GetNodeHeadingFromVector(distX, distY);
							m_pedInObjective->m_nPathDir = CGeneral::GetNodeHeadingFromVector(-distX, -distY);
						}
					}
					if (GetObjective() == OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING && GetMoveState() > PEDMOVE_STILL)
						SetMoveState(PEDMOVE_WALK);
				}
			} else {
				SetObjective(OBJECTIVE_NONE);
			}
			break;
		}
		case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION: {
			if (m_pedInObjective) {
				CVector posToGo;
				posToGo = GetFormationPosition();
				distWithTarget = posToGo - carOrOurPos;
				SetSeek(posToGo, 1.0f);
				if (distWithTarget.Magnitude() > 3.0f) {
					SetSeek(posToGo, 1.0f);
					SetMoveState(PEDMOVE_RUN);
				} else {
					SetSeek(posToGo, 1.0f);
					if (m_pedInObjective && m_pedInObjective->GetMoveState() != PEDMOVE_STILL)
						SetMoveState(m_pedInObjective->GetMoveState());
				}
			} else {
				SetObjective(OBJECTIVE_NONE);
			}
			break;
		}
		case OBJECTIVE_DESTROY_CAR: {
			if (m_carInObjective) {
				float distWithTargetSc = distWithTarget.Magnitude();
				CWeaponInfo *wepInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
				float wepRange = wepInfo->m_fRange;
				m_pLookTarget = m_carInObjective;
				m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
				m_pSeekTarget = m_carInObjective;
				m_pSeekTarget->RegisterReference((CEntity **)&m_pSeekTarget);
				TurnBody();
				CVehicle *car = m_carInObjective;
				if (car->m_fHealth <= 0.0f) {
					ClearLookFlag();
					SetScriptObjectiveCompleted(true);
					break;
				} else if (m_attackTimer < CTimer::GetTimeInMilliseconds() && distWithTargetSc < wepRange) {
					CVector ourHead(0.5f, 0.0f, 0.6f);
					CVector maxShotPos;
					ourHead = GetMatrix() * ourHead;
					maxShotPos = car->GetPosition();
					maxShotPos -= ourHead;
					maxShotPos *= wepInfo->m_fRange / maxShotPos.Magnitude();
					maxShotPos += ourHead;
					CColPoint foundCol;
					CEntity *foundEnt;
					CWorld::bIncludeDeadPeds = true;
					CWorld::ProcessLineOfSight(
						ourHead, maxShotPos, foundCol, foundEnt, true, true, true, true, false, true, false);
					CWorld::bIncludeDeadPeds = false;
					if (foundEnt == m_carInObjective) {
						SetAttack(m_carInObjective);
						SetWeaponLockOnTarget(m_carInObjective);
						SetShootTimer(CGeneral::GetRandomNumberInRange(500, 2000));
						if (distWithTargetSc > 10.0f && !bKindaStayInSamePlace) {
							SetAttackTimer(CGeneral::GetRandomNumberInRange(2000, 5000));
						} else {
							SetAttackTimer(CGeneral::GetRandomNumberInRange(50, 300));
							SetMoveState(PEDMOVE_STILL);
						}
					}
				} else if (GetPedState() != PED_ATTACK && !bKindaStayInSamePlace) {
					if (wepRange > 5.0f) {
						SetSeek(m_carInObjective, wepRange * 0.25f);
						SetMoveState(PEDMOVE_RUN);
					} else if (Abs(distWithTarget.x) > wepRange || Abs(distWithTarget.y) > wepRange ||
						(distWithTarget.z > -1.0f && distWithTarget.z < 0.3f)) {
						SetSeek(m_carInObjective, 3.0f);
						SetMoveState(PEDMOVE_RUN);
					} else {
						SetIdle();
					}
				}
				SetLookFlag(m_carInObjective, false);
				TurnBody();
			} else {
				ClearLookFlag();
				bObjectiveCompleted = true;
			}
			break;
		}
		case OBJECTIVE_CATCH_TRAIN: {
			if (!m_carInObjective) {
				float closestCarDist = CHECK_NEARBY_THINGS_MAX_DIST;
				int16 lastVehicle;
				CEntity *vehicles[8];
				CVector vehDistVec;
				CWorld::FindObjectsInRange(
					CVector(GetPosition()), 10.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
				CVehicle *trainToEnter = NULL;
				for (int16 i = 0; i < lastVehicle; i++) {
					CVehicle *nearVeh = (CVehicle *)vehicles[i];
					if (nearVeh->GetVehicleType() == VEHICLE_TYPE_TRAIN) {
						vehDistVec = nearVeh->GetPosition() - GetPosition();
						float vehDist = vehDistVec.Magnitude();
						if (vehDist < closestCarDist && m_pedInObjective->m_pMyVehicle != nearVeh) {
							trainToEnter = nearVeh;
							closestCarDist = vehDist;
						}
					}
				}
				if (trainToEnter) {
					m_carInObjective = trainToEnter;
					m_carInObjective->RegisterReference((CEntity **)&m_carInObjective);
				}
			} else {
				SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_carInObjective);
			}
			break;
		}
		case OBJECTIVE_AIM_GUN_AT:
			if (m_pedInObjective) {
				if (!bObstacleShowedUpDuringKillObjective)
					SetPointGunAt(m_pedInObjective);
				if (m_nMoveState == PEDMOVE_STILL && IsPedInControl()) {
					SetLookFlag(m_pedInObjective, false);
					TurnBody();
				}
			} else {
				ClearObjective();
			}
			break;
		case OBJECTIVE_MUG_CHAR: {
			if (m_pedInObjective) {
				if (m_pedInObjective->IsPlayer() || m_pedInObjective->bInVehicle ||
					m_pedInObjective->m_fHealth <= 0.0f || m_pedInObjective->GetMoveState() > PEDMOVE_WALK) {
					ClearObjective();
					return;
				}
				if (m_pedInObjective->GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT &&
					m_pedInObjective->m_pedInObjective == this) {
					SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, m_pedInObjective);
					SetMoveState(PEDMOVE_SPRINT);
					return;
				}
				if (m_pedInObjective->GetPedState() == PED_FLEE_ENTITY && m_fleeFrom == this ||
					m_pedInObjective->GetObjective() == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE &&
						m_pedInObjective->m_pedInObjective == this) {
					ClearObjective();
					SetFindPathAndFlee(m_pedInObjective, 15000, true);
					return;
				}
				CVector dist = m_pedInObjective->GetPosition() - GetPosition();
				float distWithTargetScSqr = dist.MagnitudeSqr();
				if (distWithTargetScSqr > SQR(10.0f)) {
					ClearObjective();
					SetWanderPath(CGeneral::GetRandomNumber() & 7);
				} else {
					if (distWithTargetScSqr > SQR(1.4f)) {
						SetSeek(m_pedInObjective, 1.0f);
						CAnimBlendAssociation *walkAssoc =
							RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_WALK);
						if (walkAssoc)
							walkAssoc->speed = 1.3f;
					} else {
						CAnimBlendAssociation *reloadAssoc = RslAnimBlendElementGroupGetAssociation(
							(RslElementGroup *)m_rslObject, ANIM_STD_PARTIAL_FUCKU);
						m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(m_pedInObjective->GetPosition().x,
							m_pedInObjective->GetPosition().y, GetPosition().x, GetPosition().y);
						if (!reloadAssoc && m_pedInObjective->IsPedShootable()) {
							eWeaponType weaponType = GetWeapon()->m_eWeaponType;
							if (weaponType != WEAPONTYPE_UNARMED && weaponType != WEAPONTYPE_BASEBALLBAT)
								SetCurrentWeapon(WEAPONTYPE_UNARMED);
							reloadAssoc = CAnimManager::BlendAnimation(
								(RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_PARTIAL_FUCKU, 8.0f);
							reloadAssoc->flags |= ASSOC_DELETEFADEDOUT;
							reloadAssoc->flags |= ASSOC_FADEOUTWHENDONE;
						} else {
							if (reloadAssoc &&
								(!reloadAssoc->IsRunning() ||
									reloadAssoc->currentTime / reloadAssoc->hierarchy->totalLength > 0.8f)) {
								reloadAssoc = CAnimManager::BlendAnimation(
									(RslElementGroup *)m_rslObject, ASSOCGRP_UNARMED, ANIM_MELEE_ATTACK, 8.0f);
								reloadAssoc->SetFlags(ASSOC_DELETEFADEDOUT);
								reloadAssoc->SetFlags(ASSOC_FADEOUTWHENDONE);
								CVector2D offset(dist.x, dist.y);
								int dir = m_pedInObjective->GetLocalDirection(offset);
								m_pedInObjective->StartFightDefend(this, dir, HITLEVEL_HIGH, 5);
								m_pedInObjective->ReactToAttack(this);
								m_pedInObjective->Say(SOUND_PED_ROBBED);
								Say(SOUND_PED_MUGGING);
								bRichFromMugging = true;
								ClearObjective();
								//! @bug ClearObjective() usually clears m_pedInObjective, it is read all the same
								if (m_pedInObjective->GetObjective() == OBJECTIVE_KILL_CHAR_ON_FOOT &&
									m_pedInObjective->m_pedInObjective == this) {
									SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, m_pedInObjective);
									SetMoveState(PEDMOVE_SPRINT);
									m_nLastPedState = PED_WANDER_PATH;
								} else {
									SetFindPathAndFlee(m_pedInObjective, 15000, true);
									m_nLastPedState = PED_WANDER_PATH;
								}
							}
						}
					}
				}
			} else {
				m_objective = OBJECTIVE_NONE;
				ClearObjective();
			}
		}
			// fall through
		case OBJECTIVE_WANDER:
			if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer && !bInVehicle) {
				m_leaveCarTimer = 0;
				m_objective = OBJECTIVE_NONE;
				SetWanderPath(m_nPathDir);
			}
			break;
		}
		if (bObjectiveCompleted || m_objectiveTimer != 0 && CTimer::GetTimeInMilliseconds() > m_objectiveTimer) {
			RestorePreviousObjective();
			if (m_objectiveTimer > CTimer::GetTimeInMilliseconds() || !m_objectiveTimer)
				m_objectiveTimer = CTimer::GetTimeInMilliseconds() - 1;
			if (CharCreatedBy == RANDOM_CHAR && !bInVehicle) {
				SetWanderPath(CGeneral::GetRandomNumber() & 7);
			} else if (IsPedInControl()) {
				RestorePreviousState();
			}
			ClearAimFlag();
			ClearLookFlag();
		}
	}
}

void
CPed::SetFollowRoute(int16 currentPoint, int16 routeType)
{
	m_routeLastPoint = currentPoint;
	m_routeStartPoint = CRouteNode::GetRouteStart(currentPoint);
	m_routePointsPassed = 0;
	m_routeType = routeType;
	m_routePointsBeingPassed = 1;
	m_objective = OBJECTIVE_FOLLOW_ROUTE;
	m_nextRoutePointPos = CRouteNode::GetPointPosition(GetNextPointOnRoute());
}

int16
CPed::GetNextPointOnRoute()
{
	int16 nextPoint = m_routeStartPoint + m_routePointsPassed + m_routePointsBeingPassed;
	// Route is complete
	if (nextPoint < 0 || nextPoint > NUMPEDROUTES || CRouteNode::GetRouteThisPointIsOn(nextPoint) != m_routeLastPoint) {
		switch (m_routeType) {
		case PEDROUTE_STOP_WHEN_DONE: nextPoint = -1; break;
		case PEDROUTE_GO_BACKWARD_WHEN_DONE:
			m_routePointsBeingPassed = -m_routePointsBeingPassed;
			nextPoint = m_routeStartPoint + m_routePointsPassed + m_routePointsBeingPassed;
			break;
		case PEDROUTE_GO_TO_START_WHEN_DONE:
			m_routePointsPassed = -1;
			nextPoint = m_routeStartPoint + m_routePointsPassed + m_routePointsBeingPassed;
			break;
		default: break;
		}
	}
	return nextPoint;
}

bool
CPed::HaveReachedNextPointOnRoute(float distToCountReached)
{
	CVector2D next(m_nextRoutePointPos);
	CVector2D pos(GetPosition());
	if ((next - pos).Magnitude() < distToCountReached) {
		m_routePointsPassed += m_routePointsBeingPassed;
		return true;
	}
	return false;
}

bool
CPed::CanSeeEntity(CEntity *entity, float threshold)
{
	float neededAngle = DEGTORAD(CGeneral::GetAngleBetweenPoints(
		entity->GetPosition().x, entity->GetPosition().y, GetPosition().x, GetPosition().y));
	if (neededAngle > TWOPI)
		neededAngle -= TWOPI;
	else if (neededAngle < 0.0f)
		neededAngle += TWOPI;
	float ourAngle = m_fRotationCur;
	if (ourAngle > TWOPI)
		ourAngle -= TWOPI;
	else if (ourAngle < 0.0f)
		ourAngle += TWOPI;
	float neededTurn = Abs(neededAngle - ourAngle);
	if (neededTurn < threshold || TWOPI - threshold < neededTurn)
		return true;
	return false;
}

bool
CPed::SelectGunIfArmed()
{
	for (int i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
		if (m_weapons[i].m_nAmmoTotal > 0) {
			int32 weaponType = m_weapons[i].GetType();
			if (weaponType == 17 || weaponType == 23 || weaponType == 25 || weaponType == 26 || weaponType == 19 ||
				weaponType == 20 || weaponType == 21 || weaponType == 17 || weaponType == 18 || weaponType == 30 ||
				weaponType == 28 || weaponType == 31) {
				SetCurrentWeapon(i);
				return true;
			}
		}
	}
	SetCurrentWeapon(WEAPONTYPE_UNARMED);
	return false;
}

void
CPed::ReactToPointGun(CEntity *entWithGun)
{
	CPed *pedWithGun = (CPed *)entWithGun;
	int waitTime;
	CVector2D dist(GetPosition().x - pedWithGun->GetPosition().x, GetPosition().y - pedWithGun->GetPosition().y);
	if (IsPlayer() || !IsPedInControl() || (CharCreatedBy == MISSION_CHAR && !bCrouchWhenScared) ||
		m_leader == pedWithGun || m_nWaitState == WAITSTATE_PLAYANIM_HANDSUP ||
		m_nWaitState == WAITSTATE_PLAYANIM_HANDSCOWER || dist.MagnitudeSqr() > 225.0f ||
		(m_nPedType == (ePedType)-1 && pedWithGun == FindPlayerPed()))
		return;
	if (m_leader) {
		if (FindPlayerPed() == m_leader)
			return;
		ClearLeader();
	}
	if (m_pedStats->m_flags & STAT_GUN_PANIC && (m_nPedState != PED_ATTACK || GetWeapon()->IsTypeMelee()) &&
		m_nPedState != PED_FLEE_ENTITY && m_nPedState != PED_AIM_GUN) {
		waitTime = CGeneral::GetRandomNumberInRange(3000, 6000);
		SetWaitState(WAITSTATE_PLAYANIM_HANDSCOWER, &waitTime);
		Say(SOUND_PED_HANDS_COWER);
		m_pLookTarget = pedWithGun;
		m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
		SetMoveState(PEDMOVE_NONE);
		return;
	}
	if (m_nPedType == pedWithGun->m_nPedType)
		return;
	if (IsGangMember() || m_nPedType == PEDTYPE_EMERGENCY || m_nPedType == PEDTYPE_FIREMAN)
		RegisterThreatWithGangPeds(pedWithGun);
	if (m_nPedType == PEDTYPE_COP && pedWithGun->IsPlayer()) {
		((CPlayerPed *)pedWithGun)->m_Wanted.SetWantedLevelNoDrop(2);
		if (bCrouchWhenShooting || bKindaStayInSamePlace) {
			SetDuck(CGeneral::GetRandomNumberInRange(1000, 3000));
			return;
		}
	}
	if (m_nPedType != PEDTYPE_COP && (m_nPedState != PED_ATTACK || GetWeapon()->IsTypeMelee()) &&
		(m_nPedState != PED_FLEE_ENTITY || (pedWithGun->IsPlayer() && m_fleeFrom != pedWithGun)) &&
		m_nPedState != PED_AIM_GUN && m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT) {
		waitTime = CGeneral::GetRandomNumberInRange(3000, 6000);
		SetWaitState(WAITSTATE_PLAYANIM_HANDSUP, &waitTime);
		Say(SOUND_PED_HANDS_UP);
		m_pLookTarget = pedWithGun;
		m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
		SetMoveState(PEDMOVE_NONE);
		if (m_nPedState == PED_FLEE_ENTITY) {
			m_fleeFrom = pedWithGun;
			m_fleeFrom->RegisterReference((CEntity **)&m_fleeFrom);
		}
		if (FindPlayerPed() == pedWithGun && bRichFromMugging) {
			int money = CGeneral::GetRandomNumberInRange(100, 300);
			int pickupCount = money / 40 + 1;
			int moneyPerPickup = money / pickupCount;
			for (int i = 0; i < pickupCount; i++) {
				bool found;
				CVector pickupPos = GetPosition();
				pickupPos.x += Sin((CGeneral::GetRandomNumber() & 0xFF) * (TWOPI / 256.0f)) * 1.5f;
				pickupPos.y += Cos((CGeneral::GetRandomNumber() & 0xFF) * (TWOPI / 256.0f)) * 1.5f;
				pickupPos.z = CWorld::FindGroundZFor3DCoord(pickupPos.x, pickupPos.y, pickupPos.z, &found) + 0.5f;
				if (found)
					CPickups::GenerateNewOne(CVector(pickupPos), gpModelIndices->MI_MONEY, PICKUP_MONEY,
						moneyPerPickup + (CGeneral::GetRandomNumber() & 7), 0, false, NULL);
			}
			bRichFromMugging = false;
		}
	}
}

void
CPed::ReactToAttack(CEntity *attacker)
{
	if (IsPlayer() && attacker->IsPed()) {
		InformMyGangOfAttack(attacker);
		SetLookFlag(attacker, true);
		SetLookTimer(700);
		return;
	}
	if (m_nPedType == (ePedType)-1 && attacker->IsPed() && ((CPed *)attacker)->IsPlayer()) {
		if (m_nPedState != PED_FALL) {
			SetFall(15000, (AnimationId)(ANIM_STD_KO_FRONT + CGeneral::GetRandomNumberInRange(0, 5)), 0);
		}
	} else if (m_nPedState == PED_DRIVING && bInVehicle && m_pMyVehicle &&
		(m_pMyVehicle->pDriver == this ||
			m_pMyVehicle->pDriver && m_pMyVehicle->pDriver->m_nPedState == PED_DRIVING &&
				m_pMyVehicle->pDriver->m_objective != OBJECTIVE_LEAVE_CAR_AND_DIE)) {
		if (m_pMyVehicle->VehicleCreatedBy == RANDOM_VEHICLE &&
			(m_pMyVehicle->GetStatus() == STATUS_SIMPLE || m_pMyVehicle->GetStatus() == STATUS_PHYSICS) &&
			m_pMyVehicle->AutoPilot.m_nCarMission == MISSION_CRUISE) {
			CCarCtrl::SwitchVehicleToRealPhysics(m_pMyVehicle);
			m_pMyVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			m_pMyVehicle->AutoPilot.m_nCruiseSpeed =
				GAME_SPEED_TO_CARAI_SPEED * m_pMyVehicle->pHandling->Transmission.fMaxCruiseVelocity;
			m_pMyVehicle->SetStatus(STATUS_PHYSICS);
		}
	} else if ((IsPedInControl() || m_nPedState == PED_DRIVING) &&
		(CharCreatedBy != MISSION_CHAR || bRespondsToThreats)) {
		if (m_leader != attacker && (!m_leader || FindPlayerPed() != m_leader) && attacker->IsPed()) {
			CPed *attackerPed = (CPed *)attacker;
			if (bNotAllowedToDuck) {
				if (!attackerPed->GetWeapon()->IsTypeMelee()) {
					m_duckAndCoverTimer = CTimer::GetTimeInMilliseconds();
					return;
				}
			} else if (bCrouchWhenShooting || bKindaStayInSamePlace) {
				SetDuck(CGeneral::GetRandomNumberInRange(1000, 3000));
				return;
			}
			if (m_nWaitState == WAITSTATE_STRIPPER) {
				ClearWaitState();
				SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, attacker);
				SetObjectiveTimer(20000);
			} else {
				if (m_pedStats->m_fear > 100 - attackerPed->m_pedStats->m_temper) {
					SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, attackerPed);
					SetMoveState(PEDMOVE_RUN);
					if (attackerPed->GetWeapon()->IsTypeMelee())
						Say(SOUND_PED_FLEE_RUN);
				} else if (m_pedStats != attackerPed->m_pedStats) {
					if (IsGangMember() || m_nPedType == PEDTYPE_EMERGENCY || m_nPedType == PEDTYPE_FIREMAN)
						RegisterThreatWithGangPeds(attackerPed);
					if (attackerPed->GetWeapon()->IsTypeMelee() || !GetWeapon()->IsTypeMelee()) {
						SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, attacker);
						SetObjectiveTimer(20000);
					} else {
						SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, attacker);
						SetMoveState(PEDMOVE_RUN);
					}
				}
			}
		}
	}
}

void
CPed::PedAnimAlignCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	eDoors enterDoor;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED)
		return;
	if (!(ped->GetPedState() == PED_ENTER_CAR || ped->GetPedState() == PED_CARJACK)) {
		if (ped->GetPedState() != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	if (ped->m_vehDoor == 0) {
		ped->QuitEnteringCar();
		return;
	}
	if (ped->m_fHealth == 0.0f) {
		ped->QuitEnteringCar();
		return;
	}
	bool isVan = veh->bIsVan;
	bool isBus = veh->bIsBus;
	bool isLow = veh->bLowVehicle;
	switch (ped->m_vehDoor) {
	case CAR_DOOR_LF:
	case CAR_WINDSCREEN:
		enterDoor = DOOR_FRONT_LEFT;
		isVan = false;
		break;
	case CAR_DOOR_LR: enterDoor = DOOR_REAR_LEFT; break;
	case CAR_DOOR_RF:
		enterDoor = DOOR_FRONT_RIGHT;
		isVan = false;
		break;
	case CAR_DOOR_RR: enterDoor = DOOR_REAR_RIGHT; break;
	default: break;
	}
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		CBike *bike = (CBike *)veh;
		CPed *pedToDragOut = NULL;
		if (veh->GetStatus() == STATUS_ABANDONED) {
			if (ped->m_vehDoor == CAR_WINDSCREEN) {
				ped->m_pVehicleAnim =
					CAnimManager::BlendAnimation(ped->GetClump(), bike->m_bikeAnimType, ANIM_BIKE_KICK, 6.0f);
				ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
				bike->bIsBeingPickedUp = true;
			} else if (veh->GetRight().z < 0.5f && veh->GetRight().z > -0.5f && veh->GetUp().z > 0.0f) {
				DebugPrintf("BIKEBUG: Getting on bike door is %d\n", enterDoor);
				if (enterDoor == DOOR_FRONT_LEFT || enterDoor == DOOR_REAR_LEFT)
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), bike->m_bikeAnimType, ANIM_BIKE_JUMPON_LHS);
				else
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), bike->m_bikeAnimType, ANIM_BIKE_JUMPON_RHS);
				ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
				bike->bIsBeingPickedUp = true;
			} else {
				if (enterDoor == DOOR_FRONT_LEFT || enterDoor == DOOR_REAR_LEFT) {
					if (veh->GetRight().z > 0.0f)
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_BIKE_PICKUP_LHS);
					else
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_BIKE_PULLUP_LHS);
				} else {
					if (veh->GetRight().z < 0.0f)
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_BIKE_PICKUP_RHS);
					else
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_BIKE_PULLUP_RHS);
				}
				ped->m_pVehicleAnim->SetFinishCallback(PedAnimDoorOpenCB, ped);
			}
		} else {
			if (ped->m_vehDoor == CAR_WINDSCREEN) {
				if (veh->pDriver->m_nPedState == PED_DRIVING && !veh->pDriver->bDontDragMeOutCar) {
					ped->m_pVehicleAnim =
						CAnimManager::BlendAnimation(ped->GetClump(), bike->m_bikeAnimType, ANIM_BIKE_KICK, 6.0f);
					ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
					pedToDragOut = veh->pDriver;
				} else
					ped->QuitEnteringCar();
			} else if (enterDoor == DOOR_FRONT_LEFT || enterDoor == DOOR_FRONT_RIGHT) {
				if (veh->pDriver) {
					if (veh->m_vecMoveSpeed.Magnitude() > 0.2f) {
						ped->QuitEnteringCar();
						if (ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_LR)
							ped->SetFall(1000, ANIM_STD_HIGHIMPACT_RIGHT, false);
						else
							ped->SetFall(1000, ANIM_STD_HIGHIMPACT_LEFT, false);
						return;
					}
					if (veh->pDriver->m_nPedState == PED_DRIVING && !veh->pDriver->bDontDragMeOutCar) {
						if (enterDoor == DOOR_FRONT_LEFT)
							ped->m_pVehicleAnim =
								CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_BIKE_ELBOW_LHS);
						else
							ped->m_pVehicleAnim =
								CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_BIKE_ELBOW_RHS);
						ped->m_pVehicleAnim->SetFinishCallback(PedAnimPullPedOutCB, ped);
						pedToDragOut = veh->pDriver;
						veh->unk_259 = -1;
					} else
						ped->QuitEnteringCar();
				} else {
					if (enterDoor == DOOR_FRONT_LEFT)
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), bike->m_bikeAnimType, ANIM_BIKE_JUMPON_LHS);
					else
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), bike->m_bikeAnimType, ANIM_BIKE_JUMPON_RHS);
					ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
				}
			} else {
				if (veh->pPassengers[0]) {
					if (veh->m_vecMoveSpeed.Magnitude() > 0.2f) {
						ped->QuitEnteringCar();
						if (ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_LR)
							ped->SetFall(1000, ANIM_STD_HIGHIMPACT_RIGHT, false);
						else
							ped->SetFall(1000, ANIM_STD_HIGHIMPACT_LEFT, false);
						return;
					}
					if (veh->pPassengers[0]->m_nPedState == PED_DRIVING && !veh->pPassengers[0]->bDontDragMeOutCar) {
						if (enterDoor == DOOR_REAR_LEFT)
							ped->m_pVehicleAnim =
								CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_BIKE_ELBOW_LHS);
						else
							ped->m_pVehicleAnim =
								CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_BIKE_ELBOW_RHS);
						ped->m_pVehicleAnim->SetFinishCallback(PedAnimPullPedOutCB, ped);
						pedToDragOut = veh->pPassengers[0];
						veh->unk_259 = -1;
					} else
						ped->QuitEnteringCar();
				} else {
					if (enterDoor == DOOR_REAR_LEFT)
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), bike->m_bikeAnimType, ANIM_BIKE_JUMPON_LHS);
					else
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), bike->m_bikeAnimType, ANIM_BIKE_JUMPON_RHS);
					ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
				}
			}
			bike->bIsBeingPickedUp = true;
		}
		if (pedToDragOut) {
			pedToDragOut->SetBeingDraggedFromCar(veh, ped->m_vehDoor, false);
			if (pedToDragOut->IsGangMember())
				pedToDragOut->RegisterThreatWithGangPeds(ped);
			if (ped->m_nPedType == PEDTYPE_COP && pedToDragOut == FindPlayerPed() &&
				veh->m_vehType == VEHICLE_TYPE_BIKE)
				((CCopPed *)ped)->m_bDragsPlayerFromCar = true;
			if (pedToDragOut == veh->pDriver && veh->pPassengers[0])
				veh->pPassengers[0]->SetBeingDraggedFromCar(veh, CAR_DOOR_LR, false);
		}
		return;
	}
	if (!veh->IsDoorMissing(enterDoor) && !veh->IsDoorFullyOpen(enterDoor)) {
		if (veh->CanPedOpenLocks(ped)) {
			veh->AutoPilot.m_nCruiseSpeed = 0;
			if (enterDoor == DOOR_FRONT_LEFT || enterDoor == DOOR_REAR_LEFT) {
				if (!isVan) {
					if (!isBus) {
						if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER && veh->pDriver && !veh->bLowVehicle &&
							veh->pDriver->CharCreatedBy != MISSION_CHAR && veh->pDriver->m_nPedState == PED_DRIVING) {
							ped->m_pVehicleAnim =
								CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_QUICKJACK);
							ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
							CPlayerPed *player = NULL;
							CCopPed *cop = NULL;
							veh->MakeNonDraggedPedsLeaveVehicle(veh->pDriver, ped, player, cop);
							if (player && cop) {
								cop->QuitEnteringCar();
								cop->SetArrestPlayer(player);
							}
							if (player != veh->pDriver) {
								veh->pDriver->SetBeingDraggedFromCar(veh, ped->m_vehDoor, true);
								if (veh->pDriver->IsGangMember())
									veh->pDriver->RegisterThreatWithGangPeds(ped);
							}
							return;
						}
						if (veh->IsOpenTopCar() && !veh->CarHasRoof() && !veh->pDriver &&
							ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
							ped->m_pVehicleAnim =
								CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_JUMP_IN_LO_LHS);
							ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
							return;
						}
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_OPEN_DOOR_LHS);
					} else
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_COACH, ANIM_STD_COACH_OPEN_LHS);
				} else
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_OPEN_DOOR_REAR_LHS);
			} else {
				if (!isVan) {
					if (!isBus)
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_OPEN_DOOR_RHS);
					else
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_COACH, ANIM_STD_COACH_OPEN_RHS);
				} else
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_OPEN_DOOR_REAR_RHS);
			}
		} else {
			if (enterDoor == DOOR_FRONT_LEFT || enterDoor == DOOR_REAR_LEFT)
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CARDOOR_LOCKED_LHS);
			else
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CARDOOR_LOCKED_RHS);
			ped->bCancelEnteringCar = true;
			AudioManager.DirectlyEnqueueSample(70, 0, 0, 1, 12000, 127, 4, 0);
		}
		ped->m_pVehicleAnim->SetFinishCallback(PedAnimDoorOpenCB, ped);
	} else {
		veh->AutoPilot.m_nCruiseSpeed = 0;
		if (ped->m_nPedState == PED_CARJACK) {
			PedAnimDoorOpenCB(NULL, ped);
			return;
		}
		if (veh->m_nNumMaxPassengers == 0 && veh->pDriver && enterDoor == DOOR_FRONT_RIGHT) {
			PedAnimDoorOpenCB(NULL, ped);
			return;
		}
		if (enterDoor == DOOR_FRONT_LEFT || enterDoor == DOOR_REAR_LEFT) {
			if (!isVan) {
				if (isBus)
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_COACH, ANIM_STD_COACH_GET_IN_LHS);
				else if (isLow)
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS);
				else
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
			} else
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_LHS);
		} else {
			if (!isVan) {
				if (isBus)
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_COACH, ANIM_STD_COACH_GET_IN_RHS);
				else if (isLow)
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_RHS);
				else
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_RHS);
			} else
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_RHS);
		}
		ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
	}
}

void
CPed::PedAnimDoorOpenCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	CPed *pedInSeat;
	eDoors door;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED)
		return;
	if (!(ped->GetPedState() == PED_ENTER_CAR || ped->GetPedState() == PED_CARJACK)) {
		if (ped->GetPedState() != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	pedInSeat = NULL;
	switch (ped->m_vehDoor) {
	case CAR_DOOR_LF:
		door = DOOR_FRONT_LEFT;
		pedInSeat = veh->pDriver;
		break;
	case CAR_DOOR_LR:
		door = DOOR_REAR_LEFT;
		pedInSeat = veh->pPassengers[1];
		break;
	case CAR_DOOR_RF:
		door = DOOR_FRONT_RIGHT;
		pedInSeat = veh->pPassengers[0];
		if (pedInSeat == NULL && ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER)
			pedInSeat = veh->pDriver;
		break;
	case CAR_DOOR_RR:
		door = DOOR_REAR_RIGHT;
		pedInSeat = veh->pPassengers[2];
		break;
	default: break;
	}
	if (ped->m_fHealth == 0.0f ||
		(CPad::GetPad(0)->ArePlayerControlsDisabled() && pedInSeat && pedInSeat->IsPlayer())) {
		ped->QuitEnteringCar();
		return;
	}
	bool isVan = veh->bIsVan;
	bool isBus = veh->bIsBus;
	bool isLow = veh->bLowVehicle;
	bool vehUpsideDown = false;
	if (veh->IsUpsideDown())
		vehUpsideDown = true;
	if (ped->bCancelEnteringCar) {
		if (ped->IsPlayer() && veh->pDriver && veh->pDriver->m_nPedType == PEDTYPE_COP)
			FindPlayerPed()->SetWantedLevelNoDrop(1);
		ped->QuitEnteringCar();
		ped->RestorePreviousObjective();
		ped->bCancelEnteringCar = false;
		return;
	}
	if (!veh->IsDoorMissing(door) && veh->m_vehType == VEHICLE_TYPE_CAR)
		((CAutomobile *)veh)->Damage.SetDoorStatus(door, DOOR_STATUS_SWINGING);
	if (veh->m_vecMoveSpeed.Magnitude() > 0.2f) {
		ped->QuitEnteringCar();
		if (ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_LR)
			ped->SetFall(1000, ANIM_STD_HIGHIMPACT_RIGHT, false);
		else
			ped->SetFall(1000, ANIM_STD_HIGHIMPACT_LEFT, false);
		return;
	}
	veh->ProcessOpenDoor(ped->m_vehDoor, ANIM_STD_CAR_OPEN_DOOR_LHS, 1.0f);
	if (ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_RF)
		isVan = false;
	if (ped->m_nPedState == PED_CARJACK && !isBus) {
		CPed *pedToDragOut = NULL;
		switch (ped->m_vehDoor) {
		case CAR_DOOR_RF: pedToDragOut = veh->pPassengers[0]; break;
		case CAR_DOOR_LR: pedToDragOut = veh->pPassengers[1]; break;
		case CAR_DOOR_LF: pedToDragOut = veh->pDriver; break;
		case CAR_DOOR_RR: pedToDragOut = veh->pPassengers[2]; break;
		default: break;
		}
		if (vehUpsideDown) {
			ped->QuitEnteringCar();
			if (ped->m_nPedType == PEDTYPE_COP)
				((CCopPed *)ped)->SetArrestPlayer(ped->m_pedInObjective);
		}
		if (ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_LR) {
			if (pedToDragOut) {
				if (pedToDragOut->m_nPedState == PED_DRIVING && !pedToDragOut->bDontDragMeOutCar) {
					if (isLow)
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_PULL_OUT_PED_LO_LHS);
					else
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_PULL_OUT_PED_LHS);
					ped->m_pVehicleAnim->SetFinishCallback(PedAnimPullPedOutCB, ped);
				} else {
					ped->QuitEnteringCar();
					pedToDragOut = NULL;
				}
			} else {
				if (isLow)
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS);
				else
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
				ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
			}
		} else {
			if (pedToDragOut && !pedToDragOut->bDontDragMeOutCar) {
				if (pedToDragOut->m_nPedState == PED_DRIVING) {
					if (isLow)
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_PULL_OUT_PED_LO_RHS);
					else
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_PULL_OUT_PED_RHS);
					ped->m_pVehicleAnim->SetFinishCallback(PedAnimPullPedOutCB, ped);
				} else {
					ped->QuitEnteringCar();
					pedToDragOut = NULL;
				}
			} else if (ped->m_nPedType == PEDTYPE_COP) {
				CPed *victim = ped->m_pedInObjective;
				ped->QuitEnteringCar();
				if (victim && victim->m_nPedState == PED_DRIVING) {
					veh->SetStatus(STATUS_PLAYER_DISABLED);
					if (victim->IsPlayer())
						((CCopPed *)ped)->SetArrestPlayer(victim);
					else {
						ped->ClearObjective();
						ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
					}
				} else if (!veh->IsDoorMissing(DOOR_FRONT_RIGHT))
					((CAutomobile *)veh)->Damage.SetDoorStatus(DOOR_FRONT_RIGHT, DOOR_STATUS_SWINGING);
			} else {
				if (isLow)
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_RHS);
				else
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_RHS);
				ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
			}
		}
		if (pedToDragOut) {
			CPlayerPed *player = NULL;
			CCopPed *cop = NULL;
			veh->MakeNonDraggedPedsLeaveVehicle(pedToDragOut, ped, player, cop);
			if (player && cop) {
				cop->QuitEnteringCar();
				veh->SetStatus(STATUS_PLAYER_DISABLED);
				cop->SetArrestPlayer(player);
			}
			if (player != pedToDragOut) {
				pedToDragOut->SetBeingDraggedFromCar(veh, ped->m_vehDoor, false);
				if (pedToDragOut->IsGangMember())
					pedToDragOut->RegisterThreatWithGangPeds(ped);
			}
		}
	} else {
		if (ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_LR) {
			if (veh->m_vehType == VEHICLE_TYPE_BIKE)
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ((CBike *)veh)->m_bikeAnimType, ANIM_BIKE_JUMPON_LHS);
			else if (!isVan) {
				if (!isBus) {
					if (isLow)
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS);
					else
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
				} else
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_COACH, ANIM_STD_COACH_GET_IN_LHS);
			} else
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_LHS);
		} else {
			if (veh->m_vehType == VEHICLE_TYPE_BIKE)
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ((CBike *)veh)->m_bikeAnimType, ANIM_BIKE_JUMPON_RHS);
			else if (!isVan) {
				if (!isBus) {
					if (isLow)
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_RHS);
					else
						ped->m_pVehicleAnim =
							CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_RHS);
				} else
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_COACH, ANIM_STD_COACH_GET_IN_RHS);
			} else
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_GET_IN_REAR_RHS);
			if (ped->m_vehDoor == CAR_DOOR_RF && pedInSeat && veh->m_vehType == VEHICLE_TYPE_CAR && !isBus)
				pedInSeat->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
		}
		ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
	}
}

void
CPed::PedAnimPullPedOutCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	CPad *pad;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	if (ped->GetPedState() != PED_ENTER_CAR && ped->GetPedState() != PED_CARJACK) {
		if (ped->m_nPedState != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED)
		return;
	bool isLow = veh->bLowVehicle;
	if (ped->IsPlayer()) {
		switch (ped->m_nPedType) {
		case PEDTYPE_PLAYER1: pad = CPad::GetPad(0); break;
		case PEDTYPE_PLAYER2: pad = CPad::GetPad(1); break;
		case PEDTYPE_PLAYER3: pad = CPad::GetPad(2); break;
		case PEDTYPE_PLAYER4: pad = CPad::GetPad(3); break;
		}
		if (!pad->ArePlayerControlsDisabled()) {
			if (pad->GetTarget() || pad->GetLeftStickX() || pad->GetLeftStickY() || pad->GetDPadUp() ||
				pad->GetDPadDown() || pad->GetDPadLeft() || pad->GetDPadRight()) {
				ped->QuitEnteringCar();
				ped->RestorePreviousObjective();
				return;
			}
		}
	}
	if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		if (ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_LR) {
			if (veh->m_vehType == VEHICLE_TYPE_BIKE)
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ((CBike *)veh)->m_bikeAnimType, ANIM_BIKE_JUMPON_LHS);
			else if (isLow)
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_LHS);
			else
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LHS);
		} else {
			if (veh->m_vehType == VEHICLE_TYPE_BIKE)
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ((CBike *)veh)->m_bikeAnimType, ANIM_BIKE_JUMPON_RHS);
			else if (isLow)
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_LO_RHS);
			else
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_GET_IN_RHS);
		}
		ped->m_pVehicleAnim->SetFinishCallback(PedAnimGetInCB, ped);
		if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
			veh->unk_259 = -1;
			veh->bIsBeingCarJacked = true;
		}
	} else
		ped->QuitEnteringCar();
}

void
CPed::PedAnimGetInCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	eDoors enterDoor;
	CPad *pad;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED || ped->GetPedState() == PED_DIE ||
		ped->GetPedState() == PED_DEAD)
		return;
	if (!(ped->GetPedState() == PED_ENTER_CAR || ped->GetPedState() == PED_CARJACK)) {
		if (ped->GetPedState() != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	ped->RemoveWeaponWhenEnteringVehicle();
	if (ped->IsPlayer() && ped->bGonnaKillTheCarJacker && ((CPlayerPed *)ped)->m_pArrestingCop) {
		PedSetInCarCB(NULL, ped);
		ped->m_nLastPedState = ped->m_nPedState;
		ped->SetPedState(PED_ARRESTED);
		ped->bGonnaKillTheCarJacker = false;
		if (ped->m_pMyVehicle) {
			ped->m_pMyVehicle->m_nNumGettingIn = 0;
			ped->m_pMyVehicle->m_nGettingInFlags = 0;
			ped->m_pMyVehicle->SetHandbrake(true);
			ped->m_pMyVehicle->SetStatus(STATUS_PLAYER_DISABLED);
		}
		return;
	}
	if (ped->IsPlayer() && ped->m_vehDoor == CAR_DOOR_LF &&
		((pad = &Pads[0])->GetAccelerate() >= 255.0f || pad->GetBrake() >= 255.0f) &&
		veh->m_vehType == VEHICLE_TYPE_CAR && !veh->pDriver) {
		if (!animAssoc || animAssoc->GetAnimId() != ANIM_STD_CAR_JUMP_IN_LO_LHS)
			if (((CAutomobile *)veh)->Damage.GetDoorStatus(DOOR_FRONT_LEFT) != DOOR_STATUS_MISSING)
				((CAutomobile *)veh)->Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_SWINGING);
		PedSetInCarCB(NULL, ped);
		return;
	}
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		PedSetInCarCB(NULL, ped);
		return;
	}
	bool isVan = veh->bIsVan;
	bool isBus = veh->bIsBus;
	bool isLow = veh->bLowVehicle;
	switch (ped->m_vehDoor) {
	case CAR_DOOR_LF:
		enterDoor = DOOR_FRONT_LEFT;
		isVan = false;
		break;
	case CAR_DOOR_RF:
		enterDoor = DOOR_FRONT_RIGHT;
		isVan = false;
		break;
	case CAR_DOOR_LR: enterDoor = DOOR_REAR_LEFT; break;
	case CAR_DOOR_RR: enterDoor = DOOR_REAR_RIGHT; break;
	default: break;
	}
	bool closeDoor = true;
	if (veh->IsOpenTopCar() && enterDoor == DOOR_FRONT_LEFT && veh->IsDoorClosed(DOOR_FRONT_LEFT))
		closeDoor = false;
	else if (!ped->m_pMyVehicle->IsDoorMissing(enterDoor)) {
		if (ped->m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR)
			((CAutomobile *)ped->m_pMyVehicle)->Damage.SetDoorStatus(enterDoor, DOOR_STATUS_SWINGING);
	}
	if (veh->pDriver && (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_nPedState == PED_CARJACK)) {
		if (veh->bIsBus) {
			veh->pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
			if (veh->pDriver->IsPlayer()) {
				veh->SetHandbrake(true);
				veh->SetStatus(STATUS_PLAYER_DISABLED);
			}
			veh->pDriver->bBusJacked = true;
			veh->bIsBeingCarJacked = false;
			PedSetInCarCB(NULL, ped);
			if (ped->m_nPedType == PEDTYPE_COP || ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT ||
				ped->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS)
				ped->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
			ped->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 400;
			return;
		}
		if (veh->pDriver != ped && ped->m_vehDoor != CAR_DOOR_LF) {
			if (!veh->pDriver->IsPlayer()) {
				veh->pDriver->bUsePedNodeSeek = true;
				veh->pDriver->m_pNextPathNode = NULL;
				if (veh->pDriver->m_pedStats->m_temper > veh->pDriver->m_pedStats->m_fear &&
					veh->pDriver->CharCreatedBy != MISSION_CHAR && veh->VehicleCreatedBy != MISSION_VEHICLE) {
					veh->pDriver->bGonnaKillTheCarJacker = true;
					veh->pDriver->bFleeAfterExitingCar = false;
					veh->pDriver->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, ped);
					if (veh->pDriver->m_nPedType == PEDTYPE_COP && ped->IsPlayer())
						FindPlayerPed()->SetWantedLevelNoDrop(1);
				} else
					veh->pDriver->bFleeAfterExitingCar = true;
			}
			if ((ped->m_nPedType == PEDTYPE_EMERGENCY && veh->pDriver->m_nPedType == PEDTYPE_EMERGENCY) ||
				(ped->m_nPedType == PEDTYPE_COP && veh->pDriver->m_nPedType == PEDTYPE_COP)) {
				ped->m_objective = OBJECTIVE_ENTER_CAR_AS_PASSENGER;
			} else {
				veh->pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
				if (veh->m_vehType == VEHICLE_TYPE_CAR)
					veh->pDriver->Say(SOUND_PED_CAR_JACKED);
				veh->pDriver->SetRadioStation();
				if (veh->m_nDoorLock == CARLOCK_UNLOCKED && veh->m_vehType == VEHICLE_TYPE_CAR)
					ped->Say(SOUND_PED_CAR_JACKING);
			}
		}
	}
	if (!veh->IsDoorMissing(enterDoor) && closeDoor && !isBus) {
		if (enterDoor == DOOR_FRONT_LEFT || enterDoor == DOOR_REAR_LEFT) {
			if (!isVan) {
				if (isLow)
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_LO_LHS);
				else
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_LHS);
			} else
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_CLOSE_DOOR_REAR_LHS);
		} else {
			if (!isVan) {
				if (isLow)
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_LO_RHS);
				else
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_RHS);
			} else
				ped->m_pVehicleAnim =
					CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_CLOSE_DOOR_REAR_RHS);
		}
		ped->m_pVehicleAnim->SetFinishCallback(PedAnimDoorCloseCB, ped);
	} else
		PedAnimDoorCloseCB(NULL, ped);
}

void
CPed::PedShuffle()
{
	if (m_pMyVehicle->pPassengers[0] != this)
		return;
	if (m_pMyVehicle->pDriver && m_pMyVehicle->pDriver->m_objective != OBJECTIVE_LEAVE_CAR)
		return;
	if (m_pMyVehicle->bLowVehicle)
		m_pVehicleAnim =
			CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_CAR_SHUFFLE_LO_RHS);
	else
		m_pVehicleAnim =
			CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_CAR_SHUFFLE_RHS);
	m_objective = OBJECTIVE_ENTER_CAR_AS_DRIVER;
	m_pMyVehicle->RemovePassenger(this);
	bInVehicle = false;
	m_pVehicleAnim->SetFinishCallback(PedSetInCarCB, this);
}

void
CPed::PedAnimDoorCloseCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CAutomobile *veh = (CAutomobile *)(ped->m_pMyVehicle);
	if (veh == NULL || veh->GetStatus() == STATUS_WRECKED || ped->GetPedState() == PED_DIE ||
		ped->GetPedState() == PED_DEAD)
		return;
	if (ped->GetPedState() != PED_ENTER_CAR && ped->GetPedState() != PED_CARJACK) {
		if (ped->GetPedState() != PED_DRIVING)
			ped->QuitEnteringCar();
		return;
	}
	bool isLow = veh->bLowVehicle;
	if (!veh->bIsBus)
		veh->ProcessOpenDoor(ped->m_vehDoor, ANIM_STD_CAR_CLOSE_DOOR_LHS, 1.0f);
	eDoors door;
	switch (ped->m_vehDoor) {
	case CAR_DOOR_LF: door = DOOR_FRONT_LEFT; break;
	case CAR_DOOR_LR: door = DOOR_REAR_LEFT; break;
	case CAR_DOOR_RF: door = DOOR_FRONT_RIGHT; break;
	case CAR_DOOR_RR: door = DOOR_REAR_RIGHT; break;
	}
	if (veh->Damage.GetDoorStatus(door) == DOOR_STATUS_SWINGING)
		veh->Damage.SetDoorStatus(door, DOOR_STATUS_OK);
	if (door == DOOR_FRONT_LEFT || ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER || veh->bIsBus ||
		veh->m_nNumMaxPassengers == 0) {
		PedSetInCarCB(NULL, ped);
	} else if (ped->m_vehDoor == CAR_DOOR_RF &&
		(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LF ||
			(veh->pDriver != NULL &&
				(veh->pDriver->m_objective != OBJECTIVE_LEAVE_CAR &&
						veh->pDriver->m_objective != OBJECTIVE_LEAVE_CAR_AND_DIE ||
					!veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, NULL))))) {
		if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_nPedState == PED_CARJACK)
			veh->bIsBeingCarJacked = false;
		ped->m_objective = OBJECTIVE_ENTER_CAR_AS_PASSENGER;
		PedSetInCarCB(NULL, ped);
		ped->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
		if (!ped->IsPlayer())
			ped->bFleeAfterExitingCar = true;
		ped->bUsePedNodeSeek = true;
		ped->m_pNextPathNode = NULL;
	} else {
		if (animAssoc)
			animAssoc->blendDelta = -1000.0f;
		if (isLow)
			ped->m_pVehicleAnim = CAnimManager::AddAnimation(
				(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_CAR_SHUFFLE_LO_RHS);
		else
			ped->m_pVehicleAnim =
				CAnimManager::AddAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_CAR_SHUFFLE_RHS);
		ped->m_pVehicleAnim->SetFinishCallback(PedSetInCarCB, ped);
	}
}

void
CPed::SetFormation(eFormation type)
{
	switch (m_pedFormation) {
	case FORMATION_UNDEFINED:
	case FORMATION_REAR:
	case FORMATION_REAR_LEFT:
	case FORMATION_REAR_RIGHT:
	case FORMATION_FRONT_LEFT:
	case FORMATION_FRONT_RIGHT:
	case FORMATION_LEFT:
	case FORMATION_RIGHT: break;
	default: Error("Unknown formation type, PedAI.cpp"); break;
	}
	m_pedFormation = type;
}

CVector
CPed::GetFormationPosition()
{
	if (m_pedInObjective == NULL)
		return GetPosition();
	if (m_pedInObjective->GetPedState() == PED_DEAD) {
		if (m_pedInObjective->m_pedInObjective == NULL) {
			m_pedInObjective = NULL;
			return GetPosition();
		}
		m_pedInObjective = m_pedInObjective->m_pedInObjective;
	}
	CVector leaderPos = m_pedInObjective->GetPosition();
	CVector formationOffset;
	CVector result;
	float offset = 1.75f * (1.0f + CGeneral::GetRandomNumberInRange(0.0f, 0.25f));
	switch (m_pedFormation) {
	case FORMATION_FRONT: formationOffset = CVector(0.0f, offset, 0.0f); break;
	case FORMATION_REAR: formationOffset = CVector(0.0f, -offset, 0.0f); break;
	case FORMATION_FRONT_LEFT: formationOffset = CVector(-offset, offset, 0.0f); break;
	case FORMATION_FRONT_RIGHT: formationOffset = CVector(offset, offset, 0.0f); break;
	case FORMATION_REAR_LEFT: formationOffset = CVector(-offset, -offset, 0.0f); break;
	case FORMATION_REAR_RIGHT: formationOffset = CVector(offset, -offset, 0.0f); break;
	case FORMATION_LEFT: formationOffset = CVector(-offset, 0.0f, 0.0f); break;
	case FORMATION_RIGHT: formationOffset = CVector(offset, 0.0f, 0.0f); break;
	case FORMATION_UNDEFINED:
	default: formationOffset = CVector(0.0f, 0.0f, 0.0f); break;
	}
	result = Multiply3x3(m_pedInObjective->GetMatrix(), formationOffset) + leaderPos;
	return result;
}

void
CPed::PedAnimStepOutCarCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	CPad *pad;
	eDoors door;
	if (animAssoc) {
		if ((animAssoc->GetAnimId() == ANIM_STD_ROLLOUT_LHS || animAssoc->GetAnimId() == ANIM_STD_ROLLOUT_RHS) && ped &&
			ped->m_nPedState == PED_FALL) {
			ped->RestoreHeadingRate();
			return;
		}
		animAssoc->blendDelta = -1000.0f;
		if (animAssoc->GetAnimId() == ANIM_BIKE_GETOFF_BACK)
			ped->RestoreHeadingRate();
	}
	if (veh == NULL) {
		PedSetOutCarCB(NULL, ped);
		return;
	}
	CVector posForZ = ped->GetPosition();
	CPedPlacement::FindZCoorForPed(&posForZ, true);
	if (posForZ.z < veh->GetPosition().z - 0.5f) {
		PedSetOutCarCB(NULL, ped);
		return;
	}
	veh->m_nStaticFrames = 0;
	veh->m_vecMoveSpeed += CVector(0.001f, 0.001f, 0.001f);
	veh->m_vecTurnSpeed += CVector(0.001f, 0.001f, 0.001f);
	if (!veh->bIsBus)
		veh->ProcessOpenDoor(ped->m_vehDoor, ANIM_STD_GETOUT_LHS, 1.0f);
	switch (ped->m_vehDoor) {
	case CAR_DOOR_LF: door = DOOR_FRONT_LEFT; break;
	case CAR_DOOR_LR: door = DOOR_REAR_LEFT; break;
	case CAR_DOOR_RF: door = DOOR_FRONT_RIGHT; break;
	case CAR_DOOR_RR: door = DOOR_REAR_RIGHT; break;
	default: break;
	}
	bool closeDoor = !veh->IsDoorMissing(door);
	if (ped->IsPlayer()) {
		switch (ped->m_nPedType) {
		case PEDTYPE_PLAYER1: pad = CPad::GetPad(0); break;
		case PEDTYPE_PLAYER2: pad = CPad::GetPad(1); break;
		case PEDTYPE_PLAYER3: pad = CPad::GetPad(2); break;
		case PEDTYPE_PLAYER4: pad = CPad::GetPad(3); break;
		}
		bool engineIsIntact =
			veh->m_vehType == VEHICLE_TYPE_CAR && ((CAutomobile *)veh)->Damage.GetEngineStatus() >= 225u;
		if ((!pad->ArePlayerControlsDisabled() && veh->m_nDoorLock != CARLOCK_FORCE_SHUT_DOORS &&
				(pad->GetTarget() || pad->GetLeftStickX() || pad->GetLeftStickY() || pad->GetDPadUp() ||
					pad->GetDPadDown() || pad->GetDPadLeft() || pad->GetDPadRight())) ||
			veh->bIsBus || veh->m_pCarFire || engineIsIntact)
			closeDoor = false;
	}
	if (ped->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE)
		closeDoor = false;
	if (closeDoor) {
		if (!(ped->bFleeAfterExitingCar || ped->bGonnaKillTheCarJacker)) {
			switch (door) {
			case DOOR_FRONT_LEFT:
				ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_LHS);
				break;
			case DOOR_REAR_LEFT:
				if (veh->bIsVan)
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_LHS);
				else
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_LHS);
				break;
			case DOOR_REAR_RIGHT:
				if (veh->bIsVan)
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_RHS);
				else
					ped->m_pVehicleAnim =
						CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_RHS);
				break;
			case DOOR_FRONT_RIGHT:
				ped->m_pVehicleAnim = CAnimManager::AddAnimation(ped->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_RHS);
				break;
			default: break;
			}
		} else if (!veh->IsDoorMissing(door))
			((CAutomobile *)veh)->Damage.SetDoorStatus(door, DOOR_STATUS_SWINGING);
		if (ped->m_pVehicleAnim)
			ped->m_pVehicleAnim->SetFinishCallback(PedSetOutCarCB, ped);
	} else {
		if (!veh->IsDoorMissing(door) && !veh->bIsBus)
			((CAutomobile *)veh)->Damage.SetDoorStatus(door, DOOR_STATUS_SWINGING);
		PedSetOutCarCB(NULL, ped);
	}
}

void
CPed::LineUpPedWithCar(uint32 phase)
{
	CVector neededPos;
	CVector autoZPos;
	bool multExtractedFromAnim = false;
	bool stillGettingInOut = false;
	bool vehIsUpsideDown = false;
	bool multExtractedFromAnimBus = false;
	float zBlend;
	float seatPosMult;
	float animTime, animLength, animFraction; // used for several things

	if (!bChangedSeat && phase != LINE_UP_TO_CAR_2) {
		if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
			if (RslAnimBlendElementGroupGetAssociation(GetClump(), 183) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), 200)) {
				SetPedPositionInCar();
				return;
			}
		} else {
			if (RslAnimBlendElementGroupGetAssociation(GetClump(), 97) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), 98) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), 99) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), 100)) {
				SetPedPositionInCar();
				return;
			}
		}
		bChangedSeat = true;
	}
	if (phase == LINE_UP_TO_CAR_FALL) {
		SetPedPositionInCar();
		autoZPos = GetPosition();
		CPedPlacement::FindZCoorForPed(&autoZPos, true);
		if (m_pVehicleAnim && (m_pVehicleAnim->GetAnimId() == 130 || m_pVehicleAnim->GetAnimId() == 131)) {
			if (autoZPos.z > GetPosition().z)
				GetMatrix().pz = autoZPos.z;
		}
		if (m_pVehicleAnim) {
			if (m_pVehicleAnim->GetAnimId() == 193) {
				if (autoZPos.z > GetPosition().z)
					GetMatrix().pz += (autoZPos.z - GetMatrix().pz) *
						(m_pVehicleAnim->GetCurrentTime() / m_pVehicleAnim->GetTotalLength());
			} else if (m_pVehicleAnim->GetAnimId() == 196) {
				float blendTime = 0.35f;
				if (m_pMyVehicle->GetModelIndex() == MI_FAGGIO || m_pMyVehicle->GetModelIndex() == MI_FREEWAY ||
					m_pMyVehicle->GetModelIndex() == MI_ANGEL || m_pMyVehicle->GetModelIndex() == MI_AVENGER)
					blendTime = 0.55f;
				if (autoZPos.z > GetPosition().z)
					GetMatrix().pz += (autoZPos.z - GetMatrix().pz) * (m_pVehicleAnim->GetCurrentTime() / blendTime);
			}
		}
		return;
	}
	if (phase == LINE_UP_TO_CAR_START)
		m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	CVehicle *veh = m_pMyVehicle;
	float heading = veh->GetForward().Heading(); // not used
	if (veh->GetUp().z <= -0.8f)
		vehIsUpsideDown = true;

	if (vehIsUpsideDown) {
		if (m_vehDoor == CAR_DOOR_RF || m_vehDoor == CAR_DOOR_RR)
			m_fRotationDest = veh->GetForward().Heading() - PI;
		else
			m_fRotationDest = veh->GetForward().Heading();
	} else if (veh->bIsBus) {
		if (RslAnimBlendElementGroupGetAssociation(GetClump(), 130))
			m_fRotationDest = veh->GetForward().Heading();
		else if (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR)
			m_fRotationDest = veh->GetForward().Heading() - HALFPI;
		else
			m_fRotationDest = veh->GetForward().Heading() + HALFPI;
	} else if (m_vehDoor == CAR_WINDSCREEN)
		m_fRotationDest = veh->GetForward().Heading() + PI;
	else
		m_fRotationDest = veh->GetForward().Heading();

	if (m_pVehicleAnim) {
		int32 animId = m_pVehicleAnim->GetAnimId();
		switch (animId) {
		case 84:
		case 124:
		case 178:
		case 179:
		case 180:
		case 181:
		case 182: seatPosMult = 1.0f; break;
		case 75:
		case 91:
			if (veh && veh->m_vehType == VEHICLE_TYPE_CAR && veh->bIsBig) {
				multExtractedFromAnimBus = true;
				zBlend = Min(fGetInBlendTime, m_pVehicleAnim->GetProgress()) / fGetInBlendTime;
			}
			// fall through
		case 67:
		case 76:
		case 92:
		case 110:
			animTime = m_pVehicleAnim->currentTime;
			animLength = m_pVehicleAnim->hierarchy->totalLength;
			animTime = animLength - animTime;
			seatPosMult = animTime / animLength;
			break;
		case 81:
			animTime = m_pVehicleAnim->currentTime;
			animLength = m_pVehicleAnim->hierarchy->totalLength;
			animTime = Max(0.0f, animLength * 0.5f - animTime);
			seatPosMult = animTime / animLength;
			break;
		case 171:
		case 175:
			animTime = m_pVehicleAnim->currentTime;
			animLength = m_pVehicleAnim->hierarchy->totalLength;
			seatPosMult = 1.0f - animTime / animLength;
			break;
		case 63:
		case 64:
		case 65:
		case 66:
			multExtractedFromAnim = true;
			zBlend = Max(0.0f, m_pVehicleAnim->GetCurrentTime() / m_pVehicleAnim->GetTotalLength() - fJackedBlendTime) /
				(1.0f - fJackedBlendTime);
			// fall through
		case 68:
		case 82:
		case 83:
		case 122:
		case 123:
			if (!multExtractedFromAnim) {
				multExtractedFromAnim = true;
				zBlend =
					Max(0.0f, m_pVehicleAnim->GetCurrentTime() / m_pVehicleAnim->GetTotalLength() - fGetInBlendTime) /
					(1.0f - fGetInBlendTime);
			}
			// fall through
		case 128:
		case 129:
		case 173:
		case 177:
		case 194:
		case 195:
			animTime = m_pVehicleAnim->currentTime;
			animLength = m_pVehicleAnim->hierarchy->totalLength;
			seatPosMult = animTime / animLength;
			break;
		case 77:
		case 78:
		case 93:
		case 94:
		case 95:
		case 96: seatPosMult = 0.0f; break;
		default:
			if (veh->m_vehType == VEHICLE_TYPE_BIKE)
				seatPosMult = 0.0f;
			else if (bInVehicle)
				seatPosMult = 0.0f;
			else
				seatPosMult = 1.0f;
			break;
		}
	} else {
		if (veh->m_vehType == VEHICLE_TYPE_BIKE)
			seatPosMult = 0.0f;
		else if (bInVehicle)
			seatPosMult = 0.0f;
		else
			seatPosMult = 1.0f;
	}

	if (phase == LINE_UP_TO_CAR_2)
		neededPos = GetPosition();
	else
		neededPos = GetPositionToOpenCarDoor(veh, m_vehDoor, seatPosMult, this);
	autoZPos = neededPos;
	if (!veh->bIsInWater)
		CPedPlacement::FindZCoorForPed(&autoZPos, true);
	else if (veh->m_vehType == VEHICLE_TYPE_BOAT && veh->IsUpsideDown())
		autoZPos.z += 1.0f;

	if (phase == LINE_UP_TO_CAR_END || phase == LINE_UP_TO_CAR_2) {
		neededPos.z = GetPosition().z;
		if (!veh->bIsBus || vehIsUpsideDown) {
			float nextZSpeed = m_vecMoveSpeed.z - 0.008f * CTimer::GetTimeStep();
			if (neededPos.z + nextZSpeed < autoZPos.z) {
				neededPos.z = autoZPos.z;
				m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			} else {
				m_vecMoveSpeed.z = nextZSpeed;
				ApplyMoveSpeed();
				neededPos.z = GetPosition().z;
			}
		}
	}

	if (autoZPos.z > neededPos.z || veh->m_vehType == VEHICLE_TYPE_BIKE) {
		if (veh->m_vehType == VEHICLE_TYPE_BIKE && m_pVehicleAnim) {
			float bikeBlend;
			if (m_pVehicleAnim->GetAnimId() == 194 || m_pVehicleAnim->GetAnimId() == 195)
				bikeBlend = 1.0f - seatPosMult;
			else if (m_pVehicleAnim->GetAnimId() == 190 || m_pVehicleAnim->GetAnimId() == 191)
				bikeBlend = Min(1.0f, 2.0f * m_pVehicleAnim->GetCurrentTime() / m_pVehicleAnim->GetTotalLength());
			else if (m_pVehicleAnim->GetAnimId() == 192)
				bikeBlend = m_pVehicleAnim->GetCurrentTime() / m_pVehicleAnim->GetTotalLength();
			else if (m_pVehicleAnim->GetAnimId() == 183)
				bikeBlend = 1.0f;
			else
				bikeBlend = 0.0f;
			neededPos.z =
				autoZPos.z + bikeBlend * (veh->GetPosition().z - veh->GetHeightAboveRoad() + FEET_OFFSET - autoZPos.z);
		} else if (multExtractedFromAnim)
			neededPos.z += zBlend * (autoZPos.z - neededPos.z);
		else if (m_pVehicleAnim && m_pVehicleAnim->GetAnimId() != 171 && m_pVehicleAnim->GetAnimId() != 172 &&
			m_pVehicleAnim->GetAnimId() != 176 && m_pVehicleAnim->GetAnimId() != 175) {
			neededPos.z = autoZPos.z;
			m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		} else if (m_pVehicleAnim && m_pVehicleAnim->GetAnimId() != 172 && m_pVehicleAnim->GetAnimId() != 176) {
			animTime = m_pVehicleAnim->currentTime;
			animLength = m_pVehicleAnim->hierarchy->totalLength;
			animTime = animLength - animTime;
			animFraction = animTime / animLength;
			neededPos.z += animFraction * (autoZPos.z - neededPos.z);
		}
	} else if (phase == LINE_UP_TO_CAR_START) {
		float currentZ = GetPosition().z;
		if (neededPos.z > currentZ) {
			if (multExtractedFromAnimBus)
				neededPos.z = currentZ + zBlend * (neededPos.z - currentZ);
			else if (m_pVehicleAnim &&
				(m_pVehicleAnim->GetAnimId() == 91 || m_pVehicleAnim->GetAnimId() == 75 ||
					m_pVehicleAnim->GetAnimId() == 92 || m_pVehicleAnim->GetAnimId() == 76 ||
					m_pVehicleAnim->GetAnimId() == 67 || m_pVehicleAnim->GetAnimId() == 171 ||
					m_pVehicleAnim->GetAnimId() == 175)) {
				animTime = m_pVehicleAnim->currentTime;
				animLength = m_pVehicleAnim->hierarchy->totalLength;
				animTime = animLength - animTime;
				animFraction = animTime / Max(0.1f, m_pVehicleAnim->timeStep);
				neededPos.z = GetPosition().z + (neededPos.z - GetPosition().z) / animFraction;
			} else if (GetPedState() == PED_ENTER_CAR || GetPedState() == PED_CARJACK ||
				(GetPedState() == PED_DRIVING && m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE)) {
				if (GetPosition().z < autoZPos.z)
					neededPos.z = autoZPos.z;
				else
					neededPos.z = GetPosition().z;
			}
		}
	}

	if (CTimer::GetTimeInMilliseconds() < m_nPedStateTimer) {
		stillGettingInOut = true;
		if (veh->m_vehType == VEHICLE_TYPE_BOAT && !bOnBoat)
			stillGettingInOut = false;
	}
	if (stillGettingInOut) {
		float limitedDest = CGeneral::LimitRadianAngle(m_fRotationDest);
		float currentRot = m_fRotationCur;
		CVector unused; //! GUESS: unused, inferred from the size of the frame
		uint32 timeLeft = m_nPedStateTimer - CTimer::GetTimeInMilliseconds();
		animLength = 600.0f;
		animTime = timeLeft;
		if (animLength > 0.0f)
			animFraction = animTime / animLength;
		else
			animFraction = 0.0f;
		if (animFraction <= 0.0f) {
			m_vecOffsetSeek.x = 0.0f;
			m_vecOffsetSeek.y = 0.0f;
		}
		m_vecOffsetSeek.z = 0.0f;
		neededPos = neededPos - animFraction * m_vecOffsetSeek;
		if (currentRot + PI < limitedDest)
			limitedDest -= 2 * PI;
		else if (currentRot - PI > limitedDest)
			limitedDest += 2 * PI;
		currentRot -= (currentRot - limitedDest) * (1.0f - animFraction);
		m_fRotationCur = currentRot;
	} else
		m_fRotationCur = m_fRotationDest;

	if (seatPosMult <= 0.2f && !vehIsUpsideDown && veh->m_vehType != VEHICLE_TYPE_BIKE) {
		CMatrix vehDoorMat(veh->GetMatrix());
		CVector offset;
		CVector pos;
		offset = GetLocalPositionToOpenCarDoor(veh, m_vehDoor, 0.0f, this, 0);
		pos = Multiply3x3(vehDoorMat, offset);
		vehDoorMat.px += pos.x;
		vehDoorMat.py += pos.y;
		vehDoorMat.pz += pos.z;
		if (m_vehDoor == CAR_WINDSCREEN || veh->bIsBus) {
			CMatrix correctionMat;
			if (veh->bIsBus && (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR))
				correctionMat.SetRotateZ(-HALFPI);
			else if (veh->bIsBus && (m_vehDoor == CAR_DOOR_RF || m_vehDoor == CAR_DOOR_RR))
				correctionMat.SetRotateZ(HALFPI);
			else
				correctionMat.SetRotateZ(PI);
			vehDoorMat *= correctionMat;
		}
		SetMatrix(vehDoorMat);
	} else {
		SetPosition(neededPos);
		SetOrientation(0.0f, 0.0f, m_fRotationCur);
	}
}

void
CPed::SetCarJack(CVehicle *car)
{
	eDoors door;
	uint32 doorFlag = 0;
	CPed *pedInSeat = NULL;
	if (car->m_vehType == VEHICLE_TYPE_BOAT)
		return;
	if (car->m_vehType == VEHICLE_TYPE_BIKE) {
		switch (m_vehDoor) {
		case CAR_DOOR_LF:
		case CAR_WINDSCREEN:
			door = DOOR_FRONT_LEFT;
			doorFlag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
			pedInSeat = car->pDriver;
			break;
		case CAR_DOOR_RF:
			door = DOOR_FRONT_RIGHT;
			doorFlag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
			pedInSeat = car->pDriver;
			break;
		case CAR_DOOR_LR:
			door = DOOR_REAR_LEFT;
			doorFlag = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
			pedInSeat = car->pPassengers[0];
			break;
		case CAR_DOOR_RR:
			door = DOOR_REAR_RIGHT;
			doorFlag = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
			pedInSeat = car->pPassengers[0];
			break;
		}
	} else {
		switch (m_vehDoor) {
		case CAR_DOOR_LF:
			door = DOOR_FRONT_LEFT;
			doorFlag = CAR_DOOR_FLAG_LF;
			pedInSeat = car->pDriver;
			break;
		case CAR_DOOR_RF:
			door = DOOR_FRONT_RIGHT;
			doorFlag = CAR_DOOR_FLAG_RF;
			if (car->pPassengers[0])
				pedInSeat = car->pPassengers[0];
			else if (m_nPedType == PEDTYPE_COP)
				pedInSeat = car->pDriver;
			break;
		case CAR_DOOR_LR:
			door = DOOR_REAR_LEFT;
			doorFlag = CAR_DOOR_FLAG_LR;
			pedInSeat = car->pPassengers[1];
			break;
		case CAR_DOOR_RR:
			door = DOOR_REAR_RIGHT;
			doorFlag = CAR_DOOR_FLAG_RR;
			pedInSeat = car->pPassengers[2];
			break;
		}
	}
	if (car->bIsBus)
		pedInSeat = car->pDriver;
	if (m_fHealth <= 0.0f || pedInSeat == NULL)
		return;
	if (!(IsPlayer() || m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS || m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT ||
			CharCreatedBy == MISSION_CHAR ||
			(car->VehicleCreatedBy != MISSION_VEHICLE && car->GetModelIndex() != MI_DODO)))
		return;
	if (pedInSeat->IsPedDoingDriveByShooting())
		return;
	if (pedInSeat->IsPlayer() && !IsPlayer() && (CTimer::GetFrameCounter() & 7) != (m_randomSeed & 7))
		return;
	if (m_nPedState != PED_CARJACK && !(car->m_nGettingInFlags & doorFlag) && !(car->m_nGettingOutFlags & doorFlag) &&
		!car->bIsBeingCarJacked && pedInSeat && pedInSeat->m_nPedState == PED_DRIVING &&
		(car->IsDoorReady(door) || car->IsDoorFullyOpen(door)) && !m_pVehicleAnim)
		SetCarJack_AllClear(car, m_vehDoor, doorFlag);
}

void
CPed::SetCarJack_AllClear(CVehicle *car, uint32 doorNode, uint32 doorFlag)
{
	if (m_nPedState != PED_SEEK_CAR)
		SetStoredState();
	m_pSeekTarget = car;
	m_pSeekTarget->RegisterReference((CEntity **)&m_pSeekTarget);
	SetPedState(PED_CARJACK);
	car->bIsBeingCarJacked = true;
	m_pMyVehicle = (CVehicle *)m_pSeekTarget;
	m_pMyVehicle->RegisterReference((CEntity **)&m_pMyVehicle);
	((CVehicle *)m_pSeekTarget)->m_nNumGettingIn++;
	if (m_nPedType == PEDTYPE_COP)
		Say(SOUND_PED_ARREST_COP);
	else if (car->m_nDoorLock == CARLOCK_UNLOCKED && car->m_vehType == VEHICLE_TYPE_CAR)
		Say(SOUND_PED_CAR_JACKING, 1000);
	CVector carEnterPos;
	carEnterPos = GetPositionToOpenCarDoor(car, m_vehDoor, this);
	car->m_nGettingInFlags |= doorFlag;
	m_vecOffsetSeek = carEnterPos - GetPosition();
	m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 600;
	if (car->m_vehType == VEHICLE_TYPE_BIKE || car->bIsBus) {
		bUsesCollision = false;
		PedAnimAlignCB(NULL, this);
	} else {
		float zDiff = carEnterPos.z - GetPosition().z;
		if (zDiff < 0.0f)
			zDiff = 0.0f;
		bUsesCollision = false;
		if (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR) {
			if (zDiff > 4.4f)
				m_pVehicleAnim =
					CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_ALIGNHI_DOOR_LHS, 4.0f);
			else
				m_pVehicleAnim =
					CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_ALIGN_DOOR_LHS, 4.0f);
		} else {
			if (zDiff > 4.4f)
				m_pVehicleAnim =
					CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_ALIGNHI_DOOR_RHS, 4.0f);
			else
				m_pVehicleAnim =
					CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_ALIGN_DOOR_RHS, 4.0f);
		}
		m_pVehicleAnim->SetFinishCallback(PedAnimAlignCB, this);
	}
}

void
CPed::SetBeingDraggedFromCar(CVehicle *veh, uint32 vehEnterType, bool quickJack)
{
	if (m_nPedState == PED_DRAG_FROM_CAR)
		return;
	HoldPosition();
	bUsesCollision = false;
	m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	m_nLastPedState = PED_IDLE;
	SetMoveState(PEDMOVE_STILL);
	m_pSeekTarget = veh;
	m_pSeekTarget->RegisterReference((CEntity **)&m_pSeekTarget);
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		((CBike *)veh)->bIsBeingPickedUp = true;
		if (this == veh->pPassengers[0] || (vehEnterType == CAR_WINDSCREEN && veh->pPassengers[0] == NULL))
			m_vehDoor = CAR_DOOR_LR;
		else
			m_vehDoor = CAR_DOOR_LF;
	} else
		m_vehDoor = vehEnterType;
	if (m_vehDoor == CAR_DOOR_LF) {
		if (veh->pDriver && veh->pDriver->IsPlayer())
			veh->SetStatus(STATUS_PLAYER_DISABLED);
		else
			veh->SetStatus(STATUS_ABANDONED);
	}
	RemoveInCarAnims(false);
	SetMoveState(PEDMOVE_NONE);
	if (veh->m_vehType == VEHICLE_TYPE_BIKE)
		LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
	else
		LineUpPedWithCar(LINE_UP_TO_CAR_START);
	m_pVehicleAnim = NULL;
	SetPedState(PED_DRAG_FROM_CAR);
	bChangedSeat = false;
	bWillBeQuickJacked = quickJack;
	SetOrientation(0.0f, 0.0f, m_fRotationCur);
	if (veh->m_vehType == VEHICLE_TYPE_CAR)
		Say(SOUND_PED_CAR_JACKED);
	SetRadioStation();
	uint32 doorFlag = 0;
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		if (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_RF || m_vehDoor == CAR_WINDSCREEN)
			doorFlag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
		else if (m_vehDoor == CAR_DOOR_LR || m_vehDoor == CAR_DOOR_RR)
			doorFlag = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
	} else {
		switch (m_vehDoor) {
		case CAR_DOOR_LF: doorFlag = CAR_DOOR_FLAG_LF; break;
		case CAR_DOOR_LR: doorFlag = CAR_DOOR_FLAG_LR; break;
		case CAR_DOOR_RF: doorFlag = CAR_DOOR_FLAG_RF; break;
		case CAR_DOOR_RR: doorFlag = CAR_DOOR_FLAG_RR; break;
		default: break;
		}
	}
	veh->m_nGettingOutFlags |= doorFlag;
}

void
CPed::unk_312B88()
{
}

void
CPed::DoBumpNoiseWhenPassengerPulledOut()
{
	if (!m_pVehicleAnim || unk_7E0)
		return;
	CAnimBlendAssociation *anim = m_pVehicleAnim;
	float animTime = anim->currentTime;
	if (anim->animId == ANIM_STD_JACKEDCAR_RHS && animTime > 0.6f) {
		unk_7E0 = 1;
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_186, 3.0f);
	} else if (m_pVehicleAnim->animId == ANIM_STD_JACKEDCAR_LO_RHS && m_pVehicleAnim->currentTime > 1.2f) {
		unk_7E0 = 1;
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_187, 3.0f);
	} else if (m_pVehicleAnim->animId == ANIM_STD_JACKEDCAR_LHS && m_pVehicleAnim->currentTime > 1.8f) {
		unk_7E0 = 1;
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_187, 3.0f);
	} else if (m_pVehicleAnim->animId == ANIM_STD_JACKEDCAR_LO_LHS && m_pVehicleAnim->currentTime > 1.2f) {
		unk_7E0 = 1;
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_187, 3.0f);
	} else if (m_pVehicleAnim->animId == ANIM_STD_QUICKJACKED && m_pVehicleAnim->currentTime > 1.6f) {
		unk_7E0 = 1;
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_GOLF_CLUB_SWING, 3.0f);
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_STEP_START, 1.0f);
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_STEP_END, 1.0f);
		Say(SOUND_PED_DEFEND);
	}
}

void
CPed::BeingDraggedFromCar()
{
	static float mult = 5.0f;
	if (m_pVehicleAnim) {
		if (m_pVehicleAnim->animId == ANIM_STD_JACKEDCAR_LHS && bBodyPartJustCameOff &&
			m_pVehicleAnim->currentTime > 1.4f) {
			PedSetDraggedOutCarCB(m_pVehicleAnim, this);
			return;
		}
		if (m_pVehicleAnim->animId == ANIM_BIKE_HIT)
			LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
		else if (m_pVehicleAnim->currentTime > 1.4f)
			LineUpPedWithCar(LINE_UP_TO_CAR_2);
		else {
			m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			LineUpPedWithCar(LINE_UP_TO_CAR_START);
		}
		DoBumpNoiseWhenPassengerPulledOut();
		if (m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE) {
			if (m_pMyVehicle)
				m_pMyVehicle->ProcessOpenDoor(m_vehDoor, ANIM_STD_NUM, mult * m_pVehicleAnim->currentTime);
		}
		return;
	}
	unk_7E0 = 0;
	CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 1000.0f);
	if (m_pMyVehicle && m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
		m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ((CBike *)m_pMyVehicle)->m_bikeAnimType, ANIM_BIKE_HIT);
	} else if (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR) {
		if (bWillBeQuickJacked && m_vehDoor == CAR_DOOR_LF)
			m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_QUICKJACKED);
		else if (m_pMyVehicle->bLowVehicle)
			m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LO_LHS);
		else
			m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LHS);
	} else if (m_vehDoor == CAR_DOOR_RF || m_vehDoor == CAR_DOOR_RR) {
		if (m_pMyVehicle->bLowVehicle)
			m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_JACKEDCAR_LO_RHS);
		else {
			m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_JACKEDCAR_RHS);
			if (bBodyPartJustCameOff)
				m_pVehicleAnim->flags |= 0x40;
		}
	}
	m_pVehicleAnim->SetFinishCallback(PedSetDraggedOutCarCB, this);
	if (m_pMyVehicle && m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE)
		LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
	else
		LineUpPedWithCar(LINE_UP_TO_CAR_START);
}

void
CPed::SetEnterCar(CVehicle *car, uint32 unused)
{
	if (CCranes::IsThisCarBeingCarriedByAnyCrane(car)) {
		RestorePreviousState();
		RestorePreviousObjective();
		return;
	}
	uint32 doorFlag;
	eDoors door;
	if (car->m_vehType == VEHICLE_TYPE_BIKE) {
		switch (m_vehDoor) {
		case CAR_DOOR_LF:
		case CAR_WINDSCREEN:
			door = DOOR_FRONT_LEFT;
			doorFlag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
			break;
		case CAR_DOOR_LR:
			door = DOOR_REAR_LEFT;
			doorFlag = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
			break;
		case CAR_DOOR_RF:
			door = DOOR_FRONT_RIGHT;
			doorFlag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
			break;
		case CAR_DOOR_RR:
			door = DOOR_REAR_RIGHT;
			doorFlag = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
			break;
		default: doorFlag = 0; break;
		}
	} else {
		switch (m_vehDoor) {
		case CAR_DOOR_LF:
			door = DOOR_FRONT_LEFT;
			doorFlag = car->m_nNumMaxPassengers ? CAR_DOOR_FLAG_LF : CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
			break;
		case CAR_DOOR_LR:
			door = DOOR_REAR_LEFT;
			doorFlag = car->m_nNumMaxPassengers ? CAR_DOOR_FLAG_LR : CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
			break;
		case CAR_DOOR_RF:
			door = DOOR_FRONT_RIGHT;
			doorFlag = CAR_DOOR_FLAG_RF;
			break;
		case CAR_DOOR_RR:
			door = DOOR_REAR_RIGHT;
			doorFlag = CAR_DOOR_FLAG_RR;
			break;
		default: doorFlag = 0; break;
		}
	}
	if (IsPedInControl() && m_fHealth > 0.0f && !(car->m_nGettingInFlags & doorFlag) &&
		!(car->m_nGettingOutFlags & doorFlag) && !car->bIsBeingCarJacked &&
		(doorFlag == 0 || car->IsDoorReady(door) || car->IsDoorFullyOpen(door)) && !m_pVehicleAnim) {
		if (car->m_vehType != VEHICLE_TYPE_BIKE) {
			if ((m_vehDoor == CAR_DOOR_LF && car->pDriver && car->pDriver->bDontDragMeOutCar) ||
				(m_vehDoor == CAR_DOOR_LR && car->pPassengers[1] && car->pPassengers[1]->bDontDragMeOutCar) ||
				(m_vehDoor == CAR_DOOR_RR && car->pPassengers[2] && car->pPassengers[2]->bDontDragMeOutCar)) {
				QuitEnteringCar();
				return;
			}
		}
		SetEnterCar_AllClear(car, m_vehDoor, doorFlag);
	} else
		SetMoveState(PEDMOVE_STILL);
}

void
CPed::SetEnterCar_AllClear(CVehicle *car, uint32 doorNode, uint32 doorFlag)
{
	float zDiff = 0.0f;
	car->m_nGettingInFlags |= doorFlag;
	bVehEnterDoorIsBlocked = false;
	if (m_nPedState != PED_SEEK_CAR && m_nPedState != PED_SEEK_IN_BOAT)
		SetStoredState();
	m_pSeekTarget = car;
	m_pSeekTarget->RegisterReference((CEntity **)&m_pSeekTarget);
	m_vehDoor = doorNode;
	SetPedState(PED_ENTER_CAR);
	if (m_vehDoor == CAR_DOOR_RF && m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER && car->m_vehType != VEHICLE_TYPE_BIKE)
		car->bIsBeingCarJacked = true;
	m_pMyVehicle = (CVehicle *)m_pSeekTarget;
	m_pMyVehicle->RegisterReference((CEntity **)&m_pMyVehicle);
	((CVehicle *)m_pSeekTarget)->m_nNumGettingIn++;
	bUsesCollision = false;
	CVector doorOpenPos;
	doorOpenPos = GetPositionToOpenCarDoor(car, m_vehDoor, this);
	if (!m_pMyVehicle->bIsBus)
		zDiff = doorOpenPos.z - GetPosition().z;
	if (zDiff < 0.0f)
		zDiff = 0.0f;
	m_vecOffsetSeek = doorOpenPos - GetPosition();
	m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 600;
	if (car->m_vehType == VEHICLE_TYPE_BOAT) {
		if (car->pHandling->Flags & HANDLING_SIT_IN_BOAT)
			m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f);
		else
			m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE, 100.0f);
		PedSetInCarCB(NULL, this);
		bVehExitWillBeInstant = true;
	} else if (car->m_vehType == VEHICLE_TYPE_BIKE) {
		PedAnimAlignCB(NULL, this);
		car->AutoPilot.m_nCruiseSpeed = 0;
	} else if (car->bIsBus) {
		PedAnimAlignCB(NULL, this);
	} else {
		if (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR) {
			if (zDiff > 4.4f)
				m_pVehicleAnim =
					CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_ALIGNHI_DOOR_LHS, 4.0f);
			else
				m_pVehicleAnim =
					CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_ALIGN_DOOR_LHS, 4.0f);
		} else {
			if (zDiff > 4.4f)
				m_pVehicleAnim =
					CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_ALIGNHI_DOOR_RHS, 4.0f);
			else
				m_pVehicleAnim =
					CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_ALIGN_DOOR_RHS, 4.0f);
		}
		m_pVehicleAnim->SetFinishCallback(PedAnimAlignCB, this);
	}
}

void
CPed::EnterCar()
{
	CVehicle *veh = m_pMyVehicle;
	if (IsPlayer()) {
		bKnockedUpIntoAir = false;
		bKnockedOffBike = false;
	}
	if (m_pMyVehicle == NULL || m_pMyVehicle->GetStatus() == STATUS_WRECKED || m_fHealth <= 1.0f) {
		QuitEnteringCar();
		SetDie();
		return;
	}
	CVector posForDoor;
	posForDoor = GetPositionToOpenCarDoor(veh, m_vehDoor, this);
	//! GUESS: inferred from SetEnterCar_AllClear; the clamped height is no longer used
	float zDiff = posForDoor.z - GetPosition().z;
	if (zDiff < 0.0f)
		zDiff = 0.0f; // not used
	if (veh->CanPedOpenLocks(this) && m_vehDoor && m_pVehicleAnim) {
		veh->ProcessOpenDoor(m_vehDoor, m_pVehicleAnim->animId, m_pVehicleAnim->currentTime);
	}
	bIsInTheAir = false;
	LineUpPedWithCar(LINE_UP_TO_CAR_START);
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		CBike *bike = (CBike *)veh;
		if (bike->GetStatus() == STATUS_ABANDONED && !bike->bIsBeingPickedUp && m_pVehicleAnim) {
			if ((m_pVehicleAnim->GetAnimId() == ANIM_STD_BIKE_PICKUP_LHS ||
					m_pVehicleAnim->GetAnimId() == ANIM_STD_BIKE_PICKUP_RHS) &&
				m_pVehicleAnim->currentTime > 0.4667f)
				bike->bIsBeingPickedUp = true;
			else if ((m_pVehicleAnim->GetAnimId() == ANIM_STD_BIKE_PULLUP_LHS ||
						 m_pVehicleAnim->GetAnimId() == ANIM_STD_BIKE_PULLUP_RHS) &&
				m_pVehicleAnim->currentTime > 0.4667f)
				bike->bIsBeingPickedUp = true;
		} else if (m_nPedState == PED_CARJACK && m_pVehicleAnim) {
			if (m_pVehicleAnim->currentTime > 0.4f && m_pVehicleAnim->currentTime - m_pVehicleAnim->timeStep <= 0.4f) {
				if (m_pVehicleAnim->GetAnimId() == ANIM_BIKE_KICK)
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_187, 3.0f);
				else if (m_pVehicleAnim->GetAnimId() == ANIM_STD_BIKE_ELBOW_LHS ||
					m_pVehicleAnim->GetAnimId() == ANIM_STD_BIKE_ELBOW_RHS)
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_186, 3.0f);
			}
		}
	}
}

void
CPed::QuitEnteringCar()
{
	CVehicle *veh = m_pMyVehicle;
	if (m_pVehicleAnim)
		m_pVehicleAnim->blendDelta = -1000.0f;
	RestartNonPartialAnims();
	if (!RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_IDLE))
		CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 100.0f);
	if (veh) {
		if (m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || m_nPedState == PED_CARJACK)
			veh->bIsBeingCarJacked = false;
		if (veh->m_nNumGettingIn != 0)
			veh->m_nNumGettingIn--;
		if (m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER)
			if ((int)veh->GetModelIndex() != MI_AMBULAN)
				RestorePreviousObjective();
		if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
			if (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_RF)
				veh->m_nGettingInFlags &= ~(CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF);
			else if (m_vehDoor == CAR_DOOR_LR || m_vehDoor == CAR_DOOR_RR)
				veh->m_nGettingInFlags &= ~(CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR);
			((CBike *)veh)->bIsBeingPickedUp = false;
		} else {
			switch (m_vehDoor) {
			case CAR_DOOR_LF:
				if (veh->m_nNumMaxPassengers)
					veh->m_nGettingInFlags &= ~CAR_DOOR_FLAG_LF;
				else
					veh->m_nGettingInFlags &= ~(CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR);
				break;
			case CAR_DOOR_LR:
				if (veh->m_nNumMaxPassengers)
					veh->m_nGettingInFlags &= ~CAR_DOOR_FLAG_LR;
				else
					veh->m_nGettingInFlags &= ~(CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR);
				break;
			case CAR_DOOR_RF: veh->m_nGettingInFlags &= ~CAR_DOOR_FLAG_RF; break;
			case CAR_DOOR_RR: veh->m_nGettingInFlags &= ~CAR_DOOR_FLAG_RR; break;
			default: break;
			}
		}
	}
	SetUsesCollision(true);
	if (!DyingOrDead())
		SetIdle();
	else if (m_pVehicleAnim) {
		m_pVehicleAnim->blendDelta = -4.0f;
		m_pVehicleAnim->flags |= ASSOC_DELETEFADEDOUT;
		m_pVehicleAnim->flags &= ~ASSOC_RUNNING;
	}
	m_pVehicleAnim = NULL;
	if (veh && veh->VehicleCreatedBy == RANDOM_VEHICLE && veh->AutoPilot.m_nCruiseSpeed == 0)
		veh->AutoPilot.m_nCruiseSpeed = 17;
}

void
CPed::SetExitBoat(CVehicle *boat)
{
	SetPedState(PED_IDLE);
	CVector newPos = GetPosition();
	CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 100.0f);
	RemoveInCarAnims(false);
	if (boat->IsUpsideDown()) {
		newPos = CModelInfo::ms_modelInfoPtrs[boat->GetModelIndex()]->GetColModel()->boundingBox.min;
		newPos.x = 0.0f;
		newPos.y = 0.0f;
		newPos = boat->GetMatrix() * newPos;
		newPos.z += 1.0f;
		m_vehDoor = CAR_DOOR_RF;
		PedSetOutCarCB(NULL, this);
		SetIsStanding(true);
		m_pCurSurface = boat;
		m_pCurSurface->RegisterReference((CEntity **)&m_pCurSurface);
		m_pCurrentPhysSurface = boat;
	} else {
		if (boat->GetModelIndex() == (uint32)-1000) {
			if (!boat->bIsInWater) {
				m_vehDoor = CAR_DOOR_RF;
				PedSetOutCarCB(NULL, this);
				SetIsStanding(true);
				SetMoveState(PEDMOVE_STILL);
				bTryingToReachDryLand = true;
				newPos = boat->GetPosition() +
					CModelInfo::ms_modelInfoPtrs[boat->GetModelIndex()]->GetColModel()->boundingBox.max.x * 0.6f *
						boat->GetRight() +
					(CModelInfo::ms_modelInfoPtrs[boat->GetModelIndex()]->GetColModel()->boundingBox.min.z + 1.04f) *
						boat->GetUp();
				SetPosition(newPos);
				if (m_pMyVehicle) {
					PositionPedOutOfCollision();
				} else {
					m_pMyVehicle = boat;
					PositionPedOutOfCollision();
					m_pMyVehicle = NULL;
				}
				return;
			}
			newPos.z += 2.0f;
		}
		m_vehDoor = CAR_DOOR_RF;
		PedSetOutCarCB(NULL, this);
		SetIsStanding(true);
		m_pCurSurface = boat;
		m_pCurSurface->RegisterReference((CEntity **)&m_pCurSurface);
		m_pCurrentPhysSurface = boat;
		CColPoint foundCol;
		CEntity *foundEnt = NULL;
		newPos.z += 1.0f;
		if (CWorld::ProcessVerticalLine(
				newPos, newPos.z - 2.4f, foundCol, foundEnt, false, true, false, false, false, false, NULL))
			newPos.z = foundCol.GetPoint().z + 1.04f;
	}
	SetPosition(newPos);
	SetMoveState(PEDMOVE_STILL);
	m_vecMoveSpeed = boat->m_vecMoveSpeed;
}

void
CPed::SetExitCar(CVehicle *veh, uint32 wantedDoorNode)
{
	//! GUESS: unused, inferred from the size of the frame
	CVector unk; // not used
	//! GUESS: unused, inferred from the size of the frame
	CVector exitPos;
	uint32 optedDoorNode = wantedDoorNode;
	bool isLow = veh->bLowVehicle;
	bool canJumpOut = false;
	bool teleportNeeded = false;
	if (!veh->CanPedExitCar(false)) {
		if (IsPlayer()) {
			if (veh->m_vehType == VEHICLE_TYPE_BIKE)
				canJumpOut = veh->CanPedJumpOffBike();
			else
				canJumpOut = veh->CanPedJumpOutCar();
		}
		if (!canJumpOut) {
			if (veh->pDriver) {
				if (!veh->pDriver->IsPlayer()) {
					veh->AutoPilot.m_nCruiseSpeed = 0;
					veh->AutoPilot.m_nCarMission = MISSION_NONE;
				} else if (veh->pDriver != this) {
					m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 5000;
					if (bUnk1A4_1)
						bHeldHostageInCar = true;
				}
			}
			return;
		}
	}
	if (m_nPedState == PED_EXIT_CAR || m_nPedState == PED_DRAG_FROM_CAR)
		return;
	m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
	if (wantedDoorNode == 0) {
		optedDoorNode = CAR_DOOR_LF;
		if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
			if (canJumpOut) {
				optedDoorNode = CAR_BOOT;
				if (veh->pPassengers[0] == this)
					optedDoorNode = CAR_BUMP_REAR;
			} else if (veh->pPassengers[0] == this)
				optedDoorNode = CAR_DOOR_LR;
		} else if (veh->bIsBus) {
			optedDoorNode = CAR_DOOR_LF;
		} else if (veh->pDriver == this) {
			optedDoorNode = CAR_DOOR_LF;
		} else if (veh->pPassengers[0] == this) {
			optedDoorNode = CAR_DOOR_RF;
		} else if (veh->pPassengers[1] == this) {
			optedDoorNode = CAR_DOOR_LR;
		} else if (veh->pPassengers[2] == this) {
			optedDoorNode = CAR_DOOR_RR;
		} else {
			for (int i = 3; i < veh->m_nNumMaxPassengers; i++) {
				if (veh->pPassengers[i] == this) {
					if (i & 1)
						optedDoorNode = CAR_DOOR_RR;
					else
						optedDoorNode = CAR_DOOR_LR;
					break;
				}
			}
		}
	}
	bool someoneEntersFromOurExitDoor = false;
	bool someoneExitsFromOurExitDoor = false;
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		switch (optedDoorNode) {
		case CAR_DOOR_LF:
		case CAR_DOOR_RF:
		case CAR_BOOT:
			if (veh->m_nGettingInFlags & (CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF))
				someoneEntersFromOurExitDoor = true;
			break;
		case CAR_DOOR_LR:
		case CAR_DOOR_RR:
		case CAR_BUMP_REAR:
			if (veh->m_nGettingInFlags & (CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR))
				someoneEntersFromOurExitDoor = true;
			break;
		default: break;
		}
	} else {
		switch (optedDoorNode) {
		case CAR_DOOR_LF:
			if (veh->m_nGettingInFlags & CAR_DOOR_FLAG_LF)
				someoneEntersFromOurExitDoor = true;
			if (veh->m_nGettingOutFlags & CAR_DOOR_FLAG_LF)
				someoneExitsFromOurExitDoor = true;
			break;
		case CAR_DOOR_LR:
			if (veh->m_nGettingInFlags & CAR_DOOR_FLAG_LR)
				someoneEntersFromOurExitDoor = true;
			if (veh->m_nGettingOutFlags & CAR_DOOR_FLAG_LR)
				someoneExitsFromOurExitDoor = true;
			break;
		case CAR_DOOR_RF:
			if (veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF)
				someoneEntersFromOurExitDoor = true;
			if (veh->m_nGettingOutFlags & CAR_DOOR_FLAG_RF)
				someoneExitsFromOurExitDoor = true;
			break;
		case CAR_DOOR_RR:
			if (veh->m_nGettingInFlags & CAR_DOOR_FLAG_RR)
				someoneEntersFromOurExitDoor = true;
			if (veh->m_nGettingOutFlags & CAR_DOOR_FLAG_RR)
				someoneExitsFromOurExitDoor = true;
			break;
		default: break;
		}
	}
	if (someoneEntersFromOurExitDoor && m_objective == OBJECTIVE_LEAVE_CAR) {
		RestorePreviousObjective();
		return;
	}
	if (someoneExitsFromOurExitDoor && !(m_nPedType == PEDTYPE_COP && veh->bIsBus))
		return;
	bool thereIsRoom;
	if (canJumpOut) {
		exitPos = GetPosition();
		thereIsRoom = true;
	} else {
		exitPos = GetPositionToOpenCarDoor(veh, optedDoorNode, this);
		thereIsRoom = veh->IsRoomForPedToLeaveCar(optedDoorNode, NULL);
	}
	if (!thereIsRoom) {
		uint32 firstOptedDoor = optedDoorNode;
		bool trySideSeat = false;
		CPed *pedOnSideSeat;
		if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
			switch (optedDoorNode) {
			case CAR_DOOR_RF: optedDoorNode = CAR_DOOR_LF; break;
			case CAR_DOOR_LR: optedDoorNode = CAR_DOOR_RR; break;
			case CAR_DOOR_LF: optedDoorNode = CAR_DOOR_RF; break;
			case CAR_DOOR_RR: optedDoorNode = CAR_DOOR_LR; break;
			default: break;
			}
		} else {
			switch (optedDoorNode) {
			case CAR_DOOR_LF:
				if (veh->pPassengers[0] == NULL && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF) &&
					!(veh->m_nGettingOutFlags & CAR_DOOR_FLAG_RF))
					optedDoorNode = CAR_DOOR_RF;
				else {
					pedOnSideSeat = veh->pPassengers[0];
					trySideSeat = true;
				}
				break;
			case CAR_DOOR_LR:
				if (veh->pPassengers[2] == NULL && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RR) &&
					!(veh->m_nGettingOutFlags & CAR_DOOR_FLAG_RR))
					optedDoorNode = CAR_DOOR_RR;
				else {
					pedOnSideSeat = veh->pPassengers[2];
					trySideSeat = true;
				}
				break;
			case CAR_DOOR_RF:
				if (veh->pDriver == NULL && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LF) &&
					!(veh->m_nGettingOutFlags & CAR_DOOR_FLAG_LF))
					optedDoorNode = CAR_DOOR_LF;
				else {
					pedOnSideSeat = veh->pDriver;
					trySideSeat = true;
				}
				break;
			case CAR_DOOR_RR:
				if (veh->pPassengers[1] == NULL && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LR) &&
					!(veh->m_nGettingOutFlags & CAR_DOOR_FLAG_LR))
					optedDoorNode = CAR_DOOR_LR;
				else {
					pedOnSideSeat = veh->pPassengers[1];
					trySideSeat = true;
				}
				break;
			default: break;
			}
		}
		if (trySideSeat) {
			if (pedOnSideSeat == NULL)
				return;
			if (!IsPlayer() && CharCreatedBy != MISSION_CHAR)
				return;
			switch (optedDoorNode) {
			case CAR_DOOR_RF: optedDoorNode = CAR_DOOR_LF; break;
			case CAR_DOOR_LR: optedDoorNode = CAR_DOOR_RR; break;
			case CAR_DOOR_LF: optedDoorNode = CAR_DOOR_RF; break;
			case CAR_DOOR_RR: optedDoorNode = CAR_DOOR_LR; break;
			default: break;
			}
		}
		exitPos = GetPositionToOpenCarDoor(veh, optedDoorNode, this);
		if (!veh->IsRoomForPedToLeaveCar(optedDoorNode, NULL)) {
			if (!IsPlayer() && CharCreatedBy != MISSION_CHAR)
				return;
			optedDoorNode = firstOptedDoor; // needed for PositionPedOutOfCollision()
			m_vehDoor = optedDoorNode;
			PositionPedOutOfCollision();
			teleportNeeded = true;
		}
	}
	if (!someoneExitsFromOurExitDoor && (optedDoorNode == CAR_DOOR_LF || optedDoorNode == CAR_DOOR_RF) && !IsPlayer() &&
		m_nPedType != PEDTYPE_COP) {
		int playerState = FindPlayerPed()->m_nPedState;
		if (playerState == PED_EXIT_CAR)
			return;
		if (playerState == PED_IDLE) {
			CVector doorPos = GetPositionToOpenCarDoor(veh, optedDoorNode);
			CVector dist = FindPlayerPed()->GetPosition() - doorPos;
			if (dist.MagnitudeSqr() < sq(0.6f))
				return;
		}
	}
	if (!teleportNeeded && veh->IsOnItsSide()) {
		m_vehDoor = optedDoorNode;
		PositionPedOutOfCollision();
		teleportNeeded = true;
	}
	if (m_nPedState == PED_FLEE_POS) {
		m_nLastPedState = PED_FLEE_POS;
		m_nPrevMoveState = PEDMOVE_RUN;
		SetMoveState(PEDMOVE_SPRINT);
	} else {
		m_nLastPedState = PED_IDLE;
		m_nPrevMoveState = PEDMOVE_STILL;
		SetMoveState(PEDMOVE_STILL);
	}
	bUsesCollision = false;
	m_pSeekTarget = veh;
	m_pSeekTarget->RegisterReference((CEntity **)&m_pSeekTarget);
	m_vehDoor = optedDoorNode;
	SetPedState(PED_EXIT_CAR);
	if (m_pVehicleAnim && m_pVehicleAnim->flags & ASSOC_PARTIAL)
		m_pVehicleAnim->blendDelta = -1000.0f;
	RemoveInCarAnims(false);
	SetMoveState(PEDMOVE_NONE);
	CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 100.0f);
	veh->AutoPilot.m_nCruiseSpeed = 0;
	if (teleportNeeded) {
		PedSetOutCarCB(NULL, this);
	} else {
		if (veh->GetUp().z <= -0.8f && veh->m_vehType != VEHICLE_TYPE_BIKE) {
			if (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR)
				m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CRAWLOUT_LHS);
			else if (m_vehDoor == CAR_DOOR_RF || m_vehDoor == CAR_DOOR_RR)
				m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CRAWLOUT_RHS);
			m_pVehicleAnim->SetFinishCallback(PedSetOutCarCB, this);
			HoldPosition();
		} else if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
			CBike *bike = (CBike *)veh;
			switch (m_vehDoor) {
			case CAR_BUMP_REAR:
			case CAR_BOOT:
				m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), bike->m_bikeAnimType, ANIM_BIKE_GETOFF_BACK);
				break;
			case CAR_DOOR_LF:
			case CAR_DOOR_LR:
				m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), bike->m_bikeAnimType, ANIM_BIKE_GETOFF_LHS);
				break;
			case CAR_DOOR_RF:
			case CAR_DOOR_RR:
				m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), bike->m_bikeAnimType, ANIM_BIKE_GETOFF_RHS);
				break;
			default: break;
			}
			uint8 exitFlags = 0;
			switch (m_vehDoor) {
			case CAR_DOOR_LF:
			case CAR_DOOR_RF:
			case CAR_BOOT: exitFlags = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF; break;
			case CAR_DOOR_LR:
			case CAR_DOOR_RR:
			case CAR_BUMP_REAR: exitFlags = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR; break;
			default: break;
			}
			if (m_vehDoor != CAR_BOOT && m_vehDoor != CAR_BUMP_REAR) {
				veh->m_nGettingOutFlags |= exitFlags;
				m_pVehicleAnim->SetFinishCallback(PedAnimStepOutCarCB, this);
			} else {
				m_pVehicleAnim->SetFinishCallback(RestoreHeadingRateCB, this);
				m_headingRate = 0.0f;
			}
			HoldPosition();
		} else {
			switch (m_vehDoor) {
			case CAR_DOOR_LF:
				if (canJumpOut)
					m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_ROLLOUT_LHS);
				else if (veh->bIsBus)
					m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_COACH, ANIM_STD_COACH_GET_OUT_LHS);
				else if (isLow)
					m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_LO_LHS);
				else
					m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_LHS);
				break;
			case CAR_DOOR_LR:
				if (canJumpOut)
					m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_ROLLOUT_LHS);
				else if (veh->bIsVan)
					m_pVehicleAnim =
						CAnimManager::AddAnimation(GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_GET_OUT_REAR_LHS);
				else if (isLow)
					m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_LO_LHS);
				else
					m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_LHS);
				break;
			case CAR_DOOR_RF:
				if (canJumpOut)
					m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_ROLLOUT_RHS);
				else if (veh->bIsBus)
					m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_COACH, ANIM_STD_COACH_GET_OUT_LHS);
				else if (isLow)
					m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_LO_RHS);
				else
					m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_RHS);
				break;
			case CAR_DOOR_RR:
				if (canJumpOut)
					m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_ROLLOUT_RHS);
				else if (veh->bIsVan)
					m_pVehicleAnim =
						CAnimManager::AddAnimation(GetClump(), ASSOCGRP_VAN, ANIM_STD_VAN_GET_OUT_REAR_RHS);
				else if (isLow)
					m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_LO_RHS);
				else
					m_pVehicleAnim = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_GETOUT_RHS);
				break;
			default: break;
			}
			HoldPosition();
			if (!bBusJacked && !canJumpOut) {
				uint8 exitFlags = 0;
				switch (m_vehDoor) {
				case CAR_DOOR_LF: exitFlags = CAR_DOOR_FLAG_LF; break;
				case CAR_DOOR_LR: exitFlags = CAR_DOOR_FLAG_LR; break;
				case CAR_DOOR_RF: exitFlags = CAR_DOOR_FLAG_RF; break;
				case CAR_DOOR_RR: exitFlags = CAR_DOOR_FLAG_RR; break;
				default: break;
				}
				veh->m_nGettingOutFlags |= exitFlags;
			}
			if (canJumpOut)
				m_pVehicleAnim->SetFinishCallback(RestoreHeadingRateCB, this);
			else
				m_pVehicleAnim->SetFinishCallback(PedAnimStepOutCarCB, this);
		}
	}
	bChangedSeat = false;
	if (veh->bIsBus)
		bRenderPedInCar = true;
	SetRadioStation();
	if (this == veh->pDriver) {
		if (IsPlayer())
			veh->SetStatus(STATUS_PLAYER_DISABLED);
		else
			veh->SetStatus(STATUS_ABANDONED);
	}
}

void
CPed::ExitCar()
{
	CVehicle *veh = m_pMyVehicle;
	if (!m_pVehicleAnim)
		return;
	AnimationId exitAnim = (AnimationId)m_pVehicleAnim->animId;
	float animTime = m_pVehicleAnim->currentTime;
	if (exitAnim == ANIM_BIKE_GETOFF_BACK) {
		float knockOffTime = 0.35f;
		if (veh->GetModelIndex() == MI_FAGGIO || veh->GetModelIndex() == MI_FREEWAY ||
			veh->GetModelIndex() == MI_ANGEL || veh->GetModelIndex() == MI_AVENGER)
			knockOffTime = 0.55f;
		if (animTime > knockOffTime && m_pMyVehicle && m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE)
			((CBike *)m_pMyVehicle)->KnockOffRider(WEAPONTYPE_UNARMED, 0, this, false);
		else
			LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
	} else if (exitAnim == ANIM_STD_ROLLOUT_LHS || exitAnim == ANIM_STD_ROLLOUT_RHS) {
		if (animTime > 0.07f && veh && (veh->m_vehType == VEHICLE_TYPE_CAR || veh->bIsBus)) {
			if (exitAnim == ANIM_STD_ROLLOUT_LHS)
				((CAutomobile *)veh)->KnockPedOutCar(WEAPONTYPE_UNIDENTIFIED, CAR_DOOR_LF, this);
			else
				((CAutomobile *)veh)->KnockPedOutCar(WEAPONTYPE_UNIDENTIFIED, CAR_DOOR_RF, this);
		} else
			LineUpPedWithCar(LINE_UP_TO_CAR_FALL);
	} else {
		veh->ProcessOpenDoor(m_vehDoor, exitAnim, animTime);
		if (m_pSeekTarget) {
			if (veh->GetUp().z <= -0.8f || exitAnim == ANIM_STD_CAR_CLOSE_RHS || exitAnim == ANIM_STD_CAR_CLOSE_LHS ||
				animTime > 0.3f || (int)m_pMyVehicle->GetModelIndex() == MI_DODO)
				LineUpPedWithCar(LINE_UP_TO_CAR_END);
			else
				LineUpPedWithCar(LINE_UP_TO_CAR_START);
		}
		if (m_nPedState == PED_EXIT_CAR) {
			CPed *foundPed = NULL;
			for (int i = 0; i < m_numNearPeds; i++) {
				CVector2D dist;
				PC_ONLY(if (!m_nearPeds[i]->IsPointerValid()) continue;)
				dist = CVector2D(m_nearPeds[i]->GetPosition() - GetPosition());
				if (dist.MagnitudeSqr() < sq(0.2f)) {
					foundPed = m_nearPeds[i];
					break;
				}
			}
			if (foundPed &&
				(!foundPed->IsPlayer() || m_nPedType == PEDTYPE_COP || m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT ||
					m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS))
				if (animTime > 0.4f && foundPed->IsPedInControl())
					foundPed->SetFall(1000, ANIM_STD_HIGHIMPACT_FRONT, 1);
		}
	}
}

CVector
CPed::GetPositionToOpenCarDoor(CVehicle *veh, uint32 component, CPed *ped)
{
	CVector doorPos;
	CVector vehDoorOffset;
	CVector result;
	CVector vehPos;
	CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		CBike *bike = (CBike *)veh;
		if (component == CAR_WINDSCREEN) {
			vehDoorOffset = PedAnimInfo->vecPedBikeKickAnimOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			vehDoorOffset.z = -vehDoorOffset.z;
			doorPos = vehModel->GetFrontSeatPosn();
			if (ped)
				ped->AdjustFrontSeatPosition(doorPos);
			result = doorPos + vehDoorOffset;
			result = bike->GetMatrix() * result;
		} else {
			switch (bike->m_bikeAnimType) {
			case ASSOCGRP_BIKE_VESPA: vehDoorOffset = PedAnimInfo->vecPedVespaBikeJumpRhsAnimOffset; break;
			case ASSOCGRP_BIKE_HARLEY: vehDoorOffset = PedAnimInfo->vecPedHarleyBikeJumpRhsAnimOffset; break;
			case ASSOCGRP_BIKE_DIRT: vehDoorOffset = PedAnimInfo->vecPedDirtBikeJumpRhsAnimOffset; break;
			case ASSOCGRP_BIKE_STANDARD:
			default: vehDoorOffset = PedAnimInfo->vecPedStdBikeJumpRhsAnimOffset; break;
			}
			doorPos = vehModel->GetFrontSeatPosn();
			if (ped)
				ped->AdjustFrontSeatPosition(doorPos);
			if (component == CAR_DOOR_LR || component == CAR_DOOR_RR)
				doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			if (component == CAR_DOOR_LF || component == CAR_DOOR_LR)
				vehDoorOffset.x = -vehDoorOffset.x;
			bike->GetCorrectedWorldDoorPosition(result, vehDoorOffset, doorPos);
		}
	} else {
		float seatOffset;
		if (veh->bIsVan && (component == CAR_DOOR_LR || component == CAR_DOOR_RR)) {
			seatOffset = 0.0f;
			vehDoorOffset = PedAnimInfo->vecPedVanRearDoorAnimOffset;
		} else {
			seatOffset = veh->pHandling->fSeatOffsetDistance;
			if (veh->bLowVehicle)
				vehDoorOffset = PedAnimInfo->vecPedCarDoorLoAnimOffset;
			else
				vehDoorOffset = PedAnimInfo->vecPedCarDoorAnimOffset;
		}
		switch (component) {
		case CAR_DOOR_LF:
			doorPos = vehModel->GetFrontSeatPosn();
			doorPos.x = -(doorPos.x + seatOffset);
			break;
		case CAR_DOOR_RF:
			doorPos = vehModel->GetFrontSeatPosn();
			doorPos.x += seatOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			break;
		case CAR_DOOR_LR:
			doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			doorPos.x = -(doorPos.x + seatOffset);
			break;
		case CAR_DOOR_RR:
			doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			doorPos.x += seatOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			break;
		default:
			doorPos = vehModel->GetFrontSeatPosn();
			vehDoorOffset = CVector(0.0f, 0.0f, 0.0f);
			break;
		}
		result = doorPos - vehDoorOffset;
		result = Multiply3x3(veh->GetMatrix(), result);
		vehPos = veh->GetPosition();
		result += vehPos;
		doorPos = Multiply3x3(veh->GetMatrix(), doorPos); // not used
		vehPos = veh->GetPosition();
		doorPos += vehPos;
	}
	return result;
}

void
CPed::GetNearestDoor(CVehicle *veh, CVector &posToOpen)
{
	CVector lfPos, rfPos;
	CVector2D lfDist, rfDist;
	CVector *enterOffset = NULL;
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		if (m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
			if (Abs(veh->GetRight().z) < 0.1f) {
				lfPos = GetPosition() - veh->GetPosition();
				float angleDiff = Atan2(-lfPos.x, lfPos.y);
				angleDiff -= Atan2(-veh->GetForward().x, veh->GetForward().y);
				if (angleDiff > PI)
					angleDiff -= TWOPI;
				else if (angleDiff < -PI)
					angleDiff += TWOPI;
				if (Abs(angleDiff) < DEGTORAD(30.0f) &&
					((IsPlayer() && ((CPlayerPed *)this)->m_fMoveSpeed > 1.5f && !m_vehDoor) ||
						(!IsPlayer() && m_nPedType != PEDTYPE_COP && m_nMoveState == PEDMOVE_RUN &&
							m_pedStats->m_temper > 65 && !m_vehDoor) ||
						m_vehDoor == CAR_WINDSCREEN)) {
					m_vehDoor = CAR_WINDSCREEN;
					posToOpen = GetPositionToOpenCarDoor(veh, CAR_WINDSCREEN, this);
					return;
				}
			}
		}
	} else if (m_vehDoor == CAR_DOOR_LF && veh->pDriver && !veh->bLowVehicle && !veh->bIsBus)
		enterOffset = &PedAnimInfo->vecPedQuickDraggedOutCarAnimOffset;
	lfPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_LF, this);
	rfPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF, this);
	lfDist.x = lfPos.x - GetPosition().x;
	lfDist.y = lfPos.y - GetPosition().y;
	rfDist.x = rfPos.x - GetPosition().x;
	rfDist.y = rfPos.y - GetPosition().y;
	if (lfDist.MagnitudeSqr() < rfDist.MagnitudeSqr()) {
		if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset)) {
			m_vehDoor = CAR_DOOR_LF;
			posToOpen = lfPos;
		} else if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, enterOffset)) {
			m_vehDoor = CAR_DOOR_RF;
			posToOpen = rfPos;
		}
	} else {
		if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, enterOffset)) {
			CPed *rfPassenger = veh->pPassengers[0];
			if ((rfPassenger && veh->m_vehType != VEHICLE_TYPE_BIKE &&
					(rfPassenger->m_leader == this || rfPassenger->bDontDragMeOutCar ||
						(veh->VehicleCreatedBy == MISSION_VEHICLE && m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER)) &&
					veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset)) ||
				((veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF) &&
					veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset))) {
				m_vehDoor = CAR_DOOR_LF;
				posToOpen = lfPos;
			} else {
				m_vehDoor = CAR_DOOR_RF;
				posToOpen = rfPos;
			}
		} else if (veh->IsRoomForPedToLeaveCar(CAR_DOOR_LF, enterOffset)) {
			m_vehDoor = CAR_DOOR_LF;
			posToOpen = lfPos;
		}
	}
}

bool
CPed::GetNearestPassengerDoor(CVehicle *veh, CVector &posToOpen)
{
	CVector rfPos, lrPos, rrPos;
	CVector2D rfPosDist, lrPosDist, rrPosDist, nextToCompare;
	bool canEnter = false;
	CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
	switch ((uint32)veh->GetModelIndex()) {
	case MI_BUS:
		m_vehDoor = CAR_DOOR_RF;
		posToOpen = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF, this);
		return true;
	case MI_FIRETRUCK:
		if (!bNotAllowedToSitInFront && !veh->pPassengers[0] && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF) &&
			veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, NULL)) {
			m_vehDoor = CAR_DOOR_RF;
			posToOpen = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF, this);
			return true;
		}
		return false;
	case MI_RHINO: //! GUESS: a third case value above 161 must exist here (shape of the tree), which one is a guess
	default: break;
	}
	rfPosDist = CVector2D(999.0f, 999.0f);
	lrPosDist = CVector2D(999.0f, 999.0f);
	rrPosDist = CVector2D(999.0f, 999.0f);
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		if (!veh->pPassengers[0] && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LR) &&
			veh->IsRoomForPedToLeaveCar(CAR_DOOR_LR, NULL)) {
			lrPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_LR, this);
			lrPosDist.x = lrPos.x - GetPosition().x;
			lrPosDist.y = lrPos.y - GetPosition().y;
			canEnter = true;
		}
		if (!veh->pPassengers[0] && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RR) &&
			veh->IsRoomForPedToLeaveCar(CAR_DOOR_RR, NULL)) {
			rrPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RR, this);
			rrPosDist.x = rrPos.x - GetPosition().x;
			rrPosDist.y = rrPos.y - GetPosition().y;
			canEnter = true;
		}
	} else if (!bNotAllowedToSitInFront && !veh->pPassengers[0] && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RF) &&
		veh->IsRoomForPedToLeaveCar(CAR_DOOR_RF, NULL)) {
		rfPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RF, this);
		rfPosDist.x = rfPos.x - GetPosition().x;
		rfPosDist.y = rfPos.y - GetPosition().y;
		canEnter = true;
	}
	if (!bOnlyAllowedToSitInFront && (int8)vehModel->m_numDoors == 4) {
		if (!veh->pPassengers[1] && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_LR) &&
			veh->IsRoomForPedToLeaveCar(CAR_DOOR_LR, NULL)) {
			lrPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_LR, this);
			lrPosDist.x = lrPos.x - GetPosition().x;
			lrPosDist.y = lrPos.y - GetPosition().y;
			canEnter = true;
		}
		if (!veh->pPassengers[2] && !(veh->m_nGettingInFlags & CAR_DOOR_FLAG_RR) &&
			veh->IsRoomForPedToLeaveCar(CAR_DOOR_RR, NULL)) {
			rrPos = GetPositionToOpenCarDoor(veh, CAR_DOOR_RR, this);
			rrPosDist.x = rrPos.x - GetPosition().x;
			rrPosDist.y = rrPos.y - GetPosition().y;
			canEnter = true;
		}
		if (!canEnter)
			veh->ShufflePassengersToMakeSpace();
	}
	nextToCompare = rfPosDist;
	posToOpen = rfPos;
	m_vehDoor = CAR_DOOR_RF;
	if (lrPosDist.MagnitudeSqr() < nextToCompare.MagnitudeSqr()) {
		m_vehDoor = CAR_DOOR_LR;
		nextToCompare = lrPosDist;
		posToOpen = lrPos;
	}
	if (rrPosDist.MagnitudeSqr() < nextToCompare.MagnitudeSqr()) {
		m_vehDoor = CAR_DOOR_RR;
		nextToCompare = rrPosDist;
		posToOpen = rrPos;
	}
	return canEnter;
}

void
CPed::GoToNearestDoor(CVehicle *veh)
{
	CVector posToOpen = veh->GetPosition();
	GetNearestDoor(veh, posToOpen);
	SetSeek(posToOpen, 0.5f);
	SetMoveState(PEDMOVE_RUN);
}

void
SetPedAnimInfo(CPedAnimInfo *info)
{
	PedAnimInfo = info;
} // 0x3162F8

void
CPed::PedSetQuickDraggedOutCarPositionCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CMatrix pedMat(ped->GetMatrix());
	CVector finalPos;
	CVector draggedOutOffset;
	ped->SetUsesCollision(true);
	ped->RestartNonPartialAnims();
	draggedOutOffset = PedAnimInfo->vecPedQuickDraggedOutCarAnimOffset;
	if (ped->m_vehDoor == CAR_DOOR_RF || ped->m_vehDoor == CAR_DOOR_RR)
		draggedOutOffset.x = -draggedOutOffset.x;
	finalPos = Multiply3x3(pedMat, draggedOutOffset);
	finalPos += ped->GetPosition();
	CPedPlacement::FindZCoorForPed(&finalPos, false);
	ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	ped->SetPosition(finalPos);
	if (ped->m_pMyVehicle) {
		ped->m_fRotationDest = ped->m_pMyVehicle->GetForward().Heading() - HALFPI;
		ped->m_fRotationCur = ped->m_fRotationDest;
		ped->CalculateNewOrientation();
	}
	if (ped->m_pMyVehicle &&
		!ped->m_pMyVehicle->IsRoomForPedToLeaveCar(ped->m_vehDoor, &PedAnimInfo->vecPedQuickDraggedOutCarAnimOffset))
		ped->PositionPedOutOfCollision();
	if (ped->CanSetPedState()) {
		ped->SetIdle();
		bool hasPassengers;
		if (ped->m_pMyVehicle) {
			hasPassengers = false;
			for (int i = 0; i < 8; i++) {
				if (ped->m_pMyVehicle->pPassengers[i]) {
					hasPassengers = true;
					break;
				}
			}
			if (ped->bFleeAfterExitingCar) {
				ped->bFleeAfterExitingCar = false;
				ped->SetFlee(CVector2D(ped->m_pMyVehicle->GetPosition().x, ped->m_pMyVehicle->GetPosition().y), 14000);
			} else if (ped->bWanderPathAfterExitingCar) {
				ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
				ped->bWanderPathAfterExitingCar = false;
			} else if (ped->bGonnaKillTheCarJacker) {
				ped->bGonnaKillTheCarJacker = false;
				ped->bFleeAfterExitingCar = false;
				if (ped->IsGangMember() && ped->CharCreatedBy != MISSION_CHAR) {
					if ((ped->GetPosition() - FindPlayerPed()->GetPosition()).Magnitude() < 3.5f)
						ped->m_pedInObjective = FindPlayerPed();
				}
				if (ped->m_pedInObjective) {
					if (ped->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT)
						ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, ped->m_pedInObjective);
				} else {
					if (ped->m_pMyVehicle->pDriver && ped->m_pMyVehicle->pDriver != ped &&
						(!ped->m_pMyVehicle->pDriver->IsPlayer() || !CTheScripts::IsPlayerOnAMission())) {
						ped->ClearObjective();
						ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
					} else
						ped->SetFlee(
							CVector2D(ped->m_pMyVehicle->GetPosition().x, ped->m_pMyVehicle->GetPosition().y), 14000);
					ped->bUsePedNodeSeek = true;
					ped->m_pNextPathNode = NULL;
					ped->Say(SOUND_PED_FLEE_RUN);
				}
			} else if (ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
				ped->m_pMyVehicle->VehicleCreatedBy != MISSION_VEHICLE && ped->m_pMyVehicle->pDriver &&
				ped->m_pMyVehicle->pDriver->IsPlayer() && !CTheScripts::IsPlayerOnAMission()) {
				ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
			} else if (ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
				ped->m_pMyVehicle->VehicleCreatedBy != MISSION_VEHICLE && !ped->m_pMyVehicle->pDriver &&
				FindPlayerPed()->m_carInObjective == ped->m_pMyVehicle && !hasPassengers &&
				!CTheScripts::IsPlayerOnAMission()) {
				ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
				ped->bIsRunning = true;
			} else {
				ped->SetFlee(CVector2D(ped->m_pMyVehicle->GetPosition().x, ped->m_pMyVehicle->GetPosition().y), 10000);
				ped->bUsePedNodeSeek = true;
				ped->m_pNextPathNode = NULL;
				if (CGeneral::GetRandomNumber() & 1 || ped->m_pedStats->m_fear > 70) {
					ped->SetMoveState(PEDMOVE_SPRINT);
					ped->Say(SOUND_PED_FLEE_SPRINT);
				} else
					ped->Say(SOUND_PED_FLEE_RUN);
			}
		}
		if (ped->m_nLastPedState == PED_IDLE)
			ped->m_nLastPedState = PED_WANDER_PATH;
	}
}

void
CPed::PedSetDraggedOutCarPositionCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CMatrix pedMat(ped->GetMatrix());
	CVector finalPos;
	CVector draggedOutOffset;
	ped->SetUsesCollision(true);
	int animId = animAssoc->GetAnimId();
	ped->HoldPosition();
	ped->RestartNonPartialAnims();
	if (ped->m_pMyVehicle && ped->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
		switch (((CBike *)ped->m_pMyVehicle)->m_bikeAnimType) {
		case ASSOCGRP_BIKE_VESPA: draggedOutOffset = PedAnimInfo->vecPedVespaBikeJumpRhsAnimOffset; break;
		case ASSOCGRP_BIKE_HARLEY: draggedOutOffset = PedAnimInfo->vecPedHarleyBikeJumpRhsAnimOffset; break;
		case ASSOCGRP_BIKE_DIRT: draggedOutOffset = PedAnimInfo->vecPedDirtBikeJumpRhsAnimOffset; break;
		case ASSOCGRP_BIKE_STANDARD:
		default: draggedOutOffset = PedAnimInfo->vecPedStdBikeJumpRhsAnimOffset; break;
		}
	} else {
		if (animId == 66)
			draggedOutOffset = PedAnimInfo->unk_60;
		else
			draggedOutOffset = PedAnimInfo->vecPedDraggedOutCarAnimOffset;
		draggedOutOffset.z = 0.0f;
	}
	if (ped->m_vehDoor == CAR_DOOR_RF && animId == 63) {
		draggedOutOffset.x -= 1.1f;
		draggedOutOffset.y += 0.2f;
	}
	if (ped->m_vehDoor == CAR_DOOR_LF && animId == 65) {
		draggedOutOffset.x -= 2.0f;
		draggedOutOffset.y += 0.2f;
	}
	if (ped->m_vehDoor == CAR_DOOR_RF || ped->m_vehDoor == CAR_DOOR_RR)
		draggedOutOffset.x = -draggedOutOffset.x;
	if (ped->bBodyPartJustCameOff) {
		draggedOutOffset.x += 1.0f;
		draggedOutOffset.y += 0.2f;
	}
	finalPos = Multiply3x3(pedMat, draggedOutOffset);
	finalPos += ped->GetPosition();
	CPedPlacement::FindZCoorForPed(&finalPos, false);
	ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	ped->SetPosition(finalPos);
	if (ped->m_pMyVehicle && ped->m_pMyVehicle->m_vehType != VEHICLE_TYPE_BIKE &&
		!ped->m_pMyVehicle->IsRoomForPedToLeaveCar(ped->m_vehDoor, &draggedOutOffset))
		ped->PositionPedOutOfCollision();
	if (ped->CanSetPedState()) {
		if (!ped->m_pMyVehicle) {
			ped->SetIdle();
			ped->SetGetUp();
			return;
		}
		if (ped->IsPlayer())
			ped->SetIdle();
		else if (ped->bFleeAfterExitingCar) {
			ped->bFleeAfterExitingCar = false;
			ped->SetFlee(CVector2D(ped->m_pMyVehicle->GetPosition().x, ped->m_pMyVehicle->GetPosition().y), 4000);
		} else if (ped->bWanderPathAfterExitingCar) {
			ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
			ped->bWanderPathAfterExitingCar = false;
		} else if (ped->bGonnaKillTheCarJacker) {
			ped->bGonnaKillTheCarJacker = false;
			ped->bFleeAfterExitingCar = false;
			if (ped->IsGangMember() && ped->CharCreatedBy != MISSION_CHAR) {
				if ((ped->GetPosition() - FindPlayerPed()->GetPosition()).Magnitude() < 3.5f)
					ped->m_pedInObjective = FindPlayerPed();
			}
			if (ped->m_pedInObjective) {
				if (ped->m_pMyVehicle && ped->m_pMyVehicle->pDriver)
					ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, ped->m_pMyVehicle->pDriver);
			} else {
				if (ped->m_pMyVehicle->pDriver && ped->m_pMyVehicle->pDriver != ped &&
					(!ped->m_pMyVehicle->pDriver->IsPlayer() || !CTheScripts::IsPlayerOnAMission())) {
					ped->ClearObjective();
					ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
				} else {
					ped->SetPedState(PED_NONE);
					ped->m_nLastPedState = PED_NONE;
					ped->SetFlee(
						CVector2D(ped->m_pMyVehicle->GetPosition().x, ped->m_pMyVehicle->GetPosition().y), 4000);
				}
			}
		} else if (ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
			ped->m_pMyVehicle->VehicleCreatedBy != MISSION_VEHICLE && ped->m_pMyVehicle->pDriver &&
			ped->m_pMyVehicle->pDriver->IsPlayer() && !CTheScripts::IsPlayerOnAMission()) {
			ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
		} else if (ped->m_pedStats->m_temper > ped->m_pedStats->m_fear && ped->CharCreatedBy != MISSION_CHAR &&
			ped->m_pMyVehicle->VehicleCreatedBy != MISSION_VEHICLE && !ped->m_pMyVehicle->pDriver &&
			FindPlayerPed()->m_carInObjective == ped->m_pMyVehicle && !CTheScripts::IsPlayerOnAMission()) {
			ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
		} else {
			ped->SetPedState(PED_NONE);
			ped->m_nLastPedState = PED_NONE;
			ped->SetFlee(CVector2D(ped->m_pMyVehicle->GetPosition().x, ped->m_pMyVehicle->GetPosition().y), 10000);
			ped->bUsePedNodeSeek = true;
			ped->m_pNextPathNode = NULL;
		}
		ped->SetGetUp();
	}
	if (animId == 63 || ped->bBodyPartJustCameOff) {
		float heading = ped->GetForward().Heading() + PI;
		ped->SetHeading(heading);
		ped->m_fRotationCur = heading;
		ped->m_fRotationDest = heading;
	}
}

bool
CPed::GetNearestTrainDoor(CVehicle *train, CVector &doorPos)
{
	CVehicleModelInfo *trainModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(train->GetModelIndex());
	CVector doorPosition, enterStepOffset;
	CMatrix trainMat(train->GetMatrix());

	GetNearestTrainPedPosition(train, doorPos);
	enterStepOffset = CVector(1.5f, 0.0f, 0.0f);
	const CVector &pos = trainModel->m_positions[m_vehDoor];
	doorPosition = pos - enterStepOffset;
	doorPosition = Multiply3x3(trainMat, doorPosition);
	doorPosition += train->GetPosition(); // not used
	return true;
}

uint8
CPed::GetNearestTrainPedPosition(CVehicle *train, CVector &enterPos)
{
	CVector leftEntryPos, midEntryPos, rightEntryPos, nearestPos;
	CVector leftDist, midDist, rightDist;
	CVector enterStepOffset;
	float distLeftEntry, distMidEntry, distRightEntry;
	CVehicleModelInfo *trainModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(train->GetModelIndex());
	enterStepOffset = PedAnimInfo->vecPedCarDoorAnimOffset;
	CMatrix trainMat(train->GetMatrix());
	enterStepOffset = CVector(1.5f, 0.0f, 0.0f);
	if (train->pPassengers[2] == NULL) {
		leftEntryPos = trainModel->m_positions[2] - enterStepOffset;
		leftEntryPos = Multiply3x3(trainMat, leftEntryPos);
		leftEntryPos += train->GetPosition();
		leftDist = leftEntryPos - GetPosition();
		distLeftEntry = leftDist.Magnitude();
	} else
		distLeftEntry = 999.0f;
	if (train->pPassengers[3] == NULL) {
		midEntryPos = trainModel->m_positions[3] - enterStepOffset;
		midEntryPos = Multiply3x3(trainMat, midEntryPos);
		midEntryPos += train->GetPosition();
		midDist = midEntryPos - GetPosition();
		distMidEntry = midDist.Magnitude();
	} else
		distMidEntry = 999.0f;
	if (train->pPassengers[4] == NULL) {
		rightEntryPos = trainModel->m_positions[4] - enterStepOffset;
		rightEntryPos = Multiply3x3(trainMat, rightEntryPos);
		rightEntryPos += train->GetPosition();
		rightDist = rightEntryPos - GetPosition();
		distRightEntry = rightDist.Magnitude();
	} else
		distRightEntry = 999.0f;
	if (distLeftEntry < distMidEntry) {
		if (distLeftEntry < distRightEntry) {
			m_vehDoor = 2;
			nearestPos = leftEntryPos;
		} else {
			m_vehDoor = 4;
			nearestPos = rightEntryPos;
		}
	} else {
		if (distMidEntry < distRightEntry) {
			m_vehDoor = 3;
			nearestPos = midEntryPos;
		} else {
			m_vehDoor = 4;
			nearestPos = rightEntryPos;
		}
	}
	enterPos = nearestPos;
	return 1;
}

void
CPed::PedSetInTrainCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (!ped->m_pMyVehicle)
		return;
	ped->bInVehicle = true;
	ped->SetPedState(PED_DRIVING);
	ped->RestorePreviousObjective();
	ped->SetMoveState(PEDMOVE_STILL);
	((CTrain *)ped->m_pMyVehicle)->AddPassenger(ped);
}

void
CPed::SetEnterTrain(CVehicle *train, uint32)
{
	if (m_nPedState == PED_ENTER_TRAIN || !((CTrain *)train)->Doors[0].IsFullyOpen())
		return;
	CVector enterPos;
	GetNearestTrainPedPosition(train, enterPos);
	m_fRotationCur = train->GetForward().Heading() - HALFPI;
	m_pMyVehicle = train;
	m_pMyVehicle->RegisterReference((CEntity **)&m_pMyVehicle);
	SetPedState(PED_ENTER_TRAIN);
	m_pVehicleAnim =
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_TRAIN_GETIN, 4.0f);
	m_pVehicleAnim->SetFinishCallback(PedSetInTrainCB, this);
	bUsesCollision = false;
	LineUpPedWithTrain();
	if (IsPlayer() && ((CPlayerPed *)this)->m_bAdrenalineActive)
		((CPlayerPed *)this)->ClearAdrenaline();
}

void
CPed::EnterTrain()
{
	CVector unused1, unused2; /* the frame has room for two vectors */
	LineUpPedWithTrain();
}

void
CPed::SetPedPositionInTrain()
{
	LineUpPedWithTrain();
	if (IsPlayer()) {
		FindPlayerPed()->m_Wanted.m_bIgnoredByCops = true;
		CWorld::StopAllLawEnforcersInTheirTracks();
	}
}

void
CPed::LineUpPedWithTrain()
{
	CVehicleModelInfo *trainModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_pMyVehicle->GetModelIndex());
	CVector lineUpPos;
	CVector enterOffset(1.5f, 0.0f, -0.2f);
	m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	m_fRotationDest = m_fRotationCur = m_pMyVehicle->GetForward().Heading() - HALFPI;
	if (!bInVehicle) {
		GetNearestTrainDoor(m_pMyVehicle, lineUpPos);
		lineUpPos.z += 0.2f;
	} else {
		if (m_pMyVehicle->pPassengers[TRAIN_POS_LEFT_ENTRY] == this)
			lineUpPos = trainModel->m_positions[TRAIN_POS_LEFT_ENTRY] - enterOffset;
		else if (m_pMyVehicle->pPassengers[TRAIN_POS_MID_ENTRY] == this)
			lineUpPos = trainModel->m_positions[TRAIN_POS_MID_ENTRY] - enterOffset;
		else if (m_pMyVehicle->pPassengers[TRAIN_POS_RIGHT_ENTRY] == this)
			lineUpPos = trainModel->m_positions[TRAIN_POS_RIGHT_ENTRY] - enterOffset;
		lineUpPos = Multiply3x3(m_pMyVehicle->GetMatrix(), lineUpPos);
		lineUpPos += m_pMyVehicle->GetPosition();
	}
	if (m_pVehicleAnim) {
		float percentageLeft = m_pVehicleAnim->GetTimeLeft() / m_pVehicleAnim->hierarchy->totalLength;
		lineUpPos += (GetPosition() - lineUpPos) * percentageLeft;
	}
	SetPosition(lineUpPos);
	SetOrientation(0.0f, 0.0f, m_fRotationCur);
}

void
CPed::SetExitTrain(CVehicle *train)
{
	if (m_nPedState == PED_EXIT_TRAIN || train->GetStatus() != STATUS_TRAIN_NOT_MOVING ||
		!((CTrain *)train)->Doors[0].IsFullyOpen())
		return;
	bOffscreen = false;
	CVector exitPos;
	GetNearestTrainPedPosition(train, exitPos);
	SetPedState(PED_EXIT_TRAIN);
	m_pVehicleAnim =
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_TRAIN_GETOUT, 4.0f);
	m_pVehicleAnim->SetFinishCallback(PedSetOutTrainCB, this);
	bUsesCollision = false;
	LineUpPedWithTrain();
}

void
CPed::ExitTrain()
{
	if (IsPlayer())
		FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
	LineUpPedWithTrain();
}

void
CPed::PedWanky180CB(CAnimBlendAssociation *, void *arg)
{
	CPed *ped = (CPed *)arg;
	ped->m_fRotationDest += PI;
	ped->m_fRotationCur = ped->m_fRotationDest;
	ped->SetOrientation(0.0f, 0.0f, ped->m_fRotationCur);
}

void
CPed::PedSetOutTrainCB(CAnimBlendAssociation *, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (ped->m_pVehicleAnim) {
		ped->m_pVehicleAnim->blendDelta = -1000.0f;
		ped->m_pVehicleAnim->SetDeleteCallback(PedWanky180CB, ped);
		ped->m_pVehicleAnim = NULL;
	}
	ped->bUnk1A0_11 = true;
	ped->SetUsesCollision(true);
	CAnimManager::AddAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE);
	ped->bInVehicle = false;
	ped->SetPedState(PED_IDLE);
	ped->RestorePreviousObjective();
	ped->SetMoveState(PEDMOVE_STILL);
	CMatrix pedMat(ped->GetMatrix());
	ped->m_fRotationDest = ped->m_fRotationCur = ped->m_pMyVehicle->GetForward().Heading() - HALFPI;
	CVector posAfterExit;
	posAfterExit.x = pedMat.rx * PedAnimInfo->vecPedTrainDoorAnimOffset.x +
		pedMat.fx * PedAnimInfo->vecPedTrainDoorAnimOffset.y + pedMat.ux * PedAnimInfo->vecPedTrainDoorAnimOffset.z;
	posAfterExit.y = pedMat.ry * PedAnimInfo->vecPedTrainDoorAnimOffset.x +
		pedMat.fy * PedAnimInfo->vecPedTrainDoorAnimOffset.y + pedMat.uy * PedAnimInfo->vecPedTrainDoorAnimOffset.z;
	posAfterExit.z = pedMat.rz * PedAnimInfo->vecPedTrainDoorAnimOffset.x +
		pedMat.fz * PedAnimInfo->vecPedTrainDoorAnimOffset.y + pedMat.uz * PedAnimInfo->vecPedTrainDoorAnimOffset.z;
	posAfterExit += ped->GetPosition();
	CPedPlacement::FindZCoorForPed(&posAfterExit, false);
	ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	ped->SetPosition(posAfterExit);
	ped->SetOrientation(0.0f, 0.0f, ped->m_fRotationCur);
	ped->m_pMyVehicle->RemovePassenger(ped);
}

void
CPed::RegisterThreatWithGangPeds(CEntity *attacker)
{
	CPed *attackerPed = NULL;
	int i;
	if (CharCreatedBy == MISSION_CHAR && bIsPlayerFriend &&
		(attacker == FindPlayerPed() || attacker == FindPlayerVehicle()))
		return;
	if (attacker && m_leader == attacker)
		return;
	if (m_nPedType == (ePedType)-1 && attacker == FindPlayerPed())
		return;
	if (attacker && m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT && m_objective != OBJECTIVE_KILL_CHAR_ANY_MEANS) {
		if (attacker->GetType() == ENTITY_TYPE_PED)
			attackerPed = (CPed *)attacker;
		else {
			if (attacker->GetType() != ENTITY_TYPE_VEHICLE)
				return;
			if (((CVehicle *)attacker)->pDriver == nil)
				return;
			attackerPed = ((CVehicle *)attacker)->pDriver;
		}
		if (attackerPed && (attackerPed->IsPlayer() || attackerPed->IsGangMember())) {
			m_fearFlags |= CPedType::GetFlag(attackerPed->m_nPedType);
			for (i = 0; i < m_numNearPeds; i++) {
				if (m_nearPeds[i]->IsPointerValid()) {
					CPed *nearPed = m_nearPeds[i];
					if (nearPed->CharCreatedBy == RANDOM_CHAR && nearPed != this && nearPed->m_nPedType == m_nPedType)
						nearPed->m_fearFlags |= CPedType::GetFlag(attackerPed->m_nPedType);
				}
			}
		}
	}
	if (attackerPed && attackerPed->IsPlayer() &&
		(attackerPed->m_nPedState == PED_CARJACK || attackerPed->bInVehicle)) {
		if (attackerPed->m_pMyVehicle && attackerPed->m_pMyVehicle->GetModelIndex() == MI_TOYZ)
			return;
		int16 lastVehicle;
		CEntity *vehicles[8];
		CWorld::FindObjectsInRange(
			CVector(GetPosition()), 30.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
		if (lastVehicle > 8)
			lastVehicle = 8;
		for (i = 0; i < lastVehicle; i++) {
			CVehicle *nearVeh = (CVehicle *)vehicles[i];
			if (nearVeh->VehicleCreatedBy != MISSION_VEHICLE) {
				CPed *driver = nearVeh->pDriver;
				if (driver && driver != this && driver->m_nPedType == m_nPedType &&
					driver->CharCreatedBy == RANDOM_CHAR && nearVeh->IsVehicleNormal() &&
					nearVeh->m_vehType == VEHICLE_TYPE_CAR) {
					nearVeh->AutoPilot.m_nCruiseSpeed = nearVeh->pHandling->Transmission.fMaxCruiseVelocity * 48.0f;
					nearVeh->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_FARAWAY;
					nearVeh->SetStatus(STATUS_PHYSICS);
					nearVeh->AutoPilot.m_nTempAction = TEMPACT_NONE;
					nearVeh->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
				}
			}
		}
	}
}

bool
CPed::FindBestCoordsFromNodes(CVector unused, CVector *bestCoords)
{
	CVector2D posDiff, farDist, seekPosDist, nodeDist, closestDist, closeDist;
	if (m_pNextPathNode || !bUsePedNodeSeek)
		return false;
	const CVector &ourPos = GetPosition();
	int closestNodeId = gpThePaths->FindNodeClosestToCoors(GetPosition(), 1, 999999.9f, false, false, false, false);
	CVector seekObjPos(m_vecSeekPos.x, m_vecSeekPos.y, m_vecSeekPos.z + 1.0f);
	if (CWorld::GetIsLineOfSightClear(ourPos, seekObjPos, true, false, false, true, false, false, false))
		return false;
	CPathNode *closestNode = &gpThePaths->m_pathNodes[closestNodeId];
	m_pNextPathNode = NULL;
	seekPosDist = CVector2D(m_vecSeekPos - GetPosition());
	farDist = seekPosDist;
	closestDist = CVector2D(closestNode->GetPosition() - GetPosition());
	closeDist = CVector2D(m_vecSeekPos - closestNode->GetPosition());
	for (int i = 0; i < closestNode->numLinks; i++) {
		CPathNode *node1 = &gpThePaths->m_pathNodes[gpThePaths->ConnectedNode(closestNode->firstLink + i)];
		if (node1 == NULL)
			continue;
		posDiff = CVector2D(m_vecSeekPos - node1->GetPosition());
		if (posDiff.MagnitudeSqr() < farDist.MagnitudeSqr()) {
			nodeDist = CVector2D(node1->GetPosition() - GetPosition());
			if (posDiff.MagnitudeSqr() < closeDist.MagnitudeSqr()) {
				farDist = posDiff;
				m_pNextPathNode = node1;
				closestDist = CVector2D(node1->GetPosition() - GetPosition());
			} else {
				closeDist = posDiff;
				m_pNextPathNode = closestNode;
			}
		}
		for (int j = 0; j < node1->numLinks; j++) {
			CPathNode *node2 = &gpThePaths->m_pathNodes[gpThePaths->ConnectedNode(node1->firstLink + j)];
			if (node2 == NULL || node2 == closestNode)
				continue;
			posDiff = CVector2D(m_vecSeekPos - node2->GetPosition());
			if (posDiff.MagnitudeSqr() < farDist.MagnitudeSqr()) {
				nodeDist = CVector2D(node2->GetPosition() - GetPosition());
				if (posDiff.MagnitudeSqr() < closeDist.MagnitudeSqr()) {
					farDist = posDiff;
					m_pNextPathNode = node1;
					closestDist = CVector2D(node2->GetPosition() - GetPosition());
				} else {
					closeDist = posDiff;
					m_pNextPathNode = closestNode;
				}
			}
			for (int k = 0; k < node2->numLinks; k++) {
				CPathNode *node3 = &gpThePaths->m_pathNodes[gpThePaths->ConnectedNode(node2->firstLink + k)];
				if (node3 == NULL || node3 == node1)
					continue;
				posDiff = CVector2D(m_vecSeekPos - node3->GetPosition());
				if (posDiff.MagnitudeSqr() < farDist.MagnitudeSqr()) {
					nodeDist = CVector2D(node3->GetPosition() - GetPosition());
					if (posDiff.MagnitudeSqr() < closeDist.MagnitudeSqr()) {
						farDist = posDiff;
						m_pNextPathNode = node1;
						closestDist = CVector2D(node2->GetPosition() - GetPosition());
					} else {
						closeDist = posDiff;
						m_pNextPathNode = closestNode;
					}
				}
				for (int l = 0; l < node3->numLinks; l++) {
					CPathNode *node4 = &gpThePaths->m_pathNodes[gpThePaths->ConnectedNode(node3->firstLink + l)];
					if (node4 == NULL || node4 == node2)
						continue;
					posDiff = CVector2D(m_vecSeekPos - node4->GetPosition());
					if (posDiff.MagnitudeSqr() < farDist.MagnitudeSqr()) {
						nodeDist = CVector2D(node4->GetPosition() - GetPosition());
						if (posDiff.MagnitudeSqr() < closeDist.MagnitudeSqr()) {
							farDist = posDiff;
							m_pNextPathNode = node1;
							closestDist = CVector2D(node3->GetPosition() - GetPosition());
						} else {
							closeDist = posDiff;
							m_pNextPathNode = closestNode;
						}
					}
				}
			}
		}
	}
	if (m_pNextPathNode) {
		CVector2D dist;
		dist = CVector2D(CPathFind::TakeWidthIntoAccountForWandering(m_pNextPathNode, m_randomSeed) - GetPosition());
		if (dist.MagnitudeSqr() < seekPosDist.MagnitudeSqr()) {
			*bestCoords = m_pNextPathNode->GetPosition();
			return true;
		}
		m_pNextPathNode = NULL;
	}
	return false;
}

bool
CPed::DuckAndCover()
{
	if (m_pedInObjective && CTimer::GetTimeInMilliseconds() > m_duckAndCoverTimer) {
		if (!bKindaStayInSamePlace) {
			CVector dist, wheelsMid, unk, duckPos;
			CEntity *vehicles[8];
			int16 i;
			int16 lastVehicle = 0;
			bool justDucked = false;
			float maxDist = 225.0f;
			CVehicle *foundVeh = NULL;
			if (bIsDucking)
				ClearDuck(true);
			bCrouchWhenShooting = false;
			bool duckingWithoutVeh = false;
			if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
				for (i = 0; i < 6; i++) {
					if (((CPlayerPed *)m_pedInObjective)->m_pPedAtSafePos[i] != this)
						continue;
					duckingWithoutVeh = true;
					if (m_vecSeekPos != ((CPlayerPed *)m_pedInObjective)->m_vecSafePos[i]) {
						SetSeek(((CPlayerPed *)m_pedInObjective)->m_vecSafePos[i], 1.0f);
						m_attackTimer = CTimer::GetTimeInMilliseconds() + 6000;
						bDuckAndCover = true;
						duckingWithoutVeh = true;
					}
					break;
				}
				if (!duckingWithoutVeh) {
					for (i = 0; i < 6; i++) {
						if (((CPlayerPed *)m_pedInObjective)->m_pPedAtSafePos[i] == NULL &&
							((CPlayerPed *)m_pedInObjective)->m_vecSafePos[i].x != 0.0f) {
							((CPlayerPed *)m_pedInObjective)->m_pPedAtSafePos[i] = this;
							SetSeek(((CPlayerPed *)m_pedInObjective)->m_vecSafePos[i], 1.0f);
							m_headingRate = 15.0f;
							ClearPointGunAt();
							bIsRunning = true;
							bDuckAndCover = true;
							m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 500;
							justDucked = true;
							duckingWithoutVeh = true;
							break;
						}
					}
				}
				if (!duckingWithoutVeh)
					CWorld::FindObjectsInRange(CVector(GetPosition()), 15.0f, true, &lastVehicle, 6, vehicles, false,
						true, false, false, false);
				for (i = 0; i < lastVehicle; i++) {
					CVehicle *veh = (CVehicle *)vehicles[i];
					if (veh->m_vehType == VEHICLE_TYPE_CAR && veh->m_vecMoveSpeed.Magnitude() <= 0.02f &&
						!veh->bIsBus && !veh->bIsVan && !veh->bIsBig && veh->m_numPedsUseItAsCover < 3) {
						dist = GetPosition() - veh->GetPosition();
						if (dist.MagnitudeSqr() < maxDist) {
							maxDist = dist.MagnitudeSqr();
							foundVeh = veh;
						}
					}
				}
				if (foundVeh) {
					CVector rfWheelPos, lfWheelPos, rightSide, leftSide, duckAtRightSide, duckAtLeftSide,
						distWithPedRightSide, distWithPedLeftSide;
					foundVeh->GetComponentWorldPosition(CAR_WHEEL_RF, rfWheelPos);
					foundVeh->GetComponentWorldPosition(CAR_WHEEL_LF, lfWheelPos);
					wheelsMid = (rfWheelPos + lfWheelPos) * 0.5f; // not used
					if (foundVeh->m_numPedsUseItAsCover == 1) {
						rightSide = CVector(1.5f, 0.5f, 0.0f);
						leftSide = CVector(-1.5f, 0.5f, 0.0f);
					} else if (foundVeh->m_numPedsUseItAsCover == 2) {
						rightSide = CVector(1.5f, -0.5f, 0.0f);
						leftSide = CVector(-1.5f, -0.5f, 0.0f);
					} else {
						rightSide = CVector(1.5f, 0.0f, 0.0f);
						leftSide = CVector(-1.5f, 0.0f, 0.0f);
					}
					CMatrix vehMatrix(foundVeh->GetMatrix());
					duckAtRightSide = Multiply3x3(vehMatrix, rightSide) + foundVeh->GetPosition();
					duckAtLeftSide = Multiply3x3(vehMatrix, leftSide) + foundVeh->GetPosition();
					distWithPedRightSide = m_pedInObjective->GetPosition() - duckAtRightSide;
					distWithPedLeftSide = m_pedInObjective->GetPosition() - duckAtLeftSide;
					if (distWithPedLeftSide.MagnitudeSqr() < distWithPedRightSide.MagnitudeSqr())
						duckPos = duckAtRightSide;
					else
						duckPos = duckAtLeftSide;
					if (CWorld::TestSphereAgainstWorld(duckPos, 0.5f, NULL, true, true, true, false, false, false)) {
						SetSeek(duckPos, 1.0f);
						m_headingRate = 15.0f;
						bIsRunning = true;
						bDuckAndCover = true;
						justDucked = true;
						m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 500;
						if (foundVeh->bIsLawEnforcer) {
							m_carInObjective = foundVeh;
							m_carInObjective->RegisterReference((CEntity **)&m_carInObjective);
						}
						m_pSeekTarget = foundVeh;
						m_pSeekTarget->RegisterReference((CEntity **)&m_pSeekTarget);
						ClearPointGunAt();
					} else {
						m_duckAndCoverTimer =
							CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(10000, 15000);
						bDuckAndCover = false;
					}
				} else if (!duckingWithoutVeh)
					bDuckAndCover = false;
			}
			if (!justDucked && !bDuckAndCover)
				return false;
			if (Seek()) {
				bKindaStayInSamePlace = true;
				bDuckAndCover = false;
				m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
				if (m_pSeekTarget && m_pSeekTarget->GetType() == ENTITY_TYPE_VEHICLE)
					((CVehicle *)m_pSeekTarget)->m_numPedsUseItAsCover++;
				SetIdle();
				SetMoveState(PEDMOVE_STILL);
				SetMoveAnim();
				if (m_pLookTarget == NULL || m_pLookTarget != m_pedInObjective) {
					m_pLookTarget = m_pedInObjective;
					m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
				}
				m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(3000, 6000);
				bCrouchWhenShooting = true;
				SetDuck(CGeneral::GetRandomNumberInRange(2000, 5000), true);
				return false;
			}
			if (m_nMoveState == PEDMOVE_STILL) {
				bDuckAndCover = false;
				return false;
			}
			return true;
		} else {
			if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer) {
				bKindaStayInSamePlace = false;
				if (bIsDucking)
					ClearDuck(true);
				bCrouchWhenShooting = false;
				bDuckAndCover = false;
				m_headingRate = 10.0f;
				m_duckAndCoverTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(20000, 30000);
				if (m_pSeekTarget && m_pSeekTarget->GetType() == ENTITY_TYPE_VEHICLE)
					((CVehicle *)m_pSeekTarget)->m_numPedsUseItAsCover--;
			} else {
				if (m_pLookTarget == NULL || m_pLookTarget != m_pedInObjective) {
					m_pLookTarget = m_pedInObjective;
					m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
				}
				if (!bIsAimingGun)
					SetAimFlag(m_pedInObjective);
			}
		}
	}
	return false;
}

CVector
CPed::GetPositionToOpenCarDoor(CVehicle *veh, uint32 component, float seatPosMult, CPed *ped)
{
	CVector result;
	CVector vehPos;
	CMatrix vehMat(veh->GetMatrix());
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		CBike *bike = (CBike *)veh;
		CVector doorPos;
		CVector vehDoorOffset;
		CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
		doorPos = vehModel->GetFrontSeatPosn();
		if (ped)
			ped->AdjustFrontSeatPosition(doorPos);
		if (component == CAR_WINDSCREEN) {
			vehDoorOffset = PedAnimInfo->vecPedBikeKickAnimOffset;
			result = doorPos + vehDoorOffset;
			result = bike->GetMatrix() * result;
		} else {
			switch (bike->m_bikeAnimType) {
			case ASSOCGRP_BIKE_VESPA: vehDoorOffset = PedAnimInfo->vecPedVespaBikeJumpRhsAnimOffset; break;
			case ASSOCGRP_BIKE_HARLEY:
				if (ped && ped->m_pVehicleAnim && ped->m_pVehicleAnim->animId == (AnimationId)194)
					vehDoorOffset = PedAnimInfo->unk_A0;
				else
					vehDoorOffset = PedAnimInfo->vecPedHarleyBikeJumpRhsAnimOffset;
				break;
			case ASSOCGRP_BIKE_DIRT: vehDoorOffset = PedAnimInfo->vecPedDirtBikeJumpRhsAnimOffset; break;
			case ASSOCGRP_BIKE_STANDARD:
			default: vehDoorOffset = PedAnimInfo->vecPedStdBikeJumpRhsAnimOffset; break;
			}
			vehDoorOffset.x += seatPosMult * veh->pHandling->fSeatOffsetDistance;
			if (component == CAR_DOOR_LR || component == CAR_DOOR_RR)
				doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			if (component == CAR_DOOR_LF || component == CAR_DOOR_LR)
				vehDoorOffset.x = -vehDoorOffset.x;
			bike->GetCorrectedWorldDoorPosition(result, vehDoorOffset, doorPos);
		}
	} else {
		result = GetLocalPositionToOpenCarDoor(veh, component, seatPosMult, ped, 0);
		result = Multiply3x3(vehMat, result);
		vehPos = veh->GetPosition();
		result += vehPos;
	}
	return result;
}

CVector
CPed::GetLocalPositionToOpenCarDoor(CVehicle *veh, uint32 component, float seatPosMult, CPed *ped, uint32 local)
{
	CVector result;
	CVector doorPos;
	CVector vehDoorOffset;
	//! GUESS: unused, inferred from the size of the frame
	CVector unk; // not used
	CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(veh->GetModelIndex());
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		CBike *bike = (CBike *)veh;
		doorPos = vehModel->GetFrontSeatPosn();
		if (ped)
			ped->AdjustFrontSeatPosition(doorPos);
		if (component == CAR_WINDSCREEN) {
			vehDoorOffset = PedAnimInfo->vecPedBikeKickAnimOffset;
			result = doorPos + vehDoorOffset;
		} else {
			switch (bike->m_bikeAnimType) {
			case ASSOCGRP_BIKE_VESPA: vehDoorOffset = PedAnimInfo->vecPedVespaBikeJumpRhsAnimOffset; break;
			case ASSOCGRP_BIKE_HARLEY: vehDoorOffset = PedAnimInfo->vecPedHarleyBikeJumpRhsAnimOffset; break;
			case ASSOCGRP_BIKE_DIRT: vehDoorOffset = PedAnimInfo->vecPedDirtBikeJumpRhsAnimOffset; break;
			case ASSOCGRP_BIKE_STANDARD:
			default: vehDoorOffset = PedAnimInfo->vecPedStdBikeJumpRhsAnimOffset; break;
			}
			vehDoorOffset.x += seatPosMult * veh->pHandling->fSeatOffsetDistance;
			if (component == CAR_DOOR_LR || component == CAR_DOOR_RR)
				doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			if (component == CAR_DOOR_LF || component == CAR_DOOR_LR)
				vehDoorOffset.x = -vehDoorOffset.x;
			result = doorPos + vehDoorOffset;
		}
		if (!local)
			result = bike->GetMatrix() * result;
	} else {
		float seatOffset;
		if (veh->bIsVan && (component == CAR_DOOR_LR || component == CAR_DOOR_RR)) {
			seatOffset = 0.0f;
			vehDoorOffset = PedAnimInfo->vecPedVanRearDoorAnimOffset;
		} else {
			seatOffset = veh->pHandling->fSeatOffsetDistance * seatPosMult;
			if (veh->bLowVehicle)
				vehDoorOffset = PedAnimInfo->vecPedCarDoorLoAnimOffset;
			else
				vehDoorOffset = PedAnimInfo->vecPedCarDoorAnimOffset;
		}
		switch (component) {
		case CAR_DOOR_LF:
			doorPos = vehModel->GetFrontSeatPosn();
			doorPos.x = -(doorPos.x + seatOffset);
			break;
		case CAR_DOOR_RF:
			doorPos = vehModel->GetFrontSeatPosn();
			doorPos.x += seatOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			break;
		case CAR_DOOR_LR:
			doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			doorPos.x = -(doorPos.x + seatOffset);
			break;
		case CAR_DOOR_RR:
			doorPos = vehModel->m_positions[CAR_POS_BACKSEAT];
			doorPos.x += seatOffset;
			vehDoorOffset.x = -vehDoorOffset.x;
			break;
		default:
			doorPos = vehModel->GetFrontSeatPosn();
			vehDoorOffset = CVector(0.0f, 0.0f, 0.0f);
			break;
		}
		result = doorPos - vehDoorOffset;
	}
	return result;
}

void
CPed::SetDuck(int32 time, bool sth)
{
	CAnimBlendAssociation *animAssoc;
	time = -1;
	animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, (AnimationId)153);
	if (!animAssoc || animAssoc->blendDelta < 0.0f) {
		animAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, (AnimationId)155, 4.0f);
		animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
		m_duckTimer = time;
		bIsDucking = true;
	}
}

void
CPed::Duck()
{
	if (m_duckTimer != -1 && CTimer::GetTimeInMilliseconds() > m_duckTimer) {
		ClearDuck(false);
		return;
	}
	if (bIsDucking && bCrouchWhenShooting) {
		CWeaponInfo *weapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
		CAnimBlendAssociation *crouchAnim = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_DUCK_WEAPON);
		if (crouchAnim)
			return;
		if (GetCrouchFireAnim(weapon)) {
			AnimationId anim = GetCrouchFireAnim(weapon);
			crouchAnim = RslAnimBlendElementGroupGetAssociation(GetClump(), anim);
		}
		if (crouchAnim)
			return;
		if (GetCrouchReloadAnim(weapon)) {
			AnimationId anim = GetCrouchReloadAnim(weapon);
			crouchAnim = RslAnimBlendElementGroupGetAssociation(GetClump(), anim);
		}
		if (crouchAnim)
			return;
		bIsDucking = false;
	}
}

void
CPed::ClearDuck(bool clearTimer)
{
	CAnimBlendAssociation *animAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_DUCK_DOWN);
	if (!animAssoc) {
		animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_DUCK_LOW);
	}
	if (!animAssoc) {
		animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_DUCK_WEAPON);
	}
	if (animAssoc) {
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		animAssoc->blendDelta = -4.0f;
	}
	bIsDucking = false;
	if (clearTimer) {
		m_duckTimer = 0;
	}
}

void
CPed::InformMyGangOfAttack(CEntity *attacker)
{
	CPed *attackerPed;

	if (m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS)
		return;
	if (attacker->GetType() == ENTITY_TYPE_PED)
		attackerPed = (CPed *)attacker;
	else {
		if (attacker->GetType() != ENTITY_TYPE_VEHICLE)
			return;
		if (((CVehicle *)attacker)->pDriver == nil)
			return;
		attackerPed = ((CVehicle *)attacker)->pDriver;
	}
	if (attackerPed->m_nPedType == PEDTYPE_COP)
		return;
	for (int i = 0; i < m_numNearPeds; i++) {
		if (m_nearPeds[i] != this && m_nearPeds[i]->m_leader && m_nearPeds[i]->m_leader == this &&
			m_nearPeds[i]->m_pedStats->m_fear < m_nearPeds[i]->m_pedStats->m_temper) {
			m_nearPeds[i]->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, attackerPed);
			m_nearPeds[i]->SetObjectiveTimer(30000);
		}
	}
}

void
CPed::PedAnimDoorCloseRollingCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CAutomobile *veh = (CAutomobile *)ped->m_pMyVehicle;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	if (!veh)
		return;
	if (veh->bLowVehicle)
		veh->ProcessOpenDoor(CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS, 1.0f);
	else
		veh->ProcessOpenDoor(CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS, 1.0f);
	veh->m_nGettingOutFlags &= ~CAR_DOOR_FLAG_LF;
	if (veh->Damage.GetDoorStatus(DOOR_FRONT_LEFT) == DOOR_STATUS_SWINGING)
		veh->Damage.SetDoorStatus(DOOR_FRONT_LEFT, DOOR_STATUS_OK);
}

void
CPed::SetSeekBoatPosition(CVehicle *boat)
{
	if (!IsPedInControl() || m_nPedState == PED_SEEK_IN_BOAT || boat->pDriver)
		return;
	SetStoredState();
	m_carInObjective = boat;
	boat->RegisterReference((CEntity **)&m_carInObjective);
	m_pMyVehicle = boat;
	boat->RegisterReference((CEntity **)&m_pMyVehicle);
	m_distanceToCountSeekDone = 0.5f;
	SetPedState(PED_SEEK_IN_BOAT);
}

void
CPed::SeekBoatPosition()
{
	CVehicle *boat = m_carInObjective;
	if (boat == NULL || boat->pDriver) {
		RestorePreviousState();
		return;
	}
	CVehicleModelInfo *boatModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(boat->GetModelIndex());
	CVector enterOffset;
	CVector pos = GetPosition(); // not used
	enterOffset = boatModel->GetFrontSeatPosn();
	enterOffset.x = 0.0f;
	CMatrix boatMat(boat->GetMatrix());
	enterOffset = Multiply3x3(boatMat, enterOffset);
	enterOffset += boat->GetPosition();
	SetMoveState(PEDMOVE_WALK);
	m_vecSeekPos = enterOffset;
	if (Seek()) {
		m_vehDoor = 0;
		SetEnterCar(boat, 0);
	}
}

bool
CPed::IsRoomToBeCarJacked()
{
	if (m_pMyVehicle) {
		CVector offset;
		if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE)
			offset = PedAnimInfo->vecPedStdBikeJumpRhsAnimOffset;
		else if (m_pMyVehicle->bLowVehicle || m_nPedType == PEDTYPE_COP)
			offset = PedAnimInfo->vecPedDraggedOutCarAnimOffset;
		else
			offset = PedAnimInfo->vecPedQuickDraggedOutCarAnimOffset;
		offset.z = 0.0f;
		if (m_pMyVehicle->IsRoomForPedToLeaveCar(CAR_DOOR_LF, &offset))
			return true;
	}
	return false;
}

void
CPed::AddInCarAnims(CVehicle *car, bool isDriver)
{
	HoldPosition();
	if (car->m_vehType != VEHICLE_TYPE_BOAT) {
		if (isDriver) {
			if (car->m_vehType == VEHICLE_TYPE_BIKE)
				m_pVehicleAnim =
					CAnimManager::BlendAnimation(GetClump(), ((CBike *)car)->m_bikeAnimType, ANIM_BIKE_RIDE, 100.0f);
			else if (car->bLowVehicle)
				m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT_LO, 100.0f);
			else
				m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f);
		} else {
			if (car->m_vehType == VEHICLE_TYPE_BIKE)
				m_pVehicleAnim =
					CAnimManager::BlendAnimation(GetClump(), ((CBike *)car)->m_bikeAnimType, ANIM_BIKE_RIDE_P, 100.0f);
			else if (car->bLowVehicle)
				m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT_P_LO, 100.0f);
			else
				m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT_P, 100.0f);
		}
	} else {
		if (car->pHandling->Flags & HANDLING_SIT_IN_BOAT)
			m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_SIT, 100.0f);
		else
			m_pVehicleAnim = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE, 100.0f);
	}
	StopNonPartialAnims();
}

void
CPed::RemoveDrivebyAnims()
{
	AnimationId left = ANIM_STD_CAR_DRIVEBY_LEFT, right = ANIM_STD_CAR_DRIVEBY_RIGHT;
	if (m_pMyVehicle->pHandling->Flags & HANDLING_IS_BIKE) {
		left = (AnimationId)197;
		right = (AnimationId)198;
	} else if (m_pMyVehicle->bLowVehicle) {
		left = ANIM_STD_CAR_DRIVEBY_LEFT_LO;
		right = ANIM_STD_CAR_DRIVEBY_RIGHT_LO;
	}
	CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, left);
	if (assoc)
		assoc->blendDelta = -1000.0f;
	assoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, right);
	if (assoc)
		assoc->blendDelta = -1000.0f;
	assoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, 199);
	if (assoc)
		assoc->blendDelta = -1000.0f;
}

void
CPed::RemoveInCarAnims(bool unk)
{
	CAnimBlendAssociation *assoc;
	for (assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_DRIVING); assoc;
		assoc = RslAnimBlendGetNextAssociation(assoc, ASSOC_DRIVING)) {
		assoc->flags |= ASSOC_DELETEFADEDOUT;
		assoc->blendDelta = -1000.0f;
	}
}

bool
CPed::PositionPedOutOfCollision()
{
	DebugPrintf("*** PositionPedOutOfCollision: ");
	CVehicle *veh = m_pMyVehicle;
	if (veh == NULL)
		return false;
	if (bDonePositionOutOfCollision)
		return true;

	CColModel *vehCol = veh->GetColModel();
	CVector vehPos = veh->GetPosition();
	CVector ourPos = GetPosition();
	CVector newPos = ourPos;
	bool foundAPos = false;
	CWorld::pIgnoreEntity = veh;
	CVector noSpeed(0.0f, 0.0f, 0.0f);
	bUsesCollision = false;
	bJustCheckCollision = true;
	m_vecMoveSpeed = noSpeed;

	if (m_pMyVehicle->IsOnItsSide()) {
		// top of the vehicle
		newPos = vehPos;
		newPos.z += vehCol->boundingBox.max.x + FEET_OFFSET;
		GetMatrix().SetTranslate(newPos);
		if (!CheckCollision() &&
			CWorld::GetIsLineOfSightClear(vehPos, newPos, true, false, false, true, false, false, false))
			foundAPos = true;
		DebugPrintf("1 ");
	} else if (m_vehDoor != 0) {
		// the normal way
		newPos = GetPositionToOpenCarDoor(m_pMyVehicle, m_vehDoor, this);
		GetMatrix().SetTranslate(newPos);
		if (!CheckCollision() &&
			CWorld::GetIsLineOfSightClear(vehPos, newPos, true, false, false, true, false, false, false))
			foundAPos = true;
		DebugPrintf("2 ");
	}

	float exitX = vehCol->boundingBox.GetMin().x - 0.355f;
	if (m_vehDoor == CAR_DOOR_RF || m_vehDoor == CAR_DOOR_RR)
		exitX = vehCol->boundingBox.max.x + 0.355f;

	if (!foundAPos) {
		float dist = DotProduct(ourPos - vehPos, m_pMyVehicle->GetRight());
		newPos = ourPos + (exitX - dist) * m_pMyVehicle->GetRight();
		GetMatrix().SetTranslate(newPos);
		if (!CheckCollision() &&
			CWorld::GetIsLineOfSightClear(vehPos, newPos, true, false, false, true, false, false, false))
			foundAPos = true;
		DebugPrintf("3 ");
	}
	if (!foundAPos) {
		float startY = vehCol->boundingBox.GetMin().y;
		float step = (vehCol->boundingBox.GetMax().y - vehCol->boundingBox.GetMin().y) / 3.0f;
		for (int i = 0; i < 4; i++) {
			newPos = vehPos + exitX * m_pMyVehicle->GetRight() + (startY + i * step) * m_pMyVehicle->GetForward();
			GetMatrix().SetTranslate(newPos);
			if (!CheckCollision() &&
				CWorld::GetIsLineOfSightClear(vehPos, newPos, true, false, false, true, false, false, false)) {
				DebugPrintf("%d ", i + 4);
				foundAPos = true;
				break;
			}
		}
	}
	if (!foundAPos) {
		newPos = vehPos + (vehCol->boundingBox.GetMin().y - 0.355f) * m_pMyVehicle->GetForward();
		GetMatrix().SetTranslate(newPos);
		if (!CheckCollision() &&
			CWorld::GetIsLineOfSightClear(vehPos, newPos, true, false, false, true, false, false, false))
			foundAPos = true;
		DebugPrintf("8 ");
	}
	if (!foundAPos) {
		newPos = vehPos + (vehCol->boundingBox.GetMax().y + 0.355f) * m_pMyVehicle->GetForward();
		GetMatrix().SetTranslate(newPos);
		if (!CheckCollision() &&
			CWorld::GetIsLineOfSightClear(vehPos, newPos, true, false, false, true, false, false, false))
			foundAPos = true;
		DebugPrintf("9 ");
	}
	if (!foundAPos) {
		newPos =
			vehPos - exitX * m_pMyVehicle->GetRight() + vehCol->boundingBox.GetMin().y * m_pMyVehicle->GetForward();
		GetMatrix().SetTranslate(newPos);
		if (!CheckCollision() &&
			CWorld::GetIsLineOfSightClear(vehPos, newPos, true, false, false, true, false, false, false))
			foundAPos = true;
		DebugPrintf("10 ");
	}
	if (!foundAPos) {
		newPos =
			vehPos - exitX * m_pMyVehicle->GetRight() + vehCol->boundingBox.GetMax().y * m_pMyVehicle->GetForward();
		GetMatrix().SetTranslate(newPos);
		if (!CheckCollision() &&
			CWorld::GetIsLineOfSightClear(vehPos, newPos, true, false, false, true, false, false, false))
			foundAPos = true;
		DebugPrintf("11 ");
	}
	if (!foundAPos) {
		if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR) {
			newPos = vehPos + vehCol->boundingBox.GetMax().z * m_pMyVehicle->GetUp();
			newPos.z += FEET_OFFSET;
			GetMatrix().SetTranslate(newPos);
			if (!CheckCollision() &&
				CWorld::GetIsLineOfSightClear(vehPos, newPos, true, false, false, true, false, false, false))
				foundAPos = true;
			DebugPrintf("12 ");
		}
	}

	m_vecMoveSpeed = noSpeed;
	m_vecTurnSpeed = noSpeed;
	m_pMyVehicle->m_vecMoveSpeed = noSpeed;
	m_pMyVehicle->m_vecTurnSpeed = noSpeed;
	CWorld::pIgnoreEntity = NULL;
	SetUsesCollision(true);
	bJustCheckCollision = false;
	bDonePositionOutOfCollision = true;
	if (!foundAPos)
		return PositionPedOutOfCollisionSlow();
	DebugPrintf("\n");
	return true;
}

bool
CPed::PositionPedOutOfCollisionSlow()
{
	DebugPrintf("\nPositionPedOutOfCollisionSlow: ");
	int steps = 15;
	float step = 0.5f;
	CVehicle *veh;
	CVector potentialPos;
	CVector vehPos;
	CVector diff;
	CVector posAway;
	CVector posClose;
	CVector posNearVeh;
	bool putClose = false;
	bool putNearVeh = false;
	int smallestDistClose = 999;
	int smallestDistNearVeh = 999;

	if (m_pMyVehicle == NULL)
		return false;

	vehPos = m_pMyVehicle->GetPosition();
	potentialPos.y = GetPosition().y - step * (steps - 1) * 0.5f;
	potentialPos.z = GetPosition().z;
	for (int yTry = 0; yTry < steps; yTry++) {
		potentialPos.x = GetPosition().x - step * (steps - 1) * 0.5f;
		for (int xTry = 0; xTry < steps; xTry++) {
			CPedPlacement::FindZCoorForPed(&potentialPos, false);
			diff = potentialPos - vehPos;
			float length = diff.Magnitude();
			posAway = vehPos + (length + 0.6f) / length * diff;
			if (CWorld::GetIsLineOfSightClear(vehPos, posAway, true, false, false, true, false, false, false) &&
				!CWorld::TestSphereAgainstWorld(potentialPos, 0.6f, this, true, false, false, true, false, false)) {
				float distSqr = (potentialPos - GetPosition()).MagnitudeSqr();
				veh = (CVehicle *)CWorld::TestSphereAgainstWorld(
					potentialPos, 0.6f, this, false, true, false, false, false, false);
				if (veh == NULL) {
					if (distSqr < smallestDistClose) {
						posClose = potentialPos;
						putClose = true;
						smallestDistClose = distSqr;
					}
				} else {
					if (distSqr < smallestDistNearVeh) {
						posNearVeh = potentialPos;
						putNearVeh = true;
						smallestDistNearVeh = distSqr;
					}
				}
			}
			potentialPos.x += step;
		}
		potentialPos.y += step;
	}

	if (putClose || putNearVeh) {
		if (putClose) {
			SetPosition(posClose);
		} else {
			CVector vehSize = veh->GetColModel()->boundingBox.max;
			posNearVeh.z += vehSize.z;
			SetPosition(posNearVeh);
		}
		DebugPrintf("Success!\n");
		return true;
	}
	int node = gpThePaths->FindNodeClosestToCoors(vehPos, PATH_PED, 999999.9f, true, false, false, false);
	if (node >= 0) {
		CVector nodePos = gpThePaths->m_pathNodes[node].GetPosition();
		CPedPlacement::FindZCoorForPed(&nodePos, false);
		GetMatrix().SetTranslate(nodePos);
		SetHeading(m_pMyVehicle->GetForward().Heading());
		DebugPrintf("Failed! Going with the ped node\n");
		return true;
	}
	return false;
}

bool
CPed::PositionAnyPedOutOfCollision()
{
	CVehicle *veh;
	int steps = 15;
	float step = 0.5f;
	CVector potentialPos;
	CVector origPos;
	//! GUESS: unused, inferred from the size of the frame
	CVector diff;
	CVector posClose;
	CVector posNearVeh;
	bool putClose = false;
	bool putNearVeh = false;
	int smallestDistClose = 999;
	int smallestDistNearVeh = 999;
	origPos = GetPosition();
	potentialPos.y = GetPosition().y - step * (steps - 1) * 0.5f;
	potentialPos.z = GetPosition().z;
	for (int yTry = 0; yTry < steps; yTry++) {
		potentialPos.x = GetPosition().x - step * (steps - 1) * 0.5f;
		for (int xTry = 0; xTry < steps; xTry++) {
			CPedPlacement::FindZCoorForPed(&potentialPos, false);
			diff = potentialPos - origPos; // not used
			if (!CWorld::TestSphereAgainstWorld(potentialPos, 0.6f, this, true, false, false, true, false, false)) {
				float distSqr = (potentialPos - GetPosition()).MagnitudeSqr();
				veh = (CVehicle *)CWorld::TestSphereAgainstWorld(
					potentialPos, 0.6f, this, false, true, false, false, false, false);
				if (veh == NULL) {
					if (distSqr < smallestDistClose) {
						posClose = potentialPos;
						putClose = true;
						smallestDistClose = distSqr;
					}
				} else {
					if (distSqr < smallestDistNearVeh) {
						posNearVeh = potentialPos;
						putNearVeh = true;
						smallestDistNearVeh = distSqr;
					}
				}
			}
			potentialPos.x += step;
		}
		potentialPos.y += step;
	}
	if (putClose || putNearVeh) {
		if (putClose) {
			SetPosition(posClose);
		} else {
			CVector vehSize = veh->GetColModel()->boundingBox.max;
			posNearVeh.z += vehSize.z;
			SetPosition(posNearVeh);
		}
		return true;
	}
	return false;
}

bool
CPed::WarpPedToNearLeaderOffScreen()
{
	bool teleported = false;
	if (GetIsOnScreen() || m_leaveCarTimer > CTimer::GetTimeInMilliseconds())
		return false;
	CVector warpToPos = m_leader->GetPosition();
	CVector pos = GetPosition();
	CVector distVec, step, appropriatePos, zCorrectedPos;
	distVec = warpToPos - pos;
	float halfOfDist = distVec.Magnitude() * 0.5f;
	step = distVec * (1.0f / halfOfDist);
	appropriatePos = pos;
	int tryCount = halfOfDist;
	if (tryCount > 10)
		tryCount = 10;
	for (int i = 0; i < tryCount; i++) {
		appropriatePos += step;
		zCorrectedPos = appropriatePos;
		CPedPlacement::FindZCoorForPed(&zCorrectedPos, false);
		bool zIsNear = Abs(zCorrectedPos.z - warpToPos.z) < 3.0f || Abs(zCorrectedPos.z - appropriatePos.z) < 3.0f;
		if (zIsNear) {
			appropriatePos.z = zCorrectedPos.z;
			if (!TheCamera.IsSphereVisible(appropriatePos, 0.6f) &&
				CWorld::GetIsLineOfSightClear(
					appropriatePos, warpToPos, true, true, false, true, false, false, false) &&
				!CWorld::TestSphereAgainstWorld(
					CVector(appropriatePos), 0.6f, this, true, true, false, true, false, false)) {
				Teleport(CVector(appropriatePos));
				teleported = true;
			}
		}
	}
	m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 3000;
	return teleported;
}

bool
CPed::WarpPedToNearEntityOffScreen(CEntity *warpTo)
{
	bool teleported = false;
	if (GetIsOnScreen() || m_leaveCarTimer > CTimer::GetTimeInMilliseconds())
		return false;
	CVector warpToPos = warpTo->GetPosition();
	CVector pos = GetPosition();
	CVector distVec, step, appropriatePos, zCorrectedPos;
	distVec = warpToPos - pos;
	float halfOfDist = distVec.Magnitude() * 0.5f;
	step = distVec * (1.0f / halfOfDist);
	appropriatePos = pos;
	int tryCount = halfOfDist;
	if (tryCount > 10)
		tryCount = 10;
	for (int i = 0; i < tryCount; i++) {
		appropriatePos += step;
		zCorrectedPos = appropriatePos;
		CPedPlacement::FindZCoorForPed(&zCorrectedPos, false);
		bool zIsNear = Abs(zCorrectedPos.z - warpToPos.z) < 3.0f || Abs(zCorrectedPos.z - appropriatePos.z) < 3.0f;
		if (zIsNear) {
			appropriatePos.z = zCorrectedPos.z;
			if (!TheCamera.IsSphereVisible(appropriatePos, 0.6f) &&
				CWorld::GetIsLineOfSightClear(
					appropriatePos, warpToPos, true, true, false, true, false, false, false) &&
				!CWorld::TestSphereAgainstWorld(
					CVector(appropriatePos), 0.6f, this, true, true, false, true, false, false)) {
				Teleport(CVector(appropriatePos));
				teleported = true;
			}
		}
	}
	m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 3000;
	return teleported;
}

int32
CPed::KillCharOnFootArmed(CVector &ourPos, CVector &targetPos, CVector &distWithTarget)
{
	bool killPlayerInNoPoliceZone = false;
	if (m_pedInObjective->IsPlayer()) {
		if (CCullZones::NoPolice())
			killPlayerInNoPoliceZone = true;
	}
	if (bNotAllowedToDuck && !killPlayerInNoPoliceZone) {
		if (!m_pedInObjective->bInVehicle) {
			if (m_pedInObjective->GetWeapon()->IsTypeMelee()) {
				bNotAllowedToDuck = false;
				bCrouchWhenShooting = false;
			} else if (DuckAndCover())
				return CANT_ATTACK;
		} else {
			bNotAllowedToDuck = false;
			bCrouchWhenShooting = false;
		}
	} else if (m_nPedType == PEDTYPE_COP && !m_pedInObjective->GetWeapon()->IsTypeMelee())
		bNotAllowedToDuck = true;

	if (m_leaveCarTimer > CTimer::GetTimeInMilliseconds() && !bKindaStayInSamePlace) {
		SetMoveState(PEDMOVE_STILL);
		return CANT_ATTACK;
	}
	if (m_pedInObjective->IsPlayer()) {
		CPlayerPed *player = FindPlayerPed();
		if ((m_nPedType == PEDTYPE_COP && player->m_Wanted.m_bIgnoredByCops) || player->m_Wanted.m_bIgnoredByEveryone ||
			m_pedInObjective->bIsInWater || m_pedInObjective->m_nPedState == PED_ARRESTED) {
			if (m_nPedState != PED_ARREST_PLAYER)
				SetIdle();
			return CANT_ATTACK;
		}
	}
	if (m_pedInObjective->IsPlayer() && m_nPedType != PEDTYPE_COP && CharCreatedBy != MISSION_CHAR &&
		FindPlayerPed()->m_Wanted.m_CurrentCops != 0 && !bAttacksPlayerWithCops) {
		SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
		return CANT_ATTACK;
	}
	if (m_pedInObjective->m_fHealth <= 0.0f) {
		bObjectiveCompleted = true;
		SetScriptObjectiveCompleted(true);
		return CANT_ATTACK;
	}
	float distWithTargetSc = distWithTarget.Magnitude();
	CWeaponInfo *wepInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	float wepRange = wepInfo->m_fRange;
	float wepRangeAdjusted = wepRange / 3.0f;
	if (!m_pedInObjective->bInVehicle || m_pedInObjective->m_nPedState == PED_DRAG_FROM_CAR) {
		if (m_nMoveState == PEDMOVE_STILL && IsPedInControl()) {
			SetLookFlag(m_pedInObjective, false, false);
			TurnBody();
		}
		if (m_nPedType == PEDTYPE_COP && m_pedInObjective->IsPlayer()) {
			float maxArrestDist = 1.5f;
			if (((CCopPed *)this)->m_bDragsPlayerFromCar) {
				if (m_pedInObjective->m_nPedState == PED_FALL)
					maxArrestDist = 3.5f;
				else if (m_pedInObjective->m_nPedState != PED_DRAG_FROM_CAR)
					((CCopPed *)this)->m_bDragsPlayerFromCar = false;
			}
			if (distWithTargetSc < maxArrestDist) {
				if (m_pedInObjective->m_getUpTimer > CTimer::GetTimeInMilliseconds() ||
					m_pedInObjective->m_nPedState == PED_DRAG_FROM_CAR) {
					((CCopPed *)this)->SetArrestPlayer(m_pedInObjective);
					return WATCH_UNTIL_HE_DISAPPEARS;
				}
			}
		}
		if (distWithTargetSc > 0.1f) {
			CVector dir = 1.0f / distWithTargetSc * distWithTarget;
			float dot = DotProduct(dir, GetForward());
			if (dot > 0.1f)
				Acos(dot); // not used
		}
		if (m_shotTime != 0 && m_ceaseAttackTimer != 0) {
			if (CTimer::GetTimeInMilliseconds() > m_shotTime + m_ceaseAttackTimer) {
				ClearLookFlag();
				bObjectiveCompleted = true;
				m_shotTime = 0;
				return CANT_ATTACK;
			}
		}
		if (!bKindaStayInSamePlace && !bStopAndShoot && m_nPedState != PED_ATTACK && !bDuckAndCover &&
			!killPlayerInNoPoliceZone) {
			if (distWithTargetSc > wepRange || m_pedInObjective->m_getUpTimer > CTimer::GetTimeInMilliseconds() ||
				m_pedInObjective->GetPedState() == PED_ARRESTED ||
				//! @bug the last one is never true
				((m_pedInObjective->GetPedState() == PED_ENTER_CAR || m_pedInObjective->GetPedState() == PED_CARJACK) &&
					distWithTargetSc < 3.0f) ||
				CGeneral::GetRandomNumber() < 0u) {
				if (m_pedInObjective->GetPedState() == PED_ENTER_CAR || m_pedInObjective->GetPedState() == PED_CARJACK)
					wepRangeAdjusted = 2.0f;
				if (bUsePedNodeSeek) {
					CVector bestCoords(0.0f, 0.0f, 0.0f);
					m_vecSeekPos = m_pedInObjective->GetPosition();
					if (m_pNextPathNode == NULL)
						FindBestCoordsFromNodes(m_vecSeekPos, &bestCoords);
					if (m_pNextPathNode)
						m_vecSeekPos = CPathFind::TakeWidthIntoAccountForWandering(m_pNextPathNode, m_randomSeed);
					SetSeek(m_vecSeekPos, m_distanceToCountSeekDone);
				} else
					SetSeek(m_pedInObjective, wepRangeAdjusted);
				if (m_pedInObjective->m_pCurrentPhysSurface && distWithTargetSc < 5.0f) {
					bStopAndShoot = true;
					b158_8 = true;
					SetMoveState(PEDMOVE_STILL);
				} else if (b158_8) {
					bStopAndShoot = false;
					b158_8 = false;
				}
				return ATTACK_IN_PROGRESS;
			}
		}
		if (m_attackTimer < CTimer::GetTimeInMilliseconds() && distWithTargetSc < wepRange &&
			m_pedInObjective->GetPedState() != PED_GETUP && m_pedInObjective->GetPedState() != PED_DRAG_FROM_CAR) {
			if (bIsDucking && !bCrouchWhenShooting) {
				ClearDuck(false);
				return CANT_ATTACK;
			}
			bObstacleShowedUpDuringKillObjective = false;
			SetAttack(m_pedInObjective);
			SetWeaponLockOnTarget(m_pedInObjective);
			SetShootTimer(CGeneral::GetRandomNumberInRange(600, 1500));
			if (distWithTargetSc > wepRangeAdjusted)
				SetAttackTimer(CGeneral::GetRandomNumberInRange(1500, 3000));
			else
				SetAttackTimer(CGeneral::GetRandomNumberInRange(100, 500));
		} else {
			if (m_pedInObjective->m_pCurrentPhysSurface == NULL && b158_8) {
				bStopAndShoot = false;
				b158_8 = false;
			}
			if (m_nPedState != PED_ATTACK && m_nPedState != PED_FIGHT) {
				if (bNotAllowedToDuck && bKindaStayInSamePlace) {
					if (!bIsDucking && bCrouchWhenShooting) {
						SetDuck(CGeneral::GetRandomNumberInRange(1000, 5000), false);
						return CANT_ATTACK;
					}
				}
				if (bObstacleShowedUpDuringKillObjective) {
					if (m_nPedType == PEDTYPE_COP) {
						if (GetWeapon()->m_eWeaponType > WEAPONTYPE_COLT45 || (m_fleeFrom && m_fleeFrom->IsObject()))
							wepRangeAdjusted = 6.0f;
						else if (m_fleeFrom && m_fleeFrom->IsVehicle())
							wepRangeAdjusted = 4.0f;
						else
							wepRangeAdjusted = 2.0f;
					} else
						wepRangeAdjusted = 2.0f;
				}
				if (distWithTargetSc > wepRangeAdjusted) {
					if (m_nPedState != PED_SEEK_ENTITY && m_nPedState != PED_SEEK_POS && !bStopAndShoot &&
						!killPlayerInNoPoliceZone && !bKindaStayInSamePlace) {
						Say(SOUND_PED_ATTACK);
						SetSeek(m_pedInObjective, wepRangeAdjusted);
						bIsRunning = true;
						if (m_nPedType == PEDTYPE_COP && FindPlayerPed()->m_Wanted.m_CurrentCops > 1) {
							if (CGeneral::GetRandomNumber() & 1)
								Say(SOUND_PED_GUNAIMEDAT3);
							else
								Say(SOUND_PED_GUNAIMEDAT2);
						}
					}
				} else {
					SetMoveState(PEDMOVE_STILL);
					bIsPointingGunAt = true;
					if (m_nPedState != PED_AIM_GUN && !bDuckAndCover) {
						m_attackTimer = CTimer::GetTimeInMilliseconds();
						SetIdle();
					}
				}
			}
		}
		if (m_nPedStateTimer < CTimer::GetTimeInMilliseconds())
			m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(
				m_pedInObjective->GetPosition().x, m_pedInObjective->GetPosition().y, GetPosition().x, GetPosition().y);
	} else {
		if (m_pedInObjective->m_pMyVehicle->bIsInWater ||
			m_pedInObjective->m_pMyVehicle->GetStatus() == STATUS_PLAYER_DISABLED ||
			(m_pedInObjective->IsPlayer() && CPad::GetPad(0)->ArePlayerControlsDisabled())) {
			SetIdle();
			return WATCH_UNTIL_HE_DISAPPEARS;
		}
		SetLookFlag(m_pedInObjective->m_pMyVehicle, false, false);
		if (m_nMoveState == PEDMOVE_STILL && IsPedInControl())
			TurnBody();
		if (m_nPedState != PED_CARJACK && m_pedInObjective->m_nPedState != PED_ARRESTED) {
			if (m_attackTimer < CTimer::GetTimeInMilliseconds() && distWithTargetSc < wepRange &&
				distWithTargetSc > 3.0f) {
				SetAttack(m_pedInObjective->m_pMyVehicle);
				SetWeaponLockOnTarget(m_pedInObjective->m_pMyVehicle);
				SetShootTimer(CGeneral::GetRandomNumberInRange(500, 2000));
				CVector2D dirVehGoing;
				dirVehGoing = CVector2D(
					m_pedInObjective->m_pMyVehicle->m_vecMoveSpeed.x, m_pedInObjective->m_pMyVehicle->m_vecMoveSpeed.y);
				if (dirVehGoing.Magnitude() > 0.2f) {
					CVector2D vehDist;
					vehDist = GetPosition() - m_pedInObjective->m_pMyVehicle->GetPosition();
					vehDist.Normalise();
					dirVehGoing.Normalise();
					if (DotProduct2D(vehDist, dirVehGoing) > 0.8f) {
						SetAttackTimer(CGeneral::GetRandomNumberInRange(200, 500));
						SetMoveState(PEDMOVE_STILL);
					}
				} else if (distWithTargetSc > m_distanceToCountSeekDone)
					SetAttackTimer(CGeneral::GetRandomNumberInRange(2000, 5000));
				else {
					SetAttackTimer(CGeneral::GetRandomNumberInRange(200, 500));
					SetMoveState(PEDMOVE_STILL);
				}
			} else if (m_nPedState != PED_ATTACK && !bKindaStayInSamePlace && !killPlayerInNoPoliceZone) {
				if (m_pedInObjective->m_pMyVehicle) {
					if (m_nPedType == PEDTYPE_COP || m_pedInObjective->m_pMyVehicle->bIsBus)
						GoToNearestDoor(m_pedInObjective->m_pMyVehicle);
					else {
						//! GUESS: unused, inferred from the size of the frame
						CVector doorPos;
						m_vehDoor = 0;
						if (m_pedInObjective == m_pedInObjective->m_pMyVehicle->pDriver ||
							m_pedInObjective->m_pMyVehicle->bIsBus)
							m_vehDoor = CAR_DOOR_LF;
						else if (m_pedInObjective == m_pedInObjective->m_pMyVehicle->pPassengers[0])
							m_vehDoor = CAR_DOOR_RF;
						else if (m_pedInObjective == m_pedInObjective->m_pMyVehicle->pPassengers[1])
							m_vehDoor = CAR_DOOR_LR;
						else if (m_pedInObjective == m_pedInObjective->m_pMyVehicle->pPassengers[2])
							m_vehDoor = CAR_DOOR_RR;
						doorPos = GetPositionToOpenCarDoor(m_pedInObjective->m_pMyVehicle, m_vehDoor, this); // not used
						SetSeekCar(m_pedInObjective->m_pMyVehicle, m_vehDoor);
						SetMoveState(PEDMOVE_RUN);
					}
				}
			}
		}
	}
	return ATTACK_IN_PROGRESS;
}

int32
CPed::KillCharOnFootMelee(CVector &ourPos, CVector &targetPos, CVector &distWithTarget)
{
	float playerDist = distWithTarget.Magnitude();
	CPlayerPed *victimPlayer = NULL;
	bool killPlayerInNoPoliceZone = false;
	if (m_pedInObjective->IsPlayer())
		victimPlayer = (CPlayerPed *)m_pedInObjective;
	if (victimPlayer) {
		if (CCullZones::NoPolice() ||
			(m_pedInObjective->m_pCurrentPhysSurface &&
				m_pedInObjective->m_pCurrentPhysSurface != m_pCurrentPhysSurface && playerDist < 5.0f)) {
			if (victimPlayer->m_bSpeedTimerFlag && (IsGangMember() || m_nPedType == PEDTYPE_COP) &&
				CharCreatedBy != MISSION_CHAR) {
				GiveWeapon(WEAPONTYPE_COLT45, 1000, true);
				SetCurrentWeapon(WEAPONTYPE_COLT45);
				SetMoveState(PEDMOVE_STILL);
				bStopAndShoot = true;
				b158_8 = true;
				return CANT_ATTACK;
			}
			killPlayerInNoPoliceZone = true;
		}
	}
	bNotAllowedToDuck = false;
	bStopAndShoot = false;
	b158_8 = false;
	if (m_leaveCarTimer > CTimer::GetTimeInMilliseconds() && !bKindaStayInSamePlace) {
		SetMoveState(PEDMOVE_STILL);
		return CANT_ATTACK;
	}
	if (victimPlayer) {
		if ((m_nPedType == PEDTYPE_COP && victimPlayer->m_Wanted.m_bIgnoredByCops) ||
			victimPlayer->m_Wanted.m_bIgnoredByEveryone || m_pedInObjective->bIsInWater ||
			m_pedInObjective->m_nPedState == PED_ARRESTED) {
			if (m_nPedState != PED_ARREST_PLAYER)
				SetIdle();
			return CANT_ATTACK;
		}
		if (m_nPedType != PEDTYPE_COP && CharCreatedBy != MISSION_CHAR && victimPlayer->m_Wanted.m_CurrentCops != 0) {
			SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
			return CANT_ATTACK;
		}
	}
	if (m_pedInObjective->m_fHealth <= 0.0f) {
		bObjectiveCompleted = true;
		SetScriptObjectiveCompleted(true);
		return ATTACK_IN_PROGRESS;
	}
	CWeaponInfo *wepInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	float distWithTargetSc = 0.0f;
	float maxDistToKeep = 0.3f;
	float dist = distWithTarget.Magnitude();
	float wepRange = wepInfo->m_fRange * 0.5f;
	if ((m_pedInObjective->GetPedState() == PED_ENTER_CAR || m_pedInObjective->GetPedState() == PED_CARJACK) &&
		wepRange > 2.0f) {
		m_vecSeekPos = m_pedInObjective->GetPosition();
		distWithTargetSc = dist;
		maxDistToKeep = 0.5f;
		wepRange = 1.0f;
	} else if (GetWeapon()->m_eWeaponType == 4 || GetWeapon()->m_eWeaponType == 3 || GetWeapon()->m_eWeaponType == 6 ||
		GetWeapon()->m_eWeaponType == 2 || GetWeapon()->m_eWeaponType == 5 || GetWeapon()->m_eWeaponType == 7 ||
		GetWeapon()->m_eWeaponType == 8 || GetWeapon()->m_eWeaponType == 9 || GetWeapon()->m_eWeaponType == 10 ||
		GetWeapon()->m_eWeaponType == 11) {
		m_vecSeekPos = m_pedInObjective->GetPosition();
		distWithTargetSc = dist;
		maxDistToKeep = Max(0.8f, wepRange * 0.4f);
	} else if (dist > 5.0f || victimPlayer == NULL || victimPlayer->m_bNoPosForMeleeAttack) {
		m_vecSeekPos = m_pedInObjective->GetPosition();
		distWithTargetSc = dist;
		maxDistToKeep = Max(0.8f, wepRange * 0.9f);
		wepRange *= 1.1f;
	}
	if (!m_pedInObjective->bInVehicle || m_pedInObjective->m_nPedState == PED_DRAG_FROM_CAR) {
		if ((GetMoveState() == PEDMOVE_STILL || GetMoveState() == PEDMOVE_NONE) && IsPedInControl()) {
			SetLookFlag(m_pedInObjective, false, false);
			if (GetPedState() == PED_IDLE || GetPedState() == PED_ATTACK || GetPedState() == PED_FIGHT)
				TurnBody();
		}
		if (m_nPedType == PEDTYPE_COP && m_pedInObjective->IsPlayer()) {
			float maxArrestDist = 1.5f;
			if (((CCopPed *)this)->m_bDragsPlayerFromCar) {
				if (m_pedInObjective->m_nPedState == PED_FALL)
					maxArrestDist = 3.5f;
				else if (m_pedInObjective->m_nPedState != PED_DRAG_FROM_CAR)
					((CCopPed *)this)->m_bDragsPlayerFromCar = false;
			}
			if (distWithTargetSc < maxArrestDist) {
				if (m_pedInObjective->m_getUpTimer > CTimer::GetTimeInMilliseconds() ||
					m_pedInObjective->m_nPedState == PED_DRAG_FROM_CAR) {
					((CCopPed *)this)->SetArrestPlayer(m_pedInObjective);
					return WATCH_UNTIL_HE_DISAPPEARS;
				}
			}
		}
		if (distWithTargetSc > maxDistToKeep && !bKindaStayInSamePlace && m_nPedState != PED_ATTACK &&
			(m_nPedState != PED_FIGHT || m_curFightMove == FIGHTMOVE_IDLE) && !killPlayerInNoPoliceZone) {
			if (bUsePedNodeSeek) {
				CVector bestCoords(0.0f, 0.0f, 0.0f);
				if (m_pNextPathNode == NULL)
					FindBestCoordsFromNodes(m_vecSeekPos, &bestCoords);
				if (m_pNextPathNode) {
					CVector pos(CPathFind::TakeWidthIntoAccountForWandering(m_pNextPathNode, m_randomSeed));
					CVector unused; //! GUESS: a second vector here takes the free place on the stack of the original
					m_vecSeekPos = pos;
				}
				SetSeek(m_vecSeekPos, m_distanceToCountSeekDone);
			} else
				SetSeek(m_pedInObjective, maxDistToKeep);
			return ATTACK_IN_PROGRESS;
		}
		if (distWithTargetSc < wepRange && m_attackTimer < CTimer::GetTimeInMilliseconds() &&
			m_pedInObjective->GetPedState() != PED_GETUP && m_pedInObjective->GetPedState() != PED_DRAG_FROM_CAR) {
			if (bIsDucking) {
				ClearDuck(false);
				return CANT_ATTACK;
			}
			SetMoveState(PEDMOVE_STILL);
			SetAttack(m_pedInObjective);
			m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(
				m_pedInObjective->GetPosition().x, m_pedInObjective->GetPosition().y, GetPosition().x, GetPosition().y);
			SetShootTimer(CGeneral::GetRandomNumberInRange(0, 500));
			SetAttackTimer(CGeneral::GetRandomNumberInRange(0, 1400) + 100);
			bObstacleShowedUpDuringKillObjective = false;
		} else {
			if (m_pedInObjective->m_pCurrentPhysSurface == NULL && m_pCurrentPhysSurface && b158_8) {
				bStopAndShoot = false;
				b158_8 = false;
			}
			if (m_nPedState != PED_ATTACK && m_nPedState != PED_FIGHT) {
				SetMoveState(PEDMOVE_STILL);
				if (GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED)
					StartFightAttack(0);
			}
		}
	} else if (m_pedInObjective->m_pMyVehicle) {
		if (m_pedInObjective->m_pMyVehicle->bIsInWater ||
			m_pedInObjective->m_pMyVehicle->GetStatus() == STATUS_PLAYER_DISABLED ||
			(m_pedInObjective->IsPlayer() && CPad::GetPad(0)->ArePlayerControlsDisabled())) {
			SetIdle();
			return WATCH_UNTIL_HE_DISAPPEARS;
		}
		SetLookFlag(m_pedInObjective->m_pMyVehicle, false, false);
		if (m_nPedState != PED_CARJACK && m_pedInObjective->m_nPedState != PED_ARRESTED && m_nPedState != PED_ATTACK &&
			!bKindaStayInSamePlace && !killPlayerInNoPoliceZone) {
			if (m_nPedType == PEDTYPE_COP || m_pedInObjective->m_pMyVehicle->bIsBus)
				GoToNearestDoor(m_pedInObjective->m_pMyVehicle);
			else {
				//! GUESS: unused, inferred from the size of the frame
				CVector doorPos;
				m_vehDoor = 0;
				if (m_pedInObjective == m_pedInObjective->m_pMyVehicle->pDriver ||
					m_pedInObjective->m_pMyVehicle->bIsBus)
					m_vehDoor = CAR_DOOR_LF;
				else if (m_pedInObjective == m_pedInObjective->m_pMyVehicle->pPassengers[0])
					m_vehDoor = CAR_DOOR_RF;
				else if (m_pedInObjective == m_pedInObjective->m_pMyVehicle->pPassengers[1])
					m_vehDoor = CAR_DOOR_LR;
				else if (m_pedInObjective == m_pedInObjective->m_pMyVehicle->pPassengers[2])
					m_vehDoor = CAR_DOOR_RR;
				doorPos = GetPositionToOpenCarDoor(m_pedInObjective->m_pMyVehicle, m_vehDoor, this); // not used
				SetSeekCar(m_pedInObjective->m_pMyVehicle, m_vehDoor);
				SetMoveState(PEDMOVE_RUN);
			}
		}
	}
	return ATTACK_IN_PROGRESS;
}

bool
CPed::CanBeDamagedByThisGangMember(CPed *who)
{
	uint16 gangFlag = 1 << (who->m_nPedType - PEDTYPE_GANG1);
	if (m_gangFlags & gangFlag)
		return true;
	return false;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int16 nThreatReactionRangeMultiplier = 1; // 0x3D862A
