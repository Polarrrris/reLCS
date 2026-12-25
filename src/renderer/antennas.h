#pragma once
#include "vector.h"

class CAntenna { public:	// 0xD0 bytes
	uint8 active;
	bool updatedLastFrame;	// 4
	uintptr id;
	float segmentLength;
	CVector pos[6];		// 0x10
	CVector speed[6];	// 0x70
	void Update(CVector dir, CVector pos);
};
#define NUMANTENNAS 8
class CAntennas { public:
	static CAntenna aAntennas[NUMANTENNAS];
	static void Init();
	static void Update();
	static void RegisterOne(uintptr id, CVector dir, CVector position, float length);
	static void Render();
};
