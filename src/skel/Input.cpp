// The pads. Port 1: a script or, without one, what the window gives (SdlInput.cpp); port 2 is empty.
// Script (environment variable LCS_PAD): lines "PICTURE LENGTH BUTTON[+BUTTON...] [LEFTX LEFTY [RIGHTX RIGHTY]]", # for
// remarks. PICTURE counts from the start of the program; sticks 0 to 255.
#include "skel.h"
struct sEvent {
	int32 from, to;
	sPadState state;
};
static sEvent gEvents[8192];
static int32 gNumEvents;
static bool gScripted; // LCS_PAD is given, also without a line (then only the commands of LCS_TEST press something)
extern "C" {
struct _IO_FILE *fopen(const char *, const char *);
char *fgets(char *, int, struct _IO_FILE *);
int fclose(struct _IO_FILE *);
int sscanf(const char *, const char *, ...);
}

void
PadScriptInit(const char *name)
{
	static const struct {
		const char *name;
		uint16 bit;
	} buttons[] = { { "L2", 1 }, { "R2", 2 }, { "L1", 4 }, { "R1", 8 }, { "TRIANGLE", 0x10 }, { "CIRCLE", 0x20 },
		{ "CROSS", 0x40 }, { "SQUARE", 0x80 }, { "SELECT", 0x100 }, { "L3", 0x200 }, { "R3", 0x400 },
		{ "START", 0x800 }, { "UP", 0x1000 }, { "RIGHT", 0x2000 }, { "DOWN", 0x4000 }, { "LEFT", 0x8000 },
		{ "NONE", 0 } };
	if (name == nil)
		return;
	gScripted = true;
	struct _IO_FILE *f = fopen(name, "r");
	if (f == nil)
		PlatformFail("no file %s (LCS_PAD)", name);
	char line[256], keys[128];
	while (fgets(line, sizeof(line), f)) {
		int32 from, length, x = 128, y = 128, rx = 128, ry = 128;
		if (line[0] == '#' || sscanf(line, "%d %d %127s %d %d %d %d", &from, &length, keys, &x, &y, &rx, &ry) < 3)
			continue;
		if (gNumEvents == ARRAY_SIZE(gEvents))
			PlatformFail("%s: too many lines", name);
		sEvent &e = gEvents[gNumEvents++];
		e.from = from;
		e.to = from + length;
		e.state.buttons = 0;
		e.state.leftX = x;
		e.state.leftY = y;
		e.state.rightX = rx;
		e.state.rightY = ry;
		for (char *k = keys; *k;) {
			char *end = k;
			while (*end && *end != '+')
				end++;
			bool more = *end != 0, found = false;
			*end = 0;
			for (uint32 i = 0; i < ARRAY_SIZE(buttons); i++)
				if (strcmp(buttons[i].name, k) == 0) {
					e.state.buttons |= buttons[i].bit;
					found = true;
				}
			if (!found)
				PlatformFail("%s: button %s", name, k);
			k = more ? end + 1 : end;
		}
	}
	fclose(f);
	PlatformLog("pad: %d lines\n", gNumEvents);
}

// SELECT and START of a controller, held together for two seconds, end the program like the close button of the window:
// the Steam Deck has no other way out. A shorter press does what it does in the game. The original has nothing like it;
// LCS_PAD_LEAVE=0 switches it off, another number is the time in milliseconds. A save is written within one call of the
// game (CMemoryCard::SaveSlot) without a picture, so it is complete here; CardIsWriting in case this changes
void
LeavePicture()
{
	enum { BOTH = 0x900, STEP_MAX = 100 }; // a picture that took long, as while loading, does not count more
	static const char *setting = getenv(GAME_ENV "PAD_LEAVE");
	static const uint64 needed = setting && *setting ? atoi(setting) : 2000;
	static uint64 held, last;
	uint16 buttons = 0;
	if (!gScripted)
		buttons = WindowControllers();
	else
		for (int32 i = 0; i < gNumEvents; i++)
			if ((int32)gNumPictures >= gEvents[i].from && (int32)gNumPictures < gEvents[i].to)
				buttons |= gEvents[i].state.buttons;
	const uint64 step = Min<uint64>(gNow - last, STEP_MAX * CYCLES_PER_MS);
	last = gNow;
	held = (buttons & BOTH) == BOTH ? held + step : 0;
	if (needed && held >= needed * CYCLES_PER_MS && !CardIsWriting()) {
		PlatformLog("SELECT and START were held: the program ends\n");
		PlatformExit(0);
	}
}

