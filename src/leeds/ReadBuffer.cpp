// Film player: ring buffer between the file and the demultiplexer (0x23e650-0x23e758). Names ours
#include "movie.h"

void
ReadBufferCreate(sReadBuffer *b)
{
	b->m_put = b->m_count = 0;
	b->m_size = READ_BUFFER_SIZE;
}

void
ReadBufferDelete(sReadBuffer *b)
{
}

int32
ReadBufferBeginPut(sReadBuffer *b, uint8 **data)
{
	int32 size = b->m_size - b->m_count;
	if (size)
		*data = b->m_data + b->m_put;
	return size;
}

int32
ReadBufferEndPut(sReadBuffer *b, int32 size)
{
	size = Min(size, b->m_size - b->m_count);
	b->m_put = (b->m_put + size) % b->m_size;
	b->m_count += size;
	return size;
}

int32
ReadBufferBeginGet(sReadBuffer *b, uint8 **data)
{
	if (b->m_count)
		*data = b->m_data + (b->m_put - b->m_count + b->m_size) % b->m_size;
	return b->m_count;
}

int32
ReadBufferEndGet(sReadBuffer *b, int32 size)
{
	int32 used = b->m_count;
	used = MIN(used, size);
	b->m_count -= used;
	return used;
}
