// The layer between libpad and cJoyPad (0x2D2528-0x2D2C54). Names ours
#include "paddata.h"
#include "pad.h"

extern "C" {
bool LoadIOPModule(const char *name, int32 unk1, const char *arg, int32 unk2);
int scePadInit(int mode);
int scePadPortOpen(int port, int slot, void *buffer);
}
enum { PAD_DISCONNECTED = 0, PAD_FIND_CTP1 = 2, PAD_STABLE = 6, PAD_CLOSED = 7 };
enum { PAD_REQ_COMPLETE = 0, PAD_REQ_FAILED = 1 };
enum {
	PHASE_START = 0,
	PHASE_DIGITAL = 40,
	PHASE_SET_ANALOG,
	PHASE_WAIT_ANALOG,
	PHASE_ANALOG = 70,
	PHASE_WAIT_ACTUATORS,
	PHASE_PRESSURE,
	PHASE_SET_PRESSURE = 76,
	PHASE_WAIT_PRESSURE,
	PHASE_DONE = 99
};

static int32 gPadLibraryReady = 0; // 0x3D7710

void
PadInit(int32 mode)
{
	LoadIOPModule("sio2man", 0, "", 0);
	LoadIOPModule("libsd", 0, "", 0);
	LoadIOPModule("cdstream", 0, "", 0);
	LoadIOPModule("sdrdrv", 0, "", 0);
	LoadIOPModule("cdvdstm", 0, "", 0);
	LoadIOPModule("padman", 0, "", 0);
}

void
PadOpen(sPadData *pad, int32 port, int32 slot, int32 deadZone)
{
	int32 i;
	for (i = 0; i < 6; i++) {
		pad->m_actuators[i] = 0;
		pad->m_actuatorAlign[i] = 0xFF;
	}
	for (i = 0; i < 12; i++)
		pad->m_oldPressure[i] = 0;
	pad->m_actuatorAlign[0] = 0;
	pad->m_actuatorAlign[1] = 1;
	pad->m_port = port;
	pad->m_slot = slot;
	pad->m_phase = PHASE_START;
	pad->m_rawButtons = 0;
	pad->m_numReads = 0;
	pad->m_id = 0;
	if (!gPadLibraryReady) {
		scePadInit(0);
		gPadLibraryReady = 1;
	}
	pad->m_oldLeftX = 0;
	pad->m_oldLeftY = 0;
	pad->m_oldRightX = 0;
	pad->m_oldRightY = 0;
	pad->m_deltaLeftX = 0;
	pad->m_deltaLeftY = 0;
	pad->m_deltaRightX = 0;
	pad->m_deltaRightY = 0;
	scePadPortOpen(port, slot, pad->m_dmaBuffer);
	pad->m_deadZone = deadZone;
	pad->m_everPressed = 0;
	pad->m_toggles = 0;
	pad->m_oldToggles = 0;
	pad->m_justPressed = 0;
	pad->m_oldButtons = 0;
	pad->m_buttons = 0;
}

