// wf_atan2.cpp: 0x361920, see fdlibm.h
#include "fdlibm.h"

float
atan2f(float y, float x)
{
	float z;
	struct exception exc;
	z = __ieee754_atan2f(y, x);
	if (__fdlib_version == LIB_IEEE || isnanf(x) || isnanf(y))
		return z;
	if (x == (float)0.0 && y == (float)0.0) {
		exc.arg1 = y;
		exc.arg2 = x;
		exc.err = 0;
		exc.type = DOMAIN;
		exc.name = "atan2f";
		exc.retval = 0.0;
		if (__fdlib_version == LIB_POSIX)
			*__errno() = EDOM;
		else if (!matherr(&exc)) {
			*__errno() = EDOM;
		}
		if (exc.err != 0)
			*__errno() = exc.err;
		return (float)exc.retval;
	} else
		return z;
}
