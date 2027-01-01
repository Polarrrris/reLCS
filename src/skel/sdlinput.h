// Pads, keyboard and mouse (SDL2) as the pad of the PS2: the game reads the same data as from libpad. The keys:
// keys.h
#pragma once
#include <stdint.h>
#include "window.h"
union SDL_Event;

enum { // bits as libpad gives them
	SKELPAD_L2 = 1,
	SKELPAD_R2 = 2,
	SKELPAD_L1 = 4,
	SKELPAD_R1 = 8,
	SKELPAD_TRIANGLE = 0x10,
	SKELPAD_CIRCLE = 0x20,
	SKELPAD_CROSS = 0x40,
	SKELPAD_SQUARE = 0x80,
	SKELPAD_SELECT = 0x100,
	SKELPAD_L3 = 0x200,
	SKELPAD_R3 = 0x400,
	SKELPAD_START = 0x800,
	SKELPAD_UP = 0x1000,
	SKELPAD_RIGHT = 0x2000,
	SKELPAD_DOWN = 0x4000,
	SKELPAD_LEFT = 0x8000
};
// A key means different things in different places, a button of the pad does not. The platform layer asks the game
// before each picture
enum eSkelSituation {
	SITUATION_FOOT,
	SITUATION_FIRSTPERSON,
	SITUATION_CAR,
	SITUATION_FLY,
	SITUATION_SCENE,
	SITUATION_MENU,
	SITUATION_SCRIPT, // the player cannot move and a script reads the pad: shops and the like
	SITUATION_AIM, // on foot with the free aim: walking with the keys, aiming with the mouse
	SITUATION_PCMENU, // the menu as III and Vice City have it on the PC: other buttons than on the PS2
	SITUATION_PCMAP, // the page with the map in it
	NUM_SITUATIONS
};

bool SkelInputInit(void (*log)(const char *text)); // false: no pads, keyboard and mouse still work
void SkelInputShutdown();
void SkelInputEvent(const SDL_Event *event); // every event of the window's loop
void SkelInputPicture(eSkelSituation situation); // once for each picture that is shown
void SkelInputRead(); // the game reads the pad, once in a tick: there may be several pictures or none in between
const sPadState &SkelInputPad(int32_t port); // port 0: pad, keyboard and mouse together. Port 1: the second pad
uint16_t SkelInputControllers(); // buttons of all controllers in this picture, without the keyboard
bool SkelInputPadConnected(int32_t port); // port 0 is always there because of the keyboard
void SkelInputShake(int32_t port, bool small, uint8_t large); // as scePadSetActDirect; 0 stops
// 1.0 and false: mouse up looks up. stickDownLooksUp: what the game makes of the stick, !CPad::bInvertLook4Pad (true on
// a new PS2 game); keys and mouse look the right way in both settings
void SkelInputSetMouse(float sensitivity, bool invertY, bool stickDownLooksUp);
// the letters that were typed since the last call, in capitals, not those in the menu; their number
int32_t SkelInputLetters(char *letters, int32_t size);
bool SkelInputKeyboard(); // the player uses keyboard and mouse, not a controller
void SkelInputMouse(float *right, float *down); // in this tick, times the sensitivity
void SkelInputPoint(float x, float y); // the pointer is there, 0 to 1 of the window
// in this tick. false: there is none
bool SkelInputPointer(float *x, float *y, bool *moved, bool *down, bool *clicked, bool *clickedRight);
// in the menu of the PS2: SkelInputWheel has it, it is not up and down. In that of the PC it always has it
void SkelInputTakeWheel(bool on);
int32_t SkelInputWheel(); // steps in this tick, upwards
void SkelInputHold(uint16_t buttons); // for tests: a controller that has them pressed
