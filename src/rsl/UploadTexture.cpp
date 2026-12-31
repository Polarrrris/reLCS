#include "types.h"

#define DIRECT6 0x51000006 // VIF: 6 quadwords for the GS
#define DIRECT 0x51000000
#define FLUSHE 0x10000000
#define DMA_CNT 0x10000000
#define DMA_REF 0x30000000

struct sDmaTag {
	uint64 tag;
	uint32 vif0, vif1;
	void SetCount(uint32 count, uint32 v0, uint32 v1)
	{
		tag = count | DMA_CNT;
		vif0 = v0;
		vif1 = v1;
	}
	void Set(uint32 count, const void *addr, uint32 v0, uint32 v1)
	{
		tag = (count | DMA_REF) | (uint64)(uint32)addr << 32;
		vif0 = v0;
		vif1 = v1;
	}
};

//! MAYBE: this helper and the next three are ours, whether the original had them is not known
inline uint64
PackUploadTag(uint32 num, uint32 end)
{
	return (uint64)num | (uint64)1 << 60 | (uint64)end << 15;
}
inline uint64
PackImageTag(uint32 num)
{
	return (uint64)num | (uint64)2 << 58;
}
inline uint64
PackTransferBuffer(uint32 format, uint32 width, uint32 address)
{
	return (uint64)format << 56 | (uint64)width << 48 | (uint64)address << 32 | (uint64)format << 24;
}
inline uint64
PackTransferSize(uint32 width, uint32 height)
{
	return (uint64)height << 32 | (uint64)width;
}

// Writes the registers and the reference to the data into a list of 128 bytes
void
UploadTexture(
	uint8 *list, uint32 format, uint32 logWidth, uint32 logHeight, uint32 size, const void *data, uint32 address)
{
	uint32 logBufferWidth = logWidth - 6;
	if (logWidth <= 5)
		logBufferWidth = 0;
	uint32 width = 1 << logWidth;
	uint32 bufferWidth = 1 << logBufferWidth;
	uint32 height = 1 << logHeight;
	uint32 numQuads = size >> 4;
	uint64 *p = (uint64 *)list;
	uint32 refTag = numQuads | DMA_REF;
	uint64 buffer = PackTransferBuffer(format, bufferWidth, address >> 6);
	uint64 transferSize = PackTransferSize(width, height);
	p[14] = (uint64)refTag | (uint64)(uint32)data << 32;
	((sDmaTag *)p)->SetCount(6, FLUSHE, DIRECT6);
	p[2] = PackUploadTag(4, 0);
	p[3] = 0xE;
	p[5] = 0x50;
	p[4] = buffer;
	p[7] = 0x51;
	p[6] = 0;
	p[9] = 0x52;
	p[8] = transferSize;
	p[11] = 0x53;
	p[10] = 0;
	p[12] = PackImageTag(numQuads);
	p[13] = 0;
	p += 14;
	((uint32 *)p)[2] = 0;
	((uint32 *)p)[3] = numQuads | DIRECT;
}
