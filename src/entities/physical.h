// CPhysical
#pragma once
#include "entity.h"
#include "ptrlist.h"
#include "collision.h"
#define GRAVITY 0.008f
enum { PHYSICAL_MAX_COLLISIONRECORDS = 6 };
class CPhysical : public CEntity {
public:
	int32 m_audioEntityId;
	float m_phys_unused1;
	uint32 m_nLastTimeCollided; // 0x60
	CVector m_vecMoveSpeed, m_vecTurnSpeed, m_vecMoveFriction, m_vecTurnFriction, m_vecMoveSpeedAvg,
		m_vecTurnSpeedAvg; // 0x70
	float m_fMass, m_fTurnMass, m_fForceMultiplier, m_fAirResistance, m_fElasticity, m_fBuoyancy; // 0xD0
	CVector m_vecCentreOfMass; // 0xF0
	CEntryInfoList m_entryInfoList;
	CPtrNode *m_movingListNode; // 0x100
	int8 m_phys_unused2;
	uint8 m_nStaticFrames, m_nCollisionRecords;
	CEntity *m_aCollisionRecords[PHYSICAL_MAX_COLLISIONRECORDS]; // 0x108
	float m_fDistanceTravelled, m_fDamageImpulse;
	CEntity *m_pDamageEntity; // 0x124
	CVector m_vecDamageNormal;
	int16 m_nDamagePieceType; // 0x130
	uint64 bIsHeavy : 1, bAffectedByGravity : 1, bInfiniteMass : 1, m_phy_flagA08 : 1, bIsInWater : 1,
		m_phy_flagA20 : 1, bHitByTrain : 1, bSkipLineCol : 1; // 0x142
	uint64 bIsFrozen : 1, bDontLoadCollision : 1, m_bIsVehicleBeingShifted : 1, bJustCheckCollision : 1;
	int32 unk_144;
	uint8 m_nSurfaceTouched;
	int8 m_nZoneLevel;
	uint8 unk_14A; // 0x144; surface 0x148 (read by the footsteps), zone level 0x149 (CPlayerInfo::Process writes
																				// LEVEL_IGNORE)
	CPhysical();
	~CPhysical();
	void Add();
	void Remove();
	CRect GetBoundRect();
	void ProcessControl();
	void ProcessCollision();
	void ProcessShift();
	virtual void ApplyMoveSpeed();
	virtual void ApplyTurnSpeed();
	virtual int32 ProcessEntityCollision(CEntity *ent, CColPoint *colpoints);
	void RemoveAndAdd();
	void AddToMovingList();
	void RemoveFromMovingList();
	void ApplyMoveForce(float jx, float jy, float jz);
	void ApplyMoveForce(const CVector &j) { ApplyMoveForce(j.x, j.y, j.z); }
	void ApplyTurnForce(float jx, float jy, float jz, float px, float py, float pz);
	void ApplyTurnForce(const CVector &j, const CVector &p) { ApplyTurnForce(j.x, j.y, j.z, p.x, p.y, p.z); }
	void ApplyFrictionMoveForce(float jx, float jy, float jz);
	void ApplyFrictionMoveForce(const CVector &j) { ApplyFrictionMoveForce(j.x, j.y, j.z); }
	void ApplyFrictionTurnForce(float jx, float jy, float jz, float px, float py, float pz);
	void ApplyFrictionTurnForce(const CVector &j, const CVector &p)
	{
		ApplyFrictionTurnForce(j.x, j.y, j.z, p.x, p.y, p.z);
	}
	CEntity *GetDamageEntity() { return m_pDamageEntity; }
	CVector GetSpeed()
	{
		return CrossProduct(m_vecTurnSpeed + m_vecTurnFriction, CVector(0.0f, 0.0f, 0.0f)) + m_vecMoveSpeed +
			m_vecMoveFriction;
	} // CCam::RotCamIfInFrontCar
	CVector GetSpeed(float x, float y, float z)
	{
		return CrossProduct(m_vecTurnSpeed + m_vecTurnFriction, CVector(x, y, z)) + m_vecMoveSpeed + m_vecMoveFriction;
	}
	CVector GetSpeed(const CVector &r) { return GetSpeed(r.x, r.y, r.z); }
	float GetMass(const CVector &pos, const CVector &dir)
	{
		CVector com = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
		return 1.0f / (1.0f / m_fMass + CrossProduct(pos - com, dir).MagnitudeSqr() / m_fTurnMass);
	}
	float GetMassAt(const CVector &pos, const CVector &dir)
	{
		CVector c = CrossProduct(pos, dir);
		return 1.0f / (1.0f / m_fMass + c.MagnitudeSqr() / m_fTurnMass);
	}
	float GetMassAt(const CVector &pos, const CVector &dir, const CVector &com)
	{
		CVector c = CrossProduct(pos - com, dir);
		return 1.0f / (1.0f / m_fMass + c.MagnitudeSqr() / m_fTurnMass);
	}
	float GetMassTweak(const CVector &pos, const CVector &dir, const CVector &com, float t)
	{
		CVector c = CrossProduct(pos - com, dir);
		return 1.0f / (1.0f / (m_fMass * t) + c.MagnitudeSqr() / (m_fTurnMass * t));
	}
	void UnsetIsInSafePosition()
	{
		m_vecMoveSpeed *= -1.0f;
		m_vecTurnSpeed *= -1.0f;
		ApplyTurnSpeed();
		ApplyMoveSpeed();
		m_vecMoveSpeed *= -1.0f;
		m_vecTurnSpeed *= -1.0f;
		bIsInSafePosition = false;
	}
	void SetDamagedPieceRecord(uint16 piece, float impulse, CEntity *entity, CVector dir)
	{
		if (impulse > m_fDamageImpulse) {
			m_nDamagePieceType = piece;
			m_fDamageImpulse = impulse;
			m_pDamageEntity = entity;
			entity->RegisterReference(&m_pDamageEntity);
			m_vecDamageNormal = dir;
		}
	}
	CVector &GetMoveSpeed() { return m_vecMoveSpeed; }
	void SetMoveSpeed(float x, float y, float z)
	{
		m_vecMoveSpeed.x = x;
		m_vecMoveSpeed.y = y;
		m_vecMoveSpeed.z = z;
	}
	void SetTurnSpeed(float x, float y, float z)
	{
		m_vecTurnSpeed.x = x;
		m_vecTurnSpeed.y = y;
		m_vecTurnSpeed.z = z;
	}
	void ApplyGravity();
	void ApplyFriction();
	void ApplyAirResistance();
	bool CheckCollision();
	bool CheckCollision_SimpleCar();
	void AddCollisionRecord_Treadable(CEntity *ent);
	void AddCollisionRecord(CEntity *ent);
	bool GetHasCollidedWith(CEntity *ent);
	void RemoveRefsToEntity(CEntity *ent);
	bool ApplyCollision(CColPoint &colpoint, float &impulse);
	bool ApplyCollision(CPhysical *B, CColPoint &colpoint, float &impulseA, float &impulseB);
	bool ApplyCollisionAlt(CEntity *B, CColPoint &colpoint, float &impulse, CVector &moveSpeed, CVector &turnSpeed);
	bool ApplySpringCollision(
		float springConst, CVector &springDir, CVector &point, float springRatio, float bias, float &impulse);
	bool ApplySpringCollisionAlt(float springConst, CVector &springDir, CVector &point, float springRatio, float bias,
		CVector &forceDir, float &impulse);
	bool ApplySpringDampening(float damping, float limit, CVector &springDir, CVector &point, CVector &speed);
	bool ApplyFriction(float adhesiveLimit, CColPoint &colpoint);
	bool ApplyFriction(CPhysical *B, float adhesiveLimit, CColPoint &colpoint);
	void SendMuliVehicleCollision(CEntity *ent, CColPoint *colpoints, float impulse);
	bool ProcessCollisionSectorList(CPtrList *lists);
	bool ProcessShiftSectorList(CPtrList *lists);
	bool ProcessCollisionSectorList_SimpleCar(CSector *lists);
	static void PlacePhysicalRelativeToOtherPhysical(CPhysical *other, CPhysical *phys, CVector localPos);
	CVector &GetTurnSpeed() { return m_vecTurnSpeed; }
};
