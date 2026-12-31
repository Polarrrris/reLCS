// sf_tan.cpp: 0x361698, see fdlibm.h
#include "fdlibm.h"

float
tanf(float x)
{
	float y[2], z = 0.0f;
	int32 n, ix;
	GET_FLOAT_WORD(ix, x);
	ix &= 0x7fffffff;
	if (ix <= 0x3f490fda)
		return __kernel_tanf(x, z, 1);
	else if (ix >= 0x7f800000)
		return x - x;
	else {
		n = __ieee754_rem_pio2f(x, y);
		return __kernel_tanf(y[0], y[1], 1 - ((n & 1) << 1));
	}
}
