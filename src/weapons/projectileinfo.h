// CProjectileInfo: thrown grenades and rockets on their way
#pragma once
#include "ped.h"
#include "projectile.h"
#define NUM_PROJECTILES 32
class CProjectileInfo {
public: // size 0x30 ok
	eWeaponType m_eWeaponType; // 0x00 ok
	CEntity *m_pSource; // 0x04 ok
	uint32 m_nExplosionTime; // 0x08 ok
	bool m_bInUse;  // 0x0C ok
	CVector m_vecPos; // 0x10 ok
	bool unk_20;  // 0x20 ok, last argument of CExplosion::AddExplosion for grenades
	int32
		m_nPlayerId; // 0x24 ok, -1: thrown in the game itself; RemoveDetonatorProjectiles(int32) compares it, name ours
	static CProjectile *ms_apProjectile[NUM_PROJECTILES];
	static void Initialise();
	static void Shutdown();
	static CProjectileInfo *GetProjectileInfo(int32);
	static bool AddProjectile(CEntity *, eWeaponType, CVector, float, bool);
	static int8 CreateProjectile(
		eWeaponType, CEntity *, CMatrix &, CVector &, bool, uint32, float, uint8, bool, bool, int32);
	static void RemoveDetonatorProjectiles(int32);
	static void RemoveProjectile(CProjectileInfo *, CProjectile *);
	static void RemoveNotAdd(CEntity *, eWeaponType, CVector);
	static void Update();
	static void RemoveAllProjectiles();
	static bool RemoveIfThisIsAProjectile(CObject *);
};
extern CProjectileInfo gaProjectileInfo[NUM_PROJECTILES];
