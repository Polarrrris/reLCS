// cAudioManager: what the single things of the game sound like. Start and end, entities, vehicles, pedestrians and
// what they say, player, explosions, fires, script objects, weather, front end, garages, bridge, mission audio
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
#include "script.h"
#include "pad.h"
#include "plane.h"
#include "train.h"

extern "C" void *memmove(void *dst, const void *src, size_t n);
extern uint32 D_3D8B90 PC_NAME(
	"_ZN12CMenuManager20m_LastTimeMenuClosedE"); // a time (menu statics); the chainsaws of others are nearly silent
																			// for 1.5 s after it
enum { MISSION_AUDIO_PLAYER_COMMENT = 4, PLAYER_COMMENTS_START = 4229, PLAYER_COMMENTS_END = 5155 };

struct tPedCommentQuads {
	uint128 q[3];
}; // tPedComment is copied in units of 16 bytes

#define FIRST_COMMENT m_aPedCommentQueue[m_nActiveQueue][m_aPedCommentOrderList[m_nActiveQueue][0]]

extern "C" float sinf(float x);
#define Clamp2(v, center, radius) ((v) > (center) ? Min(v, (center) + (radius)) : Max(v, (center) - (radius)))

class CFerry : public CVehicle {
public:
	CFerry(int32 id, uint8 CreatedBy);
	bool IsDocked();
};

struct tVehicleSampleData { // size 0x1C
	uint32 m_nAccelerationSampleIndex; // 0x00
	uint8 m_nBank;   // 0x04
	uint32 m_nHornSample;  // 0x08
	int32 m_nHornFrequency;  // 0x0C
	uint32 m_nSirenOrAlarmSample; // 0x10
	int32 m_nSirenOrAlarmFrequency; // 0x14
	uint8 m_bDoorType;  // 0x18
};

extern uint32 gBankStartSample[] PC_NAME("aLoopedSamples"); // 0x3EFEE8, first sample of each bank, name ours

#define EVENT m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i]
#define EVENTVOL m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i]
#define PLANE_POS(plane) (CPlane::mspInst->PlanePathPosition[(plane)->m_nPlaneId])

class CGame {
public:
	static int32 currArea;
}; // see MusicManager.cpp

template<class T> static inline T
MaxV(T a, T b)
{
	return a > b ? a : b;
}
//! MAYBE: this helper and the next three are ours, whether the original had them is not known
static inline bool
DoorFree(const CDoor &door)
{
	return door.m_nDoorState == DOORST_OPEN || door.m_nDoorState == DOORST_CLOSED;
}
static inline float
DoorVel2(CAutomobile *car, uint8 i)
{
	return car->Doors[i].m_fAngVel;
}
static inline uint32
MinC(const uint32 limit, uint32 b)
{
	uint32 l = limit;
	return l < b ? l : b;
}
static inline float
UpTilt(const CVector &a, const CVector &b)
{
	float d = a.x * b.x + a.y * b.y;
	if (d < b.z)
		d = -d;
	return d;
}

static inline uint32
MODEL(CVehicle *veh)
{
	return veh->m_modelIndex;
} // CVehicle needs a GetModelIndex that returns uint32 (work/trees/vehicles has it)

extern const tVehicleSampleData aVehicleSettings[87];

struct tEngineSamples {
	int32 m_nIdle, m_nRev;
};
extern const tEngineSamples aEngineSamples[];
extern const bool8 HornPattern[8][44];
static uint32 freqFrontPrev = 14287; // 3D48E8
static uint32 freqPropellerPrev = 7143;
static uint32 freqSkimmerPrev = 14287;
static uint32 prevFreqHeli = 22050; // 3D48F4
static bool8 bPlayerJustEnteredCar = FALSE; // 3D48F8
static int16 LastAccel = 0; // 3D48FA
static uint8 CurrentPretendGear = 1;
static bool8 bLostTractionLastFrame = FALSE;
static bool8 bHandbrakeOnLastFrame = FALSE;
static uint32 nCruising = 0; // 3D4900
static bool8 bAccelSampleStopped = TRUE;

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
cAudioManager::ProcessSpecial()
{
	bool8 bEngineBankInUse = FALSE;
	if (m_bIsPaused) {
		if (!m_bWasPaused) {
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_FRONT_END_MENU))
				SampleManager.LoadSampleBank(SFX_BANK_FRONT_END_MENU);
		} else {
			int32 loaded = SampleManager.IsSampleBankLoaded(SFX_BANK_FRONT_END_MENU);
			if (loaded != -1) {
				if (loaded == 0)
					SampleManager.LoadSampleBank(SFX_BANK_FRONT_END_MENU);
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
					if (m_asActiveSamples[i].m_bIsBeingPlayed &&
						m_asActiveSamples[i].m_nBankIndex == SFX_BANK_CAR_CHAINSAW) {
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
		case SURFACE_GRASS: bank = SFX_BANK_FOOTSTEPS_GRASS; break;
		case SURFACE_SAND:
		case SURFACE_SAND_BEACH: bank = SFX_BANK_FOOTSTEPS_SAND; break;
		case SURFACE_GRAVEL:
		case SURFACE_MUD_DRY: bank = SFX_BANK_FOOTSTEPS_GRAVEL; break;
		case SURFACE_WOOD_CRATES:
		case SURFACE_WOOD_BENCH:
		case SURFACE_WOOD_SOLID: bank = SFX_BANK_FOOTSTEPS_WOOD; break;
		case SURFACE_CAR:
		case SURFACE_GARAGE_DOOR:
		case SURFACE_CAR_PANEL:
		case SURFACE_THICK_METAL_PLATE:
		case SURFACE_SCAFFOLD_POLE:
		case SURFACE_LAMP_POST:
		case SURFACE_FIRE_HYDRANT:
		case SURFACE_GIRDER:
		case SURFACE_METAL_CHAIN_FENCE:
		case SURFACE_CONTAINER:
		case SURFACE_NEWS_VENDOR: bank = SFX_BANK_FOOTSTEPS_METAL; break;
		case SURFACE_WATER: bank = SFX_BANK_FOOTSTEPS_WATER; break;
		default: bank = 0; break;
		}
		if (bank != 0 && m_nPlayerFootstepBank != bank) {
			if (LoadBankIfNecessary(bank))
				m_nPlayerFootstepBank = bank;
		}
	}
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

void
cAudioManager::ProcessVehicle(CPhysical *phys)
{
	cVehicleParams params;
	CVehicle *veh = (CVehicle *)phys;
	if (FindVehicleOfPlayer() != veh) {
		switch (CGame::currArea) {
		case 0:
		case 4:
		case 13:
		case 14:
		case 15:
		case 16: break;
		default: return;
		}
	}
	m_sQueueSample.m_vecPos = veh->GetPosition();
	params.m_bDistanceCalculated = FALSE;
	params.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
	params.m_pVehicle = veh;
	if (veh->pHandling)
		params.m_pTransmission = &veh->pHandling->Transmission;
	else
		params.m_pTransmission = nil;
	params.m_nIndex = veh->m_modelIndex - 130;
	if (params.m_pVehicle->GetStatus() == STATUS_SIMPLE)
		params.m_fVelocityChange = params.m_pVehicle->AutoPilot.m_fMaxTrafficSpeed * 0.02f;
	else
		params.m_fVelocityChange = DotProduct(params.m_pVehicle->m_vecMoveSpeed, params.m_pVehicle->GetForward());
	params.m_VehicleType = params.m_pVehicle->m_vehType;
	params.unk_1C = params.m_pVehicle->m_fWheelspinShake;
	if (CGame::currArea == 4 && FindVehicleOfPlayer() != params.m_pVehicle) {
		ProcessVehicleOneShots(params);
		ProcessVehicleSirenOrAlarm(params);
		ProcessEngineDamage(params);
		return;
	}
	switch (params.m_VehicleType) {
	case VEHICLE_TYPE_FERRY:
		ProcessFerryNoise(params);
		ProcessVehicleOneShots(params);
		break;
	case VEHICLE_TYPE_HELI:
		ProcessCarHeli(params);
		ProcessVehicleOneShots(params);
		break;
	case VEHICLE_TYPE_TRAIN:
		ProcessTrainNoise(params);
		ProcessVehicleOneShots(params);
		break;
	case VEHICLE_TYPE_PLANE:
		ProcessPlane(params);
		ProcessVehicleOneShots(params);
		ProcessVehicleFlatTyre(params);
		break;
	case VEHICLE_TYPE_BOAT:
		if (MODEL(params.m_pVehicle) == MI_SKIMMER)
			ProcessCarHeli(params);
		else
			ProcessBoatEngine(params);
		ProcessBoatMovingOverWater(params);
		ProcessVehicleOneShots(params);
		break;
	case VEHICLE_TYPE_BIKE:
		UpdateGasPedalAudio(params.m_pVehicle, params.m_VehicleType);
		if (ProcessVehicleRoadNoise(params)) {
			if (CWeather::WetRoads > 0.0f)
				ProcessWetRoadNoise(params);
			if (params.m_pVehicle->GetStatus() != STATUS_ABANDONED)
				ProcessVehicleSkidding(params);
			ProcessVehicleHorn(params);
			ProcessVehicleSirenOrAlarm(params);
			ProcessCarBombTick(params);
			ProcessEngineDamage(params);
			ProcessVehicleEngine(params);
			ProcessVehicleFlatTyre(params);
		}
		ProcessVehicleOneShots(params);
		((CBike *)veh)->m_fVelocityChangeForAudio = params.m_fVelocityChange;
		break;
	case VEHICLE_TYPE_CAR:
		UpdateGasPedalAudio(params.m_pVehicle, params.m_VehicleType);
		switch (MODEL(veh)) {
		case MI_RCBANDIT:
		case MI_RCBARON:
			ProcessModelVehicle(params);
			ProcessEngineDamage(params);
			break;
		case MI_RCGOBLIN:
		case MI_RCRAIDER:
			ProcessModelHeliVehicle(params);
			ProcessEngineDamage(params);
			break;
		default:
			switch (params.m_pVehicle->GetVehicleAppearance()) {
			case VEHICLE_APPEARANCE_HELI:
				ProcessCarHeli(params);
				ProcessVehicleFlatTyre(params);
				ProcessEngineDamage(params);
				break;
			case VEHICLE_APPEARANCE_BOAT:
			case VEHICLE_APPEARANCE_PLANE: break;
			default:
				if (ProcessVehicleRoadNoise(params)) {
					ProcessReverseGear(params);
					if (CWeather::WetRoads > 0.0f)
						ProcessWetRoadNoise(params);
					ProcessVehicleSkidding(params);
					ProcessVehicleFlatTyre(params);
					ProcessVehicleHorn(params);
					ProcessVehicleSirenOrAlarm(params);
					if (UsesReverseWarning(params.m_nIndex))
						ProcessVehicleReverseWarning(params);
					if (HasAirBrakes(params.m_nIndex))
						ProcessAirBrakes(params);
					ProcessCarBombTick(params);
					ProcessVehicleEngine(params);
					ProcessEngineDamage(params);
					ProcessVehicleDoors(params);
				}
				break;
			}
			break;
		}
		ProcessVehicleOneShots(params);
		((CAutomobile *)veh)->m_fVelocityChangeForAudio = params.m_fVelocityChange;
		break;
	default: break;
	}
	ProcessRainOnVehicle(params);
}

bool
cAudioManager::ProcessCarHeli(cVehicleParams &params)
{
	int16 accelerateState, brakeState;
	uint32 freq;
	uint8 vol;
	CMatrix camMatrix;
	CVector backPropellerPos, vecPosOld;
	CBoat *plane = nil; // the Skimmer
	CAutomobile *automobile = nil;
	float propellerSpeed, tilt, cameraAngle, volumeModifier;
	bool hunter = false;
	if (params.m_fDistance < 250.0f * 250.0f) {
		if (FindPlayerVehicle() == params.m_pVehicle) {
			accelerateState = Pads[0].GetAccelerate();
			brakeState = Pads[0].GetBrake();
		} else {
			accelerateState = params.m_pVehicle->m_fGasPedal * 255.0f;
			brakeState = params.m_pVehicle->m_fBrakePedal * 255.0f;
		}
		camMatrix = TheCamera;
		float dot = DotProduct(params.m_pVehicle->GetForward(), camMatrix.GetForward());
		tilt = UpTilt(params.m_pVehicle->GetUp(), CVector(0.0f, 1.0f, 0.0f));
		cameraAngle = (dot + 1.0f) * 0.5f;
		if (MODEL(params.m_pVehicle) == MI_SKIMMER) {
			plane = (CBoat *)params.m_pVehicle;
			propellerSpeed = plane->m_fMovingSpeed * 50.0f / 11.0f;
		} else if (params.m_VehicleType == VEHICLE_TYPE_HELI)
			propellerSpeed = 1.0f;
		else {
			automobile = (CAutomobile *)params.m_pVehicle;
			propellerSpeed = automobile->m_aWheelSpeed[1] * 50.0f / 11.0f;
		}
		if (propellerSpeed == 0.0f)
			return true;
		if (propellerSpeed > 1.0f)
			propellerSpeed = 1.0f;
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		if (m_sQueueSample.m_fDistance < 40.0f) {
			if (m_sQueueSample.m_fDistance < 25.0f)
				vol = 0;
			else {
				float d = propellerSpeed * 75.0f / 15.0f;
				vol = (m_sQueueSample.m_fDistance - 25.0f) * d;
			}
		} else
			vol = propellerSpeed * 75.0f;
		if (vol > 0) {
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 250.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 88;
				if (plane) {
					m_sQueueSample.m_nSampleIndex = SFX_SEAPLANE_PRO1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_PLANE_SEAPLANE;
					if (accelerateState > 0 || brakeState > 0) {
						m_sQueueSample.m_nFrequency = 4600;
						float mult = Max(accelerateState, brakeState) / 255 * 563.0f;
						m_sQueueSample.m_nFrequency += MinV<uint32>(563, (uint32)(tilt * mult));
					} else {
						uint32 lim = 949;
						m_sQueueSample.m_nFrequency = 3651;
						m_sQueueSample.m_nFrequency += MinR<uint32>(949, (uint32)(tilt * 949.0f));
					}
				} else {
					m_sQueueSample.m_nSampleIndex = SFX_HELI_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_HELI_1);
				}
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 6.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				m_sQueueSample.m_MaxDistance = 250.0f;
				m_sQueueSample.m_nFramesToPlay = 5;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		if (automobile)
			automobile->GetComponentWorldPosition(18, backPropellerPos);
		else if (params.m_VehicleType == VEHICLE_TYPE_HELI)
			*params.m_pVehicle *CVector(0.0f, -10.0f, 0.0f);
		else
			backPropellerPos = m_sQueueSample.m_vecPos;
		if (params.m_fDistance < 140.0f * 140.0f) {
			if (propellerSpeed < 0.4f)
				volumeModifier = 0.0f;
			else
				volumeModifier = (propellerSpeed - 0.4f) / 0.6f;
			if (!plane) {
				freq = MinV<uint32>(1300, (uint32)(tilt * 7000.0f));
				if (FindPlayerVehicle() == params.m_pVehicle && (accelerateState > 0 || brakeState > 0) && freq < 1300)
					freq = 1300;
				if (MODEL(params.m_pVehicle) == MI_HUNTER) {
					hunter = true;
					if (SampleManager.IsSampleBankLoaded(SFX_BANK_HELI_APACHE) != true) {
						CPlayerPed *ped = FindPlayerPed();
						if (ped && ped->m_nPedState != PED_ENTER_CAR && ped->m_nPedState != PED_CARJACK &&
							!ped->bInVehicle)
							SampleManager.LoadSampleBank(SFX_BANK_HELI_APACHE);
						return true;
					}
				}
			}
			vol = (1.0f - cameraAngle) * volumeModifier * 127.0f;
			if (plane) {
				if (accelerateState > 0 || brakeState > 0) {
					m_sQueueSample.m_nFrequency = 18000;
					float mult = Max(accelerateState, brakeState) / 255 * 2204.0f;
					m_sQueueSample.m_nFrequency += MinC(2204, (uint32)(tilt * mult));
				} else {
					m_sQueueSample.m_nFrequency = 14287;
					uint32 lim = 3713;
					m_sQueueSample.m_nFrequency += MinV<uint32>(lim, (uint32)(tilt * 3713.0f));
				}
				if (propellerSpeed < 1.0f)
					m_sQueueSample.m_nFrequency = (uint32)((m_sQueueSample.m_nFrequency >> 1) +
						(m_sQueueSample.m_nFrequency >> 1) * propellerSpeed);
				if (m_sQueueSample.m_nFrequency >= freqFrontPrev)
					m_sQueueSample.m_nFrequency = Min(m_sQueueSample.m_nFrequency, freqFrontPrev + 197);
				else
					m_sQueueSample.m_nFrequency = Max(m_sQueueSample.m_nFrequency, freqFrontPrev - 197);
				freqFrontPrev = m_sQueueSample.m_nFrequency;
			}
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 140.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 3;
				if (hunter) {
					m_sQueueSample.m_nSampleIndex = SFX_HELI_APACHE_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_HELI_APACHE;
					{
						uint32 f = (uint32)(volumeModifier * 16000.0f);
						f += 16000;
						f += freq;
						m_sQueueSample.m_nFrequency = f;
					}
				} else if (plane) {
					m_sQueueSample.m_nSampleIndex = SFX_SEAPLANE_PRO2;
					m_sQueueSample.m_nBankIndex = SFX_BANK_PLANE_SEAPLANE;
				} else {
					m_sQueueSample.m_nSampleIndex = SFX_CAR_HELI_MAI;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					{
						uint32 f = (uint32)(volumeModifier * 16000.0f) + 16000;
						m_sQueueSample.m_nFrequency = f + freq;
					}
				}
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_fSpeedMultiplier = 6.0f;
				m_sQueueSample.m_MaxDistance = 140.0f;
				m_sQueueSample.m_nFramesToPlay = 5;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
			if (!plane && params.m_VehicleType != VEHICLE_TYPE_HELI && m_sQueueSample.m_fDistance < 30.0f &&
				automobile->bEngineOn && propellerSpeed < 1.0f) {
				vol = (1.0f - propellerSpeed * 0.5f) * 70.0f;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					if (hunter) {
						m_sQueueSample.m_nSampleIndex = SFX_HELI_APACHE_3;
						m_sQueueSample.m_nBankIndex = SFX_BANK_HELI_APACHE;
						m_sQueueSample.m_nFrequency = (uint32)(propellerSpeed * 3000.0f) + 30000;
					} else {
						m_sQueueSample.m_nSampleIndex = SFX_CAR_HELI_STA;
						m_sQueueSample.m_nBankIndex = SFX_BANK_0;
						m_sQueueSample.m_nFrequency = (uint32)(propellerSpeed * 3000.0f) + 6000;
					}
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_nCounter = 12;
					m_sQueueSample.m_nPriority = 1;
					m_sQueueSample.m_fSpeedMultiplier = 6.0f;
					m_sQueueSample.m_MaxDistance = 30.0f;
					m_sQueueSample.m_nFramesToPlay = 30;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
			vol = (cameraAngle * 0.5f + 0.5f) * volumeModifier * 127.0f;
			if (plane) {
				if (accelerateState > 0 || brakeState > 0) {
					m_sQueueSample.m_nFrequency = 9000;
					float mult = Max(accelerateState, brakeState) / 255 * 1102.0f;
					m_sQueueSample.m_nFrequency += MinV<uint32>(1102, (uint32)(tilt * mult));
				} else {
					m_sQueueSample.m_nFrequency = 7143;
					uint32 lim = 1857;
					m_sQueueSample.m_nFrequency += MinR<uint32>(1857, (uint32)(tilt * 1857.0f));
				}
				if (propellerSpeed < 1.0f)
					m_sQueueSample.m_nFrequency = (uint32)((m_sQueueSample.m_nFrequency >> 1) +
						(m_sQueueSample.m_nFrequency >> 1) * propellerSpeed);
				if (m_sQueueSample.m_nFrequency >= freqPropellerPrev)
					m_sQueueSample.m_nFrequency = Min(m_sQueueSample.m_nFrequency, freqPropellerPrev + 98);
				else
					m_sQueueSample.m_nFrequency = Max(m_sQueueSample.m_nFrequency, freqPropellerPrev - 98);
				freqPropellerPrev = m_sQueueSample.m_nFrequency;
			}
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 140.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 1;
				if (hunter) {
					m_sQueueSample.m_nSampleIndex = SFX_HELI_APACHE_2;
					m_sQueueSample.m_nBankIndex = SFX_BANK_HELI_APACHE;
					m_sQueueSample.m_nFrequency = (uint32)(volumeModifier * 16000.0f) + 16000;
					m_sQueueSample.m_nFrequency += freq;
				} else if (plane) {
					m_sQueueSample.m_nSampleIndex = SFX_SEAPLANE_PRO4;
					m_sQueueSample.m_nBankIndex = SFX_BANK_PLANE_SEAPLANE;
				} else {
					m_sQueueSample.m_nSampleIndex = SFX_CAR_HELI_MAI2;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					{
						uint32 f = (uint32)(volumeModifier * 16000.0f);
						f += 16000;
						f += freq;
						m_sQueueSample.m_nFrequency = f;
					}
				}
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_fSpeedMultiplier = 6.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				m_sQueueSample.m_MaxDistance = 140.0f;
				m_sQueueSample.m_nFramesToPlay = 5;
				AudioManager.AddSampleToRequestedQueue();
			}
			if (plane) {
				if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FIXED &&
					m_sQueueSample.m_fDistance < 20.0f && propellerSpeed > 0.0f) {
					vol = propellerSpeed * 100.0f;
					m_sQueueSample.m_nVolume = ComputeVolume(vol, 20.0f, m_sQueueSample.m_fDistance);
					if (accelerateState > 0 || brakeState > 0) {
						m_sQueueSample.m_nFrequency = 18000;
						float mult = Max(accelerateState, brakeState) / 255 * 2204.0f;
						m_sQueueSample.m_nFrequency += MinC(2204, (uint32)(tilt * mult));
					} else {
						uint32 lim = 3713;
						m_sQueueSample.m_nFrequency = 14287;
						m_sQueueSample.m_nFrequency += MinR<uint32>(3713, (uint32)(tilt * 3713.0f));
					}
					if (propellerSpeed < 1.0f)
						m_sQueueSample.m_nFrequency = (uint32)((m_sQueueSample.m_nFrequency >> 1) +
							(m_sQueueSample.m_nFrequency >> 1) * propellerSpeed);
					if (m_sQueueSample.m_nFrequency >= freqSkimmerPrev)
						m_sQueueSample.m_nFrequency = Min(m_sQueueSample.m_nFrequency, freqSkimmerPrev + 197);
					else
						m_sQueueSample.m_nFrequency = Max(m_sQueueSample.m_nFrequency, freqSkimmerPrev - 197);
					freqSkimmerPrev = m_sQueueSample.m_nFrequency;
					if (m_sQueueSample.m_nVolume > 0) {
						m_sQueueSample.m_nSampleIndex = SFX_SEAPLANE_PRO3;
						m_sQueueSample.m_nBankIndex = SFX_BANK_PLANE_SEAPLANE;
						m_sQueueSample.m_nCounter = 12;
						m_sQueueSample.m_bIs2D = FALSE;
						m_sQueueSample.m_nPriority = 3;
						m_sQueueSample.m_fSpeedMultiplier = 5.0f;
						m_sQueueSample.m_MaxDistance = 20.0f;
						m_sQueueSample.m_nLoopCount = 0;
						m_sQueueSample.m_bStatic = FALSE;
						m_sQueueSample.m_nFramesToPlay = 7;
						m_sQueueSample.m_bReflections = FALSE;
						AudioManager.AddSampleToRequestedQueue();
					}
				}
			} else {
				float distanceOld = params.m_fDistance;
				vecPosOld = m_sQueueSample.m_vecPos;
				bool8 distanceCalculatedOld = params.m_bDistanceCalculated;
				m_sQueueSample.m_vecPos = backPropellerPos;
				params.m_bDistanceCalculated = FALSE;
				params.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
				m_sQueueSample.m_vecPos = vecPosOld;
				params.m_bDistanceCalculated = distanceCalculatedOld;
				params.m_fDistance = distanceOld;
			}
		}
		return true;
	}
	return false;
}

