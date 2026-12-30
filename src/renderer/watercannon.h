// CWaterCannon, CWaterCannons (WaterCannon.cpp)
#pragma once
#include "vector.h"
enum { NUM_WATERCANNONS = 3 };
class CWaterCannon { public:	// size 0x250
	enum { NUM_SEGMENTPOINTS = 16 };
	int32 m_nId;		// 0x0
	int16 m_nCur;		// 0x4
	uint32 m_nTimeCreated;	// 0x8
	CVector m_avecPos[NUM_SEGMENTPOINTS];		// 0x10
	CVector m_avecVelocity[NUM_SEGMENTPOINTS];	// 0x110
	bool m_abUsed[NUM_SEGMENTPOINTS];		// 0x210
	void Init();
	void Update_OncePerFrame(int16 index);
	void Update_NewInput(CVector *pos, CVector *dir);
	void Render();
	void PushPeds();
};
class CWaterCannons { public:
	static CWaterCannon aCannons[NUM_WATERCANNONS];
	static void Init();
	static void UpdateOne(uint32 id, CVector *pos, CVector *dir);
	static void Update();
	static void Render();
	static bool IsActive(int32 i) { return aCannons[i].m_nId != 0; }
};
