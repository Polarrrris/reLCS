// CCranes, CCrane (0x14c2e0-0x14e978)
#include "tostring.h"
#include "types.h"
#include "garages.h"
#include "ped.h"
#include "vehicle.h"
#include "object.h"
#include "cranes.h"
#include "camera.h"
#include "general.h"
#include "modelindices.h"
#include "modelinfo.h"
#include "playerinfo.h"
#include "ptrlist.h"
#include "render.h"
#include "timer.h"
#include "world.h"
#include "worldstream.h"

extern "C" void *memset(void *dst, int c, size_t size);
CPlayerPed *FindPlayerPed();
CVector FindPlayerCoors();
bool Draw3DLine(int v0, int v1);
#include "audiomanager.h"
#include "sampman.h"

int32 CCranes::NumCranes = 0;
uint32 CCranes::CarsCollectedMilitaryCrane = 0;
//! GUESS: some object whose constructor stores nothing stood here, of which kind is not known
CVector2D gUnkCranes;
extern uint32 TimerForCamInterpolation;

#define IS_CRANE(ent) \
	((ent)->GetModelIndex() == gpModelIndices->MODELID_CRANE_1 || \
		(ent)->GetModelIndex() == gpModelIndices->MODELID_CRANE_2 || \
		(ent)->GetModelIndex() == gpModelIndices->MODELID_CRANE_3 || \
		(ent)->GetModelIndex() == gpModelIndices->MODELID_CRANE_4 || \
		(ent)->GetModelIndex() == gpModelIndices->MODELID_CRANE_5 || \
		(ent)->GetModelIndex() == gpModelIndices->MODELID_CRANE_6)

void
CCranes::SetupForSinglePlayer()
{
	DebugPrintf("setting up the cranes for single player\n");
	for (int32 i = 0; i < NumCranes; i++) {
		aCranes[i].m_nCraneStatus = aCranes[i].m_nSavedStatus;
		aCranes[i].m_nCraneState = aCranes[i].m_nSavedState;
		aCranes[i].InitialiseHook();
	}
}

void
CCranes::InitCranes()
{
	DebugPrintf("init cranes\n");
	if (NumCranes != 0) {
		SetupForSinglePlayer();
		return;
	}
	NumCranes = 0;
	CarsCollectedMilitaryCrane = 0;
	for (int16 i = 0; i < NUMSECTORS_X; i++)
		for (int16 j = 0; j < NUMSECTORS_Y; j++)
			for (CPtrNode *node = CWorld::GetSector(j, i)->m_lists[ENTITYLIST_BUILDINGS].first; node;
				node = node->next) {
				CEntity *ent = (CEntity *)node->item;
				if (IS_CRANE(ent))
					AddThisOneCrane(ent);
			}
	for (CPtrNode *node = CWorld::GetBigBuildingList(1).first; node; node = node->next) {
		CEntity *ent = (CEntity *)node->item;
		if (IS_CRANE(ent))
			AddThisOneCrane(ent);
	}
}

void
CCranes::AddThisOneCrane(CEntity *ent)
{
	ent->ResetOrientation();
	if (NumCranes >= NUM_CRANES)
		return;
	memset(&aCranes[NumCranes], 0, sizeof(CCrane));
	aCranes[NumCranes].m_pCraneEntity = ent;
	aCranes[NumCranes].m_nCraneStatus = CCrane::NONE;
	aCranes[NumCranes].m_fHookAngle = NumCranes;
	while (aCranes[NumCranes].m_fHookAngle > 6.283f)
		aCranes[NumCranes].m_fHookAngle -= 6.283f;
	aCranes[NumCranes].m_fHookOffset = 20.0f;
	aCranes[NumCranes].m_fHookHeight = 20.0f;
	aCranes[NumCranes].m_nTimeForNextCheck = 0;
	aCranes[NumCranes].m_nCraneState = CCrane::IDLE;
	aCranes[NumCranes].m_bWasMilitaryCrane = false;
	if (ent->GetModelIndex() == gpModelIndices->MODELID_CRANE_1)
		aCranes[NumCranes].m_bIsTop = false;
	else
		aCranes[NumCranes].m_bIsTop = true;
	aCranes[NumCranes].InitialiseHook();
	NumCranes++;
}

