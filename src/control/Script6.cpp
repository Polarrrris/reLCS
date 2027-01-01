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
#include "carai.h"
#include "credits.h"
#include "damagemanager.h"
#include "usertracks.h"
#include "explosion.h"
#include "render.h"
#include "bulletinfo.h"
#ifdef LCS_LIBRW
#include "missionretry.h"
#endif
PC_ONLY(void ScriptLoaded(int32 mission);) // TestActivity.cpp

#define PICKUP_PLACEMENT_OFFSET 0.5f
#define PED_FIND_Z_OFFSET 5.0f
#define GAME_SPEED_TO_METERS_PER_SECOND 50.0f

#define METERS_PER_SECOND_TO_GAME_SPEED 0.02f

extern int16 nEnterCarRangeMultiplier, nThreatReactionRangeMultiplier; // 3d8628, 3d862a
void LoadSplash(const char *name);
#define FEET_IN_METER 3.3333333f
#define COP_PED_FIND_Z_OFFSET 10.0f

bool
CRunningScript::ThisIsAValidRandomCop(uint32 mi, int cop, int swat, int fbi, int army, int miami)
{
	switch (mi) {
	case MI_COP:
		if (cop)
			return true;
		break;
	case MI_SWAT:
		if (swat)
			return true;
		break;
	case MI_FBI:
		if (fbi)
			return true;
		break;
	case MI_ARMY:
		if (army)
			return true;
		break;
	case MI_VICE1:
	case MI_VICE2:
	case MI_VICE3:
	case MI_VICE4:
	case MI_VICE5:
	case MI_VICE6:
	case MI_VICE7:
	case MI_VICE8:
		if (miami)
			return true;
		break;
	}
	return false;
}

bool
CRunningScript::ThisIsAValidRandomPed(uint32 pedtype, int civ, int gang, int criminal)
{
	switch (pedtype) {
	case PEDTYPE_CIVMALE:
	case PEDTYPE_CIVFEMALE:
		if (civ)
			return true;
		break;
	case PEDTYPE_GANG1:
	case PEDTYPE_GANG2:
	case PEDTYPE_GANG3:
	case PEDTYPE_GANG4:
	case PEDTYPE_GANG5:
	case PEDTYPE_GANG6:
	case PEDTYPE_GANG7:
	case PEDTYPE_GANG8:
	case PEDTYPE_GANG9:
		if (gang)
			return true;
		break;
	case PEDTYPE_CRIMINAL:
	case PEDTYPE_PROSTITUTE:
		if (criminal)
			return true;
		break;
	}
	return false;
}

//@@1000
// Like CPed::IsPedInControl, but with the driving and dying states taken out one by one, name ours
//! MAYBE: this helper and the next one are ours, whether the original had them is not known
static inline bool
IsPedFreeToAct_(CPed *pPed)
{
	if (pPed->m_nPedState >= 4 && pPed->m_nPedState != 36) {
		if (pPed->m_nPedState < 38)
			return false;
	}
	if (pPed->m_nPedState >= 41) {
		if (pPed->m_nPedState < 46)
			return false;
	}
	if (pPed->m_nPedState >= 47) {
		if (pPed->m_nPedState < 63)
			return false;
	}
	return !pPed->bIsInTheAir && !pPed->bIsLanding && pPed->m_fHealth > 0.0f;
}
static inline void
SetRadioChannelCommand(CRunningScript *script)
{
	script->CollectParameters(&script->m_nIp, 2);
	if (!cUserTracks::Instance()->IsActive())
		DMAudio.SetRadioChannel(ScriptParams[0], ScriptParams[1]);
}

