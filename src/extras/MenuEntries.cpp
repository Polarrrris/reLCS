// The pages "GRAPHICS" and "PS2 GRAPHICS", as in VCS: what the PC program lets the player choose about the picture. The
// page for the display gets two rows that lead to them. The pages of LCS are a table in the program (aScreens in
// Frontend.cpp), so ours are two more of them; Frontend.cpp draws it like the others and asks here for what it does not
// know
#include "frontend.h"
#include "pad.h"
#include "text.h"
#include "dmaudio.h"
#include "menuentries.h"

static int32 gOwnRow; // the first of the two in the page for the display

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

static bool
IsOwnPage(int32 page)
{
	return page >= MENUPAGE_OWN && page <= MENUPAGE_OWN_LAST;
}

void
AddOwnEntries()
{
	enum { TOP = 44, BOTTOM = 192 };
	CMenuEntry *display = aScreens[MENUPAGE_DISPLAY].m_aEntries;
	if (gOwnRow)
		return;
	// the row of the game for the wide screen goes, the first of our page is that. Ours come before the last one, which
	// stays where it is like the first one
	int32 num = 0, last = 0;
	while (display[last].m_Action != MENUACTION_SCREENPOSITION)
		last++;
	const int32 top = display[0].m_Y, height = display[last].m_Y - top;
	const CMenuEntry position = display[last];
	for (int32 i = 0; i < last; i++)
		if (display[i].m_Action != MENUACTION_WIDESCREEN)
			display[num++] = display[i];
	gOwnRow = num;
	for (int32 i = 0; i < NUM_GRAPHICS_PAGES; i++)
		SetEntry(&display[num++], MENUACTION_OWN_PAGE, gGraphicsPages[i].entry, MENUPAGE_OWN + i, 0, MENUALIGN_CENTRE);
	display[num] = position;
	for (int32 i = 1; i < num; i++)
		display[i].m_Y = top + (height * i + num / 2) / num;

	for (int32 p = 0; p < NUM_GRAPHICS_PAGES; p++) {
		const sGraphicsPage &g = gGraphicsPages[p];
		strcpy(aScreens[MENUPAGE_OWN + p].m_ScreenName, g.title);
		for (int32 i = 0; i < g.num; i++) {
			const sGraphicsRow &r = g.rows[i];
			CMenuEntry *e = &aScreens[MENUPAGE_OWN + p].m_aEntries[i];
			SetEntry(e, r.option, r.label ? r.label : r.choices[0], MENUPAGE_OWN + p,
				TOP + (BOTTOM - TOP) * i / (g.num - 1), r.label ? MENUALIGN_RIGHT : MENUALIGN_CENTRE);
			if (r.label)
				memcpy(e->m_EntryName, "own_", 4); // with a colon, see FindOwnText
		}
	}
}

bool
ProcessOwnEntries()
{
	CMenuManager &m = FrontEndMenuManager;
	const CMenuEntry &entry = aScreens[m.m_nCurrScreen].m_aEntries[m.m_nCurrOption];
	const int32 action = entry.m_Action;
	const bool own = IsOwnPage(m.m_nCurrScreen);
	if (!own && (m.m_nCurrScreen != MENUPAGE_DISPLAY || action != MENUACTION_OWN_PAGE))
		return false;
	if (own && CPad::GetPad(0)->GetTriangleJustUp()) {
		const int32 page = m.m_nCurrScreen - MENUPAGE_OWN;
		m.ChangeScreen(MENUPAGE_DISPLAY);
		m.m_nCurrOption = gOwnRow + page;
		DMAudio.PlayFrontEndSound(197, 0);
		return true;
	}
	if (!CPad::GetPad(0)->GetCrossJustDown_())
		return false;
	if (m.m_nTextAlpha != 255)
		return true;
	if (!own)
		m.ChangeScreen(entry.m_TargetMenu);
	else if (action == OWN_ORIGINAL)
		LikeTheOriginal();
	else
		return true;
	DMAudio.PlayFrontEndSound(195, 0);
	return true;
}

void
ChangeOwnEntry(int32 action, int32 change)
{
	const sGraphicsRow *r = FindGraphicsRow(action);
	if (r == nil || r->label == nil)
		return;
	int32 num = 0;
	while (num < (int32)ARRAY_SIZE(r->choices) && r->choices[num])
		num++;
	SetOwnPreference(action, (GetOwnPreference(action) + change + num) % num);
}

bool
IsOwnEntryDark(int32 action)
{
	const sGraphicsRow *r = FindGraphicsRow(action);
	return r && IsRowDark(*r);
}

uint16 *
GetOwnChoice(int32 action)
{
	const sGraphicsRow *r = FindGraphicsRow(action);
	return r && r->label ? TheText.Get(r->choices[GetOwnPreference(action)]) : nil;
}
