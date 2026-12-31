// CMenuManager: the menus (Frontend.cpp). The class was rebuilt from the machine code; names follow Vice City where the
// use is the same, all others (and all with a comment "name ours" missing or not) are not in the symbol tables
#pragma once
#include "types.h"
#include "sprite2d.h"
#include "volatilestate.h"

enum { // action of a menu entry: numbers from the table of the menus, names after Vice City or from the text of the
	   // entry
	MENUACTION_NOTHING = 0,
	MENUACTION_LABEL = 1,
	MENUACTION_YES = 2,
	MENUACTION_NO = 3,
	MENUACTION_CHANGEMENU = 4,
	MENUACTION_VIBRATION = 5,
	MENUACTION_INVERTLOOK = 6,
	MENUACTION_CTRLCONFIG = 7,
	MENUACTION_CTRLDISPLAY = 8,
	MENUACTION_FRAMESYNC = 9, // not in the table, Vice City
	MENUACTION_FRAMELIMIT = 10, // not in the table, Vice City
	MENUACTION_SUBTITLES = 11,
	MENUACTION_WIDESCREEN = 12,
	MENUACTION_BRIGHTNESS = 13,
	MENUACTION_MUSICVOLUME = 14,
	MENUACTION_SFXVOLUME = 15,
	MENUACTION_OUTPUT = 16, // not in the table: FEA_ST or FEA_DTS
	MENUACTION_RADIO = 17,
	MENUACTION_LANGUAGE = 18, // not in the table: steps through the languages
	MENUACTION_LANG_ENG = 19,
	MENUACTION_LANG_FRE = 20,
	MENUACTION_LANG_GER = 21,
	MENUACTION_LANG_ITA = 22,
	MENUACTION_LANG_SPA = 23,
	MENUACTION_SLOT = 25,
	MENUACTION_NEWGAME = 26,
	MENUACTION_RETURN = 27,
	MENUACTION_RESUME = 28,
	MENUACTION_SCREENPOSITION = 29,
	MENUACTION_POPUP_LOAD = 30,
	MENUACTION_POPUP_DELETE = 31,
	MENUACTION_MUSIC = 32, // not in the table: opens the page of the music
	MENUACTION_FORMATCARD = 34,
	MENUACTION_SAVESLOT = 35,
	MENUACTION_MEMCARDSAVECONFIRM = 36,
	MENUACTION_NOMEMCARDSAVECONFIRM = 37, // these two do the same
	MENUACTION_NOMEMCARDSAVECONFIRM2 = 38,
	MENUACTION_LEGEND = 39, // not in the table: legend of the map
	MENUACTION_RADARMODE = 40,
	MENUACTION_HUD = 41,
	MENUACTION_OUTPUT_CHANGE = 42, // not in the table
	MENUACTION_RETRYMEMCARD = 43,
	MENUACTION_LEAVEPAGE = 44, // not in the table
	MENUACTION_SWAPNIPPLE = 45, // not in the table: walk with the direction buttons
	MENUACTION_RESTOREDEF = 48,
	MENUACTION_USERTRACKS = 49, // not in the table: the player's own music
};
enum { MENUALIGN_LEFT = 1, MENUALIGN_RIGHT, MENUALIGN_CENTRE };

