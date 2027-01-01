// CHud: health, money, clock, weapon, radar frame, help text, subtitles and big messages. Names after Vice City
#include "illegalcopy.h"
#include "tostring.h"
#include "hud.h"
#include "font.h"
#include "text.h"
#include "messages.h"
#include "camera.h"
#include "render.h"
#include "radar.h"
#include "timer.h"
#include "clock.h"
#include "world.h"
#include "ped.h"
#include "wanted.h"
#include "weapon.h"
#include "modelinfo.h"
#include "playerinfo.h"
#include "script.h"
#include "stats.h"
#include "streaming.h"
#include "texlist.h"
#include "frontend.h"
#include "general.h"
#include "dmaudio.h"
#include "darkel.h"
#include "cutscenemgr.h"
#include "pad.h"
#include "pools.h"
#include "onscreentimer.h"

extern "C" int sprintf(char *str, const char *format, ...);
extern "C" int atoi(const char *str);
#include "display.h"
//! MAYBE: a helper of ours, whether the original had one is not known
inline TexListDef *
GetTexList(int32 slot)
{
	return CTexListStore::ms_pTexListPool->GetSlot(slot);
} // name ours
RslTexture *RslTexListFindHashNamedTexture(RslTexList *texList, uint32 key);
extern char gString[];
extern uint16 gUString[];

#define PLAYERINFO CWorld::Players[CWorld::PlayerInFocus]
#define WIDESCREEN WIDE_LAYOUT(CMenuManager::m_PrefsFogLightEffects)
// text is narrower with the wide screen setting
#define TEXT_SCALE_X(x) (WIDESCREEN ? (x) * 0.54f * 0.9f : (x) * 0.54f)
#define SetTextScale(x, y) CFont::SetScale(TEXT_SCALE_X(x), (y))

struct sWeaponFilenames {
	const char *name, *mask;
};

CSprite2d CHud::Sprites[NUM_HUD_SPRITES];
int32 CHud::m_Wants_To_Draw_3dMarkers;
int32 CHud::m_Wants_To_Draw_Hud, CHud::mAlwaysAllowHelpText, CHud::bScriptDontDisplayRadar;
int16 CHud::m_ItemToFlash;
int32 CHud::m_ZoneNameTimer, CHud::m_ZoneState;
uint16 *CHud::m_pZoneName, *CHud::m_pLastZoneName, *CHud::m_ZoneToPrint;
int32 CHud::m_HelpMessageTimer, CHud::m_HelpMessageState;
float CHud::m_HelpMessageDisplayTime;
int32 CHud::m_HelpMessageFadeTimer, CHud::m_HelpMessageQuick, CHud::m_HelpMessageDisplayForever;
uint16 *CHud::m_pVehicleName, *CHud::m_pLastVehicleName, *CHud::m_pVehicleNameToPrint;
int32 CHud::m_VehicleNameTimer;
int32 CHud::m_VehicleFadeTimer, CHud::m_VehicleState;
uint8 CHud::m_MessageAfterFade;
uint32 CHud::m_LastTimeEnergyLost;
int32 CHud::m_EnergyLostState, CHud::m_DisplayScoreState, CHud::m_WantedState;
int32 CHud::m_LastDisplayScore, CHud::unk_3da048;
int16 SpriteBrightness; // 3da044
int32 CHud::m_EnergyLostTimer, CHud::m_DisplayScoreTimer, CHud::m_WantedTimer, CHud::m_WeaponTimer, CHud::m_WeaponState;
int32 CHud::m_EnergyLostFadeTimer, CHud::m_DisplayScoreFadeTimer, CHud::m_LastWanted, CHud::m_WantedFadeTimer,
	CHud::m_LastWeapon, CHud::m_WeaponFadeTimer, CHud::m_ClockState;
int32 CHud::m_ZoneFadeTimer;
uint16 CHud::m_HelpMessage[HELP_MSG_LENGTH], CHud::m_LastHelpMessage[HELP_MSG_LENGTH],
	CHud::m_HelpMessageToPrint[HELP_MSG_LENGTH], CHud::m_Message[SUBTITLES_LENGTH];
uint16 CHud::m_BigMessage[NUMBIGMESSAGES][BIG_MESSAGE_LENGTH], CHud::LastBigMessage[NUMBIGMESSAGES][BIG_MESSAGE_LENGTH];
float CHud::BigMessageInUse[NUMBIGMESSAGES], CHud::BigMessageX[NUMBIGMESSAGES], CHud::BigMessageAlpha[NUMBIGMESSAGES];
int32 CounterOnLastFrame[NUMONSCREENCOUNTERS]; // 434ea8
int16 OddJob2OffTimerUnused; // 3d98ec, name ours
float PagerXOffset;
int16 PagerTimer; // 3d98f4
int16 OddJob2Timer;
float OddJob2XOffset, OddJob2OffTimer;
int16 CounterFlashTimer[NUMONSCREENCOUNTERS]; // 3d9900
int32 TimerOnLastFrame;
int16 TimerFlashTimer;
int16 PagerOn = 0, OddJob2On = 0; // 3d649c, 3d649e
uint8 CHud::m_HudAlpha = 209;
int32 CHud::mFadeHudAlphaDown = 0;
uint8 gClockEventHour = 0,
	  gClockEventMinute = 0; // 3d64a8, names of these ours: script command SET_CLOCK_EVENT_WARNING, the clock blinks
													// from gClockEventWarning minutes before this time
uint16 gClockEventWarning = 0;
uint8 gClockWarningOn = 0;
int32 gClockWasHidden = 0; // 3d64b4
sWeaponFilenames WeaponFilenames[NUM_HUD_SPRITES] = { { "fist", "noMaskNeeded" }, { "brassk", "brasskA" },
	{ "screw", "screwA" }, { "golf", "golfA" }, { "nightstick", "nightstickA" }, { "knife", "knifeA" },
	{ "bat", "batm" }, { "hammer", "hammerA" }, { "cleaver", "cleaverA" }, { "machete", "macheteA" },
	{ "sword", "swordA" }, { "chainsaw", "chainsawA" }, { "grenade", "grenadeA" }, { "grenade", "grenadeA" },
	{ "teargas", "teargasA" }, { "molotov", "molotovA" }, { "rocket", "rocketA" }, { "handGun1", "handGun1A" },
	{ "", "" }, { "python", "pythonA" }, { "chromegun", "chromegunA" }, { "shotgspa", "spasshotGunA" },
	{ "stubshotGun", "stubshotGunA" }, { "tec9", "tec9A" }, { "uzi1", "uzi1A" }, { "uzi2", "uzi2A" }, { "mp5", "mp5A" },
	{ "", "" }, { "m4", "m4A" }, { "ruger", "rugerA" }, { "sniper", "sniperA" }, { "laserscope", "laserscopeA" },
	{ "", "" }, { "rocket", "rocketA" }, { "flamer", "flamerA" }, { "m60", "m60A" }, { "minigun", "minigunA" },
	{ "bomb", "bombA" }, { "", "" }, { "camera", "cameraA" }, { "", "" }, { "siterocket", "siterocket" }, { "", "" },
	{ "", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "radardisc", "radardisc" },
	{ "radardiscback", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "", "" }, { "bar_inside1dark", "" },
	{ "bar_inside2dark", "" }, { "hudnumbers", "" }, { "bar_inside1", "" }, { "bar_inside2", "" },
	{ "bar_outline", "" }, { "sitesniper", "sitesniperm" }, { "siteM16", "siteM16m" }, { "sitelaser", "sitelaserm" },
	{ "laserdot", "laserdotm" }, { "viewfinder_128", "viewfinder_128m" }, { "bleeder", "" },
	{ "gren_rem", "noMaskNeeded" } };
RslTexture *gpSniperSightTex = nil, *gpRocketSightTex = nil, *gpViewFinderTex = nil, *gpLaserSightTex = nil,
		   *gpLaserDotTex = nil;

void
CHud::Initialise()
{
	int32 i, j;
	int32 slot = CTexListStore::FindTexListSlot("hud");
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(slot);
	m_Wants_To_Draw_Hud = true;
	m_Wants_To_Draw_3dMarkers = true;
	mAlwaysAllowHelpText = false;
	for (i = 0; i < NUM_HUD_SPRITES; i++)
		Sprites[i].SetTexture(WeaponFilenames[i].name, WeaponFilenames[i].mask);
	m_ZoneNameTimer = 0;
	m_pZoneName = nil;
	m_pLastZoneName = nil;
	m_ZoneState = 0;
	for (i = 0; i < HELP_MSG_LENGTH; i++) {
		m_HelpMessage[i] = 0;
		m_LastHelpMessage[i] = 0;
		m_HelpMessageToPrint[i] = 0;
	}
	m_HelpMessageTimer = 0;
	m_HelpMessageDisplayTime = 1.0f;
	m_HelpMessageFadeTimer = 0;
	m_HelpMessageState = 0;
	m_HelpMessageQuick = false;
	m_HelpMessageDisplayForever = false;
	m_pVehicleName = nil;
	m_pLastVehicleName = nil;
	m_pVehicleNameToPrint = nil;
	m_VehicleNameTimer = 0;
	m_VehicleFadeTimer = 0;
	m_VehicleState = 0;
	for (i = 0; i < SUBTITLES_LENGTH; i++)
		m_Message[i] = 0;
	m_MessageAfterFade = 0;
	for (i = 0; i < NUMBIGMESSAGES; i++) {
		BigMessageInUse[i] = 0.0f;
		for (j = 0; j < BIG_MESSAGE_LENGTH; j++)
			m_BigMessage[i][j] = 0;
	}
	if (gpSniperSightTex == nil)
		gpSniperSightTex = RslTextureRead("sitesniper", nil);
	if (gpRocketSightTex == nil)
		gpRocketSightTex = RslTextureRead("siterocket", nil);
	if (gpLaserSightTex == nil)
		gpLaserSightTex = RslTextureRead("sitelaser", nil);
	if (gpLaserDotTex == nil)
		gpLaserDotTex = RslTextureRead("laserdot", "laserdotm");
	if (gpViewFinderTex == nil)
		gpViewFinderTex = RslTextureRead("viewfinder_128", "viewfinder_128m");
	for (i = 0; i < NUMONSCREENCOUNTERS; i++) {
		CounterOnLastFrame[i] = false;
		CounterFlashTimer[i] = 0;
	}
	TimerOnLastFrame = false;
	TimerFlashTimer = 0;
	SpriteBrightness = 0;
	PagerXOffset = 150.0f;
	bScriptDontDisplayRadar = false;
	unk_3da048 = 0;
	PagerOn = 0;
	OddJob2OffTimerUnused = 0;
	PagerTimer = 0;
	OddJob2On = 0;
	OddJob2Timer = 0;
	OddJob2XOffset = 0.0f;
	OddJob2OffTimer = 0.0f;
	m_ItemToFlash = ITEM_NONE;
	m_LastTimeEnergyLost = PLAYERINFO.m_nTimeLastHealthLoss;
	m_LastDisplayScore = PLAYERINFO.m_nVisibleMoney;
	m_EnergyLostTimer = 0;
	m_EnergyLostFadeTimer = 0;
	m_EnergyLostState = FADE_DISABLED;
	m_DisplayScoreTimer = 0;
	m_DisplayScoreFadeTimer = 0;
	m_DisplayScoreState = FADE_DISABLED;
	m_LastWanted = 0;
	m_WantedTimer = 0;
	m_WantedFadeTimer = 0;
	m_WantedState = FADE_DISABLED;
	m_LastWeapon = 0;
	m_WeaponTimer = 0;
	m_WeaponFadeTimer = 0;
	m_WeaponState = FADE_DISABLED;
	m_ClockState = 1;
	CTexListStore::PopCurrentTexList();
}

