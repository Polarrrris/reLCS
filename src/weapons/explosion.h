// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "entity.h"
enum eExplosionType {
	EXPLOSION_GRENADE,
	EXPLOSION_MOLOTOV,
	EXPLOSION_ROCKET,
	EXPLOSION_CAR,
	EXPLOSION_CAR_QUICK,
	EXPLOSION_BOAT,
	EXPLOSION_HELI,
	EXPLOSION_HELI2,
	EXPLOSION_MINE,
	EXPLOSION_BARREL,
	EXPLOSION_TANK_GRENADE,
	EXPLOSION_HELI_BOMB
};
#define NUM_EXPLOSIONS 48
class CExplosion {
public: // size 0x50 ok
	eExplosionType m_ExplosionType; // 0x00 ok
	CVector m_vecPosition;  // 0x10 ok
	float m_fRadius;  // 0x20 ok
	float m_fPropagationRate; // 0x24 ok
	CEntity *m_pCreatorEntity; // 0x28 ok
	CEntity *m_pVictimEntity; // 0x2C ok
	float m_fStopTime;  // 0x30 ok
	uint8 m_nIteration;  // 0x34 ok
	uint8 m_nActiveCounter;  // 0x35 ok
	uint8 m_bIsBoat;  // 0x36 ok
	uint8 m_bMakeSound;  // 0x37 ok
	float m_fStartTime;  // 0x38 ok
	uint32 m_nParticlesExpireTime; // 0x3C ok
	float m_fPower;   // 0x40 ok
	float m_fZshift;  // 0x44 ok
	static void Initialise();
	static void ClearAllExplosions();
	static void Shutdown();
	static uint8 GetExplosionActiveCounter(uint8 id); // 1624f0
	static void ResetExplosionActiveCounter(uint8 id); // 162510
	static uint8 DoesExplosionMakeSound(uint8 id); // 162530
	static int32 GetExplosionType(uint8 id); // 162550
	static CVector *GetExplosionPosition(uint8 id); // 162570
	static bool AddExplosion(CEntity *, CEntity *, eExplosionType, const CVector &, uint32, uint8, bool, bool);
	static void Update();
	static bool TestForExplosionInArea(eExplosionType, float, float, float, float, float, float);
	static void RemoveAllExplosionsInArea(CVector, float);
	const CVector &GetPosition() const { return m_vecPosition; }
};
extern CExplosion gaExplosion[NUM_EXPLOSIONS];
