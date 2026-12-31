// CMenuManager: the menus. The statistics page is in StatPage.cpp
#include "renderer.h"
#ifdef LCS_LIBRW
#include "../extras/menuentries.h"
#endif
#include "musicmanager.h"
#include "types.h"
#include "general.h"
#include "frontend.h"
#include "game.h"
#include "main.h"
#include "camera.h"
#include "dmaudio.h"
#include "filemgr.h"
#include "font.h"
#include "hud.h"
#include "mblur.h"
#include "memorycard.h"
#include "messages.h"
#include "onscreentimer.h"
#include "pad.h"
#include "playerinfo.h"
#include "radar.h"
#include "render.h"
#include "rsl.h"
#include "stats.h"
#include "streaming.h"
#include "texlist.h"
#include "text.h"
#include "timer.h"
#include "usertracks.h"
#include "volatileram.h"
#include "world.h"
#include "worldstream.h"
#include "zones.h"

#define WIDESCREEN WIDE_LAYOUT(CMenuManager::m_PrefsUseWideScreen)
#define SCALE_X(x) (WIDESCREEN ? (x) * 0.9f : (x)) // width of a text
#define ICON_X(x) (WIDESCREEN ? (x) : (x) / 0.75f) // width of a button or of a gap
#define TEXT_WIDTH (0.54f * 0.71f) // usual size
#define TEXT_HEIGHT 0.71f
#define SCREEN_W 480.0f
#define TEXT_COLOR(alpha) CRGBA(118, 176, 220, FadeIn(alpha))
#define SHADOW_COLOR(alpha) CRGBA(0, 0, 0, FadeIn(alpha))
#define SCREEN_H 272.0f

#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))
inline int32
Max(int32 a, int32 b)
{
	return a < b ? b : a;
}
inline int32
Min(int32 a, int32 b)
{
	return a < b ? a : b;
}
inline int32
Clamp(const int32 &x, const int32 &low, const int32 &high)
{
	int32 v = x;
	if (v < low)
		v = low;
	if (v >= high)
		v = high;
	return v;
}
#define clamp(v, low, high) ((v) < (low) ? (low) : (v) > (high) ? (high) : (v))
#include "display.h"
struct UnkDeletable {
	uint8 unk_0[0x5c];
	virtual void unk_1();
	virtual void unk_2();
	virtual ~UnkDeletable();
};
static UnkDeletable *unk_3d8c28 = nil; // never set

extern uint16 gClockEventWarning;
extern uint8 gClockWarningOn; // 3d64aa, 3d64ac: Hud.cpp
class cSampleManager {
public:
	uint8 unk_0[8];
	int32 unk_8;
	void SetEffectsFadeVolume(uint8 volume);
	void SetMusicFadeVolume(uint8 volume);
};
extern cSampleManager SampleManager;
void SetScissor(int32 x, int32 y, int32 w, int32 h); // 144dc0, name ours: in the size of the PSP
void RsSetScreenOffset(int32 x, int32 y); // 100448
extern bool4 gbSplashOnScreen; // 3d505c, as in Game.cpp
extern uint8 abLegendShown[4]; // Radar.cpp
class CRestart {
public:
	static uint8 bFadeInAfterNextDeath;
}; // 3d9e0d, class in restart.h of the scripts tree
#include "genericgamestorage.h"
#include "statlines.h"
extern volatile bool gbStartNewGame; // 3d5054, name ours: read by the main loop
extern bool gMemoryStickLoadOK; // 3d5078
void DefinedState();
bool DoRslStuffBeginFrame(
	int16 topRed, int16 topGreen, int16 topBlue, int16 botRed, int16 botGreen, int16 botBlue, int16 alpha);
void DoRslStuffEndFrame(bool flip);
extern "C" int rand(); // 376540
struct z_stream {
	uint8 *next_in;
	uint32 avail_in;
	unsigned long total_in;
	uint8 *next_out;
	uint32 avail_out;
	unsigned long total_out;
	char *msg;
	void *state;
	void *zalloc, *zfree, *opaque; // 0x20
	int32 data_type;
	unsigned long adler, reserved; // long has 8 bytes: size 0x48
};
extern "C" int32 inflateInit_(z_stream *strm, const char *version, int32 stream_size);
extern "C" int32 inflate(z_stream *strm, int32 flush);
extern "C" int32 inflateEnd(z_stream *strm);
uint32 EnsureSpaceForBigFile(uint32 size); // 331e10
RslTexture *RslTextureDestroyDispList(RslTexture *texture, void *data);

float CMenuManager::m_PrefsLOD = CRenderer::ms_lodDistScale; // 3d9b34, name after Vice City; not read
CVector2D CRadar::TargetMarkerPos(0.0f, 0.0f); // 3d9b38
CMenuManager FrontEndMenuManager;
static CMenuFrame gFrame; // 634bc8, name ours

static const char *FrontendFilenames[NUM_MENUSPRITES][2] = {
	{ "Frontend_background", "" },
	{ "gta3_pause_map", "" },
	{ "head", "" },
	{ "doubleclef", "" },
	{ "kjah", "" },
	{ "rise", "" },
	{ "lips106", "" },
	{ "radiodelmundo", "" },
	{ "msx", "" },
	{ "flashback", "" },
	{ "libertyjam", "" },
	{ "libertyfree", "" },
	{ "fe_controller_new", "" },
	{ "fe_arrows_onfoot_layout1", "" },
	{ "fe_arrows_invehicle_layout1", "" },
	{ "fe_arrows_onfoot_layout2", "" },
	{ "fe_arrows_invehicle_layout2", "" },
	{ "fe_arrows_onfoot_layout3", "" },
	{ "fe_arrows_invehicle_layout3", "" },
	{ "fe_arrows_onfoot_layout4", "" },
	{ "fe_arrows_invehicle_layout4", "" },
	{ "fe_arrows_layout_right", "" },
	{ "gta3_pause_map1a", "" },
	{ "gta3_pause_map1b", "" },
	{ "gta3_pause_map1c", "" },
	{ "gta3_pause_map1d", "" },
	{ "btn_circle_PSP", "" },
	{ "btn_cross_PSP", "" },
	{ "btn_down_PSP", "" },
	{ "btn_home_PSP", "" },
	{ "btn_L_PSP", "" },
	{ "btn_left_PSP", "" },
	{ "btn_R_PSP", "" },
	{ "btn_right_PSP", "" },
	{ "btn_select_PSP", "" },
	{ "btn_square_PSP", "" },
	{ "btn_start_PSP", "" },
	{ "btn_triangle_PSP", "" },
	{ "btn_up_PSP", "" },
};

// the bar at the bottom of the picture: the words and where the direction buttons lead
static MenuBarEntry MenuBar[] = {
	// 3ca760
	{ 1, "FEH_MAP", -1, 5, 4, 2 },
	{ 2, "FEH_BRI", -1, 5, 1, 3 },
	{ 3, "FEH_LOA", -1, 6, 2, 4 },
	{ 4, "FEH_STA", -1, 7, 3, 1 },
	{ 5, "FEH_CON", 1, -1, 7, 6 },
	{ 6, "FEH_AUD", 3, -1, 5, 7 },
	{ 7, "FEH_DIS", 4, -1, 6, 5 },
	{ -1, "", -1, -1, -1, -1 },
};
static MenuBarEntry MenuBarSpanish[] = {
	// 3ca820
	{ 1, "FEH_MAP", -1, 5, 4, 2 },
	{ 2, "FEH_BRI", -1, 6, 1, 3 },
	{ 3, "FEH_LOA", -1, 7, 2, 4 },
	{ 4, "FEH_STA", -1, 7, 3, 1 },
	{ 5, "FEH_AUD", 1, -1, 7, 6 },
	{ 6, "FEH_DIS", 2, -1, 5, 7 },
	{ 7, "FEH_CON", 4, -1, 6, 5 },
	{ -1, "", -1, -1, -1, -1 },
};

// what the buttons do, beside the picture of the pad
static ControllerText ControllerTextsCar1[] = {
	// 3ca8f0
	{ 112, 92, "FEC_CWL", 1, -1 },
	{ 112, 99, "FEC_LOF", 1, -1 },
	{ 112, 118, "FEC_MOV", 1, -1 },
	{ 112, 129, "FEC_MOV", 1, -1 },
	{ 112, 140, "FEC_MOV", 1, -1 },
	{ 112, 151, "FEC_MOV", 1, -1 },
	{ 112, 162, "FEC_MOV", 1, -1 },
	{ 112, 170, "FEC_FRA", 1, -1 },
	{ 112, 185, "FEC_CAM", 1, -1 },
	{ 368, 92, "FEC_CWR", 0, -1 },
	{ 368, 99, "FEC_TAR", 0, -1 },
	{ 368, 118, "FEC_JUM", 0, -1 },
	{ 368, 129, "FEC_ENV", 0, -1 },
	{ 368, 140, "FEC_ATT", 0, -1 },
	{ 368, 151, "FEC_RUN", 0, -1 },
	{ 368, 162, "FEC_FPC", 0, -1 },
	{ 368, 170, "FEC_LB", 0, -1 },
	{ 368, 185, "FEC_PAU", 0, -1 },
	{ -1, -1, "", 1, 0 },
};
static ControllerText ControllerTextsCar2[] = {
	// 3caab8
	{ 112, 92, "FEC_CWL", 1, -1 },
	{ 112, 99, "FEC_LOF", 1, -1 },
	{ 112, 118, "FEC_NA", 1, -1 },
	{ 112, 129, "FEC_CAM", 1, -1 },
	{ 112, 140, "FEC_NA", 1, -1 },
	{ 112, 151, "FEC_CAM", 1, -1 },
	{ 112, 162, "FEC_MOV", 1, -1 },
	{ 112, 170, "FEC_FRA", 1, -1 },
	{ 112, 185, "FEC_NA", 1, -1 },
	{ 368, 92, "FEC_CWR", 0, -1 },
	{ 368, 99, "FEC_TAR", 0, -1 },
	{ 368, 118, "FEC_JUM", 0, -1 },
	{ 368, 129, "FEC_ENV", 0, -1 },
	{ 368, 140, "FEC_ATT", 0, -1 },
	{ 368, 151, "FEC_RUN", 0, -1 },
	{ 368, 162, "FEC_FPC", 0, -1 },
	{ 368, 170, "FEC_LB", 0, -1 },
	{ 368, 185, "FEC_PAU", 0, -1 },
	{ -1, -1, "", 1, 0 },
};
static ControllerText ControllerTextsFoot1[] = {
	// 3cac80
	{ 112, 92, "FEC_LL", 1, -1 },
	{ 112, 99, "FEC_RSC", 1, -1 },
	{ 112, 118, "FEC_VES", 1, -1 },
	{ 112, 129, "FEC_VES", 1, -1 },
	{ 112, 140, "FEC_VES", 1, -1 },
	{ 112, 151, "FEC_VES", 1, -1 },
	{ 112, 162, "FEC_VES", 1, -1 },
	{ 112, 170, "FEC_HOR", 1, -1 },
	{ 112, 185, "FEC_CAM", 1, -1 },
	{ 368, 92, "FEC_LR", 0, -1 },
	{ 368, 99, "FEC_HAB", 0, -1 },
	{ 368, 118, "FEC_BRA", 0, -1 },
	{ 368, 129, "FEC_EXV", 0, -1 },
	{ 368, 140, "FEC_ATT", 0, -1 },
	{ 368, 151, "FEC_ACC", 0, -1 },
	{ 368, 162, "FEC_TUC", 0, -1 },
	{ 368, 170, "FEC_SMT", 0, -1 },
	{ 368, 185, "FEC_PAU", 0, -1 },
	{ -1, -1, "", 1, -1 },
};
static ControllerText ControllerTextsFoot2[] = {
	// 3cae48
	{ 112, 92, "FEC_LL", 1, -1 },
	{ 112, 99, "FEC_HOR", 1, -1 },
	{ 112, 118, "FEC_NA", 1, -1 },
	{ 112, 129, "FEC_CAM", 1, -1 },
	{ 112, 140, "FEC_NA", 1, -1 },
	{ 112, 151, "FEC_CAM", 1, -1 },
	{ 112, 162, "FEC_VES", 1, -1 },
	{ 112, 170, "FEC_NA", 1, -1 },
	{ 112, 185, "FEC_RSC", 1, -1 },
	{ 368, 92, "FEC_LR", 0, -1 },
	{ 368, 99, "FEC_HAB", 0, -1 },
	{ 368, 118, "FEC_BRA", 0, -1 },
	{ 368, 129, "FEC_EXV", 0, -1 },
	{ 368, 140, "FEC_ATT", 0, -1 },
	{ 368, 151, "FEC_ACC", 0, -1 },
	{ 368, 162, "FEC_TUC", 0, -1 },
	{ 368, 170, "FEC_SMT", 0, -1 },
	{ 368, 185, "FEC_PAU", 0, -1 },
	{ -1, -1, "", 1, -1 },
};
static ControllerText *ControllerTexts[] = { ControllerTextsCar1, ControllerTextsFoot1, ControllerTextsCar2,
	ControllerTextsFoot2 }; // 3ca8e0: layout, in a vehicle or on foot

uint32 CMenuManager::TimeToStopPadShaking = 0;
uint8 CMenuManager::m_bLanguageChanged = 0;
uint8 CMenuManager::unk_3d8b5a = 0;
int32 CMenuManager::m_PrefsScreenOffsetX = 0;
int32 CMenuManager::m_PrefsScreenOffsetY = 0;
float CMenuManager::m_fStatsScrollSpeed = 150.0f;
float CMenuManager::m_fBriefsScrollSpeed = 0.0f;
uint8 CMenuManager::m_StatsScrollDirection = 1;
uint8 CMenuManager::m_BriefsScrollDirection = 1;
float CMenuManager::m_fBriefsScrollPos = 0.0f;
int32 CMenuManager::m_PrefsSfxVolume = 96;
int32 CMenuManager::m_PrefsMusicVolume = 80;
int8 CMenuManager::m_PrefsRadioStation = 0;
uint8 CMenuManager::unk_3d8b81 = 1;
int32 CMenuManager::m_PrefsBrightness = 288;
uint8 CMenuManager::m_PrefsShowSubtitles = 0;
uint8 CMenuManager::m_PrefsShowLegends = 1;
uint8 CMenuManager::m_PrefsUseWideScreen = 0;
uint8 CMenuManager::m_PrefsVsync = 1;
uint8 CMenuManager::m_PrefsVsyncDisp = 1;
uint8 CMenuManager::m_PrefsFrameLimiter = 1;
uint8 CMenuManager::unk_3d8b8e = 0;
uint32 CMenuManager::m_LastTimeMenuClosed = 0;
int32 CMenuManager::m_PrefsLanguage = CMenuManager::LANGUAGE_AMERICAN;
uint8 CMenuManager::mDisablePauseMenu = 0;
uint8 CMenuManager::m_bDebugMenuOn = 0;
uint8 CMenuManager::m_PrefsUseVibration = 1;
uint8 CMenuManager::m_PrefsShowHud = 1;
int32 CMenuManager::m_PrefsRadarMode = 0;
uint8 CMenuManager::m_DisplayControllerOnFoot = 0;
uint8 CMenuManager::m_bShutDownFrontEndRequested = 0;
uint8 CMenuManager::unk_3d8bae = 0;
uint8 CMenuManager::unk_3d8bb0 = 0;
int32 CMenuManager::unk_3d8bbc = 4;
int32 CMenuManager::unk_3d8bc0 = 1;
uint8 CMenuManager::m_bMapTargetSet = 0;
int32 CMenuManager::m_nMapTargetBlip = -1;
void *CMenuManager::ms_pCompressedTextures = nil;
int32 CMenuManager::m_bPauseMenuDisabled = 0;
int32 CMenuManager::unk_3d8be0 = 0;
int32 CMenuManager::unk_3d8be4 = 0;
uint8 CMenuManager::m_DisableGfxDetailOption = 0;
int32 CMenuManager::unk_3d8bec = 0;
int32 CMenuManager::unk_3d8bf0 = 0;
uint8 CMenuManager::unk_3d8c24 = 1;

