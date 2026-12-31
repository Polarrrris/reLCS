// CarAI.cpp: CCarAI. Functions in address order (0x29A1C0 ... 0x29CB64)
#include "carai.h"
#include "carctrl.h"
#include "vehicle.h"
#include "ped.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "handling.h"
#include "ZoneCull.h"
#include "accident.h"
#include "fire.h"
#include "population.h"
#include "effects.h"

#define TIME_COPS_WAIT_TO_EXIT_AFTER_STOPPING 2500
// a macro in the original too: the first argument is evaluated four times
#define DISTANCE2D(a, b) Sqrt(((a).x - (b).x) * ((a).x - (b).x) + ((a).y - (b).y) * ((a).y - (b).y))

float
CCarAI::FindSwitchDistanceClose(CVehicle *pVehicle)
{
	return pVehicle->AutoPilot.m_nSwitchDistance;
}

static inline float
FindSwitchDistanceFarNormalVehicle(CVehicle *pVehicle)
{
	return pVehicle->AutoPilot.m_nSwitchDistance + 5.0f;
}

float
CCarAI::FindSwitchDistanceFar(CVehicle *pVehicle)
{
	if (pVehicle->bIsLawEnforcer)
		return 50.0f;
	return FindSwitchDistanceFarNormalVehicle(pVehicle);
}

void
CCarAI::BackToCruisingIfNoWantedLevel(CVehicle *pVehicle)
{
	if (FindPlayerPed()->m_Wanted.m_bIgnoredByEveryone ||
		pVehicle->bIsLawEnforcer &&
			(FindPlayerPed()->m_Wanted.m_nWantedLevel == 0 || FindPlayerPed()->m_Wanted.m_bIgnoredByCops ||
				CCullZones::NoPolice())) {
		CCarCtrl::JoinCarWithRoadSystem(pVehicle);
		pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
		pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		pVehicle->m_bSirenOrAlarm = false;
		if (CCullZones::NoPolice())
			pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
	}
}

#define IsFarFromPlayer(pos, dist) \
	(Abs(FindPlayerCoors().x - (pos).x) > (dist) || Abs(FindPlayerCoors().y - (pos).y) > (dist))

//! MAYBE: a helper of ours, whether the original had one is not known
static inline bool
IsAlmostEqual(float a, float b, float eps)
{
	return AbsRef(a - b) < eps;
}
static inline float
FindSpeedMultiplierWithSpeedFromNodes(int8 type)
{
	switch (type) {
	case 1: return 1.5f;
	case 2: return 2.0f;
	}
	return 1.0f;
}

