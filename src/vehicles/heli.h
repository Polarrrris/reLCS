// CHeli. Offsets from the constructor (0x253C00) and ProcessControl (0x254518)
#pragma once
#include "vehicle.h"
class CObject;
enum eHeliNodes {
	HELI_CHASSIS = 1,
	HELI_TOPROTOR,
	HELI_BACKROTOR,
	HELI_TAIL,
	HELI_TOPKNOT,
	HELI_SKID_LEFT,
	HELI_SKID_RIGHT,
	NUM_HELI_NODES
};
enum { HELI_RANDOM0, HELI_RANDOM1, HELI_SCRIPT, HELI_CATALINA, NUM_HELIS };
enum { HELI_TYPE_RANDOM, HELI_TYPE_SCRIPT, HELI_TYPE_CATALINA };
enum { HELI_STATUS_HOVER, HELI_STATUS_CHASE_PLAYER, HELI_STATUS_FLY_AWAY, HELI_STATUS_SHOT_DOWN, HELI_STATUS_HOVER2 };
class CHeli : public CVehicle {
public: // size 0x410
	RslNode *m_aHeliNodes[NUM_HELI_NODES]; // 0x350
	uint8 m_heliStatus;  // 0x370
	float m_fSearchLightX;  // 0x374
	float m_fSearchLightY;
	uint32 m_nExplosionTimer; // 0x37C
	float m_fRotation;  // 0x380
	float m_fAngularSpeed;  // 0x384
	float m_fTargetZ;  // 0x388
	float m_fSearchLightIntensity; // 0x38C
	uint8 m_nHeliId;  // 0x390
	uint8 m_heliType;
	uint8 m_pathState;
	uint8 m_numSwat;
	uint8 m_aSwatState[4];  // 0x394
	float m_aSearchLightHistoryX[6]; // 0x398
	float m_aSearchLightHistoryY[6]; // 0x3B0
	uint32 m_nSearchLightTimer; // 0x3C8
	uint32 m_nShootTimer;  // 0x3CC
	uint32 m_nLastShotTime;  // 0x3D0
	uint32 m_nBulletDamage;  // 0x3D4
	float m_fRotorRotation;  // 0x3D8
	float m_fHeliDustZ[8];  // 0x3DC
	uint32 unk_3FC, unk_400;
	uint32 m_nPoliceShoutTimer; // 0x404
	float m_fTargetOffset;  // 0x408
	bool m_bTestRight;  // 0x40C

	static CHeli *pHelis[NUM_HELIS];
	static int16 NumRandomHelis;
	static bool ScriptHeliOn;
	static bool CatalinaHeliOn;
	static uint32 TestForNewRandomHelisTimer;
	static bool CatalinaHasBeenShotDown;

	CHeli(int32 id, uint8 CreatedBy);
	virtual ~CHeli() {}
	virtual void SetModelIndex(uint32 id);
	virtual void ProcessControl();
	virtual void PreRender();
	virtual void Render();
	void PreRenderAlways();
	CObject *SpawnFlyingComponent(int32 component);
	static CVector FindSwatPositionRelativeToHeli(int32 n);
	bool SendDownSwat();
	static void InitHelis();
	static void UpdateHelis();
	static void SpecialHeliPreRender();
	static bool TestRocketCollision(CVector *coors);
	static bool TestBulletCollision(
		CVector *line0, CVector *line1, CVector *bulletPos, int32 damage, uint32 weapon = 0);
	static bool TestSniperCollision(CVector *line0, CVector *line1);
	static void StartCatalinaFlyBy();
	static void RemoveCatalinaHeli();
	static CHeli *FindPointerToCatalinasHeli();
	static void CatalinaTakeOff();
	static void MakeCatalinaHeliFlyAway();
	static bool HasCatalinaBeenShotDown();
	static void ActivateHeli(bool activate);
};
