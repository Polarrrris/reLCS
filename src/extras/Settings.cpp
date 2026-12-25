#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "settings.h"

static struct sSetting { const char *name, *environment; int value; bool fixed; } gSettings[] = {	// fixed: by the environment, not written to the file
	{ "widescreen", "LCS_WIDE", 1, false }, { "highrate", "LCS_HIFPS", 1, false }, { "fullscreen", "LCS_FULLSCREEN", 0, false },
	{ "simpleshaders", "LCS_SIMPLE", 0, false } };
enum { WIDE, HIGHRATE, FULLSCREEN, SIMPLE, NUM_SETTINGS };
static char gPath[600];
static bool gRealTime;

static void
Write()
{
	char temporary[620];
	if(gPath[0] == 0) return;
	snprintf(temporary, sizeof(temporary), "%s.new", gPath);
	FILE *f = fopen(temporary, "w");
	if(f == nullptr) return;
	bool good = true;
	for(const sSetting &s : gSettings) good &= fprintf(f, "%s %d\n", s.name, s.value) > 0;
	good &= fclose(f) == 0;
#ifdef _WIN32
	if(good) remove(gPath);	// rename does not replace
#endif
	if(good) rename(temporary, gPath);
	else remove(temporary);
}

void
SettingsInit(const char *directory, bool realTime)
{
	gRealTime = realTime;
	if(!realTime)
		for(sSetting &s : gSettings) s.value = 0;
	else if(directory && *directory){
		snprintf(gPath, sizeof(gPath), "%s/settings.txt", directory);
		if(FILE *f = fopen(gPath, "r")){
			char line[200], name[100];
			int value;
			while(fgets(line, sizeof(line), f))
				if(sscanf(line, "%99s %d", name, &value) == 2)
					for(sSetting &s : gSettings)
						if(strcmp(s.name, name) == 0) s.value = value != 0;
			fclose(f);
		}else
			Write();	// so that there is something to edit
	}
	for(sSetting &s : gSettings)
		if(const char *e = getenv(s.environment))
			if(*e){ s.value = atoi(e) != 0; s.fixed = true; }
}

static void
Set(int which, bool on)
{
	sSetting &s = gSettings[which];
	if(s.value == (int)on) return;
	s.value = on;
	if(!s.fixed) Write();
}

bool SettingWide() { return gSettings[WIDE].value != 0; }
void SetSettingWide(bool on) { Set(WIDE, on); }
bool SettingHighRate() { return gSettings[HIGHRATE].value != 0; }
bool SettingSimple() { return gSettings[SIMPLE].value != 0; }
bool SettingFullscreen() { return gSettings[FULLSCREEN].value != 0; }
void SetSettingFullscreen(bool on) { Set(FULLSCREEN, on); }

bool
SettingSize(unsigned int *width, unsigned int *height)
{
	static const char *size = getenv("LCS_SIZE");
	return size && sscanf(size, "%ux%u", width, height) == 2 && *width >= 64 && *height >= 64 && *width <= 8192 && *height <= 8192;
}
bool SettingAdapt() { unsigned int w, h; return gRealTime || SettingSize(&w, &h); }
