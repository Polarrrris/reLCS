#include "frontend.h"
#include "font.h"
#include "text.h"
#include "menukeys.h"
#include "keyrows.h"
#include "mouselook.h"
#include "../fakersl/gameside.h"
#include "../skel/keys.h"
#include "../skel/sdlinput.h"

enum { LONGEST = 40, GAP = 5 };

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

static void
NameOfHint(int32 hint, char *name)
{
	// the mouse does these two in the map, which its keys would be too long for
	static const char *const wheel[] = { "WHEEL", "MOLETTE", "MAUSRAD", "ROTELLA", "RUEDA" };
	static const char *const click[] = { "CLICK", "CLIC", "KLICK", "CLIC", "CLIC" };
	const eKeyLanguage language = KeyLanguage(GameLanguage());
	name[0] = 0;
	switch (hint) {
	case MENUHINT_SELECT:
	case MENUHINT_LEGEND: KeyName(KeysFind(SITUATION_MENU, SKELPAD_CROSS), language, name, LONGEST); break;
	case MENUHINT_BACK: KeyName(KeysFind(SITUATION_MENU, SKELPAD_TRIANGLE), language, name, LONGEST); break;
	case MENUHINT_ZOOM: strcpy(name, wheel[language]); break;
	case MENUHINT_MARKER: strcpy(name, click[language]); break;
	}
}

bool
DrawHintWithKey(int32 hint, float x, float y, int32 *width)
{
	const char *key = TextOfHint(hint);
	if (key == nil || !IsMouseUsed())
		return false;
	char name[LONGEST];
	uint16 letters[LONGEST];
	NameOfHint(hint, name);
	int32 i = 0;
	for (; name[i]; i++)
		letters[i] = GameLetter((uint8)name[i]);
	letters[i] = 0;
	uint16 *text = TheText.Get(key);
	const float nameWidth = CFont::GetStringWidth(letters, true), textWidth = CFont::GetStringWidth(text, true);
	*width = (int32)(nameWidth + GAP + textWidth);
	// "select" and "back" stand at the left with the button first, the others to the left of x with the button last
	const bool left = hint == MENUHINT_SELECT || hint == MENUHINT_BACK;
	CFont::PrintString(left ? x + nameWidth + GAP : x - *width, y, text);
	CFont::SetColor(CRGBA(253, 179, 54, 255)); // as the words of the bar
	CFont::PrintString(left ? x : x - nameWidth, y, letters);
	return true;
}
