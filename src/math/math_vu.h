// Float helpers. With -ffast-math the compiler itself produces min.s, max.s, abs.s, sqrt.s and rsqrt.s: no asm needed.
#pragma once
#include "types.h"
inline float
FMax(float a, float b)
{
	return MaxOp(a, b);
}
inline float
FMin(float a, float b)
{
	return MinOp(a, b);
}
inline float
SqrtF(float x)
{
	return __builtin_sqrtf(x);
}
