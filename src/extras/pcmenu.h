// The menu in the way of III and Vice City on the PC. SETTING_MENUSTYLE chooses between it and that of the PS2
#pragma once
#include "types.h"
bool IsPcMenu(); // chosen
bool IsPcMapOpen(); // the page with the map is open, not the list that leads to it
// PcMenu.cpp: the lists that lead to the pages, and what the buttons do
void PcMenuOpened(); // the menu begins with its first list
void HandlePcButtons(); // before anybody looks at them, in every tick
bool HandlePcMenu(); // true: a list is shown, not a page
bool DrawPcMenu(); // the same
void ReturnToPcMenu(); // from a page to the list that led there
void MenuStyleChanged();
// In the menu of the PS2 the statistics run by themselves as long as only their name is chosen; here they do it in
// their page, until the player moves them
bool DoTextsRun();
void StopTexts();
bool DoTextsBegin(); // true once for each time: they stand so that the page is full
// PcPages.cpp: what the pages look like
struct sPcRow {
	float left, right, y; // y: of the letters
	float half; // height of the bar that marks it, up and down from RowMiddle
	float scale; // of the letters, 1: usual
	bool centred; // one word in the middle, not a name on the left and its value on the right
};
enum { PC_LEFT, PC_MIDDLE, PC_RIGHT };
enum { PC_SLIDER_WIDTH = 80, PC_RADIO_DOWN = 5, PC_PAD_DOWN = 20 };
void GetPcRow(int32 screen, int32 row, sPcRow *r);
inline float
RowMiddle(const sPcRow &r)
{
	return r.y + 7.8f * r.scale;
}
float KeysLeft(const sPcRow &r); // the places for the keys reach from here to r.right
void DrawPcBackground();
bool DrawPcPage(); // what is behind the texts of a page. false: that of the PS2 is chosen
bool DrawPcRow(int32 row, uint16 *name, uint16 *value, int32 pass); // pass 0: behind the texts
void DrawPcBar(const sPcRow &r);
void PrintPcText(const uint16 *text, float x, float y, float width, int32 align, float scale = 1.0f); // width: at most
float PcTextWidth(const uint16 *text);
float PcTextX(float x); // texts that reach to the edges of the screen come closer
float PcTall(); // the page is this much taller than on the PS2, where the help for the buttons is below it
float PcMapDown(); // the middle of the map is this much lower
int32 PcPadDown(); // the picture of the controller too
