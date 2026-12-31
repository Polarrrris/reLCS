// Commands of the scripts, see Script.cpp
#include "illegalcopy.h"
#include "tostring.h"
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
extern int32 gIslandA, gIslandB; // set by command 1642
extern bool gDeveloperFlag;
extern bool gbEmergencyVehiclesEnabled;
void ClearMultiplayerSplashScreen();
bool IsPedPointerValid(CPed *ped);
extern uint8 gClockEventHour, gClockEventMinute; // Hud.cpp

#define METERS_PER_SECOND_TO_GAME_SPEED 0.02f

//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
PrintNowIfSubtitles(CRunningScript *script, uint16 *text, bool afterFade)
{
	script->CollectParameters(&script->m_nIp, 2);
	if (CMenuManager::m_PrefsShowSubtitles)
		CMessages::AddMessageJumpQ(text, ScriptParams[0], ScriptParams[1], afterFade, true);
	else
		CMessages::AddToPreviousBriefArray(text, -1, -1, -1, -1, -1, -1, nil);
}

//@@1600
int8
CRunningScript::ProcessCommands1600To1699(int32 command)
{
	CVector vec, target;
	CPed *pPed;
	CObject *pObject;
	uint16 *text;
	switch (command) {
	case COMMAND_ADD_NOODLES_DELIVERED:
		CollectParameters(&m_nIp, 1);
		CStats::NoodlesDelivered += ScriptParams[0];
		return 0;
	case COMMAND_REGISTER_TOP_SCRAPYARD_SCORE:
		CollectParameters(&m_nIp, 1);
		CStats::TopScrapyardScore = MaxF((float)ScriptParams[0], CStats::TopScrapyardScore);
		return 0;
	case COMMAND_REGISTER_TOP_9MM_SCORE:
		CollectParameters(&m_nIp, 1);
		CStats::Top9mmScore = MaxF((float)ScriptParams[0], CStats::Top9mmScore);
		return 0;
	case COMMAND_REGISTER_TOP_SCOOTER_SCORE:
		CollectParameters(&m_nIp, 1);
		CStats::TopScooterScore = MaxF((float)ScriptParams[0], CStats::TopScooterScore);
		return 0;
	case COMMAND_ADD_MONEY_MADE_FROM_TOURISTS:
		CollectParameters(&m_nIp, 1);
		CStats::MoneyMadeFromTourist += ScriptParams[0];
		return 0;
	case COMMAND_ADD_TOURISTS_TAKEN_TO_SPOT:
		CollectParameters(&m_nIp, 1);
		CStats::TouristsTakenToSpot += ScriptParams[0];
		return 0;
	case COMMAND_ADD_NUMBER_OF_EXPORTED_CARS:
		CollectParameters(&m_nIp, 1);
		CStats::NumberOfExportedCars += ScriptParams[0];
		return 0;
	case COMMAND_SET_TOTAL_NUMBER_OF_CARS_FOR_EXPORT:
		CollectParameters(&m_nIp, 1);
		CStats::TotalNumberOfCarsForExport = ScriptParams[0];
		return 0;
	case COMMAND_REGISTER_DIRT_BIKE_FASTEST_LAP:
		CollectParameters(&m_nIp, 2);
		CStats::RegisterDirtBikeFastestLap(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_UNUSED_1627: return 0;
	case COMMAND_REGISTER_DIRT_BIKE_FASTEST_TIME:
		CollectParameters(&m_nIp, 2);
		CStats::RegisterDirtBikeFastestTime(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_REGISTER_DIRT_BIKE_MOST_AIR:
		CollectParameters(&m_nIp, 1);
		CStats::MostDirtBikeAir = Max(CStats::MostDirtBikeAir, ScriptParams[0]);
		return 0;
	case COMMAND_DRAW_ARROW_MARKER_TO_TARGET: {
		uint32 ip = m_nIp;
		intptr id = (intptr)GetPointerToScriptVariable(&ip, 0);
		CollectParameters(&m_nIp, 10);
		vec.x = GET_FLOAT_PARAM(0);
		vec.y = GET_FLOAT_PARAM(1);
		vec.z = GET_FLOAT_PARAM(2);
		target.x = GET_FLOAT_PARAM(3);
		target.y = GET_FLOAT_PARAM(4);
		target.z = GET_FLOAT_PARAM(5);
		vec.z += GET_FLOAT_PARAM(9) + 7.0f;
		C3dMarkers::PlaceMarker(id, MARKERTYPE_ARROW2, vec, 3.2f, ScriptParams[6], ScriptParams[7], ScriptParams[8],
			200, 1, 1.0f, 1, &target, 0.0f, 0, 0);
		return 0;
	}
	case COMMAND_PRINT_NOW_AFTER_FADE: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 2);
		CMessages::AddMessageJumpQ(text, ScriptParams[0], ScriptParams[1], true, true);
		return 0;
	}
	case COMMAND_GET_PICKUP_VALUE:
		CollectParameters(&m_nIp, 1);
		ScriptParams[0] = CPickups::GetValue(ScriptParams[0]);
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_SET_PICKUP_VALUE:
		CollectParameters(&m_nIp, 2);
		CPickups::SetValue(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_IS_DEVELOPER: UpdateCompareFlag(gDeveloperFlag); return 0;
	case COMMAND_SET_DEVELOPER_FLAG:
		CollectParameters(&m_nIp, 1);
		gDeveloperFlag = ScriptParams[0] != 0;
		return 0;
	case COMMAND_REGISTER_TOP_WICHITA_SCORE:
		CollectParameters(&m_nIp, 1);
		CStats::TopWichitaScore = MaxF((float)ScriptParams[0], CStats::TopWichitaScore);
		return 0;
	case COMMAND_ATTACH_OBJECT_TO_CAR: {
		CollectParameters(&m_nIp, 5);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		CVehicle *car = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		pObject->AttachObjectToEntity(car, GET_VECTOR_PARAM(2));
		return 0;
	}
	case COMMAND_DETACH_OBJECT:
		CollectParameters(&m_nIp, 1);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		if (pObject && pObject->m_attachedTo)
			pObject->DettachObjectFromEntity();
		return 0;
	case COMMAND_SET_PAD_STICKS_MULTIPLIER:
		CollectParameters(&m_nIp, 2);
		CPad::GetPad(0)->m_fLeftStickMultiplier = GET_FLOAT_PARAM(0);
		CPad::GetPad(0)->m_fRightStickMultiplier = GET_FLOAT_PARAM(1);
		return 0;
	case COMMAND_PRINT_NOW_IF_SUBTITLES: {
		text = GetTextByKeyFromScript();
		PrintNowIfSubtitles(this, text, false);
		return 0;
	}
	case COMMAND_PRINT_NOW_IF_SUBTITLES_AFTER_FADE: {
		text = GetTextByKeyFromScript();
		PrintNowIfSubtitles(this, text, true);
		return 0;
	}
	case COMMAND_PRINT_NOW_NO_BRIEF: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 2);
		CMessages::AddMessageJumpQ(text, ScriptParams[0], ScriptParams[1], false, false);
		return 0;
	}
	case COMMAND_PRINT_WITH_NUMBER_NOW_NO_BRIEF: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 3);
		CMessages::AddMessageJumpQWithNumber(
			text, ScriptParams[1], ScriptParams[2], ScriptParams[0], -1, -1, -1, -1, -1, false);
		return 0;
	}
	case COMMAND_GET_ANGLE_BETWEEN_POINTS: {
		CollectParameters(&m_nIp, 4);
		float angle = CGeneral::GetAngleBetweenPoints(
			GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3));
		SET_FLOAT_PARAM(0, angle);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_OVERRIDE_CHAR_MOVE_ANIM: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->bOverrideMoveAnim = true;
		return 0;
	}
	case COMMAND_SWITCH_EMERGENCY_VEHICLES:
		CollectParameters(&m_nIp, 1);
		gbEmergencyVehiclesEnabled = ScriptParams[0] != 0;
		return 0;
	case COMMAND_UNLOCK_COSTUME:
		CollectParameters(&m_nIp, 1);
		CStats::AddUnlockedCostume(ScriptParams[0]);
		return 0;
	case COMMAND_CLEAR_MULTIPLAYER_SPLASH_SCREEN: ClearMultiplayerSplashScreen(); return 0;
	case COMMAND_PRINT_WITH_2_NUMBERS_NOW_NO_BRIEF: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 4);
		CMessages::AddMessageJumpQWithNumber(
			text, ScriptParams[2], ScriptParams[3], ScriptParams[0], ScriptParams[1], -1, -1, -1, -1, false);
		return 0;
	}
	case COMMAND_GET_OBJECT_ROTATION: {
		CollectParameters(&m_nIp, 1);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		vec.y = RADTODEG(Asin(pObject->GetForward().z));
		vec.z = RADTODEG(Atan2(-pObject->GetForward().x, pObject->GetForward().y));
		vec.x = RADTODEG(Atan2(-pObject->GetRight().z, pObject->GetUp().z));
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
	case COMMAND_SET_OBJECT_ROTATION_DEGREES: {
		CollectParameters(&m_nIp, 4);
		CObject *object = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		vec.x = DEGTORAD(GET_FLOAT_PARAM(2));
		vec.y = DEGTORAD(GET_FLOAT_PARAM(1));
		vec.z = DEGTORAD(GET_FLOAT_PARAM(3));
		object->SetRotation(vec);
		return 0;
	}
	case COMMAND_CHANGE_COUNTER_PREFIX: {
		uint32 offset = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
		CollectParameters(&m_nIp, 1);
		CUserDisplay::OnscnTimer.ChangeCounterPrefix(offset, ScriptParams[0] != 0);
		return 0;
	}
	case COMMAND_STORE_PLAYER_OUTFIT: {
		const char *outfit = (const char *)&CTheScripts::ScriptSpace[m_nIp];
		for (int32 i = 0; i < KEY_LENGTH_IN_SCRIPT; i++)
			CGameLogic::mStoredPlayerOutfit[i] = outfit[i];
		DebugPrintf("STORED PLAYOUR OUTFIT : %s\n", CGameLogic::mStoredPlayerOutfit);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		return 0;
	}
	case COMMAND_DISPLAY_ONSCREEN_COUNTER_WITH_STRING_2: {
		uint32 offset = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
		CollectParameters(&m_nIp, 2);
		TheText.Get((char *)&CTheScripts::ScriptSpace[m_nIp]);
		char onscreen_str[KEY_LENGTH_IN_SCRIPT];
		READ_TEXT_LABEL(onscreen_str);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CUserDisplay::OnscnTimer.AddCounter(offset, ScriptParams[1], onscreen_str, 0, ScriptParams[0], nil, 0);
		return 0;
	}
	case COMMAND_SET_PLAYER_AMMO_IN_CLIP: {
		CollectParameters(&m_nIp, 1);
		CWeapon *weapon = FindPlayerPed()->GetWeapon();
		if (weapon && ScriptParams[0] != 0)
			weapon->m_nAmmoInClip = ScriptParams[0];
		return 0;
	}
	case COMMAND_SET_CHAR_WAIT_STATE_ALWAYS: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		int32 time = ScriptParams[2];
		if (pPed) {
			if (time < 0)
				pPed->SetWaitState((eWaitState)ScriptParams[1], nil, true);
			else
				pPed->SetWaitState((eWaitState)ScriptParams[1], &time, true);
		}
		return 0;
	}
	case COMMAND_REGISTER_BEST_TIME_GO_GO_FAGGIO:
		CollectParameters(&m_nIp, 1);
		CStats::RegisterBestTimeGoGoFaggio(ScriptParams[0]);
		return 0;
	case COMMAND_LOCK_GARAGE:
		CollectParameters(&m_nIp, 2);
		CGarages::LockGarage(ScriptParams[0], ScriptParams[1] != 0);
		return 0;
	case COMMAND_IS_FINAL_GAME: UpdateCompareFlag(true); return 0;
	case COMMAND_SET_ALLOWED_COLLISION:
		CollectParameters(&m_nIp, 2);
		gIslandA = ScriptParams[0]; // the levels that ColStore.cpp keeps while going from one to the other
		gIslandB = ScriptParams[1];
		return 0;
	case COMMAND_REGISTER_GUARDIAN_ANGEL_HIGHEST_LEVELS:
		CollectParameters(&m_nIp, 3);
		CStats::GuardianAngelHighestLevelInd = Max(CStats::GuardianAngelHighestLevelInd, ScriptParams[0]);
		CStats::GuardianAngelHighestLevelCom = Max(CStats::GuardianAngelHighestLevelCom, ScriptParams[1]);
		CStats::GuardianAngelHighestLevelSub = Max(CStats::GuardianAngelHighestLevelSub, ScriptParams[2]);
		return 0;
	case COMMAND_DISPLAY_ONSCREEN_COUNTER_WITH_2_STRINGS: {
		uint32 offset = (uint8 *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) - CTheScripts::ScriptSpace;
		CollectParameters(&m_nIp, 3);
		TheText.Get((char *)&CTheScripts::ScriptSpace[m_nIp]);
		char onscreen_str[KEY_LENGTH_IN_SCRIPT];
		READ_TEXT_LABEL(onscreen_str);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		TheText.Get((char *)&CTheScripts::ScriptSpace[m_nIp]);
		char onscreen_str2[KEY_LENGTH_IN_SCRIPT];
		READ_TEXT_LABEL(onscreen_str2);
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		CUserDisplay::OnscnTimer.AddCounter(
			offset, ScriptParams[1], onscreen_str2, 0, ScriptParams[0], onscreen_str, ScriptParams[2]);
		return 0;
	}
	case COMMAND_GET_PLAYER_STORED_WEAPON:
		CollectParameters(&m_nIp, 1);
		ScriptParams[0] = CWorld::Players[ScriptParams[0]].m_pPed->m_storedWeapon;
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_DISABLE_PAUSE_MENU:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CMenuManager::m_bPauseMenuDisabled = 1;
		else
			CMenuManager::m_bPauseMenuDisabled = 0;
		return 0;
	case COMMAND_IS_AUDIO_CHANNEL_PLAYING:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(DMAudio.IsChannelPlaying(ScriptParams[0]));
		return 0;
	case COMMAND_SET_CLOCK_EVENT_WARNING:
		CollectParameters(&m_nIp, 3);
		if (gClockEventWarning == 0 || ScriptParams[2] == 0) {
			gClockEventHour = ScriptParams[0];
			gClockEventMinute = ScriptParams[1];
			gClockEventWarning = ScriptParams[2];
			gClockWarningOn = 0;
		}
		return 0;
	case COMMAND_SET_EXTRA_COLOUR_LIGHT_DIR:
		CollectParameters(&m_nIp, 3);
		CWeather::ExtraColourLightDir.x = GET_FLOAT_PARAM(0);
		CWeather::ExtraColourLightDir.y = GET_FLOAT_PARAM(1);
		CWeather::ExtraColourLightDir.z = GET_FLOAT_PARAM(2);
		CWeather::ExtraColourLightDir.Normalise();
		return 0;
	case COMMAND_SET_CHAR_CAN_BE_TARGETTED_BY_LEADER: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		//! @bug only two parameters are read, the third is an older value
		if (ScriptParams[2] != 0)
			pPed->bCanBeTargettedByLeader = ScriptParams[2];
		else
			pPed->bCanBeTargettedByLeader = false;
		return 0;
	}
	case COMMAND_PRINT_HELP_NO_BRIEF: {
		text = GetTextByKeyFromScript();
		CHud::SetHelpMessage(text, false, false, false);
		return 0;
	}
	case COMMAND_PRINT_HELP_FOREVER_NO_BRIEF: {
		text = GetTextByKeyFromScript();
		CHud::SetHelpMessage(text, false, true, false);
		return 0;
	}
	case COMMAND_PRINT_HELP_ALWAYS_NO_BRIEF: {
		CHud::mAlwaysAllowHelpText = true;
		text = GetTextByKeyFromScript();
		CHud::SetHelpMessage(text, false, false, false);
		return 0;
	}
	case COMMAND_PRINT_HELP_FOREVER_ALWAYS_NO_BRIEF: {
		CHud::mAlwaysAllowHelpText = true;
		text = GetTextByKeyFromScript();
		CHud::SetHelpMessage(text, false, true, false);
		return 0;
	}
	case COMMAND_SET_CAR_IS_REWARD: {
		CollectParameters(&m_nIp, 2);
		CVehicle *car = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			car->bIsReward = true;
		else
			car->bIsReward = false;
		return 0;
	}
	case COMMAND_FREEZE_PLAYER_GROUP: {
		CollectParameters(&m_nIp, 2);
		CPed *player = CWorld::Players[ScriptParams[0]].m_pPed;
		if (player) {
			for (int32 i = 0; i < CPools::GetPedPool()->GetSize(); i++) {
				CPed *ped = CPools::GetPedPool()->GetSlot(i);
				if (ped && IsPedPointerValid(ped) &&
					(ped->m_leader == player ||
						(ped->m_pedInObjective == player && ped->m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION))) {
					if (ScriptParams[1] != 0)
						ped->bIsFrozen = true;
					else
						ped->bIsFrozen = false;
				}
			}
		}
		return 0;
	}
	}
	return -1;
}
//@@end 1600

// Turns it on the spot
void
CPlaceable::SetRotation(float x, float y, float z)
{
	CVector pos = GetPosition();
	SetRotate(x, y, z);
	Translate(pos.x, pos.y, pos.z);
}
