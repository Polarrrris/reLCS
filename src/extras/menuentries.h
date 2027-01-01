// MenuEntries.cpp: the pages of the menu that only the PC program has
#pragma once
#include "graphicsrows.h"
enum {
	MENUACTION_OWN_BACK = FIRST_OWN_PREFERENCE - 2, // last row of the pages in the PC style
	MENUACTION_OWN_PAGE // leads to one of them. The actions of its rows are the numbers of the options
};
void AddOwnEntries();  // to the table of the pages
bool IsOwnPage(int32 screen);
int32 ScreenOfOwnPage(int32 page);
bool ProcessOwnEntries(); // cross and triangle. true: done, nobody else may look at them
void ChangeOwnEntry(int32 action, int32 change); // left and right
bool HasOwnChoices(int32 action); // left and right do something
bool IsOwnEntryDark(int32 action);
uint16 *GetOwnChoice(int32 action); // the text at the right; nil: none
enum { KEY_PLACE = 76 }; // width of each of the places for the keys of an action
void DrawOwnKeys(
	int32 action, float x, float y, bool chosen); // behind the row, if it is one with keys; x, y: of the row
