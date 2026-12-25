// cNavArrow: the arrow above the player that points to a place, new in LCS
#pragma once
#include "vector.h"
class cNavArrow { public:
	static bool mDraw;	// 0x3D05B0
	static void Initialise();
	static void SetTarget(float x, float y, float z);
	static void ClearTarget();
	static void AddToScene();
};