void
CCarAI::UpdateCarAI(CVehicle *pVehicle)
{
	if (pVehicle->bIsLawEnforcer) {
		if (pVehicle->AutoPilot.m_nCarMission == MISSION_BLOCKPLAYER_FARAWAY ||
			pVehicle->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_FARAWAY ||
			pVehicle->AutoPilot.m_nCarMission == MISSION_BLOCKPLAYER_CLOSE ||
			pVehicle->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE)
			pVehicle->AutoPilot.m_nCruiseSpeed = FindPoliceCarSpeedForWantedLevel(pVehicle);
	}
	float distance;
	switch (pVehicle->GetStatus()) {
	case STATUS_PLAYER:
	case STATUS_PLAYER_PLAYBACKFROMBUFFER:
	case STATUS_TRAIN_MOVING:
	case STATUS_TRAIN_NOT_MOVING:
	case STATUS_FERRY_MOVING:
	case STATUS_FERRY_NOT_MOVING:
	case STATUS_HELI:
	case STATUS_PLANE:
	case STATUS_PLAYER_REMOTE:
	case STATUS_PLAYER_DISABLED: break;
	case STATUS_SIMPLE:
		if (pVehicle->m_pCurGroundEntity &&
			CBridge::ThisIsABridgeObjectMovingUp(pVehicle->m_pCurGroundEntity->GetModelIndex()))
			pVehicle->SetStatus(STATUS_PHYSICS);
		if ((pVehicle->m_randomSeed & 63) == (CTimer::GetFrameCounter() & 63)) {
			CColPoint point;
			CEntity *entity;
			if (!CWorld::ProcessVerticalLine(
					pVehicle->GetPosition(), -2.0f, point, entity, true, false, false, false, true, false, nil)) {
				DebugPrintf("FLOATING CAR TURNED INTO PHYSICS CAR!\n");
				pVehicle->SetStatus(STATUS_PHYSICS);
			}
		}
	case STATUS_PHYSICS:
		switch (pVehicle->AutoPilot.m_nCarMission) {
		case MISSION_RAMPLAYER_FARAWAY: {
			distance = DISTANCE2D(FindPlayerCoors(), pVehicle->GetPosition());
			if (distance < FindSwitchDistanceClose(pVehicle) || pVehicle->AutoPilot.m_bIgnorePathfinding) {
				pVehicle->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_CLOSE;
				if (pVehicle->UsesSiren())
					pVehicle->m_bSirenOrAlarm = true;
			}
			BackToCruisingIfNoWantedLevel(pVehicle);
			break;
		}
		case MISSION_RAMPLAYER_CLOSE: {
			distance = DISTANCE2D(FindPlayerCoors(), pVehicle->GetPosition());
			if (distance > FindSwitchDistanceFar(pVehicle) && !pVehicle->AutoPilot.m_bIgnorePathfinding) {
				bool joined = CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, FindPlayerCoors(), true);
				if (!joined) {
					pVehicle->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_FARAWAY;
					pVehicle->m_bSirenOrAlarm = false;
					pVehicle->m_nCarHornTimer = 0;
				}
			} else {
				if (FindPlayerVehicle()) {
					if (pVehicle->GetHasCollidedWith(FindPlayerVehicle())) {
						if (pVehicle->AutoPilot.m_nTempAction != TEMPACT_TURNLEFT &&
							pVehicle->AutoPilot.m_nTempAction != TEMPACT_TURNRIGHT) {
							if (FindPlayerVehicle()->GetMoveSpeed().Magnitude() < 0.05f) {
								pVehicle->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
								pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 800;
							} else {
								pVehicle->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
								pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 50;
							}
						}
					}
				}
				if (FindPlayerVehicle() && FindPlayerVehicle()->GetMoveSpeed().Magnitude() < 0.05f)
					pVehicle->m_nTimeBlocked += Quotient(1000.0f, 60.0f) * CTimer::GetTimeStep();
				else
					pVehicle->m_nTimeBlocked = 0;
				if (!FindPlayerVehicle() || FindPlayerVehicle()->IsUpsideDown() ||
					FindPlayerVehicle()->GetMoveSpeed().Magnitude() < 0.05f &&
						pVehicle->m_nTimeBlocked > TIME_COPS_WAIT_TO_EXIT_AFTER_STOPPING) {
					if (pVehicle->bIsLawEnforcer &&
						(pVehicle->GetModelIndex() != MI_RHINO || pVehicle->m_randomSeed > 10000) && distance < 10.0f) {
						TellOccupantsToLeaveCar(pVehicle);
						pVehicle->AutoPilot.m_nCruiseSpeed = 0;
						pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
						if (FindPlayerPed()->m_Wanted.m_nWantedLevel <= 1)
							pVehicle->m_bSirenOrAlarm = false;
					}
				}
			}
			if (pVehicle->bIsLawEnforcer)
				MellowOutChaseSpeed(pVehicle);
			BackToCruisingIfNoWantedLevel(pVehicle);
			break;
		}
		case MISSION_BLOCKPLAYER_FARAWAY: {
			distance = DISTANCE2D(FindPlayerCoors(), pVehicle->GetPosition());
			if (distance < FindSwitchDistanceClose(pVehicle) || pVehicle->AutoPilot.m_bIgnorePathfinding) {
				pVehicle->AutoPilot.m_nCarMission = MISSION_BLOCKPLAYER_CLOSE;
				if (pVehicle->UsesSiren())
					pVehicle->m_bSirenOrAlarm = true;
			}
			BackToCruisingIfNoWantedLevel(pVehicle);
			break;
		}
		case MISSION_BLOCKPLAYER_CLOSE: {
			distance = DISTANCE2D(FindPlayerCoors(), pVehicle->GetPosition());
			if (distance > FindSwitchDistanceFar(pVehicle) && !pVehicle->AutoPilot.m_bIgnorePathfinding) {
				bool joined = CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, FindPlayerCoors(), true);
				if (!joined) {
					pVehicle->AutoPilot.m_nCarMission = MISSION_BLOCKPLAYER_FARAWAY;
					pVehicle->m_bSirenOrAlarm = false;
					pVehicle->m_nCarHornTimer = 0;
				}
			} else {
				if (FindPlayerVehicle() && FindPlayerVehicle()->GetMoveSpeed().Magnitude() < 0.04f)
					pVehicle->m_nTimeBlocked += Quotient(1000.0f, 60.0f) * CTimer::GetTimeStep();
				else
					pVehicle->m_nTimeBlocked = 0;
				if (!FindPlayerVehicle() || FindPlayerVehicle()->IsUpsideDown() ||
					FindPlayerVehicle()->GetMoveSpeed().Magnitude() < 0.04f &&
						pVehicle->m_nTimeBlocked > TIME_COPS_WAIT_TO_EXIT_AFTER_STOPPING) {
					if (pVehicle->bIsLawEnforcer &&
						(pVehicle->GetModelIndex() != MI_RHINO || pVehicle->m_randomSeed > 10000) && distance < 10.0f) {
						TellOccupantsToLeaveCar(pVehicle);
						pVehicle->AutoPilot.m_nCruiseSpeed = 0;
						pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
						if (FindPlayerPed()->m_Wanted.m_nWantedLevel <= 1)
							pVehicle->m_bSirenOrAlarm = false;
					}
				}
			}
			if (pVehicle->bIsLawEnforcer)
				MellowOutChaseSpeed(pVehicle);
			BackToCruisingIfNoWantedLevel(pVehicle);
			break;
		}
		case MISSION_GOTOCOORDS:
			distance = DISTANCE2D(pVehicle->AutoPilot.m_vecDestinationCoors, pVehicle->GetPosition());
			if (distance < pVehicle->AutoPilot.m_nSwitchDistance || pVehicle->AutoPilot.m_bIgnorePathfinding)
				pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
			break;
		case MISSION_GOTOCOORDS_ACCURATE:
			distance = DISTANCE2D(pVehicle->AutoPilot.m_vecDestinationCoors, pVehicle->GetPosition());
			if (distance < pVehicle->AutoPilot.m_nSwitchDistance || pVehicle->AutoPilot.m_bIgnorePathfinding)
				pVehicle->AutoPilot.m_nCarMission = MISSION_GOTO_COORDS_STRAIGHT_ACCURATE;
			break;
		case MISSION_GOTOCOORDS_STRAIGHT: {
			distance = DISTANCE2D(pVehicle->AutoPilot.m_vecDestinationCoors, pVehicle->GetPosition());
			if ((pVehicle->bIsAmbulanceOnDuty || pVehicle->bIsFireTruckOnDuty) && distance < 20.0f)
				pVehicle->AutoPilot.m_nCarMission = MISSION_EMERGENCYVEHICLE_STOP;
			if (distance < 3.0f) {
				pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
				pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
				if (pVehicle->bParking) {
					TellOccupantsToLeaveCar(pVehicle);
					pVehicle->bParking = false;
				}
			} else if (distance > FindSwitchDistanceFarNormalVehicle(pVehicle) &&
				!pVehicle->AutoPilot.m_bIgnorePathfinding && (CTimer::GetFrameCounter() & 7) == 0) {
				pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
				if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, pVehicle->AutoPilot.m_vecDestinationCoors, true))
					pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
				else
					pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS;
			}
			break;
		}
		case MISSION_GOTO_COORDS_STRAIGHT_ACCURATE: {
			distance = DISTANCE2D(pVehicle->AutoPilot.m_vecDestinationCoors, pVehicle->GetPosition());
			if (distance < 1.0f) {
				pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
				pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
				if (pVehicle->bParking) {
					TellOccupantsToLeaveCar(pVehicle);
					pVehicle->bParking = false;
				}
			} else if (distance > FindSwitchDistanceFarNormalVehicle(pVehicle) &&
				!pVehicle->AutoPilot.m_bIgnorePathfinding && (CTimer::GetFrameCounter() & 7) == 0) {
				pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
				if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, pVehicle->AutoPilot.m_vecDestinationCoors, true))
					pVehicle->AutoPilot.m_nCarMission = MISSION_GOTO_COORDS_STRAIGHT_ACCURATE;
				else
					pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_ACCURATE;
			}
			break;
		}
		case MISSION_EMERGENCYVEHICLE_STOP:
			if (pVehicle->GetMoveSpeed().Magnitude2D() < 0.01f) {
				float dist;
				if (pVehicle->bIsAmbulanceOnDuty) {
					dist = 30.0f;
					if (gAccidentManager.FindNearestAccident(pVehicle->GetPosition(), &dist)) {
						TellOccupantsToLeaveCar(pVehicle);
						pVehicle->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
					} else {
						CCarCtrl::JoinCarWithRoadSystem(pVehicle);
						pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
						pVehicle->m_bSirenOrAlarm = false;
						pVehicle->AutoPilot.m_nCruiseSpeed = 17;
						float dist;
						if (pVehicle->bIsAmbulanceOnDuty) {
							pVehicle->bIsAmbulanceOnDuty = false;
							--CCarCtrl::NumAmbulancesOnDuty;
						}
					}
				} else if (pVehicle->bIsFireTruckOnDuty) {
					dist = 30.0f;
					if (gFireManager.FindNearestFire(pVehicle->GetPosition(), &dist)) {
						TellOccupantsToLeaveCar(pVehicle);
						pVehicle->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
					} else {
						CCarCtrl::JoinCarWithRoadSystem(pVehicle);
						pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
						pVehicle->m_bSirenOrAlarm = false;
						pVehicle->AutoPilot.m_nCruiseSpeed = 17;
						if (pVehicle->bIsFireTruckOnDuty) {
							pVehicle->bIsFireTruckOnDuty = false;
							--CCarCtrl::NumFiretrucksOnDuty;
						}
					}
				}
			}
			break;
		case MISSION_RAMCAR_FARAWAY:
			if (pVehicle->AutoPilot.m_pTargetCar) {
				distance = DISTANCE2D(pVehicle->AutoPilot.m_pTargetCar->GetPosition(), pVehicle->GetPosition());
				if (distance < FindSwitchDistanceClose(pVehicle) || pVehicle->AutoPilot.m_bIgnorePathfinding)
					pVehicle->AutoPilot.m_nCarMission = MISSION_RAMCAR_CLOSE;
			} else
				pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
			break;
		case MISSION_RAMCAR_CLOSE:
			if (pVehicle->AutoPilot.m_pTargetCar) {
				BackToCruisingIfNoWantedLevel(pVehicle);
				distance = DISTANCE2D(pVehicle->AutoPilot.m_pTargetCar->GetPosition(), pVehicle->GetPosition());
				if (distance > FindSwitchDistanceFar(pVehicle) && !pVehicle->AutoPilot.m_bIgnorePathfinding) {
					pVehicle->AutoPilot.m_nCarMission = MISSION_RAMCAR_FARAWAY;
					CCarCtrl::JoinCarWithRoadSystem(pVehicle);
				} else {
					if (pVehicle->GetHasCollidedWith(pVehicle->AutoPilot.m_pTargetCar)) {
						if (pVehicle->GetMoveSpeed().Magnitude() < 0.04f) {
							pVehicle->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
							pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 800;
						}
					}
				}
			} else
				pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
			break;
		case MISSION_BLOCKCAR_FARAWAY:
			if (pVehicle->AutoPilot.m_pTargetCar) {
				distance = DISTANCE2D(pVehicle->AutoPilot.m_pTargetCar->GetPosition(), pVehicle->GetPosition());
				if (distance < FindSwitchDistanceClose(pVehicle) || pVehicle->AutoPilot.m_bIgnorePathfinding) {
					pVehicle->AutoPilot.m_nCarMission = MISSION_BLOCKCAR_CLOSE;
					if (pVehicle->UsesSiren())
						pVehicle->m_bSirenOrAlarm = true;
				}
			} else
				pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
			break;
		case MISSION_BLOCKCAR_CLOSE:
			if (pVehicle->AutoPilot.m_pTargetCar) {
				distance = DISTANCE2D(pVehicle->AutoPilot.m_pTargetCar->GetPosition(), pVehicle->GetPosition());
				if (distance > FindSwitchDistanceFar(pVehicle) && !pVehicle->AutoPilot.m_bIgnorePathfinding) {
					pVehicle->AutoPilot.m_nCarMission = MISSION_BLOCKCAR_FARAWAY;
					pVehicle->m_bSirenOrAlarm = false;
					pVehicle->m_nCarHornTimer = 0;
					CCarCtrl::JoinCarWithRoadSystem(pVehicle);
				}
			} else
				pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
			break;
		case MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_1:
			distance = DISTANCE2D(pVehicle->AutoPilot.m_vecDestinationCoors, pVehicle->GetPosition());
			if (distance < 1.5f)
				pVehicle->AutoPilot.m_nCarMission = MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_2;
			BackToCruisingIfNoWantedLevel(pVehicle);
			break;
		case MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_2: {
			distance = DISTANCE2D(FindPlayerCoors(), pVehicle->GetPosition());
			if (distance < 13.0f) {
				TellOccupantsToLeaveCar(pVehicle);
				pVehicle->AutoPilot.m_nCruiseSpeed = 0;
				pVehicle->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
			}
			if (distance > 70.0f || FindPlayerPed()->m_Wanted.m_bIgnoredByEveryone ||
				pVehicle->bIsLawEnforcer &&
					(FindPlayerPed()->m_Wanted.m_nWantedLevel == 0 || FindPlayerPed()->m_Wanted.m_bIgnoredByCops ||
						CCullZones::NoPolice())) {
				TellOccupantsToLeaveCar(pVehicle);
				pVehicle->AutoPilot.m_nCruiseSpeed = 0;
				pVehicle->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
			}
			break;
		}
		case MISSION_BLOCKPLAYER_FORWARDANDBACK: {
			float dx = FindPlayerCoors().x - pVehicle->GetPosition().x;
			float dy = FindPlayerCoors().y - pVehicle->GetPosition().y;
			float distance = MaxF(Sqrt(dx * dx + dy * dy), 0.001f);
			dx /= distance;
			dy /= distance;
			if (!FindPlayerVehicle() || dx * FindPlayerSpeed().x + dy * FindPlayerSpeed().y > 0.05f)
				pVehicle->AutoPilot.m_nCarMission = MISSION_BLOCKPLAYER_CLOSE;
			BackToCruisingIfNoWantedLevel(pVehicle);
			break;
		}
		case MISSION_ATTACKPLAYER:
			if (pVehicle->bIsLawEnforcer)
				MellowOutChaseSpeedBoat(pVehicle);
			BackToCruisingIfNoWantedLevel(pVehicle);
			break;
		default:
			if (pVehicle->bIsLawEnforcer && FindPlayerPed()->m_Wanted.m_nWantedLevel > 0 && !CCullZones::NoPolice()) {
				if (IsFarFromPlayer(pVehicle->GetPosition(), 10.0f)) {
					pVehicle->AutoPilot.m_nCruiseSpeed = FindPoliceCarSpeedForWantedLevel(pVehicle);
					pVehicle->SetStatus(STATUS_PHYSICS);
					if (pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BOAT)
						pVehicle->AutoPilot.m_nCarMission = FindPoliceBoatMissionForWantedLevel();
					else
						pVehicle->AutoPilot.m_nCarMission = FindPoliceCarMissionForWantedLevel();
					pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
					pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
				} else if (pVehicle->AutoPilot.m_nCarMission == MISSION_CRUISE) {
					pVehicle->SetStatus(STATUS_PHYSICS);
					TellOccupantsToLeaveCar(pVehicle);
					pVehicle->AutoPilot.m_nCruiseSpeed = 0;
					pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
					if (FindPlayerPed()->m_Wanted.m_nWantedLevel <= 1)
						pVehicle->m_bSirenOrAlarm = false;
				}
			}
			break;
		}
		break;
	case STATUS_ABANDONED:
	case STATUS_WRECKED:
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		pVehicle->AutoPilot.m_nCruiseSpeed = 0;
		break;
	}
	if (pVehicle->bIsLawEnforcer && FindPlayerPed()->m_Wanted.m_nWantedLevel >= 1 && CCullZones::PoliceAbandonCars()) {
		TellOccupantsToLeaveCar(pVehicle);
		pVehicle->AutoPilot.m_nCruiseSpeed = 0;
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
	}
	float flatSpeed = pVehicle->GetMoveSpeed().MagnitudeSqr2D();
	if (flatSpeed > SQR(0.018f)) {
		pVehicle->AutoPilot.m_nTimeToStartMission = CTimer::GetTimeInMilliseconds();
		pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	}
	if (pVehicle->GetStatus() == STATUS_PHYSICS && pVehicle->AutoPilot.m_nTempAction == TEMPACT_NONE) {
		if (pVehicle->AutoPilot.m_nCarMission != MISSION_NONE) {
			if (pVehicle->AutoPilot.m_nCarMission != MISSION_STOP_FOREVER &&
				pVehicle->AutoPilot.m_nCarMission != MISSION_BLOCKPLAYER_HANDBRAKESTOP &&
				pVehicle->AutoPilot.m_nCruiseSpeed != 0 &&
				(pVehicle->VehicleCreatedBy != RANDOM_VEHICLE || pVehicle->AutoPilot.m_nCarMission != MISSION_CRUISE)) {
				if (pVehicle->VehicleCreatedBy == MISSION_VEHICLE ||
					pVehicle->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_STOP_FOR_CARS &&
						pVehicle->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS) {
					if (CTimer::GetTimeInMilliseconds() - pVehicle->m_nLastTimeCollided > 500)
						pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
					if (flatSpeed < SQR(0.018f) &&
						CTimer::GetTimeInMilliseconds() - pVehicle->AutoPilot.m_nAntiReverseTimer > 2000) {
						pVehicle->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
						if (pVehicle->AutoPilot.m_nCarMission != MISSION_NONE &&
								pVehicle->AutoPilot.m_nCarMission != MISSION_CRUISE ||
							pVehicle->VehicleCreatedBy == MISSION_VEHICLE)
							pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 1500;
						else
							pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 700;
						pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
						if (pVehicle->VehicleCreatedBy == RANDOM_VEHICLE)
							pVehicle->AutoPilot.m_nDrivingStyle =
								MaxR<int8>(DRIVINGSTYLE_AVOID_CARS, pVehicle->AutoPilot.m_nDrivingStyle);
						pVehicle->PlayCarHorn();
					}
				}
			}
		}
	}
	if ((pVehicle->m_randomSeed & 7) == 0) {
		if (CTimer::GetTimeInMilliseconds() - pVehicle->AutoPilot.m_nTimeToStartMission > 30000 &&
			CTimer::GetPreviousTimeInMilliseconds() - pVehicle->AutoPilot.m_nTimeToStartMission <= 30000 &&
			pVehicle->AutoPilot.m_nCarMission == MISSION_CRUISE && !CTrafficLights::ShouldCarStopForBridge(pVehicle)) {
			pVehicle->SetStatus(STATUS_PHYSICS);
			CCarCtrl::SwitchVehicleToRealPhysics(pVehicle);
			pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
			pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 400;
		}
	}
	if (pVehicle->bIsLawEnforcer) {
		if (pVehicle->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_FARAWAY ||
			pVehicle->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE) {
			if (FindPlayerVehicle() && FindPlayerVehicle()->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE)
				pVehicle->AutoPilot.m_nCarMission = MISSION_BLOCKPLAYER_FARAWAY;
		}
	}
	if (pVehicle->GetUp().z < -0.7f) {
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_WAIT;
		pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 1000;
	}
	if (pVehicle->AutoPilot.m_nTempAction == TEMPACT_NONE) {
		switch (pVehicle->AutoPilot.m_nCarMission) {
		case MISSION_RAMPLAYER_FARAWAY:
		case MISSION_RAMPLAYER_CLOSE:
		case MISSION_BLOCKPLAYER_FARAWAY:
		case MISSION_BLOCKPLAYER_CLOSE:
			if (FindPlayerVehicle() && FindPlayerSpeed().Magnitude() > pVehicle->GetMoveSpeed().Magnitude()) {
				if (FindPlayerSpeed().Magnitude() > 0.1f) {
					if (FindPlayerVehicle()->GetForward().x * pVehicle->GetForward().x +
							FindPlayerVehicle()->GetForward().y * pVehicle->GetForward().y >
						0.0f) {
						float dx = pVehicle->GetPosition().x - FindPlayerCoors().x;
						float dy = pVehicle->GetPosition().y - FindPlayerCoors().y;
						float distance = Sqrt(dx * dx + dy * dy);
						float sx = FindPlayerSpeed().x;
						float sy = FindPlayerSpeed().y;
						if (0.5f * distance * Sqrt(sx * sx + sy * sy) < dx * sx + dy * sy) {
							if ((FindPlayerCoors() - pVehicle->GetPosition()).Magnitude() > 12.0f) {
								pVehicle->AutoPilot.m_nTempAction = TEMPACT_WAIT;
								pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 500;
							}
						}
					}
				}
			}
			break;
		default: break;
		}
	}
	if (pVehicle->pDriver && pVehicle->pDriver->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
		if ((pVehicle->GetPosition() - FindPlayerCoors()).Magnitude() < 15.0f) {
			if (!FindPlayerVehicle() || pVehicle->GetHasCollidedWith(FindPlayerVehicle())) {
				pVehicle->AutoPilot.m_nTempAction = TEMPACT_WAIT;
				pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 3000;
			}
		}
	}
	if (pVehicle->m_bSirenOrAlarm) {
		if (((pVehicle->m_randomSeed ^ CGeneral::GetRandomNumber()) & 0xFF) == 0xAD)
			pVehicle->m_nCarHornTimer = 45;
	}
	float target = 1.0f;
	if (pVehicle->AutoPilot.m_nCarMission == MISSION_CRUISE)
		target = FindSpeedMultiplierWithSpeedFromNodes(pVehicle->AutoPilot.m_nCruiseSpeedMultiplierType);
	float change = CTimer::GetTimeStep() * 0.01f;
	if (IsAlmostEqual(pVehicle->AutoPilot.m_fCruiseSpeedMultiplier, target, change))
		pVehicle->AutoPilot.m_fCruiseSpeedMultiplier = target;
	else if (pVehicle->AutoPilot.m_fCruiseSpeedMultiplier > target)
		pVehicle->AutoPilot.m_fCruiseSpeedMultiplier -= change;
	else
		pVehicle->AutoPilot.m_fCruiseSpeedMultiplier += change;

	if (pVehicle->bIsLawEnforcer && FindPlayerPed()->m_Wanted.m_nWantedLevel > 0) {
		if (!FindPlayerVehicle() || FindPlayerVehicle()->GetVehicleAppearance() == VEHICLE_APPEARANCE_CAR ||
			FindPlayerVehicle()->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE) {
			if (pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BOAT) {
				pVehicle->AutoPilot.m_nTempAction = TEMPACT_WAIT;
				pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 1000;
			}
		} else if (FindPlayerVehicle()->GetVehicleAppearance() == VEHICLE_APPEARANCE_BOAT) {
			if (pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_CAR ||
				pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE) {
				pVehicle->AutoPilot.m_nTempAction = TEMPACT_WAIT;
				pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 1000;
			}
		}
	}
}

