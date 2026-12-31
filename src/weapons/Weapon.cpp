// Weapon.cpp. Follows Vice City, adapted to the LCS code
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

enum { FIXED_GUN_ROUNDS = 20, FIXED_GUN_INTERVAL = 150, FIXED_GUN_RELOAD_TIME = 1400, FIXED_GUN_DAMAGE = 15 };

float fHunterAimingAngle = 30.0f; // 0x3D715C
float fSeaSparrowAimingAngle = 10.0f; // 0x3D7160
// names of the next three are ours (used in CWeapon::FireInstantHit)
float fPlayerAimInaccuracy = 2.5f; // 0x3D7148
float fPlayerAimDistance = 5.0f; // 0x3D714C
float fPrevPlayerRotation = 0.0f; // 0x3D7150
void FireInstantHitParticles(int32 weaponType, const CVector &source, const CVector &target, uint16 firingRate,
	CEntity *shooter, const CVector2D &moveSpeed, bool isRotating, bool isMoving);

CWeapon::CWeapon(eWeaponType type, int32 ammo)
{
	m_eWeaponType = type;
	unk_18 = 0;
	m_eWeaponState = WEAPONSTATE_READY;
	m_nAmmoTotal = Min(99999, ammo);
	m_nAmmoInClip = 0;
	Reload();
	m_nTimer = 0;
	m_bAddRotOffset = false;
}

void
CWeapon::InitialiseWeapons()
{
	CShotInfo::Initialise();
	CExplosion::Initialise();
	CProjectileInfo::Initialise();
	CBulletInfo::Initialise();
	bPhotographHasBeenTaken = false;
}

void
CWeapon::UpdateWeapons()
{
	CShotInfo::Update();
	CExplosion::Update();
	CProjectileInfo::Update();
	CBulletInfo::Update();
}

void
CWeapon::Initialise(eWeaponType type, int32 ammo)
{
	m_eWeaponType = type;
	unk_18 = 0;
	m_eWeaponState = WEAPONSTATE_READY;
	m_nAmmoTotal = Min(99999, ammo);
	m_nAmmoInClip = 0;
	Reload();
	m_nTimer = 0;
	int32 modelId = CWeaponInfo::GetWeaponInfo(m_eWeaponType)->m_nModelId;
	int32 model2Id = CWeaponInfo::GetWeaponInfo(m_eWeaponType)->m_nModel2Id;
	if (modelId != -1)
		CModelInfo::GetModelInfo(modelId)->AddRef();
	if (model2Id != -1)
		CModelInfo::GetModelInfo(model2Id)->AddRef();
}

void
CWeapon::Shutdown()
{
	int32 modelId = CWeaponInfo::GetWeaponInfo(m_eWeaponType)->m_nModelId;
	if (modelId != -1)
		CModelInfo::GetModelInfo(modelId)->RemoveRef();
	m_eWeaponType = WEAPONTYPE_UNARMED;
	m_eWeaponState = WEAPONSTATE_READY;
	m_nAmmoTotal = 0;
	m_nAmmoInClip = 0;
	m_nTimer = 0;
}

bool
CWeapon::Fire(CEntity *shooter, CVector *fireSource)
{
	CVector fireOffset(0.0f, 0.0f, 0.6f);
	CVector *source = fireSource;
	bool addFireRateAsDelay = true;
	if (!fireSource) {
		fireOffset = shooter->GetMatrix() * fireOffset;
		source = &fireOffset;
	}
	if (m_bAddRotOffset) {
		float heading = RADTODEG(shooter->GetForward().Heading());
		float angle = heading * 0.017453216f;
		(*source).x += -Sin(angle) * 0.15f;
		(*source).y += Cos(angle) * 0.15f;
	}
	if (m_eWeaponState != WEAPONSTATE_READY && m_eWeaponState != WEAPONSTATE_FIRING)
		return false;
	bool fired;
	if (GetInfo()->m_eWeaponFire != WEAPON_FIRE_MELEE) {
		if (m_nAmmoInClip <= 0) {
			if (m_nAmmoTotal > 0 && m_eWeaponState != WEAPONSTATE_RELOADING)
				Reload();
			else
				return false;
		}
		switch (m_eWeaponType) {
		case WEAPONTYPE_SHOTGUN:
		case WEAPONTYPE_SPAS12_SHOTGUN:
		case WEAPONTYPE_STUBBY_SHOTGUN: {
			addFireRateAsDelay = true;
			fired = FireShotgun(shooter, source);
			break;
		}
		case WEAPONTYPE_SNIPERRIFLE:
		case WEAPONTYPE_LASERSCOPE: {
			if (FindPlayerPed() == shooter)
				fired = FireSniper(shooter);
			else
				fired = FireInstantHit(shooter, source);
			break;
		}
		case WEAPONTYPE_COLT45:
		case WEAPONTYPE_PYTHON:
		case WEAPONTYPE_UZI:
		case WEAPONTYPE_TEC9:
		case WEAPONTYPE_SILENCED_INGRAM:
		case WEAPONTYPE_MP5:
		case WEAPONTYPE_M4:
		case WEAPONTYPE_RUGER:
		case WEAPONTYPE_M60:
		case WEAPONTYPE_MINIGUN:
		case WEAPONTYPE_HELICANNON: {
			if ((TheCamera.PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON ||
					TheCamera.PlayerWeaponMode.Mode == CCam::MODE_HELICANNON_1STPERSON) &&
				shooter == FindPlayerPed()) {
				addFireRateAsDelay = true;
				fired = FireM16_1stPerson(shooter);
			} else {
				addFireRateAsDelay = false;
				fired = FireInstantHit(shooter, source);
			}
			break;
		}
		case WEAPONTYPE_ROCKETLAUNCHER: {
			if (shooter->GetType() == ENTITY_TYPE_PED && ((CPed *)shooter)->m_pSeekTarget != NULL) {
				CVector dist;
				dist = shooter->GetPosition() - ((CPed *)shooter)->m_pSeekTarget->GetPosition();
				float distToTarget = dist.Magnitude();
				if (distToTarget > 8.0f || ((CPed *)shooter)->IsPlayer())
					fired = FireProjectile(shooter, source, 0.0f);
				else
					fired = false;
			} else
				fired = FireProjectile(shooter, source, 0.0f);
			break;
		}
		case WEAPONTYPE_MOLOTOV:
		case WEAPONTYPE_GRENADE:
		case WEAPONTYPE_DETONATOR_GRENADE:
		case WEAPONTYPE_TEARGAS: {
			if (shooter == FindPlayerPed()) {
				fired = FireProjectile(shooter, source, ((CPlayerPed *)shooter)->m_fAttackButtonCounter * 0.037499998f);
			} else if (shooter->GetType() == ENTITY_TYPE_PED && ((CPed *)shooter)->m_pSeekTarget != NULL) {
				CVector dist;
				dist = shooter->GetPosition() - ((CPed *)shooter)->m_pSeekTarget->GetPosition();
				float distToTarget = dist.Magnitude();
				float power = (distToTarget - 10.0f) * 0.02f;
				if (power < 0.2f)
					power = 0.2f;
				if (power > 1.0f)
					power = 1.0f;
				fired = FireProjectile(shooter, source, power);
			} else
				fired = FireProjectile(shooter, source, 0.3f);
			if (m_eWeaponType == WEAPONTYPE_DETONATOR_GRENADE) {
				((CPed *)shooter)->GiveWeapon(WEAPONTYPE_DETONATOR, 1, true);
				((CPed *)shooter)->m_weapons[((CPed *)shooter)->GetWeaponSlot(WEAPONTYPE_DETONATOR)].m_eWeaponState =
					WEAPONSTATE_READY;
				((CPed *)shooter)->SetCurrentWeapon(WEAPONTYPE_DETONATOR);
			}
			break;
		}
		case WEAPONTYPE_FLAMETHROWER: {
			fired = FireAreaEffect(shooter, source);
			break;
		}
		case WEAPONTYPE_DETONATOR: {
			CWorld::UseDetonator(shooter);
			m_nAmmoInClip = m_nAmmoTotal = 1;
			fired = true;
			break;
		}
		case WEAPONTYPE_CAMERA: {
			fired = TakePhotograph(shooter);
			break;
		}
		default: {
			debug("Unknown weapon type, Weapon.cpp");
			break;
		}
		}
		if (fired) {
			bool isPlayer = false;
			if (shooter->IsPed()) {
				CPed *shooterPed = (CPed *)shooter;
				if (m_eWeaponType != WEAPONTYPE_CAMERA) {
					shooterPed->bIsShooting = true;
					isPlayer = shooterPed->IsPlayer() != 0;
				}
				DMAudio.PlayOneShot(shooterPed->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
				if (isPlayer) {
					CPed *aimPed = (CPed *)shooterPed->m_pSeekTarget;
					if (aimPed) {
						if (aimPed->IsPed())
							shooterPed->Say(SOUND_PED_ON_FIRE);
					}
				}
			}
			switch (m_eWeaponType) {
			case WEAPONTYPE_COLT45:
			case WEAPONTYPE_PYTHON:
			case WEAPONTYPE_SHOTGUN:
			case WEAPONTYPE_SPAS12_SHOTGUN:
			case WEAPONTYPE_STUBBY_SHOTGUN:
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
				if (shooter == FindPlayerPed())
					CStats::RoundsFiredByPlayer++;
				break;
			case WEAPONTYPE_GRENADE:
			case WEAPONTYPE_DETONATOR_GRENADE:
			case WEAPONTYPE_MOLOTOV:
			case WEAPONTYPE_ROCKET:
			case WEAPONTYPE_ROCKETLAUNCHER:
			case WEAPONTYPE_DETONATOR:
			case WEAPONTYPE_HELICANNON: CStats::KgsOfExplosivesUsed++; break;
			}
			if (m_nAmmoInClip > 0)
				m_nAmmoInClip--;
			if (m_nAmmoTotal > 0 && (m_nAmmoTotal < 25000 || isPlayer) &&
				(!isPlayer || CStats::GetPercentageProgress() < 100.0f || m_eWeaponType == WEAPONTYPE_DETONATOR))
				m_nAmmoTotal--;
			if (m_eWeaponState == WEAPONSTATE_READY && m_eWeaponType == WEAPONTYPE_FLAMETHROWER)
				DMAudio.PlayOneShot(((CPhysical *)shooter)->m_audioEntityId, SOUND_WEAPON_FLAMETHROWER_FIRE, 0.0f);
			m_eWeaponState = WEAPONSTATE_FIRING;
			if (m_nAmmoInClip == 0) {
				if (m_nAmmoTotal == 0) {
					if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_CAMERA)
						CPad::GetPad(0)->Clear(false);
					return true;
				}
				m_eWeaponState = WEAPONSTATE_RELOADING;
				m_nTimer = CTimer::GetTimeInMilliseconds() + GetInfo()->m_nReload;
				if (shooter == FindPlayerPed()) {
					if (CWorld::Players[CWorld::PlayerInFocus].m_bFastReload)
						m_nTimer = CTimer::GetTimeInMilliseconds() + (int32)GetInfo()->m_nReload / 4;
				}
				return true;
			}
			if (addFireRateAsDelay)
				m_nTimer = CTimer::GetTimeInMilliseconds() + GetInfo()->m_nFiringRate;
			else
				m_nTimer = CTimer::GetTimeInMilliseconds();
		}
	} else {
		if (m_eWeaponState != WEAPONSTATE_FIRING) {
			m_nTimer = CTimer::GetTimeInMilliseconds() + GetInfo()->m_nReload;
			m_eWeaponState = WEAPONSTATE_FIRING;
			if (shooter->IsPed() && m_eWeaponType != WEAPONTYPE_CHAINSAW) {
				DMAudio.PlayOneShot(((CPed *)shooter)->m_audioEntityId, SOUND_MELEE_ATTACK_START, m_eWeaponType << 8);
			}
		}
		FireMelee(shooter, *source);
	}
	if (m_eWeaponType == WEAPONTYPE_UNARMED || m_eWeaponType == WEAPONTYPE_BASEBALLBAT)
		return true;
	else
		return fired;
}

void
CWeapon::RemovePlayersRemoteDetonatorForThisVehicle(CEntity *entity)
{
	if (entity && FindPlayerPed() && entity == FindPlayerPed() &&
		FindPlayerPed()->GetWeapon()->m_eWeaponType == WEAPONTYPE_DETONATOR) {
		FindPlayerPed()->GetWeapon()->m_nAmmoInClip = 0;
		FindPlayerPed()->GetWeapon()->m_nAmmoTotal = 0;
	}
}

