// On-screen clock and counters of the missions. Offsets from CHud::Draw
#pragma once
#include "rgba.h"
enum { COUNTER_DISPLAY_NUMBER, COUNTER_DISPLAY_BAR };
#define NUMONSCREENCOUNTERS 3
class COnscreenTimerEntry {
public: // 0x48 bytes
	uint32 m_nClockOffset;  // 0x00
	char m_aClockText[10];  // 0x04
	char m_aClockBuffer[42]; // 0x0E
	bool m_bClockProcessed;  // 0x38
	bool m_bClockGoingDown;  // 0x3C
	CRGBA m_colour;   // 0x40, name ours
	uint8 m_bHidden;  // 0x44, name ours: set in the frame in which the second changes
	void Process();
	void ProcessForDisplayClock();
};
class COnscreenCounterEntry {
public: // 0x5C bytes
	uint32 m_nCounterOffset; // 0x00
	uint32 m_nMaximum;  // 0x04, name ours: shown after a slash, -1 for none
	char m_aCounterText[10]; // 0x08
	char m_aCounterText2[10]; // 0x12, name ours: large text in the middle of the lines
	uint16 unk_1C;   // last argument of AddCounter
	uint16 m_nType;   // 0x1E
	char m_aCounterBuffer[42]; // 0x20
	bool m_bCounterProcessed; // 0x4C
	CRGBA m_colour, m_colour2; // 0x50, 0x54, names ours
	bool m_bPrefix;   // 0x58, name ours: writes "$" before the number
	void ProcessForDisplayCounter();
};
class COnscreenTimer {
public:
	COnscreenTimerEntry m_sClocks[1]; // 0x00
	COnscreenCounterEntry m_sCounters[NUMONSCREENCOUNTERS]; // 0x48
	uint8 m_bProcessed;  // 0x15C
	uint8 m_bDisabled;  // 0x15D
	static CRGBA ms_nextColour; // 3d9b50, name ours: colour of the next entry, white: the usual one
	static CRGBA ms_nextColour2; // 3d9b58, name ours
	void Init();
	void Process();
	void ProcessForDisplay();
	void AddClock(uint32 offset, char *text, bool bGoingDown);
	void AddCounter(uint32 offset, uint16 type, char *text, uint16 pos, int32 maximum, char *text2, uint16 a8);
	void ClearClock(uint32 offset);
	void ClearCounter(uint32 offset);
	void ChangeCounterPrefix(uint32 offset, bool prefix);
};
struct PagerMessage { // 0x2C bytes
	uint16 *m_pText;  // 0x00
	uint16 m_nSpeedMs;  // 0x04
	int16 m_nCurrentPosition; // 0x06
	uint16 m_nStringLength;  // 0x08
	uint16 m_nPriority;  // 0x0A
	uint32 m_nTimeToChangePosition; // 0x0C
	int16 unused;   // 0x10
	int32 m_nNumber[6];  // 0x14
};
#define NUMPAGERMESSAGES 8
class CPager {
public:
	uint16 m_nNumDisplayLetters; // 0x00
	PagerMessage m_messages[NUMPAGERMESSAGES]; // 0x04
	void Init();
	void Process();
	void Display();
	void ClearMessages();
	void RestartCurrentMessage();
};
class CZone;
class CPlaceName {
public:
	CZone *m_pZone;   // 0x00
	CZone *m_pZone2;  // 0x04
	uint16 m_nAdditionalTimer; // 0x08
	CPlaceName();
	void Init();
	void Process();
	void ProcessAfterFrontEndShutDown();
	void Display();
};
class CCurrentVehicle {
public:
	class CVehicle *m_pCurrentVehicle; // 0x00
	CCurrentVehicle();
	void Init();
	void Process();
	void Display();
};
class CUserDisplay {
public:
	static COnscreenTimer OnscnTimer; // 42aa48
	static CPager Pager; // 664f28
	static CPlaceName PlaceName; // 42aa38
	static CCurrentVehicle CurrentVehicle; // 3d9898
	static void Init();
	static void Process();
};
