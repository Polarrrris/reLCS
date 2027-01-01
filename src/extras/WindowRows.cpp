// The rows "DISPLAY MODE", "ASPECT RATIO" and "RESOLUTION" of the page "GRAPHICS". The shape comes first, and the
// resolutions are only those of this shape. In a window the resolution is the size of the window; on the whole screen
// it is the size at which the picture is drawn, and each of the two is remembered. "RENDER SCALE" draws it larger or
// smaller than that in both
#include "graphicsrows.h"
#include "windowrows.h"
#include "../fakersl/fakersl.h"
#include "../fakersl/gameside.h"

struct sSize {
	uint32 width, height;
};
static const sSize gResolutions[NUM_SHAPES][12] = {
	{},
	{ { 320, 240 }, { 480, 360 }, { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1280, 960 }, { 1440, 1080 },
		{ 1600, 1200 }, { 1920, 1440 }, { 2880, 2160 } },
	{ { 640, 512 }, { 960, 768 }, { 1280, 1024 }, { 1600, 1280 }, { 1800, 1440 }, { 2560, 2048 } },
	{ { 640, 400 }, { 960, 600 }, { 1280, 800 }, { 1440, 900 }, { 1680, 1050 }, { 1920, 1200 }, { 2560, 1600 },
		{ 3840, 2400 } },
	{ { 640, 360 }, { 960, 540 }, { 1280, 720 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 }, { 3200, 1800 },
		{ 3840, 2160 } },
	{ { 1280, 540 }, { 1720, 720 }, { 2560, 1080 }, { 3440, 1440 }, { 5120, 2160 } },
};
static const sSize gShapes[NUM_SHAPES] = { { 0, 0 }, { 4, 3 }, { 5, 4 }, { 16, 10 }, { 16, 9 }, { 64, 27 } };

// 1366 x 768 is 16:9 and 3440 x 1440 is 21:9, though not exactly
static bool
IsSameShape(const sSize &a, const sSize &b)
{
	const float x = (float)a.width * b.height, y = (float)b.width * a.height;
	return fabsf(x - y) < 0.025f * y;
}

static int32
WantedShape()
{
	return SettingWide() ? GetSetting(SETTING_SHAPE) : SHAPE_4_3;
}

bool
IsWindowFixed()
{
	uint32 w, h;
	return !gfx::HasDesktop() || SettingSize(&w, &h);
}
bool
IsFullScreen()
{
	return IsWindowFixed() || gfx::IsFullscreen();
}

void
SetFullScreen(bool on)
{
	if (IsWindowFixed() || on == gfx::IsFullscreen())
		return;
	SetSetting(SETTING_FULLSCREEN, on);
	gfx::SetFullscreen(on);
}

// The largest place of the wanted shape in the window or on the screen
void
FitShape(uint32 *width, uint32 *height)
{
	const sSize shape = gShapes[WantedShape()], all = { *width, *height };
	if (shape.width == 0 || IsSameShape(all, shape))
		return;
	if (all.width * shape.height > all.height * shape.width)
		*width = (all.height * shape.width + shape.height / 2) / shape.height;
	else
		*height = (all.width * shape.height + shape.width / 2) / shape.width;
}

// What the player has chosen for this place: in a window all its pixels, on the whole screen it can be fewer, if the
// choice is still of the shape that is shown
static sSize
ChosenSize(const sSize &shown)
{
	const sSize size = { (uint32)GetSetting(SETTING_SCREENWIDTH), (uint32)GetSetting(SETTING_SCREENHEIGHT) };
	return IsFullScreen() && size.width && size.height && IsSameShape(size, shown) ? size : shown;
}

// And that times the "RENDER SCALE"
void
GetDrawnSize(uint32 shownWidth, uint32 shownHeight, uint32 *width, uint32 *height)
{
	enum { LEAST = 64, MOST = 8192 };
	const sSize size = ChosenSize({ shownWidth, shownHeight });
	const uint32 percent = Min((uint32)GetSetting(SETTING_SCALE), MOST * 100 / Max(size.width, size.height));
	*width = size.width;
	*height = size.height;
	if (percent != 100) {
		*width = Max((size.width * percent / 100 + 1) & ~1, (uint32)LEAST);
		*height = Max((size.height * percent / 100 + 1) & ~1, (uint32)LEAST);
	}
}

static void
AddSize(sSize *list, uint32 *num, const sSize &size)
{
	uint32 at = 0;
	while (at < *num && list[at].width * list[at].height < size.width * size.height)
		at++;
	if (*num == MAX_RESOLUTIONS || (at < *num && list[at].width == size.width && list[at].height == size.height))
		return;
	for (uint32 i = (*num)++; i > at; i--)
		list[i] = list[i - 1];
	list[at] = size;
}