void
cAudioManager::ProcessRainOnVehicle(cVehicleParams &params)
{
	if (params.m_fDistance < 22.0f * 22.0f && CWeather::Rain > 0.01f &&
		(!CCullZones::CamNoRain() || !CCullZones::PlayerNoRain())) {
		params.m_pVehicle->m_bRainAudioCounter++;
		if (params.m_pVehicle->m_bRainAudioCounter > 1) {
			params.m_pVehicle->m_bRainAudioCounter = 0;
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			uint8 vol = CWeather::Rain * 30.0f;
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 22.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = params.m_pVehicle->m_bRainSamplesCounter++;
				if (params.m_pVehicle->m_bRainSamplesCounter > 4)
					params.m_pVehicle->m_bRainSamplesCounter = 68;
				m_sQueueSample.m_nSampleIndex = (m_anRandomTable[1] & 3) + SFX_CAR_RAIN_1;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 9;
				m_sQueueSample.m_nFrequency = m_anRandomTable[1] % 4000 + 28000;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 22.0f;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
	}
}

bool
cAudioManager::ProcessReverseGear(cVehicleParams &params)
{
	float modificator;
	if (params.m_fDistance < 30.0f * 30.0f) {
		if (MODEL(params.m_pVehicle) == MI_CADDY)
			return true;
		if (params.m_pVehicle->bEngineOn &&
			(params.m_pVehicle->m_fGasPedal < 0.0f || params.m_pVehicle->m_nCurrentGear == 0)) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			CAutomobile *automobile = (CAutomobile *)params.m_pVehicle;
			if (automobile->m_nDriveWheelsOnGround > 0)
				modificator = params.m_fVelocityChange / params.m_pTransmission->fMaxReverseVelocity;
			else {
				if (automobile->m_nDriveWheelsOnGroundPrev > 0)
					automobile->m_fGasPedalAudio *= 0.4f;
				modificator = automobile->m_fGasPedalAudio;
			}
			if (modificator < 0.0f)
				modificator = -modificator;
			uint8 vol = modificator * 24.0f;
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (params.m_pVehicle->m_fGasPedal < 0.0f) {
					m_sQueueSample.m_nCounter = 61;
					m_sQueueSample.m_nSampleIndex = SFX_REVERSE_GEAR;
				} else {
					m_sQueueSample.m_nCounter = 62;
					m_sQueueSample.m_nSampleIndex = SFX_REVERSE_GEAR_2;
				}
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_nFrequency = (uint32)(modificator * 6000.0f) + 7000;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 3.0f;
				m_sQueueSample.m_MaxDistance = 30.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 5;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

void
cAudioManager::ProcessModelHeliVehicle(cVehicleParams &params)
{
	bool isPlayerVeh;
	uint16 accelerateState, brakeState;
	uint32 freq;
	if (params.m_fDistance < 35.0f * 35.0f) {
		if (SampleManager.IsSampleBankLoaded(SFX_BANK_RC_HELI) != LOADING_STATUS_LOADED)
			return;
		if (FindPlayerVehicle() == params.m_pVehicle)
			isPlayerVeh = true;
		else if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle != nil)
			isPlayerVeh = true;
		else
			isPlayerVeh = false;
		if (isPlayerVeh) {
			accelerateState = Pads[0].GetAccelerate();
			brakeState = Pads[0].GetBrake();
			int16 gunUpDown = Pads[0].GetCarGunUpDown();
			if (gunUpDown < 0)
				gunUpDown = -gunUpDown;
			accelerateState = MaxV<int32>(accelerateState, gunUpDown * 2);
		} else {
			accelerateState = params.m_pVehicle->m_fGasPedal * 255.0f;
			brakeState = params.m_pVehicle->m_fBrakePedal * 255.0f;
		}
		freq = 5 * Max(accelerateState, brakeState) + 22050;
		if (isPlayerVeh) {
			if (freq > prevFreqHeli)
				freq = Min(freq, prevFreqHeli + 30);
			else
				freq = Max(freq, prevFreqHeli - 30);
		}
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(70, 35.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 2;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_RC_HELI;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_nBankIndex = SFX_BANK_RC_HELI;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_nFrequency = freq;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_nFramesToPlay = 4;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		if (isPlayerVeh)
			prevFreqHeli = freq;
	}
}

void
cAudioManager::ProcessModelVehicle(cVehicleParams &params)
{
	//! GUESS: unused, inferred from the size of the frame
	CMatrix camMatrix;
	int16 accelerateState, brakeState;
	bool isPlayerVeh, vehSlowdown;
	int32 vol;
	uint32 freq;
	float speed;
	if (params.m_fDistance < 35.0f * 35.0f) {
		if (SampleManager.IsSampleBankLoaded(SFX_BANK_RC) != true)
			return;
		uint32 modelIndex = MODEL(params.m_pVehicle);
		if (FindPlayerVehicle() == params.m_pVehicle)
			isPlayerVeh = true;
		else if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle != nil)
			isPlayerVeh = true;
		else
			isPlayerVeh = false;
		if (modelIndex == MI_RCBANDIT) {
			if (((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGround != 0) {
				speed = Abs(params.m_fVelocityChange);
				uint8 v = speed * 381.0f;
				vol = MinV<int32>(127, v);
				freq = (uint32)(speed * 8000.0f) + 14000;
			} else {
				vol = 127;
				freq = 25000;
			}
			if (params.unk_1C > 0.3f && params.m_pVehicle->m_fBrakePedal == 1.0f &&
				params.m_pVehicle->m_fGasPedal == 1.0f) {
				uint8 v = ((CAutomobile *)params.m_pVehicle)->m_fGasPedalAudio * 381.0f;
				vol = MinV<int32>(127, v);
				freq = (uint32)(((CAutomobile *)params.m_pVehicle)->m_fGasPedalAudio * 8000.0f) + 14000;
			}
			if (isPlayerVeh) {
				if (vol > params.m_pVehicle->unk_2B4)
					vol = Min(vol, params.m_pVehicle->unk_2B4 + 7);
				else
					vol = Max(vol, params.m_pVehicle->unk_2B4 - 7);
				if (freq > (uint32)params.m_pVehicle->unk_2B0)
					freq = Min(freq, (uint32)params.m_pVehicle->unk_2B0 + 800);
				else
					freq = Max(freq, (uint32)params.m_pVehicle->unk_2B0 - 800);
			}
			if (vol > 0) {
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 35.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 2;
					m_sQueueSample.m_nSampleIndex = SFX_CAR_RC_REV;
					m_sQueueSample.m_nBankIndex = SFX_BANK_RC;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_nFrequency = freq;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 3.0f;
					m_sQueueSample.m_MaxDistance = 35.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 4;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
			if (isPlayerVeh) {
				params.m_pVehicle->unk_2B4 = vol;
				params.m_pVehicle->unk_2B0 = freq;
			}
		} else if (params.m_pVehicle) {
			if (isPlayerVeh) {
				accelerateState = Pads[0].GetAccelerate();
				brakeState = Pads[0].GetBrake();
			} else {
				accelerateState = params.m_pVehicle->m_fGasPedal * 255.0f;
				brakeState = params.m_pVehicle->m_fBrakePedal * 255.0f;
			}
			int32 state = Max(accelerateState, brakeState);
			speed = Abs(params.m_fVelocityChange);
			camMatrix = TheCamera;
			CVector up(0.0f, 1.0f, 0.0f);
			float tilt = params.m_pVehicle->GetUp().x * up.x + params.m_pVehicle->GetUp().y * up.y;
			if (tilt < up.z)
				tilt = -tilt;
			if (state > 0) {
				float mult = 127 * state / 255 * 3.0f;
				vol = MinV<int32>(127, (int32)(speed * mult));
				freq = 8000 * state / 255 + 14000;
				float mult2 = freq * 3.0f;
				freq = MinV<int32>(22000, (int32)(speed * mult2));
				vehSlowdown = false;
			} else {
				vol = 127;
				freq = 18000;
				vehSlowdown = true;
			}
			if (isPlayerVeh && !vehSlowdown) {
				if (vol > params.m_pVehicle->unk_2B4)
					vol = Min(vol, params.m_pVehicle->unk_2B4 + 7);
				else
					vol = Max(vol, params.m_pVehicle->unk_2B4 - 7);
				if (freq > (uint32)params.m_pVehicle->unk_2B0)
					freq = Min(freq, (uint32)params.m_pVehicle->unk_2B0 + 800);
				else
					freq = Max(freq, (uint32)params.m_pVehicle->unk_2B0 - 800);
			}
			if (!vehSlowdown)
				freq += (uint32)(tilt * 8000.0f);
			if (params.m_pVehicle->bIsDrowning)
				vol >>= 2;
			if (vol > 0) {
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 35.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					if (vehSlowdown) {
						m_sQueueSample.m_nCounter = 0;
						m_sQueueSample.m_nSampleIndex = SFX_CAR_RC_IDLE;
						m_sQueueSample.m_nFramesToPlay = 6;
					} else {
						m_sQueueSample.m_nCounter = 2;
						m_sQueueSample.m_nSampleIndex = SFX_CAR_RC_REV;
						m_sQueueSample.m_nFramesToPlay = 4;
					}
					m_sQueueSample.m_nBankIndex = SFX_BANK_RC;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_nFrequency = freq;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 3.0f;
					m_sQueueSample.m_MaxDistance = 35.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
			if (isPlayerVeh && vehSlowdown) {
				params.m_pVehicle->unk_2B4 = vol;
				params.m_pVehicle->unk_2B0 = freq;
			}
		}
	}
}

bool
cAudioManager::ProcessVehicleFlatTyre(cVehicleParams &params)
{
	uint8 i;
	bool wheelBurst = false;
	if (params.m_fDistance < 30.0f * 30.0f) {
		switch (params.m_VehicleType) {
		case VEHICLE_TYPE_CAR:
			for (i = 0; i < 4; i++) {
				if (((CAutomobile *)params.m_pVehicle)->Damage.GetWheelStatus(i) == WHEEL_STATUS_BURST &&
					((CAutomobile *)params.m_pVehicle)->m_aWheelTimer[i] > 0.0f) {
					wheelBurst = true;
					break;
				}
			}
			if (!wheelBurst)
				return true;
			break;
		case VEHICLE_TYPE_BIKE:
			for (i = 0; i < 2; i++) {
				if (((CBike *)params.m_pVehicle)->m_wheelStatus[i] == WHEEL_STATUS_BURST &&
					((CBike *)params.m_pVehicle)->m_aWheelTimer[i] > 0.0f) {
					wheelBurst = true;
					break;
				}
			}
			if (!wheelBurst)
				return true;
			break;
		default: return true;
		}
		float modifier = Min(1.0f, Abs(params.m_fVelocityChange) / (0.3f * params.m_pTransmission->fMaxVelocity));
		if (modifier > 0.01f) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			uint8 vol = modifier * 100.0f;
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nCounter = 95;
				m_sQueueSample.m_nPriority = 5;
				m_sQueueSample.m_nSampleIndex = SFX_TYRE_BURST_L;
				m_sQueueSample.m_nFrequency = (uint32)(modifier * 5500.0f) + 8000;
				m_sQueueSample.m_MaxDistance = 30.0f;
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_nFramesToPlay = 3;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessVehicleRoadNoise(cVehicleParams &params)
{
	return true;
}

bool
cAudioManager::ProcessWetRoadNoise(cVehicleParams &params)
{
	uint8 wheelsOnGround;
	if (params.m_fDistance < 25.0f * 25.0f) {
		switch (params.m_VehicleType) {
		case VEHICLE_TYPE_CAR: wheelsOnGround = ((CAutomobile *)params.m_pVehicle)->m_nWheelsOnGround; break;
		case VEHICLE_TYPE_BIKE: wheelsOnGround = ((CBike *)params.m_pVehicle)->m_nWheelsOnGround; break;
		default: wheelsOnGround = 4; break;
		}
		if (params.m_pTransmission != nil && wheelsOnGround > 0) {
			float velChange = Abs(params.m_fVelocityChange);
			if (velChange > 0.0f) {
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				float relativeVelocity = Min(1.0f, velChange / (params.m_pTransmission->fMaxVelocity * 0.5f));
				float wetness = CWeather::WetRoads * 50.0f;
				uint8 vol = relativeVelocity * wetness;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 25.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					float multiplier = m_sQueueSample.m_fDistance / 25.0f * 0.5f;
					m_sQueueSample.m_nCounter = 1;
					m_sQueueSample.m_nSampleIndex = SFX_ROAD_NOISE;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 3;
					uint32 freq = SampleManager.GetSampleBaseFrequency(SFX_ROAD_NOISE);
					m_sQueueSample.m_nFrequency = freq + (uint32)(multiplier * freq);
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 6.0f;
					m_sQueueSample.m_MaxDistance = 25.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 4;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessVehicleEngine(cVehicleParams &params)
{
	bool isMoped = false, isGolfCart = false;
	float modificator;
	uint32 freq;
	float traction = 0.0f;
	uint8 currentGear, vol, wheelsOnGround, wheelsOnGroundPrev;
	float *gasPedalAudioPtr;
	tWheelState *wheelState;
	if (params.m_fDistance < 37.0f * 37.0f || FindVehicleOfPlayer() == params.m_pVehicle) {
		if (FindPlayerVehicle() == params.m_pVehicle && params.m_pVehicle->GetStatus() == STATUS_WRECKED) {
			if (m_bIsSurround)
				SampleManager.StopChannel(21);
			else
				SampleManager.StopChannel(43);
			return true;
		}
		if (params.m_pVehicle->bEngineOn) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			if (FindPlayerVehicle() == params.m_pVehicle && MODEL(params.m_pVehicle) != MI_CADDY) {
				if (SampleManager.IsSampleBankLoaded(aVehicleSettings[params.m_nIndex].m_nBank) == true)
					ProcessPlayersVehicleEngine(params, params.m_pVehicle);
				return true;
			}
			if (params.m_pTransmission) {
				switch (MODEL(params.m_pVehicle)) {
				case 203:
				case 204:
				case 206:
					isMoped = true;
					currentGear = params.m_pTransmission->nNumberOfGears;
					break;
				case MI_CADDY:
					isGolfCart = true;
					currentGear = params.m_pTransmission->nNumberOfGears;
					break;
				default: currentGear = params.m_pVehicle->m_nCurrentGear; break;
				}
				switch (params.m_VehicleType) {
				case VEHICLE_TYPE_CAR:
					wheelsOnGround = ((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGround;
					gasPedalAudioPtr = &((CAutomobile *)params.m_pVehicle)->m_fGasPedalAudio;
					wheelsOnGroundPrev = ((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGroundPrev;
					wheelState = ((CAutomobile *)params.m_pVehicle)->m_aWheelState;
					break;
				case VEHICLE_TYPE_BIKE:
					wheelsOnGround = ((CBike *)params.m_pVehicle)->m_nDriveWheelsOnGround;
					gasPedalAudioPtr = &((CBike *)params.m_pVehicle)->m_fGasPedalAudio;
					wheelsOnGroundPrev = ((CBike *)params.m_pVehicle)->m_nDriveWheelsOnGroundPrev;
					wheelState = ((CBike *)params.m_pVehicle)->m_aWheelState;
					break;
				default:
					debug(" ** AUDIOLOG: Unrecognised vehicle type %d in ProcessVehicleEngine() * \n",
						params.m_VehicleType);
					return true;
				}
				if (wheelsOnGround > 0) {
					if (params.m_pVehicle->bIsHandbrakeOn && (!isMoped || !isGolfCart)) {
						if (params.m_fVelocityChange == 0.0f)
							traction = 0.9f;
					} else if (params.m_pVehicle->GetStatus() == STATUS_SIMPLE || isMoped || isGolfCart)
						traction = 0.0f;
					else {
						switch (params.m_pTransmission->nDriveType) {
						case 'R':
							if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
								if (wheelState[1] == WHEEL_STATE_SPINNING)
									traction += 0.2f;
							} else {
								if (wheelState[1] == WHEEL_STATE_SPINNING)
									traction += 0.1f;
								if (wheelState[3] == WHEEL_STATE_SPINNING)
									traction += 0.1f;
							}
							break;
						case 'F':
							if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
								if (wheelState[0] == WHEEL_STATE_SPINNING)
									traction += 0.2f;
							} else {
								if (wheelState[0] == WHEEL_STATE_SPINNING)
									traction += 0.1f;
								if (wheelState[2] == WHEEL_STATE_SPINNING)
									traction += 0.1f;
							}
							break;
						case '4':
							if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
								for (uint8 i = 0; i < 2; i++)
									if (wheelState[i] == WHEEL_STATE_SPINNING)
										traction += 0.1f;
							} else {
								for (uint8 i = 0; i < 4; i++)
									if (wheelState[i] == WHEEL_STATE_SPINNING)
										traction += 0.05f;
							}
							break;
						}
					}
					if (params.m_pTransmission->fMaxVelocity > 0.0f) {
						if (isMoped || isGolfCart)
							modificator =
								Min(1.0f, Abs(params.m_fVelocityChange / params.m_pTransmission->fMaxVelocity));
						else if (currentGear != 0) {
							float shift = params.m_pTransmission->Gears[currentGear].fShiftDownVelocity;
							modificator = MinF(
								(params.m_fVelocityChange - shift) / params.m_pTransmission->fMaxVelocity * 2.5f, 1.0f);
							if (traction == 0.0f && params.m_pVehicle->GetStatus() != STATUS_SIMPLE &&
								params.m_fVelocityChange < params.m_pTransmission->Gears[1].fShiftUpVelocity)
								traction = 0.7f;
							modificator = (1.0f - traction) * modificator + traction * *gasPedalAudioPtr * 0.95f;
						} else {
							float shift = params.m_pTransmission->Gears[0].fShiftDownVelocity;
							modificator = MinF(1.0f -
									Abs((params.m_fVelocityChange - shift) /
										params.m_pTransmission->fMaxReverseVelocity),
								1.0f);
						}
					} else
						modificator = 0.0f;
				} else {
					if (wheelsOnGroundPrev > 0)
						*gasPedalAudioPtr *= 0.4f;
					modificator = *gasPedalAudioPtr;
				}
				if (currentGear == 0 && wheelsOnGround > 0) {
					if (params.m_VehicleType == VEHICLE_TYPE_BIKE)
						freq = 22050;
					else
						freq = (uint32)(modificator * 13000.0f) + 14000;
				} else {
					freq = (uint32)(modificator * 18000.0f) + 14000;
					freq += currentGear * 1200;
				}
				if (modificator < 0.75f)
					vol = modificator * 20.0f + 90.0f;
				else
					vol = 105;
			} else {
				modificator = 0.0f;
				vol = 90;
			}
			if (params.m_pVehicle->bIsDrowning)
				vol >>= 2;
			if (isGolfCart) {
				vol = modificator * 100.0f;
				freq = (uint32)(modificator * 2130.0f) + 4270;
				m_sQueueSample.m_nCounter = 2;
			}
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 37.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (!isGolfCart) {
					uint32 bank = aVehicleSettings[params.m_nIndex].m_nBank - CAR_SFX_BANKS_OFFSET;
					if (params.m_pVehicle->GetStatus() == STATUS_SIMPLE) {
						if (modificator < 0.02f) {
							m_sQueueSample.m_nSampleIndex = aEngineSamples[bank].m_nIdle;
							freq = (uint32)(modificator * 10000.0f) + 22050;
							m_sQueueSample.m_nCounter = 52;
						} else {
							m_sQueueSample.m_nSampleIndex =
								aVehicleSettings[params.m_nIndex].m_nAccelerationSampleIndex;
							m_sQueueSample.m_nCounter = 2;
						}
					} else {
						if (params.m_pVehicle->m_fGasPedal < 0.02f) {
							m_sQueueSample.m_nSampleIndex = aEngineSamples[bank].m_nIdle;
							freq = (uint32)(modificator * 10000.0f) + 22050;
							m_sQueueSample.m_nCounter = 52;
						} else {
							m_sQueueSample.m_nSampleIndex =
								aVehicleSettings[params.m_nIndex].m_nAccelerationSampleIndex;
							m_sQueueSample.m_nCounter = 2;
						}
					}
				}
				if (isGolfCart) {
					if (FindVehicleOfPlayer() == params.m_pVehicle) {
						m_sQueueSample.m_nSampleIndex = SFX_CAR_AFTER_ACCEL_12;
						m_sQueueSample.m_nBankIndex = SFX_BANK_GOLF_CART;
					} else {
						m_sQueueSample.m_nBankIndex = SFX_BANK_0;
						m_sQueueSample.m_nSampleIndex = SFX_CAR_REV_GOLF_CART;
					}
					m_sQueueSample.m_nFrequency = freq + 20 * m_sQueueSample.m_nEntityIndex % 100;
				} else {
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = freq + 100 * m_sQueueSample.m_nEntityIndex % 1000;
				}
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_bIs2D = FALSE;
				if (m_sQueueSample.m_nSampleIndex == SFX_CAR_IDLE_TRUCK ||
					m_sQueueSample.m_nSampleIndex == SFX_CAR_REV_TRUCK)
					m_sQueueSample.m_nFrequency >>= 1;
				m_sQueueSample.m_fSpeedMultiplier = 6.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_MaxDistance = 37.0f;
				m_sQueueSample.m_nFramesToPlay = 8;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

void
cAudioManager::UpdateGasPedalAudio(CVehicle *veh, int32 vehType)
{
	float gasPedal = Abs(veh->m_fGasPedal);
	float *gasPedalAudioPtr;
	switch (vehType) {
	case VEHICLE_TYPE_CAR: gasPedalAudioPtr = &((CAutomobile *)veh)->m_fGasPedalAudio; break;
	case VEHICLE_TYPE_BIKE: gasPedalAudioPtr = &((CBike *)veh)->m_fGasPedalAudio; break;
	default: return;
	}
	if (*gasPedalAudioPtr < gasPedal)
		*gasPedalAudioPtr = Min(*gasPedalAudioPtr + 0.09f, gasPedal);
	else
		*gasPedalAudioPtr = Max(*gasPedalAudioPtr - 0.07f, gasPedal);
}

void
cAudioManager::PlayerJustGotInCar()
{
	if (m_bIsInitialised)
		bPlayerJustEnteredCar = TRUE;
}

void
cAudioManager::PlayerJustLeftCar()
{
}

void
cAudioManager::AddPlayerCarSample(
	uint8 emittingVolume, uint32 freq, uint32 sample, uint8 bank, uint8 counter, uint8 bLooping, cVehicleParams &params)
{
	m_sQueueSample.m_nVolume = ComputeVolume(emittingVolume, 37.0f, m_sQueueSample.m_fDistance);
	if (params.m_fDistance >= 37.0f * 37.0f)
		m_sQueueSample.m_nVolume = 0;
	m_sQueueSample.m_nCounter = counter;
	m_sQueueSample.m_nSampleIndex = sample;
	m_sQueueSample.m_nBankIndex = bank;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_nPriority = 0;
	m_sQueueSample.m_nFrequency = freq;
	if (bLooping) {
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_nFramesToPlay = 8;
	} else
		m_sQueueSample.m_nLoopCount = 1;
	m_sQueueSample.m_fSpeedMultiplier = 6.0f;
	m_sQueueSample.m_MaxDistance = 37.0f;
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_bReflections = FALSE;
	AudioManager.AddSampleToRequestedQueue();
}

void
cAudioManager::ProcessCesna(cVehicleParams &params)
{
	if (params.m_fDistance < 200.0f * 200.0f) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(80, 200.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_MaxDistance = 200.0f;
			m_sQueueSample.m_nCounter = 52;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_nSampleIndex = SFX_CESNA_IDLE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_nFrequency = 12500;
			m_sQueueSample.m_nFramesToPlay = 8;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_bReflections = FALSE;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			AudioManager.AddSampleToRequestedQueue();
		}
		if (params.m_fDistance < 90.0f * 90.0f) {
			m_sQueueSample.m_nVolume = ComputeVolume(80, 90.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 2;
				m_sQueueSample.m_nSampleIndex = SFX_CESNA_REV;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_nFrequency = 25000;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 4;
				m_sQueueSample.m_MaxDistance = 90.0f;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
	}
}

static float fWheelSpinLimit = 1.0f; // 3D4908
static uint32 nWheelSpinFreq = 2500;
static uint32 nBikeLeanFreq = 5000; // 3D4910

void
cAudioManager::ProcessPlayersVehicleEngine(cVehicleParams &params, CVehicle *veh)
{
	static int32 GearFreqAdj[] = { 6000, 6000, 3400, 1200, 0, -1000 }; // 391E70
	int32 accelerateState;
	bool slowingDown;
	uint8 channelUsed;
	bool lostTraction;
	CVehicle *vehicle;
	float *gasPedalAudioPtr;
	int32 brakeState;
	uint32 freq;
	int32 frontRearPan;
	uint8 currentGear;
	uint32 baseSample;
	int32 freqModifier, wheelSpinFreq;
	bool processedAccelSampleStopped = false;
	CVector pos;
	uint32 wheelsOnGroundPrev;
	bool isMoped = false;
	int32 nChannel = 43;
	int32 bank;
	char buf[100];
	uint8 vol, wheelsOnGround, engineSoundType;
	if (m_bIsSurround)
		nChannel = 21;
	float velocityChangeForAudio, gasPedalAudio, time;
	if (bPlayerJustEnteredCar) {
		bPlayerJustEnteredCar = FALSE;
		LastAccel = 0;
		CurrentPretendGear = 1;
		bHandbrakeOnLastFrame = FALSE;
		bLostTractionLastFrame = FALSE;
		nCruising = 0;
		bAccelSampleStopped = TRUE;
	}
	if (MusicManager.PlayerInCar()) {
		accelerateState = Pads[0].GetAccelerate();
		brakeState = Pads[0].GetBrake();
	} else {
		accelerateState = 0;
		brakeState = 0;
	}
	slowingDown = false;
	if (params.m_fVelocityChange < -0.001f)
		slowingDown = true;
	channelUsed = SampleManager.GetChannelUsedFlag(nChannel);
	gasPedalAudio = MaxF(
		MinF((params.m_fVelocityChange + params.m_fVelocityChange) / params.m_pTransmission->fMaxVelocity, 1.0f), 0.0f);
	switch (MODEL(params.m_pVehicle)) {
	case 203:
	case 204:
	case 206:
		CurrentPretendGear = params.m_pTransmission->nNumberOfGears;
		currentGear = CurrentPretendGear;
		if (params.m_pVehicle->bIsHandbrakeOn) {
			nCruising = 0;
			LastAccel = 0;
			accelerateState = 0;
			brakeState = 0;
		} else
			nCruising = 1;
		isMoped = true;
		break;
	default: currentGear = params.m_pVehicle->m_nCurrentGear; break;
	}
	switch (params.m_VehicleType) {
	case VEHICLE_TYPE_CAR:
		wheelsOnGround = ((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGround;
		wheelsOnGroundPrev = ((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGroundPrev;
		gasPedalAudioPtr = &((CAutomobile *)params.m_pVehicle)->m_fGasPedalAudio;
		velocityChangeForAudio = ((CAutomobile *)params.m_pVehicle)->m_fVelocityChangeForAudio;
		vehicle = params.m_pVehicle;
		break;
	case VEHICLE_TYPE_BIKE:
		wheelsOnGround = ((CBike *)params.m_pVehicle)->m_nDriveWheelsOnGround;
		wheelsOnGroundPrev = ((CBike *)params.m_pVehicle)->m_nDriveWheelsOnGroundPrev;
		velocityChangeForAudio = ((CBike *)params.m_pVehicle)->m_fVelocityChangeForAudio;
		gasPedalAudioPtr = &((CBike *)params.m_pVehicle)->m_fGasPedalAudio;
		vehicle = params.m_pVehicle;
		break;
	default:
		debug(" ** AUDIOLOG: Unrecognised vehicle type %d in ProcessVehicleEngine() * \n", params.m_VehicleType);
		return;
	}
	if (params.m_fVelocityChange != 0.0f) {
		time = vehicle->m_vecMoveSpeed.z / params.m_fVelocityChange;
		if (time > 0.0f)
			freqModifier = -(int32)(uint32)(MinF(0.2f, time) * 15000.0f);
		else
			freqModifier = (uint32)(MaxF(-0.2f, time) * -15000.0f);
		if (slowingDown)
			freqModifier = -freqModifier;
	} else
		freqModifier = 0;
	lostTraction = false;
	if (params.unk_1C > fWheelSpinLimit)
		lostTraction = true;
	float spin = MinF(fWheelSpinLimit, params.unk_1C);
	wheelSpinFreq = (uint32)(nWheelSpinFreq * (spin / fWheelSpinLimit));
	lostTraction = false;
	if (params.unk_1C > fWheelSpinLimit)
		lostTraction = true;
	if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
		if (((CBike *)vehicle)->bExtraSpeed)
			freqModifier += 1400;
		freqModifier += (int32)(nBikeLeanFreq * Abs(Sin(((CBike *)vehicle)->m_fLeanLRAngle)));
	}
	engineSoundType = aVehicleSettings[params.m_nIndex].m_nBank;
	bank = engineSoundType - CAR_SFX_BANKS_OFFSET;
	sprintf(buf, "Vehicle Index = %i\n", params.m_nIndex);
	baseSample = gBankStartSample[engineSoundType] - gBankStartSample[CAR_SFX_BANKS_OFFSET];
	if (accelerateState > 0) {
		if (nCruising > 0) {
		PlayCruising:
			bAccelSampleStopped = TRUE;
			if (!isMoped &&
				(accelerateState < 150 || wheelsOnGround == 0 || brakeState > 0 || params.m_pVehicle->bIsHandbrakeOn ||
					lostTraction || currentGear < params.m_pTransmission->nNumberOfGears - 1))
				nCruising = 0;
			else {
				if (accelerateState < 220 || params.m_fVelocityChange + 0.001f < velocityChangeForAudio) {
					if (nCruising > 3)
						nCruising--;
				} else if (nCruising < 800)
					nCruising++;
				int32 baseFreq = wheelSpinFreq + 22050;
				freq = freqModifier + baseFreq;
				freq += nCruising * 27;
				uint32 cruiseFreq = freq;
				AddPlayerCarSample(127, engineSoundType == SFX_BANK_TRUCK ? cruiseFreq >> 1 : cruiseFreq,
					baseSample + SFX_CAR_AFTER_ACCEL_1, engineSoundType, 64, TRUE, params);
			}
		} else {
			//! MAYBE: how the tests for it are nested is chosen for the match
			bool stuckInSand;
			if (params.m_VehicleType == VEHICLE_TYPE_CAR) {
				if (((CAutomobile *)params.m_pVehicle)->bStuckInSand)
					stuckInSand = true;
				else
					stuckInSand = false;
			} else
				stuckInSand = false;
			if (accelerateState < 150 || wheelsOnGround == 0 || params.m_pVehicle->bIsHandbrakeOn || lostTraction ||
				(currentGear < 2 && params.m_fVelocityChange - velocityChangeForAudio < 0.01f) || brakeState > 0) {
				if (((wheelsOnGround == 0 || params.m_pVehicle->bIsHandbrakeOn || lostTraction) && !stuckInSand) ||
					brakeState > 0) {
					if ((wheelsOnGround == 0 && wheelsOnGroundPrev != 0) ||
						(((params.m_pVehicle->bIsHandbrakeOn && !bHandbrakeOnLastFrame) ||
							 (lostTraction && !bLostTractionLastFrame)) &&
							wheelsOnGround != 0))
						*gasPedalAudioPtr *= 0.6f;
					freqModifier = 0;
					wheelSpinFreq = 0;
					if (engineSoundType == 22 || engineSoundType == 23)
						freq = (uint32)(*gasPedalAudioPtr * 15000.0f) + 14000;
					else
						freq = (uint32)(*gasPedalAudioPtr * 25000.0f) + 14000;
					vol = (int32)(*gasPedalAudioPtr * 25.0f) + 80;
				} else {
					freq = (uint32)(gasPedalAudio * 8000.0f) + 16000;
					*gasPedalAudioPtr = gasPedalAudio;
					vol = (int32)(gasPedalAudio * 25.0f) + 80;
				}
				freq += freqModifier;
				unk_59F8 = unk_59F8 != 1;
				freq += wheelSpinFreq;
				if (engineSoundType == SFX_BANK_TRUCK)
					freq >>= 1;
				if (channelUsed && unk_59F8) {
					SampleManager.StopChannel(nChannel);
					bAccelSampleStopped = TRUE;
				}
				if (params.m_pVehicle->bIsDrowning) {
					uint8 v = vol >> 2;
					vol = v;
				}
				AddPlayerCarSample(vol, freq, aEngineSamples[bank].m_nRev, SFX_BANK_0, 2, TRUE, params);
			} else {
				TranslateEntity(&m_sQueueSample.m_vecPos, &pos);
				int32 pan = ComputePan(37.0f, &pos);
				if (m_bIsSurround)
					frontRearPan = ComputeFrontRearMix(37.0f, &pos);
				if (bAccelSampleStopped) {
					if (CurrentPretendGear != 1 || currentGear != 2)
						CurrentPretendGear = Max<int32>(1, currentGear - 1);
					processedAccelSampleStopped = true;
					bAccelSampleStopped = FALSE;
				}
				if (!channelUsed) {
					if (!processedAccelSampleStopped) {
						if (CurrentPretendGear < params.m_pTransmission->nNumberOfGears - 1)
							CurrentPretendGear++;
						else {
							nCruising = 1;
							params.m_pVehicle->bAudioChangingGear = TRUE;
							goto PlayCruising;
						}
					}
					params.m_pVehicle->bAudioChangingGear = TRUE;
					SampleManager.InitialiseChannel(nChannel, baseSample + SFX_CAR_ACCEL_1, engineSoundType, 0, 0);
				}
				vol = ComputeVolume(127, 37.0f, m_sQueueSample.m_fDistance);
				SampleManager.SetChannelVolume(nChannel, vol, false);
				SampleManager.SetChannelPan(nChannel, pan);
				if (m_bIsSurround)
					SampleManager.SetChannelFRMix(nChannel, frontRearPan);
				if (engineSoundType == SFX_BANK_TRUCK) {
					int32 baseFreq = wheelSpinFreq + 22050;
					freq = (freqModifier + baseFreq + GearFreqAdj[CurrentPretendGear]) >> 1;
				} else {
					int32 baseFreq = wheelSpinFreq + 22050;
					freq = freqModifier + baseFreq + GearFreqAdj[CurrentPretendGear];
				}
				SampleManager.SetChannelFrequency(nChannel, freq);
				if (!channelUsed)
					SampleManager.StartChannel(nChannel);
			}
		}
	} else {
		if (slowingDown) {
			if (channelUsed) {
				SampleManager.StopChannel(nChannel);
				bAccelSampleStopped = TRUE;
			}
			if (wheelsOnGround == 0 || params.m_pVehicle->bIsHandbrakeOn || lostTraction)
				gasPedalAudio = *gasPedalAudioPtr;
			else if (params.m_VehicleType == VEHICLE_TYPE_BIKE)
				gasPedalAudio = 0.0f;
			else
				gasPedalAudio = Min(1.0f, params.m_fVelocityChange / params.m_pTransmission->fMaxReverseVelocity);
			if (gasPedalAudio < 0.0f)
				gasPedalAudio = 0.0f;
			*gasPedalAudioPtr = gasPedalAudio;
		} else if (LastAccel > 0) {
			if (channelUsed) {
				SampleManager.StopChannel(nChannel);
				bAccelSampleStopped = TRUE;
			}
			nCruising = 0;
			if (wheelsOnGround == 0 || params.m_pVehicle->bIsHandbrakeOn || lostTraction ||
				(params.m_fVelocityChange < 0.01f && *gasPedalAudioPtr > 0.2f)) {
				if (MODEL(params.m_pVehicle) == MI_FAGGIO || MODEL(params.m_pVehicle) == MI_PIZZABOY ||
					MODEL(params.m_pVehicle) == MI_NOODLEBOY)
					gasPedalAudio = 0.0f;
				else {
					*gasPedalAudioPtr *= 0.6f;
					gasPedalAudio = *gasPedalAudioPtr;
				}
			}
			if (gasPedalAudio > 0.05f) {
				float relative = (gasPedalAudio - 0.05f) / 0.95f;
				freq = (uint32)(relative * 5000.0f) + 19000;
				vol = (int32)(relative * 25.0f) + 40;
				if (params.m_pVehicle->bIsDrowning)
					vol >>= 2;
				if (engineSoundType == SFX_BANK_TRUCK)
					freq >>= 1;
				AddPlayerCarSample(
					vol, freq, baseSample + SFX_CAR_FINGER_OFF_ACCEL_1, engineSoundType, 63, FALSE, params);
			}
		}
		freq = (uint32)(gasPedalAudio * 10000.0f) + 22050;
		if (engineSoundType == SFX_BANK_TRUCK)
			freq >>= 1;
		vol = 127 - (int32)(gasPedalAudio * 40.0f);
		if (params.m_pVehicle->bIsDrowning)
			vol >>= 2;
		AddPlayerCarSample(vol, freq, aEngineSamples[bank].m_nIdle, SFX_BANK_0, 52, TRUE, params);
		CurrentPretendGear = MaxRef<uint8>(currentGear, 1);
	}
	LastAccel = accelerateState;
	bHandbrakeOnLastFrame = params.m_pVehicle->bIsHandbrakeOn;
	bLostTractionLastFrame = lostTraction;
}

bool
cAudioManager::ProcessVehicleSkidding(cVehicleParams &params)
{
	uint8 numWheels, wheelsOnGround;
	float gasPedalAudio, newSkidVal = 0.0f, skidVal = 0.0f;
	tWheelState *wheelStateArr;
	if (params.m_fDistance < 40.0f * 40.0f) {
		switch (params.m_VehicleType) {
		case VEHICLE_TYPE_CAR: {
			CAutomobile *automobile = (CAutomobile *)params.m_pVehicle;
			numWheels = 4;
			wheelStateArr = automobile->m_aWheelState;
			wheelsOnGround = automobile->m_nWheelsOnGround;
			gasPedalAudio = automobile->m_fGasPedalAudio;
			break;
		}
		case VEHICLE_TYPE_BIKE: {
			CBike *bike = (CBike *)params.m_pVehicle;
			numWheels = 2;
			wheelStateArr = bike->m_aWheelState;
			wheelsOnGround = bike->m_nWheelsOnGround;
			gasPedalAudio = bike->m_fGasPedalAudio;
			break;
		}
		default:
			debug("\n * AUDIOLOG:  ProcessVehicleSkidding() Unsupported vehicle type %d * \n", params.m_VehicleType);
			return true;
		}
		if (wheelsOnGround > 0) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			for (uint8 i = 0; i < numWheels; i++) {
				if (wheelStateArr[i] == WHEEL_STATE_NORMAL)
					continue;
				cTransmission *transmission = params.m_pTransmission;
				switch (transmission->nDriveType) {
				case 'R':
					if (i == 1 || i == 3)
						newSkidVal = GetVehicleDriveWheelSkidValue(
							params.m_pVehicle, wheelStateArr[i], gasPedalAudio, transmission, params.m_fVelocityChange);
					else
						newSkidVal = GetVehicleNonDriveWheelSkidValue(
							params.m_pVehicle, wheelStateArr[i], transmission, params.m_fVelocityChange);
					break;
				case 'F':
					if (i == 0 || i == 2)
						newSkidVal = GetVehicleDriveWheelSkidValue(
							params.m_pVehicle, wheelStateArr[i], gasPedalAudio, transmission, params.m_fVelocityChange);
					else
						newSkidVal = GetVehicleNonDriveWheelSkidValue(
							params.m_pVehicle, wheelStateArr[i], transmission, params.m_fVelocityChange);
					break;
				case '4':
					newSkidVal = GetVehicleDriveWheelSkidValue(
						params.m_pVehicle, wheelStateArr[i], gasPedalAudio, transmission, params.m_fVelocityChange);
					break;
				default: break;
				}
				if (newSkidVal > skidVal)
					skidVal = newSkidVal;
			}
			if (skidVal > 0.0f) {
				uint8 vol = skidVal * 55.0f;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 40.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 3;
					switch (params.m_pVehicle->m_nSurfaceTouched) {
					case 2:
					case 25:
						m_sQueueSample.m_nSampleIndex = SFX_RAIN;
						m_sQueueSample.m_nFrequency = skidVal * 13000.0f + 35000.0f;
						m_sQueueSample.m_nVolume >>= 2;
						if (m_sQueueSample.m_nVolume == 0)
							return true;
						break;
					case 3:
					case 4:
					case 18:
					case SURFACE_WATER:
					case 33:
						m_sQueueSample.m_nSampleIndex = SFX_GRAVEL_SKID;
						m_sQueueSample.m_nFrequency = skidVal * 2000.0f + 4000.0f;
						break;
					default:
						m_sQueueSample.m_nSampleIndex = SFX_SKID;
						m_sQueueSample.m_nFrequency = skidVal * 5000.0f + 11000.0f;
						if (params.m_VehicleType == VEHICLE_TYPE_BIKE)
							m_sQueueSample.m_nFrequency += 2000;
						break;
					}
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 8;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 3.0f;
					m_sQueueSample.m_MaxDistance = 40.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 3;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

static inline CVector
GetTurnSpeed(CVehicle *veh)
{
	return veh->GetTurnSpeed();
}
float
cAudioManager::GetVehicleDriveWheelSkidValue(
	CVehicle *veh, tWheelState wheelState, float gasPedalAudio, cTransmission *transmission, float velocityChange)
{
	float relativeVelChange = 0.0f;
	switch (wheelState) {
	case WHEEL_STATE_SPINNING:
		if (gasPedalAudio > 0.4f) {
			relativeVelChange = (gasPedalAudio - 0.4f) * 1.6666666f;
			relativeVelChange *= 0.75f;
		}
		break;
	case WHEEL_STATE_FIXED: {
		if (gasPedalAudio > 0.4f)
			gasPedalAudio = (gasPedalAudio - 0.4f) * 1.6666666f;
		velocityChange = Abs(velocityChange);
		if (velocityChange > 0.04f)
			relativeVelChange = Min(1.0f, velocityChange / transmission->fMaxVelocity);
		if (gasPedalAudio > relativeVelChange)
			relativeVelChange = gasPedalAudio;
		break;
	}
	case WHEEL_STATE_SKIDDING: relativeVelChange = Min(1.0f, Abs(velocityChange) / transmission->fMaxVelocity); break;
	default: break;
	}
	return Max(relativeVelChange, Min(1.0f, Abs(GetTurnSpeed(veh).z) * 20.0f));
}

float
cAudioManager::GetVehicleNonDriveWheelSkidValue(
	CVehicle *veh, tWheelState wheelState, cTransmission *transmission, float velocityChange)
{
	float relativeVelChange = 0.0f;
	if (wheelState == WHEEL_STATE_SKIDDING)
		relativeVelChange = Min(1.0f, Abs(velocityChange) / transmission->fMaxVelocity);
	return Max(relativeVelChange, Min(1.0f, Abs(GetTurnSpeed(veh).z) * 20.0f));
}

bool
cAudioManager::ProcessVehicleHorn(cVehicleParams &params)
{
	if (params.m_fDistance < 40.0f * 40.0f) {
		if (params.m_pVehicle->m_bSirenOrAlarm && UsesSirenSwitching(params))
			return true;
		if (MODEL(params.m_pVehicle) == MI_MRWHOOP)
			return true;
		if (params.m_pVehicle->IsAlarmOn())
			return true;
		if (params.m_pVehicle->m_nCarHornTimer > 0) {
			if (params.m_pVehicle->GetStatus() != STATUS_PLAYER) {
				if (params.m_pVehicle->m_nCarHornTimer > 44)
					params.m_pVehicle->m_nCarHornTimer = 44;
				if (params.m_pVehicle->m_nCarHornTimer == 44)
					params.m_pVehicle->m_nCarHornPattern = (m_sQueueSample.m_nEntityIndex + m_FrameCounter) % 8;
				if (!HornPattern[params.m_pVehicle->m_nCarHornPattern][44 - params.m_pVehicle->m_nCarHornTimer])
					return true;
			}
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume =
				ComputeVolume(params.m_pVehicle->bIsDrowning ? 20 : 80, 40.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 4;
				m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nHornSample;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 2;
				m_sQueueSample.m_nFrequency = aVehicleSettings[params.m_nIndex].m_nHornFrequency;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 5.0f;
				m_sQueueSample.m_MaxDistance = 40.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 4;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::UsesSiren(const cVehicleParams &params)
{
	return params.m_pVehicle->UsesSiren() != false;
}

bool
cAudioManager::UsesSirenSwitching(const cVehicleParams &params)
{
	if (params.m_nIndex == MI_FIRETRUCK - 130 || params.m_nIndex == MI_MRWHOOP - 130)
		return false;
	return params.m_pVehicle->UsesSiren() != false;
}

bool
cAudioManager::ProcessVehicleSirenOrAlarm(cVehicleParams &params)
{
	if (CWorld::GetClosestSirenVehicle(0) != params.m_pVehicle && FindPlayerVehicle() != params.m_pVehicle)
		return false;
	if (params.m_fDistance < 110.0f * 110.0f) {
		if (!params.m_pVehicle->m_bSirenOrAlarm && !params.m_pVehicle->IsAlarmOn())
			return true;
		if (params.m_pVehicle->IsAlarmOn()) {
			uint32 time = CTimer::GetTimeInMilliseconds();
			if (time > params.m_pVehicle->m_nCarHornTimer)
				params.m_pVehicle->m_nCarHornTimer = time + 750;
			if (params.m_pVehicle->m_nCarHornTimer < time + 375)
				return true;
		}
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume =
			ComputeVolume(params.m_pVehicle->bIsDrowning ? 20 : 80, 110.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 5;
			if (UsesSiren(params)) {
				if (params.m_pVehicle->GetStatus() == STATUS_ABANDONED)
					return true;
				if (params.m_pVehicle->m_nCarHornTimer > 0 && params.m_nIndex != MI_FIRETRUCK - 130 &&
					params.m_nIndex != MI_MRWHOOP - 130) {
					m_sQueueSample.m_nSampleIndex = SFX_SIREN_FAST;
					if (params.m_nIndex == MI_FBICAR - 130)
						m_sQueueSample.m_nFrequency = 12668;
					else
						m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SIREN_FAST);
					m_sQueueSample.m_nCounter = 60;
				} else {
					m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nSirenOrAlarmSample;
					m_sQueueSample.m_nFrequency = aVehicleSettings[params.m_nIndex].m_nSirenOrAlarmFrequency;
				}
			} else {
				m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nHornSample;
				m_sQueueSample.m_nFrequency = aVehicleSettings[params.m_nIndex].m_nHornFrequency;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_MaxDistance = 110.0f;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::UsesReverseWarning(uint32 model)
{
	switch (model) {
	case MI_LINERUN - 130:
	case MI_FIRETRUCK - 130:
	case MI_TRASH - 130:
	case MI_BUS - 130:
	case MI_COACH - 130:
	case MI_FLATBED - 130: return true;
	default: return false;
	}
}

bool
cAudioManager::ProcessVehicleReverseWarning(cVehicleParams &params)
{
	if (params.m_fDistance < 50.0f * 50.0f) {
		if (params.m_pVehicle->bEngineOn && params.m_pVehicle->m_fGasPedal < 0.0f) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume =
				ComputeVolume(params.m_pVehicle->bIsDrowning ? 15 : 60, 50.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 12;
				m_sQueueSample.m_nSampleIndex = SFX_REVERSE_WARNING;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 2;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_REVERSE_WARNING) +
					(100 * m_sQueueSample.m_nEntityIndex & 1023);
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 3.0f;
				m_sQueueSample.m_MaxDistance = 50.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 3;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessVehicleDoors(cVehicleParams &params)
{
	if (params.m_fDistance < 40.0f * 40.0f) {
		CAutomobile *automobile = (CAutomobile *)params.m_pVehicle;
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		for (uint8 i = 0; i < 6; i++) {
			if ((uint8)automobile->Damage.GetDoorStatus(i) == DOOR_STATUS_SWINGING) {
				if (DoorFree(automobile->Doors[i])) {
					float velocity = Abs(automobile->Doors[i].m_fAngVel);
					if (velocity > 0.0035f) {
						if (velocity > 0.3f)
							velocity = 0.3f;
						uint8 vol = velocity * (100.0f / 0.3f);
						m_sQueueSample.m_nVolume = ComputeVolume(vol, 40.0f, m_sQueueSample.m_fDistance);
						if (m_sQueueSample.m_nVolume > 0) {
							m_sQueueSample.m_nCounter = i + 6;
							m_sQueueSample.m_nSampleIndex = m_anRandomTable[1] % 6 + SFX_COL_CAR_PANEL_1;
							m_sQueueSample.m_nFrequency =
								SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex) +
								RandomDisplacement(1000);
							m_sQueueSample.m_nBankIndex = SFX_BANK_0;
							m_sQueueSample.m_MaxDistance = 40.0f;
							m_sQueueSample.m_nPriority = 10;
							m_sQueueSample.m_bIs2D = FALSE;
							m_sQueueSample.m_fSpeedMultiplier = 1.0f;
							m_sQueueSample.m_nLoopCount = 1;
							m_sQueueSample.m_bStatic = TRUE;
							m_sQueueSample.m_bReflections = TRUE;
							AudioManager.AddSampleToRequestedQueue();
						}
					}
				}
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessAirBrakes(cVehicleParams &params)
{
	if (params.m_fDistance < 30.0f * 30.0f) {
		CAutomobile *automobile = (CAutomobile *)params.m_pVehicle;
		if (automobile->bEngineOn &&
			((automobile->m_fVelocityChangeForAudio >= 0.025f && params.m_fVelocityChange < 0.025f) ||
				(automobile->m_fVelocityChangeForAudio <= -0.025f && params.m_fVelocityChange > -0.025f))) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			uint8 rand = m_anRandomTable[0] % 10 + 70;
			m_sQueueSample.m_nVolume = ComputeVolume(rand, 30.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 13;
				m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_AIR_BRAKES);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency / 16);
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 10;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 30.0f;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::HasAirBrakes(uint32 model)
{
	switch (model) {
	case MI_LINERUN - 130:
	case MI_FIRETRUCK - 130:
	case MI_TRASH - 130:
	case MI_BUS - 130:
	case MI_BARRACKS - 130:
	case MI_COACH - 130:
	case MI_FLATBED - 130: return true;
	default: return false;
	}
}

bool
cAudioManager::ProcessEngineDamage(cVehicleParams &params)
{
	uint8 vol;
	if (params.m_fDistance < 30.0f * 30.0f) {
		if (MODEL(params.m_pVehicle) == MI_CADDY)
			return true;
		if (params.m_pVehicle->GetStatus() == STATUS_WRECKED)
			return true;
		float health = params.m_pVehicle->m_fHealth;
		if (health >= 390.0f)
			return true;
		if (health < 250.0f) {
			m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
			vol = 60;
		} else {
			vol = 30;
			m_sQueueSample.m_nSampleIndex = SFX_PALM_TREE_LO;
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_nFrequency = 27000;
		}
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		if (params.m_pVehicle->bIsDrowning)
			vol >>= 2;
		m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 28;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessCarBombTick(cVehicleParams &params)
{
	uint32 bombType;
	if (params.m_fDistance < 40.0f * 40.0f) {
		if (params.m_pVehicle->bEngineOn) {
			switch (params.m_VehicleType) {
			case VEHICLE_TYPE_CAR: bombType = ((CAutomobile *)params.m_pVehicle)->m_bombType; break;
			case VEHICLE_TYPE_BIKE: bombType = ((CBike *)params.m_pVehicle)->m_bombType; break;
			default:
				debug("\n * AUDIOLOG:  ProcessCarBombTick()  Unsupported vehicle type %d * \n", params.m_VehicleType);
				return true;
			}
			if (bombType == CARBOMB_TIMEDACTIVE) {
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				m_sQueueSample.m_nVolume = ComputeVolume(60, 40.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 35;
					m_sQueueSample.m_nSampleIndex = SFX_COUNTDOWN;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COUNTDOWN);
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_MaxDistance = 40.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 3;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

// The volume lives in memory in ProcessVehicleOneShots, so the original limits it through a reference
static inline float
LimitVolume(float limit, const uint8 &vol)
{
	float v = vol;
	return MinOp(limit, v);
} // min.s; with ?: the operands are swapped

void
cAudioManager::ProcessVehicleOneShots(cVehicleParams &params)
{
	cPedParams pedParams;
	static uint8 WaveIndex = 41; // 3D4914
	static uint8 GunIndex = 53;
	static uint32 WaterFallFrame = 0; // 3D4918
	static uint8 HeliIndex = 0; // 3D491C
	static uint8 JumpIndex = 82;
	static uint8 TyreIndex = 91;
	static uint8 SplatterIndex = 0;
	float maxDist, eventRelVol, eventVol;
	bool bLoop, stereo;
	uint8 vol;
	for (uint16 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		stereo = false;
		m_sQueueSample.m_bReflections = FALSE;
		bLoop = false;
		switch (EVENT) {
		case SOUND_HELI_BLADE: {
			float bladeVol = ((CAutomobile *)params.m_pVehicle)->m_aWheelSpeed[1] * 50.0f / 11.0f;
			if (bladeVol < 0.2f || bladeVol == 1.0f)
				continue;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			maxDist = 35.0f * 35.0f;
			vol = (1.0f - bladeVol) * 70.0f;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_HELI_ROT;
			m_sQueueSample.m_nCounter = HeliIndex + 89;
			if (HeliIndex == 1)
				HeliIndex = 0;
			else
				HeliIndex++;
			m_sQueueSample.m_nFrequency = (uint32)(bladeVol * 8000.0f) + 16000;
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		}
		case SOUND_CAR_WINDSHIELD_CRACK:
			vol = m_anRandomTable[1] % 30 + 80;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_GLASS_CRACK;
			maxDist = 40.0f * 40.0f;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_CRACK);
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_MaxDistance = 40.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		case 203:
			vol = 120;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_HORN_TRUCK;
			maxDist = 120.0f * 120.0f;
			m_sQueueSample.m_nCounter = 72;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_nFrequency = 18000;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_MaxDistance = 120.0f;
			break;
		case SOUND_CAR_DOOR_OPEN_BONNET:
		case SOUND_CAR_DOOR_OPEN_BUMPER:
		case SOUND_CAR_DOOR_OPEN_FRONT_LEFT:
		case SOUND_CAR_DOOR_OPEN_FRONT_RIGHT:
		case SOUND_CAR_DOOR_OPEN_BACK_LEFT:
		case SOUND_CAR_DOOR_OPEN_BACK_RIGHT:
			vol = m_anRandomTable[1] % 10 + 117;
			maxDist = 50.0f * 50.0f;
			switch (aVehicleSettings[params.m_nIndex].m_bDoorType) {
			case 0: m_sQueueSample.m_nSampleIndex = SFX_OLD_CAR_DOOR_OPEN; break;
			case 2: m_sQueueSample.m_nSampleIndex = SFX_TRUCK_DOOR_OPEN; break;
			case 3: m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES; break;
			default: m_sQueueSample.m_nSampleIndex = SFX_NEW_CAR_DOOR_OPEN; break;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = EVENT + 10;
			if (params.m_pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI)
				m_sQueueSample.m_nFrequency = 23459;
			else
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_MaxDistance = 50.0f;
			m_sQueueSample.m_bReflections = TRUE;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		case SOUND_CAR_DOOR_CLOSE_BONNET:
		case SOUND_CAR_DOOR_CLOSE_BUMPER:
		case SOUND_CAR_DOOR_CLOSE_FRONT_LEFT:
		case SOUND_CAR_DOOR_CLOSE_FRONT_RIGHT:
		case SOUND_CAR_DOOR_CLOSE_BACK_LEFT:
		case SOUND_CAR_DOOR_CLOSE_BACK_RIGHT:
			vol = m_anRandomTable[2] % 5 + 122;
			maxDist = 50.0f * 50.0f;
			switch (aVehicleSettings[params.m_nIndex].m_bDoorType) {
			case 0: m_sQueueSample.m_nSampleIndex = SFX_OLD_CAR_DOOR_CLOSE; break;
			case 2: m_sQueueSample.m_nSampleIndex = SFX_TRUCK_DOOR_CLOSE; break;
			case 3: m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES; break;
			default: m_sQueueSample.m_nSampleIndex = SFX_NEW_CAR_DOOR_CLOSE; break;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = EVENT + 22;
			if (params.m_pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI)
				m_sQueueSample.m_nFrequency = 28062;
			else
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_MaxDistance = 50.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_CAR_ENGINE_START:
			if (params.m_pVehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_CAR)
				continue;
			if (MODEL(params.m_pVehicle) == MI_CADDY)
				continue;
			vol = 60;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_STARTER;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 33;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_STARTER);
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			maxDist = 30.0f * 30.0f;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_MaxDistance = 30.0f;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_WEAPON_HIT_VEHICLE:
			m_sQueueSample.m_nSampleIndex =
				m_anRandomTable[m_sQueueSample.m_nEntityIndex % (int32)ARRAY_SIZE(m_anRandomTable)] % 6 +
				SFX_BULLET_CAR_1;
			m_sQueueSample.m_nCounter = 34;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_MaxDistance = 40.0f;
			maxDist = 40.0f * 40.0f;
			vol = m_anRandomTable[3] % 20 + 90;
			break;
		case SOUND_BOMB_TIMED_ACTIVATED:
		case SOUND_91:
		case SOUND_BOMB_ONIGNITION_ACTIVATED:
		case SOUND_BOMB_TICK:
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_ARM_BOMB;
			maxDist = 50.0f * 50.0f;
			m_sQueueSample.m_nCounter = 36;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_ARM_BOMB);
			m_sQueueSample.m_nPriority = 0;
			m_sQueueSample.m_MaxDistance = 50.0f;
			m_sQueueSample.m_bReflections = TRUE;
			vol = 50;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		case SOUND_CAR_LIGHT_BREAK:
			m_sQueueSample.m_nCounter = 37;
			m_sQueueSample.m_nSampleIndex = SFX_GLASS_SHARD_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = 9 * SampleManager.GetSampleBaseFrequency(SFX_GLASS_SHARD_1) / 10;
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 3);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_nPriority = 5;
			maxDist = 30.0f * 30.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[4] % 10 + 30;
			break;
		case SOUND_PLANE_ON_GROUND:
			maxDist = 180.0f * 180.0f;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_LAND_WHEELS;
			m_sQueueSample.m_nCounter = 81;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_JUMBO_LAND_WHEELS);
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 180.0f;
			vol = m_anRandomTable[4] % 25 + 75;
			break;
		case SOUND_CAR_JERK:
			m_sQueueSample.m_nSampleIndex = SFX_SHAG_SUSPENSION;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 87;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SHAG_SUSPENSION);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 3);
			maxDist = 35.0f * 35.0f;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_nPriority = 5;
			vol = m_anRandomTable[1] % 15 + 55;
			break;
		case SOUND_CAR_HYDRAULIC_1:
		case SOUND_CAR_HYDRAULIC_2:
			if (EVENT == SOUND_CAR_HYDRAULIC_1)
				m_sQueueSample.m_nFrequency = 15600;
			else
				m_sQueueSample.m_nFrequency = 13118;
			m_sQueueSample.m_nSampleIndex = SFX_SUSPENSION_FAST_MOVE;
			m_sQueueSample.m_nCounter = 51;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			maxDist = 35.0f * 35.0f;
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 3);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_nPriority = 5;
			vol = m_anRandomTable[0] % 15 + 55;
			break;
		case SOUND_CAR_HYDRAULIC_3:
			maxDist = 35.0f * 35.0f;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_SUSPENSION_SLOW_MOVE_LOOP;
			m_sQueueSample.m_nCounter = 86;
			bLoop = true;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SUSPENSION_FAST_MOVE);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_nFramesToPlay = 7;
			vol = m_anRandomTable[0] % 15 + 55;
			break;
		case SOUND_WATER_FALL:
			if (m_FrameCounter <= WaterFallFrame)
				continue;
			maxDist = 40.0f * 40.0f;
			WaterFallFrame = m_FrameCounter + 6;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_SPLASH_1;
			m_sQueueSample.m_nCounter = 15;
			m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 16000;
			m_sQueueSample.m_MaxDistance = 40.0f;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			vol = m_anRandomTable[4] % 20 + 90;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_CAR_BOMB_TICK:
			m_sQueueSample.m_nSampleIndex = SFX_BOMB_BEEP;
			m_sQueueSample.m_nCounter = 80;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BOMB_BEEP);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = 60;
			m_sQueueSample.m_bReflections = TRUE;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			maxDist = 30.0f * 30.0f;
			break;
		case SOUND_CAR_SPLASH:
			if (EVENTVOL > 150.0f) {
			} else
				continue;
			if (EVENTVOL > 800.0f)
				EVENTVOL = 800.0f;
			eventRelVol = (EVENTVOL - 150.0f) / 650.0f;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = (m_anRandomTable[0] & 1) + SFX_BOAT_SPLASH_1;
			m_sQueueSample.m_nCounter = WaveIndex++;
			if (WaveIndex > 46)
				WaveIndex = 41;
			m_sQueueSample.m_nFrequency = (uint32)(eventRelVol * 7000.0f) + 6000;
			vol = eventRelVol * 35.0f;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			maxDist = 60.0f * 60.0f;
			break;
		case SOUND_CAR_JUMP:
		case SOUND_CAR_JUMP_2: {
			maxDist = 25.0f * 25.0f;
			if (EVENT == SOUND_CAR_JUMP_2) {
				m_sQueueSample.m_nSampleIndex = SFX_TYRE_BURST_B;
				vol = (int32)(60.0f * EVENTVOL) * 2;
				vol = LimitVolume(50.0f, vol);
			} else {
				m_sQueueSample.m_nSampleIndex = SFX_TYRE_BUMP;
				vol = (int32)(100.0f * EVENTVOL) * 4;
				vol = LimitVolume(40.0f, vol);
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = JumpIndex++;
			if (JumpIndex > 85)
				JumpIndex = 82;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TYRE_BUMP);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			if (params.m_VehicleType == VEHICLE_TYPE_BIKE)
				m_sQueueSample.m_nFrequency *= 2;
			m_sQueueSample.m_nPriority = 6;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 25.0f;
			break;
		}
		case SOUND_CAR_TYRE_POP:
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_TYRE_BURST;
			m_sQueueSample.m_nCounter = TyreIndex++;
			if (TyreIndex > 94)
				TyreIndex = 91;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TYRE_BURST);
			m_sQueueSample.m_nFrequency += RandomDisplacement(2000);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 45.0f;
			m_sQueueSample.m_nPriority = 2;
			maxDist = 45.0f * 45.0f;
			vol = m_anRandomTable[4] % 10 + 117;
			break;
		case SOUND_WEAPON_SHOT_FIRED:
			switch (MODEL(params.m_pVehicle)) {
			case MI_CHOPPER:
			case MI_HUNTER:
			case MI_MAVERICK:
			case MI_VCNMAV: {
				if (MODEL(params.m_pVehicle) != MI_HUNTER || CPad::GetPad(0)->GetHandBrake() ||
					FindVehicleOfPlayer() != params.m_pVehicle) {
					m_sQueueSample.m_nSampleIndex = SFX_M60_LEFT;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				} else {
					m_sQueueSample.m_nSampleIndex = SFX_ROCKET_LEFT;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				vol = 127;
				maxDist = 120.0f * 120.0f;
				m_sQueueSample.m_nCounter = GunIndex++;
				if (GunIndex > 58)
					GunIndex = 53;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_M60_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
				m_sQueueSample.m_MaxDistance = 120.0f;
				m_sQueueSample.m_nPriority = 2;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			}
			default:
				vol = m_anRandomTable[2] % 15 + 65;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nSampleIndex = SFX_UZI_LEFT;
				maxDist = 120.0f * 120.0f;
				m_sQueueSample.m_nCounter = GunIndex++;
				if (GunIndex > 58)
					GunIndex = 53;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_UZI_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_MaxDistance = 120.0f;
				m_sQueueSample.m_bReflections = TRUE;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				break;
			}
			break;
		case SOUND_TRAIN_DOOR_CLOSE:
		case SOUND_TRAIN_DOOR_OPEN:
			m_sQueueSample.m_nCounter = 59;
			m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 11025;
			maxDist = 35.0f * 35.0f;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 5.0f;
			m_sQueueSample.m_MaxDistance = 35.0f;
			vol = m_anRandomTable[1] % 20 + 70;
			break;
		case SOUND_SPLATTER:
			m_sQueueSample.m_nSampleIndex = SplatterIndex + SFX_PED_CRUNCH_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 48;
			m_sQueueSample.m_nFrequency = RandomDisplacement(6000) + 16000;
			maxDist = 40.0f * 40.0f;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_MaxDistance = 40.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			vol = m_anRandomTable[4] % 20 + 55;
			SplatterIndex = (SplatterIndex + 1) & 1;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_CAR_PED_COLLISION: {
			eventVol = Min(20.0f, EVENTVOL);
			eventVol /= 20.0f;
			uint8 v = eventVol * 127.0f;
			vol = Min(127, 3 * v >> 1);
			if (vol == 0)
				continue;
			m_sQueueSample.m_nCounter = 50;
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			maxDist = 40.0f * 40.0f;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_FIGHT_1);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			m_sQueueSample.m_MaxDistance = 40.0f;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		}
		case SOUND_PED_HELI_PLAYER_FOUND:
			pedParams.m_bDistanceCalculated = params.m_bDistanceCalculated;
			pedParams.m_fDistance = params.m_fDistance;
			SetupPedComments(pedParams, SOUND_PED_HELI_PLAYER_FOUND);
			continue;
		case SOUND_PED_VCPA_PLAYER_FOUND:
			pedParams.m_bDistanceCalculated = params.m_bDistanceCalculated;
			pedParams.m_fDistance = params.m_fDistance;
			SetupPedComments(pedParams, SOUND_PED_VCPA_PLAYER_FOUND);
			continue;
		case SOUND_CAR_TANK_TURRET_ROTATE: {
			float turretVol = EVENTVOL;
			if (turretVol > 0.0384f)
				turretVol = 0.0384f;
			m_sQueueSample.m_nSampleIndex = SFX_TANK_TURRET;
			m_sQueueSample.m_nCounter = 79;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			float relVol = turretVol * 26.041666f;
			m_sQueueSample.m_nFrequency = (uint32)(relVol * 3000.0f) + 9000;
			bLoop = true;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			maxDist = 40.0f * 40.0f;
			vol = (int32)(relVol * 37.0f) + 90;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_MaxDistance = 40.0f;
			break;
		}
		default: continue;
		}
		if (params.m_fDistance < maxDist) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (bLoop) {
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_bStatic = FALSE;
				} else {
					m_sQueueSample.m_nLoopCount = 1;
					m_sQueueSample.m_bStatic = TRUE;
				}
				if (stereo) {
					if (m_sQueueSample.m_fDistance < 0.2f * m_sQueueSample.m_MaxDistance) {
						m_sQueueSample.m_nPan = 0;
						m_sQueueSample.m_bIs2D = TRUE;
					} else {
						stereo = false;
						m_sQueueSample.m_bIs2D = FALSE;
					}
				} else
					m_sQueueSample.m_bIs2D = FALSE;
				AudioManager.AddSampleToRequestedQueue();
				if (stereo) {
					m_sQueueSample.m_nPan = 127;
					m_sQueueSample.m_nSampleIndex++;
					m_sQueueSample.m_nCounter = GunIndex++;
					if (GunIndex > 58)
						GunIndex = 53;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	}
}

bool
cAudioManager::ProcessTrainNoise(cVehicleParams &params)
{
	if (params.m_fDistance < 140.0f * 140.0f) {
		if (params.m_fVelocityChange > 0.0f) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			CTrain *train = (CTrain *)params.m_pVehicle;
			float speedMultipler = Min(1.0f, train->m_fSpeed * 4.901961f);
			if (train->m_fWagonPosition == 0.0f) {
				uint8 vol = speedMultipler * 70.0f;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 140.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 32;
					m_sQueueSample.m_nSampleIndex = SFX_TRAIN_LOOP;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 2;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TRAIN_LOOP);
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 3.0f;
					m_sQueueSample.m_MaxDistance = 140.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 3;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessFerryNoise(cVehicleParams &params)
{
	if (((CFerry *)params.m_pVehicle)->IsDocked())
		return false;
	if (params.m_fDistance < 70.0f * 70.0f) {
		if (params.m_fVelocityChange > 0.0f) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			if (params.m_fDistance < 70.0f * 70.0f) {
				float multiplier = (70.0f * 70.0f - params.m_fDistance) / (70.0f * 70.0f);
				m_sQueueSample.m_nVolume = multiplier * 30.0f;
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_WATER_LOOP;
					m_sQueueSample.m_nCounter = 33;
					m_sQueueSample.m_nPriority = 5;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BOAT_WATER_LOOP) +
						100 * m_sQueueSample.m_nEntityIndex % 987;
					m_sQueueSample.m_fSpeedMultiplier = 6.0f;
					m_sQueueSample.m_MaxDistance = 70.0f;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 3;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
					m_sQueueSample.m_nFrequency = 12000;
					m_sQueueSample.m_bReflections = FALSE;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_nCounter = 40;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_V12_LOOP;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_MaxDistance = 160.0f;
					m_sQueueSample.m_nFramesToPlay = 7;
					m_sQueueSample.m_nVolume = multiplier * 45.0f;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessBoatEngine(cVehicleParams &params)
{
	uint32 baseFreq;
	float padRelativeAccelerate, freqModificator, volModificator;
	uint8 baseVol;
	bool isV12 = false, isPlayerVeh;
	static uint32 LastFreq = 2000; // 3D4920
	static uint8 LastVol = 0; // 3D4924
	if (params.m_fDistance < 160.0f * 160.0f) {
		if (params.m_pVehicle->GetStatus() == STATUS_WRECKED)
			return true;
		uint32 modelIndex = params.m_pVehicle->GetModelIndex();
		switch (modelIndex) {
		case MI_TROPIC:
		case -990:
			freqModificator = 463.0f;
			baseFreq = 1782;
			volModificator = 27.0f;
			baseVol = 100;
			break;
		case -988:
			baseFreq = 1888;
			freqModificator = 490.0f;
			volModificator = 27.0f;
			baseVol = 100;
			break;
		case MI_REEFER:
			baseFreq = 3775;
			freqModificator = 715.0f;
			baseVol = 0;
			volModificator = 127.0f;
			break;
		case MI_SPEEDER:
		case MI_PREDATOR:
		case -991:
		case -989:
		case -987:
		case -974:
			baseFreq = 9000;
			freqModificator = 6000.0f;
			volModificator = 27.0f;
			isV12 = true;
			baseVol = 100;
			break;
		default: return true;
		}
		CBoat *boat = (CBoat *)params.m_pVehicle;
		if (FindPlayerVehicle() == params.m_pVehicle) {
			int32 accelerateState = Pads[0].GetAccelerate(), brakeState = Pads[0].GetBrake();
			padRelativeAccelerate =
				(int16)((int16)accelerateState > (int16)brakeState ? accelerateState : brakeState) / 255.0f;
			isPlayerVeh = true;
		} else {
			isPlayerVeh = false;
			padRelativeAccelerate = Max(Abs(boat->m_fGasPedal), Abs(boat->m_fBrakePedal));
		}
		uint32 freq = baseFreq + (uint32)(padRelativeAccelerate * freqModificator);
		int32 vol = baseVol + (uint8)(padRelativeAccelerate * volModificator);
		if (!boat->bPropellerInWater)
			freq = 9 * freq >> 3;
		if (isPlayerVeh) {
			if (freq > LastFreq) {
				if (isV12)
					freq = Min(freq, LastFreq + 100);
				else
					freq = Min(freq, LastFreq + 15);
			} else {
				if (isV12)
					freq = Max(freq, LastFreq - 100);
				else
					freq = Max(freq, LastFreq - 15);
			}
			if (vol > LastVol)
				vol = Min(vol, LastVol + 3);
			else
				vol = Max(vol, LastVol - 3);
		}
		if (vol > 0 &&
			(isPlayerVeh || boat->AreThereAnyPassengers() || (boat->pDriver && boat->pDriver->bIsVisible != false))) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 160.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nVolume += 50;
				if (m_sQueueSample.m_nVolume > MAX_VOLUME)
					m_sQueueSample.m_nVolume = MAX_VOLUME;
				m_sQueueSample.m_nFrequency = freq;
				m_sQueueSample.m_nCounter = 40;
				if (isV12)
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_V12_LOOP;
				else
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_CRUISER_LOOP;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_MaxDistance = 160.0f;
				m_sQueueSample.m_nFramesToPlay = 7;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		if (modelIndex == MI_REEFER) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(80, 160.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0 && (isPlayerVeh || boat->AreThereAnyPassengers() || boat->pDriver)) {
				m_sQueueSample.m_nFrequency = 6000;
				m_sQueueSample.m_nCounter = 39;
				m_sQueueSample.m_nSampleIndex = SFX_FISHING_BOAT_IDLE;
				m_sQueueSample.m_nFrequency += (m_sQueueSample.m_nEntityIndex * 65536) % 1000;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_MaxDistance = 160.0f;
				m_sQueueSample.m_nFramesToPlay = 7;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		if (isPlayerVeh) {
			LastVol = vol;
			LastFreq = freq;
		}
		return true;
	}
	return false;
}
static uint8 gJumboVolOffsetPercentage = 0; // 3D4925

bool
cAudioManager::ProcessBoatMovingOverWater(cVehicleParams &params)
{
	if (params.m_fDistance < 50.0f * 50.0f) {
		CBoat *boat = (CBoat *)params.m_pVehicle;
		float velocityChange = Abs(params.m_fVelocityChange);
		if (velocityChange > 0.0005f && boat->bBoatInWater) {
			{
				float multiplier = (Min(0.75f, velocityChange) - 0.0005f) * 1.3342229f;
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				uint8 vol = multiplier * 30.0f;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 50.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 38;
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_WATER_LOOP;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_nFrequency = (uint32)(multiplier * 6050.0f) + 16000;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_MaxDistance = 50.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 6;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

void
cAudioManager::ProcessPlane(cVehicleParams &params)
{
	switch (params.m_nIndex + 130) {
	case MI_AIRTRAIN: ProcessJumbo(params); break;
	case MI_DEADDODO: ProcessCesna(params); break;
	default: break;
	}
}

void
DoJumboVolOffset()
{
	if (!(AudioManager.m_FrameCounter % (AudioManager.m_anRandomTable[0] % 6 + 3)))
		gJumboVolOffsetPercentage = AudioManager.m_anRandomTable[1] % 60;
}

void
cAudioManager::ProcessJumbo(cVehicleParams &params)
{
	if (params.m_fDistance < 440.0f * 440.0f) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		CPlane *plane = (CPlane *)params.m_pVehicle;
		DoJumboVolOffset();
		float position = PLANE_POS(plane);
		if (position > CPlane::mspInst->TakeOffPoint) {
			if (position > CPlane::mspInst->TakeOffPoint + 300.0f) {
				if (position > CPlane::mspInst->LandingPoint - 350.0f) {
					if (position > CPlane::mspInst->LandingPoint) {
						if (plane->m_fSpeed > 0.103344f)
							ProcessJumboDecel(plane);
						else
							ProcessJumboTaxi();
					} else
						ProcessJumboLanding(plane);
				} else
					ProcessJumboFlying();
			} else
				ProcessJumboTakeOff(plane);
		} else if (plane->m_fSpeed > 0.103344f)
			ProcessJumboAccel(plane);
		else
			ProcessJumboTaxi();
	}
}

void
cAudioManager::ProcessJumboTaxi()
{
	if (SetupJumboFlySound(20))
		if (SetupJumboTaxiSound(75))
			SetupJumboWhineSound(18, 29500);
}

void
cAudioManager::ProcessJumboAccel(CPlane *plane)
{
	if (SetupJumboFlySound(20)) {
		float modificator = Min(1.0f, (plane->m_fSpeed - 0.103344f) * 1.6760077f);
		if (SetupJumboRumbleSound(127.0f * modificator) && SetupJumboTaxiSound((1.0f - modificator) * 75.0f)) {
			uint8 vol;
			uint32 engineFreq;
			if (modificator >= 0.2f) {
				vol = 127;
				modificator = 1.0f;
				engineFreq = 22050;
			} else {
				modificator *= 5.0f;
				vol = 127.0f * modificator;
				engineFreq = (uint32)(modificator * 6050.0f) + 16000;
			}
			SetupJumboEngineSound(vol, engineFreq);
			SetupJumboWhineSound(18, (uint32)(modificator * 14600.0f) + 29500);
		}
	}
}

void
cAudioManager::ProcessJumboTakeOff(CPlane *plane)
{
	float modificator = (PLANE_POS(plane) - CPlane::mspInst->TakeOffPoint) / 300.0f;
	float invModificator = 1.0f - modificator;
	if (SetupJumboFlySound((int32)(modificator * 107.0f) + 20))
		if (SetupJumboRumbleSound(invModificator * 127.0f))
			if (SetupJumboEngineSound(127, 22050))
				SetupJumboWhineSound(invModificator * 18.0f, 44100);
}

void
cAudioManager::ProcessJumboFlying()
{
	if (SetupJumboFlySound(127))
		SetupJumboEngineSound(63, 22050);
}

void
cAudioManager::ProcessJumboLanding(CPlane *plane)
{
	float modificator = (CPlane::mspInst->LandingPoint - PLANE_POS(plane)) / 350.0f;
	if (SetupJumboFlySound((int32)(modificator * 107.0f) + 20)) {
		if (SetupJumboTaxiSound((1.0f - modificator) * 75.0f)) {
			SetupJumboEngineSound(127, 22050);
			uint32 freq = (uint32)(modificator * 14600.0f) + 29500;
			SetupJumboWhineSound((1.0f - modificator) * 18.0f, freq);
		}
	}
}

void
cAudioManager::ProcessJumboDecel(CPlane *plane)
{
	if (SetupJumboFlySound(20) && SetupJumboTaxiSound(75)) {
		float modificator = Min(1.0f, (plane->m_fSpeed - 0.103344f) * 1.6760077f);
		SetupJumboEngineSound(127.0f * modificator, (uint32)(modificator * 6050.0f) + 16000);
		SetupJumboWhineSound(18, 29500);
	}
}

bool
cAudioManager::SetupJumboTaxiSound(uint8 vol)
{
	if (m_sQueueSample.m_fDistance < 180.0f) {
		float ratio = m_sQueueSample.m_fDistance / 180.0f;
		vol = (vol >> 1) + (int32)(ratio * (vol >> 1));
		if (ratio < 0.7f)
			vol -= vol * gJumboVolOffsetPercentage / 100;
		m_sQueueSample.m_nVolume = ComputeVolume(vol, 180.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 1;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_TAXI;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = GetJumboTaxiFreq();
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 180.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 4;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::SetupJumboWhineSound(uint8 emittingVol, uint32 freq)
{
	if (m_sQueueSample.m_fDistance < 170.0f) {
		m_sQueueSample.m_nVolume = ComputeVolume(emittingVol, 170.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 2;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_WHINE;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = freq;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 170.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 4;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::SetupJumboEngineSound(uint8 vol, uint32 freq)
{
	if (m_sQueueSample.m_fDistance < 180.0f) {
		uint8 emittingVol = vol - vol * gJumboVolOffsetPercentage / 100;
		m_sQueueSample.m_nVolume = ComputeVolume(emittingVol, 180.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 3;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_ENGINE;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = freq;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 180.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 4;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::SetupJumboFlySound(uint8 emittingVol)
{
	if (m_sQueueSample.m_fDistance < 440.0f) {
		m_sQueueSample.m_nVolume = ComputeVolume(emittingVol, 440.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_DIST_FLY;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_JUMBO_DIST_FLY);
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 440.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::SetupJumboRumbleSound(uint8 emittingVol)
{
	if (m_sQueueSample.m_fDistance < 240.0f) {
		m_sQueueSample.m_nVolume = ComputeVolume(emittingVol, 240.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 5;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_RUMBLE;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = TRUE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_JUMBO_RUMBLE);
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 240.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 12;
			m_sQueueSample.m_nPan = 0;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
			m_sQueueSample.m_nCounter = 6;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_RUMBLE;
			m_sQueueSample.m_nFrequency += 200;
			m_sQueueSample.m_nPan = 127;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

int32
cAudioManager::GetJumboTaxiFreq()
{
	float ratio = m_sQueueSample.m_fDistance / 180.0f;
	return (uint32)(ratio * 10950.0f) + 22050;
}

void
cAudioManager::ProcessPed(CPhysical *ped)
{
	cPedParams params;
	m_sQueueSample.m_vecPos = ped->GetPosition();
	params.m_bDistanceCalculated = FALSE;
	params.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
	params.m_pPed = (CPed *)ped;
	ProcessPedOneShots(params);
}

void
cAudioManager::ProcessPedOneShots(cPedParams &params)
{
	static uint8 iSound = 21;
	static uint32 iSplashFrame = 0;
	static uint8 iStep = 0;
	uint8 vol;
	float maxDistSquared;
	bool narrowSoundRange, stereo;
	CWeapon *weapon = nil;
	uint32 soundParams;
	for (uint16 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		narrowSoundRange = false;
		stereo = false;
		m_sQueueSample.m_bReflections = FALSE;
		switch (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i]) {
		case SOUND_SHIRT_WIND_FLAP:
			if (!params.m_pPed->IsPlayer() || !params.m_pPed->m_pMyVehicle)
				continue;
			if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] > 0.0f) {
				if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] > 1.0f)
					m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] = 1.0f;
				vol = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] * 90.0f;
			} else
				continue;
			switch (params.m_pPed->m_pMyVehicle->GetModelIndex()) {
			case MI_ANGEL:
			case MI_FREEWAY:
			case MI_AVENGER:
				m_sQueueSample.m_nSampleIndex = SFX_CAR_WIND_17;
				m_sQueueSample.m_nBankIndex = SFX_BANK_VTWIN;
				break;
			case MI_PCJ600:
				m_sQueueSample.m_nSampleIndex = SFX_CAR_WIND_20;
				m_sQueueSample.m_nBankIndex = SFX_BANK_SPORTS_BIKE;
				break;
			case MI_MANCHEZ:
			case MI_SANCHEZ:
				m_sQueueSample.m_nSampleIndex = SFX_CAR_WIND_19;
				m_sQueueSample.m_nBankIndex = SFX_BANK_HONDA250;
				break;
			case MI_PIZZABOY:
			case MI_NOODLEBOY:
			case MI_FAGGIO:
				m_sQueueSample.m_nSampleIndex = SFX_CAR_WIND_18;
				m_sQueueSample.m_nBankIndex = SFX_BANK_MOPED;
				break;
			default: continue;
			}
			m_sQueueSample.m_nCounter = 71;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 15.0f;
			maxDistSquared = 15.0f * 15.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_MINIGUN_ATTACK:
			m_sQueueSample.m_nSampleIndex = SFX_MINIGUN_FIRE_RIGHT;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_MINIGUN_FIRE_RIGHT);
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 150.0f;
			vol = 127;
			maxDistSquared = 150.0f * 150.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_MINIGUN_2:
			m_sQueueSample.m_nSampleIndex = SFX_MINIGUN_FIRE_LEFT;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 69;
			m_sQueueSample.m_nFrequency = 18569;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 150.0f;
			vol = 127.0f * m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			maxDistSquared = 150.0f * 150.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_MINIGUN_3:
			m_sQueueSample.m_nSampleIndex = SFX_MINIGUN_STOP;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = true;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_MINIGUN_STOP);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 150.0f;
			vol = 127;
			maxDistSquared = 150.0f * 150.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_GOLF_CLUB_SWING:
			narrowSoundRange = true;
			m_sQueueSample.m_nSampleIndex = SFX_GOLF_CLUB_SWING;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GOLF_CLUB_SWING);
			m_sQueueSample.m_nPriority = 0;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 100.0f;
			vol = 127;
			maxDistSquared = 100.0f * 100.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = FALSE;
			break;
		case SOUND_SKATING: {
			uint8 volume = (uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			uint32 kind = (uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] >> 8;
			m_sQueueSample.m_nSampleIndex = (m_anRandomTable[3] & 1) + SFX_UNUSED_278;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = true;
			m_sQueueSample.m_nFrequency = m_anRandomTable[1] % 1000 + 17000;
			if (kind == 0)
				m_sQueueSample.m_nFrequency = 3 * m_sQueueSample.m_nFrequency >> 2;
			m_sQueueSample.m_nPriority = 6;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 20.0f;
			vol = m_anRandomTable[2] % 20 + 70;
			vol = vol * volume / (uint32)MAX_VOLUME;
			maxDistSquared = 20.0f * 20.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		}
		case SOUND_FALL_LAND:
		case SOUND_FALL_COLLAPSE:
			if (params.m_pPed->bIsInTheAir)
				continue;
			vol = m_anRandomTable[3] % 20 + 100;
			maxDistSquared = 30.0f * 30.0f;
			if (params.m_pPed->m_nSurfaceTouched == SURFACE_WATER) {
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_WATER) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 4 + SFX_FOOTSTEP_WATER_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_WATER;
				} else {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_FOOTSTEP_CONCRETE_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
			} else if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_FALL_LAND) {
				m_sQueueSample.m_nSampleIndex = SFX_BODY_LAND;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			} else {
				m_sQueueSample.m_nSampleIndex = SFX_BODY_LAND_AND_FALL;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			}
			m_sQueueSample.m_nCounter = 1;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency / 17);
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_STEP_START:
		case SOUND_STEP_END:
			if (params.m_pPed->bIsInTheAir)
				continue;
			vol = m_anRandomTable[3] % 15 + 80;
			if (FindPlayerPed() != m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_pEntity)
				vol >>= 1;
			maxDistSquared = 20.0f * 20.0f;
			switch (params.m_pPed->m_nSurfaceTouched) {
			case SURFACE_GRASS:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_GRASS) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[1] % 5 + SFX_FOOTSTEP_GRASS_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_GRASS;
					break;
				}
				goto concrete;
			case SURFACE_HEDGE:
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_COL_VEG_1;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				break;
			case SURFACE_SAND:
			case SURFACE_SAND_BEACH:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_SAND) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + SFX_FOOTSTEP_SAND_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_SAND;
					break;
				}
				goto concrete;
			case SURFACE_GRAVEL:
			case SURFACE_MUD_DRY:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_GRAVEL) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 5 + SFX_FOOTSTEP_GRAVEL_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_GRAVEL;
					break;
				}
				goto concrete;
			case SURFACE_WOOD_CRATES:
			case SURFACE_WOOD_BENCH:
			case SURFACE_WOOD_SOLID:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_WOOD) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_FOOTSTEP_WOOD_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_WOOD;
					break;
				}
				goto concrete;
			case SURFACE_CAR:
			case SURFACE_GARAGE_DOOR:
			case SURFACE_CAR_PANEL:
			case SURFACE_THICK_METAL_PLATE:
			case SURFACE_SCAFFOLD_POLE:
			case SURFACE_LAMP_POST:
			case SURFACE_FIRE_HYDRANT:
			case SURFACE_GIRDER:
			case SURFACE_METAL_CHAIN_FENCE:
			case SURFACE_CONTAINER:
			case SURFACE_NEWS_VENDOR:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_METAL) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[0] % 5 + SFX_FOOTSTEP_METAL_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_METAL;
					break;
				}
				goto concrete;
			case SURFACE_WATER:
				if (m_nPlayerFootstepBank == SFX_BANK_FOOTSTEPS_WATER) {
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 4 + SFX_FOOTSTEP_WATER_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_FOOTSTEPS_WATER;
					break;
				}
				goto concrete;
			default:
			concrete:
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_FOOTSTEP_CONCRETE_1;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				break;
			}
			m_sQueueSample.m_nCounter =
				m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] - SOUND_STEP_START + 1;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency / 17);
			switch (params.m_pPed->m_nMoveState) {
			case PEDMOVE_WALK:
				vol >>= 2;
				m_sQueueSample.m_nFrequency = 9 * m_sQueueSample.m_nFrequency / 10;
				break;
			case PEDMOVE_RUN:
				vol >>= 1;
				m_sQueueSample.m_nFrequency = 11 * m_sQueueSample.m_nFrequency / 10;
				break;
			case PEDMOVE_SPRINT: m_sQueueSample.m_nFrequency = 12 * m_sQueueSample.m_nFrequency / 10; break;
			default: break;
			}
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 20.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_WEAPON_AK47_BULLET_ECHO: {
			uint32 weaponType = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			switch (weaponType) {
			case WEAPONTYPE_SPAS12_SHOTGUN: m_sQueueSample.m_nSampleIndex = SFX_SPAS12_TAIL_LEFT; break;
			case WEAPONTYPE_M60:
			case WEAPONTYPE_HELICANNON: m_sQueueSample.m_nSampleIndex = SFX_SPAS12_TAIL_LEFT; break;
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_MP5: m_sQueueSample.m_nSampleIndex = SFX_UZI_END_LEFT; break;
			case WEAPONTYPE_TEC9:
			case WEAPONTYPE_SILENCED_INGRAM: m_sQueueSample.m_nSampleIndex = SFX_TEC_TAIL; break;
			case WEAPONTYPE_M4:
			case WEAPONTYPE_RUGER:
			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE: m_sQueueSample.m_nSampleIndex = SFX_RUGER_TAIL; break;
			default: continue;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = true;
			switch (weaponType) {
			case WEAPONTYPE_SILENCED_INGRAM: m_sQueueSample.m_nFrequency = 26000; break;
			case WEAPONTYPE_TEC9: m_sQueueSample.m_nFrequency = 13000; break;
			case WEAPONTYPE_M4: m_sQueueSample.m_nFrequency = 15600; break;
			case WEAPONTYPE_LASERSCOPE: m_sQueueSample.m_nFrequency = 7904; break;
			case WEAPONTYPE_SNIPERRIFLE: m_sQueueSample.m_nFrequency = 9959; break;
			default:
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
				break;
			}
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 120.0f;
			vol = m_anRandomTable[4] % 10 + 95;
			maxDistSquared = 120.0f * 120.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		}
		case SOUND_WEAPON_FLAMETHROWER_FIRE:
			m_sQueueSample.m_nSampleIndex = SFX_FLAMETHROWER_START_LEFT;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_FLAMETHROWER_START_LEFT);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 85;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			stereo = true;
			break;
		case SOUND_WEAPON_SHOT_FIRED:
			weapon = params.m_pPed->GetWeapon();
			if (!weapon)
				continue;
			switch (weapon->m_eWeaponType) {
			case WEAPONTYPE_PYTHON:
				m_sQueueSample.m_nSampleIndex = SFX_PYTHON_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = true;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PYTHON_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = 127;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_COLT45:
				m_sQueueSample.m_nSampleIndex = SFX_COLT45_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = true;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COLT45_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[1] % 10 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_ROCKET:
			case WEAPONTYPE_ROCKETLAUNCHER:
				m_sQueueSample.m_nSampleIndex = SFX_ROCKET_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = true;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_ROCKET_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 1;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[0] % 20 + 95;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_FLAMETHROWER:
				m_sQueueSample.m_nSampleIndex = SFX_FLAMETHROWER;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = 9;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_FLAMETHROWER) +
					(10 * m_sQueueSample.m_nEntityIndex & 2047);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_MaxDistance = 60.0f;
				vol = 105;
				maxDistSquared = 60.0f * 60.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nFramesToPlay = 6;
				m_sQueueSample.m_bStatic = FALSE;
				stereo = false;
				break;
			case WEAPONTYPE_M60:
			case WEAPONTYPE_HELICANNON:
				m_sQueueSample.m_nSampleIndex = SFX_M60_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = true;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_M60_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = 127;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_MP5:
				m_sQueueSample.m_nSampleIndex = SFX_MP5_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = true;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_MP5_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 113;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_TEC9:
				m_sQueueSample.m_nSampleIndex = SFX_TEC_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = true;
				m_sQueueSample.m_nFrequency = RandomDisplacement(500) + 17000;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 85;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SILENCED_INGRAM:
				m_sQueueSample.m_nSampleIndex = SFX_TEC_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = true;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 34000;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 85;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_RUGER:
				m_sQueueSample.m_nSampleIndex = SFX_RUGER_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = true;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RUGER_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_M4:
				m_sQueueSample.m_nSampleIndex = SFX_RUGER_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = true;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 43150;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 105;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_MINIGUN:
				m_sQueueSample.m_nSampleIndex = SFX_UZI_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = true;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_UZI_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[3] % 15 + 113;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE:
				m_sQueueSample.m_nSampleIndex = SFX_SNIPER_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = true;
				if (weapon->m_eWeaponType == WEAPONTYPE_SNIPERRIFLE)
					m_sQueueSample.m_nFrequency = 25472;
				else
					m_sQueueSample.m_nFrequency = 20182;
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[4] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SPAS12_SHOTGUN:
				m_sQueueSample.m_nSampleIndex = SFX_SPAS12_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = true;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SPAS12_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[2] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			case WEAPONTYPE_SHOTGUN:
			case WEAPONTYPE_STUBBY_SHOTGUN:
				m_sQueueSample.m_nSampleIndex = SFX_SHOTGUN_LEFT;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nCounter = iSound++;
				narrowSoundRange = true;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SHOTGUN_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 120.0f;
				vol = m_anRandomTable[2] % 10 + 115;
				maxDistSquared = 120.0f * 120.0f;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			default: continue;
			}
			break;
		case SOUND_WEAPON_RELOAD:
			switch ((uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i]) {
			case WEAPONTYPE_COLT45:
			case WEAPONTYPE_PYTHON:
				m_sQueueSample.m_nSampleIndex = SFX_PISTOL_RELOAD;
				narrowSoundRange = true;
				vol = 75;
				m_sQueueSample.m_nCounter = iSound++;
				m_sQueueSample.m_nFrequency =
					SampleManager.GetSampleBaseFrequency(SFX_PISTOL_RELOAD) + RandomDisplacement(300);
				break;
			case WEAPONTYPE_TEC9:
			case WEAPONTYPE_UZI:
			case WEAPONTYPE_SILENCED_INGRAM:
			case WEAPONTYPE_MP5:
			case WEAPONTYPE_M4:
			case WEAPONTYPE_M60:
			case WEAPONTYPE_HELICANNON:
				m_sQueueSample.m_nSampleIndex = SFX_AK47_RELOAD;
				narrowSoundRange = true;
				vol = 75;
				m_sQueueSample.m_nCounter = iSound++;
				m_sQueueSample.m_nFrequency = 39243;
				break;
			case WEAPONTYPE_SHOTGUN:
			case WEAPONTYPE_SPAS12_SHOTGUN:
			case WEAPONTYPE_STUBBY_SHOTGUN:
			case WEAPONTYPE_RUGER:
				m_sQueueSample.m_nSampleIndex = SFX_AK47_RELOAD;
				narrowSoundRange = true;
				vol = 75;
				m_sQueueSample.m_nCounter = iSound++;
				m_sQueueSample.m_nFrequency = 30290;
				break;
			case WEAPONTYPE_ROCKET:
			case WEAPONTYPE_ROCKETLAUNCHER:
				m_sQueueSample.m_nSampleIndex = SFX_ROCKET_RELOAD;
				narrowSoundRange = true;
				vol = 75;
				m_sQueueSample.m_nCounter = iSound++;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_ROCKET_RELOAD);
				break;
			case WEAPONTYPE_SNIPERRIFLE:
			case WEAPONTYPE_LASERSCOPE:
				m_sQueueSample.m_nSampleIndex = SFX_RIFLE_RELOAD;
				narrowSoundRange = true;
				vol = 75;
				m_sQueueSample.m_nCounter = iSound++;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RIFLE_RELOAD);
				break;
			default: continue;
			}
			m_sQueueSample.m_nFrequency += RandomDisplacement(300);
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_WEAPON_HIT_PED:
			m_sQueueSample.m_nSampleIndex = SFX_BULLET_PED;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = true;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BULLET_PED);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 3);
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[0] % 20 + 90;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			break;
		case SOUND_WEAPON_CHAINSAW_MADECONTACT:
			if (FindVehicleOfPlayer())
				continue;
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			if (SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW) == LOADING_STATUS_LOADING)
				continue;
			if ((uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] != ENTITY_TYPE_PED)
				ReportCollision(params.m_pPed, params.m_pPed, 6, 1, 0.0f, 0.09f);
			m_sQueueSample.m_nSampleIndex = SFX_CAR_CHAINSAW_ATTACK;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = RandomDisplacement(500) + 22000;
			m_sQueueSample.m_nPriority = 0;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 127;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_CHAINSAW_ATTACK:
			if (FindVehicleOfPlayer())
				continue;
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			if (SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW) == LOADING_STATUS_LOADING)
				continue;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_CHAINSAW_ATTACK;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = 27000;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			vol = 100;
			maxDistSquared = 60.0f * 60.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_CHAINSAW_IDLE:
			if (FindVehicleOfPlayer())
				continue;
			if (!SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW)) {
				SampleManager.LoadSampleBank(SFX_BANK_CAR_CHAINSAW);
				continue;
			}
			if (SampleManager.IsSampleBankLoaded(SFX_BANK_CAR_CHAINSAW) == LOADING_STATUS_LOADING)
				continue;
			vol = 100;
			if (!params.m_pPed->IsPlayer() && CTimer::GetTimeInMilliseconds() < D_3D8B90 + 1500)
				vol = 1;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_CHAINSAW_IDLE;
			m_sQueueSample.m_nBankIndex = SFX_BANK_CAR_CHAINSAW;
			m_sQueueSample.m_nCounter = 70;
			m_sQueueSample.m_nFrequency = 27000;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bStatic = FALSE;
			break;
		case SOUND_WEAPON_BAT_ATTACK:
		case SOUND_WEAPON_KNIFE_ATTACK:
			soundParams = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			if ((uint8)soundParams == ENTITY_TYPE_PED) {
				switch (soundParams >> 8) {
				case WEAPONTYPE_SCREWDRIVER:
				case WEAPONTYPE_KNIFE:
				case WEAPONTYPE_CLEAVER:
				case WEAPONTYPE_MACHETE:
				case WEAPONTYPE_KATANA:
					if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_WEAPON_KNIFE_ATTACK)
						m_sQueueSample.m_nSampleIndex = SFX_KNIFE_SLASH;
					else
						m_sQueueSample.m_nSampleIndex = SFX_KNIFE_STAB;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
					m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
					break;
				case WEAPONTYPE_HAMMER:
					m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 2 + SFX_HAMMER_HIT_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
					m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
					break;
				default:
					m_sQueueSample.m_nSampleIndex = SFX_BAT_HIT_LEFT;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = RandomDisplacement(2000) + 22000;
					stereo = true;
					break;
				}
			} else {
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 6 + SFX_COL_CAR_PANEL_1;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			}
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = true;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[2] % 20 + 100;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_FIGHT_37:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_38:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_39:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_40:
		case SOUND_186:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_41:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_42:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_2;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_43:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_44:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_45:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_4;
			m_sQueueSample.m_nFrequency = 20000;
			goto AddFightSound;
		case SOUND_FIGHT_46:
		case SOUND_187:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
			m_sQueueSample.m_nFrequency = 18000;
			goto AddFightSound;
		case SOUND_FIGHT_47:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
			m_sQueueSample.m_nFrequency = 16500;
			goto AddFightSound;
		case SOUND_FIGHT_48:
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_5;
			m_sQueueSample.m_nFrequency = 20000;
		AddFightSound:
			soundParams = m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i];
			if ((uint8)soundParams == ENTITY_TYPE_PED) {
				if (soundParams >> 8 == WEAPONTYPE_BRASSKNUCKLE && params.m_pPed->m_curFightMove == 4) {
					if (!params.m_pPed->m_pDamageEntity)
						m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 2 + SFX_HAMMER_HIT_1;
					else if (((CEntity *)params.m_pPed->m_pDamageEntity)->IsPed())
						m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 2 + SFX_HAMMER_HIT_1;
					else
						m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 2 + SFX_HAMMER_HIT_1;
				}
			} else {
				m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 6 + SFX_COL_CAR_PANEL_1;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = true;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[3] % 26 + 100;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_SPLASH:
			if (m_FrameCounter <= iSplashFrame)
				continue;
			iSplashFrame = m_FrameCounter + 6;
			m_sQueueSample.m_nSampleIndex = SFX_SPLASH_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = true;
			m_sQueueSample.m_nFrequency = RandomDisplacement(1400) + 20000;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 40.0f;
			vol = m_anRandomTable[2] % 30 + 70;
			maxDistSquared = 40.0f * 40.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_PED_CRUNCH:
			m_sQueueSample.m_nSampleIndex = iStep + SFX_PED_CRUNCH_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 48;
			m_sQueueSample.m_nFrequency = RandomDisplacement(6000) + 16000;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 40.0f;
			maxDistSquared = 40.0f * 40.0f;
			vol = m_anRandomTable[4] % 20 + 55;
			iStep = (iStep + 1) & 1;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_MELEE_ATTACK_START:
			soundParams = (uint32)m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i] >> 8;
			switch (soundParams) {
			case WEAPONTYPE_SCREWDRIVER:
			case WEAPONTYPE_KNIFE:
			case WEAPONTYPE_CLEAVER:
			case WEAPONTYPE_MACHETE:
			case WEAPONTYPE_KATANA: m_sQueueSample.m_nSampleIndex = SFX_KNIFE_SWING; break;
			default: m_sQueueSample.m_nSampleIndex = SFX_GOLF_CLUB_SWING; break;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = iSound++;
			narrowSoundRange = true;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			if (soundParams == WEAPONTYPE_UNARMED || soundParams == WEAPONTYPE_BRASSKNUCKLE)
				vol = m_anRandomTable[1] % 10 + 35;
			else
				vol = m_anRandomTable[2] % 20 + 70;
			maxDistSquared = 30.0f * 30.0f;
			m_sQueueSample.m_nLoopCount = 1;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_bStatic = TRUE;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		default: SetupPedComments(params, m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i]); continue;
		}
		if (narrowSoundRange && iSound > 60)
			iSound = 21;
		if (params.m_fDistance < maxDistSquared) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			if (m_sQueueSample.m_nSampleIndex == SFX_CAR_CHAINSAW_IDLE && vol == 1)
				m_sQueueSample.m_nVolume = vol;
			else
				m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (stereo) {
					if (m_sQueueSample.m_fDistance < 0.2f * m_sQueueSample.m_MaxDistance) {
						m_sQueueSample.m_bIs2D = TRUE;
						m_sQueueSample.m_nPan = 0;
					} else
						stereo = false;
				}
				AudioManager.AddSampleToRequestedQueue();
				if (stereo) {
					m_sQueueSample.m_nPan = 127;
					m_sQueueSample.m_nSampleIndex++;
					if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i] == SOUND_WEAPON_SHOT_FIRED &&
						weapon->m_eWeaponType == WEAPONTYPE_FLAMETHROWER)
						m_sQueueSample.m_nCounter++;
					else {
						m_sQueueSample.m_nCounter = iSound++;
						if (iSound > 60)
							iSound = 21;
					}
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	}
}

void
cAudioManager::SetPedTalkingStatus(CPed *ped, uint8 status)
{
	if (ped)
		ped->m_speech.m_canTalk = status;
}

void
cAudioManager::SetPlayersMood(uint8 mood, uint32 time)
{
	if (!m_bIsInitialised)
		return;
	if (mood < MAX_PLAYER_MOODS) {
		m_nPlayerMood = mood;
		m_nPlayerMoodTimer = CTimer::GetTimeInMilliseconds() + time;
	}
}

void
cAudioManager::ProcessPlayerMood()
{
	uint32 curTime = CTimer::GetTimeInMilliseconds();
	if (m_nPlayerMoodTimer > curTime)
		return;
	CPlayerPed *playerPed = FindPlayerPed();
	if (!playerPed)
		return;
	if (playerPed->m_Wanted.m_nWantedLevel > 3)
		m_nPlayerMood = PLAYER_MOOD_ANGRY;
	else if (playerPed->m_Wanted.m_nWantedLevel > 1)
		m_nPlayerMood = PLAYER_MOOD_PISSED_OFF;
	else if (CTheScripts::LastMissionPassedTime != -1) {
		if (curTime >= CTheScripts::LastMissionPassedTime) {
			if (curTime < CTheScripts::LastMissionPassedTime + 180000)
				m_nPlayerMood = PLAYER_MOOD_WISECRACKING;
			else
				m_nPlayerMood = PLAYER_MOOD_CALM;
		} else
			CTheScripts::LastMissionPassedTime = curTime;
	} else
		m_nPlayerMood = PLAYER_MOOD_CALM;
}

void
cAudioManager::SetupPedComments(cPedParams &params, uint16 sound)
{
	CPed *ped = params.m_pPed;
	uint8 vol;
	float maxDist, maxDistSquared;
	tPedComment pedComment;
	if (ped) {
		if (!ped->m_speech.m_canTalk)
			return;
		m_bGenericSfx = FALSE;
		pedComment.m_nSampleIndex = GetPedCommentSfx(params.m_pPed, sound);
		if (pedComment.m_nSampleIndex == NO_SAMPLE)
			return;
		maxDistSquared = 40.0f * 40.0f;
		maxDist = 40.0f;
	} else {
		m_bGenericSfx = TRUE;
		switch (sound) {
		case SOUND_INJURED_PED_MALE_OUCH:
			maxDistSquared = 40.0f * 40.0f;
			maxDist = 40.0f;
			pedComment.m_nSampleIndex =
				m_anRandomTable[m_sQueueSample.m_nEntityIndex & 3] % 51 + SFX_COMMENT_MALE_PAIN_01;
			break;
		case SOUND_INJURED_PED_FEMALE:
			maxDistSquared = 40.0f * 40.0f;
			maxDist = 40.0f;
			pedComment.m_nSampleIndex =
				m_anRandomTable[m_sQueueSample.m_nEntityIndex & 3] % 34 + SFX_COMMENT_FEMALE_PAIN_01;
			break;
		case SOUND_PED_VCPA_PLAYER_FOUND:
			maxDistSquared = 400.0f * 400.0f;
			maxDist = 400.0f;
			pedComment.m_nSampleIndex = m_anRandomTable[m_sQueueSample.m_nEntityIndex & 3] % 29 + SFX_COMMENT_BCHAT_1;
			break;
		case SOUND_PED_HELI_PLAYER_FOUND:
			maxDistSquared = 400.0f * 400.0f;
			maxDist = 400.0f;
			pedComment.m_nSampleIndex = m_anRandomTable[m_sQueueSample.m_nEntityIndex & 3] % 29 + SFX_COMMENT_HCHAT_1;
			break;
		default: return;
		}
	}
	if (params.m_fDistance < maxDistSquared) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		if (CWorld::GetIsLineOfSightClear(
				TheCamera.GetPosition(), m_sQueueSample.m_vecPos, true, false, false, false, false, false))
			vol = MAX_VOLUME;
		else
			vol = 31;
		m_sQueueSample.m_nVolume = ComputeVolume(vol, maxDist, m_sQueueSample.m_fDistance);
		pedComment.m_nLoadingTimeout = 10;
		if (m_sQueueSample.m_nVolume > 0) {
			pedComment.m_nEntityIndex = m_sQueueSample.m_nEntityIndex;
			pedComment.m_vecPos = m_sQueueSample.m_vecPos;
			pedComment.m_fDistance = m_sQueueSample.m_fDistance;
			pedComment.m_nVolume = m_sQueueSample.m_nVolume;
			switch (sound) {
			case SOUND_PED_DAMAGE:
			case SOUND_PED_HIT:
			case SOUND_PED_LAND: pedComment.unk_26 = 1; break;
			default: pedComment.unk_26 = 0; break;
			}
			m_sPedComments.Add(&pedComment);
		}
	}
}

uint32
cAudioManager::GetPedCommentSfx(CPed *ped, uint16 sound)
{
	if (ped->m_nPedState == PED_FALL) {
		switch (sound) {
		case SOUND_PED_DAMAGE:
		case SOUND_PED_HIT:
		case SOUND_PED_LAND: break;
		default: return NO_SAMPLE;
		}
	}
	if (ped->m_getUpTimer == 0xFFFFFFFF || CTimer::m_snTimeInMilliseconds < ped->m_getUpTimer) {
		switch (sound) {
		case SOUND_PED_DAMAGE:
		case SOUND_PED_HIT:
		case SOUND_PED_LAND: break;
		default: return NO_SAMPLE;
		}
	}
	if (ped->IsPlayer())
		return GetPlayerTalkSfx(ped, sound);
	int32 model = ped->m_modelIndex;
	switch ((uint32)model) {
	case 0: return GetPlayerTalkSfx(ped, sound);
	case MI_COP: return GetCopTalkSfx(ped, sound);
	case MI_SWAT: return GetSwatTalkSfx(ped, sound);
	case MI_FBI: return GetFBITalkSfx(ped, sound);
	case MI_ARMY: return GetArmyTalkSfx(ped, sound);
	case MI_MEDIC: return GetMedicTalkSfx(ped, sound);
	case MI_FIREMAN: return GetFiremanTalkSfx(ped, sound);
	case MI_MALE01: return GetDefaultTalkSfx(ped, sound);
	case MI_TAXI_D: return GetHFORITalkSfx(ped, sound);
	case MI_PIMP: return GetHFOSTTalkSfx(ped, sound);
	case MI_CRIMINAL01: return GetHMYSTTalkSfx(ped, sound);
	case MI_CRIMINAL02: return GetHMOSTTalkSfx(ped, sound);
	case MI_MALE02: return GetHFYRITalkSfx(ped, sound);
	case MI_MALE03: return GetHFORITalkSfx(ped, sound);
	case MI_FATMALE01: return GetHMORITalkSfx(ped, sound);
	case MI_FATMALE02: return GetHMORITalkSfx(ped, sound);
	case MI_FEMALE01: return GetHFYBETalkSfx(ped, sound);
	case MI_FEMALE02: return GetHFOBETalkSfx(ped, sound);
	case MI_FEMALE03: return GetHMYBETalkSfx(ped, sound);
	case MI_FATFEMALE01: return GetHMYRITalkSfx(ped, sound);
	case MI_FATFEMALE02: return GetHFYBUTalkSfx(ped, sound);
	case MI_PROSTITUTE: return GetHFYMDTalkSfx(ped, sound);
	case MI_PROSTITUTE2: return GetHFYCGTalkSfx(ped, sound);
	case MI_P_MAN1: return GetHFYPRTalkSfx(ped, sound);
	case MI_P_MAN2: return GetHFOTRTalkSfx(ped, sound);
	case MI_P_WOM1: return GetHMOTRTalkSfx(ped, sound);
	case MI_P_WOM2: return GetHMYAPTalkSfx(ped, sound);
	case MI_CT_MAN1: return GetHMOCATalkSfx(ped, sound);
	case MI_CT_MAN2: return GetBMODKTalkSfx(ped, sound);
	case MI_CT_WOM1: return GetBMYCRTalkSfx(ped, sound);
	case MI_CT_WOM2: return GetBFYSTTalkSfx(ped, sound);
	case MI_LI_MAN1: return GetBFOSTTalkSfx(ped, sound);
	case MI_LI_MAN2: return GetBMYSTTalkSfx(ped, sound);
	case MI_LI_WOM1: return GetBMOSTTalkSfx(ped, sound);
	case MI_LI_WOM2: return GetBFYRITalkSfx(ped, sound);
	case MI_DOCKER1: return GetBFORITalkSfx(ped, sound);
	case MI_DOCKER2: return GetBFORITalkSfx(ped, sound);
	case MI_SCUM_MAN: return GetBFYBETalkSfx(ped, sound);
	case MI_SCUM_WOM: return GetBMYBETalkSfx(ped, sound);
	case MI_WORKER1: return GetBFOBETalkSfx(ped, sound);
	case MI_WORKER2: return GetBMOBETalkSfx(ped, sound);
	case MI_B_MAN1: return GetBMYBUTalkSfx(ped, sound);
	case MI_B_MAN2: return GetBFYPRTalkSfx(ped, sound);
	case MI_B_MAN3: return GetBFOTRTalkSfx(ped, sound);
	case MI_B_WOM1: return GetBMOTRTalkSfx(ped, sound);
	case MI_B_WOM2: return GetBMYPITalkSfx(ped, sound);
	case MI_B_WOM3: return GetBMYBBTalkSfx(ped, sound);
	case MI_MOD_MAN: return GetWMYCRTalkSfx(ped, sound);
	case MI_MOD_WOM: return GetWFYSTTalkSfx(ped, sound);
	case MI_ST_MAN: return GetWFOSTTalkSfx(ped, sound);
	case MI_ST_WOM: return GetWMYSTTalkSfx(ped, sound);
	case MI_FAN_MAN1: return GetWMOSTTalkSfx(ped, sound);
	case MI_FAN_MAN2: return GetWFYRITalkSfx(ped, sound);
	case MI_FAN_WOM: return GetWFORITalkSfx(ped, sound);
	case MI_HOS_MAN: return GetWMYRITalkSfx(ped, sound);
	case MI_HOS_WOM: return GetWMORITalkSfx(ped, sound);
	case MI_CONST1: return GetWFYBETalkSfx(ped, sound);
	case MI_CONST2: return GetWMYBETalkSfx(ped, sound);
	case MI_SHOPPER1: return GetWFOBETalkSfx(ped, sound);
	case MI_SHOPPER2: return GetWMOBETalkSfx(ped, sound);
	case MI_SHOPPER3: return GetWMYCWTalkSfx(ped, sound);
	case MI_STUD_MAN: return GetWMYGOTalkSfx(ped, sound);
	case MI_STUD_WOM: return GetWFOGOTalkSfx(ped, sound);
	case MI_CAS_MAN: return GetWMOGOTalkSfx(ped, sound);
	case MI_CAS_WOM: return GetWFYLGTalkSfx(ped, sound);
	case MI_CAMP_MAN: return GetCAMPMANTalkSfx(ped, sound);
	case MI_CAMP_WOM: return GetCAMPWOMTalkSfx(ped, sound);
	case 77: return GetJFOTOTalkSfx(ped, sound);
	case 78: return GetJMOTOTalkSfx(ped, sound);
	case MI_GANG01: return GetGangLeoneATalkSfx(ped, sound);
	case MI_GANG02: return GetGangLeoneBTalkSfx(ped, sound);
	case MI_GANG03: return GetGangTriadATalkSfx(ped, sound);
	case MI_GANG04: return GetGangTriadBTalkSfx(ped, sound);
	case MI_GANG05: return GetGangDiabloATalkSfx(ped, sound);
	case MI_GANG06: return GetGangDiabloBTalkSfx(ped, sound);
	case MI_GANG07: return GetGangYakuzaATalkSfx(ped, sound);
	case MI_GANG08: return GetGangYakuzaBTalkSfx(ped, sound);
	case MI_GANG09: return GetGangYardieATalkSfx(ped, sound);
	case MI_GANG10: return GetGangYardieBTalkSfx(ped, sound);
	case MI_GANG11: return GetGangColumbianATalkSfx(ped, sound);
	case MI_GANG12: return GetGangColumbianBTalkSfx(ped, sound);
	case MI_PGA: return GetGangHoodATalkSfx(ped, sound);
	case MI_PGB: return GetGangHoodBTalkSfx(ped, sound);
	case MI_GANG15: return GetGangForelliATalkSfx(ped, sound);
	case MI_GANG16: return GetGangForelliBTalkSfx(ped, sound);
	case MI_GANG17: return GetGangSindaccosATalkSfx(ped, sound);
	case MI_GANG18: return GetGangSindaccosBTalkSfx(ped, sound);
	case MI_VICE1:
	case MI_VICE2:
	case MI_VICE3:
	case MI_VICE4:
	case MI_VICE5:
	case MI_VICE7:
	case MI_VICE8: return GetViceWhiteTalkSfx(ped, sound);
	case MI_VICE6: return GetViceBlackTalkSfx(ped, sound);
	case MI_SPECIAL01:
	case MI_SPECIAL02:
	case MI_SPECIAL03:
	case MI_SPECIAL04:
	case MI_SPECIAL05:
	case MI_SPECIAL06:
	case MI_SPECIAL07:
	case MI_SPECIAL08:
	case MI_SPECIAL09:
	case MI_SPECIAL10:
	case MI_SPECIAL11:
	case MI_CUTOBJ01:
	case MI_CUTOBJ02:
	case MI_CUTOBJ03:
	case MI_CUTOBJ04:
	case MI_CUTOBJ05:
	case MI_CUTOBJ06:
	case MI_CUTOBJ07:
	case MI_CUTOBJ08:
	case MI_CUTOBJ09:
	case MI_CUTOBJ10: return GetSpecialCharacterTalkSfx(ped, model, sound);
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
}

uint32
cAudioManager::GetPlayerTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx, phrase, count;
	if (m_bIsPlayerShutUp)
		return NO_SAMPLE;
	switch (sound) {
	case SOUND_PED_DEATH:
	case SOUND_PED_PLAYER_AFTERSEX: return NO_SAMPLE;
	case SOUND_PED_DAMAGE:
	case SOUND_PED_BULLET_HIT: GetPhrase(sfx, ped->m_lastComment, 4797, 16); break;
	case SOUND_PED_HIT:
	case SOUND_PED_DEFEND: GetPhrase(sfx, ped->m_lastComment, 4813, 15); break;
	case SOUND_PED_LAND: GetPhrase(sfx, ped->m_lastComment, 4785, 12); break;
	case SOUND_PED_BURNING: GetPhrase(sfx, ped->m_lastComment, 4828, 7); break;
	case SOUND_PED_PLAYER_REACTTOCOP:
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4835;
			count = 12;
			break;
		case 2:
			phrase = 4229;
			count = 16;
			break;
		case 3:
			phrase = 4482;
			count = 25;
			break;
		case 0:
		default:
			phrase = 4482;
			count = 25;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	case SOUND_PED_PLAYER_FARFROMCOPS: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4847;
			count = 25;
			break;
		case 2:
			phrase = 4245;
			count = 25;
			break;
		case 3:
			phrase = 4506;
			count = 20;
			break;
		case 0:
		default:
			phrase = 4506;
			count = 20;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CRASH_CAR:
	case SOUND_PED_ANNOYED_DRIVER: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4872;
			count = 25;
			break;
		case 2:
			phrase = 4270;
			count = 29;
			break;
		case 3:
			phrase = 5009;
			count = 17;
			break;
		case 0:
		default:
			phrase = 4526;
			count = 31;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	case SOUND_PED_ATTACK: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4897;
			count = 18;
			break;
		case 2:
			phrase = 4299;
			count = 39;
			break;
		case 3:
			phrase = 5026;
			count = 20;
			break;
		case 0:
		default:
			phrase = 4557;
			count = 42;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	case SOUND_PED_CAR_JACKED: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4915;
			count = 11;
			break;
		case 2:
			phrase = 4338;
			count = 16;
			break;
		case 3:
			phrase = 5046;
			count = 17;
			break;
		case 0:
		default:
			phrase = 4599;
			count = 23;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	case SOUND_PED_CAR_JACKING: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4926;
			count = 25;
			break;
		case 2:
			phrase = 4354;
			count = 33;
			break;
		case 3:
			phrase = 5063;
			count = 12;
			break;
		case 0:
		default:
			phrase = 4622;
			count = 39;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	case SOUND_PED_MUGGING: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 8)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		return NO_SAMPLE;
	}
	case SOUND_PED_SOLICIT: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4399;
			count = 8;
			break;
		case 2:
			phrase = 4399;
			count = 8;
			break;
		case 3:
			phrase = 5090;
			count = 11;
			break;
		case 0:
		default:
			phrase = 4677;
			count = 18;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	case SOUND_PED_AIMING: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 8)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4960;
			count = 18;
			break;
		case 2:
			phrase = 4407;
			count = 29;
			break;
		case 3:
			phrase = 5101;
			count = 19;
			break;
		case 0:
		default:
			phrase = 4695;
			count = 35;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	case SOUND_PED_PLAYER_BEFORESEX:
		switch (m_nPlayerMood) {
		case 2:
			phrase = 4436;
			count = 10;
			break;
		case 0:
			phrase = 4730;
			count = 11;
			break;
		case 1:
			phrase = 4436;
			count = 10;
			break;
		case 3:
			phrase = 5120;
			count = 10;
			break;
		default:
			phrase = 4730;
			count = 10;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	case SOUND_PED_ON_FIRE: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 8)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 2:
			phrase = 4446;
			count = 36;
			break;
		case 0:
			phrase = 4741;
			count = 30;
			break;
		case 1:
			phrase = 4978;
			count = 31;
			break;
		case 3:
			phrase = 5130;
			count = 26;
			break;
		default:
			phrase = 4730;
			count = 30;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetMariaTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 2805, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2809, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2811, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2814, 2); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetDonaldLoveTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1060, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1063, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1065, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1068, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetJdOtooleTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 2278, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2281, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2284, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetleonMcaffreyTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 2290, 5); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2295, 4); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2299, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2302, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetSalvatoreTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 3749, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3753, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3756, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3758, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetToshikoTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5234, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 5238, 4); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 5242, 5); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 5247, 3); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetMickeyHamfistsTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2838, 4); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2842, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2846, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2850, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2852, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 2856, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 2858, 4); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 2844, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2848, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2854, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBiker1TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 392, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 395, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 401, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 405, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 408, 2); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 399, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 403, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 410, 3); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBiker2TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 434, 1); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 413, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 416, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 421, 3); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 426, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 429, 2); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 419, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 424, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 431, 3); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGrdAng1TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1986, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1989, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1994, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1998, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2001, 2); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1992, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1996, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2003, 3); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGrdAng2TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2010, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2013, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2019, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2023, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2026, 2); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 2017, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2021, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2028, 3); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGenericMaleTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	m_bGenericSfx = 1;
	switch (sound) {
	case SOUND_PED_BULLET_HIT:
	case SOUND_PED_DEFEND: GetPhrase(sfx, ped->m_lastComment, 2615, 51); break;
	case SOUND_PED_DEATH: GetPhrase(sfx, ped->m_lastComment, 2587, 28); break;
	case SOUND_PED_BURNING: GetPhrase(sfx, ped->m_lastComment, 2666, 21); break;
	case SOUND_PED_FLEE_SPRINT: GetPhrase(sfx, ped->m_lastComment, 2687, 23); break;
	default: return NO_SAMPLE;
	}
	return sfx;
}

