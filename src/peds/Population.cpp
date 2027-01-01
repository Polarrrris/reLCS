// CPopulation. Follows Vice City; new in LCS: snow, bigger crowds during gang wars (groups of gang members in formation
// or in a circle), placing couples
#include "illegalcopy.h"
#include "tostring.h"
#include "population.h"
#include "world.h"
#include "pools.h"
#include "game.h"
#include "script.h"
#include "darkel.h"
#include "gangs.h"
#include "general.h"
#include "timer.h"
#include "clock.h"
#include "camera.h"
#include "radar.h"
#include "weather.h"
#include "surface.h"
#include "shadows.h"
#include "streaming.h"
#include "carctrl.h"
#include "pathfind.h"
#include "pedplacement.h"
#include "modelinfo.h"
#include "modelindices.h"
#include "visibility.h"
#include "object.h"
#include "script.h"
#include "darkel.h"
#include "inifile.h"
enum { MAX_COLLISION_POINTS = 32 }; // also in CollisionVu.cpp and Physical.cpp

#define MIN_CREATION_DIST 40.0f // not for the start of the game (see GeneratePedsAtStartOfGame)
#define CREATION_RANGE 10.0f // added to MIN_CREATION_DIST
#define OFFSCREEN_CREATION_MULT 0.5f
#define PED_REMOVE_DIST (MIN_CREATION_DIST + CREATION_RANGE + 1.0f)
#define PED_REMOVE_DIST_SPECIAL (MIN_CREATION_DIST + CREATION_RANGE + 15.0f) // for peds with bCullExtraFarAway

float CPopulation::PedDensityMultiplier = 1.0f;
int32 CPopulation::m_AllRandomPedsThisType = -1;
bool CPopulation::ms_bGivePedsWeapons = false;
int32 CPopulation::MaxNumberOfPedsInUse = 30;
int32 CPopulation::MaxNumberOfPedsInUseInterior = 40;
PedGroup *CPopulation::ms_pPedGroups = nil;
int32 CPopulation::ms_nNumCivMale, CPopulation::ms_nNumCivFemale, CPopulation::ms_nNumCop,
	CPopulation::ms_nNumEmergency;
int32 CPopulation::ms_nNumGang1, CPopulation::ms_nNumGang2, CPopulation::ms_nNumGang3, CPopulation::ms_nNumGang4,
	CPopulation::ms_nNumGang5, CPopulation::ms_nNumGang6, CPopulation::ms_nNumGang7, CPopulation::ms_nNumGang8,
	CPopulation::ms_nNumGang9;
int32 CPopulation::ms_nNumDummy, CPopulation::ms_nTotalCivPeds, CPopulation::ms_nTotalGangPeds,
	CPopulation::ms_nTotalPeds;
bool CPopulation::bZoneChangeHasHappened;
int32 CPopulation::ms_nTotalMissionPeds, CPopulation::ms_nTotalCarPassengerPeds;
uint8 CPopulation::m_CountDownToPedsAtStart;
int32 gLastSelectedCivilianIndex;
//! GUESS: some object whose constructor stores nothing stood here, of which kind is not known
CVector2D gUnkPopulation;

// Names of the helpers are ours

//! MAYBE: this helper and the next six are ours, whether the original had them is not known
inline float
GetMinCreationDist()
{
	return CPopulation::PedCreationDistMultiplier() * MIN_CREATION_DIST;
}
inline float
GetMaxCreationDist()
{
	return CPopulation::PedCreationDistMultiplier() * (MIN_CREATION_DIST + CREATION_RANGE);
}
inline bool
IsTooCloseToCreatePed(const CVector &coors, const CVector &playerCoors)
{
	return (coors - playerCoors).Magnitude2D() < CPopulation::PedCreationDistMultiplier() * MIN_CREATION_DIST;
}
inline bool
IsTooCloseToPlayer(const CVector &coors)
{
	CVector dist = coors - FindPlayerPed()->GetPosition();
	return dist.Magnitude2D() < CPopulation::PedCreationDistMultiplier() * MIN_CREATION_DIST;
}
inline void
MovePed(CPed *ped, float x, float y, float z)
{
	ped->px = x;
	ped->py = y;
	ped->pz = z;
}
inline bool
IsPedModelLoaded(int32 model)
{
	return CModelInfo::GetModelInfo(model)->GetRslObject() != nil;
}
inline int32
GetPedTypeOfModel(int32 model)
{
	return ((CPedModelInfo *)CModelInfo::GetModelInfo(model))->m_pedType;
}

void
CPopulation::Initialise()
{
	debug("Initialising CPopulation...\n");
	ms_nNumCivMale = 0;
	ms_nNumCivFemale = 0;
	ms_nNumCop = 0;
	ms_nNumEmergency = 0;
	ms_nNumGang1 = 0;
	ms_nNumGang2 = 0;
	ms_nNumGang3 = 0;
	ms_nNumGang4 = 0;
	ms_nNumGang5 = 0;
	ms_nNumGang6 = 0;
	ms_nNumGang7 = 0;
	ms_nNumGang8 = 0;
	ms_nNumGang9 = 0;
	ms_nNumDummy = 0;
	ms_nTotalCarPassengerPeds = 0;
	ms_nTotalCivPeds = 0;
	ms_nTotalGangPeds = 0;
	ms_nTotalPeds = 0;
	ms_nTotalMissionPeds = 0;
	m_CountDownToPedsAtStart = 2;
	bZoneChangeHasHappened = false; // GTA III leftover
	PedDensityMultiplier = 1.0f;
	m_AllRandomPedsThisType = -1;
	debug("CPopulation ready\n");
}

void
CPopulation::Shutdown()
{
	debug("Shutting down CPopulation...\n");
	debug("CPopulation shut down\n");
}

void
CPopulation::Update(bool addPeds)
{
	unk_2EF9E8();
	ManagePopulation();
	RemovePedsIfThePoolGetsFull();
	MoveCarsAndPedsOutOfAbandonedZones();
	if (m_CountDownToPedsAtStart != 0) {
		if (--m_CountDownToPedsAtStart == 0)
			GeneratePedsAtStartOfGame();
	} else {
		ms_nTotalCivPeds = ms_nNumCivMale + ms_nNumCivFemale;
		ms_nTotalGangPeds = ms_nNumGang1 + ms_nNumGang2 + ms_nNumGang3 + ms_nNumGang4 + ms_nNumGang5 + ms_nNumGang6 +
			ms_nNumGang7 + ms_nNumGang8 + ms_nNumGang9;
		ms_nTotalPeds = ms_nTotalCivPeds + ms_nTotalGangPeds + ms_nNumCop + ms_nNumEmergency + ms_nNumDummy;
		ms_nTotalPeds -= ms_nTotalCarPassengerPeds;
		if (!CCutsceneMgr::IsCutsceneProcessing() && addPeds)
			AddToPopulation(TheCamera.GenerationDistMultiplier * GetMinCreationDist(),
				TheCamera.GenerationDistMultiplier * GetMaxCreationDist(),
				PedCreationDistMultiplier() * ((MIN_CREATION_DIST + CREATION_RANGE) * OFFSCREEN_CREATION_MULT) -
					CREATION_RANGE,
				PedCreationDistMultiplier() * ((MIN_CREATION_DIST + CREATION_RANGE) * OFFSCREEN_CREATION_MULT));
#ifdef LCS_LIBRW
		extern int32 gMorePeople; // extras/World.cpp
		for (int32 i = 0; i < gMorePeople && !CCutsceneMgr::IsCutsceneProcessing() && addPeds; i++) {
			ms_nTotalPeds = ms_nNumCivMale + ms_nNumCivFemale + ms_nTotalGangPeds + ms_nNumCop + ms_nNumEmergency +
				ms_nNumDummy - ms_nTotalCarPassengerPeds;
			AddToPopulation(TheCamera.GenerationDistMultiplier * GetMinCreationDist(),
				TheCamera.GenerationDistMultiplier * GetMaxCreationDist(),
				PedCreationDistMultiplier() * ((MIN_CREATION_DIST + CREATION_RANGE) * OFFSCREEN_CREATION_MULT) -
					CREATION_RANGE,
				PedCreationDistMultiplier() * ((MIN_CREATION_DIST + CREATION_RANGE) * OFFSCREEN_CREATION_MULT));
		}
#endif
	}
}

