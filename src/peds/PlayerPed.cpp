// PlayerPed.cpp. Follows Vice City, adapted to the LCS code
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

int32 idleAnimBlockIndex = 0; // 0x3D902C
bool CPlayerPed::bDontAllowWeaponChange = false; // 0x3D9034
void AnimBlockRemoved(int32 animBlock); // 0x18A0F8, empty
CPad *GetPadFromPlayer(CPlayerPed *);

CPlayerPed::CPlayerPed() : CPed(PEDTYPE_PLAYER1), m_fMoveSpeed(0.0f), unk_BAC(true)
{
	SetModelIndex(MI_PLAYER);
	m_pFreeAimTarget = NULL;
	m_bFreeAim = false;
	SetInitialState();
	m_Wanted.Initialise();
	m_pArrestingCop = NULL;
	m_currentWeapon = 0;
	m_nSelectedWepSlot = 0;
	m_nSpeedTimer = 0;
	m_bSpeedTimerFlag = false;
	SetWeaponLockOnTarget(NULL);
	SetPedState(PED_IDLE);
	unk_C94 = 0;
	unk_CA0 = CVector(0.0f, 0.0f, 0.0f);
	m_fMaxStamina = 150.0f;
	m_fCurrentStamina = 150.0f;
	m_fStaminaProgress = 0.0f;
	m_nEvadeAmount = 0;
	m_pEvadingFrom = NULL;
	m_nHitAnimDelayTimer = 0;
	m_fAttackButtonCounter = 0.0f;
	m_bHaveTargetSelected = false;
	m_bHasLockOnTarget = false;
	m_bCanBeDamaged = true;
	m_bNoPosForMeleeAttack = false;
	m_fWalkAngle = 0.0f;
	m_fFPSMoveHeading = 0.0f;
	m_pMinigunTopAtomic = NULL;
	m_fGunSpinSpeed = 0.0f;
	m_fGunSpinAngle = 0.0f;
	m_nPadDownPressedInMilliseconds = 0;
	m_nTargettableObjects[0] = m_nTargettableObjects[1] = m_nTargettableObjects[2] = m_nTargettableObjects[3] = -1;
	unk_BD0 = 0;
	for (int i = 0; i < 6; i++) {
		m_vecSafePos[i] = CVector(0.0f, 0.0f, 0.0f);
		m_pPedAtSafePos[i] = NULL;
	}
	for (int i = 0; i < 6; i++)
		m_pMeleeList[i] = NULL;
	m_nAttackDirToCheck = 0;
	m_nLastBusFareCollected = 0;
	idleAnimBlockIndex = CAnimManager::GetAnimationBlockIndex("playidles");
	unk_BB0 = CVector(0.0f, 0.0f, 0.0f);
	unk_CB0 = 0;
	m_bQuadDamage = 0;
	unk_CB4 = 0;
	unk_C88 = 0;
}

CPlayerPed::~CPlayerPed()
{
	m_Wanted.Reset();
	if (m_pFreeAimTarget) {
		CWorld::Remove(m_pFreeAimTarget);
		delete m_pFreeAimTarget;
		m_pFreeAimTarget = NULL;
	}
}

void
CPlayerPed::SetupPlayerPed(int32 index)
{
	CWorld::Players[index].m_pPed = new CPlayerPed();
	CWorld::Players[index].m_pPed->SetOrientation(0.0f, 0.0f, 0.0f);
	CWorld::Add(CWorld::Players[index].m_pPed);
	CWorld::Players[index].m_pPed->m_wepAccuracy = 100;
}

void
CPlayerPed::DeactivatePlayerPed(int32 index)
{
	CWorld::Remove(CWorld::Players[index].m_pPed);
}

void
CPlayerPed::ReactivatePlayerPed(int32 index)
{
	CWorld::Add(CWorld::Players[index].m_pPed);
}

void
CPlayerPed::SetInitialState()
{
	m_nDrunkenness = 0;
	m_nFadeDrunkenness = 0;
	CCamera &camera = TheCamera;
	camera.m_mblur.ClearDrunkBlur();
	m_nDrunkCountdown = 0;
	m_bAdrenalineActive = false;
	m_nAdrenalineTime = 0;
	CTimer::SetTimeScale(1.0f);
	m_pSeekTarget = nil;
	m_vecSeekPos = CVector(0.0f, 0.0f, 0.0f);
	m_fleeFromPos = CVector2D(0.0f, 0.0f);
	m_fleeFrom = nil;
	m_fleeTimer = 0;
	m_objective = OBJECTIVE_NONE;
	m_prevObjective = OBJECTIVE_NONE;
	unk_144 = 1;
	SetUsesCollision(true);
	ClearAimFlag();
	ClearLookFlag();
	bIsPointingGunAt = false;
	bRenderPedInCar = true;
	if (m_pFire)
		m_pFire->Extinguish();
	RslAnimBlendElementGroupRemoveAllAssociations(GetClump());
	SetPedState(PED_IDLE);
	SetMoveState(PEDMOVE_STILL);
	SetLastPedState(PED_NONE);
	m_animGroup = ASSOCGRP_PLAYER;
	m_fMoveSpeed = 0.0f;
	m_nSelectedWepSlot = 0;
	m_nEvadeAmount = 0;
	m_pEvadingFrom = nil;
	bIsPedDieAnimPlaying = false;
	SetRealMoveAnim();
	m_bCanBeDamaged = true;
	m_pedStats->m_temper = 50;
	m_fWalkAngle = 0.0f;
	if (m_attachedTo && bUsesCollision == false)
		bUsesCollision = true;
	m_attachedTo = nil;
	m_attachWepAmmo = 0;
	m_bFreeAim = 0;
	if (m_pFreeAimTarget == nil) { // an invisible object that is aimed at while no target is locked
		m_pFreeAimTarget = new CObject(gpModelIndices->unk_DC[13], false);
		((CObject *)m_pFreeAimTarget)->ObjectCreatedBy = 5;
		CWorld::Add(m_pFreeAimTarget);
	}
	CMatrix matrix(*this);
	*(CMatrix *)m_pFreeAimTarget = matrix;
	m_pFreeAimTarget->bIsVisible = false;
	m_pFreeAimTarget->bUsesCollision = false;
	m_pFreeAimTarget->bHasPreRenderEffects = false;
}

CPad *
GetPadFromPlayer(CPlayerPed *)
{
	return CPad::GetPad(0);
}

void
CPlayerPed::ProcessControl()
{
	// Mobile has some debug/abandoned cheat thing in here: "gbFrankenTommy"
	if (m_nEvadeAmount != 0)
		--m_nEvadeAmount;
	if (m_nEvadeAmount == 0)
		m_pEvadingFrom = NULL;
	if (m_Wanted.GetWantedLevel() > 0)
		FindNewAttackPoints();
	UpdateMeleeAttackers();
	if (m_pCurrentPhysSurface && m_pCurrentPhysSurface->IsVehicle() &&
		((CVehicle *)m_pCurrentPhysSurface)->m_vehType == VEHICLE_TYPE_BOAT) {
		bTryingToReachDryLand = true;
	} else if (((CTimer::GetFrameCounter() + m_randomSeed) & 0xF) == 0) {
		CVehicle *nearVeh = (CVehicle *)CWorld::TestSphereAgainstWorld(
			GetPosition(), 7.0f, NULL, false, true, false, false, false, false);
		if (nearVeh && nearVeh->m_vehType == VEHICLE_TYPE_BOAT)
			bTryingToReachDryLand = true;
		else
			bTryingToReachDryLand = false;
	}
	if (m_nFadeDrunkenness) {
		if (m_nDrunkenness - 1 <= 0) {
			m_nDrunkenness = 0;
			TheCamera.ClearDrunkBlur();
			m_nFadeDrunkenness = 0;
		} else {
			--m_nDrunkenness;
		}
	}
	if (m_nDrunkenness != 0) {
		TheCamera.SetDrunkBlur(m_nDrunkenness / 255.f);
	}
	CPed::ProcessControl();
	SetNearbyPedsToInteractWithPlayer();
	if (bWasPostponed)
		return;
	CPad *padUsed = GetPadFromPlayer(this);
	m_Wanted.Update();
	PruneReferences();
	if (GetWeapon()->m_eWeaponType == WEAPONTYPE_MINIGUN) {
		CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
		CAnimBlendAssociation *fireAnim =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetPrimaryFireAnim(weaponInfo));
		if (fireAnim && fireAnim->currentTime - fireAnim->timeStep < weaponInfo->m_fAnimLoopEnd &&
			m_nPedState == PED_ATTACK) {
			if (m_fGunSpinSpeed < 0.45f) {
				m_fGunSpinSpeed += CTimer::GetTimeStep() * 0.013f;
				if (m_fGunSpinSpeed > 0.45f)
					m_fGunSpinSpeed = 0.45f;
			}
			if (padUsed->GetWeapon() && GetWeapon()->m_nAmmoTotal > 0 &&
				fireAnim->currentTime >= weaponInfo->m_fAnimLoopStart) {
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_MINIGUN_ATTACK, 0.0f);
			} else {
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_MINIGUN_2, m_fGunSpinSpeed * (20.f / 9));
			}
		} else {
			if (m_fGunSpinSpeed > 0.0f) {
				if (m_fGunSpinSpeed >= 0.45f) {
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_MINIGUN_3, 0.0f);
				}
				m_fGunSpinSpeed -= CTimer::GetTimeStep() * 0.003f;
				if (m_fGunSpinSpeed < 0.0f)
					m_fGunSpinSpeed = 0.0f;
			}
		}
	}
	if (GetWeapon()->m_eWeaponType == WEAPONTYPE_CHAINSAW && m_nPedState != PED_ATTACK && !bInVehicle) {
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_CHAINSAW_IDLE, 0.0f);
	}
	if (m_nMoveState != PEDMOVE_RUN && m_nMoveState != PEDMOVE_SPRINT)
		RestoreSprintEnergy(1.0f);
	else if (m_nMoveState == PEDMOVE_RUN)
		RestoreSprintEnergy(0.3f);
	if (bIsDrowning)
		ClearWeaponTarget();
	if (GetPedState() == PED_DEAD) {
		ClearWeaponTarget();
		return;
	}
	if (GetPedState() == PED_DIE) {
		ClearWeaponTarget();
		if (CTimer::GetTimeInMilliseconds() > m_bloodyFootprintCountOrDeathTime + 4000)
			SetDead();
		return;
	}
	if (m_nPedState == PED_DRIVING && m_objective != OBJECTIVE_LEAVE_CAR) {
		if (m_pMyVehicle) {
			if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR &&
				((CAutomobile *)m_pMyVehicle)->Damage.GetDoorStatus(DOOR_FRONT_LEFT) == DOOR_STATUS_SWINGING) {
				CAnimBlendAssociation *rollDoorAssoc = RslAnimBlendElementGroupGetAssociation(
					(RslElementGroup *)m_rslObject, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS);
				if (!(m_pMyVehicle->m_nGettingOutFlags & CAR_DOOR_FLAG_LF) && !rollDoorAssoc &&
					!(rollDoorAssoc =
							RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS))
					// These comparisons are wrong, they return uint16
					&& (!padUsed ||
						   (padUsed->GetAccelerate() == 0.0f && padUsed->GetSteeringLeftRight() == 0.0f &&
							   padUsed->GetBrake() == 0.0f))) {
					m_pMyVehicle->m_nGettingOutFlags |= CAR_DOOR_FLAG_LF;
					if (m_pMyVehicle->bLowVehicle)
						rollDoorAssoc = CAnimManager::AddAnimation(
							GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LO_LHS);
					else
						rollDoorAssoc =
							CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS);
					rollDoorAssoc->SetFinishCallback(PedAnimDoorCloseRollingCB, this);
				} else if (rollDoorAssoc)
					m_pMyVehicle->ProcessOpenDoor(
						CAR_DOOR_LF, ANIM_STD_CAR_CLOSE_DOOR_ROLLING_LHS, rollDoorAssoc->currentTime);
			}
		}
		return;
	}
	if (m_objective == OBJECTIVE_NONE)
		m_nMoveState = PEDMOVE_STILL;
	if (bIsLanding)
		RunningLand(padUsed);
	if (padUsed && padUsed->WeaponJustDown()) {
		eWeaponType playerWeapon = GetWeapon()->m_eWeaponType;
		if (!TheCamera.Using1stPersonWeaponMode()) {
			if (playerWeapon == WEAPONTYPE_SNIPERRIFLE || playerWeapon == WEAPONTYPE_LASERSCOPE) {
				DMAudio.PlayFrontEndSound(SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, 0);
			} else if (playerWeapon == WEAPONTYPE_ROCKETLAUNCHER) {
				DMAudio.PlayFrontEndSound(SOUND_WEAPON_ROCKET_SHOT_NO_ZOOM, 0);
			}
		}
	}

	switch (m_nPedState) {
	case PED_ARRESTED:
		if (m_nLastPedState == PED_DRAG_FROM_CAR && m_pVehicleAnim)
			BeingDraggedFromCar();
		break;
	case PED_SNIPER_MODE:
		if (m_weapons[m_currentWeapon].m_eWeaponType != WEAPONTYPE_SNIPERRIFLE &&
			m_weapons[m_currentWeapon].m_eWeaponType != WEAPONTYPE_LASERSCOPE) {
			if (padUsed)
				PlayerControlM16(padUsed);
		} else {
			if (padUsed)
				PlayerControlSniper(padUsed);
		}
		break;
	case PED_SEEK_ENTITY:
		m_vecSeekPos = m_pSeekTarget->GetPosition();
		// fall through
	case PED_SEEK_POS:
	case 11:
		switch (m_nMoveState) {
		case PEDMOVE_SPRINT: m_fMoveSpeed = 2.5f; break;
		case PEDMOVE_RUN: m_fMoveSpeed = 1.8f; break;
		case PEDMOVE_WALK: m_fMoveSpeed = 1.0f; break;
		default: m_fMoveSpeed = 0.0f; break;
		}
		SetRealMoveAnim();
		if (Seek()) {
			RestorePreviousState();
			SetMoveState(PEDMOVE_STILL);
		}
		break;
	case PED_SEEK_CAR:
	case PED_SEEK_IN_BOAT: {
		CVector2D dist(m_vecSeekPos.x - GetPosition().x, m_vecSeekPos.y - GetPosition().y);
		if (bVehEnterDoorIsBlocked || bKindaStayInSamePlace) {
			m_fMoveSpeed = 0.0f;
		} else {
			m_fMoveSpeed = 2.0f * dist.Magnitude();
			if (m_fMoveSpeed > 2.0f)
				m_fMoveSpeed = 2.0f;
		}
		if (padUsed && !padUsed->ArePlayerControlsDisabled()) {
			if (padUsed->GetTarget() || padUsed->GetLeftStickXJustDown() || padUsed->GetLeftStickYJustDown()) {
				RestorePreviousState();
				if (m_objective == OBJECTIVE_ENTER_CAR_AS_PASSENGER || m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER) {
					RestorePreviousObjective();
				}
			}
		}
		if (padUsed && padUsed->GetSprint())
			m_nMoveState = PEDMOVE_SPRINT;
		SetRealMoveAnim();
		break;
	}
	case 42:
	case 43:
	case 47:
	case 48:
	case 56:
	case 57:
	case 58:
	case 59:
	case 60: ClearWeaponTarget(); break;
	case PED_NONE:
	case PED_IDLE:
	case PED_FLEE_POS:
	case PED_FLEE_ENTITY:
	case PED_ATTACK:
	case PED_FIGHT:
	case PED_AIM_GUN:
	case PED_ANSWER_MOBILE:
		if (!RslAnimBlendElementGroupGetFirstAssociation(GetClump(), ASSOC_BLOCK) && !m_attachedTo) {
			if (TheCamera.Using1stPersonWeaponMode()) {
				if (padUsed)
					PlayerControlSniper(padUsed);
			} else if (TheCamera.Cams[0].Using3rdPersonMouseCam()) {
				if (padUsed)
					PlayerControl1stPersonRunAround(padUsed);
			} else if (m_nPedState == PED_FIGHT) {
				if (padUsed)
					PlayerControlFighter(padUsed);
			} else if (padUsed REPLAY(&&!WalksWhileAiming(this))) {
				PlayerControlZelda(padUsed);
			}
		}
		if (IsPedInControl() && m_nPedState != PED_ANSWER_MOBILE && padUsed)
			ProcessPlayerWeapon(padUsed);
		if (m_bFreeAim &&
			(GetPedState() == PED_AIM_GUN ||
				GetPedState() == PED_ATTACK REPLAY(|| (WalksWhileAiming(this) && GetPedState() != PED_FIGHT)))) {
			if (padUsed)
				PlayerControlFreeAim(padUsed);
		}
		break;
	case PED_JUMP:
		if (padUsed)
			PlayerControlZelda(padUsed);
		if (bIsInTheAir) {
			CAnimBlendAssociation *assoc = RslAnimBlendElementGroupGetAssociation(GetClump(), 136);
			if (assoc && assoc->currentTime >= assoc->hierarchy->totalLength)
				CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, (AnimationId)140, 1.0f);
		}
		if (bIsLanding)
			break;
		return;
	default: break;
	}
	if (padUsed && IsPedShootable() && m_nPedState != PED_ANSWER_MOBILE) {
		ProcessWeaponSwitch(padUsed);
		GetWeapon()->Update(m_audioEntityId, this);
	}
	ProcessAnimGroups();
	if (padUsed) {
		if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FOLLOWPED &&
			TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking == LOOKING_BEHIND) {
			m_lookTimer = 0;
			float camAngle =
				Atan2(-TheCamera.Cams[TheCamera.ActiveCam].Front.x, TheCamera.Cams[TheCamera.ActiveCam].Front.y);
			camAngle = CGeneral::LimitRadianAngle(camAngle);
			float angleBetweenPlayerAndCam = Abs(camAngle - m_fRotationCur);
			if (GetPedState() == PED_ATTACK || GetPedState() == PED_FIGHT || GetPedState() == 58 ||
				GetPedState() == 60) {
				ClearLookFlag();
			} else if (angleBetweenPlayerAndCam > DEGTORAD(30.0f) && angleBetweenPlayerAndCam < DEGTORAD(330.0f)) {
				if (angleBetweenPlayerAndCam > DEGTORAD(150.0f) && angleBetweenPlayerAndCam < DEGTORAD(210.0f)) {
					float rightTurnAngle = CGeneral::LimitRadianAngle(m_fRotationCur - DEGTORAD(150.0f));
					float leftTurnAngle = CGeneral::LimitRadianAngle(m_fRotationCur + DEGTORAD(150.0f));
					if (m_fLookDirection == 999999.0f)
						camAngle = rightTurnAngle;
					else if (Abs(rightTurnAngle - m_fLookDirection) < Abs(leftTurnAngle - m_fLookDirection))
						camAngle = rightTurnAngle;
					else
						camAngle = leftTurnAngle;
				}
				SetLookFlag(camAngle, true, false);
				SetLookTimer(CTimer::GetTimeStepInMilliseconds() * 5.0f);
			} else {
				ClearLookFlag();
			}
		}
	}
	if (m_nMoveState == PEDMOVE_SPRINT && bIsLooking) {
		ClearLookFlag();
		SetLookTimer(250);
	}
	CVector2D speed;
	speed = CVector2D(m_vecMoveSpeed);
	if (speed.Magnitude() < 0.1f) {
		if (m_nSpeedTimer == 0) {
			m_nSpeedTimer = CTimer::GetTimeInMilliseconds() + 500;
		} else if (m_nSpeedTimer < CTimer::GetTimeInMilliseconds()) {
			m_bSpeedTimerFlag = true;
		}
	} else {
		m_nSpeedTimer = 0;
		m_bSpeedTimerFlag = false;
	}
	if (bDontAllowWeaponChange && this == FindPlayerPed()) {
		if (!CPad::GetPad(0)->GetTarget())
			bDontAllowWeaponChange = false;
	}
	if (m_nPedState != PED_SNIPER_MODE &&
		(GetWeapon()->m_eWeaponState == WEAPONSTATE_FIRING || m_nPedState == PED_ATTACK))
		m_nPadDownPressedInMilliseconds = CTimer::GetTimeInMilliseconds();
	if (bIsVisible == 0)
		UpdateRslTAnim();
}

