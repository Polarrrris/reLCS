#include <SDL.h>
#include <string.h>
#include "sdlinput.h"

enum { MAX_PADS = 2, TRIGGER_PRESSED = 8192, WHEEL_ON = 2, WHEEL_OFF = 1, WHEEL_MAX = 4 };
enum {
	FOOT = 1 << SITUATION_FOOT,
	FIRST = 1 << SITUATION_FIRSTPERSON,
	CAR = 1 << SITUATION_CAR,
	FLY = 1 << SITUATION_FLY,
	SCENE = 1 << SITUATION_SCENE,
	MENU = 1 << SITUATION_MENU,
	RIDE = CAR | FLY,
	PLAY = FOOT | FIRST | RIDE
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
	LOOK_UP = 0x1000000,
	LOOK_DOWN = 0x2000000 // the stick that looks; which way depends on the setting of the game
};
enum {
	MOUSE = SDL_NUM_SCANCODES,
	MOUSE_LEFT = MOUSE + SDL_BUTTON_LEFT,
	MOUSE_MIDDLE = MOUSE + SDL_BUTTON_MIDDLE,
	MOUSE_RIGHT = MOUSE + SDL_BUTTON_RIGHT,
	WHEEL_UP = MOUSE + 8,
	WHEEL_DOWN,
	NUM_INPUTS
};

