// base::cMemoryBlock, base::cMemoryManager (0x14f3a0-0x150f00), base::cMemoryPool (0x2bb238)
#include "types.h"
#include "heap.h"

void HeapDumpPrintf(const char *format, ...); // 3561b8, name ours: formats into a buffer

extern int32 gNumBlocksMoved; // 3d9ca0

namespace base {

// what a block needs for `size` bytes, so that the data of the next one is aligned to 64 bytes
//! MAYBE: this helper and the next one are ours, whether the original had them is not known
inline uint32
MaxSize(uint32 a, uint32 b)
{
	return a >= b ? a : b;
}
inline uint32
RoundSize(uint32 size)
{
	uint32 needed = MaxSize(size, 12);
	uint32 rest = needed + 8;
	rest &= 63;
	if (rest)
		needed = 64 - rest + needed;
	return needed;
}

cMemoryManager::cMemoryManager()
{
	m_tree = nil;
	m_failureHandler = DefaultFailureHandler;
	m_start = nil;
	m_end = nil;
	m_poolsEnd = nil;
	m_freePages = nil;
}

// the pools: sizes up to 16 in steps of 4, up to 64 in steps of 8, up to 256 in steps of 16
void
cMemoryManager::Init(void *memory, uint32 size, uint32 maxPoolSize)
{
	uint8 *start = (uint8 *)cMemoryBlock::MakeHeap((uint8 *)memory, size, m_tree);
	m_start = start;
	m_size = size - (start - (uint8 *)memory);
	m_end = (uint8 *)((cMemoryBlock *)start)->GetNext();
	m_used = 0;
	m_clear = false;
	m_freePages = nil;
	m_maxPoolSize = maxPoolSize;
	m_pages = (cMemoryPool **)ShrinkHeap((maxPoolSize >> 10) * sizeof(cMemoryPool *));
	cMemoryPool *pools = (cMemoryPool *)ShrinkHeap(22 * sizeof(cMemoryPool));
	cMemoryPool **pool = m_pools;
	uint32 i = 4;
	uint32 poolSize = 0;
	do {
		uint32 lastSize = poolSize;
		int32 n;
		if (i <= 16) {
			poolSize = (i + 3) & ~3;
#ifdef LCS_64
			poolSize = (i + 7) & ~7; // a free block holds a pointer
#endif
			n = (poolSize >> 2) - 1;
		} else if (i <= 64) {
			poolSize = (i + 7) & ~7;
			n = (poolSize >> 3) + 1;
		} else {
			poolSize = (i + 15) & ~15;
			n = (poolSize >> 4) + 5;
		}
		cMemoryPool *p = &pools[n];
		i += 4;
		*pool++ = p;
		if (poolSize != lastSize && p) {
			p->total = 0;
			p->size = poolSize;
			p->free = nil;
			p->total = 0;
		}
	} while (i <= 256);
	m_poolsEnd = (uint8 *)ShrinkHeap(((uintptr)m_end + 8) & 0x3FF);
}

uint32
cMemoryManager::GetBlockSize(void *p)
{
	uint32 size;
	if (p < m_end) {
		((cMemoryBlock *)((uint8 *)p - 8))->Validate(m_end);
		size = ((uint32 *)p)[-2];
	} else
		size = m_pages[(uint32)(m_poolsEnd - (uint8 *)p - 1) >> 10]->size;
	return size;
}

uint32
cMemoryManager::GetUsableSize(void *p)
{
	uint32 size;
	if (p < m_end) {
		((cMemoryBlock *)((uint8 *)p - 8))->Validate(m_end);
		size = ((uint32 *)p)[-2] - 8;
	} else
		size = m_pages[(uint32)(m_poolsEnd - (uint8 *)p - 1) >> 10]->size;
	return size;
}

cMemoryBlock *
cMemoryBlock::MakeHeap(uint8 *memory, uint32 size, cMemoryBlock *&tree)
{
	DebugPrintf("MakeHeap at %8x, size %i bytes\n", memory, size);
	uint32 rest = (uintptr)(memory + 8) & 63; // the data of a block is aligned to 64 bytes
	if (rest) {
		uint32 left = size - 64;
		size = left + rest;
		int32 back = rest - 64;
		memory -= back;
	}
	size -= 8;
	tree = (cMemoryBlock *)memory;
	size -= (size + 8) & 63;
	((cMemoryBlock *)memory)->size = size;
	tree->flags = MEMBLOCK_FREE;
	tree->notSmaller = nil;
	tree->smaller = nil;
	tree->parent = &tree;
	cMemoryBlock *end = tree->GetNext();
	end->size = 0;
	end->flags = tree->size | MEMBLOCK_PREV_FREE;
	return tree;
}

// the smallest one that is large enough, or what is found after 15 steps
cMemoryBlock *
cMemoryBlock::FindFree(uint32 size)
{
	uint32 needed = RoundSize(size);
	cMemoryBlock *found = nil;
	cMemoryBlock *block = this;
	uint32 n = 0;
	do {
		if (block->GetDataSize() < needed) {
			if (block->notSmaller == nil)
				return found;
			block = block->notSmaller;
		} else {
			if (block->smaller == nil)
				return block;
			found = block;
			block = block->smaller;
		}
		n++;
	} while (found == nil || n < 15);
	return found;
}

cMemoryBlock *
cMemoryBlock::FindLargest()
{
	cMemoryBlock *block = this;
	while (block->notSmaller)
		block = block->notSmaller;
	return block;
}

uint32
cMemoryManager::GetLargestFreeBlock()
{
	if (m_tree)
		return m_tree->FindLargest()->size - 8;
	return 0;
}

void
cMemoryBlock::AddToFreeList(cMemoryBlock *&tree)
{
	notSmaller = nil;
	smaller = nil;
	if (tree == nil) {
		parent = &tree;
		tree = this;
		return;
	}
	uint32 thisSize = size;
	cMemoryBlock *block = tree;
	while (true) {
		if (thisSize < block->size) {
			if (block->smaller)
				block = block->smaller;
			else {
				block->smaller = this;
				parent = &block->smaller;
				return;
			}
		} else {
			if (block->notSmaller)
				block = block->notSmaller;
			else {
				block->notSmaller = this;
				parent = &block->notSmaller;
				return;
			}
		}
	}
}

void
cMemoryBlock::RemoveFromFreeList()
{
	cMemoryBlock *block = smaller;
	if (block == nil) {
		*parent = notSmaller;
		if (notSmaller)
			notSmaller->parent = parent;
	} else if (notSmaller == nil) {
		*parent = block;
		smaller->parent = parent;
	} else { // the largest of the smaller ones takes the place of this one
		cMemoryBlock *last = block;
		cMemoryBlock *next = block->notSmaller;
		if (next) {
			cMemoryBlock *largest = next;
			while (largest->notSmaller) {
				last = largest;
				largest = largest->notSmaller;
			}
			cMemoryBlock *child = largest->smaller;
			last->notSmaller = child;
			if (child)
				child->parent = &last->notSmaller;
			*(tTreeLinks *)&largest->smaller = *(tTreeLinks *)&smaller;
			notSmaller->parent = &largest->notSmaller;
			smaller->parent = &largest->smaller;
			*parent = largest;
		} else {
			block->notSmaller = notSmaller;
			notSmaller->parent = &block->notSmaller;
			block->parent = parent;
			*parent = block;
		}
	}
}

void
cMemoryBlock::Validate(void *end)
{
}
void
cMemoryManager::CheckHeap()
{
}

void *
cMemoryBlock::AllocateAligned(uint32 size, uint32 alignment, cMemoryBlock *&tree)
{
	uint32 rest = (uintptr)((uint8 *)this + 8) & (alignment - 1);
	if (rest == 0)
		return Allocate(size, tree);
	rest = alignment - rest;
	if (rest >= sizeof(cMemoryBlock)) {
		Resize(rest - 8, tree);
		return GetNext()->Allocate(size, tree);
	} else { // too little for a block of its own: give it to the one before
		Validate(0);
		cMemoryBlock *prev = GetPrev();
		prev->Validate(0);
		prev->Resize(prev->GetDataSize() + rest, tree);
		return prev->GetNext()->Allocate(size, tree);
	}
}

void *
cMemoryBlock::Allocate(uint32 size, cMemoryBlock *&tree)
{
	RemoveFromFreeList();
	flags &= ~(MEMBLOCK_FREE | MEMBLOCK_MOVABLE);
	GetNext()->flags &= ~MEMBLOCK_PREV_FREE;
	if (flags & MEMBLOCK_PREV_OFFSET)
		GetPrev()->flags &= ~MEMBLOCK_NEXT_FREE;
	Resize(size, tree);
	Validate(0);
	return (uint8 *)this + 8;
}

void
cMemoryBlock::Resize(uint32 newSize, cMemoryBlock *&tree)
{
	uint32 needed = MaxSize(newSize, 12);
	uint32 remainder = (needed + 8) & 63;
	if (remainder)
		needed += 64 - remainder;
	if (needed == GetDataSize())
		return;
	if (flags >> 30 & 1)
		JoinWithNext();
	uint32 rest = GetDataSize() - needed; // what is left over
	if (rest < sizeof(cMemoryBlock))
		return;
	if (flags < 0)
		RemoveFromFreeList();
	cMemoryBlock *next = GetNext();
	size -= rest;
	GetNext()->size = rest;
	uint32 restSize = size | MEMBLOCK_FREE;
	uint32 restFlags = restSize | flags & MEMBLOCK_NEXT_FREE;
	GetNext()->flags = flags < 0 ? restFlags | MEMBLOCK_PREV_FREE : restFlags;
	flags |= MEMBLOCK_NEXT_FREE;
	next->flags = next->flags - size | MEMBLOCK_PREV_FREE;
	GetNext()->AddToFreeList(tree);
	if (flags < 0)
		AddToFreeList(tree);
}

void
cMemoryBlock::JoinWithNext()
{
	uint32 oldSize = size;
	cMemoryBlock *next = GetNext();
	size = oldSize + next->size;
	GetNext()->flags += oldSize;
	if (GetNext()->flags >= 0)
		flags &= ~MEMBLOCK_NEXT_FREE;
	if (flags < 0)
		GetNext()->flags |= MEMBLOCK_PREV_FREE;
	else
		GetNext()->flags &= ~MEMBLOCK_PREV_FREE;
	next->RemoveFromFreeList();
}

void
cMemoryBlock::Free(cMemoryBlock *&tree)
{
	Validate(0);
	flags = (flags | MEMBLOCK_FREE) & ~MEMBLOCK_MOVABLE;
	if (flags >> 30 & 1)
		JoinWithNext();
	else
		GetNext()->flags |= MEMBLOCK_PREV_FREE;
	if (flags >> 29 & 1) {
		cMemoryBlock *next = GetNext();
		cMemoryBlock *prev = GetPrev();
		next->flags = next->flags + prev->size | MEMBLOCK_PREV_FREE;
		prev->size += GetSize();
		if (flags >> 30 & 1)
			prev->flags |= MEMBLOCK_NEXT_FREE;
		prev->RemoveFromFreeList();
		prev->AddToFreeList(tree);
		prev->Validate(0);
	} else {
		if (flags & MEMBLOCK_PREV_OFFSET)
			GetPrev()->flags |= MEMBLOCK_NEXT_FREE;
		AddToFreeList(tree);
		Validate(0);
	}
}

uint32
cMemoryManager::GetFreeMemory()
{
	return m_end - m_start - m_used;
}

int32
cMemoryManager::GetNumFixedBlocks()
{
	int32 n = 0;
	if (m_start == nil)
		return -1;
	for (cMemoryBlock *block = (cMemoryBlock *)m_start; block != (cMemoryBlock *)m_end; block = block->GetNext())
		if (block->flags >= 0 && (block->flags >> 28 & 1) == 0)
			n++;
	return n;
}

void *
cMemoryManager::GetFirstFixedBlock()
{
	if (m_start == nil)
		return nil;
	for (cMemoryBlock *block = (cMemoryBlock *)m_start; block != (cMemoryBlock *)m_end; block = block->GetNext())
		if (block->flags >= 0 && (block->flags >> 28 & 1) == 0)
			return block;
	return nil;
}

// The map of the heap has one letter for each KB: . free, a/c/m/t animation, collision, model, texture (the third
// letter of the identifier at the start of the data), * other; capital letters and # for blocks that cannot be moved.
// The map is not printed.
void
cMemoryManager::Dump()
{
	char map[4096];
	if (m_start == nil)
		return;
	CheckHeap();
	uint32 free = 0;
	uint32 used = 0;
	char *p = map;
	for (cMemoryBlock *block = (cMemoryBlock *)m_start; block != (cMemoryBlock *)m_end; block = block->GetNext()) {
		bool isFree = block->flags < 0;
		if (isFree)
			free += block->GetDataSize();
		else
			used += block->GetDataSize();
		char c = '.';
		if (block->flags >= 0) {
			switch (((char *)block)[10]) {
			case 'n': c = block->flags >> 28 & 1 ? 'a' : 'A'; break;
			case 'o': c = block->flags >> 28 & 1 ? 'c' : 'C'; break;
			case 'm': c = block->flags >> 28 & 1 ? 'm' : 'M'; break;
			case 't': c = block->flags >> 28 & 1 ? 't' : 'T'; break;
			default: c = block->flags >> 28 & 1 ? '*' : '#'; break;
			}
		}
		for (uint32 i = 0; i <= (block->size + 1015) >> 10; i++) {
			char *out = p++;
			if (i)
				*out = c;
			else
				*out = '|';
			if (p >= &map[4095]) {
				*p = '\0';
				p = map;
			}
		}
	}
	p[1] = '\0';
	p[0] = '\n';

	int32 poolSize = m_poolsEnd - m_end;
	HeapDumpPrintf("//////////////////////////////////////////////////////////////////////////");
	HeapDumpPrintf("HEAP DUMP\n");
	HeapDumpPrintf("//////////////////////////////////////////////////////////////////////////");
	HeapDumpPrintf("Heap size:    %8i", m_size);
	HeapDumpPrintf("Heap in use:  %8i", used);
	HeapDumpPrintf("Heap free:    %8i", free);
	HeapDumpPrintf("Wastage:      %8i", m_size - poolSize - used - free);
	int32 poolFree = 0;
	uint32 lastSize = 0;
	for (uint32 i = 0; i < 64; i++) {
		cMemoryPool *pool = m_pools[i];
		if (pool->size != lastSize) {
			int32 n = 0;
			lastSize = pool->size;
			for (void **q = pool->free; q; q = (void **)*q)
				n += lastSize;
			poolFree += n;
			if (pool->total)
				HeapDumpPrintf("Pool %8i: %8i allocated, %8i free", pool->size, pool->total, n);
		}
	}
	HeapDumpPrintf("Pool size:  %8i", poolSize);
	HeapDumpPrintf("Pool free:  %8i", poolFree);
}

void *
cMemoryManager::AllocatePages(uint32 size, cMemoryPool *pool)
{
	uint32 n = (size + 1023) >> 10;
	void **page;
	if (n == 1 && m_freePages) {
		page = m_freePages;
		m_freePages = (void **)*page;
	} else {
		uint8 *heapEnd = m_end + 8;
		if (m_poolsEnd - heapEnd >= m_maxPoolSize)
			return nil;
		page = (void **)ShrinkHeap(n << 10);
		if (page == nil)
			return nil;
	}
	uint8 *start = (uint8 *)page + 1;
	uint32 first = (uint32)(m_poolsEnd - start) >> 10;
	while (n--)
		m_pages[first--] = pool;
	return page;
}

// takes memory from the end of the heap
void *
cMemoryManager::ShrinkHeap(uint32 size)
{
	cMemoryBlock *last = ((cMemoryBlock *)m_end)->GetPrev();
	if (last->size < size + sizeof(cMemoryBlock))
		return nil;
	last->size -= size;
	m_end = (uint8 *)last->GetNext();
	((cMemoryBlock *)m_end)->size = 0;
	((cMemoryBlock *)m_end)->flags = last->size | MEMBLOCK_PREV_FREE;
	return m_end + 8;
}

void *
cMemoryManager::DefaultFailureHandler(cMemoryManager *manager, uint32 size)
{
	manager->Dump();
	DebugPrintf("*** OUT OF MEMORY! Requested %i, available %i, largest free %i ***\n", size, manager->GetFreeMemory(),
		manager->GetLargestFreeBlock());
	DebugPrintf("%i bytes in pools\n", manager->m_poolsEnd - manager->m_end);
	uint32 lastSize = 0;
	for (uint32 i = 0; i < 64; i++) {
		cMemoryPool *pool = manager->m_pools[i];
		if (pool->size != lastSize) {
			lastSize = pool->size;
			int32 n = 0;
			for (void **q = pool->free; q; q = (void **)*q)
				n += lastSize;
			DebugPrintf("size %i : %i bytes free\n", lastSize, n);
		}
	}
	DebugPrintf("*** OUT OF MEMORY! Requested %i, available %i, largest free %i ***\n", size, manager->GetFreeMemory(),
		manager->GetLargestFreeBlock());
	DebugPrintf("*** HEAP ADDR %p SIZE %i\n", manager->m_start, manager->m_size);
	BREAKPOINT();
	return nil;
}

void *
cMemoryManager::Allocate(uint32 size)
{
	if (size == 0)
		return nil;
	void *p;
	if (size <= 256) {
		cMemoryPool *pool = m_pools[((size + 3) >> 2) - 1];
		p = pool->Allocate(this);
		if (m_clear)
			memset(p, 0, pool->size);
	} else
		p = AllocateFromHeap(size);
	return p;
}

void *
cMemoryManager::AllocateFromHeap(uint32 size)
{
	if (m_tree) {
		cMemoryBlock *block = m_tree->FindFree(size);
		if (block) {
			void *p = block->Allocate(size, m_tree);
			if (m_clear)
				memset(p, 0, block->GetDataSize());
			m_used += block->size;
			return p;
		}
	}
	return m_failureHandler(this, size);
}

void *
cMemoryManager::AllocateAligned(uint32 size, uint32 alignment)
{
	uint32 aligned = (size + alignment - 1) & -alignment;
	void *p;
	if (aligned <= 256)
		p = m_pools[((aligned + 3) >> 2) - 1]->Allocate(this);
	else
		p = AllocateFromHeapAligned(size, alignment);
	return p;
}

void *
cMemoryManager::AllocateFromHeapAligned(uint32 size, uint32 alignment)
{
	if (m_tree) {
		cMemoryBlock *block = m_tree->FindFree(size + alignment - 1);
		if (block) {
			cMemoryBlock *prev = block->GetPrev(); // may get larger
			if (prev->flags >= 0)
				m_used -= prev->GetSize();
			void *p = block->AllocateAligned(size, alignment, m_tree);
			if (prev->flags >= 0)
				m_used += prev->size;
			m_used += ((cMemoryBlock *)((uint8 *)p - 8))->GetSize();
			return p;
		}
	}
	return m_failureHandler(this, size);
}

void
cMemoryManager::Free(void *p)
{
	if (p == nil)
		return;
	if (p >= m_end) {
		cMemoryPool *pool = m_pages[(uint32)(m_poolsEnd - (uint8 *)p - 1) >> 10];
		*(void **)p = pool->free;
		pool->free = (void **)p;
	} else {
		m_used -= ((uint32 *)p)[-2];
		((cMemoryBlock *)((uint8 *)p - 8))->Free(m_tree);
	}
}

void *
cMemoryManager::Realloc(void *p, uint32 size, bool copy)
{
	if (p == nil)
		return Allocate(size);
	if (size == 0) {
		Free(p);
		return nil;
	}
	uint32 oldSize = GetUsableSize(p);
	if (p < m_end) {
		cMemoryBlock *block = (cMemoryBlock *)((uint8 *)p - 8);
		if (block->GetDataSize() < size) {
			if (block->flags >> 30 & 1) {
				m_used -= block->size;
				block->JoinWithNext();
				m_used += block->GetSize();
			}
		}
		if (block->GetDataSize() >= size) {
			m_used -= block->GetSize();
			block->Resize(size, m_tree);
			if (m_clear)
				memset(block->GetData() + size, 0, block->GetDataSize() - size);
			block->Validate(0);
			block->GetNext()->Validate(0);
			if ((int32)(block->GetDataSize() - oldSize) > 0) {
				if (m_clear)
					memset(block->GetData() + oldSize, 0, block->GetDataSize() - oldSize);
			}
			m_used += block->size;
			return p;
		}
	}
	if (copy) {
		void *q = Allocate(size);
		memcpy(q, p, oldSize < size ? oldSize : size);
		Free(p);
		return q;
	}
	return p;
}

void
cMemoryManager::SetFailureHandler(tFailureHandler handler)
{
	if (handler)
		m_failureHandler = handler;
	else
		m_failureHandler = DefaultFailureHandler;
}

// Looks for the free block with the least movable memory behind it that has to be moved to get `size` free bytes in one
// piece
void
cMemoryManager::Defragment(uint32 size)
{
	gNumBlocksMoved = 0;
	uint32 least = 0xFFFFFFFF;
	uint32 largest = 0;
	cMemoryBlock *best = nil;
	cMemoryBlock *block = (cMemoryBlock *)m_start;
	while (block != (cMemoryBlock *)m_end) {
		if (block->flags < 0) {
			uint32 free = 0;
			uint32 toMove = 0;
			cMemoryBlock *b = block;
			while ((int32)free < (int32)size && b != (cMemoryBlock *)m_end) {
				if (b->flags < 0)
					free += b->GetDataSize();
				else if ((b->flags >> 28 & 1) == 0)
					break;
				else
					toMove += b->GetDataSize();
				b = b->GetNext();
			}
			if ((int32)free < (int32)size) {
				if (largest < free)
					largest = free;
				block = b;
				continue;
			}
			if (toMove < least) {
				least = toMove;
				best = block;
			}
		}
		block = block->GetNext();
	}
	if (best && (int32)MoveBlocks(best, size) >= (int32)size)
		DebugPrintf("HEAP DEFRAG: MOVING %i BYTES TO ALLOCATE %i BYTES\n", least, size);
	else
		DebugPrintf("FAILED ON HEAP DEFRAG TRYING TO MAKE SPACE FOR %i BYTES (BEST WAS %i)\n", size, largest);
}

#ifndef LCS_PC
// CopyDown needs the PS2 library's forward copy, not the compiler builtin: the blocks can overlap.
extern "C" void *memcpy(void *dst, const void *src, size_t n);
#endif

#define MAX_MOVED_BLOCKS 256
// moves what is behind the free block into it, until the free block behind that has the wanted size. Returns its size
uint32
cMemoryManager::MoveBlocks(cMemoryBlock *block, uint32 size)
{
	while (block < (cMemoryBlock *)m_end && block->flags < 0) {
		uint32 free = block->GetDataSize();
		if (free >= size)
			return free;
		while (block->flags >> 30 & 1)
			block->JoinWithNext();
		cMemoryBlock *next = block->GetNext();
		if ((next->flags >> 28 & 1) == 0)
			return free;
		if (gNumBlocksMoved >= MAX_MOVED_BLOCKS)
			return free;
		sMovedBlock moved;
		moved.to = block->GetData();
		moved.from = next->GetData();
		moved.size = next->GetDataSize();
		gMovedBlocks[gNumBlocksMoved++] = moved;
		block->RemoveFromFreeList();
		block->flags &= ~(MEMBLOCK_FREE | MEMBLOCK_MOVABLE);
		next->flags &= ~MEMBLOCK_PREV_FREE;
		if (block->flags & MEMBLOCK_PREV_OFFSET)
			block->GetPrev()->flags &= ~MEMBLOCK_NEXT_FREE;
		uint32 oldSize = block->size;
		block->size += next->size;
		block->GetNext()->flags += oldSize;
		if (block->GetNext()->flags < 0)
			block->flags |= MEMBLOCK_NEXT_FREE;
		block->GetNext()->flags &= ~MEMBLOCK_PREV_FREE;
		CopyDown(moved.to, moved.from, moved.size);
		block->flags |= MEMBLOCK_MOVABLE;
		block->Resize(moved.size, m_tree);
		CheckHeap();
		block = block->GetNext();
	}
	return 0;
}

void
cMemoryManager::DefragmentAll()
{
	gNumBlocksMoved = 0;
	for (cMemoryBlock *block = (cMemoryBlock *)m_start; block != (cMemoryBlock *)m_end; block = block->GetNext())
		if (block->flags < 0)
			MoveBlocks(block, 0x7FFFFFFF);
}

bool
cMemoryManager::UpdatePointer(void *pointer)
{
	uint8 *p = *(uint8 **)pointer;
	if (p < m_start || p > m_end)
		return false;
	for (sMovedBlock *moved = gMovedBlocks; moved != &gMovedBlocks[gNumBlocksMoved]; moved++) {
		uintptr offset = p - moved->from;
		if (offset <= moved->size) {
			*(uint8 **)pointer = moved->to + offset;
			return true;
		}
	}
	return false;
}

// 1 or 2 KB more; the first element is returned
void *
cMemoryPool::Grow(cMemoryManager *manager)
{
	uint32 bytes = 1024;
	if (size > 64 && size != 128 && size != 256)
		bytes = 2048;
	uint8 *page = (uint8 *)manager->AllocatePages(bytes, this);
	if (page == nil)
		return manager->AllocateFromHeap(size);
	uint8 *end = page + bytes;
	total += bytes;
	free = (void **)(page + size);
	uint8 *p = page + size;
	while (p <= end - size * 2) {
		uint8 *next = p + size;
		*(void **)p = next;
		p = next;
	}
	*(void **)p = nil;
	return page;
}

}

