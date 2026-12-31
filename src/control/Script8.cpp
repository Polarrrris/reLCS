// Commands of the scripts, see Script.cpp
#include "script.h"
#include "scriptcommands.h"
#include "world.h"
#include "pools.h"
#include "timer.h"
#include "zones.h"
#include "camera.h"
#include "timecycle.h"
#include "weather.h"
#include "streaming.h"
#include "hud.h"
#include "text.h"
#include "heap.h"
#include "coronas.h"
#include "dmaudio.h"
#include "specialfx.h"
#include "population.h"
#include "carctrl.h"
#include "roadblocks.h"
#include "colstore.h"
#include "filemgr.h"
#include "routenode.h"
#include "onscreentimer.h"
#include "messages.h"
#include "genericgamestorage.h"
#include "pickups.h"
#include "garages.h"
#include "darkel.h"
#include "pointlights.h"
#include "modelindices.h"
#include "handling.h"
#include "pedtype.h"
#include "gamelogic.h"
#include "playerinfo.h"
#include "fire.h"
#include "phones.h"
#include "pathfind.h"
#include "wanted.h"
#include "vehicle.h"
#include "object.h"
#include "weapon.h"
#include "radar.h"
#include "stats.h"
#include "particle.h"
#include "game.h"
#include "cranes.h"
#include "general.h"
#include "3dmarkers.h"
#include "rubbish.h"
#include "particleobject.h"
#include "statlines.h"
#include "remote.h"
#include "credits.h"
#include "damagemanager.h"
#include "usertracks.h"
#include "explosion.h"
#include "render.h"
#include "bulletinfo.h"
#include "pedattractor.h"
#include "gangs.h"
#include "visibility.h"
#include "waterlevel.h"
class cNavArrow {
public:
	static void SetTarget(float x, float y, float z);
	static void ClearTarget();
};
extern uint8 gbDebugMenuOn PC_NAME("_ZN12CMenuManager14m_bDebugMenuOnE"),
	unk_3D8BA4 PC_NAME("gbMenuActive"); // set by SET_DEBUG_MENU_ACTIVE only

#define PICKUP_PLACEMENT_OFFSET 0.5f
#define PED_FIND_Z_OFFSET 5.0f
#define GAME_SPEED_TO_METERS_PER_SECOND 50.0f

#define METERS_PER_SECOND_TO_GAME_SPEED 0.02f