uint32
cAudioManager::GetGenericFemaleTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	m_bGenericSfx = 1;
	switch (sound) {
	case SOUND_PED_BULLET_HIT:
	case SOUND_PED_DEFEND: GetPhrase(sfx, ped->m_lastComment, 1480, 34); break;
	case SOUND_PED_DEATH: GetPhrase(sfx, ped->m_lastComment, 1464, 16); break;
	case SOUND_PED_BURNING: GetPhrase(sfx, ped->m_lastComment, 1514, 11); break;
	case SOUND_PED_FLEE_SPRINT: GetPhrase(sfx, ped->m_lastComment, 1525, 13); break;
	case SOUND_PED_PLAYER_BEFORESEX: GetPhrase(sfx, ped->m_lastComment, 1538, 11); break;
	default: return NO_SAMPLE;
	}
	return sfx;
}

uint32
cAudioManager::GetDefaultTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2532, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2523, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2530, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2526, 4); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2534, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2537, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2539, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2541, 1); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_EVADE:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_FEMALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetCopTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ARREST_COP: GetPhrase(sfx, ped->m_lastComment, 766, 2); break;
	case SOUND_PED_PED_COLLISION:
		if (FindPlayerPed()->m_Wanted.m_nWantedLevel <= 0)
			return NO_SAMPLE;
		GetPhrase(sfx, ped->m_lastComment, 768, 3);
		break;
	case SOUND_PED_COP_LITTLECOPSAROUND: {
		PedState state = FindPlayerPed()->m_nPedState;
		if (state == PED_ARRESTED || state == PED_DEAD || state == PED_DIE)
			return NO_SAMPLE;
		GetPhrase(sfx, ped->m_lastComment, 771, 6);
		break;
	}
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 777, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 779, 3); break;
	case SOUND_PED_COP_ASK_FOR_ID: {
		static uint8 cooldown = 0;
		if (cooldown == 0) {
			cooldown = 1;
			return NO_SAMPLE;
		}
		if (++cooldown == 4)
			cooldown = 0;
		return NO_SAMPLE;
	}
	case SOUND_PED_PULLOUTWEAPON:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_COP_MANYCOPSAROUND:
	case SOUND_PED_GUNAIMEDAT2:
	case SOUND_PED_COP_ALONE:
	case SOUND_PED_GUNAIMEDAT3: return NO_SAMPLE;
	case SOUND_PED_COP_TARGETING: GetPhrase(sfx, ped->m_lastComment, 782, 6); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	sfx += (m_sQueueSample.m_nEntityIndex % 6) * 22;
	return sfx;
}

