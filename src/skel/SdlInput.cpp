#include <SDL.h>
#include <stdlib.h>
#include <string.h>
#include "sdlinput.h"
#include "keys.h"

enum { MAX_PADS = 2, TRIGGER_PRESSED = 8192, WHEEL_MAX = 4, ZOOM_TICKS = 4 };
// what takes the keyboard's place as the device that the player uses: points of the mouse, a stick out of its middle
enum { MOUSE_USED = 20, STICK_USED = 12000, POINTER_APPEARS = 150 };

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

// where the mouse has to be a stick (SITUATION_SCRIPT), 32 points of it in one tick: the whole stick
static const float MOUSE_SCALE = 4.0f;
static SDL_GameController *gPads[MAX_PADS];
static uint16_t gPadTaps[MAX_PADS];
static uint16_t gPadBlocked[MAX_PADS]; // as gBlocked, when the menu of the PC opens, closes or changes its keys
static uint16_t gScripted; // SkelInputHold
static bool gBack; // "back" was pressed in the tick before
static bool gDown[NUM_KEYS]; // held now
static bool gTapped[NUM_KEYS]; // went down since the last tick: a short press between two ticks must not get lost
// held since before a menu opened or closed: does nothing until it is released. BY_SCRIPT: works again when the game
// has the pad again
enum { BLOCKED = 1, BLOCKED_BY_SCRIPT };
static uint8_t gBlocked[NUM_KEYS];
static uint8_t gPressedIn[NUM_KEYS]; // the situation when it went down: see KeysSame
static int32_t gWheel[2]; // up, down: steps that wait
static int32_t gWheelTicks[2]; // so long a step is still pressed
static float gMouse[2], gSensitivity = 1.0f; // gMouse: since the last tick
static float gMouseOfTick[2];
static float gMouseUsed; // moved so far while a controller was in use
static bool gKeyboard = true; // keyboard or mouse were used last, not a controller
static bool gKeyboardOfTick; // stays false when a script has the pad: the tests must not depend on who is there
static float gPointer[2] = { -1.0f, -1.0f }; // part of the window
static bool gPointerMoved, gPointerDown;
static uint32_t gPointerShown; // when the menu came and with it the pointer, or the window got another size
static int32_t gClicks, gClicksRight;
static struct {
	bool moved, down, clicked, clickedRight;
} gPointerOfTick;
static bool gWheelTaken; // by a page of the menu
static int32_t gWheelOfTick;
static char gLetters[16]; // typed since they were last asked for
static int32_t gNumLetters;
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

static bool
IsPcMenu(int32_t situation)
{
	return situation == SITUATION_PCMENU || situation == SITUATION_PCMAP;
}
static bool
IsMenu(int32_t situation)
{
	return situation == SITUATION_MENU || IsPcMenu(situation);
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
	if (down) {
		gKeyboard = true;
		if (KeysGive(input)) {
			gDown[input] = true;
			gBlocked[input] = BLOCKED;
			return;
		}
	}
	if (input == KEY_MOUSE_LEFT) {
		gPointerDown = down;
		gClicks += down && IsMenu(gSituation);
	}
	if (input == KEY_MOUSE_RIGHT)
		gClicksRight += down && IsMenu(gSituation);
	if (down && !gDown[input]) {
		gTapped[input] = true;
		gPressedIn[input] = gSituation;
		if (input < SDL_NUM_SCANCODES && !IsMenu(gSituation) && gNumLetters < (int32_t)sizeof(gLetters)) {
			const SDL_Keycode letter = SDL_GetKeyFromScancode((SDL_Scancode)input);
			if (letter >= 'a' && letter <= 'z')
				gLetters[gNumLetters++] = letter - 'a' + 'A';
		}
	}
	gDown[input] = down;
	if (!down)
		gBlocked[input] = 0;
}

static void
ReleaseAll()
{
	memset(gDown, 0, sizeof(gDown));
	memset(gTapped, 0, sizeof(gTapped));
	memset(gBlocked, 0, sizeof(gBlocked));
	memset(gPadTaps, 0, sizeof(gPadTaps));
	memset(gWheel, 0, sizeof(gWheel));
	gMouse[0] = gMouse[1] = 0.0f;
	gPointerDown = false;
	gClicks = gClicksRight = 0;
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
	// a test without a window (vendor/headless.sh) must not open the devices of the user
	if (driver && strcmp(driver, "offscreen") == 0) {
		Log("no pads", "offscreen");
		return false;
	}
	if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) < 0) {
		Log("no pads", SDL_GetError());
		return false;
	}
	for (int32_t i = 0; i < SDL_NumJoysticks(); i++)
		OpenPad(i);
	gKeyboard = gPads[0] == NULL;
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

