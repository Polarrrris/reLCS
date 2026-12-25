#include "vector.h"
CRect::CRect()
{
	left = 1000000.0f;
	top = 1000000.0f;
	right = -1000000.0f;
	bottom = -1000000.0f;
}

CRect::CRect(float l, float b, float r, float t)
{
	left = l;
	top = b;
	right = r;
	bottom = t;
}