void
CHud::ReInitialise()
{
	int32 i, j;
	m_Wants_To_Draw_Hud = true;
	m_Wants_To_Draw_3dMarkers = true;
	mAlwaysAllowHelpText = false;
	m_ZoneNameTimer = 0;
	m_pZoneName = nil;
	m_pLastZoneName = nil;
	m_ZoneState = 0;
	for (i = 0; i < HELP_MSG_LENGTH; i++) {
		m_HelpMessage[i] = 0;
		m_LastHelpMessage[i] = 0;
		m_HelpMessageToPrint[i] = 0;
	}
	m_HelpMessageTimer = 0;
	m_HelpMessageDisplayTime = 1.0f;
	m_HelpMessageFadeTimer = 0;
	m_HelpMessageState = 0;
	m_HelpMessageQuick = false;
	m_HelpMessageDisplayForever = false;
	m_pVehicleName = nil;
	m_pLastVehicleName = nil;
	m_pVehicleNameToPrint = nil;
	m_VehicleNameTimer = 0;
	m_VehicleFadeTimer = 0;
	m_VehicleState = 0;
	for (i = 0; i < SUBTITLES_LENGTH; i++)
		m_Message[i] = 0;
	m_MessageAfterFade = 0;
	for (i = 0; i < NUMBIGMESSAGES; i++) {
		BigMessageInUse[i] = 0.0f;
		for (j = 0; j < BIG_MESSAGE_LENGTH; j++)
			m_BigMessage[i][j] = 0;
	}
	for (i = 0; i < NUMONSCREENCOUNTERS; i++) {
		CounterOnLastFrame[i] = false;
		CounterFlashTimer[i] = 0;
	}
	TimerOnLastFrame = false;
	TimerFlashTimer = 0;
	SpriteBrightness = 0;
	PagerXOffset = 150.0f;
	bScriptDontDisplayRadar = false;
	unk_3da048 = 0;
	PagerOn = 0;
	OddJob2OffTimerUnused = 0;
	PagerTimer = 0;
	OddJob2On = 0;
	OddJob2Timer = 0;
	OddJob2XOffset = 0.0f;
	OddJob2OffTimer = 0.0f;
	m_ItemToFlash = ITEM_NONE;
	m_LastTimeEnergyLost = PLAYERINFO.m_nTimeLastHealthLoss;
	m_LastDisplayScore = PLAYERINFO.m_nVisibleMoney;
	m_EnergyLostTimer = 0;
	m_EnergyLostFadeTimer = 0;
	m_EnergyLostState = FADE_DISABLED;
	m_DisplayScoreTimer = 0;
	m_DisplayScoreFadeTimer = 0;
	m_DisplayScoreState = FADE_DISABLED;
	m_LastWanted = 0;
	m_WantedTimer = 0;
	m_WantedFadeTimer = 0;
	m_WantedState = FADE_DISABLED;
	m_LastWeapon = 0;
	m_WeaponTimer = 0;
	m_WeaponFadeTimer = 0;
	m_WeaponState = FADE_DISABLED;
	m_ClockState = 1;
}

void
CHud::GetRidOfAllHudMessages()
{
	int32 i, j;
	m_ZoneNameTimer = 0;
	m_pZoneName = nil;
	m_pLastZoneName = nil;
	m_ZoneState = 0;
	for (i = 0; i < HELP_MSG_LENGTH; i++) {
		m_HelpMessage[i] = 0;
		m_LastHelpMessage[i] = 0;
		m_HelpMessageToPrint[i] = 0;
	}
	m_HelpMessageTimer = 0;
	m_HelpMessageDisplayTime = 1.0f;
	m_HelpMessageFadeTimer = 0;
	m_HelpMessageState = 0;
	m_HelpMessageQuick = false;
	m_HelpMessageDisplayForever = false;
	m_pVehicleName = nil;
	m_pLastVehicleName = nil;
	m_pVehicleNameToPrint = nil;
	m_VehicleNameTimer = 0;
	m_VehicleFadeTimer = 0;
	m_VehicleState = 0;
	for (i = 0; i < SUBTITLES_LENGTH; i++)
		m_Message[i] = 0;
	for (i = 0; i < NUMBIGMESSAGES; i++)
		for (j = 0; j < BIG_MESSAGE_LENGTH; j++)
			m_BigMessage[i][j] = 0;
}

void
CHud::SetZoneName(uint16 *name)
{
	m_pZoneName = name;
}

void
CHud::SetHelpMessage(uint16 *message, bool quick, bool displayForever, bool addToBrief)
{
	uint16 i;
	if (message == nil)
		mAlwaysAllowHelpText = false;
	else if (addToBrief)
		CMessages::AddToPreviousBriefArray(message, -1, -1, -1, -1, -1, -1, nil);
	for (i = 0; i < HELP_MSG_LENGTH; i++) {
		m_HelpMessage[i] = 0;
		m_LastHelpMessage[i] = 0;
		m_HelpMessageToPrint[i] = 0;
	}
	CMessages::WideStringCopy(m_HelpMessage, message, HELP_MSG_LENGTH);
	CMessages::InsertPlayerControlKeysInString(m_HelpMessage);
	if (m_HelpMessageState == 0 ||
		!CMessages::WideStringCompare(m_HelpMessage, m_HelpMessageToPrint, HELP_MSG_LENGTH)) {
		for (i = 0; i < HELP_MSG_LENGTH; i++)
			m_LastHelpMessage[i] = 0;
		if (message == nil) {
			m_HelpMessage[0] = 0;
			m_HelpMessageToPrint[0] = 0;
			m_HelpMessageState = 0;
		}
		if (displayForever) {
			m_HelpMessageState = 1;
			CMessages::WideStringCopy(m_HelpMessageToPrint, m_HelpMessage, HELP_MSG_LENGTH);
			CMessages::WideStringCopy(m_LastHelpMessage, m_HelpMessage, HELP_MSG_LENGTH);
		} else
			m_HelpMessageState = 0;
		m_HelpMessageQuick = quick;
		m_HelpMessageDisplayForever = displayForever;
	}
}

bool
CHud::IsHelpMessageBeingDisplayed()
{
	return m_HelpMessageState != 0;
}

void
CHud::SetVehicleName(uint16 *name)
{
	m_pVehicleName = name;
}

float
CHud::DrawFadeState(DRAW_FADE_STATE fadingElement, int forceFadingIn)
{
	float alpha = 255.0f;
	int32 operation, timer, fadeTimer;
	switch (fadingElement) {
	case HUD_WANTED_FADING:
		operation = m_WantedState;
		timer = m_WantedTimer;
		fadeTimer = m_WantedFadeTimer;
		break;
	case HUD_ENERGY_FADING:
		operation = m_EnergyLostState;
		timer = m_EnergyLostTimer;
		fadeTimer = m_EnergyLostFadeTimer;
		break;
	case HUD_SCORE_FADING:
		operation = m_DisplayScoreState;
		timer = m_DisplayScoreTimer;
		fadeTimer = m_DisplayScoreFadeTimer;
		break;
	case HUD_WEAPON_FADING:
		operation = m_WeaponState;
		timer = m_WeaponTimer;
		fadeTimer = m_WeaponFadeTimer;
		break;
	}
	if (forceFadingIn) {
		switch (operation) {
		case FADED_OUT: fadeTimer = 0;
		case START_FADE_OUT:
		case FADING_OUT:
			operation = FADING_IN;
			timer = 5;
			break;
		}
	}
	if (operation != FADED_OUT && operation != FADE_DISABLED) {
		switch (operation) {
		case FADING_IN:
			fadeTimer += CTimer::GetTimeStepInMilliseconds();
			if (fadeTimer > 1000.0f) {
				fadeTimer = 1000;
				operation = START_FADE_OUT;
			}
			alpha = fadeTimer * 0.001f * 255.0f;
			break;
		case FADING_OUT:
			fadeTimer -= CTimer::GetTimeStepInMilliseconds();
			if (fadeTimer < 0.0f) {
				fadeTimer = 0;
				operation = FADED_OUT;
			}
			alpha = fadeTimer * 0.001f * 255.0f;
			break;
		case START_FADE_OUT:
			fadeTimer = 1000;
			alpha = 255.0f;
			if (timer > 10000.0f) {
				operation = FADING_OUT;
				fadeTimer = 3000;
			}
			break;
		}
		timer += CTimer::GetTimeStepInMilliseconds();
	}
	switch (fadingElement) {
	case HUD_WANTED_FADING:
		m_WantedState = operation;
		m_WantedTimer = timer;
		m_WantedFadeTimer = fadeTimer;
		break;
	case HUD_ENERGY_FADING:
		m_EnergyLostState = operation;
		m_EnergyLostTimer = timer;
		m_EnergyLostFadeTimer = fadeTimer;
		break;
	case HUD_SCORE_FADING:
		m_DisplayScoreState = operation;
		m_DisplayScoreTimer = timer;
		m_DisplayScoreFadeTimer = fadeTimer;
		break;
	case HUD_WEAPON_FADING:
		m_WeaponState = operation;
		m_WeaponTimer = timer;
		m_WeaponFadeTimer = fadeTimer;
		break;
	}
	if (alpha < 0.0f)
		alpha = 0.0f;
	if (alpha > 255.0f)
		alpha = 255.0f;
	return alpha;
}