enum { // pages, numbers of aScreens
	MENUPAGE_STATS = 0,
	MENUPAGE_NEW_GAME = 1,
	MENUPAGE_BRIEFS = 2,
	MENUPAGE_CONTROLLER = 3,
	MENUPAGE_SOUND = 4,
	MENUPAGE_DISPLAY = 5,
	MENUPAGE_LANGUAGE = 6,
	MENUPAGE_MAP = 7,
	MENUPAGE_8 = 8,
	MENUPAGE_NEW_GAME_RELOAD = 9,
	MENUPAGE_LOAD_SLOT = 10,
	MENUPAGE_SAVE_WARNING = 11,
	MENUPAGE_12 = 12,
	MENUPAGE_RESTORE = 13,
	MENUPAGE_MULTIPLAYER = 14, // 14 to 27: from the PSP version
	MENUPAGE_MP_CONNECTION = 17,
	MENUPAGE_MP_SERVERLOST = 23,
	MENUPAGE_MP_POWER = 24,
	MENUPAGE_MP_CLIENTLOST = 26,
	MENUPAGE_MP_BADTEAM = 27,
	MENUPAGE_LOAD_SLOT_CONFIRM = 28,
	MENUPAGE_DELETE_SLOT_CONFIRM = 29,
	MENUPAGE_NO_MEMORY_CARD = 30,
	MENUPAGE_LOADING_IN_PROGRESS = 32,
	MENUPAGE_DELETING_IN_PROGRESS = 33,
	MENUPAGE_DELETE_FAILED = 35,
	MENUPAGE_NO_SPACE = 40,
	MENUPAGE_NO_ROOTDIR = 41,
	MENUPAGE_SAVE = 42,
	MENUPAGE_NO_CARD = 43,
	MENUPAGE_CHOOSE_SAVE_SLOT = 44,
	MENUPAGE_SAVE_OVERWRITE_CONFIRM = 45,
	MENUPAGE_SAVE_FAILED = 46,
	MENUPAGE_SAVING_IN_PROGRESS = 47,
	MENUPAGE_SAVE_SUCCESSFUL = 48,
	MENUPAGE_DELETING = 49,
	MENUPAGE_DELETE_SUCCESSFUL = 50,
	MENUPAGE_UNFORMATTED = 54,
	MENUPAGE_FORMAT_SUCCESSFUL = 55,
	MENUPAGE_FORMAT_FAILED = 56,
	MENUPAGE_FORMATTING = 57,
	MENUPAGE_CHOOSE_LOAD_SLOT = 58,
	MENUPAGE_CHOOSE_DELETE_SLOT = 59,
	MENUPAGE_LOAD_FAILED = 60,
	MENUPAGE_LOAD_NO_CARD = 61,
	MENUPAGE_DELETE_NO_CARD = 62,
	MENUPAGE_SAVE_CHECK = 63,
	NUM_MENUPAGES
};

struct CMenuEntry { // 18 bytes
	int16 m_Action;
	char m_EntryName[8]; // 0x02
	int8 m_SaveSlot; // 0x0A: 2 to 9
	int8 m_TargetMenu; // 0x0B
	int16 m_X, m_Y; // 0x0C
	int8 m_Align; // 0x10
};
enum { NUM_MENUROWS = 15 };
struct CMenuScreen { // 278 bytes
	char m_ScreenName[8];
	CMenuEntry m_aEntries[NUM_MENUROWS]; // 0x08
};
extern CMenuScreen aScreens[NUM_MENUPAGES]; // 393a30

struct MenuBarEntry { // 0x18: a word of the bar at the bottom and where the direction buttons lead
	int32 id; // 1 to 7
	const char *text;
	int32 up, down, left, right; // -1: nowhere
};

struct ControllerText { // 0x18, name ours: a word beside the picture of the pad
	int32 x, y;
	char key[8];
	uint8 right;
	int32 unk_14;
};

// four corners that move from one shape to another: the frame around the chosen entry (from Vice City's
// CMenuManager::DrawQuad; names ours)
struct CMenuQuad {
	float x1, y1, x2, y2, x3, y3, x4, y4;
	CMenuQuad() {}
	CMenuQuad(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4);
};
class CMenuFrame {
public: // 0x60
	CMenuQuad m_current, m_start, m_step;
	CMenuFrame() : m_current(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f) {}
	void Start();
	void SetTarget(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4);
	void CalculateSteps();
	void Update(int32 step); // 0 to 255
};

enum { // m_aFrontEndSprites
	MENUSPRITE_BACKGROUND,
	MENUSPRITE_MAP,
	MENUSPRITE_HEADRADIO,
	MENUSPRITE_DOUBLECLEF,
	MENUSPRITE_KJAH,
	MENUSPRITE_RISE,
	MENUSPRITE_LIPS,
	MENUSPRITE_RADIODELMUNDO,
	MENUSPRITE_MSX,
	MENUSPRITE_FLASHBACK,
	MENUSPRITE_LIBERTYJAM,
	MENUSPRITE_LIBERTYFREE,
	MENUSPRITE_CONTROLLER,
	MENUSPRITE_ARROWS1,
	MENUSPRITE_ARROWS1_CAR,
	MENUSPRITE_ARROWS2,
	MENUSPRITE_ARROWS2_CAR,
	MENUSPRITE_ARROWS3,
	MENUSPRITE_ARROWS3_CAR,
	MENUSPRITE_ARROWS4,
	MENUSPRITE_ARROWS4_CAR,
	MENUSPRITE_ARROWS_RIGHT,
	MENUSPRITE_MAP1A,
	MENUSPRITE_MAP1B,
	MENUSPRITE_MAP1C,
	MENUSPRITE_MAP1D,
	MENUSPRITE_CIRCLE,
	MENUSPRITE_CROSS,
	MENUSPRITE_DOWN,
	MENUSPRITE_HOME,
	MENUSPRITE_L,
	MENUSPRITE_LEFT,
	MENUSPRITE_R,
	MENUSPRITE_RIGHT,
	MENUSPRITE_SELECT,
	MENUSPRITE_SQUARE,
	MENUSPRITE_START,
	MENUSPRITE_TRIANGLE,
	MENUSPRITE_UP,
	NUM_MENUSPRITES
};

