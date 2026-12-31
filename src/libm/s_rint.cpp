// s_rint.cpp: 0x364E08, see fdlibm.h
#include "fdlibm.h"
static const double TWO52[2] = { 4.50359962737049600000e+15, -4.50359962737049600000e+15 }; // 0x3CCBB8

double
rint(double x)
{
	int32 i0, j0, sx;
	uint32 i, i1;
	double t;
	volatile double w;
	DoubleShape u;
	u.value = x;
	i0 = u.parts.msw;
	i1 = u.parts.lsw;
	sx = (i0 >> 31) & 1;
	j0 = ((i0 >> 20) & 0x7ff) - 0x3ff;
	if (j0 < 20) {
		if (j0 < 0) {
			if (((i0 & 0x7fffffff) | i1) == 0)
				return x;
			i1 |= (i0 & 0x0fffff);
			i0 &= 0xfffe0000;
			i0 |= ((i1 | -i1) >> 12) & 0x80000;
			u.value = x;
			u.parts.msw = i0;
			x = u.value;
			w = TWO52[sx] + x;
			t = w - TWO52[sx];
			u.value = t;
			i0 = u.parts.msw;
			u.parts.msw = (i0 & 0x7fffffff) | (sx << 31);
			return u.value;
		} else {
			i = (0x000fffff) >> j0;
			if (((i0 & i) | i1) == 0)
				return x;
			i >>= 1;
			if (((i0 & i) | i1) != 0) {
				if (j0 == 19)
					i1 = 0x40000000;
				else
					i0 = (i0 & (~i)) | ((0x20000) >> j0);
			}
		}
	} else if (j0 > 51) {
		if (j0 == 0x400)
			return x + x;
		else
			return x;
	} else {
		i = ((uint32)(0xffffffff)) >> (j0 - 20);
		if ((i1 & i) == 0)
			return x;
		i >>= 1;
		if ((i1 & i) != 0)
			i1 = (i1 & (~i)) | ((0x40000000) >> (j0 - 20));
	}
	u.parts.msw = i0;
	u.parts.lsw = i1;
	x = u.value;
	w = TWO52[sx] + x;
	return w - TWO52[sx];
}