void
CHud::Draw()
{
	uint16 i;
	gGSDevice.SetWrap(1, 1);
	DoHudFade();
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERNEAREST);
	RslRenderStateSet((RslRenderState)2, (void *)1);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	bool wideScreen = TheCamera.m_WideScreenOn;
	if (m_Wants_To_Draw_Hud == 1 && !wideScreen) {
		bool drawCrossHair = false;
		bool drawCrossHairPC = false;
		CPlayerPed *playerPed = PLAYERINFO.m_pPed;
		char sTemp[200];
		uint16 sPrint[200];
		char sIcon[20];
		uint16 sPrintIcon[20];
		if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_SNIPER ||
			TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
			TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
			TheCamera.Cams[TheCamera.ActiveCam].Mode == 45 || TheCamera.Cams[TheCamera.ActiveCam].Mode == 46)
			if (playerPed && !playerPed->GetWeapon()->IsTypeMelee())
				drawCrossHair = true;
		if (TheCamera.Cams[TheCamera.ActiveCam].Using3rdPersonMouseCam() &&
				(!CPad::GetPad(0)->GetLookBehindForPed() || TheCamera.m_bPlayerIsInGarage) ||
			TheCamera.Cams[TheCamera.ActiveCam].Mode == 41) {
			if (playerPed && playerPed->m_nPedState != PED_ENTER_CAR && playerPed->m_nPedState != PED_CARJACK) {
				eWeaponType type = playerPed->GetWeapon()->m_eWeaponType;
				//! GUESS: seven types, but only the first four are certain; the result is never used
				if (type == WEAPONTYPE_COLT45 || type == WEAPONTYPE_UZI || type == WEAPONTYPE_TEC9 ||
					type == WEAPONTYPE_PYTHON || type == WEAPONTYPE_SHOTGUN || type == WEAPONTYPE_SPAS12_SHOTGUN ||
					type == WEAPONTYPE_STUBBY_SHOTGUN)
					drawCrossHairPC = true;
			}
		}
		//! GUESS: the PS2 version disables the mouse sight. The two colours below still occupy stack slots.
		drawCrossHairPC = false;
		if (drawCrossHair || drawCrossHairPC) {
			RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
			RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
			SpriteBrightness = Min(30, SpriteBrightness + 1);
			float step = sinf((CTimer::GetTimeInMilliseconds() & 1023) * (6.28f / 1024.0f));
			float bright = 0.25f * step + 0.75f;
			float scale = bright * (1.0f / 30.0f);
			bright = scale * SpriteBrightness;
			int32 camMode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
			//! GUESS: the two mouse sight sizes and the weapon test are inferred from Vice City; no code survives.
			if (drawCrossHairPC && TheCamera.Cams[TheCamera.ActiveCam].Using3rdPersonMouseCam()) {
				float x = 480.0f * TheCamera.m_f3rdPersonCHairMultX;
				float y = 272.0f * TheCamera.m_f3rdPersonCHairMultY;
				eWeaponType type = playerPed->GetWeapon()->m_eWeaponType;
				if (type == WEAPONTYPE_M4 || type == WEAPONTYPE_RUGER || type == WEAPONTYPE_M60) {
					Sprites[HUD_SITEM16].Draw(CRect(x - 12.8f, y - 9.6f, x + 12.8f, y + 9.6f),
						CRGBA(255, 255, 255, 255), 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
				} else {
					Sprites[HUD_SITEM16].Draw(CRect(x - 8.533333f, y - 6.4f, x + 8.533333f, y + 6.4f),
						CRGBA(255, 255, 255, 255), 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
				}
			} else if (camMode == 34 || camMode == 42) {
				Sprites[HUD_SITEM16].Draw(CRect(WIDESCREEN ? 224.0f : 240.0f - 64.0f / 3.0f, 120.0f,
											  WIDESCREEN ? 256.0f : 240.0f + 64.0f / 3.0f, 152.0f),
					CRGBA(255, 255, 255, 255), 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
			} else if (camMode == 45) {
				if (playerPed->GetWeapon()->m_eWeaponType != 30) {
					Sprites[HUD_SITEM16].Draw(CRect(WIDESCREEN ? 224.0f : 240.0f - 64.0f / 3.0f, 120.0f,
												  WIDESCREEN ? 256.0f : 240.0f + 64.0f / 3.0f, 152.0f),
						CRGBA(255, 255, 255, 255), 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
				} else {
					RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
					RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
					RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
					RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpRocketSightTex));
					REPLAY(ReplayFixed();)
					CSprite::RenderOneXLUSprite(320.0f, 224.0f, 1.0f, 40.0f, 40.0f, 100.0f * bright, 200.0f * bright,
						100.0f * bright, 255, 1.0f, 255);
					RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
					RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
				}
			} else if (camMode == 41) {
				Sprites[HUD_SITEM16].Draw(
					CRect(WIDESCREEN ? 228.8f : 225.06667f, 124.8f, WIDESCREEN ? 251.2f : 254.93333f, 147.2f),
					CRGBA(255, 255, 255, 255), 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
			} else if (camMode == CCam::MODE_ROCKETLAUNCHER || camMode == 40) {
				RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
				RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
				RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpRocketSightTex));
				REPLAY(ReplayFixed();)
				CSprite::RenderOneXLUSprite(320.0f, 224.0f, 1.0f, WIDESCREEN ? 30.0f : 40.0f, 40.0f, 100.0f * bright,
					200.0f * bright, 100.0f * bright, 255, 1.0f, 255);
				RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
				RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
			} else {
				float x = 240.0f;
				float y = 136.0f;
				int32 sprite = HUD_SITESNIPER;
				float xOffset = WIDESCREEN ? 210.0f : 280.0f;
				float yOffset = 210.0f;
				if (FindPlayerPed()->GetWeapon()->m_eWeaponType == 29)
					sprite = HUD_SITELASER;
				if (FindPlayerPed()->GetWeapon()->m_eWeaponType == 36) {
					mFadeHudAlphaDown = 5;
					sprite = HUD_VIEWFINDER;
					xOffset = 238.0f;
					yOffset = WIDESCREEN ? 134.0f : 120.6f;
				} else {
					CSprite2d::mbAspectScalingEnabled = false;
					CSprite2d::SetScaleValues();
					CSprite2d::DrawRect(CRect(-1.0f, 0.0f, 30.0f, 272.0f), CRGBA(0, 0, 0, 255), true);
					CSprite2d::DrawRect(CRect(450.0f, 0.0f, 480.0f, 272.0f), CRGBA(0, 0, 0, 255), true);
					CSprite2d::mbAspectScalingEnabled = true;
					CSprite2d::SetScaleValues();
				}
				Sprites[sprite].Draw(CRect(x - xOffset, y - yOffset, x, y), CRGBA(255, 255, 255, 255), 0.01f, 0.01f,
					1.0f, 0.0f, 0.01f, 1.0f, 1.0f, 1.0f);
				Sprites[sprite].Draw(CRect(x, y - yOffset, x + xOffset, y), CRGBA(255, 255, 255, 255), 0.99f, 0.0f,
					0.01f, 0.01f, 0.99f, 1.0f, 0.01f, 1.0f);
				Sprites[sprite].Draw(CRect(x - xOffset, y, x, y + yOffset), CRGBA(255, 255, 255, 255), 0.01f, 0.99f,
					1.0f, 0.99f, 0.01f, 0.01f, 1.0f, 0.01f);
				Sprites[sprite].Draw(CRect(x, y, x + xOffset, y + yOffset), CRGBA(255, 255, 255, 255), 0.99f, 0.99f,
					0.01f, 0.99f, 0.99f, 0.01f, 0.01f, 0.01f);
				if (FindPlayerPed()->GetWeapon()->m_eWeaponType == 29) {
					float size = 3.0f;
					CVector dotPos(256.0f, 160.0f, 90.0f);
					FindPlayerPed()->GetWeapon()->LaserScopeDot(&dotPos, &size);
					RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
					RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
					RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
					RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
					RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpLaserDotTex));
					uint8 dim = 50.0f / (size - 1.99f);
					int32 maxIntens = 255 - dim;
					int32 minIntens = 245 - (int32)(dim * 1.5f);
					uint8 intens = CGeneral::GetRandomNumberInRange(minIntens, maxIntens);
					if (dotPos.x < 150.0f || dotPos.x > 350.0f) {
						dotPos = CVector(256.0f, 160.0f, 90.0f);
						size = 8.0f;
					}
					float height = size;
					dotPos = CVector(320.0f, 224.0f, 90.0f);
					if (WIDESCREEN)
						size *= 0.75f;
					REPLAY(ReplayFixed();)
					CSprite::RenderOneXLUSprite(
						dotPos.x, dotPos.y, dotPos.z, size, height, 255, 0, 0, intens, 1.0f, 255);
					RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
				}
			}
			RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
		} else
			SpriteBrightness = 0;

		// money
		REPLAY(HudPlace(1, -1);)
		float alpha;
		if (m_LastDisplayScore != PLAYERINFO.m_nVisibleMoney) {
			alpha = DrawFadeState(HUD_SCORE_FADING, 1);
			m_LastDisplayScore = PLAYERINFO.m_nVisibleMoney;
		} else
			alpha = DrawFadeState(HUD_SCORE_FADING, 0);
		if (m_DisplayScoreState != FADED_OUT && FrontEndMenuManager.unk_3462b0())
			DrawCash();

		// weapon
		int32 wantedLevel = PLAYERINFO.m_pPed->m_Wanted.m_nWantedLevel;
		int32 minWantedLevel = PLAYERINFO.m_pPed->m_Wanted.m_nMinWantedLevel;
		if (m_LastWeapon != playerPed->GetWeapon()->m_eWeaponType) {
			alpha = DrawFadeState(HUD_WEAPON_FADING, 1);
			m_LastWeapon = playerPed->GetWeapon()->m_eWeaponType;
		} else
			alpha = DrawFadeState(HUD_WEAPON_FADING, 0);
		if (alpha > m_HudAlpha)
			alpha = m_HudAlpha;
		if (m_WeaponState != FADED_OUT) {
			CWeapon *weapon = playerPed->GetWeapon();
			int32 totalAmmo = weapon->m_nAmmoTotal;
			int32 clipSize = CWeaponInfo::GetWeaponInfo(weapon->m_eWeaponType)->m_nAmountofAmmunition;
			int32 weaponType = playerPed->GetWeapon()->m_eWeaponType;
			CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo((eWeaponType)weaponType);
			float right = WIDESCREEN ? 468.6f : 470.0f;
			float width = WIDESCREEN ? 48.6f : 54.0f;
			CRect rect(right - width, 16.0f, right, 60.0f);
			if (FrontEndMenuManager.unk_3462b0()) {
				int32 modelId = weaponInfo->m_nModelId;
				if (modelId > 0 && weaponType != 13) {
					RslTexList *texList =
						CTexListStore::ms_pTexListPool->GetSlot(CModelInfo::GetModelInfo(modelId)->m_texlistSlot)
							->texList;
					if (texList) {
						RslTexture *icon =
							RslTexListFindHashNamedTexture(texList, CModelInfo::GetModelInfo(modelId)->m_nameKey);
						if (icon) {
							RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
							RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(icon));
							rect.left *= CSprite2d::ScaleX;
							rect.top *= CSprite2d::ScaleY;
							rect.right *= CSprite2d::ScaleX;
							rect.bottom *= CSprite2d::ScaleY;
							float halfWidth = (rect.right - rect.left) * 0.5f;
							float halfHeight = (rect.bottom - rect.top) * 0.5f;
							REPLAY(ReplayFixed();)
							CSprite::RenderOneXLUSprite(rect.left + halfWidth, rect.top + halfHeight, 1.0f, halfWidth,
								halfHeight, 255, 255, 255, 255, 1.0f, m_HudAlpha);
							RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
						}
					}
				} else if (FrontEndMenuManager.unk_3462b0()) {
					int32 sprite = HUD_GREN_REM;
					if (weaponType == 0)
						sprite = HUD_FIST;
					Sprites[sprite].Draw(rect, CRGBA(255, 255, 255, (uint8)alpha));
				}
			}
			CFont::SetBackgroundOff();
			CFont::SetScale(WIDESCREEN ? 0.18f : 0.2f, 0.44f);
			CFont::SetJustifyOff();
			CFont::SetCentreOn();
			CFont::SetCentreSize(640.0f);
			CFont::SetPropOn();
			CFont::SetDropShadowPosition(0);
			CFont::SetFontStyle(FONT_STANDARD);
			if (Min(9999, totalAmmo - playerPed->GetWeapon()->m_nAmmoInClip) != 9999)
				if (!CDarkel::FrenzyOnGoing())
					if (playerPed->GetWeapon()->m_eWeaponType != 0 && playerPed->GetWeapon()->m_eWeaponType != 34)
						if ((int32)CWeaponInfo::GetWeaponInfo(playerPed->GetWeapon()->m_eWeaponType)->m_nWeaponSlot >=
							2) {
							CFont::SetDropShadowPosition(1);
							CFont::SetDropColor(CRGBA(0, 0, 0, (uint8)alpha));
							CFont::SetColor(CRGBA(255, 255, 255, (uint8)alpha));
							if (FrontEndMenuManager.unk_3462b0()) {
								if (clipSize >= 2 && clipSize < 1000) {
									char sDash[1 PC_ONLY(
										+1)]; //! @bug one byte too short for the 0 that sprintf writes behind the dash
									char sAmmo[16];
									char sClip[16];
									sprintf(sDash, "-");
									if (playerPed->GetWeapon()->m_eWeaponType == 31) {
										sprintf(sAmmo, "%d",
											Min(9999, (totalAmmo - playerPed->GetWeapon()->m_nAmmoInClip) / 10));
										sprintf(sClip, "%d", Min(9999, playerPed->GetWeapon()->m_nAmmoInClip / 10));
									} else {
										sprintf(
											sAmmo, "%d", Min(9999, totalAmmo - playerPed->GetWeapon()->m_nAmmoInClip));
										sprintf(sClip, "%d", playerPed->GetWeapon()->m_nAmmoInClip);
									}
									float y = 42.0f;
									CFont::SetCentreOff();
									CFont::SetRightJustifyOn();
									AsciiToUnicode(sAmmo, sPrint);
									CFont::PrintString(WIDESCREEN ? 438.0f : 435.0f, y, sPrint);
									CFont::SetRightJustifyOff();
									AsciiToUnicode(sDash, sPrint);
									CFont::PrintString(WIDESCREEN ? 439.0f : 436.0f, y, sPrint);
									AsciiToUnicode(sClip, sPrint);
									CFont::PrintString(WIDESCREEN ? 441.0f : 439.0f, y, sPrint);
								} else {
									sprintf(sTemp, "%d", totalAmmo);
									AsciiToUnicode(sTemp, sPrint);
									CFont::PrintString(435.0f, 42.0f, sPrint);
								}
							}
							CFont::SetDropShadowPosition(0);
						}
		}

		// health and armour
		if (PLAYERINFO.m_nTimeLastHealthLoss != m_LastTimeEnergyLost) {
			DrawFadeState(HUD_ENERGY_FADING, 1);
			m_LastTimeEnergyLost = PLAYERINFO.m_nTimeLastHealthLoss;
		} else
			DrawFadeState(HUD_ENERGY_FADING, 0);
		if (m_EnergyLostState != FADED_OUT) {
			CFont::SetBackgroundOff();
			CFont::SetScale(0.5f, 0.9f);
			CFont::SetJustifyOff();
			CFont::SetCentreOff();
			CFont::SetRightJustifyWrap(0.0f);
			CFont::SetRightJustifyOn();
			CFont::SetPropOff();
			CFont::SetFontStyle(FONT_HEADING);
			CFont::SetDropShadowPosition(2);
			CFont::SetDropColor(CRGBA(0, 0, 0, 255));
			if (m_ItemToFlash != ITEM_HEALTH || CTimer::GetFrameCounter() & 8) {
				if ((int16)PLAYERINFO.m_pPed->m_fHealth >= 10 || CTimer::GetFrameCounter() & 8) {
					if (FrontEndMenuManager.unk_3462b0()) {
						DrawHealthBar((int16)PLAYERINFO.m_pPed->m_fHealth);
						unk_245950();
					}
				}
			}
			if (m_ItemToFlash != ITEM_ARMOUR || CTimer::GetFrameCounter() & 8) {
				CFont::SetScale(0.5f, 0.9f);
				if (PLAYERINFO.m_pPed->m_fArmour > 1.0f) {
					sIcon[0] = '[';
					sIcon[1] = '\0';
					AsciiToUnicode(sIcon, sPrintIcon);
					sprintf(sTemp, "%03d", (int16)PLAYERINFO.m_pPed->m_fArmour);
					AsciiToUnicode(sTemp, sPrint);
					if (FrontEndMenuManager.unk_3462b0()) {
						if (PLAYERINFO.m_nTimeLastArmourLoss == 0 ||
							CTimer::GetTimeInMilliseconds() > PLAYERINFO.m_nTimeLastArmourLoss + 2000 ||
							CTimer::GetFrameCounter() & 4)
							DrawArmourBar((int16)PLAYERINFO.m_pPed->m_fArmour);
					}
				}
			}
		}

		// wanted level
		if (m_LastWanted != wantedLevel) {
			DrawFadeState(HUD_WANTED_FADING, 1);
			m_LastWanted = wantedLevel;
		} else
			DrawFadeState(HUD_WANTED_FADING, 0);
		if (m_WantedState != FADED_OUT) {
			sIcon[0] = 22;
			sIcon[1] = '\0';
			float x = 441.0f;
			for (int32 i = 0; i < 6; i++) {
				if (FrontEndMenuManager.unk_3462b0()) {
					if (wantedLevel > i &&
						(CTimer::GetTimeInMilliseconds() >
								PLAYERINFO.m_pPed->m_Wanted.m_nLastWantedLevelChange + 2000 ||
							CTimer::GetFrameCounter() & 4))
						DrawTimeAndCashNumbers(sIcon, x, 63.0f, false);
					else if (minWantedLevel > i && CTimer::GetFrameCounter() & 4)
						DrawTimeAndCashNumbers(sIcon, x, 63.0f, true);
				}
				x -= WIDESCREEN ? 11.0f : 13.5f;
			}
		}

		// attention of the media
		static uint16 *prevChaseString; // 0x3D98E8
		static int32 nMediaLevelCounter = 0;
		if (CStats::ShowChaseStatOnScreen != 0) {
			if (CStats::HighestChaseValue * 0.7f < PLAYERINFO.m_fMediaAttention &&
				PLAYERINFO.m_fMediaAttention > 40.0f && !CTheScripts::IsPlayerOnAMission()) {
				if ((int32)PLAYERINFO.m_fMediaAttention != (int32)CStats::HighestChaseValue)
					sprintf(gString, "%s %d -%d-", UnicodeToAnsi(TheText.Get("CHSE")),
						(int32)PLAYERINFO.m_fMediaAttention, (int32)CStats::HighestChaseValue);
				else
					sprintf(gString, "%s %d", UnicodeToAnsi(TheText.Get("CHSE")), (int32)PLAYERINFO.m_fMediaAttention);
				AsciiToUnicode(gString, gUString);
				CFont::SetBackgroundOff();
				CFont::SetScale(0.5f, 0.9f);
				CFont::SetCentreOff();
				CFont::SetRightJustifyOn();
				CFont::SetRightJustifyWrap(0.0f);
				CFont::SetBackGroundOnlyTextOff();
				CFont::SetFontStyle(FONT_HEADING);
				CFont::SetPropOn();
				CFont::SetDropShadowPosition(2);
				CFont::SetDropColor(CRGBA(0, 0, 0, 255));
				if (CTimer::GetTimeInMilliseconds() & 0x200)
					CFont::SetColor(CRGBA(204, 0, 185, 180));
				else
					CFont::SetColor(CRGBA(178, 0, 162, 180));
				CFont::PrintString(461.0f, 105.46666f, gUString);
				uint16 *chaseString = TheText.Get(CStats::FindChaseString(PLAYERINFO.m_fMediaAttention));
				if (chaseString != prevChaseString) {
					prevChaseString = chaseString;
					nMediaLevelCounter = 100;
				}
				if (nMediaLevelCounter != 0) {
					nMediaLevelCounter--;
					UnicodeMakeUpperCase(gUString, chaseString);
					CFont::PrintString(461.0f, 128.79999f, gUString);
				}
			} else
				nMediaLevelCounter = 0;
		}

		// zone name
		REPLAY(HudPlace(1, 1);)
		if (m_pZoneName) {
			if (m_pZoneName != m_pLastZoneName) {
				switch (m_ZoneState) {
				case 0:
					m_ZoneState = 2;
					m_ZoneToPrint = m_pZoneName;
					m_ZoneNameTimer = 0;
					m_ZoneFadeTimer = 0;
					if (m_VehicleState == 1 || m_VehicleState == 2)
						m_VehicleState = 3;
					break;
				case 1:
					m_ZoneState = 4;
					m_ZoneNameTimer = 5;
					break;
				case 2:
					m_ZoneState = 4;
					m_ZoneNameTimer = 5;
					break;
				case 3:
					m_ZoneState = 4;
					m_ZoneNameTimer = 5;
					break;
				case 4:
					m_ZoneState = 4;
					m_ZoneNameTimer = 5;
					break;
				}
				m_pLastZoneName = m_pZoneName;
			}
			float zoneAlpha = 255.0f;
			if (m_ZoneState != 0) {
				switch (m_ZoneState) {
				case 2:
					m_ZoneFadeTimer += CTimer::GetTimeStepInMilliseconds();
					if (m_ZoneFadeTimer > 1000.0f) {
						m_ZoneFadeTimer = 1000;
						m_ZoneState = 1;
					}
					zoneAlpha = m_ZoneFadeTimer * 0.001f * 255.0f;
					break;
				case 3:
					m_ZoneFadeTimer -= CTimer::GetTimeStepInMilliseconds();
					if (m_ZoneFadeTimer < 0.0f) {
						m_ZoneFadeTimer = 0;
						m_ZoneState = 0;
					}
					zoneAlpha = m_ZoneFadeTimer * 0.001f * 255.0f;
					break;
				case 4:
					m_ZoneFadeTimer -= CTimer::GetTimeStepInMilliseconds();
					if (m_ZoneFadeTimer < 0.0f) {
						m_ZoneFadeTimer = 0;
						m_ZoneToPrint = m_pLastZoneName;
						m_ZoneState = 2;
					}
					zoneAlpha = m_ZoneFadeTimer * 0.001f * 255.0f;
					break;
				case 1:
					m_ZoneFadeTimer = 1000;
					if (m_ZoneNameTimer > 10000.0f) {
						m_ZoneFadeTimer = 1000;
						m_ZoneState = 3;
					}
					break;
				}
				if (!m_Message[0] && BigMessageInUse[1] == 0.0f && BigMessageInUse[6] == 0.0f &&
					BigMessageInUse[2] == 0.0f) {
					m_ZoneNameTimer += CTimer::GetTimeStepInMilliseconds();
					CFont::SetJustifyOff();
					CFont::SetPropOn();
					CFont::SetBackgroundOff();
					SetTextScale(0.88f, 0.88f);
					CFont::SetWrapx(640.0f);
					CFont::SetRightJustifyOn();
					CFont::SetRightJustifyWrap(0.0f);
					CFont::SetBackGroundOnlyTextOff();
					CFont::SetDropShadowPosition(2);
					CFont::SetDropColor(CRGBA(0, 0, 0, (uint8)zoneAlpha));
					CFont::SetFontStyle(FONT_BANK);
					CFont::SetColor(CRGBA(255, 255, 255, (uint8)zoneAlpha));
					if (!CTheScripts::bPlayerIsInTheStadium)
						CFont::PrintStringFromBottom(456.0f, 256.0f, m_ZoneToPrint);
				} else
					m_ZoneState = 3;
			}
		}

		// vehicle name
		if (m_pVehicleName == nil) {
			m_VehicleState = 0;
			m_VehicleNameTimer = 0;
			m_VehicleFadeTimer = 0;
			m_pLastVehicleName = nil;
		} else {
			float vehicleAlpha;
			if (m_pVehicleName != m_pLastVehicleName) {
				switch (m_VehicleState) {
				case 0:
					m_VehicleState = 2;
					m_pVehicleNameToPrint = m_pVehicleName;
					m_VehicleNameTimer = 0;
					m_VehicleFadeTimer = 0;
					if (m_ZoneState == 1 || m_ZoneState == 2)
						m_ZoneState = 3;
					break;
				case 1:
				case 2:
				case 3:
				case 4:
					m_VehicleNameTimer = 0;
					m_VehicleState = 4;
					break;
				}
				m_pLastVehicleName = m_pVehicleName;
			}
			if (m_VehicleState != 0) {
				switch (m_VehicleState) {
				case 2:
					m_VehicleFadeTimer += CTimer::GetTimeStepInMilliseconds();
					if (m_VehicleFadeTimer > 1000.0f) {
						m_VehicleFadeTimer = 1000;
						m_VehicleState = 1;
					}
					vehicleAlpha = m_VehicleFadeTimer * 0.001f * 255.0f;
					break;
				case 3:
					m_VehicleFadeTimer -= CTimer::GetTimeStepInMilliseconds();
					if (m_VehicleFadeTimer < 0) {
						m_VehicleFadeTimer = 0;
						m_VehicleState = 0;
					}
					vehicleAlpha = m_VehicleFadeTimer * 0.001f * 255.0f;
					break;
				case 4:
					m_VehicleFadeTimer -= CTimer::GetTimeStepInMilliseconds();
					if (m_VehicleFadeTimer < 0) {
						m_VehicleFadeTimer = 0;
						m_pVehicleNameToPrint = m_pLastVehicleName;
						m_VehicleNameTimer = 0;
						m_VehicleState = 2;
					}
					vehicleAlpha = m_VehicleFadeTimer * 0.001f * 255.0f;
					break;
				case 1:
					if (m_VehicleNameTimer > 10000.0f) {
						m_VehicleState = 3;
						m_VehicleFadeTimer = 1000;
					}
					vehicleAlpha = 255.0f;
					break;
				}
				if (!m_Message[0]) {
					m_VehicleNameTimer += CTimer::GetTimeStepInMilliseconds();
					CFont::SetJustifyOff();
					CFont::SetPropOn();
					CFont::SetBackgroundOff();
					SetTextScale(0.88f, 0.88f);
					CFont::SetWrapx(640.0f);
					CFont::SetSlantRefPoint(456.0f, 236.4f);
					CFont::SetSlant(0.0f);
					CFont::SetRightJustifyOn();
					CFont::SetRightJustifyWrap(0.0f);
					CFont::SetBackGroundOnlyTextOff();
					CFont::SetFontStyle(FONT_BANK);
					CFont::SetDropShadowPosition(2);
					CFont::SetColor(CRGBA(255, 255, 255, 255));
					CFont::SetDropColor(CRGBA(0, 0, 0, (uint8)vehicleAlpha));
					CFont::PrintStringFromBottom(456.0f, 236.4f, m_pVehicleNameToPrint);
					CFont::SetSlant(0.0f);
				}
			}
		}

		// clock
		REPLAY(HudPlace(1, -1);)
		if (m_ClockState == 1 && FrontEndMenuManager.unk_3462b0())
			DrawTime();

		// clock and counters of the mission
		uint8 line = 0;
		uint8 numBigCounters = 0;
		COnscreenCounterEntry *counter;
		int32 y;
		for (i = 0, y = numBigCounters * 32 + 76; i < NUMONSCREENCOUNTERS; i++) {
			counter = &CUserDisplay::OnscnTimer.m_sCounters[i];
			if (counter->m_bCounterProcessed == true) {
				if (!CounterOnLastFrame[i])
					CounterFlashTimer[i] = 1;
				CounterOnLastFrame[i] = true;
				if (CounterFlashTimer[i] != 0) {
					if (++CounterFlashTimer[i] > 50)
						CounterFlashTimer[i] = 0;
				}
				if (CTimer::GetFrameCounter() & 4 || CounterFlashTimer[i] == 0) {
					if (counter->m_aCounterText2[0]) {
						uint16 *text = TheText.Get(counter->m_aCounterText2);
						UseTimerCounterFontSettings();
						CFont::SetPropOn();
						CFont::SetColor(CRGBA(255, 255, 255, m_HudAlpha));
						SetTextScale(0.71f * 1.5f, 0.71f * 1.5f);
						CFont::PrintString(456.0f, y, text);
					}
				}
			}
		}
		if (!CUserDisplay::OnscnTimer.m_sClocks[0].m_bClockProcessed || CUserDisplay::OnscnTimer.m_sClocks[0].m_bHidden)
			TimerOnLastFrame = false;
		for (i = 0; i < NUMONSCREENCOUNTERS; i++)
			if (!CUserDisplay::OnscnTimer.m_sCounters[i].m_bCounterProcessed)
				CounterOnLastFrame[i] = false;
		COnscreenTimer &timer = CUserDisplay::OnscnTimer;
		if (timer.m_bProcessed == 1) {
			if (timer.m_sClocks[0].m_bClockProcessed == true) {
				if (!timer.m_sClocks[0].m_bHidden) {
					if (!TimerOnLastFrame)
						TimerFlashTimer = 1;
					TimerOnLastFrame = true;
					if (CTimer::GetFrameCounter() & 4 || TimerFlashTimer == 0) {
						AsciiToUnicode(timer.m_sClocks[0].m_aClockBuffer, sPrint);
						UseTimerCounterFontSettings();
						CFont::SetPropOff();
						CFont::SetColor(CRGBA(timer.m_sClocks[0].m_colour.r, timer.m_sClocks[0].m_colour.g,
							timer.m_sClocks[0].m_colour.b, m_HudAlpha));
						float textY = line * 20 + 100;
						CFont::PrintString(456.0f, textY, sPrint);
						if (timer.m_sClocks[0].m_aClockText[0]) {
							uint16 *text = TheText.Get(timer.m_sClocks[0].m_aClockText);
							float width = CFont::GetStringWidth(sPrint) + 4.0f;
							CFont::SetPropOn();
							CFont::SetColor(CRGBA(timer.m_sClocks[0].m_colour.r, timer.m_sClocks[0].m_colour.g,
								timer.m_sClocks[0].m_colour.b, m_HudAlpha));
							CFont::PrintString(456.0f - width, textY, text);
						}
					}
					if (TimerFlashTimer != 0) {
						if (++TimerFlashTimer > 50)
							TimerFlashTimer = 0;
					}
				}
				if (timer.m_sClocks[0].m_bClockProcessed == true)
					line++;
			}
			int32 base = 83;
			for (i = 0; i < NUMONSCREENCOUNTERS; i++) {
				counter = &CUserDisplay::OnscnTimer.m_sCounters[i];
				if (counter->m_bCounterProcessed == true) {
					if (CTimer::GetFrameCounter() & 4 || CounterFlashTimer[i] == 0 || counter->m_aCounterText2[0]) {
						float width;
						if (counter->m_nType == COUNTER_DISPLAY_NUMBER) {
							AsciiToUnicode(counter->m_aCounterBuffer, sPrint);
							UseTimerCounterFontSettings();
							CFont::SetPropOff();
							CFont::SetColor(
								CRGBA(counter->m_colour.r, counter->m_colour.g, counter->m_colour.b, m_HudAlpha));
							width = CFont::GetStringWidth(sPrint) + 4.0f;
							CFont::PrintString(456.0f, numBigCounters * 32 + base + line * 20 + 17, sPrint);
						} else {
							width = 50.0f;
							int16 value = atoi(counter->m_aCounterBuffer);
							float top = numBigCounters * 32 + base + line * 20 + 17;
							top += 3.0f;
							float bottom = top + 8.0f;
							CSprite2d::DrawRect(
								CRect(409.0f, top - 1.0f, 457.0f, bottom + 1.0f), CRGBA(0, 0, 0, m_HudAlpha), true);
							CSprite2d::DrawRect(CRect(410.0f, top, 456.0f, bottom),
								CRGBA(counter->m_colour2.r, counter->m_colour2.g, counter->m_colour2.b, m_HudAlpha),
								true);
							CSprite2d::DrawRect(CRect(410.0f, top, value * (46.0f * 0.01f) + 410.0f, bottom),
								CRGBA(counter->m_colour.r, counter->m_colour.g, counter->m_colour.b, m_HudAlpha), true);
						}
						if (counter->m_aCounterText[0]) {
							uint16 *text = TheText.Get(counter->m_aCounterText);
							UnicodeStrcpy(sPrintIcon, text);
							UseTimerCounterFontSettings();
							CFont::SetPropOn();
							CFont::SetColor(
								CRGBA(counter->m_colour.r, counter->m_colour.g, counter->m_colour.b, m_HudAlpha));
							CFont::PrintString(456.0f - width, line * 20 + numBigCounters * 32 + 100, sPrintIcon);
						}
					}
					line++;
				}
			}
		}

		// radar
		REPLAY(HudPlace(-1, 1);)
		if (FrontEndMenuManager.unk_3462c0() != 2 && !bScriptDontDisplayRadar) {
			if (m_ItemToFlash != ITEM_RADAR || CTimer::GetFrameCounter() & 8) {
				RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
				uint8 saved = CMenuManager::m_PrefsFogLightEffects;
				CMenuManager::unk_3d8b8e = saved;
				CSprite2d::SetScaleValues();
				REPLAY(cVertex2D::finePos = gReplaying;) // what turns would go from pixel to pixel
				CRadar::DrawMap();
				if (FrontEndMenuManager.unk_3462c0() != 1) {
					Sprites[HUD_RADARDISC].Draw(
						CRect(GetRadarPosX() - 4.0f, GetRadarPosY() - 4.0f, GetRadarPosX() + GetRadarSizeX() + 4.0f,
							GetRadarPosY() + GetRadarSizeY() + 4.0f),
						CRGBA(255, 255, 255, 255), CRGBA(255, 255, 255, 255), CRGBA(255, 255, 255, 255),
						CRGBA(255, 255, 255, 255));
				}
				CMenuManager::m_PrefsFogLightEffects = saved;
				CSprite2d::SetScaleValues();
				CRadar::DrawBlips();
				REPLAY(cVertex2D::finePos = false;)
			}
			CRadar::unk_3d9c78 = 0;
		}
	}

	REPLAY(HudPlace(0, 0);)
	if (m_Wants_To_Draw_3dMarkers == 1 && !TheCamera.m_WideScreenOn) {
		REPLAY(HudLayout(false);) CRadar::Draw3dMarkers();
		REPLAY(HudLayout(true);)
	} // at points of the world

	if (!CTimer::m_UserPause) {
		for (i = 0; i < 48; i++) {
			if (CTheScripts::IntroTextLines[i].m_Text[0] && CTheScripts::IntroTextLines[i].m_bTextBeforeFade) {
				CFont::SetScale(
					CTheScripts::IntroTextLines[i].m_fScaleX, CTheScripts::IntroTextLines[i].m_fScaleY * 0.5f);
				CFont::SetColor(CTheScripts::IntroTextLines[i].m_sColor);
				if (CTheScripts::IntroTextLines[i].m_bJustify)
					CFont::SetJustifyOn();
				else
					CFont::SetJustifyOff();
				if (CTheScripts::IntroTextLines[i].m_bRightJustify)
					CFont::SetRightJustifyOn();
				else
					CFont::SetRightJustifyOff();
				if (CTheScripts::IntroTextLines[i].m_bCentered)
					CFont::SetCentreOn();
				else
					CFont::SetCentreOff();
				CFont::SetWrapx(CTheScripts::IntroTextLines[i].m_fWrapX);
				CFont::SetCentreSize(CTheScripts::IntroTextLines[i].m_fCenterSize);
				if (CTheScripts::IntroTextLines[i].m_bBackground)
					CFont::SetBackgroundOn();
				else
					CFont::SetBackgroundOff();
				CFont::SetBackgroundColor(CTheScripts::IntroTextLines[i].m_sBackgroundColor);
				if (CTheScripts::IntroTextLines[i].m_bBackgroundOnly)
					CFont::SetBackGroundOnlyTextOn();
				else
					CFont::SetBackGroundOnlyTextOff();
				if (CTheScripts::IntroTextLines[i].m_bTextProportional)
					CFont::SetPropOn();
				else
					CFont::SetPropOff();
				CFont::SetFontStyle(CTheScripts::IntroTextLines[i].m_nFont);
				CFont::PrintString(480.0f - (640.0f - CTheScripts::IntroTextLines[i].m_fAtX),
					272.0f - (448.0f - CTheScripts::IntroTextLines[i].m_fAtY), CTheScripts::IntroTextLines[i].m_Text);
			}
		}
		for (i = 0; i < 16; i++) {
			if (CTheScripts::IntroRectangles[i].m_bIsUsed && CTheScripts::IntroRectangles[i].m_bBeforeFade) {
				int32 texture = CTheScripts::IntroRectangles[i].m_nTextureId;
				if (texture < 0) {
					CRect rect(CTheScripts::IntroRectangles[i].m_sRect.left,
						CTheScripts::IntroRectangles[i].m_sRect.bottom, CTheScripts::IntroRectangles[i].m_sRect.right,
						CTheScripts::IntroRectangles[i].m_sRect.top);
					CSprite2d::DrawRect(rect, CTheScripts::IntroRectangles[i].m_sColor, true);
				} else {
					CSprite2d *sprite = &CTheScripts::ScriptSprites[texture];
					CRect rect(CTheScripts::IntroRectangles[i].m_sRect.left,
						CTheScripts::IntroRectangles[i].m_sRect.bottom, CTheScripts::IntroRectangles[i].m_sRect.right,
						CTheScripts::IntroRectangles[i].m_sRect.top);
					sprite->Draw(rect, CTheScripts::IntroRectangles[i].m_sColor);
				}
			}
		}

		// subtitles
		REPLAY(HudPlace(0, 1);)
		if (m_Message[0] && !m_BigMessage[2][0] && !m_MessageAfterFade) {
			if (m_VehicleState != 0)
				m_VehicleState = 3;
			if (m_ZoneState != 0)
				m_ZoneState = 3;
			CFont::SetJustifyOff();
			CFont::SetBackgroundOff();
			CFont::SetBackgroundColor(CRGBA(0, 0, 0, 128));
			CFont::SetCentreOn();
			CFont::SetPropOn();
			CFont::SetDropShadowPosition(0);
			CFont::SetFontStyle(FONT_STANDARD);
			CFont::SetColor(CRGBA(225, 225, 225, 255));
			static uint8 onceItWasWidescreen = false;
			if (TheCamera.m_WideScreenOn) {
				onceItWasWidescreen = true;
				if (CMenuManager::m_PrefsShowSubtitles || !CCutsceneMgr::IsRunning()) {
					CFont::SetCentreSize(420.0f);
					SetTextScale(0.71f, 0.71f);
					CFont::SetDropColor(CRGBA(0, 0, 0, 255));
					CFont::PrintString(240.0f, 217.0f, m_Message);
				}
			} else {
				if (onceItWasWidescreen)
					m_Message[0] = 0;
				onceItWasWidescreen = false;
				CFont::SetColor(CRGBA(225, 225, 225, 255));
				CFont::DrawFonts();
				CFont::SetDropColor(CRGBA(0, 0, 0, 255));
				SetTextScale(0.71f, 0.71f);
				if (FrontEndMenuManager.unk_3462c0() != 2 && !bScriptDontDisplayRadar && m_Wants_To_Draw_Hud == 1) {
					CFont::SetCentreSize(467.0f - (GetRadarPosX() + 5.0f + GetRadarSizeX()));
					CFont::PrintString((467.0f - (GetRadarPosX() + 5.0f + GetRadarSizeX())) * 0.5f +
							(GetRadarPosX() + 5.0f + GetRadarSizeX()),
						221.0f, m_Message);
				} else {
					CFont::SetCentreSize(454.0f);
					CFont::PrintString(240.0f, 221.0f, m_Message);
				}
				CRadar::unk_3d9c78 = 1;
			}
			CFont::SetDropShadowPosition(0);
		}

		// help text
		REPLAY(HudPlace(-1, -1);)
		if (m_HelpMessage[0]) {
			if (!CMessages::WideStringCompare(m_HelpMessage, m_LastHelpMessage, HELP_MSG_LENGTH)) {
				switch (m_HelpMessageState) {
				case 0:
					m_HelpMessageTimer = 0;
					m_HelpMessageFadeTimer = 0;
					m_HelpMessageState = 2;
					CMessages::WideStringCopy(m_HelpMessageToPrint, m_HelpMessage, HELP_MSG_LENGTH);
					m_HelpMessageDisplayTime = CMessages::GetWideStringLength(m_HelpMessage) * 0.05f + 3.0f;
					if (TheCamera.m_ScreenReductionPercentage == 0.0f)
						DMAudio.PlayFrontEndSound(SOUND_HUD, 0);
					break;
				case 1:
					m_HelpMessageState = 4;
					m_HelpMessageTimer = 5;
					break;
				case 2:
					m_HelpMessageState = 4;
					m_HelpMessageTimer = 5;
					break;
				case 3:
					m_HelpMessageState = 4;
					m_HelpMessageTimer = 5;
					break;
				case 4:
					m_HelpMessageState = 4;
					m_HelpMessageTimer = 5;
					break;
				}
				CMessages::WideStringCopy(m_LastHelpMessage, m_HelpMessage, HELP_MSG_LENGTH);
			}
			float helpAlpha = 225.0f;
			if (m_HelpMessageState != 0) {
				switch (m_HelpMessageState) {
				case 2:
					if (TheCamera.m_WideScreenOn && !mAlwaysAllowHelpText)
						break;
					m_HelpMessageFadeTimer += 2 * CTimer::GetTimeStepInMilliseconds();
					if (m_HelpMessageFadeTimer > 0.0f) {
						m_HelpMessageState = 1;
						m_HelpMessageFadeTimer = 0;
					}
					helpAlpha = m_HelpMessageFadeTimer * 0.001f * 225.0f;
					break;
				case 3:
					m_HelpMessageFadeTimer -= 2 * CTimer::GetTimeStepInMilliseconds();
					if (m_HelpMessageFadeTimer < 0.0f || TheCamera.m_WideScreenOn && !mAlwaysAllowHelpText) {
						m_HelpMessageFadeTimer = 0;
						m_HelpMessageState = 0;
						mAlwaysAllowHelpText = false;
					}
					helpAlpha = m_HelpMessageFadeTimer * 0.001f * 225.0f;
					break;
				case 4:
					m_HelpMessageFadeTimer -= 2 * CTimer::GetTimeStepInMilliseconds();
					if (m_HelpMessageFadeTimer < 0.0f) {
						m_HelpMessageState = 2;
						m_HelpMessageFadeTimer = 0;
						CMessages::WideStringCopy(m_HelpMessageToPrint, m_LastHelpMessage, HELP_MSG_LENGTH);
					}
					helpAlpha = m_HelpMessageFadeTimer * 0.001f * 225.0f;
					break;
				case 1:
					m_HelpMessageFadeTimer = 600;
					if (!m_HelpMessageDisplayForever) {
						if (m_HelpMessageTimer > m_HelpMessageDisplayTime * 1000.0f ||
							m_HelpMessageQuick && m_HelpMessageTimer > 1500.0f) {
							m_HelpMessageFadeTimer = 600;
							m_HelpMessageState = 3;
						}
					}
					break;
				}
				if (!TheCamera.m_WideScreenOn || mAlwaysAllowHelpText) {
					m_HelpMessageTimer += CTimer::GetTimeStepInMilliseconds();
					CFont::SetAlphaFade(helpAlpha);
					CFont::SetCentreOff();
					CFont::SetPropOn();
					SetTextScale(0.71f, 0.71f);
					CFont::DrawFonts();
					CFont::SetColor(CRGBA(255, 255, 255, 255));
					CFont::SetJustifyOff();
					CFont::SetWrapx(WIDESCREEN ? 218.0f : 240.0f);
					CFont::SetFontStyle(FONT_STANDARD);
					CFont::SetBackgroundOn();
					CFont::SetBackGroundOnlyTextOff();
					CFont::SetDropShadowPosition(0);
					CFont::SetBackgroundColor(CRGBA(0, 0, 0, (uint8)(helpAlpha * 0.9f)));
					CFont::SetColor(CRGBA(255, 255, 255, 255));
					CFont::PrintString(24.0f, (150.0f - PagerXOffset) * 0.6f + 16.0f, m_HelpMessageToPrint);
					CFont::SetAlphaFade(255.0f);
					CFont::SetWrapx(480.0f);
				}
			}
		} else
			m_HelpMessageState = 0;

		// mission passed or failed
		REPLAY(HudPlace(0, 0);)
		if (m_BigMessage[0][0]) {
			if (BigMessageInUse[0] == 0.0f) {
				BigMessageX[0] = -60.0f;
				BigMessageInUse[0] = 1.0f;
				BigMessageAlpha[0] = 0.0f;
			} else {
				CFont::SetJustifyOff();
				CFont::SetBackgroundOff();
				CFont::SetBackGroundOnlyTextOff();
				if (CMenuManager::m_PrefsLanguage == 2)
					CFont::SetScale(WIDESCREEN ? 0.9f * 0.75f : 0.9f, 1.8f * 0.9f);
				else
					CFont::SetScale(WIDESCREEN ? 0.75f : 1.0f, 1.8f);
				CFont::SetPropOn();
				CFont::SetCentreOn();
				CFont::SetCentreSize(590.0f);
				uint8 bigAlpha = BigMessageAlpha[0];
				if (m_HudAlpha < bigAlpha)
					bigAlpha = m_HudAlpha;
				CFont::SetFontStyle(FONT_HEADING);
				if (BigMessageX[0] < 460.0f) {
					BigMessageX[0] += CTimer::GetTimeStepInMilliseconds() * 0.3f;
					BigMessageAlpha[0] += CTimer::GetTimeStepInMilliseconds() * 0.4f;
					if (BigMessageAlpha[0] > 255.0f)
						BigMessageAlpha[0] = 255.0f;
				} else {
					BigMessageInUse[0] += CTimer::GetTimeStep();
					if (BigMessageInUse[0] >= 120.0f) {
						BigMessageInUse[0] = 120.0f;
						BigMessageAlpha[0] -= CTimer::GetTimeStepInMilliseconds() * 0.4f;
					}
					if (BigMessageAlpha[0] <= 0.0f) {
						BigMessageAlpha[0] = 0.0f;
						m_BigMessage[0][0] = 0;
					}
				}
				CFont::DrawFonts();
				CFont::SetDropShadowPosition(2);
				bigAlpha = BigMessageAlpha[0];
				if (m_HudAlpha < bigAlpha)
					bigAlpha = m_HudAlpha;
				CFont::SetDropColor(CRGBA(0, 0, 0, bigAlpha));
				char failed[256], over[256], rampageFailed[256];
				strcpy(failed, UnicodeToAnsi(TheText.Get("M_FAIL")));
				strcpy(over, UnicodeToAnsi(TheText.Get("M_OVER")));
				strcpy(rampageFailed, UnicodeToAnsi(TheText.Get("RAMP_F")));
				if (strcasecmp(failed, UnicodeToAnsi(m_BigMessage[0])) == 0 ||
					strcasecmp(over, UnicodeToAnsi(m_BigMessage[0])) == 0 ||
					strcasecmp(rampageFailed, UnicodeToAnsi(m_BigMessage[0])) == 0)
					CFont::SetColor(CRGBA(174, 0, 0, bigAlpha));
				else
					CFont::SetColor(CRGBA(255, 227, 79, bigAlpha));
				CFont::PrintString(240.0f, 120.0f, m_BigMessage[0]);
			}
		} else
			BigMessageInUse[0] = 0.0f;

		if (m_BigMessage[7][0]) {
			CFont::SetBackgroundOff();
			SetTextScale(0.71f, 0.71f);
			CFont::SetPropOn();
			CFont::SetRightJustifyOff();
			CFont::SetCentreOn();
			CFont::SetCentreSize(370.0f);
			CFont::SetWrapx(640.0f);
			CFont::SetFontStyle(FONT_STANDARD);
			CFont::SetDropShadowPosition(0);
			uint8 bigAlpha = m_HudAlpha;
			CFont::SetDropColor(CRGBA(0, 0, 0, bigAlpha));
			CFont::SetColor(CRGBA(174, 0, 0, bigAlpha));
			CFont::PrintString(240.0f, 160.0f, m_BigMessage[7]);
		}

		// wasted and busted
		if (m_BigMessage[2][0]) {
			ClearBigMessagesExcept(2, 0);
			if (BigMessageInUse[2] == 0.0f) {
				BigMessageInUse[2] = 1.0f;
				BigMessageAlpha[2] = 0.0f;
				if (m_VehicleState != 0)
					m_VehicleState = 0;
				if (m_ZoneState != 0)
					m_ZoneState = 0;
			} else {
				BigMessageAlpha[2] += CTimer::GetTimeStepInMilliseconds() * 0.4f;
				if (BigMessageAlpha[2] > 255.0f)
					BigMessageAlpha[2] = 255.0f;
				CFont::SetBackgroundOff();
				if (CMenuManager::m_PrefsLanguage == 2)
					CFont::SetScale(WIDESCREEN ? 1.2f * 0.75f * 0.9f : 1.2f * 0.9f, 2.4f * 0.9f * 0.9f);
				else
					CFont::SetScale(WIDESCREEN ? 1.2f * 0.75f : 1.2f, 2.4f * 0.9f);
				CFont::SetPropOn();
				CFont::SetRightJustifyOff();
				CFont::SetCentreOn();
				CFont::SetFontStyle(FONT_HEADING);
				CFont::SetDropShadowPosition(2);
				uint8 bigAlpha = BigMessageAlpha[2];
				if (m_HudAlpha < bigAlpha)
					bigAlpha = m_HudAlpha;
				CFont::SetDropColor(CRGBA(0, 0, 0, (uint8)BigMessageAlpha[2]));
				if (FindPlayerPed()->GetPlayerInfoForThisPlayerPed()->IsRestartingAfterArrest())
					CFont::SetColor(CRGBA(77, 155, 210, bigAlpha));
				else
					CFont::SetColor(CRGBA(174, 0, 0, bigAlpha));
				CFont::PrintString(240.0f, m_BigMessage[0][0] ? 90.0f : 120.0f, m_BigMessage[2]);
			}
		} else
			BigMessageInUse[2] = 0.0f;

		// mission title
		REPLAY(HudPlace(1, 1);)
		if (m_BigMessage[6][0] && !m_BigMessage[1][0]) {
			if (BigMessageInUse[6] == 0.0f) {
				BigMessageX[6] = -60.0f;
				BigMessageInUse[6] = 1.0f;
				m_ZoneState = 0;
				m_ZoneFadeTimer = 0;
			} else {
				CFont::SetJustifyOff();
				CFont::SetBackgroundOff();
				CFont::SetPropOn();
				CFont::SetRightJustifyWrap(0.0f);
				CFont::SetRightJustifyOn();
				CFont::SetFontStyle(FONT_BANK);
				CFont::SetWrapx(480.0f);
				if (CMenuManager::m_PrefsLanguage == 0)
					SetTextScale(0.88f, 0.88f);
				else
					SetTextScale(0.88f, 0.88f);
				if (BigMessageX[6] < 620.0f) {
					BigMessageX[6] += CTimer::GetTimeStepInMilliseconds() * 0.3f;
					BigMessageAlpha[6] += CTimer::GetTimeStepInMilliseconds();
					if (BigMessageAlpha[6] > 255.0f)
						BigMessageAlpha[6] = 255.0f;
				} else {
					BigMessageInUse[6] += CTimer::GetTimeStep();
					if (BigMessageInUse[6] >= 120.0f) {
						BigMessageInUse[6] = 120.0f;
						BigMessageAlpha[6] -= CTimer::GetTimeStepInMilliseconds();
					}
					if (BigMessageAlpha[6] <= 0.0f) {
						BigMessageAlpha[6] = 0.0f;
						m_BigMessage[6][0] = 0;
						BigMessageInUse[6] = 0.0f;
					}
				}
				CFont::SetColor(CRGBA(40, 40, 40, 255));
				CFont::SetDropShadowPosition(2);
				CFont::SetDropColor(CRGBA(0, 0, 0, 255));
				CFont::SetColor(CRGBA(220, 172, 2, 255));
				CFont::PrintStringFromBottom(456.0f, 256.0f, m_BigMessage[6]);
			}
		} else
			BigMessageInUse[6] = 0.0f;
	}
	REPLAY(HudPlace(0, 0);)
	gGSDevice.SetWrap(0, 0);
	unk_2437c8(100);
}

