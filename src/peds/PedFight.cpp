// PedFight.cpp. Follows Vice City, adapted to the LCS code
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

// variables of this file (read through $gp); the names of the fight constants are ours
float gfFightGroundRange = 1.2f; // 0x3D4B08
float gfFightRange = 2.0f; // 0x3D4B0C
float gfFightMaxRange = 3.5f; // 0x3D4B10
FightMove *tFightMoves = NULL; // 0x3D4B14, filled from the level data
uint16 nPlayerInComboMove = 0; // 0x3D4B18
float particleRightLen = 0.05f; // 0x3D4B20, static of FightHitPed in the original (names as in reVC)
float particleUpLen = 0.05f; // 0x3D4B24
extern const CVector aFightStrikeOffset[]; // 0x410110, by hit level, name ours
PedOnGroundState CheckForPedsOnGroundToAttack(CPed *attacker, CPhysical **pedOnGround);

int32
GetPedState(CPhysical *ped) // 0x1BA200
{
	if (ped->IsPed())
		return ((CPed *)ped)->m_nPedState;
	PC_ONLY(return 0;) //! @bug no value for others
}

PedOnGroundState
CheckForPedsOnGroundToAttack(CPed *attacker, CPhysical **pedOnGround)
{
	if (!CGame::nastyGame)
		return NO_PED;

	bool foundDead = false;
	bool foundOnTheFloor = false;
	bool foundBelow = false;
	bool headAbove;
	CPed *pedOnTheFloor = nil;
	CPed *deadPed = nil;
	CPed *pedBelow = nil;

	for (uint8 i = 0; i < attacker->m_numNearPeds; i++) {
		CPed *ped = attacker->m_nearPeds[i];
		CVector posDifference = ped->GetPosition() - attacker->GetPosition();
		float distance = posDifference.Magnitude();
		if (distance < 2.0f) {
			float angleToFace = CGeneral::LimitRadianAngle(CGeneral::GetRadianAngleBetweenPoints(
				ped->GetPosition().x, ped->GetPosition().y, attacker->GetPosition().x, attacker->GetPosition().y));
			attacker->m_fRotationCur = CGeneral::LimitRadianAngle(attacker->m_fRotationCur);
			float angleDiff = Abs(angleToFace - attacker->m_fRotationCur);
			if (angleDiff > PI)
				angleDiff = TWOPI - angleDiff;

			int32 state = ::GetPedState(ped);
			if (state == PED_FALL || state == PED_GETUP || state == PED_DIE || state == PED_DEAD) {
				if (distance < 2.0f && angleDiff < DEGTORAD(65.0f)) {
					if (state == PED_DEAD) {
						foundDead = true;
						if (!deadPed)
							deadPed = ped;
					} else {
						if (ped->IsPed())
							headAbove = ped->IsPedHeadAbovePos(-0.6f) != 0;
						if (!headAbove) {
							foundOnTheFloor = true;
							if (!pedOnTheFloor)
								pedOnTheFloor = ped;
						}
					}
				}
			} else if ((distance < 0.8f && angleDiff < DEGTORAD(75.0f)) ||
				(distance < 1.3f && angleDiff < DEGTORAD(55.0f)) || (distance < 1.7f && angleDiff < DEGTORAD(35.0f)) ||
				(distance < 2.0f && angleDiff < DEGTORAD(30.0f))) {
				if (pedOnGround)
					*pedOnGround = ped;
				return PED_IN_FRONT_OF_ATTACKER;
			} else if (angleDiff < DEGTORAD(75.0f)) {
				foundBelow = true;
				if (!pedBelow)
					pedBelow = ped;
			}
		}
	}

	if (foundOnTheFloor) {
		if (pedOnGround)
			*pedOnGround = pedOnTheFloor;
		return PED_ON_THE_FLOOR;
	}
	if (foundDead) {
		if (pedOnGround)
			*pedOnGround = deadPed;
		return PED_DEAD_ON_THE_FLOOR;
	}
	if (foundBelow) {
		if (pedOnGround)
			*pedOnGround = pedBelow;
		return PED_IN_FRONT_OF_ATTACKER;
	}
	return NO_PED;
}

void
CPed::SetPointGunAt(CEntity *to)
{
	CWeaponInfo *curWeapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	if (curWeapon->m_eWeaponFire == WEAPON_FIRE_MELEE)
		return;
	if (to) {
		SetLookFlag(to, true, true);
		SetAimFlag(to);
		SetLookTimer(INT32_MAX);
	}
	if (m_nPedState == PED_AIM_GUN || (bIsDucking && !IsPlayer()) || m_nWaitState == WAITSTATE_PLAYANIM_DUCK)
		return;
	if (m_nPedState != PED_ATTACK)
		SetStoredState();
	SetPedState(PED_AIM_GUN);
	bIsPointingGunAt = true;
	SetMoveState(PEDMOVE_STILL);
	CAnimBlendAssociation *aimAssoc;
	if (!curWeapon->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM)) {
		AnimationId moveAnims[] = { ANIM_STD_RUNFAST, ANIM_STD_RUNSTOP1, ANIM_STD_RUNSTOP2 };
		for (int i = 0; i < 3; i++) {
			aimAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, moveAnims[i]);
			if (aimAssoc) {
				aimAssoc->blendDelta = -15.0f;
				aimAssoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
	}
	if (bCrouchWhenShooting && bIsDucking && GetCrouchFireAnim(curWeapon)) {
		aimAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetCrouchFireAnim(curWeapon));
	} else {
		aimAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_WEAPON_FIRE);
	}
	if (!aimAssoc || aimAssoc->blendDelta < 0.0f) {
		if (bCrouchWhenShooting && bIsDucking && GetCrouchFireAnim(curWeapon)) {
			aimAssoc = CAnimManager::BlendAnimation(
				(RslElementGroup *)m_rslObject, curWeapon->GetAnimToPlay(), GetCrouchFireAnim(curWeapon), 4.0f);
		} else {
			aimAssoc = CAnimManager::AddAnimation(
				(RslElementGroup *)m_rslObject, curWeapon->GetAnimToPlay(), ANIM_WEAPON_FIRE);
		}
		aimAssoc->blendAmount = 0.0f;
		aimAssoc->blendDelta = 8.0f;
	}
	if (to && !IsPlayer())
		Say(SOUND_PED_ATTACK);
}

void
CPed::PointGunAt()
{
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	if (weaponInfo->m_eWeaponFire == WEAPON_FIRE_MELEE)
		return;
	CAnimBlendAssociation *weaponAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_WEAPON_FIRE);
	float animLoopStart = weaponInfo->m_fAnimLoopStart;
	if (!weaponAssoc || weaponAssoc->blendDelta < 0.0f) {
		if (GetCrouchFireAnim(weaponInfo)) {
			weaponAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetCrouchFireAnim(weaponInfo));
			animLoopStart = weaponInfo->m_fAnim2LoopStart;
		}
	}
	if (weaponAssoc && weaponAssoc->currentTime > animLoopStart * 0.4f) {
		weaponAssoc->SetCurrentTime(animLoopStart);
		weaponAssoc->flags &= ~ASSOC_RUNNING;
		if (bIsDucking)
			m_pedIK.ClearFlag(CPedIK::AIMS_WITH_ARM);
		if (CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM))
			m_pedIK.SetFlag(CPedIK::AIMS_WITH_ARM);
		else
			m_pedIK.ClearFlag(CPedIK::AIMS_WITH_ARM);
	}
}

void
CPed::ClearPointGunAt()
{
	CAnimBlendAssociation *animAssoc;
	CWeaponInfo *weaponInfo;
	if (bIsAimingGun)
		ClearLookFlag();
	ClearAimFlag();
	bIsPointingGunAt = false;
	if (m_nPedState == PED_AIM_GUN || m_nPedState == PED_ATTACK) {
		SetPedState(PED_IDLE);
		RestorePreviousState();
	}
	weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_WEAPON_FIRE);
	if (!animAssoc || animAssoc->blendDelta < 0.0f) {
		if (weaponInfo && GetCrouchFireAnim(weaponInfo)) {
			animAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetCrouchFireAnim(weaponInfo));
		}
	}
	if (animAssoc) {
		animAssoc->blendDelta = -4.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
}

inline bool
IsShootThrough(uint8 surf)
{
	return surf == SURFACE_TRANSPARENT_CLOTH || surf == SURFACE_METAL_CHAIN_FENCE ||
		surf == SURFACE_TRANSPARENT_STONE || surf == SURFACE_SCAFFOLD_POLE;
} // the same in CollisionVu.cpp
void
CPed::SetAttack(CEntity *victim)
{
	CPed *victimPed = nil;
	CWeaponInfo *curWeapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	CAnimBlendAssociation *animAssoc;
	if (victim && victim->IsPed())
		victimPed = (CPed *)victim;
	if (CTimer::GetTimeInMilliseconds() < m_attackTimer || m_nWaitState == WAITSTATE_SURPRISE ||
		(bIsDucking && !bCrouchWhenShooting))
		return;
	if (victim) {
		CVector dist = GetPosition() - victim->GetPosition();
		if (dist.Magnitude2D() < 1.6f && Abs(dist.z) > 3.0f)
			return;
	}
	if ((GetReloadAnim(curWeapon) &&
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetReloadAnim(curWeapon))) ||
		(GetCrouchReloadAnim(curWeapon) &&
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetCrouchReloadAnim(curWeapon)))) {
		if (!IsPlayer() || m_nPedState != PED_ATTACK || ((CPlayerPed *)this)->m_bHaveTargetSelected)
			bIsAttacking = false;
		else
			bIsAttacking = true;
		return;
	}
	if (GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED || GetWeapon()->m_eWeaponType == WEAPONTYPE_BRASSKNUCKLE ||
		curWeapon->IsFlagSet(WEAPONFLAG_FIGHTMODE)) {
		if (!IsPlayer() &&
			(m_nPedState == PED_FIGHT || (m_nMoveState == PEDMOVE_NONE || m_nMoveState == PEDMOVE_STILL) ||
				(m_pedStats->m_flags & STAT_SHOPPING_BAGS) || !GetMeleeStartAnim(curWeapon)))
			StartFightAttack(CGeneral::GetRandomNumber());
		else {
			if (GetMeleeStartAnim(curWeapon) && m_nPedState != PED_ATTACK) {
				SetPedState(PED_ATTACK);
				bIsAttacking = false;
				animAssoc = CAnimManager::BlendAnimation(
					(RslElementGroup *)m_rslObject, curWeapon->GetAnimToPlay(), GetMeleeStartAnim(curWeapon), 8.0f);
				animAssoc->SetRun();
				if (animAssoc->currentTime == animAssoc->hierarchy->totalLength)
					animAssoc->SetCurrentTime(0.0f);
				animAssoc->SetFinishCallback(FinishedAttackCB, this);
			}
		}
		return;
	}
	if (GetMeleeStartAnim(curWeapon) &&
		((IsPlayer() && ((CPlayerPed *)this)->m_fMoveSpeed >= 1.0f) || m_nMoveState == PEDMOVE_WALK ||
			m_nMoveState == PEDMOVE_RUN)) {
		if (m_nPedState != PED_ATTACK) {
			SetPedState(PED_ATTACK);
			bIsAttacking = false;
			animAssoc = CAnimManager::BlendAnimation(
				(RslElementGroup *)m_rslObject, curWeapon->GetAnimToPlay(), GetMeleeStartAnim(curWeapon), 8.0f);
			animAssoc->SetRun();
			if (animAssoc->currentTime == animAssoc->hierarchy->totalLength)
				animAssoc->SetCurrentTime(0.0f);
			animAssoc->SetFinishCallback(FinishedAttackCB, this);
		}
		return;
	}
	if (m_pSeekTarget)
		m_pSeekTarget->CleanUpOldReference(&m_pSeekTarget);
	m_pSeekTarget = victim;
	if (m_pSeekTarget)
		m_pSeekTarget->RegisterReference(&m_pSeekTarget);
	if (curWeapon->IsFlagSet(WEAPONFLAG_CANAIM) && curWeapon->m_eWeaponFire != WEAPON_FIRE_MELEE) {
		CVector aimPos;
		aimPos = GetForward() * 0.2f + GetRight() * 0.1f + GetPosition();
		aimPos += GetUp() * 0.35f;
		CEntity *obstacle = CWorld::TestSphereAgainstWorld(aimPos, 0.2f, nil, true, false, false, true, false, false);
		if (obstacle && !IsShootThrough(gaTempSphereColPoints[0].surfaceB.type)) {
			if (!IsPlayer()) {
				bObstacleShowedUpDuringKillObjective = true;
				m_shootTimer = 0;
				SetAttackTimer(nCloseBlockedLosWaitTime);
				m_shotTime = CTimer::GetTimeInMilliseconds();
			}
			return;
		}
		m_pLookTarget = victim;
		if (victim) {
			m_pLookTarget->RegisterReference(&m_pLookTarget);
			m_pSeekTarget->RegisterReference(&m_pSeekTarget);
		}
		if (m_pLookTarget)
			SetAimFlag(m_pLookTarget);
		else if (curWeapon->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM))
			SetAimFlag(m_fRotationCur);
		else if (this == FindPlayerPed() && TheCamera.Cams[0].Using3rdPersonMouseCam()) {
			SetAimFlag(m_fRotationCur);
			((CPlayerPed *)this)->m_fFPSMoveHeading = TheCamera.Find3rdPersonQuickAimPitch();
		}
	}
	if (m_nPedState == PED_ATTACK) {
		bIsAttacking = true;
		return;
	}
	if (IsPlayer())
		CPad::GetPad(0)->ResetAverageWeapon();
	else if (victimPed && !victimPed->IsPedInControl()) {
		if (GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT && victimPed->m_nPedState == PED_GETUP)
			SetWaitState(WAITSTATE_SURPRISE, nil);
		SetLookFlag(victim, true, true);
		SetLookTimer(100);
		return;
	}
	uint8 pointBlankStatus;
	if ((curWeapon->m_eWeaponFire == WEAPON_FIRE_INSTANT_HIT ||
			GetWeapon()->m_eWeaponType == WEAPONTYPE_FLAMETHROWER) &&
		TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON &&
		TheCamera.PlayerWeaponMode.Mode != CCam::MODE_M16_1STPERSON_RUNABOUT &&
		TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER &&
		TheCamera.PlayerWeaponMode.Mode != CCam::MODE_SNIPER_RUNABOUT &&
		TheCamera.PlayerWeaponMode.Mode != CCam::MODE_CAMERA &&
		TheCamera.PlayerWeaponMode.Mode != CCam::MODE_HELICANNON_1STPERSON &&
		(!IsPlayer() || (IsPlayer() && !((CPlayerPed *)this)->m_bFreeAim)) &&
		(pointBlankStatus = CheckForPointBlankPeds(victimPed, IsPlayer())) != NO_POINT_BLANK_PED) {
		ClearAimFlag();
		if (pointBlankStatus == POINT_BLANK_FOR_WANTED_PED || (!victimPed && (IsPlayer() || !m_carInObjective)))
			StartFightAttack(200);
		return;
	}
	if (!curWeapon->IsFlagSet(WEAPONFLAG_CANAIM))
		m_pSeekTarget = nil;
	if (m_nPedState != PED_AIM_GUN)
		SetStoredState();
	SetPedState(PED_ATTACK);
	SetMoveState(PEDMOVE_STILL);
	if (bCrouchWhenShooting && bIsDucking && GetCrouchFireAnim(curWeapon)) {
		animAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetCrouchFireAnim(curWeapon));
		if (animAssoc)
			if (faststrcmp(CAnimManager::GetAnimAssociation(curWeapon->GetAnimToPlay(), GetCrouchFireAnim(curWeapon))
							   ->hierarchy->name,
					animAssoc->hierarchy->name))
				delete animAssoc;
		animAssoc = CAnimManager::BlendAnimation(
			(RslElementGroup *)m_rslObject, curWeapon->GetAnimToPlay(), GetCrouchFireAnim(curWeapon), 8.0f);
		animAssoc->SetRun();
		if (animAssoc->currentTime == animAssoc->hierarchy->totalLength)
			animAssoc->SetCurrentTime(0.0f);
	} else {
		float animDelta = 8.0f;
		if (curWeapon->m_eWeaponFire == WEAPON_FIRE_MELEE)
			animDelta = 1000.0f;
		AnimationId fireAnim;
		uint8 pedOnGround;
		if (GetThrowAnim(curWeapon))
			fireAnim = GetThrowAnim(curWeapon);
		else if (CGame::nastyGame && GetFireAnimGround(curWeapon, false) &&
			((pedOnGround = CheckForPedsOnGroundToAttack(this, nil)) > PED_IN_FRONT_OF_ATTACKER ||
				(pedOnGround == NO_PED && bIsStanding && m_pCurSurface && m_pCurSurface->IsVehicle()))) {
			AnimationId groundAnim = GetFireAnimGround(curWeapon, false);
			fireAnim = groundAnim;
		} else
			fireAnim = GetFireAnimNotDucking(curWeapon);
		animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, fireAnim);
		if (animAssoc)
			if (faststrcmp(CAnimManager::GetAnimAssociation(curWeapon->GetAnimToPlay(), fireAnim)->hierarchy->name,
					animAssoc->hierarchy->name))
				delete animAssoc;
		animAssoc = CAnimManager::BlendAnimation(
			(RslElementGroup *)m_rslObject, curWeapon->GetAnimToPlay(), fireAnim, animDelta);
		animAssoc->SetRun();
		if (animAssoc->currentTime == animAssoc->hierarchy->totalLength)
			animAssoc->SetCurrentTime(0.0f);
	}
	animAssoc->SetFinishCallback(FinishedAttackCB, this);
}

void
CPed::ClearAttack()
{
	if (m_nPedState != PED_ATTACK || (bIsDucking && !IsPlayer()) || m_nWaitState == WAITSTATE_PLAYANIM_DUCK)
		return;
	if (this == FindPlayerPed() && TheCamera.Using1stPersonWeaponMode()) {
		SetPointGunAt(NULL);
	} else if (bIsPointingGunAt) {
		if (m_pLookTarget)
			SetPointGunAt(m_pLookTarget);
		else
			ClearPointGunAt();
	} else if (m_objective == OBJECTIVE_NONE) {
		RestorePreviousState();
	} else {
		SetIdle();
	}
}

void
CPed::ClearAttackByRemovingAnim()
{
	if (m_nPedState != PED_ATTACK)
		return;
	CWeaponInfo *weapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	CAnimBlendAssociation *weaponAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetPrimaryFireAnim(weapon));
	if (!weaponAssoc) {
		if (GetCrouchFireAnim(weapon))
			weaponAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetCrouchFireAnim(weapon));
	}
	if (!weaponAssoc) {
		if (GetFinishingAttackAnim(weapon))
			weaponAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetFinishingAttackAnim(weapon));
	}
	if (!weaponAssoc) {
		if (GetSecondFireAnim(weapon))
			weaponAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetSecondFireAnim(weapon));
	}
	if (!weaponAssoc) {
		if (Get3rdFireAnim(weapon))
			weaponAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, Get3rdFireAnim(weapon));
	}
	if (weaponAssoc) {
		weaponAssoc->blendDelta = -8.0f;
		weaponAssoc->flags &= ~ASSOC_RUNNING;
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
		weaponAssoc->SetDeleteCallback(FinishedAttackCB, this);
	} else {
		ClearAttack();
	}
}

