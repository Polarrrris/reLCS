// ef_asin.cpp: 0x362648, see fdlibm.h
#include "fdlibm.h"
static const float one = 1.0f, huge = 1.000e+30f, pio2_hi = 1.57079625129699707031f,
				   pio2_lo = 7.54978941586159635335e-08f, pio4_hi = 0.785398185253143310546875f,
				   pS0 = 1.6666667163e-01f, pS1 = -3.2556581497e-01f, pS2 = 2.0121252537e-01f, pS3 = -4.0055535734e-02f,
				   pS4 = 7.9153501429e-04f, pS5 = 3.4793309169e-05f, qS1 = -2.4033949375e+00f, qS2 = 2.0209457874e+00f,
				   qS3 = -6.8828397989e-01f, qS4 = 7.7038154006e-02f;

float
__ieee754_asinf(float x)
{
	float t, w, p, q, c, r, s;
	int32 hx, ix;
	GET_FLOAT_WORD(hx, x);
	ix = hx & 0x7fffffff;
	if (ix == 0x3f800000) {
		return x * pio2_hi + x * pio2_lo;
	} else if (ix > 0x3f800000) {
		return (x - x) / (x - x);
	} else if (ix < 0x3f000000) {
		if (ix < 0x32000000) {
			if (huge + x > one)
				return x;
		} else {
			t = x * x;
			p = t * (pS0 + t * (pS1 + t * (pS2 + t * (pS3 + t * (pS4 + t * pS5)))));
			q = one + t * (qS1 + t * (qS2 + t * (qS3 + t * qS4)));
			w = p / q;
			return x + x * w;
		}
	}
	w = one - fabsf(x);
	t = w * (float)0.5;
	p = t * (pS0 + t * (pS1 + t * (pS2 + t * (pS3 + t * (pS4 + t * pS5)))));
	q = one + t * (qS1 + t * (qS2 + t * (qS3 + t * qS4)));
	s = __ieee754_sqrtf(t);
	if (ix >= 0x3F79999A) {
		w = p / q;
		t = pio2_hi - ((float)2.0 * (s + s * w) - pio2_lo);
	} else {
		int32 iw;
		w = s;
		GET_FLOAT_WORD(iw, w);
		SET_FLOAT_WORD(w, iw & 0xfffff000);
		c = (t - w * w) / (s + w);
		r = p / q;
		p = (float)2.0 * s * r - (pio2_lo - (float)2.0 * c);
		q = pio4_hi - (float)2.0 * w;
		t = pio4_hi - (p - q);
	}
	if (hx > 0)
		return t;
	else
		return -t;
}