void
CPopulation::GeneratePedsAtStartOfGame()
{
	for (int16 i = 0; i < 100; i++) {
		ms_nTotalCivPeds = ms_nNumCivMale + ms_nNumCivFemale;
		ms_nTotalGangPeds = ms_nNumGang1 + ms_nNumGang2 + ms_nNumGang3 + ms_nNumGang4 + ms_nNumGang5 + ms_nNumGang6 +
			ms_nNumGang7 + ms_nNumGang8 + ms_nNumGang9;
		ms_nTotalPeds = ms_nTotalCivPeds + ms_nTotalGangPeds + ms_nNumCop + ms_nNumEmergency + ms_nNumDummy;
		ms_nTotalPeds -= ms_nTotalCarPassengerPeds;
		// The minimum distance is 10 only at the start of the game
		AddToPopulation(10.0f, PedCreationDistMultiplier() * (MIN_CREATION_DIST + CREATION_RANGE), 10.0f,
			PedCreationDistMultiplier() * (MIN_CREATION_DIST + CREATION_RANGE));
	}
}

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
inline float
PedRemoveDistSpecial()
{
	return CPopulation::PedCreationDistMultiplier() * PED_REMOVE_DIST_SPECIAL;
}
inline float
DistanceTo(const CVector &a, const CVector &b)
{
	return sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}
inline bool
IsGangMember(CPed *ped)
{
	int32 type = ped->m_nPedType;
	if (type < PEDTYPE_GANG1)
		return false;
	if (type > PEDTYPE_GANG9)
		return false;
	return true;
}
//! MAYBE: a helper of ours, whether the original had one is not known
inline float
CameraScaledRemoveDist()
{
	return TheCamera.GenerationDistMultiplier * PED_REMOVE_DIST;
}

void
CPopulation::ManagePopulation()
{
	uint16 frameMod32 = CTimer::m_FrameCounter & 31;
	int32 i;
	float dist;
	CPool<CObject, CCutsceneObject> *objectPool = CPools::GetObjectPool();
	CPool<CPed, CPlayerPed> *pedPool = CPools::GetPedPool();
	CPool<CDummy> *dummyPool = CPools::GetDummyPool();
	CVector playerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
	CVector vecDist, vecDist2, unk_30; //! GUESS: the last one is unused, inferred from the size of the frame

	// Delete temporary objects when they are too far away and turn the others into dummies (lamp posts and so on)
#ifdef LCS_LIBRW // the same share in the same frame as without the reserve (pools.h), which comes with the last one
	int32 poolSize = objectPool->GetSizeWithoutReserve();
	int32 end = frameMod32 == 31 ? objectPool->GetSize() : poolSize * (frameMod32 + 1) / 32;
	for (i = frameMod32 * poolSize / 32; i < end; i++) {
#else
	int32 poolSize = objectPool->GetSize();
	for (i = frameMod32 * poolSize / 32; i < poolSize * (frameMod32 + 1) / 32; i++) {
#endif
		CObject *obj = objectPool->GetSlot(i);
		if (obj && obj->CanBeDeleted()) {
			vecDist = obj->GetPosition() - playerPos;
			dist = vecDist.Magnitude();
			vecDist2 = obj->m_objectMatrix.GetPosition() - playerPos;
			float dist2 = vecDist2.Magnitude();
			if (obj->ObjectCreatedBy == TEMP_OBJECT) {
				if (obj->GetModelIndex() == gpModelIndices->MI_ROADWORKBARRIER1 ||
					obj->GetModelIndex() == gpModelIndices->MI_BEACHBALL) {
					if (dist > 120.0f) {
						CWorld::Remove(obj);
						delete obj;
					}
				} else if (dist > 51.0f || dist > 25.0f && !obj->GetIsOnScreen() ||
					CTimer::GetTimeInMilliseconds() > obj->m_nEndOfLifeTime) {
					CWorld::Remove(obj);
					delete obj;
				}
			} else if (dist > 80.0f && dist2 > 80.0f) {
				if (obj->ObjectCreatedBy != CUTSCENE_OBJECT && TestRoomForDummyObject(obj))
					ConvertToDummyObject(obj);
			}
		}
	}

	// Dummies have no collision, so they are turned back into objects when the player comes near
	poolSize = dummyPool->GetSize();
	for (i = frameMod32 * poolSize / 32; i < poolSize * (frameMod32 + 1) / 32; i++) {
		CDummy *dummy = dummyPool->GetSlot(i);
		if (dummy) {
			vecDist = dummy->GetPosition() - playerPos;
			dist = vecDist.Magnitude();
			if (dist < 80.0f)
				ConvertToRealObject((CDummyObject *)dummy);
		}
	}

	i = pedPool->GetSize();
	while (i--) {
		CPed *ped = pedPool->GetSlot(i);
		if (ped && !ped->IsPlayer() && ped->CanBeDeleted() && !ped->bInVehicle) {
			int32 timeSinceDeath = CTimer::GetTimeInMilliseconds() - ped->m_bloodyFootprintCountOrDeathTime;
			if (ped->m_nPedState == PED_DEAD &&
				(timeSinceDeath > 30000 || CDarkel::FrenzyOnGoing() && timeSinceDeath > 15000))
				ped->bFadeOut = true;
			if (ped->bFadeOut &&
				CVisibilityComponents::GetElementGroupAlpha((RslElementGroup *)ped->m_rslObject) == 0) {
				RemovePed(ped);
				continue;
			}

			bool farAway = false;
			float distToPed = DistanceTo(ped->GetPosition(), playerPos);
			int32 pedType = ped->m_nPedType;
			if (pedType < PEDTYPE_GANG1)
				goto notGang;
			if (pedType <= PEDTYPE_GANG9)
				distToPed -= 30.0f;
			else
			notGang:
				if (ped->bDeadPedInFrontOfCar == true && ped->m_vehicleInAccident)
					distToPed = 0.0f;

			if (TheCamera.GenerationDistMultiplier * PedRemoveDistSpecial() < distToPed)
				farAway = true;
			else if ((!ped->bCullExtraFarAway && PedCreationDistMultiplier() * CameraScaledRemoveDist() < distToPed))
				farAway = true;
			else if (PedCreationDistMultiplier() * ((MIN_CREATION_DIST + CREATION_RANGE) * OFFSCREEN_CREATION_MULT) <
				distToPed) {
				if (CTimer::GetTimeInMilliseconds() > ped->m_nExtendedRangeTimer && !ped->GetIsOnScreen()) {
					if (TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_SNIPER &&
						TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_SNIPER_RUNABOUT &&
						TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_CAMERA &&
						!TheCamera.Cams[TheCamera.ActiveCam].LookingLeft &&
						!TheCamera.Cams[TheCamera.ActiveCam].LookingRight &&
						!TheCamera.Cams[TheCamera.ActiveCam].LookingBehind)
						farAway = true;
				}
			} else
				ped->m_nExtendedRangeTimer = ped->m_nPedType == PEDTYPE_COP ? CTimer::GetTimeInMilliseconds() + 10000
																			: CTimer::GetTimeInMilliseconds() + 4000;

			if (ped->bRemoveFromWorld == true)
				farAway = false;
			if (!farAway)
				continue;

			if (ped->m_nPedState == PED_DEAD && !ped->bFadeOut) {
				CVector pedPos = ped->GetPosition();
				float angle = (uint8)CGeneral::GetRandomNumber() * (3.14f / 128.0f);
				switch (CGeneral::GetRandomNumber() % 3) {
				case 0:
					CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpOutline1Tex, &pedPos, 0.9f * cosf(angle),
						0.9f * sinf(angle), 0.9f * sinf(angle), -0.9f * cosf(angle), 255, 255, 255, 255, 4.0f, 40000,
						1.0f);
					break;
				case 1:
					CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpOutline2Tex, &pedPos, 0.9f * cosf(angle),
						0.9f * sinf(angle), 0.9f * sinf(angle), -0.9f * cosf(angle), 255, 255, 255, 255, 4.0f, 40000,
						1.0f);
					break;
				case 2:
					CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpOutline3Tex, &pedPos, 0.9f * cosf(angle),
						0.9f * sinf(angle), 0.9f * sinf(angle), -0.9f * cosf(angle), 255, 255, 255, 255, 4.0f, 40000,
						1.0f);
					break;
				}
			}
			if (ped->GetModelIndex() != (uint32)-1 && ped->GetIsOnScreen())
				ped->bFadeOut = true;
			else
				RemovePed(ped);
		}
	}
}

