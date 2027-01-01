// "TRY AGAIN" after a mission has failed, as in reVC: the game is saved when a mission begins, and this save is loaded.
// The script of the game gives the player his place, weapons and armour back after every loading, from variables that
// it fills in the safehouse; here they are filled for the place where the mission begins. So he stands on the contact
// point again and the mission starts anew. The save is a file of its own (RETRY_FILE) beside the saves of the player:
// the menu does not show it, and the start of the program does not take it for the newest one
#include "camera.h"
#include "cutscenemgr.h"
#include "frontend.h"
#include "game.h"
#include "hud.h"
#include "libmc.h"
#include "memorycard.h"
#include "messages.h"
#include "pad.h"
#include "ped.h"
#include "pickups.h"
#include "playerinfo.h"
#include "script.h"
#include "streaming.h"
#include "text.h"
#include "timer.h"
#include "world.h"
#include "missionretry.h"
#include "settings.h"

enum { AFTER_MESSAGE = 3000, TOO_LATE = 60000, SETTLED = 1000 };

// variables of the script MAIN that its part for the safehouses fills before it opens the menu for saving
enum {
	VAR_GAME_LOADED = 6, // 1 in a saved game
	VAR_POSITION, // x, y, z
	VAR_AMMO = 124, // of each weapon, order of gWeapons; 1 for the others
	NUM_WEAPONS = 33,
	VAR_CURRENT_WEAPON = 158,
	VAR_ARMOUR = 160,
	VAR_MONEY,
	VAR_HEADING, // degrees
	VAR_SAFEHOUSE = 211, // in which the game was saved, 1 to 3; -1 afterwards
	VAR_EARNINGS = 290, // what lies in the pickups of these businesses
	NUM_BUSINESSES = 4,
	VAR_PED_ZOOM = 516,
	VAR_BUSINESSES = 1099, // open, pickup; of each
	VAR_IN_SAFEHOUSE = 1116,
	FIRST_VAR = VAR_GAME_LOADED,
	NUM_VARS = VAR_PED_ZOOM + 1 - FIRST_VAR
};
// of the only MAIN.SCM that is known; in another one the variables may have other numbers
enum { MAIN_SCRIPT_SIZE = 272710, VARIABLE_SPACE = 17484 };
// the scripts before it prepare a new game; the first mission begins anew without our help
enum { LAST_PREPARATION = 8, FIRST_MISSION = 9 };

static const int8 gWeapons[NUM_WEAPONS] = { WEAPONTYPE_CAMERA, WEAPONTYPE_BRASSKNUCKLE, WEAPONTYPE_SCREWDRIVER,
	WEAPONTYPE_HAMMER, WEAPONTYPE_GOLFCLUB, WEAPONTYPE_NIGHTSTICK, WEAPONTYPE_BASEBALLBAT, WEAPONTYPE_CLEAVER,
	WEAPONTYPE_KATANA, WEAPONTYPE_KNIFE, WEAPONTYPE_MACHETE, WEAPONTYPE_CHAINSAW, WEAPONTYPE_GRENADE,
	WEAPONTYPE_MOLOTOV, WEAPONTYPE_TEARGAS, WEAPONTYPE_DETONATOR_GRENADE, WEAPONTYPE_COLT45, WEAPONTYPE_PYTHON,
	WEAPONTYPE_SHOTGUN, WEAPONTYPE_SPAS12_SHOTGUN, WEAPONTYPE_STUBBY_SHOTGUN, WEAPONTYPE_TEC9,
	WEAPONTYPE_SILENCED_INGRAM, WEAPONTYPE_UZI, WEAPONTYPE_MP5, WEAPONTYPE_RUGER, WEAPONTYPE_M4,
	WEAPONTYPE_ROCKETLAUNCHER, WEAPONTYPE_M60, WEAPONTYPE_FLAMETHROWER, WEAPONTYPE_MINIGUN, WEAPONTYPE_SNIPERRIFLE,
	WEAPONTYPE_LASERSCOPE };

