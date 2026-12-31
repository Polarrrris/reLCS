// COnscreenTimer: clocks and counters that the mission script shows at the right of the screen. Names after Vice City
#include "onscreentimer.h"
#include "hud.h"
#include "timer.h"
#include "script.h"
#include "dmaudio.h"

extern "C" char *strncpy(char *dst, const char *src, size_t n);

#define NUMONSCREENCLOCKS 1
#define SCRIPTVAR(offset) ((int32 *)&CTheScripts::ScriptSpace[offset])
#define COLOUR_SET(c) (*(uint32 *)&(c) != 0xFFFFFFFF)

void
COnscreenTimerEntry::ProcessForDisplayClock()
{
	int32 time = *SCRIPTVAR(m_nClockOffset);
	int32 seconds = time / 1000;
	int32 minutes = seconds / 60;
	seconds %= 60;
	sprintf(m_aClockBuffer, "%d:%02d", minutes % 100, seconds);
}

void
COnscreenCounterEntry::ProcessForDisplayCounter()
{
	int32 counter = *SCRIPTVAR(m_nCounterOffset);
	char prefix[2];
	memset(prefix, 0, sizeof(prefix));
	if (m_bPrefix)
		sprintf(prefix, "$");
	char maximum[6];
	memset(maximum, 0, sizeof(maximum));
	if (m_nMaximum != -1) {
		uint32 total = Min(m_nMaximum, 99u);
		m_nMaximum = total;
		if (counter >= 99)
			counter = 99;
		sprintf(maximum, "/%d", total);
	}
	sprintf(m_aCounterBuffer, "%s%d%s", prefix, counter, maximum);
}

void
COnscreenTimerEntry::Process()
{
	if (m_nClockOffset == 0)
		return;
	int32 step = CTimer::GetTimeStepInMilliseconds();
	int32 *timer = SCRIPTVAR(m_nClockOffset);
	int32 oldSeconds = *timer / 1000;
	if (m_bClockGoingDown) {
		*timer -= step;
		timer = SCRIPTVAR(m_nClockOffset);
		int32 newTime = *timer;
		if (newTime < 0) {
			*timer = 0;
			m_nClockOffset = 0;
			m_aClockText[0] = '\0';
			m_bClockProcessed = false;
		} else if (oldSeconds < 12) {
			int32 newSeconds = newTime / 1000;
			m_bHidden = false;
			if (newSeconds != oldSeconds) {
				m_bHidden = true;
				DMAudio.PlayFrontEndSound(SOUND_CLOCK_TICK, newSeconds);
			}
		}
	} else
		*timer += step;
}

void
COnscreenTimer::Init()
{
	uint16 i, j;
	m_bDisabled = false;
	for (i = 0; i < NUMONSCREENCOUNTERS; i++) {
		m_sCounters[i].m_nCounterOffset = 0;
		m_sCounters[i].m_nMaximum = -1;
		for (j = 0; j < 10; j++) {
			m_sCounters[i].m_aCounterText[j] = '\0';
			m_sCounters[i].m_aCounterText2[j] = '\0';
		}
		m_sCounters[i].unk_1C = 0;
		m_sCounters[i].m_nType = 0;
		m_sCounters[i].m_bCounterProcessed = false;
		m_sCounters[i].m_colour = CRGBA(112, 132, 157, 255);
		m_sCounters[i].m_colour2 = CRGBA(42, 58, 81, 255);
	}
	for (i = 0; i < NUMONSCREENCLOCKS; i++) {
		m_sClocks[i].m_nClockOffset = 0;
		for (j = 0; j < 10; j++)
			m_sClocks[i].m_aClockText[j] = '\0';
		m_sClocks[i].m_bClockProcessed = false;
		m_sClocks[i].m_bClockGoingDown = true;
		m_sClocks[i].m_colour = CRGBA(244, 225, 91, 255);
		m_sClocks[i].m_bHidden = false;
	}
}

void
COnscreenTimer::ProcessForDisplay()
{
	if (CHud::m_Wants_To_Draw_Hud) {
		m_bProcessed = false;
		uint16 i = 0;
		COnscreenTimerEntry *clock = m_sClocks;
		for (; i < NUMONSCREENCLOCKS; i++, clock++) {
			clock->m_bClockProcessed = false;
			if (clock->m_nClockOffset != 0) {
				clock->ProcessForDisplayClock();
				clock->m_bClockProcessed = true;
				m_bProcessed = true;
			}
		}
		COnscreenCounterEntry *counter = m_sCounters;
		for (i = 0; i < NUMONSCREENCOUNTERS; i++, counter++) {
			counter->m_bCounterProcessed = false;
			if (counter->m_nCounterOffset != 0) {
				counter->ProcessForDisplayCounter();
				counter->m_bCounterProcessed = true;
				m_bProcessed = true;
			}
		}
	}
}

