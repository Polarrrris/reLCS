// Commands of the scripts, see Script.cpp
#include "script.h"
#include "math_vu.h"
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
#include "ped.h"
#include "modelinfo.h"
#include "clock.h"
#include "cranes.h"
#include "explosion.h"
#include "gangs.h"
#include "cargen.h"
#include "general.h"
#include "radar.h"
#include "restart.h"
#include "stats.h"
#include "waterlevel.h"
#include "playerinfo.h"
#include "fire.h"
#include "phones.h"
#include "pathfind.h"
#include "pickups.h"
#include "garages.h"
#include "darkel.h"
#include "pointlights.h"
#include "modelindices.h"
#include "handling.h"
#include "pedtype.h"
#include "gamelogic.h"
#include "worldstream.h"
void SetCutsceneName(const char *name);
void ClearCutsceneName(); // 29dea8, 29dee0, names ours: a render state is switched off during the cutscene "HOMSWET"

#define PICKUP_PLACEMENT_OFFSET 0.5f
#define GAME_SPEED_TO_METERS_PER_SECOND 50.0f
#define PED_FIND_Z_OFFSET 5.0f

//@@500
int8
CRunningScript::ProcessCommands500To599(int32 command)
{
	char name[12];
	CVector pos, sourcePos, targetPos, dir;
	char str[256];
	CPlayerInfo *pPlayer;
	CPed *pPed;
	CVehicle *pVehicle;
	uint16 *text;
	float x, y, z;
	float angle;
	int32 model;
	int32 i;
	bool bResult;
	switch (command) {
	case COMMAND_IS_CAR_UPSIDEDOWN: {
		bResult = false;
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pos = pVehicle->GetUp();
		if (pos.z <= -0.97f)
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_GET_PLAYER_CHAR: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPlayer->m_pPed);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_CANCEL_OVERRIDE_RESTART: CRestart::CancelOverrideRestart(); return 0;
	case COMMAND_SET_POLICE_IGNORE_PLAYER: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (ScriptParams[1]) {
			pPlayer->m_pPed->m_Wanted.m_bIgnoredByCops = true;
			CWorld::StopAllLawEnforcersInTheirTracks();
		} else {
			pPlayer->m_pPed->m_Wanted.m_bIgnoredByCops = false;
		}
		return 0;
	}
	case COMMAND_START_KILL_FRENZY: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 8);
		CDarkel::StartFrenzy((eWeaponType)ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], text,
			ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7] != 0, false);
		return 0;
	}
	case COMMAND_READ_KILL_FRENZY_STATUS: {
		ScriptParams[0] = CDarkel::ReadStatus();
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SQRT: {
		CollectParameters(&m_nIp, 1);
		SET_FLOAT_PARAM(0, Sqrt(GET_FLOAT_PARAM(0)));
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_2D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_2D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CAR_2D:
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_3D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_3D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CAR_3D: LocatePlayerCarCommand(command, &m_nIp); return 0;
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_2D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_2D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CAR_2D:
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CAR_3D: LocateCharCarCommand(command, &m_nIp); return 0;
	case COMMAND_GENERATE_RANDOM_FLOAT_IN_RANGE: {
		CollectParameters(&m_nIp, 2);
		float low = GET_FLOAT_PARAM(0);
		float high = GET_FLOAT_PARAM(1);
		SET_FLOAT_PARAM(0, CGeneral::GetRandomNumberInRange(low, high));
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GENERATE_RANDOM_INT_IN_RANGE:
		CollectParameters(&m_nIp, 2);
		ScriptParams[0] = CGeneral::GetRandomNumberInRange(ScriptParams[0], ScriptParams[1]);
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_LOCK_CAR_DOORS: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->m_nDoorLock = (eCarLock)ScriptParams[1];
		return 0;
	}
	case COMMAND_EXPLODE_CAR: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->bCanBeDamaged = true;
		pVehicle->BlowUpCar(nil);
		return 0;
	}
	case COMMAND_ADD_EXPLOSION:
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		CExplosion::AddExplosion(nil, nil, (eExplosionType)ScriptParams[3], CVector(x, y, z), 0, 1, true, false);
		return 0;
	case COMMAND_IS_CAR_UPRIGHT: {
		bResult = false;
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pos = pVehicle->GetUp();
		if (pos.z >= 0.0f)
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_TURN_CHAR_TO_FACE_CHAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CPed *pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		if (pPed->bInVehicle && pPed->m_pMyVehicle) {
			pVehicle = pPed->m_pMyVehicle;
			sourcePos = pVehicle->GetPosition();
		} else {
			pVehicle = nil;
			sourcePos = pPed->GetPosition();
		}
		if (pTargetPed->bInVehicle && pTargetPed->m_pMyVehicle)
			targetPos = pTargetPed->m_pMyVehicle->GetPosition();
		else
			targetPos = pTargetPed->GetPosition();
		dir = sourcePos - targetPos;
		angle = CGeneral::GetATanOfXY(dir.x, dir.y) + HALFPI;
		if (angle > TWOPI)
			angle -= TWOPI;
		if (!pVehicle) {
			pPed->m_fRotationCur = angle;
			pPed->m_fRotationDest = angle;
			pPed->SetHeading(angle);
		}
		return 0;
	}
	case COMMAND_TURN_CHAR_TO_FACE_PLAYER: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		if (pPed->bInVehicle && pPed->m_pMyVehicle) {
			pVehicle = pPed->m_pMyVehicle;
			sourcePos = pVehicle->GetPosition();
		} else {
			pVehicle = nil;
			sourcePos = pPed->GetPosition();
		}
		targetPos = pPlayer->GetPos();
		dir = sourcePos - targetPos;
		angle = CGeneral::GetATanOfXY(dir.x, dir.y) + HALFPI;
		if (angle > TWOPI)
			angle -= TWOPI;
		if (!pVehicle) {
			pPed->m_fRotationCur = angle;
			pPed->m_fRotationDest = angle;
			pPed->SetHeading(angle);
		}
		return 0;
	}
	case COMMAND_TURN_PLAYER_TO_FACE_CHAR: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		if (pPlayer->m_pPed->bInVehicle && pPlayer->m_pPed->m_pMyVehicle) {
			pVehicle = pPlayer->m_pPed->m_pMyVehicle;
			sourcePos = pVehicle->GetPosition();
		} else {
			pVehicle = nil;
			sourcePos = pPlayer->m_pPed->GetPosition();
		}
		if (pPed->bInVehicle && pPed->m_pMyVehicle)
			targetPos = pPed->m_pMyVehicle->GetPosition();
		else
			targetPos = pPed->GetPosition();
		dir = sourcePos - targetPos;
		angle = CGeneral::GetATanOfXY(dir.x, dir.y) + HALFPI;
		if (angle > TWOPI)
			angle -= TWOPI;
		if (!pVehicle) {
			pPlayer->m_pPed->m_fRotationCur = angle;
			pPlayer->m_pPed->m_fRotationDest = angle;
			pPlayer->m_pPed->SetHeading(angle);
		}
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_GOTO_COORD_ON_FOOT: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		float targetX = GET_FLOAT_PARAM(1);
		float targetY = GET_FLOAT_PARAM(2);
		float targetZ = CWorld::FindGroundZForCoord(targetX, targetY);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(targetX, targetY, targetZ));
		return 0;
	}
	case COMMAND_CREATE_PICKUP: {
		CollectParameters(&m_nIp, 5);
		model = ScriptParams[0];
		if (model < 0) {
			i = -model;
			model = CTheScripts::UsedObjectArray[i].index;
		}
		x = GET_FLOAT_PARAM(2);
		y = GET_FLOAT_PARAM(3);
		z = GET_FLOAT_PARAM(4);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y) + PICKUP_PLACEMENT_OFFSET;
		CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		ScriptParams[0] = CPickups::GenerateNewOne(CVector(x, y, z), model, ScriptParams[1], 0, 0, false, nil);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_HAS_PICKUP_BEEN_COLLECTED:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CPickups::IsPickUpPickedUp(ScriptParams[0]) != 0);
		return 0;
	case COMMAND_REMOVE_PICKUP:
		CollectParameters(&m_nIp, 1);
		CPickups::RemovePickUp(ScriptParams[0]);
		return 0;
	case COMMAND_SET_TAXI_LIGHTS: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1])
			((CAutomobile *)pVehicle)->SetTaxiLight(true);
		else
			((CAutomobile *)pVehicle)->SetTaxiLight(false);
		return 0;
	}
	case COMMAND_PRINT_BIG_Q: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 2);
		CMessages::AddBigMessageQ(text, ScriptParams[0], ScriptParams[1] - 1);
		return 0;
	}
	case COMMAND_PRINT_WITH_NUMBER_BIG_Q: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 3);
		CMessages::AddBigMessageWithNumberQ(
			text, ScriptParams[1], ScriptParams[2] - 1, ScriptParams[0], -1, -1, -1, -1, -1);
		return 0;
	}
	case COMMAND_SET_GARAGE: {
		CollectParameters(&m_nIp, 9);
		ScriptParams[0] =
			CGarages::AddOne(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3),
				GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), GET_FLOAT_PARAM(6), GET_FLOAT_PARAM(7), ScriptParams[8], 0);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_TARGET_CAR_FOR_MISSION_GARAGE: {
		CollectParameters(&m_nIp, 2);
		if (ScriptParams[1] < 0)
			CGarages::SetTargetCarForMissionGarage(ScriptParams[0], nil);
		else {
			pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
			CGarages::SetTargetCarForMissionGarage(ScriptParams[0], (CAutomobile *)pVehicle);
		}
		return 0;
	}
	case COMMAND_IS_CAR_IN_MISSION_GARAGE:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CGarages::HasCarBeenDroppedOffYet(ScriptParams[0]));
		return 0;
	case COMMAND_SET_FREE_BOMBS:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0])
			CGarages::SetFreeBombs(true);
		else
			CGarages::SetFreeBombs(false);
		return 0;
	case COMMAND_IS_CAR_ARMED_WITH_ANY_BOMB: {
		CollectParameters(&m_nIp, 1);
		CAutomobile *pCar = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		bool bResult;
		if (pCar->m_bombType != 0)
			bResult = true;
		else
			bResult = false;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_APPLY_BRAKES_TO_PLAYERS_CAR:
		CollectParameters(&m_nIp, 2);
		if (ScriptParams[1] != 0)
			CPad::GetPad(ScriptParams[0])->bApplyBrakes = true;
		else
			CPad::GetPad(ScriptParams[0])->bApplyBrakes = false;
		return 0;
	case COMMAND_SET_PLAYER_HEALTH: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		int32 health = pPlayer->m_nMaxHealth;
		if (!(health < ScriptParams[1]))
			health = ScriptParams[1];
		pPlayer->m_pPed->m_fHealth = (uint8)health;
		return 0;
	}
	case COMMAND_SET_CHAR_HEALTH: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] == 0) {
			if (pPed->bInVehicle && pPed->m_pMyVehicle) {
				pPed->SetDead();
				if (!pPed->IsPlayer())
					pPed->FlagToDestroyWhenNextProcessed();
			} else
				pPed->SetDie();
		} else
			pPed->m_fHealth = ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_CAR_HEALTH: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->m_fHealth = ScriptParams[1];
		return 0;
	}
	case COMMAND_GET_PLAYER_HEALTH: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		ScriptParams[0] = pPlayer->m_pPed->m_fHealth;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_CHAR_HEALTH: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		ScriptParams[0] = pPed->m_fHealth;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_CAR_HEALTH: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		ScriptParams[0] = pVehicle->m_fHealth;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_IS_CAR_ARMED_WITH_BOMB: {
		CollectParameters(&m_nIp, 2);
		CAutomobile *pCar = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(pCar->m_bombType == ScriptParams[1]);
		return 0;
	}
	case COMMAND_CHANGE_CAR_COLOUR: {
		CollectParameters(&m_nIp, 3);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] >= 256 || ScriptParams[2] >= 256)
			sprintf(str, "CHANGE_CAR_COLOUR - Colours must be less than %d", 256);
		pVehicle->m_currentColour1 = ScriptParams[1];
		pVehicle->m_currentColour2 = ScriptParams[2];
		return 0;
	}
	case COMMAND_SWITCH_PED_ROADS_ON: {
		CollectParameters(&m_nIp, 6);
		float infX = GET_FLOAT_PARAM(0);
		float infY = GET_FLOAT_PARAM(1);
		float infZ = GET_FLOAT_PARAM(2);
		float supX = GET_FLOAT_PARAM(3);
		float supY = GET_FLOAT_PARAM(4);
		float supZ = GET_FLOAT_PARAM(5);
		if (supX < infX) {
			float temp = infX;
			infX = supX;
			supX = temp;
		}
		if (supY < infY) {
			float temp = infY;
			infY = supY;
			supY = temp;
		}
		if (supZ < infZ) {
			float temp = infZ;
			infZ = supZ;
			supZ = temp;
		}
		gpThePaths->SwitchPedRoadsOffInArea(infX, supX, infY, supY, infZ, supZ, false);
		return 0;
	}
	case COMMAND_SWITCH_PED_ROADS_OFF: {
		CollectParameters(&m_nIp, 6);
		float infX = GET_FLOAT_PARAM(0);
		float infY = GET_FLOAT_PARAM(1);
		float infZ = GET_FLOAT_PARAM(2);
		float supX = GET_FLOAT_PARAM(3);
		float supY = GET_FLOAT_PARAM(4);
		float supZ = GET_FLOAT_PARAM(5);
		if (supX < infX) {
			float temp = infX;
			infX = supX;
			supX = temp;
		}
		if (supY < infY) {
			float temp = infY;
			infY = supY;
			supY = temp;
		}
		if (supZ < infZ) {
			float temp = infZ;
			infZ = supZ;
			supZ = temp;
		}
		gpThePaths->SwitchPedRoadsOffInArea(infX, supX, infY, supY, infZ, supZ, true);
		return 0;
	}
	case COMMAND_CHAR_LOOK_AT_CHAR_ALWAYS: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CPed *pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		pPed->SetLookFlag(pTargetPed, true, true);
		pPed->SetLookTimer(60000);
		return 0;
	}
	case COMMAND_CHAR_LOOK_AT_PLAYER_ALWAYS: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		pPed->SetLookFlag(pPlayer->m_pPed, true);
		pPed->SetLookTimer(60000);
		return 0;
	}
	case COMMAND_PLAYER_LOOK_AT_CHAR_ALWAYS: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		CPed *pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		pPlayer->m_pPed->SetLookFlag(pTargetPed, true);
		pPlayer->m_pPed->SetLookTimer(60000);
		return 0;
	}
	case COMMAND_STOP_CHAR_LOOKING: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->ClearLookFlag();
		pPed->bKeepTryingToLook = false;
		if (pPed->GetPedState() == PED_LOOK_HEADING || pPed->GetPedState() == PED_LOOK_ENTITY)
			pPed->RestorePreviousState();
		return 0;
	}
	case COMMAND_STOP_PLAYER_LOOKING: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		pPlayer->m_pPed->ClearLookFlag();
		pPlayer->m_pPed->bKeepTryingToLook = false;
		if (pPlayer->m_pPed->GetPedState() == PED_LOOK_HEADING || pPlayer->m_pPed->GetPedState() == PED_LOOK_ENTITY)
			pPlayer->m_pPed->RestorePreviousState();
		return 0;
	}
	case COMMAND_SET_GANG_PED_MODELS:
		CollectParameters(&m_nIp, 3);
		CGangs::SetGangPedModels(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
		return 0;
	case COMMAND_SET_GANG_CAR_MODEL:
		CollectParameters(&m_nIp, 2);
		CGangs::SetGangVehicleModel(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_SET_GANG_WEAPONS:
		CollectParameters(&m_nIp, 3);
		CGangs::SetGangWeapons(ScriptParams[0], (eWeaponType)ScriptParams[1], (eWeaponType)ScriptParams[2]);
		return 0;
	case COMMAND_SET_CHAR_OBJ_RUN_TO_COORD: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		float targetX = GET_FLOAT_PARAM(1);
		float targetY = GET_FLOAT_PARAM(2);
		float targetZ = CWorld::FindGroundZForCoord(targetX, targetY);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_RUN_TO_AREA, CVector(targetX, targetY, targetZ));
		return 0;
	}
	case COMMAND_LOAD_SPECIAL_CHARACTER: {
		CollectParameters(&m_nIp, 1);
		ScriptParams[0]--;
		strncpy(name, (char *)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
		for (uint8 i = 0; i < KEY_LENGTH_IN_SCRIPT; i++) {
			if (name[i] >= 'A' && name[i] <= 'Z')
				name[i] += 'a' - 'A';
		}
		if (m_bIsMissionScript)
			CStreaming::RequestSpecialChar(ScriptParams[0], name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
		else
			CStreaming::RequestSpecialChar(
				ScriptParams[0], name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_AMBIENT_SCRIPT_OWNED);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		return 0;
	}
	case COMMAND_HAS_SPECIAL_CHARACTER_LOADED: {
		CollectParameters(&m_nIp, 1);
		ScriptParams[0]--;
		bResult = CStreaming::HasSpecialCharLoaded(ScriptParams[0]);
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_REMOTE_MODE:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CWorld::Players[ScriptParams[0]].IsPlayerInRemoteMode());
		return 0;
	case COMMAND_ARM_CAR_WITH_BOMB: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		((CAutomobile *)pVehicle)->m_bombType = (uint8)ScriptParams[1];
		((CAutomobile *)pVehicle)->m_pBombRigger = FindPlayerPed();
		return 0;
	}
	case COMMAND_SET_CHAR_PERSONALITY: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->SetPedStats((ePedStats)ScriptParams[1]);
		return 0;
	}
	case COMMAND_SET_CUTSCENE_OFFSET:
		CollectParameters(&m_nIp, 3);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		CCutsceneMgr::SetCutsceneOffset(CVector(x, y, z));
		return 0;
	case COMMAND_SET_ANIM_GROUP_FOR_CHAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->m_animGroup = (AssocGroupId)ScriptParams[1];
		pPed->bOverrideMoveAnim = false;
		return 0;
	}
	case COMMAND_REQUEST_MODEL: {
		CollectParameters(&m_nIp, 1);
		model = ScriptParams[0];
		if (model < 0) {
			i = -model;
			model = CTheScripts::UsedObjectArray[i].index;
		}
		if (m_bIsMissionScript)
			CStreaming::RequestModel(model, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_NOFADE | STREAMFLAGS_SCRIPTOWNED);
		else
			CStreaming::RequestModel(
				model, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_NOFADE | STREAMFLAGS_AMBIENT_SCRIPT_OWNED);
		if (model == MI_MINIGUN) // MI_PICKUP_BONUS, needs a second model
			CStreaming::RequestModel(294, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_NOFADE | STREAMFLAGS_SCRIPTOWNED);
		return 0;
	}
	case COMMAND_HAS_MODEL_LOADED: {
		CollectParameters(&m_nIp, 1);
		model = ScriptParams[0];
		if (model < 0) {
			i = -model;
			model = CTheScripts::UsedObjectArray[i].index;
		}
		bResult = false;
		if (CStreaming::HasModelLoaded(model))
			bResult = true;
		else if (WorldStream.m_level)
			bResult = WorldStream.HasInstanceOfModel(model, 0) != nil;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_MARK_MODEL_AS_NO_LONGER_NEEDED: {
		CollectParameters(&m_nIp, 1);
		model = ScriptParams[0];
		if (model < 0) {
			i = -model;
			model = CTheScripts::UsedObjectArray[i].index;
		}
		if (m_bIsMissionScript)
			CStreaming::SetMissionDoesntRequireModel(model);
		else
			CStreaming::SetAmbientMissionDoesntRequireModel(model);
		return 0;
	}
	case COMMAND_GRAB_PHONE: {
		CollectParameters(&m_nIp, 2);
		ScriptParams[0] = gPhoneInfo.GrabPhone(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1));
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_TURN_PHONE_OFF: {
		CollectParameters(&m_nIp, 1);
		gPhoneInfo.SetPhoneMessage_JustOnce(ScriptParams[0], nil, nil, nil, nil, nil, nil);
		return 0;
	}
	case COMMAND_DRAW_CORONA: {
		uint32 ip = m_nIp;
		int32 *ptr = GetPointerToScriptVariable(&ip, 0);
		CollectParameters(&m_nIp, 9);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y) + 0.1f;
		CCoronas::RegisterCorona((uintptr)ptr, ScriptParams[6], ScriptParams[7], ScriptParams[8], 255, CVector(x, y, z),
			-GET_FLOAT_PARAM(3), 450.0f, ScriptParams[4], ScriptParams[5], 1, 0, 0, 0.0f);
		return 0;
	}
	case COMMAND_STORE_WEATHER: CWeather::StoreWeatherState(); return 0;
	case COMMAND_RESTORE_WEATHER: CWeather::RestoreWeatherState(); return 0;
	case COMMAND_STORE_CLOCK: CClock::StoreClock(); return 0;
	case COMMAND_RESTORE_CLOCK: CClock::RestoreClock(); return 0;
	case COMMAND_RESTART_CRITICAL_MISSION: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		angle = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		CRestart::OverrideNextRestart(CVector(x, y, z), angle);
		pPlayer = &CWorld::Players[CWorld::PlayerInFocus];
		if (pPlayer->m_WBState != WBSTATE_PLAYING)
			debug("RESTART_CRITICAL_MISSION - Player state is not PLAYING\n");
		pPlayer->PlayerFailedCriticalMission();
		return 0;
	}
	case COMMAND_IS_PLAYER_PLAYING: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		UpdateCompareFlag(pPlayer->m_WBState == WBSTATE_PLAYING);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_NO_OBJ:
		CollectParameters(&m_nIp, 1);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_NONE);
		return 0;
	}
	return -1;
}
//@@end 500