void
CCarAI::CarHasReasonToStop(CVehicle *pVehicle)
{
	pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
}

#define IsFurtherThan(a, b, dist) (Abs((a).x - (b).x) > (dist) || Abs((a).y - (b).y) > (dist))

float
CCarAI::GetCarToGoToCoors(CVehicle *pVehicle, CVector *pTarget)
{
	if (pVehicle->AutoPilot.m_nCarMission == MISSION_GOTOCOORDS ||
		pVehicle->AutoPilot.m_nCarMission == MISSION_GOTOCOORDS_STRAIGHT) {
		bool changed = IsFurtherThan(*pTarget, pVehicle->AutoPilot.m_vecDestinationCoors, 2.0f);
		if (changed)
			pVehicle->AutoPilot.m_vecDestinationCoors = *pTarget;
	} else {
		pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		pVehicle->AutoPilot.m_nCruiseSpeed = 20;
		pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		pVehicle->SetStatus(STATUS_PHYSICS);
		bool joined = CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, *pTarget, false);
		pVehicle->AutoPilot.m_nCarMission = joined ? MISSION_GOTOCOORDS_STRAIGHT : MISSION_GOTOCOORDS;
	}
	return DISTANCE2D(pVehicle->GetPosition(), *pTarget);
}

float
CCarAI::GetCarToParkAtCoors(CVehicle *pVehicle, CVector *pTarget)
{
	GetCarToGoToCoors(pVehicle, pTarget);
	pVehicle->bParking = true;
	pVehicle->AutoPilot.m_nCruiseSpeed = 10;
	return DISTANCE2D(pVehicle->GetPosition(), *pTarget);
}

