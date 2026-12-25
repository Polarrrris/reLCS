// CBulletInfo: bullets with a flight time (sniper rifles)
#pragma once
#include "ped.h"
class CBulletInfo { public:	// size 0x40 ok
	eWeaponType m_eWeaponType;	// 0x00 ok
	CEntity *m_pSource;	// 0x04 ok
	float m_fTimer;		// 0x08 ok
	bool m_bInUse;		// 0x0C ok
	CVector m_vecPosition;	// 0x10 ok
	CVector m_vecSpeed;	// 0x20 ok
	int16 m_nDamage;	// 0x30 ok
	enum { NUM_BULLETS = 100 };
	static void Initialise();
	static void Shutdown();
	static bool AddBullet(CEntity *, eWeaponType, CVector, CVector, bool);
	static void Update();
	static bool TestForSniperBullet(float, float, float, float, float, float);
};
extern CBulletInfo gaBulletInfo[CBulletInfo::NUM_BULLETS];
