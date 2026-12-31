// Collision sounds: queue, one shot and looping sounds. cAudioCollision::Reset and cAudioCollisionManager::Reset are in
// the headers' users
#include "tostring.h"
#include "audiomanager.h"
#include "sampman.h"
#include "entity.h"
#include "ped.h"
#include "surface.h"

extern "C" void *memmove(void *, const void *, size_t);

void
cAudioManager::ReportCollision(
	CEntity *entity1, CEntity *entity2, uint8 surface1, uint8 surface2, float collisionPower, float intensity2)
{
	CVector v1, v2, pos;
	if (!m_bIsInitialised || m_nCollisionEntity < 0 || m_bIsPaused || (intensity2 < 0.0016f && collisionPower < 0.01f))
		return;
	if (entity1->IsBuilding()) {
		v1 = entity2->GetPosition();
		v2 = entity2->GetPosition();
	} else if (entity2->IsBuilding()) {
		v2 = entity1->GetPosition();
		v1 = entity1->GetPosition();
	} else {
		v1 = entity1->GetPosition();
		v2 = entity2->GetPosition();
	}
	pos = (v1 + v2) * 0.5f;
	surface1 = m_sCollisionManager.FixWrongCollisionSound(surface1, v1);
	surface2 = m_sCollisionManager.FixWrongCollisionSound(surface2, v2);
	float distSquared = GetDistanceSquared(pos);
	if (distSquared < 50.0f * 50.0f) {
		m_sCollisionManager.m_sQueue.m_pEntity1 = entity1;
		m_sCollisionManager.m_sQueue.m_pEntity2 = entity2;
		m_sCollisionManager.m_sQueue.m_bSurface1 = surface1;
		m_sCollisionManager.m_sQueue.m_bSurface2 = surface2;
		m_sCollisionManager.m_sQueue.m_fIntensity1 = collisionPower;
		m_sCollisionManager.m_sQueue.m_fIntensity2 = intensity2;
		m_sCollisionManager.m_sQueue.m_vecPosition = pos;
		m_sCollisionManager.m_sQueue.m_fDistance = distSquared;
		m_sCollisionManager.AddCollisionToRequestedQueue();
	}
}

// places where a wooden fence has the surface of a metal one (name ours)
static CVector aWoodFencePos[5] = { CVector(1311.0f, -839.0f, 15.2f), CVector(961.0f, -265.0f, 26.7f),
	CVector(927.0f, -266.0f, 5.1f), CVector(1041.0f, 148.0f, 9.6f), CVector(1279.0f, -808.0f, 15.1f) };

uint8
cAudioCollisionManager::FixWrongCollisionSound(uint8 surface, CVector pos)
{
	if (surface == SURFACE_METAL_CHAIN_FENCE) {
		for (int32 i = 0; i < 5; i++)
			if ((pos - aWoodFencePos[i]).Magnitude() < 16.0f)
				return SURFACE_WOOD_SOLID;
	}
	return surface;
}

struct tCollisionQuads {
	uint128 q[4];
}; // the original copies the class as a block, not member by member
void
cAudioCollisionManager::AddCollisionToRequestedQueue()
{
	uint8 collisionsIndex;
	uint8 i;
	if (m_bCollisionsInQueue < NUMAUDIOCOLLISIONS)
		collisionsIndex = m_bCollisionsInQueue++;
	else {
		collisionsIndex = m_bIndicesTable[NUMAUDIOCOLLISIONS - 1];
		if (m_sQueue.m_fDistance >= m_asCollisions1[collisionsIndex].m_fDistance)
			return;
	}
	*(tCollisionQuads *)&m_asCollisions1[collisionsIndex] = *(tCollisionQuads *)&m_sQueue;
	for (i = 0; i < collisionsIndex; i++) {
		if (m_asCollisions1[collisionsIndex].m_fDistance < m_asCollisions1[m_bIndicesTable[i]].m_fDistance) {
			memmove(&m_bIndicesTable[i + 1], &m_bIndicesTable[i], NUMAUDIOCOLLISIONS - 1 - i);
			break;
		}
	}
	m_bIndicesTable[i] = collisionsIndex;
}