void
CCarAI::AddPoliceCarOccupants(CVehicle *pVehicle)
{
	if (pVehicle->bOccupantsHaveBeenGenerated)
		return;
	pVehicle->bOccupantsHaveBeenGenerated = true;
	switch (pVehicle->GetModelIndex()) {
	case MI_POLICE:
	case MI_RHINO:
	case MI_BARRACKS:
		pVehicle->SetUpDriver();
		if (FindPlayerPed()->m_Wanted.m_nWantedLevel > 1)
			pVehicle->SetupPassenger(0);
		return;
	case MI_FBICAR:
	case MI_ENFORCER:
		pVehicle->SetUpDriver();
		pVehicle->SetupPassenger(0);
		pVehicle->SetupPassenger(1);
		pVehicle->SetupPassenger(2);
		return;
	case MI_VICECHEE: {
		CPed *cop = pVehicle->SetUpDriver();
		cop->bMiamiViceCop = true;
		cop = pVehicle->SetupPassenger(0);
		cop->bMiamiViceCop = true;
		CPopulation::NumMiamiViceCops += 2;
		CCarCtrl::MiamiViceCycle = (CCarCtrl::MiamiViceCycle + 1) % 4;
		CCarCtrl::LastTimeMiamiViceGenerated = CTimer::GetTimeInMilliseconds();
		return;
	}
	case MI_PREDATOR: pVehicle->SetUpDriver(); return;
	}
}