//! MAYBE: name and form ours; the original compares the names of the two animations here
inline bool
HaveDifferentNames(CAnimBlendAssociation *assoc1, CAnimBlendAssociation *assoc2)
{
	const char *name1 = assoc1->hierarchy->name;
	const char *name2 = assoc2->hierarchy->name;
	for (; *name1; name1++, name2++)
		if (*name1 != *name2)
			return true;
	bool differs = false;
	if (*name2)
		differs = true;
	return differs;
}

void
CPlayerPed::ReApplyMoveAnims()
{
	AnimationId moveAnims[] = { ANIM_STD_WALK, ANIM_STD_RUN, ANIM_STD_RUNFAST, ANIM_STD_IDLE, ANIM_STD_STARTWALK };
	for (int i = 0; i < 5; i++) {
		CAnimBlendAssociation *curMoveAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), moveAnims[i]);
		if (curMoveAssoc) {
			CAnimBlendAssociation *groupAssoc = CAnimManager::GetAnimAssociation(m_animGroup, moveAnims[i]);
			if (HaveDifferentNames(curMoveAssoc, groupAssoc)) {
				CAnimBlendAssociation *newMoveAssoc = CAnimManager::AddAnimation(GetClump(), m_animGroup, moveAnims[i]);
				newMoveAssoc->blendDelta = curMoveAssoc->blendDelta;
				newMoveAssoc->blendAmount = curMoveAssoc->blendAmount;
				float delta = -1000.0f;
				curMoveAssoc->flags |= ASSOC_DELETEFADEDOUT;
				curMoveAssoc->blendDelta = delta;
			}
		}
	}
}