uint32
cAudioManager::GetSwatTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_EVADE: return NO_SAMPLE;
	case SOUND_PED_COP_HELIPILOTPHRASE: GetPhrase(sfx, ped->m_lastComment, 4189, 2); break;
	case SOUND_PED_COP_TARGETING: GetPhrase(sfx, ped->m_lastComment, 4191, 5); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	int32 odd = m_sQueueSample.m_nEntityIndex % 2;
	sfx += odd * 7;
	return sfx;
}

uint32
cAudioManager::GetFBITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_COP_MANYCOPSAROUND:
	case SOUND_PED_GUNAIMEDAT2:
	case SOUND_PED_GUNAIMEDAT3:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CRASH_CAR: return NO_SAMPLE;
	case SOUND_PED_COP_TARGETING: GetPhrase(sfx, ped->m_lastComment, 1390, 5); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	int32 odd = m_sQueueSample.m_nEntityIndex % 2;
	sfx += odd * 5;
	return sfx;
}

uint32
cAudioManager::GetArmyTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetMedicTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_LEAVE_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 314, 4); break;
	case SOUND_PED_HEALING: GetPhrase(sfx, ped->m_lastComment, 318, 4); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	int32 odd = m_sQueueSample.m_nEntityIndex % 2;
	sfx += odd * 8;
	return sfx;
}