void
CCarAI::AddAmbulanceOccupants(CVehicle *pVehicle)
{
	pVehicle->SetUpDriver();
	pVehicle->SetupPassenger(1);
}

void
CCarAI::AddFiretruckOccupants(CVehicle *pVehicle)
{
	pVehicle->SetUpDriver();
	pVehicle->SetupPassenger(0);
}

void
CCarAI::TellOccupantsToLeaveCar(CVehicle *pVehicle)
{
	if (pVehicle->pDriver) {
		pVehicle->pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
		switch (pVehicle->GetModelIndex()) {
		case MI_FIRETRUCK:
		case MI_FBICAR:
		case MI_ENFORCER:
		case MI_BARRACKS:
		case MI_RHINO:
		case MI_POLICE: break;
		case MI_AMBULAN: pVehicle->pDriver->Say(SOUND_PED_LEAVE_VEHICLE); break;
		}
	}
	int32 timer = 100;
	for (int32 i = 0; i < pVehicle->m_nNumMaxPassengers; i++) {
		if (pVehicle->pPassengers[i]) {
			pVehicle->pPassengers[i]->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + timer;
			pVehicle->pPassengers[i]->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
			timer += CGeneral::GetRandomNumberInRange(200, 400);
		}
	}
}

void
CCarAI::TellOccupantsToFleeCar(CVehicle *pVehicle)
{
	if (pVehicle->pDriver && !pVehicle->pDriver->IsPlayer()) {
		pVehicle->pDriver->SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
		switch (pVehicle->GetModelIndex()) {
		case MI_FIRETRUCK:
		case MI_FBICAR:
		case MI_ENFORCER:
		case MI_BARRACKS:
		case MI_RHINO:
		case MI_POLICE: break;
		case MI_AMBULAN: pVehicle->pDriver->Say(SOUND_PED_LEAVE_VEHICLE); break;
		}
	}
	int32 timer = 100;
	for (int32 i = 0; i < pVehicle->m_nNumMaxPassengers; i++) {
		if (pVehicle->pPassengers[i]) {
			pVehicle->pPassengers[i]->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + timer;
			pVehicle->pPassengers[i]->SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
			timer += CGeneral::GetRandomNumberInRange(200, 400);
		}
	}
}