void
CPlayerPed::SetRealMoveAnim()
{
	if (unk_1A4_4) {
		m_fMoveSpeed = 0.0f;
		unk_1A4_4--;
	}
	CAnimBlendAssociation *curWalkAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_WALK);
	CAnimBlendAssociation *curRunAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUN);
	CAnimBlendAssociation *curSprintAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUNFAST);
	CAnimBlendAssociation *curWalkStartAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_STARTWALK);
	CAnimBlendAssociation *curIdleAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE);
	CAnimBlendAssociation *curRunStopAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUNSTOP1);
	CAnimBlendAssociation *curRunStopRAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUNSTOP2);
	if (bResetWalkAnims) {
		if (curWalkAssoc)
			curWalkAssoc->SetCurrentTime(0.0f);
		if (curRunAssoc)
			curRunAssoc->SetCurrentTime(0.0f);
		if (curSprintAssoc)
			curSprintAssoc->SetCurrentTime(0.0f);
		bResetWalkAnims = false;
	}
	if (!curIdleAssoc)
		curIdleAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE_TIRED);
	if (!curIdleAssoc)
		curIdleAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FIGHT_IDLE);
	if (!curIdleAssoc)
		curIdleAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_MELEE_IDLE_FIGHTMODE);
	if (!((curRunStopAssoc && curRunStopAssoc->IsRunning()) || (curRunStopRAssoc && curRunStopRAssoc->IsRunning()))) {
		if (curRunStopAssoc && curRunStopAssoc->blendDelta >= 0.0f ||
			curRunStopRAssoc && curRunStopRAssoc->blendDelta >= 0.0f) {
			if (curRunStopAssoc) {
				curRunStopAssoc->flags |= ASSOC_DELETEFADEDOUT;
				curRunStopAssoc->blendAmount = 1.0f;
				curRunStopAssoc->blendDelta = -8.0f;
			} else if (curRunStopRAssoc) {
				curRunStopRAssoc->flags |= ASSOC_DELETEFADEDOUT;
				curRunStopRAssoc->blendAmount = 1.0f;
				curRunStopRAssoc->blendDelta = -8.0f;
			}
			RestoreHeadingRate();
			if (!curIdleAssoc) {
				if (m_fCurrentStamina < 0.0f && !bIsAimingGun &&
					!CWorld::TestSphereAgainstWorld(
						GetPosition(), 0.5f, NULL, true, false, false, false, false, false)) {
					curIdleAssoc = CAnimManager::BlendAnimation(
						(RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 8.0f);
				} else {
					curIdleAssoc =
						CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 8.0f);
				}
				m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(2500, 4000);
			}
			curIdleAssoc->blendAmount = 0.0f;
			curIdleAssoc->blendDelta = 8.0f;
		} else if (m_fMoveSpeed == 0.0f && !curSprintAssoc) {
			if (!curIdleAssoc) {
				if (m_fCurrentStamina < 0.0f && !bIsAimingGun &&
					!CWorld::TestSphereAgainstWorld(
						GetPosition(), 0.5f, NULL, true, false, false, false, false, false)) {
					curIdleAssoc = CAnimManager::BlendAnimation(
						(RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 4.0f);
				} else {
					curIdleAssoc =
						CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 4.0f);
				}
				m_nWaitTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(2500, 4000);
			}
			if ((m_fCurrentStamina > 0.0f || bIsAimingGun) && curIdleAssoc->animId == ANIM_STD_IDLE_TIRED) {
				CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 4.0f);
			} else if (m_nPedState != PED_FIGHT) {
				if (m_fCurrentStamina < 0.0f && !bIsAimingGun && curIdleAssoc->animId != ANIM_STD_IDLE_TIRED &&
					!CWorld::TestSphereAgainstWorld(
						GetPosition(), 0.5f, NULL, true, false, false, false, false, false)) {
					CAnimManager::BlendAnimation(
						(RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_IDLE_TIRED, 4.0f);
				} else if (curIdleAssoc->animId != ANIM_STD_IDLE) {
					CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 4.0f);
				}
			}
			m_nMoveState = PEDMOVE_STILL;
		} else {
			if (curIdleAssoc) {
				if (!curWalkStartAssoc) {
					curWalkStartAssoc = CAnimManager::AddAnimation(GetClump(), m_animGroup, ANIM_STD_STARTWALK);
				} else {
					curWalkStartAssoc->blendAmount = 1.0f;
					curWalkStartAssoc->blendDelta = 0.0f;
				}
				if (curWalkAssoc)
					curWalkAssoc->SetCurrentTime(0.0f);
				if (curRunAssoc)
					curRunAssoc->SetCurrentTime(0.0f);
				curIdleAssoc->Remove();
				curIdleAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_IDLE_TIRED);
				if (curIdleAssoc)
					curIdleAssoc->Remove();
				curIdleAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_FIGHT_IDLE);
				if (!curIdleAssoc)
					curIdleAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_MELEE_IDLE_FIGHTMODE);
				if (curIdleAssoc)
					curIdleAssoc->Remove();
				delete curSprintAssoc;
				curSprintAssoc = NULL;
				m_nMoveState = PEDMOVE_WALK;
			}
			if (curRunStopAssoc) {
				delete curRunStopAssoc;
				RestoreHeadingRate();
			}
			if (curRunStopRAssoc) {
				delete curRunStopRAssoc;
				RestoreHeadingRate();
			}
			if (!curWalkAssoc) {
				curWalkAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_WALK);
				curWalkAssoc->blendAmount = 0.0f;
			}
			if (!curRunAssoc) {
				curRunAssoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_RUN);
				curRunAssoc->blendAmount = 0.0f;
			}
			if (curWalkStartAssoc && !(curWalkStartAssoc->IsRunning())) {
				delete curWalkStartAssoc;
				curWalkStartAssoc = NULL;
				curWalkAssoc->SetRun();
				curRunAssoc->SetRun();
			}
			if (m_nMoveState == PEDMOVE_SPRINT) {
				if (m_fCurrentStamina < 0.0f &&
					(m_fCurrentStamina <= -150.0f || !curSprintAssoc || curSprintAssoc->blendDelta < 0.0f))
					m_nMoveState = PEDMOVE_STILL;
				if (curWalkStartAssoc)
					m_nMoveState = PEDMOVE_STILL;
			}
			if (curSprintAssoc && (m_nMoveState != PEDMOVE_SPRINT || m_fMoveSpeed < 0.4f)) {
				// Stop sprinting in various conditions
				if (curSprintAssoc->blendAmount == 0.0f) {
					curSprintAssoc->blendDelta = -1000.0f;
					curSprintAssoc->flags |= ASSOC_DELETEFADEDOUT;
				} else if (curSprintAssoc->blendDelta < 0.0f && curSprintAssoc->blendAmount < 0.8f) {
					if (m_fMoveSpeed < 1.0f) {
						curSprintAssoc->blendDelta = -8.0f;
						curRunAssoc->blendDelta = 8.0f;
					}
				} else if (m_fMoveSpeed < 0.4f) {
					if (curSprintAssoc->currentTime / curSprintAssoc->hierarchy->totalLength < 0.5f) {
						curRunStopAssoc = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_RUNSTOP1);
						curRunStopAssoc->blendAmount = 1.0f;
						curRunStopAssoc->SetDeleteCallback(RestoreHeadingRateCB, this);
					} else {
						curRunStopRAssoc = CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_RUNSTOP2);
						curRunStopRAssoc->blendAmount = 1.0f;
						curRunStopRAssoc->SetDeleteCallback(RestoreHeadingRateCB, this);
					}
					m_headingRate = 0.0f;
					curSprintAssoc->blendDelta = -1000.0f;
					curSprintAssoc->flags |= ASSOC_DELETEFADEDOUT;
					curWalkAssoc->ClearFlags(ASSOC_RUNNING);
					curRunAssoc->ClearFlags(ASSOC_RUNNING);
					curWalkAssoc->blendAmount = 0.0f;
					curRunAssoc->blendAmount = 0.0f;
					curWalkAssoc->blendDelta = 0.0f;
					curRunAssoc->blendDelta = 0.0f;
				} else if (curSprintAssoc->blendDelta >= 0.0f) {
					// Stop sprinting when tired
					curSprintAssoc->flags |= ASSOC_DELETEFADEDOUT;
					curSprintAssoc->blendDelta = -1.0f;
					curRunAssoc->blendDelta = 1.0f;
				}
			} else if (curWalkStartAssoc) {
				// Walk start and walk/run shouldn't run at the same time
				curWalkAssoc->ClearFlags(ASSOC_RUNNING);
				curRunAssoc->ClearFlags(ASSOC_RUNNING);
				curWalkAssoc->blendAmount = 0.0f;
				curRunAssoc->blendAmount = 0.0f;
			} else if (m_nMoveState == PEDMOVE_SPRINT) {
				if (!curSprintAssoc) {
					// Transition between run-sprint
					curWalkAssoc->blendAmount = 0.0f;
					curRunAssoc->blendAmount = 1.0f;
					curSprintAssoc = CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_RUNFAST, 2.0f);
				} else if (curSprintAssoc->blendDelta < 0.0f) {
					curSprintAssoc->blendDelta = 2.0f;
					curRunAssoc->blendDelta = -2.0f;
				}
				UseSprintEnergy();
			} else {
				if (m_fMoveSpeed < 1.0f) {
					curWalkAssoc->blendAmount = 1.0f;
					curRunAssoc->blendAmount = 0.0f;
					curWalkAssoc->blendDelta = 0.0f;
					curRunAssoc->blendDelta = 0.0f;
					m_nMoveState = PEDMOVE_WALK;
				} else if (m_fMoveSpeed < 2.0f) {
					curWalkAssoc->blendAmount = 2.0f - m_fMoveSpeed;
					curRunAssoc->blendAmount = m_fMoveSpeed - 1.0f;
					curWalkAssoc->blendDelta = 0.0f;
					curRunAssoc->blendDelta = 0.0f;
					m_nMoveState = PEDMOVE_RUN;
				} else {
					curWalkAssoc->blendAmount = 0.0f;
					curRunAssoc->blendAmount = 1.0f;
					curWalkAssoc->blendDelta = 0.0f;
					curRunAssoc->blendDelta = 0.0f;
					m_nMoveState = PEDMOVE_RUN;
				}
			}
		}
	}
	if (m_bAdrenalineActive) {
		if (m_nAdrenalineTime < CTimer::GetTimeInMilliseconds()) {
			m_bAdrenalineActive = false;
			CTimer::SetTimeScale(1.0f);
			if (curWalkStartAssoc)
				curWalkStartAssoc->speed = 1.0f;
			if (curWalkAssoc)
				curWalkAssoc->speed = 1.0f;
			if (curRunAssoc)
				curRunAssoc->speed = 1.0f;
			if (curSprintAssoc)
				curSprintAssoc->speed = 1.0f;
		} else {
			CTimer::SetTimeScale(1.0f / 3);
			if (curWalkStartAssoc)
				curWalkStartAssoc->speed = 2.0f;
			if (curWalkAssoc)
				curWalkAssoc->speed = 2.0f;
			if (curRunAssoc)
				curRunAssoc->speed = 2.0f;
			if (curSprintAssoc)
				curSprintAssoc->speed = 2.0f;
		}
	} else if (curSprintAssoc) {
		if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FIXED) {
			curSprintAssoc->speed = 0.7f;
		} else
			curSprintAssoc->speed = 1.0f;
	}
}

void
CPlayerPed::UseSprintEnergy()
{
	if (m_fCurrentStamina > -150.0f && !CWorld::Players[CWorld::PlayerInFocus].m_bInfiniteSprint &&
		!m_bAdrenalineActive) {
		m_fCurrentStamina = m_fCurrentStamina - CTimer::GetTimeStep() * 0.5f;
		m_fStaminaProgress = m_fStaminaProgress + CTimer::GetTimeStep() * 0.5f;
	}
	if (m_fStaminaProgress >= 500.0f) {
		m_fStaminaProgress = 0.0f;
		if (m_fMaxStamina < 2000.0f)
			m_fMaxStamina += 10.0f;
	}
}

void
CPlayerPed::RestoreSprintEnergy(float restoreSpeed)
{
	if (m_fCurrentStamina < m_fMaxStamina)
		m_fCurrentStamina += restoreSpeed * CTimer::GetTimeStep() * 0.5f;
}

float
CPlayerPed::DoWeaponSmoothSpray()
{
	if (m_nPedState == PED_ATTACK && !m_pPointGunAt) {
		CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
		switch (GetWeapon()->m_eWeaponType) {
		case 18:
		case 19:
		case 20:
		case 21:
		case 23:
		case 25:
		case 26:
		case 27: return Quotient(PI, 112.0f);
		case 32:
		case 33:
		case 35: return PI / 176.0f;
		case 11:
			if (GetMeleeStartAnim(weaponInfo) &&
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetMeleeStartAnim(weaponInfo)))
				return PI / 128.0f;
			if (GetFireAnimGround(weaponInfo, false) &&
				RslAnimBlendElementGroupGetAssociation(
					(RslElementGroup *)m_rslObject, GetFireAnimGround(weaponInfo, false)))
				return PI / 176.0f;
			// fall through
		case 31: return PI / 80.0f;
		case 3:
		case 4:
		case 6:
			if (GetFireAnimGround(weaponInfo, false) &&
				RslAnimBlendElementGroupGetAssociation(
					(RslElementGroup *)m_rslObject, GetFireAnimGround(weaponInfo, false)))
				return PI / 176.0f;
			return -1.0f;
		default: return -1.0f;
		}
	} else if (bIsDucking)
		return Quotient(PI, 112.0f);
	else
		return -1.0f;
}

void
CPlayerPed::PlayerControlZelda(CPad *padUsed)
{
	float smoothSprayRate = DoWeaponSmoothSpray();
	float camOrientation = TheCamera.Orientation;
	float leftRight = padUsed->GetPedWalkLeftRight();
	float upDown = padUsed->GetPedWalkUpDown();
	float padMoveInGameUnit;
	bool smoothSprayWithoutMove = false;

	if (MovementDisabledBecauseOfTargeting()) {
		upDown = 0.0f;
		leftRight = 0.0f;
	}

	CVector2D padMove(leftRight, upDown);
	if (smoothSprayRate > 0.0f && upDown > 0.0f) {
		padMove.x = 0.0f;
		padMove.y = 0.0f;
		padMoveInGameUnit = 0.0f;
		smoothSprayWithoutMove = true;
	} else {
		padMoveInGameUnit = padMove.Magnitude() / PAD_MOVE_TO_GAME_WORLD_MOVE;
	}

	if (padMoveInGameUnit > 0.0f || smoothSprayWithoutMove) {
		if (bUnk1A0_11) {
			bUnk1A0_11 = false;
			return;
		}
		float padHeading = CGeneral::GetRadianAngleBetweenPoints(0.0f, 0.0f, -leftRight, upDown);
		float neededTurn = CGeneral::LimitRadianAngle(padHeading - camOrientation);
		if (smoothSprayRate > 0.0f) {
			float turnRate = smoothSprayRate / 128.0f;
			m_fRotationDest = m_fRotationCur - leftRight * turnRate * CTimer::GetTimeStep();
		} else
			m_fRotationDest = neededTurn;

		float maxAcc = 0.07f * CTimer::GetTimeStep();
		if (padMoveInGameUnit - m_fMoveSpeed > maxAcc)
			m_fMoveSpeed += maxAcc;
		else
			m_fMoveSpeed = padMoveInGameUnit;
	} else {
		m_fMoveSpeed = 0.0f;
	}

	if (m_nPedState == PED_JUMP) {
		if (bIsInTheAir) {
			if (bUsesCollision && !bHitSteepSlope && (!bHitSomethingLastFrame || m_vecDamageNormal.z > 0.6f) &&
				m_fDistanceTravelled < CTimer::GetTimeStep() * 0.02f && m_vecMoveSpeed.MagnitudeSqr() < SQR(0.1f)) {
				// 0.9999956: to degrees and back with rounded constants (Vice City has RADTODEG and DEGTORAD here)
				CVector force;
				force.x = -sinf(m_fRotationCur * 0.9999956f) * 3.0f;
				force.y = cosf(m_fRotationCur * 0.9999956f) * 3.0f;
				force.z = 0.05f;
				ApplyMoveForce(force.x, force.y, force.z);
			}
		} else if (bIsLanding) {
			m_fMoveSpeed = 0.0f;
		}
	}

	if (m_nPedState == PED_ANSWER_MOBILE) {
		SetRealMoveAnim();
		return;
	}

	if (!CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_HEAVY) && padUsed->GetSprint()) {
		if (!m_pCurrentPhysSurface || !m_pCurrentPhysSurface->bInfiniteMass || m_pCurrentPhysSurface->m_phy_flagA08)
			m_nMoveState = PEDMOVE_SPRINT;
	}
	if (m_nPedState != PED_FIGHT)
		SetRealMoveAnim();

	DoJumpingStuff(padUsed);
	PlayIdleAnimations(padUsed);
}

void
CPlayerPed::DoJumpingStuff(CPad *padUsed)
{
	if (!m_bFreeAim && !bIsInTheAir &&
		!CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_HEAVY) &&
		padUsed->JumpJustDown() && m_nPedState != PED_JUMP) {
		ClearAttack();
		ClearWeaponTarget();
		if (m_nEvadeAmount != 0 && m_pEvadingFrom) {
			SetEvasiveDive((CPhysical *)m_pEvadingFrom, 1);
			m_nEvadeAmount = 0;
			m_pEvadingFrom = NULL;
		} else
			SetJump();
	}
}