uint32
cAudioManager::GetFiremanTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFOSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3143, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3148, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3138, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3127, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3134, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3130, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3136, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3140, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3145, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ROBBED:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMYSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 905, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 909, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 911, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 916, 3); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 898, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 901, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 907, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 914, 2); break;
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 919, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMOSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 936, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 941, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 931, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 920, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 927, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 923, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 929, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 933, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 938, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_CHAT_SEXY_MALE: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFYRITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2555, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2545, 4); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2558, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2553, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2542, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2549, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2551, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2560, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2563, 1); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFORITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2578, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2569, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2576, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2566, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2572, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2574, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2581, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2583, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_FEMALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2586, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMYRITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1340, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1334, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1323, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1330, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1332, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1336, 4); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1342, 3); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ROBBED: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1345, 1); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMORITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1389, 1); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1381, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1379, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1368, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1375, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1371, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1377, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1384, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1386, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFYBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1415, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1417, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1420, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1404, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1411, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1407, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1413, 2); break;
	case SOUND_PED_CAR_JACKED:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1422, 1); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFOBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1436, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1434, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1426, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1431, 1); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1428, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1432, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1438, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1440, 3); break;
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1443, 1); break;
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMYBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1454, 1); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1444, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1449, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1447, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1452, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1455, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1458, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1460, 3); break;
	case SOUND_PED_INNOCENT:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1463, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFYBUTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1367, 1); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1349, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1357, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1346, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1353, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1355, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1359, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1362, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1364, 3); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFYMDTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3217, 1); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3213, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3207, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3203, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3199, 4); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3196, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3205, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3209, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3211, 2); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_SOLICIT: GetPhrase(sfx, ped->m_lastComment, 3193, 3); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFYCGTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3190, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3179, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3183, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3185, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3175, 4); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3172, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3181, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3188, 2); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_FLEE_RUN: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_SOLICIT: GetPhrase(sfx, ped->m_lastComment, 3193, 3); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFYPRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3237, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3235, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3226, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3230, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3220, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3223, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3228, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3232, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ROBBED:
	case SOUND_PED_PLAYER_BEFORESEX:
	case SOUND_PED_SOLICIT:
	case SOUND_PED_CHAT_SEXY_FEMALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFOTRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3257, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3259, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3251, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3247, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3240, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3243, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3249, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3253, 4); break;
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3262, 1); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ROBBED:
	case SOUND_PED_TAXI_WAIT: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMOTRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3281, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3279, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3274, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3270, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3263, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3266, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3272, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3276, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3284, 1); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_SOLICIT: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMOCATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 953, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 944, 3); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 957, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 965, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 955, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 951, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 947, 4); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 960, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 962, 3); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMYCRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1012, 1); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1007, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 994, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1002, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 991, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 998, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1000, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1004, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1009, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_MUGGING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_INNOCENT:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFYSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1026, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1034, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1024, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1013, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1020, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1016, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1022, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1029, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1031, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFOSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2317, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2315, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2304, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2311, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2307, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2313, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2320, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2322, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMYSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2341, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2346, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2336, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2325, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2332, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2328, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2334, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2338, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2343, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_MUGGING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMOSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2366, 1); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2364, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2357, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2347, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2353, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2350, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2355, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2359, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2362, 2); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFYRITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2380, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2370, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2378, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2367, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2374, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2376, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2383, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2385, 3); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_FEMALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2388, 1); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFORITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1048, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1038, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1046, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1035, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1042, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1044, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1051, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1053, 3); break;
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1056, 1); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetCAMPMANTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 624, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 639, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 642, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 636, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 631, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 627, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 634, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 644, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 647, 1); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetCAMPWOMTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 648, 3); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 662, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 665, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 660, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 656, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 651, 5); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 658, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 667, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 670, 1); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFYBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3778, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3791, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3794, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3789, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3785, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3781, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3787, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3796, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3799, 1); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMYBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3823, 1); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3821, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3816, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3803, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3812, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3808, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3814, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3818, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3806, 2); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_WAIT_DOUBLEBACK: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFOBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 5478, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 5476, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 5465, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 5472, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 5468, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 5474, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 5481, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 5483, 3); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 5486, 1); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMOBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 5501, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 5490, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 5497, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 5493, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 5499, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 5503, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 5506, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 5508, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 5511, 1); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMYBUTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 444, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 451, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 441, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 447, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 449, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 453, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 456, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 458, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_INNOCENT:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 461, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFYPRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 480, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 469, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 473, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 478, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 462, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 465, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 471, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 475, 3); break;
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 483, 1); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ROBBED:
	case SOUND_PED_PLAYER_BEFORESEX:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_SOLICIT: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFOTRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 504, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 492, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 496, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 484, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 487, 5); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 494, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 498, 4); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 502, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 507, 1); break;
	case SOUND_PED_MUGGING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_SOLICIT: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMOTRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 528, 1); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 525, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 523, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 520, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 514, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 518, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 508, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 511, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 516, 2); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_INNOCENT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_SOLICIT:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMYPITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 532, 4); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 546, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 551, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 541, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 529, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 536, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 538, 3); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 543, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 548, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMYBBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 567, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 562, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 552, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 558, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 560, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 555, 3); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 564, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 569, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 572, 1); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_MUGGING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_INNOCENT:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_JEER:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMYCRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2914, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2907, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2899, 4); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2912, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2917, 1); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2896, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2903, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2905, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2909, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_MUGGING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFYSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2934, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2939, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2929, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2918, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2925, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2921, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2927, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2931, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2936, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_MUGGING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_WAIT_DOUBLEBACK: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFOSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 4160, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 4158, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 4148, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 4154, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 4151, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 4156, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 4162, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 4164, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMYSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 4180, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 4188, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 4178, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 4167, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 4174, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 4170, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 4176, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 4183, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 4185, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_MUGGING:
	case SOUND_PED_INNOCENT:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMOSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1278, 1); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1273, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1268, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1258, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1265, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1261, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1267, 1); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1270, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1275, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ROBBED:
	case SOUND_PED_INNOCENT:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_JEER:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFYRITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1292, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1282, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1290, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1279, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1286, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1288, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1295, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1297, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_FEMALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1300, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFORITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1304, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1312, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1301, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1308, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1310, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1314, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1317, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1319, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1322, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMYRITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2070, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2061, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2068, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2058, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2064, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2066, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2073, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2075, 3); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_WAIT_DOUBLEBACK: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2078, 1); break;
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMORITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2091, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2082, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2089, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2079, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2085, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2087, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2094, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2096, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2099, 1); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFYBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 733, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 731, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 722, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 727, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 724, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 729, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 736, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 738, 3); break;
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 741, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMYBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 758, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 756, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 745, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 752, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 748, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 754, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 761, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 763, 2); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_JEER:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 765, 1); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFOBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 4037, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 4035, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 4024, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 4031, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 4027, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 4033, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 4040, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 4042, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 4045, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMOBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 4058, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 4056, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 4046, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 4052, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 4049, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 4054, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 4061, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 4063, 3); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_MUGGING:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_JEER:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 4066, 1); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMYCWTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 4087, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 4077, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 4067, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 4073, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 4070, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 4075, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 4079, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 4082, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 4084, 3); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_JEER:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMYGOTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 4113, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 4115, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 4109, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 4105, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 4111, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 4118, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 4120, 3); break;
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 4123, 1); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE:
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFOGOTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 4138, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 4127, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 4134, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 4130, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 4136, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 4140, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 4142, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 4144, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 4147, 1); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMOGOTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 682, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 671, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 678, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 674, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 680, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 684, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 687, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 689, 3); break;
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 692, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFYLGTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 711, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 700, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 704, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 709, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 714, 1); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 693, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 696, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 702, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 706, 3); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetJFOTOTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	default: sfx = NO_SAMPLE; break;
	}
	return sfx;
}