void
CCarAI::TellCarToRamOtherCar(CVehicle *pVehicle, CVehicle *pTarget)
{
	pVehicle->AutoPilot.m_pTargetCar = pTarget;
	pTarget->RegisterReference((CEntity **)&pVehicle->AutoPilot.m_pTargetCar);
	pVehicle->AutoPilot.m_nCarMission = MISSION_RAMCAR_FARAWAY;
	pVehicle->bEngineOn = true;
	int32 speed = pVehicle->AutoPilot.m_nCruiseSpeed, minSpeed = 6;
	pVehicle->AutoPilot.m_nCruiseSpeed = speed > minSpeed ? speed : minSpeed;
}

uint8
CCarAI::FindPoliceCarMissionForWantedLevel()
{
	switch (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel) {
	case 0:
	case 1: return MISSION_BLOCKPLAYER_FARAWAY;
	case 2: return (CGeneral::GetRandomNumber() & 3) >= 3 ? MISSION_RAMPLAYER_FARAWAY : MISSION_BLOCKPLAYER_FARAWAY;
	case 3: return (CGeneral::GetRandomNumber() & 3) >= 2 ? MISSION_RAMPLAYER_FARAWAY : MISSION_BLOCKPLAYER_FARAWAY;
	case 4:
	case 5:
	case 6: return (CGeneral::GetRandomNumber() & 3) >= 1 ? MISSION_RAMPLAYER_FARAWAY : MISSION_BLOCKPLAYER_FARAWAY;
	default: return MISSION_BLOCKPLAYER_FARAWAY;
	}
}

