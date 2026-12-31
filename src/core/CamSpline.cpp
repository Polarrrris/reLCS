// CamSpline.cpp: position on the splines of the cutscene cameras (in the original in front of the code of Cam.cpp)
#include "camera.h"
#include "debug.h"

#define MS(t) (uint32)((t) * 1000.0f)

const CVector &
EntityPos(CEntity *entity)
{
	return entity->GetPosition();
}

void
FindSplinePathPositionVector(CVector *out, float *spline, uint32 time, uint32 &marker)
{
	// marker is at time
	uint32 numFrames = spline[0];
	uint32 timeDelta = MS(spline[marker] - spline[marker - 10]);
	uint32 endTime = MS(spline[10 * (numFrames - 1) + 1]);
	if (time < endTime) {
		bool canAdvance = true;
		if ((marker - 1) / 10 > numFrames) {
			canAdvance = false;
			marker = 10 * (numFrames - 1) + 1;
		}
		// skips short pieces
		while (timeDelta <= 75 && canAdvance == true) {
			marker += 10;
			if ((marker - 1) / 10 > numFrames) {
				canAdvance = false;
				marker = 10 * (numFrames - 1) + 1;
			}
			timeDelta = MS(spline[marker] - spline[marker - 10]);
		}
	}

	if ((marker - 1) / 10 > numFrames) {
		debug("Arraymarker %i \n", marker);
		debug("Path zero %i \n", numFrames);
	}

	uint32 startTime = MS(spline[marker - 10]);
	float a = ((float)time - (float)startTime) / (float)timeDelta;
	if (a > 1.0f)
		a = 1.0f;
	if (a < 0.0f)
		a = 0.0f;
	if (time > endTime)
		a = 1.0f;
	float b = 1.0f - a;
	bool linear = false;
	float b2 = b * b;
	float b3 = b2 * b;
	CVector p1, p2;
	p1.x = spline[marker - 3];
	p1.y = spline[marker - 2];
	p1.z = spline[marker - 1];
	p2.x = spline[marker + 4];
	p2.y = spline[marker + 5];
	p2.z = spline[marker + 6];
	if (p1.x == spline[marker - 9] && p1.y == spline[marker - 8] && p1.z == spline[marker - 7]) // new in LCS
		linear = true;
	if (!linear) {
		float a2 = a * a;
		float b2_3 = b2 * 3.0f;
		float a_3 = a * 3.0f;
		float c1 = a * b2_3;
		float c2 = a * a_3;
		float a3 = a2 * a;
		out->x = b3 * spline[marker - 9] + c1 * p1.x + c2 * p2.x * b + a3 * spline[marker + 1];
		out->y = b3 * spline[marker - 8] + c1 * p1.y + c2 * p2.y * b + a3 * spline[marker + 2];
		out->z = b3 * spline[marker - 7] + c1 * p1.z + c2 * p2.z * b + a3 * spline[marker + 3];
	} else {
		out->x = spline[marker - 9] + a * (spline[marker + 1] - spline[marker - 9]);
		out->y = spline[marker - 8] + a * (spline[marker + 2] - spline[marker - 8]);
		out->z = spline[marker - 7] + a * (spline[marker + 3] - spline[marker - 7]);
	}
	*out += TheCamera.m_vecCutSceneOffset;
}

void
FindSplinePathPositionFloat(float *out, float *spline, uint32 time, uint32 &marker)
{
	// marker is at time
	uint32 numFrames = spline[0];
	uint32 timeDelta = MS(spline[marker] - spline[marker - 4]);
	uint32 endTime = MS(spline[4 * (numFrames - 1) + 1]);
	if (time < endTime) {
		bool canAdvance = true;
		if ((marker - 1) / 4 > numFrames) {
			canAdvance = false;
			marker = 4 * (numFrames - 1) + 1;
		}
		while (timeDelta <= 75 && canAdvance == true) {
			marker += 4;
			if ((marker - 1) / 4 > numFrames) {
				canAdvance = false;
				marker = 4 * (numFrames - 1) + 1;
			}
			timeDelta = MS(spline[marker] - spline[marker - 4]);
		}
	}
	uint32 i = marker;
	timeDelta = MS(spline[i] - spline[i - 4]);
	uint32 startTime = MS(spline[i - 4]);
	float a = ((float)time - (float)startTime) / (float)timeDelta;
	if (a > 1.0f)
		a = 1.0f;
	if (a < 0.0f)
		a = 0.0f;
	if (time > endTime)
		a = 1.0f;
	float b = 1.0f - a;
	bool linear = false;
	float b2 = b * b;
	float b3 = b2 * b;
	float p1 = spline[i - 1];
	float p2 = spline[i + 2];
	if (p1 == spline[i - 3]) // new in LCS
		linear = true;
	if (!linear) {
		float a2 = a * a;
		float b2_3 = b2 * 3.0f;
		float a_3 = a * 3.0f;
		float c1 = a * b2_3;
		float c2 = a * a_3;
		float a3 = a2 * a;
		*out = b3 * spline[i - 3] + c1 * p1 + c2 * p2 * b + a3 * spline[i + 1];
	} else
		*out = spline[i - 3] + a * (spline[i + 1] - spline[i - 3]);
}
