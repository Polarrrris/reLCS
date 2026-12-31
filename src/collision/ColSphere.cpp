#include "collision.h"
#include "general.h"
void
CSphere::Set(float radius, const CVector &center)
{
	this->radius = radius;
	this->center = center;
}

void
CColSphere::Set(float radius, const CVector &center, uint8 surf, uint8 piece)
{
	this->radius = radius;
	this->center = center;
	surface.type = surf;
	surface.piece = piece;
}

bool
CColSphere::IntersectRay(const CVector &from, const CVector &dir, CVector &entry, CVector &exit) const
{
	CVector c = center;
	CVector distToCenter = from - c;
	float distToTouchSqr = distToCenter.MagnitudeSqr() - sq(radius);
	float root1, root2;
	if (!CGeneral::SolveQuadratic(1.0f, DotProduct(distToCenter, dir) * 2.0f, distToTouchSqr, root1, root2))
		return false;
	entry = from + dir * root1;
	exit = from + dir * root2;
	return true;
}
