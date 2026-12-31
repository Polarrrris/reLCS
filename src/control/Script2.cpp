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
#include "garages.h"
#include "cargen.h"
#include "gangs.h"
#include "cargen.h"
#include "radar.h"
#include "restart.h"
#include "playerinfo.h"
#include "ped.h"
#include "pathfind.h"
#include "weapon.h"
#include "cranes.h"
#include "general.h"
#include "modelindices.h"

void
BeforeScriptFade()
{
} // name ours

//@@300
int8
CRunningScript::ProcessCommands300To399(int32 command)
{
	CVector pos;
	char label[12];
	float x, y, z;
	CPed *pPed;
	CObject *pObject;
	CVehicle *pVehicle;
	CPlayerInfo *pPlayer;
	cAudioScriptObject *obj;
	int32 handle;
	int32 zone;
	bool bResult;
	float heading;
	switch (command) {
	case COMMAND_HAS_PLAYER_BEEN_ARRESTED:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CWorld::Players[ScriptParams[0]].m_WBState == WBSTATE_BUSTED);
		return 0;
	case COMMAND_IS_CAR_MODEL: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(pVehicle->GetModelIndex() == ScriptParams[1]);
		return 0;
	}
	case COMMAND_GIVE_CAR_ALARM: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->m_nAlarmState = -1;
		return 0;
	}
	case COMMAND_DECLARE_MISSION_FLAG_FOR_CONTACT: return 0;
	case COMMAND_IS_CAR_CRUSHED:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CGarages::HasCarBeenCrushed(ScriptParams[0]));
		return 0;
	case COMMAND_CREATE_CAR_GENERATOR: {
		CollectParameters(&m_nIp, 12);
		ScriptParams[0] = CTheCarGenerators::CreateCarGenerator(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1),
			GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7],
			ScriptParams[8], ScriptParams[9], ScriptParams[10], ScriptParams[11]);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SWITCH_CAR_GENERATOR: {
		CollectParameters(&m_nIp, 2);
		CCarGenerator *pCarGen = &CTheCarGenerators::CarGeneratorArray[(uint16)ScriptParams[0]];
		if (ScriptParams[1] == 0) {
			pCarGen->SwitchOff();
		} else if (ScriptParams[1] > 100) {
			pCarGen->SwitchOn();
		} else {
			uint16 uses = ScriptParams[1];
			pCarGen->SwitchOn();
			pCarGen->SetUsesRemaining(uses);
		}
		return 0;
	}
	case COMMAND_DISPLAY_ONSCREEN_TIMER: {
		uint32 offset = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CUserDisplay::OnscnTimer.AddClock(offset, nil, true);
		else
			CUserDisplay::OnscnTimer.AddClock(offset, nil, false);
		return 0;
	}
	case COMMAND_CLEAR_ONSCREEN_TIMER: {
		uint32 offset = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
		CUserDisplay::OnscnTimer.ClearClock(offset);
		return 0;
	}
	case COMMAND_DISPLAY_ONSCREEN_COUNTER: {
		uint32 offset = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
		CollectParameters(&m_nIp, 1);
		CUserDisplay::OnscnTimer.AddCounter(offset, ScriptParams[0], nil, 0, -1, 0, 0);
		return 0;
	}
	case COMMAND_CLEAR_ONSCREEN_COUNTER: {
		uint32 offset = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
		CUserDisplay::OnscnTimer.ClearCounter(offset);
		return 0;
	}
	case COMMAND_SET_ZONE_CAR_INFO: {
		READ_TEXT_LABEL(label);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CollectParameters(&m_nIp, 12);
		int16 gangDensities[NUM_GANGS] = { ScriptParams[2], ScriptParams[3], ScriptParams[4], ScriptParams[5],
			ScriptParams[6], ScriptParams[7], ScriptParams[8], ScriptParams[9], ScriptParams[10] };
		zone = gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_INFO);
		for (int16 i = 0; i < NUM_GANGS; i++) {
			if (gangDensities[i] != 0 && CGangs::GetGangInfo(i)->m_nVehicleMI == -1) {
				char str[100];
				sprintf(str, "SET_ZONE_CAR_INFO - Gang %d car ratio should be 0 in %s zone\n", i + 1, label);
			}
		}
		if (zone < 0) {
			debug("Couldn't find INFO zone - %s\n", label);
		}
		while (zone >= 0) {
			gpTheZones->SetZoneCarInfo(zone, ScriptParams[0], ScriptParams[1], ScriptParams[11], gangDensities);
			zone = gpTheZones->FindNextZoneByLabelAndReturnIndex(label, ZONE_INFO);
		}
		return 0;
	}
	case COMMAND_IS_CHAR_IN_ZONE: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		READ_TEXT_LABEL(label);
		zone = gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_DEFAULT);
		if (zone != -1)
			m_nIp += KEY_LENGTH_IN_SCRIPT;
		if (pPed->bInVehicle && pPed->m_pMyVehicle)
			pos = pPed->m_pMyVehicle->GetPosition();
		else
			pos = pPed->GetPosition();
		UpdateCompareFlag(gpTheZones->PointLiesWithinZone(&pos, gpTheZones->GetNavigationZone(zone)));
		return 0;
	}
	case COMMAND_SET_ZONE_CAR_DENSITY: {
		READ_TEXT_LABEL(label);
		zone = gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_INFO);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CollectParameters(&m_nIp, 2);
		if (zone < 0) {
			debug("Couldn't find zone - %s\n", label);
		}
		while (zone >= 0) {
			gpTheZones->SetCarDensity(zone, ScriptParams[0], ScriptParams[1]);
			zone = gpTheZones->FindNextZoneByLabelAndReturnIndex(label, ZONE_INFO);
		}
		return 0;
	}
	case COMMAND_SET_ZONE_PED_DENSITY: {
		READ_TEXT_LABEL(label);
		zone = gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_INFO);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CollectParameters(&m_nIp, 2);
		if (zone < 0) {
			debug("Couldn't find zone - %s\n", label);
		}
		while (zone >= 0) {
			gpTheZones->SetPedDensity(zone, ScriptParams[0], ScriptParams[1]);
			zone = gpTheZones->FindNextZoneByLabelAndReturnIndex(label, ZONE_INFO);
		}
		return 0;
	}
	case COMMAND_POINT_CAMERA_AT_PLAYER: {
		CollectParameters(&m_nIp, 3);
		TheCamera.TakeControl(nil, ScriptParams[1], ScriptParams[2], CAMCONTROL_SCRIPT);
		return 0;
	}
	case COMMAND_POINT_CAMERA_AT_CAR: {
		CollectParameters(&m_nIp, 3);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle)
			TheCamera.TakeControl(pVehicle, ScriptParams[1], ScriptParams[2], CAMCONTROL_SCRIPT);
		return 0;
	}
	case COMMAND_POINT_CAMERA_AT_CHAR: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed)
			TheCamera.TakeControl(pPed, ScriptParams[1], ScriptParams[2], CAMCONTROL_SCRIPT);
		return 0;
	}
	case COMMAND_RESTORE_CAMERA: TheCamera.Restore(); return 0;
	case COMMAND_SET_ZONE_PED_INFO: {
		READ_TEXT_LABEL(label);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CollectParameters(&m_nIp, 12);
		zone = gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_INFO);
		if (zone < 0) {
			debug("Couldn't find INFO zone - %s\n", label);
		}
		while (zone >= 0) {
			gpTheZones->SetZonePedInfo(zone, ScriptParams[0], ScriptParams[1], ScriptParams[2], ScriptParams[3],
				ScriptParams[4], ScriptParams[5], ScriptParams[6], ScriptParams[7], ScriptParams[8], ScriptParams[9],
				ScriptParams[10], ScriptParams[11]);
			zone = gpTheZones->FindNextZoneByLabelAndReturnIndex(label, ZONE_INFO);
		}
		return 0;
	}
	case COMMAND_SET_TIME_SCALE:
		CollectParameters(&m_nIp, 1);
		CTimer::SetTimeScale(GET_FLOAT_PARAM(0));
		return 0;
	case COMMAND_SET_FIXED_CAMERA_POSITION: {
		CollectParameters(&m_nIp, 6);
		TheCamera.SetCamPositionForFixedMode(CVector(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2)),
			CVector(GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5)));
		return 0;
	}
	case COMMAND_POINT_CAMERA_AT_POINT: {
		CollectParameters(&m_nIp, 4);
		float x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		TheCamera.TakeControlNoEntity(CVector(x, y, z), ScriptParams[3], CAMCONTROL_SCRIPT);
		return 0;
	}
	case COMMAND_ADD_BLIP_FOR_CAR_OLD: {
		CollectParameters(&m_nIp, 3);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		ScriptParams[0] =
			CRadar::SetEntityBlip(BLIP_CAR, ScriptParams[0], ScriptParams[1], (eBlipDisplay)ScriptParams[2]);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_ADD_BLIP_FOR_CHAR_OLD: {
		CollectParameters(&m_nIp, 3);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		ScriptParams[0] =
			CRadar::SetEntityBlip(BLIP_CHAR, ScriptParams[0], ScriptParams[1], (eBlipDisplay)ScriptParams[2]);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_REMOVE_BLIP:
		CollectParameters(&m_nIp, 1);
		CRadar::ClearBlip(ScriptParams[0]);
		return 0;
	case COMMAND_CHANGE_BLIP_COLOUR:
		CollectParameters(&m_nIp, 2);
		CRadar::ChangeBlipColour(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_DIM_BLIP:
		CollectParameters(&m_nIp, 2);
		CRadar::ChangeBlipBrightness(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_ADD_BLIP_FOR_COORD_OLD: {
		CollectParameters(&m_nIp, 5);
		float x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		ScriptParams[0] =
			CRadar::SetCoordBlip(BLIP_COORD, CVector(x, y, z), ScriptParams[3], (eBlipDisplay)ScriptParams[4]);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_CHANGE_BLIP_SCALE:
		CollectParameters(&m_nIp, 2);
		CRadar::ChangeBlipScale(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_SET_FADING_COLOUR:
		CollectParameters(&m_nIp, 3);
		TheCamera.SetFadeColour(ScriptParams[0], ScriptParams[1], ScriptParams[2]);
		return 0;
	case COMMAND_DO_FADE: {
		BeforeScriptFade();
		CollectParameters(&m_nIp, 2);
		float time = ScriptParams[0];
		if (time <= 2.0f)
			time = 0.0f;
		else
			time *= 0.001f;
		TheCamera.Fade(time, ScriptParams[1]);
		return 0;
	}
	case COMMAND_GET_FADING_STATUS:
		bResult = TheCamera.GetFadingStatusForScript();
		UpdateCompareFlag(bResult);
		return 0;
	case COMMAND_ADD_HOSPITAL_RESTART: {
		CollectParameters(&m_nIp, 4);
		float x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		float angle = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		CRestart::AddHospitalRestartPoint(CVector(x, y, z), angle);
		return 0;
	}
	case COMMAND_ADD_POLICE_RESTART: {
		CollectParameters(&m_nIp, 4);
		float x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		float angle = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		CRestart::AddPoliceRestartPoint(CVector(x, y, z), angle);
		return 0;
	}
	case COMMAND_OVERRIDE_NEXT_RESTART: {
		CollectParameters(&m_nIp, 4);
		float x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		float angle = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		CRestart::OverrideNextRestart(CVector(x, y, z), angle);
		return 0;
	}
	case COMMAND_GET_PLAYER_HEADING: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (pPlayer->m_pPed->bInVehicle && pPlayer->m_pPed->m_pMyVehicle)
			heading = RADTODEG(pPlayer->m_pPed->m_pMyVehicle->GetForward().Heading());
		else
			heading = RADTODEG(pPlayer->m_pPed->GetForward().Heading());
		if (heading < 0.0f)
			heading += 360.0f;
		if (heading > 360.0f)
			heading -= 360.0f;
		SET_FLOAT_PARAM(0, heading);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_PLAYER_HEADING: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (!pPlayer->m_pPed->bInVehicle) {
			pPlayer->m_pPed->m_fRotationCur = DEGTORAD(GET_FLOAT_PARAM(1));
			pPlayer->m_pPed->m_fRotationDest = pPlayer->m_pPed->m_fRotationCur;
			pPlayer->m_pPed->SetHeading(DEGTORAD(GET_FLOAT_PARAM(1)));
		}
		return 0;
	}
	case COMMAND_GET_CHAR_HEADING: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = pPed->bInVehicle ? pPed->m_pMyVehicle : nil;
		if (pVehicle)
			heading = RADTODEG(pVehicle->GetForward().Heading());
		else
			heading = RADTODEG(pPed->GetForward().Heading());
		if (heading < 0.0f)
			heading += 360.0f;
		if (heading > 360.0f)
			heading -= 360.0f;
		SET_FLOAT_PARAM(0, heading);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_CHAR_HEADING: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = pPed->bInVehicle ? pPed->m_pMyVehicle : nil;
		if (!pVehicle) {
			pPed->m_fRotationDest = pPed->m_fRotationCur = DEGTORAD(GET_FLOAT_PARAM(1));
			pPed->SetHeading(DEGTORAD(GET_FLOAT_PARAM(1)));
		}
		return 0;
	}
	case COMMAND_GET_CAR_HEADING: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		heading = pVehicle->GetForward().Heading();
		heading = RADTODEG(heading);
		if (heading < 0.0f)
			heading += 360.0f;
		if (heading > 360.0f)
			heading -= 360.0f;
		SET_FLOAT_PARAM(0, heading);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_CAR_HEADING: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->SetHeading(DEGTORAD(GET_FLOAT_PARAM(1)));
		return 0;
	}
	case COMMAND_GET_OBJECT_HEADING: {
		CollectParameters(&m_nIp, 1);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		heading = pObject->GetForward().Heading();
		heading = RADTODEG(heading);
		if (heading < 0.0f)
			heading += 360.0f;
		if (heading > 360.0f)
			heading -= 360.0f;
		SET_FLOAT_PARAM(0, heading);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_OBJECT_HEADING: {
		CollectParameters(&m_nIp, 2);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		CWorld::Remove(pObject);
		pObject->SetHeading(DEGTORAD(GET_FLOAT_PARAM(1)));
		pObject->GetMatrix().UpdateRW();
		pObject->UpdateRslNode();
		CWorld::Add(pObject);
		return 0;
	}
	case COMMAND_IS_PLAYER_TOUCHING_OBJECT: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
		if (pPlayer->m_pPed->bInVehicle && pPlayer->m_pPed->m_pMyVehicle)
			bResult = pPlayer->m_pPed->m_pMyVehicle->GetHasCollidedWith(pObject) != false;
		else
			bResult = pPlayer->m_pPed->GetHasCollidedWith(pObject) != false;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_SET_PLAYER_AMMO: {
		CollectParameters(&m_nIp, 3);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		pPlayer->m_pPed->SetAmmo((eWeaponType)ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	case COMMAND_SET_CHAR_AMMO: {
		CollectParameters(&m_nIp, 3);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->SetAmmo((eWeaponType)ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	case COMMAND_DECLARE_MISSION_FLAG:
		CTheScripts::OnAMissionFlag =
			(uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
		return 0;
	case COMMAND_IS_PLAYER_HEALTH_GREATER: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		bResult = false;
		if (pPlayer->m_pPed->m_fHealth > ScriptParams[1])
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CHAR_HEALTH_GREATER: {
		CollectParameters(&m_nIp, 2);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		bResult = false;
		if (pPed->m_fHealth > ScriptParams[1])
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CAR_HEALTH_GREATER: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		bResult = false;
		if (pVehicle->m_fHealth > ScriptParams[1])
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_ADD_BLIP_FOR_CAR: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		handle = CRadar::SetEntityBlip(BLIP_CAR, ScriptParams[0], 0, BLIP_DISPLAY_BOTH);
		CRadar::ChangeBlipScale(handle, 3);
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_ADD_BLIP_FOR_CHAR: {
		CollectParameters(&m_nIp, 1);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		handle = CRadar::SetEntityBlip(BLIP_CHAR, ScriptParams[0], 0, BLIP_DISPLAY_BOTH);
		CRadar::ChangeBlipScale(handle, 3);
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_ADD_BLIP_FOR_OBJECT: {
		CollectParameters(&m_nIp, 1);
		CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		handle = CRadar::SetEntityBlip(BLIP_OBJECT, ScriptParams[0], 1, BLIP_DISPLAY_BOTH);
		CRadar::ChangeBlipScale(handle, 3);
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_ADD_BLIP_FOR_CONTACT_POINT: {
		CollectParameters(&m_nIp, 3);
		float x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		handle = CRadar::SetCoordBlip(BLIP_CONTACT_POINT, CVector(x, y, z), 5, BLIP_DISPLAY_BOTH);
		CRadar::ChangeBlipScale(handle, 3);
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_ADD_BLIP_FOR_COORD: {
		CollectParameters(&m_nIp, 3);
		float x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		CRadar::GetActualBlipArrayIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		handle = CRadar::SetCoordBlip(BLIP_COORD, CVector(x, y, z), 4, BLIP_DISPLAY_BOTH);
		CRadar::ChangeBlipScale(handle, 3);
		ScriptParams[0] = handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_CHANGE_BLIP_DISPLAY:
		CollectParameters(&m_nIp, 2);
		CRadar::ChangeBlipDisplay(ScriptParams[0], (eBlipDisplay)ScriptParams[1]);
		return 0;
	case COMMAND_ADD_ONE_OFF_SOUND: {
		CollectParameters(&m_nIp, 4);
		if (ScriptParams[3] == SCRIPT_SOUND_PART_MISSION_COMPLETE)
			DMAudio.PlayFrontEndSound(SOUND_PART_MISSION_COMPLETE, 0);
		else if (ScriptParams[3] == SCRIPT_SOUND_RACE_START_3)
			DMAudio.PlayFrontEndSound(SOUND_RACE_START_3, 0);
		else if (ScriptParams[3] == SCRIPT_SOUND_RACE_START_2)
			DMAudio.PlayFrontEndSound(SOUND_RACE_START_2, 0);
		else if (ScriptParams[3] == SCRIPT_SOUND_RACE_START_1)
			DMAudio.PlayFrontEndSound(SOUND_RACE_START_1, 0);
		else if (ScriptParams[3] == SCRIPT_SOUND_RACE_START_GO)
			DMAudio.PlayFrontEndSound(SOUND_RACE_START_GO, 0);
		else if (ScriptParams[3] == SCRIPT_SOUND_AMMUNATION_BUY_WEAPON)
			DMAudio.PlayFrontEndSound(SOUND_PICKUP_WEAPON_BOUGHT, 0);
		else if (ScriptParams[3] == SCRIPT_SOUND_AMMUNATION_BUY_WEAPON_DENIED)
			DMAudio.PlayFrontEndSound(SOUND_GARAGE_NO_MONEY, 0);
		else if (ScriptParams[3] == SCRIPT_SOUND_IMRAN_ARM_BOMB)
			DMAudio.PlayFrontEndSound(SOUND_AMMUNATION_IMRAN_ARM_BOMB, 0);
		else if (ScriptParams[3] == SCRIPT_SOUND_FRONTEND_ENTER)
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
		else if (ScriptParams[3] == SCRIPT_SOUND_BEEP)
			DMAudio.PlayFrontEndSound(SOUND_BEEP, 0);
		else {
			obj = new cAudioScriptObject();
			obj->Posn.x = GET_FLOAT_PARAM(0);
			obj->Posn.y = GET_FLOAT_PARAM(1);
			obj->Posn.z = GET_FLOAT_PARAM(2);
			obj->AudioId = ScriptParams[3];
			obj->AudioEntity = AEHANDLE_NONE;
			DMAudio.CreateOneShotScriptObject(obj);
		}
		return 0;
	}
	case COMMAND_ADD_CONTINUOUS_SOUND: {
		CollectParameters(&m_nIp, 4);
		obj = new cAudioScriptObject();
		obj->Posn.x = GET_FLOAT_PARAM(0);
		obj->Posn.y = GET_FLOAT_PARAM(1);
		obj->Posn.z = GET_FLOAT_PARAM(2);
		obj->AudioId = ScriptParams[3];
		obj->AudioEntity = DMAudio.CreateLoopingScriptObject(obj);
		ScriptParams[0] = CPools::GetAudioScriptObjectPool()->GetIndex(obj);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_REMOVE_SOUND: {
		CollectParameters(&m_nIp, 1);
		obj = CPools::GetAudioScriptObjectPool()->GetAt(ScriptParams[0]);
		if (obj) {
			DMAudio.DestroyLoopingScriptObject(obj->AudioEntity);
			delete obj;
		} else {
			debug("REMOVE_SOUND - Sound doesn't exist\n");
		}
		return 0;
	}
	case COMMAND_IS_CAR_STUCK_ON_ROOF: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(CTheScripts::UpsideDownCars.HasCarBeenUpsideDownForAWhile(ScriptParams[0]));
		return 0;
	}
	}
	return -1;
}
//@@end 300

//@@400
int8
CRunningScript::ProcessCommands400To499(int32 command)
{
	CVector pos;
	CVector dir;
	CPed *pPed;
	CVehicle *pVehicle;
	CObject *pObject;
	CPlayerInfo *pPlayer;
	uint16 *text;
	float x, y, z;
	float infX, infY, supX, supY;
	uint32 i;
	switch (command) {
	case COMMAND_ADD_UPSIDEDOWN_CAR_CHECK: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CTheScripts::UpsideDownCars.AddCarToCheck(ScriptParams[0]);
		return 0;
	}
	case COMMAND_REMOVE_UPSIDEDOWN_CAR_CHECK: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CTheScripts::UpsideDownCars.RemoveCarFromCheck(ScriptParams[0]);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_WAIT_ON_FOOT: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_FLEE_ON_FOOT_TILL_SAFE: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_GUARD_SPOT: {
		CollectParameters(&m_nIp, 4);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_GUARD_SPOT, CVector(x, y, z));
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_GUARD_AREA: {
		CollectParameters(&m_nIp, 5);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		infX = GET_FLOAT_PARAM(1);
		infY = GET_FLOAT_PARAM(2);
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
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
		float centreX = (infX + supX) / 2;
		float centreY = (infY + supY) / 2;
		float ground = CWorld::FindGroundZForCoord(centreX, centreY);
		float radius;
		if (centreX - infX > centreY - infY)
			radius = centreX - infX;
		else
			radius = centreY - infY;
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_GUARD_SPOT, CVector(centreX, centreY, ground), radius);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_WAIT_IN_CAR: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_WAIT_IN_CAR);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_3D: PlayerInAreaCheckCommand(command, &m_nIp); return 0;
	case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_CHAR_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D: CharInAreaCheckCommand(command, &m_nIp); return 0;
	case COMMAND_IS_CAR_STOPPED_IN_AREA_2D:
	case COMMAND_IS_CAR_STOPPED_IN_AREA_3D: CarInAreaCheckCommand(command, &m_nIp); return 0;
	case COMMAND_LOCATE_CAR_2D:
	case COMMAND_LOCATE_STOPPED_CAR_2D:
	case COMMAND_LOCATE_CAR_3D:
	case COMMAND_LOCATE_STOPPED_CAR_3D: LocateCarCommand(command, &m_nIp); return 0;
	case COMMAND_GIVE_WEAPON_TO_PLAYER: {
		CollectParameters(&m_nIp, 3);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		CPlayerPed *pPlayerPed = pPlayer->m_pPed;
		pPlayerPed->m_nSelectedWepSlot = pPlayerPed->GiveWeapon((eWeaponType)ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	case COMMAND_GIVE_WEAPON_TO_CHAR: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->SetCurrentWeapon(pPed->GiveWeapon((eWeaponType)ScriptParams[1], ScriptParams[2]));
		if (pPed->bInVehicle && pPed->m_pMyVehicle)
			pPed->RemoveWeaponModel(
				CWeaponInfo::GetWeaponInfo(pPed->m_weapons[pPed->m_currentWeapon].m_eWeaponType)->m_nModelId);
		return 0;
	}
	case COMMAND_SET_PLAYER_CONTROL: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (FindPlayerPed()) {
			FindPlayerPed()->bIsLanding = false;
			FindPlayerPed()->bIsInTheAir = false;
			FindPlayerPed()->RestoreHeadingRate();
		}
		if (ScriptParams[1]) {
			pPlayer->MakePlayerSafe(false);
			if (FindPlayerPed()->m_nPedState != PED_DRIVING && !FindPlayerPed()->m_attachedTo)
				FindPlayerPed()->SetIdleAndResetAnim();
		} else {
			pPlayer->MakePlayerSafe(true);
			if (FindPlayerPed()->m_nPedState > PED_STATES_NO_AI && FindPlayerPed()->m_nPedState != PED_DRIVING &&
				TheCamera.GetScreenFadeStatus() == FADE_2)
				FindPlayerPed()->SetIdleAndResetAnim();
		}
		return 0;
	}
	case COMMAND_FORCE_WEATHER:
		CollectParameters(&m_nIp, 1);
		CWeather::ForceWeather(ScriptParams[0]);
		return 0;
	case COMMAND_FORCE_WEATHER_NOW:
		CollectParameters(&m_nIp, 1);
		CWeather::ForceWeatherNow(ScriptParams[0]);
		return 0;
	case COMMAND_RELEASE_WEATHER: CWeather::ReleaseWeather(); return 0;
	case COMMAND_SET_CURRENT_PLAYER_WEAPON: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (ScriptParams[1] == 0) {
			pPlayer->m_pPed->m_nSelectedWepSlot = 0;
		} else {
			for (i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
				if (pPlayer->m_pPed->m_weapons[i].m_eWeaponType == *(uint32 *)&ScriptParams[1])
					pPlayer->m_pPed->m_nSelectedWepSlot = i;
			}
		}
		return 0;
	}
	case COMMAND_SET_CURRENT_CHAR_WEAPON: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] == 0) {
			pPed->SetCurrentWeapon(0);
		} else {
			for (i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
				if (pPed->m_weapons[i].m_eWeaponType == *(uint32 *)&ScriptParams[1])
					pPed->SetCurrentWeapon(i);
			}
		}
		return 0;
	}
	case COMMAND_GET_OBJECT_COORDINATES: {
		CollectParameters(&m_nIp, 1);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		pos = pObject->GetPosition();
		SET_VECTOR_PARAM(0, pos);
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_SET_OBJECT_COORDINATES: {
		CollectParameters(&m_nIp, 4);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		pObject->Teleport(CVector(x, y, z));
		CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pObject);
		return 0;
	}
	case COMMAND_GET_GAME_TIMER:
		ScriptParams[0] = CTimer::GetTimeInMilliseconds();
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_TURN_CHAR_TO_FACE_COORD: {
		CollectParameters(&m_nIp, 4);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed->bInVehicle && pPed->m_pMyVehicle) {
			pVehicle = pPed->m_pMyVehicle;
			pos = pVehicle->GetPosition();
		} else {
			pVehicle = nil;
			pos = pPed->GetPosition();
		}
		dir = pos - CVector(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3));
		float heading = CGeneral::GetATanOfXY(dir.x, dir.y);
		heading += HALFPI;
		if (heading > TWOPI)
			heading -= TWOPI;
		if (!pVehicle) {
			pPed->m_fRotationCur = heading;
			pPed->m_fRotationDest = heading;
			pPed->SetHeading(heading);
		}
		return 0;
	}
	case COMMAND_TURN_PLAYER_TO_FACE_COORD: {
		CollectParameters(&m_nIp, 4);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (pPlayer->m_pPed->bInVehicle && pPlayer->m_pPed->m_pMyVehicle) {
			pVehicle = pPlayer->m_pPed->m_pMyVehicle;
			pos = pVehicle->GetPosition();
		} else {
			pVehicle = nil;
			pos = pPlayer->m_pPed->GetPosition();
		}
		dir = pos - CVector(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3));
		float heading = CGeneral::GetATanOfXY(dir.x, dir.y);
		heading += HALFPI;
		if (heading > TWOPI)
			heading -= TWOPI;
		if (!pVehicle) {
			pPlayer->m_pPed->m_fRotationCur = heading;
			pPlayer->m_pPed->m_fRotationDest = heading;
			pPlayer->m_pPed->SetHeading(heading);
		}
		return 0;
	}
	case COMMAND_STORE_WANTED_LEVEL: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		ScriptParams[0] = pPlayer->m_pPed->m_Wanted.GetWantedLevel();
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_IS_CAR_STOPPED: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(CTheScripts::IsVehicleStopped(pVehicle));
		return 0;
	}
	case COMMAND_MARK_CHAR_AS_NO_LONGER_NEEDED: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CTheScripts::CleanUpThisPed(pPed);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_MARK_CAR_AS_NO_LONGER_NEEDED: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CTheScripts::CleanUpThisVehicle(pVehicle);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CAR);
		return 0;
	}
	case COMMAND_MARK_OBJECT_AS_NO_LONGER_NEEDED: {
		CollectParameters(&m_nIp, 1);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		CTheScripts::CleanUpThisObject(pObject);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_OBJECT);
		return 0;
	}
	case COMMAND_DONT_REMOVE_CHAR: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_DONT_REMOVE_CAR: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CAR);
		return 0;
	}
	case COMMAND_DONT_REMOVE_OBJECT: {
		CollectParameters(&m_nIp, 1);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_OBJECT);
		return 0;
	}
	case COMMAND_CREATE_CHAR_AS_PASSENGER: {
		CollectParameters(&m_nIp, 4);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		switch (ScriptParams[2]) {
		case MI_COP:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_STREET;
			break;
		case MI_SWAT:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_SWAT;
			break;
		case MI_FBI:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_FBI;
			break;
		case MI_ARMY:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_ARMY;
			break;
		case MI_MEDIC:
			if (ScriptParams[1] == PEDTYPE_EMERGENCY)
				ScriptParams[2] = PEDTYPE_EMERGENCY;
			break;
		case MI_FIREMAN:
			if (ScriptParams[1] == PEDTYPE_FIREMAN)
				ScriptParams[2] = PEDTYPE_FIREMAN;
			break;
		default: break;
		}
		if (ScriptParams[1] == PEDTYPE_COP)
			pPed = new CCopPed((eCopType)ScriptParams[2]);
		else if (ScriptParams[1] == PEDTYPE_EMERGENCY || ScriptParams[1] == PEDTYPE_FIREMAN)
			pPed = new CEmergencyPed(ScriptParams[2]);
		else
			pPed = new CCivilianPed((ePedType)ScriptParams[1], ScriptParams[2]);
		pPed->CharCreatedBy = MISSION_CHAR;
		pPed->bRespondsToThreats = false;
		pPed->bAllowMedicsToReviveMe = false;
		pPed->bIsPlayerFriend = false;
		if (pVehicle->bIsBus)
			pPed->bRenderPedInCar = false;
		pos = pVehicle->GetPosition();
		pPed->SetPosition(pos);
		pPed->SetOrientation(0.0f, 0.0f, 0.0f);
		CPopulation::ms_nTotalMissionPeds++;
		pPed->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
		CWorld::Add(pPed);
		if (ScriptParams[3] < 0)
			pVehicle->AddPassenger(pPed);
		else
			pVehicle->AddPassenger(pPed, ScriptParams[3]);
		pPed->m_pMyVehicle = pVehicle;
		pPed->m_pMyVehicle->RegisterReference((CEntity **)&pPed->m_pMyVehicle);
		pPed->bInVehicle = true;
		pPed->SetPedState(PED_DRIVING);
		pPed->bUsesCollision = false;
		pPed->AddInCarAnims(pVehicle, false);
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
		StoreParameters(&m_nIp, 1);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_KILL_CHAR_ON_FOOT: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, pTarget);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_KILL_PLAYER_ON_FOOT: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, pPlayer->m_pPed);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_KILL_CHAR_ANY_MEANS: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, pTarget);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_KILL_PLAYER_ANY_MEANS: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_KILL_CHAR_ANY_MEANS, pPlayer->m_pPed);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_FLEE_PLAYER_ON_FOOT_TILL_SAFE: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pPlayer->m_pPed);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_FLEE_CHAR_ON_FOOT_ALWAYS: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pTarget);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_FLEE_PLAYER_ON_FOOT_ALWAYS: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS, pPlayer->m_pPed);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_GOTO_CHAR_ON_FOOT: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, pTarget);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_GOTO_PLAYER_ON_FOOT: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_GOTO_CHAR_ON_FOOT, pPlayer->m_pPed);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_LEAVE_CAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_ENTER_CAR_AS_PASSENGER: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, pVehicle);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_ENTER_CAR_AS_DRIVER: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, pVehicle);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_DESTROY_OBJECT: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_DESTROY_OBJECT, pObject);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_DESTROY_CAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_DESTROY_CAR, pVehicle);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_GOTO_AREA_ON_FOOT: {
		CollectParameters(&m_nIp, 5);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		infX = GET_FLOAT_PARAM(1);
		infY = GET_FLOAT_PARAM(2);
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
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
		float centreX = (infX + supX) / 2;
		float centreY = (infY + supY) / 2;
		float ground = CWorld::FindGroundZForCoord(centreX, centreY);
		float radius;
		if (centreX - infX > centreY - infY)
			radius = centreX - infX;
		else
			radius = centreY - infY;
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(centreX, centreY, ground), radius);
		return 0;
	}
	case COMMAND_SET_CHAR_AS_LEADER: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		pPed->SetObjective(OBJECTIVE_SET_LEADER, pTarget);
		return 0;
	}
	case COMMAND_SET_PLAYER_AS_LEADER: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		pPed->SetObjective(OBJECTIVE_SET_LEADER, pPlayer->m_pPed);
		return 0;
	}
	case COMMAND_LEAVE_GROUP: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->ClearLeader();
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_FOLLOW_ROUTE: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_FOLLOW_ROUTE, ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	case COMMAND_ADD_ROUTE_POINT: {
		CollectParameters(&m_nIp, 4);
		CRouteNode::AddRoutePoint(ScriptParams[0], GET_VECTOR_PARAM(1));
		return 0;
	}
	case COMMAND_PRINT_WITH_NUMBER_BIG: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 3);
		CMessages::AddBigMessageWithNumber(
			text, ScriptParams[1], ScriptParams[2] - 1, ScriptParams[0], -1, -1, -1, -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_NUMBER: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 3);
		CMessages::AddMessageWithNumber(text, ScriptParams[1], ScriptParams[2], ScriptParams[0], -1, -1, -1, -1, -1);
		return 0;
	}
	case COMMAND_PRINT_WITH_NUMBER_NOW: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 3);
		CMessages::AddMessageJumpQWithNumber(
			text, ScriptParams[1], ScriptParams[2], ScriptParams[0], -1, -1, -1, -1, -1, 1);
		return 0;
	}
	case COMMAND_PRINT_WITH_NUMBER_SOON: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 3);
		CMessages::AddMessageSoonWithNumber(
			text, ScriptParams[1], ScriptParams[2], ScriptParams[0], -1, -1, -1, -1, -1);
		return 0;
	}
	case COMMAND_SWITCH_ROADS_ON: {
		CollectParameters(&m_nIp, 6);
		infX = GET_FLOAT_PARAM(0);
		infY = GET_FLOAT_PARAM(1);
		float infZ = GET_FLOAT_PARAM(2);
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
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
		gpThePaths->SwitchRoadsOffInArea(infX, supX, infY, supY, infZ, supZ, false);
		return 0;
	}
	case COMMAND_SWITCH_ROADS_OFF: {
		CollectParameters(&m_nIp, 6);
		infX = GET_FLOAT_PARAM(0);
		infY = GET_FLOAT_PARAM(1);
		float infZ = GET_FLOAT_PARAM(2);
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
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
		gpThePaths->SwitchRoadsOffInArea(infX, supX, infY, supY, infZ, supZ, true);
		return 0;
	}
	case COMMAND_GET_NUMBER_OF_PASSENGERS: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		ScriptParams[0] = pVehicle->m_nNumPassengers;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_MAXIMUM_NUMBER_OF_PASSENGERS: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		ScriptParams[0] = pVehicle->m_nNumMaxPassengers;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_CAR_DENSITY_MULTIPLIER: {
		CollectParameters(&m_nIp, 1);
		CCarCtrl::CarDensityMultiplier = GET_FLOAT_PARAM(0);
		return 0;
	}
	case COMMAND_SET_CAR_HEAVY: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0) {
			pVehicle->bIsHeavy = true;
			pVehicle->m_fMass = 3.0f * pVehicle->pHandling->GetMass();
			pVehicle->m_fTurnMass = 5.0f * pVehicle->pHandling->GetTurnMass();
		} else {
			pVehicle->bIsHeavy = false;
			pVehicle->m_fMass = pVehicle->pHandling->GetMass();
			pVehicle->m_fTurnMass = pVehicle->pHandling->GetTurnMass();
		}
		return 0;
	}
	case COMMAND_CLEAR_CHAR_THREAT_SEARCH: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->m_fearFlags = 0;
		return 0;
	}
	case COMMAND_ACTIVATE_CRANE: {
		CollectParameters(&m_nIp, 10);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		infX = GET_FLOAT_PARAM(2);
		infY = GET_FLOAT_PARAM(3);
		supX = GET_FLOAT_PARAM(4);
		supY = GET_FLOAT_PARAM(5);
		if (supX < infX) {
			float temp = infX;
			x = GET_FLOAT_PARAM(0);
			y = GET_FLOAT_PARAM(1);
			infX = supX;
			supX = temp;
		}
		if (supY < infY) {
			float temp = infY;
			infY = supY;
			supY = temp;
		}
		CCranes::ActivateCrane(infX, supX, infY, supY, GET_FLOAT_PARAM(6), GET_FLOAT_PARAM(7), GET_FLOAT_PARAM(8),
			DEGTORAD(GET_FLOAT_PARAM(9)), false, false, x, y);
		return 0;
	}
	case COMMAND_DEACTIVATE_CRANE: {
		CollectParameters(&m_nIp, 2);
		CCranes::DeActivateCrane(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1));
		return 0;
	}
	case COMMAND_SET_MAX_WANTED_LEVEL: {
		CollectParameters(&m_nIp, 1);
		CWanted::SetMaximumWantedLevel(ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_CAR_IN_AIR_PROPER: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(pVehicle->m_nCollisionRecords == 0);
		return 0;
	}
	}
	return -1;
}
//@@end 400
