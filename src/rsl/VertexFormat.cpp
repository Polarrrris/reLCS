// cVertexFormat. Names ours, see stages.h
#include "vuprogram.h"

// Where the streams of a batch lie in the buffer of the vector unit. Drawing in parts uses single buffers at the
// beginning of its memory
uint32
cVertexFormat::Create(void *program, int32 format, int32 inParts) // 0x1BA000
{
	uint32 address = (uint32)program;
	uint32 stream;
	if (inParts) {
		uint32 start = address + 1;
		uint32 space = 0x3F5 - address;
		uint32 size = 0;
		uint32 bits = format;
		for (; bits; bits >>= 1)
			size += bits & 1;
		size += 6;
		numVertices = space / size & ~1;
		uint32 next = start;
		uint32 *streams = &commands[4];
		bits = 1;
		for (stream = 0; stream < 6; stream++, bits <<= 1, streams++) {
			*streams = 1;
			if (format & bits) {
				*streams = next;
				next += numVertices;
			}
		}
		uint32 offset = (0x400 - next) >> 1;
		commands[11] = 4;  // 0x2C
		commands[10] = 0;  // 0x28
		unk_34 = next;
		unk_38 = offset;
		commands[0] = next | 0x03000000; // VIF: base
		commands[1] = offset | 0x02000000; // offset
		commands[3] = VIF_UNPACK(2, &vuDataVertexFormat);
		commands[2] = 0;
	} else {
		uint32 offset = (0x400 - address) >> 1;
		uint32 size = 0;
		uint32 bits = format;
		for (; bits; bits >>= 1)
			size += bits & 1;
		size += 3;
		uint32 num = (offset - 2) / size;
		uint32 next = 1;
		uint32 *streams = &commands[4];
		bits = 1;
		for (stream = 0; stream < 6; stream++, bits <<= 1, streams++) {
			*streams = 1;
			if (format & bits) {
				*streams = next;
				next += num;
			}
		}
		commands[11] = next;
		commands[10] = 0xFFFF;
		commands[0] = address | 0x03000000;
		commands[1] = offset | 0x02000000;
		commands[3] = VIF_UNPACK(2, &vuDataVertexFormat);
		numVertices = num & ~1;
		unk_34 = address;
		unk_38 = offset;
		commands[2] = 0;
	}
	return numVertices;
}
