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
#include "glass.h"
void RemoveAnimBlockReference(int32 block); // 18a0f8, empty in the original; name ours
class CRopes {
public:
	static bool CreateRopeWithSwatComingDown(CVector pos);
};
class CSetPieces {
public:
	static void AddOne(uint8 type, CVector2D areaMin, CVector2D areaMax, CVector2D spawnCar1, CVector2D dirCar1,
		CVector2D spawnCar2, CVector2D dirCar2);
};
class CScrollBar {
public:
	static int32 TonightsEvent;
}; // 3cef80
extern CVector vecHunterGunPos; // 3f96c0

#define PICKUP_PLACEMENT_OFFSET 0.5f
#define PED_FIND_Z_OFFSET 5.0f
#define GAME_SPEED_TO_METERS_PER_SECOND 50.0f

#define METERS_PER_SECOND_TO_GAME_SPEED 0.02f

//@@1200
int8
CRunningScript::ProcessCommands1200To1299(int32 command)
{
	CVector offset;
	CVector result;
	char label[KEY_LENGTH_IN_SCRIPT];
	char key[KEY_LENGTH_IN_SCRIPT];
	char model[KEY_LENGTH_IN_SCRIPT];
	char onscreen_str[KEY_LENGTH_IN_SCRIPT];
	float x, y, z;
	CPed *pPed;
	CPlayerInfo *pPlayerInfo;
	CObject *pObject;
	bool bResult;
	int32 block;
	float angle;
	CVehicle *pVehicle;
	float x1, y1, z1, x2, y2, z2;
	CBaseModelInfo *pModelInfo;
	switch (command) {
	case COMMAND_IS_INT_VAR_GREATER_THAN_CONSTANT: {
		int32 *ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*ptr > ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_GREATER_THAN_CONSTANT: {
		int32 *ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*ptr > ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_CONSTANT_GREATER_THAN_INT_VAR: {
		CollectParameters(&m_nIp, 1);
		int32 *ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(ScriptParams[0] > *ptr);
		return 0;
	}
	case COMMAND_IS_CONSTANT_GREATER_THAN_INT_LVAR: {
		CollectParameters(&m_nIp, 1);
		int32 *ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(ScriptParams[0] > *ptr);
		return 0;
	}
	case COMMAND_IS_INT_VAR_GREATER_OR_EQUAL_TO_CONSTANT: {
		int32 *ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*ptr >= ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_GREATER_OR_EQUAL_TO_CONSTANT: {
		int32 *ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*ptr >= ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_CONSTANT_GREATER_OR_EQUAL_TO_INT_VAR: {
		CollectParameters(&m_nIp, 1);
		int32 *ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(ScriptParams[0] >= *ptr);
		return 0;
	}
	case COMMAND_IS_CONSTANT_GREATER_OR_EQUAL_TO_INT_LVAR: {
		CollectParameters(&m_nIp, 1);
		int32 *ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(ScriptParams[0] >= *ptr);
		return 0;
	}
	case COMMAND_GET_CHAR_WEAPON_IN_SLOT: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		ScriptParams[0] = pPed->m_weapons[ScriptParams[1] - 1].m_eWeaponType;
		ScriptParams[1] = pPed->m_weapons[ScriptParams[1] - 1].m_nAmmoTotal;
		ScriptParams[2] = CPickups::ModelForWeapon((eWeaponType)ScriptParams[0]);
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_GET_CLOSEST_STRAIGHT_ROAD: {
		CollectParameters(&m_nIp, 5);
		int node1, node2;
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		gpThePaths->FindNodePairClosestToCoors(CVector(x, y, z), PATH_CAR, &node1, &node2, &angle, GET_FLOAT_PARAM(3),
			GET_FLOAT_PARAM(4), true, true, false);
		if (node1 == -1) {
			x = 0.0f;
			SET_FLOAT_PARAM(0, x);
			SET_FLOAT_PARAM(1, x);
			SET_FLOAT_PARAM(2, x);
			SET_FLOAT_PARAM(3, x);
			SET_FLOAT_PARAM(4, x);
			SET_FLOAT_PARAM(5, x);
			SET_FLOAT_PARAM(6, x);
		} else {
			CVector pos = gpThePaths->FindNodeCoorsForScript(node1);
			ScriptParams[0] = *(int32 *)&pos.x;
			ScriptParams[1] = *(int32 *)&pos.y;
			ScriptParams[2] = *(int32 *)&pos.z;
			pos = gpThePaths->FindNodeCoorsForScript(node2);
			ScriptParams[3] = *(int32 *)&pos.x;
			ScriptParams[4] = *(int32 *)&pos.y;
			ScriptParams[5] = *(int32 *)&pos.z;
			SET_FLOAT_PARAM(6, angle);
		}
		StoreParameters(&m_nIp, 7);
		return 0;
	}
	case COMMAND_SET_CAR_FORWARD_SPEED: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		float speed = GET_FLOAT_PARAM(1) / 60.0f;
		pVehicle->m_vecMoveSpeed = pVehicle->GetForward() * speed;
		if ((pVehicle->pHandling->Flags & HANDLING_IS_HELI) && pVehicle->IsCar())
			((CAutomobile *)pVehicle)->m_aWheelSpeed[1] = 0.22f;
		return 0;
	}
	case COMMAND_SET_AREA_VISIBLE:
		CollectParameters(&m_nIp, 1);
		CGame::currArea = ScriptParams[0];
		CStreaming::RemoveBuildingsNotInArea(ScriptParams[0]);
		return 0;
	case COMMAND_SET_CUTSCENE_ANIM_TO_LOOP: {
		READ_TEXT_LABEL(key);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CCutsceneMgr::SetCutsceneAnimToLoop(key);
		return 0;
	}
	case COMMAND_MARK_CAR_AS_CONVOY_CAR: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pVehicle->bPartOfConvoy = true;
		else
			pVehicle->bPartOfConvoy = false;
		return 0;
	}
	case COMMAND_RESET_HAVOC_CAUSED_BY_PLAYER: {
		CollectParameters(&m_nIp, 1);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		pPlayerInfo->m_nHavocLevel = 0;
		return 0;
	}
	case COMMAND_GET_HAVOC_CAUSED_BY_PLAYER: {
		CollectParameters(&m_nIp, 1);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		ScriptParams[0] = pPlayerInfo->m_nHavocLevel;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_CREATE_SCRIPT_ROADBLOCK: {
		CollectParameters(&m_nIp, 6);
		x1 = GET_FLOAT_PARAM(0);
		y1 = GET_FLOAT_PARAM(1);
		z1 = GET_FLOAT_PARAM(2);
		x2 = GET_FLOAT_PARAM(3);
		y2 = GET_FLOAT_PARAM(4);
		z2 = GET_FLOAT_PARAM(5);
		CRoadBlocks::RegisterScriptRoadBlock(CVector(x1, y1, z1), CVector(x2, y2, z2));
		return 0;
	}
	case COMMAND_CLEAR_ALL_SCRIPT_ROADBLOCKS: {
		CRoadBlocks::ClearScriptRoadBlocks();
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_WALK_TO_CHAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CPed *pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING, pTargetPed);
		return 0;
	}
	case COMMAND_GET_OFFSET_FROM_CHAR_IN_WORLD_COORDS: {
		CollectParameters(&m_nIp, 4);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		offset = CVector(x, y, z);
		result = Multiply3x3(pPed->GetMatrix(), offset);
		result += pPed->GetPosition();
		ScriptParams[0] = *(int32 *)&result.x;
		ScriptParams[1] = *(int32 *)&result.y;
		ScriptParams[2] = *(int32 *)&result.z;
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_HAS_CHAR_BEEN_PHOTOGRAPHED: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		bResult = false;
		if (pPed->bHasBeenPhotographed) {
			bResult = true;
			pPed->bHasBeenPhotographed = false;
		}
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_AIM_GUN_AT_CHAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CPed *pTargetPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_AIM_GUN_AT, pTargetPed);
		return 0;
	}
	case COMMAND_SWITCH_SECURITY_CAMERA: {
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0) {
			CSpecialFX::bVideoCam = true;
			TheCamera.m_mblur.BlurType = MOTION_BLUR_SECURITY_CAM;
		} else {
			CSpecialFX::bVideoCam = false;
			TheCamera.ResetBlur();
		}
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_FLYING_VEHICLE: {
		CollectParameters(&m_nIp, 1);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		bResult = pPlayerInfo->m_pPed->bInVehicle && pPlayerInfo->m_pPed->m_pMyVehicle &&
			(pPlayerInfo->m_pPed->m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE ||
				pPlayerInfo->m_pPed->m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI);
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_ADD_SHORT_RANGE_SPRITE_BLIP_FOR_COORD: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		int id = CRadar::SetShortRangeCoordBlip(BLIP_COORD, CVector(x, y, z), 5, BLIP_DISPLAY_BOTH);
		CRadar::SetBlipSprite(id, ScriptParams[3]);
		ScriptParams[0] = id;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_ADD_MONEY_SPENT_ON_CLOTHES: CollectParameters(&m_nIp, 1); return 0;
	case COMMAND_SET_HELI_ORIENTATION: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		angle = DEGTORAD(GET_FLOAT_PARAM(1) - 90.0f);
		while (angle < 0.0f)
			angle += TWOPI;
		while (angle > TWOPI)
			angle -= TWOPI;
		((CAutomobile *)pVehicle)->SetHeliOrientation(angle);
		return 0;
	}
	case COMMAND_CLEAR_HELI_ORIENTATION: {
		CollectParameters(&m_nIp, 1);
		CAutomobile *pHeli = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pHeli->ClearHeliOrientation();
		return 0;
	}
	case COMMAND_PLANE_GOTO_COORDS: {
		CollectParameters(&m_nIp, 5);
		CAutomobile *pPlane = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pPlane->TellPlaneToGoToCoors(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), ScriptParams[4]);
		return 0;
	}
	case COMMAND_GET_NTH_CLOSEST_CAR_NODE: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		int32 node = gpThePaths->FindNthNodeClosestToCoors(
			CVector(x, y, z), PATH_CAR, 999999.9f, true, true, ScriptParams[3] - 1, false);
		CVector pos = gpThePaths->FindNodeCoorsForScript(node);
		SET_VECTOR_PARAM(0, pos);
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_GET_NTH_CLOSEST_CHAR_NODE: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		int32 node = gpThePaths->FindNthNodeClosestToCoors(
			CVector(x, y, z), PATH_PED, 999999.9f, true, true, ScriptParams[3] - 1, false);
		offset = gpThePaths->m_pathNodes[node].GetPosition();
		SET_VECTOR_PARAM(0, offset);
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_DRAW_WEAPONSHOP_CORONA: {
		CollectParameters(&m_nIp, 9);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		CCoronas::RegisterCorona((uintptr)this + m_nIp, ScriptParams[6], ScriptParams[7], ScriptParams[8], 255,
			CVector(x, y, z), -GET_FLOAT_PARAM(3), 150.0f, ScriptParams[4], ScriptParams[5], 1, 0, 0, 0.0f, false,
			0.2f);
		return 0;
	}
	case COMMAND_SET_ENABLE_RC_DETONATE_ON_CONTACT: {
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CVehicle::bDisableRemoteDetonationOnContact = false;
		else
			CVehicle::bDisableRemoteDetonationOnContact = true;
		return 0;
	}
	case COMMAND_FREEZE_CHAR_POSITION: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bIsFrozen = true;
		else
			pPed->bIsFrozen = false;
		return 0;
	}
	case COMMAND_SET_CHAR_DROWNS_IN_WATER: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bDrownsInWater = true;
		else
			pPed->bDrownsInWater = false;
		return 0;
	}
	case COMMAND_SET_OBJECT_RECORDS_COLLISIONS: {
		CollectParameters(&m_nIp, 2);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pObject->SetUseCollisionRecords(true);
		else
			pObject->SetUseCollisionRecords(false);
		return 0;
	}
	case COMMAND_HAS_OBJECT_COLLIDED_WITH_ANYTHING: {
		CollectParameters(&m_nIp, 1);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(pObject->m_nCollisionRecords != 0);
		return 0;
	}
	case COMMAND_REMOVE_RC_BUGGY: {
		CWorld::Players[CWorld::PlayerInFocus].BlowUpRCBuggy(false);
		return 0;
	}
	case COMMAND_HAS_PHOTOGRAPH_BEEN_TAKEN: {
		bResult = false;
		if (CWeapon::bPhotographHasBeenTaken) {
			CWeapon::bPhotographHasBeenTaken = false;
			bResult = true;
		}
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_GET_CHAR_ARMOUR: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		ScriptParams[0] = pPed->m_fArmour;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_HELI_STABILISER: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pVehicle->bHeliMinimumTilt = true;
		else
			pVehicle->bHeliMinimumTilt = false;
		return 0;
	}
	case COMMAND_SET_CAR_STRAIGHT_LINE_DISTANCE: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->AutoPilot.m_nSwitchDistance = ScriptParams[1];
		return 0;
	}
	case COMMAND_POP_CAR_BOOT: {
		CollectParameters(&m_nIp, 1);
		CAutomobile *pCar = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pCar->PopBoot();
		return 0;
	}
	case COMMAND_SHUT_PLAYER_UP: {
		CollectParameters(&m_nIp, 2);
		if (ScriptParams[1] != 0)
			DMAudio.ShutUpPlayerTalking(true);
		else
			DMAudio.ShutUpPlayerTalking(false);
		return 0;
	}
	case COMMAND_SET_PLAYER_MOOD: {
		CollectParameters(&m_nIp, 3);
		DMAudio.SetPlayersMood(ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	case COMMAND_REQUEST_COLLISION: {
		CollectParameters(&m_nIp, 2);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		CColStore::RequestCollision(CVector(x, y, 0.0f));
		return 0;
	}
	case COMMAND_LOCATE_OBJECT_2D:
	case COMMAND_LOCATE_OBJECT_3D: LocateObjectCommand(command, &m_nIp); return 0;
	case COMMAND_IS_OBJECT_IN_WATER: {
		CollectParameters(&m_nIp, 1);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		bResult = pObject && pObject->bIsInWater;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_OBJECT_IN_AREA_2D:
	case COMMAND_IS_OBJECT_IN_AREA_3D: ObjectInAreaCheckCommand(command, &m_nIp); return 0;
	case COMMAND_SET_CHAR_CROUCH: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1]) {
			pPed->bCrouchWhenShooting = true;
			pPed->SetDuck(ScriptParams[2], true);
		} else {
			pPed->ClearDuck(true);
			pPed->bCrouchWhenShooting = false;
		}
		return 0;
	}
	case COMMAND_SET_ZONE_CIVILIAN_CAR_INFO: {
		READ_TEXT_LABEL(label);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CollectParameters(&m_nIp, 12);
		int16 carDensities[NUM_CAR_CLASSES] = { ScriptParams[1], ScriptParams[2], ScriptParams[3], ScriptParams[4],
			ScriptParams[5], ScriptParams[6], ScriptParams[7], ScriptParams[8], ScriptParams[9] };
		int16 boatDensities[NUM_BOAT_CLASSES] = { ScriptParams[10], ScriptParams[11] };
		int zone = gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_INFO);
		if (zone < 0) {
			debug("Couldn't find INFO zone - %s\n", label);
			return 0;
		}
		while (zone >= 0) {
			gpTheZones->SetZoneCivilianCarInfo(zone, ScriptParams[0], carDensities, boatDensities);
			zone = gpTheZones->FindNextZoneByLabelAndReturnIndex(label, ZONE_INFO);
		}
		return 0;
	}
	case COMMAND_REQUEST_ANIMATION: {
		READ_TEXT_LABEL(key);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		block = CAnimManager::GetAnimationBlockIndex(key);
		if (m_bIsMissionScript)
			CStreaming::RequestAnim(block, STREAMFLAGS_SCRIPTOWNED);
		else
			CStreaming::RequestAnim(block, STREAMFLAGS_AMBIENT_SCRIPT_OWNED);
		return 0;
	}
	case COMMAND_HAS_ANIMATION_LOADED: {
		READ_TEXT_LABEL(key);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		UpdateCompareFlag(CAnimManager::GetAnimationBlock(key)->isLoaded == true);
		return 0;
	}
	case COMMAND_REMOVE_ANIMATION: {
		READ_TEXT_LABEL(key);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		block = CAnimManager::GetAnimationBlockIndex(key);
		CStreaming::RemoveAnim(block);
		RemoveAnimBlockReference(block);
		return 0;
	}
	case COMMAND_IS_CHAR_WAITING_FOR_WORLD_COLLISION: {
		CollectParameters(&m_nIp, 1);
		CEntity *pEntity = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		bool waiting = false;
		if (pEntity->bIsStaticWaitingForCollision != 0)
			waiting = true;
		UpdateCompareFlag(waiting);
		return 0;
	}
	case COMMAND_IS_CAR_WAITING_FOR_WORLD_COLLISION: {
		CollectParameters(&m_nIp, 1);
		CEntity *pEntity = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		bool waiting = false;
		if (pEntity->bIsStaticWaitingForCollision != 0)
			waiting = true;
		UpdateCompareFlag(waiting);
		return 0;
	}
	case COMMAND_SET_CHAR_SHUFFLE_INTO_DRIVERS_SEAT: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->PedShuffle();
		return 0;
	}
	case COMMAND_ATTACH_CHAR_TO_OBJECT: {
		CollectParameters(&m_nIp, 8);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
		x = GET_FLOAT_PARAM(2);
		y = GET_FLOAT_PARAM(3);
		z = GET_FLOAT_PARAM(4);
		pPed->AttachPedToEntity(
			pObject, CVector(x, y, z), ScriptParams[5], DEGTORAD(GET_FLOAT_PARAM(6)), (eWeaponType)ScriptParams[7]);
		return 0;
	}
	case COMMAND_SET_CHAR_AS_PLAYER_FRIEND: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[2] != 0)
			pPed->bIsPlayerFriend = true;
		else
			pPed->bIsPlayerFriend = false;
		return 0;
	}
	case COMMAND_DISPLAY_NTH_ONSCREEN_COUNTER_WITH_STRING: {
		uint32 var = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
		CollectParameters(&m_nIp, 2);
		uint16 *text = TheText.Get((char *)&CTheScripts::ScriptSpace[m_nIp]); // ???
		READ_TEXT_LABEL(onscreen_str);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CUserDisplay::OnscnTimer.AddCounter(var, ScriptParams[0], onscreen_str, ScriptParams[1] - 1, -1, nil, 0);
		return 0;
	}
	case COMMAND_ADD_SET_PIECE: {
		CollectParameters(&m_nIp, 13);
		float areaX1 = GET_FLOAT_PARAM(1);
		float areaY1 = GET_FLOAT_PARAM(2);
		float areaX2 = GET_FLOAT_PARAM(3);
		float areaY2 = GET_FLOAT_PARAM(4);
		float spawnX1 = GET_FLOAT_PARAM(5);
		float spawnY1 = GET_FLOAT_PARAM(6);
		x1 = GET_FLOAT_PARAM(7);
		y1 = GET_FLOAT_PARAM(8);
		float spawnX2 = GET_FLOAT_PARAM(9);
		float spawnY2 = GET_FLOAT_PARAM(10);
		x2 = GET_FLOAT_PARAM(11);
		y2 = GET_FLOAT_PARAM(12);
		CSetPieces::AddOne(ScriptParams[0], CVector2D(areaX1, areaY1), CVector2D(areaX2, areaY2),
			CVector2D(spawnX1, spawnY1), CVector2D(x1, y1), CVector2D(spawnX2, spawnY2), CVector2D(x2, y2));
		return 0;
	}
	case COMMAND_SET_EXTRA_COLOURS: {
		CollectParameters(&m_nIp, 2);
		if (ScriptParams[1] != 0)
			pTimeCycle->StartExtraColour(ScriptParams[0] - 1, true);
		else
			pTimeCycle->StartExtraColour(ScriptParams[0] - 1, false);
		return 0;
	}
	case COMMAND_CLEAR_EXTRA_COLOURS: {
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			pTimeCycle->StopExtraColour(true);
		else
			pTimeCycle->StopExtraColour(false);
		return 0;
	}
	case COMMAND_GET_WHEELIE_STATS: {
		CollectParameters(&m_nIp, 1);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		ScriptParams[0] = pPlayerInfo->m_nLastTimeCarSpentOnTwoWheels;
		SET_FLOAT_PARAM(1, pPlayerInfo->m_nLastDistanceCarTravelledOnTwoWheels);
		ScriptParams[2] = pPlayerInfo->m_nLastTimeSpentOnWheelie;
		SET_FLOAT_PARAM(3, pPlayerInfo->m_nLastDistanceTravelledOnWheelie);
		ScriptParams[4] = pPlayerInfo->m_nLastTimeSpentOnStoppie;
		SET_FLOAT_PARAM(5, pPlayerInfo->m_nLastDistanceTravelledOnStoppie);
		StoreParameters(&m_nIp, 6);
		pPlayerInfo->m_nLastTimeCarSpentOnTwoWheels = 0;
		pPlayerInfo->m_nLastDistanceCarTravelledOnTwoWheels = 0.0f;
		pPlayerInfo->m_nLastTimeSpentOnWheelie = 0;
		pPlayerInfo->m_nLastDistanceTravelledOnWheelie = 0.0f;
		pPlayerInfo->m_nLastTimeSpentOnStoppie = 0;
		pPlayerInfo->m_nLastDistanceTravelledOnStoppie = 0.0f;
		return 0;
	}
	case COMMAND_BURST_CAR_TYRE: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
			//! MAYBE: two equal branches, needed for the match
			if (ScriptParams[1] == 2)
				ScriptParams[1] = 0;
			else if (ScriptParams[1] == 3)
				ScriptParams[1] = 1;
			pVehicle->BurstTyre(ScriptParams[1], true);
		} else {
			pVehicle->BurstTyre(ScriptParams[1], true);
		}
		return 0;
	}
	case COMMAND_IS_CHAR_OBJ_NO_OBJ: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed->m_prevObjective == OBJECTIVE_NONE && pPed->m_objective == OBJECTIVE_NONE)
			bResult = true;
		else
			bResult = false;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_PLAYER_WEARING: {
		CollectParameters(&m_nIp, 1);
		READ_TEXT_LABEL(model);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		for (uint8 i = 0; i < KEY_LENGTH_IN_SCRIPT; i++) {
			if (model[i] >= 'A' && model[i] <= 'Z')
				model[i] += 'a' - 'A';
		}
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		pModelInfo = CModelInfo::GetModelInfo(pPlayerInfo->m_pPed->GetModelIndex());
		UpdateCompareFlag(CKeyGen::GetUppercaseKey(model) == pModelInfo->m_nameKey);
		return 0;
	}
	case COMMAND_SET_PLAYER_CAN_DO_DRIVE_BY: {
		CollectParameters(&m_nIp, 2);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		if (ScriptParams[1] != 0)
			pPlayerInfo->m_bDriveByAllowed = true;
		else
			pPlayerInfo->m_bDriveByAllowed = false;
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_SPRINT_TO_COORD: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		float x = GET_FLOAT_PARAM(1);
		float y = GET_FLOAT_PARAM(2);
		float z = CWorld::FindGroundZForCoord(x, y);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_SPRINT_TO_AREA, CVector(x, y, z));
		return 0;
	}
	case COMMAND_CREATE_SWAT_ROPE: {
		CollectParameters(&m_nIp, 3);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		CRopes::CreateRopeWithSwatComingDown(CVector(x, y, z));
		return 0;
	}
	case COMMAND_SET_CAR_MODEL_COMPONENTS: {
		CollectParameters(&m_nIp, 3);
		pModelInfo = CModelInfo::GetModelInfo(ScriptParams[0]);
		((CVehicleModelInfo *)pModelInfo)->SetComponentsToUse(ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	case COMMAND_SWITCH_LIFT_CAMERA: {
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CSpecialFX::bLiftCam = true;
		else
			CSpecialFX::bLiftCam = false;
		return 0;
	}
	case COMMAND_CLOSE_ALL_CAR_DOORS: {
		CollectParameters(&m_nIp, 1);
		CAutomobile *pCar = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pCar->CloseAllDoors();
		return 0;
	}
	case COMMAND_GET_DISTANCE_BETWEEN_COORDS_2D: {
		CollectParameters(&m_nIp, 4);
		x1 = GET_FLOAT_PARAM(0);
		y1 = GET_FLOAT_PARAM(1);
		x2 = GET_FLOAT_PARAM(2);
		y2 = GET_FLOAT_PARAM(3);
		CVector2D pos1(x1, y1);
		CVector2D pos2(x2, y2);
		CVector2D dist;
		dist = pos1 - pos2;
		SET_FLOAT_PARAM(0, dist.Magnitude());
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_DISTANCE_BETWEEN_COORDS_3D: {
		CollectParameters(&m_nIp, 6);
		x1 = GET_FLOAT_PARAM(0);
		y1 = GET_FLOAT_PARAM(1);
		z1 = GET_FLOAT_PARAM(2);
		x2 = GET_FLOAT_PARAM(3);
		y2 = GET_FLOAT_PARAM(4);
		z2 = GET_FLOAT_PARAM(5);
		CVector pos1, pos2, dist;
		pos1 = CVector(x1, y1, z1);
		pos2 = CVector(x2, y2, z2);
		dist = pos1 - pos2;
		SET_FLOAT_PARAM(0, dist.Magnitude());
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_POP_CAR_BOOT_USING_PHYSICS: {
		CollectParameters(&m_nIp, 1);
		CAutomobile *pCar = (CAutomobile *)CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pCar->PopBootUsingPhysics();
		return 0;
	}
	case COMMAND_IS_CHAR_LEAVING_VEHICLE_TO_DIE: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(pPed->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE);
		return 0;
	}
	case COMMAND_SORT_OUT_OBJECT_COLLISION_WITH_CAR: {
		CollectParameters(&m_nIp, 2);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		pObject->m_pCollidingEntity = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		return 0;
	}
	case COMMAND_IS_CHAR_WANDER_PATH_CLEAR: {
		CollectParameters(&m_nIp, 5);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		bResult = CWorld::IsWanderPathClear(pPed->GetPosition(), CVector(x, y, z), GET_FLOAT_PARAM(4), 4);
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_PRINT_HELP_FOREVER: {
		uint16 *text = GetTextByKeyFromScript();
		CHud::SetHelpMessage(text, false, true, true);
		if (text != CHud::gLastPrintForeverString) {
			CHud::gLastPrintForeverString = text;
			DMAudio.PlayFrontEndSound(SOUND_HUD, 0);
		}
		return 0;
	}
	}
	return -1;
}
//@@end 1200

//@@1300
int8
CRunningScript::ProcessCommands1300To1399(int32 command)
{
	CVector pos;
	float x, y, z;
	CPlayerInfo *pPlayerInfo;
	CPed *pPed;
	CVehicle *pVehicle;
	CObject *pObject;
	bool bResult;
	char key[KEY_LENGTH_IN_SCRIPT];
	char name[KEY_LENGTH_IN_SCRIPT];
	char anim[KEY_LENGTH_IN_SCRIPT];
	char unused[KEY_LENGTH_IN_SCRIPT];
	switch (command) {
	case COMMAND_SET_CHAR_CAN_BE_DAMAGED_BY_MEMBERS_OF_GANG: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		uint8 flag = 1 << ScriptParams[1];
		if (ScriptParams[2])
			pPed->m_gangFlags |= flag;
		else
			pPed->m_gangFlags &= ~flag;

		return 0;
	}
	case COMMAND_LOAD_AND_LAUNCH_MISSION_EXCLUSIVE:
	case COMMAND_REMOVE_EVERYTHING_FOR_HUGE_CUTSCENE: return 0;
	case COMMAND_CREATE_LOCKED_PROPERTY_PICKUP: {
		CollectParameters(&m_nIp, 3);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y) + PICKUP_PLACEMENT_OFFSET;
		READ_TEXT_LABEL(key);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		TheText.Get(key);
		CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		ScriptParams[0] = CPickups::GenerateNewOne(
			CVector(x, y, z), gpModelIndices->MI_PICKUP_PROPERTY, PICKUP_PROPERTY_LOCKED, 0, 0, false, key);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_CREATE_FORSALE_PROPERTY_PICKUP: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y) + PICKUP_PLACEMENT_OFFSET;
		READ_TEXT_LABEL(key);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		TheText.Get(key);
		CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		ScriptParams[0] = CPickups::GenerateNewOne(CVector(x, y, z), gpModelIndices->MI_PICKUP_PROPERTY_FORSALE,
			PICKUP_PROPERTY_FORSALE, ScriptParams[3], 0, false, key);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_FREEZE_CAR_POSITION: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0) {
			pVehicle->bIsFrozen = true;
			pVehicle->bInfiniteMass = true;
		} else {
			pVehicle->bIsFrozen = false;
			pVehicle->bInfiniteMass = false;
		}
		return 0;
	}
	case COMMAND_HAS_CHAR_BEEN_DAMAGED_BY_CHAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CPed *pTestedPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		bResult = false;
		if (pPed) {
			if (pPed->m_lastDamEntity) {
				if (pPed->m_lastDamEntity == pTestedPed)
					bResult = true;
				if (pTestedPed->bInVehicle && pPed->m_lastDamEntity == pTestedPed->m_pMyVehicle)
					bResult = true;
			}
		} else
			debug("HAS_CHAR_BEEN_DAMAGED_BY_CHAR - First character doesn't exist\n");
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_HAS_CHAR_BEEN_DAMAGED_BY_CAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		bResult = false;
		if (pPed) {
			if (pPed->m_lastDamEntity) {
				if (pPed->m_lastDamEntity == pVehicle)
					bResult = true;
			}
		} else
			debug("HAS_CHAR_BEEN_DAMAGED_BY_CAR - Character doesn't exist\n");
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_HAS_CAR_BEEN_DAMAGED_BY_CHAR: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		bResult = false;
		if (pVehicle) {
			if (pVehicle->m_pLastDamageEntity) {
				if (pVehicle->m_pLastDamageEntity == pPed)
					bResult = true;
				if (pPed->bInVehicle && pVehicle->m_pLastDamageEntity == pPed->m_pMyVehicle)
					bResult = true;
			}
		} else
			debug("HAS_CAR_BEEN_DAMAGED_BY_CHAR - Car doesn't exist\n");
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_HAS_CAR_BEEN_DAMAGED_BY_CAR: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CVehicle *pTestedVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		bResult = false;
		if (pVehicle) {
			if (pVehicle->m_pLastDamageEntity) {
				if (pVehicle->m_pLastDamageEntity == pTestedVehicle)
					bResult = true;
			}
		} else
			debug("HAS_CAR_BEEN_DAMAGED_BY_CAR - First car doesn't exist\n");
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_GET_RADIO_CHANNEL: {
		uint32 channel = DMAudio.GetRadioInCar();
		if (channel < 10 || channel == 65)
			ScriptParams[0] = channel;
		else
			ScriptParams[0] = -1;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_IS_CHAR_DROWNING_IN_WATER: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		bResult = pPed && pPed->bIsDrowning;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_DISABLE_CUTSCENE_SHADOWS: {
		CCutsceneMgr::DisableCutsceneShadows();
		return 0;
	}
	case COMMAND_HAS_GLASS_BEEN_SHATTERED_NEARBY: {
		CollectParameters(&m_nIp, 3);

		bResult = false;
		if (CGlass::HasGlassBeenShatteredAtCoors(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2)))
			bResult = true;

		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_ATTACH_CUTSCENE_OBJECT_TO_BONE: {
		CollectParameters(&m_nIp, 3);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		CCutsceneMgr::AttachObjectToBone(pObject, CPools::GetObjectPool()->GetAt(ScriptParams[1]), ScriptParams[2]);
		return 0;
	}
	case COMMAND_ATTACH_CUTSCENE_OBJECT_TO_COMPONENT: {
		CollectParameters(&m_nIp, 2);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		CObject *obj2 = CPools::GetObjectPool()->GetAt(ScriptParams[1]);

		READ_TEXT_LABEL(name);
		m_nIp += KEY_LENGTH_IN_SCRIPT;

		CCutsceneMgr::AttachObjectToFrame(pObject, obj2, name);
		return 0;
	}
	case COMMAND_SET_CHAR_STAY_IN_CAR_WHEN_JACKED: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bStayInCarOnJack = true;
		else
			pPed->bStayInCarOnJack = false;
		return 0;
	}
	case COMMAND_ADD_MONEY_SPENT_ON_WEAPONS:
		CollectParameters(&m_nIp, 1);
		CStats::MoneySpentOnWeapons(ScriptParams[0]);
		return 0;
	case COMMAND_SET_CHAR_ANSWERING_MOBILE: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1])
			pPed->SetAnswerMobile();
		else
			pPed->ClearAnswerMobile();
		return 0;
	}
	case COMMAND_SET_PLAYER_DRUNKENNESS: {
		CollectParameters(&m_nIp, 2);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		pPlayerInfo->m_pPed->m_nDrunkenness = ScriptParams[1];
		pPlayerInfo->m_pPed->m_nFadeDrunkenness = 0;
		if (pPlayerInfo->m_pPed->m_nDrunkenness == 0)
			TheCamera.ClearDrunkBlur();
		return 0;
	}
	case COMMAND_ADD_MONEY_SPENT_ON_PROPERTY:
	case COMMAND_ADD_STORES_KNOCKED_OFF:
	case COMMAND_ADD_NUMBER_OF_ASSASSINATIONS: CollectParameters(&m_nIp, 1); return 0;
	case COMMAND_ADD_PIZZAS_DELIVERED:
		CollectParameters(&m_nIp, 1);
		CStats::NumOfPizzasDelivered(ScriptParams[0]);
		return 0;
	case COMMAND_ADD_ICE_CREAMS_SOLD:
		CollectParameters(&m_nIp, 1);
		CStats::NumOfIceCreamSold(ScriptParams[0]);
		return 0;
	case COMMAND_SET_CHAR_IN_PLAYERS_GROUP_CAN_FIGHT: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bDontFight = false;
		else
			pPed->bDontFight = true;
		return 0;
	}
	case COMMAND_CLEAR_CHAR_WAIT_STATE: {
		CollectParameters(&m_nIp, 1);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->ClearWaitState();
		return 0;
	}
	case COMMAND_GET_RANDOM_CAR_OF_TYPE_IN_AREA_NO_SAVE: {
		CollectParameters(&m_nIp, 5);
		int handle = -1;
		int32 i = CPools::GetVehiclePool()->GetSize();
		while (i-- && handle == -1) {
			pVehicle = CPools::GetVehiclePool()->GetSlot(i);
			if (!pVehicle)
				continue;
			if (pVehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_CAR &&
				pVehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_BIKE)
				continue;
			if (pVehicle->GetModelIndex() != ScriptParams[4] && ScriptParams[4] >= 0)
				continue;
			if (pVehicle->VehicleCreatedBy != RANDOM_VEHICLE)
				continue;
			if (!pVehicle->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3)))
				continue;
			handle = CPools::GetVehiclePool()->GetIndex(pVehicle);
		}
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_CAN_BURST_CAR_TYRES: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pVehicle->bTyresDontBurst = false;
		else
			pVehicle->bTyresDontBurst = true;
		return 0;
	}
	case COMMAND_SET_PLAYER_AUTO_AIM: {
		CollectParameters(&m_nIp, 2);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		if (ScriptParams[1] != 0)
			pPlayerInfo->m_pPed->bDoomAim = true;
		else
			pPlayerInfo->m_pPed->bDoomAim = false;
		return 0;
	}
	case COMMAND_FIRE_HUNTER_GUN: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (CTimer::GetTimeInMilliseconds() > pVehicle->m_nGunFiringTime + 150) {
			CVector worldGunPos;
			CWeapon gun(WEAPONTYPE_HELICANNON, 5000);
			worldGunPos = vecHunterGunPos;
			worldGunPos = (pVehicle->GetMatrix() * worldGunPos) + (CTimer::GetTimeStep() * pVehicle->m_vecMoveSpeed);
			gun.FireInstantHit(pVehicle, &worldGunPos);
			gun.AddGunshell(pVehicle, worldGunPos, CVector2D(0.f, 0.1f), 0.025f);
			DMAudio.PlayOneShot(pVehicle->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.f);
			pVehicle->m_nGunFiringTime = CTimer::GetTimeInMilliseconds();
		}
		return 0;
	}
	case COMMAND_SET_PROPERTY_AS_OWNED:
		CollectParameters(&m_nIp, 1);
		CStats::AddPropertyAsOwned(ScriptParams[0]);
		return 0;
	case COMMAND_ADD_BLOOD_RING_KILLS:
		CollectParameters(&m_nIp, 1);
		CStats::AddNumBloodRingKills(ScriptParams[0]);
		return 0;
	case COMMAND_SET_LONGEST_TIME_IN_BLOOD_RING:
		CollectParameters(&m_nIp, 1);
		CStats::LongestTimeInBloodRing(ScriptParams[0]);
		return 0;
	case COMMAND_IS_PLAYER_TOUCHING_VEHICLE: {
		CollectParameters(&m_nIp, 2);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		if (pPlayerInfo->m_pPed->bInVehicle && pPlayerInfo->m_pPed->m_pMyVehicle)
			bResult = pPlayerInfo->m_pPed->m_pMyVehicle->GetHasCollidedWith(pVehicle) != false;
		else
			bResult = pPlayerInfo->m_pPed->GetHasCollidedWith(pVehicle) != false;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_CHECK_FOR_PED_MODEL_AROUND_PLAYER: {
		CollectParameters(&m_nIp, 6);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		float infX = pPlayerInfo->GetPos().x - x;
		float infY = pPlayerInfo->GetPos().y - y;
		float infZ = pPlayerInfo->GetPos().z - z;
		float supX = pPlayerInfo->GetPos().x + x;
		float supY = pPlayerInfo->GetPos().y + y;
		float supZ = pPlayerInfo->GetPos().z + z;
		int i = CPools::GetPedPool()->GetSize();
		bResult = false;
		while (i-- && !bResult) {
			pPed = CPools::GetPedPool()->GetSlot(i);
			if (!pPed)
				continue;
			if (pPed->GetModelIndex() != ScriptParams[4] && pPed->GetModelIndex() != ScriptParams[5])
				continue;
			if (pPed->IsWithinArea(infX, infY, infZ, supX, supY, supZ))
				bResult = true;
		}
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_CLEAR_CHAR_FOLLOW_PATH: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed->GetPedState() == PED_FOLLOW_PATH) {
			pPed->RestorePreviousState();
			pPed->ClearFollowPath();
		}
		return 0;
	}
	case COMMAND_SET_CHAR_CAN_BE_SHOT_IN_VEHICLE: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bCanBeShotInVehicle = true;
		else
			pPed->bCanBeShotInVehicle = false;
		return 0;
	}
	case COMMAND_ATTACH_CUTSCENE_OBJECT_TO_VEHICLE: {
		CollectParameters(&m_nIp, 2);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		CCutsceneMgr::AttachObjectToParent(pObject, CPools::GetVehiclePool()->GetAt(ScriptParams[1]));
		return 0;
	}
	case COMMAND_LOAD_MISSION_TEXT: {
		READ_TEXT_LABEL(key);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		TheText.LoadMissionText(key);
		return 0;
	}
	case COMMAND_SET_TONIGHTS_EVENT: {
		CollectParameters(&m_nIp, 1);
		CScrollBar::TonightsEvent = ScriptParams[0];
		return 0;
	}
	case COMMAND_CLEAR_CHAR_LAST_DAMAGE_ENTITY: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed)
			pPed->m_lastDamEntity = nil;
		else
			debug("CLEAR_CHAR_LAST_DAMAGE_ENTITY - Character doesn't exist");
		return 0;
	}
	case COMMAND_CLEAR_CAR_LAST_DAMAGE_ENTITY: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle)
			pVehicle->m_pLastDamageEntity = nil;
		else
			debug("CLEAR_CAR_LAST_DAMAGE_ENTITY - Vehicle doesn't exist");
		return 0;
	}
	case COMMAND_FREEZE_OBJECT_POSITION: {
		CollectParameters(&m_nIp, 2);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0) {
			pObject->bIsFrozen = true;
			pObject->bInfiniteMass = true;
		} else {
			pObject->bIsFrozen = false;
			pObject->bInfiniteMass = false;
		}
		return 0;
	}
	case COMMAND_SET_PLAYER_HAS_MET_DEBBIE_HARRY: {
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CTheScripts::bPlayerHasMetDebbieHarry = true;
		else
			CTheScripts::bPlayerHasMetDebbieHarry = false;
		return 0;
	}
	case COMMAND_SET_RIOT_INTENSITY: {
		CollectParameters(&m_nIp, 1);
		CTheScripts::RiotIntensity = ScriptParams[0];
		return 0;
	}
	case COMMAND_SET_UP_TAXI_SHORTCUT: {
		CollectParameters(&m_nIp, 8);
		{
			float x1 = GET_FLOAT_PARAM(0);
			float y1 = GET_FLOAT_PARAM(1);
			float z1 = GET_FLOAT_PARAM(2);
			float a = GET_FLOAT_PARAM(3);
			float x2 = GET_FLOAT_PARAM(4);
			float y2 = GET_FLOAT_PARAM(5);
			float z2 = GET_FLOAT_PARAM(6);
			float b = GET_FLOAT_PARAM(7);
			CGameLogic::SetUpShortCut(CVector(x1, y1, z1), a, CVector(x2, y2, z2), b);
		}
		return 0;
	}
	case COMMAND_CLEAR_TAXI_SHORTCUT:
		CGameLogic::ClearShortCut();
		CGameLogic::RemoveShortCutDropOffPointForMission();
		return 0;
	case COMMAND_ADD_PORN_LEAFLET_TO_RUBBISH:
		CollectParameters(&m_nIp, 1);
		CStats::PamphletMissionPassed = ScriptParams[0];
		return 0;
	case COMMAND_CREATE_CLOTHES_PICKUP: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y) + PICKUP_PLACEMENT_OFFSET;
		CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		ScriptParams[0] = CPickups::GenerateNewOne(
			CVector(x, y, z), gpModelIndices->MI_PICKUP_CLOTHES, PICKUP_ON_STREET, ScriptParams[3], 0, false, nil);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_MAKE_PLAYER_FIRE_PROOF: {
		CollectParameters(&m_nIp, 2);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		if (ScriptParams[1] != 0)
			pPlayerInfo->m_bFireproof = true;
		else
			pPlayerInfo->m_bFireproof = false;
		return 0;
	}
	case COMMAND_INCREASE_PLAYER_MAX_HEALTH: {
		CollectParameters(&m_nIp, 2);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		pPlayerInfo->m_nMaxHealth += ScriptParams[1];
		pPlayerInfo->m_pPed->m_fHealth = pPlayerInfo->m_nMaxHealth;
		CHud::m_ItemToFlash = ITEM_HEALTH;
		return 0;
	}
	case COMMAND_INCREASE_PLAYER_MAX_ARMOUR: {
		CollectParameters(&m_nIp, 2);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		pPlayerInfo->m_nMaxArmour += ScriptParams[1];
		pPlayerInfo->m_pPed->m_fArmour = pPlayerInfo->m_nMaxArmour;
		CHud::m_ItemToFlash = ITEM_ARMOUR;
		return 0;
	}
	case COMMAND_CREATE_RANDOM_CHAR_AS_DRIVER: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pPed = CPopulation::AddPedInCar(pVehicle, true);
		pPed->CharCreatedBy = MISSION_CHAR;
		pPed->bRespondsToThreats = false;
		pPed->bAllowMedicsToReviveMe = false;
		pPed->bIsPlayerFriend = false;
		if (pVehicle->bIsBus)
			pPed->bRenderPedInCar = false;
		pos = pVehicle->GetPosition();
		pPed->SetPedState(PED_DRIVING);
		pVehicle->pDriver = pPed;
		pVehicle->pDriver->RegisterReference((CEntity **)&pVehicle->pDriver);
		pPed->m_pMyVehicle = pVehicle;
		pPed->m_pMyVehicle->RegisterReference((CEntity **)&pPed->m_pMyVehicle);
		pPed->bInVehicle = true;
		pVehicle->SetStatus(STATUS_PHYSICS);
		if (pVehicle->m_vehType != VEHICLE_TYPE_BOAT)
			pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
		pVehicle->bEngineOn = true;
		pPed->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
		CPopulation::ms_nTotalMissionPeds++;
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
		StoreParameters(&m_nIp, 1);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_CREATE_RANDOM_CHAR_AS_PASSENGER: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pPed = CPopulation::AddPedInCar(pVehicle, false);
		pPed->CharCreatedBy = MISSION_CHAR;
		pPed->bRespondsToThreats = false;
		pPed->bAllowMedicsToReviveMe = false;
		pPed->bIsPlayerFriend = false;
		if (pVehicle->bIsBus)
			pPed->bRenderPedInCar = false;
		pos = pVehicle->GetPosition();
		CPopulation::ms_nTotalMissionPeds++;
		pPed->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
		if (ScriptParams[1] < 0)
			pVehicle->AddPassenger(pPed);
		else
			pVehicle->AddPassenger(pPed, ScriptParams[1]);

		pPed->m_pMyVehicle = pVehicle;
		pPed->m_pMyVehicle->RegisterReference((CEntity **)&pPed->m_pMyVehicle);
		pPed->bInVehicle = true;
		pPed->SetPedState(PED_DRIVING);
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
		StoreParameters(&m_nIp, 1);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_SET_CHAR_IGNORE_THREATS_BEHIND_OBJECTS: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bIgnoreThreatsBehindObjects = true;
		else
			pPed->bIgnoreThreatsBehindObjects = false;
		return 0;
	}
	case COMMAND_ENSURE_PLAYER_HAS_DRIVE_BY_WEAPON: {
		CollectParameters(&m_nIp, 2);
		pPlayerInfo = &CWorld::Players[ScriptParams[0]];
		if (pPlayerInfo->m_pPed->bInVehicle) {
			if (pPlayerInfo->m_pPed->m_weapons[WEAPONSLOT_SUBMACHINEGUN].m_eWeaponType) {
				if (pPlayerInfo->m_pPed->m_weapons[WEAPONSLOT_SUBMACHINEGUN].m_nAmmoTotal < ScriptParams[1])
					pPlayerInfo->m_pPed->SetAmmo(
						pPlayerInfo->m_pPed->m_weapons[WEAPONSLOT_SUBMACHINEGUN].m_eWeaponType, ScriptParams[1]);
			} else {
				pPlayerInfo->m_pPed->GiveWeapon(WEAPONTYPE_UZI, ScriptParams[1], true);
				if (pPlayerInfo->m_pPed->m_storedWeapon == WEAPONTYPE_UNIDENTIFIED)
					pPlayerInfo->m_pPed->m_storedWeapon = pPlayerInfo->m_pPed->GetWeapon()->m_eWeaponType;
				pPlayerInfo->m_pPed->SetCurrentWeapon(WEAPONTYPE_UZI);
			}
		}
		return 0;
	}
	case COMMAND_MAKE_HELI_COME_CRASHING_DOWN: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		((CAutomobile *)pVehicle)->bHeliDestroyed = true;
		return 0;
	}
	case COMMAND_ADD_EXPLOSION_NO_SOUND: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		CExplosion::AddExplosion(nil, nil, (eExplosionType)ScriptParams[3], CVector(x, y, z), 0, false, true, false);
		return 0;
	}
	case COMMAND_SET_OBJECT_AREA_VISIBLE: {
		CollectParameters(&m_nIp, 2);
		CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		pObject->m_area = ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_CHAR_NEVER_TARGETTED: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bNeverEverTargetThisPed = true;
		else
			pPed->bNeverEverTargetThisPed = false;
		return 0;
	}
	case COMMAND_LOAD_UNCOMPRESSED_ANIM: {
		READ_TEXT_LABEL(anim);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CCutsceneMgr::LoadAnimationUncompressed(anim);
		return 0;
	}
	case COMMAND_WAS_CUTSCENE_SKIPPED: {
		UpdateCompareFlag(CCutsceneMgr::WasCutsceneSkipped());
		return 0;
	}
	case COMMAND_SET_CHAR_CROUCH_WHEN_THREATENED: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bCrouchWhenScared = true;
		else
			pPed->bCrouchWhenScared = false;
		return 0;
	}
	case COMMAND_IS_CHAR_IN_ANY_POLICE_VEHICLE: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		bResult = pPed->bInVehicle && pPed->m_pMyVehicle && pPed->m_pMyVehicle->IsLawEnforcementVehicle() &&
			pPed->m_pMyVehicle->GetModelIndex() != MI_PREDATOR;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_DOES_CHAR_EXIST:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CPools::GetPedPool()->GetAt(ScriptParams[0]) != 0);
		return 0;
	case COMMAND_DOES_VEHICLE_EXIST: {
		CollectParameters(&m_nIp, 1);
		bResult = false;
#ifdef LCS_LIBRW // with the reserve of pools.h
		if (CPools::GetVehiclePool()->GetAt(ScriptParams[0]) && (ScriptParams[0] >> 8) >= 1 &&
			(ScriptParams[0] >> 8) < CPools::GetVehiclePool()->GetSize())
#else
		if (CPools::GetVehiclePool()->GetAt(ScriptParams[0]) && (uint32)((ScriptParams[0] >> 8) - 1) < 69)
#endif
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_ADD_SHORT_RANGE_SPRITE_BLIP_FOR_CONTACT_POINT: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		int id = CRadar::SetShortRangeCoordBlip(BLIP_CONTACT_POINT, CVector(x, y, z), 2, BLIP_DISPLAY_BOTH);
		CRadar::SetBlipSprite(id, ScriptParams[3]);
		ScriptParams[0] = id;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_IS_CHAR_STUCK: {
		CollectParameters(&m_nIp, 1);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(pPed->m_nWaitState == WAITSTATE_STUCK);
		return 0;
	}
	case COMMAND_SET_ALL_TAXIS_HAVE_NITRO: {
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CVehicle::bAllTaxisHaveNitro = true;
		else
			CVehicle::bAllTaxisHaveNitro = false;
		return 0;
	}
	case COMMAND_SET_CHAR_STOP_SHOOT_DONT_SEEK_ENTITY: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1]) {
			pPed->SetStayInSamePlace(true);
			pPed->bStopAndShoot = true;
			pPed->SetLastPedState(PED_NONE);
		} else {
			pPed->SetStayInSamePlace(false);
			pPed->bStopAndShoot = false;
			pPed->SetLastPedState(PED_NONE);
		}
		return 0;
	}
	case COMMAND_FREEZE_CAR_POSITION_AND_DONT_LOAD_COLLISION: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1]) {
			pVehicle->bIsFrozen = true;
			pVehicle->bInfiniteMass = true;
			if (m_bIsMissionScript) {
				CWorld::Remove(pVehicle);
				pVehicle->bIsStaticWaitingForCollision = true;
				CWorld::Add(pVehicle);
			}
		} else {
			pVehicle->bIsFrozen = false;
			pVehicle->bInfiniteMass = false;
		}
		return 0;
	}
	}
	return -1;
}
//@@end 1300

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int32 CScrollBar::TonightsEvent; // 0x3CEF80
