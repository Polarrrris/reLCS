// Shooting from vehicles: 0x2AF200 ... 0x2AFDA8, before CWeapon::MakePedsJumpAtShot; the name of the original file is
// not known
#include "vehicle.h"
#include "camera.h"
#include "timer.h"
#include "general.h"
#include "pad.h"
#include "ped.h"
#include "weapon.h"
#include "dmaudio.h"
#include "animation.h"
#include "playerinfo.h"

enum { FIXED_GUN_ROUNDS = 20, FIXED_GUN_INTERVAL = 150, FIXED_GUN_RELOAD_TIME = 1400, FIXED_GUN_DAMAGE = 15 };

void
CAutomobile::DoDriveByShootings()
{
	CAnimBlendAssociation *anim = 0;
	CPlayerPed *driver = (CPlayerPed *)pDriver;
	PC_ONLY(if (driver == 0) return;) // as CBike below has it. WARP_PLAYER_INTO_CAR leaves the player without a place
										// if SetObjective refuses (dying, attached)
	CPlayerInfo *playerInfo = driver->GetPlayerInfoForThisPlayerPed();
	if (playerInfo && !playerInfo->m_bDriveByAllowed)
		return;

	CWeapon *weapon = driver->GetWeapon();
	if (driver->m_pMyVehicle->CEntity::GetModelIndex() == MI_FIRETRUCK)
		return;
	if (CWeaponInfo::GetWeaponInfo(weapon->m_eWeaponType)->m_nWeaponSlot != WEAPONSLOT_SUBMACHINEGUN)
		return;

	weapon->Update(pDriver->m_audioEntityId, 0);

	bool lookingLeft = false;
	bool lookingRight = false;
	if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN || TheCamera.m_bObbeCinematicCarCamOn) {
		if (CPad::GetPad(0)->GetLookLeft())
			lookingLeft = true;
		if (CPad::GetPad(0)->GetLookRight())
			lookingRight = true;
	} else {
		if (TheCamera.Cams[TheCamera.ActiveCam].LookingLeft)
			lookingLeft = true;
		if (TheCamera.Cams[TheCamera.ActiveCam].LookingRight)
			lookingRight = true;
	}

	AnimationId leftAnim = ANIM_STD_CAR_DRIVEBY_LEFT;
	AnimationId rightAnim = ANIM_STD_CAR_DRIVEBY_RIGHT;
	if (driver->m_pMyVehicle->bLowVehicle) {
		leftAnim = ANIM_STD_CAR_DRIVEBY_LEFT_LO;
		rightAnim = ANIM_STD_CAR_DRIVEBY_RIGHT_LO;
	}

	if (lookingLeft || lookingRight) {
		if (lookingLeft) {
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), rightAnim);
			if (anim)
				anim->blendDelta = -1000.0f;
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), leftAnim);
			if (anim == 0 || anim->blendDelta < 0.0f) {
				anim = CAnimManager::AddAnimation(driver->GetClump(), ASSOCGRP_STD, leftAnim);
				if (anim)
					anim->speed = 0.8f;
			}
		} else if (driver->m_pMyVehicle->pPassengers[0] == 0 ||
			TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_1STPERSON) {
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), leftAnim);
			if (anim)
				anim->blendDelta = -1000.0f;
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), rightAnim);
			if (anim == 0 || anim->blendDelta < 0.0f) {
				anim = CAnimManager::AddAnimation(driver->GetClump(), ASSOCGRP_STD, rightAnim);
				if (anim)
					anim->speed = 0.8f;
			}
		}

		if (!anim || !anim->IsRunning()) {
			if (CPad::GetPad(0)->GetCarGunFired() && CTimer::GetTimeInMilliseconds() > weapon->m_nTimer) {
				weapon->FireFromCar(this, lookingLeft, true);
				weapon->m_nTimer =
					CTimer::GetTimeInMilliseconds() + CWeaponInfo::GetWeaponInfo(weapon->m_eWeaponType)->m_nFiringRate;
			}
		}
	} else {
		weapon->Reload();
		anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), leftAnim);
		if (anim)
			anim->blendDelta = -1000.0f;
		anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), rightAnim);
		if (anim)
			anim->blendDelta = -1000.0f;
	}

	// close the doors that were opened for shooting
	if (!lookingLeft && m_weaponDoorTimerLeft > 0.0f) {
		m_weaponDoorTimerLeft = Max(m_weaponDoorTimerLeft - CTimer::GetTimeStep() * 0.1f, 0.0f);
		ProcessOpenDoor(CAR_DOOR_LF, ANIM_STD_NUM, m_weaponDoorTimerLeft);
	}
	if (!lookingRight && m_weaponDoorTimerRight > 0.0f) {
		m_weaponDoorTimerRight = Max(m_weaponDoorTimerRight - CTimer::GetTimeStep() * 0.1f, 0.0f);
		ProcessOpenDoor(CAR_DOOR_RF, ANIM_STD_NUM, m_weaponDoorTimerRight);
	}
}

