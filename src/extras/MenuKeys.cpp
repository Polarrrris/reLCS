#include "frontend.h"
#include "font.h"
#include "text.h"
#include "menukeys.h"
#include "keysigns.h"
#include "mouselook.h"
#include "../skel/keys.h"
#include "../skel/sdlinput.h"

enum { GAP = 2 };

static const char *
TextOfHint(int32 hint)
{
	switch (hint) {
	case MENUHINT_SELECT: return "FEI_SEL";
	case MENUHINT_BACK: return "FEI_BAC";
	case MENUHINT_ZOOM: return "FEI_ZOO";
	case MENUHINT_MARKER: return CMenuManager::m_bMapTargetSet ? "FEI_TA2" : "FEI_TA1";
	case MENUHINT_LEGEND: return CMenuManager::m_PrefsShowLegends ? "FEI_LE2" : "FEI_LE1";
	}
	return nil; // the arrows are keys too: they stay
}

static int32
SignOfHint(int32 hint)
{
	switch (hint) {
	case MENUHINT_SELECT:
	case MENUHINT_LEGEND: return KeysFind(SITUATION_MENU, SKELPAD_CROSS);
	case MENUHINT_BACK: return KeysFind(SITUATION_MENU, SKELPAD_TRIANGLE);
	case MENUHINT_ZOOM: return SIGN_WHEEL; // the mouse does these two in the map
	case MENUHINT_MARKER: return KEY_MOUSE_LEFT;
	}
	return KEY_NONE;
}

bool
DrawHintWithKey(int32 hint, float x, float y, int32 *width)
{
	const char *key = TextOfHint(hint);
	if (key == nil || !IsMouseUsed())
		return false;
	uint16 letters[2];
	AddKeySign(letters, SignOfHint(hint));
	uint16 *text = TheText.Get(key);
	const float nameWidth = CFont::GetStringWidth(letters, true), textWidth = CFont::GetStringWidth(text, true);
	*width = (int32)(nameWidth + GAP + textWidth);
	// "select" and "back" stand at the left with the button first, the others to the left of x with the button last
	const bool left = hint == MENUHINT_SELECT || hint == MENUHINT_BACK;
	CFont::PrintString(left ? x + nameWidth + GAP : x - *width, y, text);
	CFont::PrintString(left ? x : x - nameWidth, y, letters);
	return true;
}
