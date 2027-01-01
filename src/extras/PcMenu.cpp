// The menu in the way of III and Vice City on the PC: a list of everything in the middle, another one with the options,
// and the end of the program. Each list and each page has one way back, Escape, the right button of the mouse or the
// circle as well as the triangle of a controller, and it works when the button goes down. The cross goes to the next
// value of an option. What it looks like comes from this game: its picture, its letters and its colours. The pages are
// those of the menu of the PS2, which has their names below the picture
#include "frontend.h"
#include "font.h"
#include "pad.h"
#include "text.h"
#include "dmaudio.h"
#include "render.h"
#include "sprite2d.h"
#include "menuentries.h"
#include "menupointer.h"
#include "keyrows.h"
#include "pcmenu.h"
#include "settings.h"
#include "../skel/keys.h"
#include "../skel/window.h"

enum { LIST_MAIN, LIST_OPTIONS, LIST_QUIT, NUM_LISTS };
enum { DO_RESUME, DO_PAGE, DO_OWN_PAGE, DO_LIST, DO_QUIT };
struct sEntry {
	const char *text;
	int32 what, which;
};
struct sList {
	const char *title, *question;
	sEntry entries[8];
	int32 num;
};
static const sList gLists[NUM_LISTS] = {
	{ nil, nil,
		{
			{ "OWN_RSM", DO_RESUME, 0 },
			{ "FEB_MAP", DO_PAGE, MENUPAGE_MAP },
			{ "FEB_BRI", DO_PAGE, MENUPAGE_BRIEFS },
			{ "FEH_LOA", DO_PAGE, MENUPAGE_NEW_GAME },
			{ "FEB_STA", DO_PAGE, MENUPAGE_STATS },
			{ "OWN_OPT", DO_LIST, LIST_OPTIONS },
			{ "OWN_QIT", DO_LIST, LIST_QUIT },
		},
		7 },
	{ "OWN_OPT", nil,
		{
			{ "FEB_CON", DO_PAGE, MENUPAGE_CONTROLLER },
			{ "OWN_TIM", DO_OWN_PAGE, PAGE_MOUSE },
			{ "FEB_AUD", DO_PAGE, MENUPAGE_SOUND },
			{ "FEB_DIS", DO_PAGE, MENUPAGE_DISPLAY },
			{ "OWN_TIG", DO_OWN_PAGE, PAGE_GRAPHICS },
			{ "OWN_TIT", DO_OWN_PAGE, PAGE_PS2GRAPHICS },
			{ "FEDS_TB", DO_LIST, LIST_MAIN },
		},
		7 },
	{ "OWN_QIT", "OWN_QIQ",
		{
			{ "FEM_NO", DO_LIST, LIST_MAIN },
			{ "FEM_YES", DO_QUIT, 0 },
		},
		2 },
};
static int32 gList, gFocus[NUM_LISTS];
static bool gBack; // in this tick
static bool gBackDown, gBackUsed; // the button is held; that has had its effect
static bool gTextsRun, gTextsBegin;

bool
IsPcMenu()
{
	return GetSetting(SETTING_MENUSTYLE) == MENUSTYLE_PC;
}

// ----- where things are
static void
GetListRow(const sList &list, int32 i, sPcRow *r)
{
	enum { MIDDLE = 240, SPACING = 18, HALF_WIDTH = 100, TEXT_ABOVE = 7 };
	r->left = MIDDLE - HALF_WIDTH;
	r->right = MIDDLE + HALF_WIDTH;
	r->y = (list.question ? 160 : 140) - (list.num - 1) * SPACING / 2.0f + i * SPACING - TEXT_ABOVE;
	r->half = 7.5f;
	r->scale = 1.0f;
	r->centred = true;
}

static int32
EntryAt(const sList &list, float x, float y) // -1: none
{
	for (int32 i = 0; i < list.num; i++) {
		sPcRow r;
		GetListRow(list, i, &r);
		if (x >= r.left && x < r.right && Abs(y - RowMiddle(r)) <= 9.0f)
			return i;
	}
	return -1;
}

// ----- what can be done
static void
Sound(int32 sound)
{
	DMAudio.PlayFrontEndSound(sound, 0);
}

static void
OpenList(int32 list)
{
	if (list != LIST_MAIN) // from above, not back
		gFocus[list] = 0;
	gList = list;
}

static void
OpenPage(int32 screen)
{
	CMenuManager &m = FrontEndMenuManager;
	m.m_nMenuBar = 1; // not looked at, but always a page of the PS2's menu
	m.m_nCurrScreen = screen;
	m.ResetFades();
	m.m_nCurrOption = 0;
	m.m_bPageActive = true;
	gTextsRun = gTextsBegin = screen == MENUPAGE_STATS;
	CMenuManager::m_StatsScrollDirection = true;
	if (screen == MENUPAGE_SOUND)
		DMAudio.PlayFrontEndTrack(CMenuManager::m_PrefsRadioStation, 1, 0);
}