// Returns 0 if there is nothing to read, else the mode
int32
PadRead(sPadData *pad)
{
	uint8 data[32];
	int32 leftX = 0, leftY = 0, rightX = 0, rightY = 0;
	bool bDone = false;
	int32 oldId = pad->m_id;
	pad->m_numReads++;
	int32 state = scePadGetState(pad->m_port, pad->m_slot);
	if (state == PAD_DISCONNECTED || state == PAD_CLOSED) {
		pad->m_phase = PHASE_START;
		pad->m_mode = 0;
	}

	switch (pad->m_phase) {
	case PHASE_START:
		if (state == PAD_STABLE || state == PAD_FIND_CTP1) {
			int32 id = scePadInfoMode(pad->m_port, pad->m_slot, 1, 0);
			if (id == 0)
				break;
			int32 extended = scePadInfoMode(pad->m_port, pad->m_slot, 2, 0);
			if (extended > 0)
				id = extended;
			switch (id) {
			case 4: pad->m_phase = PHASE_DIGITAL; break;
			case 7: pad->m_phase = PHASE_ANALOG; break;
			default: pad->m_phase = PHASE_DONE; break;
			}
		}
		break;
	case PHASE_DIGITAL:
		if (scePadInfoMode(pad->m_port, pad->m_slot, 2, 0) == 0) {
			pad->m_mode = 1;
			pad->m_phase = PHASE_DONE;
			break;
		}
		pad->m_phase++;
	case PHASE_SET_ANALOG:
		if (scePadSetMainMode(pad->m_port, pad->m_slot, 1, 3) == 1)
			pad->m_phase++;
		break;
	case PHASE_WAIT_ANALOG:
		if (scePadGetReqState(pad->m_port, pad->m_slot) == PAD_REQ_FAILED)
			pad->m_phase--;
		if (scePadGetReqState(pad->m_port, pad->m_slot) == PAD_REQ_COMPLETE)
			pad->m_phase = PHASE_START;
		break;
	case PHASE_ANALOG:
		if (scePadInfoAct(pad->m_port, pad->m_slot, -1, 0) == 0) {
			pad->m_phase = PHASE_DONE;
			break;
		}
		if (scePadSetActAlign(pad->m_port, pad->m_slot, pad->m_actuatorAlign)) {
			pad->m_phase++;
			scePadGetReqState(pad->m_port, pad->m_slot);
		}
		break;
	case PHASE_WAIT_ACTUATORS:
		if (scePadGetReqState(pad->m_port, pad->m_slot) == PAD_REQ_FAILED)
			pad->m_phase--;
		if (scePadGetReqState(pad->m_port, pad->m_slot) == PAD_REQ_COMPLETE)
			pad->m_phase++;
		break;
	case PHASE_PRESSURE:
		if (scePadInfoPressMode(pad->m_port, pad->m_slot) == 1) {
			pad->m_phase = PHASE_SET_PRESSURE;
			break;
		}
		pad->m_mode = 2;
		pad->m_phase = PHASE_DONE;
		break;
	case PHASE_SET_PRESSURE:
		if (scePadEnterPressMode(pad->m_port, pad->m_slot) == 1)
			pad->m_phase++;
		break;
	case PHASE_WAIT_PRESSURE:
		if (scePadGetReqState(pad->m_port, pad->m_slot) == PAD_REQ_FAILED)
			pad->m_phase--;
		if (scePadGetReqState(pad->m_port, pad->m_slot) == PAD_REQ_COMPLETE) {
			pad->m_phase = PHASE_DONE;
			pad->m_mode = 3;
		}
		break;
	default: bDone = true; break;
	}

	if (state != PAD_STABLE && state != PAD_FIND_CTP1) {
		pad->leftX = leftX;
		pad->leftY = leftY;
		pad->rightX = rightX;
		pad->rightY = rightY;
		return 0;
	}

	if (pad->m_mode) {
		pad->m_oldButtons = pad->m_buttons;
		if (scePadRead(pad->m_port, pad->m_slot, data) == 0)
			return 0;
		uint16 oldRaw = pad->m_rawButtons;
		uint16 raw = ~(data[2] << 8 | data[3]);
		pad->m_rawButtons = raw;
		uint32 pressed = raw & ~oldRaw;
		uint32 now = pad->m_rawButtons;
		pad->m_buttons = now;
		pad->m_everPressed |= now;
		pad->m_oldToggles = pad->m_toggles;
		pad->m_toggles = pressed ^ pad->m_toggles;
		pad->m_justPressed = pad->m_toggles ^ pad->m_oldToggles;
	}

	if (pad->m_mode >= 2) {
		leftX = data[6] - 128;
		leftY = data[7] - 128;
		rightX = data[4] - 128;
		rightY = data[5] - 128;
		pad->m_deltaLeftX = leftX - pad->m_oldLeftX;
		pad->m_deltaLeftY = leftY - pad->m_oldLeftY;
		pad->m_deltaRightX = rightX - pad->m_oldRightX;
		pad->m_deltaRightY = rightY - pad->m_oldRightY;
		pad->m_oldLeftX = leftX;
		pad->m_oldLeftY = leftY;
		pad->m_oldRightX = rightX;
		pad->m_oldRightY = rightY;
		if (Abs(leftX) < pad->m_deadZone)
			leftX = 0;
		if (Abs(leftY) < pad->m_deadZone)
			leftY = 0;
		if (Abs(rightX) < pad->m_deadZone)
			rightX = 0;
		if (Abs(rightY) < pad->m_deadZone)
			rightY = 0;
	}
	pad->leftX = leftX;
	pad->leftY = leftY;
	pad->rightX = rightX;
	pad->rightY = rightY;

	if (data[0] == 0 && pad->m_mode == 3) {
		for (int32 i = 0; i < 12; i++) {
			pad->m_deltaPressure[i] = data[8 + i] - pad->m_oldPressure[i];
			pad->m_pressure[i] = data[8 + i];
			pad->m_oldPressure[i] = data[8 + i];
		}
	}

	pad->m_id = data[1];
	if (bDone && pad->m_id > 0 && oldId && pad->m_id != oldId) { // another pad: start again
		pad->m_phase = PHASE_START;
		pad->m_id = 0;
		pad->m_mode = 0;
	}
	return pad->m_mode;
}