void
CPlayerPed::PlayIdleAnimations(CPad *padUsed)
{
	CAnimBlendAssociation *assoc;

	if (TheCamera.m_WideScreenOn || bIsDucking) {
		padUsed->LastTimeTouched = CTimer::GetTimeInMilliseconds();
		return;
	}

	struct animAndGroup {
		AnimationId animId;
		AssocGroupId groupId;
	};
	const animAndGroup idleAnims[] = {
		{ (AnimationId)211, (AssocGroupId)27 },
		{ (AnimationId)212, (AssocGroupId)27 },
		{ (AnimationId)213, (AssocGroupId)27 },
		{ (AnimationId)214, (AssocGroupId)27 },
		{ (AnimationId)148, ASSOCGRP_STD },
	};
	static int32 lastTime = 0;
	static int32 lastAnim = -1;

	CAnimBlock *idleAnimBlock = &CAnimManager::mspInst->animBlocks[idleAnimBlockIndex];
	int32 sinceLastInput = padUsed->InputHowLongAgo();
	bool hasIdleAnim = false;
	int32 weaponType = 0;
	if (GetWeapon())
		weaponType = GetWeapon()->m_eWeaponType;
	if (sinceLastInput > 30000 && (weaponType == 0 || weaponType == 12 || weaponType == 13 || weaponType == 1)) {
		CStreaming::RequestAnim(idleAnimBlockIndex, STREAMFLAGS_DONT_REMOVE);
		if (idleAnimBlock->isLoaded) {
			for (assoc = RslAnimBlendElementGroupGetFirstAssociation(GetClump()); assoc;
				assoc = RslAnimBlendGetNextAssociation(assoc))
				if ((assoc->hierarchy - CAnimManager::mspInst->trees) >= idleAnimBlock->firstIndex &&
					(assoc->hierarchy - CAnimManager::mspInst->trees) <
						idleAnimBlock->firstIndex + idleAnimBlock->numAnims) {
					hasIdleAnim = true;
					break;
				}
			if (!hasIdleAnim && !bIsLooking && !bIsRestoringLook && sinceLastInput - lastTime > 25000) {
				int anim;
				do
					anim = CGeneral::GetRandomNumberInRange(0, 5);
				while (lastAnim == anim);
				assoc = CAnimManager::BlendAnimation(GetClump(), idleAnims[anim].groupId, idleAnims[anim].animId, 8.0f);
				assoc->flags |= ASSOC_IDLE;
				lastTime = sinceLastInput;
				lastAnim = anim;
			}
		}
	} else {
		if (idleAnimBlock->isLoaded) {
			for (assoc = RslAnimBlendElementGroupGetFirstAssociation(GetClump()); assoc;
				assoc = RslAnimBlendGetNextAssociation(assoc)) {
				if (assoc->flags & ASSOC_IDLE) {
					hasIdleAnim = true;
					assoc->blendDelta = -8.0f;
				}
			}
			if (!hasIdleAnim) {
				int32 block = idleAnimBlockIndex;
				CStreaming::RemoveAnim(block);
				AnimBlockRemoved(block);
			}
		} else
			lastTime = 0;
	}
}

void
CPlayerPed::PlayerControlFighter(CPad *padUsed)
{
	float leftRight = padUsed->GetPedWalkLeftRight();
	float upDown = padUsed->GetPedWalkUpDown();
	float padHeading = CGeneral::GetAngleBetweenPoints(0.0f, 0.0f, -leftRight, upDown);
	float padMove = CVector2D(leftRight, upDown).Magnitude();
	if (padMove > 0.0f) {
		m_fRotationDest = DEGTORAD(padHeading) - TheCamera.Orientation;
		if (padMove > (2 * PAD_MOVE_TO_GAME_WORLD_MOVE))
			m_takeAStepAfterAttack = true;
		else
			m_takeAStepAfterAttack = false;
		if (padUsed->GetSprint() && padMove > (1 * PAD_MOVE_TO_GAME_WORLD_MOVE))
			bIsAttacking = false;
	}
	if (!CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_HEAVY) &&
		padUsed->JumpJustDown()) {
		if (m_nEvadeAmount != 0 && m_pEvadingFrom) {
			SetEvasiveDive((CPhysical *)m_pEvadingFrom, 1);
			m_nEvadeAmount = 0;
			m_pEvadingFrom = nil;
		} else {
			SetJump();
		}
	}
}

void
CPlayerPed::PlayerControl1stPersonRunAround(CPad *padUsed)
{
	float camOrientation = TheCamera.Orientation;
	float leftRight = padUsed->GetPedWalkLeftRight();
	//! MAYBE: a variable of its own is needed for the match
	float moveSpeed = 0.0f;
	float upDown = padUsed->GetPedWalkUpDown();
	float padMoveInGameUnit = CVector2D(leftRight, upDown).Magnitude() / PAD_MOVE_TO_GAME_WORLD_MOVE;
	if (padMoveInGameUnit > moveSpeed) {
		m_fRotationDest = CGeneral::LimitRadianAngle(-camOrientation);
		float maxAcc = 0.07f * CTimer::GetTimeStep();
		if (padMoveInGameUnit - m_fMoveSpeed > maxAcc)
			m_fMoveSpeed += maxAcc;
		else
			m_fMoveSpeed = padMoveInGameUnit;
	} else {
		m_fMoveSpeed = moveSpeed;
	}
	if (m_nPedState == PED_JUMP) {
		if (bIsInTheAir) {
			if (bUsesCollision && !bHitSteepSlope && (!bHitSomethingLastFrame || m_vecDamageNormal.z > 0.6f) &&
				m_fDistanceTravelled < CTimer::GetTimeStep() * 0.02f && m_vecMoveSpeed.MagnitudeSqr() < SQR(0.1f)) {
				// 0.9999956: to degrees and back with rounded constants (Vice City has RADTODEG and DEGTORAD here)
				CVector force;
				force.x = -sinf(m_fRotationCur * 0.9999956f) * 3.0f;
				force.y = cosf(m_fRotationCur * 0.9999956f) * 3.0f;
				force.z = 0.05f;
				ApplyMoveForce(force.x, force.y, force.z);
			}
		} else if (bIsLanding) {
			m_fMoveSpeed = 0.0f;
		}
	}
	if (!CWeaponInfo::GetWeaponInfo(m_weapons[m_currentWeapon].m_eWeaponType)->IsFlagSet(WEAPONFLAG_HEAVY) &&
		padUsed->GetSprint())
		m_nMoveState = PEDMOVE_SPRINT;
	if (m_nPedState != PED_FIGHT)
		SetRealMoveAnim();
	DoJumpingStuff(padUsed);
}

void
CPlayerPed::PlayerControlSniper(CPad *padUsed)
{
	ProcessWeaponSwitch(padUsed);
	TheCamera.PlayerExhaustion = (1.0f - (m_fCurrentStamina - -150.0f) / 300.0f) * 0.9f + 0.1f;

	if (padUsed->DuckJustDown() && !bIsDucking && m_nMoveState != PEDMOVE_SPRINT) {
		bCrouchWhenShooting = true;
		SetDuck(60000, true);
	} else if (bIsDucking && (padUsed->DuckJustDown() || m_nMoveState == PEDMOVE_SPRINT)) {
		ClearDuck(true);
		bCrouchWhenShooting = false;
	}

	if (!padUsed->GetTarget() && !m_attachedTo) {
		RestorePreviousState();
		TheCamera.ClearPlayerWeaponMode();
		return;
	}

	int firingRate = GetWeapon()->m_eWeaponType == 29 ? 333 : 266;
	if (padUsed->WeaponJustDown() && CTimer::GetTimeInMilliseconds() > GetWeapon()->m_nTimer &&
		GetWeapon()->HasWeaponAmmoToBeUsed()) {
		CVector firePos(0.0f, 0.0f, 0.6f);
		firePos = GetMatrix() * firePos;
		GetWeapon()->Fire(this, &firePos);
		m_nPadDownPressedInMilliseconds = CTimer::GetTimeInMilliseconds();
	} else if (CTimer::GetTimeInMilliseconds() > m_nPadDownPressedInMilliseconds + firingRate &&
		CTimer::GetTimeInMilliseconds() - fptoui(CTimer::GetTimeStepInMillisecondsF()) <
			m_nPadDownPressedInMilliseconds + firingRate) {
		bool firstPerson = false;
		if (GetWeapon()->m_eWeaponType == 29 || GetWeapon()->m_eWeaponType == 28)
			firstPerson = TheCamera.Cams[TheCamera.ActiveCam].Mode == 15;
		if (!firstPerson)
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_AK47_BULLET_ECHO, GetWeapon()->m_eWeaponType);
	} else if (padUsed->WeaponJustDown() && CTimer::GetTimeInMilliseconds() > GetWeapon()->m_nTimer &&
		!GetWeapon()->HasWeaponAmmoToBeUsed())
		DMAudio.PlayFrontEndSound(SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, 0);
	GetWeapon()->Update(m_audioEntityId, NULL);
}

void
CPlayerPed::PlayerControlM16(CPad *padUsed)
{
	ProcessWeaponSwitch(padUsed);
	TheCamera.PlayerExhaustion = (1.0f - (m_fCurrentStamina - -150.0f) / 300.0f) * 0.9f + 0.1f;

	if (padUsed->DuckJustDown() && !bIsDucking && m_nMoveState != PEDMOVE_SPRINT) {
		bCrouchWhenShooting = true;
		SetDuck(60000, true);
	} else if (bIsDucking && (padUsed->DuckJustDown() || m_nMoveState == PEDMOVE_SPRINT)) {
		ClearDuck(true);
		bCrouchWhenShooting = false;
	}

	if (!padUsed->GetTarget() && !m_attachedTo) {
		RestorePreviousState();
		TheCamera.ClearPlayerWeaponMode();
	}

	if (padUsed->GetWeapon() && CTimer::GetTimeInMilliseconds() > GetWeapon()->m_nTimer) {
		if (GetWeapon()->m_eWeaponState == WEAPONSTATE_OUT_OF_AMMO) {
			DMAudio.PlayFrontEndSound(SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM, 0);
			GetWeapon()->m_nTimer =
				CTimer::GetTimeInMilliseconds() + CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nFiringRate;
		} else {
			CVector firePos(0.0f, 0.0f, 0.6f);
			firePos = GetMatrix() * firePos;
			GetWeapon()->Fire(this, &firePos);
			m_nPadDownPressedInMilliseconds = CTimer::GetTimeInMilliseconds();
		}
	} else if (CTimer::GetTimeInMilliseconds() > GetWeapon()->m_nTimer &&
		CTimer::GetTimeInMilliseconds() - fptoui(CTimer::GetTimeStepInMillisecondsF()) < GetWeapon()->m_nTimer &&
		GetWeapon()->m_eWeaponState != WEAPONSTATE_OUT_OF_AMMO)
		DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_AK47_BULLET_ECHO, GetWeapon()->m_eWeaponType);
	GetWeapon()->Update(m_audioEntityId, NULL);
}

void
CPlayerPed::PlayerControlFreeAim(CPad *padUsed)
{
	static float fPrevHeadingDiff = 180.0f; // 0x3D9048, name ours
	float leftRight = padUsed->SniperModeLookLeftRight();
	float upDown = padUsed->SniperModeLookUpDown();
	REPLAY(if (WalksWhileAiming(this)) StickMovesTarget(padUsed, &leftRight, &upDown); WalkWhileAiming(this, padUsed);)

	CMatrix invCamera;
	CMatrix rotation;
	CVector aimPos;
	CVector camPos = TheCamera.Cams[TheCamera.ActiveCam].GetFreeAimPositionAbovePlayer(this);
	CVector camOffset = camPos - TheCamera.Cams[TheCamera.ActiveCam].Source;
	//! GUESS: a reference, the original has the address of the matrix in a variable of its own
	CMatrix aimMat = TheCamera.GetMatrix();
	CMatrix &cameraMat = aimMat;
	cameraMat.Translate(camOffset);
	Invert(cameraMat, invCamera);

	REPLAY(MouseMovesTarget(this, camPos, 50.0f, 110.0f);)
	aimPos = m_pFreeAimTarget->GetPosition();

	// up and down: the height changes with the distance, the angle against the axis of the player stays between 50 and
	// 110 degrees
	float newAngle;
	CMatrix invPlayer;
	Invert(GetMatrix(), invPlayer);
	CVector dir = m_pFreeAimTarget->GetPosition();
	dir = invPlayer * dir;
	dir.Normalise();
	float oldAngle = RADTODEG(acosf(DotProduct(dir, CVector(0.0f, 0.0f, 1.0f))));

	CVector newPos = aimPos;
	float scale =
		Sqrt(SQR(aimPos.x - camPos.x) + SQR(aimPos.y - camPos.y) + SQR(aimPos.z - camPos.z)) * (1.0f / 3000.0f);
	newPos.z += upDown * scale;
	dir = newPos;
	dir = invPlayer * dir;
	dir.Normalise();
	newAngle = RADTODEG(acosf(DotProduct(dir, CVector(0.0f, 0.0f, 1.0f))));

	if ((newAngle >= 50.0f || (newAngle < 50.0f && newAngle > oldAngle)) &&
		(newAngle <= 110.0f || (newAngle > 110.0f && newAngle < oldAngle))) {
		aimPos = newPos;
		m_pFreeAimTarget->GetMatrix().SetTranslateOnly(aimPos);
	}

	// left and right: rotation in camera space, at most 110 degrees from the heading of the player
	aimPos = invCamera * aimPos;
	aimPos.Normalise();
	aimPos = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_fRange * aimPos;
	float depth = aimPos.z;
	rotation.SetTranslate(0.0f, 0.0f, 0.0f);
	CVector angles(0.0f, 0.0f, leftRight * 0.0003f);
	rotation.SetRotate(angles.x, angles.y, angles.z);
	aimPos = rotation * aimPos;
	aimPos.z = depth;
	CVector forward = GetForward();
	aimPos = cameraMat * aimPos;
	CVector aimDir = aimPos - camPos;
	aimDir.Normalise();
	float aimHeading = CGeneral::GetAngleBetweenPoints(aimDir.x, aimDir.y, 0.0f, 0.0f);
	float headingDiff =
		CGeneral::LimitAngle(aimHeading - CGeneral::GetAngleBetweenPoints(forward.x, forward.y, 0.0f, 0.0f));

	if ((headingDiff <= 110.0f || (headingDiff > 110.0f && headingDiff < fPrevHeadingDiff)) &&
		(headingDiff >= -110.0f || (headingDiff < -110.0f && headingDiff > fPrevHeadingDiff))) {
		m_pFreeAimTarget->GetMatrix().SetTranslateOnly(aimPos);
		fPrevHeadingDiff = headingDiff;
	}

	CColPoint point;
	CEntity *entity;
	if (CWorld::ProcessLineOfSight(camPos, m_pFreeAimTarget->GetPosition(), point, entity, true, true, true, true,
			false, false, false, false, false) &&
		entity != this) {
		dir = invPlayer * m_pFreeAimTarget->GetPosition();
		dir.Normalise();
		newAngle = RADTODEG(acosf(DotProduct(dir, CVector(0.0f, 0.0f, 1.0f))));
		if (newAngle >= 45.0f && newAngle <= 124.0f)
			m_pFreeAimTarget->GetMatrix().SetTranslateOnly(point.GetPoint());
	}
}
static uint8 playerWeaponAccuracy = 95; // 0x3D904C, name ours
static float attackButtonDecay = 0.94f; // 0x3D9050, name ours