void
CCrane::InitialiseHook()
{
	if (m_pCraneEntity->GetModelIndex() == gpModelIndices->MODELID_CRANE_1 && m_pCraneEntity->GetPosition().y > 0.0f) {
		CObject *hook = new CObject(gpModelIndices->MI_MAGNET, false);
		hook->bUsesCollision = false;
		hook->ObjectCreatedBy = MISSION_OBJECT;
		hook->bExplosionProof = true;
		hook->bAffectedByGravity = false;
		m_pHook = hook;
		CalcHookCoordinates(&m_vecHookInitPos.x, &m_vecHookInitPos.y, &m_vecHookInitPos.z);
		CalcHookCoordinates(&m_vecHookCurPos.x, &m_vecHookCurPos.y, &m_vecHookCurPos.z);
		SetHookMatrix();
	} else
		m_pHook = nil;
}

void
CCranes::ActivateCrane(float infX, float supX, float infY, float supY, float dropOffX, float dropOffY, float dropOffZ,
	float heading, bool isCrusher, bool isMilitary, float posX, float posY)
{
	int32 index = -1;
	float minDistance = 99999.9f;
	float x, y;
	if (posX > -10000.0f && posY > -10000.0f) {
		x = posX;
		y = posY;
	} else {
		x = dropOffX;
		y = dropOffY;
	}
	for (int32 i = 0; i < NumCranes; i++) {
		float distance = Sqrt(
			SQR(x - aCranes[i].m_pCraneEntity->GetPosition().x) + SQR(y - aCranes[i].m_pCraneEntity->GetPosition().y));
		if (distance < minDistance && distance < 100.0f) {
			minDistance = distance;
			index = i;
		}
	}
	aCranes[index].m_fPickupX1 = infX;
	aCranes[index].m_fPickupX2 = supX;
	aCranes[index].m_fPickupY1 = infY;
	aCranes[index].m_fPickupY2 = supY;
	aCranes[index].m_vecDropoffTarget.x = dropOffX;
	aCranes[index].m_vecDropoffTarget.y = dropOffY;
	aCranes[index].m_vecDropoffTarget.z = dropOffZ;
	aCranes[index].m_nCraneStatus = CCrane::ACTIVATED;
	aCranes[index].m_pVehiclePickedUp = nil;
	aCranes[index].m_nVehiclesCollected = 0;
	aCranes[index].m_fDropoffHeading = heading;
	aCranes[index].m_bIsCrusher = isCrusher;
	aCranes[index].m_bIsMilitaryCrane = isMilitary;
	aCranes[index].m_bWasMilitaryCrane = isMilitary || aCranes[index].m_bWasMilitaryCrane;
	aCranes[index].m_nTimeForNextCheck = 0;
	aCranes[index].m_nCraneState = CCrane::IDLE;
	float z;
	if (isCrusher)
		z = -0.951f;
	else if (isMilitary)
		z = 10.7862f;
	else
		z = CWorld::FindGroundZForCoord((infX + supX) / 2.0f, (infY + supY) / 2.0f);
	aCranes[index].FindParametersForTarget((infX + supX) / 2.0f, (infY + supY) / 2.0f, z,
		&aCranes[index].m_fPickupAngle, &aCranes[index].m_fPickupDistance, &aCranes[index].m_fPickupHeight);
	aCranes[index].FindParametersForTarget(dropOffX, dropOffY, dropOffZ, &aCranes[index].m_fDropoffAngle,
		&aCranes[index].m_fDropoffDistance, &aCranes[index].m_fDropoffHeight);
}

void
CCranes::DeActivateCrane(float x, float y)
{
	int32 index = -1;
	float minDistance = 99999.9f;
	for (int32 i = 0; i < NumCranes; i++) {
		float distance = Sqrt(
			SQR(x - aCranes[i].m_pCraneEntity->GetPosition().x) + SQR(y - aCranes[i].m_pCraneEntity->GetPosition().y));
		if (distance < minDistance && distance < 100.0f) {
			minDistance = distance;
			index = i;
		}
	}
	aCranes[index].m_nCraneStatus = CCrane::DEACTIVATED;
	aCranes[index].m_nCraneState = CCrane::IDLE;
}