//@@600
int8
CRunningScript::ProcessCommands600To699(int32 command)
{
	CPlayerInfo *pPlayer;
	CPed *pPed;
	CVehicle *pVehicle;
	float x, y, z;
	float dx, dy;
	int32 handle;
	bool bResult;
	switch (command) {
	case COMMAND_SET_COLL_OBJ_WAIT_ON_FOOT:
		CollectParameters(&m_nIp, 1);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_WAIT_ON_FOOT);
		return 0;
	case COMMAND_SET_COLL_OBJ_FLEE_ON_FOOT_TILL_SAFE:
		CollectParameters(&m_nIp, 1);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
		return 0;
	case COMMAND_SET_COLL_OBJ_GUARD_SPOT: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z += CWorld::FindGroundZForCoord(x, y);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GUARD_SPOT, CVector(x, y, z));
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_GUARD_AREA: {
		CollectParameters(&m_nIp, 5);
		float infX = GET_FLOAT_PARAM(1);
		float infY = GET_FLOAT_PARAM(2);
		float supX = GET_FLOAT_PARAM(3);
		float supY = GET_FLOAT_PARAM(4);
		if (supX < infX) {
			float temp = infX;
			infX = supX;
			supX = temp;
		}
		if (supY < infY) {
			float temp = infY;
			infY = supY;
			supY = temp;
		}
		x = (infX + supX) / 2;
		y = (infY + supY) / 2;
		z = CWorld::FindGroundZForCoord(x, y);
		dx = x - infX;
		dy = y - infY;
		float radius;
		if (dx > dy)
			radius = dx;
		else
			radius = dy;
		CTheScripts::SetObjectiveForAllPedsInCollective(
			ScriptParams[0], OBJECTIVE_GUARD_SPOT, CVector(x, y, z), radius);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_WAIT_IN_CAR:
		CollectParameters(&m_nIp, 1);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_WAIT_IN_CAR);
		return 0;
	case COMMAND_SET_COLL_OBJ_KILL_CHAR_ON_FOOT: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_KILL_CHAR_ON_FOOT, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_KILL_PLAYER_ON_FOOT: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_KILL_CHAR_ON_FOOT, pPlayer->m_pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_KILL_CHAR_ANY_MEANS: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_KILL_CHAR_ANY_MEANS, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_KILL_PLAYER_ANY_MEANS: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		CTheScripts::SetObjectiveForAllPedsInCollective(
			ScriptParams[0], OBJECTIVE_KILL_CHAR_ANY_MEANS, pPlayer->m_pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_FLEE_CHAR_ON_FOOT_TILL_SAFE: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_FLEE_PLAYER_ON_FOOT_TILL_SAFE: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		CTheScripts::SetObjectiveForAllPedsInCollective(
			ScriptParams[0], OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pPlayer->m_pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_FLEE_CHAR_ON_FOOT_ALWAYS: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_FLEE_PLAYER_ON_FOOT_ALWAYS: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		CTheScripts::SetObjectiveForAllPedsInCollective(
			ScriptParams[0], OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pPlayer->m_pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_GOTO_CHAR_ON_FOOT: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GOTO_CHAR_ON_FOOT, pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_GOTO_PLAYER_ON_FOOT: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GOTO_CHAR_ON_FOOT, pPlayer->m_pPed);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_LEAVE_CAR:
		CollectParameters(&m_nIp, 1);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_LEAVE_CAR);
		return 0;
	case COMMAND_SET_COLL_OBJ_FOLLOW_CAR_IN_CAR:
	case COMMAND_SET_COLL_OBJ_FIRE_AT_OBJECT_FROM_VEHICLE:
	case COMMAND_SET_COLL_OBJ_DESTROY_OBJECT:
	case COMMAND_SET_COLL_OBJ_GOTO_AREA_IN_CAR:
	case COMMAND_SET_COLL_OBJ_FOLLOW_CAR_ON_FOOT_WITH_OFFSET:
	case COMMAND_SET_COLL_OBJ_GUARD_ATTACK:
	case COMMAND_SET_COLL_OBJ_GOTO_COORD_IN_CAR: return 0; // not implemented, does not even read its parameters
	case COMMAND_SET_COLL_OBJ_ENTER_CAR_AS_PASSENGER: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_ENTER_CAR_AS_PASSENGER, pVehicle);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_ENTER_CAR_AS_DRIVER: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_ENTER_CAR_AS_DRIVER, pVehicle);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_DESTROY_CAR: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_DESTROY_CAR, pVehicle);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_GOTO_AREA_ON_FOOT: {
		CollectParameters(&m_nIp, 5);
		float infX = GET_FLOAT_PARAM(1);
		float infY = GET_FLOAT_PARAM(2);
		float supX = GET_FLOAT_PARAM(3);
		float supY = GET_FLOAT_PARAM(4);
		if (supX < infX) {
			float temp = infX;
			infX = supX;
			supX = temp;
		}
		if (supY < infY) {
			float temp = infY;
			infY = supY;
			supY = temp;
		}
		x = (infX + supX) / 2;
		y = (infY + supY) / 2;
		z = CWorld::FindGroundZForCoord(x, y);
		float halfWidth = x - infX;
		float halfHeight = y - infY;
		float radius;
		if (halfWidth > halfHeight)
			radius = halfWidth;
		else
			radius = halfHeight;
		CTheScripts::SetObjectiveForAllPedsInCollective(
			ScriptParams[0], OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(x, y, z), radius);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_FOLLOW_ROUTE:
		CollectParameters(&m_nIp, 3);
		CTheScripts::SetObjectiveForAllPedsInCollective(
			ScriptParams[0], OBJECTIVE_FOLLOW_ROUTE, ScriptParams[1], ScriptParams[2]);
		return 0;
	case COMMAND_SET_COLL_OBJ_GOTO_COORD_ON_FOOT: {
		CollectParameters(&m_nIp, 3);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = CWorld::FindGroundZForCoord(x, y);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(x, y, z));
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_RUN_TO_AREA: {
		CollectParameters(&m_nIp, 5);
		float infX = GET_FLOAT_PARAM(1);
		float infY = GET_FLOAT_PARAM(2);
		float supX = GET_FLOAT_PARAM(3);
		float supY = GET_FLOAT_PARAM(4);
		if (supX < infX) {
			float temp = infX;
			infX = supX;
			supX = temp;
		}
		if (supY < infY) {
			float temp = infY;
			infY = supY;
			supY = temp;
		}
		x = (infX + supX) / 2;
		y = (infY + supY) / 2;
		z = CWorld::FindGroundZForCoord(x, y);
		dx = x - infX;
		dy = y - infY;
		float radius;
		if (dx > dy)
			radius = dx;
		else
			radius = dy;
		CTheScripts::SetObjectiveForAllPedsInCollective(
			ScriptParams[0], OBJECTIVE_RUN_TO_AREA, CVector(x, y, z), radius);
		return 0;
	}
	case COMMAND_SET_COLL_OBJ_RUN_TO_COORD: {
		CollectParameters(&m_nIp, 3);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = CWorld::FindGroundZForCoord(x, y);
		CTheScripts::SetObjectiveForAllPedsInCollective(ScriptParams[0], OBJECTIVE_RUN_TO_AREA, CVector(x, y, z));
		return 0;
	}
	case COMMAND_ADD_PEDS_IN_AREA_TO_COLL: {
		CollectParameters(&m_nIp, 3);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = CWorld::FindGroundZForCoord(x, y);
		ScriptParams[0] = CTheScripts::AddPedsInAreaToCollective(x, y, z, GET_FLOAT_PARAM(2));
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_ADD_PEDS_IN_VEHICLE_TO_COLL:
		CollectParameters(&m_nIp, 1);
		ScriptParams[0] = CTheScripts::AddPedsInVehicleToCollective(ScriptParams[0]);
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_CLEAR_COLL:
		CollectParameters(&m_nIp, 1);
		for (int32 i = 0; i < MAX_NUM_COLLECTIVES; i++) {
			if (CTheScripts::CollectiveArray[i].colIndex == ScriptParams[0]) {
				CTheScripts::CollectiveArray[i].colIndex = -1;
				CTheScripts::CollectiveArray[i].pedIndex = 0;
			}
		}
		return 0;
	case COMMAND_IS_COLL_IN_CARS:
		CollectParameters(&m_nIp, 1);
		bResult = true;
		for (int32 i = 0; i < MAX_NUM_COLLECTIVES; i++) {
			if (CTheScripts::CollectiveArray[i].colIndex == ScriptParams[0]) {
				pPed = CPools::GetPedPool()->GetAt(CTheScripts::CollectiveArray[i].pedIndex);
				if (pPed == nil) {
					CTheScripts::CollectiveArray[i].colIndex = -1;
					CTheScripts::CollectiveArray[i].pedIndex = 0;
				} else if (!pPed->bInVehicle) {
					bResult = false;
					break;
				}
			}
		}
		UpdateCompareFlag(bResult);
		return 0;
	case COMMAND_LOCATE_COLL_ANY_MEANS_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D: LocateCollectiveCommand(command, &m_nIp); return 0;
	case COMMAND_LOCATE_COLL_ANY_MEANS_CHAR_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_CHAR_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_CHAR_2D: LocateCollectiveCharCommand(command, &m_nIp); return 0;
	case COMMAND_LOCATE_COLL_ANY_MEANS_CAR_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_CAR_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_CAR_2D: LocateCollectiveCarCommand(command, &m_nIp); return 0;
	case COMMAND_LOCATE_COLL_ANY_MEANS_PLAYER_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_PLAYER_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_PLAYER_2D: LocateCollectivePlayerCommand(command, &m_nIp); return 0;
	case COMMAND_IS_COLL_IN_AREA_2D:
	case COMMAND_IS_COLL_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_COLL_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D: CollectiveInAreaCheckCommand(command, &m_nIp); return 0;
	case COMMAND_GET_NUMBER_OF_PEDS_IN_COLL: {
		CollectParameters(&m_nIp, 1);
		int32 total = 0;
		for (int32 i = 0; i < MAX_NUM_COLLECTIVES; i++) {
			if (CTheScripts::CollectiveArray[i].colIndex == ScriptParams[0]) {
				if (CPools::GetPedPool()->GetAt(CTheScripts::CollectiveArray[i].pedIndex))
					total++;
				else {
					CTheScripts::CollectiveArray[i].colIndex = -1;
					CTheScripts::CollectiveArray[i].pedIndex = 0;
				}
			}
		}
		ScriptParams[0] = total;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_CHAR_HEED_THREATS: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->SetRespondsToThreats(true);
		else
			pPed->SetRespondsToThreats(false);
		return 0;
	}
	case COMMAND_GET_CONTROLLER_MODE:
		ScriptParams[0] = CPad::GetPad(0)->Mode;
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_SET_CAN_RESPRAY_CAR: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1])
			((CAutomobile *)pVehicle)->bFixedColour = false;
		else
			((CAutomobile *)pVehicle)->bFixedColour = true;
		return 0;
	}
	case COMMAND_IS_TAXI: {
		bResult = false;
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle->GetModelIndex() == MI_TAXI || pVehicle->GetModelIndex() == MI_CABBIE ||
			pVehicle->GetModelIndex() == MI_BORGNINE || pVehicle->GetModelIndex() == MI_KAUFMAN)
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_UNLOAD_SPECIAL_CHARACTER:
		CollectParameters(&m_nIp, 1);
		ScriptParams[0]--;
		if (m_bIsMissionScript)
			CStreaming::SetMissionDoesntRequireSpecialChar(ScriptParams[0]);
		else
			CStreaming::SetAmbientMissionDoesntRequireSpecialChar(ScriptParams[0]);
		return 0;
	case COMMAND_RESET_NUM_OF_MODELS_KILLED_BY_PLAYER: CDarkel::ResetModelsKilledByPlayer(); return 0;
	case COMMAND_GET_NUM_OF_MODELS_KILLED_BY_PLAYER:
		CollectParameters(&m_nIp, 1);
		ScriptParams[0] = CDarkel::QueryModelsKilledByPlayer(ScriptParams[0]);
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_CREATE_OBJECT_NO_OFFSET: {
		CollectParameters(&m_nIp, 4);
		int32 model = ScriptParams[0] >= 0 ? ScriptParams[0] : CTheScripts::UsedObjectArray[-ScriptParams[0]].index;
		//! GUESS: an empty macro (debug output of another build?): the original has a barrier for the first cse pass
		//! here
		do {
		} while (0);
		CObject *pObject = new CObject(model, false);
		pObject->ObjectCreatedBy = MISSION_OBJECT;
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		pObject->SetPosition(x, y, z);
		pObject->SetOrientation(0.0f, 0.0f, 0.0f);
		pObject->GetMatrix().UpdateRW();
		pObject->UpdateRslNode();
		CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pObject);
		CWorld::Add(pObject);
		ScriptParams[0] = CPools::GetObjectPool()->GetIndex(pObject);
		StoreParameters(&m_nIp, 1);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_OBJECT);
		return 0;
	}
	case COMMAND_IS_BOAT: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BOAT);
		return 0;
	}
	case COMMAND_IS_PLAYER_STOPPED: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		UpdateCompareFlag(CTheScripts::IsPlayerStopped(pPlayer));
		return 0;
	}
	case COMMAND_IS_CHAR_STOPPED: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(CTheScripts::IsPedStopped(pPed));
		return 0;
	}
	case COMMAND_MESSAGE_WAIT:
		CollectParameters(&m_nIp, 2);
		m_nWakeTime = CTimer::GetTimeInMilliseconds() + ScriptParams[0];
		if (ScriptParams[1] != 0)
			m_bSkipWakeTime = true;
		return 1;
	case COMMAND_SWITCH_WIDESCREEN:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			TheCamera.SetWideScreenOn();
		else {
			TheCamera.unk_1BC5 = true;
			TheCamera.SetWideScreenOff();
		}
		return 0;
	case COMMAND_ADD_SPRITE_BLIP_FOR_CONTACT_POINT: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		handle = CRadar::SetCoordBlip(BLIP_CONTACT_POINT, CVector(x, y, z), 2, BLIP_DISPLAY_BOTH);
		CRadar::SetBlipSprite(handle, ScriptParams[3]);
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_ADD_SPRITE_BLIP_FOR_COORD: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		handle = CRadar::SetCoordBlip(BLIP_COORD, CVector(x, y, z), 5, BLIP_DISPLAY_BOTH);
		CRadar::SetBlipSprite(handle, ScriptParams[3]);
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_CHAR_ONLY_DAMAGED_BY_PLAYER: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bOnlyDamagedByPlayer = true;
		else
			pPed->bOnlyDamagedByPlayer = false;
		return 0;
	}
	case COMMAND_SET_CAR_ONLY_DAMAGED_BY_PLAYER: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pVehicle->bOnlyDamagedByPlayer = true;
		else
			pVehicle->bOnlyDamagedByPlayer = false;
		return 0;
	}
	case COMMAND_SET_CHAR_PROOFS: {
		CollectParameters(&m_nIp, 6);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bBulletProof = true;
		else
			pPed->bBulletProof = false;
		if (ScriptParams[2] != 0)
			pPed->bFireProof = true;
		else
			pPed->bFireProof = false;
		if (ScriptParams[3] != 0)
			pPed->bExplosionProof = true;
		else
			pPed->bExplosionProof = false;
		if (ScriptParams[4] != 0)
			pPed->bCollisionProof = true;
		else
			pPed->bCollisionProof = false;
		if (ScriptParams[5] != 0)
			pPed->bMeleeProof = true;
		else
			pPed->bMeleeProof = false;
		return 0;
	}
	case COMMAND_SET_CAR_PROOFS: {
		CollectParameters(&m_nIp, 6);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pVehicle->bBulletProof = true;
		else
			pVehicle->bBulletProof = false;
		if (ScriptParams[2] != 0)
			pVehicle->bFireProof = true;
		else
			pVehicle->bFireProof = false;
		if (ScriptParams[3] != 0)
			pVehicle->bExplosionProof = true;
		else
			pVehicle->bExplosionProof = false;
		if (ScriptParams[4] != 0)
			pVehicle->bCollisionProof = true;
		else
			pVehicle->bCollisionProof = false;
		if (ScriptParams[5] != 0)
			pVehicle->bMeleeProof = true;
		else
			pVehicle->bMeleeProof = false;
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_2D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_3D: PlayerInAngledAreaCheckCommand(command, &m_nIp); return 0;
	}
	return -1;
}
//@@end 600

