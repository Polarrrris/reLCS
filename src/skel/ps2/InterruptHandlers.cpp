// Handlers of the hardware interrupts: a cause is enabled as long as it has a handler. Names ours, the extern "C" ones
// are the SDK's
#include "types.h"

extern "C" int32 AddIntcHandler2(int32 cause, int32 (*handler)(int32), int32 next, void *arg); // 0x37D350
extern "C" int32 RemoveIntcHandler(int32 cause, int32 id); // 0x37D360
extern "C" int32 EnableIntc(int32 cause); // 0x37DF10
extern "C" int32 DisableIntc(int32 cause); // 0x37DEA8
static int32 numInterruptHandlers[16]; // 0x43D930

int32
AddInterruptHandler(int32 cause, int32 (*handler)(int32), int32 next, void *arg)
{
	int32 id = AddIntcHandler2(cause, handler, next, arg);
	if (++numInterruptHandlers[cause] == 1)
		EnableIntc(cause);
	return id;
}

int32
RemoveInterruptHandler(int32 cause, int32 id)
{
	if (--numInterruptHandlers[cause] == 0)
		DisableIntc(cause);
	return RemoveIntcHandler(cause, id);
}