uint8
CCarAI::FindPoliceBoatMissionForWantedLevel()
{
	switch (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel) {
	case 0:
	case 1:
	default: return MISSION_BLOCKPLAYER_FARAWAY;
	case 2:
	case 3:
	case 4:
	case 5:
	case 6: return MISSION_ATTACKPLAYER;
	}
}

int32
CCarAI::FindPoliceCarSpeedForWantedLevel(CVehicle *pVehicle)
{
	switch (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel) {
	case 0: return CGeneral::GetRandomNumberInRange(12.0f, 16.0f);
	case 1: return 25;
	case 2: return 34;
	case 3: return 60.0f * pVehicle->pHandling->Transmission.fMaxCruiseVelocity * 0.9f;
	case 4: return 60.0f * pVehicle->pHandling->Transmission.fMaxCruiseVelocity * 1.2f;
	case 5: return 60.0f * pVehicle->pHandling->Transmission.fMaxCruiseVelocity * 1.25f;
	case 6: return 60.0f * pVehicle->pHandling->Transmission.fMaxCruiseVelocity * 1.3f;
	default: return 0;
	}
}

void
CCarAI::MellowOutChaseSpeed(CVehicle *pVehicle)
{
	if (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel == 1) {
		float distanceToPlayer = (pVehicle->GetPosition() - FindPlayerCoors()).Magnitude();
		if (FindPlayerVehicle()) {
			if (distanceToPlayer < 10.0f)
				pVehicle->AutoPilot.m_nCruiseSpeed = 15;
			else if (distanceToPlayer < 20.0f)
				pVehicle->AutoPilot.m_nCruiseSpeed = 22;
			else
				pVehicle->AutoPilot.m_nCruiseSpeed = 25;
		} else {
			if (distanceToPlayer < 20.0f)
				pVehicle->AutoPilot.m_nCruiseSpeed = 5;
			else if (distanceToPlayer < 40.0f)
				pVehicle->AutoPilot.m_nCruiseSpeed = 13;
			else
				pVehicle->AutoPilot.m_nCruiseSpeed = 25;
		}
	} else if (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel == 2) {
		float distanceToPlayer = (pVehicle->GetPosition() - FindPlayerCoors()).Magnitude();
		if (FindPlayerVehicle()) {
			if (distanceToPlayer < 10.0f)
				pVehicle->AutoPilot.m_nCruiseSpeed = 27;
			else if (distanceToPlayer < 20.0f)
				pVehicle->AutoPilot.m_nCruiseSpeed = 30;
			else
				pVehicle->AutoPilot.m_nCruiseSpeed = 34;
		} else {
			if (distanceToPlayer < 20.0f)
				pVehicle->AutoPilot.m_nCruiseSpeed = 5;
			else if (distanceToPlayer < 40.0f)
				pVehicle->AutoPilot.m_nCruiseSpeed = 18;
			else
				pVehicle->AutoPilot.m_nCruiseSpeed = 34;
		}
	}
	if (!FindPlayerVehicle() && FindPlayerPed()->GetMoveSpeed().Magnitude() < 0.07f) {
		if ((FindPlayerCoors() - pVehicle->GetPosition()).Magnitude() < 30.0f) {
			int32 speed = pVehicle->AutoPilot.m_nCruiseSpeed, maxSpeed = 10;
			pVehicle->AutoPilot.m_nCruiseSpeed = speed < maxSpeed ? speed : maxSpeed;
		}
	}
}