uint32
cAudioManager::GetJMOTOTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	default: sfx = NO_SAMPLE; break;
	}
	return sfx;
}

uint32
cAudioManager::GetGangLeoneATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1549, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1552, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1557, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1561, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1563, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1567, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1569, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1555, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1559, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1565, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangLeoneBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1574, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1577, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1581, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1585, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1587, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1591, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1593, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1579, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1583, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1589, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangTriadATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1598, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1601, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1608, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1612, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1615, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1619, 4); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1605, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1610, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1617, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangTriadBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1623, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1626, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1630, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1634, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1636, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1640, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1642, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1628, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1632, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1638, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangDiabloATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1647, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1650, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1655, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1659, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1661, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1665, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1667, 4); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1653, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1657, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1663, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangDiabloBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1671, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1674, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1679, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1683, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1685, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1689, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1691, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1677, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1681, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1687, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangYakuzaATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1696, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1699, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1703, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1707, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1709, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1713, 1); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1714, 4); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1701, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1705, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1711, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangYakuzaBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1718, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1721, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1725, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1729, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1731, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1735, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1737, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1723, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1727, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1733, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangYardieATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1742, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1745, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1750, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1754, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1756, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1760, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1762, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1748, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1752, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1758, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangYardieBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1767, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1770, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1775, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1779, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1781, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1785, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1787, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1773, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1777, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1783, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangColumbianATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1792, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1795, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1799, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1803, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1805, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1809, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1811, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1797, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1801, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1807, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangColumbianBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1816, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1819, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1824, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1828, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1830, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1834, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1836, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1822, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1826, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1832, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangHoodATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1841, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1844, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1848, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1852, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1854, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1858, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1860, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1846, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1850, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1856, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangHoodBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1865, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1868, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1873, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1877, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1879, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1883, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1885, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1871, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1875, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1881, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangForelliATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1890, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1893, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1898, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1902, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1904, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1906, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1910, 4); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1896, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1900, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1908, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangForelliBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1914, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1917, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1921, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1925, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1927, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1931, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1933, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1919, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1923, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1929, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangSindaccosATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1938, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1941, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1945, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1949, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1951, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1955, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1957, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1943, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1947, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1953, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangSindaccosBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1962, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1965, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1970, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1974, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1976, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1980, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1982, 4); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1968, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1972, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1978, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetViceWhiteTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_MIAMIVICE_EXITING_CAR: sfx = 4000; break;
	case SOUND_PED_ARREST_COP: GetPhrase(sfx, ped->m_lastComment, 3997, 3); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	sfx += (m_sQueueSample.m_nEntityIndex % 5) * 4;
	return sfx;
}