bool
CPlayerPed::DoesPlayerWantNewWeapon(eWeaponType weapon, bool onlyIfSlotIsEmpty)
{
	GetPadFromPlayer(this);
	int32 slot = CWeaponInfo::GetWeaponInfo(weapon)->m_nWeaponSlot;
	if (m_weapons[slot].m_eWeaponType == weapon || m_weapons[slot].m_eWeaponType == WEAPONTYPE_UNARMED)
		return true;
	if (onlyIfSlotIsEmpty)
		return false;
	if ((m_nPedState == PED_ATTACK || m_nPedState == PED_AIM_GUN) && slot == m_currentWeapon)
		return false;
	return true;
}

void
CPlayerPed::ProcessPlayerWeapon(CPad *padUsed)
{
	bool targetJustDown = padUsed->TargetJustDown();

	if (unk_C88) {
		unk_C88--;
		if (!unk_C88 && padUsed->GetTarget())
			targetJustDown = true;
	}
	if (!CGame::nastyGame && !padUsed->GetTarget()) {
		unk_C94 = 0;
		unk_CA0 = CVector(0.0f, 0.0f, 0.0f);
	}

	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	if (m_bHasLockOnTarget && !m_pPointGunAt) {
		TheCamera.ClearPlayerWeaponMode();
		CWeaponEffects::ClearCrossHair();
		ClearPointGunAt();
	}

	if (padUsed->DuckJustDown() && !bIsDucking && m_nMoveState != PEDMOVE_SPRINT) {
		bCrouchWhenShooting = true;
		SetDuck(60000, true);
	} else if (bIsDucking &&
		(padUsed->DuckJustDown() || m_nMoveState == PEDMOVE_SPRINT || padUsed->GetSprint() || padUsed->JumpJustDown() ||
			padUsed->ExitVehicleJustDown())) {
		ClearDuck(true);
		bCrouchWhenShooting = false;
	}

	if (m_bFreeAim && !padUsed->GetTarget()) {
		m_bFreeAim = 0;
		ClearWeaponTarget();
		return;
	}

	if (weaponInfo->IsFlagSet(WEAPONFLAG_CANAIM))
		m_wepAccuracy = MinOp((float)playerWeaponAccuracy * 1.25f, 100.0f);
	else
		m_wepAccuracy = 100;

	if (CCamera::m_bUseMouse3rdPerson)
		CCamera::m_bUseMouse3rdPerson = false;

	if (!m_pFire) {
		if (GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER ||
			GetWeapon()->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE ||
			GetWeapon()->m_eWeaponType == WEAPONTYPE_LASERSCOPE || GetWeapon()->m_eWeaponType == WEAPONTYPE_CAMERA) {
			if (padUsed->TargetJustDown() || TheCamera.m_bJustJumpedOutOf1stPersonBecauseOfTarget) {
				if (GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER)
					TheCamera.SetNewPlayerWeaponMode(CCam::MODE_ROCKETLAUNCHER, 0, 0);
				else if (GetWeapon()->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_LASERSCOPE)
					TheCamera.SetNewPlayerWeaponMode(CCam::MODE_SNIPER, 0, 0);
				else if (GetWeapon()->m_eWeaponType == WEAPONTYPE_CAMERA)
					TheCamera.SetNewPlayerWeaponMode(CCam::MODE_CAMERA, 0, 0);
				else
					TheCamera.SetNewPlayerWeaponMode(CCam::MODE_M16_1STPERSON, 0, 0);
				m_fMoveSpeed = 0.0f;
				CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 1000.0f);
				SetPedState(PED_SNIPER_MODE);
				return;
			}
			if (!TheCamera.Using1stPersonWeaponMode())
				if (GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_LASERSCOPE ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_CAMERA)
					return;
		}
	}

	if (padUsed->GetWeapon() && m_nMoveState != PEDMOVE_SPRINT) {
		if (m_bFreeAim)
			bIsAttacking = true;
		if (m_nSelectedWepSlot == m_currentWeapon) {
			if (m_pPointGunAt && weaponInfo->m_eWeaponFire != WEAPON_FIRE_MELEE) {
				if (m_nPedState != PED_ATTACK)
					m_fAttackButtonCounter = 0.0f;
				else
					m_fAttackButtonCounter *= powf(attackButtonDecay, CTimer::GetTimeStep());
				SetAttack(m_pPointGunAt);
			} else {
				if (m_nPedState == PED_ATTACK) {
					if (padUsed->WeaponJustDown())
						m_bHaveTargetSelected = true;
					else if (!m_bHaveTargetSelected)
						m_fAttackButtonCounter += CTimer::GetTimeStepNonClipped();
				} else {
					m_fAttackButtonCounter = 0.0f;
					m_bHaveTargetSelected = false;
				}

				if (GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_BRASSKNUCKLE ||
					weaponInfo->IsFlagSet(WEAPONFLAG_FIGHTMODE)) {
					if (padUsed->WeaponJustDown()) {
						if (m_fMoveSpeed < 1.0f || m_nPedState == PED_FIGHT)
							StartFightAttack(padUsed->GetWeapon());
						else
							SetAttack(nil);
					}
				} else if ((weaponInfo->m_eWeaponFire != WEAPON_FIRE_MELEE &&
							   GetWeapon()->m_eWeaponType != WEAPONTYPE_DETONATOR &&
							   GetWeapon()->m_eWeaponType != WEAPONTYPE_DETONATOR_GRENADE) ||
					padUsed->WeaponJustDown())
					SetAttack(nil);
			}
		}
	} else {
		m_pedIK.ClearFlag(CPedIK::LOOKAROUND_HEAD_ONLY);
		if (m_nPedState == PED_ATTACK) {
			m_bHaveTargetSelected = true;
			bIsAttacking = false;
			if (m_attachedTo && TheCamera.Using1stPersonWeaponMode())
				SetPointGunAt(nil);
		}
	}

	if (m_pPointGunAt && GetWeapon()->m_eWeaponType == WEAPONTYPE_CHAINSAW && m_pPointGunAt->IsPed() &&
		((CPed *)m_pPointGunAt)->m_fHealth <= 0.0f)
		ClearWeaponTarget();

	if (padUsed->GetTarget() && m_nSelectedWepSlot == m_currentWeapon &&
		(m_nMoveState != PEDMOVE_SPRINT || weaponInfo->m_eWeaponFire == WEAPON_FIRE_MELEE) &&
		!TheCamera.Using1stPersonWeaponMode() && weaponInfo->IsFlagSet(WEAPONFLAG_CANAIM)) {
		if (unk_C88)
			return;

		if (padUsed->EnterFreeAim() && !m_bFreeAim && weaponInfo->m_eWeaponFire != WEAPON_FIRE_MELEE &&
			TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_FIXED) {
			m_bFreeAim = 1;
			unk_298 = -1;
			{
				CVector aimPos = GetInitialFreeAimPosition();
				m_pFreeAimTarget->GetMatrix().SetTranslateOnly(aimPos);
			}
			REPLAY(MouseBeginsAiming(this);)
			CVector dist = m_pFreeAimTarget->GetPosition() -
				TheCamera.Cams[TheCamera.ActiveCam].GetFreeAimPositionAbovePlayer(this);
			float aimAngle = CGeneral::GetAngleBetweenPoints(dist.x, dist.y, 0.0f, 0.0f);
			float angleDiff = CGeneral::LimitAngle(
				aimAngle - CGeneral::GetAngleBetweenPoints(GetForward().x, GetForward().y, 0.0f, 0.0f));
			if (angleDiff <= -110.0f || angleDiff >= 110.0f) {
				dist.Normalise();
				m_fRotationDest = m_fRotationCur = atan2f(-dist.x, dist.y);
			}
			bCanPointGunAtTarget = true;
			CWeaponEffects::MarkTarget(m_pFreeAimTarget->GetPosition(), 255, 255, 255, 255, 0.8f, m_pFreeAimTarget);
			SetWeaponLockOnTarget(m_pFreeAimTarget);
			bDontAllowWeaponChange = true;
			SetPointGunAt(m_pFreeAimTarget);
		} else {
			bool hasTarget;
			do
				hasTarget = m_pPointGunAt !=
					nil; //! FAKE: the loop has no effect; something that the compiler removes surely stood here
			while (0);
			if (!hasTarget) {
				if (!CCamera::m_bUseMouse3rdPerson) {
					if (!CGame::nastyGame && unk_C94 && !m_bFreeAim) {
						if (padUsed->ShiftTargetLeftJustDown())
							FindNextWeaponLockOnTarget(nil, true);
						if (padUsed->ShiftTargetRightJustDown())
							FindNextWeaponLockOnTarget(nil, false);
					} else if ((targetJustDown && (!padUsed->NewState.LeftShoulder1 || padUsed->Mode == 4)) ||
						TheCamera.m_bJustJumpedOutOf1stPersonBecauseOfTarget) {
						if (FindWeaponLockOnTarget() && bCanPointGunAtTarget && !m_bFreeAim)
							CWeaponEffects::MarkTarget(CVector(), 255, 0, 0, 255, 0.8f, m_pPointGunAt);
					}
				} else
					FindWeaponLockOnTarget();
			} else {
				CEntity *target = m_pPointGunAt;
				if (((CPed *)target)->IsPed() &&
					((((CPed *)target)->bInVehicle &&
						 (!((CPed *)target)->m_pMyVehicle ||
							 ((CPed *)target)->m_pMyVehicle->m_vehType != VEHICLE_TYPE_BIKE)) ||
						(!CGame::nastyGame &&
							(((CPed *)target)->GetPedState() == PED_DIE ||
								((CPed *)target)->GetPedState() == PED_DEAD)))) {
					if (!CGame::nastyGame &&
						(((CPed *)target)->GetPedState() == PED_DIE || ((CPed *)target)->GetPedState() == PED_DEAD)) {
						unk_CA0.x = ((CPed *)target)->GetPosition().x;
						unk_CA0.y = ((CPed *)target)->GetPosition().y;
						unk_CA0.z = ((CPed *)target)->GetPosition().z;
						ClearWeaponTarget();
						unk_C94 = 1;
						return;
					}
					ClearWeaponTarget();
					return;
				}
				bool lostTarget = DoesTargetHaveToBeBroken(m_pPointGunAt->GetPosition(), GetWeapon()) ||
					(!CanStrikeLockonTarget() && !bCanPointGunAtTarget &&
						!CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM));
				if (lostTarget) {
					ClearWeaponTarget();
					return;
				}

				if (m_pPointGunAt)
					RotatePlayerToTrackTarget();
				if (m_pPointGunAt && !m_bFreeAim) {
					if (padUsed->ShiftTargetLeftJustDown())
						FindNextWeaponLockOnTarget(m_pPointGunAt, true);
					if (padUsed->ShiftTargetRightJustDown())
						FindNextWeaponLockOnTarget(m_pPointGunAt, false);
				}
				if (!CCamera::m_bUseMouse3rdPerson) {
					TheCamera.SetNewPlayerWeaponMode(CCam::MODE_SYPHON, 0, 0);
					if (TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_FIXED)
						TheCamera.UpdateAimingCoors(m_pPointGunAt->GetPosition());
				}
			}
		}
	} else if (m_pPointGunAt) {
		ClearWeaponTarget();
		unk_C88 = 6;
	}

	if (m_pPointGunAt) {
		CVector markPos(0.0f, 0.0f, 0.0f);
		CVector targetSpeed(0.0f, 0.0f, 0.0f);
		if (m_pPointGunAt->IsPed()) {
			((CPed *)m_pPointGunAt)->m_pedIK.GetComponentPosition(markPos, PED_MID);
			targetSpeed = ((CPed *)m_pPointGunAt)->m_vecMoveSpeed;
		} else
			markPos = m_pPointGunAt->GetPosition();

		CVector targetPos = markPos;
		if (!m_bFreeAim) {
			if (bCanPointGunAtTarget)
				CWeaponEffects::MarkTarget(targetPos, 255, 0, 0, 225, 0.8f, m_pPointGunAt);
			else
				CWeaponEffects::MarkTarget(targetPos, 255, 0, 0, 225, 0.8f, m_pPointGunAt);
		}
		unk_BB0 = targetPos;
		if (!weaponInfo->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM) ||
			(weaponInfo->m_eWeaponFire == WEAPON_FIRE_MELEE &&
				(GetPedState() == PED_FIGHT || GetPedState() == PED_ATTACK))) {
			CVector dist;
			dist = m_pPointGunAt->GetPosition() - GetPosition();
			m_fRotationDest = dist.Heading();
		}
	}
	m_bHasLockOnTarget = m_pPointGunAt != nil;
}

