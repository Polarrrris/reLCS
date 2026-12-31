// base::cMemoryPool
#include "types.h"
#include "heap.h"

namespace base {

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
