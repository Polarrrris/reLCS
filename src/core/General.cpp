#include "tostring.h"
#include "general.h"

float
CGeneral::GetAngleBetweenPoints(float x1, float y1, float x2, float y2)
{
	return atan2f(x2 - x1, y1 - y2) * (180.0f / PI);
}

float
CGeneral::LimitAngle(float angle)
{
	while (angle >= 180.0f)
		angle -= 360.0f;
	while (angle < -180.0f)
		angle += 360.0f;
	return angle;
}

float
CGeneral::LimitRadianAngle(float angle)
{
	if (angle < -PI || angle >= PI) {
		if (angle < -25.0f)
			angle = -25.0f;
		else
			angle = MinOp(angle, 25.0f);
		angle = fmodf(angle, TWOPI);
		if (angle < -PI)
			angle += TWOPI;
		if (angle >= PI)
			angle -= TWOPI;
	}
	return angle;
}

uint16
CGeneral::GetNodeHeadingFromVector(float x, float y)
{
	float angle = atan2f(-x, y);
	if (angle < 0.0f)
		angle += TWOPI;
	angle = TWOPI - angle;
	angle += PI / 8.0f;
	if (angle >= TWOPI)
		angle -= TWOPI;
	return (int)floorf(angle * (4.0f / PI));
}

bool
CGeneral::SolveQuadratic(float a, float b, float c, float &root1, float &root2)
{
	float discriminant = b * b - 4.0f * a * c;
	if (discriminant < 0.0f)
		return false;
	float root = Sqrt(discriminant);
	root2 = (-b + root) * 0.5f / a;
	root1 = (-b - root) * 0.5f / a;
	return true;
}