void
CPlayerPed::ProcessWeaponSwitch(CPad *padUsed)
{
	if (CDarkel::FrenzyOnGoing() || m_attachedTo)
		goto switchDetectDone;

	if (!m_pPointGunAt && !bDontAllowWeaponChange && GetWeapon()->m_eWeaponType != WEAPONTYPE_DETONATOR &&
		m_nPedState != PED_DRIVING) {
		if (padUsed->CycleWeaponRightJustDown()) {
			if (TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON_RUNABOUT &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER_RUNABOUT &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_ROCKETLAUNCHER &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_ROCKETLAUNCHER_RUNABOUT &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_CAMERA) {
				for (m_nSelectedWepSlot = m_currentWeapon + 1;; ++m_nSelectedWepSlot) {
					if (m_nSelectedWepSlot >= 10) {
						m_nSelectedWepSlot = 0;
						break;
					}
					if (m_weapons[m_nSelectedWepSlot].m_eWeaponType != WEAPONTYPE_UNARMED &&
						m_weapons[m_nSelectedWepSlot].HasWeaponAmmoToBeUsed())
						break;
				}
			}
		} else if (padUsed->CycleWeaponLeftJustDown()) {
			if (TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_ROCKETLAUNCHER &&
				TheCamera.PlayerWeaponMode.Mode != CCam::MODE_CAMERA) {
				for (m_nSelectedWepSlot = m_currentWeapon - 1;;) {
					if (m_nSelectedWepSlot < 0)
						m_nSelectedWepSlot = 9;
					if (m_nSelectedWepSlot == 0)
						break;
					if (m_weapons[m_nSelectedWepSlot].m_eWeaponType != WEAPONTYPE_UNARMED &&
						m_weapons[m_nSelectedWepSlot].HasWeaponAmmoToBeUsed())
						break;
					--m_nSelectedWepSlot;
					if (m_nSelectedWepSlot == 0)
						break;
				}
			}
		}
	}

spentAmmoCheck:
	if ((CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_eWeaponFire != WEAPON_FIRE_MELEE &&
			(!padUsed->GetWeapon() || GetWeapon()->m_eWeaponType != WEAPONTYPE_MINIGUN) &&
			GetWeapon()->m_nAmmoTotal <= 0) ||
		(GetWeapon()->m_eWeaponType == WEAPONTYPE_DETONATOR && GetWeapon()->m_nAmmoTotal > 0)) {
		if (TheCamera.PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON ||
			TheCamera.PlayerWeaponMode.Mode == CCam::MODE_SNIPER ||
			TheCamera.PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER)
			return;

		if (GetWeapon()->m_eWeaponType == WEAPONTYPE_DETONATOR) {
			// the detonator stays as long as a car with a bomb of the player exists
			CVehiclePool *pool = CPools::GetVehiclePool();
			int32 i = pool->GetSize();
			CPed *player = FindPlayerPed();
			bool hasBomb = false;
			while (i--) {
				CVehicle *veh = pool->GetSlot(i);
				if (veh && veh->IsCar() && ((CAutomobile *)veh)->m_pBombRigger == player) {
					hasBomb = true;
					GetWeapon()->m_nAmmoTotal = Min(GetWeapon()->m_nAmmoTotal + 1, 1);
					if (veh->m_pBlowUpEntity == player && veh->m_nBombTimer == 0 && veh->bCanBeDamaged &&
						veh->GetStatus() == STATUS_WRECKED) {
						GetWeapon()->m_nAmmoTotal = 0;
						m_nSelectedWepSlot = 2;
						((CAutomobile *)veh)->m_pBombRigger = nil;
						veh->m_pBlowUpEntity = nil;
						((CAutomobile *)veh)->m_bombType = 0;
					}
				}
			}
			if (!hasBomb && GetWeapon()->m_nAmmoTotal <= 0)
				m_nSelectedWepSlot = 2;
		} else {
			m_nSelectedWepSlot = m_currentWeapon - 1;
		}

		for (;; --m_nSelectedWepSlot) { //! @bug the slot is compared with weapon numbers
			if (m_nSelectedWepSlot < 0) {
				m_nSelectedWepSlot = 0;
				break;
			}
			if (m_nSelectedWepSlot == WEAPONTYPE_BASEBALLBAT && GetWeapon(6).GetWeaponType() == WEAPONTYPE_BASEBALLBAT)
				break;
			if (0 < m_weapons[m_nSelectedWepSlot].m_nAmmoTotal && m_nSelectedWepSlot != WEAPONTYPE_MOLOTOV &&
				m_nSelectedWepSlot != WEAPONTYPE_TEARGAS && m_nSelectedWepSlot != WEAPONTYPE_GRENADE)
				break;
		}
	}

switchDetectDone:
	if (m_attachedTo == nil && m_nSelectedWepSlot != m_currentWeapon && m_nPedState != PED_ATTACK &&
		m_nPedState != PED_AIM_GUN && m_nPedState != PED_FIGHT && !CSpecialFX::bSnapShotActive) {
		RemoveWeaponAnims(m_currentWeapon, -1000.0f);
		MakeChangesForNewWeapon(m_nSelectedWepSlot);
	}
}

void
CPlayerPed::UpdateCameraWeaponModes(CPad *padUsed)
{
	switch (GetWeapon()->m_eWeaponType) {
	case WEAPONTYPE_ROCKETLAUNCHER: TheCamera.SetNewPlayerWeaponMode(CCam::MODE_ROCKETLAUNCHER, 0, 0); break;
	case WEAPONTYPE_SNIPERRIFLE:
	case WEAPONTYPE_LASERSCOPE: TheCamera.SetNewPlayerWeaponMode(CCam::MODE_SNIPER, 0, 0); break;
	case WEAPONTYPE_M4: TheCamera.SetNewPlayerWeaponMode(CCam::MODE_M16_1STPERSON, 0, 0); break;
	case WEAPONTYPE_CAMERA: TheCamera.SetNewPlayerWeaponMode(CCam::MODE_CAMERA, 0, 0); break;
	case WEAPONTYPE_HELICANNON: TheCamera.SetNewPlayerWeaponMode(CCam::MODE_HELICANNON_1STPERSON, 0, 0); break;
	default: TheCamera.ClearPlayerWeaponMode(); break;
	}
}

void
CPlayerPed::MakeChangesForNewWeapon(int32 slot)
{
	if (slot != -1)
		MakeChangesForNewWeapon(m_weapons[slot].m_eWeaponType);
}

void
CPlayerPed::MakeChangesForNewWeapon(eWeaponType weapon)
{
	if (m_nPedState == PED_SNIPER_MODE) {
		RestorePreviousState();
		TheCamera.ClearPlayerWeaponMode();
	}
	SetCurrentWeapon(weapon);
	m_nSelectedWepSlot = m_currentWeapon;
	GetWeapon()->m_nAmmoInClip = MinV<int32>(
		GetWeapon()->m_nAmmoTotal, CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nAmountofAmmunition);
	if (!CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM))
		ClearWeaponTarget();
	// WEAPONTYPE_SNIPERRIFLE? Wut?
	CAnimBlendAssociation *weaponAnim = RslAnimBlendElementGroupGetAssociation(
		(RslElementGroup *)m_rslObject, GetPrimaryFireAnim(CWeaponInfo::GetWeaponInfo(WEAPONTYPE_SNIPERRIFLE)));
	if (weaponAnim) {
		weaponAnim->SetRun();
		weaponAnim->flags |= ASSOC_FADEOUTWHENDONE;
	}
	TheCamera.ClearPlayerWeaponMode();
}

void
CPlayerPed::ProcessAnimGroups()
{
	REPLAY(if (SetAimWalkGroup(this)) return;)
	atan2f(-TheCamera.GetForward().x, TheCamera.GetForward().y);
	float padHeading = atan2f(-CPad::GetPad(0)->GetAnalogueLeftRight(), -(float)CPad::GetPad(0)->GetAnalogueUpDown());
	if (GetWeapon()->m_eWeaponType == 30) {
		if (m_animGroup != 32) {
			m_animGroup = (AssocGroupId)32;
			ReApplyMoveAnims();
		}
	} else if (GetWeapon()->m_eWeaponType == 17 || GetWeapon()->m_eWeaponType == 18 ||
		GetWeapon()->m_eWeaponType == 22 || GetWeapon()->m_eWeaponType == 23 || GetWeapon()->m_eWeaponType == 24 ||
		GetWeapon()->m_eWeaponType == 25 || GetWeapon()->m_eWeaponType == 3 || GetWeapon()->m_eWeaponType == 10 ||
		GetWeapon()->m_eWeaponType == 6 || GetWeapon()->m_eWeaponType == 9) {
		if (m_animGroup != 33) {
			m_animGroup = (AssocGroupId)33;
			ReApplyMoveAnims();
		}
	} else if (GetWeapon()->m_eWeaponType == 11 || GetWeapon()->m_eWeaponType == 31 ||
		GetWeapon()->m_eWeaponType == 33) {
		if (m_animGroup != 37) {
			m_animGroup = (AssocGroupId)37;
			ReApplyMoveAnims();
		}
	} else if (GetWeapon()->IsType2Handed()) {
		if (m_animGroup != 34) {
			m_animGroup = (AssocGroupId)34;
			ReApplyMoveAnims();
		}
	} else {
		if (m_animGroup != 31) {
			m_animGroup = (AssocGroupId)31;
			ReApplyMoveAnims();
		}
	}
}

void
CPlayerPed::ClearWeaponTarget()
{
	if (m_nPedType == PEDTYPE_PLAYER1) {
		SetWeaponLockOnTarget(NULL);
		TheCamera.ClearPlayerWeaponMode();
		CWeaponEffects::ClearCrossHair();
	}
	ClearPointGunAt();
	m_bFreeAim = 0;
	unk_C94 = 0;
}

bool
CPlayerPed::FindWeaponLockOnTarget()
{
	CVector2D distVec;
	CEntity *nextTarget = nil;
	float weaponRange = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_fRange;

	if (m_pPointGunAt) {
		distVec.x = m_pPointGunAt->GetPosition().x - GetPosition().x;
		distVec.y = m_pPointGunAt->GetPosition().y - GetPosition().y;
		if (distVec.Magnitude() <= weaponRange)
			return true;
		SetWeaponLockOnTarget(nil);
		return false;
	}

	nextTarget = nil;
	float lastCloseness = -10000.0f;
	float referenceBeta = CGeneral::GetATanOfXY(GetForward().x, GetForward().y);
	CPedPool *pool = CPools::GetPedPool();
	int32 i = pool->GetSize();
	while (i--) {
		CPed *pedToCheck = pool->GetSlot(i);
		if (pedToCheck && pedToCheck != this && pedToCheck->GetPedState() != PED_DIE &&
			pedToCheck->GetPedState() != PED_DEAD &&
			(!pedToCheck->bInVehicle ||
				(pedToCheck->m_pMyVehicle && pedToCheck->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE)) &&
			(pedToCheck->m_leader != this || pedToCheck->bCanBeTargettedByLeader) &&
			!pedToCheck->bNeverEverTargetThisPed && OurPedCanSeeThisOne(pedToCheck, true) &&
			CanIKReachThisTarget(pedToCheck->GetPosition(), GetWeapon(), true)) {
			EvaluateTarget(pedToCheck, &nextTarget, &lastCloseness, weaponRange, referenceBeta,
				IsThisPedAnAimingPriority(pedToCheck));
		}
	}
	CObject *obj;
	obj = CPools::GetObjectPool()->GetAt(m_nTargettableObjects[0]);
	if (obj && !obj->bHasBeenDamaged && CanIKReachThisTarget(obj->GetPosition(), GetWeapon(), true))
		EvaluateTarget(obj, &nextTarget, &lastCloseness, weaponRange, referenceBeta, true);
	obj = CPools::GetObjectPool()->GetAt(m_nTargettableObjects[1]);
	if (obj && !obj->bHasBeenDamaged && CanIKReachThisTarget(obj->GetPosition(), GetWeapon(), true))
		EvaluateTarget(obj, &nextTarget, &lastCloseness, weaponRange, referenceBeta, true);
	obj = CPools::GetObjectPool()->GetAt(m_nTargettableObjects[2]);
	if (obj && !obj->bHasBeenDamaged && CanIKReachThisTarget(obj->GetPosition(), GetWeapon(), true))
		EvaluateTarget(obj, &nextTarget, &lastCloseness, weaponRange, referenceBeta, true);
	obj = CPools::GetObjectPool()->GetAt(m_nTargettableObjects[3]);
	if (obj && !obj->bHasBeenDamaged && CanIKReachThisTarget(obj->GetPosition(), GetWeapon(), true))
		EvaluateTarget(obj, &nextTarget, &lastCloseness, weaponRange, referenceBeta, true);
	if (nextTarget) {
		SetWeaponLockOnTarget(nextTarget);
		bDontAllowWeaponChange = true;
		SetPointGunAt(nextTarget);
		bool shouldSpeak = true;
		if (nextTarget->IsPed() && ((CPed *)nextTarget)->bNeverEverTargetThisPed)
			shouldSpeak = false;
		if (shouldSpeak && CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_eWeaponFire != WEAPON_FIRE_MELEE)
			Say(SOUND_PED_AIMING);
		return true;
	}
	return false;
}

