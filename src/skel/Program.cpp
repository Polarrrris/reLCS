// Beginning of the PC program and what happens after every picture. LCS_DATA (or the first argument): directory of the disc, only read; LCS_SAVE: directory of the memory card.
// LCS_CLOCK=virtual: every run is the same, as fast as it goes (pc-ref always). For tests:
// LCS_PAD script for the pad, LCS_PICTURES end after so many, LCS_FRAME_MS time that a picture takes the processor (20), LCS_PAD_LEAVE how long SELECT and START end the program (ms, 0 never: Input.cpp), LCS_LOG=1 messages of the game, LCS_STATE every how many pictures a line (100), LCS_TIMES=1 where the real time of each picture went (0.1 ms). More: Trace.cpp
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
#ifndef GTA_VCS
#include "frontend.h"
#else /* GTA_VCS */
#include "menu.h"
#include "cdfile.h"
#include "radar.h"
#include "messages.h"
#include "hud.h"
#include "pickups.h"
#endif /* GTA_VCS */
#include "../extras/settings.h"
extern "C" { typedef __builtin_va_list va_list_; int vfprintf(struct _IO_FILE *, const char *, va_list_); void _exit(int) __attribute__((noreturn)); }
int32 GTAGameInit(int32 argc, char **argv);
extern uint32 gNumDiscReads, gNumTurns;
uint32 gNumPictures;
#ifdef LCS_LIBRW
sDisplayStats gDisplayStats;	// no lists: stays 0. Otherwise pc/platform_display.cpp has it
#endif
static int32 gLastPicture = -1, gStateEvery = 100, gFrameMs = 20;
static bool gLog;
#ifdef LCS_LIBRW
#include "../rw/gfx.h"
extern uint64 gTimeWaited;
#endif
#ifdef GTA_VCS
extern int32 gDiscError;
extern "C" int32 CdStreamGetStatus(int32 channel);
#endif /* GTA_VCS */

cAudioManager::~cAudioManager() {}	// never called: the program ends with _exit

static int32 Number(const char *name, int32 other) { const char *s = getenv(name); return s && *s ? atoi(s) : other; }
void PlatformDebugPrint(const char *format, __builtin_va_list args) { if(gLog){ printf("[%u] ", gNumPictures); vfprintf(stdout, format, args); fflush(stdout); } }

#ifndef GTA_VCS
void AutoLog();	// AutoPlay.cpp: LCS_LOG_GAME=1

static void
#else /* GTA_VCS */
void
#endif /* GTA_VCS */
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
#ifndef GTA_VCS
	printf("picture %u frame %u time %u ms game %u ms | player %s %.2f %.2f %.2f | peds %d cars %d scripts %d | streamed %d KB clock %02d:%02d fade %d cutscene %d menu %d/%d | disc %u | list %u quads %u starts %u gif %u errors %u\n", gNumPictures, CTimer::m_FrameCounter,
		(uint32)(gNow / CYCLES_PER_MS), CTimer::m_snTimeInMilliseconds, player ? "yes" : "no", pos.x, pos.y, pos.z, numPeds, numCars, scripts,
		CStreaming::mspInst ? CStreaming::mspInst->ms_memoryUsed / 1024 : 0, CClock::GetHours(), CClock::GetMinutes(), CDraw::FadeValue, CCutsceneMgr::IsRunning(), FrontEndMenuManager.m_bMenuActive, FrontEndMenuManager.m_nCurrScreen, gNumDiscReads, d.lists, d.quads, d.programStarts, d.gifTags, d.errors);