static void
Choose(const sEntry &e)
{
	Sound(e.what == DO_LIST && e.which == LIST_MAIN ? SOUND_FRONTEND_BACK : SOUND_FRONTEND_HIGHLIGHT_OPTION);
	switch (e.what) {
	case DO_RESUME: FrontEndMenuManager.RequestFrontEndShutDown(); break;
	case DO_PAGE: OpenPage(e.which); break;
	case DO_OWN_PAGE: OpenPage(ScreenOfOwnPage(e.which)); break;
	case DO_LIST: OpenList(e.which); break;
	case DO_QUIT: WindowQuit(); break;
	}
}

void
PcMenuOpened()
{
	gList = LIST_MAIN;
	gFocus[LIST_MAIN] = 0;
	gBackDown = gBackUsed = true; // the button may be held since then
}

bool
IsPcMapOpen()
{
	const CMenuManager &m = FrontEndMenuManager;
	return IsPcMenu() && m.m_bPageActive && m.m_nCurrScreen == MENUPAGE_MAP;
}

static bool
IsListShown()
{
	const CMenuManager &m = FrontEndMenuManager;
	return IsPcMenu() && !m.m_bPageActive && !m.m_bSaveMenu;
}

void
ReturnToPcMenu()
{
	CMenuManager &m = FrontEndMenuManager;
	if (m.m_nCurrScreen == MENUPAGE_SOUND)
		DMAudio.StopFrontEndTrack();
	m.m_nCurrScreen = MENUPAGE_MAP;
	m.ResetFades();
	m.m_nCurrOption = 0;
	m.m_nSlotAction = 0;
	m.m_bPageActive = false;
}

// The row that says no, cancel or back, or the only one. -1: this page goes away by itself
static int32
FindWayBack(const CMenuScreen &screen)
{
	int32 found = -1;
	for (int32 i = 0; i < NUM_MENUROWS; i++) {
		const CMenuEntry &e = screen.m_aEntries[i];
		if (e.m_Action == MENUACTION_NOTHING || e.m_Action == MENUACTION_LABEL)
			continue;
		if (e.m_Action == MENUACTION_NO || strcmp(e.m_EntryName, "FEM_NO") == 0 ||
			strcmp(e.m_EntryName, "FESZ_CA") == 0)
			return i;
		found = found == -1 ? i : -2;
	}
	return Max(found, -1);
}

static void
GoBack()
{
	CMenuManager &m = FrontEndMenuManager;
	CPad *pad = CPad::GetPad(0);
	switch (m.m_nCurrScreen) {
	default:
		if (!IsOwnPage(m.m_nCurrScreen)) {
			const int32 row = FindWayBack(aScreens[m.m_nCurrScreen]);
			if (row < 0)
				return;
			m.m_nCurrOption = row;
			pad->OldState.Cross = 0;
			pad->NewState.Cross = 255;
			return;
		}
	case MENUPAGE_STATS:
	case MENUPAGE_NEW_GAME:
	case MENUPAGE_BRIEFS:
	case MENUPAGE_CONTROLLER:
	case MENUPAGE_SOUND:
	case MENUPAGE_DISPLAY:
	case MENUPAGE_MAP: // the game waits until the triangle comes up
		pad->OldState.Triangle = 255;
		pad->NewState.Triangle = 0;
		break;
	}
}

void
HandlePcButtons()
{
	CMenuManager &m = FrontEndMenuManager;
	gBack = false;
	if (!IsPcMenu())
		return;
	CPad *pad = CPad::GetPad(0);
	CControllerState &now = pad->NewState, &before = pad->OldState;
	const bool down = now.Triangle || now.Circle, pressed = down && !gBackDown, released = !down && gBackDown;
	gBackDown = down;
	now.Triangle = now.Circle = before.Triangle = before.Circle = 0;
	if (pressed)
		gBackUsed = false;
	if (KeysWaiting() >= 0 || m.m_nTextAlpha != 255) {
		gBackUsed = true;
		return;
	}
	// when this leaves the menu, the button has to come up first: it means something else in the game
	const bool leaves = m.m_bSaveMenu || (!m.m_bPageActive && gList == LIST_MAIN);
	if ((leaves ? released : pressed) && !gBackUsed) {
		gBackUsed = true;
		if (m.m_bPageActive)
			GoBack();
		else
			gBack = true;
		return;
	}
	if (m.m_bPageActive && !m.m_bAdjustingScreen && now.Cross && !before.Cross) {
		const int32 action = aScreens[m.m_nCurrScreen].m_aEntries[m.m_nCurrOption].m_Action;
		if (action < OWN_KEY && HasChoices(action)) {
			before.Cross = 255;
			before.DPadRight = 0;
			now.DPadRight = 255;
		}
	}
}

