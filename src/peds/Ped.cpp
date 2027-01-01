// Ped.cpp. Follows Vice City, adapted to the LCS code
#include "illegalcopy.h"
#include "tostring.h"
#include "ped.h"
#include "animation.h"
#include "modelinfo.h"
#include "world.h"
#include "vehicle.h"
#include "object.h"
#include "general.h"
#include "timer.h"
#include "pools.h"
#include "streaming.h"
#include "camera.h"
#include "dmaudio.h"
#include "surface.h"
#include "weather.h"
#include "stats.h"
#include "pad.h"
#include "pathfind.h"
#include "population.h"
#include "fire.h"
#include "pickups.h"
#include "phones.h"
#include "accident.h"
#include "explosion.h"
#include "particle.h"
#include "script.h"
#include "carctrl.h"
#include "radar.h"
#include "waterlevel.h"
#include "pointlights.h"
#include "shotinfo.h"
#include "bulletinfo.h"
#include "projectileinfo.h"
#include "darkel.h"
#include "pedplacement.h"
#include "particleobject.h"
#include "glass.h"
#include "carai.h"
#include "collision.h"
#include "coronas.h"
#include "shadows.h"
#include "timecycle.h"
#include "effect2d.h"
#include "pedattractor.h"
#include "pedmisc.h"
#include "render.h"
#include "trafficlights.h"
#include "clock.h"
#include "zones.h"
#include "garages.h"
#ifdef LCS_LIBRW
#include "../extras/mouselook.h"
#endif

void AnimBlockRemoved(int32 animBlock); // 0x18A0F8, empty

// variables of this file (read through $gp)
bool CPed::bNastyLimbsCheat = false; // 0x3D4E88
bool CPed::bFannyMagnetCheat = false; // 0x3D4E8C
int32 CPed::nCloseBlockedLosWaitTime = 1500; // 0x3D4E94
int32 CPed::nFarBlockedLosWaitTime = 3000; // 0x3D4E98
CVector2D CPed::ms_vec2DFleePosition; // 0x3D9860
//! GUESS: nobody reads it any more, only its value is certain
CVector gUnk426F50 = CVector(0.0f, 0.0f, -0.5f);
CColPoint aTempPedColPts[32]; // 0x426F60
CVector vecTestTemp = CVector(-1.0f, -1.0f, -1.0f);
extern CColPoint aTempPedColPts[32];
extern float gfTommyFatness;
static void particleProduceFootSplash(CPed *ped, const CVector &pos, float size, int times);
static void particleProduceFootDust(CPed *ped, const CVector &pos, float size, int times);

CPed::CPed(uint32 pedType)
	: m_vecAnimMoveDelta(0.0f, 0.0f), m_pedIK(this), unk_43C(0), m_fHealth(100.0f), m_fArmour(0.0f), m_nPedType(pedType)
{
	m_speech.Init();
	unk_7BC = 0;
	m_fMaxHealth = 100.0f;
	m_type = ENTITY_TYPE_PED;
	SetPedPhysics(true);
	SetUseCollisionRecords(true);
	m_objective = OBJECTIVE_NONE;
	m_prevObjective = OBJECTIVE_NONE;
	CharCreatedBy = RANDOM_CHAR;
	m_leader = NULL;
	m_pedInObjective = NULL;
	m_attractorHeading = 0.0f;
	m_carInObjective = NULL;
	bInVehicle = false;
	m_pMyVehicle = NULL;
	m_pVehicleAnim = NULL;
	m_vecOffsetSeek = CVector(0.0f, 0.0f, 0.0f);
	m_attractor = NULL;
	m_positionInQueue = -1;
	m_pedFormation = FORMATION_UNDEFINED;
	m_collidingThingTimer = 0;
	m_nPedStateTimer = 0;
	m_action = CVector2D(0.0f, 0.0f);
	m_phoneTalkTimer = 0;
	m_stateUnused = 0;
	m_leaveCarTimer = 0;
	m_getUpTimer = 0;
	m_attackTimer = 0;
	m_timerUnused = 0;
	m_lookTimer = 0;
	m_chatTimer = 0;
	m_shootTimer = 0;
	m_carJackTimer = 0;
	m_objectiveTimer = 0;
	m_duckTimer = 0;
	m_duckAndCoverTimer = 0;
	m_bloodyFootprintCountOrDeathTime = 0;
	m_moved = CVector2D(0.0f, 0.0f);
	m_fRotationCur = 0.0f;
	m_headingRate = 15.0f;
	m_fRotationDest = 0.0f;
	m_vehDoor = CAR_DOOR_LF;
	m_walkAroundType = 0;
	m_pCurrentPhysSurface = NULL;
	m_vecOffsetFromPhysSurface = CVector(0.0f, 0.0f, 0.0f);
	m_pSeekTarget = NULL;
	m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
	m_wepSkills = 0;
	m_distanceToCountSeekDone = 1.0f;
	m_acceptableHeadingOffset = 0.1f;
	m_followPathDestPos = CVector(0.f, 0.f, 0.f);
	m_followPathAbortDist = 0.0f;
	m_followPathMoveState = PEDMOVE_NONE;
	bRunningToPhone = false;
	m_phoneId = -1;
	m_lastAccident = 0;
	m_fleeFrom = NULL;
	m_fleeFromPos = CVector2D(0.0f, 0.0f);
	m_fleeTimer = 0;
	m_threatEx = NULL;
	m_vecSpotToGuard = CVector(0.0f, 0.0f, 0.0f);
	m_radiusToGuard = 0.0f;
	m_nWaitState = WAITSTATE_FALSE;
	m_nWaitTimer = 0;
	m_pCollidingEntity = NULL;
	m_nPedState = PED_IDLE;
	m_nLastPedState = PED_NONE;
	m_nMoveState = PEDMOVE_STILL;
	m_nStoredMoveState = PEDMOVE_NONE;
	m_pFire = NULL;
	m_pPointGunAt = NULL;
	m_pLookTarget = NULL;
	m_fLookDirection = 0.0f;
	m_pCurSurface = NULL;
	m_wanderRangeBounds = NULL;
	unk_298 = -1;
	for (int16 i = 0; i < 8; i++) {
		m_pathNodesToGo[i] = NULL;
	}
	m_nNumPathNodes = 0;
	m_nCurPathNodeId = 0;
	m_nPathDir = 0;
	m_pLastPathNode = NULL;
	m_pNextPathNode = NULL;
	m_followPathWalkAroundEnt = NULL;
	m_followPathTargetEnt = NULL;
	m_pathNodeTimer = 0;
	m_pCurPathNode = NULL;
	m_threatFlags = 0;
	m_threatCheckTimer = 0;
	m_threatCheckInterval = CGeneral::GetRandomNumberInRange(250, 1000);
	m_routeLastPoint = -1;
	m_routeStartPoint = 0;
	m_routePointsPassed = 0;
	m_routeType = 0;
	m_fMass = 70.0f;
	m_fTurnMass = 100.0f;
	m_fAirResistance = 0.4f / m_fMass;
	m_fElasticity = 0.05f;
	m_shotTime = 0;
	m_ceaseAttackTimer = 0;
	m_bodyPartBleeding = -1;
	bIsStanding = false;
	bWasStanding = false;
	bIsAttacking = false;
	bIsPointingGunAt = false;
	bIsLooking = false;
	bKeepTryingToLook = false;
	bIsRestoringLook = false;
	bIsAimingGun = false;
	bIsRestoringGun = false;
	bCanPointGunAtTarget = false;
	bIsTalking = false;
	bIsInTheAir = false;
	bIsLanding = false;
	bIsRunning = false;
	bHitSomethingLastFrame = false;
	bVehEnterDoorIsBlocked = false;
	bCanPedEnterSeekedCar = false;
	bRespondsToThreats = true;
	bRenderPedInCar = true;
	bChangedSeat = false;
	bUpdateAnimHeading = false;
	bBodyPartJustCameOff = false;
	bIsShooting = false;
	bFindNewNodeAfterStateRestore = false;
	bGonnaInvestigateEvent = false;
	bPedIsBleeding = false;
	bStopAndShoot = false;
	bIsPedDieAnimPlaying = false;
	bUsePedNodeSeek = false;
	bObjectiveCompleted = false;
	bScriptObjectiveCompleted = false;
	bKindaStayInSamePlace = false;
	bBeingChasedByPolice = false;
	bNotAllowedToDuck = false;
	bCrouchWhenShooting = false;
	bIsDucking = false;
	bGetUpAnimStarted = false;
	bDoBloodyFootprints = false;
	bFleeAfterExitingCar = false;
	bWanderPathAfterExitingCar = false;
	bIsLeader = false;
	bDontDragMeOutCar = false;
	bWillBeQuickJacked = false;
	bCancelEnteringCar = false;
	bObstacleShowedUpDuringKillObjective = false;
	bDuckAndCover = false;
	bStillOnValidPoly = false;
	bAllowMedicsToReviveMe = true;
	bResetWalkAnims = false;
	bStartWanderPathOnFoot = false;
	bOnBoat = false;
	bBusJacked = false;
	bGonnaKillTheCarJacker = false;
	bFadeOut = false;
	bKnockedUpIntoAir = false;
	bHitSteepSlope = false;
	bCullExtraFarAway = false;
	bClearObjective = false;
	bTryingToReachDryLand = false;
	bCollidedWithMyVehicle = false;
	bRichFromMugging = false;
	bChrisCriminal = false;
	bShakeFist = false;
	bNoCriticalHits = false;
	bVehExitWillBeInstant = false;
	bFallenDown = false;
	bDontAcceptIKLookAts = false;
	bReachedAttractorHeadingTarget = false;
	bTurnedAroundOnAttractor = false;
	bHasAlreadyUsedAttractor = false;
	bHasAlreadyStoleACar = false;
	bCarPassenger = false;
	bFleeWhenStanding = false;
	bGotUpOfMyOwnAccord = false;
	bMiamiViceCop = false;
	bMoneyHasBeenGivenByScript = false;
	bHasBeenPhotographed = false;
	bIsDrowning = false;
	bDrownsInWater = true;
	bWaitForLeaderToComeCloser = false;
	bHeldHostageInCar = false;
	bUnk198_52 = false;
	bIsPlayerFriend = true;
	bHeadStuckInCollision = false;
	bDeadPedInFrontOfCar = false;
	bUnk1A4_1 = true;
	m_gangFlags = ~0;
	bStayInCarOnJack = false;
	bDontFight = false;
	bDoomAim = true;
	bCanBeShotInVehicle = true;
	bPushedAlongByCar = false;
	bRemoveMeWhenIGotIntoCar = false;
	bIgnoreThreatsBehindObjects = false;
	bNeverEverTargetThisPed = false;
	bCrouchWhenScared = false;
	bKnockedOffBike = false;
	b158_8 = false;
	bCollectBusFare = false;
	bBoughtIceCream = false;
	bDonePositionOutOfCollision = false;
	bCanAttackPlayerWithCops = false;
	bNotAllowedToSitInFront = false;
	bOnlyAllowedToSitInFront = false;
	bUnk1A0_11 = false;
	bUnk1A0_12 = false;
	bDoesntDropWeaponsOnDeath = false;
	bAttacksPlayerWithCops = false;
	bOverrideMoveAnim = false;
	bCanBeTargettedByLeader = false;
	unk_1A6 = 100;
	int8 cameraChance = CGeneral::GetRandomNumber() & 3;
	if (cameraChance)
		bHasACamera = false;
	else
		bHasACamera = true;
	if (CGeneral::GetRandomNumberInRange(0.0f, 1.0f) > 0.95f)
		bCanGiveUpSunbathing = true;
	else
		bCanGiveUpSunbathing = false;
	m_audioEntityId = DMAudio.CreateEntity(AUDIOTYPE_PHYSICAL, this);
	DMAudio.SetEntityStatus(m_audioEntityId, TRUE);
	m_fearFlags = CPedType::GetThreats(GetPedType());
	m_threatEntity = NULL;
	m_eventOrThreat = CVector2D(0.0f, 0.0f);
	m_pEventEntity = NULL;
	m_fAngleToEvent = 0.0f;
	m_eventType = 0;
	m_numNearPeds = 0;
	for (int16 i = 0; i < 10; i++) {
		m_nearPeds[i] = NULL;
	}
	unk_756 = 0;
	m_currentWeapon = WEAPONTYPE_UNARMED;
	m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
	m_delayedWeapon = WEAPONTYPE_UNIDENTIFIED;
	for (int i = 0; i < TOTAL_WEAPON_SLOTS; i++) {
		m_weapons[i].m_eWeaponType = WEAPONTYPE_UNARMED;
		m_weapons[i].m_eWeaponState = WEAPONSTATE_READY;
		m_weapons[i].m_nAmmoInClip = 0;
		m_weapons[i].m_nAmmoTotal = 0;
		m_weapons[i].m_nTimer = 0;
	}
	m_curFightMove = m_lastFightMove = FIGHTMOVE_NULL;
	GiveWeapon(WEAPONTYPE_UNARMED, 0, true);
	m_wepAccuracy = 75;
	m_lastWepDam = -1;
	m_lastDamEntity = NULL;
	m_attachedTo = NULL;
	m_attachWepAmmo = 0;
	unk_790 = 0;
	m_collPoly.valid = false;
	m_fCollisionSpeed = 0.0f;
	m_wepModelID = -1;
	unk_78C = WEAPONTYPE_UNIDENTIFIED;
	uint16 random = CGeneral::GetRandomNumber();
	m_nPedMoney = random % 25;
	if (m_nPedMoney == 23)
		m_nPedMoney = 400;
	m_bleedCounter = 0;
	m_nExtendedRangeTimer = 0;
	m_vehicleInAccident = NULL;
	m_attractor = NULL;
	m_positionInQueue = -1;
	unk_4C4 = 0;
	unk_4C8 = 0;
	m_pWeaponModel = NULL;
	m_delayedSoundID = -1;
	m_delayedSoundTimer = 0;
	CPopulation::UpdatePedCount((ePedType)GetPedType(), false);
	unk_7E0 = 0;
	m_lastComment = -1;
	unk_7D4 = 0;
	unk_7D8 = 0;
}

CPed::~CPed()
{
	CWorld::Remove(this);
	if (m_attractor)
		GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
	CRadar::ClearBlipForEntity(BLIP_CHAR, CPools::GetPedPool()->GetIndex(this));
	if (bInVehicle && m_pMyVehicle) {
		uint8 door_flag = 0;
		switch (m_vehDoor) {
		case CAR_DOOR_LF: door_flag = CAR_DOOR_FLAG_LF; break;
		case CAR_DOOR_LR: door_flag = CAR_DOOR_FLAG_LR; break;
		case CAR_DOOR_RF: door_flag = CAR_DOOR_FLAG_RF; break;
		case CAR_DOOR_RR: door_flag = CAR_DOOR_FLAG_RR; break;
		}
		if (m_pMyVehicle->pDriver == this)
			m_pMyVehicle->pDriver = NULL;
		else {
			for (int i = 0; i < m_pMyVehicle->m_nNumMaxPassengers; i++) {
				if (m_pMyVehicle->pPassengers[i] == this)
					m_pMyVehicle->pPassengers[i] = NULL;
			}
		}
		if (m_nPedState == PED_EXIT_CAR || m_nPedState == PED_DRAG_FROM_CAR)
			m_pMyVehicle->m_nGettingOutFlags &= ~door_flag;
		bInVehicle = false;
		m_pMyVehicle = NULL;
	} else if (m_nPedState == PED_ENTER_CAR || m_nPedState == PED_CARJACK) {
		QuitEnteringCar();
	}
	if (m_pFire)
		m_pFire->Extinguish();
	ClearWeapons();
	if (bCarPassenger)
		CPopulation::ms_nTotalCarPassengerPeds--;
	if (bMiamiViceCop)
		CPopulation::NumMiamiViceCops--;
	CPopulation::UpdatePedCount((ePedType)m_nPedType, true);
	if (m_followPathTargetEnt)
		m_followPathTargetEnt->CleanUpOldReference(&m_followPathTargetEnt);
	if (m_followPathWalkAroundEnt)
		m_followPathWalkAroundEnt->CleanUpOldReference(&m_followPathWalkAroundEnt);
	DMAudio.DestroyEntity(m_audioEntityId);
}

void *
CPed::operator new(size_t size)
{
	return CPools::GetPedPool()->New();
} // 0x1D2DD0, the tables call it operator delete
void
CPed::operator delete(void *p)
{
	CPools::GetPedPool()->Delete((CPed *)p);
} // 0x1D2E00

void
CPed::SetModelIndex(uint32 mi)
{
	CEntity::SetModelIndex(mi);
	RslAnimBlendElementGroupInit((RslElementGroup *)m_rslObject);
	RslAnimBlendElementGroupFillNodeArray((RslElementGroup *)m_rslObject, m_pFrames);
	CPedModelInfo *modelInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
	if (CModelInfo::ms_modelInfoPtrs[GetModelIndex()]->GetColModel() != &gpTempColModels->ms_colModelPed1) {
		CBaseModelInfo *mi = CModelInfo::GetModelInfo(GetModelIndex());
		mi->m_colModel = &gpTempColModels->ms_colModelPed1;
		mi->m_bOwnsColModel = false;
	}
	SetPedStats((ePedStats)modelInfo->m_pedStatType);
	m_headingRate = m_pedStats->m_headingChangeRate;
	m_animGroup = (AssocGroupId)modelInfo->m_animGroup;
	CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE);
	if (!CanUseTorsoWhenLooking())
		m_pedIK.SetFlag(CPedIK::LOOKAROUND_HEAD_ONLY);
	RslElementGroup *clump = (RslElementGroup *)m_rslObject;
	GetAnimData(clump)->velocity = &m_vecAnimMoveDelta;
	if (modelInfo->m_hitColModel == nil)
		modelInfo->CreateHitColModelSkinned(clump);
	UpdateRslTAnim();
}

void
CPed::SetPedStats(ePedStats pedStat)
{
	m_pedStats = CPedStats::ms_apPedStats[pedStat];
}

void
CPed::DeleteRslObject()
{
	CEntity::DeleteRslObject();
}

void
CPed::BuildPedLists()
{
	float distSq = nThreatReactionRangeMultiplier * 30.0f;
	float range = nThreatReactionRangeMultiplier * 20.0f;
	distSq *= distSq;
	if (((m_randomSeed + CTimer::GetFrameCounter()) & 15) == 0) {
		CVector centre = GetBoundCentre();
		CRect rect;
		rect.left = centre.x - range;
		rect.top = centre.y - range;
		rect.right = centre.x + range;
		rect.bottom = centre.y + range;
		int32 xstart = GetSectorIndexX(rect.left);
		int32 ystart = GetSectorIndexY(rect.top);
		int32 xend = GetSectorIndexX(rect.right);
		int32 yend = GetSectorIndexY(rect.bottom);
		CVector2D pos(GetPosition().x, GetPosition().y);
		CVector2D dist;
		CPed *tempList[100];
		CVector2D unused; //! GUESS: unused, inferred from the size of the frame
		int32 numPeds = 0;
		int32 numDead = 0;
		for (int32 y = ystart; y <= yend; y++)
			for (int32 x = xstart; x <= xend; x++)
				for (CPtrNode *node = CWorld::GetSector(x, y)->m_lists[ENTITYLIST_PEDS].first; node;
					node = node->next) {
					CPed *ped = (CPed *)node->item;
					if (ped == this)
						continue;
					if (ped->bInVehicle && (!ped->m_pMyVehicle || ped->m_pMyVehicle->m_vehType != VEHICLE_TYPE_BIKE))
						continue;
					dist.x = ped->GetPosition().x - pos.x;
					dist.y = ped->GetPosition().y - pos.y;
					if (dist.MagnitudeSqr() < distSq) {
						if (ped->m_nPedState == PED_DEAD) {
							if (numDead > 3)
								continue;
							numDead++;
						}
						tempList[numPeds++] = ped;
					}
				}
		tempList[numPeds] = NULL;
		SortPeds((CPhysical **)tempList, 0, numPeds - 1);
		m_numNearPeds = 0;
		if (numPeds > 0)
			do {
				m_nearPeds[m_numNearPeds] = tempList[m_numNearPeds];
				m_numNearPeds++;
				if (m_numNearPeds == 10)
					break;
			} while (m_numNearPeds < numPeds);
		for (int32 i = m_numNearPeds; i < 10; i++)
			m_nearPeds[i] = NULL;
	}
	for (int16 i = 0; i < 10;) {
		CVector2D dist; // unused
		bool removePed = false;
		if (m_nearPeds[i]) {
			if (!m_nearPeds[i]->IsPointerValid())
				removePed = true;
			else if (sq(GetPosition().x - m_nearPeds[i]->GetPosition().x) +
					sq(GetPosition().y - m_nearPeds[i]->GetPosition().y) >
				distSq)
				removePed = true;
		}
		if (removePed) {
			for (int16 j = i; j < 9; j++)
				m_nearPeds[j] = m_nearPeds[j + 1];
			m_nearPeds[9] = NULL;
			m_numNearPeds--;
		} else
			i++;
	}
}

bool
CPed::OurPedCanSeeThisOne(CEntity *target, bool shootablesDoBlock)
{
	CVector unused; //! GUESS: unused, inferred from the size of the frame
	CVector2D dist(target->GetPosition().x - GetPosition().x, target->GetPosition().y - GetPosition().y);
	if (GetForward().x * dist.x + GetForward().y * dist.y >= 0.0f) {
		if (dist.Magnitude() < 40.0f) {
			CVector ourPos = GetPosition();
			ourPos.z += 1.0f;
			CVector targetPos = target->GetPosition();
			targetPos.z += 1.0f;
			CColPoint colpoint;
			CEntity *ent;
			if (shootablesDoBlock) {
				if (CWorld::ProcessLineOfSight(
						ourPos, targetPos, colpoint, ent, true, false, false, true, false, false, false, true, false))
					return false;
			} else {
				if (CWorld::ProcessLineOfSight(
						ourPos, targetPos, colpoint, ent, true, false, false, false, false, false, false, false, false))
					return false;
			}
			return true;
		}
	}
	return false;
}

void
CPed::SortPeds(CPhysical **list, int32 min, int32 max)
{
	if (min >= max)
		return;
	int32 right = min;
	int32 left = max;
	float middleDist = (GetPosition() - list[(right + left) / 2]->GetPosition()).Magnitude();
	do {
		while (right < max && (GetPosition() - list[right]->GetPosition()).Magnitude() < middleDist)
			right++;
		while (min < left && middleDist < (GetPosition() - list[left]->GetPosition()).Magnitude())
			left--;
		if (left < right)
			break;
		CPhysical *ped = list[right];
		list[right] = list[left];
		list[left] = ped;
		right++;
		left--;
	} while (left >= right);
	SortPeds(list, min, left);
	SortPeds(list, right, max);
}

void
CPed::SetMoveState(eMoveState state)
{
	m_nMoveState = state;
}

void
CPed::SetMoveAnim()
{
	if (m_nStoredMoveState == m_nMoveState || !IsPedInControl() || m_attachedTo)
		return;
	if (m_nMoveState == PEDMOVE_NONE) {
		m_nStoredMoveState = PEDMOVE_NONE;
		return;
	}
	AssocGroupId animGroupToUse;
	if (!bOverrideMoveAnim && m_leader && m_leader->IsPlayer())
		animGroupToUse = ASSOCGRP_PLAYER;
	else
		animGroupToUse = m_animGroup;
	CAnimBlendAssociation *animAssoc =
		RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_BLOCK);
	if (!animAssoc) {
		animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FIGHT_IDLE);
		if (!animAssoc)
			animAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_MELEE_IDLE_FIGHTMODE);
		if (animAssoc && m_nPedState == PED_FIGHT)
			return;
		if (animAssoc) {
			CAnimBlendAssociation *idleAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE);
			if (!idleAssoc || idleAssoc->blendDelta <= 0.0f) {
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				animAssoc =
					CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, animGroupToUse, ANIM_STD_IDLE, 8.0f);
			}
		}
	}
	if (!animAssoc) {
		animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE_TIRED);
		if (animAssoc)
			if (m_nWaitState == WAITSTATE_STUCK || m_nWaitState == WAITSTATE_FINISH_FLEE)
				return;
		if (animAssoc) {
			CAnimBlendAssociation *idleAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE);
			if (!idleAssoc || idleAssoc->blendDelta <= 0.0f) {
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				animAssoc =
					CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, animGroupToUse, ANIM_STD_IDLE, 4.0f);
			}
		}
	}
	if (!animAssoc) {
		m_nStoredMoveState = m_nMoveState;
		if (m_nMoveState == PEDMOVE_WALK || m_nMoveState == PEDMOVE_RUN || m_nMoveState == PEDMOVE_SPRINT) {
			for (CAnimBlendAssociation *assoc =
					 RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_PARTIAL);
				assoc; assoc = RslAnimBlendGetNextAssociation(assoc, ASSOC_PARTIAL)) {
				if (!assoc->HasFlag(ASSOC_FADEOUTWHENDONE)) {
					assoc->blendDelta = -2.0f;
					assoc->flags |= ASSOC_DELETEFADEDOUT;
				}
			}
			ClearAimFlag();
			ClearLookFlag();
		}
		switch (m_nMoveState) {
		case PEDMOVE_STILL:
			animAssoc =
				CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, animGroupToUse, ANIM_STD_IDLE, 4.0f);
			break;
		case PEDMOVE_WALK:
			animAssoc =
				CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, animGroupToUse, ANIM_STD_WALK, 1.0f);
			break;
		case PEDMOVE_RUN:
			if (m_nPedState == PED_FLEE_ENTITY) {
				animAssoc =
					CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, animGroupToUse, ANIM_STD_RUN, 3.0f);
			} else {
				animAssoc =
					CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, animGroupToUse, ANIM_STD_RUN, 1.0f);
			}
			break;
		case PEDMOVE_SPRINT:
			animAssoc =
				CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, animGroupToUse, ANIM_STD_RUNFAST, 1.0f);
			break;
		default: break;
		}
		//! @bug the speed was meant to differ from person to person, 0.8 to 1.2; but m_randomSeed has only 16 bits here
		//! and is divided by 0x7FFFFFFF: all but the persons of missions, the police too, have 1.2
		if (animAssoc) {
			if (m_leader) {
				CAnimBlendAssociation *walkAssoc =
					RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_leader->m_rslObject, ANIM_STD_WALK);
				if (!walkAssoc)
					walkAssoc =
						RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_leader->m_rslObject, ANIM_STD_RUN);
				if (!walkAssoc)
					walkAssoc = RslAnimBlendElementGroupGetAssociation(
						(RslElementGroup *)m_leader->m_rslObject, ANIM_STD_RUNFAST);
				if (walkAssoc) {
					animAssoc->speed = walkAssoc->speed;
				} else {
					if (CharCreatedBy == MISSION_CHAR)
						animAssoc->speed = 1.0f;
					else
						animAssoc->speed = 1.2f - m_randomSeed * 0.4f / MYRAND_MAX;
				}
			} else {
				if (CharCreatedBy == MISSION_CHAR)
					animAssoc->speed = 1.0f;
				else
					animAssoc->speed = 1.2f - m_randomSeed * 0.4f / MYRAND_MAX;
			}
		}
	}
}

void
CPed::StopNonPartialAnims()
{
	for (CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject);
		assoc; assoc = RslAnimBlendGetNextAssociation(assoc)) {
		int32 flags = assoc->flags;
		if (!(flags & ASSOC_PARTIAL))
			assoc->flags = flags & ~ASSOC_RUNNING;
	}
}

void
CPed::RestartNonPartialAnims()
{
	for (CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject);
		assoc; assoc = RslAnimBlendGetNextAssociation(assoc))
		if ((assoc->flags & ASSOC_PARTIAL) == 0)
			assoc->flags |= ASSOC_RUNNING;
}

void
CPed::SetStoredState()
{
	if (m_nLastPedState != PED_NONE || !CanPedReturnToState())
		return;
	if (m_nPedState == PED_WANDER_PATH) {
		bFindNewNodeAfterStateRestore = true;
		if (m_nMoveState <= PEDMOVE_STILL)
			m_nMoveState = PEDMOVE_WALK;
	}
	if (m_nPedState != PED_IDLE) {
		m_nLastPedState = m_nPedState;
		if (m_nMoveState >= m_nPrevMoveState)
			m_nPrevMoveState = m_nMoveState;
	}
}

void
CPed::RestorePreviousState()
{
	if (!CanSetPedState() || m_nPedState == PED_FALL)
		return;
	if (m_nPedState == PED_GETUP && !bGetUpAnimStarted)
		return;
	if (bInVehicle && m_pMyVehicle) {
		SetPedState(PED_DRIVING);
		m_nLastPedState = PED_NONE;
		return;
	}
	if (m_nLastPedState == PED_NONE) {
		if (!IsPlayer() && CharCreatedBy != MISSION_CHAR && m_objective == OBJECTIVE_NONE) {
			if (SetWanderPath(CGeneral::GetRandomNumber() & 7))
				return;
		}
		SetIdle();
		return;
	}
	if (IsPlayer() && m_nLastPedState == PED_WANDER_PATH)
		m_nLastPedState = PED_IDLE;
	switch (m_nLastPedState) {
	case PED_IDLE: SetIdle(); break;
	case PED_WANDER_PATH: {
		PedState oldState = m_nPedState;
		SetPedState(PED_WANDER_PATH);
		bIsRunning = false;
		if (bFindNewNodeAfterStateRestore) {
			if (m_pNextPathNode) {
				CVector diff =
					CPathFind::TakeWidthIntoAccountForWandering(m_pNextPathNode, m_randomSeed) - GetPosition();
				if (diff.MagnitudeSqr() < sq(7.0f)) {
					SetMoveState(PEDMOVE_WALK);
					break;
				}
			}
		}
		SetWanderPath(oldState == PED_FOLLOW_PATH ? m_nPathDir : CGeneral::GetRandomNumber() & 7);
		break;
	}
	default:
		SetPedState(m_nLastPedState);
		SetMoveState((eMoveState)m_nPrevMoveState);
		break;
	}
	m_nLastPedState = PED_NONE;
}

uint32
CPed::ScanForThreats()
{
	uint32 fearFlags = m_fearFlags;
	float closestPedDist = 60.0f;
	CVector2D explosionPos = GetPosition();
	CVector2D dist;
	CPed *ped;
	if (fearFlags & PED_FLAG_EXPLOSION && CheckForExplosions(explosionPos)) {
		m_eventOrThreat = explosionPos;
		return PED_FLAG_EXPLOSION;
	}
	if (fearFlags & PED_FLAG_GUN) {
		ped = CheckForGunShots();
		if (ped &&
			(m_nPedType != ped->m_nPedType || m_nPedType == PEDTYPE_CIVMALE || m_nPedType == PEDTYPE_CIVFEMALE)) {
			if (!IsGangMember()) {
				m_threatEntity = ped;
				m_threatEntity->RegisterReference((CEntity **)&m_threatEntity);
				return PED_FLAG_GUN;
			}
			if (fearFlags & CPedType::GetFlag(ped->m_nPedType) || m_nPedType == PEDTYPE_GANG5) {
				if (m_threatEntity)
					m_threatEntity->CleanUpOldReference((CEntity **)&m_threatEntity);
				m_threatEntity = ped;
				m_threatEntity->RegisterReference((CEntity **)&m_threatEntity);
				return CPedType::GetFlag(ped->m_nPedType);
			}
		}
	}
	if (fearFlags & PED_FLAG_DEADPEDS && CharCreatedBy != MISSION_CHAR) {
		ped = CheckForDeadPeds();
		if (ped) {
			float distSq = (ped->GetPosition() - GetPosition()).MagnitudeSqr();
			if (distSq < sq(20.0f)) {
				m_pEventEntity = ped;
				m_pEventEntity->RegisterReference((CEntity **)&m_pEventEntity);
				return PED_FLAG_DEADPEDS;
			}
		}
	}
	int i;
	uint32 flagsOfNearPed = i = 0;
	ped = NULL;
	bool weMaySeeOurEnemy = false;
	bool weSawOurEnemy = false;
	float closestEnemyDist = 60.0f;
	if ((CTimer::GetFrameCounter() + m_randomSeed) & 4) {
		for (i = 0; i < m_numNearPeds; i++) {
			if (CharCreatedBy == RANDOM_CHAR && m_nearPeds[i]->CharCreatedBy == MISSION_CHAR &&
				!m_nearPeds[i]->IsPlayer())
				continue;
			flagsOfNearPed = CPedType::GetFlag(m_nearPeds[i]->m_nPedType);
			if (fearFlags & flagsOfNearPed && m_nearPeds[i]->m_fHealth > 0.0f) {
				dist = CVector2D(m_nearPeds[i]->GetPosition().x, m_nearPeds[i]->GetPosition().y) -
					CVector2D(GetPosition().x, GetPosition().y);
				if (OurPedCanSeeThisOne(m_nearPeds[i], bIgnoreThreatsBehindObjects)) {
					if (m_nearPeds[i]->m_nPedState == PED_ATTACK) {
						if (m_nearPeds[i]->m_pedInObjective == this) {
							float distSq = dist.MagnitudeSqr();
							if (distSq < sq(closestEnemyDist)) {
								weSawOurEnemy = true;
								closestPedDist = Sqrt(distSq);
								closestEnemyDist = Sqrt(distSq);
								ped = m_nearPeds[i];
							}
						}
					} else {
						float distSq = dist.MagnitudeSqr();
						if (distSq < sq(closestPedDist) && !weSawOurEnemy) {
							closestPedDist = Sqrt(distSq);
							ped = m_nearPeds[i];
						}
					}
				} else if (!weSawOurEnemy && m_nearPeds[i]->m_nPedState == PED_ATTACK) {
					CColPoint foundCol;
					CEntity *foundEnt;
					if (!CWorld::ProcessLineOfSight(GetPosition(), m_nearPeds[i]->GetPosition(), foundCol, foundEnt,
							true, false, false, bIgnoreThreatsBehindObjects, false, false, false, false, false)) {
						if (m_nearPeds[i]->m_pedInObjective == this) {
							float distSq = dist.MagnitudeSqr();
							if (distSq < sq(closestEnemyDist)) {
								weMaySeeOurEnemy = true;
								closestPedDist = Sqrt(distSq);
								closestEnemyDist = Sqrt(distSq);
								ped = m_nearPeds[i];
							}
						} else if (!m_nearPeds[i]->GetWeapon()->IsTypeMelee() && !weMaySeeOurEnemy) {
							float distSq = dist.MagnitudeSqr();
							if (distSq < sq(closestPedDist)) {
								weMaySeeOurEnemy = true;
								closestPedDist = Sqrt(distSq);
								ped = m_nearPeds[i];
							}
						}
					}
				}
			}
		}
	}
	CEntity *vehicles[8];
	int16 lastVehicle;
	CWorld::FindObjectsInRange(
		CVector(GetPosition()), 20.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
	for (i = 0; i < lastVehicle; i++) {
		CVehicle *veh = (CVehicle *)vehicles[i];
		CPed *driver = veh->pDriver;
		if (driver) {
			flagsOfNearPed = CPedType::GetFlag(driver->m_nPedType);
			if (fearFlags & flagsOfNearPed && driver->m_fHealth > 0.0f && OurPedCanSeeThisOne(driver, false)) {
				dist =
					CVector2D(veh->GetPosition().x, veh->GetPosition().y) - CVector2D(GetPosition().x, GetPosition().y);
				float distSq = dist.MagnitudeSqr();
				if (distSq < sq(closestPedDist)) {
					closestPedDist = Sqrt(distSq);
					ped = veh->pDriver;
				}
			}
		}
	}
	m_threatEntity = ped;
	if (m_threatEntity)
		m_threatEntity->RegisterReference((CEntity **)&m_threatEntity);
	return flagsOfNearPed;
}

void
CPed::ScanForDelayedResponseThreats()
{
	if (m_threatFlags)
		return;
	m_threatEntity = nil;
	m_pEventEntity = nil;
	m_threatFlags = ScanForThreats();
	if (m_threatFlags) {
		if (!m_threatEntity && !m_pEventEntity) {
			m_threatFlags = 0;
			m_threatCheckTimer = 0;
		} else
			m_threatCheckTimer = CTimer::GetTimeInMilliseconds() + m_threatCheckInterval;
	} else
		m_threatCheckTimer = 0;
}

void
CPed::CheckThreatValidity()
{
	if (m_threatEntity && !IsEntityPointerValid(m_threatEntity)) {
		m_threatFlags = 0;
		m_threatEntity = NULL;
	}
	if (m_pEventEntity && !IsEntityPointerValid(m_pEventEntity)) {
		m_threatFlags = 0;
		m_pEventEntity = NULL;
	}
	if (!m_threatEntity && !m_pEventEntity)
		m_threatFlags = 0;
}

bool
CPed::CanUseTorsoWhenLooking()
{
	if (m_nPedState == PED_DRIVING || m_nPedState == PED_DRAG_FROM_CAR || bIsDucking ||
		m_animGroup == ASSOCGRP_SEXYWOMAN || m_animGroup == ASSOCGRP_WOMAN)
		return false;
	return true;
}

void
CPed::SetLookFlag(float direction, bool keepTryingToLook, bool cancelPrevious)
{
	if (m_lookTimer < CTimer::GetTimeInMilliseconds() || cancelPrevious) {
		bIsLooking = true;
		bIsRestoringLook = false;
		m_fLookDirection = direction;
		m_pLookTarget = NULL;
		m_lookTimer = 0;
		bKeepTryingToLook = keepTryingToLook;
		if (CanUseTorsoWhenLooking()) {
			m_pedIK.ClearFlag(CPedIK::LOOKAROUND_HEAD_ONLY);
		}
	}
}

void
CPed::SetLookFlag(CEntity *target, bool keepTryingToLook, bool cancelPrevious)
{
	if (m_lookTimer < CTimer::GetTimeInMilliseconds() || cancelPrevious) {
		bIsLooking = true;
		bIsRestoringLook = false;
		m_pLookTarget = target;
		m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
		m_fLookDirection = 999999.0f;
		m_lookTimer = 0;
		bKeepTryingToLook = keepTryingToLook;
		if (CanUseTorsoWhenLooking()) {
			m_pedIK.ClearFlag(CPedIK::LOOKAROUND_HEAD_ONLY);
		}
	}
}

void
CPed::ClearLookFlag()
{
	if (bIsLooking) {
		bIsLooking = false;
		bIsRestoringLook = true;
		bShakeFist = false;
		if (CanUseTorsoWhenLooking())
			m_pedIK.ClearFlag(CPedIK::LOOKAROUND_HEAD_ONLY);
		if (IsPlayer())
			m_lookTimer = CTimer::GetTimeInMilliseconds() + 2000;
		else
			m_lookTimer = CTimer::GetTimeInMilliseconds() + 4000;
		if (m_nPedState == PED_LOOK_HEADING || m_nPedState == PED_LOOK_ENTITY)
			ClearLook();
	}
}

void
CPed::MoveHeadToLook()
{
	if (m_lookTimer && CTimer::GetTimeInMilliseconds() > m_lookTimer)
		ClearLookFlag();
	else if (!CanUseTorsoWhenLooking())
		m_pedIK.SetFlag(CPedIK::LOOKAROUND_HEAD_ONLY);
	if (m_pLookTarget) {
		CVector lookPos;
		if (m_pLookTarget->GetType() == ENTITY_TYPE_PED)
			((CPed *)m_pLookTarget)->m_pedIK.GetComponentPosition(lookPos, PED_MID);
		else
			lookPos = m_pLookTarget->GetPosition();
		if (!m_pedIK.LookAtPosition(lookPos)) {
			if (!bKeepTryingToLook)
				ClearLookFlag();
			return;
		}
		if (!bShakeFist || bIsAimingGun || bIsRestoringGun)
			return;
		if (m_nPedState == PED_ANSWER_MOBILE)
			return;
		if (m_lookTimer - CTimer::GetTimeInMilliseconds() < 1000) {
			AnimationId animToPlay = ANIM_STD_NUM;
			CAnimBlendAssociation *assoc = NULL;
			bool handFree = false;
			if (!GetWeapon()->IsType2Handed() && GetWeapon()->m_eWeaponType != WEAPONTYPE_ROCKETLAUNCHER)
				handFree = true;
			if (IsPlayer()) {
				if (handFree) {
					if (m_pLookTarget->IsPed()) {
						if (m_pedStats->m_temper >= 49 && ((CPed *)m_pLookTarget)->m_nPedType != PEDTYPE_COP) {
							if (m_pedStats->m_temper < 47)
								animToPlay = ANIM_STD_PARTIAL_PUNCH;
						} else
							animToPlay = ANIM_STD_PARTIAL_FUCKU;
					} else if (m_pedStats->m_temper > 49 || m_pLookTarget->GetModelIndex() == MI_POLICE)
						animToPlay = ANIM_STD_PARTIAL_FUCKU;
				}
			} else if (handFree && CGeneral::GetRandomNumber() & 1)
				animToPlay = ANIM_STD_PARTIAL_FUCKU;
			if (animToPlay != ANIM_STD_NUM)
				assoc = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, animToPlay, 4.0f);
			if (assoc)
				assoc->flags |= ASSOC_FADEOUTWHENDONE | ASSOC_DELETEFADEDOUT;
			bShakeFist = false;
		}
	} else if (m_fLookDirection != 999999.0f) {
		if (!m_pedIK.LookInDirection(m_fLookDirection, 0.0f)) {
			if (!bKeepTryingToLook)
				ClearLookFlag();
		}
	} else
		ClearLookFlag();
}

void
CPed::RestoreHeadPosition()
{
	if (m_pedIK.RestoreLookAt())
		bIsRestoringLook = false;
}

void
CPed::SetAimFlag(float angle)
{
	bIsAimingGun = true;
	bIsRestoringGun = false;
	m_fLookDirection = angle;
	m_lookTimer = 0;
	m_pLookTarget = NULL;
	m_pSeekTarget = NULL;
	if (bIsDucking)
		m_pedIK.ClearFlag(CPedIK::AIMS_WITH_ARM);
	if (CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM))
		m_pedIK.SetFlag(CPedIK::AIMS_WITH_ARM);
	else
		m_pedIK.ClearFlag(CPedIK::AIMS_WITH_ARM);
}

void
CPed::SetAimFlag(CEntity *to)
{
	bIsAimingGun = true;
	bIsRestoringGun = false;
	if (m_pLookTarget)
		m_pLookTarget->CleanUpOldReference(&m_pLookTarget);
	m_pLookTarget = to;
	m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
	if (m_pSeekTarget)
		m_pSeekTarget->CleanUpOldReference(&m_pSeekTarget);
	m_pSeekTarget = to;
	m_pSeekTarget->RegisterReference((CEntity **)&m_pSeekTarget);
	m_lookTimer = 0;
}

void
CPed::ClearAimFlag()
{
	if (bIsAimingGun) {
		bIsAimingGun = false;
		bIsRestoringGun = true;
		m_pedIK.ClearFlag(CPedIK::AIMS_WITH_ARM);
		m_lookTimer = 0;
	}
	if (IsPlayer()) {
		((CPlayerPed *)this)->m_fFPSMoveHeading = 0.0f;
	}
}

void
CPed::AimGun()
{
	CVector vector;
	if (IsPlayer() && bIsDucking)
		m_pedIK.ClearFlag(CPedIK::AIMS_WITH_ARM);
	if (m_pSeekTarget) {
		if (m_pSeekTarget->IsPed()) {
			((CPed *)m_pSeekTarget)->m_pedIK.GetComponentPosition(vector, PED_MID);
		} else {
			vector = m_pSeekTarget->GetPosition();
		}
		if (!IsPlayer())
			Say(SOUND_PED_ATTACK);
		bCanPointGunAtTarget = m_pedIK.PointGunAtPosition(vector);
		if (m_pLookTarget != m_pSeekTarget) {
			SetLookFlag(m_pSeekTarget, true, true);
		}
	} else {
		if (IsPlayer()) {
			bCanPointGunAtTarget =
				m_pedIK.PointGunInDirection(m_fLookDirection, ((CPlayerPed *)this)->m_fFPSMoveHeading);
		} else {
			bCanPointGunAtTarget = m_pedIK.PointGunInDirection(m_fLookDirection, 0.0f);
		}
	}
}

void
CPed::RestoreGunPosition()
{
	if (bIsLooking) {
		m_pedIK.ClearFlag(CPedIK::LOOKAROUND_HEAD_ONLY);
		bIsRestoringGun = false;
	} else if (m_pedIK.RestoreGunPosn()) {
		bIsRestoringGun = false;
	} else {
		if (IsPlayer())
			((CPlayerPed *)this)->m_fFPSMoveHeading = 0.0f;
	}
}

bool
CPed::CanWeRunAndFireWithWeapon()
{
	return CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM);
}

void
CPed::ScanForInterestingStuff()
{
	if (!IsPedInControl())
		return;
	if (m_objective != OBJECTIVE_NONE)
		return;
	if (CharCreatedBy == MISSION_CHAR)
		return;
	LookForSexyPeds();
	LookForSexyCars();
	if (LookForInterestingNodes())
		return;
	if (m_nPedType == PEDTYPE_CRIMINAL && m_carJackTimer < CTimer::GetTimeInMilliseconds()) {
		int32 chance = (uint16)CGeneral::GetRandomNumber() % 100;
		if (chance < 10) {
			uint32 bestMonetaryValue = 0;
			int32 i = 0;
			int16 mostExpensiveVehAround = -1;
			CVehicle *veh;
			int16 lastVehicle;
			CEntity *vehicles[8];
			CWorld::FindObjectsInRange(
				CVector(GetPosition()), 10.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
			for (i = 0; i < lastVehicle; i++) {
				veh = (CVehicle *)vehicles[i];
				if (veh->VehicleCreatedBy == MISSION_VEHICLE || veh->m_vecMoveSpeed.Magnitude() > 0.1f)
					continue;
				if (veh->IsVehicleNormal() && veh->m_vehType == VEHICLE_TYPE_CAR) {
					if (veh->pHandling->nMonetaryValue > bestMonetaryValue) {
						mostExpensiveVehAround = i;
						bestMonetaryValue = veh->pHandling->nMonetaryValue;
					}
				}
			}
			if (bestMonetaryValue > 2000 && mostExpensiveVehAround != -1 &&
				(veh = (CVehicle *)vehicles[mostExpensiveVehAround]) != NULL) {
				SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, veh);
				m_carJackTimer = CTimer::GetTimeInMilliseconds() + 5000;
				return;
			}
			m_carJackTimer = CTimer::GetTimeInMilliseconds() + 5000;
		} else if (m_objective != OBJECTIVE_MUG_CHAR && !(CGeneral::GetRandomNumber() & 7)) {
			CPed *charToMug = NULL;
			for (uint16 i = 0; i < m_numNearPeds; i++) {
				CVector dist = m_nearPeds[i]->GetPosition() - GetPosition();
				if (dist.MagnitudeSqr() > 49.0f)
					break;
				uint16 pedType = m_nearPeds[i]->m_nPedType;
				if ((pedType == PEDTYPE_CIVMALE || pedType == PEDTYPE_CIVFEMALE || pedType == PEDTYPE_CRIMINAL ||
						pedType == PEDTYPE_UNUSED1 || pedType == PEDTYPE_PROSTITUTE) &&
					m_nearPeds[i]->CharCreatedBy != MISSION_CHAR && m_nearPeds[i]->IsPedShootable() &&
					m_nearPeds[i]->m_objective != OBJECTIVE_MUG_CHAR) {
					charToMug = m_nearPeds[i];
					break;
				}
			}
			if (charToMug)
				SetObjective(OBJECTIVE_MUG_CHAR, charToMug);
			m_carJackTimer = CTimer::GetTimeInMilliseconds() + 5000;
		}
	}
	if (m_nPedState == PED_WANDER_PATH) {
		if (CGeneral::GetRandomNumberInRange(0.0f, 1.0f) < 0.5f) {
			if (CTimer::GetTimeInMilliseconds() > m_chatTimer) {
				for (int32 i = 0; i < m_numNearPeds; i++) {
					CPed *nearPed = m_nearPeds[i];
					if (nearPed && nearPed->m_nPedState == PED_WANDER_PATH) {
						CVector dist = nearPed->GetPosition() - GetPosition();
						if (dist.Magnitude() < 1.8f && CanSeeEntity(nearPed, DEGTORAD(60.0f)) &&
							nearPed->CanSeeEntity(this, DEGTORAD(60.0f)) && WillChat(nearPed)) {
							int32 time = (uint16)CGeneral::GetRandomNumber() % 4000 + 10000;
							SetChat(nearPed, time);
							nearPed->SetChat(this, time);
						}
					}
				}
			}
		} else
			m_chatTimer = CTimer::GetTimeInMilliseconds() + 200;
	}
}

bool
CPed::WillChat(CPed *stranger)
{
	if (m_pLastPathNode && m_pNextPathNode && m_pLastPathNode != m_pNextPathNode &&
		gpThePaths->TestCrossesRoad(m_pLastPathNode, m_pNextPathNode))
		return false;
	if (m_nSurfaceTouched == SURFACE_TARMAC)
		return false;
	if (this == stranger)
		return false;
	if ((stranger->m_modelIndex >= MI_SHOPPER1 && stranger->m_modelIndex <= MI_SHOPPER3) ||
		stranger->m_modelIndex == MI_B_WOM3)
		return false;
	if (m_nPedType == stranger->m_nPedType)
		return true;
	if (m_nPedType == PEDTYPE_CRIMINAL)
		return false;
	if (stranger->m_nPedType == PEDTYPE_COP)
		return false;
	if (stranger->IsPlayer())
		return false;
	if ((IsGangMember() || stranger->IsGangMember()) && m_nPedType != stranger->m_nPedType)
		return false;
	return true;
}

void
CPed::CalculateNewVelocity()
{
	if (IsPedInControl()) {
		float headAmount = DEGTORAD(m_headingRate) * CTimer::GetTimeStep();
		float limitedRotDest = m_fRotationDest;
		m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
		limitedRotDest = CGeneral::LimitRadianAngle(limitedRotDest);
		if (m_fRotationCur + PI < limitedRotDest)
			limitedRotDest -= TWOPI;
		else if (m_fRotationCur - PI > limitedRotDest)
			limitedRotDest += TWOPI;
		float neededTurn = limitedRotDest - m_fRotationCur;
		if (neededTurn > headAmount)
			m_fRotationCur += headAmount;
		else if (neededTurn < -headAmount)
			m_fRotationCur -= headAmount;
		else
			m_fRotationCur += neededTurn;
	}
	m_moved.x = -Sin(m_fRotationCur) * m_vecAnimMoveDelta.y + Cos(m_fRotationCur) * m_vecAnimMoveDelta.x;
	m_moved.y = Cos(m_fRotationCur) * m_vecAnimMoveDelta.y + Sin(m_fRotationCur) * m_vecAnimMoveDelta.x;
	if (CTimer::GetTimeStep() < 0.5f)
		m_moved *= 0.5f;
	else
		m_moved *= 1.0f / CTimer::GetTimeStep();
	if (!TheCamera.Cams[TheCamera.ActiveCam].GetWeaponFirstPersonOn() &&
		!TheCamera.Cams[0].Using3rdPersonMouseCam() REPLAY(&&!WalksWhileAiming(this)))
		return;
	if (this != FindPlayerPed() || !CanStrafeOrMouseControl())
		return;
	float walkAngle = WorkOutHeadingForMovingFirstPerson(m_fRotationCur);
	float pedSpeed = m_moved.Magnitude();
	float localWalkAngle = CGeneral::LimitRadianAngle(walkAngle - m_fRotationCur);
	if (localWalkAngle < -HALFPI)
		localWalkAngle += PI;
	else if (localWalkAngle > HALFPI)
		localWalkAngle -= PI;
	if (localWalkAngle > -DEGTORAD(50.0f) && localWalkAngle < DEGTORAD(50.0f)) {
		TheCamera.Cams[TheCamera.ActiveCam].SetPlayerVelocity(pedSpeed);
		m_moved.x = -Sin(walkAngle) * pedSpeed;
		m_moved.y = Cos(walkAngle) * pedSpeed;
	}
	CAnimBlendAssociation *idleAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE);
	if (!idleAssoc)
		idleAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, (AnimationId)204);
	CAnimBlendAssociation *fightAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FIGHT_IDLE);
	if ((!idleAssoc || idleAssoc->blendAmount < 0.5f) && !fightAssoc) {
		LimbOrientation newUpperLegs;
		newUpperLegs.yaw = CGeneral::LimitRadianAngle(walkAngle - m_fRotationCur);
		if (newUpperLegs.yaw > 1.7453293f)
			newUpperLegs.yaw -= PI;
		else if (newUpperLegs.yaw < -1.7453293f)
			newUpperLegs.yaw += PI;
		if (newUpperLegs.yaw > -DEGTORAD(50.0f) && newUpperLegs.yaw < DEGTORAD(50.0f)) {
			newUpperLegs.pitch = 0.0f;
			RslV3 Xaxis = { -1.0f, 0.0f, 0.0f }; // 3b4c38
			RslV3 Zaxis = { 0.0f, 0.0f, 1.0f };
			RslQuatRotate(
				&m_pFrames[PED_UPPERLEGL]->hanimFrame->q, &Xaxis, RADTODEG(newUpperLegs.yaw), rslCOMBINEPRECONCAT);
			RslQuatRotate(
				&m_pFrames[PED_UPPERLEGR]->hanimFrame->q, &Xaxis, RADTODEG(newUpperLegs.yaw), rslCOMBINEPRECONCAT);
			bDontAcceptIKLookAts = true;
		}
	}
}

float
CPed::WorkOutHeadingForMovingFirstPerson(float offset)
{
	if (!IsPlayer())
		return 0.0f;
	float leftRight = CPad::GetPad(0)->GetPedWalkLeftRight();
	float upDown = CPad::GetPad(0)->GetPedWalkUpDown();
	if (upDown == 0.0f) {
		if (leftRight > 0.0f)
			((CPlayerPed *)this)->m_fWalkAngle = -HALFPI;
		else if (leftRight < 0.0f)
			((CPlayerPed *)this)->m_fWalkAngle = HALFPI;
	} else
		((CPlayerPed *)this)->m_fWalkAngle = atan2f(-leftRight, -upDown);
	return CGeneral::LimitRadianAngle(offset + ((CPlayerPed *)this)->m_fWalkAngle);
}

void
CPed::UpdatePosition()
{
	if (!bIsStanding || m_attachedTo)
		return;
	CVector2D velocityChange;
	CVector pos = GetPosition();
	SetRotateZ(m_fRotationCur);
	Translate(pos.x, pos.y, pos.z);
	if (m_pCurrentPhysSurface) {
		CVector velocityOfSurface;
		if (!IsPlayer() && m_pCurrentPhysSurface->IsVehicle() &&
			((CVehicle *)m_pCurrentPhysSurface)->m_vehType == VEHICLE_TYPE_BOAT) {
			CVector offsetToSurface = GetPosition();
			offsetToSurface.z -= FEET_OFFSET;
			offsetToSurface -= m_pCurrentPhysSurface->GetPosition();
			velocityOfSurface = CrossProduct(m_pCurrentPhysSurface->m_vecTurnSpeed, offsetToSurface) +
				m_pCurrentPhysSurface->m_vecMoveSpeed;
			float slideMult = -m_pCurrentPhysSurface->m_vecTurnSpeed.MagnitudeSqr();
			velocityOfSurface += CTimer::GetTimeStep() * (slideMult * offsetToSurface);
			m_vecMoveSpeed.z = velocityOfSurface.z;
		} else {
			const CVector &offset = m_vecOffsetFromPhysSurface;
			float x = offset.x, y = offset.y, z = offset.z;
			velocityOfSurface = m_pCurrentPhysSurface->GetSpeed(x, y, z);
		}
		velocityChange.x = m_moved.x + velocityOfSurface.x - m_vecMoveSpeed.x;
		velocityChange.y = m_moved.y + velocityOfSurface.y - m_vecMoveSpeed.y;
		m_fRotationCur += m_pCurrentPhysSurface->m_vecTurnSpeed.z * CTimer::GetTimeStep();
		m_fRotationDest += m_pCurrentPhysSurface->m_vecTurnSpeed.z * CTimer::GetTimeStep();
	} else if (m_nSurfaceTouched == SURFACE_STEEP_CLIFF &&
		(m_vecDamageNormal.x != 0.0f || m_vecDamageNormal.y != 0.0f)) {
		CVector2D reactionForce(m_vecDamageNormal.x, m_vecDamageNormal.y);
		reactionForce.Normalise();
		m_vecMoveSpeed.x = 0.0f;
		m_vecMoveSpeed.y = 0.0f;
		m_vecMoveSpeed.z = -0.001f;
		velocityChange.x = 0.02f * reactionForce.x + m_moved.x;
		velocityChange.y = 0.02f * reactionForce.y + m_moved.y;
		float reactionAndVelocityDotProd = DotProduct2D(reactionForce, velocityChange);
		if (reactionAndVelocityDotProd < 0.0f) {
			velocityChange.x -= reactionAndVelocityDotProd * reactionForce.x;
			velocityChange.y -= reactionAndVelocityDotProd * reactionForce.y;
		}
	} else {
		velocityChange.x = m_moved.x - m_vecMoveSpeed.x;
		velocityChange.y = m_moved.y - m_vecMoveSpeed.y;
	}
	if (m_pCurrentPhysSurface && (!m_pCurrentPhysSurface->bInfiniteMass || m_pCurrentPhysSurface->m_phy_flagA08)) {
		float speedChange = velocityChange.Magnitude();
		float changeMult = speedChange;
		if (m_nPedState == PED_DIE && m_pCurrentPhysSurface->IsVehicle())
			changeMult = 0.002f * CTimer::GetTimeStep();
		else if (!(m_pCurrentPhysSurface->IsVehicle() &&
					 ((CVehicle *)m_pCurrentPhysSurface)->m_vehType == VEHICLE_TYPE_BOAT))
			changeMult = 0.01f * CTimer::GetTimeStep();
		if (speedChange > changeMult) {
			velocityChange.x *= changeMult / speedChange;
			velocityChange.y *= changeMult / speedChange;
		}
	}
	m_vecMoveSpeed.x += velocityChange.x;
	m_vecMoveSpeed.y += velocityChange.y;
}

void
CPed::CalculateNewOrientation()
{
	if (IsPedInControl()) {
		SetOrientation(0.0f, 0.0f, m_fRotationCur);
	}
}

void
CPed::ClearAll()
{
	if (!IsPedInControl() && m_nPedState != PED_DEAD)
		return;
	SetPedState(PED_NONE);
	m_nMoveState = PEDMOVE_NONE;
	m_pSeekTarget = NULL;
	m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
	m_fleeFromPos = CVector2D(0.0f, 0.0f);
	m_fleeFrom = NULL;
	m_fleeTimer = 0;
	m_threatEx = NULL;
	SetUsesCollision(true);
	ClearPointGunAt();
	bIsPointingGunAt = false;
	bRenderPedInCar = true;
	bKnockedUpIntoAir = false;
	bKnockedOffBike = false;
	m_pCollidingEntity = NULL;
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline RslRGBA
MakeRGBA(uint8 r, uint8 g, uint8 b, uint8 a)
{
	RslRGBA c = { r, g, b, a };
	return c;
}

void
CPed::ProcessBuoyancy()
{
	float buoyancyLevel = 1.1f;
	static uint32 nGenerateRaindrops = 0;
	static uint32 nGenerateWaterCircles = 0;
	if (bInVehicle)
		return;
	CVector buoyancyPoint;
	CVector buoyancyImpulse;
	if (DyingOrDead())
		buoyancyLevel = 1.8f;
	if (mod_Buoyancy.ProcessBuoyancy(this, GRAVITY * m_fMass * buoyancyLevel, &buoyancyPoint, &buoyancyImpulse)) {
		bTouchingWater = true;
		CVector startPos = GetPosition();
		CEntity *entity;
		CColPoint point;
		if (CWorld::ProcessVerticalLine(
				startPos, startPos.z - 3.0f, point, entity, false, true, false, false, false, false, NULL) &&
			entity->IsVehicle() && ((CVehicle *)entity)->m_vehType == VEHICLE_TYPE_BOAT && !entity->bRenderScorched) {
			bIsInWater = false;
			return;
		}
		RslRGBA color = MakeRGBA(127.5f * (pTimeCycle->m_fCurrentAmbientRed + pTimeCycle->GetDirectionalRed() * 0.5f),
			127.5f * (pTimeCycle->m_fCurrentAmbientGreen + pTimeCycle->GetDirectionalGreen() * 0.5f),
			127.5f * (pTimeCycle->m_fCurrentAmbientBlue + pTimeCycle->GetDirectionalBlue() * 0.5f),
			CGeneral::GetRandomNumberInRange(48, 96));
		bIsInWater = true;
		ApplyMoveForce(buoyancyImpulse);
		if (bTryingToReachDryLand) {
			if (!DyingOrDead()) {
				if (buoyancyImpulse.z / m_fMass > GRAVITY * 0.4f * CTimer::GetTimeStep()) {
					bTryingToReachDryLand = false;
					CVector pos = GetPosition();
					if (PlacePedOnDryLand()) {
						if (m_fHealth > 20.0f)
							InflictDamage(NULL, WEAPONTYPE_DROWNING, 15.0f, PEDPIECE_TORSO, false);
						if (bIsInTheAir) {
							RslAnimBlendElementGroupSetBlendDeltas(
								(RslElementGroup *)m_rslObject, ASSOC_PARTIAL, -1000.0f);
							bIsInTheAir = false;
						}
						pos.z = pos.z - 0.8f;
						CParticleObject::AddObject(8, pos, CVector(0.0f, 0.0f, 0.0f), 0.0f, 50, color, true);
						m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
						SetPedState(PED_IDLE);
						return;
					}
				}
			}
		}
		float speedMult = 0.0f;
		if (buoyancyImpulse.z / m_fMass > GRAVITY * CTimer::GetTimeStep() ||
			mod_Buoyancy.m_waterlevel > GetPosition().z + 0.6f) {
			speedMult = powf(0.9f, CTimer::GetTimeStep());
			m_vecMoveSpeed *= speedMult;
			bIsStanding = false;
			bIsDrowning = true;
			InflictDamage(NULL, WEAPONTYPE_DROWNING, 3.0f * CTimer::GetTimeStep(), PEDPIECE_TORSO, 0);
		}
		if (buoyancyImpulse.z / m_fMass > GRAVITY * 0.25f * CTimer::GetTimeStep()) {
			if (speedMult == 0.0f) {
				speedMult = powf(0.9f, CTimer::GetTimeStep());
			}
			m_vecMoveSpeed.x *= speedMult;
			m_vecMoveSpeed.y *= speedMult;
			if (m_vecMoveSpeed.z < -0.1f) {
				m_vecMoveSpeed.z = -0.01f;
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_SPLASH, 0.0f);
				CVector aBitForward = GetPosition() + m_vecMoveSpeed * 2.2f;
				float level = 0.0f;
				if (CWaterLevel::GetWaterLevel(aBitForward.x, aBitForward.y, aBitForward.z, &level, false))
					aBitForward.z = level;
				CParticleObject::AddObject(8, aBitForward, CVector(0.0f, 0.0f, 0.1f), 0.0f, 200, color, true);
				nGenerateRaindrops = CTimer::GetTimeInMilliseconds() + 80;
				nGenerateWaterCircles = CTimer::GetTimeInMilliseconds() + 100;
			} else {
				if (m_vecMoveSpeed.z < -0.04f)
					m_vecMoveSpeed.z = -0.02f;
			}
		}
		if (nGenerateWaterCircles && CTimer::GetTimeInMilliseconds() >= nGenerateWaterCircles) {
			CVector pos = GetPosition();
			float level = 0.0f;
			if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &level, false))
				pos.z = level;
			if (pos.z != 0.0f) {
				nGenerateWaterCircles = 0;
				for (int i = 0; i < 4; i++) {
					CVector circlePos = pos;
					circlePos.x += CGeneral::GetRandomNumberInRange(-0.75f, 0.75f);
					circlePos.y += CGeneral::GetRandomNumberInRange(-0.75f, 0.75f);
					CParticle::AddParticle(PARTICLE_RAIN_SPLASH_BIGGROW, circlePos, CVector(0.0f, 0.0f, 0.0f), NULL,
						0.0f, color, 0, 0, 0, 0);
				}
			}
		}
		if (nGenerateRaindrops && CTimer::GetTimeInMilliseconds() >= nGenerateRaindrops) {
			RslRGBA zeroColor = MakeRGBA(0, 0, 0, 0);
			CVector pos = GetPosition();
			float level = 0.0f;
			if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &level, false))
				pos.z = level;
			if (pos.z >= 0.0f) {
				pos.z += 0.25f;
				nGenerateRaindrops = 0;
				CParticleObject::AddObject(9, pos, CVector(0.0f, 0.0f, 0.0f), 4.5f, 1500, zeroColor, true);
			}
		}
	} else
		bTouchingWater = false;
}
static float fWindShake1 = 0.2f; // 0x3D4EB4, names of these three ours
static float fWindShake2 = 0.1f; // 0x3D4EB8
static float fWindShake3 = 0.2f; // 0x3D4EBC

void
CPed::ProcessControl()
{
	CEntity *foundEnt;

	if (unk_7D8 && CTimer::GetTimeInMilliseconds() > (uint32)unk_7D4 && m_nPedState == PED_IDLE) {
		unk_144 = 1;
		unk_7D8 = 0;
	}

	if (((CTimer::GetFrameCounter() + m_randomSeed) & 31) == 0)
		PruneReferences();

	int32 alpha = CVisibilityComponents::GetElementGroupAlpha((RslElementGroup *)m_rslObject);
	if (bFadeOut) {
		alpha -= 8;
		alpha = alpha > -1 ? alpha : 0;
	} else if (alpha < 255) {
		alpha += 16;
		if (alpha > 255)
			alpha = 255;
	}
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)m_rslObject, alpha);

	bIsShooting = false;
	bDonePositionOutOfCollision = false;
	BuildPedLists();
	bIsInWater = false;
	bIsDrowning = false;
	ProcessBuoyancy();

	if (m_nPedState == PED_ARRESTED) {
		ServiceTalking();
		return;
	}

	if (m_nPedState == PED_DEAD) {
		DeadPedMakesTyresBloody();
		if (!bIsInWater) {
			uint32 timeSinceDeath = CTimer::GetTimeInMilliseconds() - m_bloodyFootprintCountOrDeathTime;
			float bloodRadius = 0.0f;
			if (timeSinceDeath >= 2000) {
				if (timeSinceDeath > 7000)
					bloodRadius = 5000.0f * 0.00015f;
				else
					bloodRadius = (timeSinceDeath - 2000) * 0.00015f;
			}

			for (uint16 i = 0; i < m_numNearPeds; i++) {
				if (m_nearPeds[i]->DyingOrDead())
					continue;
				CVector dist = m_nearPeds[i]->GetPosition() - GetPosition();
				bool inBlood = dist.MagnitudeSqr() < SQR(bloodRadius);
				if (inBlood) {
					m_nearPeds[i]->m_bloodyFootprintCountOrDeathTime = 200;
					m_nearPeds[i]->bDoBloodyFootprints = true;
					if (m_nearPeds[i]->IsPlayer() && !m_nearPeds[i]->bIsLooking &&
						m_nearPeds[i]->m_nPedState != PED_ATTACK) {
						int16 camMode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
						if (camMode != CCam::MODE_SNIPER && camMode != CCam::MODE_CAMERA &&
							camMode != CCam::MODE_ROCKETLAUNCHER && camMode != CCam::MODE_M16_1STPERSON &&
							camMode != CCam::MODE_1STPERSON && camMode != CCam::MODE_HELICANNON_1STPERSON &&
							!TheCamera.Cams[TheCamera.ActiveCam].GetWeaponFirstPersonOn()) {
							m_nearPeds[i]->SetLookFlag(this, true);
							m_nearPeds[i]->SetLookTimer(500);
						}
					}
				}
			}

			if (timeSinceDeath > 2000) {
				CVector bloodPos = GetPosition();
				timeSinceDeath -= 2000;
				if (timeSinceDeath < 5000) {
					CShadows::StoreStaticShadow((uintptr)this + 17, SHADOWTYPE_DARK, gpBloodPoolTex, &bloodPos,
						timeSinceDeath * 0.00015f, 0.0f, 0.0f, timeSinceDeath * -0.00015f, 255, 255, 0, 0, 4.0f, 1.0f,
						40.0f, false, 0.0f);
				} else if (!m_deadBleeding) {
					CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &bloodPos, 5000.0f * 0.00015f, 0.0f,
						0.0f, -5000.0f * 0.00015f, 255, 255, 0, 0, 4.0f, 40000, 1.0f);
					m_deadBleeding = true;
				}
			}
		}
		if (ServiceTalkingWhenDead())
			ServiceTalking();
		if (bIsInWater) {
			bIsStanding = false;
			bWasStanding = false;
			CPhysical::ProcessControl();
		}
		return;
	}

	bWasStanding = false;
	if (bIsStanding && !CWorld::bForceProcessControl && m_pCurrentPhysSurface &&
		m_pCurrentPhysSurface->bIsInSafePosition) {
		SetWasPostponed(true);
		return;
	}

	if (IsPedInControl() && m_nWaitState == WAITSTATE_FALSE && 0.01f * CTimer::GetTimeStep() > m_fDistanceTravelled &&
		(m_nStoredMoveState == PEDMOVE_WALK || m_nStoredMoveState == PEDMOVE_RUN ||
			m_nStoredMoveState == PEDMOVE_SPRINT)) {
		if (m_panicCounter < 50)
			m_panicCounter++;
	} else
		m_panicCounter = 0;

	if (m_fHealth <= 1.0f && m_nPedState <= PED_STATES_NO_AI && !bIsInTheAir && !bIsLanding)
		SetDie();

	bool wasPushedAlongByCar = bPushedAlongByCar;
	bPushedAlongByCar = false;
	bCollidedWithMyVehicle = false;

	if (bUsesCollision && ((m_pDamageEntity && m_fDamageImpulse > 0.0f) || (IsPlayer() && bIsStuck)) &&
		m_nPedState != PED_DIE && !GetPedAttractorManager()->IsInQueue(this, m_attractor)) {
		CEntity *collidingEnt = m_pDamageEntity;

		if (m_panicCounter == 50 && IsPedInControl()) {
			SetWaitState(WAITSTATE_STUCK, NULL);
		} else if (collidingEnt) {
			switch ((int32)collidingEnt->GetType()) {
			case ENTITY_TYPE_VEHICLE: {
				CVehicle *collidingVeh = (CVehicle *)collidingEnt;
				float collidingVehSpeedSqr = collidingVeh->m_vecMoveSpeed.MagnitudeSqr();
				int32 oldHealth = (int32)m_fHealth;
				bool playerSufferSound = false;

				if (collidingVeh == m_pMyVehicle)
					bCollidedWithMyVehicle = true;

				if (collidingVeh->GetModelIndex() == MI_AIRTRAIN && IsPlayer() && collidingVehSpeedSqr > 0.0001f) {
					DebugPrintf("Plane hitting player!\n");
					int32 dir =
						GetLocalDirection(CVector2D(-collidingVeh->GetMoveSpeed().x, -collidingVeh->GetMoveSpeed().y));
					bIsStanding = false;
					SetFall(1000, (AnimationId)(dir + ANIM_STD_HIGHIMPACT_FRONT), false);
					Say(SOUND_PED_DAMAGE);
					InflictDamage(collidingVeh, WEAPONTYPE_RAMMEDBYCAR, 75.0f, PEDPIECE_TORSO, dir);
				} else if (collidingVehSpeedSqr > SQR(0.05f)) {
					float adjustedImpulse = m_fDamageImpulse;
					if (IsPlayer() && bIsStanding) {
						float forwardVecAndDamageDirDotProd =
							DotProduct(m_vecAnimMoveDelta.y * GetForward(), m_vecDamageNormal);
						if (forwardVecAndDamageDirDotProd < 0.0f)
							adjustedImpulse = Max(0.0f, adjustedImpulse + forwardVecAndDamageDirDotProd * m_fMass);
					}
					if (adjustedImpulse > m_fMass / 20.0f)
						DMAudio.PlayOneShot(collidingVeh->m_audioEntityId, SOUND_CAR_PED_COLLISION, adjustedImpulse);

					if (IsPlayer()) {
						if (adjustedImpulse > 20.0f)
							adjustedImpulse = 20.0f;
						if (adjustedImpulse > 5.0f) {
							if (adjustedImpulse > 13.0f)
								Say(SOUND_PED_DAMAGE);
							else
								playerSufferSound = true;
						}

						// on which side of the vehicle is the player
						float angleToVehFront = collidingVeh->GetForward().Heading();
						CVector colMinVec = CModelInfo::GetColModel(collidingVeh->GetModelIndex())->boundingBox.min;
						CVector colMaxVec = CModelInfo::GetColModel(collidingVeh->GetModelIndex())->boundingBox.max;
						CVector vehColCenterDist = (colMinVec + colMaxVec) * 0.5f;
						vehColCenterDist = collidingVeh->GetMatrix() * vehColCenterDist;
						vehColCenterDist = vehColCenterDist - GetPosition();
						float angleDiff = CGeneral::LimitRadianAngle(angleToVehFront - vehColCenterDist.Heading());
						float vehTopRightHeading = Atan2(colMaxVec.x - colMinVec.x, colMaxVec.y - colMinVec.y);
						CVector vehDist = GetPosition() - collidingVeh->GetPosition();
						vehDist.Normalise();

						float speedTowardsPlayer;
						if (Abs(angleDiff) < vehTopRightHeading || Abs(angleDiff) > PI - vehTopRightHeading) {
							speedTowardsPlayer = DotProduct(vehDist, collidingVeh->m_vecMoveSpeed);
						} else if (angleDiff > 0.0f) {
							CVector left = -collidingVeh->GetRight();
							speedTowardsPlayer = DotProduct(left, collidingVeh->m_vecMoveSpeed);
							if (collidingVehSpeedSqr > SQR(0.1f) && speedTowardsPlayer < 0.1f &&
								DotProduct(collidingVeh->GetRight(), GetForward()) > 0.0f &&
								DotProduct(vehDist, collidingVeh->m_vecMoveSpeed) > 0.0f)
								SetEvasiveStep(collidingVeh, 1);
						} else {
							speedTowardsPlayer = DotProduct(collidingVeh->GetRight(), collidingVeh->m_vecMoveSpeed);
							if (collidingVehSpeedSqr > SQR(0.1f) && speedTowardsPlayer < 0.1f &&
								DotProduct(collidingVeh->GetRight(), GetForward()) < 0.0f &&
								DotProduct(vehDist, collidingVeh->m_vecMoveSpeed) > 0.0f)
								SetEvasiveStep(collidingVeh, 1);
						}

						if (speedTowardsPlayer > 0.1f) {
							debug("***** Player Hit by Car - Speed %f *****\n ", speedTowardsPlayer);
							bIsStanding = false;
							float damage = 5000.0f;
							int32 dir = GetLocalDirection(
								CVector2D(-collidingVeh->GetMoveSpeed().x, -collidingVeh->GetMoveSpeed().y));
							SetFall(1000, (AnimationId)(dir + ANIM_STD_HIGHIMPACT_FRONT), false);
							if (collidingVeh->GetModelIndex() != MI_TRAIN) {
								if (wasPushedAlongByCar)
									damage = 10.0f;
								else
									damage = 20.0f;
							}
							InflictDamage(collidingVeh, WEAPONTYPE_RAMMEDBYCAR, damage, PEDPIECE_TORSO, dir);
							if (GetPosition().z < 0.0f && collidingVeh->GetModelIndex() == MI_TRAIN)
								NailToSubwayTracks();
							Say(SOUND_PED_DAMAGE);
						} else if (m_nPedState != PED_FIGHT) {
							SetLookFlag(collidingVeh, true);
							SetLookTimer(700);
						}
					} else {
						KillPedWithCar(collidingVeh, m_fDamageImpulse);
					}
					if (m_pCollidingEntity != collidingVeh)
						bPushedAlongByCar = true;
				} else if (IsPedInControl() &&
					(!IsPlayer() || m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT ||
						m_objective == OBJECTIVE_GOTO_SEAT_ON_FOOT || m_objective == OBJECTIVE_GOTO_ATM_ON_FOOT ||
						m_objective == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT || m_objective == OBJECTIVE_GOTO_PIZZA_ON_FOOT ||
						m_objective == OBJECTIVE_GOTO_SHELTER_ON_FOOT ||
						m_objective == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT ||
						m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || m_objective == OBJECTIVE_SPRINT_TO_AREA ||
						m_objective == OBJECTIVE_RUN_TO_AREA)) {
					if (collidingVeh == m_pCurrentPhysSurface && !IsPlayer()) {
						if (Abs(m_fRotationCur - m_fRotationDest) < 0.01f && CanPedJumpThis(collidingVeh, NULL))
							SetJump();
					} else if (!bVehEnterDoorIsBlocked) {
						if (collidingVeh->GetStatus() == STATUS_PLAYER && CharCreatedBy != MISSION_CHAR) {
							if (CTimer::GetTimeInMilliseconds() <
									CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer &&
								m_nPedStateTimer < CTimer::GetTimeInMilliseconds()) {
								if (m_fleeFrom != collidingVeh) {
									SetFlee(collidingVeh, 4000);
									bUsePedNodeSeek = false;
									SetMoveState(PEDMOVE_WALK);
								}
							} else if (m_nPedState == PED_SEEK_CAR) {
								SetDirectionToWalkAroundObject(collidingVeh);
								CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer = m_nPedStateTimer;
							} else
								SetDirectionToWalkAroundVehicle(collidingVeh);
						} else if (m_nPedState != PED_SEEK_CAR) {
							SetDirectionToWalkAroundVehicle(collidingVeh);
						} else {
							SetDirectionToWalkAroundObject(collidingVeh);
							CWorld::Players[CWorld::PlayerInFocus].m_nLastBumpPlayerCarTimer = m_nPedStateTimer;
						}
					}
				} else if (IsPlayer() && !bIsInTheAir) {
					bool hasDriver = collidingVeh->pDriver != NULL;
					if (IsPedInControl() && ((CPlayerPed *)this)->m_fMoveSpeed == 0.0f && !bIsLooking &&
						CTimer::GetTimeInMilliseconds() > m_lookTimer && hasDriver) {
						((CPlayerPed *)this)->AnnoyPlayerPed(false);
						SetLookFlag(collidingVeh, true);
						SetLookTimer(1300);
						if (GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED ||
							GetWeaponSlot(GetWeapon()->m_eWeaponType) == 3 ||
							GetWeaponSlot(GetWeapon()->m_eWeaponType) == 5 ||
							GetWeaponSlot(GetWeapon()->m_eWeaponType) == 1)
							bShakeFist = true;
					} else {
						SetLookFlag(collidingVeh, true);
						SetLookTimer(500);
					}
				}

				if ((int32)m_fHealth < oldHealth && playerSufferSound)
					Say(SOUND_PED_HIT);
				break;
			}
			case ENTITY_TYPE_PED:
				CollideWithPed((CPed *)collidingEnt);
				if (((CPed *)collidingEnt)->IsPlayer()) {
					CPlayerPed *player = (CPlayerPed *)collidingEnt;
					Say(SOUND_PED_PED_COLLISION);
					if (m_nMoveState > PEDMOVE_STILL && player->IsPedInControl() && player->m_fMoveSpeed < 1.0f &&
						!player->bIsLooking && CTimer::GetTimeInMilliseconds() > player->m_lookTimer) {
						player->AnnoyPlayerPed(false);
						player->SetLookFlag(this, true);
						player->SetLookTimer(1300);
						// the slots of the weapon of this ped, not of the player
						if (player->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED ||
							player->GetWeaponSlot(GetWeapon()->m_eWeaponType) == 3 ||
							player->GetWeaponSlot(GetWeapon()->m_eWeaponType) == 5 ||
							player->GetWeaponSlot(GetWeapon()->m_eWeaponType) == 1)
							player->bShakeFist = true;
					}
				}
				break;
			case ENTITY_TYPE_BUILDING:
			case ENTITY_TYPE_OBJECT: {
				if ((collidingEnt->IsObject() &&
						((CObject *)collidingEnt)->m_nSpecialCollisionResponseCases != COLLRESPONSE_FENCEPART) ||
					(CModelInfo::GetColModel(collidingEnt->GetModelIndex())->boundingBox.GetMax().x < 3.0f &&
						CModelInfo::GetColModel(collidingEnt->GetModelIndex())->boundingBox.GetMax().y < 3.0f)) {
					if (!IsPlayer()) {
						SetDirectionToWalkAroundObject(collidingEnt);
						break;
					}
				}
				if (IsPlayer()) {
					bHitSomethingLastFrame = true;
					break;
				}

				float angleToFaceWhenHit = CGeneral::GetRadianAngleBetweenPoints(GetPosition().x, GetPosition().y,
					GetPosition().x + m_vecDamageNormal.x, GetPosition().y + m_vecDamageNormal.y);
				float neededTurn = Abs(m_fRotationCur - angleToFaceWhenHit);
				if (neededTurn > PI)
					neededTurn = TWOPI - neededTurn;
				float oldDestRot = CGeneral::LimitRadianAngle(m_fRotationDest);

				if (m_nPedState != PED_FOLLOW_PATH) {
					if (m_pedInObjective &&
						(m_objective == OBJECTIVE_GOTO_CHAR_ON_FOOT || m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT)) {
						if (m_pedInObjective->IsPlayer() && (neededTurn < DEGTORAD(20.0f) || m_panicCounter > 10)) {
							if (CanPedJumpThis(collidingEnt, &m_vecDamageNormal)) {
								SetJump();
							} else if (m_vecDamageNormal.z > 0.5f) {
								// nothing: a slope
							} else {
								if (m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT) {
									SetWaitState(WAITSTATE_PLAYANIM_TAXI, NULL);
									m_headingRate = 0.0f;
									SetLookFlag(m_pedInObjective, true);
									SetLookTimer(3000);
									Say(SOUND_PED_TAXI_CALL);
								} else {
									if (m_nPedType == PEDTYPE_COP && m_nWaitState != WAITSTATE_LOOK_ABOUT)
										((CCopPed *)this)->field_624++;
									SetWaitState(WAITSTATE_LOOK_ABOUT, NULL);
								}
							}
						} else {
							if (m_pLookTarget)
								m_pLookTarget->CleanUpOldReference(&m_pLookTarget);
							m_pLookTarget = m_pedInObjective;
							m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
							TurnBody();
						}
					} else {
						if (m_nPedType != PEDTYPE_COP && neededTurn < DEGTORAD(15.0f) &&
							m_nWaitState == WAITSTATE_FALSE &&
							(m_nStoredMoveState == PEDMOVE_RUN || m_nStoredMoveState == PEDMOVE_SPRINT) &&
							m_vecDamageNormal.z < 0.3f) {
							CAnimBlendAssociation *runAssoc =
								RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUN);
							if (!runAssoc)
								runAssoc = RslAnimBlendElementGroupGetAssociation(
									(RslElementGroup *)m_rslObject, ANIM_STD_RUNFAST);
							if (runAssoc && runAssoc->blendAmount > 0.9f && runAssoc->IsRunning())
								SetWaitState(WAITSTATE_HITWALL, NULL);
						}

						if (m_nPedState == PED_FLEE_POS) {
							CVector2D fleePos;
							fleePos = collidingEnt->GetPosition().To2D();
							uint32 oldFleeTimer = m_fleeTimer;
							SetFlee(fleePos, 5000);
							if (oldFleeTimer != m_fleeTimer)
								m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 500;
						} else if (m_nPedState == PED_FLEE_ENTITY &&
							(neededTurn < DEGTORAD(25.0f) || m_panicCounter > 10)) {
							m_collidingThingTimer = CTimer::GetTimeInMilliseconds() + 2500;
							m_collidingEntityWhileFleeing = collidingEnt;
							m_collidingEntityWhileFleeing->RegisterReference(
								(CEntity **)&m_collidingEntityWhileFleeing);
							if (m_nWaitState != WAITSTATE_HITWALL)
								SetWaitState(WAITSTATE_TURN180, NULL);
							m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 5000;
							Flee();
						} else if (neededTurn < DEGTORAD(60.0f)) {
							CVector2D nodePos = CVector2D(CVector(0.0f, 0.0f, 0.0f));
							int32 closestNodeId = gpThePaths->FindNodeClosestToCoors(
								GetPosition() + 4.0f * CVector(m_vecDamageNormal.x, m_vecDamageNormal.y, 0.0f),
								PATH_PED, 100.0f, false, false, false, false);

							float angleToFace;
							if (m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT ||
								m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS) {
								// half way to the direction away from the wall
								angleToFace = CGeneral::GetRadianAngleBetweenPoints(
									m_vecDamageNormal.x, m_vecDamageNormal.y, 0.0f, 0.0f);
								if (angleToFace < m_fRotationCur)
									angleToFace += TWOPI;
								angleToFace -= m_fRotationCur;
								if (angleToFace > PI) {
									angleToFace = m_fRotationCur - (TWOPI - angleToFace) * 0.5f;
									m_fRotationCur -= DEGTORAD(m_pedStats->m_headingChangeRate) * 2.0f;
								} else {
									angleToFace = m_fRotationCur + angleToFace * 0.5f;
									m_fRotationCur += DEGTORAD(m_pedStats->m_headingChangeRate) * 2.0f;
								}
								m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 200;
								if (m_nPedType == PEDTYPE_COP && m_pedInObjective) {
									float angleToCriminal =
										CGeneral::GetRadianAngleBetweenPoints(m_pedInObjective->GetPosition().x,
											m_pedInObjective->GetPosition().y, GetPosition().x, GetPosition().y);
									angleToCriminal = CGeneral::LimitRadianAngle(angleToCriminal);
									angleToFace = CGeneral::LimitRadianAngle(angleToFace);
									if (angleToCriminal < angleToFace)
										angleToCriminal += TWOPI;
									angleToCriminal -= angleToFace;
									if (angleToCriminal > DEGTORAD(150.0f) && angleToCriminal < DEGTORAD(210.0f))
										((CCopPed *)this)->m_bStopAndShootDisabledZone = true;
								}
							} else if (m_nPedState == PED_SEEK_POS || m_nPedState == PED_SEEK_CAR) {
								CVector2D distToNode, distToSeekPos;
								nodePos = CVector2D(gpThePaths->m_pathNodes[closestNodeId].GetPosition());
								angleToFace = CGeneral::GetRadianAngleBetweenPoints(
									nodePos.x, nodePos.y, GetPosition().x, GetPosition().y);
								distToNode = nodePos - GetPosition().To2D();
								distToSeekPos = m_vecSeekPos.To2D() - GetPosition().To2D();
								if (DotProduct2D(distToNode, distToSeekPos) < 0.0f) {
									m_fRotationCur = m_fRotationDest;
									break;
								}
							} else if (m_nPedState == PED_WANDER_PATH) {
								m_pNextPathNode = &gpThePaths->m_pathNodes[closestNodeId];
								nodePos = CVector2D(
									CPathFind::TakeWidthIntoAccountForWandering(m_pNextPathNode, m_randomSeed));
								angleToFace = CGeneral::GetRadianAngleBetweenPoints(
									nodePos.x, nodePos.y, GetPosition().x, GetPosition().y);
							} else if (m_nPedState == PED_FOLLOW_PATH) {
								nodePos.Set(m_pathNodesToGo[m_nCurPathNodeId]->GetPosition());
								angleToFace = CGeneral::GetRadianAngleBetweenPoints(
									nodePos.x, nodePos.y, GetPosition().x, GetPosition().y);
							} else {
								CVector2D node;
								gpThePaths->m_pathNodes[closestNodeId].GetPosition2D(node);
								if (node != nodePos) {
									nodePos = node;
								} else {
									// no node: away from the wall, a little at random
									CVector awayFromWall = GetPosition() + 3.0f * m_vecDamageNormal +
										CVector((CGeneral::GetRandomNumber() & 511) * 0.004f - 1.0f,
											(CGeneral::GetRandomNumber() & 511) * 0.004f - 1.0f, 0.0f);
									nodePos.Set(awayFromWall);
								}
								angleToFace = CGeneral::GetRadianAngleBetweenPoints(
									nodePos.x, nodePos.y, GetPosition().x, GetPosition().y);
								if (m_nPedState != PED_FOLLOW_PATH)
									m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 500;
							}

							m_fRotationDest = CGeneral::LimitRadianAngle(angleToFace);
							if (m_fRotationDest > m_fRotationCur + PI)
								m_fRotationDest -= TWOPI;
							else if (m_fRotationDest < m_fRotationCur - PI)
								m_fRotationDest += TWOPI;

							if (oldDestRot == m_fRotationDest && CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {
								m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 200;
								m_fRotationDest += HALFPI;
							}
						}
					}
					if (m_nPedState != PED_WANDER_PATH && m_nPedState != PED_FLEE_ENTITY)
						m_pNextPathNode = NULL;
				} else if (DotProduct(m_vecDamageNormal, GetForward()) < -0.866f &&
					CanPedJumpThis(collidingEnt, &m_vecDamageNormal)) {
					SetJump();
				}
				bHitSomethingLastFrame = true;
				break;
			}
			}
		}

		CVector forceDir;
		CColPoint foundCol;
		CVector posToCheck;
		CColPoint foundCol2;
		// shared by all branches below: heights over the ground, walking direction, ground height (the registers of the
		// original show it; names ours)
		float value1, value2;
		if (!bIsInTheAir && m_nPedState != PED_JUMP && m_fDamageImpulse > 0.0f) {
			forceDir = m_vecDamageNormal;
			forceDir.z = 0.0f;
			if (bIsStanding)
				forceDir *= 4.0f;
			else
				forceDir *= 0.5f;
			ApplyMoveForce(forceDir);
		}

		if ((bIsInTheAir && GetPedState() != PED_DIE && GetPedState() != PED_DEAD) ||
			(!bIsStanding && !bWasStanding && m_nPedState == PED_FALL)) {
			value1 = 0.0f;
			foundEnt = NULL;
			if (m_nPedStateTimer <= 0 || m_nPedStateTimer > 1000) {
				m_nPedStateTimer = 0;
				m_vecHitLastPos = GetPosition();
				forceDir = CVector(0.0f, 0.0f, 0.0f);
			} else {
				forceDir = GetPosition() - m_vecHitLastPos;
			}
			m_nPedStateTimer++;

			// has hardly moved for some time
			bool isStuck = (m_nPedStateTimer > 50.0f / (4.0f * Max(0.5f, CTimer::GetTimeStep())) &&
							   forceDir.MagnitudeSqr() < m_nPedStateTimer * 0.01f) ||
				(m_nCollisionRecords > 1 && m_nPedStateTimer > 50.0f / (2.0f * Max(0.5f, CTimer::GetTimeStep())) &&
					Abs(forceDir.z) < m_nPedStateTimer * 0.004f);

			if (isStuck) {
				if (((m_randomSeed + 3 + CTimer::GetFrameCounter()) % 8) == 0) {
					value1 = 1.0f;
					value2 = 1.04f;
					posToCheck = CVector(px, py, pz + value1);
					if (CWorld::ProcessVerticalLine(
							posToCheck, pz - value2, foundCol, foundEnt, true, true, false, true, false, false, NULL)) {
						if (!bHeadStuckInCollision || foundCol.GetPoint().z + value2 < pz) {
							GetMatrix().pz = foundCol.GetPoint().z + value2;
							GetMatrix().UpdateRW();
							if (bHeadStuckInCollision)
								bHeadStuckInCollision = false;
						}
						SetLanding();
						SetIsStanding(true);
					}
				} else if (IsPlayer() && m_nPedState != PED_JUMP && CPad::GetPad(0)->JumpJustDown()) {
					value1 = CPad::GetPad(0)->GetPedWalkLeftRight();
					value2 = CPad::GetPad(0)->GetPedWalkUpDown();
					if (Abs(value1) > 0.0f || Abs(value2) > 0.0f) {
						m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -value1, value2);
						m_fRotationDest =
							(m_fRotationDest -= TheCamera.Orientation, CGeneral::LimitRadianAngle(m_fRotationDest));
						m_fRotationCur = m_fRotationDest;
						SetOrientation(0.0f, 0.0f, m_fRotationCur);
					}
					SetJump();
					m_nPedStateTimer = 0;
					m_vecHitLastPos = GetPosition();
					forceDir = CVector(0.0f, 0.0f, 0.0f);
				} else if (IsPlayer()) {
					value1 = CPad::GetPad(0)->GetPedWalkLeftRight();
					value2 = CPad::GetPad(0)->GetPedWalkUpDown();
					if (Abs(value1) > 0.0f || Abs(value2) > 0.0f) {
						m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -value1, value2);
						m_fRotationDest =
							(m_fRotationDest -= TheCamera.Orientation, CGeneral::LimitRadianAngle(m_fRotationDest));
						m_fRotationCur = m_fRotationDest;
						SetOrientation(0.0f, 0.0f, m_fRotationCur);
					}
					CAnimBlendAssociation *jumpAssoc =
						RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_JUMP_GLIDE);
					if (!jumpAssoc)
						jumpAssoc =
							RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_GLIDE);
					if (jumpAssoc) {
						jumpAssoc->blendDelta = -3.0f;
						jumpAssoc->flags |= ASSOC_DELETEFADEDOUT;
					}
					if (m_nPedState == PED_JUMP)
						m_nPedState = PED_IDLE;
				} else {
					CAnimBlendAssociation *jumpAssoc =
						RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_JUMP_GLIDE);
					if (!jumpAssoc)
						jumpAssoc =
							RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_GLIDE);
					if (jumpAssoc) {
						jumpAssoc->blendDelta = -3.0f;
						jumpAssoc->flags |= ASSOC_DELETEFADEDOUT;
					}
				}
			} else {
				bool isStuckAtBuilding = m_nCollisionRecords == 1 && m_aCollisionRecords[0] &&
					m_aCollisionRecords[0]->IsBuilding() &&
					m_nPedStateTimer > 50.0f / (2.0f * Max(0.5f, CTimer::GetTimeStep())) &&
					Abs(forceDir.z) < m_nPedStateTimer * 0.004f;

				if (isStuckAtBuilding) {
					posToCheck.x = -forceDir.y;
					posToCheck.y = forceDir.x;
					posToCheck.z = 1.0f;
					posToCheck.Normalise();

					// the ground on both sides
					float groundZ2;
					if (CWorld::ProcessVerticalLine(GetPosition() + posToCheck, -20.0f, foundCol, foundEnt, true, false,
							false, false, false, false, NULL))
						value1 = foundCol.GetPoint().z;
					else
						value1 = 500.0f;
					if (CWorld::ProcessVerticalLine(GetPosition() - posToCheck, -20.0f, foundCol2, foundEnt, true,
							false, false, false, false, false, NULL))
						groundZ2 = foundCol2.GetPoint().z;
					else
						groundZ2 = 501.0f;

					int16 sideToLand = 0;
					if ((GetPosition().z - 1.04f < value1 && groundZ2 < 500.0f) ||
						(GetPosition().z - 1.04f < value1 && GetPosition().z - 1.04f < groundZ2))
						sideToLand = 1;
					else if (GetPosition().z - 1.04f < groundZ2 && value1 < 499.0f)
						sideToLand = 2;

					if (sideToLand > 0 && !bHeadStuckInCollision) {
						if (sideToLand == 2)
							GetMatrix().GetPosition() = foundCol2.GetPoint();
						else
							GetMatrix().GetPosition() = foundCol.GetPoint();
						GetMatrix().pz += 1.04f;
						GetMatrix().UpdateRW();
						SetLanding();
						SetIsStanding(true);
					}

					if (value1 < groundZ2)
						posToCheck = -posToCheck;
					posToCheck.z = 1.0f;
					ApplyMoveForce(4.0f * posToCheck);
					GetMatrix().SetTranslateOnly(GetPosition() + 0.25f * posToCheck);
					m_fRotationCur = CGeneral::GetRadianAngleBetweenPoints(posToCheck.x, posToCheck.y, 0.0f, 0.0f);
					m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
					m_fRotationDest = m_fRotationCur;
					SetOrientation(0.0f, 0.0f, m_fRotationCur);
					if (m_nPedState != PED_FALL && !bIsPedDieAnimPlaying)
						SetFall(1000, ANIM_STD_HIGHIMPACT_BACK, true);
					bIsInTheAir = false;
				} else if (m_vecDamageNormal.z > 0.4f) {
					if (m_nPedState == PED_JUMP) {
						if (m_nWaitTimer > 2000)
							m_nWaitTimer = 0;
						else if (m_nWaitTimer < 1000)
							m_nWaitTimer += CTimer::GetTimeStepInMilliseconds();
					}
					forceDir = m_vecDamageNormal;
					forceDir.z = 0.0f;
					if (Abs(forceDir.x) + Abs(forceDir.y) > 0.0f) {
						forceDir.Normalise();
						if (m_nPedState == PED_JUMP && m_nWaitTimer < 300)
							ApplyMoveForce(-4.0f * forceDir);
						else
							ApplyMoveForce(2.0f * forceDir);
					}
				}
			}
		} else if (m_nPedStateTimer < 1001) {
			m_nPedStateTimer = 0;
		}
	} else {
		bHitSomethingLastFrame = false;
		if (m_nPedStateTimer < 1001) {
			if (m_nPedStateTimer >= 501 || !bIsInTheAir)
				m_nPedStateTimer = 0;
			else if (m_nPedStateTimer)
				m_nPedStateTimer--;
		}
	}

	if (bIsDucking)
		Duck();

	if (bStartWanderPathOnFoot) {
		if (IsPedInControl()) {
			ClearAll();
			SetWanderPath(m_nPathDir);
			bStartWanderPathOnFoot = false;
		} else if (m_nPedState == PED_DRIVING) {
			bWanderPathAfterExitingCar = true;
			SetObjective(OBJECTIVE_LEAVE_CAR, m_pMyVehicle);
			bStartWanderPathOnFoot = false;
		}
	}

	if (!bIsStanding && m_vecMoveSpeed.z > 0.25f)
		m_vecMoveSpeed = Pow(0.95f, CTimer::GetTimeStep()) * m_vecMoveSpeed;

	if (!IsPlayer() && bIsStanding && m_vecMoveSpeed.x == 0.0f && m_vecMoveSpeed.y == 0.0f &&
		m_vecMoveSpeed.z == 0.0f && (GetMoveState() == PEDMOVE_STILL || GetMoveState() == PEDMOVE_NONE) &&
		m_vecAnimMoveDelta.x == 0.0f && m_vecAnimMoveDelta.y == 0.0f && GetPedState() != PED_JUMP && !bIsInTheAir &&
		!m_pCurrentPhysSurface) {
		bHasContacted = false;
		bIsInSafePosition = false;
		bWasPostponed = false;
		bHasHitWall = false;
		m_nCollisionRecords = 0;
		bHasCollided = false;
		m_nDamagePieceType = 0;
		m_fDamageImpulse = 0.0f;
		m_pDamageEntity = NULL;
		m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
		m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
	} else {
		CPhysical::ProcessControl();
	}

	if (m_nPedState == PED_DIE && !bIsPedDieAnimPlaying) {
		if ((bIsStanding && (!m_pCurrentPhysSurface || IsPlayer() || m_pCurrentPhysSurface->bInfiniteMass)) ||
			bIsInWater || !bUsesCollision)
			SetDead();
		m_pCurrentPhysSurface = NULL;
		return;
	}

	RequestDelayedWeapon();
	PlayFootSteps();
	if (m_nPedState != PED_DEAD) {
		CalculateNewVelocity();
		CalculateNewOrientation();
	}
	UpdatePosition();
	if (IsPedInControl() && !bIsStanding && !m_pDamageEntity) {
		if (m_attachedTo) {
			bIsInTheAir = false;
		} else if (CheckIfInTheAir()) {
			SetInTheAir();
			bHeadStuckInCollision = false;
		}
	}
	ProcessObjective();
	m_pedIK.ClearFlag(0xF8);

	if (bIsAimingGun)
		AimGun();
	else if (bIsRestoringGun)
		RestoreGunPosition();

	if (bIsLooking)
		MoveHeadToLook();
	else if (bIsRestoringLook)
		RestoreHeadPosition();

	if (bIsInTheAir)
		InTheAir();

	if (bUpdateAnimHeading && m_nPedState != PED_GETUP && m_nPedState != PED_FALL) {
		m_fRotationCur -= HALFPI;
		m_fRotationDest = m_fRotationCur;
		bUpdateAnimHeading = false;
	}

	if (m_nWaitState != WAITSTATE_FALSE)
		Wait();

	switch (m_nPedState) {
	case PED_HANDS_UP:
		if (m_pedStats->m_flags & STAT_GUN_PANIC) {
			if (!RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_HANDSCOWER)) {
				CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HANDSCOWER);
				Say(SOUND_PED_HANDS_COWER);
			}
		} else if (!RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_HANDSUP)) {
			CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HANDSUP);
			Say(SOUND_PED_HANDS_UP);
		}
		break;
	case PED_GETUP: SetGetUp(); break;
	case PED_SEEK_IN_BOAT: SeekBoatPosition(); break;
	case PED_DRIVING:
		if (!m_pMyVehicle) {
			bInVehicle = false;
			FlagToDestroyWhenNextProcessed();
			return;
		}
		if (m_pMyVehicle->pDriver == this) {
			DriveVehicle();
			if (!m_pMyVehicle)
				return;
		} else {
			LookForSexyPeds();
			LookForSexyCars();
		}
		if (!IsPlayer() && m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT &&
			FindPlayerPed()->m_pCurrentPhysSurface == m_pMyVehicle &&
			(CharCreatedBy != MISSION_CHAR || !bIsPlayerFriend))
			SetObjective(OBJECTIVE_KILL_CHAR_ON_BOAT, FindPlayerPed());
		break;
	case PED_SEEK_CAR: SeekCar(); break;
	case PED_ENTER_TRAIN: EnterTrain(); break;
	case PED_EXIT_TRAIN: ExitTrain(); break;
	case PED_FLEE_ENTITY:
		if (m_fleeFrom) {
			if (CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {
				ms_vec2DFleePosition = m_fleeFrom->GetPosition().To2D();
				Flee();
			}
		} else {
			bMakeFleeScream = false;
			SetIdle();
		}
		break;
	case PED_FLEE_POS:
		ms_vec2DFleePosition = m_fleeFromPos;
		Flee();
		break;
	case PED_DIE: Die(); break;
	case PED_ATTACK: Attack(); break;
	case PED_FIGHT: Fight(); break;
	case PED_AIM_GUN:
		if (m_pPointGunAt && m_pPointGunAt->IsPed() && ((CPed *)m_pPointGunAt)->CanSeeEntity(this, DEGTORAD(120.0f)))
			((CPed *)m_pPointGunAt)->ReactToPointGun(this);
		PointGunAt();
		break;
	case PED_CHAT: Chat(); break;
	case PED_IDLE: Idle(); break;
	case PED_LOOK_ENTITY:
	case PED_LOOK_HEADING: Look(); break;
	case PED_FALL: Fall(); break;
	case 64: // a state after PED_DEPLOY_STINGER, not in Vice City
		unk_312B88(); // empty in the original
		return;
	case PED_PAUSE: Pause(); break;
	case PED_WANDER_PATH: WanderPath(); break;
	case PED_FOLLOW_PATH: FollowPath(); break;
	case PED_BUY_ICECREAM: BuyIceCream(); break;
	case PED_INVESTIGATE: InvestigateEvent(); break;
	case PED_ANSWER_MOBILE: AnswerMobile(); break;
	case PED_ON_FIRE:
		if (IsPlayer())
			break;
		if (CTimer::GetTimeInMilliseconds() > m_fleeTimer) {
			if (m_pFire)
				m_pFire->Extinguish();
		} else if (m_pFire) {
			if (m_fleeFrom)
				ms_vec2DFleePosition = m_fleeFrom->GetPosition().To2D();
			else
				ms_vec2DFleePosition = m_fleeFromPos;
			Flee();
		} else {
			m_nLastPedState = PED_NONE;
			SetWanderPath(0);
			SetWaitState(WAITSTATE_FINISH_FLEE, NULL);
		}
		break;
	}
	SetMoveAnim();

	if (bPedIsBleeding || m_bleedCounter != 0) {
		if (m_bleedCounter != 0)
			m_bleedCounter--;
		if (!(CTimer::GetFrameCounter() & 7)) {
			CVector cameraDist = GetPosition() - TheCamera.GetPosition();
			if (cameraDist.MagnitudeSqr() < SQR(50.0f)) {
				float length = (CGeneral::GetRandomNumber() & 127) * 0.0015f + 0.15f;
				CVector bloodPos;
				bloodPos.x = px + ((CGeneral::GetRandomNumber() & 127) - 64) * 0.007f;
				bloodPos.y = py + ((CGeneral::GetRandomNumber() & 127) - 64) * 0.007f;
				bloodPos.z = pz + 1.0f;
				CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &bloodPos, length, 0.0f, 0.0f, -length,
					255, 255, 0, 0, 4.0f, (CGeneral::GetRandomNumber() & 4095) + 2000, 1.0f);
			}
		}
	}

	ServiceTalking();
	if (bInVehicle && !m_pMyVehicle)
		bInVehicle = false;

	if (bHeldHostageInCar && m_pMyVehicle && m_pMyVehicle->pDriver && m_pMyVehicle->pDriver->IsPlayer() &&
		m_pMyVehicle->PedsShouldScreamOnDisembarking() && !bUnk198_52) {
		bUnk198_52 = true; // has screamed
		Say(SOUND_PED_FLEE_SPRINT);
	}

	if (m_delayedSoundID >= 0 && CTimer::GetTimeInMilliseconds() > m_delayedSoundTimer) {
		Say(m_delayedSoundID);
		m_delayedSoundID = -1;
		m_delayedSoundTimer = 0;
	}

	if (bFannyMagnetCheat && m_nPedType == PEDTYPE_CIVMALE && !m_leader) // 1dae1c: 4
		SetLeader(FindPlayerPed());

	if (!IsPlayer() && GetWeapon()->m_eWeaponType == WEAPONTYPE_CHAINSAW && m_nPedState != PED_ATTACK && !bInVehicle)
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_CHAINSAW_IDLE, 0.0f);
}

int32
CPed::ProcessEntityCollision(CEntity *collidingEnt, CColPoint *collidingPoints)
{
	bool collidedWithBoat = false;
	bool belowTorsoCollided = false;
	float gravityEffect = -0.15f * CTimer::GetTimeStep();
	CColPoint intersectionPoint;
	if (!bUsesCollision && !bJustCheckCollision)
		return 0;
	if (collidingEnt->IsVehicle() && ((CVehicle *)collidingEnt)->m_vehType == VEHICLE_TYPE_BOAT)
		collidedWithBoat = true;
	// ofc we're not vehicle
	if (!m_bIsVehicleBeingShifted && !bSkipLineCol && !collidingEnt->IsPed()) {
		if (!bCollisionProcessed) {
			m_pCurrentPhysSurface = NULL;
			if (bIsStanding) {
				SetIsStanding(false);
				SetWasStanding(true);
			}
			SetCollisionProcessed(true);
			m_fCollisionSpeed += m_vecMoveSpeed.Magnitude2D() * CTimer::GetTimeStep();
			bStillOnValidPoly = false;
			if (!IsPlayer() &&
				(m_fCollisionSpeed < 1.0f || (m_fCollisionSpeed < 2.0f && m_nPedState == PED_WANDER_PATH))) {
				CVector pos(px, py, pz);
				float potentialGroundZ = pz - FEET_OFFSET;
				if (bWasStanding) {
					pos.z += -0.25f;
				}
				if (CCollision::IsStoredPolyStillValidVerticalLine(
						pos, potentialGroundZ, intersectionPoint, &m_collPoly)) {
					bStillOnValidPoly = true;
					if (!bHeadStuckInCollision || FEET_OFFSET + intersectionPoint.point.z < pz) {
						pz = FEET_OFFSET + intersectionPoint.point.z;
						if (bHeadStuckInCollision)
							bHeadStuckInCollision = false;
					}
					m_vecMoveSpeed.z = 0.0f;
					SetIsStanding(true);
				} else {
					m_collPoly.valid = false;
					m_fCollisionSpeed = 0.0f;
					bHitSteepSlope = false;
				}
			} else {
				m_collPoly.valid = false;
				m_fCollisionSpeed = 0.0f;
				bHitSteepSlope = false;
			}
		}
		if (!bStillOnValidPoly) {
			CVector potentialCenter(px, py, pz - 0.52f);
			// 0.52f should be a ped's approx. radius
			float totalRadiusWhenCollided = collidingEnt->GetBoundRadius() + 0.52f - gravityEffect;
			if (bWasStanding) {
				if (collidedWithBoat) {
					potentialCenter.z += 2.0f * gravityEffect;
					totalRadiusWhenCollided += Abs(gravityEffect);
				} else {
					potentialCenter.z += gravityEffect;
				}
			}
			if ((potentialCenter - collidingEnt->GetBoundCentre()).MagnitudeSqr() < sq(totalRadiusWhenCollided)) {
				CColLine ourLine;
				ourLine.p0.x = px;
				ourLine.p0.y = py;
				ourLine.p0.z = pz;
				ourLine.p1.x = px;
				ourLine.p1.y = py;
				ourLine.p1.z = pz - FEET_OFFSET;
				if (bWasStanding) {
					ourLine.p1.z = ourLine.p1.z + gravityEffect;
					ourLine.p0.z = ourLine.p0.z + -0.25f;
				}
				float minDist = 1.0f;
				belowTorsoCollided = CCollision::ProcessVerticalLine(ourLine, collidingEnt->GetMatrix(),
					*CModelInfo::GetColModel(collidingEnt->GetModelIndex()), intersectionPoint, minDist, false, false,
					&m_collPoly);
				if (collidedWithBoat && bWasStanding && !belowTorsoCollided) {
					ourLine.p0.z = ourLine.p1.z;
					ourLine.p1.z = ourLine.p1.z + gravityEffect;
					belowTorsoCollided = CCollision::ProcessVerticalLine(ourLine, collidingEnt->GetMatrix(),
						*CModelInfo::GetColModel(collidingEnt->GetModelIndex()), intersectionPoint, minDist, false,
						false, &m_collPoly);
				}
				if (belowTorsoCollided) {
					if (!bIsStanding || FEET_OFFSET + intersectionPoint.point.z > pz ||
						collidedWithBoat && 3.12f + intersectionPoint.point.z > pz) {
						if (collidingEnt->IsVehicle() || collidingEnt->IsObject()) {
							m_pCurrentPhysSurface = (CPhysical *)collidingEnt;
							collidingEnt->RegisterReference((CEntity **)&m_pCurrentPhysSurface);
							m_vecOffsetFromPhysSurface = intersectionPoint.point - collidingEnt->GetPosition();
							m_pCurSurface = collidingEnt;
							collidingEnt->RegisterReference((CEntity **)&m_pCurSurface);
							m_collPoly.valid = false;
							if (collidingEnt->IsVehicle() &&
								((CVehicle *)collidingEnt)->m_vehType == VEHICLE_TYPE_BOAT) {
								bOnBoat = true;
							} else {
								bOnBoat = false;
							}
						} else {
							m_pCurSurface = collidingEnt;
							collidingEnt->RegisterReference((CEntity **)&m_pCurSurface);
							bTryingToReachDryLand = false;
							bOnBoat = false;
						}
						if (!bHeadStuckInCollision || FEET_OFFSET + intersectionPoint.point.z < pz) {
							pz = FEET_OFFSET + intersectionPoint.point.z;
							if (bHeadStuckInCollision)
								bHeadStuckInCollision = false;
						}
						m_nSurfaceTouched = intersectionPoint.GetSurfaceB();
						if (m_nSurfaceTouched == SURFACE_STEEP_CLIFF) {
							bHitSteepSlope = true;
							m_vecDamageNormal = intersectionPoint.GetNormal();
						}
					}
					float speed, damage;
					CAnimBlendAssociation *fallAnim =
						RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL);
					if (!bWasStanding &&
						(((damage = speed = Sqrt(m_vecMoveSpeed.MagnitudeSqr2D())) > 0.66f && !bPushedAlongByCar) ||
							(m_vecMoveSpeed.z < -0.25f)) &&
						m_pCollidingEntity != collidingEnt) {
						float damage2 = 100.0f * Max(0.0f, speed - 0.25f);
						damage = damage2;
						if (m_vecMoveSpeed.z < -0.25f)
							damage += (-0.25f - m_vecMoveSpeed.z) * 300.0f;
						uint8 dir = 2; // from backward
						if (m_vecMoveSpeed.x > 0.01f || m_vecMoveSpeed.x < -0.01f || m_vecMoveSpeed.y > 0.01f ||
							m_vecMoveSpeed.y < -0.01f) {
							CVector2D offset = -m_vecMoveSpeed;
							dir = GetLocalDirection(offset);
						}
						if (CSurfaceTable::IsSoftLanding(intersectionPoint.surfaceB.type))
							damage *= 0.5f;
						InflictDamage(collidingEnt, WEAPONTYPE_FALL, damage, PEDPIECE_TORSO, dir);
						if (IsPlayer() && damage2 > 5.0f) {
							Say(SOUND_PED_LAND);
							DMAudio.PlayOneShot(m_audioEntityId, (eSound)36, 1.0f);
						}
					} else if (!bWasStanding && fallAnim && -0.016f * CTimer::GetTimeStep() > m_vecMoveSpeed.z) {
						InflictDamage(collidingEnt, WEAPONTYPE_FALL, 15.0f, PEDPIECE_TORSO, 2);
					}
					m_vecMoveSpeed.z = 0.0f;
					SetIsStanding(true);
				} else {
					bOnBoat = false;
				}
			}
		}
	}
	int ourCollidedSpheres =
		CCollision::ProcessColModels(GetMatrix(), *CModelInfo::GetColModel(GetModelIndex()), collidingEnt->GetMatrix(),
			*CModelInfo::GetColModel(collidingEnt->GetModelIndex()), collidingPoints, NULL, NULL);
	if (ourCollidedSpheres > 0 || belowTorsoCollided) {
		AddCollisionRecord(collidingEnt);
		if (!collidingEnt->IsBuilding())
			((CPhysical *)collidingEnt)->AddCollisionRecord(this);
		if (ourCollidedSpheres > 0 && (collidingEnt->IsBuilding() || collidingEnt->GetIsStatic())) {
			SetHasHitWall(true);
		}
	}
	if (collidingEnt->IsBuilding() || collidingEnt->GetIsStatic()) {
		if (bWasStanding) {
			CVector sphereNormal;
			float normalLength;
			for (int sphere = 0; sphere < ourCollidedSpheres; sphere++) {
				sphereNormal = collidingPoints[sphere].normal;
				if (sphereNormal.z < -0.99f && IsPlayer()) {
					normalLength = Sqrt(m_vecMoveSpeed.x * m_vecMoveSpeed.x + m_vecMoveSpeed.y * m_vecMoveSpeed.y);
					if (normalLength < 0.001f)
						normalLength = 0.001f;
					sphereNormal.x = -m_vecMoveSpeed.x / normalLength;
					sphereNormal.y = -m_vecMoveSpeed.y / normalLength;
					pz -= 0.05f;
					bHeadStuckInCollision = true;
					if (sphereNormal.z < 0.0f && sphereNormal.z > -1.0f)
						sphereNormal.z = 0.0f;
				} else {
					normalLength = Sqrt(sphereNormal.x * sphereNormal.x + sphereNormal.y * sphereNormal.y);
					if (normalLength != 0.0f) {
						sphereNormal.x = sphereNormal.x / normalLength;
						sphereNormal.y = sphereNormal.y / normalLength;
					}
				}
				sphereNormal.Normalise();
				collidingPoints[sphere].normal = sphereNormal;
				if (collidingPoints[sphere].surfaceB.type == SURFACE_STEEP_CLIFF)
					bHitSteepSlope = true;
			}
		}
	}
	return ourCollidedSpheres;
}

void
CPed::SetWeaponLockOnTarget(CEntity *target)
{
	if (m_pPointGunAt)
		m_pPointGunAt->CleanUpOldReference(&m_pPointGunAt);
	m_pPointGunAt = target;
	if (m_pPointGunAt)
		m_pPointGunAt->RegisterReference(&m_pPointGunAt);
}

static void
particleProduceFootSplash(CPed *ped, CVector const &pos, float size, int times)
{
	RslRGBA color = { 32, 32, 32, 32 };
	for (int i = 0; i < times; i++) {
		CVector adjustedPos = pos;
		adjustedPos.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
		adjustedPos.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
		CParticle::AddParticle(PARTICLE_RAIN_SPLASHUP, adjustedPos, ped->GetForward() * -0.05f, nil, size, color, 0, 0,
			CGeneral::GetRandomNumber() & 1, 200);
	}
}

static void
particleProduceFootDust(CPed *ped, CVector const &pos, float size, int times)
{
	RslRGBA color = { 0, 0, 0, 0 };
	switch (ped->m_nSurfaceTouched) {
	case SURFACE_DEFAULT:
	default: break;
	case SURFACE_TARMAC:
	case SURFACE_GRAVEL:
	case SURFACE_PAVEMENT:
	case SURFACE_SAND:
	case SURFACE_SAND_BEACH:
	case SURFACE_CONCRETE_BEACH:
		for (int i = 0; i < times; i++) {
			CVector adjustedPos = pos;
			adjustedPos.x += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
			adjustedPos.y += CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
			CVector direction; // not used
			direction.x = CGeneral::GetRandomNumberInRange(-0.005f, 0.005f);
			direction.y = CGeneral::GetRandomNumberInRange(-0.005f, 0.005f);
			direction.z = 0.0f;
			CParticle::AddParticle(
				PARTICLE_PEDFOOT_DUST, adjustedPos, CVector(0.0f, 0.0f, 0.0f), nil, size, color, 0, 0, 0, 0);
		}
		break;
	}
}

CVector &
CPed::GetBonePosition(CVector &pos, uint32 node) // 0x1DC0F8
{
	TransformToNode(pos, node);
	return pos;
}

void
CPed::PlayFootSteps()
{
	//! GUESS: name ours, nothing sets it; the code behind it is not in the binary, but it kept the flags of the two
	//! feet from being constants
	bool bothFeet = false;
	CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject);
	CAnimBlendAssociation *walkRunAssoc = NULL;
	float walkRunAssocBlend = 0.0f, idleAssocBlend = 0.0f;
	bool isSkater = m_pedStats == CPedStats::ms_apPedStats[PEDSTAT_SKATER];
	CVector footPosR(0.0f, 0.0f, 0.0f), footPosL(0.0f, 0.0f, 0.0f);
	bool footPosLok = false, footPosRok = false;

	if (bDoBloodyFootprints) {
		if (m_bloodyFootprintCountOrDeathTime > 0) {
			if (m_bloodyFootprintCountOrDeathTime < 300) {
				m_bloodyFootprintCountOrDeathTime--;
				if (m_bloodyFootprintCountOrDeathTime == 0)
					bDoBloodyFootprints = false;
			}
		}
	}
	if (!bIsStanding)
		return;
	if (m_nMoveState == PEDMOVE_SPRINT) {
		for (; assoc; assoc = RslAnimBlendGetNextAssociation(assoc)) {
			if (assoc->flags & ASSOC_WALK) {
				walkRunAssoc = assoc;
				walkRunAssocBlend += assoc->blendAmount;
			} else if ((assoc->flags & ASSOC_NOWALK) == 0)
				idleAssocBlend += assoc->blendAmount;
		}
	} else {
		for (; assoc; assoc = RslAnimBlendGetNextAssociation(assoc)) {
			if (assoc->GetAnimId() == ANIM_STD_WALK || assoc->GetAnimId() == ANIM_STD_RUN ||
				assoc->GetAnimId() == ANIM_STD_RUNFAST) {
				walkRunAssoc = assoc;
				walkRunAssocBlend += walkRunAssoc->blendAmount;
			}
		}
	}
	if (bothFeet) {
		if (!footPosLok) {
			GetBonePosition(footPosL, PED_FOOTL);
			footPosLok = true;
		}
		if (!footPosRok) {
			GetBonePosition(footPosR, PED_FOOTR);
			footPosRok = true;
		}
	}
	if (walkRunAssoc && walkRunAssocBlend > 0.5f && idleAssocBlend < 1.0f) {
		float stepStart = 1.0f / 15.0f;
		float stepEnd = walkRunAssoc->hierarchy->totalLength / 2.0f + stepStart;
		if (isSkater) {
			float moveStart, soundVolume;
			if (walkRunAssoc->animId == ANIM_STD_WALK) {
				moveStart = 0.0f;
				stepEnd = 8.0f / 15.0f;
			} else {
				moveStart = 0.0f;
				stepEnd = 5.0f / 15.0f;
			}
			switch (CSurfaceTable::GetAdhesionGroup(m_nSurfaceTouched)) {
			case ADHESIVE_LOOSE:
				if (CGeneral::GetRandomNumber() % 128 == 0)
					SetFall(0, ANIM_STD_HIGHIMPACT_BACK, false);
				else
					m_vecAnimMoveDelta *= 0.5f;
				soundVolume = 0.5f;
				break;
			case ADHESIVE_SAND:
				if (CGeneral::GetRandomNumber() % 64 == 0)
					SetFall(0, ANIM_STD_HIGHIMPACT_BACK, false);
				else
					m_vecAnimMoveDelta *= 0.2f;
				soundVolume = 0.2f;
				break;
			case ADHESIVE_WET:
				m_vecAnimMoveDelta *= 0.3f;
				soundVolume = 0.2f;
				break;
			case ADHESIVE_RUBBER:
			case ADHESIVE_HARD:
			case ADHESIVE_ROAD:
			default: soundVolume = 1.0f; break;
			}
			if (soundVolume > 0.2f && walkRunAssoc->currentTime > moveStart &&
				walkRunAssoc->currentTime - walkRunAssoc->timeStep <= moveStart)
				DMAudio.PlayOneShot(
					m_audioEntityId, SOUND_SKATING, ((walkRunAssoc->animId << 8) | (uint8)(127.0f * soundVolume)));
			else if (soundVolume > 0.2f && walkRunAssoc->currentTime > stepEnd &&
				walkRunAssoc->currentTime - walkRunAssoc->timeStep <= stepEnd)
				DMAudio.PlayOneShot(
					m_audioEntityId, SOUND_SKATING, ((walkRunAssoc->animId << 8) | (uint8)(127.0f * soundVolume)));
		} else if (walkRunAssoc->currentTime >= stepStart &&
			walkRunAssoc->currentTime - walkRunAssoc->timeStep < stepStart) {
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_STEP_START, 1.0f);
			CVector adjustedFootPos;
			//! MAYBE: two equal branches, needed for the match
			if (!footPosLok) {
				GetBonePosition(footPosL, PED_FOOTL);
				footPosLok = true;
				adjustedFootPos = footPosL;
			} else
				adjustedFootPos = footPosL;
			CVector forward = GetForward();
			CVector right = GetRight();
			adjustedFootPos.z -= 0.1f;
			adjustedFootPos += 0.2f * forward;
			if (bDoBloodyFootprints) {
				CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &adjustedFootPos, forward.x * 0.26f,
					forward.y * 0.26f, right.x * 0.14f, right.y * 0.14f, 255, 255, 0, 0, 4.0f, 3000, 1.0f);
				if (m_bloodyFootprintCountOrDeathTime > 20)
					m_bloodyFootprintCountOrDeathTime -= 20;
				else {
					m_bloodyFootprintCountOrDeathTime = 0;
					bDoBloodyFootprints = false;
				}
			}
			if (m_nSurfaceTouched == SURFACE_SAND || m_nSurfaceTouched == SURFACE_SAND_BEACH)
				CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpShadowPedTex, &adjustedFootPos, forward.x * -0.26f,
					forward.y * -0.26f, right.x * 0.1f, right.y * 0.1f, 50, 250, 250, 50, 4.0f, 5000, 1.0f);
			if (CWeather::Rain > 0.1f && !CCullZones::CamNoRain() && !CCullZones::PlayerNoRain())
				;
			else if (IsPlayer())
				particleProduceFootDust(this, adjustedFootPos, 0.0f, 4);
		} else if (walkRunAssoc->currentTime >= stepEnd &&
			walkRunAssoc->currentTime - walkRunAssoc->timeStep < stepEnd) {
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_STEP_END, 1.0f);
			CVector adjustedFootPos;
			//! MAYBE: two equal branches, needed for the match
			if (!footPosRok) {
				GetBonePosition(footPosR, PED_FOOTR);
				footPosRok = true;
				adjustedFootPos = footPosR;
			} else
				adjustedFootPos = footPosR;
			CVector forward = GetForward();
			CVector right = GetRight();
			adjustedFootPos.z -= 0.1f;
			adjustedFootPos += 0.2f * forward;
			if (bDoBloodyFootprints) {
				CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &adjustedFootPos, forward.x * 0.26f,
					forward.y * 0.26f, right.x * 0.1f, right.y * 0.1f, 255, 255, 0, 0, 4.0f, 3000, 1.0f);
				if (m_bloodyFootprintCountOrDeathTime > 20)
					m_bloodyFootprintCountOrDeathTime -= 20;
				else {
					m_bloodyFootprintCountOrDeathTime = 0;
					bDoBloodyFootprints = false;
				}
			}
			if (!isSkater) {
				if (m_nSurfaceTouched == SURFACE_SAND || m_nSurfaceTouched == SURFACE_SAND_BEACH)
					CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpShadowPedTex, &adjustedFootPos, forward.x * -0.26f,
						forward.y * -0.26f, right.x * 0.14f, right.y * 0.14f, 50, 250, 250, 50, 4.0f, 5000, 1.0f);
			}
			if (CWeather::Rain > 0.1f && !CCullZones::CamNoRain() && !CCullZones::PlayerNoRain())
				particleProduceFootSplash(this, adjustedFootPos, 0.15f, 4);
			else if (IsPlayer())
				particleProduceFootDust(this, adjustedFootPos, 0.0f, 4);
		}
	}
	if (IsPlayer() && !walkRunAssoc && bIsLanding) {
		CVector adjustedFootPos;
		if (!footPosLok) {
			GetBonePosition(footPosL, PED_FOOTL);
			footPosLok = true;
			adjustedFootPos = footPosL;
		} else
			adjustedFootPos = footPosL;
		CVector forward = GetForward();
		CVector right = GetRight();
		adjustedFootPos.z -= 0.1f;
		adjustedFootPos += 0.2f * forward;
		if (bDoBloodyFootprints) {
			CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &adjustedFootPos, forward.x * 0.26f,
				forward.y * 0.26f, right.x * 0.14f, right.y * 0.14f, 255, 255, 0, 0, 4.0f, 3000, 1.0f);
			if (m_bloodyFootprintCountOrDeathTime > 20)
				m_bloodyFootprintCountOrDeathTime -= 20;
			else {
				m_bloodyFootprintCountOrDeathTime = 0;
				bDoBloodyFootprints = false;
			}
		}
		if (!isSkater) {
			if (m_nSurfaceTouched == SURFACE_SAND || m_nSurfaceTouched == SURFACE_SAND_BEACH)
				CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpShadowPedTex, &adjustedFootPos, forward.x * -0.26f,
					forward.y * -0.26f, right.x * 0.14f, right.y * 0.14f, 5, 250, 250, 50, 4.0f, 5000, 1.0f);
		}
		if (!footPosRok) {
			GetBonePosition(footPosR, PED_FOOTR);
			footPosRok = true;
			adjustedFootPos = footPosR;
		} else
			adjustedFootPos = footPosR;
		forward = GetForward();
		right = GetRight();
		adjustedFootPos.z -= 0.1f;
		adjustedFootPos += 0.2f * forward;
		if (bDoBloodyFootprints) {
			CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &adjustedFootPos, forward.x * 0.26f,
				forward.y * 0.26f, right.x * 0.1f, right.y * 0.1f, 255, 255, 0, 0, 4.0f, 3000, 1.0f);
			if (m_bloodyFootprintCountOrDeathTime > 20)
				m_bloodyFootprintCountOrDeathTime -= 20;
			else {
				m_bloodyFootprintCountOrDeathTime = 0;
				bDoBloodyFootprints = false;
			}
		}
		if (!isSkater) {
			if (m_nSurfaceTouched == SURFACE_SAND || m_nSurfaceTouched == SURFACE_SAND_BEACH)
				CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpShadowPedTex, &adjustedFootPos, forward.x * -0.26f,
					forward.y * -0.26f, right.x * 0.14f, right.y * 0.14f, 5, 250, 250, 50, 4.0f, 5000, 1.0f);
		}
	}
	if (m_nSurfaceTouched == SURFACE_WATER) {
		float pedSpeed = m_vecMoveSpeed.x * m_vecMoveSpeed.x + m_vecMoveSpeed.y * m_vecMoveSpeed.y;
		RslRGBA rubberSmokeColor = { 255, 255, 255, 196 };
		if (pedSpeed > sq(0.03f) && !(CTimer::GetFrameCounter() & 1) && pedSpeed > sq(0.13f)) {
			float particleSize = 2.0f * Sqrt(pedSpeed);
			if (particleSize < 0.25f)
				particleSize = 0.25f;
			if (particleSize > 0.75f)
				particleSize = 0.75f;
			CVector particlePos = GetPosition() + GetForward() * 0.3f;
			particlePos.z -= 1.2f;
			CVector particleDir = m_vecMoveSpeed * -0.75f;
			particleDir.z = CGeneral::GetRandomNumberInRange(0.01f, 0.03f);
			CParticle::AddParticle(PARTICLE_CAR_SPLASH, particlePos, particleDir, NULL, 0.5f * particleSize,
				CRGBA(0, 0, 0, 0), 0, 0, 0, 0);
			CParticle::AddParticle(
				PARTICLE_RUBBER_SMOKE, particlePos, particleDir, NULL, particleSize, rubberSmokeColor, 0, 0, 0, 0);
		}
		if (m_nPedState == PED_JUMP) {
			CVector particlePos = GetPosition();
			particlePos.z -= 0.1f;
			CVector particleDir(0.0f, 0.0f, 0.075f);
			CParticle::AddParticle(
				PARTICLE_CAR_SPLASH, particlePos, particleDir, NULL, 0.005f, CRGBA(0, 0, 0, 0), 0, 0, 0, 0);
			particleDir.x += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f);
			particleDir.y += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f);
			particleDir.z -= CGeneral::GetRandomNumberInRange(0.025f, 0.05f);
			CParticle::AddParticle(
				PARTICLE_RUBBER_SMOKE, particlePos, particleDir, NULL, 0.5f, rubberSmokeColor, 0, 0, 0, 0);
		}
	}
}

int32
CPed::GetLocalDirection(float heading, const CVector2D &posOffset)
{
	float direction;
	direction = posOffset.Heading() - heading;
	direction += DEGTORAD(45.0f);
	while (direction < 0.0f)
		direction += TWOPI;
	int32 result = (int32)(direction / HALFPI);
	while (result >= 4)
		result -= 4;
	return result;
}

int32
CPed::GetLocalDirection(const CVector2D &posOffset)
{
	return GetLocalDirection(m_fRotationCur, posOffset);
}

void
CPed::SetDirectionToWalkAroundVehicle(CPhysical *vehicle)
{
	int32 time;
	if (m_nMoveState == PEDMOVE_WALK)
		time = 2000;
	else
		time = 250;
	SetFollowPath(m_vecSeekPos, 0.0f, m_nMoveState, vehicle, m_pedInObjective, time);
}

void
CPed::SetDirectionToWalkAroundObject(CEntity *obj)
{
	enum { TOP_LEFT, TOP_RIGHT, BOTTOM_RIGHT, BOTTOM_LEFT }; // corners of the object

	float distLimitForTimer = 8.0f;
	CVector objColMin = CModelInfo::GetColModel(obj->GetModelIndex())->boundingBox.min;
	CVector objColMax = CModelInfo::GetColModel(obj->GetModelIndex())->boundingBox.max;
	CVector objColCenter = (objColMin + objColMax) / 2.0f;
	CVector localPosToHead;
	CMatrix objMat(obj->GetMatrix());
	CVector cornerToGo; //! GUESS: unused, inferred from the size of the frame
	float dirToSet = obj->GetForward().Heading();
	bool goingToEnterCar = false;
	bool objUpsideDown = false;
	bool goingToEnterCarAndItsVan = false;

	float checkIntervalInDist = (objColMax.y - objColMin.y) * 0.1f;
	float checkIntervalInTime;

	if (GetMoveState() == PEDMOVE_STILL)
		return;
	if (GetMoveState() == PEDMOVE_NONE)
		return;

	if (CharCreatedBy != MISSION_CHAR && obj->GetModelIndex() == gpModelIndices->MI_PHONEBOOTH1) {
		bool isRunning = false;
		if (GetMoveState() == PEDMOVE_RUN || GetMoveState() == PEDMOVE_SPRINT)
			isRunning = true;
		SetFlee(obj, 5000);
		m_pNextPathNode = NULL;
		bUsePedNodeSeek = true;
		if (!isRunning)
			SetMoveState(PEDMOVE_WALK);
		return;
	}

	objColMin.x -= 0.35f;
	objColMin.y -= 0.35f;
	objColMax.x += 0.35f;
	objColMax.y += 0.35f;

	if (checkIntervalInDist < 0.5f)
		checkIntervalInDist = 0.5f;
	if (checkIntervalInDist > (objColMax.z - objColMin.z) / 2.0f)
		checkIntervalInDist = (objColMax.z - objColMin.z) / 2.0f;
	if (checkIntervalInDist > (objColMax.x - objColMin.x) / 2.0f)
		checkIntervalInDist = (objColMax.x - objColMin.x) / 2.0f;

	if (objMat.GetUp().z < 0.0f)
		objUpsideDown = true;

	if (obj->GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS ||
		obj->GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS1 ||
		obj->GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS2) {
		checkIntervalInDist = 0.4f;
		if (objMat.GetUp().z > 0.57f) {
			objColCenter.x = objColMax.x - 0.25f;
			objColCenter = obj->GetMatrix() * objColCenter;
			distLimitForTimer = 0.75f;
		} else {
			// the pole lies on the ground
			objColMin.x = 1.2f * Min(objColMin.x, objColMin.y);
			objColMax.x = 1.2f * Max(objColMax.x, objColMax.y);
			objColMin.y = 1.2f * objColMin.z;
			objColMax.y = 1.2f * objColMax.z;
			dirToSet = Atan2(-objMat.GetUp().x, objMat.GetUp().y);
			objMat.SetUnity();
			objMat.RotateZ(dirToSet);
			objMat.Translate(obj->GetPosition());
			objColCenter = obj->GetPosition();
		}
		objUpsideDown = false;
	} else {
		objColCenter = obj->GetMatrix() * objColCenter;
	}

	float oldRotDest = m_fRotationDest;
	objColCenter = objColCenter - GetPosition();
	float angleToFaceObjCenter = objColCenter.Heading();
	float angleDiffBtwObjCenterAndForward = CGeneral::LimitRadianAngle(dirToSet - angleToFaceObjCenter);
	float objTopRightHeading = Atan2(objColMax.x - objColMin.x, objColMax.y - objColMin.y);

	if (IsPlayer()) {
		if (FindPlayerPed()->m_fMoveSpeed > 0.0f)
			checkIntervalInTime = 2.0f / FindPlayerPed()->m_fMoveSpeed;
		else
			checkIntervalInTime = 0.0f;
	} else {
		switch (m_nMoveState) {
		case PEDMOVE_SPRINT: checkIntervalInTime = 0.5f; break;
		case PEDMOVE_WALK: checkIntervalInTime = 2.0f; break;
		case PEDMOVE_RUN: checkIntervalInTime = 0.5f; break;
		default: checkIntervalInTime = 0.0f; break;
		}
	}

	if (m_pSeekTarget == obj && obj->IsVehicle()) {
		if (m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER || m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER ||
			m_objective == OBJECTIVE_SOLICIT_VEHICLE) {
			goingToEnterCar = true;
			if (IsPlayer())
				checkIntervalInTime = 0.0f;
			if (((CVehicle *)obj)->bIsVan)
				goingToEnterCarAndItsVan = true;
		}
	}

	uint8 entityAt[4]; // 0 nothing, 1 building, 2 vehicle, 3 object
	for (uint16 i = 0; i < 4; i++)
		entityAt[i] = 0;

	if (CTimer::GetTimeInMilliseconds() > m_collidingThingTimer || m_collidingEntityWhileFleeing != obj) {
		CVector posToCheck;
		CVector corners[4];
		bool collidingThingChanged = true;
		CEntity *obstacle;

		if (obj->IsVehicle() && !objUpsideDown) {
			posToCheck.x = objColMin.x + 0.7f * checkIntervalInDist;
			posToCheck.y = objColMax.y - 0.7f * checkIntervalInDist;
			posToCheck.z = 0.0f;
			posToCheck = objMat * posToCheck;
			posToCheck.z += 0.6f;
			corners[TOP_LEFT] = posToCheck;
			obstacle = CWorld::TestSphereAgainstWorld(
				posToCheck, checkIntervalInDist, obj, true, true, false, true, false, false);
			if (obstacle) {
				if (obstacle->IsBuilding())
					entityAt[TOP_LEFT] = 1;
				else if (obstacle->IsVehicle())
					entityAt[TOP_LEFT] = 2;
				else
					entityAt[TOP_LEFT] = 3;
			}

			posToCheck.x = objColMax.x - 0.7f * checkIntervalInDist;
			posToCheck.y = objColMax.y - 0.7f * checkIntervalInDist;
			posToCheck.z = 0.0f;
			posToCheck = objMat * posToCheck;
			posToCheck.z += 0.6f;
			corners[TOP_RIGHT] = posToCheck;
			obstacle = CWorld::TestSphereAgainstWorld(
				posToCheck, checkIntervalInDist, obj, true, true, false, true, false, false);
			if (obstacle) {
				if (obstacle->IsBuilding())
					entityAt[TOP_RIGHT] = 1;
				else if (obstacle->IsVehicle())
					entityAt[TOP_RIGHT] = 2;
				else
					entityAt[TOP_RIGHT] = 3;
			}

			posToCheck.x = objColMax.x - 0.7f * checkIntervalInDist;
			posToCheck.y = objColMin.y + 0.7f * checkIntervalInDist;
			posToCheck.z = 0.0f;
			posToCheck = objMat * posToCheck;
			posToCheck.z += 0.6f;
			corners[BOTTOM_RIGHT] = posToCheck;
			obstacle = CWorld::TestSphereAgainstWorld(
				posToCheck, checkIntervalInDist, obj, true, true, false, true, false, false);
			if (obstacle) {
				if (obstacle->IsBuilding())
					entityAt[BOTTOM_RIGHT] = 1;
				else if (obstacle->IsVehicle())
					entityAt[BOTTOM_RIGHT] = 2;
				else
					entityAt[BOTTOM_RIGHT] = 3;
			}

			posToCheck.x = objColMin.x + 0.7f * checkIntervalInDist;
			posToCheck.y = objColMin.y + 0.7f * checkIntervalInDist;
			posToCheck.z = 0.0f;
			posToCheck = objMat * posToCheck;
			posToCheck.z += 0.6f;
			corners[BOTTOM_LEFT] = posToCheck;
			obstacle = CWorld::TestSphereAgainstWorld(
				posToCheck, checkIntervalInDist, obj, true, true, false, true, false, false);
			if (obstacle) {
				if (obstacle->IsBuilding())
					entityAt[BOTTOM_LEFT] = 1;
				else if (obstacle->IsVehicle())
					entityAt[BOTTOM_LEFT] = 2;
				else
					entityAt[BOTTOM_LEFT] = 3;
			}

			CColPoint foundCol;
			CEntity *foundEnt;
			if (!entityAt[TOP_LEFT] && !entityAt[TOP_RIGHT]) {
				corners[TOP_LEFT].x = objColMin.x - 0.3f;
				corners[TOP_LEFT].y = objColMax.y + 0.3f;
				corners[TOP_LEFT].z = 0.0f;
				corners[TOP_LEFT] = objMat * corners[TOP_LEFT];
				corners[TOP_RIGHT].x = objColMax.x + 0.3f;
				corners[TOP_RIGHT].y = objColMax.y + 0.3f;
				corners[TOP_RIGHT].z = 0.0f;
				corners[TOP_RIGHT] = objMat * corners[TOP_RIGHT];
				if (CWorld::ProcessLineOfSight(corners[TOP_LEFT], corners[TOP_RIGHT], foundCol, foundEnt, true, true,
						false, true, false, false, false, false, false)) {
					if (foundEnt->IsVehicle())
						entityAt[TOP_RIGHT] = entityAt[TOP_LEFT] = 2;
					else if (foundEnt->IsBuilding())
						entityAt[TOP_RIGHT] = entityAt[TOP_LEFT] = 1;
					else if (foundEnt->IsObject())
						entityAt[TOP_RIGHT] = entityAt[TOP_LEFT] = 3;
				}
			}
			if (!entityAt[BOTTOM_RIGHT] && !entityAt[BOTTOM_LEFT]) {
				corners[BOTTOM_RIGHT].x = objColMax.x + 0.3f;
				corners[BOTTOM_RIGHT].y = objColMin.y - 0.3f;
				corners[BOTTOM_RIGHT].z = 0.0f;
				corners[BOTTOM_RIGHT] = objMat * corners[BOTTOM_RIGHT];
				corners[BOTTOM_LEFT].x = objColMin.x - 0.3f;
				corners[BOTTOM_LEFT].y = objColMin.y - 0.3f;
				corners[BOTTOM_LEFT].z = 0.0f;
				corners[BOTTOM_LEFT] = objMat * corners[BOTTOM_LEFT];
				if (CWorld::ProcessLineOfSight(corners[BOTTOM_RIGHT], corners[BOTTOM_LEFT], foundCol, foundEnt, true,
						true, false, true, false, false, false, false, false)) {
					if (foundEnt->IsVehicle())
						entityAt[BOTTOM_LEFT] = entityAt[BOTTOM_RIGHT] = 2;
					else if (foundEnt->IsBuilding())
						entityAt[BOTTOM_LEFT] = entityAt[BOTTOM_RIGHT] = 1;
					else if (foundEnt->IsObject())
						entityAt[BOTTOM_LEFT] = entityAt[BOTTOM_RIGHT] = 3;
				}
			}
		} else {
			collidingThingChanged = false;
		}

		if (entityAt[TOP_LEFT] && entityAt[TOP_RIGHT] && entityAt[BOTTOM_RIGHT] && entityAt[BOTTOM_LEFT]) {
			for (uint16 i = 0; i < 4; i++)
				entityAt[i] = 0;
			collidingThingChanged = false;
		}

		if (!collidingThingChanged) {
			m_walkAroundType = 0;
		} else if (AbsRef(angleDiffBtwObjCenterAndForward) < objTopRightHeading) {
			// behind the object
			if (goingToEnterCar && (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR) ||
				CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) > 0.0f) {
				if (entityAt[BOTTOM_LEFT] == 1 ||
					entityAt[BOTTOM_LEFT] && !entityAt[TOP_RIGHT] && !entityAt[BOTTOM_RIGHT])
					m_walkAroundType = 2;
				else
					m_walkAroundType = 0;
			} else {
				if (entityAt[BOTTOM_RIGHT] == 1 ||
					entityAt[BOTTOM_RIGHT] && !entityAt[TOP_LEFT] && !entityAt[BOTTOM_LEFT])
					m_walkAroundType = 1;
				else
					m_walkAroundType = 0;
			}
		} else if (AbsRef(angleDiffBtwObjCenterAndForward) > PI - objTopRightHeading) {
			// in front of it
			if (goingToEnterCar && (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR) ||
				CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) < 0.0f) {
				if (entityAt[TOP_LEFT] == 1 || entityAt[TOP_LEFT] && !entityAt[TOP_RIGHT] && !entityAt[BOTTOM_RIGHT])
					m_walkAroundType = 3;
				else
					m_walkAroundType = 0;
			} else {
				if (entityAt[TOP_RIGHT] == 1 || entityAt[TOP_RIGHT] && !entityAt[TOP_LEFT] && !entityAt[BOTTOM_LEFT])
					m_walkAroundType = 4;
				else
					m_walkAroundType = 0;
			}
		} else if (angleDiffBtwObjCenterAndForward > 0.0f && !objUpsideDown ||
			angleDiffBtwObjCenterAndForward >= 0.0f && objUpsideDown) {
			// on the left side
			if (goingToEnterCar && (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR)) {
				m_walkAroundType = 0;
			} else if (CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) > 0.0f) {
				if (entityAt[TOP_LEFT] == 1 || entityAt[TOP_LEFT] && !entityAt[BOTTOM_RIGHT] && !entityAt[BOTTOM_LEFT])
					m_walkAroundType = 3;
				else if (entityAt[TOP_RIGHT] == 1 ||
					entityAt[TOP_RIGHT] && !entityAt[BOTTOM_RIGHT] && !entityAt[BOTTOM_LEFT])
					m_walkAroundType = 3;
				else
					m_walkAroundType = 0;
			} else {
				if (entityAt[BOTTOM_LEFT] == 1 || entityAt[BOTTOM_LEFT] && !entityAt[TOP_LEFT] && !entityAt[TOP_RIGHT])
					m_walkAroundType = 2;
				else if (entityAt[BOTTOM_RIGHT] == 1 ||
					entityAt[BOTTOM_RIGHT] && !entityAt[TOP_LEFT] && !entityAt[TOP_RIGHT])
					m_walkAroundType = 2;
				else
					m_walkAroundType = 0;
			}
		} else {
			// on the right side
			if (goingToEnterCar && (m_vehDoor == CAR_DOOR_RF || m_vehDoor == CAR_DOOR_RR)) {
				m_walkAroundType = 0;
			} else if (CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) < 0.0f) {
				if (entityAt[TOP_RIGHT] == 1 ||
					entityAt[TOP_RIGHT] && !entityAt[BOTTOM_RIGHT] && !entityAt[BOTTOM_LEFT])
					m_walkAroundType = 4;
				else if (entityAt[TOP_LEFT] == 1 ||
					entityAt[TOP_LEFT] && !entityAt[BOTTOM_RIGHT] && !entityAt[BOTTOM_LEFT])
					m_walkAroundType = 4;
				else
					m_walkAroundType = 0;
			} else {
				if (entityAt[BOTTOM_RIGHT] == 1 ||
					entityAt[BOTTOM_RIGHT] && !entityAt[TOP_LEFT] && !entityAt[TOP_RIGHT])
					m_walkAroundType = 1;
				else if (entityAt[BOTTOM_LEFT] == 1 ||
					entityAt[BOTTOM_LEFT] && !entityAt[TOP_LEFT] && !entityAt[TOP_RIGHT])
					m_walkAroundType = 1;
				else
					m_walkAroundType = 0;
			}
		}

		m_collidingEntityWhileFleeing = obj;
		m_collidingEntityWhileFleeing->RegisterReference((CEntity **)&m_collidingEntityWhileFleeing);
		m_collidingThingTimer = CTimer::GetTimeInMilliseconds() + 512 + (CGeneral::GetRandomNumber() & 0xFF);
	}

	if (AbsRef(angleDiffBtwObjCenterAndForward) < objTopRightHeading) {
		if (goingToEnterCar) {
			if (goingToEnterCarAndItsVan && (m_vehDoor == CAR_DOOR_LR || m_vehDoor == CAR_DOOR_RR))
				return;

			if (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR ||
				entityAt[BOTTOM_RIGHT] && !entityAt[BOTTOM_LEFT]) {
				m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + HALFPI);
				localPosToHead.x = objColMin.x;
				localPosToHead.y = objColMin.y;
				localPosToHead.z = 0.0f;
			} else {
				m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet - HALFPI);
				localPosToHead.x = objColMax.x;
				localPosToHead.y = objColMin.y;
				localPosToHead.z = 0.0f;
			}
		} else if (m_walkAroundType == 1 || m_walkAroundType == 4 ||
			m_walkAroundType == 0 && CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) > 0.0f) {
			m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + HALFPI);
			localPosToHead.x = objColMin.x;
			localPosToHead.y = objColMin.y;
			localPosToHead.z = 0.0f;
		} else {
			m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet - HALFPI);
			localPosToHead.x = objColMax.x;
			localPosToHead.y = objColMin.y;
			localPosToHead.z = 0.0f;
		}
	} else if (AbsRef(angleDiffBtwObjCenterAndForward) > PI - objTopRightHeading) {
		if (goingToEnterCar &&
			!(goingToEnterCarAndItsVan && (m_vehDoor == CAR_DOOR_LR || GetVehDoor() == CAR_DOOR_RR))) {
			if (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR || entityAt[TOP_RIGHT] && !entityAt[TOP_LEFT]) {
				m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + HALFPI);
				localPosToHead.x = objColMin.x;
				localPosToHead.y = objColMax.y;
				localPosToHead.z = 0.0f;
			} else {
				m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet - HALFPI);
				localPosToHead.x = objColMax.x;
				localPosToHead.y = objColMax.y;
				localPosToHead.z = 0.0f;
			}
		} else if (m_walkAroundType == 2 || m_walkAroundType == 3 ||
			m_walkAroundType == 0 && CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) > 0.0f) {
			m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet - HALFPI);
			localPosToHead.x = objColMax.x;
			localPosToHead.y = objColMax.y;
			localPosToHead.z = 0.0f;
		} else {
			m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + HALFPI);
			localPosToHead.x = objColMin.x;
			localPosToHead.y = objColMax.y;
			localPosToHead.z = 0.0f;
		}
	} else if (angleDiffBtwObjCenterAndForward > 0.0f) {
		if (goingToEnterCar && goingToEnterCarAndItsVan && (m_vehDoor == CAR_DOOR_LR || m_vehDoor == CAR_DOOR_RR)) {
			m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + PI);
			localPosToHead.x = objColMin.x;
			localPosToHead.y = objColMin.y;
			localPosToHead.z = 0.0f;
		} else {
			if (goingToEnterCar && (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR && !goingToEnterCarAndItsVan))
				return;

			if (m_walkAroundType == 1 || m_walkAroundType == 2 ||
				m_walkAroundType == 0 && CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) > 0.0f) {
				m_fRotationDest = dirToSet;
				localPosToHead.x = objColMin.x;
				localPosToHead.y = objColMax.y;
				localPosToHead.z = 0.0f;
			} else {
				m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + PI);
				localPosToHead.x = objColMin.x;
				localPosToHead.y = objColMin.y;
				localPosToHead.z = 0.0f;
			}
		}
	} else {
		if (goingToEnterCar && goingToEnterCarAndItsVan && (m_vehDoor == CAR_DOOR_RR || m_vehDoor == CAR_DOOR_LR)) {
			m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + PI);
			localPosToHead.x = objColMax.x;
			localPosToHead.y = objColMin.y;
			localPosToHead.z = 0.0f;
		} else {
			if (goingToEnterCar && (m_vehDoor == CAR_DOOR_RF || m_vehDoor == CAR_DOOR_RR && !goingToEnterCarAndItsVan))
				return;

			if (m_walkAroundType == 4 || m_walkAroundType == 3 ||
				m_walkAroundType == 0 && CGeneral::LimitRadianAngle(m_fRotationDest - angleToFaceObjCenter) > 0.0f) {
				m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + PI);
				localPosToHead.x = objColMax.x;
				localPosToHead.y = objColMin.y;
				localPosToHead.z = 0.0f;
			} else {
				m_fRotationDest = dirToSet;
				localPosToHead.x = objColMax.x;
				localPosToHead.y = objColMax.y;
				localPosToHead.z = 0.0f;
			}
		}
	}

	if (objUpsideDown)
		localPosToHead.x = -localPosToHead.x;

	localPosToHead = objMat * localPosToHead;
	m_action.x = localPosToHead.x;
	m_action.y = localPosToHead.y;
	localPosToHead -= GetPosition();
	m_fRotationDest = CGeneral::LimitRadianAngle(localPosToHead.Heading());

	if (m_fRotationDest == m_fRotationCur && bHitSomethingLastFrame) {
		if (m_fRotationDest != oldRotDest)
			m_fRotationDest = oldRotDest;
		else
			m_fRotationDest = CGeneral::LimitRadianAngle(dirToSet + PI);
	}

	CVector2D vecToHead;
	vecToHead = CVector2D(localPosToHead);
	float dist = vecToHead.Magnitude();
	if (dist <= 0.5f)
		dist = 0.5f;
	if (dist > distLimitForTimer)
		dist = distLimitForTimer;
	m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 280.0f * dist * checkIntervalInTime;
}

bool
CPed::IsPedInControl()
{
	if (m_nPedState > PED_STATES_NO_AI || bIsInTheAir || bIsLanding || m_fHealth <= 0.0f)
		return false;
	return true;
}

bool
CPed::IsPedShootable()
{
	return m_nPedState <= PED_STATES_NO_ST;
}

bool
CPed::UseGroundColModel()
{
	if (m_nPedState == PED_FALL || m_nPedState == PED_DIVE_AWAY || m_nPedState == PED_DIE || m_nPedState == PED_DEAD)
		return true;
	return false;
}

bool
CPed::CanPedReturnToState()
{
	if (m_nPedState > PED_STATES_NO_AI || m_nPedState == PED_AIM_GUN || m_nPedState == PED_ATTACK ||
		m_nPedState == PED_FIGHT || m_nPedState == PED_STEP_AWAY || m_nPedState == PED_SNIPER_MODE ||
		m_nPedState == PED_LOOK_ENTITY)
		return false;
	return true;
}

bool
CPed::CanSetPedState()
{
	if (m_nPedState == PED_DIE || m_nPedState == PED_DEAD || m_nPedState == PED_ARRESTED ||
		m_nPedState == PED_ENTER_CAR || m_nPedState == PED_CARJACK || m_nPedState == PED_STEAL_CAR)
		return false;
	return true;
}

bool
CPed::CanStrafeOrMouseControl()
{
	if (m_nPedState == PED_IDLE || m_nPedState == PED_FLEE_ENTITY || m_nPedState == PED_FLEE_POS ||
		m_nPedState == PED_NONE || m_nPedState == PED_AIM_GUN || m_nPedState == PED_ATTACK ||
		m_nPedState == PED_FIGHT || m_nPedState == PED_JUMP)
		return true;
	return false;
}

void
CPed::PedGetupCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (ped->m_nPedState == PED_GETUP)
		RslAnimBlendElementGroupSetBlendDeltas((RslElementGroup *)ped->m_rslObject, ASSOC_PARTIAL, -1000.0f);
	ped->bFallenDown = false;
	//! FAKE: twice the same value; only the first compare is left in the original, which ids follow is a guess
	animAssoc->blendDelta =
		(animAssoc->GetAnimId() == ANIM_STD_GET_UP || animAssoc->GetAnimId() == ANIM_STD_GET_UP_LEFT ||
			animAssoc->GetAnimId() == ANIM_STD_GET_UP_RIGHT)
		? -1000.0f
		: -1000.0f;
	if (ped->m_nPedState == PED_GETUP)
		ped->RestorePreviousState();
	if (ped->bFleeWhenStanding && ped->m_threatEx) {
		ped->SetFlee(ped->m_threatEx, 10000);
		ped->Say(SOUND_PED_FLEE_SPRINT);
		ped->bFleeWhenStanding = false;
		ped->m_threatEx = NULL;
	} else if (ped->bGotUpOfMyOwnAccord) {
		ped->SetObjective(OBJECTIVE_NONE);
		ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
		ped->bGotUpOfMyOwnAccord = false;
	} else {
		if (ped->m_nPedState == PED_FLEE_POS || ped->m_nPedState == PED_FLEE_ENTITY)
			ped->SetMoveState(PEDMOVE_RUN);
		else
			ped->SetMoveState(PEDMOVE_STILL);
		ped->SetMoveAnim();
	}
	ped->bGetUpAnimStarted = false;
}

void
CPed::PedLandCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	animAssoc->blendDelta = -1000.0f;
	ped->bIsLanding = false;
	if (ped->m_nPedState == PED_JUMP)
		ped->RestorePreviousState();
}

void
CPed::PedSetOutCarCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	bool startedToRun = false;
	CVector unused; //! GUESS: unused, inferred from the size of the frame
	ped->SetUsesCollision(true);
	ped->unk_144 = 1;
	ped->m_action = CVector2D(0.0f, 0.0f);
	ped->bVehExitWillBeInstant = false;
	if (veh && veh->m_vehType == VEHICLE_TYPE_BOAT)
		ped->ApplyMoveSpeed();
	if (ped->m_objective == OBJECTIVE_LEAVE_CAR)
		ped->RestorePreviousObjective();
	else if (ped->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE) {
		ped->m_fHealth = 0.0f;
		ped->SetDie(ANIM_STD_HIT_FLOOR, 4.0f, 0.5f);
	}
	ped->bInVehicle = false;
	if (ped->m_pMyVehicle &&
		(ped->m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR || ped->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE)) {
		CWorld::pIgnoreEntity = ped->m_pMyVehicle;
		bool collided = CWorld::TestSphereAgainstWorld(ped->GetPosition() - CVector(0.0f, 0.0f, 0.2f), 0.4f,
							ped->m_pMyVehicle, true, true, false, false, false, false, false, true) ||
			CWorld::TestSphereAgainstWorld(ped->GetPosition() + CVector(0.0f, 0.0f, 0.2f), 0.4f, ped->m_pMyVehicle,
				true, true, false, false, false, false, false, true) ||
			!CWorld::GetIsLineOfSightClear(ped->m_pMyVehicle->GetPosition(), ped->GetPosition(), true, false, false,
				true, false, false, false, true);
		CWorld::pIgnoreEntity = NULL;
		if (collided) {
			ped->PositionPedOutOfCollision();
			CWorld::pIgnoreEntity = NULL;
		}
	}
	if (ped->m_nPedState == PED_EXIT_CAR) {
		if (ped->m_nPedType == PEDTYPE_COP) {
			ped->SetIdle();
			if (((CCopPed *)ped)->m_nCopType == COP_MIAMIVICE && ped->m_pMyVehicle && ped->m_pMyVehicle->pDriver == ped)
				DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_PED_MIAMIVICE_EXITING_CAR, 0.0f);
		} else
			ped->RestorePreviousState();
		if (ped->bFleeAfterExitingCar && ped->m_pMyVehicle &&
			(!ped->IsGangMember() || ped->CharCreatedBy == MISSION_CHAR)) {
			ped->bFleeAfterExitingCar = false;
			ped->SetFlee(CVector2D(ped->m_pMyVehicle->GetPosition().x, ped->m_pMyVehicle->GetPosition().y), 12000);
			ped->bUsePedNodeSeek = true;
			ped->m_pNextPathNode = NULL;
			if (CGeneral::GetRandomNumber() & 1 || ped->m_pedStats->m_fear > 70) {
				ped->SetMoveState(PEDMOVE_SPRINT);
				ped->Say(SOUND_PED_FLEE_SPRINT);
				startedToRun = true;
			} else {
				ped->SetMoveState(PEDMOVE_RUN);
				ped->Say(SOUND_PED_FLEE_RUN);
				startedToRun = true;
			}
			ped->m_nLastPedState = PED_WANDER_PATH;
		} else if (ped->bWanderPathAfterExitingCar) {
			ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
			ped->bWanderPathAfterExitingCar = false;
			if (ped->m_nPedType == PEDTYPE_PROSTITUTE)
				ped->SetObjectiveTimer(30000);
			ped->m_nLastPedState = PED_NONE;
		} else if (ped->bGonnaKillTheCarJacker) {
			ped->bGonnaKillTheCarJacker = false;
			ped->bFleeAfterExitingCar = false;
			if (ped->IsGangMember() && ped->CharCreatedBy != MISSION_CHAR) {
				if ((ped->GetPosition() - FindPlayerPed()->GetPosition()).Magnitude() < 3.5f)
					ped->m_pedInObjective = FindPlayerPed();
			}
			if (ped->m_pedInObjective) {
				if (ped->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT)
					ped->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, ped->m_pedInObjective);
			} else {
				if (ped->m_pMyVehicle->pDriver && ped->m_pMyVehicle->pDriver != ped &&
					(!ped->m_pMyVehicle->pDriver->IsPlayer() || !CTheScripts::IsPlayerOnAMission())) {
					ped->ClearObjective();
					ped->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, ped->m_pMyVehicle);
				} else
					ped->SetFlee(
						CVector2D(ped->m_pMyVehicle->GetPosition().x, ped->m_pMyVehicle->GetPosition().y), 14000);
				ped->bUsePedNodeSeek = true;
				ped->m_pNextPathNode = NULL;
				ped->Say(SOUND_PED_FLEE_RUN);
			}
			int waitTime = 1500;
			ped->SetWaitState(WAITSTATE_PLAYANIM_COWER, &waitTime);
			ped->SetMoveState(PEDMOVE_RUN);
			startedToRun = true;
		} else if (ped->m_objective == OBJECTIVE_NONE && ped->CharCreatedBy != MISSION_CHAR &&
			ped->m_nPedState == PED_IDLE && !ped->IsPlayer())
			ped->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
	} else if (ped->m_nPedState == PED_DRIVING)
		ped->m_nPedState = PED_IDLE;
	if (animAssoc)
		animAssoc->blendDelta = -1000.0f;
	ped->RestartNonPartialAnims();
	ped->m_pVehicleAnim = NULL;
	ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	if (ped->m_pMyVehicle) {
		uint8 doorFlag = 0;
		if (ped->m_nPedType == PEDTYPE_PROSTITUTE && ped->m_pMyVehicle->pDriver &&
			ped->m_pMyVehicle->pDriver->IsPlayer() && ped->CharCreatedBy == RANDOM_CHAR) {
			CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime = 0;
			CWorld::Players[CWorld::PlayerInFocus].m_nNextSexMoneyUpdateTime = 0;
			if (CWorld::Players[CWorld::PlayerInFocus].m_pHooker)
				CWorld::Players[CWorld::PlayerInFocus].m_pHooker->m_nPedMoney += 100;
			CWorld::Players[CWorld::PlayerInFocus].m_pHooker = NULL;
			CWorld::Players[CWorld::PlayerInFocus].m_nMoney =
				Max(0, CWorld::Players[CWorld::PlayerInFocus].m_nMoney - 100);
		}
		if (ped->m_pMyVehicle && ped->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
			switch (ped->m_vehDoor) {
			case CAR_DOOR_LF: doorFlag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF; break;
			case CAR_DOOR_LR: doorFlag = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR; break;
			case CAR_DOOR_RF: doorFlag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF; break;
			case CAR_DOOR_RR: doorFlag = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR; break;
			}
		} else {
			switch (ped->m_vehDoor) {
			case CAR_DOOR_LF: doorFlag = CAR_DOOR_FLAG_LF; break;
			case CAR_DOOR_LR: doorFlag = CAR_DOOR_FLAG_LR; break;
			case CAR_DOOR_RF: doorFlag = CAR_DOOR_FLAG_RF; break;
			case CAR_DOOR_RR: doorFlag = CAR_DOOR_FLAG_RR; break;
			}
		}
		ped->m_pMyVehicle->m_nGettingOutFlags &= ~doorFlag;
		if (ped->m_pMyVehicle->pDriver == ped) {
			ped->m_pMyVehicle->RemoveDriver();
			ped->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
			if (ped->m_pMyVehicle->m_nDoorLock == CARLOCK_LOCKED_INITIALLY)
				ped->m_pMyVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
			if (ped->m_nPedType == PEDTYPE_COP && ped->m_pMyVehicle->IsLawEnforcementVehicle())
				ped->m_pMyVehicle->ChangeLawEnforcerState(false);
			if (ped->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
				if (Abs(ped->m_pMyVehicle->m_vecMoveSpeed.x) < 0.1f && Abs(ped->m_pMyVehicle->m_vecMoveSpeed.y) < 0.1f)
					((CBike *)ped->m_pMyVehicle)->bIsStanding = true;
			}
		} else
			ped->m_pMyVehicle->RemovePassenger(ped);
		if (ped->m_pMyVehicle->bIsBus && !ped->m_pMyVehicle->IsUpsideDown() && !ped->m_pMyVehicle->IsOnItsSide()) {
			ped->bUnk1A0_12 = true;
			if (!ped->bBusJacked)
				ped->SetMoveState(PEDMOVE_WALK);
		}
		CVector pos = ped->GetPosition();
		if (CGarages::IsPointWithinAnyGarage(pos))
			ped->m_pMyVehicle->bLightsOn = false;
	}
	if (ped->IsPlayer()) {
		AudioManager.PlayerJustLeftCar();
		ped->unk_1A4_4 = 4;
	}
	ped->ReplaceWeaponWhenExitingVehicle();
	ped->bOnBoat = false;
	if (ped->bBusJacked) {
		ped->SetFall(1500, ANIM_STD_HIGHIMPACT_BACK, false);
		ped->bBusJacked = false;
	}
	ped->m_nStoredMoveState = PEDMOVE_NONE;
	if (!ped->IsPlayer() && ped->CharCreatedBy != MISSION_CHAR && !startedToRun)
		ped->SetMoveState(PEDMOVE_WALK);
	ped->bHeldHostageInCar = false;
}

void
CPed::PedSetDraggedOutCarCB(CAnimBlendAssociation *dragAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	uint8 exitFlags = 0;
	int32 side; //! @bug not set for other doors (name ours)
	CAnimBlendAssociation *quickJackedAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)ped->m_rslObject, ANIM_STD_QUICKJACKED);
	ped->HoldPosition();
	bool quickJacked = quickJackedAssoc != NULL;
	if (dragAssoc && dragAssoc->animId == ANIM_BIKE_HIT && ped->m_pMyVehicle) {
		if (ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_RF) {
			CAnimManager::BlendAnimation(
				(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_BIKE_FALLOFF, 100.0f);
			ped->m_pMyVehicle->m_nGettingOutFlags &= ~(CAR_DOOR_FLAG_RF | CAR_DOOR_FLAG_LF);
			((CBike *)ped->m_pMyVehicle)->KnockOffRider(WEAPONTYPE_UNIDENTIFIED, 0, ped, true);
		} else {
			ped->m_pMyVehicle->m_nGettingOutFlags &= ~(CAR_DOOR_FLAG_RR | CAR_DOOR_FLAG_LR);
			CVector forward = ped->m_pMyVehicle->GetForward(); // not used
			((CBike *)ped->m_pMyVehicle)->KnockOffRider(WEAPONTYPE_BASEBALLBAT, 0, ped, true);
			ped->ApplyMoveForce(0.0f, 0.0f, -2.0f);
		}
		return;
	}
	if (ped->m_nPedState != PED_ARRESTED) {
		ped->m_nLastPedState = PED_NONE;
		if (dragAssoc)
			dragAssoc->blendDelta = -1000.0f;
	}
	ped->RestartNonPartialAnims();
	ped->m_pVehicleAnim = NULL;
	ped->m_pSeekTarget = NULL;
	if (ped->m_pMyVehicle && ped->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
		switch (ped->m_vehDoor) {
		case CAR_DOOR_LF:
		case CAR_WINDSCREEN:
			exitFlags = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
			side = 2;
			break;
		case CAR_DOOR_LR:
			exitFlags = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
			side = 4;
			break;
		case CAR_DOOR_RF:
			exitFlags = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
			side = 3;
			break;
		case CAR_DOOR_RR:
			exitFlags = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
			side = 5;
			break;
		}
	} else {
		switch (ped->m_vehDoor) {
		case CAR_DOOR_LF:
			exitFlags = CAR_DOOR_FLAG_LF;
			side = 2;
			break;
		case CAR_DOOR_LR:
			exitFlags = CAR_DOOR_FLAG_LR;
			side = 4;
			break;
		case CAR_DOOR_RF:
			exitFlags = CAR_DOOR_FLAG_RF;
			side = 3;
			break;
		case CAR_DOOR_RR:
			exitFlags = CAR_DOOR_FLAG_RR;
			side = 5;
			break;
		}
	}
	if (ped->m_pMyVehicle)
		ped->m_pMyVehicle->m_nGettingOutFlags &= ~exitFlags;
	if (ped->m_pMyVehicle) {
		if (ped->m_pMyVehicle->pDriver == ped) {
			ped->m_pMyVehicle->RemoveDriver();
			if (ped->m_pMyVehicle->m_nDoorLock == CARLOCK_LOCKED_INITIALLY)
				ped->m_pMyVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
			if (ped->m_nPedType == PEDTYPE_COP && ped->m_pMyVehicle->IsLawEnforcementVehicle())
				ped->m_pMyVehicle->ChangeLawEnforcerState(false);
		} else {
			for (int32 i = 0; i < ped->m_pMyVehicle->m_nNumMaxPassengers; i++) {
				if (ped->m_pMyVehicle->pPassengers[i] == ped) {
					ped->m_pMyVehicle->pPassengers[i] = NULL;
					ped->m_pMyVehicle->m_nNumPassengers--;
				}
			}
		}
	}
	ped->bInVehicle = false;
	if (ped->IsPlayer())
		AudioManager.PlayerJustLeftCar();

	if (ped->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE) {
		dragAssoc->SetDeleteCallback(PedSetDraggedOutCarPositionCB, ped);
		ped->m_fHealth = 0.0f;
		if (ped->bBodyPartJustCameOff && (side == 2 || side == 4))
			ped->SetDie(ANIM_STD_HIT_FLOOR_FRONT, 1000.0f, 0.5f);
		else
			ped->SetDie(ANIM_STD_HIT_FLOOR, 1000.0f, 0.5f);
		return;
	}
	if (quickJacked) {
		dragAssoc->SetDeleteCallback(PedSetQuickDraggedOutCarPositionCB, ped);
	} else {
		dragAssoc->SetDeleteCallback(PedSetDraggedOutCarPositionCB, ped);
		if (ped->CanSetPedState())
			CAnimManager::BlendAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_GET_UP, 1000.0f);
	}
	ped->ReplaceWeaponWhenExitingVehicle();
	ped->m_nStoredMoveState = PEDMOVE_NONE;
	ped->bVehExitWillBeInstant = false;
}

void
CPed::PedSetInCarCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CVehicle *veh = ped->m_pMyVehicle;
	// Pointless code
	if (!veh)
		return;
	ped->HoldPosition();
	if (veh->pDriver && veh->pDriver->m_nPedState == PED_DRIVING && !veh->bIsBus &&
		veh->pDriver->m_objective == OBJECTIVE_LEAVE_CAR &&
		(ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_nPedState == PED_CARJACK)) {
		if (ped->IsPlayer() || (ped->CharCreatedBy == MISSION_CHAR && !veh->pDriver->IsPlayer())) {
			CPed *driver = veh->pDriver;
			if (driver->CharCreatedBy != MISSION_CHAR) {
				driver->SetDead();
				veh->pDriver->FlagToDestroyWhenNextProcessed();
				veh->pDriver = NULL;
			} else {
				PedSetOutCarCB(NULL, driver);
				if (driver->m_pMyVehicle)
					driver->PositionPedOutOfCollision();
				else {
					driver->m_pMyVehicle = veh;
					driver->PositionPedOutOfCollision();
					driver->m_pMyVehicle = NULL;
				}
				veh->pDriver = NULL;
			}
		} else {
			ped->QuitEnteringCar();
			return;
		}
	}
	if (ped->bRemoveMeWhenIGotIntoCar) {
		ped->bRemoveMeWhenIGotIntoCar = false;
		ped->bRemoveFromWorld = true;
	}
	if (ped->bCollectBusFare) {
		ped->bCollectBusFare = false;
		CPlayerPed *player = FindPlayerPed();
		if (player)
			player->m_nLastBusFareCollected += 5;
	}
	if (!veh || veh->GetStatus() == STATUS_WRECKED || ped->m_nPedState == PED_DIE || ped->m_nPedState == PED_DEAD)
		return;
	ped->bInVehicle = true;
	if (ped->m_nPedType == PEDTYPE_PROSTITUTE) {
		if (veh->pDriver) {
			if (veh->pDriver->IsPlayer() && ped->CharCreatedBy == RANDOM_CHAR) {
				CWorld::Players[CWorld::PlayerInFocus].m_nSexFrequency = 1000;
				CWorld::Players[CWorld::PlayerInFocus].m_nNextSexMoneyUpdateTime =
					CTimer::GetTimeInMilliseconds() + 1000;
				CWorld::Players[CWorld::PlayerInFocus].m_nNextSexFrequencyUpdateTime =
					CTimer::GetTimeInMilliseconds() + 3000;
				CWorld::Players[CWorld::PlayerInFocus].m_pHooker = (CCivilianPed *)ped;
			}
		}
	}
	if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_nPedState == PED_CARJACK)
		veh->bIsBeingCarJacked = false;
	if (veh->m_nNumGettingIn)
		--veh->m_nNumGettingIn;
	if (ped->IsPlayer() && ((CPlayerPed *)ped)->m_bAdrenalineActive)
		((CPlayerPed *)ped)->ClearAdrenaline();
	if (veh->m_vehType == VEHICLE_TYPE_BOAT) {
		if (ped->IsPlayer()) {
			CCarCtrl::RegisterVehicleOfInterest(veh);
			if (veh->GetStatus() == STATUS_SIMPLE) {
				veh->m_vecMoveSpeed = CVector(0.0f, 0.0f, -0.00001f);
				veh->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
			}
			veh->SetStatus(STATUS_PLAYER);
			AudioManager.PlayerJustGotInCar();
		}
		veh->SetDriver(ped);
		if (!veh->bEngineOn)
			veh->bEngineOn = true;
		ped->SetPedState(PED_DRIVING);
		ped->StopNonPartialAnims();
		ped->RemoveWeaponWhenEnteringVehicle();
		return;
	}
	if (ped->m_pVehicleAnim)
		ped->m_pVehicleAnim->blendDelta = -1000.0f;
	ped->bDoBloodyFootprints = false;
	if (veh->m_nAlarmState == 0xFFFF)
		veh->m_nAlarmState = 15000;
	if (ped->IsPlayer()) {
		if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || veh->m_vehType == VEHICLE_TYPE_BIKE) {
			if (veh->GetStatus() == STATUS_SIMPLE) {
				veh->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
				veh->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
			}
			veh->SetStatus(STATUS_PLAYER);
		}
		AudioManager.PlayerJustGotInCar();
	} else if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		if (veh->GetStatus() == STATUS_SIMPLE) {
			veh->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			veh->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
		}
		veh->SetStatus(STATUS_PHYSICS);
	}
	if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		for (int i = 0; i < veh->m_nNumMaxPassengers; ++i) {
			if (veh->pPassengers[i] && !veh->pPassengers[i]->bStayInCarOnJack &&
				!veh->pPassengers[i]->bHeldHostageInCar && (veh->pPassengers[i]->m_leader != ped || !ped->bIsLeader)) {
				veh->pPassengers[i]->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
				veh->pPassengers[i]->m_leaveCarTimer = CTimer::GetTimeInMilliseconds();
			}
		}
	}
	if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER || ped->m_nPedState == PED_CARJACK) {
		veh->SetDriver(ped);
		if (veh->VehicleCreatedBy == PARKED_VEHICLE) {
			veh->VehicleCreatedBy = RANDOM_VEHICLE;
			++CCarCtrl::NumRandomCars;
			--CCarCtrl::NumParkedCars;
		}
		if (veh->bIsAmbulanceOnDuty) {
			veh->bIsAmbulanceOnDuty = false;
			--CCarCtrl::NumAmbulancesOnDuty;
		}
		if (veh->bIsFireTruckOnDuty) {
			veh->bIsFireTruckOnDuty = false;
			--CCarCtrl::NumFiretrucksOnDuty;
		}
		if (ped->m_nPedType == PEDTYPE_COP && veh->IsLawEnforcementVehicle())
			veh->ChangeLawEnforcerState(true);
		if (!veh->bEngineOn) {
			veh->bEngineOn = true;
			DMAudio.PlayOneShot(veh->m_audioEntityId, SOUND_CAR_ENGINE_START, 1.0f);
		}
		if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER && ped->CharCreatedBy == RANDOM_CHAR &&
			ped != FindPlayerPed() && ped->m_nPedType != PEDTYPE_EMERGENCY) {
			CCarCtrl::JoinCarWithRoadSystem(veh);
			veh->AutoPilot.m_nCarMission = MISSION_CRUISE;
			veh->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			veh->AutoPilot.m_nCruiseSpeed = 25;
			veh->AutoPilot.m_nTempAction = TEMPACT_NONE;
		}
		ped->SetPedState(PED_DRIVING);
		if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
			if (ped->m_prevObjective == OBJECTIVE_RUN_TO_AREA || ped->m_prevObjective == OBJECTIVE_SPRINT_TO_AREA ||
				ped->m_prevObjective == OBJECTIVE_GOTO_CHAR_ON_FOOT ||
				ped->m_prevObjective == OBJECTIVE_KILL_CHAR_ON_FOOT)
				ped->m_prevObjective = OBJECTIVE_NONE;
			ped->RestorePreviousObjective();
		}
	} else {
		bool leaveCar = false;
		bool slowDown = false;
		if (ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER && veh->pDriver && ped->CharCreatedBy == RANDOM_CHAR)
			slowDown = true;
		if (ped->m_nPedState == PED_CARJACK && ped->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
			if (!veh->pPassengers[0])
				veh->AddPassenger(ped, 0);
			else
				veh->AddPassenger(ped);
			leaveCar = true;
			slowDown = false;
		} else if (veh->m_vehType == VEHICLE_TYPE_BIKE)
			veh->AddPassenger(ped, 0);
		else if (veh->bIsBus)
			veh->AddPassenger(ped);
		else {
			switch (ped->m_vehDoor) {
			case CAR_DOOR_LR: veh->AddPassenger(ped, 1); break;
			case CAR_DOOR_RF: veh->AddPassenger(ped, 0); break;
			case CAR_DOOR_RR: veh->AddPassenger(ped, 2); break;
			default: veh->AddPassenger(ped); break;
			}
		}
		ped->SetPedState(PED_DRIVING);
		if (ped->m_prevObjective == OBJECTIVE_RUN_TO_AREA || ped->m_prevObjective == OBJECTIVE_SPRINT_TO_AREA ||
			ped->m_prevObjective == OBJECTIVE_GOTO_CHAR_ON_FOOT || ped->m_prevObjective == OBJECTIVE_KILL_CHAR_ON_FOOT)
			ped->m_prevObjective = OBJECTIVE_NONE;
		ped->RestorePreviousObjective();
		if (leaveCar)
			ped->SetObjective(OBJECTIVE_LEAVE_CAR, veh);
		if (slowDown)
			veh->AutoPilot.m_nCruiseSpeed = 17;
	}
	uint8 doorFlag;
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		if (ped->m_vehDoor == CAR_DOOR_LF || ped->m_vehDoor == CAR_DOOR_RF || ped->m_vehDoor == CAR_WINDSCREEN)
			doorFlag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_RF;
		else if (ped->m_vehDoor == CAR_DOOR_LR || ped->m_vehDoor == CAR_DOOR_RR)
			doorFlag = CAR_DOOR_FLAG_LR | CAR_DOOR_FLAG_RR;
	} else {
		switch (ped->m_vehDoor) {
		case CAR_DOOR_LF:
			if (veh->m_nNumMaxPassengers)
				doorFlag = CAR_DOOR_FLAG_LF;
			else
				doorFlag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
			break;
		case CAR_DOOR_LR:
			if (veh->m_nNumMaxPassengers)
				doorFlag = CAR_DOOR_FLAG_LR;
			else
				doorFlag = CAR_DOOR_FLAG_LF | CAR_DOOR_FLAG_LR;
			break;
		case CAR_DOOR_RF: doorFlag = CAR_DOOR_FLAG_RF; break;
		case CAR_DOOR_RR: doorFlag = CAR_DOOR_FLAG_RR; break;
		}
	}
	veh->m_nGettingInFlags &= ~doorFlag;
	if (veh->bIsBus && !veh->m_nGettingInFlags)
		((CAutomobile *)veh)->SetBusDoorTimer(1000, 1);
	switch (ped->m_objective) {
	case OBJECTIVE_KILL_CHAR_ON_FOOT:
	case OBJECTIVE_KILL_CHAR_ANY_MEANS:
	case OBJECTIVE_LEAVE_CAR:
	case OBJECTIVE_FOLLOW_CAR_IN_CAR:
	case OBJECTIVE_GOTO_AREA_ANY_MEANS:
	case OBJECTIVE_GOTO_AREA_ON_FOOT:
	case OBJECTIVE_RUN_TO_AREA:
	case OBJECTIVE_GOTO_SEAT_ON_FOOT:
	case OBJECTIVE_GOTO_ATM_ON_FOOT:
	case OBJECTIVE_GOTO_BUS_STOP_ON_FOOT:
	case OBJECTIVE_GOTO_PIZZA_ON_FOOT:
	case OBJECTIVE_GOTO_SHELTER_ON_FOOT:
	case OBJECTIVE_SPRINT_TO_AREA:
	case OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT: break;
	default: ped->SetObjective(OBJECTIVE_NONE);
	}
	ped->AddInCarAnims(veh, veh->pDriver == ped);
	if (veh->bIsBus)
		ped->bRenderPedInCar = false;
	// FIX: RegisterVehicleOfInterest not just registers the vehicle, but also updates register time. So remove the
	// IsThisVehicleInteresting check.
	if (ped->IsPlayer() && !CCarCtrl::IsThisVehicleInteresting(veh) && veh->VehicleCreatedBy != MISSION_VEHICLE) {
		CCarCtrl::RegisterVehicleOfInterest(veh);
		if (!veh->bHasBeenOwnedByPlayer && veh->VehicleCreatedBy != MISSION_VEHICLE)
			CEventList::RegisterEvent(EVENT_STEAL_CAR, EVENT_ENTITY_VEHICLE, veh, ped, 1500);
		veh->bHasBeenOwnedByPlayer = true;
	}
	ped->bChangedSeat = true;
}

bool
CPed::CanBeDeleted()
{
	if (bInVehicle)
		return false;
	switch (CharCreatedBy) {
	case RANDOM_CHAR: return true;
	case MISSION_CHAR: return false;
	case 0:
	default: return true;
	}
}

bool
CPed::CanBeDeletedEvenInVehicle()
{
	switch (CharCreatedBy) {
	case RANDOM_CHAR: return true;
	case MISSION_CHAR: return false;
	case 0:
	default: return true;
	}
}

void
CPed::AddWeaponModel(int32 id)
{
	if (id == -1)
		return;
	CBaseModelInfo *modelInfo = CModelInfo::GetModelInfo(id);
	if (m_pWeaponModel)
		RemoveWeaponModel(-1);
	if (modelInfo->m_chunk == nil)
		for (int32 i = 0; i < 100; i++)
			debugstub("WEAPON MODEL %i NOT LOADED!!!", id);
	m_pWeaponModel = (RslElement *)modelInfo->CreateInstance();
	modelInfo->AddRef();
	m_wepModelID = id;
	if (IsPlayer() && id == MI_MINIGUN) {
		modelInfo = CModelInfo::GetModelInfo(MI_MINIGUN2);
		((CPlayerPed *)this)->m_pMinigunTopAtomic = (RslElement *)modelInfo->CreateInstance();
	}
}

void
CPed::RemoveWeaponModel(int32 modelId)
{
	if (m_pWeaponModel) {
		if (modelId == -1 ||
			CVisibilityComponents::GetElementModelInfo(m_pWeaponModel) == CModelInfo::GetModelInfo(modelId)) {
			CVisibilityComponents::GetElementModelInfo(m_pWeaponModel)->RemoveRef();
			RslNode *node = RslElementGetNode(m_pWeaponModel);
			RslElementDestroy(m_pWeaponModel);
			RslNodeDestroy(node);
			m_pWeaponModel = nil;
		}
	}
	if (IsPlayer() && (modelId == -1 || modelId == MI_MINIGUN)) {
		CPlayerPed *player = (CPlayerPed *)this;
		if (player->m_pMinigunTopAtomic) {
			RslNode *node = RslElementGetNode(player->m_pMinigunTopAtomic);
			RslElementDestroy(player->m_pMinigunTopAtomic);
			RslNodeDestroy(node);
			player->m_pMinigunTopAtomic = nil;
		}
	}
	m_wepModelID = -1;
}

void
CPed::RequestDelayedWeapon()
{
	if (m_delayedWeapon != WEAPONTYPE_UNIDENTIFIED) {
		const int32 modelId1 = CWeaponInfo::GetWeaponInfo(m_delayedWeapon)->m_nModelId;
		const int32 modelId2 = CWeaponInfo::GetWeaponInfo(m_delayedWeapon)->m_nModel2Id;
		if (modelId1 != -1)
			CStreaming::RequestModel(modelId1, STREAMFLAGS_DEPENDENCY);
		if (modelId2 != -1)
			CStreaming::RequestModel(modelId2, STREAMFLAGS_DEPENDENCY);
		if ((modelId1 == -1 || CStreaming::HasModelLoaded(modelId1)) &&
			(modelId2 == -1 || CStreaming::HasModelLoaded(modelId2))) {
			GiveWeapon(m_delayedWeapon, m_delayedWeaponAmmo, true);
			m_delayedWeapon = WEAPONTYPE_UNIDENTIFIED;
		}
	}
}

void
CPed::GiveDelayedWeapon(eWeaponType weapon, uint32 ammo)
{
	m_delayedWeapon = weapon;
	m_delayedWeaponAmmo = ammo;
	RequestDelayedWeapon();
}

int32
CPed::GiveWeapon(eWeaponType weaponType, uint32 ammo, bool unused)
{
	int32 slot = GetWeaponSlot(weaponType);
	if (m_weapons[slot].m_eWeaponType == weaponType) {
		m_weapons[slot].m_nAmmoTotal += ammo;
		if (weaponType < WEAPONTYPE_TOTALWEAPONS && weaponType > WEAPONTYPE_UNARMED &&
			CWeaponInfo::ms_aMaxAmmoForWeapon[weaponType] >= 0)
			m_weapons[slot].m_nAmmoTotal =
				Min(m_weapons[slot].m_nAmmoTotal, CWeaponInfo::ms_aMaxAmmoForWeapon[weaponType]);
		else
			m_weapons[slot].m_nAmmoTotal = Min(m_weapons[slot].m_nAmmoTotal, 99999);
		if (m_weapons[slot].m_nAmmoTotal >= 10000 && m_weapons[slot].m_nAmmoTotal < 30000)
			m_weapons[slot].m_nAmmoTotal = 9999;
		m_weapons[slot].Reload();
		if (m_weapons[slot].m_eWeaponState == WEAPONSTATE_OUT_OF_AMMO && m_weapons[slot].m_nAmmoTotal > 0)
			m_weapons[slot].m_eWeaponState = WEAPONSTATE_READY;
	} else {
		if (m_weapons[slot].m_eWeaponType != WEAPONTYPE_UNARMED) {
			if (slot == 4 || slot == 5 || slot == 6) {
				ammo += m_weapons[slot].m_nAmmoTotal;
				if (ammo >= 10000 && ammo < 30000)
					ammo = 9999;
			}
			RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(m_weapons[slot].m_eWeaponType)->m_nModelId);
			m_weapons[slot].Shutdown();
		}
		CWeapon *weapon = &m_weapons[slot];
		weapon->Initialise(weaponType, ammo);
		if (slot == m_currentWeapon && !bInVehicle)
			AddWeaponModel(CWeaponInfo::GetWeaponInfo(weapon->m_eWeaponType)->m_nModelId);
	}
	if (m_weapons[slot].m_eWeaponState != WEAPONSTATE_OUT_OF_AMMO)
		m_weapons[slot].m_eWeaponState = WEAPONSTATE_READY;
	return slot;
}

int
CPed::GetWeaponSlot(eWeaponType weaponType)
{
	return CWeaponInfo::GetWeaponInfo(weaponType)->m_nWeaponSlot;
}

void
CPed::SetCurrentWeapon(int32 slot)
{
	if (slot == -1)
		return;
	if (GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED)
		RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
	m_currentWeapon = slot;
	CPlayerPed *player = FindPlayerPed();
	if (player && IsPlayer())
		player->m_nSelectedWepSlot = m_currentWeapon;
	if (m_weapons[slot].m_eWeaponType != WEAPONTYPE_UNARMED)
		AddWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
}

void
CPed::SetCurrentWeapon(eWeaponType weaponType)
{
	SetCurrentWeapon(GetWeaponSlot(weaponType));
}

void
CPed::GrantAmmo(eWeaponType weaponType, uint32 ammo)
{
	int32 slot = GetWeaponSlot(weaponType);
	if (slot == -1)
		return;
	m_weapons[slot].m_nAmmoTotal += ammo;
	if (weaponType < WEAPONTYPE_TOTALWEAPONS && weaponType > WEAPONTYPE_UNARMED &&
		CWeaponInfo::ms_aMaxAmmoForWeapon[weaponType] >= 0)
		m_weapons[slot].m_nAmmoTotal = Min(m_weapons[slot].m_nAmmoTotal, CWeaponInfo::ms_aMaxAmmoForWeapon[weaponType]);
	else
		m_weapons[slot].m_nAmmoTotal = Min(m_weapons[slot].m_nAmmoTotal, 99999);
	if (m_weapons[slot].m_nAmmoTotal >= 10000 && m_weapons[slot].m_nAmmoTotal < 30000)
		m_weapons[slot].m_nAmmoTotal = 9999;
	if (m_weapons[slot].m_eWeaponState == WEAPONSTATE_OUT_OF_AMMO && m_weapons[slot].m_nAmmoTotal > 0)
		m_weapons[slot].m_eWeaponState = WEAPONSTATE_READY;
}

void
CPed::SetAmmo(eWeaponType weaponType, uint32 ammo)
{
	int32 slot = GetWeaponSlot(weaponType);
	if (slot == -1)
		return;
	m_weapons[slot].m_nAmmoTotal = ammo;
	if (weaponType < WEAPONTYPE_TOTALWEAPONS && weaponType > WEAPONTYPE_UNARMED &&
		CWeaponInfo::ms_aMaxAmmoForWeapon[weaponType] >= 0)
		m_weapons[slot].m_nAmmoTotal = Min(m_weapons[slot].m_nAmmoTotal, CWeaponInfo::ms_aMaxAmmoForWeapon[weaponType]);
	else
		m_weapons[slot].m_nAmmoTotal = Min(m_weapons[slot].m_nAmmoTotal, 99999);
	if (m_weapons[slot].m_nAmmoTotal >= 10000 && m_weapons[slot].m_nAmmoTotal < 30000)
		m_weapons[slot].m_nAmmoTotal = 9999;
	if (m_weapons[slot].m_eWeaponState == WEAPONSTATE_OUT_OF_AMMO && m_weapons[slot].m_nAmmoTotal > 0)
		m_weapons[slot].m_eWeaponState = WEAPONSTATE_READY;
}

void
CPed::ClearWeapons()
{
	RemoveWeaponModel(-1);
	for (int16 i = 0; i < TOTAL_WEAPON_SLOTS; i++)
		m_weapons[i].Shutdown();
	SetCurrentWeapon(WEAPONTYPE_UNARMED);
}

void
CPed::RemoveWeaponWhenEnteringVehicle()
{
	bool canDriveBy = false;
	if (IsPlayer() && m_weapons[5].m_eWeaponType != WEAPONTYPE_UNARMED && m_weapons[5].m_nAmmoTotal > 0)
		canDriveBy = ((CPlayerPed *)this)->GetPlayerInfoForThisPlayerPed()->m_bDriveByAllowed != 0;
	if (m_storedWeapon == WEAPONTYPE_UNIDENTIFIED)
		m_storedWeapon = GetWeapon()->m_eWeaponType;
	if (canDriveBy && (!CDarkel::FrenzyOnGoing() || CDarkel::WeaponType == 42))
		SetCurrentWeapon(GetWeapon(5).m_eWeaponType);
	else {
		RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
		SetCurrentWeapon(WEAPONTYPE_UNARMED);
	}
}

void
CPed::ReplaceWeaponWhenExitingVehicle()
{
	if (!IsPlayer() || GetWeaponSlot(GetWeapon()->m_eWeaponType) != WEAPONSLOT_SUBMACHINEGUN)
		AddWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
	if (m_storedWeapon != WEAPONTYPE_UNIDENTIFIED) {
		SetCurrentWeapon(m_storedWeapon);
		m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
	}
}

void
CPed::PreRender()
{
	CShadows::StoreShadowForPed(this, pTimeCycle->m_fShadowDisplacementX[pTimeCycle->m_CurrentStoredValue],
		pTimeCycle->m_fShadowDisplacementY[pTimeCycle->m_CurrentStoredValue],
		pTimeCycle->m_fShadowFrontX[pTimeCycle->m_CurrentStoredValue],
		pTimeCycle->m_fShadowFrontY[pTimeCycle->m_CurrentStoredValue],
		pTimeCycle->m_fShadowSideX[pTimeCycle->m_CurrentStoredValue],
		pTimeCycle->m_fShadowSideY[pTimeCycle->m_CurrentStoredValue]);
	UpdateRslTAnim();
	bool bIsWindModifierTurnedOn = false;
	float fAnyDirectionShift = 1.0f;
	bool bIsPedDrivingBikeOrOpenTopCar = false;
	if (IsPlayer() && CWindModifiers::FindWindModifier(GetPosition(), &fAnyDirectionShift, &fAnyDirectionShift) &&
		!CCullZones::PlayerNoRain())
		bIsWindModifierTurnedOn = true;
	if (GetPedState() == PED_DRIVING && m_pMyVehicle) {
		if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE)
			bIsPedDrivingBikeOrOpenTopCar = true;
	}
	if (bIsWindModifierTurnedOn || bIsPedDrivingBikeOrOpenTopCar) {
		float fWindMult = 0.0f;
		if (bIsPedDrivingBikeOrOpenTopCar) {
			fWindMult = DotProduct(m_pMyVehicle->m_vecMoveSpeed, m_pMyVehicle->GetForward());
			if (fWindMult > 0.4f) {
				float volume = (fWindMult - 0.4f) * (1.0f / 0.6f);
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_SHIRT_WIND_FLAP, volume);
			}
		}
		if (bIsWindModifierTurnedOn) {
			float shift = Abs(fAnyDirectionShift - 1.0f);
			if (shift > fWindMult)
				fWindMult = shift;
		}
		int32 idx;
		RslV3 scale;
		scale.x = CGeneral::GetRandomNumberInRange(1.0f - fWindShake1 * fWindMult, fWindShake1 * fWindMult + 1.0f);
		scale.y = CGeneral::GetRandomNumberInRange(1.0f - fWindShake1 * fWindMult, fWindShake1 * fWindMult + 1.0f);
		scale.z = CGeneral::GetRandomNumberInRange(1.0f - fWindShake1 * fWindMult, fWindShake1 * fWindMult + 1.0f);
		RslTAnimTree *hier = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
		idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_NECK));
		RslMatrix *neck = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslMatrixScale(neck, &scale, rslCOMBINEPRECONCAT);
		scale.x = CGeneral::GetRandomNumberInRange(1.0f - fWindShake2 * fWindMult, fWindShake2 * fWindMult + 1.0f);
		scale.y = CGeneral::GetRandomNumberInRange(1.0f - fWindShake2 * fWindMult, fWindShake2 * fWindMult + 1.0f);
		scale.z = CGeneral::GetRandomNumberInRange(1.0f - fWindShake2 * fWindMult, fWindShake2 * fWindMult + 1.0f);
		idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_CLAVICLEL));
		RslMatrix *clavicleL = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslMatrixScale(clavicleL, &scale, rslCOMBINEPRECONCAT);
		idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_CLAVICLER));
		RslMatrix *clavicleR = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslMatrixScale(clavicleR, &scale, rslCOMBINEPRECONCAT);
		idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_MID));
		RslMatrix *mid = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslMatrixScale(mid, &scale, rslCOMBINEPRECONCAT);
		scale.x = CGeneral::GetRandomNumberInRange(1.0f - fWindShake3 * fWindMult, fWindShake3 * fWindMult + 1.0f);
		scale.y = CGeneral::GetRandomNumberInRange(1.0f - fWindShake3 * fWindMult, fWindShake3 * fWindMult + 1.0f);
		scale.z = CGeneral::GetRandomNumberInRange(1.0f - fWindShake3 * fWindMult, fWindShake3 * fWindMult + 1.0f);
		idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_UPPERARML));
		RslMatrix *upperArmL = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslMatrixScale(upperArmL, &scale, rslCOMBINEPRECONCAT);
		idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_UPPERARMR));
		RslMatrix *upperArmR = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslMatrixScale(upperArmR, &scale, rslCOMBINEPRECONCAT);
	}
	if (bNastyLimbsCheat) {
		float headScale = 2.5f;
		RslTAnimTree *hier = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
		int32 idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_HEAD));
		RslMatrix *head = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslV3 scale = { 0.0f, 0.0f, 0.0f };
		scale.x = headScale;
		scale.y = headScale;
		scale.z = headScale;
		RslMatrixScale(head, &scale, rslCOMBINEPRECONCAT);
	}
	if (bBodyPartJustCameOff && m_bodyPartBleeding == PED_HEAD) {
		// scale head to 0 if shot off
		RslTAnimTree *hier = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
		int32 idx = RslTAnimIDGetIndex(hier, ConvertPedNode2BoneTag(PED_HEAD));
		RslMatrix *head = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslV3 zero = { 0.0f, 0.0f, 0.0f };
		RslMatrixScale(head, &zero, rslCOMBINEPRECONCAT);
	}
	if (bBodyPartJustCameOff && bIsPedDieAnimPlaying && m_bodyPartBleeding != -1 &&
		(CTimer::GetFrameCounter() & 7) > 3) {
		CVector bloodPos(0.0f, 0.0f, 0.0f);
		CVector bloodDir(0.0f, 0.0f, 0.0f);
		RslTAnimTree *hier = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
		int32 idx = RslTAnimIDGetIndex(hier, m_pFrames[m_bodyPartBleeding]->nodeID);
		RslMatrix *mats = RslTAnimTreeGetMatrixArray(hier);
		RslV3TransformPoints(&bloodPos, &bloodPos, 1, &mats[idx]);
		switch (m_bodyPartBleeding) {
		case PED_HEAD: bloodDir = GetUp() * 0.1f; break;
		case PED_UPPERARML: bloodDir = GetRight() * -0.04f + GetUp() * 0.04f; break;
		case PED_UPPERARMR: bloodDir = GetRight() * 0.04f + GetUp() * 0.04f; break;
		case PED_UPPERLEGL:
		case PED_UPPERLEGR: bloodDir = GetForward() * 0.05f + GetUp() * 0.04f; break;
		default: bloodDir = CVector(0.0f, 0.0f, 0.0f); break;
		}
		for (uint8 i = 0; i < 4; i++)
			CParticle::AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, bloodDir, NULL, 0.0f, 0, 0, 0, 0);
	}
	if (CWeather::Rain > 0.3f && TheCamera.SoundDistUp > 15.0f) {
		bool bNear = (TheCamera.GetPosition() - GetPosition()).Magnitude() < 25.0f;
		if (bNear) {
			bool doSplashUp = true;
			CColModel *ourCol = CModelInfo::GetColModel(GetModelIndex());
			CVector speed = FindPlayerSpeed();
			if (Abs(speed.x) > 0.05f || Abs(speed.y) > 0.05f || m_nPedState == PED_FALL || m_nPedState == PED_DIE ||
				m_nPedState == PED_DEAD || m_nPedState == PED_ATTACK || m_nPedState == PED_FIGHT ||
				!IsPedHeadAbovePos(0.3f))
				doSplashUp = false;
			else if (RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE_TIRED))
				doSplashUp = false;
			int32 numSpheres = ourCol->numSpheres;
			if (doSplashUp) {
				for (int32 i = 0; i < numSpheres; i++) {
					CColSphere *sphere = &ourCol->spheres[i];
					switch (sphere->surface.piece) {
					case PEDPIECE_LEFTARM:
					case PEDPIECE_RIGHTARM:
					case PEDPIECE_HEAD: {
						CVector worldPos = GetMatrix() * CVector(sphere->center);
						worldPos.z += sphere->radius * 0.7f;
						CVector splashPos = worldPos;
						splashPos.x += CGeneral::GetRandomNumberInRange(-0.15f, 0.15f);
						splashPos.y += CGeneral::GetRandomNumberInRange(-0.15f, 0.15f);
						CParticle::AddParticle(PARTICLE_RAIN_SPLASHUP, splashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.0f,
							0, 0, CGeneral::GetRandomNumber() & 1, 0);
						break;
					}
					}
				}
			}
		}
	}
}

void
CPed::Render()
{
	if (bInVehicle && m_pMyVehicle && m_nPedState != PED_EXIT_CAR && m_nPedState != PED_DRAG_FROM_CAR &&
		m_pMyVehicle->m_vehType != VEHICLE_TYPE_BIKE && !IsPlayer()) {
		if (!bRenderPedInCar)
			return;
		CCamera *cam = &TheCamera;
		float camDistSq = (cam->GetPosition() - GetPosition()).MagnitudeSqr();
		if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT || m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
			if (cam->LODDistMultiplier * SQR(40.0f) * cam->LODDistMultiplier < camDistSq)
				return;
		} else {
			if (cam->LODDistMultiplier * SQR(25.0f) * cam->LODDistMultiplier < camDistSq)
				return;
		}
	}
	CEntity::Render();
	if (m_pWeaponModel) {
		RslTAnimTree *hier = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
		int32 idx = RslTAnimIDGetIndex(hier, m_pFrames[PED_HANDR]->nodeID);
		RslMatrix *mat = &RslTAnimTreeGetMatrixArray(hier)[idx];
		RslNode *frame = RslElementGetNode(m_pWeaponModel);
		RslMatrix *handMat = RslNodeGetMatrix(frame);
		*handMat = *mat;
		RslNodeUpdateObjects(frame);
		RslElementRender(m_pWeaponModel);
		if (IsPlayer()) {
			CPlayerPed *player = (CPlayerPed *)this;
			if (player->m_pMinigunTopAtomic) {
				frame = RslElementGetNode(player->m_pMinigunTopAtomic);
				RslMatrix *topMat = RslNodeGetMatrix(frame);
				*topMat = *mat;
				player->m_fGunSpinAngle += player->m_fGunSpinSpeed * CTimer::GetTimeStep();
				if (player->m_fGunSpinAngle > TWOPI)
					player->m_fGunSpinAngle -= TWOPI;
				CMatrix mgTopMat;
				mgTopMat.Attach(topMat, false);
				CMatrix localAdjMat;
				localAdjMat.SetRotateX(player->m_fGunSpinAngle);
				localAdjMat.Rotate(DEGTORAD(-4.477f) * vecTestTemp.x, DEGTORAD(29.731f) * vecTestTemp.y,
					DEGTORAD(1.064f) * vecTestTemp.z);
				localAdjMat.Translate(CVector(0.829f, -0.001f, 0.226f));
				mgTopMat = mgTopMat * localAdjMat;
				mgTopMat.UpdateRW();
				RslNodeUpdateObjects(frame);
				RslElementRender(player->m_pMinigunTopAtomic);
			}
		}
	}
}

void
CPed::SetIdleAndResetAnim()
{
	SetIdle();
	for (CAnimBlendAssociation *assoc = GetAnimData((RslElementGroup *)m_rslObject)->firstAssoc; assoc;
		assoc = assoc->next)
		assoc->blendDelta = -1000.0f;
	CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE);
	unk_1A4_4 = 4;
}

void
CPed::SetIdle()
{
	if (m_nPedState != PED_IDLE && m_nPedState != PED_MUG && m_nPedState != PED_FLEE_ENTITY) {
		if (m_nPedState == PED_AIM_GUN)
			ClearPointGunAt();
		SetPedState(PED_IDLE);
		SetMoveState(PEDMOVE_STILL);
		m_nLastPedState = PED_NONE;
	}
	if (m_nWaitState == WAITSTATE_FALSE) {
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(2000, 4000);
	}
}

void
CPed::Idle()
{
	if (bUnk1A0_12) {
		bUnk1A0_12 = false;
		m_fRotationCur += PI;
		m_fRotationDest = m_fRotationCur;
	}
	if (m_pMyVehicle && m_pMyVehicle->m_nGettingOutFlags && m_vehDoor) {
		uint8 doorFlag;
		switch (m_vehDoor) {
		case CAR_DOOR_LF: doorFlag = CAR_DOOR_FLAG_LF; break;
		case CAR_DOOR_LR: doorFlag = CAR_DOOR_FLAG_LR; break;
		case CAR_DOOR_RF: doorFlag = CAR_DOOR_FLAG_RF; break;
		case CAR_DOOR_RR: doorFlag = CAR_DOOR_FLAG_RR; break;
		}
		if (m_pMyVehicle->m_nGettingOutFlags & doorFlag) {
			if (m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT) {
				CVector doorPos, doorDist;
				doorPos = GetPositionToOpenCarDoor(m_pMyVehicle, m_vehDoor, this);
				doorDist = GetPosition() - doorPos;
				if (doorDist.MagnitudeSqr() < sq(0.5f)) {
					SetMoveState(PEDMOVE_WALK);
					return;
				}
			}
		}
	}
	if (m_nMoveState != PEDMOVE_STILL && !IsPlayer())
		SetMoveState(PEDMOVE_STILL);
	m_moved = CVector2D(0.0f, 0.0f);
}

void
CPed::ClearPause()
{
	RestorePreviousState();
}

void
CPed::Pause()
{
	m_moved = CVector2D(0.0f, 0.0f);
	if (CTimer::GetTimeInMilliseconds() > m_leaveCarTimer)
		ClearPause();
}

void
CPed::SetFall(int extraTime, AnimationId animId, uint8 evenIfNotInControl)
{
	CAnimBlendAssociation *fallAssoc = NULL;
	if (m_attachedTo)
		return;
	if (!IsPedInControl() && (!evenIfNotInControl || GetPedState() == PED_DIE || GetPedState() == PED_DEAD))
		return;
	ClearLookFlag();
	ClearAimFlag();
	SetStoredState();
	SetPedState(PED_FALL);
	if (animId != ANIM_STD_NUM) {
		fallAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, animId);
		if (fallAssoc) {
			fallAssoc->SetCurrentTime(0.0f);
			fallAssoc->blendAmount = 0.0f;
			fallAssoc->blendDelta = 8.0f;
			fallAssoc->SetRun();
		} else
			fallAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, animId, 8.0f);
		if (animId == ANIM_STD_BIKE_FALLBACK)
			fallAssoc->SetCurrentTime(0.4f);
	} else if (IsPlayer()) {
		fallAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_ROLLOUT_LHS);
		if (!fallAssoc)
			fallAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_ROLLOUT_RHS);
	}
	if (extraTime == -1)
		m_getUpTimer = -1;
	else if (IsPlayer() && fallAssoc) {
		if (fallAssoc->GetAnimId() == ANIM_STD_ROLLOUT_LHS || fallAssoc->GetAnimId() == ANIM_STD_ROLLOUT_RHS) {
			float length = fallAssoc->hierarchy->totalLength;
			float time = fallAssoc->currentTime;
			float t = CTimer::GetTimeInMilliseconds() + 1000.0f * length - 1000.0f * time + 100.0f;
			m_getUpTimer = t;
		} else {
			float length = fallAssoc->hierarchy->totalLength;
			float t = CTimer::GetTimeInMilliseconds() + 1000.0f * length + 500.0f;
			m_getUpTimer = t;
		}
	} else if (fallAssoc) {
		float length = fallAssoc->hierarchy->totalLength;
		float t = CTimer::GetTimeInMilliseconds();
		m_getUpTimer = t + 1000.0f * length + extraTime + (m_randomSeed + CTimer::GetFrameCounter()) % 1000;
	} else
		m_getUpTimer =
			CTimer::GetTimeInMilliseconds() + 1000 + extraTime + (m_randomSeed + CTimer::GetFrameCounter()) % 1000;
	bFallenDown = true;
}

void
CPed::ClearFall()
{
	SetGetUp();
}

void
CPed::Fall()
{
	CAnimBlendAssociation *firstPartialAssoc, *fallAssoc;
	if (m_getUpTimer != 0xFFFFFFFF && bIsStanding && CTimer::GetTimeInMilliseconds() > m_getUpTimer)
		ClearFall();
	if (IsPlayer() && (bKnockedUpIntoAir || bKnockedOffBike) && !bIsStanding) {
		CAnimBlendAssociation *fallAssoc;
		CAnimBlendAssociation *firstPartialAssoc =
			RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_PARTIAL);
		// What???
		if (firstPartialAssoc &&
			(firstPartialAssoc->GetAnimId() == ANIM_STD_FALL_ONBACK ||
				firstPartialAssoc->GetAnimId() == ANIM_STD_FALL_ONFRONT))
			fallAssoc = firstPartialAssoc;
		else
			fallAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_ONBACK);
		if (!fallAssoc)
			fallAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_ONFRONT);
		// VC started a fall animation here after 80% of the partial; LCS returns.
		if (!fallAssoc && firstPartialAssoc &&
			0.8f * firstPartialAssoc->hierarchy->totalLength < firstPartialAssoc->currentTime)
			return;
		else if (fallAssoc && fallAssoc->blendAmount > 0.3f && fallAssoc->blendDelta >= 0.0f) {
			float time = fallAssoc->currentTime;
			if (time > 0.667f && time - fallAssoc->timeStep <= 0.667f) {
				fallAssoc->SetCurrentTime(0.0f);
				fallAssoc->SetRun();
			}
		}
	} else if ((bKnockedUpIntoAir || bKnockedOffBike) && bIsStanding && !bWasStanding) {
		firstPartialAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_ONBACK);
		if (!firstPartialAssoc)
			firstPartialAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_ONFRONT);
		if (firstPartialAssoc) {
			bKnockedUpIntoAir = false;
			bKnockedOffBike = false;
			firstPartialAssoc->speed = 3.0f;
			if (IsPlayer())
				Say(SOUND_PED_LAND);
		} else {
			firstPartialAssoc =
				RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_PARTIAL);
			if (firstPartialAssoc && !firstPartialAssoc->IsRunning()) {
				bKnockedUpIntoAir = false;
				bKnockedOffBike = false;
			}
		}
	}
}

bool
CPed::CheckIfInTheAir()
{
	CVector pos = GetPosition();
	float startZ = GetMatrix().pz - 1.54f;
	CColPoint foundColPoint;
	CEntity *foundEntity;
	if (!bInVehicle) {
		int32 foundGround = CWorld::ProcessVerticalLine(
			pos, startZ, foundColPoint, foundEntity, true, true, false, true, false, false, nil);
		if (!foundGround && m_nPedState != PED_JUMP) {
			pos.z -= FEET_OFFSET;
			foundGround = CWorld::TestSphereAgainstWorld(pos, 0.15f, this, true, false, false, false, false, false)
				? true
				: false;
		}
		return !foundGround;
	}
	return false;
}

void
CPed::SetInTheAir()
{
	if (bIsInTheAir)
		return;
	bIsInTheAir = true;
	unk_1A8 = 0.0f;
	CAnimManager::GetAnimAssociation(ASSOCGRP_STD, ANIM_STD_FALL_GLIDE)->flags =
		ASSOC_REPEAT | ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL;
	CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_FALL_GLIDE, 4.0f);
	if (m_nPedState == PED_ATTACK) {
		ClearAttack();
		ClearPointGunAt();
	} else if (m_nPedState == PED_FIGHT) {
		EndFight(ENDFIGHT_FAST);
	}
}

void
CPed::InTheAir()
{
	CVector pos(GetMatrix().px, GetMatrix().py, GetMatrix().pz);
	CColPoint foundCol;
	CEntity *foundEnt;
	float groundZ = GetMatrix().pz - 4.04f;
	if (m_vecMoveSpeed.z < 0.0f && !bIsPedDieAnimPlaying && GetPedState() != PED_DIE && GetPedState() != PED_DEAD) {
		unk_1A8 += m_fDistanceTravelled;
		if (!CWorld::ProcessVerticalLine(
				pos, groundZ, foundCol, foundEnt, true, true, false, true, false, false, nil)) {
			if (m_nPedState != PED_ABSEIL && unk_1A8 > 10.0f) {
				CAnimBlendAssociation *fallAssoc =
					RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_FALL_COLLAPSE);
				if (!fallAssoc) {
					CAnimManager::GetAnimAssociation(ASSOCGRP_STD, ANIM_STD_FALL_COLLAPSE)->flags =
						ASSOC_REPEAT | ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION;
					CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_FALL_COLLAPSE, 4.0f);
				} else if (fallAssoc->blendAmount >= 1.0f)
					unk_1A8 = 11.0f;
			}
		} else {
			if (GetMatrix().pz - foundCol.GetPoint().z < 1.3f || bIsStanding)
				SetLanding();
		}
	}
}

void
CPed::SetLanding()
{
	if (DyingOrDead())
		return;
	CAnimBlendAssociation *fallAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL);
	CAnimBlendAssociation *landAssoc;
	if (fallAssoc && bIsDrowning)
		return;
	RslAnimBlendElementGroupSetBlendDeltas((RslElementGroup *)m_rslObject, ASSOC_PARTIAL, -1000.0f);
	if (unk_1A8 >= 11.0f) {
		CAnimManager::GetAnimAssociation(ASSOCGRP_STD, ANIM_STD_FALL)->flags =
			ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL | ASSOC_HAS_TRANSLATION;
		landAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_FALL);
		if (IsPlayer()) {
			Say(SOUND_PED_LAND);
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_FALL_LAND, 1.0f);
		}
	} else if (fallAssoc || m_nPedType == PEDTYPE_COP && bKnockedUpIntoAir) {
		landAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_FALL_LAND);
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_FALL_COLLAPSE, 1.0f);
		if (IsPlayer())
			Say(SOUND_PED_LAND);
		if (m_nPedType == PEDTYPE_COP) {
			if (bKnockedUpIntoAir)
				bKnockedUpIntoAir = false;
		}
	} else {
		landAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_FALL_LAND);
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_FALL_LAND, 1.0f);
	}
	landAssoc->SetFinishCallback(PedLandCB, this);
	unk_1A8 = 0.0f;
	bIsLanding = true;
	bIsInTheAir = false;
}

void
CPed::SetGetUp()
{
	if (m_nPedState == PED_GETUP && bGetUpAnimStarted)
		return;
	if (!CanSetPedState())
		return;
	if ((m_fHealth < 1.0f && !IsPedHeadAbovePos(-0.3f)) || bBodyPartJustCameOff) {
		m_fHealth = 0.0f;
		if (!bBodyPartJustCameOff)
			SetDie(ANIM_STD_NUM, 4.0f, m_fHealth);
		return;
	}
	if (bUpdateAnimHeading) {
		m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
		m_fRotationCur -= HALFPI;
		bUpdateAnimHeading = false;
	}
	if (m_nPedState != PED_GETUP) {
		SetStoredState();
		SetPedState(PED_GETUP);
	}
	CVector pos = GetPosition();
	CVehicle *veh = (CVehicle *)CPedPlacement::IsPositionClearOfCars(&pos);
	CVehicle *collidingVeh;
	if ((veh && veh->m_vehType != VEHICLE_TYPE_BIKE && veh != m_attachedTo) ||
		((collidingVeh = (CVehicle *)m_pCollidingEntity) != NULL && collidingVeh->IsVehicle() &&
			collidingVeh->m_vehType != VEHICLE_TYPE_BIKE &&
			((CTimer::GetFrameCounter() + m_randomSeed + 5) % 8 ||
				CCollision::ProcessColModels(GetMatrix(), *GetColModel(), collidingVeh->GetMatrix(),
					*collidingVeh->GetColModel(), aTempPedColPts, NULL, NULL) > 0))) {
		bGetUpAnimStarted = false;
		if (IsPlayer())
			InflictDamage(NULL, WEAPONTYPE_RUNOVERBYCAR, CTimer::GetTimeStep(), PEDPIECE_TORSO, 0);
		else if (CPad::GetPad(0)->ArePlayerControlsDisabled())
			InflictDamage(NULL, WEAPONTYPE_RUNOVERBYCAR, 1000.0f, PEDPIECE_TORSO, 0);
		return;
	}
	m_pCollidingEntity = NULL;
	bGetUpAnimStarted = true;
	bKnockedUpIntoAir = false;
	bKnockedOffBike = false;
	bUnk1A0_12 = false;
	CAnimBlendAssociation *animAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUNFAST);
	if (animAssoc) {
		if (RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUN))
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_RUN, 8.0f);
		else
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 8.0f);
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	if (m_nWaitState == WAITSTATE_SUN_BATHE_IDLE) {
		m_headingRate = 0.0f;
		if (bFleeWhenStanding && m_threatEx)
			animAssoc =
				CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_GET_UP, 1000.0f);
		else
			animAssoc =
				CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_GET_UP, 1000.0f);
		animAssoc->SetFinishCallback(PedGetupCB, this);
		return;
	}
	if (RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_BIKE_FALLBACK)) {
		m_fRotationDest = GetForward().Heading() + HALFPI;
		m_fRotationCur = m_fRotationDest;
		SetOrientation(0.0f, 0.0f, m_fRotationCur);
	}
	if (RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_FRONTAL))
		animAssoc =
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_GET_UP_FRONT, 1000.0f);
	else
		animAssoc =
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_GET_UP, 1000.0f);
	animAssoc->SetFinishCallback(PedGetupCB, this);
}

void
CPed::Mug()
{
	if (m_pSeekTarget && m_pSeekTarget->IsPed()) {
		if (m_attackTimer - 2000 < CTimer::GetTimeInMilliseconds()) {
			SetWanderPath(CGeneral::GetRandomNumber() & 7);
			SetFlee(m_pSeekTarget, 20000);
		} else {
			if ((m_pSeekTarget->GetPosition() - GetPosition()).Magnitude() > 3.0f)
				m_wepSkills = 50;
			Say(SOUND_PED_MUGGING);
			((CPed *)m_pSeekTarget)->Say(SOUND_PED_ROBBED);
		}
	} else
		SetIdle();
}

void
CPed::SetLook(CEntity *to)
{
	if (IsPedInControl()) {
		SetStoredState();
		SetPedState(PED_LOOK_ENTITY);
		SetLookFlag(to, false);
	}
}

void
CPed::SetLookTimer(uint32 time)
{
	if (CTimer::GetTimeInMilliseconds() > m_lookTimer)
		m_lookTimer = CTimer::GetTimeInMilliseconds() + time;
}

void
CPed::SetAttackTimer(uint32 time)
{
	if (unk_4C8 != 0) {
		int32 t = CGeneral::GetRandomNumberInRange((int32)unk_4C8, (int32)(unk_4C8 * 1.5f));
		if (CTimer::GetTimeInMilliseconds() > m_attackTimer) {
			if (m_shootTimer > CTimer::GetTimeInMilliseconds())
				m_attackTimer = m_shootTimer + t;
			else
				m_attackTimer = CTimer::GetTimeInMilliseconds() + t;
		}
	} else if (CTimer::GetTimeInMilliseconds() > m_attackTimer) {
		if (m_shootTimer > CTimer::GetTimeInMilliseconds())
			m_attackTimer = m_shootTimer + time;
		else
			m_attackTimer = CTimer::GetTimeInMilliseconds() + time;
	}
}

void
CPed::SetShootTimer(uint32 time)
{
	if (unk_4C4 != 0) {
		int32 t = CGeneral::GetRandomNumberInRange((int32)unk_4C4, (int32)(unk_4C4 * 1.5f));
		if (CTimer::GetTimeInMilliseconds() > m_shootTimer)
			m_shootTimer = CTimer::GetTimeInMilliseconds() + t; //! @bug overwritten below
	} else if (CTimer::GetTimeInMilliseconds() > m_shootTimer) {
		if (bCrouchWhenShooting)
			time *= 1.5f;
	}
	m_shootTimer = CTimer::GetTimeInMilliseconds() + time;
}

void
CPed::ClearLook()
{
	RestorePreviousState();
	ClearLookFlag();
}

void
CPed::Look()
{
	TurnBody();
}

bool
CPed::TurnBody()
{
	bool turnDone = true;
	if (m_pLookTarget)
		m_fLookDirection = CGeneral::GetRadianAngleBetweenPoints(
			m_pLookTarget->GetPosition().x, m_pLookTarget->GetPosition().y, GetPosition().x, GetPosition().y);
	float limitedLookDir = CGeneral::LimitRadianAngle(m_fLookDirection);
	float currentRot = m_fRotationCur;
	if (currentRot + PI < limitedLookDir)
		limitedLookDir -= 2 * PI;
	else if (currentRot - PI > limitedLookDir)
		limitedLookDir += 2 * PI;
	float neededTurn = currentRot - limitedLookDir;
	m_fRotationDest = limitedLookDir;
	if (Abs(neededTurn) > 0.05f) {
		turnDone = false;
		currentRot -= neededTurn * 0.2f;
	}
	m_fRotationCur = currentRot;
	m_fLookDirection = limitedLookDir;
	return turnDone;
}

void
CPed::SetSeek(CVector pos, float distanceToCountDone)
{
	if (!IsPedInControl() || (m_nPedState == PED_SEEK_POS && m_vecSeekPos.x == pos.x && m_vecSeekPos.y == pos.y) ||
		m_nPedState == PED_FOLLOW_PATH)
		return;
	if (!CanWeRunAndFireWithWeapon())
		ClearPointGunAt();
	if (m_nPedState != PED_SEEK_POS)
		SetStoredState();
	SetPedState(PED_SEEK_POS);
	m_distanceToCountSeekDone = distanceToCountDone;
	m_vecSeekPos = pos;
}

void
CPed::SetSeek(CEntity *seeking, float distanceToCountDone)
{
	if (!IsPedInControl() || (m_nPedState == PED_SEEK_ENTITY && m_pSeekTarget == seeking) ||
		m_nPedState == PED_FOLLOW_PATH || !seeking)
		return;
	if (m_nPedState != PED_SEEK_ENTITY)
		SetStoredState();
	SetPedState(PED_SEEK_ENTITY);
	m_distanceToCountSeekDone = distanceToCountDone;
	m_pSeekTarget = seeking;
	m_pSeekTarget->RegisterReference(&m_pSeekTarget);
	SetMoveState(PEDMOVE_STILL);
}

void
CPed::ClearSeek()
{
	SetIdle();
	bRunningToPhone = false;
}

bool
CPed::Seek()
{
	CVector2D distance;
	CVector seekPos = m_vecSeekPos;
	float distanceToCountItDone = m_distanceToCountSeekDone;
	//! @bug not set if the leader of the formation stands still; Vice City Stories starts with PEDMOVE_NONE, no change
	eMoveState nextMove;
	PC_ONLY(nextMove = PEDMOVE_NONE;)
	if (m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER && m_nPedState != PED_EXIT_TRAIN &&
		m_nPedState != PED_ENTER_TRAIN && m_nPedState != PED_SEEK_IN_BOAT &&
		m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER && m_objective != OBJECTIVE_SOLICIT_VEHICLE && !bDuckAndCover &&
		(!m_pedInObjective || !m_pedInObjective->bInVehicle) &&
		(CTimer::GetFrameCounter() + m_randomSeed + 316) % 32 == 0) {
		CEntity *obstacle =
			CWorld::TestSphereAgainstWorld(seekPos, 0.4f, NULL, false, true, false, false, false, false);
		if (obstacle) {
			if (obstacle->IsVehicle() && ((CVehicle *)obstacle)->m_vehType != VEHICLE_TYPE_BOAT) {
				CColModel *col = obstacle->GetColModel();
				distanceToCountItDone = col->boundingBox.max.y - col->boundingBox.min.y;
				distanceToCountItDone *= 0.55f;
			} else
				distanceToCountItDone = 2.5f;
		}
	}
	distance.x = m_vecSeekPos.x - GetPosition().x;
	distance.y = m_vecSeekPos.y - GetPosition().y;
	if (!m_pSeekTarget && m_nPedState == PED_SEEK_ENTITY)
		ClearSeek();
	if (m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION && !m_pedInObjective) {
		m_objective = OBJECTIVE_NONE;
		ClearObjective();
		SetWanderPath(0);
		return false;
	}
	float seekPosDist = distance.Magnitude();
	if (seekPosDist < 2.0f || m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT) {
		if (m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION) {
			if (m_pedInObjective->m_nMoveState != PEDMOVE_STILL)
				nextMove = m_pedInObjective->m_nMoveState;
		} else
			nextMove = PEDMOVE_WALK;
	} else if (m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION) {
		if (seekPosDist > 2.0f)
			nextMove = PEDMOVE_RUN;
		else if (m_pedInObjective->m_nMoveState != PEDMOVE_STILL)
			nextMove = m_pedInObjective->m_nMoveState;
	} else if (m_objective == OBJECTIVE_SPRINT_TO_AREA)
		nextMove = PEDMOVE_SPRINT;
	else if (m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS ||
		m_objective == OBJECTIVE_RUN_TO_AREA || bIsRunning)
		nextMove = PEDMOVE_RUN;
	else
		nextMove = PEDMOVE_WALK;
	if (m_nPedState == PED_SEEK_ENTITY && m_pSeekTarget->GetType() == ENTITY_TYPE_PED &&
		((CPed *)m_pSeekTarget)->bInVehicle)
		distanceToCountItDone += 2.0f;
	CVector *nextNode = SeekFollowingPath();
	if (!nextNode && seekPosDist < distanceToCountItDone) {
		if ((m_objective != OBJECTIVE_FOLLOW_CHAR_IN_FORMATION || m_pedInObjective->m_nMoveState == PEDMOVE_STILL) &&
			m_nMoveState != PEDMOVE_STILL) {
			m_nPedStateTimer = 0;
			m_action.x = 0.0f;
			m_action.y = 0.0f;
		}
		if (m_objective == OBJECTIVE_GOTO_AREA_ON_FOOT || m_objective == OBJECTIVE_RUN_TO_AREA ||
			m_objective == OBJECTIVE_SPRINT_TO_AREA || m_objective == OBJECTIVE_GOTO_AREA_ANY_MEANS ||
			m_objective == OBJECTIVE_GOTO_SEAT_ON_FOOT || m_objective == OBJECTIVE_GOTO_ATM_ON_FOOT ||
			m_objective == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT || m_objective == OBJECTIVE_GOTO_PIZZA_ON_FOOT ||
			m_objective == OBJECTIVE_GOTO_SHELTER_ON_FOOT || m_objective == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT) {
			if (!m_pNextPathNode)
				SetScriptObjectiveCompleted(true);
			else
				m_pNextPathNode = NULL;
			bUsePedNodeSeek = true;
		}
		return true;
	}
	if (bIsRunning && nextMove != PEDMOVE_SPRINT)
		nextMove = PEDMOVE_RUN;
	if (m_nPedStateTimer < CTimer::GetTimeInMilliseconds()) {
		if (nextNode)
			m_fRotationDest =
				CGeneral::GetRadianAngleBetweenPoints(nextNode->x, nextNode->y, GetPosition().x, GetPosition().y);
		else
			m_fRotationDest =
				CGeneral::GetRadianAngleBetweenPoints(m_vecSeekPos.x, m_vecSeekPos.y, GetPosition().x, GetPosition().y);
		float neededTurn = Abs(m_fRotationDest - m_fRotationCur);
		if (neededTurn > PI)
			neededTurn = TWOPI - neededTurn;
		if (neededTurn > HALFPI) {
			if (seekPosDist < 1.0f)
				nextMove = PEDMOVE_STILL;
			else if (neededTurn > PI * 0.75f)
				nextMove = PEDMOVE_STILL;
			else if (seekPosDist < 2.0f)
				nextMove = PEDMOVE_WALK;
		}
	} else if (m_action.x != 0.0f && m_action.y != 0.0f) {
		m_fRotationDest =
			CGeneral::GetRadianAngleBetweenPoints(m_action.x, m_action.y, GetPosition().x, GetPosition().y);
		float neededTurn = Abs(m_fRotationDest - m_fRotationCur);
		if (neededTurn > PI)
			neededTurn = TWOPI - neededTurn;
		if (neededTurn > HALFPI) {
			if (seekPosDist < 1.0f)
				nextMove = PEDMOVE_STILL;
			else if (seekPosDist < 2.0f)
				nextMove = bIsRunning ? PEDMOVE_RUN : PEDMOVE_WALK;
		}
		CVector2D moveDist = CVector2D(GetPosition().x, GetPosition().y) - m_action;
		if (moveDist.Magnitude() < 0.5f) {
			m_nPedStateTimer = 0;
			m_action.x = 0.0f;
			m_action.y = 0.0f;
		}
	}
	if (m_nPedState == PED_FLEE_POS || m_nPedState == PED_FLEE_ENTITY) {
		if (m_nMoveState < nextMove)
			SetMoveState(nextMove);
	} else if (m_nPedState != PED_FOLLOW_PATH && m_objective != OBJECTIVE_GOTO_CHAR_ON_FOOT &&
		m_nWaitState == WAITSTATE_FALSE)
		SetMoveState(nextMove);
	SetMoveAnim();
	return false;
}

void
CPed::SetFlee(const CVector2D &from, int time)
{
	if (CTimer::GetTimeInMilliseconds() < m_nPedStateTimer || !IsPedInControl() || bKindaStayInSamePlace)
		return;
	if (m_nPedState != PED_FLEE_ENTITY) {
		SetStoredState();
		SetPedState(PED_FLEE_POS);
		SetMoveState(PEDMOVE_RUN);
		m_fleeFromPos = from;
	}
	bUsePedNodeSeek = true;
	m_pNextPathNode = NULL;
	m_fleeTimer = CTimer::GetTimeInMilliseconds() + time;
	float angleToFace = CGeneral::GetRadianAngleBetweenPoints(GetPosition().x, GetPosition().y, from.x, from.y);
	m_fRotationDest = CGeneral::LimitRadianAngle(angleToFace);
	if (m_fRotationCur + PI < m_fRotationDest)
		m_fRotationDest -= 2 * PI;
	else if (m_fRotationCur - PI > m_fRotationDest)
		m_fRotationDest += 2 * PI;
}

void
CPed::SetFlee(CEntity *fleeFrom, int time)
{
	if (!IsPedInControl() || bKindaStayInSamePlace || !fleeFrom)
		return;
	SetStoredState();
	SetPedState(PED_FLEE_ENTITY);
	bUsePedNodeSeek = true;
	SetMoveState(PEDMOVE_RUN);
	m_fleeFrom = fleeFrom;
	m_fleeFrom->RegisterReference((CEntity **)&m_fleeFrom);
	if (time > 0)
		m_fleeTimer = CTimer::GetTimeInMilliseconds() + time;
	else
		m_fleeTimer = 0;
	float angleToFace = CGeneral::GetRadianAngleBetweenPoints(
		GetPosition().x, GetPosition().y, fleeFrom->GetPosition().x, fleeFrom->GetPosition().y);
	m_fRotationDest = CGeneral::LimitRadianAngle(angleToFace);
	if (m_fRotationCur + PI < m_fRotationDest)
		m_fRotationDest -= 2 * PI;
	else if (m_fRotationCur - PI > m_fRotationDest)
		m_fRotationDest += 2 * PI;
}

void
CPed::ClearFlee()
{
	RestorePreviousState();
	bUsePedNodeSeek = false;
	m_chatTimer = 0;
	m_fleeTimer = 0;
}

void
CPed::Flee()
{
	if (CTimer::GetTimeInMilliseconds() > m_fleeTimer && m_fleeTimer) {
		bool mayFinishFleeing = true;
		if (m_nPedState == PED_FLEE_ENTITY) {
			if (sq(GetPosition().x - ms_vec2DFleePosition.x) + sq(GetPosition().y - ms_vec2DFleePosition.y) < sq(30.0f))
				mayFinishFleeing = false;
		}
		if (mayFinishFleeing) {
			bMakeFleeScream = false;
			eMoveState moveState = m_nMoveState;
			ClearFlee();
			if (m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE ||
				m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS) {
				bBeingChasedByPolice = false;
				RestorePreviousObjective();
			}
			if ((m_nPedState == PED_IDLE || m_nPedState == PED_WANDER_PATH) && CGeneral::GetRandomNumber() & 1) {
				if (moveState > PEDMOVE_WALK)
					SetWaitState(WAITSTATE_FINISH_FLEE, NULL);
				else
					SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, NULL);
			}
			return;
		}
		m_fleeTimer = CTimer::GetTimeInMilliseconds() + 5000;
	}
	if (bMakeFleeScream && !((CTimer::GetFrameCounter() + m_randomSeed) & 7)) {
		Say(SOUND_PED_FLEE_SPRINT);
		bMakeFleeScream = false;
	}
	if (bUsePedNodeSeek) {
		CPathNode *realLastNode = NULL;
		uint8 nextDirection = 0;
		uint8 curDirectionShouldBe = 9; // means not defined yet
		if (m_nPedStateTimer < CTimer::GetTimeInMilliseconds() &&
			m_collidingThingTimer < CTimer::GetTimeInMilliseconds()) {
			if (m_pNextPathNode && CTimer::GetTimeInMilliseconds() > m_chatTimer) {
				curDirectionShouldBe = CGeneral::GetNodeHeadingFromVector(
					GetPosition().x - ms_vec2DFleePosition.x, GetPosition().y - ms_vec2DFleePosition.y);
				if (m_nPathDir < curDirectionShouldBe)
					m_nPathDir += 8;
				uint8 dirDiff = m_nPathDir - curDirectionShouldBe;
				if (dirDiff > 2 && dirDiff < 6) {
					m_pLastPathNode = m_pNextPathNode;
					m_pNextPathNode = NULL;
				}
			}
			if (m_pNextPathNode) {
				m_vecSeekPos = CPathFind::TakeWidthIntoAccountForWandering(m_pNextPathNode, m_randomSeed);
				if (m_nMoveState == PEDMOVE_RUN)
					bIsRunning = true;
				eMoveState moveState = m_nMoveState;
				if (Seek()) {
					realLastNode = m_pLastPathNode;
					m_pLastPathNode = m_pNextPathNode;
					m_pNextPathNode = NULL;
				}
				bIsRunning = false;
				SetMoveState(moveState);
			}
		}
		if (!m_pNextPathNode) {
			if (curDirectionShouldBe == 9) {
				curDirectionShouldBe = CGeneral::GetNodeHeadingFromVector(
					GetPosition().x - ms_vec2DFleePosition.x, GetPosition().y - ms_vec2DFleePosition.y);
			}
			gpThePaths->FindNextNodeWandering(
				PATH_PED, GetPosition(), &m_pLastPathNode, &m_pNextPathNode, curDirectionShouldBe, &nextDirection);
			if (curDirectionShouldBe < nextDirection)
				curDirectionShouldBe += 8;
			if (!m_pNextPathNode || m_pNextPathNode == realLastNode || m_pNextPathNode == m_pLastPathNode ||
				nextDirection == curDirectionShouldBe - 4) {
				bUsePedNodeSeek = false;
				SetMoveState(PEDMOVE_RUN);
				Flee();
			} else {
				m_nPathDir = nextDirection;
				m_chatTimer = CTimer::GetTimeInMilliseconds() + 2000;
			}
		}
		return;
	}
	if ((m_nPedState == PED_FLEE_ENTITY || m_nPedState == PED_ON_FIRE) &&
		m_nPedStateTimer < CTimer::GetTimeInMilliseconds()) {
		m_fRotationDest = CGeneral::LimitRadianAngle(CGeneral::GetRadianAngleBetweenPoints(
			GetPosition().x, GetPosition().y, ms_vec2DFleePosition.x, ms_vec2DFleePosition.y));
		if (m_fRotationCur + PI < m_fRotationDest)
			m_fRotationDest -= TWOPI;
		else if (m_fRotationCur - PI > m_fRotationDest)
			m_fRotationDest += TWOPI;
	}
	if (m_collidingThingTimer <= CTimer::GetTimeInMilliseconds())
		return;
	if (!m_collidingEntityWhileFleeing)
		return;
	float mult = (m_collidingThingTimer - CTimer::GetTimeInMilliseconds()) * 2.0f / 2500.0f;
	if (mult > 1.5f) {
		m_fRotationDest = CGeneral::GetRadianAngleBetweenPoints(m_vecDamageNormal.x, m_vecDamageNormal.y, 0.0f, 0.0f);
		m_fRotationDest = CGeneral::LimitRadianAngle(m_fRotationDest);
	} else {
		float angleToFleeEntity = CGeneral::GetRadianAngleBetweenPoints(GetPosition().x, GetPosition().y,
			m_collidingEntityWhileFleeing->GetPosition().x, m_collidingEntityWhileFleeing->GetPosition().y);
		angleToFleeEntity = CGeneral::LimitRadianAngle(angleToFleeEntity);
		float angleToFleeCollidingThing =
			CGeneral::GetRadianAngleBetweenPoints(m_vecDamageNormal.x, m_vecDamageNormal.y, 0.0f, 0.0f);
		angleToFleeCollidingThing = CGeneral::LimitRadianAngle(angleToFleeCollidingThing);
		if (angleToFleeEntity + PI < angleToFleeCollidingThing)
			angleToFleeCollidingThing -= TWOPI;
		else if (angleToFleeEntity - PI > angleToFleeCollidingThing)
			angleToFleeCollidingThing += TWOPI;
		if (mult > 1.0f) {
			mult = (mult - 1.0f) * 2.0f;
			m_fRotationDest = mult * angleToFleeCollidingThing + (1.0f - mult) * angleToFleeEntity;
		} else {
			float angleToFleeBoth = (angleToFleeCollidingThing + angleToFleeEntity) * 0.5f;
			if (m_fRotationDest + PI < angleToFleeBoth)
				angleToFleeBoth -= TWOPI;
			else if (m_fRotationDest - PI > angleToFleeBoth)
				angleToFleeBoth += TWOPI;
			m_fRotationDest = mult * angleToFleeBoth + (1.0f - mult) * m_fRotationDest;
		}
	}
	m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
	if (m_fRotationCur + PI < m_fRotationDest)
		m_fRotationDest -= TWOPI;
	else if (m_fRotationCur - PI > m_fRotationDest)
		m_fRotationDest += TWOPI;
}

bool
CPed::SetWanderPath(int8 pathStateDest)
{
	uint8 nextPathState;
	if (IsPlayer())
		return false;
	if (!IsPedInControl()) {
		m_nPathDir = pathStateDest;
		bStartWanderPathOnFoot = true;
		return false;
	}
	if (bKindaStayInSamePlace) {
		SetIdle();
		return false;
	}
	m_nPathDir = pathStateDest;
	if (pathStateDest == 0)
		pathStateDest = CGeneral::GetRandomNumberInRange(1, 7);
	gpThePaths->FindNextNodeWandering(
		PATH_PED, GetPosition(), &m_pLastPathNode, &m_pNextPathNode, m_nPathDir, &nextPathState);
	while (!m_pNextPathNode) {
		m_nPathDir++;
		m_nPathDir %= 8;
		if (m_nPathDir == pathStateDest) {
			ClearAll();
			SetIdle();
			return false;
		}
		gpThePaths->FindNextNodeWandering(
			PATH_PED, GetPosition(), &m_pLastPathNode, &m_pNextPathNode, m_nPathDir, &nextPathState);
	}
	m_nPathDir = nextPathState;
	SetPedState(PED_WANDER_PATH);
	SetMoveState(PEDMOVE_WALK);
	bIsRunning = false;
	return true;
}

void
CPed::WanderPath()
{
	if (!m_pNextPathNode) {
		SetIdle();
		return;
	}
	if (m_nWaitState == WAITSTATE_FALSE) {
		if (GetMoveState() == PEDMOVE_STILL || GetMoveState() == PEDMOVE_NONE)
			SetMoveState(PEDMOVE_WALK);
	}
	m_vecSeekPos = CPathFind::TakeWidthIntoAccountForWandering(m_pNextPathNode, m_randomSeed);
	m_vecSeekPos.z += 1.0f;
	if (!Seek())
		return;
	CPathNode *previousLastNode = m_pLastPathNode;
	uint8 randVal = (m_randomSeed + 3 * CTimer::GetFrameCounter()) % 100;
	uint8 dirWeWouldntPrefer;
	int8 dir = m_nPathDir;
	if (dir > 3)
		dirWeWouldntPrefer = dir - 4;
	else
		dirWeWouldntPrefer = dir + 4;
	uint8 dirToSet = 9; // means undefined
	uint8 tryCount = 0;
	uint8 dirWeWouldntPrefer2 = 9; // means undefined
	CPathNode *nodeWeWouldntPrefer = NULL;
	if (randVal > 90) {
		m_nPathDir -= 2;
		if (m_nPathDir < 0)
			m_nPathDir += 8;
	} else if (randVal > 80) {
		m_nPathDir += 2;
		m_nPathDir %= 8;
	}
	m_pLastPathNode = m_pNextPathNode;
	gpThePaths->FindNextNodeWandering(
		PATH_PED, GetPosition(), &m_pLastPathNode, &m_pNextPathNode, m_nPathDir, &dirToSet);
	if (((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_pedStatType == PEDSTAT_SKATER) {
		if (m_pNextPathNode) {
			CVector pos = m_pNextPathNode->GetPosition();
			if (!CPopulation::IsSkateable(pos))
				m_pNextPathNode = NULL;
		}
	}
	while (!m_pNextPathNode) {
		tryCount++;
		m_nPathDir++;
		m_nPathDir %= 8;
		if (tryCount > 7) {
			if (!nodeWeWouldntPrefer) {
				ClearAll();
				SetIdle();
				Error("Can't find valid path node, SetWanderPath, Ped.cpp");
				return;
			}
			m_pNextPathNode = nodeWeWouldntPrefer;
			dirToSet = dirWeWouldntPrefer2;
		} else {
			gpThePaths->FindNextNodeWandering(
				PATH_PED, GetPosition(), &m_pLastPathNode, &m_pNextPathNode, m_nPathDir, &dirToSet);
			if (m_pNextPathNode) {
				if (dirToSet == dirWeWouldntPrefer) {
					nodeWeWouldntPrefer = m_pNextPathNode;
					dirWeWouldntPrefer2 = dirToSet;
					m_pNextPathNode = NULL;
				}
			}
			if (((CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))->m_pedStatType == PEDSTAT_SKATER) {
				if (m_pNextPathNode) {
					CVector pos = m_pNextPathNode->GetPosition();
					if (!CPopulation::IsSkateable(pos))
						m_pNextPathNode = NULL;
				}
			}
		}
	}
	m_nPathDir = dirToSet;
	if (m_pLastPathNode != m_pNextPathNode) {
		if (gpThePaths->TestForPedTrafficLight(m_pLastPathNode, m_pNextPathNode))
			SetWaitState(WAITSTATE_TRAFFIC_LIGHTS, NULL);
		else if (gpThePaths->TestCrossesRoad(m_pLastPathNode, m_pNextPathNode))
			SetWaitState(WAITSTATE_CROSS_ROAD, NULL);
		else if (m_pNextPathNode == previousLastNode) {
			SetWaitState(WAITSTATE_DOUBLEBACK, NULL);
			Say(SOUND_PED_WAIT_DOUBLEBACK);
		}
	} else {
		m_pNextPathNode = previousLastNode;
		SetWaitState(WAITSTATE_DOUBLEBACK, NULL);
		Say(SOUND_PED_WAIT_DOUBLEBACK);
	}
}

void
CPed::Avoid()
{
	if (m_pedStats->m_temper > m_pedStats->m_fear && m_pedStats->m_temper > 50)
		return;
	if (CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {
		if (GetMoveState() != PEDMOVE_STILL && GetMoveState() != PEDMOVE_NONE) {
			CPed *nearestPed = m_nearPeds[0];
			if (nearestPed && nearestPed->m_nPedState != PED_DEAD && nearestPed != m_pSeekTarget &&
				nearestPed != m_pedInObjective) {
				if (CPedType::GetAvoid(m_nPedType) & CPedType::GetFlag(nearestPed->m_nPedType)) {
					CVector unused; //! GUESS: unused, inferred from the size of the frame
					CVector2D forward(0.0f, 0.0f), distToPed(0.0f, 0.0f);
					forward.x = -Sin(m_fRotationCur * 0.9999956f); // degrees and back in Vice City
					forward.y = Cos(m_fRotationCur * 0.9999956f);
					forward.Normalise();
					distToPed = CVector2D(nearestPed->GetMatrix().px, nearestPed->GetMatrix().py) -
						CVector2D(GetMatrix().px + forward.x * 1.25f, GetMatrix().py + forward.y * 1.25f);
					if (distToPed.Magnitude() <= 1.0f && OurPedCanSeeThisOne((CEntity *)nearestPed)) {
						m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 500 +
							(m_randomSeed + 3 * CTimer::GetFrameCounter()) % 1000 / 5;
						m_fRotationDest += DEGTORAD(45.0f);
						if (!bIsLooking) {
							SetLookFlag(nearestPed, false);
							SetLookTimer(CGeneral::GetRandomNumberInRange(500, 800));
						}
					}
				}
			}
		}
	}
}

CVector *
CPed::SeekFollowingPath()
{
	static CVector vecNextPathNode;
	if (m_nCurPathNodeId >= m_nNumPathNodes || m_nNumPathNodes == 0)
		return NULL;
	vecNextPathNode = m_pathNodesToGo[m_nCurPathNodeId]->GetPosition();
	CVector2D dist(vecNextPathNode.x - GetPosition().x, vecNextPathNode.y - GetPosition().y);
	if (dist.Magnitude() < m_distanceToCountSeekDone) {
		m_nCurPathNodeId++;
		if (m_nCurPathNodeId < m_nNumPathNodes)
			m_pCurPathNode = m_pathNodesToGo[m_nCurPathNodeId];
	}
	if (m_nCurPathNodeId == m_nNumPathNodes)
		return NULL;
	return &vecNextPathNode;
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline const CVector &
FollowPathPosition(CEntity *targetEnt, const CVector &dest)
{
	if (targetEnt && targetEnt->GetType() == ENTITY_TYPE_PED)
		return targetEnt->GetPosition();
	return dest;
}

bool
CPed::SetFollowPath(
	const CVector &dest, float abortDist, eMoveState moveState, CEntity *walkAroundEnt, CEntity *targetEnt, int32 time)
{
	if (m_nPedState == PED_FOLLOW_PATH) {
		bool changed = false;
		if (walkAroundEnt && walkAroundEnt != m_followPathWalkAroundEnt)
			changed = true;
		else if (!walkAroundEnt && m_followPathWalkAroundEnt)
			changed = true;
		else if (targetEnt && targetEnt != m_followPathTargetEnt)
			changed = true;
		else if (!targetEnt && m_followPathTargetEnt)
			changed = true;
		else if (targetEnt && m_nPedState != PED_SEEK_POS) {
			if ((targetEnt->GetPosition() - m_followPathDestPos).MagnitudeSqr() > 1.0f)
				changed = true;
		} else if (!walkAroundEnt && !targetEnt) {
			if ((dest - m_followPathDestPos).MagnitudeSqr() > 1.0f)
				changed = true;
		}
		if (!changed)
			return false;
	}
	m_pathNodeTimer = CTimer::GetTimeInMilliseconds() + time;
	if (m_followPathWalkAroundEnt)
		m_followPathWalkAroundEnt->CleanUpOldReference(&m_followPathWalkAroundEnt);
	m_followPathWalkAroundEnt = walkAroundEnt;
	if (walkAroundEnt)
		walkAroundEnt->RegisterReference(&m_followPathWalkAroundEnt);
	if (m_followPathTargetEnt)
		m_followPathTargetEnt->CleanUpOldReference(&m_followPathTargetEnt);
	m_followPathTargetEnt = targetEnt;
	if (targetEnt)
		targetEnt->RegisterReference(&m_followPathTargetEnt);
	m_distanceToCountSeekDone = 0.5f;
	m_followPathDestPos = FollowPathPosition(targetEnt, dest);
	if (targetEnt && m_nPedState == PED_SEEK_POS)
		m_followPathDestPos = m_vecSeekPos;
	if (abortDist > 0.0f)
		m_followPathAbortDist = abortDist;
	else
		m_followPathAbortDist = 20.0f;
	m_followPathMoveState = moveState == PEDMOVE_RUN || moveState == PEDMOVE_WALK ? moveState : PEDMOVE_WALK;
	bool ret;
	if (m_followPathWalkAroundEnt)
		ret = SetFollowPathDynamic();
	else
		ret = SetFollowPathStatic();
	return ret;
}

bool
CPed::SetFollowPathStatic()
{
	ClearFollowPath();
	if ((GetPosition() - m_followPathDestPos).MagnitudeSqr() <
		sq(m_followPathAbortDist)) // nested: gives the bool of the original
		if (CWorld::IsWanderPathClear(GetPosition(), m_followPathDestPos, 0.5f, 4)) {
			RestorePreviousState();
			if (m_objective == OBJECTIVE_NONE) {
				if (m_followPathMoveState == PEDMOVE_RUN)
					SetObjective(OBJECTIVE_RUN_TO_AREA, CVector(m_followPathDestPos));
				else
					SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(m_followPathDestPos));
			}
			SetPedState(PED_NONE);
			return true;
		}
	gpThePaths->DoPathSearch(PATH_PED, CVector(GetPosition()), -1, CVector(m_followPathDestPos), m_pathNodesToGo,
		&m_nNumPathNodes, ARRAY_SIZE(m_pathNodesToGo), NULL, NULL, 999999.9f, -1);
	if (m_nNumPathNodes == 0) {
		RestorePreviousState();
		if (m_objective == OBJECTIVE_NONE) {
			if (m_followPathMoveState == PEDMOVE_RUN)
				SetObjective(OBJECTIVE_RUN_TO_AREA, CVector(m_followPathDestPos));
			else
				SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(m_followPathDestPos));
		}
		SetPedState(PED_NONE);
		return true;
	}
	if (m_nNumPathNodes > 0 && m_pathNodesToGo[0] != m_pCurPathNode) {
		for (int i = 0; i < 7; i++)
			m_pathNodesToGo[i] = m_pathNodesToGo[i + 1];
		m_nNumPathNodes--;
	}
	int i;
	for (i = 0; i < m_nNumPathNodes; i++) {
		const CVector &nodePos = m_pathNodesToGo[i]->GetPosition();
		const CVector &destPos = m_followPathDestPos;
		if ((nodePos - destPos).MagnitudeSqr() < sq(m_followPathAbortDist))
			if (CWorld::IsWanderPathClear(nodePos, destPos, 0.5f, 4)) {
				m_nNumPathNodes = i + 1;
				break;
			}
	}
	m_nCurPathNodeId = 0;
	if (m_pCurPathNode) {
		for (i = 0; i < m_nNumPathNodes; i++) {
			if (m_pathNodesToGo[i] == m_pCurPathNode) {
				m_nCurPathNodeId = i;
				break;
			}
		}
	}
	m_pCurPathNode = m_pathNodesToGo[m_nCurPathNodeId];
	PedState lastState = m_nLastPedState;
	m_nLastPedState = PED_NONE;
	SetStoredState();
	if (m_nLastPedState == PED_NONE)
		m_nLastPedState = lastState;
	SetPedState(PED_FOLLOW_PATH);
	SetMoveState(m_followPathMoveState);
	return true;
}

// name ours
//! MAYBE: a helper of ours, whether the original had one is not known
static inline int32
WrapBoxCorner(int32 corner)
{
	return (corner + 4) % 4;
}

bool
CPed::SetFollowPathDynamic()
{
	enum { BEHIND_THE_PLANE = -1, ON_THE_PLANE = 0, FRONT_OF_PLANE = 1 };

	int32 i;
	CVector colBoxMin = CVector(-0.35f, -0.35f, 0.0f) + m_followPathWalkAroundEnt->GetColModel()->boundingBox.min;
	CVector colBoxMax = CVector(0.35f, 0.35f, 0.0f) + m_followPathWalkAroundEnt->GetColModel()->boundingBox.max;
	//! GUESS: not used, inferred from the order of the stack slots; names and formulas are ours
	float width = colBoxMax.x - colBoxMin.x;
	float length = colBoxMax.y - colBoxMin.y;
	float height = colBoxMax.z - colBoxMin.z;

	CVector colCornerOffsets[4] = { // bottom left, bottom right, top right, top left
		CVector(colBoxMin.x, colBoxMin.y, 0.0f), CVector(colBoxMax.x, colBoxMin.y, 0.0f),
		CVector(colBoxMax.x, colBoxMax.y, 0.0f), CVector(colBoxMin.x, colBoxMax.y, 0.0f)
	};
	if (m_followPathWalkAroundEnt->IsVehicle() && ((CVehicle *)m_followPathWalkAroundEnt)->IsUpsideDown()) {
		CVector swap = colCornerOffsets[1];
		colCornerOffsets[1] = colCornerOffsets[0];
		colCornerOffsets[0] = swap;
		swap = colCornerOffsets[3];
		colCornerOffsets[3] = colCornerOffsets[2];
		colCornerOffsets[2] = swap;
	}

	CMatrix &entMat = m_followPathWalkAroundEnt->GetMatrix();
	CVector colCornerPos[4]; // in the world, same order
	for (i = 0; i < 4; i++) {
		colCornerPos[i] = entMat * colCornerOffsets[i];
		colCornerPos[i].z = GetPosition().z;
		//! GUESS: not used, as width above
		float distToCorner = Sqrt(SQR(colCornerPos[i].x - GetPosition().x) + SQR(colCornerPos[i].y - GetPosition().y));
	}

	// planes of the four sides
	float planeDist[4];
	CVector planeNormal[4];
	CVector prevCorner = colCornerPos[3];
	for (i = 0; i < 4; i++) {
		const CVector &corner = colCornerPos[i];
		CVector side = corner - prevCorner;
		side.Normalise();
		planeNormal[i] = CVector(side.y, -side.x, 0.0f);
		planeDist[i] = -DotProduct(prevCorner, planeNormal[i]);
		prevCorner = corner;
	}

	bool outsideOfOnePlane = false;
	CVector startPos = GetPosition();
	CVector targetPos;
	targetPos = m_followPathDestPos;
	{
		CVector dirToGo = targetPos - startPos;
		dirToGo.Normalise();
		CVector lineStart = startPos;
		for (i = 0; i < 4; i++) {
			int32 startStatus, targetStatus;

			float startDist = DotProduct(planeNormal[i], startPos) + planeDist[i];
			if (startDist <= 0.1f) {
				if (startDist < -0.1f)
					startStatus = BEHIND_THE_PLANE;
				else
					startStatus = ON_THE_PLANE;
			} else
				startStatus = FRONT_OF_PLANE;

			float targetDist = DotProduct(planeNormal[i], targetPos) + planeDist[i];
			if (targetDist <= 0.1f) {
				if (targetDist < -0.1f)
					targetStatus = BEHIND_THE_PLANE;
				else
					targetStatus = ON_THE_PLANE;
			} else
				targetStatus = FRONT_OF_PLANE;

			if (startStatus != BEHIND_THE_PLANE && targetStatus != BEHIND_THE_PLANE) {
				outsideOfOnePlane = true;
				if (startStatus == ON_THE_PLANE)
					startPos += (0.1f - startDist) * planeNormal[i];
				if (targetStatus == ON_THE_PLANE)
					targetPos += (0.1f - targetDist) * planeNormal[i];
			} else if (startStatus == BEHIND_THE_PLANE && targetStatus == FRONT_OF_PLANE) {
				targetPos = lineStart +
					(-(DotProduct(planeNormal[i], lineStart) + planeDist[i]) / DotProduct(planeNormal[i], dirToGo)) *
						dirToGo;
			} else if (startStatus == FRONT_OF_PLANE && targetStatus == BEHIND_THE_PLANE) {
				startPos = lineStart +
					(-(DotProduct(planeNormal[i], lineStart) + planeDist[i]) / DotProduct(planeNormal[i], dirToGo)) *
						dirToGo;
			}
		}
	}

	if (!outsideOfOnePlane) {
		// the line crosses the box or lies in it: use the sphere around it
		CVector avgOfColPoints(0.0f, 0.0f, 0.0f);
		for (i = 0; i < 4; i++)
			avgOfColPoints += colCornerPos[i];
		avgOfColPoints *= 1.0f / 4.0f;

		float radiusSqr = 0.0f;
		for (i = 0; i < 4; i++) {
			float cornerDist = (colCornerPos[i] - avgOfColPoints).MagnitudeSqr();
			if (cornerDist > radiusSqr)
				radiusSqr = cornerDist;
		}

		CColSphere sphere;
		radiusSqr = Sqrt(radiusSqr);
		sphere.Set(radiusSqr * 1.1f, avgOfColPoints, 0, 0);
		CVector dirToDest = m_followPathDestPos - GetPosition();
		dirToDest.z = 0.0f;
		if (dirToDest.Magnitude() == 0.0f)
			return false;
		dirToDest.Normalise();
		if (sphere.IntersectRay(CVector(GetPosition()), dirToDest, startPos, targetPos) == 0) {
			m_pathNodeTimer = 0;
			if (m_nPedState == PED_FOLLOW_PATH)
				RestorePreviousState();
			return false;
		}
	}

	//! GUESS: not used, as width above; that so much code stood here is certain, what it was is not
	float distToEntity = (m_followPathWalkAroundEnt->GetPosition() - GetPosition()).Magnitude();
	float distToDestSq = (m_followPathDestPos - GetPosition()).MagnitudeSqr();
	int32 planeInFront = -1; // the last plane that the line enters
	int32 planeBehind = -1;  // the last plane that it leaves
	CVector lineStart = startPos;
	CVector dirToGo = targetPos - startPos;
	dirToGo.Normalise();
	for (i = 0; i < 4; i++) {
		float targetDist = DotProduct(planeNormal[i], targetPos) + planeDist[i];
		float startDist = DotProduct(planeNormal[i], startPos) + planeDist[i];

		if (startDist > 0.0f && targetDist < 0.0f) {
			startPos = lineStart +
				(-(planeDist[i] + DotProduct(planeNormal[i], lineStart)) / DotProduct(planeNormal[i], dirToGo)) *
					dirToGo;
			planeInFront = i;
		} else if (startDist < 0.0f && targetDist > 0.0f) {
			targetPos = lineStart +
				(-(planeDist[i] + DotProduct(planeNormal[i], lineStart)) / DotProduct(planeNormal[i], dirToGo)) *
					dirToGo;
			planeBehind = i;
		}
	}

	if (planeBehind < 0 || planeInFront < 0) {
		m_pathNodeTimer = 0;
		if (m_nPedState == PED_FOLLOW_PATH)
			RestorePreviousState();
		return false;
	}

	int32 behindCorner2 = WrapBoxCorner(planeBehind - 1);
	int32 behindCorner1 = WrapBoxCorner(planeBehind);
	int32 frontCorner1 = WrapBoxCorner(planeInFront - 1);
	int32 frontCorner2 = WrapBoxCorner(planeInFront);

	// the two ways round
	CVector destsVariant1[5];
	int32 numDestsVariant1 = 0;
	destsVariant1[numDestsVariant1++] = GetPosition();
	destsVariant1[numDestsVariant1++] = colCornerPos[frontCorner1];
	int32 corner1 = frontCorner1;
	while (corner1 != behindCorner1) {
		corner1 = (corner1 + 3) % 4;
		destsVariant1[numDestsVariant1] = colCornerPos[corner1];
		numDestsVariant1++;
	}
	destsVariant1[numDestsVariant1] = m_followPathDestPos;
	numDestsVariant1++;

	CVector destsVariant2[5];
	int32 numDestsVariant2 = 0;
	destsVariant2[numDestsVariant2++] = GetPosition();
	destsVariant2[numDestsVariant2++] = colCornerPos[frontCorner2];
	int32 corner2 = frontCorner2;
	while (corner2 != behindCorner2) {
		corner2 = (corner2 + 5) % 4;
		destsVariant2[numDestsVariant2] = colCornerPos[corner2];
		numDestsVariant2++;
	}
	destsVariant2[numDestsVariant2] = m_followPathDestPos;
	numDestsVariant2++;

	CVector avgOfColPoints(0.0f, 0.0f, 0.0f);
	for (int32 i = 0; i < 4; i++)
		avgOfColPoints += colCornerPos[i];
	avgOfColPoints *= 1.0f / 4.0f;

	CEntity *foundEnt1 = NULL;
	bool dests1isOk = true;
	int32 nodeToStopDestsVar1 = numDestsVariant1;
	{
		CVector prevDest = destsVariant1[0];
		for (i = 1; i < numDestsVariant1; i++) {
			const CVector &dest = destsVariant1[i];
			CVector routeNormalHalf = dest - prevDest;
			routeNormalHalf.z = 0.0f;
			routeNormalHalf.Normalise();
			routeNormalHalf = CVector(routeNormalHalf.y * 0.5f, -(routeNormalHalf.x * 0.5f), 0.0f);
			if (DotProduct(routeNormalHalf, dest - avgOfColPoints) < 0.0f) {
				routeNormalHalf.x = -routeNormalHalf.x;
				routeNormalHalf.y = -routeNormalHalf.y;
				routeNormalHalf.z = -routeNormalHalf.z;
			}

			CVector shiftedStart = prevDest + routeNormalHalf;
			CVector shiftedEnd = dest + routeNormalHalf;
			CColPoint foundCol;
			if (CWorld::ProcessLineOfSight(
					prevDest, dest, foundCol, foundEnt1, true, true, true, true, false, false, false, false, false) ||
				CWorld::ProcessLineOfSight(shiftedStart, shiftedEnd, foundCol, foundEnt1, true, true, true, true, false,
					false, false, false, false)) {
				if (foundEnt1 != m_followPathWalkAroundEnt && foundEnt1 != this && foundEnt1 != m_pSeekTarget) {
					if (foundEnt1->GetType() != ENTITY_TYPE_PED || ((CPed *)foundEnt1)->m_nPedState == PED_IDLE) {
						nodeToStopDestsVar1 = i;
						dests1isOk = false;
						break;
					}
					CVector dir = dest - prevDest;
					if (DotProduct(dir, foundEnt1->GetForward()) < 0.0f) {
						nodeToStopDestsVar1 = i;
						dests1isOk = false;
						break;
					}
					if (((CPed *)foundEnt1)->m_pedInObjective == this) {
						nodeToStopDestsVar1 = i;
						dests1isOk = false;
						break;
					}
				} else {
					foundEnt1 = NULL;
				}
			}
			prevDest = dest;
		}
	}

	CEntity *foundEnt2 = NULL;
	bool dests2isOk = true;
	int32 nodeToStopDestsVar2 = numDestsVariant2;
	{
		CVector prevDest = destsVariant2[0];
		for (i = 1; i < numDestsVariant2; i++) {
			const CVector &dest = destsVariant2[i];
			CVector routeNormalHalf = dest - prevDest;
			routeNormalHalf.z = 0.0f;
			routeNormalHalf.Normalise();
			routeNormalHalf = CVector(routeNormalHalf.y * 0.5f, -(routeNormalHalf.x * 0.5f), 0.0f);
			if (DotProduct(routeNormalHalf, dest - avgOfColPoints) < 0.0f) {
				routeNormalHalf.x = -routeNormalHalf.x;
				routeNormalHalf.y = -routeNormalHalf.y;
				routeNormalHalf.z = -routeNormalHalf.z;
			}

			CVector shiftedStart = prevDest + routeNormalHalf;
			CVector shiftedEnd = dest + routeNormalHalf;
			CColPoint foundCol;
			if (CWorld::ProcessLineOfSight(
					prevDest, dest, foundCol, foundEnt2, true, true, true, true, false, false, false, false, false) ||
				CWorld::ProcessLineOfSight(shiftedStart, shiftedEnd, foundCol, foundEnt2, true, true, true, true, false,
					false, false, false, false)) {
				if (foundEnt2 != m_followPathWalkAroundEnt && foundEnt2 != this && foundEnt2 != m_pSeekTarget) {
					if (foundEnt2->GetType() != ENTITY_TYPE_PED || ((CPed *)foundEnt2)->m_nPedState == PED_IDLE) {
						nodeToStopDestsVar2 = i;
						dests2isOk = false;
						break;
					}
					CVector dir = dest - prevDest;
					if (DotProduct(dir, foundEnt2->GetForward()) < 0.0f ||
						((CPed *)foundEnt2)->m_pedInObjective == this) {
						nodeToStopDestsVar2 = i;
						dests2isOk = false;
						break;
					}
				} else {
					foundEnt2 = NULL;
				}
			}
			prevDest = dest;
		}
	}

	float totalLengthVar1 = 0.0f;
	for (i = 0; i < numDestsVariant1 - 1; i++)
		totalLengthVar1 += (destsVariant1[i + 1] - destsVariant1[i]).Magnitude();

	float totalLengthVar2 = 0.0f;
	for (i = 0; i < numDestsVariant2 - 1; i++)
		totalLengthVar2 += (destsVariant2[i + 1] - destsVariant2[i]).Magnitude();

	int32 variantToUse;
	if (dests1isOk && dests2isOk) {
		if (totalLengthVar1 < totalLengthVar2)
			variantToUse = 1;
		else
			variantToUse = 2;
	} else if (dests1isOk) {
		variantToUse = 1;
	} else if (dests2isOk) {
		variantToUse = 2;
	} else if (nodeToStopDestsVar1 == 1 && nodeToStopDestsVar2 > 1) {
		variantToUse = 2;
	} else if (nodeToStopDestsVar1 > 1 && nodeToStopDestsVar2 == 1) {
		variantToUse = 1;
	} else if (foundEnt1 == foundEnt2) {
		if (totalLengthVar1 < totalLengthVar2)
			variantToUse = 1;
		else
			variantToUse = 2;
	} else {
		if (foundEnt1->GetColModel()->boundingSphere.radius < foundEnt2->GetColModel()->boundingSphere.radius)
			variantToUse = 1;
		else
			variantToUse = 2;
	}

	if (variantToUse == 1) {
		ClearFollowPath();
		for (i = 1; i < numDestsVariant1 - 1; i++) {
			CVector nodePos = destsVariant1[i];
			CPathNode &nextNode = m_pathNodeObjPool[m_nNumPathNodes];
			int32 x = nodePos.x * 8.0f, y = nodePos.y * 8.0f, z = nodePos.z * 8.0f;
			nextNode.x = x;
			nextNode.y = y;
			nextNode.z = z;
			m_pathNodesToGo[m_nNumPathNodes] = &nextNode;
			m_nNumPathNodes++;
		}
	} else if (variantToUse == 2) {
		ClearFollowPath();
		for (i = 1; i < numDestsVariant2 - 1; i++) {
			CVector nodePos = destsVariant2[i];
			CPathNode &nextNode = m_pathNodeObjPool[m_nNumPathNodes];
			int32 x = nodePos.x * 8.0f, y = nodePos.y * 8.0f, z = nodePos.z * 8.0f;
			nextNode.x = x;
			nextNode.y = y;
			nextNode.z = z;
			m_pathNodesToGo[m_nNumPathNodes] = &nextNode;
			m_nNumPathNodes++;
		}
	}

	if (m_nNumPathNodes == 0) {
		m_pathNodeTimer = 0;
		if (m_nPedState == PED_FOLLOW_PATH)
			RestorePreviousState();
		return false;
	}

	PedState oldLastState = m_nLastPedState;
	SetLastPedState(PED_NONE);
	SetStoredState();
	if (m_nLastPedState == PED_NONE)
		SetLastPedState(oldLastState);
	SetPedState(PED_FOLLOW_PATH);
	SetMoveState(m_followPathMoveState);
	return true;
}

void
CPed::ClearFollowPath() // 0x1E8538
{
	for (int32 i = 0; i < 8; i++)
		m_pathNodesToGo[i] = nil;
	m_nNumPathNodes = 0;
	m_nCurPathNodeId = 0;
}

void
CPed::FollowPath()
{
	m_pCurPathNode = m_pathNodesToGo[m_nCurPathNodeId];
	if (m_pathNodeTimer && CTimer::GetTimeInMilliseconds() > m_pathNodeTimer) {
		RestorePreviousState();
		ClearFollowPath();
		m_pathNodeTimer = 0;
		return;
	}
	if (!m_pathNodesToGo[m_nCurPathNodeId]) {
		RestorePreviousState();
		ClearFollowPath();
		m_pathNodeTimer = 0;
		return;
	}
	CVector2D pos;
	m_pathNodesToGo[m_nCurPathNodeId]->GetPosition2D(pos);
	m_vecSeekPos.x = pos.x;
	m_vecSeekPos.y = pos.y;
	m_vecSeekPos.z = GetPosition().z;
	if (Seek() && m_nCurPathNodeId == m_nNumPathNodes) {
		RestorePreviousState();
		ClearFollowPath();
		SetFollowPath(m_followPathDestPos, m_followPathAbortDist, m_followPathMoveState, m_followPathWalkAroundEnt,
			m_followPathTargetEnt, (int32)(m_pathNodeTimer - CTimer::GetTimeInMilliseconds()));
	}
}

void
CPed::SetEvasiveStep(CPhysical *reason, uint8 animType)
{
	AnimationId stepAnim;
	if (m_nPedState == PED_STEP_AWAY || !IsPedInControl() || ((IsPlayer() || !bRespondsToThreats) && animType == 0))
		return;
	float angleToFace = CGeneral::GetRadianAngleBetweenPoints(
		reason->GetPosition().x, reason->GetPosition().y, GetPosition().x, GetPosition().y);
	angleToFace = CGeneral::LimitRadianAngle(angleToFace);
	m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
	bool vehPressedHorn = false;
	float neededTurn = Abs(angleToFace - m_fRotationCur);
	if (neededTurn > PI)
		neededTurn = TWOPI - neededTurn;
	if (reason->GetType() == ENTITY_TYPE_VEHICLE && ((CVehicle *)reason)->m_vehType == VEHICLE_TYPE_CAR) {
		CVehicle *veh = (CVehicle *)reason;
		if (veh->m_nCarHornTimer != 0) {
			vehPressedHorn = true;
			if (!IsPlayer())
				animType = 1;
		}
	}
	if (neededTurn > HALFPI) {
		if (reason->GetModelIndex() != MI_RCBANDIT && !vehPressedHorn && animType == 0)
			return;
	}
	{
		SetLookFlag(reason, true);
		if (!(CGeneral::GetRandomNumber() & 1) || reason->GetModelIndex() == MI_RCBANDIT || animType != 0) {
			float dangerDirection =
				CGeneral::GetRadianAngleBetweenPoints(reason->m_vecMoveSpeed.x, reason->m_vecMoveSpeed.y, 0.0f, 0.0f);
			angleToFace += PI;
			if (angleToFace > PI)
				angleToFace -= TWOPI;
			float dangerZone = CGeneral::LimitRadianAngle(angleToFace - dangerDirection);
			if (dangerZone > 0.0f)
				angleToFace = dangerDirection - HALFPI;
			else
				angleToFace = dangerDirection + HALFPI;
			stepAnim = ANIM_STD_NUM;
			if (animType == 0 || animType == 1)
				stepAnim = ANIM_STD_EVADE_STEP;
			else if (animType == 2)
				stepAnim = ANIM_STD_HANDSCOWER;
			if (RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, stepAnim))
				return;
			CAnimBlendAssociation *stepAssoc =
				CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, stepAnim, 8.0f);
			stepAssoc->flags &= ~ASSOC_DELETEFADEDOUT;
			stepAssoc->SetFinishCallback(PedEvadeCB, this);
		} else {
			if (RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_HAILTAXI))
				return;
			CAnimBlendAssociation *stepAssoc =
				CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HAILTAXI, 8.0f);
			stepAssoc->flags &= ~ASSOC_DELETEFADEDOUT;
			stepAssoc->SetFinishCallback(PedEvadeCB, this);
		}
		if (animType == 0)
			Say(SOUND_PED_EVADE);
		m_fRotationCur = CGeneral::LimitRadianAngle(angleToFace);
		ClearAimFlag();
		PedState lastState = m_nLastPedState;
		m_nLastPedState = PED_NONE;
		SetStoredState();
		if (m_nLastPedState == PED_NONE)
			m_nLastPedState = lastState;
		SetPedState(PED_STEP_AWAY);
	}
}

void
CPed::SetEvasiveDive(CPhysical *reason, uint8 onlyRandomJump)
{
	if (!IsPedInControl() || !bRespondsToThreats)
		return;
	CAnimBlendAssociation *animAssoc;
	bool handsUp = false;
	float angleToFace = m_fRotationCur;
	CVehicle *veh = (CVehicle *)reason;
	if (reason->GetType() == ENTITY_TYPE_VEHICLE && veh->m_vehType == VEHICLE_TYPE_CAR && veh->m_nCarHornTimer != 0) {
		//! MAYBE: a variable of its own is needed for the match
		bool jump = true;
		if (!IsPlayer())
			onlyRandomJump = jump;
	}
	if (!onlyRandomJump) {
		if (IsPlayer()) {
			((CPlayerPed *)this)->m_nEvadeAmount = 5;
			((CPlayerPed *)this)->m_pEvadingFrom = reason;
			reason->RegisterReference((CEntity **)&((CPlayerPed *)this)->m_pEvadingFrom);
			return;
		}
		angleToFace = CGeneral::GetRadianAngleBetweenPoints(
			reason->GetPosition().x, reason->GetPosition().y, GetPosition().x, GetPosition().y);
		angleToFace = CGeneral::LimitRadianAngle(angleToFace);
		m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
		float neededTurn = Abs(angleToFace - m_fRotationCur);
		if (neededTurn > PI)
			neededTurn = TWOPI - neededTurn;
		if (neededTurn > HALFPI) {
			if (CGeneral::GetRandomNumber() & 7)
				return;
		} else if (CGeneral::GetRandomNumber() & 1)
			handsUp = true;
		angleToFace += HALFPI;
		if (CGeneral::GetRandomNumber() & 1)
			angleToFace -= PI;
		Say(SOUND_PED_EVADE);
	} else if (reason) {
		angleToFace =
			CGeneral::GetRadianAngleBetweenPoints(reason->m_vecMoveSpeed.x, reason->m_vecMoveSpeed.y, 0.0f, 0.0f);
		angleToFace += (CGeneral::GetRandomNumber() & 1) * PI + -HALFPI;
		angleToFace = CGeneral::LimitRadianAngle(angleToFace);
	}
	if (handsUp || (!IsPlayer() && m_pedStats->m_flags & STAT_NO_DIVE)) {
		m_fRotationCur = angleToFace;
		ClearLookFlag();
		ClearAimFlag();
		SetLookFlag(reason, true);
		animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_HANDSUP);
		if (animAssoc)
			return;
		animAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HANDSUP, 8.0f);
		animAssoc->flags &= ~ASSOC_DELETEFADEDOUT;
		animAssoc->SetFinishCallback(PedEvadeCB, this);
		PedState lastState = m_nLastPedState;
		m_nLastPedState = PED_NONE;
		SetStoredState();
		if (m_nLastPedState == PED_NONE)
			m_nLastPedState = lastState;
		SetPedState(PED_STEP_AWAY);
	} else {
		m_fRotationCur = angleToFace;
		ClearLookFlag();
		ClearAimFlag();
		SetStoredState();
		SetPedState(PED_DIVE_AWAY);
		animAssoc =
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_EVADE_DIVE, 8.0f);
		animAssoc->SetFinishCallback(PedEvadeCB, this);
	}
	if (reason->IsVehicle() && m_nPedType == PEDTYPE_COP) {
		if (veh->pDriver && veh->pDriver->IsPlayer()) {
			CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.RegisterCrime_Immediately(
				CRIME_RECKLESS_DRIVING, GetPosition(), (uintptr)this, false);
			CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.RegisterCrime_Immediately(
				CRIME_SPEEDING, GetPosition(), (uintptr)this, false);
		}
	}
}

void
CPed::PedEvadeCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (animAssoc) {
		if (animAssoc->animId == ANIM_STD_EVADE_DIVE) {
			ped->bUpdateAnimHeading = true;
			ped->ClearLookFlag();
			if (ped->m_nPedState == PED_DIVE_AWAY) {
				ped->m_getUpTimer = CTimer::GetTimeInMilliseconds() + 1;
				ped->SetPedState(PED_FALL);
			}
			animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
			animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		} else if (!(animAssoc->flags & ASSOC_FADEOUTWHENDONE)) {
			if (ped->m_nPedState != PED_ARRESTED) {
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				if (animAssoc->blendDelta >= 0.0f)
					animAssoc->blendDelta = -4.0f;
				ped->ClearLookFlag();
				if (ped->m_nPedState == PED_DIVE_AWAY || ped->m_nPedState == PED_STEP_AWAY)
					ped->RestorePreviousState();
			}
		} else {
			ped->ClearLookFlag();
			if (ped->m_nPedState == PED_DIVE_AWAY || ped->m_nPedState == PED_STEP_AWAY)
				ped->RestorePreviousState();
		}
	} else {
		ped->ClearLookFlag();
		if (ped->m_nPedState == PED_DIVE_AWAY || ped->m_nPedState == PED_STEP_AWAY)
			ped->RestorePreviousState();
	}
}

void
CPed::SetDie(AnimationId animId, float delta, float speed)
{
	if (m_attachedTo && m_attachedTo->GetModelIndex() == MI_MAVERICK)
		m_attachedTo = NULL;
	if (m_attractor)
		GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
	if (this == FindPlayerPed()) {
		if (!FindPlayerPed()->m_bCanBeDamaged)
			return;
		if (!FindPlayerPed()->bIsDrowning) {
			CVehicle *veh = FindPlayerVehicle();
			if (veh && !veh->bIsDrowning)
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_PED_CRUNCH, 1.0f);
		}
		Say(SOUND_PED_DAMAGE);
	}
	m_threatEntity = NULL;
	if (m_nPedState == PED_DIE || m_nPedState == PED_DEAD)
		return;
	CAnimBlendAssociation *dieAssoc = NULL;
	if (m_nPedState == PED_FALL || m_nPedState == PED_GETUP)
		delta *= 0.5f;
	SetStoredState();
	ClearAll();
	m_fHealth = 0.0f;
	if (m_nPedState == PED_DRIVING) {
		if (!IsPlayer() && (!m_pMyVehicle || m_pMyVehicle->m_vehType != VEHICLE_TYPE_BIKE))
			FlagToDestroyWhenNextProcessed();
	} else if (bInVehicle) {
		if (m_pVehicleAnim)
			m_pVehicleAnim->blendDelta = -1000.0f;
	} else if (GetPedState() == PED_ENTER_CAR || GetPedState() == PED_CARJACK)
		QuitEnteringCar();
	SetPedState(PED_DIE);
	if (animId != ANIM_STD_NUM) {
		dieAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, animId, delta);
		if (speed > 0.0f)
			dieAssoc->speed = speed;
		dieAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
		if (dieAssoc->IsRunning()) {
			dieAssoc->SetFinishCallback(FinishDieAnimCB, this);
			bIsPedDieAnimPlaying = true;
		}
	} else
		bIsPedDieAnimPlaying = false;
	Say(SOUND_PED_DEATH);
	if (m_nLastPedState == PED_ENTER_CAR || m_nLastPedState == PED_CARJACK)
		QuitEnteringCar();
	if (!bInVehicle)
		StopNonPartialAnims();
	m_bloodyFootprintCountOrDeathTime = CTimer::GetTimeInMilliseconds();
	if (!CGame::nastyGame && animId == ANIM_STD_HIT_FLOOR) {
		if (dieAssoc) {
			dieAssoc->SetCurrentTime(dieAssoc->hierarchy->totalLength - 0.01f);
			dieAssoc->SetRun();
		}
	}
}

void
CPed::FinishDieAnimCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (ped->bIsPedDieAnimPlaying)
		ped->bIsPedDieAnimPlaying = false;
}

void
CPed::SetDead()
{
	if (!RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_DROWN))
		bUsesCollision = false;
	m_fHealth = 0.0f;
	if (m_nPedState == PED_DRIVING)
		bIsVisible = false;
	SetPedState(PED_DEAD);
	m_pVehicleAnim = NULL;
	m_pCollidingEntity = NULL;
	if (this == FindPlayerPed() || bDoesntDropWeaponsOnDeath)
		RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
	CEventList::RegisterEvent(EVENT_INJURED_PED, EVENT_ENTITY_PED, this, NULL, 250);
	if (this != FindPlayerPed()) {
		RemoveWeaponAnims(0, -1000.0f);
		if (!bDoesntDropWeaponsOnDeath)
			CreateDeadPedWeaponPickups();
		CreateDeadPedMoney();
	}
	m_currentWeapon = WEAPONTYPE_UNARMED;
	m_bloodyFootprintCountOrDeathTime = CTimer::GetTimeInMilliseconds();
	m_deadBleeding = false;
	bDoBloodyFootprints = false;
	bVehExitWillBeInstant = false;
	CEventList::RegisterEvent(EVENT_DEAD_PED, EVENT_ENTITY_PED, this, NULL, 1000);
}

void
CPed::Die()
{
}

void
CPed::SetChat(CEntity *chatWith, uint32 time)
{
	if (m_nPedState != PED_CHAT) {
		m_nLastPedState = PED_NONE;
		SetStoredState();
	}
	SetPedState(PED_CHAT);
	SetMoveState(PEDMOVE_STILL);
	m_lookTimer = 0;
	SetLookFlag(chatWith, true, true);
	m_chatTimer = CTimer::GetTimeInMilliseconds() + time;
	m_lookTimer = CTimer::GetTimeInMilliseconds() + 3000;
}

void
CPed::Chat()
{
	// We're already looking to our partner
	if (bIsLooking && TurnBody())
		ClearLookFlag();
	if (!m_pLookTarget || !m_pLookTarget->IsPed()) {
		ClearChat();
		return;
	}
	CPed *partner = (CPed *)m_pLookTarget;
	if (partner->m_nPedState != PED_CHAT) {
		ClearChat();
		m_chatTimer = CTimer::GetTimeInMilliseconds() + 30000;
		if (partner->m_pedInObjective) {
			if (partner->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT ||
				partner->m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE)
				ReactToAttack(partner->m_pedInObjective);
		}
		return;
	}
	CAnimBlendAssociation *chatAssoc;
	if (bIsTalking) {
		if (CGeneral::GetRandomNumber() < 512) {
			chatAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_CHAT);
			if (chatAssoc) {
				chatAssoc->blendDelta = -4.0f;
				chatAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			bIsTalking = false;
		} else
			Say(SOUND_PED_CHAT);
	} else {
		if (CGeneral::GetRandomNumber() < 20 &&
			!RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_IDLE)) {
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
		}
		if (!partner->bIsTalking &&
			!RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_IDLE)) {
			chatAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_CHAT, 4.0f);
			float chatTime = CGeneral::GetRandomNumberInRange(0.0f, 3.0f);
			chatAssoc->SetCurrentTime(chatTime);
			bIsTalking = true;
			Say(SOUND_PED_CHAT);
		}
	}
	if (m_chatTimer && CTimer::GetTimeInMilliseconds() > m_chatTimer) {
		ClearChat();
		m_chatTimer = CTimer::GetTimeInMilliseconds() + 30000;
	}
}

void
CPed::ClearChat()
{
	CAnimBlendAssociation *animAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_CHAT);
	if (animAssoc) {
		animAssoc->blendDelta = -8.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	bIsTalking = false;
	ClearLookFlag();
	RestorePreviousState();
	if (m_objective == OBJECTIVE_BUY_ICE_CREAM) {
		bBoughtIceCream = true;
		SetObjective(OBJECTIVE_NONE);
		SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
	}
}

bool
CPed::FacePhone()
{
	float currentRot = RADTODEG(m_fRotationCur);
	float phoneDir = atan2f(GetPosition().x - gPhoneInfo.m_aPhones[m_phoneId].m_vecPos.x,
		gPhoneInfo.m_aPhones[m_phoneId].m_vecPos.y - GetPosition().y);
	SetLookFlag(phoneDir, true, true);
	phoneDir = CGeneral::LimitAngle(phoneDir);
	m_moved = CVector2D(0.0f, 0.0f);
	if (currentRot + 180.0f < phoneDir)
		phoneDir -= 360.0f;
	else if (currentRot - 180.0f > phoneDir)
		phoneDir += 360.0f;
	float neededTurn = currentRot - phoneDir;
	if (Abs(neededTurn) > 0.75f) {
		currentRot -= neededTurn * 0.2f;
		m_fRotationCur = DEGTORAD(currentRot);
		return false;
	}
	SetIdle();
	ClearLookFlag();
	m_phoneTalkTimer = CTimer::GetTimeInMilliseconds() + 10000;
	return true;
}

bool
CPed::MakePhonecall()
{
	if (m_phoneTalkTimer < CTimer::GetTimeInMilliseconds()) {
		SetIdle();
		gPhoneInfo.m_aPhones[m_phoneId].m_nState = PHONE_STATE_FREE;
		m_phoneId = -1;
		return true;
	}
	return false;
}

void
StartTalkingOnMobileCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (ped->m_nPedState == PED_ANSWER_MOBILE)
		CAnimManager::BlendAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_PHONE_TALK, 4.0f);
}

void
FinishTalkingOnMobileCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (ped->m_storedWeapon != WEAPONTYPE_UNIDENTIFIED) {
		ped->RemoveWeaponModel(MI_MOBILE);
		ped->SetCurrentWeapon(ped->m_storedWeapon);
		ped->m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
	}
	ped->m_lookTimer = 0;
}

void
CPed::SetAnswerMobile()
{
	if (m_nPedState != PED_ANSWER_MOBILE && m_nPedState != PED_DIE && m_nPedState != PED_DEAD) {
		TheCamera.ClearPlayerWeaponMode();
		CWeaponEffects::ClearCrossHair();
		ClearPointGunAt();
		unk_298 = -1;
		m_pPointGunAt = nil;
		SetPedState(PED_ANSWER_MOBILE);
		RemoveWeaponAnims(GetWeapon()->m_eWeaponType, -4.0f);
		CAnimBlendAssociation *assoc =
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_PHONE_IN, 4.0f);
		assoc->SetFinishCallback(StartTalkingOnMobileCB, this);
		m_lookTimer = 0x7FFFFFFF;
		if (m_storedWeapon == WEAPONTYPE_UNIDENTIFIED)
			m_storedWeapon = GetWeapon()->m_eWeaponType;
		RemoveWeaponModel(-1);
	}
}

void
CPed::ClearAnswerMobile()
{
	if (m_nLastPedState == PED_ANSWER_MOBILE)
		m_nLastPedState = PED_NONE;
	if (RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_PHONE_TALK)) {
		CAnimBlendAssociation *assoc =
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_PHONE_OUT, 8.0f);
		assoc->SetFinishCallback(FinishTalkingOnMobileCB, this);
	} else
		FinishTalkingOnMobileCB(NULL, this);
	if (m_nPedState == PED_ANSWER_MOBILE) {
		m_nPedState = PED_IDLE;
		RestorePreviousState();
		m_pVehicleAnim = NULL;
	}
}

void
CPed::AnswerMobile()
{
	if (!IsPedInControl())
		return;
	CAnimBlendAssociation *phoneInAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_PHONE_IN);
	CAnimBlendAssociation *phoneOutAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_PHONE_OUT);
	CAnimBlendAssociation *phoneTalkAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_PHONE_TALK);
	if (!phoneInAssoc && !phoneTalkAssoc && !phoneOutAssoc)
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_PHONE_TALK, 4.0f);
	else if (phoneInAssoc) {
		if (phoneInAssoc->currentTime >= 0.35f && !m_pWeaponModel)
			AddWeaponModel(MI_MOBILE);
	} else if (phoneOutAssoc) {
		if (phoneOutAssoc->currentTime >= 0.5f && phoneOutAssoc->currentTime - phoneOutAssoc->timeStep < 0.5f) {
			RemoveWeaponModel(MI_MOBILE);
			SetCurrentWeapon(m_storedWeapon);
			m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
		}
	}
}

void
CPed::Teleport(CVector pos)
{
	CWorld::Remove(this);
	SetPosition(pos);
	bIsStanding = false;
	bIsStanding = true;
	m_nPedStateTimer = 0;
	CVector2D zero(0.0f, 0.0f);
	m_action.x = zero.x;
	m_action.y = zero.x;
	m_pDamageEntity = NULL;
	CWorld::Add(this);
}

void
CPed::SetSeekCar(CVehicle *car, uint32 doorNode)
{
	if (m_nPedState == PED_SEEK_CAR || !CanSetPedState() || m_nPedState == PED_DRIVING)
		return;
	SetStoredState();
	m_pSeekTarget = car;
	m_pSeekTarget->RegisterReference(&m_pSeekTarget);
	m_carInObjective = car;
	m_carInObjective->RegisterReference((CEntity **)&m_carInObjective);
	m_pMyVehicle = car;
	m_pMyVehicle->RegisterReference((CEntity **)&m_pMyVehicle);
	m_pSeekTarget->RegisterReference(&m_pSeekTarget);
	m_vehDoor = doorNode;
	m_distanceToCountSeekDone = 0.5f;
	SetPedState(PED_SEEK_CAR);
}

// GetCarDoorFlag with the windscreen (bikes) as well; name ours
//! MAYBE: a helper of ours, whether the original had one is not known
inline uint8
GetGettingInDoorFlag(int32 door)
{
	switch (door) {
	case CAR_DOOR_LF:
	case CAR_WINDSCREEN: return CAR_DOOR_FLAG_LF;
	case CAR_DOOR_LR: return CAR_DOOR_FLAG_LR;
	case CAR_DOOR_RF: return CAR_DOOR_FLAG_RF;
	case CAR_DOOR_RR: return CAR_DOOR_FLAG_RR;
	default: return CAR_DOOR_FLAG_UNKNOWN;
	}
}

void
CPed::SeekCar()
{
	CVector dest(0.0f, 0.0f, 0.0f);
	CVehicle *vehToSeek = m_carInObjective;
	if (!vehToSeek) {
		RestorePreviousState();
		return;
	}
	CVector ourPos = GetPosition();
	CVector distance;
	if (m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		if (m_carJackTimer > CTimer::GetTimeInMilliseconds()) {
			SetMoveState(PEDMOVE_STILL);
			return;
		}
		if (vehToSeek->GetModelIndex() == MI_COACH)
			GetNearestDoor(vehToSeek, dest);
		else if (vehToSeek->m_vehType == VEHICLE_TYPE_TRAIN) {
			if (vehToSeek->GetStatus() != STATUS_TRAIN_NOT_MOVING || !GetNearestTrainDoor(vehToSeek, dest)) {
				RestorePreviousObjective();
				RestorePreviousState();
				return;
			}
		} else {
			if (!GetNearestPassengerDoor(vehToSeek, dest)) {
				if (vehToSeek->m_nNumPassengers == vehToSeek->m_nNumMaxPassengers) {
					RestorePreviousObjective();
					RestorePreviousState();
				} else
					SetMoveState(PEDMOVE_STILL);
				bVehEnterDoorIsBlocked = true;
				return;
			}
			bVehEnterDoorIsBlocked = false;
		}
	} else if (vehToSeek->m_vehType == VEHICLE_TYPE_BIKE)
		GetNearestDoor(vehToSeek, dest);
	else if (m_vehDoor && m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		if (IsRoomToBeCarJacked())
			dest = GetPositionToOpenCarDoor(vehToSeek, m_vehDoor, this);
		else if (m_nPedType == PEDTYPE_COP)
			dest = GetPositionToOpenCarDoor(vehToSeek, CAR_DOOR_RF, this);
		else
			SetMoveState(PEDMOVE_STILL);
	} else {
		GetNearestDoor(vehToSeek, dest);
		IsPlayer();
	}
	if (dest.x == 0.0f && dest.y == 0.0f) {
		if ((IsPlayer() || CharCreatedBy == MISSION_CHAR) && vehToSeek->VehicleCreatedBy == MISSION_VEHICLE &&
			!vehToSeek->pDriver && vehToSeek->CanPedOpenLocks(this)) {
			dest = vehToSeek->GetPosition();
			if (bCollidedWithMyVehicle) {
				WarpPedIntoCar(m_pMyVehicle);
				return;
			}
		} else {
			RestorePreviousState();
			if (IsPlayer())
				ClearObjective();
			else if (CharCreatedBy == RANDOM_CHAR)
				m_carJackTimer = CTimer::GetTimeInMilliseconds() + 30000;
			SetMoveState(PEDMOVE_STILL);
			if (IsPlayer())
				TheCamera.ClearPlayerWeaponMode();
			CCarCtrl::RemoveFromInterestingVehicleList(vehToSeek);
			return;
		}
	}
	bool foundBetterPosToSeek = PossiblyFindBetterPosToSeekCar(&dest, vehToSeek);
	m_vecSeekPos = dest;
	distance = m_vecSeekPos - ourPos;
	float distSq = distance.MagnitudeSqr();
	if (bIsRunning ||
		vehToSeek->pDriver && distSq > sq(2.0f) &&
			(Abs(vehToSeek->m_vecMoveSpeed.x) > 0.01f || Abs(vehToSeek->m_vecMoveSpeed.y) > 0.01f))
		SetMoveState(PEDMOVE_RUN);
	else if (distSq < sq(2.0f))
		SetMoveState(PEDMOVE_WALK);
	if (distSq < 1.0f) {
		if (distSq < 2.0f * vehToSeek->GetColModel()->boundingBox.max.x)
			bCanPedEnterSeekedCar = true;
	} else
		bCanPedEnterSeekedCar = false;
	if (vehToSeek->m_nGettingInFlags & GetGettingInDoorFlag(m_vehDoor))
		bVehEnterDoorIsBlocked = true;
	else
		bVehEnterDoorIsBlocked = false;
	if (Seek() && !foundBetterPosToSeek && dest.z < GetPosition().z + 1.6f && dest.z > GetPosition().z - 0.7f) {
		if (vehToSeek->m_vehType == VEHICLE_TYPE_TRAIN) {
			SetEnterTrain(vehToSeek, m_vehDoor);
			return;
		}
		m_fRotationCur = m_fRotationDest;
		if (bVehEnterDoorIsBlocked) {
			SetMoveState(PEDMOVE_STILL);
			return;
		}
		vehToSeek->SetIsStatic(false);
		if (m_objective == OBJECTIVE_SOLICIT_VEHICLE)
			SetSolicit(1000);
		else if (m_objective == OBJECTIVE_BUY_ICE_CREAM)
			SetBuyIceCream();
		else if (vehToSeek->m_nNumGettingIn < vehToSeek->m_nNumMaxPassengers + 1 && vehToSeek->CanPedEnterCar()) {
			switch (vehToSeek->GetStatus()) {
			case STATUS_PLAYER:
			case STATUS_SIMPLE:
			case STATUS_PHYSICS:
			case STATUS_PLAYER_DISABLED:
				if (vehToSeek->m_vehType == VEHICLE_TYPE_BIKE) {
					if ((!m_leader || m_leader != vehToSeek->pDriver) &&
						((m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_RF || m_vehDoor == CAR_WINDSCREEN) &&
								vehToSeek->pDriver ||
							(m_vehDoor == CAR_DOOR_LR || m_vehDoor == CAR_DOOR_RR) && vehToSeek->pPassengers[0]))
						SetCarJack(vehToSeek);
					else
						SetEnterCar(vehToSeek, m_vehDoor);
				} else if (!vehToSeek->bIsBus && (!m_leader || m_leader != vehToSeek->pDriver) &&
					(m_vehDoor == CAR_DOOR_LF && vehToSeek->pDriver ||
						m_vehDoor == CAR_DOOR_RF && vehToSeek->pPassengers[0] ||
						m_vehDoor == CAR_DOOR_LR && vehToSeek->pPassengers[1] ||
						m_vehDoor == CAR_DOOR_RR && vehToSeek->pPassengers[2])) {
					SetCarJack(vehToSeek);
					if (m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER && m_vehDoor != CAR_DOOR_LF)
						vehToSeek->pDriver->bFleeAfterExitingCar = true;
				} else
					SetEnterCar(vehToSeek, m_vehDoor);
				break;
			case STATUS_ABANDONED:
				if (vehToSeek->m_vehType == VEHICLE_TYPE_BIKE) {
					if ((m_vehDoor == CAR_DOOR_LR || m_vehDoor == CAR_DOOR_RR) && vehToSeek->pPassengers[0]) {
						if (vehToSeek->pPassengers[0]->bDontDragMeOutCar) {
							if (IsPlayer())
								SetEnterCar(vehToSeek, m_vehDoor);
						} else
							SetCarJack(vehToSeek);
					} else
						SetEnterCar(vehToSeek, m_vehDoor);
				} else if (m_vehDoor == CAR_DOOR_RF && vehToSeek->pPassengers[0]) {
					if (vehToSeek->pPassengers[0]->bDontDragMeOutCar) {
						if (IsPlayer())
							SetEnterCar(vehToSeek, m_vehDoor);
					} else
						SetCarJack(vehToSeek);
				} else
					SetEnterCar(vehToSeek, m_vehDoor);
				break;
			case STATUS_WRECKED: SetIdle(); break;
			}
		} else
			RestorePreviousState();
	}
}

bool
CPed::CheckForExplosions(CVector2D &area)
{
	int event = 0;
	if (CEventList::FindClosestEvent(EVENT_EXPLOSION, GetPosition(), &event)) {
		area = CVector2D(gaEvent[event].posn.x, gaEvent[event].posn.y);
		int32 ref = gaEvent[event].entityRef;
		eEventEntity type = gaEvent[event].entityType;
		CEntity *actualEntity = NULL;
		switch (type) {
		case EVENT_ENTITY_PED: actualEntity = CPools::GetPed(ref); break;
		case EVENT_ENTITY_VEHICLE: actualEntity = CPools::GetVehicle(ref); break;
		case EVENT_ENTITY_OBJECT: actualEntity = CPools::GetObject(ref); break;
		default: break;
		}
		if (actualEntity) {
			m_pEventEntity = actualEntity;
			m_pEventEntity->RegisterReference((CEntity **)&m_pEventEntity);
			bGonnaInvestigateEvent = true;
		} else
			bGonnaInvestigateEvent = false;
		CEventList::ClearEvent(event);
		return true;
	} else if (CEventList::FindClosestEvent(EVENT_FIRE, GetPosition(), &event)) {
		area = CVector2D(gaEvent[event].posn.x, gaEvent[event].posn.y);
		CEventList::ClearEvent(event);
		bGonnaInvestigateEvent = false;
		return true;
	}
	bGonnaInvestigateEvent = false;
	return false;
}

CPed *
CPed::CheckForGunShots()
{
	CVector unused; //! GUESS: unused, inferred from the size of the frame
	int event = 0;
	if (CEventList::FindClosestEvent(EVENT_GUNSHOT, GetPosition(), &event)) {
		int32 type = gaEvent[event].entityType;
		int32 ref = gaEvent[event].entityRef;
		if (type == EVENT_ENTITY_PED) {
			bGonnaInvestigateEvent = false;
			return CPools::GetPed(ref);
		}
	}
	bGonnaInvestigateEvent = false;
	return nil;
}

CPed *
CPed::CheckForDeadPeds()
{
	int event = 0;
	if (CEventList::FindClosestEvent(EVENT_DEAD_PED, GetPosition(), &event)) {
		int32 type = gaEvent[event].entityType;
		int32 ref = gaEvent[event].entityRef;
		if (type == EVENT_ENTITY_PED) {
			bGonnaInvestigateEvent = true;
			return CPools::GetPed(ref);
		}
	}
	bGonnaInvestigateEvent = false;
	return nil;
}

bool
CPed::IsPlayer() const
{
	return m_nPedType == PEDTYPE_PLAYER1;
}

bool
CPed::IsGangMember() const
{
	if (m_nPedType >= PEDTYPE_GANG1)
		if (m_nPedType <= PEDTYPE_GANG9)
			return true;
	return false;
}

bool
IsPedPointerValid(CPed *pPed)
{
	if (!IsPedPointerValid_NotInWorld(pPed))
		return false;
	if (pPed->bInVehicle && pPed->m_pMyVehicle)
		return IsEntityPointerValid(pPed->m_pMyVehicle);
	return pPed->m_entryInfoList.first || pPed == FindPlayerPed();
}

bool
IsPedPointerValid_NotInWorld(CPed *ped)
{
	if (ped == nil)
		return false;
#ifdef LCS_LIBRW // with the reserve of pools.h
	return (uint32)(CPools::GetPedPool()->GetIndex(ped) >> 8) < (uint32)CPools::GetPedPool()->GetSize() + 1;
#else
	return (uint32)(CPools::GetPedPool()->GetIndex(ped) >> 8) < NUMPEDS;
#endif
}

bool
CPed::IsPointerValid()
{
	int32 pedIndex = CPools::GetPedPool()->GetIndex(this) >> 8;
#ifdef LCS_LIBRW // with the reserve of pools.h
	if (pedIndex < 0 || pedIndex >= CPools::GetPedPool()->GetSize())
#else
	if (pedIndex < 0 || pedIndex >= 70)
#endif
		return false;
	if (m_entryInfoList.first == nil && this != FindPlayerPed())
		return false;
	return true;
}

void
CPed::SetPedPositionInCar()
{
	bool notYet = false;
	if (bChangedSeat) {
		if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
			if (RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_BIKE_JUMPON_LHS) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_BIKE_JUMPON_RHS) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_BIKE_KICK)) {
				LineUpPedWithCar(LINE_UP_TO_CAR_START);
				return;
			}
			bChangedSeat = false;
		} else {
			if (RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)75) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)76) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)77) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)93) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)78) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)95) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)96) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)172) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)176) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)171) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)175) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)180) ||
				RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)181) ||
				(RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)81), true))
				notYet = true;
		}
		if (notYet) {
			LineUpPedWithCar(LINE_UP_TO_CAR_START);
			bChangedSeat = false;
			return;
		}
	}
	CVehicleModelInfo *vehModel = (CVehicleModelInfo *)CModelInfo::GetModelInfo(m_pMyVehicle->GetModelIndex());
	CVector seatPos;
	CVector offset;
	CMatrix newMat(m_pMyVehicle->GetMatrix());
	CMatrix tempMat;
	if (this == m_pMyVehicle->pDriver) {
		seatPos = vehModel->GetFrontSeatPosn();
		AdjustFrontSeatPosition(seatPos);
		if (m_pMyVehicle->m_vehType != VEHICLE_TYPE_BOAT && m_pMyVehicle->m_vehType != VEHICLE_TYPE_BIKE)
			seatPos.x = -seatPos.x;
		if (m_pMyVehicle->bIsBus)
			seatPos.y += 1.0f;
	} else if (this == m_pMyVehicle->pPassengers[0]) {
		if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE)
			seatPos = vehModel->m_positions[CAR_POS_BACKSEAT];
		else
			seatPos = vehModel->GetFrontSeatPosn();
	} else if (this == m_pMyVehicle->pPassengers[1]) {
		seatPos = vehModel->m_positions[CAR_POS_BACKSEAT];
		seatPos.x = -seatPos.x;
	} else if (this == m_pMyVehicle->pPassengers[2]) {
		seatPos = vehModel->m_positions[CAR_POS_BACKSEAT];
	} else {
		seatPos = vehModel->GetFrontSeatPosn();
	}
	if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
		((CBike *)m_pMyVehicle)->CalculateLeanMatrix();
		newMat = ((CBike *)m_pMyVehicle)->m_leanMatrix;
	}
	offset = Multiply3x3(newMat, seatPos);
	newMat.px += offset.x;
	newMat.py += offset.y;
	newMat.pz += offset.z;
	tempMat.SetUnity();
	if (m_pMyVehicle->bIsVan) {
		if (this == m_pMyVehicle->pPassengers[1]) {
			m_fRotationCur = m_pMyVehicle->GetForward().Heading() - HALFPI;
			tempMat.SetTranslate(0.0f, 0.0f, 0.0f);
			tempMat.RotateZ(-HALFPI);
			tempMat.Translate(0.0f, 0.6f, 0.0f);
			newMat *= tempMat;
		} else if (this == m_pMyVehicle->pPassengers[2]) {
			m_fRotationCur = m_pMyVehicle->GetForward().Heading() + HALFPI;
			tempMat.SetTranslate(0.0f, 0.0f, 0.0f);
			tempMat.RotateZ(HALFPI);
			newMat *= tempMat;
		} else {
			m_fRotationCur = m_pMyVehicle->GetForward().Heading();
		}
	} else {
		m_fRotationCur = m_pMyVehicle->GetForward().Heading();
	}
	SetMatrix(newMat);
}

void
CPed::LookForSexyPeds()
{
	int32 i = 0;

	if ((!IsPedInControl() && m_nPedState != PED_DRIVING) || m_lookTimer >= CTimer::GetTimeInMilliseconds() ||
		m_nPedType != PEDTYPE_CIVMALE)
		return;
	for (; i < m_numNearPeds; i++) {
		if (CanSeeEntity(m_nearPeds[i], DEGTORAD(60.0f))) {
			CPed *ped = m_nearPeds[i];
			bool sexy = false;
			CVector dist = GetPosition() - ped->GetPosition();
			if (dist.Magnitude() < 10.0f && ped->m_pedStats->m_sexiness > m_pedStats->m_sexiness &&
				ped->m_nPedType == PEDTYPE_CIVFEMALE)
				sexy = true;
			if (sexy) {
				SetLookFlag(m_nearPeds[i], false);
				m_lookTimer = CTimer::GetTimeInMilliseconds() + 4000;
				Say(SOUND_PED_CHAT_SEXY_MALE);
				return;
			}
		}
	}
	m_lookTimer = CTimer::GetTimeInMilliseconds() + 10000;
}

void
CPed::LookForSexyCars()
{
	if (!IsPedInControl() && m_nPedState != PED_DRIVING)
		return;
	int32 foundVehId = 0;
	uint32 bestPriceYet = 0;
	if (m_lookTimer < CTimer::GetTimeInMilliseconds()) {
		CEntity *vehicles[8];
		int16 lastVehicle;
		CWorld::FindObjectsInRange(
			CVector(GetPosition()), 10.0f, true, &lastVehicle, 6, vehicles, false, true, false, false, false);
		for (int16 vehId = 0; vehId < lastVehicle; vehId++) {
			CVehicle *veh = (CVehicle *)vehicles[vehId];
			if (veh != m_pMyVehicle && veh->pHandling->nMonetaryValue > bestPriceYet) {
				bestPriceYet = veh->pHandling->nMonetaryValue;
				foundVehId = vehId;
			}
		}
		if (lastVehicle > 0 && bestPriceYet > 40000)
			SetLookFlag(vehicles[foundVehId], false);
		m_lookTimer = CTimer::GetTimeInMilliseconds() + 10000;
	}
}

bool
CPed::LookForInterestingNodes()
{
	CEntity *entity;
	CPtrNode *node;
	C2dEffect *effect;
	CBaseModelInfo *model;
	bool found;
	int32 numEffects;

	if (((m_randomSeed + CTimer::GetFrameCounter()) & 7) == 0) {
		if (CTimer::GetTimeInMilliseconds() <= m_chatTimer)
			return false;
		uint32 randVal = (uint8)CGeneral::GetRandomNumber();
		effect = NULL;
		found = false;
		entity = NULL;
		int32 minX = Max(GetSectorIndexX(GetPosition().x - 15.0f), 0);
		int32 maxX = Min(GetSectorIndexX(GetPosition().x + 15.0f), 100);
		int32 minY = Max(GetSectorIndexY(GetPosition().y - 15.0f), 0);
		int32 maxY = Min(GetSectorIndexY(GetPosition().y + 15.0f), 100);
		for (int32 curY = minY; curY <= maxY && !found; curY++) {
			for (int32 curX = minX; curX <= maxX && !found; curX++) {
				CSector *sector = CWorld::GetSector(curX, curY);
				node = sector->m_lists[ENTITYLIST_VEHICLES].first;
				while (node && !found) {
					entity = (CEntity *)node->item;
					node = node->next;
					model = CModelInfo::GetModelInfo(entity->GetModelIndex());
					numEffects = model->GetNum2dEffects();
					if (numEffects)
						for (int16 e = 0; e < numEffects; e++) {
							effect = model->Get2dEffect(e);
							if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
								float distSq = (entity->GetMatrix() * effect->pos - GetPosition()).MagnitudeSqr();
								if (distSq < sq(8.0f)) {
									found = true;
									break;
								}
							}
						}
				}
				node = sector->m_lists[ENTITYLIST_OBJECTS].first;
				while (node && !found) {
					entity = (CEntity *)node->item;
					node = node->next;
					model = CModelInfo::GetModelInfo(entity->GetModelIndex());
					numEffects = model->GetNum2dEffects();
					if (numEffects)
						for (int16 e = 0; e < numEffects; e++) {
							effect = model->Get2dEffect(e);
							if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
								float distSq = (entity->GetMatrix() * effect->pos - GetPosition()).MagnitudeSqr();
								if (distSq < sq(8.0f)) {
									found = true;
									break;
								}
							}
						}
				}
				node = sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP].first;
				while (node && !found) {
					entity = (CEntity *)node->item;
					node = node->next;
					model = CModelInfo::GetModelInfo(entity->GetModelIndex());
					numEffects = model->GetNum2dEffects();
					if (numEffects)
						for (int16 e = 0; e < numEffects; e++) {
							effect = model->Get2dEffect(e);
							if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
								float distSq = (entity->GetMatrix() * effect->pos - GetPosition()).MagnitudeSqr();
								if (distSq < sq(8.0f)) {
									found = true;
									break;
								}
							}
						}
				}
				node = sector->m_lists[ENTITYLIST_BUILDINGS].first;
				while (node && !found) {
					entity = (CEntity *)node->item;
					node = node->next;
					model = CModelInfo::GetModelInfo(entity->GetModelIndex());
					numEffects = model->GetNum2dEffects();
					if (numEffects)
						for (int16 e = 0; e < numEffects; e++) {
							effect = model->Get2dEffect(e);
							if (effect->type == EFFECT_ATTRACTOR && effect->attractor.probability >= randVal) {
								float distSq = (entity->GetMatrix() * effect->pos - GetPosition()).MagnitudeSqr();
								if (distSq < sq(8.0f)) {
									found = true;
									break;
								}
							}
						}
				}
			}
		}
		if (found) {
			CVector dir = entity->GetMatrix() * CVector(effect->attractor.dir) - entity->GetPosition();
			float angleToFace = CGeneral::GetRadianAngleBetweenPoints(dir.x, dir.y, 0.0f, 0.0f);
			if ((uint8)m_randomSeed < (uint8)CGeneral::GetRandomNumber()) {
				CVector2D effectPos = CVector2D(entity->GetMatrix() * effect->pos);
				switch (effect->attractor.type) {
				case ATTRACTORTYPE_ICECREAM:
					SetInvestigateEvent(EVENT_ICECREAM, effectPos, 0.1f, 15000, angleToFace);
					break;
				case ATTRACTORTYPE_STARE:
					SetInvestigateEvent(EVENT_SHOPSTALL, effectPos, 1.0f,
						CGeneral::GetRandomNumberInRange(8000, 10 * effect->attractor.probability + 8500), angleToFace);
					break;
				case 2: // or another value above 1
				default: break;
				}
				return true;
			}
			m_chatTimer = CTimer::GetTimeInMilliseconds() + 2000;
			SetLookFlag(angleToFace, true);
			SetLookTimer(1000);
		}
	}
	return false;
}

void
RemoveAnimsFromAnimationBlock(RslElementGroup *group, const char *name)
{
	CAnimBlock *block = CAnimManager::GetAnimationBlock(name);
	for (CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetFirstAssociation(group); assoc;
		assoc = RslAnimBlendGetNextAssociation(assoc)) {
		int32 index = assoc->hierarchy - CAnimManager::mspInst->trees;
		if (index >= block->firstIndex && index < block->firstIndex + block->numAnims)
			assoc->blendDelta = -1000.0f;
	}
}

void
PlayRandomAnimationsFromAnimBlock(CPed *ped, AssocGroupId group, uint32 firstAnim, int32 numAnims)
{
	if (!ped->IsPedInControl())
		return;
	CAnimBlock *block = CAnimManager::GetAnimationBlock(CAnimManager::GetAnimGroupName(group));
	CAnimBlendAssociation *assoc;
	for (assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)ped->m_rslObject); assoc;
		assoc = RslAnimBlendGetNextAssociation(assoc)) {
		int32 index = assoc->hierarchy - CAnimManager::mspInst->trees;
		if (index >= block->firstIndex && index < block->firstIndex + block->numAnims)
			break;
	}
	if (CTimer::GetTimeInMilliseconds() > ped->m_nWaitTimer) {
		if (assoc)
			assoc->flags &= ~ASSOC_REPEAT;
	}
	if (!assoc || assoc->blendDelta < 0.0f) {
		uint32 anim;
		do
			anim = firstAnim + CGeneral::GetRandomNumberInRange(0, numAnims);
		while (assoc && assoc->animId == anim);
		assoc = CAnimManager::BlendAnimation((RslElementGroup *)ped->m_rslObject, group, (AnimationId)anim, 3.0f);
		assoc->SetFinishCallback(CPed::FinishedWaitCB, ped);
		if (assoc->flags & ASSOC_REPEAT)
			ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(3000, 8000);
		else
			ped->m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 8000;
	}
}

void
CPed::ClearWaitState()
{
	CAnimBlendAssociation *assoc;
	switch (m_nWaitState) {
	case WAITSTATE_PLAYANIM_CHAT:
	case WAITSTATE_SIT_DOWN:
	case WAITSTATE_SIT_DOWN_RVRS:
	case WAITSTATE_SIT_UP:
	case WAITSTATE_SIT_IDLE:
	case WAITSTATE_USE_ATM:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer)
			break;
		if (m_nWaitState == WAITSTATE_USE_ATM) {
			assoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_ATM);
			if (assoc)
				assoc->blendDelta = -8.0f;
		} else if (m_nWaitState == WAITSTATE_PLAYANIM_CHAT) {
			assoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_CHAT);
			if (assoc)
				assoc->blendDelta = -8.0f;
		} else if (m_nWaitState == WAITSTATE_SIT_DOWN || m_nWaitState == WAITSTATE_SIT_DOWN_RVRS ||
			m_nWaitState == WAITSTATE_SIT_IDLE || m_nWaitState == WAITSTATE_SIT_UP) {
			if (m_nWaitState == WAITSTATE_SIT_DOWN) {
				assoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_SEAT_DOWN);
				if (assoc)
					assoc->blendDelta = -8.0f;
			} else if (m_nWaitState == WAITSTATE_SIT_IDLE) {
				assoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_SEAT_IDLE);
				if (assoc)
					assoc->blendDelta = -8.0f;
			} else if (m_nWaitState == WAITSTATE_SIT_UP) {
				assoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_SEAT_UP);
				if (assoc)
					assoc->blendDelta = -8.0f;
			}
		} else
			break;
		if (m_attractor)
			GetPedAttractorManager()->DeRegisterPed(this, m_attractor);
		break;
	case WAITSTATE_RIOT: RemoveAnimsFromAnimationBlock(GetClump(), "riot"); break;
	case WAITSTATE_STRIPPER: RemoveAnimsFromAnimationBlock(GetClump(), "strip"); break;
	case WAITSTATE_FAST_FALL:
		if (RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_HIGHIMPACT_FRONT))
			SetGetUp();
		break;
	case WAITSTATE_BOMBER:
		assoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_DETONATE);
		if (assoc)
			assoc->blendDelta = -8.0f;
		break;
	case WAITSTATE_PLAYANIM_HANDSUP_SIMPLE:
		assoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_HANDSUP);
		if (assoc)
			assoc->blendDelta = -8.0f;
		break;
	case WAITSTATE_LANCESITTING:
		assoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_SUNBATHE_IDLE);
		if (assoc)
			assoc->blendDelta = -8.0f;
		break;
	case 47:
		assoc = RslAnimBlendElementGroupGetAssociation(GetClump(), (AnimationId)240);
		if (assoc)
			assoc->blendDelta = -1.0f;
		break;
	case 36:
	case 37:
	case 39:
	case 40:
	case 41:
	case 42:
	case 43:
	case 44:
	case 46:
	case 48:
	case 49:
	case 50:
	case 51:
	case 52:
	case 53:
	case 54:
	case 55:
	case 56:
	case 57:
	case 58:
	case 59:
	case 60:
	case 61:
	case 62:
	case 63:
	case 64:
	case 65:
	case 66:
	case 67:
	case 68:
	case 69:
	case 70:
	case 71:
	case 72:
	case 73:
	case 74:
	case 75:
	case 76:
	case 77:
	case 78:
	case 79:
	case 80:
	case 81:
	case 82:
	case 83:
	case 84:
	case 85: {
		CAnimBlendAssociation *anim = RslAnimBlendElementGroupGetFirstAssociation(GetClump(), 512);
		if (anim) {
			DebugPrintf("ClearWaitState: Removing Anim %s\n", anim->hierarchy->name);
			anim->Remove();
		}
	} break;
	}
	m_nWaitState = WAITSTATE_FALSE;
}

void
CPed::SetWaitState(eWaitState state, void *time, bool unk)
{
	AnimationId waitAnim = ANIM_STD_NUM;
	CAnimBlendAssociation *animAssoc = NULL;
	if (!IsPedInControl())
		return;
	if (m_nWaitState == WAITSTATE_RIOT && state != WAITSTATE_FALSE)
		return;
	if (state != m_nWaitState)
		FinishedWaitCB(NULL, this);
	switch (state) {
	case WAITSTATE_TRAFFIC_LIGHTS:
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 500;
		SetMoveState(PEDMOVE_STILL);
		break;
	case WAITSTATE_CROSS_ROAD:
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 1000;
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE_HBHB, 4.0f);
		break;
	case WAITSTATE_CROSS_ROAD_LOOK:
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_ROADCROSS, 8.0f);
		if (time)
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int *)time;
		else
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(2000, 5000);
		break;
	case WAITSTATE_LOOK_PED:
	case WAITSTATE_LOOK_SHOP:
	case WAITSTATE_LOOK_ACCIDENT:
	case WAITSTATE_FACEOFF_GANG:
	case WAITSTATE_RIOT:
	case WAITSTATE_STRIPPER: break;
	case WAITSTATE_DOUBLEBACK:
		m_headingRate = 0.0f;
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 3500;
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE_HBHB, 4.0f);
		break;
	case WAITSTATE_HITWALL:
		m_headingRate = 2.0f;
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
		animAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_WALL, 1.0f);
		animAssoc->flags |= ASSOC_DELETEFADEDOUT | ASSOC_FADEOUTWHENDONE;
		animAssoc->SetDeleteCallback(FinishedWaitCB, this);
		if (m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER && CharCreatedBy == RANDOM_CHAR &&
			m_nPedState == PED_SEEK_CAR) {
			ClearObjective();
			RestorePreviousState();
			m_carJackTimer = CTimer::GetTimeInMilliseconds() + 30000;
		}
		break;
	case WAITSTATE_TURN180:
		m_headingRate = 0.0f;
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
		animAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_TURN180, 4.0f);
		animAssoc->SetFinishCallback(FinishedWaitCB, this);
		break;
	case WAITSTATE_SURPRISE:
		m_headingRate = 0.0f;
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 2000;
		animAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_WALL, 4.0f);
		animAssoc->SetFinishCallback(FinishedWaitCB, this);
		break;
	case WAITSTATE_STUCK:
		SetMoveState(PEDMOVE_STILL);
		SetMoveAnim();
		m_headingRate = 0.0f;
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 4.0f);
		// Random char as passenger? Cop, medic etc.?
		if (m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER && CharCreatedBy == RANDOM_CHAR &&
			m_nPedState == PED_SEEK_CAR) {
			ClearObjective();
			RestorePreviousState();
			m_carJackTimer = CTimer::GetTimeInMilliseconds() + 30000;
		}
		break;
	case WAITSTATE_LOOK_ABOUT:
		SetMoveState(PEDMOVE_STILL);
		SetMoveAnim();
		m_headingRate = 0.0f;
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE_HBHB, 4.0f);
		break;
	case WAITSTATE_PLAYANIM_COWER: waitAnim = ANIM_STD_HANDSCOWER;
	case WAITSTATE_PLAYANIM_HANDSUP:
		if (waitAnim == ANIM_STD_NUM)
			waitAnim = ANIM_STD_HANDSUP;
	case WAITSTATE_PLAYANIM_HANDSCOWER:
		if (waitAnim == ANIM_STD_NUM)
			waitAnim = ANIM_STD_HANDSCOWER;
		m_headingRate = 0.0f;
		if (time)
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int *)time;
		else
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 3000;
		animAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, waitAnim, 4.0f);
		animAssoc->SetDeleteCallback(FinishedWaitCB, this);
		break;
	case WAITSTATE_PLAYANIM_DUCK: waitAnim = ANIM_STD_DUCK_DOWN;
	case WAITSTATE_PLAYANIM_TAXI:
		if (waitAnim == ANIM_STD_NUM)
			waitAnim = ANIM_STD_HAILTAXI;
	case WAITSTATE_PLAYANIM_CHAT:
		if (waitAnim == ANIM_STD_NUM)
			waitAnim = ANIM_STD_CHAT;
		if (time)
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int *)time;
		else
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 3000;
		animAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, waitAnim, 4.0f);
		animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT | ASSOC_PARTIAL;
		animAssoc->SetDeleteCallback(FinishedWaitCB, this);
		break;
	case WAITSTATE_FINISH_FLEE:
		SetMoveState(PEDMOVE_STILL);
		SetMoveAnim();
		m_headingRate = 0.0f;
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 2500;
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 4.0f);
		break;
	case WAITSTATE_SIT_DOWN:
		animAssoc =
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_SEAT_DOWN, 4.0f);
		animAssoc->SetFinishCallback(FinishedWaitCB, this);
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 100000;
		break;
	case WAITSTATE_SIT_UP:
		animAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_SEAT_UP, 4.0f);
		animAssoc->SetFinishCallback(FinishedWaitCB, this);
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 100000;
		break;
	case WAITSTATE_SIT_IDLE:
		animAssoc =
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_SEAT_IDLE, 128.f);
		if (time)
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int *)time;
		else
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(25000.0f, 30000.0f);
		break;
	case WAITSTATE_USE_ATM:
		animAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_ATM, 4.0f);
		animAssoc->SetFinishCallback(FinishedWaitCB, this);
		if (time)
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int *)time;
		else
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 100000;
		break;
	case WAITSTATE_SUN_BATHE_IDLE:
		m_headingRate = 0.0f;
		animAssoc =
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_SUNBATHE, ANIM_SUNBATHE_IDLE, 4.0f);
		animAssoc->SetDeleteCallback(DeleteSunbatheIdleAnimCB, this);
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(50000.0f, 100000.0f);
		break;
	case WAITSTATE_LANCESITTING:
		animAssoc =
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_LANCE, ANIM_SUNBATHE_IDLE, 4.0f);
		break;
	case WAITSTATE_FAST_FALL: SetFall(-1, ANIM_STD_HIGHIMPACT_FRONT, true); break;
	case WAITSTATE_BOMBER:
		animAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_DETONATE, 4.0f);
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int *)time;
		break;
	case WAITSTATE_GROUND_ATTACK: {
		CWeaponInfo *currentWeapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
		if (!currentWeapon)
			break;
		if (GetFireAnimGround(currentWeapon, false)) {
			animAssoc = RslAnimBlendElementGroupGetAssociation(
				(RslElementGroup *)m_rslObject, GetFireAnimGround(currentWeapon, false));
			if (!animAssoc) {
				m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
				AssocGroupId group = currentWeapon->m_AnimToPlay;
				animAssoc = CAnimManager::BlendAnimation(
					(RslElementGroup *)m_rslObject, group, GetFireAnimGround(currentWeapon, false), 8.0f);
				animAssoc->SetDeleteCallback(FinishedWaitCB, this);
			}
		}
		break;
	}
	case WAITSTATE_PLAYANIM_HANDSUP_SIMPLE:
		animAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HANDSUP, 4.0f);
		animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		animAssoc->SetDeleteCallback(FinishedWaitCB, this);
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + *(int *)time;
		break;
	case 36:
		animAssoc =
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)60, (AnimationId)229, 1.0f);
		animAssoc->speed = 1.0f;
		break;
	case 37:
		animAssoc =
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)60, (AnimationId)230, 1.0f);
		animAssoc->speed = 1.0f;
		break;
	case 39:
	case 40:
	case 41:
	case 42:
	case 43:
	case 44:
		animAssoc = CAnimManager::BlendAnimation(
			(RslElementGroup *)m_rslObject, (AssocGroupId)61, (AnimationId)(state + 193), 1.0f);
		animAssoc->speed = 1.0f;
		break;
	case 46:
		animAssoc =
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)62, (AnimationId)239, 1.0f);
		animAssoc->speed = 1.0f;
		break;
	case 47:
		animAssoc =
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)63, (AnimationId)240, 1.0f);
		animAssoc->speed = 1.0f;
		break;
	case 48:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)64, (AnimationId)241);
		animAssoc->speed = 1.0f;
		break;
	case 49:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)64, (AnimationId)242);
		animAssoc->speed = 1.0f;
		break;
	case 50:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)65, (AnimationId)243);
		animAssoc->speed = 1.0f;
		break;
	case 51:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)66, (AnimationId)244);
		animAssoc->speed = 1.0f;
		break;
	case 52:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)66, (AnimationId)245);
		animAssoc->speed = 1.0f;
		break;
	case 53:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)67, (AnimationId)246);
		animAssoc->speed = 1.0f;
		break;
	case 54:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)68, (AnimationId)248);
		animAssoc->speed = 1.0f;
		break;
	case 55:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)69, (AnimationId)249);
		animAssoc->speed = 1.0f;
		break;
	case 56:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)69, (AnimationId)250);
		animAssoc->speed = 1.0f;
		break;
	case 57:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)69, (AnimationId)251);
		animAssoc->speed = 1.0f;
		break;
	case 58:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)69, (AnimationId)252);
		animAssoc->speed = 1.0f;
		break;
	case 59:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)70, (AnimationId)253);
		animAssoc->speed = 1.0f;
		break;
	case 60:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)70, (AnimationId)254);
		animAssoc->speed = 1.0f;
		break;
	case 61:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)70, (AnimationId)255);
		animAssoc->speed = 1.0f;
		break;
	case 62:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)71, (AnimationId)256);
		animAssoc->speed = 1.0f;
		break;
	case 63:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)72, (AnimationId)257);
		animAssoc->speed = 1.0f;
		break;
	case 64:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)72, (AnimationId)258);
		animAssoc->speed = 1.0f;
		break;
	case 65:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)73, (AnimationId)259);
		animAssoc->speed = 1.0f;
		break;
	case 66:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)73, (AnimationId)260);
		animAssoc->speed = 1.0f;
		break;
	case 67:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)74, (AnimationId)262);
		animAssoc->speed = 1.0f;
		break;
	case 68:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)74, (AnimationId)263);
		animAssoc->speed = 1.0f;
		break;
	case 69:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)75, (AnimationId)264);
		animAssoc->speed = 1.0f;
		break;
	case 70:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)75, (AnimationId)265);
		animAssoc->speed = 1.0f;
		break;
	case 71:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)76, (AnimationId)266);
		animAssoc->speed = 1.0f;
		break;
	case 72:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)77, (AnimationId)267);
		animAssoc->speed = 1.0f;
		break;
	case 73:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)78, (AnimationId)268);
		animAssoc->speed = 1.0f;
		break;
	case 74:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)78, (AnimationId)269);
		animAssoc->speed = 1.0f;
		break;
	case 75:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)79, (AnimationId)270);
		animAssoc->speed = 1.0f;
		break;
	case 76:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)79, (AnimationId)271);
		animAssoc->speed = 1.0f;
		break;
	case 77:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)79, (AnimationId)272);
		animAssoc->speed = 1.0f;
		break;
	case 78:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)80, (AnimationId)273);
		animAssoc->speed = 1.0f;
		break;
	case 79:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)81, (AnimationId)274);
		animAssoc->speed = 1.0f;
		break;
	case 80:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)81, (AnimationId)275);
		animAssoc->speed = 1.0f;
		break;
	case 81:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)81, (AnimationId)276);
		animAssoc->speed = 1.0f;
		break;
	case 82:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)82, (AnimationId)277);
		animAssoc->speed = 1.0f;
		break;
	case 83:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)67, (AnimationId)247);
		animAssoc->speed = 1.0f;
		break;
	case 84:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)73, (AnimationId)261);
		animAssoc->speed = 1.0f;
		break;
	case 85:
		animAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, (AssocGroupId)83, (AnimationId)278);
		animAssoc->speed = 1.0f;
		break;
	default:
		ClearWaitState();
		RestoreHeadingRate();
		return;
	}
	m_nWaitState = state;
	if (unk && animAssoc)
		animAssoc->flags |= ASSOC_REPEAT;
}

void
CPed::Wait()
{
	AnimationId mustHaveAnim = ANIM_STD_NUM;
	CAnimBlendAssociation *animAssoc;
	CPed *pedWeLook;
	if (DyingOrDead()) {
		ClearWaitState();
		RestoreHeadingRate();
		return;
	}
	switch (m_nWaitState) {
	case WAITSTATE_TRAFFIC_LIGHTS:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			if (CTrafficLights::LightForPeds() == PED_LIGHTS_WALK) {
				ClearWaitState();
				SetMoveState(PEDMOVE_WALK);
			}
		}
		break;
	case WAITSTATE_CROSS_ROAD:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			if ((~CGeneral::GetRandomNumber() & 1) && m_nWaitTimer)
				SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, NULL);
			else
				ClearWaitState();
			animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE_HBHB);
			if (animAssoc) {
				animAssoc->blendDelta = -8.0f;
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
		break;
	case WAITSTATE_CROSS_ROAD_LOOK:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			ClearWaitState();
			animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_ROADCROSS);
			if (animAssoc) {
				animAssoc->blendDelta = -8.0f;
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
		break;
	case WAITSTATE_DOUBLEBACK:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			ClearWaitState();
			SetMoveState(PEDMOVE_WALK);
		} else {
			uint32 timeLeft = m_nWaitTimer - CTimer::GetTimeInMilliseconds();
			if (timeLeft < 2500) {
				if (timeLeft > 2000) {
					m_nWaitTimer -= 500;
					CAnimManager::BlendAnimation(
						(RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
				}
			}
		}
		break;
	case WAITSTATE_HITWALL:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			ClearWaitState();
		} else {
			if (m_collidingThingTimer > CTimer::GetTimeInMilliseconds())
				m_collidingThingTimer = CTimer::GetTimeInMilliseconds() + 2500;
		}
		break;
	case WAITSTATE_TURN180:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			ClearWaitState();
			m_fRotationCur = m_fRotationCur + PI;
			if (m_nPedState == PED_INVESTIGATE)
				ClearInvestigateEvent();
		}
		if (m_collidingThingTimer > CTimer::GetTimeInMilliseconds()) {
			m_collidingThingTimer = CTimer::GetTimeInMilliseconds() + 2500;
		}
		break;
	case WAITSTATE_SURPRISE:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			if (RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_HIT_WALL)) {
				animAssoc = CAnimManager::BlendAnimation(
					(RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
				animAssoc->SetFinishCallback(FinishedWaitCB, this);
				m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 5000;
			} else {
				ClearWaitState();
			}
		}
		break;
	case WAITSTATE_LOOK_ABOUT:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			ClearWaitState();
			animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE_HBHB);
			if (animAssoc) {
				animAssoc->blendDelta = -8.0f;
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
		break;
	case WAITSTATE_STUCK:
		if (CTimer::GetTimeInMilliseconds() <= m_nWaitTimer)
			break;
		animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE_TIRED);
		if (!animAssoc)
			animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_TURN180);
		if (!animAssoc)
			animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_XPRESS_SCRATCH);
		if (!animAssoc)
			animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_ROADCROSS);
		if (animAssoc) {
			if (!animAssoc->HasFlag(ASSOC_PARTIAL)) {
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 4.0f);
			} else {
				animAssoc->blendDelta = -8.0f;
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			if (animAssoc->animId == ANIM_STD_TURN180) {
				m_fRotationCur = CGeneral::LimitRadianAngle(PI + m_fRotationCur);
				ClearWaitState();
				SetMoveState(PEDMOVE_WALK);
				m_nStoredMoveState = PEDMOVE_NONE;
				m_panicCounter = 0;
				return;
			}
		}
		AnimationId animToPlay;
		switch (CGeneral::GetRandomNumber() & 3) {
		case 0: animToPlay = ANIM_STD_ROADCROSS; break;
		case 1: animToPlay = ANIM_STD_IDLE_TIRED; break;
		case 2: animToPlay = ANIM_STD_XPRESS_SCRATCH; break;
		case 3: animToPlay = ANIM_STD_TURN180; break;
		default: break;
		}
		animAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, animToPlay, 4.0f);
		if (animToPlay == ANIM_STD_TURN180)
			animAssoc->SetFinishCallback(FinishedWaitCB, this);
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(1500, 5000);
		break;
	case WAITSTATE_PLAYANIM_HANDSUP: mustHaveAnim = ANIM_STD_HANDSUP;
	case WAITSTATE_PLAYANIM_HANDSCOWER:
		if (mustHaveAnim == ANIM_STD_NUM)
			mustHaveAnim = ANIM_STD_HANDSCOWER;
		animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, mustHaveAnim);
		if ((m_pLookTarget && m_pLookTarget->GetType() == ENTITY_TYPE_PED && !((CPed *)m_pLookTarget)->m_pPointGunAt) ||
			m_nPedState == PED_FLEE_ENTITY || m_nPedState == PED_ATTACK ||
			CTimer::GetTimeInMilliseconds() > m_nWaitTimer || !animAssoc) {
			ClearWaitState();
			m_nWaitTimer = 0;
			pedWeLook = (CPed *)m_pLookTarget;
			if (pedWeLook && pedWeLook->GetType() == ENTITY_TYPE_PED && m_nPedState != PED_FLEE_ENTITY &&
				m_nPedState != PED_ATTACK) {
				if (bCrouchWhenScared) {
					if (bIsDucking) {
						ClearDuck(false);
						SetDuck(10000, true);
					}
				} else if (m_pedStats->m_fear > 100 - pedWeLook->m_pedStats->m_temper) {
					SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, pedWeLook);
					if (m_nPedState == PED_FLEE_ENTITY || m_nPedState == PED_FLEE_POS) {
						bUsePedNodeSeek = true;
						m_pNextPathNode = NULL;
					}
					SetMoveState(PEDMOVE_RUN);
					Say(SOUND_PED_FLEE_RUN);
				} else if (!GetWeapon()->IsTypeMelee()) {
					SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, m_pLookTarget);
					SetObjectiveTimer(20000);
				} else if (m_pedStats->m_flags & STAT_GUN_PANIC) {
					SetObjective(OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE, m_pLookTarget);
					if (m_nPedState == PED_FLEE_ENTITY || m_nPedState == PED_FLEE_POS) {
						bUsePedNodeSeek = true;
						m_pNextPathNode = NULL;
					}
					if (m_nMoveState != PEDMOVE_RUN)
						SetMoveState(PEDMOVE_RUN);
					if (m_nPedType != PEDTYPE_COP) {
						ProcessObjective();
						SetMoveState(PEDMOVE_WALK);
					}
				} else {
					SetObjective(OBJECTIVE_NONE);
					SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
				}
			}
			animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, mustHaveAnim);
			if (animAssoc) {
				animAssoc->blendDelta = -4.0f;
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		} else if (m_pLookTarget) {
			TurnBody();
		}
		break;
	case WAITSTATE_PLAYANIM_COWER: mustHaveAnim = ANIM_STD_HANDSCOWER;
	case WAITSTATE_PLAYANIM_DUCK:
		if (mustHaveAnim == ANIM_STD_NUM)
			mustHaveAnim = ANIM_STD_DUCK_DOWN;
	case WAITSTATE_PLAYANIM_TAXI:
		if (mustHaveAnim == ANIM_STD_NUM)
			mustHaveAnim = ANIM_STD_HAILTAXI;
	case WAITSTATE_PLAYANIM_CHAT:
		if (mustHaveAnim == ANIM_STD_NUM)
			mustHaveAnim = ANIM_STD_CHAT;
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, mustHaveAnim);
			if (animAssoc) {
				animAssoc->blendDelta = -4.0f;
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			if (m_attractor && m_objective == OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN) {
				GetPedAttractorManager()->BroadcastDeparture(this, m_attractor);
				bBoughtIceCream = true;
			}
			ClearWaitState();
		} else if (m_nWaitState == WAITSTATE_PLAYANIM_TAXI) {
			if (m_pedInObjective) {
				if (m_objective == OBJECTIVE_GOTO_CHAR_ON_FOOT || m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT) {
					if (m_pLookTarget)
						m_pLookTarget->CleanUpOldReference(&m_pLookTarget);
					m_pLookTarget = m_pedInObjective;
					m_pLookTarget->RegisterReference((CEntity **)&m_pLookTarget);
					TurnBody();
				}
			}
		}
		break;
	case WAITSTATE_FINISH_FLEE:
		animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE_TIRED);
		if (animAssoc) {
			if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
				animAssoc->flags |= ASSOC_DELETEFADEDOUT;
				CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 4.0f);
				int timer = 2000;
				ClearWaitState();
				SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &timer);
			}
		} else {
			ClearWaitState();
		}
		break;
	case WAITSTATE_SIT_DOWN:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			ClearWaitState();
			SetWaitState(WAITSTATE_SIT_IDLE, NULL);
		}
		break;
	case WAITSTATE_SIT_IDLE:
		if (bTurnedAroundOnAttractor) {
			m_fRotationCur += PI;
			m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
			m_fRotationDest = m_fRotationCur;
			bTurnedAroundOnAttractor = false;
		}
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			ClearWaitState();
			SetWaitState(WAITSTATE_SIT_UP, NULL);
		} else {
			if (m_fleeFrom && m_fleeFrom->GetType() == ENTITY_TYPE_VEHICLE) {
				m_pNextPathNode = NULL;
				m_threatEx = m_threatEntity;
				bFleeWhenStanding = true;
				ClearWaitState();
				SetWaitState(WAITSTATE_SIT_UP, NULL);
			} else {
				switch ((int32)ScanForThreats()) {
				case PED_FLAG_EXPLOSION:
				case PED_FLAG_GUN:
				case PED_FLAG_DEADPEDS:
					m_pNextPathNode = NULL;
					m_threatEx = m_threatEntity;
					bFleeWhenStanding = true;
					ClearWaitState();
					SetWaitState(WAITSTATE_SIT_UP, NULL);
					break;
				}
			}
		}
		break;
	case WAITSTATE_SIT_UP:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			if (m_attractor)
				GetPedAttractorManager()->BroadcastDeparture(this, m_attractor);
			ClearWaitState();
			if (bFleeWhenStanding) {
				if (m_threatEx) {
					SetFlee(m_threatEx, 10000);
					bFleeWhenStanding = false;
					m_threatEx = NULL;
					Say(SOUND_PED_FLEE_SPRINT);
				}
			}
		}
		break;
	case WAITSTATE_USE_ATM:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer) {
			if (m_attractor)
				GetPedAttractorManager()->BroadcastDeparture(this, m_attractor);
			ClearWaitState();
		}
		break;
	case WAITSTATE_SUN_BATHE_IDLE:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer && bCanGiveUpSunbathing) {
			m_pNextPathNode = NULL;
			bGotUpOfMyOwnAccord = true;
			SetGetUp();
			ClearWaitState();
		} else if (CWeather::Rain > 0.1f) {
			m_pNextPathNode = NULL;
			bGotUpOfMyOwnAccord = true;
			SetGetUp();
			ClearWaitState();
		} else if (CClock::GetHours() > 18 && CGeneral::GetRandomNumberInRange(0.0f, 1.0f) < 0.005f) {
			m_pNextPathNode = NULL;
			bGotUpOfMyOwnAccord = true;
			SetGetUp();
			ClearWaitState();
		} else {
			switch ((int32)ScanForThreats()) {
			case PED_FLAG_EXPLOSION:
			case PED_FLAG_GUN:
			case PED_FLAG_DEADPEDS:
				// get up in case of danger
				m_pNextPathNode = NULL;
				m_threatEx = m_threatEntity;
				bFleeWhenStanding = true;
				SetGetUp();
				ClearWaitState();
			}
			CPlayerPed *player = FindPlayerPed();
			if (player && player->m_pMyVehicle && player->bInVehicle) {
				CVehicle *vehicle = player->m_pMyVehicle;
				// get up if the player comes towards us with a car
				CVector vehSpeedPerSec = vehicle->m_vecMoveSpeed * 50.0f;
				float timeUntilVehReachPed =
					DotProduct(GetPosition() - vehicle->GetPosition(), vehSpeedPerSec) / vehSpeedPerSec.MagnitudeSqr();
				if (timeUntilVehReachPed > 0.0f && timeUntilVehReachPed < 8.0f) {
					if ((GetPosition() - (vehicle->GetPosition() + timeUntilVehReachPed * vehSpeedPerSec)).Magnitude() <
						5.0f) {
						m_pNextPathNode = NULL;
						m_threatEx = player;
						bFleeWhenStanding = true;
						SetGetUp();
						ClearWaitState();
					}
				}
			}
		}
		break;
	case WAITSTATE_STRIPPER:
		PlayRandomAnimationsFromAnimBlock(this, ASSOCGRP_STRIP, ANIM_STRIP_A, ANIM_STRIP_G - ANIM_STRIP_A + 1);
		break;
	case WAITSTATE_RIOT:
		if (m_nPedState == PED_FLEE_ENTITY || m_nPedState == PED_ATTACK) {
			ClearWaitState();
			break;
		}
		PlayRandomAnimationsFromAnimBlock(
			this, ASSOCGRP_RIOT, ANIM_RIOT_ANGRY, ANIM_RIOT_FUCKYOU - ANIM_RIOT_ANGRY + 1);
		if (IsPedInControl() && CGeneral::GetRandomNumberInRange(0.0f, 1.0f) < 0.25f)
			if (CPopulation::CanJeerAtStripper(m_modelIndex)) {
				for (int i = 0; i < m_numNearPeds; ++i) {
					CPed *nearPed = m_nearPeds[i];
					if (nearPed) {
						if ((GetPosition() - nearPed->GetPosition()).MagnitudeSqr() < SQR(10.0f)) {
							for (int anim = ANIM_STRIP_A; anim <= ANIM_STRIP_G; anim++) {
								if (RslAnimBlendElementGroupGetAssociation(
										(RslElementGroup *)nearPed->m_rslObject, anim))
									Say(SOUND_PED_JEER);
							}
						}
					}
				}
			}
		break;
	case WAITSTATE_BOMBER:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer)
			ClearWaitState();
		break;
	case WAITSTATE_PLAYANIM_HANDSUP_SIMPLE:
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer)
			ClearWaitState();
		break;
	default: break;
	}
	if (!m_nWaitState)
		RestoreHeadingRate();
}

void
CPed::DeleteSunbatheIdleAnimCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (CTimer::GetTimeInMilliseconds() <= ped->m_nWaitTimer)
		if (!ped->bGotUpOfMyOwnAccord)
			if (!ped->bFleeWhenStanding)
				if (!ped->m_threatEx) {
					ped->m_pNextPathNode = NULL;
					ped->bFleeWhenStanding = true;
					ped->m_threatEx = FindPlayerPed();
					ped->SetGetUp();
					ped->ClearWaitState();
				}
	ped->m_nWaitTimer = 0;
	ped->RestoreHeadingRate();
	ped->Wait();
}

void
CPed::FinishedWaitCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	ped->m_nWaitTimer = 0;
	ped->RestoreHeadingRate();
	ped->Wait();
}

void
CPed::RestoreHeadingRate()
{
	m_headingRate = m_pedStats->m_headingChangeRate;
}

void
CPed::RestoreHeadingRateCB(CAnimBlendAssociation *assoc, void *arg)
{
	((CPed *)arg)->m_headingRate = ((CPed *)arg)->m_pedStats->m_headingChangeRate;
}

void
CPed::FlagToDestroyWhenNextProcessed()
{
	bRemoveFromWorld = true;
	if (!bInVehicle || !m_pMyVehicle)
		return;
	if (m_pMyVehicle->pDriver == this) {
		m_pMyVehicle->pDriver = NULL;
		if (IsPlayer() && m_pMyVehicle->GetStatus() != STATUS_WRECKED)
			m_pMyVehicle->SetStatus(STATUS_ABANDONED);
	} else {
		m_pMyVehicle->RemovePassenger(this);
	}
	bInVehicle = false;
	m_pMyVehicle = NULL;
	if (CharCreatedBy == MISSION_CHAR)
		SetPedState(PED_DEAD);
	else
		SetPedState(PED_NONE);
	m_pVehicleAnim = NULL;
}

void
CPed::SetSolicit(uint32 time)
{
	if (m_nPedState == PED_SOLICIT || !IsPedInControl() || !m_carInObjective)
		return;
	if (CharCreatedBy != MISSION_CHAR && m_carInObjective->m_nNumGettingIn == 0 &&
		CTimer::GetTimeInMilliseconds() < m_objectiveTimer) {
		if (m_vehDoor == CAR_DOOR_LF) {
			m_fRotationDest = m_carInObjective->GetForward().Heading() - HALFPI;
		} else {
			m_fRotationDest = m_carInObjective->GetForward().Heading() + HALFPI;
		}
		if (Abs(m_fRotationDest - m_fRotationCur) < HALFPI) {
			m_chatTimer = CTimer::GetTimeInMilliseconds() + time;
			if (!m_carInObjective->bIsVan && !m_carInObjective->bIsBus)
				m_pVehicleAnim = CAnimManager::BlendAnimation(
					(RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_CAR_HOOKERTALK, 4.0f);
			SetPedState(PED_SOLICIT);
		}
	}
}

void
CPed::Solicit()
{
	if (m_chatTimer < CTimer::GetTimeInMilliseconds() || !m_carInObjective) {
		if (!m_carInObjective) {
			RestorePreviousState();
			RestorePreviousObjective();
			SetObjectiveTimer(10000);
		} else if (CWorld::Players[CWorld::PlayerInFocus].m_nMoney > 100) {
			m_pVehicleAnim = NULL;
			SetLeader(m_carInObjective->pDriver);
			Say(SOUND_PED_SOLICIT);
		} else
			m_carInObjective = NULL;
	} else {
		CVector diff, doorPos;
		doorPos = GetPositionToOpenCarDoor(m_carInObjective, m_vehDoor, 0.0f, this);
		Say(SOUND_PED_SOLICIT);
		if (FindPlayerVehicle() == m_carInObjective)
			FindPlayerPed()->Say(SOUND_PED_SOLICIT);
		SetMoveState(PEDMOVE_STILL);
		m_fRotationDest =
			DEGTORAD(CGeneral::GetAngleBetweenPoints(doorPos.x, doorPos.y, GetPosition().x, GetPosition().y));
		diff = GetPosition() - doorPos;
		if (m_fRotationDest > TWOPI)
			m_fRotationDest -= TWOPI;
		else if (m_fRotationDest < 0.0f)
			m_fRotationDest += TWOPI;
		if (diff.MagnitudeSqr() > 1.0f) {
			CAnimBlendAssociation *assoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_CAR_HOOKERTALK);
			if (assoc) {
				assoc->blendDelta = -1000.0f;
				assoc->flags |= ASSOC_DELETEFADEDOUT;
			}
			RestorePreviousState();
			RestorePreviousObjective();
			SetObjectiveTimer(10000);
		}
	}
}

void
CPed::SetBuyIceCream()
{
	if (m_nPedState == PED_BUY_ICECREAM || !IsPedInControl())
		return;
	if (!m_carInObjective)
		return;
	SetPedState(PED_BUY_ICECREAM);
}

void
CPed::BuyIceCream()
{
	CVector unused; //! GUESS: unused, inferred from the size of the frame
	if (m_carInObjective) {
		if (m_carInObjective->pDriver && CTimer::GetTimeInMilliseconds() > m_chatTimer) {
			SetChat(m_carInObjective->pDriver, 8000);
			m_carInObjective->pDriver->SetChat(this, 8000);
			return;
		}
		SetObjective(OBJECTIVE_NONE);
		SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
	} else {
		SetObjective(OBJECTIVE_NONE);
		SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
	}
}

bool
CPed::PossiblyFindBetterPosToSeekCar(CVector *pos, CVehicle *veh)
{
	bool foundIt = false;
	CVector helperPos = GetPosition();
	helperPos.z = pos->z - 0.3f;
	CVector centre;
	CVector foundPos(pos->x, pos->y, pos->z - 0.3f);
	centre = (foundPos + helperPos) / 2.0f;
	if (CWorld::TestSphereAgainstWorld(
			centre, 0.1f, veh->IsBike() ? veh : NULL, true, true, false, false, false, false, false, true)) {
		float neededTurn[4];
		bool canHead[4];
		CVector corners[4]; // rear left, rear right, front left, front right
		CColModel *vehCol = veh->GetColModel();
		CVector *colMin = &vehCol->boundingBox.min;
		CVector *colMax = &vehCol->boundingBox.max;
		corners[0].x = colMin->x - 0.5f;
		corners[0].y = colMin->y - 0.5f;
		corners[0].z = 0.0f;
		corners[1].x = colMax->x + 0.5f;
		corners[1].y = colMin->y - 0.5f;
		corners[1].z = 0.0f;
		corners[2].x = colMin->x - 0.5f;
		corners[2].y = colMax->y + 0.5f;
		corners[2].z = 0.0f;
		corners[3].x = colMax->x + 0.5f;
		corners[3].y = colMax->y + 0.5f;
		corners[3].z = 0.0f;
		corners[0] = veh->GetMatrix() * corners[0];
		corners[1] = veh->GetMatrix() * corners[1];
		corners[2] = veh->GetMatrix() * corners[2];
		corners[3] = veh->GetMatrix() * corners[3];
		helperPos -= veh->GetPosition();
		helperPos = veh->GetMatrix() * helperPos;
		neededTurn[0] = CGeneral::LimitRadianAngle(
			Atan2(corners[0].x - helperPos.x, corners[0].y - helperPos.y) - veh->GetHeading());
		neededTurn[1] = CGeneral::LimitRadianAngle(
			Atan2(corners[1].x - helperPos.x, corners[1].y - helperPos.y) - veh->GetHeading());
		neededTurn[2] = CGeneral::LimitRadianAngle(
			Atan2(corners[2].x - helperPos.x, corners[2].y - helperPos.y) - veh->GetHeading());
		neededTurn[3] = CGeneral::LimitRadianAngle(
			Atan2(corners[3].x - helperPos.x, corners[3].y - helperPos.y) - veh->GetHeading());
		canHead[0] = neededTurn[0] <= -PI || neededTurn[0] >= -HALFPI;
		canHead[1] = neededTurn[1] <= HALFPI || neededTurn[1] >= PI;
		canHead[2] = neededTurn[2] >= 0.0f || neededTurn[2] <= -HALFPI;
		canHead[3] = neededTurn[3] <= 0.0f || neededTurn[3] >= HALFPI;
		if (m_vehDoor == CAR_DOOR_LF || m_vehDoor == CAR_DOOR_LR) {
			if (m_vehDoor == CAR_DOOR_LF) {
				if (canHead[2]) {
					foundPos = corners[2];
					foundIt = true;
				} else if (canHead[0]) {
					foundPos = corners[0];
					foundIt = true;
				} else if (canHead[3]) {
					foundPos = corners[3];
					foundIt = true;
				} else if (canHead[1]) {
					foundPos = corners[1];
					foundIt = true;
				}
			} else {
				if (canHead[0]) {
					foundPos = corners[0];
					foundIt = true;
				} else if (canHead[2]) {
					foundPos = corners[2];
					foundIt = true;
				} else if (canHead[1]) {
					foundPos = corners[1];
					foundIt = true;
				} else if (canHead[3]) {
					foundPos = corners[3];
					foundIt = true;
				}
			}
		} else if (m_vehDoor == CAR_DOOR_RF || m_vehDoor == CAR_DOOR_RR) {
			if (m_vehDoor == CAR_DOOR_RF) {
				if (canHead[3]) {
					foundPos = corners[3];
					foundIt = true;
				} else if (canHead[1]) {
					foundPos = corners[1];
					foundIt = true;
				} else if (canHead[2]) {
					foundPos = corners[2];
					foundIt = true;
				} else if (canHead[0]) {
					foundPos = corners[0];
					foundIt = true;
				}
			} else {
				if (canHead[1]) {
					foundPos = corners[1];
					foundIt = true;
				} else if (canHead[3]) {
					foundPos = corners[3];
					foundIt = true;
				} else if (canHead[0]) {
					foundPos = corners[0];
					foundIt = true;
				} else if (canHead[2]) {
					foundPos = corners[2];
					foundIt = true;
				}
			}
		}
	}
	if (foundIt) {
		helperPos = GetPosition() - foundPos;
		helperPos.z = 0.0f;
		if (helperPos.MagnitudeSqr() > sq(0.5f)) {
			pos->x = foundPos.x;
			pos->y = foundPos.y;
			return true;
		}
	}
	return false;
}

void
CPed::SetLeader(CPed *leader)
{
	m_leader = leader;
	if (leader) {
		leader->bIsLeader = true;
		m_leader->RegisterReference((CEntity **)&m_leader);
	}
}

bool
CPed::CanPedJumpThis(CEntity *unused, CVector *damageNormal)
{
	CVector pos = GetPosition();
	CVector forwardOffset = GetForward();
	if (m_nSurfaceTouched == SURFACE_WATER)
		return true;
	if (damageNormal && damageNormal->z > 0.17f) {
		if (damageNormal->z > 0.9f)
			return false;
		CColModel *ourCol = CModelInfo::GetColModel(GetModelIndex());
		pos.z += ourCol->spheres->center.z - ourCol->spheres->radius * damageNormal->z;
		pos.z += 0.05f;
		float collPower = damageNormal->Magnitude2D();
		if (damageNormal->z > 0.5f) {
			float invPower = 1.0f / collPower;
			forwardOffset.x = -damageNormal->x * invPower;
			forwardOffset.y = -damageNormal->y * invPower;
			forwardOffset.z = 0.0f;
			forwardOffset += collPower * forwardOffset * ourCol->spheres->radius;
			forwardOffset *= Min(4.0f, 2.0f / collPower);
		} else
			forwardOffset += collPower * forwardOffset * ourCol->spheres->radius;
	} else
		pos.z -= 0.15f;
	CVector forwardPos = pos + forwardOffset;
	return CWorld::GetIsLineOfSightClear(pos, forwardPos, true, false, false, true, false, false, false) != 0;
}

void
CPed::SetJump()
{
	if (!bInVehicle && m_nPedState != PED_JUMP &&
		!RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_JUMP_LAUNCH)) {
		if (m_nSurfaceTouched == SURFACE_STEEP_CLIFF && DotProduct(GetForward(), m_vecDamageNormal) < 0.0f)
			return;
		SetStoredState();
		SetPedState(PED_JUMP);
		CAnimBlendAssociation *jumpAssoc =
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_JUMP_LAUNCH, 8.0f);
		jumpAssoc->SetFinishCallback(FinishLaunchCB, this);
		unk_1A8 = 0.0f;
		m_fRotationDest = m_fRotationCur;
	}
}

void
CPed::FinishLaunchCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (ped->m_nPedState != PED_JUMP)
		return;
	CVector forward(ped->GetPosition() + ped->GetForward() * 0.09f);
	forward.z += CModelInfo::GetColModel(ped->GetModelIndex())->spheres[2].center.z + 0.35f;
	CEntity *obstacle = CWorld::TestSphereAgainstWorld(forward, 0.25f, NULL, true, true, false, true, false, false);
	if (!obstacle) {
		// Forward of forward
		forward = forward + ped->GetForward() * 0.15f;
		forward.z += 0.15f;
		obstacle = CWorld::TestSphereAgainstWorld(forward, 0.25f, NULL, true, true, false, true, false, false);
	}
	if (obstacle) {
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
		animAssoc =
			CAnimManager::BlendAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_WALL, 8.0f);
		animAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
		animAssoc->SetFinishCallback(FinishHitHeadCB, ped);
		ped->bIsLanding = true;
		return;
	}
	float velocityFromAnim = 0.1f;
	CAnimBlendAssociation *sprintAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)ped->m_rslObject, ANIM_STD_RUNFAST);
	if (sprintAssoc) {
		velocityFromAnim = (0.22f - 0.17f) * sprintAssoc->blendAmount + 0.17f;
	} else {
		CAnimBlendAssociation *runAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)ped->m_rslObject, ANIM_STD_RUN);
		if (runAssoc) {
			velocityFromAnim = (0.17f - 0.1f) * runAssoc->blendAmount + velocityFromAnim;
		}
	}
	if (ped->IsPlayer() || ped->m_pedInObjective && ped->m_pedInObjective->IsPlayer())
		ped->ApplyMoveForce(CVector(0.0f, 0.0f, 8.5f));
	else
		ped->ApplyMoveForce(CVector(0.0f, 0.0f, 4.5f));
	if (sq(velocityFromAnim) > ped->m_vecMoveSpeed.MagnitudeSqr2D() || ped->m_pCurrentPhysSurface) {
		if (ped->m_pCurrentPhysSurface) {
			ped->m_vecMoveSpeed.x =
				-velocityFromAnim * Sin(ped->m_fRotationCur) + ped->m_pCurrentPhysSurface->m_vecMoveSpeed.x;
			ped->m_vecMoveSpeed.y =
				velocityFromAnim * Cos(ped->m_fRotationCur) + ped->m_pCurrentPhysSurface->m_vecMoveSpeed.y;
		} else if (TheCamera.Cams[0].Using3rdPersonMouseCam()) {
			float fpsAngle = ped->WorkOutHeadingForMovingFirstPerson(ped->m_fRotationCur);
			ped->m_vecMoveSpeed.x = -velocityFromAnim * Sin(fpsAngle);
			ped->m_vecMoveSpeed.y = velocityFromAnim * Cos(fpsAngle);
		} else {
			ped->m_vecMoveSpeed.x = -velocityFromAnim * Sin(ped->m_fRotationCur);
			ped->m_vecMoveSpeed.y = velocityFromAnim * Cos(ped->m_fRotationCur);
		}
	}
	ped->bIsStanding = false;
	ped->bIsInTheAir = true;
	animAssoc->blendDelta = -1000.0f;
	CAnimManager::AddAnimation((RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_JUMP_GLIDE);
	if (ped->bDoBloodyFootprints) {
		CVector bloodPos(0.0f, 0.0f, 0.0f);
		RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(ped->GetClump());
		int32 idx = RslTAnimIDGetIndex(tree, ped->m_pFrames[PED_FOOTL]->nodeID);
		RslV3TransformPoints(&bloodPos, &bloodPos, 1, &RslTAnimTreeGetMatrixArray(tree)[idx]);
		CVector forward(ped->GetForward());
		CVector right(ped->GetRight());
		bloodPos.z -= 0.1f;
		bloodPos += 0.2f * forward;
		CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &bloodPos, 0.26f * forward.x, 0.26f * forward.y,
			0.14f * right.x, 0.14f * right.y, 255, 255, 0, 0, 4.0f, 3000, 1.0f);
		bloodPos = CVector(0.0f, 0.0f, 0.0f);
		tree = GetAnimTreeFromSkinElementGroup(ped->GetClump());
		idx = RslTAnimIDGetIndex(tree, ped->m_pFrames[PED_FOOTR]->nodeID);
		RslV3TransformPoints(&bloodPos, &bloodPos, 1, &RslTAnimTreeGetMatrixArray(tree)[idx]);
		bloodPos.z -= 0.1f;
		bloodPos += 0.2f * forward;
		CShadows::AddPermanentShadow(SHADOWTYPE_DARK, gpBloodPoolTex, &bloodPos, 0.26f * forward.x, 0.26f * forward.y,
			0.14f * right.x, 0.14f * right.y, 255, 255, 0, 0, 4.0f, 3000, 1.0f);
		if (ped->m_bloodyFootprintCountOrDeathTime > 40) {
			ped->m_bloodyFootprintCountOrDeathTime -= 40;
		} else {
			ped->m_bloodyFootprintCountOrDeathTime = 0;
			ped->bDoBloodyFootprints = false;
		}
	}
}

void
CPed::FinishJumpCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	ped->bResetWalkAnims = true;
	ped->bIsLanding = false;
	animAssoc->blendDelta = -1000.0f;
}

void
CPed::FinishHitHeadCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (animAssoc) {
		animAssoc->blendDelta = -4.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	if (ped->m_nPedState == PED_JUMP)
		ped->RestorePreviousState();
	ped->bIsLanding = false;
}

bool
CPed::CanPedDriveOff()
{
	if (m_nPedState != PED_DRIVING || m_lookTimer > CTimer::GetTimeInMilliseconds())
		return false;
	for (int16 i = 0; i < m_numNearPeds; i++) {
		CPed *nearPed = m_nearPeds[i];
		if (nearPed->m_nPedType == m_nPedType && nearPed->m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER &&
			nearPed->m_carInObjective == m_carInObjective) {
			m_lookTimer = CTimer::GetTimeInMilliseconds() + 1000;
			return false;
		}
	}
	return true;
}

void
CPed::SetRadioStation()
{
	CPedModelInfo *modelInfo = (CPedModelInfo *)CModelInfo::GetModelInfo(GetModelIndex());
	if (IsPlayer() || !m_pMyVehicle || m_pMyVehicle->pDriver != this)
		return;
	if (GetModelIndex() == MI_PGA || GetModelIndex() == MI_PGB)
		m_pMyVehicle->m_nRadioStation = DMAudio.GetFavouriteRadioStation();
	else if (m_pMyVehicle->m_nRadioStation != modelInfo->radio1) {
		int8 station;
		if (CGeneral::GetRandomNumberInRange(0, 2) == 0)
			station = modelInfo->radio1;
		else
			station = modelInfo->radio2;
		m_pMyVehicle->m_nRadioStation = station;
	}
}

void
CPed::WarpPedIntoCar(CVehicle *car)
{
	if (m_nPedState == PED_FACE_PHONE)
		QuitEnteringCar();
	bInVehicle = true;
	m_pMyVehicle = car;
	m_pMyVehicle->RegisterReference((CEntity **)&m_pMyVehicle);
	m_carInObjective = car;
	m_carInObjective->RegisterReference((CEntity **)&m_carInObjective);
	SetPedState(PED_DRIVING);
	bUsesCollision = false;
	bIsInTheAir = false;
	bVehExitWillBeInstant = true;
	if (m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
		car->SetDriver(this);
		car->pDriver->RegisterReference((CEntity **)&car->pDriver);
	} else if (m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER) {
		if (car->m_vehType == VEHICLE_TYPE_BIKE && !car->pPassengers[0]) {
			car->pPassengers[0] = this;
			car->pPassengers[0]->RegisterReference((CEntity **)&car->pPassengers[0]);
		}
		if (!car->pPassengers[0]) {
			car->pPassengers[0] = this;
			car->pPassengers[0]->RegisterReference((CEntity **)&car->pPassengers[0]);
		} else if (!car->pPassengers[1]) {
			car->pPassengers[1] = this;
			car->pPassengers[1]->RegisterReference((CEntity **)&car->pPassengers[1]);
		} else if (!car->pPassengers[2]) {
			car->pPassengers[2] = this;
			car->pPassengers[2]->RegisterReference((CEntity **)&car->pPassengers[2]);
		} else if (!car->pPassengers[3]) {
			car->pPassengers[3] = this;
			car->pPassengers[3]->RegisterReference((CEntity **)&car->pPassengers[3]);
		}
	} else
		return;
	if (IsPlayer()) {
		car->SetStatus(STATUS_PLAYER);
		AudioManager.PlayerJustGotInCar();
		CCarCtrl::RegisterVehicleOfInterest(car);
	} else
		car->SetStatus(STATUS_PHYSICS);
	CWorld::Remove(this);
	CVector pos = car->GetPosition();
	SetPosition(pos);
	CWorld::Add(this);
	if (car->bIsAmbulanceOnDuty) {
		car->bIsAmbulanceOnDuty = false;
		--CCarCtrl::NumAmbulancesOnDuty;
	}
	if (car->bIsFireTruckOnDuty) {
		car->bIsFireTruckOnDuty = false;
		--CCarCtrl::NumFiretrucksOnDuty;
	}
	if (!car->bEngineOn) {
		car->bEngineOn = true;
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_ENGINE_START, 1.0f);
	}
	RslAnimBlendElementGroupSetBlendDeltas((RslElementGroup *)m_rslObject, ASSOC_PARTIAL, -1000.0f);
	AddInCarAnims(car, car->pDriver == this);
	RemoveWeaponWhenEnteringVehicle();
	if (car->bIsBus)
		bRenderPedInCar = false;
}

void
CPed::WarpPedIntoCarAsPassenger(CVehicle *car, int32 seat)
{
	if (m_nPedState == PED_FACE_PHONE)
		QuitEnteringCar();
	m_pMyVehicle = car;
	bInVehicle = true;
	m_pMyVehicle->RegisterReference((CEntity **)&m_pMyVehicle);
	m_carInObjective = car;
	m_carInObjective->RegisterReference((CEntity **)&m_carInObjective);
	SetPedState(PED_PASSENGER);
	bUsesCollision = false;
	bIsInTheAir = false;
	bVehExitWillBeInstant = true;
	if (car->m_vehType == VEHICLE_TYPE_BIKE) {
		if (!car->pPassengers[0]) {
			car->pPassengers[0] = this;
			car->pPassengers[0]->RegisterReference((CEntity **)&car->pPassengers[0]);
		}
	} else if (seat >= 0) {
		if (!car->pPassengers[seat]) {
			car->pPassengers[seat] = this;
			car->pPassengers[seat]->RegisterReference((CEntity **)&car->pPassengers[seat]);
		}
	} else if (!car->pPassengers[0]) {
		car->pPassengers[0] = this;
		car->pPassengers[0]->RegisterReference((CEntity **)&car->pPassengers[0]);
	} else if (!car->pPassengers[1]) {
		car->pPassengers[1] = this;
		car->pPassengers[1]->RegisterReference((CEntity **)&car->pPassengers[1]);
	} else if (!car->pPassengers[2]) {
		car->pPassengers[2] = this;
		car->pPassengers[2]->RegisterReference((CEntity **)&car->pPassengers[2]);
	} else if (!car->pPassengers[3]) {
		car->pPassengers[3] = this;
		car->pPassengers[3]->RegisterReference((CEntity **)&car->pPassengers[3]);
	}
	if (IsPlayer()) {
		car->SetStatus(STATUS_PLAYER);
		AudioManager.PlayerJustGotInCar();
		CCarCtrl::RegisterVehicleOfInterest(car);
	} else
		car->SetStatus(STATUS_PHYSICS);
	CWorld::Remove(this);
	CVector pos = car->GetPosition();
	SetPosition(pos);
	CWorld::Add(this);
	if (car->bIsAmbulanceOnDuty) {
		car->bIsAmbulanceOnDuty = false;
		--CCarCtrl::NumAmbulancesOnDuty;
	}
	if (car->bIsFireTruckOnDuty) {
		car->bIsFireTruckOnDuty = false;
		--CCarCtrl::NumFiretrucksOnDuty;
	}
	if (!car->bEngineOn) {
		car->bEngineOn = true;
		DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_CAR_ENGINE_START, 1.0f);
	}
	RslAnimBlendElementGroupSetBlendDeltas((RslElementGroup *)m_rslObject, ASSOC_PARTIAL, -1000.0f);
	AddInCarAnims(car, car->pDriver == this);
	RemoveWeaponWhenEnteringVehicle();
	if (car->bIsBus)
		bRenderPedInCar = false;
	bChangedSeat = true;
}

bool
CPed::HasAttractor() const
{
	return m_attractor != nil;
}

void
CPed::SetNewAttraction(CPedAttractor *pAttractor, const CVector &pos, float heading, float time, int32 qid)
{
	if (!m_attractor)
		m_attractor = pAttractor;
	if (pAttractor != m_attractor)
		return;
	switch ((uint8)pAttractor->GetEffect()->pedattr.type) {
	case ATTRACTOR_SEAT:
		SetObjective(OBJECTIVE_GOTO_SEAT_ON_FOOT, heading, pos);
		SetObjectiveTimer(time);
		m_positionInQueue = qid;
		break;
	case ATTRACTOR_ATM:
		SetObjective(OBJECTIVE_GOTO_ATM_ON_FOOT, heading, pos);
		SetObjectiveTimer(time);
		m_positionInQueue = qid;
		break;
	case ATTRACTOR_STOP:
		SetObjective(OBJECTIVE_GOTO_BUS_STOP_ON_FOOT, heading, pos);
		SetObjectiveTimer(time);
		m_positionInQueue = qid;
		break;
	case ATTRACTOR_PIZZA:
		SetObjective(OBJECTIVE_GOTO_PIZZA_ON_FOOT, heading, pos);
		SetObjectiveTimer(time);
		m_positionInQueue = qid;
		break;
	case ATTRACTOR_SHELTER:
		SetObjective(OBJECTIVE_GOTO_SHELTER_ON_FOOT, heading, pos);
		SetObjectiveTimer(time);
		m_positionInQueue = qid;
		break;
	case ATTRACTOR_ICECREAM:
		SetObjective(OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT, heading, pos);
		SetObjectiveTimer(time);
		m_positionInQueue = qid;
		break;
	}
}
struct tBikeSeatOffset {
	int32 model;
	float y, z;
};
extern const tBikeSeatOffset aBikeSeatOffsets[6] = { // 0x3B5368, name ours
	{ 205, 0.16f, 0.025f }, { 210, 0.11f, 0.099f }, { 209, 0.11f, 0.099f }, { 206, 0.11f, 0.095f },
	{ 203, 0.11f, 0.095f }, { 204, 0.11f, 0.095f }
};

CEntity *
CPed::AttachPedToEntity(CEntity *ent, CVector offset, uint16 type, float rot, eWeaponType weapon)
{
	if (!ent)
		return NULL;
	if (bInVehicle)
		return NULL;
	m_attachedTo = ent;
	m_attachedTo->RegisterReference(&m_attachedTo);
	m_vecAttachOffset = offset;
	m_attachType = type;
	m_attachRotStep = rot;
	if (IsPlayer())
		bUsesCollision = false;
	else if (ent->IsVehicle())
		m_pCollidingEntity = ent;
	if (IsPlayer()) {
		m_objective = OBJECTIVE_NONE;
		m_prevObjective = OBJECTIVE_NONE;
	}
	SetStoredState();
	SetPedState(PED_IDLE);
	CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 1000.0f);
	if (m_storedWeapon == WEAPONTYPE_UNIDENTIFIED) {
		m_storedWeapon = GetWeapon()->m_eWeaponType;
		m_attachWepAmmo = GetWeapon()->m_nAmmoTotal;
	}
	unk_78C = GetWeaponInSlot(GetWeaponSlot(weapon)).m_eWeaponType;
	uint32 ammo = GetWeaponInSlot(GetWeaponSlot(weapon)).m_nAmmoTotal;
	unk_790 = ammo;
	int32 slot = GetWeaponSlot(weapon);
	m_weapons[slot].Initialise(weapon, 30000);
	if (m_weapons[slot].m_eWeaponType != weapon && weapon != WEAPONTYPE_UNARMED)
		AddWeaponModel(CWeaponInfo::GetWeaponInfo(weapon)->m_nModelId);
	if (m_weapons[slot].m_eWeaponState != WEAPONSTATE_OUT_OF_AMMO)
		m_weapons[slot].m_eWeaponState = WEAPONSTATE_READY;
	if (IsPlayer()) {
		((CPlayerPed *)this)->m_nSelectedWepSlot = weapon;
		((CPlayerPed *)this)->MakeChangesForNewWeapon(weapon);
		TheCamera.SetNewPlayerWeaponMode(CCam::MODE_HELICANNON_1STPERSON, 0, 0);
		SetPedState(PED_SNIPER_MODE);
	}
	SetCurrentWeapon(weapon);
	PositionAttachedPed();
	SetPointGunAt(NULL);
	return ent;
}

void
CPed::DettachPedFromEntity()
{
	CEntity *pVehicleAttachedTo = m_attachedTo;
	m_attachedTo = NULL;
	if (m_nPedState == PED_DIE) {
		m_pCollidingEntity = pVehicleAttachedTo;
		ApplyMoveForce(pVehicleAttachedTo->GetForward() * -4.0f + CVector(0.0f, 0.0f, 1.0f) * 4.0f);
		bIsStanding = false;
	} else if (m_nPedState != PED_DEAD) {
		if (GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED)
			RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
		GetWeaponInSlot(GetWeaponSlot(GetWeapon()->m_eWeaponType)).Shutdown();
		if (IsPlayer()) {
			RestorePreviousState();
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 1000.0f);
			bUsesCollision = true;
		} else
			m_pCollidingEntity = NULL;
		if (m_storedWeapon != WEAPONTYPE_UNIDENTIFIED) {
			if (unk_78C != WEAPONTYPE_UNIDENTIFIED) {
				GetWeapon()->m_eWeaponType = unk_78C;
				GetWeapon()->m_nAmmoTotal = unk_790;
				unk_78C = WEAPONTYPE_UNIDENTIFIED;
				unk_790 = 0;
			} else {
				GetWeapon()->m_nAmmoInClip = 0;
				GetWeapon()->m_nAmmoTotal = 0;
			}
			SetCurrentWeapon(m_storedWeapon);
			GetWeapon()->m_nAmmoTotal = m_attachWepAmmo;
			m_storedWeapon = WEAPONTYPE_UNIDENTIFIED;
		}
		if (!IsPlayer())
			SetJump();
	}
}

void
CPed::PositionAttachedPed()
{
	if (!m_attachedTo)
		return;
	CMatrix targetMat, rotMatrix;
	targetMat = m_attachedTo->GetMatrix();
	CVector pos = Multiply3x3(m_attachedTo->GetMatrix(), m_vecAttachOffset) + m_attachedTo->GetPosition();
	targetMat.px = pos.x;
	targetMat.py = pos.y;
	targetMat.pz = pos.z;
	float objAngle = m_attachedTo->GetForward().Heading();
	if (!IsPlayer()) {
		float targetAngle = objAngle;
		switch (m_attachType) {
		case 0: break;
		case 1: targetAngle += HALFPI; break;
		case 2: targetAngle += PI; break;
		case 3: targetAngle -= HALFPI; break;
		default: break;
		}
		targetAngle = CGeneral::LimitRadianAngle(targetAngle);
		m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
		float neededTurn = m_fRotationCur - targetAngle;
		if (neededTurn > PI)
			neededTurn -= TWOPI;
		else if (neededTurn < -PI)
			neededTurn += TWOPI;
		if (neededTurn > m_attachRotStep)
			m_fRotationCur = targetAngle + m_attachRotStep;
		else if (neededTurn < -m_attachRotStep)
			m_fRotationCur = targetAngle - m_attachRotStep;
		m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
	}
	rotMatrix.SetRotateZ(m_fRotationCur - objAngle);
	targetMat *= rotMatrix;
	GetMatrix() = targetMat;
	if (m_attachedTo->IsVehicle() || m_attachedTo->IsObject()) {
		m_vecMoveSpeed = ((CPhysical *)m_attachedTo)->m_vecMoveSpeed;
		m_vecTurnSpeed = ((CPhysical *)m_attachedTo)->m_vecTurnSpeed;
	}
}

void
CPed::Undress(char *name)
{
	int32 mi = GetModelIndex();
	CAnimBlendAssociation *pAnim =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_PHONE_OUT);
	if (pAnim)
		FinishTalkingOnMobileCB(pAnim, this);
	DeleteRslObject();
	if (IsPlayer())
		mi = MI_PLAYER;
	CStreaming::RequestSpecialModel(mi, name, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
	CWorld::Remove(this);
}

void
CPed::Dress()
{
	int mi = GetModelIndex();
	m_modelIndex = -1;
	SetModelIndex(mi);
	m_nPedState = PED_IDLE;
	m_nLastPedState = PED_NONE;
	m_objective = OBJECTIVE_NONE;
	m_prevObjective = OBJECTIVE_NONE;
	m_nWaitState = WAITSTATE_FALSE;
	CWorld::Add(this);
	RestoreHeadingRate();
}

void
CPed::Say(uint16 audio, int32 time)
{
	if (m_delayedSoundID == -1) {
		m_delayedSoundID = audio;
		m_delayedSoundTimer = CTimer::GetTimeInMilliseconds() + time;
	}
}

void
CPed::AdjustFrontSeatPosition(CVector &pos)
{
	if (!m_pMyVehicle || m_pMyVehicle->m_vehType != VEHICLE_TYPE_BIKE)
		return;
	if (m_nPedType == PEDTYPE_SPECIAL && GetModelIndex() == MI_P_WOM1) {
		pos.z += 0.11f;
		pos.y -= 0.3f;
		return;
	}
	if (IsFemale()) {
		for (int32 i = 0; i < 6; i++)
			if (aBikeSeatOffsets[i].model == m_pMyVehicle->GetModelIndex()) {
				pos.y += aBikeSeatOffsets[i].y;
				pos.z += aBikeSeatOffsets[i].z;
				return;
			}
	}
}

void
CPed::HoldPosition()
{
	unk_43C = 2;
}

void
LoadScriptAnimBlock(int32 id)
{
	int32 block; //! @bug not set for other numbers
	switch (id) {
	case 36:
	case 37: block = CAnimManager::GetAnimationBlockIndex("MPNote"); break;
	case 38:
	case 39:
	case 40:
	case 41:
	case 42:
	case 43:
	case 44:
	case 45: block = CAnimManager::GetAnimationBlockIndex("cs_misc"); break;
	case 46: block = CAnimManager::GetAnimationBlockIndex("donh2"); break;
	case 47: block = CAnimManager::GetAnimationBlockIndex("donh3"); break;
	case 48:
	case 49: block = CAnimManager::GetAnimationBlockIndex("jdt2"); break;
	case 50: block = CAnimManager::GetAnimationBlockIndex("jdt4"); break;
	case 51:
	case 52: block = CAnimManager::GetAnimationBlockIndex("jdt5"); break;
	case 53:
	case 83: block = CAnimManager::GetAnimationBlockIndex("jdt6"); break;
	case 54: block = CAnimManager::GetAnimationBlockIndex("mar1"); break;
	case 55:
	case 56:
	case 57:
	case 58: block = CAnimManager::GetAnimationBlockIndex("mar2"); break;
	case 59:
	case 60:
	case 61: block = CAnimManager::GetAnimationBlockIndex("mar3"); break;
	case 62: block = CAnimManager::GetAnimationBlockIndex("sal1"); break;
	case 63:
	case 64: block = CAnimManager::GetAnimationBlockIndex("sal2"); break;
	case 65:
	case 66:
	case 84: block = CAnimManager::GetAnimationBlockIndex("sal3"); break;
	case 67:
	case 68: block = CAnimManager::GetAnimationBlockIndex("sal4"); break;
	case 69:
	case 70: block = CAnimManager::GetAnimationBlockIndex("sal6"); break;
	case 71: block = CAnimManager::GetAnimationBlockIndex("sal7"); break;
	case 72: block = CAnimManager::GetAnimationBlockIndex("vic2"); break;
	case 73:
	case 74: block = CAnimManager::GetAnimationBlockIndex("vic3"); break;
	case 75:
	case 76:
	case 77: block = CAnimManager::GetAnimationBlockIndex("vic4"); break;
	case 78: block = CAnimManager::GetAnimationBlockIndex("vic6"); break;
	case 79:
	case 80:
	case 81: block = CAnimManager::GetAnimationBlockIndex("tourist"); break;
	case 82: block = CAnimManager::GetAnimationBlockIndex("mac2"); break;
	case 85: block = CAnimManager::GetAnimationBlockIndex("vic7"); break;
	}
	CStreaming::RequestAnim(block, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_SCRIPTOWNED);
	CStreaming::LoadAllRequestedModels(false);
}

inline void
RemoveAnimBlock(const char *name) // name ours
{
	if (CAnimManager::GetAnimationBlock(name)) {
		int32 block = CAnimManager::GetAnimationBlockIndex(name);
		CStreaming::RemoveAnim(block);
		AnimBlockRemoved(block);
	}
}

void
RemoveScriptAnimBlock(int32 id)
{
	switch (id) {
	case 36:
	case 37: RemoveAnimBlock("MPNote"); break;
	case 38:
	case 39:
	case 40:
	case 41:
	case 42:
	case 43:
	case 44:
	case 45: RemoveAnimBlock("cs_misc"); break;
	case 46: RemoveAnimBlock("donh2"); break;
	case 47: RemoveAnimBlock("donh3"); break;
	case 48:
	case 49: RemoveAnimBlock("jdt2"); break;
	case 50: RemoveAnimBlock("jdt4"); break;
	case 51:
	case 52: RemoveAnimBlock("jdt5"); break;
	case 53:
	case 83: RemoveAnimBlock("jdt6"); break;
	case 54: RemoveAnimBlock("mar1"); break;
	case 55:
	case 56:
	case 57:
	case 58: RemoveAnimBlock("mar2"); break;
	case 59:
	case 60:
	case 61: RemoveAnimBlock("mar3"); break;
	case 62: RemoveAnimBlock("sal1"); break;
	case 63:
	case 64: RemoveAnimBlock("sal2"); break;
	case 65:
	case 66:
	case 84: RemoveAnimBlock("sal3"); break;
	case 67:
	case 68: RemoveAnimBlock("sal4"); break;
	case 69:
	case 70: RemoveAnimBlock("sal6"); break;
	case 71: RemoveAnimBlock("sal7"); break;
	case 72: RemoveAnimBlock("vic2"); break;
	case 73:
	case 74: RemoveAnimBlock("vic3"); break;
	case 75:
	case 76:
	case 77: RemoveAnimBlock("vic4"); break;
	case 78: RemoveAnimBlock("vic6"); break;
	case 79:
	case 80:
	case 81: RemoveAnimBlock("tourist"); break;
	case 82: RemoveAnimBlock("mac2"); break;
	case 85: RemoveAnimBlock("vic7"); break;
	}
}

void
CPed::NailToSubwayTracks()
{
	int32 node = gpThePaths->FindNodeClosestToCoors(GetPosition(), PATH_PED, 999999.9f, true);
	if (node < 0)
		return;
	CTrainNode *trackNode = CTrain::GetNearestTrainNode(GetPosition());
	if (!trackNode)
		return;
	CVector pos = CVector(trackNode->x, trackNode->y, trackNode->z);
	if ((pos - GetPosition()).MagnitudeSqr() < gpThePaths->m_pathNodes[node].GetPosition().MagnitudeSqr()) {
		CPedPlacement::FindZCoorForPed(&pos, false);
		GetMatrix().SetTranslate(pos); // 26ba98: also resets the rotation
		m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		unk_144 = 0;
		unk_7D4 = CTimer::GetTimeInMilliseconds() + 5000;
		unk_7D8 = 1;
	}
}

bool CPed::unk_3d4e84; // 0x3D4E84
bool CPed::bPedCheat3; // 0x3D4E90
