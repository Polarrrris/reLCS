// CFerry, LCS (PS2)
#include "illegalcopy.h"
#include "tostring.h"
#include "vehicle.h"
#include "ferry.h"
#include "handling.h"
#include "ped.h"
#include "playerinfo.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "camera.h"
#include "coronas.h"
#include "particle.h"
#include "streaming.h"
#include "modelindices.h"
#include "tempcolmodels.h"
#include "waterlevel.h"
#include "render.h"
#include "game.h"

// The model has five positions, the original also asks for the ones behind them (13f3a4: 0xC0) and gets pointers of the
// material list. Read as floats those are 0 for the PS2 (addresses below 0x02000000), so it calculates with the middle
// of the ferry; on the PC they would be huge
#ifndef LCS_PC
#define FERRY_POSITION(mi, i) (mi)->m_positions[i]
#else
static CVector gNoFerryPosition(0.0f, 0.0f, 0.0f);
#define FERRY_POSITION(mi, i) \
	(*((i) < CVehicleModelInfo::NUM_VEHICLE_POSITIONS ? &(mi)->m_positions[i] \
													  : &(gNoFerryPosition = CVector(0.0f, 0.0f, 0.0f))))
#endif
class CMenuManager {
public:
	static uint8 m_DisableGfxDetailOption;
};
#include "audiomanager.h"
#define FERRY_DOOR_TIME 10000

CFerryData *CFerry::mspInst = nil;

void
ProcessFerryAnnouncements() // 0x13CCA0, empty; name after the one of the trains
{
}

CFerry::CFerry(int32 id, uint8 CreatedBy) : CVehicle(CreatedBy)
{
	m_bHornPlayed = false;
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(id);
	m_nTime = 0;
	m_vehType = VEHICLE_TYPE_FERRY;
	pHandling = pmod_HandlingManager->GetHandlingData((tVehicleType)(uint8)mi->m_handlingId);
	SetModelIndex(id);

	Doors[0].Init(HALFPI, 0.0f, 1, 0);
	Doors[1].Init(DEGTORAD(-190.0f), 0.0f, 1, 0);
	Doors[2].Init(-HALFPI, 0.0f, 1, 0);
	Doors[3].Init(DEGTORAD(190.0f), 0.0f, 1, 0);

	m_fMass = 100000000.0f;
	m_fTurnMass = 100000000.0f;
	m_fAirResistance = 0.9994f;
	m_fElasticity = 0.05f;

	bInfiniteMass = true;
	m_phy_flagA08 = true;
	m_nNumMaxPassengers = 1;
	m_bDocked = false;
	m_nDoorTimer = CTimer::GetTimeInMilliseconds();
	m_nDoorState = FERRY_DOOR_CLOSED;

	SetUsesCollision(true);
	SetStatus(STATUS_FERRY_MOVING);
	m_bArriving = false;
	m_nSkipState = 0;
	m_nCollisionType = FERRY_COL_UNDOCKED;
	m_pColModel = mi->GetColModel();
	m_level = 0;
}

CFerry::~CFerry() {}

void
CFerry::Init(CFerryData *data)
{
	mspInst = data;
}

void
CFerry::InitFerrys()
{
	if (mspInst == nil)
		Init(nil);
	for (int32 i = 0; i < NUM_FERRYS; i++)
		mspInst->apFerrys[i] = nil;
	CStreaming::LoadAllRequestedModels(false);
	CStreaming::RequestModel(MI_FERRY, 0);
	CStreaming::LoadAllRequestedModels(false);
}

void
CFerry::SwitchFerryCollision(int32 type)
{
	for (int32 i = 0; i < NUM_FERRYS; i++) {
		CFerry *ferry = mspInst->apFerrys[i];
		if (ferry && ferry->m_nCollisionType != type) {
			ferry->m_nCollisionType = type;
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(ferry->CEntity::GetModelIndex());
			if (type == FERRY_COL_DOCKED)
				mi->SetColModel(&CTempColModels::ms_colModelFerryDocked, false);
			else
				mi->SetColModel(ferry->m_pColModel, true);
		}
	}
}