bool
CWeapon::FireFromCar(CVehicle *shooter, bool left, bool right)
{
	if (m_eWeaponState != WEAPONSTATE_READY && m_eWeaponState != WEAPONSTATE_FIRING)
		return false;
	if (m_nAmmoInClip <= 0)
		return false;

	if (FireInstantHitFromCar(shooter, left, right)) {
		if (shooter) {
			if (shooter->pDriver)
				DMAudio.PlayOneShot(shooter->pDriver->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
			else
				DMAudio.PlayOneShot(shooter->m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
		}
		if (shooter && shooter->pDriver && shooter->pDriver == FindPlayerPed())
			CStats::RoundsFiredByPlayer++;

		if (m_nAmmoInClip > 0)
			m_nAmmoInClip--;

		if (m_nAmmoTotal < 25000 && m_nAmmoTotal > 0 &&
			(!shooter || shooter->GetStatus() != STATUS_PLAYER || CStats::GetPercentageProgress() < 100.0f))
			m_nAmmoTotal--;

		m_eWeaponState = WEAPONSTATE_FIRING;

		if (m_nAmmoInClip == 0) {
			if (m_nAmmoTotal == 0)
				return true;

			m_eWeaponState = WEAPONSTATE_RELOADING;
			m_nTimer = CTimer::GetTimeInMilliseconds() + GetInfo()->m_nReload;
			return true;
		}
		m_nTimer = CTimer::GetTimeInMilliseconds() + GetInfo()->m_nFiringRate;
	}
	return true;
}

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
static inline int32
GetBulletDamage(CWeaponInfo *info, bool quadDamage)
{
	return !quadDamage ? info->m_nDamage : Min(255, info->m_nDamage * 4);
}
static inline float
GetVehicleDamage(CWeaponInfo *info, bool quadDamage, float scale)
{
	return GetBulletDamage(info, quadDamage) * scale;
} // name ours

bool
CWeapon::FireMelee(CEntity *shooter, CVector &fireSource)
{
	CVector collisionDist;
	CPed *nearPed;
	CWeaponInfo *info = GetInfo();
	int32 damageEntityRegistered = 0;
	bool collided;
	bool anim2Playing = false;

	if (CPed::GetFireAnimGround(info, false) != (AnimationId)0) {
		if (RslAnimBlendElementGroupGetAssociation(
				(RslElementGroup *)shooter->m_rslObject, CPed::GetFireAnimGround(info, false)))
			anim2Playing = true;
	}

	CPed *shooterPed = (CPed *)shooter;

	if (shooterPed == FindPlayerPed()) {
		if (GetWeaponType() == WEAPONTYPE_GOLFCLUB || GetWeaponType() == WEAPONTYPE_NIGHTSTICK ||
			GetWeaponType() == WEAPONTYPE_BASEBALLBAT || GetWeaponType() == WEAPONTYPE_HAMMER ||
			GetWeaponType() == WEAPONTYPE_CLEAVER || GetWeaponType() == WEAPONTYPE_MACHETE ||
			GetWeaponType() == WEAPONTYPE_KATANA || GetWeaponType() == WEAPONTYPE_CHAINSAW) {
			CGlass::BreakGlassPhysically(fireSource, info->GetRadius());

			if (GetWeaponType() == WEAPONTYPE_CHAINSAW)
				CEventList::RegisterEvent(EVENT_GUNSHOT, EVENT_ENTITY_PED, FindPlayerPed(), FindPlayerPed(), 1000);
		}
	}

	bool quadDamage = false;
	if (shooterPed == FindPlayerPed())
		quadDamage = FindPlayerPed()->HasQuadDamage() != 0;

	for (uint16 i = 0; i < shooterPed->m_numNearPeds; i++) {
		collided = false;
		CPed *victimPed = NULL;
		CPed *netPed = NULL; //! GUESS: never set; Vice City Stories has the ped of another player here
		if (i < shooterPed->m_numNearPeds) {
			victimPed = shooterPed->m_nearPeds[i];
			nearPed = victimPed;
		}

		int32 victimType = victimPed->m_nPedType;
		if (victimPed &&
			!((victimType != shooterPed->m_nPedType || victimPed == shooterPed->m_pSeekTarget) &&
				victimPed != shooterPed->m_leader) &&
			(CGeneral::GetRandomNumber() & 31))
			continue;

		if (shooterPed->IsGangMember() && victimPed && !victimPed->CanBeDamagedByThisGangMember(shooterPed))
			continue;

		uint32 pedState = victimPed->m_nPedState;
		if (pedState == PED_DRIVING &&
			(GetWeaponType() < WEAPONTYPE_SCREWDRIVER || (info->m_Flags & WEAPONFLAG_FIGHTMODE)))
			continue;

		float radius = info->GetRadius() + nearPed->GetBoundRadius();
		if (!(nearPed->bUsesCollision || pedState == PED_DEAD || pedState == PED_DRIVING))
			continue;

		CVector victimDist = nearPed->GetPosition() - fireSource;
		bool inRange = victimDist.MagnitudeSqr() < SQR(radius);
		if (!inRange)
			continue;

		CColModel *victimPedCol = &gpTempColModels->ms_colModelPed1;
		bool useLocalPos = false;
		if (pedState == PED_FALL || (pedState == PED_DIE && (victimPed == NULL || victimPed->bIsPedDieAnimPlaying)) ||
			(victimPed &&
				(victimPed->GetWaitState() == WAITSTATE_SUN_BATHE_IDLE ||
					victimPed->GetWaitState() == WAITSTATE_SIT_IDLE))) {
			victimPedCol = ((CPedModelInfo *)CModelInfo::GetModelInfo(nearPed->GetModelIndex()))
							   ->AnimatePedColModelSkinnedWorld((RslElementGroup *)nearPed->m_rslObject);
			useLocalPos = true;
		} else if (pedState == PED_DIE || pedState == PED_DEAD) {
			victimPedCol = &CTempColModels::ms_colModelPedGroundHit;
		}

		for (uint16 s = 0; s < victimPedCol->numSpheres; s++) {
			if (useLocalPos) {
				collisionDist = CVector(victimPedCol->spheres[s].center) - fireSource;
			} else {
				collisionDist = nearPed->GetPosition() + victimPedCol->spheres[s].center;
				collisionDist = collisionDist - fireSource;
			}

			radius = victimPedCol->spheres[s].radius + info->GetRadius();
			if (collisionDist.MagnitudeSqr() < SQR(radius)) {
				collided = true;
				break;
			}
		}

		if (((victimPed && victimPed->IsPlayer()) || (netPed && netPed->IsPlayer())) && pedState == PED_GETUP)
			continue;
		if (!collided)
			continue;

		float victimPedHealth = victimPed ? victimPed->m_fHealth : 0.0f;
		CVector bloodPos = fireSource + collisionDist * 0.7f;
		CVector2D posOffset;
		posOffset.x = shooterPed->GetPosition().x - nearPed->GetPosition().x;
		posOffset.y = shooterPed->GetPosition().y - nearPed->GetPosition().y;
		uint16 localDir = victimPed->GetLocalDirection(posOffset);

		bool isHeavy;
		if (GetWeaponType() == WEAPONTYPE_BASEBALLBAT || GetWeaponType() == WEAPONTYPE_NIGHTSTICK ||
			GetWeaponType() == WEAPONTYPE_GOLFCLUB || GetWeaponType() == WEAPONTYPE_KATANA ||
			GetWeaponType() == WEAPONTYPE_KNIFE || GetWeaponType() == WEAPONTYPE_CLEAVER ||
			GetWeaponType() == WEAPONTYPE_MACHETE)
			isHeavy = true;
		else
			isHeavy = false;

		if (shooterPed->m_fDamageImpulse == 0.0f)
			shooterPed->m_pDamageEntity = victimPed;
		damageEntityRegistered = 3;

		if (victimPed) {
			if (victimPed->bInVehicle) {
				CVehicle *victimVeh = victimPed->m_pMyVehicle;
				if (victimVeh && victimVeh->m_vehType == VEHICLE_TYPE_BIKE) {
					((CBike *)victimVeh)->KnockOffRider(m_eWeaponType, localDir, victimPed, false);
					if (victimVeh->pDriver)
						victimVeh->pDriver->ReactToAttack(shooterPed);
					else if (victimVeh->pPassengers[0])
						victimVeh->pPassengers[0]->ReactToAttack(shooterPed);
					continue;
				}
			}

			if (victimPed && victimPed->m_nPedState != PED_DIE && victimPed->m_nPedState != PED_DEAD)
				victimPed->ReactToAttack(shooterPed);

			uint8 hitLevel = HITLEVEL_HIGH;
			if (isHeavy &&
				(victimPed->GetWaitState() == WAITSTATE_SUN_BATHE_IDLE || victimPed->m_nPedState == PED_FALL ||
					victimPed->m_nPedState == PED_DIE || victimPed->m_nPedState == PED_DEAD))
				hitLevel = HITLEVEL_GROUND;
			victimPed->StartFightDefend(shooterPed, localDir, hitLevel, 10);
		}

		if (!(pedState == PED_DIE || pedState == PED_DEAD)) {
			int32 damage = 0;
			if (shooterPed->IsPlayer() && isHeavy && anim2Playing)
				damage = 100;
			else if (shooterPed->IsPlayer() && ((CPlayerPed *)shooterPed)->m_bAdrenalineActive)
				damage = GetBulletDamage(info, quadDamage) * 3.5f;
			else if (((victimPed && victimPed->IsPlayer()) || (netPed && netPed->IsPlayer())) && isHeavy)
				damage = GetBulletDamage(info, quadDamage) * 2.0f;
			else if (shooterPed->IsPlayer() && GetWeaponType() == WEAPONTYPE_KATANA)
				damage = 100;
			else
				damage = GetBulletDamage(info, quadDamage);

			if (victimPed)
				victimPed->InflictDamage(shooterPed, m_eWeaponType, damage, PEDPIECE_TORSO, localDir);
		}

		if (nearPed->GetIsOnScreen()) {
			CVector dir = collisionDist / (collisionDist.Magnitude() * 10.0f);

			CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, dir);
			CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, dir);
			CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, dir);

			if (isHeavy) {
				dir.x += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f);
				dir.y += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f);
				CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, dir);

				dir.x += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f);
				dir.y += CGeneral::GetRandomNumberInRange(-0.05f, 0.05f);
				CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, dir);
			}

			if (GetWeaponType() == WEAPONTYPE_CHAINSAW) {
				if ((pedState != PED_DEAD && !((CTimer::GetFrameCounter() + 17) & 1)) ||
					(pedState == PED_DEAD && !((CTimer::GetFrameCounter() + 17) & 3)))
					CParticle::AddParticle(PARTICLE_TEST, bloodPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.2f);

				CParticle::AddParticle(PARTICLE_BLOOD_SMALL, bloodPos, dir + CVector(0.0f, 0.0f, 0.2f));
				CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, dir + CVector(0.0f, 0.0f, 0.2f));
				CParticle::AddParticle(PARTICLE_BLOOD, bloodPos, dir + CVector(0.0f, 0.0f, 0.1f));
				CParticle::AddParticle(PARTICLE_DEBRIS2, bloodPos, CVector(0.0f, 0.0f, 0.01f));

				if (shooterPed->IsPed() && unk_18 < 0) {
					DMAudio.PlayOneShot(shooterPed->m_audioEntityId, SOUND_PED_CRUNCH, 1.0f);
					unk_18 = CGeneral::GetRandomNumberInRange(0, 3);
				} else
					unk_18--;
			}

			if (info->m_AnimToPlay == ASSOCGRP_KNIFE) {
				dir += 0.05f * shooterPed->GetRight() + 0.1f * shooterPed->GetUp();
				CParticle::AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, dir);
				CParticle::AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, dir);
				CParticle::AddParticle(PARTICLE_BLOOD_SPURT, bloodPos, dir);
			}
		}

		if (victimPed) {
			if (!(pedState == PED_FALL || pedState == PED_DIE || pedState == PED_DEAD)) {
				if (victimPed->m_fHealth > 0.0f &&
					((victimPed->m_fHealth < 30.0f && victimPedHealth > 30.0f) ||
						(!victimPed->IsPlayer() && (isHeavy || GetWeaponType() == WEAPONTYPE_BRASSKNUCKLE)))) {
					posOffset.Normalise();
					victimPed->bIsStanding = false;
					if (GetWeaponType() == WEAPONTYPE_CHAINSAW)
						victimPed->ApplyMoveForce(CVector(posOffset.x * -2.0f, posOffset.y * -2.0f, 2.0f));
					else
						victimPed->ApplyMoveForce(CVector(posOffset.x * -5.0f, posOffset.y * -5.0f, 3.0f));

					if (isHeavy && !victimPed->IsPlayer())
						victimPed->SetFall(3000, AnimationId(ANIM_STD_HIGHIMPACT_FRONT + localDir), false);
					else
						victimPed->SetFall(1500, AnimationId(ANIM_STD_HIGHIMPACT_FRONT + localDir), false);

					shooterPed->m_pSeekTarget = victimPed;
					victimPed->RegisterReference((CEntity **)&shooterPed->m_pSeekTarget);
				}
			} else if (victimPed->m_nPedState == PED_DIE && !anim2Playing) {
				posOffset.Normalise();
				victimPed->bIsStanding = false;
				if (GetWeaponType() == WEAPONTYPE_CHAINSAW)
					victimPed->ApplyMoveForce(CVector(posOffset.x * -1.0f, posOffset.y * -1.0f, 1.0f));
				else
					victimPed->ApplyMoveForce(CVector(posOffset.x * -5.0f, posOffset.y * -5.0f, 3.0f));
			}
		}

		m_eWeaponState = WEAPONSTATE_MELEE_MADECONTACT;

		if (victimPed) {
			if (GetWeaponType() == WEAPONTYPE_KNIFE || GetWeaponType() == WEAPONTYPE_KATANA ||
				GetWeaponType() == WEAPONTYPE_MACHETE || GetWeaponType() == WEAPONTYPE_CHAINSAW) {
				if (victimPed->m_nPedType == PEDTYPE_COP)
					CEventList::RegisterEvent(
						EVENT_ASSAULT_NASTYWEAPON_POLICE, EVENT_ENTITY_PED, victimPed, shooterPed, 2000);
				else
					CEventList::RegisterEvent(EVENT_ASSAULT_NASTYWEAPON, EVENT_ENTITY_PED, victimPed, shooterPed, 2000);
			} else {
				if (victimPed->m_nPedType == PEDTYPE_COP)
					CEventList::RegisterEvent(EVENT_ASSAULT_POLICE, EVENT_ENTITY_PED, victimPed, shooterPed, 2000);
				else
					CEventList::RegisterEvent(EVENT_ASSAULT, EVENT_ENTITY_PED, victimPed, shooterPed, 2000);
			}
		} else if (netPed) {
			CEventList::RegisterEvent(EVENT_ASSAULT, EVENT_ENTITY_PED, netPed, shooterPed, 2000);
		}
	}

	CAutomobile *nearCar = (CAutomobile *)CWorld::TestSphereAgainstWorld(
		fireSource, info->GetRadius(), NULL, false, true, false, false, false, false);
	if (nearCar && nearCar->m_vehType == VEHICLE_TYPE_CAR) {
		m_eWeaponState = WEAPONSTATE_MELEE_MADECONTACT;

		if (shooterPed == FindPlayerPed()) {
			if (nearCar->IsLawEnforcementVehicle()) {
				if (CWanted::WorkOutPolicePresence(shooterPed->GetPosition(), 40.0f) > 0)
					FindPlayerPed()->SetWantedLevelNoDrop(1);
			}
		}

		float oldHealth = nearCar->m_fHealth;
		if (GetWeaponType() == WEAPONTYPE_CHAINSAW) {
			for (int16 i = 0; i < 4; i++) {
				CParticle::AddParticle(PARTICLE_SPARK_SMALL, gaTempSphereColPoints[0].point, CVector(0.0f, 0.0f, 0.3f));
				CParticle::AddParticle(
					PARTICLE_SPARK, gaTempSphereColPoints[0].point, gaTempSphereColPoints[0].normal * 0.1f);
			}
		}

		uint8 piece = gaTempSphereColPoints[0].surfaceB.piece;
		if (GetWeaponType() == WEAPONTYPE_CHAINSAW) {
			nearCar->VehicleDamage(nearCar->pHandling->GetMass() * GetVehicleDamage(info, quadDamage, 0.00075f), piece);
		} else {
			nearCar->VehicleDamage(nearCar->pHandling->GetMass() * GetVehicleDamage(info, quadDamage, 0.01f), piece);
		}
		if (nearCar->m_fHealth < oldHealth) {
			nearCar->m_nLastWeaponDamage = m_eWeaponType;
			nearCar->m_pLastDamageEntity = shooterPed;
		}

		if (shooterPed->m_fDamageImpulse == 0.0f)
			shooterPed->m_pDamageEntity = nearCar;
		damageEntityRegistered = 2;

		if (FindPlayerPed()->GetWeapon() == this && nearCar->VehicleCreatedBy != MISSION_VEHICLE) {
			if (nearCar->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_PLOUGH_THROUGH ||
				(base::RandomReal() > 0.5f && nearCar->AutoPilot.m_nCarMission == MISSION_CRUISE)) {
				CPed *driver = nearCar->pDriver;
				if (driver && driver->m_objective != OBJECTIVE_LEAVE_CAR &&
					driver->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT &&
					driver->m_objective != OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE) {
					if (nearCar->AutoPilot.m_nDrivingStyle != DRIVINGSTYLE_PLOUGH_THROUGH)
						nearCar->AutoPilot.m_nCruiseSpeed = nearCar->AutoPilot.m_nCruiseSpeed * 1.5f;
					nearCar->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_PLOUGH_THROUGH;
				}
			} else {
				int32 leaveCarDelay = 200;
				CPed *driver = nearCar->pDriver;
				if (driver && driver->CharCreatedBy != MISSION_CHAR) {
					if (driver->m_pedStats->m_temper > driver->m_pedStats->m_fear) {
						driver->SetObjective(OBJECTIVE_KILL_CHAR_ON_FOOT, FindPlayerPed());
						driver->m_objectiveTimer = CTimer::GetTimeInMilliseconds() + 10000;
						driver->m_prevObjective = OBJECTIVE_KILL_CHAR_ON_FOOT;
					} else {
						driver->SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
					}
					driver->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + 200;
					leaveCarDelay += 200;
				}

				for (int32 j = 0; j < nearCar->m_nNumPassengers; j++) {
					CPed *passenger = nearCar->pPassengers[j];
					if (passenger && passenger->CharCreatedBy != MISSION_CHAR) {
						if (passenger->m_pedStats->m_temper > passenger->m_pedStats->m_fear)
							passenger->SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
						else
							passenger->SetObjective(OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE);
						passenger->m_leaveCarTimer = CTimer::GetTimeInMilliseconds() + leaveCarDelay;
						leaveCarDelay += 200;
					}
				}
			}
		}
	}

	if (GetWeaponType() == WEAPONTYPE_CHAINSAW) {
		CEntity *nearStatic =
			CWorld::TestSphereAgainstWorld(fireSource, info->GetRadius(), NULL, true, false, false, true, false, false);
		if (nearStatic) {
			for (int16 i = 0; i < 4; i++) {
				CParticle::AddParticle(PARTICLE_SPARK_SMALL, gaTempSphereColPoints[0].point, CVector(0.0f, 0.0f, 0.3f));
				CParticle::AddParticle(
					PARTICLE_SPARK, gaTempSphereColPoints[0].point, gaTempSphereColPoints[0].normal * 0.1f);
			}

			if (!damageEntityRegistered) {
				m_eWeaponState = WEAPONSTATE_MELEE_MADECONTACT;
				if (shooterPed->m_fDamageImpulse == 0.0f)
					shooterPed->m_pDamageEntity = nearStatic;
			}

			if (nearStatic->IsObject() && ((CObject *)nearStatic)->m_nCollisionDamageEffect >= 20) {
				((CObject *)nearStatic)->ObjectDamage(200.0f, NULL);
				((CObject *)nearStatic)->m_nLastWeaponToDamage = m_eWeaponType;
			}
		}
	}
	return true;
}