struct tKey {
	uint16_t input;
	uint8_t situations;
	uint32_t pad;
};
static const tKey gKeys[] = { // going and steering
	{ SDL_SCANCODE_W, FOOT, LS_UP }, { SDL_SCANCODE_UP, FOOT, LS_UP }, { SDL_SCANCODE_S, FOOT, LS_DOWN },
	{ SDL_SCANCODE_DOWN, FOOT, LS_DOWN }, { SDL_SCANCODE_A, PLAY, LS_LEFT }, { SDL_SCANCODE_LEFT, PLAY, LS_LEFT },
	{ SDL_SCANCODE_D, PLAY, LS_RIGHT }, { SDL_SCANCODE_RIGHT, PLAY, LS_RIGHT },
	{ SDL_SCANCODE_F, PLAY, SKELPAD_TRIANGLE }, { SDL_SCANCODE_RETURN, PLAY, SKELPAD_TRIANGLE },
	{ SDL_SCANCODE_V, PLAY, SKELPAD_SELECT }, { SDL_SCANCODE_HOME, PLAY, SKELPAD_SELECT },
	{ SDL_SCANCODE_ESCAPE, PLAY, SKELPAD_START }, { SDL_SCANCODE_LCTRL, PLAY, SKELPAD_CIRCLE },
	{ SDL_SCANCODE_KP_0, PLAY, SKELPAD_CIRCLE }, { MOUSE_LEFT, PLAY, SKELPAD_CIRCLE },
	// on foot
	{ SDL_SCANCODE_LSHIFT, FOOT, SKELPAD_CROSS }, { SDL_SCANCODE_RSHIFT, FOOT, SKELPAD_CROSS },
	{ SDL_SCANCODE_SPACE, FOOT, SKELPAD_SQUARE }, { SDL_SCANCODE_RCTRL, FOOT, SKELPAD_SQUARE },
	{ MOUSE_RIGHT, FOOT | FIRST, SKELPAD_R1 }, { SDL_SCANCODE_DELETE, FOOT | FIRST, SKELPAD_R1 },
	{ SDL_SCANCODE_KP_PERIOD, FOOT, SKELPAD_L2 }, { WHEEL_UP, FOOT, SKELPAD_L2 },
	{ SDL_SCANCODE_LEFTBRACKET, FOOT, SKELPAD_L2 }, { SDL_SCANCODE_KP_ENTER, FOOT, SKELPAD_R2 },
	{ WHEEL_DOWN, FOOT, SKELPAD_R2 }, { SDL_SCANCODE_RIGHTBRACKET, FOOT, SKELPAD_R2 },
	{ SDL_SCANCODE_CAPSLOCK, FOOT, SKELPAD_R3 }, { SDL_SCANCODE_KP_1, FOOT, SKELPAD_R3 },
	{ MOUSE_MIDDLE, FOOT, SKELPAD_R3 }, { SDL_SCANCODE_C, FOOT | FIRST, SKELPAD_L3 },
	{ SDL_SCANCODE_TAB, FOOT, SKELPAD_L1 }, { SDL_SCANCODE_BACKSLASH, FOOT, SKELPAD_L1 },
	{ SDL_SCANCODE_NONUSHASH, FOOT, SKELPAD_L1 }, { SDL_SCANCODE_KP_4, FOOT | CAR, RS_LEFT },
	{ SDL_SCANCODE_KP_6, FOOT, RS_RIGHT }, { SDL_SCANCODE_KP_8, FOOT, LOOK_UP }, { SDL_SCANCODE_KP_5, FOOT, LOOK_DOWN },
	// through the eyes of the player: the game looks with the left stick
	{ SDL_SCANCODE_KP_4, FIRST, LS_LEFT }, { SDL_SCANCODE_KP_6, FIRST, LS_RIGHT },
	{ SDL_SCANCODE_KP_8, FIRST, LOOK_UP }, { SDL_SCANCODE_KP_5, FIRST, LOOK_DOWN }, { SDL_SCANCODE_W, FIRST, LOOK_UP },
	{ SDL_SCANCODE_UP, FIRST, LOOK_UP }, { SDL_SCANCODE_S, FIRST, LOOK_DOWN }, { SDL_SCANCODE_DOWN, FIRST, LOOK_DOWN },
	{ SDL_SCANCODE_Z, FIRST, SKELPAD_SQUARE }, { SDL_SCANCODE_PAGEUP, FIRST, SKELPAD_SQUARE },
	{ WHEEL_UP, FIRST, SKELPAD_SQUARE }, { SDL_SCANCODE_X, FIRST, SKELPAD_CROSS },
	{ SDL_SCANCODE_PAGEDOWN, FIRST, SKELPAD_CROSS }, { WHEEL_DOWN, FIRST, SKELPAD_CROSS },
	// in a vehicle
	{ SDL_SCANCODE_W, RIDE, SKELPAD_CROSS }, { SDL_SCANCODE_UP, CAR, SKELPAD_CROSS },
	{ SDL_SCANCODE_S, RIDE, SKELPAD_SQUARE }, { SDL_SCANCODE_DOWN, CAR, SKELPAD_SQUARE },
	{ SDL_SCANCODE_SPACE, RIDE, SKELPAD_R1 }, { SDL_SCANCODE_RCTRL, RIDE, SKELPAD_R1 },
	{ MOUSE_RIGHT, RIDE, SKELPAD_R1 }, { SDL_SCANCODE_LSHIFT, RIDE, SKELPAD_L3 },
	{ SDL_SCANCODE_RSHIFT, RIDE, SKELPAD_L3 }, { SDL_SCANCODE_Q, RIDE, SKELPAD_L2 },
	{ SDL_SCANCODE_KP_1, RIDE, SKELPAD_L2 }, // look left; aircraft: turn left
	{ SDL_SCANCODE_E, RIDE, SKELPAD_R2 }, { SDL_SCANCODE_KP_2, RIDE, SKELPAD_R2 },
	{ MOUSE_MIDDLE, RIDE, SKELPAD_L2 | SKELPAD_R2 }, { SDL_SCANCODE_R, RIDE, SKELPAD_L1 },
	{ SDL_SCANCODE_INSERT, RIDE, SKELPAD_L1 }, { WHEEL_UP, RIDE, SKELPAD_L1 },
	{ SDL_SCANCODE_CAPSLOCK, RIDE, SKELPAD_R3 }, { SDL_SCANCODE_KP_PLUS, RIDE, SKELPAD_R3 },
	{ SDL_SCANCODE_KP_4, FLY, RS_LEFT }, { SDL_SCANCODE_KP_5, RIDE, RS_RIGHT },
	{ SDL_SCANCODE_KP_9, CAR, LS_DOWN | RS_DOWN }, { SDL_SCANCODE_KP_6, CAR, LS_UP | RS_UP }, // gun up: stick down
	{ SDL_SCANCODE_PAGEUP, CAR, SKELPAD_UP },
	{ SDL_SCANCODE_T, CAR, SKELPAD_UP }, // bikes and boats: lean forward; fork lift: up
	{ SDL_SCANCODE_PAGEDOWN, CAR, SKELPAD_DOWN }, { SDL_SCANCODE_G, CAR, SKELPAD_DOWN }, // lean back; down
	// flying: the stick holds the aircraft, so the arrows are the stick
	{ SDL_SCANCODE_UP, FLY, LS_UP }, { SDL_SCANCODE_DOWN, FLY, LS_DOWN }, { SDL_SCANCODE_KP_6, FLY, LS_UP },
	{ SDL_SCANCODE_KP_9, FLY, LS_DOWN }, { SDL_SCANCODE_PAGEDOWN, FLY, SKELPAD_DOWN },
	{ SDL_SCANCODE_G, FLY, SKELPAD_DOWN }, // look down
	// scenes: go on
	{ SDL_SCANCODE_RETURN, SCENE, SKELPAD_CROSS }, { SDL_SCANCODE_KP_ENTER, SCENE, SKELPAD_CROSS },
	{ SDL_SCANCODE_SPACE, SCENE, SKELPAD_CROSS }, { SDL_SCANCODE_LSHIFT, SCENE, SKELPAD_CROSS },
	{ MOUSE_LEFT, SCENE, SKELPAD_CROSS }, { SDL_SCANCODE_ESCAPE, SCENE, SKELPAD_START },
	// menu
	{ SDL_SCANCODE_UP, MENU, SKELPAD_UP }, { SDL_SCANCODE_W, MENU, SKELPAD_UP }, { WHEEL_UP, MENU, SKELPAD_UP },
	{ SDL_SCANCODE_DOWN, MENU, SKELPAD_DOWN }, { SDL_SCANCODE_S, MENU, SKELPAD_DOWN },
	{ WHEEL_DOWN, MENU, SKELPAD_DOWN }, { SDL_SCANCODE_LEFT, MENU, SKELPAD_LEFT },
	{ SDL_SCANCODE_A, MENU, SKELPAD_LEFT }, { SDL_SCANCODE_RIGHT, MENU, SKELPAD_RIGHT },
	{ SDL_SCANCODE_D, MENU, SKELPAD_RIGHT }, { SDL_SCANCODE_RETURN, MENU, SKELPAD_CROSS },
	{ SDL_SCANCODE_KP_ENTER, MENU, SKELPAD_CROSS }, { SDL_SCANCODE_SPACE, MENU, SKELPAD_CROSS },
	{ MOUSE_LEFT, MENU, SKELPAD_CROSS }, { SDL_SCANCODE_ESCAPE, MENU, SKELPAD_TRIANGLE },
	{ SDL_SCANCODE_BACKSPACE, MENU, SKELPAD_TRIANGLE }, { MOUSE_RIGHT, MENU, SKELPAD_TRIANGLE },
	{ SDL_SCANCODE_TAB, MENU, SKELPAD_START },
#ifndef GTA_VCS
	{ SDL_SCANCODE_PAGEUP, MENU, SKELPAD_L1 }, { SDL_SCANCODE_PAGEDOWN, MENU, SKELPAD_R1 },
	{ SDL_SCANCODE_DELETE, MENU, SKELPAD_SQUARE }
#else /* GTA_VCS */
	{ SDL_SCANCODE_PAGEUP, MENU, SKELPAD_R1 }, { SDL_SCANCODE_PAGEDOWN, MENU, SKELPAD_L1 },
	{ SDL_SCANCODE_DELETE, MENU, SKELPAD_SQUARE }
#endif /* GTA_VCS */
};

