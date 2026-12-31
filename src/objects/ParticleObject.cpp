// CParticleObject and CAudioHydrant (0x1f8ae8-0x1fbe78)
#include "types.h"
#include "particleobject.h"
#include "camera.h"
#include "timer.h"
#include "general.h"
#include "game.h"
#include "dmaudio.h"
#include "effects.h"

CParticleObject *CParticleObject::pCloseListHead = nil;
CParticleObject *CParticleObject::pFarListHead = nil;
CParticleObject *CParticleObject::pUnusedListHead = nil;
CParticleObject gPObjectArray[MAX_PARTICLEOBJECTS];
CAudioHydrant List[MAX_AUDIOHYDRANTS];

bool
CAudioHydrant::Add(CParticleObject *particleobject)
{
	for (int32 i = 0; i < MAX_AUDIOHYDRANTS; i++) {
		if (List[i].AudioEntity == AEHANDLE_NONE) {
			List[i].AudioEntity = DMAudio.CreateEntity(AUDIOTYPE_FIREHYDRANT, particleobject);
			if (List[i].AudioEntity < 0)
				return false;
			DMAudio.SetEntityStatus(List[i].AudioEntity, true);
			List[i].pParticleObject = particleobject;
			return true;
		}
	}
	return false;
}

void
CAudioHydrant::Remove(CParticleObject *particleobject)
{
	for (int32 i = 0; i < MAX_AUDIOHYDRANTS; i++) {
		if (List[i].pParticleObject == particleobject) {
			DMAudio.DestroyEntity(List[i].AudioEntity);
			List[i].AudioEntity = AEHANDLE_NONE;
			List[i].pParticleObject = nil;
		}
	}
}

void
CEntity::AddSteamsFromGround(CVector *unused)
{
	int i;
	CBaseModelInfo *mi = CModelInfo::GetModelInfo(GetModelIndex());
	for (i = 0; i < mi->m_num2dEffects; i++) {
		C2dEffect *effect = mi->Get2dEffect(i);
		if (effect->type != EFFECT_PARTICLE)
			continue;
		CVector pos = *this * effect->pos;
		CVector dir(effect->particle.dir);
		switch (effect->particle.particleType) {
		case 0: CParticleObject::AddObject(POBJECT_PAVEMENT_STEAM, pos, dir, effect->particle.scale, false); break;
		case 1: CParticleObject::AddObject(POBJECT_WALL_STEAM, pos, dir, effect->particle.scale, false); break;
		case 4: CParticleObject::AddObject(POBJECT_DARK_SMOKE, pos, dir, effect->particle.scale, false); break;
		case 2: CParticleObject::AddObject(POBJECT_DRY_ICE, pos, effect->particle.scale, false); break;
		case 3: CParticleObject::AddObject(POBJECT_SMALL_FIRE, pos, dir, effect->particle.scale, false); break;
		case 5: CParticleObject::AddObject(POBJECT_WATER_FOUNTAIN_VERT, pos, dir, effect->particle.scale, false); break;
		case 6:
			CParticleObject::AddObject(POBJECT_WATER_FOUNTAIN_HORIZ, pos, dir, effect->particle.scale, false);
			break;
		}
	}
}

CParticleObject::CParticleObject()
{
	m_nFrameCounter = 0;
	m_nState = POBJECTSTATE_INITIALISED;
	m_pNext = nil;
	m_pPrev = nil;
	m_nRemoveTimer = 0;
}

void
CParticleObject::Initialise()
{
	pCloseListHead = nil;
	pFarListHead = nil;
	pUnusedListHead = &gPObjectArray[0];
	for (int32 i = 0; i < MAX_PARTICLEOBJECTS; i++) {
		if (i == 0)
			gPObjectArray[i].m_pPrev = nil;
		else
			gPObjectArray[i].m_pPrev = &gPObjectArray[i - 1];
		if (i == MAX_PARTICLEOBJECTS - 1)
			gPObjectArray[i].m_pNext = nil;
		else
			gPObjectArray[i].m_pNext = &gPObjectArray[i + 1];
		gPObjectArray[i].m_nState = POBJECTSTATE_FREE;
	}
}

CParticleObject *
CParticleObject::AddObject(uint16 type, const CVector &pos, uint8 remove)
{
	RslRGBA color = { 0, 0, 0, 0 };
	return AddObject(type, pos, CVector(0.0f, 0.0f, 0.0f), 0.0f, 0, color, remove);
}

CParticleObject *
CParticleObject::AddObject(uint16 type, const CVector &pos, float size, uint8 remove)
{
	RslRGBA color = { 0, 0, 0, 0 };
	return AddObject(type, pos, CVector(0.0f, 0.0f, 0.0f), size, 0, color, remove);
}

CParticleObject *
CParticleObject::AddObject(uint16 type, const CVector &pos, const CVector &target, float size, uint8 remove)
{
	RslRGBA color = { 0, 0, 0, 0 };
	return AddObject(type, pos, target, size, 0, color, remove);
}

