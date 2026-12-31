// CStingerSegment, CStinger (0x2e65f8-0x2e75a8)
#include "illegalcopy.h"
#include "types.h"
#include "ped.h"
#include "vehicle.h"
#include "stinger.h"
#include "animation.h"
#include "general.h"
#include "modelindices.h"
#include "modelinfo.h"
#include "particle.h"
#include "timer.h"
#include "world.h"

#define HALFPI (PI / 2.0f)
extern int32 NumOfStingerSegments;

CStingerSegment::CStingerSegment()
{
	m_fMass = 1.0f;
	m_fTurnMass = 1.0f;
	m_fAirResistance = 0.99999f;
	m_fElasticity = 0.75f;
	m_fBuoyancy = GRAVITY * m_fMass * 0.1f;
	SetExplosionProof(true);
	SetModelIndex(gpModelIndices->MI_PLC_STINGER);
	ObjectCreatedBy = CONTROLLED_SUB_OBJECT;
	NumOfStingerSegments++;
}

CStingerSegment::~CStingerSegment() { NumOfStingerSegments--; }

CStinger::CStinger() { bIsDeployed = false; }

CStinger::~CStinger() {}

void
CStinger::Init(CPed *pPed)
{
	int32 i;

	pOwner = pPed;
	for (i = 0; i < NUM_STINGER_SEGMENTS; i++) {
		pSpikes[i] = new CStingerSegment();
		pSpikes[i]->bUsesCollision = false;
	}
	bIsDeployed = true;
	m_vPos.x = pPed->GetPosition().x;
	m_vPos.y = pPed->GetPosition().y;
	m_vPos.z = pPed->GetPosition().z - 1.0f;
	m_fMax_Z = Atan2(-pPed->fx, pPed->fy) + HALFPI;

	for (i = 0; i < NUM_STINGER_SEGMENTS; i++) {
		pSpikes[i]->SetOrientation(0.0f, 0.0f, Atan2(-pPed->fx, pPed->fy));
		pSpikes[i]->SetPosition(m_vPos);
	}

	float fwdX = pPed->GetForward().x, fwdY = pPed->GetForward().y;
	for (i = 0; i < NUM_STINGER_POSITIONS; i++) {
		float s = sinf(i * Quotient(PI, 180.0f)) * 1.8f;
		m_vPositions[i].x = fwdX * s;
		m_vPositions[i].y = fwdY * s;
	}

	m_nSpikeState = STINGERSTATE_NONE;
	m_nTimeOfDeploy = CTimer::GetTimeInMilliseconds();
}

void
CStinger::Remove()
{
	if (!bIsDeployed)
		return;

	for (int32 i = 0; i < NUM_STINGER_SEGMENTS; i++) {
		CWorld::Remove(pSpikes[i]);
		delete pSpikes[i];
	}
	bIsDeployed = false;
}

void
CStinger::Process()
{
	int spike;
	switch (m_nSpikeState) {
	case STINGERSTATE_NONE:
		if (pOwner != nil && !pOwner->bInVehicle && pOwner->GetPedState() == PED_DEPLOY_STINGER &&
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)pOwner->m_rslObject, ANIM_STD_THROW_UNDER)
					->currentTime > 0.39f) {
			m_nSpikeState = STINGERSTATE_DEPLOYING;
			for (spike = 0; spike < NUM_STINGER_SEGMENTS; spike++)
				CWorld::Add(pSpikes[spike]);
			pOwner->SetIdle();
		}
		break;
	case STINGERSTATE_UNDEPLOYING:
		if (CTimer::GetTimeInMilliseconds() > m_nTimeOfDeploy + 2500)
			m_nSpikeState = STINGERSTATE_REMOVE;
		// no break
	case STINGERSTATE_DEPLOYING:
		if (m_nSpikeState == STINGERSTATE_DEPLOYING && CTimer::GetTimeInMilliseconds() > m_nTimeOfDeploy + 2500)
			m_nSpikeState = STINGERSTATE_DEPLOYED;
		else {
			float progress;
			if (m_nSpikeState == STINGERSTATE_DEPLOYING)
				progress = (CTimer::GetTimeInMilliseconds() - m_nTimeOfDeploy) / 2500.0f;
			else
				progress = 1.0f - (CTimer::GetTimeInMilliseconds() - m_nTimeOfDeploy) / 2500.0f;

			float angle1 = m_fMax_Z + progress * (PI / 3.0f);
			float angle2 = m_fMax_Z - progress * (PI / 3.0f);
			int32 pos = progress * NUM_STINGER_POSITIONS;
			if (pos > NUM_STINGER_POSITIONS - 1)
				pos = NUM_STINGER_POSITIONS - 1;
			if (pos < 0)
				pos = 0;

			CVector2D pos2d(m_vPositions[pos].x, m_vPositions[pos].y);
			CVector pos3d(m_vPos.x, m_vPos.y, m_vPos.z);
			CColPoint colPoint;
			CVector start = pos3d;
			start.z -= 10.0f;
			CEntity *pEntity;
			if (CWorld::ProcessVerticalLine(
					start, start.z + 10.0f, colPoint, pEntity, true, false, false, false, true, false, nil))
				pos3d.z = colPoint.GetPoint().z + 0.15f;

			angle1 = CGeneral::LimitRadianAngle(angle1);
			angle2 = CGeneral::LimitRadianAngle(angle2);

			for (spike = 0; spike < NUM_STINGER_SEGMENTS; spike++) {
				CVector testPos(pos3d.x + pos2d.x, pos3d.y + pos2d.y, pos3d.z + 0.6f);
				if (CWorld::TestSphereAgainstWorld(
						testPos, 0.3f, nil, true, false, false, true, false, false, false, false)) {
					pos2d.x = 0.0f;
					pos2d.y = 0.0f;
				}

				if (spike & 1)
					pSpikes[spike]->SetOrientation(0.0f, 0.0f, angle2);
				else {
					pSpikes[spike]->SetOrientation(0.0f, 0.0f, angle1);
					pos3d.x += pos2d.x;
					pos3d.y += pos2d.y;
				}
				pSpikes[spike]->SetPosition(pos3d);
			}
		}
		break;
	case STINGERSTATE_DEPLOYED:
		if (pOwner != nil && pOwner->m_nPedType == PEDTYPE_COP)
			((CCopPed *)pOwner)->m_bThrowsSpikeTrap = false;
		break;
	case STINGERSTATE_REMOVE: Remove(); break;
	}
	CheckForBurstTyres();
}

