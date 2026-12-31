// Darkel.cpp: rampages (kill frenzies)
#include "illegalcopy.h"
#include "darkel.h"
#include "ped.h"
#include "vehicle.h"
#include "population.h"
#include "playerinfo.h"
#include "wanted.h"
#include "timer.h"
#include "dmaudio.h"
#include "stats.h"
#include "font.h"
#include "text.h"
#include "hud.h"
#include "camera.h"
#include "world.h"
#include "modelinfo.h"
#include "weaponeffects.h"
#include "general.h"
#include "main.h"
#include "audio_enums.h"

extern uint16 gUString[];

#define FRENZY_ANY_PED -1
#define FRENZY_ANY_CAR -2

int32 CDarkel::WeaponType;
uint16 CDarkel::Status;
int32 CDarkel::TimeOfFrenzyStart;
int32 CDarkel::TimeLimit;
bool CDarkel::bStandardSoundAndMessages;
int32 CDarkel::KillsNeeded;
int32 CDarkel::PreviousTime;
bool CDarkel::bProperKillFrenzy;
uint16 *CDarkel::pStartMessage;
int32 CDarkel::KillsTotal;
int32 CDarkel::ModelToKill;
bool CDarkel::bNeedHeadShot;
int32 CDarkel::ModelToKill2;
int32 CDarkel::ModelToKill3;
int32 CDarkel::ModelToKill4;
int32 CDarkel::InterruptedWeaponType;
int32 CDarkel::AmmoInterruptedWeapon;
int32 CDarkel::InterruptedWeaponSelected;
int16 CDarkel::RegisteredKills[240];

void
CDarkel::Init()
{
	Status = KILLFRENZY_NONE;
}

void
CDarkel::Update()
{
	if (Status != KILLFRENZY_ONGOING)
		return;

	int32 frameTime = TimeLimit - (CTimer::GetTimeInMilliseconds() - TimeOfFrenzyStart);
	if (frameTime <= 0 && TimeLimit >= 0) {
		Status = KILLFRENZY_FAILED;
		CPopulation::m_AllRandomPedsThisType = -1;
		TimeOfFrenzyStart = CTimer::GetTimeInMilliseconds();
		if (bStandardSoundAndMessages)
			DMAudio.PlayFrontEndSound(SOUND_RAMPAGE_FAILED, 0);
		DealWithWeaponChangeAtEndOfFrenzy();
	} else {
		DMAudio.PlayFrontEndSound(SOUND_RAMPAGE_ONGOING, (float)frameTime);
		int32 prevTime = frameTime / 1000;
		if (prevTime != PreviousTime) {
			if (PreviousTime < 12)
				DMAudio.PlayFrontEndSound(SOUND_CLOCK_TICK, prevTime);
			PreviousTime = prevTime;
		}
	}

	if (KillsNeeded <= 0) {
		Status = KILLFRENZY_PASSED;
		CPopulation::m_AllRandomPedsThisType = -1;
		if (bProperKillFrenzy)
			CStats::AnotherKillFrenzyPassed();
		TimeOfFrenzyStart = CTimer::GetTimeInMilliseconds();
		FindPlayerPed()->SetWantedLevel(0);
		DealWithWeaponChangeAtEndOfFrenzy();
		if (bStandardSoundAndMessages)
			DMAudio.PlayFrontEndSound(SOUND_RAMPAGE_PASSED, 0);
	}
}

