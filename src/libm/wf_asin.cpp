// wf_asin.cpp: 0x361820, see fdlibm.h
#include "fdlibm.h"

float
asinf(float x)
{
	float z;
	struct exception exc;
	z = __ieee754_asinf(x);
	if (__fdlib_version == LIB_IEEE || isnanf(x))
		return z;
	if (fabsf(x) > (float)1.0) {
		exc.type = DOMAIN;
		exc.name = "asinf";
		exc.err = 0;
		exc.arg1 = exc.arg2 = (double)x;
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
