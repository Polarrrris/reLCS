// CExplosion (0x162418-0x164568)
#include "types.h"
#include "ped.h"
#include "vehicle.h"
#include "explosion.h"
#include "camera.h"
#include "collision.h"
#include "coronas.h"
#include "dmaudio.h"
#include "eventlist.h"
#include "fire.h"
#include "general.h"
#include "pad.h"
#include "particle.h"
#include "playerinfo.h"
#include "pointlights.h"
#include "shadows.h"
#include "timer.h"
#include "waterlevel.h"
#include "world.h"

#define ARRAY_SIZE(array) (int32)(sizeof(array) / sizeof(array[0]))

CExplosion gaExplosion[NUM_EXPLOSIONS];
int32 AudioHandle = AEHANDLE_NONE;

inline void
CExplosion::ClearAllExplosions()
{
	for (int i = 0; i < ARRAY_SIZE(gaExplosion); i++) {
		gaExplosion[i].m_ExplosionType = EXPLOSION_GRENADE;
		gaExplosion[i].m_vecPosition = CVector(0.0f, 0.0f, 0.0f);
		gaExplosion[i].m_fRadius = 1.0f;
		gaExplosion[i].m_fPropagationRate = 0.0f;
		gaExplosion[i].m_fZshift = 0.0f;
		gaExplosion[i].m_pCreatorEntity = nil;
		gaExplosion[i].m_pVictimEntity = nil;
		gaExplosion[i].m_fStopTime = 0.0f;
		gaExplosion[i].m_nIteration = 0;
		gaExplosion[i].m_fStartTime = 0.0f;
		gaExplosion[i].m_bIsBoat = false;
		gaExplosion[i].m_bMakeSound = true;
	}
}

void
CExplosion::Initialise()
{
	debug("Initialising CExplosion...\n");
	ClearAllExplosions();
	AudioHandle = DMAudio.CreateEntity(AUDIOTYPE_EXPLOSION, (void *)1);
	if (AudioHandle >= 0)
		DMAudio.SetEntityStatus(AudioHandle, true);
	debug("CExplosion ready\n");
}

void
CExplosion::Shutdown() // only its strings are left in the original
{
	debug("Shutting down CExplosion...\n");
	debug("CExplosion shut down\n");
}

uint8
CExplosion::GetExplosionActiveCounter(uint8 id)
{
	return gaExplosion[id].m_nActiveCounter;
}

void
CExplosion::ResetExplosionActiveCounter(uint8 id)
{
	gaExplosion[id].m_nActiveCounter = 0;
}

uint8
CExplosion::DoesExplosionMakeSound(uint8 id)
{
	return gaExplosion[id].m_bMakeSound;
}

int32
CExplosion::GetExplosionType(uint8 id)
{
	return gaExplosion[id].m_ExplosionType;
}

CVector *
CExplosion::GetExplosionPosition(uint8 id)
{
	return &gaExplosion[id].m_vecPosition;
}

#define IS_BIG_EXPLOSION(type) \
	((type) == EXPLOSION_ROCKET || (type) == EXPLOSION_CAR_QUICK || (type) == EXPLOSION_MINE || \
		(type) == EXPLOSION_BARREL || (type) == EXPLOSION_TANK_GRENADE || (type) == EXPLOSION_HELI_BOMB)