#ifdef LCS_PC
// Not in the original. TS1 (499686) never releases the second and third guard of each target: after some forty targets
// the pool is full, and CREATE_CHAR has no test for it. Before that happens those go that no script asks for any more:
// first the dead, then the one farthest away that has no marker and does not follow the player.
static void
MakeRoomForScripts()
{
	CPool<CPed, CPlayerPed> *pool = CPools::GetPedPool();
	if (pool->GetNoOfUsedSpaces() <= pool->GetSize() - 16)
		return;
	CPed *best = nil;
	float most = 60.0f;
	bool dead = false;
	for (int32 i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *ped = pool->GetSlot(i);
		if (ped == nil || ped->IsPlayer() || ped->CharCreatedBy != MISSION_CHAR || ped->m_leader == FindPlayerPed())
			continue;
		if (ped->bInVehicle && ped->m_pMyVehicle == FindPlayerVehicle())
			continue;
		const bool isDead = ped->DyingOrDead();
		const float distance = (TheCamera.GetPosition() - ped->GetPosition()).Magnitude();
		if (dead && !isDead || (isDead ? distance < 15.0f : distance < 60.0f) || dead == isDead && distance < most)
			continue;
		bool marked = false;
		for (int32 k = 0; k < 75 && !marked; k++)
			marked = CRadar::ms_RadarTrace[k].m_bInUse && CRadar::ms_RadarTrace[k].m_eBlipType == BLIP_CHAR &&
				pool->GetAt(CRadar::ms_RadarTrace[k].m_nEntityHandle) == ped;
		if (!marked) {
			best = ped;
			most = distance;
			dead = isDead;
		}
	}
	if (best == nil)
		return;
	CTheScripts::MissionCleanUp.RemoveEntityFromList(pool->GetIndex(best), CLEANUP_CHAR);
	CTheScripts::RemoveThisPed(best);
}
#endif

void
CPopulation::RemovePedsIfThePoolGetsFull()
{
	PC_ONLY(MakeRoomForScripts();)
	if ((CTimer::GetFrameCounter() & 7) == 4) {
		CPool<CPed, CPlayerPed> *pedPool = CPools::GetPedPool();
		if (pedPool->GetNoOfFreeSpaces() < 8) {
			CPed *closestPed = nil;
			float closestDist = 10000000.0f;
			int32 i = pedPool->GetSize();
			while (i--) {
				CPed *ped = pedPool->GetSlot(i);
				if (ped && ped->CanBeDeleted()) {
					float dist = (TheCamera.GetPosition() - ped->GetPosition()).Magnitude();
					if (dist < closestDist) {
						closestDist = dist;
						closestPed = ped;
					}
				}
			}
			if (closestPed) {
				CWorld::Remove(closestPed);
				delete closestPed;
			}
		}
	}
}

void
CPopulation::ConvertAllObjectsToDummyObjects()
{
	int32 i = CPools::GetObjectPool()->GetSize();
	while (i--) {
		CObject *obj = CPools::GetObjectPool()->GetSlot(i);
		if (obj && obj->CanBeDeleted())
			ConvertToDummyObject(obj);
	}
}

void
CPopulation::ConvertToRealObject(CDummyObject *dummy)
{
	if (!TestSafeForRealObject(dummy))
		return;
	CObject *obj = new CObject(dummy);
	if (obj == nil)
		return;
	CWorld::Remove(dummy);
	delete dummy;
	CWorld::Add(obj);

	if (IsGlass(obj->GetModelIndex()) &&
		!((CSimpleModelInfo *)CModelInfo::GetModelInfo(obj->GetModelIndex()))->IsArtistGlass())
		obj->bIsVisible = false;
	else if (obj->GetModelIndex() == gpModelIndices->MI_BUOY) {
		obj->SetIsStatic(false);
		obj->m_vecMoveSpeed = CVector(0.0f, 0.0f, -0.001f);
		obj->bTouchingWater = true;
		obj->AddToMovingList();
	}
}

void
CPopulation::ConvertToDummyObject(CObject *obj)
{
	CDummyObject *dummy = new CDummyObject(obj);
	dummy->GetMatrix() = obj->m_objectMatrix;
	dummy->GetMatrix().UpdateRW();
	dummy->UpdateRslNode();
	if (IsGlass(obj->GetModelIndex()) &&
		!((CSimpleModelInfo *)CModelInfo::GetModelInfo(obj->GetModelIndex()))->IsArtistGlass())
		dummy->bIsVisible = false;
	CWorld::Remove(obj);
	delete obj;
	CWorld::Add(dummy);
}

bool
CPopulation::TestRoomForDummyObject(CObject *obj)
{
	CVector pos = obj->m_objectMatrix.GetPosition();
	int16 numColliding;
	CWorld::FindObjectsKindaColliding(
		pos, obj->GetBoundRadius(), false, &numColliding, 2, nil, false, true, true, false, false);
	return numColliding == 0;
}

bool
CPopulation::TestSafeForRealObject(CDummyObject *dummy)
{
	CColModel *dummyCol = dummy->GetColModel();
	float radius = dummyCol->boundingSphere.radius;
	int32 minX = Max(CWorld::GetSectorIndex(dummy->GetPosition().x - radius), 0);
	int32 minY = Max(CWorld::GetSectorIndex(dummy->GetPosition().y - radius), 0);
	//! @bug one too many, as in Vice City
	int32 maxX = Min(CWorld::GetSectorIndex(dummy->GetPosition().x + radius), NUMSECTORS_X);
	int32 maxY = Min(CWorld::GetSectorIndex(dummy->GetPosition().y + radius), NUMSECTORS_Y);
	float colRadius = dummy->GetBoundRadius();
	CVector colCentre;
	dummy->GetBoundCentre(colCentre);

	static CColPoint aTempColPoints[MAX_COLLISION_POINTS];

	for (int32 y = minY; y <= maxY; y++)
		for (int32 x = minX; x <= maxX; x++) {
			CSector *sector = CWorld::GetSector(x, y);
			CPtrNode *node = sector->m_lists[ENTITYLIST_VEHICLES].first;
			while (node) {
				CVehicle *veh = (CVehicle *)node->item;
				node = node->next;
				if (veh->m_scanCode != CWorld::GetCurrentScanCode() && veh->GetIsTouching(colCentre, colRadius)) {
					veh->m_scanCode = CWorld::GetCurrentScanCode();
					if (CCollision::ProcessColModels(dummy->GetMatrix(), *dummyCol, veh->GetMatrix(),
							*veh->GetColModel(), aTempColPoints, nil, nil) > 0)
						return false;
				}
			}
			node = sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP].first;
			while (node) {
				CVehicle *veh = (CVehicle *)node->item;
				node = node->next;
				if (veh->m_scanCode != CWorld::GetCurrentScanCode() && veh->GetIsTouching(colCentre, colRadius)) {
					veh->m_scanCode = CWorld::GetCurrentScanCode();
					if (CCollision::ProcessColModels(dummy->GetMatrix(), *dummyCol, veh->GetMatrix(),
							*veh->GetColModel(), aTempColPoints, nil, nil) > 0)
						return false;
				}
			}
		}
	return true;
}

// Returns true when a ped was added
//! MAYBE: a helper of ours, whether the original had one is not known
inline float
RandomInRange(const float &low, float high)
{
	return low + (high - low) * base::RandomReal();
} // name ours; the same in Camera.cpp

