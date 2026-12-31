// ef_exp.cpp: 0x362CD0, see fdlibm.h
#include "fdlibm.h"
static const float one = 1.0f, halF[2] = { 0.5f, -0.5f }, huge = 1.0e+30f, twom100 = 7.8886090522e-31f,
				   o_threshold = 8.8721679688e+01f, u_threshold = -1.0397208405e+02f,
				   ln2HI[2] = { 6.9313812256e-01f, -6.9313812256e-01f },
				   ln2LO[2] = { 9.0580006145e-06f, -9.0580006145e-06f }, invln2 = 1.4426950216e+00f,
				   P1 = 1.6666667163e-01f, P2 = -2.7777778450e-03f, P3 = 6.6137559770e-05f, P4 = -1.6533901999e-06f,
				   P5 = 4.1381369442e-08f;

float
__ieee754_expf(float x)
{
	float y, hi, lo, c, t;
	int32 k, xsb;
	uint32 hx;

	GET_FLOAT_WORD(hx, x);
	xsb = (hx >> 31) & 1;
	hx &= 0x7fffffff;

	if (hx >= 0x42b17218) {
		if (hx > 0x7f800000)
			return x + x;
		if (hx == 0x7f800000)
			return (xsb == 0) ? x : 0.0;
		if (x > o_threshold)
			return huge * huge;
		if (x < u_threshold)
			return twom100 * twom100;
	}

	if (hx > 0x3eb17218) {
		if (hx < 0x3F851592) {
			hi = x - ln2HI[xsb];
			lo = ln2LO[xsb];
			k = 1 - xsb - xsb;
		} else {
			k = invln2 * x + halF[xsb];
			t = k;
			hi = x - t * ln2HI[0];
			lo = t * ln2LO[0];
		}
		x = hi - lo;
	} else if (hx < 0x31800000) {
		if (huge + x > one)
			return one + x;
	} else
		k = 0;

	t = x * x;
	c = x - t * (P1 + t * (P2 + t * (P3 + t * (P4 + t * P5))));
	if (k == 0)
		return one - ((x * c) / (c - (float)2.0) - x);
	else
		y = one - ((lo - (x * c) / ((float)2.0 - c)) - hi);
	if (k >= -125) {
		uint32 hy;
		GET_FLOAT_WORD(hy, y);
		SET_FLOAT_WORD(y, hy + (k << 23));
		return y;
	} else {
		uint32 hy;
		GET_FLOAT_WORD(hy, y);
		SET_FLOAT_WORD(y, hy + ((k + 100) << 23));
		return y * twom100;
	}
}
