// CivilianPed.cpp. Follows Vice City, adapted to the LCS code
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

CCivilianPed::CCivilianPed(ePedType pedtype, uint32 mi) : CPed(pedtype)
{
	SetModelIndex(mi);
	for (int i = 0; i < 10; i++) {
		m_nearPeds[i] = NULL;
	}
	m_bLookForVacantCars = false;
	if (pedtype == PEDTYPE_CRIMINAL)
		m_bLookForVacantCars = true;
	m_nLookForVacantCarsCounter = 0;
	m_bJustStoleACar = false;
	m_bStealCarEvenIfThereIsSomeoneInIt = false;
	for (int i = 0; i < 16; i++) {
		uint32 randomCarModel = CGeneral::GetRandomNumberInRange(MI_FIRST_VEHICLE, MI_LAST_VEHICLE);
		if (CModelInfo::IsCarModel(randomCarModel) || CModelInfo::IsBikeModel(randomCarModel))
			m_nStealWishList[i] = randomCarModel;
		else
			m_nStealWishList[i] = 146;
	}
	if (base::RandomReal() < CPedAttractorManager::ms_fAttractorPopulation)
		m_bAttractorUnk = true;
	else
		m_bAttractorUnk = false;
	m_nAttractorCycleState = 0;
}

// written out in the original: no trace of an inline function
#define IS_USE_ATTRACTOR_OBJECTIVE(o) \
	(GetObjective() == OBJECTIVE_GOTO_SEAT_ON_FOOT || GetObjective() == OBJECTIVE_GOTO_ATM_ON_FOOT || \
		GetObjective() == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT || GetObjective() == OBJECTIVE_GOTO_PIZZA_ON_FOOT || \
		GetObjective() == OBJECTIVE_GOTO_SHELTER_ON_FOOT || GetObjective() == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT)