#else /* GTA_VCS */
	printf("picture %u frame %u time %u ms game %u ms | player %s %.2f %.2f %.2f health %.0f state %d/%d mission %d | peds %d cars %d scripts %d | streamed %d KB clock %02d:%02d fade %d cutscene %d menu %d/%d | disc %u | list %u quads %u starts %u gif %u errors %u turns %u\n", gNumPictures, CTimer::m_FrameCounter,
		(uint32)(gNow / CYCLES_PER_MS), CTimer::m_snTimeInMilliseconds, player ? "yes" : "no", pos.x, pos.y, pos.z, player ? player->m_fHealth : 0.0f, player ? (int32)player->m_nPedState : -1, (int32)CWorld::Players[0].m_WBState, player && CTheScripts::ScriptSpace ? *(int32*)&CTheScripts::ScriptSpace[684 * 4] : 0, numPeds, numCars, scripts,
		CStreaming::mspInst ? CStreaming::mspInst->ms_memoryUsed / 1024 : 0, CClock::GetHours(), CClock::GetMinutes(), CDraw::FadeValue, CCutsceneMgr::Instance()->IsRunning(), cMenu::Instance()->IsActive(), cMenu::Instance()->m_nPage, gNumDiscReads, d.lists, d.quads, d.programStarts, d.gifTags, d.errors, gNumTurns);
	fflush(stdout);
}

void
ScriptLines()	// for the end of a run: where every script stands, pickups near the player
{
	int32 n = 0;
	if(CPlayerPed *player = CTheScripts::ScriptSpace ? FindPlayerPed() : nil)
		for(int32 i = 0; i < NUMPICKUPS; i++){
			const CPickup &p = CPickups::aPickUps[i];
			if(p.m_eType != PICKUP_NONE && (p.m_vecPos - player->GetPosition()).Magnitude() < 30.0f)
				printf("pickup %d type %d model %d at %.1f %.1f %.1f\n", i, p.m_eType, p.m_eModelIndex, p.m_vecPos.x, p.m_vecPos.y, p.m_vecPos.z);
		}
	if(CTheScripts::ScriptSpace)
		for(CRunningScript *p = CTheScripts::pActiveScripts; p && n < 200; p = p->next, n++)
			printf("script %.8s at %u wakes %u locals %d %d %d %d\n", p->m_abScriptName, p->m_nIp, p->m_nWakeTime, p->m_anLocalVariables[0], p->m_anLocalVariables[1], p->m_anLocalVariables[2], p->m_anLocalVariables[3]);
	if(CStreamingData *s = CStreaming::mspInst){
		cUmdReadQueue *q = cUmdReadQueue::Instance();
		printf("queue: error %d status %d current %p (linked %d file %d position %d size %d read %d) pending %u free %u\n", gDiscError, CdStreamGetStatus(0), q->m_current, q->m_current ? q->m_current->IsLinked() : -1,
			q->m_current ? q->m_current->file : -1, q->m_current ? q->m_current->position : -1, q->m_current ? q->m_current->size : -1, q->m_current ? q->m_current->numRead : -1, GetCount(q->m_pending), GetCount(q->m_free));
		printf("streaming: disabled %d processing %d, texture lists from %d, collision from %d, animations from %d, all %d\n", s->m_disabled, s->m_processing, s->m_firstTexList, s->m_firstCol, s->m_firstAnim, s->m_numInfos);
		for(CStreamingRequest *r = s->m_requests.next; r != s->m_requests.Head() && n < 300; r = r->next, n++)
			if(r->m_streamId >= 0)
				printf("request %d state %d flags %x sector %u size %u buffer %p request %p\n", r->m_streamId, s->GetInfo(r->m_streamId)->m_loadState, s->GetInfo(r->m_streamId)->m_flags,
					s->GetInfo(r->m_streamId)->m_position, s->GetInfo(r->m_streamId)->m_size, r->m_buffer, r->m_request);
			else
				printf("request given up\n");
	}
	for(int32 i = 0; i < MISSION_AUDIO_SLOTS; i++)
		printf("mission audio %d: sample %u loading %u play %u frames %u\n", i, AudioManager.m_nMissionAudioSampleIndex[i], AudioManager.m_nMissionAudioLoadingStatus[i], AudioManager.m_nMissionAudioPlayStatus[i], AudioManager.m_nMissionAudioFramesToPlay[i]);
#endif /* GTA_VCS */
	fflush(stdout);
}