void
CHud::unk_2437c8(int32)
{
	uint8 unused[16]; //! GUESS: unused, inferred from the size of the frame
}

void
CHud::ClearSmallMessages()
{
	int32 i;
	m_ZoneNameTimer = 0;
	m_pZoneName = nil;
	m_pLastZoneName = nil;
	m_ZoneState = 0;
	for (i = 0; i < HELP_MSG_LENGTH; i++) {
		m_HelpMessage[i] = 0;
		m_LastHelpMessage[i] = 0;
		m_HelpMessageToPrint[i] = 0;
	}
	m_HelpMessageTimer = 0;
	m_HelpMessageDisplayTime = 1.0f;
	m_HelpMessageFadeTimer = 0;
	m_HelpMessageState = 0;
	m_HelpMessageQuick = false;
	m_HelpMessageDisplayForever = false;
	m_pVehicleName = nil;
	m_pLastVehicleName = nil;
	m_pVehicleNameToPrint = nil;
	m_VehicleNameTimer = 0;
	m_VehicleFadeTimer = 0;
	m_VehicleState = 0;
	for (i = 0; i < SUBTITLES_LENGTH; i++)
		m_Message[i] = 0;
}

void
CHud::ClearBigMessagesExcept(int16 keep1, int16 keep2)
{
	for (int32 i = 0; i < NUMBIGMESSAGES; i++) {
		if (i != keep1 && i != keep2)
			for (int32 j = 0; j < BIG_MESSAGE_LENGTH; j++)
				m_BigMessage[i][j] = 0;
	}
}

