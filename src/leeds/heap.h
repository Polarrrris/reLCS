// Memory heaps
#pragma once
#include "types.h"
enum {
	MEMID_POOLS = 4,
	MEMID_STREAM = 6,
	MEMID_STREAM_MODELS,
	MEMID_STREAM_TEXTURES = 9,
	MEMID_STREAM_COLLISION,
	MEMID_STREAM_ANIMATION,
	MEMID_COLLISION = 13
};
class CMemoryHeap {
public:
	uint8 unk_0[0x174];
	uint32 unk_174; // size of the class unknown
	CMemoryHeap();
	void PushMemId(int32 id);
	void PopMemId();
	void RegisterMemPointer(void *ptr);
};
extern CMemoryHeap gMainHeap;
#define MEMBLOCK_FREE 0x80000000
#define MEMBLOCK_NEXT_FREE 0x40000000
#define MEMBLOCK_PREV_FREE 0x20000000
#define MEMBLOCK_MOVABLE 0x10000000 // the block can be moved, its pointers are registered
#define MEMBLOCK_PREV_OFFSET 0x0FFFFFFF // distance to the block before this one, 0: none
struct sMovedBlock {
	uint8 *from, *to;
	uint32 size;
}; // names ours
extern sMovedBlock gMovedBlocks[]; // 0x660BC0
namespace base {
// 8 bytes before the data; the free ones are a tree sorted by size. Names of the members and of what the tables do not
// have are ours
class cMemoryBlock {
public:
	uint32 size;  // with these 8 bytes
	int32 flags;
	struct tTreeLinks {
		cMemoryBlock *smaller, *notSmaller, **parent;
	};
	cMemoryBlock *smaller, *notSmaller, **parent; // 0x8, only in free blocks
	static cMemoryBlock *MakeHeap(uint8 *memory, uint32 size, cMemoryBlock *&tree); // 0x14F600
	void Validate(void *end); // 0x14F920
	void AddToFreeList(cMemoryBlock *&tree); // 0x14F7B8
	void RemoveFromFreeList();  // 0x14F828
	cMemoryBlock *FindLargest(); // 0x14F758
	cMemoryBlock *FindFree(uint32 size); // 0x14F6D0
	void *AllocateAligned(uint32 size, uint32 alignment, cMemoryBlock *&tree);
	void *Allocate(uint32 size, cMemoryBlock *&tree);
	void Resize(uint32 size, cMemoryBlock *&tree);
	void JoinWithNext();
	void Free(cMemoryBlock *&tree);
	uint32 GetDataSize() { return size - 8; }
	uint8 *GetData() { return (uint8 *)this + 8; }
	cMemoryBlock *GetNext() { return (cMemoryBlock *)((uint8 *)this + size); }
	cMemoryBlock *GetPrev() { return (cMemoryBlock *)((uint8 *)this - (flags & MEMBLOCK_PREV_OFFSET)); }
	uint32 GetSize() { return size; }
};
class cMemoryManager;
struct cMemoryPool {
	uint32 size;
	void **free;
	uint32 total; // blocks of one small size
	void *Allocate(cMemoryManager *manager)
	{
		void **p = free;
		if (p) {
			free = (void **)*p;
			return p;
		}
		return Grow(manager);
	}
	void *Grow(cMemoryManager *manager);
}; // 0x2BB238
}
struct sMemoryBlock {
	uint32 size;
	uint32 flags;
}; // the used part of cMemoryBlock
namespace base {
class cMemoryManager {
public:
	uint32 m_size;  // names of the members ours
	void *(*m_failureHandler)(cMemoryManager *manager, uint32 size); // 0x04
	cMemoryBlock *m_tree; // 0x08, the free blocks
	uint8 *m_start;  // 0x0C, the first block
	uint8 *m_end;  // 0x10, a block of size 0; the pools are behind it and grow downwards
	uint32 m_used;  // 0x14
	int32 m_clear;  // 0x18: new memory is set to 0
	uint8 *m_poolsEnd; // 0x1C
	void **m_freePages; // 0x20
	cMemoryPool *m_pools[64]; // 0x24, for sizes up to 256
	uint32 m_maxPoolSize; // 0x124
	cMemoryPool **m_pages; // 0x128, the pool of each KB
	cMemoryManager(); // 0x14F3A0
	void *Allocate(uint32 size);
	void Free(void *p);
	uint32 GetLargestFreeBlock(); // 0x14F788 (the table calls it CStreaming::_MoveMemory, which is 0x1916A8)
	uint32 GetFreeMemory();  // 0x14FE30 (the table calls it lglIsRenderQueueBound)
	void Init(void *memory, uint32 size, uint32 maxPoolSize); // 0x14F3C8 (the table calls it inflateInit_)
	uint32 GetUsableSize(void *p); // 0x14F598
	typedef void *(*tFailureHandler)(cMemoryManager *manager, uint32 size);
	void SetFailureHandler(
		tFailureHandler handler); // 0x150998 (the table calls it GetTexture), nil: DefaultFailureHandler
	uint8 *GetStart() { return m_start; } // names ours
	uint32 GetSize() { return m_size; }
	void CheckHeap(); // 0x14F928, empty
	int32 GetNumFixedBlocks(); // 0x14FE50
	void *GetFirstFixedBlock(); // 0x14FEA8
	void Dump();   // 0x14FF08
	void *AllocatePages(uint32 size, cMemoryPool *pool); // 0x1501D8
	void *ShrinkHeap(uint32 size); // 0x1502B8
	static void *DefaultFailureHandler(cMemoryManager *manager, uint32 size); // 0x150320
	void *AllocateFromHeap(uint32 size); // 0x150530
	void *AllocateFromHeapAligned(uint32 size, uint32 alignment); // 0x150660
	void *AllocateAligned(uint32 size, uint32 alignment); // 0x1505D8
	void *Realloc(void *p, uint32 size, bool copy); // 0x1507B8
	uint32 MoveBlocks(cMemoryBlock *block, uint32 size); // 0x150AF0
	void DefragmentAll();  // 0x150D30
	uint32 GetBlockSize(void *p); // 0x14F538, name ours
	bool IsInside(void *p) { return (uintptr)((uint8 *)p - m_start) < m_size; } // name ours
	bool IsOutside(void *p) { return m_size < (uintptr)((uint8 *)p - m_start); } // name ours
	bool UpdatePointer(void *p); // 0x150DA8, name ours: adjusts the pointer at p if its block was moved
	void Defragment(uint32 size); // 0x1509B8, name ours: moves blocks until there is room for size
};
}
class cSmallHeap : public base::cMemoryManager {
public: // member names ours
	bool m_created; // 0x12C
	uint8 *m_memory; // 0x130
	static cSmallHeap msInstance;
	cSmallHeap(); // 0x331D48
	void InitialiseOnce()
	{
		if (!m_created)
			Initialise();
	}
	void Initialise(); // 0x331D78, name ours: takes the memory behind the main heap
};
uint32 EnsureSpaceForBigFile(uint32 size); // 0x331E10, name ours
class cMainMemoryManager : public base::cMemoryManager {
public:
	cMainMemoryManager(); // 0x14F2F8, gives the manager the memory between the program and the stack
	static cMainMemoryManager *Instance(); // 0x14F2B8
	static void Init(void *memory, uint32 size); // 0x14F358, name ours
};
void *MainMemoryAllocateAligned(uint32 size, uint32 alignment); // 0x1CC5E8, name ours
void MainMemoryFreeAligned(void *p); // 0x1CC628, name ours