void
COnscreenTimer::Process()
{
	if (!m_bDisabled) {
		COnscreenTimerEntry *clock = m_sClocks;
		for (uint16 i = 0; i < NUMONSCREENCLOCKS; i++, clock++)
			clock->Process();
	}
}

void
COnscreenTimer::AddClock(uint32 offset, char *text, bool bGoingDown)
{
	uint16 i;
	for (i = 0; i < NUMONSCREENCLOCKS; i++)
		; //! GUESS: an empty loop, what was in it is not known
	COnscreenTimerEntry *clock = m_sClocks;
	for (i = 0; i < NUMONSCREENCLOCKS; i++, clock++) {
		if (clock->m_nClockOffset == 0) {
			clock->m_nClockOffset = offset;
			clock->m_bClockGoingDown = bGoingDown;
			clock->m_bHidden = false;
			if (!COLOUR_SET(ms_nextColour))
				clock->m_colour = CRGBA(244, 225, 91, 255);
			else {
				clock->m_colour.b = ms_nextColour.b;
				clock->m_colour.r = ms_nextColour.r;
				clock->m_colour.g = ms_nextColour.g;
				ms_nextColour.b = 255;
				ms_nextColour.g = 255;
				ms_nextColour.r = 255;
				ms_nextColour.a = 255;
			}
			if (text)
				strncpy(clock->m_aClockText, text, 10);
			else
				clock->m_aClockText[0] = '\0';
			break;
		}
	}
}

void
COnscreenTimer::AddCounter(uint32 offset, uint16 type, char *text, uint16 pos, int32 maximum, char *text2, uint16 a8)
{
	for (uint16 i = 0; i < NUMONSCREENCOUNTERS; i++)
		; //! GUESS: an empty loop, what was in it is not known
	COnscreenCounterEntry *counter = &m_sCounters[pos];
	if (counter->m_nCounterOffset != 0)
		return;
	counter->m_nCounterOffset = offset;
	counter->m_nMaximum = maximum;
	if (text)
		strncpy(counter->m_aCounterText, text, 10);
	else
		counter->m_aCounterText[0] = '\0';
	if (text2)
		strncpy(counter->m_aCounterText2, text2, 10);
	else
		counter->m_aCounterText2[0] = '\0';
	counter->unk_1C = a8;
	counter->m_nType = type;
	counter->m_bPrefix = false;
	if (!COLOUR_SET(ms_nextColour))
		counter->m_colour = CRGBA(112, 132, 157, 255);
	else {
		counter->m_colour.b = ms_nextColour.b;
		counter->m_colour.r = ms_nextColour.r;
		counter->m_colour.g = ms_nextColour.g;
		ms_nextColour.b = 255;
		ms_nextColour.g = 255;
		ms_nextColour.r = 255;
		ms_nextColour.a = 255;
	}
	if (!COLOUR_SET(ms_nextColour2))
		counter->m_colour2 = CRGBA(42, 58, 81, 255);
	else {
		counter->m_colour2.b = ms_nextColour2.b;
		counter->m_colour2.r = ms_nextColour2.r;
		counter->m_colour2.g = ms_nextColour2.g;
		ms_nextColour2.b = 255;
		ms_nextColour2.g = 255;
		ms_nextColour2.r = 255;
		ms_nextColour2.a = 255;
	}
}

void
COnscreenTimer::ClearClock(uint32 offset)
{
	for (uint16 i = 0; i < NUMONSCREENCLOCKS; i++)
		if (m_sClocks[i].m_nClockOffset == offset) {
			m_sClocks[i].m_nClockOffset = 0;
			m_sClocks[i].m_aClockText[0] = '\0';
			m_sClocks[i].m_bClockProcessed = false;
			m_sClocks[i].m_bClockGoingDown = true;
			m_sClocks[i].m_bHidden = false;
		}
}

void
COnscreenTimer::ClearCounter(uint32 offset)
{
	for (uint16 i = 0; i < NUMONSCREENCOUNTERS; i++)
		if (m_sCounters[i].m_nCounterOffset == offset) {
			m_sCounters[i].m_nCounterOffset = 0;
			m_sCounters[i].m_aCounterText[0] = '\0';
			m_sCounters[i].m_aCounterText2[0] = '\0';
			m_sCounters[i].m_nType = 0;
			m_sCounters[i].m_bCounterProcessed = false;
			m_sCounters[i].m_bPrefix = false;
			m_sCounters[i].unk_1C = 0;
		}
}

void
COnscreenTimer::ChangeCounterPrefix(uint32 offset, bool prefix)
{
	COnscreenCounterEntry *counter = m_sCounters;
	for (uint16 i = 0; i < NUMONSCREENCOUNTERS; i++, counter++)
		if (counter->m_nCounterOffset == offset) {
			counter->m_bPrefix = prefix;
			return;
		}
}

CRGBA COnscreenTimer::ms_nextColour(255, 255, 255, 255); // 0x356220, no colour set
CRGBA COnscreenTimer::ms_nextColour2(255, 255, 255, 255);