bool
CPopulation::AddToPopulation(float minDist, float maxDist, float minDistOffScreen, float maxDistOffScreen)
{
	CVector playerCentreOfWorld;
	CVector generatedCoors;
	CZoneInfo zoneInfo;
	CVector unk_90, unk_A0; //! GUESS: both are unused, inferred from the size of the frame
	int32 pedTypeToAdd;
	int32 modelToAdd;
	int32 man = -1, woman = -1;
	bool addCop = false, forceAddingCop = false;
	CPed *gangLeader = nil;
	bool isSecurityGuard = false;
	PC_ONLY(if (CPools::GetPedPool()->GetNoOfUsedSpaces() >
		CPools::GetPedPool()->GetSize() - 12) return false;) // a mission that keeps on making people: the last places
															 // are for it. AddPed has no test for a full pool
	CPlayerInfo *playerInfo = &CWorld::Players[CWorld::PlayerInFocus];
	playerCentreOfWorld = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
	gpTheZones->GetZoneInfoForTimeOfDay(&playerCentreOfWorld, &zoneInfo);

	if (FindPlayerPed()->m_Wanted.m_nWantedLevel > 2) {
		if (CGame::currArea == AREA_MAIN_MAP && (CGeneral::GetRandomNumber() & 0x1F) == 0)
			forceAddingCop = FindPlayerVehicle() != nil;
		uint8 maxCops;
		if (CGame::currArea == AREA_MAIN_MAP)
			maxCops = playerInfo->m_pPed->m_Wanted.m_MaxCops;
		else
			maxCops = playerInfo->m_pPed->m_Wanted.m_MaxCops * 1.6f;
		if (ms_nNumCop < maxCops || forceAddingCop)
			if ((!playerInfo->m_pPed->bInVehicle &&
					(CCarCtrl::NumLawEnforcerCars >= playerInfo->m_pPed->m_Wanted.m_MaximumLawEnforcerVehicles ||
						CCarCtrl::NumRandomCars >= playerInfo->m_nTrafficMultiplier * CCarCtrl::CarDensityMultiplier ||
						CCarCtrl::NumRandomCars + CCarCtrl::NumLawEnforcerCars + CCarCtrl::NumMissionCars +
								CCarCtrl::NumParkedCars + CCarCtrl::NumAmbulancesOnDuty +
								CCarCtrl::NumFiretrucksOnDuty >=
							CCarCtrl::MaxNumberOfCarsInUse)) ||
				forceAddingCop) {
				addCop = true;
				minDist = PedCreationDistMultiplier() * MIN_CREATION_DIST;
				maxDist = PedCreationDistMultiplier() * (MIN_CREATION_DIST + CREATION_RANGE);
			}
	}

	float missionAndWeatherMult = -0.5f * sqrtf(MaxF(CWeather::Snow, CWeather::Rain)) + 1.0f;
	// Taxi side mission
	if (CTheScripts::IsPlayerOnAMission()) {
		CPed *player = FindPlayerPed();
		if (player && player->bInVehicle && player->m_pMyVehicle &&
			(player->m_pMyVehicle->CEntity::GetModelIndex() == MI_TAXI ||
				player->m_pMyVehicle->CEntity::GetModelIndex() == MI_CABBIE ||
				player->m_pMyVehicle->CEntity::GetModelIndex() == MI_BORGNINE ||
				player->m_pMyVehicle->CEntity::GetModelIndex() == MI_KAUFMAN))
			missionAndWeatherMult = 1.0f;
	}
	if (CDarkel::FrenzyOnGoing())
		missionAndWeatherMult = 1.0f;

	int32 maxPeds = CGame::currArea == AREA_MAIN_MAP ? MaxNumberOfPedsInUse : MaxNumberOfPedsInUseInterior;
	float numberMult = CIniFile::PedNumberMultiplier;
	if (CDarkel::FrenzyOnGoing())
		numberMult = 1.0f;
	maxPeds = MinF((zoneInfo.pedDensity + zoneInfo.carDensity) * playerInfo->m_fRoadDensity * PedDensityMultiplier *
			numberMult * missionAndWeatherMult,
		maxPeds);
	if (ms_nTotalPeds >= maxPeds && !addCop)
		return false;

	uint16 decisionThreshold = CGeneral::GetRandomNumberInRange(0, 1000);
	if (decisionThreshold < zoneInfo.copPedThreshold || addCop) {
		pedTypeToAdd = PEDTYPE_COP;
		modelToAdd = ChoosePolicePedOccupation();
	} else {
		int32 i;
		for (i = 0; i < NUM_GANGS; i++) {
			if (decisionThreshold < zoneInfo.gangPedThreshold[i]) {
				if (CGeneral::GetRandomNumberInRange(0, 2) != 0) {
					pedTypeToAdd = PEDTYPE_GANG1 + i;
					isSecurityGuard = IsSecurityGuard((ePedType)pedTypeToAdd);
				} else
					i = NUM_GANGS;
				break;
			}
		}
		if (i == NUM_GANGS || isSecurityGuard) {
			if (!isSecurityGuard && base::RandomReal() > 0.95f) {
				ChooseCivilianCoupleOccupations(zoneInfo.pedGroup, man, woman);
				if (man == -1 || woman == -1)
					return false;
				pedTypeToAdd = GetPedTypeOfModel(man);
			} else {
				if (isSecurityGuard)
					modelToAdd = ChooseGangOccupation(pedTypeToAdd - PEDTYPE_GANG1);
				else
					modelToAdd = ChooseCivilianOccupation(zoneInfo.pedGroup);
				if (modelToAdd == (uint32)-1)
					return false;
				pedTypeToAdd = GetPedTypeOfModel(modelToAdd);
			}
		}
	}
	if (!addCop && m_AllRandomPedsThisType > PEDTYPE_PLAYER1)
		pedTypeToAdd = m_AllRandomPedsThisType;

	int32 pedAmount;
	if (pedTypeToAdd >= PEDTYPE_GANG1 && pedTypeToAdd <= PEDTYPE_GANG9 && !isSecurityGuard)
		pedAmount = ComputeRandomisedGangSize();
	else
		pedAmount = 1;
	float minCreationDist = minDist;
	if (pedTypeToAdd >= PEDTYPE_GANG1 && pedTypeToAdd <= PEDTYPE_GANG9 && !isSecurityGuard) {
		minCreationDist += CGeneral::GetRandomNumberInRange(30.0f, 60.0f);
		maxDist += CGeneral::GetRandomNumberInRange(30.0f, 60.0f);
	}

	int32 node1, node2;
	float randomPos;
	if (!gpThePaths->GeneratePedCreationCoors(playerCentreOfWorld.x, playerCentreOfWorld.y, minCreationDist, maxDist,
			minDistOffScreen, maxDistOffScreen, &generatedCoors, &node1, &node2, &randomPos, nil))
		return false;
	int32 nodeSpawnRate =
		Min((int32)gpThePaths->m_pathNodes[node1].spawnRate, (int32)gpThePaths->m_pathNodes[node2].spawnRate);
	if (nodeSpawnRate != 15)
		DebugPrintf("ped density not 15 (%d)\n", nodeSpawnRate);
	if ((CGeneral::GetRandomNumber() & 0xF) > nodeSpawnRate)
		return false;
	CPathFind::TakeWidthIntoAccountForCoors(&gpThePaths->m_pathNodes[node1], &gpThePaths->m_pathNodes[node2],
		CGeneral::GetRandomNumber(), &generatedCoors.x, &generatedCoors.y);

	if (pedTypeToAdd >= PEDTYPE_GANG1 && pedTypeToAdd <= PEDTYPE_GANG9 && !isSecurityGuard) {
		PlaceGangMembers((ePedType)pedTypeToAdd, pedAmount, generatedCoors);
		return false;
	}
	if (man > -1 && woman > -1) {
		PlaceCouple(PEDTYPE_CIVMALE, man, PEDTYPE_CIVFEMALE, woman, generatedCoors);
		return false;
	}

	for (int32 i = 0; i < pedAmount; i++) {
		if (pedTypeToAdd == PEDTYPE_COP) {
			if (modelToAdd == COP_STREET) {
				if (!CStreaming::HasModelLoaded(MI_COP))
					return false;
			} else if (modelToAdd == COP_FBI) {
				if (!CStreaming::HasModelLoaded(MI_FBI) ||
					!CStreaming::HasModelLoaded(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_MP5)->m_nModelId))
					return false;
			} else if (modelToAdd == COP_SWAT) {
				if (!CStreaming::HasModelLoaded(MI_SWAT) ||
					!CStreaming::HasModelLoaded(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_UZI)->m_nModelId))
					return false;
			} else if (modelToAdd == COP_ARMY) {
				if (!CStreaming::HasModelLoaded(MI_ARMY) ||
					!CStreaming::HasModelLoaded(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_MP5)->m_nModelId) ||
					!CStreaming::HasModelLoaded(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_GRENADE)->m_nModelId))
					return false;
			}
		} else if (!IsPedModelLoaded(modelToAdd))
			return false;
		generatedCoors.z += 0.7f;

		if (i < pedAmount) {
			CGeneral::GetRandomNumber();
			if (gangLeader) { // left over from GTA III, no group gets here any more
				float offsetMax = i * 0.75f;
				offsetMax += 0.75f;
				float offsetMin = i * 0.75f;
				float xOffset = RandomInRange(offsetMin, offsetMax);
				float yOffset = RandomInRange(offsetMin, offsetMax);
				if (CGeneral::GetRandomNumber() & 1)
					xOffset = -xOffset;
				if (CGeneral::GetRandomNumber() & 1)
					yOffset = -yOffset;
				generatedCoors.x = gangLeader->GetPosition().x + xOffset;
				generatedCoors.y = gangLeader->GetPosition().y + yOffset;
			}
		}
		if (!CPedPlacement::IsPositionClearForPed(generatedCoors, -1.0f, -1, nil))
			return false;
		if (i + 1 < pedAmount) {
			bool foundGround;
			float groundZ = CWorld::FindGroundZFor3DCoord(
								generatedCoors.x, generatedCoors.y, generatedCoors.z + 2.0f, &foundGround) +
				0.7f;
			if (!foundGround)
				return false;
			generatedCoors.z = Max(generatedCoors.z, groundZ);
		}
		bool surfaceAndDistIsOk = true;
		if (TheCamera.IsSphereVisible(generatedCoors, 2.0f) &&
			IsTooCloseToCreatePed(generatedCoors, playerCentreOfWorld))
			surfaceAndDistIsOk = false;
		// Skaters only on tarmac and pavement
		if (((CPedModelInfo *)CModelInfo::GetModelInfo(modelToAdd))->m_pedStatType == PEDSTAT_SKATER)
			surfaceAndDistIsOk = IsSkateable(generatedCoors);
		if (!surfaceAndDistIsOk)
			return false;

		CPed *newPed = AddPed((ePedType)pedTypeToAdd, modelToAdd, generatedCoors, 0, true);
		if (forceAddingCop && newPed->m_nPedType == PEDTYPE_COP)
			((CCopPed *)newPed)->m_bThrowsSpikeTrap = true;

		bool gonnaSunbathe = false;
		if (IsSunbather(modelToAdd)) {
			CColPoint foundCol;
			CEntity *foundEnt = nil;
			CWorld::ProcessVerticalLine(generatedCoors + CVector(0.0f, 0.0f, 2.0f), generatedCoors.z - 2.0f, foundCol,
				foundEnt, true, false, false, false, false, false, nil);
			if (foundEnt &&
				(foundCol.surfaceB.type == SURFACE_CONCRETE_BEACH || foundCol.surfaceB.type == SURFACE_SAND) &&
				CClock::GetHours() >= 10 && CClock::GetHours() <= 18 && CWeather::Rain == 0.0f &&
				CWeather::Snow == 0.0f) {
				CEntity *obstacles[2] = { nil, nil };
				gonnaSunbathe = true;
				if (CPedPlacement::IsPositionClearForPed(generatedCoors, 3.0f, 2, obstacles))
					for (int32 j = 0; j < 2; j++)
						if (obstacles[j] && obstacles[j] != newPed)
							gonnaSunbathe = false;
			}
		}
		if (gonnaSunbathe) {
			newPed->m_fRotationCur = newPed->m_fRotationDest = base::RandomReal() * TWOPI;
			if (CGeneral::GetRandomOneInTwo()) // chose the kind of the sunbathing in Vice City, both the same here
				newPed->SetWaitState(WAITSTATE_SUN_BATHE_IDLE, nil);
			else
				newPed->SetWaitState(WAITSTATE_SUN_BATHE_IDLE, nil);
		} else
			newPed->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));

		if (i != 0) {
			newPed->SetLeader(gangLeader);
			newPed->SetPedState(PED_UNKNOWN);
			gangLeader->SetPedState(PED_UNKNOWN);
		} else
			gangLeader = newPed;
		CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)newPed->m_rslObject, 0);
		if (i + 1 > pedAmount || pedAmount <= 1)
			return true;
	}
	return false;
}

