#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "settings.h"

static const int gFrameRates[] = { 30, 40, 50, 60, 75, 90, 100, 120, 144, 165, 240, 0, -1 }; // 0: that of the screen
enum { NUM_RATES = sizeof(gFrameRates) / sizeof(gFrameRates[0]) };
static const int gPercents[] = { 50, 100, 150, 200 };
enum { NUM_PERCENTS = sizeof(gPercents) / sizeof(gPercents[0]) };
static const int gScales[NUM_SCALES] = { 50, 67, 75, 100, 125, 150, 200 };
enum { SMALLEST_SCALE = 33, LARGEST_SCALE = 200 }; // percent
enum { LARGEST_WINDOW = 16384 };

#ifdef __aarch64__
enum { HANDHELD = 1 };
#else
enum { HANDHELD = 0 };
#endif

static struct sSetting {
	const char *name, *environment;
	int value, ps2;  // ps2: value for tests (virtual clock)
	int last; // 0 to last; -1: one of gFrameRates; -2: percent, from the first to the last of gPercents; -3: from
			  // SMALLEST_SCALE to LARGEST_SCALE
	bool fixed; // by the environment: the file keeps its value (file)
	int file;
} gSettings[NUM_SETTINGS] = {
	// order of eSetting
	{ "widescreen", GAME_ENV "WIDE", 1, 0, 1 },
	{ "framerate", GAME_ENV "FRAMERATE", 0, 30, -1 },
	{ "fullscreen", GAME_ENV "FULLSCREEN", 0, 0, 1 },
	{ "ps2graphics", GAME_ENV "PS2GRAPHICS", 1, 1, 1 },
	{ "glow", GAME_ENV "GLOW", 1, 1, 1 },
	{ "colourfilter", GAME_ENV "COLOURFILTER", 1, 1, 1 },
	{ "picturescale", GAME_ENV "SCALE", 100, 100, -3 },
	{ "sharpscaling", GAME_ENV "SHARPSCALING", 0, 0, 1 },
	{ "tvsoftening", GAME_ENV "TVSOFTENING", SOFTENING_NONE, SOFTENING_NONE, SOFTENING_TELEVISION },
	{ "colours16bit", GAME_ENV "COLOURS16BIT", 0, 0, 1 },
	{ "ps2resolution", GAME_ENV "PS2RESOLUTION", 0, 0, 1 },
	{ "wholecity", GAME_ENV "WHOLECITY", !HANDHELD, 0, 1 },
	{ "drawdistance", GAME_ENV "DRAWDISTANCE", 100, 100, -2 },
	{ "pedestrians", GAME_ENV "PEDESTRIANS", 100, 100, -2 },
	{ "traffic", GAME_ENV "TRAFFIC", 100, 100, -2 },
	{ "mousesensitivity", GAME_ENV "MOUSESENSITIVITY", 100, 100, 1000 },
	{ "mouseinvert", GAME_ENV "MOUSEINVERT", 0, 0, 1 },
	{ "mouseaim", GAME_ENV "MOUSEAIM", 1, 1, 1 },
	{ "smoothedges", GAME_ENV "ANTIALIASING", HANDHELD ? ANTIALIASING_NONE : ANTIALIASING_AUTO, ANTIALIASING_NONE,
		ANTIALIASING_AUTO },
	{ "missionretry", GAME_ENV "MISSIONRETRY", 1, 0, 1 },
	{ "menustyle", GAME_ENV "MENUSTYLE", MENUSTYLE_PC, MENUSTYLE_PS2, MENUSTYLE_PS2 },
	{ "shape", GAME_ENV "SHAPE", SHAPE_WINDOW, SHAPE_WINDOW, NUM_SHAPES - 1 },
	{ "vsync", GAME_ENV "VSYNC", 1, 1, 1 },
	{ "windowwidth", GAME_ENV "WINDOWWIDTH", 0, 0, LARGEST_WINDOW },
	{ "windowheight", GAME_ENV "WINDOWHEIGHT", 0, 0, LARGEST_WINDOW },
	{ "screenwidth", GAME_ENV "SCREENWIDTH", 0, 0, LARGEST_WINDOW },
	{ "screenheight", GAME_ENV "SCREENHEIGHT", 0, 0, LARGEST_WINDOW },
};
static char gPath[600];
static bool gRealTime;

static bool
IsAllowed(const sSetting &s, int value)
{
	if (s.last >= 0)
		return value >= 0 && value <= s.last;
	if (s.last == -2)
		return value >= gPercents[0] && value <= gPercents[NUM_PERCENTS - 1];
	if (s.last == -3)
		return value >= SMALLEST_SCALE && value <= LARGEST_SCALE;
	for (int rate : gFrameRates)
		if (rate == value)
			return true;
	return false;
}