void
cAudioManager::ServiceCollisions()
{
	uint8 index, j;
	bool8 abRepeatedCollision1[NUMAUDIOCOLLISIONS];
	bool8 abRepeatedCollision2[NUMAUDIOCOLLISIONS];
	m_sQueueSample.m_nEntityIndex = m_nCollisionEntity;
	for (index = 0; index < NUMAUDIOCOLLISIONS; index++) {
		abRepeatedCollision1[index] = FALSE;
		abRepeatedCollision2[index] = FALSE;
	}
	for (uint8 i = 0; i < m_sCollisionManager.m_bCollisionsInQueue; i++) {
		index = m_sCollisionManager.m_bIndicesTable[i];
		for (j = 0; j < NUMAUDIOCOLLISIONS; j++) {
			if (m_sCollisionManager.m_asCollisions1[index].m_pEntity1 ==
					m_sCollisionManager.m_asCollisions2[j].m_pEntity1 &&
				m_sCollisionManager.m_asCollisions1[index].m_pEntity2 ==
					m_sCollisionManager.m_asCollisions2[j].m_pEntity2 &&
				m_sCollisionManager.m_asCollisions1[index].m_bSurface1 ==
					m_sCollisionManager.m_asCollisions2[j].m_bSurface1 &&
				m_sCollisionManager.m_asCollisions1[index].m_bSurface2 ==
					m_sCollisionManager.m_asCollisions2[j].m_bSurface2) {
				abRepeatedCollision1[index] = TRUE;
				abRepeatedCollision2[j] = TRUE;
				m_sCollisionManager.m_asCollisions1[index].m_nBaseVolume =
					++m_sCollisionManager.m_asCollisions2[j].m_nBaseVolume;
				SetUpLoopingCollisionSound(m_sCollisionManager.m_asCollisions1[index], j);
				break;
			}
		}
	}
	for (j = 0; j < NUMAUDIOCOLLISIONS; j++)
		if (!abRepeatedCollision2[j])
			m_sCollisionManager.m_asCollisions2[j].Reset();
	for (uint8 i = 0; i < m_sCollisionManager.m_bCollisionsInQueue; i++) {
		index = m_sCollisionManager.m_bIndicesTable[i];
		if (!abRepeatedCollision1[index]) {
			for (j = 0; j < NUMAUDIOCOLLISIONS; j++) {
				if (!abRepeatedCollision2[j]) {
					m_sCollisionManager.m_asCollisions2[j].m_nBaseVolume = 1;
					m_sCollisionManager.m_asCollisions2[j].m_pEntity1 =
						m_sCollisionManager.m_asCollisions1[index].m_pEntity1;
					m_sCollisionManager.m_asCollisions2[j].m_pEntity2 =
						m_sCollisionManager.m_asCollisions1[index].m_pEntity2;
					m_sCollisionManager.m_asCollisions2[j].m_bSurface1 =
						m_sCollisionManager.m_asCollisions1[index].m_bSurface1;
					m_sCollisionManager.m_asCollisions2[j].m_bSurface2 =
						m_sCollisionManager.m_asCollisions1[index].m_bSurface2;
					break;
				}
			}
			SetUpOneShotCollisionSound(m_sCollisionManager.m_asCollisions1[index]);
			SetUpLoopingCollisionSound(m_sCollisionManager.m_asCollisions1[index], j);
		}
	}
	m_sCollisionManager.Reset();
}

static const uint32 gOneShotCol[35] = { SFX_COL_TARMAC_1, SFX_COL_TARMAC_1, SFX_COL_GRASS_1, SFX_COL_GRAVEL_1,
	SFX_COL_MUD_1, SFX_COL_TARMAC_1, SFX_COL_CAR_1, SFX_COL_GRASS_1, SFX_COL_SCAFFOLD_POLE_1, SFX_COL_GARAGE_DOOR_1,
	SFX_COL_CAR_PANEL_1, SFX_COL_THICK_METAL_PLATE_1, SFX_COL_SCAFFOLD_POLE_1, SFX_COL_LAMP_POST_1, SFX_COL_HYDRANT_1,
	SFX_COL_HYDRANT_1, SFX_COL_METAL_CHAIN_FENCE_1, SFX_COL_PED_1, SFX_COL_SAND_1, SFX_SPLASH_1, SFX_COL_WOOD_CRATES_1,
	SFX_COL_WOOD_BENCH_1, SFX_COL_WOOD_SOLID_1, SFX_COL_GRASS_1, SFX_COL_GRASS_1, SFX_COL_VEG_1, SFX_COL_TARMAC_1,
	SFX_COL_CONTAINER_1, SFX_COL_NEWS_VENDOR_1, SFX_TYRE_BUMP, SFX_COL_CARDBOARD_1, SFX_COL_TARMAC_1, SFX_COL_GATE,
	SFX_COL_SAND_1, SFX_COL_TARMAC_1 };

