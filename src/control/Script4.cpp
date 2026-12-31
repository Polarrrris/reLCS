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
#include "carai.h"
#include "explosion.h"
#include "stats.h"
#include "ped.h"
#include "pathfind.h"
#include "fire.h"
#include "pickups.h"
#include "garages.h"
#include "darkel.h"
#include "pointlights.h"
#include "modelindices.h"
#include "handling.h"
#include "pedtype.h"
#include "gamelogic.h"
#include "playerinfo.h"
#include "phones.h"
#include "wanted.h"
#include "vehicle.h"
#include "object.h"
#include "weapon.h"
#include "radar.h"
#include "particle.h"
#include "game.h"
#include "cranes.h"
#include "render.h"
#include "bulletinfo.h"
#include "general.h"
#include "3dmarkers.h"
#include "rubbish.h"
#include "particleobject.h"
#include "statlines.h"

#define PICKUP_PLACEMENT_OFFSET 0.5f
#define PED_FIND_Z_OFFSET 5.0f
#define GAME_SPEED_TO_METERS_PER_SECOND 50.0f

#define METERS_PER_SECOND_TO_GAME_SPEED 0.02f

//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
CheckObjectDamaged(CObject *pObject, bool &bResult) // name ours
{
	if (pObject->bIsVisible == true && pObject->bRenderDamaged == false)
		bResult = false;
	else
		bResult = true;
}

