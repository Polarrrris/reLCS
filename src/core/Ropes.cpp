// CRope, CRopes (0x146fc0-0x147950)
#include "types.h"
#include "ropes.h"
#include "ped.h"
#include "render.h"
#include "camera.h"
#include "timer.h"
#include "streaming.h"
#include "population.h"
#include "animation.h"
#include "modelindices.h"

static uint32 gRopeId = 0; // 3d0310, name ours
CRope CRopes::aRopes[NUMROPES];
static uint16 RopeIndices[64] = { 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13,
	13, 14, 14, 15, 15, 16, 16, 17, 17, 18, 18, 19, 19, 20, 20, 21, 21, 22, 22, 23, 23, 24, 24, 25, 25, 26, 26, 27, 27,
	28, 28, 29, 29, 30, 30, 31, 31, 32 };

void
CRopes::Init()
{
	for (int32 i = 0; i < NUMROPES; i++)
		aRopes[i].m_bActive = false;
}

void
CRopes::Update()
{
	for (int32 i = 0; i < NUMROPES; i++)
		if (aRopes[i].m_bActive)
			aRopes[i].Update();
}

void
CRopes::Render()
{
	for (int32 i = 0; i < NUMROPES; i++)
		if (aRopes[i].m_bActive)
			aRopes[i].Render();
}

bool
CRopes::RegisterRope(uintptr id, CVector pos, bool setUpdateTimer)
{
	int32 i, j;
	for (i = 0; i < NUMROPES; i++) {
		if (aRopes[i].m_bActive && aRopes[i].m_id == id) {
			aRopes[i].m_pos[0] = pos;
			aRopes[i].m_speed[0] = CVector(0.0f, 0.0f, 0.0f);
			aRopes[i].m_bWasRegistered = true;
			return true;
		}
	}
	for (i = 0; i < NUMROPES; i++) {
		if (!aRopes[i].m_bActive) {
			aRopes[i].m_id = id;
			aRopes[i].m_pos[0] = pos;
			aRopes[i].m_speed[0] = CVector(0.0f, 0.0f, 0.0f);
			aRopes[i].m_unk = false;
			aRopes[i].m_bWasRegistered = true;
			if (setUpdateTimer)
				aRopes[i].m_updateTimer = CTimer::GetTimeInMilliseconds() + 20000;
			else
				aRopes[i].m_updateTimer = 0;
			for (j = 1; j < 32; j++) {
				if (j & 1)
					aRopes[i].m_pos[j] = aRopes[i].m_pos[j - 1] + CVector(0.625f, 0.0f, 0.0f);
				else
					aRopes[i].m_pos[j] = aRopes[i].m_pos[j - 1] - CVector(0.625f, 0.0f, 0.0f);
				aRopes[i].m_speed[j] = CVector(0.0f, 0.0f, 0.0f);
			}
			aRopes[i].m_bActive = true;
			return true;
		}
	}
	return false;
}

void
CRopes::SetSpeedOfTopNode(uintptr id, CVector speed)
{
	for (int32 i = 0; i < NUMROPES; i++) {
		if (aRopes[i].m_bActive && aRopes[i].m_id == id) {
			aRopes[i].m_speed[0] = speed;
			return;
		}
	}
}

bool
CRopes::FindCoorsAlongRope(uintptr id, float t, CVector *coors)
{
	for (int32 i = 0; i < NUMROPES; i++) {
		if (aRopes[i].m_bActive && aRopes[i].m_id == id) {
			t = FMax(t, 0.0f);
			t = FMin(t, 0.999f);
			float f = t * 31.0f;
			int32 j = f;
			int32 k = j + 1;
			f -= j;
			*coors = aRopes[i].m_pos[j] * (1.0f - f) + aRopes[i].m_pos[k] * f;
			return true;
		}
	}
	return false;
}

void
CRope::Update()
{
	CVector prevPos;
	if (CTimer::GetTimeStep() <= 0.0f)
		return;
	float step = Pow(0.85f, CTimer::GetTimeStep());
	if (!m_bWasRegistered && CTimer::GetTimeInMilliseconds() > m_updateTimer) {
		m_speed[0].z -= 0.0015f * CTimer::GetTimeStep();
		m_pos[0] += m_speed[0] * CTimer::GetTimeStep();
	}
	for (int32 i = 1; i < 32; i++) {
		prevPos = m_pos[i];
		m_pos[i] += m_speed[i] * CTimer::GetTimeStep() * step;
		m_pos[i].z -= 0.05f * CTimer::GetTimeStep();
		m_pos[i] = m_pos[i - 1] + (m_pos[i] - m_pos[i - 1]) * (0.625f / (m_pos[i] - m_pos[i - 1]).Magnitude());
		m_speed[i] = (m_pos[i] - prevPos) * (1.0f / CTimer::GetTimeStep());
	}
	if (!m_bWasRegistered && m_pos[0].z < 0.0f)
		m_bActive = false;
	m_bWasRegistered = false;
}

void
CRope::Render()
{
	if (!TheCamera.IsSphereVisible(m_pos[16], 20.0f))
		return;
	for (int32 i = 0; i < 32; i++) {
		TempVertexBuffer[i].SetRGBA(GS_COLOUR(128), GS_COLOUR(128), GS_COLOUR(128), GS_COLOUR(100));
		TempVertexBuffer[i].SetPos(m_pos[i].x, m_pos[i].y, m_pos[i].z);
	}
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
	if (Draw3DBegin(TempVertexBuffer, 32, nil, 24)) {
		REPLAY(ReplayKey((uintptr)this);)
		Draw3DIndexedPrimitive(2, RopeIndices, 62);
		REPLAY(ReplayKey(0);)
		Draw3DEnd();
	}
}

bool
CRopes::CreateRopeWithSwatComingDown(CVector pos)
{
	if (!CStreaming::HasModelLoaded(MI_SWAT) || RegisterRope(gRopeId + 100, pos, true) == false)
		return false;
	CCopPed *swat = (CCopPed *)CPopulation::AddPed(PEDTYPE_COP, COP_HELI_SWAT, pos, 0, true);
	swat->bUsesCollision = false;
	swat->m_pRopeEntity = (CEntity *)1;
	swat->m_nRopeID = 100 + gRopeId;
	CAnimManager::BlendAnimation((RslElementGroup *)swat->m_rslObject, ASSOCGRP_STD, ANIM_STD_ABSEIL, 4.0f);
	gRopeId = (gRopeId + 1) & 0xFF;
	return true;
}
