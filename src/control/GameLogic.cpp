// CGameLogic: what happens after death and arrest, and the taxi that brings the player back to the mission
#include "illegalcopy.h"
#include "tostring.h"
#include "gamelogic.h"
#include "world.h"
#include "playerinfo.h"
#include "vehicle.h"
#include "camera.h"
#include "game.h"
#include "general.h"
#include "timer.h"
#include "clock.h"
#include "text.h"
#include "hud.h"
#include "stats.h"
#include "fire.h"
#include "messages.h"
#include "pickups.h"
#include "garages.h"
#include "restart.h"
#include "streaming.h"
#include "colstore.h"
#include "carctrl.h"
#include "population.h"
#include "eventlist.h"
#include "modelinfo.h"
#include "radar.h"
#include "pools.h"
#include "pad.h"
#include "frontend.h"
#include "rubbish.h"
#include "musicmanager.h"
#include "script.h"
#include "mblur.h"
extern "C" int sprintf(char *, const char *, ...);
void gpuFlush(); // 0x31ED18, name ours

enum { SHORTCUT_TAXI_COST = 9, TOTAL_BUSTED_AUDIO = 28 };
enum { BUSTEDAUDIO_NONE, BUSTEDAUDIO_LOADING, BUSTEDAUDIO_DONE };

char CGameLogic::mStoredPlayerOutfit[8] = "plr";
uint8 CGameLogic::ShortCutState;
uint8 CGameLogic::ActivePlayers;
CAutomobile *CGameLogic::pShortCutTaxi;
int32 CGameLogic::NumAfterDeathStartPoints;
CVector CGameLogic::ShortCutStart;
float CGameLogic::ShortCutStartOrientation;
CVector CGameLogic::ShortCutDestination;
float CGameLogic::ShortCutDestinationOrientation;
uint32 CGameLogic::ShortCutTimer;
CVector CGameLogic::AfterDeathStartPoints[NUM_SHORTCUT_START_POINTS];
float CGameLogic::AfterDeathStartPointOrientation[NUM_SHORTCUT_START_POINTS];
CVector CGameLogic::ShortCutDropOffForMission;
float CGameLogic::ShortCutDropOffOrientationForMission;
bool CGameLogic::MissionDropOffReadyToBeUsed;

void
CGameLogic::InitAtStartOfGame()
{
	ShortCutState = SHORTCUT_NONE;
	ActivePlayers = 1;
	pShortCutTaxi = nil;
	NumAfterDeathStartPoints = 0;
}

// The player leaves the vehicle without an animation
//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
TakePlayerOutOfVehicle(CPlayerInfo *pPlayerInfo)
{
	if (pPlayerInfo->m_pPed->bInVehicle && pPlayerInfo->m_pPed->m_pMyVehicle) {
		if (pPlayerInfo->m_pPed->m_pMyVehicle->pDriver == pPlayerInfo->m_pPed) {
			pPlayerInfo->m_pPed->m_pMyVehicle->pDriver = nil;
			if (pPlayerInfo->m_pPed->m_pMyVehicle->GetStatus() != STATUS_WRECKED)
				pPlayerInfo->m_pPed->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
		} else
			pPlayerInfo->m_pPed->m_pMyVehicle->RemovePassenger(pPlayerInfo->m_pPed);
	}
}