int8
CRunningScript::ProcessCommands1000To1099(int32 command)
{
	uint32 threats;
	CVector offset, result, unused; //! GUESS: unused: inferred from the size of the frame
	float infX, infY, infZ, supX, supY, supZ;
	float x, y, z;
	CPlayerInfo *pPlayer;
	bool bResult;
	CPed *pPed;
	CVehicle *pVehicle;
	CObject *pObject;
	switch (command) {
	case COMMAND_IS_CHAR_IN_CONTROL: {
		CollectParameters(&m_nIp, 1);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(pPed->IsPedInControl());
		return 0;
	}
	case COMMAND_SET_GENERATE_CARS_AROUND_CAMERA:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CCarCtrl::bCarsGeneratedAroundCamera = true;
		else
			CCarCtrl::bCarsGeneratedAroundCamera = false;
		return 0;
	case COMMAND_CLEAR_SMALL_PRINTS:
		CMessages::ClearSmallMessagesOnly();
		CHud::ClearSmallMessages();
		return 0;
	case COMMAND_LOAD_AND_LAUNCH_MISSION: return 0;
	case COMMAND_HAS_MILITARY_CRANE_COLLECTED_ALL_CARS:
		UpdateCompareFlag(CCranes::HaveAllCarsBeenCollectedByMilitaryCrane());
		return 0;
	case COMMAND_SET_UPSIDEDOWN_CAR_NOT_DAMAGED: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CAutomobile *pCar = (CAutomobile *)pVehicle;
		if (ScriptParams[1] != 0)
			pCar->bNotDamagedUpsideDown = true;
		else
			pCar->bNotDamagedUpsideDown = false;
		return 0;
	}
	case COMMAND_CAN_PLAYER_START_MISSION: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (((pPlayer->m_pPed->GetPedState() < 4 || pPlayer->m_pPed->GetPedState() >= 38 ||
				 pPlayer->m_pPed->GetPedState() == 36) &&
				(pPlayer->m_pPed->GetPedState() < 41 || pPlayer->m_pPed->GetPedState() >= 46) &&
				(pPlayer->m_pPed->GetPedState() < 47 || pPlayer->m_pPed->GetPedState() >= 63) &&
				!pPlayer->m_pPed->bIsInTheAir && !pPlayer->m_pPed->bIsLanding && pPlayer->m_pPed->m_fHealth > 0.0f) ||
			pPlayer->m_pPed->GetPedState() == PED_DRIVING)
			bResult = true;
		else
			bResult = false;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_MAKE_PLAYER_SAFE_FOR_CUTSCENE: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		CPad::GetPad(ScriptParams[0])->SetDisablePlayerControls(0x80);
		pPlayer->MakePlayerSafe(true);
		CCutsceneMgr::ms_cutsceneProcessing = true;
		return 0;
	}
	case COMMAND_USE_TEXT_COMMANDS:
		CollectParameters(&m_nIp, 1);
		CTheScripts::UseTextCommands = (ScriptParams[0] != 0) ? 2 : 1;
		return 0;
	case COMMAND_SET_THREAT_FOR_PED_TYPE:
		CollectParameters(&m_nIp, 2);
		threats = CPedType::GetThreats(ScriptParams[0]);
		threats |= ScriptParams[1];
		CPedType::SetThreats(ScriptParams[0], threats);
		return 0;
	case COMMAND_CLEAR_THREAT_FOR_PED_TYPE:
		CollectParameters(&m_nIp, 2);
		threats = CPedType::GetThreats(ScriptParams[0]);
		threats &= ~ScriptParams[1];
		CPedType::SetThreats(ScriptParams[0], threats);
		return 0;
	case COMMAND_GET_CAR_COLOURS: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		ScriptParams[0] = pVehicle->m_currentColour1;
		ScriptParams[1] = pVehicle->m_currentColour2;
		StoreParameters(&m_nIp, 2);
		return 0;
	}
	case COMMAND_SET_ALL_CARS_CAN_BE_DAMAGED:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CWorld::SetAllCarsCanBeDamaged(true);
		else {
			CWorld::SetAllCarsCanBeDamaged(false);
			CWorld::ExtinguishAllCarFiresInArea(FindPlayerCoors(), 4000.0f);
		}
		return 0;
	case COMMAND_SET_CAR_CAN_BE_DAMAGED: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pVehicle->SetCanBeDamaged(true);
		else {
			pVehicle->ExtinguishCarFire();
			pVehicle->bCanBeDamaged = false;
		}
		return 0;
	}
	case COMMAND_SET_CHARS_CHATTING: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CPed *pPed2 = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		pPed->SetChat(pPed2, ScriptParams[2]);
		pPed2->SetChat(pPed, ScriptParams[2]);
		return 0;
	}
	case COMMAND_SET_DRUNK_INPUT_DELAY: {
		CollectParameters(&m_nIp, 2);
		CPad::GetPad(ScriptParams[0])->SetDrunkInputDelay(ScriptParams[1]);
		return 0;
	}
	case COMMAND_SET_CHAR_MONEY: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->m_nPedMoney = ScriptParams[1];
		pPed->bMoneyHasBeenGivenByScript = true;
		return 0;
	}
	case COMMAND_GET_OFFSET_FROM_OBJECT_IN_WORLD_COORDS: {
		CollectParameters(&m_nIp, 4);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		offset = CVector(x, y, z);
		result = Multiply3x3(pObject->GetMatrix(), offset);
		result += pObject->GetPosition();
		ScriptParams[0] = *(int32 *)&result.x;
		ScriptParams[1] = *(int32 *)&result.y;
		ScriptParams[2] = *(int32 *)&result.z;
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_REGISTER_LIFE_SAVED: CStats::AnotherLifeSavedWithAmbulance(); return 0;
	case COMMAND_REGISTER_CRIMINAL_CAUGHT: CStats::AnotherCriminalCaught(); return 0;
	case COMMAND_REGISTER_AMBULANCE_LEVEL:
		CollectParameters(&m_nIp, 1);
		CStats::RegisterLevelAmbulanceMission(ScriptParams[0]);
		return 0;
	case COMMAND_REGISTER_FIRE_EXTINGUISHED: CStats::AnotherFireExtinguished(); return 0;
	case COMMAND_TURN_PHONE_ON:
		CollectParameters(&m_nIp, 1);
		gPhoneInfo.m_aPhones[ScriptParams[0]].m_nState = PHONE_STATE_9;
		return 0;
	case COMMAND_GET_OFFSET_FROM_CAR_IN_WORLD_COORDS: {
		CollectParameters(&m_nIp, 4);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		offset = CVector(x, y, z);
		result = Multiply3x3(pVehicle->GetMatrix(), offset);
		result += pVehicle->GetPosition();
		ScriptParams[0] = *(int32 *)&result.x;
		ScriptParams[1] = *(int32 *)&result.y;
		ScriptParams[2] = *(int32 *)&result.z;
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_SET_TOTAL_NUMBER_OF_KILL_FRENZIES:
		CollectParameters(&m_nIp, 1);
		CStats::SetTotalNumberKillFrenzies(ScriptParams[0]);
		return 0;
	case COMMAND_BLOW_UP_RC_BUGGY: CWorld::Players[CWorld::PlayerInFocus].BlowUpRCBuggy(true); return 0;
	case COMMAND_IS_FRENCH_GAME: UpdateCompareFlag(CGame::frenchGame); return 0;
	case COMMAND_IS_GERMAN_GAME: UpdateCompareFlag(CGame::germanGame); return 0;
	case COMMAND_CLEAR_MISSION_AUDIO:
		CollectParameters(&m_nIp, 1);
		DMAudio.ClearMissionAudio(ScriptParams[0] - 1);
		return 0;
	case COMMAND_SET_CHAR_USE_PEDNODE_SEEK: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0) {
			pPed->m_pNextPathNode = nil;
			pPed->bUsePedNodeSeek = true;
		} else
			pPed->bUsePedNodeSeek = false;
		return 0;
	}
	case COMMAND_SET_GET_OUT_OF_JAIL_FREE:
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (ScriptParams[1] != 0)
			pPlayer->m_bGetOutOfJailFree = true;
		else
			pPlayer->m_bGetOutOfJailFree = false;
		return 0;
	case COMMAND_SET_FREE_HEALTH_CARE:
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (ScriptParams[1] != 0)
			pPlayer->m_bGetOutOfHospitalFree = true;
		else
			pPlayer->m_bGetOutOfHospitalFree = false;
		return 0;
	case COMMAND_LOAD_AND_LAUNCH_MISSION_INTERNAL: {
		CollectParameters(&m_nIp, 1);
		if (CTheScripts::NumberOfExclusiveMissionScripts > 0) {
			if (ScriptParams[0] <= 65533)
				return 0;
			ScriptParams[0] = 65535 - ScriptParams[0];
		}
		PC_ONLY(ScriptLoaded(ScriptParams[0]);)
		REPLAY(SaveBeforeMission(ScriptParams[0]);)
		CTimer::Suspend();
		int32 offset = CTheScripts::MultiScriptArray[ScriptParams[0]];
		int32 size = CTheScripts::MultiScriptArray[ScriptParams[0] + 1] - offset;
		if (size <= 0)
			size = CTheScripts::LargestMissionScriptSize;
		int32 file = gScriptsFile;
		CFileMgr::Seek(file, offset + 8, 0);
		CFileMgr::Read(file, (char *)&CTheScripts::ScriptSpace[CTheScripts::MainScriptSize], size);
		CRunningScript *pMissionScript = CTheScripts::StartNewScript(CTheScripts::MainScriptSize);
		CTimer::Resume();
		pMissionScript->m_bIsMissionScript = true;
		pMissionScript->m_bMissionFlag = true;
		CTheScripts::bAlreadyRunningAMissionScript = true;
		memset(&CTheScripts::ScriptSpace[CTheScripts::FirstMissionVar * 4 + 8], 0, CTheScripts::NumMissionVars * 4);
		pMissionScript->Process();
		return 0;
	}
	case COMMAND_SET_OBJECT_DRAW_LAST: {
		CollectParameters(&m_nIp, 2);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pObject->bDrawLast = true;
		else
			pObject->bDrawLast = false;
		return 0;
	}
	case COMMAND_GET_AMMO_IN_PLAYER_WEAPON: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		ScriptParams[0] = 0;
		for (int32 i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
			if (pPlayer->m_pPed->m_weapons[i].m_eWeaponType == ScriptParams[1])
				ScriptParams[0] = pPlayer->m_pPed->m_weapons[i].m_nAmmoTotal;
		}
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_CHAR_SAY: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		switch (ScriptParams[1]) {
		case 15: pPed->Say(SOUND_PED_147); break;
		}
		return 0;
	}
	case COMMAND_SET_NEAR_CLIP:
		CollectParameters(&m_nIp, 1);
		TheCamera.SetNearClipScript(GET_FLOAT_PARAM(0));
		return 0;
	case COMMAND_SET_RADIO_CHANNEL: SetRadioChannelCommand(this); return 0;
	case COMMAND_DOES_GARAGE_CONTAIN_CAR: {
		CollectParameters(&m_nIp, 2);
		CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		bResult = CGarages::IsThisCarWithinGarageArea(ScriptParams[0], pVehicle);
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_SET_CAR_TRACTION: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		float fTraction = GET_FLOAT_PARAM(1);
		if (pVehicle->m_vehType == VEHICLE_TYPE_CAR)
			((CAutomobile *)pVehicle)->m_fTraction = fTraction;
		else
			((CBike *)pVehicle)->m_fTraction = fTraction;
		return 0;
	}
	case COMMAND_ARE_MEASUREMENTS_IN_METRES:
		bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	case COMMAND_CONVERT_METRES_TO_FEET: {
		CollectParameters(&m_nIp, 1);
		SET_FLOAT_PARAM(0, GET_FLOAT_PARAM(0) * FEET_IN_METER);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_MARK_ROADS_BETWEEN_LEVELS: {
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
		gpThePaths->MarkRoadsBetweenLevelsInArea(infX, supX, infY, supY, infZ, supZ);
		return 0;
	}
	case COMMAND_SET_CAR_AVOID_LEVEL_TRANSITIONS: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pVehicle->AutoPilot.m_bStayInCurrentLevel = true;
		else
			pVehicle->AutoPilot.m_bStayInCurrentLevel = false;
		return 0;
	}
	case COMMAND_CLEAR_AREA_OF_CHARS: {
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
		CWorld::ClearPedsFromArea(infX, infY, infZ, supX, supY, supZ);
		return 0;
	}
	case COMMAND_SET_TOTAL_NUMBER_OF_MISSIONS:
		CollectParameters(&m_nIp, 1);
		if (CGame::germanGame)
			CStats::SetTotalNumberMissions(ScriptParams[0] - 2);
		else
			CStats::SetTotalNumberMissions(ScriptParams[0]);
		return 0;
	case COMMAND_CONVERT_METRES_TO_FEET_INT:
		CollectParameters(&m_nIp, 1);
		ScriptParams[0] = (float)ScriptParams[0] * FEET_IN_METER;
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_REGISTER_FASTEST_TIME:
		CollectParameters(&m_nIp, 2);
		CStats::RegisterFastestTime(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_REGISTER_HIGHEST_SCORE:
		CollectParameters(&m_nIp, 2);
		CStats::RegisterHighestScore(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_WARP_CHAR_INTO_CAR_AS_PASSENGER: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		if (ScriptParams[2] < 0)
			pPed->WarpPedIntoCarAsPassenger(pVehicle, ScriptParams[2]);
		else
			pPed->WarpPedIntoCarAsPassenger(pVehicle, ScriptParams[2]);
		return 0;
	}
	case COMMAND_IS_CAR_PASSENGER_SEAT_FREE: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		bResult = false;
		if (ScriptParams[1] < pVehicle->m_nNumMaxPassengers)
			bResult = pVehicle->pPassengers[ScriptParams[1]] == nil;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_GET_CHAR_IN_CAR_PASSENGER_SEAT: {
		CollectParameters(&m_nIp, 2);
		CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CPed *pPassenger = pVehicle->pPassengers[ScriptParams[1]];
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPassenger);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_CHAR_IS_CHRIS_CRIMINAL: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bChrisCriminal = true;
		else
			pPed->bChrisCriminal = false;
		return 0;
	}
	case COMMAND_START_CREDITS:
		CollectParameters(&m_nIp, 1);
		CCredits::Start(ScriptParams[0]);
		return 0;
	case COMMAND_STOP_CREDITS: CCredits::Stop(); return 0;
	case COMMAND_ARE_CREDITS_FINISHED: UpdateCompareFlag(CCredits::AreCreditsDone()); return 0;
	case COMMAND_CREATE_SINGLE_PARTICLE: {
		CollectParameters(&m_nIp, 8);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		CParticle::AddParticle(
			(tParticleType)ScriptParams[0], CVector(x, y, z), GET_VECTOR_PARAM(4), nil, GET_FLOAT_PARAM(7), 0, 0, 0, 0);
		return 0;
	}
	case COMMAND_SET_MUSIC_DOES_FADE:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			TheCamera.m_bIgnoreFadingStuffForMusic = false;
		else
			TheCamera.m_bIgnoreFadingStuffForMusic = true;
		return 0;
	case COMMAND_PLAY_END_OF_GAME_TUNE:
		DMAudio.ChangeMusicMode(0);
		DMAudio.PlayFrontEndTrack(63, 1, 1);
		return 0;
	case COMMAND_STOP_END_OF_GAME_TUNE:
		DMAudio.StopCutSceneMusic();
		DMAudio.ChangeMusicMode(1);
		return 0;
	case COMMAND_GET_CAR_MODEL: {
		CollectParameters(&m_nIp, 1);
		CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		ScriptParams[0] = pVehicle->GetModelIndex();
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_IS_PLAYER_SITTING_IN_CAR: {
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		bResult = false;
		if (pPlayer->m_pPed->GetPedState() == PED_DRIVING && pPlayer->m_pPed->m_objective != OBJECTIVE_LEAVE_CAR)
			bResult = pPlayer->m_pPed->m_pMyVehicle == pVehicle;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_PLAYER_SITTING_IN_ANY_CAR: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if ((pPlayer->m_pPed->GetPedState() == PED_DRIVING && pPlayer->m_pPed->m_objective != OBJECTIVE_LEAVE_CAR) ||
			(pPlayer->m_pPed->m_objective == OBJECTIVE_LEAVE_CAR && pPlayer->m_pPed->GetPedState() != PED_EXIT_CAR))
			bResult = true;
		else
			bResult = false;
		UpdateCompareFlag(bResult != false);
		return 0;
	}
	case COMMAND_ARE_ANY_CAR_CHEATS_ACTIVATED: {
		bResult = CVehicle::bAllDodosCheat || CVehicle::bCheat3 || CVehicle::bHoverCheat || CVehicle::bCheat8 ||
			CVehicle::bCheat9;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_SET_CHAR_SUFFERS_CRITICAL_HITS: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pPed->bNoCriticalHits = false;
		else
			pPed->bNoCriticalHits = true;
		return 0;
	}
	case COMMAND_IS_CHAR_SITTING_IN_CAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		bResult = false;
		if (pPed->GetPedState() == PED_DRIVING && pPed->m_objective != OBJECTIVE_LEAVE_CAR)
			bResult = pPed->m_pMyVehicle == pVehicle;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CHAR_SITTING_IN_ANY_CAR: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed->GetPedState() == PED_DRIVING && pPed->m_objective != OBJECTIVE_LEAVE_CAR)
			bResult = true;
		else
			bResult = false;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_PLAYER_ON_FOOT: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		bResult = !pPlayer->m_pPed->bInVehicle &&
			!(pPlayer->m_pPed->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER ||
				pPlayer->m_pPed->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER);
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CHAR_ON_FOOT: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		bResult = !pPed->bInVehicle &&
			!(pPed->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER ||
				pPed->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER);
		UpdateCompareFlag(bResult);
		return 0;
	}
	}
	return -1;
}
//@@end 1000