enum { // the hints about the buttons at the bottom of the picture
	MENUHINT_SELECT,
	MENUHINT_BACK,
	MENUHINT_RESUME,
	MENUHINT_ZOOM,
	MENUHINT_SCROLL,
	MENUHINT_NAVIGATE,
	MENUHINT_NAVIGATE_ALL,
	MENUHINT_MARKER,
	MENUHINT_LEGEND,
	MENUHINT_CHANGE,
	MENUHINT_CHANGE_OPTION
};

#define m_PrefsUseWideScreen \
	m_PrefsFogLightEffects // the menu entry FED_WIS (wide screen) changes this variable: the name in the table is wrong

class CMenuManager {
public: // 0x5B8
	enum { LANGUAGE_AMERICAN, LANGUAGE_FRENCH, LANGUAGE_GERMAN, LANGUAGE_ITALIAN, LANGUAGE_SPANISH };
	int32 m_nMenuBar; // 0x000: chosen word of the bar at the bottom, 1 to 7
	int32 m_bBlackScreen; // 0x004: draw only a black picture
	int32 unk_8; // 0x008: not 0 = ProcessMemoryCard does nothing
	int32 m_bNoController; // 0x00C: the message about the missing pad is shown, no input
	int32 m_nFirstSlotRow; // 0x010: row of the first saved game
	int32 m_nSlotAction; // 0x014: 1 = choosing a game to load, 2 = to delete
	uint8 m_bSaveMenu; // 0x018: the menu was opened by a save point: no bar
	uint8 unk_19;
	int32 m_nCardMessage; // 0x01C: 0 = card is all right, 1 = no card, 2 = not formatted (999 = not yet known)
	int8 m_nMemCardAnswer; // 0x020: 1 or 2, answer in CheckMemoryCard
	int32 m_nTextAlpha; // 0x024
	int32 m_bGameNotLoaded; // 0x028: 1 at the start, 0 after StartNewGame (as in Vice City)
	uint8 unk_2C[8];
	int8 unk_34; // 0x034
	uint8 unk_35[0x103];
	int32 unk_138; // 0x138
	uint8 unk_13C;
	uint8 m_bMenuActive; // 0x13D, CPad::Update: 1 stops the message about the missing pad
	uint8 m_bMenuStateChanged; // 0x13E
	int32 unk_140;
	uint8 m_bWantToRestart; // 0x144
	uint8 unk_145;
	uint8 m_bBarVisible; // 0x146
	uint8 unk_147;
	uint8 m_bAdjustingScreen; // 0x148: the position of the picture is being changed
	uint8 unk_149[7];
	uint8 m_bMenuMapActive; // 0x150: the map of the menu is being drawn
	uint8 m_bButtonSeen; // 0x151: no buttons are read before one was pressed or the texts are fully visible
	uint8
		unk_152; // 0x152: 1 = LoadingIslandScreen shows no picture; cleared by the main loop after the next drawn frame
	uint8 unk_153[0x30D];
	int32 unk_460, unk_464, unk_468, unk_46C, unk_470, unk_474;
	uint8 unk_478[2];
	uint8 unk_47A;
	uint8 m_bActivateSaveMenu; // 0x47B: set by the script
	uint8 m_bSaveMenuActive; // 0x47C
	uint8 m_bGameRestarted; // 0x47D, name ours: set by CGame::InitialiseWhenRestarting, cleared by the first
							// CGame::Process after it
	int32 unk_480, unk_484;
	float m_fMapSize; // 0x488
	float m_fMapCenterX, m_fMapCenterY; // 0x48C
	float m_fMapCursorX, m_fMapCursorY; // 0x494: position of the cross, from the centre
	int32 m_bWaitForRelease; // 0x49C: left and right are ignored until both are released
	int32 unk_4A0;
	CSprite2d m_RadarPowerUp; // 0x4A4: "radar_powerup" of hud
	uint8 m_bTexturesLoaded; // 0x4A8
	CSprite2d m_aFrontEndSprites[NUM_MENUSPRITES]; // 0x4AC
	uint8 unk_548[0x1C];
	int32 unk_564;
	int32 unk_568;
	int32 unk_56C; // 300
	int32 m_nHintX, m_nHintY; // 0x570: where the next hint is drawn
	int32 m_bHintSameLine; // 0x578
	int32 m_bMapNotMoved; // 0x57C: 1 = sound 196 is wanted
	uint8 m_bMapZoomInitialised; // 0x580
	uint32 m_nMapZoomTime; // 0x584: start of the zoom from the player to the cross
	int32 m_nCurrScreen; // 0x588, name after Vice City; 7 = map
	int32 m_nCurrOption; // 0x58C
	uint8 m_bOptionActive; // 0x590
	uint8 unk_591[7];
	int32 m_nPrevScreen; // 0x598
	int32 unk_59C;
	int32 m_nCurrSaveSlot; // 0x5A0
	uint32 m_nScreenChangeTime; // 0x5A4
	int32 m_nMenuFadeAlpha; // 0x5A8
	int32 m_nFrameStep; // 0x5AC: of the frame around the chosen entry
	int32 unk_5B0;
	uint8 m_bPageActive; // 0x5B4: the buttons work on the page, not on the bar