//@@800
int8
CRunningScript::ProcessCommands800To899(int32 command)
{
	char zone[KEY_LENGTH_IN_SCRIPT];
	CVector pos;
	char name[KEY_LENGTH_IN_SCRIPT];
	CVector playerPos;
	CZoneInfo zoneinfo;
	CRGBA color;
	CVector min, max;
	CMatrix tmp_matrix;
	CVector cp1, cp2, cp3, cp4;
	CPlayerInfo *pPlayer;
	CPed *pPed;
	CVehicle *pVehicle;
	CObject *pObject;
	uint16 *text;
	int32 handle;
	int32 i;
	float infX, infY, infZ, supX, supY, supZ;
	float x, y, z;
	bool bResult;
	int16 collisions;
	switch (command) {
	case COMMAND_IS_CHAR_IN_PLAYERS_GROUP: {
		bResult = false;
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		if (pPed->m_leader == pPlayer->m_pPed) {
			if (!pPed->bWaitForLeaderToComeCloser)
				bResult = true;
		}
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_EXPLODE_CHAR_HEAD: {
		CollectParameters(&m_nIp, 1);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->InflictDamage(nil, WEAPONTYPE_SNIPERRIFLE, 1000.0f, PEDPIECE_HEAD, 0);
		return 0;
	}
	case COMMAND_EXPLODE_PLAYER_HEAD: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		pPlayer->m_pPed->InflictDamage(nil, WEAPONTYPE_SNIPERRIFLE, 1000.0f, PEDPIECE_HEAD, 0);
		return 0;
	}
	case COMMAND_ANCHOR_BOAT: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			((CBoat *)pVehicle)->m_bIsAnchored = true;
		else
			((CBoat *)pVehicle)->m_bIsAnchored = false;
		return 0;
	}
	case COMMAND_SET_ZONE_GROUP: {
		READ_TEXT_LABEL(zone);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CollectParameters(&m_nIp, 2);
		int zone_id = gpTheZones->FindZoneByLabelAndReturnIndex(zone, ZONE_INFO);
		if (zone_id < 0) {
			debug("Couldn't find INFO zone - %s\n", zone);
			return 0;
		}
		while (zone_id >= 0) {
			gpTheZones->SetPedGroup(zone_id, ScriptParams[0], ScriptParams[1]);
			zone_id = gpTheZones->FindNextZoneByLabelAndReturnIndex(zone, ZONE_INFO);
		}
		return 0;
	}
	case COMMAND_START_CAR_FIRE: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pos = pVehicle->GetPosition();
		ScriptParams[0] = gFireManager.StartScriptFire(pos, pVehicle, 0.8f, 1);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_START_CHAR_FIRE: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pos = pPed->GetPosition();
		ScriptParams[0] = gFireManager.StartScriptFire(pos, pPed, 0.8f, 1);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_RANDOM_CAR_OF_TYPE_IN_AREA: {
		CollectParameters(&m_nIp, 5);
		int32 handle = -1;
		int32 i = CPools::GetVehiclePool()->GetSize();
		while (i-- && handle == -1) {
			pVehicle = CPools::GetVehiclePool()->GetSlot(i);
			if (!pVehicle)
				continue;
			if (pVehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_CAR &&
				pVehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_BIKE)
				continue;
			if (pVehicle->bIsLawEnforcer)
				continue;
			if (pVehicle->GetModelIndex() != ScriptParams[4] && ScriptParams[4] >= 0)
				continue;
			uint8 createdBy = pVehicle->VehicleCreatedBy;
			if (createdBy != RANDOM_VEHICLE)
				continue;
			if (!pVehicle->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3)))
				continue;
			handle = CPools::GetVehiclePool()->GetIndex(pVehicle);
			createdBy = MISSION_VEHICLE; // through the local, inferred: the constant is not shared with
											// VEHICLE_APPEARANCE_BIKE in the original
			pVehicle->VehicleCreatedBy = createdBy;
			++CCarCtrl::NumMissionCars;
			--CCarCtrl::NumRandomCars;
			if (m_bIsMissionScript)
				CTheScripts::MissionCleanUp.AddEntityToList(handle, CLEANUP_CAR);
		}
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_HAS_RESPRAY_HAPPENED: {
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CGarages::HasResprayHappened(ScriptParams[0]));
		return 0;
	}
	case COMMAND_SET_CAMERA_ZOOM: {
		CollectParameters(&m_nIp, 1);
		if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED)
			TheCamera.SetZoomValueFollowPedScript(ScriptParams[0]);
		else if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING)
			TheCamera.SetZoomValueCamStringScript(ScriptParams[0]);
		return 0;
	}
	case COMMAND_CREATE_PICKUP_WITH_AMMO: {
		CollectParameters(&m_nIp, 6);
		int32 model = ScriptParams[0];
		if (model < 0) {
			i = -model;
			model = CTheScripts::UsedObjectArray[i].index;
		}
		x = GET_FLOAT_PARAM(3);
		y = GET_FLOAT_PARAM(4);
		z = GET_FLOAT_PARAM(5);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y) + PICKUP_PLACEMENT_OFFSET;
		CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		ScriptParams[0] =
			CPickups::GenerateNewOne(CVector(x, y, z), model, ScriptParams[1], ScriptParams[2], 0, false, nil);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_CAR_RAM_CAR: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CVehicle *pTarget = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		CCarAI::TellCarToRamOtherCar(pVehicle, pTarget);
		return 0;
	}
	case COMMAND_SET_PLAYER_NEVER_GETS_TIRED: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (ScriptParams[1] != 0)
			pPlayer->m_bInfiniteSprint = true;
		else
			pPlayer->m_bInfiniteSprint = false;
		return 0;
	}
	case COMMAND_SET_PLAYER_FAST_RELOAD: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (ScriptParams[1] != 0)
			pPlayer->m_bFastReload = true;
		else
			pPlayer->m_bFastReload = false;
		return 0;
	}
	case COMMAND_SET_CHAR_BLEEDING: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bPedIsBleeding = true;
		else
			pPed->bPedIsBleeding = false;
		return 0;
	}
	case COMMAND_SET_CAR_BIG_WHEELS: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CAutomobile *pCar = (CAutomobile *)pVehicle;
		if (ScriptParams[1] != 0)
			pCar->bBigWheels = true;
		else
			pCar->bBigWheels = false;
		return 0;
	}
	case COMMAND_SET_FREE_RESPRAYS:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CGarages::SetFreeResprays(true);
		else
			CGarages::SetFreeResprays(false);
		return 0;
	case COMMAND_SET_PLAYER_VISIBLE: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (ScriptParams[1] != 0)
			pPlayer->m_pPed->bIsVisible = true;
		else
			pPlayer->m_pPed->bIsVisible = false;
		return 0;
	}
	case COMMAND_SET_CHAR_VISIBLE: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bIsVisible = true;
		else
			pPed->bIsVisible = false;
		return 0;
	}
	case COMMAND_SET_CAR_VISIBLE: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pVehicle->bIsVisible = true;
		else
			pVehicle->bIsVisible = false;
		return 0;
	}
	case COMMAND_IS_AREA_OCCUPIED: {
		CollectParameters(&m_nIp, 11);
		infX = GET_FLOAT_PARAM(0);
		infY = GET_FLOAT_PARAM(1);
		infZ = GET_FLOAT_PARAM(2);
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		supZ = GET_FLOAT_PARAM(5);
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
		CWorld::FindObjectsIntersectingCube(CVector(infX, infY, infZ), CVector(supX, supY, supZ), &collisions, 2, nil,
			!!ScriptParams[6], !!ScriptParams[7], !!ScriptParams[8], !!ScriptParams[9], !!ScriptParams[10]);
		UpdateCompareFlag(collisions > 0);
		return 0;
	}
	case COMMAND_DISPLAY_TEXT: {
		CollectParameters(&m_nIp, 2);
		text = TheText.Get((const char *)&CTheScripts::ScriptSpace[m_nIp]);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtX = GET_FLOAT_PARAM(0);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtY = GET_FLOAT_PARAM(1);
		int32 len = 0;
		while (text[len])
			len++;
		int32 i;
		for (i = 0; i < len; i++)
			CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_Text[i] = text[i];
		for (; i < SCRIPT_TEXT_MAX_LENGTH; i++)
			CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_Text[i] = 0;
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		++CTheScripts::NumberOfIntroTextLinesThisFrame;
		return 0;
	}
	case COMMAND_SET_TEXT_SCALE: {
		CollectParameters(&m_nIp, 2);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fScaleX = GET_FLOAT_PARAM(0);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fScaleY = GET_FLOAT_PARAM(1);
		return 0;
	}
	case COMMAND_SET_TEXT_COLOUR: {
		CollectParameters(&m_nIp, 4);
		color = CRGBA(ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3]);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_sColor = color;
		return 0;
	}
	case COMMAND_SET_TEXT_JUSTIFY: {
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bJustify = true;
		else
			CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bJustify = false;
		return 0;
	}
	case COMMAND_SET_TEXT_CENTRE: {
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bCentered = true;
		else
			CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bCentered = false;
		return 0;
	}
	case COMMAND_SET_TEXT_WRAPX: {
		CollectParameters(&m_nIp, 1);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fWrapX = GET_FLOAT_PARAM(0);
		return 0;
	}
	case COMMAND_SET_TEXT_BACKGROUND: {
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bBackground = true;
		else
			CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bBackground = false;
		return 0;
	}
	case COMMAND_SET_TEXT_PROPORTIONAL: {
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bTextProportional = true;
		else
			CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bTextProportional = false;
		return 0;
	}
	case COMMAND_INDUSTRIAL_PASSED:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CStats::IndustrialPassed = true;
		else
			CStats::IndustrialPassed = false;
		return 0;
	case COMMAND_COMMERCIAL_PASSED:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CStats::CommercialPassed = true;
		else
			CStats::CommercialPassed = false;
		return 0;
	case COMMAND_SUBURBAN_PASSED:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CStats::SuburbanPassed = true;
		else
			CStats::SuburbanPassed = false;
		return 0;
	case COMMAND_ROTATE_OBJECT: {
		CollectParameters(&m_nIp, 4);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		float heading = RADTODEG(pObject->GetForward().Heading());
		if (heading < 0.0f)
			heading += 360.0f;
		bResult = false;
		float target = GET_FLOAT_PARAM(1);
		float step = GET_FLOAT_PARAM(2);
		if (heading == target)
			bResult = true;
		else {
			float angleClockwise = target - heading;
			float angleCounterclockwise = heading - target;
			if (angleClockwise < 0.0f)
				angleClockwise += 360.0f;
			if (angleCounterclockwise < 0.0f)
				angleCounterclockwise += 360.0f;
			if (angleClockwise < angleCounterclockwise) {
				if (angleClockwise < step)
					heading = target;
				else
					heading += step;
			} else {
				if (angleCounterclockwise < step)
					heading = target;
				else
					heading -= step;
			}
			bool obstacleInPath = false;
			if (ScriptParams[3] != 0) {
				pos = pObject->GetPosition();
				tmp_matrix.SetRotateZ(DEGTORAD(heading));
				tmp_matrix.Translate(pos.x, pos.y, pos.z);
				min = pObject->GetColModel()->boundingBox.min;
				max = pObject->GetColModel()->boundingBox.max;
				cp1 = CVector(min.x, min.y, min.z);
				cp2 = CVector(max.x, min.y, max.z);
				cp3 = CVector(max.x, max.y, min.z);
				cp4 = CVector(min.x, max.y, max.z);
				cp1 = tmp_matrix * cp1;
				cp2 = tmp_matrix * cp2;
				cp3 = tmp_matrix * cp3;
				cp4 = tmp_matrix * cp4;
				infX = FMin(FMin(FMin(cp1.x, cp2.x), cp3.x), cp4.x);
				supX = FMax(FMax(FMax(cp1.x, cp2.x), cp3.x), cp4.x);
				infY = FMin(FMin(FMin(cp1.y, cp2.y), cp3.y), cp4.y);
				supY = FMax(FMax(FMax(cp1.y, cp2.y), cp3.y), cp4.y);
				CWorld::FindObjectsIntersectingAngledCollisionBox(pObject->GetColModel()->boundingBox, tmp_matrix, pos,
					infX, infY, supX, supY, &collisions, 2, nil, false, true, true, false, false);
				if (collisions > 0)
					obstacleInPath = true;
			}
			if (obstacleInPath)
				bResult = true;
			else {
				pObject->SetHeading(DEGTORAD(heading));
				pObject->UpdateRW();
				pObject->UpdateRslNode();
				if (heading == target)
					bResult = true;
			}
		}
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_SLIDE_OBJECT: {
		CollectParameters(&m_nIp, 8);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		float targetX = GET_FLOAT_PARAM(1);
		float targetY = GET_FLOAT_PARAM(2);
		float targetZ = GET_FLOAT_PARAM(3);
		pos = pObject->GetPosition();
		if (pos.x == targetX && pos.y == targetY && pos.z == targetZ)
			bResult = true;
		else {
			float diffX = pos.x - targetX;
			float diffY = pos.y - targetY;
			float diffZ = pos.z - targetZ;
			float slideX = GET_FLOAT_PARAM(4);
			float slideY = GET_FLOAT_PARAM(5);
			float slideZ = GET_FLOAT_PARAM(6);
			if (diffX >= 0.0f) {
				if (slideX < diffX)
					pos.x -= slideX;
				else
					pos.x = targetX;
			} else {
				diffX = -diffX;
				if (slideX < diffX)
					pos.x += slideX;
				else
					pos.x = targetX;
			}
			if (diffY >= 0.0f) {
				if (slideY < diffY)
					pos.y -= slideY;
				else
					pos.y = targetY;
			} else {
				diffY = -diffY;
				if (slideY < diffY)
					pos.y += slideY;
				else
					pos.y = targetY;
			}
			if (diffZ >= 0.0f) {
				if (slideZ < diffZ)
					pos.z -= slideZ;
				else
					pos.z = targetZ;
			} else {
				diffZ = -diffZ;
				if (slideZ < diffZ)
					pos.z += slideZ;
				else
					pos.z = targetZ;
			}
			bool obstacleInPath = false;
			if (ScriptParams[7] != 0) {
				tmp_matrix = *pObject;
				tmp_matrix.px = pos.x;
				tmp_matrix.py = pos.y;
				tmp_matrix.pz = pos.z;
				min = pObject->GetColModel()->boundingBox.min;
				max = pObject->GetColModel()->boundingBox.max;
				cp1 = CVector(min.x, min.y, min.z);
				cp2 = CVector(max.x, min.y, max.z);
				cp3 = CVector(max.x, max.y, min.z);
				cp4 = CVector(min.x, max.y, max.z);
				cp1 = tmp_matrix * cp1;
				cp2 = tmp_matrix * cp2;
				cp3 = tmp_matrix * cp3;
				cp4 = tmp_matrix * cp4;
				infX = FMin(FMin(FMin(cp1.x, cp2.x), cp3.x), cp4.x);
				supX = FMax(FMax(FMax(cp1.x, cp2.x), cp3.x), cp4.x);
				infY = FMin(FMin(FMin(cp1.y, cp2.y), cp3.y), cp4.y);
				supY = FMax(FMax(FMax(cp1.y, cp2.y), cp3.y), cp4.y);
				CWorld::FindObjectsIntersectingAngledCollisionBox(pObject->GetColModel()->boundingBox, tmp_matrix, pos,
					infX, infY, supX, supY, &collisions, 2, nil, false, true, true, false, false);
				if (collisions > 0)
					obstacleInPath = true;
			}
			if (obstacleInPath)
				bResult = true;
			else {
				bResult = false;
				pObject->Teleport(pos);
				if (pos.x == targetX && pos.y == targetY && pos.z == targetZ)
					bResult = true;
			}
		}
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_REMOVE_CHAR_ELEGANTLY: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed && pPed->CharCreatedBy == MISSION_CHAR) {
			if (pPed->bInVehicle && pPed->m_pMyVehicle)
				CTheScripts::RemoveThisPed(pPed);
			else {
				pPed->CharCreatedBy = RANDOM_CHAR;
				pPed->SetRespondsToThreats(true);
				pPed->bScriptObjectiveCompleted = false;
				pPed->ClearLeader();
				--CPopulation::ms_nTotalMissionPeds;
				pPed->bFadeOut = true;
				CWorld::RemoveReferencesToDeletedObject(pPed);
			}
		}
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_SET_CHAR_STAY_IN_SAME_PLACE: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->SetStayInSamePlace(true);
		else
			pPed->SetStayInSamePlace(false);
		return 0;
	}
	case COMMAND_UNDRESS_CHAR: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		READ_TEXT_LABEL(name);
		for (uint8 i = 0; i < KEY_LENGTH_IN_SCRIPT; i++) {
			if (name[i] >= 'A' && name[i] <= 'Z')
				name[i] += 'a' - 'A';
		}
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		pPed->Undress(name);
		return 0;
	}
	case COMMAND_DRESS_CHAR: {
		CollectParameters(&m_nIp, 1);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->Dress();
		return 0;
	}
	case COMMAND_IS_EXPLOSION_IN_AREA: {
		CollectParameters(&m_nIp, 7);
		infX = GET_FLOAT_PARAM(1);
		infY = GET_FLOAT_PARAM(2);
		infZ = GET_FLOAT_PARAM(3);
		supX = GET_FLOAT_PARAM(4);
		supY = GET_FLOAT_PARAM(5);
		supZ = GET_FLOAT_PARAM(6);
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
		UpdateCompareFlag(
			CExplosion::TestForExplosionInArea((eExplosionType)ScriptParams[0], infX, supX, infY, supY, infZ, supZ));
		return 0;
	}
	case COMMAND_PLACE_OBJECT_RELATIVE_TO_CAR: {
		CollectParameters(&m_nIp, 5);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		x = GET_FLOAT_PARAM(2);
		y = GET_FLOAT_PARAM(3);
		z = GET_FLOAT_PARAM(4);
		CPhysical::PlacePhysicalRelativeToOtherPhysical(pVehicle, pObject, CVector(x, y, z));
		return 0;
	}
	case COMMAND_MAKE_OBJECT_TARGETTABLE: {
		CollectParameters(&m_nIp, 1);
		CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		CPlayerPed *pPlayerPed = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
		pPlayerPed->MakeObjectTargettable(ScriptParams[0]);
		return 0;
	}
	case COMMAND_ADD_ARMOUR_TO_PLAYER: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		pPlayer->m_pPed->m_fArmour += ScriptParams[1];
		pPlayer->m_pPed->m_fArmour = MinOp((float)pPlayer->m_nMaxArmour, pPlayer->m_pPed->m_fArmour);
		pPlayer->m_pPed->m_fArmour = FMax(0.0f, pPlayer->m_pPed->m_fArmour);
		return 0;
	}
	case COMMAND_ADD_ARMOUR_TO_CHAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->m_fArmour = FMax(0.0f, FMin(100.0f, pPed->m_fArmour + ScriptParams[1]));
		return 0;
	}
	case COMMAND_OPEN_GARAGE: {
		CollectParameters(&m_nIp, 1);
		CGarages::aGarages[ScriptParams[0]].OpenThisGarage();
		return 0;
	}
	case COMMAND_CLOSE_GARAGE: {
		CollectParameters(&m_nIp, 1);
		CGarages::aGarages[ScriptParams[0]].CloseThisGarage();
		return 0;
	}
	case COMMAND_WARP_CHAR_FROM_CAR_TO_COORD: {
		CollectParameters(&m_nIp, 4);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		if (pPed->bInVehicle && pPed->m_pMyVehicle) {
			if (pPed->m_pMyVehicle->bIsBus)
				pPed->bRenderPedInCar = true;
			if (pPed->m_pMyVehicle->pDriver == pPed) {
				pPed->m_pMyVehicle->RemoveDriver();
				pPed->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
				pPed->m_pMyVehicle->bEngineOn = false;
				pPed->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
				pPed->m_pMyVehicle->m_vecMoveSpeed = CVector(0.0f, 0.0f, -0.00001f);
				pPed->m_pMyVehicle->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
			} else {
				pPed->m_pMyVehicle->RemovePassenger(pPed);
			}
			if (pPed->m_vehDoor) {
				eDoors door; // the original leaves both unset, too
				switch (pPed->m_vehDoor) {
				case CAR_DOOR_LF: door = DOOR_FRONT_LEFT; break;
				case CAR_DOOR_LR: door = DOOR_REAR_LEFT; break;
				case CAR_DOOR_RF: door = DOOR_FRONT_RIGHT; break;
				case CAR_DOOR_RR: door = DOOR_REAR_RIGHT; break;
				}
				if (pPed->GetPedState() == PED_EXIT_CAR || pPed->GetPedState() == PED_DRAG_FROM_CAR ||
					!pPed->m_pMyVehicle->IsDoorClosed(door)) {
					int32 flags;
					if (pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
						if (pPed->m_vehDoor == CAR_DOOR_LF || pPed->m_vehDoor == CAR_DOOR_RF ||
							pPed->m_vehDoor == CAR_WINDSCREEN)
							flags = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
						else if (pPed->m_vehDoor == CAR_DOOR_LR || pPed->m_vehDoor == CAR_DOOR_RR)
							flags = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
					} else {
						switch (pPed->m_vehDoor) {
						case CAR_DOOR_LF:
							flags = pPed->m_pMyVehicle->m_nNumMaxPassengers != 0 ? CAR_DOOR_FLAG_LF
																				 : CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
							break;
						case CAR_DOOR_LR:
							flags = pPed->m_pMyVehicle->m_nNumMaxPassengers != 0 ? CAR_DOOR_FLAG_LR
																				 : CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
							break;
						case CAR_DOOR_RF: flags = CAR_DOOR_FLAG_RF; break;
						case CAR_DOOR_RR: flags = CAR_DOOR_FLAG_RR; break;
						}
					}
					pPed->m_pMyVehicle->m_nGettingOutFlags &= ~flags;
					pPed->m_pMyVehicle->ProcessOpenDoor(pPed->m_vehDoor, ANIM_STD_NUM, 0.0f);
				}
			}
		}
		pPed->RemoveInCarAnims(true);
		pPed->bInVehicle = false;
		pPed->m_pMyVehicle = nil;
		pPed->SetPedState(PED_IDLE);
		pPed->m_nLastPedState = PED_NONE;
		pPed->SetUsesCollision(true);
		pPed->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		pPed->ReplaceWeaponWhenExitingVehicle();
		if (pPed->m_pVehicleAnim)
			pPed->m_pVehicleAnim->blendDelta = -1000.0f;
		pPed->m_pVehicleAnim = nil;
		pPed->RestartNonPartialAnims();
		pPed->SetMoveState(PEDMOVE_NONE);
		CAnimManager::BlendAnimation(pPed->GetClump(), pPed->m_animGroup, ANIM_STD_IDLE, 1000.0f);
		z += pPed->GetDistanceFromCentreOfMassToBaseOfModel();
		pPed->Teleport(CVector(x, y, z));
		CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pPed);
		return 0;
	}
	case COMMAND_SET_VISIBILITY_OF_CLOSEST_OBJECT_OF_TYPE: {
		CVector entityPos;
		CVector dir;
		int16 total;
		CEntity *apEntities[16];
		CollectParameters(&m_nIp, 6);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		float radius = GET_FLOAT_PARAM(3);
		CEntity *pClosestEntity = nil;
		float min_dist = 2.0f * radius;
		int32 mi = ScriptParams[4];
		if (mi < 0) {
			i = -mi;
			mi = CTheScripts::UsedObjectArray[i].index;
		}
		CWorld::FindObjectsOfTypeInRange(
			mi, CVector(x, y, z), radius, true, &total, 16, apEntities, true, false, false, true, true);
		if (total == 0)
			CWorld::FindObjectsOfTypeInRangeSectorList(
				mi, CWorld::GetBigBuildingList(LEVEL_GENERIC), CVector(x, y, z), radius, true, &total, 16, apEntities);
		if (total == 0)
			CWorld::FindObjectsOfTypeInRangeSectorList(mi,
				CWorld::GetBigBuildingList((int16)gpTheZones->GetLevelFromPosition(&CVector(x, y, z))),
				CVector(x, y, z), radius, true, &total, 16, apEntities);
		for (uint16 i = 0; i < total; i++) {
			entityPos = apEntities[i]->GetPosition();
			dir = entityPos - CVector(x, y, z);
			float dist = dir.Magnitude();
			if (dist < min_dist) {
				min_dist = dist;
				pClosestEntity = apEntities[i];
			}
		}
		if (pClosestEntity) {
			if (ScriptParams[5] != 0) {
				pClosestEntity->bIsVisible = true;
				CTheScripts::AddToInvisibilitySwapArray(pClosestEntity, true);
			} else {
				pClosestEntity->bIsVisible = false;
				CTheScripts::AddToInvisibilitySwapArray(pClosestEntity, false);
			}
		}
		return 0;
	}
	case COMMAND_HAS_CHAR_SPOTTED_CHAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		UpdateCompareFlag(pPed->OurPedCanSeeThisOne(pTarget));
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_HAIL_TAXI: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_HAIL_TAXI);
		return 0;
	}
	case COMMAND_HAS_OBJECT_BEEN_DAMAGED: {
		CollectParameters(&m_nIp, 1);
		CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		bool damaged;
		CheckObjectDamaged(pObject, damaged);
		UpdateCompareFlag(damaged == true);
		return 0;
	}
	case COMMAND_START_KILL_FRENZY_HEADSHOT: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 8);
		CDarkel::StartFrenzy((eWeaponType)ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3], text,
			ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7] != 0, true);
		return 0;
	}
	case COMMAND_ACTIVATE_MILITARY_CRANE: {
		CollectParameters(&m_nIp, 10);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		infX = GET_FLOAT_PARAM(2);
		infY = GET_FLOAT_PARAM(3);
		supX = GET_FLOAT_PARAM(4);
		supY = GET_FLOAT_PARAM(5);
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
		CCranes::ActivateCrane(infX, supX, infY, supY, GET_FLOAT_PARAM(6), GET_FLOAT_PARAM(7), GET_FLOAT_PARAM(8),
			DEGTORAD(GET_FLOAT_PARAM(9)), false, true, x, y);
		return 0;
	}
	case COMMAND_WARP_PLAYER_INTO_CAR: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		pPlayer->m_pPed->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, pVehicle);
		pPlayer->m_pPed->WarpPedIntoCar(pVehicle);
		return 0;
	}
	case COMMAND_WARP_CHAR_INTO_CAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		pPed->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, pVehicle);
		pPed->WarpPedIntoCar(pVehicle);
		pPed->RestorePreviousObjective();
		return 0;
	}
	case COMMAND_SWITCH_CAR_RADIO:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			DMAudio.ChangeMusicMode(1);
		else
			DMAudio.ChangeMusicMode(0);
		return 0;
	case COMMAND_PRINT_WITH_2_NUMBERS_BIG: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 4);
		CMessages::AddBigMessageWithNumber(
			text, ScriptParams[2], ScriptParams[3] - 1, ScriptParams[0], ScriptParams[1], -1, -1, -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_3_NUMBERS_BIG: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 5);
		CMessages::AddBigMessageWithNumber(
			text, ScriptParams[3], ScriptParams[4] - 1, ScriptParams[0], ScriptParams[1], ScriptParams[2], -1, -1, -1);
		return 0;
	}
	case COMMAND_SET_CHAR_WAIT_STATE: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		handle = ScriptParams[2];
		if (pPed) {
			if (handle < 0)
				pPed->SetWaitState((eWaitState)ScriptParams[1], nil);
			else
				pPed->SetWaitState((eWaitState)ScriptParams[1], &handle);
		}
		return 0;
	}
	case COMMAND_SET_CAMERA_BEHIND_PLAYER: TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString(); return 0;
	case COMMAND_CREATE_RANDOM_CHAR: {
		CollectParameters(&m_nIp, 3);
		playerPos = CWorld::Players[CWorld::PlayerInFocus].GetPos();
		gpTheZones->GetZoneInfoForTimeOfDay(&playerPos, &zoneinfo);
		int mi;
		ePedType pedtype = PEDTYPE_COP;
		uint16 attempt = 0;
		do {
			mi = CPopulation::ChooseCivilianOccupation(zoneinfo.pedGroup);
			if (CModelInfo::GetModelInfo(mi)->GetRslObject())
				pedtype = (ePedType)((CPedModelInfo *)(CModelInfo::GetModelInfo(mi)))->m_pedType;
			attempt++;
			if (pedtype == PEDTYPE_CIVMALE || pedtype == PEDTYPE_CIVFEMALE)
				break;
		} while (attempt < 5);
		if (!CModelInfo::GetModelInfo(mi)->GetRslObject()) {
			mi = MI_MALE01;
			pedtype = (ePedType)((CPedModelInfo *)(CModelInfo::GetModelInfo(mi)))->m_pedType;
		}
		pPed = new CCivilianPed(pedtype, mi);
		pPed->CharCreatedBy = MISSION_CHAR;
		pPed->bRespondsToThreats = false;
		pPed->bAllowMedicsToReviveMe = false;
		pPed->bIsPlayerFriend = false;
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		z += 1.0f;
		pos = CVector(x, y, z);
		pPed->SetPosition(pos);
		pPed->SetOrientation(0.0f, 0.0f, 0.0f);
		CTheScripts::ClearSpaceForMissionEntity(pos, pPed);
		pPed->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
		if (m_bIsMissionScript)
			pPed->bIsStaticWaitingForCollision = true;
		CWorld::Add(pPed);
		CPopulation::ms_nTotalMissionPeds++;
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
		StoreParameters(&m_nIp, 1);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_STEAL_ANY_CAR: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_STEAL_ANY_CAR);
		return 0;
	}
	case COMMAND_IS_SNIPER_BULLET_IN_AREA: {
		CollectParameters(&m_nIp, 6);
		infX = GET_FLOAT_PARAM(0);
		infY = GET_FLOAT_PARAM(1);
		infZ = GET_FLOAT_PARAM(2);
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		supZ = GET_FLOAT_PARAM(5);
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
		UpdateCompareFlag(CBulletInfo::TestForSniperBullet(infX, supX, infY, supY, infZ, supZ));
		return 0;
	}
	case COMMAND_SET_OBJECT_VELOCITY: {
		CollectParameters(&m_nIp, 4);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		pObject->m_vecMoveSpeed = CVector(GET_FLOAT_PARAM(1) * METERS_PER_SECOND_TO_GAME_SPEED,
			GET_FLOAT_PARAM(2) * METERS_PER_SECOND_TO_GAME_SPEED, GET_FLOAT_PARAM(3) * METERS_PER_SECOND_TO_GAME_SPEED);
		return 0;
	}
	case COMMAND_SET_OBJECT_COLLISION: {
		CollectParameters(&m_nIp, 2);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pObject->bUsesCollision = true;
		else
			pObject->bUsesCollision = false;
		return 0;
	}
	case COMMAND_IS_ICECREAM_JINGLE_ON: {
		CollectParameters(&m_nIp, 1);
		CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(pVehicle->m_bSirenOrAlarm);
		return 0;
	}
	case COMMAND_GET_RANDOM_CAR_OF_TYPE_IN_ZONE:
	case COMMAND_SET_CAR_BLOCK_CAR:
	case COMMAND_SET_CHAR_OBJ_CATCH_TRAIN:
	case COMMAND_SET_COLL_OBJ_CATCH_TRAIN:
	case COMMAND_SET_CAR_FUNNY_SUSPENSION:
	case COMMAND_START_DRUG_RUN:
	case COMMAND_HAS_DRUG_RUN_BEEN_COMPLETED:
	case COMMAND_HAS_DRUG_PLANE_BEEN_SHOT_DOWN:
	case COMMAND_SAVE_PLAYER_FROM_FIRES:
	case COMMAND_SET_TEXT_CENTRE_SIZE:
	case COMMAND_SET_TEXT_BACKGROUND_COLOUR:
	case COMMAND_SET_TEXT_BACKGROUND_ONLY_TEXT:
	case COMMAND_SET_TEXT_FONT:
	case COMMAND_IS_NASTY_GAME:
	case COMMAND_START_CHASE_SCENE:
	case COMMAND_STOP_CHASE_SCENE:
	case COMMAND_IS_EXPLOSION_IN_ZONE:
	case COMMAND_START_DRUG_DROP_OFF:
	case COMMAND_HAS_DROP_OFF_PLANE_BEEN_SHOT_DOWN:
	case COMMAND_FIND_DROP_OFF_PLANE_COORDINATES:
	case COMMAND_CREATE_FLOATING_PACKAGE:
	case COMMAND_SET_AUDIO_STREAM:
	case COMMAND_PRINT_WITH_4_NUMBERS_BIG:
	case COMMAND_PRINT_WITH_5_NUMBERS_BIG:
	case COMMAND_PRINT_WITH_6_NUMBERS_BIG:
	case COMMAND_SET_MOTION_BLUR:
	case COMMAND_PRINT_STRING_IN_STRING:
	case COMMAND_SET_2_REPEATED_PHONE_MESSAGES:
	case COMMAND_SET_2_PHONE_MESSAGES:
	case COMMAND_SET_3_REPEATED_PHONE_MESSAGES:
	case COMMAND_SET_3_PHONE_MESSAGES:
	case COMMAND_SET_4_REPEATED_PHONE_MESSAGES:
	case COMMAND_SET_4_PHONE_MESSAGES:
	case COMMAND_GIVE_PLAYER_DETONATOR:
	case COMMAND_SET_COLL_OBJ_STEAL_ANY_CAR: break; // not used in LCS
	}
	return -1;
}
//@@end 800