void
cAudioManager::SetUpOneShotCollisionSound(const cAudioCollision &col)
{
	uint8 s1, s2;
	uint8 emittingVol;
	float ratio;
	static uint16 counter = 44;
	for (uint8 i = 0; i < 2; i++) {
		if (i == 0) {
			s1 = col.m_bSurface1;
			s2 = col.m_bSurface2;
		} else {
			s1 = col.m_bSurface2;
			s2 = col.m_bSurface1;
		}
		ratio = GetCollisionOneShotRatio(s1, col.m_fIntensity1);
		if (s1 == SURFACE_CAR && s2 == SURFACE_PED)
			ratio /= 4.0f;
		if (s1 == SURFACE_CAR && ratio < 0.6f) {
			s1 = SURFACE_CAR_PANEL;
			ratio = Min(1.0f, 2.0f * ratio);
		}
		if (s1 == SURFACE_LAMP_POST && ratio < 0.8f)
			ratio = 0.8f;
		if ((s1 == SURFACE_FIRE_HYDRANT || s1 == SURFACE_METAL_CHAIN_FENCE || s1 == SURFACE_LAMP_POST) &&
			s2 == SURFACE_PED)
			ratio = 0.2f;
		if (s1 == SURFACE_PED)
			emittingVol = 127;
		else
			emittingVol = 40.0f * ratio;
		if (emittingVol) {
			m_sQueueSample.m_fDistance = Sqrt(col.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(emittingVol, 50.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				uint32 offset = 0, base = 0;
				m_sQueueSample.m_nSampleIndex = gOneShotCol[s1];
				switch (m_sQueueSample.m_nSampleIndex) {
				case SFX_COL_CAR_PANEL_1:
					base = 0;
					offset = (m_anRandomTable[0] + i) % 6;
					m_sQueueSample.m_nSampleIndex += offset;
					break;
				case SFX_COL_CAR_1:
					base = 6;
					offset = (m_anRandomTable[1] + i) % 5;
					m_sQueueSample.m_nSampleIndex += offset;
					break;
				case SFX_COL_NEWS_VENDOR_1:
					base = 11;
					offset = (m_anRandomTable[2] + i) % 3;
					m_sQueueSample.m_nSampleIndex += offset;
					break;
				case SFX_COL_TARMAC_1:
					base = 14;
					offset = (m_anRandomTable[3] + i) % 5;
					m_sQueueSample.m_nSampleIndex += offset;
					break;
				case SFX_COL_PED_1:
					base = 19;
					offset = (m_anRandomTable[4] + i) % 2;
					m_sQueueSample.m_nSampleIndex += offset;
					break;
				case SFX_COL_METAL_CHAIN_FENCE_1:
					base = 21;
					offset = (m_anRandomTable[3] + i) % 4;
					m_sQueueSample.m_nSampleIndex += offset;
					break;
				case SFX_COL_VEG_1:
					base = 25;
					offset = (m_anRandomTable[2] + i) % 5;
					m_sQueueSample.m_nSampleIndex += offset;
					break;
				case SFX_COL_WOOD_BENCH_1:
					base = 30;
					offset = (m_anRandomTable[1] + i) % 4;
					m_sQueueSample.m_nSampleIndex += offset;
					break;
				case SFX_COL_LAMP_POST_1:
					base = 34;
					offset = 0;
					break;
				case SFX_COL_CARDBOARD_1:
					base = 35;
					offset = (m_anRandomTable[3] + i) % 2;
					m_sQueueSample.m_nSampleIndex += offset;
					break;
				case SFX_COL_WOOD_CRATES_1:
					base = 37;
					offset = (m_anRandomTable[4] + i) % 4;
					m_sQueueSample.m_nSampleIndex += offset;
					break;
				}
				unk_2B4A30(base + offset);
				switch (s1) {
				case SURFACE_WATER:
					m_sQueueSample.m_nFrequency =
						2 * SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
					break;
				case SURFACE_GIRDER: m_sQueueSample.m_nFrequency = 8819; break;
				case SURFACE_GLASS: m_sQueueSample.m_nFrequency = 13500; break;
				case SURFACE_PLASTIC: m_sQueueSample.m_nFrequency = 8000; break;
				case SURFACE_RUBBER: m_sQueueSample.m_nFrequency = 6000; break;
				default:
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
					break;
				}
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency / 16);
				m_sQueueSample.m_nCounter = counter++;
				if (counter >= 255)
					counter = 44;
				m_sQueueSample.m_vecPos = col.m_vecPosition;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_MaxDistance = 50.0f;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = FALSE;
				if (col.m_pEntity1 == (CEntity *)FindPlayerPed() || col.m_pEntity2 == (CEntity *)FindPlayerPed())
					AddSampleToRequestedQueue();
				else if (s1 != SURFACE_PED && s2 != SURFACE_PED)
					AddSampleToRequestedQueue();
			}
		}
	}
}