void
WriteSettings()
{
	char temporary[620];
	if (gPath[0] == 0)
		return;
	snprintf(temporary, sizeof(temporary), "%s.new", gPath);
	FILE *f = fopen(temporary, "w");
	if (f == nullptr)
		return;
	bool good = true;
	for (const sSetting &s : gSettings)
		good &= fprintf(f, "%s %d\n", s.name, s.fixed ? s.file : s.value) > 0;
	good &= fclose(f) == 0;
#ifdef _WIN32
	if (good)
		remove(gPath); // rename does not replace
#endif
	if (good)
		rename(temporary, gPath);
	else
		remove(temporary);
}

void
SettingsInit(const char *directory, bool realTime)
{
	gRealTime = realTime;
	if (!realTime)
		for (sSetting &s : gSettings)
			s.value = s.ps2;
	else if (directory && *directory) {
		snprintf(gPath, sizeof(gPath), "%s/settings.txt", directory);
		if (FILE *f = fopen(gPath, "r")) {
			char line[200], name[100];
			int value;
			while (fgets(line, sizeof(line), f)) {
				if (sscanf(line, "%99s %d", name, &value) == 2) {
					// up to version 1.1: 0 for 30 pictures, 1 for as many as the screen shows
					if (strcmp(name, "highrate") == 0)
						gSettings[SETTING_FRAMERATE].value = value ? 0 : 30;
					if (strcmp(name, "resolution") ==
						0) // up to version 1.1: 0: 640 x 448, 1: 1280 x 896, 2: that of the screen
						gSettings[SETTING_PS2RESOLUTION].value = value == 0;
					// version 1.0: it was off unless the player had chosen it
					if (strcmp(name, "antialiasing") == 0 && (value == ANTIALIASING_4X || value == ANTIALIASING_8X))
						gSettings[SETTING_ANTIALIASING].value = value;
					// version 1.0: a half, three quarters or all
					if (strcmp(name, "scale") == 0 && value >= 0 && value <= 2)
						gSettings[SETTING_SCALE].value = value == 2 ? 100 : 50 + 25 * value;
					for (sSetting &s : gSettings)
						if (strcmp(s.name, name) == 0 && IsAllowed(s, value))
							s.value = value;
				}
			}
			fclose(f);
		}
		WriteSettings(); // so that there is something to edit, also what is new since then
	}
	for (sSetting &s : gSettings) {
		const char *e = getenv(s.environment);
		s.file = s.value;
		if (e && *e && IsAllowed(s, atoi(e))) {
			s.value = atoi(e);
			s.fixed = true;
		}
	}
	if (const char *e = getenv(GAME_ENV "HIFPS")) // 0/1, as "highrate"
		if (*e) {
			gSettings[SETTING_FRAMERATE].value = atoi(e) ? 0 : 30;
			gSettings[SETTING_FRAMERATE].fixed = true;
		}
}

int
GetSetting(eSetting which)
{
	return gSettings[which].value;
}

void
SetSetting(eSetting which, int value)
{
	sSetting &s = gSettings[which];
	if (s.value == value || !IsAllowed(s, value))
		return;
	s.value = value;
	s.fixed = false; // the player has decided
	WriteSettings();
}

void
ChangeSetting(eSetting which, int value)
{
	if (IsAllowed(gSettings[which], value))
		gSettings[which].value = value;
}

int
FrameRateIndex()
{
	int i = 0;
	while (i < NUM_RATES - 1 && gFrameRates[i] != gSettings[SETTING_FRAMERATE].value)
		i++;
	return i;
}

void
SetFrameRateIndex(int index)
{
	if (index >= 0 && index < NUM_RATES)
		SetSetting(SETTING_FRAMERATE, gFrameRates[index]);
}

int
ScaleIndex()
{
	int i = 0;
	while (i < NUM_SCALES - 1 && gScales[i] < gSettings[SETTING_SCALE].value)
		i++;
	return i;
}

int
ScalePercent(int index)
{
	return gScales[index < 0 ? 0 : index < NUM_SCALES ? index : NUM_SCALES - 1];
}

int
PercentIndex(eSetting which)
{
	int i = 0;
	while (i < NUM_PERCENTS - 1 && gPercents[i] < gSettings[which].value)
		i++;
	return i;
}

void
SetPercentIndex(eSetting which, int index)
{
	if (index >= 0 && index < NUM_PERCENTS)
		SetSetting(which, gPercents[index]);
}

bool
SettingSize(unsigned int *width, unsigned int *height)
{
	static const char *size = getenv(GAME_ENV "SIZE");
	return size && sscanf(size, "%ux%u", width, height) == 2 && *width >= 64 && *height >= 64 && *width <= 8192 &&
		*height <= 8192;
}
bool
SettingAdapt()
{
	unsigned int w, h;
	return gRealTime || SettingSize(&w, &h);
}