//@@900
int8
CRunningScript::ProcessCommands900To999(int32 command)
{
	CVector pos;
	CVector dist;
	char str[52];
	CVector velocity;
	char onscreen_str[KEY_LENGTH_IN_SCRIPT];
	int16 total;
	CVehicle *pVehicle;
	CObject *pObject;
	CPed *pPed;
	float infX, infY, infZ, supX, supY, supZ;
	float centreX, centreY, centreZ;
	float x, y, z;
	float radius;
	float angle;
	bool bResult;
	switch (command) {
	case COMMAND_PRINT_STRING_IN_STRING_NOW: {
		uint16 *source = GetTextByKeyFromScript();
		uint16 *pstr = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 2);
		CMessages::AddMessageJumpQWithString(source, ScriptParams[0], ScriptParams[1], pstr);
		return 0;
	}
	case COMMAND_SAVE_NEWLINE_TO_DEBUG_FILE: return 0;
	case COMMAND_IS_POINT_OBSCURED_BY_A_MISSION_ENTITY: {
		CollectParameters(&m_nIp, 6);
		centreX = GET_FLOAT_PARAM(0);
		centreY = GET_FLOAT_PARAM(1);
		centreZ = GET_FLOAT_PARAM(2);
		infX = centreX - GET_FLOAT_PARAM(3);
		supX = centreX + GET_FLOAT_PARAM(3);
		infY = centreY - GET_FLOAT_PARAM(4);
		supY = centreY + GET_FLOAT_PARAM(4);
		infZ = centreZ - GET_FLOAT_PARAM(5);
		supZ = centreZ + GET_FLOAT_PARAM(5);
		if (infX > supX) {
			float tmp = infX;
			infX = supX;
			supX = tmp;
		}
		if (infY > supY) {
			float tmp = infY;
			infY = supY;
			supY = tmp;
		}
		if (infZ > supZ) {
			float tmp = infZ;
			infZ = supZ;
			supZ = tmp;
		}
		CWorld::FindMissionEntitiesIntersectingCube(
			CVector(infX, infY, infZ), CVector(supX, supY, supZ), &total, 2, nil, true, true, true);
		UpdateCompareFlag(total > 0);
		return 0;
	}
	case COMMAND_LOAD_ALL_MODELS_NOW:
		CTimer::Stop();
		CStreaming::LoadAllRequestedModels(false);
		CTimer::Update();
		return 0;
	case COMMAND_ADD_TO_OBJECT_VELOCITY: {
		CollectParameters(&m_nIp, 4);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		velocity = pObject->m_vecMoveSpeed;
		velocity.x += GET_FLOAT_PARAM(1) * METERS_PER_SECOND_TO_GAME_SPEED;
		velocity.y += GET_FLOAT_PARAM(2) * METERS_PER_SECOND_TO_GAME_SPEED;
		velocity.z += GET_FLOAT_PARAM(3) * METERS_PER_SECOND_TO_GAME_SPEED;
		pObject->m_vecMoveSpeed = velocity;
		return 0;
	}
	case COMMAND_SET_OBJECT_DYNAMIC: {
		CollectParameters(&m_nIp, 2);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1]) {
			if (pObject->bIsStatic == true) {
				pObject->SetIsStatic(false);
				pObject->AddToMovingList();
			}
		} else {
			if (pObject->bIsStatic == false) {
				pObject->SetIsStatic(true);
				pObject->RemoveFromMovingList();
			}
		}
		return 0;
	}
	case COMMAND_PLAY_MISSION_PASSED_TUNE: {
		CollectParameters(&m_nIp, 1);
		DMAudio.ChangeMusicMode(0);
		DMAudio.PlayFrontEndTrack(ScriptParams[0] + 63, 0, 1);
		DMAudio.SaveAnnouncementsWhenMissionPassedPlayed();
		return 0;
	}
	case COMMAND_CLEAR_AREA: {
		CollectParameters(&m_nIp, 5);
		centreX = GET_FLOAT_PARAM(0);
		centreY = GET_FLOAT_PARAM(1);
		centreZ = GET_FLOAT_PARAM(2);
		if (centreZ <= MAP_Z_LOW_LIMIT)
			centreZ = CWorld::FindGroundZForCoord(centreX, centreY);
		CWorld::ClearExcitingStuffFromArea(CVector(centreX, centreY, centreZ), GET_FLOAT_PARAM(3), ScriptParams[4]);
		return 0;
	}
	case COMMAND_FREEZE_ONSCREEN_TIMER:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CUserDisplay::OnscnTimer.m_bDisabled = true;
		else
			CUserDisplay::OnscnTimer.m_bDisabled = false;
		return 0;
	case COMMAND_SWITCH_CAR_SIREN: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pVehicle->m_bSirenOrAlarm = true;
		else
			pVehicle->m_bSirenOrAlarm = false;
		return 0;
	}
	case COMMAND_SWITCH_PED_ROADS_OFF_ANGLED:
		CollectParameters(&m_nIp, 7);
		gpThePaths->SwitchRoadsInAngledArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
			GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), GET_FLOAT_PARAM(6), 0, 0);
		return 0;
	case COMMAND_SET_CAR_WATERTIGHT: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle->m_vehType == VEHICLE_TYPE_CAR) {
			CAutomobile *pCar = (CAutomobile *)pVehicle;
			if (ScriptParams[1] != 0)
				pCar->bWaterTight = true;
			else
				pCar->bWaterTight = false;
		} else if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
			CBike *pBike = (CBike *)pVehicle;
			if (ScriptParams[1] != 0)
				pBike->bWaterTight = true;
			else
				pBike->bWaterTight = false;
		}
		return 0;
	}
	case COMMAND_ADD_MOVING_PARTICLE_EFFECT: {
		CollectParameters(&m_nIp, 12);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		radius = GET_FLOAT_PARAM(7);
		float targetX = GET_FLOAT_PARAM(4);
		float targetY = GET_FLOAT_PARAM(5);
		float targetZ = GET_FLOAT_PARAM(6);
		if (radius < 0.0f)
			radius = 0.0f;
		RslRGBA color;
		if (ScriptParams[0] == 17) {
			color.r = ScriptParams[8];
			color.g = ScriptParams[9];
			color.b = ScriptParams[10];
			color.a = 255;
		} else
			*(uint32 *)&color = 0;
		CParticleObject::AddObject(
			ScriptParams[0], CVector(x, y, z), CVector(targetX, targetY, targetZ), radius, ScriptParams[11], color, 1);
		return 0;
	}
	case COMMAND_SET_CHAR_CANT_BE_DRAGGED_OUT: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bDontDragMeOutCar = true;
		else
			pPed->bDontDragMeOutCar = false;
		return 0;
	}
	case COMMAND_TURN_CAR_TO_FACE_COORD: {
		CollectParameters(&m_nIp, 3);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pos = pVehicle->GetPosition();
		dist = pos - CVector(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), 0.0f);
		angle = CGeneral::GetATanOfXY(dist.x, dist.y) + HALFPI;
		if (angle > TWOPI)
			angle -= TWOPI;
		pVehicle->SetHeading(angle);
		return 0;
	}
	case COMMAND_IS_CRANE_LIFTING_CAR: {
		CollectParameters(&m_nIp, 3);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[2]);
		UpdateCompareFlag(CCranes::IsThisCarPickedUp(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), pVehicle));
		return 0;
	}
	case COMMAND_DRAW_SPHERE: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		radius = GET_FLOAT_PARAM(3);
		pos = CVector(x, y, z);
		C3dMarkers::PlaceMarkerSet((uintptr)this + m_nIp, MARKERTYPE_CYLINDER, pos, radius, SphereMarkerColour[0],
			SphereMarkerColour[1], SphereMarkerColour[2], SPHERE_MARKER_A, SPHERE_MARKER_PULSE_PERIOD, 0.1f, 0);
		return 0;
	}
	case COMMAND_SET_CAR_STATUS: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->SetStatus(ScriptParams[1]);
		return 0;
	}
	case COMMAND_IS_CHAR_MALE: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		bool female = false;
		if (pPed->m_nPedType == PEDTYPE_PROSTITUTE || pPed->m_nPedType == PEDTYPE_CIVFEMALE)
			female = true;
		UpdateCompareFlag(!female);
		return 0;
	}
	case COMMAND_SCRIPT_NAME: {
		strncpy(str, (char *)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
		for (uint8 i = 0; i < KEY_LENGTH_IN_SCRIPT; i++) {
			if (str[i] >= 'A' && str[i] <= 'Z')
				str[i] += 'a' - 'A';
		}
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		strncpy(m_abScriptName, str, KEY_LENGTH_IN_SCRIPT);
		return 0;
	}
	case COMMAND_SAVE_INT_TO_DEBUG_FILE:
	case COMMAND_SAVE_FLOAT_TO_DEBUG_FILE: CollectParameters(&m_nIp, 1); return 0;
	case COMMAND_POLICE_RADIO_MESSAGE:
		CollectParameters(&m_nIp, 3);
		DMAudio.PlaySuspectLastSeen(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2));
		return 0;
	case COMMAND_SET_CAR_STRONG: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pVehicle->bTakeLessDamage = true;
		else
			pVehicle->bTakeLessDamage = false;
		return 0;
	}
	case COMMAND_REMOVE_ROUTE:
		CollectParameters(&m_nIp, 1);
		CRouteNode::RemoveRoute(ScriptParams[0]);
		return 0;
	case COMMAND_SWITCH_RUBBISH:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CRubbish::SetVisibility(true);
		else
			CRubbish::SetVisibility(false);
		return 0;
	case COMMAND_REMOVE_PARTICLE_EFFECTS_IN_AREA: {
		CollectParameters(&m_nIp, 6);
		infX = GET_FLOAT_PARAM(0);
		infY = GET_FLOAT_PARAM(1);
		infZ = GET_FLOAT_PARAM(2);
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		supZ = GET_FLOAT_PARAM(5);
		CParticleObject *pObject;
		pObject = CParticleObject::pCloseListHead;
		while (pObject) {
			CParticleObject *pNext = pObject->m_pNext;
			if (pObject->IsWithinArea(infX, infY, infZ, supX, supY, supZ))
				pObject->RemoveObject();
			pObject = pNext;
		}
		pObject = CParticleObject::pFarListHead;
		while (pObject) {
			CParticleObject *pNext = pObject->m_pNext;
			if (pObject->IsWithinArea(infX, infY, infZ, supX, supY, supZ))
				pObject->RemoveObject();
			pObject = pNext;
		}
		return 0;
	}
	case COMMAND_SWITCH_STREAMING:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CStreaming::ms_disableStreaming = false;
		else
			CStreaming::ms_disableStreaming = true;
		return 0;
	case COMMAND_IS_GARAGE_OPEN:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CGarages::IsGarageOpen(ScriptParams[0]));
		return 0;
	case COMMAND_IS_GARAGE_CLOSED:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CGarages::IsGarageClosed(ScriptParams[0]));
		return 0;
	case COMMAND_SWAP_NEAREST_BUILDING_MODEL:
		CollectParameters(&m_nIp, 6);
		CTheScripts::SwapNearestBuildingModel(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
			GET_FLOAT_PARAM(3), ScriptParams[4], ScriptParams[5]);
		return 0;
	case COMMAND_SWITCH_WORLD_PROCESSING:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CWorld::bProcessCutsceneOnly = false;
		else
			CWorld::bProcessCutsceneOnly = true;
		return 0;
	case COMMAND_REMOVE_ALL_PLAYER_WEAPONS: {
		CollectParameters(&m_nIp, 1);
		pPed = CWorld::Players[ScriptParams[0]].m_pPed;
		pPed->ClearWeapons();
		return 0;
	}
	case COMMAND_CLEAR_AREA_OF_CARS: {
		CollectParameters(&m_nIp, 6);
		infX = GET_FLOAT_PARAM(0);
		infY = GET_FLOAT_PARAM(1);
		infZ = GET_FLOAT_PARAM(2);
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		supZ = GET_FLOAT_PARAM(5);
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
		CWorld::ClearCarsFromArea(infX, infY, infZ, supX, supY, supZ);
		return 0;
	}
	case COMMAND_SET_ROTATING_GARAGE_DOOR:
		CollectParameters(&m_nIp, 1);
		CGarages::SetGarageDoorToRotate(ScriptParams[0]);
		return 0;
	case COMMAND_ADD_SPHERE: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		radius = GET_FLOAT_PARAM(3);
		pos = CVector(x, y, z);
		CTheScripts::GetActualScriptSphereIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		ScriptParams[0] = CTheScripts::AddScriptSphere((uintptr)this + m_nIp, pos, radius);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_REMOVE_SPHERE:
		CollectParameters(&m_nIp, 1);
		CTheScripts::RemoveScriptSphere(ScriptParams[0]);
		return 0;
	case COMMAND_SET_EVERYONE_IGNORE_PLAYER: {
		CollectParameters(&m_nIp, 2);
		CPlayerInfo *pPlayer = &CWorld::Players[ScriptParams[0]];
		if (ScriptParams[1]) {
			pPlayer->m_pPed->m_Wanted.m_bIgnoredByEveryone = true;
			CWorld::StopAllLawEnforcersInTheirTracks();
		} else {
			pPlayer->m_pPed->m_Wanted.m_bIgnoredByEveryone = false;
		}
		return 0;
	}
	case COMMAND_STORE_CAR_CHAR_IS_IN_NO_SAVE: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = pPed->bInVehicle ? pPed->m_pMyVehicle : nil;
		ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(pVehicle);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_STORE_CAR_PLAYER_IS_IN_NO_SAVE: {
		CollectParameters(&m_nIp, 1);
		CPlayerInfo *pPlayer = &CWorld::Players[ScriptParams[0]];
		if (pPlayer->m_pPed->bInVehicle) { //! @bug if not, the variable of the command is not stepped over
			ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(pPlayer->m_pPed->m_pMyVehicle);
			StoreParameters(&m_nIp, 1);
		}
		return 0;
	}
	case COMMAND_DISPLAY_ONSCREEN_TIMER_WITH_STRING: {
		uint32 var = (uint8 *)GetPointerToScriptVariable(&m_nIp, 2) - CTheScripts::ScriptSpace;
		CollectParameters(&m_nIp, 1);
		bool bCountDown = ScriptParams[0] != 0;
		TheText.Get((char *)&CTheScripts::ScriptSpace[m_nIp]);
		strncpy(onscreen_str, (char *)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CUserDisplay::OnscnTimer.AddClock(var, onscreen_str, bCountDown);
		return 0;
	}
	case COMMAND_DISPLAY_ONSCREEN_COUNTER_WITH_STRING: {
		uint32 var = (uint8 *)GetPointerToScriptVariable(&m_nIp, 2) - CTheScripts::ScriptSpace;
		CollectParameters(&m_nIp, 1);
		TheText.Get((char *)&CTheScripts::ScriptSpace[m_nIp]);
		strncpy(onscreen_str, (char *)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CUserDisplay::OnscnTimer.AddCounter(var, ScriptParams[0], onscreen_str, 0, -1, nil, 0);
		return 0;
	}
	case COMMAND_CREATE_RANDOM_CAR_FOR_CAR_PARK: {
		CollectParameters(&m_nIp, 4);
		if (CCarCtrl::NumRandomCars >= 30)
			return 0;
		uint16 attempts = 0;
		int32 model = -1;
		bool bSkipBike = true; // name ours: the first bike found is left out
		int32 index = CGeneral::GetRandomNumberInRange(0, MAXVEHICLESLOADED);
		for (; model == -1 && attempts < MAXVEHICLESLOADED; attempts++) {
			model = CStreaming::mspInst->ms_vehiclesLoaded[index];
			if (bSkipBike && model != -1 && CModelInfo::IsBikeModel(model)) {
				bSkipBike = false;
				model = -1;
			}
			if (model != -1) {
				if (CModelInfo::IsCarModel(model) || CModelInfo::IsBikeModel(model)) {
					// The negative numbers are vehicles of Vice City without a model in LCS (placeholders, single names
					// not known)
					switch (model) {
					case MI_IDAHO:
					case MI_STINGER:
					case MI_PEREN:
					case MI_SENTINEL:
					case MI_MANANA:
					case MI_INFERNUS:
					case MI_PONY:
					case MI_CHEETAH:
					case MI_MOONBEAM:
					case MI_ESPERANT:
					case MI_TAXI:
					case MI_BOBCAT:
					case MI_BANSHEE:
					case MI_STALLION:
					case MI_RUMPO:
					case MI_PCJ600:
					case MI_FAGGIO:
					case MI_FREEWAY:
					case MI_SANCHEZ:
					case -998:
					case -996:
					case -980 ... - 977:
					case -975:
					case -969: break;
					case MI_LANDSTAL:
					case MI_LINERUN:
					case MI_PATRIOT:
					case MI_FIRETRUCK:
					case MI_TRASH:
					case MI_STRETCH:
					case MI_MULE:
					case MI_AMBULAN:
					case MI_FBICAR:
					case MI_MRWHOOP:
					case MI_BFINJECT:
					case MI_HEARSE:
					case MI_POLICE:
					case MI_ENFORCER:
					case MI_SECURICA:
					case MI_BUS:
					case MI_RHINO:
					case MI_BARRACKS:
					case MI_COACH:
					case MI_CABBIE:
					case MI_RCBANDIT:
					case MI_MAFIA:
					case MI_FLATBED:
					case MI_YANKEE:
					case MI_BORGNINE:
					case MI_TOYZ:
					case MI_CAMPVAN:
					case MI_BALLOT:
					case MI_SPEEDER:
					case MI_REEFER:
					case MI_PREDATOR:
					case MI_CHOPPER:
					case MI_AIRTRAIN:
					case MI_DEADDODO:
					case MI_ANGEL:
					case MI_PIZZABOY:
					case MI_NOODLEBOY:
					case MI_AVENGER:
					case MI_MANCHEZ:
					case MI_RCGOBLIN:
					case MI_RCRAIDER:
					case MI_HUNTER:
					case MI_MAVERICK:
					case MI_POLMAV:
					case MI_VCNMAV:
					case MI_SKIMMER:
					case MI_CADDY:
					case -997:
					case -995 ... - 981:
					case -976:
					case -974 ... - 970:
					case -968 ... - 954: model = -1; break;
					default:
						debug("CREATE_RANDOM_CAR_FOR_CAR_PARK - Unknown car model %d\n", model);
						model = -1;
						break;
					}
				} else
					model = -1;
			}
			if (++index >= MAXVEHICLESLOADED)
				index = 0;
		}
		if (model != -1) {
			CVehicle *car;
			if (CModelInfo::IsBikeModel(model)) {
				CBike *bike = new CBike(model, RANDOM_VEHICLE);
				bike->bIsStanding = true;
				car = bike;
			} else
				car = new CAutomobile(model, RANDOM_VEHICLE);
			x = GET_FLOAT_PARAM(0);
			y = GET_FLOAT_PARAM(1);
			z = GET_FLOAT_PARAM(2);
			z += car->GetHeightAboveRoad();
			pos = CVector(x, y, z);
			car->SetPosition(pos);
			angle = GET_FLOAT_PARAM(3);
			car->SetHeading(DEGTORAD(angle));
			CTheScripts::ClearSpaceForMissionEntity(pos, car);
			car->SetStatus(STATUS_ABANDONED);
			car->bIsLocked = false;
			car->bIsCarParkVehicle = true;
			CCarCtrl::JoinCarWithRoadSystem(car);
			car->AutoPilot.m_nCarMission = MISSION_NONE;
			car->AutoPilot.m_nTempAction = TEMPACT_NONE;
			car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
			car->AutoPilot.m_nCruiseSpeed = car->AutoPilot.m_fMaxTrafficSpeed = 9.0f;
			car->AutoPilot.m_nNextLane = car->AutoPilot.m_nCurrentLane = 0;
			car->bEngineOn = false;
			car->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
			CWorld::Add(car);
		}
		return 0;
	}
	case COMMAND_IS_COLLISION_IN_MEMORY:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CGame::currLevel == ScriptParams[0]);
		return 0;
	case COMMAND_SET_WANTED_MULTIPLIER:
		CollectParameters(&m_nIp, 1);
		FindPlayerPed()->m_Wanted.m_fCrimeSensitivity = GET_FLOAT_PARAM(0);
		return 0;
	case COMMAND_SET_CAMERA_IN_FRONT_OF_PLAYER: TheCamera.SetCameraDirectlyInFrontForFollowPed_CamOnAString(); return 0;
	case COMMAND_IS_CAR_VISIBLY_DAMAGED: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		bool flag = true;
		if (!pVehicle->bIsDamaged)
			flag = false;
		UpdateCompareFlag(flag);
		return 0;
	}
	case COMMAND_DOES_OBJECT_EXIST:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CPools::GetObjectPool()->GetAt(ScriptParams[0]));
		return 0;
	case COMMAND_LOAD_SCENE: {
		CollectParameters(&m_nIp, 3);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		CTimer::Stop();
		CStreaming::LoadSceneCollision(CVector(x, y, z));
		CTimer::Update();
		return 0;
	}
	case COMMAND_ADD_STUCK_CAR_CHECK: {
		CollectParameters(&m_nIp, 3);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CTheScripts::StuckCars.AddCarToCheck(ScriptParams[0], GET_FLOAT_PARAM(1), ScriptParams[2]);
		return 0;
	}
	case COMMAND_REMOVE_STUCK_CAR_CHECK: {
		CollectParameters(&m_nIp, 1);
		CTheScripts::StuckCars.RemoveCarFromCheck(ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_CAR_STUCK:
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(CTheScripts::StuckCars.HasCarBeenStuckForAWhile(ScriptParams[0]));
		return 0;
	case COMMAND_LOAD_MISSION_AUDIO: {
		CollectParameters(&m_nIp, 1);
		strncpy(str, (char *)&CTheScripts::ScriptSpace[m_nIp], KEY_LENGTH_IN_SCRIPT);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		DMAudio.PreloadMissionAudio(ScriptParams[0] - 1, str);
		return 0;
	}
	case COMMAND_HAS_MISSION_AUDIO_LOADED: {
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(DMAudio.GetMissionAudioLoadingStatus(ScriptParams[0] - 1) == 1);
		return 0;
	}
	case COMMAND_PLAY_MISSION_AUDIO:
		CollectParameters(&m_nIp, 1);
		DMAudio.PlayLoadedMissionAudio(ScriptParams[0] - 1);
		return 0;
	case COMMAND_HAS_MISSION_AUDIO_FINISHED: {
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(DMAudio.IsMissionAudioSampleFinished(ScriptParams[0] - 1));
		return 0;
	}
	case COMMAND_GET_CLOSEST_CAR_NODE_WITH_HEADING: {
		CollectParameters(&m_nIp, 3);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		int node = gpThePaths->FindNodeClosestToCoors(CVector(x, y, z), 0, 800.0f, true, true, false, false);
		CVector pos = gpThePaths->FindNodeCoorsForScript(node);
		ScriptParams[0] = *(int32 *)&pos.x;
		ScriptParams[1] = *(int32 *)&pos.y;
		ScriptParams[2] = *(int32 *)&pos.z;
		SET_FLOAT_PARAM(3, gpThePaths->FindNodeOrientationForCarPlacement(node));
		StoreParameters(&m_nIp, 4);
		return 0;
	}
	case COMMAND_HAS_IMPORT_GARAGE_SLOT_BEEN_FILLED: {
		CollectParameters(&m_nIp, 2);
		UpdateCompareFlag(CGarages::HasImportExportGarageCollectedThisCar(ScriptParams[0], ScriptParams[1] - 1));
		return 0;
	}
	case COMMAND_CLEAR_THIS_PRINT: {
		uint16 *text = GetTextByKeyFromScript();
		CMessages::ClearThisPrint(text);
		return 0;
	}
	case COMMAND_CLEAR_THIS_BIG_PRINT: {
		uint16 *text = GetTextByKeyFromScript();
		CMessages::ClearThisBigPrint(text);
		return 0;
	}
	case COMMAND_SET_MISSION_AUDIO_POSITION: {
		CollectParameters(&m_nIp, 4);
		DMAudio.SetMissionAudioLocation(
			ScriptParams[0] - 1, GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3));
		return 0;
	}
	case COMMAND_ACTIVATE_SAVE_MENU:
		if (FindPlayerPed() && !FindPlayerPed()->bInVehicle) {
			CStats::SafeHouseVisits++;
			FrontEndMenuManager.m_bActivateSaveMenu = true;
			FindPlayerPed()->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			FindPlayerPed()->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
		}
		return 0;
	case COMMAND_HAS_SAVE_GAME_FINISHED:
		if (FrontEndMenuManager.m_bMenuActive || FrontEndMenuManager.m_bActivateSaveMenu)
			bResult = false;
		else
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	case COMMAND_NO_SPECIAL_CAMERA_FOR_THIS_GARAGE:
		CollectParameters(&m_nIp, 1);
		CGarages::SetLeaveCameraForThisGarage(ScriptParams[0]);
		return 0;
	case COMMAND_ADD_BLIP_FOR_PICKUP: {
		CollectParameters(&m_nIp, 1);
		int32 index = CPickups::GetActualPickupIndex(ScriptParams[0]);
		pObject = CPickups::aPickUps[index].m_pObject;
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		int handle =
			CRadar::SetEntityBlip(BLIP_OBJECT, CPools::GetObjectPool()->GetIndex(pObject), 1, BLIP_DISPLAY_BOTH);
		CRadar::ChangeBlipScale(handle, 3);
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_PED_DENSITY_MULTIPLIER:
		CollectParameters(&m_nIp, 1);
		CPopulation::PedDensityMultiplier = GET_FLOAT_PARAM(0);
		return 0;
	case COMMAND_FORCE_RANDOM_PED_TYPE:
		CollectParameters(&m_nIp, 1);
		CPopulation::m_AllRandomPedsThisType = ScriptParams[0];
		return 0;
	case COMMAND_GET_COLLECTABLE1S_COLLECTED:
		ScriptParams[0] = CWorld::Players[CWorld::PlayerInFocus].m_nCollectedPackages;
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_SET_CHAR_OBJ_LEAVE_ANY_CAR: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_LEAVE_CAR, pPed->m_pMyVehicle);
		return 0;
	}
	case COMMAND_SET_TEXT_RIGHT_JUSTIFY:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bRightJustify = true;
		else
			CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_bRightJustify = false;
		return 0;
	case COMMAND_PRINT_HELP: {
		uint16 *text = GetTextByKeyFromScript();
		CHud::SetHelpMessage(text, false, false, true);
		return 0;
	}
	case COMMAND_CLEAR_HELP:
		CHud::gLastPrintForeverString = nil;
		CHud::SetHelpMessage(nil, false, false, true);
		return 0;
	case COMMAND_FLASH_HUD_OBJECT:
		CollectParameters(&m_nIp, 1);
		CHud::m_ItemToFlash = ScriptParams[0];
		return 0;
	}
	return -1;
}
//@@end 900

