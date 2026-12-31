// cAudioManager: what the single things of the game sound like. This file: start and end, entities, player, explosions,
// fires, script objects, weather, front end, garages, bridge, mission audio. Vehicles: AudioVehicles.cpp; pedestrians:
// AudioPeds.cpp and AudioPedTalk.cpp (one source file in the original)
#include "audiomanager.h"
#include "audioscriptobject.h"
#include "musicmanager.h"
#include "sampman.h"
#include "dmaudio.h"
#include "camera.h"
#include "fire.h"
#include "explosion.h"
#include "surface.h"
#include "bridge.h"
#include "garages.h"
#include "object.h"
#include "ZoneCull.h"
#include "projectileinfo.h"
#include "windmodifiers.h"
#include "watercannon.h"
#include "ped.h"
#include "playerinfo.h"
#include "timer.h"
#include "weather.h"
#include "world.h"
class CGame {
public:
	static int32 currArea;
}; // see MusicManager.cpp

void
cAudioManager::PostInitialiseGameSpecificSetup()
{
	m_nFireAudioEntity = CreateEntity(AUDIOTYPE_FIRE, &gFireManager);
	if (m_nFireAudioEntity >= 0)
		SetEntityStatus(m_nFireAudioEntity, TRUE);
	m_nCollisionEntity = CreateEntity(AUDIOTYPE_COLLISION, (void *)1);
	if (m_nCollisionEntity >= 0)
		SetEntityStatus(m_nCollisionEntity, TRUE);
	m_nFrontEndEntity = CreateEntity(AUDIOTYPE_FRONTEND, (void *)1);
	if (m_nFrontEndEntity >= 0)
		SetEntityStatus(m_nFrontEndEntity, TRUE);
	m_nProjectileEntity = CreateEntity(AUDIOTYPE_PROJECTILE, (void *)1);
	if (m_nProjectileEntity >= 0)
		SetEntityStatus(m_nProjectileEntity, TRUE);
	m_nWaterCannonEntity = CreateEntity(AUDIOTYPE_WATERCANNON, (void *)1);
	if (m_nWaterCannonEntity >= 0)
		SetEntityStatus(m_nWaterCannonEntity, TRUE);
	m_nPoliceChannelEntity = CreateEntity(AUDIOTYPE_POLICERADIO, (void *)1);
	if (m_nPoliceChannelEntity >= 0)
		SetEntityStatus(m_nPoliceChannelEntity, TRUE);
	m_nEscalatorEntity = CreateEntity(AUDIOTYPE_ESCALATOR, (void *)1);
	if (m_nEscalatorEntity >= 0)
		SetEntityStatus(m_nEscalatorEntity, TRUE);
	m_nExtraSoundsEntity = CreateEntity(AUDIOTYPE_EXTRA_SOUNDS, (void *)1);
	if (m_nExtraSoundsEntity >= 0)
		SetEntityStatus(m_nExtraSoundsEntity, TRUE);
	m_nBridgeEntity = CreateEntity(AUDIOTYPE_BRIDGE, (void *)1);
	if (m_nBridgeEntity >= 0)
		SetEntityStatus(m_nBridgeEntity, TRUE);
	for (int32 i = 0; i < MISSION_AUDIO_SLOTS; i++) {
		m_nMissionAudioSampleIndex[i] = NO_SAMPLE;
		m_nMissionAudioLoadingStatus[i] = LOADING_STATUS_NOT_LOADED;
		m_nMissionAudioPlayStatus[i] = PLAY_STATUS_STOPPED;
		m_bIsMissionAudioPlaying[i] = FALSE;
		m_bIsMissionAudioAllowedToPlay[i] = FALSE;
		m_bIsMissionAudio2D[i] = TRUE;
		m_nMissionAudioFramesToPlay[i] = 0;
		m_bIsMissionAudioPhoneCall[i] = FALSE;
		m_nGlobalSfxVolumeMultiplier = MAX_VOLUME;
		unk_6C40[i] = NO_SAMPLE;
		unk_6C48[i] = 0;
	}
	ResetAudioLogicTimers(CTimer::m_snTimeInMilliseconds);
	m_bIsPlayerShutUp = FALSE;
	m_nPlayerMood = 0;
	m_nPlayerMoodTimer = 0;
}

void
cAudioManager::PreTerminateGameSpecificShutdown()
{
	if (m_nBridgeEntity >= 0) {
		DestroyEntity(m_nBridgeEntity);
		m_nBridgeEntity = AEHANDLE_NONE;
	}
	if (m_nEscalatorEntity >= 0) {
		DestroyEntity(m_nEscalatorEntity);
		m_nEscalatorEntity = AEHANDLE_NONE;
	}
	if (m_nExtraSoundsEntity >= 0) {
		DestroyEntity(m_nExtraSoundsEntity);
		m_nExtraSoundsEntity = AEHANDLE_NONE;
	}
	if (m_nPoliceChannelEntity >= 0) {
		DestroyEntity(m_nPoliceChannelEntity);
		m_nPoliceChannelEntity = AEHANDLE_NONE;
	}
	if (m_nWaterCannonEntity >= 0) {
		DestroyEntity(m_nWaterCannonEntity);
		m_nWaterCannonEntity = AEHANDLE_NONE;
	}
	if (m_nFireAudioEntity >= 0) {
		DestroyEntity(m_nFireAudioEntity);
		m_nFireAudioEntity = AEHANDLE_NONE;
	}
	if (m_nCollisionEntity >= 0) {
		DestroyEntity(m_nCollisionEntity);
		m_nCollisionEntity = AEHANDLE_NONE;
	}
	if (m_nFrontEndEntity >= 0) {
		DestroyEntity(m_nFrontEndEntity);
		m_nFrontEndEntity = AEHANDLE_NONE;
	}
	if (m_nProjectileEntity >= 0) {
		DestroyEntity(m_nProjectileEntity);
		m_nProjectileEntity = AEHANDLE_NONE;
	}
}

void
cAudioManager::PostTerminateGameSpecificShutdown()
{
}

void
cAudioManager::ResetAudioLogicTimers(uint32 timer)
{
	for (uint32 i = 0; i < m_nAudioEntitiesCount; i++) {
		if (m_asAudioEntities[m_aAudioEntityOrderList[i]].m_nType == AUDIOTYPE_PHYSICAL) {
			CPed *ped = (CPed *)m_asAudioEntities[m_aAudioEntityOrderList[i]].m_pEntity;
			if (ped->IsPed()) {
				ped->m_speech.m_lastSoundStart = timer;
				ped->m_speech.m_soundStart = timer + m_anRandomTable[0] % 3000;
			}
		}
	}
	ClearMissionAudio(0);
	ClearMissionAudio(1);
	if (m_bIsSurround)
		SampleManager.StopChannel(18);
	else
		SampleManager.StopChannel(CHANNEL_POLICE_RADIO);
}

float
cAudioManager::GetDistanceSquared(const CVector &v)
{
	CVector c;
	c = v - TheCamera.GetPosition();
	float z = c.z * 0.65f;
	return SQR(c.x) + SQR(c.y) + z * z;
}

void
cAudioManager::CalculateDistance(uint8 &distCalculated, float dist)
{
	if (!distCalculated) {
		m_sQueueSample.m_fDistance = Sqrt(dist);
		distCalculated = TRUE;
	}
}

CVehicle *
cAudioManager::FindVehicleOfPlayer()
{
	CVehicle *veh = FindPlayerVehicle();
	CPlayerPed *ped = FindPlayerPed();
	if (!veh && ped) {
		if (ped->m_attachedTo)
			veh = ped->m_attachedTo->IsVehicle() ? (CVehicle *)ped->m_attachedTo : nil;
	}
	return veh;
}