static const struct {
	uint8_t button;
	uint16_t pad;
} gPadButtons[] = { // by place, not by letter
	{ SDL_CONTROLLER_BUTTON_A, SKELPAD_CROSS }, { SDL_CONTROLLER_BUTTON_B, SKELPAD_CIRCLE },
	{ SDL_CONTROLLER_BUTTON_X, SKELPAD_SQUARE }, { SDL_CONTROLLER_BUTTON_Y, SKELPAD_TRIANGLE },
	{ SDL_CONTROLLER_BUTTON_BACK, SKELPAD_SELECT }, { SDL_CONTROLLER_BUTTON_START, SKELPAD_START },
	{ SDL_CONTROLLER_BUTTON_LEFTSTICK, SKELPAD_L3 }, { SDL_CONTROLLER_BUTTON_RIGHTSTICK, SKELPAD_R3 },
	{ SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SKELPAD_L1 }, { SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, SKELPAD_R1 },
	{ SDL_CONTROLLER_BUTTON_DPAD_UP, SKELPAD_UP }, { SDL_CONTROLLER_BUTTON_DPAD_DOWN, SKELPAD_DOWN },
	{ SDL_CONTROLLER_BUTTON_DPAD_LEFT, SKELPAD_LEFT }, { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, SKELPAD_RIGHT }
};

