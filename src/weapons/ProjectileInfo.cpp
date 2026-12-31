// CProjectileInfo (0x1519F8-0x153068)
#include "illegalcopy.h"
#include "types.h"
#include "ped.h"
#include "vehicle.h"
#include "projectileinfo.h"
#include "projectile.h"
#include "weapon.h"
#include "explosion.h"
#include "particle.h"
#include "world.h"
#include "general.h"
#include "timer.h"
#include "camera.h"
#include "modelindices.h"
#include "heli.h"
#include "plane.h"

#define ARRAY_SIZE(array) (int32)(sizeof(array) / sizeof(array[0]))
#define PROJECTILE_BOUNDARY 1990.0f

CProjectileInfo gaProjectileInfo[NUM_PROJECTILES];
CProjectile *CProjectileInfo::ms_apProjectile[NUM_PROJECTILES];

void
CProjectileInfo::Initialise()
{
	debug("Initialising CProjectileInfo...\n");
	for (int i = 0; i < ARRAY_SIZE(gaProjectileInfo); i++) {
		ms_apProjectile[i] = nil;
		gaProjectileInfo[i].m_eWeaponType = WEAPONTYPE_GRENADE;
		gaProjectileInfo[i].m_pSource = nil;
		gaProjectileInfo[i].m_nExplosionTime = 0;
		gaProjectileInfo[i].m_bInUse = false;
	}
	debug("CProjectileInfo ready\n");
}

void
CProjectileInfo::Shutdown() // only its strings are left in the original
{
	debug("Shutting down CProjectileInfo...\n");
	debug("CProjectileInfo shut down\n");
}

CProjectileInfo *
CProjectileInfo::GetProjectileInfo(int32 id)
{
	return &gaProjectileInfo[id];
}