CMenuScreen aScreens[NUM_MENUPAGES] = {
	/*  0 */ { "FEH_STA" },
	/*  1 */
	{ "FEH_LOA",
		{ { MENUACTION_POPUP_LOAD, "FES_LOA", 0, 58, 240, 70, MENUALIGN_CENTRE },
			{ MENUACTION_CHANGEMENU, "FES_NGA", 0, 9, 0, 0, MENUALIGN_CENTRE },
			{ MENUACTION_POPUP_DELETE, "FES_DGM", 0, 59, 0, 0, MENUALIGN_CENTRE } } },
	/*  2 */ { "FEH_BRI" },
	/*  3 */
	{ "FEH_CON",
		{ { MENUACTION_CTRLCONFIG, "FEC_CCF", 0, 3, 240, 30, MENUALIGN_RIGHT },
			{ MENUACTION_CTRLDISPLAY, "FEC_CDP", 0, 3, 240, 45, MENUALIGN_RIGHT },
			{ MENUACTION_INVERTLOOK, "FEC_ILU", 0, 3, 240, 60, MENUALIGN_RIGHT },
			{ MENUACTION_VIBRATION, "FEC_VIB", 0, 3, 240, 75, MENUALIGN_RIGHT } } },
	/*  4 */
	{ "FEH_AUD",
		{ { MENUACTION_MUSICVOLUME, "FEA_MUS", 0, 4, 240, 40, MENUALIGN_RIGHT },
			{ MENUACTION_SFXVOLUME, "FEA_SFX", 0, 4, 240, 60, MENUALIGN_RIGHT },
			{ MENUACTION_RADIO, "FEA_RSS", 0, 4, 240, 100, MENUALIGN_RIGHT } } },
	/*  5 */
	{ "FEH_DIS",
		{ { MENUACTION_BRIGHTNESS, "FED_BRI", 0, 5, 240, 40, MENUALIGN_RIGHT },
			{ MENUACTION_SUBTITLES, "FED_SUB", 0, 5, 240, 60, MENUALIGN_RIGHT },
			{ MENUACTION_WIDESCREEN, "FED_WIS", 0, 5, 240, 80, MENUALIGN_RIGHT },
			{ MENUACTION_RADARMODE, "FED_RDR", 0, 5, 240, 100, MENUALIGN_RIGHT },
			{ MENUACTION_HUD, "FED_HUD", 0, 5, 240, 120, MENUALIGN_RIGHT },
			{ MENUACTION_SCREENPOSITION, "FED_POS", 0, 5, 240, 140, MENUALIGN_CENTRE } } },
	/*  6 */
	{ "FEH_LAN",
		{ { MENUACTION_LANG_ENG, "FEL_ENG", 0, 6, 240, 60, MENUALIGN_CENTRE },
			{ MENUACTION_LANG_FRE, "FEL_FRE", 0, 6, 240, 80, MENUALIGN_CENTRE },
			{ MENUACTION_LANG_GER, "FEL_GER", 0, 6, 240, 100, MENUALIGN_CENTRE },
			{ MENUACTION_LANG_ITA, "FEL_ITA", 0, 6, 240, 120, MENUALIGN_CENTRE },
			{ MENUACTION_LANG_SPA, "FEL_SPA", 0, 6, 240, 140, MENUALIGN_CENTRE } } },
	/*  7 */ { "FEH_MAP" },
	/*  8 */ { "" },
	/*  9 */
	{ "FES_NGA",
		{ { MENUACTION_LABEL, "FESZ_QR", 0, 0, 0, 0, 0 }, { MENUACTION_NO, "FEM_NO", 0, 1, 240, 170, MENUALIGN_CENTRE },
			{ MENUACTION_NEWGAME, "FEM_YES", 0, 9, 240, 190, MENUALIGN_CENTRE } } },
	/* 10 */
	{ "FES_LGA",
		{ { MENUACTION_LABEL, "FESZ_QL", 0, 0, 0, 0, 0 }, { MENUACTION_NO, "FEM_NO", 0, 1, 240, 170, MENUALIGN_CENTRE },
			{ MENUACTION_YES, "FEM_YES", 0, 1, 240, 190, MENUALIGN_CENTRE } } },
	/* 11 */
	{ "FET_SAV",
		{ { MENUACTION_LABEL, "FET_WRN", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_OK", 0, 63, 240, 190, MENUALIGN_CENTRE } } },
	/* 12 */ { "" },
	/* 13 */
	{ "FES_RES",
		{ { MENUACTION_LABEL, "FESZ_QT", 0, 0, 0, 0, 0 }, { MENUACTION_NO, "FEM_NO", 0, 1, 240, 170, MENUALIGN_CENTRE },
			{ MENUACTION_RESTOREDEF, "FEM_YES", 0, 1, 240, 190, MENUALIGN_CENTRE } } },
	/* 14 */ { "FEH_MP" },
	/* 15 */ { "FEH_MP" },
	/* 16 */ { "FEH_MP" },
	/* 17 */
	{ "FEH_MP",
		{ { MENUACTION_LABEL, "NE_WIFI", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_OK", 0, 14, 240, 180, MENUALIGN_CENTRE } } },
	/* 18 */ { "FEH_MP" },
	/* 19 */ { "FEH_MP" },
	/* 20 */ { "FEH_MP" },
	/* 21 */ { "FEH_MP" },
	/* 22 */ { "FEH_MP" },
	/* 23 */
	{ "FEH_MP",
		{ { MENUACTION_LABEL, "SVRLOST", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_OK", 0, 14, 240, 180, MENUALIGN_CENTRE } } },
	/* 24 */
	{ "FEH_MP",
		{ { MENUACTION_LABEL, "NE_POW", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_OK", 0, 14, 240, 180, MENUALIGN_CENTRE } } },
	/* 25 */
	{ "FEH_MP",
		{ { MENUACTION_LABEL, "NOSVRS", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_OK", 0, 14, 240, 180, MENUALIGN_CENTRE } } },
	/* 26 */
	{ "FEH_MP",
		{ { MENUACTION_LABEL, "CLILOST", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_OK", 0, 14, 240, 180, MENUALIGN_CENTRE } } },
	/* 27 */
	{ "FEH_MP",
		{ { MENUACTION_LABEL, "BADTEAM", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_OK", 0, 14, 240, 180, MENUALIGN_CENTRE } } },
	/* 28 */
	{ "FET_LG",
		{ { MENUACTION_LABEL, "FESZ_QL", 0, 0, 0, 0, 0 },
			{ MENUACTION_NO, "FEM_NO", 0, 58, 240, 150, MENUALIGN_CENTRE },
			{ MENUACTION_YES, "FEM_YES", 0, 32, 240, 175, MENUALIGN_CENTRE } } },
	/* 29 */
	{ "FES_DEL",
		{ { MENUACTION_LABEL, "FESZ_QD", 0, 0, 0, 0, 0 },
			{ MENUACTION_NO, "FEM_NO", 0, 59, 240, 160, MENUALIGN_CENTRE },
			{ MENUACTION_YES, "FEM_YES", 0, 49, 240, 175, MENUALIGN_CENTRE } } },
	/* 30 */
	{ "",
		{ { MENUACTION_NOMEMCARDSAVECONFIRM2, "FEM_NO", 0, 0, 240, 160, MENUALIGN_CENTRE },
			{ MENUACTION_MEMCARDSAVECONFIRM, "FEM_YES", 0, 0, 240, 175, MENUALIGN_CENTRE } } },
	/* 31 */
	{ "",
		{ { MENUACTION_RETRYMEMCARD, "FEM_STE", 0, 0, 240, 300, MENUALIGN_CENTRE },
			{ MENUACTION_MEMCARDSAVECONFIRM, "FEM_UDY", 0, 0, 240, 325, MENUALIGN_CENTRE } } },
	/* 32 */ { "FET_LG", { { MENUACTION_NOTHING, "FELD_WR", 0, 0, 0, 0, 0 } } },
	/* 33 */ { "FES_DEL" },
	/* 34 */ { "", { { MENUACTION_MEMCARDSAVECONFIRM, "FEM_OK", 0, 0, 240, 325, MENUALIGN_CENTRE } } },
	/* 35 */
	{ "",
		{ { MENUACTION_LABEL, "", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_OK", 0, 1, 240, 175, MENUALIGN_CENTRE } } },
	/* 36 */ { "FED_DBG", { { MENUACTION_CHANGEMENU, "FEDS_TB", 0, 0, 0, 0, 0 } } },
	/* 37 */ { "FEM_MCM" },
	/* 38 */ { "FEM_MC2" },
	/* 39 */
	{ " ",
		{ { MENUACTION_LABEL, "MCDNSP", 0, 0, 0, 0, 0 },
			{ MENUACTION_RETURN, "FESZ_CA", 0, 0, 320, 175, MENUALIGN_CENTRE } } },
	/* 40 */
	{ "FET_SG",
		{ { MENUACTION_LABEL, "SLNSP", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_OK", 0, 42, 240, 175, MENUALIGN_CENTRE } } },
	/* 41 */
	{ "FET_SG",
		{ { MENUACTION_LABEL, "SLONDR", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_OK", 0, 42, 240, 175, MENUALIGN_CENTRE } } },
	/* 42 */
	{ "FET_SG",
		{ { MENUACTION_LABEL, "FES_SCG", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "GMSAVE", 0, 63, 240, 160, MENUALIGN_CENTRE },
			{ MENUACTION_RESUME, "FESZ_CA", 0, 0, 240, 175, MENUALIGN_CENTRE } } },
	/* 43 */
	{ "FET_SG",
		{ { MENUACTION_LABEL, "FES_NOC", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FESZ_CA", 0, 42, 240, 175, MENUALIGN_CENTRE } } },
	/* 44 */
	{ "FET_SG",
		{ { MENUACTION_SAVESLOT, "FEM_SL1", 2, 45, 80, 70, MENUALIGN_LEFT },
			{ MENUACTION_SAVESLOT, "FEM_SL2", 3, 45, 80, 85, MENUALIGN_LEFT },
			{ MENUACTION_SAVESLOT, "FEM_SL3", 4, 45, 80, 100, MENUALIGN_LEFT },
			{ MENUACTION_SAVESLOT, "FEM_SL4", 5, 45, 80, 115, MENUALIGN_LEFT },
			{ MENUACTION_SAVESLOT, "FEM_SL5", 6, 45, 80, 130, MENUALIGN_LEFT },
			{ MENUACTION_SAVESLOT, "FEM_SL6", 7, 45, 80, 145, MENUALIGN_LEFT },
			{ MENUACTION_SAVESLOT, "FEM_SL7", 8, 45, 80, 160, MENUALIGN_LEFT },
			{ MENUACTION_SAVESLOT, "FEM_SL8", 9, 45, 80, 175, MENUALIGN_LEFT },
			{ MENUACTION_CHANGEMENU, "FESZ_CA", 0, 42, 240, 200, MENUALIGN_CENTRE } } },
	/* 45 */
	{ "FET_SG",
		{ { MENUACTION_LABEL, "FESZ_QZ", 0, 0, 0, 0, 0 },
			{ MENUACTION_NO, "FEM_NO", 0, 44, 240, 160, MENUALIGN_CENTRE },
			{ MENUACTION_YES, "FEM_YES", 0, 47, 240, 175, MENUALIGN_CENTRE } } },
	/* 46 */
	{ "FET_SG",
		{ { MENUACTION_LABEL, "", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_OK", 0, 44, 240, 175, MENUALIGN_CENTRE } } },
	/* 47 */ { "FET_SG" },
	/* 48 */
	{ "FET_SG",
		{ { MENUACTION_LABEL, "FES_SSC", 36, 0, 0, 0, 0 },
			{ MENUACTION_RESUME, "FEM_OK", 0, 0, 240, 175, MENUALIGN_CENTRE } } },
	/* 49 */ { "FES_DEL" },
	/* 50 */
	{ "FES_DEL",
		{ { MENUACTION_LABEL, "FES_DSC", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_OK", 0, 1, 240, 175, MENUALIGN_CENTRE } } },
	/* 51 */
	{ "FET_SG",
		{ { MENUACTION_LABEL, "FEC_SVU", 0, 0, 0, 0, 0 }, { MENUACTION_CHANGEMENU, "FEC_OKK", 0, 44, 0, 0, 0 } } },
	/* 52 */ { "FET_LG", { { MENUACTION_LABEL, "FEC_SVU", 0, 0, 0, 0, 0 } } },
	/* 53 */
	{ "FET_LG",
		{ { MENUACTION_LABEL, "FEC_LUN", 0, 0, 0, 0, 0 }, { MENUACTION_CHANGEMENU, "FEDS_TB", 0, 1, 0, 0, 0 } } },
	/* 54 */
	{ "FET_SG",
		{ { MENUACTION_LABEL, "SLONNF", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_NO", 0, 42, 240, 160, MENUALIGN_CENTRE },
			{ MENUACTION_FORMATCARD, "FEM_YES", 0, 54, 240, 175, MENUALIGN_CENTRE } } },
	/* 55 */ { "FET_SAV", { { MENUACTION_LABEL, "FES_FMS", 0, 0, 0, 0, 0 } } },
	/* 56 */
	{ "FET_SG",
		{ { MENUACTION_LABEL, "FESZ_FF", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_OK", 0, 42, 240, 175, MENUALIGN_CENTRE } } },
	/* 57 */ { "FET_SG" },
	/* 58 */
	{ "FES_LOA",
		{ { MENUACTION_LABEL, "FES_LSS", 0, 0, 30, 30, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL1", 2, 0, 80, 70, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL2", 3, 0, 80, 85, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL3", 4, 0, 80, 100, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL4", 5, 0, 80, 115, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL5", 6, 0, 80, 130, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL6", 7, 0, 80, 145, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL7", 8, 0, 80, 160, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL8", 9, 0, 80, 175, MENUALIGN_LEFT },
			{ MENUACTION_CHANGEMENU, "FESZ_CA", 0, 1, 240, 200, MENUALIGN_CENTRE } } },
	/* 59 */
	{ "FES_DGM",
		{ { MENUACTION_LABEL, "FES_DSS", 0, 0, 30, 30, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL1", 2, 0, 80, 70, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL2", 3, 0, 80, 85, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL3", 4, 0, 80, 100, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL4", 5, 0, 80, 115, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL5", 6, 0, 80, 130, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL6", 7, 0, 80, 145, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL7", 8, 0, 80, 160, MENUALIGN_LEFT },
			{ MENUACTION_SLOT, "FEM_SL8", 9, 0, 80, 175, MENUALIGN_LEFT },
			{ MENUACTION_CHANGEMENU, "FESZ_CA", 0, 1, 240, 200, MENUALIGN_CENTRE } } },
	/* 60 */
	{ "FET_SG",
		{ { MENUACTION_LABEL, "", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FEM_OK", 0, 58, 240, 175, MENUALIGN_CENTRE } } },
	/* 61 */
	{ "FET_LG",
		{ { MENUACTION_LABEL, "FES_NOC", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FESZ_CA", 0, 1, 240, 175, MENUALIGN_CENTRE } } },
	/* 62 */
	{ "FES_DGM",
		{ { MENUACTION_LABEL, "FES_NOC", 0, 0, 0, 0, 0 },
			{ MENUACTION_CHANGEMENU, "FESZ_CA", 0, 1, 240, 175, MENUALIGN_CENTRE } } },
	/* 63 */ { "FET_SG" },
};

CMenuManager::CMenuManager()
{
	cVolatileRam *volatileRam = &cVolatileRam::msInstance;
	m_nHintX = 0;
	m_nHintY = 0;
	m_bHintSameLine = false;
	m_bGameNotLoaded = false;
	m_bMenuActive = false;
	m_bActivateSaveMenu = false;
	unk_47A = false;
	m_bTexturesLoaded = false;
	m_bGameRestarted = false;
	unk_480 = 0;
	unk_145 = false;
	m_nMenuFadeAlpha = 0;
	unk_460 = 0;
	unk_464 = 0;
	unk_474 = 0;
	unk_46C = 0;
	m_bSaveMenu = false;
	m_bWaitForRelease = false;
	unk_34 = -99;
	m_fMapSize = GetMinMapSize();
	m_fMapCenterX = SCREEN_W / 2.0f;
	m_fMapCenterY = 107.0f;
	m_fMapCursorX = 0.0f;
	m_fMapCursorY = 0.0f;
	m_bMapNotMoved = true;
	m_bMapZoomInitialised = false;
	m_nMapZoomTime = 0;
	unk_8 = 0;
	unk_147 = false;
	DMAudio.SetMusicMasterVolume(m_PrefsMusicVolume);
	DMAudio.SetEffectsMasterVolume(m_PrefsSfxVolume);
	volatileRam->AddCallback(MakeVolatileCallback2(&CMenuManager::SuspendHandler, this));
}

uint16 *
FindStringWithGameType(int32 type)
{
	switch (type) {
	case 1: return TheText.Get("FEN_TY1");
	case 2: return TheText.Get("FEN_TY2");
	case 3: return TheText.Get("FEN_TY3");
	case 4: return TheText.Get("FEN_TY4");
	case 5: return TheText.Get("FEN_TY5");
	case 6: return TheText.Get("FEN_TY6");
	case 7: return TheText.Get("FEN_TY7");
	case 0:
	default: return TheText.Get("FEN_TY0");
	}
}

uint16 *
FindStringWithGameMap(int32 map)
{
	switch (map) {
	case 0: return TheText.Get("FEM_MA0");
	case 1: return TheText.Get("FEM_MA1");
	case 2: return TheText.Get("FEM_MA2");
	case 3: return TheText.Get("FEM_MA3");
	case 4: return TheText.Get("FEM_MA4");
	case 5: return TheText.Get("FEM_MA5");
	case 6: return TheText.Get("FEM_MA6");
	case 7: return TheText.Get("FEM_MA7");
	default: return TheText.Get("FEM_MA0");
	}
}

void
CMenuManager::InitMenu()
{
	REPLAY(AddOwnEntries();)
	unk_4A0 = 0;
	m_bNoController = false;
	if (!m_bTexturesLoaded && cVolatileRam::msInstance.m_locked) {
		DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
		DoRslStuffEndFrame(true);
		m_bButtonSeen = false;
		m_nMenuFadeAlpha = 0;
		m_bOptionActive = false;
		m_nTextAlpha = -50;
		m_nCardMessage = 999;
		m_fMapSize = GetMinMapSize();
		m_fMapCenterX = SCREEN_W / 2.0f;
		m_fMapCenterY = 107.0f;
		m_fMapCursorX = 0.0f;
		m_fMapCursorY = 0.0f;
		m_bMapZoomInitialised = false;
		m_nMapZoomTime = 0;
		m_bMapNotMoved = true;
		CPad::StopPadsShaking();
		if (m_nCurrScreen != MENUPAGE_LOAD_SLOT && m_nCurrScreen != MENUPAGE_SAVE_WARNING && !m_bSaveMenu &&
			!m_bGameNotLoaded) {
			m_bPageActive = false;
			m_nCurrScreen = MENUPAGE_MAP;
			CPad::UpdatePads();
		}
		unk_19 = false;
		if (!m_bGameNotLoaded)
			m_nMenuBar = 1;
		unk_5B0 = 0;
		ResetFrame();
		m_PrefsRadioStation = DMAudio.GetRadioInCar();
		if (m_PrefsRadioStation < 0 || m_PrefsRadioStation >= NUM_RADIOS)
			m_PrefsRadioStation = CGeneral::GetRandomNumber() % 10;
		CFileMgr::SetDir("");
		CFileMgr::SetDir("");
		LoadAllTextures();
	}
}

int32
Inflate(void *dst, void *src, uint32 dstSize)
{
	z_stream stream;
	stream.zalloc = nil;
	stream.zfree = nil;
	stream.opaque = nil;
	inflateInit_(&stream, "1.2.2", sizeof(z_stream));
	stream.avail_out = dstSize;
	stream.avail_in = 0x1000000;
	stream.next_in = (uint8 *)src;
	stream.next_out = (uint8 *)dst;
	int32 result = inflate(&stream, 4); // Z_FINISH
	inflateEnd(&stream);
	return result;
}

struct RslRasterPS2 {
	uint8 *data;
	uint32 width : 6;
	uint32 height : 6;
	uint32 depth : 6;
	uint32 rest : 14;
}; // width and height as powers of 2
struct RslTexturePS2 {
	RslRasterPS2 *raster;
	uint8 unk_4[0x50];
};
#ifdef LCS_LIBRW
#include "gfx.h"
static void *gBackgroundMemory;
#endif
#define RASTER_SIZE(raster) ((((raster)->depth << (raster)->width) >> 3) << (raster)->height)

void
CMenuManager::LoadAllTextures()
{
	//! MAYBE: a variable of its own is needed for the match
	int32 none = -1;
	if (m_bTexturesLoaded)
		return;
	DebugPrintf("loading front end textures\n");
	unk_564 = StretchX(85.0f);
	CTimer::Stop();
	CStreaming::ImGonnaUseStreamingMemory();
	CTexListStore::PushCurrentTexList();
	int32 slot = CTexListStore::FindTexListSlot("frontend1");
	if (slot == none)
		slot = CTexListStore::AddTexListSlot("frontend1");
	uint8 *buf = (uint8 *)WorldStream.GrabFrontendMemory();
	Inflate(buf, ms_pCompressedTextures, 0x100000);
	CStreaming::ConvertTextureBufferChunk(buf, slot, false);
	CTexListStore::AddRef(slot);
	CTexListStore::SetCurrentTexList(slot);
	if (m_aFrontEndSprites[MENUSPRITE_BACKGROUND].m_pTexture == nil) {
#ifndef LCS_LIBRW
		// the background stays in memory: copy it with its raster and texture into the small heap
		RslTexturePS2 *texture = (RslTexturePS2 *)RslTextureRead(FrontendFilenames[0][0], FrontendFilenames[0][1]);
		int32 size = RASTER_SIZE(texture->raster) + 0x40 + sizeof(RslTexturePS2) + sizeof(RslRasterPS2);
		CStreaming::MakeSpaceFor(size);
		DebugPrintf("ALLOCATING FRONTEND BACKGROUND %i\n", size);
		uint8 *data = (uint8 *)cSmallHeap::msInstance.Allocate(EnsureSpaceForBigFile(size));
		uint8 *mem = data;
		memcpy(data, texture->raster->data, RASTER_SIZE(texture->raster) + 0x40);
		mem = mem + RASTER_SIZE(texture->raster);
		RslTexturePS2 *copy = (RslTexturePS2 *)(mem + 0x40);
		*copy = *texture;
		copy->raster = (RslRasterPS2 *)(mem + 0x40 + sizeof(RslTexturePS2));
		*(RslRasterPS2 *)(copy + 1) = *texture->raster;
		copy->raster->data = data;
		m_aFrontEndSprites[MENUSPRITE_BACKGROUND].m_pTexture = (RslTexture *)copy;
#else
		// the sprite holds the texture, so it outlives its list. The block of the original is taken all the same, for
		// the bookkeeping of the streaming
		RslTexture *texture = RslTextureRead(FrontendFilenames[0][0], FrontendFilenames[0][1]);
		const gfx::TextureInfo *info = gfx::GetTextureInfo(RslTextureGetRaster(texture));
		int32 size = (((info->depth << info->logWidth) >> 3) << info->logHeight) + 0x40 + 0x54 + 8;
		CStreaming::MakeSpaceFor(size);
		gBackgroundMemory = cSmallHeap::msInstance.Allocate(EnsureSpaceForBigFile(size));
		m_aFrontEndSprites[MENUSPRITE_BACKGROUND].m_pTexture = texture;
#endif
	}
	for (int32 i = 1; i < NUM_MENUSPRITES; i++)
		m_aFrontEndSprites[i].SetTexture(FrontendFilenames[i][0], FrontendFilenames[i][1]);
	CTexListStore::PopCurrentTexList();
	CStreaming::IHaveUsedStreamingMemory();
	if (m_nCurrScreen != MENUPAGE_12) {
		CStreaming::ImGonnaUseStreamingMemory();
		CTexListStore::PushCurrentTexList();
		if (CTexListStore::FindTexListSlot("frontend2") == -1)
			CTexListStore::AddTexListSlot("frontend2");
		CTexListStore::PopCurrentTexList();
		CTexListStore::PushCurrentTexList();
		CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("hud"));
		m_RadarPowerUp.SetTexture("radar_powerup");
		CTexListStore::PopCurrentTexList();
		CStreaming::IHaveUsedStreamingMemory();
	}
	CTimer::Update();
	m_bTexturesLoaded = true;
}

void
CMenuManager::UnloadTextures(bool keepBackground)
{
	if (!m_bTexturesLoaded)
		return;
	DebugPrintf("unloading front end textures\n");
	if (!keepBackground) {
		DebugPrintf("FREEING FRONTEND BACKGROUND\n");
#ifndef LCS_LIBRW
		RslTextureDestroyDispList(m_aFrontEndSprites[MENUSPRITE_BACKGROUND].m_pTexture, false);
		cSmallHeap::msInstance.Free(
			((RslTexturePS2 *)m_aFrontEndSprites[MENUSPRITE_BACKGROUND].m_pTexture)->raster->data);
#else
		m_aFrontEndSprites[MENUSPRITE_BACKGROUND].Delete();
		cSmallHeap::msInstance.Free(gBackgroundMemory);
#endif
		m_aFrontEndSprites[MENUSPRITE_BACKGROUND].m_pTexture = nil;
	}
	int32 slot = CTexListStore::FindTexListSlot("frontend1");
	for (int32 i = 1; i < NUM_MENUSPRITES; i++) {
#ifdef LCS_LIBRW
		m_aFrontEndSprites[i].Delete(); // lets go of the texture; in the original it disappears with the list
#endif
		if (m_aFrontEndSprites[i].m_pTexture)
			RslTextureDestroyDispList(m_aFrontEndSprites[i].m_pTexture, false);
		m_aFrontEndSprites[i].m_pTexture = nil;
		m_RadarPowerUp.m_pTexture = nil;
	}
	CTexListStore::RemoveRefWithoutDelete(slot);
	CTexListStore::LoadTexList(slot, nil, nil);
	slot = -1;
	int32 slot2 = CTexListStore::FindTexListSlot("frontend2");
	if (slot2 != slot && CTexListStore::GetNumRefs(slot2) > 0) {
		CTexListStore::RemoveRefWithoutDelete(slot2);
		CTexListStore::RemoveTexList(slot2, false);
	}
	if (!keepBackground) {
		if (m_nCurrScreen == MENUPAGE_12)
			ChangeScreen(MENUPAGE_NEW_GAME);
		m_bOptionActive = false;
		m_bAdjustingScreen = false;
		CUserDisplay::PlaceName.ProcessAfterFrontEndShutDown();
	}
	m_bTexturesLoaded = false;
}

void
CMenuManager::InitialiseChangedLanguageSettings()
{
	if (m_bLanguageChanged) {
		char missionText[8];
		m_bLanguageChanged = false;
		CTimer::Stop();
		TheText.GetNameOfLoadedMissionText(missionText);
		TheText.Unload();
		TheText.Load();
		if (missionText[0] != '\0')
			TheText.LoadMissionText(missionText);
		CTimer::Update();
		CGame::nastyGame = true;
		CGame::frenchGame = false;
		CGame::germanGame = false;
		switch (m_PrefsLanguage) {
		case LANGUAGE_AMERICAN: break;
		case LANGUAGE_FRENCH: CGame::frenchGame = true; break;
		case LANGUAGE_GERMAN: CGame::nastyGame = true; break;
		case LANGUAGE_ITALIAN: break;
		case LANGUAGE_SPANISH: break;
		}
	}
}

#define BLACK_SCREEN() CSprite2d::DrawRect(CRect(0.0f, 0.0f, SCREEN_W, SCREEN_H), CRGBA(0, 0, 0, 255), true)

void
CMenuManager::ProcessMemoryCard()
{
	m_bNoController = false;
	if (unk_8)
		return;
	switch (m_nCurrScreen) {
	case MENUPAGE_LOAD_NO_CARD:
		if (TheMemoryCard.PopulateSlotInfo(0)) {
			m_nMenuFadeAlpha = 0;
			m_nCurrScreen = MENUPAGE_CHOOSE_LOAD_SLOT;
			ResetFades();
			m_nCurrOption = 9;
		}
		break;
	case MENUPAGE_DELETE_NO_CARD:
		if (TheMemoryCard.PopulateSlotInfo(0)) {
			m_nMenuFadeAlpha = 0;
			m_nCurrScreen = MENUPAGE_CHOOSE_DELETE_SLOT;
			ResetFades();
			m_nCurrOption = 9;
		}
		break;
	case MENUPAGE_NO_CARD:
		if (TheMemoryCard.PopulateSlotInfo(0)) {
			m_nMenuFadeAlpha = 0;
			m_nCurrScreen = MENUPAGE_SAVE_CHECK;
			ResetFades();
			m_nCurrOption = 0;
		}
		break;
	case MENUPAGE_SAVE_CHECK:
		if (unk_3d8be4 == 0) {
			if (m_nMenuFadeAlpha != 255)
				m_nMenuFadeAlpha = 255;
			else
				unk_3d8be4 = 1;
			break;
		} else {
			unk_3d8be4 = 0;
			CheckCard();
			if (m_nCurrScreen != MENUPAGE_SAVE_CHECK)
				break;
			CheckCardSpace();
			if (m_nCurrScreen != MENUPAGE_SAVE_CHECK)
				break;
			m_nMenuFadeAlpha = 0;
			m_nCurrScreen = MENUPAGE_CHOOSE_SAVE_SLOT;
			ResetFades();
			m_nCurrOption = 0;
		}
		// fall through
	case MENUPAGE_CHOOSE_SAVE_SLOT: CheckCard(); break;
	case MENUPAGE_LOAD_SLOT_CONFIRM:
	case MENUPAGE_DELETE_SLOT_CONFIRM:
	case MENUPAGE_UNFORMATTED:
		if (!TheMemoryCard.PopulateSlotInfo(0)) {
			m_nPrevScreen = m_nCurrScreen;
			ResetFrame();
			if (m_nCurrScreen == MENUPAGE_LOAD_SLOT_CONFIRM)
				m_nCurrScreen = MENUPAGE_LOAD_NO_CARD;
			else if (m_nCurrScreen == MENUPAGE_DELETE_SLOT_CONFIRM)
				m_nCurrScreen = MENUPAGE_DELETE_NO_CARD;
			else if (m_nCurrScreen == MENUPAGE_UNFORMATTED)
				m_nCurrScreen = MENUPAGE_NO_CARD;
			m_nCurrOption = 0;
			m_nScreenChangeTime = CTimer::m_snTimeInMillisecondsPauseMode;
			m_nMenuFadeAlpha = 0;
			ResetFades();
		}
		break;
	case MENUPAGE_SAVE_OVERWRITE_CONFIRM:
		if (!TheMemoryCard.PopulateSlotInfo(0)) {
			m_nPrevScreen = m_nCurrScreen;
			ResetFrame();
			m_nCurrScreen = MENUPAGE_NO_CARD;
			m_nCurrOption = 1;
			m_nScreenChangeTime = CTimer::m_snTimeInMillisecondsPauseMode;
			m_nMenuFadeAlpha = 0;
			ResetFades();
		}
		break;
	case MENUPAGE_CHOOSE_LOAD_SLOT:
	case MENUPAGE_CHOOSE_DELETE_SLOT:
		if (m_nMenuFadeAlpha == 255) {
			int32 result = TheMemoryCard.PopulateSlotInfo(0);
			if (result == 0) {
				if (m_nSlotAction > 0) {
					m_nSlotAction = 0;
					m_nCurrOption = 9;
					ResetFrame();
				}
				m_nCardMessage = 1;
			} else if (result == 1) {
				if (m_nSlotAction > 0) {
					m_nSlotAction = 0;
					m_nCurrOption = 9;
					ResetFrame();
				}
				m_nCardMessage = 2;
			} else {
				if (m_nCurrScreen == MENUPAGE_CHOOSE_LOAD_SLOT)
					m_nSlotAction = 1;
				else if (m_nCurrScreen == MENUPAGE_CHOOSE_DELETE_SLOT)
					m_nSlotAction = 2;
				m_nCardMessage = 0;
			}
		}
		break;
	case MENUPAGE_DELETING: {
		static uint8 wasDrawn = false; // 3d8cc4: the page has to be visible first
		if (!wasDrawn) {
			if (m_nMenuFadeAlpha >= 255)
				wasDrawn = true;
			m_nScreenChangeTime = 0;
		} else if (m_nScreenChangeTime == 0) {
			if (!TheMemoryCard.IsAnyOtherSlotUsed(0, m_nCurrSaveSlot))
				TheMemoryCard.DeleteEverythingInGameRoot(0);
			else
				TheMemoryCard.DeleteSlot(m_nCurrSaveSlot);
			if (TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS) {
				TheMemoryCard.PopulateSlotInfo(0);
				m_nScreenChangeTime = CTimer::m_snTimeInMillisecondsPauseMode + 1500;
			} else {
				TheMemoryCard.PopulateSlotInfo(0);
				SetErrorScreen("FES_DEL", "FES_DEE", MENUPAGE_DELETE_FAILED);
				wasDrawn = false;
			}
		} else if (CTimer::m_snTimeInMillisecondsPauseMode >= m_nScreenChangeTime) {
			m_nPrevScreen = m_nCurrScreen;
			ResetFrame();
			ResetFades();
			m_nCurrScreen = MENUPAGE_DELETE_SUCCESSFUL;
			m_nCurrOption = 1;
			wasDrawn = false;
		}
		break;
	}
	case MENUPAGE_FORMATTING: {
		static uint8 wasDrawn = false; // 3d8cd8
		if (!wasDrawn) {
			if (m_nMenuFadeAlpha >= 255)
				wasDrawn = true;
		} else {
			CTimer::Stop();
			if (TheMemoryCard.FormatCard(0) == CMemoryCard::NO_ERR_SUCCESS) {
				m_nMenuFadeAlpha = 0;
				ResetFades();
				m_nScreenChangeTime = CTimer::m_snTimeInMillisecondsPauseMode + 1500;
				m_nCurrScreen = MENUPAGE_FORMAT_SUCCESSFUL;
				m_nCurrOption = 0;
			} else {
				TheMemoryCard.PopulateSlotInfo(0);
				SetErrorScreen("FET_SG", "FESZ_FF", MENUPAGE_SAVE_FAILED);
			}
			wasDrawn = false;
		}
		break;
	}
	case MENUPAGE_FORMAT_SUCCESSFUL:
		if (CTimer::m_snTimeInMillisecondsPauseMode >= m_nScreenChangeTime) {
			m_nPrevScreen = m_nCurrScreen;
			m_nCurrScreen = MENUPAGE_SAVE_CHECK;
			m_nScreenChangeTime = CTimer::m_snTimeInMillisecondsPauseMode;
			m_nCurrOption = 0;
			m_nMenuFadeAlpha = 0;
			ResetFades();
		}
		break;
	case MENUPAGE_SAVING_IN_PROGRESS: {
		static uint8 wasDrawn = false; // 3d8cf0
		if (!wasDrawn && TheMemoryCard.IsEnoughSpaceToSave(m_nCurrSaveSlot)) {
			if (m_nMenuFadeAlpha >= 255)
				wasDrawn = true;
		} else if (m_bBarVisible) {
			TheMemoryCard.PopulateSlotInfo(0);
			gbSplashOnScreen = true;
			TheMemoryCard.SaveSlot(m_nCurrSaveSlot);
			gbSplashOnScreen = false;
			if ((int8)TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS) {
				m_nMenuFadeAlpha = 0;
				ResetFades();
				m_nCurrOption = 0;
				m_nCurrScreen = MENUPAGE_SAVE_SUCCESSFUL;
			} else {
				TheMemoryCard.PopulateErrorMessage();
				TheMemoryCard.PopulateSlotInfo(0);
				if (TheMemoryCard.pErrorMsg == nil)
					SetErrorScreen("FET_SG", "FES_CMP", MENUPAGE_SAVE_FAILED);
				else
					SetErrorScreen("FET_SG", TheMemoryCard.pErrorMsg, MENUPAGE_SAVE_FAILED);
			}
			wasDrawn = false;
		}
		break;
	}
	case MENUPAGE_LOADING_IN_PROGRESS:
		if (CheckSlotDataValid(m_nCurrSaveSlot)) {
			ClearLoadBuffer();
			RequestFrontEndShutDown();
			DoSettingsBeforeStartingAGame();
			FrontEndMenuManager.RequestFrontEndShutDown();
			FrontEndMenuManager.m_bGameRestarted = true;
			b_FoundRecentSavedGameWantToLoad = true;
			SwitchMenuOnAndOff();
		} else {
			TheMemoryCard.PopulateSlotInfo(0);
			SetErrorScreen("FES_LOA", "FES_LCF", MENUPAGE_LOAD_FAILED);
		}
		break;
	}

	CFont::SetAlphaFade(255.0f);
	if (m_bBlackScreen)
		BLACK_SCREEN();
	else {
		if (!m_bPageActive) {
			if (m_nTextAlpha < 255)
				BLACK_SCREEN();
			else if (m_nMenuFadeAlpha < 255) { // the page before this one fades out
				int32 alpha = m_nMenuFadeAlpha;
				m_bBarVisible = false;
				m_nCurrScreen = m_nPrevScreen;
				m_nMenuFadeAlpha = 255 - alpha;
				DrawFrame();
				m_nMenuFadeAlpha = alpha;
			}
			if (!m_bSaveMenu && m_nCurrScreen != MENUPAGE_SAVE_WARNING && m_nCurrScreen != MENUPAGE_FORMAT_SUCCESSFUL) {
				if (m_PrefsLanguage != LANGUAGE_SPANISH) {
					switch (m_nMenuBar) {
					case 1: m_nCurrScreen = MENUPAGE_MAP; break;
					case 2: m_nCurrScreen = MENUPAGE_BRIEFS; break;
					case 3: m_nCurrScreen = MENUPAGE_NEW_GAME; break;
					case 4: m_nCurrScreen = MENUPAGE_STATS; break;
					case 5: m_nCurrScreen = MENUPAGE_CONTROLLER; break;
					case 6: m_nCurrScreen = MENUPAGE_SOUND; break;
					case 7: m_nCurrScreen = MENUPAGE_DISPLAY; break;
					case 8: m_nCurrScreen = MENUPAGE_MULTIPLAYER; break;
					}
				} else {
					switch (m_nMenuBar) {
					case 1: m_nCurrScreen = MENUPAGE_MAP; break;
					case 2: m_nCurrScreen = MENUPAGE_BRIEFS; break;
					case 3: m_nCurrScreen = MENUPAGE_NEW_GAME; break;
					case 4: m_nCurrScreen = MENUPAGE_STATS; break;
					case 5: m_nCurrScreen = MENUPAGE_SOUND; break;
					case 6: m_nCurrScreen = MENUPAGE_DISPLAY; break;
					case 7: m_nCurrScreen = MENUPAGE_CONTROLLER; break;
					}
				}
			}
		} else if (m_nTextAlpha < 255)
			BLACK_SCREEN();
		if (m_nCurrOption == 0 && aScreens[m_nCurrScreen].m_aEntries[0].m_Action == MENUACTION_LABEL)
			m_nCurrOption = 1;
		m_bBarVisible = true;
		DrawFrame();
	}
	DrawScreenBorder();
	m_bNoController = PrintErrorMessage(true);
	unk_346510();
}

void
CMenuManager::DrawFrame()
{
	CSprite2d::InitPerFrame();
	CFont::InitPerFrame();
	if (m_nMenuFadeAlpha == 0) {
		RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
	} else if (m_nMenuFadeAlpha >= 255) {
		m_nTextAlpha = 255;
		m_nMenuFadeAlpha = 255;
		uint8 wide = m_PrefsUseWideScreen;
		m_PrefsUseWideScreen = true;
		CSprite2d::SetScaleValues();
		if (m_nCurrScreen != MENUPAGE_MAP)
			m_aFrontEndSprites[MENUSPRITE_BACKGROUND].Draw(0.0f, 0.0f, SCREEN_W, SCREEN_H, CRGBA(255, 255, 255, 255));
		else
			BLACK_SCREEN();
		m_PrefsUseWideScreen = wide;
		CSprite2d::SetScaleValues();
		SetScissor(0, 0, 479, 224);
		if (m_nCurrScreen == MENUPAGE_MAP)
			PrintMap();
		SetScissor(0, 0, 479, 272);
	} else if (m_bBarVisible) {
		uint8 wide = m_PrefsUseWideScreen;
		m_PrefsUseWideScreen = true;
		CSprite2d::SetScaleValues();
		m_aFrontEndSprites[MENUSPRITE_BACKGROUND].Draw(0.0f, 0.0f, SCREEN_W, SCREEN_H, CRGBA(255, 255, 255, 255));
		m_PrefsUseWideScreen = wide;
		CSprite2d::SetScaleValues();
		SetScissor(0, 0, 480, 224);
		if (m_nCurrScreen == MENUPAGE_MAP)
			PrintMap();
		SetScissor(0, 0, 480, 272);
	}
	if (m_nMenuFadeAlpha < 255) {
		m_nMenuFadeAlpha += 50;
		if (m_nTextAlpha < 255) {
			m_nTextAlpha += 50;
			if (m_nTextAlpha > 255)
				m_nTextAlpha = 255;
		}
	}
	if (m_nCurrScreen != MENUPAGE_12 && m_bTexturesLoaded)
		DrawHintsInFrame();
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)1);
	RslRenderStateSet((RslRenderState)2, (void *)1);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	if (cVolatileRam::msInstance.m_locked) {
		Draw();
		if (m_nCurrScreen == MENUPAGE_MAP && m_bPageActive) {
			// the name of the place under the cross
			CZone *zone = nil;
			CVector2D radar, world;
			CVector pos;
			uint16 name[256];
			CRadar::TransformScreenSpaceToRadarPoint(
				radar, CVector2D(m_fMapCursorX + SCREEN_W / 2.0f + 1.0f, m_fMapCursorY + 112.0f), true);
			CRadar::TransformRadarPointToRealWorldSpace(world, radar);
			pos = CVector(world.x, world.y, 25.0f);
			if (gpTheZones->PointLiesWithinZone(&pos, gpTheZones->NavigationZoneArray))
				zone = gpTheZones->FindSmallestNavigationZoneForPosition(&pos, true, false);
			if (zone)
				UnicodeStrcpy(name, zone->GetTranslatedName());
			else
				UnicodeStrcpy(name, TheText.Get("CITYZON"));
			CFont::SetJustifyOff();
			CFont::SetPropOn();
			CFont::SetBackgroundOff();
			CFont::SetScale(SCALE_X(0.54f * 0.88f), 0.88f);
			CFont::SetWrapx(SCREEN_W);
			CFont::SetBackGroundOnlyTextOff();
			CFont::SetDropShadowPosition(2);
			CFont::SetDropColor(CRGBA(0, 0, 0, 255));
			CFont::SetFontStyle(FONT_BANK);
			CFont::SetColor(CRGBA(255, 255, 255, 255));
			CFont::PrintString(20.0f, 243.0f, name);
		}
		CFont::DrawFonts();
		RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
		RslRenderStateSet((RslRenderState)2, (void *)1);
	}
}

#define IS_SLOT(n) ((n) >= 2 && (n) <= 9)
#define SCREEN aScreens[m_nCurrScreen]
#define CHOSEN aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption]
#define ENTRY aScreens[m_nCurrScreen].m_aEntries[i]
#define RIGHT_TEXT_POSITION() \
	rightAlign = MENUALIGN_LEFT; \
	rightX = ENTRY.m_X + 12; \
	rightY = ENTRY.m_Y

void
CMenuManager::Draw()
{
	float y = 0.0f; // counted, but not used for anything
	CFont::SetBackgroundOff();
	CFont::SetPropOn();
	CFont::SetCentreOff();
	CFont::SetJustifyOn();
	CFont::SetBackGroundOnlyTextOn();
	CFont::SetWrapx(630.0f);
	CFont::SetRightJustifyWrap(10.0f);
	switch (m_nCurrScreen) {
	case MENUPAGE_STATS: PrintStats(); break;
	case MENUPAGE_BRIEFS: PrintBriefs(); break;
	case MENUPAGE_CHOOSE_LOAD_SLOT:
	case MENUPAGE_CHOOSE_DELETE_SLOT:
		if (m_nCardMessage != 0 && m_nMenuFadeAlpha == 255) {
			if (m_nCardMessage == 2)
				DrawMessage("FEM_NTF");
			else if (m_nCardMessage == 1)
				DrawMessage("FEM_NTH");
		}
		break;
	}
	// the title: that of the page before this one fades out
	if (m_nTextAlpha == 255 && m_nMenuFadeAlpha < 255 && aScreens[m_nPrevScreen].m_ScreenName[0] != '\0') {
		CFont::SetOutlineColor(CRGBA(0, 0, 0, 255 - m_nMenuFadeAlpha));
		CFont::SetDropShadowPosition(0);
		CFont::SetRightJustifyOff();
		CFont::SetFontStyle(FONT_HEADING);
		CFont::SetScale(SCALE_X(0.54f * 0.88f * 1.6f), 1.408f);
		CFont::SetColor(CRGBA(174, 0, 0, 255 - m_nMenuFadeAlpha));
		CFont::PrintString(20.0f, 10.0f, TheText.Get(aScreens[m_nPrevScreen].m_ScreenName));
	}
	if (SCREEN.m_ScreenName[0] != '\0' && m_nTextAlpha > 0) {
		CFont::SetOutlineColor(CRGBA(0, 0, 0, FadeIn(255)));
		CFont::SetDropShadowPosition(0);
		CFont::SetRightJustifyOff();
		CFont::SetFontStyle(FONT_HEADING);
		CFont::SetScale(SCALE_X(0.54f * 0.88f * 1.6f), 1.408f);
		CFont::SetColor(CRGBA(174, 0, 0, FadeIn(255)));
		CFont::PrintString(20.0f, 10.0f, TheText.Get(SCREEN.m_ScreenName));
	}
	CFont::SetColor(TEXT_COLOR(255));

	int32 i;
	uint16 *text;
	bool hasLabel;
	int32 rightX, rightY, rightAlign;
	int32 centreX;
	int32 startX = 320, startY = 100;
	uint32 lineHeight = 29;
	if (SCREEN.m_aEntries[0].m_Action == MENUACTION_LABEL) { // the text at the top
		switch (m_nCurrScreen) {
		case MENUPAGE_SAVE_OVERWRITE_CONFIRM:
			switch (Slots[m_nCurrSaveSlot]) {
			case 0: text = TheText.Get("FESZ_QO"); break;
			case 2: text = TheText.Get("FESZ_QZ"); break;
			default: goto usual;
			}
			break;
		case MENUPAGE_LOAD_SLOT_CONFIRM: text = TheText.Get(SCREEN.m_aEntries[0].m_EntryName); break;
		case MENUPAGE_DELETE_SLOT_CONFIRM: text = TheText.Get(SCREEN.m_aEntries[0].m_EntryName); break;
		default:
		usual:
			text = TheText.Get(SCREEN.m_aEntries[0].m_EntryName);
			break;
		}
		if (!strcmp(SCREEN.m_aEntries[0].m_EntryName, "NE_POW")) {
			int32 n = 0;
			while (text[n] != '\\' && text[n] != '\0')
				n++;
			if (text[n] == '\\')
				text[n] = 127;
		}
		CFont::SetWrapx(460.0f);
		CFont::SetRightJustifyWrap(20.0f);
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::SetScale(SCALE_X(0.54f * 0.88f), 0.88f);
		CFont::SetDropShadowPosition(0);
		CFont::SetDropColor(CRGBA(120, 64, 20, FadeIn(255)));
		CFont::SetCentreSize(435.0f);
		CFont::SetNewLineAdd(6);
		if (m_nCurrScreen == MENUPAGE_CHOOSE_LOAD_SLOT || m_nCurrScreen == MENUPAGE_CHOOSE_DELETE_SLOT) {
			if (m_nSlotAction != 0) {
				CFont::SetCentreOff();
				CFont::PrintString(20.0f, 30.0f, text);
			}
		} else {
			CFont::SetCentreOn();
			CFont::PrintString(240.0f, 60.0f, text);
		}
		CFont::SetNewLineAdd(2);
		CFont::SetCentreOff();
		CFont::SetCentreSize(480.0f);
		CFont::SetWrapx(630.0f);
		CFont::SetRightJustifyWrap(10.0f);
	}

	int8 pass = 0; // 0: the frame, 1: the texts
	CFont::SetCentreSize(640.0f);
	hasLabel = SCREEN.m_aEntries[0].m_Action == MENUACTION_LABEL;
	for (; pass < 2; pass++) {
		for (i = 0; i < NUM_MENUROWS; i++) {
			centreX = 0;
			if (IS_SLOT(ENTRY.m_SaveSlot)) {
				CFont::SetColor(SHADOW_COLOR(255));
				CFont::SetFontStyle(FONT_STANDARD);
				CFont::SetScale(SCALE_X(TEXT_WIDTH), TEXT_HEIGHT);
				CFont::SetDropShadowPosition(0);
			} else {
				CFont::SetFontStyle(FONT_STANDARD);
				CFont::SetScale(SCALE_X(TEXT_WIDTH), TEXT_HEIGHT);
				CFont::SetDropShadowPosition(0);
				CFont::SetDropColor(SHADOW_COLOR(255));
				CFont::SetColor(TEXT_COLOR(255));
			}
			switch (ENTRY.m_Align) {
			case MENUALIGN_LEFT:
				CFont::SetCentreOff();
				CFont::SetRightJustifyOff();
				break;
			case MENUALIGN_RIGHT:
				CFont::SetCentreOff();
				CFont::SetRightJustifyOn();
				break;
			case MENUALIGN_CENTRE:
			default:
				CFont::SetRightJustifyOff();
				CFont::SetCentreOn();
				break;
			}
			if (ENTRY.m_X == 0 && ENTRY.m_Y == 0) { // no position given: under the one before
				if (i == 0 || (i == 1 && hasLabel == true)) {
					ENTRY.m_X = startX;
					ENTRY.m_Y = startY;
				} else {
					ENTRY.m_X = aScreens[m_nCurrScreen].m_aEntries[i - 1].m_X;
					ENTRY.m_Y = aScreens[m_nCurrScreen].m_aEntries[i - 1].m_Y + 30;
				}
			}
			if (ENTRY.m_Action != MENUACTION_LABEL && ENTRY.m_EntryName[0] != '\0') {
				uint16 *rightText = nil;
				//! GUESS: name ours, nothing sets it; the colour that belongs to it has a place in the frame
				bool dark = false;
				if (IS_SLOT(ENTRY.m_SaveSlot)) {
					if (ENTRY.m_SaveSlot == 2)
						m_nFirstSlotRow = i;
					CFont::SetRightJustifyOff();
					text = nil;
					if (Slots[i - m_nFirstSlotRow] == 0) {
						rightX = 400;
						text = GetNameOfSavedGame(i - m_nFirstSlotRow);
						rightAlign = MENUALIGN_RIGHT;
						rightText = TheMemoryCard.GetDateAndTimeOfSavedGame(i - m_nFirstSlotRow);
						rightY = ENTRY.m_Y;
					}
					if (text == nil || text[0] == '\0') {
						CFont::SetRightJustifyOff();
						centreX = 240;
						CFont::SetCentreOn();
						sprintf(gString, "FEM_SL%d", i - m_nFirstSlotRow + 1);
						text = TheText.Get(gString);
					}
				} else
					text = TheText.Get(ENTRY.m_EntryName);

				switch (ENTRY.m_Action) { // the state of the option
				case MENUACTION_OUTPUT:
					rightText = unk_3d8b81 ? TheText.Get("FEA_ST") : TheText.Get("FEA_DTS");
					RIGHT_TEXT_POSITION();
					break;
				case MENUACTION_RADIO:
					if (!cUserTracks::Instance()->IsActive()) {
						switch (m_PrefsRadioStation) {
						case 0: rightText = TheText.Get("FEA_FM0"); break;
						case 1: rightText = TheText.Get("FEA_FM1"); break;
						case 2: rightText = TheText.Get("FEA_FM2"); break;
						case 3: rightText = TheText.Get("FEA_FM3"); break;
						case 4: rightText = TheText.Get("FEA_FM4"); break;
						case 5: rightText = TheText.Get("FEA_FM5"); break;
						case 6: rightText = TheText.Get("FEA_FM6"); break;
						case 7: rightText = TheText.Get("FEA_FM7"); break;
						case 8: rightText = TheText.Get("FEA_FM8"); break;
						case 9: rightText = TheText.Get("FEA_FM9"); break;
						default: rightText = TheText.Get("FEM_OFF"); break;
						}
					} else
						rightText = TheText.Get("FEM_OFF");
					RIGHT_TEXT_POSITION();
					break;
				case MENUACTION_SUBTITLES:
					rightText = m_PrefsShowSubtitles ? TheText.Get("FEM_ON") : TheText.Get("FEM_OFF");
					RIGHT_TEXT_POSITION();
					break;
				case MENUACTION_USERTRACKS:
					if (cUserTracks::Instance()->HasTracks()) {
						if (cUserTracks::Instance()->IsActive())
							rightText = TheText.Get("FEM_ON");
						else
							rightText = TheText.Get("FEM_OFF");
					} else
						rightText = TheText.Get("FEA_NA");
					RIGHT_TEXT_POSITION();
					break;
				case MENUACTION_WIDESCREEN:
					rightText = m_PrefsUseWideScreen ? TheText.Get("FEM_ON") : TheText.Get("FEM_OFF");
					RIGHT_TEXT_POSITION();
					break;
				case MENUACTION_CTRLCONFIG:
					switch (CPad::GetPad(0)->Mode) {
					case 0: rightText = TheText.Get("FEC_CF1"); break;
					case 1: rightText = TheText.Get("FEC_CF2"); break;
					case 3: rightText = TheText.Get("FEC_CF3"); break;
					case 4: rightText = TheText.Get("FEC_CF4"); break;
					}
					RIGHT_TEXT_POSITION();
					break;
				case MENUACTION_RADARMODE:
					switch (m_PrefsRadarMode) {
					case 0: rightText = TheText.Get("FED_RDM"); break;
					case 1: rightText = TheText.Get("FED_RDB"); break;
					case 2: rightText = TheText.Get("FEM_OFF"); break;
					}
					RIGHT_TEXT_POSITION();
					break;
				case MENUACTION_HUD:
					rightText = m_PrefsShowHud ? TheText.Get("FEM_ON") : TheText.Get("FEM_OFF");
					RIGHT_TEXT_POSITION();
					break;
				case MENUACTION_LANGUAGE:
					switch (m_PrefsLanguage) {
					case LANGUAGE_AMERICAN: rightText = TheText.Get("FEL_ENG"); break;
					case LANGUAGE_FRENCH: rightText = TheText.Get("FEL_FRE"); break;
					case LANGUAGE_GERMAN: rightText = TheText.Get("FEL_GER"); break;
					case LANGUAGE_ITALIAN: rightText = TheText.Get("FEL_ITA"); break;
					case LANGUAGE_SPANISH: rightText = TheText.Get("FEL_SPA"); break;
					}
					RIGHT_TEXT_POSITION();
					break;
				case MENUACTION_CTRLDISPLAY:
					rightText = m_DisplayControllerOnFoot ? TheText.Get("FEC_ONF") : TheText.Get("FEC_INC");
					RIGHT_TEXT_POSITION();
					break;
				case MENUACTION_VIBRATION:
					rightText = m_PrefsUseVibration ? TheText.Get("FEM_ON") : TheText.Get("FEM_OFF");
					RIGHT_TEXT_POSITION();
					break;
				case MENUACTION_INVERTLOOK:
					rightText = !CPad::bInvertLook4Pad ? TheText.Get("FEM_ON") : TheText.Get("FEM_OFF");
					RIGHT_TEXT_POSITION();
					break;
				case MENUACTION_SWAPNIPPLE:
					rightText = CPad::m_bSwapNippleAndDPad ? TheText.Get("FEC_DP") : TheText.Get("FEC_AS");
					RIGHT_TEXT_POSITION();
					break;
				case MENUACTION_FRAMESYNC:
					rightText = m_PrefsVsyncDisp ? TheText.Get("FEM_ON") : TheText.Get("FEM_OFF");
					break;
				case MENUACTION_FRAMELIMIT:
					rightText = m_PrefsFrameLimiter ? TheText.Get("FEM_ON") : TheText.Get("FEM_OFF");
					break;
				}

				REPLAY(if (uint16 *own = GetOwnChoice(ENTRY.m_Action)) {
					rightText = own;
					RIGHT_TEXT_POSITION();
				})

				if (i == m_nCurrOption && m_bPageActive && pass == 0) { // the frame around the chosen entry
					int32 left, top, right, bottom;
					float fLeft, fRight, fTop, fBottom;
					if (CFont::Details.centre) {
						left = CHOSEN.m_X - CFont::GetStringWidth(TheText.Get(CHOSEN.m_EntryName), true) * 0.5f;
						right = CHOSEN.m_X + CFont::GetStringWidth(TheText.Get(CHOSEN.m_EntryName), true) * 0.5f;
						if (left < 0)
							left = 0;
						if (right > 640)
							right = 640;
					} else if (CFont::Details.rightJustify) {
						left = CHOSEN.m_X - CFont::GetStringWidth(TheText.Get(CHOSEN.m_EntryName), true);
						right = CHOSEN.m_X;
						if (left < 0)
							left = 0;
					} else {
						left = ENTRY.m_X;
						right = CHOSEN.m_X + CFont::GetStringWidth(TheText.Get(CHOSEN.m_EntryName), true);
						if (right > 640)
							right = 640;
					}
					left -= 5;
					right += 5;
					top = CHOSEN.m_Y;
					if (m_nSlotAction > 0) {
						bottom = top + 32;
						right = 550;
					} else
						bottom = top + 23;
					switch (ENTRY.m_Action) {
					case MENUACTION_MUSICVOLUME:
						fLeft = left - 20;
						fRight = right + 10;
						fBottom = bottom + 60;
						fTop = top;
						break;
					case MENUACTION_SFXVOLUME:
						fLeft = left - 25;
						fRight = right + 40;
						fBottom = bottom + 60;
						fTop = top;
						break;
					case MENUACTION_RADIO:
						fLeft = left;
						fBottom = bottom + 30;
						fRight = right;
						fTop = top;
						break;
					case MENUACTION_OUTPUT:
						fLeft = left - 15;
						fRight = right + 15;
						fBottom = bottom + 30;
						fTop = top;
						break;
					case MENUACTION_BRIGHTNESS:
						fRight = right + 130;
						fTop = top - 18;
						fLeft = left;
						fBottom = bottom;
						break;
					case MENUACTION_SCREENPOSITION:
						fLeft = left;
						fBottom = bottom + 65;
						fRight = right;
						fTop = top;
						break;
					case MENUACTION_VIBRATION:
					case MENUACTION_INVERTLOOK:
					case MENUACTION_CTRLCONFIG:
					case MENUACTION_CTRLDISPLAY:
					case MENUACTION_SUBTITLES:
					case MENUACTION_WIDESCREEN:
					case MENUACTION_LANGUAGE:
					case MENUACTION_LEGEND:
					case MENUACTION_RADARMODE:
					case MENUACTION_HUD:
					case MENUACTION_SWAPNIPPLE: {
						float width = CFont::GetStringWidth(rightText, true);
						fLeft = left;
						fRight = right + width + 10.0f;
						fTop = top;
						fBottom = bottom;
						break;
					}
					//! GUESS: that the same is written twice follows from the choice of registers, for which of the
					//! entries is not known
					case MENUACTION_USERTRACKS: {
						float width = CFont::GetStringWidth(rightText, true);
						fLeft = left;
						fRight = right + width + 10.0f;
						fTop = top;
						fBottom = bottom;
						break;
					}
					case MENUACTION_SLOT: bottom -= 15; break;
					}
					switch (ENTRY.m_Action) {
					case MENUACTION_VIBRATION:
					case MENUACTION_INVERTLOOK:
					case MENUACTION_CTRLDISPLAY:
					case MENUACTION_SUBTITLES:
					case MENUACTION_WIDESCREEN:
					case MENUACTION_OUTPUT:
					case MENUACTION_LEGEND:
					case MENUACTION_HUD:
					case MENUACTION_SWAPNIPPLE:
					case MENUACTION_USERTRACKS:
						top = fTop;
						left = fLeft;
						right = fRight;
						bottom = fBottom;
						break;
					default:
						if (m_bOptionActive) {
							top = fTop;
							left = fLeft;
							right = fRight;
							bottom = fBottom;
						}
						break;
					}
					REPLAY(if (GetOwnChoice(ENTRY.m_Action)) right += CFont::GetStringWidth(rightText, true) + 10.0f;)
					if (m_nFrameStep == 0) {
						gFrame.Start();
						gFrame.SetTarget(left - rand() % 10, top - rand() % 7, right + rand() % 10, top - rand() % 7,
							right + rand() % 10, bottom + rand() % 7, left - rand() % 10, bottom + rand() % 7);
						gFrame.CalculateSteps();
						gFrame.Update(m_nFrameStep);
					} else if (m_nFrameStep >= 255) {
						m_nFrameStep = 255;
						gFrame.Update(255);
					} else
						gFrame.Update(m_nFrameStep);
					if (m_nFrameStep <= 255)
						m_nFrameStep += 50;
				}
				if (pass != 0) {
					if (!((m_nCurrScreen == MENUPAGE_CHOOSE_LOAD_SLOT ||
							  m_nCurrScreen == MENUPAGE_CHOOSE_DELETE_SLOT) &&
							m_nCardMessage != 0 && IS_SLOT(ENTRY.m_SaveSlot)) &&
						m_nCurrScreen != MENUPAGE_LOADING_IN_PROGRESS) {
						if (dark)
							CFont::SetColor(CRGBA(39, 59, 73, 255));
						else if (i == m_nCurrOption && m_bPageActive)
							CFont::SetColor(CRGBA(255, 255, 255, 255));
						else
							CFont::SetColor(CRGBA(118, 176, 220, 255));
						REPLAY(if (IsOwnEntryDark(ENTRY.m_Action)) CFont::SetColor(
							i == m_nCurrOption && m_bPageActive ? CRGBA(128, 128, 128, 255) : CRGBA(39, 59, 73, 255));)
						int16 textY = ENTRY.m_Y;
						int16 textX = ENTRY.m_X;
						if ((!strcasecmp(CHOSEN.m_EntryName, "FEU_YES") || !strcasecmp(CHOSEN.m_EntryName, "FEU_NO")) &&
							i == m_nCurrOption) {
							CFont::SetScale(WIDESCREEN ? 0.54f * 0.88f * 0.9f * 1.2f : 0.54f * 0.88f * 1.2f, 1.056f);
							textY -= 2;
						}
						if (centreX != 0)
							textX = centreX;
						CFont::PrintString(textX, textY, text);
					}
					if (rightText) {
						switch (rightAlign) {
						case MENUALIGN_LEFT:
							CFont::SetCentreOff();
							CFont::SetRightJustifyOff();
							break;
						case MENUALIGN_RIGHT:
							CFont::SetCentreOff();
							CFont::SetRightJustifyOn();
							break;
						case MENUALIGN_CENTRE:
						default:
							CFont::SetRightJustifyOff();
							CFont::SetCentreOn();
							break;
						}
						if (IS_SLOT(ENTRY.m_SaveSlot)) {
							CFont::SetFontStyle(FONT_STANDARD);
							CFont::SetScale(SCALE_X(TEXT_WIDTH), TEXT_HEIGHT);
						} else {
							CFont::SetFontStyle(FONT_STANDARD);
							CFont::SetScale(SCALE_X(TEXT_WIDTH), TEXT_HEIGHT);
						}
						CFont::PrintString(rightX, rightY, rightText);
					}
					bool selected = i == m_nCurrOption && m_bPageActive;
					switch (ENTRY.m_Action) {
					case MENUACTION_BRIGHTNESS:
						DrawVolumeBar(
							2, selected, 252.0f, 39.0f, 2.0f, 15.0f, 60.0f, (m_PrefsBrightness - 128.0f) / 256.0f);
						break;
					case MENUACTION_MUSICVOLUME:
						DrawVolumeBar(2, selected, 252.0f, 39.0f, 2.0f, 15.0f, 60.0f, m_PrefsMusicVolume / 128.0f);
						break;
					case MENUACTION_SFXVOLUME:
						DrawVolumeBar(2, selected, 252.0f, 59.0f, 2.0f, 15.0f, 60.0f, m_PrefsSfxVolume / 128.0f);
						break;
					}
					y += lineHeight * CFont::GetNumberLines(60.0f, y, text);
					if (m_nCurrScreen == MENUPAGE_SOUND) { // the radio stations: the chosen one is bright
						float x = 120.0f;
						CRGBA color;
						CRGBA chosen(255, 255, 255, FadeIn(255));
						CRGBA other(25, 32, 52, FadeIn(255));
						if (cUserTracks::Instance()->IsActive())
							chosen = other;
						if (m_PrefsRadioStation == RADIO_HEAD)
							color = chosen;
						else
							color = other;
						m_aFrontEndSprites[MENUSPRITE_HEADRADIO].Draw(x, 128.0f, 44.0f, 44.0f, color);
						x += 48.0f;
						if (m_PrefsRadioStation == RADIO_DOUBLE_CLEF)
							color = chosen;
						else
							color = other;
						m_aFrontEndSprites[MENUSPRITE_DOUBLECLEF].Draw(x, 128.0f, 44.0f, 44.0f, color);
						x += 48.0f;
						if (m_PrefsRadioStation == RADIO_KJAH)
							color = chosen;
						else
							color = other;
						m_aFrontEndSprites[MENUSPRITE_KJAH].Draw(x, 128.0f, 44.0f, 44.0f, color);
						x += 48.0f;
						if (m_PrefsRadioStation == RADIO_RISE_FM)
							color = chosen;
						else
							color = other;
						m_aFrontEndSprites[MENUSPRITE_RISE].Draw(x, 128.0f, 44.0f, 44.0f, color);
						x += 48.0f;
						if (m_PrefsRadioStation == RADIO_LIPS_106)
							color = chosen;
						else
							color = other;
						m_aFrontEndSprites[MENUSPRITE_LIPS].Draw(x, 128.0f, 44.0f, 44.0f, color);
						x = 120.0f;
						if (m_PrefsRadioStation == RADIO_DEL_MUNDO)
							color = chosen;
						else
							color = other;
						m_aFrontEndSprites[MENUSPRITE_RADIODELMUNDO].Draw(x, 172.0f, 44.0f, 44.0f, color);
						x += 48.0f;
						if (m_PrefsRadioStation == RADIO_MSX_98)
							color = chosen;
						else
							color = other;
						m_aFrontEndSprites[MENUSPRITE_MSX].Draw(x, 172.0f, 44.0f, 44.0f, color);
						x += 48.0f;
						if (m_PrefsRadioStation == RADIO_FLASHBACK_FM)
							color = chosen;
						else
							color = other;
						m_aFrontEndSprites[MENUSPRITE_FLASHBACK].Draw(x, 172.0f, 44.0f, 44.0f, color);
						x += 48.0f;
						if (m_PrefsRadioStation == RADIO_LIBERTY_JAM)
							color = chosen;
						else
							color = other;
						m_aFrontEndSprites[MENUSPRITE_LIBERTYJAM].Draw(x, 172.0f, 44.0f, 44.0f, color);
						x += 48.0f;
						if (m_PrefsRadioStation == RADIO_LCFR)
							color = chosen;
						else
							color = other;
						m_aFrontEndSprites[MENUSPRITE_LIBERTYFREE].Draw(x, 172.0f, 44.0f, 44.0f, color);
					}
					y += 70.0f;
				}
			}
		}
	}

	switch (m_nCurrScreen) {
	case MENUPAGE_CONTROLLER:
		DrawController();
		DrawControllerTexts(!m_DisplayControllerOnFoot);
		break;
	case MENUPAGE_SAVING_IN_PROGRESS: FrontEndMenuManager.DrawMessage("FESZ_WR"); break;
	case MENUPAGE_DELETING: FrontEndMenuManager.DrawMessage("FEDL_WR"); break;
	case MENUPAGE_FORMATTING: FrontEndMenuManager.DrawMessage("FES_CFM"); break;
	}

	// the bar at the bottom
	CFont::SetFontStyle(FONT_HEADING);
	CFont::SetDropShadowPosition(2);
	CFont::SetDropColor(CRGBA(0, 0, 0, m_nTextAlpha));
	CFont::SetColor(CRGBA(253, 179, 54, 255));
	CFont::SetCentreOff();
	CFont::SetRightJustifyOff();
	CFont::SetScale(SCALE_X(0.54f * 0.88f), 0.88f);
	if (unk_5B0 <= 255)
		unk_5B0 += 50;
	if (m_bBarVisible && !m_bSaveMenu && m_nCurrScreen != MENUPAGE_SAVE_WARNING &&
		m_nCurrScreen != MENUPAGE_FORMAT_SUCCESSFUL && !m_bPageActive) {
		SetBarScale();
		int32 x = 0;
		if (m_PrefsLanguage == LANGUAGE_SPANISH) {
			{
				int32 index = 0;
				for (int32 j = 0; j < 4; j++)
					x += DrawBarEntry(MenuBarSpanish[index++], x, 232, true);
			}
			x = (480 - x) / 2;
			{
				int32 index = 0;
				for (int32 j = 0; j < 4; j++)
					x += DrawBarEntry(MenuBarSpanish[index++], x, 232, false);
			}
			x = 0;
			{
				int32 index = 4;
				for (int32 j = 0; j < 3; j++)
					x += DrawBarEntry(MenuBarSpanish[index++], x, 249, true);
			}
			x = (480 - x) / 2;
			{
				int32 index = 4;
				for (int32 j = 0; j < 3; j++)
					x += DrawBarEntry(MenuBarSpanish[index++], x, 249, false);
			}
		} else {
			{
				int32 index = 0;
				for (int32 j = 0; j < 4; j++)
					x += DrawBarEntry(MenuBar[index++], x, 232, true);
			}
			x = (480 - x) / 2;
			{
				int32 index = 0;
				for (int32 j = 0; j < 4; j++)
					x += DrawBarEntry(MenuBar[index++], x, 232, false);
			}
			x = 0;
			{
				int32 index = 4;
				for (int32 j = 0; j < 3; j++)
					x += DrawBarEntry(MenuBar[index++], x, 249, true);
			}
			x = (480 - x) / 2;
			{
				int32 index = 4;
				for (int32 j = 0; j < 3; j++)
					x += DrawBarEntry(MenuBar[index++], x, 249, false);
			}
		}
	}
}
#undef SCREEN
#undef CHOSEN
#undef ENTRY
#undef IS_SLOT
#undef RIGHT_TEXT_POSITION

void
CMenuManager::PrintStats()
{
	static float scrollPos = 0.0f; // 3d8e58
	uint16 str[80];
	int32 numLines = ConstructStatLine(99999);
	CFont::SetFontStyle(FONT_STANDARD);
	CFont::SetPropOn();
	CFont::SetDropShadowPosition(0);
	CFont::SetScale(SCALE_X(TEXT_WIDTH), TEXT_HEIGHT);
	if (m_fStatsScrollSpeed > 0.0f) {
		if (m_StatsScrollDirection)
			scrollPos += 30.0f / m_fStatsScrollSpeed;
		else
			scrollPos -= 30.0f / m_fStatsScrollSpeed;
	}
	for (int32 i = 0; i < numLines; i++) {
		float y = i * 15.0f + 196.0f - scrollPos;
		while (y < 37.0f)
			y += (numLines + 9) * 15.0f;
		while (y > 211.0f)
			y -= (numLines + 9) * 15.0f;
		if (y > 52.0f && y < 196.0f) {
			ConstructStatLine(i);
			float alpha = 255.0f;
			if (y < 72.0f) {
				float fade = y - 52.0f;
				fade /= 20.0f;
				if (fade < 1.0f && fade > 0.0f)
					alpha = (int32)(fade * 255.0f);
				alpha = (int32)((y - 52.0f) / 20.0f * 255.0f);
			}
			if (y > 176.0f) {
				float fade = (y - 176.0f) / 20.0f;
				if (fade < 1.0f && fade > 0.0f)
					alpha = (int32)((1.0f - fade) * 255.0f);
			}
			if (alpha > 255.0f)
				alpha = 255.0f;
			int32 a = alpha;
			CFont::SetColor(CRGBA(255, 255, 255, FadeIn(a)));
			CFont::SetRightJustifyOff();
			CFont::SetDropShadowPosition(0);
			CFont::SetDropColor(CRGBA(0, 0, 0, 0));
			CFont::PrintString(21.0f, y, gUString);
			CFont::SetRightJustifyOn();
			CFont::SetDropShadowPosition(0);
			CFont::SetDropColor(SHADOW_COLOR(a));
			CFont::PrintString(460.0f, y, gUString2);
		}
	}
	// the rating
	CFont::SetCentreOff();
	CFont::SetRightJustifyOff();
	CFont::SetColor(TEXT_COLOR(255));
	CFont::SetDropShadowPosition(0);
	CFont::SetDropColor(SHADOW_COLOR(255));
	CFont::SetFontStyle(FONT_STANDARD);
	CFont::SetScale(SCALE_X(TEXT_WIDTH), TEXT_HEIGHT);
	CFont::PrintString(21.0f, 40.0f, TheText.Get("CRIMRA"));
	CFont::GetStringWidth(TheText.Get("CRIMRA"), true); // the result is not used
	sprintf(gString, "(%d)", CStats::FindCriminalRatingNumber());
	AsciiToUnicode(gString, str);
	CFont::SetColor(TEXT_COLOR(255));
	CFont::SetDropShadowPosition(0);
	CFont::SetDropColor(SHADOW_COLOR(255));
	CFont::SetRightJustifyOn();
	UnicodeStrcpy(gUString, CStats::FindCriminalRatingString());
	int32 width = CFont::GetStringWidth(str, true);
	CFont::PrintString(460.0f, 40.0f, str);
	CFont::PrintString(450 - width, 40.0f, gUString);
}

void
CMenuManager::StartNewGame()
{
	CRestart::bFadeInAfterNextDeath = false;
	DMAudio.DestroyAllGameCreatedEntities();
	DoSettingsBeforeStartingAGame();
	m_bGameNotLoaded = false;
}

void
CMenuManager::SetErrorScreen(const char *title, const char *text, int32 screen)
{
	m_nPrevScreen = m_nCurrScreen;
	ResetFrame();
	ResetFades();
	m_nCurrScreen = screen;
	m_nCurrOption = 0;
	m_nScreenChangeTime = CTimer::m_snTimeInMillisecondsPauseMode;
	strncpy(aScreens[screen].m_ScreenName, title, 8);
	strncpy(aScreens[m_nCurrScreen].m_aEntries[0].m_EntryName, text, 8);
}

#define CEIL(x) (-floorf(-(x)))

void
CMenuManager::PrintMap()
{
	gGSDevice.SetWrap(1, 1);
	m_bMenuMapActive = true;
	CRadar::InitFrontEndMap();
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
	RslRenderStateSet((RslRenderState)2, (void *)1);
	CSprite2d::DrawRect(CRect(0.0f, 0.0f, 640.0f, 400.0f), CRGBA(0, 0, 0, 255), true);
	float scale = 1.0f;
	if (!WIDESCREEN)
		scale = 0.75f;
	int32 wide = m_PrefsUseWideScreen;
	CSprite2d::SetScaleValues();
	m_aFrontEndSprites[MENUSPRITE_MAP].Draw(CRect(m_fMapCenterX - m_fMapSize, m_fMapCenterY - m_fMapSize * scale,
												m_fMapCenterX + m_fMapSize, m_fMapCenterY + m_fMapSize * scale),
		CRGBA(255, 255, 255, m_nMenuFadeAlpha));
	// the islands that cannot be reached yet are dark
	if (!CStats::CommercialPassed) {
		if (CStats::IndustrialPassed) {
			CVector2D world, radar[4], screen[4];
			world.x = -368.23f;
			world.y = -55.53f;
			CRadar::TransformRealWorldPointToRadarSpace(radar[0], world);
			CRadar::TransformRadarPointToScreenSpace(screen[0], radar[0], true);
			world.x = -368.23f;
			world.y = -1900.0f;
			CRadar::TransformRealWorldPointToRadarSpace(radar[1], world);
			CRadar::TransformRadarPointToScreenSpace(screen[1], radar[1], true);
			world.x = -1900.0f;
			world.y = -1900.0f;
			CRadar::TransformRealWorldPointToRadarSpace(radar[2], world);
			CRadar::TransformRadarPointToScreenSpace(screen[2], radar[2], true);
			world.x = -1900.0f;
			world.y = -55.53f;
			CRadar::TransformRealWorldPointToRadarSpace(radar[3], world);
			CRadar::TransformRadarPointToScreenSpace(screen[3], radar[3], true);
			CSprite2d::Draw2DPolygon(screen[1].x, screen[1].y, screen[0].x, screen[0].y, screen[2].x, screen[2].y,
				screen[3].x, screen[3].y, CRGBA(0, 0, 0, 220));
			world.x = -368.23f;
			world.y = -55.53f;
			CRadar::TransformRealWorldPointToRadarSpace(radar[0], world);
			CRadar::TransformRadarPointToScreenSpace(screen[0], radar[0], true);
			world.x = 1215.07f;
			world.y = 2002.57f;
			CRadar::TransformRealWorldPointToRadarSpace(radar[1], world);
			CRadar::TransformRadarPointToScreenSpace(screen[1], radar[1], true);
			world.x = -1900.0f;
			world.y = 2002.57f;
			CRadar::TransformRealWorldPointToRadarSpace(radar[2], world);
			CRadar::TransformRadarPointToScreenSpace(screen[2], radar[2], true);
			world.x = -1900.0f;
			world.y = -55.53f;
			CRadar::TransformRealWorldPointToRadarSpace(radar[3], world);
			CRadar::TransformRadarPointToScreenSpace(screen[3], radar[3], true);
			CSprite2d::Draw2DPolygon(screen[1].x, screen[1].y, screen[0].x, screen[0].y, screen[2].x, screen[2].y,
				screen[3].x, screen[3].y, CRGBA(0, 0, 0, 220));
		} else {
			CVector2D radar1, screen1, radar2, screen2;
			CRadar::TransformRealWorldPointToRadarSpace(radar1, CVector2D(-1900.0f, -1800.0f));
			CRadar::TransformRadarPointToScreenSpace(screen1, radar1, true);
			CRadar::TransformRealWorldPointToRadarSpace(radar2, CVector2D(671.87f, 1800.0f));
			CRadar::TransformRadarPointToScreenSpace(screen2, radar2, true);
			if (screen2.y < -300.0f)
				screen2.y = -300.0f;
			if (screen1.y > 300.0f)
				screen1.y = 300.0f;
			CSprite2d::DrawRect(CRect(screen1.x, screen1.y, screen2.x, screen2.y), CRGBA(0, 0, 0, 220), true);
		}
	}
	if (m_nCurrScreen == MENUPAGE_MAP && m_bPageActive) {
		float y = m_fMapCursorY + 112.0f;
		CSprite2d::DrawRect(CRect(0.0f, y - 1.0f, SCREEN_W, y + 1.0f), CRGBA(252, 178, 54, 150), true);
		float x = m_fMapCursorX + SCREEN_W / 2.0f;
		CSprite2d::DrawRect(CRect(x - 1.0f, 0.0f, x + 1.0f, 225.0f), CRGBA(252, 178, 54, 150), true);
	}
	m_PrefsUseWideScreen = wide;
	CSprite2d::SetScaleValues();
	if (CWorld::Players[CWorld::PlayerInFocus].m_pPed) {
		CRadar::DrawBlips();
		if (m_PrefsShowLegends) {
			CFont::SetCentreOff();
			CFont::SetRightJustifyOff();
			CFont::SetBackGroundOnlyTextOff();
			CFont::SetColor(TEXT_COLOR(255));
			CFont::SetDropShadowPosition(2);
			CFont::SetDropColor(SHADOW_COLOR(255));
			CFont::SetFontStyle(FONT_HEADING);
			CFont::SetScale(SCALE_X(TEXT_WIDTH), TEXT_HEIGHT);
			float bottom = 33.0f;
			int32 rows = CEIL((CRadar::MapLegendCounter - 1) * 0.5f);
			for (int32 i = 0; i < rows; i++)
				bottom += 16.0f;
			CSprite2d::DrawRect(CRect(20.0f, bottom + 45.0f, 460.0f, 45.0f), SHADOW_COLOR(190), true);
			CFont::SetFontStyle(FONT_STANDARD);
			CFont::SetScale(SCALE_X(TEXT_WIDTH), TEXT_HEIGHT);
			int32 x = 50, y = 70;
			int32 skipped = 0;
			CFont::SetColor(TEXT_COLOR(255));
			CFont::SetRightJustifyOff();
			CFont::SetDropShadowPosition(0);
			for (int32 i = 1; i < CRadar::MapLegendCounter; i++) {
				if (CRadar::DrawLegend(x, y, CRadar::MapLegendList[i]))
					y = y + 16.0f;
				else {
					skipped++;
					if (skipped == 2) {
						rows--;
						skipped = 0;
					}
				}
				if (i == rows) {
					x = 240;
					y = 70;
				}
			}
			memset(abLegendShown, 0, sizeof(abLegendShown));
		}
	}
	m_bMenuMapActive = false;
	CFont::SetWrapx(630.0f);
	CFont::SetRightJustifyWrap(10.0f);
}

void
CMenuManager::DrawController()
{
	CFont::SetWrapx(600.0f);
	CFont::SetRightJustifyWrap(84.0f);
	CSprite2d::mbAspectScalingEnabled = false;
	CSprite2d::SetScaleValues();
	m_aFrontEndSprites[MENUSPRITE_CONTROLLER].Draw(115.0f, 60.0f, 250.0f, 190.0f, CRGBA(255, 255, 255, FadeIn(255)));
	CSprite2d::mbAspectScalingEnabled = true;
	CSprite2d::SetScaleValues();
	float lineY = 99.0f;
	if (!m_DisplayControllerOnFoot) {
		CSprite2d::DrawRect(CRect(185.0f, lineY - 1.0f, 291.0f, lineY), CRGBA(255, 255, 255, 255), true);
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::SetDropShadowPosition(0);
		CFont::SetScale(WIDESCREEN ? 0.54f * 0.71f / 0.75f * 0.75f * 0.7f : 0.54f * 0.71f * 0.7f, 0.71f * 0.7f);
		CFont::SetColor(CRGBA(255, 255, 255, 255));
		CFont::SetWrapx(635.0f);
		CFont::SetJustifyOff();
		CFont::SetRightJustifyOff();
		CFont::SetCentreOn();
		CFont::PrintString(240.0f, lineY, TheText.Get("FEC_LB"));
	}
}

void
CMenuManager::CheckCard()
{
	int32 result = TheMemoryCard.PopulateSlotInfo(0);
	switch (result) {
	case 0:
		m_nMenuFadeAlpha = 0;
		ResetFades();
		m_nPrevScreen = m_nCurrScreen;
		m_nCurrScreen = MENUPAGE_NO_CARD;
		m_nCurrOption = 0;
		break;
	case 1:
		if (TheMemoryCard.CheckCardFormatted(0) == 1) {
			m_nMenuFadeAlpha = 0;
			ResetFades();
			m_nPrevScreen = m_nCurrScreen;
			m_nCurrScreen = MENUPAGE_UNFORMATTED;
			m_nCurrOption = 0;
		}
		break;
	}
}

void
CMenuManager::CheckCardSpace()
{
	switch (TheMemoryCard.CheckCardStateAtGameStartUp(0)) {
	case CMemoryCard::MCSTATE_NEED_200KB:
		m_nMenuFadeAlpha = 0;
		ResetFades();
		m_nPrevScreen = m_nCurrScreen;
		m_nCurrScreen = MENUPAGE_NO_SPACE;
		m_nCurrOption = 0;
		break;
	case CMemoryCard::MCSTATE_NEED_500KB:
		m_nMenuFadeAlpha = 0;
		ResetFades();
		m_nPrevScreen = m_nCurrScreen;
		m_nCurrScreen = MENUPAGE_NO_ROOTDIR;
		m_nCurrOption = 0;
		break;
	}
}

void
CMenuManager::PrintBriefs()
{
	int32 numLines[NUMPREVIOUSBRIEFS];
	int32 numBriefs = 0;
	int32 moreLines = 0; // lines after the first of each text
	int32 linesAbove = 0;
	int32 i;
	CFont::SetWrapx(460.0f);
	CFont::SetRightJustifyWrap(20.0f);
	CFont::SetFontStyle(FONT_STANDARD);
	CFont::SetPropOn();
	CFont::SetDropShadowPosition(0);
	CFont::SetScale(SCALE_X(TEXT_WIDTH), TEXT_HEIGHT);
	int32 *lines = numLines;
	for (i = 0; i < NUMPREVIOUSBRIEFS; lines++, i++) {
		if (CMessages::PreviousBriefs[i].m_pText) {
			numBriefs++;
			CMessages::InsertNumberInString(CMessages::PreviousBriefs[i].m_pText,
				CMessages::PreviousBriefs[i].m_nNumber[0], CMessages::PreviousBriefs[i].m_nNumber[1],
				CMessages::PreviousBriefs[i].m_nNumber[2], CMessages::PreviousBriefs[i].m_nNumber[3],
				CMessages::PreviousBriefs[i].m_nNumber[4], CMessages::PreviousBriefs[i].m_nNumber[5], gUString);
			CMessages::InsertStringInString(gUString, CMessages::PreviousBriefs[i].m_pString);
			CMessages::InsertPlayerControlKeysInString(gUString);
			*lines = CFont::GetNumberLines(20.0f, 210.0f, gUString);
			moreLines += -1 + *lines;
		}
	}
	if (m_fBriefsScrollSpeed > 0.0f) {
		if (m_BriefsScrollDirection)
			m_fBriefsScrollPos += 30.0f / m_fBriefsScrollSpeed;
		else
			m_fBriefsScrollPos -= 30.0f / m_fBriefsScrollSpeed;
	}
	for (i = 0; i < NUMPREVIOUSBRIEFS; i++) {
		if (CMessages::PreviousBriefs[i].m_pText)
			linesAbove += -1 + numLines[i];
		float y = 206.0f - (i + 1) * 20.0f - linesAbove * 11.0f + m_fBriefsScrollPos;
		while (y < 12.0f)
			y += (numBriefs + 8) * 20.0f + moreLines * 11.0f;
		while (y > 226.0f)
			y -= (numBriefs + 8) * 20.0f + moreLines * 11.0f;
		if (y > 32.0f && y + (numLines[i] - 1) * 11.0f < 206.0f) {
			float alpha = 255.0f;
			if (y < 52.0f) {
				float fade = y - 32.0f;
				fade /= 20.0f;
				if (fade < 1.0f && fade > 0.0f)
					alpha = fade * 255.0f;
				alpha = (int32)((y - 32.0f) / 20.0f * 255.0f);
			}
			float bottom = y + (numLines[i] - 1) * 11.0f;
			if (bottom > 186.0f) {
				float fade = (bottom - 186.0f) / 20.0f;
				if (fade < 1.0f && fade > 0.0f)
					alpha = (int32)((1.0f - fade) * 255.0f);
			}
			if (alpha > 255.0f)
				alpha = 255.0f;
			if (CMessages::PreviousBriefs[i].m_pText) {
				CMessages::InsertNumberInString(CMessages::PreviousBriefs[i].m_pText,
					CMessages::PreviousBriefs[i].m_nNumber[0], CMessages::PreviousBriefs[i].m_nNumber[1],
					CMessages::PreviousBriefs[i].m_nNumber[2], CMessages::PreviousBriefs[i].m_nNumber[3],
					CMessages::PreviousBriefs[i].m_nNumber[4], CMessages::PreviousBriefs[i].m_nNumber[5], gUString);
				CMessages::InsertStringInString(gUString, CMessages::PreviousBriefs[i].m_pString);
				CMessages::InsertPlayerControlKeysInString(gUString);
				int32 a = alpha;
				CFont::SetColor(CRGBA(255, 255, 255, FadeIn(a)));
				CFont::SetRightJustifyOff();
				CFont::SetDropShadowPosition(0);
				CFont::SetDropColor(SHADOW_COLOR(a));
				CFont::PrintString(20.0f, y, gUString);
				CFont::DrawFonts();
				CFont::SetColor(CRGBA(255, 255, 255, FadeIn(255)));
			}
		}
	}
	CFont::SetWrapx(630.0f);
	CFont::SetRightJustifyWrap(10.0f);
}

// the check of the memory card when the game is started
void
CMenuManager::CheckMemoryCard(bool noCheck)
{
	const char *message = nil;
	unk_3d8b5a = false;
	CFont::SetAlphaFade(255.0f);
	DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
	CRect rect(0.0f, 0.0f, 640.0f, 448.0f); // these two are not used
	CRGBA color(255, 255, 255, 255);
	CSprite2d::DrawRect(CRect(0.0f, 0.0f, 640.0f, 448.0f), CRGBA(0, 0, 0, 255), true);
	m_nMenuFadeAlpha = 255;
	if (!noCheck)
		DrawMessage("MCDNCK");
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)1);
	CFont::DrawFonts();
	DoRslStuffEndFrame(true);
	if (!noCheck) {
		switch (TheMemoryCard.CheckCardStateAtGameStartUp(0)) {
		case CMemoryCard::MCSTATE_NOCARD:
			message = "MCDNSP";
			m_nCurrScreen = MENUPAGE_NO_MEMORY_CARD;
			m_nMenuFadeAlpha = 255;
			m_nTextAlpha = 255;
			m_bPageActive = true;
			m_nCurrOption = 0;
			m_nFrameStep = 0;
			break;
		case CMemoryCard::MCSTATE_NEED_500KB:
			message = "MCGNDP";
			m_nCurrScreen = MENUPAGE_NO_MEMORY_CARD;
			m_nMenuFadeAlpha = 255;
			m_nTextAlpha = 255;
			m_bPageActive = true;
			m_nCurrOption = 0;
			m_nFrameStep = 0;
			break;
		case CMemoryCard::MCSTATE_NEED_200KB:
			message = "MCGNSP";
			m_nCurrScreen = MENUPAGE_NO_MEMORY_CARD;
			m_nMenuFadeAlpha = 255;
			m_nTextAlpha = 255;
			m_bPageActive = true;
			m_nCurrOption = 0;
			m_nFrameStep = 0;
			break;
		case CMemoryCard::MCSTATE_OK: return;
		}
	} else {
		m_nCurrScreen = MENUPAGE_NO_MEMORY_CARD;
		m_nMenuFadeAlpha = 255;
		m_nTextAlpha = 255;
		m_bPageActive = true;
		m_nCurrOption = 0;
		m_nFrameStep = 0;
	}
	CTimer::Initialise();
	CTimer::StartUserPause();
	m_nMemCardAnswer = 0;
	unk_3d8b5a = false;
	static int32 noController = false; // 3d8ea8: the message about the missing pad is shown
	static int32 noControllerTime = 0; // 3d8eac
	static int32 messageDelay = 0; // 3d8eb0
	static uint32 checkCounter = 0; // 3d8eb4
	static int32 lastState = 4; // 3d8eb8
	while (true) {
		CPad::UpdatePads();
		if (++checkCounter > 30 || m_nMemCardAnswer == 2) {
			uint32 state = TheMemoryCard.CheckCardStateAtGameStartUp(0);
			checkCounter = 0;
			if (lastState != state) {
				m_nCurrOption = 0;
				lastState = state;
			}
			switch (state) {
			case CMemoryCard::MCSTATE_OK:
				unk_3d8b5a = true;
				message = nil;
				break;
			case CMemoryCard::MCSTATE_NOCARD: message = "MCDNSP"; break;
			case CMemoryCard::MCSTATE_NEED_500KB: message = "MCGNDP"; break;
			case CMemoryCard::MCSTATE_NEED_200KB: message = "MCGNSP"; break;
			}
			m_nMemCardAnswer = 0;
		}
		DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
		RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
		CRect rect(0.0f, 0.0f, 640.0f, 448.0f); // not used
		CRGBA color(255, 255, 255, 255);
		CSprite2d::DrawRect(CRect(0.0f, 0.0f, 640.0f, 448.0f), CRGBA(0, 0, 0, 255), true);
		if (m_nFrameStep == 255) {
			if (m_nTextAlpha != 255)
				m_nTextAlpha = 0;
			else
				m_nTextAlpha = 255;
		}
		if (CPad::bDisplayNoControllerMessage || CPad::bObsoleteControllerMessage || noController) {
			if (CPad::bDisplayNoControllerMessage || CPad::bObsoleteControllerMessage)
				noControllerTime = 70;
			if (noController) {
				if (--noControllerTime <= 0) {
					noController = false;
					m_nMemCardAnswer = 2;
					unk_3d8b5a = false;
				}
			} else {
				noController = true;
				noControllerTime = 70;
			}
			CSprite2d::DrawRect(CRect(0.0f, 96.0f, SCREEN_W, 176.0f), CRGBA(50, 50, 50, 210), true);
			CFont::SetScale(SCALE_X(TEXT_WIDTH), TEXT_HEIGHT);
			CFont::SetJustifyOff();
			CFont::SetBackgroundOff();
			CFont::SetCentreSize(430.0f);
			CFont::SetCentreOn();
			CFont::SetPropOn();
			CFont::SetColor(CRGBA(255, 255, 200, 200));
			CFont::SetFontStyle(FONT_STANDARD);
			CFont::PrintString(240.0f, 116.0f, TheText.Get("NOCONT"));
			CFont::DrawFonts();
			m_nCurrOption = 0;
		} else {
			ProcessButtonPresses();
			if (m_nMemCardAnswer == 2)
				messageDelay = 5;
			else if (messageDelay)
				messageDelay--;
			if (messageDelay == 0 && message) {
				Draw();
				DrawHintsInFrame();
				DrawMessage(message);
			}
		}
		RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)1);
		CFont::DrawFonts();
		DoRslStuffEndFrame(true);
		if (!CPad::bDisplayNoControllerMessage && !CPad::bObsoleteControllerMessage && !noController &&
			(m_nMemCardAnswer == 1 || unk_3d8b5a))
			break;
	}
	DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
	DoRslStuffEndFrame(true);
	DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
	DoRslStuffEndFrame(true);
	CTimer::EndUserPause();
	CTimer::Stop();
	m_nMemCardAnswer = 0;
}

bool
CMenuManager::PrintErrorMessage(uint8 wait)
{
	static uint8 show = false; // 3d8ec7
	static uint32 lastTime = 2000; // 3d8ec8
	bool change = false;
	if (m_bPauseMenuDisabled)
		return false;
	if (wait) {
		// the message appears at once and goes away after two seconds
		if (CPad::bDisplayNoControllerMessage || CPad::bObsoleteControllerMessage) {
			change = true;
			lastTime = CTimer::m_snTimeInMillisecondsPauseMode;
		} else if (CTimer::m_snTimeInMillisecondsPauseMode - lastTime > 2000) {
			lastTime = CTimer::m_snTimeInMillisecondsPauseMode;
			change = true;
		}
	} else
		change = true;
	if (change) {
		if (CPad::bDisplayNoControllerMessage || CPad::bObsoleteControllerMessage)
			show = true;
		else
			show = false;
	}
	if (show) {
		CSprite2d::DrawRect(CRect(0.0f, 96.0f, SCREEN_W, 176.0f), CRGBA(50, 50, 50, 210), true);
		CFont::SetScale(SCALE_X(TEXT_WIDTH), TEXT_HEIGHT);
		CFont::SetJustifyOff();
		CFont::SetBackgroundOff();
		CFont::SetCentreSize(430.0f);
		CFont::SetCentreOn();
		CFont::SetPropOn();
		CFont::SetColor(CRGBA(255, 255, 200, 200));
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::PrintString(240.0f, 116.0f, TheText.Get("NOCONT"));
		CFont::DrawFonts();
	}
	return show;
}

float
CMenuManager::GetZoomStep(float t) // 1 to 0, slow at both ends
{
	float sq = t * t;
	float cube = sq * t;
	return 1.0f - (2.0f * cube - 3.0f * sq + 1.0f);
}

#define CROSS_HAIR CVector2D(m_fMapCursorX + SCREEN_W / 2.0f + 1.0f, m_fMapCursorY + 112.0f) // on the screen

void
CMenuManager::Process()
{
	unk_343990();
	if (m_bNoController)
		return;
	if (m_nCurrOption < m_nFirstSlotRow)
		m_nSlotAction = 0;
	m_bMenuStateChanged = false;
	m_bWantToRestart = false;
	InitialiseChangedLanguageSettings();
	SwitchMenuOnAndOff();
	if (m_bMenuActive) {
		SampleManager.unk_8 = 0;
		InitMenu();
		if (m_bButtonSeen) {
			SampleManager.SetEffectsFadeVolume(127);
			SampleManager.SetMusicFadeVolume(127);
		}
		if (m_bAdjustingScreen) {
			if ((CPad::GetPad(0)->NewState.DPadRight || CPad::GetPad(0)->GetAnalogueLeftRight() > 0) &&
				m_PrefsScreenOffsetX < 50)
				m_PrefsScreenOffsetX++;
			if ((CPad::GetPad(0)->NewState.DPadLeft || CPad::GetPad(0)->GetAnalogueLeftRight() < 0) &&
				m_PrefsScreenOffsetX > -50)
				m_PrefsScreenOffsetX--;
			if ((CPad::GetPad(0)->NewState.DPadDown || CPad::GetPad(0)->GetAnalogueUpDown() > 0) &&
				m_PrefsScreenOffsetY < 50)
				m_PrefsScreenOffsetY++;
			if ((CPad::GetPad(0)->NewState.DPadUp || CPad::GetPad(0)->GetAnalogueUpDown() < 0) &&
				m_PrefsScreenOffsetY > -50)
				m_PrefsScreenOffsetY--;
			RsSetScreenOffset(m_PrefsScreenOffsetX, m_PrefsScreenOffsetY);
			ProcessButtonPresses();
		} else if (m_nCurrScreen == MENUPAGE_MAP && m_bPageActive) {
			int32 centreX = 240;
			int32 centreY = 114;
			bool zoomOut = false, zoomIn = false;
			static CVector2D zoomStart(0.0f, 0.0f); // 3d9b28: the place under the cross when the map was opened
			if (!m_bMapZoomInitialised) {
				if (FindPlayerPed())
					m_nMapZoomTime = CTimer::m_snTimeInMillisecondsPauseMode;
				m_bMapZoomInitialised = true;
				CVector2D radar;
				CRadar::TransformScreenSpaceToRadarPoint(radar, CROSS_HAIR, true);
				CRadar::TransformRadarPointToRealWorldSpace(zoomStart, radar);
			}
			CVector2D player(0.0f, 0.0f); // on the screen; not used afterwards
			if (FindPlayerPed()) {
				CVector2D radar;
				CRadar::TransformRealWorldPointToRadarSpace(radar,
					CVector2D(FindPlayerCentreOfWorld_NoSniperShift().x, FindPlayerCentreOfWorld_NoSniperShift().y));
				CRadar::TransformRadarPointToScreenSpace(player, radar, true);
			}
			CVector2D move(0.0f, 0.0f);
			float zoomStep = move.x;
			CVector2D radar, point;
			if (m_nMapZoomTime && CTimer::m_snTimeInMillisecondsPauseMode < m_nMapZoomTime + 1200) {
				// the map slides from the first place to the player
				uint32 start = CTimer::m_snTimeInMillisecondsPauseMode - 1200;
				float t = 1.0f - GetZoomStep((m_nMapZoomTime - start) / 1200.0f);
				if (400.0f < m_fMapSize)
					zoomOut = true;
				else if (400.0f > m_fMapSize)
					zoomIn = true;
				CRadar::TransformScreenSpaceToRadarPoint(radar, CROSS_HAIR, false);
				CRadar::TransformRadarPointToRealWorldSpace(point, radar);
				CVector2D target = zoomStart + t * (CVector2D(FindPlayerCentreOfWorld_NoSniperShift()) - zoomStart);
				CVector2D radar2, screen;
				CRadar::TransformRealWorldPointToRadarSpace(radar2, target);
				CRadar::TransformRadarPointToScreenSpace(screen, radar2, true);
				move = screen - CROSS_HAIR;
				zoomStep = (400 - GetMinMapSize()) * t + GetMinMapSize() - m_fMapSize;
			}
			if (CPad::GetPad(0)->GetCrossJustDown_())
				m_PrefsShowLegends = !m_PrefsShowLegends;
			if (CPad::GetPad(0)->GetSquareJustDown()) {
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_STARTING, 0);
				if (m_bMapTargetSet) {
					m_bMapTargetSet = false;
					CRadar::ClearBlip(m_nMapTargetBlip);
					m_nMapTargetBlip = 0;
				} else {
					CRadar::TransformScreenSpaceToRadarPoint(radar, CROSS_HAIR, true);
					CRadar::TransformRadarPointToRealWorldSpace(point, radar);
					CRadar::TargetMarkerPos = point;
					m_nMapTargetBlip = CRadar::SetTargetBlip(CVector(point.x, point.y, 0.0f));
					if (m_nMapTargetBlip)
						m_bMapTargetSet = true;
				}
			}
			if ((CPad::GetPad(0)->NewState.RightShoulder1 && !CPad::GetPad(0)->NewState.LeftShoulder1 && !zoomOut) ||
				zoomIn) {
				float step = 8.0f;
				if (zoomIn)
					step = zoomStep;
				if ((m_fMapSize + step) * GetMapScaleY() < 450.0f) {
					bool movedX = false, movedY = false;
					CRadar::TransformScreenSpaceToRadarPoint(radar, CROSS_HAIR, false);
					m_fMapSize += step;
					float minX = centreX - (m_fMapSize - 130.0f);
					float maxX = centreX + (m_fMapSize - 130.0f);
					float minY = centreY - (m_fMapSize * GetMapScaleY() - 130.0f);
					float maxY = centreY + (m_fMapSize * GetMapScaleY() - 130.0f);
					if (m_fMapCursorY != 0.0f) {
						if (m_fMapCursorY < 0.0f)
							m_fMapCenterY = maxY;
						else
							m_fMapCenterY = minY;
						movedY = true;
					} else {
						if (m_fMapCenterY > centreY || m_fMapCenterY < centreY)
							m_fMapCenterY = centreY + (m_fMapCenterY - centreY) * ((m_fMapSize + 8.0f) / m_fMapSize);
					}
					if (m_fMapCursorX != 0.0f) {
						if (m_fMapCursorX < 0.0f)
							m_fMapCenterX = maxX;
						else
							m_fMapCenterX = minX;
						movedX = true;
					} else {
						if (m_fMapCenterX > centreX || m_fMapCenterX < centreX)
							m_fMapCenterX = centreX + (m_fMapCenterX - centreX) * ((m_fMapSize + 8.0f) / m_fMapSize);
					}
					// keep the cross on the same place
					CRadar::TransformRadarPointToScreenSpace(point, radar, false);
					float newX = point.x - 241.0f;
					float newY = point.y - 112.0f;
					if ((m_fMapCursorX >= 0.0f && newX < 0.0f) || (m_fMapCursorX <= 0.0f && newX > 0.0f))
						m_fMapCursorX = 0.0f;
					else if (movedX)
						m_fMapCursorX = newX;
					if ((m_fMapCursorY >= 0.0f && newY < 0.0f) || (m_fMapCursorY <= 0.0f && newY > 0.0f))
						m_fMapCursorY = 0.0f;
					else if (movedY)
						m_fMapCursorY = newY;
					m_fMapCursorY = Min(Max(m_fMapCursorY, -111.0f), 112.0f);
					m_fMapCursorX = Min(Max(m_fMapCursorX, -239.0f), 239.0f);
				}
			}
			if ((CPad::GetPad(0)->NewState.LeftShoulder1 && !CPad::GetPad(0)->NewState.RightShoulder1 && !zoomIn) ||
				zoomOut) {
				float step = -8.0f;
				if (zoomOut)
					step = zoomStep;
				if (m_fMapSize * GetMapScaleY() > 130.0f) {
					bool movedX = false, movedY = false;
					CRadar::TransformScreenSpaceToRadarPoint(radar, CROSS_HAIR, false);
					m_fMapSize += step;
					float minX = centreX - (m_fMapSize - 130.0f);
					float maxX = centreX + (m_fMapSize - 130.0f);
					float minY = centreY - (m_fMapSize * GetMapScaleY() - 130.0f);
					float maxY = centreY + (m_fMapSize * GetMapScaleY() - 130.0f);
					if (m_fMapCursorY != 0.0f) {
						if (m_fMapCursorY < 0.0f)
							m_fMapCenterY = maxY;
						else
							m_fMapCenterY = minY;
						movedY = true;
					} else {
						if (m_fMapCenterY > centreY || m_fMapCenterY < centreY)
							m_fMapCenterY = centreY + (m_fMapCenterY - centreY) * ((m_fMapSize - 8.0f) / m_fMapSize);
						if (m_fMapCenterY > maxY || m_fMapCenterY < minY) {
							m_fMapCenterY = Min(Max(m_fMapCenterY, minY), maxY);
							movedY = true;
						}
					}
					if (m_fMapCursorX != 0.0f) {
						if (m_fMapCursorX < 0.0f)
							m_fMapCenterX = maxX;
						else
							m_fMapCenterX = minX;
						movedX = true;
					} else {
						if (m_fMapCenterX > centreX || m_fMapCenterX < centreX)
							m_fMapCenterX = centreX + (m_fMapCenterX - centreX) * ((m_fMapSize - 8.0f) / m_fMapSize);
						if (m_fMapCenterX > maxX || m_fMapCenterX < minX) {
							m_fMapCenterX = Min(Max(m_fMapCenterX, minX), maxX);
							movedX = true;
						}
					}
					// keep the cross on the same place
					CRadar::TransformRadarPointToScreenSpace(point, radar, false);
					float newX = point.x - 241.0f;
					float newY = point.y - 112.0f;
					if ((m_fMapCursorX > 0.0f && newX < 0.0f) || (m_fMapCursorX < 0.0f && newX > 0.0f))
						m_fMapCursorX = 0.0f;
					else if (movedX)
						m_fMapCursorX = newX;
					if ((m_fMapCursorY > 0.0f && newY < 0.0f) || (m_fMapCursorY < 0.0f && newY > 0.0f))
						m_fMapCursorY = 0.0f;
					else if (movedY)
						m_fMapCursorY = newY;
					m_fMapCursorY = Min(Max(m_fMapCursorY, -111.0f), 112.0f);
					m_fMapCursorX = Min(Max(m_fMapCursorX, -239.0f), 239.0f);
				}
			}
			// move the map until its end is reached, then the cross
			bool moved = false;
			float speed;
			if (((CPad::GetPad(0)->GetDPadUp() || CPad::GetPad(0)->GetAnalogueUpDown() < 0) && move.y <= 0.0f) ||
				move.y < 0.0f) {
				if (move.y < 0.0f)
					speed = -move.y;
				else {
					if (CPad::GetPad(0)->GetDPadUp())
						speed = 4.0f;
					if (CPad::GetPad(0)->GetAnalogueUpDown() < 0) // the stick counts more
						speed = CPad::GetPad(0)->GetAnalogueUpDown() / -16.0f;
				}
				moved = true;
				float limit = centreY + (m_fMapSize * GetMapScaleY() - 130.0f);
				float pos = m_fMapCursorY;
				if (pos == 0.0f) {
					if (m_fMapCenterY < limit)
						m_fMapCenterY += speed;
					else
						m_fMapCursorY = Max(pos - speed, -111.0f);
				} else {
					float newPos = pos - speed;
					if (pos > 0.0f && newPos < 0.0f && m_fMapSize > 130.0f)
						m_fMapCursorY = 0.0f;
					else
						m_fMapCursorY = Max(newPos, -111.0f);
				}
			}
			if (((CPad::GetPad(0)->GetDPadDown() || CPad::GetPad(0)->GetAnalogueUpDown() > 0) && move.y >= 0.0f) ||
				move.y > 0.0f) {
				if (move.y > 0.0f)
					speed = move.y;
				else {
					if (CPad::GetPad(0)->GetDPadDown())
						speed = 4.0f;
					if (CPad::GetPad(0)->GetAnalogueUpDown() > 0) // the stick counts more
						speed = CPad::GetPad(0)->GetAnalogueUpDown() / 16.0f;
				}
				moved = true;
				float limit = centreY - (m_fMapSize * GetMapScaleY() - 130.0f);
				float pos = m_fMapCursorY;
				if (pos == 0.0f) {
					if (m_fMapCenterY > limit)
						m_fMapCenterY -= speed;
					else
						m_fMapCursorY = Min(pos + speed, 112.0f);
				} else {
					float newPos = pos + speed;
					if (pos < 0.0f && newPos > 0.0f && m_fMapSize > 130.0f)
						m_fMapCursorY = 0.0f;
					else
						m_fMapCursorY = Min(newPos, 112.0f);
				}
			}
			if (((CPad::GetPad(0)->GetDPadLeft() || CPad::GetPad(0)->GetAnalogueLeftRight() < 0) && move.x <= 0.0f) ||
				move.x < 0.0f) {
				if (move.x < 0.0f)
					speed = -move.x;
				else {
					if (CPad::GetPad(0)->GetDPadLeft())
						speed = 4.0f;
					if (CPad::GetPad(0)->GetAnalogueLeftRight() < 0) // the stick counts more
						speed = CPad::GetPad(0)->GetAnalogueLeftRight() / -16.0f;
				}
				moved = true;
				float size = m_fMapSize;
				float limit = centreX + (size - 130.0f);
				float pos = m_fMapCursorX;
				if (pos == 0.0f) {
					if (m_fMapCenterX < limit)
						m_fMapCenterX += speed;
					else
						m_fMapCursorX = Max(pos - speed, -239.0f);
				} else {
					float newPos = pos - speed;
					if (pos > 0.0f && newPos < 0.0f && size > 130.0f)
						m_fMapCursorX = 0.0f;
					else
						m_fMapCursorX = Max(newPos, -239.0f);
				}
			}
			if (((CPad::GetPad(0)->GetDPadRight() || CPad::GetPad(0)->GetAnalogueLeftRight() > 0) && move.x >= 0.0f) ||
				move.x > 0.0f) {
				if (move.x > 0.0f)
					speed = move.x;
				else {
					if (CPad::GetPad(0)->GetDPadRight())
						speed = 4.0f;
					if (CPad::GetPad(0)->GetAnalogueLeftRight() > 0) // the stick counts more
						speed = CPad::GetPad(0)->GetAnalogueLeftRight() / 16.0f;
				}
				moved = true;
				float size = m_fMapSize;
				float limit = centreX - (size - 130.0f);
				float pos = m_fMapCursorX;
				if (pos == 0.0f) {
					if (m_fMapCenterX > limit)
						m_fMapCenterX -= speed;
					else
						m_fMapCursorX = Min(pos + speed, 239.0f);
				} else {
					float newPos = pos + speed;
					if (pos < 0.0f && newPos > 0.0f && size > 130.0f)
						m_fMapCursorX = 0.0f;
					else
						m_fMapCursorX = Min(newPos, 239.0f);
				}
			}
			// not further than the ends of the world
			CRadar::TransformRealWorldPointToRadarSpace(radar, CVector2D(-1900.0f, -1900.0f));
			CRadar::TransformRadarPointToScreenSpace(point, radar, false);
			point.x -= 241.0f;
			point.y -= 112.0f;
			m_fMapCursorX = max(m_fMapCursorX, point.x);
			m_fMapCursorY = min(m_fMapCursorY, point.y);
			CRadar::TransformRealWorldPointToRadarSpace(radar, CVector2D(1900.0f, 975.0f));
			CRadar::TransformRadarPointToScreenSpace(point, radar, false);
			point.x -= 241.0f;
			point.y -= 112.0f;
			m_fMapCursorX = min(m_fMapCursorX, point.x);
			m_fMapCursorY = max(m_fMapCursorY, point.y);
			PlayMapSound(moved);
			ProcessButtonPresses();
		} else if (m_nCurrScreen == MENUPAGE_STATS && m_bPageActive) {
			if (CPad::GetPad(0)->GetDPadUp() || CPad::GetPad(0)->GetAnalogueUpDown() < 0) {
				m_StatsScrollDirection = true;
				m_fStatsScrollSpeed = 20.0f;
			} else if (CPad::GetPad(0)->GetDPadDown() || CPad::GetPad(0)->GetAnalogueUpDown() > 0) {
				m_StatsScrollDirection = false;
				m_fStatsScrollSpeed = 20.0f;
			} else if (CPad::GetPad(0)->NewState.Cross)
				m_fStatsScrollSpeed = 150.0f;
			else
				m_fStatsScrollSpeed = 0.0f;
			ProcessButtonPresses();
		} else if (m_nCurrScreen == MENUPAGE_BRIEFS && m_bPageActive) {
			if (CPad::GetPad(0)->GetDPadUp() || CPad::GetPad(0)->GetAnalogueUpDown() < 0) {
				m_BriefsScrollDirection = false;
				m_fBriefsScrollSpeed = 20.0f;
			} else if (CPad::GetPad(0)->GetDPadDown() || CPad::GetPad(0)->GetAnalogueUpDown() > 0) {
				m_BriefsScrollDirection = true;
				m_fBriefsScrollSpeed = 20.0f;
			} else if (CPad::GetPad(0)->NewState.Cross)
				m_fBriefsScrollSpeed = 150.0f;
			else
				m_fBriefsScrollSpeed = 0.0f;
			ProcessButtonPresses();
		} else if ((m_nCurrScreen == MENUPAGE_MP_CONNECTION || m_nCurrScreen == MENUPAGE_MP_SERVERLOST ||
					   m_nCurrScreen == MENUPAGE_MP_CLIENTLOST || m_nCurrScreen == MENUPAGE_MP_BADTEAM ||
					   m_nCurrScreen == MENUPAGE_MP_POWER) &&
			m_bPageActive) {
			if (CPad::GetPad(0)->GetCrossJustDown_() || CPad::GetPad(0)->GetTriangleJustUp()) {
				m_bPageActive = false;
				m_nCurrScreen = MENUPAGE_MULTIPLAYER;
				if (m_PrefsLanguage == LANGUAGE_SPANISH) {
					ChangeScreen(MENUPAGE_MAP);
					m_nMenuBar = 7;
				}
				m_bOptionActive = false;
				m_nSlotAction = 0;
				ResetFrame();
				unk_5B0 = 0;
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_BACK, 0);
			}
		} else
			ProcessButtonPresses();
		if (TimeToStopPadShaking && TimeToStopPadShaking < CTimer::m_snTimeInMillisecondsPauseMode) {
			CPad::StopPadsShaking();
			TimeToStopPadShaking = 0;
		}
	} else {
		UnloadTextures(false);
		unk_47A = false;
		unk_3d8c24 = true;
		m_nCurrOption = 0;
		unk_3d8bec = 0;
		unk_140 = 0;
	}
	if (!m_bWantToRestart && unk_147)
		DMAudio.Service();
}

void
CMenuManager::ChangeScreen(int32 screen)
{
	if (screen == MENUPAGE_SAVE || screen == MENUPAGE_SAVE_WARNING || screen == MENUPAGE_FORMAT_SUCCESSFUL) {
		unk_3d8bb0 = true;
		m_bPageActive = true;
	}
	m_nPrevScreen = m_nCurrScreen;
	ResetFrame();
	m_nCurrScreen = screen;
	m_nCurrOption = 0;
	m_nScreenChangeTime = CTimer::m_snTimeInMillisecondsPauseMode;
	m_nMenuFadeAlpha = 0;
	ResetFades();
}

//! GUESS: result (nothing uses it) and reference, the original keeps both the 1 and the option of the switch
static inline bool
TryLoadGame(int32 screen, const int32 &option)
{
	bool confirmed = true;
	if (screen == MENUPAGE_LOAD_SLOT) {
		if (aScreens[screen].m_aEntries[option].m_Action == MENUACTION_YES) {
			FrontEndMenuManager.m_bGameNotLoaded = false;
			CMenuManager::m_bShutDownFrontEndRequested = true;
			gMemoryStickLoadOK = confirmed;
			gbStartNewGame = confirmed;
		} else {
			confirmed = false;
			ClearLoadBuffer();
		}
	} else
		confirmed = false;
	return confirmed;
}

// true: leave the memory card menu
bool
CMenuManager::ProcessButtonPresses()
{
#define SCREEN aScreens[m_nCurrScreen]
#define ENTRY aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption]
	if (m_bNoController)
		return false;
	if (m_nCurrScreen == MENUPAGE_SAVE_WARNING)
		m_bPageActive = true;
	if (m_nCurrScreen == MENUPAGE_LOAD_SLOT && m_bGameNotLoaded == 1) {
		ChangeScreen(MENUPAGE_NEW_GAME);
		FrontEndMenuManager.m_bGameNotLoaded = false;
		CRestart::bFadeInAfterNextDeath = false;
		m_bShutDownFrontEndRequested = true;
		gMemoryStickLoadOK = true;
		gbStartNewGame = true;
	}
	if (unk_3d8bec)
		return false;
	if (unk_3d8bf0)
		return false;
	bool select = false, up = false, down = false;
	if (!m_bButtonSeen && m_nTextAlpha == 255 && !CPad::GetPad(0)->NewState.DPadUp &&
		!CPad::GetPad(0)->NewState.DPadDown && !CPad::GetPad(0)->NewState.DPadLeft &&
		!CPad::GetPad(0)->NewState.DPadRight && CPad::GetPad(0)->GetLeftStickX() >= -4 &&
		CPad::GetPad(0)->GetLeftStickX() <= 4 && CPad::GetPad(0)->GetLeftStickY() >= -4 &&
		CPad::GetPad(0)->GetLeftStickY() <= 4)
		m_bButtonSeen = true;
	int32 change = 0;
	if (m_nCurrScreen != MENUPAGE_SAVE_SUCCESSFUL && m_nCurrScreen != MENUPAGE_SAVE_WARNING &&
		m_nCurrScreen != MENUPAGE_FORMAT_SUCCESSFUL && (m_bSaveMenu || !m_bPageActive)) {
		if (CPad::GetPad(0)->GetTriangleJustUp() && m_bButtonSeen) {
			m_bShutDownFrontEndRequested = true;
			CPad::GetPad(0)->JustOutOfFrontend = 10;
		}
	}
	if (!m_bPageActive) {
		if (CPad::GetPad(0)->GetCrossJustDown_()) {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
			if (m_nCurrScreen != MENUPAGE_CHOOSE_LOAD_SLOT && m_nCurrScreen != MENUPAGE_CHOOSE_DELETE_SLOT)
				m_bPageActive = true;
			m_nCurrOption = 0;
			ResetFrame();
			if (m_nCurrScreen == MENUPAGE_SOUND)
				DMAudio.PlayFrontEndTrack(m_PrefsRadioStation, 1, 0);
		}
		bool changed = false;
		MenuBarEntry entry = MenuBar[m_nMenuBar - 1];
		if (m_PrefsLanguage == LANGUAGE_SPANISH)
			entry = MenuBarSpanish[m_nMenuBar - 1];
		if (GetUp() && !CPad::GetPad(0)->NewState.Cross) {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
			if (entry.up != -1) {
				m_nMenuBar = entry.up;
				changed = true;
			}
		}
		if (GetDown() && !CPad::GetPad(0)->NewState.Cross) {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
			if (entry.down != -1) {
				m_nMenuBar = entry.down;
				changed = true;
			}
		}
		if (GetLeft() && !CPad::GetPad(0)->NewState.Cross) {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
			if (entry.left != -1) {
				m_nMenuBar = entry.left;
				changed = true;
			}
		}
		if (GetRight() && !CPad::GetPad(0)->NewState.Cross) {
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
			if (entry.right != -1) {
				m_nMenuBar = entry.right;
				changed = true;
			}
		}
		if (changed && !m_bSaveMenu) {
			unk_5B0 = 0;
			ResetFades();
			if (m_PrefsLanguage != LANGUAGE_SPANISH) {
				switch (m_nMenuBar) {
				case 1: m_nCurrScreen = MENUPAGE_MAP; break;
				case 2: m_nCurrScreen = MENUPAGE_BRIEFS; break;
				case 3: m_nCurrScreen = MENUPAGE_NEW_GAME; break;
				case 4: m_nCurrScreen = MENUPAGE_STATS; break;
				case 6: m_nCurrScreen = MENUPAGE_SOUND; break;
				case 7: m_nCurrScreen = MENUPAGE_DISPLAY; break;
				case 5: m_nCurrScreen = MENUPAGE_CONTROLLER; break;
				}
			} else {
				switch (m_nMenuBar) {
				case 1: m_nCurrScreen = MENUPAGE_MAP; break;
				case 2: m_nCurrScreen = MENUPAGE_BRIEFS; break;
				case 3: m_nCurrScreen = MENUPAGE_NEW_GAME; break;
				case 4: m_nCurrScreen = MENUPAGE_STATS; break;
				case 5: m_nCurrScreen = MENUPAGE_SOUND; break;
				case 6: m_nCurrScreen = MENUPAGE_DISPLAY; break;
				case 7: m_nCurrScreen = MENUPAGE_CONTROLLER; break;
				}
			}
		}
	} else {
		if ((CPad::GetPad(0)->DPadLeftJustUp() || CPad::GetPad(0)->DPadRightJustUp()) && m_bOptionActive) {
			switch (ENTRY.m_Action) {
			case MENUACTION_SFXVOLUME: DMAudio.PlayFrontEndSound(SOUND_FRONTEND_AUDIO_TEST, 0); break;
			case MENUACTION_BRIGHTNESS: DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0); break;
			}
		}
		REPLAY(if (ProcessOwnEntries()) return false;)
		if (CPad::GetPad(0)->GetCrossJustDown_() && m_nTextAlpha == 255) {
			if (m_nCurrScreen != MENUPAGE_NEW_GAME && m_nCurrScreen != MENUPAGE_CHOOSE_DELETE_SLOT &&
				m_nCurrScreen != MENUPAGE_CHOOSE_LOAD_SLOT && m_nCurrScreen != MENUPAGE_LANGUAGE) {
				switch (ENTRY.m_Action) {
				case MENUACTION_LEGEND:
					DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
					ProcessOnOffMenuOptions();
					ResetFrame();
					break;
				case MENUACTION_YES:
					if (m_nCurrScreen != MENUPAGE_LOAD_SLOT)
						DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
					select = true;
					break;
				case MENUACTION_RESUME: select = true; break;
				case MENUACTION_NO:
					DMAudio.PlayFrontEndSound(SOUND_FRONTEND_BACK, 0);
					select = true;
					break;
				case MENUACTION_SCREENPOSITION:
					m_bOptionActive = !m_bOptionActive;
					if (!m_bAdjustingScreen) {
						select = true;
						DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
						m_bAdjustingScreen = true;
					} else {
						select = false;
						DMAudio.PlayFrontEndSound(SOUND_FRONTEND_HIGHLIGHT_OPTION, 0);
						m_bAdjustingScreen = false;
					}
					break;
				case MENUACTION_VIBRATION:
				case MENUACTION_INVERTLOOK:
				case MENUACTION_CTRLCONFIG:
				case MENUACTION_CTRLDISPLAY:
				case MENUACTION_SUBTITLES:
				case MENUACTION_WIDESCREEN:
				case MENUACTION_BRIGHTNESS:
				case MENUACTION_MUSICVOLUME:
				case MENUACTION_SFXVOLUME:
				case MENUACTION_OUTPUT:
				case MENUACTION_RADIO:
				case MENUACTION_LANGUAGE:
				case MENUACTION_RADARMODE:
				case MENUACTION_HUD:
				case MENUACTION_SWAPNIPPLE:
				case MENUACTION_USERTRACKS: break;
				default:
					if (m_nCurrScreen == MENUPAGE_NO_CARD)
						DMAudio.PlayFrontEndSound(SOUND_FRONTEND_BACK, 0);
					if (m_nCurrScreen == MENUPAGE_SAVE_WARNING)
						DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
					if (m_nCurrScreen == MENUPAGE_FORMAT_SUCCESSFUL)
						DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
					if (m_nCurrScreen == MENUPAGE_SAVE_FAILED)
						DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
					select = true;
					m_bOptionActive = !m_bOptionActive;
					if (m_nCurrScreen != MENUPAGE_LANGUAGE)
						ResetFrame();
					break;
				}
			} else if (m_nCurrScreen == MENUPAGE_NEW_GAME || m_nCurrScreen == MENUPAGE_CHOOSE_LOAD_SLOT ||
				m_nCurrScreen == MENUPAGE_CHOOSE_DELETE_SLOT || m_nCurrScreen == MENUPAGE_LANGUAGE) {
				if (m_nSlotAction > 0) {
					if (Slots[ENTRY.m_SaveSlot - 2] == 1)
						DMAudio.PlayFrontEndSound(SOUND_FRONTEND_FAIL, 0);
					else {
						select = true;
						DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
						ResetFrame();
					}
				} else if (m_nCardMessage != 0 &&
					(ENTRY.m_Action == MENUACTION_POPUP_LOAD || ENTRY.m_Action == MENUACTION_POPUP_DELETE)) {
					DMAudio.PlayFrontEndSound(SOUND_FRONTEND_FAIL, 0);
					select = true;
				} else {
					select = true;
					DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
					if (m_nCurrScreen != MENUPAGE_LANGUAGE)
						ResetFrame();
				}
			}
		}
		if (!m_bOptionActive) {
			down = false;
			if (GetDown())
				down = true;
			up = false;
			if (GetUp())
				up = true;
		}
		if (CPad::GetPad(0)->GetTriangleJustUp() && !m_bSaveMenu) {
			if (m_nCurrScreen != MENUPAGE_DELETE_SUCCESSFUL && m_nCurrScreen != MENUPAGE_SAVE_SUCCESSFUL &&
				m_nCurrScreen != MENUPAGE_DELETING && m_nCurrScreen != MENUPAGE_SAVE_WARNING &&
				m_nCurrScreen != MENUPAGE_FORMAT_SUCCESSFUL && m_nCurrScreen != MENUPAGE_NO_MEMORY_CARD &&
				!(m_nCurrScreen == MENUPAGE_CHOOSE_LOAD_SLOT && m_nSlotAction == 0) &&
				!(m_nCurrScreen == MENUPAGE_CHOOSE_DELETE_SLOT && m_nSlotAction == 0)) {
				ClearLoadBuffer();
				if (m_nCurrScreen == MENUPAGE_NEW_GAME && m_nSlotAction > 0) {
					DMAudio.PlayFrontEndSound(SOUND_FRONTEND_BACK, 0);
					if (m_nSlotAction == 1)
						m_nCurrOption = 0;
					else
						m_nCurrOption = 1;
					m_nSlotAction = 0;
					ResetFrame();
				} else {
					if (!m_bAdjustingScreen)
						m_bPageActive = false;
					else
						m_bAdjustingScreen = false;
					m_fBriefsScrollSpeed = 0.0f;
					m_fStatsScrollSpeed = 150.0f;
					m_bOptionActive = false;
					m_nSlotAction = 0;
					ResetFrame();
					unk_5B0 = 0;
					DMAudio.PlayFrontEndSound(SOUND_FRONTEND_BACK, 0);
					switch (m_nCurrScreen) {
					case MENUPAGE_STATS:
					case MENUPAGE_NEW_GAME:
					case MENUPAGE_BRIEFS:
					case MENUPAGE_CONTROLLER:
					case MENUPAGE_SOUND:
					case MENUPAGE_DISPLAY:
					case MENUPAGE_LANGUAGE:
					case MENUPAGE_MAP:
					case MENUPAGE_MULTIPLAYER: break;
					default: m_nMenuFadeAlpha = 0; break;
					}
					if (m_nCurrScreen == MENUPAGE_SOUND)
						DMAudio.StopFrontEndTrack();
				}
			}
		}
		bool right = false, left = false;
		static uint32 lastLeftTime = 0; // 3d8ed0
		static uint32 lastRightTime = 0; // 3d8ed4
		if (CPad::GetPad(0)->NewState.DPadLeft) {
			if (CTimer::m_snTimeInMillisecondsPauseMode - lastLeftTime > 150) {
				switch (ENTRY.m_Action) {
				case MENUACTION_BRIGHTNESS:
				case MENUACTION_MUSICVOLUME:
				case MENUACTION_SFXVOLUME:
				case MENUACTION_RADIO: left = true;
				}
				lastLeftTime = CTimer::m_snTimeInMillisecondsPauseMode;
			}
		} else if (CPad::GetPad(0)->NewState.DPadRight) {
			if (CTimer::m_snTimeInMillisecondsPauseMode - lastRightTime > 150) {
				switch (ENTRY.m_Action) {
				case MENUACTION_BRIGHTNESS:
				case MENUACTION_MUSICVOLUME:
				case MENUACTION_SFXVOLUME:
				case MENUACTION_RADIO: right = true;
				}
				lastRightTime = CTimer::m_snTimeInMillisecondsPauseMode;
			}
		}
		if (GetRight())
			right = true;
		if (GetLeft())
			left = true;
		change = right ? 1 : 0;
		if (left)
			change--;
		if (change && m_nCurrScreen != MENUPAGE_MAP) {
			switch (ENTRY.m_Action) {
			case MENUACTION_BRIGHTNESS:
			case MENUACTION_MUSICVOLUME:
			case MENUACTION_SFXVOLUME:
			case MENUACTION_RADIO: DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_STARTING, 0); break;
			default:
				ResetFrame();
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
				break;
			}
		}
	}

	int32 oldOption = m_nCurrOption;
	if (down) {
		if (m_nCurrScreen != MENUPAGE_MAP)
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
		m_nCurrOption++;
		if (m_nSlotAction > 0) {
			if (m_nCurrOption == NUM_MENUROWS || ENTRY.m_Action == MENUACTION_NOTHING)
				m_nCurrOption = m_nFirstSlotRow;
		} else {
			if (m_nCurrOption == NUM_MENUROWS || ENTRY.m_Action == MENUACTION_NOTHING ||
				ENTRY.m_Action == MENUACTION_SLOT) {
				if (SCREEN.m_aEntries[0].m_Action != MENUACTION_LABEL)
					m_nCurrOption = 0;
				else
					m_nCurrOption = 1;
			}
		}
		if (m_nSlotAction == 0 &&
			(m_nCurrScreen == MENUPAGE_CHOOSE_LOAD_SLOT || m_nCurrScreen == MENUPAGE_CHOOSE_DELETE_SLOT))
			m_nCurrOption = 9;
		if (oldOption != m_nCurrOption)
			ResetFrame();
	}
	if (up) {
		if (m_nCurrScreen != MENUPAGE_MAP)
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
		if (m_nCurrOption > (SCREEN.m_aEntries[0].m_Action == MENUACTION_LABEL))
			m_nCurrOption--;
		else {
			while (m_nCurrOption != NUM_MENUROWS - 1 &&
				SCREEN.m_aEntries[m_nCurrOption + 1].m_Action != MENUACTION_NOTHING)
				m_nCurrOption++;
		}
		if (m_nSlotAction == 0 &&
			(m_nCurrScreen == MENUPAGE_CHOOSE_LOAD_SLOT || m_nCurrScreen == MENUPAGE_CHOOSE_DELETE_SLOT))
			m_nCurrOption = 9;
		if (oldOption != m_nCurrOption)
			ResetFrame();
	}

	if (select) {
		if (ENTRY.m_TargetMenu == MENUPAGE_NEW_GAME_RELOAD && unk_147)
			DoSettingsBeforeStartingAGame();
		else {
			int32 option = m_nCurrOption;
			switch (SCREEN.m_aEntries[option].m_Action) {
			case MENUACTION_LEAVEPAGE:
				m_fBriefsScrollSpeed = 0.0f;
				m_fStatsScrollSpeed = 150.0f;
				m_bAdjustingScreen = false;
				m_bPageActive = false;
				m_bOptionActive = false;
				m_nSlotAction = 0;
				ResetFrame();
				unk_5B0 = 0;
				break;
			case MENUACTION_MEMCARDSAVECONFIRM:
				m_bOptionActive = false;
				m_nMemCardAnswer = 1;
				break;
			case MENUACTION_NOMEMCARDSAVECONFIRM:
			case MENUACTION_NOMEMCARDSAVECONFIRM2:
				m_bOptionActive = false;
				m_nMemCardAnswer = 2;
				break;
			case MENUACTION_OUTPUT_CHANGE:
				DMAudio.Service();
				DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 0);
				CSprite2d::SetRecipNearClip();
				CSprite2d::InitPerFrame();
				CFont::InitPerFrame();
				FrontEndMenuManager.DrawMessage("FEA_CHD");
				DefinedState();
				CFont::DrawFonts();
				DoRslStuffEndFrame(true);
				unk_3d8b81 = !unk_3d8b81;
				DMAudio.SetOutputMode(1);
				m_nPrevScreen = m_nCurrScreen;
				ResetFrame();
				m_nMenuFadeAlpha = 0;
				m_nCurrScreen = MENUPAGE_SOUND;
				ResetFades();
				m_nCurrOption = 2;
				break;
			case MENUACTION_YES:
			case MENUACTION_NO:
			case MENUACTION_CHANGEMENU:
				TryLoadGame(m_nCurrScreen, option);
				if (m_nCurrScreen == MENUPAGE_SAVE && ENTRY.m_Action == MENUACTION_CHANGEMENU)
					DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
				if (!strcmp(ENTRY.m_EntryName, "FEDS_TB")) {
					m_nPrevScreen = m_nCurrScreen;
					ResetFrame();
				} else {
					m_nPrevScreen = m_nCurrScreen;
					ResetFrame();
					m_nCurrScreen = ENTRY.m_TargetMenu;
					if (m_bGameNotLoaded) {
						if (m_nCurrScreen == MENUPAGE_NEW_GAME_RELOAD) {
							StartNewGame();
							gbStartNewGame = true;
						} else if (m_nCurrScreen == MENUPAGE_NEW_GAME && m_nCurrOption == 0) {
							m_nCurrOption = 0;
							unk_346088();
						}
					}
				}
				m_nScreenChangeTime = CTimer::m_snTimeInMillisecondsPauseMode;
				m_nCurrOption = 0;
				m_nMenuFadeAlpha = 0;
				if (m_nPrevScreen == MENUPAGE_LOAD_FAILED)
					m_nCurrOption = 9;
				ResetFades();
				break;
			case MENUACTION_MUSIC:
				m_nPrevScreen = m_nCurrScreen;
				ResetFrame();
				m_nCurrOption = 0;
				m_nCurrScreen = MENUPAGE_SOUND;
				DMAudio.PlayFrontEndTrack(m_PrefsRadioStation, 1, 0);
				m_nMenuFadeAlpha = 0;
				m_nScreenChangeTime = CTimer::m_snTimeInMillisecondsPauseMode;
				break;
			case MENUACTION_LANG_ENG:
				m_PrefsLanguage = LANGUAGE_AMERICAN;
				m_bLanguageChanged = true;
				InitialiseChangedLanguageSettings();
				SaveSettings();
				break;
			case MENUACTION_LANG_FRE:
				m_PrefsLanguage = LANGUAGE_FRENCH;
				m_bLanguageChanged = true;
				InitialiseChangedLanguageSettings();
				SaveSettings();
				break;
			case MENUACTION_LANG_GER:
				m_PrefsLanguage = LANGUAGE_GERMAN;
				m_bLanguageChanged = true;
				InitialiseChangedLanguageSettings();
				SaveSettings();
				break;
			case MENUACTION_LANG_ITA:
				m_PrefsLanguage = LANGUAGE_ITALIAN;
				m_bLanguageChanged = true;
				InitialiseChangedLanguageSettings();
				SaveSettings();
				break;
			case MENUACTION_LANG_SPA:
				m_PrefsLanguage = LANGUAGE_SPANISH;
				m_bLanguageChanged = true;
				InitialiseChangedLanguageSettings();
				SaveSettings();
				break;
			case MENUACTION_FORMATCARD:
				m_nMenuFadeAlpha = 0;
				ResetFades();
				m_nCurrScreen = MENUPAGE_FORMATTING;
				break;
			case MENUACTION_POPUP_LOAD:
				m_nCurrScreen = ENTRY.m_TargetMenu;
				ResetFades();
				m_nCurrOption = m_nFirstSlotRow;
				ResetFrame();
				m_nSlotAction = 1;
				break;
			case MENUACTION_POPUP_DELETE:
				m_nCurrScreen = ENTRY.m_TargetMenu;
				ResetFades();
				m_nCurrOption = m_nFirstSlotRow;
				ResetFrame();
				m_nSlotAction = 2;
				break;
			case MENUACTION_SLOT:
				if (ENTRY.m_SaveSlot >= 2 && ENTRY.m_SaveSlot <= 9) {
					m_nCurrSaveSlot = m_nCurrOption - m_nFirstSlotRow;
					if (Slots[m_nCurrSaveSlot] != 1 && Slots[m_nCurrSaveSlot] != 2) {
						m_nPrevScreen = m_nCurrScreen;
						ResetFrame();
						m_nCurrOption = 0;
						if (m_nSlotAction == 1)
							m_nCurrScreen = MENUPAGE_LOAD_SLOT_CONFIRM;
						else
							m_nCurrScreen = MENUPAGE_DELETE_SLOT_CONFIRM;
						m_nSlotAction = 0;
						m_nMenuFadeAlpha = 0;
						m_nScreenChangeTime = CTimer::m_snTimeInMillisecondsPauseMode;
					}
				}
				break;
			case MENUACTION_SAVESLOT:
				if (ENTRY.m_SaveSlot >= 2 && ENTRY.m_SaveSlot <= 9) {
					m_nCurrSaveSlot = m_nCurrOption;
					m_nMenuFadeAlpha = 0;
					ResetFades();
					m_nCurrOption = 0;
					m_nCurrScreen = MENUPAGE_SAVE_OVERWRITE_CONFIRM;
				}
				break;
			case MENUACTION_NEWGAME: StartNewGame(); break;
			case MENUACTION_RETURN: return true;
			case MENUACTION_RESUME: RequestFrontEndShutDown(); break;
			case MENUACTION_RESTOREDEF:
				m_PrefsBrightness = 288;
				m_PrefsShowHud = true;
				if (m_PrefsLanguage == LANGUAGE_AMERICAN)
					m_PrefsShowSubtitles = false;
				else
					m_PrefsShowSubtitles = true;
				m_PrefsMusicVolume = 80;
				m_PrefsSfxVolume = 96;
				m_PrefsRadarMode = 0;
				CMBlur::BlurOn = true;
				m_PrefsRadioStation = 0;
				unk_3d8b81 = true;
				CPad::GetPad(0)->Mode = 0;
				CPad::m_bSwapNippleAndDPad = false;
				CPad::bInvertLook4Pad = false;
				m_nPrevScreen = m_nCurrScreen;
				m_nCurrScreen = MENUPAGE_NEW_GAME;
				ResetFades();
				cUserTracks::Instance()->SetActive(false);
				m_nCurrOption = 3;
				break;
			}
		}
	}

	if (change) {
		if (m_nSlotAction > 0) {
			if (m_nSlotAction == 1)
				m_nCurrOption = 0;
			else
				m_nCurrOption = 1;
			m_nSlotAction = 0;
			ResetFrame();
		}
		switch (ENTRY.m_Action) {
		case MENUACTION_RADIO:
			cUserTracks::Instance()->SetActive(false);
			m_PrefsRadioStation += change;
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
			if (m_PrefsRadioStation < 0)
				m_PrefsRadioStation = NUM_RADIOS - 1;
			if (m_PrefsRadioStation >= NUM_RADIOS)
				m_PrefsRadioStation = 0;
			DMAudio.SetRadioInCar(m_PrefsRadioStation);
			DMAudio.PlayFrontEndTrack(m_PrefsRadioStation, 1, 0);
			break;
		case MENUACTION_CTRLCONFIG: {
			int32 mode = CPad::GetPad(0)->Mode;
			if (change < 0) {
				mode--;
				if (mode < 0)
					mode += 2;
				CPad::GetPad(0)->Mode = mode;
			} else {
				mode++;
				if (mode >= 2)
					mode -= 2;
				CPad::GetPad(0)->Mode = mode;
			}
			break;
		}
		case MENUACTION_RADARMODE:
			m_PrefsRadarMode += change;
			if (m_PrefsRadarMode < 0)
				m_PrefsRadarMode = 2;
			if (m_PrefsRadarMode >= 3)
				m_PrefsRadarMode = 0;
			break;
		case MENUACTION_LANGUAGE:
			while (change != 0) {
				if (change > 0) {
					switch (m_PrefsLanguage) {
					case LANGUAGE_AMERICAN: m_PrefsLanguage = LANGUAGE_FRENCH; break;
					case LANGUAGE_FRENCH: m_PrefsLanguage = LANGUAGE_GERMAN; break;
					case LANGUAGE_GERMAN: m_PrefsLanguage = LANGUAGE_ITALIAN; break;
					case LANGUAGE_ITALIAN: m_PrefsLanguage = LANGUAGE_SPANISH; break;
					case LANGUAGE_SPANISH: m_PrefsLanguage = LANGUAGE_AMERICAN; break;
					}
					change--;
				} else if (change < 0) {
					switch (m_PrefsLanguage) {
					case LANGUAGE_AMERICAN: m_PrefsLanguage = LANGUAGE_SPANISH; break;
					case LANGUAGE_FRENCH: m_PrefsLanguage = LANGUAGE_AMERICAN; break;
					case LANGUAGE_GERMAN: m_PrefsLanguage = LANGUAGE_FRENCH; break;
					case LANGUAGE_ITALIAN: m_PrefsLanguage = LANGUAGE_GERMAN; break;
					case LANGUAGE_SPANISH: m_PrefsLanguage = LANGUAGE_ITALIAN; break;
					}
					change++;
				}
			}
			m_bLanguageChanged = true;
			InitialiseChangedLanguageSettings();
			SaveSettings();
			break;
		}
		REPLAY(ChangeOwnEntry(ENTRY.m_Action, change);)
		CheckSliderMovement(change);
		if (ENTRY.m_Action != MENUACTION_LEGEND)
			ProcessOnOffMenuOptions();
	}
	return false;
#undef SCREEN
#undef ENTRY
}
int32
CMenuManager::DrawVolumeBar(int32, bool, float x, float y, float w, float h1, float h2, float value)
{
	//! GUESS: unused, inferred from the size of the frame
	CRGBA color; // not used
	int32 end = 0;
	float top = y + 4.0f;
	//! MAYBE: a variable of its own is needed for the match
	float num = 8.0f;
	for (int32 i = 0; i < 8; i++) {
		float left = x + i * 10;
		if (i / num + 1.0f / 16.0f < value) {
			DrawBox(left, top, 7.0f, 8.0f, true);
			end = left;
		} else
			DrawBox(left, top, 7.0f, 8.0f, false);
	}
	return end;
}

void
CMenuManager::DrawBox(float x, float y, float w, float h, bool filled)
{
	CRGBA color(0, 0, 0, FadeIn(255));
	CSprite2d::DrawRect(CRect(x + 2.0f, y + 2.0f, x + w + 1.0f + 2.0f, y + h + 1.0f + 2.0f), color, true);
	CSprite2d::DrawRect(CRect(x - 1.0f, y - 1.0f, x + w + 1.0f, y + h + 1.0f), color, true);
	if (filled)
		color = CRGBA(118, 176, 220, FadeIn(255));
	else
		color = CRGBA(30, 35, 44, FadeIn(255));
	CSprite2d::DrawRect(CRect(x, y, x + w, y + h), color, true);
}

void
CMenuManager::RequestFrontEndShutDown()
{
	m_bShutDownFrontEndRequested = true;
}

void
CMenuManager::SwitchMenuOnAndOff()
{
	if (unk_3d8bb0) {
		ClearLoadBuffer();
		unk_3d8bb0 = false;
	}
	if (IsSplashActive() && !m_bShutDownFrontEndRequested)
		return;
	bool wasActive = m_bMenuActive;
	FrontEndMenuManager.m_bBlackScreen = false;
	if (m_bActivateSaveMenu && !m_bSaveMenuActive) {
		OpenSaveMenu();
		m_bActivateSaveMenu = false;
		m_bSaveMenuActive = true;
		m_bSaveMenu = true;
	}
	if (m_bSaveMenuActive && !m_bActivateSaveMenu)
		m_bSaveMenuActive = false;
	if (m_bPauseMenuDisabled && m_bMenuActive &&
		(CPad::bDisplayNoControllerMessage || CPad::bObsoleteControllerMessage))
		unk_3d8be0 = 1;
	bool talking = false;
	if (FindPlayerPed() && FindPlayerPed()->m_pMyVehicle &&
		FindPlayerPed()->m_pMyVehicle->m_vehType == VEHICLE_TYPE_TRAIN)
		talking = true;
	if ((!TheCamera.m_WideScreenOn || talking) && !m_bDebugMenuOn) {
		if (CPad::GetPad(0)->GetStartJustDown() && m_nCurrScreen != MENUPAGE_12 &&
				m_nCurrScreen != MENUPAGE_SAVE_WARNING && m_nCurrScreen != MENUPAGE_DELETING &&
				m_nCurrScreen != MENUPAGE_FORMAT_SUCCESSFUL && m_nCurrScreen != MENUPAGE_LOAD_SLOT &&
				(!m_bPauseMenuDisabled || unk_3d8be0 == 1) ||
			m_bShutDownFrontEndRequested || unk_3d8bae) {
			unk_3d8be0 = 0;
			if (!m_bSaveMenuActive)
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_STARTING, 0);
			if (!m_bMenuActive)
				DMAudio.ChangeMusicMode(0);
			DMAudio.Service();
			DMAudio.SetMusicMasterVolume(m_PrefsMusicVolume);
			DMAudio.SetEffectsMasterVolume(m_PrefsSfxVolume);
			DebugPrintf("SMALL_HEAP_FREE_BYTES = %d\n", cSmallHeap::msInstance.GetFreeMemory() >> 10);
			if (cVolatileRam::msInstance.IsLockWanted() && !cVolatileRam::msInstance.IsLocked())
				cVolatileRam::msInstance.Lock(false);
			IsSplashActive();
			if (wasActive && unk_3d8c28) {
				delete unk_3d8c28;
				unk_3d8c28 = nil;
			}
			m_bMenuActive = !m_bMenuActive;
			if (m_bShutDownFrontEndRequested == true)
				m_bMenuActive = false;
			if (unk_3d8bae == true) {
				m_nCurrOption = 0;
				m_bMenuActive = true;
				CTimer::StartUserPause();
			}
			if (!m_bMenuActive) {
				ShutDownJustMenu();
				m_fBriefsScrollSpeed = 0.0f;
				m_fStatsScrollSpeed = 150.0f;
				m_BriefsScrollDirection = true;
				m_fBriefsScrollPos = 0.0f;
				SaveSettings();
				unk_3d8bf0 = 0;
				m_nCurrScreen = MENUPAGE_MAP;
				m_bSaveMenu = false;
				mDisablePauseMenu = true;
				m_LastTimeMenuClosed = CTimer::m_snTimeInMilliseconds;
				if (m_nCurrScreen == MENUPAGE_SOUND) // never: the page was changed above
					DMAudio.StopFrontEndTrack();
				DMAudio.ChangeMusicMode(1);
			} else {
				mDisablePauseMenu = false;
				CTimer::StartUserPause();
			}
		}
	}
	if (wasActive != (m_bMenuActive != 0))
		m_bMenuStateChanged = true;
	m_bShutDownFrontEndRequested = false;
	unk_3d8bae = false;
}

void
CMenuManager::unk_342a40()
{
}

void
CMenuManager::ShutDownJustMenu()
{
	m_bMenuActive = false;
	CTimer::EndUserPause();
}

void
CMenuManager::FilterOutColorMarkersFromString(uint16 *string)
{
	uint16 copy[256];
	UnicodeStrcpy(copy, string);
	uint16 *src = copy;
	int32 length = 0;
	while (*src != '\0') {
		if (*src == '~') {
			src++;
			if (*src != '~') {
				src++;
				uint16 c;
				do
					c = *src++;
				while (c != '~');
				continue;
			}
		} else {
			string[length] = *src;
			length++;
		}
		src++;
	}
	string[length] = '\0';
}

void
CMenuManager::SaveSettings()
{
}

void
CMenuManager::DoSettingsBeforeStartingAGame()
{
	if (!unk_3d8bc0)
		CCamera::m_bUseMouse3rdPerson = true;
	else
		CCamera::m_bUseMouse3rdPerson = false;
	if (m_PrefsVsyncDisp != m_PrefsVsync)
		m_PrefsVsync = m_PrefsVsyncDisp;
	DMAudio.Service();
	FrontEndMenuManager.m_bWantToRestart = true;
	FrontEndMenuManager.ShutDownJustMenu();
	FrontEndMenuManager.UnloadTextures(false);
	DMAudio.SetEffectsFadeVol(0);
	DMAudio.SetMusicFadeVol(0);
	for (int32 i = 0; i < 10; i++)
		CStats::FavoriteRadioStationList[i] = 0.0f;
	DMAudio.ResetTimers(CTimer::m_snTimeInMilliseconds);
	CSpecialFX::bVideoCam = false;
	CCamera *camera = &TheCamera;
	camera->m_mblur.SetDrunkBlur(-1, -1, -1, -1);
	m_bMapTargetSet = false;
	gClockEventWarning = 0;
	gClockWarningOn = 0;
}

float
CMenuManager::StretchX(float x)
{
	return x;
}

float
CMenuManager::StretchY(float y)
{
	return y;
}

int32
CMenuManager::FadeIn(int32 alpha)
{
	return min(m_nMenuFadeAlpha, alpha);
}

void
CMenuManager::ProcessOnOffMenuOptions()
{
	switch (aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_Action) {
	case MENUACTION_SUBTITLES:
		m_PrefsShowSubtitles = !m_PrefsShowSubtitles;
		SaveSettings();
		break;
	case MENUACTION_USERTRACKS:
		if (cUserTracks::Instance()->HasTracks()) {
			cUserTracks::Instance()->SetActive(!cUserTracks::Instance()->IsActive());
			if (cUserTracks::Instance()->IsActive()) {
				cMusicStreamer::StopPlayFile(false);
				DMAudio.SetRadioInCar(STREAMED_SOUND_CUSTOM_TRACK);
				DMAudio.PlayFrontEndTrack(65, 1, 0);
			} else {
				cMusicStreamer::StopPlayFile(false);
				DMAudio.SetRadioInCar(m_PrefsRadioStation);
				DMAudio.PlayFrontEndTrack(m_PrefsRadioStation, 1, 0);
			}
		}
		break;
	case MENUACTION_LEGEND: m_PrefsShowLegends = !m_PrefsShowLegends; break;
	case MENUACTION_WIDESCREEN:
		m_PrefsUseWideScreen = !m_PrefsUseWideScreen;
		REPLAY(SetSetting(SETTING_WIDE, m_PrefsUseWideScreen);)
		SaveSettings();
		break;
	case MENUACTION_HUD: m_PrefsShowHud = !m_PrefsShowHud; break;
	case MENUACTION_VIBRATION:
		m_PrefsUseVibration = !m_PrefsUseVibration;
		if (m_PrefsUseVibration) {
			CPad::GetPad(0)->StartShake(300, 150);
			TimeToStopPadShaking = CTimer::m_snTimeInMillisecondsPauseMode + 500;
		}
		break;
	case MENUACTION_INVERTLOOK: CPad::bInvertLook4Pad = !CPad::bInvertLook4Pad; break;
	case MENUACTION_SWAPNIPPLE:
		CPad::m_bSwapNippleAndDPad ^= true;
		{
			int16 mode = CPad::GetPad(0)->Mode & ~1;
			int32 swap = CPad::m_bSwapNippleAndDPad;
			mode += swap;
			CPad::GetPad(0)->Mode = mode;
		}
		m_bWaitForRelease = true;
		break;
	case MENUACTION_CTRLDISPLAY: m_DisplayControllerOnFoot = !m_DisplayControllerOnFoot; break;
	}
}

void
CMenuManager::CheckSliderMovement(int32 value)
{
	switch (aScreens[m_nCurrScreen].m_aEntries[m_nCurrOption].m_Action) {
	case MENUACTION_BRIGHTNESS: // from 128 to 384, the ends are joined
		if (m_PrefsBrightness == 128 && value < 0)
			m_PrefsBrightness = 384;
		else if (m_PrefsBrightness == 384 && value > 0)
			m_PrefsBrightness = 128;
		else
			m_PrefsBrightness += value * 32;
		m_PrefsBrightness = Clamp(m_PrefsBrightness, 128, 384);
		SaveSettings();
		break;
	case MENUACTION_MUSICVOLUME:
		if (m_PrefsMusicVolume == 0 && value < 0)
			m_PrefsMusicVolume = 127;
		else if (m_PrefsMusicVolume == 127 && value > 0)
			m_PrefsMusicVolume = 0;
		else
			m_PrefsMusicVolume += value * 16;
		m_PrefsMusicVolume = Clamp(m_PrefsMusicVolume, 0, 127);
		DMAudio.SetMusicMasterVolume(m_PrefsMusicVolume);
		SaveSettings();
		break;
	case MENUACTION_SFXVOLUME:
		if (m_PrefsSfxVolume == 0 && value < 0)
			m_PrefsSfxVolume = 127;
		else if (m_PrefsSfxVolume == 127 && value > 0)
			m_PrefsSfxVolume = 0;
		else
			m_PrefsSfxVolume += value * 16;
		m_PrefsSfxVolume = Clamp(m_PrefsSfxVolume, 0, 127);
		DMAudio.SetEffectsMasterVolume(m_PrefsSfxVolume);
		SaveSettings();
		break;
	}
}

void
CMenuManager::unk_343098()
{
	unk_138 = 0;
	unk_56C = 300;
}

void
CMenuManager::DrawLoadingText(const char *key, bool fade)
{
	if (fade) {
		if (!DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255))
			return;
	} else {
		if (!DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 0))
			return;
	}
	CSprite2d::SetRecipNearClip();
	CSprite2d::InitPerFrame();
	CFont::InitPerFrame();
	DefinedState();
	CRect rect(0.0f, 0.0f, 640.0f, 448.0f);
	CRGBA white(255, 255, 255, 255);
	if (fade)
		CSprite2d::DrawRect(CRect(0.0f, 0.0f, 640.0f, 448.0f), CRGBA(0, 0, 0, 255), true);
	m_nMenuFadeAlpha = 255;
	DrawMessage(key);
	CFont::DrawFonts();
	DoRslStuffEndFrame(true);
}

void
CMenuManager::DrawMessage(const char *key)
{
	CFont::SetBackgroundOff();
	CFont::SetPropOn();
	CFont::SetJustifyOn();
	CFont::SetBackGroundOnlyTextOn();
	CFont::SetFontStyle(FONT_STANDARD);
	CFont::SetCentreSize(430.0f);
	CFont::SetCentreOn();
	CFont::SetColor(CRGBA(118, 176, 220, FadeIn(255)));
	CFont::SetDropShadowPosition(0);
	CFont::SetDropColor(CRGBA(0, 0, 0, FadeIn(255)));
	CFont::SetScale(SCALE_X(TEXT_WIDTH), TEXT_HEIGHT);
	//! MAYBE: a variable of its own is needed for the match
	int32 x = 240;
	int32 y;
	int32 lines = CFont::GetNumberLines(StretchX(x), StretchY(135.0f), TheText.Get(key));
	if (lines > 1)
		y = StretchY(122.0f) - lines * StretchY(20.0f);
	else
		y = StretchY(112.0f);
	CFont::PrintString(StretchX(x), y, TheText.Get(key));
}

void
CMenuManager::ResetFades()
{
	m_nMenuFadeAlpha = 0;
	m_bOptionActive = false;
	ResetFrame();
	unk_343098();
	if (m_nCurrScreen == MENUPAGE_8 && !unk_147 && !m_bMenuStateChanged) {
		if (m_PrefsVsyncDisp != m_PrefsVsync)
			m_PrefsVsync = m_PrefsVsyncDisp;
		RequestFrontEndShutDown();
	}
	m_nPrevScreen = m_nCurrScreen;
}

bool
CMenuManager::GetUp()
{
	if (m_bNoController || !m_bButtonSeen)
		return false;
	if (CPad::GetPad(0)->GetAnaloguePadUp() || CPad::GetPad(0)->DPadUpJustDown())
		return true;
	return false;
}

bool
CMenuManager::GetDown()
{
	if (m_bNoController || !m_bButtonSeen)
		return false;
	if (CPad::GetPad(0)->GetAnaloguePadDown() || CPad::GetPad(0)->DPadDownJustDown())
		return true;
	return false;
}

bool
CMenuManager::GetLeft()
{
	if (m_bNoController || !m_bButtonSeen)
		return false;
	if (m_bWaitForRelease) {
		if (CPad::GetPad(0)->GetAnaloguePadLeft() || CPad::GetPad(0)->DPadLeftJustDown())
			return false;
		if (CPad::GetPad(0)->GetAnaloguePadRight() || CPad::GetPad(0)->DPadRightJustDown())
			return false;
		m_bWaitForRelease = false;
	}
	if (CPad::GetPad(0)->GetAnaloguePadLeft() || CPad::GetPad(0)->DPadLeftJustDown())
		return true;
	return false;
}

bool
CMenuManager::GetRight()
{
	if (m_bNoController || !m_bButtonSeen)
		return false;
	if (m_bWaitForRelease) {
		if (CPad::GetPad(0)->GetAnaloguePadRight() || CPad::GetPad(0)->DPadRightJustDown())
			return false;
		if (CPad::GetPad(0)->GetAnaloguePadLeft() || CPad::GetPad(0)->DPadLeftJustDown())
			return false;
		m_bWaitForRelease = false;
	}
	if (CPad::GetPad(0)->GetAnaloguePadRight() || CPad::GetPad(0)->DPadRightJustDown())
		return true;
	return false;
}

CMenuQuad::CMenuQuad(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4)
	: x1(x1), y1(y1), x2(x2), y2(y2), x3(x3), y3(y3), x4(x4), y4(y4)
{
}

void
CMenuFrame::Start()
{
	m_start.x4 = m_current.x4;
	m_start.y4 = m_current.y4;
	m_start.x3 = m_current.x3;
	m_start.y3 = m_current.y3;
	m_start.x1 = m_current.x1;
	m_start.y1 = m_current.y1;
	m_start.x2 = m_current.x2;
	m_start.y2 = m_current.y2;
}

void
CMenuFrame::SetTarget(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4)
{
	m_current.x1 = x1;
	m_current.y1 = y1;
	m_current.x2 = x2;
	m_current.y2 = y2;
	m_current.x3 = x3;
	m_current.y3 = y3;
	m_current.x4 = x4;
	m_current.y4 = y4;
}

void
CMenuFrame::CalculateSteps()
{
	m_step.x4 = (m_current.x4 - m_start.x4) / 255.0f;
	m_step.y4 = (m_current.y4 - m_start.y4) / 255.0f;
	m_step.x3 = (m_current.x3 - m_start.x3) / 255.0f;
	m_step.y3 = (m_current.y3 - m_start.y3) / 255.0f;
	m_step.x1 = (m_current.x1 - m_start.x1) / 255.0f;
	m_step.y1 = (m_current.y1 - m_start.y1) / 255.0f;
	m_step.x2 = (m_current.x2 - m_start.x2) / 255.0f;
	m_step.y2 = (m_current.y2 - m_start.y2) / 255.0f;
}

void
CMenuFrame::Update(int32 step)
{
	m_current.x4 = m_start.x4 + m_step.x4 * step;
	m_current.y4 = m_start.y4 + m_step.y4 * step;
	m_current.x3 = m_start.x3 + m_step.x3 * step;
	m_current.y3 = m_start.y3 + m_step.y3 * step;
	m_current.x1 = m_start.x1 + m_step.x1 * step;
	m_current.y1 = m_start.y1 + m_step.y1 * step;
	m_current.x2 = m_start.x2 + m_step.x2 * step;
	m_current.y2 = m_start.y2 + m_step.y2 * step;
}

void
CMenuManager::unk_343990()
{
}

void
CMenuManager::ResetFrame()
{
	m_nFrameStep = 0;
}

int32
CMenuManager::DrawHintSelect(int32 x, int32 y)
{
	int32 width = CFont::GetStringWidth(TheText.Get("FEI_SEL"), true) + ICON_X(12.0f) + ICON_X(3.0f);
	DrawCross(x, y);
	CFont::PrintString(x + ICON_X(12.0f) + ICON_X(3.0f), y, TheText.Get("FEI_SEL"));
	return width;
}

int32
CMenuManager::DrawHintBack(int32 x, int32 y)
{
	int32 width = CFont::GetStringWidth(TheText.Get("FEI_BAC"), true) + ICON_X(12.0f) + ICON_X(3.0f);
	DrawTriangle(x, y);
	CFont::PrintString(x + ICON_X(12.0f) + ICON_X(3.0f), y, TheText.Get("FEI_BAC"));
	return width;
}

// the others stand to the left of x

int32
CMenuManager::DrawHintResume(int32 x, int32 y)
{
	int32 width = CFont::GetStringWidth(TheText.Get("FEI_RES"), true) + ICON_X(28.0f) + 1.0f;
	CFont::PrintString(x - width, y, TheText.Get("FEI_RES"));
	DrawStart(x - ICON_X(28.0f) + 1.0f, y);
	return width;
}

int32
CMenuManager::DrawHintZoom(int32 x, int32 y)
{
	int32 width = CFont::GetStringWidth(TheText.Get("FEI_ZOO"), true) + ICON_X(24.0f) + 1.0f + 1.0f;
	CFont::PrintString(x - width, y, TheText.Get("FEI_ZOO"));
	DrawShoulderButtons(x - ICON_X(24.0f) + 1.0f - 1.0f, y);
	return width;
}

int32
CMenuManager::DrawHintScroll(int32 x, int32 y)
{
	float icons = ICON_X(40.0f);
	int32 width = CFont::GetStringWidth(TheText.Get("FEI_SCR"), true) + (icons + ICON_X(12.0f));
	CFont::PrintString(x - width, y, TheText.Get("FEI_SCR"));
	DrawFourArrows(x - (ICON_X(40.0f) + ICON_X(12.0f)), y);
	return width;
}

int32
CMenuManager::DrawHintNavigate(int32 x, int32 y)
{
	int32 width = CFont::GetStringWidth(TheText.Get("FEI_NAV"), true) + ICON_X(20.0f) + 1.0f - 3.0f;
	CFont::PrintString(x - width, y, TheText.Get("FEI_NAV"));
	DrawUpDown(x - ICON_X(20.0f) + 1.0f + 3.0f, y);
	return width;
}

int32
CMenuManager::DrawHintNavigateAll(int32 x, int32 y)
{
	y += 9;
	int32 width = CFont::GetStringWidth(TheText.Get("FEI_NAV"), true) + ICON_X(40.0f) + 1.0f - 6.0f;
	CFont::PrintString(x - width, y, TheText.Get("FEI_NAV"));
	DrawArrowCross(x - ICON_X(40.0f) + 1.0f + 6.0f, y);
	return width;
}

int32
CMenuManager::DrawHintMarker(int32 x, int32 y)
{
	int32 width;
	if (m_bMapTargetSet) {
		width = CFont::GetStringWidth(TheText.Get("FEI_TA2"), true) + ICON_X(12.0f) + 1.0f;
		CFont::PrintString(x - width, y, TheText.Get("FEI_TA2"));
	} else {
		width = CFont::GetStringWidth(TheText.Get("FEI_TA1"), true) + ICON_X(12.0f) + 1.0f;
		CFont::PrintString(x - width, y, TheText.Get("FEI_TA1"));
	}
	DrawSquare(x - ICON_X(12.0f) + 1.0f, y);
	return width;
}

int32
CMenuManager::DrawHintLegend(int32 x, int32 y)
{
	int32 width;
	if (m_PrefsShowLegends) {
		width = CFont::GetStringWidth(TheText.Get("FEI_LE2"), true) + ICON_X(12.0f) + 1.0f;
		CFont::PrintString(x - width, y, TheText.Get("FEI_LE2"));
	} else {
		width = CFont::GetStringWidth(TheText.Get("FEI_LE1"), true) + ICON_X(12.0f) + 1.0f;
		CFont::PrintString(x - width, y, TheText.Get("FEI_LE1"));
	}
	DrawCross(x - ICON_X(12.0f) + 1.0f, y);
	return width;
}

int32
CMenuManager::DrawHintChange(int32 x, int32 y)
{
	int32 width = CFont::GetStringWidth(TheText.Get("FEI_CHA"), true) + ICON_X(24.0f) + 1.0f;
	CFont::PrintString(x - width, y, TheText.Get("FEI_CHA"));
	DrawLeftRight(x - ICON_X(24.0f) + 1.0f, y);
	return width;
}

int32
CMenuManager::DrawHintChangeOption(int32 x, int32 y)
{
	int32 width = CFont::GetStringWidth(TheText.Get("CHANOP"), true) + ICON_X(24.0f) + 1.0f;
	CFont::PrintString(x - width, y, TheText.Get("CHANOP"));
	DrawLeftRight(x - ICON_X(24.0f) + 1.0f, y);
	return width;
}

void
CMenuManager::DrawCross(int32 x, int32 y)
{
	m_aFrontEndSprites[MENUSPRITE_CROSS].Draw(x, y, ICON_X(12.0f), 12.0f, CRGBA(255, 255, 255, 255));
}

void
CMenuManager::DrawTriangle(int32 x, int32 y)
{
	m_aFrontEndSprites[MENUSPRITE_TRIANGLE].Draw(x, y, ICON_X(12.0f), 12.0f, CRGBA(255, 255, 255, 255));
}

void
CMenuManager::DrawSquare(int32 x, int32 y)
{
	m_aFrontEndSprites[MENUSPRITE_SQUARE].Draw(x, y, ICON_X(12.0f), 12.0f, CRGBA(255, 255, 255, 255));
}

void
CMenuManager::DrawStart(int32 x, int32 y)
{
	m_aFrontEndSprites[MENUSPRITE_START].Draw(x, y, 16.0f, 22.0f, CRGBA(255, 255, 255, 255));
}

void
CMenuManager::DrawFourArrows(int32 x, int32 y)
{
	m_aFrontEndSprites[MENUSPRITE_LEFT].Draw(x + ICON_X(3.0f), y, ICON_X(10.0f), 10.0f, CRGBA(255, 255, 255, 255));
	m_aFrontEndSprites[MENUSPRITE_RIGHT].Draw(
		x + ICON_X(10.0f) + ICON_X(6.0f), y, ICON_X(10.0f), 10.0f, CRGBA(255, 255, 255, 255));
	m_aFrontEndSprites[MENUSPRITE_UP].Draw(
		x + ICON_X(20.0f) + ICON_X(9.0f), y, ICON_X(10.0f), 10.0f, CRGBA(255, 255, 255, 255));
	m_aFrontEndSprites[MENUSPRITE_DOWN].Draw(
		x + ICON_X(30.0f) + ICON_X(12.0f), y, ICON_X(10.0f), 10.0f, CRGBA(255, 255, 255, 255));
}

void
CMenuManager::DrawArrowCross(int32 x, int32 y)
{
	m_aFrontEndSprites[MENUSPRITE_LEFT].Draw(x, y, ICON_X(10.0f), 10.0f, CRGBA(255, 255, 255, 255));
	m_aFrontEndSprites[MENUSPRITE_RIGHT].Draw(x + ICON_X(22.0f), y, ICON_X(10.0f), 10.0f, CRGBA(255, 255, 255, 255));
	m_aFrontEndSprites[MENUSPRITE_UP].Draw(x + ICON_X(11.0f), y - 12, ICON_X(10.0f), 10.0f, CRGBA(255, 255, 255, 255));
	m_aFrontEndSprites[MENUSPRITE_DOWN].Draw(
		x + ICON_X(11.0f), y + 12, ICON_X(10.0f), 10.0f, CRGBA(255, 255, 255, 255));
}

void
CMenuManager::DrawUpDown(int32 x, int32 y)
{
	m_aFrontEndSprites[MENUSPRITE_UP].Draw(x + ICON_X(3.0f), y, ICON_X(10.0f), 10.0f, CRGBA(255, 255, 255, 255));
	m_aFrontEndSprites[MENUSPRITE_DOWN].Draw(
		x + ICON_X(10.0f) + ICON_X(6.0f), y, ICON_X(10.0f), 10.0f, CRGBA(255, 255, 255, 255));
}

void
CMenuManager::DrawLeftRight(int32 x, int32 y)
{
	m_aFrontEndSprites[MENUSPRITE_LEFT].Draw(x, y, ICON_X(10.0f), 10.0f, CRGBA(255, 255, 255, 255));
	m_aFrontEndSprites[MENUSPRITE_RIGHT].Draw(x + ICON_X(10.0f), y, ICON_X(10.0f), 10.0f, CRGBA(255, 255, 255, 255));
}

void
CMenuManager::DrawShoulderButtons(int32 x, int32 y)
{
	m_aFrontEndSprites[MENUSPRITE_L].Draw(x, y, ICON_X(12.0f), 12.0f, CRGBA(255, 255, 255, 255));
	m_aFrontEndSprites[MENUSPRITE_R].Draw(x + ICON_X(12.0f) + 1.0f, y, ICON_X(12.0f), 12.0f, CRGBA(255, 255, 255, 255));
}

void
CMenuManager::DrawHint(int32 hint)
{
	CFont::SetPropOn();
	CFont::SetCentreOff();
	CFont::SetJustifyOff();
	CFont::SetDropShadowPosition(0);
	CFont::SetColor(CRGBA(255, 255, 255, 255));
	CFont::SetOutlineColor(CRGBA(0, 0, 0, 255));
	CFont::SetScale(SCALE_X(0.35f), 0.6f);
	CFont::SetFontStyle(FONT_STANDARD);
	CFont::SetRightJustifyOff();
	int32 width = 0;
	int32 x = m_nHintX, y = m_nHintY;
	switch (hint) {
	case MENUHINT_SELECT: width = DrawHintSelect(x, y); break;
	case MENUHINT_BACK:
		if (!m_bPageActive && m_bGameNotLoaded)
			return;
		width = DrawHintBack(x, y);
		break;
	case MENUHINT_RESUME: width = DrawHintResume(x, y); break;
	case MENUHINT_ZOOM: width = DrawHintZoom(x, y); break;
	case MENUHINT_SCROLL: width = DrawHintScroll(x, y); break;
	case MENUHINT_NAVIGATE: width = DrawHintNavigate(x, y); break;
	case MENUHINT_NAVIGATE_ALL: width = DrawHintNavigateAll(x, y); break;
	case MENUHINT_MARKER: width = DrawHintMarker(x, y); break;
	case MENUHINT_LEGEND: width = DrawHintLegend(x, y); break;
	case MENUHINT_CHANGE: width = DrawHintChange(x, y); break;
	case MENUHINT_CHANGE_OPTION: width = DrawHintChangeOption(x, y); break;
	}
	m_nHintX -= width + ICON_X(8.0f);
	if (!m_bHintSameLine) {
		m_bHintSameLine = true;
		m_nHintX = 460;
		m_nHintY += 15;
	}
}

#define HINT_POS(x, y) \
	m_nHintX = x; \
	m_nHintY = y
void
CMenuManager::DrawHints()
{
	m_nHintX = 460;
	m_nHintY = 233;
	m_bHintSameLine = false;
	if (m_bPageActive) {
		switch (m_nCurrScreen) {
		case MENUPAGE_MAP:
			m_bHintSameLine = true;
			DrawHint(MENUHINT_SCROLL);
			m_bHintSameLine = false;
			DrawHint(MENUHINT_MARKER);
			DrawHint(MENUHINT_ZOOM);
			DrawHint(MENUHINT_LEGEND);
			HINT_POS(20, 233);
			DrawHint(MENUHINT_BACK);
			break;
		case MENUPAGE_CONTROLLER:
		case MENUPAGE_SOUND:
		case MENUPAGE_DISPLAY: REPLAY(case MENUPAGE_OWN : case MENUPAGE_OWN_LAST:)
		case MENUPAGE_MULTIPLAYER:
			DrawHint(MENUHINT_NAVIGATE_ALL);
			HINT_POS(20, 233);
			DrawHint(MENUHINT_BACK);
			if (m_nCurrScreen ==
				MENUPAGE_DISPLAY REPLAY(|| m_nCurrScreen == MENUPAGE_OWN || m_nCurrScreen == MENUPAGE_OWN_LAST)) {
				HINT_POS(20, 248);
				DrawHint(MENUHINT_SELECT);
			}
			break;
		case MENUPAGE_NO_MEMORY_CARD:
			HINT_POS(20, 233);
			DrawHint(MENUHINT_SELECT);
			DrawHint(MENUHINT_NAVIGATE);
			break;
		case MENUPAGE_SAVE_WARNING:
		case MENUPAGE_SAVE_SUCCESSFUL:
		case MENUPAGE_DELETE_SUCCESSFUL:
			HINT_POS(20, 248);
			DrawHint(MENUHINT_SELECT);
			break;
		case MENUPAGE_CHOOSE_LOAD_SLOT:
		case MENUPAGE_CHOOSE_DELETE_SLOT:
			if (m_nCardMessage != 0) {
				HINT_POS(20, 248);
				DrawHint(MENUHINT_SELECT);
			} else {
				DrawHint(MENUHINT_NAVIGATE);
				HINT_POS(20, 233);
				DrawHint(MENUHINT_BACK);
				HINT_POS(20, 248);
				DrawHint(MENUHINT_SELECT);
			}
			break;
		case MENUPAGE_NO_SPACE:
		case MENUPAGE_NO_ROOTDIR:
		case MENUPAGE_NO_CARD:
		case MENUPAGE_SAVE_FAILED:
		case MENUPAGE_LOAD_NO_CARD:
		case MENUPAGE_DELETE_NO_CARD:
			HINT_POS(20, 233);
			DrawHint(MENUHINT_BACK);
			HINT_POS(20, 248);
			DrawHint(MENUHINT_SELECT);
			break;
		default:
			DrawHint(MENUHINT_NAVIGATE);
			HINT_POS(20, 233);
			DrawHint(MENUHINT_BACK);
			HINT_POS(20, 248);
			DrawHint(MENUHINT_SELECT);
			break;
		case MENUPAGE_MP_CONNECTION: DrawHint(MENUHINT_SELECT); break;
		case MENUPAGE_LOADING_IN_PROGRESS:
		case MENUPAGE_SAVING_IN_PROGRESS:
		case MENUPAGE_DELETING:
		case MENUPAGE_FORMAT_SUCCESSFUL:
		case MENUPAGE_FORMATTING:
		case MENUPAGE_SAVE_CHECK: break;
		}
	} else {
		DrawHint(MENUHINT_NAVIGATE_ALL);
		HINT_POS(20, 233);
		DrawHint(MENUHINT_BACK);
		HINT_POS(20, 248);
		DrawHint(MENUHINT_SELECT);
	}
}

void
CMenuManager::DrawHintsInFrame()
{
	gGSDevice.SetWrap(1, 1);
	DrawHints();
}

float
CMenuManager::DrawBarEntry(MenuBarEntry entry, int32 x, int32 y, bool onlyWidth)
{
	//! MAYBE: a variable of its own is needed for the match
	float offset = 0.0f;
	if (!onlyWidth) {
		if (m_nMenuBar == entry.id) {
			if (m_bPageActive)
				CFont::SetColor(CRGBA(174, 0, 0, m_nTextAlpha));
			else
				CFont::SetColor(CRGBA(174, 0, 0, m_nTextAlpha));
		} else
			CFont::SetColor(CRGBA(253, 179, 54, m_nTextAlpha));
		CFont::SetDropShadowPosition(0);
		CFont::SetOutlineColor(CRGBA(0, 0, 0, 255));
		CFont::PrintString(x + offset, y + offset, TheText.Get(entry.text));
	}
	return CFont::GetStringWidth(TheText.Get(entry.text), true) + 12.0f;
}

void
CMenuManager::OpenSaveMenu()
{
	m_bSaveMenuActive = true;
	unk_3d8bae = true;
	if (CPad::bHasPlayerCheated)
		ChangeScreen(MENUPAGE_SAVE_WARNING);
	else
		ChangeScreen(MENUPAGE_SAVE);
}

void
CMenuManager::unk_346088()
{
	BREAKPOINT();
} // a stop for the debugger

void
CMenuManager::DrawControllerTexts(uint8 onFoot)
{
	uint16 str[256];
	int32 layout = 0;
	unk_346520();
	switch (CPad::GetPad(0)->Mode) {
	case 0: layout = 0; break;
	case 1: layout = 2; break;
	case 3: layout = 4; break; //! @bug these two are behind the end of the table; the menu knows only 0 and 1
	case 4: layout = 6; break;
	}
	for (ControllerText *text = ControllerTexts[layout + onFoot]; text->x != -1; text++) {
		CFont::SetRightJustifyOff();
		CFont::SetRightJustifyWrap(5.0f);
		CFont::SetWrapx(635.0f);
		CFont::SetJustifyOff();
		if (text->right) {
			CFont::SetRightJustifyOn();
			if (text->unk_14 != -1) {
				CFont::SetCentreOff();
				CFont::SetJustifyOn();
				CFont::SetBackGroundOnlyTextOn();
				CFont::SetWrapx(635.0f);
			}
		}
		CFont::SetDropShadowPosition(0);
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::SetScale(WIDESCREEN ? 0.54f * 0.71f / 0.75f * 0.75f * 0.7f : 0.54f * 0.71f * 0.7f, 0.71f * 0.7f);
		CFont::SetColor(CRGBA(255, 255, 255, 255));
		UnicodeStrcpy(str, TheText.Get(text->key));
		CMessages::InsertPlayerControlKeysInString(str);
		CFont::PrintString(text->x, text->y, str);
	}
}

bool
CMenuManager::unk_3462b0()
{
	return m_PrefsShowHud;
}

int32
CMenuManager::unk_3462c0()
{
	return m_PrefsRadarMode;
}

void
CMenuManager::PlayMapSound(int32 moved)
{
	if (moved) {
		if (m_bMapNotMoved) {
			m_bMapNotMoved = false;
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
		}
	} else
		m_bMapNotMoved = true;
}

void
CMenuManager::SetBarScale()
{
	CFont::SetScale(WIDESCREEN ? 0.54f * 0.71f / 0.75f * 0.75f : 0.54f * 0.71f, 0.71f);
}

void
CMenuManager::SuspendHandler(eVolatileCallbackState state)
{
	if (state == 1 || state == 2) {
		DMAudio.StopFrontEndTrack();
		UnloadTextures(true);
	}
}

void
CMenuManager::DrawScreenBorder()
{
	CRGBA color(255, 255, 255, 255);
	int32 size = 8;
	if (m_bAdjustingScreen) {
		CSprite2d::DrawRect(CRect(0.0f, 0.0f, 640.0f, size), color, false);
		CSprite2d::DrawRect(CRect(0.0f, 448.0f - size, 640.0f, 448.0f), color, false);
		CSprite2d::DrawRect(CRect(0.0f, size, size, 448.0f - size), color, false);
		CSprite2d::DrawRect(CRect(640.0f - size, size, 640.0f, 448.0f - size), color, false);
	}
}

float
CMenuManager::GetMapScaleY()
{
	return !WIDESCREEN ? 0.75f : 1.0f;
}

int32
CMenuManager::GetMinMapSize()
{
	return !WIDESCREEN ? 200 : 150;
}

void
CMenuManager::unk_346510()
{
	int32 unused[4];
}

void
CMenuManager::unk_346520()
{
}

bool
cVolatileRam::IsLockWanted()
{
	return m_lockWanted;
}

// from the size of the PSP's screen to ours
void
SetScissor(int32 x, int32 y, int32 w, int32 h) // 0x144DC0
{
	sDisplayRect rect;
	rect.x = x * (640.0f / 480.0f);
	rect.y = y * (448.0f / 272.0f);
	rect.h = h * (448.0f / 272.0f);
	rect.w = w * (640.0f / 480.0f);
	SetScissor(0, &rect);
	SetScissor(1, &rect);
	FlushState();
}
