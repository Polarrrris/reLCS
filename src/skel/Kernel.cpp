// Kernel of the PS2: time, vertical blank, timers, semaphores, event flags, calls to the second processor. The game has
// only one thread
#include "skel.h"
extern "C" {
typedef __builtin_va_list va_list_;
int vprintf(const char *, va_list_);
int vfprintf(struct _IO_FILE *, const char *, va_list_);
}

uint64 gNow;
bool gRealTime;
uint64 gTimeWaited; // for LCS_TIMES
static uint64 gClockStart; // real time - gNow
static uint64 gNextEdge = CYCLES_PER_VBLANK;
static bool gInVBlank;
uint8 gIoRegisters[0x12000] __attribute__((aligned(16))); // of the PS2; only memory here
#ifdef _WIN32
#define __executable_start __ImageBase
#define _end __bss_end__
#endif
extern "C" char __executable_start[], _end[];
static int32 (*gHandlers[4])(int32); // for the causes 2 and 3
static int32 gDisabled;

void
PlatformLog(const char *format, ...)
{
	va_list_ a;
	__builtin_va_start(a, format);
	vfprintf(stderr, format, a);
	__builtin_va_end(a);
	fflush(stderr);
}
void
PlatformFail(const char *format, ...)
{
	fflush(stdout);
	fprintf(stderr, "PLATFORM: ");
	va_list_ a;
	__builtin_va_start(a, format);
	vfprintf(stderr, format, a);
	__builtin_va_end(a);
	fprintf(stderr, "\n");
	abort();
}

// In the PC program everything the game may touch is in one block: its code and data, with the heaps in them; and the
// stack
bool
IsOurMemory(const void *p, uint32 size)
{
	size_t a = (size_t)p, here = (size_t)__builtin_frame_address(0);
	if (a >= (size_t)__executable_start && a + size <= (size_t)_end && a + size >= a)
		return true;
	return a >= here && a + size <= here + 0x800000 && a + size >= a;
}

static void
Edge()
{
	gInVBlank = !gInVBlank;
	gNextEdge += gInVBlank ? CYCLES_PER_VBLANK / 12 : CYCLES_PER_VBLANK - CYCLES_PER_VBLANK / 12;
	int32 cause = gInVBlank ? 2 : 3;
	if (gHandlers[cause])
		gHandlers[cause](cause);
}

static void
AdvanceTo(uint64 end)
{
	while (gNextEdge <= end) {
		gNow = gNextEdge;
		DiscUpdate();
		Edge();
	}
	gNow = end;
	DiscUpdate();
}

// Real time as the game should see it. After a long pause (window moved, debugger, loading) the game does not make up
// for what it has missed
static uint64
RealNow()
{
	const uint64 MAX_JUMP = 250 * CYCLES_PER_MS;
	uint64 now = WindowClock();
	if (gClockStart == 0)
		gClockStart = now - gNow;
	if (now - gClockStart > gNow + MAX_JUMP)
		gClockStart = now - gNow - MAX_JUMP;
	return Max<uint64>(now - gClockStart, gNow);
}

void
PlatformResume()
{
	if (gClockStart != 0)
		gClockStart = WindowClock() - gNow;
}

void
PlatformAdvance(uint64 cycles)
{
	uint64 end = gNow + cycles;
	if (gRealTime) {
		uint64 now;
		uint64 start = WindowClock();
		while ((now = RealNow()) < end)
			WindowSleep(end - now);
		gTimeWaited += WindowClock() - start;
		end = now;
	}
	AdvanceTo(end);
}

bool DiscBusy(); // DiscFiles.cpp
static void
Delay(uint32 usec) // the game asks again and again whether a read is over
{
	const uint64 from = StopClock();
	const bool disc = gRealTime && DiscBusy();
	PlatformAdvance((uint64)usec * CYCLES_PER_MS / 1000);
	if (disc)
		gStops.disc += StopClock() - from;
}

void
PlatformSpend(uint64 cycles)
{
	AdvanceTo(gRealTime ? RealNow() : gNow + cycles);
}

// To the edge and no further, also when the machine wakes us late: past the end of the blank the game would not see
// that there was one and wait for another (pictures of 50 ms). The next look at the clock makes up for the rest
void
PlatformWait()
{
	uint64 edge = gNextEdge;
	if (gRealTime) {
		uint64 start = WindowClock(), now;
		while ((now = RealNow()) < edge)
			WindowSleep(edge - now);
		gTimeWaited += WindowClock() - start;
	}
	AdvanceTo(edge);
}