void
CHud::DrawAfterFade()
{
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERNEAREST);
	RslRenderStateSet((RslRenderState)2, (void *)1);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	if (CTimer::m_UserPause)
		return;

	REPLAY(HudPlace(0, 1);)
	if (m_Message[0] && !m_BigMessage[2][0] && m_MessageAfterFade == 1) {
		if (m_VehicleState != 0)
			m_VehicleState = 3;
		if (m_ZoneState != 0)
			m_ZoneState = 3;
		CFont::SetJustifyOff();
		CFont::SetBackgroundOff();
		CFont::SetBackgroundColor(CRGBA(0, 0, 0, 128));
		CFont::SetCentreOn();
		CFont::SetPropOn();
		CFont::SetDropShadowPosition(0);
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::SetColor(CRGBA(225, 225, 225, 255));
		static uint8 onceItWasWidescreen = false;
		if (TheCamera.m_WideScreenOn) {
			onceItWasWidescreen = true;
			if (CMenuManager::m_PrefsShowSubtitles || !CCutsceneMgr::IsRunning()) {
				CFont::SetCentreSize(420.0f);
				SetTextScale(0.71f, 0.71f);
				CFont::SetDropColor(CRGBA(0, 0, 0, 255));
				CFont::PrintString(240.0f, 217.0f, m_Message);
			}
		} else {
			if (onceItWasWidescreen)
				m_Message[0] = 0;
			onceItWasWidescreen = false;
			CFont::SetColor(CRGBA(225, 225, 225, 255));
			CFont::DrawFonts();
			CFont::SetDropColor(CRGBA(0, 0, 0, 255));
			SetTextScale(0.71f, 0.71f);
			if (FrontEndMenuManager.unk_3462c0() != 2 && !bScriptDontDisplayRadar) {
				CFont::SetCentreSize(467.0f - (GetRadarPosX() + 5.0f + GetRadarSizeX()));
				CFont::PrintString((467.0f - (GetRadarPosX() + 5.0f + GetRadarSizeX())) * 0.5f +
						(GetRadarPosX() + 5.0f + GetRadarSizeX()),
					221.0f, m_Message);
			} else {
				CFont::SetCentreSize(454.0f);
				CFont::PrintString(240.0f, 221.0f, m_Message);
			}
			CRadar::unk_3d9c78 = 1;
		}
		CFont::SetDropShadowPosition(0);
	}

	uint16 i;
	for (i = 0; i < 48; i++) {
		if (CTheScripts::IntroTextLines[i].m_Text[0] && !CTheScripts::IntroTextLines[i].m_bTextBeforeFade) {
			CFont::SetScale(CTheScripts::IntroTextLines[i].m_fScaleX, CTheScripts::IntroTextLines[i].m_fScaleY * 0.5f);
			CFont::SetColor(CTheScripts::IntroTextLines[i].m_sColor);
			if (CTheScripts::IntroTextLines[i].m_bJustify)
				CFont::SetJustifyOn();
			else
				CFont::SetJustifyOff();
			if (CTheScripts::IntroTextLines[i].m_bRightJustify)
				CFont::SetRightJustifyOn();
			else
				CFont::SetRightJustifyOff();
			if (CTheScripts::IntroTextLines[i].m_bCentered)
				CFont::SetCentreOn();
			else
				CFont::SetCentreOff();
			CFont::SetWrapx(CTheScripts::IntroTextLines[i].m_fWrapX);
			CFont::SetCentreSize(CTheScripts::IntroTextLines[i].m_fCenterSize);
			if (CTheScripts::IntroTextLines[i].m_bBackground)
				CFont::SetBackgroundOn();
			else
				CFont::SetBackgroundOff();
			CFont::SetBackgroundColor(CTheScripts::IntroTextLines[i].m_sBackgroundColor);
			if (CTheScripts::IntroTextLines[i].m_bBackgroundOnly)
				CFont::SetBackGroundOnlyTextOn();
			else
				CFont::SetBackGroundOnlyTextOff();
			if (CTheScripts::IntroTextLines[i].m_bTextProportional)
				CFont::SetPropOn();
			else
				CFont::SetPropOff();
			CFont::SetFontStyle(CTheScripts::IntroTextLines[i].m_nFont);
			CFont::PrintString(640.0f - (640.0f - CTheScripts::IntroTextLines[i].m_fAtX),
				448.0f - (448.0f - CTheScripts::IntroTextLines[i].m_fAtY), CTheScripts::IntroTextLines[i].m_Text);
		}
	}
	for (i = 0; i < 16; i++) {
		if (CTheScripts::IntroRectangles[i].m_bIsUsed && !CTheScripts::IntroRectangles[i].m_bBeforeFade) {
			if (CTheScripts::IntroRectangles[i].m_nTextureId < 0) {
				CRect rect(CTheScripts::IntroRectangles[i].m_sRect.left, CTheScripts::IntroRectangles[i].m_sRect.bottom,
					CTheScripts::IntroRectangles[i].m_sRect.right, CTheScripts::IntroRectangles[i].m_sRect.top);
				CSprite2d::DrawRect(rect, CTheScripts::IntroRectangles[i].m_sColor, true);
			} else {
				CSprite2d *sprite = &CTheScripts::ScriptSprites[CTheScripts::IntroRectangles[i].m_nTextureId];
				CRect rect(CTheScripts::IntroRectangles[i].m_sRect.left, CTheScripts::IntroRectangles[i].m_sRect.bottom,
					CTheScripts::IntroRectangles[i].m_sRect.right, CTheScripts::IntroRectangles[i].m_sRect.top);
				sprite->Draw(rect, CTheScripts::IntroRectangles[i].m_sColor);
			}
		}
	}

	REPLAY(HudPlace(0, 1);)
	if (m_BigMessage[3][0]) {
		CFont::SetJustifyOff();
		CFont::SetBackgroundOff();
		SetTextScale(0.88f, 0.88f);
		CFont::SetCentreOn();
		CFont::SetPropOn();
		CFont::SetCentreSize(600.0f);
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::SetDropShadowPosition(0);
		CFont::SetDropColor(CRGBA(0, 0, 0, m_HudAlpha));
		CFont::SetColor(CRGBA(0, 106, 164, m_HudAlpha));
		if (FrontEndMenuManager.unk_3462c0() != 2 && !bScriptDontDisplayRadar && m_Wants_To_Draw_Hud == 1)
			CFont::PrintString(
				(467.0f - (GetRadarPosX() + 5.0f + GetRadarSizeX())) * 0.5f + (GetRadarPosX() + 5.0f + GetRadarSizeX()),
				196.0f, m_BigMessage[3]);
		else
			CFont::PrintString(240.0f, 196.0f, m_BigMessage[3]);
	}
	if (!m_BigMessage[1][0] && !m_BigMessage[6][0] && m_BigMessage[4][0]) {
		CFont::SetJustifyOff();
		CFont::SetBackgroundOff();
		SetTextScale(0.88f, 0.88f);
		CFont::SetCentreOn();
		CFont::SetPropOn();
		CFont::SetCentreSize(580.0f);
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::SetDropShadowPosition(0);
		CFont::SetDropColor(CRGBA(0, 0, 0, m_HudAlpha));
		CFont::SetColor(CRGBA(8, 143, 59, m_HudAlpha));
		CFont::PrintString(240.0f, 196.0f, m_BigMessage[4]);
	}

	// odd jobs
	if (OddJob2OffTimer > 0.0f)
		OddJob2OffTimer -= CTimer::GetTimeStepInMilliseconds();
	if (m_BigMessage[5][0] && OddJob2OffTimer <= 0.0f) {
		switch (OddJob2On) {
		case 0:
			OddJob2On = 1;
			OddJob2XOffset = 380.0f;
			break;
		case 1:
			if (OddJob2XOffset > 2.0f) {
				float step = OddJob2XOffset * (1.0f / 6.0f);
				if (step > 40.0f)
					step = 40.0f;
				OddJob2XOffset -= step;
			} else {
				OddJob2Timer = 0;
				OddJob2On = 2;
			}
			break;
		case 2:
			OddJob2Timer += CTimer::GetTimeStepInMilliseconds();
			if (OddJob2Timer > 1500)
				OddJob2On = 3;
			break;
		case 3: {
			float step = OddJob2XOffset * (1.0f / 5.0f);
			if (step < 30.0f)
				step = 30.0f;
			OddJob2XOffset -= step;
		}
			if (OddJob2XOffset < -380.0f) {
				OddJob2On = 0;
				OddJob2OffTimer = 5000.0f;
			}
			break;
		}
		if (!m_BigMessage[1][0] && !m_BigMessage[6][0]) {
			CFont::SetJustifyOff();
			CFont::SetBackgroundOff();
			SetTextScale(0.88f, 0.88f);
			CFont::SetCentreOn();
			CFont::SetPropOn();
			CFont::SetCentreSize(560.0f);
			CFont::SetFontStyle(FONT_STANDARD);
			CFont::SetDropShadowPosition(0);
			CFont::SetDropColor(CRGBA(0, 0, 0, m_HudAlpha));
			CFont::SetColor(CRGBA(255, 255, 255, 255));
			CFont::PrintString(240.0f, 172.0f, m_BigMessage[5]);
		}
	}

	// mission title
	REPLAY(HudPlace(1, 1);)
	if (m_BigMessage[1][0]) {
		if (BigMessageInUse[1] == 0.0f) {
			BigMessageX[1] = -60.0f;
			BigMessageInUse[1] = 1.0f;
			m_ZoneState = 0;
			m_ZoneFadeTimer = 0;
		} else {
			CFont::SetJustifyOff();
			CFont::SetBackgroundOff();
			CFont::SetPropOn();
			CFont::SetRightJustifyWrap(0.0f);
			CFont::SetRightJustifyOn();
			CFont::SetFontStyle(FONT_BANK);
			CFont::SetWrapx(480.0f);
			if (CMenuManager::m_PrefsLanguage == 0)
				SetTextScale(0.88f, 0.88f);
			else
				SetTextScale(0.88f, 0.88f);
			if (BigMessageX[1] < 620.0f) {
				BigMessageX[1] += CTimer::GetTimeStepInMilliseconds() * 0.3f;
				BigMessageAlpha[1] += CTimer::GetTimeStepInMilliseconds();
				if (BigMessageAlpha[1] > 255.0f)
					BigMessageAlpha[1] = 255.0f;
			} else {
				BigMessageInUse[1] += CTimer::GetTimeStep();
				if (BigMessageInUse[1] >= 120.0f) {
					BigMessageInUse[1] = 120.0f;
					if (TheCamera.GetScreenFadeStatus() != 2)
						BigMessageAlpha[1] -= CTimer::GetTimeStepInMilliseconds();
				}
				if (BigMessageAlpha[1] <= 0.0f) {
					BigMessageAlpha[1] = 0.0f;
					m_BigMessage[1][0] = 0;
					BigMessageInUse[1] = 0.0f;
				}
			}
			if (m_Message[0]) {
				BigMessageAlpha[1] = 0.0f;
				m_BigMessage[1][0] = 0;
				BigMessageInUse[1] = 0.0f;
			}
			CFont::SetColor(CRGBA(40, 40, 40, 255));
			CFont::SetDropShadowPosition(2);
			CFont::SetDropColor(CRGBA(0, 0, 0, 255));
			CFont::SetColor(CRGBA(220, 172, 2, 255));
			CFont::PrintStringFromBottom(456.0f, 256.0f, m_BigMessage[1]);
		}
	} else
		BigMessageInUse[1] = 0.0f;
}

