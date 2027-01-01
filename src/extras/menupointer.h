// MenuPointer.cpp: the menu with the mouse. The PS2 has nothing like it
#pragma once
#include "types.h"
class CVector2D;

// Before the buttons of the pad are looked at, in every tick: what the mouse does becomes the chosen row and a button
void HandlePointer();
struct sPointer {
	float x, y; // as the rows of the menu have them
	bool moved, down, clicked, clickedRight;
};
bool GetMenuPointer(sPointer *p); // false: nobody uses it
bool HasChoices(int32 action); // of a row: left and right do something
int32 WordOfPage(int32 screen); // of the bar
void SeeBarWord(int32 id, float x, float y); // where a word of the bar is drawn
// The left button pulls the map, the wheel makes it larger or smaller. free: it does not move by itself. true: the
// player clicked on a place, on the screen: with the right button in the menu of the PC, otherwise with the left one
bool MovePointerOnMap(bool free, CVector2D *place);