// The memory of the game: everything between the end of the program and the stack
extern uint8 gProgramEnd[]; // 0x673168, a symbol of the linker script (name ours)
extern uint8 gStackEnd[]; // 0x1FE0000, the same
static bool gMainMemoryInitialised = false; // 0x3D03EC, name ours

cMainMemoryManager *
cMainMemoryManager::Instance()
{
	static cMainMemoryManager instance; // 0x406D50
	return &instance;
}

cMainMemoryManager::cMainMemoryManager()
{
	if (!gMainMemoryInitialised) {
		uint32 size = gStackEnd - gProgramEnd - 0x4E2000;
		gMainMemoryInitialised = true;
		Init(gProgramEnd, size);
	}
}

void
cMainMemoryManager::Init(void *memory, uint32 size)
{
	Instance()->base::cMemoryManager::Init(memory, size, 0x64000);
}

void *
operator new(size_t size)
{
	return cMainMemoryManager::Instance()->Allocate(size);
}
void *
operator new[](size_t size)
{
	return cMainMemoryManager::Instance()->Allocate(size);
}
void
operator delete(void *p)
{
	cMainMemoryManager::Instance()->Free(p);
}
void
operator delete[](void *p)
{
	cMainMemoryManager::Instance()->Free(p);
}

// The rest in this file have names of ours
void *
MainMemoryAllocate(uint32 size)
{
	return cMainMemoryManager::Instance()->Allocate(size);
} // 0x150EF8
void *
MainMemoryAllocateAligned2(uint32 alignment, uint32 size)
{
	return cMainMemoryManager::Instance()->AllocateAligned(size, alignment);
} // 0x150F30, as memalign

void *
MainMemoryAllocateCleared(uint32 num, uint32 size) // 0x150F70, as calloc
{
	uint32 bytes = num * size;
	void *p = MainMemoryAllocate(bytes);
	if (p)
		memset(p, 0, bytes);
	return p;
}

void *
ZlibAllocate(void *opaque, uint32 num, uint32 size)
{
	return MainMemoryAllocateCleared(num, size);
} // 0x150FC8
void
MainMemoryFree2(void *p)
{
	cMainMemoryManager::Instance()->Free(p);
} // 0x150FE8

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int32 gNumBlocksMoved; // 0x3D9CA0
CMemoryHeap gMainHeap; // 0x418110
sMovedBlock gMovedBlocks[256]; // 0x660BC0