CParticleObject *
CParticleObject::AddObject(uint16 type, CVector const &pos, CVector const &target, float size, uint32 lifeTime,
	RslRGBA const &color, uint8 remove)
{
	CParticleObject *pobj = pUnusedListHead;

	if (pobj == nil) {
		debug("Error: No particle objects available!\n");
		return nil;
	}

	MoveToList(&pUnusedListHead, &pCloseListHead, pobj);

	pobj->m_nState = POBJECTSTATE_UPDATE_CLOSE;
	pobj->m_Type = (eParticleObjectType)type;

	pobj->SetTranslateOnly(pos);
	pobj->m_vecTarget = target;

	pobj->m_nNumEffectCycles = 1;
	pobj->m_nSkipFrames = 1;
	pobj->m_nCreationChance = 0;
	pobj->m_nFrameCounter = 0;

	pobj->m_bRemove = remove;

	pobj->m_pParticle = nil;

	if (lifeTime != 0)
		pobj->m_nRemoveTimer = CTimer::GetTimeInMilliseconds() + lifeTime;
	else
		pobj->m_nRemoveTimer = 0;

	if (color.a != 0)
		pobj->m_Color = color;
	else
		pobj->m_Color.a = 0;

	pobj->m_fSize = size;
	pobj->m_fRandVal = 0.0f;

	switch (type) {
	case POBJECT_PAVEMENT_STEAM: {
		pobj->m_ParticleType = PARTICLE_STEAM_NY;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 3;
		pobj->m_nCreationChance = 8;
		break;
	}

	case POBJECT_PAVEMENT_STEAM_SLOWMOTION: {
		pobj->m_ParticleType = PARTICLE_STEAM_NY_SLOWMOTION;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 1;
		pobj->m_nCreationChance = 8;
		break;
	}

	case POBJECT_WALL_STEAM: {
		pobj->m_ParticleType = PARTICLE_STEAM_NY;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 3;
		pobj->m_nCreationChance = 8;
		break;
	}

	case POBJECT_WALL_STEAM_SLOWMOTION: {
		pobj->m_ParticleType = PARTICLE_STEAM_NY_SLOWMOTION;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 1;
		pobj->m_nCreationChance = 8;
		break;
	}

	case POBJECT_DARK_SMOKE: {
		pobj->m_ParticleType = PARTICLE_STEAM_NY;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 3;
		pobj->m_nCreationChance = 8;
		{
			RslRGBA c = { 16, 16, 16, 255 };
			pobj->m_Color = c;
		}
		break;
	}

	case POBJECT_WATER_FOUNTAIN_VERT: {
		pobj->m_ParticleType = PARTICLE_WATER_HYDRANT;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 1;
		pobj->m_nCreationChance = 0;
		pobj->m_vecTarget = CVector(0.0f, 0.0f, 0.1f);
		break;
	}

	case POBJECT_WATER_FOUNTAIN_HORIZ: {
		pobj->m_ParticleType = PARTICLE_WATER_HYDRANT;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 1;
		pobj->m_nCreationChance = 0;
		break;
	}

	case POBJECT_FIRE_HYDRANT: {
		pobj->m_ParticleType = PARTICLE_WATER_HYDRANT;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 1;
		pobj->m_nCreationChance = 0;
		pobj->m_vecTarget = CVector(0.0f, 0.0f, 0.3f);
		pobj->m_nRemoveTimer = CTimer::GetTimeInMilliseconds() + 5000;
		CAudioHydrant::Add(pobj);
		break;
	}

	case POBJECT_FIRE_HYDRANT_STEAM: {
		pobj->m_ParticleType = (tParticleType)81; // new in LCS, behind PARTICLE_HEATHAZE_IN_DIST
		pobj->m_nNumEffectCycles = 2;
		pobj->m_nSkipFrames = 2;
		pobj->m_nCreationChance = 8;
		pobj->m_nRemoveTimer = CTimer::GetTimeInMilliseconds() + 5000;
		break;
	}

	case POBJECT_CAR_WATER_SPLASH:
	case POBJECT_PED_WATER_SPLASH: {
		pobj->m_ParticleType = PARTICLE_CAR_SPLASH;
		pobj->m_nNumEffectCycles = 0;
		pobj->m_nSkipFrames = 1;
		pobj->m_nCreationChance = 0;
		break;
	}

	case POBJECT_SPLASHES_AROUND: {
		pobj->m_ParticleType = PARTICLE_SPLASH;
		pobj->m_nNumEffectCycles = 15;
		pobj->m_nSkipFrames = 2;
		pobj->m_nCreationChance = 0;
		break;
	}

	case POBJECT_SMALL_FIRE: {
		pobj->m_ParticleType = PARTICLE_FLAME;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 2;
		pobj->m_nCreationChance = 2;
		pobj->m_vecTarget = CVector(0.0f, 0.0f, 0.0f);
		break;
	}

	case POBJECT_BIG_FIRE: {
		pobj->m_ParticleType = PARTICLE_FLAME;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 2;
		pobj->m_nCreationChance = 4;
		pobj->m_vecTarget = CVector(0.0f, 0.0f, 0.0f);
		break;
	}

	case POBJECT_DRY_ICE: {
		pobj->m_ParticleType = PARTICLE_SMOKE;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 1;
		pobj->m_nCreationChance = 0;
		pobj->m_vecTarget = CVector(0.0f, 0.0f, 0.0f);
		break;
	}

	case POBJECT_DRY_ICE_SLOWMOTION: {
		pobj->m_ParticleType = PARTICLE_SMOKE_SLOWMOTION;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 1;
		pobj->m_nCreationChance = 0;
		pobj->m_vecTarget = CVector(0.0f, 0.0f, 0.0f);
		break;
	}

	case POBJECT_FIRE_TRAIL: {
		pobj->m_ParticleType = PARTICLE_EXPLOSION_MEDIUM;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 3;
		pobj->m_nCreationChance = 2;
		pobj->m_fRandVal = 0.01f;
		break;
	}

	case POBJECT_SMOKE_TRAIL: {
		pobj->m_ParticleType = PARTICLE_FIREBALL_SMOKE;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 1;
		pobj->m_nCreationChance = 2;
		pobj->m_fRandVal = 0.02f;
		break;
	}

	case POBJECT_FIREBALL_AND_SMOKE: {
		pobj->m_ParticleType = PARTICLE_FLAME;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 1;
		pobj->m_nCreationChance = 0;
		pobj->m_fRandVal = 0.1f;
		break;
	}

	case POBJECT_ROCKET_TRAIL: {
		pobj->m_ParticleType = PARTICLE_FLAME;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 2;
		pobj->m_nCreationChance = 8;
		pobj->m_fRandVal = 0.1f;
		break;
	}

	case POBJECT_EXPLOSION_ONCE: {
		pobj->m_ParticleType = PARTICLE_EXPLOSION_LARGE;
		pobj->m_nNumEffectCycles = 1;
		pobj->m_nSkipFrames = 1;
		pobj->m_nCreationChance = 0;
		pobj->m_nRemoveTimer = CTimer::GetTimeInMilliseconds();
		break;
	}
	}

	return pobj;
}