void
CPed::FinishedAttackCB(CAnimBlendAssociation *attackAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CAnimBlendAssociation *assoc = nil;
	CWeaponInfo *weapon = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType);

	if (ped->m_nPedState != PED_ATTACK) {
		if (ped->bIsDucking && ped->IsPedInControl()) {
			if (GetCrouchReloadAnim(weapon))
				assoc = RslAnimBlendElementGroupGetAssociation(
					(RslElementGroup *)ped->m_rslObject, GetCrouchReloadAnim(weapon));

			if (GetCrouchFireAnim(weapon) && attackAssoc) {
				if (attackAssoc->animId == GetCrouchFireAnim(weapon) && !assoc) {
					assoc = CAnimManager::BlendAnimation(
						(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_DUCK_WEAPON, 8.0f);
					assoc->SetCurrentTime(assoc->hierarchy->totalLength);
					assoc->flags &= ~ASSOC_RUNNING;
				}
			}
		}
		return;
	}
	if (attackAssoc && attackAssoc->animId == ANIM_THROWABLE_START_THROW && weapon->m_AnimToPlay == ASSOCGRP_THROW) {
		if ((ped->IsPlayer() && !((CPlayerPed *)ped)->m_bHaveTargetSelected) || !ped->IsPlayer()) {
			attackAssoc->blendDelta = -1000.0f;
			attackAssoc = CAnimManager::AddAnimation(
				(RslElementGroup *)ped->m_rslObject, weapon->m_AnimToPlay, ANIM_THROWABLE_THROW);
		} else {
			attackAssoc->blendDelta = -1000.0f;
			attackAssoc = CAnimManager::AddAnimation(
				(RslElementGroup *)ped->m_rslObject, weapon->m_AnimToPlay, ANIM_THROWABLE_THROWU);
		}
		attackAssoc->SetFinishCallback(FinishedAttackCB, ped);
		return;
	}
	if (ped->bIsDucking && ped->bCrouchWhenShooting) {
		if (GetCrouchReloadAnim(weapon))
			assoc = RslAnimBlendElementGroupGetAssociation(
				(RslElementGroup *)ped->m_rslObject, GetCrouchReloadAnim(weapon));

		if (GetCrouchFireAnim(weapon) && attackAssoc) {
			if (attackAssoc->animId == GetCrouchFireAnim(weapon) && !assoc) {
				assoc = CAnimManager::BlendAnimation(
					(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_DUCK_WEAPON, 8.0f);
				assoc->SetCurrentTime(assoc->hierarchy->totalLength);
				assoc->flags &= ~ASSOC_RUNNING;
			}
		}
	} else if (GetSecondFireAnim(weapon) && ped->bIsAttacking && weapon->m_AnimToPlay != ASSOCGRP_THROW) {
		if (GetFireAnimGround(weapon, false))
			assoc = RslAnimBlendElementGroupGetAssociation(
				(RslElementGroup *)ped->m_rslObject, GetFireAnimGround(weapon, false));
		else
			assoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)ped->m_rslObject, ANIM_STD_KICKGROUND);
		if (assoc && (assoc->blendAmount > 0.95f || assoc->blendDelta > 0.0f))
			return;

		if (attackAssoc && attackAssoc->animId == ANIM_MELEE_ATTACK)
			attackAssoc = CAnimManager::BlendAnimation(
				(RslElementGroup *)ped->m_rslObject, weapon->GetAnimToPlay(), GetSecondFireAnim(weapon), 8.0f);
		else
			attackAssoc = CAnimManager::BlendAnimation(
				(RslElementGroup *)ped->m_rslObject, weapon->GetAnimToPlay(), ANIM_MELEE_ATTACK, 8.0f);
		attackAssoc->SetFinishCallback(FinishedAttackCB, ped);
		return;
	} else {
		if (attackAssoc && attackAssoc->animId == ANIM_MELEE_ATTACK && weapon->m_AnimToPlay == ASSOCGRP_UNARMED) {
			attackAssoc->blendDelta = -8.0f;
			attackAssoc->flags |= ASSOC_DELETEFADEDOUT;
			ped->ClearAttack();
			return;
		}
		if (attackAssoc && weapon->m_AnimToPlay == ASSOCGRP_THROW) {
			if ((attackAssoc->GetAnimId() == ANIM_THROWABLE_THROW ||
					attackAssoc->GetAnimId() == ANIM_THROWABLE_THROWU) &&
				ped->GetWeapon()->m_nAmmoTotal > 0) {
				ped->RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType)->m_nModelId);
				ped->AddWeaponModel(CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType)->m_nModelId);
			}
		}
	}
	if (!ped->bIsAttacking)
		ped->ClearAttack();
}

void
CPed::FinishedReloadCB(CAnimBlendAssociation *reloadAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	CAnimBlendAssociation *assoc = nil;
	CWeaponInfo *weapon = CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType);

	if (ped->GetPedState() == PED_DEAD || ped->GetPedState() == PED_DIE)
		return;

	if (ped->bIsDucking && ped->bCrouchWhenShooting) {
		if (GetCrouchFireAnim(weapon))
			assoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)ped->m_rslObject, GetCrouchFireAnim(weapon));

		if (GetCrouchReloadAnim(weapon) && reloadAssoc) {
			if (reloadAssoc->animId == GetCrouchReloadAnim(weapon) && !assoc) {
				assoc = CAnimManager::BlendAnimation(
					(RslElementGroup *)ped->m_rslObject, ASSOCGRP_STD, ANIM_STD_DUCK_WEAPON, 8.0f);
				assoc->SetCurrentTime(assoc->hierarchy->totalLength);
				assoc->flags &= ~ASSOC_RUNNING;
			}
		}
	} else if (weapon->IsFlagSet(WEAPONFLAG_RELOAD_LOOP2START) && ped->bIsAttacking) {
		assoc = CAnimManager::BlendAnimation(
			(RslElementGroup *)ped->m_rslObject, weapon->GetAnimToPlay(), GetPrimaryFireAnim(weapon), 8.0f);
		assoc->SetFinishCallback(FinishedAttackCB, ped);
		assoc->SetRun();
		if (assoc->currentTime == reloadAssoc->hierarchy->totalLength)
			assoc->SetCurrentTime(MaxOp(weapon->m_fAnimLoopStart - 0.04f, 0.0f));
		else if (assoc->currentTime < weapon->m_fAnimLoopStart)
			assoc->SetCurrentTime(MaxOp(weapon->m_fAnimLoopStart - 0.04f, 0.0f));
	}

	if (ped == FindPlayerPed() && ((CPlayerPed *)ped)->m_bFreeAim) {
		ped->SetWeaponLockOnTarget(((CPlayerPed *)ped)->m_pFreeAimTarget);
		ped->SetPointGunAt(((CPlayerPed *)ped)->m_pFreeAimTarget);
	}
}

uint8
CPed::CheckForPointBlankPeds(CPed *pedToVerify, bool unk)
{
	float pbDistance = 1.1f;
	if (GetWeapon()->IsType2Handed())
		pbDistance = 1.6f;
	for (uint8 i = 0; i < m_numNearPeds; i++) {
		CPed *nearPed = m_nearPeds[i];
		if (!pedToVerify || pedToVerify == nearPed) {
			if (nearPed) {
				CVector dist = nearPed->GetPosition() - GetPosition();
				if (dist.MagnitudeSqr() < SQR(pbDistance)) {
					float neededAngle = CGeneral::LimitRadianAngle(
						atan2f(GetPosition().x - nearPed->GetPosition().x, nearPed->GetPosition().y - GetPosition().y));
					m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
					float neededTurn = Abs(neededAngle - m_fRotationCur);
					if (neededTurn > PI)
						neededTurn = TWOPI - neededTurn;
					int32 state = ::GetPedState(nearPed);
					if (!unk &&
						((state == PED_FALL || state == PED_GETUP) || state == PED_DIE || state == PED_DEAD ||
							state == PED_DIVE_AWAY))
						break;
					if (neededTurn < CAN_SEE_ENTITY_ANGLE_THRESHOLD) {
						if (pedToVerify != nearPed)
							return POINT_BLANK_FOR_SOMEONE_ELSE;
						else
							return POINT_BLANK_FOR_WANTED_PED;
					}
				}
			}
		}
	}
	return NO_POINT_BLANK_PED;
}

