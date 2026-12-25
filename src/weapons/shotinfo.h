// CShotInfo: the area of effect of the flame thrower
#pragma once
#include "ped.h"
#define NUMSHOTINFOS 100
class CShotInfo { public:	// size 0x40 ok (Initialise)
	eWeaponType m_weapon;	// 0x00 ok
	CVector m_startPos;	// 0x10 ok
	CVector m_areaAffected;	// 0x20 ok
	float m_radius;		// 0x30 ok
	CEntity *m_sourceEntity;	// 0x34 ok
	float m_timeout;	// 0x38 ok
	bool m_inUse;		// 0x3C ok
	static float ms_afRandTable[20];
	static void Initialise();
	static bool AddShot(CEntity *, eWeaponType, CVector, CVector);
	static void Update();
};
