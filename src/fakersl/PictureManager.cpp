// PictureManager.cpp : the pictures of the program: size and names, the end of a picture, the vertical blank
// (game/PictureManager.cpp of the original). As in the original there are three areas in the memory of the GS, known by
// their first page: the picture that is shown (0), the one that is drawn, its depth. Here they are names for surfaces
// (GetSurface). The shown picture stays a surface of its own: blur and the start of scenes read the last picture from
// it.
#include "fakersl.h"
#include "../extras/picturefiles.h"
#include "../extras/settings.h"
#include "gameside.h"
#include "replay.h"

enum { CLEAR_DEPTH = 1, CLEAR_COLOUR = 2 };
enum { CAUSE_VBLANK = 2, CAUSE_VBLANK_END = 3 };

void ResetGsContexts(uint32 picturePage, uint32 depthPage); // Display.cpp
void PlatformShowPicture();
void PlatformWait();
extern bool gRealTime;

struct sScreen {
	int32 drawnPage, depthPage, freePage;
	int32 width, height, format, depthFormat;
	int32 clear; // CLEAR_...
	int32 offsetX, offsetY; // where the television shows the picture; a window needs no such thing, only kept
};
static sScreen gScreen;
static int32 (*gVBlankCallbacks[8])(void *);
static void *gVBlankData[8];
static int32 gVBlankHandler = -1, gVBlankEndHandler = -1;
static volatile int32 gVBlank, gVBlankCount;

// Number of pages that a picture takes; 0x2 in the format: 16 bits a pixel
static int32
GetNumPages(int32 width, int32 height, int32 format)
{
	return (width + 63) / 64 * (format & 2 ? (height + 63) / 64 : (height + 31) / 32);
}

static gfx::Surface *
GetPicture(int32 page)
{
	return GetSurface(page << 11, gScreen.width, gScreen.height, true);
}

// ----- vertical blank
static int32
VBlankHandler(int32 cause)
{
	gVBlank = cause == CAUSE_VBLANK;
	if (gVBlank) {
		gVBlankCount++;
		for (int32 i = 0; i < 8; i++)
			if (gVBlankCallbacks[i])
				gVBlankCallbacks[i](gVBlankData[i]);
	}
	return 0;
}

int32
GetVBlankCount()
{
	return gVBlankCount;
}

void
WaitForVBlank()
{
	while (!gVBlank)
		PlatformWait();
	gVBlank = false;
}

void
AddVBlankCallback(int32 (*function)(void *), void *data)
{
	for (int32 i = 0; i < 8; i++)
		if (gVBlankCallbacks[i] == nil) {
			gVBlankCallbacks[i] = function;
			gVBlankData[i] = data;
			break;
		}
}

// ----- the pictures
// interlace and kind of the television do not count here. The picture that is shown has the size of the one that is
// drawn: the game asks for nothing else
void
CreateOffscreenTextures(int32 interlace, int32 kind, int16 displayWidth, int16 displayHeight, int16 displayFormat,
	int16 width, int16 height, int16 format, int16 depthFormat)
{
	gScreen.width = width;
	gScreen.height = height;
	gScreen.format = format;
	gScreen.depthFormat = depthFormat;
	gScreen.drawnPage = GetNumPages(displayWidth, displayHeight, displayFormat); // behind the one that is shown
	gScreen.depthPage = gScreen.drawnPage + GetNumPages(width, height, format);
	gScreen.freePage = gScreen.depthPage + GetNumPages(width, height, depthFormat);
	gScreen.clear = CLEAR_DEPTH | CLEAR_COLOUR;
	if (gVBlankHandler < 0) {
		gVBlankHandler = AddInterruptHandler(CAUSE_VBLANK, VBlankHandler, 0, nil);
		gVBlankEndHandler = AddInterruptHandler(CAUSE_VBLANK_END, VBlankHandler, 0, nil);
	}
	ResetGsContexts(gScreen.drawnPage, gScreen.depthPage);
}

bool
DestroyOffscreenTextures()
{
	if (gVBlankHandler < 0)
		return false;
	RemoveInterruptHandler(CAUSE_VBLANK, gVBlankHandler);
	RemoveInterruptHandler(CAUSE_VBLANK_END, gVBlankEndHandler);
	gVBlankHandler = gVBlankEndHandler = -1;
	return true;
}