#ifdef GTA_VCS
// New texts on the screen and new targets of the script on the radar (not the ones for short range), for LCS_LOG_GAME=1
bool BlipPosition(const sRadarTrace &b, CVector &pos)	// also for TestScript.cpp
{
	CEntity *e = nil;
	if(!b.m_bInUse || b.m_bShortRange) return false;
	if(b.m_eBlipType == BLIP_CAR) e = CPools::GetVehiclePool()->GetAt(b.m_nEntityHandle);
	else if(b.m_eBlipType == BLIP_CHAR) e = CPools::GetPedPool()->GetAt(b.m_nEntityHandle);
	else if(b.m_eBlipType == BLIP_OBJECT) e = CPools::GetObjectPool()->GetAt(b.m_nEntityHandle);
	else{ pos = b.m_vecPos; return true; }
	if(e == nil) return false;
	pos = e->GetPosition();
	return true;
}

void TestSees(const char *text);	// TestScript.cpp
static void
LogText(const char *kind, const uint16 *text)
{
	char plain[301]; int32 n = 0; bool code = false;	// without ~r~ and the like
	for(int32 i = 0; i < 300 && text[i]; i++) if(text[i] == '~') code = !code; else if(!code) plain[n++] = (char)text[i];
	plain[n] = 0; TestSees(plain);
	printf("%s %u: ", kind, gNumPictures);
	for(int32 i = 0; i < 300 && text[i]; i++) printf("%c", text[i] < 128 ? text[i] : '?');
	printf("\n");
}

static void
LogGame()
{
	static uint16 *brief, *big; static uint16 help[40]; static uint32 blips[75]; static CVector last;
	if(CMessages::BriefMessages[0].m_pText != brief && (brief = CMessages::BriefMessages[0].m_pText)) LogText("TEXT", brief);
	for(int32 i = 0; i < 2; i++) if(uint16 *t = CMessages::BIGMessages[i].m_Stack[0].m_pText) if(t != big) LogText("BIG", big = t);
	static uint16 *others[NUMBIGMESSAGES];	// the other styles: reason of a failure and so on
	for(int32 i = 2; i < NUMBIGMESSAGES; i++) if(uint16 *t = CMessages::BIGMessages[i].m_Stack[0].m_pText; t != others[i]){ others[i] = t; if(t){ printf("MSG style %d ", i); LogText("text", t); } }
	CHud *hud = CHud::Instance();
	if(memcmp(help, hud->m_HelpMessage, sizeof(help)) != 0){ memcpy(help, hud->m_HelpMessage, sizeof(help)); if(help[0]) LogText("HELP", hud->m_HelpMessage); }
	for(int32 i = 0; i < 75; i++){
		const sRadarTrace &b = CRadar::Instance()->ms_RadarTrace[i];
		uint32 now = b.m_bInUse && !b.m_bShortRange ? b.m_BlipIndex | b.m_eBlipType << 16 | 1 << 24 : 0;
		if(now == blips[i]) continue;
		blips[i] = now;
		CVector pos;
		if(now && BlipPosition(b, pos)){ if((pos - last).Magnitude() < 0.1f) continue; last = pos; printf("TARGET %u: %d type %d at %.1f %.1f %.1f\n", gNumPictures, i, b.m_eBlipType, pos.x, pos.y, pos.z); }
		else printf("TARGET %u: %d gone\n", gNumPictures, i);
	}
}


#endif /* GTA_VCS */

