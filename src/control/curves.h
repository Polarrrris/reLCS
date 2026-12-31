// CCurves
#pragma once
#include "vector.h"
class CCurves {
public:
	static float CalcSpeedScaleFactor(
		const CVector *p1, const CVector *p2, float dir1X, float dir1Y, float dir2X, float dir2Y);
	static void CalcCurvePoint(const CVector *p1, const CVector *p2, const CVector *dir1, const CVector *dir2,
		float between, int32 timeOnCurve, CVector *outPos, CVector *outDir);
};