bool
CCranes::IsThisCarPickedUp(float x, float y, CVehicle *vehicle)
{
	bool result = false;
	for (int16 i = 0; i < NumCranes; i++) {
		float distance = Sqrt(
			SQR(x - aCranes[i].m_pCraneEntity->GetPosition().x) + SQR(y - aCranes[i].m_pCraneEntity->GetPosition().y));
		if (distance < 100.0f)
			if (vehicle == aCranes[i].m_pVehiclePickedUp)
				if (aCranes[i].m_nCraneState == CCrane::LIFTING_TARGET ||
					aCranes[i].m_nCraneState == CCrane::ROTATING_TARGET)
					result = true;
	}
	return result;
}

void
CCranes::UpdateCranes()
{
	for (int16 i = 0; i < NumCranes; i++) {
		if (aCranes[i].m_bIsTop || aCranes[i].m_bIsCrusher ||
			(TheCamera.GetPosition().x + 300.0f > aCranes[i].m_pCraneEntity->GetPosition().x &&
				TheCamera.GetPosition().x - 300.0f < aCranes[i].m_pCraneEntity->GetPosition().x &&
				TheCamera.GetPosition().y + 300.0f > aCranes[i].m_pCraneEntity->GetPosition().y &&
				TheCamera.GetPosition().y - 300.0f < aCranes[i].m_pCraneEntity->GetPosition().y))
			aCranes[i].Update();
	}
}

void
CCranes::RenderCables()
{
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, (void *)0);
	for (int32 i = 0; i < NumCranes; i++) {
		if (aCranes[i].m_pHook && TheCamera.GetPosition().x + 300.0f > aCranes[i].m_pCraneEntity->GetPosition().x &&
			TheCamera.GetPosition().x - 300.0f < aCranes[i].m_pCraneEntity->GetPosition().x &&
			TheCamera.GetPosition().y + 300.0f > aCranes[i].m_pCraneEntity->GetPosition().y &&
			TheCamera.GetPosition().y - 300.0f < aCranes[i].m_pCraneEntity->GetPosition().y) {
			CVector hook = aCranes[i].m_pHook->GetPosition();
			TempVertexBuffer[0].SetRGBA(0, 0, 0, 127);
			TempVertexBuffer[1].SetRGBA(0, 0, 0, 127);
			CVector top(23.832f, 0.0f, 8.437f);
			top = Multiply3x3(*aCranes[i].m_pCraneEntity, top);
			top += aCranes[i].m_pCraneEntity->GetPosition();
			TempVertexBuffer[0].SetPos(hook.x, hook.y, hook.z);
			TempVertexBuffer[1].SetPos(top.x, top.y, top.z);
			REPLAY(ReplayKey((uintptr)&aCranes[i]);)
			if (Draw3DBegin(TempVertexBuffer, 2, nil, 0)) {
				Draw3DLine(0, 1);
				Draw3DEnd();
			}
			REPLAY(ReplayKey(0);)
		}
	}
}

// Moves a part that the level renderer draws. Name ours
//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
SetAnimatedMatrix(cWorldStream &stream, int32 i, const CMatrix &matrix)
{
	stream.m_animated[i].changed = 1;
	stream.m_animated[i].original = matrix;
}