// Not through the registers of the game: the original sends this copy past them too, and nothing of it may stay behind
// for the next picture
static void
CopyToShownPicture(gfx::Surface *from, gfx::Surface *to)
{
	gfx::State state;
	memset(&state, 0, sizeof(state));
	state.test = 0x30000; // no depth test
	state.zbuf = 1ULL << 32; // and no depth written
	state.frame = gScreen.width >> 6 << 16;
	state.tex0 =
		10ULL << 26 | 9ULL << 30 | 1ULL << 34 | 1ULL << 35; // 1024 * 512, with alpha, decal: the colours as they are
	state.scissor = (uint64)(gScreen.height - 1) << 48 | (gScreen.width - 1) << 16;
	state.prim = PRIM_TME;
	state.textureSurface = from;
	state.target = to;
	const float w = gScreen.width, h = gScreen.height, s0 = 0.5f / 1024.0f, t0 = 0.5f / 512.0f, s = s0 + w / 1024.0f,
				t = t0 + h / 512.0f;
	const gfx::ScreenVertex corners[4] = { { 0.0f, 0.0f, 0.0f, 255.0f, s0, t0, 1.0f, { 128, 128, 128, 128 } },
		{ w, 0.0f, 0.0f, 255.0f, s, t0, 1.0f, { 128, 128, 128, 128 } },
		{ 0.0f, h, 0.0f, 255.0f, s0, t, 1.0f, { 128, 128, 128, 128 } },
		{ w, h, 0.0f, 255.0f, s, t, 1.0f, { 128, 128, 128, 128 } } };
	gfx::DrawScreen(state, gfx::TRIANGLE_STRIP, corners, 4, nil, 0);
}

// ----- the size of the window
static float gAspect = 16.0f / 9.0f;
float
PictureAspect()
{
	return gAspect;
}

uint32
WantedEffects()
{
	if (!GetSetting(SETTING_PS2GRAPHICS))
		return 0;
	return gfx::EFFECT_TRAILS | (GetSetting(SETTING_GLOW) ? gfx::EFFECT_BLOOM : 0) |
		(GetSetting(SETTING_COLOURFILTER) ? gfx::EFFECT_LAYERS
										  : 0); // the trails have their own entry in the game's menu
}

// The size at which the picture is drawn, for the menu as well. shown: what it covers of the window: all, or the
// largest 4:3 that fits. False: there is no window to follow
static bool
PictureSize(int32 scale, gfx::Word *width, gfx::Word *height, gfx::Word *shownWidth, gfx::Word *shownHeight)
{
	gfx::Word w, h;
	if (!SettingAdapt() || !(SettingSize(&w, &h) || (gfx::GetWindowSize(&w, &h), w >= 64 && h >= 64)))
		return false;
	if (!IsWideWanted()) {
		if (w * 3 > h * 4)
			w = (h * 4 + 1) / 3;
		else
			h = (w * 3 + 2) / 4;
	}
	*shownWidth = w;
	*shownHeight = h;
	switch (scale) {
	case SCALE_HALF:
		w = w / 2 & ~1;
		h = h / 2 & ~1;
		break;
	case SCALE_THREE_QUARTERS:
		w = w * 3 / 4 & ~1;
		h = h * 3 / 4 & ~1;
		break;
	}
	if (SettingPs2(SETTING_PS2RESOLUTION)) {
		w = FAKERSL_PICTURE_WIDTH;
		h = FAKERSL_PICTURE_HEIGHT;
	}
	*width = w;
	*height = h;
	return true;
}

void
GetPictureSize(int32 scale, uint32 *width, uint32 *height)
{
	gfx::Word w = FAKERSL_PICTURE_WIDTH, h = FAKERSL_PICTURE_HEIGHT, shownWidth, shownHeight;
	PictureSize(scale, &w, &h, &shownWidth, &shownHeight);
	*width = w;
	*height = h;
}