int32
CTheScripts::GetNewUniqueScriptSphereIndex(int32 index)
{
	if (ScriptSphereArray[index].m_Index < 0xFFFE)
		ScriptSphereArray[index].m_Index++;
	else
		ScriptSphereArray[index].m_Index = 1;
	return index | ScriptSphereArray[index].m_Index << 16;
}

int32
CTheScripts::GetActualScriptSphereIndex(int32 index)
{
	uint32 i = index & 0xFFFF;
	if (index == -1)
		return -1;
	uint32 check = (uint32)index >> 16;
	if (check == ScriptSphereArray[i].m_Index)
		return i;
	return -1;
}

void
CTheScripts::DrawScriptSpheres()
{
	for (uint32 i = 0; i < MAX_NUM_SCRIPT_SPHERES; i++) {
		if (ScriptSphereArray[i].m_bInUse)
			C3dMarkers::PlaceMarkerSet(ScriptSphereArray[i].m_Id, MARKERTYPE_CYLINDER, ScriptSphereArray[i].m_vecCenter,
				ScriptSphereArray[i].m_fRadius, SphereMarkerColour[0], SphereMarkerColour[1], SphereMarkerColour[2],
				SPHERE_MARKER_A, SPHERE_MARKER_PULSE_PERIOD, 0.1f, 0);
	}
}

