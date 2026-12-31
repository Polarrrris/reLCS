// CShotInfo: the flame thrower's area of effect (0x14EA18-0x14F2B8)
#include "types.h"
#include "ped.h"
#include "shotinfo.h"
#include "weapon.h"
#include "world.h"
#include "general.h"
#include "timer.h"
#include "fire.h"

#define ARRAY_SIZE(array) (int32)(sizeof(array) / sizeof(array[0]))

CShotInfo gaShotInfo[NUMSHOTINFOS];
float CShotInfo::ms_afRandTable[20];

void
CShotInfo::Initialise()
{
	debug("Initialising CShotInfo...\n");
	for (int i = 0; i < ARRAY_SIZE(gaShotInfo); i++) {
		gaShotInfo[i].m_inUse = false;
		gaShotInfo[i].m_weapon = WEAPONTYPE_COLT45;
		gaShotInfo[i].m_startPos = CVector(0.0f, 0.0f, 0.0f);
		gaShotInfo[i].m_areaAffected = CVector(0.0f, 0.0f, 0.0f);
		gaShotInfo[i].m_radius = 1.0f;
		gaShotInfo[i].m_sourceEntity = nil;
		gaShotInfo[i].m_timeout = 0;
	}

	float nextVal = -0.05f;
	for (int i = 0; i < ARRAY_SIZE(ms_afRandTable); i++) {
		ms_afRandTable[i] = nextVal;
		nextVal += 0.005f;
	}
	debug("CShotInfo ready\n");
}

bool
CShotInfo::AddShot(CEntity *sourceEntity, eWeaponType weapon, CVector startPos, CVector endPos)
{
	int slot = 0;
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(weapon);
	for (slot = 0; gaShotInfo[slot].m_inUse && slot < ARRAY_SIZE(gaShotInfo); slot++)
		;
	if (slot == ARRAY_SIZE(gaShotInfo))
		return false;

	gaShotInfo[slot].m_inUse = true;
	gaShotInfo[slot].m_weapon = weapon;
	gaShotInfo[slot].m_startPos = startPos;
	gaShotInfo[slot].m_areaAffected = endPos - startPos;
	gaShotInfo[slot].m_radius = weaponInfo->m_fRadius;

	if (weaponInfo->m_fSpread != 0.0f) {
		gaShotInfo[slot].m_areaAffected.x +=
			ms_afRandTable[CGeneral::GetRandomNumber() % ARRAY_SIZE(ms_afRandTable)] * weaponInfo->m_fSpread;
		gaShotInfo[slot].m_areaAffected.y +=
			ms_afRandTable[CGeneral::GetRandomNumber() % ARRAY_SIZE(ms_afRandTable)] * weaponInfo->m_fSpread;
		gaShotInfo[slot].m_areaAffected.z += ms_afRandTable[CGeneral::GetRandomNumber() % ARRAY_SIZE(ms_afRandTable)];
	}
	gaShotInfo[slot].m_areaAffected.Normalise();
	if (weaponInfo->m_Flags & WEAPONFLAG_RAND_SPEED)
		gaShotInfo[slot].m_areaAffected *=
			weaponInfo->m_fSpeed + ms_afRandTable[CGeneral::GetRandomNumber() % ARRAY_SIZE(ms_afRandTable)];
	else
		gaShotInfo[slot].m_areaAffected *= weaponInfo->m_fSpeed;

	gaShotInfo[slot].m_sourceEntity = sourceEntity;
	float lifespan = weaponInfo->m_fLifespan;
	gaShotInfo[slot].m_timeout = (int32)(CTimer::GetTimeInMilliseconds() + lifespan);
	return true;
}

void
CShotInfo::Update()
{
	for (int slot = 0; slot < ARRAY_SIZE(gaShotInfo); slot++) {
		if (gaShotInfo[slot].m_sourceEntity && gaShotInfo[slot].m_sourceEntity->GetType() == ENTITY_TYPE_PED &&
			!((CPed *)gaShotInfo[slot].m_sourceEntity)->IsPointerValid())
			gaShotInfo[slot].m_sourceEntity = nil;

		CShotInfo &shot = gaShotInfo[slot];
		if (!shot.m_inUse)
			continue;

		uint32 flags = CWeaponInfo::GetWeaponInfo(shot.m_weapon)->m_Flags;
		if (CTimer::GetTimeInMilliseconds() > shot.m_timeout)
			shot.m_inUse = false;

		if (flags & WEAPONFLAG_SLOWS_DOWN)
			shot.m_areaAffected *= powf(0.96f, CTimer::GetTimeStep());

		if (flags & WEAPONFLAG_EXPANDS)
			shot.m_radius += CTimer::GetTimeStep() * 0.075f;

		shot.m_startPos += CTimer::GetTimeStep() * shot.m_areaAffected;
		if (shot.m_sourceEntity) {
			float radius = shot.m_radius;
			if (radius < 1.0f)
				radius = 1.0f;

			for (int i = 0; i < ((CPed *)shot.m_sourceEntity)->m_numNearPeds; i++) {
				CPed *nearPed = ((CPed *)shot.m_sourceEntity)->m_nearPeds[i];
				if (nearPed->IsPointerValid()) {
					CVector dist;
					dist = nearPed->GetPosition() - shot.m_startPos;
					if (nearPed->IsPedInControl() && dist.MagnitudeSqr() < radius && nearPed->bFireProof == 0) {
						if (!nearPed->IsPlayer()) {
							nearPed->SetFindPathAndFlee(shot.m_sourceEntity, 10000);
							nearPed->SetMoveState(PEDMOVE_SPRINT);
						}
						gFireManager.StartFire(nearPed, shot.m_sourceEntity, 0.8f, true, true);
					}
				}
			}
		}
		if (!((slot + CTimer::GetFrameCounter()) & 3)) {
			CWorld::SetCarsOnFire(shot.m_startPos.x, shot.m_startPos.y, shot.m_startPos.z, 2.0f, shot.m_sourceEntity);
			CWorld::CheckObjectsEffectedByFire(
				shot.m_startPos.x, shot.m_startPos.y, shot.m_startPos.z, 2.0f, shot.m_sourceEntity);
		}
	}
}
