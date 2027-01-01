// The window, its events and the real clock, with SDL2. What the events mean for the pad: SdlInput.cpp. The window
// itself is opened by librw (rw/gfx.cpp or EmptyDevice.cpp)
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "window.h"
#include "device.h"
#include "sdlinput.h"
#include "sdlsound.h"
#include "situation.h"
#include "keyscript.h"
#include "../extras/settings.h"

static bool gOpen, gQuit;
static bool gFocusLost, gMinimised; // the program stands still as long as one of them is true
static bool gMouseCaught;
static void
InputLog(const char *text)
{
	PlatformLog("%s\n", text);
}

void
WindowInit()
{
	sNormalFloats normal; // also for the threads that SDL and the driver start here
#ifdef LCS_EMPTY_DEVICE // otherwise RslEngineInit opens the window, because the objects of librw need their plugins
						// first
	gfx::InitParams params = { "GTA", 640, 448, nullptr, false };
	if (!gfx::Init(params))
		PlatformFail("no window");
#endif
	gOpen = true;
	SkelInputInit(InputLog);
}

// For the next time. SettingsInit has what was chosen before
#ifndef LCS_EMPTY_DEVICE
static void
KeepWindowSize(const SDL_WindowEvent &event)
{
	SDL_Window *window = SDL_GetWindowFromID(event.windowID);
	if (window == nullptr || gfx::IsFullscreen() || (SDL_GetWindowFlags(window) & SDL_WINDOW_MAXIMIZED))
		return;
	ChangeSetting(SETTING_WINDOWWIDTH, event.data1);
	ChangeSetting(SETTING_WINDOWHEIGHT, event.data2);
}
#endif

static void
HandleEvent(const SDL_Event &event)
{
#ifndef LCS_EMPTY_DEVICE
	if (event.type == SDL_KEYDOWN && event.key.keysym.scancode == SDL_SCANCODE_RETURN &&
		(event.key.keysym.mod & KMOD_ALT)) {
		if (!event.key.repeat) {
			SetSetting(SETTING_FULLSCREEN, !gfx::IsFullscreen());
			gfx::SetFullscreen(!gfx::IsFullscreen());
		}
		return;
	}
#endif
	SkelInputEvent(&event);
	if (event.type == SDL_QUIT)
		gQuit = true;
	else if (event.type == SDL_WINDOWEVENT)
		switch (event.window.event) {
#ifndef LCS_EMPTY_DEVICE
		case SDL_WINDOWEVENT_SIZE_CHANGED: KeepWindowSize(event.window); break;
#endif
		case SDL_WINDOWEVENT_FOCUS_LOST: gFocusLost = true; break;
		case SDL_WINDOWEVENT_FOCUS_GAINED: gFocusLost = false; break;
		case SDL_WINDOWEVENT_MINIMIZED: gMinimised = true; break;
		case SDL_WINDOWEVENT_RESTORED:
		case SDL_WINDOWEVENT_MAXIMIZED: gMinimised = false; break;
		}
}

// The game wants the movements of the mouse, menus and other programs want the pointer
static void
CatchMouse(bool on)
{
	if (on != gMouseCaught) {
		SDL_SetRelativeMouseMode(on ? SDL_TRUE : SDL_FALSE);
		gMouseCaught = on;
	}
}

// A library ends the program with exit(): Xlib does it when the connection is gone, for example because Steam closes
// the session. Then nothing is to be torn down any more, neither the global variables of the driver nor ours: threads
// still run and the window system is not there to answer. Registered late, so it comes first
static void
LeaveAtOnce()
{
	fprintf(stderr, "ended by a library with exit(): is the window system gone?\n");
	fflush(stdout);
	_exit(1);
}

void
WindowPicture()
{
	static bool first =
		atexit(LeaveAtOnce) == 0; // the device is open by now, with everything the driver has registered
	(void)first;
	int situation = GameSituation();
	const bool stickDownLooksUp = GameStickDownLooksUp();
	sNormalFloats normal;
#ifdef LCS_EMPTY_DEVICE
	gfx::EndFrame(nullptr); // otherwise the end of the frame in fakersl has done it
#endif
	SDL_Event event;
	while (SDL_PollEvent(&event))
		HandleEvent(event);
	if ((gFocusLost || gMinimised) && !gQuit) { // game, clock and sound stand still together
		CatchMouse(false);
		SkelAudioPause(true);
		while ((gFocusLost || gMinimised) && !gQuit)
			if (SDL_WaitEvent(&event))
				HandleEvent(event);
		SkelAudioPause(false);
		PlatformResume();
	}
	if (gQuit)
		PlatformExit(0);
	const bool menu = situation == SITUATION_MENU || situation == SITUATION_PCMENU || situation == SITUATION_PCMAP;
	CatchMouse(!menu);
	if (menu) // no pointer for those who use a controller
		SDL_ShowCursor(SkelInputKeyboard() ? SDL_ENABLE : SDL_DISABLE);
	SkelInputSetMouse(GetSetting(SETTING_MOUSESENSITIVITY) / 100.0f, GetSetting(SETTING_MOUSEINVERT), stickDownLooksUp);
	KeyScriptPicture();
	SkelInputPicture((eSkelSituation)situation);
}

void
WindowQuit()
{
	gQuit = true;
}

void
WindowExit()
{
	if (!gOpen)
		return;
	gOpen = false;
	sNormalFloats normal;
	WriteSettings();
	SkelInputShutdown();
	gfx::Shutdown();
}

bool
WindowPad(int port, sPadState *state, bool again)
{
	if (!gOpen || !SkelInputPadConnected(port))
		return false;
	if (port == 0 && !again)
		SkelInputRead();
	*state = SkelInputPad(port);
	return true;
}

unsigned short
WindowControllers()
{
	return gOpen ? SkelInputControllers() : 0;
}

void
WindowShake(int port, bool small, unsigned char large)
{
	if (!gOpen)
		return;
	sNormalFloats normal;
	SkelInputShake(port, small, large);
}

unsigned long long
WindowClock()
{
	static const unsigned long long frequency = SDL_GetPerformanceFrequency();
	unsigned long long t = SDL_GetPerformanceCounter();
	return t / frequency * (CYCLES_PER_MS * 1000) +
		t % frequency * (CYCLES_PER_MS * 1000) / frequency; // t % frequency < 1e9: no overflow
}

void
WindowSleep(unsigned long long cycles)
{
	SDL_Delay((Uint32)(cycles / CYCLES_PER_MS));
} // less than a millisecond is left over: the caller asks again