void
CPed::Attack()
{
	CAnimBlendAssociation *weaponAnimAssoc;
	int32 weaponAnim;
	float weaponAnimTime;
	float animLoopEnd;
	CWeaponInfo *ourWeapon;
	bool attackShouldContinue;
	CAnimBlendAssociation *reloadAnimAssoc;
	CAnimBlendAssociation *throwAssoc;
	float delayBetweenAnimAndFire;
	float animLoopStart;
	CVector firePos;
	ourWeapon = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	weaponAnimAssoc = NULL;
	attackShouldContinue = !!bIsAttacking;
	reloadAnimAssoc = NULL;
	throwAssoc = NULL;
	animLoopStart = ourWeapon->m_fAnimLoopStart;
	animLoopEnd = ourWeapon->m_fAnimLoopEnd;
	delayBetweenAnimAndFire = ourWeapon->m_fAnimFrameFire;
	weaponAnim = ourWeapon->m_AnimToPlay;
	if (bIsDucking) {
		if (GetCrouchFireAnim(ourWeapon) && bCrouchWhenShooting) {
			weaponAnimAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetCrouchFireAnim(ourWeapon));
			if (weaponAnimAssoc) {
				animLoopStart = ourWeapon->m_fAnim2LoopStart;
				animLoopEnd = ourWeapon->m_fAnim2LoopEnd;
				delayBetweenAnimAndFire = ourWeapon->m_fAnim2FrameFire;
			}
		}
	} else if (m_nPedType == PEDTYPE_COP && Get3rdFireAnim(ourWeapon)) {
		weaponAnimAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, Get3rdFireAnim(ourWeapon));
		if (weaponAnimAssoc) {
			animLoopStart = 11.f / 30.f;
			animLoopEnd = 19.f / 30.f;
			delayBetweenAnimAndFire = 14.f / 30.f;
		}
	} else {
		weaponAnimAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetPrimaryFireAnim(ourWeapon));
	}
	if (GetReloadAnim(ourWeapon)) {
		reloadAnimAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetReloadAnim(ourWeapon));
	}
	if (GetCrouchReloadAnim(ourWeapon) && !reloadAnimAssoc) {
		reloadAnimAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetCrouchReloadAnim(ourWeapon));
	}
	if (reloadAnimAssoc && reloadAnimAssoc->IsRunning()) {
		if (!IsPlayer() || ((CPlayerPed *)this)->m_bHaveTargetSelected)
			ClearAttack();
		return;
	}
	if (reloadAnimAssoc) {
		reloadAnimAssoc->flags |= ASSOC_DELETEFADEDOUT;
		if (reloadAnimAssoc->blendDelta >= 0.0f)
			reloadAnimAssoc->blendDelta = -8.0f;
	}
	if (GetThrowAnim(ourWeapon)) {
		throwAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetThrowAnim(ourWeapon));
	}
	if (CTimer::GetTimeInMilliseconds() < m_shootTimer)
		attackShouldContinue = true;
	bool meleeAttackStarted = false;
	if (!weaponAnimAssoc) {
		if (GetMeleeStartAnim(ourWeapon)) {
			weaponAnimAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetMeleeStartAnim(ourWeapon));
			if (weaponAnimAssoc) {
				if (IsPlayer())
					meleeAttackStarted = true;
				switch (ourWeapon->m_AnimToPlay) {
				case ASSOCGRP_UNARMED:
				case ASSOCGRP_SCREWDRIVER:
					delayBetweenAnimAndFire = 6.0f * (1.0f / 30.0f);
					animLoopStart = 3.0f * (1.0f / 30.0f);
					break;
				case ASSOCGRP_KNIFE:
				case ASSOCGRP_BASEBALLBAT:
					delayBetweenAnimAndFire = 6.0f * (1.0f / 30.0f);
					animLoopStart = 3.0f * (1.0f / 30.0f);
					break;
				case ASSOCGRP_GOLFCLUB:
				case ASSOCGRP_CHAINSAW:
					delayBetweenAnimAndFire = 6.0f * (1.0f / 30.0f);
					animLoopStart = 3.0f * (1.0f / 30.0f);
					break;
				default: break;
				}
				animLoopEnd = 99.9f;
			}
		}
	}
	if (!weaponAnimAssoc) {
		if (GetSecondFireAnim(ourWeapon)) {
			weaponAnimAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, GetSecondFireAnim(ourWeapon));
			if (weaponAnimAssoc) {
				animLoopStart = ourWeapon->m_fAnim2LoopStart;
				animLoopEnd = ourWeapon->m_fAnim2LoopEnd;
				delayBetweenAnimAndFire = ourWeapon->m_fAnim2FrameFire;
			}
		}
	}
	if (!weaponAnimAssoc) {
		if (GetFireAnimGround(ourWeapon, false))
			weaponAnimAssoc = RslAnimBlendElementGroupGetAssociation(
				(RslElementGroup *)m_rslObject, GetFireAnimGround(ourWeapon, false));
		else
			weaponAnimAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_KICKGROUND);
		if (weaponAnimAssoc) {
			animLoopStart = ourWeapon->m_fAnim2LoopStart;
			animLoopEnd = ourWeapon->m_fAnim2LoopEnd;
			delayBetweenAnimAndFire = ourWeapon->m_fAnim2FrameFire;
		}
	}
	if (weaponAnimAssoc) {
		float animStart = animLoopStart * 0.4f;
		weaponAnimTime = weaponAnimAssoc->currentTime;
		if (weaponAnimTime > animStart && weaponAnimTime - weaponAnimAssoc->timeStep <= animStart) {
			if (!bIsDucking && (m_nPedType != PEDTYPE_COP || weaponAnimAssoc->animId != Get3rdFireAnim(ourWeapon)) &&
				ourWeapon->IsFlagSet(WEAPONFLAG_CANAIM_WITHARM))
				m_pedIK.SetFlag(CPedIK::AIMS_WITH_ARM);
			else
				m_pedIK.ClearFlag(CPedIK::AIMS_WITH_ARM);
		}

		bool mountedGun = false;
		// The gun on a vehicle or object (model 207): fires every 100 ms, whatever the animation does
		if (IsPlayer()) {
			if (GetWeapon()->m_eWeaponType == 24 && TheCamera.PlayerWeaponMode.Mode == 45 && m_attachedTo)
				mountedGun = m_attachedTo->GetModelIndex() == MI_FREEWAY;
		}

		if (GetWeapon()->m_eWeaponType == WEAPONTYPE_CHAINSAW &&
			(meleeAttackStarted || delayBetweenAnimAndFire - 0.5f < weaponAnimAssoc->currentTime) &&
			weaponAnimAssoc->currentTime - weaponAnimAssoc->timeStep <= delayBetweenAnimAndFire) {
			firePos = ourWeapon->m_vecFireOffset;
			if (weaponAnimAssoc->animId == ANIM_MELEE_ATTACK_2ND)
				firePos.z = 0.7f * ourWeapon->m_fRadius - 1.0f;

			firePos = GetMatrix() * firePos;
			GetWeapon()->Fire(this, &firePos);
			if (GetWeapon()->m_eWeaponState == WEAPONSTATE_MELEE_MADECONTACT) {
				float damagerType = ENTITY_TYPE_PED;
				if (m_pDamageEntity)
					damagerType = (int32)m_pDamageEntity->GetType();

				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_CHAINSAW_MADECONTACT, damagerType);
				if (IsPlayer())
					CPad::GetPad(0)->StartShake(240, 180);
			} else {
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_CHAINSAW_ATTACK, 0.0f);
				if (IsPlayer())
					CPad::GetPad(0)->StartShake(240, 90);
			}
			attackShouldContinue = false;
		} else if (GetWeapon()->m_eWeaponType == WEAPONTYPE_CHAINSAW) {
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_CHAINSAW_IDLE, 0.0f);
		} else if (mountedGun ||
			weaponAnimAssoc->currentTime > delayBetweenAnimAndFire &&
				weaponAnimAssoc->currentTime - weaponAnimAssoc->timeStep <= delayBetweenAnimAndFire &&
				weaponAnimAssoc->IsRunning()) {
			if (unk_7BC < CTimer::GetTimeInMilliseconds() || !mountedGun) {
				unk_7BC = CTimer::GetTimeInMilliseconds() + 100;
				firePos = ourWeapon->m_vecFireOffset;
				if (ourWeapon->GetAnimToPlay() == ASSOCGRP_BASEBALLBAT ||
					ourWeapon->GetAnimToPlay() == ASSOCGRP_GOLFCLUB) {
					if (weaponAnimAssoc->animId == ANIM_MELEE_ATTACK_2ND)
						firePos.z = 0.7f * ourWeapon->m_fRadius - 1.0f;

					firePos = GetMatrix() * firePos;
				} else if (ourWeapon->m_eWeaponFire == WEAPON_FIRE_MELEE) {
					firePos = GetMatrix() * firePos;
				} else {
					RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(GetClump());
					int32 idx;
					if (weaponAnimAssoc->animId == ANIM_MELEE_ATTACK_2ND && ourWeapon->m_AnimToPlay == ASSOCGRP_UNARMED)
						idx = RslTAnimIDGetIndex(tree, m_pFrames[PED_FOOTR]->nodeID);
					else
						idx = RslTAnimIDGetIndex(tree, m_pFrames[PED_HANDR]->nodeID);
					RslV3TransformPoints(&firePos, &firePos, 1, &RslTAnimTreeGetMatrixArray(tree)[idx]);
				}

				GetWeapon()->Fire(this, &firePos);

				if (GetWeapon()->m_eWeaponType == WEAPONTYPE_GRENADE ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_DETONATOR_GRENADE ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_MOLOTOV ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_TEARGAS) {
					RemoveWeaponModel(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_nModelId);
				}
				if (GetWeapon()->m_nAmmoTotal == 0 && ourWeapon->m_eWeaponFire != WEAPON_FIRE_MELEE &&
					FindPlayerPed() != this)
					SelectGunIfArmed();

				if (GetWeapon()->m_eWeaponState == WEAPONSTATE_MELEE_MADECONTACT) {
					uint32 damagerType = ENTITY_TYPE_NOTHING;
					if (m_pDamageEntity && (m_fDamageImpulse == 0.0f || !m_pDamageEntity->IsBuilding()))
						damagerType = m_pDamageEntity->GetType();

					switch (ourWeapon->m_AnimToPlay) {
					case ASSOCGRP_UNARMED:
						if (weaponAnimAssoc->animId == ANIM_MELEE_ATTACK ||
							weaponAnimAssoc->animId == ANIM_MELEE_ATTACK_START)
							DMAudio.PlayOneShot(
								m_audioEntityId, SOUND_FIGHT_46, (GetWeapon()->m_eWeaponType << 8) | damagerType);
						break;
					case ASSOCGRP_KNIFE:
					case ASSOCGRP_BASEBALLBAT:
					case ASSOCGRP_GOLFCLUB:
					case ASSOCGRP_CHAINSAW:
						DMAudio.PlayOneShot(
							m_audioEntityId, SOUND_WEAPON_BAT_ATTACK, (GetWeapon()->m_eWeaponType << 8) | damagerType);
						break;
					default: break;
					}
					if (bIsAttacking || CTimer::GetTimeInMilliseconds() < m_shootTimer)
						weaponAnimAssoc->callbackType = 0;
				}
				attackShouldContinue = false;
			}
		} else if (weaponAnimAssoc->speed < 1.0f) {
			weaponAnimAssoc->speed = 1.0f;
		}

		if (ourWeapon->m_AnimToPlay == ASSOCGRP_SHOTGUN && ourWeapon->m_eWeaponFire == WEAPON_FIRE_INSTANT_HIT) {
			weaponAnimTime = weaponAnimAssoc->currentTime;
			if (weaponAnimTime > 1.0f && weaponAnimTime - weaponAnimAssoc->timeStep <= 1.0f &&
				weaponAnimAssoc->IsRunning()) {
				firePos = ourWeapon->m_vecFireOffset;
				TransformToNode(firePos, PED_HANDR);

				CVector gunshellPos = firePos;
				gunshellPos.x -= 0.6f * GetForward().x;
				gunshellPos.y -= 0.6f * GetForward().y;
				gunshellPos.z -= 0.15f * GetUp().z;
				CVector2D gunshellRot(GetRight().x, GetRight().y);
				gunshellRot.Normalise();
				GetWeapon()->AddGunshell(this, gunshellPos, gunshellRot, 0.025f);
			}
		}
		if (IsPlayer()) {
			if (GetWeapon()->m_eWeaponType == 6 || GetWeapon()->m_eWeaponType == 3 ||
				GetWeapon()->m_eWeaponType == 10) {
				float loopEndWithDelay = animLoopEnd;
				if (loopEndWithDelay >= 98.0f)
					loopEndWithDelay = (14.0f / 30.0f) + delayBetweenAnimAndFire;
				if (weaponAnimAssoc->flags & ASSOC_RUNNING) {
					if (weaponAnimAssoc->currentTime >= animLoopStart &&
						weaponAnimAssoc->currentTime <= loopEndWithDelay)
						CSpecialFX::AddWeaponStreak(GetWeapon()->m_eWeaponType);
				}
			}
		}
		// Anim breakout on running
		if (IsPlayer()) {
			if (CPad::GetPad(0)->GetSprint()) {
				if (!attackShouldContinue && weaponAnimAssoc->currentTime > ourWeapon->m_fAnimBreakout) {
					weaponAnimAssoc->blendDelta = -4.0f;
					FinishedAttackCB(NULL, this);
					return;
				}
			}
		}

		// Anim loop end, either start the loop again or finish the attack
		if (weaponAnimAssoc->currentTime > animLoopEnd ||
			!weaponAnimAssoc->IsRunning() && ourWeapon->m_eWeaponFire != WEAPON_FIRE_PROJECTILE) {
			if (GetWeapon()->m_eWeaponState == WEAPONSTATE_RELOADING && GetReloadAnim(ourWeapon) && !reloadAnimAssoc) {
				if (!CWorld::Players[CWorld::PlayerInFocus].m_bFastReload) {
					if (bIsDucking && GetCrouchReloadAnim(ourWeapon)) {
						if (GetWeapon()->m_eWeaponType == 28)
							weaponAnimAssoc = NULL;
						else
							weaponAnimAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject,
								ourWeapon->GetAnimToPlay(), GetCrouchReloadAnim(ourWeapon), 8.0f);
					} else {
						weaponAnimAssoc = CAnimManager::BlendAnimation(
							(RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(), GetReloadAnim(ourWeapon), 8.0f);
					}
					if (weaponAnimAssoc)
						weaponAnimAssoc->SetFinishCallback(FinishedReloadCB, this);
				}
				ClearLookFlag();
				ClearAimFlag();
				bIsPointingGunAt = false;
				bIsAttacking = false;
				m_shootTimer = CTimer::GetTimeInMilliseconds();
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_AK47_BULLET_ECHO, GetWeapon()->m_eWeaponType);
				return;
			}
			if (weaponAnimAssoc->currentTime - 2.0f * weaponAnimAssoc->timeStep <= animLoopEnd &&
				(bIsAttacking || CTimer::GetTimeInMilliseconds() < m_shootTimer) &&
				(GetWeapon()->m_eWeaponState != WEAPONSTATE_RELOADING ||
					GetWeapon()->m_eWeaponType == WEAPONTYPE_MINIGUN)) {
				uint8 pedOnGroundState;
				if (ourWeapon->m_eWeaponFire == WEAPON_FIRE_MELEE &&
					(CGame::nastyGame &&
							((pedOnGroundState = CheckForPedsOnGroundToAttack(this, NULL)) >
								PED_IN_FRONT_OF_ATTACKER) ||
						GetWeapon()->m_eWeaponType == 6 && pedOnGroundState == NO_PED && bIsStanding && m_pCurSurface &&
							m_pCurSurface->IsVehicle())) {
					if (weaponAnimAssoc->animId == GetFireAnimGround(ourWeapon, false))
						weaponAnimAssoc->SetCurrentTime(3.0f * (1.0f / 30.0f));
					else if (GetFireAnimGround(ourWeapon, false))
						weaponAnimAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject,
							ourWeapon->GetAnimToPlay(), GetFireAnimGround(ourWeapon, false), 8.0f);
					else
						weaponAnimAssoc = CAnimManager::BlendAnimation(
							(RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_KICKGROUND, 8.0f);

					weaponAnimAssoc->SetFinishCallback(FinishedAttackCB, this);
				} else if (GetSecondFireAnim(ourWeapon)) {
					if (weaponAnimAssoc->animId == GetSecondFireAnim(ourWeapon))
						weaponAnimAssoc = CAnimManager::BlendAnimation(
							(RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(), ANIM_WEAPON_FIRE, 8.0f);
					else
						weaponAnimAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject,
							ourWeapon->GetAnimToPlay(), GetSecondFireAnim(ourWeapon), 8.0f);

					weaponAnimAssoc->SetFinishCallback(FinishedAttackCB, this);
				} else {
					weaponAnimAssoc->SetCurrentTime(animLoopStart);
					weaponAnimAssoc->SetRun();
				}
			} else if (IsPlayer() && m_pPointGunAt && bIsAimingGun &&
				GetWeapon()->m_eWeaponState != WEAPONSTATE_RELOADING) {
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_AK47_BULLET_ECHO, GetWeapon()->m_eWeaponType);
				weaponAnimAssoc->SetCurrentTime(animLoopEnd);
				weaponAnimAssoc->flags &= ~ASSOC_RUNNING;
				SetPointGunAt(m_pPointGunAt);
			} else {
				ClearAimFlag();

				//! @bug the echoes of bullets at the end of the attack don't play while reloading
				if (weaponAnimAssoc->currentTime - weaponAnimAssoc->timeStep < animLoopEnd)
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_AK47_BULLET_ECHO, GetWeapon()->m_eWeaponType);

				// Fun fact: removing this part leds to reloading flamethrower
				if (GetWeapon()->m_eWeaponType == WEAPONTYPE_FLAMETHROWER && weaponAnimAssoc->IsRunning()) {
					weaponAnimAssoc->flags |= ASSOC_DELETEFADEDOUT;
					weaponAnimAssoc->flags &= ~ASSOC_RUNNING;
					weaponAnimAssoc->blendDelta = -4.0f;
				}
			}
		}
		if (weaponAnimAssoc->currentTime > delayBetweenAnimAndFire)
			attackShouldContinue = false;

		bIsAttacking = attackShouldContinue;
	} else if (!throwAssoc) {
		if (!attackShouldContinue) {
			FinishedAttackCB(NULL, this);
		} else if (ourWeapon->m_eWeaponFire != WEAPON_FIRE_PROJECTILE || !IsPlayer() ||
			((CPlayerPed *)this)->m_bHaveTargetSelected) {
			if (bCrouchWhenShooting && bIsDucking && GetCrouchFireAnim(ourWeapon)) {
				weaponAnimAssoc = CAnimManager::BlendAnimation(
					(RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(), GetCrouchFireAnim(ourWeapon), 8.0f);
			} else if (GetSecondFireAnim(ourWeapon) && CGeneral::GetRandomNumber() & 1) {
				weaponAnimAssoc = CAnimManager::BlendAnimation(
					(RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(), GetSecondFireAnim(ourWeapon), 8.0f);
			} else if (CGame::nastyGame && ourWeapon->m_eWeaponFire == WEAPON_FIRE_MELEE &&
				GetFireAnimGround(ourWeapon, false) &&
				(uint32)CheckForPedsOnGroundToAttack(this, NULL) >= PED_ON_THE_FLOOR) {
				weaponAnimAssoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject,
					ourWeapon->GetAnimToPlay(), GetFireAnimGround(ourWeapon, false), 8.0f);
			} else if (m_nPedType == PEDTYPE_COP && Get3rdFireAnim(ourWeapon)) {
				weaponAnimAssoc = CAnimManager::BlendAnimation(
					(RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(), Get3rdFireAnim(ourWeapon), 8.0f);
			} else {
				weaponAnimAssoc = CAnimManager::BlendAnimation(
					(RslElementGroup *)m_rslObject, ourWeapon->GetAnimToPlay(), GetPrimaryFireAnim(ourWeapon), 8.0f);
			}

			weaponAnimAssoc->SetFinishCallback(FinishedAttackCB, this);
			weaponAnimAssoc->SetRun();
			if (weaponAnimAssoc->currentTime == weaponAnimAssoc->hierarchy->totalLength)
				weaponAnimAssoc->SetCurrentTime(0.0f);

			if (IsPlayer()) {
				((CPlayerPed *)this)->m_fAttackButtonCounter = 0.0f;
				((CPlayerPed *)this)->m_bHaveTargetSelected = false;
			}
		}
	}
}

void
CPed::StartFightAttack(uint8 buttonPressure)
{
	if (!IsPedInControl() || (m_attackTimer > CTimer::GetTimeInMilliseconds() && buttonPressure != 0))
		return;

	if (m_nPedState == PED_FIGHT) {
		m_fightButtonPressure = buttonPressure;
		return;
	}
	if ((m_modelIndex >= MI_SHOPPER1 && m_modelIndex <= MI_SHOPPER3) || m_modelIndex == MI_B_WOM3)
		return;

	if (m_nPedState != PED_AIM_GUN)
		SetStoredState();

	if (m_nWaitState != WAITSTATE_FALSE) {
		ClearWaitState();
		RestoreHeadingRate();
	}

	if (RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_RUNSTOP1) ||
		RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_RUNSTOP2))
		RestoreHeadingRate();

	SetMoveState(PEDMOVE_NONE);
	m_nStoredMoveState = PEDMOVE_NONE;

	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	bool fightWithWeapon = false;
	if (GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED && GetFightIdleWithMeleeAnim(weaponInfo)) {
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, weaponInfo->GetAnimToPlay(),
			GetFightIdleWithMeleeAnim(weaponInfo), 1000.0f);
		fightWithWeapon = true;
	} else {
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_FIGHT_IDLE, 1000.0f);
	}

	m_lastFightMove = FIGHTMOVE_IDLE;
	if (IsPlayer())
		m_curFightMove = ChooseAttackPlayer(buttonPressure, fightWithWeapon);
	else
		m_curFightMove = ChooseAttackAI(buttonPressure, fightWithWeapon);

	SetPedState(PED_FIGHT);
	m_fightButtonPressure = 0;

	PedFightMoves move = (PedFightMoves)m_curFightMove;
	if (move != FIGHTMOVE_IDLE && move > FIGHTMOVE_NULL) {
		CAnimBlendAssociation *animAssoc;

		if (m_curFightMove >= FIGHTMOVE_MELEE1 && m_curFightMove <= FIGHTMOVE_MELEE3)
			animAssoc = CAnimManager::BlendAnimation(
				GetClump(), weaponInfo->m_AnimToPlay, tFightMoves[m_curFightMove].animId, 8.0f);
		else
			animAssoc =
				CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, tFightMoves[m_curFightMove].animId, 8.0f);

		if (weaponInfo->m_AnimToPlay == ASSOCGRP_KNIFE && m_curFightMove >= FIGHTMOVE_MELEE1) {
			switch (GetWeapon()->m_eWeaponType) {
			case WEAPONTYPE_SCREWDRIVER:
			case WEAPONTYPE_KNIFE: animAssoc->speed = 1.05f; break;
			case WEAPONTYPE_CLEAVER:
			case WEAPONTYPE_MACHETE: animAssoc->speed = 0.9f; break;
			case WEAPONTYPE_KATANA:
			default: animAssoc->speed = 0.8f; break;
			}
		} else {
			animAssoc->speed = 0.8f;
		}

		if (IsPlayer())
			animAssoc->SetCurrentTime(0.08f);

		animAssoc->SetFinishCallback(FinishFightMoveCB, this);
		m_fightState = FIGHTSTATE_NO_MOVE;
		m_takeAStepAfterAttack = false;
		bIsAttacking = true;
	} else {
		m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 2000;
		m_fightState = FIGHTSTATE_NO_MOVE;
		m_takeAStepAfterAttack = false;
		bIsAttacking = true;
	}

	if (IsPlayer())
		nPlayerInComboMove = 0;
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline bool
RandomBool()
{
	return !(CGeneral::GetRandomNumber() & 1);
}
void
CPed::StartFightDefend(CPed *attacker, uint8 direction, uint8 hitLevel, uint8 unk)
{
	if (m_modelIndex == MI_SHOPPER1 || m_modelIndex == MI_SHOPPER2 || m_modelIndex == MI_SHOPPER3 ||
		m_modelIndex == MI_B_WOM3) // story characters?
		return;
	AnimationId hitAnim = NUM_STD_ANIMS;
	CAnimBlendAssociation *assoc;
	if (m_nPedState == PED_DEAD) {
		if (CGame::nastyGame) {
			if (hitLevel == HITLEVEL_GROUND) {
				if (RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_FRONTAL)) {
					assoc = CAnimManager::BlendAnimation(
						(RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_FLOOR_FRONT, 8.0f);
				} else {
					assoc = CAnimManager::BlendAnimation(
						(RslElementGroup *)m_rslObject, ASSOCGRP_STD, tFightMoves[FIGHTMOVE_HITONFLOOR].animId, 8.0f);
				}
				if (assoc) {
					assoc->SetCurrentTime(0.0f);
					assoc->SetRun();
					assoc->flags &= ~ASSOC_FADEOUTWHENDONE;
				}
			}
			if (CGame::nastyGame) {
				CVector headPos(0.0f, 0.0f, 0.0f);
				TransformToNode(headPos, PED_HEAD);
				for (int16 i = 0; i < 4; i++) {
					CParticle::AddParticle(PARTICLE_BLOOD, headPos - 0.2f * GetForward(), CVector(0.0f, 0.0f, 0.1f),
						NULL, 0.0f, 0, 0, 0, 0);
				}
			}
		}
	} else if (m_nPedState == PED_FALL) {
		if (hitLevel == HITLEVEL_GROUND && !IsPedHeadAbovePos(-0.3f)) {
			assoc = RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_FRONTAL)
				? CAnimManager::BlendAnimation(
					  (RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_FLOOR_FRONT, 8.0f)
				: CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_FLOOR, 8.0f);
			if (assoc) {
				assoc->flags &= ~ASSOC_FADEOUTWHENDONE;
				assoc->flags |= ASSOC_DELETEFADEDOUT;
			}
		}
	} else if (IsPedInControl()) {
		if ((IsPlayer() && m_nPedState != PED_FIGHT && ((CPlayerPed *)this)->m_fMoveSpeed > 1.0f) ||
			(!IsPlayer() && m_objective == OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE)) {
			if ((hitLevel == HITLEVEL_HIGH || hitLevel == HITLEVEL_LOW) &&
				((!IsPlayer() && RandomBool()) || !(CGeneral::GetRandomNumber() & 7))) {
				bool fall = true;
				switch (direction) {
				case 1: hitAnim = ANIM_STD_HIGHIMPACT_LEFT; break;
				case 2:
					if (CGeneral::GetRandomNumber() & 1) {
						fall = false;
						hitAnim = ANIM_STD_HIT_BACK;
					} else
						hitAnim = ANIM_STD_HIGHIMPACT_BACK;
					break;
				case 3: hitAnim = ANIM_STD_HIGHIMPACT_RIGHT; break;
				case 0:
				default:
					if (hitLevel == HITLEVEL_LOW)
						hitAnim = ANIM_STD_KO_SHOT_STOMACH;
					else if (CGeneral::GetRandomNumber() & 1) {
						hitAnim = ANIM_STD_HIT_FRONT;
						fall = false;
					} else if (CGeneral::GetRandomNumber() & 1) {
						hitAnim = ANIM_STD_HIT_FRONT;
						fall = false;
					} else
						hitAnim = ANIM_STD_KO_SHOT_FACE;
					break;
				}
				if (fall)
					SetFall(500, hitAnim, false);
				else {
					assoc = RslAnimBlendElementGroupGetAssociation(GetClump(), hitAnim);
					if (!assoc || assoc->blendDelta < 0.0f)
						assoc = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, hitAnim, 8.0f);
					assoc->SetCurrentTime(0.0f);
					assoc->SetRun();
					assoc->flags |= ASSOC_FADEOUTWHENDONE;
				}
			} else if (!IsPlayer() && RandomBool()) {
				int32 time = CGeneral::GetRandomNumberInRange(0, 2000) + 1000;
				SetWaitState(WAITSTATE_PLAYANIM_DUCK, &time);
			} else {
				switch (direction) {
				case 1: hitAnim = ANIM_STD_HITBYGUN_LEFT; break;
				case 2: hitAnim = ANIM_STD_HITBYGUN_BACK; break;
				case 3: hitAnim = ANIM_STD_HITBYGUN_RIGHT; break;
				case 0:
				default: hitAnim = ANIM_STD_HITBYGUN_FRONT; break;
				}
				assoc = RslAnimBlendElementGroupGetAssociation(GetClump(), hitAnim);
				if (!assoc || assoc->blendDelta < 0.0f)
					assoc = CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, hitAnim, 8.0f);
				assoc->SetCurrentTime(0.0f);
				assoc->SetRun();
				assoc->flags |= ASSOC_FADEOUTWHENDONE;
			}
			Say(SOUND_PED_DEFEND);
		} else {
			Say(SOUND_PED_DEFEND);
			if (attacker && attacker->m_nPedState == PED_FIGHT && attacker->m_curFightMove >= FIGHTMOVE_LHOOK &&
				attacker->m_curFightMove <= FIGHTMOVE_ROUNDHOUSE && direction == 0) {
				m_curFightMove = FIGHTMOVE_HITFRONT;
				hitAnim = (AnimationId)(attacker->m_curFightMove + ANIM_STD_HIT_LHOOK - FIGHTMOVE_LHOOK);
			} else {
				switch (direction) {
				case 1: m_curFightMove = FIGHTMOVE_HITLEFT; break;
				case 2: m_curFightMove = FIGHTMOVE_HITBACK; break;
				case 3: m_curFightMove = FIGHTMOVE_HITRIGHT; break;
				case 0:
				default: m_curFightMove = FIGHTMOVE_HITFRONT; break;
				}
			}
			if (m_nPedState == PED_GETUP && !IsPedHeadAbovePos(0.0f))
				m_curFightMove = FIGHTMOVE_HITONFLOOR;
			if (m_nPedState == PED_FIGHT) {
				if (hitAnim == NUM_STD_ANIMS || m_curFightMove != FIGHTMOVE_HITFRONT)
					hitAnim = tFightMoves[m_curFightMove].animId;
				assoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, hitAnim, 8.0f);
				assoc->SetCurrentTime(0.0f);
				assoc->SetFinishCallback(FinishFightMoveCB, this);
				m_takeAStepAfterAttack = false;
				m_fightButtonPressure = 0;
			} else if (IsPlayer() && GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED &&
				GetWeapon()->m_eWeaponType != WEAPONTYPE_BRASSKNUCKLE &&
				!(CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType)->m_Flags & WEAPONFLAG_FIGHTMODE)) {
				if (hitAnim == NUM_STD_ANIMS || m_curFightMove != FIGHTMOVE_HITFRONT)
					hitAnim = tFightMoves[m_curFightMove].animId;
				assoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, hitAnim, 4.0f);
				assoc->SetCurrentTime(0.0f);
				assoc->speed = 1.2f;
			} else {
				if (m_nPedState != PED_AIM_GUN && m_nPedState != PED_ATTACK)
					SetStoredState();
				if (m_nWaitState != WAITSTATE_FALSE) {
					ClearWaitState();
					RestoreHeadingRate();
				}
				SetPedState(PED_FIGHT);
				m_fightButtonPressure = 0;
				m_lastFightMove = FIGHTMOVE_IDLE;
				RslAnimBlendElementGroupRemoveAssociations((RslElementGroup *)m_rslObject, ASSOC_REPEAT);
				assoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_STARTWALK);
				if (assoc) {
					assoc->flags |= ASSOC_DELETEFADEDOUT;
					assoc->blendDelta = -1000.0f;
				}
				assoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUNSTOP1);
				if (!assoc)
					assoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_RUNSTOP2);
				if (assoc) {
					assoc->flags |= ASSOC_DELETEFADEDOUT;
					assoc->blendDelta = -1000.0f;
					RestoreHeadingRate();
				}
				SetMoveState(PEDMOVE_NONE);
				m_nStoredMoveState = PEDMOVE_NONE;
				CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
				if (GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED && GetFightIdleWithMeleeAnim(weaponInfo))
					assoc = CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, weaponInfo->GetAnimToPlay(),
						GetFightIdleWithMeleeAnim(weaponInfo));
				else
					assoc =
						CAnimManager::AddAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_FIGHT_IDLE);
				assoc->blendAmount = 1.0f;
				if (hitAnim == NUM_STD_ANIMS || m_curFightMove != FIGHTMOVE_HITFRONT)
					hitAnim = tFightMoves[m_curFightMove].animId;
				assoc = CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, hitAnim, 8.0f);
				assoc->SetFinishCallback(FinishFightMoveCB, this);
				m_fightState = FIGHTSTATE_NO_MOVE;
				m_takeAStepAfterAttack = false;
				bIsAttacking = true;
			}
			if (m_pedInObjective && m_pedInObjective->IsPlayer() && !IsPlayer())
				((CPlayerPed *)m_pedInObjective)->RemovePedFromMeleeList(this);
		}
	}
}

