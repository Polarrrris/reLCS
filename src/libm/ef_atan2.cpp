// ef_atan2.cpp: 0x3629E8, see fdlibm.h
#include "fdlibm.h"
static const float tiny = 1.0e-30f, zero = 0.0f, pi_o_4 = 7.8539818525e-01f, pi_o_2 = 1.5707963705e+00f,
				   pi = 3.1415925026e+00f, pi_lo = 1.5099578832e-07f;

float
__ieee754_atan2f(float y, float x)
{
	float z;
	int32 k, m, hx, hy, ix, iy;

	GET_FLOAT_WORD(hx, x);
	ix = hx & 0x7fffffff;
	GET_FLOAT_WORD(hy, y);
	iy = hy & 0x7fffffff;
	if ((ix > 0x7f800000) || (iy > 0x7f800000))
		return x + y;
	if (hx == 0x3f800000)
		return atanf(y);
	m = ((hy >> 31) & 1) | ((hx >> 30) & 2);

	if (iy == 0) {
		switch (m) {
		case 0:
		case 1: return y;
		case 2: return pi + tiny;
		case 3: return -pi - tiny;
		}
	}
	if (ix == 0)
		return (hy < 0) ? -pi_o_2 - tiny : pi_o_2 + tiny;

	if (ix == 0x7f800000) {
		if (iy == 0x7f800000) {
			switch (m) {
			case 0: return pi_o_4 + tiny;
			case 1: return -pi_o_4 - tiny;
			case 2: return (float)3.0 * pi_o_4 + tiny;
			case 3: return (float)-3.0 * pi_o_4 - tiny;
			}
		} else {
			switch (m) {
			case 0: return zero;
			case 1: return -zero;
			case 2: return pi + tiny;
			case 3: return -pi - tiny;
			}
		}
	}
	if (iy == 0x7f800000)
		return (hy < 0) ? -pi_o_2 - tiny : pi_o_2 + tiny;

	k = (iy - ix) >> 23;
	if (k > 60)
		z = pi_o_2 + (float)0.5 * pi_lo;
	else if (hx < 0 && k < -60)
		z = 0.0;
	else
		z = atanf(fabsf(y / x));
	switch (m) {
	case 0: return z;
	case 1: {
		uint32 zh;
		GET_FLOAT_WORD(zh, z);
		SET_FLOAT_WORD(z, zh ^ 0x80000000);
	}
		return z;
	case 2: return pi - (z - pi_lo);
	default: return (z - pi_lo) - pi;
	}
}
