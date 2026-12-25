// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "entity.h"
#define NUM_FIRES 40
class CFire { public:	// size 0x40 ok, members as in Vice City, all checked in Fire.cpp
	uint8 m_bIsOngoing;	// 0x00
	uint8 m_bIsScriptFire;
	uint8 m_bPropagationFlag;
	uint8 m_bAudioSet;
	CVector m_vecPos;	// 0x10 ok
	CEntity *m_pEntity;	// 0x20
	CEntity *m_pSource;
	uint32 m_nExtinguishTime;
	uint32 m_nStartTime;
	uint32 m_nNextTimeToAddFlames;	// 0x30
	float m_fStrength;
	float m_fWaterExtinguishCountdown;
	uint8 m_bExtinguishedWithWater;
	CFire();
	void ReportThisFire();
	void ProcessFire();
	void Extinguish();
};
class CFireManager { public:
	uint32 m_nTotalFires;	// 0x0
	CFire m_aFires[NUM_FIRES];	// 0x10
	CFireManager();
	int32 GetNextFreeFire();
	void Update();
	CFire *FindNearestFire(CVector, float *);
	CFire *FindFurthestFire_NeverMindFireMen(CVector, float, float);
	void StartFire(CVector, float, uint8, bool);
	CFire *StartFire(CEntity *, CEntity *, float, uint8, bool);
	void ExtinguishPoint(CVector, float);
	bool ExtinguishPointWithWater(CVector, float);
	int16 StartScriptFire(const CVector &, CEntity *, float, uint8);
	bool IsScriptFireExtinguished(int16);
	void RemoveScriptFire(int16);
	void RemoveAllScriptFires();
};
extern CFireManager gFireManager;
