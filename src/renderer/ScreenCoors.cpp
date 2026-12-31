// ScreenCoors.cpp: positions on the screen, used by COcclusion (in the original in front of its code)
#include "occlusion.h"
#include "camera.h"
#include "render.h"

bool
CalcScreenCoors(const CVector &in, CVector *out, float *outw, float *outh)
{
	*out = TheCamera.GetViewMatrix() * in;
	if (out->z > 1.0f) {
		float recip = 1.0f / out->z;
		out->x *= 640.0f * recip;
		out->y *= 448.0f * recip;
		*outw = 640.0f * recip;
		*outh = 448.0f * recip;
		*outw *= 70.0f / CDraw::GetFOV();
		*outh *= 70.0f / CDraw::GetFOV();
		return true;
	}
	return false;
}

bool
CalcScreenCoors(const CVector &in, CVector *out)
{
	*out = TheCamera.GetViewMatrix() * in;
	if (out->z > 1.0f) {
		float recip = 1.0f / out->z;
		out->x *= 640.0f * recip;
		out->y *= 448.0f * recip;
		return true;
	}
	return false;
}

bool
DoesInfiniteLineCrossFiniteLine(
	float p1X, float p1Y, float p2X, float p2Y, float lineX, float lineY, float lineDX, float lineDY)
{
	float side1 = (p1X - lineX) * lineDY - (p1Y - lineY) * lineDX;
	float side2 = (p2X - lineX) * lineDY - (p2Y - lineY) * lineDX;
	return side1 * side2 < 0.0f; // if points lie on opposite sides
}

bool
DoesInfiniteLineTouchScreen(float lineX, float lineY, float lineDX, float lineDY)
{
	if (lineX > 0.0f && lineY > 0.0f && lineX < 640.0f && lineY < 448.0f)
		return true;
	if (DoesInfiniteLineCrossFiniteLine(0.0f, 0.0f, 640.0f, 0.0f, lineX, lineY, lineDX, lineDY))
		return true;
	if (DoesInfiniteLineCrossFiniteLine(0.0f, 0.0f, 0.0f, 448.0f, lineX, lineY, lineDX, lineDY))
		return true;
	if (DoesInfiniteLineCrossFiniteLine(640.0f, 0.0f, 640.0f, 448.0f, lineX, lineY, lineDX, lineDY))
		return true;
	if (DoesInfiniteLineCrossFiniteLine(0.0f, 448.0f, 640.0f, 448.0f, lineX, lineY, lineDX, lineDY))
		return true;
	return false;
}