bool
HandlePcMenu()
{
	if (!IsListShown())
		return false;
	CMenuManager &m = FrontEndMenuManager;
	const sList &list = gLists[gList];
	int32 &focus = gFocus[gList];
	const int32 before = focus;
	sPointer p;
	if (GetMenuPointer(&p) && (p.moved || p.clicked)) {
		const int32 at = EntryAt(list, p.x, p.y);
		if (at >= 0)
			focus = at;
		if (at >= 0 && p.clicked) {
			Choose(list.entries[at]);
			return true;
		}
	}
	if (m.GetUp())
		focus = (focus + list.num - 1) % list.num;
	else if (m.GetDown())
		focus = (focus + 1) % list.num;
	if (focus != before)
		Sound(SOUND_FRONTEND_ENTER_OR_ADJUST);
	if (gBack) {
		Sound(SOUND_FRONTEND_BACK);
		if (gList == LIST_MAIN) {
			m.RequestFrontEndShutDown();
			CPad::GetPad(0)->JustOutOfFrontend = 10;
		} else
			OpenList(LIST_MAIN);
	} else if (CPad::GetPad(0)->GetCrossJustDown_())
		Choose(list.entries[focus]);
	return true;
}

void
MenuStyleChanged()
{
	AddOwnEntries();
	FrontEndMenuManager.m_nMenuBar = WordOfPage(MENUPAGE_DISPLAY); // where this is chosen
	gList = LIST_OPTIONS;
	gFocus[LIST_MAIN] = gFocus[LIST_OPTIONS] = 0;
	while (gLists[LIST_MAIN].entries[gFocus[LIST_MAIN]].what != DO_LIST)
		gFocus[LIST_MAIN]++;
	while (gLists[LIST_OPTIONS].entries[gFocus[LIST_OPTIONS]].which != MENUPAGE_DISPLAY)
		gFocus[LIST_OPTIONS]++;
	gBackDown = gBackUsed = true;
}

// ----- the statistics
bool
DoTextsRun()
{
	return gTextsRun && IsPcMenu();
}
void
StopTexts()
{
	gTextsRun = false;
}
bool
DoTextsBegin()
{
	const bool begin = gTextsBegin;
	gTextsBegin = false;
	return begin;
}

// ----- the drawing
bool
DrawPcMenu()
{
	CMenuManager &m = FrontEndMenuManager;
	if (!IsListShown() || !m.m_bTexturesLoaded)
		return false;
	const bool wide = WIDE_LAYOUT(CMenuManager::m_PrefsUseWideScreen);
	const sList &list = gLists[gList];
	m.m_nTextAlpha = m.m_nMenuFadeAlpha = 255;
	CSprite2d::InitPerFrame();
	CFont::InitPerFrame();
	DrawPcBackground();
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	CFont::SetBackgroundOff();
	CFont::SetBackGroundOnlyTextOff();
	CFont::SetPropOn();
	CFont::SetRightJustifyOff();
	CFont::SetCentreOff();
	CFont::SetJustifyOff();
	CFont::SetWrapx(480.0f);
	if (list.title) { // as CMenuManager::Draw has the titles of the pages
		const float scale = 0.54f * 0.88f * 1.6f;
		CFont::SetDropShadowPosition(0);
		CFont::SetOutlineColor(CRGBA(0, 0, 0, 255));
		CFont::SetFontStyle(FONT_HEADING);
		CFont::SetScale(wide ? scale * 0.9f : scale, 1.408f);
		CFont::SetColor(CRGBA(174, 0, 0, 255));
		CFont::PrintString(20.0f, 10.0f, TheText.Get(list.title));
	}
	const CRGBA colour(118, 176, 220, 255), chosen(255, 255, 255, 255);
	if (list.question) {
		const float scale = 0.54f * 0.88f;
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::SetScale(wide ? scale * 0.9f : scale, 0.88f);
		CFont::SetDropShadowPosition(0);
		CFont::SetColor(colour);
		CFont::SetCentreSize(300.0f);
		CFont::SetCentreOn();
		CFont::PrintString(240.0f, 80.0f, TheText.Get(list.question));
		CFont::SetCentreOff();
		CFont::SetCentreSize(480.0f);
	}
	float half = 40.0f; // of the bar, the same for all
	for (int32 i = 0; i < list.num; i++)
		half = Max(half, PcTextWidth(TheText.Get(list.entries[i].text)) / 2);
	for (int32 i = 0; i < list.num; i++) {
		sPcRow r;
		GetListRow(list, i, &r);
		const float middle = (r.left + r.right) / 2;
		const bool focused = i == gFocus[gList];
		if (focused) {
			sPcRow bar = r;
			bar.left = middle - half;
			bar.right = middle + half;
			DrawPcBar(bar);
		}
		CFont::SetColor(focused ? chosen : colour);
		PrintPcText(TheText.Get(list.entries[i].text), middle, r.y, r.right - r.left, PC_MIDDLE);
	}
	CFont::DrawFonts();
	return true;
}