void
CGameLogic::Update()
{
	if (CCutsceneMgr::IsCutsceneProcessing())
		return;
	UpdateShortCut();
	if (FrontEndMenuManager.m_bGameRestarted)
		return;

	CPlayerInfo *pPlayerInfo = &CWorld::Players[CWorld::PlayerInFocus];
	uint32 time, previousTime;
	float fRestartHeading;
	switch (pPlayerInfo->m_WBState) {
	case WBSTATE_PLAYING:
		if (pPlayerInfo->m_pPed->m_nPedState == PED_DEAD) {
			pPlayerInfo->m_pPed->ClearAdrenaline();
			pPlayerInfo->KillPlayer();
		}
		if (pPlayerInfo->m_pPed->m_nPedState == PED_ARRESTED) {
			pPlayerInfo->m_pPed->ClearAdrenaline();
			pPlayerInfo->ArrestPlayer();
		}
		break;
	case WBSTATE_WASTED:
		time = CTimer::GetTimeInMilliseconds() - pPlayerInfo->m_nWBTime;
		previousTime = CTimer::GetPreviousTimeInMilliseconds() - pPlayerInfo->m_nWBTime;
		if (time > 0x800 && previousTime <= 0x800) {
			TheCamera.SetFadeColour(200, 200, 200);
			TheCamera.Fade(2.0f, FADE_OUT);
		}
		if (time >= 0x1000 && previousTime <= 0x1000) {
			CVector vecRestartPos;
			if (pPlayerInfo->m_bGetOutOfHospitalFree)
				pPlayerInfo->m_bGetOutOfHospitalFree = false;
			else {
				pPlayerInfo->m_nMoney = Max(0, pPlayerInfo->m_nMoney - 100);
				pPlayerInfo->m_pPed->ClearWeapons();
			}
			TakePlayerOutOfVehicle(pPlayerInfo);
			CEventList::Initialise();
			CMessages::ClearMessages();
			CCarCtrl::ClearInterestingVehicleList();
			CWorld::ClearExcitingStuffFromArea(pPlayerInfo->GetPos(), 4000.0f, true);
			CRestart::FindClosestHospitalRestartPoint(
				pPlayerInfo->m_pPed->GetPosition(), &vecRestartPos, &fRestartHeading);
			CRestart::OverrideHospitalLevel = LEVEL_GENERIC;
			CRestart::OverridePoliceStationLevel = LEVEL_GENERIC;
			PassTime(720);
			CHud::bScriptDontDisplayRadar = false;
			CCarCtrl::CarDensityMultiplier = 1.0f;
			CRubbish::SetVisibility(true);
			RestorePlayerStuffDuringResurrection(pPlayerInfo->m_pPed, vecRestartPos, fRestartHeading);
			SortOutStreamingAndMemory(pPlayerInfo->m_pPed->GetPosition());
			AfterDeathArrestSetUpShortCutTaxi();
			TheCamera.m_fCamShakeForce = 0.0f;
			TheCamera.m_mblur.Reset();
			CPad::GetPad(0)->StopShaking(0);
			CReferences::RemoveReferencesToPlayer();
			CCarCtrl::CountDownToCarsAtStart = 10;
			CPopulation::m_CountDownToPedsAtStart = 10;
		}
		if (time >= 0x1200) {
			pPlayerInfo->m_WBState = WBSTATE_PLAYING;
			CPad::GetPad(CWorld::PlayerInFocus)->DisablePlayerControls = 0;
			if (CRestart::bFadeInAfterNextDeath) {
				TheCamera.SetFadeColour(200, 200, 200);
				TheCamera.Fade(3.0f, FADE_IN);
			} else
				CRestart::bFadeInAfterNextDeath = true;
		}
		break;
	case WBSTATE_BUSTED:
		time = CTimer::GetTimeInMilliseconds() - pPlayerInfo->m_nWBTime;
		previousTime = CTimer::GetPreviousTimeInMilliseconds() - pPlayerInfo->m_nWBTime;
		if (time > 0x800 && previousTime <= 0x800) {
			TheCamera.SetFadeColour(0, 0, 0);
			TheCamera.Fade(2.0f, FADE_OUT);
		}
		// the names of the files with what the police says are made, but nothing is loaded
		if (!CTheScripts::IsPlayerOnAMission() && pPlayerInfo->m_nBustedAudioStatus == BUSTEDAUDIO_NONE) {
			if (CGeneral::GetRandomNumberInRange((int32)0, 4) == 0) {
				char name[12];
				pPlayerInfo->m_nBustedAudioStatus = BUSTEDAUDIO_LOADING;
				if (pPlayerInfo->m_nCurrentBustedAudio < 10)
					sprintf(name, "bust_0%d", pPlayerInfo->m_nCurrentBustedAudio);
				else
					sprintf(name, "bust_%d", pPlayerInfo->m_nCurrentBustedAudio);
				pPlayerInfo->m_nCurrentBustedAudio++;
				if (pPlayerInfo->m_nCurrentBustedAudio > TOTAL_BUSTED_AUDIO)
					pPlayerInfo->m_nCurrentBustedAudio = 20;
			} else
				pPlayerInfo->m_nBustedAudioStatus = BUSTEDAUDIO_DONE;
		}
		if (time > 4000 && pPlayerInfo->m_nBustedAudioStatus == BUSTEDAUDIO_LOADING)
			pPlayerInfo->m_nBustedAudioStatus = BUSTEDAUDIO_DONE;
		if (time >= 0x1000 && previousTime <= 0x1000) {
			CVector vecRestartPos;
			int32 takeMoney;
			switch (pPlayerInfo->m_pPed->m_Wanted.GetWantedLevel()) {
			case 0:
			case 1:
			default: takeMoney = 100; break;
			case 2: takeMoney = 200; break;
			case 3: takeMoney = 400; break;
			case 4: takeMoney = 600; break;
			case 5: takeMoney = 900; break;
			case 6: takeMoney = 1500; break;
			}
			if (pPlayerInfo->m_bGetOutOfJailFree)
				pPlayerInfo->m_bGetOutOfJailFree = false;
			else {
				pPlayerInfo->m_nMoney = Max(0, pPlayerInfo->m_nMoney - takeMoney);
				pPlayerInfo->m_pPed->ClearWeapons();
			}
			TakePlayerOutOfVehicle(pPlayerInfo);
			CEventList::Initialise();
			CMessages::ClearMessages();
			CCarCtrl::ClearInterestingVehicleList();
			CWorld::ClearExcitingStuffFromArea(pPlayerInfo->GetPos(), 4000.0f, true);
			CRestart::FindClosestPoliceRestartPoint(
				pPlayerInfo->m_pPed->GetPosition(), &vecRestartPos, &fRestartHeading);
			CRestart::OverrideHospitalLevel = LEVEL_GENERIC;
			CRestart::OverridePoliceStationLevel = LEVEL_GENERIC;
			PassTime(720);
			RestorePlayerStuffDuringResurrection(pPlayerInfo->m_pPed, vecRestartPos, fRestartHeading);
			pPlayerInfo->m_pPed->ClearWeapons();
			AfterDeathArrestSetUpShortCutTaxi();
			SortOutStreamingAndMemory(pPlayerInfo->m_pPed->GetPosition());
			TheCamera.m_fCamShakeForce = 0.0f;
			TheCamera.m_mblur.Reset();
			CPad::GetPad(0)->StopShaking(0);
			CReferences::RemoveReferencesToPlayer();
			CCarCtrl::CountDownToCarsAtStart = 10;
			CPopulation::m_CountDownToPedsAtStart = 10;
		}
		if (time >= 0x1200) {
			pPlayerInfo->m_WBState = WBSTATE_PLAYING;
			CPad::GetPad(CWorld::PlayerInFocus)->DisablePlayerControls = 0;
			if (CRestart::bFadeInAfterNextArrest) {
				TheCamera.SetFadeColour(0, 0, 0);
				TheCamera.Fade(3.0f, FADE_IN);
			} else
				CRestart::bFadeInAfterNextArrest = true;
		}
		break;
	case WBSTATE_FAILED_CRITICAL_MISSION:
		time = CTimer::GetTimeInMilliseconds() - pPlayerInfo->m_nWBTime;
		previousTime = CTimer::GetPreviousTimeInMilliseconds() - pPlayerInfo->m_nWBTime;
		if (time > 0x800 && previousTime <= 0x800) {
			TheCamera.SetFadeColour(0, 0, 0);
			TheCamera.Fade(2.0f, FADE_OUT);
		}
		if (time >= 0x1000 && previousTime <= 0x1000) {
			CVector vecRestartPos;
			TakePlayerOutOfVehicle(pPlayerInfo);
			CEventList::Initialise();
			CMessages::ClearMessages();
			CCarCtrl::ClearInterestingVehicleList();
			CWorld::ClearExcitingStuffFromArea(pPlayerInfo->GetPos(), 4000.0f, true);
			CRestart::FindClosestPoliceRestartPoint(
				pPlayerInfo->m_pPed->GetPosition(), &vecRestartPos, &fRestartHeading);
			CRestart::OverrideHospitalLevel = LEVEL_GENERIC;
			CRestart::OverridePoliceStationLevel = LEVEL_GENERIC;
			RestorePlayerStuffDuringResurrection(pPlayerInfo->m_pPed, vecRestartPos, fRestartHeading);
			RemoveShortCutDropOffPointForMission();
			SortOutStreamingAndMemory(pPlayerInfo->m_pPed->GetPosition());
			TheCamera.m_fCamShakeForce = 0.0f;
			TheCamera.m_mblur.Reset();
			CPad::GetPad(0)->StopShaking(0);
			CReferences::RemoveReferencesToPlayer();
			CCarCtrl::CountDownToCarsAtStart = 10;
			CPopulation::m_CountDownToPedsAtStart = 10;
		}
		if (time >= 0x1200) {
			pPlayerInfo->m_WBState = WBSTATE_PLAYING;
			CPad::GetPad(CWorld::PlayerInFocus)->DisablePlayerControls = 0;
			TheCamera.SetFadeColour(0, 0, 0);
			TheCamera.Fade(3.0f, FADE_IN);
		}
		break;
	case 4: break;
	}
}

