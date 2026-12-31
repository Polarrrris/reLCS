// CBulletInfo (0x302FC8-0x304068)
#include "types.h"
#include "ped.h"
#include "vehicle.h"
#include "object.h"
#include "bulletinfo.h"
#include "weapon.h"
#include "world.h"
#include "collision.h"
#include "animation.h"
#include "dmaudio.h"
#include "eventlist.h"
#include "fire.h"
#include "game.h"
#include "glass.h"
#include "heli.h"
#include "particle.h"
#include "pools.h"
#include "stats.h"
#include "timer.h"

#define BULLET_LIFETIME 1000
#define NUM_PED_BLOOD_PARTICLES 8
#define NUM_VEHICLE_SPARKS 16
#define NUM_TYRE_POP_SMOKES 4
#define NUM_OTHER_SPARKS 8
#define BULLET_HIT_FORCE 7.5f
#define BULLET_BOUNDARY 2000.0f

// inlined in the original, though PlayOneShotScriptObject does the same
#define PLAY_SCRIPT_SOUND(id) \
	{ \
		pAudio = new cAudioScriptObject; \
		pAudio->Posn = pHitEntity->GetPosition(); \
		pAudio->AudioId = id; \
		pAudio->AudioEntity = AEHANDLE_NONE; \
		DMAudio.CreateOneShotScriptObject(pAudio); \
	}

CBulletInfo gaBulletInfo[CBulletInfo::NUM_BULLETS];
bool bPlayerSniperBullet = false;
CVector PlayerSniperBulletStart;
CVector PlayerSniperBulletEnd;

void
CBulletInfo::Initialise()
{
	debug("Initialising CBulletInfo...\n");
	for (int i = 0; i < NUM_BULLETS; i++) {
		gaBulletInfo[i].m_bInUse = false;
		gaBulletInfo[i].m_eWeaponType = WEAPONTYPE_COLT45;
		gaBulletInfo[i].m_fTimer = 0.0f;
		gaBulletInfo[i].m_pSource = nil;
	}
	debug("CBulletInfo ready\n");
}

void
CBulletInfo::Shutdown() // only its strings are left in the original
{
	debug("Shutting down CBulletInfo...\n");
	debug("CBulletInfo shut down\n");
}

// quadDamage: four times the damage, at most 255
bool
CBulletInfo::AddBullet(CEntity *pSource, eWeaponType type, CVector vecPosition, CVector vecSpeed, bool quadDamage)
{
	int i;
	for (i = 0; gaBulletInfo[i].m_bInUse && i < NUM_BULLETS; i++)
		;
	if (i == NUM_BULLETS)
		return false;
	gaBulletInfo[i].m_pSource = pSource;
	gaBulletInfo[i].m_eWeaponType = type;
	CWeaponInfo *info = CWeaponInfo::GetWeaponInfo(type);
	int32 damage;
	if (!quadDamage)
		damage = info->m_nDamage;
	else
		damage = MinV(255, info->m_nDamage * 4);
	gaBulletInfo[i].m_nDamage = damage;
	gaBulletInfo[i].m_vecPosition = vecPosition;
	gaBulletInfo[i].m_vecSpeed = vecSpeed;
	gaBulletInfo[i].m_fTimer = (int32)(CTimer::GetTimeInMilliseconds() + BULLET_LIFETIME);
	gaBulletInfo[i].m_bInUse = true;
	return true;
}

