#include "collision.h"
void
CBox::Set(const CVector &min, const CVector &max)
{
	this->min = min;
	this->max = max;
}

void
CColBox::Set(const CVector &min, const CVector &max, uint8 surf, uint8 piece)
{
	this->min = min;
	this->max = max;
	surface.type = surf;
	surface.piece = piece;
}

CColBox &
CColBox::operator=(const CColBox &other)
{
	min = other.min;
	max = other.max;
	surface = other.surface;
	return *this;
}