// From a place in the window, 0 to 1, to the place in the picture
void
WindowToPicture(float *x, float *y)
{
	gfx::Word w, h, shownWidth, shownHeight, width, height;
	if (IsWideWanted() || !PictureSize(0, &w, &h, &shownWidth, &shownHeight))
		return;
	if (!SettingSize(&width, &height))
		gfx::GetWindowSize(&width, &height);
	*x = 0.5f + (*x - 0.5f) * width / shownWidth;
	*y = 0.5f + (*y - 0.5f) * height / shownHeight;
}

// Poles, railings and fences far away are thinner than a pixel, and come and go at every step without more samples.
// By itself (ANTIALIASING_AUTO) as many as the card can surely do: a Steam Deck does 8 for each of its million pixels,
// 90 times a second
static uint32
SamplesPerPixel(gfx::Word width, gfx::Word height)
{
	if (SettingPs2(SETTING_PS2RESOLUTION))
		return 1;
	switch (GetSetting(SETTING_ANTIALIASING)) {
	case ANTIALIASING_4X: return 4;
	case ANTIALIASING_8X: return 8;
	case ANTIALIASING_AUTO: {
		const uint32 most = gfx::HasOwnMemory() ? 34000000 : 10000000;
		uint32 samples = 8;
		while (samples > 1 && width * height * samples > most)
			samples /= 2;
		return samples;
	}
	}
	return 1;
}

// Between two pictures: what the player wants
static void
FollowWindow()
{
	gfx::Word w, h, shownWidth, shownHeight;
	if (!PictureSize(GetSetting(SETTING_SCALE), &w, &h, &shownWidth, &shownHeight))
		return;
	gfx::Output o;
	memset(&o, 0, sizeof(o));
	if (IsWideWanted())
		gAspect = (float)shownWidth / shownHeight;
	else {
		o.shownWidth = shownWidth;
		o.shownHeight = shownHeight;
	}
	o.width = w;
	o.height = h;
	o.sharp = GetSetting(SETTING_SHARPSCALING) != 0;
	o.softening = SettingPs2(SETTING_TVSOFTENING);
	o.columns = gScreen.width; // what the game sets the video output to
	o.lines = gScreen.height;
	o.colours16 = SettingPs2(SETTING_COLOURS16BIT);
	gfx::SetOutput(o);
	SetPictureRaster(w, h, SamplesPerPixel(w, h));
}

// Shows the picture that was drawn: once for a tick, or several times (Replay.cpp)
void
ShowPicture(int32 part)
{
	gfx::Surface *drawn = GetPicture(gScreen.drawnPage), *shown = GetPicture(0);
	if (gfx::ShowSurface(drawn, shown))
		drawn = shown;
	else
		CopyToShownPicture(drawn, shown);
	SavePicture(drawn, part);
	gfx::EndFrame(drawn, gRealTime);
}

void
NextPicture()
{
	static uint32 effects = WantedEffects(); // the menu may have changed them. Not in the middle of a picture
	if (effects != WantedEffects())
		gfx::SetEffects(effects = WantedEffects());
	FollowWindow();
	gfx::Surface *drawn = GetPicture(gScreen.drawnPage);
	ResetGsContexts(gScreen.drawnPage, gScreen.depthPage);
	BeginRecording();
	SubmitClear(drawn, (gScreen.clear & CLEAR_COLOUR) != 0, (gScreen.clear & CLEAR_DEPTH) != 0);
	PlatformShowPicture();
}

void
EnablePicture(int32 clear)
{
	gScreen.clear = clear;
} // name not good, it says what is cleared at the beginning of the pictures

int32
GetDrawnPictureAddress()
{
	return gScreen.drawnPage;
} // in pages, as all of them
int32
GetShownPictureAddress()
{
	return 0;
}
int32
GetScreenX()
{
	return gScreen.depthPage;
} // name not good, page of the depth buffer
int32
GetFreeVideoMemory()
{
	return gScreen.freePage;
}
int32
GetScreenWidth()
{
	return gScreen.width;
}
int32
GetScreenHeight()
{
	return gScreen.height;
}
int32
GetPictureFormat()
{
	return gScreen.format;
}
int32
GetDepthFormat()
{
	return gScreen.depthFormat;
}

void
SetPictureOffset(int32 x, int32 y)
{
	gScreen.offsetX = x;
	gScreen.offsetY = y;
}
