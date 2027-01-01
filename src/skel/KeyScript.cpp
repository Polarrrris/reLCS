// For tests: the environment variable LCS_KEYS (VCS_KEYS) names a file with lines "PICTURE LENGTH WHAT", # for remarks.
// PICTURE counts from the start of the program. WHAT: the name of a key as in keys.txt; "move X Y": so many points of
// the mouse in each picture; "point X Y": the pointer is there, 0 to 1 of the window; "pad N":
// these buttons of a controller, SKELPAD_... Not together with LCS_PAD
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sdlinput.h"
#include "keys.h"
#include "keyscript.h"

extern unsigned int gNumPictures; // Program.cpp

struct sLine {
	unsigned int from, to;
	int key; // KEY_NONE: the mouse
	bool point;
	uint16_t pad;
	float x, y;
};
static sLine gLines[1000];
static int gNumLines;

static bool
Read()
{
	const char *name = getenv(GAME_ENV "KEYS");
	FILE *f = name && *name ? fopen(name, "r") : NULL;
	if (f == NULL)
		return false;
	char text[200], what[100];
	while (gNumLines < (int)SDL_arraysize(gLines) && fgets(text, sizeof(text), f)) {
		sLine &l = gLines[gNumLines];
		unsigned int length;
		if (sscanf(text, "%u %u %99[^\r\n]", &l.from, &length, what) != 3)
			continue;
		l.to = l.from + length;
		l.point = strncmp(what, "point ", 6) == 0;
		unsigned int buttons;
		if (sscanf(what, "pad %i", (int *)&buttons) == 1)
			l.pad = buttons;
		else if (sscanf(what, l.point ? "point %f %f" : "move %f %f", &l.x, &l.y) != 2 &&
			(l.key = KeysNamed(what)) == 0) {
			fprintf(stderr, "%s: %s", name, text);
			continue;
		}
		gNumLines++;
	}
	fclose(f);
	return true;
}

static void
Send(int key, bool down)
{
	SDL_Event e;
	memset(&e, 0, sizeof(e));
	if (key == KEY_WHEEL_UP || key == KEY_WHEEL_DOWN) {
		e.type = SDL_MOUSEWHEEL;
		e.wheel.y = key == KEY_WHEEL_UP ? 1 : -1;
		if (!down)
			return;
	} else if (key > KEY_MOUSE) {
		e.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
		e.button.button = key - KEY_MOUSE;
	} else {
		e.type = down ? SDL_KEYDOWN : SDL_KEYUP;
		e.key.keysym.scancode = (SDL_Scancode)key;
	}
	SkelInputEvent(&e);
}

void
KeyScriptPicture()
{
	static const bool on = Read();
	if (!on)
		return;
	uint16_t pad = 0;
	for (int i = 0; i < gNumLines; i++) {
		const sLine &l = gLines[i];
		const bool now = gNumPictures >= l.from && gNumPictures < l.to;
		if (l.pad)
			pad |= now ? l.pad : 0;
		else if (l.key != KEY_NONE) {
			if (gNumPictures == l.from)
				Send(l.key, true);
			else if (gNumPictures == l.to)
				Send(l.key, false);
		} else if (now && l.point)
			SkelInputPoint(l.x, l.y);
		else if (now) {
			SDL_Event e;
			memset(&e, 0, sizeof(e));
			e.type = SDL_MOUSEMOTION;
			e.motion.xrel = (int)l.x;
			e.motion.yrel = (int)l.y;
			SkelInputEvent(&e);
		}
	}
	SkelInputHold(pad);
}
