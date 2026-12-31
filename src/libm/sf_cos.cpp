// sf_cos.cpp: 0x3613B8, see fdlibm.h
#include "fdlibm.h"

float
cosf(float x)
{
	float y[2], z = 0.0f;
	int32 n, ix;
	GET_FLOAT_WORD(ix, x);
	ix &= 0x7fffffff;
	if (ix <= 0x3f490fd8)
		return __kernel_cosf(x, z);
	else if (ix >= 0x7f800000)
		return x - x;
	else {
		n = __ieee754_rem_pio2f(x, y);
		switch (n & 3) {
		case 0: return __kernel_cosf(y[0], y[1]);
		case 1: return -__kernel_sinf(y[0], y[1], 1);
		case 2: return -__kernel_cosf(y[0], y[1]);
		default: return __kernel_sinf(y[0], y[1], 1);
		}
	}
}