CAnimBlendAssociation *
CPed::StartFightMove(bool fightWithWeapon)
{
	CAnimBlendAssociation *animAssoc = NULL;
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	if (!IsPlayer())
		Say(SOUND_PED_ATTACK);
	if (m_curFightMove != FIGHTMOVE_IDLE)
		m_lastFightMove = m_curFightMove;
	if (IsPlayer())
		m_curFightMove = ChooseAttackPlayer(m_fightButtonPressure, fightWithWeapon);
	else
		m_curFightMove = ChooseAttackAI(m_fightButtonPressure, fightWithWeapon);
	if (m_curFightMove != FIGHTMOVE_IDLE) {
		if (m_curFightMove >= FIGHTMOVE_MELEE1 && m_curFightMove <= FIGHTMOVE_MELEE3)
			animAssoc = CAnimManager::BlendAnimation(
				(RslElementGroup *)m_rslObject, weaponInfo->m_AnimToPlay, tFightMoves[m_curFightMove].animId, 8.0f);
		else
			animAssoc = CAnimManager::BlendAnimation(
				(RslElementGroup *)m_rslObject, ASSOCGRP_STD, tFightMoves[m_curFightMove].animId, 8.0f);
		if (weaponInfo->m_AnimToPlay == ASSOCGRP_KNIFE && m_curFightMove >= FIGHTMOVE_MELEE1) {
			switch (GetWeapon()->m_eWeaponType) {
			case WEAPONTYPE_SCREWDRIVER:
			case WEAPONTYPE_KNIFE: animAssoc->speed = 1.05f; break;
			case WEAPONTYPE_CLEAVER:
			case WEAPONTYPE_MACHETE: animAssoc->speed = 0.9f; break;
			case WEAPONTYPE_KATANA:
			default: animAssoc->speed = 0.8f; break;
			}
		} else {
			animAssoc->speed = 0.8f;
		}
		if (m_fightState == FIGHTSTATE_MOVE_FINISHED && animAssoc->currentTime != 0.0f) {
			animAssoc->SetRun();
			if (!IsPlayer())
				animAssoc->SetCurrentTime(0.0f);
		}
		if (IsPlayer())
			animAssoc->SetCurrentTime(0.08f);
		animAssoc->SetFinishCallback(FinishFightMoveCB, this);
		m_fightButtonPressure = 0;
	}
	m_fightState = FIGHTSTATE_NO_MOVE;
	return animAssoc;
}

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
static inline void
SetStartFireTime(int32 move, float time)
{
	tFightMoves[move].startFireTime = time;
}
static inline void
SetEndFireTime(int32 move, float time)
{
	tFightMoves[move].endFireTime = time;
}
void
CPed::Fight()
{
	CAnimBlendAssociation *currentAssoc;
	bool fightWithWeapon = false;
	int32 animId = tFightMoves[m_curFightMove].animId;
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	if (weaponInfo->IsFlagSet(WEAPONFLAG_FIGHTMODE) && GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED) {
		fightWithWeapon = true;
		SetStartFireTime(FIGHTMOVE_MELEE1, weaponInfo->m_fAnimFrameFire);
		SetEndFireTime(FIGHTMOVE_MELEE1, weaponInfo->m_fAnimLoopEnd);
		SetStartFireTime(FIGHTMOVE_MELEE2, weaponInfo->m_fAnim2FrameFire);
		SetEndFireTime(FIGHTMOVE_MELEE2, weaponInfo->m_fAnim2LoopEnd);
		SetStartFireTime(FIGHTMOVE_MELEE3, weaponInfo->m_fAnim2FrameFire);
		SetEndFireTime(FIGHTMOVE_MELEE3, weaponInfo->m_fAnim2LoopEnd);
	}
	if (m_curFightMove == FIGHTMOVE_NULL)
		return;
	if (m_curFightMove == FIGHTMOVE_IDLE2NORM) {
		m_curFightMove = FIGHTMOVE_NULL;
		RestorePreviousState();
	} else if (m_curFightMove == FIGHTMOVE_IDLE) {
		currentAssoc = NULL;
	} else {
		currentAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, animId);
	}
	if (m_curFightMove == FIGHTMOVE_SHUFFLE_F && !currentAssoc)
		currentAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FIGHT_SHUFFLE_B);
	if (IsPlayer() && currentAssoc && GetWeapon()->m_eWeaponType == WEAPONTYPE_KATANA) {
		if (m_curFightMove == FIGHTMOVE_MELEE1 || m_curFightMove == FIGHTMOVE_MELEE2) {
			static float streakDelay = 0.2f;
			float time = currentAssoc->currentTime;
			if (tFightMoves[m_curFightMove].startFireTime - streakDelay < time &&
				time < tFightMoves[m_curFightMove].endFireTime + streakDelay)
				CSpecialFX::AddWeaponStreak(GetWeapon()->m_eWeaponType);
		}
	}
	if (!bIsAttacking && IsPlayer()) {
		if (currentAssoc) {
			currentAssoc->blendDelta = -1000.0f;
			currentAssoc->flags |= ASSOC_DELETEFADEDOUT;
			currentAssoc->flags &= ~ASSOC_RUNNING;
		}
		if (m_takeAStepAfterAttack)
			EndFight(ENDFIGHT_WITH_A_STEP);
		else
			EndFight(ENDFIGHT_FAST);
	} else if (currentAssoc && m_fightState > FIGHTSTATE_MOVE_FINISHED) {
		if (tFightMoves[m_curFightMove].hitLevel != HITLEVEL_NULL &&
			currentAssoc->currentTime > tFightMoves[m_curFightMove].startFireTime + 0.05f &&
			currentAssoc->currentTime - currentAssoc->timeStep <= tFightMoves[m_curFightMove].startFireTime + 0.05f) {
			if ((IsPlayer() || GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED) &&
				(!IsPlayer() || m_curFightMove != FIGHTMOVE_GROUNDKICK))
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_MELEE_ATTACK_START, GetWeapon()->m_eWeaponType << 8);
			CVector strikePos = GetMatrix() * aFightStrikeOffset[tFightMoves[m_curFightMove].hitLevel];
			FightStrike(strikePos, fightWithWeapon);
			m_fightButtonPressure = 0;
		} else if (tFightMoves[m_curFightMove].hitLevel != HITLEVEL_NULL) {
			if (currentAssoc->currentTime > tFightMoves[m_curFightMove].endFireTime &&
				weaponInfo->m_AnimToPlay != ASSOCGRP_KNIFE) {
				if (IsPlayer())
					currentAssoc->speed = 1.0f;
				else
					currentAssoc->speed = 0.8f;
				if (IsPlayer() && m_fightButtonPressure != 0 && tFightMoves[m_curFightMove].comboFollowOnTime > 0.0f)
					StartFightMove(fightWithWeapon);
			}
		} else if (tFightMoves[m_curFightMove].startFireTime > 0.0f && m_curFightMove == FIGHTMOVE_SHUFFLE_F &&
			currentAssoc->currentTime > tFightMoves[m_curFightMove].startFireTime) {
			return;
		}
	} else if (GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED &&
		GetWeapon()->m_eWeaponType != WEAPONTYPE_BRASSKNUCKLE && !fightWithWeapon) {
		EndFight(ENDFIGHT_FAST);
	} else if (m_fightButtonPressure != 0) {
		StartFightMove(fightWithWeapon);
	} else if (m_takeAStepAfterAttack && CheckForPedsOnGroundToAttack(this, NULL) == 4 &&
		m_curFightMove != FIGHTMOVE_SHUFFLE_F) {
		m_lastFightMove = m_curFightMove;
		m_curFightMove = FIGHTMOVE_SHUFFLE_F;
		currentAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, tFightMoves[m_curFightMove].animId);
		if (currentAssoc) {
			currentAssoc->SetCurrentTime(0.0f);
			currentAssoc->blendDelta = 4.0f;
			currentAssoc->SetRun();
		} else {
			currentAssoc = CAnimManager::BlendAnimation(
				(RslElementGroup *)m_rslObject, ASSOCGRP_STD, tFightMoves[m_curFightMove].animId, 32.0f);
		}
		currentAssoc->SetFinishCallback(FinishFightMoveCB, this);
		m_fightState = FIGHTSTATE_NO_MOVE;
		m_fightButtonPressure = 0;
		m_takeAStepAfterAttack = false;
	} else if (m_takeAStepAfterAttack) {
		EndFight(ENDFIGHT_FAST);
	} else if (m_curFightMove == FIGHTMOVE_IDLE) {
		if (CTimer::GetTimeInMilliseconds() > m_nWaitTimer)
			EndFight(ENDFIGHT_NORMAL);
	} else {
		m_lastFightMove = m_curFightMove;
		m_curFightMove = FIGHTMOVE_IDLE;
		if (IsPlayer())
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 500;
		else
			m_nWaitTimer = CTimer::GetTimeInMilliseconds() + 2000;
	}
}

int32
CPed::ChooseAttackAI(uint8 buttonPressure, bool fightWithWeapon)
{
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);

	if (!fightWithWeapon && GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED &&
		GetWeapon()->m_eWeaponType != WEAPONTYPE_BRASSKNUCKLE)
		return FIGHTMOVE_LHOOK;
	if (!m_pedInObjective)
		return FIGHTMOVE_IDLE;
	if (buttonPressure == 0)
		return FIGHTMOVE_IDLE;

	int32 move;
	CVector distVec = m_pedInObjective->GetPosition() - GetPosition();
	float dist = distVec.Magnitude();
	m_fRotationCur = m_fRotationDest = CGeneral::LimitRadianAngle(distVec.Heading());

	if (fightWithWeapon) {
		if (m_pedInObjective->m_nPedState == PED_FALL || m_pedInObjective->m_nPedState == PED_GETUP ||
			m_pedInObjective->m_nPedState == PED_DIE || m_pedInObjective->m_nPedState == PED_DEAD) {
			if (CGame::nastyGame) {
				if (dist < gfFightGroundRange && !m_pedInObjective->IsPlayer() &&
					(m_pedInObjective->m_nPedState == PED_DEAD || !m_pedInObjective->IsPedHeadAbovePos(-0.3f))) {
					if (weaponInfo->IsFlagSet(WEAPONFLAG_GROUND_2ND))
						move = FIGHTMOVE_MELEE2;
					else if (weaponInfo->IsFlagSet(WEAPONFLAG_GROUND_3RD))
						move = FIGHTMOVE_MELEE3;
					else
						move = FIGHTMOVE_GROUNDKICK;
				} else
					move = FIGHTMOVE_IDLE;
			} else
				move = FIGHTMOVE_IDLE;
		} else if (dist < gfFightRange) {
			if (m_curFightMove == FIGHTMOVE_MELEE1 && GetSecondFireAnim(weaponInfo))
				move = FIGHTMOVE_MELEE2;
			else if (m_curFightMove == FIGHTMOVE_MELEE2 && GetFinishingAttackAnim(weaponInfo))
				move = FIGHTMOVE_MELEE3;
			else
				move = FIGHTMOVE_MELEE1;
		} else
			move = FIGHTMOVE_SHUFFLE_F;
	} else if (m_pedInObjective->m_nPedState == PED_FALL || m_pedInObjective->m_nPedState == PED_GETUP ||
		m_pedInObjective->m_nPedState == PED_DIE || m_pedInObjective->m_nPedState == PED_DEAD) {
		if (dist > gfFightGroundRange)
			move = FIGHTMOVE_SHUFFLE_F;
		else if (CGame::nastyGame)
			move = FIGHTMOVE_GROUNDKICK;
		else
			move = FIGHTMOVE_IDLE;
	} else if (dist > gfFightRange) {
		move = FIGHTMOVE_SHUFFLE_F;
	} else {
		int32 rnd = CGeneral::GetRandomNumber() & 15;
		if (rnd >= 15)
			move = FIGHTMOVE_ROUNDHOUSE;
		else if (rnd >= 13)
			move = FIGHTMOVE_UPPERCUT;
		else if (rnd >= 11)
			move = FIGHTMOVE_FRONTKICK;
		else if (rnd >= 8)
			move = FIGHTMOVE_RHOOK;
		else if (rnd >= 5)
			move = FIGHTMOVE_HEADBUTT;
		else
			move = FIGHTMOVE_LHOOK;
	}
	return move;
}

// like GetPedState: undefined if it is not a ped (name ours)
//! MAYBE: this helper and the next one are ours, whether the original had them is not known
static inline bool
IsHeadAbovePos(CPhysical *ped, float zOffset)
{
	bool above;
	if (ped->IsPed())
		above = ((CPed *)ped)->IsPedHeadAbovePos(zOffset) != 0;
	return above;
}

static inline void
GetFightDistance(CPed *ped, CPed *target, CVector &offset, float &distance)
{
	offset = target->GetPosition() - ped->GetPosition();
	distance = offset.Magnitude();
}

int32
CPed::ChooseAttackPlayer(uint8 buttonPressure, bool fightWithWeapon)
{
	int32 choosenMove = FIGHTMOVE_IDLE;
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	CAnimBlendAssociation *curAssoc = NULL;
	if (m_curFightMove >= FIGHTMOVE_LHOOK && m_curFightMove <= FIGHTMOVE_ROUNDHOUSE)
		curAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, tFightMoves[m_curFightMove].animId);
	CPed *groundPed = NULL, *farPed = NULL, *deadPed = NULL, *victimPed = NULL;
	float farAngle, victimAngle, groundAngle, deadAngle;
	deadAngle = groundAngle = victimAngle = farAngle = m_fRotationCur;
	float maxDist = gfFightMaxRange;
	float range = gfFightRange;
	float victimDist, dist;
	CPed *nearPed;
	CVector distVec;
	int32 state;
	if (fightWithWeapon)
		range = weaponInfo->m_fRange;
	if (m_pPointGunAt) {
		nearPed = (CPed *)m_pPointGunAt;
		GetFightDistance(this, nearPed, distVec, dist);
		if (nearPed->IsPed()) {
			state = ::GetPedState(nearPed);
			if (dist > range) {
				farPed = nearPed;
			} else if ((state == PED_DIE || state == PED_DEAD) && CGame::nastyGame && dist < gfFightGroundRange) {
				groundPed = nearPed;
			} else if ((state == PED_FALL || state == PED_GETUP) && CGame::nastyGame) {
				if (dist < gfFightGroundRange) {
					if (!IsHeadAbovePos(nearPed, -0.3f))
						groundPed = nearPed;
				} else {
					victimPed = nearPed;
				}
			} else {
				victimPed = nearPed;
			}
		}
	} else {
		for (uint8 i = 0; i < m_numNearPeds; i++) {
			nearPed = m_nearPeds[i];
			GetFightDistance(this, nearPed, distVec, dist);
			if (dist < maxDist) {
				float angleToVictim = Atan2(-distVec.x, distVec.y);
				angleToVictim = CGeneral::LimitRadianAngle(angleToVictim);
				m_fRotationCur = CGeneral::LimitRadianAngle(m_fRotationCur);
				float angleDiff = Abs(angleToVictim - m_fRotationCur);
				if (angleDiff > PI)
					angleDiff = TWOPI - angleDiff;
				state = ::GetPedState(nearPed);
				if (state == PED_FALL || state == PED_GETUP || state == PED_DIE || state == PED_DEAD) {
					if (CGame::nastyGame && dist < gfFightGroundRange && angleDiff < DEGTORAD(55.0f)) {
						if ((state == PED_DIE || state == PED_DEAD) && !deadPed) {
							deadPed = nearPed;
							deadAngle = angleToVictim;
						} else {
							if (!IsHeadAbovePos(nearPed, -0.3f)) {
								groundPed = nearPed;
								groundAngle = angleToVictim;
							}
						}
					} else if (dist > range && dist < maxDist && angleDiff < DEGTORAD(30.0f) && !farPed) {
						farPed = nearPed;
						farAngle = angleToVictim;
					}
				} else {
					if (angleDiff > DEGTORAD(45.0f))
						continue;
					if (dist < range) {
						if (!victimPed) {
							victimPed = nearPed;
							victimAngle = angleToVictim;
							victimDist = dist;
						} else if (!nearPed->IsPed() || !victimPed->IsPed() ||
							(nearPed->m_attackTimer < victimPed->m_attackTimer &&
								nearPed->m_attackTimer > CTimer::GetTimeInMilliseconds() - 100)) {
							victimPed = nearPed;
							victimAngle = angleToVictim;
							victimDist = dist;
						}
					} else if (angleDiff < DEGTORAD(30.0f)) {
						farPed = nearPed;
						farAngle = angleToVictim;
					}
				}
			}
		}
	}
	if (victimPed) {
		if (fightWithWeapon) {
			if (GetWeapon()->m_eWeaponType == WEAPONTYPE_CLEAVER) {
				if (victimDist < weaponInfo->m_fRange * 0.85f)
					choosenMove = FIGHTMOVE_MELEE1;
				else
					choosenMove = FIGHTMOVE_SHUFFLE_F;
			} else if (victimDist < weaponInfo->m_fRange * 0.75f &&
				GetWeapon()->m_eWeaponType != WEAPONTYPE_SCREWDRIVER) {
				if (m_lastFightMove == FIGHTMOVE_MELEE1 && GetSecondFireAnim(weaponInfo))
					choosenMove = FIGHTMOVE_MELEE2;
				else if (m_lastFightMove == FIGHTMOVE_MELEE2 && GetFinishingAttackAnim(weaponInfo))
					choosenMove = FIGHTMOVE_MELEE3;
				else
					choosenMove = FIGHTMOVE_MELEE1;
			} else if (victimDist < weaponInfo->m_fRange && GetFinishingAttackAnim(weaponInfo)) {
				choosenMove = FIGHTMOVE_MELEE3;
			} else {
				choosenMove = FIGHTMOVE_SHUFFLE_F;
			}
		} else {
			if (m_curFightMove == FIGHTMOVE_LHOOK || m_curFightMove == FIGHTMOVE_RHOOK) {
				if ((!curAssoc || curAssoc->currentTime > tFightMoves[m_curFightMove].comboFollowOnTime) &&
					tFightMoves[m_curFightMove].comboFollowOnTime > 0.0f)
					choosenMove = (int16)(m_curFightMove + 3);
				else
					choosenMove = (int16)(m_curFightMove + 1);
			} else if (m_curFightMove == FIGHTMOVE_HEADBUTT || m_curFightMove == FIGHTMOVE_FRONTKICK) {
				if (tFightMoves[m_curFightMove].comboFollowOnTime > 0.0f && curAssoc &&
					curAssoc->currentTime <= tFightMoves[m_curFightMove].comboFollowOnTime)
					choosenMove = (int16)(m_curFightMove - 3);
				else
					choosenMove = (int16)(m_curFightMove + 1);
			} else if (m_curFightMove == FIGHTMOVE_LHOOK) {
				if ((!curAssoc || curAssoc->currentTime > tFightMoves[FIGHTMOVE_LHOOK].comboFollowOnTime) &&
					tFightMoves[FIGHTMOVE_LHOOK].comboFollowOnTime > 0.0f)
					choosenMove = (int16)(m_curFightMove + 3);
				else
					choosenMove = FIGHTMOVE_IDLE;
			} else if (m_curFightMove == FIGHTMOVE_HEADBUTT)
				choosenMove = FIGHTMOVE_IDLE;
			else
				choosenMove = FIGHTMOVE_LHOOK;
		}
		m_fRotationCur = m_fRotationDest = victimAngle;
	} else if (groundPed || deadPed) {
		if (fightWithWeapon && weaponInfo->m_Flags & WEAPONFLAG_GROUND_2ND)
			choosenMove = FIGHTMOVE_MELEE2;
		else if (fightWithWeapon && weaponInfo->m_Flags & WEAPONFLAG_GROUND_3RD)
			choosenMove = FIGHTMOVE_MELEE3;
		else
			choosenMove = FIGHTMOVE_GROUNDKICK;
		if (groundPed)
			m_fRotationCur = m_fRotationDest = groundAngle;
		else
			m_fRotationCur = m_fRotationDest = deadAngle;
		m_lookTimer = 0;
		if (groundPed)
			SetLookFlag(groundPed, true, false);
		else
			SetLookFlag(deadPed, true, false);
		SetLookTimer(1500);
	} else if (farPed) {
		m_fRotationCur = m_fRotationDest = farAngle;
		m_lookTimer = 0;
		choosenMove = FIGHTMOVE_SHUFFLE_F;
		SetLookFlag(farPed, true, false);
		SetLookTimer(1500);
	} else if (fightWithWeapon) {
		if (GetWeapon()->m_eWeaponType == WEAPONTYPE_SCREWDRIVER)
			choosenMove = FIGHTMOVE_MELEE3;
		else if (m_lastFightMove == FIGHTMOVE_MELEE1 && GetSecondFireAnim(weaponInfo))
			choosenMove = FIGHTMOVE_MELEE2;
		else if (m_lastFightMove == FIGHTMOVE_MELEE2 && GetFinishingAttackAnim(weaponInfo))
			choosenMove = FIGHTMOVE_MELEE3;
		else
			choosenMove = FIGHTMOVE_MELEE1;
	} else {
		if (m_curFightMove == FIGHTMOVE_LHOOK || m_curFightMove == FIGHTMOVE_RHOOK) {
			if ((!curAssoc || curAssoc->currentTime > tFightMoves[m_curFightMove].comboFollowOnTime) &&
				tFightMoves[m_curFightMove].comboFollowOnTime > 0.0f)
				choosenMove = (int16)(m_curFightMove + 3);
			else
				choosenMove = (int16)(m_curFightMove + 1);
		} else if (m_curFightMove == FIGHTMOVE_HEADBUTT || m_curFightMove == FIGHTMOVE_FRONTKICK) {
			if (tFightMoves[m_curFightMove].comboFollowOnTime > 0.0f && curAssoc &&
				curAssoc->currentTime <= tFightMoves[m_curFightMove].comboFollowOnTime)
				choosenMove = (int16)(m_curFightMove - 3);
			else
				choosenMove = (int16)(m_curFightMove + 1);
		} else if (m_curFightMove == FIGHTMOVE_LHOOK) {
			if ((!curAssoc || curAssoc->currentTime > tFightMoves[FIGHTMOVE_LHOOK].comboFollowOnTime) &&
				tFightMoves[FIGHTMOVE_LHOOK].comboFollowOnTime > 0.0f)
				choosenMove = (int16)(m_curFightMove + 3);
			else
				choosenMove = FIGHTMOVE_IDLE;
		} else if (m_curFightMove == FIGHTMOVE_HEADBUTT)
			choosenMove = FIGHTMOVE_IDLE;
		else
			choosenMove = FIGHTMOVE_RHOOK;
	}
	return choosenMove;
}

void
CPed::EndFight(uint8 endType)
{
	if (m_nPedState != PED_FIGHT)
		return;
	m_curFightMove = FIGHTMOVE_NULL;
	RestorePreviousState();
	CAnimBlendAssociation *animAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_FIGHT_IDLE);
	if (!animAssoc)
		animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_MELEE_IDLE_FIGHTMODE);
	if (animAssoc)
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	switch (endType) {
	case ENDFIGHT_WITH_A_STEP:
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 1.0f);
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_STARTWALK, 8.0f);
		break;
	case ENDFIGHT_FAST:
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 8.0f);
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_FIGHT_2IDLE, 8.0f)->speed =
			2.0f;
		break;
	case ENDFIGHT_NORMAL:
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, 8.0f);
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_FIGHT_2IDLE, 8.0f);
		break;
	default: break;
	}
	m_nWaitTimer = 0;
}

void
CPed::PlayHitSound(CPed *hitTo)
{
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	if ((weaponInfo->GetAnimToPlay() == ASSOCGRP_KNIFE || weaponInfo->GetAnimToPlay() == 8) &&
		m_curFightMove >= FIGHTMOVE_MELEE1) {
		if (IsPlayer() && m_curFightMove == FIGHTMOVE_GROUNDKICK)
			DMAudio.PlayOneShot(m_audioEntityId, SOUND_FIGHT_46, (GetWeapon()->m_eWeaponType << 8) | ENTITY_TYPE_PED);
		else if (m_curFightMove == FIGHTMOVE_MELEE3)
			DMAudio.PlayOneShot(
				m_audioEntityId, SOUND_WEAPON_BAT_ATTACK, (GetWeapon()->m_eWeaponType << 8) | ENTITY_TYPE_PED);
		else
			DMAudio.PlayOneShot(
				m_audioEntityId, SOUND_WEAPON_KNIFE_ATTACK, (GetWeapon()->m_eWeaponType << 8) | ENTITY_TYPE_PED);
	} else if (m_curFightMove > FIGHTMOVE_NULL && m_curFightMove <= FIGHTMOVE_GROUNDKICK) {
		uint16 soundId;
		if (hitTo->m_curFightMove >= FIGHTMOVE_HITFRONT && hitTo->m_curFightMove <= FIGHTMOVE_HITBEHIND)
			soundId = aHitSounds[m_curFightMove][hitTo->m_curFightMove - FIGHTMOVE_HITFRONT];
		else if (hitTo->m_nPedState == PED_DEAD || hitTo->UseGroundColModel())
			soundId = aHitSounds[m_curFightMove][FIGHTMOVE_HITONFLOOR - FIGHTMOVE_HITFRONT];
		else
			soundId = aHitSounds[m_curFightMove][0];
		if (soundId != SOUND_NO_SOUND)
			DMAudio.PlayOneShot(m_audioEntityId, soundId, (GetWeapon()->m_eWeaponType << 8) | ENTITY_TYPE_PED);
	}
	if (IsPlayer() && hitTo->m_nPedState != PED_DEAD && !hitTo->bNeverEverTargetThisPed)
		Say(SOUND_PED_ATTACK);
}

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
static inline uint64
WeaponBitOf(uint32 type)
{
	uint64 bit = 1;
	bit <<= type;
	return bit;
}