int32
CTheScripts::AddScriptSphere(uintptr id, CVector pos, float radius)
{
	uint32 i = 0;
	while (ScriptSphereArray[i].m_bInUse && i < MAX_NUM_SCRIPT_SPHERES)
		i++;
	// as in Vice City there is no test for a full array
	ScriptSphereArray[i].m_bInUse = true;
	ScriptSphereArray[i].m_Id = id + i; // new in LCS: + i
	ScriptSphereArray[i].m_vecCenter = pos;
	ScriptSphereArray[i].m_fRadius = radius;
	return GetNewUniqueScriptSphereIndex(i);
}

void
CTheScripts::RemoveScriptSphere(int32 index)
{
	index = GetActualScriptSphereIndex(index);
	if (index == -1)
		return;
	ScriptSphereArray[index].m_bInUse = false;
	ScriptSphereArray[index].m_Id = 0;
}

void
CTheScripts::SwapNearestBuildingModel(float x, float y, float z, float radius, int32 mi1, int32 mi2)
{
	CEntity *apEntities[16];
	CVector entityPos;
	CVector dir;
	int16 total;
	if (z <= MAP_Z_LOW_LIMIT)
		z = CWorld::FindGroundZForCoord(x, y);
	float min_dist = 2.0f * radius;
	CEntity *pClosestEntity = nil;
	if (mi1 < 0)
		mi1 = UsedObjectArray[-mi1].index;
	if (mi2 < 0)
		mi2 = UsedObjectArray[-mi2].index;
	CWorld::FindObjectsOfTypeInRange(
		mi1, CVector(x, y, z), radius, true, &total, 16, apEntities, true, false, false, false, false);
	if (total == 0)
		CWorld::FindObjectsOfTypeInRangeSectorList(
			mi1, CWorld::GetBigBuildingList(LEVEL_GENERIC), CVector(x, y, z), radius, true, &total, 16, apEntities);
	if (total == 0)
		CWorld::FindObjectsOfTypeInRangeSectorList(mi1,
			CWorld::GetBigBuildingList((int16)gpTheZones->GetLevelFromPosition(&CVector(x, y, z))), CVector(x, y, z),
			radius, true, &total, 16, apEntities);
	for (uint16 i = 0; i < total; i++) {
		entityPos = apEntities[i]->GetPosition();
		dir = entityPos - CVector(x, y, z);
		float dist = dir.Magnitude();
		if (dist < min_dist) {
			min_dist = dist;
			pClosestEntity = apEntities[i];
		}
	}
	if (pClosestEntity) {
		((CBuilding *)pClosestEntity)->ReplaceWithNewModel(mi2);
		AddToBuildingSwapArray((CBuilding *)pClosestEntity, mi1, mi2);
	}
}

