// CopPed.cpp. Follows Vice City, adapted to the LCS code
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

CCopPed::CCopPed(eCopType copType, int32 modifier) : CPed(PEDTYPE_COP)
{
	m_nCopType = copType;
	switch (copType) {
	case COP_STREET:
		SetModelIndex(MI_COP);
		GiveWeapon(WEAPONTYPE_NIGHTSTICK, 1000, true);
		GiveDelayedWeapon(WEAPONTYPE_COLT45, 1000);
		m_currentWeapon = WEAPONTYPE_UNARMED;
		m_fArmour = 0.0f;
		m_wepSkills = 208; /* TODO: what is this? seems unused */
		m_wepAccuracy = 75;
		break;
	case COP_SWAT:
	case COP_HELI_SWAT:
		SetModelIndex(MI_SWAT);
		GiveDelayedWeapon(WEAPONTYPE_UZI, 1000);
		SetCurrentWeapon(WEAPONTYPE_UZI);
		m_fArmour = 50.0f;
		m_wepSkills = 32; /* TODO: what is this? seems unused */
		m_wepAccuracy = 85;
		break;
	case COP_FBI:
		SetModelIndex(MI_FBI);
		GiveDelayedWeapon(WEAPONTYPE_MP5, 1000);
		SetCurrentWeapon(WEAPONTYPE_MP5);
		m_fArmour = 100.0f;
		m_wepSkills = 176; /* TODO: what is this? seems unused */
		m_wepAccuracy = 95;
		break;
	case COP_ARMY:
		SetModelIndex(MI_ARMY);
		GiveDelayedWeapon(WEAPONTYPE_MP5, 1000);
		SetCurrentWeapon(WEAPONTYPE_MP5);
		m_fArmour = 100.0f;
		m_wepSkills = 32; /* TODO: what is this? seems unused */
		m_wepAccuracy = 100;
		break;
	case COP_MIAMIVICE:
		switch (modifier) {
		case 0: SetModelIndex(MI_VICE1); break;
		case 1: SetModelIndex(MI_VICE2); break;
		case 2: SetModelIndex(MI_VICE3); break;
		case 3: SetModelIndex(MI_VICE4); break;
		case 4: SetModelIndex(MI_VICE5); break;
		case 5: SetModelIndex(MI_VICE6); break;
		case 6: SetModelIndex(MI_VICE7); break;
		case 7: SetModelIndex(MI_VICE8); break;
		}
		GiveDelayedWeapon(WEAPONTYPE_UZI, 1000);
		SetCurrentWeapon(WEAPONTYPE_UZI);
		m_fArmour = 100.0f;
		m_wepSkills = 176;
		m_wepAccuracy = 95;
		break;
	}
	m_bIsInPursuit = false;
	field_5FE = 1;
	m_bIsDisabledCop = false;
	m_attackTimer = 0;
	m_bBeatingSuspect = false;
	m_bStopAndShootDisabledZone = false;
	m_bDragsPlayerFromCar = false;
	m_bZoneDisabled = false;
	field_628 = -1;
	m_nRoadblockVeh = NULL;
	m_bThrowsSpikeTrap = false;
	m_pRopeEntity = NULL;
	m_fAbseilPos = 0.0f;
	m_nHassleTimer = 0;
	field_61C = 0;
	field_624 = 0;
	m_pStinger = new CStinger();
	SetWeaponLockOnTarget(NULL);
}

CCopPed::~CCopPed()
{
	ClearPursuit();
	m_pStinger->Remove();
	delete m_pStinger;
}