void
CGameLogic::SortOutStreamingAndMemory(const CVector &pos)
{
	CTimer::Stop();
	gpuFlush();
	CStreaming::FlushRequestList();
	CStreaming::DeleteRslObjectsAfterDeath(pos);
	CTimer::Update();
}

void
CGameLogic::RestorePlayerStuffDuringResurrection(CPlayerPed *pPlayerPed, CVector pos, float angle)
{
	DebugPrintf("CGameLogic::RestorePlayerStuffDuringResurrection\n");
	ClearShortCut();
	pPlayerPed->m_fHealth = 100.0f;
	pPlayerPed->m_fArmour = 0.0f;
	pPlayerPed->bIsVisible = true;
	pPlayerPed->m_bloodyFootprintCountOrDeathTime = 0;
	pPlayerPed->bDoBloodyFootprints = false;
	pPlayerPed->m_nDrunkenness = 0;
	pPlayerPed->m_nFadeDrunkenness = 0;
	TheCamera.ClearDrunkBlur();
	pPlayerPed->m_nDrunkCountdown = 0;
	pPlayerPed->ClearAdrenaline();
	pPlayerPed->m_fCurrentStamina = pPlayerPed->m_fMaxStamina;
	if (pPlayerPed->m_pFire)
		pPlayerPed->m_pFire->Extinguish();
	pPlayerPed->bInVehicle = false;
	pPlayerPed->m_pMyVehicle = nil;
	pPlayerPed->m_pVehicleAnim = nil;
	pPlayerPed->m_Wanted.Reset();
	pPlayerPed->RestartNonPartialAnims();
	CPlayerInfo *pPlayerInfo = pPlayerPed->GetPlayerInfoForThisPlayerPed();
	pPlayerInfo->MakePlayerSafe(false);
	pPlayerPed->m_fHealth = pPlayerInfo->m_nMaxHealth;
	pPlayerPed->bRemoveFromWorld = false;
	pPlayerPed->ClearWeaponTarget();
	pPlayerPed->SetInitialState();
	CCarCtrl::ClearInterestingVehicleList();
	pPlayerPed->Teleport(pos + CVector(0.0f, 0.0f, 1.0f));
	pPlayerPed->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	pPlayerPed->m_fRotationCur = DEGTORAD(angle);
	pPlayerPed->m_fRotationDest = pPlayerPed->m_fRotationCur;
	pPlayerPed->SetHeading(pPlayerPed->m_fRotationCur);
	CTheScripts::ClearSpaceForMissionEntity(pos, pPlayerPed);
	CWorld::ClearExcitingStuffFromArea(pos, 4000.0f, true);
	pPlayerPed->RestoreHeadingRate();
	CGame::currArea = AREA_MAIN_MAP;
	CStreaming::RemoveBuildingsNotInArea(AREA_MAIN_MAP);
	TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
	TheCamera.Restore();
	CReferences::RemoveReferencesToPlayer();
	CGarages::PlayerArrestedOrDied();
	CStats::CheckPointReachedUnsuccessfully();
	CWorld::Remove(pPlayerPed);
	CWorld::Add(pPlayerPed);
	gpuFlush();
	DebugPrintf("RESTORING PLAYOUR OUTFIT : %s\n", mStoredPlayerOutfit);
	CWorld::Players[CWorld::PlayerInFocus].m_pPed->Undress(mStoredPlayerOutfit);
	CStreaming::LoadSceneCollision(pos);
	CWorld::Players[CWorld::PlayerInFocus].m_pPed->Dress();
	CTimer::Update();
	CHud::ResetWastedText();
	pPlayerPed->StopNextCommentPhrase();
	MusicManager.ResetMusicAfterReload();
	CStreaming::StreamZoneModels(pos);
}

