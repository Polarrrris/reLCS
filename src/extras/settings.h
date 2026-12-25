// What only the PC program lets the player choose: kept in settings.txt beside the save games. No header of the game or the system in it
#pragma once
void SettingsInit(const char *directory, bool realTime);	// with the virtual clock (tests) everything is as on the PS2 unless the environment says otherwise
bool SettingWide();		// the picture fills the window, whatever its shape; otherwise 4:3 in the middle. The entry "wide screen" of the menu. LCS_WIDE=0/1
void SetSettingWide(bool on);
bool SettingHighRate();		// pictures between the ticks of the game (fakersl/Replay.cpp). LCS_HIFPS=0/1
bool SettingFullscreen();	// LCS_FULLSCREEN=0/1, changed with Alt + Enter
void SetSettingFullscreen(bool on);
bool SettingSimple();		// short shaders for slow graphics chips, not the last bit of the PS2 (rw/gfx.cpp). LCS_SIMPLE=0/1; at the next start
bool SettingAdapt();		// the picture has the pixels of the window. LCS_SIZE=1280x800: this size, for tests without a window
bool SettingSize(unsigned int *width, unsigned int *height);	// LCS_SIZE
