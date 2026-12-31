// cVuPlane (0x183858). Names ours
#include "vumath.h"

cVuPlane::cVuPlane() {}

void
cVuPlane::Set(const CVuVector &normal, const CVuVector &point)
{
	CVuVector n = normal;
	CVuVector p = point;
	Normalise3(n);
	n.w = 0.0f;
	p.w = 0.0f;
	*(CVuVector *)this = n;
	d = -DotProduct4(n, p);
}
