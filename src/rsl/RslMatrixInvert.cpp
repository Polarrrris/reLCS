#include "matrix.h"
#include "rsl.h"

RslMatrix *
RslMatrixInvert(RslMatrix *dst, const RslMatrix *src) // 0x32FA90
{
	Invert(*(const CMatrix *)src, *(CMatrix *)dst);
	return dst;
}
