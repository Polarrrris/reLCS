// Curves.cpp
#include "curves.h"

float
CCurves::CalcSpeedScaleFactor(const CVector *p1, const CVector *p2, float dir1X, float dir1Y, float dir2X, float dir2Y)
{
	float dp = dir1X * dir2X + dir1Y * dir2Y;
	float distance = sqrtf((p1->x - p2->x) * (p1->x - p2->x) + (p1->y - p2->y) * (p1->y - p2->y));
	if (dp > 0.9f)
		return distance + __builtin_fabsf((p1->x * dir1Y - p1->y * dir1X) - (p2->x * dir1Y - p2->y * dir1X));
	else
		return distance * ((1.0f - dp) * 0.25f + 1.0f);
}

void
CCurves::CalcCurvePoint(const CVector *p1, const CVector *p2, const CVector *dir1, const CVector *dir2, float between,
	int32 timeOnCurve, CVector *outPos, CVector *outDir)
{
	float factor = CalcSpeedScaleFactor(p1, p2, dir1->x, dir1->y, dir2->x, dir2->y);
	float dir1X = dir1->x * factor;
	float dir1Y = dir1->y * factor;
	float dir2X = dir2->x * factor;
	float dir2Y = dir2->y * factor;
	float curveCoef = 0.5f - 0.5f * cosf(between * 3.1415f); // not used
	float t1 = __builtin_fabsf(dir1->x * (p2->x - p1->x) + dir1->y * (p2->y - p1->y));
	float t2 = __builtin_fabsf(dir2->x * (p1->x - p2->x) + dir2->y * (p1->y - p2->y));
	float sum = t1 + t2;
	if (t1 > t2) {
		float dist = sum - 2.0f * t2;
		float coef = dist / sum;
		if (between < coef)
			curveCoef = 0.0f;
		else
			curveCoef = 0.5f - 0.5f * cosf((between - coef) * (sum / (2.0f * t2)) * 3.1415f);
	} else {
		float dist = 2.0f * t1;
		float coef = dist / sum;
		if (coef < between)
			curveCoef = 1.0f;
		else
			curveCoef = 0.5f - 0.5f * cosf(between * sum / (2.0f * t1) * 3.1415f);
	}
	float x1 = p1->x + dir1X * between;
	float y1 = p1->y + dir1Y * between;
	float x2 = p2->x - dir2X * (1.0f - between);
	float y2 = p2->y - dir2Y * (1.0f - between);
	float x = x1 * (1.0f - curveCoef) + x2 * curveCoef;
	float y = y1 * (1.0f - curveCoef) + y2 * curveCoef;
	float dirX = (dir1X * (1.0f - curveCoef) + dir2X * curveCoef) / (timeOnCurve * 0.001f);
	float dirY = (dir1Y * (1.0f - curveCoef) + dir2Y * curveCoef) / (timeOnCurve * 0.001f);
	outPos->x = x;
	outPos->y = y;
	outPos->z = 0.0f;
	outDir->x = dirX;
	outDir->y = dirY;
	outDir->z = 0.0f;
}