void PilotPad(sPadState *s); // Pilot.cpp
static const sPadState &
PadState(int32 port)
{
	static sPadState state;
	state.buttons = 0;
	state.leftX = state.leftY = state.rightX = state.rightY = 128;
	if (port == 0)
		for (int32 i = 0; i < gNumEvents; i++)
			if ((int32)gNumPictures >= gEvents[i].from && (int32)gNumPictures < gEvents[i].to) {
				state.buttons |= gEvents[i].state.buttons;
				if (gEvents[i].state.leftX != 128)
					state.leftX = gEvents[i].state.leftX;
				if (gEvents[i].state.leftY != 128)
					state.leftY = gEvents[i].state.leftY;
				if (gEvents[i].state.rightX != 128)
					state.rightX = gEvents[i].state.rightX;
				if (gEvents[i].state.rightY != 128)
					state.rightY = gEvents[i].state.rightY;
			}
	if (port == 0)
		PilotPad(&state);
	if (!gScripted) { // a run with a script must not depend on who touches the keyboard
		// Vice City Stories asks twice in a tick: what was pressed since the last tick counts for both
		static uint32 last = ~0u;
		WindowPad(port, &state, last == gNumPictures);
		if (port == 0)
			last = gNumPictures;
	}
	return state;
}

extern "C" {
int
scePadRead(int port, int slot, unsigned char *r)
{
#ifndef GTA_VCS
	if (port == 0)
		TestScriptPicture();
#else /* GTA_VCS */
	if (port == 0) {
		static uint32 pictures = ~0u; // VCS reads the pads and runs the game without showing pictures as long as the
										// loading picture stays: such a round takes time too
		if (pictures == gNumPictures)
			PlatformSpend(20 * CYCLES_PER_MS);
		pictures = gNumPictures;
		TestScriptPicture();
	}
#endif /* GTA_VCS */
	if (port != 0)
		return 0;
	const sPadState &s = PadState(port);
	static const uint8 pressure[12] = { 13, 15, 12, 14, 4, 5, 6, 7, 2, 3, 0, 1 }; // number of the bit for bytes 8 to 19
	memset(r, 0, 32);
	r[1] = 0x79; // DualShock 2 with pressure, 18 bytes
	r[2] = ~(s.buttons >> 8);
	r[3] = ~s.buttons;
	r[4] = s.rightX;
	r[5] = s.rightY;
	r[6] = s.leftX;
	r[7] = s.leftY;
	for (int32 i = 0; i < 12; i++)
		r[8 + i] = s.buttons >> pressure[i] & 1 ? 255 : 0;
	return 32;
}
#ifdef GTA_VCS
int
scePadInit(int mode)
{
	return 1;
}
int
scePadPortOpen(int port, int slot, void *work)
{
	return 1;
}
#endif /* GTA_VCS */
int
scePadGetState(int port, int slot)
{
	return port == 0 ? 6 : 0;
} // stable, not connected
int
scePadGetReqState(int port, int slot)
{
	return 0;
}
int
scePadInfoAct(int port, int slot, int actno, int term)
{
	return 2;
}
int
scePadInfoMode(int port, int slot, int term, int offs)
{
	return port ? 0 : term == 1 || term == 2 ? 7 : term == 4 ? 2 : 1;
}
int
scePadSetMainMode(int port, int slot, int offs, int lock)
{
	return 1;
}
int
scePadSetActDirect(int port, int slot, const unsigned char *data)
{
	WindowShake(port, data[0] != 0, data[1]);
	return 1;
}
int
scePadSetActAlign(int port, int slot, const unsigned char *data)
{
	return 1;
}
int
scePadInfoPressMode(int port, int slot)
{
	return 1;
}
int
scePadEnterPressMode(int port, int slot)
{
	return 1;
}
}

#ifndef GTA_VCS
// The second reader of the pad, for cJoyPad (0x2D2528-0x2D2C00 in the original)
struct sPadData {
	uint8 unk_0[0x100];
	uint32 buttons;
	uint8 unk_104[0x34];
	int8 leftX, leftY, rightX, rightY;
	uint8 unk_13C[0x84];
}; // see JoyPad.cpp
void
PadInit(int32 mode)
{
}
void
PadOpen(sPadData *pad, int32 port, int32 slot, int32 unk)
{
	memset(pad, 0, sizeof(*pad));
	pad->unk_13C[0] = port;
}
bool
PadRead(sPadData *pad)
{
	if (pad->unk_13C[0] != 0)
		return false;
	const sPadState &s = PadState(0);
	pad->buttons = s.buttons;
	pad->leftX = s.leftX - 128;
	pad->leftY = s.leftY - 128;
	pad->rightX = s.rightX - 128;
	pad->rightY = s.rightY - 128;
	return true;
}
#endif /* ! GTA_VCS */
