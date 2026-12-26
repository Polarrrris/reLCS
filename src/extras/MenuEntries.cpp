// The page "PS2 GRAPHICS", as in reVC and in VCS: what the PC program lets the player choose about the picture. The page for the display gets one more row that leads to it.
// The pages of LCS are a table in the program (aScreens in Frontend.cpp), so ours is one more of them; Frontend.cpp draws it like the others and asks here for what it does not know
#include "frontend.h"
#include "pad.h"
#include "text.h"
#include "dmaudio.h"
#include "menuentries.h"

static int32 gOwnRow;	// in the page for the display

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
	enum { TOP = 40, BOTTOM = 193 };
	CMenuEntry *display = aScreens[MENUPAGE_DISPLAY].m_aEntries;
	int32 last = 0;
	if(gOwnRow)
		return;
	while(display[last].m_Action != MENUACTION_SCREENPOSITION)
		last++;
	// before the last row, which stays where it is; the others get a little closer
	const int32 top = display[0].m_Y, height = display[last].m_Y - top;
	gOwnRow = last++;
	display[last] = display[gOwnRow];
	SetEntry(&display[gOwnRow], MENUACTION_OWN_PAGE, "OWN_PS2", MENUPAGE_OWN, 0, MENUALIGN_CENTRE);
	for(int32 i = 1; i < last; i++)
		display[i].m_Y = top + (height * i + last / 2) / last;

	strcpy(aScreens[MENUPAGE_OWN].m_ScreenName, "OWN_TIT");
	for(int32 i = 0; i < NUM_GRAPHICS_ROWS; i++){
		const sGraphicsRow &r = gGraphicsRows[i];
		CMenuEntry *e = &aScreens[MENUPAGE_OWN].m_aEntries[i];
		SetEntry(e, r.option, r.label ? r.label : r.choices[0], MENUPAGE_OWN, TOP + (BOTTOM - TOP) * i / (NUM_GRAPHICS_ROWS - 1), r.label ? MENUALIGN_RIGHT : MENUALIGN_CENTRE);
		if(r.label)
			memcpy(e->m_EntryName, "own_", 4);	// with a colon, see FindOwnText
	}
}

static const sGraphicsRow *
FindRow(int32 action)
{
	for(const sGraphicsRow &r : gGraphicsRows)
		if(r.option == action)
			return &r;
	return nil;
}

bool
ProcessOwnEntries()
{
	CMenuManager &m = FrontEndMenuManager;
	const int32 action = aScreens[m.m_nCurrScreen].m_aEntries[m.m_nCurrOption].m_Action;
	const bool own = m.m_nCurrScreen == MENUPAGE_OWN;
	if(!own && (m.m_nCurrScreen != MENUPAGE_DISPLAY || action != MENUACTION_OWN_PAGE))
		return false;
	if(own && CPad::GetPad(0)->GetTriangleJustUp()){
		m.ChangeScreen(MENUPAGE_DISPLAY);
		m.m_nCurrOption = gOwnRow;
		DMAudio.PlayFrontEndSound(197, 0);
		return true;
	}
	if(!CPad::GetPad(0)->GetCrossJustDown_())
		return false;
	if(m.m_nTextAlpha != 255)
		return true;
	if(!own)
		m.ChangeScreen(MENUPAGE_OWN);
	else if(action == OWN_ORIGINAL)
		LikeTheOriginal();
	else
		return true;
	DMAudio.PlayFrontEndSound(195, 0);
	return true;
}

void
ChangeOwnEntry(int32 action, int32 change)
{
	const sGraphicsRow *r = FindRow(action);
	if(r == nil || r->label == nil)
		return;
	int32 num = 0;
	while(num < (int32)ARRAY_SIZE(r->choices) && r->choices[num])
		num++;
	SetOwnPreference(action, (GetOwnPreference(action) + change + num) % num);
}

bool
IsOwnEntryDark(int32 action)
{
	const sGraphicsRow *r = FindRow(action);
	return r && r->needsPs2 && !GetSetting(SETTING_PS2GRAPHICS);
}

uint16 *
GetOwnChoice(int32 action)
{
	const sGraphicsRow *r = FindRow(action);
	return r && r->label ? TheText.Get(r->choices[GetOwnPreference(action)]) : nil;
}