static inline uint64
TestBits(const uint64 &value, const uint64 &bits)
{
	return value & bits;
}

bool
CPed::FightStrike(CVector &touchedNodePos, bool fightWithWeapon)
{
	int32 pedFound;
	CColModel *hisCol;
	CVector attackDistance;
	float maxDistanceToBeat;
	CPed *nearPed;
	CVector unused, extendedTouchPoint; //! GUESS: unused: inferred from the size of the frame
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);
	float radius = tFightMoves[m_curFightMove].strikeRadius;
	if (fightWithWeapon)
		radius = weaponInfo->m_fRadius;
	if (m_fightState == FIGHTSTATE_JUST_ATTACKED)
		return false;
	if (this == FindPlayerPed() && fightWithWeapon && GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED)
		CGlass::BreakGlassPhysically(touchedNodePos, radius);
	int32 pedState;
	uint32 inVehicle, onBike;
	for (uint8 i = 0; i < m_numNearPeds; i++) {
		pedFound = 0;
		nearPed = m_nearPeds[i];
		if (fightWithWeapon || GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED ||
			GetWeapon()->m_eWeaponType == WEAPONTYPE_BRASSKNUCKLE)
			maxDistanceToBeat = radius + nearPed->GetBoundRadius();
		else
			maxDistanceToBeat = radius + 0.1f + nearPed->GetBoundRadius();
		if (nearPed->IsPed()) {
			pedState = nearPed->m_nPedState;
			inVehicle = nearPed->bInVehicle;
			if (inVehicle)
				onBike = nearPed->m_pMyVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE;
		}
		if ((nearPed->bUsesCollision || pedState == PED_DEAD || (inVehicle && onBike)) &&
			(m_pedInObjective != FindPlayerPed() || nearPed == FindPlayerPed())) {
			hisCol = ((CPedModelInfo *)CModelInfo::GetModelInfo(nearPed->GetModelIndex()))
						 ->AnimatePedColModelSkinnedWorld((RslElementGroup *)nearPed->m_rslObject);
			// He can beat us
			if ((nearPed->GetBoundCentre() - touchedNodePos).MagnitudeSqr() < sq(maxDistanceToBeat)) {
				for (uint8 j = 0; j < hisCol->numSpheres; j++) {
					attackDistance = CVector(hisCol->spheres[j].center) - touchedNodePos;
					maxDistanceToBeat = hisCol->spheres[j].radius + radius;
					// We can beat him too
					if (attackDistance.MagnitudeSqr() < sq(maxDistanceToBeat)) {
						FightHitPed(nearPed, touchedNodePos, attackDistance, hisCol->spheres[j].surface.piece);
						pedFound = 1;
						break;
					}
				}
			}
			if (!pedFound && !fightWithWeapon) {
				extendedTouchPoint = touchedNodePos - GetPosition();
				if (DotProduct(nearPed->GetPosition() - GetPosition(), extendedTouchPoint) > 0.0f) {
					if (m_curFightMove == FIGHTMOVE_GROUNDKICK)
						extendedTouchPoint += tFightMoves[FIGHTMOVE_GROUNDKICK].extendReachMultiplier * GetForward();
					else {
						extendedTouchPoint.x *= tFightMoves[m_curFightMove].extendReachMultiplier;
						extendedTouchPoint.y *= tFightMoves[m_curFightMove].extendReachMultiplier;
					}
					extendedTouchPoint += GetPosition();
				}
			}
		}
	}
	if (m_fightState == FIGHTSTATE_NO_MOVE)
		m_fightState = FIGHTSTATE_1;
	m_vecHitLastPos = touchedNodePos;
	CVehicle *vehicle = (CVehicle *)CWorld::TestSphereAgainstWorld(
		touchedNodePos, radius, nil, false, true, false, false, false, false);
	if (!vehicle || vehicle->m_vehType != VEHICLE_TYPE_CAR)
		return false;
	DMAudio.PlayOneShot(m_audioEntityId, SOUND_FIGHT_45, GetWeapon()->m_eWeaponType << 8);
	uint8 piece = gaTempSphereColPoints[0].surfaceB.piece;
	float mass = vehicle->pHandling->GetMass();
	float damage = weaponInfo->m_nDamage * 0.01f;
	((CAutomobile *)vehicle)->VehicleDamage(mass * damage, piece);
	vehicle->OccupantsReactToDamage(this);
	return false;
}

void
CPed::FightHitPed(CPhysical *entity, CVector &touchPoint, CVector &dir, int16 piece)
{
	CPed *victim = (CPed *)entity;
	uint8 direction;
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(GetWeapon()->m_eWeaponType);

	if (victim && victim->IsPlayer() && victim->m_nPedState == PED_GETUP)
		return;

	bool fightingWithWeapon = false;
	uint8 damageMult = tFightMoves[m_curFightMove].damage * ((CGeneral::GetRandomNumber() & 1) + 2) + 1;

	if (weaponInfo->IsFlagSet(WEAPONFLAG_FIGHTMODE)) {
		fightingWithWeapon = true;
		if (m_curFightMove >= FIGHTMOVE_MELEE1) {
			damageMult = weaponInfo->m_nDamage;
			if (m_curFightMove == FIGHTMOVE_MELEE3 && GetWeapon()->m_eWeaponType != WEAPONTYPE_SCREWDRIVER)
				damageMult *= 5;
		}
	}

	if (IsPlayer()) {
		if (((CPlayerPed *)this)->m_bAdrenalineActive)
			damageMult = 20;
	} else if (!fightingWithWeapon) {
		damageMult = damageMult * m_pedStats->m_attackStrength;
	}

	float oldVictimHealth = victim->m_fHealth;
	CVector bloodPos = touchPoint + 0.5f * dir;
	CVector2D diff(GetPosition().x - victim->GetPosition().x, GetPosition().y - victim->GetPosition().y);
	if (victim)
		direction = victim->GetLocalDirection(diff);

	bool brassKnucklePunch = false;
	if (GetWeapon()->m_eWeaponType == WEAPONTYPE_BRASSKNUCKLE) {
		brassKnucklePunch = true;
		damageMult = damageMult * 1.5f;
	}

	if (victim) {
		victim->ReactToAttack(this);
		if (victim->IsPlayer() || GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED ||
			GetWeapon()->m_eWeaponType == WEAPONTYPE_BRASSKNUCKLE || fightingWithWeapon)
			victim->StartFightDefend(this, direction, tFightMoves[m_curFightMove].hitLevel, damageMult);
		else
			victim->StartFightDefend(this, direction, tFightMoves[m_curFightMove].hitLevel, 101);
		PlayHitSound(victim);
	}

	m_fightState = FIGHTSTATE_JUST_ATTACKED;
	CAnimBlendAssociation *assoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, tFightMoves[m_curFightMove].animId);
	if (assoc)
		assoc->speed = 0.6f;

	if (victim && victim->GetPedState() != PED_DIE && victim->GetPedState() != PED_DEAD) {
		if (fightingWithWeapon)
			victim->InflictDamage(this, GetWeapon()->m_eWeaponType, damageMult, (ePedPieceTypes)piece, direction);
		else
			victim->InflictDamage(this, WEAPONTYPE_UNARMED, damageMult * 3.0f, (ePedPieceTypes)piece, direction);
	}

	if (weaponInfo->m_AnimToPlay == ASSOCGRP_KNIFE && m_curFightMove >= FIGHTMOVE_MELEE1 && victim->GetIsOnScreen()) {
		dir /= 20.0f * dir.Magnitude();
		if (m_curFightMove == FIGHTMOVE_MELEE1)
			dir += -particleRightLen * GetRight() + particleUpLen * GetUp();
		else if (m_curFightMove == FIGHTMOVE_MELEE2)
			dir += particleRightLen * GetRight() + 2.0f * particleUpLen * GetUp();

		CParticle::AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, dir, NULL, 0.0f, 0, 0, 0, 0);
		CParticle::AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, dir, NULL, 0.0f, 0, 0, 0, 0);
		if (IsPlayer()) {
			CParticle::AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, dir, NULL, 0.0f, 0, 0, 0, 0);
			CParticle::AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, dir, NULL, 0.0f, 0, 0, 0, 0);
		}
		if (!(CGeneral::GetRandomNumber() & 3))
			CParticle::AddParticle((tParticleType)74, bloodPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.0f, 0, 0, 0, 0);
	} else if ((tFightMoves[m_curFightMove].hitLevel > HITLEVEL_MEDIUM || fightingWithWeapon) &&
		victim->GetIsOnScreen()) {
		dir /= 10.0f * dir.Magnitude();
		for (int16 i = 0; i < 4; i++)
			CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, dir, NULL, 0.0f, 0, 0, 0, 0);
	}

	if (!victim)
		return;

	if (!fightingWithWeapon && victim->GetPedState() != PED_FALL && victim->GetPedState() != PED_DIE &&
		victim->GetPedState() != PED_DEAD) {
		if (victim->m_fHealth > 0.0f &&
			(victim->m_fHealth < 30.0f && oldVictimHealth > 30.0f ||
				GetWeapon()->m_eWeaponType != WEAPONTYPE_UNARMED &&
					GetWeapon()->m_eWeaponType != WEAPONTYPE_BRASSKNUCKLE && IsPlayer() ||
				victim->m_pedStats->m_flags & STAT_ONE_HIT_KNOCKDOWN || brassKnucklePunch)) {
			victim->SetFall(0, (AnimationId)(direction + ANIM_STD_HIGHIMPACT_FRONT), 0);
			if (victim->m_nPedState == PED_FALL)
				victim->bIsStanding = false;
		}
	}

	if (victim->m_nPedState == PED_DIE || !victim->bIsStanding) {
		dir = victim->GetPosition() - GetPosition();
		dir.z = 0.0f;
		dir.Normalise();
		dir.z = 1.0f;
		victim->bIsStanding = false;

		float moveMult = 1.0f;
		if (fightingWithWeapon) {
			moveMult = Min(1.0f, damageMult * 0.02f);
		} else if (m_curFightMove == FIGHTMOVE_GROUNDKICK) {
			moveMult = Min(4.0f, damageMult * 0.6f);
		} else if (victim->m_nPedState == PED_DIE && damageMult < 20) {
			moveMult = Min(14.0f, damageMult * 2.0f);
		} else {
			moveMult = damageMult;
		}
		victim->ApplyMoveForce(moveMult * 0.6f * dir);
	}

	if (GetWeapon()->m_eWeaponType == WEAPONTYPE_KNIFE || GetWeapon()->m_eWeaponType == WEAPONTYPE_KATANA ||
		GetWeapon()->m_eWeaponType == WEAPONTYPE_MACHETE || GetWeapon()->m_eWeaponType == WEAPONTYPE_CHAINSAW) {
		if (victim->m_nPedType == PEDTYPE_COP)
			CEventList::RegisterEvent(EVENT_ASSAULT_NASTYWEAPON_POLICE, EVENT_ENTITY_PED, victim, this, 2000);
		else
			CEventList::RegisterEvent(EVENT_ASSAULT_NASTYWEAPON, EVENT_ENTITY_PED, victim, this, 2000);
	} else {
		if (victim->m_nPedType == PEDTYPE_COP)
			CEventList::RegisterEvent(EVENT_ASSAULT_POLICE, EVENT_ENTITY_PED, victim, this, 2000);
		else
			CEventList::RegisterEvent(EVENT_ASSAULT, EVENT_ENTITY_PED, victim, this, 2000);
	}
}

void
CPed::FinishFightMoveCB(CAnimBlendAssociation *animAssoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	if (animAssoc->animId != tFightMoves[ped->m_curFightMove].animId)
		return;
	ped->m_fightState = FIGHTSTATE_MOVE_FINISHED;
	animAssoc->blendDelta = -1000.0f;
	if (ped->IsPlayer() && ((CPlayerPed *)ped)->m_bFreeAim) {
		ped->SetWeaponLockOnTarget(((CPlayerPed *)ped)->m_pFreeAimTarget);
		ped->SetPointGunAt(((CPlayerPed *)ped)->m_pFreeAimTarget);
	}
}

void
SetFightMoves(FightMove *moves)
{
	tFightMoves = moves;
} // 0x1C1560

void
CPed::SetInvestigateEvent(eEventType event, CVector2D pos, float distanceToCountDone, uint16 time, float angle)
{
	if (!IsPedInControl() || CharCreatedBy == MISSION_CHAR)
		return;
	SetStoredState();
	bFindNewNodeAfterStateRestore = false;
	SetPedState(PED_INVESTIGATE);
	m_chatTimer = CTimer::GetTimeInMilliseconds() + time;
	m_eventType = event;
	m_eventOrThreat = pos;
	m_distanceToCountSeekDone = distanceToCountDone;
	m_fAngleToEvent = angle;
	if (m_eventType < EVENT_ICECREAM)
		CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_HANDSCOWER, 4.0f);
	else
		m_lookTimer = 0;
}

void
CPed::InvestigateEvent()
{
	CAnimBlendAssociation *animAssoc;

	if (m_nWaitState == WAITSTATE_TURN180)
		return;

	if (CTimer::GetTimeInMilliseconds() > m_chatTimer) {
		if (!m_chatTimer) {
			ClearInvestigateEvent();
		} else {
			if (m_eventType < EVENT_UNK)
				SetWaitState(WAITSTATE_TURN180, NULL);
			m_chatTimer = 0;
		}
		return;
	}

	CVector2D vecDist(m_eventOrThreat.x - GetPosition().x, m_eventOrThreat.y - GetPosition().y);
	float distSqr = vecDist.MagnitudeSqr();
	if (sq(m_distanceToCountSeekDone) < distSqr) {
		m_vecSeekPos.x = m_eventOrThreat.x;
		m_vecSeekPos.y = m_eventOrThreat.y;
		m_vecSeekPos.z = GetPosition().z;
		Seek();

		if (m_eventType < EVENT_ICECREAM) {
			if (sq(m_distanceToCountSeekDone + 5.0f) < distSqr) {
				SetMoveState(PEDMOVE_RUN);
				return;
			}
		}
		if (m_eventType <= EVENT_EXPLOSION || m_eventType >= EVENT_SHOPSTALL || distSqr > sq(1.2f)) {
			SetMoveState(PEDMOVE_WALK);
		} else {
			bool willStandStill = false;
			for (int16 i = 0; i < m_numNearPeds; i++) {
				vecDist.x = m_eventOrThreat.x - m_nearPeds[i]->GetPosition().x;
				vecDist.y = m_eventOrThreat.y - m_nearPeds[i]->GetPosition().y;
				distSqr = vecDist.MagnitudeSqr();
				if (distSqr < sq(0.4f)) {
					SetMoveState(PEDMOVE_STILL);
					willStandStill = true;
					break;
				}
			}
			if (!willStandStill)
				SetMoveState(PEDMOVE_WALK);
		}
	} else {
		m_fRotationDest = atan2f(-vecDist.x, vecDist.y);
		SetMoveState(PEDMOVE_STILL);
		switch (m_eventType) {
		case EVENT_DEAD_PED:
		case EVENT_HIT_AND_RUN:
		case EVENT_HIT_AND_RUN_COP:
			if (CTimer::GetTimeInMilliseconds() > m_lookTimer) {
				animAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_ROADCROSS);
				if (animAssoc) {
					animAssoc->blendDelta = -8.0f;
					animAssoc->flags |= ASSOC_DELETEFADEDOUT;
					if (m_pEventEntity)
						SetLookFlag(m_pEventEntity, true);
					SetLookTimer(CGeneral::GetRandomNumberInRange(1500, 4000));
				} else if (CGeneral::GetRandomNumber() & 3) {
					ClearLookFlag();
					CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_ROADCROSS, 4.0f);
					SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));
					Say(SOUND_PED_CHAT_EVENT);
				} else {
					ClearInvestigateEvent();
				}
			}
			break;
		case EVENT_FIRE:
		case EVENT_EXPLOSION:
			if (bHasACamera) {
				if (CTimer::GetTimeInMilliseconds() > m_lookTimer) {
					animAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_IDLE_CAM);
					if (!animAssoc)
						animAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_IDLE);

					if (animAssoc && animAssoc->animId == ANIM_STD_IDLE_CAM) {
						CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 4.0f);
						SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));
					} else if (CGeneral::GetRandomNumber() & 3) {
						CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_CAM, 4.0f);
						SetLookTimer(CGeneral::GetRandomNumberInRange(2500, 5000));
						if (!CGame::germanGame)
							Say(SOUND_PED_CHAT_EVENT);
					} else {
						m_chatTimer = 0;
					}
				}
			} else if (CTimer::GetTimeInMilliseconds() > m_lookTimer) {
				animAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_IDLE);
				if (!animAssoc)
					animAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_IDLE_HBHB);
				if (!animAssoc)
					animAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_XPRESS_SCRATCH);

				if (animAssoc && animAssoc->animId == ANIM_STD_IDLE) {
					if (CGeneral::GetRandomNumber() & 1)
						CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_HBHB, 4.0f);
					else
						CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
					SetLookTimer(CGeneral::GetRandomNumberInRange(1500, 4000));
				} else if (animAssoc && animAssoc->animId == ANIM_STD_IDLE_HBHB) {
					animAssoc->blendDelta = -8.0f;
					animAssoc->flags |= ASSOC_DELETEFADEDOUT;
					if (CGeneral::GetRandomNumber() & 1)
						CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 4.0f);
					else
						CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
					SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));
				} else {
					if (CGeneral::GetRandomNumber() & 1)
						CAnimManager::BlendAnimation(GetClump(), m_animGroup, ANIM_STD_IDLE, 4.0f);
					else
						CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_IDLE_HBHB, 4.0f);
					SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));
				}
				if (!CGame::germanGame)
					Say(SOUND_PED_CHAT_EVENT);
			}
			break;
		case EVENT_ICECREAM:
		case EVENT_SHOPSTALL:
			m_fRotationDest = m_fAngleToEvent;
			if (CTimer::GetTimeInMilliseconds() > m_lookTimer) {
				if (!m_lookTimer) {
					CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_ROADCROSS, 4.0f);
					SetLookTimer(CGeneral::GetRandomNumberInRange(1000, 2500));
				} else {
					animAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_ROADCROSS);
					if (animAssoc) {
						animAssoc->blendDelta = -8.0f;
						animAssoc->flags |= ASSOC_DELETEFADEDOUT;
						if (m_eventType == EVENT_ICECREAM)
							CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_ATM, 4.0f);
						else
							CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_XPRESS_SCRATCH, 4.0f);
						SetLookTimer(CGeneral::GetRandomNumberInRange(2000, 5000));
					} else {
						animAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_CHAT);
						if (animAssoc) {
							animAssoc->blendDelta = -8.0f;
							animAssoc->flags |= ASSOC_DELETEFADEDOUT;
							ClearInvestigateEvent();
						} else {
							animAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_XPRESS_SCRATCH);
							if (animAssoc) {
								animAssoc->blendDelta = -8.0f;
								animAssoc->flags |= ASSOC_DELETEFADEDOUT;
								ClearInvestigateEvent();
							} else
								ClearInvestigateEvent();
						}
					}
				}
			}
			break;
		}
	}
}

void
CPed::ClearInvestigateEvent()
{
	CAnimBlendAssociation *animAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_ROADCROSS);
	if (!animAssoc)
		animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_XPRESS_SCRATCH);
	if (!animAssoc)
		animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_IDLE_HBHB);
	if (!animAssoc)
		animAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_CHAT);
	if (animAssoc) {
		animAssoc->blendDelta = -8.0f;
		animAssoc->flags |= ASSOC_DELETEFADEDOUT;
	}
	if (m_eventType > EVENT_EXPLOSION)
		m_chatTimer = CTimer::GetTimeInMilliseconds() + 15000;
	bGonnaInvestigateEvent = false;
	m_pEventEntity = NULL;
	ClearLookFlag();
	RestorePreviousState();
	if (m_nMoveState == PEDMOVE_NONE || m_nMoveState == PEDMOVE_STILL)
		SetMoveState(PEDMOVE_WALK);
}

// name ours
//! MAYBE: a helper of ours, whether the original had one is not known
static inline bool
ArmourHelpsAgainst(eWeaponType method)
{
	if (method == WEAPONTYPE_DROWNING || method == WEAPONTYPE_FALL)
		return false;
	return true;
}