// This overload is not in the executable (never called, removed by the linker), but its copy of the message is in
// .rodata at 3b7308. The body is Vice City's. The original text is the same as above; it is shortened here because the
// compiler would merge two equal strings.
CParticleObject *
CParticleObject::AddObject(tParticleType type, CVector const &pos, CVector const &target, float size, uint32 lifeTime,
	uint8 numEffectCycles, uint8 skipFrames, uint16 creationChance, uint8 remove)
{
	CParticleObject *pobj = pUnusedListHead;

	if (pobj == nil) {
		debug("Error: No particle objects available");
		return nil;
	}

	MoveToList(&pUnusedListHead, &pCloseListHead, pobj);

	pobj->m_nState = POBJECTSTATE_UPDATE_CLOSE;
	pobj->m_Type = (eParticleObjectType)-1;
	pobj->m_ParticleType = type;

	pobj->SetTranslateOnly(pos);
	pobj->m_vecTarget = target;

	pobj->m_nNumEffectCycles = numEffectCycles;
	pobj->m_nSkipFrames = skipFrames;
	pobj->m_nCreationChance = creationChance;
	pobj->m_nFrameCounter = 0;

	pobj->m_bRemove = remove;

	if (lifeTime != 0)
		pobj->m_nRemoveTimer = CTimer::GetTimeInMilliseconds() + lifeTime;
	else
		pobj->m_nRemoveTimer = 0;

	pobj->m_Color.a = 0;

	pobj->m_fSize = size;
	pobj->m_fRandVal = 0.0f;

	return pobj;
}

void
CParticleObject::RemoveObject(void)
{
	switch (m_nState) {
	case POBJECTSTATE_UPDATE_CLOSE:
		MoveToList(&pCloseListHead, &pUnusedListHead, this);
		m_nState = POBJECTSTATE_FREE;
		break;
	case POBJECTSTATE_UPDATE_FAR:
		MoveToList(&pFarListHead, &pUnusedListHead, this);
		m_nState = POBJECTSTATE_FREE;
		break;
	case POBJECTSTATE_FREE: break;
	}
}

void
CParticleObject::UpdateAll(void)
{
	CParticleObject *pobj, *nextpobj;
	{
		pobj = pCloseListHead;
		if (pobj != nil) {
			do {
				nextpobj = pobj->m_pNext;
				pobj->UpdateClose();
				pobj = nextpobj;
			} while (pobj != nil);
		}
	}

	{
		int32 frame = CTimer::GetFrameCounter() & 31;
		int32 counter = 0;

		pobj = pFarListHead;
		if (pobj != nil) {
			do {
				nextpobj = pobj->m_pNext;

				if (counter == frame) {
					pobj->UpdateFar();
					frame += 32;
				}

				counter++;

				pobj = nextpobj;
			} while (pobj != nil);
		}
	}
}