void
CGameLogic::PassTime(uint32 time)
{
	int32 minutes = CClock::GetMinutes();
	minutes += time;
	int32 hours = CClock::GetHours();
	for (; minutes >= 60; minutes -= 60)
		hours++;
	if (hours > 23) {
		int32 days = CStats::DaysPassed;
		for (; hours >= 24; hours -= 24)
			days++;
		CStats::DaysPassed = days;
	}
	CClock::SetGameClock(hours, minutes);
	CPickups::PassTime(time * 1000);
}

void
CGameLogic::SetUpShortCut(CVector vStartPos, float fStartAngle, CVector vEndPos, float fEndAngle)
{
	ClearShortCut();
	ShortCutState = SHORTCUT_INIT;
	ShortCutStart = vStartPos;
	ShortCutStartOrientation = fStartAngle;
	ShortCutDestination = vEndPos;
	ShortCutDestinationOrientation = fEndAngle;
	CStreaming::RequestModel(MI_CABBIE, STREAMFLAGS_PRIORITY);
	CStreaming::LoadAllRequestedModels(true);
}

void
CGameLogic::ClearShortCut()
{
	if (pShortCutTaxi) {
		if (pShortCutTaxi->VehicleCreatedBy == MISSION_VEHICLE) {
			pShortCutTaxi->VehicleCreatedBy = RANDOM_VEHICLE;
			CCarCtrl::NumMissionCars--;
			CCarCtrl::NumRandomCars++;
		}
		CRadar::ClearBlipForEntity(BLIP_CAR, CPools::GetVehiclePool()->GetIndex(pShortCutTaxi));
		pShortCutTaxi = nil;
	}
	ShortCutState = SHORTCUT_NONE;
}