void
CCopPed::ProcessControl()
{
	if (m_nCopType == COP_HELI_SWAT)
		ProcessHeliSwat();

	CPed::ProcessControl();

	if (m_bThrowsSpikeTrap) {
		if (CGame::currArea != AREA_MALL)
			ProcessStingerCop();
		return;
	}
	if (m_pStinger && m_pStinger->bIsDeployed && m_pStinger->m_nSpikeState == STINGERSTATE_DEPLOYED && CGame::currArea != AREA_MALL)
		m_pStinger->Process();

	if (bWasPostponed)
		return;
	if (m_nPedState == PED_DEAD) {
		ClearPursuit();
		m_objective = OBJECTIVE_NONE;
		return;
	}
	if (m_nPedState == PED_DIE)
		return;
	if (m_nPedState == PED_ARREST_PLAYER) {
		ArrestPlayer();
		return;
	}
	GetWeapon()->Update(m_audioEntityId, NULL);
	if (m_moved.Magnitude() > 0.0f)
		Avoid();

	{	// a scope of its own: the slot of dist is used again by centre below, but not in between
	CPhysical *playerOrHisVeh;
	if (FindPlayerVehicle())
		playerOrHisVeh = FindPlayerVehicle();
	else
		playerOrHisVeh = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	CVector dist = playerOrHisVeh->GetPosition() - GetPosition();
	m_fDistanceToTarget = dist.Magnitude();
	if (CWorld::Players[CWorld::PlayerInFocus].m_pPed->GetPedState() == PED_ARRESTED || CWorld::Players[CWorld::PlayerInFocus].m_pPed->GetPedState() == PED_DEAD || CWorld::Players[CWorld::PlayerInFocus].m_pPed->GetPedState() == PED_DIE) {
		if (m_fDistanceToTarget < 5.0f) {
			SetArrestPlayer(CWorld::Players[CWorld::PlayerInFocus].m_pPed);
			return;
		}
		if (IsPedInControl())
			SetIdle();
	}
	CPlayerPed *player = FindPlayerPed();
	if (m_bIsInPursuit && player->GetPedState() != PED_ARRESTED && player->GetPedState() != PED_DEAD && player->GetPedState() != PED_DIE) {
		if (player->m_Wanted.m_CurrentCops == 1) {
			Say(SOUND_PED_COP_ALONE);
		} else {
			int numCopsNear = 0;
			for (int i = 0; i < player->m_numNearPeds; ++i) {
				if (player->m_nearPeds[i]->m_nPedType == PEDTYPE_COP && player->m_nearPeds[i]->m_nPedState != PED_DEAD)
					++numCopsNear;
			}
			if (numCopsNear > 3) {
				if ((CGeneral::GetRandomNumber() % 16) == 1)
					Say(SOUND_PED_COP_MANYCOPSAROUND);
			} else {
				Say(SOUND_PED_COP_LITTLECOPSAROUND);
				if (!player->bInVehicle) {
					CVector distToPlayer = player->GetPosition() - GetPosition();
					if (distToPlayer.MagnitudeSqr() < sq(20.0f)) {
						player->Say(SOUND_PED_PLAYER_FARFROMCOPS);
						if (player->m_nPedState != PED_ATTACK && player->m_nPedState != PED_AIM_GUN) {
							player->SetLookFlag(this, false);
							player->SetLookTimer(1000);
						}
					}
				}
			}
		}
	}

	if (IsPedInControl()) {
		switch (m_nCopType) {
		case COP_STREET:
		case COP_FBI:
		case COP_SWAT:
		case COP_ARMY:
		case 5:
			CopAI();
			break;
		case COP_HELI_SWAT:
			break;
		}
	} else if (bInVehicle && m_pMyVehicle) {
		if (m_pMyVehicle->pDriver == this && m_pMyVehicle->AutoPilot.m_nCarMission == MISSION_NONE &&
		    CanPedDriveOff() && m_pMyVehicle->VehicleCreatedBy != MISSION_VEHICLE) {
			CCarCtrl::JoinCarWithRoadSystem(m_pMyVehicle);
			m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
			m_pMyVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
			m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 17;
		}
	}
	if (IsPedInControl() || m_nPedState == PED_DRIVING)
		ScanForCrimes();

	switch (m_nPedState) {
	case PED_SEEK_ENTITY:
		if (m_pSeekTarget) {
			m_vecSeekPos = m_pSeekTarget->GetPosition();
			if (!Seek())
				break;
			if (m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT && m_fDistanceToTarget < 2.5f && FindPlayerPed()) {
				if (FindPlayerPed()->m_nPedState == PED_ARRESTED ||
				    m_fDistanceToTarget < 1.3f && (FindPlayerPed()->GetPedState() == PED_ENTER_CAR || FindPlayerPed()->GetPedState() == PED_CARJACK)) {
					SetArrestPlayer(FindPlayerPed());
					break;
				}
			}
		}
		RestorePreviousState();
		break;
	case PED_SEEK_POS:
		if (FindPlayerPed()->m_nPedState != PED_ARRESTED) {
			if (FindPlayerPed()->m_pMyVehicle && FindPlayerPed()->m_pMyVehicle->m_nNumGettingIn != 0)
				m_distanceToCountSeekDone = 1.3f;
			if (bDuckAndCover || !Seek())
				break;
			if (!FindPlayerVehicle() && FindPlayerPed() && (FindPlayerPed()->GetPedState() == PED_ENTER_CAR || FindPlayerPed()->GetPedState() == PED_CARJACK)) {
				SetArrestPlayer(CWorld::Players[CWorld::PlayerInFocus].m_pPed);
			} else if (m_vecSeekPos.z < GetPosition().z + 1.5f && m_vecSeekPos.z > GetPosition().z - 0.3f) {
				if (FindPlayerVehicle() && FindPlayerVehicle()->CanPedEnterCar() && FindPlayerVehicle()->m_nNumGettingIn == 0 &&
				    FindPlayerVehicle()->m_vehType != 2)
					SetCarJack(FindPlayerVehicle());
			} else
				SetMoveState(PEDMOVE_STILL);
		} else {
			SetIdle();
			SetLookFlag(CWorld::Players[CWorld::PlayerInFocus].m_pPed, false);
			SetLookTimer(1000);
			RestorePreviousObjective();
		}
		break;
	case PED_IDLE:
	case PED_ATTACK:
		if (m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT && FindPlayerPed() && (FindPlayerPed()->GetPedState() == PED_ENTER_CAR || FindPlayerPed()->GetPedState() == PED_CARJACK) && m_fDistanceToTarget < 1.3f)
			SetArrestPlayer(FindPlayerPed());
		break;
	case PED_DRIVING:
	default:
		break;
	}

	if (m_pPointGunAt)
		Say(SOUND_PED_COP_TARGETING);

	if (m_bStopAndShootDisabledZone) {
		bool dontShoot = false;
		if (!GetIsOnScreen()) {
			FlagToDestroyWhenNextProcessed();
			dontShoot = true;
		} else {
			if (((CTimer::GetFrameCounter() + m_randomSeed) & 0x1F) == 17) {
				CEntity *foundBuilding = NULL;
				CColPoint foundCol;
				CWorld::ProcessLineOfSight(TheCamera.GetGameCamPosition(), GetPosition() + CVector(0.0f, 0.0f, 0.7f), foundCol, foundBuilding,
					true, false, false, false, false, false, false);
				// He's at least 15.0 far, in disabled zone, collided into somewhere (that's why m_bStopAndShootDisabledZone set),
				// and now has building on front of him. He's stupid, we don't need him.
				if (foundBuilding) {
					FlagToDestroyWhenNextProcessed();
					dontShoot = true;
				}
			}
		}
		if (!dontShoot) {
			bStopAndShoot = true;
			bKindaStayInSamePlace = true;
			bIsPointingGunAt = true;
			SetAttack(m_pedInObjective);
		}
	}

	}
	if (field_624 >= 2 && m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT) {
		CVector centre = GetPosition() + CVector(0.0f, 0.0f, 0.65f);
		if (CWorld::TestSphereAgainstWorld(centre, 0.35f, this, true, false, false, false, false, false)) {
			field_624 = 0;
			m_bStopAndShootDisabledZone = true;
			ClearPursuit();
			SetObjective(OBJECTIVE_NONE);
			SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
			field_61C = CTimer::GetTimeInMilliseconds() + 30000;
		} else {
			field_624 = 0;
			if (GetWeapon()->IsTypeMelee()) {
				for (int i = 3; i < 7; i++) {
					if (m_weapons[i].m_eWeaponType != WEAPONTYPE_UNARMED) {
						SetCurrentWeapon(i);
						break;
					}
				}
				SetMoveState(PEDMOVE_STILL);
				bStopAndShoot = true;
			}
		}
	} else if (CTimer::GetTimeStep() / 100.0f <= m_fDistanceTravelled)
		field_624 = 0;
}