void
CPlayerPed::RotatePlayerToTrackTarget()
{
	if (CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM) &&
		m_nPedState != PED_FIGHT)
		return;
	float maxAngle = DEGTORAD(25.0f);
	float angleDiff = CGeneral::LimitRadianAngle(m_fRotationCur -
		atan2f(GetPosition().x - m_pPointGunAt->GetPosition().x, m_pPointGunAt->GetPosition().y - GetPosition().y));
	if (angleDiff < -maxAngle) {
		float correction = angleDiff + maxAngle;
		m_fRotationCur -= correction;
		m_fRotationDest -= correction;
	} else if (angleDiff > maxAngle) {
		float correction = angleDiff - maxAngle;
		m_fRotationCur -= correction;
		m_fRotationDest -= correction;
	}
}

bool
CPlayerPed::MovementDisabledBecauseOfTargeting()
{
	if (!CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM) && m_pPointGunAt)
		return true;
	return m_bFreeAim != 0;
}

bool
CPlayerPed::FindNextWeaponLockOnTarget(CEntity *previousTarget, bool lookToLeft)
{
	//! GUESS: unused, inferred from the size of the frame
	CVector distVec;
	CEntity *nextTarget = nil;
	float weaponRange = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_fRange;
	float lastCloseness = -10000.0f;
	nextTarget = nil;
	float referenceBeta = CGeneral::GetATanOfXY(GetForward().x, GetForward().y);
	bool fromLastPosition = false; // name ours
	if (!CGame::nastyGame) {
		if (unk_C94) {
			if (previousTarget == nil) {
				fromLastPosition = true;
				referenceBeta =
					CGeneral::GetATanOfXY(unk_CA0.x - TheCamera.GetPosition().x, unk_CA0.y - TheCamera.GetPosition().y);
			} else {
				referenceBeta = CGeneral::GetATanOfXY(previousTarget->GetPosition().x - TheCamera.GetPosition().x,
					previousTarget->GetPosition().y - TheCamera.GetPosition().y);
			}
		} else {
			referenceBeta = CGeneral::GetATanOfXY(previousTarget->GetPosition().x - TheCamera.GetPosition().x,
				previousTarget->GetPosition().y - TheCamera.GetPosition().y);
		}
	} else {
		referenceBeta = CGeneral::GetATanOfXY(previousTarget->GetPosition().x - TheCamera.GetPosition().x,
			previousTarget->GetPosition().y - TheCamera.GetPosition().y);
	}
	CPedPool *pool = CPools::GetPedPool();
	int32 i = pool->GetSize();
	while (i--) {
		CPed *pedToCheck = pool->GetSlot(i);
		bool notPrevious = pedToCheck != previousTarget;
		if (!CGame::nastyGame && fromLastPosition)
			notPrevious = true;
		if (pedToCheck && pedToCheck != this && notPrevious && pedToCheck->GetPedState() != PED_DIE &&
			pedToCheck->GetPedState() != PED_DEAD &&
			(!pedToCheck->bInVehicle ||
				(pedToCheck->m_pMyVehicle && pedToCheck->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE)) &&
			pedToCheck->m_leader != this && !pedToCheck->bNeverEverTargetThisPed &&
			OurPedCanSeeThisOne(pedToCheck, true) &&
			CanIKReachThisTarget(pedToCheck->GetPosition(), GetWeapon(), true)) {
			EvaluateNeighbouringTarget(pedToCheck, &nextTarget, &lastCloseness, weaponRange, referenceBeta, lookToLeft,
				IsThisPedAnAimingPriority(pedToCheck));
		}
	}
	CObject *obj;
	obj = CPools::GetObjectPool()->GetAt(m_nTargettableObjects[0]);
	if (obj && !obj->bHasBeenDamaged && CanIKReachThisTarget(obj->GetPosition(), GetWeapon(), true))
		EvaluateNeighbouringTarget(obj, &nextTarget, &lastCloseness, weaponRange, referenceBeta, lookToLeft, true);
	obj = CPools::GetObjectPool()->GetAt(m_nTargettableObjects[1]);
	if (obj && !obj->bHasBeenDamaged && CanIKReachThisTarget(obj->GetPosition(), GetWeapon(), true))
		EvaluateNeighbouringTarget(obj, &nextTarget, &lastCloseness, weaponRange, referenceBeta, lookToLeft, true);
	obj = CPools::GetObjectPool()->GetAt(m_nTargettableObjects[2]);
	if (obj && !obj->bHasBeenDamaged && CanIKReachThisTarget(obj->GetPosition(), GetWeapon(), true))
		EvaluateNeighbouringTarget(obj, &nextTarget, &lastCloseness, weaponRange, referenceBeta, lookToLeft, true);
	obj = CPools::GetObjectPool()->GetAt(m_nTargettableObjects[3]);
	if (obj && !obj->bHasBeenDamaged && CanIKReachThisTarget(obj->GetPosition(), GetWeapon(), true))
		EvaluateNeighbouringTarget(obj, &nextTarget, &lastCloseness, weaponRange, referenceBeta, lookToLeft, true);
	if (nextTarget) {
		SetWeaponLockOnTarget(nextTarget);
		bDontAllowWeaponChange = true;
		SetPointGunAt(nextTarget);
		return true;
	}
	return false;
}

void
CPlayerPed::EvaluateTarget(
	CEntity *candidate, CEntity **targetPtr, float *lastCloseness, float distLimit, float angleOffset, bool priority)
{
	CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType); // not used
	CVector2D distVec(candidate->GetPosition().x - GetPosition().x, candidate->GetPosition().y - GetPosition().y);
	float dist = distVec.Magnitude();
	if (dist <= distLimit) {
		bool visible = !DoesTargetHaveToBeBroken(candidate->GetPosition(), GetWeapon());
		if (visible) {
			float closeness = -dist;
			float angleBetweenUs = CGeneral::GetATanOfXY(
				candidate->GetPosition().x - GetPosition().x, candidate->GetPosition().y - GetPosition().y);
			closeness -= 5.0f * Abs(CGeneral::LimitRadianAngle(angleBetweenUs - angleOffset));
			if (priority)
				closeness += 30.0f;
			if (candidate->GetIsOnScreen())
				closeness += 15.0f;
			if (candidate->IsPed() && ((CPed *)candidate)->CharCreatedBy == MISSION_CHAR)
				closeness += 40.0f;
			if (closeness > *lastCloseness) {
				*targetPtr = candidate;
				*lastCloseness = closeness;
			}
		}
	}
}

void
CPlayerPed::EvaluateNeighbouringTarget(CEntity *candidate, CEntity **targetPtr, float *lastCloseness, float distLimit,
	float angleOffset, bool lookToLeft, bool priority)
{
	CVector2D distVec(candidate->GetPosition().x - GetPosition().x, candidate->GetPosition().y - GetPosition().y);
	if (distVec.Magnitude() <= distLimit) {
		if (!DoesTargetHaveToBeBroken(candidate->GetPosition(), GetWeapon())) {
			float angleBetweenUs = CGeneral::GetATanOfXY(candidate->GetPosition().x - TheCamera.GetPosition().x,
				candidate->GetPosition().y - TheCamera.GetPosition().y);
			angleBetweenUs = CGeneral::LimitRadianAngle(angleBetweenUs - angleOffset);
			if (Abs(angleBetweenUs) < DEGTORAD(50.0f)) {
				float closeness;
				if (lookToLeft) {
					if (angleBetweenUs <= 0.0f)
						closeness = -100000.0f;
					else
						closeness = -Abs(angleBetweenUs);
				} else {
					if (angleBetweenUs >= 0.0f)
						closeness = -100000.0f;
					else
						closeness = -Abs(angleBetweenUs);
				}
				if (closeness > *lastCloseness) {
					*targetPtr = candidate;
					*lastCloseness = closeness;
				}
			}
		}
	}
}

bool
CPlayerPed::IsThisPedAnAimingPriority(CPed *suspect)
{
	if (!suspect->bIsPlayerFriend)
		return true;
	if (suspect->m_pPointGunAt == this)
		return true;
	switch (suspect->m_objective) {
	case OBJECTIVE_KILL_CHAR_ON_FOOT:
	case OBJECTIVE_KILL_CHAR_ANY_MEANS:
		if (suspect->m_pedInObjective == this)
			return true;
		break;
	default: break;
	}
	return suspect->m_nPedState == PED_ABSEIL;
}

void
CPlayerPed::SetWantedLevel(int32 level)
{
	m_Wanted.SetWantedLevel(level);
}

void
CPlayerPed::SetWantedLevelNoDrop(int32 level)
{
	m_Wanted.SetWantedLevelNoDrop(level);
}

void
CPlayerPed::RunningLand(CPad *padUsed)
{
	CAnimBlendAssociation *landAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FALL_LAND);
	if (landAssoc && landAssoc->currentTime == 0.0f && m_fMoveSpeed > 1.5f && padUsed &&
		(padUsed->GetPedWalkLeftRight() != 0.0f || padUsed->GetPedWalkUpDown() != 0.0f)) {
		landAssoc->blendDelta = -1000.0f;
		landAssoc->flags |= ASSOC_DELETEFADEDOUT;
		CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_JUMP_LAND)
			->SetFinishCallback(FinishJumpCB, this);
		if (m_nPedState == PED_JUMP)
			RestorePreviousState();
	}
}

void
CPlayerPed::MakeObjectTargettable(int32 handle)
{
	if (!CPools::GetObjectPool()->GetAt(m_nTargettableObjects[0]))
		m_nTargettableObjects[0] = handle;
	else if (!CPools::GetObjectPool()->GetAt(m_nTargettableObjects[1]))
		m_nTargettableObjects[1] = handle;
	else if (!CPools::GetObjectPool()->GetAt(m_nTargettableObjects[2]))
		m_nTargettableObjects[2] = handle;
	else if (!CPools::GetObjectPool()->GetAt(m_nTargettableObjects[3]))
		m_nTargettableObjects[3] = handle;
}

bool
CPlayerPed::DoesTargetHaveToBeBroken(CVector target, CWeapon *weaponUsed)
{
	if (m_bFreeAim)
		return false;
	CVector distVec = target - GetPosition();
	if (distVec.Magnitude() > CWeaponInfo::GetWeaponInfo(weaponUsed->m_eWeaponType)->m_fRange)
		return true;
	return false;
}

bool
CPlayerPed::CanIKReachThisTarget(CVector target, CWeapon *weapon, bool zRotImportant)
{
	if (zRotImportant) {
		float angle = CGeneral::LimitRadianAngle(
			CGeneral::GetRadianAngleBetweenPoints(target.x, target.y, GetPosition().x, GetPosition().y) -
			m_fRotationCur);
		if (!CWeaponInfo::GetWeaponInfo(weapon->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM) &&
			Abs(angle) > HALFPI)
			return false;
	}
	if (!CWeaponInfo::GetWeaponInfo(weapon->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM)) {
		float dist = Sqrt(SQR(target.x - GetMatrix().px) + SQR(target.y - GetMatrix().py));
		bool tooHigh = Abs(target.z - GetMatrix().pz) > dist;
		if (tooHigh)
			return false;
	}
	return true;
}