void
CDarkel::DrawMessages()
{
	uint32 timePassedSinceStart;
	switch (Status) {
	case KILLFRENZY_ONGOING: {
		CFont::SetJustifyOff();
		CFont::SetBackgroundOff();
		CFont::SetCentreSize(610.0f);
		CFont::SetCentreOn();
		CFont::SetPropOn();
		timePassedSinceStart = CTimer::GetTimeInMilliseconds() - TimeOfFrenzyStart;
		if (bStandardSoundAndMessages) {
			if (timePassedSinceStart >= 3000)
				if (timePassedSinceStart < 11000) {
					CFont::SetScale(1.3f, 1.3f);
					CFont::SetJustifyOff();
					CFont::SetColor(CRGBA(255, 255, 128, CalcFade(timePassedSinceStart, 3000, 11000)));
					CFont::SetFontStyle(FONT_BANK);
					if (pStartMessage)
						CFont::PrintString(320.0f, 224.0f, pStartMessage);
				}
		} else {
			if (timePassedSinceStart < 8000) {
				CFont::SetScale(1.3f, 1.3f);
				CFont::SetJustifyOff();
				CFont::SetColor(CRGBA(255, 255, 128, CalcFade(timePassedSinceStart, 0, 8000)));
				CFont::SetFontStyle(FONT_BANK);
				if (pStartMessage)
					CFont::PrintString(320.0f, 224.0f, pStartMessage);
			}
		}
		REPLAY(HudPlace(1, -1);)
		if (TimeLimit >= 0) {
			uint32 timeLeft = TimeLimit - (CTimer::GetTimeInMilliseconds() - TimeOfFrenzyStart);
			if (timeLeft > 4000 || CTimer::GetFrameCounter() & 1)
				DrawTimer(timeLeft, CRGBA(194, 165, 120, 255));
		}
		if (KillsNeeded != -1) {
			float x = 456.0f;
			float y = 120.0f;
			sprintf(gString, "%d/%d", Max(0, KillsTotal - KillsNeeded), Max(0, KillsTotal));
			AsciiToUnicode(gString, gUString);
			CHud::UseTimerCounterFontSettings();
			CFont::SetColor(CRGBA(200, 200, 200, CHud::m_HudAlpha));
			CFont::SetPropOff();
			float width = CFont::GetStringWidth(gUString) + 4.0f;
			CFont::PrintString(x, y, gUString);
			x -= width;
			CFont::SetColor(CRGBA(200, 200, 200, CHud::m_HudAlpha));
			CFont::SetPropOn();
			CFont::PrintString(x, y, TheText.Get("KILLS"));
		}
		REPLAY(HudPlace(0, 0);)
		break;
	}
	case KILLFRENZY_FAILED: break;
	case KILLFRENZY_PASSED:
		if (bStandardSoundAndMessages) {
			timePassedSinceStart = CTimer::GetTimeInMilliseconds() - TimeOfFrenzyStart;
			if (timePassedSinceStart < 5000) {
				CFont::SetBackgroundOff();
				CFont::SetCentreSize(620.0f);
				CFont::SetCentreOn();
				uint16 *text = TheText.Get("KF_3");
				CFont::SetScale(1.5f, 1.5f);
				CFont::SetJustifyOff();
				CFont::SetColor(CRGBA(128, 255, 128, CalcFade(timePassedSinceStart, 0, 5000)));
				CFont::SetFontStyle(FONT_BANK);
				CFont::PrintString(320.0f, 249.0f - timePassedSinceStart * 0.01f, text);
			}
		}
		break;
	}
}

void
CDarkel::DrawTimer(uint32 time, const CRGBA &colour)
{
	CRGBA color = colour;
	color.a = CHud::m_HudAlpha;
	float x = 456.0f;
	sprintf(gString, "%d:%02d", time / 60000, time % 60000 / 1000);
	AsciiToUnicode(gString, gUString);
	CHud::UseTimerCounterFontSettings();
	CFont::SetColor(color);
	CFont::SetPropOff();
	float width = CFont::GetStringWidth(gUString) + 4.0f;
	CFont::SetPropOn();
	CFont::PrintString(x - width, 100.0f, TheText.Get("TIME"));
	CFont::SetColor(color);
	CFont::SetPropOff();
	CFont::PrintString(x, 100.0f, gUString);
}

uint16
CDarkel::ReadStatus()
{
	return Status;
}

bool
CDarkel::FrenzyOnGoing()
{
	return Status == KILLFRENZY_ONGOING;
}