	CMenuManager();
	void InitMenu(); // 338978
	void LoadAllTextures(); // 338b90
	void UnloadTextures(bool keepBackground); // 338f38, name ours
	void InitialiseChangedLanguageSettings();
	void ProcessMemoryCard(); // 339200
	void DrawFrame(); // 339ab8
	void Draw();
	void PrintStats();
	void StartNewGame();
	void SetErrorScreen(const char *title, const char *text, int32 screen); // 33d7d8
	void PrintMap();
	void DrawController(); // 33e190
	void CheckCard(); // 33e398
	void CheckCardSpace(); // 33e440
	void PrintBriefs();
	void CheckMemoryCard(bool noCheck); // 33eae0
	static bool PrintErrorMessage(uint8 wait); // 33f170
	static float GetZoomStep(float t); // 33f378
	void Process(); // 33f3a8
	void ChangeScreen(int32 screen); // 340af8
	bool ProcessButtonPresses();
	int32 DrawVolumeBar(int32 unused, bool selected, float x, float y, float w, float h1, float h2,
		float value); // 3423a0; Draw gives 2 and a flag in a1 and a2, neither is used
	void DrawBox(float x, float y, float w, float h, bool filled); // 3424e0
	void RequestFrontEndShutDown(); // 3426a0
	void SwitchMenuOnAndOff();
	void unk_342a40(); // called by CCamera::Fade before a scene is loaded
	void ShutDownJustMenu();
	void FilterOutColorMarkersFromString(uint16 *string);
	void SaveSettings(); // 342b18: empty
	void DoSettingsBeforeStartingAGame();
	float StretchX(float x); // 342c30: returns x
	float StretchY(float y);
	int32 FadeIn(int32 alpha); // 342c40, name after Vice City
	void ProcessOnOffMenuOptions();
	void CheckSliderMovement(int32 value);
	void unk_343098();
	void DrawLoadingText(const char *key, bool fade); // 3430a8, name ours
	void DrawMessage(const char *key); // 343228
	void ResetFades(); // 343498
	bool GetUp();
	bool GetDown();
	bool GetLeft();
	bool GetRight(); // 343518, 343578, 3435d8, 3436b8
	void unk_343990();
	void ResetFrame(); // 343998
	int32 DrawHintSelect(int32 x, int32 y); // 3439a0
	int32 DrawHintBack(int32 x, int32 y);
	int32 DrawHintResume(int32 x, int32 y);
	int32 DrawHintZoom(int32 x, int32 y);
	int32 DrawHintScroll(int32 x, int32 y);
	int32 DrawHintNavigate(int32 x, int32 y);
	int32 DrawHintNavigateAll(int32 x, int32 y);
	int32 DrawHintMarker(int32 x, int32 y);
	int32 DrawHintLegend(int32 x, int32 y);
	int32 DrawHintChange(int32 x, int32 y);
	int32 DrawHintChangeOption(int32 x, int32 y);
	void DrawCross(int32 x, int32 y); // 344d90
	void DrawTriangle(int32 x, int32 y);
	void DrawSquare(int32 x, int32 y);
	void DrawStart(int32 x, int32 y);
	void DrawFourArrows(int32 x, int32 y); // 344ff8
	void DrawArrowCross(int32 x, int32 y); // 3452d8
	void DrawUpDown(int32 x, int32 y);
	void DrawLeftRight(int32 x, int32 y); // 3456f8
	void DrawShoulderButtons(int32 x, int32 y); // 345858
	void DrawHint(int32 hint); // 3459c0
	void DrawHints(); // 345bf8
	void DrawHintsInFrame(); // 345e18
	float DrawBarEntry(MenuBarEntry entry, int32 x, int32 y, bool onlyWidth); // 345e60
	void OpenSaveMenu(); // 346040
	void unk_346088();
	void DrawControllerTexts(uint8 onFoot); // 3460a0
	bool unk_3462b0(); // the byte 3d8ba6 as a bool: draw the HUD
	int32 unk_3462c0(); // returns the word 3d8ba8, the radar mode: 1 = blips only, 2 = off
	void PlayMapSound(int32 moved); // 3462c8
	void SetBarScale(); // 346310
	void SuspendHandler(eVolatileCallbackState state); // 346358
	void DrawScreenBorder(); // 3463a0
	float GetMapScaleY(); // 3464d0
	int32 GetMinMapSize(); // 3464f8
	void unk_346510();
	void unk_346520();
	int32 ConstructStatLine(int32 line);
	void BuildStatLine(const char *text, void *stat, int32 type, void *stat2, int32 isTime, int32 spaces);
	void BuildStatLineTextLeftRight(const char *left, const char *right, int32 spaces);