static const float MOUSE_SCALE =
	4.0f; // 32 points of the mouse in one picture: the whole stick. By feel, to be judged while playing
static SDL_GameController *gPads[MAX_PADS];
static uint16_t gPadTaps[MAX_PADS];
static bool gDown[NUM_INPUTS]; // held now
static bool
	gTapped[NUM_INPUTS]; // went down since the last picture: a short press between two pictures must not get lost
static bool gBlocked[NUM_INPUTS]; // held since before a menu opened or closed: does nothing until it is released
static int32_t gWheel[2], gWheelTime[2]; // up, down: steps that wait, pictures of the current one
static float gMouse[2], gSensitivity = 1.0f;
static bool gInvertY, gStickDownLooksUp = true;
static eSkelSituation gSituation;
static sPadState gState[MAX_PADS];
static uint16_t gControllers; // buttons that are held on any controller, without the keyboard
static void (*gLog)(const char *text);

static void
Log(const char *what, const char *why)
{
	char text[256];
	if (gLog) {
		SDL_snprintf(text, sizeof(text), "input: %s: %s", what, why ? why : "?");
		gLog(text);
	}
}

static void
Centre(sPadState &pad)
{
	pad.buttons = 0;
	pad.leftX = pad.leftY = pad.rightX = pad.rightY = 128;
}

static void
OpenPad(int32_t device)
{
	if (!SDL_IsGameController(device))
		return;
	const SDL_JoystickID id = SDL_JoystickGetDeviceInstanceID(device);
	for (int32_t i = 0; i < MAX_PADS; i++) // SDL also reports the pads that were there at the start
		if (gPads[i] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gPads[i])) == id)
			return;
	for (int32_t i = 0; i < MAX_PADS; i++)
		if (gPads[i] == NULL) {
			gPads[i] = SDL_GameControllerOpen(device);
			gPadTaps[i] = 0;
			Log(i == 0 ? "pad 1" : "pad 2", gPads[i] ? SDL_GameControllerName(gPads[i]) : SDL_GetError());
			return;
		}
}

static int32_t
FindPad(SDL_JoystickID id)
{
	for (int32_t i = 0; i < MAX_PADS; i++)
		if (gPads[i] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(gPads[i])) == id)
			return i;
	return -1;
}

static void
Press(int32_t input, bool down)
{
	if (down && !gDown[input])
		gTapped[input] = true;
	gDown[input] = down;
	if (!down)
		gBlocked[input] = false;
}

static void
ReleaseAll()
{
	memset(gDown, 0, sizeof(gDown));
	memset(gTapped, 0, sizeof(gTapped));
	memset(gBlocked, 0, sizeof(gBlocked));
	memset(gPadTaps, 0, sizeof(gPadTaps));
	memset(gWheel, 0, sizeof(gWheel));
	memset(gWheelTime, 0, sizeof(gWheelTime));
	gMouse[0] = gMouse[1] = 0.0f;
}

bool
SkelInputInit(void (*log)(const char *text))
{
	gLog = log;
	gSituation = SITUATION_MENU;
	ReleaseAll();
	for (int32_t i = 0; i < MAX_PADS; i++)
		Centre(gState[i]);
	const char *driver = SDL_getenv("SDL_VIDEODRIVER");
	if (driver &&
		strcmp(driver, "offscreen") ==
			0) { // a test without a window (vendor/headless.sh) must not open the devices of the user
		Log("no pads", "offscreen");
		return false;
	}
	if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) < 0) {
		Log("no pads", SDL_GetError());
		return false;
	}
	for (int32_t i = 0; i < SDL_NumJoysticks(); i++)
		OpenPad(i);
	return true;
}

void
SkelInputShutdown()
{
	for (int32_t i = 0; i < MAX_PADS; i++) {
		if (gPads[i])
			SDL_GameControllerClose(gPads[i]);
		gPads[i] = NULL;
	}
	if (SDL_WasInit(SDL_INIT_GAMECONTROLLER))
		SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
}