bool
CPed::InflictDamage(void *damagedByPtr, eWeaponType method, float damage, ePedPieceTypes pedPiece, uint8 direction)
{
	CEntity *damagedBy = (CEntity *)damagedByPtr;
	float dieDelta = 4.0f;
	float dieSpeed = 0.0f;
	AnimationId dieAnim = ANIM_STD_KO_FRONT;
	bool headShot = false;
	bool willLinger = false;
	if (damagedBy == FindPlayerPed() && damagedBy != this && damage > 3.0f)
		++CWorld::Players[CWorld::PlayerInFocus].m_nHavocLevel;
	if (this == FindPlayerPed()) {
		if (!FindPlayerPed()->m_bCanBeDamaged)
			return false;
		if (damagedBy && damagedBy->IsPed() && ((CPed *)damagedBy)->m_nPedType == -1)
			return false;
		if ((method == WEAPONTYPE_MOLOTOV || method == WEAPONTYPE_FLAMETHROWER) &&
			CWorld::Players[CWorld::PlayerInFocus].m_bFireproof)
			return false;
		FindPlayerPed()->AnnoyPlayerPed(false);
	}
	if (GetPedState() == PED_DIE || GetPedState() == PED_DEAD)
		return false;
	if (method == WEAPONTYPE_DROWNING && !bDrownsInWater)
		return false;
	if (!bUsesCollision && (!bInVehicle || m_nPedState != PED_DRIVING) && method != WEAPONTYPE_DROWNING)
		return false;
	if (bOnlyDamagedByPlayer && damagedBy != FindPlayerPed() && damagedBy != FindPlayerVehicle() &&
		method != WEAPONTYPE_DROWNING && method != WEAPONTYPE_EXPLOSION)
		return false;
	if (IsPlayer())
		damage *= 0.33f;
	else
		damage *= m_pedStats->m_defendWeakness;
	if (!IsPlayer() &&
		(method == WEAPONTYPE_SCREWDRIVER || method == WEAPONTYPE_KNIFE || method == WEAPONTYPE_CLEAVER ||
			method == WEAPONTYPE_MACHETE || method == WEAPONTYPE_KATANA || method == WEAPONTYPE_CHAINSAW))
		m_bleedCounter = 200;
	bool detectDieAnim = true;
	if (m_nPedState == PED_GETUP) {
		if (!IsPedHeadAbovePos(-0.3f)) {
			if (RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_FRONTAL))
				dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
			else
				dieAnim = ANIM_STD_HIT_FLOOR;
			dieDelta *= 2.0f;
			dieSpeed = 0.5f;
			detectDieAnim = false;
		}
	} else if (m_nPedState == PED_FALL) {
		CAnimBlendAssociation *fallAssoc =
			RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_PARTIAL);
		if (fallAssoc && !fallAssoc->IsRunning()) {
			if (fallAssoc->flags & ASSOC_FRONTAL)
				dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
			else
				dieAnim = ANIM_STD_HIT_FLOOR;
			dieDelta *= 2.0f;
			dieSpeed = 0.5f;
		} else {
			if (fallAssoc && fallAssoc->blendDelta >= 0.0f)
				dieAnim = ANIM_STD_NUM;
			else
				dieAnim = ANIM_STD_KO_FRONT;
		}
		detectDieAnim = false;
	}
	if (detectDieAnim) {
		switch (method) {
		case WEAPONTYPE_UNARMED:
		case WEAPONTYPE_BRASSKNUCKLE:
			if (bMeleeProof)
				return false;
			if (m_nPedState == PED_FALL) {
				if (!IsPedHeadAbovePos(-0.3f)) {
					if (RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_FRONTAL))
						dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
					else
						dieAnim = ANIM_STD_HIT_FLOOR;
					dieDelta = dieDelta * 2.0f;
					dieSpeed = 0.5f;
				} else {
					dieAnim = ANIM_STD_NUM;
				}
			} else {
				switch (direction) {
				case 0: dieAnim = ANIM_STD_HIGHIMPACT_FRONT; break;
				case 1: dieAnim = ANIM_STD_HIGHIMPACT_LEFT; break;
				case 2: dieAnim = ANIM_STD_HIGHIMPACT_BACK; break;
				case 3: dieAnim = ANIM_STD_HIGHIMPACT_RIGHT; break;
				}
			}
			break;
		case WEAPONTYPE_SCREWDRIVER:
		case WEAPONTYPE_GOLFCLUB:
		case WEAPONTYPE_NIGHTSTICK:
		case WEAPONTYPE_KNIFE:
		case WEAPONTYPE_BASEBALLBAT:
		case WEAPONTYPE_HAMMER:
		case WEAPONTYPE_CLEAVER:
		case WEAPONTYPE_MACHETE:
		case WEAPONTYPE_KATANA:
		case WEAPONTYPE_CHAINSAW:
			if (bMeleeProof)
				return false;
			if (method == WEAPONTYPE_KATANA && damagedBy == FindPlayerPed() &&
				FindPlayerPed()->m_nPedState == PED_FIGHT &&
				(FindPlayerPed()->m_curFightMove == FIGHTMOVE_MELEE1 ||
					FindPlayerPed()->m_curFightMove == FIGHTMOVE_MELEE2) &&
				(!(CGeneral::GetRandomNumber() & 3) || FindPlayerPed()->unk_BAC)) {
				dieAnim = ANIM_STD_KO_SHOT_FACE;
				RemoveBodyPart(PED_HEAD, direction);
				willLinger = true;
				headShot = true;
			} else {
				if (m_nPedState == PED_FALL) {
					if (!IsPedHeadAbovePos(-0.3f)) {
						if (RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)m_rslObject, ASSOC_FRONTAL))
							dieAnim = ANIM_STD_HIT_FLOOR_FRONT;
						else
							dieAnim = ANIM_STD_HIT_FLOOR;
						dieDelta = dieDelta * 2.0f;
						dieSpeed = 0.5f;
					} else {
						dieAnim = ANIM_STD_NUM;
					}
				} else if (damagedBy == FindPlayerPed() && FindPlayerPed()->m_curFightMove == FIGHTMOVE_MELEE2) {
					dieAnim = ANIM_STD_KO_SHOT_FACE;
				} else if (damagedBy == FindPlayerPed() && FindPlayerPed()->m_curFightMove == FIGHTMOVE_MELEE3) {
					dieAnim = ANIM_STD_KO_SHOT_STOMACH;
				} else {
					switch (direction) {
					case 0: dieAnim = ANIM_STD_HIGHIMPACT_FRONT; break;
					case 1: dieAnim = ANIM_STD_HIGHIMPACT_LEFT; break;
					case 2: dieAnim = ANIM_STD_HIGHIMPACT_BACK; break;
					case 3: dieAnim = ANIM_STD_HIGHIMPACT_RIGHT; break;
					}
				}
			}
			break;
		case WEAPONTYPE_COLT45:
		case WEAPONTYPE_SHOTGUN:
		case WEAPONTYPE_STUBBY_SHOTGUN:
		case WEAPONTYPE_SPAS12_SHOTGUN:
		case WEAPONTYPE_TEC9:
		case WEAPONTYPE_UZI:
		case WEAPONTYPE_SILENCED_INGRAM:
		case WEAPONTYPE_MP5:
		case WEAPONTYPE_M4:
		case WEAPONTYPE_RUGER:
		case WEAPONTYPE_SNIPERRIFLE:
		case WEAPONTYPE_LASERSCOPE:
		case WEAPONTYPE_M60:
		case WEAPONTYPE_MINIGUN:
		case WEAPONTYPE_UZI_DRIVEBY:
			if (bBulletProof)
				return false;
			int32 dontRemoveLimb;
			if (IsPlayer() || bNoCriticalHits)
				dontRemoveLimb = 1;
			else if (method == WEAPONTYPE_M4 || method == WEAPONTYPE_RUGER || method == WEAPONTYPE_SNIPERRIFLE ||
				method == WEAPONTYPE_LASERSCOPE || method == WEAPONTYPE_M60)
				dontRemoveLimb = 0;
			else if (method == WEAPONTYPE_SHOTGUN)
				dontRemoveLimb = CGeneral::GetRandomNumber() & 7;
			else
				dontRemoveLimb = CGeneral::GetRandomNumber() & 15;
			if (dontRemoveLimb) {
				if (method == WEAPONTYPE_SHOTGUN) {
					switch (direction) {
					case 0: dieAnim = ANIM_STD_HIGHIMPACT_FRONT; break;
					case 1: dieAnim = ANIM_STD_HIGHIMPACT_LEFT; break;
					case 2: dieAnim = ANIM_STD_HIGHIMPACT_BACK; break;
					case 3: dieAnim = ANIM_STD_HIGHIMPACT_RIGHT; break;
					}
				} else
					dieAnim = ANIM_STD_KO_FRONT;
				willLinger = false;
			} else {
				switch (pedPiece) {
				case PEDPIECE_HEAD:
					dieAnim = ANIM_STD_KO_SHOT_FACE;
					RemoveBodyPart(PED_HEAD, direction);
					willLinger = true;
					headShot = true;
					break;
				case PEDPIECE_TORSO:
					dieAnim = ANIM_STD_KO_FRONT;
					willLinger = false;
					break;
				case PEDPIECE_MID:
					dieAnim = ANIM_STD_KO_SHOT_STOMACH;
					willLinger = false;
					break;
				case PEDPIECE_LEFTARM:
					dieAnim = ANIM_STD_KO_SHOT_ARM_L;
					RemoveBodyPart(PED_UPPERARML, direction);
					willLinger = true;
					break;
				case PEDPIECE_RIGHTARM:
					dieAnim = ANIM_STD_KO_SHOT_ARM_R;
					RemoveBodyPart(PED_UPPERARMR, direction);
					willLinger = true;
					break;
				case PEDPIECE_LEFTLEG:
					dieAnim = ANIM_STD_KO_SHOT_LEG_L;
					RemoveBodyPart(PED_UPPERLEGL, direction);
					willLinger = true;
					break;
				case PEDPIECE_RIGHTLEG:
					dieAnim = ANIM_STD_KO_SHOT_LEG_R;
					RemoveBodyPart(PED_UPPERLEGR, direction);
					willLinger = true;
					break;
				}
			}
			break;
		case WEAPONTYPE_FLAMETHROWER:
			if (bFireProof)
				return false;
			dieAnim = ANIM_STD_KO_FRONT;
			break;
		case WEAPONTYPE_GRENADE:
		case WEAPONTYPE_ROCKETLAUNCHER:
		case WEAPONTYPE_EXPLOSION:
			if (bExplosionProof)
				return false;
			if (CGame::nastyGame && !IsPlayer() && !bInVehicle && damage + 1.0f > m_fArmour + m_fHealth) {
				uint16 random = CGeneral::GetRandomNumber();
				if (random & 1)
					RemoveBodyPart(PED_UPPERARML, direction);
				if (random & 2)
					RemoveBodyPart(PED_UPPERLEGR, direction);
				if (random & 4)
					RemoveBodyPart(PED_HEAD, direction);
				if (random & 8)
					RemoveBodyPart(PED_UPPERARMR, direction);
				if (random & 0x10)
					RemoveBodyPart(PED_UPPERLEGL, direction);
				if (bBodyPartJustCameOff)
					willLinger = true;
			}
			// fall through
		case WEAPONTYPE_MOLOTOV:
			if (bExplosionProof)
				return false;
			switch (direction) {
			case 0: dieAnim = ANIM_STD_HIGHIMPACT_FRONT; break;
			case 1: dieAnim = ANIM_STD_HIGHIMPACT_LEFT; break;
			case 2: dieAnim = ANIM_STD_HIGHIMPACT_BACK; break;
			case 3: dieAnim = ANIM_STD_HIGHIMPACT_RIGHT; break;
			}
			break;
		case WEAPONTYPE_RAMMEDBYCAR:
		case WEAPONTYPE_RUNOVERBYCAR: {
			uint8 random = CGeneral::GetRandomNumber() & 3;
			if (bCollisionProof)
				return false;
			switch (direction) {
			case 0:
				if (pedPiece == PEDPIECE_LEFTARM && random > 1 || pedPiece == PEDPIECE_MID && random == 1)
					dieAnim = ANIM_STD_HIGHIMPACT_LEFT;
				else if (pedPiece == PEDPIECE_RIGHTARM && random > 1 || pedPiece == PEDPIECE_MID && random == 2)
					dieAnim = ANIM_STD_HIGHIMPACT_RIGHT;
				else
					dieAnim = ANIM_STD_HIGHIMPACT_FRONT;
				break;
			case 1:
				if (m_nPedState == PED_DIVE_AWAY)
					dieAnim = ANIM_STD_SPINFORWARD_LEFT;
				else
					dieAnim = ANIM_STD_HIGHIMPACT_LEFT;
				break;
			case 2:
				if (pedPiece == PEDPIECE_LEFTARM && random > 1 || pedPiece == PEDPIECE_MID && random == 1)
					dieAnim = ANIM_STD_SPINFORWARD_LEFT;
				else if (pedPiece == PEDPIECE_RIGHTARM && random > 1 || pedPiece == PEDPIECE_MID && random == 2)
					dieAnim = ANIM_STD_SPINFORWARD_RIGHT;
				else
					dieAnim = ANIM_STD_HIGHIMPACT_BACK;
				break;
			case 3:
				if (m_nPedState == PED_DIVE_AWAY)
					dieAnim = ANIM_STD_SPINFORWARD_RIGHT;
				else
					dieAnim = ANIM_STD_HIGHIMPACT_RIGHT;
				break;
			}
			if (damagedBy && pedPiece != PEDPIECE_TORSO) {
				CVehicle *vehicle = (CVehicle *)damagedBy;
				if (method == WEAPONTYPE_RAMMEDBYCAR) {
					float vehSpeed = vehicle->m_vecMoveSpeed.Magnitude();
					dieDelta = vehSpeed * 8.0f + 4.0f;
				} else {
					float vehSpeed = vehicle->m_vecMoveSpeed.Magnitude();
					dieDelta = vehSpeed * 12.0f + 4.0f;
					dieSpeed = vehSpeed * 16.0f + 1.0f;
				}
			}
			if (dieSpeed > 2.0f)
				dieSpeed = 2.0f;
		} break;
		case WEAPONTYPE_DROWNING: dieAnim = ANIM_STD_DROWN; break;
		case WEAPONTYPE_FALL:
			if (bCollisionProof)
				return false;
			switch (direction) {
			case 0: dieAnim = ANIM_STD_HIGHIMPACT_FRONT; break;
			case 1: dieAnim = ANIM_STD_HIGHIMPACT_LEFT; break;
			case 2: dieAnim = ANIM_STD_HIGHIMPACT_BACK; break;
			case 3: dieAnim = ANIM_STD_HIGHIMPACT_RIGHT; break;
			}
			break;
		}
	}
	if (m_fArmour != 0.0f && ArmourHelpsAgainst(method)) {
		if (this == FindPlayerPed())
			CWorld::Players[CWorld::PlayerInFocus].m_nTimeLastArmourLoss = CTimer::GetTimeInMilliseconds();

		if (m_fArmour <= damage) {
			damage -= m_fArmour;
			m_fArmour = 0.0f;
		} else {
			m_fArmour -= damage;
			damage = 0.0f;
		}
	}

	if (damage != 0.0f) {
		if (this == FindPlayerPed())
			CWorld::Players[CWorld::PlayerInFocus].m_nTimeLastHealthLoss = CTimer::GetTimeInMilliseconds();

		m_lastWepDam = method;
		m_lastDamEntity = damagedBy;
	}

	if (method == WEAPONTYPE_FALL &&
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_STD_ROLLOUT_LHS) &&
		m_fHealth >= 1.0f && m_fHealth - damage < 5.0f) {
		m_fHealth = Min(m_fHealth, 5.0f);
	} else if (m_fHealth - damage > 1.0f && !willLinger) {
		m_fHealth -= damage;
	} else if (!bInVehicle) {
		m_fHealth = 0.0f;
		SetDie(dieAnim, dieDelta, dieSpeed);

		if (damagedBy == FindPlayerPed() || damagedBy && damagedBy == FindPlayerVehicle()) {
			CDarkel::RegisterKillByPlayer(this, method, headShot);
			CWorld::Players[CWorld::PlayerInFocus].m_nHavocLevel += 10;
			CWorld::Players[CWorld::PlayerInFocus].m_fMediaAttention += 5.0f;
			m_threatEntity = FindPlayerPed();
		} else {
			CDarkel::RegisterKillNotByPlayer(this, method);
		}
		if (method == WEAPONTYPE_DROWNING) {
			bIsInTheAir = false;
			if (this == FindPlayerPed())
				CStats::TimesDrowned++;
		}
		return true;
	} else if (method == WEAPONTYPE_DROWNING) {
		m_fHealth = 0.0f;
		if (this == FindPlayerPed())
			m_pMyVehicle->SetStatus(STATUS_WRECKED);

		SetDie(ANIM_STD_NUM, 4.0f, 0.0f);
		if (this == FindPlayerPed())
			CStats::TimesDrowned++;
		return true;
	} else {
		if (m_pMyVehicle && !(bNoCriticalHits && m_pMyVehicle->m_vehType != VEHICLE_TYPE_BIKE)) {
			CVehicle *pVehicle = m_pMyVehicle;
			bool bDone = false;
			if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
				m_fHealth = 0.0f;
				((CBike *)pVehicle)->KnockOffRider(method, direction, this, false);
				bDone = true;
			} else {
				if (pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_CAR) {
					if (m_pMyVehicle->pDriver == this) {
						if (m_pMyVehicle->GetStatus() == STATUS_SIMPLE) {
							m_pMyVehicle->SetStatus(STATUS_PHYSICS);
							CCarCtrl::SwitchVehicleToRealPhysics(m_pMyVehicle);
						}
						m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
						m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
						m_pMyVehicle->AutoPilot.m_nTempAction = TEMPACT_HANDBRAKESTRAIGHT;
						m_pMyVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
					}
				}
				if (m_pMyVehicle->CanPedExitCar(true)) {
					SetObjective(OBJECTIVE_LEAVE_CAR_AND_DIE, m_pMyVehicle);
				} else {
					m_fHealth = 0.0f;
					if (m_pMyVehicle && m_pMyVehicle->pDriver == this) {
						SetRadioStation();
						m_pMyVehicle->SetStatus(STATUS_ABANDONED);
					}
					SetDie(dieAnim, dieDelta, dieSpeed);

					if (damagedBy == FindPlayerPed() && damagedBy != this) {
						CWorld::Players[CWorld::PlayerInFocus].m_nHavocLevel += 10;
						CWorld::Players[CWorld::PlayerInFocus].m_fMediaAttention += 5.0f;
					}
				}
			}

			for (int16 i = 0; i < 8; i++) {
				CPed *passenger = pVehicle->pPassengers[i];
				if (passenger && passenger != this && damagedBy)
					passenger->ReactToAttack(damagedBy);
			}

			CPed *driverOfVeh = pVehicle->pDriver;
			if (driverOfVeh && driverOfVeh != this && damagedBy)
				driverOfVeh->ReactToAttack(damagedBy);

			if (damagedBy == FindPlayerPed() || damagedBy && damagedBy == FindPlayerVehicle()) {
				CDarkel::RegisterKillByPlayer(this, method, headShot);
				m_threatEntity = FindPlayerPed();
			} else {
				CDarkel::RegisterKillNotByPlayer(this, method);
			}
			if (bDone)
				return true;
		}
		m_fHealth = 1.0f;
	}
	return false;
}

void
CPed::RemoveBodyPart(int32 nodeId, int8 direction)
{
	if (!m_pFrames[nodeId]->hanimFrame) {
		debug("Trying to remove ped component");
		return;
	}
	if (CGame::nastyGame) {
		if (GetIsOnScreen()) {
			CVector pos(0.0f, 0.0f, 0.0f);
			m_pedIK.GetComponentPosition(pos, nodeId);
			CParticle::AddParticle((tParticleType)74, pos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.1f, 0, 0, 0, 0);
			for (uint8 i = 0; i < 16; i++)
				CParticle::AddParticle((tParticleType)7, pos, CVector(0.0f, 0.0f, 0.03f), NULL, 0.0f, 0, 0, 0, 0);
		}
		if (nodeId == PED_HEAD)
			bBodyPartJustCameOff = true;
		m_bodyPartBleeding = nodeId;
	}
}

bool
CPed::IsPedHeadAbovePos(float zOffset)
{
	CVector pos(0.0f, 0.0f, 0.0f);
	TransformToNode(pos, PED_HEAD);
	if (GetPosition().z + zOffset < pos.z)
		return true;
	return false;
}

bool
CPed::GetPedBoneWorldPosition(CVector &pos, int32 node) const
{
	CVector result(0.0f, 0.0f, 0.0f);
	if (node < 1 || node > 17) {
		pos = result;
		return false;
	} else {
		RslTAnimTree *hier = GetAnimTreeFromSkinElementGroup((RslElementGroup *)m_rslObject);
		int32 index = RslTAnimIDGetIndex(hier, m_pFrames[node]->nodeID);
		RslMatrix *matrices = RslTAnimTreeGetMatrixArray(hier);
		RslV3TransformPoints(&result, &result, 1, &matrices[index]);
		pos = result;
		return true;
	}
}

