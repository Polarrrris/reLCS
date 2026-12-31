// CPlane, LCS (PS2)
#include "illegalcopy.h"
#include "vehicle.h"
#include "plane.h"
#include "handling.h"
#include "ped.h"
#include "playerinfo.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "pools.h"
#include "camera.h"
#include "coronas.h"
#include "explosion.h"
#include "particle.h"
#include "streaming.h"
#include "dmaudio.h"
#include "modelindices.h"
#include "heap.h"
#include "render.h"
#include "game.h"
enum { PLANE_POS_LIGHT_LEFT, PLANE_POS_LIGHT_RIGHT, PLANE_POS_LIGHT_TAIL };
#define MEMID_WORLD 2

CPlaneData *CPlane::mspInst = nil;

CPlane::CPlane(int32 id, uint8 CreatedBy) : CVehicle(CreatedBy)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(id);
	m_vehType = VEHICLE_TYPE_PLANE;
	pHandling = pmod_HandlingManager->GetHandlingData((tVehicleType)(uint8)mi->m_handlingId);
	SetModelIndex(id);

	m_fMass = 100000000.0f;
	m_fTurnMass = 100000000.0f;
	m_fAirResistance = 0.9994f;
	m_fElasticity = 0.05f;

	bInfiniteMass = true;
	SetUsesCollision(true);
	m_phy_flagA08 = true;
	m_bHasBeenHit = false;
	SetStatus(STATUS_PLANE);
	m_level = 0;
}

CPlane::~CPlane()
{
	DebugPrintf("cplane destructor\n");
	DeleteRslObject();
}

void
CPlane::SetModelIndex(uint32 id)
{
	DebugPrintf("cplane set model index\n");
	CVehicle::SetModelIndex(id);
}

void
CPlane::DeleteRslObject()
{
	if (m_rslObject && RslObjectGetType(m_rslObject) == rslELEMENT) {
		Detach();
		if (RslObjectGetType(m_rslObject) == rslELEMENT) { // useless check
			RslNode *node = RslElementGetNode((RslElement *)m_rslObject);
			RslElementDestroy((RslElement *)m_rslObject);
			RslNodeDestroy(node);
		}
		m_rslObject = nil;
	}
	CEntity::DeleteRslObject();
}