static void
ControllerUsed()
{
	gKeyboard = false;
	gMouseUsed = 0.0f;
	KeysWait(-1); // the menu goes on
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
		if (event->button.button <= SDL_BUTTON_X2)
			Press(KEY_MOUSE + event->button.button, event->type == SDL_MOUSEBUTTONDOWN);
		break;
	case SDL_MOUSEMOTION:
		gMouse[0] += event->motion.xrel;
		gMouse[1] += event->motion.yrel;
		gMouseUsed += abs(event->motion.xrel) + abs(event->motion.yrel);
		if (gMouseUsed >= MOUSE_USED)
			gKeyboard = true;
		if (SDL_Window *window = SDL_GetWindowFromID(event->motion.windowID)) {
			int width, height;
			SDL_GetWindowSize(window, &width, &height);
			const bool moved = gPointerMoved;
			SkelInputPoint((event->motion.x + 0.5f) / width, (event->motion.y + 0.5f) / height);
			// it appears in the middle of the window, or the window changes under it: nobody has moved it there, and
			// the row that was chosen stays chosen
			if (SDL_GetTicks() - gPointerShown < POINTER_APPEARS)
				gPointerMoved = moved;
		}
		break;
	case SDL_MOUSEWHEEL: {
		const int32_t y = event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -event->wheel.y : event->wheel.y;
		if (y == 0 || KeysGive(y > 0 ? KEY_WHEEL_UP : KEY_WHEEL_DOWN))
			break;
		gKeyboard = true;
		int32_t &steps = gWheel[y > 0 ? 0 : 1];
		steps = SDL_min(steps + abs(y), WHEEL_MAX);
		break;
	}
	case SDL_WINDOWEVENT:
		if (event->window.event == SDL_WINDOWEVENT_FOCUS_LOST) // the releases go to another window
			ReleaseAll();
		if (event->window.event == SDL_WINDOWEVENT_SIZE_CHANGED || event->window.event == SDL_WINDOWEVENT_MOVED)
			gPointerShown = SDL_GetTicks();
		break;
	case SDL_CONTROLLERBUTTONDOWN:
		pad = FindPad(event->cbutton.which);
		ControllerUsed();
		if (pad >= 0)
			for (uint32_t i = 0; i < SDL_arraysize(gPadButtons); i++)
				if (gPadButtons[i].button == event->cbutton.button)
					gPadTaps[pad] |= gPadButtons[i].pad;
		break;
	case SDL_CONTROLLERAXISMOTION:
		if (abs(event->caxis.value) >= STICK_USED)
			ControllerUsed();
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

static uint16_t
PadButtons(int32_t i)
{
	SDL_GameController *c = gPads[i];
	uint16_t buttons = i == 0 ? gScripted : 0;
	if (c == NULL)
		return buttons;
	for (uint32_t k = 0; k < SDL_arraysize(gPadButtons); k++)
		if (SDL_GameControllerGetButton(c, (SDL_GameControllerButton)gPadButtons[k].button))
			buttons |= gPadButtons[k].pad;
	if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERLEFT) >= TRIGGER_PRESSED)
		buttons |= SKELPAD_L2;
	if (SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) >= TRIGGER_PRESSED)
		buttons |= SKELPAD_R2;
	return buttons;
}

// A and B as everywhere on the PC. On the PS2 triangle is "back", and in the map square sets the marker and cross has
// the legend
static uint16_t
AsInPcMenu(uint16_t buttons)
{
	uint16_t result = buttons & ~SKELPAD_CIRCLE;
	if (buttons & SKELPAD_CIRCLE)
		result |= SKELPAD_TRIANGLE;
	if (gSituation == SITUATION_PCMAP) {
		result &= ~(SKELPAD_CROSS | SKELPAD_SQUARE);
		result |= (buttons & SKELPAD_CROSS ? SKELPAD_SQUARE : 0) | (buttons & SKELPAD_SQUARE ? SKELPAD_CROSS : 0);
	}
	return result;
}

static void
ReadPad(int32_t i)
{
	sPadState &pad = gState[i];
	SDL_GameController *c = gPads[i];
	Centre(pad);
	const uint16_t held = PadButtons(i);
	pad.buttons = (gPadTaps[i] | held) & ~gPadBlocked[i];
	gPadBlocked[i] &= held;
	gPadTaps[i] = 0;
	if (IsPcMenu(gSituation))
		pad.buttons = AsInPcMenu(pad.buttons);
	if (c == NULL)
		return;
	pad.leftX = StickByte(SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX));
	pad.leftY = StickByte(SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY));
	pad.rightX = StickByte(SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_RIGHTX));
	pad.rightY = StickByte(SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_RIGHTY));
}

