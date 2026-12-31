// CMemoryHeap: the heap for tests of the developers, only the calls are left (0x1CC5A0 to 0x1CC6A7). File name ours
#include "heap.h"

CMemoryHeap::CMemoryHeap() { unk_174 = 0; }

void
CMemoryHeap::RegisterMemPointer(void *ptr)
{
}

void
CMemoryHeap::PushMemId(int32 id)
{
}

void
CMemoryHeap::PopMemId()
{
}

void
unk_1CC5D0()
{
}

void *
MainMemoryAllocateAligned(uint32 size, uint32 alignment)
{
	return cMainMemoryManager::Instance()->AllocateAligned(size, alignment);
}

void
MainMemoryFreeAligned(void *p)
{
	cMainMemoryManager::Instance()->Free(p);
}

CMemoryHeap gMainHeap; // 0x418110
