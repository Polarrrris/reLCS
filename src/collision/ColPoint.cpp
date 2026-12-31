#include "collision.h"
CColPoint &
CColPoint::operator=(const CColPoint &other)
{
	point = other.point;
	normal = other.normal;
	surfaceA = other.surfaceA;
	surfaceB = other.surfaceB;
	return *this; // depth is not copied
}
