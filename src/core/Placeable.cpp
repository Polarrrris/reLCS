#include "entity.h"
CPlaceable::CPlaceable()
{
	SetScale(1.0f);
}

void
CPlaceable::SetHeading(float angle)
{
	CVector pos = GetPosition();
	SetRotateZ(angle);
	Translate(pos);
}

bool
CPlaceable::IsWithinArea(float x1, float y1, float x2, float y2)
{
	float tmp;

	if(x1 > x2){
		tmp = x1;
		x1 = x2;
		x2 = tmp;
	}
	if(y1 > y2){
		tmp = y1;
		y1 = y2;
		y2 = tmp;
	}

	if(x1 <= px && px <= x2 &&
	   y1 <= py && py <= y2)
		return true;
	return false;
}

bool
CPlaceable::IsWithinArea(float x1, float y1, float z1, float x2, float y2, float z2)
{
	float tmp;

	if(x1 > x2){
		tmp = x1;
		x1 = x2;
		x2 = tmp;
	}
	if(y1 > y2){
		tmp = y1;
		y1 = y2;
		y2 = tmp;
	}
	if(z1 > z2){
		tmp = z1;
		z1 = z2;
		z2 = tmp;
	}

	if(x1 <= px && px <= x2 &&
	   y1 <= py && py <= y2 &&
	   z1 <= pz && pz <= z2)
		return true;
	return false;
}
