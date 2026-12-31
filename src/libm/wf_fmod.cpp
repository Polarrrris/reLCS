// wf_fmod.cpp: 0x361BC0, see fdlibm.h
#include "fdlibm.h"

float
fmodf(float x, float y)
{
	float z;
	struct exception exc;
	z = __ieee754_fmodf(x, y);
	if (__fdlib_version == LIB_IEEE || isnanf(y) || isnanf(x))
		return z;
	if (y == (float)0.0) {
		exc.type = DOMAIN;
		exc.name = "fmodf";
		exc.err = 0;
		exc.arg1 = (double)x;
		exc.arg2 = (double)y;
		if (__fdlib_version == LIB_SVID)
			exc.retval = (double)x;
		else
			exc.retval = NAN_DOUBLE; // 0x3CC198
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