extern "C" {
int32
DIntr()
{
	gDisabled++;
	return 1;
}
int32
EIntr()
{
	gDisabled = 0;
	return 1;
}
int32
AddIntcHandler(int32 cause, int32 (*handler)(int32), int32 next, void *arg)
{
	if (cause != 2 && cause != 3)
		PlatformFail("AddIntcHandler %d", cause);
	gHandlers[cause] = handler;
	return cause;
}
#ifdef GTA_VCS
int32
AddIntcHandler2(int32 cause, int32 (*handler)(int32), int32 next, void *arg)
{
	return AddIntcHandler(cause, handler, next, arg);
}
int32
EnableIntc(int32 cause)
{
	return 1;
}
int32
DisableIntc(int32 cause)
{
	return 1;
}
#endif /* GTA_VCS */
int32
RemoveIntcHandler(int32 cause, int32 id)
{
	gHandlers[cause & 3] = nil;
	return 0;
}
void
DelayThread(uint32 usec)
{
	Delay(usec);
}
void
FlushCache(int32 mode)
{
}
void
sceSifWriteBackDCache(void *start, void *end)
{
}
}
void
DelayThread(int32 usec)
{
	Delay(usec);
}

// Timers
static struct {
	bool used, running;
	uint64 value, since;
} gTimers[16];
extern "C" int32
InitTimers(int32 mode)
{
	return 0;
}
extern "C" int32
AllocTimer()
{
	for (int32 i = 0; i < 16; i++)
		if (!gTimers[i].used) {
			gTimers[i].used = true;
			return i;
		}
	return -1;
}
extern "C" int32
SetTimer(int32 h, uint64 value)
{
	gTimers[h].value = value;
	gTimers[h].since = gNow;
	return 0;
}
#include "timer.h"

static uint64
Value(int32 h)
{
	return gTimers[h].value + (gTimers[h].running ? gNow - gTimers[h].since : 0);
}
void
StartTimer(int32 h)
{
	if (!gTimers[h].running) {
		gTimers[h].running = true;
		gTimers[h].since = gNow;
	}
}
void
StopTimer(int32 h)
{
	gTimers[h].value = Value(h);
	gTimers[h].running = false;
}
// CTimer::Update looks here once a turn and adds whole milliseconds. While a splash screen stands the game draws
// nothing, so nobody waits, and on a fast machine a turn takes less than one: the time of the game would stand still
// and the scripts wait for ever (Steam Deck, 0.08 ms). In real time a turn without a picture lasts at least one picture
// of the television
uint32 gNumTurns; // for the lines of LCS_STATE: far more than pictures means that somebody turns without waiting

uint64
ReadTimer(int32 h)
{
	gNumTurns++;
	static uint64 last;
	static uint32 picture;
	if (gRealTime) {
		PlatformSpend(0);
		if (gNumPictures == picture && gNow < last + CYCLES_PER_VBLANK)
			PlatformAdvance(last + CYCLES_PER_VBLANK - gNow);
		last = gNow;
		picture = gNumPictures;
	}
	return Value(h);
}
uint64
ReadCycleCounter()
{
	return gNow * 2;
} // the processor has twice the clock of the bus
int64
GetTimeForSeed()
{
	const char *s = getenv(GAME_ENV "SEED");
	int64 seed = gRealTime ? (int64)WindowClock() : 0;
	if (s)
		seed = 0;
	while (s && *s >= '0' && *s <= '9')
		seed = seed * 10 + *s++ - '0';
	return seed;
}

// Semaphores and event flags. With one thread a wait that is not fulfilled at once would never end
struct sSemaphore {
	int32 count, maxCount, initCount, numWait;
	uint32 attr, option;
};
static int32 gSemas[64], gNumSemas, gNumFlags;
static uint32 gFlags[256];
extern "C" int32
CreateSema(sSemaphore *p)
{
	gSemas[gNumSemas] = p->initCount;
	return gNumSemas++;
}
int32
sceKernelCreateSema(const char *, uint32, int32 initial, int32, void *)
{
	gSemas[gNumSemas] = initial;
	return gNumSemas++;
}
int32
sceKernelSignalSema(int32 sema, int32 count)
{
	gSemas[sema] += count;
	return 0;
}
int32
sceKernelWaitSema(int32 sema, int32 count, uint32 *)
{
	if (gSemas[sema] < count)
		PlatformFail("wait for semaphore %d for ever", sema);
	gSemas[sema] -= count;
	return 0;
}
int32
sceKernelGetThreadId()
{
	return 1;
}
int32
sceKernelCreateEventFlag(const char *, uint32, uint32 bits, void *)
{
	if (++gNumFlags >= 256)
		return -1;
	gFlags[gNumFlags] = bits;
	return gNumFlags;
}
void
sceKernelSetEventFlag(uint32 flag, uint32 bits)
{
	if (flag < 256)
		gFlags[flag] |= bits;
}
void
sceKernelClearEventFlag(uint32 flag, uint32 bits)
{
	if (flag < 256)
		gFlags[flag] &= bits;
}
int32
sceKernelPollEventFlag(uint32 flag, uint32 bits, uint32 mode, uint32 *result) // as 0x1FD248, which belongs to the game
{
	if (flag >= 256)
		return 0;
	uint32 set = gFlags[flag] & bits;
	if (result)
		*result = set;
	int32 error = mode & 1 ? (set == bits ? 0 : -1) : (set != 0 ? 0 : -1);
	if (error == 0) {
		if (mode & 4)
			sceKernelClearEventFlag(flag, ~bits);
		if (mode & 8)
			sceKernelClearEventFlag(flag, 0);
	}
	return error;
}