void
CParticleObject::UpdateClose(void)
{
	if (!CGame::playingIntro) {
		if (SQR(this->GetPosition().x - TheCamera.GetPosition().x) +
				SQR(this->GetPosition().y - TheCamera.GetPosition().y) >
			SQR(100.0f)) {
			if (this->m_bRemove) {
				if (this->m_Type == POBJECT_FIRE_HYDRANT)
					CAudioHydrant::Remove(this);

				MoveToList(&pCloseListHead, &pUnusedListHead, this);
				this->m_nState = POBJECTSTATE_FREE;
			} else {
				MoveToList(&pCloseListHead, &pFarListHead, this);
				this->m_nState = POBJECTSTATE_UPDATE_FAR;
			}

			return;
		}
	}

	if (++this->m_nFrameCounter >= this->m_nSkipFrames) {
		this->m_nFrameCounter = 0;

		int32 randVal;
		if (m_nCreationChance != 0)
			randVal = (int32)(uint16)base::Random() % m_nCreationChance;

		if ((randVal != 0 && m_nCreationChance > 0) || (randVal == 0 && m_nCreationChance < 0) ||
			m_nCreationChance == 0) {
			switch (this->m_Type) {
			case POBJECT_SMALL_FIRE: {
				CVector pos = GetPosition();
				float size = m_fSize;

				CVector flamevel;
				flamevel.x = m_vecTarget.x;
				flamevel.y = m_vecTarget.y;
				flamevel.z = CGeneral::GetRandomNumberInRange(0.0125f * size, 0.1f * size);
				CParticle::AddParticle(PARTICLE_FLAME, pos, flamevel, nil, size);

				CVector possmoke = pos;
				possmoke.x += CGeneral::GetRandomNumberInRange(-size * 0.625f, size * 0.625f);
				possmoke.y += CGeneral::GetRandomNumberInRange(-size * 0.625f, size * 0.625f);
				possmoke.z += CGeneral::GetRandomNumberInRange(size * 0.625f, size * 2.5f);
				CParticle::AddParticle(PARTICLE_CARFLAME_SMOKE, possmoke, m_vecTarget);
				break;
			}

			case POBJECT_BIG_FIRE: {
				CVector pos = GetPosition();
				float size = m_fSize;
				float s = size * 0.7f;

				CVector flamevel;
				flamevel.x = m_vecTarget.x;
				flamevel.y = m_vecTarget.y;
				flamevel.z = CGeneral::GetRandomNumberInRange(0.0125f * s, 0.1f * s);
				CParticle::AddParticle(PARTICLE_FLAME, pos, flamevel, nil, size * 0.8f);

				for (int32 i = 0; i < 4; i++) {
					CVector smokepos = pos;
					smokepos.x += CGeneral::GetRandomNumberInRange(-size * 0.625f, size * 0.625f);
					smokepos.y += CGeneral::GetRandomNumberInRange(-size * 0.625f, size * 0.625f);
					smokepos.z += CGeneral::GetRandomNumberInRange(size * 0.625f, size * 3.5f);
					CParticle::AddParticle(PARTICLE_CARFLAME_SMOKE, smokepos, m_vecTarget);
				}
				break;
			}

			case POBJECT_FIREBALL_AND_SMOKE: {
				if (m_pParticle == nil) {
					CVector pos = GetPosition();
					CVector expvel = m_vecTarget * 1.2f;
					m_pParticle = CParticle::AddParticle(PARTICLE_EXPLOSION_MEDIUM, pos, expvel, nil, m_fSize * 1.2f);
				} else {
					CVector pos = GetPosition();
					CVector fireballvel = m_vecTarget;
					float size = m_fSize;
					CVector veloffset = fireballvel * 0.35f;
					for (int32 i = 0; i < m_nNumEffectCycles; i++) {
						//! MAYBE: float(..) here and below makes the copy that the original has; without it the value
						//! is read again
						fireballvel.x += CGeneral::GetRandomNumberInRange(-veloffset.x, float(veloffset.x));
						fireballvel.y += CGeneral::GetRandomNumberInRange(-veloffset.y, float(veloffset.y));
						fireballvel.z += CGeneral::GetRandomNumberInRange(-veloffset.z, float(veloffset.z));
						CParticle::AddParticle(PARTICLE_FIREBALL_SMOKE, pos, fireballvel, nil, size);
					}
				}
				break;
			}

			case POBJECT_ROCKET_TRAIL: {
				if (m_pParticle == nil) {
					CVector pos = GetPosition();
					float size = m_fSize;
					CVector vel = m_vecTarget;
					m_pParticle = CParticle::AddParticle(PARTICLE_EXPLOSION_MEDIUM, pos, vel, nil, size);
				} else {
					CVector pos = m_pParticle->m_vecPosition;
					CVector vel = m_vecTarget;
					float fireballsize = m_fSize * 1.5f;
					vel *= -0.8f;
					for (int32 i = 0; i < m_nNumEffectCycles; i++)
						CParticle::AddParticle(PARTICLE_FIREBALL_SMOKE, pos, vel, nil, fireballsize);
				}
				break;
			}

			case POBJECT_FIRE_TRAIL: {
				for (int32 i = 0; i < this->m_nNumEffectCycles; i++) {
					CVector vel = this->m_vecTarget;

					if (vel.x != 0.0f)
						vel.x += CGeneral::GetRandomNumberInRange(-this->m_fRandVal, float(this->m_fRandVal));

					if (vel.y != 0.0f)
						vel.y += CGeneral::GetRandomNumberInRange(-this->m_fRandVal, float(this->m_fRandVal));

					if (vel.z != 0.0f)
						vel.z += CGeneral::GetRandomNumberInRange(-this->m_fRandVal, float(this->m_fRandVal));

					CParticle::AddParticle(this->m_ParticleType, this->GetPosition(), vel, nil, this->m_fSize,
						CGeneral::GetRandomNumberInRange(-6, 6));
				}

				break;
			}

			case POBJECT_PED_WATER_SPLASH: {
				RslRGBA colorsmoke = { 255, 255, 255, 196 };
				const float smokeMin = 0.1f, smokeMax = 0.8f;
				const float velZMin = 0.04f, velZMax = 0.08f;
				const float splashMin = 0.1f, splashMax = 0.5f;
				const float sizeMin = 0.4f, sizeMax = 1.0f;
				const float velXYMin = -0.25f, velXYMax = 0.25f;
				const float upZMin = 0.05f, upZMax = 0.25f;
				CVector pos = GetPosition();
				CVector vel = m_vecTarget;
				float radius = 0.75f;
				float size;

				for (int32 i = 0; i < 3; i++) {
					float fCos = CParticle::m_CosTable[90 * i];
					float fSin = CParticle::m_SinTable[90 * i];
					CVector splashpos, splashvel;

					size = CGeneral::GetRandomNumberInRange(smokeMin, smokeMax);
					splashpos = pos;
					splashpos += CVector(radius * fCos, radius * fSin, 0.0f);
					splashvel = vel;
					splashvel.x += fCos * 0.05f;
					splashvel.y += fSin * 0.05f;
					splashvel.z += CGeneral::GetRandomNumberInRange(velZMin, velZMax);
					CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, nil, size, colorsmoke);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil,
						CGeneral::GetRandomNumberInRange(splashMin, splashMax), m_Color);

					size = CGeneral::GetRandomNumberInRange(smokeMin, smokeMax);
					splashpos = pos;
					splashpos += CVector(radius * fCos, radius * -fSin, 0.0f);
					splashvel = vel;
					splashvel.x += fCos * 0.05f;
					splashvel.y += -fSin * 0.05f;
					splashvel.z += CGeneral::GetRandomNumberInRange(velZMin, velZMax);
					CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, nil, size, colorsmoke);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil,
						CGeneral::GetRandomNumberInRange(splashMin, splashMax), m_Color);

					size = CGeneral::GetRandomNumberInRange(smokeMin, smokeMax);
					splashpos = pos;
					splashpos += CVector(radius * -fCos, radius * fSin, 0.0f);
					splashvel = vel;
					splashvel.x += -fCos * 0.05f;
					splashvel.y += fSin * 0.05f;
					splashvel.z += CGeneral::GetRandomNumberInRange(velZMin, velZMax);
					CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, nil, size, colorsmoke);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil,
						CGeneral::GetRandomNumberInRange(splashMin, splashMax), m_Color);

					size = CGeneral::GetRandomNumberInRange(smokeMin, smokeMax);
					splashpos = pos;
					splashpos += CVector(radius * -fCos, radius * -fSin, 0.0f);
					splashvel = vel;
					splashvel.x += -fCos * 0.05f;
					splashvel.y += -fSin * 0.05f;
					splashvel.z += CGeneral::GetRandomNumberInRange(velZMin, velZMax);
					CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, nil, size, colorsmoke);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil,
						CGeneral::GetRandomNumberInRange(splashMin, splashMax), m_Color);
				}

				radius = 0.5f;
				for (int32 i = 0; i < 1; i++) {
					float fCos = CParticle::m_CosTable[180 * (i + 1)];
					float fSin = CParticle::m_SinTable[180 * (i + 1)];
					CVector splashpos, splashvel;

					size = CGeneral::GetRandomNumberInRange(sizeMin, sizeMax);
					splashpos = pos + CVector(radius * fCos, radius * fSin, 0.0f);
					splashvel.x = vel.x + fCos * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.y = vel.y + fSin * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.z = vel.z + CGeneral::GetRandomNumberInRange(upZMin, upZMax);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil, size, m_Color);

					size = CGeneral::GetRandomNumberInRange(sizeMin, sizeMax);
					splashpos = pos + CVector(radius * fCos, radius * -fSin, 0.0f);
					splashvel.x = vel.x + fCos * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.y = vel.y + -fSin * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.z = vel.z + CGeneral::GetRandomNumberInRange(upZMin, upZMax);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil, size, m_Color);

					size = CGeneral::GetRandomNumberInRange(sizeMin, sizeMax);
					splashpos = pos + CVector(radius * -fCos, radius * fSin, 0.0f);
					splashvel.x = vel.x + -fCos * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.y = vel.y + fSin * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.z = vel.z + CGeneral::GetRandomNumberInRange(upZMin, upZMax);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil, size, m_Color);

					size = CGeneral::GetRandomNumberInRange(sizeMin, sizeMax);
					splashpos = pos + CVector(radius * -fCos, radius * -fSin, 0.0f);
					splashvel.x = vel.x + -fCos * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.y = vel.y + -fSin * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.z = vel.z + CGeneral::GetRandomNumberInRange(upZMin, upZMax);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil, size, m_Color);
				}
				break;
			}

			case POBJECT_CAR_WATER_SPLASH: {
				RslRGBA colorsmoke = { 255, 255, 255, 196 };
				const float velXYMin = -0.5f, velXYMax = 0.5f;
				const float velZMin = 0.01f, velZMax = 0.03f;
				const float sideMin = -0.1f, sideMax = 0.1f;
				const float upMin = 0.26f, upMax = 0.53f;
				CVector pos = GetPosition();
				CVector vel = m_vecTarget;
				float radius = 2.0f;
				float size = CGeneral::GetRandomNumberInRange(1.0f, 2.5f);

				for (int32 i = 0; i < 3; i++) {
					float fCos = CParticle::m_CosTable[90 * i];
					float fSin = CParticle::m_SinTable[90 * i];
					CVector splashpos, splashvel;

					splashpos = pos;
					splashpos += CVector(radius * fCos, radius * fSin, 0.0f);
					splashvel = vel;
					splashvel.x += fCos * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.y += fSin * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.z += CGeneral::GetRandomNumberInRange(velZMin, velZMax);
					CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, nil, size, colorsmoke);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil, 0.0f, m_Color);

					splashpos = pos;
					splashpos += CVector(radius * fCos, radius * -fSin, 0.0f);
					splashvel = vel;
					splashvel.x += fCos * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.y += -fSin * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.z += CGeneral::GetRandomNumberInRange(velZMin, velZMax);
					CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, nil, size, colorsmoke);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil, 0.0f, m_Color);

					splashpos = pos;
					splashpos += CVector(radius * -fCos, radius * fSin, 0.0f);
					splashvel = vel;
					splashvel.x += -fCos * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.y += fSin * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.z += CGeneral::GetRandomNumberInRange(velZMin, velZMax);
					CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, nil, size, colorsmoke);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil, 0.0f, m_Color);

					splashpos = pos;
					splashpos += CVector(radius * -fCos, radius * -fSin, 0.0f);
					splashvel = vel;
					splashvel.x += -fCos * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.y += -fSin * CGeneral::GetRandomNumberInRange(velXYMin, velXYMax);
					splashvel.z += CGeneral::GetRandomNumberInRange(velZMin, velZMax);
					CParticle::AddParticle(PARTICLE_RUBBER_SMOKE, splashpos, splashvel, nil, size, colorsmoke);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil, 0.0f, m_Color);
				}

				radius = 1.25f;
				for (int32 i = 0; i < 1; i++) {
					float fCos = CParticle::m_CosTable[180 * (i + 1)];
					float fSin = CParticle::m_SinTable[180 * (i + 1)];
					CVector splashpos, splashvel;

					splashpos = pos + CVector(radius * fCos, radius * fSin, 0.0f);
					splashvel.x = vel.x + fCos * CGeneral::GetRandomNumberInRange(sideMin, sideMax);
					splashvel.y = vel.y + fSin * CGeneral::GetRandomNumberInRange(sideMin, sideMax);
					splashvel.z = vel.z + CGeneral::GetRandomNumberInRange(upMin, upMax);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil, 0.0f, m_Color);

					splashpos = pos + CVector(radius * fCos, radius * -fSin, 0.0f);
					splashvel.x = vel.x + fCos * CGeneral::GetRandomNumberInRange(sideMin, sideMax);
					splashvel.y = vel.y + -fSin * CGeneral::GetRandomNumberInRange(sideMin, sideMax);
					splashvel.z = vel.z + CGeneral::GetRandomNumberInRange(upMin, upMax);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil, 0.0f, m_Color);

					splashpos = pos + CVector(radius * -fCos, radius * fSin, 0.0f);
					splashvel.x = vel.x + -fCos * CGeneral::GetRandomNumberInRange(sideMin, sideMax);
					splashvel.y = vel.y + fSin * CGeneral::GetRandomNumberInRange(sideMin, sideMax);
					splashvel.z = vel.z + CGeneral::GetRandomNumberInRange(upMin, upMax);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil, 0.0f, m_Color);

					splashpos = pos + CVector(radius * -fCos, radius * -fSin, 0.0f);
					splashvel.x = vel.x + -fCos * CGeneral::GetRandomNumberInRange(sideMin, sideMax);
					splashvel.y = vel.y + -fSin * CGeneral::GetRandomNumberInRange(sideMin, sideMax);
					splashvel.z = vel.z + CGeneral::GetRandomNumberInRange(upMin, upMax);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil, 0.0f, m_Color);
				}
				break;
			}

			case POBJECT_SPLASHES_AROUND: {
				CVector pos = this->GetPosition();
				float size = this->m_fSize;
				int32 numCycles = this->m_nNumEffectCycles;

				for (int32 i = 0; i < numCycles; i++) {
					CVector splashpos = pos;

					splashpos.x += CGeneral::GetRandomNumberInRange(-size, float(size));
					splashpos.y += CGeneral::GetRandomNumberInRange(-size, float(size));

					if (CGeneral::GetRandomNumber() & 1) {
						CParticle::AddParticle(
							PARTICLE_RAIN_SPLASH, splashpos, CVector(0.0f, 0.0f, 0.0f), nil, 0.1f, this->m_Color);
					} else {
						CParticle::AddParticle(
							PARTICLE_RAIN_SPLASHUP, splashpos, CVector(0.0f, 0.0f, 0.0f), nil, 0.12f, this->m_Color);
					}
				}

				break;
			}

			case POBJECT_FIRE_HYDRANT: {
				CVector pos = GetPosition();
				CVector vel = m_vecTarget;
				CVector dist = TheCamera.GetPosition() - pos;
				float radius = 0.01f;
				if (dist.Magnitude() > 5.0f) {
					for (int32 i = 0; i < 1; i++) {
						float fCos = CParticle::m_CosTable[180 * i];
						float fSin = CParticle::m_SinTable[180 * i];
						CVector splashpos, splashvel;

						splashpos = pos;
						splashpos += CVector(radius * fCos, radius * fSin, 0.0f);
						splashvel = vel;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.004f, 0.008f);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil,
							CGeneral::GetRandomNumberInRange(0.005f, 0.0075f), m_Color, 0, 0, 1, 300);

						splashpos = pos;
						splashpos += CVector(radius * fCos, radius * -fSin, 0.0f);
						splashvel = vel;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.004f, 0.008f);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil,
							CGeneral::GetRandomNumberInRange(0.005f, 0.0075f), m_Color, 0, 0, 1, 300);

						splashpos = pos;
						splashpos += CVector(radius * -fCos, radius * fSin, 0.0f);
						splashvel = vel;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.004f, 0.008f);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil,
							CGeneral::GetRandomNumberInRange(0.005f, 0.0075f), m_Color, 0, 0, 1, 300);

						splashpos = pos;
						splashpos += CVector(radius * -fCos, radius * -fSin, 0.0f);
						splashvel = vel;
						splashvel.z += CGeneral::GetRandomNumberInRange(0.004f, 0.008f);
						CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashpos, splashvel, nil,
							CGeneral::GetRandomNumberInRange(0.005f, 0.0075f), m_Color, 0, 0, 1, 300);
					}

					for (int32 i = 0; i < m_nNumEffectCycles; i++)
						CParticle::AddParticle(m_ParticleType, GetPosition(), m_vecTarget, nil, 0.0f, m_Color);
				}
				break;
			}

			case POBJECT_WATER_FOUNTAIN_VERT: {
				const float velZMin = 0.004f, velZMax = 0.008f;
				const float sizeMin = 0.001f, sizeMax = 0.005f;
				CVector pos = GetPosition();
				CVector vel = m_vecTarget;
				float radius = 0.015f;

				for (int32 i = 0; i < 2; i++) {
					float fCos = CParticle::m_CosTable[180 * i];
					float fSin = CParticle::m_SinTable[180 * i];
					CVector splashpos, splashvel;

					splashpos = pos;
					splashpos += CVector(radius * fCos, radius * fSin, 0.0f);
					splashvel = vel;
					splashvel.x += fCos * 0.015f;
					splashvel.y += fSin * 0.015f;
					splashvel.z += CGeneral::GetRandomNumberInRange(velZMin, velZMax);
					CParticle::AddParticle(PARTICLE_SPLASH, splashpos, splashvel, nil,
						CGeneral::GetRandomNumberInRange(sizeMin, sizeMax), m_Color, 0, 0, 1, 1000);

					splashpos = pos;
					splashpos += CVector(radius * fCos, radius * -fSin, 0.0f);
					splashvel = vel;
					splashvel.x += fCos * 0.015f;
					splashvel.y += -fSin * 0.015f;
					splashvel.z += CGeneral::GetRandomNumberInRange(velZMin, velZMax);
					CParticle::AddParticle(PARTICLE_SPLASH, splashpos, splashvel, nil,
						CGeneral::GetRandomNumberInRange(sizeMin, sizeMax), m_Color, 0, 0, 1, 1000);

					splashpos = pos;
					splashpos += CVector(radius * -fCos, radius * fSin, 0.0f);
					splashvel = vel;
					splashvel.x += -fCos * 0.015f;
					splashvel.y += fSin * 0.015f;
					splashvel.z += CGeneral::GetRandomNumberInRange(velZMin, velZMax);
					CParticle::AddParticle(PARTICLE_SPLASH, splashpos, splashvel, nil,
						CGeneral::GetRandomNumberInRange(sizeMin, sizeMax), m_Color, 0, 0, 1, 1000);

					splashpos = pos;
					splashpos += CVector(radius * -fCos, radius * -fSin, 0.0f);
					splashvel = vel;
					splashvel.x += -fCos * 0.015f;
					splashvel.y += -fSin * 0.015f;
					splashvel.z += CGeneral::GetRandomNumberInRange(velZMin, velZMax);
					CParticle::AddParticle(PARTICLE_SPLASH, splashpos, splashvel, nil,
						CGeneral::GetRandomNumberInRange(sizeMin, sizeMax), m_Color, 0, 0, 1, 1000);
				}
				break;
			}

			case POBJECT_WATER_FOUNTAIN_HORIZ: {
				CVector pos = GetPosition();
				CVector vel = m_vecTarget;

				for (int32 i = 0; i < 3; i++) {
					CVector splashpos = pos;
					CVector splashvel = vel;
					CParticle::AddParticle(
						PARTICLE_CAR_SPLASH, splashpos, splashvel, nil, 0.001f, m_Color, 0, 0, 1, 1000);
				}
				break;
			}

			default: {
				if (this->m_fRandVal != 0.0f) {
					for (int32 i = 0; i < this->m_nNumEffectCycles; i++) {
						CVector vel = this->m_vecTarget;

						if (vel.x != 0.0f)
							vel.x += CGeneral::GetRandomNumberInRange(-this->m_fRandVal, float(this->m_fRandVal));

						if (vel.y != 0.0f)
							vel.y += CGeneral::GetRandomNumberInRange(-this->m_fRandVal, float(this->m_fRandVal));

						if (vel.z != 0.0f)
							vel.z += CGeneral::GetRandomNumberInRange(-this->m_fRandVal, float(this->m_fRandVal));

						CParticle::AddParticle(
							this->m_ParticleType, this->GetPosition(), vel, nil, this->m_fSize, this->m_Color);
					}
				} else {
					for (int32 i = 0; i < this->m_nNumEffectCycles; i++) {
						CParticle::AddParticle(this->m_ParticleType, this->GetPosition(), this->m_vecTarget, nil,
							this->m_fSize, this->m_Color);
					}
				}

				break;
			}
			}
		}
	}

	if (this->m_nRemoveTimer != 0 && this->m_nRemoveTimer < CTimer::GetTimeInMilliseconds()) {
		MoveToList(&pCloseListHead, &pUnusedListHead, this);
		this->m_nState = POBJECTSTATE_FREE;

		if (this->m_Type == POBJECT_FIRE_HYDRANT)
			CAudioHydrant::Remove(this);
	}
}

