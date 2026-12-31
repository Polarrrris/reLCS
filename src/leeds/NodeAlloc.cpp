// The allocator for small pieces of the STL (0x100810-0x100AB0): __default_alloc_template of the SGI library, pieces of
// 16 to 256 bytes
#include "stl.h"

class cNodeAlloc {
public: // name ours
	union Piece {
		Piece *next;
	};
	enum { ALIGN = 16, MAX_BYTES = 256, NUM_LISTS = 16, NUM_PIECES = 20 };
	static char *ms_start; // 0x3CEF6C
	static char *ms_end; // 0x3CEF70
	static uint32 ms_heapSize; // 0x3CEF74
	static Piece *ms_freeLists[NUM_LISTS]; // 0x387900
	static uint32 RoundUp(uint32 size) { return (size + ALIGN - 1) & ~(ALIGN - 1); }
	static uint32 ListIndex(uint32 size) { return (size - 1) / ALIGN; }
	static char *GetChunk(uint32 size, int32 &num);
	static void *Refill(uint32 size);
	static void *Allocate(uint32 size);
	static void Deallocate(void *p, uint32 size);
};
char *cNodeAlloc::ms_start = nil;
char *cNodeAlloc::ms_end = nil;
uint32 cNodeAlloc::ms_heapSize = 0;

char *
cNodeAlloc::GetChunk(uint32 size, int32 &num)
{
	uint32 total = size * num;
	uint32 left = ms_end - ms_start;
	char *result;
	if (left >= total) {
		result = ms_start;
		ms_start += total;
		return result;
	}
	if (left >= size) {
		num = left / size;
		total = size * num;
		result = ms_start;
		ms_start += total;
		return result;
	}
	uint32 wanted = 2 * total + RoundUp(ms_heapSize >> 4);
	if (left > 0) { // the rest goes into the list of its size
		Piece **list = ms_freeLists + ListIndex(left);
		((Piece *)ms_start)->next = *list;
		*list = (Piece *)ms_start;
	}
	ms_start = (char *)::operator new(wanted);
	if (ms_start == nil) {
		for (uint32 i = size; i <= MAX_BYTES; i += ALIGN) {
			Piece **list = ms_freeLists + ListIndex(i);
			Piece *p = *list;
			if (p) {
				*list = p->next;
				ms_start = (char *)p;
				ms_end = ms_start + i;
				return GetChunk(size, num);
			}
		}
		ms_end = nil;
		ms_start = (char *)::operator new(wanted);
	}
	ms_heapSize += wanted;
	ms_end = ms_start + wanted;
	return GetChunk(size, num);
}

void *
cNodeAlloc::Refill(uint32 size)
{
	size = RoundUp(size);
	int32 num = NUM_PIECES;
	char *chunk = GetChunk(size, num);
	if (num == 1)
		return chunk;
	Piece **list = ms_freeLists + ListIndex(size);
	Piece *next;
	*list = next = (Piece *)(chunk + size);
	for (int32 i = 1;; i++) {
		Piece *current = next;
		next = (Piece *)((char *)next + size);
		if (num - 1 == i) {
			current->next = nil;
			break;
		}
		current->next = next;
	}
	return chunk;
}

struct cNodeAllocLock {
	cNodeAllocLock() {}
	~cNodeAllocLock() {}
}; // empty: no threads here

void *
cNodeAlloc::Allocate(uint32 size)
{
	cNodeAllocLock lock;
	Piece **list = ms_freeLists + ListIndex(size);
	void *result = *list;
	if (result != nil)
		*list = ((Piece *)result)->next;
	else
		result = Refill(size);
	return result;
}

void
cNodeAlloc::Deallocate(void *p, uint32 size)
{
	cNodeAllocLock lock;
	Piece *volatile *list = ms_freeLists + ListIndex(size);
	((Piece *)p)->next = *list;
	*list = (Piece *)p;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
cNodeAlloc::Piece *cNodeAlloc::ms_freeLists[16]; // 0x387900
