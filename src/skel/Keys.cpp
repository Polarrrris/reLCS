#include <SDL.h>
#include <stdio.h>
#include <string.h>
#include "sdlinput.h"
#include "keys.h"

static_assert(KEY_MOUSE == SDL_NUM_SCANCODES && KEY_MOUSE_RIGHT == KEY_MOUSE + SDL_BUTTON_RIGHT &&
		KEY_MOUSE_5 == KEY_MOUSE + SDL_BUTTON_X2,
	"the numbers of SDL");
enum {
	FOOT = 1 << SITUATION_FOOT,
	FIRST = 1 << SITUATION_FIRSTPERSON,
	CAR = 1 << SITUATION_CAR,
	FLY = 1 << SITUATION_FLY,
	SCENE = 1 << SITUATION_SCENE,
	MENU = 1 << SITUATION_MENU,
	SCRIPT = 1 << SITUATION_SCRIPT,
	AIM = 1 << SITUATION_AIM,
	PCMENU = 1 << SITUATION_PCMENU,
	PCMAP = 1 << SITUATION_PCMAP,
	LISTS = MENU | PCMENU,
	MENUS = LISTS | PCMAP,
	WALK = FOOT | FIRST | AIM,
	RIDE = CAR | FLY
};

static const sKeyAction gActions[] = {
	{ "walk_forward", KEYS_FOOT, FOOT | AIM, LS_UP, { SDL_SCANCODE_W, SDL_SCANCODE_UP } },
	{ "walk_back", KEYS_FOOT, FOOT | AIM, LS_DOWN, { SDL_SCANCODE_S, SDL_SCANCODE_DOWN } },
	{ "walk_left", KEYS_FOOT, WALK, LS_LEFT, { SDL_SCANCODE_A, SDL_SCANCODE_LEFT } },
	{ "walk_right", KEYS_FOOT, WALK, LS_RIGHT, { SDL_SCANCODE_D, SDL_SCANCODE_RIGHT } },
	{ "sprint", KEYS_FOOT, FOOT, SKELPAD_CROSS, { SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT } },
	{ "walk_slowly", KEYS_FOOT, FOOT, WALK_SLOWLY, { SDL_SCANCODE_LALT } }, // as in the PC version of San Andreas
	{ "jump", KEYS_FOOT, FOOT, SKELPAD_SQUARE, { SDL_SCANCODE_SPACE, SDL_SCANCODE_RCTRL } },
	{ "enter_vehicle", KEYS_FOOT, WALK, SKELPAD_TRIANGLE, { SDL_SCANCODE_F, SDL_SCANCODE_RETURN } },
	// L1: camera behind the player, take a weapon, answer the phone
	{ "action", KEYS_FOOT, WALK, SKELPAD_L1, { SDL_SCANCODE_TAB, SDL_SCANCODE_BACKSLASH, SDL_SCANCODE_NONUSHASH } },
	{ "look_behind", KEYS_FOOT, FOOT, SKELPAD_R3, { SDL_SCANCODE_CAPSLOCK, KEY_MOUSE_MIDDLE, SDL_SCANCODE_KP_1 } },
	{ "camera", KEYS_FOOT, WALK, SKELPAD_SELECT, { SDL_SCANCODE_V, SDL_SCANCODE_HOME } },

	{ "fire", KEYS_WEAPONS, WALK, SKELPAD_CIRCLE, { KEY_MOUSE_LEFT, SDL_SCANCODE_LCTRL, SDL_SCANCODE_KP_0 } },
	{ "aim", KEYS_WEAPONS, WALK, SKELPAD_R1, { KEY_MOUSE_RIGHT, SDL_SCANCODE_DELETE } },
	{ "free_aim", KEYS_WEAPONS, WALK, SKELPAD_L3, { SDL_SCANCODE_C } },
	{ "previous_weapon", KEYS_WEAPONS, FOOT, SKELPAD_L2,
		{ KEY_WHEEL_UP, SDL_SCANCODE_LEFTBRACKET, SDL_SCANCODE_KP_PERIOD } },
	{ "next_weapon", KEYS_WEAPONS, FOOT, SKELPAD_R2,
		{ KEY_WHEEL_DOWN, SDL_SCANCODE_RIGHTBRACKET, SDL_SCANCODE_KP_ENTER } },
	{ "zoom_in", KEYS_WEAPONS, FIRST | AIM, SKELPAD_SQUARE, { KEY_WHEEL_UP, SDL_SCANCODE_Z, SDL_SCANCODE_PAGEUP } },
	{ "zoom_out", KEYS_WEAPONS, FIRST | AIM, SKELPAD_CROSS, { KEY_WHEEL_DOWN, SDL_SCANCODE_X, SDL_SCANCODE_PAGEDOWN } },

	{ "accelerate", KEYS_DRIVING, RIDE, SKELPAD_CROSS, { SDL_SCANCODE_W } },
	{ "brake", KEYS_DRIVING, RIDE, SKELPAD_SQUARE, { SDL_SCANCODE_S } },
	{ "steer_left", KEYS_DRIVING, RIDE, LS_LEFT, { SDL_SCANCODE_A, SDL_SCANCODE_LEFT } },
	{ "steer_right", KEYS_DRIVING, RIDE, LS_RIGHT, { SDL_SCANCODE_D, SDL_SCANCODE_RIGHT } },
	{ "handbrake", KEYS_DRIVING, RIDE, SKELPAD_R1, { SDL_SCANCODE_SPACE, SDL_SCANCODE_RCTRL, KEY_MOUSE_RIGHT } },
	{ "horn", KEYS_DRIVING, RIDE, SKELPAD_L3, { SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT } },
	{ "leave_vehicle", KEYS_DRIVING, RIDE, SKELPAD_TRIANGLE, { SDL_SCANCODE_F, SDL_SCANCODE_RETURN } },
	{ "vehicle_fire", KEYS_DRIVING, RIDE, SKELPAD_CIRCLE, { KEY_MOUSE_LEFT, SDL_SCANCODE_LCTRL, SDL_SCANCODE_KP_0 } },
	{ "radio", KEYS_DRIVING, RIDE, SKELPAD_L1, { SDL_SCANCODE_R, KEY_WHEEL_UP, SDL_SCANCODE_INSERT } },
	{ "vehicle_camera", KEYS_DRIVING, RIDE, SKELPAD_SELECT, { SDL_SCANCODE_V, SDL_SCANCODE_HOME } },

	{ "look_left", KEYS_VEHICLE, RIDE, SKELPAD_L2, { SDL_SCANCODE_Q, SDL_SCANCODE_KP_1 } }, // aircraft: turn left
	{ "look_right", KEYS_VEHICLE, RIDE, SKELPAD_R2, { SDL_SCANCODE_E, SDL_SCANCODE_KP_2 } },
	{ "look_back", KEYS_VEHICLE, RIDE, SKELPAD_L2 | SKELPAD_R2, { KEY_MOUSE_MIDDLE } },
	{ "side_job", KEYS_VEHICLE, RIDE, SKELPAD_R3, { SDL_SCANCODE_CAPSLOCK, SDL_SCANCODE_KP_PLUS } },
	{ "lean_forward", KEYS_VEHICLE, CAR, SKELPAD_UP, { SDL_SCANCODE_T, SDL_SCANCODE_PAGEUP } }, // fork lift: up
	{ "lean_back", KEYS_VEHICLE, RIDE, SKELPAD_DOWN, { SDL_SCANCODE_G, SDL_SCANCODE_PAGEDOWN } }, // flying: look down
	{ "nose_down", KEYS_VEHICLE, FLY, LS_UP, { SDL_SCANCODE_UP, SDL_SCANCODE_KP_6 } },
	{ "nose_up", KEYS_VEHICLE, FLY, LS_DOWN, { SDL_SCANCODE_DOWN, SDL_SCANCODE_KP_9 } },
};
enum { NUM_ACTIONS = SDL_arraysize(gActions) };