bool
CPed::PlacePedOnDryLand()
{
	float waterLevel = 0.0f;

	CWaterLevel::GetWaterLevelNoWaves(px, py, pz, &waterLevel);

	CVector potentialGround = GetPosition();
	potentialGround.z = waterLevel;

	if (!CWorld::TestSphereAgainstWorld(potentialGround, 5.0f, NULL, true, false, false, false, false, false))
		return false;

	potentialGround = gaTempSphereColPoints[0].point;
	CVector potentialGroundDist = potentialGround - GetPosition();
	potentialGroundDist.z = 0.0f;
	potentialGroundDist.Normalise();

	CVector posToCheck = potentialGround + potentialGroundDist * 0.5f;
	posToCheck.z = waterLevel + 3.0f;
	CColPoint foundCol;
	CEntity *foundEnt = NULL;
	if (CWorld::ProcessVerticalLine(
			posToCheck, waterLevel - 1.0f, foundCol, foundEnt, true, true, false, true, false, false, NULL) &&
		foundCol.GetPoint().z >= waterLevel) {
		SetPosition(posToCheck.x, posToCheck.y, foundCol.GetPoint().z + 0.8f);
		SetIsStanding(true);
		SetWasStanding(true);
		return true;
	}
	posToCheck = GetPosition() + potentialGroundDist * 5.0f;
	posToCheck.z = waterLevel + 3.0f;
	if (CWorld::ProcessVerticalLine(
			posToCheck, waterLevel - 1.0f, foundCol, foundEnt, true, true, false, true, false, false, NULL) &&
		foundCol.GetPoint().z >= waterLevel) {
		SetPosition(posToCheck.x, posToCheck.y, foundCol.GetPoint().z + 0.8f);
		SetIsStanding(true);
		SetWasStanding(true);
		return true;
	}
	return false;
}

void
CPed::CollideWithPed(CPed *collideWith)
{
	CAnimBlendAssociation *animAssoc;
	AnimationId animToPlay;

	bool weAreMissionChar = CharCreatedBy == MISSION_CHAR;
	bool heIsMissionChar = collideWith->CharCreatedBy == MISSION_CHAR;
	CVector posDiff = collideWith->GetPosition() - GetPosition();
	int waitTime = 0;

	if (!weAreMissionChar && collideWith->IsPlayer() && collideWith->m_nPedState == PED_MAKE_CALL) {
		bool isRunning = false;
		if (GetMoveState() == PEDMOVE_RUN || GetMoveState() == PEDMOVE_SPRINT)
			isRunning = true;
		SetFindPathAndFlee(collideWith, 5000);
		if (!isRunning)
			SetMoveState(PEDMOVE_WALK);
		return;
	}
	if (m_nWaitState == WAITSTATE_SUN_BATHE_IDLE) {
		SetGetUp();
		return;
	}
	if (collideWith->m_nWaitState == WAITSTATE_SUN_BATHE_IDLE) {
		collideWith->SetGetUp();
		return;
	}

	bool weDontLookToHim = false;
	if (DotProduct(posDiff, GetForward()) > 0.0f)
		weDontLookToHim = true;
	bool heLooksToUs = false;
	if (DotProduct(posDiff, collideWith->GetForward()) < 0.0f)
		heLooksToUs = true;

	if (GetMoveState() == PEDMOVE_NONE || GetMoveState() == PEDMOVE_STILL) {
		if (!IsPedInControl())
			return;
		if (collideWith->GetMoveState() == PEDMOVE_NONE || collideWith->GetMoveState() == PEDMOVE_STILL)
			return;

		if (m_nPedType == collideWith->m_nPedType && m_nPedType != PEDTYPE_CIVMALE && m_nPedType != PEDTYPE_CIVFEMALE) {
			if (heLooksToUs && collideWith->m_nPedState != PED_STEP_AWAY && m_nPedState != PED_STEP_AWAY &&
				CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {
				SetEvasiveStep(collideWith, 1);
				m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 3000;
			}
		} else if (!weAreMissionChar && heLooksToUs && m_pedStats->m_fear > 100 - collideWith->m_pedStats->m_temper) {
			if (CGeneral::GetRandomNumber() & 1 && CTimer::GetTimeInMilliseconds() < m_nPedStateTimer) {
				SetEvasiveStep(collideWith, 2);
				m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 3000;
			} else if (collideWith->m_nMoveState > PEDMOVE_WALK) {
				waitTime = 2000;
				SetWaitState(WAITSTATE_PLAYANIM_DUCK, &waitTime);
			}
		}
	} else if (IsPlayer() && ((CPlayerPed *)this)->m_fMoveSpeed > 1.8f ||
		!IsPlayer() && !(heIsMissionChar && weAreMissionChar) &&
			(GetMoveState() == PEDMOVE_RUN || GetMoveState() == PEDMOVE_SPRINT) &&
			!(m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION && m_pedInObjective == collideWith) &&
			!(collideWith->m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION &&
				collideWith->m_pedInObjective == this)) {
		if (!heIsMissionChar && collideWith->m_pedStats->m_defendWeakness > 1.5f &&
			m_pedStats->m_defendWeakness > collideWith->m_pedStats->m_defendWeakness) {
			if (DotProduct(posDiff, collideWith->GetRight()) > 0.0f) {
				ApplyMoveForce(GetRight() + CVector(0.0f, 0.0f, 0.1f));
				if (heLooksToUs)
					animToPlay = ANIM_STD_HIGHIMPACT_LEFT;
				else
					animToPlay = ANIM_STD_SPINFORWARD_LEFT;
			} else {
				ApplyMoveForce(-GetRight() + CVector(0.0f, 0.0f, 0.1f));
				if (heLooksToUs)
					animToPlay = ANIM_STD_HIGHIMPACT_RIGHT;
				else
					animToPlay = ANIM_STD_SPINFORWARD_RIGHT;
			}
			if (m_nPedState == PED_ATTACK && collideWith->IsPedInControl())
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_49, 0.0f);
			collideWith->SetFall(3000, animToPlay, 0);
		} else {
			if (heLooksToUs) {
				if (DotProduct(posDiff, collideWith->GetRight()) > 0.0f) {
					ApplyMoveForce(GetRight() + CVector(0.0f, 0.0f, 0.1f));
					if (collideWith->GetMoveState() == PEDMOVE_RUN || collideWith->GetMoveState() == PEDMOVE_SPRINT)
						animToPlay = ANIM_STD_HITBYGUN_LEFT;
					else
						animToPlay = ANIM_STD_HIT_LEFT;
				} else {
					ApplyMoveForce(-GetRight() + CVector(0.0f, 0.0f, 0.1f));
					if (collideWith->GetMoveState() == PEDMOVE_RUN || collideWith->GetMoveState() == PEDMOVE_SPRINT)
						animToPlay = ANIM_STD_HITBYGUN_RIGHT;
					else
						animToPlay = ANIM_STD_HIT_RIGHT;
				}
			} else {
				if (collideWith->GetMoveState() == PEDMOVE_RUN || collideWith->GetMoveState() == PEDMOVE_SPRINT)
					animToPlay = ANIM_STD_HITBYGUN_BACK;
				else
					animToPlay = ANIM_STD_HIT_BACK;
			}
			if (collideWith->IsPedInControl() && CTimer::GetTimeInMilliseconds() > collideWith->m_nPedStateTimer) {
				animAssoc = CAnimManager::BlendAnimation(
					(RslElementGroup *)collideWith->m_rslObject, ASSOCGRP_STD, animToPlay, 8.0f);
				animAssoc->flags |= ASSOC_FADEOUTWHENDONE;
				collideWith->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 1000;
				if (m_nPedState == PED_ATTACK)
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_49, 0.0f);
			}
		}
	} else if (m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION || m_objective == OBJECTIVE_GOTO_CHAR_ON_FOOT) {
		if (m_pedInObjective &&
			(collideWith == m_pedInObjective || collideWith->m_pedInObjective == m_pedInObjective) &&
			CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {
			if (heLooksToUs) {
				SetEvasiveStep(collideWith, 1);
				m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 3000;
			}
		} else if (weDontLookToHim && IsPedInControl() && m_pedStats != collideWith->m_pedStats) {
			if (collideWith->m_pedStats->m_fear > 100 - m_pedStats->m_temper && !collideWith->IsPlayer() &&
				CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {
				SetLookFlag(collideWith, false);
				TurnBody();
				animAssoc = CAnimManager::BlendAnimation(
					(RslElementGroup *)m_rslObject, ASSOCGRP_STD, ANIM_STD_PARTIAL_PUNCH, 8.0f);
				animAssoc->flags |= ASSOC_FADEOUTWHENDONE;
				m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + 2000;
				if (!heIsMissionChar) {
					CVector2D posDiff2D(posDiff.x, posDiff.y);
					uint8 direction = collideWith->GetLocalDirection(posDiff2D);
					collideWith->StartFightDefend(this, direction, HITLEVEL_HIGH, 5);
				}
			} else if (!collideWith->IsPlayer()) {
				if (DotProduct(posDiff, collideWith->GetRight()) > 0.0f)
					collideWith->m_fRotationCur -= collideWith->m_headingRate;
				else
					collideWith->m_fRotationCur += collideWith->m_headingRate;
			} else {
				if (DotProduct(posDiff, GetRight()) > 0.0f)
					m_fRotationCur += m_headingRate;
				else
					m_fRotationCur -= m_headingRate;
			}
		}
	} else if (CTimer::GetTimeInMilliseconds() > m_nPedStateTimer) {
		if (!heIsMissionChar && (weAreMissionChar || collideWith->GetMoveState() == PEDMOVE_STILL)) {
			if (m_pedStats->m_temper > m_pedStats->m_fear && GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED &&
				CharCreatedBy != MISSION_CHAR && collideWith->m_nPedType != PEDTYPE_CIVFEMALE &&
				collideWith->m_nPedType != m_nPedType &&
				collideWith->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED) {
				TurnBody();
				SetAttack(collideWith);
				m_fRotationDest = m_fRotationCur = m_fRotationCur + 0.3f;
			} else {
				SetDirectionToWalkAroundObject(collideWith);
				Say(SOUND_PED_PED_COLLISION);
			}
			m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + CGeneral::GetRandomNumberInRange(250, 450);
		} else if (weAreMissionChar && (m_nPedState == PED_SEEK_POS || m_nPedState == PED_SEEK_ENTITY)) {
			if (collideWith->GetMoveState() != PEDMOVE_STILL &&
				(!collideWith->IsPlayer() || collideWith->IsPlayer() && CPad::GetPad(0)->ArePlayerControlsDisabled())) {
				CVector2D ourDist, hisDist;
				ourDist = CVector2D(GetPosition() - m_vecSeekPos);
				hisDist = CVector2D(collideWith->GetPosition() - m_vecSeekPos);
				if (hisDist.MagnitudeSqr() < ourDist.MagnitudeSqr() || ourDist.MagnitudeSqr() < 1.5f) {
					waitTime = 500;
					SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &waitTime);
					m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + waitTime;
				} else {
					waitTime = 1000;
					collideWith->SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &waitTime);
					collideWith->m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + waitTime;
				}
			} else if (collideWith->GetMoveState() == PEDMOVE_STILL) {
				SetDirectionToWalkAroundObject(collideWith);
			}
		} else if (m_pedInObjective == FindPlayerPed() &&
			(m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS) &&
			collideWith != m_pedInObjective) {
			if (collideWith->GetMoveState() != PEDMOVE_STILL && GetWeapon()->IsTypeMelee() &&
				collideWith->m_pedInObjective == m_pedInObjective) {
				CPlayerPed *player = (CPlayerPed *)m_pedInObjective;
				int16 ourIndex = -1;
				int16 hisIndex = -1;
				for (int i = 0; i < 6; i++) {
					if (player->m_pMeleeList[i] == this)
						ourIndex = i;
					else if (player->m_pMeleeList[i] == collideWith)
						hisIndex = i;
				}
				CVector2D ourDist, hisDist;
				ourDist = CVector2D(GetPosition() - m_vecSeekPos);
				hisDist = CVector2D(collideWith->GetPosition() - m_vecSeekPos);
				bool weAreCloser = ourDist.MagnitudeSqr() < hisDist.MagnitudeSqr();
				if (ourIndex > 0) {
					if (!weAreCloser) {
						if (hisIndex > 0) {
							waitTime = 300;
							SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &waitTime);
							m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + waitTime;
						} else if (collideWith->m_pedInObjective == FindPlayerPed()) {
							player->RemovePedFromMeleeList(this);
							waitTime = 500;
							SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &waitTime);
							m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + waitTime;
						}
					}
				} else if (!weAreCloser) {
					waitTime = 300;
					SetWaitState(WAITSTATE_CROSS_ROAD_LOOK, &waitTime);
					m_nPedStateTimer = CTimer::GetTimeInMilliseconds() + waitTime;
				}
			} else {
				SetDirectionToWalkAroundObject(collideWith);
			}
		} else {
			if (!weAreMissionChar && m_pedStats->m_fear > 100 - collideWith->m_pedStats->m_temper &&
				(!collideWith->IsPlayer() && collideWith->GetMoveState() != PEDMOVE_NONE &&
						collideWith->GetMoveState() != PEDMOVE_STILL ||
					collideWith->IsPlayer() && ((CPlayerPed *)collideWith)->m_fMoveSpeed > 1.0f)) {
				SetEvasiveStep(collideWith, 2);
			} else {
				SetDirectionToWalkAroundObject(collideWith);
				if (!weAreMissionChar)
					Say(SOUND_PED_PED_COLLISION);
			}
		}
	}

	if (IsPlayer()) {
		SetLookFlag(collideWith, true);
		SetLookTimer(800);
	}
}

void
CPed::KillPedWithCar(CPhysical *entity, float impulse)
{
	CVehicle *car = (CVehicle *)entity;
	if (GetPedState() == PED_FALL || GetPedState() == PED_DIE) {
		if (!m_pCollidingEntity || car->GetStatus() == STATUS_PLAYER)
			m_pCollidingEntity = car;
		return;
	}
	if (m_nPedState == PED_DEAD)
		return;
	if (m_pCurSurface && m_pCurSurface->IsVehicle() &&
		(((CVehicle *)m_pCurSurface)->m_vehType == VEHICLE_TYPE_BOAT || IsPlayer()))
		return;
	CVector distVec = GetPosition() - car->GetPosition();
	if ((impulse > 12.0f || car->GetModelIndex() == MI_TRAIN) && !IsPlayer()) {
		uint8 randVal = CGeneral::GetRandomNumber() & 3;
		int32 nodeToDamage = PED_TORSO;
		eWeaponType killMethod = WEAPONTYPE_RAMMEDBYCAR;
		if (car == FindPlayerVehicle()) {
			uint8 shakeFreq = Min(250.0f, car->m_vecMoveSpeed.Magnitude() * 200000.0f / car->m_fMass + 80.0f);
			uint16 shakeTime = 40000 / shakeFreq;
			CPad::GetPad(0)->StartShake(shakeTime, shakeFreq);
		}
		bIsStanding = false;
		CVector2D carDir(-car->GetMoveSpeed().x, -car->GetMoveSpeed().y);
		int32 damageDir = GetLocalDirection(carDir);
		CColModel *colModel = CModelInfo::ms_modelInfoPtrs[car->GetModelIndex()]->GetColModel();
		float rightDot = DotProduct(distVec, car->GetRight());
		float carMaxX = colModel->boundingBox.max.x;
		float upDot = DotProduct(distVec, car->GetUp());
		if (car->GetModelIndex() == MI_TRAIN) {
			nodeToDamage = PED_HEAD;
			killMethod = WEAPONTYPE_RUNOVERBYCAR;
			m_vecMoveSpeed = car->m_vecMoveSpeed * 0.9f;
			m_vecMoveSpeed.z = 0.0f;
			if (damageDir == 1 || damageDir == 3)
				damageDir = 2;
			if (CGame::nastyGame)
				DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_SPLATTER, 0.0f);
		} else if (DotProduct(car->m_vecMoveSpeed, car->GetForward()) < 0.0f) {
		} else {
			if (Abs(rightDot) > carMaxX * 0.99f) {
				nodeToDamage = PED_UPPERARML;
				if (rightDot > 0.0f)
					nodeToDamage = PED_UPPERARMR;
				if (Abs(DotProduct(distVec, car->GetForward())) < colModel->boundingBox.max.y * 0.85f) {
					killMethod = WEAPONTYPE_RUNOVERBYCAR;
					m_vecMoveSpeed = car->m_vecMoveSpeed * 0.9f;
					m_vecMoveSpeed.z = 0.0f;
					if (damageDir == 1 || damageDir == 3)
						damageDir = 2;
					if (CGame::nastyGame)
						DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_SPLATTER, 0.0f);
				}
			} else if ((upDot > 0.1f && randVal > 1) || randVal == 0) {
				nodeToDamage = PED_MID;
				CColModel *col = CModelInfo::ms_modelInfoPtrs[car->GetModelIndex()]->GetColModel();
				const CVector &max = col->boundingBox.max;
				float carLength = col->boundingBox.min.y;
				float maxY = max.y;
				float carHighestZ = max.z;
				if (car->GetForward().z < -0.2f) {
					CVector highest = car->GetPosition() + carHighestZ * car->GetUp() + carLength * car->GetForward();
					carHighestZ = highest.z;
					carLength = maxY - carLength;
				} else if (car->GetForward().z > 0.1f) {
					CVector highest = car->GetPosition() + carHighestZ * car->GetUp() + maxY * car->GetForward();
					carHighestZ = highest.z;
					carLength = maxY;
					float highestZDist = carHighestZ - GetPosition().z;
					if (highestZDist > 0.0f) {
						GetMatrix().pz += highestZDist * 0.5f;
						carHighestZ += (carHighestZ - GetPosition().z) * 0.25f;
					}
				} else {
					CVector highest = car->GetPosition() + carHighestZ * car->GetUp();
					carHighestZ = highest.z;
					carLength = CModelInfo::ms_modelInfoPtrs[car->GetModelIndex()]->GetColModel()->boundingBox.max.y;
				}
				float time = carLength / car->m_vecMoveSpeed.Magnitude();
				float jumpSpeed = (carHighestZ - GetPosition().z) / time;
				jumpSpeed *= (CGeneral::GetRandomNumber() & 0xFF) * 0.002f + 1.5f;
				distVec = car->m_vecMoveSpeed;
				distVec.Normalise();
				distVec = distVec * (jumpSpeed * 0.2f);
				if (damageDir == 1 || damageDir == 3)
					distVec.z += jumpSpeed * 1.5f;
				else
					distVec.z += jumpSpeed;
				m_vecMoveSpeed = distVec;
				damageDir += 2;
				if (damageDir > 3)
					damageDir -= 4;
				if (car->IsVehicle() && car->m_vehType == VEHICLE_TYPE_CAR) {
					CObject *bonnet = ((CAutomobile *)car)->RemoveBonnetInPedCollision();
					if (bonnet) {
						if (CGeneral::GetRandomNumber() & 1)
							bonnet->m_vecMoveSpeed = m_vecMoveSpeed + car->GetRight() * 0.1f + car->GetUp() * 0.5f;
						else
							bonnet->m_vecMoveSpeed = m_vecMoveSpeed - car->GetRight() * 0.1f + car->GetUp() * 0.5f;
						CVector force = car->GetUp() * 10.0f;
						bonnet->ApplyTurnForce(
							force.x, force.y, force.z, car->GetForward().x, car->GetForward().y, car->GetForward().z);
					}
				}
				distVec = GetPosition() - car->GetPosition();
			} else {
				nodeToDamage = PED_HEAD;
				killMethod = WEAPONTYPE_RUNOVERBYCAR;
				m_vecMoveSpeed = car->m_vecMoveSpeed * 0.9f;
				m_vecMoveSpeed.z = 0.0f;
				if (damageDir == 1 || damageDir == 3)
					damageDir = 2;
				if (CGame::nastyGame)
					DMAudio.PlayOneShot(car->m_audioEntityId, SOUND_SPLATTER, 0.0f);
			}
		}
		if (car->IsVehicle() && car->pDriver) {
			if (m_nPedType == PEDTYPE_COP)
				CEventList::RegisterEvent(EVENT_HIT_AND_RUN_COP, EVENT_ENTITY_PED, this, car->pDriver, 1000);
			else
				CEventList::RegisterEvent(EVENT_HIT_AND_RUN, EVENT_ENTITY_PED, this, car->pDriver, 1000);
		}
		switch (nodeToDamage) {
		case PED_UPPERARMR: InflictDamage(car, killMethod, 1000.0f, PEDPIECE_RIGHTARM, damageDir); break;
		case PED_UPPERARML: InflictDamage(car, killMethod, 1000.0f, PEDPIECE_LEFTARM, damageDir); break;
		case PED_HEAD: InflictDamage(car, killMethod, 1000.0f, PEDPIECE_HEAD, damageDir); break;
		case PED_MID:
		default: InflictDamage(car, killMethod, 1000.0f, PEDPIECE_MID, damageDir); break;
		}
		if ((m_nPedState == PED_DIE || m_nPedState == PED_DEAD) && bIsPedDieAnimPlaying && !m_pCollidingEntity)
			m_pCollidingEntity = car;
		if (nodeToDamage == PED_MID)
			bKnockedUpIntoAir = true;
		else
			bKnockedUpIntoAir = false;
		distVec.Normalise();
		CVector force = distVec * (Min(1.0f, car->m_fMass / 1400.0f) * -100.0f);
		car->ApplyMoveForce(force.x, force.y, force.z);
		Say(SOUND_PED_DEFEND);
	} else if ((m_vecDamageNormal.z < -0.8f && impulse > 3.0f) ||
		(impulse > 6.0f && (!IsPlayer() || impulse > 10.0f))) {
		bIsStanding = false;
		CVector2D carDir(-car->GetMoveSpeed().x, -car->GetMoveSpeed().y);
		int32 fallDirection = GetLocalDirection(carDir);
		if (IsPlayer() && car->GetModelIndex() == MI_TRAIN)
			InflictDamage(car, WEAPONTYPE_RAMMEDBYCAR, 150.0f, PEDPIECE_TORSO, fallDirection);
		else
			InflictDamage(car, WEAPONTYPE_RAMMEDBYCAR, 30.0f, PEDPIECE_TORSO, fallDirection);
		SetFall(1000, (AnimationId)(fallDirection + ANIM_STD_HIGHIMPACT_FRONT), true);
		if ((GetPedState() == PED_FALL || GetPedState() == PED_DIE || GetPedState() == PED_DEAD) &&
			!m_pCollidingEntity &&
			(!IsPlayer() || bHasHitWall != 0 || car->GetModelIndex() == MI_TRAIN || m_vecDamageNormal.z < -0.8f))
			m_pCollidingEntity = car;
		bKnockedUpIntoAir = false;
		if (car->GetModelIndex() != MI_TRAIN && bHasHitWall == 0)
			m_vecMoveSpeed = car->m_vecMoveSpeed * 0.75f;
		m_vecMoveSpeed.z = 0.0f;
		distVec.Normalise();
		CVector force = distVec * (Min(1.0f, car->m_fMass / 1400.0f) * -60.0f);
		car->ApplyMoveForce(force.x, force.y, force.z);
		Say(SOUND_PED_DEFEND);
	}
	if (IsGangMember() && car->pDriver && car->pDriver->IsPlayer())
		RegisterThreatWithGangPeds(car->pDriver);
}

