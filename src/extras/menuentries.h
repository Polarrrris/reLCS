// MenuEntries.cpp: a page of the menu that only the PC program has
#pragma once
#include "graphicsrows.h"
enum { MENUPAGE_OWN = 18 };	// "PS2 GRAPHICS": one of the pages that were left over from the multiplayer mode of the PSP. (8 is empty too, but means "back to the game")
enum { MENUACTION_OWN_PAGE = FIRST_OWN_PREFERENCE - 1 };	// leads there. The actions of its rows are the numbers of the options
void AddOwnEntries();		// to the table of the pages
bool ProcessOwnEntries();	// cross and triangle. true: done, nobody else may look at them
void ChangeOwnEntry(int32 action, int32 change);	// left and right
bool IsOwnEntryDark(int32 action);
uint16 *GetOwnChoice(int32 action);	// the text at the right; nil: none