// Always there, unless the player has given the key something else to do in this situation
static const struct {
	uint16_t key;
	uint16_t situations;
	uint32_t pad;
} gFixed[] = { { SDL_SCANCODE_ESCAPE, WALK | RIDE | SCENE | SCRIPT, SKELPAD_START },
	{ SDL_SCANCODE_UP, CAR, SKELPAD_CROSS }, { SDL_SCANCODE_DOWN, CAR, SKELPAD_SQUARE },
	// looking without a mouse. Through the eyes of the player the game looks with the left stick
	{ SDL_SCANCODE_KP_4, FOOT | AIM | RIDE, RS_LEFT }, { SDL_SCANCODE_KP_6, FOOT | AIM, RS_RIGHT },
	{ SDL_SCANCODE_KP_5, RIDE, RS_RIGHT }, { SDL_SCANCODE_KP_4, FIRST, LS_LEFT },
	{ SDL_SCANCODE_KP_6, FIRST, LS_RIGHT }, { SDL_SCANCODE_KP_8, WALK, LOOK_UP },
	{ SDL_SCANCODE_KP_5, WALK, LOOK_DOWN }, { SDL_SCANCODE_W, FIRST, LOOK_UP }, { SDL_SCANCODE_UP, FIRST, LOOK_UP },
	{ SDL_SCANCODE_S, FIRST, LOOK_DOWN }, { SDL_SCANCODE_DOWN, FIRST, LOOK_DOWN },
	{ SDL_SCANCODE_KP_9, CAR, LS_DOWN | RS_DOWN }, { SDL_SCANCODE_KP_6, CAR, LS_UP | RS_UP }, // gun up: stick down
	// scenes: go on
	{ SDL_SCANCODE_RETURN, SCENE, SKELPAD_CROSS }, { SDL_SCANCODE_KP_ENTER, SCENE, SKELPAD_CROSS },
	{ SDL_SCANCODE_SPACE, SCENE, SKELPAD_CROSS }, { SDL_SCANCODE_LSHIFT, SCENE, SKELPAD_CROSS },
	{ KEY_MOUSE_LEFT, SCENE, SKELPAD_CROSS },
	// the shops and the like: the script reads the pad, the player stands still
	{ SDL_SCANCODE_UP, SCRIPT, LS_UP | SKELPAD_UP }, { SDL_SCANCODE_W, SCRIPT, LS_UP | SKELPAD_UP },
	{ SDL_SCANCODE_DOWN, SCRIPT, LS_DOWN | SKELPAD_DOWN }, { SDL_SCANCODE_S, SCRIPT, LS_DOWN | SKELPAD_DOWN },
	{ SDL_SCANCODE_LEFT, SCRIPT, LS_LEFT | SKELPAD_LEFT }, { SDL_SCANCODE_A, SCRIPT, LS_LEFT | SKELPAD_LEFT },
	{ SDL_SCANCODE_RIGHT, SCRIPT, LS_RIGHT | SKELPAD_RIGHT }, { SDL_SCANCODE_D, SCRIPT, LS_RIGHT | SKELPAD_RIGHT },
	{ SDL_SCANCODE_RETURN, SCRIPT, SKELPAD_CROSS }, { SDL_SCANCODE_KP_ENTER, SCRIPT, SKELPAD_CROSS },
	{ SDL_SCANCODE_SPACE, SCRIPT, SKELPAD_CROSS }, { SDL_SCANCODE_LSHIFT, SCRIPT, SKELPAD_CROSS },
	{ KEY_MOUSE_LEFT, SCRIPT, SKELPAD_CROSS }, { SDL_SCANCODE_F, SCRIPT, SKELPAD_TRIANGLE },
	{ SDL_SCANCODE_BACKSPACE, SCRIPT, SKELPAD_TRIANGLE }, { KEY_MOUSE_RIGHT, SCRIPT, SKELPAD_TRIANGLE },
	{ SDL_SCANCODE_LCTRL, SCRIPT, SKELPAD_CIRCLE }, { SDL_SCANCODE_RCTRL, SCRIPT, SKELPAD_SQUARE },
	{ SDL_SCANCODE_Q, SCRIPT, SKELPAD_L2 }, { SDL_SCANCODE_E, SCRIPT, SKELPAD_R2 },
	{ SDL_SCANCODE_TAB, SCRIPT, SKELPAD_L1 }, { SDL_SCANCODE_R, SCRIPT, SKELPAD_R1 },
	{ SDL_SCANCODE_C, SCRIPT, SKELPAD_L3 }, { SDL_SCANCODE_CAPSLOCK, SCRIPT, SKELPAD_R3 },
	{ SDL_SCANCODE_V, SCRIPT, SKELPAD_SELECT },
	// menu; the left button, the pointer and the wheel: extras/MenuPointer.cpp
	{ SDL_SCANCODE_UP, MENUS, SKELPAD_UP }, { SDL_SCANCODE_W, MENUS, SKELPAD_UP },
	{ SDL_SCANCODE_DOWN, MENUS, SKELPAD_DOWN }, { SDL_SCANCODE_S, MENUS, SKELPAD_DOWN },
	{ SDL_SCANCODE_LEFT, MENUS, SKELPAD_LEFT }, { SDL_SCANCODE_A, MENUS, SKELPAD_LEFT },
	{ SDL_SCANCODE_RIGHT, MENUS, SKELPAD_RIGHT }, { SDL_SCANCODE_D, MENUS, SKELPAD_RIGHT },
	{ SDL_SCANCODE_RETURN, LISTS, SKELPAD_CROSS }, { SDL_SCANCODE_KP_ENTER, LISTS, SKELPAD_CROSS },
	{ SDL_SCANCODE_SPACE, LISTS, SKELPAD_CROSS }, { SDL_SCANCODE_ESCAPE, MENUS, SKELPAD_TRIANGLE },
	{ SDL_SCANCODE_BACKSPACE, MENU, SKELPAD_TRIANGLE }, { KEY_MOUSE_RIGHT, LISTS, SKELPAD_TRIANGLE },
	{ SDL_SCANCODE_TAB, MENUS, SKELPAD_START }, { SDL_SCANCODE_PAGEUP, MENUS, SKELPAD_R1 },
	{ SDL_SCANCODE_PAGEDOWN, MENUS, SKELPAD_L1 }, { SDL_SCANCODE_BACKSPACE, PCMENU, SKELPAD_SQUARE },
	{ SDL_SCANCODE_DELETE, LISTS, SKELPAD_SQUARE },
	// the map, as in Vice City on the PC: Enter sets the marker (as the right button does), L shows the legend
	{ SDL_SCANCODE_RETURN, PCMAP, SKELPAD_SQUARE }, { SDL_SCANCODE_KP_ENTER, PCMAP, SKELPAD_SQUARE },
	{ SDL_SCANCODE_SPACE, PCMAP, SKELPAD_SQUARE }, { SDL_SCANCODE_L, PCMAP, SKELPAD_CROSS } };