CPed *
CPopulation::AddPed(ePedType pedType, uint32 miOrCopType, const CVector &coors, int32 modifier, bool)
{
	CPed *ped;
	int32 value; // weapon or random number
	switch (pedType) {
	case PEDTYPE_CIVMALE:
	case PEDTYPE_CIVFEMALE: {
		ped = new CCivilianPed(pedType, miOrCopType);
		ped->SetPosition(coors);
		ped->SetOrientation(0.0f, 0.0f, 0.0f);
		CWorld::Add(ped);
		if (ms_bGivePedsWeapons) {
			switch (CGeneral::GetRandomNumber() & 3) {
			case 0: value = WEAPONTYPE_COLT45; break;
			case 1: value = WEAPONTYPE_NIGHTSTICK; break;
			case 2: value = WEAPONTYPE_GOLFCLUB; break;
			case 3: value = WEAPONTYPE_TEC9; break;
			default: break;
			}
			if (value != WEAPONTYPE_UNARMED) {
				ped->GiveDelayedWeapon((eWeaponType)value, 25001);
				ped->SetCurrentWeapon((int32)CWeaponInfo::GetWeaponInfo((eWeaponType)value)->m_nWeaponSlot);
			}
		}
		return ped;
	}
	case PEDTYPE_COP: {
		ped = new CCopPed((eCopType)miOrCopType, modifier);
		ped->SetPosition(coors);
		ped->SetOrientation(0.0f, 0.0f, 0.0f);
		CWorld::Add(ped);
		return ped;
	}
	case PEDTYPE_EMERGENCY: {
		ped = new CEmergencyPed(PEDTYPE_EMERGENCY);
		ped->SetPosition(coors);
		ped->SetOrientation(0.0f, 0.0f, 0.0f);
		CWorld::Add(ped);
		return ped;
	}
	case PEDTYPE_FIREMAN: {
		ped = new CEmergencyPed(PEDTYPE_FIREMAN);
		ped->SetPosition(coors);
		ped->SetOrientation(0.0f, 0.0f, 0.0f);
		CWorld::Add(ped);
		return ped;
	}
	case PEDTYPE_GANG1:
	case PEDTYPE_GANG2:
	case PEDTYPE_GANG3:
	case PEDTYPE_GANG4:
	case PEDTYPE_GANG5:
	case PEDTYPE_GANG6:
	case PEDTYPE_GANG7:
	case PEDTYPE_GANG8:
	case PEDTYPE_GANG9: {
		ped = new CCivilianPed(pedType, miOrCopType);
		ped->SetPosition(coors);
		ped->SetOrientation(0.0f, 0.0f, 0.0f);
		CWorld::Add(ped);
		eWeaponType weapon;
		value = CGeneral::GetRandomNumberInRange(0, 100);
		if (value < 50)
			weapon = (eWeaponType)CGangs::GetGangWeapon1(pedType - PEDTYPE_GANG1);
		else
			weapon = (eWeaponType)CGangs::GetGangWeapon2(pedType - PEDTYPE_GANG1);
		ped->GiveDelayedWeapon(weapon, 25001);
		ped->SetCurrentWeapon((int32)CWeaponInfo::GetWeaponInfo(weapon)->m_nWeaponSlot);
		return ped;
	}
	case PEDTYPE_CRIMINAL:
	case PEDTYPE_PROSTITUTE: {
		ped = new CCivilianPed(pedType, miOrCopType);
		ped->SetPosition(coors);
		ped->SetOrientation(0.0f, 0.0f, 0.0f);
		CWorld::Add(ped);
		if (ms_bGivePedsWeapons && pedType == PEDTYPE_PROSTITUTE) {
			ped->GiveDelayedWeapon(WEAPONTYPE_COLT45, 25001);
			ped->SetCurrentWeapon((int32)CWeaponInfo::GetWeaponInfo(WEAPONTYPE_COLT45)->m_nWeaponSlot);
		}
		return ped;
	}
	default: Error("Unknown ped type, AddPed, Population.cpp (%d)\n", pedType); return nil;
	}
}

CPed *
CPopulation::AddDeadPedInFrontOfCar(const CVector &pos, CVehicle *culprit)
{
	if (TheCamera.IsSphereVisible(pos, 2.0f) && IsTooCloseToCreatePed(pos, FindPlayerPed()->GetPosition()))
		return nil;
	bool found;
	float z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, &found) + 1.0f;
	if (!found)
		return nil;
	z = Max(pos.z, z);

	// Any of the ordinary ped models that is loaded
	bool loaded = false;
	bool startedAgain = true; // so the search never starts again at the first model
	int32 model = CGeneral::GetRandomNumberInRange(0, 58) + 7;
	while (!loaded) {
		model++;
		if (model == MI_CAMP_MAN) {
			if (startedAgain == true)
				return nil;
			model = MI_MALE01;
			startedAgain = true;
		}
		if (CModelInfo::GetModelInfo(model) && CModelInfo::GetModelInfo(model)->GetRslObject())
			loaded = true;
	}
	CPed *ped = AddPed(PEDTYPE_CIVMALE, model, CVector(pos.x, pos.y, z), 0, true);
	ped->SetDie(ANIM_STD_KO_FRONT, 4.0f, 0.0f);
	ped->m_nPedMoney = 0;
	ped->bDeadPedInFrontOfCar = true;
	ped->m_vehicleInAccident = culprit;
	culprit->RegisterReference((CEntity **)&ped->m_vehicleInAccident);
	CEntity *entities[3] = { nil, nil, nil };
	if (!CPedPlacement::IsPositionClearForPed(pos, 2.0f, 3, entities)) {
		for (int32 i = 0; i < 3; i++)
			if (entities[i] && entities[i] != culprit && entities[i] != ped) {
				RemovePed(ped);
				return nil;
			}
	}
	CColPoint colPoints[MAX_COLLISION_POINTS];
	if (CCollision::ProcessColModels(culprit->GetMatrix(), *culprit->GetColModel(), ped->GetMatrix(),
			*ped->GetColModel(), colPoints, nil, nil)) {
		RemovePed(ped);
		return nil;
	}
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)ped->m_rslObject, 0);
	return ped;
}