static void
KeyStick(uint8_t &axis, uint32_t keys, uint32_t less, uint32_t more, uint8_t way = 128)
{
	if ((keys & less) && !(keys & more))
		axis = 128 - way;
	else if ((keys & more) && !(keys & less))
		axis = way == 128 ? 255 : 128 + way;
}

// He walks up to 60 of the 127 that CPad makes of a stick (see MouseStick) and runs above that. Aslant both axes count
static uint8_t
WayToWalk(uint32_t keys)
{
	enum { WALKS = 84, WALKS_ASLANT = 72 };
	if (!(keys & WALK_SLOWLY) || (keys & SKELPAD_CROSS))
		return 128;
	return (keys & (LS_LEFT | LS_RIGHT)) && (keys & (LS_UP | LS_DOWN)) ? WALKS_ASLANT : WALKS;
}

// The mouse moves a stick. CPad cuts 42 off on both sides of the middle and stretches the rest to 127: put that in
// again, so that a small movement also counts. The cameras use the square of the stick, hence the root: the camera then
// turns as far as the mouse moves. What is more than the stick can say goes into the next tick, but not further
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

// Another situation: what is held may mean something else there. Between those of the game KeysSame looks after it:
// what is held then does nothing else, and goes on if the old situation comes back
static void
ChangeSituation(eSkelSituation situation)
{
	const uint32_t outside = 1 << SITUATION_MENU | 1 << SITUATION_SCENE | 1 << SITUATION_PCMENU | 1 << SITUATION_PCMAP;
	if (IsPcMenu(situation) || IsPcMenu(gSituation))
		for (int32_t i = 0; i < MAX_PADS; i++) { // "back" on the way out is the button that fires
			gPadBlocked[i] = PadButtons(i);
			gPadTaps[i] = 0;
		}
	// Enter chooses in the menu and gets out of the car: the same press must not do both
	if (((1 << situation | 1 << gSituation) & outside) != 0)
		for (int32_t i = 0; i < NUM_KEYS; i++) {
			gBlocked[i] = gDown[i] ? BLOCKED : 0;
			gTapped[i] = false;
		}
	else if (situation == SITUATION_SCRIPT) // a jump into the shop does not buy anything
		for (int32_t i = 0; i < NUM_KEYS; i++) {
			if (gDown[i] && !gBlocked[i])
				gBlocked[i] = BLOCKED_BY_SCRIPT;
			gTapped[i] = false;
		}
	else if (gSituation == SITUATION_SCRIPT)
		for (int32_t i = 0; i < NUM_KEYS; i++) {
			gBlocked[i] = gBlocked[i] == BLOCKED_BY_SCRIPT ? 0 : gDown[i] ? BLOCKED : 0;
			gTapped[i] = false;
		}
	gSituation = situation;
	memset(gWheel, 0, sizeof(gWheel));
	gMouse[0] = gMouse[1] = 0.0f;
	gClicks = gClicksRight = 0;
	KeysWait(-1);
}

void
SkelInputPicture(eSkelSituation situation)
{
	if (situation != gSituation) {
		const bool opened = IsMenu(situation) && !IsMenu(gSituation);
		ChangeSituation(situation);
		if (opened) {
			gPointerShown = SDL_GetTicks();
			gPointerMoved = false;
		}
	}
	gControllers = 0;
	for (int32_t i = 0; i < MAX_PADS; i++)
		gControllers |= PadButtons(i);
}