bool
CWeapon::FireInstantHit(CEntity *shooter, CVector *fireSource)
{
	CPed *shooterPed = (CPed *)shooter;
	uint32 i;
	CEntity *victim = NULL;
	bool isMoving = false;
	CWeaponInfo *info = GetInfo();
	bool isRotating = false;
	CVector target;
	CVector source = *fireSource;
	CColPoint point;
	CVector moveSpeed = ((CPhysical *)shooter)->GetMoveSpeed();

	float heading = RADTODEG(shooter->GetHeading());
	float angle = heading * 0.017453216f;
	CVector2D ahead;
	ahead.x = -Sin(angle);
	ahead.y = Cos(angle);
	ahead.Normalise();

	{
		CVector absSpeed = moveSpeed;
		absSpeed.x = Abs(absSpeed.x);
		absSpeed.y = Abs(absSpeed.y);
		if (absSpeed.x > 0.0f && absSpeed.y > 0.0f)
			isMoving = true;
	}

	if (FindPlayerPed() == shooter) {
		float rotDiff = Abs(fPrevPlayerRotation - shooterPed->m_fRotationCur);
		fPrevPlayerRotation = shooterPed->m_fRotationCur;
		if (rotDiff > 0.0f)
			isRotating = true;
	}

	bool quadDamage = false;
	if (shooter == FindPlayerPed())
		quadDamage = FindPlayerPed()->HasQuadDamage() != 0;

	if (shooter->IsPed() && shooterPed->m_pPointGunAt) {
		CEntity *threatAttack = shooterPed->m_pPointGunAt;
		if (shooterPed->m_pedIK.m_flags & CPedIK::GUN_POINTED_SUCCESSFULLY) {
			CVector threatPos = threatAttack->GetPosition(); // not used
			float inaccuracy = 100.0f - shooterPed->m_wepAccuracy;

			if (threatAttack->IsPed()) {
				GetPedMidPosition((CPed *)threatAttack, target);
				((CPed *)threatAttack)->ReactToPointGun(shooter);
			} else
				target = threatAttack->GetPosition();

			target -= source;
			float dist = MaxOp(target.Magnitude(), 0.01f);
			target *= info->m_fRange / dist;
			target += source;

			if (shooter == FindPlayerPed() && inaccuracy != 0.0f) {
				inaccuracy *= MinOp(fPlayerAimDistance / dist, 1.0f);
				inaccuracy *= fPlayerAimInaccuracy * FindPlayerPed()->m_fAttackButtonCounter;
				if (FindPlayerPed()->bIsDucking)
					inaccuracy *= 0.4f;

				if (!FindPlayerPed()->m_bFreeAim) {
					target += inaccuracy *
						CVector(CGeneral::GetRandomNumberInRange(-0.15f, 0.15f),
							CGeneral::GetRandomNumberInRange(-0.15f, 0.15f),
							CGeneral::GetRandomNumberInRange(-0.2f, 0.2f));
				}

				int32 damage;
				CPlayerPed *player = FindPlayerPed();
				if (!quadDamage)
					damage = info->m_nDamage;
				else
					damage = Min(255, info->m_nDamage * 4);
				player->m_fAttackButtonCounter += damage * 0.04f;
			} else if (inaccuracy > 0.0f) {
				if (threatAttack == FindPlayerPed())
					inaccuracy *= Min(0.33f, FindPlayerPed()->m_vecMoveSpeed.Magnitude()) * (0.3f / 0.33f) + 0.8f;

				target += inaccuracy *
					CVector(CGeneral::GetRandomNumberInRange(-0.2f, 0.2f),
						CGeneral::GetRandomNumberInRange(-0.2f, 0.2f), CGeneral::GetRandomNumberInRange(-0.1f, 0.1f));
			}

			if (shooter == FindPlayerPed())
				CWorld::bIncludeDeadPeds = true;
			CWorld::bIncludeBikers = true;
			if (ProcessLineOfSight(source, target, point, victim, m_eWeaponType, shooter, true, true, true, true, true,
					false, false, true))
				CheckForShootingVehicleOccupant(&victim, &point, m_eWeaponType, source, target);
			CWorld::bIncludeDeadPeds = false;
			CWorld::bIncludeBikers = false;
		} else {
			CVector offset(info->m_fRange, 0.0f, 0.0f);
			target = offset;

			RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup((RslElementGroup *)shooter->m_rslObject);
			int32 idx = RslTAnimIDGetIndex(tree, shooterPed->m_pFrames[PED_HANDR]->nodeID);
			RslMatrix *mats = RslTAnimTreeGetMatrixArray(tree);
			RslV3TransformPoints(&target, &target, 1, &mats[idx]);

			CWorld::bIncludeBikers = true;
			ProcessLineOfSight(source, target, point, victim, m_eWeaponType, shooter, true, true, true, true, true,
				false, false, true);
			CWorld::bIncludeBikers = false;
		}
	} else if (ModelIndexOf(shooter) == (uint32)MI_HUNTER || ModelIndexOf(shooter) == (uint32)MI_SEASPAR) {
		target = shooter->GetForward();
		float inaccuracy = 0.6f;
		if (shooter->GetStatus() == STATUS_PLAYER) {
			target *= info->m_fRange;
			target += source;
			DoDriveByAutoAiming(FindPlayerPed(), (CVehicle *)shooter, &source, &target);
			target -= source;
			target.Normalise();
			if (ModelIndexOf(shooter) == (uint32)MI_SEASPAR)
				inaccuracy = 0.1f;
			else
				inaccuracy = 0.3f;
		}
		target += inaccuracy *
			CVector(CGeneral::GetRandomNumberInRange(-0.2f, 0.2f), CGeneral::GetRandomNumberInRange(-0.2f, 0.2f),
				CGeneral::GetRandomNumberInRange(-0.1f, 0.1f));
		target.Normalise();
		target *= info->m_fRange;
		target += source;

		CWorld::pIgnoreEntity = shooter;
		ProcessLineOfSight(
			source, target, point, victim, m_eWeaponType, shooter, true, true, true, true, true, true, false, true);
		CWorld::pIgnoreEntity = NULL;

		int32 rotSpeed = 1;
		if (m_eWeaponType == WEAPONTYPE_M4)
			rotSpeed = 4;
		else if (m_eWeaponType == WEAPONTYPE_M60)
			rotSpeed = 2;

		CVector bulletPos;
		if (CHeli::TestBulletCollision(&source, &target, &bulletPos, 4)) {
			for (i = 0; i < 16; i++)
				CParticle::AddParticle(PARTICLE_SPARK, bulletPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.0f, rotSpeed);
		}
	} else {
		heading = RADTODEG(shooter->GetHeading());
		float angle = heading * 0.017453216f;
		CVector2D dir;
		dir.x = -Sin(angle);
		dir.y = Cos(angle);
		dir.Normalise();
		dir *= info->m_fRange;
		dir.x += source.x;
		dir.y += source.y;
		target.x = dir.x;
		target.y = dir.y;
		target.z = source.z;

		CParticle::HandleShootableBirdsStuff(shooter, source);

		if (shooter->GetType() == ENTITY_TYPE_PED && shooterPed->bDoomAim &&
			(shooter != FindPlayerPed() || !(info->m_Flags & WEAPONFLAG_CANAIM)))
			DoDoomAiming(shooter, &source, &target);

		CWorld::bIncludeBikers = true;
		ProcessLineOfSight(
			source, target, point, victim, m_eWeaponType, shooter, true, true, true, true, true, false, false, true);
		CWorld::bIncludeBikers = false;

		int32 rotSpeed = m_eWeaponType == WEAPONTYPE_M4 ? 4 : 1;
		CVector bulletPos;
		if (CHeli::TestBulletCollision(&source, &target, &bulletPos, 4)) {
			for (int32 i = 0; i < 16; i++) {
				CParticle::AddParticle(PARTICLE_SPARK, bulletPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.0f, rotSpeed);
			}
		}
	}

	if (shooter->IsPed() && victim) {
		if (victim == shooterPed->m_leader)
			return false;
		if (victim->IsPed() && shooterPed->IsGangMember() &&
			!((CPed *)victim)->CanBeDamagedByThisGangMember(shooterPed))
			return false;
	}

	if (shooter->IsPed())
		CEventList::RegisterEvent(EVENT_GUNSHOT, EVENT_ENTITY_PED, shooter, shooterPed, 1000);
	else if (shooter->IsVehicle() && ((CVehicle *)shooter)->pDriver)
		CEventList::RegisterEvent(EVENT_GUNSHOT, EVENT_ENTITY_VEHICLE, shooter, ((CVehicle *)shooter)->pDriver, 1000);

	if (shooter == FindPlayerPed() && (CTimer::GetFrameCounter() & 3) == 0)
		MakePedsJumpAtShot((CPhysical *)shooter, &source, &target);

	if (victim && victim->IsObject())
		((CObject *)victim)->m_nLastWeaponToDamage = m_eWeaponType;

	FireInstantHitParticles(m_eWeaponType, source, target, info->m_nFiringRate, shooter,
		CVector2D(moveSpeed.x, moveSpeed.y), isRotating, isMoving);

	int32 rotSpeed = 1;
	if (m_eWeaponType == WEAPONTYPE_M4)
		rotSpeed = 4;
	else if (m_eWeaponType == WEAPONTYPE_M60)
		rotSpeed = 2;

	CVector bulletPos;
	if (CHeli::TestBulletCollision(&source, &target, &bulletPos, 4)) {
		for (i = 0; i < 16; i++)
			CParticle::AddParticle(PARTICLE_SPARK, bulletPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.0f, rotSpeed);
	}

	DoBulletImpact(shooter, victim, &source, &target, &point, ahead);
	return true;
}

void
FireInstantHitParticles(int32 weaponType, const CVector &source, const CVector &target, uint16 firingRate,
	CEntity *shooter, const CVector2D &moveSpeed, bool isRotating, bool isMoving)
{
	static uint8 counter = 0; // 0x3D7154

	CVector dir = source - target;
	dir.Normalise();
	CVector2D ahead(dir);
	ahead.Normalise();

	switch (weaponType) {
	case WEAPONTYPE_M4:
	case WEAPONTYPE_RUGER:
	case WEAPONTYPE_M60:
	case WEAPONTYPE_MINIGUN:
	case WEAPONTYPE_HELICANNON: {
		if (firingRate < 50 && (++counter & 1))
			return;

		CWeapon::AddGunFlashBigGuns(source, target);

		CVector gunshellPos = source;
		gunshellPos.x -= ahead.x * 0.65f;
		gunshellPos.y -= ahead.y * 0.65f;
		CVector forward(ahead.x, ahead.y, 0.0f);
		CVector up(0.0f, 0.0f, 5.0f);
		CVector right = CrossProduct(forward, up);
		CVector2D gunshellDir(right.x, right.y);
		gunshellDir.Normalise();
		CWeapon::AddGunshell(shooter, gunshellPos, gunshellDir, 0.02f);
		break;
	}
	case WEAPONTYPE_TEC9:
	case WEAPONTYPE_UZI:
	case WEAPONTYPE_SILENCED_INGRAM:
	case WEAPONTYPE_MP5: {
		CPointLights::AddLight(CPointLights::LIGHT_POINT, source, CVector(0.0f, 0.0f, 0.0f), 5.0f, 1.0f, 0.8f, 0.0f,
			CPointLights::FOG_NONE, false);

		CVector gunflashPos = source;
		tParticleType flashType;
		if (isRotating)
			flashType = PARTICLE_GUNFLASH_NOANIM;
		else
			flashType = PARTICLE_GUNFLASH_NOANIM;
		if (isMoving) {
			gunflashPos.x += moveSpeed.x * 3.0f;
			gunflashPos.y += moveSpeed.y * 3.0f;
		}

		CParticle::AddParticle(flashType, gunflashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.01f);
		gunflashPos.x += dir.x * 0.06f;
		gunflashPos.y += dir.y * 0.06f;
		CParticle::AddParticle(flashType, gunflashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.02f);
		gunflashPos.x += dir.x * 0.04f;
		gunflashPos.y += dir.y * 0.04f;
		CParticle::AddParticle(flashType, gunflashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.03f);
		gunflashPos.x += dir.x * 0.04f;
		gunflashPos.y += dir.y * 0.04f;
		CParticle::AddParticle(flashType, gunflashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.03f);
		gunflashPos.x += dir.x * 0.03f;
		gunflashPos.y += dir.y * 0.03f;
		CParticle::AddParticle(flashType, gunflashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.04f);
		gunflashPos.x += dir.x * 0.03f;
		gunflashPos.y += dir.y * 0.03f;
		CParticle::AddParticle(flashType, gunflashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.05f);
		gunflashPos.x += dir.x * 0.02f;
		gunflashPos.y += dir.y * 0.02f;
		CParticle::AddParticle(flashType, gunflashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.07f);

		CVector gunsmokePos = source;
		float rnd = CGeneral::GetRandomNumberInRange(0.05f, 0.15f);
		CVector gunsmokeDir = dir;
		gunsmokeDir.Normalise();
		gunsmokeDir = CVector(-(rnd * gunsmokeDir.x), -(rnd * gunsmokeDir.y), -(rnd * gunsmokeDir.z));
		CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, gunsmokeDir, NULL, 0.0f);

		CVector gunshellPos = source;
		gunshellPos.x -= ahead.x * 0.2f;
		gunshellPos.y -= ahead.y * 0.2f;
		CVector forward(ahead.x, ahead.y, 0.0f);
		CVector up(0.0f, 0.0f, 5.0f);
		CVector right = CrossProduct(forward, up);
		CVector2D gunshellDir(right.x, right.y);
		gunshellDir.Normalise();
		CWeapon::AddGunshell(shooter, gunshellPos, gunshellDir, 0.015f);
		break;
	}
	case WEAPONTYPE_COLT45:
	case WEAPONTYPE_PYTHON:
	case WEAPONTYPE_SNIPERRIFLE:
	case WEAPONTYPE_LASERSCOPE: {
		CPointLights::AddLight(CPointLights::LIGHT_POINT, source, CVector(0.0f, 0.0f, 0.0f), 5.0f, 1.0f, 0.8f, 0.0f,
			CPointLights::FOG_NONE, false);

		CVector gunflashPos = source;
		tParticleType flashType;
		if (isRotating)
			flashType = PARTICLE_GUNFLASH_NOANIM;
		else
			flashType = PARTICLE_GUNFLASH_NOANIM;
		if (isMoving) {
			gunflashPos.x += moveSpeed.x * 3.0f;
			gunflashPos.y += moveSpeed.y * 3.0f;
		}

		CParticle::AddParticle(flashType, gunflashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.02f);
		gunflashPos.x += dir.x * 0.06f;
		gunflashPos.y += dir.y * 0.06f;
		CParticle::AddParticle(flashType, gunflashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.04f);
		gunflashPos.x += dir.x * 0.04f;
		gunflashPos.y += dir.y * 0.04f;
		CParticle::AddParticle(flashType, gunflashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.06f);

		CVector gunsmokePos = source;
		float rnd = 0.05f;
		CVector gunsmokeDir = dir;
		gunsmokeDir.Normalise();
		gunsmokeDir = CVector(-(rnd * gunsmokeDir.x), -(rnd * gunsmokeDir.y), -(rnd * gunsmokeDir.z));
		CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, gunsmokeDir, NULL, 0.005f);
		gunsmokeDir *= 1.1f;
		CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, gunsmokeDir, NULL, 0.015f);
		gunsmokeDir *= 1.15f;
		CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, gunsmokeDir, NULL, 0.025f);

		CVector gunshellPos = source;
		gunshellPos.x -= ahead.x * 0.2f;
		gunshellPos.y -= ahead.y * 0.2f;
		CVector forward(ahead.x, ahead.y, 0.0f);
		CVector up(0.0f, 0.0f, 5.0f);
		CVector right = CrossProduct(forward, up);
		CVector2D gunshellDir(right.x, right.y);
		gunshellDir.Normalise();
		CWeapon::AddGunshell(shooter, gunshellPos, gunshellDir, 0.015f);
		break;
	}
	default: break;
	}
}

void
CWeapon::AddGunFlashBigGuns(CVector start, CVector end)
{
	CPointLights::AddLight(CPointLights::LIGHT_POINT, start, CVector(0.0f, 0.0f, 0.0f), 5.0f, 1.0f, 0.8f, 0.0f,
		CPointLights::FOG_NONE, false);

	CVector gunflashPos = start;
	CVector shootVec = end - start;
	shootVec.Normalise();
	CVector2D ahead(shootVec.x, shootVec.y);
	ahead.Normalise();

	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.08f);
	gunflashPos.x += ahead.x * 0.06f;
	gunflashPos.y += ahead.y * 0.06f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.06f);
	gunflashPos.x += ahead.x * 0.06f;
	gunflashPos.y += ahead.y * 0.06f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.06f);
	gunflashPos.x += ahead.x * 0.06f;
	gunflashPos.y += ahead.y * 0.06f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.06f);

	CVector behind(ahead.x * -0.1f, ahead.y * -0.1f, 0.0f);

	gunflashPos = start;
	gunflashPos += behind;
	gunflashPos.z += 0.04f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.04f);
	gunflashPos.z += 0.04f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.02f);
	gunflashPos.z += 0.03f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.02f);

	gunflashPos = start;
	gunflashPos += behind;
	gunflashPos.z -= 0.04f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.04f);
	gunflashPos.z -= 0.04f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.02f);
	gunflashPos.z -= 0.03f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.02f);

	CVector ahead3D(ahead.x, ahead.y, 0.0f);
	CVector up(0.0f, 0.0f, 5.0f);
	CVector side = CrossProduct(ahead3D, up);
	CVector2D offset(side.x, side.y);
	offset.Normalise();

	gunflashPos = start;
	gunflashPos += behind;
	gunflashPos.x += offset.x * 0.06f;
	gunflashPos.y += offset.y * 0.06f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.04f);
	gunflashPos.x += offset.x * 0.04f;
	gunflashPos.y += offset.y * 0.04f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.03f);
	gunflashPos.x += offset.x * 0.03f;
	gunflashPos.y += offset.y * 0.03f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.02f);

	gunflashPos = start;
	gunflashPos += behind;
	gunflashPos.x -= offset.x * 0.06f;
	gunflashPos.y -= offset.y * 0.06f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.04f);
	gunflashPos.x -= offset.x * 0.04f;
	gunflashPos.y -= offset.y * 0.04f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.03f);
	gunflashPos.x -= offset.x * 0.03f;
	gunflashPos.y -= offset.y * 0.03f;
	CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, CVector(0.0f, 0.0f, 0.0f), nil, 0.02f);

	CVector gunsmokePos = start;
	float rnd = CGeneral::GetRandomNumberInRange(0.05f, 0.25f);
	CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, CVector(ahead.x * rnd, ahead.y * rnd, 0.0f));
}