void
CTheScripts::AddToBuildingSwapArray(CBuilding *building, int32 old_model, int32 new_model)
{
	uint16 i = 0;
	bool found = false;
	while (i < MAX_NUM_BUILDING_SWAPS && !found) {
		if (BuildingSwapArray[i].m_pBuilding == building)
			found = true;
		else
			i++;
	}
	if (found) {
		if (new_model == BuildingSwapArray[i].m_nOldModel) {
			BuildingSwapArray[i].m_pBuilding = nil;
			BuildingSwapArray[i].m_nOldModel = BuildingSwapArray[i].m_nNewModel = -1;
		} else
			BuildingSwapArray[i].m_nNewModel = new_model;
	} else {
		i = 0;
		while (i < MAX_NUM_BUILDING_SWAPS && !found) {
			if (BuildingSwapArray[i].m_pBuilding == nil)
				found = true;
			else
				i++;
		}
		if (found) {
			BuildingSwapArray[i].m_pBuilding = building;
			BuildingSwapArray[i].m_nNewModel = new_model;
			BuildingSwapArray[i].m_nOldModel = old_model;
		}
	}
}

void
CTheScripts::AddToInvisibilitySwapArray(CEntity *entity, bool remove)
{
	uint16 i = 0;
	bool found = false;
	while (i < MAX_NUM_INVISIBILITY_SETTINGS && !found) {
		if (InvisibilitySettingArray[i] == entity)
			found = true;
		else
			i++;
	}
	if (found) {
		if (remove)
			InvisibilitySettingArray[i] = nil;
	} else if (!remove) {
		i = 0;
		while (i < MAX_NUM_INVISIBILITY_SETTINGS && !found) {
			if (InvisibilitySettingArray[i] == nil)
				found = true;
			else
				i++;
		}
		if (found)
			InvisibilitySettingArray[i] = entity;
	}
}

void
CTheScripts::UndoBuildingSwaps()
{
	for (uint16 i = 0; i < MAX_NUM_BUILDING_SWAPS; i++) {
		if (BuildingSwapArray[i].m_pBuilding) {
			BuildingSwapArray[i].m_pBuilding->ReplaceWithNewModel(BuildingSwapArray[i].m_nOldModel);
			BuildingSwapArray[i].m_pBuilding = nil;
			BuildingSwapArray[i].m_nOldModel = BuildingSwapArray[i].m_nNewModel = -1;
		}
	}
}

void
CTheScripts::UndoEntityInvisibilitySettings()
{
	for (uint16 i = 0; i < MAX_NUM_INVISIBILITY_SETTINGS; i++) {
		if (InvisibilitySettingArray[i]) {
			InvisibilitySettingArray[i]->bIsVisible = true;
			InvisibilitySettingArray[i] = nil;
		}
	}
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
