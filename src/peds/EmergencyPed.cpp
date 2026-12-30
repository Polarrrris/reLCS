// EmergencyPed.cpp. Follows Vice City, adapted to the LCS code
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

CEmergencyPed::CEmergencyPed(uint32 type) : CPed(type)
{
	switch (type){
		case PEDTYPE_EMERGENCY:
			SetModelIndex(MI_MEDIC);
			m_pRevivedPed = NULL;
			field_1360 = 0;
			break;
		case PEDTYPE_FIREMAN:
			SetModelIndex(MI_FIREMAN);
			m_pRevivedPed = NULL;
			break;
		default:
			break;
	}
	m_nEmergencyPedState = EMERGENCY_PED_READY;
	m_pAttendedAccident = NULL;
	m_bStartedToCPR = false;
}

void
CEmergencyPed::ProcessControl()
{
	CPed::ProcessControl();
	if (bWasPostponed)
		return;
	if(GetPedState() != PED_DEAD && GetPedState() != PED_DIE) {
		GetWeapon()->Update(m_audioEntityId, NULL);
		if (IsPedInControl() && m_moved.Magnitude() > 0.0f)
			Avoid();
		switch (m_nPedState) {
			case PED_SEEK_ENTITY:
				if (m_pSeekTarget) {
					m_vecSeekPos = m_pSeekTarget->GetPosition();
					Seek();
				} else {
					ClearSeek();
				}
				break;
			case PED_SEEK_POS:
				Seek();
				break;
			default:
				break;
		}
		switch (m_nPedType) {
			case PEDTYPE_EMERGENCY:
				if (IsPedInControl() || m_nPedState == PED_DRIVING)
					MedicAI();
				break;
			case PEDTYPE_FIREMAN:
				if (IsPedInControl())
					FiremanAI();
				break;
			default:
				return;
		}
	}
}