//@@1400
int8
CRunningScript::ProcessCommands1400To1499(int32 command)
{
	CVector pos;
	char key[KEY_LENGTH_IN_SCRIPT];
	CPlayerInfo *pPlayerInfo;
	int32 bResult, handle;
	float playerZ, supX, infY, supY, infX, x, y, z;
	CPed *pPed;
	CVehicle *pVehicle;
	CObject *pObject;
	switch (command) {
	case COMMAND_REGISTER_VIGILANTE_LEVEL:
		CollectParameters(&m_nIp, 1);
		CStats::RegisterLevelVigilanteMission(ScriptParams[0]);
		return 0;
	case COMMAND_DEBUG_PRINT_WITH_1_FLOAT:
	case COMMAND_DEBUG_PRINT_WITH_2_FLOATS:
	case COMMAND_DEBUG_PRINT_WITH_3_FLOATS:
	case COMMAND_1476:
	case COMMAND_1489:
	case COMMAND_1490: return 0;
	case COMMAND_CLEAR_ALL_CHAR_ANIMS: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed && pPed->m_nPedState != PED_DRIVING && pPed->m_nPedState != PED_AIM_GUN) {
			pPed->m_pVehicleAnim = nil;
			pPed->RestartNonPartialAnims();
			RslAnimBlendElementGroupRemoveAllAssociations(pPed->GetClump());
			pPed->SetPedState(PED_IDLE);
			pPed->SetMoveState(PEDMOVE_STILL);
			pPed->SetLastPedState(PED_NONE);
			pPed->ClearAimFlag();
			pPed->ClearLookFlag();
			pPed->bIsPointingGunAt = false;
			if (pPed->IsPlayer())
				((CPlayerPed *)pPed)->m_fMoveSpeed = 0.0f;
			else
				pPed->m_nStoredMoveState = PEDMOVE_STILL;
			CAnimManager::AddAnimation(pPed->GetClump(), pPed->m_animGroup, ANIM_STD_IDLE);
			pPed->bIsPedDieAnimPlaying = false;
		}
		return 0;
	}
	case COMMAND_SET_MAXIMUM_NUMBER_OF_CARS_IN_GARAGE:
		CollectParameters(&m_nIp, 2);
		CGarages::aGarages[ScriptParams[0]].m_nMaxStoredCars = ScriptParams[1];
		return 0;
	case COMMAND_WANTED_STARS_ARE_FLASHING: {
		pPlayerInfo = &CWorld::Players[CWorld::PlayerInFocus];
		UpdateCompareFlag(
			pPlayerInfo->m_pPed->m_Wanted.m_nMinWantedLevel - pPlayerInfo->m_pPed->m_Wanted.m_nWantedLevel > 0);
		return 0;
	}
	case COMMAND_SET_ALLOW_HURRICANES:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CStats::NoMoreHurricanes = 0;
		else
			CStats::NoMoreHurricanes = 1;
		return 0;
	case COMMAND_PLAY_ANNOUNCEMENT: {
		CollectParameters(&m_nIp, 1);
		DMAudio.PlayRadioAnnouncement(ScriptParams[0] + 25);
		return 0;
	}
	case COMMAND_SET_PLAYER_IS_IN_STADIUM: {
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CTheScripts::bPlayerIsInTheStadium = true;
		else
			CTheScripts::bPlayerIsInTheStadium = false;
		return 0;
	}
	case COMMAND_GET_BUS_FARES_COLLECTED_BY_PLAYER: {
		CollectParameters(&m_nIp, 1);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		ScriptParams[0] = pPlayerInfo->m_pPed->m_nLastBusFareCollected;
		pPlayerInfo->m_pPed->m_nLastBusFareCollected = 0;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_BUY_ICE_CREAM: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		ScriptParams[0] = 0;
		if (pPed->m_objective == OBJECTIVE_NONE && !pPed->bHasAlreadyUsedAttractor) {
			C2dEffect *pEffect = (C2dEffect *)GetPedAttractorManager()->GetEffectForIceCreamVan(
				pVehicle, pPed->GetPosition()); // has to be casted, because inner methods are const
			if (pEffect) {
				CVector pos;
				CPedAttractorManager::ComputeEffectPos(pEffect, pVehicle->GetMatrix(), pos);
				if ((pPed->GetPosition() - pos).MagnitudeSqr() < SQR(20.0f)) {
					if (GetPedAttractorManager()->HasEmptySlot(pEffect) &&
						GetPedAttractorManager()->IsApproachable(pEffect, pVehicle->GetMatrix(), 0, pPed)) {
						if (GetPedAttractorManager()->RegisterPedWithAttractor(pPed, pEffect, pVehicle->GetMatrix()))
							ScriptParams[0] = 1;
					}
				}
			}
		}
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_DISPLAY_RADAR:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0) {
			CHud::bScriptDontDisplayRadar = false;
			CHud::unk_3da048 = 0;
		} else {
			CHud::bScriptDontDisplayRadar = true;
			CHud::unk_3da048 = 1;
		}
		return 0;
	case COMMAND_REGISTER_BEST_POSITION:
		CollectParameters(&m_nIp, 2);
		CStats::RegisterBestPosition(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_IS_PLAYER_IN_INFO_ZONE: {
		CollectParameters(&m_nIp, 1);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		READ_TEXT_LABEL(key);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		uint64 name = 0;
		strcpy((char *)&name, key);
		pos = pPlayerInfo->GetPos();
		CZone *infoZone = gpTheZones->FindInformationZoneForPosition(&pos);
		bool flag = true;
		if (*(uint64 *)infoZone->name != name)
			flag = false;
		UpdateCompareFlag(flag);
		return 0;
	}
	case COMMAND_CLEAR_CHAR_ICE_CREAM_PURCHASE: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed->m_attractor)
			GetPedAttractorManager()->DeRegisterPed(pPed, pPed->m_attractor);
		return 0;
	}
	case COMMAND_IS_IN_CAR_FIRE_BUTTON_PRESSED: UpdateCompareFlag(CPad::GetPad(0)->GetCarGunFired()); return 0;
	case COMMAND_HAS_CHAR_ATTEMPTED_ATTRACTOR: {
		CollectParameters(&m_nIp, 1);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		bool flag = true;
		if (!pPed->bHasAlreadyUsedAttractor)
			flag = false;
		UpdateCompareFlag(flag);
		return 0;
	}
	case COMMAND_SET_LOAD_COLLISION_FOR_CAR_FLAG: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1]) {
			pVehicle->bDontLoadCollision = false;
			if (m_bIsMissionScript) {
				CWorld::Remove(pVehicle);
				pVehicle->bIsStaticWaitingForCollision = true;
				CWorld::Add(pVehicle);
			}
		} else {
			pVehicle->bDontLoadCollision = true;
			if (pVehicle->bIsStaticWaitingForCollision != 0) {
				pVehicle->bIsStaticWaitingForCollision = false;
				if (!pVehicle->GetIsStatic())
					pVehicle->AddToMovingList();
			}
		}
		return 0;
	}
	case COMMAND_SET_LOAD_COLLISION_FOR_CHAR_FLAG: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1]) {
			pPed->bDontLoadCollision = false;
			if (m_bIsMissionScript) {
				CWorld::Remove(pPed);
				pPed->bIsStaticWaitingForCollision = true;
				CWorld::Add(pPed);
			}
		} else {
			pPed->bDontLoadCollision = true;
			if (pPed->bIsStaticWaitingForCollision != 0) {
				pPed->bIsStaticWaitingForCollision = false;
				if (!pPed->GetIsStatic())
					pPed->AddToMovingList();
			}
		}
		return 0;
	}
	case COMMAND_ADD_BIG_GUN_FLASH: {
		CollectParameters(&m_nIp, 6);
		infX = GET_FLOAT_PARAM(0);
		infY = GET_FLOAT_PARAM(1);
		float z = GET_FLOAT_PARAM(2);
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		CWeapon::AddGunFlashBigGuns(CVector(infX, infY, z), CVector(supX, supY, GET_FLOAT_PARAM(5)));
		return 0;
	}
	case COMMAND_HAS_CHAR_BOUGHT_ICE_CREAM: {
		CollectParameters(&m_nIp, 1);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		bool flag = true;
		if (!pPed->bBoughtIceCream)
			flag = false;
		UpdateCompareFlag(flag);
		return 0;
	}
	case COMMAND_GET_PROGRESS_PERCENTAGE:
		SET_FLOAT_PARAM(0, floorf(CStats::GetPercentageProgress()));
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_SET_SHORTCUT_PICKUP_POINT: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		CGameLogic::AddShortCutPointAfterDeath(CVector(x, y, z), GET_FLOAT_PARAM(3));
		return 0;
	}
	case COMMAND_SET_SHORTCUT_DROPOFF_POINT_FOR_MISSION: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		CGameLogic::AddShortCutDropOffPointForMission(CVector(x, y, z), GET_FLOAT_PARAM(3));
		return 0;
	}
	case COMMAND_GET_RANDOM_ICE_CREAM_CUSTOMER_IN_AREA: {
		CollectParameters(&m_nIp, 7);
		infX = GET_FLOAT_PARAM(0);
		infY = GET_FLOAT_PARAM(1);
		supX = GET_FLOAT_PARAM(2);
		supY = GET_FLOAT_PARAM(3);
		int32 i = CPools::GetPedPool()->GetSize();
		playerZ = FindPlayerCoors().z;
		handle = -1;
		while (i-- && handle == -1) {
			pPed = CPools::GetPedPool()->GetSlot(i);
			if (pPed && CPools::GetPedPool()->GetIndex(pPed) != CTheScripts::LastRandomPedId &&
				pPed->CharCreatedBy == RANDOM_CHAR && pPed->IsPedInControl() && pPed->bRemoveFromWorld == 0 &&
				!pPed->bFadeOut && pPed->m_nWaitState == WAITSTATE_FALSE && !pPed->bHasAlreadyUsedAttractor &&
				!pPed->m_attractor &&
				ThisIsAValidRandomPed(pPed->m_nPedType, ScriptParams[4], ScriptParams[5], ScriptParams[6]) &&
				!pPed->bIsLeader && !pPed->m_leader && pPed->IsWithinArea(infX, infY, supX, supY) &&
				playerZ - PED_FIND_Z_OFFSET <= pPed->GetPosition().z &&
				playerZ + PED_FIND_Z_OFFSET >= pPed->GetPosition().z) {
				handle = CPools::GetPedPool()->GetIndex(pPed);
				CTheScripts::LastRandomPedId = handle;
				pPed->CharCreatedBy = MISSION_CHAR;
				pPed->bRespondsToThreats = false;
				++CPopulation::ms_nTotalMissionPeds;
				if (m_bIsMissionScript)
					CTheScripts::MissionCleanUp.AddEntityToList(handle, CLEANUP_CHAR);
			}
		}
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_UNLOCK_ALL_CAR_DOORS_IN_AREA: {
		CollectParameters(&m_nIp, 4);
		int32 i = CPools::GetVehiclePool()->GetSize();
		infX = GET_FLOAT_PARAM(0);
		infY = GET_FLOAT_PARAM(1);
		supX = GET_FLOAT_PARAM(2);
		supY = GET_FLOAT_PARAM(3);
		while (i--) {
			pVehicle = CPools::GetVehiclePool()->GetSlot(i);
			if (!pVehicle)
				continue;
			if (pVehicle->IsWithinArea(infX, infY, supX, supY))
				pVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
		}
		return 0;
	}
	case COMMAND_SET_GANG_ATTACK_PLAYER_WITH_COPS:
		CollectParameters(&m_nIp, 2);
		CGangs::SetWillAttackPlayerWithCops((ePedType)((int)PEDTYPE_GANG1 + ScriptParams[0]), ScriptParams[1] != 0);
		return 0;
	case COMMAND_SET_CHAR_FRIGHTENED_IN_JACKED_CAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0) {
			pPed->bHeldHostageInCar = true;
			pPed->bUnk1A4_1 = true;
		} else {
			pPed->bHeldHostageInCar = false;
			pPed->bUnk1A4_1 = false;
		}
		return 0;
	}
	case COMMAND_SET_VEHICLE_TO_FADE_IN: {
		CollectParameters(&m_nIp, 2);
		CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)pVehicle->m_rslObject, ScriptParams[1]);
		return 0;
	}
	case COMMAND_REGISTER_ODDJOB_MISSION_PASSED:
		++CStats::MissionsPassed;
		CStats::CheckPointReachedSuccessfully();
		CTheScripts::LastMissionPassedTime = CTimer::GetTimeInMilliseconds();
		CGameLogic::RemoveShortCutDropOffPointForMission();
		return 0;
	case COMMAND_IS_PLAYER_IN_SHORTCUT_TAXI: {
		CollectParameters(&m_nIp, 1);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		bResult = pPlayerInfo->m_pPed->bInVehicle && pPlayerInfo->m_pPed->m_pMyVehicle &&
			pPlayerInfo->m_pPed->m_pMyVehicle == CGameLogic::pShortCutTaxi;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CHAR_DUCKING: {
		CollectParameters(&m_nIp, 1);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(RslAnimBlendElementGroupGetAssociation(pPed->GetClump(), ANIM_STD_DUCK_DOWN) != nil);
		return 0;
	}
	case COMMAND_CREATE_DUST_EFFECT_FOR_CUTSCENE_HELI: {
		CollectParameters(&m_nIp, 3);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		float radius = GET_FLOAT_PARAM(1);
		pos = pObject->GetPosition();
		bool found = false;
		float waterLevel = -1000.0f;
		float ground = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &found);
		if (!CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &waterLevel, false))
			waterLevel = 0.0f;
		if (waterLevel > ground)
			ground = waterLevel;
		if (ScriptParams[2] > 8)
			ScriptParams[2] = 8;
		CVehicle::HeliDustGenerate(
			pObject, radius + (pObject->GetPosition().z - ground - 1.0f - radius) * 0.3f, ground, ScriptParams[2]);
		return 0;
	}
	case COMMAND_REGISTER_FIRE_LEVEL:
		CollectParameters(&m_nIp, 1);
		CStats::RegisterLevelFireMission(ScriptParams[0]);
		return 0;
	case COMMAND_IS_AUSTRALIAN_GAME:
		bResult = false;
		UpdateCompareFlag(bResult); // should we make some check?
		return 0;
	case COMMAND_DISARM_CAR_BOMB: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle->IsCar() && ((CAutomobile *)pVehicle)->m_bombType != CARBOMB_NONE) {
			((CAutomobile *)pVehicle)->m_bombType = CARBOMB_NONE;
			((CAutomobile *)pVehicle)->m_pBombRigger = nil;
		}
		return 0;
	}
	case COMMAND_IS_JAPANESE_GAME:
		bResult = false;
		UpdateCompareFlag(bResult);
		return 0;
	case COMMAND_1442: CollectParameters(&m_nIp, 4); return 0;
	case COMMAND_GET_DISTANCE_2D: {
		CollectParameters(&m_nIp, 4);
		CVector2D from(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1));
		CVector2D to(GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3));
		SET_FLOAT_PARAM(0, (from - to).Magnitude());
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_DISTANCE_3D: {
		CollectParameters(&m_nIp, 6);
		CVector from = GET_VECTOR_PARAM(0);
		CVector to = GET_VECTOR_PARAM(3);
		SET_FLOAT_PARAM(0, (from - to).Magnitude());
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_DOT_PRODUCT_2D: {
		CollectParameters(&m_nIp, 4);
		SET_FLOAT_PARAM(0,
			DotProduct2D(
				CVector2D(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1)), CVector2D(GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3))));
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_DOT_PRODUCT_3D: {
		CollectParameters(&m_nIp, 6);
		SET_FLOAT_PARAM(0, DotProduct(GET_VECTOR_PARAM(0), GET_VECTOR_PARAM(3)));
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_PAD_ACTION: {
		CollectParameters(&m_nIp, 1);
		switch (ScriptParams[0]) {
		case 0: ScriptParams[0] = CPad::GetPad(0)->GetOddJobTrigger(); break;
		case 1: ScriptParams[0] = CPad::GetPad(0)->GetBrake(); break;
		case 2: ScriptParams[0] = CPad::GetPad(0)->GetSteeringLeftRight(); break;
		case 3: ScriptParams[0] = CPad::GetPad(0)->GetSteeringUpDown(); break;
		case 4: ScriptParams[0] = CPad::GetPad(0)->GetCarGunLeftRight(false); break;
		case 5: ScriptParams[0] = CPad::GetPad(0)->GetCarGunUpDown(); break;
		case 6: ScriptParams[0] = CPad::GetPad(0)->GetPedWalkLeftRight(); break;
		case 7: ScriptParams[0] = CPad::GetPad(0)->GetPedWalkUpDown(); break;
		case 8: ScriptParams[0] = CPad::GetPad(0)->GetLookLeft(); break;
		case 9: ScriptParams[0] = CPad::GetPad(0)->GetLookRight(); break;
		case 10: ScriptParams[0] = CPad::GetPad(0)->GetLookBehindForCar(); break;
		case 11: ScriptParams[0] = CPad::GetPad(0)->GetLookBehindForPed(); break;
		case 12: ScriptParams[0] = CPad::GetPad(0)->GetHorn(); break;
		case 13: ScriptParams[0] = CPad::GetPad(0)->HornJustDown(); break;
		case 14: ScriptParams[0] = CPad::GetPad(0)->GetCarGunFired(); break;
		case 15: ScriptParams[0] = CPad::GetPad(0)->CarGunJustDown(); break;
		case 16: ScriptParams[0] = CPad::GetPad(0)->GetHandBrake(); break;
		case 17: ScriptParams[0] = CPad::GetPad(0)->GetBrake(); break;
		case 18: ScriptParams[0] = CPad::GetPad(0)->GetExitVehicle(); break;
		case 19: ScriptParams[0] = CPad::GetPad(0)->ExitVehicleJustDown(); break;
		case 20: ScriptParams[0] = CPad::GetPad(0)->GetWeapon(); break;
		case 21: ScriptParams[0] = CPad::GetPad(0)->WeaponJustDown(); break;
		case 22: ScriptParams[0] = CPad::GetPad(0)->GetAccelerate(); break;
		case 23: ScriptParams[0] = CPad::GetPad(0)->CycleCameraModeUpJustDown(); break;
		case 24: ScriptParams[0] = CPad::GetPad(0)->CycleWeaponLeftJustDown(); break;
		case 25: ScriptParams[0] = CPad::GetPad(0)->CycleWeaponRightJustDown(); break;
		case 26: ScriptParams[0] = CPad::GetPad(0)->GetTarget(); break;
		case 27: ScriptParams[0] = CPad::GetPad(0)->TargetJustDown(); break;
		case 28: ScriptParams[0] = CPad::GetPad(0)->JumpJustDown(); break;
		case 29: ScriptParams[0] = CPad::GetPad(0)->GetSprint(); break;
		case 30: ScriptParams[0] = CPad::GetPad(0)->ShiftTargetLeftJustDown(); break;
		case 31: ScriptParams[0] = CPad::GetPad(0)->ForceCameraBehindPlayer(); break;
		case 32: ScriptParams[0] = CPad::GetPad(0)->SniperZoomIn(); break;
		case 33: ScriptParams[0] = CPad::GetPad(0)->SniperZoomOut(); break;
		case 34: ScriptParams[0] = CPad::GetPad(0)->SniperModeLookLeftRight(); break;
		case 35: ScriptParams[0] = CPad::GetPad(0)->SniperModeLookUpDown(); break;
		case 36: ScriptParams[0] = CPad::GetPad(0)->LookAroundLeftRight(); break;
		case 37: ScriptParams[0] = CPad::GetPad(0)->LookAroundUpDown(); break;
		case 38: ScriptParams[0] = CPad::GetPad(0)->GuiSelect(); break;
		case 39: ScriptParams[0] = CPad::GetPad(0)->GuiBack(); break;
		case 40: ScriptParams[0] = CPad::GetPad(0)->GuiUp(); break;
		case 41: ScriptParams[0] = CPad::GetPad(0)->GetSkipCutscene(); break;
		case 42: ScriptParams[0] = CPad::GetPad(0)->GetCross(); break;
		case 43: ScriptParams[0] = CPad::GetPad(0)->GetTriangle(); break;
		case 44:
			ScriptParams[0] = CPad::GetPad(0)->GetCrossJustDown();
			if (ScriptParams[0])
				TheCamera.m_bIgnoreFadingStuffForMusic = false;
			break;
		}
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_NAV_ARROW_TARGET:
		CollectParameters(&m_nIp, 3);
		cNavArrow::SetTarget(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
		return 0;
	case COMMAND_CLEAR_NAV_ARROW_TARGET: cNavArrow::ClearTarget(); return 0;
	case COMMAND_CALL_FUNCTION:
	case COMMAND_CALL_FUNCTION_NOT: {
		// the upper byte of the return address: number of bytes of the variables that receive the results, bit 23:
		// function, bit 22: the condition result is inverted on return (ReturnFromGosubOrFunction)
		if (command == COMMAND_CALL_FUNCTION)
			m_anStack[m_nStackPointer++] = m_nIp | 0x800000;
		else
			m_anStack[m_nStackPointer++] = m_nIp | 0xC00000;
		int32 numParams = (int8)CTheScripts::ScriptSpace[m_nIp];
		m_nIp += 2;
		int32 numLocals = (int8)CTheScripts::ScriptSpace[m_nIp++];
		uint32 start = m_nIp;
		CollectParameters(&m_nIp, 1);
		if (numParams)
			CollectParameters(&m_nIp, numParams, &m_anLocalVariables[m_nLocalsPointer + numLocals]);
		m_nLocalsPointer += numLocals;
		m_anStack[m_nStackPointer - 1] |= (m_nIp - start) << 24;
		if (ScriptParams[0] < 0)
			m_nIp = CTheScripts::MainScriptSize - ScriptParams[0];
		else
			m_nIp = ScriptParams[0];
		return 0;
	}
	case COMMAND_IS_CAR_A_CAR: {
		CollectParameters(&m_nIp, 1);
		CVehicle *pVeh = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		bResult = (uint32)pVeh->GetModelIndex() >= MI_SPIDER && (uint32)pVeh->GetModelIndex() <= MI_FORELLI;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CAR_A_BIKE: {
		CollectParameters(&m_nIp, 1);
		CVehicle *pVeh = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		bResult = (uint32)pVeh->GetModelIndex() >= MI_ANGEL && (uint32)pVeh->GetModelIndex() <= MI_SANCHEZ;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CAR_A_PLANE: {
		CollectParameters(&m_nIp, 1);
		CVehicle *pVeh = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		bResult = (uint32)pVeh->GetModelIndex() >= MI_AIRTRAIN && (uint32)pVeh->GetModelIndex() <= MI_DEADDODO;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CAR_A_HELI: {
		CollectParameters(&m_nIp, 1);
		CVehicle *pVeh = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		bResult = (uint32)pVeh->GetModelIndex() >= MI_ESCAPE && (uint32)pVeh->GetModelIndex() <= MI_CHOPPER;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_RETURN_IF_TRUE:
		if (m_bCondResult)
			ReturnFromGosubOrFunction();
		return 0;
	case COMMAND_RETURN_FALSE_IF_TRUE:
		if (m_bCondResult) {
			bResult = false;
			UpdateCompareFlag(bResult);
			ReturnFromGosubOrFunction();
		}
		return 0;
	case COMMAND_SET_CHAR_ALLOWED_TO_SIT_IN_FRONT: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->bNotAllowedToSitInFront = ScriptParams[1] == 0;
		return 0;
	}
	case COMMAND_SET_RC_HELI_HEIGHT_LIMIT:
		CollectParameters(&m_nIp, 1);
		CVehicle::rcHeliHeightLimit = GET_FLOAT_PARAM(0);
		return 0;
	case COMMAND_ADD_SCRIPT_CORONA: {
		CollectParameters(&m_nIp, 9);
		tScriptCorona *pCorona = new tScriptCorona(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
		if (pCorona->z <= MAP_Z_LOW_LIMIT)
			pCorona->z = CWorld::FindGroundZForCoord(pCorona->x, pCorona->y);
		pCorona->size = GET_FLOAT_PARAM(3);
		pCorona->r = ScriptParams[6];
		pCorona->g = ScriptParams[7];
		pCorona->b = ScriptParams[8];
		pCorona->type = ScriptParams[4];
		pCorona->flare = ScriptParams[5];
		CTheScripts::mCoronas.Insert(pCorona);
		ScriptParams[0] = pCorona->id;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_REMOVE_SCRIPT_CORONA: {
		CollectParameters(&m_nIp, 1);
		for (cSList<tScriptCorona>::iterator it = CTheScripts::mCoronas.begin(); it != CTheScripts::mCoronas.end();
			++it) {
			tScriptCorona *pCorona = *it;
			if (pCorona->id == ScriptParams[0]) {
				CTheScripts::mCoronas.Remove(pCorona);
				delete pCorona;
				return 0;
			}
		}
		return 0;
	}
	case COMMAND_IS_BOAT_IN_WATER: {
		CollectParameters(&m_nIp, 1);
		CVehicle *pBoat = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		bool flag = true;
		if (!((CBoat *)pBoat)->bBoatInWater)
			flag = false;
		UpdateCompareFlag(flag);
		return 0;
	}
	case COMMAND_IS_CAR_BEING_CARJACKED: {
		CollectParameters(&m_nIp, 1);
		CVehicle *pCar = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		bool flag = true;
		if (!pCar->bIsBeingCarJacked)
			flag = false;
		UpdateCompareFlag(flag);
		return 0;
	}
	case COMMAND_SET_CHAR_ONLY_ALLOWED_TO_SIT_IN_FRONT: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->bOnlyAllowedToSitInFront = ScriptParams[1] != 0;
		return 0;
	}
	case COMMAND_PUSH_CAR_BY_CHAR: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		pVehicle->ApplyTurnForce(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(-0.8f, -1.2f) * pPed->m_fMass,
			pPed->GetPosition().x - pVehicle->GetPosition().x, pPed->GetPosition().y - pVehicle->GetPosition().y, 0.0f);
		DMAudio.PlayOneShot(pVehicle->m_audioEntityId, SOUND_CAR_JERK, 0.0f);
		return 0;
	}
	case COMMAND_GET_WEAPON_PICKUP_NEAR_COORDS: {
		int32 weapon = -1;
		CollectParameters(&m_nIp, 4);
		CVector distance, point;
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		point = CVector(x, y, z);
		float radius = GET_FLOAT_PARAM(3);
		bool found = false;
		for (uint32 i = 0; i < NUMPICKUPS && !found; i++) {
			if (CPickups::aPickUps[i].m_eType != PICKUP_NONE) {
				distance = CPickups::aPickUps[i].m_vecPos - point;
				CPickups::aPickUps[i].m_eModelIndex = 4; // so in the original
				if (distance.Magnitude() < radius && CPickups::aPickUps[i].m_pObject) {
					found = true;
					weapon = CPickups::WeaponForModel(CPickups::aPickUps[i].m_pObject->GetModelIndex());
				}
			}
		}
		ScriptParams[0] = weapon;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_IS_PLAYER_USING_1ST_PERSON_WEAPON:
		CollectParameters(&m_nIp, 1);
		bResult = TheCamera.Using1stPersonWeaponMode();
		UpdateCompareFlag(bResult);
		return 0;
	case COMMAND_SET_DEBUG_MENU_ACTIVE:
		CollectParameters(&m_nIp, 1);
		unk_3D8BA4 = gbDebugMenuOn = ScriptParams[0];
		return 0;
	case COMMAND_DISPLAY_HUD:
		CollectParameters(&m_nIp, 1);
		CHud::m_Wants_To_Draw_Hud = ScriptParams[0] != 0;
		return 0;
	case COMMAND_GET_RANDOM_CHAR_IN_AREA_ANY_TYPE: {
		CollectParameters(&m_nIp, 4);
		float infX = GET_FLOAT_PARAM(0);
		float infY = GET_FLOAT_PARAM(1);
		float supX = GET_FLOAT_PARAM(2);
		float supY = GET_FLOAT_PARAM(3);
		int32 i = CPools::GetPedPool()->GetSize();
		playerZ = FindPlayerCoors().z;
		handle = -1;
		while (i-- && handle == -1) {
			pPed = CPools::GetPedPool()->GetSlot(i);
			if (pPed && pPed->bRemoveFromWorld == 0 && !pPed->bFadeOut && pPed->m_nWaitState == WAITSTATE_FALSE &&
				pPed->IsWithinArea(infX, infY, supX, supY) && playerZ - PED_FIND_Z_OFFSET <= pPed->GetPosition().z &&
				playerZ + PED_FIND_Z_OFFSET >= pPed->GetPosition().z) {
				handle = CPools::GetPedPool()->GetIndex(pPed);
				CTheScripts::LastRandomPedId = handle;
				pPed->CharCreatedBy = MISSION_CHAR;
				pPed->bRespondsToThreats = false;
				++CPopulation::ms_nTotalMissionPeds;
				if (m_bIsMissionScript)
					CTheScripts::MissionCleanUp.AddEntityToList(handle, CLEANUP_CHAR);
			}
		}
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_RANDOM_CAR_IN_AREA_NO_SAVE: {
		CollectParameters(&m_nIp, 4);
		int handle = -1;
		int i = CPools::GetVehiclePool()->GetSize();
		while (i-- && handle == -1) {
			pVehicle = CPools::GetVehiclePool()->GetSlot(i);
			if (pVehicle &&
				pVehicle->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3)))
				handle = CPools::GetVehiclePool()->GetIndex(pVehicle);
		}
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_CAR_LAST_DAMAGE_VEHICLE: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle) {
			if (pVehicle->m_pLastDamageEntity) {
				ScriptParams[0] = CPools::GetVehiclePool()->GetIndex((CVehicle *)pVehicle->m_pLastDamageEntity);
				pVehicle->m_pLastDamageEntity = nil;
			} else
				ScriptParams[0] = -1;
		} else
			debug("STORE_CAR_COLLIDED_WITH_NO_SAVE - Car doesn't exist\n");
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	}
	return -1;
}
//@@end 1400

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int32 tScriptCorona::NextId; // 0x3D9C50
