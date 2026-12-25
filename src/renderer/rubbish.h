// CRubbish: leaves and newspapers on the ground
#pragma once
#include "vector.h"
#define NUM_RUBBISH_SHEETS 32
class CVehicle;
class COneSheet { public:	// size 0x48 ok
	CUVector m_basePos;	// 0x00
	CUVector m_animatedPos;	// 0x0C
	float m_targetZ;	// 0x18
	uint8 m_state;	// 0x1C: 0 not used, 1 lies on the ground, 2 moves
	uint8 m_animationType;	// 0x1D
	uint32 m_moveStart;	// 0x20
	uint32 m_moveDuration;	// 0x24
	float m_animHeight;	// 0x28
	float m_xDist, m_yDist;	// 0x2C
	float m_angle;	// 0x34
	bool m_isVisible;	// 0x38
	bool m_targetIsVisible;	// 0x3C
	COneSheet *m_next;	// 0x40
	COneSheet *m_prev;	// 0x44
	void AddToList(COneSheet *list);	// 1f2a78
	void RemoveFromList();	// 1f2a98
};
class CRubbish { public:
	static bool bRubbishInvisible;
	static int32 RubbishVisibility;
	static COneSheet aSheets[NUM_RUBBISH_SHEETS];
	static COneSheet StartEmptyList, EndEmptyList, StartStaticsList, EndStaticsList, StartMoversList, EndMoversList;
	static void Init();
	static void Update();
	static void Render();
	static void StirUp(CVehicle *veh);
	static void SetVisibility(bool visible);
};