void
CGameLogic::UpdateShortCut()
{
	switch (ShortCutState) {
	case SHORTCUT_NONE: break;
	case SHORTCUT_INIT:
		if (CStreaming::HasModelLoaded(MI_CABBIE)) {
			pShortCutTaxi = new CAutomobile(MI_CABBIE, RANDOM_VEHICLE);
			if (!pShortCutTaxi)
				return;
			pShortCutTaxi->SetPosition(ShortCutStart);
			pShortCutTaxi->SetHeading(DEGTORAD(ShortCutStartOrientation));
			pShortCutTaxi->PlaceOnRoadProperly();
			pShortCutTaxi->SetStatus(STATUS_PHYSICS);
			pShortCutTaxi->AutoPilot.m_nCarMission = MISSION_STOP_FOREVER;
			pShortCutTaxi->AutoPilot.m_nCruiseSpeed = 0;
			pShortCutTaxi->SetUpDriver();
			pShortCutTaxi->VehicleCreatedBy = MISSION_VEHICLE;
			CCarCtrl::NumMissionCars++;
			CCarCtrl::NumRandomCars--;
			CTheScripts::ClearSpaceForMissionEntity(ShortCutStart, pShortCutTaxi);
			CWorld::Add(pShortCutTaxi);
			CRadar::SetEntityBlip(
				BLIP_CAR, CPools::GetVehiclePool()->GetIndex(pShortCutTaxi), 2, BLIP_DISPLAY_MARKER_ONLY);
			ShortCutState = SHORTCUT_IDLE;
		} else {
			CStreaming::RequestModel(MI_CABBIE, STREAMFLAGS_PRIORITY);
			CStreaming::LoadAllRequestedModels(true);
		}
		break;
	case SHORTCUT_IDLE:
		if ((FindPlayerPed()->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER ||
				FindPlayerPed()->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) &&
			FindPlayerPed()->m_carInObjective == pShortCutTaxi) {
			FindPlayerPed()->SetUnk1A0_9(true);
			FindPlayerPed()->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, pShortCutTaxi);
			if (FindPlayerPed()->m_nPedState == PED_ENTER_CAR && FindPlayerPed()->m_carInObjective == pShortCutTaxi &&
				pShortCutTaxi->pDriver) {
				ShortCutState = SHORTCUT_GETTING_IN;
				CPad::GetPad(0)->DisablePlayerControls |= PLAYERCONTROL_SHORTCUT_TAXI;
				FindPlayerPed()->m_Wanted.m_bIgnoredByCops = true;
			}
		}
		AbandonShortCutIfTaxiHasBeenMessedWith();
		AbandonShortCutIfPlayerMilesAway();
		break;
	case SHORTCUT_GETTING_IN:
		if ((pShortCutTaxi->pPassengers[0] == FindPlayerPed() || pShortCutTaxi->pPassengers[1] == FindPlayerPed() ||
				pShortCutTaxi->pPassengers[2] == FindPlayerPed()) &&
			pShortCutTaxi->pDriver) {
			if (FindPlayerPed() && pShortCutTaxi->m_fHealth < 1000.0f) {
				FindPlayerPed()->SetObjective(OBJECTIVE_LEAVE_CAR, pShortCutTaxi);
				AbandonShortCutIfTaxiHasBeenMessedWith();
			} else {
				pShortCutTaxi->AutoPilot.m_nTempAction = TEMPACT_GOFORWARD;
				pShortCutTaxi->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2500;
				TheCamera.SetFadeColour(0, 0, 0);
				TheCamera.Fade(2.5f, FADE_OUT);
				ShortCutState = SHORTCUT_TRANSITION;
				ShortCutTimer = CTimer::GetTimeInMilliseconds() + 3000;
				CMessages::AddBigMessage(TheText.Get("TAXI"), 4500, 6);
				CRadar::ClearBlipForEntity(BLIP_CAR, CPools::GetVehiclePool()->GetIndex(pShortCutTaxi));
			}
		} else
			AbandonShortCutIfTaxiHasBeenMessedWith();
		break;
	case SHORTCUT_TRANSITION:
		if (CTimer::GetTimeInMilliseconds() > ShortCutTimer) {
			CTimer::Suspend();
			CColStore::RequestCollision(ShortCutDestination);
			CStreaming::LoadSceneCollision(ShortCutDestination);
			// the place in front of the destination has to be free, too
			CVector inFront;
			inFront = ShortCutDestination + pShortCutTaxi->GetForward() * pShortCutTaxi->GetBoundRadius() * 2.0f;
			CTheScripts::ClearSpaceForMissionEntity(ShortCutDestination, pShortCutTaxi);
			CTheScripts::ClearSpaceForMissionEntity(inFront, pShortCutTaxi);
			pShortCutTaxi->Teleport(ShortCutDestination);
			pShortCutTaxi->SetHeading(DEGTORAD(ShortCutDestinationOrientation));
			pShortCutTaxi->PlaceOnRoadProperly();
			pShortCutTaxi->m_vecMoveSpeed = pShortCutTaxi->GetForward() * 0.4f;
			ShortCutTimer = CTimer::GetTimeInMilliseconds() + 500;
			CMessages::ClearBigMessagesOnly();
			CHud::ClearBigMessagesExcept(2, 2);
			TheCamera.SetFadeColour(0, 0, 0);
			TheCamera.Fade(1.5f, FADE_IN);
			ShortCutState = SHORTCUT_ARRIVING;
			CTimer::Resume();
		}
		break;
	case SHORTCUT_ARRIVING:
		if (CTimer::GetTimeInMilliseconds() > ShortCutTimer) {
			CWorld::Players[CWorld::PlayerInFocus].m_nMoney =
				Max(0, CWorld::Players[CWorld::PlayerInFocus].m_nMoney - SHORTCUT_TAXI_COST);
			FindPlayerPed()->SetObjective(OBJECTIVE_LEAVE_CAR, pShortCutTaxi);
			FindPlayerPed()->m_carInObjective = pShortCutTaxi;
			ShortCutState = SHORTCUT_GETTING_OUT;
			FindPlayerPed()->SetUnk1A0_9(false);
			FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
		}
		break;
	case SHORTCUT_GETTING_OUT:
		if (pShortCutTaxi->pPassengers[0] != FindPlayerPed() && pShortCutTaxi->pPassengers[1] != FindPlayerPed() &&
			pShortCutTaxi->pPassengers[2] != FindPlayerPed()) {
			CPad::GetPad(0)->DisablePlayerControls &= ~PLAYERCONTROL_SHORTCUT_TAXI;
			pShortCutTaxi->AutoPilot.m_nCarMission = MISSION_CRUISE;
			pShortCutTaxi->AutoPilot.m_nCruiseSpeed = 18;
			CCarCtrl::JoinCarWithRoadSystem(pShortCutTaxi);
			pShortCutTaxi->VehicleCreatedBy = RANDOM_VEHICLE;
			pShortCutTaxi = nil;
			CCarCtrl::NumMissionCars--;
			CCarCtrl::NumRandomCars++;
			ShortCutState = SHORTCUT_NONE;
		}
		break;
	}
}

