#pragma once
#include "vector.h"

class CRope { public:	// 0x420 bytes
	bool m_bActive;
	bool m_bWasRegistered;
	bool m_unk;		// only ever cleared
	uintptr m_id;		// 0x0C
	uint32 m_updateTimer;
	CVector m_pos[32];	// 0x20
	CVector m_speed[32];	// 0x220
	void Update();
	void Render();
};
#define NUMROPES 8
class CRopes { public:
	static CRope aRopes[NUMROPES];
	static void Init();
	static void Update();
	static void Render();
	static bool RegisterRope(uintptr id, CVector pos, bool setUpdateTimer);
	static void SetSpeedOfTopNode(uintptr id, CVector speed);
	static bool FindCoorsAlongRope(uintptr id, float t, CVector *coors);
	static bool CreateRopeWithSwatComingDown(CVector pos);
};
