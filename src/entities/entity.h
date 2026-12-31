// CPlaceable, CEntity and the references to entities. Offsets in comments; "ok" = proven by matching code
#pragma once
#include "matrix.h"
class CEntity;
class CColModel;
class CPlaceable : public CMatrix {
public:
	CPlaceable();
	CMatrix &GetMatrix() { return *this; }
	void SetMatrix(const CMatrix &m)
	{
		GetMatrix() = m;
	} // name ours (CPed::LineUpPedWithCar, CPed::SetPedPositionInCar)
	void SetHeading(float angle);
	void SetRotation(float x, float y, float z); // 2748b0, name ours: the same as SetOrientation, a function of its own
	void SetRotation(const CVector &rotation) { SetRotation(rotation.x, rotation.y, rotation.z); } // name ours
	float GetHeading() { return Atan2(-fx, fy); } // name ours
	void SetOrientation(float x, float y, float z)
	{
		CVector pos = GetPosition();
		SetRotate(x, y, z);
		Translate(pos.x, pos.y, pos.z);
	}
	bool IsWithinArea(float x1, float y1, float x2, float y2);
	bool IsWithinArea(float x1, float y1, float z1, float x2, float y2, float z2);
};

enum eEntityType {
	ENTITY_TYPE_NOTHING,
	ENTITY_TYPE_BUILDING,
	ENTITY_TYPE_VEHICLE,
	ENTITY_TYPE_PED,
	ENTITY_TYPE_OBJECT,
	ENTITY_TYPE_DUMMY,
	ENTITY_TYPE_6
};
enum eVehicleType {
	VEHICLE_TYPE_CAR,
	VEHICLE_TYPE_BOAT,
	VEHICLE_TYPE_TRAIN,
	VEHICLE_TYPE_HELI,
	VEHICLE_TYPE_PLANE,
	VEHICLE_TYPE_BIKE,
	VEHICLE_TYPE_FERRY
};
enum eEntityStatus {
	STATUS_PLAYER,
	STATUS_PLAYER_PLAYBACKFROMBUFFER,
	STATUS_SIMPLE,
	STATUS_PHYSICS,
	STATUS_ABANDONED,
	STATUS_WRECKED,
	STATUS_TRAIN_MOVING,
	STATUS_TRAIN_NOT_MOVING,
	STATUS_FERRY_MOVING,
	STATUS_FERRY_NOT_MOVING,
	STATUS_HELI,
	STATUS_PLANE,
	STATUS_PLAYER_REMOTE,
	STATUS_PLAYER_DISABLED
};

struct CReference {
	CReference *next;
	CEntity **pentity;
}; // size 0x8
class CReferences {
public:
	enum { NUMREFERENCES = 800 };
	static CReference aRefs[NUMREFERENCES];
	static CReference *pEmptyList;
	static void Init();
	static void RemoveReferencesToPlayer();
	static void PruneAllReferencesInWorld();
};

