// Threads, semaphores and event flags as the PSP has them, on the PlayStation 2 (0x1FD088-0x1FD318). The semaphores are
// those of the console; it has no event flags, so they are words in memory. src/skel/Kernel.cpp does this work on the
// PC
#include "types.h"

enum {
	NUM_EVENT_FLAGS = 256,

	// how sceKernelPollEventFlag looks at the bits; names ours
	EVENT_WAIT_ALL = 1, // otherwise one of them is enough
	EVENT_CLEAR_BITS = 4,
	EVENT_CLEAR_ALL = 8,
};
struct sSemaParam {
	int currentCount, maxCount, initCount, numWaitThreads;
	unsigned int attr, option;
};
extern "C" {
int CreateSema(sSemaParam *param);
int SignalSema(int id);
int WaitSema(int id);
int GetThreadId();
int DIntr();
int EIntr();
}

uint32 gNumEventFlags = 0; // 0x3D5300, number 0 stays free
volatile uint32 gEventFlags[NUM_EVENT_FLAGS]; // 0x42ABD8

// GUESS: the order of the two ways out of sceKernelCreateEventFlag needs a second test of the number there, which the
// compiler drops
inline void
InitEventFlag(uint32 flag, uint32 bits)
{
	if (flag < NUM_EVENT_FLAGS)
		gEventFlags[flag] = bits;
}

int32
sceKernelCreateSema(const char *name, uint32 attributes, int32 initial, int32 max, void *options) // 0x1FD088, name ours
{
	sSemaParam param;
	param.currentCount = initial;
	param.maxCount = max;
	param.initCount = initial;
	param.numWaitThreads = 1;
	param.attr = 0;
	param.option = 0;
	return CreateSema(&param);
}

int32
sceKernelGetThreadId() // 0x1FD0D0, name ours
{
	return GetThreadId();
}

int32
sceKernelSignalSema(int32 sema, int32 count) // 0x1FD0F0, name ours
{
	return SignalSema(sema);
}

int32
sceKernelWaitSema(int32 sema, int32 count, uint32 *timeout) // 0x1FD118, name ours
{
	return WaitSema(sema);
}

void
sceKernelSetEventFlag(uint32 flag, uint32 bits) // 0x1FD140
{
	if (flag < NUM_EVENT_FLAGS) {
		DIntr();
		gEventFlags[flag] |= bits;
		EIntr();
	}
}

void
sceKernelClearEventFlag(uint32 flag, uint32 bits) // 0x1FD1A0
{
	if (flag < NUM_EVENT_FLAGS) {
		DIntr();
		gEventFlags[flag] &= bits;
		EIntr();
	}
}

int32
sceKernelCreateEventFlag(const char *name, uint32 attributes, uint32 bits, void *options) // 0x1FD200
{
	if (++gNumEventFlags >= NUM_EVENT_FLAGS)
		return -1;
	InitEventFlag(gNumEventFlags, bits);
	return gNumEventFlags;
}

int32
sceKernelPollEventFlag(uint32 flag, uint32 bits, uint32 mode, uint32 *result) // 0x1FD248
{
	if (flag < NUM_EVENT_FLAGS) {
		DIntr();
		uint32 set = gEventFlags[flag] & bits;
		if (result)
			*result = set;
		int32 error;
		if (mode & EVENT_WAIT_ALL)
			error = set == bits ? 0 : -1;
		else
			error = set != 0 ? 0 : -1;
		if (error == 0) {
			if (mode & EVENT_CLEAR_BITS)
				sceKernelClearEventFlag(flag, ~bits);
			if (mode & EVENT_CLEAR_ALL)
				sceKernelClearEventFlag(flag, 0);
		}
		EIntr();
		return error;
	}
	return 0;
}