void
CDarkel::ResetOnPlayerDeath()
{
	if (Status != KILLFRENZY_ONGOING)
		return;
	Status = KILLFRENZY_FAILED;
	CPopulation::m_AllRandomPedsThisType = -1;
	TimeOfFrenzyStart = CTimer::GetTimeInMilliseconds();
	DealWithWeaponChangeAtEndOfFrenzy();
}

void
CDarkel::RegisterKillByPlayer(CPed *victim, eWeaponType weapon, bool headshot)
{
	if (Status == KILLFRENZY_ONGOING &&
		(weapon == WeaponType || weapon == WEAPONTYPE_UZI_DRIVEBY && WeaponType == WEAPONTYPE_UZI ||
			weapon == WEAPONTYPE_RAMMEDBYCAR && WeaponType == WEAPONTYPE_RUNOVERBYCAR ||
			weapon == WEAPONTYPE_RUNOVERBYCAR && WeaponType == WEAPONTYPE_RAMMEDBYCAR ||
			weapon == WEAPONTYPE_FLAMETHROWER && WeaponType == WEAPONTYPE_MOLOTOV)) {
		if (ModelToKill == FRENZY_ANY_PED || victim->GetModelIndex() == ModelToKill ||
			victim->GetModelIndex() == ModelToKill2 || victim->GetModelIndex() == ModelToKill3 ||
			victim->GetModelIndex() == ModelToKill4) {
			if (!bNeedHeadShot || headshot) {
				KillsNeeded--;
				DMAudio.PlayFrontEndSound(SOUND_RAMPAGE_KILL, 0);
			}
		}
	}
	RegisteredKills[victim->GetModelIndex()]++;
	CStats::PeopleKilledByPlayer++;
	if (victim->bChrisCriminal)
		CStats::PedsKilledOfThisType[PEDTYPE_CRIMINAL]++;
	else
		CStats::PedsKilledOfThisType[victim->m_nPedType]++;
	if (headshot)
		CStats::HeadsPopped++;
	CStats::KillsSinceLastCheckpoint++;
}

void
CDarkel::RegisterKillNotByPlayer(CPed *, eWeaponType)
{
	CStats::PeopleKilledByOthers++;
}