void
CBulletInfo::Update()
{
	bPlayerSniperBullet = false;
	CColPoint point;
	bool checkHit = true; //! MAYBE: never changed; the original compares 1 with 1 here, name ours
	for (int i = 0; i < NUM_BULLETS; i++) {
		CBulletInfo *pBullet = &gaBulletInfo[i];
		if (pBullet->m_pSource && pBullet->m_pSource->GetType() == ENTITY_TYPE_PED &&
			!((CPed *)pBullet->m_pSource)->IsPointerValid())
			pBullet->m_pSource = nil;
		if (!pBullet->m_bInUse)
			continue;
		if (CTimer::GetTimeInMilliseconds() > pBullet->m_fTimer)
			pBullet->m_bInUse = false;

		CVector vecOldPos = pBullet->m_vecPosition;
		CVector vecNewPos;
		vecNewPos = pBullet->m_vecPosition + CTimer::GetTimeStep() * 0.5f * pBullet->m_vecSpeed;
		if (vecNewPos.x <= -BULLET_BOUNDARY || vecNewPos.x >= BULLET_BOUNDARY || vecNewPos.y <= -BULLET_BOUNDARY ||
			vecNewPos.y >= BULLET_BOUNDARY) {
			pBullet->m_bInUse = false;
			continue;
		}
		CWorld::bIncludeDeadPeds = true;
		CWorld::bIncludeCarTyres = true;
		CWorld::bIncludeBikers = true;
		CWorld::pIgnoreEntity = pBullet->m_pSource;
		CEntity *pHitEntity;
		if (CWorld::ProcessLineOfSight(
				vecOldPos, vecNewPos, point, pHitEntity, true, true, true, true, true, false, false, true, false)) {
			CWeapon::CheckForShootingVehicleOccupant(&pHitEntity, &point, pBullet->m_eWeaponType, vecOldPos, vecNewPos);
			if (pHitEntity->IsPed()) {
				CPed *pPed = (CPed *)pHitEntity;
				if (pPed->GetPedState() != PED_DIE && pPed->GetPedState() != PED_DEAD && pPed != pBullet->m_pSource) {
					if (pPed->IsPedInControl() && pPed->bIsDucking == 0) {
						pPed->ClearAttackByRemovingAnim();
						if (!CAnimManager::IsAnimPlaying(
								(RslElementGroup *)pPed->m_rslObject, ANIM_STD_HITBYGUN_FRONT)) {
							CAnimBlendAssociation *pAnim = CAnimManager::AddAnimation(
								(RslElementGroup *)pPed->m_rslObject, ASSOCGRP_STD, ANIM_STD_HITBYGUN_FRONT);
							pAnim->blendAmount = 0.0f;
							pAnim->blendDelta = 8.0f;
						}
					}
					CVector2D dist = pPed->GetPosition() - point.GetPoint();
					int32 dir = pPed->GetLocalDirection(dist);
					pPed->InflictDamage(pBullet->m_pSource, pBullet->m_eWeaponType, pBullet->m_nDamage,
						(ePedPieceTypes)point.GetPieceB(), dir);
					if (pPed->m_nPedType == PEDTYPE_COP)
						CEventList::RegisterEvent(
							EVENT_SHOOT_COP, EVENT_ENTITY_PED, pHitEntity, (CPed *)pBullet->m_pSource, 1000);
					else
						CEventList::RegisterEvent(
							EVENT_SHOOT_PED, EVENT_ENTITY_PED, pHitEntity, (CPed *)pBullet->m_pSource, 1000);
					pBullet->m_bInUse = false;
					vecNewPos = point.GetPoint();
				}
				if (CGame::nastyGame || pPed->GetPedState() != PED_DEAD) {
					CVector vecParticleDirection = (point.GetPoint() - pPed->GetPosition()) * 0.01f;
					vecParticleDirection.z = 0.01f;
					if (pPed->GetIsOnScreen()) {
						for (uint8 j = 0; j < NUM_PED_BLOOD_PARTICLES; j++)
							CParticle::AddParticle(PARTICLE_BLOOD_SMALL, point.GetPoint() + CVector(0.0f, 0.0f, 0.0f),
								vecParticleDirection);
					}
					if (pPed->GetPedState() == PED_DEAD) {
						CAnimBlendAssociation *pAnim;
						if (RslAnimBlendElementGroupGetFirstAssociation(
								(RslElementGroup *)pPed->m_rslObject, ASSOC_FRONTAL))
							pAnim = CAnimManager::BlendAnimation(
								(RslElementGroup *)pPed->m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_FLOOR_FRONT, 8.0f);
						else
							pAnim = CAnimManager::BlendAnimation(
								(RslElementGroup *)pPed->m_rslObject, ASSOCGRP_STD, ANIM_STD_HIT_FLOOR, 8.0f);
						if (pAnim) {
							pAnim->SetCurrentTime(0.0f);
							pAnim->flags |= ASSOC_RUNNING;
							pAnim->flags &= ~ASSOC_FADEOUTWHENDONE;
						}
					}
					pBullet->m_bInUse = false;
					vecNewPos = point.GetPoint();
				}
			} else if (pHitEntity->IsVehicle()) {
				if (!pBullet->m_pSource || !pBullet->m_pSource->IsPed() ||
					((CPed *)pBullet->m_pSource)->m_attachedTo != pHitEntity) {
					if (point.GetPieceB() >= CAR_PIECE_WHEEL_LF && point.GetPieceB() <= CAR_PIECE_WHEEL_RR) {
						((CVehicle *)pHitEntity)->BurstTyre(point.GetPieceB(), true);
						for (uint8 j = 0; j < NUM_TYRE_POP_SMOKES; j++)
							CParticle::AddParticle(
								PARTICLE_BULLETHIT_SMOKE, point.GetPoint(), point.GetNormal() * 0.05f);
					} else {
						((CVehicle *)pHitEntity)
							->InflictDamage(pBullet->m_pSource, pBullet->m_eWeaponType, pBullet->m_nDamage,
								CVector(0.0f, 0.0f, 0.0f));
						if (pBullet->m_eWeaponType == WEAPONTYPE_FLAMETHROWER)
							gFireManager.StartFire(pHitEntity, pBullet->m_pSource, 0.8f, true, true);
						else {
							for (uint8 j = 0; j < NUM_VEHICLE_SPARKS; j++)
								CParticle::AddParticle(PARTICLE_SPARK, point.GetPoint(), point.GetNormal() * 0.05f);
						}
					}
				}
			} else {
				for (uint32 j = 0; j < NUM_OTHER_SPARKS; j++)
					CParticle::AddParticle(PARTICLE_SPARK, point.GetPoint(), point.GetNormal() * 0.05f);
				CEntity *source = pBullet->m_pSource;
				if (!source || !source->IsPed() || ((CPed *)source)->m_attachedTo != pHitEntity) {
					if (pHitEntity->IsObject()) {
						CObject *pHitObject = (CObject *)pHitEntity;
						if (pHitObject->bInfiniteMass == 0 && pHitObject->m_fCollisionDamageMultiplier < 99.9f) {
							if (pHitObject->GetIsStatic() && pHitObject->m_fUprootLimit <= 0.0f) {
								pHitObject->SetIsStatic(false);
								pHitObject->AddToMovingList();
							}
							if (!pHitObject->GetIsStatic()) {
								CVector moveForce = point.GetNormal() * -BULLET_HIT_FORCE;
								pHitObject->ApplyMoveForce(moveForce.x, moveForce.y, moveForce.z);
							}
							pHitObject->m_nLastWeaponToDamage = pBullet->m_eWeaponType;
						} else if (pHitObject->m_nCollisionDamageEffect >= DAMAGE_EFFECT_SMASH_COMPLETELY) {
							pHitObject->ObjectDamage(50.0f, nil);
							pHitObject->m_nLastWeaponToDamage = pBullet->m_eWeaponType;
						}
					}
				}
			}
			if ((pBullet->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE || pBullet->m_eWeaponType == WEAPONTYPE_LASERSCOPE) &&
				checkHit == true) {
				CPed *player = FindPlayerPed();
				cAudioScriptObject *pAudio;
				switch (pHitEntity->GetType()) {
				case ENTITY_TYPE_BUILDING: PLAY_SCRIPT_SOUND(SCRIPT_SOUND_BULLET_HIT_GROUND_1) break;
				case ENTITY_TYPE_VEHICLE:
					if (pBullet->m_pSource == player)
						CStats::BulletsThatHit++;
					DMAudio.PlayOneShot(((CVehicle *)pHitEntity)->m_audioEntityId, SOUND_WEAPON_HIT_VEHICLE, 1.0f);
					break;
				case ENTITY_TYPE_PED:
					if (pBullet->m_pSource == player)
						CStats::BulletsThatHit++;
					DMAudio.PlayOneShot(((CPed *)pHitEntity)->m_audioEntityId, SOUND_WEAPON_HIT_PED, 1.0f);
					((CPed *)pHitEntity)->Say(SOUND_PED_BULLET_HIT); // SOUND_PED_BULLET_HIT
					break;
				case ENTITY_TYPE_OBJECT:
					if (pBullet->m_pSource == player)
						CStats::BulletsThatHit++;
					PLAY_SCRIPT_SOUND(SCRIPT_SOUND_BULLET_HIT_GROUND_2)
					break;
				case ENTITY_TYPE_DUMMY: PLAY_SCRIPT_SOUND(SCRIPT_SOUND_BULLET_HIT_GROUND_3) break;
				}
			}
			CGlass::WasGlassHitByBullet(pHitEntity, point.GetPoint());
			CWeapon::BlowUpExplosiveThings(pHitEntity);
		}
		CWorld::bIncludeDeadPeds = false;
		CWorld::bIncludeCarTyres = false;
		CWorld::bIncludeBikers = false;
		CWorld::pIgnoreEntity = nil;
		if (pBullet->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE || pBullet->m_eWeaponType == WEAPONTYPE_LASERSCOPE) {
			bPlayerSniperBullet = true;
			PlayerSniperBulletStart = pBullet->m_vecPosition;
			PlayerSniperBulletEnd = vecNewPos;
			CHeli::TestSniperCollision(&PlayerSniperBulletStart, &PlayerSniperBulletEnd);
		}
		pBullet->m_vecPosition = vecNewPos;
	}
}