void
CGameLogic::AbandonShortCutIfTaxiHasBeenMessedWith()
{
	if (!pShortCutTaxi)
		return;
	if (pShortCutTaxi->pDriver == nil || pShortCutTaxi->pDriver->m_nPedState == PED_DEAD ||
		pShortCutTaxi->pDriver->m_nPedState == PED_DIE || pShortCutTaxi->pDriver->m_nPedState == PED_DRAG_FROM_CAR ||
		pShortCutTaxi->pDriver->m_nPedState == PED_ON_FIRE ||
		pShortCutTaxi->pDriver->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE || pShortCutTaxi->m_fHealth < 1000.0f ||
		pShortCutTaxi->bRenderScorched != 0) {
		if (FindPlayerPed())
			CWorld::Players[CWorld::PlayerInFocus].CancelPlayerEnteringCars(pShortCutTaxi);
		if (pShortCutTaxi->pDriver) {
			pShortCutTaxi->AutoPilot.m_nCarMission = MISSION_CRUISE;
			pShortCutTaxi->AutoPilot.m_nCruiseSpeed = 18;
			CCarCtrl::JoinCarWithRoadSystem(pShortCutTaxi);
		}
		ClearShortCut();
		CPad::GetPad(0)->DisablePlayerControls &= ~PLAYERCONTROL_SHORTCUT_TAXI;
		FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
	}
}