void
CHud::SetMessage(uint16 *message, uint8 afterFade)
{
	uint16 i;
	for (i = 0; i < SUBTITLES_LENGTH; i++) {
		if (message[i] == 0)
			break;
		m_Message[i] = message[i];
	}
	m_Message[i] = 0;
	m_MessageAfterFade = afterFade;
}

void
CHud::SetBigMessage(uint16 *message, uint16 style)
{
	if (BigMessageInUse[style] != 0.0f)
		return;
	uint16 i = 0;
	if (style == 5) {
		for (; i < BIG_MESSAGE_LENGTH; i++) {
			if (message[i] == 0)
				break;
			if (message[i] != LastBigMessage[style][i]) {
				OddJob2OffTimer = 0.0f;
				OddJob2On = 0;
			}
			m_BigMessage[style][i] = message[i];
			LastBigMessage[style][i] = message[i];
		}
	} else {
		for (; i < BIG_MESSAGE_LENGTH; i++) {
			if (message[i] == 0)
				break;
			m_BigMessage[style][i] = message[i];
		}
		message[0] = 0;
	}
	m_BigMessage[style][i] = 0;
	LastBigMessage[style][i] = 0;
}

void
CHud::SetPagerMessage(uint16 *message)
{
}

void
CHud::ResetWastedText()
{
	BigMessageInUse[2] = 0.0f;
	m_BigMessage[2][0] = 0;
	BigMessageInUse[0] = 0.0f;
	m_BigMessage[0][0] = 0;
}

