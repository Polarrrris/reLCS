#include "tostring.h"
#include "effects.h"
#include "particle.h"
#include "stats.h"
#include "dmaudio.h"
#include "general.h"
#include "game.h"
#include "script.h"
#include "timer.h"
#include "world.h"
#include "object.h"
#include "modelindices.h"
#include "surface.h"
#include "script.h"

class CCarCtrl {
public:
	static void JoinCarWithRoadSystem(CVehicle *vehicle);
	static void SwitchVehicleToRealPhysics(CVehicle *vehicle);
};

extern int32 gGravityCheat; // Pad.cpp
float HIGHSPEED_ELASTICITY_MULT_PED = 2.0f, HIGHSPEED_ELASTICITY_MULT_COPCAR = 2.0f;
float PHYSICAL_SHIFT_SPEED_DAMP = 0.707f;
float gMaxSpringDamping = 0.25f, gMaxDampingImpulse = 0.999f; // names not known: 3d7518, 3d751c

#define MAX_SPEED 4.0f
CVector &LevelPos(eLevelName level);
enum { PATH_CAR, PATH_PED };
class CPathFind {
public:
	int32 FindNodeClosestToCoors(CVector coors, uint8 type, float distLimit, bool ignoreDisabled,
		bool ignoreBetweenLevels, bool ignoreFlagB4, bool bWaterPath);
	CVector FindNodeCoorsForScript(int32 id);
	float FindNodeOrientationForCarPlacement(uint32 id);
};
extern CPathFind *gpThePaths;
enum { MAX_COLLISION_POINTS = 32 };
// how many steps of at most x units the distance of this frame makes
inline float
Max(float a, const int32 &b)
{
	return MaxF(a, b);
}
#define NUMSTEPS(dist, x) ceilf((dist) * (1.0f / (x)))

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
AddPropertyDestroyed(int32 low, int32 high)
{
	uint16 r = CGeneral::GetRandomNumber();
	int32 n = CStats::PropertyDestroyed + low;
	CStats::PropertyDestroyed = n + r % (uint32)(high - low);
}
// tested in place in the original, not through a function returning bool
#define IsLightWithoutShift(id) \
	((id) == gpModelIndices->MI_TRAFFICLIGHTS || (id) == gpModelIndices->MI_SINGLESTREETLIGHTS1 || \
		(id) == gpModelIndices->MI_SINGLESTREETLIGHTS2 || (id) == gpModelIndices->MI_SINGLESTREETLIGHTS3 || \
		(id) == gpModelIndices->MI_DOUBLESTREETLIGHTS)
#define IsBodyPart(id) ((id) == MI_BODYPART1 || (id) == MI_BODYPART2)
// indices 1 to 4 of the table; the models are not identified yet
#define IsUnkLight(id) \
	((id) == gpModelIndices->MI_TRAFFICLIGHTS_PART[0] || (id) == gpModelIndices->MI_TRAFFICLIGHTS_PART[1] || \
		(id) == gpModelIndices->MI_TRAFFICLIGHTS_PART[2] || (id) == gpModelIndices->MI_TRAFFICLIGHTS_PART[3])

CPhysical::CPhysical()
{
	m_fMass = 0.1f;
	m_fTurnMass = 0.1f;
	m_fForceMultiplier = 1.0f;
	m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
	m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
	m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
	m_vecMoveSpeedAvg = CVector(0.0f, 0.0f, 0.0f);
	m_vecTurnSpeedAvg = CVector(0.0f, 0.0f, 0.0f);
	m_movingListNode = 0;
	m_nStaticFrames = 0;
	m_nCollisionRecords = 0;
	for (uint32 i = 0; i < PHYSICAL_MAX_COLLISIONRECORDS; i++)
		m_aCollisionRecords[i] = 0;
	m_bIsVehicleBeingShifted = false;
	bJustCheckCollision = false;
	m_nDamagePieceType = 0;
	m_fDamageImpulse = 0.0f;
	m_pDamageEntity = 0;
	m_vecDamageNormal = CVector(0.0f, 0.0f, 0.0f);
	unk_144 = 1;
	SetUsesCollision(true);
	m_audioEntityId = -5;
	m_phys_unused1 = 100.0f;
	m_vecCentreOfMass = CVector(0.0f, 0.0f, 0.0f);
	m_phys_unused2 = 0;
	bIsHeavy = false;
	bAffectedByGravity = true;
	bInfiniteMass = false;
	m_phy_flagA08 = false;
	bIsInWater = false;
	bHitByTrain = false;
	bSkipLineCol = false;
	m_fDistanceTravelled = 0.0f;
	m_phy_flagA20 = false;
	m_nZoneLevel = 0;
	bIsFrozen = false;
	bDontLoadCollision = false;
	unk_14A = 0;
}

CPhysical::~CPhysical() {}

CRect
CPhysical::GetBoundRect()
{
	CVector center = GetBoundCentre();
	float radius = GetBoundRadius();
	CRect rect;
	rect.left = center.x - radius;
	rect.top = center.y - radius;
	rect.right = center.x + radius;
	rect.bottom = center.y + radius;
	return rect;
}

void
CPhysical::Add()
{
	int32 x, xstart, xmid, xend;
	int32 y, ystart, ymid, yend;
	CSector *s;
	CPtrList *list;

	CRect bounds = GetBoundRect();
	xstart = CWorld::GetSectorIndex(bounds.left);
	xend = CWorld::GetSectorIndex(bounds.right);
	ystart = CWorld::GetSectorIndex(bounds.top);
	yend = CWorld::GetSectorIndex(bounds.bottom);
	xmid = CWorld::GetSectorIndexMid(bounds.left, bounds.right);
	ymid = CWorld::GetSectorIndexMid(bounds.top, bounds.bottom);

	for (y = ystart; y <= yend; y++)
		for (x = xstart; x <= xend; x++) {
			s = CWorld::GetSector(x, y);
			if (x == xmid && y == ymid)
				switch (GetType()) {
				case ENTITY_TYPE_VEHICLE: list = &s->m_lists[ENTITYLIST_VEHICLES]; break;
				case ENTITY_TYPE_PED: list = &s->m_lists[ENTITYLIST_PEDS]; break;
				case ENTITY_TYPE_OBJECT: list = &s->m_lists[ENTITYLIST_OBJECTS]; break;
				case ENTITY_TYPE_6: list = &s->m_lists[ENTITYLIST_2]; break;
				}
			else
				switch (GetType()) {
				case ENTITY_TYPE_VEHICLE: list = &s->m_lists[ENTITYLIST_VEHICLES_OVERLAP]; break;
				case ENTITY_TYPE_PED: list = &s->m_lists[ENTITYLIST_PEDS_OVERLAP]; break;
				case ENTITY_TYPE_OBJECT: list = &s->m_lists[ENTITYLIST_OBJECTS_OVERLAP]; break;
				case ENTITY_TYPE_6: list = &s->m_lists[ENTITYLIST_2]; break;
				}
			CPtrNode *node = list->InsertItem(this);
			m_entryInfoList.InsertItem(list, node, s);
		}
}