uint32
cAudioManager::GetViceBlackTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_MIAMIVICE_EXITING_CAR: sfx = 4020; break;
	case SOUND_PED_ARREST_COP: GetPhrase(sfx, ped->m_lastComment, 4017, 3); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMODKTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 990, 1); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 982, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 972, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 980, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 969, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 976, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 978, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 985, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 987, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_INNOCENT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_147: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMYAPTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3305, 1); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3301, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3298, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3296, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3285, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3292, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3288, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3294, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3303, 2); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetSpecialCharacterTalkSfx(CPed *ped, int32 model, uint16 sound)
{
	uint32 key = CModelInfo::GetModelInfo(model)->m_nameKey;
	if (CKeyGen::GetUppercaseKey("mar_01") == key)
		return GetMariaTalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("HOBO_01") == key || CKeyGen::GetUppercaseKey("LOVE_01") == key)
		return GetDonaldLoveTalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("JDMADE") == key || CKeyGen::GetUppercaseKey("TOOL_01") == key)
		return GetJdOtooleTalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("MCAFFRY") == key)
		return GetleonMcaffreyTalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("SAL_CON") == key || CKeyGen::GetUppercaseKey("SAL_01") == key)
		return GetSalvatoreTalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("WKAS_01") == key || CKeyGen::GetUppercaseKey("KAS_01") == key)
		return GetToshikoTalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("MICKEYH") == key)
		return GetMickeyHamfistsTalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("BIKER1") == key)
		return GetBiker1TalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("BIKER2") == key)
		return GetBiker2TalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("GRDANG1") == key)
		return GetGrdAng1TalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("GRDANG2") == key)
		return GetGrdAng2TalkSfx(ped, sound);
	return NO_SAMPLE;
}

void
cPedComments::Add(tPedComment *com)
{
	uint8 index;
	if (m_nPedCommentCount[m_nActiveQueue] < NUM_PED_COMMENTS_SLOTS)
		index = m_nPedCommentCount[m_nActiveQueue]++;
	else {
		index = m_aPedCommentOrderList[m_nActiveQueue][NUM_PED_COMMENTS_SLOTS - 1];
		if (m_aPedCommentQueue[m_nActiveQueue][index].m_nVolume > com->m_nVolume)
			return;
	}
	*(tPedCommentQuads *)&m_aPedCommentQueue[m_nActiveQueue][index] = *(tPedCommentQuads *)com;
	uint8 i;
	{
		for (i = 0; i < index; i++) {
			if (m_aPedCommentQueue[m_nActiveQueue][m_aPedCommentOrderList[m_nActiveQueue][i]].m_nVolume <
				m_aPedCommentQueue[m_nActiveQueue][index].m_nVolume) {
				memmove(&m_aPedCommentOrderList[m_nActiveQueue][i + 1], &m_aPedCommentOrderList[m_nActiveQueue][i],
					NUM_PED_COMMENTS_SLOTS - 1 - i);
				break;
			}
		}
	}
	m_aPedCommentOrderList[m_nActiveQueue][i] = index;
}