static uint16_t gKeys[NUM_ACTIONS][MAX_KEYS];
static int gWaiting = -1, gWaitingWhich;
static int gGiven, gLosers[NUM_ACTIONS], gNumLosers; // see KeysTaken
static char gPath[600];

int
KeysNumActions()
{
	return NUM_ACTIONS;
}
const sKeyAction &
KeysAction(int action)
{
	return gActions[action];
}
int
KeysOf(int action, int which)
{
	return gKeys[action][which];
}

int
KeysNum(int action)
{
	int num = 0;
	while (num < MAX_KEYS && gKeys[action][num] != KEY_NONE)
		num++;
	return num;
}

// What a key does in a situation, as bits: one for each action, but the same for those that are one thing to the player
static uint64_t
Meaning(int situation, int key)
{
	enum { MOVE, LOOK, FIRE, DOOR, VIEW, PAUSE, OTHER_PADS, FIRST_ACTION = OTHER_PADS + 12 };
	static_assert(FIRST_ACTION + NUM_ACTIONS <= 64, "too many actions");
	const uint32_t sticks = LS_LEFT | LS_RIGHT | LS_UP | LS_DOWN;
	const auto common = [&](uint32_t pad) -> uint64_t {
		if (pad & sticks && !(pad & ~sticks))
			return 1ULL << (situation == SITUATION_FIRSTPERSON ? LOOK : MOVE); // who walks wants to drive off
		if ((1 << situation & RIDE) && (pad == SKELPAD_CROSS || pad == SKELPAD_SQUARE))
			return 1ULL << MOVE;
		switch (pad) {
		case SKELPAD_CIRCLE: return 1ULL << FIRE;
		case SKELPAD_TRIANGLE: return 1ULL << DOOR;
		case SKELPAD_SELECT: return 1ULL << VIEW;
		case SKELPAD_START: return 1ULL << PAUSE;
		}
		return 0;
	};
	uint64_t result = 0;
	for (int i = 0; i < NUM_ACTIONS; i++)
		if (gActions[i].situations >> situation & 1)
			for (uint16_t k : gKeys[i])
				if (k == key)
					result |= common(gActions[i].pad) ? common(gActions[i].pad) : 1ULL << (FIRST_ACTION + i);
	if (result == 0)
		for (const auto &f : gFixed)
			if ((f.situations >> situation & 1) && f.key == key)
				result |= common(f.pad) ? common(f.pad) : (uint64_t)(f.pad >> 16 & 0xFFF) << OTHER_PADS;
	return result;
}

