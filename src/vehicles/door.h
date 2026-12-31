// CDoor, CTrainDoor
#pragma once
#include "vector.h"
class CVehicle;
enum eDoorState { DOORST_SWINGING, DOORST_OPEN, DOORST_CLOSED }; // OPEN is really the maximum angle, CLOSED the minimum
class CDoor {
public: // size 0x30 ok
	float m_fMaxAngle; // 0x00
	float m_fMinAngle; // 0x04
	int32 m_nDirn; // 0x08 ok
	uint8 m_nAxis; // 0x0C ok
	uint8 m_nDoorState; // 0x0D ok
	float m_fAngle; // 0x10 ok
	float m_fPrevAngle; // 0x14 ok
	float m_fAngVel; // 0x18 ok
	CVector m_vecSpeed; // 0x20 ok
	CDoor() { memset(this, 0, sizeof(*this)); }
	void Init(float minAngle, float maxAngle, int32 dir, uint8 axis)
	{
		m_fMinAngle = minAngle;
		m_fMaxAngle = maxAngle;
		m_nDirn = dir;
		m_nAxis = axis;
	}
	float GetAngle() const { return m_fAngle; }
	uint8 GetAxis() const { return m_nAxis; }
	void Open(float ratio);
	void Process(CVehicle *vehicle);
	float RetAngleWhenClosed();
	float RetAngleWhenOpen();
	float GetAngleOpenRatio();
	bool IsFullyOpen();
	int32 IsClosed();
};
class CTrainDoor {
public: // size 0x1C?
	float m_fClosedPosn; // 0x00
	float m_fOpenPosn; // 0x04
	int32 m_nDirn; // 0x08
	uint8 m_nDoorState; // 0x0C ok
	uint8 m_nAxis; // 0x0D
	float m_fPosn; // 0x10 ok
	float m_fPrevPosn; // 0x14 ok
	int32 unk_18;
	CTrainDoor() { memset(this, 0, sizeof(*this)); }
	void Init(float open, float closed, int32 dir, uint8 axis)
	{
		m_fOpenPosn = open;
		m_fClosedPosn = closed;
		m_nDirn = dir;
		m_nAxis = axis;
	}
	int32 IsClosed();
	bool IsFullyOpen();
	float RetTranslationWhenClosed();
	float RetTranslationWhenOpen();
	void Open(float ratio);
	float GetPosn() const { return m_fPosn; }
};
