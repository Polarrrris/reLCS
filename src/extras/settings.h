// What only the PC program lets the player choose: kept in settings.txt beside the save games. No header of the game or
// the system in it. Each has a variable of the environment that comes before the file: Settings.cpp. The pages
// "GRAPHICS" and "PS2 GRAPHICS" of the menu (GraphicsRows.cpp) have most of them
#pragma once
enum eSetting {
	SETTING_WIDE, // the picture fills the window, whatever its shape; otherwise 4:3 in the middle. Instead of the entry
				  // "wide screen" of the game's menu
	SETTING_FRAMERATE, // pictures a second: 30 as on the PS2; others are made between the ticks of the game
					   // (fakersl/Replay.cpp); 0: that of the screen
	SETTING_FULLSCREEN, // changed with Alt + Enter
	SETTING_SIMPLE, // short shaders for slow graphics chips, not the last bit of the PS2 (rw/gfx.cpp). At the next
					// start. The environment only says what it is until the player chooses in the menu
	SETTING_PS2GRAPHICS, // what the PS2 does to the whole picture, all of it drawn by librw. Off: none of the ones
						 // below that say (PS2), and no trails
	SETTING_GLOW, // (PS2) bright parts shine
	SETTING_COLOURFILTER, // (PS2) the picture over itself, softer and in the colour of the hour
	SETTING_SCALE, // the size at which the picture is drawn, as a part of the one that is shown: PictureSize
	SETTING_SHARPSCALING, // 1: pixels with hard edges
	SETTING_TVSOFTENING, // (PS2) SOFTENING_...
	SETTING_COLOURS16BIT, // (PS2) dithered
	SETTING_PS2RESOLUTION, // (PS2) drawn with 640 x 448 pixels, whatever SETTING_SCALE says
	SETTING_WHOLECITY, // near models everywhere, not those of one sector after the other (fakersl/WholeCity.cpp)
	// percent of what the PS2 has: how far things are seen, how many people and cars are about (extras/World.cpp)
	SETTING_DRAWDISTANCE,
	SETTING_PEDESTRIANS,
	SETTING_TRAFFIC,
	SETTING_MOUSESENSITIVITY, // percent
	SETTING_MOUSEINVERT, // forward looks down
	// 1: with the mouse the player aims where he looks; 0: at the next enemy, as with a controller
	SETTING_MOUSEAIM,
	SETTING_ANTIALIASING, // drawn larger and made smaller: 1: twice as many pixels, 2: four times as many
	SETTING_MISSIONRETRY, // after a mission has failed the player can try again (MissionRetry.cpp)
	NUM_SETTINGS
};
// PS2: neighbouring lines are blended, as its video output does; television: and shown as soft as on one
enum { SOFTENING_NONE, SOFTENING_PS2, SOFTENING_TELEVISION };
enum { SCALE_HALF, SCALE_THREE_QUARTERS, SCALE_FULL, NUM_SCALES }; // full: as many pixels as are shown
void SettingsInit(const char *directory,
	bool realTime); // with the virtual clock (tests) everything is as on the PS2 unless the environment says otherwise
int GetSetting(eSetting which);
void SetSetting(eSetting which, int value); // writes the file
int FrameRateIndex(); // for the menu: 30, 40, 60, 90, 120, screen
void SetFrameRateIndex(int index);
int PercentIndex(eSetting which); // for the menu: 50, 100, 150, 200
void SetPercentIndex(eSetting which, int index);
inline bool
SettingWide()
{
	return GetSetting(SETTING_WIDE) != 0;
}
inline bool
SettingHighRate()
{
	return GetSetting(SETTING_FRAMERATE) != 30;
}
inline bool
SettingSimple()
{
	return GetSetting(SETTING_SIMPLE) != 0;
}
inline int
SettingPs2(eSetting which)
{
	return GetSetting(SETTING_PS2GRAPHICS) ? GetSetting(which) : 0;
}
bool
SettingAdapt(); // the picture has the pixels of the window. LCS_SIZE=1280x800: this size, for tests without a window
bool SettingSize(unsigned int *width, unsigned int *height); // LCS_SIZE