void
cPedComments::Process()
{
	static uint8 counter = 0;
	static uint32 prevSamples[10] = { NO_SAMPLE, NO_SAMPLE, NO_SAMPLE, NO_SAMPLE, NO_SAMPLE, NO_SAMPLE, NO_SAMPLE,
		NO_SAMPLE, NO_SAMPLE, NO_SAMPLE };
	uint32 sampleIndex;
	uint8 queue, loaded, i;
	bool isPlayerComment;
	if (AudioManager.m_bIsPaused)
		return;
	if (m_nPedCommentCount[m_nActiveQueue]) {
		sampleIndex = FIRST_COMMENT.m_nSampleIndex;
		if (!FIRST_COMMENT.unk_26) {
			for (i = 0; i < 10; i++) {
				if (prevSamples[(counter + 1 + i) % 10] == sampleIndex) {
					FIRST_COMMENT.m_nLoadingTimeout = -1;
					goto PedCommentAlreadyAdded;
				}
			}
		}
		if (sampleIndex >= PLAYER_COMMENTS_START && sampleIndex <= PLAYER_COMMENTS_END) {
			loaded = SampleManager.IsMissionAudioLoaded(MISSION_AUDIO_PLAYER_COMMENT, sampleIndex);
			isPlayerComment = true;
		} else {
			loaded = SampleManager.IsPedCommentLoaded(sampleIndex);
			isPlayerComment = false;
		}
		switch (loaded) {
		case LOADING_STATUS_NOT_LOADED:
			if (isPlayerComment)
				SampleManager.LoadMissionAudio(MISSION_AUDIO_PLAYER_COMMENT, sampleIndex);
			else
				SampleManager.LoadPedComment(sampleIndex);
			break;
		case LOADING_STATUS_LOADED:
			AudioManager.m_sQueueSample.m_nEntityIndex = FIRST_COMMENT.m_nEntityIndex;
			AudioManager.m_sQueueSample.m_nCounter = 0;
			AudioManager.m_sQueueSample.m_nSampleIndex = sampleIndex;
			AudioManager.m_sQueueSample.m_nBankIndex = SFX_BANK_PED_COMMENTS;
			AudioManager.m_sQueueSample.m_nPriority = 3;
			AudioManager.m_sQueueSample.m_nVolume = FIRST_COMMENT.m_nVolume;
			AudioManager.m_sQueueSample.m_fDistance = FIRST_COMMENT.m_fDistance;
			AudioManager.m_sQueueSample.m_nLoopCount = 1;
			AudioManager.m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			AudioManager.m_sQueueSample.m_MaxDistance = 40.0f;
			AudioManager.m_sQueueSample.m_bStatic = TRUE;
			AudioManager.m_sQueueSample.m_vecPos = FIRST_COMMENT.m_vecPos;
			AudioManager.m_sQueueSample.m_bReflections = TRUE;
			AudioManager.m_sQueueSample.m_bIs2D = FALSE;
			AudioManager.m_sQueueSample.m_nFrequency =
				SampleManager.GetSampleBaseFrequency(AudioManager.m_sQueueSample.m_nSampleIndex) +
				AudioManager.RandomDisplacement(750);
			FIRST_COMMENT.m_nLoadingTimeout = -1;
			if (!FIRST_COMMENT.unk_26) {
				prevSamples[counter] = sampleIndex;
				if (++counter == 10)
					counter = 0;
			}
			AudioManager.AddSampleToRequestedQueue();
			break;
		case LOADING_STATUS_LOADING: break;
		default: break;
		}
	}
PedCommentAlreadyAdded:
	if (m_nActiveQueue == 0) {
		m_nActiveQueue = 1;
		queue = 0;
	} else {
		m_nActiveQueue = 0;
		queue = 1;
	}
	for (i = 0; i < m_nPedCommentCount[queue]; i++) {
		if (m_aPedCommentQueue[queue][m_aPedCommentOrderList[queue][i]].m_nLoadingTimeout > 0) {
			m_aPedCommentQueue[queue][m_aPedCommentOrderList[queue][i]].m_nLoadingTimeout--;
			Add(&m_aPedCommentQueue[queue][m_aPedCommentOrderList[queue][i]]);
		}
	}
	for (i = 0; i < NUM_PED_COMMENTS_SLOTS; i++)
		m_aPedCommentOrderList[queue][i] = NUM_PED_COMMENTS_SLOTS;
	m_nPedCommentCount[queue] = 0;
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
			case EXPLOSION_BARREL:
			case EXPLOSION_TANK_GRENADE:
				m_sQueueSample.m_MaxDistance = 200.0f;
				maxDistSquared = 200.0f * 200.0f;
				m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_2;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 19000;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bReflections = TRUE;
				break;
			case EXPLOSION_MINE:
			case EXPLOSION_HELI_BOMB:
				m_sQueueSample.m_MaxDistance = 200.0f;
				maxDistSquared = 200.0f * 200.0f;
				m_sQueueSample.m_nSampleIndex = SFX_ROCKET_LEFT;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 12347;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bReflections = TRUE;
				break;
			case EXPLOSION_MOLOTOV:
				m_sQueueSample.m_MaxDistance = 150.0f;
				maxDistSquared = 150.0f * 150.0f;
				m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_3;
				m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 19000;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bReflections = FALSE;
				break;
			default:
				m_sQueueSample.m_MaxDistance = 200.0f;
				maxDistSquared = 200.0f * 200.0f;
				m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_1;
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
				m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
				m_sQueueSample.m_nFrequency += i * (m_sQueueSample.m_nFrequency >> 8);
				m_sQueueSample.m_nPriority = 8;
			} else {
				switch (entity->GetType()) {
				case ENTITY_TYPE_BUILDING:
					m_sQueueSample.m_MaxDistance = 80.0f;
					m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
					m_sQueueSample.m_nFrequency = 8 * SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE) / 10;
					maxDistSquared = 80.0f * 80.0f;
					vol = 100;
					m_sQueueSample.m_nFrequency += i * (m_sQueueSample.m_nFrequency >> 8);
					m_sQueueSample.m_nPriority = 6;
					break;
				case ENTITY_TYPE_PED:
					m_sQueueSample.m_MaxDistance = 25.0f;
					m_sQueueSample.m_nSampleIndex = SFX_PED_ON_FIRE;
					maxDistSquared = 25.0f * 25.0f;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PED_ON_FIRE);
					m_sQueueSample.m_nPriority = 10;
					vol = 60;
					m_sQueueSample.m_nFrequency += i * (m_sQueueSample.m_nFrequency >> 8);
					break;
				default:
					m_sQueueSample.m_MaxDistance = 80.0f;
					m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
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
					m_sQueueSample.m_nSampleIndex = SFX_JUMBO_TAXI;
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
					m_sQueueSample.m_nSampleIndex = SFX_HOSE;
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
	case SCRIPT_SOUND_SEAPLANE_LOW_FUEL:
		if (SampleManager.IsSampleBankLoaded(SFX_BANK_PLANE_SEAPLANE) != LOADING_STATUS_LOADED)
			return;
		m_sQueueSample.m_MaxDistance = 1000.0f;
		m_sQueueSample.m_nSampleIndex = SFX_SEAPLANE_LOW;
		m_sQueueSample.m_nBankIndex = SFX_BANK_PLANE_SEAPLANE;
		//! @bug the bank instead of the sample SFX_SEAPLANE_LOW
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BANK_PLANE_SEAPLANE);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = TRUE;
		m_sQueueSample.m_bReflections = FALSE;
		vol = 100;
		maxDistSquared = 1000.0f * 1000.0f;
		break;
	case SCRIPT_SOUND_WILLIE_CARD_SWIPE:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_BOMB_BEEP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_AMMU_AA:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_AMMU_AA;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_AMMU_AB:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_AMMU_AB;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_AMMU_AC:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_AMMU_AC;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_DOCK_AA:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_DOCK_AA;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_DOCK_AB:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_DOCK_AB;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_DOCK_AC:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_DOCK_AC;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_DOCK_AD:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_DOCK_AD;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_DOCK_AE:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_DOCK_AE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_DOCK_AC_2:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_DOCK_AC;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_DOCK_AF:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_DOCK_AF;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_DOCK_BA:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_DOCK_BA;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_DOCK_BB:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_DOCK_BB;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 12000;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 127;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_COLT45_1:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_COLT45_LEFT;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_BANK_ALARM_LOOP:
		m_sQueueSample.m_MaxDistance = 80.0f;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_nSampleIndex = SFX_ALARM;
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
	case SCRIPT_SOUND_COLT45_2:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_COLT45_LEFT;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_THROW_PIZZA:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_THROW_PIZZA;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_67:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_SCRIPT_SOUND_67;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 70;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_GATE_START_CLUNK:
		m_sQueueSample.m_MaxDistance = 70.0f;
		m_sQueueSample.m_nSampleIndex = SFX_GATE_START_CLUNK;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 100;
		maxDistSquared = 70.0f * 70.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_GATE_STOP_CLUNK:
		m_sQueueSample.m_MaxDistance = 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_GATE_STOP_CLUNK;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = 20159;
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 1.0f;
		vol = 50;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_BOX_DESTROYED_1:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = SFX_WOODEN_BOX_SMASH;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = RandomDisplacement(1500) + 18600;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 20 + 80;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_BOX_DESTROYED_2:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = SFX_CARDBOARD_BOX_SMASH;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = RandomDisplacement(1500) + 18600;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 20 + 80;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_METAL_COLLISION:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = m_anRandomTable[3] % 5 + SFX_COL_CAR_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 30 + 70;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_TIRE_COLLISION:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = SFX_TYRE_BUMP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TYRE_BUMP);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 30 + 60;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_HIT_BALL:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = SFX_HIT_BALL;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_HIT_BALL);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
		m_sQueueSample.m_nPriority = 5;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 30 + 60;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_GUNSHELL_DROP:
		playerPed = FindPlayerPed();
		if (playerPed) {
			switch (playerPed->m_nSurfaceTouched) {
			case SURFACE_WATER: return;
			case SCRIPT_SOUND_POLICE_CELL_DOOR_SLIDING_LOOP:
			case SCRIPT_SOUND_POLICE_CELL_DOOR_CLUNK:
			case SCRIPT_SOUND_GARAGE_DOOR_SLIDING_LOOP:
			case SCRIPT_SOUND_RACE_START_2:
			case SCRIPT_SOUND_ANDY_SNIPER_SHOT:
			case SCRIPT_SOUND_WILLIE_CARD_SWIPE:
			case SCRIPT_SOUND_BUILDING_BAR_3:
			case SCRIPT_SOUND_BUILDING_BIKER_BAR:
			case SCRIPT_SOUND_BUILDING_STRIPCLUB_2: goto softGround;
			default: break;
			}
		}
		m_sQueueSample.m_nSampleIndex = SFX_BULLET_SHELL_HIT_GROUND_1;
		m_sQueueSample.m_nFrequency = RandomDisplacement(1500) + 30000;
		m_sQueueSample.m_nPriority = 15;
		goto footstep;
	case SCRIPT_SOUND_GUNSHELL_DROP_SOFT:
	softGround:
		m_sQueueSample.m_nSampleIndex = SFX_BULLET_SHELL_HIT_GROUND_2;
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
	case SCRIPT_SOUND_SHOOTING_RANGE_TARGET_HIT:
	case SCRIPT_SOUND_BULLET_HIT_GROUND_1:
	case SCRIPT_SOUND_BULLET_HIT_GROUND_2:
	case SCRIPT_SOUND_BULLET_HIT_GROUND_3:
		m_sQueueSample.m_MaxDistance = 35.0f;
		maxDistSquared = 35.0f * 35.0f;
		m_sQueueSample.m_nSampleIndex = m_anRandomTable[iSound % 5] % 3 + SFX_BULLET_WALL_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
		m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
		m_sQueueSample.m_nPriority = 9;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		vol = m_anRandomTable[2] % 20 + 90;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_PAYPHONE_RINGING:
		m_sQueueSample.m_MaxDistance = 80.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nSampleIndex = SFX_PAY_PHONE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PAY_PHONE);
		m_sQueueSample.m_nPriority = 1;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		vol = 80;
		m_sQueueSample.m_bIs2D = FALSE;
		m_sQueueSample.m_bReflections = FALSE;
		break;
	case SCRIPT_SOUND_GLASS_BREAK_L:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = SFX_GLASS_SMASH;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_SMASH);
		m_sQueueSample.m_nPriority = 3;
		vol = 70;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_GLASS_BREAK_S:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = SFX_GLASS_SMASH;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_SMASH);
		m_sQueueSample.m_nPriority = 3;
		vol = 60;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_GLASS_CRACK:
		m_sQueueSample.m_MaxDistance = 60.0f;
		maxDistSquared = 60.0f * 60.0f;
		m_sQueueSample.m_nSampleIndex = SFX_GLASS_CRACK;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_CRACK);
		m_sQueueSample.m_nPriority = 3;
		vol = 70;
		m_sQueueSample.m_bReflections = TRUE;
		m_sQueueSample.m_fSpeedMultiplier = 0.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_GLASS_LIGHT_BREAK:
		m_sQueueSample.m_MaxDistance = 55.0f;
		maxDistSquared = 55.0f * 55.0f;
		m_sQueueSample.m_nSampleIndex = m_anRandomTable[4] % 4 + SFX_GLASS_SHARD_1;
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
		m_sQueueSample.m_nSampleIndex = SFX_COL_GATE;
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
		m_sQueueSample.m_nSampleIndex = SFX_COL_CAR_PANEL_2;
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
	case SCRIPT_SOUND_NEW_BUILDING_BAR_1:
		m_sQueueSample.m_nSampleIndex = SFX_BUILDING_BAR_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_BAR_1;
		goto building;
	case SCRIPT_SOUND_NEW_BUILDING_BAR_2:
		m_sQueueSample.m_nSampleIndex = SFX_BUILDING_BAR_2;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_BAR_2;
		goto building;
	case SCRIPT_SOUND_NEW_BUILDING_BAR_3:
		m_sQueueSample.m_nSampleIndex = SFX_BUILDING_BAR_3;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_BAR_3;
		goto building;
	case SCRIPT_SOUND_NEW_BUILDING_BAR_4:
		m_sQueueSample.m_nSampleIndex = SFX_BUILDING_BAR_4;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_BAR_4;
		goto building;
	case SCRIPT_SOUND_NEW_BUILDING_MALIBU_1:
		if (MusicManager.m_nPlayingTrack == 18)
			return;
		m_sQueueSample.m_nSampleIndex = SFX_BUILDING_MALIBU_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_MALIBU_1;
		MusicManager.SetMalibuClubTrackPos(40);
		goto building;
	case SCRIPT_SOUND_NEW_BUILDING_MALIBU_2:
		if (MusicManager.m_nPlayingTrack == 18)
			return;
		m_sQueueSample.m_nSampleIndex = SFX_BUILDING_MALIBU_2;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_MALIBU_2;
		MusicManager.SetMalibuClubTrackPos(41);
		goto building;
	case SCRIPT_SOUND_NEW_BUILDING_MALIBU_3:
		if (MusicManager.m_nPlayingTrack == 18)
			return;
		m_sQueueSample.m_nSampleIndex = SFX_BUILDING_MALIBU_3;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_MALIBU_3;
		MusicManager.SetMalibuClubTrackPos(42);
		goto building;
	case SCRIPT_SOUND_NEW_BUILDING_STRIP_1:
		if (MusicManager.m_nPlayingTrack == 17)
			return;
		m_sQueueSample.m_nSampleIndex = SFX_BUILDING_STRIP_1;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_STRIP_1;
		MusicManager.SetStripClubTrackPos(43);
		goto building;
	case SCRIPT_SOUND_NEW_BUILDING_STRIP_2:
		if (MusicManager.m_nPlayingTrack == 17)
			return;
		m_sQueueSample.m_nSampleIndex = SFX_BUILDING_STRIP_2;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_STRIP_2;
		MusicManager.SetStripClubTrackPos(44);
		goto building;
	case SCRIPT_SOUND_NEW_BUILDING_STRIP_3:
		if (MusicManager.m_nPlayingTrack == 17)
			return;
		m_sQueueSample.m_nSampleIndex = SFX_BUILDING_STRIP_3;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_STRIP_3;
		MusicManager.SetStripClubTrackPos(45);
		goto building;
	case SCRIPT_SOUND_NEW_BUILDING_CHURCH:
		m_sQueueSample.m_nSampleIndex = SFX_BUILDING_CHURCH;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_CHURCH;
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
		m_sQueueSample.m_nSampleIndex = SFX_BUILDING_SNORE;
		m_sQueueSample.m_nBankIndex = SFX_BANK_BUILDING_SNORING;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BUILDING_SNORE);
		m_sQueueSample.m_nPriority = 6;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 3.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		return;
	case SCRIPT_SOUND_BANK_ALARM_LOOP:
		m_sQueueSample.m_MaxDistance = 80.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nSampleIndex = SFX_ALARM;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BUILDINGS_BANK_ALARM);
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
		m_sQueueSample.m_nSampleIndex = SFX_GARAGE_DOOR_LOOP;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GARAGE_DOOR_LOOP);
		vol = 127;
		m_sQueueSample.m_nPriority = 3;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_SHOOTING_RANGE_TARGET_MOVING_LOOP:
		m_sQueueSample.m_MaxDistance = 40.0f;
		maxDistSquared = 40.0f * 40.0f;
		m_sQueueSample.m_nSampleIndex = SFX_TANK_TURRET;
		m_sQueueSample.m_nBankIndex = SFX_BANK_0;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TANK_TURRET);
		vol = 60;
		m_sQueueSample.m_nPriority = 4;
		m_sQueueSample.m_nFramesToPlay = 3;
		m_sQueueSample.m_fSpeedMultiplier = 2.0f;
		m_sQueueSample.m_bIs2D = FALSE;
		break;
	case SCRIPT_SOUND_NEW_WATERFALL:
		m_sQueueSample.m_MaxDistance = 80.0f;
		maxDistSquared = 80.0f * 80.0f;
		m_sQueueSample.m_nSampleIndex = SFX_BOAT_WATER_LOOP;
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
			m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_2;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = RandomDisplacement(700) + 3500;
			m_sQueueSample.m_nVolume = (int32)(m_asAudioEntities[id].m_afVolume[0] * 2.0f) + 65;
		} else {
			m_sQueueSample.m_nSampleIndex = SFX_EXPLOSION_1;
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
		m_sQueueSample.m_nSampleIndex = SFX_RAIN;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_RAIN);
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
		m_sQueueSample.m_nSampleIndex = SFX_PALM_TREE_LO;
		m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_PALM_TREE_LO);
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
		case SOUND_FRONTEND_HURRICANE: m_sQueueSample.m_nSampleIndex = SFX_HURRICANE; break;
		case SOUND_RADIO_CHANGE:
			if (m_anRandomTable[1] & 1)
				m_sQueueSample.m_nSampleIndex = radioDial + SFX_AK47_LEFT;
			else
				m_sQueueSample.m_nSampleIndex = radioDial + SFX_AK47_RELOAD;
			if (m_sQueueSample.m_nSampleIndex > SFX_RADIO_DIAL_3)
				m_sQueueSample.m_nSampleIndex -= 3;
			radioDial = m_sQueueSample.m_nSampleIndex;
			break;
		case SOUND_BULLETTRACE_1:
		case SOUND_BULLETTRACE_2: m_sQueueSample.m_nSampleIndex = (m_anRandomTable[0] & 1) + SFX_BULLET_PASS_1; break;
		case SOUND_FRONTEND_RADIO_TURN_OFF:
		case SOUND_FRONTEND_RADIO_TURN_ON: m_sQueueSample.m_nSampleIndex = SFX_RADIO_CLICK; break;
		case SOUND_PICKUP_BONUS:
		case SOUND_FRONTEND_MENU_STARTING:
		case SOUND_HUD:
			m_sQueueSample.m_nSampleIndex = SFX_INFO_LEFT;
			stereo = true;
			center = false;
			break;
		case SOUND_RACE_START_GO:
			m_sQueueSample.m_nSampleIndex = SFX_GO_LEFT;
			stereo = true;
			center = true;
			break;
		case SOUND_RACE_START_3:
		case SOUND_RACE_START_2:
		case SOUND_RACE_START_1:
		case SOUND_PART_MISSION_COMPLETE:
			m_sQueueSample.m_nSampleIndex = SFX_PART_MISSION_COMPLETE_LEFT;
			stereo = true;
			center = true;
			processedMission = true;
			break;
		case SOUND_CLOCK_TICK:
			m_sQueueSample.m_nSampleIndex = SFX_TIMER;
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
			m_sQueueSample.m_nSampleIndex = SFX_WEAPON_LEFT;
			break;
		case SOUND_PICKUP_HIDDEN_PACKAGE:
		case SOUND_PICKUP_PACMAN_PILL:
		case SOUND_PICKUP_PACMAN_PACKAGE:
		case SOUND_PICKUP_FLOAT_PACKAGE:
			m_sQueueSample.m_nSampleIndex = SFX_PART_MISSION_COMPLETE_LEFT;
			processedPickup = true;
			stereo = true;
			center = true;
			break;
		case SOUND_80:
			processedPickup = true;
			stereo = true;
			center = true;
			m_sQueueSample.m_nSampleIndex = SFX_WEAPON_LEFT;
			staticFreq = true;
			break;
		case SOUND_GARAGE_NO_MONEY:
		case SOUND_GARAGE_BAD_VEHICLE:
		case SOUND_GARAGE_BOMB_ALREADY_SET:
			stereo = true;
			center = true;
			staticFreq = true;
			m_sQueueSample.m_nSampleIndex = SFX_WEAPON_LEFT;
			break;
		case SOUND_GARAGE_OPENING:
		case SOUND_71:
		case SOUND_GARAGE_VEHICLE_DECLINED:
		case SOUND_GARAGE_VEHICLE_ACCEPTED:
			m_sQueueSample.m_nSampleIndex = SFX_MONEY_LEFT;
			processedPickup = true;
			stereo = true;
			break;
		case SOUND_PICKUP_HEALTH:
		case SOUND_81:
		case SOUND_PICKUP_ADRENALINE:
		case SOUND_PICKUP_ARMOUR:
		case SOUND_PICKUP_MONEY:
			m_sQueueSample.m_nSampleIndex = SFX_MONEY_LEFT;
			processedPickup = true;
			stereo = true;
			break;
		case SOUND_EVIDENCE_PICKUP:
		case SOUND_UNLOAD_GOLD:
			m_sQueueSample.m_nSampleIndex = SFX_MONEY_LEFT;
			processedPickup = true;
			stereo = true;
			break;
		case SOUND_BEEP:
			m_sQueueSample.m_nSampleIndex = SFX_BEEP;
			stereo = false;
			center = false;
			staticFreq = false;
			break;
		case SOUND_FRONTEND_HIGHLIGHT_OPTION:
			m_sQueueSample.m_nSampleIndex = SFX_FE_SELECT;
			stereo = false;
			menu = true;
			break;
		case SOUND_FRONTEND_ENTER_OR_ADJUST:
			m_sQueueSample.m_nSampleIndex = SFX_FE_HIGHLIGHT;
			stereo = false;
			menu = true;
			break;
		case SOUND_FRONTEND_BACK:
			stereo = false;
			menu = true;
			m_sQueueSample.m_nSampleIndex = SFX_FE_BACK;
			break;
		case SOUND_FRONTEND_FAIL:
			stereo = true;
			menu = true;
			m_sQueueSample.m_nSampleIndex = SFX_FE_ERROR_LEFT;
			break;
		case SOUND_FRONTEND_AUDIO_TEST:
			m_sQueueSample.m_nSampleIndex = m_anRandomTable[0] % 3 + SFX_FE_NOISE_BURST_1;
			menu = true;
			break;
		case SOUND_WEAPON_SNIPER_SHOT_NO_ZOOM: m_sQueueSample.m_nSampleIndex = SFX_ERROR_FIRE_ROCKET_LAUNCHER; break;
		case SOUND_WEAPON_ROCKET_SHOT_NO_ZOOM: m_sQueueSample.m_nSampleIndex = SFX_ERROR_FIRE_RIFLE; break;
		case SOUND_AMMUNATION_IMRAN_ARM_BOMB: m_sQueueSample.m_nSampleIndex = SFX_ARM_BOMB; break;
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
			if (m_sQueueSample.m_nSampleIndex >= SFX_RADIO_DIAL_1 && m_sQueueSample.m_nSampleIndex <= SFX_RADIO_DIAL_3)
				m_sQueueSample.m_nFrequency += RandomDisplacement(1500);
		}
		m_sQueueSample.m_nVolume = MAX_VOLUME;
		if (m_sQueueSample.m_nSampleIndex == SFX_HURRICANE && CWeather::Wind > 1.0f)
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
			m_sQueueSample.m_nSampleIndex = sample + SFX_AK47_LEFT;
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
			case WEAPONTYPE_ROCKET:
				m_sQueueSample.m_MaxDistance = 90.0f;
				maxDistSquared = 90.0f * 90.0f;
				m_sQueueSample.m_nSampleIndex = SFX_ROCKET_FLY;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_ROCKET_FLY);
				vol = 127;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_nFramesToPlay = 3;
				break;
			case WEAPONTYPE_MOLOTOV:
				m_sQueueSample.m_MaxDistance = 30.0f;
				maxDistSquared = 30.0f * 30.0f;
				m_sQueueSample.m_nSampleIndex = SFX_PED_ON_FIRE;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nFrequency = 32 * SampleManager.GetSampleBaseFrequency(SFX_PED_ON_FIRE) / 25;
				vol = 50;
				m_sQueueSample.m_nPriority = 7;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_nFramesToPlay = 3;
				break;
			case WEAPONTYPE_TEARGAS:
				m_sQueueSample.m_MaxDistance = 40.0f;
				maxDistSquared = 40.0f * 40.0f;
				m_sQueueSample.m_nSampleIndex = SFX_PALM_TREE_LO;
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
			m_sQueueSample.m_nSampleIndex = SFX_BRIDGE_LOOP;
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
			m_sQueueSample.m_nSampleIndex = SFX_BRIDGE_LOOP;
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
									m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 5 + SFX_COL_CAR_1;
								else
									m_sQueueSample.m_nSampleIndex = m_anRandomTable[2] % 6 + SFX_COL_CAR_PANEL_1;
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
							m_sQueueSample.m_nSampleIndex = SFX_FISHING_BOAT_IDLE;
							m_sQueueSample.m_nFrequency = 6543;
							m_sQueueSample.m_bStatic = FALSE;
						}
					} else {
						m_sQueueSample.m_nCounter = i;
						m_sQueueSample.m_nSampleIndex = SFX_GARAGE_DOOR_LOOP;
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
						m_sQueueSample.m_nSampleIndex = SFX_COL_CAR_PANEL_2;
						m_sQueueSample.m_nFrequency = 6735;
					} else if (m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[j] ==
						SOUND_GARAGE_DOOR_OPENED) {
						m_sQueueSample.m_nFrequency = 22000;
						m_sQueueSample.m_nSampleIndex = SFX_COL_CAR_PANEL_2;
					} else {
						m_sQueueSample.m_nSampleIndex = SFX_COL_GARAGE_DOOR_1;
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
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_TAXI;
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
extern tMissionAudioName MissionAudioNameSfxAssoc[1867]; // 38E418, AudioMissionNames.cpp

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
				if (m_nMissionAudioSampleIndex[slot] == SFX_CAMERA_LEFT ||
					m_nMissionAudioSampleIndex[slot] == SFX_AIRHORN_LEFT)
					SampleManager.SetChannelPan(channel + slot, 0);
				else if (m_nMissionAudioSampleIndex[slot] == SFX_CAMERA_RIGHT ||
					m_nMissionAudioSampleIndex[slot] == SFX_AIRHORN_RIGHT)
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

void
cAudioManager::GetPhrase(uint32 &phrase, uint32 &prevPhrase, uint32 sample, uint32 maxOffset)
{
	if (maxOffset == 0)
		phrase = NO_SAMPLE;
	else {
		phrase = sample + m_anRandomTable[m_sQueueSample.m_nEntityIndex & 3] % maxOffset;
		if (phrase == prevPhrase && ++phrase >= sample + maxOffset)
			phrase = sample;
	}
	prevPhrase = phrase;
}

extern const tVehicleSampleData aVehicleSettings[87] = {
	// 0x3B2BE0, index is the model - 130
	{ 86, 5, 49, 11025, 47, 9890, 1 },
	{ 83, 13, 47, 26513, 47, 9935, 0 },
	{ 82, 14, 43, 11487, 47, 9900, 0 },
	{ 86, 5, 49, 11025, 47, 9890, 1 },
	{ 89, 8, 50, 29711, 47, 9960, 2 },
	{ 82, 14, 43, 12893, 47, 9500, 0 },
	{ 81, 7, 44, 10706, 47, 9600, 1 },
	{ 83, 13, 47, 26513, 47, 9800, 2 },
	{ 89, 8, 50, 29711, 251, 10588, 2 },
	{ 89, 8, 50, 31478, 47, 9800, 2 },
	{ 82, 14, 44, 9538, 47, 9900, 1 },
	{ 82, 14, 43, 10842, 47, 10000, 0 },
	{ 86, 5, 49, 11025, 47, 9800, 1 },
	{ 82, 14, 43, 11487, 47, 9800, 0 },
	{ 87, 6, 46, 18000, 47, 9700, 0 },
	{ 87, 6, 45, 18286, 47, 9600, 0 },
	{ 86, 5, 49, 11025, 47, 9500, 1 },
	{ 87, 6, 47, 22295, 5, 12688, 0 },
	{ 81, 7, 49, 9271, 251, 11471, 1 },
	{ 82, 14, 43, 12170, 47, 9400, 0 },
	{ 82, 14, 44, 11000, 47, 9300, 0 },
	{ 83, 13, 44, 10796, 47, 9200, 1 },
	{ 82, 14, 43, 11487, 47, 9800, 0 },
	{ 83, 13, 48, 10924, 47, 9000, 0 },
	{ 87, 6, 48, 11025, 203, 11025, 0 },
	{ 80, 9, 47, 26513, 47, 9100, 0 },
	{ 82, 14, 43, 11487, 47, 9800, 0 },
	{ 81, 7, 44, 10706, 251, 10511, 1 },
	{ 87, 6, 45, 17260, 251, 11029, 0 },
	{ 87, 6, 48, 8670, 47, 9300, 0 },
	{ 77, 10, 49, 10400, 47, 9400, 1 },
	{ 89, 8, 46, 11652, 47, 9500, 3 },
	{ 89, 8, 50, 29711, 47, 9600, 2 },
	{ 89, 8, 50, 28043, 47, 9700, 2 },
	{ 84, 0, 47, 21043, 47, 9400, 1 },
	{ 89, 8, 45, 16291, 47, 10100, 3 },
	{ 82, 14, 43, 10842, 47, 9900, 0 },
	{ 82, 14, 43, 10233, 47, 9800, 1 },
	{ 87, 6, 48, 8670, 47, 9700, 0 },
	{ 5563, 17, 48, 20000, 47, 9600, 1 },
	{ 89, 8, 50, 31478, 47, 9800, 2 },
	{ 89, 8, 50, 31478, 47, 9800, 2 },
	{ 84, 4, 44, 9003, 47, 9300, 1 },
	{ 77, 10, 47, 26513, 47, 9800, 0 },
	{ 86, 5, 49, 11025, 47, 9800, 0 },
	{ 80, 9, 43, 11487, 47, 9800, 0 },
	{ 83, 13, 48, 10924, 47, 9800, 0 },
	{ 87, 6, 48, 8670, 47, 9800, 0 },
	{ 87, 6, 48, 8670, 47, 9800, 0 },
	{ 89, 8, 50, 28043, 47, 9800, 0 },
	{ 87, 6, 45, 18286, 47, 9900, 0 },
	{ 84, 4, 43, 10842, 47, 9700, 0 },
	{ 87, 6, 45, 18286, 47, 9700, 0 },
	{ 87, 6, 48, 8670, 47, 9700, 0 },
	{ 87, 6, 46, 18000, 47, 9700, 0 },
	{ 77, 10, 49, 10400, 47, 9800, 0 },
	{ 77, 10, 49, 10400, 47, 9700, 1 },
	{ 86, 5, 49, 11025, 47, 9800, 1 },
	{ 89, 8, 50, 31478, 47, 9800, 2 },
	{ 80, 9, 47, 25400, 47, 9800, 0 },
	{ 77, 10, 49, 10400, 47, 9800, 0 },
	{ 77, 10, 49, 10400, 47, 9800, 0 },
	{ 84, 0, 47, 26513, 251, 11912, 1 },
	{ 84, 0, 47, 26513, 251, 11912, 1 },
	{ 84, 0, 47, 21043, 47, 9500, 1 },
	{ 84, 0, 47, 21043, 47, 9600, 1 },
	{ 84, 0, 47, 26513, 251, 11912, 1 },
	{ 84, 0, 47, 21043, 47, 9300, 1 },
	{ 84, 0, 47, 26513, 47, 9900, 1 },
	{ 84, 0, 47, 26513, 47, 9900, 1 },
	{ 84, 0, 47, 21043, 47, 9300, 1 },
	{ 84, 0, 47, 21043, 47, 9400, 1 },
	{ 94, 20, 47, 26313, 47, 10000, 1 },
	{ 224, 21, 47, 30000, 47, 9100, 1 },
	{ 224, 21, 47, 30000, 47, 9100, 1 },
	{ 88, 23, 47, 27000, 47, 9600, 1 },
	{ 224, 21, 47, 31000, 47, 9500, 1 },
	{ 94, 20, 48, 11000, 47, 9400, 1 },
	{ 94, 20, 47, 26313, 47, 10000, 1 },
	{ 79, 22, 47, 30000, 47, 9000, 1 },
	{ 79, 22, 47, 30000, 47, 9000, 1 },
	{ 5565, 18, 47, 26513, 47, 9600, 1 },
	{ 5565, 18, 47, 30000, 47, 15000, 1 },
	{ 5590, 30, 47, 26513, 47, 9200, 1 },
	{ 84, 0, 47, 26513, 47, 9100, 2 },
	{ 84, 0, 47, 26513, 47, 9800, 1 },
	{ 84, 0, 47, 26513, 47, 9000, 2 },
};

extern const tEngineSamples aEngineSamples[] = {
	// 0x3B3568, index is the sample bank - CAR_SFX_BANKS_OFFSET
	{ SFX_CAR_IDLE_PONTIAC, SFX_CAR_REV_PONTIAC },
	{ SFX_CAR_IDLE_PORSCHE, SFX_CAR_REV_PORSCHE },
	{ SFX_CAR_IDLE_SPIDER, SFX_CAR_REV_SPIDER },
	{ SFX_CAR_IDLE_MERC, SFX_CAR_REV_MERC },
	{ SFX_CAR_IDLE_TRUCK, SFX_CAR_REV_TRUCK },
	{ SFX_CAR_IDLE_HOTROD, SFX_CAR_REV_HOTROD },
	{ SFX_CAR_IDLE_COBRA, SFX_CAR_REV_COBRA },
	{ SFX_CAR_IDLE_PONTIAC_SLOW, SFX_CAR_REV_PONTIAC_SLOW },
	{ SFX_CAR_IDLE_CADILLAC, SFX_CAR_REV_CADILLAC },
	{ SFX_CAR_IDLE_PATHFINDER, SFX_CAR_REV_PATHFINDER },
	{ SFX_CAR_IDLE_PACARD, SFX_CAR_REV_PACARD },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_VTWIN, SFX_CAR_REV_VTWIN },
	{ SFX_MOPED_IDLE, SFX_MOPED_REV },
	{ SFX_CAR_IDLE_HONDA250, SFX_CAR_REV_HONDA250 },
	{ SFX_CAR_IDLE_SPORTS_BIKE, SFX_CAR_REV_SPORTS_BIKE },
	{ SFX_CAR_IDLE_UNUSED_1, SFX_CAR_REV_UNUSED_1 },
	{ SFX_CAR_IDLE_UNUSED_2, SFX_CAR_REV_UNUSED_2 },
	{ SFX_CAR_IDLE_UNUSED_3, SFX_CAR_REV_UNUSED_3 },
	{ SFX_CAR_IDLE_UNUSED_4, SFX_CAR_REV_UNUSED_4 },
};

extern const bool8 HornPattern[8][44] = {
	// 0x3B3628
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
		0, 0, 0, 0, 0, 0 },
	{ 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
		1, 1, 1, 1, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1, 1,
		1, 1, 1, 1, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		1, 1, 1, 1, 0, 0 },
};

//! MAYBE: name ours, nothing reads them
CVector gUnk40D500[2] = { CVector(-1042.546f, 88.794f, 11.324f), CVector(-1004.476f, 181.697f, 11.324f) };