//@@700
int8
CRunningScript::ProcessCommands700To799(int32 command)
{
	char zoneLabel[KEY_LENGTH_IN_SCRIPT];
	CVector pedPos;
	char name[KEY_LENGTH_IN_SCRIPT];
	char animName[KEY_LENGTH_IN_SCRIPT];
	char missionName[KEY_LENGTH_IN_SCRIPT];
	bool bResult;
	CPlayerInfo *pPlayer;
	CPed *pPed;
	CVehicle *pVehicle;
	CObject *pObject;
	uint16 *text;
	float x, y, z;
	float temp;
	float dirX, dirY;
	float playerZ;
	int32 handle, i;
	switch (command) {
	case COMMAND_IS_CAR_IN_WATER: {
		bResult = false;
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle && pVehicle->bIsInWater)
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_GET_CLOSEST_CHAR_NODE: {
		CollectParameters(&m_nIp, 3);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		int32 node = gpThePaths->FindNodeClosestToCoors(CVector(x, y, z), 1, 800.0f, true, false, false, false);
		CVector pos = gpThePaths->m_pathNodes[node].GetPosition();
		ScriptParams[0] = *(int32 *)&pos.x;
		ScriptParams[1] = *(int32 *)&pos.y;
		ScriptParams[2] = *(int32 *)&pos.z;
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_GET_CLOSEST_CAR_NODE: {
		CollectParameters(&m_nIp, 3);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		int32 node = gpThePaths->FindNodeClosestToCoors(CVector(x, y, z), 0, 800.0f, true, true, false, false);
		CVector pos = gpThePaths->FindNodeCoorsForScript(node);
		ScriptParams[0] = *(int32 *)&pos.x;
		ScriptParams[1] = *(int32 *)&pos.y;
		ScriptParams[2] = *(int32 *)&pos.z;
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_CAR_GOTO_COORDINATES_ACCURATE: {
		CollectParameters(&m_nIp, 4);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		z += pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
		int32 mission = pVehicle->AutoPilot.m_nCarMission;
		if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, CVector(x, y, z), false))
			pVehicle->AutoPilot.m_nCarMission = MISSION_GOTO_COORDS_STRAIGHT_ACCURATE;
		else
			pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_ACCURATE;
		pVehicle->SetStatus(STATUS_PHYSICS);
		pVehicle->bEngineOn = true;
		int32 speed = pVehicle->AutoPilot.m_nCruiseSpeed;
		pVehicle->AutoPilot.m_nCruiseSpeed = Max(speed, 1);
		if (mission != pVehicle->AutoPilot.m_nCarMission)
			pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		return 0;
	}
	case COMMAND_IS_CAR_ON_SCREEN: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CVector center = pVehicle->GetBoundCentre();
		UpdateCompareFlag(TheCamera.IsSphereVisible(center, pVehicle->GetBoundRadius()));
		return 0;
	}
	case COMMAND_IS_CHAR_ON_SCREEN: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CVector center = pPed->GetBoundCentre();
		UpdateCompareFlag(TheCamera.IsSphereVisible(center, pPed->GetBoundRadius()));
		return 0;
	}
	case COMMAND_IS_OBJECT_ON_SCREEN: {
		CollectParameters(&m_nIp, 1);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		CVector center = pObject->GetBoundCentre();
		UpdateCompareFlag(TheCamera.IsSphereVisible(center, pObject->GetBoundRadius()));
		return 0;
	}
	case COMMAND_GOSUB_FILE: {
		CollectParameters(&m_nIp, 2);
		m_anStack[m_nStackPointer++] = m_nIp;
		SetIP(ScriptParams[0]);
		return 0;
	}
	case COMMAND_GET_GROUND_Z_FOR_3D_COORD: {
		CollectParameters(&m_nIp, 3);
		bool success;
		SET_FLOAT_PARAM(
			0, CWorld::FindGroundZFor3DCoord(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), &success));
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_START_SCRIPT_FIRE: {
		CollectParameters(&m_nIp, 3);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		ScriptParams[0] = gFireManager.StartScriptFire(CVector(x, y, z), nil, 0.8f, 1);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_IS_SCRIPT_FIRE_EXTINGUISHED:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(gFireManager.IsScriptFireExtinguished(ScriptParams[0]));
		return 0;
	case COMMAND_REMOVE_SCRIPT_FIRE:
		CollectParameters(&m_nIp, 1);
		gFireManager.RemoveScriptFire(ScriptParams[0]);
		return 0;
	case COMMAND_BOAT_GOTO_COORDS: {
		CollectParameters(&m_nIp, 4);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		float level; //! @bug not set if z is given, but used all the same
		if (z <= MAP_Z_LOW_LIMIT)
			CWaterLevel::GetWaterLevel(x, y, z, &level, false);
		z = level;
		pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_ASTHECROWSWIMS;
		pVehicle->AutoPilot.m_vecDestinationCoors.x = x;
		pVehicle->AutoPilot.m_vecDestinationCoors.y = y;
		pVehicle->AutoPilot.m_vecDestinationCoors.z = z;
		pVehicle->SetStatus(STATUS_PHYSICS);
		pVehicle->bEngineOn = true;
		int32 speed = pVehicle->AutoPilot.m_nCruiseSpeed;
		pVehicle->AutoPilot.m_nCruiseSpeed = Max(speed, 1);
		pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		return 0;
	}
	case COMMAND_BOAT_STOP: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		pVehicle->SetStatus(STATUS_PHYSICS);
		pVehicle->bEngineOn = false;
		pVehicle->AutoPilot.m_nCruiseSpeed = 0;
		return 0;
	}
	case COMMAND_IS_PLAYER_SHOOTING_IN_AREA: {
		CollectParameters(&m_nIp, 6);
		CPed *pPed = CWorld::Players[ScriptParams[0]].m_pPed;
		bResult = pPed->bIsShooting &&
			pPed->IsWithinArea(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4));
		UpdateCompareFlag(bResult);
		if (ScriptParams[5])
			CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
				GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4), MAP_Z_LOW_LIMIT);
		return 0;
	}
	case COMMAND_IS_CURRENT_PLAYER_WEAPON: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		UpdateCompareFlag(pPlayer->m_pPed->GetWeapon()->m_eWeaponType == ScriptParams[1]);
		return 0;
	}
	case COMMAND_IS_CURRENT_CHAR_WEAPON: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(pPed->GetWeapon()->m_eWeaponType == ScriptParams[1]);
		return 0;
	}
	case COMMAND_SET_BOAT_CRUISE_SPEED:
		CollectParameters(&m_nIp, 2);
		CPools::GetVehiclePool()->GetAt(ScriptParams[0])->AutoPilot.m_nCruiseSpeed = GET_FLOAT_PARAM(1);
		return 0;
	case COMMAND_GET_RANDOM_CHAR_IN_AREA: {
		CollectParameters(&m_nIp, 7);
		handle = -1;
		float infX = GET_FLOAT_PARAM(0);
		float infY = GET_FLOAT_PARAM(1);
		float supX = GET_FLOAT_PARAM(2);
		float supY = GET_FLOAT_PARAM(3);
		i = CPools::GetPedPool()->GetSize();
		playerZ = FindPlayerCoors().z;
		while (--i != -1 && handle == -1) {
			pPed = CPools::GetPedPool()->GetSlot(i);
			if (!pPed)
				continue;
			if (CPools::GetPedPool()->GetIndex(pPed) == CTheScripts::LastRandomPedId)
				continue;
			if (pPed->CharCreatedBy != RANDOM_CHAR)
				continue;
			if (!pPed->IsPedInControl())
				continue;
			if (pPed->bRemoveFromWorld == true)
				continue;
			if (pPed->bFadeOut)
				continue;
			if (pPed->m_nWaitState != WAITSTATE_FALSE)
				continue;
			if (!ThisIsAValidRandomPed(pPed->m_nPedType, ScriptParams[4], ScriptParams[5], ScriptParams[6]))
				continue;
			if (pPed->bIsLeader || pPed->m_leader)
				continue;
			if (!pPed->IsWithinArea(infX, infY, supX, supY))
				continue;
			temp = pPed->GetPosition().z;
			if (playerZ - PED_FIND_Z_OFFSET <= temp && temp <= playerZ + PED_FIND_Z_OFFSET) {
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
	case COMMAND_GET_RANDOM_CHAR_IN_ZONE: {
		strncpy(zoneLabel, (const char *)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
		int nZone = gpTheZones->FindZoneByLabelAndReturnIndex(zoneLabel, ZONE_DEFAULT);
		if (nZone != -1)
			m_nIp += KEY_LENGTH_IN_SCRIPT;
		CZone *pZone = gpTheZones->GetNavigationZone(nZone);
		CollectParameters(&m_nIp, 3);
		handle = -1;
		i = CPools::GetPedPool()->GetSize();
		playerZ = FindPlayerCoors().z;
		while (--i != -1 && handle == -1) {
			pPed = CPools::GetPedPool()->GetSlot(i);
			if (!pPed)
				continue;
			if (CPools::GetPedPool()->GetIndex(pPed) == CTheScripts::LastRandomPedId)
				continue;
			if (pPed->CharCreatedBy != RANDOM_CHAR)
				continue;
			if (!pPed->IsPedInControl())
				continue;
			if (pPed->bRemoveFromWorld == true)
				continue;
			if (pPed->bFadeOut)
				continue;
			if (pPed->m_nWaitState != WAITSTATE_FALSE)
				continue;
			if (!ThisIsAValidRandomPed(pPed->m_nPedType, ScriptParams[0], ScriptParams[1], ScriptParams[2]))
				continue;
			if (pPed->bIsLeader || pPed->m_leader)
				continue;
			pedPos = pPed->GetPosition();
			float pedZ = pedPos.z;
			if (!gpTheZones->PointLiesWithinZone(&pedPos, pZone))
				continue;
			if (playerZ - PED_FIND_Z_OFFSET <= pedZ && pedZ <= playerZ + PED_FIND_Z_OFFSET) {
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
	case COMMAND_IS_PLAYER_IN_TAXI: {
		bResult = false;
		CollectParameters(&m_nIp, 1);
		CPed *pPed = CWorld::Players[ScriptParams[0]].m_pPed;
		if (pPed->bInVehicle && pPed->m_pMyVehicle &&
			(pPed->m_pMyVehicle->GetModelIndex() == MI_TAXI || pPed->m_pMyVehicle->GetModelIndex() == MI_CABBIE ||
				pPed->m_pMyVehicle->GetModelIndex() == MI_BORGNINE ||
				pPed->m_pMyVehicle->GetModelIndex() == MI_KAUFMAN))
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_PLAYER_SHOOTING: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		bool flag = true;
		if (!pPlayer->m_pPed->bIsShooting)
			flag = false;
		UpdateCompareFlag(flag);
		return 0;
	}
	case COMMAND_IS_CHAR_SHOOTING: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		bool flag = true;
		if (!pPed->bIsShooting)
			flag = false;
		UpdateCompareFlag(flag);
		return 0;
	}
	case COMMAND_CREATE_MONEY_PICKUP: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y) + PICKUP_PLACEMENT_OFFSET;
		CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		ScriptParams[0] = CPickups::GenerateNewOne(
			CVector(x, y, z), gpModelIndices->MI_MONEY, PICKUP_MONEY, ScriptParams[3], 0, false, nil);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_CHAR_ACCURACY: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->m_wepAccuracy = Min(100.0f, (uint8)ScriptParams[1] * 1.25f);
		return 0;
	}
	case COMMAND_GET_CAR_SPEED: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		SET_FLOAT_PARAM(0, pVehicle->GetMoveSpeed().Magnitude() * GAME_SPEED_TO_METERS_PER_SECOND);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_LOAD_CUTSCENE: {
		strncpy(name, (const char *)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
		SetCutsceneName(name);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CColStore::RemoveAllCollision();
		CCutsceneMgr::LoadCutsceneData(name);
		return 0;
	}
	case COMMAND_CREATE_CUTSCENE_OBJECT: {
		CollectParameters(&m_nIp, 1);
		CCutsceneObject *pCutObj = CCutsceneMgr::CreateCutsceneObject(ScriptParams[0]);
		ScriptParams[0] = CPools::GetObjectPool()->GetIndex(pCutObj);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_CUTSCENE_ANIM: {
		CollectParameters(&m_nIp, 1);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		strncpy(animName, (const char *)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CCutsceneMgr::SetCutsceneAnim(animName, pObject);
		return 0;
	}
	case COMMAND_START_CUTSCENE: CCutsceneMgr::StartCutscene(); return 0;
	case COMMAND_GET_CUTSCENE_TIME:
		ScriptParams[0] = CCutsceneMgr::GetCutsceneTimeInMilleseconds();
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_HAS_CUTSCENE_FINISHED:
		if (CCutsceneMgr::HasCutsceneFinished()) {
			bResult = true;
			DebugPrintf("cutscene has now finished\n");
		} else
			bResult = false;
		UpdateCompareFlag(bResult);
		return 0;
	case COMMAND_CLEAR_CUTSCENE:
		ClearCutsceneName();
		DebugPrintf("clear cutscene\n");
		CCutsceneMgr::DeleteCutsceneData();
		return 0;
	case COMMAND_RESTORE_CAMERA_JUMPCUT: TheCamera.RestoreWithJumpCut(false); return 0;
	case COMMAND_CREATE_COLLECTABLE1: {
		CollectParameters(&m_nIp, 3);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y) + PICKUP_PLACEMENT_OFFSET;
		CPickups::GenerateNewOne(
			CVector(x, y, z), gpModelIndices->MI_COLLECTABLE1, PICKUP_COLLECTABLE1, 0, 0, false, nil);
		return 0;
	}
	case COMMAND_SET_COLLECTABLE1_TOTAL:
		CollectParameters(&m_nIp, 1);
		CWorld::Players[CWorld::PlayerInFocus].m_nTotalPackages = ScriptParams[0];
		return 0;
	case COMMAND_IS_CHAR_MODEL: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(pPed->GetModelIndex() == ScriptParams[1]);
		return 0;
	}
	case COMMAND_LOAD_SPECIAL_MODEL: {
		CollectParameters(&m_nIp, 1);
		strncpy(name, (const char *)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
		for (uint8 i = 0; i < KEY_LENGTH_IN_SCRIPT; i++) {
			if (name[i] >= 'A' && name[i] <= 'Z')
				name[i] += 'a' - 'A';
		}
		if (m_bIsMissionScript)
			CStreaming::RequestSpecialModel(ScriptParams[0], name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
		else
			CStreaming::RequestSpecialModel(
				ScriptParams[0], name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_AMBIENT_SCRIPT_OWNED);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		return 0;
	}
	case COMMAND_SIN:
		CollectParameters(&m_nIp, 1);
		SET_FLOAT_PARAM(0, Sin(DEGTORAD(GET_FLOAT_PARAM(0))));
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_COS:
		CollectParameters(&m_nIp, 1);
		SET_FLOAT_PARAM(0, Cos(DEGTORAD(GET_FLOAT_PARAM(0))));
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_GET_CAR_FORWARD_X: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		dirX = pVehicle->GetForward().x;
		dirY = pVehicle->GetForward().y;
		SET_FLOAT_PARAM(0, dirX / sqrtf(dirX * dirX + dirY * dirY));
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_CAR_FORWARD_Y: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		dirX = pVehicle->GetForward().x;
		dirY = pVehicle->GetForward().y;
		SET_FLOAT_PARAM(0, dirY / sqrtf(dirX * dirX + dirY * dirY));
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_CHANGE_GARAGE_TYPE:
		CollectParameters(&m_nIp, 2);
		CGarages::ChangeGarageType(ScriptParams[0], ScriptParams[1], 0);
		return 0;
	case COMMAND_ACTIVATE_CRUSHER_CRANE: {
		CollectParameters(&m_nIp, 10);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		float infX = GET_FLOAT_PARAM(2);
		float infY = GET_FLOAT_PARAM(3);
		float supX = GET_FLOAT_PARAM(4);
		float supY = GET_FLOAT_PARAM(5);
		if (supX < infX) {
			temp = infX;
			infX = supX;
			supX = temp;
		}
		if (supY < infY) {
			temp = infY;
			infY = supY;
			supY = temp;
		}
		CCranes::ActivateCrane(infX, supX, infY, supY, GET_FLOAT_PARAM(6), GET_FLOAT_PARAM(7), GET_FLOAT_PARAM(8),
			DEGTORAD(GET_FLOAT_PARAM(9)), true, false, x, y);
		return 0;
	}
	case COMMAND_PRINT_WITH_2_NUMBERS: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 4);
		CMessages::AddMessageWithNumber(
			text, ScriptParams[2], ScriptParams[3], ScriptParams[0], ScriptParams[1], -1, -1, -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_2_NUMBERS_NOW: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 4);
		CMessages::AddMessageJumpQWithNumber(
			text, ScriptParams[2], ScriptParams[3], ScriptParams[0], ScriptParams[1], -1, -1, -1, -1, 1);
		return 0;
	}
	case COMMAND_PRINT_WITH_2_NUMBERS_SOON: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 4);
		CMessages::AddMessageSoonWithNumber(
			text, ScriptParams[2], ScriptParams[3], ScriptParams[0], ScriptParams[1], -1, -1, -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_3_NUMBERS: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 5);
		CMessages::AddMessageWithNumber(
			text, ScriptParams[3], ScriptParams[4], ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_3_NUMBERS_NOW: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 5);
		CMessages::AddMessageJumpQWithNumber(
			text, ScriptParams[3], ScriptParams[4], ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1, 1);
		return 0;
	}
	case COMMAND_PRINT_WITH_4_NUMBERS: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 6);
		CMessages::AddMessageWithNumber(text, ScriptParams[4], ScriptParams[5], ScriptParams[0], ScriptParams[1],
			ScriptParams[2], ScriptParams[3], -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_6_NUMBERS: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 8);
		CMessages::AddMessageWithNumber(text, ScriptParams[6], ScriptParams[7], ScriptParams[0], ScriptParams[1],
			ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5]);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_FOLLOW_CHAR_IN_FORMATION: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CPed *pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, pTargetPed);
		pPed->SetFormation((eFormation)ScriptParams[2]);
		return 0;
	}
	case COMMAND_PLAYER_MADE_PROGRESS:
		CollectParameters(&m_nIp, 1);
		CStats::ProgressMade += ScriptParams[0];
		return 0;
	case COMMAND_SET_PROGRESS_TOTAL:
		CollectParameters(&m_nIp, 1);
		CStats::TotalProgressInGame = ScriptParams[0];
		return 0;
	case COMMAND_REGISTER_JUMP_DISTANCE:
		CollectParameters(&m_nIp, 1);
		CStats::MaximumJumpDistance = MaxA(CStats::MaximumJumpDistance, GET_FLOAT_PARAM(0));
		return 0;
	case COMMAND_REGISTER_JUMP_HEIGHT:
		CollectParameters(&m_nIp, 1);
		CStats::MaximumJumpHeight = MaxA(CStats::MaximumJumpHeight, GET_FLOAT_PARAM(0));
		return 0;
	case COMMAND_REGISTER_JUMP_FLIPS:
		CollectParameters(&m_nIp, 1);
		CStats::MaximumJumpFlips = Max(CStats::MaximumJumpFlips, ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_JUMP_SPINS:
		CollectParameters(&m_nIp, 1);
		CStats::MaximumJumpSpins = Max(CStats::MaximumJumpSpins, ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_JUMP_STUNT:
		CollectParameters(&m_nIp, 1);
		CStats::BestStuntJump = Max(CStats::BestStuntJump, ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_UNIQUE_JUMP_FOUND: ++CStats::NumberOfUniqueJumpsFound; return 0;
	case COMMAND_SET_UNIQUE_JUMPS_TOTAL:
		CollectParameters(&m_nIp, 1);
		CStats::TotalNumberOfUniqueJumps = ScriptParams[0];
		return 0;
	case COMMAND_REGISTER_PASSENGER_DROPPED_OFF_TAXI: ++CStats::PassengersDroppedOffWithTaxi; return 0;
	case COMMAND_REGISTER_MONEY_MADE_TAXI:
		CollectParameters(&m_nIp, 1);
		CStats::MoneyMadeWithTaxi += ScriptParams[0];
		return 0;
	case COMMAND_REGISTER_MISSION_GIVEN: ++CStats::MissionsGiven; return 0;
	case COMMAND_REGISTER_MISSION_PASSED: {
		strncpy(missionName, (const char *)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
		CText::GetInstance()->Get(missionName);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		strncpy(CStats::LastMissionPassedName, missionName, KEY_LENGTH_IN_SCRIPT);
		++CStats::MissionsPassed;
		CStats::CheckPointReachedSuccessfully();
		CTheScripts::LastMissionPassedTime = CTimer::GetTimeInMilliseconds();
		CGameLogic::RemoveShortCutDropOffPointForMission();
		return 0;
	}
	case COMMAND_SET_CHAR_RUNNING: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bIsRunning = true;
		else
			pPed->bIsRunning = false;
		return 0;
	}
	case COMMAND_REMOVE_ALL_SCRIPT_FIRES: gFireManager.RemoveAllScriptFires(); return 0;
	case COMMAND_HAS_CHAR_BEEN_DAMAGED_BY_WEAPON: {
		CollectParameters(&m_nIp, 2);
		bResult = false;
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed) {
			if (ScriptParams[1] == WEAPONTYPE_ANYMELEE || ScriptParams[1] == WEAPONTYPE_ANYWEAPON)
				bResult = CheckDamagedWeaponType(pPed->m_lastWepDam, ScriptParams[1]) != 0;
			else if (pPed->m_lastWepDam == ScriptParams[1])
				bResult = true;
			else
				bResult = false;
		} else
			debug("HAS_CHAR_BEEN_DAMAGED_BY_WEAPON - Character doesn't exist\n");
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_HAS_CAR_BEEN_DAMAGED_BY_WEAPON: {
		CollectParameters(&m_nIp, 2);
		bResult = false;
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle) {
			if (ScriptParams[1] == WEAPONTYPE_ANYMELEE || ScriptParams[1] == WEAPONTYPE_ANYWEAPON)
				bResult = CheckDamagedWeaponType(pVehicle->m_nLastWeaponDamage, ScriptParams[1]) != 0;
			else if (pVehicle->m_nLastWeaponDamage == ScriptParams[1])
				bResult = true;
			else
				bResult = false;
		} else
			debug("HAS_CAR_BEEN_DAMAGED_BY_WEAPON - Vehicle doesn't exist\n");
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_CHARS_GROUP: {
		bResult = false;
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CPed *pLeader = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		if (pPed->m_leader == pLeader && !pPed->bWaitForLeaderToComeCloser)
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	}
	}
	return -1;
}
//@@end 700