void
CPlayerPed::KeepAreaAroundPlayerClear()
{
	int i;

	BuildPedLists();
	for (i = 0; i < m_numNearPeds; ++i) {
		if (m_nearPeds[i]->CharCreatedBy == RANDOM_CHAR && m_nearPeds[i]->GetPedState() != PED_DRIVING &&
			m_nearPeds[i]->GetPedState() != PED_DEAD && m_nearPeds[i]->GetPedState() != PED_DIE) {
			if (m_nearPeds[i]->GetIsOnScreen()) {
				if (m_nearPeds[i]->m_objective != OBJECTIVE_NONE) {
					if (m_nearPeds[i]->GetPedState() == PED_CARJACK || m_nearPeds[i]->GetPedState() == PED_ENTER_CAR)
						m_nearPeds[i]->QuitEnteringCar();
					m_nearPeds[i]->ClearObjective();
				} else {
					m_nearPeds[i]->SetFlee(this, 5000);
					m_nearPeds[i]->bUsePedNodeSeek = true;
					m_nearPeds[i]->m_pNextPathNode = nil;
					m_nearPeds[i]->SetMoveState(PEDMOVE_WALK);
				}
			} else {
				m_nearPeds[i]->FlagToDestroyWhenNextProcessed();
			}
		}
	}
	CVector distVec;
	CVector playerPos;
	CEntity *vehicles[8];
	int16 lastVehicle;
	if (bInVehicle && m_pMyVehicle)
		playerPos = m_pMyVehicle->GetPosition();
	else
		playerPos = GetPosition();
	CWorld::FindObjectsInRange(CVector(GetPosition()), CHECK_NEARBY_THINGS_MAX_DIST, true, &lastVehicle, 6, vehicles,
		false, true, false, false, false);
	for (i = 0; i < lastVehicle; i++) {
		CVehicle *veh = (CVehicle *)vehicles[i];
		if (veh->VehicleCreatedBy != MISSION_VEHICLE && veh->GetStatus() != STATUS_PLAYER && veh->GetStatus() != 13) {
			distVec = veh->GetPosition() - playerPos;
			if (distVec.MagnitudeSqr() > 25.0f) {
				veh->AutoPilot.m_nTempAction = TEMPACT_WAIT;
				veh->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 5000;
			} else {
				if (veh->GetForward().x * (playerPos.x - veh->GetPosition().x) +
						veh->GetForward().y * (playerPos.y - veh->GetPosition().y) >
					0.0f) {
					veh->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
					veh->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
				} else {
					veh->AutoPilot.m_nTempAction = TEMPACT_GOFORWARD;
					veh->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
				}
			}
			CCarCtrl::PossiblyRemoveVehicle(veh);
		}
	}
}

CPlayerInfo *
CPlayerPed::GetPlayerInfoForThisPlayerPed()
{
	if (CWorld::Players[0].m_pPed == this)
		return &CWorld::Players[0];
	return NULL;
}

void
CPlayerPed::DoStuffToGoOnFire()
{
	if (m_nPedState == PED_SNIPER_MODE)
		TheCamera.ClearPlayerWeaponMode();
}

void
CPlayerPed::AnnoyPlayerPed(bool annoyedByPassingEntity)
{
	if (m_pedStats->m_temper < 52) {
		m_pedStats->m_temper++;
	} else if (annoyedByPassingEntity && m_pedStats->m_temper < 55) {
		m_pedStats->m_temper++;
	} else if (annoyedByPassingEntity) {
		m_pedStats->m_temper = 46;
	}
}

void
CPlayerPed::ClearAdrenaline()
{
	if (m_bAdrenalineActive && m_nAdrenalineTime != 0) {
		m_nAdrenalineTime = 0;
		CTimer::SetTimeScale(1.0f);
	}
}

void
CPlayerPed::FindNewAttackPoints()
{
	CEntity *entities[6];
	CVector attackerPos, dirTowardsUs, entAttackPoint;
	//! GUESS: unused, inferred from the size of the frame
	CRect rect; // unused
	int16 numEnts;
	int16 i;

	for (i = 0; i < 6; i++) {
		CPed *safeNeighbour = m_pPedAtSafePos[i];
		if (safeNeighbour) {
			if (safeNeighbour->GetPedState() == PED_DEAD || safeNeighbour->m_pedInObjective != this) {
				m_vecSafePos[i].x = 0.0f;
				m_vecSafePos[i].y = 0.0f;
				m_vecSafePos[i].z = 0.0f;
				m_pPedAtSafePos[i] = nil;
			}
		} else {
			m_vecSafePos[i].x = 0.0f;
			m_vecSafePos[i].y = 0.0f;
			m_vecSafePos[i].z = 0.0f;
		}
	}
	CWorld::FindObjectsInRange(
		CVector(GetPosition()), 18.0f, true, &numEnts, 6, entities, true, false, false, true, false);
	for (i = 0; i < numEnts; ++i) {
		CEntity *ent = entities[i];
		if ((!ent->IsObject() || ((CObject *)ent)->m_nSpecialCollisionResponseCases == COLLRESPONSE_FENCEPART) &&
			!IsTreeModel(ent->GetModelIndex()))
			continue;
		int16 mi = ent->GetModelIndex();
		CVector2D attackMult; // x: right, y: forward
		if (mi == gpModelIndices->MI_TRAFFICLIGHTS) {
			attackMult.x = 2.957f;
			attackMult.y = 0.147f;
		} else if (mi == gpModelIndices->MI_SINGLESTREETLIGHTS1) {
			attackMult.x = 0.744f;
			attackMult.y = 0.0f;
		} else if (mi == gpModelIndices->MI_SINGLESTREETLIGHTS2) {
			attackMult.x = 0.043f;
			attackMult.y = 0.0f;
		} else if (mi == gpModelIndices->MI_SINGLESTREETLIGHTS3) {
			attackMult.x = 1.143f;
			attackMult.y = 0.145f;
		} else if (mi == gpModelIndices->MI_DOUBLESTREETLIGHTS) {
			attackMult.x = 0.744f;
			attackMult.y = 0.0f;
		} else if (mi == gpModelIndices->MI_LAMPPOST1) {
			attackMult.x = 0.744f;
			attackMult.y = 0.0f;
		} else if (mi == gpModelIndices->MI_TRAFFICLIGHT01) {
			attackMult.x = 2.957f;
			attackMult.y = 0.147f;
		} else if (mi == gpModelIndices->MI_LITTLEHA_POLICE) {
			attackMult.x = 0.0f;
			attackMult.y = 0.0f;
		} else if (mi == gpModelIndices->MI_PARKBENCH) {
			attackMult.x = 0.0f;
			attackMult.y = 0.0f;
		} else if (IsTreeModel(mi)) {
			attackMult.x = 0.0f;
			attackMult.y = 0.0f;
		} else
			continue;

		entAttackPoint = ent->GetPosition();
		entAttackPoint.x += attackMult.y * ent->GetForward().x + attackMult.x * ent->GetRight().x;
		entAttackPoint.y += attackMult.y * ent->GetForward().y + attackMult.x * ent->GetRight().y;
		attackerPos = GetPosition() - entAttackPoint; // for now it's dist, not attackerPos
		dirTowardsUs = attackerPos;
		dirTowardsUs.Normalise();
		dirTowardsUs *= 2.0f;
		attackerPos = entAttackPoint - dirTowardsUs; // to make cop farther from us
		CPedPlacement::FindZCoorForPed(&attackerPos, false);
		if (CPedPlacement::IsPositionClearForPed(attackerPos))
			m_vecSafePos[i] = attackerPos;
	}
}

void
CPlayerPed::UpdateMeleeAttackers()
{
	CVector attackCoord;
	if (((CTimer::GetFrameCounter() + m_randomSeed + 7) & 3) == 0) {
		GetMeleeAttackCoords(attackCoord, m_nAttackDirToCheck, 2.0f);
		// Check if there is any vehicle/building inbetween us and m_nAttackDirToCheck. Peds will be able to attack us
		// from those available directions.
		if (!CWorld::GetIsLineOfSightClear(GetPosition(), attackCoord, true, true, false, true, false, false, false) ||
			CWorld::TestSphereAgainstWorld(
				attackCoord, 0.4f, m_pMeleeList[m_nAttackDirToCheck], true, true, false, true, false, false)) {
			m_pMeleeList[m_nAttackDirToCheck] = this; // slot not available. useful for m_bNoPosForMeleeAttack
		} else {
			if (m_pMeleeList[m_nAttackDirToCheck] == this)
				m_pMeleeList[m_nAttackDirToCheck] = nil; // mark it as available
		}
		m_nAttackDirToCheck++;
		if (m_nAttackDirToCheck >= 6)
			m_nAttackDirToCheck = 0;
	}
	// 6 directions
	for (int16 i = 0; i < 6; i++) {
		CPed *victim = m_pMeleeList[i];
		if (victim && victim != this) {
			if (victim->GetPedState() == PED_DEAD || victim->m_pedInObjective != this) {
				m_pMeleeList[i] = nil;
			} else if (victim->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT ||
				victim->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS ||
				victim->m_objective == OBJECTIVE_KILL_CHAR_ON_BOAT) {
				GetMeleeAttackCoords(attackCoord, i, 2.0f);
				if ((attackCoord - GetPosition()).MagnitudeSqr() > 12.25f)
					m_pMeleeList[i] = nil;
			} else {
				m_pMeleeList[i] = nil;
			}
		}
	}
	if (m_pMeleeList[0] == this && m_pMeleeList[1] == this && m_pMeleeList[2] == this && m_pMeleeList[4] == this &&
		m_pMeleeList[5] == this)
		m_bNoPosForMeleeAttack = true;
	else
		m_bNoPosForMeleeAttack = false;
}

void
CPlayerPed::GetMeleeAttackCoords(CVector &coords, int8 dir, float dist)
{
	coords = GetPosition();
	switch (dir) {
	case 0: coords.y += dist; break;
	case 1:
		coords.x += dist * 0.8660254f;
		coords.y += dist * 0.5f;
		break;
	case 2:
		coords.x += dist * 0.8660254f;
		coords.y -= dist * 0.5f;
		break;
	case 3: coords.y -= dist; break;
	case 4:
		coords.x -= dist * 0.8660254f;
		coords.y -= dist * 0.5f;
		break;
	case 5:
		coords.x -= dist * 0.8660254f;
		coords.y += dist * 0.5f;
		break;
	default: break;
	}
}

void
CPlayerPed::RemovePedFromMeleeList(CPed *ped)
{
	for (int16 i = 0; i < 6; i++) {
		if (m_pMeleeList[i] == ped) {
			m_pMeleeList[i] = NULL;
			ped->m_attackTimer = 0;
			return;
		}
	}
}

void
CPlayerPed::SetNearbyPedsToInteractWithPlayer()
{
	if (CGame::noProstitutes)
		return;
	for (int i = 0; i < m_numNearPeds; i++) {
		CPed *nearPed = m_nearPeds[i];
		if (nearPed && nearPed->m_objectiveTimer < CTimer::GetTimeInMilliseconds() &&
			!CTheScripts::IsPlayerOnAMission()) {
			int mi = nearPed->GetModelIndex();
			if (CPopulation::CanSolicitPlayerOnFoot(mi)) {
				CVector distToMe = nearPed->GetPosition() - GetPosition();
				CVector dirToMe = GetPosition() - nearPed->GetPosition();
				const CVector &nearForward = nearPed->GetForward();
				const CVector &ourForward = GetForward();
				dirToMe.Normalise();
				float facing = DotProduct(nearForward, ourForward);
				if (DotProduct(dirToMe, nearForward) > 0.707f && facing < -0.707f && distToMe.MagnitudeSqr() < 9.0f &&
					nearPed->m_objective == OBJECTIVE_NONE) {
					nearPed->SetObjective(OBJECTIVE_SOLICIT_FOOT, this);
					nearPed->m_objectiveTimer = CTimer::GetTimeInMilliseconds() + 10000;
					nearPed->Say(SOUND_PED_SOLICIT);
				}
			} else if (CPopulation::CanSolicitPlayerInCar(mi)) {
				if (bInVehicle && m_pMyVehicle && m_pMyVehicle->IsVehicleNormal() &&
					m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR) {
					CVector distToVeh = nearPed->GetPosition() - m_pMyVehicle->GetPosition();
					if (distToVeh.MagnitudeSqr() < 25.0f && m_pMyVehicle->IsRoomForPedToLeaveCar(CAR_DOOR_LF, NULL) &&
						nearPed->m_objective == OBJECTIVE_NONE)
						nearPed->SetObjective(OBJECTIVE_SOLICIT_VEHICLE, m_pMyVehicle);
				}
			}
		}
	}
}

bool
CPlayerPed::HasQuadDamage() const
{
	return m_bQuadDamage & 1;
}

void
CPlayerPed::GiveCarHandling(uint32 type)
{
}

CVector
CPlayerPed::GetInitialFreeAimPosition() const
{
	CPlayerPed *ped = (CPlayerPed *)this; // CPlaceable has no const accessors yet
	CVector pos;
	CWeaponInfo *info = CWeaponInfo::GetWeaponInfo(m_weapons[m_currentWeapon].m_eWeaponType);

	if (m_pPointGunAt == NULL) {
		ped->GetPedBoneWorldPosition(pos, PED_HANDR);
		pos = pos + info->m_fRange * ped->GetForward();
		return pos;
	}

	CVector forward = ped->GetForward();
	CVector dir = m_pPointGunAt->GetPosition() - ped->GetPosition();
	forward.Normalise();
	dir.Normalise();
	float dot = DotProduct(forward, dir);
	acosf(dot); // not used

	CMatrix invPlayer;
	Invert(ped->GetMatrix(), invPlayer);

	if (dot >= Cos(DEGTORAD(110.0f))) {
		CMatrix unused; //! GUESS: unused, inferred from the size of the frame
		pos = invPlayer * m_pPointGunAt->GetPosition();
		pos.Normalise();
		pos = pos * 15.0f;
		pos = ped->GetMatrix() * pos;
	} else {
		dir = ped->GetForward() * 15.0f;
		CMatrix rotation;
		rotation.SetTranslate(0.0f, 0.0f, 0.0f);
		CVector local = invPlayer * m_pPointGunAt->GetPosition();
		float angle;
		if (local.x < 0.0f)
			angle = 105.0f;
		else
			angle = -105.0f;
		rotation.SetRotateZ(DEGTORAD(angle));
		dir = rotation * dir;
		dir += ped->GetPosition();
		dir.z = m_pPointGunAt->GetPosition().z;
		pos = dir;
	}
	return pos;
}

void
CPlayerPed::Render()
{
	CPed::Render();
}
