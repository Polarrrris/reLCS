// Interrupts of the main processor off and on. Nothing calls them; names ours
#include "types.h"

void
DisableInterrupts() // 0x2752D8
{
#ifndef LCS_PC
	__asm__ volatile("sync\n\tsync.p\n\tdi\n\tnop\n\tnop\n\tnop" : : : "memory");
#endif
}

void
EnableInterrupts() // 0x2752F8
{
#ifndef LCS_PC
	__asm__ volatile("sync\n\tsync.p\n\tei\n\tnop\n\tnop\n\tnop" : : : "memory");
#endif
}