void
CPopulation::RemovePed(CPed *ped)
{
	CWorld::Remove(ped);
	delete ped;
}

int32
CPopulation::ChoosePolicePedOccupation()
{
	CGeneral::GetRandomNumber();
	return COP_STREET;
}

int32
CPopulation::ChooseCivilianOccupation(int32 group)
{
	if (CWeather::Rain > 0.1f || CWeather::Snow > 0.1f) {
		int32 model;
		int32 i = 0;
		while (i < 8) {
			i++;
			gLastSelectedCivilianIndex = CGeneral::GetRandomNumberInRange(0, NUMMODELSPERPEDGROUP);
			model = GetModelOfPedGroup(group, gLastSelectedCivilianIndex);
			if (!IsSunbather(model))
				break;
		}
		return model;
	}
	gLastSelectedCivilianIndex = CGeneral::GetRandomNumberInRange(0, NUMMODELSPERPEDGROUP);
	return GetModelOfPedGroup(group, gLastSelectedCivilianIndex);
}

int32
CPopulation::ChooseNextCivilianOccupation(int32 group)
{
	if (CWeather::Rain > 0.1f || CWeather::Snow > 0.1f) {
		int32 model;
		int32 i = 0;
		do {
			if (++gLastSelectedCivilianIndex >= NUMMODELSPERPEDGROUP)
				gLastSelectedCivilianIndex = 0;
			i++;
			model = GetModelOfPedGroup(group, gLastSelectedCivilianIndex);
		} while (IsSunbather(model) && i < NUMMODELSPERPEDGROUP);
		return model;
	}
	if (++gLastSelectedCivilianIndex >= NUMMODELSPERPEDGROUP)
		gLastSelectedCivilianIndex = 0;
	return GetModelOfPedGroup(group, gLastSelectedCivilianIndex);
}

void
CPopulation::ChooseCivilianCoupleOccupations(int32 group, int32 &man, int32 &woman)
{
	man = -1;
	woman = -1;
	for (int32 i = 0; man <= -1 && i < 8; i++) {
		int32 model = GetModelOfPedGroup(group, CGeneral::GetRandomNumberInRange(0, NUMMODELSPERPEDGROUP));
		if (man == -1 && IsMale(model) && GetPedTypeOfModel(model) == PEDTYPE_CIVMALE)
			man = model;
	}
	if (man == -1)
		return;
	for (int32 i = 0; i < NUMMODELSPERPEDGROUP; i++) {
		int32 model = GetModelOfPedGroup(group, i);
		if (IsFemale(model) && GetPedTypeOfModel(model) == PEDTYPE_CIVFEMALE) {
			CPedModelInfo *manInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(man);
			CPedModelInfo *womanInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(model);
			// Both skate or none of them
			if (manInfo && womanInfo) {
				int32 manStat = manInfo->m_pedStatType;
				int32 womanStat = womanInfo->m_pedStatType;
				if (manStat != PEDSTAT_SKATER && womanStat != PEDSTAT_SKATER) {
					woman = model;
					break;
				}
				if (manStat == PEDSTAT_SKATER && womanStat == PEDSTAT_SKATER) {
					woman = model;
					break;
				}
			}
		}
	}
}

bool
CPopulation::IsMale(int32 model)
{
	if (model >= MI_TAXI_D && model <= MI_MALE03 || model == MI_P_MAN1 || model == MI_P_MAN2 || model == MI_CT_MAN1 ||
		model == MI_CT_MAN2 || model == MI_LI_MAN1 || model == MI_LI_MAN2 || model == MI_DOCKER1 ||
		model == MI_DOCKER2 || model == MI_SCUM_MAN || model == MI_WORKER1 || model == MI_WORKER2 ||
		model == MI_B_MAN1 || model == MI_B_MAN2 || model == MI_B_MAN3 || model == MI_MOD_MAN || model == MI_ST_MAN ||
		model == MI_FAN_MAN1 || model == MI_FAN_MAN2 || model == MI_HOS_MAN || model == MI_CONST1 ||
		model == MI_CONST2 || model == MI_STUD_MAN || model == MI_CAS_MAN)
		return true;
	return false;
}

bool
CPopulation::IsFemale(int32 model)
{
	if (model >= MI_FEMALE01 && model <= MI_PROSTITUTE2 || model == MI_P_WOM1 || model == MI_P_WOM2 ||
		model == MI_CT_WOM1 || model == MI_CT_WOM2 || model == MI_LI_WOM1 || model == MI_LI_WOM2 ||
		model == MI_SCUM_WOM || model == MI_B_WOM1 || model == MI_B_WOM2 || model == MI_B_WOM3 || model == MI_MOD_WOM ||
		model == MI_ST_WOM || model == MI_FAN_WOM || model == MI_HOS_WOM || model == MI_SHOPPER1 ||
		model == MI_SHOPPER2 || model == MI_SHOPPER3 || model == MI_STUD_WOM || model == MI_CAS_WOM)
		return true;
	return false;
}

bool
CPopulation::IsSecurityGuard(ePedType)
{
	return false;
}

bool
CPopulation::IsSkateable(const CVector &pos)
{
	CColPoint foundCol;
	CEntity *foundEnt = nil;
	CWorld::ProcessVerticalLine(pos + CVector(0.0f, 0.0f, 2.0f), pos.z - 2.0f, foundCol, foundEnt, true, false, false,
		false, false, false, nil);
	if (!foundEnt || !IsSkateable(foundCol.GetSurfaceB()))
		return false;
	return true;
}

bool
CPopulation::IsSkateable(uint8 surface)
{
	if (surface == 1)
		return true;
	if (surface == 5) // SURFACE_TARMAC, SURFACE_PAVEMENT
		return true;
	return false;
}

int32
CPopulation::ChooseGangOccupation(int32 gang)
{
	return CGangs::ChooseGangPedModel(gang);
}