bool
CBulletInfo::TestForSniperBullet(float x1, float x2, float y1, float y2, float z1, float z2)
{
	if (bPlayerSniperBullet) {
		float minP = 0.0f;
		float maxP = 1.0f;

		float minX = Min(PlayerSniperBulletStart.x, PlayerSniperBulletEnd.x);
		float maxX = Max(PlayerSniperBulletStart.x, PlayerSniperBulletEnd.x);
		if (minX < x2 || maxX > x1) {
			if (minX < x1)
				minP = Max(minP, (x1 - minX) / (maxX - minX));
			if (maxX > x2)
				maxP = Min(maxP, (maxX - x2) / (maxX - minX));

			float minY = Min(PlayerSniperBulletStart.y, PlayerSniperBulletEnd.y);
			float maxY = Max(PlayerSniperBulletStart.y, PlayerSniperBulletEnd.y);
			if (minY < y2 || maxY > y1) { //! @bug no else here
				if (minY < y1)
					minP = Max(minP, (y1 - minY) / (maxY - minY));
				if (maxY > y2)
					maxP = Min(maxP, (maxY - y2) / (maxY - minY));
			}

			float minZ = Min(PlayerSniperBulletStart.z, PlayerSniperBulletEnd.z);
			float maxZ = Max(PlayerSniperBulletStart.z, PlayerSniperBulletEnd.z);
			if (minZ < z2 || maxZ > z1) {
				if (minZ < z1)
					minP = Max(minP, (z1 - minZ) / (maxZ - minZ));
				if (maxZ > z2)
					maxP = Min(maxP, (maxZ - z2) / (maxZ - minZ));
				if (minP <= maxP)
					return true;
			}
		}
	}
	return false;
}
