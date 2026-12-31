// cJoyPad (0x2b7890-0x2b7b38): the pad with the buttons in the order of the PSP
#include "devicemanager.h"

struct sPadData { // name ours, size 0x1C0: the buffer for libpad
	uint8 unk_0[0x100];
	uint32 buttons; // 0x100
	uint8 unk_104[0x34];
	int8 leftX, leftY, rightX, rightY; // 0x138
	uint8 unk_13C[0x48];
} __attribute__((aligned(64)));
static sPadData gaPads[2]; // 0x60B8C0
void PadInit(int32 mode); // 0x2D2528, names of these ours
void PadOpen(sPadData *pad, int32 port, int32 slot, int32 unk); // 0x2D25E8
bool PadRead(sPadData *pad); // 0x2D2700
enum {
	PAD_L1 = 4,
	PAD_R1 = 8,
	PAD_TRIANGLE = 0x10,
	PAD_CIRCLE = 0x20,
	PAD_CROSS = 0x40,
	PAD_SQUARE = 0x80,
	PAD_SELECT = 0x100,
	PAD_START = 0x800,
	PAD_UP = 0x1000,
	PAD_RIGHT = 0x2000,
	PAD_DOWN = 0x4000,
	PAD_LEFT = 0x8000
};

cJoyPad::cJoyPad(int32 port)
{
	m_port = port;
	m_isOpen = false;
}

bool
cJoyPad::Open()
{
	if (m_isOpen)
		return true;
	PadInit(0);
	PadOpen(&gaPads[m_port], m_port, 0, 32);
	m_isOpen = true;
	ClearAll();
	return m_isOpen;
}

void
cJoyPad::Close()
{
	m_isOpen = false;
}

void
cJoyPad::Poll()
{
	if (!m_isOpen)
		return;
	ClearAll();
	if (!PadRead(&gaPads[m_port]))
		return;
	uint32 state = 0;
	if (gaPads[m_port].buttons & PAD_LEFT)
		state = 0x80;
	else if (gaPads[m_port].buttons & PAD_RIGHT)
		state = 0x20;
	if (gaPads[m_port].buttons & PAD_UP)
		state |= 0x10;
	else if (gaPads[m_port].buttons & PAD_DOWN)
		state |= 0x40;
	if (gaPads[m_port].buttons & PAD_SQUARE)
		state |= 0x8000;
	if (gaPads[m_port].buttons & PAD_CIRCLE)
		state |= 0x2000;
	if (gaPads[m_port].buttons & PAD_TRIANGLE)
		state |= 0x1000;
	if (gaPads[m_port].buttons & PAD_CROSS)
		state |= 0x4000;
	if (gaPads[m_port].buttons & PAD_START)
		state |= 8;
	if (gaPads[m_port].buttons & PAD_SELECT)
		state |= 1;
	if (gaPads[m_port].buttons & PAD_L1)
		state |= 0x100;
	if (gaPads[m_port].buttons & PAD_R1)
		state |= 0x200;
	pressed = (state ^ buttons) & state; // the buttons were cleared above
	buttons = state;
	leftX = gaPads[m_port].leftX * (1.0f / 128.0f);
	leftY = gaPads[m_port].leftY * (1.0f / 128.0f);
	rightX = gaPads[m_port].rightX * (1.0f / 128.0f);
	rightY = gaPads[m_port].rightY * (1.0f / 128.0f);
}

void
cJoyPad::ClearAll()
{
	uint32 *p = unk_8; // and the sticks behind it
	for (int32 i = 19; i >= 0; i--)
		p[i] = 0;
	buttons = 0;
	pressed = 0;
}