void
CCivilianPed::ProcessControl()
{
	CPed::ProcessControl();
	if (bWasPostponed)
		return;
	if (GetPedState() == PED_DEAD || GetPedState() == PED_DIE)
		return;
	GetWeapon()->Update(m_audioEntityId, NULL);
	switch (m_nPedState) {
	case PED_DRIVING:
		if (m_nPedType != PEDTYPE_PROSTITUTE)
			break;
		if (CWorld::Players[CWorld::PlayerInFocus].m_pHooker != this)
			break;
		if (CTimer::GetTimeInMilliseconds() > CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime) {
			if (m_nPedState == PED_DRIVING && m_pMyVehicle->pDriver && m_pMyVehicle->pDriver->IsPlayer() &&
				m_pMyVehicle->pDriver->m_nPedState == PED_DRIVING) {
				CColPoint foundCol;
				CEntity *foundEnt;
				CWorld::ProcessVerticalLine(m_pMyVehicle->GetPosition(), -100.0f, foundCol, foundEnt, true, false,
					false, false, false, false, NULL);
				if (m_pMyVehicle->m_vecMoveSpeed.MagnitudeSqr() < sq(0.01f) &&
					foundCol.GetSurfaceB() != SURFACE_DEFAULT && foundCol.GetSurfaceB() != SURFACE_TARMAC &&
					foundCol.GetSurfaceB() != SURFACE_PAVEMENT) {
					if (m_pMyVehicle->CarHasRoof()) {
						m_pMyVehicle->ApplyTurnForce(0.0f, 0.0f,
							CGeneral::GetRandomNumberInRange(-0.8f, -1.2f) * m_fMass,
							GetPosition().x - m_pMyVehicle->GetPosition().x,
							GetPosition().y - m_pMyVehicle->GetPosition().y, 0.0f);
						DMAudio.PlayOneShot(m_pMyVehicle->m_audioEntityId, SOUND_CAR_JERK, 0.0f);
						m_pMyVehicle->pDriver->Say(SOUND_PED_PLAYER_BEFORESEX);
						Say(SOUND_PED_PLAYER_BEFORESEX);
						if (CWorld::Players[CWorld::PlayerInFocus].m_nMoney >= 10 &&
							CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency > 250) {
							CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime =
								CTimer::GetTimeInMilliseconds() +
								CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency;
							if (CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency >= 350)
								CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency =
									Max((uint32)250, CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency - 30);
							else
								CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency =
									Max((uint32)250, CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency - 10);
							m_pMyVehicle->pDriver->m_fHealth =
								(int32)Min(125.0f, m_pMyVehicle->pDriver->m_fHealth + 1.0f);
							if (CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency == 250)
								CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime =
									CTimer::GetTimeInMilliseconds() + 3000;
						} else {
							bWanderPathAfterExitingCar = true;
							CWorld::Players[CWorld::PlayerInFocus].m_pHooker = NULL;
							ClearLeader();
							SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
							m_pMyVehicle->pDriver->Say(SOUND_PED_PLAYER_AFTERSEX);
						}
					} else {
						bWanderPathAfterExitingCar = true;
						CWorld::Players[CWorld::PlayerInFocus].m_pHooker = NULL;
						m_pMyVehicle->pDriver->m_fHealth = 125.0f;
						ClearLeader();
						SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
						m_pMyVehicle->pDriver->Say(SOUND_PED_PLAYER_AFTERSEX);
					}
				} else {
					CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime =
						CTimer::GetTimeInMilliseconds() + 3000;
					if (CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency > 250 &&
						CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency < 1000)
						CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency = 250;
					else
						CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency = 1200;
				}
			} else {
				bWanderPathAfterExitingCar = true;
				CWorld::Players[CWorld::PlayerInFocus].m_pHooker = NULL;
				ClearLeader();
				SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
			}
		}
		if (CTimer::GetTimeInMilliseconds() > CWorld::Players[CWorld::PlayerInFocus].m_nNextSexMoneyUpdateTime) {
			if (CWorld::Players[CWorld::PlayerInFocus].m_nMoney > 1) {
				CWorld::Players[CWorld::PlayerInFocus].m_nMoney =
					Max(0, CWorld::Players[CWorld::PlayerInFocus].m_nMoney - 1);
				if (CWorld::Players[CWorld::PlayerInFocus].m_pHooker)
					CWorld::Players[CWorld::PlayerInFocus].m_pHooker->m_nPedMoney++;
			} else {
				CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency = 250;
			}
			CWorld::Players[CWorld::PlayerInFocus].m_nNextSexMoneyUpdateTime = CTimer::GetTimeInMilliseconds() + 1000;
		}
		break;
	case PED_SEEK_ENTITY:
		if (!m_pSeekTarget) {
			RestorePreviousState();
			break;
		}
		m_vecSeekPos = m_pSeekTarget->GetPosition();
		// fall through
	case PED_SEEK_POS:
		if (Seek()) {
			if ((m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT || m_objective == OBJECTIVE_RUN_TO_AREA ||
					m_objective == OBJECTIVE_SPRINT_TO_AREA || IS_USE_ATTRACTOR_OBJECTIVE(m_objective)) &&
				m_pNextPathNode) {
				m_pNextPathNode = NULL;
			} else if (bRunningToPhone == true) {
				if (gPhoneInfo.m_aPhones[m_phoneId].m_nState == PHONE_STATE_FREE) {
					gPhoneInfo.m_aPhones[m_phoneId].m_nState = PHONE_STATE_REPORTING_CRIME;
					SetPedState(PED_FACE_PHONE);
				} else {
					RestorePreviousState();
					m_phoneId = -1;
				}
			} else if (m_objective != OBJECTIVE_KILL_CHAR_ANY_MEANS && m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT) {
				if (m_pedInObjective && m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION) {
					if (m_moved.Magnitude() == 0.0f) {
						if (m_pedInObjective->m_nMoveState == PEDMOVE_STILL)
							m_fRotationDest = m_pedInObjective->m_fRotationCur;
					}
				} else if (m_objective == OBJECTIVE_GOTO_CHAR_ON_FOOT && m_pedInObjective &&
					m_pedInObjective->m_nMoveState != PEDMOVE_STILL) {
					SetMoveState(m_pedInObjective->m_nMoveState);
				} else if (m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT || m_objective == OBJECTIVE_RUN_TO_AREA ||
					m_objective == OBJECTIVE_SPRINT_TO_AREA || IS_USE_ATTRACTOR_OBJECTIVE(m_objective)) {
					SetIdle();
				} else {
					RestorePreviousState();
				}
			}
		}
		break;
	case PED_WANDER_RANGE:
	case PED_WANDER_PATH:
		if (IsVisible())
			ScanForInterestingStuff();
		break;
	case PED_MUG: Mug(); break;
	case PED_FACE_PHONE:
		if (FacePhone())
			SetPedState(PED_MAKE_CALL);
		break;
	case PED_MAKE_CALL:
		if (MakePhonecall())
			SetWanderPath(CGeneral::GetRandomNumber() & 7);
		break;
	case PED_SOLICIT: Solicit(); break;
	case PED_UNKNOWN: {
		int pedsInSameState = 0;
		Idle();
		int i;
		for (i = 0; i < m_numNearPeds; ++i) {
			CPed *nearPed = m_nearPeds[i];
			if (nearPed->m_nPedType == m_nPedType && nearPed->m_nPedState == PED_UNKNOWN) {
				++pedsInSameState;
			}
		}
		if (pedsInSameState < 5) {
			for (i = 0; i < m_numNearPeds; ++i) {
				CPed *nearPed = m_nearPeds[i];
				if (nearPed->m_nPedType == m_nPedType && nearPed->m_nPedState == PED_WANDER_PATH) {
					nearPed->SetPedState(PED_UNKNOWN);
				}
			}
		}
		break;
	}
	default: break;
	}
	if (IsPedInControl())
		CivilianAI();
	if (CharCreatedBy == RANDOM_CHAR) {
		EnterVacantNearbyCars();
		UseNearbyAttractors();
	}
	if (CTimer::GetTimeInMilliseconds() > m_timerUnused) {
		m_stateUnused = 0;
		m_timerUnused = 0;
	}
	if (m_moved.Magnitude() > 0.0f)
		Avoid();
}