CPed *
CPopulation::AddPedInCar(CVehicle *car, bool isDriver)
{
	int32 miamiViceIndex = 0;
	bool modelIsLoaded = true, isGangMember = false;
	int32 pedType;
	int32 model; // eCopType, model index or nothing, depends on the ped type
	CVector pos;
	CZoneInfo zoneInfo;
	CVector playerCoors = FindPlayerCoors();
	pos = car->GetPosition();
	gpTheZones->GetZoneInfoForTimeOfDay(&playerCoors, &zoneInfo);

	switch ((uint32)car->GetModelIndex()) {
	case MI_POLICE:
	case MI_PREDATOR:
		pedType = PEDTYPE_COP;
		model = COP_STREET;
		break;
	case MI_ENFORCER:
		pedType = PEDTYPE_COP;
		model = COP_SWAT;
		break;
	case MI_FBICAR:
		pedType = PEDTYPE_COP;
		model = COP_FBI;
		break;
	case MI_RHINO:
	case MI_BARRACKS:
		pedType = PEDTYPE_COP;
		model = COP_ARMY;
		break;
	case MI_AMBULAN:
		pedType = PEDTYPE_EMERGENCY;
		model = 0;
		break;
	case MI_FIRETRUCK:
		pedType = PEDTYPE_FIREMAN;
		model = 0;
		break;
	case (uint32)MI_VICECHEE:
		if (car->bIsLawEnforcer == true) {
			pedType = PEDTYPE_COP;
			model = COP_MIAMIVICE;
			if (isDriver)
				miamiViceIndex = 2 * CCarCtrl::MiamiViceCycle;
			else
				miamiViceIndex = 2 * CCarCtrl::MiamiViceCycle + 1;
			break;
		}
		goto choose;
	case MI_TAXI:
	case MI_CABBIE:
	case MI_BORGNINE:
	case (uint32)MI_KAUFMAN:
		if (isDriver) {
			model = MI_TAXI_D;
			pedType = PEDTYPE_CIVMALE;
			break;
		}
		// fall through
	default:
	choose:
		modelIsLoaded = false;
		int32 gang;
		int32 defaultModel = MI_MALE01;
		for (gang = 0; gang < NUM_GANGS; gang++)
			if (car->GetModelIndex() == CGangs::GetGangVehicleModel(gang)) {
				model = ChooseGangOccupation(gang);
				pedType = gang + PEDTYPE_GANG1;
				isGangMember = true;
				break;
			}
		if (gang == NUM_GANGS) {
			CVehicleModelInfo *carModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(car->GetModelIndex());
			model = ChooseCivilianOccupation(zoneInfo.pedGroup);
			int32 i;
			for (i = 15; i != -1; i--) {
				if (IsPedModelLoaded(model)) {
					bool notForWomen = (car->GetModelIndex() == MI_ANGEL || car->GetModelIndex() == MI_AVENGER ||
										   car->GetModelIndex() == MI_FREEWAY) &&
						GetPedTypeOfModel(model) == PEDTYPE_CIVFEMALE;
					if (!notForWomen && !car->IsPassenger(model) && !car->IsDriver(model) &&
						((CPedModelInfo *)CModelInfo::GetModelInfo(model))->m_carsCanDrive &
							(1 << carModel->m_vehicleClass))
						break;
				}
				model = ChooseNextCivilianOccupation(zoneInfo.pedGroup);
			}
			if (i == -1)
				model = defaultModel;
			pedType = GetPedTypeOfModel(model);
		}
		break;
	}
	if (!modelIsLoaded && !IsPedModelLoaded(model)) {
		model = MI_MALE01;
		pedType = GetPedTypeOfModel(model);
	}

	CPed *ped = AddPed((ePedType)pedType, model, pos, miamiViceIndex, true);
	ped->bUsesCollision = false;
	if (ped->GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED)
		ped->RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType)->m_nModelId);
	ped->AddInCarAnims(car, isDriver);
	if (isGangMember)
		ped->bGonnaKillTheCarJacker = true;
	return ped;
}

bool
CPopulation::unk_2EF9E8()
{
	return true;
}

void
CPopulation::UpdatePedCount(ePedType pedType, uint8 decrease)
{
	if (!decrease) {
		switch (pedType) {
		case PEDTYPE_PLAYER1:
		case PEDTYPE_PLAYER2:
		case PEDTYPE_PLAYER3:
		case PEDTYPE_PLAYER4:
		case PEDTYPE_UNUSED1:
		case PEDTYPE_SPECIAL: return;
		case PEDTYPE_COP: ms_nNumCop++; break;
		case PEDTYPE_EMERGENCY:
		case PEDTYPE_FIREMAN: ms_nNumEmergency++; break;
		case PEDTYPE_GANG1: ms_nNumGang1++; break;
		case PEDTYPE_GANG2: ms_nNumGang2++; break;
		case PEDTYPE_GANG3: ms_nNumGang3++; break;
		case PEDTYPE_GANG4: ms_nNumGang4++; break;
		case PEDTYPE_GANG5: ms_nNumGang5++; break;
		case PEDTYPE_GANG6: ms_nNumGang6++; break;
		case PEDTYPE_GANG7: ms_nNumGang7++; break;
		case PEDTYPE_GANG8: ms_nNumGang8++; break;
		case PEDTYPE_GANG9: ms_nNumGang9++; break;
		case PEDTYPE_CIVMALE:
		case PEDTYPE_CRIMINAL: ms_nNumCivMale++; break;
		case PEDTYPE_CIVFEMALE:
		case PEDTYPE_PROSTITUTE: ms_nNumCivFemale++; break;
		case PEDTYPE_UNUSED2: ms_nNumDummy++; break;
		default: Error("Unknown ped type, UpdatePedCount, Population.cpp"); break;
		}
	} else {
		switch (pedType) {
		case PEDTYPE_PLAYER1:
		case PEDTYPE_PLAYER2:
		case PEDTYPE_PLAYER3:
		case PEDTYPE_PLAYER4:
		case PEDTYPE_UNUSED1:
		case PEDTYPE_SPECIAL: return;
		case PEDTYPE_COP: ms_nNumCop--; break;
		case PEDTYPE_EMERGENCY:
		case PEDTYPE_FIREMAN: ms_nNumEmergency--; break;
		case PEDTYPE_GANG1: ms_nNumGang1--; break;
		case PEDTYPE_GANG2: ms_nNumGang2--; break;
		case PEDTYPE_GANG3: ms_nNumGang3--; break;
		case PEDTYPE_GANG4: ms_nNumGang4--; break;
		case PEDTYPE_GANG5: ms_nNumGang5--; break;
		case PEDTYPE_GANG6: ms_nNumGang6--; break;
		case PEDTYPE_GANG7: ms_nNumGang7--; break;
		case PEDTYPE_GANG8: ms_nNumGang8--; break;
		case PEDTYPE_GANG9: ms_nNumGang9--; break;
		case PEDTYPE_CIVMALE:
		case PEDTYPE_CRIMINAL: ms_nNumCivMale--; break;
		case PEDTYPE_CIVFEMALE:
		case PEDTYPE_PROSTITUTE: ms_nNumCivFemale--; break;
		case PEDTYPE_UNUSED2: ms_nNumDummy--; break;
		default: Error("Unknown ped type, UpdatePedCount, Population.cpp"); break;
		}
	}
}

void
CPopulation::MoveCarsAndPedsOutOfAbandonedZones()
{
}

float
CPopulation::PedCreationDistMultiplier()
{
	float mult;
	if (FindPlayerVehicle() == nil)
		mult = 1.0f;
	else {
		float speed = sqrtf(FindPlayerVehicle()->GetMoveSpeed().x * FindPlayerVehicle()->GetMoveSpeed().x +
			FindPlayerVehicle()->GetMoveSpeed().y * FindPlayerVehicle()->GetMoveSpeed().y);
		mult = MinF(MaxF(speed - 0.1f + 1.0f, 1.0f), 1.5f);
	}
	return mult;
}

bool
CPopulation::IsSunbather(int32)
{
	return false;
}

bool
CPopulation::CanSolicitPlayerOnFoot(int32 model)
{
	if (model >= MI_FEMALE01 && model <= MI_FEMALE03 || model == MI_B_WOM3)
		return true;
	return false;
}

bool
CPopulation::CanSolicitPlayerInCar(int32 model)
{
	return model >= MI_PROSTITUTE && model <= MI_PROSTITUTE2;
}

bool
CPopulation::CanJeerAtStripper(int32)
{
	return false;
}

int32
CPopulation::ComputeRandomisedGangSize()
{
	return CGeneral::GetRandomNumberInRange(2, 4);
}

void
CPopulation::PlaceGangMembers(ePedType pedType, int32 pedAmount, const CVector &coors)
{
	if (base::RandomReal() < 0.333f)
		PlaceGangMembersInFormation(pedType, pedAmount, coors);
	else
		PlaceGangMembersInCircle(pedType, pedAmount, coors);
}

