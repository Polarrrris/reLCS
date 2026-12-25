// Beginning of the PC program and what happens after every picture. LCS_DATA (or the first argument): directory of the disc, only read; LCS_SAVE: directory of the memory card.
// LCS_CLOCK=virtual: every run is the same, as fast as it goes (pc-ref always). For tests:
// LCS_PAD script for the pad, LCS_PICTURES end after so many, LCS_FRAME_MS time that a picture takes the processor (20), LCS_LOG=1 messages of the game, LCS_STATE every how many pictures a line (100). More: Trace.cpp
#include "skel.h"
#include "timer.h"
#include "world.h"
#include "pools.h"
#include "ped.h"
#include "camera.h"
#include "audiomanager.h"
#include "script.h"
#include "clock.h"
#include "render.h"
#include "streaming.h"
#include "cutscenemgr.h"
#include "frontend.h"
#include "../extras/settings.h"
extern "C" { typedef __builtin_va_list va_list_; int vfprintf(struct _IO_FILE *, const char *, va_list_); void _exit(int) __attribute__((noreturn)); }
int32 GTAGameInit(int32 argc, char **argv);
extern uint32 gNumDiscReads;
uint32 gNumPictures;
#ifdef LCS_LIBRW
sDisplayStats gDisplayStats;	// no lists: stays 0. Otherwise pc/platform_display.cpp has it
#endif
static int32 gLastPicture = -1, gStateEvery = 100, gFrameMs = 20;
static bool gLog;

cAudioManager::~cAudioManager() {}	// never called: the program ends with _exit

static int32 Number(const char *name, int32 other) { const char *s = getenv(name); return s && *s ? atoi(s) : other; }
void PlatformDebugPrint(const char *format, __builtin_va_list args) { if(gLog){ printf("[%u] ", gNumPictures); vfprintf(stdout, format, args); fflush(stdout); } }

void AutoLog();	// AutoPlay.cpp: LCS_LOG_GAME=1

static void
StateLine()
{
	CVector pos(0.0f, 0.0f, 0.0f);
	CPed *player = CPools::ms_pPedPool ? FindPlayerPed() : nil;
	if(player)
		pos = player->GetPosition();
	int32 numPeds = CPools::ms_pPedPool ? CPools::ms_pPedPool->GetNoOfUsedSpaces() : 0, numCars = CPools::ms_pVehiclePool ? CPools::ms_pVehiclePool->GetNoOfUsedSpaces() : 0;
	const sDisplayStats &d = gDisplayStats;
	int32 scripts = 0;
	if(CTheScripts::ScriptSpace)
		for(CRunningScript *p = CTheScripts::pActiveScripts; p && scripts < 1000; p = p->next)
			scripts++;
	printf("picture %u frame %u time %u ms game %u ms | player %s %.2f %.2f %.2f | peds %d cars %d scripts %d | streamed %d KB clock %02d:%02d fade %d cutscene %d menu %d/%d | disc %u | list %u quads %u starts %u gif %u errors %u\n", gNumPictures, CTimer::m_FrameCounter,
		(uint32)(gNow / CYCLES_PER_MS), CTimer::m_snTimeInMilliseconds, player ? "yes" : "no", pos.x, pos.y, pos.z, numPeds, numCars, scripts,
		CStreaming::mspInst ? CStreaming::mspInst->ms_memoryUsed / 1024 : 0, CClock::GetHours(), CClock::GetMinutes(), CDraw::FadeValue, CCutsceneMgr::IsRunning(), FrontEndMenuManager.m_bMenuActive, FrontEndMenuManager.m_nCurrScreen, gNumDiscReads, d.lists, d.quads, d.programStarts, d.gifTags, d.errors);
	fflush(stdout);
}

void
PlatformShowPicture()
{
	WindowPicture();
	gNumPictures++;
	TracePicture();
	AutoLog();
	if(gNumPictures % gStateEvery == 0)
		StateLine();
	uint32 errors = gDisplayStats.errors;
	memset(&gDisplayStats, 0, sizeof(gDisplayStats));
	gDisplayStats.errors = errors;	// of the whole run
	static const uint32 gWorkFrom = getenv("LCS_WORKFROM") ? atoi(getenv("LCS_WORKFROM")) : 0;
	static double gWorkBefore, gWork[2];	// even and odd pictures: something can be done in every second one, to compare (LCS_JOIN=2)
	if(gWorkFrom && gNumPictures >= gWorkFrom){
		const double now = ThreadTime();
		if(gNumPictures > gWorkFrom)
			gWork[gNumPictures - 1 & 1] += now - gWorkBefore;
		gWorkBefore = now;
	}
	if((int32)gNumPictures == gLastPicture){
		StateLine();
		if(gWorkFrom)	// LCS_WORKFROM=n: what the main thread worked from picture n on, without waiting. With LCS_CLOCK=virtual the same content every time
			printf("work: %.1f ms for %u pictures, even %.1f odd %.1f\n", gWork[0] + gWork[1], gNumPictures - gWorkFrom, gWork[0], gWork[1]);
		printf("END after %u pictures\n", gNumPictures);
		PlatformExit(0);
	}
	PlatformSpend(gFrameMs * CYCLES_PER_MS);
}

// Without the destructors of the global variables: the original never runs them
void CoverageExit();	// TestActivity.cpp
void PlatformExit(int32 code) { CoverageExit(); TraceExit(); SoundExit(); WindowExit(); fflush(stdout); _exit(code); }

int
main(int argc, char **argv)
{
#ifdef _WIN32
	_set_fmode(0x8000);	// _O_BINARY: no file is changed on the way, saved games above all
#endif
	const char *data = argc > 1 ? argv[1] : getenv("LCS_DATA"), *clock = getenv("LCS_CLOCK");
	if(data == nil)
		PlatformFail("where are the files of the disc? First argument or LCS_DATA");
#ifdef LCS_SDL
	gRealTime = !(clock && strcmp(clock, "virtual") == 0);
#endif
	gLog = Number("LCS_LOG", 0) != 0;
	gLastPicture = Number("LCS_PICTURES", -1);
	gStateEvery = Max<int32>(Number("LCS_STATE", 100), 1);
	gFrameMs = Number("LCS_FRAME_MS", 20);
	DiscInit(data, getenv("LCS_DATA2"));
	SoundInit(data);
	PadScriptInit(getenv("LCS_PAD"));
	TraceInit();
	TestScriptInit();
	CardDirectory(getenv("LCS_SAVE"));
#ifdef LCS_LIBRW
	SettingsInit(getenv("LCS_SAVE"), gRealTime);
#endif
	WindowInit();
	GTAGameInit(argc, argv);
	printf("the game has ended\n");
	PlatformExit(0);
}