bool
CCivilianPed::IsAttractedTo(int32 type) const
{
	switch (type) {
	case ATTRACTOR_ATM:
	case ATTRACTOR_SEAT:
	case ATTRACTOR_STOP:
	case ATTRACTOR_PIZZA: return true;
	case ATTRACTOR_SHELTER: return CWeather::Rain >= 0.2f || CWeather::Snow >= 0.2f;
	default: return false;
	}
}

// name ours; an object that has moved or is damaged has no attractor. The game has the loop below twice, so this one
// was inlined
inline bool
CanHaveAttractor(CEntity *entity)
{
	bool result = true;
	if (entity->IsObject()) {
		bool isStatic = entity->GetIsStatic();
		bool isDamaged = ((CObject *)entity)->bHasBeenDamaged;
		if (!isStatic || isDamaged)
			result = false;
	}
	return result;
}

void
CCivilianPed::UseNearbyAttractors()
{
	if (CWeather::Rain < 0.2f && CWeather::Snow < 0.2f && !m_bAttractorUnk)
		return;
	if (HasAttractor())
		return;
	if (gFrequencyOfAttractorAttempt != m_nAttractorCycleState) {
		m_nAttractorCycleState++;
		return;
	}
	m_nAttractorCycleState = 0;
	if (bHasAlreadyUsedAttractor)
		return;
	if (!IsPedInControl())
		return;
	if (m_objective != OBJECTIVE_NONE)
		return;
	if (m_leader)
		return;
	if (bIsLeader)
		return;
	if (m_nPedState == PED_FLEE_ENTITY)
		return;
	float left = GetPosition().x - gDistanceToSeekAttractors;
	float right = GetPosition().x + gDistanceToSeekAttractors;
	float top = GetPosition().y - gDistanceToSeekAttractors;
	float bottom = GetPosition().y + gDistanceToSeekAttractors;
	int xstart = Max(GetSectorIndexX(left), 0);
	int xend = Min(GetSectorIndexX(right), NUMSECTORS_X - 1);
	int ystart = Max(GetSectorIndexY(top), 0);
	int yend = Min(GetSectorIndexY(bottom), NUMSECTORS_Y - 1);
	float minDistance = SQR(gMaxDistanceToAttract);
	CEntity *attractorEntity = NULL;
	C2dEffect *closestAttractor = NULL;
	for (int y = ystart; y <= yend; y++) {
		for (int x = xstart; x <= xend; x++) {
			CSector *s = CWorld::GetSector(x, y);
			for (CPtrNode *node = s->m_lists[ENTITYLIST_BUILDINGS].first; node;) {
				CEntity *entity = (CEntity *)node->item;
				node = node->next;
				if (!CanHaveAttractor(entity))
					continue;
				CBaseModelInfo *mi = CModelInfo::GetModelInfo(entity->GetModelIndex());
				for (int32 i = 0; i < mi->GetNum2dEffects(); i++) {
					C2dEffect *effect = mi->Get2dEffect(i);
					if (effect->type != EFFECT_PED_ATTRACTOR)
						continue;
					if (!IsAttractedTo(effect->pedattr.type))
						continue;
					CVector pos;
					CPedAttractorManager::ComputeEffectPos(effect, entity->GetMatrix(), pos);
					float distance = (GetPosition() - pos).MagnitudeSqr();
					if (distance < minDistance) {
						if (GetPedAttractorManager()->HasEmptySlot(effect) &&
							CPedAttractorManager::IsApproachable(effect, entity->GetMatrix(), 0, this)) {
							closestAttractor = effect;
							attractorEntity = entity;
							minDistance = distance;
						}
					}
				}
			}
			for (CPtrNode *node = s->m_lists[ENTITYLIST_OBJECTS].first; node;) {
				CEntity *entity = (CEntity *)node->item;
				node = node->next;
				if (!CanHaveAttractor(entity))
					continue;
				CBaseModelInfo *mi = CModelInfo::GetModelInfo(entity->GetModelIndex());
				for (int32 i = 0; i < mi->GetNum2dEffects(); i++) {
					C2dEffect *effect = mi->Get2dEffect(i);
					if (effect->type != EFFECT_PED_ATTRACTOR)
						continue;
					if (!IsAttractedTo(effect->pedattr.type))
						continue;
					CVector pos;
					CPedAttractorManager::ComputeEffectPos(effect, entity->GetMatrix(), pos);
					float distance = (GetPosition() - pos).MagnitudeSqr();
					if (distance < minDistance) {
						if (GetPedAttractorManager()->HasEmptySlot(effect) &&
							CPedAttractorManager::IsApproachable(effect, entity->GetMatrix(), 0, this)) {
							closestAttractor = effect;
							attractorEntity = entity;
							minDistance = distance;
						}
					}
				}
			}
		}
	}
	if (closestAttractor)
		GetPedAttractorManager()->RegisterPedWithAttractor(this, closestAttractor, attractorEntity->GetMatrix());
}

