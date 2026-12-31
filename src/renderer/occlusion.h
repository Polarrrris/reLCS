// CActiveOccluder, COccluder, COcclusion (Occlusion.cpp)
#pragma once
#include "vector.h"
struct ActiveOccluderLine {
	struct {
		float x, y;
	} origin, direction;
	float length;
}; // 0x14 bytes ok
class CActiveOccluder {
public: // size 0x80 ok
	ActiveOccluderLine lines[6];
	int32 linesCount; // 0x78 ok
	float radius;  // 0x7C ok
	bool IsPointWithinOcclusionArea(float x, float y, float area);
};
class COccluder {
public: // size 0x10 ok
	int16 length, width, height; // 0x00
	int16 x, y, z;  // 0x06
	uint16 angle;  // 0x0C
	int16 listIndex; // 0x0E
	bool NearCamera();
	bool ProcessOneOccluder(CActiveOccluder *occl);
	bool ProcessLineSegment(int corner1, int corner2, CActiveOccluder *occl);
	float GetAngle() { return angle * TWOPI / 65535; }
};
enum { NUMACTIVEOCCLUDERS = 48 };
class COcclusion {
public:
	static int32 NumOccludersOnMap;
	static int16 FarAwayList, NearbyList, ListWalkThroughFA, PreviousListWalkThroughFA; // 3d6c28-3d6c2e
	static int32 NumActiveOccluders; // 3da0b8
	static COccluder *aOccluders; // allocated in LCS (3da0cc or near: *(CWeather::Snow + 8) in the listings)
	static CActiveOccluder aActiveOccluders[NUMACTIVEOCCLUDERS];
	static void ProcessBeforeRendering();
	static bool OccluderHidesBehind(CActiveOccluder *occl1, CActiveOccluder *occl2);
	static bool IsAABoxOccluded(const CVector &pos, float width, float length, float height);
	static bool IsPositionOccluded(CVector pos, float side);
};
bool CalcScreenCoors(const CVector &in, CVector *out, float *outw, float *outh);
bool CalcScreenCoors(const CVector &in, CVector *out);
