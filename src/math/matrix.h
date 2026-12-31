// Matrix and quaternion
#pragma once
#include "vector.h"
struct CReference;
class CMatrix {
public:
	union {
		float f[4][4];
		struct {
			float rx, ry, rz, rw; // 0x00
			float fx, fy, fz, fw; // 0x10
			float ux, uy, uz, uw; // 0x20
			float px, py, pz, pw; // 0x30
		};
	};
	RslMatrix *m_attachment; // 0x40
	// Second half of the 64-bit word at 0x40. Bit 32 belongs to the matrix; the entity flags (order as in the Vice City
	// class CEntity) go on at bit 33 without a gap, so the original must have declared them in the same class.
	uint64 m_hasRslMatrix : 1; // bit 32: are we the owner? ok
	uint32 m_type : 3; // bit 33 ok
	uint32 m_status : 5; // bit 36 ok
	bool bUsesCollision : 1; // bit 41
	bool bCollisionProcessed : 1; // bit 42
	bool bIsStatic : 1; // bit 43
	bool bHasContacted : 1; // bit 44
	bool bPedPhysics : 1; // bit 45
	bool bIsStuck : 1; // bit 46
	bool bIsInSafePosition : 1; // bit 47
	bool bUseCollisionRecords : 1; // bit 48
	bool bWasPostponed : 1; // bit 49
	uint32 bExplosionProof : 1; // bit 50
	bool bIsVisible : 1; // bit 51
	bool bHasCollided : 1; // bit 52
	uint32 bRenderScorched : 1; // bit 53
	bool bHasBlip : 1; // bit 54
	bool bIsBIGBuilding : 1; // bit 55
	bool bStreamBIGBuilding : 1; // bit 56
	bool bRenderDamaged : 1; // bit 57
	uint32 bBulletProof : 1; // bit 58
	uint32 bFireProof : 1; // bit 59
	uint32 bCollisionProof : 1; // bit 60
	uint32 bMeleeProof : 1; // bit 61
	uint32 bOnlyDamagedByPlayer : 1; // bit 62
	bool bStreamingDontDelete : 1; // bit 63
	bool bRemoveFromWorld : 1; // 0x48 bit 0
	bool bHasHitWall : 1; // bit 1
	bool bImBeingRendered : 1; // bit 2
	bool bTouchingWater : 1; // bit 3
	bool bIsSubway : 1; // bit 4
	bool bDrawLast : 1; // bit 5
	uint32 bNoBrightHeadLights : 1; // bit 6 ok (CAutomobile::PreRender)
	bool bDoNotRender : 1; // bit 7
	bool bDistanceFade : 1; // bit 8
	bool m_flagE1 : 1; // bit 9
	bool bDontCastShadowsOn : 1; // bit 10
	bool bOffscreen : 1; // bit 11
	bool bIsStaticWaitingForCollision : 1; // bit 12
	bool bDontStream : 1; // bit 13
	bool bUnderwater : 1; // bit 14
	bool bHasPreRenderEffects : 1; // bit 15 ok
	bool bIsTreeModel : 1; // bit 16 ok (name ours: set for 14 model indices, forces bDrawLast)
	bool bUnk17 : 1; // bit 17
	bool bUnk18 : 1; // bit 18
	bool bUnk19 : 1; // bit 19
	CReference *m_pFirstReference; // 0x4C ok

	// Reading a flag through a function gives other code (lhu) than reading it directly (ld and a mask); the original
	// has both
	bool GetUsesCollision() const { return bUsesCollision; }
	bool GetCollisionProcessed() const { return bCollisionProcessed; }
	bool GetHasContacted() const { return bHasContacted; }
	bool GetPedPhysics() const { return bPedPhysics; }
	bool GetIsStuck() const { return bIsStuck; }
	bool GetIsInSafePosition() const { return bIsInSafePosition; }
	void SetUseCollisionRecords(bool value) { bUseCollisionRecords = value; } // name ours
	bool GetUseCollisionRecords() const { return bUseCollisionRecords; }
	bool GetWasPostponed() const { return bWasPostponed; }
	bool GetExplosionProof() const { return bExplosionProof; }
	bool GetIsVisible() const { return bIsVisible; }
	bool GetHasCollided() const { return bHasCollided; }
	bool GetRenderScorched() const { return bRenderScorched; }
	bool GetHasBlip() const { return bHasBlip; }
	bool GetIsBIGBuilding() const { return bIsBIGBuilding; }
	bool GetStreamBIGBuilding() const { return bStreamBIGBuilding; }
	bool GetRenderDamaged() const { return bRenderDamaged; }
	bool GetBulletProof() const { return bBulletProof; }
	bool GetFireProof() const { return bFireProof; }
	bool GetCollisionProof() const { return bCollisionProof; }
	bool GetMeleeProof() const { return bMeleeProof; }
	bool GetOnlyDamagedByPlayer() const { return bOnlyDamagedByPlayer; }
	bool GetStreamingDontDelete() const { return bStreamingDontDelete; }

