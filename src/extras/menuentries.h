// MenuEntries.cpp: the pages of the menu that only the PC program has
#pragma once
#include "graphicsrows.h"
enum {
	MENUACTION_OWN_PAGE = FIRST_OWN_PREFERENCE - 1
}; // leads to one of them. The actions of its rows are the numbers of the options
void AddOwnEntries();  // to the table of the pages
bool IsOwnPage(int32 screen);
bool ProcessOwnEntries(); // cross and triangle. true: done, nobody else may look at them
void ChangeOwnEntry(int32 action, int32 change); // left and right
bool HasOwnChoices(int32 action); // left and right do something
bool IsOwnEntryDark(int32 action);
uint16 *GetOwnChoice(int32 action); // the text at the right; nil: none
void FitOwnChoice(int32 action, uint16 *text, float x); // the names of two keys can be longer than their place