#ifdef LCS_LIBRW
static void
TimesLine()
{
	static uint64 last;
	static uint32 draws;
	uint64 now = WindowClock();
	const uint32 PART = CYCLES_PER_MS / 10;
	uint32 all = (now - last) / PART, wait = gTimeWaited / PART, show = gfx::gWork.show / PART, textures = gfx::gWork.textures / PART, models = gfx::gWork.models / PART;
	if(last)
		printf("TIMES %u all %u game %d show %u textures %u (%u) models %u (%u) wait %u draws %u\n", gNumPictures, all, (int32)(all - wait - show - textures - models), show, textures, gfx::gWork.numTextures, models, gfx::gWork.numModels, wait, gfx::gCounters.draws - draws);
	last = now;
	draws = gfx::gCounters.draws;
	gTimeWaited = 0;
	memset(&gfx::gWork, 0, sizeof(gfx::gWork));
}
#endif
void
PlatformShowPicture()
{
	CardPicture();
	WindowPicture();
	LeavePicture();
	gNumPictures++;
#ifdef LCS_LIBRW
	static bool times = getenv(GAME_ENV "TIMES") != nil;
	if(times) TimesLine();
#endif
	TracePicture();
#ifndef GTA_VCS
	AutoLog();
#else /* GTA_VCS */
	static bool log = getenv(GAME_ENV "LOG_GAME") != nil;
	if(log && FindPlayerPed()) LogGame();
#endif /* GTA_VCS */
	if(gNumPictures % gStateEvery == 0)
		StateLine();
	uint32 errors = gDisplayStats.errors;
	memset(&gDisplayStats, 0, sizeof(gDisplayStats));
	gDisplayStats.errors = errors;	// of the whole run
	static const uint32 gWorkFrom = getenv(GAME_ENV "WORKFROM") ? atoi(getenv(GAME_ENV "WORKFROM")) : 0;
	static double gWorkBefore, gWork[2];	// even and odd pictures: something can be done in every second one, to compare (LCS_JOIN=2)
	if(gWorkFrom && gNumPictures >= gWorkFrom){
		const double now = ThreadTime();
		if(gNumPictures > gWorkFrom)
			gWork[gNumPictures - 1 & 1] += now - gWorkBefore;
		if(times && gNumPictures > gWorkFrom)	// with LCS_TIMES: each picture, to find the ones that take long
			printf("WORK %u %.2f\n", gNumPictures, now - gWorkBefore);
		gWorkBefore = now;
	}
	if((int32)gNumPictures == gLastPicture){
		StateLine();
#ifdef GTA_VCS
		ScriptLines();
#endif /* GTA_VCS */
		if(gWorkFrom)	// LCS_WORKFROM=n: what the main thread worked from picture n on, without waiting. With LCS_CLOCK=virtual the same content every time
			printf("work: %.1f ms for %u pictures, even %.1f odd %.1f\n", gWork[0] + gWork[1], gNumPictures - gWorkFrom, gWork[0], gWork[1]);
		printf("END after %u pictures\n", gNumPictures);
		PlatformExit(0);
	}
	PlatformSpend(gFrameMs * CYCLES_PER_MS);
}

// Without the destructors of the global variables: the original never runs them
#ifndef GTA_VCS
void CoverageExit();	// TestActivity.cpp
void PlatformExit(int32 code) { CoverageExit(); TraceExit(); SoundExit(); WindowExit(); fflush(stdout); _exit(code); }
#else /* GTA_VCS */
void PlatformExit(int32 code) { TraceExit(); SoundExit(); WindowExit(); fflush(stdout); _exit(code); }
#endif /* GTA_VCS */

int
main(int argc, char **argv)
{
#ifdef _WIN32
	_set_fmode(0x8000);	// _O_BINARY: no file is changed on the way, saved games above all
#endif
	const char *data = argc > 1 ? argv[1] : getenv(GAME_ENV "DATA"), *clock = getenv(GAME_ENV "CLOCK");
	if(data == nil)
		PlatformFail("where are the files of the disc? First argument or LCS_DATA");
#ifdef LCS_SDL
	gRealTime = !(clock && strcmp(clock, "virtual") == 0);
#endif
	gLog = Number(GAME_ENV "LOG", 0) != 0;
	gLastPicture = Number(GAME_ENV "PICTURES", -1);
	gStateEvery = Max<int32>(Number(GAME_ENV "STATE", 100), 1);
	gFrameMs = Number(GAME_ENV "FRAME_MS", 20);
	DiscInit(data, getenv(GAME_ENV "DATA2"));
	SoundInit(data);
	PadScriptInit(getenv(GAME_ENV "PAD"));
	TraceInit();
	TestScriptInit();
	CardDirectory(getenv(GAME_ENV "SAVE"));
#ifdef LCS_LIBRW
	SettingsInit(getenv(GAME_ENV "SAVE"), gRealTime);
#endif
	WindowInit();
	GTAGameInit(argc, argv);
	printf("the game has ended\n");
	PlatformExit(0);
}