void
SkelInputRead()
{
	gWheelOfTick = 0;
	if (IsPcMenu(gSituation) || (gWheelTaken && gSituation == SITUATION_MENU)) {
		gWheelOfTick = gWheel[0] - gWheel[1];
		memset(gWheel, 0, sizeof(gWheel));
	}
	gPointerOfTick.moved = gPointerMoved;
	gPointerOfTick.down = gPointerDown;
	gPointerOfTick.clicked = gClicks > 0;
	gPointerOfTick.clickedRight = gClicksRight > 0;
	gPointerMoved = false;
	gClicks = gClicksRight = 0;
	// In the menu of the PS2 each step of the wheel is a press of its own. Elsewhere it is as in Vice City on the PC:
	// the key is down as long as the wheel turns. Steps that waited would go on changing weapons after it has stopped
	if (gSituation != SITUATION_MENU) {
		const int32_t turned = gWheel[0] - gWheel[1];
		const bool zoom = gSituation == SITUATION_FIRSTPERSON || gSituation == SITUATION_AIM;
		memset(gWheel, 0, sizeof(gWheel));
		for (int32_t i = 0; i < 2; i++) {
			const int32_t key = KEY_WHEEL_UP + i;
			if (i == 0 ? turned > 0 : turned < 0) {
				if (!gDown[key])
					gPressedIn[key] = gSituation;
				gDown[key] = true;
				gWheelTicks[i] = zoom ? ZOOM_TICKS : 1;
			} else if (gDown[key] && --gWheelTicks[i] <= 0) {
				gDown[key] = false;
				gBlocked[key] = 0;
			}
		}
	}
	for (int32_t i = 0; i < 2 && gSituation == SITUATION_MENU; i++) { // short presses with a gap
		const int32_t key = KEY_WHEEL_UP + i;
		if (gDown[key] && --gWheelTicks[i] <= 0) {
			gDown[key] = false;
			gBlocked[key] = 0;
		} else if (!gDown[key] && gWheel[i] > 0) {
			gWheel[i]--;
			gDown[key] = true;
			gPressedIn[key] = gSituation;
			gWheelTicks[i] = 1;
		}
	}
	for (int32_t i = 0; i < MAX_PADS; i++)
		ReadPad(i);
	bool pressed[NUM_KEYS];
	for (int32_t i = 0; i < NUM_KEYS; i++)
		pressed[i] =
			(gDown[i] || gTapped[i]) && !gBlocked[i] && KeysWaiting() < 0 && KeysSame(i, gPressedIn[i], gSituation);
	memset(gTapped, 0, sizeof(gTapped));
	uint32_t keys = KeysPressed(gSituation, pressed);
	if (gSituation == SITUATION_MENU)
		keys |= (pressed[KEY_WHEEL_UP] ? SKELPAD_UP : 0) | (pressed[KEY_WHEEL_DOWN] ? SKELPAD_DOWN : 0);

	uint32_t up = gSituation == SITUATION_FIRSTPERSON ? LS_UP : RS_UP, down = up << 1;
	if (keys & LOOK_UP)
		keys |= gStickDownLooksUp ? down : up;
	if (keys & LOOK_DOWN)
		keys |= gStickDownLooksUp ? up : down;
	sPadState &pad = gState[0];
	pad.buttons |= keys & 0xFFFF;
	// The game goes back when the button is released. On the PC that happens when it is pressed: it is released at once
	const bool back = IsPcMenu(gSituation) && (pad.buttons & SKELPAD_TRIANGLE);
	if (back && gBack)
		pad.buttons &= ~SKELPAD_TRIANGLE;
	gBack = back;
	gMouseOfTick[0] = gMouseOfTick[1] = 0.0f;
	if (gSituation == SITUATION_SCRIPT) {
		MouseStick(pad.rightX, gMouse[0], MOUSE_SCALE);
		MouseStick(pad.rightY, gMouse[1], gInvertY != gStickDownLooksUp ? -MOUSE_SCALE : MOUSE_SCALE);
	} else {
		if (gSituation != SITUATION_SCENE && !IsMenu(gSituation)) {
			gMouseOfTick[0] = gMouse[0] * gSensitivity;
			gMouseOfTick[1] = gMouse[1] * (gInvertY ? -gSensitivity : gSensitivity);
		}
		gMouse[0] = gMouse[1] = 0.0f;
	}
	const uint8_t way = WayToWalk(keys);
	KeyStick(pad.leftX, keys, LS_LEFT, LS_RIGHT, way);
	KeyStick(pad.leftY, keys, LS_UP, LS_DOWN, way);
	KeyStick(pad.rightX, keys, RS_LEFT, RS_RIGHT);
	KeyStick(pad.rightY, keys, RS_UP, RS_DOWN);
	gKeyboardOfTick = gKeyboard;
}

int32_t
SkelInputLetters(char *letters, int32_t size)
{
	const int32_t num = SDL_min(gNumLetters, size);
	memcpy(letters, gLetters, num);
	gNumLetters = 0;
	return num;
}

bool
SkelInputKeyboard()
{
	return gKeyboardOfTick;
}

void
SkelInputMouse(float *right, float *down)
{
	*right = gMouseOfTick[0];
	*down = gMouseOfTick[1];
}

void
SkelInputPoint(float x, float y)
{
	gPointer[0] = x;
	gPointer[1] = y;
	gPointerMoved = true;
}

bool
SkelInputPointer(float *x, float *y, bool *moved, bool *down, bool *clicked, bool *clickedRight)
{
	*x = gPointer[0];
	*y = gPointer[1];
	*moved = gPointerOfTick.moved;
	*down = gPointerOfTick.down;
	*clicked = gPointerOfTick.clicked;
	*clickedRight = gPointerOfTick.clickedRight;
	return gKeyboardOfTick && gPointer[0] >= 0.0f;
}

void
SkelInputTakeWheel(bool on)
{
	gWheelTaken = on;
}

int32_t
SkelInputWheel()
{
	return gWheelOfTick;
}

void
SkelInputHold(uint16_t buttons)
{
	if (buttons & ~gScripted)
		ControllerUsed();
	gScripted = buttons;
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