void
cAudioManager::ProcessEntity(int32 id)
{
	if (m_asAudioEntities[id].m_bStatus) {
		m_sQueueSample.m_nEntityIndex = id;
		switch ((uint32)m_asAudioEntities[id].m_nType) {
		case AUDIOTYPE_PHYSICAL:
			if (!m_bIsPaused)
				ProcessPhysical(id);
			break;
		case AUDIOTYPE_EXPLOSION:
			if (!m_bIsPaused)
				ProcessExplosions(id);
			break;
		case AUDIOTYPE_FIRE:
			if (!m_bIsPaused)
				ProcessFires(id);
			break;
		case AUDIOTYPE_SCRIPTOBJECT:
			if (!m_bIsPaused)
				ProcessScriptObject(id);
			break;
		case AUDIOTYPE_WEATHER:
			if (!m_bIsPaused) {
				if (CGame::currArea == 0 || CGame::currArea == 13)
					ProcessWeather(id);
			}
			break;
		case AUDIOTYPE_FRONTEND: ProcessFrontEnd(); break;
		case AUDIOTYPE_PROJECTILE:
			if (!m_bIsPaused)
				ProcessProjectiles();
			break;
		case AUDIOTYPE_ESCALATOR:
			if (!m_bIsPaused)
				ProcessEscalators();
			break;
		case AUDIOTYPE_BRIDGE:
			if (!m_bIsPaused)
				ProcessBridge();
			break;
		case AUDIOTYPE_EXTRA_SOUNDS:
			if (!m_bIsPaused)
				ProcessExtraSounds();
			break;
		case AUDIOTYPE_GARAGE:
			if (!m_bIsPaused)
				ProcessGarages();
			break;
		case AUDIOTYPE_FIREHYDRANT:
			if (!m_bIsPaused)
				ProcessFireHydrant();
			break;
		case AUDIOTYPE_WATERCANNON:
			if (!m_bIsPaused)
				ProcessWaterCannon(id);
			break;
		case AUDIOTYPE_COLLISION: break;
		}
	}
}

void
cAudioManager::ProcessPhysical(int32 id)
{
	CPhysical *entity = (CPhysical *)m_asAudioEntities[id].m_pEntity;
	if (entity) {
		switch ((int32)entity->GetType()) {
		case ENTITY_TYPE_VEHICLE: ProcessVehicle((CVehicle *)entity); break;
		case ENTITY_TYPE_PED: ProcessPed(entity); break;
		case ENTITY_TYPE_OBJECT: break;
		}
	}
}

struct tVehicleSampleData { // size 0x1C
	uint32 m_nAccelerationSampleIndex; // 0x00
	uint8 m_nBank; // 0x04
	uint32 m_nHornSample; // 0x08
	int32 m_nHornFrequency; // 0x0C
	uint8 m_nSirenOrAlarmSample; // 0x10
	int32 m_nSirenOrAlarmFrequency; // 0x14
	uint8 m_bDoorType; // 0x18
};
extern const tVehicleSampleData aVehicleSettings[87];

void
cAudioManager::ProcessSpecial()
{
	bool8 bEngineBankInUse = FALSE;
	if (m_bIsPaused) {
		if (!m_bWasPaused) {
			if (!SampleManager.IsSampleBankLoaded(3))
				SampleManager.LoadSampleBank(3);
		} else {
			int32 loaded = SampleManager.IsSampleBankLoaded(3);
			if (loaded != -1) {
				if (loaded == 0)
					SampleManager.LoadSampleBank(3);
			}
		}
		return;
	}
	ProcessPlayerMood();
	CVehicle *remoteVehicle = CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle;
	CPlayerPed *playerPed = FindPlayerPed();
	if (!playerPed)
		return;
	if (playerPed->m_audioEntityId >= 0 && m_asAudioEntities[playerPed->m_audioEntityId].m_bIsUsed) {
		if (playerPed->m_nPedState == PED_ENTER_CAR || playerPed->m_nPedState == PED_CARJACK || playerPed->bInVehicle ||
			remoteVehicle) {
			int32 model;
			if (remoteVehicle)
				model = remoteVehicle->m_modelIndex;
			else {
#ifndef LCS_PC
				model = (int32)playerPed->m_pMyVehicle;
				if (!model)
					return;
				model = ((CVehicle *)model)->m_modelIndex;
#else
				if (!playerPed->m_pMyVehicle)
					return;
				model = playerPed->m_pMyVehicle->m_modelIndex;
#endif
			}
			model -= 130;
			int32 loaded = SampleManager.IsSampleBankLoaded(aVehicleSettings[model].m_nBank);
			if (loaded == -1)
				;
			else if (loaded == 0) {
				for (uint32 i = 0; i < m_nActiveSamples; i++) {
					if (m_asActiveSamples[i].m_bIsBeingPlayed && m_asActiveSamples[i].m_nBankIndex == 16) {
						bEngineBankInUse = TRUE;
						break;
					}
				}
				if (!bEngineBankInUse) {
					if (remoteVehicle)
						SampleManager.LoadSampleBank(aVehicleSettings[model].m_nBank);
					else if (playerPed->m_pMyVehicle->IsVehicle()) {
						switch (playerPed->m_pMyVehicle->m_vehType) {
						case VEHICLE_TYPE_CAR:
						case VEHICLE_TYPE_BOAT:
						case VEHICLE_TYPE_BIKE: SampleManager.LoadSampleBank(aVehicleSettings[model].m_nBank); break;
						}
					}
				}
			}
		} else {
			if (m_bIsSurround)
				SampleManager.StopChannel(21);
			else
				SampleManager.StopChannel(CHANNEL_PLAYER_VEHICLE_ENGINE);
		}
	}
	if (!playerPed->bInVehicle) {
		uint8 bank;
		switch (playerPed->m_nSurfaceTouched) {
		case 2: bank = 61; break;
		case 18:
		case 33: bank = 66; break;
		case 3:
		case 4: bank = 62; break;
		case 20:
		case 21:
		case 22: bank = 63; break;
		case 6:
		case 9:
		case 10:
		case 11:
		case 12:
		case 13:
		case 14:
		case 15:
		case 16:
		case 27:
		case 28: bank = 64; break;
		case 19: bank = 65; break;
		default: bank = 0; break;
		}
		if (bank != 0 && m_nPlayerFootstepBank != bank) {
			if (LoadBankIfNecessary(bank))
				m_nPlayerFootstepBank = bank;
		}
	}
}

