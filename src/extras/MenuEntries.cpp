// The pages "GRAPHICS", "PS2 GRAPHICS", "KEYBOARD AND MOUSE" and those with the keys, as in VCS: what the PC program
// lets the player choose. The page for the display gets two rows that lead to them, that for the controller gets one.
// The pages of LCS are a table in the program (aScreens in MenuScreens.cpp), so ours are more of them; Frontend.cpp
// draws them like the others and asks here for what it does not know
#include "frontend.h"
#include "pad.h"
#include "text.h"
#include "font.h"
#include "dmaudio.h"
#include "menuentries.h"
#include "keyrows.h"
#include "keysigns.h"
#include "sprite2d.h"
#include "missionretry.h"
#include "windowrows.h"
#include "pcmenu.h"
#include "../skel/keys.h"

// Empty pages that were left over from the multiplayer mode of the PSP. (8 is empty too, but means "back to the game")
static const int8 gScreens[NUM_OWN_PAGES] = { 18, 19, 20, 21, 22, 15, 16, 25, MENUPAGE_MULTIPLAYER };
static int32 gOwnRow; // the first of the two in the page for the display
enum { MOUSE_ROW = 4 }; // in the page for the controller

static int32
PageOfScreen(int32 screen)
{
	for (int32 i = 0; i < NUM_OWN_PAGES; i++)
		if (gScreens[i] == screen)
			return i;
	return -1;
}

bool
IsOwnPage(int32 screen)
{
	return PageOfScreen(screen) >= 0;
}

int32
ScreenOfOwnPage(int32 page)
{
	return gScreens[page];
}

static const sGraphicsRow *
FindRow(int32 action)
{
	if (action == gMissionRetryRow.option)
		return &gMissionRetryRow;
	if (action == gMenuStyleRow.option)
		return &gMenuStyleRow;
	for (int32 p = 0; p < NUM_OWN_PAGES; p++) {
		const sGraphicsPage &g = GetOwnPage(p);
		for (int32 i = 0; i < g.num; i++)
			if (g.rows[i].option == action)
				return &g.rows[i];
	}
	return nil;
}

static void
SetEntry(CMenuEntry *e, int32 action, const char *name, int32 target, int32 y, int32 align)
{
	memset(e, 0, sizeof(*e));
	e->m_Action = action;
	strcpy(e->m_EntryName, name);
	e->m_TargetMenu = target;
	e->m_X = 240;
	e->m_Y = y;
	e->m_Align = align;
}

static void
AddBackEntry(CMenuScreen *screen, int32 screenNumber)
{
	int32 i = 0;
	while (screen->m_aEntries[i].m_Action != MENUACTION_NOTHING)
		i++;
	SetEntry(&screen->m_aEntries[i], MENUACTION_OWN_BACK, "FEDS_TB", screenNumber, 0, MENUALIGN_CENTRE);
}

// The pages of the game with our rows. Those that lead to other pages are in the lists of the menu in the PC style,
// which has a row for the way back instead (PcPages.cpp says where they are then)
static void
AddToGamePages(bool pc)
{
	enum { DISPLAY_HEIGHT = 120, CONTROLS_TOP = 28, CONTROLS_SPACING = 13 };
	static const int8 changed[] = { MENUPAGE_DISPLAY, MENUPAGE_CONTROLLER, MENUPAGE_SOUND, MENUPAGE_NEW_GAME };
	static CMenuScreen original[ARRAY_SIZE(changed)];
	static bool kept;
	for (uint32 i = 0; i < ARRAY_SIZE(changed); i++)
		if (kept)
			aScreens[changed[i]] = original[i];
		else
			original[i] = aScreens[changed[i]];
	kept = true;

	// the row of the game for the wide screen goes, the first of our page is that. Ours come before the last one, which
	// stays where it is like the first one
	CMenuEntry *display = aScreens[MENUPAGE_DISPLAY].m_aEntries;
	int32 num = 0, last = 0;
	while (display[last].m_Action != MENUACTION_SCREENPOSITION)
		last++;
	const int32 top = display[0].m_Y;
	CMenuEntry position = display[last];
	position.m_Y = top + DISPLAY_HEIGHT;
	for (int32 i = 0; i < last; i++)
		if (display[i].m_Action != MENUACTION_WIDESCREEN)
			display[num++] = display[i];
	static const sGraphicsRow *const own[] = { &gMissionRetryRow, &gMenuStyleRow };
	for (const sGraphicsRow *row : own) {
		SetEntry(&display[num], row->option, row->label, MENUPAGE_DISPLAY, 0, MENUALIGN_RIGHT);
		memcpy(display[num++].m_EntryName, "own_", 4);
	}
	gOwnRow = num;
	for (int32 i = 0; i < NUM_GRAPHICS_PAGES && !pc; i++)
		SetEntry(&display[num++], MENUACTION_OWN_PAGE, gGraphicsPages[i].entry, gScreens[i], 0, MENUALIGN_CENTRE);
	display[num] = position;
	for (int32 i = 1; i < num; i++)
		display[i].m_Y = top + (DISPLAY_HEIGHT * i + num / 2) / num;
	if (pc) {
		for (int8 screen : changed)
			AddBackEntry(&aScreens[screen], screen);
		return;
	}
	// closer together, above the picture of the controller
	CMenuEntry *controls = aScreens[MENUPAGE_CONTROLLER].m_aEntries;
	SetEntry(&controls[MOUSE_ROW], MENUACTION_OWN_PAGE, GetOwnPage(PAGE_MOUSE).entry, gScreens[PAGE_MOUSE], 0,
		MENUALIGN_CENTRE);
	for (int32 i = 0; i <= MOUSE_ROW; i++)
		controls[i].m_Y = CONTROLS_TOP + CONTROLS_SPACING * i;
}