void
CCopPed::CopAI()
{
	CWanted *wanted = &CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted;
	int wantedLevel = wanted->GetWantedLevel();
	CVector2D unused;	// not used, but it has a place in the original frame
	CPhysical *playerOrHisVeh;
	if (FindPlayerVehicle())
		playerOrHisVeh = FindPlayerVehicle();
	else
		playerOrHisVeh = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	if (wanted->m_bIgnoredByEveryone || wanted->m_bIgnoredByCops) {
		if (m_nPedState != PED_ARREST_PLAYER)
			ClearPursuit();
		return;
	}
	if (CCullZones::NoPolice() && m_bIsInPursuit && !m_bIsDisabledCop) {
		if (bHitSomethingLastFrame) {
			m_bZoneDisabled = true;
			m_bIsDisabledCop = true;
			bKindaStayInSamePlace = true;
			bIsRunning = false;
			bNotAllowedToDuck = false;
			bCrouchWhenShooting = false;
			SetIdle();
			ClearObjective();
			ClearPursuit();
			m_prevObjective = OBJECTIVE_NONE;
			m_nLastPedState = PED_NONE;
			SetAttackTimer(0);
			// Safe distance for disabled zone? Or to just make game easier?
			if (m_fDistanceToTarget > 15.0f)
				m_bStopAndShootDisabledZone = true;
		}
	} else if (m_bZoneDisabled && !CCullZones::NoPolice()) {
		m_bZoneDisabled = false;
		m_bIsDisabledCop = false;
		m_bStopAndShootDisabledZone = false;
		bKindaStayInSamePlace = false;
		bCrouchWhenShooting = false;
		bDuckAndCover = false;
		ClearPursuit();
	}
	if (wantedLevel > 0) {
		if (!m_bIsDisabledCop) {
			// Turn and shoot the player's vehicle, if possible
			if (!m_bIsInPursuit && !GetWeapon()->IsTypeMelee() && FindPlayerVehicle() && m_fDistanceToTarget < CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_fRange) {
				const CVector &moveSpeed = FindPlayerVehicle()->m_vecMoveSpeed;
				CVector2D vehSpeed(moveSpeed.x, moveSpeed.y);
				if (vehSpeed.Magnitude() > 0.1f) {
					CVector2D distToVeh;
					distToVeh = GetPosition() - FindPlayerVehicle()->GetPosition();
					distToVeh.Normalise();
					vehSpeed.Normalise();
					if (DotProduct2D(distToVeh, vehSpeed) > 0.8f) {
						SetLookFlag(playerOrHisVeh, true);
						SetMoveState(PEDMOVE_STILL);
						if (TurnBody()) {
							SetAttack(FindPlayerVehicle());
							SetShootTimer(CGeneral::GetRandomNumberInRange(500, 1000));
							SetAttackTimer(CGeneral::GetRandomNumberInRange(200, 300));
						}
					} else if (m_nPedState == PED_ATTACK)
						RestorePreviousState();
				}
			}
			if (!m_bIsInPursuit || wanted->m_CurrentCops > wanted->m_MaxCops) {
				CCopPed *copFarthestToTarget = NULL;
				int numCops = wanted->m_CurrentCops < wanted->m_MaxCops ? wanted->m_MaxCops : wanted->m_CurrentCops;
				float copFarthestToTargetDist = m_fDistanceToTarget;

				for (int i = 0; i < numCops; i++) {
					CCopPed *cop;
					cop = wanted->m_pCops[i];
					if (cop && cop->m_fDistanceToTarget > copFarthestToTargetDist) {
						copFarthestToTargetDist = cop->m_fDistanceToTarget;
						copFarthestToTarget = cop;
					}
				}

				if (!m_bIsInPursuit) {
					if (wanted->m_CurrentCops < wanted->m_MaxCops) {
						SetPursuit(true);
					} else {
						if (m_fDistanceToTarget <= 10.0f || copFarthestToTarget && m_fDistanceToTarget < copFarthestToTargetDist) {
							if (copFarthestToTarget && copFarthestToTargetDist > 10.0f)
								copFarthestToTarget->ClearPursuit();
							SetPursuit(true);
						}
					}
				} else {
					if (copFarthestToTarget && wanted->m_CurrentCops > wanted->m_MaxCops) {
						if (copFarthestToTarget == this && m_fDistanceToTarget > 10.0f) {
							ClearPursuit();
						} else if(copFarthestToTargetDist > 10.0f)
							copFarthestToTarget->ClearPursuit();
					}
				}
			} else
				SetPursuit(false);
			if (!m_bIsInPursuit)
				return;
			if (wantedLevel > 1 && GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED)
				SetCurrentWeapon(WEAPONTYPE_COLT45);
			else if (wantedLevel == 1 && GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED && !FindPlayerPed()->m_pCurrentPhysSurface) {
				// i.e. if player is on top of car, cop will still use colt45.
				if (GetWeaponSlot(WEAPONTYPE_NIGHTSTICK) >= 0)
					SetCurrentWeapon(WEAPONTYPE_NIGHTSTICK);
				else
					SetCurrentWeapon(WEAPONTYPE_UNARMED);
			}
			if (m_bBeatingSuspect && GetWeapon()->m_eWeaponType == WEAPONTYPE_NIGHTSTICK)
				Say(SOUND_PED_PULLOUTWEAPON);
			if (FindPlayerVehicle()) {
				if (m_bBeatingSuspect) {
					--wanted->m_CopsBeatingSuspect;
					m_bBeatingSuspect = false;
				}
				if (m_fDistanceToTarget * FindPlayerSpeed().Magnitude() > 4.0f)
					ClearPursuit();
			}
			return;
		}
		SetCurrentWeapon(WEAPONTYPE_COLT45);
		CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
		float weaponRange = weaponInfo->m_fRange;
		SetLookFlag(playerOrHisVeh, true);
		TurnBody();
		if (!bIsDucking || bCrouchWhenShooting && GetCrouchFireAnim(weaponInfo)) {
			if (m_attackTimer < CTimer::GetTimeInMilliseconds()) {
				if (m_fDistanceToTarget < weaponRange) {
					CVector gunPos = weaponInfo->m_vecFireOffset;
					RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(GetClump());
					int32 idx = RslTAnimIDGetIndex(tree, m_pFrames[PED_HANDR]->nodeID);
					RslMatrix *mat = &RslTAnimTreeGetMatrixArray(tree)[idx];
					RslV3TransformPoints(&gunPos, &gunPos, 1, mat);
					CColPoint foundCol;
					CEntity *foundEnt;
					if (!CWorld::ProcessLineOfSight(gunPos, playerOrHisVeh->GetPosition(), foundCol, foundEnt,
						false, true, false, false, true, false, false)
						|| foundEnt && foundEnt == playerOrHisVeh) {
						SetWeaponLockOnTarget(playerOrHisVeh);
						SetAttack(playerOrHisVeh);
						SetShootTimer(CGeneral::GetRandomNumberInRange(500, 1000));
					}
					SetAttackTimer(CGeneral::GetRandomNumberInRange(200, 300));
				}
				SetMoveState(PEDMOVE_STILL);
			} else {
				if (GetPedState() != PED_ATTACK && GetPedState() != PED_FIGHT && !m_bZoneDisabled) {
					CVector targetDist = playerOrHisVeh->GetPosition() - GetPosition();
					if (m_fDistanceToTarget > 30.0f) {
						if (bIsDucking)
							ClearDuck(false);
						// Target is coming onto us
						if (DotProduct(playerOrHisVeh->m_vecMoveSpeed, targetDist) > 0.0f) {
							m_bIsDisabledCop = false;
							bKindaStayInSamePlace = false;
							bDuckAndCover = false;
							SetPursuit(false);
							SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, FindPlayerPed());
						}
					} else if (m_fDistanceToTarget < 5.0f
						&& (!FindPlayerVehicle() || FindPlayerVehicle()->m_vecMoveSpeed.MagnitudeSqr() < sq(1.f/200.f))) {
						m_bIsDisabledCop = false;
						bKindaStayInSamePlace = false;
						bCrouchWhenShooting = false;
						bDuckAndCover = false;
					} else {
						float dotProd;
						if (m_nRoadblockVeh) {
							dotProd = (GetPosition().x - m_nRoadblockVeh->GetPosition().x) * (playerOrHisVeh->GetPosition().x - m_nRoadblockVeh->GetPosition().x)
								+ (GetPosition().y - m_nRoadblockVeh->GetPosition().y) * (playerOrHisVeh->GetPosition().y - m_nRoadblockVeh->GetPosition().y);
						} else
							dotProd = -1.0f;

						if (dotProd < 0.0f) {
							if (bIsDucking)
								ClearDuck(false);
							m_bIsDisabledCop = false;
							bKindaStayInSamePlace = false;
							bCrouchWhenShooting = false;
							bNotAllowedToDuck = false;
							bDuckAndCover = false;
							SetPursuit(false);
						} else {
							bIsPointingGunAt = true;
						}
					}
				}
			}
		}
	} else {
		if (m_bIsDisabledCop && !m_bZoneDisabled) {
			if (m_bIsInPursuit && m_nPedState != PED_AIM_GUN)
				ClearPursuit();

			m_bIsDisabledCop = false;
			bKindaStayInSamePlace = false;
			bCrouchWhenShooting = false;
			bNotAllowedToDuck = false;
			bDuckAndCover = false;
			if (bIsDucking)
				ClearDuck(false);
			if (m_pMyVehicle)
				SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
		} else if (m_nPedState != PED_AIM_GUN) {
			if (m_bIsInPursuit)
				ClearPursuit();

			if (IsPedInControl()) {
				// Entering the vehicle
				if (m_pMyVehicle && !bInVehicle) {
					if (m_pMyVehicle->IsLawEnforcementVehicle()) {
						if (m_pMyVehicle->pDriver) {
							if (m_pMyVehicle->pDriver->m_nPedType == PEDTYPE_COP) {
								if (m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER)
									SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, m_pMyVehicle);
							} else if (m_pMyVehicle->pDriver->IsPlayer()) {
								FindPlayerPed()->SetWantedLevelNoDrop(1);
							}
						} else if (m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
							SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
						}
					} else {
						m_pMyVehicle = NULL;
						ClearObjective();
						SetWanderPath(CGeneral::GetRandomNumber() & 7);
					}
				} else if (GetObjective() != OBJECTIVE_KILL_CHAR_ON_FOOT && GetObjective() != OBJECTIVE_HASSLE_CHAR && CharCreatedBy == RANDOM_CHAR) {
					for (int i = 0; i < m_numNearPeds; i++) {
						if (m_nearPeds[i]->CharCreatedBy == RANDOM_CHAR) {
							if ((m_nearPeds[i]->m_nPedType == PEDTYPE_CRIMINAL || m_nearPeds[i]->IsGangMember())
								&& m_nearPeds[i]->IsPedInControl()) {

								bool anotherCopChasesHim = false;
								if (m_nearPeds[i]->m_nPedState == PED_FLEE_ENTITY) {
									if (m_nearPeds[i]->m_fleeFrom && m_nearPeds[i]->m_fleeFrom->IsPed() &&
										((CPed*)m_nearPeds[i]->m_fleeFrom)->m_nPedType == PEDTYPE_COP) {
										anotherCopChasesHim = true;
									}
								}
								if (!anotherCopChasesHim) {
									SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, m_nearPeds[i]);
									m_nearPeds[i]->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, this);
									m_nearPeds[i]->bBeingChasedByPolice = true;
									return;
								}
							} else {
								if (m_nearPeds[i]->m_nPedType != PEDTYPE_COP && !m_nearPeds[i]->IsPlayer()
									&& m_nearPeds[i]->IsPedInControl() && m_nHassleTimer < CTimer::GetTimeInMilliseconds()) {

									CPed *nearPed = m_nearPeds[i];
									if (nearPed->m_objective == OBJECTIVE_NONE && nearPed->m_nPedState == PED_WANDER_PATH
										&& !nearPed->m_pLookTarget && nearPed->m_lookTimer < CTimer::GetTimeInMilliseconds()) {
										CVector distToPed = GetPosition() - nearPed->GetPosition();
										if (distToPed.MagnitudeSqr() < sq(5.0f)) {
											if (CWorld::GetIsLineOfSightClear(GetPosition(), nearPed->GetPosition(),
												true, false, false, false, false, false, false)) {
												Say(SOUND_PED_COP_ASK_FOR_ID);
												SetObjective(OBJECTIVE_HASSLE_CHAR, nearPed);
												nearPed->SetObjective(OBJECTIVE_WAIT_ON_FOOT_FOR_COP, this);
												m_nHassleTimer = CTimer::GetTimeInMilliseconds() + 100000;
												return;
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
}

void
CCopPed::ScanForCrimes()
{
	CVector unused;	// 16 bytes at sp0 that nothing uses

	// Look for car alarms
	if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_CAR && FindPlayerVehicle()->IsAlarmOn()) {
		CVector dist;
		dist = FindPlayerVehicle()->GetPosition() - GetPosition();
		if (dist.MagnitudeSqr() < sq(20.0f))
			CWorld::Players[CWorld::PlayerInFocus].m_pPed->SetWantedLevelNoDrop(1);
	}

	// Look for stolen cop cars
	if (!m_bIsInPursuit && (m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) &&
		FindPlayerPed()->m_Wanted.GetWantedLevel() == 0) {
		if (FindPlayerPed()->m_pMyVehicle && FindPlayerPed()->m_pMyVehicle->bIsLawEnforcer)
			CWorld::Players[CWorld::PlayerInFocus].m_pPed->SetWantedLevelNoDrop(1);
	}
}

void
CCopPed::SetPursuit(bool ignoreCopLimit)
{
	if (CTimer::GetTimeInMilliseconds() < field_61C)
		return;
	CWanted *wanted = &CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted;
	if (m_bIsInPursuit || !IsPedInControl())
		return;
	if (wanted->m_CurrentCops < wanted->m_MaxCops || ignoreCopLimit) {
		for (int i = 0; i < wanted->m_MaxCops; ++i) {
			if (!wanted->m_pCops[i]) {
				m_bIsInPursuit = true;
				++wanted->m_CurrentCops;
				wanted->m_pCops[i] = this;
				break;
			}
		}
		if (m_bIsInPursuit) {
			ClearObjective();
			m_prevObjective = OBJECTIVE_NONE;
			SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, CWorld::Players[CWorld::PlayerInFocus].m_pPed);
			SetObjectiveTimer(0);
			bNotAllowedToDuck = true;
			bIsRunning = true;
			m_bStopAndShootDisabledZone = false;
		}
	}
}

void
CCopPed::ClearPursuit()
{
	CPlayerPed *player = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	if (!player)
		return;

	CWanted *wanted = &player->m_Wanted;
	uint8 ourCopId = 0;
	uint8 biggestCopId = 0;
	bool foundMyself = false;
	uint8 numCops = Max(wanted->m_MaxCops, wanted->m_CurrentCops);
	if (m_bIsInPursuit != true)
		return;

	m_bIsInPursuit = false;
	for (int i = 0; i < numCops; ++i) {
		if (!foundMyself && wanted->m_pCops[i] == this) {
			wanted->m_pCops[i] = nil;
			--wanted->m_CurrentCops;
			ourCopId = i;
			biggestCopId = i;
			foundMyself = true;
		} else if (wanted->m_pCops[i])
			biggestCopId = i;
	}
	if (foundMyself && biggestCopId > ourCopId) {
		wanted->m_pCops[ourCopId] = wanted->m_pCops[biggestCopId];
		wanted->m_pCops[biggestCopId] = nil;
	}
	m_objective = OBJECTIVE_NONE;
	m_prevObjective = OBJECTIVE_NONE;
	m_nLastPedState = PED_NONE;
	bIsRunning = false;
	bNotAllowedToDuck = false;
	bKindaStayInSamePlace = false;
	m_bStopAndShootDisabledZone = false;
	m_bDragsPlayerFromCar = false;
	m_bZoneDisabled = false;
	ClearObjective();
	if (IsPedInControl()) {
		CVector dist;
		if (m_pMyVehicle && wanted->GetWantedLevel() == 0) {
			SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, m_pMyVehicle);
			return;
		}
		if (m_pMyVehicle) {
			float dx = m_pMyVehicle->GetPosition().x - GetPosition().x;
			float dy = m_pMyVehicle->GetPosition().y - GetPosition().y;
			float dz = m_pMyVehicle->GetPosition().z - GetPosition().z;
			dist.x = dx;
			dist.y = dy;
			dist.z = dz;
			if (dist.MagnitudeSqr() < sq(5.0f)) {
				m_nLastPedState = PED_IDLE;
				SetSeek((CEntity*)m_pMyVehicle, 2.5f);
				return;
			}
		}
		m_nLastPedState = PED_WANDER_PATH;
		CPlayerPed *playerPed = FindPlayerPed();
		SetFindPathAndFlee(CVector2D(playerPed->GetPosition().x, playerPed->GetPosition().y), 10000, true);
	}
}

void
CCopPed::SetArrestPlayer(CPed *player)
{
	if (!IsPedInControl() || !player)
		return;

	player->Say(SOUND_PED_PLAYER_REACTTOCOP);
	Say(SOUND_PED_ARREST_COP);
	if (player->GetPedState() == PED_ENTER_CAR || player->GetPedState() == PED_CARJACK) {
		if (m_nPedStateTimer < CTimer::GetTimeInMilliseconds())
			return;

		// why?
		player->bGonnaKillTheCarJacker = true;
		// Genius
		FindPlayerPed()->m_bCanBeDamaged = false;
		((CPlayerPed*)player)->m_pArrestingCop = this;
		this->RegisterReference((CEntity**) &((CPlayerPed*)player)->m_pArrestingCop);
	} else if (player->GetPedState() != PED_DIE && player->GetPedState() != PED_DEAD && player->GetPedState() != PED_ARRESTED) {
		player->m_nLastPedState = player->m_nPedState;
		player->SetPedState(PED_ARRESTED);
		FindPlayerPed()->m_bCanBeDamaged = false;
		((CPlayerPed*)player)->m_pArrestingCop = this;
		this->RegisterReference((CEntity**) &((CPlayerPed*)player)->m_pArrestingCop);
	}

	SetPedState(PED_ARREST_PLAYER);
	SetObjective(OBJECTIVE_NONE);
	m_prevObjective = OBJECTIVE_NONE;
	bIsPointingGunAt = false;
	m_pSeekTarget = player;
	m_pSeekTarget->RegisterReference((CEntity**) &m_pSeekTarget);
	SetCurrentWeapon(WEAPONTYPE_COLT45);
	if (player->bInVehicle && player->m_pMyVehicle) {
		player->m_pMyVehicle->m_nNumGettingIn = 0;
		player->m_pMyVehicle->m_nGettingInFlags = 0;
		player->m_pMyVehicle->SetHandbrake(true);
		player->m_pMyVehicle->SetStatus(STATUS_PLAYER_DISABLED);
	}
	if (GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED)
		SetCurrentWeapon(WEAPONTYPE_COLT45);
}

void
CCopPed::ArrestPlayer()
{
	m_pVehicleAnim = nil;
	CPed *suspect = (CPed *)m_pSeekTarget;
	if (!suspect) {
		ClearPursuit();
		return;
	}
	if (suspect->CanSetPedState())
		suspect->SetPedState(PED_ARRESTED);

	if (suspect->bInVehicle && m_pMyVehicle && suspect->m_pMyVehicle == m_pMyVehicle)
		LineUpPedWithCar(LINE_UP_TO_CAR_2);

	if (!(suspect && (suspect->GetPedState() == PED_ARRESTED || suspect->GetPedState() == PED_DIE || suspect->GetPedState() == PED_DEAD ||
		suspect->GetPedState() == PED_ENTER_CAR || suspect->GetPedState() == PED_CARJACK))) {
		ClearPursuit();
		return;
	}
	CAnimBlendAssociation *arrestAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_ARREST);
	if (!arrestAssoc || arrestAssoc->blendDelta < 0.0f)
		CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_ARREST, 4.0f);

	CVector suspMidPos;
	((CPed *)m_pSeekTarget)->m_pedIK.GetComponentPosition(suspMidPos, PED_MID);
	m_fRotationDest = atan2f(GetPosition().x - suspMidPos.x, suspMidPos.y - GetPosition().y);
	m_fRotationCur = m_fRotationDest;
	SetOrientation(0.0f, 0.0f, m_fRotationCur);
}

void
CCopPed::ProcessHeliSwat()
{
	CVector bestPos = GetPosition();
	SetPedState(PED_ABSEIL);
	CPedPlacement::FindZCoorForPed(&bestPos, false);
	if (GetPosition().z - 2.0f < bestPos.z || !m_pRopeEntity) {
		SetUsesCollision(true);
		m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		SetPedState(PED_IDLE);
		m_nCopType = COP_SWAT;
		SetInTheAir();
		bKnockedUpIntoAir = true;
	} else {
		m_fAbseilPos += 0.003f * CTimer::GetTimeStep();
		m_vecMoveSpeed.z = -0.03f;
		m_vecTurnSpeed = CVector(0.0f, 0.0f, (m_randomSeed % 32) * 0.003f - 0.05f);
		ApplyTurnSpeed();
		GetMatrix().Reorthogonalise();
		CVector posOnRope;
		if (CRopes::FindCoorsAlongRope(m_nRopeID, m_fAbseilPos, &posOnRope) && m_fHealth > 0.0f) {
			SetPosition(posOnRope);
		} else {
			SetUsesCollision(true);
			m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			SetPedState(PED_IDLE);
			m_nCopType = COP_SWAT;
			SetInTheAir();
			bKnockedUpIntoAir = true;
		}
		Say(SOUND_PED_COP_HELIPILOTPHRASE);
	}
}

void
CCopPed::ProcessStingerCop()
{
	if (m_pStinger->bIsDeployed || (FindPlayerVehicle() && (FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_CAR || FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BIKE))) {
		if (m_pStinger->bIsDeployed) {
			m_pStinger->Process();
		} else if (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.GetWantedLevel() > 0) {
			CVector2D vehDist, dirVehGoing;
			vehDist = GetPosition() - FindPlayerVehicle()->GetPosition();
			CVehicle *playerVeh = FindPlayerVehicle();
			dirVehGoing = CVector2D(playerVeh->m_vecMoveSpeed.x, playerVeh->m_vecMoveSpeed.y);
			if (vehDist.MagnitudeSqr() < sq(30.0f) && dirVehGoing.MagnitudeSqr() > 0.0f) {
				vehDist.Normalise();
				dirVehGoing.Normalise();
				if (DotProduct2D(vehDist, dirVehGoing) > 0.8f) {
					int32 node = gpThePaths->FindNodeClosestToCoors(GetPosition(), PATH_CAR, 5.0f, true, true, true, false);
					if (node != -1 && m_pNextPathNode) {
						CVector2D nodePos;
						nodePos.x = m_pNextPathNode->x / 8.0f;
						nodePos.y = m_pNextPathNode->y / 8.0f;
						CVector toNode = GetPosition();
						toNode.z = 0.0f;
						toNode.x -= nodePos.x;
						toNode.y -= nodePos.y;
						if (toNode.Magnitude2D() > 1.0f) {
							CVector dir;
							float z = 0.0f;
							{
								CVector coors = gpThePaths->FindNodeCoorsForScript(node);
								dir.x = GetPosition().x - coors.x;
								dir.y = GetPosition().y - coors.y;
								dir.z = z;
							}
							CVector cross = CrossProduct(toNode, dir);
							if (cross.z < 0.0f) {
								float heading = -toNode.x;
								float y = toNode.y;
								if (heading == 0.0f && y == 0.0f)
									heading = 0.0f;
								else
									heading = atan2f(heading, y);
								float angle = heading + HALFPI;
								SetHeading(angle);
								m_fRotationDest = m_fRotationCur = angle;
								m_pStinger->Deploy(this);
							} else if (cross.z > 0.0f) {
								float heading = -toNode.x;
								float y = toNode.y;
								if (heading == 0.0f && y == 0.0f)
									heading = 0.0f;
								else
									heading = atan2f(heading, y);
								float angle = heading - HALFPI;
								SetHeading(angle);
								m_fRotationDest = m_fRotationCur = angle;
								m_pStinger->Deploy(this);
							}
						}
					}
				}
			}
		}
	} else {
		ClearPursuit();
	}
}