void
CWeapon::AddGunshell(CEntity *shooter, CVector const &source, const CVector2D &direction, float size)
{
	if (shooter == nil)
		return;

	CVector dir;
	dir.x = direction.x * 0.05f;
	dir.y = direction.y * 0.05f;
	dir.z = CGeneral::GetRandomNumberInRange(0.02f, 0.08f);
	int32 rotation = CGeneral::GetRandomNumberInRange(-20, 20);
	RslRGBA colour = { 0, 0, 0, 0 };

	static CVector prevEntityPosition(0.0f, 0.0f, 0.0f);
	CVector entityPosition = shooter->GetPosition();
	CVector diff = entityPosition - prevEntityPosition;

	if (Abs(diff.x) + Abs(diff.y) + Abs(diff.z) > 1.5f) {
		prevEntityPosition = entityPosition;
		CParticle::AddParticle(PARTICLE_GUNSHELL_FIRST, source, dir, nil, size, colour, rotation);
	} else
		CParticle::AddParticle(PARTICLE_GUNSHELL, source, dir, nil, size, colour, rotation);
}

void
CParticle::HandleShootableBirdsStuff(CEntity *entity, CVector const &camPos)
{
	float heading = RADTODEG(entity->GetForward().Heading());
	float birdAngle = ::Cos(DEGTORAD(1.5f));

	tParticleSystemData *psystem = &mod_ParticleSystemManager.m_aParticles[PARTICLE_BIRD_FRONT];
	CParticle *particle = psystem->m_pParticles;
	CParticle *prevParticle = nil;

	while (particle) {
		bool removeParticle = false;

		CVector2D dist = particle->m_vecPosition - camPos;
		dist.Normalise();

		CVector2D dir(-::Sin(heading * 0.017453216f), ::Cos(heading * 0.017453216f));
		dir.Normalise();

		float dot = DotProduct2D(dir, dist);
		if (dot > 0.0f && dot > birdAngle) {
			CVector toCam = camPos - particle->m_vecPosition;
			if (toCam.MagnitudeSqr() < 40000.0f) {
				removeParticle = true;
				CStats::SeagullsKilled++;
				RslRGBA colour = particle->m_Color;
				uint8 intensity = particle->m_nAlpha;

				for (int32 i = 0; i < 8; i++) {
					int32 frame = CGeneral::GetRandomNumber() & 3;
					int32 rotation = CGeneral::GetRandomNumberInRange(20, 40);
					CVector debrisDir;
					debrisDir.x = CGeneral::GetRandomNumberInRange(-3.0f, 3.0f);
					debrisDir.y = CGeneral::GetRandomNumberInRange(-3.0f, 3.0f);
					debrisDir.z = CGeneral::GetRandomNumberInRange(-3.0f, 3.0f);
					CParticle *debris = AddParticle(PARTICLE_BIRD_DEBRIS, particle->m_vecPosition, debrisDir, nil, 0.3f,
						colour, rotation, 0, frame, 200);
					if (debris)
						debris->m_nAlpha = intensity;
				}
			}
		}

		if (removeParticle) {
			RemoveParticle(particle, prevParticle, psystem);
			if (prevParticle)
				particle = prevParticle->m_pNext;
			else
				particle = psystem->m_pParticles;
		} else {
			prevParticle = particle;
			particle = particle->m_pNext;
		}
	}
}

void
CWeapon::DoBulletImpact(
	CEntity *shooter, CEntity *victim, CVector *source, CVector *target, CColPoint *point, CVector2D ahead)
{
	CWeaponInfo *info = GetInfo();
	CVector traceTarget;

	if (victim) {
		if (shooter && shooter->IsPed() && ((CPed *)shooter)->m_attachedTo == victim)
			return;

		bool quadDamage = false;
		if (shooter == FindPlayerPed())
			quadDamage = FindPlayerPed()->HasQuadDamage() != 0;

		if (shooter && shooter->IsPed() && !((CPed *)shooter)->IsPlayer()) {
			CPed *shooterPed = (CPed *)shooter;
			CEntity *guyWePointGun = shooterPed->m_pPointGunAt;
			if (guyWePointGun && victim != guyWePointGun) {
				CVector aimDir = guyWePointGun->GetPosition() - shooter->GetPosition();
				CVector bulletDir = point->point - shooter->GetPosition();
				float distWithAim = aimDir.Magnitude();
				float distWithBullet = bulletDir.Magnitude();
				if (distWithAim > 0.1f && distWithBullet > 0.1f) {
					aimDir /= distWithAim;
					bulletDir /= distWithBullet;
					float aimAndBulletAngle = DotProduct(aimDir, bulletDir);
					if (aimAndBulletAngle > 0.35f)
						aimAndBulletAngle = Acos(aimAndBulletAngle);
					else
						aimAndBulletAngle = PI;
					if (aimAndBulletAngle > DEGTORAD(45.0f) ||
						(aimAndBulletAngle > DEGTORAD(15.0f) && distWithBullet / distWithAim < 0.75f) ||
						distWithBullet / distWithAim < 0.99f) {
						shooterPed->bObstacleShowedUpDuringKillObjective = true;
						shooterPed->m_shootTimer = 0;
						shooterPed->m_shotTime = CTimer::GetTimeInMilliseconds();
						if (distWithAim < 10.0f)
							shooterPed->SetAttackTimer(CPed::nCloseBlockedLosWaitTime);
						else
							shooterPed->SetAttackTimer(CPed::nFarBlockedLosWaitTime);
					} else {
						shooterPed->bObstacleShowedUpDuringKillObjective = false;
						shooterPed->m_shotTime = 0;
					}
				}
			}
		}

		CGlass::WasGlassHitByBullet(victim, point->point);

		traceTarget = point->point;
		CBulletTraces::AddTrace(source, &traceTarget, m_eWeaponType, shooter);

		if (victim->IsPed() && shooter->IsVehicle() && ((CVehicle *)shooter)->pDriver)
			shooter = ((CVehicle *)shooter)->pDriver;

		bool isPed = victim->IsPed();
		uint32 victimType;
		if (victim->IsPed())
			victimType = ((CPed *)victim)->m_nPedType;

		if (isPed && shooter->IsPed() && victimType != ((CPed *)shooter)->m_nPedType) {
			CPed *victimPed = (CPed *)victim;
			uint32 pedState = victimPed->m_nPedState;
			if (!(pedState == PED_DIE || pedState == PED_DEAD) && victim != shooter) {
				CVector pos = victim->GetPosition();
				CVector2D posOffset(source->x - pos.x, source->y - pos.y);
				int32 localDir;
				if (victimPed)
					localDir = victimPed->GetLocalDirection(posOffset);

				if (victimPed) {
					victimPed->ReactToAttack(shooter);

					if (!victimPed->IsPedInControl() || victimPed->bIsDucking) {
						victimPed->InflictDamage(shooter, m_eWeaponType, GetBulletDamage(info, quadDamage),
							(ePedPieceTypes)point->GetPieceB(), localDir);
					} else if (victimPed->bCanBeShotInVehicle &&
						(IsShotgun(m_eWeaponType) ||
							((m_eWeaponType == WEAPONTYPE_HELICANNON || m_eWeaponType == WEAPONTYPE_M60 ||
								 m_eWeaponType == WEAPONTYPE_PYTHON) &&
								!victimPed->IsPlayer()))) {
						posOffset.Normalise();
						CVector moveForce(posOffset.x * -5.0f, posOffset.y * -5.0f, 5.0f);
						victimPed->bIsStanding = false;
						victimPed->ApplyMoveForce(moveForce);
						victimPed->SetFall(1500, AnimationId(ANIM_STD_HIGHIMPACT_FRONT + localDir), false);

						victimPed->InflictDamage(shooter, m_eWeaponType, GetBulletDamage(info, quadDamage),
							(ePedPieceTypes)point->GetPieceB(), localDir);
					} else {
						if (victimPed->IsPlayer()) {
							CPlayerPed *victimPlayer = (CPlayerPed *)victimPed;
							if (victimPlayer->m_nHitAnimDelayTimer < CTimer::GetTimeInMilliseconds()) {
								victimPed->ClearAttackByRemovingAnim();

								if (!CAnimManager::IsAnimPlaying((RslElementGroup *)victimPed->m_rslObject,
										AnimationId(ANIM_STD_HITBYGUN_FRONT + localDir))) {
									CAnimBlendAssociation *asoc =
										CAnimManager::AddAnimation((RslElementGroup *)victimPed->m_rslObject,
											ASSOCGRP_STD, AnimationId(ANIM_STD_HITBYGUN_FRONT + localDir));
									asoc->blendAmount = 0.0f;
									asoc->blendDelta = 8.0f;
								}

								if (m_eWeaponType == WEAPONTYPE_M4)
									victimPlayer->m_nHitAnimDelayTimer = CTimer::GetTimeInMilliseconds() + 2500;
								else
									victimPlayer->m_nHitAnimDelayTimer = CTimer::GetTimeInMilliseconds() + 1000;
							}
						} else {
							victimPed->ClearAttackByRemovingAnim();

							if (!CAnimManager::IsAnimPlaying((RslElementGroup *)victimPed->m_rslObject,
									AnimationId(ANIM_STD_HITBYGUN_FRONT + localDir))) {
								CAnimBlendAssociation *asoc =
									CAnimManager::AddAnimation((RslElementGroup *)victimPed->m_rslObject, ASSOCGRP_STD,
										AnimationId(ANIM_STD_HITBYGUN_FRONT + localDir));
								asoc->blendAmount = 0.0f;
								asoc->blendDelta = 8.0f;
							}
						}

						victimPed->InflictDamage(shooter, m_eWeaponType, GetBulletDamage(info, quadDamage),
							(ePedPieceTypes)point->GetPieceB(), localDir);
					}

					if (victimPed->m_nPedType == PEDTYPE_COP)
						CEventList::RegisterEvent(EVENT_SHOOT_COP, EVENT_ENTITY_PED, victim, (CPed *)shooter, 10000);
					else
						CEventList::RegisterEvent(EVENT_SHOOT_PED, EVENT_ENTITY_PED, victim, (CPed *)shooter, 10000);
				}

				uint8 bloodAmount = 8;
				if (IsShotgun(m_eWeaponType) || m_eWeaponType == WEAPONTYPE_HELICANNON)
					bloodAmount = 32;

				CVector dir = (point->point - victim->GetPosition()) * 0.01f;
				dir.z = 0.01f;

				if (victim->GetIsOnScreen()) {
					for (uint8 i = 0; i < bloodAmount; i++)
						CParticle::AddParticle(PARTICLE_BLOOD_SMALL, point->point, dir);
				}

				if (m_eWeaponType == WEAPONTYPE_MINIGUN) {
					CParticle::AddParticle(
						PARTICLE_TEST, point->point, CVector(0.0f, 0.0f, 0.0f), NULL, 0.0f, 0, 0, 0, 0);
					CParticle::AddParticle(PARTICLE_TEST, point->point + CVector(0.2f, -0.2f, 0.0f),
						CVector(0.0f, 0.0f, 0.0f), NULL, 0.0f, 0, 0, 0, 0);
					CParticle::AddParticle(PARTICLE_TEST, point->point + CVector(-0.2f, 0.2f, 0.0f),
						CVector(0.0f, 0.0f, 0.0f), NULL, 0.0f, 0, 0, 0, 0);
				}
			} else if (CGame::nastyGame || !(victimPed && pedState == PED_DEAD)) {
				CVector dir = (point->point - victim->GetPosition()) * 0.01f;
				dir.z = 0.01f;

				if (victim->GetIsOnScreen()) {
					for (uint8 i = 0; i < 8; i++)
						CParticle::AddParticle(PARTICLE_BLOOD_SMALL, point->point + CVector(0.0f, 0.0f, 0.15f), dir);
				}

				if (victimPed && pedState == PED_DEAD) {
					CAnimBlendAssociation *asoc;
					if (RslAnimBlendElementGroupGetFirstAssociation(
							(RslElementGroup *)victimPed->m_rslObject, ASSOC_FRONTAL))
						asoc = CAnimManager::BlendAnimation(
							(RslElementGroup *)victimPed->m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_FLOOR_FRONT, 8.0f);
					else
						asoc = CAnimManager::BlendAnimation(
							(RslElementGroup *)victimPed->m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_FLOOR, 8.0f);
					if (asoc) {
						asoc->SetCurrentTime(0.0f);
						asoc->flags |= ASSOC_RUNNING;
						asoc->flags &= ~ASSOC_FADEOUTWHENDONE;
					}
				}
			}
		} else {
			switch ((int32)victim->GetType()) {
			case ENTITY_TYPE_VEHICLE: {
				if (point->GetPieceB() >= CAR_PIECE_WHEEL_LF && point->GetPieceB() <= CAR_PIECE_WHEEL_RR) {
					((CVehicle *)victim)->BurstTyre(point->GetPieceB(), true);
					for (uint8 i = 0; i < 4; i++)
						CParticle::AddParticle(PARTICLE_BULLETHIT_SMOKE, point->point, point->GetNormal() * 0.05f);
				} else {
					((CVehicle *)victim)
						->InflictDamage(shooter, m_eWeaponType, GetBulletDamage(info, quadDamage), point->point);

					for (uint32 i = 0; i < 16; i++)
						CParticle::AddParticle(PARTICLE_SPARK, point->point, point->GetNormal() * 0.05f);

					CVector dist = point->point - *source;
					CVector front(ahead.x, ahead.y, 0.0f);
					float back = 0.2f * dist.Magnitude();
					if (back < 0.5f)
						back = 0.5f;
					dist.x -= back * front.x;
					dist.y -= back * front.y;
					dist.z -= back * front.z;
					CVector smokePos = *source + dist;

					CParticle::AddParticle(PARTICLE_BULLETHIT_SMOKE, smokePos, CVector(0.0f, 0.0f, 0.0f));
				}

				if (shooter->GetType() == ENTITY_TYPE_PED) {
					CPed *shooterPed = (CPed *)shooter;
					if (shooterPed->bNotAllowedToDuck && shooterPed->bKindaStayInSamePlace &&
						victim != shooterPed->m_pPointGunAt) {
						shooterPed->bKindaStayInSamePlace = false;
						shooterPed->m_duckAndCoverTimer = CTimer::GetTimeInMilliseconds() + 15000;
					}
				}
				break;
			}
			case ENTITY_TYPE_BUILDING: {
				for (uint32 i = 0; i < 16; i++)
					CParticle::AddParticle(PARTICLE_SPARK, point->point, point->GetNormal() * 0.05f);

				CVector dist = point->point - *source;
				float distMagnitude = dist.Magnitude();
				CVector smokePos = point->point - Max(0.2f, distMagnitude * 0.1f) * dist / distMagnitude;

				smokePos.x += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
				smokePos.y += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
				smokePos.z += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);

				CParticle::AddParticle(PARTICLE_BULLETHIT_SMOKE, smokePos, CVector(0.0f, 0.0f, 0.0f));
				break;
			}
			case ENTITY_TYPE_OBJECT: {
				for (uint32 i = 0; i < 8; i++)
					CParticle::AddParticle(PARTICLE_SPARK, point->point, point->GetNormal() * 0.05f);

				CObject *victimObject = (CObject *)victim;
				if (!victimObject->bInfiniteMass && victimObject->m_fCollisionDamageMultiplier < 99.9f) {
					if (victimObject->GetIsStatic() && victimObject->m_fUprootLimit <= 0.0f) {
						victimObject->SetIsStatic(false);
						victimObject->AddToMovingList();
					}

					if (!victimObject->GetIsStatic()) {
						CVector moveForce = point->GetNormal() * -4.0f;
						victimObject->ApplyMoveForce(moveForce);
					}
				} else if (victimObject->m_nCollisionDamageEffect >= 20) {
					victimObject->ObjectDamage(50.0f, NULL);
					victimObject->m_nLastWeaponToDamage = m_eWeaponType;
				}
				break;
			}
			default: break;
			}
		}

		switch (victim->GetType()) {
		case ENTITY_TYPE_BUILDING: PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_1, point->point); break;
		case ENTITY_TYPE_VEHICLE:
			if (shooter == FindPlayerPed())
				CStats::BulletsThatHit++;
			DMAudio.PlayOneShot(((CPhysical *)victim)->m_audioEntityId, SOUND_WEAPON_HIT_VEHICLE, 1.0f);
			break;
		case ENTITY_TYPE_PED:
			if (shooter == FindPlayerPed())
				CStats::BulletsThatHit++;
			DMAudio.PlayOneShot(((CPhysical *)victim)->m_audioEntityId, SOUND_WEAPON_HIT_PED, 1.0f);
			((CPed *)victim)->Say(SOUND_PED_BULLET_HIT);
			break;
		case ENTITY_TYPE_OBJECT:
			if (shooter == FindPlayerPed())
				CStats::BulletsThatHit++;
			PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_2, point->point);
			break;
		case ENTITY_TYPE_DUMMY: PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_3, point->point); break;
		default: break;
		}
	} else {
		// computed, but not used
		//! GUESS: unused, inferred from the size of the frame
		CVector end;
		end = *source + (*target - *source) * (Min(30.0f, info->m_fRange) / info->m_fRange);
		CBulletTraces::AddTrace(source, target, m_eWeaponType, shooter);
	}

	if (shooter == FindPlayerPed())
		CPad::GetPad(0)->StartShake_Distance(240, 128, FindPlayerPed()->GetPosition().x,
			FindPlayerPed()->GetPosition().y, FindPlayerPed()->GetPosition().z);

	BlowUpExplosiveThings(victim);
}