void
AddOwnEntries()
{
	enum { TOP = 44, BOTTOM = 192, SPACING = 24 };
	static int32 done = -1;
	const bool pc = IsPcMenu();
	if (done == pc)
		return;
	done = pc;
	AddToGamePages(pc);
	for (int32 p = 0; p < NUM_OWN_PAGES; p++) {
		const sGraphicsPage &g = GetOwnPage(p);
		CMenuScreen &screen = aScreens[gScreens[p]];
		const int32 height = g.num == 2 ? SPACING : BOTTOM - TOP, first = (TOP + BOTTOM - height) / 2;
		memset(screen.m_aEntries, 0, sizeof(screen.m_aEntries));
		strcpy(screen.m_ScreenName, g.title);
		for (int32 i = 0; i < g.num; i++) {
			const sGraphicsRow &r = g.rows[i];
			CMenuEntry *e = &screen.m_aEntries[i];
			SetEntry(e, r.option, r.label ? r.label : r.choices[0], gScreens[p], first + height * i / (g.num - 1),
				r.label ? MENUALIGN_RIGHT : MENUALIGN_CENTRE);
			if (r.label)
				memcpy(e->m_EntryName, "own_", 4); // with a colon, see FindOwnText
		}
		if (pc && g.num > 2) // the others are questions
			AddBackEntry(&screen, gScreens[p]);
	}
}

// Back to where the page was opened
static void
LeavePage(int32 page)
{
	CMenuManager &m = FrontEndMenuManager;
	if (page == PAGE_RETRY)
		m.RequestFrontEndShutDown();
	else if (IsPcMenu() && page < PAGE_KEYS)
		ReturnToPcMenu();
	else if (page < NUM_GRAPHICS_PAGES) {
		m.ChangeScreen(MENUPAGE_DISPLAY);
		m.m_nCurrOption = gOwnRow + page;
	} else if (page == PAGE_MOUSE) {
		m.ChangeScreen(MENUPAGE_CONTROLLER);
		m.m_nCurrOption = MOUSE_ROW;
	} else {
		const sGraphicsPage &mouse = GetOwnPage(PAGE_MOUSE);
		m.ChangeScreen(gScreens[PAGE_MOUSE]);
		for (int32 i = 0; i < mouse.num; i++)
			if (mouse.rows[i].option == OWN_LINK + page)
				m.m_nCurrOption = i;
	}
}

bool
ProcessOwnEntries()
{
	CMenuManager &m = FrontEndMenuManager;
	const CMenuEntry &entry = aScreens[m.m_nCurrScreen].m_aEntries[m.m_nCurrOption];
	const int32 action = entry.m_Action;
	const int32 page = PageOfScreen(m.m_nCurrScreen);
	static int32 last;
	if (last != action && KeysWaiting() < 0)
		KeysWait(-1); // another row: what was said about the last key goes
	last = action;
	if (action == MENUACTION_OWN_BACK && CPad::GetPad(0)->GetCrossJustDown_()) {
		if (page < 0)
			ReturnToPcMenu();
		else
			LeavePage(page);
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_BACK, 0);
		return true;
	}
	if (page < 0 && action != MENUACTION_OWN_PAGE)
		return false;
	if (page >= 0 && CPad::GetPad(0)->GetTriangleJustUp()) {
		LeavePage(page);
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_BACK, 0);
		return true;
	}
	if (action >= OWN_KEY && page >= 0 && CPad::GetPad(0)->GetSquareJustDown()) {
		ClearKey(action - OWN_KEY);
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
		return true;
	}
	if (!CPad::GetPad(0)->GetCrossJustDown_())
		return false;
	if (m.m_nTextAlpha != 255)
		return true;
	if (page < 0)
		m.ChangeScreen(entry.m_TargetMenu);
	else if (action == OWN_ORIGINAL)
		LikeTheOriginal();
	else if (action == OWN_TRYAGAIN)
		RetryMission();
	else if (action == OWN_GOON)
		LeavePage(page);
	else if (action == OWN_STANDARDKEYS) {
		KeysStandard();
		LeavePage(page);
	} else if (action >= OWN_KEY)
		AskForKey(action - OWN_KEY);
	else if (action >= OWN_LINK)
		m.ChangeScreen(gScreens[action - OWN_LINK]);
	else
		return true;
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
	return true;
}