	static uint32 TimeToStopPadShaking; // 3d8b54
	static uint8 m_bLanguageChanged; // 3d8b58
	static float m_PrefsLOD; // 3d9b34
	static uint8 unk_3d8b5a; // CheckMemoryCard: the card is all right
	static int32 m_PrefsScreenOffsetX,
		m_PrefsScreenOffsetY; // 3d8b5c, 3d8b60, names ours: position of the picture, given to 0x100448
	static float m_fStatsScrollSpeed; // 3d8b68: time for 30 lines, 0 = stop
	static float m_fBriefsScrollSpeed; // 3d8b6c
	static uint8 m_StatsScrollDirection, m_BriefsScrollDirection; // 3d8b70, 3d8b71
	static float m_fBriefsScrollPos; // 3d8b74
	static int32 m_PrefsSfxVolume, m_PrefsMusicVolume; // 3d8b78, 3d8b7c
	static int8 m_PrefsRadioStation; // 3d8b80
	static uint8 unk_3d8b81; // stereo or surround
	static int32 m_PrefsBrightness; // 3d8b84
	static uint8 m_PrefsShowSubtitles; // 3d8b88
	static uint8 m_PrefsShowLegends; // 3d8b89
	static uint8 m_PrefsFogLightEffects; // 3d8b8a, see m_PrefsUseWideScreen
	static uint8 m_PrefsVsync, m_PrefsVsyncDisp, m_PrefsFrameLimiter; // 3d8b8b to 3d8b8d
	static uint8 unk_3d8b8e; // CHud::Draw keeps m_PrefsFogLightEffects here while the radar is drawn
	static uint32 m_LastTimeMenuClosed; // 3d8b90
	static int32 m_PrefsLanguage; // 3d8b94
	static uint8 mDisablePauseMenu; // 3d8ba1; the menu writes 1 when it is closed and 0 when it is opened
	static uint8 m_bDebugMenuOn; // not 0: the pause menu cannot be opened (script command SET_DEBUG_MENU_ACTIVE)
	static uint8 m_PrefsUseVibration; // 3d8ba5
	static uint8 m_PrefsShowHud; // 3d8ba6, name ours, see unk_3462b0
	static int32 m_PrefsRadarMode; // 3d8ba8, name ours, see unk_3462c0
	static uint8 m_DisplayControllerOnFoot; // 3d8bac
	static uint8 m_bShutDownFrontEndRequested; // 3d8bad
	static uint8 unk_3d8bae; // m_bStartUpFrontEndRequested; CPad::Update sets it while no pad is connected
	static uint8 unk_3d8bb0; // clear the load buffer when the menu is next processed
	static int32 unk_3d8bbc; // 4
	static int32 unk_3d8bc0; // 1, used by DoSettingsBeforeStartingAGame
	static uint8 m_bMapTargetSet; // 3d8bc8, name ours: the player has put a marker on the map
	static int32 m_nMapTargetBlip; // 3d8bcc, name ours
	static void *ms_pCompressedTextures; // 3d8bd8: set by LoadResourceImage
	static int32 m_bPauseMenuDisabled;
	static int32 unk_3d8be0;
	static int32 unk_3d8be4;
	static uint8 m_DisableGfxDetailOption; // 0x3D8BE8; used like gbModelViewer in CCamera::CamControl
	static int32 unk_3d8bec, unk_3d8bf0;
	static uint8 unk_3d8c24; // set to 1 while the menu is closed
};
extern CMenuManager FrontEndMenuManager;
uint16 *FindStringWithGameType(int32 type);
