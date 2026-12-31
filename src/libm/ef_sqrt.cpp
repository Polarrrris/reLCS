// ef_sqrt.cpp: 0x363E48, see fdlibm.h
#include "fdlibm.h"
static const float one = 1.0f, tiny = 1.0e-30f;

float
__ieee754_sqrtf(float x)
{
	float z;
	int32 sign = (int32)0x80000000;
	uint32 r;
	int32 ix, s, q, m, t, i;

	GET_FLOAT_WORD(ix, x);
	if ((ix & 0x7f800000) == 0x7f800000)
		return x * x + x;
	if (ix <= 0) {
		if ((ix & (~sign)) == 0)
			return x;
		else if (ix < 0)
			return (x - x) / (x - x);
	}
	m = (ix >> 23);
	if (m == 0) {
		for (i = 0; (ix & 0x00800000) == 0; i++)
			ix <<= 1;
		m -= i - 1;
	}
	m -= 127;
	ix = (ix & 0x007fffff) | 0x00800000;
	if (m & 1)
		ix += ix;
	m >>= 1;

	ix += ix;
	q = s = 0;
	r = 0x01000000;
	while (r != 0) {
		t = s + r;
		if (t <= ix) {
			s = t + r;
			ix -= t;
			q += r;
		}
		ix += ix;
		r >>= 1;
	}
	if (ix != 0) {
		z = one - tiny;
		if (z >= one) {
			z = one + tiny;
			if (z > one)
				q += 2;
			else
				q += (q & 1);
		}
	}
	ix = (q >> 1) + 0x3f000000;
	ix += (m << 23);
	SET_FLOAT_WORD(z, ix);
	return z;
}