bool
KeysSame(int key, int before, int after)
{
	return before == after || (Meaning(before, key) & Meaning(after, key)) != 0;
}

uint32_t
KeysPressed(int situation, const bool *pressed)
{
	uint32_t pad = 0;
	bool taken[NUM_KEYS] = {};
	for (int i = 0; i < NUM_ACTIONS; i++)
		if (gActions[i].situations >> situation & 1)
			for (uint16_t key : gKeys[i])
				if (key != KEY_NONE) {
					taken[key] = true;
					if (pressed[key])
						pad |= gActions[i].pad;
				}
	for (const auto &f : gFixed)
		if ((f.situations >> situation & 1) && pressed[f.key] && !taken[f.key])
			pad |= f.pad;
	return pad;
}

int
KeysFind(int situation, uint32_t pad)
{
	for (int i = 0; i < NUM_ACTIONS; i++)
		if ((gActions[i].situations >> situation & 1) && gActions[i].pad == pad)
			for (uint16_t key : gKeys[i])
				if (key != KEY_NONE)
					return key;
	for (const auto &f : gFixed)
		if ((f.situations >> situation & 1) && (f.pad & pad) == pad)
			return f.key;
	return KEY_NONE;
}

// ----- names
static const struct {
	uint16_t key;
	const char *file; // nil: the name of SDL
	const char *names[5]; // nil: as in English
} gNames[] = {
	{ KEY_MOUSE_LEFT, "Mouse Left",
		{ "LEFT MOUSE BUTTON", "CLIC GAUCHE", "LINKE MAUSTASTE", "TASTO SINISTRO MOUSE", "CLIC IZQUIERDO" } },
	{ KEY_MOUSE_MIDDLE, "Mouse Middle",
		{ "MIDDLE MOUSE BUTTON", "CLIC CENTRAL", "MITTLERE MAUSTASTE", "TASTO CENTRALE MOUSE", "CLIC CENTRAL" } },
	{ KEY_MOUSE_RIGHT, "Mouse Right",
		{ "RIGHT MOUSE BUTTON", "CLIC DROIT", "RECHTE MAUSTASTE", "TASTO DESTRO MOUSE", "CLIC DERECHO" } },
	{ KEY_MOUSE_4, "Mouse 4",
		{ "MOUSE BUTTON 4", "BOUTON SOURIS 4", "MAUSTASTE 4", "TASTO MOUSE 4", "BOT\323N DE RAT\323N 4" } },
	{ KEY_MOUSE_5, "Mouse 5",
		{ "MOUSE BUTTON 5", "BOUTON SOURIS 5", "MAUSTASTE 5", "TASTO MOUSE 5", "BOT\323N DE RAT\323N 5" } },
	{ KEY_WHEEL_UP, "Wheel Up", { "WHEEL UP", "MOLETTE HAUT", "MAUSRAD HOCH", "ROTELLA SU", "RUEDA ARRIBA" } },
	{ KEY_WHEEL_DOWN, "Wheel Down",
		{ "WHEEL DOWN", "MOLETTE BAS", "MAUSRAD RUNTER", "ROTELLA GI\331", "RUEDA ABAJO" } },
	{ SDL_SCANCODE_SPACE, NULL, { "SPACE", "ESPACE", "LEERTASTE", "SPAZIO", "ESPACIO" } },
	{ SDL_SCANCODE_RETURN, NULL, { "ENTER", "ENTREE", "ENTER", "INVIO", "INTRO" } },
	{ SDL_SCANCODE_LSHIFT, NULL, { "LEFT SHIFT", "MAJ GAUCHE", "UMSCHALT LINKS", "MAIUSC SX", "MAY\332S IZQ" } },
	{ SDL_SCANCODE_RSHIFT, NULL, { "RIGHT SHIFT", "MAJ DROITE", "UMSCHALT RECHTS", "MAIUSC DX", "MAY\332S DER" } },
	{ SDL_SCANCODE_LCTRL, NULL, { "LEFT CTRL", "CTRL GAUCHE", "STRG LINKS", "CTRL SX", "CTRL IZQ" } },
	{ SDL_SCANCODE_RCTRL, NULL, { "RIGHT CTRL", "CTRL DROITE", "STRG RECHTS", "CTRL DX", "CTRL DER" } },
	{ SDL_SCANCODE_LALT, NULL, { "LEFT ALT", "ALT GAUCHE", "ALT LINKS", "ALT SX", "ALT IZQ" } },
	{ SDL_SCANCODE_RALT, NULL, { "RIGHT ALT", "ALT GR", "ALT GR", "ALT GR", "ALT GR" } },
	{ SDL_SCANCODE_CAPSLOCK, NULL, { "CAPS LOCK", "VERR MAJ", "FESTSTELLTASTE", "BLOC MAIUSC", "BLOQ MAY\332S" } },
	{ SDL_SCANCODE_TAB, NULL, { "TAB" } },
	{ SDL_SCANCODE_ESCAPE, NULL, { "ESC", "ECHAP" } },
	{ SDL_SCANCODE_BACKSPACE, NULL, { "BACKSPACE", "RETOUR ARRIERE", "R\334CKTASTE", "BACKSPACE", "RETROCESO" } },
	{ SDL_SCANCODE_UP, NULL, { "UP ARROW", "FLECHE HAUT", "PFEIL HOCH", "FRECCIA SU", "FLECHA ARRIBA" } },
	{ SDL_SCANCODE_DOWN, NULL, { "DOWN ARROW", "FLECHE BAS", "PFEIL RUNTER", "FRECCIA GI\331", "FLECHA ABAJO" } },
	{ SDL_SCANCODE_LEFT, NULL, { "LEFT ARROW", "FLECHE GAUCHE", "PFEIL LINKS", "FRECCIA SX", "FLECHA IZQ" } },
	{ SDL_SCANCODE_RIGHT, NULL, { "RIGHT ARROW", "FLECHE DROITE", "PFEIL RECHTS", "FRECCIA DX", "FLECHA DER" } },
	{ SDL_SCANCODE_DELETE, NULL, { "DELETE", "SUPPR", "ENTF", "CANC", "SUPR" } },
	{ SDL_SCANCODE_INSERT, NULL, { "INSERT", "INSER", "EINFG", "INS", "INSERT" } },
	{ SDL_SCANCODE_HOME, NULL, { "HOME", "ORIGINE", "POS1", "HOME", "INICIO" } },
	{ SDL_SCANCODE_END, NULL, { "END", "FIN", "ENDE", "FINE", "FIN" } },
	{ SDL_SCANCODE_PAGEUP, NULL, { "PAGE UP", "PAGE PREC", "BILD HOCH", "PAG SU", "RE P\301G" } },
	{ SDL_SCANCODE_PAGEDOWN, NULL, { "PAGE DOWN", "PAGE SUIV", "BILD RUNTER", "PAG GI\331", "AV P\301G" } },
};

