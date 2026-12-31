// What libpad gives, prepared for the game (PadData.cpp, 0x2aadc8-0x2ab508). Names ours
#pragma once
#include "types.h"
struct sPadData { // 0x1C0
	uint8 m_dmaBuffer[256];
	uint32 m_buttons; // 0x100, now pressed
	uint32 m_everPressed; // 0x104
	uint32 m_toggles; // 0x108, changes with each press
	uint32 m_oldToggles; // 0x10C
	uint32 m_justPressed; // 0x110
	uint32 m_oldButtons; // 0x114
	int32 m_port, m_slot; // 0x118
	uint16 m_rawButtons; // 0x120
	int32 m_phase;  // 0x124, of the setup
	int32 m_id;  // 0x128, kind of pad
	int32 m_mode;  // 0x12C, 0 nothing, 1 digital, 2 with sticks, 3 with pressure
	int32 m_deadZone; // 0x130
	uint32 m_numReads; // 0x134
	int8 leftX, leftY, rightX, rightY; // 0x138
	int8 m_oldLeftX, m_oldLeftY, m_oldRightX, m_oldRightY; // 0x13C, without dead zone
	int16 m_deltaLeftX, m_deltaLeftY, m_deltaRightX, m_deltaRightY; // 0x140
	int16 m_deltaPressure[12]; // 0x148
	uint8 m_pressure[12]; // 0x160
	uint8 m_oldPressure[12]; // 0x16C
	uint8 m_actuators[6]; // 0x178
	uint8 m_actuatorAlign[6]; // 0x17E
} __attribute__((aligned(64)));
void PadInit(int32 mode); // 0x2D2528
void PadOpen(sPadData *pad, int32 port, int32 slot, int32 deadZone); // 0x2D25E8
int32 PadRead(sPadData *pad); // 0x2D2700