// By number of pixels. now: the present one, which is always among them: the player can pull the window to any size
static uint32
GetSizes(sSize *list, sSize *now, sSize *whole)
{
	const bool full = IsFullScreen();
	sSize screen;
	if (!full)
		gfx::GetDesktopSize(&screen.width, &screen.height);
	else if (!SettingSize(&screen.width, &screen.height))
		gfx::GetWindowSize(&screen.width, &screen.height);
	*whole = screen;
	FitShape(&whole->width, &whole->height);
	int32 shape = WantedShape();
	for (int32 i = SHAPE_WINDOW + 1; shape == SHAPE_WINDOW && i < NUM_SHAPES; i++)
		if (IsSameShape(screen, gShapes[i]))
			shape = i;
	uint32 num = 0;
	if (full) {
		*now = ChosenSize(*whole);
		AddSize(list, &num, *whole);
	} else {
		*now = { (uint32)GetSetting(SETTING_WINDOWWIDTH), (uint32)GetSetting(SETTING_WINDOWHEIGHT) };
		if (now->width == 0 || now->height == 0)
			gfx::GetWindowSize(&now->width, &now->height);
	}
	AddSize(list, &num, *now);
	// a window has to fit on the screen with its title
	const uint32 least = full ? whole->height / 3 : 360;
	static const uint32 parts[] = { 6, 8, 9, 12 }; // of 12, for a screen of a shape that is not in the list
	for (uint32 i = 0; i < ARRAY_SIZE(gResolutions[0]); i++) {
		sSize s = gResolutions[shape][i];
		if (shape == SHAPE_WINDOW && i < ARRAY_SIZE(parts))
			s = { (screen.width * parts[i] / 12 + 1) & ~1, (screen.height * parts[i] / 12 + 1) & ~1 };
		if (!full && s.height >= screen.height)
			continue;
		if (s.width && s.height >= least && s.width <= screen.width && s.height <= screen.height)
			AddSize(list, &num, s);
	}
	return num;
}

int32
NumResolutions()
{
	sSize list[MAX_RESOLUTIONS], now, whole;
	return GetSizes(list, &now, &whole);
}

int32
ResolutionIndex()
{
	sSize list[MAX_RESOLUTIONS], now, whole;
	const uint32 num = GetSizes(list, &now, &whole);
	for (uint32 i = 0; i < num; i++)
		if (list[i].width == now.width && list[i].height == now.height)
			return i;
	return 0;
}

bool
GetResolution(int32 index, uint32 *width, uint32 *height)
{
	sSize list[MAX_RESOLUTIONS], now, whole;
	if (index < 0 || index >= (int32)GetSizes(list, &now, &whole))
		return false;
	*width = list[index].width;
	*height = list[index].height;
	return true;
}

static void
SetResolution(const sSize &size, const sSize &whole)
{
	if (IsFullScreen()) {
		const bool all = size.width == whole.width && size.height == whole.height; // also on another screen
		ChangeSetting(SETTING_SCREENWIDTH, all ? 0 : size.width);
		ChangeSetting(SETTING_SCREENHEIGHT, all ? 0 : size.height);
	} else {
		ChangeSetting(SETTING_WINDOWWIDTH, size.width);
		ChangeSetting(SETTING_WINDOWHEIGHT, size.height);
		gfx::SetWindowSize(size.width, size.height);
	}
	WriteSettings();
}

void
SetResolutionIndex(int32 index)
{
	sSize list[MAX_RESOLUTIONS], now, whole;
	if (index >= 0 && index < (int32)GetSizes(list, &now, &whole))
		SetResolution(list[index], whole);
}

// The resolution of this shape that is nearest to the one before. Nothing was chosen for the whole screen: all its
// pixels stay
static void
TakeNearest(uint32 height)
{
	sSize list[MAX_RESOLUTIONS], now, whole;
	const uint32 num = GetSizes(list, &now, &whole);
	const sSize *best = nil;
	for (uint32 i = 0; i < num; i++)
		if (IsSameShape(list[i], whole) &&
			(best == nil || abs((int32)(list[i].height - height)) < abs((int32)(best->height - height))))
			best = &list[i];
	if (best)
		SetResolution(*best, whole);
}

void
SetShape(int32 shape)
{
	sSize list[MAX_RESOLUTIONS], now, whole;
	GetSizes(list, &now, &whole);
	const bool all = IsFullScreen() && now.width == whole.width && now.height == whole.height;
	if (shape != SHAPE_4_3) // the game has its own layout for that
		SetSetting(SETTING_SHAPE, shape);
	SetWideWanted(shape != SHAPE_4_3);
	if (!all)
		TakeNearest(now.height);
}

void
FirstWindowSize()
{
	enum { LINES = 720 };
	if (!IsWindowFixed() && !gfx::IsFullscreen() && GetSetting(SETTING_WINDOWWIDTH) == 0)
		TakeNearest(LINES);
}