void
CBoat::DoDriveByShootings()
{
	CAnimBlendAssociation *anim = 0;
	CPlayerPed *driver = (CPlayerPed *)pDriver;
	PC_ONLY(if (driver == 0) return;) // as CBike below has it. WARP_PLAYER_INTO_CAR leaves the player without a place
										// if SetObjective refuses (dying, attached)
	CPlayerInfo *playerInfo = driver->GetPlayerInfoForThisPlayerPed();
	if (playerInfo && !playerInfo->m_bDriveByAllowed)
		return;

	CWeapon *weapon = driver->GetWeapon();
	if (CWeaponInfo::GetWeaponInfo(weapon->m_eWeaponType)->m_nWeaponSlot != WEAPONSLOT_SUBMACHINEGUN)
		return;

	weapon->Update(pDriver->m_audioEntityId, 0);

	bool lookingLeft = false;
	bool lookingRight = false;
	if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN || TheCamera.m_bObbeCinematicCarCamOn) {
		if (CPad::GetPad(0)->GetLookLeft())
			lookingLeft = true;
		if (CPad::GetPad(0)->GetLookRight())
			lookingRight = true;
	} else {
		if (TheCamera.Cams[TheCamera.ActiveCam].LookingLeft)
			lookingLeft = true;
		if (TheCamera.Cams[TheCamera.ActiveCam].LookingRight)
			lookingRight = true;
	}

	if (lookingLeft || lookingRight) {
		if (lookingLeft) {
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_STD_CAR_DRIVEBY_RIGHT);
			if (anim)
				anim->blendDelta = -1000.0f;
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_STD_CAR_DRIVEBY_LEFT);
			if (anim == 0 || anim->blendDelta < 0.0f)
				anim = CAnimManager::AddAnimation(driver->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_DRIVEBY_LEFT);
		} else if (driver->m_pMyVehicle->pPassengers[0] == 0 ||
			TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_1STPERSON) {
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_STD_CAR_DRIVEBY_LEFT);
			if (anim)
				anim->blendDelta = -1000.0f;
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_STD_CAR_DRIVEBY_RIGHT);
			if (anim == 0 || anim->blendDelta < 0.0f)
				anim = CAnimManager::AddAnimation(driver->GetClump(), ASSOCGRP_STD, ANIM_STD_CAR_DRIVEBY_RIGHT);
		}

		if (!anim || !anim->IsRunning()) {
			if (CPad::GetPad(0)->GetCarGunFired() && CTimer::GetTimeInMilliseconds() > weapon->m_nTimer) {
				weapon->FireFromCar(this, lookingLeft, true);
				weapon->m_nTimer = CTimer::GetTimeInMilliseconds() + 70;
			}
		}
	} else {
		weapon->Reload();
		anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_STD_CAR_DRIVEBY_LEFT);
		if (anim)
			anim->blendDelta = -1000.0f;
		anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_STD_CAR_DRIVEBY_RIGHT);
		if (anim)
			anim->blendDelta = -1000.0f;
	}
}