void
CCrane::Update()
{
	bool process = false;
	if ((m_nCraneStatus == ACTIVATED || m_nCraneStatus == DEACTIVATED) &&
			Abs(TheCamera.GetGameCamPosition().x - m_pCraneEntity->GetPosition().x) < 150.0f &&
			Abs(TheCamera.GetGameCamPosition().y - m_pCraneEntity->GetPosition().y) < 150.0f ||
		m_nCraneState != IDLE)
		process = true;

	if (process) {
		switch (m_nCraneState) {
		case GOING_TOWARDS_TARGET:
			if (m_pVehiclePickedUp == nil)
				m_nCraneState = IDLE;
			else {
				if (m_pVehiclePickedUp->GetPosition().x < m_fPickupX1 ||
					m_pVehiclePickedUp->GetPosition().x > m_fPickupX2 ||
					m_pVehiclePickedUp->GetPosition().y < m_fPickupY1 ||
					m_pVehiclePickedUp->GetPosition().y > m_fPickupY2 || m_pVehiclePickedUp->pDriver ||
					Abs(m_pVehiclePickedUp->m_vecMoveSpeed.x) > 0.01f ||
					Abs(m_pVehiclePickedUp->m_vecMoveSpeed.y) > 0.01f ||
					Abs(m_pVehiclePickedUp->m_vecMoveSpeed.z) > 0.01f ||
					FindPlayerPed()->m_nPedState == PED_ENTER_CAR &&
						FindPlayerPed()->m_carInObjective == m_pVehiclePickedUp) {
					m_pVehiclePickedUp = nil;
					m_nCraneState = IDLE;
				} else {
					float angle, offset, height;
					FindParametersForTarget(m_pVehiclePickedUp->GetPosition().x, m_pVehiclePickedUp->GetPosition().y,
						m_pVehiclePickedUp->GetPosition().z + m_pVehiclePickedUp->GetColModel()->boundingBox.max.z,
						&angle, &offset, &height);
					if (GoTowardsTarget(angle, offset, height)) {
						if (SQR(m_pVehiclePickedUp->GetPosition().x - m_vecHookCurPos.x) +
								SQR(m_pVehiclePickedUp->GetPosition().y - m_vecHookCurPos.y) +
								SQR(m_pVehiclePickedUp->GetPosition().z +
									m_pVehiclePickedUp->GetColModel()->boundingBox.max.z - m_vecHookCurPos.z) <
							SQR(0.5f)) {
							m_nCraneState = GOING_TOWARDS_TARGET_ONLY_HEIGHT;
							m_vecHookVelocity.x *= 0.4f;
							m_vecHookVelocity.y *= 0.4f;
							m_pVehiclePickedUp->bLightsOn = false;
							m_pVehiclePickedUp->bUsesCollision = false;
							if (m_bIsCrusher)
								m_pVehiclePickedUp->bCollisionProof = true;
							cAudioManager &audio = AudioManager;
							int32 distSq = audio.GetDistanceSquared(m_pHook->GetPosition());
							if (distSq < 100 * 100) {
								int32 volume = audio.ComputeVolume(100, 100.0f * 100.0f, Sqrt(distSq));
								if (volume > 0)
									audio.DirectlyEnqueueSample(SFX_COL_CAR_5, 0, 0, 1,
										SampleManager.GetSampleBaseFrequency(SFX_COL_CAR_5), volume, 35, 0);
							}
						}
					}
				}
			}
			break;
		case IDLE:
			if (GoTowardsTarget(m_fPickupAngle, m_fPickupDistance, GetHeightToPickup()) &&
				CTimer::GetTimeInMilliseconds() > m_nTimeForNextCheck) {
				CWorld::AdvanceCurrentScanCode();
				uint32 xstart = CWorld::GetSectorIndex(m_fPickupX1);
				uint32 ystart = CWorld::GetSectorIndex(m_fPickupY1);
				uint32 xend = CWorld::GetSectorIndex(m_fPickupX2);
				uint32 yend = CWorld::GetSectorIndex(m_fPickupY2);
				for (uint32 i = xstart; i <= xend; i++)
					for (uint32 j = ystart; j <= yend; j++) {
						FindCarInSectorList(&CWorld::GetSector(i, j)->m_lists[ENTITYLIST_VEHICLES]);
						FindCarInSectorList(&CWorld::GetSector(i, j)->m_lists[ENTITYLIST_VEHICLES_OVERLAP]);
					}
			}
			break;
		case GOING_TOWARDS_TARGET_ONLY_HEIGHT:
			RotateCarriedCarProperly();
			if (GoTowardsHeightTarget(GetHeightToPickupHeight(), 0.3f))
				m_nCraneState = LIFTING_TARGET;
			TimerForCamInterpolation = CTimer::GetTimeInMilliseconds();
			if (m_pVehiclePickedUp == nil || m_pVehiclePickedUp->pDriver) {
				m_pVehiclePickedUp = nil;
				m_nCraneState = IDLE;
			}
			break;
		case LIFTING_TARGET:
			RotateCarriedCarProperly();
			if (GoTowardsTarget(m_fDropoffAngle, m_fDropoffDistance, GetHeightToDropoff(), 0.3f))
				m_nCraneState = ROTATING_TARGET;
			if (m_pVehiclePickedUp == nil || m_pVehiclePickedUp->pDriver) {
				m_pVehiclePickedUp = nil;
				m_nCraneState = IDLE;
			}
			break;
		case ROTATING_TARGET: {
			bool rotateFinished = RotateCarriedCarProperly();
			bool movementFinished = GoTowardsTarget(m_fDropoffAngle, m_fDropoffDistance, m_fDropoffHeight, 0.3f);
			if (movementFinished && rotateFinished) {
				float distanceFromPlayer = m_pVehiclePickedUp
					? Sqrt((FindPlayerCoors().x - m_pVehiclePickedUp->GetPosition().x) *
							  (FindPlayerCoors().x - m_pVehiclePickedUp->GetPosition().x) +
						  (FindPlayerCoors().y - m_pVehiclePickedUp->GetPosition().y) *
							  (FindPlayerCoors().y - m_pVehiclePickedUp->GetPosition().y))
					: 0.0f;
				if (distanceFromPlayer > 5.0f || !m_bWasMilitaryCrane) {
					m_nCraneState = DROPPING_TARGET;
					if (m_pVehiclePickedUp) {
						m_pVehiclePickedUp->bUsesCollision = true;
						m_pVehiclePickedUp->m_nStaticFrames = 0;
						m_nVehiclesCollected++;
						if (m_bIsMilitaryCrane) {
							CCranes::RegisterCarForMilitaryCrane(m_pVehiclePickedUp->GetModelIndex());
							if (!CCranes::HaveAllCarsBeenCollectedByMilitaryCrane()) {
								CWorld::Players[CWorld::PlayerInFocus].m_nMoney += 1500;
								CGarages::TriggerMessage("GA_10", 1500, 4000, -1);
							}
							CWorld::Remove(m_pVehiclePickedUp);
							delete m_pVehiclePickedUp;
						}
					}
					m_pVehiclePickedUp = nil;
				}
			}
			break;
		}
		case DROPPING_TARGET: {
			float speed = m_bIsCrusher ? 0.6f : 0.3f;
			if (GoTowardsTarget(m_fDropoffAngle, m_fDropoffDistance, GetHeightToDropoffHeight(), speed)) {
				m_nCraneState = IDLE;
				m_nTimeForNextCheck = CTimer::GetTimeInMilliseconds() + 10000;
			}
			break;
		}
		}

		float x, y, z;
		CalcHookCoordinates(&x, &y, &z);
		m_vecHookVelocity.x += (x - m_vecHookCurPos.x) * CTimer::GetTimeStep() * 0.001f;
		m_vecHookVelocity.y += (y - m_vecHookCurPos.y) * CTimer::GetTimeStep() * 0.001f;
		float damping = Pow(0.98f, CTimer::GetTimeStep());
		m_vecHookVelocity.x *= damping;
		m_vecHookVelocity.y *= damping;
		m_vecHookCurPos.x += m_vecHookVelocity.x * CTimer::GetTimeStep();
		m_vecHookCurPos.y += m_vecHookVelocity.y * CTimer::GetTimeStep();
		m_vecHookCurPos.z = z;
		switch (m_nCraneState) {
		case LIFTING_TARGET:
		case GOING_TOWARDS_TARGET_ONLY_HEIGHT:
		case ROTATING_TARGET:
			if (m_pVehiclePickedUp) {
				m_pVehiclePickedUp->SetPosition(m_vecHookCurPos.x, m_vecHookCurPos.y,
					(m_vecHookCurPos.z - m_pVehiclePickedUp->GetColModel()->boundingBox.max.z));
				m_pVehiclePickedUp->SetMoveSpeed(0.0f, 0.0f, 0.0f);
				CVector up;
				up.z = 20.0f;
				up.x = x - m_vecHookCurPos.x;
				up.y = y - m_vecHookCurPos.y;
				up.Normalise();
				CVector right, forward;
				right = CrossProduct(m_pVehiclePickedUp->GetForward(), up);
				forward = CrossProduct(up, right);
				m_pVehiclePickedUp->rx = right.x;
				m_pVehiclePickedUp->ry = right.y;
				m_pVehiclePickedUp->rz = right.z;
				m_pVehiclePickedUp->fx = forward.x;
				m_pVehiclePickedUp->fy = forward.y;
				m_pVehiclePickedUp->fz = forward.z;
				m_pVehiclePickedUp->ux = up.x;
				m_pVehiclePickedUp->uy = up.y;
				m_pVehiclePickedUp->uz = up.z;
			}
			break;
		}
	} else {
		int32 rnd = (m_pCraneEntity->m_randomSeed + (CTimer::GetTimeInMilliseconds() >> 11)) & 0xF;
		if (rnd < 4) {
			m_fHookAngle -= 0.002f * CTimer::GetTimeStep();
			if (m_fHookAngle < 0.0f)
				m_fHookAngle += 6.283f;
		} else if (rnd > 5 && rnd < 12) {
			m_fHookAngle += 0.002f * CTimer::GetTimeStep();
			if (m_fHookAngle > 6.283f)
				m_fHookAngle -= 6.283f;
		}
		CalcHookCoordinates(&m_vecHookCurPos.x, &m_vecHookCurPos.y, &m_vecHookCurPos.z);
		m_vecHookVelocity.x = m_vecHookVelocity.y = 0.0f;
	}

	float c = Cos(m_fHookAngle);
	float s = Sin(m_fHookAngle);
	m_pCraneEntity->GetRight().x = c;
	m_pCraneEntity->GetForward().y = c;
	m_pCraneEntity->GetRight().y = s;
	m_pCraneEntity->GetForward().x = -s;
	m_pCraneEntity->UpdateRW();
	m_pCraneEntity->UpdateRslNode();
	if (m_bIsCrusher && m_pCraneEntity->GetPosition().y > 0.0f &&
		m_pCraneEntity->GetModelIndex() == gpModelIndices->MODELID_CRANE_1)
		if (WorldStream.m_animated[6].active) {
			SetAnimatedMatrix(WorldStream, 6, *m_pCraneEntity);
		}
	SetHookMatrix();
}

