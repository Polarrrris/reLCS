#include "door.h"
#include "vehicle.h"

void
CDoor::Process(CVehicle *vehicle)
{
	CVector offset;
	if (vehicle->m_vehType == VEHICLE_TYPE_BOAT)
		offset = CVector(0.0f, -1.0f, 1.0f);
	else
		offset = CVector(1.0f, 0.0f, 0.0f);

	CVector speed = vehicle->GetSpeed(offset);
	CVector speedDiff = speed - m_vecSpeed;
	CMatrix matrix(*vehicle);
	speedDiff = Multiply3x3(speedDiff, matrix); // into the space of the vehicle
	float fSpeedDiff;
	switch (m_nAxis) {
	case 2:
		if (m_nDirn)
			fSpeedDiff = -(speedDiff.y + speedDiff.x);
		else
			fSpeedDiff = speedDiff.y - speedDiff.x;
		break;
	case 0:
		if (m_nDirn)
			fSpeedDiff = speedDiff.z + speedDiff.y;
		else
			fSpeedDiff = -speedDiff.z - speedDiff.y;
		break;
	}
	if (fSpeedDiff > 0.2f)
		fSpeedDiff = 0.2f;
	else if (fSpeedDiff < -0.2f)
		fSpeedDiff = -0.2f;
	if (Abs(fSpeedDiff) > 0.002f)
		m_fAngVel += fSpeedDiff;
	if (vehicle->m_vehType == VEHICLE_TYPE_BOAT)
		m_fAngVel *= 0.98f;
	else
		m_fAngVel *= 0.945f;
	if (m_fAngVel > 0.3f)
		m_fAngVel = 0.3f;
	else if (m_fAngVel < -0.3f)
		m_fAngVel = -0.3f;

	m_fAngle += m_fAngVel;
	m_nDoorState = DOORST_SWINGING;
	if (m_fAngle > m_fMaxAngle) {
		m_fAngle = m_fMaxAngle;
		m_fAngVel *= -0.8f;
		m_nDoorState = DOORST_OPEN;
	}
	if (m_fAngle < m_fMinAngle) {
		m_fAngle = m_fMinAngle;
		m_fAngVel *= -0.8f;
		m_nDoorState = DOORST_CLOSED;
	}
	m_vecSpeed = speed;
}

void
CDoor::Open(float ratio)
{
	m_fPrevAngle = m_fAngle;
	float open;
	if (Abs(m_fMaxAngle) < Abs(m_fMinAngle))
		open = m_fMinAngle;
	else
		open = m_fMaxAngle;
	if (ratio < 1.0f) {
		m_fAngle = open * ratio;
		if (m_fAngle == 0.0f)
			m_fAngVel = 0.0f;
	} else {
		m_nDoorState = DOORST_OPEN;
		m_fAngle = open;
	}
}

float
CDoor::GetAngleOpenRatio()
{
	float open;
	if (Abs(m_fMaxAngle) < Abs(m_fMinAngle))
		open = m_fMinAngle;
	else
		open = m_fMaxAngle;
	float ratio = 0.0f;
	if (open != 0.0f)
		ratio = m_fAngle / open;
	return ratio;
}

float
CDoor::RetAngleWhenClosed()
{
	if (Abs(m_fMaxAngle) < Abs(m_fMinAngle))
		return m_fMaxAngle;
	return m_fMinAngle;
}

float
CDoor::RetAngleWhenOpen()
{
	if (Abs(m_fMaxAngle) < Abs(m_fMinAngle))
		return m_fMinAngle;
	return m_fMaxAngle;
}

int32
CDoor::IsClosed()
{
	float angle = m_fAngle;
	return angle == RetAngleWhenClosed();
}
bool
CDoor::IsFullyOpen()
{
	return Abs(m_fAngle) >= Abs(RetAngleWhenOpen()) - 0.5f;
}

int32
CTrainDoor::IsClosed()
{
	float posn = m_fPosn;
	return posn == RetTranslationWhenClosed();
}
bool
CTrainDoor::IsFullyOpen()
{
	return Abs(m_fPosn) >= Abs(RetTranslationWhenOpen()) - 0.5f;
}

float
CTrainDoor::RetTranslationWhenClosed()
{
	if (Abs(m_fClosedPosn) < Abs(m_fOpenPosn))
		return m_fClosedPosn;
	return m_fOpenPosn;
}

float
CTrainDoor::RetTranslationWhenOpen()
{
	if (Abs(m_fClosedPosn) < Abs(m_fOpenPosn))
		return m_fOpenPosn;
	return m_fClosedPosn;
}

void
CTrainDoor::Open(float ratio)
{
	m_fPrevPosn = m_fPosn;
	float open;
	if (Abs(m_fClosedPosn) < Abs(m_fOpenPosn))
		open = m_fOpenPosn;
	else
		open = m_fClosedPosn;
	if (ratio < 1.0f)
		m_fPosn = open * ratio;
	else {
		m_nDoorState = DOORST_OPEN;
		m_fPosn = open;
	}
}