void
CBike::DoDriveByShootings()
{
	CAnimBlendAssociation *anim = 0;
	CPlayerPed *driver = (CPlayerPed *)pDriver;
	if (driver == 0)
		return;
	CPlayerInfo *playerInfo = driver->GetPlayerInfoForThisPlayerPed();
	if (playerInfo && !playerInfo->m_bDriveByAllowed) {
		anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_LHS);
		if (anim)
			anim->blendDelta = -1000.0f;
		anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_RHS);
		if (anim)
			anim->blendDelta = -1000.0f;
		anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_FORWARD);
		if (anim)
			anim->blendDelta = -1000.0f;
		return;
	}

	CWeapon *weapon = driver->GetWeapon();
	if (CWeaponInfo::GetWeaponInfo(weapon->m_eWeaponType)->m_nWeaponSlot != WEAPONSLOT_SUBMACHINEGUN)
		return;

	weapon->Update(pDriver->m_audioEntityId, 0);

	bool lookingLeft = false;
	bool lookingRight = false;
	if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN || TheCamera.m_bObbeCinematicCarCamOn) {
		if (CPad::GetPad(0)->GetLookLeft())
			lookingLeft = true;
		if (CPad::GetPad(0)->GetLookRight())
			lookingRight = true;
	} else {
		if (TheCamera.Cams[TheCamera.ActiveCam].LookingLeft)
			lookingLeft = true;
		if (TheCamera.Cams[TheCamera.ActiveCam].LookingRight)
			lookingRight = true;
	}

	if (lookingLeft || lookingRight || CPad::GetPad(0)->GetCarGunFired()) {
		if (lookingLeft) {
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_RHS);
			if (anim)
				anim->blendDelta = -1000.0f;
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_FORWARD);
			if (anim)
				anim->blendDelta = -1000.0f;
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_LHS);
			if (anim == 0 || anim->blendDelta < 0.0f)
				anim = CAnimManager::AddAnimation(driver->GetClump(), m_bikeAnimType, ANIM_BIKE_DRIVEBY_LHS);
		} else if (lookingRight) {
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_LHS);
			if (anim)
				anim->blendDelta = -1000.0f;
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_FORWARD);
			if (anim)
				anim->blendDelta = -1000.0f;
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_RHS);
			if (anim == 0 || anim->blendDelta < 0.0f)
				anim = CAnimManager::AddAnimation(driver->GetClump(), m_bikeAnimType, ANIM_BIKE_DRIVEBY_RHS);
		} else {
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_LHS);
			if (anim)
				anim->blendDelta = -1000.0f;
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_RHS);
			if (anim)
				anim->blendDelta = -1000.0f;
			anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_FORWARD);
			if (anim == 0 || anim->blendDelta < 0.0f)
				anim = CAnimManager::AddAnimation(driver->GetClump(), m_bikeAnimType, ANIM_BIKE_DRIVEBY_FORWARD);
		}

		if (!anim || !anim->IsRunning()) {
			if (CPad::GetPad(0)->GetCarGunFired() && CTimer::GetTimeInMilliseconds() > weapon->m_nTimer) {
				weapon->FireFromCar(this, lookingLeft, lookingRight);
				weapon->m_nTimer = CTimer::GetTimeInMilliseconds() + 70;
			}
		}
	} else {
		weapon->Reload();
		anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_LHS);
		if (anim)
			anim->blendDelta = -1000.0f;
		anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_RHS);
		if (anim)
			anim->blendDelta = -1000.0f;
		anim = RslAnimBlendElementGroupGetAssociation(driver->GetClump(), ANIM_BIKE_DRIVEBY_FORWARD);
		if (anim)
			anim->blendDelta = -1000.0f;
	}
}

void
CVehicle::DoFixedMachineGuns()
{
	if (TheCamera.Cams[TheCamera.ActiveCam].DirectionWasLooking != LOOKING_FORWARD)
		return;
	if (CPad::GetPad(0)->GetCarGunFired() && !bGunSwitchedOff)
		FireFixedMachineGuns();
	else if (CTimer::GetTimeInMilliseconds() > m_nGunFiringTime + FIXED_GUN_RELOAD_TIME)
		m_nAmmoInClip = FIXED_GUN_ROUNDS;
}

void
CVehicle::FireFixedMachineGuns()
{
	if (CTimer::GetTimeInMilliseconds() <= m_nGunFiringTime + FIXED_GUN_INTERVAL)
		return;
	m_nGunFiringTime = CTimer::GetTimeInMilliseconds();

	CVector offset, source, target;
	float dx = GetForward().x;
	float dy = GetForward().y;
	float d = MaxF(sqrtf(dx * dx + dy * dy), 0.1f);
	dx /= d;
	dy /= d;

	offset = CVector(0.95f, 9.3f, 0.85f);
	source = GetMatrix() * offset;
	target = source + CVector(dx * 60.0f, dy * 60.0f, 0.0f);
	target += CVector(((int32)(CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.015f,
		((int32)(CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.015f,
		((int32)(CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.02f);
	CWeapon::DoTankDoomAiming(this, (CEntity *)pDriver, &source, &target);
	FireOneInstantHitRound(&source, &target, FIXED_GUN_DAMAGE);

	offset = CVector(-0.95f, 9.3f, 0.85f);
	source = GetMatrix() * offset;
	target = source + CVector(dx * 60.0f, dy * 60.0f, 0.0f);
	target += CVector(((int32)(CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.015f,
		((int32)(CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.015f,
		((int32)(CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.02f);
	CWeapon::DoTankDoomAiming(this, (CEntity *)pDriver, &source, &target);
	FireOneInstantHitRound(&source, &target, FIXED_GUN_DAMAGE);

	DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);

	if (--m_nAmmoInClip == 0) {
		m_nAmmoInClip = FIXED_GUN_ROUNDS;
		m_nGunFiringTime = CTimer::GetTimeInMilliseconds() + FIXED_GUN_RELOAD_TIME;
	}
}