void
CEmergencyPed::MedicAI()
{
	CVector unused1, unused2, unused3;	// 0x30 bytes of the frame that the code does not touch
	CVector revivedPedPos, midPos, headPos;
	float distToEmergency;
	if (!bInVehicle && IsPedInControl()) {
		ScanForDelayedResponseThreats();
		if (m_threatFlags && CTimer::GetTimeInMilliseconds() > m_threatCheckTimer) {
			CheckThreatValidity();
			m_threatFlags = 0;
			m_threatCheckTimer = 0;
			CPed *threat = (CPed*)m_threatEntity;
			if (threat && threat->GetType() == ENTITY_TYPE_PED && threat->IsPlayer()) {
				if (threat->GetWeapon()->IsTypeMelee()) {
					SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, m_threatEntity);
				} else {
					SetFlee(m_threatEntity, 6000);
					Say(SOUND_PED_FLEE_SPRINT);
				}
				return;
			}
		}
	}
	CVehicle *vehicle;
	if (bInVehicle && (vehicle = m_pMyVehicle) != NULL) {
		if (vehicle->m_vehType == VEHICLE_TYPE_CAR && m_objective != OBJECTIVE_LEAVE_CAR) {
			CAccident *accident = gAccidentManager.FindNearestAccident(vehicle->GetPosition(), &distToEmergency);
			if (accident && distToEmergency < 25.0f && m_pMyVehicle->m_vecMoveSpeed.Magnitude() < 0.01f) {

				vehicle->AutoPilot.m_nCarMission = MISSION_NONE;
				SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
				Say(SOUND_PED_LEAVE_VEHICLE);
			} else if (m_pMyVehicle->pDriver == this && m_nPedState == PED_DRIVING
				&& vehicle->AutoPilot.m_nCarMission == MISSION_NONE && !(CGeneral::GetRandomNumber() & 31)) {
				bool waitUntilMedicEntersCar = false;
				for (int32 i = 0; i < m_numNearPeds; ++i) {
					if (m_nearPeds[i]->m_nPedType == PEDTYPE_EMERGENCY) {
						if ((m_nearPeds[i]->m_nPedState == PED_SEEK_CAR || m_nearPeds[i]->m_nPedState == PED_ENTER_CAR)
							&& m_nearPeds[i]->m_pMyVehicle == m_pMyVehicle) {
							waitUntilMedicEntersCar = true;
							break;
						}
					}
				}
				if (!waitUntilMedicEntersCar) {
					CCarCtrl::JoinCarWithRoadSystem(vehicle);
					vehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
					vehicle->m_bSirenOrAlarm = false;
					vehicle->AutoPilot.m_nCruiseSpeed = 12;
					vehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_SLOW_DOWN_FOR_CARS;
					if (vehicle->bIsAmbulanceOnDuty) {
						vehicle->bIsAmbulanceOnDuty = false;
						--CCarCtrl::NumAmbulancesOnDuty;
					}
				}
			}
		}
	}
	CAccident *nearestAccident;
	if (IsPedInControl()) {
		switch (m_nEmergencyPedState) {
			case EMERGENCY_PED_READY:
				nearestAccident = gAccidentManager.FindNearestAccident(GetPosition(), &distToEmergency);
				field_1360 = 0;
				if (nearestAccident) {
					m_pRevivedPed = nearestAccident->m_pVictim;
					m_pRevivedPed->RegisterReference((CEntity**)&m_pRevivedPed);
					m_pRevivedPed->m_pedIK.GetComponentPosition(midPos, PED_MID);
					m_pRevivedPed->m_pedIK.GetComponentPosition(headPos, PED_HEAD);
					midPos = (headPos + midPos) * 0.5f;
				revivedPedPos = m_pRevivedPed->GetPosition();	// not used
				SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, midPos);
					bIsRunning = true;
					m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
					m_pAttendedAccident = nearestAccident;
					++m_pAttendedAccident->m_nMedicsAttending;
				} else {
					if (m_pMyVehicle) {
						if (!bInVehicle) {
							if (m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER && !m_pMyVehicle->pDriver && !m_pMyVehicle->m_nGettingInFlags) {
							SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
						} else {
							if (m_pMyVehicle->pDriver && m_pMyVehicle->pDriver->m_nPedType != PEDTYPE_EMERGENCY && m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT) {
								SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, m_pMyVehicle->pDriver);
							} else if (m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER
								&& m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER
								&& m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT) {
								SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_pMyVehicle);
							}
						}
					}
				} else if (m_nPedState != PED_WANDER_PATH) {
						SetWanderPath(CGeneral::GetRandomNumber() & 7);
					}
				}
				break;
			case EMERGENCY_PED_DETERMINE_NEXT_STATE:
				nearestAccident = gAccidentManager.FindNearestAccident(GetPosition(), &distToEmergency);
				if (nearestAccident) {
					if (nearestAccident != m_pAttendedAccident || m_nPedState != PED_SEEK_POS) {
						m_pRevivedPed = nearestAccident->m_pVictim;
						m_pRevivedPed->RegisterReference((CEntity**)&m_pRevivedPed);
						if (!InRange(m_pRevivedPed)) {
							m_nEmergencyPedState = EMERGENCY_PED_STOP;
							break;
						}
						m_pRevivedPed->m_pedIK.GetComponentPosition(midPos, PED_MID);
						m_pRevivedPed->m_pedIK.GetComponentPosition(headPos, PED_HEAD);
						midPos = (headPos + midPos) * 0.5f;
				SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, midPos);
						bIsRunning = true;
						--m_pAttendedAccident->m_nMedicsAttending;
						++nearestAccident->m_nMedicsAttending;
						m_pAttendedAccident = nearestAccident;
					}
				} else {
					m_nEmergencyPedState = EMERGENCY_PED_STOP;
					bIsRunning = false;
				}
				if (distToEmergency < 5.0f) {
					if (m_pRevivedPed->m_pFire) {
						bIsRunning = false;
						SetMoveState(PEDMOVE_STILL);
					} else if (distToEmergency < 4.5f) {
						bIsRunning = false;
						SetMoveState(PEDMOVE_WALK);
						if (distToEmergency < 1.0f
							|| distToEmergency < 4.5f && m_pAttendedAccident->m_nMedicsPerformingCPR) {
							m_nEmergencyPedState = EMERGENCY_PED_START_CPR;
						}
					}
				}
				break;
			case EMERGENCY_PED_START_CPR:
				if (!m_pRevivedPed || m_pRevivedPed->m_fHealth > 0.0f || m_pRevivedPed->bFadeOut) {
					m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
				} else {
					m_pRevivedPed->m_bloodyFootprintCountOrDeathTime = CTimer::GetTimeInMilliseconds();
					SetMoveState(PEDMOVE_STILL);
					SetPedState(PED_CPR);
					m_nLastPedState = PED_CPR;
					SetLookFlag(m_pRevivedPed, 0);
					SetLookTimer(500);
					Say(SOUND_PED_HEALING);
					if (m_pAttendedAccident->m_nMedicsPerformingCPR) {
						SetIdle();
						m_nEmergencyPedState = EMERGENCY_PED_STAND_STILL;
						SetLookTimer(2000);
					} else {
						m_nEmergencyPedState = EMERGENCY_PED_FACE_TO_PATIENT;
						m_pVehicleAnim = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_MEDIC, ANIM_MEDIC_CPR, 4.0f);
						bIsDucking = true;
						SetLookTimer(2000);
					}
					++m_pAttendedAccident->m_nMedicsPerformingCPR;
					m_bStartedToCPR = true;
				}
				break;
			case EMERGENCY_PED_FACE_TO_PATIENT:
				if (!m_pRevivedPed || m_pRevivedPed->m_fHealth > 0.0f)
					m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
				else {
					m_pRevivedPed->m_pedIK.GetComponentPosition(midPos, PED_MID);
					m_pRevivedPed->m_pedIK.GetComponentPosition(headPos, PED_HEAD);
					midPos = (headPos + midPos) * 0.5f;
					m_fRotationDest = atan2f(GetPosition().x - midPos.x, midPos.y - GetPosition().y);
					m_fRotationDest = CGeneral::LimitAngle(m_fRotationDest);
					m_pLookTarget = m_pRevivedPed;
					m_pLookTarget->RegisterReference((CEntity**)&m_pLookTarget);
					TurnBody();
					if (Abs(m_fRotationCur - m_fRotationDest) < DEGTORAD(45.0f))
						m_nEmergencyPedState = EMERGENCY_PED_PERFORM_CPR;
					else
						m_fRotationCur = (m_fRotationCur + m_fRotationDest) * 0.5f;
				}
				break;
			case EMERGENCY_PED_PERFORM_CPR:
				if (!m_pRevivedPed || m_pRevivedPed->m_fHealth > 0.0f) {
					m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
					break;
				}
				m_pRevivedPed->m_pedIK.GetComponentPosition(midPos, PED_MID);
				m_pRevivedPed->m_pedIK.GetComponentPosition(headPos, PED_HEAD);
				midPos = (headPos + midPos) * 0.5f;
				m_fRotationDest = atan2f(GetPosition().x - midPos.x, midPos.y - GetPosition().y);
				m_fRotationDest = CGeneral::LimitAngle(m_fRotationDest);
				m_pLookTarget = m_pRevivedPed;
				m_pLookTarget->RegisterReference((CEntity**)&m_pLookTarget);
				TurnBody();
				if (CTimer::GetTimeInMilliseconds() > m_lookTimer) {
					m_nEmergencyPedState = EMERGENCY_PED_STOP_CPR;
					SetPedState(PED_NONE);
					SetMoveState(PEDMOVE_WALK);
					m_pVehicleAnim = NULL;
					if (!m_pRevivedPed->bBodyPartJustCameOff) {
						m_pRevivedPed->m_fHealth = 100.0f;
						m_pRevivedPed->SetPedState(PED_NONE);
						m_pRevivedPed->m_nLastPedState = PED_WANDER_PATH;
						m_pRevivedPed->SetGetUp();
						m_pRevivedPed->SetUsesCollision(true);
						m_pRevivedPed->SetMoveState(PEDMOVE_WALK);
						m_pRevivedPed->RestartNonPartialAnims();
						m_pRevivedPed->bIsPedDieAnimPlaying = false;
						m_pRevivedPed->bKnockedUpIntoAir = false;
						m_pRevivedPed->bKnockedOffBike = false;
						m_pRevivedPed->m_pCollidingEntity = NULL;
						m_pRevivedPed->Say(SOUND_PED_ACCIDENTREACTION1);
					}
				} else {
					SetMoveState(PEDMOVE_STILL);
				}
				break;
			case EMERGENCY_PED_STOP_CPR:
				m_nEmergencyPedState = EMERGENCY_PED_STOP;
				bIsDucking = true;
				break;
			case EMERGENCY_PED_STAND_STILL:
				if (!m_pRevivedPed || m_pRevivedPed->m_fHealth > 0.0f)
					m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
				else {
					if (!m_pAttendedAccident->m_pVictim)
						m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
					if (!m_pAttendedAccident->m_nMedicsPerformingCPR)
						m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
					if (gAccidentManager.UnattendedAccidents())
						m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
				}
				break;
			case EMERGENCY_PED_STOP:
				m_bStartedToCPR = false;
				SetPedState(PED_NONE);
				if (m_pAttendedAccident) {
					m_pAttendedAccident->m_pVictim = NULL;
					--m_pAttendedAccident->m_nMedicsAttending;
					m_pAttendedAccident = NULL;
				}
				SetWanderPath(CGeneral::GetRandomNumber() & 7);
				m_pRevivedPed = NULL;
				m_nEmergencyPedState = EMERGENCY_PED_READY;
				SetMoveState(PEDMOVE_WALK);
				break;
			default: break;
		}
	}
}