	CMatrix()
	{
		m_attachment = nil;
		m_hasRslMatrix = false;
	}
	CMatrix(const CMatrix &m);
	CMatrix(RslMatrix *matrix, bool owner = false)
	{
		m_attachment = nil;
		Attach(matrix, owner);
	} // has to stand before Attach: the original calls it here
	CMatrix(float scale)
	{
		m_attachment = nil;
		m_hasRslMatrix = false;
		SetScale(scale);
	}
	~CMatrix()
	{
		if (m_hasRslMatrix && m_attachment)
			RslMatrixDestroy(m_attachment);
	}
	CVector &GetRight() { return *(CVector *)&rx; }
	CVector &GetForward() { return *(CVector *)&fx; }
	CVector &GetUp() { return *(CVector *)&ux; }
	CVector &GetPosition() { return *(CVector *)&px; }
	const CVector &GetPosition() const { return *(const CVector *)&px; }
	void Attach(RslMatrix *matrix, bool owner = false)
	{
		if (m_attachment && m_hasRslMatrix)
			RslMatrixDestroy(m_attachment);
		m_attachment = matrix;
		m_hasRslMatrix = owner;
		Update();
	}
	void AttachRW(RslMatrix *matrix, bool owner = false)
	{
		if (m_attachment && m_hasRslMatrix)
			RslMatrixDestroy(m_attachment);
		m_attachment = matrix;
		m_hasRslMatrix = owner;
		UpdateRW();
	}
	void Detach()
	{
		if (m_attachment && m_hasRslMatrix)
			RslMatrixDestroy(m_attachment);
		m_attachment = nil;
	}
	void Update();
	void UpdateRW();
	CMatrix &operator=(const CMatrix &rhs);
	bool operator==(const CMatrix &rhs) const;
	CMatrix &operator*=(const CMatrix &rhs);
	void SetTranslateOnly(float x, float y, float z);
	void SetTranslateOnly(const CVector &pos) { SetTranslateOnly(pos.x, pos.y, pos.z); }
	void SetTranslate(float x, float y, float z);
	void SetTranslate(const CVector &trans) { SetTranslate(trans.x, trans.y, trans.z); }
	void Translate(float x, float y, float z);
	void Translate(const CVector &trans) { Translate(trans.x, trans.y, trans.z); }
	void SetScale(float s);
	void Scale(float scale);
	void Scale(float sx, float sy, float sz);
	void SetRotateXOnly(float angle);
	void SetRotateYOnly(float angle);
	void SetRotateZOnly(float angle);
	void SetRotateX(float angle);
	void SetRotateY(float angle);
	void SetRotateZ(float angle);
	void SetRotate(float xAngle, float yAngle, float zAngle);
	void Rotate(float x, float y, float z);
	void RotateX(float x);
	void RotateY(float y);
	void RotateZ(float z);
	void Reorthogonalise();
	void SetUnity();
	void ResetOrientation();
	void SetAxes(const CVector &right, const CVector &forward, const CVector &up)
	{ // name ours (CEntity::AlignToGround)
		rx = right.x;
		fx = forward.x;
		ux = up.x;
		ry = right.y;
		fy = forward.y;
		uy = up.y;
		rz = right.z;
		fz = forward.z;
		uz = up.z;
	}
	void SetAxes(const CVector &forward, const CVector &up)
	{
		fx = forward.x;
		ux = up.x;
		fy = forward.y;
		uy = up.y;
		fz = forward.z;
		uz = up.z;
	}
}
#ifdef LCS_64
__attribute__((aligned(16))) // behind the pointer to the virtual table; read as four vectors
#endif
;
CMatrix &Invert(const CMatrix &src, CMatrix &dst);
CMatrix Invert(const CMatrix &matrix);
CMatrix operator*(const CMatrix &m1, const CMatrix &m2);
CVector operator*(const CMatrix &mat, const CVector &vec);
inline CVector
operator*(const CMatrix &mat, const RslV3 &vec)
{
	CVector v;
	v.x = vec.x;
	v.y = vec.y;
	v.z = vec.z;
	return mat * v;
}
CVector Multiply3x3(const CMatrix &m, const CVector &v);
CVector Multiply3x3(const CVector &vec, const CMatrix &mat); // with the inverse rotation

class CQuaternion {
public:
	float x, y, z, w; // 0x00
	CQuaternion() {}
	CQuaternion(float x, float y, float z, float w) { Set(x, y, z, w); }
	void Set(float x, float y, float z, float w); // 0x1415B0
	void Set(CVector *axis, float angle);
	void Get(RslMatrix *matrix);
	void Slerp(const CQuaternion &q1, const CQuaternion &q2, float theta, float invSin, float t);
	void Scale(float scale);
	CQuaternion &operator=(const CQuaternion &q);
	void Invert();
	float MagnitudeSqr() const;
	void Normalise();
	const CQuaternion &operator+=(const CQuaternion &right);
	const CQuaternion &operator-=(const CQuaternion &right);
	void Copy(const CQuaternion &q);
};
inline void
CQuaternion::Set(float x_, float y_, float z_, float w_) // 0x1415B0
{
	x = x_;
	y = y_;
	z = z_;
	w = w_;
}
float DotProduct(const CQuaternion &q1, const CQuaternion &q2);

inline void
CMatrix::SetTranslateOnly(float x, float y, float z) // 0x104568
{
	px = x;
	py = y;
	pz = z;
}
