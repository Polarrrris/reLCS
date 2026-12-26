// GraphicsRows.cpp: what the page "PS2 GRAPHICS" of the menu lets the player choose about the picture, for both games. The page itself is in MenuRows.cpp, because the two menus have nothing in common
#pragma once
#include "types.h"
#include "settings.h"
enum { FIRST_OWN_PREFERENCE = 100 };	// from here on the numbers are ours, not those of the game
enum { OWN_PS2GRAPHICS = FIRST_OWN_PREFERENCE, OWN_FRAMERATE, OWN_RESOLUTION, OWN_SHAPE, OWN_SCALING, OWN_SHADERS, OWN_SOFTENING, OWN_COLOURS16, OWN_GLOW, OWN_FILTER, OWN_ORIGINAL };
struct sGraphicsRow {
	int32 option;
	const char *label;	// keys of texts, see FindOwnText. nil: one word in the middle that is pressed
	const char *choices[7];
	eSetting setting;	// NUM_SETTINGS: not simply the value of one
	bool needsPs2;		// dark and without effect while PS2 graphics are off
};
enum { NUM_GRAPHICS_ROWS = 11 };
extern const sGraphicsRow gGraphicsRows[NUM_GRAPHICS_ROWS];
int32 GetOwnPreference(int32 id);
void SetOwnPreference(int32 id, int32 value);
void LikeTheOriginal();
uint16 *FindOwnText(const char *key);	// nil: not one of ours (Text.cpp)