void
CCarAI::MellowOutChaseSpeedBoat(CVehicle *pVehicle)
{
	switch (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel) {
	case 0: pVehicle->AutoPilot.m_nCruiseSpeed = 8; break;
	case 1: pVehicle->AutoPilot.m_nCruiseSpeed = 10; break;
	case 2: pVehicle->AutoPilot.m_nCruiseSpeed = 15; break;
	case 3: pVehicle->AutoPilot.m_nCruiseSpeed = 20; break;
	case 4: pVehicle->AutoPilot.m_nCruiseSpeed = 25; break;
	case 5: pVehicle->AutoPilot.m_nCruiseSpeed = 30; break;
	case 6: pVehicle->AutoPilot.m_nCruiseSpeed = 40; break;
	}
}

void
CCarAI::MakeWayForCarWithSiren(CVehicle *pVehicle)
{
	float speedX = pVehicle->GetMoveSpeed().x;
	float speedY = pVehicle->GetMoveSpeed().y;
	float speed = Sqrt(speedX * speedX + speedY * speedY);
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	if (speed < 0.1f)
		return;
	float forwardX = speedX / speed;
	float forwardY = speedY / speed;
	while (i--) {
		CVehicle *pOther = pool->GetSlot(i);
		if (pOther && (pOther->m_vehType == VEHICLE_TYPE_CAR || pOther->m_vehType == VEHICLE_TYPE_BIKE) &&
			(pOther->GetStatus() == STATUS_SIMPLE || pOther->GetStatus() == STATUS_PHYSICS) &&
			pOther->VehicleCreatedBy == RANDOM_VEHICLE && !pOther->bIsLawEnforcer && pOther != pVehicle &&
			!pOther->bIsAmbulanceOnDuty && !pOther->bIsFireTruckOnDuty &&
			pOther->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_AVOID_CARS &&
			Abs(pVehicle->GetPosition().z - pOther->GetPosition().z) < 5.0f) {
			float distX = pOther->GetPosition().x - pVehicle->GetPosition().x;
			float distY = pOther->GetPosition().y - pVehicle->GetPosition().y;
			float distance = Sqrt(distX * distX + distY * distY);
			if (distance < speed * 45.0f + 20.0f) {
				float otherSpeedX = pOther->GetMoveSpeed().x;
				float otherSpeedY = pOther->GetMoveSpeed().y;
				if (Sqrt(otherSpeedX * otherSpeedX + otherSpeedY * otherSpeedY) > 0.05f) {
					float correlation = (forwardX * distX + forwardY * distY) / distance;
					if (correlation > 0.0f) {
						if (correlation > 0.8f) {
							if (forwardX * pOther->GetForward().x + forwardY * pOther->GetForward().y > 0.7f) {
								if (pOther->AutoPilot.m_nTempAction != TEMPACT_SWERVELEFT &&
									pOther->AutoPilot.m_nTempAction != TEMPACT_SWERVERIGHT) {
									if (distX * forwardY - distY * forwardX > 0.0f)
										pOther->AutoPilot.m_nTempAction = TEMPACT_SWERVELEFT;
									else
										pOther->AutoPilot.m_nTempAction = TEMPACT_SWERVERIGHT;
									pOther->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
								}
								pOther->SetStatus(STATUS_PHYSICS);
							} else if (otherSpeedX * distX + otherSpeedY * distY < 0.0f &&
								pOther->AutoPilot.m_nTempAction != TEMPACT_WAIT) {
								pOther->AutoPilot.m_nTempAction = TEMPACT_WAIT;
								pOther->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
							}
						} else if (otherSpeedX * distX + otherSpeedY * distY < 0.0f &&
							pOther->AutoPilot.m_nTempAction != TEMPACT_WAIT) {
							pOther->AutoPilot.m_nTempAction = TEMPACT_WAIT;
							pOther->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
						}
					}
				}
			}
		}
	}
}
