// cVuUpload: loads a program into a vector unit, in blocks of 256 instructions. Names ours, see stages.h
#include "vuprogram.h"

struct sVuUploadTag {
	uint64 dma;
	uint32 vif0, vif1;
	void Set(uint64 d, uint32 a, uint32 b)
	{
		dma = d;
		vif0 = a;
		vif1 = b;
	}
};

// cVuUpload: in blocks of 256 instructions

// num: units of 16 bytes
//! MAYBE: this helper and the next one are ours, whether the original had them is not known
inline uint64
DmaRef(void *address, uint32 num)
{
	return (uint64)(num | 0x30000000) | (uint64)(int32)address << 32;
}
// num: instructions, 0 means 256
inline uint32
VifProgram(uint32 address, uint32 num)
{
	uint32 code = address | 0x4A000000;
	return num << 16 | code;
}

cVuUpload::cVuUpload(void *start, void *end, uint32 address, int32 isEnd)
{
	uint8 *from = (uint8 *)start;
	uint32 length = (uint8 *)end - from;
	uint32 num = length >> 11;
	if (length >> 3 & 0xFF)
		num++;
	size = length >> 4;
	list = new uint64[(num + 1) * 2];
	for (uint32 i = 0; i < num; i++) {
		uint8 *to = (uint8 *)end;
		if (to - from > 0x800u) {
			to = from;
			to += 0x800;
		}
		uint32 bytes = to - from;
		uint32 code = VifProgram(address, bytes >> 3 & 0xFF);
		((sVuUploadTag *)list)[i].Set(DmaRef(from, bytes >> 4), 0, code);
		address += bytes >> 3;
		from = to;
	}
	if (!isEnd) { // ret
		((sVuUploadTag *)list)[num].Set(0x60000000, 0, 0);
	} else {  // end
		((sVuUploadTag *)list)[num].Set(0x70000000, 0, 0);
	}
}

cVuUpload::~cVuUpload()
{
	if (list)
		delete[] list;
}
