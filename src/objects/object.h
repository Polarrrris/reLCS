// CObject, CBuilding
#pragma once
#include "physical.h"
enum {
	UNKNOWN_OBJECT,
	GAME_OBJECT,
	MISSION_OBJECT,
	TEMP_OBJECT,
	CUTSCENE_OBJECT,
	CONTROLLED_SUB_OBJECT
}; // ObjectCreatedBy, as in Vice City; 1 ok
enum {
	COLLRESPONSE_NONE,
	COLLRESPONSE_LAMPOST,
	COLLRESPONSE_SMALLBOX,
	COLLRESPONSE_BIGBOX,
	COLLRESPONSE_FENCEPART,
	COLLRESPONSE_UNKNOWN5
}; // m_nSpecialCollisionResponseCases, as in Vice City
enum { // m_nCollisionDamageEffect, as in Vice City; all values from 1 on ok (jump table of CObject::ObjectDamage)
	DAMAGE_EFFECT_NONE,
	DAMAGE_EFFECT_CHANGE_MODEL,
	DAMAGE_EFFECT_SPLIT_MODEL,
	DAMAGE_EFFECT_SMASH_AND_DAMAGE_TRAFFICLIGHTS,
	DAMAGE_EFFECT_SMASH_COMPLETELY = 20,
	DAMAGE_EFFECT_CHANGE_THEN_SMASH,
	DAMAGE_EFFECT_SMASH_CARDBOARD_COMPLETELY = 50,
	DAMAGE_EFFECT_SMASH_YELLOW_TARGET_COMPLETELY = 51,
	DAMAGE_EFFECT_SMASH_WOODENBOX_COMPLETELY = 60,
	DAMAGE_EFFECT_SMASH_TRAFFICCONE_COMPLETELY = 70,
	DAMAGE_EFFECT_SMASH_BARPOST_COMPLETELY = 80,
	DAMAGE_EFFECT_SMASH_NEWSTANDNEW1 = 91,
	DAMAGE_EFFECT_SMASH_NEWSTANDNEW2,
	DAMAGE_EFFECT_SMASH_NEWSTANDNEW3,
	DAMAGE_EFFECT_SMASH_NEWSTANDNEW4,
	DAMAGE_EFFECT_SMASH_NEWSTANDNEW5,
	DAMAGE_EFFECT_SMASH_BLACKBAG = 100,
	DAMAGE_EFFECT_SMASH_VEGPALM = 110,
	DAMAGE_EFFECT_BURST_BEACHBALL = 120,
	DAMAGE_EFFECT_SMASH_BEACHLOUNGE_WOOD = 131,
	DAMAGE_EFFECT_SMASH_BEACHLOUNGE_TOWEL = 132
};
class CDummyObject;
class CObject : public CPhysical {
public:
	static float fDistToNearestTree;
	static uint16 nNoTempObjects; // ok
	CMatrix m_objectMatrix; // 0x150
	float m_fUprootLimit; // 0x1A0
	uint8 ObjectCreatedBy; // 0x1A4 ok
	uint32 bIsPickup : 1;
	uint32 bAmmoCollected : 1;
	uint32 bPickupObjWithMessage : 1;
	uint32 bOutOfStock : 1; // 0x1A5, order as in Vice City; ok
	uint32 bGlassCracked : 1;
	uint32 bGlassBroken : 1;
	uint32 bHasBeenDamaged : 1;
	uint32 bUseVehicleColours : 1;
	uint32 bIsWeapon : 1;
	uint32 bIsStreetLight : 1;
	uint32 : 6; // 0x1A6
	uint8 m_nBonusValue; // 0x1A7
	int8 m_nLastWeaponToDamage; // 0x1A8, name ours: the weapon type of the bullet or fire (CBulletInfo::Update,
								// CWorld::CheckObjectsEffectedByFire)
	uint8 unk_1A9;
	uint16 m_nCostValue; // 0x1AA
	float m_fCollisionDamageMultiplier; // 0x1AC ok
	uint8 m_nCollisionDamageEffect; // 0x1B0
	uint8 m_nSpecialCollisionResponseCases;
	uint8 m_bCameraToAvoidThisObject; // 0x1B2 ok
	uint8 m_nBeachballBounces; // 0x1B3 ok
	uint8 unk_1B4[4];
	uint32 m_nEndOfLifeTime; // 0x1B8 ok
	int16 m_nRefModelIndex;  // 0x1BC ok
	CEntity *m_pCurSurface;  // 0x1C0 ok
	CEntity *m_pCollidingEntity; // 0x1C4
	CEntity *m_attachedTo;  // 0x1C8, name as in CPed
	CVector m_vecAttachOffset; // 0x1D0 ok, name as in CPed
	uint8 m_colour1, m_colour2; // 0x1E0 ok
	static void *operator new(size_t size);
	static void *operator new(size_t size, int32 handle);
	static void operator delete(void *p);
	CObject();
	CObject(int32 mi, bool createRsl);
	CObject(CDummyObject *dummy);
	virtual ~CObject();
	virtual void ProcessControl();
	virtual void Teleport(CVector vecPos);
	virtual void Render();
	virtual bool SetupLighting();
	virtual void RemoveLighting(bool reset);
	void ObjectDamage(float amount, CColPoint *colpoint);
	void RefModelInfo(int32 modelId);
	void Init();
	bool CanBeDeleted();
	CEntity *AttachObjectToEntity(CEntity *entity, CVector offset);
	void DettachObjectFromEntity();
	void PositionAttachedObject();
	static void DeleteAllTempObjects();
	static void DeleteAllMissionObjects();
	static void DeleteAllTempObjectsInArea(CVector point, float radius);
}; // size 0x1F0 ok
bool IsObjectPointerValid(CObject *object);
bool IsObjectPointerValid_NotInWorld(CObject *object);
class CCutsceneObject : public CObject {
public: // size 0x220
	union {
		RslNode *m_pAttachNode;
		int32 m_attachMatrix;
	}; // 0x1F0, name ours: node, or with m_pAttachTo the number of the matrix of its skeleton
	CEntity *m_pAttachTo; // 0x1F4, name ours
	uint8 unk_1F8[8];
	CVector m_vecOffset; // 0x200, name ours; never set here
	CVector m_vecMoved; // 0x210, name ours: sum of the movements of the animation
	CCutsceneObject();
	virtual ~CCutsceneObject();
	virtual bool UpdatesInCutscene() const;
	virtual void SetModelIndex(uint32 id);
	virtual void ProcessControl();
	virtual void PreRender();
	virtual bool SetupLighting();
	virtual void RemoveLighting(bool reset);
	void CreateShadow();
};
class CBuilding : public CEntity {
public:
	static void operator delete(void *p);
	CBuilding();
	virtual ~CBuilding();
	void ReplaceWithNewModel(int32 id);
	virtual bool GetIsATreadable() { return false; }
}; // size 0x60
class CTreadable : public CBuilding {
public:
	static void operator delete(void *p);
	CTreadable();
	virtual ~CTreadable();
	virtual bool GetIsATreadable() { return true; }
}; // size 0x60
class CDummy : public CEntity {
public:
	static void *operator new(size_t size);
	static void operator delete(void *p);
	CDummy();
	virtual ~CDummy();
	virtual void Add();
	virtual void Remove();
	CEntryInfoList &GetEntryInfoList() { return *(CEntryInfoList *)&m_pFirstReference; }
}; // size 0x60; the word of the references (0x4C) is the entry list of the dummies (Add, Remove, IsDummyPointerValid)
class CDummyObject : public CDummy {
public:
	CDummyObject();
	CDummyObject(CObject *obj);
	virtual ~CDummyObject();
};