void
CFerry::UpdateFerrys()
{
	if (mspInst->bDisabled)
		return;

	for (int32 i = 0; i < NUM_FERRYS; i++) {
		int32 path = i >> 1;
		if (mspInst->apFerrys[i] == nil)
			continue;

		mspInst->apFerrys[i]->m_nTime += CTimer::GetTimeStepInMilliseconds();
		float time = (float)((mspInst->apFerrys[i]->m_nTime + i * 0x20000) & (0x40000 - 1)) * (1.0f / 0x40000);
		float t = time * mspInst->pPaths[path]->totalDuration;
		// find current frame
		int32 j;
		for (j = 0; t > mspInst->pPaths[path]->aLineBits[j + 1].time; j++)
			;

		// It has arrived, both ferries go on with the next frame
		if (mspInst->apFerrys[i]->m_bDocked && mspInst->pPaths[path]->aLineBits[j].type == 2) {
			float skipTime = mspInst->pPaths[path]->aLineBits[j + 1].time - mspInst->pPaths[path]->aLineBits[j].time;
			j++;
			if (j >= 10)
				j = 0;
			mspInst->apFerrys[i]->m_nTime += skipTime;
			mspInst->apFerrys[i]->m_bArriving = true;
			if (i & 1) {
				mspInst->apFerrys[i - 1]->m_nTime += skipTime;
				mspInst->apFerrys[i - 1]->m_bArriving = true;
			} else {
				mspInst->apFerrys[i + 1]->m_nTime += skipTime;
				mspInst->apFerrys[i + 1]->m_bArriving = true;
			}
		}

		uint8 skipState = mspInst->apFerrys[i]->m_nSkipState;
		if (skipState == 1) {
			skipState = 2;
			mspInst->apFerrys[i]->m_nSkipState = skipState;
			float skipTime = 0.0f;
			while (mspInst->pPaths[path]->aLineBits[j].type != 0) {
				skipTime += mspInst->pPaths[path]->aLineBits[j + 1].time - mspInst->pPaths[path]->aLineBits[j].time;
				j++;
				if (j >= 9)
					j = 0;
			}
			mspInst->apFerrys[i]->m_nTime += skipTime;
			mspInst->apFerrys[i]->m_bArriving = true;
			if (i & 1) {
				mspInst->apFerrys[i - 1]->m_nTime += skipTime;
				mspInst->apFerrys[i - 1]->m_bArriving = true;
			} else {
				mspInst->apFerrys[i + 1]->m_nTime += skipTime;
				mspInst->apFerrys[i + 1]->m_bArriving = true;
			}
		}

		float dt = 0.0f;
		switch (mspInst->pPaths[path]->aLineBits[j].type) {
		case 0: // standing still
			mspInst->FerryPosition[i] = mspInst->pPaths[path]->aLineBits[j].position;
			mspInst->FerrySpeed[i] = 0.0f;
			break;
		case 1: // moving with constant speed
			dt = t - mspInst->pPaths[path]->aLineBits[j].time;
			mspInst->FerryPosition[i] =
				mspInst->pPaths[path]->aLineBits[j].position + mspInst->pPaths[path]->aLineBits[j].speed * dt;
			mspInst->FerrySpeed[i] =
				mspInst->pPaths[path]->aLineBits[j].speed * (mspInst->pPaths[path]->totalDuration * 1000.0f / 0x40000);
			break;
		case 2: // braking
			mspInst->apFerrys[i]->m_bArriving = true;
			dt = t - mspInst->pPaths[path]->aLineBits[j].time;
			mspInst->FerryPosition[i] = mspInst->pPaths[path]->aLineBits[j].position +
				mspInst->pPaths[path]->aLineBits[j].speed * dt +
				mspInst->pPaths[path]->aLineBits[j].acceleration * dt * dt;
			mspInst->FerrySpeed[i] = (mspInst->pPaths[path]->aLineBits[j].speed +
										 2.0f * mspInst->pPaths[path]->aLineBits[j].acceleration * dt) *
				(mspInst->pPaths[path]->totalDuration * 1000.0f / 0x40000);
			break;
		case 3: // accelerating
			mspInst->apFerrys[i]->m_bArriving = false;
			dt = t - mspInst->pPaths[path]->aLineBits[j].time;
			mspInst->FerryPosition[i] = mspInst->pPaths[path]->aLineBits[j].position +
				mspInst->pPaths[path]->aLineBits[j].speed * dt +
				mspInst->pPaths[path]->aLineBits[j].acceleration * dt * dt;
			mspInst->FerrySpeed[i] = (mspInst->pPaths[path]->aLineBits[j].speed +
										 2.0f * mspInst->pPaths[path]->aLineBits[j].acceleration * dt) *
				(mspInst->pPaths[path]->totalDuration * 1000.0f / 0x40000);
			break;
		}
	}

	ProcessFerryAnnouncements();
}

