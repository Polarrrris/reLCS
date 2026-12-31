// fdlibm.h: float functions of the C library (newlib with Sun's fdlibm: "Copyright (C) 1993 by Sun Microsystems, Inc.
// Permission to use, copy, modify, and distribute this software is freely granted"). Written after the machine code at
// 0x361038-0x365200; one file for each object of the library, named as there. The PC program uses them too: the library
// of the PC gives other last bits.
#pragma once
#ifdef __cplusplus
#include "../core/types.h"
#else // the PS2 library is C, compiled with ee-gcc 2.9-991111 -O2 -G0 -fno-builtin (game/libm/build.sh)
typedef unsigned int uint32;
typedef int int32;
typedef unsigned long uint64;
typedef long int64;
#define NULL 0
float sinf(float);
float cosf(float);
float tanf(float);
float asinf(float);
float acosf(float);
float atan2f(float, float);
float atanf(float);
float sqrtf(float);
float fmodf(float, float);
float floorf(float);
float ceilf(float);
float powf(float, float);
#endif
typedef union {
	float value;
	uint32 word;
} FloatShape;
#define GET_FLOAT_WORD(i, d) \
	do { \
		FloatShape gf; \
		gf.value = (d); \
		(i) = gf.word; \
	} while (0)
#define SET_FLOAT_WORD(d, i) \
	do { \
		FloatShape sf; \
		sf.word = (i); \
		(d) = sf.value; \
	} while (0)
typedef union {
	double value;
	struct {
		uint32 lsw, msw;
	} parts;
} DoubleShape;

#define DOMAIN 1
#define OVERFLOW 3
#define UNDERFLOW 4
#define EDOM 33
#define ERANGE 34
struct exception {
	int type;
	const char *name;
	double arg1, arg2, retval;
	int err;
};
enum { LIB_IEEE = -1, LIB_SVID, LIB_XOPEN, LIB_POSIX };
#ifdef __cplusplus
extern "C" {
#endif
extern const int __fdlib_version; // 0x3CCBB0
#ifdef LCS_PC
#define __infinity_double \
	HUGE // the PS2 takes infinity and NaN for ordinary numbers above 3.4e38; on the PC the largest number stands for
		 // them
#define NAN_DOUBLE HUGE
#ifdef _WIN32
#define __errno _errno
#else
#define __errno __errno_location
#endif
#else
extern const double __infinity_double; // 0x3CCBA8, name ours
#define NAN_DOUBLE (0.0 / 0.0)
#endif
int *__errno(); // 0x373F50
int matherr(struct exception *x);
double rint(double x);
int isnanf(float x);
int finitef(float x);
float copysignf(float x, float y);
float scalbnf(float x, int n);
float __ieee754_acosf(float), __ieee754_asinf(float), __ieee754_atan2f(float, float), __ieee754_expf(float),
	__ieee754_fmodf(float, float), __ieee754_powf(float, float), __ieee754_sqrtf(float);
int __ieee754_rem_pio2f(float x, float *y);
int __kernel_rem_pio2f(float *x, float *y, int e0, int nx, int prec, const int *ipio2);
float __kernel_sinf(float x, float y, int iy), __kernel_cosf(float x, float y), __kernel_tanf(float x, float y, int iy);
float fabsf(float);
float expf(float);
#ifdef __cplusplus
}
#endif
#define HUGE 3.40282346638528860e+38