// Where the player was before the script began with the mission: it shows the contact first and moves him for that
static struct {
	bool valid;
	CVector position;
	float heading; // degrees
	int32 weapon;
} gPlace;
static bool gSaved, gFailed, gOffered, gWanted;
static uint32 gFailedTime;
static uint32 gLoadedTime; // 0: nothing is left to do after the loading

static int32 *
Variables()
{
	return (int32 *)CTheScripts::ScriptSpace;
}

static bool
IsScriptKnown()
{
	return CTheScripts::MainScriptSize == MAIN_SCRIPT_SIZE && CTheScripts::GetSizeOfVariableSpace() == VARIABLE_SPACE;
}

static bool
IsPlayerFree(CPlayerInfo *info)
{
	return info->m_WBState == WBSTATE_PLAYING && !info->m_pPed->DyingOrDead() && !TheCamera.GetFading() &&
		!TheCamera.m_WideScreenOn && !CPad::GetPad(0)->ArePlayerControlsDisabled() && !CCutsceneMgr::ms_running;
}

static void
RememberPlace(CPlayerPed *player)
{
	gPlace.valid = !player->InVehicle() && !player->DyingOrDead() && CGame::currArea == AREA_MAIN_MAP;
	gPlace.position = player->GetPosition();
	gPlace.heading = RADTODEG(player->GetForward().Heading());
	if (gPlace.heading < 0.0f)
		gPlace.heading += 360.0f;
	gPlace.weapon = player->GetWeapon()->m_eWeaponType;
}

static bool
WriteSave(CPlayerInfo *info)
{
	CPlayerPed *player = info->m_pPed;
	int32 *vars = Variables(), old[NUM_VARS];
	memcpy(old, &vars[FIRST_VAR], sizeof(old));
	vars[VAR_GAME_LOADED] = 1;
	for (int32 i = 0; i < NUM_WEAPONS; i++) {
		vars[VAR_AMMO + i] = 0;
		for (int32 k = 0; k < TOTAL_WEAPON_SLOTS; k++)
			if (player->m_weapons[k].m_eWeaponType == gWeapons[i])
				vars[VAR_AMMO + i] = gWeapons[i] >= WEAPONTYPE_BRASSKNUCKLE && gWeapons[i] <= WEAPONTYPE_CHAINSAW
					? 1
					: player->m_weapons[k].m_nAmmoTotal;
	}
	vars[VAR_CURRENT_WEAPON] = gPlace.weapon;
	vars[VAR_ARMOUR] = (int32)player->m_fArmour;
	vars[VAR_MONEY] = info->m_nMoney;
	memcpy(&vars[VAR_POSITION], &gPlace.position, 3 * sizeof(float));
	memcpy(&vars[VAR_HEADING], &gPlace.heading, sizeof(float));
	vars[VAR_SAFEHOUSE] = 0; // none, but the game is not a new one either (number of cars in the garages)
	vars[VAR_PED_ZOOM] = (int32)TheCamera.PedZoomIndicator;
	for (int32 i = 0; i < NUM_BUSINESSES; i++) {
		const float none = -1.0f;
		if (vars[VAR_BUSINESSES + 2 * i] == 1)
			vars[VAR_EARNINGS + i] = (int32)CPickups::GetValue(vars[VAR_BUSINESSES + 2 * i + 1]);
		else
			memcpy(&vars[VAR_EARNINGS + i], &none, sizeof(none));
	}

	TheMemoryCard.CurrentCard = CARD_ONE;
	const int32 file = TheMemoryCard.OpenMemCardFile(CARD_ONE, RETRY_FILE, SCE_CREAT | SCE_RDWR);
	bool ok = TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS;
	if (ok) {
		ok = GenericSave(file);
		TheMemoryCard.CloseMemCardFile(file);
		ok = ok && TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS;
	}
	memcpy(&vars[FIRST_VAR], old, sizeof(old));
	return ok;
}

