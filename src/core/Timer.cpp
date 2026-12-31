#include "timer.h"
#include "game.h"
#include "dmaudio.h"

#define CYCLES_PER_MILLISECOND 147456

extern uint32 suspendDepth;
extern uint8 gbTimerHalted PC_NAME("gbMenuActive"); // 3d8ba4

// 0x3D72B8.. in this order: the file's initialised data
uint32 CTimer::m_snTimeInMillisecondsPauseMode = 1;
int32 unk_3D72BC = 0; // not referenced here
static int32 timerHandle = -1;
int32 CTimer::m_sbInstalledVBlankCounter = 0;
uint32 CTimer::m_snVBlankCount = 0;
static uint64 lastTimerValue = 0;

extern "C" int32 InitTimers(int32 mode); // 0x3681B0..: the timer library of the SDK, names ours
extern "C" int32 AllocTimer(); // 0x368C98
extern "C" int32 SetTimer(int32 handle, uint64 value); // 0x368DC8

void
SetupPerformanceCounters()
{
	if (timerHandle < 0) {
		InitTimers(0);
		timerHandle = AllocTimer();
		SetTimer(timerHandle, 0);
	}
	StartTimer(timerHandle);
}

void
StartGameTimer()
{
	StartTimer(timerHandle);
}

int32
VBlankCounter(void *)
{
	CTimer::m_snVBlankCount++;
	PC_ONLY(return 0;)
} // no return value, nobody reads it

void
CTimer::Initialise()
{
	debug("Initialising CTimer...\n");
	if (!m_sbInstalledVBlankCounter) {
		AddVBlankCallback(VBlankCounter, nil);
		m_sbInstalledVBlankCounter = 1;
	}
	m_UserPause = false;
	m_CodePause = false;
	m_snTimeInMilliseconds = 1;
	m_snPreviousTimeInMilliseconds = 0;
	m_snTimeInMillisecondsNonClipped = 0;
	ms_fTimeScale = 1.0f;
	suspendDepth = 0;
	ms_fTimeStep = 1.0f;
	m_snFrameTimeInCycles = 0;
	m_snFrameTimeInScanLines = 0;
	SetupPerformanceCounters();
	if (timerHandle >= 0)
		StopTimer(timerHandle);
	m_FrameCounter = 0;
	DMAudio.ResetTimers(m_snTimeInMilliseconds);
	debug("CTimer ready\n");
}

void
CTimer::Shutdown()
{
	StopTimer(timerHandle);
}

void
CTimer::Update()
{
	m_snPreviousTimeInMilliseconds = m_snTimeInMilliseconds;
	uint64 now = ReadTimer(timerHandle);
	m_snFrameTimeInCycles = (uint32)(now - lastTimerValue);
	lastTimerValue = now;
	REPLAY(ReplayFrameTime(&m_snFrameTimeInCycles);)
	m_snTimeInMillisecondsPauseMode += m_snFrameTimeInCycles / CYCLES_PER_MILLISECOND;
	if (m_UserPause || m_CodePause || gbTimerHalted)
		m_snFrameTimeInCycles = 0;
	m_snTimeInMilliseconds += (uint32)(ms_fTimeScale * m_snFrameTimeInCycles * (1.0f / CYCLES_PER_MILLISECOND));
	m_snTimeInMillisecondsNonClipped +=
		(uint32)(ms_fTimeScale * m_snFrameTimeInCycles * (1.0f / CYCLES_PER_MILLISECOND));
	ms_fTimeStep = m_snFrameTimeInCycles * ms_fTimeScale * (0.05f / CYCLES_PER_MILLISECOND);
	SetupPerformanceCounters();
	if (ms_fTimeStep < 0.5f && !m_UserPause && !m_CodePause && !gbTimerHalted && !CSpecialFX::bSnapShotActive)
		ms_fTimeStep = 0.5f;
	ms_fTimeStepNonClipped = ms_fTimeStep;
	if (CRecordDataForGame::RecordingState != 2) {
		ms_fTimeStep = MinF(3.0f, ms_fTimeStep);
		m_snTimeInMilliseconds = Min(m_snTimeInMilliseconds, m_snPreviousTimeInMilliseconds + 60);
	}
	if (CRecordDataForChase::Status == 1) {
		ms_fTimeStep = 1.0f;
		m_snTimeInMilliseconds = m_snPreviousTimeInMilliseconds + 16;
	}
	m_FrameCounter++;
}

void
CTimer::Suspend()
{
	if (++suspendDepth > 1)
		return;
	StopTimer(timerHandle);
}

void
CTimer::Resume()
{
	if (--suspendDepth)
		return;
	StartGameTimer();
}

uint32
CTimer::GetCyclesPerMillisecond()
{
	return CYCLES_PER_MILLISECOND;
}
uint32
CTimer::GetCyclesPerFrame()
{
	return ReadCycleCounter();
}
bool
CTimer::GetIsSlowMotionActive()
{
	return ms_fTimeScale < 1.0f;
}
void
CTimer::Stop()
{
	StopTimer(timerHandle);
}
void
CTimer::StartUserPause()
{
	m_UserPause = true;
}
void
CTimer::EndUserPause()
{
	m_UserPause = false;
}

// Not in Vice City, names ours
uint32
GetTimeInMicroseconds() // 0x2B50D0
{
	return CTimer::GetCyclesPerFrame() / CTimer::GetCyclesPerMillisecond() * 1000;
}

float
GetTimeInSeconds() // 0x2B5118
{
	return (CTimer::GetCyclesPerFrame() / CTimer::GetCyclesPerMillisecond()) / 1000.0f;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
uint32 CTimer::m_snTotalTimePlayedInMilliseconds; // 0x3D72BC
uint32 suspendDepth; // 0x3D99EC
uint32 CTimer::m_FrameCounter; // 0x3D9B6C
uint32 CTimer::m_snTimeInMilliseconds; // 0x3D9B70
float CTimer::ms_fTimeStep; // 0x3D9B8C
uint32 CTimer::m_snPreviousTimeInMilliseconds; // 0x3D9BC4
bool CTimer::m_CodePause; // 0x3D9C68
bool CTimer::m_UserPause; // 0x3D9CB4
float CTimer::ms_fTimeScale; // 0x3D9CE4
float CTimer::ms_fTimeStepNonClipped; // 0x3D9D9C
uint32 CTimer::m_snTimeInMillisecondsNonClipped; // 0x3DA0D4
uint32 CTimer::m_snFrameTimeInCycles; // 0x3DA0D8
uint32 CTimer::m_snFrameTimeInScanLines; // 0x3DA0DC