#define BAR_LEFT (WIDESCREEN ? 375.0f : 360.0f)
#define BAR_SCALE(x) (WIDESCREEN ? (x) * 0.85f * 0.8f : (x) * 0.85f)
#define DRAW_BAR(NAME, VALUE, MAX, PEDVALUE, ITEM, DARK, LIGHT, TOP) \
	void CHud::NAME(int16 VALUE) \
	{ \
		static int32 flashes = 50; \
		if (m_ItemToFlash == ITEM && PLAYERINFO.m_pPed->PEDVALUE > 10.0f) { \
			if (--flashes == -1) { \
				m_ItemToFlash = ITEM_NONE; \
				flashes = 50; \
			} \
		} \
		float max = PLAYERINFO.MAX; \
		float value = VALUE; \
		if (value > max) \
			value = max; \
		else if (value < 0.0f) \
			value = 0.0f; \
		float width = value / max * 40.0f + 16.0f + 4.0f; \
		float u = width * (1.0f / 64.0f); \
		if (VALUE == 0) { \
			u = 0.0f; \
			width = 0.0f; \
		} else if (VALUE == max) { \
			u = 1.0f; \
			width = 64.0f; \
		} \
		width = BAR_SCALE(width); \
		CRect rect(BAR_LEFT, TOP, width + BAR_LEFT, TOP + 10.0f); \
		Sprites[LIGHT].Draw(rect, CRGBA(255, 255, 255, m_HudAlpha), 0.0f, 0.0f, u, 0.0f, 0.0f, 1.0f, u, 1.0f); \
		rect = CRect(width + BAR_LEFT, TOP, BAR_LEFT + BAR_SCALE(64.0f), TOP + 10.0f); \
		Sprites[DARK].Draw(rect, CRGBA(255, 255, 255, m_HudAlpha), u, 0.0f, 1.0f, 0.0f, u, 1.0f, 1.0f, 1.0f); \
		rect = CRect(BAR_LEFT, TOP, BAR_LEFT + BAR_SCALE(64.0f), TOP + 10.0f); \
		Sprites[HUD_BAR_OUTLINE].Draw( \
			rect, CRGBA(255, 255, 255, m_HudAlpha), 0.01f, 0.0f, 1.0f, 0.0f, 0.01f, 1.0f, 1.0f, 1.0f); \
		if (max > 100.0f) { \
			CFont::SetFontStyle(FONT_STANDARD); \
			CFont::SetDropShadowPosition(0); \
			CFont::SetDropColor(CRGBA(0, 0, 0, m_HudAlpha)); \
			CFont::SetColor(CRGBA(255, 255, 255, m_HudAlpha)); \
			CFont::SetCentreOn(); \
			if (max > 125.0f) { \
				float scaleX = WIDESCREEN ? 0.45f * 0.75f : 0.45f; \
				CFont::SetScale(FrontEndMenuManager.StretchX(scaleX), FrontEndMenuManager.StretchY(0.75f)); \
			} else { \
				float scaleX = WIDESCREEN ? 0.35f * 0.75f : 0.35f; \
				CFont::SetScale(FrontEndMenuManager.StretchX(scaleX), FrontEndMenuManager.StretchY(0.6f)); \
			} \
			CFont::PrintString(BAR_LEFT + (WIDESCREEN ? 12.0f : 15.0f), TOP - 4.0f, (uint16 *)L"+"); \
		} \
	}