void
CPlane::PreRender()
{
	CVehicle::PreRender();

	CVector lightPos, lightL, lightR, lookVector, pos;

	lookVector = GetPosition() - TheCamera.GetPosition();
	float camDist = lookVector.Magnitude();
	if (camDist != 0.0f)
		lookVector *= 1.0f / camDist;
	else
		lookVector = CVector(1.0f, 0.0f, 0.0f);
	float behindness = DotProduct(lookVector, GetForward());

	// Wing lights
	if (behindness < 0.0f) {
		// in front of plane
		lightPos = GetModelInfo()->m_positions[PLANE_POS_LIGHT_RIGHT];
		lightR = GetMatrix() * lightPos;
		lightL = lightR;
		lightL -= GetRight() * (2.0f * lightPos.x);

		float intensity = -behindness * 0.6f + 0.4f;
		float size = -behindness + 1.0f;

		if (behindness < -0.9f && camDist < 50.0f) {
			// directly in front
			CCoronas::RegisterCorona((uintptr)this + 10, 255 * intensity, 255 * intensity, 255 * intensity, 255, lightL,
				size, 240.0f, CCoronas::TYPE_NORMAL, CCoronas::FLARE_HEADLIGHTS, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
			CCoronas::RegisterCorona((uintptr)this + 11, 255 * intensity, 255 * intensity, 255 * intensity, 255, lightR,
				size, 240.0f, CCoronas::TYPE_NORMAL, CCoronas::FLARE_HEADLIGHTS, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
		} else {
			CCoronas::RegisterCorona((uintptr)this + 10, 255 * intensity, 255 * intensity, 255 * intensity, 255, lightL,
				size, 240.0f, CCoronas::TYPE_NORMAL, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
			CCoronas::RegisterCorona((uintptr)this + 11, 255 * intensity, 255 * intensity, 255 * intensity, 255, lightR,
				size, 240.0f, CCoronas::TYPE_NORMAL, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
		}
	}

	// Tail light
	if (CTimer::GetTimeInMilliseconds() & 0x200) {
		lightPos = GetModelInfo()->m_positions[PLANE_POS_LIGHT_TAIL];
		pos = GetMatrix() * lightPos;

		CCoronas::RegisterCorona((uintptr)this + 12, 255, 0, 0, 255, pos, 1.0f, 120.0f, CCoronas::TYPE_NORMAL,
			CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
	}
}

void
CPlane::Render()
{
	m_bRendered = true;
	if (!CCutsceneMgr::IsRunning())
		CEntity::Render();
}

void
CPlane::RenderAllRemaning()
{
	for (int32 i = 0; i < 3; i++) {
		if (mspInst->apPlanes[i]) {
			if (!mspInst->apPlanes[i]->m_bRendered)
				mspInst->apPlanes[i]->Render();
			mspInst->apPlanes[i]->m_bRendered = false;
		}
	}
}

void
CPlane::Init(CPlaneData *data)
{
	mspInst = data;
}

void
CPlane::InitPlanes()
{
	DebugPrintf("init planes\n");
	if (mspInst == nil)
		Init(nil);
	for (int32 i = 0; i < 3; i++)
		mspInst->apPlanes[i] = nil;

	CStreaming::LoadAllRequestedModels(false);
	CStreaming::RequestModel(MI_AIRTRAIN, 0);
	CStreaming::LoadAllRequestedModels(false);

	for (int32 i = 0; i < 3; i++) {
		CPlane *plane = new CPlane(MI_AIRTRAIN, PERMANENT_VEHICLE);
		plane->SetTranslate(0.0f, 0.0f, 0.0f);
		plane->SetStatus(STATUS_ABANDONED);
		plane->bIsLocked = true;
		plane->m_nPlaneId = i;
		plane->m_nCurPathNode = 0;
		CWorld::Add(plane);
		mspInst->apPlanes[i] = plane;
	}
}

void
CPlane::UpdatePlanes()
{
	int32 i, j;
	uint32 time;
	float t, deltaT;

	// Jumbo jets
	for (i = 0; i < 3; i++) {
		time = CTimer::GetTimeInMilliseconds() + i * (0x80000 / 3);
		t = (float)(time & 0x7FFFF) * (mspInst->TotalDurationOfFlightPath / 0x80000);
		// find current frame
		for (j = 0; t > mspInst->aPlaneLineBits[j + 1].time; j++)
			;

		mspInst->OldPlanePathPosition[i] = mspInst->PlanePathPosition[i];
		switch (mspInst->aPlaneLineBits[j].type) {
		case 0: // standing still
			mspInst->PlanePathPosition[i] = mspInst->aPlaneLineBits[j].position;
			mspInst->PlanePathSpeed[i] = 0.0f;
			break;
		case 1: // moving with constant speed
			t -= mspInst->aPlaneLineBits[j].time; // moving with constant speed
			mspInst->PlanePathPosition[i] = mspInst->aPlaneLineBits[j].position + mspInst->aPlaneLineBits[j].speed * t;
			mspInst->PlanePathSpeed[i] =
				mspInst->aPlaneLineBits[j].speed * (mspInst->TotalDurationOfFlightPath * (1000.0f / 0x80000));
			break;
		case 2: // accelerating/braking
			deltaT = t -= mspInst->aPlaneLineBits[j].time;
			mspInst->PlanePathPosition[i] = mspInst->aPlaneLineBits[j].position +
				mspInst->aPlaneLineBits[j].speed * deltaT + mspInst->aPlaneLineBits[j].acceleration * deltaT * deltaT;
			mspInst->PlanePathSpeed[i] =
				(mspInst->aPlaneLineBits[j].speed + 2.0f * mspInst->aPlaneLineBits[j].acceleration * deltaT) *
				(mspInst->TotalDurationOfFlightPath * (1000.0f / 0x80000));
			break;
		}
	}
}

void
CPlane::ProcessControl()
{
	float roll;
	float position;
	float totalLengthOfFlightPath;
	CPlaneNode *pathNodes;
	float planePathSpeed;
	uint32 numPathNodes;
	CVector fwd, up, right, fwd2;

	if (CEntity::GetModelIndex() == MI_AIRTRAIN) {
		if (GetPosition().z > 100.0f)
			CPlaneTrails::RegisterPoint(GetPosition(), m_nPlaneId);
	} else if (CEntity::GetModelIndex() == MI_DEADDODO)
		CPlaneBanners::RegisterPoint(GetPosition(), m_nPlaneId);

	// Explosion
	uint32 frm;
	if (m_bHasBeenHit) {
		//! @bug since this is all based on frames, you can skip the explosion processing when you go into the menu
		if (CEntity::GetModelIndex() == MI_AIRTRAIN) {
			frm = CTimer::GetFrameCounter() - m_nFrameWhenHit;
			if (frm == 20) {
				static uint8 nFrameGen;

				CExplosion::AddExplosion(nil, FindPlayerPed(), EXPLOSION_HELI, GetMatrix() * CVector(0.0f, 0.0f, 0.0f),
					0, true, true, false);

				CRGBAValue colors[8];
				colors[0].rgba = CRGBA(0, 0, 0, 255);
				colors[1].rgba = CRGBA(224, 230, 238, 255);
				colors[2].rgba = CRGBA(224, 230, 238, 255);
				colors[3].rgba = CRGBA(0, 0, 0, 255);
				colors[4].rgba = CRGBA(224, 230, 238, 255);
				colors[5].rgba = CRGBA(0, 0, 0, 255);
				colors[6].rgba = CRGBA(0, 0, 0, 255);
				colors[7].rgba = CRGBA(224, 230, 238, 255);

				CVector pos = GetMatrix() * CVector(0.0f, 0.0f, 0.0f);
				CVector dir;
				for (int32 i = 0; i < 40; i++) {
					dir.x = CGeneral::GetRandomNumberInRange(-2.0f, 2.0f);
					dir.y = CGeneral::GetRandomNumberInRange(-2.0f, 2.0f);
					dir.z = CGeneral::GetRandomNumberInRange(0.0f, 2.0f);
					int rotSpeed = CGeneral::GetRandomNumberInRange(10, 30);
					if (CGeneral::GetRandomNumber() & 1)
						rotSpeed = -rotSpeed;
					int f = ++nFrameGen & 3;
					CParticle::AddParticle(PARTICLE_HELI_DEBRIS, pos, dir, nil,
						CGeneral::GetRandomNumberInRange(0.1f, 1.0f), colors[nFrameGen & 7].rgba, rotSpeed, 0, f, 0);
				}
			}
			if (frm >= 40 && frm <= 80 && frm & 1) {
				CExplosion::AddExplosion(nil, FindPlayerPed(), EXPLOSION_HELI,
					GetMatrix() *
						CVector(((CGeneral::GetRandomNumber() & 0x3F) - 32) * 0.2f, (float)(frm - 40),
							((CGeneral::GetRandomNumber() & 0x3F) - 32) * 0.2f),
					0, true, true, false);
			}
			if (frm == 60)
				bRenderScorched = true;
			if (frm == 82) {
				TheCamera.SetFadeColour(255, 255, 255);
				TheCamera.Fade(0.0f, FADE_OUT);
				TheCamera.ProcessFade();
				TheCamera.Fade(1.0f, FADE_IN);
				FlagToDestroyWhenNextProcessed();
			}
		} else {
			frm = CTimer::GetFrameCounter() - m_nFrameWhenHit;
			if (frm == 20) {
				static uint8 nFrameGen;

				CExplosion::AddExplosion(nil, FindPlayerPed(), EXPLOSION_HELI, GetMatrix() * CVector(0.0f, 0.0f, 0.0f),
					0, true, true, false);

				CRGBAValue colors[8];
				colors[0].rgba = CRGBA(0, 0, 0, 255);
				colors[1].rgba = CRGBA(224, 230, 238, 255);
				colors[2].rgba = CRGBA(224, 230, 238, 255);
				colors[3].rgba = CRGBA(0, 0, 0, 255);
				colors[4].rgba = CRGBA(252, 66, 66, 255);
				colors[5].rgba = CRGBA(0, 0, 0, 255);
				colors[6].rgba = CRGBA(0, 0, 0, 255);
				colors[7].rgba = CRGBA(252, 66, 66, 255);

				CVector pos = GetMatrix() * CVector(0.0f, 0.0f, 0.0f);
				CVector dir;
				for (int32 i = 0; i < 40; i++) {
					dir.x = CGeneral::GetRandomNumberInRange(-2.0f, 2.0f);
					dir.y = CGeneral::GetRandomNumberInRange(-2.0f, 2.0f);
					dir.z = CGeneral::GetRandomNumberInRange(0.0f, 2.0f);
					int rotSpeed = CGeneral::GetRandomNumberInRange(10, 30);
					if (CGeneral::GetRandomNumber() & 1)
						rotSpeed = -rotSpeed;
					int f = ++nFrameGen & 3;
					CParticle::AddParticle(PARTICLE_HELI_DEBRIS, pos, dir, nil,
						CGeneral::GetRandomNumberInRange(0.1f, 1.0f), colors[nFrameGen & 7].rgba, rotSpeed, 0, f, 0);
				}
			}
			if (frm >= 40 && frm <= 60 && frm & 1) {
				CExplosion::AddExplosion(nil, FindPlayerPed(), EXPLOSION_HELI,
					GetMatrix() *
						CVector(((CGeneral::GetRandomNumber() & 0x3F) - 32) * 0.1f, (float)(frm - 40) * 0.3f,
							((CGeneral::GetRandomNumber() & 0x3F) - 32) * 0.1f),
					0, true, true, false);
			}
			if (frm == 30)
				bRenderScorched = true;
			if (frm == 62) {
				TheCamera.SetFadeColour(200, 200, 200);
				TheCamera.Fade(0.0f, FADE_OUT);
				TheCamera.ProcessFade();
				TheCamera.Fade(1.0f, FADE_IN);
				FlagToDestroyWhenNextProcessed();
			}
		}
	}

	float pos1, pos2;
	float dist, f;
	int nextTrackNode, curPathNodeFront;
	float posRearX, posRearY, posRearZ;
	float posFrontX, posFrontY, posFrontZ;
	float posFront2X, posFront2Y, posFront2Z;
	// Update plane position and speed
	if (CEntity::GetModelIndex() == MI_AIRTRAIN || !m_isFarAway ||
		((m_randomSeed + CTimer::GetFrameCounter()) & 7) == 0)
		if (CEntity::GetModelIndex() == MI_AIRTRAIN) {
			position = mspInst->PlanePathPosition[m_nPlaneId];
			position -= 30.0f;
			if (position < 0.0f)
				position += mspInst->TotalLengthOfFlightPath;
			float pathPosition = position + 30.0f;

			float pitch = 0.0f;
			float distSinceTakeOff = pathPosition - mspInst->TakeOffPoint;
			if (distSinceTakeOff <= 0.0f && distSinceTakeOff > -70.0f) {
				// shortly before take off
				pitch = 1.0f - distSinceTakeOff / -70.0f;
			} else if (distSinceTakeOff >= 0.0f && distSinceTakeOff < 100.0f) {
				// shortly after take off
				pitch = 1.0f - distSinceTakeOff / 100.0f;
			}

			float distSinceLanding = pathPosition - mspInst->LandingPoint;
			if (distSinceLanding <= 0.0f && distSinceLanding > -200.0f) {
				// shortly before landing
				pitch = 1.0f - distSinceLanding / -200.0f;
			} else if (distSinceLanding >= 0.0f && distSinceLanding < 70.0f) {
				// shortly after landing
				pitch = 1.0f - distSinceLanding / 70.0f;
			}

			// Advance current node to appropriate position
			nextTrackNode = m_nCurPathNode + 1;
			pos1 = mspInst->pPathNodes[m_nCurPathNode].t;
			if (nextTrackNode >= mspInst->NumPathNodes) {
				nextTrackNode = 0;
				pos2 = mspInst->TotalLengthOfFlightPath;
			} else
				pos2 = mspInst->pPathNodes[nextTrackNode].t;
			while (position < pos1 || position > pos2) {
				m_nCurPathNode = (m_nCurPathNode + 1) % mspInst->NumPathNodes;
				nextTrackNode = m_nCurPathNode + 1;
				pos1 = mspInst->pPathNodes[m_nCurPathNode].t;
				if (nextTrackNode >= mspInst->NumPathNodes) {
					nextTrackNode = 0;
					pos2 = mspInst->TotalLengthOfFlightPath;
				} else
					pos2 = mspInst->pPathNodes[nextTrackNode].t;
			}
			bool bothOnGround =
				mspInst->pPathNodes[m_nCurPathNode].bOnGround && mspInst->pPathNodes[nextTrackNode].bOnGround;
			if (mspInst->PlanePathPosition[m_nPlaneId] >= mspInst->LandingPoint &&
				mspInst->OldPlanePathPosition[m_nPlaneId] < mspInst->LandingPoint)
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_PLANE_ON_GROUND, 0.0f);
			dist = mspInst->pPathNodes[nextTrackNode].t - mspInst->pPathNodes[m_nCurPathNode].t;
			if (dist < 0.0f)
				dist += mspInst->TotalLengthOfFlightPath;
			f = (position - mspInst->pPathNodes[m_nCurPathNode].t) / dist;
			posRearX = mspInst->pPathNodes[nextTrackNode].x * f + mspInst->pPathNodes[m_nCurPathNode].x * (1.0f - f);
			posRearY = mspInst->pPathNodes[nextTrackNode].y * f + mspInst->pPathNodes[m_nCurPathNode].y * (1.0f - f);
			posRearZ = mspInst->pPathNodes[nextTrackNode].z * f + mspInst->pPathNodes[m_nCurPathNode].z * (1.0f - f);

			// Same for the front
			position += 60.0f;
			if (position > mspInst->TotalLengthOfFlightPath)
				position -= mspInst->TotalLengthOfFlightPath;
			curPathNodeFront = m_nCurPathNode;
			nextTrackNode = curPathNodeFront + 1;
			pos1 = mspInst->pPathNodes[curPathNodeFront].t;
			if (nextTrackNode >= mspInst->NumPathNodes) {
				nextTrackNode = 0;
				pos2 = mspInst->TotalLengthOfFlightPath;
			} else
				pos2 = mspInst->pPathNodes[nextTrackNode].t;
			while (position < pos1 || position > pos2) {
				curPathNodeFront = (curPathNodeFront + 1) % mspInst->NumPathNodes;
				nextTrackNode = curPathNodeFront + 1;
				pos1 = mspInst->pPathNodes[curPathNodeFront].t;
				if (nextTrackNode >= mspInst->NumPathNodes) {
					nextTrackNode = 0;
					pos2 = mspInst->TotalLengthOfFlightPath;
				} else
					pos2 = mspInst->pPathNodes[nextTrackNode].t;
			}
			dist = mspInst->pPathNodes[nextTrackNode].t - mspInst->pPathNodes[curPathNodeFront].t;
			if (dist < 0.0f)
				dist += mspInst->TotalLengthOfFlightPath;
			f = (position - mspInst->pPathNodes[curPathNodeFront].t) / dist;
			posFrontX = mspInst->pPathNodes[nextTrackNode].x * f + mspInst->pPathNodes[curPathNodeFront].x * (1.0f - f);
			posFrontY = mspInst->pPathNodes[nextTrackNode].y * f + mspInst->pPathNodes[curPathNodeFront].y * (1.0f - f);
			posFrontZ = mspInst->pPathNodes[nextTrackNode].z * f + mspInst->pPathNodes[curPathNodeFront].z * (1.0f - f);

			// And for another point 60 units in front of the plane, used to calculate roll
			position += 60.0f;
			if (position > mspInst->TotalLengthOfFlightPath)
				position -= mspInst->TotalLengthOfFlightPath;
			curPathNodeFront = m_nCurPathNode;
			nextTrackNode = curPathNodeFront + 1;
			pos1 = mspInst->pPathNodes[curPathNodeFront].t;
			if (nextTrackNode >= mspInst->NumPathNodes) {
				nextTrackNode = 0;
				pos2 = mspInst->TotalLengthOfFlightPath;
			} else
				pos2 = mspInst->pPathNodes[nextTrackNode].t;
			while (position < pos1 || position > pos2) {
				curPathNodeFront = (curPathNodeFront + 1) % mspInst->NumPathNodes;
				nextTrackNode = curPathNodeFront + 1;
				pos1 = mspInst->pPathNodes[curPathNodeFront].t;
				if (nextTrackNode >= mspInst->NumPathNodes) {
					nextTrackNode = 0;
					pos2 = mspInst->TotalLengthOfFlightPath;
				} else
					pos2 = mspInst->pPathNodes[nextTrackNode].t;
			}
			dist = mspInst->pPathNodes[nextTrackNode].t - mspInst->pPathNodes[curPathNodeFront].t;
			if (dist < 0.0f)
				dist += mspInst->TotalLengthOfFlightPath;
			f = (position - mspInst->pPathNodes[curPathNodeFront].t) / dist;
			posFront2X =
				mspInst->pPathNodes[nextTrackNode].x * f + mspInst->pPathNodes[curPathNodeFront].x * (1.0f - f);
			posFront2Y =
				mspInst->pPathNodes[nextTrackNode].y * f + mspInst->pPathNodes[curPathNodeFront].y * (1.0f - f);
			posFront2Z =
				mspInst->pPathNodes[nextTrackNode].z * f + mspInst->pPathNodes[curPathNodeFront].z * (1.0f - f);

			// Now set matrix
			px = (posRearX + posFrontX) * 0.5f;
			py = (posRearY + posFrontY) * 0.5f;
			pz = (posRearZ + posFrontZ) * 0.5f;
			pz += 4.3f;
			fwd = CVector(posFrontX - posRearX, posFrontY - posRearY, posFrontZ - posRearZ);
			fwd.Normalise();
			if (pitch != 0.0f) {
				fwd.z += 0.4f * pitch;
				fwd.Normalise();
			}
			fwd2 = CVector(posFront2X - posRearX, posFront2Y - posRearY, posFront2Z - posRearZ);
			fwd2.Normalise();
			roll = CrossProduct(fwd, fwd2).z;
			up = CVector(0.0f, 0.0f, 1.0f);
			right = CrossProduct(fwd, up);
			if (!bothOnGround)
				right.z += 3.0f * roll;
			right.Normalise();
			up = CrossProduct(right, fwd);
			rx = right.x;
			ry = right.y;
			rz = right.z;
			fx = fwd.x;
			fy = fwd.y;
			fz = fwd.z;
			ux = up.x;
			uy = up.y;
			uz = up.z;
			// Set speed
			SetMoveSpeed(fwd.x * mspInst->PlanePathSpeed[m_nPlaneId] / 60.0f,
				fwd.y * mspInst->PlanePathSpeed[m_nPlaneId] / 60.0f,
				fwd.z * mspInst->PlanePathSpeed[m_nPlaneId] / 60.0f);
			m_fSpeed = mspInst->PlanePathSpeed[m_nPlaneId] / 60.0f;
			SetTurnSpeed(0.0f, 0.0f, 0.0f);

			RemoveAndAdd();
			bIsStuck = false;
			SetIsInSafePosition(true);
			bWasPostponed = false;

			if (SQR(posFrontX - TheCamera.GetPosition().x) + SQR(posFrontY - TheCamera.GetPosition().y) < SQR(300.0f))
				m_isFarAway = false;
			else
				m_isFarAway = true;
		} else {
			//! @bug these have no value for another model than the air train
			PC_ONLY(position = mspInst->PlanePathPosition[m_nPlaneId];)
			PC_ONLY(totalLengthOfFlightPath = mspInst->TotalLengthOfFlightPath;)
			PC_ONLY(pathNodes = mspInst->pPathNodes;)
			PC_ONLY(planePathSpeed = mspInst->PlanePathSpeed[m_nPlaneId];)
			PC_ONLY(numPathNodes = mspInst->NumPathNodes;)
			// Advance current node to appropriate position
			position -= 10.0f;
			if (position < 0.0f)
				position += totalLengthOfFlightPath;
			nextTrackNode = m_nCurPathNode + 1;
			pos1 = pathNodes[m_nCurPathNode].t;
			if (nextTrackNode >= numPathNodes) {
				nextTrackNode = 0;
				pos2 = totalLengthOfFlightPath;
			} else
				pos2 = pathNodes[nextTrackNode].t;
			while (position < pos1 || position > pos2) {
				m_nCurPathNode = (m_nCurPathNode + 1) % numPathNodes;
				nextTrackNode = m_nCurPathNode + 1;
				pos1 = pathNodes[m_nCurPathNode].t;
				if (nextTrackNode >= numPathNodes) {
					nextTrackNode = 0;
					pos2 = totalLengthOfFlightPath;
				} else
					pos2 = pathNodes[nextTrackNode].t;
			}
			dist = pathNodes[nextTrackNode].t - pathNodes[m_nCurPathNode].t;
			if (dist < 0.0f)
				dist += totalLengthOfFlightPath;
			f = (position - pathNodes[m_nCurPathNode].t) / dist;
			posRearX = pathNodes[nextTrackNode].x * f + pathNodes[m_nCurPathNode].x * (1.0f - f);
			posRearY = pathNodes[nextTrackNode].y * f + pathNodes[m_nCurPathNode].y * (1.0f - f);
			posRearZ = pathNodes[nextTrackNode].z * f + pathNodes[m_nCurPathNode].z * (1.0f - f);

			// Same for the front
			position += 20.0f;
			if (position > totalLengthOfFlightPath)
				position -= totalLengthOfFlightPath;
			curPathNodeFront = m_nCurPathNode;
			nextTrackNode = curPathNodeFront + 1;
			pos1 = pathNodes[curPathNodeFront].t;
			if (nextTrackNode >= numPathNodes) {
				nextTrackNode = 0;
				pos2 = totalLengthOfFlightPath;
			} else
				pos2 = pathNodes[nextTrackNode].t;
			while (position < pos1 || position > pos2) {
				curPathNodeFront = (curPathNodeFront + 1) % numPathNodes;
				nextTrackNode = curPathNodeFront + 1;
				pos1 = pathNodes[curPathNodeFront].t;
				if (nextTrackNode >= numPathNodes) {
					nextTrackNode = 0;
					pos2 = totalLengthOfFlightPath;
				} else
					pos2 = pathNodes[nextTrackNode].t;
			}
			dist = pathNodes[nextTrackNode].t - pathNodes[curPathNodeFront].t;
			if (dist < 0.0f)
				dist += totalLengthOfFlightPath;
			f = (position - pathNodes[curPathNodeFront].t) / dist;
			posFrontX = pathNodes[nextTrackNode].x * f + pathNodes[curPathNodeFront].x * (1.0f - f);
			posFrontY = pathNodes[nextTrackNode].y * f + pathNodes[curPathNodeFront].y * (1.0f - f);
			posFrontZ = pathNodes[nextTrackNode].z * f + pathNodes[curPathNodeFront].z * (1.0f - f);

			// And for another point 30 units in front of the plane, used to calculate roll
			position += 30.0f;
			if (position > totalLengthOfFlightPath)
				position -= totalLengthOfFlightPath;
			curPathNodeFront = m_nCurPathNode;
			nextTrackNode = curPathNodeFront + 1;
			pos1 = pathNodes[curPathNodeFront].t;
			if (nextTrackNode >= numPathNodes) {
				nextTrackNode = 0;
				pos2 = totalLengthOfFlightPath;
			} else
				pos2 = pathNodes[nextTrackNode].t;
			while (position < pos1 || position > pos2) {
				curPathNodeFront = (curPathNodeFront + 1) % numPathNodes;
				nextTrackNode = curPathNodeFront + 1;
				pos1 = pathNodes[curPathNodeFront].t;
				if (nextTrackNode >= numPathNodes) {
					nextTrackNode = 0;
					pos2 = totalLengthOfFlightPath;
				} else
					pos2 = pathNodes[nextTrackNode].t;
			}
			dist = pathNodes[nextTrackNode].t - pathNodes[curPathNodeFront].t;
			if (dist < 0.0f)
				dist += totalLengthOfFlightPath;
			f = (position - pathNodes[curPathNodeFront].t) / dist;
			posFront2X = pathNodes[nextTrackNode].x * f + pathNodes[curPathNodeFront].x * (1.0f - f);
			posFront2Y = pathNodes[nextTrackNode].y * f + pathNodes[curPathNodeFront].y * (1.0f - f);
			posFront2Z = pathNodes[nextTrackNode].z * f + pathNodes[curPathNodeFront].z * (1.0f - f);

			// Now set matrix
			px = (posRearX + posFrontX) * 0.5f;
			py = (posRearY + posFrontY) * 0.5f;
			pz = (posRearZ + posFrontZ) * 0.5f;
			pz += 1.0f;
			fwd = CVector(posFrontX - posRearX, posFrontY - posRearY, posFrontZ - posRearZ);
			fwd.Normalise();
			fwd2 = CVector(posFront2X - posRearX, posFront2Y - posRearY, posFront2Z - posRearZ);
			fwd2.Normalise();
			roll = CrossProduct(fwd, fwd2).z;
			up = CVector(0.0f, 0.0f, 1.0f);
			right = CrossProduct(fwd, up);
			right.z += 3.0f * roll;
			right.Normalise();
			up = CrossProduct(right, fwd);
			rx = right.x;
			ry = right.y;
			rz = right.z;
			fx = fwd.x;
			fy = fwd.y;
			fz = fwd.z;
			ux = up.x;
			uy = up.y;
			uz = up.z;

			// Set speed
			SetMoveSpeed(
				fwd.x * planePathSpeed / 60.0f, fwd.y * planePathSpeed / 60.0f, fwd.z * planePathSpeed / 60.0f);
			m_fSpeed = planePathSpeed / 60.0f;
			SetTurnSpeed(0.0f, 0.0f, 0.0f);

			RemoveAndAdd();
			bIsStuck = false;
			SetIsInSafePosition(true);
			bWasPostponed = false;

			if (SQR(posFrontX - TheCamera.GetPosition().x) + SQR(posFrontY - TheCamera.GetPosition().y) < SQR(300.0f))
				m_isFarAway = false;
			else
				m_isFarAway = true;
		}

	SetIsInSafePosition(true);
	GetMatrix().UpdateRW();
	UpdateRslNode();

	// Handle streaming and such
	int id;
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
	if (!m_isFarAway) {
		if (CStreaming::HasModelLoaded(GetModelIndex())) {
			if (m_rslObject && RslObjectGetType(m_rslObject) == rslELEMENT) {
				// Get rid of LOD model
				GetMatrix().Detach();
				if (m_rslObject) { // useless check
					if (RslObjectGetType(m_rslObject) == rslELEMENT) { // useless check
						RslNode *f = RslElementGetNode((RslElement *)m_rslObject);
						RslElementDestroy((RslElement *)m_rslObject);
						RslNodeDestroy(f);
					}
					m_rslObject = nil;
				}
			}
			// Set high detail model
			if (m_rslObject == nil) {
				id = GetModelIndex();
				m_modelIndex = -1;
				CVehicle::SetModelIndex(id);
			}
		} else {
			CStreaming::RequestModel(GetModelIndex(), 4);
		}
	} else {
		// Switch to LOD model
		if (m_rslObject && RslObjectGetType(m_rslObject) == rslELEMENTGROUP) {
			DeleteRslObject();
			id = mi->m_planeLodId;
			if (id != -1) {
				gMainHeap.PushMemId(MEMID_WORLD);
				m_rslObject = CModelInfo::GetModelInfo(id)->CreateInstance();
				gMainHeap.PopMemId();
				if (m_rslObject)
					GetMatrix().AttachRW(RslNodeGetMatrix(RslElementGetNode((RslElement *)m_rslObject)));
			}
		}
	}
}

bool
CPlane::TestRocketCollision(CVector *rocketPos)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	while (i--) {
		CPlane *plane = (CPlane *)pool->GetSlot(i);
		if (plane && plane->GetModelIndex() != MI_AIRTRAIN && plane->GetModelIndex() == MI_DEADDODO && // strange check
			!plane->m_bHasBeenHit) {
			CVector dist;
			dist = *rocketPos - plane->GetPosition();
			if (dist.MagnitudeSqr() < SQR(5.0f)) {
				plane->m_nFrameWhenHit = CTimer::GetFrameCounter();
				plane->m_bHasBeenHit = true;
				CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.RegisterCrime_Immediately(
					CRIME_DESTROYED_CESSNA, CVector(plane->GetPosition()), i + 1983, false);
				return true;
			}
		}
	}
	return false;
}