void
CGameLogic::AbandonShortCutIfPlayerMilesAway()
{
	if (!pShortCutTaxi)
		return;
	if ((pShortCutTaxi->GetPosition() - FindPlayerCoors()).Magnitude() > 200.0f) {
		if (pShortCutTaxi->pDriver) {
			pShortCutTaxi->AutoPilot.m_nCarMission = MISSION_CRUISE;
			pShortCutTaxi->AutoPilot.m_nCruiseSpeed = 18;
			CCarCtrl::JoinCarWithRoadSystem(pShortCutTaxi);
		}
		ClearShortCut();
	}
}

void
CGameLogic::AddShortCutPointAfterDeath(CVector point, float angle)
{
	if (NumAfterDeathStartPoints >= NUM_SHORTCUT_START_POINTS)
		return;
	AfterDeathStartPoints[NumAfterDeathStartPoints] = point;
	AfterDeathStartPointOrientation[NumAfterDeathStartPoints] = angle;
	NumAfterDeathStartPoints++;
}

void
CGameLogic::AddShortCutDropOffPointForMission(CVector point, float angle)
{
	ShortCutDropOffForMission = point;
	ShortCutDropOffOrientationForMission = angle;
	MissionDropOffReadyToBeUsed = true;
}

void
CGameLogic::RemoveShortCutDropOffPointForMission()
{
	MissionDropOffReadyToBeUsed = false;
}

void
CGameLogic::AfterDeathArrestSetUpShortCutTaxi()
{
	if (!MissionDropOffReadyToBeUsed)
		return;
	int32 nClosestPoint = -1;
	float fClosestDistance = 99999.9f;
	for (int32 i = 0; i < NumAfterDeathStartPoints; i++) {
		float fDistance = (AfterDeathStartPoints[i] - FindPlayerCoors()).Magnitude();
		if (fDistance < fClosestDistance) {
			fClosestDistance = fDistance;
			nClosestPoint = i;
		}
	}
	if (fClosestDistance < 100.0f)
		SetUpShortCut(AfterDeathStartPoints[nClosestPoint], AfterDeathStartPointOrientation[nClosestPoint],
			ShortCutDropOffForMission, ShortCutDropOffOrientationForMission);
	MissionDropOffReadyToBeUsed = false;
}