bool
CProjectileInfo::AddProjectile(CEntity *entity, eWeaponType weapon, CVector pos, float speed, bool unk)
{
	uint8 SpecialCollisionResponseCase = COLLRESPONSE_NONE;
	bool gravity = true;
	CMatrix matrix;
	float elasticity = 0.75f;
	CPed *ped = (CPed *)entity;
	uint32 time;
	float scale;
	float offY = 0.0f, offZ = 0.0f; // names ours
	float angle; // stays undefined for a grenade that no ped throws
	CVector velocity;

	switch (weapon) {
	case WEAPONTYPE_TEARGAS: {
		time = CTimer::GetTimeInMilliseconds() + 20000;
		offY = 0.0f;
		offZ = 0.0f;
		if (speed == 0.0f)
			scale = 0.0f;
		else
			scale = speed * 0.22f + 0.15f;
		if (entity->GetType() == ENTITY_TYPE_PED)
			angle = ped->GetHeading();
		matrix.SetTranslate(0.0f, offY, offZ);
		matrix.RotateZ(angle);
		matrix.Translate(pos);
		SpecialCollisionResponseCase = COLLRESPONSE_UNKNOWN5;
		velocity = CVector(scale * -Sin(angle), scale * Cos(angle), (speed * 0.4f + 0.4f) * scale);
		elasticity = 0.5f;
		break;
	}
	case WEAPONTYPE_GRENADE:
	case WEAPONTYPE_DETONATOR_GRENADE: {
		time = CTimer::GetTimeInMilliseconds() + 2100;
		offY = 0.0f;
		offZ = 0.0f;
		if (speed == 0.0f)
			scale = 0.0f;
		else
			scale = speed * 0.22f + 0.15f;
		if (entity->GetType() == ENTITY_TYPE_PED)
			angle = ped->GetHeading();
		matrix.SetTranslate(0.0f, offY, offZ);
		matrix.RotateZ(angle);
		matrix.Translate(pos);
		SpecialCollisionResponseCase = COLLRESPONSE_UNKNOWN5;
		velocity = CVector(scale * -Sin(angle), scale * Cos(angle), (speed * 0.4f + 0.4f) * scale);
		elasticity = 0.5f;
		break;
	}
	case WEAPONTYPE_MOLOTOV: {
		time = CTimer::GetTimeInMilliseconds() + 2000;
		offY = 0.0f;
		offZ = 0.0f;
		scale = speed * 0.22f + 0.15f;
		if (scale < 0.2f)
			scale = 0.2f;
		angle = ped->GetHeading();
		matrix.SetTranslate(0.0f, offY, offZ);
		matrix.RotateZ(angle);
		matrix.Translate(pos);
		velocity = CVector(scale * -Sin(angle), scale * Cos(angle), (speed * 0.2f + 0.4f) * scale);
		break;
	}
	case WEAPONTYPE_ROCKET: {
		scale = 0.35f;
		time = CTimer::GetTimeInMilliseconds() + 2000;
		if (entity->GetModelIndex() == MI_HUNTER) {
			matrix = entity->GetMatrix();
			matrix.px = pos.x;
			matrix.py = pos.y;
			matrix.pz = pos.z;
			scale += MaxF(DotProduct(((CPhysical *)entity)->m_vecMoveSpeed, entity->GetForward()), 0.0f);
			scale += MaxF(DotProduct(((CPhysical *)entity)->m_vecMoveSpeed, entity->GetUp()), 0.0f);
		} else if (entity->GetType() == ENTITY_TYPE_PED && ped->IsPlayer()) {
			uint8 cam = TheCamera.ActiveCam;
			matrix.fx = TheCamera.Cams[cam].Front.x;
			matrix.ux = TheCamera.Cams[cam].Up.x;
			matrix.fy = TheCamera.Cams[cam].Front.y;
			matrix.uy = TheCamera.Cams[cam].Up.y;
			matrix.fz = TheCamera.Cams[cam].Front.z;
			matrix.uz = TheCamera.Cams[cam].Up.z;
			CVector right;
			right = CrossProduct(TheCamera.Cams[cam].Up, TheCamera.Cams[cam].Front);
			matrix.rx = right.x;
			matrix.ry = right.y;
			matrix.rz = right.z;
			matrix.px = pos.x;
			matrix.py = pos.y;
			matrix.pz = pos.z;
		} else {
			float ry = 0.0f;
			if (entity->GetType() == ENTITY_TYPE_PED && ped->m_pSeekTarget != nil) {
				offY = 1.0f;
				offZ = 1.0f;
				CVector target = ped->m_pSeekTarget->GetPosition();
				ry = CGeneral::GetRadianAngleBetweenPoints(1.0f, target.z, 1.0f, pos.z);
				scale = speed * 0.35f + 0.15f;
				angle = ped->GetHeading();
				matrix.SetTranslate(0.0f, offY, offZ);
				matrix.Rotate(0.0f, ry, angle);
				matrix.Translate(pos);
			} else
				matrix = entity->GetMatrix();
		}
		velocity = Multiply3x3(matrix, CVector(0.0f, scale, 0.0f));
		matrix.GetForward() = -matrix.GetForward();
		gravity = false;
		break;
	}
	default: Error("Undefined projectile type, AddProjectile, ProjectileInfo.cpp"); break;
	}

	if (CreateProjectile(weapon, entity, matrix, velocity, gravity, time, elasticity, SpecialCollisionResponseCase, unk,
			false, -1) == -1)
		return false;
	return true;
}