void
CPhysical::Remove()
{
	CEntryInfoNode *node = m_entryInfoList.first;
	while (node) {
		node->list->DeleteNode(node->listnode);
		CEntryInfoNode *old = node;
		node = node->next;
		m_entryInfoList.DeleteNode(old);
	}
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline CEntryInfoNode *
MakeEntryInfoNode(CPtrList *list, CPtrNode *listnode, CSector *sector)
{
	CEntryInfoNode *node = new CEntryInfoNode;
	node->list = list;
	node->listnode = listnode;
	node->sector = sector;
	return node;
}

void
CPhysical::RemoveAndAdd()
{
	int32 x, xstart, xmid, xend;
	int32 y, ystart, ymid, yend;
	CSector *s;
	CPtrList *list;

	// we'll try to recycle nodes from here
	CEntryInfoNode *next = m_entryInfoList.first;
	CEntryInfoNode *node;

	CRect bounds = GetBoundRect();
	xstart = CWorld::GetSectorIndex(bounds.left);
	ystart = CWorld::GetSectorIndex(bounds.top);
	xend = CWorld::GetSectorIndex(bounds.right);
	yend = CWorld::GetSectorIndex(bounds.bottom);

	if (xstart < 0 || xend >= 100 || ystart < 0 || ystart >= 100) {
		DebugPrintf("*****************************\n");
		DebugPrintf("ENTITY GONE OUT OF WORLD! :(\n");
		DebugPrintf("model id = %d\n", GetModelIndex());
		DebugPrintf("type = %d\n", GetType());
		DebugPrintf("bound cent = %f %f %f\n", GetBoundCentre().x, GetBoundCentre().y, GetBoundCentre().z);
		if (IsPed())
			DebugPrintf("ped created by = %d\n", ((CPed *)this)->CharCreatedBy);
		else if (IsVehicle())
			DebugPrintf("vehcile created by = %d\n", ((CVehicle *)this)->VehicleCreatedBy);
		else if (IsObject())
			DebugPrintf("object created by = %d\n", ((CObject *)this)->ObjectCreatedBy);
		else if (IsDummy())
			DebugPrintf("no dummy created by info\n");
		else
			DebugPrintf("unknown entity type to be out of world??\n");
		DebugPrintf("*****************************\n");

		// put cars and pedestrians of the game back on the nearest road or pavement
		if (IsVehicle() || (IsPed() && ((CPed *)this)->bInVehicle && ((CPed *)this)->m_pMyVehicle)) {
			if (((CVehicle *)this)->VehicleCreatedBy != MISSION_VEHICLE) { //! @bug also read when this is a ped
				CVector2D centre = LevelPos(CGame::currLevel);
				int32 node = gpThePaths->FindNodeClosestToCoors(
					CVector(centre.x, centre.y, 10.0f), PATH_CAR, 999999.9f, true, true, false, false);
				CVector pos = gpThePaths->FindNodeCoorsForScript(node);
				gpThePaths->FindNodeOrientationForCarPlacement(node);
				pos.x += 0.1f;
				pos.y += 0.1f;
				pos.z += GetDistanceFromCentreOfMassToBaseOfModel();
				Teleport(pos);
				CTheScripts::ClearSpaceForMissionEntity(pos, this);
				((CVehicle *)this)->AutoPilot.m_nCarMission = MISSION_CRUISE;
				CCarCtrl::JoinCarWithRoadSystem((CVehicle *)this);
			}
		} else if (IsPed()) {
			if (((CPed *)this)->CharCreatedBy == RANDOM_CHAR) {
				CVector2D centre = LevelPos(CGame::currLevel);
				int32 node = gpThePaths->FindNodeClosestToCoors(
					CVector(centre.x, centre.y, 10.0f), PATH_PED, 999999.9f, true, true, false, false);
				CVector pos = gpThePaths->FindNodeCoorsForScript(node);
				pos.z += GetDistanceFromCentreOfMassToBaseOfModel();
				Teleport(pos);
				CTheScripts::ClearSpaceForMissionEntity(pos, this);
			}
		} else
			return;
	}
	xmid = CWorld::GetSectorIndexMid(bounds.left, bounds.right);
	ymid = CWorld::GetSectorIndexMid(bounds.top, bounds.bottom);

	for (y = ystart; y <= yend; y++)
		for (x = xstart; x <= xend; x++) {
			s = CWorld::GetSector(x, y);
			if (x == xmid && y == ymid)
				switch (GetType()) {
				case ENTITY_TYPE_VEHICLE: list = &s->m_lists[ENTITYLIST_VEHICLES]; break;
				case ENTITY_TYPE_PED: list = &s->m_lists[ENTITYLIST_PEDS]; break;
				case ENTITY_TYPE_OBJECT: list = &s->m_lists[ENTITYLIST_OBJECTS]; break;
				case ENTITY_TYPE_6: list = &s->m_lists[ENTITYLIST_2]; break;
				}
			else
				switch (GetType()) {
				case ENTITY_TYPE_VEHICLE: list = &s->m_lists[ENTITYLIST_VEHICLES_OVERLAP]; break;
				case ENTITY_TYPE_PED: list = &s->m_lists[ENTITYLIST_PEDS_OVERLAP]; break;
				case ENTITY_TYPE_OBJECT: list = &s->m_lists[ENTITYLIST_OBJECTS_OVERLAP]; break;
				case ENTITY_TYPE_6: list = &s->m_lists[ENTITYLIST_2]; break;
				}
			if (next) {
				// If we still have old nodes, use them
				CPtrNode *listnode = next->listnode;
				next->list->RemoveNode(listnode);
				list->InsertNode(listnode);
				next->sector = s;
				next->list = list;
				next = next->next;
			} else {
				node = MakeEntryInfoNode(list, list->InsertItem(this), s);
				m_entryInfoList.InsertNode(node);
			}
		}

	// Remove old nodes we no longer need
	node = next;
	while (node) {
		node->list->DeleteNode(node->listnode);
		CEntryInfoNode *old = node;
		node = node->next;
		m_entryInfoList.DeleteNode(old);
	}
}

void
CPhysical::AddToMovingList()
{
	if (m_movingListNode == 0 && bIsStaticWaitingForCollision == false) {
		CPtrNode *node = new CPtrNode(this);
		m_movingListNode = node;
		CWorld::GetMovingEntityList().InsertNode(node);
	}
}

void
CPhysical::RemoveFromMovingList()
{
	if (m_movingListNode) {
		CWorld::GetMovingEntityList().RemoveNode(m_movingListNode);
		delete m_movingListNode;
		m_movingListNode = 0;
	}
}

void
CPhysical::ApplyMoveForce(float jx, float jy, float jz)
{
	m_vecMoveSpeed += CVector(jx, jy, jz) * (1.0f / m_fMass);
	m_vecMoveSpeed.x = Clamp(m_vecMoveSpeed.x, -MAX_SPEED, MAX_SPEED);
	m_vecMoveSpeed.y = Clamp(m_vecMoveSpeed.y, -MAX_SPEED, MAX_SPEED);
	m_vecMoveSpeed.z = Clamp(m_vecMoveSpeed.z, -MAX_SPEED, MAX_SPEED);
}

void
CPhysical::ApplyTurnForce(float jx, float jy, float jz, float px, float py, float pz)
{
	CVector com = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
	m_vecTurnSpeed += CrossProduct(CVector(px, py, pz) - com, CVector(jx, jy, jz)) * (1.0f / m_fTurnMass);
	m_vecTurnSpeed.x = Clamp(m_vecTurnSpeed.x, -MAX_SPEED, MAX_SPEED);
	m_vecTurnSpeed.y = Clamp(m_vecTurnSpeed.y, -MAX_SPEED, MAX_SPEED);
	m_vecTurnSpeed.z = Clamp(m_vecTurnSpeed.z, -MAX_SPEED, MAX_SPEED);
}

void
CPhysical::ApplyMoveSpeed()
{
	if (bIsFrozen ||
		GetMoveSpeed() !=
			GetMoveSpeed()) { //! MAYBE: probably a test for NaN; the compiler dropped the comparison, its jump is left
		m_vecMoveSpeed.x = m_vecMoveSpeed.y = m_vecMoveSpeed.z = 0.0f;
	} else {
		px += m_vecMoveSpeed.x * CTimer::GetTimeStep();
		py += m_vecMoveSpeed.y * CTimer::GetTimeStep();
		pz += m_vecMoveSpeed.z * CTimer::GetTimeStep();
	}
}

void
CPhysical::ApplyGravity()
{
	if (!bAffectedByGravity)
		return;
	if (gGravityCheat && (CPhysical *)FindPlayerVehicle() == this) {
		static CVector gravityUp(0.0f, 0.0f, 1.0f), surfaceUp(0.0f, 0.0f, 1.0f);
		CColPoint point;
		CEntity *entity;
		if (CWorld::ProcessLineOfSight(GetPosition(), GetPosition() - 2.0f * GetUp(), point, entity, true, false, false,
				false, false, false, false, false, false))
			surfaceUp = point.GetNormal();
		else
			surfaceUp = CVector(0.0f, 0.0f, 1.0f);
		float t = Clamp(CTimer::GetTimeStep() * 0.5f, 0.05f, 0.8f);
		gravityUp = gravityUp * (1.0f - t) + surfaceUp * t;
		if (gravityUp.MagnitudeSqr() < 0.1f)
			gravityUp = CVector(0.0f, 0.0f, 1.0f);
		else
			gravityUp.Normalise();
		m_vecMoveSpeed -= CTimer::GetTimeStep() * (GRAVITY * gravityUp);
		return;
	}
	m_vecMoveSpeed.z -= GRAVITY * CTimer::GetTimeStep();
}

void
CPhysical::ApplyFriction()
{
	m_vecMoveSpeed += m_vecMoveFriction;
	m_vecTurnSpeed += m_vecTurnFriction;
	m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
	m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
}

void
CPhysical::ApplyAirResistance()
{
	if (m_fAirResistance > 0.1f) {
		float f = powf(m_fAirResistance, CTimer::GetTimeStep());
		m_vecMoveSpeed *= f;
		m_vecTurnSpeed *= f;
	} else {
		float f = powf(1.0f - m_fAirResistance * m_vecMoveSpeed.Magnitude(), CTimer::GetTimeStep());
		m_vecMoveSpeed *= f;
		m_vecTurnSpeed *= 0.99f;
	}
}

void
CPhysical::ApplyFrictionMoveForce(float jx, float jy, float jz)
{
	m_vecMoveFriction += CVector(jx, jy, jz) * (1.0f / m_fMass);
}

void
CPhysical::ApplyFrictionTurnForce(float jx, float jy, float jz, float px, float py, float pz)
{
	CVector com = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
	m_vecTurnFriction += CrossProduct(CVector(px, py, pz) - com, CVector(jx, jy, jz)) * (1.0f / m_fTurnMass);
}

void
CPhysical::ProcessControl()
{
	if (!IsPed())
		bIsInWater = false;
	bHasContacted = false;
	bIsInSafePosition = false;
	bWasPostponed = false;
	bHasHitWall = false;

	if (GetStatus() == STATUS_SIMPLE)
		return;

	m_nCollisionRecords = 0;
	bHasCollided = false;
	m_nDamagePieceType = 0;
	m_fDamageImpulse = 0.0f;
	m_pDamageEntity = 0;

	if (!bIsStuck) {
		if (IsObject() || (IsPed() && !bPedPhysics)) {
			m_vecMoveSpeedAvg = (m_vecMoveSpeedAvg + m_vecMoveSpeed) / 2.0f;
			m_vecTurnSpeedAvg = (m_vecTurnSpeedAvg + m_vecTurnSpeed) / 2.0f;
			if (m_vecMoveSpeedAvg.MagnitudeSqr() < sq(CTimer::GetTimeStep() * 0.003f) &&
				m_vecTurnSpeedAvg.MagnitudeSqr() < sq(CTimer::GetTimeStep() * 0.003f)) {
				m_nStaticFrames++;
				if (m_nStaticFrames > 10) {
					m_nStaticFrames = 10;
					SetIsStatic(true);
					m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
					m_vecMoveFriction = m_vecMoveSpeed;
					m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
					m_vecTurnFriction = m_vecTurnSpeed;
					return;
				}
			} else
				m_nStaticFrames = 0;
		}
	}
	ApplyGravity();
	ApplyFriction();
	ApplyAirResistance();
}

void
CPhysical::ProcessCollision()
{
	CPed *ped = (CPed *)this;

	m_fDistanceTravelled = 0.0f;
	m_bIsVehicleBeingShifted = false;
	bSkipLineCol = false;

	if (!bUsesCollision || Is6()) {
		bIsStuck = false;
		SetIsInSafePosition(true);
		RemoveAndAdd();
		return;
	}

	if (GetStatus() == STATUS_SIMPLE) {
		if (CheckCollision_SimpleCar() && GetStatus() == STATUS_SIMPLE) {
			m_status = STATUS_PHYSICS;
			if (IsVehicle())
				CCarCtrl::SwitchVehicleToRealPhysics((CVehicle *)this);
		}
		bIsStuck = false;
		SetIsInSafePosition(true);
		RemoveAndAdd();
		return;
	}

	// Save current state
	CVector savedMoveSpeed = m_vecMoveSpeed;
	float savedElasticity = m_fElasticity;
	bool tryWholeStep = false;
	float step = 0.0f; // divided time step
	uint8 n = 1; // The number of steps we divide the time step into
	float savedTimeStep = CTimer::GetTimeStep();
	float dist;
	CMatrix savedMatrix(GetMatrix());

	if (IsPed() &&
		((dist = m_vecMoveSpeed.MagnitudeSqr() * CTimer::GetTimeStep() * CTimer::GetTimeStep()) >= 0.09f ||
			ped->IsPlayer())) {
		dist = Sqrt(dist);
		if (ped->IsPlayer()) {
			if (ped->m_pCurrentPhysSurface)
				n = (int32)Max(NUMSTEPS(2.0f * dist, 0.3f), 4);
			else
				n = (int32)Max(NUMSTEPS(2.0f * dist, 0.3f), 2);
		} else
			n = (int32)Max(NUMSTEPS(dist, 0.3f), 2);
		if (ped->IsPlayer() && bHasHitWall)
			n *= 2;
		step = savedTimeStep / n;
		if (!ped->IsPlayer())
			m_fElasticity *= HIGHSPEED_ELASTICITY_MULT_PED;
	} else if (IsVehicle()) {
		float maxStep = 0.4f;
		dist = m_vecMoveSpeed.Magnitude() * CTimer::GetTimeStep();
		if (IsPlayerStatus())
			maxStep = 0.3f;
		n = (int32)ceilf(dist / maxStep);
		if (n == 0)
			n = 1;
		step = savedTimeStep / n;
		if (n > 2) {
			const CVector &max = GetColModel()->boundingBox.max;
			const CVector &min = GetColModel()->boundingBox.min;
			float relDist = Abs(DotProduct(m_vecMoveSpeed, GetForward())) * CTimer::GetTimeStep() / (max.y - min.y);
			relDist =
				MaxF(Abs(DotProduct(m_vecMoveSpeed, GetRight())) * CTimer::GetTimeStep() / (max.x - min.x), relDist);
			relDist = MaxF(Abs(DotProduct(m_vecMoveSpeed, GetUp())) * CTimer::GetTimeStep() / (max.z - min.z), relDist);
			if (((CVehicle *)this)->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE)
				relDist *= 1.5f;
			if (relDist < 1.0f)
				tryWholeStep = true;
		}
	} else if (IsObject() && ((CObject *)this)->ObjectCreatedBy != TEMP_OBJECT) {
		int32 responsecase = ((CObject *)this)->m_nSpecialCollisionResponseCases;
		if (responsecase == COLLRESPONSE_LAMPOST) {
			CColModel *colModel = GetColModel();
			CVector speedUp = CVector(0.0f, 0.0f, 0.0f);
			CVector speedDown = speedUp;
			speedUp.z = colModel->boundingBox.max.z;
			speedDown.z = colModel->boundingBox.min.z;
			speedUp = Multiply3x3(GetMatrix(), speedUp);
			speedDown = Multiply3x3(GetMatrix(), speedDown);
			speedUp = GetSpeed(speedUp);
			speedDown = GetSpeed(speedDown);
			dist =
				Max(speedUp.MagnitudeSqr(), speedDown.MagnitudeSqr()) * CTimer::GetTimeStep() * CTimer::GetTimeStep();
			if (dist >= 0.09f) {
				dist = Sqrt(dist);
				n = (int32)NUMSTEPS(dist, 0.3f);
				step = savedTimeStep / n;
			}
		} else if (responsecase == COLLRESPONSE_UNKNOWN5) {
			dist = m_vecMoveSpeed.MagnitudeSqr() * CTimer::GetTimeStep() * CTimer::GetTimeStep();
			if (dist >= 0.1f * 0.09f) {
				dist = Sqrt(dist);
				n = (int32)NUMSTEPS(dist, 0.09f);
				step = savedTimeStep / n;
			}
		} else if (responsecase == COLLRESPONSE_SMALLBOX || responsecase == COLLRESPONSE_FENCEPART) {
			dist = m_vecMoveSpeed.MagnitudeSqr() * CTimer::GetTimeStep() * CTimer::GetTimeStep();
			if (dist >= 0.0225f) {
				dist = Sqrt(dist);
				n = (int32)NUMSTEPS(dist, 0.15f);
				step = savedTimeStep / n;
			}
		} else {
			dist = m_vecMoveSpeed.MagnitudeSqr() * CTimer::GetTimeStep() * CTimer::GetTimeStep();
			if (dist >= 0.09f) {
				dist = Sqrt(dist);
				n = (int32)NUMSTEPS(dist, 0.3f);
				step = savedTimeStep / n;
			}
		}
	}

	if (tryWholeStep) {
		// check if we can get away with one step
		ApplyMoveSpeed();
		ApplyTurnSpeed();
		GetMatrix().Reorthogonalise();
		m_bIsVehicleBeingShifted = false;
		bSkipLineCol = false;
		bJustCheckCollision = true;
		bool savedUsesCollision = bUsesCollision;
		bUsesCollision = false;
		if (!CheckCollision()) {
			bJustCheckCollision = false;
			SetUsesCollision(savedUsesCollision);
			if (IsVehicle())
				((CVehicle *)this)->bVehicleColProcessed = true;
			goto finish;
		}
		SetUsesCollision(savedUsesCollision);
		bJustCheckCollision = false;
		GetMatrix() = savedMatrix;
		m_vecMoveSpeed = savedMoveSpeed;
		if (IsVehicle() && ((CVehicle *)this)->bIsLawEnforcer)
			m_fElasticity *= HIGHSPEED_ELASTICITY_MULT_COPCAR;
	}

	for (uint16 i = 1; i < n; i++) {
		CTimer::SetTimeStep(i * step);
		ApplyMoveSpeed();
		ApplyTurnSpeed();
		if (CheckCollision()) {
			if (IsPed() && m_vecMoveSpeed.z == 0.0f && !ped->bWasStanding && ped->bIsStanding)
				savedMatrix.pz = pz;
			GetMatrix() = savedMatrix;
			CTimer::SetTimeStep(savedTimeStep);
			m_fElasticity = savedElasticity;
			return;
		}
		if (IsPed() && m_vecMoveSpeed.z == 0.0f && !ped->bWasStanding && ped->bIsStanding)
			savedMatrix.pz = pz;
		GetMatrix() = savedMatrix;
		CTimer::SetTimeStep(savedTimeStep);
		if (IsVehicle()) {
			if (((CVehicle *)this)->m_vehType == VEHICLE_TYPE_CAR) {
				for (uint16 j = 0; j < 4; j++)
					((CAutomobile *)this)->m_aSuspensionSpringRatio[j] = 1.0f;
			} else if (((CVehicle *)this)->m_vehType == VEHICLE_TYPE_BIKE) {
				for (uint16 j = 0; j < 4; j++)
					((CBike *)this)->m_aSuspensionSpringRatio[j] = 1.0f;
			}
		}
	}

	ApplyMoveSpeed();
	ApplyTurnSpeed();
	GetMatrix().Reorthogonalise();
	m_bIsVehicleBeingShifted = false;
	bSkipLineCol = false;
	if (m_vecMoveSpeed.x != 0.0f || m_vecMoveSpeed.y != 0.0f || m_vecMoveSpeed.z != 0.0f || m_vecTurnSpeed.x != 0.0f ||
		m_vecTurnSpeed.y != 0.0f || m_vecTurnSpeed.z != 0.0f || GetStatus() == STATUS_PLAYER ||
		(IsVehicle() && ((CVehicle *)this)->bRestingOnPhysical) || (IsPed() && ped->IsPlayer())) {
		if (IsVehicle())
			((CVehicle *)this)->bVehicleColProcessed = true;
		if (CheckCollision()) {
			GetMatrix() = savedMatrix;
			m_fElasticity = savedElasticity;
			return;
		}
	}
finish:
	bIsStuck = false;
	SetIsInSafePosition(true);
	bHitByTrain = false;
	m_fDistanceTravelled = (GetPosition() - savedMatrix.GetPosition()).Magnitude();
	bSkipLineCol = false;
	m_fElasticity = savedElasticity;
	RemoveAndAdd();
}

bool
CPhysical::CheckCollision()
{
	bCollisionProcessed = false;
	CWorld::AdvanceCurrentScanCode();
	for (CEntryInfoNode *node = m_entryInfoList.first; node; node = node->next)
		if (ProcessCollisionSectorList(node->sector->m_lists))
			return true;
	return false;
}

bool
CPhysical::CheckCollision_SimpleCar()
{
	bCollisionProcessed = false;
	CWorld::AdvanceCurrentScanCode();
	for (CEntryInfoNode *node = m_entryInfoList.first; node; node = node->next)
		if (ProcessCollisionSectorList_SimpleCar(node->sector))
			return true;
	return false;
}

void
CPhysical::ProcessShift()
{
	m_fDistanceTravelled = 0.0f;
	if (GetStatus() == STATUS_SIMPLE) {
		bIsStuck = false;
		SetIsInSafePosition(true);
		RemoveAndAdd();
	} else {
		CPhysical *surf;
		if (bHasHitWall &&
			((IsPed() &&
				 (surf = ((CPed *)this)->m_pCurrentPhysSurface,
					 surf == 0 || !surf->bInfiniteMass || surf->m_phy_flagA08)) ||
				CWorld::bSecondShift)) {
			m_vecMoveSpeed *= Pow(PHYSICAL_SHIFT_SPEED_DAMP, CTimer::GetTimeStep());
			m_vecTurnSpeed *= Pow(PHYSICAL_SHIFT_SPEED_DAMP, CTimer::GetTimeStep());
		}

		CMatrix matrix(GetMatrix());
		ApplyMoveSpeed();
		ApplyTurnSpeed();
		GetMatrix().Reorthogonalise();

		CWorld::AdvanceCurrentScanCode();
		CEntryInfoNode *node;
		bool hasShifted = false;
		if (IsVehicle())
			m_bIsVehicleBeingShifted = true;

		for (node = m_entryInfoList.first; node; node = node->next)
			if (ProcessShiftSectorList(node->sector->m_lists))
				hasShifted = true;
		m_bIsVehicleBeingShifted = false;
		if (hasShifted) {
			CWorld::AdvanceCurrentScanCode();
			bool hadCollision = false;
			for (node = m_entryInfoList.first; node; node = node->next)
				if (ProcessCollisionSectorList(node->sector->m_lists)) {
					hadCollision = true;
					if (!CWorld::bSecondShift) {
						GetMatrix() = matrix;
						return;
					}
				}
			if (hadCollision) {
				GetMatrix() = matrix;
				return;
			}
		}
		bIsStuck = false;
		SetIsInSafePosition(true);
		m_fDistanceTravelled = (GetPosition() - matrix.GetPosition()).Magnitude();
		RemoveAndAdd();
	}
}

void
CPhysical::AddCollisionRecord_Treadable(CEntity *ent)
{
	if (ent->IsBuilding() && ((CBuilding *)ent)->GetIsATreadable()) {}
}

void
CPhysical::AddCollisionRecord(CEntity *ent)
{
	AddCollisionRecord_Treadable(ent);
	this->bHasCollided = true;
	ent->bHasCollided = true;
	this->m_nLastTimeCollided = CTimer::GetTimeInMilliseconds();
	if (GetType() == ENTITY_TYPE_VEHICLE && ent->GetType() == ENTITY_TYPE_VEHICLE) {
		if (((CVehicle *)this)->m_nAlarmState == 0xFFFF)
			((CVehicle *)this)->m_nAlarmState = 15000;
		if (((CVehicle *)ent)->m_nAlarmState == 0xFFFF)
			((CVehicle *)ent)->m_nAlarmState = 15000;
	}
	if (bUseCollisionRecords) {
		for (int32 i = 0; i < m_nCollisionRecords; i++)
			if (m_aCollisionRecords[i] == ent)
				return;
		if (m_nCollisionRecords < PHYSICAL_MAX_COLLISIONRECORDS) {
			m_aCollisionRecords[m_nCollisionRecords] = ent;
			m_nCollisionRecords++;
		}
	}
}

bool
CPhysical::GetHasCollidedWith(CEntity *ent)
{
	if (!bUseCollisionRecords)
		return false;
	for (int32 i = 0; i < m_nCollisionRecords; i++)
		if (m_aCollisionRecords[i] == ent)
			return true;
	return false;
}

void
CPhysical::ApplyTurnSpeed()
{
	if (bIsFrozen) {
		m_vecTurnSpeed.x = m_vecTurnSpeed.y = m_vecTurnSpeed.z = 0.0f;
	} else if (m_vecTurnSpeed.x != 0.0f || m_vecTurnSpeed.y != 0.0f || m_vecTurnSpeed.z != 0.0f) {
		// moves the axes by their speed; this denormalises the matrix
		CVector turnvec = CTimer::GetTimeStep() * m_vecTurnSpeed;
		GetRight() += CrossProduct(turnvec, GetRight());
		GetForward() += CrossProduct(turnvec, GetForward());
		GetUp() += CrossProduct(turnvec, GetUp());
	}
}

bool
CPhysical::ApplyCollision(CColPoint &colpoint, float &impulse)
{
	if (bPedPhysics) {
		float speed = DotProduct(m_vecMoveSpeed, colpoint.GetNormal());
		if (speed < 0.0f) {
			impulse = -speed * m_fMass;
			m_vecMoveSpeed += colpoint.GetNormal() * impulse * (1.0f / m_fMass);
			return true;
		}
	} else {
		CVector pointpos = colpoint.point - GetPosition();
		CVector speed = GetSpeed(pointpos);
		CVector normal = colpoint.GetNormal();
		float normalSpeed = DotProduct(speed, normal);
		if (normalSpeed < 0.0f) {
			CVector com = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
			float mass = 1.0f / (1.0f / m_fMass + CrossProduct(pointpos - com, normal).MagnitudeSqr() / m_fTurnMass);
			impulse = -(m_fElasticity + 1.0f) * normalSpeed * mass;
			CVector f = normal * impulse;
			if (IsVehicle() && normal.z < 0.7f)
				f.z *= 0.3f;
			if (!bInfiniteMass) {
				ApplyMoveForce(f);
				if (!IsVehicle() || !CWorld::bNoMoreCollisionTorque)
					ApplyTurnForce(f, pointpos);
			}
			return true;
		}
	}
	return false;
}

bool
CPhysical::ApplyCollision(CPhysical *B, CColPoint &colpoint, float &impulseA, float &impulseB)
{
	CPhysical *A = this;
	CObject *Bobj = (CObject *)B;
	CVector pointposA, pointposB, speedVecA, speedVecB, forceA, forceB;
	float speedA, speedB, mA, mB, speedSum, elasticity, eA, eB;
	bool ispedcontactA = false;
	bool ispedcontactB = false;
	bool fixedB = false; // B has infinite mass and pushes A like a moving wall

	float massFactorA;
	if (B->bPedPhysics) {
		massFactorA = 10.0f;
		if (B->IsPed() && ((CPed *)B)->m_pCurrentPhysSurface == A)
			ispedcontactA = true;
	} else
		massFactorA = A->bIsHeavy ? 2.0f : 1.0f;

	float massFactorB;
	if (A->bPedPhysics) {
		if (A->IsPed() && ((CPed *)A)->IsPlayer() && B->IsVehicle() &&
			(B->GetStatus() == STATUS_ABANDONED || B->GetStatus() == STATUS_WRECKED || A->bHasHitWall != 0))
			massFactorB = 1.0f / (MaxF(B->m_fMass - 2000.0f, 0.0f) / 5000.0f + 1.0f);
		else
			massFactorB = 10.0f;
		if (A->IsPed() && ((CPed *)A)->m_pCurrentPhysSurface == B)
			ispedcontactB = true;
	} else
		massFactorB = B->bIsHeavy ? 2.0f : 1.0f;

	if (B->bInfiniteMass && !B->m_phy_flagA08) {
		fixedB = true;
		ispedcontactB = false;
	}

	CVector comA = Multiply3x3(A->GetMatrix(), A->m_vecCentreOfMass);
	CVector comB = Multiply3x3(B->GetMatrix(), B->m_vecCentreOfMass);

	if ((A->IsVehicle() && B->IsObject() && ((CObject *)B)->bIsStreetLight) ||
		(B->IsVehicle() && A->IsObject() && ((CObject *)A)->bIsStreetLight))
		colpoint.GetNormal().z = 0.0f;

	if (B->GetIsStatic() && !fixedB) {
		if (A->bPedPhysics) {
			float speed = DotProduct(A->m_vecMoveSpeed, colpoint.GetNormal());
			if (speed < 0.0f) {
				if (!B->IsObject()) {
					if (!B->bInfiniteMass)
						B->SetIsStatic(false);
				} else {
					impulseA = -speed * A->m_fMass;
					impulseB = impulseA;
					if (Bobj->m_fUprootLimit < impulseA) {
						if (IsGlass(B->GetModelIndex()))
							CGlass::WindowRespondsToCollision(B, impulseA, A->m_vecMoveSpeed, colpoint.point, false);
						else if (!B->bInfiniteMass) {
							B->SetIsStatic(false);
							CPlayerInfo *info = &CWorld::Players[CWorld::PlayerInFocus];
							info->m_nHavocLevel += 2;
							AddPropertyDestroyed(30, 60);
						}
					} else {
						if (IsGlass(B->GetModelIndex()))
							CGlass::WindowRespondsToSoftCollision(B, impulseA);
						CVector move =
							colpoint.GetNormal() * (1.0f + A->m_fElasticity) * impulseA * (1.0f / A->m_fMass);
						if (!A->bInfiniteMass)
							A->m_vecMoveSpeed += move;
						return true;
					}
				}

				if (B->bInfiniteMass) {
					impulseA = -speed * A->m_fMass;
					impulseB = 0.0f;
					if (!A->bInfiniteMass)
						A->m_vecMoveSpeed +=
							colpoint.GetNormal() * (1.0f + A->m_fElasticity) * impulseA * (1.0f / A->m_fMass);
					return true;
				}
			}
		} else {
			pointposA = colpoint.point - A->GetPosition();
			speedVecA = A->GetSpeed(pointposA);
			float speed = DotProduct(speedVecA, colpoint.GetNormal());
			if (speed < 0.0f) {
				if (!B->IsObject()) {
					if (!B->bInfiniteMass) {
						B->SetIsStatic(false);
						CPlayerInfo *info = &CWorld::Players[CWorld::PlayerInFocus];
						info->m_nHavocLevel += 2;
						AddPropertyDestroyed(30, 60);
					}
				} else {
					float mA = 1.0f /
						(1.0f / A->m_fMass +
							CrossProduct(pointposA - comA, colpoint.GetNormal()).MagnitudeSqr() / A->m_fTurnMass);
					if (A->bHasHitWall)
						impulseA = speed * -mA;
					else
						impulseA = -(1.0f + A->m_fElasticity) * speed * mA;
					impulseB = impulseA;

					if (Bobj->m_nCollisionDamageEffect && impulseA > 20.0f) {
						Bobj->ObjectDamage(impulseA, &colpoint);
						if (B->bUsesCollision == 0) {
							if (!A->bInfiniteMass) {
								forceA = colpoint.GetNormal() * 0.2f * impulseA;
								A->ApplyMoveForce(forceA);
								A->ApplyTurnForce(forceA, pointposA);
							}
							return false;
						}
					}

					if ((Bobj->m_fUprootLimit < impulseA || A->bIsStuck) && !B->bInfiniteMass) {
						if (IsGlass(B->GetModelIndex()))
							CGlass::WindowRespondsToCollision(B, impulseA, A->m_vecMoveSpeed, colpoint.point, false);
						else if (!B->bInfiniteMass)
							B->SetIsStatic(false);
						uint16 model = B->GetModelIndex();
						if (B->GetModelIndex() == gpModelIndices->MI_FIRE_HYDRANT && !Bobj->bHasBeenDamaged) {
							CVector pos = B->GetPosition();
							pos.z -= 0.5f;
							CParticleObject::AddObject(POBJECT_FIRE_HYDRANT, pos, true);
							CParticleObject::AddObject(POBJECT_FIRE_HYDRANT_STEAM, pos, true);
							Bobj->bHasBeenDamaged = true;
						} else if ((B->GetModelIndex() == gpModelIndices->MI_PARKINGMETER ||
									   B->GetModelIndex() == gpModelIndices->MI_PARKINGMETER2) &&
							!Bobj->bHasBeenDamaged) {
							CPickups::CreateSomeMoney(B->GetPosition(), CGeneral::GetRandomNumber() % 100);
							Bobj->bHasBeenDamaged = true;
						} else if (B->IsObject() && !IsExplosiveThingModel(B->GetModelIndex()))
							Bobj->bHasBeenDamaged = true;
					} else {
						if (IsGlass(B->GetModelIndex()))
							CGlass::WindowRespondsToSoftCollision(B, impulseA);
						forceA = colpoint.GetNormal() * impulseA;
						if (A->IsVehicle() && colpoint.GetNormal().z < 0.7f)
							forceA.z *= 0.3f;
						if (!A->bInfiniteMass) {
							A->ApplyMoveForce(forceA);
							if (!A->IsVehicle() || !CWorld::bNoMoreCollisionTorque)
								A->ApplyTurnForce(forceA, pointposA);
						}
						return true;
					}
				}
			}
		}

		if (B->GetIsStatic())
			return false;
		if (!B->bInfiniteMass)
			B->AddToMovingList();
	}

	// B is not static
	if (A->bPedPhysics && B->bPedPhysics) {
		speedA = DotProduct(A->m_vecMoveSpeed, colpoint.GetNormal());
		speedB = DotProduct(B->m_vecMoveSpeed, colpoint.GetNormal());
		mA = A->m_fMass;
		mB = B->m_fMass;
		bool affectB = false;
		if (A->IsPed() && ((CPed *)A)->m_nPedState == PED_FOLLOW_PATH) {
			affectB = true;
			speedSum = (2.0f * mA * speedA + mB * speedB) / (2.0f * mA + mB);
		} else if (speedB < 0.0f)
			speedSum = speedB;
		else
			speedSum = 0.0f;

		if (speedA - speedSum < 0.0f) {
			elasticity = (A->m_fElasticity + B->m_fElasticity) / 2.0f;
			if (A->bHasHitWall)
				eA = speedSum;
			else
				eA = -(speedA - speedSum) * elasticity + speedSum;
			impulseA = (eA - speedA) * mA;
			forceA = colpoint.GetNormal() * impulseA;
			if (!A->bInfiniteMass)
				A->ApplyMoveForce(forceA);
			if (affectB && speedB - speedSum < 0.0f) {
				if (B->bHasHitWall)
					eB = speedSum;
				else
					eB = -(speedB - speedSum) * elasticity + speedSum;
				impulseB = -(eB - speedB) * mB;
				forceB = colpoint.GetNormal() * -impulseB;
				if (!B->bInfiniteMass)
					B->ApplyMoveForce(forceB);
			}
			return true;
		}
	} else if (A->bPedPhysics) {
		pointposB = colpoint.point - B->GetPosition();
		speedVecB = B->GetSpeed(pointposB);
		speedA = DotProduct(A->m_vecMoveSpeed, colpoint.GetNormal());
		speedB = DotProduct(speedVecB, colpoint.GetNormal());
		mA = A->m_fMass * massFactorA;
		mB = B->GetMassTweak(pointposB, colpoint.GetNormal(), comB, massFactorB);
		if (fixedB)
			speedSum = speedB;
		else
			speedSum = (mA * speedA + mB * speedB) / (mA + mB);
		if (speedA - speedSum < 0.0f) {
			elasticity = (A->m_fElasticity + B->m_fElasticity) / 2.0f;
			if (A->bHasHitWall)
				eA = speedSum;
			else
				eA = -(speedA - speedSum) * elasticity + speedSum;
			if (B->bHasHitWall)
				eB = speedSum;
			else
				eB = -(speedB - speedSum) * elasticity + speedSum;
			impulseA = (eA - speedA) * mA;
			impulseB = -(eB - speedB) * mB;
			forceA = colpoint.GetNormal() * (impulseA / massFactorA);
			forceB = colpoint.GetNormal() * -(impulseB / massFactorB);
			if (!A->bInfiniteMass) {
				if (forceA.z < 0.0f)
					forceA.z = 0.0f;
				if (ispedcontactB) {
					forceA.x *= 2.0f;
					forceA.y *= 2.0f;
				}
				A->ApplyMoveForce(forceA);
			}
			if (!B->bInfiniteMass && !ispedcontactB) {
				B->ApplyMoveForce(forceB);
				B->ApplyTurnForce(forceB, pointposB);
			}
			return true;
		}
	} else if (B->bPedPhysics) {
		pointposA = colpoint.point - A->GetPosition();
		speedVecA = A->GetSpeed(pointposA);
		speedA = DotProduct(speedVecA, colpoint.GetNormal());
		speedB = DotProduct(B->m_vecMoveSpeed, colpoint.GetNormal());
		mA = A->GetMassTweak(pointposA, colpoint.GetNormal(), comA, massFactorA);
		mB = B->m_fMass * massFactorB;
		speedSum = (mA * speedA + mB * speedB) / (mA + mB);
		if (speedA - speedSum < 0.0f) {
			elasticity = (A->m_fElasticity + B->m_fElasticity) / 2.0f;
			if (A->bHasHitWall)
				eA = speedSum;
			else
				eA = -(speedA - speedSum) * elasticity + speedSum;
			if (B->bHasHitWall)
				eB = speedSum;
			else
				eB = -(speedB - speedSum) * elasticity + speedSum;
			impulseA = (eA - speedA) * mA;
			impulseB = -(eB - speedB) * mB;
			forceA = colpoint.GetNormal() * (impulseA / massFactorA);
			forceB = colpoint.GetNormal() * (-impulseB / massFactorB);
			if (!A->bInfiniteMass && !ispedcontactA) {
				if (forceA.z < 0.0f)
					forceA.z = 0.0f;
				A->ApplyMoveForce(forceA);
				A->ApplyTurnForce(forceA, pointposA);
			}
			if (!B->bInfiniteMass) {
				if (forceB.z < 0.0f) {
					forceB.z = 0.0f;
					if (Abs(speedA) < 0.01f)
						forceB *= 0.5f;
				}
				if (ispedcontactA) {
					forceB.x *= 2.0f;
					forceB.y *= 2.0f;
				}
				B->ApplyMoveForce(forceB);
			}
			return true;
		}
	} else {
		pointposA = colpoint.point - A->GetPosition();
		pointposB = colpoint.point - B->GetPosition();
		speedVecA = A->GetSpeed(pointposA);
		speedVecB = B->GetSpeed(pointposB);
		speedA = DotProduct(speedVecA, colpoint.GetNormal());
		speedB = DotProduct(speedVecB, colpoint.GetNormal());
		mA = 1.0f /
			(1.0f / (A->m_fMass * massFactorA) +
				CrossProduct(pointposA - comA, colpoint.GetNormal()).MagnitudeSqr() / (A->m_fTurnMass * massFactorA));
		mB = B->GetMassTweak(pointposB, colpoint.GetNormal(), comB, massFactorB);
		speedSum = (mA * speedA + mB * speedB) / (mA + mB);
		if (speedA - speedSum < 0.0f) {
			elasticity = (A->m_fElasticity + B->m_fElasticity) / 2.0f;
			if (A->bHasHitWall)
				eA = speedSum;
			else
				eA = -(speedA - speedSum) * elasticity + speedSum;
			if (B->bHasHitWall)
				eB = speedSum;
			else
				eB = -(speedB - speedSum) * elasticity + speedSum;
			impulseA = (eA - speedA) * mA;
			impulseB = -(eB - speedB) * mB;
			forceA = colpoint.GetNormal() * (impulseA / massFactorA);
			forceB = colpoint.GetNormal() * (-impulseB / massFactorB);
			if (A->IsVehicle() && !A->bHasHitWall) {
				if (colpoint.GetNormal().z < 0.7f)
					forceA.z *= 0.3f;
				if (A->IsPlayerStatus())
					pointposA *= 0.8f;
				if (CWorld::bNoMoreCollisionTorque) {
					speedVecA = forceA * -0.3f;
					A->ApplyFrictionMoveForce(speedVecA);
					A->ApplyFrictionTurnForce(speedVecA, pointposA);
				}
			}
			if (B->IsVehicle() && !B->bHasHitWall) {
				if (-colpoint.GetNormal().z < 0.7f)
					forceB.z *= 0.3f;
				if (B->IsPlayerStatus())
					pointposB *= 0.8f;
				if (CWorld::bNoMoreCollisionTorque) { //! @bug applied to A, not to B
					speedVecB = forceB * -0.3f;
					A->ApplyFrictionMoveForce(speedVecB);
					A->ApplyFrictionTurnForce(speedVecB, pointposB);
				}
			}
			if (!A->bInfiniteMass) {
				A->ApplyMoveForce(forceA);
				A->ApplyTurnForce(forceA, pointposA);
			}
			if (!B->bInfiniteMass) {
				if (B->bIsInSafePosition)
					B->UnsetIsInSafePosition();
				B->ApplyMoveForce(forceB);
				B->ApplyTurnForce(forceB, pointposB);
			}
			return true;
		}
	}
	return false;
}

bool
CPhysical::ApplyCollisionAlt(CEntity *B, CColPoint &colpoint, float &impulse, CVector &moveSpeed, CVector &turnSpeed)
{
	if (GetModelIndex() == gpModelIndices->MI_BEACHBALL && B != (CEntity *)FindPlayerPed())
		((CObject *)this)->m_nBeachballBounces = 0;

	if (bPedPhysics) {
		float normalSpeed = DotProduct(m_vecMoveSpeed, colpoint.GetNormal());
		if (normalSpeed < 0.0f) {
			impulse = -normalSpeed * m_fMass;
			m_vecMoveSpeed += colpoint.GetNormal() * impulse * (1.0f / m_fMass);
			return true;
		}
	} else {
		CVector pointpos = colpoint.point - GetPosition();
		CVector speed = GetSpeed(pointpos);
		CVector normal = colpoint.GetNormal();
		float normalSpeed = DotProduct(speed, normal);
		if (normalSpeed < 0.0f) {
			CVector com = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
			float mass = 1.0f / (1.0f / m_fMass + CrossProduct(pointpos - com, normal).MagnitudeSqr() / m_fTurnMass);
			int32 elasticityType = 0;
			float minspeed = CTimer::GetTimeStep() * GRAVITY;

			if (IsObject())
				elasticityType = 1;
			else if (IsVehicle() && !bIsInWater) {
				if (((CVehicle *)this)->m_vehType == VEHICLE_TYPE_BIKE &&
					(GetStatus() == STATUS_ABANDONED || GetStatus() == STATUS_WRECKED)) {
					elasticityType = 3;
					minspeed *= 1.3f;
				} else if (((CVehicle *)this)->m_vehType == VEHICLE_TYPE_BOAT) {
					elasticityType = 4;
					minspeed *= 1.2f;
				} else if (GetUp().z < -0.3f) {
					elasticityType = 2;
					minspeed *= 1.1f;
				}
			}

			if (elasticityType == 1 && !bHasContacted && Abs(m_vecMoveSpeed.x) < minspeed &&
				Abs(m_vecMoveSpeed.y) < minspeed && Abs(m_vecMoveSpeed.z) < 2.0f * minspeed)
				impulse = -0.98f * normalSpeed * mass;
			//! @bug an else is missing: the value above is always overwritten
			if (elasticityType == 3 && Abs(m_vecMoveSpeed.x) < minspeed && Abs(m_vecMoveSpeed.y) < minspeed &&
				Abs(m_vecMoveSpeed.z) < 2.0f * minspeed)
				impulse = -0.8f * normalSpeed * mass;
			else if (elasticityType == 2 && Abs(m_vecMoveSpeed.x) < minspeed && Abs(m_vecMoveSpeed.y) < minspeed &&
				Abs(m_vecMoveSpeed.z) < 2.0f * minspeed)
				impulse = -0.92f * normalSpeed * mass;
			else if (elasticityType == 4 && Abs(m_vecMoveSpeed.x) < minspeed && Abs(m_vecMoveSpeed.y) < minspeed &&
				Abs(m_vecMoveSpeed.z) < 2.0f * minspeed)
				impulse = -0.8f * normalSpeed * mass;
			else if (IsVehicle() && ((CVehicle *)this)->m_vehType == VEHICLE_TYPE_BOAT &&
				(colpoint.surfaceB.type == SURFACE_WOOD_SOLID || normal.z < 0.5f))
				impulse = -(2.0f * m_fElasticity + 1.0f) * normalSpeed * mass;
			else
				impulse = -(m_fElasticity + 1.0f) * normalSpeed * mass;

			CVector vImpulse = normal * impulse;
			CVector move = vImpulse * (1.0f / m_fMass);
			if (IsVehicle()) {
				if (bHasHitWall &&
					(m_vecMoveSpeed.MagnitudeSqr() > 0.1f || !(B->IsBuilding() || ((CPhysical *)B)->bInfiniteMass)))
					moveSpeed += move;
				else
					moveSpeed += move * 1.2f;
				vImpulse *= 0.8f;
			} else
				moveSpeed += move;

			turnSpeed += CrossProduct(pointpos - com, vImpulse) * (1.0f / m_fTurnMass);
			return true;
		}
	}
	return false;
}

bool
CPhysical::ApplySpringCollision(
	float springConst, CVector &springDir, CVector &point, float springRatio, float bias, float &impulse)
{
	float compression = 1.0f - springRatio;
	if (compression <= 0.0f)
		return true;
	float step = MinF(3.0f, CTimer::GetTimeStep());
	impulse = 2.0f * (GRAVITY * m_fMass) * springConst * compression * step * bias;
	CVector force = springDir * -impulse;
	ApplyMoveForce(force);
	ApplyTurnForce(force, point);
	return true;
}

bool
CPhysical::ApplySpringCollisionAlt(float springConst, CVector &springDir, CVector &point, float springRatio, float bias,
	CVector &forceDir, float &impulse)
{
	float compression = 1.0f - springRatio;
	if (compression <= 0.0f)
		return true;
	if (DotProduct(springDir, forceDir) > 0.0f)
		forceDir *= -1.0f;
	float step = MinF(3.0f, CTimer::GetTimeStep());
	impulse = 2.0f * (GRAVITY * m_fMass) * springConst * compression * step * bias;
	if (bIsHeavy)
		impulse *= 0.75f;
	CVector force = forceDir * impulse;
	ApplyMoveForce(force);
	ApplyTurnForce(force, point);
	return true;
}

bool
CPhysical::ApplySpringDampening(float damping, float limit, CVector &springDir, CVector &point, CVector &speed)
{
	float speedA = DotProduct(speed, springDir);
	float speedB = DotProduct(GetSpeed(point), springDir);
	damping *= Min(CTimer::GetTimeStep(), 3.0f);
	if (bIsHeavy)
		damping *= 2.0f;
	if (damping > gMaxSpringDamping)
		damping = gMaxSpringDamping;
	else if (damping < -gMaxSpringDamping)
		damping = -gMaxSpringDamping;

	// never reverse the speed at the point
	float impulse = damping * -speedA;
	if (impulse > 0.0f && speedB + impulse > 0.0f) {
		if (speedB < 0.0f)
			impulse = -speedB;
		else
			impulse = 0.0f;
	} else if (impulse < 0.0f && speedB + impulse < 0.0f) {
		if (speedB > 0.0f)
			impulse = -speedB;
		else
			impulse = 0.0f;
	}

	CVector com = Multiply3x3(GetMatrix(), m_vecCentreOfMass);
	impulse *= 1.0f / (1.0f / m_fMass + CrossProduct(point - com, springDir).MagnitudeSqr() / m_fTurnMass);
	float maxImpulse = gMaxDampingImpulse * Abs(limit);
	if (impulse > maxImpulse)
		impulse = maxImpulse;
	ApplyMoveForce(springDir * impulse);
	ApplyTurnForce(springDir * impulse, point);
	return true;
}

bool
CPhysical::ApplyFriction(float adhesiveLimit, CColPoint &colpoint)
{
	if (bPedPhysics) {
		float normalSpeed = DotProduct(m_vecMoveSpeed, colpoint.GetNormal());
		CVector vOtherSpeed = m_vecMoveSpeed - colpoint.GetNormal() * normalSpeed;
		float fOtherSpeed = vOtherSpeed.Magnitude();
		if (fOtherSpeed > 0.0f) {
			CVector frictionDir = vOtherSpeed * (1.0f / fOtherSpeed);
			float fImpulse = -fOtherSpeed; // a speed, not an impulse
			adhesiveLimit *= CTimer::GetTimeStep() / m_fMass;
			if (fImpulse < -adhesiveLimit)
				fImpulse = -adhesiveLimit;
			m_vecMoveFriction += CVector(fImpulse * frictionDir.x, fImpulse * frictionDir.y, 0.0f);
			return true;
		}
	} else {
		CVector pointpos = colpoint.point - GetPosition();
		CVector speed = GetSpeed(pointpos);
		float normalSpeed = DotProduct(speed, colpoint.GetNormal());
		CVector vOtherSpeed = speed - colpoint.GetNormal() * normalSpeed;
		float fOtherSpeed = vOtherSpeed.Magnitude();
		if (fOtherSpeed > 0.0f) {
			CVector frictionDir = vOtherSpeed * (1.0f / fOtherSpeed);
			float fImpulse = -fOtherSpeed * m_fMass;
			adhesiveLimit *= 1.5f * CTimer::GetTimeStep();
			if (fImpulse < -adhesiveLimit)
				fImpulse = -adhesiveLimit;
			CVector f = frictionDir * fImpulse;
			ApplyFrictionMoveForce(f);
			ApplyFrictionTurnForce(f, pointpos);
			if (fOtherSpeed > 0.1f && colpoint.surfaceB.type != SURFACE_GRASS &&
				colpoint.surfaceB.type != SURFACE_MUD_DRY &&
				CSurfaceTable::GetAdhesionGroup(colpoint.surfaceA.type) == ADHESIVE_HARD) {
				CVector v = frictionDir * 0.25f * fOtherSpeed;
				for (int32 i = 0; i < 4; i++)
					CParticle::AddParticle(PARTICLE_SPARK_SMALL, colpoint.point, v, 0, 0.0f, 0, 0, 0, 0);
			}
			return true;
		}
	}
	return false;
}

bool
CPhysical::ApplyFriction(CPhysical *B, float adhesiveLimit, CColPoint &colpoint)
{
	CPhysical *A = this;

	if (A->bPedPhysics && B->bPedPhysics) {
		float normalSpeedA = DotProduct(A->m_vecMoveSpeed, colpoint.GetNormal());
		float normalSpeedB = DotProduct(B->m_vecMoveSpeed, colpoint.GetNormal());
		CVector vOtherSpeedA = A->m_vecMoveSpeed - colpoint.GetNormal() * normalSpeedA;
		CVector vOtherSpeedB = B->m_vecMoveSpeed - colpoint.GetNormal() * normalSpeedB;
		float fOtherSpeedA = vOtherSpeedA.Magnitude();
		float fOtherSpeedB = vOtherSpeedB.Magnitude();
		CVector frictionDir = vOtherSpeedA;
		if (fOtherSpeedA != 0.0f)
			frictionDir *= 1.0f / fOtherSpeedA;
		else
			DebugPrintf("andyg: DIV0 work around in apply friction\n");
		float speedSum = (A->m_fMass * fOtherSpeedA + B->m_fMass * fOtherSpeedB) / (A->m_fMass + B->m_fMass);
		if (fOtherSpeedA - speedSum > 0.0f) {
			float impulseA = (speedSum - fOtherSpeedA) * A->m_fMass;
			float impulseB = (speedSum - fOtherSpeedB) * B->m_fMass;
			adhesiveLimit *= CTimer::GetTimeStep();
			if (impulseA < -adhesiveLimit)
				impulseA = -adhesiveLimit;
			if (impulseA < -adhesiveLimit) //! @bug written twice, the second one was meant for impulseB
				impulseA = -adhesiveLimit;
			CVector frictionA = frictionDir * impulseA;
			CVector frictionB = frictionDir * impulseB;
			A->ApplyFrictionMoveForce(frictionA);
			B->ApplyFrictionMoveForce(frictionB);
			return true;
		}
	} else if (A->bPedPhysics) {
		if (B->IsVehicle())
			return false;
		CVector pointposB = colpoint.point - B->GetPosition();
		CVector speedB = B->GetSpeed(pointposB);
		float normalSpeedA = DotProduct(A->m_vecMoveSpeed, colpoint.GetNormal());
		float normalSpeedB = DotProduct(speedB, colpoint.GetNormal());
		CVector vOtherSpeedA = A->m_vecMoveSpeed - colpoint.GetNormal() * normalSpeedA;
		CVector vOtherSpeedB = speedB - colpoint.GetNormal() * normalSpeedB;
		float fOtherSpeedA = vOtherSpeedA.Magnitude();
		float fOtherSpeedB = vOtherSpeedB.Magnitude();
		CVector frictionDir = vOtherSpeedA;
		if (fOtherSpeedA != 0.0f)
			frictionDir *= 1.0f / fOtherSpeedA;
		else
			DebugPrintf("andyg: DIV0 work around in add friction\n");
		float massA = A->m_fMass;
		float massB = 1.0f / (1.0f / B->m_fMass + CrossProduct(pointposB, frictionDir).MagnitudeSqr() / B->m_fTurnMass);
		float speedSum = (massA * fOtherSpeedA + massB * fOtherSpeedB) / (massA + massB);
		if (fOtherSpeedA - speedSum > 0.0f) {
			float impulseA = (speedSum - fOtherSpeedA) * massA;
			float impulseB = (speedSum - fOtherSpeedB) * massB;
			adhesiveLimit *= CTimer::GetTimeStep();
			if (impulseA < -adhesiveLimit)
				impulseA = -adhesiveLimit;
			if (impulseB > adhesiveLimit)
				impulseB = adhesiveLimit;
			CVector frictionA = frictionDir * impulseA;
			CVector frictionB = frictionDir * impulseB;
			A->ApplyFrictionMoveForce(frictionA);
			B->ApplyFrictionMoveForce(frictionB);
			B->ApplyFrictionTurnForce(frictionB, pointposB);
			return true;
		}
	} else if (B->bPedPhysics) {
		if (A->IsVehicle())
			return false;
		CVector pointposA = colpoint.point - A->GetPosition();
		CVector speedA = A->GetSpeed(pointposA);
		float normalSpeedA = DotProduct(speedA, colpoint.GetNormal());
		float normalSpeedB = DotProduct(B->m_vecMoveSpeed, colpoint.GetNormal());
		CVector vOtherSpeedA = speedA - colpoint.GetNormal() * normalSpeedA;
		CVector vOtherSpeedB = B->m_vecMoveSpeed - colpoint.GetNormal() * normalSpeedB;
		float fOtherSpeedA = vOtherSpeedA.Magnitude();
		float fOtherSpeedB = vOtherSpeedB.Magnitude();
		CVector frictionDir = vOtherSpeedA;
		if (fOtherSpeedA != 0.0f)
			frictionDir *= 1.0f / fOtherSpeedA;
		else
			DebugPrintf("andyg: DIV0 work around in apply friction 3\n");
		float massA = 1.0f / (1.0f / A->m_fMass + CrossProduct(pointposA, frictionDir).MagnitudeSqr() / A->m_fTurnMass);
		float speedSum = (massA * fOtherSpeedA + B->m_fMass * fOtherSpeedB) / (massA + B->m_fMass);
		if (fOtherSpeedA - speedSum > 0.0f) {
			float impulseA = (speedSum - fOtherSpeedA) * massA;
			float impulseB = (speedSum - fOtherSpeedB) * B->m_fMass;
			adhesiveLimit *= CTimer::GetTimeStep();
			if (impulseA < -adhesiveLimit)
				impulseA = -adhesiveLimit;
			if (impulseB > adhesiveLimit)
				impulseB = adhesiveLimit;
			CVector frictionA = frictionDir * impulseA;
			CVector frictionB = frictionDir * impulseB;
			A->ApplyFrictionMoveForce(frictionA);
			A->ApplyFrictionTurnForce(frictionA, pointposA);
			B->ApplyFrictionMoveForce(frictionB);
			return true;
		}
	} else {
		CVector pointposA = colpoint.point - A->GetPosition();
		CVector pointposB = colpoint.point - B->GetPosition();
		CVector speedA = A->GetSpeed(pointposA);
		CVector speedB = B->GetSpeed(pointposB);
		float normalSpeedA = DotProduct(speedA, colpoint.GetNormal());
		float normalSpeedB = DotProduct(speedB, colpoint.GetNormal());
		CVector vOtherSpeedA = speedA - colpoint.GetNormal() * normalSpeedA;
		CVector vOtherSpeedB = speedB - colpoint.GetNormal() * normalSpeedB;
		float fOtherSpeedA = vOtherSpeedA.Magnitude();
		float fOtherSpeedB = vOtherSpeedB.Magnitude();
		CVector frictionDir = vOtherSpeedA;
		if (fOtherSpeedA != 0.0f)
			frictionDir *= 1.0f / fOtherSpeedA;
		else
			DebugPrintf("andyg: DIV0 work around in apply friction 4 \n");
		float massA = 1.0f / (1.0f / A->m_fMass + CrossProduct(pointposA, frictionDir).MagnitudeSqr() / A->m_fTurnMass);
		float massB = 1.0f / (1.0f / B->m_fMass + CrossProduct(pointposB, frictionDir).MagnitudeSqr() / B->m_fTurnMass);
		float speedSum = (massA * fOtherSpeedA + massB * fOtherSpeedB) / (massA + massB);
		if (fOtherSpeedA - speedSum > 0.0f) {
			float impulseA = (speedSum - fOtherSpeedA) * massA;
			float impulseB = (speedSum - fOtherSpeedB) * massB;
			adhesiveLimit *= CTimer::GetTimeStep();
			if (impulseA < -adhesiveLimit)
				impulseA = -adhesiveLimit;
			if (impulseB > adhesiveLimit)
				impulseB = adhesiveLimit;
			CVector frictionA = frictionDir * impulseA;
			CVector frictionB = frictionDir * impulseB;
			A->ApplyFrictionMoveForce(frictionA);
			A->ApplyFrictionTurnForce(frictionA, pointposA);
			B->ApplyFrictionMoveForce(frictionB);
			B->ApplyFrictionTurnForce(frictionB, pointposB);
			return true;
		}
	}
	return false;
}

void
CPhysical::SendMuliVehicleCollision(CEntity *ent, CColPoint *colpoints, float impulse)
{
}

bool
CPhysical::ProcessCollisionSectorList(CPtrList *lists)
{
	static CColPoint aColPoints[MAX_COLLISION_POINTS];
	CVector center; // w holds the radius
	CPhysical *A = this;
	CObject *Aobj = (CObject *)A;
	CPed *Aped = (CPed *)A;
	float impulseA = -1.0f;
	float impulseB = -1.0f;
	int32 numLists = ENTITYLIST_PEDS_OVERLAP + 1;
	bool ret = false;
	int32 i, numCollisions;

	center = A->GetBoundCentre();
	center.w = A->GetBoundRadius();
	if (A->Is6()) {
		numLists = ENTITYLIST_PEDS_OVERLAP;
		lists++;
	}

	for (; numLists--; lists++) {
		CPtrNode *node = lists->first;
		while (node) {
			CPhysical *B = (CPhysical *)node->item;
			CObject *Bobj = (CObject *)B;
			CPed *Bped = (CPed *)B;
			node = node->next;

			bool isTouching = true;
			if (B->bUsesCollision && B->m_scanCode != CWorld::GetCurrentScanCode() && B != A &&
				(isTouching = B->GetIsTouching(center, center.w))) {
				bool skipCollision = false;
				bool altCollision = false;
				A->bSkipLineCol = false;

				if (B->IsBuilding())
					skipCollision = false;
				else if (A->IsObject() && Aobj->bIsStreetLight && (B->IsVehicle() || B->IsPed()) && A->uz < 0.66f) {
					skipCollision = true;
					A->bSkipLineCol = true;
					Aobj->m_pCollidingEntity = B;
				} else if (B->IsObject() && Bobj->bIsStreetLight && (A->IsVehicle() || A->IsPed()) &&
					B->GetUp().z < 0.66f) {
					skipCollision = true;
					A->bSkipLineCol = true;
					Bobj->m_pCollidingEntity = A;
				} else if (A->IsObject() && Aobj->m_nSpecialCollisionResponseCases == 4 && B->IsObject() &&
					Bobj->m_nSpecialCollisionResponseCases == 4) {
					A->bSkipLineCol = true;
					skipCollision = true;
				} else if (A->IsObject() && Aobj->bIsStreetLight && !B->IsBuilding() &&
					IsUnkLight(A->GetModelIndex())) {
					skipCollision = true;
					A->bSkipLineCol = true;
					Aobj->m_pCollidingEntity = B;
				} else if (B->IsObject() && Bobj->bIsStreetLight && !A->IsBuilding() &&
					IsUnkLight(B->GetModelIndex())) {
					skipCollision = true;
					A->bSkipLineCol = true;
					Bobj->m_pCollidingEntity = A;
				} else if (A->IsObject() && B->IsVehicle()) {
					if (A->GetModelIndex() == MI_CAR_BUMPER)
						skipCollision = true;
					else if (Aobj->ObjectCreatedBy == TEMP_OBJECT || Aobj->bHasBeenDamaged || !A->GetIsStatic()) {
						if (Aobj->m_pCollidingEntity == B)
							skipCollision = true;
						else if (Aobj->m_nCollisionDamageEffect < DAMAGE_EFFECT_SMASH_COMPLETELY) {
							CMatrix inv;
							CVector size =
								CModelInfo::GetModelInfo(A->GetModelIndex())->GetColModel()->boundingBox.max -
								CModelInfo::GetModelInfo(A->GetModelIndex())->GetColModel()->boundingBox.min;
							size = A->GetMatrix() * size;
							if (size.z < B->pz) {
								skipCollision = true;
								Aobj->m_pCollidingEntity = B;
							} else {
								inv = Invert(B->GetMatrix(), inv);
								if ((inv * size).z < 0.0f) {
									skipCollision = true;
									Aobj->m_pCollidingEntity = B;
								}
							}
						}
					}
				} else if (A->IsVehicle() && B->IsObject()) {
					if (B->GetModelIndex() == MI_CAR_BUMPER)
						skipCollision = true;
					else if (Bobj->ObjectCreatedBy == TEMP_OBJECT || Bobj->bHasBeenDamaged || !B->GetIsStatic()) {
						if (Bobj->m_pCollidingEntity == A)
							skipCollision = true;
						else if (Bobj->m_nCollisionDamageEffect < DAMAGE_EFFECT_SMASH_COMPLETELY) {
							CMatrix inv;
							CVector size =
								CModelInfo::GetModelInfo(B->GetModelIndex())->GetColModel()->boundingBox.max -
								CModelInfo::GetModelInfo(B->GetModelIndex())->GetColModel()->boundingBox.min;
							size = B->GetMatrix() * size;
							if (size.z < A->pz)
								skipCollision = true;
							else {
								inv = Invert(A->GetMatrix(), inv);
								if ((inv * size).z < 0.0f)
									skipCollision = true;
							}
						}
					}
				} else if (A->GetModelIndex() == MI_GRENADE && B->IsPed() && A->pz < B->pz)
					skipCollision = true;
				else if (B->GetModelIndex() == MI_GRENADE && A->IsPed() && B->pz < A->pz) {
					skipCollision = true;
					A->bSkipLineCol = true;
				} else if (A->IsPed() && (Aped->m_pCollidingEntity == B || !A->unk_144)) {
					skipCollision = true;
					if (!Aped->bKnockedUpIntoAir || Aped->bKnockedOffBike)
						A->bSkipLineCol = true;
				} else if (B->IsPed() && (A == Bped->m_pCollidingEntity || !B->unk_144)) {
					skipCollision = true;
					A->bSkipLineCol = true;
				} else if (A->IsPed() && B->IsObject() && Bobj->m_fUprootLimit > 0.0f)
					altCollision = true;

				if (A->IsObject() && !B->IsBuilding()) {
					if (!A->unk_144) {
						skipCollision = true;
						A->bSkipLineCol = true;
						Aobj->m_pCollidingEntity = A; //! @bug A, should be B
					}
				} else if (B->IsObject() && !A->IsBuilding()) {
					if (!B->unk_144) {
						skipCollision = true;
						A->bSkipLineCol = true;
						Bobj->m_pCollidingEntity = A;
					}
				}

				if (!A->bUsesCollision || skipCollision) {
					B->m_scanCode = CWorld::GetCurrentScanCode();
					numCollisions = A->ProcessEntityCollision(B, aColPoints);
					if (A->bJustCheckCollision && numCollisions > 0)
						return true;
					if (numCollisions == 0 && A == (CPhysical *)FindPlayerPed() && Aped->m_pCollidingEntity == B)
						Aped->m_pCollidingEntity = 0;
				} else if (B->IsBuilding() || B->bIsStuck || B->m_phy_flagA08 || altCollision) {
					// B does not move
					B->m_scanCode = CWorld::GetCurrentScanCode();
					numCollisions = A->ProcessEntityCollision(B, aColPoints);
					if (numCollisions <= 0)
						continue;

					uint8 numResponses = 0;
					float maxImpulseA = 0.0f;
					CVector moveSpeed = CVector(0.0f, 0.0f, 0.0f);
					CVector turnSpeed = CVector(0.0f, 0.0f, 0.0f);
					if (A->bHasContacted) {
						for (i = 0; i < numCollisions; i++) {
							if (!A->ApplyCollisionAlt(B, aColPoints[i], impulseA, moveSpeed, turnSpeed))
								continue;
							numResponses++;
							if (impulseA > maxImpulseA)
								maxImpulseA = impulseA;
							if (A->IsVehicle()) {
								if (B->Is6())
									A->SendMuliVehicleCollision(B, &aColPoints[i], impulseA);
								if (!(((CVehicle *)A)->m_vehType == VEHICLE_TYPE_BOAT &&
										aColPoints[i].surfaceB.type == SURFACE_WOOD_SOLID))
									A->SetDamagedPieceRecord(
										aColPoints[i].surfaceA.piece, impulseA, B, aColPoints[i].GetNormal());
								if (CSurfaceTable::GetAdhesionGroup(aColPoints[i].surfaceB.type) == ADHESIVE_SAND)
									aColPoints[i].surfaceA.type = SURFACE_SAND;
								if (A->uz < -0.6f && Abs(A->m_vecMoveSpeed.x) < 0.05f &&
									Abs(A->m_vecMoveSpeed.y) < 0.05f)
									DMAudio.ReportCollision(A, B, aColPoints[i].surfaceA.type,
										aColPoints[i].surfaceB.type, 0.1f * impulseA,
										Max(A->m_vecMoveSpeed.MagnitudeSqr(), A->m_vecTurnSpeed.MagnitudeSqr()));
								else
									DMAudio.ReportCollision(A, B, aColPoints[i].surfaceA.type,
										aColPoints[i].surfaceB.type, impulseA,
										Max(A->m_vecMoveSpeed.MagnitudeSqr(), A->m_vecTurnSpeed.MagnitudeSqr()));
							} else {
								A->SetDamagedPieceRecord(
									aColPoints[i].surfaceA.piece, impulseA, B, aColPoints[i].GetNormal());
								DMAudio.ReportCollision(A, B, aColPoints[i].surfaceA.type, aColPoints[i].surfaceB.type,
									impulseA, Max(A->m_vecMoveSpeed.MagnitudeSqr(), A->m_vecTurnSpeed.MagnitudeSqr()));
							}
						}
					} else {
						for (i = 0; i < numCollisions; i++) {
							if (!A->ApplyCollisionAlt(B, aColPoints[i], impulseA, moveSpeed, turnSpeed))
								continue;
							numResponses++;
							if (impulseA > maxImpulseA)
								maxImpulseA = impulseA;
							float adhesion = CSurfaceTable::GetAdhesiveLimit(aColPoints[i]) / (float)numCollisions;
							if (A->IsVehicle()) {
								if (B->Is6())
									A->SendMuliVehicleCollision(B, &aColPoints[i], impulseA);
								if (!(((CVehicle *)A)->m_vehType == VEHICLE_TYPE_BOAT &&
										aColPoints[i].surfaceB.type == SURFACE_WOOD_SOLID))
									A->SetDamagedPieceRecord(
										aColPoints[i].surfaceA.piece, impulseA, B, aColPoints[i].GetNormal());
								else
									adhesion = 0.0f;
								if (CSurfaceTable::GetAdhesionGroup(aColPoints[i].surfaceB.type) == ADHESIVE_SAND)
									aColPoints[i].surfaceA.type = SURFACE_SAND;
								if (A->uz < -0.6f && Abs(A->m_vecMoveSpeed.x) < 0.05f &&
									Abs(A->m_vecMoveSpeed.y) < 0.05f)
									DMAudio.ReportCollision(A, B, aColPoints[i].surfaceA.type,
										aColPoints[i].surfaceB.type, 0.1f * impulseA,
										Max(A->m_vecMoveSpeed.MagnitudeSqr(), A->m_vecTurnSpeed.MagnitudeSqr()));
								else
									DMAudio.ReportCollision(A, B, aColPoints[i].surfaceA.type,
										aColPoints[i].surfaceB.type, impulseA,
										Max(A->m_vecMoveSpeed.MagnitudeSqr(), A->m_vecTurnSpeed.MagnitudeSqr()));
								if (A->GetModelIndex() == MI_RCBANDIT)
									adhesion *= 0.2f;
								else if (((CVehicle *)A)->m_vehType == VEHICLE_TYPE_BOAT) {
									if (aColPoints[i].GetNormal().z > 0.6f) {
										if (CSurfaceTable::GetAdhesionGroup(aColPoints[i].surfaceB.type) ==
												ADHESIVE_LOOSE ||
											CSurfaceTable::GetAdhesionGroup(aColPoints[i].surfaceB.type) ==
												ADHESIVE_SAND)
											adhesion *= 3.0f;
									} else
										adhesion = 0.0f;
								} else if (A->GetStatus() == STATUS_WRECKED)
									adhesion *= 3.0f;
								else if (A->uz > 0.3f)
									adhesion = 0.0f;
								else
									adhesion *= Min(5.0f, 0.03f * impulseA + 1.0f);
								if (A->ApplyFriction(adhesion, aColPoints[i]))
									A->SetHasContacted(true);
							} else {
								A->SetDamagedPieceRecord(
									aColPoints[i].surfaceA.piece, impulseA, B, aColPoints[i].GetNormal());
								DMAudio.ReportCollision(A, B, aColPoints[i].surfaceA.type, aColPoints[i].surfaceB.type,
									impulseA, Max(A->m_vecMoveSpeed.MagnitudeSqr(), A->m_vecTurnSpeed.MagnitudeSqr()));
								if (A->ApplyFriction(adhesion, aColPoints[i]))
									A->SetHasContacted(true);
							}
						}
					}

					if (numResponses) {
						m_vecMoveSpeed += moveSpeed * (1.0f / numResponses);
						m_vecTurnSpeed += turnSpeed * (1.0f / numResponses);
						if (!CWorld::bNoMoreCollisionTorque && A->IsPlayerStatus() && A->IsVehicle() &&
							Abs(A->m_vecMoveSpeed.x) > 0.2f && Abs(A->m_vecMoveSpeed.y) > 0.2f && !A->bIsInWater) {
							A->m_vecMoveFriction.x += moveSpeed.x * -0.3f / (float)numCollisions;
							A->m_vecMoveFriction.y += moveSpeed.y * -0.3f / (float)numCollisions;
							A->m_vecTurnFriction += turnSpeed * -0.3f * (1.0f / numCollisions);
						}
						if (B->IsObject() && Bobj->m_nCollisionDamageEffect && maxImpulseA > 20.0f)
							Bobj->ObjectDamage(maxImpulseA, 0);
						if (CWorld::bSecondShift)
							ret = true;
						else
							return true;
					}
				} else {
					// B can move
					B->m_scanCode = CWorld::GetCurrentScanCode();
					numCollisions = A->ProcessEntityCollision(B, aColPoints);
					if (numCollisions <= 0)
						continue;

					float maxImpulseA = 0.0f;
					float maxImpulseB = 0.0f;
					if (A->bHasContacted && B->bHasContacted) {
						for (i = 0; i < numCollisions; i++) {
							if (!A->ApplyCollision(B, aColPoints[i], impulseA, impulseB))
								continue;
							if (impulseA > maxImpulseA)
								maxImpulseA = impulseA;
							if (impulseB > maxImpulseB)
								maxImpulseB = impulseB;
							A->SetDamagedPieceRecord(
								aColPoints[i].surfaceA.piece, impulseA, B, aColPoints[i].GetNormal());
							B->SetDamagedPieceRecord(
								aColPoints[i].surfaceB.piece, impulseB, A, aColPoints[i].GetNormal());
							DMAudio.ReportCollision(A, B, aColPoints[i].surfaceA.type, aColPoints[i].surfaceB.type,
								impulseA,
								Max((B->m_vecMoveSpeed - A->m_vecMoveSpeed).MagnitudeSqr(),
									(B->m_vecTurnSpeed - A->m_vecTurnSpeed).MagnitudeSqr()));
						}
					} else if (A->bHasContacted) {
						CVector savedMoveFriction = A->m_vecMoveFriction;
						CVector savedTurnFriction = A->m_vecTurnFriction;
						A->SetHasContacted(false);
						A->m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
						A->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
						for (i = 0; i < numCollisions; i++) {
							if (!A->ApplyCollision(B, aColPoints[i], impulseA, impulseB))
								continue;
							if (impulseA > maxImpulseA)
								maxImpulseA = impulseA;
							if (impulseB > maxImpulseB)
								maxImpulseB = impulseB;
							A->SetDamagedPieceRecord(
								aColPoints[i].surfaceA.piece, impulseA, B, aColPoints[i].GetNormal());
							B->SetDamagedPieceRecord(
								aColPoints[i].surfaceB.piece, impulseB, A, aColPoints[i].GetNormal());
							DMAudio.ReportCollision(A, B, aColPoints[i].surfaceA.type, aColPoints[i].surfaceB.type,
								impulseA,
								Max((B->m_vecMoveSpeed - A->m_vecMoveSpeed).MagnitudeSqr(),
									(B->m_vecTurnSpeed - A->m_vecTurnSpeed).MagnitudeSqr()));
							if (A->ApplyFriction(B,
									CSurfaceTable::GetAdhesiveLimit(aColPoints[i]) / (float)numCollisions,
									aColPoints[i])) {
								A->SetHasContacted(true);
								B->SetHasContacted(true);
							}
						}
						if (!A->bHasContacted) {
							A->SetHasContacted(true);
							A->m_vecMoveFriction = savedMoveFriction;
							A->m_vecTurnFriction = savedTurnFriction;
						}
					} else if (B->bHasContacted) {
						CVector savedMoveFriction = B->m_vecMoveFriction;
						CVector savedTurnFriction = B->m_vecTurnFriction;
						B->SetHasContacted(false);
						B->m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
						B->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
						for (i = 0; i < numCollisions; i++) {
							if (!A->ApplyCollision(B, aColPoints[i], impulseA, impulseB))
								continue;
							if (impulseA > maxImpulseA)
								maxImpulseA = impulseA;
							if (impulseB > maxImpulseB)
								maxImpulseB = impulseB;
							A->SetDamagedPieceRecord(
								aColPoints[i].surfaceA.piece, impulseA, B, aColPoints[i].GetNormal());
							B->SetDamagedPieceRecord(
								aColPoints[i].surfaceB.piece, impulseB, A, aColPoints[i].GetNormal());
							DMAudio.ReportCollision(A, B, aColPoints[i].surfaceA.type, aColPoints[i].surfaceB.type,
								impulseA,
								Max((B->m_vecMoveSpeed - A->m_vecMoveSpeed).MagnitudeSqr(),
									(B->m_vecTurnSpeed - A->m_vecTurnSpeed).MagnitudeSqr()));
							if (A->ApplyFriction(B,
									CSurfaceTable::GetAdhesiveLimit(aColPoints[i]) / (float)numCollisions,
									aColPoints[i])) {
								A->SetHasContacted(true);
								B->SetHasContacted(true);
							}
						}
						if (!B->bHasContacted) {
							B->SetHasContacted(true);
							B->m_vecMoveFriction = savedMoveFriction;
							B->m_vecTurnFriction = savedTurnFriction;
						}
					} else {
						for (i = 0; i < numCollisions; i++) {
							if (!A->ApplyCollision(B, aColPoints[i], impulseA, impulseB))
								continue;
							if (impulseA > maxImpulseA)
								maxImpulseA = impulseA;
							if (impulseB > maxImpulseB)
								maxImpulseB = impulseB;
							A->SetDamagedPieceRecord(
								aColPoints[i].surfaceA.piece, impulseA, B, aColPoints[i].GetNormal());
							B->SetDamagedPieceRecord(
								aColPoints[i].surfaceB.piece, impulseB, A, aColPoints[i].GetNormal());
							DMAudio.ReportCollision(A, B, aColPoints[i].surfaceA.type, aColPoints[i].surfaceB.type,
								impulseA,
								Max((B->m_vecMoveSpeed - A->m_vecMoveSpeed).MagnitudeSqr(),
									(B->m_vecTurnSpeed - A->m_vecTurnSpeed).MagnitudeSqr()));
							if (A->ApplyFriction(B,
									CSurfaceTable::GetAdhesiveLimit(aColPoints[i]) / (float)numCollisions,
									aColPoints[i])) {
								A->SetHasContacted(true);
								B->SetHasContacted(true);
							}
						}
					}

					if (B->IsPed() && A->IsVehicle() &&
						(!Bped->IsPlayer() ||
							(B->bHasHitWall != 0 && A->GetMoveSpeed().MagnitudeSqr() > 0.05f * 0.05f)))
						Bped->KillPedWithCar(A, maxImpulseB);
					else if (B->GetModelIndex() == MI_TRAIN && A->IsPed() && (!Aped->IsPlayer() || A->bHasHitWall != 0))
						Aped->KillPedWithCar(B, maxImpulseA * 2.0f);
					else if (B->IsObject() && B->bUsesCollision && A->IsVehicle()) {
						if (Bobj->m_nCollisionDamageEffect && maxImpulseB > 20.0f)
							Bobj->ObjectDamage(maxImpulseB, 0);
						else if (Bobj->m_nCollisionDamageEffect >= DAMAGE_EFFECT_SMASH_COMPLETELY) {
							CMatrix inv;
							CVector size =
								CModelInfo::GetModelInfo(B->GetModelIndex())->GetColModel()->boundingBox.max -
								CModelInfo::GetModelInfo(B->GetModelIndex())->GetColModel()->boundingBox.min;
							size = B->GetMatrix() * size;
							if (size.z < A->pz)
								Bobj->ObjectDamage(50.0f, 0);
							else {
								inv = Invert(A->GetMatrix(), inv);
								if ((inv * size).z < 0.0f)
									Bobj->ObjectDamage(50.0f, 0);
							}
						}
					} else if (A->IsObject() && A->bUsesCollision && B->IsVehicle()) {
						if (Aobj->m_nCollisionDamageEffect && maxImpulseB > 20.0f)
							Aobj->ObjectDamage(maxImpulseB, 0);
						//! @bug Bobj, should be Aobj
						else if (Bobj->m_nCollisionDamageEffect >= DAMAGE_EFFECT_SMASH_COMPLETELY) {
							CMatrix inv;
							CVector size =
								CModelInfo::GetModelInfo(A->GetModelIndex())->GetColModel()->boundingBox.max -
								CModelInfo::GetModelInfo(A->GetModelIndex())->GetColModel()->boundingBox.min;
							size = A->GetMatrix() * size;
							if (size.z < B->pz)
								Aobj->ObjectDamage(50.0f, 0);
							else {
								inv = Invert(B->GetMatrix(), inv);
								if ((inv * size).z < 0.0f)
									Aobj->ObjectDamage(50.0f, 0);
							}
						}
					}

					if (B->GetStatus() == STATUS_SIMPLE) {
						B->SetStatus(STATUS_PHYSICS);
						if (B->IsVehicle())
							CCarCtrl::SwitchVehicleToRealPhysics((CVehicle *)B);
					}

					if (CWorld::bSecondShift)
						ret = true;
					else
						return true;
				}
			} else if (!isTouching) {
				if (A->IsObject() && Aobj->m_pCollidingEntity == B)
					Aobj->m_pCollidingEntity = 0;
				else if (B->IsObject() && Bobj->m_pCollidingEntity == A)
					Bobj->m_pCollidingEntity = 0;
				else if (A->IsPed() && Aped->m_pCollidingEntity == B)
					Aped->m_pCollidingEntity = 0;
				else if (B->IsPed() && Bped->m_pCollidingEntity == A)
					Bped->m_pCollidingEntity = 0;
			}
		}
	}
	return ret;
}

bool
CPhysical::ProcessShiftSectorList(CPtrList *lists)
{
	CColPoint colpoints[MAX_COLLISION_POINTS];
	CVector shift = CVector(0.0f, 0.0f, 0.0f);
	CVector center; // w holds the radius
	CPhysical *A = this;
	int32 doShift = false;
	uint16 j;
	int32 numLists = ENTITYLIST_PEDS_OVERLAP + 1;
	CPhysical *boat = 0;

	center = A->GetBoundCentre();
	center.w = A->GetBoundRadius();
	if (A->Is6())
		return false;

	for (; numLists--; lists++) {
		CPtrNode *node = lists->first;
		while (node) {
			CPhysical *B = (CPhysical *)node->item;
			node = node->next;
			bool skipShift = false;
			bool canshift;

			if (B->Is6() || B->IsBuilding() || (B->IsObject() && B->bInfiniteMass))
				canshift = true;
			else if ((A->IsPed() && B->IsObject() && B->GetIsStatic() && !((CObject *)B)->bHasBeenDamaged))
				canshift = true;
			else
				canshift = false;

			if (B == A || B->m_scanCode == CWorld::GetCurrentScanCode() || !B->bUsesCollision ||
				(A->bHasHitWall && !canshift) || !B->GetIsTouching(center, center.w))
				continue;

			if (B->IsBuilding())
				skipShift = false;
			else if (IsLightWithoutShift(A->m_modelIndex) && (B->IsVehicle() || B->IsPed()) && A->GetUp().z < 0.66f)
				skipShift = true;
			else if ((A->IsVehicle() || A->IsPed()) && B->GetUp().z < 0.66f && IsLightWithoutShift(B->m_modelIndex))
				skipShift = true;
			else if (A->IsObject() && B->IsVehicle()) {
				CObject *obj = (CObject *)A;
				if (obj->ObjectCreatedBy == TEMP_OBJECT || obj->bHasBeenDamaged || !obj->GetIsStatic()) {
					if (obj->m_pCollidingEntity == B)
						skipShift = true;
					else {
						CMatrix inv;
						CVector size = CModelInfo::GetModelInfo(A->m_modelIndex)->GetColModel()->boundingBox.max -
							CModelInfo::GetModelInfo(A->m_modelIndex)->GetColModel()->boundingBox.min;
						size = A->GetMatrix() * size;
						if (size.z < B->GetPosition().z) {
							skipShift = true;
							obj->m_pCollidingEntity = B;
						} else {
							const CMatrix &m = B->GetMatrix();
							inv = Invert(m, inv);
							if ((inv * size).z < 0.0f) {
								skipShift = true;
								obj->m_pCollidingEntity = B;
							}
						}
					}
				} else if (obj->m_pCollidingEntity == B)
					obj->m_pCollidingEntity = 0;
			} else if (A->IsVehicle() && B->IsObject()) {
				CObject *obj = (CObject *)B;
				if (obj->ObjectCreatedBy == TEMP_OBJECT || obj->bHasBeenDamaged || !obj->GetIsStatic()) {
					if (obj->m_pCollidingEntity == A)
						skipShift = true;
					else {
						CMatrix inv;
						CVector size = CModelInfo::GetModelInfo(B->m_modelIndex)->GetColModel()->boundingBox.max -
							CModelInfo::GetModelInfo(B->m_modelIndex)->GetColModel()->boundingBox.min;
						size = B->GetMatrix() * size;
						if (size.z < A->GetPosition().z)
							skipShift = true;
						else {
							const CMatrix &m = A->GetMatrix();
							inv = Invert(m, inv);
							if ((inv * size).z < 0.0f)
								skipShift = true;
						}
					}
				} else if (obj->m_pCollidingEntity == A)
					obj->m_pCollidingEntity = 0;
			} else if (IsBodyPart(A->GetModelIndex()) && B->IsPed())
				skipShift = true;
			else if (A->IsPed() && IsBodyPart(B->GetModelIndex()))
				skipShift = true;
			else if (A->IsPed() && ((CPed *)A)->m_pCollidingEntity == B)
				skipShift = true;
			else if ((B->IsPed() && A == ((CPed *)B)->m_pCollidingEntity))
				skipShift = true;

			if (skipShift)
				continue;

			B->m_scanCode = CWorld::GetCurrentScanCode();
			int32 numCollisions = A->ProcessEntityCollision(B, colpoints);
			if (numCollisions <= 0)
				continue;

			int32 mostColliding = 0;
			for (j = 1; j < numCollisions; j++)
				if (colpoints[j].GetDepth() > colpoints[mostColliding].GetDepth())
					mostColliding = j;

			if (CWorld::bSecondShift) {
				for (j = 0; j < numCollisions; j++)
					shift += colpoints[j].GetNormal() * colpoints[j].GetDepth() * 1.5f * (1.0f / numCollisions);
			} else {
				for (j = 0; j < numCollisions; j++)
					shift += colpoints[j].GetNormal() * colpoints[j].GetDepth() * 1.2f * (1.0f / numCollisions);
			}

			if (A->IsVehicle() && B->IsVehicle()) {
				CVector dir = A->GetPosition() - B->GetPosition();
				dir.Normalise();
				if (dir.z < 0.0f && dir.z < A->GetForward().z && dir.z < A->GetRight().z)
					dir.z = Min(0.0f, MinF(A->GetRight().z, A->GetForward().z));
				shift += dir * colpoints[mostColliding].GetDepth() * 0.5f;
			} else if (A->IsPed() && B->IsVehicle() && ((CVehicle *)B)->m_vehType == VEHICLE_TYPE_BOAT) {
				CVector dir = colpoints[mostColliding].GetNormal();
				float f = Min(Abs(dir.z), 0.9f);
				f = 1.0f - f;
				dir.z = 0.0f;
				dir.Normalise();
				shift += dir * colpoints[mostColliding].GetDepth() * (1.0f / f);
				boat = B;
			} else if (B->IsPed() && A->IsVehicle() && ((CVehicle *)A)->m_vehType == VEHICLE_TYPE_BOAT) {
				CVector dir = colpoints[mostColliding].GetNormal() * -1.0f;
				float f = Min(Abs(dir.z), 0.9f);
				f = 1.0f - f;
				dir.z = 0.0f;
				dir.Normalise();
				CVector pos = B->GetPosition();
				pos += dir * colpoints[mostColliding].GetDepth() * (1.0f / f);
				B->SetPosition(pos);
				if (B->IsVehicle()) // never true here, also in the original
					B->ProcessEntityCollision(A, colpoints);
			} else {
				if (CWorld::bSecondShift)
					shift += colpoints[mostColliding].GetNormal() * colpoints[mostColliding].GetDepth() * 0.4f;
				else
					shift += colpoints[mostColliding].GetNormal() * colpoints[mostColliding].GetDepth() * 0.2f;
			}
			doShift = true;
		}
	}

	if (doShift) {
		CVector pos = GetPosition() + shift;
		SetPosition(pos);
		if (boat)
			ProcessEntityCollision(boat, colpoints);
		return true;
	}
	return false;
}

bool
CPhysical::ProcessCollisionSectorList_SimpleCar(CSector *sector)
{
	static CColPoint colpoints[MAX_COLLISION_POINTS];
	CVector center; // w holds the radius
	CPhysical *A = this;
	float impulseA = -1.0f;
	float impulseB = -1.0f;
	int32 i;

	if (!A->bUsesCollision)
		return false;

	center = A->GetBoundCentre();
	center.w = A->GetBoundRadius();

	for (int32 listtype = 3; listtype != -1; listtype--) {
		CPtrList *list;
		switch (listtype) {
		case 0: list = &sector->m_lists[ENTITYLIST_VEHICLES]; break;
		case 1: list = &sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP]; break;
		case 2: list = &sector->m_lists[ENTITYLIST_OBJECTS]; break;
		case 3: list = &sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP]; break;
		}

		CPtrNode *node = list->first;
		while (node) {
			CPhysical *B = (CPhysical *)node->item;
			node = node->next;
			bool fallenLight = false;
			if (B->IsObject() && ((CObject *)B)->bIsStreetLight && B->GetUp().z < 0.66f)
				fallenLight = true;
			if (B == A || fallenLight || B->m_scanCode == CWorld::GetCurrentScanCode() || !B->bUsesCollision ||
				!B->GetIsTouching(center, center.w))
				continue;

			B->m_scanCode = CWorld::GetCurrentScanCode();
			A->ProcessEntityCollision(B, colpoints); //! @bug probably: called twice
			int32 numCollisions = A->ProcessEntityCollision(B, colpoints);
			if (numCollisions <= 0)
				continue;

			if (A->bHasContacted && B->bHasContacted) {
				for (i = 0; i < numCollisions; i++) {
					if (!A->ApplyCollision(B, colpoints[i], impulseA, impulseB))
						continue;
					A->SetDamagedPieceRecord(colpoints[i].surfaceA.piece, impulseA, B, colpoints[i].GetNormal());
					B->SetDamagedPieceRecord(colpoints[i].surfaceB.piece, impulseB, A, colpoints[i].GetNormal());
					DMAudio.ReportCollision(A, B, colpoints[i].surfaceA.type, colpoints[i].surfaceB.type, impulseA,
						Max((B->m_vecMoveSpeed - A->m_vecMoveSpeed).MagnitudeSqr(),
							(B->m_vecTurnSpeed - A->m_vecTurnSpeed).MagnitudeSqr()));
				}
			} else if (A->bHasContacted) {
				CVector savedMoveFriction = A->m_vecMoveFriction;
				CVector savedTurnFriction = A->m_vecTurnFriction;
				A->SetHasContacted(false);
				A->m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
				A->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
				for (i = 0; i < numCollisions; i++) {
					if (!A->ApplyCollision(B, colpoints[i], impulseA, impulseB))
						continue;
					A->SetDamagedPieceRecord(colpoints[i].surfaceA.piece, impulseA, B, colpoints[i].GetNormal());
					B->SetDamagedPieceRecord(colpoints[i].surfaceB.piece, impulseB, A, colpoints[i].GetNormal());
					DMAudio.ReportCollision(A, B, colpoints[i].surfaceA.type, colpoints[i].surfaceB.type, impulseA,
						Max((B->m_vecMoveSpeed - A->m_vecMoveSpeed).MagnitudeSqr(),
							(B->m_vecTurnSpeed - A->m_vecTurnSpeed).MagnitudeSqr()));
					if (A->ApplyFriction(
							B, CSurfaceTable::GetAdhesiveLimit(colpoints[i]) / (float)numCollisions, colpoints[i])) {
						A->SetHasContacted(true);
						B->SetHasContacted(true);
					}
				}
				if (!A->bHasContacted) {
					A->SetHasContacted(true);
					A->m_vecMoveFriction = savedMoveFriction;
					A->m_vecTurnFriction = savedTurnFriction;
				}
			} else if (B->bHasContacted) {
				CVector savedMoveFriction = B->m_vecMoveFriction;
				CVector savedTurnFriction = B->m_vecTurnFriction;
				B->SetHasContacted(false);
				B->m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
				B->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
				for (i = 0; i < numCollisions; i++) {
					if (!A->ApplyCollision(B, colpoints[i], impulseA, impulseB))
						continue;
					A->SetDamagedPieceRecord(colpoints[i].surfaceA.piece, impulseA, B, colpoints[i].GetNormal());
					B->SetDamagedPieceRecord(colpoints[i].surfaceB.piece, impulseB, A, colpoints[i].GetNormal());
					DMAudio.ReportCollision(A, B, colpoints[i].surfaceA.type, colpoints[i].surfaceB.type, impulseA,
						Max((B->m_vecMoveSpeed - A->m_vecMoveSpeed).MagnitudeSqr(),
							(B->m_vecTurnSpeed - A->m_vecTurnSpeed).MagnitudeSqr()));
					if (A->ApplyFriction(
							B, CSurfaceTable::GetAdhesiveLimit(colpoints[i]) / (float)numCollisions, colpoints[i])) {
						A->SetHasContacted(true);
						B->SetHasContacted(true);
					}
				}
				if (!B->bHasContacted) {
					B->SetHasContacted(true);
					B->m_vecMoveFriction = savedMoveFriction;
					B->m_vecTurnFriction = savedTurnFriction;
				}
			} else {
				for (i = 0; i < numCollisions; i++) {
					if (!A->ApplyCollision(B, colpoints[i], impulseA, impulseB))
						continue;
					A->SetDamagedPieceRecord(colpoints[i].surfaceA.piece, impulseA, B, colpoints[i].GetNormal());
					B->SetDamagedPieceRecord(colpoints[i].surfaceB.piece, impulseB, A, colpoints[i].GetNormal());
					DMAudio.ReportCollision(A, B, colpoints[i].surfaceA.type, colpoints[i].surfaceB.type, impulseA,
						Max((B->m_vecMoveSpeed - A->m_vecMoveSpeed).MagnitudeSqr(),
							(B->m_vecTurnSpeed - A->m_vecTurnSpeed).MagnitudeSqr()));
					if (A->ApplyFriction(
							B, CSurfaceTable::GetAdhesiveLimit(colpoints[i]) / (float)numCollisions, colpoints[i])) {
						A->SetHasContacted(true);
						B->SetHasContacted(true);
					}
				}
			}

			if (B->GetStatus() == STATUS_SIMPLE) {
				B->SetStatus(STATUS_PHYSICS);
				if (B->IsVehicle())
					CCarCtrl::SwitchVehicleToRealPhysics((CVehicle *)B);
			}
			return true;
		}
	}
	return false;
}

