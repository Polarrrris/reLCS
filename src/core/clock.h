// CClock
#pragma once
#include "types.h"
class CClock { public:
	static uint8 ms_nGameClockHours, ms_nGameClockMinutes;
	static uint16 ms_nGameClockSeconds;
	static uint8 ms_Stored_nGameClockHours, ms_Stored_nGameClockMinutes;
	static uint16 ms_Stored_nGameClockSeconds;
	static uint32 ms_nMillisecondsPerGameMinute, ms_nLastClockTick;
	static bool bClockHasBeenStored;
	static float ms_EnvMapTimeMultiplicator;
	static void Initialise(uint32 scale);
	static void Update();
	static void SetGameClock(uint8 h, uint8 m);
	static int32 GetGameClockMinutesUntil(uint8 h, uint8 m);
	static void StoreClock();
	static void RestoreClock();
	static void CalcEnvMapTimeMultiplicator();
	static uint8 GetHours() { return ms_nGameClockHours; }
	static uint8 GetMinutes() { return ms_nGameClockMinutes; }
	static uint8 GetSeconds() { return ms_nGameClockSeconds; }
	static bool GetIsTimeInRange(uint8 h1, uint8 h2);
};