void
CWeapon::DoShotgunFire(eWeaponType weaponType, float shooterAngle, CEntity *shooter, CVector &fireSource,
	bool quadDamage, CVector *unusedTarget)
{
	CEntity *victim = NULL;
	CColPoint point;
	CVector hitPoint;
	CVector2D posOffset;
	CVector target, pos, source;
	CPed *victimPed;
	float angleRange;
	int32 shootsAtOnce;
	int32 checkObstacleOnShootNo;
	CWeaponInfo *info = CWeaponInfo::GetWeaponInfo(weaponType);

	switch (weaponType) {
	case WEAPONTYPE_SHOTGUN:
		shootsAtOnce = 3;
		checkObstacleOnShootNo = 1;
		angleRange = DEGTORAD(9.0f);
		break;
	case WEAPONTYPE_STUBBY_SHOTGUN:
		shootsAtOnce = 5;
		checkObstacleOnShootNo = 2;
		angleRange = DEGTORAD(18.0f);
		break;
	case WEAPONTYPE_SPAS12_SHOTGUN:
		shootsAtOnce = 3;
		checkObstacleOnShootNo = 1;
		angleRange = DEGTORAD(6.0f);
		break;
	default: break;
	}

	bool statUpdated = false;
	float halfAngleRange = angleRange / 2.0f;
	float angleBetweenTwoShot = angleRange / (shootsAtOnce - 1);

	for (uint16 i = 0; i < shootsAtOnce; i++) {
		float shootAngle = (shooterAngle + RADTODEG(halfAngleRange - i * angleBetweenTwoShot)) * 0.017453216f;
		CVector2D shootRot;
		shootRot.x = -Sin(shootAngle);
		shootRot.y = Cos(shootAngle);
		shootRot.Normalise();

		if (shooter == FindPlayerPed() && TheCamera.Cams[0].Using3rdPersonMouseCam()) {
			TheCamera.Find3rdPersonCamTargetVector(1.0f, fireSource, source, target);
			float f = (i - (int16)(shootsAtOnce / 2)) * angleBetweenTwoShot;
			target = (target - source) +
				f * CrossProduct(TheCamera.Cams[TheCamera.ActiveCam].Front, TheCamera.Cams[TheCamera.ActiveCam].Up);
			target *= info->m_fRange;
			target += source;

			CWorld::bIncludeDeadPeds = true;
			CWorld::bIncludeBikers = true;
			ProcessLineOfSight(
				source, target, point, victim, weaponType, shooter, true, true, true, true, true, false, false, true);
			CWorld::bIncludeDeadPeds = false;
			CWorld::bIncludeBikers = false;
		} else {
			CVector2D hitPos = shootRot;
			CVector aimPos; // also the hit of the helicopter, not used
			hitPos *= info->m_fRange;
			hitPos.x += fireSource.x;
			hitPos.y += fireSource.y;
			target.x = hitPos.x;
			target.y = hitPos.y;
			target.z = fireSource.z;

			if (shooter->GetType() == ENTITY_TYPE_PED) {
				CPed *shooterPed = (CPed *)shooter;
				if (shooterPed->m_pPointGunAt == NULL) {
					DoDoomAiming(shooter, &fireSource, &target);
				} else {
					aimPos.x = 0.0f;
					aimPos.y = 0.0f;
					aimPos.z = 0.0f;
					if (shooterPed->m_pPointGunAt->IsPed())
						((CPed *)shooterPed->m_pPointGunAt)->m_pedIK.GetComponentPosition(aimPos, PED_MID);
					else
						aimPos = shooterPed->m_pPointGunAt->GetPosition();

					float distToTarget = Sqrt(SQR(aimPos.x - fireSource.x) + SQR(aimPos.y - fireSource.y));
					target.z += (aimPos.z - target.z) * (info->m_fRange / distToTarget);
				}
			}

			if (shooter == FindPlayerPed())
				CWorld::bIncludeDeadPeds = true;
			CWorld::bIncludeBikers = true;

			CVector heliSource = fireSource;
			CVector heliTarget = (target - fireSource) * 4.0f + fireSource;
			CHeli::TestBulletCollision(&heliSource, &heliTarget, &aimPos, info->m_nDamage / 8, 1);

			ProcessLineOfSight(fireSource, target, point, victim, weaponType, shooter, true, true, true, true, true,
				false, false, true);
			CWorld::bIncludeDeadPeds = false;
			CWorld::bIncludeBikers = false;
		}

		if (victim) {
			CGlass::WasGlassHitByBullet(victim, point.GetPoint());
			BlowUpExplosiveThings(victim);

			if (i == checkObstacleOnShootNo && shooter && shooter->IsPed() && !((CPed *)shooter)->IsPlayer()) {
				CPed *shooterPed = (CPed *)shooter;
				CEntity *guyWePointGun = shooterPed->m_pPointGunAt;
				if (guyWePointGun && victim != guyWePointGun) {
					CVector aimDir = guyWePointGun->GetPosition() - shooter->GetPosition();
					CVector bulletDir = point.GetPoint() - shooter->GetPosition();
					float distWithAim = aimDir.Magnitude();
					float distWithBullet = bulletDir.Magnitude();
					if (distWithAim > 0.1f && distWithBullet > 0.1f) {
						aimDir /= distWithAim;
						bulletDir /= distWithBullet;
						float aimAndBulletAngle = DotProduct(aimDir, bulletDir);
						if (aimAndBulletAngle > 0.35f)
							aimAndBulletAngle = Acos(aimAndBulletAngle);
						else
							aimAndBulletAngle = PI;
						if (aimAndBulletAngle > DEGTORAD(45.0f) ||
							(aimAndBulletAngle > DEGTORAD(15.0f) && distWithBullet / distWithAim < 0.75f) ||
							distWithBullet / distWithAim < 0.99f) {
							shooterPed->bObstacleShowedUpDuringKillObjective = true;
							shooterPed->m_shootTimer = 0;
							shooterPed->m_shotTime = CTimer::GetTimeInMilliseconds();
							if (distWithAim < 10.0f)
								shooterPed->SetAttackTimer(CPed::nCloseBlockedLosWaitTime);
							else
								shooterPed->SetAttackTimer(CPed::nFarBlockedLosWaitTime);
						} else {
							shooterPed->bObstacleShowedUpDuringKillObjective = false;
							shooterPed->m_shotTime = 0;
						}
					}
				}
			}

			hitPoint = point.GetPoint();
			CBulletTraces::AddTrace(&fireSource, &hitPoint, weaponType, shooter);

			if (victim->IsPed()) {
				victimPed = (CPed *)victim;
				uint32 pedState = victimPed->m_nPedState;
				if (!(pedState == PED_DIE || pedState == PED_DEAD) && victim != shooter) {
					pos = victimPed->GetPosition();
					posOffset = CVector2D(fireSource.x - pos.x, fireSource.y - pos.y);
					int32 localDir = victimPed->GetLocalDirection(posOffset);

					victimPed->ReactToAttack(shooter);

					bool cantStandup = true;
					posOffset.Normalise();
					if (victimPed->m_getUpTimer > CTimer::GetTimeInMilliseconds() - 3000 ||
						!victimPed->bCanBeShotInVehicle)
						cantStandup = false;

					if (victimPed->bIsStanding && cantStandup) {
						victimPed->bIsStanding = false;
						victimPed->ApplyMoveForce(CVector(posOffset.x * -6.0f, posOffset.y * -6.0f, 5.0f));
					} else
						victimPed->ApplyMoveForce(CVector(posOffset.x * -2.0f, posOffset.y * -2.0f, 0.0f));

					if (cantStandup)
						victimPed->SetFall(1500, AnimationId(ANIM_STD_HIGHIMPACT_FRONT + localDir), false);

					victimPed->InflictDamage(shooter, weaponType, GetBulletDamage(info, quadDamage),
						(ePedPieceTypes)point.GetPieceB(), localDir);

					if (victimPed->m_nPedType == PEDTYPE_COP)
						CEventList::RegisterEvent(EVENT_SHOOT_COP, EVENT_ENTITY_PED, victimPed, (CPed *)shooter, 10000);
					else
						CEventList::RegisterEvent(EVENT_SHOOT_PED, EVENT_ENTITY_PED, victimPed, (CPed *)shooter, 10000);

					int32 bloodAmount = 8;
					if (!(weaponType != WEAPONTYPE_SHOTGUN && weaponType != WEAPONTYPE_SPAS12_SHOTGUN &&
							weaponType != WEAPONTYPE_STUBBY_SHOTGUN))
						bloodAmount = 32;
					CVector dir = (point.GetPoint() - victim->GetPosition()) * 0.01f;
					dir.z = 0.01f;

					if (victim->GetIsOnScreen()) {
						for (uint8 j = 0; j < bloodAmount; j++)
							CParticle::AddParticle(PARTICLE_BLOOD_SMALL, point.GetPoint(), dir);
					}
				} else if (CGame::nastyGame || pedState != PED_DEAD) {
					CVector dir = (point.GetPoint() - victimPed->GetPosition()) * 0.01f;
					dir.z = 0.01f;

					if (victimPed->GetIsOnScreen()) {
						for (uint8 j = 0; j < 8; j++)
							CParticle::AddParticle(
								PARTICLE_BLOOD_SMALL, point.GetPoint() + CVector(0.0f, 0.0f, 0.15f), dir);
					}

					if (pedState == PED_DEAD) {
						CAnimBlendAssociation *hitAssoc;
						if (RslAnimBlendElementGroupGetFirstAssociation(
								(RslElementGroup *)victimPed->m_rslObject, ASSOC_FRONTAL))
							hitAssoc = CAnimManager::BlendAnimation((RslElementGroup *)victimPed->m_rslObject,
								ASSOCGRP_STD, ANIM_STD_HIT_FLOOR_FRONT, 8.0f);
						else
							hitAssoc = CAnimManager::BlendAnimation(
								(RslElementGroup *)victimPed->m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_FLOOR, 8.0f);
						if (hitAssoc) {
							hitAssoc->SetCurrentTime(0.0f);
							hitAssoc->flags |= ASSOC_RUNNING;
							hitAssoc->flags &= ~ASSOC_FADEOUTWHENDONE;
						}
					}
				}
			} else {
				switch ((int32)victim->GetType()) {
				case ENTITY_TYPE_VEHICLE: {
					((CVehicle *)victim)
						->InflictDamage(
							shooter, weaponType, GetBulletDamage(info, quadDamage), CVector(0.0f, 0.0f, 0.0f));

					for (uint16 j = 0; j < 16; j++)
						CParticle::AddParticle(PARTICLE_SPARK, point.GetPoint(), point.GetNormal() * 0.05f);

					CVector dist = point.GetPoint() - fireSource;
					CVector dir(shootRot.x, shootRot.y, 0.0f);
					float back = 0.2f * dist.Magnitude();
					if (back < 2.0f)
						back = 2.0f;
					dist.x -= back * dir.x;
					dist.y -= back * dir.y;
					dist.z -= back * dir.z;
					CVector smokePos = fireSource + dist;
					CParticle::AddParticle(PARTICLE_BULLETHIT_SMOKE, smokePos, CVector(0.0f, 0.0f, 0.0f));

					CVehicle *victimVeh = (CVehicle *)victim;
					if (!victimVeh->bInfiniteMass) {
						if (victimVeh->GetIsStatic()) {
							victimVeh->SetIsStatic(false);
							victimVeh->AddToMovingList();
						}
						if (!victimVeh->GetIsStatic())
							victimVeh->ApplyMoveForce(point.GetNormal() * -12.5f);
					}
					break;
				}
				case ENTITY_TYPE_BUILDING:
				case ENTITY_TYPE_OBJECT: {
					for (uint16 j = 0; j < 16; j++)
						CParticle::AddParticle(PARTICLE_SPARK, point.GetPoint(), point.GetNormal() * 0.05f);

					CVector dist = point.GetPoint() - fireSource;
					CVector dir(shootRot.x, shootRot.y, 0.0f);
					float back = 0.2f * dist.Magnitude();
					if (back < 2.0f)
						back = 2.0f;
					dist.x -= back * dir.x;
					dist.y -= back * dir.y;
					dist.z -= back * dir.z;
					CVector smokePos = fireSource + dist;

					smokePos.x += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
					smokePos.y += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);
					smokePos.z += CGeneral::GetRandomNumberInRange(-0.2f, 0.2f);

					CParticle::AddParticle(PARTICLE_BULLETHIT_SMOKE, smokePos, CVector(0.0f, 0.0f, 0.0f));

					CObject *victimObject = (CObject *)victim;
					if (victimObject->IsObject() && !victimObject->bInfiniteMass) {
						if (victimObject->GetIsStatic() && victimObject->m_fUprootLimit <= 0.0f) {
							victimObject->SetIsStatic(false);
							victimObject->AddToMovingList();
						}
						if (!victimObject->GetIsStatic()) {
							CVector moveForce = point.GetNormal() * -5.0f;
							victimObject->ApplyMoveForce(moveForce);
						}
					}
					break;
				}
				default: break;
				}
			}

			switch (victim->GetType()) {
			case ENTITY_TYPE_BUILDING:
				PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_1, point.GetPoint());
				break;
			case ENTITY_TYPE_VEHICLE:
				if (!statUpdated) {
					if (shooter == FindPlayerPed())
						CStats::BulletsThatHit++;
					statUpdated = true;
				}
				DMAudio.PlayOneShot(((CPhysical *)victim)->m_audioEntityId, SOUND_WEAPON_HIT_VEHICLE, 1.0f);
				break;
			case ENTITY_TYPE_PED:
				if (!statUpdated) {
					if (shooter == FindPlayerPed())
						CStats::BulletsThatHit++;
					statUpdated = true;
				}
				DMAudio.PlayOneShot(victimPed->m_audioEntityId, SOUND_WEAPON_HIT_PED, 1.0f);
				((CPed *)victim)->Say(SOUND_PED_BULLET_HIT);
				break;
			case ENTITY_TYPE_OBJECT:
				if (!statUpdated) {
					if (shooter == FindPlayerPed())
						CStats::BulletsThatHit++;
					statUpdated = true;
				}
				PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_2, point.GetPoint());
				break;
			case ENTITY_TYPE_DUMMY: PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_3, point.GetPoint()); break;
			default: break;
			}
		} else {
			pos = fireSource + (target - fireSource) * (Min(30.0f, info->m_fRange) / info->m_fRange);
			CBulletTraces::AddTrace(&fireSource, &pos, weaponType, shooter);
		}
	}
}

bool
CWeapon::FireShotgun(CEntity *shooter, CVector *fireSource)
{
	CVector unused; //! GUESS: unused, inferred from the size of the frame
	CVector source;
	CVector unused2[4]; //! GUESS: unused, inferred from the size of the frame
	CWeaponInfo *info = GetInfo();
	source = *fireSource;

	{
		float heading = RADTODEG(shooter->GetHeading());
		float angle = heading * 0.017453216f;

		CVector2D rotOffset;
		rotOffset.x = -Sin(angle);
		rotOffset.y = Cos(angle);
		rotOffset.Normalise();

		CVector gunflashPos = source;
		gunflashPos.x += rotOffset.x * 0.1f;
		gunflashPos.y += rotOffset.y * 0.1f;
		CParticle::AddParticle(PARTICLE_GUNFLASH, gunflashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.0f);
		gunflashPos.x += rotOffset.x * 0.1f;
		gunflashPos.y += rotOffset.y * 0.1f;
		CParticle::AddParticle(PARTICLE_GUNFLASH, gunflashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.15f);
		gunflashPos.x += rotOffset.x * 0.1f;
		gunflashPos.y += rotOffset.y * 0.1f;
		CParticle::AddParticle(PARTICLE_GUNFLASH, gunflashPos, CVector(0.0f, 0.0f, 0.0f), NULL, 0.2f);
		CParticle::AddParticle(PARTICLE_GUNFLASH, source, CVector(0.0f, 0.0f, 0.0f), NULL, 0.0f);

		CVector gunsmokePos = source;
		CVector smokeDir1(rotOffset.x * 0.1f, rotOffset.y * 0.1f, 0.0f);
		CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, smokeDir1, NULL, 0.1f);
		CVector smokeDir2(rotOffset.x * 0.15f, rotOffset.y * 0.15f, 0.0f);
		CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, smokeDir2, NULL, 0.1f);
		CVector smokeDir3(rotOffset.x * 0.2f, rotOffset.y * 0.2f, 0.0f);
		CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, smokeDir3, NULL, 0.1f);
		CVector smokeDir4(rotOffset.x * 0.25f, rotOffset.y * 0.25f, 0.0f);
		CParticle::AddParticle(PARTICLE_GUNSMOKE2, gunsmokePos, smokeDir4, NULL, 0.1f);
	}

	CEventList::RegisterEvent(EVENT_GUNSHOT, EVENT_ENTITY_PED, shooter, (CPed *)shooter, 1000);

	CPointLights::AddLight(CPointLights::LIGHT_POINT, source, CVector(0.0f, 0.0f, 0.0f), 5.0f, 1.0f, 0.8f, 0.0f,
		CPointLights::FOG_NONE, false);

	float shooterAngle;
	CVector unused3, targetPos; //! GUESS: unused3: inferred from the size of the frame
	if (shooter->IsPed() && ((CPed *)shooter)->m_pPointGunAt != NULL) {
		CEntity *threatAttack = ((CPed *)shooter)->m_pPointGunAt;
		shooterAngle = CGeneral::GetAngleBetweenPoints(
			threatAttack->GetPosition().x, threatAttack->GetPosition().y, source.x, source.y);
		targetPos.x = ((CPed *)shooter)->m_pPointGunAt->GetPosition().x;
		targetPos.y = ((CPed *)shooter)->m_pPointGunAt->GetPosition().y;
		targetPos.z = ((CPed *)shooter)->m_pPointGunAt->GetPosition().z;

	} else {
		shooterAngle = RADTODEG(shooter->GetHeading());
		targetPos.x = targetPos.y = targetPos.z = 0.0f;
	}

	bool quadDamage = false;
	if (shooter == FindPlayerPed())
		quadDamage = FindPlayerPed()->HasQuadDamage() != 0;

	DoShotgunFire(m_eWeaponType, shooterAngle, shooter, source, quadDamage, NULL);

	if (shooter == FindPlayerPed())
		CPad::GetPad(0)->StartShake_Distance(240, 128, FindPlayerPed()->GetPosition().x,
			FindPlayerPed()->GetPosition().y, FindPlayerPed()->GetPosition().z);

	return true;
}

