// sf_finite.cpp: 0x365010, see fdlibm.h
#include "fdlibm.h"

int finitef(float x)
{
	int32 ix;
	GET_FLOAT_WORD(ix, x);
	return (int)((uint32)((ix & 0x7fffffff) - 0x7f800000) >> 31);
}
