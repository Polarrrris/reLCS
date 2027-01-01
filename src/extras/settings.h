// What only the PC program lets the player choose: kept in settings.txt beside the save games. No header of the game or
// the system in it. Each has a variable of the environment that comes before the file: Settings.cpp. The pages
// "GRAPHICS" and "PS2 GRAPHICS" of the menu (GraphicsRows.cpp) have most of them
#pragma once
enum eSetting {
	// the picture fills the window, whatever its shape; otherwise 4:3 in the middle. Instead of the entry "wide screen"
	// of the game's menu
	SETTING_WIDE,
	// pictures a second: 30 as on the PS2; others are made between the ticks of the game (fakersl/Replay.cpp); 0: that
	// of the screen; -1: as many as the computer can do
	SETTING_FRAMERATE,
	SETTING_FULLSCREEN, // also changed with Alt + Enter
	// what the PS2 does to the whole picture, all of it drawn by librw. Off: none of the ones below that say (PS2), and
	// no trails
	SETTING_PS2GRAPHICS,
	SETTING_GLOW, // (PS2) bright parts shine
	SETTING_COLOURFILTER, // (PS2) the picture over itself, softer and in the colour of the hour
	// the size at which the picture is drawn, in percent of the chosen resolution. More than 100: smoother
	SETTING_SCALE,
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
	SETTING_ANTIALIASING, // ANTIALIASING_...: samples for each pixel
	SETTING_MISSIONRETRY, // after a mission has failed the player can try again (MissionRetry.cpp)
	SETTING_MENUSTYLE, // MENUSTYLE_...
	SETTING_SHAPE, // of the picture while SETTING_WIDE is on: SHAPE_...
	SETTING_VSYNC, // every picture waits for the screen: none is torn, and there are never more than it can show
	SETTING_WINDOWWIDTH, // not full screen; 0: not chosen yet
	SETTING_WINDOWHEIGHT,
	SETTING_SCREENWIDTH, // full screen: the resolution; 0: that of the screen
	SETTING_SCREENHEIGHT,
	NUM_SETTINGS
};
// PS2: neighbouring lines are blended, as its video output does; television: and shown as soft as on one
enum { SOFTENING_NONE, SOFTENING_PS2, SOFTENING_TELEVISION };
// auto: what the graphics card can do at this size (PictureManager.cpp)
enum { ANTIALIASING_NONE, ANTIALIASING_4X, ANTIALIASING_8X, ANTIALIASING_AUTO };
enum { MENUSTYLE_PC, MENUSTYLE_PS2 }; // PcMenu.cpp
enum { NUM_SCALES = 7 };
enum { SHAPE_WINDOW, SHAPE_4_3, SHAPE_5_4, SHAPE_16_10, SHAPE_16_9, SHAPE_21_9, NUM_SHAPES };
// with the virtual clock (tests) everything is as on the PS2 unless the environment says otherwise
void SettingsInit(const char *directory, bool realTime);
int GetSetting(eSetting which);
void SetSetting(eSetting which, int value); // writes the file
void ChangeSetting(eSetting which, int value); // without the file, for what changes often
void WriteSettings();
int FrameRateIndex(); // for the menu: 30 to 240, screen, unlimited
void SetFrameRateIndex(int index);
int ScaleIndex(); // for the menu: 50 to 200 percent
int ScalePercent(int index);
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
inline int
SettingPs2(eSetting which)
{
	return GetSetting(SETTING_PS2GRAPHICS) ? GetSetting(which) : 0;
}
// the picture has the pixels of the window. LCS_SIZE=1280x800: this size, for tests without a window
bool SettingAdapt();
bool SettingSize(unsigned int *width, unsigned int *height); // LCS_SIZE
