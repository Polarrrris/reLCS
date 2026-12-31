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
#include "ferry.h"
#include "bridge.h"
#include "worldstream.h"
#include "onscreentimer.h"
#include "frontend.h"
#include "text.h"
#include "pad.h"
extern uint8 gbDebugMenuOn PC_NAME("_ZN12CMenuManager14m_bDebugMenuOnE"),
	unk_3D8BA4 PC_NAME("gbMenuActive"); // set by SET_DEBUG_MENU_ACTIVE only
extern CVector vecFromMultiplayer; // 3dbbf0, read by command 1580 only so far
extern int32 unk_3CF0EC; // 3cf0ec, multiplayer script
void LoadScriptAnimBlock(int32 block); // 1f13b0, 1f1528, names ours: animation blocks 36 to 85
void RemoveScriptAnimBlock(int32 block);

#define METERS_PER_SECOND_TO_GAME_SPEED 0.02f

//@@1500
int8
CRunningScript::ProcessCommands1500To1599(int32 command)
{
	CVector vec;
	CPed *pPed;
	CVehicle *pVehicle;
	CObject *pObject;
	bool bResult;
	switch (command) {
	case COMMAND_DISABLE_FERRY_PATH:
		CollectParameters(&m_nIp, 1);
		CFerry::DissableFerryPath(ScriptParams[0]);
		return 0;
	case COMMAND_UNUSED_1566:
	case COMMAND_GET_MULTIPLAYER_MODE:
	case COMMAND_GET_MULTIPLAYER_TEAM_ID: return 0;
	case COMMAND_ENABLE_FERRY_PATH:
		CollectParameters(&m_nIp, 1);
		CFerry::EnableFerryPath(ScriptParams[0]);
		return 0;
	case COMMAND_GET_CLOSEST_DOCKED_FERRY: {
		CollectParameters(&m_nIp, 2);
		CFerry *ferry = CFerry::GetClosestFerry(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1));
		int32 id = -1;
		if (ferry && ferry->IsDocked())
			id = ferry->m_nFerryId;
		ScriptParams[0] = id;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_OPEN_FERRY_DOOR:
		CollectParameters(&m_nIp, 1);
		CFerry::mspInst->apFerrys[ScriptParams[0]]->OpenDoor();
		return 0;
	case COMMAND_CLOSE_FERRY_DOOR:
		CollectParameters(&m_nIp, 1);
		CFerry::mspInst->apFerrys[ScriptParams[0]]->CloseDoor();
		return 0;
	case COMMAND_IS_FERRY_DOOR_OPEN:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CFerry::mspInst->apFerrys[ScriptParams[0]]->IsDoorOpen());
		return 0;
	case COMMAND_IS_FERRY_DOOR_CLOSED:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CFerry::mspInst->apFerrys[ScriptParams[0]]->IsDoorClosed());
		return 0;
	case COMMAND_SKIP_FERRY_TO_NEXT_DOCK:
		CollectParameters(&m_nIp, 1);
		CFerry::mspInst->apFerrys[ScriptParams[0]]->SkipFerryToNextDock();
		return 0;
	case COMMAND_SET_CHAR_DROPS_WEAPONS_ON_DEATH:
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->bDoesntDropWeaponsOnDeath = ScriptParams[1] == 0;
		return 0;
	case COMMAND_IS_CHAR_DUCKING_2: {
		CollectParameters(&m_nIp, 1);
		CPed *ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		bool flag = true;
		if (!ped->bIsDucking)
			flag = false;
		UpdateCompareFlag(flag);
		return 0;
	}
	case COMMAND_GET_FERRY_BOARDING_SPACE: {
		CollectParameters(&m_nIp, 4);
		vec = CFerry::mspInst->apFerrys[ScriptParams[0]]->GetBoardingSpace(
			(CFerry::eSpaceUse)ScriptParams[1], (CFerry::eSpaceStyle)ScriptParams[2], ScriptParams[3]);
		ScriptParams[0] = *(int32 *)&vec.x;
		ScriptParams[1] = *(int32 *)&vec.y;
		StoreParameters(&m_nIp, 2);
		return 0;
	}
	case COMMAND_GET_FERRY_HEADING: {
		CollectParameters(&m_nIp, 1);
		CFerry *ferry = CFerry::mspInst->apFerrys[ScriptParams[0]];
		float heading = Atan2(-ferry->GetForward().x, ferry->GetForward().y);
		//! @bug only the first parameter is stored, the number of the ferry
		SET_FLOAT_PARAM(1, heading);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_DISABLE_FERRIES:
		CollectParameters(&m_nIp, 2);
		CFerry::mspInst->bDisabled = ScriptParams[1] != 0;
		return 0;
	case COMMAND_COMPLETE_FERRY_DOOR_MOVEMENT:
		CollectParameters(&m_nIp, 1);
		CFerry::mspInst->apFerrys[ScriptParams[0]]->CompleteDorrMovement();
		return 0;
	case COMMAND_GIVE_REMOTE_CONTROL_OF_CAR_TO_PLAYER: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->SetStatus(STATUS_PLAYER_REMOTE);
		CVehicle::bDisableRemoteDetonation = true;
		CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle = pVehicle;
		CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->RegisterReference(
			(CEntity **)&CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle);
		int32 appearance = CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->GetVehicleAppearance();
		if (appearance == VEHICLE_APPEARANCE_PLANE || appearance == VEHICLE_APPEARANCE_HELI) {
			if (ScriptParams[1] != 0)
				TheCamera.TakeControl(pVehicle, CCam::MODE_CAM_ON_A_STRING, INTERPOLATION, CAMCONTROL_SCRIPT);
			else
				TheCamera.TakeControl(pVehicle, CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_SCRIPT);
			TheCamera.SetZoomValueCamStringScript(0);
		} else {
			if (ScriptParams[1] != 0)
				TheCamera.TakeControl(pVehicle, CCam::MODE_1STPERSON, INTERPOLATION, CAMCONTROL_SCRIPT);
			else
				TheCamera.TakeControl(pVehicle, CCam::MODE_1STPERSON, JUMP_CUT, CAMCONTROL_SCRIPT);
			((CAutomobile *)pVehicle)->Damage.unk_4 = 1;
		}
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CAR);
		if (FindPlayerVehicle())
			FindPlayerVehicle()->SetCanBeDamaged(false);
		return 0;
	}
	case COMMAND_TAKE_REMOTE_CONTROL_FROM_PLAYER:
		if (FindPlayerVehicle())
			FindPlayerVehicle()->SetCanBeDamaged(true);
		CRemote::TakeRemoteControlledCarFromPlayer(false);
		CWorld::Players[CWorld::PlayerInFocus].unk_F8 = false;
		CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle = nil;
		TheCamera.Restore();
		return 0;
	case COMMAND_REGISTER_CAR_SOLD: CStats::CarsSold++; return 0;
	case COMMAND_REGISTER_MONEY_MADE_WITH_CAR_SALES:
		CollectParameters(&m_nIp, 1);
		CStats::MoneyMadeWithCarSales += ScriptParams[0];
		return 0;
	case COMMAND_SET_BRIDGE_STATE:
		CollectParameters(&m_nIp, 1);
		switch (ScriptParams[0]) {
		case 0: CBridge::ForceBridgeState(STATE_BRIDGE_LOCKED); break;
		case 1: CBridge::ForceBridgeState(STATE_BRIDGE_ALWAYS_UNLOCKED); break;
		case 2:
			if (CBridge::State == STATE_LIFT_PART_IS_DOWN || CBridge::State == STATE_BRIDGE_ALWAYS_UNLOCKED)
				CBridge::ForceBridgeState(STATE_LIFT_PART_ABOUT_TO_MOVE_UP);
			else
				CBridge::ForceBridgeState(STATE_LIFT_PART_MOVING_DOWN);
			break;
		}
		return 0;
	case COMMAND_SET_OBJECT_TURN_SPEED: {
		CollectParameters(&m_nIp, 4);
		CObject *object = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		object->m_vecTurnSpeed = CVector(GET_FLOAT_PARAM(1) * METERS_PER_SECOND_TO_GAME_SPEED,
			GET_FLOAT_PARAM(2) * METERS_PER_SECOND_TO_GAME_SPEED, GET_FLOAT_PARAM(3) * METERS_PER_SECOND_TO_GAME_SPEED);
		return 0;
	}
	case COMMAND_SET_OBJECT_MASS: {
		CollectParameters(&m_nIp, 4);
		CObject *object = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		object->m_fMass = GET_FLOAT_PARAM(1);
		object->m_fTurnMass = GET_FLOAT_PARAM(2);
		object->m_fAirResistance = GET_FLOAT_PARAM(3);
		if (object->m_fMass < 99998.0f) {
			object->bInfiniteMass = false;
			object->m_phy_flagA08 = false;
			object->bAffectedByGravity = true;
		} else {
			object->bInfiniteMass = true;
			object->m_phy_flagA08 = true;
			object->bAffectedByGravity = false;
		}
		return 0;
	}
	case COMMAND_HAS_CUTSCENE_LOADED_2: UpdateCompareFlag(CCutsceneMgr::HasLoaded()); return 0;
	case COMMAND_SET_UNIQUE_JUMPS_FOUND:
		CollectParameters(&m_nIp, 1);
		CStats::NumberOfUniqueJumpsFound = ScriptParams[0];
		return 0;
	case COMMAND_SET_COLLECTED_PACKAGES:
		CollectParameters(&m_nIp, 1);
		CWorld::Players[CWorld::PlayerInFocus].m_nCollectedPackages = ScriptParams[0];
		return 0;
	case COMMAND_REGISTER_BIKE_SOLD: CStats::BikesSold++; return 0;
	case COMMAND_REGISTER_MONEY_MADE_WITH_BIKE_SALES:
		CollectParameters(&m_nIp, 1);
		CStats::MoneyMadeWithBikeSales += ScriptParams[0];
		return 0;
	case COMMAND_REGISTER_PACKAGE_SMUGGLED: CStats::PackagesSmuggled++; return 0;
	case COMMAND_REGISTER_SMUGGLER_WASTED: CStats::SmugglersWasted++; return 0;
	case COMMAND_REGISTER_FASTEST_SMUGGLING_TIME:
		CollectParameters(&m_nIp, 1);
		CStats::RegisterFastestSmugglingTime(ScriptParams[0]);
		return 0;
	case COMMAND_SET_CHAR_EVASIVE_DIVE: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CVehicle *car = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		pPed->bRespondsToThreats = true;
		pPed->SetEvasiveDive(car, 1);
		return 0;
	}
	case COMMAND_WRECK_CAR: {
		CollectParameters(&m_nIp, 1);
		CAutomobile *car = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		car->SetStatus(STATUS_WRECKED);
		car->bRenderScorched = true;
		car->m_fHealth = 0.0f;
		car->Damage.FuckCarCompletely();
		if (car->GetModelIndex() != MI_RCBANDIT) {
			car->SetBumperDamage(CAR_BUMP_FRONT, VEHBUMPER_FRONT);
			car->SetBumperDamage(CAR_BUMP_REAR, VEHBUMPER_REAR);
			car->SetDoorDamage(CAR_BONNET, DOOR_BONNET);
			car->SetDoorDamage(CAR_BOOT, DOOR_BOOT);
			car->SetDoorDamage(CAR_DOOR_LF, DOOR_FRONT_LEFT);
			car->SetDoorDamage(CAR_DOOR_RF, DOOR_FRONT_RIGHT);
			car->SetDoorDamage(CAR_DOOR_LR, DOOR_REAR_LEFT);
			car->SetDoorDamage(CAR_DOOR_RR, DOOR_REAR_RIGHT);
		}
		car->m_fHealth = 0.0f;
		car->m_nBombTimer = 0;
		car->m_bombType = 0;
		car->bEngineOn = false;
		car->bLightsOn = false;
		car->m_bSirenOrAlarm = false;
		car->bTaxiLight = false;
		return 0;
	}
	case COMMAND_ADD_MONEY_MADE_IN_COACH:
		CollectParameters(&m_nIp, 1);
		CStats::MoneyMadeInCoach += ScriptParams[0];
		return 0;
	case COMMAND_REGISTER_MONEY_MADE_WITH_TRASH:
		CollectParameters(&m_nIp, 1);
		CStats::MoneyMadeWithTrash += ScriptParams[0];
		return 0;
	case COMMAND_REGISTER_HITMAN_KILLED: CStats::HitmenKilled++; return 0;
	case COMMAND_REGISTER_GUARDIAN_ANGEL_MISSION_PASSED: CStats::GuardianAngelMissionsPassed++; return 0;
	case COMMAND_REGISTER_GUARDIAN_ANGEL_JUSTICE_DISHED:
		CollectParameters(&m_nIp, 1);
		CStats::RegisterHighestGaurdianAngelJusticeDished(ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_BEST_BANDIT_LAP_TIME:
		CollectParameters(&m_nIp, 2);
		CStats::RegisterBestBanditLapTime(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_REGISTER_BEST_BANDIT_POSITION:
		CollectParameters(&m_nIp, 2);
		CStats::RegisterBestBanditPosition(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_REGISTER_MOST_TIME_LEFT_TRAIN_RACE:
		CollectParameters(&m_nIp, 1);
		CStats::RegisterMostTimeLeftTrainRace(ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_HIGHEST_TRAIN_CASH_EARNED:
		CollectParameters(&m_nIp, 1);
		CStats::RegisterHighestTrainCashEarned(ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_FASTEST_HELI_RACE_TIME:
		CollectParameters(&m_nIp, 1);
		CStats::RegisterFastestHeliRaceTime(ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_BEST_HELI_RACE_POSITION:
		CollectParameters(&m_nIp, 1);
		CStats::RegisterBestHeliRacePosition(ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_OUTFIT_CHANGED: CStats::OutfitChanges++; return 0;
	case COMMAND_REGISTER_STREET_RACE_FASTEST_TIME:
		CollectParameters(&m_nIp, 2);
		CStats::RegisterStreetRaceFastestTime(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_REGISTER_STREET_RACE_FASTEST_LAP:
		CollectParameters(&m_nIp, 2);
		CStats::RegisterStreetRaceFastestLap(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_REGISTER_STREET_RACE_BEST_POSITION:
		CollectParameters(&m_nIp, 2);
		CStats::RegisterStreetRaceBestPosition(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_HAS_OBJECT_BEEN_DAMAGED_BY_WEAPON: {
		CollectParameters(&m_nIp, 2);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		bResult = false;
		if (pObject) {
			if (ScriptParams[1] == WEAPONTYPE_ANYMELEE || ScriptParams[1] == WEAPONTYPE_ANYWEAPON) {
				if (CheckDamagedWeaponType(pObject->m_nLastWeaponToDamage, ScriptParams[1]))
					bResult = true;
			} else if (pObject->m_nLastWeaponToDamage == ScriptParams[1])
				bResult = true;
		} else
			debug("HAS_OBJECT_BEEN_DAMAGED_BY_WEAPON - Object doesn't exist\n");
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_CLEAR_OBJECT_LAST_WEAPON_DAMAGE:
		CollectParameters(&m_nIp, 1);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		if (pObject)
			pObject->m_nLastWeaponToDamage = -1;
		else
			debug("CLEAR_OBJECT_LAST_WEAPON_DAMAGE - pObject doesn't exist");
		return 0;
	case COMMAND_SET_CAR_TURN_SPEED:
		CollectParameters(&m_nIp, 4);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->m_vecTurnSpeed = CVector(GET_FLOAT_PARAM(1) * METERS_PER_SECOND_TO_GAME_SPEED,
			GET_FLOAT_PARAM(2) * METERS_PER_SECOND_TO_GAME_SPEED, GET_FLOAT_PARAM(3) * METERS_PER_SECOND_TO_GAME_SPEED);
		return 0;
	case COMMAND_SET_CAR_MOVE_SPEED:
		CollectParameters(&m_nIp, 4);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->m_vecMoveSpeed = CVector(GET_FLOAT_PARAM(1) * METERS_PER_SECOND_TO_GAME_SPEED,
			GET_FLOAT_PARAM(2) * METERS_PER_SECOND_TO_GAME_SPEED, GET_FLOAT_PARAM(3) * METERS_PER_SECOND_TO_GAME_SPEED);
		return 0;
	case COMMAND_SET_OBJECT_PROOFS:
		CollectParameters(&m_nIp, 6);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pObject->bBulletProof = true;
		else
			pObject->bBulletProof = false;
		if (ScriptParams[2] != 0)
			pObject->bFireProof = true;
		else
			pObject->bFireProof = false;
		if (ScriptParams[3] != 0)
			pObject->bExplosionProof = true;
		else
			pObject->bExplosionProof = false;
		if (ScriptParams[4] != 0)
			pObject->bCollisionProof = true;
		else
			pObject->bCollisionProof = false;
		if (ScriptParams[5] != 0)
			pObject->bMeleeProof = true;
		else
			pObject->bMeleeProof = false;
		return 0;
	case COMMAND_GET_FOLLOW_PED_ZOOM:
		if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED)
			ScriptParams[0] = TheCamera.PedZoomIndicator;
		else
			ScriptParams[0] = -1;
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_SET_FOLLOW_PED_ZOOM:
		CollectParameters(&m_nIp, 1);
		if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED)
			TheCamera.PedZoomIndicator = ScriptParams[0];
		return 0;
	case COMMAND_GET_CAR_ROTATION: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		vec.y = RADTODEG(Asin(pVehicle->GetForward().z));
		vec.z = RADTODEG(Atan2(-pVehicle->GetForward().x, pVehicle->GetForward().y));
		vec.x = RADTODEG(Atan2(-pVehicle->GetRight().z, pVehicle->GetUp().z));
		if (vec.x < 0.0f)
			vec.x += 360.0f;
		else if (vec.x > 360.0f)
			vec.x -= 360.0f;
		if (vec.y < 0.0f)
			vec.y += 360.0f;
		else if (vec.y > 360.0f)
			vec.y -= 360.0f;
		if (vec.z < 0.0f)
			vec.z += 360.0f;
		else if (vec.z > 360.0f)
			vec.z -= 360.0f;
		SET_VECTOR_PARAM(0, vec);
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_SET_CAR_ROTATION: {
		CollectParameters(&m_nIp, 4);
		CVehicle *car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		vec.x = DEGTORAD(GET_FLOAT_PARAM(2));
		vec.y = DEGTORAD(GET_FLOAT_PARAM(1));
		vec.z = DEGTORAD(GET_FLOAT_PARAM(3));
		car->SetRotation(vec);
		return 0;
	}
	case COMMAND_IS_DEBUG_MENU_ON:
		bResult = false;
		if (unk_3D8BA4)
			bResult = gbDebugMenuOn != 0;
		UpdateCompareFlag(bResult);
		return 0;
	case COMMAND_OPEN_VAN_REAR_DOORS:
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->ProcessOpenDoor(CAR_DOOR_RR, ANIM_STD_VAN_OPEN_DOOR_REAR_RHS, 1.0f);
		pVehicle->ProcessOpenDoor(CAR_DOOR_LR, ANIM_STD_VAN_OPEN_DOOR_REAR_LHS, 1.0f);
		return 0;
	case COMMAND_GET_CHAR_THREAT_CHAR:
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		ScriptParams[0] = 0;
		if (pPed && pPed->m_threatEntity && pPed->m_threatEntity->IsPed())
			ScriptParams[0] = CPools::GetPedPool()->GetIndex((CPed *)pPed->m_threatEntity);
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_FREEZE_PED_ZOOM_SWITCH:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			TheCamera.m_bPedZoomSwitchFrozen = true;
		else
			TheCamera.m_bPedZoomSwitchFrozen = false;
		return 0;
	case COMMAND_SET_OBJECT_RENDER_DAMAGED:
		CollectParameters(&m_nIp, 1);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		pObject->bRenderDamaged = true;
		return 0;
	case COMMAND_GET_RANDOM_CAR_OR_BIKE_IN_AREA: {
		CollectParameters(&m_nIp, 5);
		int32 i = CPools::GetVehiclePool()->GetSize();
		int32 handle = -1;
		while (i-- && handle == -1) {
			pVehicle = CPools::GetVehiclePool()->GetSlot(i);
			if (pVehicle &&
				(pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_CAR ||
					pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE) &&
				pVehicle->m_fHealth != 0.0f && (pVehicle->GetModelIndex() == ScriptParams[4] || ScriptParams[4] < 0) &&
				pVehicle->VehicleCreatedBy == RANDOM_VEHICLE &&
				pVehicle->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3)))
				handle = CPools::GetVehiclePool()->GetIndex(pVehicle);
		}
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_IS_PLAYER_CONTROL_OFF:
		if (CPad::GetPad(0)->DisablePlayerControls & PLAYERCONTROL_PLAYERINFO)
			bResult = true;
		else
			bResult = false;
		UpdateCompareFlag(bResult != false);
		return 0;
	case COMMAND_PRINT_IF_FREE: {
		uint16 *text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 2);
		CMessages::AddMessageIfFree(text, ScriptParams[0], ScriptParams[1]);
		return 0;
	}
	case COMMAND_IS_E3_BUILD:
		bResult = false;
		UpdateCompareFlag(bResult);
		return 0;
	case COMMAND_REGISTER_FERRY_DESTROYED_FLAG:
		CTheScripts::FSDestroyedFlag =
			(uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
		return 0;
	case COMMAND_CLEAR_BIG_MESSAGES:
		CMessages::ClearBigMessagesOnly();
		CHud::ClearBigMessagesExcept(2, 2);
		CGarages::MessageEndTime = CGarages::MessageStartTime;
		return 0;
	case COMMAND_DELETE_OBJECTS_IN_AREA: {
		CollectParameters(&m_nIp, 6);
		int32 i = CPools::GetObjectPool()->GetSize();
		while (i--) {
			pObject = CPools::GetObjectPool()->GetSlot(i);
			if (pObject && pObject->CanBeDeleted() &&
				pObject->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3),
					GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5))) {
				pObject->DeleteRslObject();
				CWorld::Remove(pObject);
				delete pObject;
			}
		}
		i = CPools::GetDummyPool()->GetSize();
		while (i--) {
			CDummy *dummy = CPools::GetDummyPool()->GetSlot(i);
			if (dummy && dummy->IsObject() &&
				dummy->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3),
					GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5))) {
				dummy->DeleteRslObject();
				CWorld::Remove(dummy);
				delete dummy;
			}
		}
		return 0;
	}
	case COMMAND_LOAD_MULTIPLAYER_ANIMS:
		CollectParameters(&m_nIp, 1);
		LoadScriptAnimBlock(ScriptParams[0]);
		return 0;
	case COMMAND_REMOVE_MULTIPLAYER_ANIMS:
		CollectParameters(&m_nIp, 1);
		RemoveScriptAnimBlock(ScriptParams[0]);
		return 0;
	case COMMAND_BUILD_WORLD_GEOMETRY:
		CollectParameters(&m_nIp, 1);
		bResult = false;
		UpdateCompareFlag(bResult);
		return 0;
	case COMMAND_IS_MULTIPLAYER_ACTIVE:
		bResult = false;
		UpdateCompareFlag(bResult);
		return 0;
	case COMMAND_MULTIPLAYER_SCRIPT_DONE:
		DebugPrintf("COMMAND_MULTIPLAYER_SCRIPT_DONE\n");
		unk_3CF0EC = 0;
		return 0;
	case COMMAND_IS_MULTIPLAYER_SERVER:
		bResult = false;
		UpdateCompareFlag(bResult);
		return 0;
	case COMMAND_IS_MULTIPLAYER_TEAM_GAME:
		bResult = false;
		UpdateCompareFlag(bResult);
		return 0;
	case COMMAND_IS_SHORTCUT_TAXI_ACTIVE: UpdateCompareFlag(CGameLogic::pShortCutTaxi != nil); return 0;
	case COMMAND_SET_COUNTER_COLOUR:
		CollectParameters(&m_nIp, 4);
		COnscreenTimer::ms_nextColour = CRGBA(ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3]);
		return 0;
	case COMMAND_SET_COUNTER_COLOUR2:
		CollectParameters(&m_nIp, 4);
		COnscreenTimer::ms_nextColour2 = CRGBA(ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3]);
		return 0;
	case COMMAND_REMOVE_CAR_BOOT:
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		((CAutomobile *)pVehicle)->Damage.SetDoorStatus(DOOR_BOOT, DOOR_STATUS_MISSING);
		((CAutomobile *)pVehicle)->SetDoorDamage(CAR_BOOT, DOOR_BOOT, true);
		return 0;
	case COMMAND_DRAW_ARROW_MARKER: {
		uint32 ip = m_nIp;
		intptr id = (intptr)GetPointerToScriptVariable(&ip, 0);
		static CVector lastPos(0.0f, 0.0f, 0.0f);
		CollectParameters(&m_nIp, 7);
		vec.x = GET_FLOAT_PARAM(0);
		vec.y = GET_FLOAT_PARAM(1);
		vec.z = GET_FLOAT_PARAM(2);
		if (vec.z <= MAP_Z_LOW_LIMIT)
			vec.z = CWorld::FindGroundZForCoord(vec.x, vec.y);
		float size = GET_FLOAT_PARAM(3);
		if (lastPos != vec)
			C3dMarkers::CopyMarker(id, id - 1, 1, 1);
		C3dMarkers::PlaceMarker(id, MARKERTYPE_CYLINDER, vec, size * 0.7f, ScriptParams[4], ScriptParams[5],
			ScriptParams[6], 255, 128, 0.0f, 1, nil, 100.0f, 1, 0);
		lastPos = vec;
		return 0;
	}
	case COMMAND_GET_VECTOR_FROM_MULTIPLAYER:
		SET_VECTOR_PARAM(0, vecFromMultiplayer);
		StoreParameters(&m_nIp, 3);
		return 0;
	case COMMAND_PRINT_HELP_ALWAYS: {
		CHud::mAlwaysAllowHelpText = true;
		uint16 *text = GetTextByKeyFromScript();
		CHud::SetHelpMessage(text, false, false, true);
		return 0;
	}
	case COMMAND_PRINT_HELP_FOREVER_ALWAYS: {
		CHud::mAlwaysAllowHelpText = true;
		uint16 *text = GetTextByKeyFromScript();
		CHud::SetHelpMessage(text, false, true, true);
		return 0;
	}
	case COMMAND_SWITCH_FERRY_COLLISION:
		CollectParameters(&m_nIp, 1);
		CFerry::SwitchFerryCollision(ScriptParams[0]);
		return 0;
	case COMMAND_SET_CHAR_MAX_HEALTH: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->m_fHealth = pPed->m_fMaxHealth = ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_CHAR_SHOOT_TIMER: {
		CollectParameters(&m_nIp, 2);
		CPed *ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		ped->unk_4C4 = ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_CHAR_ATTACK_TIMER: {
		CollectParameters(&m_nIp, 2);
		CPed *ped = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		ped->unk_4C8 = ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_HELI_ROTOR_FULL_SPEED:
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI)
			((CAutomobile *)pVehicle)->m_aWheelSpeed[1] = 0.22f;
		return 0;
	case COMMAND_SET_CRUSHED_CAR_REWARD:
		CollectParameters(&m_nIp, 1);
		CGarages::CrushedCarReward = ScriptParams[0];
		return 0;
	case COMMAND_SWAP_BUILDING:
		CollectParameters(&m_nIp, 2);
		WorldStream.SwapBuilding(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_STREAM_BUILDING_SWAPS: SetCompareFlag(WorldStream.StreamBuildingSwaps()); return 0;
	case COMMAND_IS_WORLD_STREAMING_COMPLETE: SetCompareFlag(WorldStream.IsStreamingComplete()); return 0;
	case COMMAND_SWAP_TO_STREAMED_SECTOR: WorldStream.SwapToStreamedSector(); return 0;
	case COMMAND_SET_CHAR_ATTACKS_PLAYER_WITH_COPS:
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->bAttacksPlayerWithCops = ScriptParams[1];
		return 0;
	case COMMAND_REGISTER_LONGEST_FACE_PLANT_DIST:
		CollectParameters(&m_nIp, 1);
		CStats::LongestFacePlantDist = MaxF(GET_FLOAT_PARAM(0), CStats::LongestFacePlantDist);
		return 0;
	case COMMAND_REGISTER_MAX_SECONDS_ON_CARNAGE_LEFT:
		CollectParameters(&m_nIp, 1);
		CStats::MaxSecondsOnCarnageLeft = Max(CStats::MaxSecondsOnCarnageLeft, ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_MAX_KILLS_ON_RC_TRIAD:
		CollectParameters(&m_nIp, 1);
		CStats::MaxKillsOnRcTriad = Max(CStats::MaxKillsOnRcTriad, ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_HIGHEST_LEVEL_SLASH_TV:
		CollectParameters(&m_nIp, 1);
		CStats::HighestLevelSlashTV = Max(CStats::HighestLevelSlashTV, ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_MONEY_EARNED_WITH_SLASH_TV:
		CollectParameters(&m_nIp, 1);
		CStats::MoneyEarnedWithSlashTV += ScriptParams[0];
		return 0;
	case COMMAND_REGISTER_KILLS_ON_SLASH_TV:
		CollectParameters(&m_nIp, 1);
		CStats::TotalKillsOnSlashTV += ScriptParams[0];
		return 0;
	}
	return -1;
}
//@@end 1500

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int32 unk_3CF0EC; // 0x3CF0EC
CVector vecFromMultiplayer; // 0x3DBBF0