void
CFerry::SetModelIndex(uint32 id)
{
	CVehicle::SetModelIndex(id);
	for (int32 i = 0; i < NUM_FERRY_NODES; i++)
		m_aFerryNodes[i] = nil;
	CElementGroupModelInfo::FillNodeArray((RslElementGroup *)m_rslObject, m_aFerryNodes);
}

void
CFerry::PreRender()
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex());

	if (CGeneral::GetRandomNumber() & 1) {
		CVector chimneyPos = mi->m_positions[FERRY_POS_CHIMNEY];
		CParticle::AddParticle(PARTICLE_HEATHAZE, GetMatrix() * chimneyPos, CVector(0.0f, 0.0f, 0.2f));
	}

	CVector lightPos, lightL, lightR;
	{
		CVector lookVector;
		lookVector = GetPosition() - TheCamera.GetPosition();
		float camDist = lookVector.Magnitude();
		if (camDist != 0.0f)
			lookVector *= 1.0f / camDist;
		else
			lookVector = CVector(1.0f, 0.0f, 0.0f);
		float behindness = DotProduct(lookVector, GetForward());

		if (behindness < 0.0f) {
			// In front of ferry
			lightPos = mi->m_positions[FERRY_POS_LIGHT_FRONT];
			lightR = GetMatrix() * lightPos;
			lightL = lightR;
			lightL -= GetRight() * (2.0f * lightPos.x);

			float frontness = -behindness;
			float intensity = frontness * 0.4f + 0.2f;
			float size = frontness + 1.0f;

			if (behindness < -0.9f && camDist < 35.0f) {
				// directly in front
				CCoronas::RegisterCorona((uintptr)this + 10, 255 * intensity, 255 * intensity, 255 * intensity, 255,
					lightL, size, 80.0f, CCoronas::TYPE_NORMAL, CCoronas::FLARE_HEADLIGHTS, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
				CCoronas::RegisterCorona((uintptr)this + 11, 255 * intensity, 255 * intensity, 255 * intensity, 255,
					lightR, size, 80.0f, CCoronas::TYPE_NORMAL, CCoronas::FLARE_HEADLIGHTS, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
			} else {
				CCoronas::RegisterCorona((uintptr)this + 10, 255 * intensity, 255 * intensity, 255 * intensity, 255,
					lightL, size, 80.0f, CCoronas::TYPE_NORMAL, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
				CCoronas::RegisterCorona((uintptr)this + 11, 255 * intensity, 255 * intensity, 255 * intensity, 255,
					lightR, size, 80.0f, CCoronas::TYPE_NORMAL, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
			}
		}
	}

	lightPos = mi->m_positions[FERRY_POS_LIGHT_REAR];
	lightR = GetMatrix() * lightPos;
	lightL = lightR;
	lightL -= GetRight() * (2.0f * lightPos.x);

	CCoronas::RegisterCorona((uintptr)this + 12, 255, 0, 0, 255, lightL, 1.0f, 80.0f, CCoronas::TYPE_NORMAL,
		CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
	CCoronas::RegisterCorona((uintptr)this + 13, 255, 0, 0, 255, lightR, 1.0f, 80.0f, CCoronas::TYPE_NORMAL,
		CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
}

void
CFerry::Render()
{
	m_bRendered = true;
	CEntity::Render();
}

void
CFerry::RenderAllRemaning()
{
	for (int32 i = 0; i < NUM_FERRYS; i++) {
		if (mspInst->apFerrys[i]) {
			if (!mspInst->apFerrys[i]->m_bRendered)
				mspInst->apFerrys[i]->Render();
			mspInst->apFerrys[i]->m_bRendered = false;
		}
	}
}

void
CFerry::FerryHitStuff(CPtrList &list)
{
	CPtrNode *node = list.first;
	while (node) {
		CPhysical *phys = (CPhysical *)node->item;
		node = node->next;
		if (phys != this && Abs(GetPosition().z - phys->GetPosition().z) < 1.5f)
			phys->bHitByTrain = true;
	}
}

void
CFerry::ProcessControl()
{
	if (CMenuManager::m_DisableGfxDetailOption)
		return;

	CVector up, fwd, right;

	PruneWakeTrail();
	if (m_isFarAway && (m_nFerryId + CTimer::GetFrameCounter()) & 0xF)
		return;

	float totalLengthOfPath = mspInst->pPaths[0]->totalLength;
	CFerryNode *pathNodes = mspInst->pPaths[0]->pPathNodes;
	int16 numPathNodes = mspInst->pPaths[0]->numPathNodes;
	float position = mspInst->FerryPosition[m_nFerryId];
	float speed = mspInst->FerrySpeed[m_nFerryId];
	if (position < 0.0f)
		position += totalLengthOfPath;

	// Advance current node to appropriate position
	float pos1, pos2;
	pos1 = pathNodes[m_nCurPathNode].t;
	int16 nextPathNode = m_nCurPathNode + 1;
	if (nextPathNode >= numPathNodes) {
		nextPathNode = 0;
		pos2 = totalLengthOfPath;
	} else
		pos2 = pathNodes[nextPathNode].t;
	while (position < pos1 || position > pos2) {
		m_nCurPathNode = (m_nCurPathNode + 1) % numPathNodes;
		pos1 = pathNodes[m_nCurPathNode].t;
		nextPathNode = m_nCurPathNode + 1;
		if (nextPathNode >= numPathNodes) {
			nextPathNode = 0;
			pos2 = totalLengthOfPath;
		} else
			pos2 = pathNodes[nextPathNode].t;
	}
	float dist = pathNodes[nextPathNode].t - pathNodes[m_nCurPathNode].t;
	if (dist < 0.0f)
		dist += totalLengthOfPath;
	float f = (position - pathNodes[m_nCurPathNode].t) / dist;
	float posRearX = pathNodes[nextPathNode].x * f + pathNodes[m_nCurPathNode].x * (1.0f - f);
	float posRearY = pathNodes[nextPathNode].y * f + pathNodes[m_nCurPathNode].y * (1.0f - f);
	float posRearZ = pathNodes[nextPathNode].z * f + pathNodes[m_nCurPathNode].z * (1.0f - f);

	// Now same again for the front
	position += 20.0f;
	if (position > totalLengthOfPath)
		position -= totalLengthOfPath;
	int16 curPathNodeFront = m_nCurPathNode;
	int16 nextPathNodeFront = curPathNodeFront + 1;
	pos1 = pathNodes[curPathNodeFront].t;
	if (nextPathNodeFront >= numPathNodes) {
		nextPathNodeFront = 0;
		pos2 = totalLengthOfPath;
	} else
		pos2 = pathNodes[nextPathNodeFront].t;
	while (position < pos1 || position > pos2) {
		curPathNodeFront = (curPathNodeFront + 1) % numPathNodes;
		nextPathNodeFront = curPathNodeFront + 1;
		pos1 = pathNodes[curPathNodeFront].t;
		if (nextPathNodeFront >= numPathNodes) {
			nextPathNodeFront = 0;
			pos2 = totalLengthOfPath;
		} else
			pos2 = pathNodes[nextPathNodeFront].t;
	}
	dist = pathNodes[nextPathNodeFront].t - pathNodes[curPathNodeFront].t;
	if (dist < 0.0f)
		dist += totalLengthOfPath;
	f = (position - pathNodes[curPathNodeFront].t) / dist;
	float posFrontX = pathNodes[nextPathNodeFront].x * f + pathNodes[curPathNodeFront].x * (1.0f - f);
	float posFrontY = pathNodes[nextPathNodeFront].y * f + pathNodes[curPathNodeFront].y * (1.0f - f);
	float posFrontZ = pathNodes[nextPathNodeFront].z * f + pathNodes[curPathNodeFront].z * (1.0f - f);

	// Now set matrix
	px = (posRearX + posFrontX) * 0.5f;
	py = (posRearY + posFrontY) * 0.5f;
	pz = (posRearZ + posFrontZ) * 0.5f;

	m_vecDirection = CVector(pathNodes[nextPathNodeFront].x - px, pathNodes[nextPathNodeFront].y - py, fz);
	fwd = m_vecDirection;
	fwd.Normalise();
	CVector oldFwd(fx, fy, fz);
	float dot = DotProduct(fwd, oldFwd);
	if (Abs(dot) > 1.001f || Abs(dot) < 0.999f) {
		// Turn slowly
		CVector cross = CrossProduct(fwd, oldFwd);
		CMatrix turn;
		if (m_nSkipState == 2) {
			m_nSkipState = 0;
			float angle = 0.0f;
			if (fwd.x < 0.0f && oldFwd.x > 0.0f)
				angle = PI - acosf(dot);
			else
				angle = acosf(dot);
			if (dot > 0.0f)
				turn.SetRotateZ(cross.z < 0.0f ? -angle : angle);
			else
				turn.SetRotateZ(cross.z > 0.0f ? -angle : angle);
		} else if (dot > 0.0f)
			turn.SetRotateZ(cross.z < 0.0f ? -0.001f : 0.001f);
		else
			turn.SetRotateZ(cross.z > 0.0f ? -0.001f : 0.001f);
		oldFwd = Multiply3x3(oldFwd, turn);
	}
	fwd = oldFwd;
	up = CVector(0.0f, 0.0f, 1.0f);
	right = CrossProduct(fwd, up);
	right.Normalise();
	up = CrossProduct(right, fwd);
	rx = right.x;
	ry = right.y;
	rz = right.z;
	ux = up.x;
	uy = up.y;
	uz = up.z;
	fx = fwd.x;
	fy = fwd.y;
	fz = fwd.z;

	// Set speed
	float moveSpeed = speed / 60.0f;
	m_vecMoveSpeed = fwd * moveSpeed;
	m_fSpeed = moveSpeed;
	m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);

	if (m_vecMoveSpeed.MagnitudeSqr() < 0.0015f && m_bArriving) {
		PlayArrivedHorn();
		SetStatus(STATUS_FERRY_NOT_MOVING);
		m_bDocked = true;
	} else {
		SetStatus(STATUS_FERRY_MOVING);
		m_bDocked = false;
		m_nTimeUndocked = CTimer::GetTimeInMilliseconds();
		m_bHornPlayed = false;
	}

	if (SQR(posFrontX - TheCamera.GetPosition().x) + SQR(posFrontY - TheCamera.GetPosition().y) < SQR(1000.0f))
		m_isFarAway = false;
	else
		m_isFarAway = true;

	uint32 time = CTimer::GetTimeInMilliseconds();
	float left;
	switch (m_nDoorState) {
	case FERRY_DOOR_CLOSED: break;

	case FERRY_DOOR_OPENING:
		if (time < m_nDoorTimer) {
			left = m_nDoorTimer - time;
			OpenFerryDoor(1.0f - left / 10000.0f);
		} else {
			OpenFerryDoor(1.0f);
			m_nDoorState = FERRY_DOOR_OPEN;
		}
		break;

	case FERRY_DOOR_OPEN: break;

	case FERRY_DOOR_CLOSING:
		if (time < m_nDoorTimer) {
			left = m_nDoorTimer - time;
			OpenFerryDoor(left / 10000.0f);
		} else {
			OpenFerryDoor(0.0f);
			m_nDoorState = FERRY_DOOR_CLOSED;
		}
		break;
	}

	// Roll with the waves
	CVector normal = CWaterLevel::GetWaterNormal(GetPosition().x, GetPosition().y);
	CVector oldUp = GetUp();
	{
		CVector rotation(0.0f, 0.0f, 0.0f);
		float angle = 0.0f;
		angle = (normal.x - oldUp.x) * 0.15f;
		if (angle < rotation.x)
			angle = Max(angle, -0.05f);
		else
			angle = Min(angle, 0.05f);
		rotation.x = angle;
		CVector pos = GetMatrix().GetPosition();
		GetMatrix().Translate(-GetPosition());
		CMatrix roll;
		roll.SetRotateX(rotation.x);
		roll = roll * GetMatrix();
		roll.Translate(pos);
		GetMatrix() = roll;
	}

	GetMatrix().UpdateRW();
	UpdateRslNode();
	RemoveAndAdd();

	bIsStuck = false;
	SetIsInSafePosition(true);
	bWasPostponed = false;

	// request model
	if (!m_isFarAway) {
		if (CStreaming::HasModelLoaded(MI_FERRY)) {
			if (m_rslObject == nil) {
				m_modelIndex = -1;
				SetModelIndex(MI_FERRY);
			}
		} else {
			if (FindPlayerCoors().z * GetPosition().z >= 0.0f)
				CStreaming::RequestModel(MI_FERRY, STREAMFLAGS_DEPENDENCY);
		}
	}

	// Hit stuff
	if (GetStatus() == STATUS_FERRY_MOVING) {
		CVector offset =
			GetForward() * CModelInfo::GetModelInfo(CEntity::GetModelIndex())->GetColModel()->boundingBox.max.y;
		if (m_vecDirection.x > 0.0f)
			offset = -offset;
		if ((m_nFerryId & 1) == 0)
			offset = -offset;
		CVector front = GetPosition() + offset;
		front += m_vecMoveSpeed * CTimer::GetTimeStep();
		float speed2D = m_vecMoveSpeed.Magnitude2D();
		if (!m_isFarAway && speed2D > 0.05f)
			AddWakePoint(GetPosition() + offset * 0.85f);

		int x, xmin, xmax;
		int y, ymin, ymax;

		xmin = Max(GetSectorIndexX(front.x - 3.0f), 0);
		ymin = Max(GetSectorIndexY(front.y - 3.0f), 0);
		xmax = Min(GetSectorIndexX(front.x + 3.0f), NUMSECTORS_X - 1);
		ymax = Min(GetSectorIndexY(front.y + 3.0f), NUMSECTORS_Y - 1);

		CWorld::AdvanceCurrentScanCode();

		for (y = ymin; y <= ymax; y++)
			for (x = xmin; x <= xmax; x++) {
				CSector *s = CWorld::GetSector(x, y);
				FerryHitStuff(s->m_lists[ENTITYLIST_VEHICLES]);
				FerryHitStuff(s->m_lists[ENTITYLIST_VEHICLES_OVERLAP]);
				FerryHitStuff(s->m_lists[ENTITYLIST_PEDS]);
				FerryHitStuff(s->m_lists[ENTITYLIST_PEDS_OVERLAP]);
			}
	}
}

void
CFerry::OpenFerryDoor(float ratio)
{
	if (m_rslObject == nil)
		return;

	int32 door1 = 0;
	int32 door2 = 1;
	if (m_nDoorSide == 0) {
		door1 = 2;
		door2 = 3;
	}

	CMatrix mat1(RslNodeGetMatrix(m_aFerryNodes[m_nDoorSide ? 1 : 3]));
	CMatrix mat2(RslNodeGetMatrix(m_aFerryNodes[m_nDoorSide ? 2 : 4]));

	Doors[door1].IsClosed(); // useless
	Doors[door1].Open(ratio);
	Doors[door2].Open(ratio);

	mat1.SetRotateXOnly(Doors[door1].GetAngle());
	mat2.SetRotateXOnly(Doors[door2].GetAngle());

	mat1.UpdateRW();
	mat2.UpdateRW();
}

CVector
CFerry::GetBoardingSpace(eSpaceUse use, eSpaceStyle style, uint8 index)
{
	CVector pos;
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex());

	if (m_nFerryId & 1) {
		if (style == SPACE_NORMAL)
			style = SPACE_MIRRORED;
		else
			style = SPACE_NORMAL;
	}

	switch (use) {
	case SPACE_CAR: pos = mi->m_positions[FERRY_POS_CAR_ENTRY]; break;
	case SPACE_PED: {
		CVector &p = FERRY_POSITION(mi, FERRY_POS_PED_ENTRY + index);
		pos = p;
		break;
	}
	}

	CVector mirrored;
	switch (style) {
	case SPACE_NORMAL: pos = GetMatrix() * pos; break;
	case SPACE_MIRRORED: {
		mirrored = GetMatrix() * pos;
		mirrored -= GetRight() * (2.0f * pos.x);
		mirrored -= GetForward() * (2.0f * pos.y);
		pos = mirrored;
	} break;
	}
	return pos;
}

CFerry *
CFerry::GetClosestFerry(float x, float y)
{
	float minDist = 9999.9f;
	CVector pos(x, y, 0.0f);
	int32 closest = -1;

	for (int32 i = 0; i < NUM_FERRYS; i++) {
		if (mspInst->apFerrys[i]) {
			CVector dist = mspInst->apFerrys[i]->GetPosition();
			dist -= pos;
			float d = dist.Magnitude2D();
			if (d < 300.0f && d < minDist) {
				minDist = d;
				closest = i;
			}
		}
	}
	if (closest != -1)
		return mspInst->apFerrys[closest];
	return nil;
}

bool
CFerry::IsDocked()
{
	return m_bDocked;
}

void
CFerry::OpenDoor()
{
	DebugPrintf("opening the ferry door\n");
	uint32 time = CTimer::GetTimeInMilliseconds();
	m_nDoorState = FERRY_DOOR_OPENING;
	m_nDoorTimer = time + FERRY_DOOR_TIME;

	// The door on the side of the player
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex());
	CVector playerPos = FindPlayerPed()->GetPosition();
	float dist1 = (playerPos - GetMatrix() * FERRY_POSITION(mi, FERRY_POS_PED_ENTRY + 3)).Magnitude2D();
	float dist2 = (playerPos - GetMatrix() * mi->m_positions[FERRY_POS_PED_ENTRY]).Magnitude2D();
	m_nDoorSide = 1;
	if (dist1 < dist2)
		m_nDoorSide = 0;

	AudioManager.DirectlyEnqueueSample(184, 0, 0, 1, 22050, 127, 20);
}

void
CFerry::CloseDoor()
{
	DebugPrintf("closing the ferry door\n");
	uint32 time = CTimer::GetTimeInMilliseconds();
	m_nDoorState = FERRY_DOOR_CLOSING;
	m_nDoorTimer = time + FERRY_DOOR_TIME;
	AudioManager.DirectlyEnqueueSample(184, 0, 0, 1, 22050, 127, 20);
}

bool
CFerry::IsDoorOpen()
{
	return m_nDoorState == FERRY_DOOR_OPEN;
}

bool
CFerry::IsDoorClosed()
{
	return m_nDoorState == FERRY_DOOR_CLOSED;
}

void
CFerry::CompleteDorrMovement()
{
	m_nDoorTimer = 0;
}

void
CFerry::DissableFerryPath(int32 path)
{
}

void
CFerry::EnableFerryPath(int32 path)
{
	int32 first = path * 2;
	CStreaming::LoadAllRequestedModels(false);
	CStreaming::RequestModel(MI_FERRY, 0);
	CStreaming::LoadAllRequestedModels(false);

	int32 second = 0;
	for (int32 i = first; i < first + 2; i++) {
		CFerry *ferry = new CFerry(MI_FERRY, PERMANENT_VEHICLE);
		mspInst->apFerrys[i] = ferry;
		ferry->GetMatrix().SetTranslate(0.0f, 0.0f, 0.0f);
		ferry->SetStatus(STATUS_ABANDONED);
		ferry->bIsLocked = true;
		second ^= 1;
		if (second)
			ferry->SetHeading(HALFPI);
		else
			ferry->SetHeading(DEGTORAD(270.0f));
		ferry->m_nFerryId = i;
		ferry->m_nCurPathNode = 0;
		CWorld::Add(ferry);
	}
}

void
CFerry::SkipFerryToNextDock()
{
	m_nSkipState = 1;
}

void
CFerry::PruneWakeTrail()
{
	for (uint16 i = 0; i < NUM_FERRY_WAKE_POINTS; i++) {
		if (mspInst->afWakePointLifeTime[m_nFerryId][i] > 0.0f) {
			if (mspInst->afWakePointLifeTime[m_nFerryId][i] > CTimer::GetTimeStep())
				mspInst->afWakePointLifeTime[m_nFerryId][i] -= CTimer::GetTimeStep();
			else {
				mspInst->afWakePointLifeTime[m_nFerryId][i] = 0.0f;
				mspInst->nNumWakePoints[m_nFerryId] = i;
				return;
			}
		} else {
			mspInst->nNumWakePoints[m_nFerryId] = i;
			return;
		}
	}
}

void
CFerry::AddWakePoint(CVector point)
{
	if (mspInst->afWakePointLifeTime[m_nFerryId][0] <= 0.0f) {
		mspInst->avec2dWakePoints[m_nFerryId][0].x = point.x;
		mspInst->avec2dWakePoints[m_nFerryId][0].y = point.y;
		mspInst->afWakePointLifeTime[m_nFerryId][0] = 900.0f;
		mspInst->nNumWakePoints[m_nFerryId] = 1;
	} else {
		uint16 i;
		uint16 *pNum = &mspInst->nNumWakePoints[m_nFerryId];
		{
			int32 n = *pNum, max = NUM_FERRY_WAKE_POINTS - 1;
			i = n < max ? n : max;
		}
		for (; i != 0; i--) {
			mspInst->avec2dWakePoints[m_nFerryId][i] = mspInst->avec2dWakePoints[m_nFerryId][i - 1];
			mspInst->afWakePointLifeTime[m_nFerryId][i] = mspInst->afWakePointLifeTime[m_nFerryId][i - 1];
		}
		mspInst->avec2dWakePoints[m_nFerryId][0].x = point.x;
		mspInst->avec2dWakePoints[m_nFerryId][0].y = point.y;
		mspInst->afWakePointLifeTime[m_nFerryId][0] = 900.0f;
		if (mspInst->nNumWakePoints[m_nFerryId] < NUM_FERRY_WAKE_POINTS)
			mspInst->nNumWakePoints[m_nFerryId]++;
	}
}

void
CFerry::PlayArrivedHorn()
{
	if (m_bHornPlayed)
		return;
	m_bHornPlayed = true;
	float dist = (GetPosition() - TheCamera.GetPosition()).Magnitude();
	if (dist < 200.0f) {
		float volume = (200.0f - dist) * 0.005f;
		AudioManager.DirectlyEnqueueSample(50, 0, 0, 1, 18000, volume * 127.0f, 50);
	}
}
