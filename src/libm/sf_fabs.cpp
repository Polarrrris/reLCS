// sf_fabs.cpp: 0x3614A0, see fdlibm.h
#include "fdlibm.h"

float fabsf(float x)
{
	uint32 ix;
	GET_FLOAT_WORD(ix, x);
	SET_FLOAT_WORD(x, ix & 0x7fffffff);
	return x;
}