int8
CProjectileInfo::CreateProjectile(eWeaponType weapon, CEntity *source, CMatrix &matrix, CVector &velocity, bool gravity,
	uint32 time, float elasticity, uint8 SpecialCollisionResponseCase, bool unk, bool unk2, int32 playerId)
{
	int i = 0;
	while (gaProjectileInfo[i].m_bInUse && i < ARRAY_SIZE(gaProjectileInfo))
		i++;
	if (i == ARRAY_SIZE(gaProjectileInfo))
		return 0;

	switch (weapon) {
	case WEAPONTYPE_TEARGAS: ms_apProjectile[i] = new CProjectile(MI_TEARGAS); break;
	case WEAPONTYPE_GRENADE:
	case WEAPONTYPE_DETONATOR_GRENADE:
		ms_apProjectile[i] = new CProjectile(MI_GRENADE, false);
		ms_apProjectile[i]->m_fTurnMass = 10000.0f;
		break;
	case WEAPONTYPE_MOLOTOV: ms_apProjectile[i] = new CProjectile(MI_MOLOTOV); break;
	case WEAPONTYPE_ROCKET: ms_apProjectile[i] = new CProjectile(MI_MISSILE, unk2); break;
	default: break;
	}

	if (ms_apProjectile[i] == nil)
		return -1;

	gaProjectileInfo[i].m_eWeaponType = weapon;
	gaProjectileInfo[i].m_pSource = source;
	ms_apProjectile[i]->GetMatrix() = matrix;
	ms_apProjectile[i]->m_vecMoveSpeed = velocity;
	ms_apProjectile[i]->bAffectedByGravity = gravity;
	gaProjectileInfo[i].m_nExplosionTime = time;
	ms_apProjectile[i]->m_fElasticity = elasticity;
	ms_apProjectile[i]->m_nSpecialCollisionResponseCases = SpecialCollisionResponseCase;
	gaProjectileInfo[i].m_bInUse = true;
	gaProjectileInfo[i].unk_20 = unk;
	gaProjectileInfo[i].m_nPlayerId = playerId;
	CWorld::Add(ms_apProjectile[i]);

	gaProjectileInfo[i].m_vecPos = ms_apProjectile[i]->GetPosition();
	if (source && source->IsPed() && ((CPed *)source)->m_pCollidingEntity == nil)
		((CPed *)source)->m_pCollidingEntity = ms_apProjectile[i];
	return i;
}

void
CProjectileInfo::RemoveDetonatorProjectiles(int32 playerId)
{
	DebugPrintf("Removing projectiles for player %d\n", playerId);
	for (int i = 0; i < ARRAY_SIZE(ms_apProjectile); i++) {
		if (gaProjectileInfo[i].m_bInUse) {
			CProjectile *projectile = ms_apProjectile[i];
			if (gaProjectileInfo[i].m_eWeaponType == WEAPONTYPE_DETONATOR_GRENADE &&
				(playerId == -1 || gaProjectileInfo[i].m_nPlayerId == playerId)) {
				DebugPrintf("Removing projectile at %f %f\n", projectile->GetPosition().x, projectile->GetPosition().y);
				CExplosion::AddExplosion(nil, gaProjectileInfo[i].m_pSource, EXPLOSION_GRENADE,
					projectile->GetPosition(), 0, 1, true, false);
				gaProjectileInfo[i].m_bInUse = false;
				CWorld::Remove(projectile);
				delete projectile;
			}
		}
	}
}

void
CProjectileInfo::RemoveProjectile(CProjectileInfo *info, CProjectile *projectile)
{
	if (info->m_eWeaponType == WEAPONTYPE_GRENADE)
		CExplosion::AddExplosion(
			nil, info->m_pSource, EXPLOSION_GRENADE, projectile->GetPosition(), 0, 1, false, info->unk_20);
	else if (info->m_eWeaponType == WEAPONTYPE_MOLOTOV)
		CExplosion::AddExplosion(
			nil, info->m_pSource, EXPLOSION_MOLOTOV, projectile->GetPosition(), 0, 1, false, false);
	else if (info->m_eWeaponType == WEAPONTYPE_ROCKET) {
		if (info->m_pSource->GetType() == ENTITY_TYPE_VEHICLE)
			CExplosion::AddExplosion(nil, ((CVehicle *)info->m_pSource)->pDriver, EXPLOSION_ROCKET,
				projectile->GetPosition(), 0, 1, false, false);
		else if (!projectile->m_unk_1F0)
			CExplosion::AddExplosion(
				nil, info->m_pSource, EXPLOSION_ROCKET, projectile->GetPosition(), 0, 1, true, false);
	}
	info->m_bInUse = false;
	CWorld::Remove(projectile);
	delete projectile;
}

