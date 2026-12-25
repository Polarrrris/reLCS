// sf_isnan.cpp: 0x365038, see fdlibm.h
#include "fdlibm.h"

int isnanf(float x)
{
	int32 ix;
	GET_FLOAT_WORD(ix, x);
	ix &= 0x7fffffff;
	ix = 0x7f800000 - ix;
	return (int)(((uint32)(ix)) >> 31);
}
