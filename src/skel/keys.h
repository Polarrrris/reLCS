// Keys.cpp: which key or mouse button does what. The player can change most of it in the menu (extras/KeyRows.cpp) or
// in keys.txt beside the save games. No header of the game or of SDL in it
#pragma once
#include <stdint.h>

// pages of the menu; the last one: always the same, not in the menu and not in the file
enum eKeyPage { KEYS_FOOT, KEYS_WEAPONS, KEYS_DRIVING, KEYS_VEHICLE, NUM_KEY_PAGES };
enum { MAX_KEYS = 3 }; // for one action
struct sKeyAction {
	const char *name; // in keys.txt, with _ between the words
	uint8_t page;
	uint16_t situations; // bits, 1 << eSkelSituation
	uint32_t pad; // what is pressed on the pad: SKELPAD_... or a direction of a stick
	uint16_t standard[MAX_KEYS]; // 0: none
};
enum { // directions of the sticks, above the 16 bits of the buttons
	LS_LEFT = 0x10000,
	LS_RIGHT = 0x20000,
	LS_UP = 0x40000,
	LS_DOWN = 0x80000,
	RS_LEFT = 0x100000,
	RS_RIGHT = 0x200000,
	RS_UP = 0x400000,
	RS_DOWN = 0x800000,
	LOOK_UP = 0x1000000, // the stick that looks; which way depends on the setting of the game
	LOOK_DOWN = 0x2000000,
	WALK_SLOWLY = 0x8000000 // the left stick goes only half the way
};
enum { // what can be pressed: the scancodes of SDL, then the mouse
	KEY_NONE,
	KEY_MOUSE = 512, // SDL_NUM_SCANCODES, + SDL_BUTTON_...
	KEY_MOUSE_LEFT = KEY_MOUSE + 1,
	KEY_MOUSE_MIDDLE,
	KEY_MOUSE_RIGHT,
	KEY_MOUSE_4,
	KEY_MOUSE_5,
	KEY_WHEEL_UP = KEY_MOUSE + 8,
	KEY_WHEEL_DOWN,
	NUM_KEYS
};
enum eKeyLanguage { KEYNAMES_ENGLISH, KEYNAMES_FRENCH, KEYNAMES_GERMAN, KEYNAMES_ITALIAN, KEYNAMES_SPANISH };

void KeysInit(const char *directory); // reads and writes keys.txt; NULL: only the standard keys
int KeysNumActions();
const sKeyAction &KeysAction(int action);
uint32_t KeysPressed(int situation, const bool *pressed); // pressed: for each key. What the pad does then
// Does a key that is held go on doing the same after the situation has changed? Only then it goes on at all
bool KeysSame(int key, int before, int after);
int KeysOf(int action, int which); // 0: none
int KeysNum(int action); // they are the first ones
void KeysClear(int action, int which);
int KeysFind(int situation, uint32_t pad); // the first key that does this there; 0: none
int KeysNamed(const char *name); // as in keys.txt; 0: no such key
// in capital letters, Latin-1; as the layout of the keyboard has it
void KeyName(int key, eKeyLanguage language, char *name, int size);
void KeysStandard(); // all as at the beginning
// The menu asks for a key: the next one that goes down is key number WHICH of this action. If it was another one of the
// same action the two change places; other actions of the same situations lose it. Escape: nothing changes
void KeysWait(int action, int which = 0);
int KeysWaiting(); // -1: for none
int KeysTaken(int *key); // the key that was given last; result: how many actions have lost it. Until the next KeysWait
int KeysTakenFrom(int i); // one of them
bool KeysGive(int key); // SdlInput.cpp: went down. true: it was waited for and does nothing else