DRAW_BAR(DrawHealthBar, health, m_nMaxHealth, m_fHealth, ITEM_HEALTH, HUD_BAR_INSIDE2DARK, HUD_BAR_INSIDE2, 40.0f)
DRAW_BAR(DrawArmourBar, armour, m_nMaxArmour, m_fArmour, ITEM_ARMOUR, HUD_BAR_INSIDE1DARK, HUD_BAR_INSIDE1, 28.0f)

void
CHud::DrawCash()
{
	char str[200];
	sprintf(str, "$%08d", PLAYERINFO.m_nVisibleMoney);
	DrawTimeAndCashNumbers(str, WIDESCREEN ? 386.0f : 373.0f, 53.0f, true);
}

void
CHud::DrawTime()
{
	char str[200];
	if (gClockEventWarning != 0) {
		if (!gClockWarningOn) {
			int32 hours = (uint16)(gClockEventWarning / 60);
			int32 minutes = (int)fmodf(gClockEventWarning, 60.0f);
			int32 minute = gClockEventMinute - minutes;
			if (minute < 0) {
				hours++;
				minute += 60;
			}
			int32 hour = gClockEventHour - hours;
			if (hour < 0)
				hour += 24;
			if (CClock::ms_nGameClockHours == hour && CClock::ms_nGameClockMinutes == minute)
				gClockWarningOn = 1;
		}
		if (gClockWarningOn && CClock::ms_nGameClockHours == gClockEventHour &&
			CClock::ms_nGameClockMinutes == gClockEventMinute) {
			gClockWarningOn = 0;
			gClockEventWarning = 0;
		}
	}
	if (gClockWarningOn == 1 && (uint8)CClock::ms_nGameClockSeconds > 30) {
		gClockWasHidden = 1;
		return;
	}
	if (gClockWasHidden == 1)
		DMAudio.PlayFrontEndSound(SOUND_CLOCK_TICK, 0);
	gClockWasHidden = 0;
	sprintf(str, "%02d:%02d", CClock::ms_nGameClockHours, CClock::ms_nGameClockMinutes);
	DrawTimeAndCashNumbers(str, WIDESCREEN ? 386.0f : 373.0f, 17.0f, false);
}

void
CHud::unk_245950()
{
}

void
CHud::DrawTimeAndCashNumbers(char *str, float x, float y, uint8 blue)
{
	CRGBA colour(255, 255, 255, m_HudAlpha);
	int32 i = 0;
	float width = WIDESCREEN ? (WIDESCREEN ? 9.0f : 8.25f) : (WIDESCREEN ? 12.0f : 11.0f);
	char *p;
	while (*(p = &str[i]) != '\0') {
		uint8 c = *p;
		if ((uint8)(c - '0') < 10) {
			if (!blue)
				c = c - '0';
			else
				c -= '0' - 11;
		} else if (c == 22) {
			if (!blue)
				colour = CRGBA(192, 155, 54, m_HudAlpha);
			else
				colour = CRGBA(62, 141, 188, m_HudAlpha);
		} else if (!blue)
			c = 10;
		else
			c = 21;
		uint32 row = c >> 3;
		uint32 column = c - (row << 3);
		float w = width;
		if (c == 22)
			w = width + 3.0f;
		//! MAYBE: a variable of its own is needed for the match
		float height = 10.0f;
		CRect rect(x, y, x + w, y + height);
		float u = column * 0.125f;
		float v = row * 0.265625f;
		Sprites[HUD_NUMBERS].Draw(rect, colour, u, v, u + 0.125f, v, u, v + 0.265625f, u + 0.125f, v + 0.265625f);
		i++;
		x += width - 2.0f;
		if (c == 10)
			x -= 4.0f;
		x = ceilf(x * (640.0f / 480.0f)) * 0.75f;
	}
}

float
CHud::GetRadarSizeX()
{
	return !WIDESCREEN ? 64.0f : 48.0f;
}

float
CHud::GetRadarSizeY()
{
	return 48.0f;
}

float
CHud::GetRadarPosX()
{
	return 24.0f;
}

float
CHud::GetRadarPosY()
{
	return 208.0f;
}

void
CHud::DoHudFade()
{
	if (mFadeHudAlphaDown == 0) {
		if (m_HudAlpha < 209) {
			m_HudAlpha += 8;
			if (m_HudAlpha > 209)
				m_HudAlpha = 209;
		}
	} else {
		mFadeHudAlphaDown--;
		if (m_HudAlpha > 100) {
			m_HudAlpha -= 8;
			if (m_HudAlpha < 100)
				m_HudAlpha = 100;
		}
	}
}

void
CHud::UseTimerCounterFontSettings()
{
	SetTextScale(0.71f, 0.71f);
	CFont::SetFontStyle(FONT_STANDARD);
	CFont::SetCentreOff();
	CFont::SetRightJustifyOn();
	CFont::SetRightJustifyWrap(0.0f);
	CFont::SetDropShadowPosition(0);
	CFont::SetDropColor(CRGBA(0, 0, 0, 0));
	CFont::SetBackgroundOff();
	CFont::SetBackGroundOnlyTextOff();
}

uint16 *CHud::gLastPrintForeverString; // 0x3D64B0