int32
CPhysical::ProcessEntityCollision(CEntity *ent, CColPoint *colpoints)
{
	if (GetIsTouching(ent)) {
		int32 numSpheres = CCollision::ProcessColModels(
			GetMatrix(), *GetColModel(), ent->GetMatrix(), *ent->GetColModel(), colpoints, 0, 0);
		if (numSpheres > 0) {
			AddCollisionRecord(ent);
			if (!ent->IsBuilding())
				((CPhysical *)ent)->AddCollisionRecord(this);
			if (ent->IsBuilding() || ent->GetIsStatic())
				SetHasHitWall(true);
		}
		return numSpheres;
	}
	return 0;
}

void
CPhysical::RemoveRefsToEntity(CEntity *ent)
{
	int16 i = 0, j;
	while (i < m_nCollisionRecords) {
		if (m_aCollisionRecords[i] == ent) {
			for (j = i; j < m_nCollisionRecords - 1; j++)
				m_aCollisionRecords[j] = m_aCollisionRecords[j + 1];
			m_nCollisionRecords--;
		} else
			i++;
	}
}

void
CPhysical::PlacePhysicalRelativeToOtherPhysical(CPhysical *other, CPhysical *phys, CVector localPos)
{
	CVector pos;
	pos = other->GetMatrix() * localPos;
	pos += CTimer::GetTimeStep() * 0.9f * other->GetMoveSpeed();
	CWorld::Remove(phys);
	phys->GetMatrix() = other->GetMatrix();
	phys->SetPosition(pos);
	phys->m_vecMoveSpeed = other->m_vecMoveSpeed;
	phys->GetMatrix().UpdateRW();
	phys->UpdateRslNode();
	CWorld::Add(phys);
}