void
CCivilianPed::EnterVacantNearbyCars()
{
	if (!m_bLookForVacantCars)
		return;
	if (m_bJustStoleACar && bInVehicle && m_carInObjective == m_pMyVehicle) {
		m_bJustStoleACar = false;
		m_pMyVehicle->SetStatus(STATUS_PHYSICS);
		m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
		m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 10;
		m_pMyVehicle->bEngineOn = true;
	} else if (!bHasAlreadyStoleACar) {
		if (m_nLookForVacantCarsCounter != 8) {
			++m_nLookForVacantCarsCounter;
		} else {
			m_nLookForVacantCarsCounter = 0;
			if (IsPedInControl() && m_objective == OBJECTIVE_NONE) {
				CVehicle *foundCar = NULL;
				float closestDist = FLT_MAX;
				float left = GetPosition().x - 10.0f;
				float right = GetPosition().x + 10.0f;
				float top = GetPosition().y - 10.0f;
				float bottom = GetPosition().y + 10.0f;
				int xstart = Max(GetSectorIndexX(left), 0);
				int xend = Min(GetSectorIndexX(right), NUMSECTORS_X - 1);
				int ystart = Max(GetSectorIndexY(top), 0);
				int yend = Min(GetSectorIndexY(bottom), NUMSECTORS_Y - 1);

				for (int y = ystart; y <= yend; y++) {
					for (int x = xstart; x <= xend; x++) {
						CSector *s = CWorld::GetSector(x, y);
						for (CPtrNode *node = s->m_lists[ENTITYLIST_VEHICLES].first; node;) {
							CVehicle *veh = (CVehicle *)node->item;
							node = node->next;
							if (!veh || veh->m_vehType != VEHICLE_TYPE_CAR)
								continue;
							if (veh->VehicleCreatedBy != RANDOM_VEHICLE && veh->VehicleCreatedBy != PARKED_VEHICLE)
								continue;
							if (IsOnStealWishList(veh->GetModelIndex()) && !veh->IsLawEnforcementVehicle() &&
								(m_bStealCarEvenIfThereIsSomeoneInIt || !veh->pDriver && !veh->m_nNumPassengers) &&
								!veh->m_nNumGettingIn && !veh->m_nGettingInFlags && !veh->m_nGettingOutFlags &&
								!veh->m_pCarFire && veh->m_fHealth > 800.0f && !veh->IsUpsideDown() &&
								!veh->IsOnItsSide() && veh->CanPedEnterCar()) {
								float dist = (GetPosition() - veh->GetPosition()).MagnitudeSqr();
								if (dist < 100.0f && dist < closestDist && veh->IsClearToDriveAway()) {
									closestDist = dist;
									foundCar = veh;
								}
							}
						}
					}
				}
				if (foundCar) {
					m_bJustStoleACar = true;
					bHasAlreadyStoleACar = true;
					CCarCtrl::JoinCarWithRoadSystem(foundCar);
					SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, foundCar);
					SetObjectiveTimer(10000);
				}
			}
		}
	}
}

