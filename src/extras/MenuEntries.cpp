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
#include "missionretry.h"
#include "../skel/keys.h"

// Empty pages that were left over from the multiplayer mode of the PSP. (8 is empty too, but means "back to the game")
static const int8 gScreens[NUM_OWN_PAGES] = { 18, 19, 20, 21, 22, 15, 16, MENUPAGE_MULTIPLAYER };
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

static const sGraphicsRow *
FindRow(int32 action)
{
	if (action == gMissionRetryRow.option)
		return &gMissionRetryRow;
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

void
AddOwnEntries()
{
	enum { TOP = 44, BOTTOM = 192, SPACING = 24, DISPLAY_HEIGHT = 120, CONTROLS_TOP = 28, CONTROLS_SPACING = 13 };
	CMenuEntry *display = aScreens[MENUPAGE_DISPLAY].m_aEntries;
	if (gOwnRow)
		return;
	// the row of the game for the wide screen goes, the first of our page is that. Ours come before the last one, which
	// stays where it is like the first one
	int32 num = 0, last = 0;
	while (display[last].m_Action != MENUACTION_SCREENPOSITION)
		last++;
	const int32 top = display[0].m_Y;
	CMenuEntry position = display[last];
	position.m_Y = top + DISPLAY_HEIGHT;
	for (int32 i = 0; i < last; i++)
		if (display[i].m_Action != MENUACTION_WIDESCREEN)
			display[num++] = display[i];
	SetEntry(&display[num++], gMissionRetryRow.option, gMissionRetryRow.label, MENUPAGE_DISPLAY, 0, MENUALIGN_RIGHT);
	memcpy(display[num - 1].m_EntryName, "own_", 4);
	gOwnRow = num;
	for (int32 i = 0; i < NUM_GRAPHICS_PAGES; i++)
		SetEntry(&display[num++], MENUACTION_OWN_PAGE, gGraphicsPages[i].entry, gScreens[i], 0, MENUALIGN_CENTRE);
	display[num] = position;
	for (int32 i = 1; i < num; i++)
		display[i].m_Y = top + (DISPLAY_HEIGHT * i + num / 2) / num;

	// closer together, above the picture of the controller
	CMenuEntry *controls = aScreens[MENUPAGE_CONTROLLER].m_aEntries;
	SetEntry(&controls[MOUSE_ROW], MENUACTION_OWN_PAGE, GetOwnPage(PAGE_MOUSE).entry, gScreens[PAGE_MOUSE], 0,
		MENUALIGN_CENTRE);
	for (int32 i = 0; i <= MOUSE_ROW; i++)
		controls[i].m_Y = CONTROLS_TOP + CONTROLS_SPACING * i;

	for (int32 p = 0; p < NUM_OWN_PAGES; p++) {
		const sGraphicsPage &g = GetOwnPage(p);
		CMenuScreen &screen = aScreens[gScreens[p]];
		const int32 height = p == PAGE_RETRY ? SPACING : BOTTOM - TOP, first = (TOP + BOTTOM - height) / 2;
		strcpy(screen.m_ScreenName, g.title);
		for (int32 i = 0; i < g.num; i++) {
			const sGraphicsRow &r = g.rows[i];
			CMenuEntry *e = &screen.m_aEntries[i];
			SetEntry(e, r.option, r.label ? r.label : r.choices[0], gScreens[p], first + height * i / (g.num - 1),
				r.label ? MENUALIGN_RIGHT : MENUALIGN_CENTRE);
			if (r.label)
				memcpy(e->m_EntryName, "own_", 4); // with a colon, see FindOwnText
		}
	}
}

// Back to where the page was opened
static void
LeavePage(int32 page)
{
	CMenuManager &m = FrontEndMenuManager;
	if (page == PAGE_RETRY)
		m.RequestFrontEndShutDown();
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
	if (page < 0 && action != MENUACTION_OWN_PAGE)
		return false;
	if (page >= 0 && CPad::GetPad(0)->GetTriangleJustUp()) {
		LeavePage(page);
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_BACK, 0);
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
	else if (action == OWN_STANDARDKEYS)
		KeysStandard();
	else if (action >= OWN_KEY)
		KeysWait(action - OWN_KEY);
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
	return r && r->label && action < OWN_KEY;
}

void
ChangeOwnEntry(int32 action, int32 change)
{
	if (!HasOwnChoices(action))
		return;
	const sGraphicsRow *r = FindRow(action);
	int32 num = 0;
	while (num < (int32)ARRAY_SIZE(r->choices) && r->choices[num])
		num++;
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
	return r && r->label ? TheText.Get(r->choices[GetOwnPreference(action)]) : nil;
}

void
FitOwnChoice(int32 action, uint16 *text, float x)
{
	enum { RIGHT = 474 };
	if (action < OWN_KEY || GetOwnChoice(action) == nil)
		return;
	const float width = CFont::GetStringWidth(text, true);
	if (width > RIGHT - x)
		CFont::SetScale(CFont::Details.scaleX * (RIGHT - x) / width, CFont::Details.scaleY);
}