static const char *
FileName(int key)
{
	for (const auto &n : gNames)
		if (n.key == key && n.file)
			return n.file;
	return key < SDL_NUM_SCANCODES ? SDL_GetScancodeName((SDL_Scancode)key) : "";
}

int
KeysNamed(const char *name)
{
	for (const auto &n : gNames)
		if (n.file && SDL_strcasecmp(n.file, name) == 0)
			return n.key;
	return SDL_GetScancodeFromName(name);
}

void
KeyName(int key, eKeyLanguage language, char *name, int size)
{
	for (const auto &n : gNames)
		if (n.key == key) {
			snprintf(name, size, "%s", n.names[language] ? n.names[language] : n.names[KEYNAMES_ENGLISH]);
			return;
		}
	name[0] = 0;
	if (key == KEY_NONE || key >= SDL_NUM_SCANCODES)
		return;
	// one letter of the layout, in UTF-8: Latin-1 has the first 256
	const SDL_Keycode code = SDL_GetKeyFromScancode((SDL_Scancode)key);
	if (code == '~') { // it begins the signs in the texts of the game
		snprintf(name, size, "TILDE");
		return;
	}
	if (code > ' ' && code < 256 && code != 127 && size >= 2) {
		const bool small = (code >= 'a' && code <= 'z') || (code >= 0xE0 && code != 0xF7 && code != 0xFF);
		name[0] = small ? code - 32 : code;
		name[1] = 0;
		return;
	}
	const char *from = SDL_GetScancodeName((SDL_Scancode)key);
	if (strncmp(from, "Keypad ", 7) == 0)
		snprintf(name, size, "NUM %s", from + 7);
	else
		snprintf(name, size, "%s", from);
	for (char *c = name; *c; c++)
		if (*c >= 'a' && *c <= 'z')
			*c -= 32;
}