void
CPed::DriveVehicle()
{
	if (bOffscreen != 0)
		return;
	CVehicle *veh = m_pMyVehicle;
	if (veh->m_vehType == VEHICLE_TYPE_BIKE) {
		CBike *bike = (CBike *)veh;
		float blendDelta = 1.0f;
		float targetUDLean = 0.0f;
		CAnimBlendAssociation *leftAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_BIKE_LEFT);
		CAnimBlendAssociation *rightAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_BIKE_RIGHT);
		CAnimBlendAssociation *stillAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_BIKE_READY);
		CAnimBlendAssociation *fwdAssoc, *backAssoc;
		if (IsPlayer()) {
			fwdAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_BIKE_LEANF);
			backAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_BIKE_LEANB);
		}
		CAnimBlendAssociation *walkbackAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_BIKE_WALKBACK);
		CAnimBlendAssociation *drivebyAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_BIKE_DRIVEBY_LHS);
		if (!drivebyAssoc)
			drivebyAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_BIKE_DRIVEBY_RHS);
		if (!drivebyAssoc)
			drivebyAssoc =
				RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_BIKE_DRIVEBY_FORWARD);
		float velocityFwdDotProd = DotProduct(bike->m_vecMoveSpeed, bike->GetForward());

		if (m_vecTurnSpeed.MagnitudeSqr() > 0.09f) {
			bike->KnockOffRider(WEAPONTYPE_FALL, 2, this, false);
			if (bike->pPassengers[0])
				bike->KnockOffRider(WEAPONTYPE_FALL, 2, bike->pPassengers[0], false);
			return;
		}
		if (!drivebyAssoc && Abs(velocityFwdDotProd) < 0.02f) {
			if (!stillAssoc || stillAssoc->blendAmount < 1.0f && stillAssoc->blendDelta <= 0.0f)
				stillAssoc = CAnimManager::BlendAnimation(GetClump(), bike->m_bikeAnimType, ANIM_BIKE_READY, 2.0f);
		} else if (velocityFwdDotProd < 0.0f) {
			if (velocityFwdDotProd < bike->pHandling->Transmission.fMaxReverseVelocity * 3.5f &&
				(bike->m_nWheelsOnGround || bike->GetUp().z < -0.5f)) {
				bike->KnockOffRider(WEAPONTYPE_FALL, 2, this, false);
				if (bike->pPassengers[0])
					bike->KnockOffRider(WEAPONTYPE_FALL, 2, bike->pPassengers[0], false);
				return;
			}
			if (bike->m_fGasPedal < 0.0f &&
				velocityFwdDotProd > bike->pHandling->Transmission.fMaxReverseVelocity * 1.5f) {
				if (!walkbackAssoc || walkbackAssoc->blendAmount < 1.0f && walkbackAssoc->blendDelta <= 0.0f)
					walkbackAssoc =
						CAnimManager::BlendAnimation(GetClump(), bike->m_bikeAnimType, ANIM_BIKE_WALKBACK, 4.0f);
			} else {
				if (IsPlayer() && velocityFwdDotProd < bike->pHandling->Transmission.fMaxReverseVelocity * 1.5f)
					targetUDLean = -1.0f;
				if (stillAssoc && stillAssoc->blendDelta >= 0.0f)
					stillAssoc->blendDelta = -4.0f;
				if (walkbackAssoc && walkbackAssoc->blendDelta >= 0.0f)
					walkbackAssoc->blendDelta = -4.0f;
			}
		} else {
			if (stillAssoc && stillAssoc->blendDelta >= 0.0f)
				stillAssoc->blendDelta = -4.0f;
			if (walkbackAssoc && walkbackAssoc->blendDelta >= 0.0f)
				walkbackAssoc->blendDelta = -4.0f;
		}

		if (stillAssoc)
			blendDelta -=
				Min(1.0f, stillAssoc->blendAmount + stillAssoc->blendDelta * CTimer::GetTimeStepNonClippedInSeconds());
		if (drivebyAssoc)
			blendDelta -= Min(blendDelta,
				drivebyAssoc->blendAmount + drivebyAssoc->blendDelta * CTimer::GetTimeStepNonClippedInSeconds());
		if (walkbackAssoc)
			blendDelta -= Min(blendDelta,
				walkbackAssoc->blendAmount + walkbackAssoc->blendDelta * CTimer::GetTimeStepNonClippedInSeconds());

		float targetLRLean, timeBlend, neededAngForWheelie, stoppieAng;

		// Smooth the lean amount
		targetLRLean = bike->m_fLeanLRAngle / bike->pBikeHandling->fFullAnimLean;
		if (targetUDLean == -1.0f)
			targetLRLean = 0.0f;
		if (targetLRLean > 1.0f)
			targetLRLean = 1.0f;
		else if (targetLRLean < -1.0f)
			targetLRLean = -1.0f;
		timeBlend = Pow(0.86f, CTimer::GetTimeStep());
		bike->m_fPedLeanAmountLR = targetLRLean * (1.0f - timeBlend) + bike->m_fPedLeanAmountLR * timeBlend;

		if (!IsPlayer()) {
			targetUDLean = 0.0f;
		} else if (targetUDLean > -1.0f) {
			targetUDLean = bike->m_fLeanInput;
			bike->bWheelieCam = false;
			neededAngForWheelie = 1.0f;
			if (bike->m_aWheelTimer[0] == 0.0f && bike->m_aWheelTimer[1] == 0.0f && bike->GetForward().z > 0.0f &&
				(bike->m_aWheelTimer[2] != 0.0f || bike->m_aWheelTimer[3] != 0.0f)) {
				neededAngForWheelie = bike->pBikeHandling->fWheelieAng - bike->GetForward().z;
				if (neededAngForWheelie < bike->pBikeHandling->fWheelieAng * 0.5f)
					bike->bWheelieCam = true;
			} else if (bike->m_aWheelTimer[2] == 0.0f && bike->m_aWheelTimer[3] == 0.0f &&
				bike->GetForward().z < 0.0f && (bike->m_aWheelTimer[0] != 0.0f || bike->m_aWheelTimer[1] != 0.0f)) {
				if (bike->pBikeHandling->fStoppieAng - bike->GetForward().z > bike->pBikeHandling->fStoppieAng * 0.6f)
					bike->bWheelieCam = true;
			}
			if (neededAngForWheelie < 0.15f)
				targetUDLean = Max(targetUDLean, 0.25f);
			else if (bike->m_fBrakePedal > 0.5f && velocityFwdDotProd > 0.01f)
				targetUDLean = Max(targetUDLean, 0.1f);
			else if (bike->m_fGasPedal > 0.5f && targetUDLean <= 0.0f &&
				velocityFwdDotProd < bike->pHandling->Transmission.fMaxCruiseVelocity * 0.3f)
				targetUDLean = Min(targetUDLean, 0.1f);

			float targetLRLeanABS = Abs(targetLRLean);
			if (targetLRLeanABS > 0.3f)
				targetUDLean *= Max(0.0f, 1.0f - (targetLRLeanABS - 0.3f) * (50.0f / 13.0f));
		}

		if (IsPlayer()) {
			float timeBlend = Pow(0.89f, CTimer::GetTimeStep());
			bike->m_fPedLeanAmountUD = targetUDLean * (1.0f - timeBlend) + bike->m_fPedLeanAmountUD * timeBlend;
		} else {
			bike->m_fPedLeanAmountUD = 0.0f;
		}

		float leftRightLeanAmount, fwdBackLeanAmount;
		if (Abs(bike->m_fPedLeanAmountLR) > 0.56f || !IsPlayer()) {
			fwdBackLeanAmount = 0.0f;
			leftRightLeanAmount = 1.0f;
		} else if (Abs(bike->m_fPedLeanAmountUD) > 0.56f) {
			fwdBackLeanAmount = 1.0f;
			leftRightLeanAmount = 0.0f;
		} else {
			leftRightLeanAmount = bike->m_fPedLeanAmountLR;
			fwdBackLeanAmount = bike->m_fPedLeanAmountUD;
			float smoothLeanMag =
				Sqrt(fwdBackLeanAmount * fwdBackLeanAmount + leftRightLeanAmount * leftRightLeanAmount);
			if (smoothLeanMag > 0.01f) {
				fwdBackLeanAmount = Abs(fwdBackLeanAmount / smoothLeanMag);
				leftRightLeanAmount = Abs(leftRightLeanAmount / smoothLeanMag);
			} else {
				leftRightLeanAmount = Abs(leftRightLeanAmount);
				fwdBackLeanAmount = Abs(fwdBackLeanAmount);
			}
		}
		fwdBackLeanAmount *= blendDelta;
		leftRightLeanAmount *= blendDelta;
		if (drivebyAssoc) {
			leftRightLeanAmount = 0.0f;
			fwdBackLeanAmount = 0.0f;
		}

		if (IsPlayer()) {
			if (!fwdAssoc)
				fwdAssoc = CAnimManager::AddAnimation(GetClump(), bike->m_bikeAnimType, ANIM_BIKE_LEANF);
			if (!backAssoc)
				backAssoc = CAnimManager::AddAnimation(GetClump(), bike->m_bikeAnimType, ANIM_BIKE_LEANB);

			if (bike->m_fPedLeanAmountUD >= 0.0f) {
				fwdAssoc->blendAmount = fwdBackLeanAmount;
				fwdAssoc->SetCurrentTime(fwdAssoc->hierarchy->totalLength * bike->m_fPedLeanAmountUD);
				fwdAssoc->flags &= ~ASSOC_RUNNING;
				backAssoc->blendAmount = 0.0f;
			} else {
				backAssoc->blendAmount = fwdBackLeanAmount;
				backAssoc->SetCurrentTime(backAssoc->hierarchy->totalLength * -bike->m_fPedLeanAmountUD);
				backAssoc->flags &= ~ASSOC_RUNNING;
				fwdAssoc->blendAmount = 0.0f;
			}
		}

		if (!leftAssoc)
			leftAssoc = CAnimManager::AddAnimation(GetClump(), bike->m_bikeAnimType, ANIM_BIKE_LEFT);
		if (!rightAssoc)
			rightAssoc = CAnimManager::AddAnimation(GetClump(), bike->m_bikeAnimType, ANIM_BIKE_RIGHT);
		if (bike->m_fPedLeanAmountLR >= 0.0f) {
			rightAssoc->blendAmount = leftRightLeanAmount;
			rightAssoc->SetCurrentTime(rightAssoc->hierarchy->totalLength * bike->m_fPedLeanAmountLR);
			rightAssoc->flags &= ~ASSOC_RUNNING;
			leftAssoc->blendAmount = 0.0f;
		} else {
			leftAssoc->blendAmount = leftRightLeanAmount;
			leftAssoc->SetCurrentTime(leftAssoc->hierarchy->totalLength * -bike->m_fPedLeanAmountLR);
			leftAssoc->flags &= ~ASSOC_RUNNING;
			rightAssoc->blendAmount = 0.0f;
		}
		if (velocityFwdDotProd > 0.3f) {
			RslTAnimInterpFrame *headFrame = m_pFrames[PED_HEAD]->hanimFrame;
			RslV3 Xaxis = { 1.0f, 0.0f, 0.0f };
			RslV3 Yaxis = { 0.0f, 1.0f, 0.0f };
			RslQuatRotate(&headFrame->q, &Xaxis,
				CGeneral::GetRandomNumberInRange(velocityFwdDotProd * -6.0f, velocityFwdDotProd * 6.0f),
				rslCOMBINEPOSTCONCAT);
			RslQuatRotate(&headFrame->q, &Yaxis,
				CGeneral::GetRandomNumberInRange(velocityFwdDotProd * -6.0f, velocityFwdDotProd * 6.0f),
				rslCOMBINEPOSTCONCAT);
			bDontAcceptIKLookAts = true;
		}
	} else if (veh->pDriver->IsPlayer()) {
		float steerAngle = m_pMyVehicle->m_fSteerAngle;
		CAnimBlendAssociation *lDriveAssoc;
		CAnimBlendAssociation *rDriveAssoc;
		CAnimBlendAssociation *lbAssoc;
		CAnimBlendAssociation *sitAssoc;
		if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT && !(m_pMyVehicle->pHandling->Flags & HANDLING_SIT_IN_BOAT)) {
			sitAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_BOAT_DRIVE);
			if (!sitAssoc || sitAssoc->blendAmount < 1.0f)
				return;

			lDriveAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_BOAT_DRIVE_LEFT);
			rDriveAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_BOAT_DRIVE_RIGHT);
			lbAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_BOAT_LOOKBEHIND);
		} else if (m_pMyVehicle->bLowVehicle) {
			sitAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_CAR_SIT_LO);
			if (!sitAssoc || sitAssoc->blendAmount < 1.0f)
				return;

			lDriveAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_CAR_DRIVE_LEFT_LO);
			rDriveAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_CAR_DRIVE_RIGHT_LO);
			lbAssoc = NULL;
		} else {
			sitAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_CAR_SIT);
			if (!sitAssoc || sitAssoc->blendAmount < 1.0f)
				return;

			lDriveAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_CAR_DRIVE_LEFT);
			rDriveAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_CAR_DRIVE_RIGHT);
			lbAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_CAR_LOOKBEHIND);
		}

		if (lbAssoc && TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON &&
			TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking == LOOKING_LEFT) {
			lbAssoc->blendDelta = -1000.0f;
		}

		CAnimBlendAssociation *driveByAssoc =
			RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_CAR_DRIVEBY_LEFT);
		if (!driveByAssoc)
			driveByAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_CAR_DRIVEBY_RIGHT);
		if (!driveByAssoc)
			driveByAssoc = RslAnimBlendElementGroupGetAssociation(GetClump(), ANIM_STD_CAR_DRIVEBY_RIGHT_LO);
		if (!driveByAssoc)
			driveByAssoc = RslAnimBlendElementGroupGetAssociation(
				GetClump(), ANIM_STD_CAR_DRIVEBY_RIGHT_LO); // twice the same in the original

		if (!m_pMyVehicle->bLowVehicle && m_pMyVehicle->m_fGasPedal < 0.0f && !driveByAssoc) {
			if ((TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_1STPERSON ||
					TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking != LOOKING_LEFT) &&
				(!lbAssoc || lbAssoc->blendAmount < 1.0f && lbAssoc->blendDelta <= 0.0f)) {
				if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT &&
					!(m_pMyVehicle->pHandling->Flags & HANDLING_SIT_IN_BOAT))
					CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_BOAT_LOOKBEHIND, 4.0f);
				else
					CAnimManager::BlendAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_LOOKBEHIND, 4.0f);
			}
		} else {
			if (steerAngle == 0.0f || driveByAssoc) {
				if (lDriveAssoc)
					lDriveAssoc->blendAmount = 0.0f;
				if (rDriveAssoc)
					rDriveAssoc->blendAmount = 0.0f;
			} else if (steerAngle > 0.0f) {
				float amount = steerAngle * (100.0f / 61.0f);
				if (amount < 0.0f)
					amount = 0.0f;
				if (amount > 1.0f)
					amount = 1.0f;
				if (rDriveAssoc)
					rDriveAssoc->blendAmount = 0.0f;
				if (!lDriveAssoc) {
					if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT &&
						!(m_pMyVehicle->pHandling->Flags & HANDLING_SIT_IN_BOAT))
						CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE_LEFT);
					else if (m_pMyVehicle->bLowVehicle)
						CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_LEFT_LO);
					else
						CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_LEFT);
				} else
					lDriveAssoc->blendAmount = amount;
			} else {
				float amount = steerAngle * (-100.0f / 61.0f);
				if (amount < 0.0f)
					amount = 0.0f;
				if (amount > 1.0f)
					amount = 1.0f;
				if (lDriveAssoc)
					lDriveAssoc->blendAmount = 0.0f;
				if (!rDriveAssoc) {
					if (m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT &&
						!(m_pMyVehicle->pHandling->Flags & HANDLING_SIT_IN_BOAT))
						CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_BOAT_DRIVE_RIGHT);
					else if (m_pMyVehicle->bLowVehicle)
						CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_RIGHT_LO);
					else
						CAnimManager::AddAnimation(GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_DRIVE_RIGHT);
				} else
					rDriveAssoc->blendAmount = amount;
			}

			if (lbAssoc)
				lbAssoc->blendDelta = -4.0f;
		}
	}
}

void
CPed::RemoveWeaponAnims(int unused, float animDelta)
{
	CWeaponInfo *weapon = CWeaponInfo::GetWeaponInfo((eWeaponType)unused);
	CAnimBlendAssociation *weaponAssoc =
		RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_WEAPON_FIRE);
	if (weaponAssoc) {
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
		weaponAssoc->blendDelta = animDelta;
	}
	weaponAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_WEAPON_CROUCHFIRE);
	if (weaponAssoc) {
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
		weaponAssoc->blendDelta = animDelta;
	}
	weaponAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_WEAPON_FIRE_3RD);
	if (weaponAssoc) {
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
		weaponAssoc->blendDelta = animDelta;
	}
	weaponAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_WEAPON_RELOAD);
	if (weaponAssoc) {
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
		weaponAssoc->blendDelta = animDelta;
	}
	weaponAssoc = RslAnimBlendElementGroupGetAssociation((RslElementGroup *)m_rslObject, ANIM_WEAPON_CROUCHRELOAD);
	if (weaponAssoc) {
		weaponAssoc->flags |= ASSOC_DELETEFADEDOUT;
		if (weaponAssoc->HasFlag(ASSOC_PARTIAL))
			weaponAssoc->blendDelta = animDelta;
		else
			CAnimManager::BlendAnimation((RslElementGroup *)m_rslObject, m_animGroup, ANIM_STD_IDLE, -animDelta);
	}
}

bool
CPed::CanStrikeLockonTarget() const
{
	if (m_pPointGunAt) {
		CVector dist = m_pPointGunAt->GetPosition() - GetPosition();
		CVector forward = ((CPed *)this)->GetForward();
		if (dist.Magnitude() <= 1.6f && DotProduct(dist, forward) >= 0.0f)
			return true;
	}
	return false;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
extern const uint16 aHitSounds[17][10] = {
	{ 37, 46, 41, 41, 46, 46, 40, 41, 43, 40 },
	{ 46, 46, 46, 46, 37, 47, 37, 38, 43, 38 },
	{ 46, 46, 46, 46, 46, 46, 40, 41, 43, 46 },
	{ 46, 46, 46, 46, 37, 47, 37, 38, 43, 38 },
	{ 46, 46, 46, 46, 46, 46, 40, 41, 43, 46 },
	{ 46, 46, 46, 46, 46, 46, 40, 41, 43, 40 },
	{ 46, 46, 46, 46, 46, 46, 40, 41, 43, 40 },
	{ 46, 46, 37, 46, 37, 47, 40, 47, 43, 37 },
	{ 46, 46, 46, 46, 46, 46, 43, 44, 43, 43 },
	{ 37, 46, 46, 46, 38, 47, 40, 38, 43, 46 },
	{ 46, 37, 46, 37, 39, 46, 40, 39, 43, 37 },
	{ 46, 37, 46, 46, 38, 47, 40, 38, 43, 46 },
	{ 37, 37, 46, 46, 38, 47, 48, 38, 43, 37 },
	{ 46, 46, 46, 46, 37, 46, 40, 38, 43, 46 },
	{ 46, 46, 46, 37, 39, 46, 40, 39, 43, 46 },
	{ 37, 46, 46, 46, 37, 46, 40, 37, 43, 46 },
	{ 43, 43, 43, 43, 43, 43, 43, 43, 43, 43 },
}; // 0x3B3E80
extern const CVector aFightStrikeOffset[5] = { CVector(0.0f, 0.0f, 0.0f), CVector(0.0f, 0.7f, -1.0f),
	CVector(0.0f, 0.7f, 0.0f), CVector(0.0f, 0.7f, 0.2f), CVector(0.0f, 0.7f, 0.5f) }; // 0x410110, by a constructor