//@@1100
int8
CRunningScript::ProcessCommands1100To1199(int32 command)
{
	CVector unused1, unused2; //! GUESS: unused, inferred from the size of the frame
	char tmp[64];
	int32 i;
	uint32 j;
	float x, y, z; // on the stack in all cases, because GET_DEAD_CHAR_PICKUP_COORDS takes their addresses
	bool bResult;
	CPlayerInfo *pPlayer;
	CPed *pPed;
	CVehicle *pVehicle;
	CObject *pObject;
	uint8 c;
	switch (command) {
	case COMMAND_LOAD_SPLASH_SCREEN:
		READ_TEXT_LABEL(tmp);
		for (c = 0; c < KEY_LENGTH_IN_SCRIPT; c++) {
			if (tmp[c] >= 'A' && tmp[c] <= 'Z')
				tmp[c] += 'a' - 'A';
		}
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		LoadSplash(tmp);
		return 0;
	case COMMAND_LOAD_END_OF_GAME_TUNE: return 0;
	case COMMAND_GET_CLOSEST_OBJECT_OF_TYPE: return 0;
	case COMMAND_SET_JAMES_CAR_ON_PATH_TO_PLAYER: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, FindPlayerCoors(), false);
		return 0;
	}
	case COMMAND_ENABLE_PLAYER_CONTROL_CAMERA: CPad::GetPad(0)->SetEnablePlayerControls(1); return 0;
	case COMMAND_SET_OBJECT_ROTATION: {
		CollectParameters(&m_nIp, 4);
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		CWorld::Remove(pObject);
		pObject->SetOrientation(
			DEGTORAD(GET_FLOAT_PARAM(1)), DEGTORAD(GET_FLOAT_PARAM(2)), DEGTORAD(GET_FLOAT_PARAM(3)));
		pObject->GetMatrix().UpdateRW();
		pObject->UpdateRslNode();
		CWorld::Add(pObject);
		return 0;
	}
	case COMMAND_GET_DEBUG_CAMERA_COORDINATES:
		ScriptParams[0] = *(int32 *)&TheCamera.Cams[2].Source.x;
		ScriptParams[1] = *(int32 *)&TheCamera.Cams[2].Source.y;
		ScriptParams[2] = *(int32 *)&TheCamera.Cams[2].Source.z;
		StoreParameters(&m_nIp, 3);
		return 0;
	case COMMAND_IS_PLAYER_TARGETTING_CHAR: {
		bResult = false;
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[1]);
		CEntity *pTarget = pPlayer->m_pPed->m_pPointGunAt;
		if (pTarget && pTarget->IsPed())
			bResult = pTarget == pPed;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_PLAYER_TARGETTING_OBJECT: {
		bResult = false;
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		pObject = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
		CEntity *pTarget = pPlayer->m_pPed->m_pPointGunAt;
		if (pTarget && pTarget->IsObject())
			bResult = pTarget == pObject;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_TERMINATE_ALL_SCRIPTS_WITH_THIS_NAME: {
		READ_TEXT_LABEL(tmp);
		for (c = 0; c < KEY_LENGTH_IN_SCRIPT; c++) {
			if (tmp[c] >= 'A' && tmp[c] <= 'Z')
				tmp[c] += 'a' - 'A';
		}
		m_nIp += KEY_LENGTH_IN_SCRIPT;
		strcmp(m_abScriptName, tmp); // the result is not used
		CRunningScript *pScript = CTheScripts::pActiveScripts;
		while (pScript) {
			CRunningScript *pNext = pScript->next;
			if (strcmp(pScript->m_abScriptName, tmp) == 0) {
				pScript->RemoveScriptFromList(&CTheScripts::pActiveScripts);
				pScript->AddScriptToList(&CTheScripts::pIdleScripts);
				pScript->m_bIsActive = false;
			}
			pScript = pNext;
		}
		return 0;
	}
	case COMMAND_DISPLAY_TEXT_WITH_NUMBER: {
		CollectParameters(&m_nIp, 2);
		uint16 *text = GetTextByKeyFromScript();
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtX = GET_FLOAT_PARAM(0);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtY = GET_FLOAT_PARAM(1);
		CollectParameters(&m_nIp, 1);
		CMessages::InsertNumberInString(text, ScriptParams[0], -1, -1, -1, -1, -1,
			CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_Text);
		CTheScripts::NumberOfIntroTextLinesThisFrame++;
		return 0;
	}
	case COMMAND_DISPLAY_TEXT_WITH_2_NUMBERS: {
		CollectParameters(&m_nIp, 2);
		uint16 *text = GetTextByKeyFromScript();
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtX = GET_FLOAT_PARAM(0);
		CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_fAtY = GET_FLOAT_PARAM(1);
		CollectParameters(&m_nIp, 2);
		CMessages::InsertNumberInString(text, ScriptParams[0], ScriptParams[1], -1, -1, -1, -1,
			CTheScripts::IntroTextLines[CTheScripts::NumberOfIntroTextLinesThisFrame].m_Text);
		CTheScripts::NumberOfIntroTextLinesThisFrame++;
		return 0;
	}
	case COMMAND_FAIL_CURRENT_MISSION: CTheScripts::FailCurrentMission = 2; return 0;
	case COMMAND_SET_ALL_OCCUPANTS_OF_CAR_LEAVE_CAR: {
		CollectParameters(&m_nIp, 1);
		CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CCarAI::TellOccupantsToLeaveCar(pVehicle);
		return 0;
	}
	case COMMAND_SET_INTERPOLATION_PARAMETERS:
		CollectParameters(&m_nIp, 2);
		TheCamera.SetParametersForScriptInterpolation(GET_FLOAT_PARAM(0), 100.0f - GET_FLOAT_PARAM(0), ScriptParams[1]);
		return 0;
	case COMMAND_GET_DEBUG_CAMERA_POINT_AT:
		SET_FLOAT_PARAM(0, TheCamera.Cams[2].Source.x + TheCamera.Cams[2].Front.x);
		SET_FLOAT_PARAM(1, TheCamera.Cams[2].Source.y + TheCamera.Cams[2].Front.y);
		SET_FLOAT_PARAM(2, TheCamera.Cams[2].Source.z + TheCamera.Cams[2].Front.z);
		StoreParameters(&m_nIp, 3);
		return 0;
	case COMMAND_ATTACH_CHAR_TO_CAR: {
		CollectParameters(&m_nIp, 8);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		x = GET_FLOAT_PARAM(2);
		y = GET_FLOAT_PARAM(3);
		z = GET_FLOAT_PARAM(4);
		pPed->AttachPedToEntity(
			pVehicle, CVector(x, y, z), ScriptParams[5], DEGTORAD(GET_FLOAT_PARAM(6)), (eWeaponType)ScriptParams[7]);
		return 0;
	}
	case COMMAND_DETACH_CHAR_FROM_CAR: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed && pPed->m_attachedTo) {
			pPed->DettachPedFromEntity();
			pPed->bIsAimingGun = false;
		}
		return 0;
	}
	case COMMAND_SET_CAR_CHANGE_LANE: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			pVehicle->AutoPilot.m_bStayInFastLane = false;
		else
			pVehicle->AutoPilot.m_bStayInFastLane = true;
		return 0;
	}
	case COMMAND_CLEAR_CHAR_LAST_WEAPON_DAMAGE: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed)
			pPed->m_lastWepDam = -1;
		else
			debug("CLEAR_CHAR_LAST_WEAPON_DAMAGE - Character doesn't exist");
		return 0;
	}
	case COMMAND_CLEAR_CAR_LAST_WEAPON_DAMAGE: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle)
			pVehicle->m_nLastWeaponDamage = -1;
		else
			debug("CLEAR_CAR_LAST_WEAPON_DAMAGE - Vehicle doesn't exist");
		return 0;
	}
	case COMMAND_GET_RANDOM_COP_IN_AREA: {
		CollectParameters(&m_nIp, 9);
		int ped_handle = -1;
		i = CPools::GetPedPool()->GetSize();
		float fPlayerZ = FindPlayerCoors().z;
		while (--i != -1 && ped_handle == -1) {
			pPed = CPools::GetPedPool()->GetSlot(i);
			if (!pPed)
				continue;
			if (CPools::GetPedPool()->GetIndex(pPed) == CTheScripts::LastRandomPedId)
				continue;
			if (pPed->m_nPedType != PEDTYPE_COP)
				continue;
			if (!ThisIsAValidRandomCop(pPed->GetModelIndex(), ScriptParams[4], ScriptParams[5], ScriptParams[6],
					ScriptParams[7], ScriptParams[8]))
				continue;
			if (pPed->CharCreatedBy != RANDOM_CHAR)
				continue;
			if (!pPed->IsPedInControl() && pPed->GetPedState() != PED_DRIVING && pPed->GetPedState() != PED_ABSEIL)
				continue;
			if (pPed->bRemoveFromWorld == true)
				continue;
			if (pPed->bFadeOut == true)
				continue;
			if (pPed->bIsLeader || pPed->m_leader)
				continue;
			if (!pPed->IsWithinArea(GET_FLOAT_PARAM(0), GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3)))
				continue;
			if (fPlayerZ - COP_PED_FIND_Z_OFFSET <= pPed->GetPosition().z &&
				fPlayerZ + COP_PED_FIND_Z_OFFSET >= pPed->GetPosition().z) {
				ped_handle = CPools::GetPedPool()->GetIndex(pPed);
				CTheScripts::LastRandomPedId = ped_handle;
				pPed->CharCreatedBy = MISSION_CHAR;
				pPed->bRespondsToThreats = false;
				++CPopulation::ms_nTotalMissionPeds;
				if (m_bIsMissionScript)
					CTheScripts::MissionCleanUp.AddEntityToList(ped_handle, CLEANUP_CHAR);
			}
		}
		ScriptParams[0] = ped_handle;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_FLEE_CAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_FLEE_CAR, pVehicle);
		return 0;
	}
	case COMMAND_GET_DRIVER_OF_CAR: {
		CollectParameters(&m_nIp, 1);
		CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CPed *pDriver = pVehicle->pDriver;
		if (pDriver)
			ScriptParams[0] = CPools::GetPedPool()->GetIndex(pDriver);
		else
			ScriptParams[0] = -1;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_NUMBER_OF_FOLLOWERS: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		uint8 total = 0;
		i = CPools::GetPedPool()->GetSize();
		while (--i != -1) {
			CPed *pTestPed = CPools::GetPedPool()->GetSlot(i);
			if (!pTestPed)
				continue;
			if (pTestPed->m_leader == pPed)
				total++;
		}
		ScriptParams[0] = total;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GIVE_REMOTE_CONTROLLED_MODEL_TO_PLAYER: {
		CollectParameters(&m_nIp, 6);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		CRemote::GivePlayerRemoteControlledCar(x, y, z, DEGTORAD(GET_FLOAT_PARAM(4)), ScriptParams[5]);
		return 0;
	}
	case COMMAND_GET_CURRENT_PLAYER_WEAPON: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		ScriptParams[0] = pPlayer->m_pPed->GetWeapon()->m_eWeaponType;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_CURRENT_CHAR_WEAPON: {
		CollectParameters(&m_nIp, 1);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		ScriptParams[0] = pPed->GetWeapon()->m_eWeaponType;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_2D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_2D:
	case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_2D:
	case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_3D: LocateCharObjectCommand(command, &m_nIp); return 0;
	case COMMAND_SET_CAR_TEMP_ACTION: {
		CollectParameters(&m_nIp, 3);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->AutoPilot.m_nTempAction = (uint8)ScriptParams[1];
		pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + ScriptParams[2];
		return 0;
	}
	case COMMAND_IS_CHAR_ON_ANY_BIKE: {
		bResult = false;
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed->bInVehicle && pPed->m_pMyVehicle)
			bResult = pPed->m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_PLAYER_ON_ANY_BIKE: {
		bResult = false;
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (pPlayer->m_pPed->bInVehicle && pPlayer->m_pPed->m_pMyVehicle)
			bResult = pPlayer->m_pPed->m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_CAN_CHAR_SEE_DEAD_CHAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		int32 pedtype = ScriptParams[1];
		bResult = false;
		for (j = 0; j < pPed->m_numNearPeds; j++) {
			CPed *pTestPed = pPed->m_nearPeds[j];
			if (pTestPed->m_fHealth <= 0.0f && pTestPed->m_nPedType == pedtype && pPed->OurPedCanSeeThisOne(pTestPed))
				bResult = true;
		}
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_SET_ENTER_CAR_RANGE_MULTIPLIER:
		CollectParameters(&m_nIp, 1);
		nEnterCarRangeMultiplier = GET_FLOAT_PARAM(0);
		return 0;
	case COMMAND_SET_THREAT_REACTION_RANGE_MULTIPLIER:
		CollectParameters(&m_nIp, 1);
		nThreatReactionRangeMultiplier = MaxRef<int16>(GET_FLOAT_PARAM(0), 1);
		return 0;
	case COMMAND_SET_CHAR_CEASE_ATTACK_TIMER: {
		CollectParameters(&m_nIp, 2);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->m_ceaseAttackTimer = ScriptParams[1];
		return 0;
	}
	case COMMAND_GET_REMOTE_CONTROLLED_CAR: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (pPlayer->m_pRemoteVehicle)
			ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(pPlayer->m_pRemoteVehicle);
		else
			ScriptParams[0] = -1;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_IS_PC_VERSION: UpdateCompareFlag(false); return 0;
	case COMMAND_IS_MODEL_AVAILABLE:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CModelInfo::GetModelInfo(ScriptParams[0]) != nil);
		return 0;
	case COMMAND_SHUT_CHAR_UP: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			DMAudio.SetPedTalkingStatus(pPed, 0);
		else
			DMAudio.SetPedTalkingStatus(pPed, 1);
		return 0;
	}
	case COMMAND_SET_ENABLE_RC_DETONATE:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			CVehicle::bDisableRemoteDetonation = false;
		else
			CVehicle::bDisableRemoteDetonation = true;
		return 0;
	case COMMAND_SET_CAR_RANDOM_ROUTE_SEED: {
		CollectParameters(&m_nIp, 2);
		CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->m_nRouteSeed = ScriptParams[1];
		return 0;
	}
	case COMMAND_IS_ANY_PICKUP_AT_COORDS: {
		CVector dist, pos;
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		pos = CVector(x, y, z);
		float range = GET_FLOAT_PARAM(3);
		bool bFound = false;
		for (uint32 i = 0; i < NUMPICKUPS && !bFound; i++) {
			if (CPickups::aPickUps[i].m_eType != PICKUP_NONE) {
				dist = CPickups::aPickUps[i].m_vecPos - pos;
				if (dist.Magnitude() < range)
					bFound = true;
			}
		}
		UpdateCompareFlag(bFound != false);
		return 0;
	}
	case COMMAND_REMOVE_ALL_CHAR_WEAPONS: {
		CollectParameters(&m_nIp, 1);
		CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->ClearWeapons();
		return 0;
	}
	case COMMAND_HAS_PLAYER_GOT_WEAPON: {
		bResult = false;
		CollectParameters(&m_nIp, 2);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		for (j = 0; j < TOTAL_WEAPON_SLOTS; j++) {
			if (pPlayer->m_pPed->m_weapons[j].m_eWeaponType == ScriptParams[1]) {
				bResult = true;
				break;
			}
		}
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_HAS_CHAR_GOT_WEAPON: {
		bResult = false;
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		for (j = 0; j < TOTAL_WEAPON_SLOTS; j++) {
			if (pPed->m_weapons[j].m_eWeaponType == ScriptParams[1]) {
				bResult = true;
				break;
			}
		}
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_SET_TANK_DETONATE_CARS: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (ScriptParams[1] != 0)
			((CAutomobile *)pVehicle)->bTankDetonateCars = true;
		else
			((CAutomobile *)pVehicle)->bTankDetonateCars = false;
		return 0;
	}
	case COMMAND_GET_POSITION_OF_ANALOGUE_STICKS: {
		CollectParameters(&m_nIp, 1);
		CPad *pPad = CPad::GetPad(ScriptParams[0]);
		ScriptParams[0] = pPad->GetLeftStickX();
		ScriptParams[1] = pPad->GetLeftStickY();
		ScriptParams[2] = pPad->NewState.RightStickX;
		ScriptParams[3] = pPad->NewState.RightStickY;
		StoreParameters(&m_nIp, 4);
		return 0;
	}
	case COMMAND_IS_CAR_ON_FIRE: {
		bResult = false;
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle->m_pCarFire)
			bResult = true;
		if (pVehicle->m_vehType == VEHICLE_TYPE_CAR && ((CAutomobile *)pVehicle)->Damage.GetEngineStatus() >= 225)
			bResult = true;
		if (pVehicle->m_fHealth < 250.0f)
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CAR_TYRE_BURST: {
		bResult = false;
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CBike *pBike = (CBike *)pVehicle;
		if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
			if (ScriptParams[1] == 4) {
				for (j = 0; j < 2; j++) {
					if (pBike->m_wheelStatus[j] == WHEEL_STATUS_BURST)
						bResult = true;
				}
			} else {
				if (ScriptParams[1] == 2)
					ScriptParams[1] = 0;
				else if (ScriptParams[1] == 3)
					ScriptParams[1] = 1;
				bResult = pBike->m_wheelStatus[ScriptParams[1]] == WHEEL_STATUS_BURST;
			}
		} else {
			CAutomobile *pCar = (CAutomobile *)pVehicle;
			if (ScriptParams[1] == 4) {
				for (j = 0; j < 4; j++) {
					if (pCar->Damage.GetWheelStatus(j) == WHEEL_STATUS_BURST)
						bResult = true;
				}
			} else
				bResult = pCar->Damage.GetWheelStatus(ScriptParams[1]) == WHEEL_STATUS_BURST;
		}
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_INITIALISE_OBJECT_PATH: {
		CollectParameters(&m_nIp, 2);
		j = 0;
		bool bFound = false;
		while (j < 3 && !bFound) {
			if (CScriptPaths::aArray[j].m_state == SCRIPT_PATH_DISABLED)
				bFound = true;
			else
				j++;
		}
		CScriptPaths::aArray[j].InitialiseOne(ScriptParams[0], GET_FLOAT_PARAM(1));
		ScriptParams[0] = j;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_START_OBJECT_ON_PATH: {
		CollectParameters(&m_nIp, 2);
		CObject *pObj = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		CScriptPaths::aArray[ScriptParams[1]].SetObjectToControl(pObj);
		return 0;
	}
	case COMMAND_SET_OBJECT_PATH_SPEED: {
		CollectParameters(&m_nIp, 2);
		CScriptPath *pPath = &CScriptPaths::aArray[ScriptParams[0]];
		pPath->m_fSpeed = GET_FLOAT_PARAM(1);
		return 0;
	}
	case COMMAND_SET_OBJECT_PATH_POSITION: {
		CollectParameters(&m_nIp, 2);
		CScriptPath *pPath = &CScriptPaths::aArray[ScriptParams[0]];
		pPath->m_fPosition = GET_FLOAT_PARAM(1);
		return 0;
	}
	case COMMAND_CLEAR_OBJECT_PATH: {
		CollectParameters(&m_nIp, 1);
		CScriptPaths::aArray[ScriptParams[0]].Clear();
		return 0;
	}
	case COMMAND_HELI_GOTO_COORDS: {
		CollectParameters(&m_nIp, 5);
		CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		((CAutomobile *)pVehicle)->TellHeliToGoToCoors(x, y, z, ScriptParams[4]);
		return 0;
	}
	case COMMAND_IS_INT_VAR_EQUAL_TO_CONSTANT: {
		int32 *ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*ptr == ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_EQUAL_TO_CONSTANT: {
		int32 *ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*ptr == ScriptParams[0]);
		return 0;
	}
	case COMMAND_GET_DEAD_CHAR_PICKUP_COORDS: {
		CollectParameters(&m_nIp, 1);
		CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pTarget->CreateDeadPedPickupCoors(&x, &y, &z);
		ScriptParams[0] = *(int32 *)&x;
		ScriptParams[1] = *(int32 *)&y;
		ScriptParams[2] = *(int32 *)&z;
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_CREATE_PROTECTION_PICKUP: {
		CollectParameters(&m_nIp, 5);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y) + PICKUP_PLACEMENT_OFFSET;
		CPickups::GetActualPickupIndex(CollectNextParameterWithoutIncreasingPC(m_nIp));
		ScriptParams[0] = CPickups::GenerateNewOne(CVector(x, y, z), gpModelIndices->MI_PICKUP_REVENUE,
			PICKUP_ASSET_REVENUE, ScriptParams[3], ScriptParams[4], false, nil);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_ANY_BOAT: {
		bResult = false;
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (pPlayer->m_pPed->bInVehicle && pPlayer->m_pPed->m_pMyVehicle)
			bResult = pPlayer->m_pPed->m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BOAT;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_ANY_HELI: {
		bResult = false;
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (pPlayer->m_pPed->bInVehicle && pPlayer->m_pPed->m_pMyVehicle)
			bResult = pPlayer->m_pPed->m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_ANY_PLANE: {
		bResult = false;
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (pPlayer->m_pPed->bInVehicle && pPlayer->m_pPed->m_pMyVehicle)
			bResult = pPlayer->m_pPed->m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_WATER: {
		bResult = false;
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed && pPed->bIsInWater)
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_SET_VAR_INT_TO_CONSTANT: {
		int32 *ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		*ptr = ScriptParams[0];
		return 0;
	}
	case COMMAND_SET_LVAR_INT_TO_CONSTANT: {
		int32 *ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		*ptr = ScriptParams[0];
		return 0;
	}
	}
	return -1;
}
//@@end 1100
