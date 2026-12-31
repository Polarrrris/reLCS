// CParticleObject (0x1f8d88-0x1fbe78), CAudioHydrant (0x1f8ae8-0x1f8bf8)
#pragma once
#include "entity.h"
#include "particle.h"
// Vice City's list with FIRE_HYDRANT_STEAM inserted at 6 and without the two CATALINAS types (jump tables of AddObject
// and UpdateClose)
enum eParticleObjectType {
	POBJECT_PAVEMENT_STEAM = 0,
	POBJECT_PAVEMENT_STEAM_SLOWMOTION,
	POBJECT_WALL_STEAM,
	POBJECT_WALL_STEAM_SLOWMOTION,
	POBJECT_DARK_SMOKE,
	POBJECT_FIRE_HYDRANT,
	POBJECT_FIRE_HYDRANT_STEAM,
	POBJECT_CAR_WATER_SPLASH,
	POBJECT_PED_WATER_SPLASH,
	POBJECT_SPLASHES_AROUND,
	POBJECT_SMALL_FIRE,
	POBJECT_BIG_FIRE,
	POBJECT_DRY_ICE,
	POBJECT_DRY_ICE_SLOWMOTION,
	POBJECT_WATER_FOUNTAIN_VERT,
	POBJECT_WATER_FOUNTAIN_HORIZ,
	POBJECT_FIRE_TRAIL,
	POBJECT_SMOKE_TRAIL,
	POBJECT_FIREBALL_AND_SMOKE,
	POBJECT_ROCKET_TRAIL,
	POBJECT_EXPLOSION_ONCE
};
enum eParticleObjectState {
	POBJECTSTATE_INITIALISED = 0,
	POBJECTSTATE_UPDATE_CLOSE,
	POBJECTSTATE_UPDATE_FAR,
	POBJECTSTATE_FREE
};
enum { MAX_PARTICLEOBJECTS = 70, MAX_AUDIOHYDRANTS = 8 };
class CParticleObject : public CPlaceable {
public: // size 0x90 ok
	CParticleObject *m_pNext; // 0x50
	CParticleObject *m_pPrev; // 0x54
	CParticle *m_pParticle; // 0x58
	uint32 m_nRemoveTimer; // 0x5C
	eParticleObjectType m_Type; // 0x60
	tParticleType m_ParticleType; // 0x64
	uint8 m_nNumEffectCycles; // 0x68
	uint8 m_nSkipFrames; // 0x69
	uint16 m_nFrameCounter; // 0x6A
	uint16 m_nState; // 0x6C
	CVector m_vecTarget; // 0x70
	float m_fRandVal; // 0x80
	float m_fSize;  // 0x84
	RslRGBA m_Color; // 0x88
	uint8 m_bRemove; // 0x8C
	int8 m_nCreationChance; // 0x8D

	static CParticleObject *pCloseListHead, *pFarListHead, *pUnusedListHead; // 3d5258, 3d525c, 3d5260

	CParticleObject();
	static void Initialise();
	static CParticleObject *AddObject(uint16 type, const CVector &pos, uint8 remove);
	static CParticleObject *AddObject(uint16 type, const CVector &pos, float size, uint8 remove);
	static CParticleObject *AddObject(uint16 type, const CVector &pos, const CVector &target, float size, uint8 remove);
	static CParticleObject *AddObject(uint16 type, const CVector &pos, const CVector &target, float size,
		uint32 lifeTime, const RslRGBA &color, uint8 remove);
	static CParticleObject *AddObject(tParticleType type, const CVector &pos, const CVector &target, float size,
		uint32 lifeTime, uint8 numEffectCycles, uint8 skipFrames, uint16 creationChance,
		uint8 remove); // only its string is left
	void RemoveObject();
	static void UpdateAll();
	void UpdateClose();
	void UpdateFar();
	static void RemoveAllExpireableParticleObjects();
	static void MoveToList(CParticleObject **from, CParticleObject **to, CParticleObject *obj);
};
extern CParticleObject gPObjectArray[MAX_PARTICLEOBJECTS]; // 428070
class CAudioHydrant {
public:
	int32 AudioEntity;
	CParticleObject *pParticleObject;
	CAudioHydrant() : AudioEntity(-5), pParticleObject(nil) {}
	static bool Add(CParticleObject *particleobject);
	static void Remove(CParticleObject *particleobject);
};