bool
CWeapon::FireProjectile(CEntity *shooter, CVector *fireSource, float power)
{
	CVector source, target;
	eWeaponType projectileType = m_eWeaponType;
	bool quadDamage = false;
	if (shooter == FindPlayerPed())
		quadDamage = FindPlayerPed()->HasQuadDamage() != 0;

	if (m_eWeaponType == WEAPONTYPE_DETONATOR_GRENADE && shooter->IsPed() && ((CPed *)shooter)->IsPlayer()) {
		if (FindPlayerPed()->m_weapons[FindPlayerPed()->GetWeaponSlot(WEAPONTYPE_DETONATOR)].m_eWeaponType !=
				WEAPONTYPE_DETONATOR ||
			FindPlayerPed()->m_weapons[FindPlayerPed()->GetWeaponSlot(WEAPONTYPE_DETONATOR)].m_nAmmoTotal == 0)
			FindPlayerPed()->GiveWeapon(WEAPONTYPE_DETONATOR, 1, true);
		FindPlayerPed()->m_weapons[FindPlayerPed()->GetWeaponSlot(WEAPONTYPE_DETONATOR)].m_eWeaponState =
			WEAPONSTATE_READY;
		FindPlayerPed()->SetCurrentWeapon(WEAPONTYPE_DETONATOR);
	}

	if (m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER) {
		source = *fireSource;
		projectileType = WEAPONTYPE_ROCKET;
		if (shooter->IsPed() && ((CPed *)shooter)->IsPlayer()) {
			int16 mode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
			if (!(mode == CCam::MODE_M16_1STPERSON || mode == CCam::MODE_SNIPER || mode == CCam::MODE_ROCKETLAUNCHER ||
					mode == CCam::MODE_M16_1STPERSON_RUNABOUT || mode == CCam::MODE_SNIPER_RUNABOUT ||
					mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT || mode == CCam::MODE_HELICANNON_1STPERSON))
				return false;
			*fireSource += TheCamera.Cams[TheCamera.ActiveCam].Front;
		} else
			*fireSource += shooter->GetForward();
		target = *fireSource;
	} else {
		float dot = DotProduct(*fireSource - shooter->GetPosition(), shooter->GetForward());
		if (dot < 0.3f)
			*fireSource += shooter->GetForward() * (0.3f - dot);
		target = *fireSource;
		if (target.z - shooter->GetPosition().z > 0.0f)
			target += shooter->GetForward() * 0.6f;
		source = *fireSource - shooter->GetPosition();
		source = *fireSource - shooter->GetForward() * DotProduct(source, shooter->GetForward());
	}

	CWorld::pIgnoreEntity = shooter;

	if (!CWorld::GetIsLineOfSightClear(source, target, true, true, false, true, false, false, false)) {
		if (projectileType != WEAPONTYPE_GRENADE)
			CProjectileInfo::RemoveNotAdd(shooter, projectileType, *fireSource);
		else {
			if (shooter->IsPed()) {
				source = shooter->GetPosition() - shooter->GetForward();
				source.z -= 0.4f;
				if (!CWorld::TestSphereAgainstWorld(source, 0.5f, NULL, false, false, true, false, false, false))
					CProjectileInfo::AddProjectile(shooter, WEAPONTYPE_GRENADE, source, 0.0f, quadDamage);
				else
					CProjectileInfo::RemoveNotAdd(shooter, WEAPONTYPE_GRENADE, *fireSource);
			}
		}
	} else
		CProjectileInfo::AddProjectile(shooter, projectileType, *fireSource, power, quadDamage);
	CWorld::pIgnoreEntity = NULL;
	if (shooter->IsPed())
		CEventList::RegisterEvent(EVENT_GUNSHOT, EVENT_ENTITY_PED, shooter, (CPed *)shooter, 1000);
	else if (shooter->IsVehicle() && ((CVehicle *)shooter)->pDriver)
		CEventList::RegisterEvent(EVENT_GUNSHOT, EVENT_ENTITY_VEHICLE, shooter, ((CVehicle *)shooter)->pDriver, 1000);
	return true;
}

void
CWeapon::GenerateFlameThrowerParticles(CVector pos, CVector dir)
{
	dir *= 0.7f;
	CParticle::AddParticle(PARTICLE_FIREBALL, pos, dir);
	dir *= 0.7f;
	CParticle::AddParticle(PARTICLE_FIREBALL, pos, dir);
	dir *= 0.7f;
	CParticle::AddParticle(PARTICLE_FIREBALL, pos, dir);
	dir *= 0.7f;
	CParticle::AddParticle(PARTICLE_FIREBALL, pos, dir);
	dir *= 0.7f;
	CParticle::AddParticle(PARTICLE_FIREBALL, pos, dir);
}

bool
CWeapon::FireAreaEffect(CEntity *shooter, CVector *fireSource)
{
	CWeaponInfo *info = GetInfo();
	CVector source = *fireSource;
	CVector dir, target;
	float heading = RADTODEG(shooter->GetForward().Heading());

	if (shooter == FindPlayerPed() && TheCamera.Cams[0].Using3rdPersonMouseCam()) {
		CVector camSource;
		TheCamera.Find3rdPersonCamTargetVector(info->m_fRange, source, camSource, target);
		dir = target - camSource;
		dir = dir / info->m_fRange;
	} else {
		float angle = heading * 0.017453216f;
		dir.x = -Sin(angle) * 0.5f;
		dir.y = Cos(angle) * 0.5f;
		dir.z = 0.0f;
		target = source + dir;
	}

	CShotInfo::AddShot(shooter, m_eWeaponType, source, target);
	CWeapon::GenerateFlameThrowerParticles(source, dir);

	if (shooter == FindPlayerPed()) {
		for (uint16 i = 0; i < FindPlayerPed()->m_numNearPeds; i++) {
			if (FindPlayerPed()->m_nearPeds[i]->CharCreatedBy == RANDOM_CHAR &&
				FindPlayerPed()->m_nearPeds[i]->IsPedInControl() &&
				FindPlayerPed()->m_nearPeds[i]->m_nPedState != PED_FLEE_ENTITY)
				FindPlayerPed()->m_nearPeds[i]->SetFlee(shooter, 10000);
		}
	}
	return true;
}

bool
CWeapon::LaserScopeDot(CVector *pOutPos, float *pOutSize)
{
	CVector target, source, pos; // pos not used
	CColPoint foundCol;
	CEntity *foundEnt = nil;
	float w, h;
	float range = GetInfo()->m_fRange;

	source = TheCamera.Cams[TheCamera.ActiveCam].Source + TheCamera.Cams[TheCamera.ActiveCam].Front * 0.5f;
	target = TheCamera.Cams[TheCamera.ActiveCam].Front;
	target.Normalise();
	target *= range;
	target += source;

	if (CWorld::ProcessLineOfSight(source, target, foundCol, foundEnt, true, true, true, true, false, false, false)) {
		if (CSprite::CalcScreenCoors(foundCol.point, pOutPos, &w, &h, true)) {
			*pOutSize = 8.0f - (1.0f - Min(w, 125.0f) / 125.0f) * 5.0f;
			CCoronas::RegisterCorona((uintptr)this + 7, 128, 0, 0, 255, foundCol.point, 1.2f, 50.0f,
				CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF,
				CCoronas::STREAK_ON, 0.0f);
			return true;
		}
	}
	return false;
}

bool
CWeapon::FireSniper(CEntity *shooter)
{
	CEntity *player = FindPlayerPed();
	bool isPlayer = false;
	bool quadDamage = false;
	if (player == shooter)
		isPlayer = true;
	if (shooter == FindPlayerPed()) {
		if (FindPlayerPed()->HasQuadDamage())
			quadDamage = true;
	}

	if (isPlayer) {
		int16 mode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
		if (!(mode == CCam::MODE_M16_1STPERSON || mode == CCam::MODE_SNIPER || mode == CCam::MODE_CAMERA ||
				mode == CCam::MODE_ROCKETLAUNCHER || mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
				mode == CCam::MODE_SNIPER_RUNABOUT || mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT))
			return false;
	}

	GetInfo(); // not used

	CVector dir, source;
	//! MAYBE: two equal branches, needed for the match
	if (isPlayer) // both cases are the same in the original
	{
		source = TheCamera.Cams[TheCamera.ActiveCam].Source;
		dir = TheCamera.Cams[TheCamera.ActiveCam].Front;
	} else {
		source = TheCamera.Cams[TheCamera.ActiveCam].Source;
		dir = TheCamera.Cams[TheCamera.ActiveCam].Front;
	}

	if (DotProduct(TheCamera.Cams[TheCamera.ActiveCam].Front, CVector(0.0f, -0.9894f, 0.145f)) > 0.997f)
		CCoronas::MoonSize = (CCoronas::MoonSize + 1) & 7;

	dir.Normalise();
	dir *= 16.0f;

	CBulletInfo::AddBullet(shooter, m_eWeaponType, source, dir, quadDamage);

	if (shooter == FindPlayerPed()) {
		CPad::GetPad(0)->StartShake_Distance(240, 128, FindPlayerPed()->GetPosition().x,
			FindPlayerPed()->GetPosition().y, FindPlayerPed()->GetPosition().z);
		CParticle::HandleShootableBirdsStuff(shooter, source);
		CamShakeNoPos(&TheCamera, 0.2f);
	}

	if (shooter->IsPed())
		CEventList::RegisterEvent(EVENT_GUNSHOT, EVENT_ENTITY_PED, shooter, (CPed *)shooter, 1000);
	else if (shooter->IsVehicle() && ((CVehicle *)shooter)->pDriver)
		CEventList::RegisterEvent(EVENT_GUNSHOT, EVENT_ENTITY_VEHICLE, shooter, ((CVehicle *)shooter)->pDriver, 1000);

	return true;
}

bool
CWeapon::TakePhotograph(CEntity *shooter)
{
	if (TheCamera.Cams[TheCamera.ActiveCam].Mode != CCam::MODE_CAMERA)
		return false;

	CSpecialFX::bSnapShotActive = true;
	CSpecialFX::SnapShotFrames = 0;
	AudioManager.DirectlyEnqueueSample(34, 0, 0, 1, 22050, 127, 20, 0);
	CStats::PhotosTaken++;
	bPhotographHasBeenTaken = true;

	CPedPool *pool = CPools::GetPedPool();
	int32 i = pool->GetSize();
	while (i--) {
		CPed *ped = pool->GetSlot(i);
		if (!ped)
			continue;

		CVector unused1, unused2; //! GUESS: unused, inferred from the size of the frame
		CVector pos, pedPos;
		CColPoint foundCol;
		float w, h;
		CEntity *foundEnt;

		float dist;
		{
			CVector diff = ped->GetPosition() - TheCamera.GetPosition();
			dist = diff.Magnitude();
		}
		if (dist < 125.0f) {
			pedPos = ped->GetPosition();
			pedPos.z += 0.8f;
			if (CSprite::CalcScreenCoors(pedPos, &pos, &w, &h, false) && pos.x > 640.0f * 0.1f &&
				pos.x < 640.0f * 0.9f && pos.y > 448.0f * 0.1f && pos.y < 448.0f * 0.9f) {
				CVector source = TheCamera.GetPosition() + TheCamera.GetForward() * 2.0f;
				bool canSee = false;
				if (!CWorld::ProcessLineOfSight(
						source, pedPos, foundCol, foundEnt, true, true, true, true, true, true, false) ||
					foundEnt == ped)
					canSee = true;
				if (canSee)
					ped->bHasBeenPhotographed = true;
			}
		}
	}
	return true;
}

bool
CWeapon::FireM16_1stPerson(CEntity *shooter)
{
	CVector target, source, bulletPos;

	int16 mode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
	if (!(mode == CCam::MODE_M16_1STPERSON || mode == CCam::MODE_SNIPER || mode == CCam::MODE_CAMERA ||
			mode == CCam::MODE_ROCKETLAUNCHER || mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
			mode == CCam::MODE_SNIPER_RUNABOUT || mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
			mode == CCam::MODE_HELICANNON_1STPERSON)) {
		return false;
	}
	CWeaponInfo *info = GetInfo();
	CColPoint point;
	CVector2D front;
	CEntity *victim;

	source = TheCamera.Cams[TheCamera.ActiveCam].Source;
	target = source + TheCamera.Cams[TheCamera.ActiveCam].Front * info->m_fRange;

	CWorld::bIncludeDeadPeds = true;
	CWorld::bIncludeCarTyres = true;
	CWorld::bIncludeBikers = true;
	CWorld::pIgnoreEntity = shooter;
	if (ProcessLineOfSight(
			source, target, point, victim, m_eWeaponType, shooter, true, true, true, true, true, true, false, true)) {
		CheckForShootingVehicleOccupant(&victim, &point, m_eWeaponType, source, target);
	}
	CWorld::bIncludeDeadPeds = false;
	CWorld::bIncludeCarTyres = false;
	CWorld::bIncludeBikers = false;
	CWorld::pIgnoreEntity = nil;
	front.x = TheCamera.Cams[TheCamera.ActiveCam].Front.x;
	front.y = TheCamera.Cams[TheCamera.ActiveCam].Front.y;
	front.Normalise();
	DoBulletImpact(shooter, victim, &source, &target, &point, front);

	if (victim && victim->IsObject())
		((CObject *)victim)->m_nLastWeaponToDamage = m_eWeaponType; // in fact m_nLastWeaponToDamage

	int32 damage = 4;
	if (m_eWeaponType == WEAPONTYPE_M60 || m_eWeaponType == WEAPONTYPE_HELICANNON)
		damage = 20;
	if (CHeli::TestBulletCollision(&source, &target, &bulletPos, damage)) {
		for (uint32 i = 0; i < 16; i++)
			CParticle::AddParticle(PARTICLE_SPARK, bulletPos, CVector(0.0f, 0.0f, 0.0f));
	}
	if (shooter == FindPlayerPed()) {
		float mult;
		switch (m_eWeaponType) {
		case WEAPONTYPE_M4: mult = 0.0003f; break;
		case WEAPONTYPE_RUGER: mult = 0.00015f; break;
		case WEAPONTYPE_HELICANNON:
		case WEAPONTYPE_M60: mult = 0.0003f; break;
		default: mult = 0.0002f; break;
		}
		if (FindPlayerPed()->bIsDucking || FindPlayerPed()->m_attachedTo)
			mult *= 0.3f;
		TheCamera.Cams[TheCamera.ActiveCam].Beta += ((CGeneral::GetRandomNumber() & 127) - 64) * mult;
		TheCamera.Cams[TheCamera.ActiveCam].Alpha += ((CGeneral::GetRandomNumber() & 127) - 64) * mult;
		float notFiringRate = (20.0f - (int32)info->m_nFiringRate) / 80.0f;
		uint8 shakeFreq = (uint8)(MinOp(MaxOp(notFiringRate, 0.0f), 1.0f) * 80.0f + 130.0f);
		uint16 shakeTime = (uint16)(20000.0f * CTimer::GetTimeStep() / shakeFreq);
		CPad::GetPad(0)->StartShake(shakeTime, shakeFreq);
	}
	return true;
}

