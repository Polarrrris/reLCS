// CVuVector: the constructors, and a product (0x2BB620). Names ours
#include "vumath.h"
#include "rsl.h"

CVuVector::CVuVector(float a, float b, float c)
{
	x = a;
	y = b;
	z = c;
	w = 1.0f;
}

CVuVector::CVuVector(float a, float b, float c, float d)
{
	x = a;
	y = b;
	z = c;
	w = d;
}

void
ScaleV4(RslV4 *v, float f) // 0x2BB658
{
	v->x *= f;
	v->y *= f;
	v->z *= f;
	v->w *= f;
}
