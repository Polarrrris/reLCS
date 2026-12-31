// CScriptPath and CScriptPaths (0x1029a8-0x103328)
#include "scriptpath.h"
#include "object.h"
#include "timer.h"
#include "general.h"

CScriptPath CScriptPaths::aArray[3];

extern "C" int sprintf(char *buf, const char *format, ...);

void
CScriptPaths::Init()
{
	for (int32 i = 0; i < 3; i++)
		aArray[i].Clear();
}

void
CScriptPaths::Update()
{
	for (int32 i = 0; i < 3; i++)
		aArray[i].Update();
}

void
CScriptPath::Clear()
{
	if (m_pNode)
		delete[] m_pNode;
	m_pNode = nil;
	m_numNodes = 0;
	for (int32 i = 0; i < 6; i++)
		m_pObjects[i] = nil;
	m_state = SCRIPT_PATH_DISABLED;
}

// The nodes are not loaded here: LCS builds the file name and does nothing with it
void
CScriptPath::InitialiseOne(int32 numNodes, float length)
{
	char dest[32];
	sprintf(dest, "data\\paths\\spath%d.dat", numNodes);
	m_fSpeed = 1.0f;
	m_fPosition = 0.0f;
	m_fObjectLength = length;
	m_state = SCRIPT_PATH_INITIALIZED;
}

void
CScriptPath::SetObjectToControl(CObject *pObj)
{
	int32 i = 0;
	while (i < 6 && m_pObjects[i])
		i++;
	m_pObjects[i] = pObj;
	pObj->RegisterReference((CEntity **)&m_pObjects[i]);
	pObj->m_phy_flagA08 = false;
	m_state = SCRIPT_PATH_ACTIVE;
}

void
CScriptPath::Update()
{
	if (m_state != SCRIPT_PATH_ACTIVE)
		return;

	m_fPosition += CTimer::GetTimeStep() * m_fSpeed / 50.0f;
	m_fPosition = MaxOp(MinOp(m_fPosition, m_fTotalLength), 0.0f);

	if (m_pObjects[0] || m_pObjects[1] || m_pObjects[2] || m_pObjects[3] || m_pObjects[4] || m_pObjects[5]) {
		CVector pos1, pos2;
		FindCoorsFromDistanceOnPath(MaxOp(m_fPosition - m_fObjectLength / 2.0f, 0.0f), &pos1.x, &pos1.y, &pos1.z);
		FindCoorsFromDistanceOnPath(
			MinOp(m_fPosition + m_fObjectLength / 2.0f, m_fTotalLength), &pos2.x, &pos2.y, &pos2.z);

		CVector newUp, newForward, newRight;
		newForward = pos2 - pos1;
		newForward.Normalise();
		newUp = CVector(0.0f, 0.0f, 1.0f);
		newRight = CrossProduct(newForward, newUp);
		newRight.Normalise();
		newUp = CrossProduct(newRight, newForward);

		for (int32 i = 0; i < 6; i++) {
			if (m_pObjects[i]) {
				CMatrix prevMat(*m_pObjects[i]);
				CVector newMoveSpeed, newTurnSpeed, prevPosition;
				prevPosition = m_pObjects[i]->GetPosition();

				m_pObjects[i]->SetPosition((pos1 + pos2) * 0.5f);
				m_pObjects[i]->rx = newRight.x;
				m_pObjects[i]->ry = newRight.y;
				m_pObjects[i]->rz = newRight.z;
				m_pObjects[i]->ux = newUp.x;
				m_pObjects[i]->uy = newUp.y;
				m_pObjects[i]->uz = newUp.z;
				m_pObjects[i]->fx = newForward.x;
				m_pObjects[i]->fy = newForward.y;
				m_pObjects[i]->fz = newForward.z;
				m_pObjects[i]->UpdateRW();
				m_pObjects[i]->UpdateRslNode();

				if (m_pObjects[i]->bIsBIGBuilding == 0 && prevPosition != m_pObjects[i]->GetPosition())
					m_pObjects[i]->RemoveAndAdd();

				m_pObjects[i]->UpdateRW();
				m_pObjects[i]->UpdateRslNode();

				newMoveSpeed = CVector(
					m_pObjects[i]->px - prevMat.px, m_pObjects[i]->py - prevMat.py, m_pObjects[i]->pz - prevMat.pz);
				newMoveSpeed *= 1.0f / CTimer::GetTimeStep();
				m_pObjects[i]->m_vecMoveSpeed = newMoveSpeed;

				float heading = Atan2(-m_pObjects[i]->GetForward().x, m_pObjects[i]->GetForward().y);
				float deltaAngle =
					CGeneral::LimitRadianAngle(heading - Atan2(-prevMat.GetForward().x, prevMat.GetForward().y));
				float turnSpeed = deltaAngle / CTimer::GetTimeStep();

				newTurnSpeed.x = 0.0f;
				newTurnSpeed.y = 0.0f;
				newTurnSpeed.z = turnSpeed;
				m_pObjects[i]->m_vecTurnSpeed = newTurnSpeed;
				m_pObjects[i]->m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
				m_pObjects[i]->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
			}
		}
	}
}

void
CScriptPath::FindCoorsFromDistanceOnPath(float t, float *pX, float *pY, float *pZ)
{
	int32 i = 0;
	while (m_pNode[i + 1].t < t) {
		i++;
		if (i == m_numNodes - 1) {
			// do not go beyond the last node
			*pX = m_pNode[m_numNodes - 1].x;
			*pY = m_pNode[m_numNodes - 1].y;
			*pZ = m_pNode[m_numNodes - 1].z;
			return;
		}
	}
	float f = (t - m_pNode[i].t) / (m_pNode[i + 1].t - m_pNode[i].t);
	*pX = f * m_pNode[i + 1].x + (1.0f - f) * m_pNode[i].x;
	*pY = f * m_pNode[i + 1].y + (1.0f - f) * m_pNode[i].y;
	*pZ = f * m_pNode[i + 1].z + (1.0f - f) * m_pNode[i].z;
}