bool
CCivilianPed::IsOnStealWishList(int32 model) // 0x266198
{
	for (int32 i = 0; i < 16; i++)
		if ((uint32)model == m_nStealWishList[i])
			return true;
	return false;
}

void
CCivilianPed::CivilianAI()
{
	if (CTimer::GetTimeInMilliseconds() > m_fleeTimer && (m_objective == OBJECTIVE_NONE || bRespondsToThreats) &&
		IsPedInControl()) {
		ScanForDelayedResponseThreats();
		CheckThreatValidity();
		int32 closestThreatFlag = m_threatFlags;
		if (closestThreatFlag == 0 || CTimer::GetTimeInMilliseconds() <= m_threatCheckTimer)
			return;
		CPed *threatPed;
		float distSqr;
		m_threatFlags = 0;
		m_threatCheckTimer = 0;
		switch (closestThreatFlag) {
		case PED_FLAG_GUN: {
			if (!m_threatEntity || m_threatEntity->GetType() != ENTITY_TYPE_PED)
				return;
			threatPed = (CPed *)m_threatEntity;
			distSqr =
				SQR(threatPed->GetPosition().x - GetPosition().x) + SQR(threatPed->GetPosition().y - GetPosition().y);
			if (CharCreatedBy == MISSION_CHAR && bCrouchWhenScared) {
				SetDuck(10000, true);
			} else if (m_pedStats->m_fear > m_pedStats->m_lawfulness) {
				if (distSqr < sq(30.0f)) {
					SetFlee(m_threatEntity, 10000);
					bUsePedNodeSeek = true;
					bMakeFleeScream = true;
					m_pNextPathNode = NULL;
					SetMoveState(PEDMOVE_SPRINT);
				} else {
					SetFlee(m_threatEntity, 5000);
					bUsePedNodeSeek = true;
					bMakeFleeScream = false;
					m_pNextPathNode = NULL;
					SetMoveState(PEDMOVE_RUN);
				}
			} else if (m_pedStats->m_temper > m_pedStats->m_fear) {
				if (m_objective == OBJECTIVE_NONE && !GetWeapon()->IsTypeMelee()) {
					if (threatPed->IsPlayer() && IsGangMember() && bCanAttackPlayerWithCops) {
						SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, m_threatEntity);
					} else if (threatPed->IsPlayer() && FindPlayerPed()->m_Wanted.m_CurrentCops != 0) {
						SetFindPathAndFlee(m_threatEntity, 5000);
						if (distSqr < sq(30.0f))
							SetMoveState(PEDMOVE_RUN);
						else
							SetMoveState(PEDMOVE_WALK);
					} else {
						SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, m_threatEntity);
					}
				} else {
					SetFindPathAndFlee(m_threatEntity, 5000);
					if (distSqr < sq(20.0f)) {
						SetMoveState(PEDMOVE_RUN);
						bMakeFleeScream = true;
					} else {
						SetMoveState(PEDMOVE_WALK);
					}
				}
			} else if (!threatPed->IsPlayer() || !RunToReportCrime(CRIME_POSSESSION_GUN)) {
				if (distSqr < sq(30.0f)) {
					SetFindPathAndFlee(m_threatEntity, 10000);
					bMakeFleeScream = true;

				} else {
					SetFindPathAndFlee(
						CVector2D(m_threatEntity->GetPosition().x, m_threatEntity->GetPosition().y), 5000, true);
				}
			}
			SetLookFlag(m_threatEntity, false);
			SetLookTimer(500);
			break;
		}
		case PED_FLAG_EXPLOSION: {
			CVector2D eventDistVec(m_eventOrThreat.x - GetPosition().x, m_eventOrThreat.y - GetPosition().y);
			distSqr = eventDistVec.MagnitudeSqr();
			if (CharCreatedBy == MISSION_CHAR && bCrouchWhenScared && distSqr < sq(20.0f)) {
				SetDuck(10000, true);
			} else if (distSqr < sq(20.0f)) {
				bMakeFleeScream = true;
				SetFlee(m_eventOrThreat, 2000);
				SetLookFlag(CGeneral::GetRadianAngleBetweenPoints(
								m_eventOrThreat.x, m_eventOrThreat.y, GetPosition().x, GetPosition().y),
					true);
				SetLookTimer(500);
			} else if (bGonnaInvestigateEvent && distSqr < sq(40.0f)) {
				if (CharCreatedBy != MISSION_CHAR && !IsGangMember())
					SetInvestigateEvent(EVENT_EXPLOSION, m_eventOrThreat, 6.0f, 30000, 0.0f);
			} else if (distSqr < sq(40.0f)) {
				float eventHeading = CGeneral::LimitRadianAngle(atan2f(-eventDistVec.x, eventDistVec.y));
				if (eventHeading < 0.0f)
					eventHeading += TWOPI;
				SetWanderPath((int8)eventHeading / 8.0f);
			}
			break;
		}
		case PED_FLAG_DEADPEDS: {
			if (!m_pEventEntity)
				return;
			CVector2D eventPos = m_pEventEntity->GetPosition();
			distSqr = SQR(eventPos.x - GetPosition().x) + SQR(eventPos.y - GetPosition().y);
			if (CharCreatedBy == MISSION_CHAR && bCrouchWhenScared && distSqr < sq(5.0f)) {
				SetDuck(10000, true);
			} else if (!((CPed *)m_pEventEntity)->bIsDrowning &&
				!(IsGangMember() && m_nPedType == ((CPed *)m_pEventEntity)->m_nPedType)) {
				if (IsGangMember() || distSqr > sq(5.0f)) {
					bool investigateDeadPed = true;
					CEntity *killerOfDeadPed = ((CPed *)m_pEventEntity)->m_threatEntity;
					if (killerOfDeadPed && killerOfDeadPed->GetType() == ENTITY_TYPE_PED) {
						CVector2D killerPos;
						killerPos = CVector2D(killerOfDeadPed->GetPosition().x, killerOfDeadPed->GetPosition().y);
						killerPos -= CVector2D(m_pEventEntity->GetPosition().x, m_pEventEntity->GetPosition().y);
						if (killerPos.MagnitudeSqr() < sq(10.0f))
							investigateDeadPed = false;
					}
					if (investigateDeadPed)
						SetInvestigateEvent(EVENT_DEAD_PED, eventPos, 1.0f, 20000, 0.0f);
				} else {
					SetFindPathAndFlee(m_pEventEntity, 5000);
					SetMoveState(PEDMOVE_RUN);
				}
			} else if (distSqr < sq(5.0f)) {
				SetFlee(m_pEventEntity, 2000);
				bUsePedNodeSeek = true;
				m_pNextPathNode = NULL;
				SetMoveState(PEDMOVE_RUN);
			}
			break;
		}
		default:
			if (!m_threatEntity || m_threatEntity->GetType() != ENTITY_TYPE_PED)
				return;
			threatPed = (CPed *)m_threatEntity;
			if ((m_pedStats->m_fear > 100 - threatPed->m_pedStats->m_temper || threatPed->m_nPedType == PEDTYPE_COP) &&
				!bKindaStayInSamePlace && !m_attachedTo) {
				SetFindPathAndFlee(threatPed, 10000, true);
			} else if (threatPed->GetWeapon()->IsTypeMelee() || !GetWeapon()->IsTypeMelee()) {
				if (threatPed->IsPlayer() && IsGangMember() && bCanAttackPlayerWithCops) {
					SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, m_threatEntity);
				} else if (threatPed->IsPlayer() && FindPlayerPed()->m_Wanted.m_CurrentCops != 0) {
					if (m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS)
						SetFindPathAndFlee(m_threatEntity, 10000);
				} else {
					SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, m_threatEntity);
				}
			}
			break;
		}
	} else {
		if (m_objective == OBJECTIVE_GUARD_SPOT)
			return;
		if (m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
			if (m_pedInObjective && m_pedInObjective->IsPlayer())
				return;
		}
		if (CTimer::GetTimeInMilliseconds() <= m_lookTimer)
			return;
		ScanForDelayedResponseThreats();
		CheckThreatValidity();
		int32 closestThreatFlag = m_threatFlags;
		if (closestThreatFlag == 0 || CTimer::GetTimeInMilliseconds() <= m_threatCheckTimer)
			return;
		m_threatFlags = 0;
		m_threatCheckTimer = 0;
		switch (closestThreatFlag) {
		case PED_FLAG_GUN:
			if (m_threatEntity) {
				SetLookFlag(m_threatEntity, true);
				SetLookTimer(500);
			}
			break;
		case PED_FLAG_EXPLOSION:
			SetLookFlag(CGeneral::GetRadianAngleBetweenPoints(
							m_eventOrThreat.x, m_eventOrThreat.y, GetPosition().x, GetPosition().y),
				true);
			SetLookTimer(500);
			break;
		}
	}
}