void
CProjectileInfo::RemoveNotAdd(CEntity *entity, eWeaponType weaponType, CVector pos)
{
	if (weaponType == WEAPONTYPE_GRENADE)
		CExplosion::AddExplosion(nil, entity, EXPLOSION_GRENADE, pos, 0, 1, false, false);
	else if (weaponType == WEAPONTYPE_MOLOTOV)
		CExplosion::AddExplosion(nil, entity, EXPLOSION_MOLOTOV, pos, 0, 1, false, false);
	else if (weaponType == WEAPONTYPE_ROCKET)
		CExplosion::AddExplosion(nil, entity, EXPLOSION_ROCKET, pos, 0, 1, false, false);
}

void
CProjectileInfo::Update()
{
	const float tearGasOffset = -0.0f;

	for (int i = 0; i < ARRAY_SIZE(gaProjectileInfo); i++) {
		CProjectileInfo *info = &gaProjectileInfo[i];
		CProjectile *projectile = ms_apProjectile[i];
		if (!info->m_bInUse)
			continue;

		if (info->m_pSource && info->m_pSource->GetType() == ENTITY_TYPE_PED &&
			!((CPed *)info->m_pSource)->IsPointerValid())
			info->m_pSource = nil;

		if (projectile) {
			if ((info->m_eWeaponType == WEAPONTYPE_GRENADE || info->m_eWeaponType == WEAPONTYPE_DETONATOR_GRENADE ||
					info->m_eWeaponType == WEAPONTYPE_TEARGAS) &&
				projectile->m_fElasticity > 0.1f && Abs(projectile->m_vecMoveSpeed.x) < 0.05f &&
				Abs(projectile->m_vecMoveSpeed.y) < 0.05f && Abs(projectile->m_vecMoveSpeed.z) < 0.05f)
				projectile->m_fElasticity = 0.03f;

			CVector nextPos = projectile->GetPosition() + CTimer::GetTimeStep() * projectile->m_vecMoveSpeed;
			if (nextPos.x <= -PROJECTILE_BOUNDARY || nextPos.x >= PROJECTILE_BOUNDARY ||
				nextPos.y <= -PROJECTILE_BOUNDARY || nextPos.y >= PROJECTILE_BOUNDARY) {
				// no explosion out there
				info->m_bInUse = false;
				CWorld::Remove(projectile);
				delete projectile;
				continue;
			}
			if (info->m_eWeaponType == WEAPONTYPE_TEARGAS &&
				CTimer::GetTimeInMilliseconds() > info->m_nExplosionTime - 19500) {
				CVector dir; // the size is read from dir.z (0.0) in the original
				dir.x = 0.2f;
				dir.y = tearGasOffset;
				dir.z = 0.0f;
				CParticle::AddParticle(PARTICLE_TEARGAS, projectile->GetPosition(), dir, nil, dir.z, 0, 0, 0, 0);
				dir.x = -0.2f;
				dir.y = tearGasOffset;
				dir.z = 0.0f;
				CParticle::AddParticle(PARTICLE_TEARGAS, projectile->GetPosition(), dir, nil, dir.z, 0, 0, 0, 0);
				dir.x = tearGasOffset;
				dir.y = tearGasOffset;
				dir.z = 0.0f;
				CParticle::AddParticle(PARTICLE_TEARGAS, projectile->GetPosition(), dir, nil, dir.z, 0, 0, 0, 0);
				if (CTimer::GetTimeInMilliseconds() & 0x200)
					CWorld::SetPedsChoking(projectile->GetPosition().x, projectile->GetPosition().y,
						projectile->GetPosition().z, 6.0f, info->m_pSource);
			}

			if (info->m_eWeaponType == WEAPONTYPE_ROCKET)
				CParticle::AddParticlesAlongLine(PARTICLE_ROCKET_SMOKE, info->m_vecPos, projectile->GetPosition(),
					CVector(0.0f, 0.0f, 0.0f), 0.7f, nil, 0.0f, 0, 0, 0, 3000);

			if (CTimer::GetTimeInMilliseconds() > info->m_nExplosionTime && info->m_nExplosionTime != 0) {
				if (info->m_eWeaponType == WEAPONTYPE_DETONATOR_GRENADE) {
					if (info->m_pSource->IsPed() && ((CPed *)info->m_pSource)->IsPlayer()) {
						CPed *ped = (CPed *)info->m_pSource;
						if (ped->m_weapons[ped->GetWeaponSlot(WEAPONTYPE_DETONATOR)].m_eWeaponType !=
								WEAPONTYPE_DETONATOR ||
							ped->m_weapons[ped->GetWeaponSlot(WEAPONTYPE_DETONATOR)].m_nAmmoTotal == 0)
							info->m_nExplosionTime = 0;
					}
				} else
					RemoveProjectile(info, projectile);
			} else if (info->m_eWeaponType == WEAPONTYPE_ROCKET) {
				CVector pos = projectile->GetPosition();
				CWorld::pIgnoreEntity = projectile;
				if (projectile->bHasCollided != 0 ||
					!CWorld::GetIsLineOfSightClear(info->m_vecPos, pos, true, true, true, true, false, false) ||
					CHeli::TestRocketCollision(&pos) || CPlane::TestRocketCollision(&pos))
					RemoveProjectile(info, projectile);
				CWorld::pIgnoreEntity = nil;
				PC_ONLY(if (info->m_bInUse))
				{
					//! @bug used after RemoveProjectile may have deleted it
					projectile->m_vecMoveSpeed.x *= 1.07f;
					projectile->m_vecMoveSpeed.y *= 1.07f;
					projectile->m_vecMoveSpeed.z *= 1.07f;
				}
			} else if (info->m_eWeaponType == WEAPONTYPE_MOLOTOV) {
				CVector pos = projectile->GetPosition();
				CWorld::pIgnoreEntity = projectile;
				if (info->m_pSource && (info->m_vecPos - info->m_pSource->GetPosition()).MagnitudeSqr() < 2.0f)
					; // still at the thrower
				else if (projectile->bHasCollided != 0 ||
					!CWorld::GetIsLineOfSightClear(info->m_vecPos, pos, true, true, true, true, false, false))
					RemoveProjectile(info, projectile);
				CWorld::pIgnoreEntity = nil;
			}
			PC_ONLY(if (info->m_bInUse))
			info->m_vecPos = projectile->GetPosition();
		} else
			info->m_bInUse = false;
	}
}

void
CProjectileInfo::RemoveAllProjectiles()
{
	for (int i = 0; i < ARRAY_SIZE(ms_apProjectile); i++) {
		CProjectile *projectile = ms_apProjectile[i];
		if (gaProjectileInfo[i].m_bInUse) {
			gaProjectileInfo[i].m_bInUse = false;
			CWorld::Remove(projectile);
			delete projectile;
		}
	}
}

bool
CProjectileInfo::RemoveIfThisIsAProjectile(CObject *object)
{
	for (int i = 0; i < ARRAY_SIZE(ms_apProjectile); i++) {
		if (PC_ONLY(gaProjectileInfo[i].m_bInUse &&) ms_apProjectile[i] ==
			object) { // (the pointer stays after an explosion, another object may be at the place)
			gaProjectileInfo[i].m_bInUse = false;
			CWorld::Remove(ms_apProjectile[i]);
			delete ms_apProjectile[i];
			ms_apProjectile[i] = nil;
			return true;
		}
	}
	return false;
}