void
CEmergencyPed::FiremanAI()
{
	float fireDist;
	CFire *nearestFire;
	switch (m_nEmergencyPedState) {
		case EMERGENCY_PED_READY:
			nearestFire = gFireManager.FindNearestFire(GetPosition(), &fireDist);
			if (nearestFire) {
				SetPedState(PED_NONE);
				SetSeek(nearestFire->m_vecPos, 1.0f);
				SetMoveState(PEDMOVE_RUN);
				m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
				m_pAttendedFire = nearestFire;
			}
			break;
		case EMERGENCY_PED_DETERMINE_NEXT_STATE:
			nearestFire = gFireManager.FindNearestFire(GetPosition(), &fireDist);
			if (nearestFire && nearestFire != m_pAttendedFire) {
				SetPedState(PED_NONE);
				SetSeek(nearestFire->m_vecPos, 1.0f);
				SetMoveState(PEDMOVE_RUN);
				m_pAttendedFire = nearestFire;
			} else {
				m_nEmergencyPedState = EMERGENCY_PED_STOP;
			}
			// "Extinguish" the fire (Will overwrite the stop decision above if the attended and nearest fires are same)
			if (fireDist < 5.0f) {
				SetIdle();
				m_nEmergencyPedState = EMERGENCY_PED_STAND_STILL;
			}
			break;
		case EMERGENCY_PED_STAND_STILL:
	{
		if (!m_pAttendedFire->m_bIsOngoing)
			m_nEmergencyPedState = EMERGENCY_PED_STOP;
		float dist = 30.0f;
		if (gFireManager.FindNearestFire(GetPosition(), &dist))
			m_nEmergencyPedState = EMERGENCY_PED_DETERMINE_NEXT_STATE;
		Say(SOUND_PED_EXTINGUISHING_FIRE);
		break;
	}
	case EMERGENCY_PED_STOP:
			SetPedState(PED_NONE);
			SetWanderPath(CGeneral::GetRandomNumber() & 7);
			m_pAttendedFire = NULL;
			m_nEmergencyPedState = EMERGENCY_PED_READY;
			SetMoveState(PEDMOVE_WALK);
			break;
		default: break;
	}
}

bool
CEmergencyPed::InRange(CPed *victim)
{
	if (!m_pMyVehicle)
		return true;
	CVector dist;
	dist = m_pMyVehicle->GetPosition() - victim->GetPosition();
	if (dist.Magnitude() > 30.0f)
		return false;
	return true;
}