// doubled: twice the radius and the power
bool
CExplosion::AddExplosion(CEntity *explodingEntity, CEntity *culprit, eExplosionType type, const CVector &pos,
	uint32 lifetime, uint8 makeSound, bool, bool doubled)
{
	CVector pPosn;
	bool bDontExplode = false;
	RslRGBA color = { 160, 160, 160, 255 };
	RslRGBA colorMedium = { 0, 0, 0, 0 };

	if (culprit == FindPlayerPed()) {
		CWorld::Players[CWorld::PlayerInFocus].m_nHavocLevel += 5;
		CWorld::Players[CWorld::PlayerInFocus].m_fMediaAttention += 7.0f;
	}

	pPosn = pos;
	pPosn.z += 5.0f;
	CShadows::AddPermanentShadow(
		SHADOWTYPE_DARK, gpShadowHeliTex, &pPosn, 8.0f, 0.0f, 0.0f, -8.0f, 200, 0, 0, 0, 10.0f, 1, 30000.0f);

	int n = 0;
	while (gaExplosion[n].m_nIteration != 0 && n < ARRAY_SIZE(gaExplosion))
		n++;
	if (n != ARRAY_SIZE(gaExplosion)) {
		CExplosion &explosion = gaExplosion[n];
		explosion.m_ExplosionType = type;
		explosion.m_vecPosition = pos;
		explosion.m_fRadius = 1.0f;
		explosion.m_fZshift = 0.0f;
		explosion.m_pCreatorEntity = culprit;
		if (culprit != nil)
			culprit->RegisterReference(&explosion.m_pCreatorEntity);
		explosion.m_pVictimEntity = explodingEntity;
		if (explodingEntity != nil)
			explodingEntity->RegisterReference(&explosion.m_pVictimEntity);
		explosion.m_bMakeSound = makeSound;
		explosion.m_nIteration = 1;
		explosion.m_nActiveCounter = 1;
		explosion.m_bIsBoat = false;
		if (lifetime != 0)
			explosion.m_nParticlesExpireTime = CTimer::GetTimeInMilliseconds() + lifetime;
		else
			explosion.m_nParticlesExpireTime = 0;

		switch (type) {
		case EXPLOSION_GRENADE: {
			explosion.m_fRadius = 9.0f;
			explosion.m_fPower = 300.0f;
			uint32 stopTime = lifetime + 750;
			explosion.m_fStopTime = stopTime + CTimer::GetTimeInMilliseconds();
			explosion.m_fPropagationRate = 0.5f;
			CVector posGround = pos;
			posGround.z = CWorld::FindGroundZFor3DCoord(posGround.x, posGround.y, posGround.z + 3.0f, nil);
			CEventList::RegisterEvent(EVENT_EXPLOSION, posGround, 250);
			if ((TheCamera.GetPosition() - explosion.GetPosition()).Magnitude() < 40.0f) {
				int16 shade = CGeneral::GetRandomNumberInRange(-64, 0);
				RslRGBA colorGrenade = { 96, 96, 96, 255 };
				colorGrenade.g += shade;
				colorGrenade.b += shade;
				CParticle::AddParticle(PARTICLE_EXPLOSION_LFAST, explosion.GetPosition(), CVector(0.0f, 0.0f, 0.0f),
					nil, 4.5f, RslRGBA(colorGrenade), 0, 0, 0, 0);
			}
			break;
		}
		case EXPLOSION_MOLOTOV: {
			explosion.m_fRadius = 6.0f;
			explosion.m_fPower = 0.0f;
			uint32 stopTime = lifetime + 3000;
			explosion.m_fStopTime = stopTime + CTimer::GetTimeInMilliseconds();
			explosion.m_fPropagationRate = 0.5f;
			CVector posGround = pos;
			bool found;
			float groundZ = CWorld::FindGroundZFor3DCoord(posGround.x, posGround.y, posGround.z + 3.0f, &found);
			if (found)
				posGround.z = groundZ;
			float waterLevel;
			if (CWaterLevel::GetWaterLevelNoWaves(posGround.x, posGround.y, posGround.z, &waterLevel) &&
				posGround.z < waterLevel && waterLevel - 6.0f < posGround.z)
				bDontExplode = true;
			else if (found)
				gFireManager.StartFire(posGround, 1.8f, false, true);
			break;
		}
		case EXPLOSION_ROCKET: {
			explosion.m_fRadius = 10.0f;
			explosion.m_fPower = 300.0f;
			uint32 stopTime = lifetime + 750;
			explosion.m_fStopTime = stopTime + CTimer::GetTimeInMilliseconds();
			explosion.m_fPropagationRate = 0.5f;
			CEventList::RegisterEvent(EVENT_EXPLOSION, pos, 250);
			if ((TheCamera.GetPosition() - explosion.m_vecPosition).Magnitude() < 40.0f)
				CParticle::AddParticle(PARTICLE_EXPLOSION_LFAST, explosion.m_vecPosition, CVector(0.0f, 0.0f, 0.0f),
					nil, 5.5f, color, 0, 0, 0, 0);
			break;
		}
		case EXPLOSION_CAR:
		case EXPLOSION_CAR_QUICK:
		case EXPLOSION_BOAT: {
			explosion.m_fRadius = 9.0f;
			explosion.m_fPower = 300.0f;
			uint32 stopTime = lifetime + 4250;
			explosion.m_fStopTime = stopTime + CTimer::GetTimeInMilliseconds();
			explosion.m_fPropagationRate = 0.5f;
			explosion.m_fStartTime = (int32)CTimer::GetTimeInMilliseconds();
			if (explosion.m_pVictimEntity != nil) {
				if (explosion.m_pVictimEntity->IsVehicle() &&
					((CVehicle *)explosion.m_pVictimEntity)->GetVehicleType() == VEHICLE_TYPE_BOAT)
					explosion.m_bIsBoat = true;
				CEventList::RegisterEvent(EVENT_EXPLOSION, EVENT_ENTITY_VEHICLE, explosion.m_pVictimEntity, nil, 1000);
			} else
				CEventList::RegisterEvent(EVENT_EXPLOSION, pos, 1000);

			if (explosion.m_pVictimEntity != nil && !explosion.m_bIsBoat) {
				int i;
				int32 num = (CGeneral::GetRandomNumber() & 1) + 1;
				for (i = 0; i < num; i++)
					; // empty in the original too
				CVector componentPos(0.0f, 0.0f, 0.0f);
				CVector wheelPos(0.0f, 0.0f, 0.0f);
				CVehicle *veh = (CVehicle *)explosion.m_pVictimEntity;
				if (veh->GetVehicleType() == VEHICLE_TYPE_BIKE)
					veh->GetComponentWorldPosition(3, componentPos); // BIKE_FORKS_REAR
				else if (veh->IsComponentPresent(CAR_BUMP_REAR) && veh->IsComponentPresent(CAR_WHEEL_LB)) {
					veh->GetComponentWorldPosition(CAR_BUMP_REAR, componentPos);
					veh->GetComponentWorldPosition(CAR_WHEEL_LB, wheelPos);
					componentPos = (componentPos + wheelPos) * 0.5f;
				} else if (veh->IsComponentPresent(CAR_BOOT))
					veh->GetComponentWorldPosition(CAR_BOOT, componentPos);
				if (componentPos.x != 0.0f) {
					num = (CGeneral::GetRandomNumber() & 1) + 1;
					for (i = 0; i < num; i++)
						CParticle::AddJetExplosion(componentPos, (CGeneral::GetRandomNumber() & 7) / 7.0f + 1.5f, 0.5f);
				}
			}
			break;
		}
		case EXPLOSION_HELI:
		case EXPLOSION_HELI2: {
			if (type == EXPLOSION_HELI2) {
				explosion.m_fRadius = 12.0f;
				explosion.m_fPower = 500.0f;
			} else {
				explosion.m_fRadius = 6.0f;
				explosion.m_fPower = 300.0f;
			}
			uint32 stopTime = lifetime + 750;
			explosion.m_fStopTime = stopTime + CTimer::GetTimeInMilliseconds();
			explosion.m_fPropagationRate = 0.5f;
			explosion.m_fStartTime = (int32)CTimer::GetTimeInMilliseconds();
			for (int i = 0; i < 10; i++) {
				CVector randpos = pos;
				float x = ((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.05f;
				float y = ((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.05f;
				float z = ((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.05f;
				randpos.x += x;
				randpos.y += y;
				randpos.z += z;
				CParticle::AddParticle(
					PARTICLE_EXPLOSION_MFAST, randpos, CVector(0.0f, 0.0f, 0.0f), nil, 2.5f, color, 0, 0, 0, 0);

				randpos = pos;
				{
					float x = ((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.05f;
					float y = ((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.05f;
					float z = ((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.05f;
					randpos += CVector(x, y, z);
				}
				CParticle::AddParticle(
					PARTICLE_EXPLOSION_LFAST, randpos, CVector(0.0f, 0.0f, 0.0f), nil, 5.0f, color, 0, 0, 0, 0);

				randpos = pos;
				{
					float x = ((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.05f;
					float y = ((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.05f;
					float z = ((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.05f;
					randpos += CVector(x, y, z);
				}
				CParticle::AddJetExplosion(randpos, 1.4f, 3.0f);
			}
			CEventList::RegisterEvent(EVENT_EXPLOSION, pos, 1000);
			break;
		}
		case EXPLOSION_MINE: {
			explosion.m_fRadius = 10.0f;
			explosion.m_fPower = 150.0f;
			uint32 stopTime = lifetime + 750;
			explosion.m_fStopTime = stopTime + CTimer::GetTimeInMilliseconds();
			explosion.m_fPropagationRate = 0.5f;
			CVector posGround = pos;
			posGround.z = CWorld::FindGroundZFor3DCoord(
				posGround.x, posGround.y, posGround.z + 4.0f, nil); // then not used, in the original too
			CEventList::RegisterEvent(EVENT_EXPLOSION, pos, 250);
			break;
		}
		case EXPLOSION_BARREL: {
			explosion.m_fRadius = 7.0f;
			explosion.m_fPower = 150.0f;
			uint32 stopTime = lifetime + 750;
			explosion.m_fStopTime = stopTime + CTimer::GetTimeInMilliseconds();
			explosion.m_fPropagationRate = 0.5f;
			for (int i = 0; i < 6; i++) {
				CVector randpos = pos;
				float x = ((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.02f;
				float y = ((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.02f;
				float z = ((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.04f;
				randpos.x += x;
				randpos.y += y;
				randpos.z += z;
				CParticle::AddParticle(
					PARTICLE_EXPLOSION_MEDIUM, randpos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, colorMedium, 0, 0, 0, 0);
			}
			CVector posGround = pos;
			posGround.z = CWorld::FindGroundZFor3DCoord(posGround.x, posGround.y, posGround.z + 4.0f, nil);
			CEventList::RegisterEvent(EVENT_EXPLOSION, pos, 250);
			break;
		}
		case EXPLOSION_TANK_GRENADE: {
			explosion.m_fRadius = 10.0f;
			explosion.m_fPower = 150.0f;
			uint32 stopTime = lifetime + 750;
			explosion.m_fStopTime = stopTime + CTimer::GetTimeInMilliseconds();
			explosion.m_fPropagationRate = 0.5f;
			CVector posGround = pos;
			posGround.z = CWorld::FindGroundZFor3DCoord(posGround.x, posGround.y, posGround.z + 4.0f, nil);
			CEventList::RegisterEvent(EVENT_EXPLOSION, pos, 250);
			break;
		}
		case EXPLOSION_HELI_BOMB: {
			explosion.m_fRadius = 8.0f;
			explosion.m_fPower = 50.0f;
			uint32 stopTime = lifetime + 750;
			explosion.m_fStopTime = stopTime + CTimer::GetTimeInMilliseconds();
			explosion.m_fPropagationRate = 0.5f;
			CVector posGround = pos;
			posGround.z = CWorld::FindGroundZFor3DCoord(posGround.x, posGround.y, posGround.z + 4.0f, nil);
			CEventList::RegisterEvent(EVENT_EXPLOSION, pos, 250);
			break;
		}
		default: Error("Undefined explosion type, AddExplosion, Explosion.cpp"); break;
		}

		if (doubled) {
			explosion.m_fRadius *= 2.0f;
			explosion.m_fPower *= 2.0f;
		}

		if (!bDontExplode) {
			if (explosion.m_fPower != 0.0f && explosion.m_nParticlesExpireTime == 0)
				CWorld::TriggerExplosion(
					pos, explosion.m_fRadius, explosion.m_fPower, culprit, IS_BIG_EXPLOSION(type), doubled);

			if (type == EXPLOSION_MOLOTOV)
				TheCamera.CamShake(0.2f, pos.x, pos.y, pos.z);
			else {
				TheCamera.CamShake(0.6f, pos.x, pos.y, pos.z);
				CPad::GetPad(0)->StartShake_Distance(300, 128, pos.x, pos.y, pos.z);
			}
			return true;
		}
		explosion.m_nIteration = 0;
	}
	return false;
}

void
CExplosion::Update()
{
	RslRGBA color = { 0, 0, 0, 0 };

	for (int i = 0; i < ARRAY_SIZE(gaExplosion); i++) {
		CExplosion &explosion = gaExplosion[i];
		if (explosion.m_nIteration == 0)
			continue;

		if (explosion.m_nParticlesExpireTime != 0) {
			if (CTimer::GetTimeInMilliseconds() > explosion.m_nParticlesExpireTime) {
				explosion.m_nParticlesExpireTime = 0;
				if (explosion.m_fPower != 0.0f)
					CWorld::TriggerExplosion(explosion.m_vecPosition, explosion.m_fRadius, explosion.m_fPower,
						explosion.m_pCreatorEntity, IS_BIG_EXPLOSION(explosion.m_ExplosionType), false);
			}
			continue;
		}

		explosion.m_fRadius += explosion.m_fPropagationRate * CTimer::GetTimeStep();
		CVector position = explosion.m_vecPosition;
		int32 someTime = explosion.m_fStopTime - CTimer::GetTimeInMilliseconds();
		switch (explosion.m_ExplosionType) {
		case EXPLOSION_CAR:
		case EXPLOSION_CAR_QUICK:
		case EXPLOSION_BOAT:
			if (someTime < 3500) {
				bool even = (explosion.m_nIteration & 1) == 0;
				if (!even) {
					if (explosion.m_pVictimEntity != nil) {
						float size = CGeneral::GetRandomNumberInRange(0.5f, 0.8f);
						CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, explosion.m_pVictimEntity->GetPosition(),
							CVector(0.0f, 0.0f, 0.0f), nil, size, color, 0, 0, 0, 0);
					}
					float size = CGeneral::GetRandomNumberInRange(0.5f, 2.0f);
					CVector pos = explosion.m_vecPosition;
					pos.z += 1.0f;
					CParticle::AddParticle(
						PARTICLE_ENGINE_SMOKE2, pos, CVector(0.0f, 0.0f, 0.11f), nil, size, color, 0, 0, 0, 0);
				}
			} else {
				if (explosion.m_pVictimEntity != nil) {
					if ((CGeneral::GetRandomNumber() & 0xF) == 0 && !explosion.m_bIsBoat) {
						CVehicle *veh = (CVehicle *)explosion.m_pVictimEntity;
						int32 component = 14; // CAR_WING_LR
						if (veh->IsBike())
							component = 3; // BIKE_FORKS_REAR
						if (veh->IsComponentPresent(component)) {
							CVector componentPos;
							veh->GetComponentWorldPosition(component, componentPos);
							CParticle::AddJetExplosion(componentPos, 0.5f, 0.0f);
						}
					}
					if (CTimer::GetTimeInMilliseconds() > explosion.m_fStartTime) {
						int32 num = CTimer::GetTimeInMilliseconds();
						int32 delay = (CGeneral::GetRandomNumber() & 0x7F) + 125;
						num += delay;
						explosion.m_fStartTime = num;
						CVector pos = explosion.m_pVictimEntity->GetPosition();
						num = (CGeneral::GetRandomNumber() & 1) + 1;
						for (int j = 0; j < num; j++)
							CParticle::AddParticle(PARTICLE_EXPLOSION_MEDIUM, pos, CVector(0.0f, 0.0f, 0.0f), nil, 3.5f,
								color, 0, 0, 0, 0);
					}
				}
				if (CTimer::GetFrameCounter() & 1) {
					CPointLights::AddLight(CPointLights::LIGHT_POINT, position, CVector(0.0f, 0.0f, 0.0f), 15.0f, 1.0f,
						0.0f, 0.0f, CPointLights::FOG_NONE, true);
					CCoronas::RegisterCorona((uintptr)&explosion, 200, 100, 0, 255, position, 6.0f, 80.0f,
						gpCoronaTexture[0], CCoronas::TYPE_NORMAL, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF,
						CCoronas::STREAK_OFF, 0.0f);
				} else
					CCoronas::RegisterCorona((uintptr)&explosion, 128, 0, 0, 255, position, 8.0f, 80.0f,
						gpCoronaTexture[0], CCoronas::TYPE_NORMAL, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF,
						CCoronas::STREAK_OFF, 0.0f);
				CCoronas::RegisterCorona((uintptr)&explosion + 1, 30, 15, 0, 255, position, explosion.m_fRadius, 80.0f,
					gpCoronaTexture[7], CCoronas::TYPE_STAR, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF,
					CCoronas::STREAK_OFF, 0.0f);
			}
			break;
		case EXPLOSION_GRENADE:
		case EXPLOSION_ROCKET:
		case EXPLOSION_HELI:
		case EXPLOSION_HELI2:
		case EXPLOSION_MINE:
		case EXPLOSION_BARREL:
			if (CTimer::GetFrameCounter() & 1) {
				CPointLights::AddLight(CPointLights::LIGHT_POINT, position, CVector(0.0f, 0.0f, 0.0f), 20.0f, 1.0f,
					1.0f, 0.5f, CPointLights::FOG_NONE, true);
				CCoronas::RegisterCorona((uintptr)&explosion, 255, 255, 200, 255, position, 8.0f, 120.0f,
					gpCoronaTexture[0], CCoronas::TYPE_NORMAL, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF,
					CCoronas::STREAK_OFF, 0.0f);
			} else
				CCoronas::RegisterCorona((uintptr)&explosion, 128, 128, 100, 255, position, 8.0f, 120.0f,
					gpCoronaTexture[0], CCoronas::TYPE_NORMAL, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF,
					CCoronas::STREAK_OFF, 0.0f);
			CCoronas::RegisterCorona((uintptr)&explosion + 1, 30, 30, 25, 255, position, explosion.m_fRadius, 120.0f,
				gpCoronaTexture[7], CCoronas::TYPE_STAR, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF,
				CCoronas::STREAK_OFF, 0.0f);
			break;
		case EXPLOSION_MOLOTOV: {
			CVector firePos = explosion.m_vecPosition;
			CWorld::SetPedsOnFire(firePos.x, firePos.y, firePos.z, 6.0f, explosion.m_pCreatorEntity);
			CWorld::SetCarsOnFire(firePos.x, firePos.y, firePos.z, 6.0f, explosion.m_pCreatorEntity);
			CWorld::CheckObjectsEffectedByFire(firePos.x, firePos.y, firePos.z, 6.0f, explosion.m_pCreatorEntity);
			if (explosion.m_nIteration < 10) {
				if (explosion.m_nIteration == 1) {
					CVector point1 = explosion.m_vecPosition;
					point1.z += 5.0f;
					CColPoint colPoint;
					CEntity *pEntity;
					if (CWorld::ProcessVerticalLine(
							point1, -1000.0f, colPoint, pEntity, true, false, false, false, true, false, nil))
						explosion.m_fZshift = colPoint.GetPoint().z;
					else
						explosion.m_fZshift = explosion.m_vecPosition.z;
				}
				float ff = explosion.m_nIteration * 0.55f;
				for (int j = 0; j < 5 * (int32)ff; j++) {
					float angle = (CGeneral::GetRandomNumber() & 0xFF) * (6.28f / 256.0f);
					CVector pos = explosion.m_vecPosition;
					pos.x += ff * Sin(angle);
					pos.y += ff * Cos(angle);
					pos.z = explosion.m_fZshift + 0.5f;
					int32 rotSpeed = CGeneral::GetRandomNumberInRange(-3, 3);
					int32 rot = CGeneral::GetRandomNumberInRange(-180, 180);
					CParticle::AddParticle(PARTICLE_EXPLOSION_MEDIUM, pos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, color,
						rotSpeed, rot, 0, 0);
				}
			}
			break;
		}
		case EXPLOSION_TANK_GRENADE:
		case EXPLOSION_HELI_BOMB:
			if (explosion.m_nIteration < 5) {
				float ff = explosion.m_nIteration * 0.65f;
				for (int j = 0; j < 10 * (int32)ff; j++) {
					CVector pos;
					pos.x = (CGeneral::GetRandomNumber() & 0xFF) - 128;
					pos.y = (CGeneral::GetRandomNumber() & 0xFF) - 128;
					pos.z = (CGeneral::GetRandomNumber() & 0x7F) + 1;
					pos.Normalise();
					float dist = ff * (explosion.m_nIteration + 1) * 0.2f;
					pos.x = pos.x * dist + explosion.GetPosition().x;
					pos.y = pos.y * dist + explosion.GetPosition().y;
					pos.z = pos.z * dist + explosion.GetPosition().z + 0.5f;
					int32 rotSpeed = CGeneral::GetRandomNumberInRange(-3, 3);
					int32 rot = CGeneral::GetRandomNumberInRange(-180, 180);
					CParticle::AddParticle(PARTICLE_EXPLOSION_LARGE, pos, CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, color,
						rotSpeed, rot, 0, 0);
				}
			}
			break;
		default: break;
		}
		if (someTime > 0)
			explosion.m_nIteration++;
		else
			explosion.m_nIteration = 0;
	}
}

bool
CExplosion::TestForExplosionInArea(eExplosionType type, float x1, float x2, float y1, float y2, float z1, float z2)
{
	for (int i = 0; i < ARRAY_SIZE(gaExplosion); i++) {
		if (gaExplosion[i].m_nIteration != 0) {
			if (gaExplosion[i].m_ExplosionType == type) {
				if (gaExplosion[i].m_vecPosition.x >= x1 && gaExplosion[i].m_vecPosition.x <= x2 &&
					gaExplosion[i].m_vecPosition.y >= y1 && gaExplosion[i].m_vecPosition.y <= y2 &&
					gaExplosion[i].m_vecPosition.z >= z1 && gaExplosion[i].m_vecPosition.z <= z2)
					return true;
			}
		}
	}
	return false;
}

void
CExplosion::RemoveAllExplosionsInArea(CVector pos, float radius)
{
	for (int i = 0; i < ARRAY_SIZE(gaExplosion); i++) {
		if (gaExplosion[i].m_nIteration != 0) {
			if ((pos.x - gaExplosion[i].m_vecPosition.x) * (pos.x - gaExplosion[i].m_vecPosition.x) +
					(pos.y - gaExplosion[i].m_vecPosition.y) * (pos.y - gaExplosion[i].m_vecPosition.y) +
					(pos.z - gaExplosion[i].m_vecPosition.z) * (pos.z - gaExplosion[i].m_vecPosition.z) <
				radius * radius)
				gaExplosion[i].m_nIteration = 0;
		}
	}
}