void
cAudioManager::ProcessExplosions(int32)
{
	uint32 type;
	float distSquared, maxDistSquared;
	for (uint8 i = 0; i < 48; i++) {
		if (CExplosion::DoesExplosionMakeSound(i) && CExplosion::GetExplosionActiveCounter(i) == 1) {
			CExplosion::ResetExplosionActiveCounter(i);
			type = CExplosion::GetExplosionType(i);
			switch (type) {
			case EXPLOSION_GRENADE:
			case EXPLOSION_ROCKET:
			case 9:
			case 10:
				m_sQueueSample.m_MaxDistance = 200.0f;
				maxDistSquared = 200.0f * 200.0f;
				m_sQueueSample.m_nSampleIndex = 167;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 19000;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bReflections = TRUE;
				break;
			case 8:
			case 11:
				m_sQueueSample.m_MaxDistance = 200.0f;
				maxDistSquared = 200.0f * 200.0f;
				m_sQueueSample.m_nSampleIndex = 266;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 12347;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bReflections = TRUE;
				break;
			case EXPLOSION_MOLOTOV:
				m_sQueueSample.m_MaxDistance = 150.0f;
				maxDistSquared = 150.0f * 150.0f;
				m_sQueueSample.m_nSampleIndex = 168;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 19000;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bReflections = FALSE;
				break;
			default:
				m_sQueueSample.m_MaxDistance = 200.0f;
				maxDistSquared = 200.0f * 200.0f;
				m_sQueueSample.m_nSampleIndex = 166;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 19500;
				if (type == EXPLOSION_HELI)
					m_sQueueSample.m_nFrequency = 8 * m_sQueueSample.m_nFrequency / 10;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				break;
			}
			m_sQueueSample.m_vecPos = *CExplosion::GetExplosionPosition(i);
			distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
			if (distSquared < maxDistSquared) {
				m_sQueueSample.m_fDistance = Sqrt(distSquared);
				m_sQueueSample.m_nVolume =
					ComputeVolume(MAX_VOLUME, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = i;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 1;
					m_sQueueSample.m_bStatic = TRUE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	}
}

void
cAudioManager::ProcessFires(int32)
{
	bool distCalculated = false;
	uint8 vol;
	CEntity *entity;
	float distSquared, maxDistSquared;
	for (uint8 i = 0; i < 40; i++) {
		if (gFireManager.m_aFires[i].m_bIsOngoing && gFireManager.m_aFires[i].m_bAudioSet) {
			entity = gFireManager.m_aFires[i].m_pEntity;
			if (!entity) {
				m_sQueueSample.m_MaxDistance = 80.0f;
				vol = 80;
				maxDistSquared = 80.0f * 80.0f;
				m_sQueueSample.m_nSampleIndex = 71;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(71);
				m_sQueueSample.m_nFrequency += i * (m_sQueueSample.m_nFrequency >> 8);
				m_sQueueSample.m_nPriority = 8;
			} else {
				switch (entity->GetType()) {
				case ENTITY_TYPE_BUILDING:
					m_sQueueSample.m_MaxDistance = 80.0f;
					m_sQueueSample.m_nSampleIndex = 71;
					m_sQueueSample.m_nFrequency = 8 * SampleManager.GetSampleBaseFrequency(71) / 10;
					maxDistSquared = 80.0f * 80.0f;
					vol = 100;
					m_sQueueSample.m_nFrequency += i * (m_sQueueSample.m_nFrequency >> 8);
					m_sQueueSample.m_nPriority = 6;
					break;
				case ENTITY_TYPE_PED:
					m_sQueueSample.m_MaxDistance = 25.0f;
					m_sQueueSample.m_nSampleIndex = 239;
					maxDistSquared = 25.0f * 25.0f;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(239);
					m_sQueueSample.m_nPriority = 10;
					vol = 60;
					m_sQueueSample.m_nFrequency += i * (m_sQueueSample.m_nFrequency >> 8);
					break;
				default:
					m_sQueueSample.m_MaxDistance = 80.0f;
					m_sQueueSample.m_nSampleIndex = 71;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(71);
					m_sQueueSample.m_nPriority = 8;
					vol = 80;
					maxDistSquared = 80.0f * 80.0f;
					m_sQueueSample.m_nFrequency += i * (m_sQueueSample.m_nFrequency >> 8);
					break;
				}
			}
			m_sQueueSample.m_vecPos = gFireManager.m_aFires[i].m_vecPos;
			distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
			if (distSquared < maxDistSquared &&
				!distCalculated) { // like this in the original: only the first audible fire of a frame
				m_sQueueSample.m_fDistance = Sqrt(distSquared);
				m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = i;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_nFramesToPlay = 10;
					distCalculated = true;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
			if (gFireManager.m_aFires[i].m_bExtinguishedWithWater) {
				gFireManager.m_aFires[i].m_bExtinguishedWithWater = FALSE;
				vol = 100.0f * gFireManager.m_aFires[i].m_fWaterExtinguishCountdown;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nSampleIndex = 211;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_nFrequency = 19591;
					m_sQueueSample.m_nFramesToPlay = 10;
					m_sQueueSample.m_nFrequency += i * (m_sQueueSample.m_nFrequency >> 8);
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_nPriority = 9;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_bReflections = FALSE;
					m_sQueueSample.m_nCounter = i + 40;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	}
}

void
cAudioManager::ProcessWaterCannon(int32)
{
	float distSquared;
	for (uint8 i = 0; i < 3; i++) {
		if (CWaterCannons::IsActive(i)) {
			int16 current = CWaterCannons::aCannons[i].m_nCur;
			m_sQueueSample.m_vecPos = CWaterCannons::aCannons[i].m_avecPos[current];
			distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
			if (distSquared < 60.0f * 60.0f) {
				m_sQueueSample.m_fDistance = Sqrt(distSquared);
				m_sQueueSample.m_nVolume = ComputeVolume(100, 60.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_MaxDistance = 60.0f;
					m_sQueueSample.m_nSampleIndex = 201;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = 15591;
					m_sQueueSample.m_nPriority = 5;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_nCounter = i;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_bReflections = FALSE;
					m_sQueueSample.m_nFramesToPlay = 8;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	}
}

void
cAudioManager::ProcessScriptObject(int32 id)
{
	cAudioScriptObject *entity = (cAudioScriptObject *)m_asAudioEntities[id].m_pEntity;
	if (entity) {
		m_sQueueSample.m_vecPos = entity->Posn;
		if (m_asAudioEntities[id].m_AudioEvents == 1)
			ProcessOneShotScriptObject(m_asAudioEntities[id].m_awAudioEvent[0]);
		else
			ProcessLoopingScriptObject(entity->AudioId);
	}
}

// The numbers are those of eScriptSounds up to 34; the later ones differ from Vice City
void
cAudioManager::ProcessOneShotScriptObject(uint8 sound)
{
	float maxDistSquared;
	CPlayerPed *playerPed;
	uint8 vol;
	static uint8 iSound = 0;
	switch (sound) {
	case 35:
		if (SampleManager.IsSampleBankLoaded(35) != LOADING_STATUS_LOADED)
			return;
		m_sQueueSample.m_MaxDistance = 1000.0f;
		m_sQueueSample.m_nSampleIndex = 5598;
		m_sQueueSample.m_nBankIndex = 35;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(35);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = TRUE;
		m_sQueueSample.m_bReflections = FALSE;
		vol = 100;
		maxDistSquared = 1000.0f * 1000.0f;
		break;
	case 18:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 21;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 52:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 6;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 53:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 7;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 54:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 8;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 55:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 155;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 56:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 156;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 57:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 157;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 58:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 158;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 59:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 159;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 60:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 157;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 61:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 160;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 62:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 161;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 63:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 162;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 64:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 99;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 0:
		m_sQueueSample.m_MaxDistance = 80.0f;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_nSampleIndex = 4;
		m_sQueueSample.m_nFrequency = 14000;
		vol = 90;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 65:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 99;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 66:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 241;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 67:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 272;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 68:
		m_sQueueSample.m_MaxDistance = 70.0f;
		m_sQueueSample.m_nSampleIndex = 184;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 100;
		maxDistSquared = 70.0f * 70.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 69:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = 185;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 50;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 81:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = 312;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = RandomDisplacement(1500) + 18600;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 20 + 80;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case 82:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = 35;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = RandomDisplacement(1500) + 18600;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 20 + 80;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case 83:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 5 + 103;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 30 + 70;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case 84:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = 300;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(300);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 30 + 60;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case 85:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = 200;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(200);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
		m_sQueueSample.m_nPriority = 5;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 30 + 60;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case 86:
		playerPed = FindPlayerPed();
		if (playerPed) {
			switch (playerPed->m_nSurfaceTouched) {
			case SURFACE_WATER: return;
			case 2:
			case 3:
			case 4:
			case 8:
			case 17:
			case 18:
			case 23:
			case 25:
			case 33: goto softGround;
			default: break;
			}
		}
		m_sQueueSample.m_nSampleIndex = 29;
		m_sQueueSample.m_nFrequency = RandomDisplacement(1500) + 30000;
		m_sQueueSample.m_nPriority = 15;
		goto footstep;
	case 87:
	softGround:
		m_sQueueSample.m_nSampleIndex = 30;
		m_sQueueSample.m_nFrequency = RandomDisplacement(600) + 10600;
		m_sQueueSample.m_nPriority = 18;
	footstep:
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_MaxDistance = 10.0f;
		maxDistSquared = 10.0f * 10.0f;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 7 + 10;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case 12:
	case 72:
	case 73:
	case 74:
		m_sQueueSample.m_MaxDistance = 35.0f;
		maxDistSquared = 35.0f * 35.0f;
		m_sQueueSample.m_nSampleIndex = m_anRandomTable[iSound % 5] % 3 + 31;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
		m_sQueueSample.m_nPriority = 9;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 20 + 90;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case 76:
		m_sQueueSample.m_MaxDistance = 80.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nSampleIndex = 236;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(236);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		vol = 80;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case 77:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = 191;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(191);
		m_sQueueSample.m_nPriority = 3;
		vol = 70;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case 78:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = 191;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(191);
		m_sQueueSample.m_nPriority = 3;
		vol = 60;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case 79:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = 186;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(186);
		m_sQueueSample.m_nPriority = 3;
		vol = 70;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case 80:
		m_sQueueSample.m_MaxDistance = 55.0f;
		maxDistSquared = 55.0f * 55.0f;
		m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + 187;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = RandomDisplacement(2000) + 19000;
		m_sQueueSample.m_nPriority = 9;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = RandomDisplacement(11) + 25;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_MALE_AMBULANCE_OUCH: {
		cPedParams male;
		male.m_pPed = nil;
		male.m_bDistanceCalculated = FALSE;
		male.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
		SetupPedComments(male, SOUND_INJURED_PED_MALE_OUCH);
	}
		return;
	case SCRIPT_SOUND_FEMALE_AMBULANCE_OUCH: {
		cPedParams female;
		female.m_pPed = nil;
		female.m_bDistanceCalculated = FALSE;
		female.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
		SetupPedComments(female, SOUND_INJURED_PED_FEMALE);
	}
		return;
	case SCRIPT_SOUND_POLICE_CELL_DOOR_CLUNK:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = 116;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 10600;
		m_sQueueSample.m_nFrequency += RandomDisplacement(331);
		vol = 60;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_GARAGE_DOOR_CLUNK:
		m_sQueueSample.m_MaxDistance = 80.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nSampleIndex = 109;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 22000;
		m_sQueueSample.m_nFrequency += RandomDisplacement(687);
		vol = 60;
		m_sQueueSample.m_nPriority = 4;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	default: return;
	}
	float distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (distSquared < maxDistSquared) {
		m_sQueueSample.m_fDistance = Sqrt(distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = iSound++;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bStatic = TRUE;
			AudioManager.AddSampleToRequestedQueue(1);
		}
	}
}

void
cAudioManager::ProcessLoopingScriptObject(uint8 sound)
{
	uint8 vol;
	float maxDistSquared;
	switch (sound) {
	case 36:
		m_sQueueSample.m_nSampleIndex = 5609;
		m_sQueueSample.m_nBankIndex = 42;
		goto building;
	case 37:
		m_sQueueSample.m_nSampleIndex = 5610;
		m_sQueueSample.m_nBankIndex = 43;
		goto building;
	case 38:
		m_sQueueSample.m_nSampleIndex = 5611;
		m_sQueueSample.m_nBankIndex = 44;
		goto building;
	case 39:
		m_sQueueSample.m_nSampleIndex = 5612;
		m_sQueueSample.m_nBankIndex = 45;
		goto building;
	case 40:
		if (MusicManager.m_nPlayingTrack == 18)
			return;
		m_sQueueSample.m_nSampleIndex = 5613;
		m_sQueueSample.m_nBankIndex = 46;
		MusicManager.SetMalibuClubTrackPos(40);
		goto building;
	case 41:
		if (MusicManager.m_nPlayingTrack == 18)
			return;
		m_sQueueSample.m_nSampleIndex = 5614;
		m_sQueueSample.m_nBankIndex = 47;
		MusicManager.SetMalibuClubTrackPos(41);
		goto building;
	case 42:
		if (MusicManager.m_nPlayingTrack == 18)
			return;
		m_sQueueSample.m_nSampleIndex = 5615;
		m_sQueueSample.m_nBankIndex = 48;
		MusicManager.SetMalibuClubTrackPos(42);
		goto building;
	case 43:
		if (MusicManager.m_nPlayingTrack == 17)
			return;
		m_sQueueSample.m_nSampleIndex = 5616;
		m_sQueueSample.m_nBankIndex = 49;
		MusicManager.SetStripClubTrackPos(43);
		goto building;
	case 44:
		if (MusicManager.m_nPlayingTrack == 17)
			return;
		m_sQueueSample.m_nSampleIndex = 5617;
		m_sQueueSample.m_nBankIndex = 50;
		MusicManager.SetStripClubTrackPos(44);
		goto building;
	case 45:
		if (MusicManager.m_nPlayingTrack == 17)
			return;
		m_sQueueSample.m_nSampleIndex = 5618;
		m_sQueueSample.m_nBankIndex = 51;
		MusicManager.SetStripClubTrackPos(45);
		goto building;
	case 46:
		m_sQueueSample.m_nSampleIndex = 5619;
		m_sQueueSample.m_nBankIndex = 52;
	building:
		m_sQueueSample.m_MaxDistance = 80.0f;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 15;
		m_sQueueSample.m_fSpeedMultiplier = 4.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		return;
	case SCRIPT_SOUND_SNORING_LOOP:
		m_sQueueSample.m_MaxDistance = 6.0f;
		m_sQueueSample.m_nSampleIndex = 5608;
		m_sQueueSample.m_nBankIndex = 41;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(5608);
		m_sQueueSample.m_nPriority = 6;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 3.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		return;
	case SCRIPT_SOUND_BANK_ALARM_LOOP:
		m_sQueueSample.m_MaxDistance = 80.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nSampleIndex = 4;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(5607);
		vol = 90;
		m_sQueueSample.m_nPriority = 2;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_POLICE_CELL_DOOR_SLIDING_LOOP:
	case SCRIPT_SOUND_GARAGE_DOOR_SLIDING_LOOP:
		m_sQueueSample.m_MaxDistance = 80.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nSampleIndex = 183;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(183);
		vol = 127;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_SHOOTING_RANGE_TARGET_MOVING_LOOP:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = 290;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(290);
		vol = 60;
		m_sQueueSample.m_nPriority = 4;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_NEW_WATERFALL:
		m_sQueueSample.m_MaxDistance = 80.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nSampleIndex = 18;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20812;
		vol = 30;
		m_sQueueSample.m_nPriority = 4;
		m_sQueueSample.m_nFramesToPlay = 9;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	default: return;
	}
	float distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (distSquared < maxDistSquared) {
		m_sQueueSample.m_fDistance = Sqrt(distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue(1);
		}
	}
}

void
cAudioManager::ProcessWeather(int32 id)
{
	float x, y, modifier, wind;
	static uint8 iSound = 0;
	if (m_asAudioEntities[id].m_AudioEvents > 0 && m_asAudioEntities[id].m_awAudioEvent[0] == SOUND_LIGHTNING) {
		if (m_asAudioEntities[id].m_afVolume[0] < 10.0f) {
			m_sQueueSample.m_nSampleIndex = 167;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = RandomDisplacement(700) + 3500;
			m_sQueueSample.m_nVolume = (int32)(m_asAudioEntities[id].m_afVolume[0] * 2.0f) + 65;
		} else {
			m_sQueueSample.m_nSampleIndex = 166;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = RandomDisplacement(700) + 3500;
			m_sQueueSample.m_nVolume = (int32)((m_asAudioEntities[id].m_afVolume[0] - 10.0f) * 3.0f) + 80;
		}
		if (TheCamera.SoundDistUp < 20.0f)
			m_sQueueSample.m_nVolume >>= 1;
		if (iSound == 4)
			iSound = 0;
		m_sQueueSample.m_nCounter = iSound++;
		m_sQueueSample.m_bIs2D = TRUE;
		m_sQueueSample.m_nPan = m_anRandomTable[2] % 16 + 55;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_bReflections = FALSE;
		m_sQueueSample.m_bStatic = TRUE;
		AudioManager.AddSampleToRequestedQueue();
	}
	if (CWeather::Rain > 0.0f && (!CCullZones::CamNoRain() || !CCullZones::PlayerNoRain())) {
		m_sQueueSample.m_nSampleIndex = 258;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(258);
		m_sQueueSample.m_nVolume = 25.0f * CWeather::Rain;
		m_sQueueSample.m_nCounter = 4;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_nPan = 63;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		m_sQueueSample.m_bIs2D = TRUE;
		m_sQueueSample.m_nFramesToPlay = 30;
		AudioManager.AddSampleToRequestedQueue();
	}
	x = 0.0f;
	y = 0.0f;
	CWindModifiers::FindWindModifier(TheCamera.GetPosition(), &x, &y);
	if (x < 0.0f)
		x = -x;
	if (y < 0.0f)
		y = -y;
	if (y < x)
		modifier = x;
	else
		modifier = y;
	modifier *= 10.0f;
	if (modifier > 1.0f)
		modifier = 1.0f;
	if (CWeather::Wind < modifier)
		wind = modifier;
	else
		wind = CWeather::Wind;
	if (wind > 0.0f && CObject::fDistToNearestTree < 75.0f) {
		m_sQueueSample.m_nSampleIndex = 232;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(232);
		float treeWind = wind / 75.0f;
		m_sQueueSample.m_nVolume =
			treeWind * ((75.0f - CObject::fDistToNearestTree) * (m_anRandomTable[1] % 10 + 45.0f));
		m_sQueueSample.m_bReflections = FALSE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_bStatic = FALSE;
		m_sQueueSample.m_nCounter = 5;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_bIs2D = TRUE;
		m_sQueueSample.m_nFramesToPlay = 7;
		m_sQueueSample.m_nPan = 63;
		AudioManager.AddSampleToRequestedQueue();
		CObject::fDistToNearestTree = 999999.9f;
	}
}

void
cAudioManager::ProcessFrontEnd()
{
	static uint8 iSound = 0;
	static uint32 cPickupNextFrame = 0;
	static uint32 cPartMisComNextFrame = 0;
	static uint32 radioDial = 255;
	for (uint8 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		bool processedPickup = false, processedMission = false, stereo = false, center = false, menu = false,
			 staticFreq = false;
		switch (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i]) {
		case SOUND_FRONTEND_HURRICANE: m_sQueueSample.m_nSampleIndex = 202; break;
		case SOUND_RADIO_CHANGE:
			if (m_anRandomTable[1] & 1)
				m_sQueueSample.m_nSampleIndex = radioDial + 1;
			else
				m_sQueueSample.m_nSampleIndex = radioDial + 2;
			if (m_sQueueSample.m_nSampleIndex > 257)
				m_sQueueSample.m_nSampleIndex -= 3;
			radioDial = m_sQueueSample.m_nSampleIndex;
			break;
		case SOUND_BULLETTRACE_1:
		case SOUND_BULLETTRACE_2: m_sQueueSample.m_nSampleIndex = (m_anRandomTable[0] & 1) + 26; break;
		case SOUND_FRONTEND_RADIO_TURN_OFF:
		case SOUND_FRONTEND_RADIO_TURN_ON: m_sQueueSample.m_nSampleIndex = 254; break;
		case SOUND_PICKUP_BONUS:
		case 169:
		case SOUND_HUD:
			m_sQueueSample.m_nSampleIndex = 205;
			stereo = true;
			center = false;
			break;
		case SOUND_RACE_START_GO:
			m_sQueueSample.m_nSampleIndex = 194;
			stereo = true;
			center = true;
			break;
		case SOUND_RACE_START_3:
		case SOUND_RACE_START_2:
		case SOUND_RACE_START_1:
		case SOUND_PART_MISSION_COMPLETE:
			m_sQueueSample.m_nSampleIndex = 234;
			stereo = true;
			center = true;
			processedMission = true;
			break;
		case SOUND_CLOCK_TICK:
			m_sQueueSample.m_nSampleIndex = 295;
			MusicManager.unk_390 = 1;
			break;
		case SOUND_GARAGE_BOMB1_SET:
		case SOUND_GARAGE_BOMB2_SET:
		case SOUND_GARAGE_BOMB3_SET:
		case SOUND_PICKUP_WEAPON_BOUGHT:
		case SOUND_PICKUP_WEAPON:
			processedPickup = true;
			stereo = true;
			center = true;
			m_sQueueSample.m_nSampleIndex = 308;
			break;
		case SOUND_PICKUP_HIDDEN_PACKAGE:
		case SOUND_PICKUP_PACMAN_PILL:
		case SOUND_PICKUP_PACMAN_PACKAGE:
		case SOUND_PICKUP_FLOAT_PACKAGE:
			m_sQueueSample.m_nSampleIndex = 234;
			processedPickup = true;
			stereo = true;
			center = true;
			break;
		case SOUND_80:
			processedPickup = true;
			stereo = true;
			center = true;
			m_sQueueSample.m_nSampleIndex = 308;
			staticFreq = true;
			break;
		case SOUND_GARAGE_NO_MONEY:
		case SOUND_GARAGE_BAD_VEHICLE:
		case SOUND_GARAGE_BOMB_ALREADY_SET:
			stereo = true;
			center = true;
			staticFreq = true;
			m_sQueueSample.m_nSampleIndex = 308;
			break;
		case SOUND_GARAGE_OPENING:
		case SOUND_71:
		case SOUND_GARAGE_VEHICLE_DECLINED:
		case SOUND_GARAGE_VEHICLE_ACCEPTED:
			m_sQueueSample.m_nSampleIndex = 221;
			processedPickup = true;
			stereo = true;
			break;
		case SOUND_PICKUP_HEALTH:
		case SOUND_81:
		case SOUND_PICKUP_ADRENALINE:
		case SOUND_PICKUP_ARMOUR:
		case SOUND_PICKUP_MONEY:
			m_sQueueSample.m_nSampleIndex = 221;
			processedPickup = true;
			stereo = true;
			break;
		case SOUND_EVIDENCE_PICKUP:
		case SOUND_UNLOAD_GOLD:
			m_sQueueSample.m_nSampleIndex = 221;
			processedPickup = true;
			stereo = true;
			break;
		case 205:
			m_sQueueSample.m_nSampleIndex = 13;
			stereo = false;
			center = false;
			staticFreq = false;
			break;
		case SOUND_FRONTEND_HIGHLIGHT_OPTION:
			m_sQueueSample.m_nSampleIndex = 5522;
			stereo = false;
			menu = true;
			break;
		case SOUND_FRONTEND_ENTER_OR_ADJUST:
			m_sQueueSample.m_nSampleIndex = 5518;
			stereo = false;
			menu = true;
			break;
		case SOUND_FRONTEND_BACK:
			stereo = false;
			menu = true;
			m_sQueueSample.m_nSampleIndex = 5515;
			break;
		case SOUND_FRONTEND_FAIL:
			stereo = true;
			menu = true;
			m_sQueueSample.m_nSampleIndex = 5516;
			break;
		case SOUND_FRONTEND_AUDIO_TEST:
			m_sQueueSample.m_nSampleIndex = m_anRandomTable[0] % 3 + 5519;
			menu = true;
			break;
		case SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM: m_sQueueSample.m_nSampleIndex = 164; break;
		case SOUND_WEAPON_ROCKET_SHOT_NO_ZOOM: m_sQueueSample.m_nSampleIndex = 165; break;
		case SOUND_AMMUNATION_IMRAN_ARM_BOMB: m_sQueueSample.m_nSampleIndex = 9; break;
		default: continue;
		}
		if (processedPickup) {
			if (m_FrameCounter <= cPickupNextFrame)
				continue;
			cPickupNextFrame = m_FrameCounter + 5;
		} else if (processedMission) {
			if (m_FrameCounter <= cPartMisComNextFrame)
				continue;
			cPartMisComNextFrame = m_FrameCounter + 5;
		}
		if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_FRONTEND_RADIO_TURN_OFF)
			m_sQueueSample.m_nFrequency = 28509;
		else if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_FRONTEND_RADIO_TURN_ON)
			m_sQueueSample.m_nFrequency = 32000;
		else if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_BULLETTRACE_1 ||
			m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_BULLETTRACE_2) {
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
		} else if (staticFreq)
			m_sQueueSample.m_nFrequency = 5382;
		else {
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			if (m_sQueueSample.m_nSampleIndex >= 255 && m_sQueueSample.m_nSampleIndex <= 257)
				m_sQueueSample.m_nFrequency += RandomDisplacement(1500);
		}
		m_sQueueSample.m_nVolume = MAX_VOLUME;
		if (m_sQueueSample.m_nSampleIndex == 202 && CWeather::Wind > 1.0f)
			m_sQueueSample.m_nVolume = (CWeather::Wind - 1.0f) * m_sQueueSample.m_nVolume;
		m_sQueueSample.m_nCounter = iSound++;
		m_sQueueSample.m_nLoopCount = 1;
		m_sQueueSample.m_bStatic = TRUE;
		if (menu)
			m_sQueueSample.m_nBankIndex = SFX_BANK_FRONT_END_MENU;
		else
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nPriority = 0;
		m_sQueueSample.m_bIs2D = TRUE;
		if (stereo) {
			m_sQueueSample.m_nPan = 0;
			m_sQueueSample.m_fDistance = 1.0f;
		} else {
			if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_BULLETTRACE_1) {
				m_sQueueSample.m_nPan = 20;
				m_sQueueSample.m_nVolume = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
				m_sQueueSample.m_nPriority = 10;
				m_sQueueSample.m_fDistance = 100.0f;
			} else if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_BULLETTRACE_2) {
				m_sQueueSample.m_nPan = 107;
				m_sQueueSample.m_nVolume = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
				m_sQueueSample.m_nPriority = 10;
				m_sQueueSample.m_fDistance = 100.0f;
			} else {
				m_sQueueSample.m_fDistance = 1.0f;
				m_sQueueSample.m_nPan = 63;
			}
		}
		m_sQueueSample.m_bReflections = FALSE;
		AudioManager.AddSampleToRequestedQueue();
		uint32 sample = m_sQueueSample.m_nSampleIndex;
		if (stereo) {
			m_sQueueSample.m_nSampleIndex = sample + 1;
			m_sQueueSample.m_nCounter = iSound++;
			m_sQueueSample.m_nPan = 127 - m_sQueueSample.m_nPan;
			AudioManager.AddSampleToRequestedQueue();
		}
		if (center) {
			m_sQueueSample.m_nSampleIndex = sample - 1;
			m_sQueueSample.m_nCounter = iSound++;
			m_sQueueSample.m_nPan = 63;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			AudioManager.AddSampleToRequestedQueue();
		}
	}
}

void
cAudioManager::ProcessProjectiles()
{
	uint8 vol;
	float maxDistSquared;
	for (uint8 i = 0; i < 32; i++) {
		if (CProjectileInfo::GetProjectileInfo(i)->m_bInUse) {
			switch (CProjectileInfo::GetProjectileInfo(i)->m_eWeaponType) {
			case 16:
				m_sQueueSample.m_MaxDistance = 90.0f;
				maxDistSquared = 90.0f * 90.0f;
				m_sQueueSample.m_nSampleIndex = 265;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(265);
				vol = 127;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_nFramesToPlay = 3;
				break;
			case 15:
				m_sQueueSample.m_MaxDistance = 30.0f;
				maxDistSquared = 30.0f * 30.0f;
				m_sQueueSample.m_nSampleIndex = 239;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = 32 * SampleManager.GetSampleBaseFrequency(239) / 25;
				vol = 50;
				m_sQueueSample.m_nPriority = 7;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_nFramesToPlay = 3;
				break;
			case 14:
				m_sQueueSample.m_MaxDistance = 40.0f;
				maxDistSquared = 40.0f * 40.0f;
				m_sQueueSample.m_nSampleIndex = 232;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = 13879 + i * 10;
				vol = 80;
				m_sQueueSample.m_nPriority = 7;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_nFramesToPlay = 3;
				break;
			default: continue;
			}
			m_sQueueSample.m_vecPos = CProjectileInfo::ms_apProjectile[i]->GetPosition();
			float distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
			if (distSquared < maxDistSquared) {
				m_sQueueSample.m_fDistance = Sqrt(distSquared);
				m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = i;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	}
}

void
cAudioManager::ProcessEscalators()
{
}

// The siren at both ends of the bridge while it moves
void
cAudioManager::ProcessBridge()
{
	float distSquared;
	uint32 counter = 0;
	if (CBridge::State == STATE_BRIDGE_LOCKED || CBridge::State == STATE_LIFT_PART_IS_DOWN ||
		CBridge::State == STATE_BRIDGE_ALWAYS_UNLOCKED)
		return;
	m_sQueueSample.m_vecPos.x = -123.0f;
	m_sQueueSample.m_vecPos.y = -627.0f;
	m_sQueueSample.m_vecPos.z = 41.0f;
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (distSquared < 300.0f * 300.0f) {
		m_sQueueSample.m_fDistance = Sqrt(distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(70, 300.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_nCounter = counter;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nSampleIndex = 22;
			m_sQueueSample.m_nFrequency = 12000;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bReflections = FALSE;
			m_sQueueSample.m_MaxDistance = 300.0f;
			AudioManager.AddSampleToRequestedQueue();
		}
	}
	counter++;
	m_sQueueSample.m_vecPos.x = -440.0f;
	m_sQueueSample.m_vecPos.y = -631.0f;
	m_sQueueSample.m_vecPos.z = 41.0f;
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (distSquared < 300.0f * 300.0f) {
		m_sQueueSample.m_fDistance = Sqrt(distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(70, 300.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_bReflections = FALSE;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = counter;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nSampleIndex = 22;
			m_sQueueSample.m_nFrequency = 12000;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_MaxDistance = 300.0f;
			AudioManager.AddSampleToRequestedQueue();
		}
	}
}

void
cAudioManager::ProcessExtraSounds()
{
}

void
cAudioManager::ProcessGarages()
{
	float distSquared;
	bool8 distCalculated;
	uint8 state;
	uint32 sampleIndex;
	static uint8 iSound = 32;
	//! FAKE: both are set again at the door, no reason seen
	bool8 isStatic = TRUE, reflections = TRUE;
	for (uint8 i = 0; i < CGarages::NumGarages; i++) {
		CGarage &garage = CGarages::aGarages[i];
		if (garage.m_eGarageType == GARAGE_NONE)
			continue;
		PC_ONLY(if ((garage.m_pDoor1 || garage.m_pDoor2) && !garage.IsDoorThere(garage.m_pDoor1 ? 1 : 2)) continue;)
		if (garage.m_pDoor1)
			m_sQueueSample.m_vecPos = garage.m_pDoor1->GetPosition();
		else if (garage.m_pDoor2)
			m_sQueueSample.m_vecPos = garage.m_pDoor2->GetPosition();
		else
			continue;
		distCalculated = FALSE;
		distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
		if (distSquared < 80.0f * 80.0f) {
			state = CGarages::aGarages[i].m_eGarageState;
			if (state == GS_OPENING || state == GS_CLOSING || state == GS_AFTERDROPOFF) {
				CalculateDistance(distCalculated, distSquared);
				m_sQueueSample.m_nVolume = ComputeVolume(127, 80.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					if (CGarages::aGarages[i].m_eGarageType == GARAGE_CRUSHER) {
						if (CGarages::aGarages[i].m_eGarageState == GS_AFTERDROPOFF) {
							if (m_FrameCounter & 1) {
								if (m_anRandomTable[1] & 1)
									m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + 103;
								else
									m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 6 + 108;
								m_sQueueSample.m_nFrequency =
									SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex) >> 1;
								m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
								m_sQueueSample.m_nLoopCount = 1;
								m_sQueueSample.m_bStatic = TRUE;
								m_sQueueSample.m_nCounter = iSound++;
								if (iSound < 32)
									iSound = 32;
							} else
								goto CheckGarageEvents;
						} else {
							m_sQueueSample.m_nCounter = i;
							m_sQueueSample.m_nLoopCount = 0;
							m_sQueueSample.m_nFramesToPlay = 3;
							m_sQueueSample.m_nSampleIndex = 173;
							m_sQueueSample.m_nFrequency = 6543;
							m_sQueueSample.m_bStatic = FALSE;
						}
					} else {
						m_sQueueSample.m_nCounter = i;
						m_sQueueSample.m_nSampleIndex = 183;
						m_sQueueSample.m_nFrequency = 13961;
						m_sQueueSample.m_nLoopCount = 0;
						m_sQueueSample.m_nFramesToPlay = 3;
						m_sQueueSample.m_bStatic = FALSE;
					}
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_bReflections = FALSE;
					m_sQueueSample.m_MaxDistance = 80.0f;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	CheckGarageEvents:
		for (uint8 j = 0; j < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; j++) {
			switch (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[j]) {
			case SOUND_GARAGE_DOOR_CLOSED:
			case SOUND_GARAGE_DOOR_OPENED:
				if (distSquared >= 80.0f * 80.0f)
					break;
				CalculateDistance(distCalculated, distSquared);
				m_sQueueSample.m_nVolume = ComputeVolume(60, 80.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					if (CGarages::aGarages[i].m_eGarageType == GARAGE_CRUSHER) {
						m_sQueueSample.m_nSampleIndex = 109;
						m_sQueueSample.m_nFrequency = 6735;
					} else if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[j] ==
						SOUND_GARAGE_DOOR_OPENED) {
						m_sQueueSample.m_nFrequency = 22000;
						m_sQueueSample.m_nSampleIndex = 109;
					} else {
						m_sQueueSample.m_nSampleIndex = 115;
						m_sQueueSample.m_nFrequency = 18000;
					}
					isStatic = TRUE;
					//! MAYBE: a variable of its own is needed for the match
					uint32 priority = 4;
					m_sQueueSample.m_bStatic = isStatic;
					m_sQueueSample.m_MaxDistance = 80.0f;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_fSpeedMultiplier = 0.0f;
					m_sQueueSample.m_nPriority = priority;
					reflections = TRUE;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 1;
					m_sQueueSample.m_nCounter = iSound++;
					if (iSound < 32)
						iSound = 32;
					m_sQueueSample.m_bReflections = reflections;
					AudioManager.AddSampleToRequestedQueue();
				}
				break;
			default: break;
			}
		}
	}
}

void
cAudioManager::ProcessFireHydrant()
{
	bool8 distCalculated = FALSE;
	float distSquared;
	m_sQueueSample.m_vecPos = ((CEntity *)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_pEntity)->GetPosition();
	distSquared = GetDistanceSquared(m_sQueueSample.m_vecPos);
	if (distSquared < 35.0f * 35.0f) {
		CalculateDistance(distCalculated, distSquared);
		m_sQueueSample.m_nVolume = ComputeVolume(40, 35.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_nSampleIndex = 211;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 4;
			m_sQueueSample.m_nFrequency = 15591;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
	}
}

// ---- mission audio ----

uint8 g_bMissionAudioLoadFailed[MISSION_AUDIO_SLOTS] = { FALSE, FALSE };
struct tMissionAudioName {
	const char *m_pName;
	uint32 m_nId;
};
extern const tMissionAudioName MissionAudioNameSfxAssoc[1867]; // 38E418, AudioMissionNames.cpp

#define TOUPPER(c) (islower(c) ? (c) - 32 : (c))
//! MAYBE: a helper of ours, whether the original had one is not known
static inline bool
NamesDiffer(const char *a, const char *b)
{
	while (*a) {
		char ca = TOUPPER(*a), cb = TOUPPER(*b);
		if (ca != cb)
			return true;
		a++;
		b++;
	}
	if (*b)
		return true;
	return false;
}

uint32
FindMissionAudioSfx(const char *name)
{
	for (const tMissionAudioName *assoc = MissionAudioNameSfxAssoc; assoc->m_pName; assoc++)
		if (!NamesDiffer(name, assoc->m_pName))
			return assoc->m_nId;
	return NO_SAMPLE;
}

bool8
cAudioManager::MissionScriptAudioUsesPoliceChannel(uint32)
{
	return FALSE;
}

void
cAudioManager::PreloadMissionAudio(uint8 slot, char *name)
{
	if (m_bIsInitialised && slot < MISSION_AUDIO_SLOTS) {
		uint32 sfx = FindMissionAudioSfx(name);
		if (sfx != NO_SAMPLE) {
			m_nMissionAudioSampleIndex[slot] = sfx;
			m_nMissionAudioLoadingStatus[slot] = LOADING_STATUS_NOT_LOADED;
			m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_STOPPED;
			m_bIsMissionAudioPlaying[slot] = FALSE;
			m_nMissionAudioFramesToPlay[slot] =
				m_nTimeSpent * SampleManager.GetSampleLength(sfx) / SampleManager.GetSampleBaseFrequency(sfx);
			m_nMissionAudioFramesToPlay[slot] = 11 * m_nMissionAudioFramesToPlay[slot] / 10;
			m_bIsMissionAudioAllowedToPlay[slot] = FALSE;
			m_bIsMissionAudio2D[slot] = TRUE;
			g_bMissionAudioLoadFailed[slot] = FALSE;
		}
	}
}

uint8
cAudioManager::GetMissionAudioLoadingStatus(uint8 slot)
{
	if (m_bIsInitialised && slot < MISSION_AUDIO_SLOTS) {
		ProcessMissionAudioSlot(slot);
		return m_nMissionAudioLoadingStatus[slot];
	}
	return LOADING_STATUS_LOADED;
}

void
cAudioManager::SetMissionAudioLocation(uint8 slot, float x, float y, float z)
{
	if (m_bIsInitialised && slot < MISSION_AUDIO_SLOTS) {
		m_bIsMissionAudio2D[slot] = FALSE;
		m_vecMissionAudioPosition[slot].x = x;
		m_vecMissionAudioPosition[slot].y = y;
		m_vecMissionAudioPosition[slot].z = z;
	}
}

void
cAudioManager::PlayLoadedMissionAudio(uint8 slot)
{
	if (m_bIsInitialised && slot < MISSION_AUDIO_SLOTS && m_nMissionAudioSampleIndex[slot] != NO_SAMPLE &&
		m_nMissionAudioLoadingStatus[slot] == LOADING_STATUS_LOADED &&
		m_nMissionAudioPlayStatus[slot] == PLAY_STATUS_STOPPED) {
		m_bIsMissionAudioAllowedToPlay[slot] = TRUE;
		m_bIsMissionAudioAllowedToPlay[slot ^ 1] = FALSE;
		m_nMissionAudioPlayStatus[slot ^ 1] = PLAY_STATUS_STOPPED;
	}
}

bool
cAudioManager::ShouldDuckMissionAudio(uint8 slot)
{
	if (MusicManager.unk_390)
		return true;
	if (IsMissionAudioSamplePlaying(slot) && SampleManager.m_nEffectsVolume)
		return true;
	return false;
}

bool
cAudioManager::IsMissionAudioSampleFinished(uint8 slot)
{
	if (m_bIsInitialised) {
		if (slot < MISSION_AUDIO_SLOTS)
			return m_nMissionAudioPlayStatus[slot] == PLAY_STATUS_FINISHED;
		return true;
	}
	static uint32 cPretendFrame[MISSION_AUDIO_SLOTS] = { 1, 1 };
	return cPretendFrame[slot]++ % 64 == 0;
}

bool8
cAudioManager::IsMissionAudioSamplePlaying(uint8 slot)
{
	if (m_bIsInitialised) {
		if (slot < MISSION_AUDIO_SLOTS)
			return m_nMissionAudioPlayStatus[slot] == PLAY_STATUS_PLAYING;
		return TRUE;
	}
	static uint32 cPretendFrame[MISSION_AUDIO_SLOTS] = { 1, 1 };
	return cPretendFrame[slot]++ % 64 != 0;
}

void
cAudioManager::ClearMissionAudio(uint8 slot)
{
	if (m_bIsInitialised && slot < MISSION_AUDIO_SLOTS) {
		m_nMissionAudioSampleIndex[slot] = NO_SAMPLE;
		m_nMissionAudioLoadingStatus[slot] = LOADING_STATUS_NOT_LOADED;
		m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_STOPPED;
		m_bIsMissionAudioPlaying[slot] = FALSE;
		m_bIsMissionAudioAllowedToPlay[slot] = FALSE;
		m_bIsMissionAudio2D[slot] = TRUE;
		m_nMissionAudioFramesToPlay[slot] = 0;
		m_bIsMissionAudioPhoneCall[slot] = FALSE;
		if (m_bIsSurround)
			SampleManager.StopChannel(slot + CHANNEL_DTS_MISSION_AUDIO_1);
		else
			SampleManager.StopChannel(slot + CHANNEL_MISSION_AUDIO_1);
	}
}

void
cAudioManager::ProcessMissionAudio()
{
	if (!m_bIsInitialised)
		return;
	for (uint8 i = 0; i < MISSION_AUDIO_SLOTS; i++)
		ProcessMissionAudioSlot(i);
	if (m_bIsMissionAudioPhoneCall[0] || m_bIsMissionAudioPhoneCall[1])
		m_nGlobalSfxVolumeMultiplier = 64;
	else if (m_nGlobalSfxVolumeMultiplier < MAX_VOLUME) {
		m_nGlobalSfxVolumeMultiplier += 5;
		if (m_nGlobalSfxVolumeMultiplier > MAX_VOLUME)
			m_nGlobalSfxVolumeMultiplier = MAX_VOLUME;
	}
}

void
cAudioManager::ProcessMissionAudioSlot(uint8 slot)
{
	static uint8 nCheckPlayingDelay[MISSION_AUDIO_SLOTS] = { 0, 0 };
	static uint8 nFramesUntilFailedLoad[MISSION_AUDIO_SLOTS] = { 0, 0 };
	static uint8 nFramesForPretendPlaying[MISSION_AUDIO_SLOTS] = { 0, 0 };
	bool finished = false;
	uint8 channel, vol;
	uint32 pan;
	float distSquared;
	CVector vec;
	if (m_nMissionAudioSampleIndex[slot] == NO_SAMPLE)
		return;
	switch (m_nMissionAudioLoadingStatus[slot]) {
	case LOADING_STATUS_NOT_LOADED:
		if (m_nMissionAudioSampleIndex[slot] == unk_6C40[slot]) {
			if (unk_6C48[slot] > 150) {
				m_nMissionAudioLoadingStatus[slot] = LOADING_STATUS_LOADING;
				goto loading;
			}
			nFramesUntilFailedLoad[slot] = 0;
			unk_6C48[slot]++;
		} else {
			unk_6C40[slot] = m_nMissionAudioSampleIndex[slot];
			unk_6C48[slot] = 0;
		}
		if (SampleManager.LoadMissionAudio(slot, m_nMissionAudioSampleIndex[slot])) {
			m_nMissionAudioLoadingStatus[slot] = LOADING_STATUS_LOADING;
			nFramesUntilFailedLoad[slot] = 0;
		}
		return;
	case LOADING_STATUS_LOADING:
	loading:
		if (SampleManager.IsMissionAudioLoaded(slot, m_nMissionAudioSampleIndex[slot]) != LOADING_STATUS_LOADED) {
			nFramesUntilFailedLoad[slot]++;
			SampleManager.LoadMissionAudio(slot, m_nMissionAudioSampleIndex[slot]);
			return;
		}
		m_nMissionAudioLoadingStatus[slot] = LOADING_STATUS_LOADED;
		unk_6C40[slot] = NO_SAMPLE;
		unk_6C48[slot] = 0;
	case LOADING_STATUS_LOADED: break;
	default: return;
	}
	if (!m_bIsMissionAudioAllowedToPlay[slot])
		return;
	channel = CHANNEL_MISSION_AUDIO_1;
	if (m_bIsSurround)
		channel = CHANNEL_DTS_MISSION_AUDIO_1;
	if (g_bMissionAudioLoadFailed[slot]) {
		if (m_bTimerJustReset) {
			ClearMissionAudio(slot);
			if (m_bIsSurround)
				SampleManager.StopChannel(CHANNEL_DTS_POLICE_RADIO);
			else
				SampleManager.StopChannel(CHANNEL_POLICE_RADIO);
			SampleManager.StopChannel(channel + slot);
			nCheckPlayingDelay[slot] = 0;
			nFramesUntilFailedLoad[slot] = 0;
			nFramesForPretendPlaying[slot] = 0;
		} else if (!m_bIsPaused) {
			if (++nFramesForPretendPlaying[slot] >= 90) {
				m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_FINISHED;
				m_nMissionAudioSampleIndex[slot] = NO_SAMPLE;
			} else
				m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_PLAYING;
		}
		return;
	}
	uint8 status = m_nMissionAudioPlayStatus[slot];
	if (status == PLAY_STATUS_STOPPED) {
		if (MissionScriptAudioUsesPoliceChannel(m_nMissionAudioSampleIndex[slot]))
			SetMissionScriptPoliceAudio(m_nMissionAudioSampleIndex[slot]);
		else {
			SampleManager.InitialiseChannel(
				channel + slot, m_nMissionAudioSampleIndex[slot], SFX_BANK_PED_COMMENTS, 1, 0);
			if (m_bIsPaused)
				SampleManager.SetChannelFrequency(channel + slot, 0);
			else
				SampleManager.SetChannelFrequency(
					channel + slot, SampleManager.GetSampleBaseFrequency(m_nMissionAudioSampleIndex[slot]));
			if (m_bIsMissionAudio2D[slot]) {
				SampleManager.SetChannelVolume(channel + slot, MAX_VOLUME, false);
				SampleManager.SetChannelPan(channel + slot, 63);
				if (m_nMissionAudioSampleIndex[slot] == 3851 || m_nMissionAudioSampleIndex[slot] == 3824)
					SampleManager.SetChannelPan(channel + slot, 0);
				else if (m_nMissionAudioSampleIndex[slot] == 3852 || m_nMissionAudioSampleIndex[slot] == 3825)
					SampleManager.SetChannelPan(channel + slot, 127);
				else
					SampleManager.SetChannelPan(channel + slot, 63);
			} else {
				distSquared = GetDistanceSquared(m_vecMissionAudioPosition[slot]);
				if (distSquared < 80.0f * 80.0f) {
					vol = ComputeVolume(MAX_VOLUME, 80.0f, Sqrt(distSquared));
					TranslateEntity(&m_vecMissionAudioPosition[slot], &vec);
					pan = ComputePan(80.0f, &vec);
				} else {
					vol = 0;
					pan = 63;
				}
				SampleManager.SetChannelVolume(channel + slot, vol, false);
				SampleManager.SetChannelPan(channel + slot, pan);
			}
			SampleManager.StartChannel(channel + slot);
		}
		m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_PLAYING;
		nCheckPlayingDelay[slot] = 30;
	} else if (status == PLAY_STATUS_PLAYING) {
		if (m_bTimerJustReset) {
			ClearMissionAudio(slot);
			if (m_bIsSurround)
				SampleManager.StopChannel(CHANNEL_DTS_POLICE_RADIO);
			else
				SampleManager.StopChannel(CHANNEL_POLICE_RADIO);
			SampleManager.StopChannel(channel + slot);
			return;
		}
		if (MissionScriptAudioUsesPoliceChannel(m_nMissionAudioSampleIndex[slot])) {
			if (m_bIsPaused)
				return;
			if (nCheckPlayingDelay[slot]) {
				nCheckPlayingDelay[slot]--;
				return;
			}
			if (g_bMissionAudioLoadFailed[slot]) {
				if (m_nMissionAudioFramesToPlay[slot]-- == 0)
					finished = true;
				else
					finished = false;
			} else {
				if (GetMissionScriptPoliceAudioPlayingStatus() == PLAY_STATUS_FINISHED)
					finished = true;
				else
					finished = false;
			}
			if (finished) {
				DebugPrintf("FINISHED PLAYINGXXXXXXXXXXXXX");
				m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_FINISHED;
				m_nMissionAudioSampleIndex[slot] = NO_SAMPLE;
				if (m_bIsSurround)
					SampleManager.StopChannel(CHANNEL_DTS_POLICE_RADIO);
				else
					SampleManager.StopChannel(CHANNEL_POLICE_RADIO);
				m_nMissionAudioFramesToPlay[slot] = 0;
			}
		} else if (m_bIsMissionAudioPlaying[slot]) {
			if (g_bMissionAudioLoadFailed[slot]) {
				if (!m_bIsPaused) {
					if (m_nMissionAudioFramesToPlay[slot]-- == 0)
						finished = true;
					else
						finished = false;
				}
			} else {
				if (SampleManager.GetChannelUsedFlag(channel + slot) == 0)
					finished = true;
				else
					finished = false;
			}
			if (finished) {
				m_nMissionAudioPlayStatus[slot] = PLAY_STATUS_FINISHED;
				m_nMissionAudioSampleIndex[slot] = NO_SAMPLE;
				SampleManager.StopChannel(channel + slot);
				m_nMissionAudioFramesToPlay[slot] = 0;
			} else if (m_bIsPaused)
				SampleManager.SetChannelFrequency(channel + slot, 0);
			else {
				SampleManager.SetChannelFrequency(
					channel + slot, SampleManager.GetSampleBaseFrequency(m_nMissionAudioSampleIndex[slot]));
				if (TheCamera.m_bMusicFading)
					SampleManager.SetChannelVolume(channel + slot, MAX_VOLUME, false);
				if (!m_bIsMissionAudio2D[slot]) {
					distSquared = GetDistanceSquared(m_vecMissionAudioPosition[slot]);
					if (distSquared < 80.0f * 80.0f) {
						vol = ComputeVolume(MAX_VOLUME, 80.0f, Sqrt(distSquared));
						TranslateEntity(&m_vecMissionAudioPosition[slot], &vec);
						pan = ComputePan(80.0f, &vec);
					} else {
						vol = 0;
						pan = 63;
					}
					SampleManager.SetChannelVolume(channel + slot, vol, false);
					SampleManager.SetChannelPan(channel + slot, pan);
				}
			}
		} else if (!m_bIsPaused) {
			if (nCheckPlayingDelay[slot]-- != 0) {
				if (!SampleManager.GetChannelUsedFlag(channel + slot))
					return;
				nCheckPlayingDelay[slot] = 0;
			}
			m_bIsMissionAudioPlaying[slot] = TRUE;
		}
	}
}
