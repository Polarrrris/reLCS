// GraphicsRows.cpp: what the pages "GRAPHICS" (how the picture comes to this screen) and "PS2 GRAPHICS" (what it looks
// like on the PS2) of the menu let the player choose, for both games. The pages themselves are in MenuRows.cpp and
// MenuEntries.cpp, because the two menus have nothing in common
#pragma once
#include "types.h"
#include "settings.h"
enum { FIRST_OWN_PREFERENCE = 100 }; // from here on the numbers are ours, not those of the game
enum {
	OWN_PS2GRAPHICS = FIRST_OWN_PREFERENCE,
	OWN_FRAMERATE,
	OWN_RESOLUTION,
	OWN_SHAPE,
	OWN_SCALING,
	OWN_SOFTENING,
	OWN_COLOURS16,
	OWN_GLOW,
	OWN_FILTER,
	OWN_PS2RESOLUTION,
	OWN_TRAILS,
	OWN_ORIGINAL,
	OWN_WHOLECITY,
	OWN_DRAWDISTANCE,
	OWN_PEDESTRIANS,
	OWN_TRAFFIC,
	OWN_ANTIALIASING,
	OWN_MISSIONRETRY, // not in one of our pages but in that for the display
	OWN_TRYAGAIN, // the two answers after a mission
	OWN_GOON,
	OWN_SCREENMODE,
	OWN_VSYNC,
	OWN_RENDERSCALE,
	OWN_MENUSTYLE // as OWN_MISSIONRETRY
};
struct sGraphicsRow {
	int32 option;
	const char *label; // keys of texts, see FindOwnText. nil: one word in the middle that is pressed
	const char *choices[14];
	eSetting setting; // NUM_SETTINGS: not simply the value of one
	bool needsPs2;  // dark and without effect while PS2 graphics are off
};
enum {
	PAGE_GRAPHICS,
	PAGE_PS2GRAPHICS,
	NUM_GRAPHICS_PAGES,
	PAGE_MOUSE = NUM_GRAPHICS_PAGES, // KeyRows.cpp has this one and
	PAGE_KEYS, // four with the keys, order of eKeyPage
	PAGE_STANDARDKEYS = PAGE_KEYS + 4, // really?
	PAGE_RETRY, // made when it is needed (MissionRetry.cpp)
	NUM_OWN_PAGES,
	MAX_GRAPHICS_ROWS = 12
};
struct sGraphicsPage {
	const char *title, *entry; // entry: the row that leads there, in the page for the display
	sGraphicsRow rows[MAX_GRAPHICS_ROWS];
	int32 num;
};
extern const sGraphicsPage gGraphicsPages[NUM_GRAPHICS_PAGES];
extern const sGraphicsRow gMissionRetryRow, gMenuStyleRow;
const sGraphicsPage &GetOwnPage(int32 page); // of all
const sGraphicsRow *FindGraphicsRow(int32 id); // nil: not one of ours
void ApplyWorldSettings(); // World.cpp, after the draw distance or the number of people or cars was changed
bool IsRowDark(const sGraphicsRow &row);  // has no effect just now
int32 GetOwnPreference(int32 id);
void SetOwnPreference(int32 id, int32 value);
void LikeTheOriginal();
uint16 *FindOwnText(const char *key); // nil: not one of ours (Text.cpp)
