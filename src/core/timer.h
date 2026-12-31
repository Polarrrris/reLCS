// CTimer
#pragma once
#include "types.h"
class CTimer {
public:
	static uint32 m_snVBlankCount, m_snTimeInMilliseconds, m_snPreviousTimeInMilliseconds,
		m_snTimeInMillisecondsNonClipped, m_snTimeInMillisecondsPauseMode;
	static uint32 m_snFrameTimeInCycles, m_snFrameTimeInScanLines, m_FrameCounter, m_snTotalTimePlayedInMilliseconds;
	static float ms_fTimeScale, ms_fTimeStep, ms_fTimeStepNonClipped;
	static bool m_UserPause, m_CodePause;
	static int32 m_sbInstalledVBlankCounter;
	static void Initialise();
	static void Shutdown();
	static void Update();
	static void Suspend();
	static void Resume();
	static void Stop();
	static void StartUserPause();
	static void EndUserPause();
	static uint32 GetCyclesPerMillisecond();
	static uint32 GetCyclesPerFrame();
	static bool GetIsSlowMotionActive();
	static bool GetIsPaused() { return m_UserPause || m_CodePause; }
	static uint32 GetTimeInMillisecondsPauseMode() { return m_snTimeInMillisecondsPauseMode; }
	static uint32 GetTimeInMilliseconds() { return m_snTimeInMilliseconds; }
	static const uint32 &GetFrameCounter() { return m_FrameCounter; }
	static float GetTimeStepInMillisecondsF()
	{
		return ms_fTimeStep / 50.0f * 1000.0f;
	} // name ours; the form in the ped code
	static float GetTimeStep() { return ms_fTimeStep; }
	static void SetTimeStep(float step)
	{
		float &timeStep = ms_fTimeStep;
		timeStep = step;
	}
	static uint32 GetTimeStepInMilliseconds() { return (uint32)(ms_fTimeStep * 20.0f); }
	static float GetTimeStepInSeconds() { return ms_fTimeStep / 50.0f; }
	static float GetTimeStepNonClipped() { return ms_fTimeStepNonClipped; }
	static uint32 GetPreviousTimeInMilliseconds() { return m_snPreviousTimeInMilliseconds; }
	static float GetTimeStepNonClippedInSeconds() { return ms_fTimeStepNonClipped / 50.0f; }
	static void SetTimeScale(float ts) { ms_fTimeScale = ts; }
};

// Timer functions of the PS2 layer. The handle is one of the hardware counters, extended to 64 bits
void AddVBlankCallback(int32 (*function)(void *), void *data); // 0x2D9390
int32 VBlankCounter(void *);
void StartTimer(int32 handle);
void StopTimer(int32 handle);
uint64 ReadTimer(int32 handle);
uint64 ReadCycleCounter();
void SetupPerformanceCounters();
void StartGameTimer();
