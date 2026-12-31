// Collision sounds: the queue of cAudioManager
#pragma once
#include "vector.h"
#include "audio_enums.h"
class CEntity;
class cAudioCollision {
public: // size 0x40
	CEntity *m_pEntity1; // 0x00
	CEntity *m_pEntity2; // 0x04
	uint8 m_bSurface1; // 0x08
	uint8 m_bSurface2; // 0x09
	float m_fIntensity1; // 0x0C
	float m_fIntensity2; // 0x10
	CVector m_vecPosition; // 0x20
	float m_fDistance; // 0x30
	uint32 m_nBaseVolume; // 0x34
	cAudioCollision() { Reset(); }
	inline void Reset();
};
class cAudioCollisionManager {
public: // size 0x750
	cAudioCollision m_asCollisions1[NUMAUDIOCOLLISIONS]; // 0x000
	cAudioCollision m_asCollisions2[NUMAUDIOCOLLISIONS]; // 0x380
	uint8 m_bIndicesTable[NUMAUDIOCOLLISIONS]; // 0x700
	uint8 m_bCollisionsInQueue; // 0x70E
	cAudioCollision m_sQueue; // 0x710
	cAudioCollisionManager() { Reset(); }
	inline void Reset();
	uint8 FixWrongCollisionSound(uint8 surface, CVector pos); // 2B3A40
	void AddCollisionToRequestedQueue(); // 2B3AE8
};
// Used by the constructors before the definition: calls there (copies 23AA28, 23AA58 in AudioManager.cpp), inline in
// AudioCollision.cpp
inline void
cAudioCollision::Reset()
{
	m_pEntity1 = nil;
	m_pEntity2 = nil;
	m_bSurface1 = 0;
	m_bSurface2 = 0;
	m_fIntensity2 = 0.0f;
	m_fIntensity1 = 0.0f;
	m_vecPosition.x = 0.0f;
	m_vecPosition.y = 0.0f;
	m_vecPosition.z = 0.0f;
	m_fDistance = 0.0f;
}
inline void
cAudioCollisionManager::Reset()
{
	for (uint8 i = 0; i < NUMAUDIOCOLLISIONS; i++)
		m_bIndicesTable[i] = NUMAUDIOCOLLISIONS;
	m_bCollisionsInQueue = 0;
}