bool
CCrane::RotateCarriedCarProperly()
{
	if (m_fDropoffHeading > 0.0f && m_pVehiclePickedUp) {
		float angleDelta = m_fDropoffHeading -
			CGeneral::GetATanOfXY(m_pVehiclePickedUp->GetForward().x, m_pVehiclePickedUp->GetForward().y);
		while (angleDelta < -(PI / 2.0f))
			angleDelta += PI;
		while (angleDelta > (PI / 2.0f))
			angleDelta -= PI;
		float deltaThisFrame = CTimer::GetTimeStep() * 0.0035f;
		if (AbsRef(angleDelta) > deltaThisFrame) {
			if (angleDelta < 0.0f)
				m_pVehiclePickedUp->RotateZ(-deltaThisFrame);
			else
				m_pVehiclePickedUp->RotateZ(deltaThisFrame);
			return false;
		}
	}
	return true;
}

void
CCrane::FindCarInSectorList(CPtrList *list)
{
	CPtrNode *node = list->first;
	while (node) {
		CVehicle *vehicle = (CVehicle *)node->item;
		node = node->next;
		if (vehicle->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		vehicle->m_scanCode = CWorld::GetCurrentScanCode();
		if (vehicle->GetPosition().x > m_fPickupX1 && vehicle->GetPosition().x < m_fPickupX2 &&
			vehicle->GetPosition().y > m_fPickupY1 && vehicle->GetPosition().y < m_fPickupY2 &&
			vehicle->pDriver == nil && Abs(vehicle->m_vecMoveSpeed.x) < 0.01f &&
			Abs(vehicle->m_vecMoveSpeed.y) < 0.01f && Abs(vehicle->m_vecMoveSpeed.z) < 0.01f &&
			(vehicle->m_vehType == VEHICLE_TYPE_CAR || vehicle->m_vehType == VEHICLE_TYPE_BIKE) &&
			vehicle->GetStatus() != STATUS_WRECKED && vehicle->m_fHealth >= 250.0f) {
			if (DoesCranePickUpThisCarType(vehicle->GetModelIndex()) &&
				(!m_bIsMilitaryCrane || !CCranes::DoesMilitaryCraneHaveThisOneAlready(vehicle->GetModelIndex()))) {
				m_pVehiclePickedUp = vehicle;
				vehicle->RegisterReference((CEntity **)&m_pVehiclePickedUp);
				m_nCraneState = GOING_TOWARDS_TARGET;
			} else if (!vehicle->bCraneMessageDone) {
				vehicle->bCraneMessageDone = true;
				if (m_bIsMilitaryCrane) {
					if (DoesCranePickUpThisCarType(vehicle->GetModelIndex()))
						CGarages::TriggerMessage("GA_20", -1, 4000, -1); // We got more of these than we can shift.
					else
						CGarages::TriggerMessage("GA_19", -1, 4000, -1); // We're not interested in that model.
				} else
					CGarages::TriggerMessage("CR_1", -1, 4000, -1); // Crane cannot lift this vehicle.
			}
		}
	}
}

bool
CCrane::DoesCranePickUpThisCarType(uint32 mi)
{
	if (m_bIsCrusher) {
		if (mi == MI_FIRETRUCK || mi == MI_TRASH || mi == MI_SECURICA || mi == MI_BUS || mi == MI_DODO ||
			mi == MI_COACH || mi == MI_ENFORCER || mi == MI_FLATBED || mi == MI_LINERUN || mi == MI_RHINO)
			return false;
		return true;
	}
	if (m_bIsMilitaryCrane) {
		if (mi == MI_FIRETRUCK || mi == MI_AMBULAN || mi == MI_ENFORCER || mi == MI_FBICAR || mi == MI_RHINO ||
			mi == MI_BARRACKS || mi == MI_POLICE)
			return true;
		return false;
	}
	return true;
}

bool
CCranes::DoesMilitaryCraneHaveThisOneAlready(uint32 mi)
{
	switch (mi) {
	case MI_FIRETRUCK:
		if (CarsCollectedMilitaryCrane & 1)
			return true;
		break;
	case MI_AMBULAN:
		if (CarsCollectedMilitaryCrane & 2)
			return true;
		break;
	case MI_ENFORCER:
		if (CarsCollectedMilitaryCrane & 4)
			return true;
		break;
	case MI_FBICAR:
		if (CarsCollectedMilitaryCrane & 8)
			return true;
		break;
	case MI_RHINO:
		if (CarsCollectedMilitaryCrane & 0x10)
			return true;
		break;
	case MI_BARRACKS:
		if (CarsCollectedMilitaryCrane & 0x20)
			return true;
		break;
	case MI_POLICE:
		if (CarsCollectedMilitaryCrane & 0x40)
			return true;
		break;
	}
	return false;
}

bool
CCranes::RegisterCarForMilitaryCrane(uint32 mi)
{
	switch (mi) {
	case MI_FIRETRUCK: CarsCollectedMilitaryCrane |= 1; break;
	case MI_AMBULAN: CarsCollectedMilitaryCrane |= 2; break;
	case MI_ENFORCER: CarsCollectedMilitaryCrane |= 4; break;
	case MI_FBICAR: CarsCollectedMilitaryCrane |= 8; break;
	case MI_RHINO: CarsCollectedMilitaryCrane |= 0x10; break;
	case MI_BARRACKS: CarsCollectedMilitaryCrane |= 0x20; break;
	case MI_POLICE: CarsCollectedMilitaryCrane |= 0x40; break;
	}
	return false;
}

bool
CCranes::HaveAllCarsBeenCollectedByMilitaryCrane()
{
	return (CarsCollectedMilitaryCrane & 0x7F) == 0x7F;
}

bool
CCrane::GoTowardsTarget(float angleToTarget, float distanceToTarget, float targetHeight, float speedMultiplier)
{
	bool angleFinished, offsetFinished, heightFinished;
	float change;

	float delta = angleToTarget - m_fHookAngle;
	while (delta > 3.1415f)
		delta -= 6.283f;
	while (delta < -3.1415f)
		delta += 6.283f;
	change = CTimer::GetTimeStep() * speedMultiplier * 0.004f;
	if (AbsRef(delta) < change) {
		m_fHookAngle = angleToTarget;
		angleFinished = true;
	} else {
		if (delta < 0.0f) {
			m_fHookAngle -= change;
			if (m_fHookAngle < 0.0f)
				m_fHookAngle += 6.283f;
		} else {
			m_fHookAngle += change;
			if (m_fHookAngle > 6.283f)
				m_fHookAngle -= 6.283f;
		}
		angleFinished = false;
	}

	delta = distanceToTarget - m_fHookOffset;
	change = CTimer::GetTimeStep() * speedMultiplier * 0.1f;
	if (AbsRef(delta) < change) {
		m_fHookOffset = distanceToTarget;
		offsetFinished = true;
	} else {
		if (delta < 0.0f)
			m_fHookOffset -= change;
		else
			m_fHookOffset += change;
		offsetFinished = false;
	}

	delta = targetHeight - m_fHookHeight;
	change = CTimer::GetTimeStep() * speedMultiplier * 0.06f;
	if (AbsRef(delta) < change) {
		m_fHookHeight = targetHeight;
		heightFinished = true;
	} else {
		if (delta < 0.0f)
			m_fHookHeight -= change;
		else
			m_fHookHeight += change;
		heightFinished = false;
	}
	return angleFinished && offsetFinished && heightFinished;
}

bool
CCrane::GoTowardsHeightTarget(float targetHeight, float speedMultiplier)
{
	float heightDelta = targetHeight - m_fHookHeight;
	float heightChange = CTimer::GetTimeStep() * speedMultiplier * 0.06f;
	if (Abs(heightDelta) < heightChange) {
		m_fHookHeight = targetHeight;
		return true;
	}
	if (heightDelta < 0.0f)
		m_fHookHeight -= heightChange;
	else
		m_fHookHeight += heightChange;
	return false;
}

void
CCrane::FindParametersForTarget(float x, float y, float z, float *angle, float *distance, float *height)
{
	*angle = CGeneral::GetATanOfXY(x - m_pCraneEntity->GetPosition().x, y - m_pCraneEntity->GetPosition().y);
	*distance = Sqrt(SQR(x - m_pCraneEntity->GetPosition().x) + SQR(y - m_pCraneEntity->GetPosition().y));
	*height = z;
}

void
CCrane::CalcHookCoordinates(float *x, float *y, float *z)
{
	float c = Cos(m_fHookAngle);
	float s = Sin(m_fHookAngle);
	*x = m_pCraneEntity->GetPosition().x + c * m_fHookOffset;
	*y = m_pCraneEntity->GetPosition().y + s * m_fHookOffset;
	*z = m_fHookHeight;
}

void
CCrane::SetHookMatrix()
{
	if (m_pHook == nil)
		return;
	m_pHook->SetPosition(m_vecHookCurPos.x, m_vecHookCurPos.y, m_vecHookCurPos.z);
	CVector up(m_vecHookInitPos.x - m_vecHookCurPos.x, m_vecHookInitPos.y - m_vecHookCurPos.y, 20.0f);
	up.Normalise();
	CVector right, forward;
	right = CrossProduct(CVector(0.0f, 1.0f, 0.0f), up);
	forward = CrossProduct(up, right);
	m_pHook->rx = right.x;
	m_pHook->ry = right.y;
	m_pHook->rz = right.z;
	m_pHook->fx = forward.x;
	m_pHook->fy = forward.y;
	m_pHook->fz = forward.z;
	m_pHook->ux = up.x;
	m_pHook->uy = up.y;
	m_pHook->uz = up.z;
	m_pHook->SetOrientation(0.0f, 0.0f, -(PI / 2.0f));
	m_pHook->UpdateRW();
	m_pHook->UpdateRslNode();
	m_pHook->RemoveAndAdd();
}

bool
CCranes::IsThisCarBeingCarriedByAnyCrane(CVehicle *vehicle)
{
	for (int32 i = 0; i < NumCranes; i++)
		if (aCranes[i].m_pVehiclePickedUp == vehicle)
			switch (aCranes[i].m_nCraneState) {
			case CCrane::LIFTING_TARGET:
			case CCrane::GOING_TOWARDS_TARGET_ONLY_HEIGHT:
			case CCrane::ROTATING_TARGET: return true;
			}
	return false;
}

bool
CCranes::IsThisCarBeingTargettedByAnyCrane(CVehicle *vehicle)
{
	for (int32 i = 0; i < NumCranes; i++)
		if (aCranes[i].m_pVehiclePickedUp == vehicle)
			return true;
	return false;
}

CCrane CCranes::aCranes[NUM_CRANES];
uint32 TimerForCamInterpolation;