bool
HasOwnChoices(int32 action)
{
	const sGraphicsRow *r = FindRow(action);
	return r && r->label;
}

void
ChangeOwnEntry(int32 action, int32 change)
{
	if (!HasOwnChoices(action))
		return;
	if (action >= OWN_KEY) {
		ChooseKey(ChosenKey() + change);
		return;
	}
	const sGraphicsRow *r = FindRow(action);
	int32 num = 0;
	while (num < (int32)ARRAY_SIZE(r->choices) && r->choices[num])
		num++;
	if (action == OWN_RESOLUTION)
		num = NumResolutions();
	SetOwnPreference(action, (GetOwnPreference(action) + change + num) % num);
}

bool
IsOwnEntryDark(int32 action)
{
	const sGraphicsRow *r = FindRow(action);
	return r && IsRowDark(*r);
}

uint16 *
GetOwnChoice(int32 action)
{
	const sGraphicsRow *r = FindRow(action);
	return r && r->label && action < OWN_KEY ? TheText.Get(r->choices[GetOwnPreference(action)]) : nil;
}

// The three places for keys, and below all rows what can be done
static void
PrintFitting(uint16 *text, float x, float y, float width)
{
	const float length = CFont::GetStringWidth(text, true);
	if (length > width)
		CFont::SetScale(CFont::Details.scaleX * width / length, CFont::Details.scaleY);
	CFont::PrintString(x, y, text);
}

void
DrawOwnKeys(int32 entry, float x, float y, bool chosen)
{
	enum { FIRST_X = 12, HINT_X = 240, HINT_Y = 211, HINT_Y_PC = 246, HINT_WIDTH = 440 };
	if (entry < OWN_KEY)
		return;
	const int32 action = entry - OWN_KEY;
	const bool pc = IsPcMenu();
	float width = KEY_PLACE, first = x + FIRST_X, scaleX = CFont::Details.scaleX, scaleY = CFont::Details.scaleY;
	if (pc) {
		sPcRow r;
		GetPcRow(FrontEndMenuManager.m_nCurrScreen, 0, &r);
		width = (r.right - x) / MAX_KEYS;
		first = x + 4.0f;
		CFont::SetFontStyle(FONT_STANDARD); // the bold letters do not have all signs
		CFont::SetDropShadowPosition(0);
		scaleX = WIDE_LAYOUT(CMenuManager::m_PrefsUseWideScreen) ? 0.345f : 0.383f; // as in the menu of the PS2
		scaleY = 0.71f;
		CFont::SetScale(scaleX, scaleY);
	}
	CFont::SetCentreOff();
	CFont::SetRightJustifyOff();
	for (int32 i = 0; i < MAX_KEYS; i++) {
		const float left = first + i * width;
		const bool here = chosen && i == ChosenKey();
		if (here) {
			CFont::DrawFonts();
			CSprite2d::DrawRect(
				CRect(left - 4.0f, y + (pc ? -0.5f : 1.0f), left + width - 8.0f, y + (pc ? 13.7f : 17.0f)),
				CRGBA(118, 176, 220, 110), true);
		}
		uint16 text[2] = { '-', 0 };
		if (here && KeysWaiting() == action)
			text[0] = '?';
		else if (const int32 key = KeysOf(action, i))
			AddKeySign(text, key);
		PrintFitting(text, left, pc ? y - 1.0f : y, width - 12.0f);
		CFont::SetScale(scaleX, scaleY);
	}
	if (!chosen)
		return;
	uint16 hint[200];
	GetKeyHint(hint);
	CFont::SetCentreOn();
	CFont::SetScale(scaleX * 0.8f, scaleY * 0.8f);
	PrintFitting(hint, HINT_X, pc ? HINT_Y_PC : HINT_Y, HINT_WIDTH);
	CFont::SetScale(scaleX, scaleY);
	CFont::SetCentreOff();
}
