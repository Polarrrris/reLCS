// cSmallHeap: the heap of everything that is streamed (0x331d48-0x331f00)
#include "illegalcopy.h"
#include "types.h"
#include "heap.h"
#include "streaming.h"

void EnsureAsMuchOfStreamingMemIsAsMovableAsPossible();

cSmallHeap::cSmallHeap()
{
	m_created = false;
	m_memory = nil;
}

// the memory behind the main heap, aligned to 64 bytes
PC_ONLY(void *PlatformStreamingMemory(uint32 *size);) // a larger one, nil: as in the original
void
cSmallHeap::Initialise()
{
	PC_ONLY(uint32 bytes; if ((m_memory = (uint8 *)PlatformStreamingMemory(&bytes))) {
		Init(m_memory, bytes, 0);
		m_created = true;
		return;
	})
	uintptr memory = (uintptr)cMainMemoryManager::Instance()->GetStart() + cMainMemoryManager::Instance()->GetSize();
	uint32 size = 0x4E2000;
	size -= memory & 63;
	memory = (memory + 63) & ~(uintptr)63;
	m_memory = (uint8 *)memory;
	Init((void *)memory, size, 0);
	m_created = true;
	DebugPrintf("[--- CREATED STREAMING HEAP OK : %p %i k ---]\n", memory, size >> 10);
}

uint32
EnsureSpaceForBigFile(uint32 size)
{
	if (size > 700000) {
		int32 numFixed = cSmallHeap::msInstance.GetNumFixedBlocks();
		if (numFixed)
			DebugPrintf("Frednote : There are some non-movable blocks! ( %d ) \n", numFixed);
		DebugPrintf("MASSIVE ALLOC: DOING FULL DEFRAG TO BE SAFE");
		EnsureAsMuchOfStreamingMemIsAsMovableAsPossible();
		while (cSmallHeap::msInstance.GetNumFixedBlocks()) {
			DebugPrintf("*******************Tidying level cache*******************************\n");
			cSmallHeap::msInstance.Free((uint8 *)cSmallHeap::msInstance.GetFirstFixedBlock() + 8);
		}
		cSmallHeap::msInstance.DefragmentAll();
		CStreaming::FixupAfterDefrag();
	}
	return size;
}

cSmallHeap cSmallHeap::msInstance;
