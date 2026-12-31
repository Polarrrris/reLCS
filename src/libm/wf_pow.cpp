// wf_pow.cpp: 0x361D00, see fdlibm.h
#include "fdlibm.h"

float
powf(float x, float y)
{
	float z;
	struct exception exc;
	z = __ieee754_powf(x, y);
	if (__fdlib_version == LIB_IEEE || isnanf(y))
		return z;
#ifdef LCS_PC
	if (x != (float)0.0 && fabsf(z) == (float)HUGE)
		return NAN_DOUBLE; // the PS2 takes its largest number (0x7FFFFFFF) for a NaN and comes to "negative number to a
						   // broken power" below, whatever the sign
#endif
	if (isnanf(x)) {
		if (y == (float)0.0) { // powf(NaN, 0)
			exc.type = DOMAIN;
			exc.name = "powf";
			exc.err = 0;
			exc.arg1 = (double)x;
			exc.arg2 = (double)y;
			exc.retval = x;
			if (__fdlib_version == LIB_IEEE || __fdlib_version == LIB_POSIX)
				exc.retval = 1.0;
			else if (!matherr(&exc)) {
				*__errno() = EDOM;
			}
			if (exc.err != 0)
				*__errno() = exc.err;
			return (float)exc.retval;
		} else
			return z;
	}
	if (x == (float)0.0) {
		if (y == (float)0.0) { // powf(0, 0)
			exc.type = DOMAIN;
			exc.name = "powf";
			exc.err = 0;
			exc.arg1 = (double)x;
			exc.arg2 = (double)y;
			exc.retval = 0.0;
			if (__fdlib_version != LIB_SVID)
				exc.retval = 1.0;
			else if (!matherr(&exc)) {
				*__errno() = EDOM;
			}
			if (exc.err != 0)
				*__errno() = exc.err;
			return (float)exc.retval;
		}
		if (finitef(y) && y < (float)0.0) { // 0 to a negative power
			exc.type = DOMAIN;
			exc.name = "powf";
			exc.err = 0;
			exc.arg1 = (double)x;
			exc.arg2 = (double)y;
			if (__fdlib_version == LIB_SVID)
				exc.retval = 0.0;
			else
				exc.retval = -__infinity_double;
			if (__fdlib_version == LIB_POSIX)
				*__errno() = EDOM;
			else if (!matherr(&exc)) {
				*__errno() = EDOM;
			}
			if (exc.err != 0)
				*__errno() = exc.err;
			return (float)exc.retval;
		}
		return z;
	}
	if (!finitef(z)) {
		if (finitef(x) && finitef(y)) {
			if (isnanf(z)) { // negative number to a broken power
				exc.type = DOMAIN;
				exc.name = "powf";
				exc.err = 0;
				exc.arg1 = (double)x;
				exc.arg2 = (double)y;
				if (__fdlib_version == LIB_SVID)
					exc.retval = 0.0;
				else
					exc.retval = NAN_DOUBLE; // 0x3CC1A8
				if (__fdlib_version == LIB_POSIX)
					*__errno() = EDOM;
				else if (!matherr(&exc)) {
					*__errno() = EDOM;
				}
				if (exc.err != 0)
					*__errno() = exc.err;
				return (float)exc.retval;
			} else { // too large
				exc.type = OVERFLOW;
				exc.name = "powf";
				exc.err = 0;
				exc.arg1 = (double)x;
				exc.arg2 = (double)y;
				if (__fdlib_version == LIB_SVID) {
					exc.retval = HUGE;
					y *= 0.5;
					if (x < 0.0 && rint(y) != y)
						exc.retval = -HUGE;
				} else {
					exc.retval = __infinity_double;
					y *= 0.5;
					if (x < 0.0 && rint(y) != y)
						exc.retval = -__infinity_double;
				}
				if (__fdlib_version == LIB_POSIX)
					*__errno() = ERANGE;
				else if (!matherr(&exc)) {
					*__errno() = ERANGE;
				}
				if (exc.err != 0)
					*__errno() = exc.err;
				return (float)exc.retval;
			}
		}
	}
	if (z == (float)0.0 && finitef(x) && finitef(y)) { // too small
		exc.type = UNDERFLOW;
		exc.name = "powf";
		exc.err = 0;
		exc.arg1 = (double)x;
		exc.arg2 = (double)y;
		exc.retval = 0.0;
		if (__fdlib_version == LIB_POSIX)
			*__errno() = ERANGE;
		else if (!matherr(&exc)) {
			*__errno() = ERANGE;
		}
		if (exc.err != 0)
			*__errno() = exc.err;
		return (float)exc.retval;
	}
	return z;
}
