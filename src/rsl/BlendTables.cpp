// Two tables of 256 bytes that nobody reads (0x332FF8), called with the start of the display library. The indices look
// like pairs of blend functions (source << 4 | destination, 4 = source alpha, 5 = inverse ...). Names ours
#include "types.h"

uint8 gBlendTableA[256]; // 0x670A98
uint8 gBlendTableB[256]; // 0x670B98

void
InitCharTables()
{
	for (uint32 i = 0; i < 256; i++) {
		gBlendTableA[i] = 0;
		gBlendTableB[i] = 0;
	}
	gBlendTableA[0x45] = 1;
	gBlendTableA[0x55] = 1;
	gBlendTableA[0x56] = 1;
	gBlendTableA[0x66] = 1;
	gBlendTableA[0x47] = 1;
	gBlendTableA[0x67] = 1;
	gBlendTableA[0x77] = 1;
	gBlendTableA[0x78] = 1;
	gBlendTableA[0x88] = 1;
	gBlendTableB[0x44] = 1;
	gBlendTableB[0x45] = 1;
	gBlendTableB[0x55] = 1;
	gBlendTableB[0x56] = 1;
	gBlendTableB[0x66] = 1;
	gBlendTableB[0x67] = 1;
	gBlendTableB[0x77] = 1;
	gBlendTableB[0x87] = 1;
	gBlendTableB[0x68] = 1;
	gBlendTableB[0x78] = 1;
	gBlendTableB[0x88] = 1;
}
