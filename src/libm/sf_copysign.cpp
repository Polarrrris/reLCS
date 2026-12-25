// sf_copysign.cpp: 0x3651C8, see fdlibm.h
#include "fdlibm.h"

float copysignf(float x, float y)
{
	uint32 ix, iy;
	GET_FLOAT_WORD(ix, x);
	GET_FLOAT_WORD(iy, y);
	SET_FLOAT_WORD(x, (ix & 0x7fffffff) | (iy & 0x80000000));
	return x;
}