void
CPopulation::PlaceGangMembersInFormation(ePedType pedType, int32 pedAmount, const CVector &coors)
{
	if (TheCamera.IsSphereVisible(coors, 3.0f) &&
		(coors - FindPlayerPed()->GetPosition()).Magnitude2D() < GetMinCreationDist())
		return;
	if (!CPedPlacement::IsPositionClearForPed(coors, 3.0f, -1, nil))
		return;
	bool found;
	float z = CWorld::FindGroundZFor3DCoord(coors.x, coors.y, coors.z + 1.0f, &found) + 1.0f;
	if (!found)
		return;
	z = Max(coors.z, z);
	int32 model = ChooseGangOccupation(pedType - PEDTYPE_GANG1);
	if (!IsPedModelLoaded(model))
		return;
	CPed *leader = AddPed(pedType, model, CVector(coors.x, coors.y, z), 0, true);
	if (leader == nil)
		return;
	leader->SetObjective(OBJECTIVE_NONE);
	leader->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
	leader->bIsLeader = true;
	if (CGangs::GetWillAttackPlayerWithCops(pedType))
		leader->bCanAttackPlayerWithCops = true;

	CPed *peds[4];
	int32 i;
	int32 numPeds = 1;
	peds[0] = leader;
	for (i = 1; i < pedAmount; i++) {
		int32 pedModel = ChooseGangOccupation(pedType - PEDTYPE_GANG1);
		if (IsPedModelLoaded(pedModel)) {
			CPed *ped = AddPed(pedType, pedModel, CVector(coors.x, coors.y, z), 0, true);
			if (ped) {
				ped->SetObjective(OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, leader);
				ped->SetFormation((eFormation)i);
				CVector pos = ped->GetFormationPosition();
				bool foundGround;
				float pedZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, &foundGround) + 1.0f;
				pedZ = Max(pos.z, pedZ);
				if (!foundGround || Abs(pedZ - leader->GetPosition().z) > 1.0f ||
					!CWorld::GetIsLineOfSightClear(CVector(pos.x, pos.y, pedZ), leader->GetPosition(), true, false,
						false, false, false, false, false, false))
					RemovePed(ped);
				else {
					MovePed(ped, pos.x, pos.y, pedZ);
					peds[numPeds++] = ped;
					if (CGangs::GetWillAttackPlayerWithCops(pedType))
						ped->bCanAttackPlayerWithCops = true;
					CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)ped->m_rslObject, 0);
				}
			}
		}
	}
	if (numPeds < 2) {
		for (i = 0; i < numPeds; i++)
			RemovePed(peds[i]);
	} else {
		for (i = 1; i < numPeds; i++)
			peds[i]->SetLeader(peds[0]);
	}
}

// Not the function of CGeneral: the difference of the limits is computed at run time
inline float
GetRandomNumberInRange(const float &low, const float &high)
{
	return low + (high - low) * base::RandomReal();
}

void
CPopulation::PlaceGangMembersInCircle(ePedType pedType, int32 pedAmount, const CVector &coors)
{
	if (pedAmount < 2)
		return;
	float angle = TWOPI / pedAmount;
	float radius = sqrtf(0.5f / (1.0f - cosf(angle))); // neighbours stand one metre apart
	if (TheCamera.IsSphereVisible(coors, radius) &&
		(coors - FindPlayerPed()->GetPosition()).Magnitude2D() < GetMinCreationDist())
		return;
	if (!CPedPlacement::IsPositionClearForPed(coors, radius, -1, nil))
		return;

	CPed *peds[4];
	int32 i;
	CVector firstPos;
	int32 numPeds = 0;
	for (i = 0; i < pedAmount; i++) {
		float angleOffset = angle * GetRandomNumberInRange(-0.2f, 0.2f);
		float radiusOffset = radius * GetRandomNumberInRange(-0.2f, 0.2f);
		float pedAngle = angle * i + angleOffset;
		float pedRadius = radius + radiusOffset;
		float dx = pedRadius * cosf(pedAngle);
		float dy = pedRadius * sinf(pedAngle);
		bool found;
		float z = CWorld::FindGroundZFor3DCoord(coors.x + dx, coors.y + dy, coors.z + 1.0f, &found) + 1.0f;
		if (!found)
			continue;
		CVector pos(coors.x + dx, coors.y + dy, Max(coors.z, z));
		if (i == 0)
			firstPos = pos;
		int32 model = ChooseGangOccupation(pedType - PEDTYPE_GANG1);
		if (!IsPedModelLoaded(model))
			continue;

		CEntity *obstacles[4];
		int32 k;
		for (k = 0; k < 4; k++)
			obstacles[k] = nil;
		CPedPlacement::IsPositionClearForPed(pos, CModelInfo::GetColModel(model)->boundingSphere.radius, 4, obstacles);
		bool blocked = false;
		for (int32 j = 0; j < 4; j++)
			if (obstacles[j]) {
				CEntity *obstacle = obstacles[j];
				bool isOneOfUs = false;
				for (k = 0; k < numPeds; k++)
					if (obstacle == peds[k]) {
						isOneOfUs = true;
						break;
					}
				if (!isOneOfUs) {
					blocked = true;
					break;
				}
			}
		bool canSeeFirst;
		if (i == 0)
			canSeeFirst = true;
		else
			canSeeFirst =
				CWorld::GetIsLineOfSightClear(pos, firstPos, true, false, false, false, false, false, false, false);
		bool sameHeight;
		if (i == 0)
			sameHeight = true;
		else
			sameHeight = Abs(pos.z - firstPos.z) < 1.0f;
		if (!blocked && canSeeFirst && sameHeight) {
			CPed *ped = AddPed(pedType, model, pos, 0, true);
			if (ped) {
				peds[numPeds++] = ped;
				ped->m_fRotationDest = ped->m_fRotationCur =
					CGeneral::GetRadianAngleBetweenPoints(coors.x, coors.y, pos.x, pos.y);
				if (CGangs::GetWillAttackPlayerWithCops(pedType))
					ped->bCanAttackPlayerWithCops = true;
				CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)ped->m_rslObject, 0);
			} else
				RemovePed(ped);
		}
	}

	bool alone = numPeds < 2;
	if (alone) {
		for (i = 0; i < numPeds; i++)
			RemovePed(peds[i]);
		return;
	} else {
		// They talk in pairs; with an odd number one of them faces the first
		int32 next;
		for (i = 0; i < numPeds / 2; i = next) {
			next = i + 1;
			peds[i]->SetChat(peds[numPeds - next], 100000);
			peds[numPeds - next]->SetChat(peds[i], 100000);
		}
		if (numPeds & 1) {
			CPed *ped = peds[(numPeds - 1) / 2];
			ped->SetHeading(CGeneral::GetRadianAngleBetweenPoints(
				ped->GetPosition().x, ped->GetPosition().y, peds[0]->GetPosition().x, peds[0]->GetPosition().y));
			ped->SetPedState(PED_UNKNOWN);
		}
	}
	if (!alone) {
		peds[0]->bIsLeader = true;
		for (i = 1; i < numPeds; i++)
			peds[i]->SetLeader(peds[0]);
	}
}

void
CPopulation::PlaceCouple(ePedType manType, int32 man, ePedType womanType, int32 woman, CVector coors)
{
	if (manType != PEDTYPE_CIVMALE || womanType != PEDTYPE_CIVFEMALE)
		return;
	if (TheCamera.IsSphereVisible(coors, 1.5f) && IsTooCloseToCreatePed(coors, FindPlayerPed()->GetPosition()))
		return;
	if (!CPedPlacement::IsPositionClearForPed(coors, CModelInfo::GetColModel(man)->boundingSphere.radius, -1, nil))
		return;
	bool found;
	float z = coors.z;
	float groundZ = CWorld::FindGroundZFor3DCoord(coors.x, coors.y, z + 1.0f, &found) + 1.0f;
	if (!found)
		return;
	z = Max(z, groundZ);
	if (!IsPedModelLoaded(man))
		return;
	CPed *manPed = AddPed(manType, man, CVector(coors.x, coors.y, z), 0, true);
	if (manPed == nil)
		return;
	manPed->SetObjective(OBJECTIVE_NONE);
	manPed->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
	manPed->bIsLeader = true;
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)manPed->m_rslObject, 0);
	if (!IsPedModelLoaded(woman))
		return;
	CPed *womanPed = AddPed(womanType, woman, CVector(coors.x, coors.y, z), 0, true);
	if (womanPed == nil)
		return;
	womanPed->SetObjective(OBJECTIVE_FOLLOW_CHAR_IN_FORMATION, manPed);
	womanPed->SetFormation(FORMATION_RIGHT);
	CVector pos = womanPed->GetFormationPosition();
	bool foundGround;
	float womanZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, &foundGround) + 1.0f;
	if (!foundGround) {
		RemovePed(manPed);
		RemovePed(womanPed);
		return;
	}
	womanZ = Max(pos.z, womanZ);
	MovePed(womanPed, pos.x, pos.y, womanZ);
	CEntity *obstacles[3] = { nil, nil, nil };
	CPedPlacement::IsPositionClearForPed(pos, CModelInfo::GetColModel(woman)->boundingSphere.radius, 3, obstacles);
	for (int32 i = 0; i < 3; i++)
		if (obstacles[i] && obstacles[i] != manPed && obstacles[i] != womanPed) {
			RemovePed(manPed);
			RemovePed(womanPed);
			return;
		}
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)womanPed->m_rslObject, 0);
}

int32 CPopulation::NumMiamiViceCops; // 0x3D7CF0