bool
CWeapon::FireInstantHitFromCar(CVehicle *shooter, bool left, bool right)
{
	CVector target, source;
	//! @bug not set for a bike
	CVector gunflashPos;
	CColPoint point;
	CEntity *victim = nil;

	CWeaponInfo *info = GetInfo();
	CVehicleModelInfo *modelInfo = (CVehicleModelInfo *)CModelInfo::GetModelInfo(shooter->GetModelIndex());

	bool quadDamage = false;
	if (shooter->pDriver && shooter->pDriver == FindPlayerPed())
		quadDamage = FindPlayerPed()->HasQuadDamage() != 0;

	if (shooter->m_vehType == VEHICLE_TYPE_BIKE) {
		if (shooter->pDriver) {
			source = info->GetFireOffset();
			RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup((RslElementGroup *)shooter->pDriver->m_rslObject);
			int32 idx = RslTAnimIDGetIndex(tree, shooter->pDriver->m_pFrames[PED_HANDR]->nodeID);
			RslMatrix *mats = RslTAnimTreeGetMatrixArray(tree);
			RslV3TransformPoints(&source, &source, 1, &mats[idx]);
			source += shooter->GetMoveSpeed() * CTimer::GetTimeStep();
			if (left)
				target = source - shooter->GetRight() * info->m_fRange;
			else if (right)
				target = source + shooter->GetRight() * info->m_fRange;
			else
				target = source + shooter->GetForward() * info->m_fRange;
		} else if (left) {
			source = shooter->GetMatrix() *
				CVector(-shooter->GetColModel()->boundingBox.max.x - 0.25f,
					modelInfo->GetFrontSeatPosn().y - 0.05f + (CGeneral::GetRandomNumber() & 255) * 0.001f,
					modelInfo->GetFrontSeatPosn().z + 0.63f);
			source += shooter->GetMoveSpeed() * CTimer::GetTimeStep();
			target = shooter->GetMatrix() *
				CVector(-info->m_fRange, modelInfo->GetFrontSeatPosn().y, modelInfo->GetFrontSeatPosn().z + 0.6f);
		} else if (right) {
			source = shooter->GetMatrix() *
				CVector(shooter->GetColModel()->boundingBox.max.x + 0.25f,
					modelInfo->GetFrontSeatPosn().y - 0.18f + (CGeneral::GetRandomNumber() & 255) * 0.001f,
					modelInfo->GetFrontSeatPosn().z + 0.52f);
			source += shooter->GetMoveSpeed() * CTimer::GetTimeStep();
			target = shooter->GetMatrix() *
				CVector(info->m_fRange, modelInfo->GetFrontSeatPosn().y, modelInfo->GetFrontSeatPosn().z + 0.5f);
		} else {
			source = shooter->GetMatrix() *
				CVector(-0.4f + (CGeneral::GetRandomNumber() & 255) * 0.001f,
					modelInfo->GetFrontSeatPosn().y + shooter->GetColModel()->boundingBox.max.y + 0.2f,
					modelInfo->GetFrontSeatPosn().z + 0.55f);
			source += shooter->GetMoveSpeed() * CTimer::GetTimeStep();
			target = shooter->GetMatrix() * CVector(0.0f, info->m_fRange, modelInfo->GetFrontSeatPosn().z + 0.5f);
		}
	} else {
		if (left)
			source = info->GetFireOffset();
		else {
			source = 1.8f * info->GetFireOffset();
			source.z -= 0.1f;
		}
		RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup((RslElementGroup *)shooter->pDriver->m_rslObject);
		int32 idx = RslTAnimIDGetIndex(tree, shooter->pDriver->m_pFrames[PED_HANDR]->nodeID);
		RslMatrix *mats = RslTAnimTreeGetMatrixArray(tree);
		RslV3TransformPoints(&source, &source, 1, &mats[idx]);
		source += shooter->GetMoveSpeed() * CTimer::GetTimeStep();
		if (left)
			target = source - shooter->GetRight() * info->m_fRange;
		else
			target = source + shooter->GetRight() * info->m_fRange;
		gunflashPos = source;
	}
	target += CVector((CGeneral::GetRandomNumber() & 255) * 0.01f - 1.28f,
		(CGeneral::GetRandomNumber() & 255) * 0.01f - 1.28f, (CGeneral::GetRandomNumber() & 255) * 0.01f - 1.28f);
	DoDriveByAutoAiming(FindPlayerPed(), shooter, &source, &target);
	CEventList::RegisterEvent(EVENT_GUNSHOT, EVENT_ENTITY_PED, FindPlayerPed(), FindPlayerPed(), 1000);
	if (!TheCamera.GetLookingLRBFirstPerson()) {
		if (shooter->m_vehType == VEHICLE_TYPE_BIKE)
			CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, source, shooter->m_vecMoveSpeed * 1.4f);
		else
			CParticle::AddParticle(PARTICLE_GUNFLASH, source, shooter->m_vecMoveSpeed);
	} else
		CParticle::AddParticle(PARTICLE_GUNFLASH_NOANIM, gunflashPos, shooter->m_vecMoveSpeed * 1.6f, NULL, 0.18f);
	CEventList::RegisterEvent(EVENT_GUNSHOT, EVENT_ENTITY_VEHICLE, shooter, FindPlayerPed(), 1000);
	CPointLights::AddLight(CPointLights::LIGHT_POINT, source, CVector(0.0f, 0.0f, 0.0f), 5.0f, 1.0f, 0.8f, 0.0f,
		CPointLights::FOG_NONE, false);

	CWorld::bIncludeBikers = true;
	CWorld::pIgnoreEntity = shooter;
	ProcessLineOfSight(source, target, point, victim, m_eWeaponType, shooter->pDriver, true, true, true, true, true,
		true, false, true);
	CWorld::pIgnoreEntity = NULL;
	CWorld::bIncludeBikers = false;
	if (!(CTimer::GetFrameCounter() & 3))
		MakePedsJumpAtShot(shooter, &source, &target);
	CVector traceTarget;
	if (victim) {
		CPed *victimPed;
		CPed *hitPed = (CPed *)victim;

		traceTarget = point.GetPoint();

		if (victim->IsPed()) {
			CPed *hitPed = victimPed = (CPed *)victim;
			int32 state = ::GetPedState(victimPed);
			if (state != PED_DIE && state != PED_DEAD) {
				CVector dir;
				CVector pos = victim->GetPosition();
				CVector2D posOffset(source.x - pos.x, source.y - pos.y);
				int32 localDir = CPed::GetLocalDirection(victimPed->m_fRotationCur, posOffset);

				victimPed->ReactToAttack(FindPlayerPed());
				victimPed->ClearAttackByRemovingAnim();

				if (!CAnimManager::IsAnimPlaying(
						(RslElementGroup *)victimPed->m_rslObject, (AnimationId)(ANIM_STD_HITBYGUN_FRONT + localDir))) {
					CAnimBlendAssociation *assoc = CAnimManager::AddAnimation((RslElementGroup *)victimPed->m_rslObject,
						ASSOCGRP_STD, (AnimationId)(ANIM_STD_HITBYGUN_FRONT + localDir));
					assoc->blendAmount = 0.0f;
					assoc->blendDelta = 8.0f;
				}

				hitPed->InflictDamage(shooter, WEAPONTYPE_UZI_DRIVEBY, 3 * GetBulletDamage(info, quadDamage),
					(ePedPieceTypes)point.surfaceB.piece, localDir);

				pos.z += 0.8f;

				if (victim->GetIsOnScreen()) {
					for (uint32 i = 0; i < 4; i++) {
						dir.x = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
						dir.y = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
						dir.z = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
						CParticle::AddParticle(PARTICLE_BLOOD, pos, dir);
					}
				}

				if (hitPed) {
					if (hitPed->m_nPedType == PEDTYPE_COP)
						CEventList::RegisterEvent(EVENT_SHOOT_COP, EVENT_ENTITY_PED, hitPed, FindPlayerPed(), 10000);
					else
						CEventList::RegisterEvent(EVENT_SHOOT_PED, EVENT_ENTITY_PED, hitPed, FindPlayerPed(), 10000);
				}
			}
		} else if (victim->IsVehicle())
			((CVehicle *)victim)
				->InflictDamage(FindPlayerPed(), WEAPONTYPE_UZI_DRIVEBY, GetBulletDamage(info, quadDamage),
					CVector(0.0f, 0.0f, 0.0f));
		else
			CGlass::WasGlassHitByBullet(victim, point.GetPoint());

		switch (victim->GetType()) {
		case ENTITY_TYPE_BUILDING: PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_1, point.point); break;
		case ENTITY_TYPE_VEHICLE:
			if (shooter && shooter->pDriver && shooter->pDriver == FindPlayerPed())
				CStats::BulletsThatHit++;
			DMAudio.PlayOneShot(((CPhysical *)victim)->m_audioEntityId, SOUND_WEAPON_HIT_VEHICLE, 1.0f);
			break;
		case ENTITY_TYPE_6:
			DMAudio.PlayOneShot(((CPhysical *)victim)->m_audioEntityId, SOUND_WEAPON_HIT_PED, 1.0f);
			break;
		case ENTITY_TYPE_PED:
			if (shooter && shooter->pDriver && shooter->pDriver == FindPlayerPed())
				CStats::BulletsThatHit++;
			DMAudio.PlayOneShot(victimPed->m_audioEntityId, SOUND_WEAPON_HIT_PED, 1.0f);
			((CPed *)victim)->Say(SOUND_PED_BULLET_HIT);
			break;
		case ENTITY_TYPE_OBJECT:
			if (shooter && shooter->pDriver && shooter->pDriver == FindPlayerPed())
				CStats::BulletsThatHit++;
			PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_2, point.point);
			break;
		case ENTITY_TYPE_DUMMY: PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_3, point.point); break;
		default: break;
		}
	} else
		traceTarget = source + (target - source) * (30.0f / info->m_fRange);

	CBulletTraces::AddTrace(&source, &traceTarget, m_eWeaponType, shooter);

	if (shooter == FindPlayerVehicle())
		CPad::GetPad(0)->StartShake_Distance(240, 128, FindPlayerVehicle()->GetPosition().x,
			FindPlayerVehicle()->GetPosition().y, FindPlayerVehicle()->GetPosition().z);
	return true;
}

void
CWeapon::DoDoomAiming(CEntity *shooter, CVector *source, CVector *target)
{
	CEntity *entities[16];
	CEntity entity; // not used
	CPed *shooterPed = (CPed *)shooter;
	int16 lastEntity;

	CWorld::FindObjectsInRange(
		*source, (*target - *source).Magnitude(), true, &lastEntity, 15, entities, false, true, true, false, false);

	float closestEntityDist = 10000.0f;
	int32 closestEntity;

	for (int16 i = 0; i < lastEntity; i++) {
		//! GUESS: a pointer of its own; with entities[i] the compiler does not step through the list
		CEntity **list = entities;
		if (shooterPed != list[i] && shooterPed->CanSeeEntity(list[i], DEGTORAD(22.5f))) {
			CEntity *victim = list[i];
			if (victim->GetStatus() != STATUS_TRAIN_MOVING && victim->GetStatus() != STATUS_TRAIN_NOT_MOVING &&
				victim->GetStatus() != STATUS_HELI && victim->GetStatus() != STATUS_PLANE &&
				victim->GetStatus() != STATUS_WRECKED) {
				//! GUESS: not used, inferred from a register and the constants that stay in the loop; the height as
				//! below
				float z;
				if (victim->IsPed() && ((CPed *)victim)->bIsDucking)
					z = victim->GetPosition().z - 0.5f;
				else
					z = victim->GetPosition().z + 0.3f;
				float distToVictim = Sqrt(SQR(shooterPed->GetMatrix().px - victim->GetMatrix().px) +
					SQR(shooterPed->GetMatrix().py - victim->GetMatrix().py));
				float distToVictimZ = Abs(shooterPed->GetMatrix().pz - victim->GetMatrix().pz);

				if (1.5f * distToVictimZ < distToVictim) {
					float entityDist = Sqrt(SQR(distToVictimZ) + SQR(distToVictim));
					if (entityDist < closestEntityDist) {
						closestEntityDist = entityDist;
						closestEntity = i;
					}
				}
			}
		}
	}

	CColPoint foundCol;
	CEntity *foundEnt;
	if (closestEntityDist < 9000.0f &&
		!CWorld::ProcessLineOfSight(*source, entities[closestEntity]->GetPosition(), foundCol, foundEnt, true, false,
			false, false, false, false, false, true)) {
		CEntity *victim = entities[closestEntity];
		float distToTarget = Distance2D(*target, source->x, source->y);
		float distToSource = Distance2D(victim->GetPosition(), source->x, source->y);
		float z = victim->GetPosition().z + 0.3f;
		if (victim->IsPed() && ((CPed *)victim)->bIsDucking)
			z -= 0.8f;
		target->z = source->z + (z - source->z) * (distToTarget / distToSource);
	}
}

void
CWeapon::DoTankDoomAiming(CEntity *shooter, CEntity *driver, CVector *source, CVector *target)
{
	CEntity *entities[16];
	//! GUESS: unused, inferred from the size of the frame
	CEntity entity; // not used
	CVector source2D = *source;
	source2D.z = 0.0f;
	CVector target2D = *target;
	target2D.z = 0.0f;
	int16 lastEntity;
	float dist = Distance(*target, *source);

	CWorld::FindObjectsInRange(
		*source, Distance(*target, *source), true, &lastEntity, 15, entities, false, true, false, false, false);

	float closestEntityDist = 10000.0f;
	int16 closestEntity;
	float normZ = (target->z - source->z) / dist;

	for (int32 i = 0; i < lastEntity; i++) {
		CEntity *victim = entities[i];
		if (shooter != victim && driver != victim) {
			if (victim->GetStatus() != STATUS_TRAIN_MOVING && victim->GetStatus() != STATUS_TRAIN_NOT_MOVING &&
				victim->GetStatus() != STATUS_HELI && victim->GetStatus() != STATUS_PLANE &&
				(!victim->IsVehicle() || victim->bRenderScorched == false)) {
				float distToVictim = Sqrt(SQR(shooter->GetMatrix().px - victim->GetMatrix().px) +
					SQR(shooter->GetMatrix().py - victim->GetMatrix().py));
				float distToVictimZ = Abs(shooter->GetMatrix().pz - (victim->GetMatrix().pz + distToVictim * normZ));
				if (3.0f * distToVictimZ < distToVictim) {
					CVector pos = victim->GetPosition();
					pos.z = 0.0f;
					if (CCollision::DistToLine(&source2D, &target2D, &pos) < entities[i]->GetBoundRadius() * 3.0f &&
						Abs(target->z - entities[i]->GetPosition().z) < 5.0f) {
						CVector aim = *target - *source;
						aim.Normalise();
						CVector toVictim = entities[i]->GetPosition() - *source;
						toVictim.Normalise();
						float dot = DotProduct(aim, toVictim);
						if (dot > 0.0f) {
							float d = (1.0f - dot) * distToVictim;
							if (d < closestEntityDist) {
								closestEntityDist = d;
								closestEntity = i;
							}
						}
					}
				}
			}
		}
	}

	if (closestEntityDist < 9000.0f)
		*target = entities[closestEntity]->GetPosition();
}

void
CWeapon::DoDriveByAutoAiming(CEntity *driver, CVehicle *vehicle, CVector *source, CVector *target)
{
	CEntity *peds[16];
	//! GUESS: unused, inferred from the size of the frame
	CEntity entity; // not used
	int16 lastEntity;

	CWorld::FindObjectsInRange(
		*source, Distance(*target, *source), true, &lastEntity, 15, peds, false, false, true, false, false, true);

	float closestEntityDist = 10000.0f;
	int16 closestEntity;

	for (int16 i = 0; i < lastEntity; i++) {
		int32 state = ::GetPedState((CPhysical *)peds[i]);
		CPed *victim = (CPed *)peds[i];
		if (driver != victim && state != PED_DIE && state != PED_DEAD &&
			(!victim->IsPed() || victim->m_attachedTo != vehicle)) {
			float pedDist = CCollision::DistToLine(source, target, &victim->GetPosition());
			if (vehicle->GetModelIndex() == MI_HUNTER || (uint32)vehicle->GetModelIndex() == (uint32)-986) {
				float vehicleDist = MaxOp(Distance(peds[i]->GetPosition(), vehicle->GetPosition()), 5.0f);
				pedDist /= vehicleDist;
			} else
				pedDist += Distance(peds[i]->GetPosition(), driver->GetPosition()) * 0.15f;

			CVector aim = *target - *source;
			CVector toPed = peds[i]->GetPosition() - *source;
			if (DotProduct(aim, toPed) > 0.0f && pedDist < closestEntityDist) {
				closestEntityDist = pedDist;
				closestEntity = i;
			}
		}
	}

	float maxAimDistance = 2.5f;
	if (vehicle->GetModelIndex() == MI_HUNTER)
		maxAimDistance = tanf(DEGTORAD(fHunterAimingAngle));
	else if ((uint32)vehicle->GetModelIndex() == (uint32)-986)
		maxAimDistance = tanf(DEGTORAD(fSeaSparrowAimingAngle));

	if (closestEntityDist < maxAimDistance) {
		float distToTarget = Distance(*source, *target);
		float distToSource = Distance(*source, peds[closestEntity]->GetPosition());
		CVector pos;
		if (peds[closestEntity]->IsPed())
			((CPed *)peds[closestEntity])->GetPedBoneWorldPosition(pos, PED_HEAD);
		else
			pos = peds[closestEntity]->GetPosition();
		*target = *source + (pos - *source) * (distToTarget / distToSource);
	}
}