// Calls to the programs of the second processor: done at once, but they take a little time, so loops that ask again and
// again come to an end
struct sceSifClientData {
	int32 rpc[9];
	void *serve;
	int32 unk[2];
};
extern "C" {
void
sceSifInitRpc(uint32 mode)
{
}
int
sceSifBindRpc(sceSifClientData *client, uint32 id, uint32 mode)
{
	if (id != 0x65686577 && id != 0x65686578 && id != 0x65686579)
		PlatformFail("sceSifBindRpc %x", id);
	client->serve = (void *)(size_t)id;
	return 0;
}
int
sceSifCallRpc(sceSifClientData *client, uint32 function, uint32 mode, void *send, int sendSize, void *receive,
	int receiveSize, void (*end)(void *), void *endParam)
{
	uint8 copy[4096] __attribute__((aligned(64))); // send and receive may be the same buffer
	if ((uint32)sendSize > sizeof(copy))
		PlatformFail("sceSifCallRpc: %d bytes", sendSize);
	if (sendSize)
		memcpy(copy, send, sendSize);
	PlatformSpend(CYCLES_PER_MS / 20);
	TraceRpc((uint32)(size_t)client->serve, function, (uint32 *)copy, sendSize);
	switch ((uint32)(size_t)client->serve) {
	case 0x65686577: DiscRpc(function, copy, receive); break;
	case 0x65686578: StreamRpc(function, copy, receive); break;
	case 0x65686579: SampleRpc(function, copy, receive); break;
	default: PlatformFail("sceSifCallRpc: not bound");
	}
	if (end)
		end(endParam);
	return 0;
}
void
InitIOPModules(int32 mode, int32 reset, const char *directory, int32 unk)
{
}
bool
LoadIOPModule(const char *name, int32 unk1, const char *arg, int32 unk2)
{
	return true;
}
void
sceGsResetGraph(int16 mode, int16 interlace, int16 videoMode, int16 frameMode)
{
}
void
sceGsResetPath()
{
}
#ifndef _WIN32 // there it is the function that runs them, once
void
__main()
{
} // the constructors have run already
#endif
}

// Movies are skipped
void
MoviePlayerOpen()
{
}
void
MoviePlayerClose()
{
}
void
PlayMovie(const char *name, int32 x, int32 y)
{
	PlatformLog("movie %s skipped\n", name);
}

// The memory that the linker script of the PS2 leaves free: LCS 0x673168, VCS 0x74DF54 to 0x1FE0000. In our own data,
// so that it lies below 0x10000000 (addresses in tags for the DMA controller). It begins and ends at the same place
// within 1 KB as on the PS2: cMemoryManager::Init cuts the end of a heap down to a whole KB, so what is left for the
// streaming, and with it which models go when, would else depend on where the linker puts it, and be another one with
// every build
#ifdef GTA_VCS
#define FREE_FROM "0x74DF54"
#define FREE_BEGIN "0x354" // in its KB
#else
#define FREE_FROM "0x673168"
#define FREE_BEGIN "0x168"
#endif
#ifdef LCS_64
#define FREE_SIZE \
	"0x3000000 - " FREE_BEGIN // the objects are larger, and there are copies of some chunks. The streaming heap at its
							  // end keeps its size
#else
#define FREE_SIZE "0x1FE0000 - " FREE_FROM
#endif
#ifdef _WIN32
#define FREE_SECTION "\t.bss\n"
#define FREE_SECTION_END "\n\t.text"
#else
#define FREE_SECTION ".pushsection .bss\n"
#define FREE_SECTION_END "\n\t.popsection"
#endif
asm(FREE_SECTION "\t.globl gProgramEnd, gStackEnd\n\t.balign 1024\n\t.skip " FREE_BEGIN
				 "\ngProgramEnd:\n\t.skip " FREE_SIZE "\ngStackEnd:\n\t.skip 64" FREE_SECTION_END);

// 32 MB for the streaming, so that nothing has to be thrown out: with a larger draw distance or more people and cars
// the 5 MB of the original are too few. With the virtual clock only for LCS_BIGHEAP=1: what the 32-bit and the 64-bit
// program throw out differs, because the blocks have other sizes
void *
PlatformStreamingMemory(uint32 *size)
{
	static uint8 memory[0x2000000] __attribute__((aligned(64)));
	*size = sizeof(memory);
	return gRealTime || getenv(GAME_ENV "BIGHEAP") ? memory : nil;
}

#ifdef GTA_VCS
// Called by what pc/pending.py puts in the place of functions that are not written yet
extern "C" void
PlatformPending(const char *name)
{
	PlatformFail("not written yet: %s", name);
}
extern "C" void
PlatformPendingVirtual()
{
	PlatformFail("not written yet: a virtual function");
}
#endif /* GTA_VCS */
