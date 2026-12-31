#include "clock.h"
#include "timer.h"
#include "game.h"
#include "stats.h"

void debug(const char *fmt, ...);
extern bool gbFastTime;

// 0x1F8760
void
CClock::Initialise(uint32 millisecondsPerGameMinute)
{
	debug("Initialising CClock...\n");
	ms_nMillisecondsPerGameMinute = millisecondsPerGameMinute;
	ms_nLastClockTick = CTimer::m_snTimeInMilliseconds;
	ms_nGameClockHours = 12;
	ms_nGameClockMinutes = 0;
	ms_nGameClockSeconds = 0;
	ms_EnvMapTimeMultiplicator = 1.0f;
	bClockHasBeenStored = false;
	debug("CClock ready\n");
}

// 0x1F87E0
void
CClock::SetGameClock(uint8 hours, uint8 minutes)
{
	ms_nLastClockTick = CTimer::m_snTimeInMilliseconds;
	ms_nGameClockHours = hours % 24;
	ms_nGameClockMinutes = minutes % 60;
	ms_nGameClockSeconds = 0;
}

// 0x1F8830
int32
CClock::GetGameClockMinutesUntil(uint8 hours, uint8 minutes)
{
	uint32 now = ms_nGameClockHours * 60 + ms_nGameClockMinutes;
	uint32 then = hours * 60 + minutes;
	if (then < now)
		then += 24 * 60;
	return then - now;
}

// 0x1F8870
bool
CClock::GetIsTimeInRange(uint8 from, uint8 to)
{
	if (from <= to) {
		if (ms_nGameClockHours >= from && ms_nGameClockHours < to)
			return true;
	} else {
		if (ms_nGameClockHours >= from || ms_nGameClockHours < to)
			return true;
	}
	return false;
}

// 0x1F88C0
void
CClock::Update()
{
	if (CPad::GetPad(1)->NewState.Triangle) {
		// second pad triangle: fast-forward, days passed are not counted
		ms_nLastClockTick = CTimer::m_snTimeInMilliseconds;
		ms_nGameClockMinutes += 8;
		if (ms_nGameClockMinutes >= 60) {
			ms_nGameClockMinutes = 0;
			ms_nGameClockHours++;
			if (ms_nGameClockHours >= 24)
				ms_nGameClockHours = 0;
		}
	} else if (CTimer::m_snTimeInMilliseconds - ms_nLastClockTick > ms_nMillisecondsPerGameMinute || gbFastTime) {
		ms_nGameClockMinutes++;
		ms_nLastClockTick += ms_nMillisecondsPerGameMinute;
		if (gbFastTime)
			ms_nLastClockTick = CTimer::m_snTimeInMilliseconds;
		if (ms_nGameClockMinutes >= 60) {
			ms_nGameClockMinutes = 0;
			ms_nGameClockHours++;
			if (ms_nGameClockHours >= 24) {
				CStats::DaysPassed++;
				ms_nGameClockHours = 0;
			}
		}
	}
	ms_nGameClockSeconds = 60 * (CTimer::m_snTimeInMilliseconds - ms_nLastClockTick) / ms_nMillisecondsPerGameMinute;
}

// 0x1F8A28
void
CClock::CalcEnvMapTimeMultiplicator()
{
	float f = 1.0f - Abs(ms_nGameClockHours * (1.0f / 24.0f) - 0.5f);
	ms_EnvMapTimeMultiplicator = f * f;
}

// 0x1F8A78
void
CClock::StoreClock()
{
	ms_Stored_nGameClockHours = ms_nGameClockHours;
	ms_Stored_nGameClockMinutes = ms_nGameClockMinutes;
	ms_Stored_nGameClockSeconds = ms_nGameClockSeconds;
	bClockHasBeenStored = true;
}

// 0x1F8AB8
void
CClock::RestoreClock()
{
	ms_nGameClockHours = ms_Stored_nGameClockHours;
	ms_nGameClockMinutes = ms_Stored_nGameClockMinutes;
	ms_nGameClockSeconds = ms_Stored_nGameClockSeconds;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
bool gbFastTime; // 0x3D91F0
uint8 CClock::ms_nGameClockHours; // 0x3D9B74
uint8 CClock::ms_nGameClockMinutes; // 0x3D9B80
float CClock::ms_EnvMapTimeMultiplicator; // 0x3D9C64
uint16 CClock::ms_nGameClockSeconds; // 0x3D9CCC
uint32 CClock::ms_nMillisecondsPerGameMinute; // 0x3D9DD0
uint32 CClock::ms_nLastClockTick; // 0x3D9DD4
bool CClock::bClockHasBeenStored; // 0x3D9DD8
uint8 CClock::ms_Stored_nGameClockHours; // 0x3D9DDC
uint8 CClock::ms_Stored_nGameClockMinutes; // 0x3D9DDD
uint16 CClock::ms_Stored_nGameClockSeconds; // 0x3D9DDE