void
cAudioManager::SetUpLoopingCollisionSound(const cAudioCollision &col, uint8 counter)
{
	if (col.m_fIntensity2 > 0.0016f) {
		uint8 emittingVol = SetLoopingCollisionRequestedSfxFreqAndGetVol(col);
		if (emittingVol) {
			m_sQueueSample.m_fDistance = Sqrt(col.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(emittingVol, 50.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = counter;
				m_sQueueSample.m_vecPos = col.m_vecPosition;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 7;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_MaxDistance = 50.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 5;
				m_sQueueSample.m_bReflections = FALSE;
				AddSampleToRequestedQueue();
			}
		}
	}
}

uint8
cAudioManager::SetLoopingCollisionRequestedSfxFreqAndGetVol(const cAudioCollision &audioCollision)
{
	uint8 vol;
	float ratio;
	if (audioCollision.m_bSurface1 == SURFACE_GRASS || audioCollision.m_bSurface2 == SURFACE_GRASS ||
		audioCollision.m_bSurface1 == SURFACE_HEDGE || audioCollision.m_bSurface2 == SURFACE_HEDGE) {
		ratio = GetCollisionRatio(audioCollision.m_fIntensity2, 0.0001f, 0.09f, 0.0899f);
		m_sQueueSample.m_nSampleIndex = SFX_RAIN;
		m_sQueueSample.m_nFrequency = 13000.0f * ratio;
		m_sQueueSample.m_nFrequency += 35000;
		vol = 55.0f * ratio;
	} else if (audioCollision.m_bSurface1 == SURFACE_WATER || audioCollision.m_bSurface2 == SURFACE_WATER) {
		ratio = GetCollisionRatio(audioCollision.m_fIntensity2, 0.0001f, 0.09f, 0.0899f);
		m_sQueueSample.m_nSampleIndex = SFX_BOAT_WATER_LOOP;
		m_sQueueSample.m_nFrequency = 6050.0f * ratio;
		m_sQueueSample.m_nFrequency += 16000;
		vol = 30.0f * ratio;
	} else if (audioCollision.m_bSurface1 == SURFACE_GRAVEL || audioCollision.m_bSurface2 == SURFACE_GRAVEL ||
		audioCollision.m_bSurface1 == SURFACE_MUD_DRY || audioCollision.m_bSurface2 == SURFACE_MUD_DRY ||
		audioCollision.m_bSurface1 == SURFACE_SAND || audioCollision.m_bSurface2 == SURFACE_SAND ||
		audioCollision.m_bSurface1 == SURFACE_SAND_BEACH || audioCollision.m_bSurface2 == SURFACE_SAND_BEACH) {
		ratio = GetCollisionRatio(audioCollision.m_fIntensity2, 0.0001f, 0.09f, 0.0899f);
		m_sQueueSample.m_nSampleIndex = SFX_GRAVEL_SKID;
		m_sQueueSample.m_nFrequency = 2000.0f * ratio;
		m_sQueueSample.m_nFrequency += 4000;
		vol = 55.0f * ratio;
	} else if (audioCollision.m_bSurface1 == SURFACE_PED || audioCollision.m_bSurface2 == SURFACE_PED) {
		return 0;
	} else {
		ratio = GetCollisionRatio(audioCollision.m_fIntensity2, 0.0001f, 0.09f, 0.0899f);
		m_sQueueSample.m_nSampleIndex = SFX_SCRAPE_CAR_1;
		m_sQueueSample.m_nFrequency = 3000.0f * ratio;
		m_sQueueSample.m_nFrequency += 10000;
		vol = 30.0f * ratio;
	}
	if (audioCollision.m_nBaseVolume < 2)
		vol = vol * audioCollision.m_nBaseVolume / 2;
	return vol;
}

float
cAudioManager::GetCollisionOneShotRatio(uint32 a, float b)
{
	switch (a) {
	case SURFACE_DEFAULT:
	case SURFACE_TARMAC:
	case SURFACE_PAVEMENT:
	case SURFACE_STEEP_CLIFF:
	case SURFACE_TRANSPARENT_STONE:
	case SURFACE_CONCRETE_BEACH: return GetCollisionRatio(b, 10.0f, 60.0f, 50.0f);
	case SURFACE_GRASS:
	case SURFACE_CARDBOARDBOX: return GetCollisionRatio(b, 0.0f, 2.0f, 2.0f);
	case SURFACE_GRAVEL: return GetCollisionRatio(b, 0.0f, 2.0f, 2.0f);
	case SURFACE_MUD_DRY: return GetCollisionRatio(b, 0.0f, 2.0f, 2.0f);
	case SURFACE_RUBBER:
	case SURFACE_WHEELBASE: return GetCollisionRatio(b, 0.0f, 10.0f, 10.0f);
	case SURFACE_GARAGE_DOOR: return GetCollisionRatio(b, 20.0f, 100.0f, 80.0f);
	case SURFACE_CAR_PANEL: return GetCollisionRatio(b, 0.0f, 4.0f, 4.0f);
	case SURFACE_TRANSPARENT_CLOTH:
	case SURFACE_THICK_METAL_PLATE: return GetCollisionRatio(b, 30.0f, 130.0f, 100.0f);
	case SURFACE_SCAFFOLD_POLE:
	case SURFACE_LAMP_POST:
	case SURFACE_METAL_GATE: return GetCollisionRatio(b, 1.0f, 10.0f, 9.0f);
	case SURFACE_FIRE_HYDRANT: return GetCollisionRatio(b, 1.0f, 15.0f, 14.0f);
	case SURFACE_GLASS:
	case SURFACE_METAL_CHAIN_FENCE: return GetCollisionRatio(b, 0.1f, 10.0f, 9.9f);
	case SURFACE_PED: return GetCollisionRatio(b, 0.0f, 20.0f, 20.0f);
	case SURFACE_SAND:
	case SURFACE_SAND_BEACH: return GetCollisionRatio(b, 0.0f, 10.0f, 10.0f);
	case SURFACE_WATER: return GetCollisionRatio(b, 0.0f, 10.0f, 10.0f);
	case SURFACE_WOOD_CRATES: return GetCollisionRatio(b, 1.0f, 4.0f, 3.0f);
	case SURFACE_WOOD_BENCH: return GetCollisionRatio(b, 0.1f, 5.0f, 4.9f);
	case SURFACE_WOOD_SOLID: return GetCollisionRatio(b, 0.1f, 40.0f, 39.9f);
	case SURFACE_PLASTIC: return GetCollisionRatio(b, 0.1f, 4.0f, 3.9f);
	case SURFACE_HEDGE: return GetCollisionRatio(b, 0.0f, 0.5f, 0.5f);
	case SURFACE_CONTAINER: return GetCollisionRatio(b, 4.0f, 40.0f, 36.0f);
	case SURFACE_NEWS_VENDOR: return GetCollisionRatio(b, 0.0f, 5.0f, 5.0f);
	case SURFACE_CAR: return GetCollisionRatio(b, 6.0f, 50.0f, 44.0f);
	case SURFACE_GIRDER: return GetCollisionRatio(b, 8.0f, 50.0f, 42.0f);
	}
	return 0.0f;
}

float
cAudioManager::GetCollisionRatio(float a, float b, float c, float d)
{
	if (a > b) {
		if (a > c)
			a = c;
		return (a - b) / d;
	}
	return 0.0f;
}

void
cAudioManager::unk_2B4A30(uint32)
{
}
