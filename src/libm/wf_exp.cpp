// wf_exp.cpp: 0x361A48, see fdlibm.h
#include "fdlibm.h"
static const float o_threshold = 8.8721679688e+01f, u_threshold = -1.0397208405e+02f;

float
expf(float x)
{
	float z;
	struct exception exc;
	z = __ieee754_expf(x);
	if (__fdlib_version == LIB_IEEE)
		return z;
	if (finitef(x)) {
		if (x > o_threshold) {
			exc.type = OVERFLOW;
			exc.name = "expf";
			exc.err = 0;
			exc.arg1 = exc.arg2 = (double)x;
			if (__fdlib_version == LIB_SVID)
				exc.retval = HUGE;
			else
				exc.retval = __infinity_double;
			if (__fdlib_version == LIB_POSIX)
				*__errno() = ERANGE;
			else if (!matherr(&exc)) {
				*__errno() = ERANGE;
			}
			if (exc.err != 0)
				*__errno() = exc.err;
			return exc.retval;
		} else if (x < u_threshold) {
			exc.type = UNDERFLOW;
			exc.name = "expf";
			exc.err = 0;
			exc.arg1 = exc.arg2 = (double)x;
			exc.retval = 0.0;
			if (__fdlib_version == LIB_POSIX)
				*__errno() = ERANGE;
			else if (!matherr(&exc)) {
				*__errno() = ERANGE;
			}
			if (exc.err != 0)
				*__errno() = exc.err;
			return exc.retval;
		}
	}
	return z;
}
