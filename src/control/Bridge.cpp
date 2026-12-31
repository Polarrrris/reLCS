// Bridge.cpp: the lift bridge between Portland and Staunton
#include "bridge.h"
#include "modelindices.h"
#include "pathfind.h"
#include "pools.h"
#include "timer.h"
#include "worldstream.h"

int32 CBridge::State;
CEntity *CBridge::pLiftPart;
float CBridge::OldLift;
CEntity *CBridge::pWeight;
CEntity *CBridge::pLiftRoad;
float CBridge::DefaultZLiftPart;
float CBridge::DefaultZLiftRoad;
float CBridge::DefaultZLiftWeight;
int32 CBridge::OldState;
uint32 CBridge::TimeOfBridgeBecomingOperational;

#define LIFT_HEIGHT 25.0f

void
CBridge::Init()
{
	FindBridgeEntities();
	OldLift = -1.0f;
	State = STATE_BRIDGE_LOCKED;
	if (pLiftPart && pWeight) {
		DefaultZLiftPart = pLiftPart->GetPosition().z;
		if (pLiftRoad)
			DefaultZLiftRoad = pLiftRoad->GetPosition().z;
		DefaultZLiftWeight = pWeight->GetPosition().z;
		gpThePaths->SetLinksBridgeLights(-330.0f, -230.0f, -700.0f, -588.0f, true);
	}
}

// Parts of the bridge that the level renderer draws. Names ours
//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
SetAnimatedPosition(cWorldStream &stream, int32 i, const CVector &pos)
{
	stream.m_animated[i].changed = 1;
	stream.m_animated[i].original.SetTranslate(pos.x, pos.y, pos.z);
}
#define MOVE_ANIMATED(i, op) \
	if (WorldStream.m_animated[i].active) \
		SetAnimatedPosition( \
			WorldStream, i, WorldStream.m_animated[i].matrix.GetPosition() op CVector(0.0f, 0.0f, lift));

void
CBridge::Update()
{
	if (pLiftPart == nil || pWeight == nil)
		return;

	OldState = State;
	float lift;
	if (State == STATE_BRIDGE_LOCKED) {
		lift = LIFT_HEIGHT;
		TimeOfBridgeBecomingOperational = 0;
	} else if (State == STATE_BRIDGE_ALWAYS_UNLOCKED) {
		lift = 0.0f;
		TimeOfBridgeBecomingOperational = CTimer::GetTimeInMilliseconds() - 20001;
	} else {
		if (TimeOfBridgeBecomingOperational == 0)
			TimeOfBridgeBecomingOperational = CTimer::GetTimeInMilliseconds();
		uint32 time = (CTimer::GetTimeInMilliseconds() - TimeOfBridgeBecomingOperational);
		time %= 0x20000;
		if (time < 20000) {
			State = STATE_LIFT_PART_MOVING_DOWN;
			lift = LIFT_HEIGHT - time * (LIFT_HEIGHT / 20000.0f);
		} else if (time < 80000) {
			lift = 0.0f;
			State = STATE_LIFT_PART_IS_DOWN;
		} else if (time < 90000) {
			lift = 0.0f;
			State = STATE_LIFT_PART_ABOUT_TO_MOVE_UP;
		} else if (time < 110000) {
			State = STATE_LIFT_PART_MOVING_UP;
			lift = (time - 90000) * (LIFT_HEIGHT / 20000.0f);
		} else {
			lift = LIFT_HEIGHT;
			State = STATE_LIFT_PART_IS_UP;
		}
	}

	if (lift != OldLift) {
		pLiftPart->GetPosition().z = DefaultZLiftPart + lift;
		pLiftPart->GetMatrix().UpdateRW();
		pLiftPart->UpdateRslNode();
		if (pLiftRoad) {
			pLiftRoad->GetPosition().z = DefaultZLiftRoad + lift;
			pLiftRoad->GetMatrix().UpdateRW();
			pLiftRoad->UpdateRslNode();
		}
		pWeight->GetPosition().z = DefaultZLiftWeight - lift;
		pWeight->GetMatrix().UpdateRW();
		pWeight->UpdateRslNode();
		OldLift = lift;
	}

	MOVE_ANIMATED(0, +)
	MOVE_ANIMATED(1, -)
	MOVE_ANIMATED(2, +)
	MOVE_ANIMATED(3, +)
	MOVE_ANIMATED(4, -)
	MOVE_ANIMATED(5, +)

	if (State == STATE_LIFT_PART_ABOUT_TO_MOVE_UP && OldState == STATE_LIFT_PART_IS_DOWN)
		gpThePaths->SetLinksBridgeLights(-330.0f, -230.0f, -700.0f, -588.0f, true);
	else if (State == STATE_LIFT_PART_IS_DOWN && OldState == STATE_LIFT_PART_MOVING_DOWN)
		gpThePaths->SetLinksBridgeLights(-330.0f, -230.0f, -700.0f, -588.0f, false);
}

bool
CBridge::ShouldLightsBeFlashing()
{
	return State != STATE_LIFT_PART_IS_DOWN;
}

void
CBridge::FindBridgeEntities()
{
	CPool<CBuilding, CBuilding> *pool = CPools::GetBuildingPool();
	pLiftPart = nil;
	pLiftRoad = nil;
	pWeight = nil;
	int32 i = pool->GetSize();
	while (i--) {
		CBuilding *entity = pool->GetSlot(i);
		if (entity) {
			if (entity->GetModelIndex() == gpModelIndices->MI_BRIDGELIFT)
				pLiftPart = entity;
			else if (entity->GetModelIndex() == gpModelIndices->MI_BRIDGEWEIGHT ||
				entity->GetModelIndex() == gpModelIndices->MI_BRIDGEROADSEGMENT) {
				if (entity->GetModelIndex() == gpModelIndices->MI_BRIDGEROADSEGMENT)
					pLiftRoad = entity;
				else
					pWeight = entity;
			}
		}
	}
}

bool
CBridge::ThisIsABridgeObjectMovingUp(uint32 mi)
{
	if (mi != gpModelIndices->MI_BRIDGEROADSEGMENT && mi != gpModelIndices->MI_BRIDGELIFT)
		return false;
	return State == STATE_LIFT_PART_ABOUT_TO_MOVE_UP || State == STATE_LIFT_PART_MOVING_UP;
}

void
CBridge::ForceBridgeState(uint8 state)
{
	State = state;
	switch (state) {
	case STATE_BRIDGE_ALWAYS_UNLOCKED:
		gpThePaths->SetLinksBridgeLights(-330.0f, -230.0f, -700.0f, -588.0f, false);
		break;
	case STATE_BRIDGE_LOCKED:
	case STATE_LIFT_PART_ABOUT_TO_MOVE_UP:
		gpThePaths->SetLinksBridgeLights(-330.0f, -230.0f, -700.0f, -588.0f, true);
		break;
	case STATE_LIFT_PART_MOVING_DOWN: gpThePaths->SetLinksBridgeLights(-330.0f, -230.0f, -700.0f, -588.0f, true); break;
	}
}