void
SkelInputEvent(const SDL_Event *event)
{
	int32_t pad;
	switch (event->type) {
	case SDL_KEYDOWN:
	case SDL_KEYUP:
		if (!event->key.repeat && event->key.keysym.scancode < SDL_NUM_SCANCODES)
			Press(event->key.keysym.scancode, event->type == SDL_KEYDOWN);
		break;
	case SDL_MOUSEBUTTONDOWN:
	case SDL_MOUSEBUTTONUP:
		if (event->button.button <= SDL_BUTTON_RIGHT)
			Press(MOUSE + event->button.button, event->type == SDL_MOUSEBUTTONDOWN);
		break;
	case SDL_MOUSEMOTION:
		gMouse[0] += event->motion.xrel;
		gMouse[1] += event->motion.yrel;
		break;
	case SDL_MOUSEWHEEL: {
		const int32_t y = event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -event->wheel.y : event->wheel.y;
		if (y > 0)
			gWheel[0] = SDL_min(gWheel[0] + y, WHEEL_MAX);
		else if (y < 0)
			gWheel[1] = SDL_min(gWheel[1] - y, WHEEL_MAX);
		break;
	}
	case SDL_WINDOWEVENT:
		if (event->window.event == SDL_WINDOWEVENT_FOCUS_LOST) // the releases go to another window
			ReleaseAll();
		break;
	case SDL_CONTROLLERBUTTONDOWN:
		pad = FindPad(event->cbutton.which);
		if (pad >= 0)
			for (uint32_t i = 0; i < SDL_arraysize(gPadButtons); i++)
				if (gPadButtons[i].button == event->cbutton.button)
					gPadTaps[pad] |= gPadButtons[i].pad;
		break;
	case SDL_CONTROLLERDEVICEADDED: OpenPad(event->cdevice.which); break;
	case SDL_CONTROLLERDEVICEREMOVED:
		pad = FindPad(event->cdevice.which);
		if (pad >= 0) {
			SDL_GameControllerClose(gPads[pad]);
			gPads[pad] = NULL;
			Log(pad == 0 ? "pad 1" : "pad 2", "removed");
		}
		break;
	}
}

static uint8_t
StickByte(int32_t axis)
{
	return (axis + 32768) >> 8;
}

static void
ReadPad(int32_t i)
{
	sPadState &pad = gState[i];
	SDL_GameController *c = gPads[i];
	Centre(pad);
	if (c == NULL)
		return;
	pad.buttons = gPadTaps[i];
	gPadTaps[i] = 0;
	for (uint32_t k = 0; k < SDL_arraysize(gPadButtons); k++)
		if (SDL_GameControllerGetButton(c, (SDL_GameControllerButton)gPadButtons[k].button))
			pad.buttons |= gPadButtons[k].pad;
	if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERLEFT) >= TRIGGER_PRESSED)
		pad.buttons |= SKELPAD_L2;
	if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) >= TRIGGER_PRESSED)
		pad.buttons |= SKELPAD_R2;
	pad.leftX = StickByte(SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX));
	pad.leftY = StickByte(SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY));
	pad.rightX = StickByte(SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_RIGHTX));
	pad.rightY = StickByte(SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_RIGHTY));
}

static void
KeyStick(uint8_t &axis, uint32_t keys, uint32_t less, uint32_t more)
{
	if ((keys & less) && !(keys & more))
		axis = 0;
	else if ((keys & more) && !(keys & less))
		axis = 255;
}

// The mouse moves a stick. CPad cuts 42 off on both sides of the middle and stretches the rest to 127: put that in
// again, so that a small movement also counts. The cameras use the square of the stick, hence the root: the camera then
// turns as far as the mouse moves. What is more than the stick can say goes into the next picture, but not further
static void
MouseStick(uint8_t &axis, float &moved, float scale)
{
	const float wanted = moved * scale * gSensitivity;
	if (wanted == 0.0f || gSensitivity == 0.0f)
		return;
	const float limited = SDL_clamp(wanted, -127.0f, 127.0f);
	const int32_t root = (int32_t)SDL_sqrtf(SDL_fabsf(limited) * 127.0f);
	if (root == 0) // too little up to now, wait for more
		return;
	const int32_t v = limited < 0.0f ? -root : root;
	const int32_t stick = v > 0 ? 42 + (v * 85 + 126) / 127 : -42 - (-v * 85 + 126) / 127;
	axis = SDL_clamp(128 + stick, 0, 255);
	const float rest = SDL_clamp(wanted - limited, -127.0f, 127.0f);
	moved = rest / (scale * gSensitivity);
}

