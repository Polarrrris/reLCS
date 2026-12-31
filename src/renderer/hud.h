// CHud. The order of the uninitialised members is the order in memory (0x3D9FF0 ..); names after Vice City, those
// without a table entry are ours
#pragma once
#include "types.h"
#include "sprite2d.h"
enum eItems { ITEM_NONE = -1, ITEM_ARMOUR = 3, ITEM_HEALTH = 4, ITEM_RADAR = 8 };
enum DRAW_FADE_STATE { HUD_WANTED_FADING = 0, HUD_ENERGY_FADING, HUD_SCORE_FADING, HUD_WEAPON_FADING };
enum FadeState { FADED_OUT = 0, START_FADE_OUT, FADING_IN, FADING_OUT, FADE_DISABLED = 5 };
enum eSprites {
	HUD_FIST = 0,
	HUD_RADARDISC = 50,
	HUD_RADARDISCBACK,
	HUD_BAR_INSIDE1DARK = 57,
	HUD_BAR_INSIDE2DARK,
	HUD_NUMBERS,
	HUD_BAR_INSIDE1,
	HUD_BAR_INSIDE2,
	HUD_BAR_OUTLINE,
	HUD_SITESNIPER = 63,
	HUD_SITEM16,
	HUD_SITELASER,
	HUD_LASERDOT,
	HUD_VIEWFINDER,
	HUD_BLEEDER,
	HUD_GREN_REM,
	NUM_HUD_SPRITES
};
class CHud {
public:
	enum { HELP_MSG_LENGTH = 256, SUBTITLES_LENGTH = 256, BIG_MESSAGE_LENGTH = 256, NUMBIGMESSAGES = 8 };
	static CSprite2d Sprites[NUM_HUD_SPRITES]; // 433d30
	static uint16 m_HelpMessage[HELP_MSG_LENGTH], m_LastHelpMessage[HELP_MSG_LENGTH],
		m_HelpMessageToPrint[HELP_MSG_LENGTH], m_Message[SUBTITLES_LENGTH];
	static uint16 m_BigMessage[NUMBIGMESSAGES][BIG_MESSAGE_LENGTH];
	static uint16 LastBigMessage[NUMBIGMESSAGES][BIG_MESSAGE_LENGTH]; // 433e48
	static float BigMessageInUse[NUMBIGMESSAGES], BigMessageX[NUMBIGMESSAGES],
		BigMessageAlpha[NUMBIGMESSAGES]; // 434e48, 434e68, 434e88
	static uint16 *gLastPrintForeverString; // 3d64b0 (CLEAR_HELP, 22abd0)
	static uint8 m_HudAlpha;
	static int32 mFadeHudAlphaDown;
	static int16 m_ItemToFlash;
	static int32 m_Wants_To_Draw_Hud, m_Wants_To_Draw_3dMarkers, mAlwaysAllowHelpText, bScriptDontDisplayRadar;
	static int32 m_ZoneNameTimer;
	static int32 m_ZoneFadeTimer;
	static int32 m_ZoneState;
	static uint16 *m_pZoneName, *m_pLastZoneName, *m_ZoneToPrint;
	static int32 m_HelpMessageTimer;
	static float m_HelpMessageDisplayTime;
	static int32 m_HelpMessageFadeTimer;
	static int32 m_HelpMessageState;
	static int32 m_HelpMessageQuick, m_HelpMessageDisplayForever;
	static uint16 *m_pVehicleName, *m_pLastVehicleName, *m_pVehicleNameToPrint;
	static int32 m_VehicleNameTimer;
	static int32 m_VehicleFadeTimer;
	static int32 m_VehicleState;
	static uint8 m_MessageAfterFade; // 3da02c: the subtitle is drawn by DrawAfterFade
	static uint32 m_LastTimeEnergyLost;
	static int32 m_LastDisplayScore;
	static int32 m_EnergyLostState, m_DisplayScoreState, m_WantedState;
	static int32 unk_3da048;
	static int32 m_EnergyLostTimer;
	static int32 m_EnergyLostFadeTimer;
	static int32 m_DisplayScoreTimer;
	static int32 m_DisplayScoreFadeTimer;
	static int32 m_LastWanted;
	static int32 m_WantedTimer;
	static int32 m_WantedFadeTimer;
	static int32 m_LastWeapon;
	static int32 m_WeaponTimer;
	static int32 m_WeaponFadeTimer;
	static int32 m_WeaponState;
	static int32 m_ClockState;

	static void Initialise();
	static void ReInitialise();
	static void GetRidOfAllHudMessages();
	static void SetZoneName(uint16 *name);
	static void SetHelpMessage(uint16 *message, bool quick, bool displayForever,
		bool addToBrief); // four arguments in the calls, three in the symbol
	static bool IsHelpMessageBeingDisplayed();
	static void SetVehicleName(uint16 *name);
	static float DrawFadeState(DRAW_FADE_STATE fadingElement, int forceFadingIn);
	static void Draw();
	static void DrawAfterFade();
	static void unk_2437c8(int32); // empty
	static void ClearSmallMessages();
	static void ClearBigMessagesExcept(int16 keep1, int16 keep2);
	static void SetMessage(uint16 *message, uint8 afterFade);
	static void SetBigMessage(uint16 *message, uint16 style);
	static void SetPagerMessage(uint16 *message);
	static void ResetWastedText();
	static void DrawHealthBar(int16 health);
	static void DrawArmourBar(int16 armour);
	static void DrawCash();
	static void DrawTime();
	static void unk_245950(); // empty
	static void DrawTimeAndCashNumbers(char *str, float x, float y, uint8 blue);
	static float GetRadarSizeX(); // 245c48: 48 or 64 by the wide screen setting. The tables call it GetRadarSizeY
	static float
	GetRadarSizeY(); // 245c70: 48. The four are used as x, y, width and height by CMBlur::CheckWithinHudArea
	static float GetRadarPosX(); // 245c80: 24, name ours
	static float GetRadarPosY(); // 245c90: 208, name ours
	static void DoHudFade();
	static void UseTimerCounterFontSettings();
};