void
SaveBeforeMission(int32 mission)
{
	if (!GetSetting(SETTING_MISSIONRETRY) || mission <= LAST_PREPARATION || mission == FIRST_MISSION ||
		CTheScripts::bAlreadyRunningAMissionScript)
		return;
	CPlayerInfo *info = &CWorld::Players[CWorld::PlayerInFocus];
	gFailed = false;
	// what begins in a vehicle has no contact point: taxi, ambulance ..
	gSaved = info->m_pPed && gPlace.valid && !info->m_pPed->InVehicle() && !info->m_pPed->DyingOrDead() &&
		IsScriptKnown() && WriteSave(info);
}

static bool
IsFailureShown()
{
	const uint16 *failed = TheText.Get("M_FAIL");
	for (const tBigMessage &m : CMessages::BIGMessages)
		if (m.m_Stack[0].m_pText == failed)
			return true;
	return false;
}

bool
IsRetryOffered()
{
	const bool offered = gOffered;
	gOffered = false;
	return offered;
}

// The page that loads a save does the rest, see UseRetryFile
void
RetryMission()
{
	gWanted = true;
	FrontEndMenuManager.ChangeScreen(MENUPAGE_LOADING_IN_PROGRESS);
}

bool
UseRetryFile()
{
	if (!gWanted)
		return false;
	gWanted = false;
	strcpy(LoadFileName, RETRY_FILE);
	CStreaming::DeleteAllRslObjects(); // as CheckSlotDataValid
	return true;
}

bool
IsRetryLoading()
{
	return strcmp(LoadFileName, RETRY_FILE) == 0;
}

// The script takes it for granted that the player is in a safehouse: the radar is off, nobody sees him, and the light
// is that of the room
void
EndOfRetryLoading()
{
	if (!IsRetryLoading())
		return;
	LoadFileName[0] = '\0';
	Variables()[VAR_IN_SAFEHOUSE] = 0;
	CHud::bScriptDontDisplayRadar = false;
	CHud::unk_3da048 = 0;
	if (CPlayerPed *player = FindPlayerPed())
		player->m_Wanted.m_bIgnoredByEveryone = false;
	gLoadedTime = CTimer::GetTimeInMilliseconds() + SETTLED;
}

void
ProcessMissionRetry()
{
	CPlayerInfo *info = &CWorld::Players[CWorld::PlayerInFocus];
	const uint32 now = CTimer::GetTimeInMilliseconds();
	if (FrontEndMenuManager.m_bGameRestarted || info->m_pPed == nil || !GetSetting(SETTING_MISSIONRETRY)) {
		gSaved = gFailed = false;
		gPlace.valid = false;
		return;
	}
	if (gLoadedTime && now > gLoadedTime) { // now the garages know it
		gLoadedTime = 0;
		if (Variables()[VAR_SAFEHOUSE] == 0)
			Variables()[VAR_SAFEHOUSE] = -1;
	}
	if (!CTheScripts::IsPlayerOnAMission())
		RememberPlace(info->m_pPed);
	if (!gSaved)
		return;
	if (!gFailed) {
		if (IsFailureShown()) {
			gFailed = true;
			gFailedTime = now;
		}
		return;
	}
	if (now - gFailedTime > TOO_LATE)
		gSaved = gFailed = false;
	else if (!CTheScripts::IsPlayerOnAMission() && now - gFailedTime > AFTER_MESSAGE && IsPlayerFree(info)) {
		CMenuManager &menu = FrontEndMenuManager;
		gSaved = gFailed = false;
		if (menu.m_bMenuActive || menu.m_bActivateSaveMenu || CMenuManager::m_bPauseMenuDisabled)
			return;
		gOffered = true;
		menu.m_bActivateSaveMenu = true;
	}
}