// ----- the file
static void
Write()
{
	char temporary[620];
	if (gPath[0] == 0)
		return;
	snprintf(temporary, sizeof(temporary), "%s.new", gPath);
	FILE *f = fopen(temporary, "w");
	if (f == NULL)
		return;
	bool good =
		fprintf(f,
			"# Up to %d keys for each action, with \"or\" between them. No key: none. The names are those of the "
			"keyboard of the\n# USA: W, Space, Left Shift, Keypad 1, Mouse Left, Mouse Middle, Mouse Right, "
			"Mouse 4, Mouse 5, Wheel Up, Wheel Down\n",
			MAX_KEYS) > 0;
	int page = -1;
	for (int i = 0; i < NUM_ACTIONS; i++) {
		static const char *const pages[] = { "on foot", "weapons", "driving and flying", "more for vehicles" };
		if (gActions[i].page != page) {
			page = gActions[i].page;
			good &= fprintf(f, "\n# %s\n", pages[page]) > 0;
		}
		good &= fprintf(f, "%s:", gActions[i].name) > 0;
		int num = 0;
		for (uint16_t key : gKeys[i])
			if (key != KEY_NONE)
				good &= fprintf(f, "%s %s", num++ ? " or" : "", FileName(key)) > 0;
		good &= fprintf(f, "%s\n", num ? "" : " none") > 0;
	}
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

static void
SetStandard()
{
	for (int i = 0; i < NUM_ACTIONS; i++)
		memcpy(gKeys[i], gActions[i].standard, sizeof(gKeys[i]));
}

static void
ReadLine(char *line)
{
	line[strcspn(line, "\r\n")] = 0;
	char *names = strchr(line, ':');
	if (line[0] == '#' || names == NULL)
		return;
	*names++ = 0;
	for (int i = 0; i < NUM_ACTIONS; i++) {
		if (strcmp(gActions[i].name, line) != 0)
			continue;
		uint16_t keys[MAX_KEYS] = {};
		int num = 0;
		while (names && num < MAX_KEYS) {
			while (*names == ' ' || *names == '\t')
				names++;
			char *next = strstr(names, " or ");
			char *last = next ? next : names + strlen(names);
			while (last > names && (last[-1] == ' ' || last[-1] == '\t'))
				last--;
			*last = 0;
			if (const int key = KeysNamed(names))
				keys[num++] = key;
			names = next ? next + 4 : NULL;
		}
		memcpy(gKeys[i], keys, sizeof(keys));
		return;
	}
}

void
KeysInit(const char *directory)
{
	SetStandard();
	if (directory == NULL || *directory == 0)
		return;
	snprintf(gPath, sizeof(gPath), "%s/keys.txt", directory);
	if (FILE *f = fopen(gPath, "r")) {
		char line[300];
		while (fgets(line, sizeof(line), f))
			ReadLine(line);
		fclose(f);
	}
	Write(); // so that there is something to edit, also what is new since then
}

void
KeysStandard()
{
	SetStandard();
	Write();
}

// ----- the menu
void
KeysWait(int action, int which)
{
	gWaiting = action;
	gWaitingWhich = which;
	gNumLosers = 0;
}
int
KeysWaiting()
{
	return gWaiting;
}

// The others move up. KEY_NONE: only that
static bool
Remove(int action, int key)
{
	int kept = 0;
	bool found = false;
	for (int k = 0; k < MAX_KEYS; k++) {
		const uint16_t now = gKeys[action][k];
		if (now == key)
			found = true;
		else if (now != KEY_NONE)
			gKeys[action][kept++] = now;
	}
	while (kept < MAX_KEYS)
		gKeys[action][kept++] = KEY_NONE;
	return found;
}

bool
KeysGive(int key)
{
	if (gWaiting < 0)
		return false;
	const int action = gWaiting;
	gWaiting = -1;
	if (key == SDL_SCANCODE_ESCAPE)
		return true;
	gGiven = key;
	for (int i = 0; i < NUM_ACTIONS; i++)
		if (i != action && (gActions[i].situations & gActions[action].situations) && Remove(i, key))
			gLosers[gNumLosers++] = i;
	uint16_t &place = gKeys[action][gWaitingWhich];
	for (uint16_t &k : gKeys[action])
		if (k == key)
			k = place; // change places
	place = key;
	Remove(action, KEY_NONE);
	Write();
	return true;
}

void
KeysClear(int action, int which)
{
	gKeys[action][which] = KEY_NONE;
	Remove(action, KEY_NONE);
	gNumLosers = 0;
	Write();
}

int
KeysTaken(int *key)
{
	*key = gGiven;
	return gNumLosers;
}
int
KeysTakenFrom(int i)
{
	return gLosers[i];
}
