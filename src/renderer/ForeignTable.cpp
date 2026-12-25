// The special characters of the fonts (0x2bb160-0x2bb238)
#include "types.h"

// The Latin-1 letter of each character from 0x80 on, for the first font and for the others. 0: none. Names ours
uint16 gForeignTable[64] = {	// 398470
	192, 0, 193, 0, 194, 0, 0, 0, 195, 0, 0, 196, 197, 0, 0, 0,
	0, 198, 199, 200, 201, 0, 0, 0, 202, 203, 0, 204, 205, 0, 0, 206,
	0, 207, 208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 0, 0, 218, 0,
	219, 0, 0, 0, 220, 0, 0, 0, 0, 0, 219, 221, 0, 0, 0, 222,
};
uint16 gForeignTableFont1[128] = {	// 3984f0
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 64, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 177, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 210, 0, 0, 0, 0, 0, 0, 0,
	193, 208, 192, 184, 198, 182, 199, 187, 205, 178, 181, 197, 204, 183, 196, 194,
	195, 203, 206, 180, 190, 188, 179, 202, 185, 186, 189, 191, 207, 200, 209, 201,
	226, 241, 225, 217, 231, 215, 232, 220, 238, 211, 214, 230, 237, 216, 229, 227,
	228, 236, 239, 213, 223, 221, 212, 235, 218, 219, 222, 224, 240, 233, 242, 234,
};

uint16 SearchForeignTable(uint16 c, uint16 *table, int32 count)
{
	if(c < 0xC0)
		return 0;
	for(int32 i = 0; i < count; i++)
		if(c == table[i])
			return i;
	return 0;
}

// The name is the wrong way round: from Latin-1 to the number in the font
uint16 GameToAsciiCode(uint16 c, uint8 font)
{
	if(c < 0x80)
		return c;
	if(font != 0)
		return SearchForeignTable(c, gForeignTableFont1, 128) + 0x80;
	if(c < 0xC0)
		return c + 0x40;
	uint16 i = SearchForeignTable(c, gForeignTable, 64);
	if(i != 0)
		i += 0x80;
	return i;
}
