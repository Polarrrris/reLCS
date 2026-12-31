// cDeviceManager: the pads as the PSP version of the engine reads them
#pragma once
#include "types.h"
#include "singleton.h"
class cPadStickBase {}; // inferred from the stack: the compiler gives an empty base class a place of its own
struct cPadStick : public cPadStickBase {
	float x, y;
	cPadStick(float X, float Y) : x(X), y(Y) {}
}; // name ours
class cJoyPad {
public: // size 0x64
	int32 unk_0;
	bool m_isOpen;  // 0x04
	uint32 unk_8[16]; // 0x08
	float leftX, leftY; // 0x48 ok
	float rightX, rightY; // 0x50 ok
	union {
		uint32 buttons; // 0x58
		struct {
			uint32 select : 1; // 0x58 ok, order of the PSP buttons
			uint32 unk_1 : 2;
			uint32 start : 1;
			uint32 up : 1;
			uint32 right : 1;
			uint32 down : 1;
			uint32 left : 1;
			uint32 l : 1;
			uint32 r : 1;
			uint32 unk_10 : 2;
			uint32 triangle : 1;
			uint32 circle : 1;
			uint32 cross : 1;
			uint32 square : 1;
			uint32 unk_16 : 16;
		};
	};
	uint32 pressed;  // 0x5C, since the last frame
	uint8 m_port;  // 0x60
	cJoyPad(int32 port); // 0x2B7890
	bool Open(); // 0x2B78A8
	void Close(); // 0x2B7918, name ours
	void Poll(); // 0x2B7920
	void ClearAll(); // 0x2B7B08
	// accessors: the original shifts the bit down before it tests it
	uint32 Get_select() { return select; }
	uint32 Get_start() { return start; }
	uint32 Get_up() { return up; }
	uint32 Get_right() { return right; }
	uint32 Get_down() { return down; }
	uint8 Get_left() { return left; } // a byte here only, unlike the others: the original reads the byte
	uint32 Get_l() { return l; }
	uint32 Get_r() { return r; }
	uint32 Get_triangle() { return triangle; }
	uint32 Get_circle() { return circle; }
	uint32 Get_cross() { return cross; }
	uint32 Get_square() { return square; }
	cPadStick GetLeftStick() { return cPadStick(leftX, leftY); }
	cPadStick GetRightStick() { return cPadStick(rightX, rightY); }
};
class cDeviceManager : public base::cSingleton<cDeviceManager> {
public: // size 0x18
	cJoyPad *m_controllers[2]; // 0x0C ok
	uint32 unk_14;
	cDeviceManager(); // 0x144E60
	virtual ~cDeviceManager(); // 0x144ED8
	bool Open();
	void Close();  // 0x144FA0, name ours
	void Refresh();  // 0x144ff0
};
#define DeviceManager (*cDeviceManager::Instance())