class CEntity : public CPlaceable {
public:
	RslObject *m_rslObject; // 0x50 ok
	uint16 m_scanCode; // 0x54 ok
	uint16 m_randomSeed; // 0x56 ok
	int16 m_modelIndex; // 0x58 ok
	uint8 m_level; // 0x5A
	uint8 m_area; // 0x5B ok (lbu in CStreaming::RemoveBuildingsNotInArea)
	// 0x5C: vtable
	CEntity();
	virtual void Add(); // vtable 0x08
	virtual void Remove(); // 0x10
	virtual ~CEntity(); // 0x18
	virtual bool UpdatesInCutscene() const { return false; } // 0x20
	virtual void SetModelIndex(uint32 id); // 0x28
	virtual void SetModelIndexNoCreate(uint32 id); // 0x30
	virtual void CreateRslObject(); // 0x38
	virtual void DeleteRslObject(); // 0x40
	virtual CRect GetBoundRect(); // 0x48
	virtual void ProcessControl() {} // 0x50
	virtual void ProcessCollision() {} // 0x58
	virtual void ProcessShift() {} // 0x60
	virtual void Teleport(CVector) {} // 0x68
	virtual void PreRender(); // 0x70
	virtual void Render(); // 0x78
	virtual void UpdateAnim(); // 0x80
	virtual bool SetupLighting(); // 0x88
	virtual void RemoveLighting(bool); // 0x90
	virtual void FlagToDestroyWhenNextProcessed() {} // 0x98
	uint32 GetType() const { return m_type; }
	void SetPedPhysics(bool set)
	{
		bPedPhysics = set;
	} // ok, names ours: the constructor of CPed clears and sets these two bits, so the value went through a parameter
	void SetUseCollisionRecords(bool set) { bUseCollisionRecords = set; } // ok
	uint32 GetStatus() const { return m_status; }
	void SetStatus(uint32 status) { m_status = status; }
	bool IsBuilding() { return m_type == ENTITY_TYPE_BUILDING ? true : false; }
	bool IsVehicle() { return m_type == ENTITY_TYPE_VEHICLE ? true : false; }
	bool IsPed() { return m_type == ENTITY_TYPE_PED ? true : false; }
	bool IsObject() { return m_type == ENTITY_TYPE_OBJECT ? true : false; }
	bool IsDummy() { return m_type == ENTITY_TYPE_DUMMY ? true : false; }
	bool Is6() { return m_type == ENTITY_TYPE_6 ? true : false; }
	bool IsPlayerStatus()
	{
		if (m_status == STATUS_PLAYER)
			return true;
		return false;
	}
	bool GetRemoveFromWorld() const { return bRemoveFromWorld; }
	bool GetHasHitWall() const { return bHasHitWall; }
	bool GetImBeingRendered() const { return bImBeingRendered; }
	bool GetTouchingWater() const { return bTouchingWater; }
	bool GetIsSubway() const { return bIsSubway; }
	bool GetDrawLast() const { return bDrawLast; }
	void SetExplosionProof(bool b) { bExplosionProof = b; } // inline, name ours
	bool GetDoNotRender() const { return bDoNotRender; }
	bool GetDistanceFade() const { return bDistanceFade; }
	bool GetOffscreen() const { return bOffscreen; }
	bool IsStatic() const
	{
		if (bIsStatic)
			return true;
		else
			return false;
	} // name ours, one flag only
	bool IsStaticWaitingForCollision() const { return bIsStaticWaitingForCollision ? true : false; } // name ours
	bool GetIsStaticWaitingForCollision() const { return bIsStaticWaitingForCollision; }
	bool GetDontStream() const { return bDontStream; }
	bool GetUnderwater() const { return bUnderwater; }
	bool GetHasPreRenderEffects() const { return bHasPreRenderEffects; }
	bool GetIsStatic() const { return bIsStatic != 0 || bIsStaticWaitingForCollision != 0; }
	void SetIsStatic(bool state) { bIsStatic = state; }
	void SetIsStuck(bool state) { bIsStuck = state; } // name ours
	void SetIsInSafePosition(bool state) { bIsInSafePosition = state; }
	void SetWasPostponed(bool state) { bWasPostponed = state; } // name ours
	void SetHasContacted(bool state) { bHasContacted = state; }
	void SetUsesCollision(bool state) { bUsesCollision = state; }
	void SetCollisionProcessed(bool state) { bCollisionProcessed = state; }
	void SetHasHitWall(bool state) { bHasHitWall = state; }
	void SetOrientation(float x, float y, float z)
	{
		CVector pos = GetPosition();
		SetRotate(x, y, z);
		Translate(pos);
	} // has to be inline: it passes the constants on without a register
	void SetPosition(float x, float y, float z)
	{
		px = x;
		py = y;
		pz = z;
	} // ok: CCrane::SetHookMatrix
	void SetPosition(const CVector &v) { SetTranslateOnly(v.x, v.y, v.z); }
	int32 GetModelIndex() const { return m_modelIndex; }
	CColModel *GetColModel();
	void GetBoundCentre(CVector &out);
	CVector GetBoundCentre();
	float GetBoundRadius();
	void AttachToRslObject(RslObject *obj);
	void DetachFromRslObject();
	void RegisterReference(CEntity **pent);
	void CleanUpOldReference(CEntity **pent);
	void ResolveReferences();
	void PruneReferences();
	bool HasPreRenderEffects();
	void UpdateRslNode();
	void UpdateRslTAnim();
	bool GetIsTouching(CEntity *other);
	bool GetIsTouching(const CVector &center, float radius);
	bool IsVisible();
	bool GetIsOnScreen();
	bool IsEntityOccluded();
	float GetDistanceFromCentreOfMassToBaseOfModel();
	void ModifyMatrixForTreeInWind();
	void PreRenderForGlassWindow();
	void AddSteamsFromGround(CVector *unused);
	void ProcessLightsForEntity();
	void SetupBigBuilding();
};
const CVector &EntityPos(CEntity *entity); // 0x2774B0, position of the entity
inline int32
ModelIndexOf(const CEntity *entity)
{
	return entity->GetModelIndex();
} // name ours