void
CParticleObject::UpdateFar(void)
{
	if (this->m_nRemoveTimer != 0 && this->m_nRemoveTimer < CTimer::GetTimeInMilliseconds()) {
		MoveToList(&pFarListHead, &pUnusedListHead, this);
		this->m_nState = POBJECTSTATE_FREE;

		if (this->m_Type == POBJECT_FIRE_HYDRANT)
			CAudioHydrant::Remove(this);
	}

	if (SQR(this->GetPosition().x - TheCamera.GetPosition().x) +
			SQR(this->GetPosition().y - TheCamera.GetPosition().y) <
		SQR(100.0f)) {
		MoveToList(&pFarListHead, &pCloseListHead, this);
		this->m_nState = POBJECTSTATE_UPDATE_CLOSE;
	}
}

void
CParticleObject::RemoveAllExpireableParticleObjects(void)
{
	{
		CParticleObject *pobj = pCloseListHead;
		CParticleObject *nextpobj;
		if (pobj != nil) {
			do {
				nextpobj = pobj->m_pNext;
				if (pobj->m_nRemoveTimer != 0) {
					MoveToList(&pCloseListHead, &pUnusedListHead, pobj);
					pobj->m_nState = POBJECTSTATE_FREE;
				}
				pobj = nextpobj;
			} while (pobj != nil);
		}
	}

	{
		CParticleObject *pobj = pFarListHead;
		CParticleObject *nextpobj;
		if (pobj != nil) {
			do {
				nextpobj = pobj->m_pNext;
				if (pobj->m_nRemoveTimer != 0) {
					MoveToList(&pFarListHead, &pUnusedListHead, pobj);
					pobj->m_nState = POBJECTSTATE_FREE;
				}
				pobj = nextpobj;
			} while (pobj != nil);
		}
	}
}

void
CParticleObject::MoveToList(CParticleObject **from, CParticleObject **to, CParticleObject *obj)
{
	if (obj->m_pPrev == nil) {
		*from = obj->m_pNext;
		if (*from)
			(*from)->m_pPrev = nil;
	} else {
		if (obj->m_pNext == nil)
			obj->m_pPrev->m_pNext = nil;
		else {
			obj->m_pNext->m_pPrev = obj->m_pPrev;
			obj->m_pPrev->m_pNext = obj->m_pNext;
		}
	}

	obj->m_pNext = *to;
	obj->m_pPrev = nil;
	*to = obj;

	if (obj->m_pNext)
		obj->m_pNext->m_pPrev = obj;
}