void
SkelInputPicture(eSkelSituation situation)
{
	if (situation != gSituation) {
		const uint32_t outside = MENU | SCENE;
		if (((1 << situation | 1 << gSituation) & outside) !=
			0) // Enter chooses in the menu and gets out of the car: the same press must not do both
			for (int32_t i = 0; i < NUM_INPUTS; i++) {
				gBlocked[i] = gDown[i];
				gTapped[i] = false;
			}
		gSituation = situation;
		memset(gWheel, 0, sizeof(gWheel));
		gMouse[0] = gMouse[1] = 0.0f;
	}
	for (int32_t i = 0; i < 2; i++) { // the wheel turns into short presses with a gap
		if (gWheelTime[i] == 0 && gWheel[i] > 0) {
			gWheel[i]--;
			gWheelTime[i] = WHEEL_ON + WHEEL_OFF;
		}
		gDown[WHEEL_UP + i] = gWheelTime[i] > WHEEL_OFF;
		if (gWheelTime[i] > 0)
			gWheelTime[i]--;
	}
	gControllers = 0;
	for (int32_t i = 0; i < MAX_PADS; i++) {
		ReadPad(i);
		gControllers |= gState[i].buttons;
	}

	uint32_t keys = 0;
	for (uint32_t i = 0; i < SDL_arraysize(gKeys); i++) {
		const tKey &k = gKeys[i];
		if ((k.situations >> situation & 1) && (gDown[k.input] || gTapped[k.input]) && !gBlocked[k.input])
			keys |= k.pad;
	}
	memset(gTapped, 0, sizeof(gTapped));

	uint32_t up = situation == SITUATION_FIRSTPERSON ? LS_UP : RS_UP, down = up << 1;
	if (keys & LOOK_UP)
		keys |= gStickDownLooksUp ? down : up;
	if (keys & LOOK_DOWN)
		keys |= gStickDownLooksUp ? up : down;
	sPadState &pad = gState[0];
	pad.buttons |= keys & 0xFFFF;
	if (situation == SITUATION_FOOT || situation == SITUATION_CAR || situation == SITUATION_FLY) {
		MouseStick(pad.rightX, gMouse[0], MOUSE_SCALE);
		MouseStick(pad.rightY, gMouse[1], gInvertY != gStickDownLooksUp ? -MOUSE_SCALE : MOUSE_SCALE);
	} else if (situation == SITUATION_FIRSTPERSON) {
		MouseStick(pad.leftX, gMouse[0], MOUSE_SCALE);
		MouseStick(pad.leftY, gMouse[1], gInvertY != gStickDownLooksUp ? -MOUSE_SCALE : MOUSE_SCALE);
	} else
		gMouse[0] = gMouse[1] = 0.0f;
	KeyStick(pad.leftX, keys, LS_LEFT, LS_RIGHT);
	KeyStick(pad.leftY, keys, LS_UP, LS_DOWN);
	KeyStick(pad.rightX, keys, RS_LEFT, RS_RIGHT);
	KeyStick(pad.rightY, keys, RS_UP, RS_DOWN);
}

const sPadState &
SkelInputPad(int32_t port)
{
	return gState[port];
}
uint16_t
SkelInputControllers()
{
	return gControllers;
}
bool
SkelInputPadConnected(int32_t port)
{
	return port == 0 || gPads[port] != NULL;
}

void
SkelInputShake(int32_t port, bool small, uint8_t large)
{
	if (gPads[port]) // the game repeats it in every picture as long as it lasts
		SDL_GameControllerRumble(gPads[port], large * 257, small ? 0xFFFF : 0, small || large ? 250 : 0);
}

void
SkelInputSetMouse(float sensitivity, bool invertY, bool stickDownLooksUp)
{
	gStickDownLooksUp = stickDownLooksUp;
	gSensitivity = sensitivity;
	gInvertY = invertY;
}