void
CWeapon::Reload()
{
	if (m_nAmmoTotal == 0)
		return;
	if (m_nAmmoTotal < CWeaponInfo::GetWeaponInfo(m_eWeaponType)->m_nAmountofAmmunition)
		m_nAmmoInClip = m_nAmmoTotal;
	else
		m_nAmmoInClip = CWeaponInfo::GetWeaponInfo(m_eWeaponType)->m_nAmountofAmmunition;
}

void
CWeapon::Update(int32 audioEntity, CPed *pedToAdjustSound)
{
	CWeaponInfo *info = GetInfo();

	switch (m_eWeaponState) {
	case WEAPONSTATE_MELEE_MADECONTACT: m_eWeaponState = WEAPONSTATE_READY; break;

	case WEAPONSTATE_FIRING:
		if (IsShotgun(m_eWeaponType) && audioEntity >= 0) {
			uint32 timePassed = m_nTimer - CWeaponInfo::ms_aReloadSampleTime[m_eWeaponType];
			if (CTimer::GetPreviousTimeInMilliseconds() < timePassed && CTimer::GetTimeInMilliseconds() >= timePassed)
				DMAudio.PlayOneShot(audioEntity, SOUND_WEAPON_RELOAD, (uint32)m_eWeaponType);
		}

		if (CTimer::GetTimeInMilliseconds() > m_nTimer) {
			if (info->m_eWeaponFire != WEAPON_FIRE_MELEE && m_nAmmoTotal == 0) {
				m_eWeaponState = WEAPONSTATE_OUT_OF_AMMO;
				CPickups::RemoveAllPickupsOfACertainWeaponGroupWithNoAmmo(m_eWeaponType);
			} else
				m_eWeaponState = WEAPONSTATE_READY;
		}
		break;

	case WEAPONSTATE_RELOADING:
		if (audioEntity >= 0 && m_eWeaponType < WEAPONTYPE_TOTALWEAPONS) {
			CAnimBlendAssociation *reloadAssoc = nil;
			if (pedToAdjustSound) {
				if (CPed::GetReloadAnim(info) &&
					(!CWorld::Players[CWorld::PlayerInFocus].m_bFastReload || !pedToAdjustSound->IsPlayer())) {
					reloadAssoc = RslAnimBlendElementGroupGetAssociation(
						(RslElementGroup *)pedToAdjustSound->m_rslObject, CPed::GetReloadAnim(info));
					if (!reloadAssoc)
						reloadAssoc = RslAnimBlendElementGroupGetAssociation(
							(RslElementGroup *)pedToAdjustSound->m_rslObject, CPed::GetCrouchReloadAnim(info));
				}
			}
			if (reloadAssoc && reloadAssoc->IsRunning() && reloadAssoc->blendAmount > 0.2f) {
				float soundStart = 0.75f;
				switch (info->m_AnimToPlay) {
				case ASSOCGRP_PYTHON: soundStart = fReloadAnimSampleFraction[0]; break;
				case ASSOCGRP_COLT:
				case ASSOCGRP_TEC: soundStart = fReloadAnimSampleFraction[1]; break;
				case ASSOCGRP_UZI: soundStart = fReloadAnimSampleFraction[2]; break;
				case ASSOCGRP_RIFLE: soundStart = fReloadAnimSampleFraction[3]; break;
				case ASSOCGRP_M60: soundStart = fReloadAnimSampleFraction[4]; break;
				default: break;
				}
				if (reloadAssoc->GetCurrentTime() / reloadAssoc->GetTotalLength() >= soundStart &&
					(reloadAssoc->GetCurrentTime() - reloadAssoc->GetTimeStep()) / reloadAssoc->GetTotalLength() <
						soundStart)
					DMAudio.PlayOneShot(audioEntity, SOUND_WEAPON_RELOAD, (uint32)m_eWeaponType);

				if (CTimer::GetTimeInMilliseconds() > m_nTimer &&
					reloadAssoc->currentTime / reloadAssoc->hierarchy->totalLength < 0.9f)
					m_nTimer = CTimer::GetTimeInMilliseconds();
			} else {
				uint32 timePassed = m_nTimer - CWeaponInfo::ms_aReloadSampleTime[m_eWeaponType];
				if (CTimer::GetPreviousTimeInMilliseconds() < timePassed &&
					CTimer::GetTimeInMilliseconds() >= timePassed)
					DMAudio.PlayOneShot(audioEntity, SOUND_WEAPON_RELOAD, (uint32)m_eWeaponType);
			}
		}

		if (CTimer::GetTimeInMilliseconds() > m_nTimer) {
			Reload();
			m_eWeaponState = WEAPONSTATE_READY;
		}
		break;

	case WEAPONSTATE_OUT_OF_AMMO: break;
	}
}

void
FireOneInstantHitRound(CVector *source, CVector *target, int32 damage)
{
	CColPoint point;
	CEntity *victim = nil;
	CVector unused; //! GUESS: unused, inferred from the size of the frame

	CParticle::AddParticle(PARTICLE_GUNFLASH, *source, CVector(0.0f, 0.0f, 0.0f));
	CPointLights::AddLight(CPointLights::LIGHT_POINT, *source, CVector(0.0f, 0.0f, 0.0f), 5.0f, 1.0f, 0.8f, 0.0f,
		CPointLights::FOG_NONE, false);

	CWorld::ProcessLineOfSight(*source, *target, point, victim, true, true, true, true, true, true, false);
	CParticle::AddParticle(PARTICLE_HELI_ATTACK, *source, (*target - *source) * 0.15f);

	if (victim) {
		CPed *victimPed;
		if (victim->IsPed()) {
			victimPed = (CPed *)victim;
			if (!victimPed->DyingOrDead()) {
				CVector dir;
				CVector pos = victimPed->GetPosition();
				CVector2D posOffset(source->x - pos.x, source->y - pos.y);
				int32 localDir = victimPed->GetLocalDirection(posOffset);

				victimPed->ClearAttackByRemovingAnim();

				if (!CAnimManager::IsAnimPlaying(
						(RslElementGroup *)victimPed->m_rslObject, (AnimationId)(ANIM_STD_HITBYGUN_FRONT + localDir))) {
					CAnimBlendAssociation *assoc = CAnimManager::AddAnimation((RslElementGroup *)victimPed->m_rslObject,
						ASSOCGRP_STD, (AnimationId)(ANIM_STD_HITBYGUN_FRONT + localDir));
					assoc->blendAmount = 0.0f;
					assoc->blendDelta = 8.0f;
				}

				victimPed->InflictDamage(nil, WEAPONTYPE_UZI, damage, (ePedPieceTypes)point.GetPieceB(), localDir);

				pos.z += 0.8f;

				if (victimPed->GetIsOnScreen()) {
					for (uint32 i = 0; i < 4; i++) {
						dir.x = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
						dir.y = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
						dir.z = CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
						CParticle::AddParticle(PARTICLE_BLOOD, pos, dir);
					}
				}
			}
		} else if (victim->IsVehicle())
			((CVehicle *)victim)->InflictDamage(nil, WEAPONTYPE_UZI, damage, CVector(0.0f, 0.0f, 0.0f));

		switch (victim->GetType()) {
		case ENTITY_TYPE_BUILDING:
			PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_1, point.GetPoint());
			CParticle::AddParticle(PARTICLE_SMOKE, point.point, CVector(0.0f, 0.0f, 0.01f));
			break;
		case ENTITY_TYPE_VEHICLE:
			DMAudio.PlayOneShot(((CPhysical *)victim)->m_audioEntityId, SOUND_WEAPON_HIT_VEHICLE, 1.0f);
			break;
		case ENTITY_TYPE_PED:
			DMAudio.PlayOneShot(victimPed->m_audioEntityId, SOUND_WEAPON_HIT_PED, 1.0f);
			((CPed *)victim)->Say(SOUND_PED_BULLET_HIT);
			break;
		case ENTITY_TYPE_OBJECT: PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_2, point.GetPoint()); break;
		case ENTITY_TYPE_DUMMY: PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_GROUND_3, point.GetPoint()); break;
		default: break;
		}
	} else {
		float waterLevel;
		if (CWaterLevel::GetWaterLevel(target->x, target->y, target->z + 10.0f, &waterLevel, false)) {
			CVector splash = *target;
			splash.z = waterLevel;
			CParticle::AddParticle(PARTICLE_BOAT_SPLASH, splash, CVector(0.0f, 0.0f, 0.01f));
			PlayOneShotScriptObject(SCRIPT_SOUND_BULLET_HIT_WATER, splash);
		}
	}
}

bool
CWeapon::IsTypeMelee()
{
	return CWeaponInfo::GetWeaponInfo(m_eWeaponType)->m_eWeaponFire == WEAPON_FIRE_MELEE;
}

bool
CWeapon::IsType2Handed()
{
	if (m_eWeaponType == WEAPONTYPE_M4 || m_eWeaponType == WEAPONTYPE_RUGER || m_eWeaponType == WEAPONTYPE_MINIGUN ||
		m_eWeaponType == WEAPONTYPE_STUBBY_SHOTGUN || m_eWeaponType == WEAPONTYPE_SPAS12_SHOTGUN ||
		m_eWeaponType == WEAPONTYPE_SHOTGUN || m_eWeaponType == WEAPONTYPE_SNIPERRIFLE ||
		m_eWeaponType == WEAPONTYPE_LASERSCOPE || m_eWeaponType == WEAPONTYPE_M60 ||
		m_eWeaponType == WEAPONTYPE_HELICANNON || m_eWeaponType == WEAPONTYPE_FLAMETHROWER)
		return true;
	return false;
}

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

void
CWeapon::MakePedsJumpAtShot(CPhysical *shooter, CVector *source, CVector *target)
{
	float minx = MinOp(target->x, source->x) - 2.0f;
	float maxx = MaxOp(target->x, source->x) + 2.0f;
	float miny = MinOp(target->y, source->y) - 2.0f;
	float maxy = MaxOp(target->y, source->y) + 2.0f;
	float minz = MinOp(target->z, source->z) - 2.0f;
	float maxz = MaxOp(target->z, source->z) + 2.0f;
	CPedPool *pool = CPools::GetPedPool();
	int32 i = pool->GetSize();
	while (i--) {
		CPed *ped = pool->GetSlot(i);
		if (ped && ped->GetPosition().x > minx && ped->GetPosition().x < maxx && ped->GetPosition().y > miny &&
			ped->GetPosition().y < maxy && ped->GetPosition().z > minz && ped->GetPosition().z < maxz) {
			if (ped != FindPlayerPed() && !((ped->m_randomSeed ^ CGeneral::GetRandomNumber()) & 31))
				ped->SetEvasiveDive(shooter, 1);
		}
	}
}

void
CWeapon::BlowUpExplosiveThings(CEntity *thing)
{
	CObject *object = (CObject *)thing;
	if (object && IsExplosiveThingModel(object->GetModelIndex()) && !object->bHasBeenDamaged && object->IsObject()) {
		object->bHasBeenDamaged = true;
		CVector pos = object->GetPosition();
		pos.z += 0.5f;
		CExplosion::AddExplosion(object, FindPlayerPed(), EXPLOSION_BARREL, pos, 100, true, true, false);
		if (object->GetModelIndex() == gpModelIndices->MI_EXPLODINGBARREL)
			object->m_vecMoveSpeed.z += 0.55f;
		else
			object->m_vecMoveSpeed.z += 0.45f;
		object->m_vecMoveSpeed.x += ((CGeneral::GetRandomNumber() & 255) - 128) * 0.0002f;
		object->m_vecMoveSpeed.y += ((CGeneral::GetRandomNumber() & 255) - 128) * 0.0002f;

		if (object->GetIsStatic()) {
			object->SetIsStatic(false);
			object->AddToMovingList();
		}
	}
}

bool
CWeapon::HasWeaponAmmoToBeUsed()
{
	switch (m_eWeaponType) {
	case 0:
	case 1:
	case 2:
	case 3:
	case 4:
	case 5:
	case 6:
	case 7:
	case 8:
	case 9:
	case 10:
	case 11: // fists and melee weapons
		return true;
	default: return m_nAmmoTotal != 0;
	}
}

void
CWeapon::CheckForShootingVehicleOccupant(
	CEntity **victim, CColPoint *point, eWeaponType weapon, CVector const &source, CVector const &target)
{
	CVehicle *veh = (CVehicle *)*victim;
	if (!veh->IsVehicle())
		return;

	CColPoint origPoint;
	origPoint = *point;
	CColLine shootLine;
	CColSphere headSphere;
	bool found = false;
	float radius = 1.0f;
	shootLine = CColLine(source, target);

	if (veh->pDriver && veh->pDriver->bCanBeShotInVehicle) {
		CVector pos(0.0f, 0.0f, 0.0f);
		RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup((RslElementGroup *)veh->pDriver->m_rslObject);
		int32 idx = RslTAnimIDGetIndex(tree, veh->pDriver->m_pFrames[PED_HEAD]->nodeID);
		RslMatrix *mats = RslTAnimTreeGetMatrixArray(tree);
		RslV3TransformPoints(&pos, &pos, 1, &mats[idx]);
		headSphere.Set(0.2f, CVector(pos.x, pos.y, pos.z + 0.1f), 0, PEDPIECE_HEAD);
		if (CCollision::ProcessLineSphere(shootLine, headSphere, *point, radius)) {
			*victim = veh->pDriver;
			found = true;
		}
	}

	for (uint16 i = 0; i < ARRAY_SIZE(veh->pPassengers); i++) {
		if (veh->pPassengers[i] && veh->pPassengers[i]->bCanBeShotInVehicle) {
			CVector pos(0.0f, 0.0f, 0.0f);
			RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup((RslElementGroup *)veh->pPassengers[i]->m_rslObject);
			int32 idx = RslTAnimIDGetIndex(tree, veh->pPassengers[i]->m_pFrames[PED_HEAD]->nodeID);
			RslMatrix *mats = RslTAnimTreeGetMatrixArray(tree);
			RslV3TransformPoints(&pos, &pos, 1, &mats[idx]);
			headSphere.Set(0.2f, CVector(pos.x, pos.y, pos.z + 0.1f), 0, PEDPIECE_HEAD);
			if (CCollision::ProcessLineSphere(shootLine, headSphere, *point, radius)) {
				*victim = veh->pPassengers[i];
				found = true;
			}
		}
	}

	if (veh->m_vehType == VEHICLE_TYPE_CAR && DotProduct(target - source, veh->GetForward()) < 0.0f &&
		DotProduct(target - source, veh->GetUp()) <= 0.0f) {
		CColModel *colModel = veh->GetColModel();
		if (colModel->numTriangles > 0) {
			CMatrix invVehMat = Invert(veh->GetMatrix(), invVehMat);
			shootLine.p0 = invVehMat * shootLine.p0;
			shootLine.p1 = invVehMat * shootLine.p1;
			CCollision::CalculateTrianglePlanes(colModel);
			bool passesGlass = false;
			if (colModel->numTriangles != 0) {
				for (int16 i = 0; i < colModel->numTriangles; i++) {
					if (colModel->triangles[i].surface == SURFACE_GLASS &&
						CCollision::TestLineTriangle(
							shootLine, colModel->vertices, colModel->triangles[i], colModel->trianglePlanes[i])) {
						passesGlass = true;
						break;
					}
				}
			}
			if (passesGlass) {
				CAutomobile *car = (CAutomobile *)veh;
				if (car->Damage.ProgressPanelDamage((ePanels)4)) {
					if (car->Damage.GetPanelStatus((ePanels)4) == PANEL_STATUS_SMASHED2)
						car->Damage.ProgressPanelDamage((ePanels)4);
					car->SetPanelDamage(CAR_WINDSCREEN, (ePanels)4, true);
					DMAudio.PlayOneShot(veh->m_audioEntityId, SOUND_CAR_WINDSHIELD_CRACK, 0.0f);
				}
			}
		}
	}

	if (!found) {
		*victim = veh;
		*point = origPoint;
	}
}

bool
CPed::IsPedDoingDriveByShooting()
{
	if (this == FindPlayerPed() && GetWeapon()->m_eWeaponType == WEAPONTYPE_UZI) {
		if (TheCamera.Cams[TheCamera.ActiveCam].LookingLeft || TheCamera.Cams[TheCamera.ActiveCam].LookingRight)
			return true;
	}
	return false;
}

bool
CWeapon::ProcessLineOfSight(CVector const &point1, CVector const &point2, CColPoint &point, CEntity *&entity,
	eWeaponType type, CEntity *shooter, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
	bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects, bool unk)
{
	return CWorld::ProcessLineOfSight(point1, point2, point, entity, checkBuildings, checkVehicles, checkPeds,
		checkObjects, checkDummies, false, ignoreSomeObjects, true, unk);
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
float fReloadAnimSampleFraction[5] = { 0.5f, 0.7f, 0.75f, 0.75f, 0.7f }; // 0x3939F8
int32 CWeaponInfo::ms_aMaxAmmoForWeapon[37] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }; // 0x39A6C0
uint16 CWeaponInfo::ms_aReloadSampleTime[38] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 250, 250, 150, 650,
	150, 400, 400, 400, 400, 400, 250, 423, 423, 400, 0, 300, 300, 0, 0, 0, 0 }; // 0x39A758
bool CWeapon::bPhotographHasBeenTaken; // 0x3D9CFC