void
CStinger::CheckForBurstTyres()
{
	CVector firstPos = pSpikes[0]->GetPosition();
	firstPos.z += 0.2f;
	CVector lastPos = pSpikes[NUM_STINGER_SEGMENTS - 1]->GetPosition();
	lastPos.z += 0.2f;
	//! GUESS: unused, inferred from the size of the frame
	CColPoint colPoint; // unused
	CVector vecWheelPos;
	float dist = (lastPos - firstPos).Magnitude();
	if (dist < 0.1f)
		return;
	CVehicle *vehsInRange[16];
	//! GUESS: unused, inferred from the size of the frame
	CEntity entity; // unused
	int16 numObjects;
	CWorld::FindObjectsInRange((firstPos + lastPos) * 0.5f, dist, true, &numObjects, 15, (CEntity **)vehsInRange, false,
		true, false, false, false, false);
	for (int32 i = 0; i < numObjects; i++) {
		CAutomobile *pAutomobile = nil;
		CBike *pBike = nil;

		if (vehsInRange[i]->IsCar())
			pAutomobile = (CAutomobile *)vehsInRange[i];
		else if (vehsInRange[i]->m_vehType == VEHICLE_TYPE_BIKE)
			pBike = (CBike *)vehsInRange[i];

		if (pAutomobile == nil && pBike == nil)
			continue;

		float maxWheelDistToSpike =
			((CVehicleModelInfo *)CModelInfo::GetModelInfo(vehsInRange[i]->GetModelIndex()))->m_wheelScale + 0.1f;
		maxWheelDistToSpike *= maxWheelDistToSpike;

		for (int wheelId = 0; wheelId < 4; wheelId++) {
			if ((pAutomobile != nil && pAutomobile->m_aSuspensionSpringRatioPrev[wheelId] < 1.0f) ||
				(pBike != nil && pBike->m_aSuspensionSpringRatioPrev[wheelId] < 1.0f)) {
				if (pAutomobile != nil)
					vecWheelPos = pAutomobile->m_aWheelColPoints[wheelId].point;
				else if (pBike != nil)
					vecWheelPos = pBike->m_aWheelColPoints[wheelId].point;

				for (int32 spike = 0; spike < NUM_STINGER_SEGMENTS; spike++) {
					if ((pSpikes[spike]->GetPosition() - vecWheelPos).MagnitudeSqr() < maxWheelDistToSpike) {
						if (pBike) {
							if (wheelId < 2)
								vehsInRange[i]->BurstTyre(CAR_PIECE_WHEEL_LF, true);
							else
								vehsInRange[i]->BurstTyre(CAR_PIECE_WHEEL_LR, true);
						} else {
							switch (wheelId) {
							case 0: vehsInRange[i]->BurstTyre(CAR_PIECE_WHEEL_LF, true); break;
							case 1: vehsInRange[i]->BurstTyre(CAR_PIECE_WHEEL_LR, true); break;
							case 2: vehsInRange[i]->BurstTyre(CAR_PIECE_WHEEL_RF, true); break;
							case 3: vehsInRange[i]->BurstTyre(CAR_PIECE_WHEEL_RR, true); break;
							}
						}
						vecWheelPos.z += 0.15f; // once more for each spike
						for (uint8 j = 0; j < 4; j++)
							CParticle::AddParticle(
								PARTICLE_BULLETHIT_SMOKE, vecWheelPos, vehsInRange[i]->GetRight() * 0.1f);
					}
				}
			}
		}
	}
}

void
CStinger::Deploy(CPed *pPed)
{
	CVector unused1, unused2; //! GUESS: unused, inferred from the size of the frame
	if (NumOfStingerSegments < NUM_STINGER_SEGMENTS * 2 && !pPed->bInVehicle && pPed->IsPedInControl()) {
		CAnimBlendAssociation *assoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)pPed->m_rslObject, ANIM_STD_THROW_UNDER);
		if (!bIsDeployed && assoc == nil) {
			Init(pPed);
			pPed->SetPedState(PED_DEPLOY_STINGER);
			CAnimManager::AddAnimation((RslElementGroup *)pPed->m_rslObject, ASSOCGRP_STD, ANIM_STD_THROW_UNDER);
		}
	}
}

int32 NumOfStingerSegments;