void
CDarkel::RegisterCarBlownUpByPlayer(CVehicle *vehicle)
{
	if (Status == KILLFRENZY_ONGOING) {
		if (ModelToKill == FRENZY_ANY_CAR || vehicle->GetModelIndex() == ModelToKill ||
			vehicle->GetModelIndex() == ModelToKill2 || vehicle->GetModelIndex() == ModelToKill3 ||
			vehicle->GetModelIndex() == ModelToKill4) {
			KillsNeeded--;
			DMAudio.PlayFrontEndSound(SOUND_RAMPAGE_CAR_BLOWN, 0);
		}
	}
	RegisteredKills[vehicle->GetModelIndex()]++;
	switch (vehicle->GetVehicleAppearance()) {
	case VEHICLE_APPEARANCE_BOAT: CStats::BoatsExploded++; break;
	case VEHICLE_APPEARANCE_CAR:
	case VEHICLE_APPEARANCE_BIKE: CStats::CarsExploded++; break;
	case VEHICLE_APPEARANCE_HELI:
	case VEHICLE_APPEARANCE_PLANE: CStats::HelisDestroyed++; break;
	}
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline uint8
GetFrenzyWeaponSlot(eWeaponType weaponType) // name ours
{
	if (weaponType == WEAPONTYPE_UZI_DRIVEBY)
		return CWeaponInfo::GetWeaponInfo(WEAPONTYPE_UZI)->m_nWeaponSlot;
	if (weaponType == WEAPONTYPE_RAMMEDBYCAR || weaponType == WEAPONTYPE_RUNOVERBYCAR)
		return CWeaponInfo::GetWeaponInfo(WEAPONTYPE_UNARMED)->m_nWeaponSlot;
	return CWeaponInfo::GetWeaponInfo(weaponType)->m_nWeaponSlot;
}

void
CDarkel::StartFrenzy(eWeaponType weaponType, int32 time, uint16 kill, int32 modelId0, uint16 *text, int32 modelId2,
	int32 modelId3, int32 modelId4, bool standardSound, bool needHeadShot)
{
	eWeaponType fixedWeapon;
	if (weaponType == WEAPONTYPE_UZI_DRIVEBY)
		fixedWeapon = WEAPONTYPE_UZI;
	else if (weaponType == WEAPONTYPE_RAMMEDBYCAR || weaponType == WEAPONTYPE_RUNOVERBYCAR)
		fixedWeapon = WEAPONTYPE_UNARMED;
	else
		fixedWeapon = weaponType;

	WeaponType = weaponType;
	Status = KILLFRENZY_ONGOING;
	KillsNeeded = kill;
	KillsTotal = kill;
	ModelToKill = modelId0;
	ModelToKill2 = modelId2;
	ModelToKill3 = modelId3;
	ModelToKill4 = modelId4;
	pStartMessage = text;

	if (pStartMessage == TheText.Get("PAGE_00")) {
		bProperKillFrenzy = true;
		pStartMessage = nil;
	} else
		bProperKillFrenzy = false;

	bStandardSoundAndMessages = standardSound;
	bNeedHeadShot = needHeadShot;
	TimeOfFrenzyStart = CTimer::GetTimeInMilliseconds();
	TimeLimit = time;
	PreviousTime = time / 1000;

	if (fixedWeapon < WEAPONTYPE_TOTALWEAPONS) {
		CWeaponInfo *info;
		if (weaponType == WEAPONTYPE_UZI_DRIVEBY)
			info = CWeaponInfo::GetWeaponInfo(WEAPONTYPE_UZI);
		else if (weaponType == WEAPONTYPE_RAMMEDBYCAR || weaponType == WEAPONTYPE_RUNOVERBYCAR)
			info = CWeaponInfo::GetWeaponInfo(WEAPONTYPE_UNARMED);
		else
			info = CWeaponInfo::GetWeaponInfo(weaponType);
		uint8 slot = info->m_nWeaponSlot;
		InterruptedWeaponType = FindPlayerPed()->m_weapons[slot].GetType();
		AmmoInterruptedWeapon = FindPlayerPed()->m_weapons[slot].m_nAmmoTotal;
		InterruptedWeaponSelected = FindPlayerPed()->GetWeapon()->m_eWeaponType;
		if (InterruptedWeaponType)
			CModelInfo::GetModelInfo(CWeaponInfo::GetWeaponInfo((eWeaponType)InterruptedWeaponType)->m_nModelId)
				->AddRef();
		FindPlayerPed()->RemoveWeaponAnims(InterruptedWeaponType, -1000.0f);
		FindPlayerPed()->GiveWeapon(fixedWeapon, 30000);
		FindPlayerPed()->SetCurrentWeapon(fixedWeapon);
		FindPlayerPed()->MakeChangesForNewWeapon(fixedWeapon);
		if (FindPlayerVehicle()) {
			FindPlayerPed()->SetCurrentWeapon(FindPlayerPed()->m_nSelectedWepSlot);
			FindPlayerPed()->SetAmmo((eWeaponType)FindPlayerPed()->GetWeapon()->GetWeaponType(),
				Min(FindPlayerPed()->GetWeapon()->m_nAmmoTotal,
					CWeaponInfo::GetWeaponInfo(FindPlayerPed()->GetWeapon()->m_eWeaponType)->m_nAmountofAmmunition));
			FindPlayerPed()->ClearWeaponTarget();
		}
	}
	if (bStandardSoundAndMessages)
		DMAudio.PlayFrontEndSound(SOUND_RAMPAGE_START, 0);
}

void
CDarkel::ResetModelsKilledByPlayer()
{
	for (int32 i = 0; i < 240; i++)
		RegisteredKills[i] = 0;
}

int16
CDarkel::QueryModelsKilledByPlayer(int32 modelId)
{
	return RegisteredKills[modelId];
}

uint8
CDarkel::CalcFade(uint32 time, uint32 start, uint32 end)
{
	if (time < start || time > end)
		return 0;
	if (time < start + 500)
		return 255 * (time - start) / 500;
	else if (time > end - 500)
		return 255 * (end - time) / 500;
	else
		return 255;
}

void
CDarkel::DealWithWeaponChangeAtEndOfFrenzy()
{
	eWeaponType fixedWeapon;
	if (WeaponType == WEAPONTYPE_UZI_DRIVEBY)
		fixedWeapon = WEAPONTYPE_UZI;
	else if (WeaponType == WEAPONTYPE_RAMMEDBYCAR || WeaponType == WEAPONTYPE_RUNOVERBYCAR)
		fixedWeapon = WEAPONTYPE_UNARMED;
	else
		fixedWeapon = (eWeaponType)WeaponType;

	if (fixedWeapon < WEAPONTYPE_TOTALWEAPONS && InterruptedWeaponType)
		CModelInfo::GetModelInfo(CWeaponInfo::GetWeaponInfo((eWeaponType)InterruptedWeaponType)->m_nModelId)
			->RemoveRef();

	if (fixedWeapon < WEAPONTYPE_TOTALWEAPONS) {
		uint8 slot = CWeaponInfo::GetWeaponInfo(fixedWeapon)->m_nWeaponSlot;
		FindPlayerPed()->RemoveWeaponModel(
			CWeaponInfo::GetWeaponInfo(FindPlayerPed()->m_weapons[slot].m_eWeaponType)->m_nModelId);
		FindPlayerPed()->m_weapons[slot].m_eWeaponType = WEAPONTYPE_UNARMED;
		FindPlayerPed()->m_weapons[slot].m_nAmmoTotal = 0;
		FindPlayerPed()->m_weapons[slot].m_nAmmoInClip = 0;
		FindPlayerPed()->m_weapons[slot].m_eWeaponState = WEAPONSTATE_READY;
		FindPlayerPed()->RemoveWeaponAnims(fixedWeapon, -1000.0f);
		FindPlayerPed()->m_nSelectedWepSlot =
			CWeaponInfo::GetWeaponInfo((eWeaponType)InterruptedWeaponType)->m_nWeaponSlot;
		FindPlayerPed()->GiveWeapon((eWeaponType)InterruptedWeaponType, AmmoInterruptedWeapon);
		FindPlayerPed()->SetCurrentWeapon((eWeaponType)InterruptedWeaponSelected);
	}

	if (FindPlayerVehicle()) {
		FindPlayerPed()->RemoveWeaponModel(
			CWeaponInfo::GetWeaponInfo(FindPlayerPed()->GetWeapon()->m_eWeaponType)->m_nModelId);
		if (FindPlayerPed()->m_weapons[WEAPONSLOT_SUBMACHINEGUN].m_eWeaponType == WEAPONTYPE_UNARMED) {
			FindPlayerPed()->m_nSelectedWepSlot = WEAPONSLOT_UNARMED;
			FindPlayerPed()->SetCurrentWeapon(FindPlayerPed()->m_nSelectedWepSlot);
		} else {
			FindPlayerPed()->m_nSelectedWepSlot = WEAPONSLOT_SUBMACHINEGUN;
			FindPlayerPed()->SetCurrentWeapon(FindPlayerPed()->m_nSelectedWepSlot);
		}
		FindPlayerPed()->MakeChangesForNewWeapon(FindPlayerPed()->GetWeapon()->m_eWeaponType);
		FindPlayerPed()->RemoveDrivebyAnims();
	} else {
		TheCamera.ClearPlayerWeaponMode();
		CWeaponEffects::ClearCrossHair();
		FindPlayerPed()->ClearPointGunAt();
		CPlayerPed *player = FindPlayerPed();
		player->m_pPointGunAt = nil;
		player->unk_298 = -1;
	}
}
