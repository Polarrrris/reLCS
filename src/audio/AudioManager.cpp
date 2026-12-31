// cAudioManager: entities, sample queues, volume and pan. The sounds of the single things are in AudioLogic.cpp
#include "audiomanager.h"
#include "audioscriptobject.h"
#include "musicmanager.h"
#include "sampman.h"
#include "timer.h"
#include "statlines.h"
#include "camera.h"
#include "world.h"
#include "ZoneCull.h"
#include "general.h"

extern "C" void *memmove(void *, const void *, size_t);
extern bool gMemoryStickLoadOK; // 0x3D5078, name from the tables
struct tCommentWaitTime {
	int32 unk[5];
	uint32 m_nNextTime;
};
extern tCommentWaitTime CommentWaitTime[56]; // 0x393028, see PedAudioData in pedmisc.h

cAudioManager::cAudioManager()
{
	m_bIsInitialised = FALSE;
	m_bIsSurround = FALSE;
	m_nTimeSpent = 30;
	m_nActiveSamples = NUM_CHANNELS_GENERIC;
	m_fSpeedOfSound = Quotient(343.0f, 30.0f);
	m_nActiveQueue = 1;
	ClearRequestedQueue();
	m_nActiveQueue = 0;
	ClearRequestedQueue();
	ClearActiveSamples();
	GenerateIntegerRandomNumberTable();
	m_bDoubleVolume = FALSE;
	m_bDynamicAcousticModelingStatus = TRUE;
	for (uint32 i = 0; i < NUM_AUDIOENTITIES; i++) {
		m_asAudioEntities[i].m_bIsUsed = FALSE;
		m_aAudioEntityOrderList[i] = NUM_AUDIOENTITIES;
	}
	m_nAudioEntitiesCount = 0;
	m_FrameCounter = 0;
	m_bReduceReleasingPriority = FALSE;
	m_bTimerJustReset = FALSE;
	m_nTimer = 0;
	unk_59F8 = 0;
	m_nPlayerFootstepBank = 0;
	m_bIsPlayerShutUp = FALSE;
	unk_6C80 = 0;
}

void
cAudioManager::Initialise()
{
	if (!m_bIsInitialised) {
		debug("Initialising AudioManager...\n");
		m_bIsInitialised = SampleManager.Initialise();
		if (m_bIsInitialised) {
			m_nActiveSamples = NUM_CHANNELS_GENERIC;
			PostInitialiseGameSpecificSetup();
			SampleManager.LoadSampleBank(SFX_BANK_0);
			InitialisePoliceRadioZones();
			InitialisePoliceRadio();
			MusicManager.Initialise();
		}
	}
}

void
cAudioManager::Terminate()
{
	uint32 i;
	if (m_bIsInitialised) {
		MusicManager.Terminate();
		for (i = 0; i < NUM_AUDIOENTITIES; i++) {
			m_asAudioEntities[i].m_bIsUsed = FALSE;
			m_aAudioEntityOrderList[i] = NUM_AUDIOENTITIES;
		}
		m_nAudioEntitiesCount = 0;
		m_sAudioScriptObjectManager.m_nScriptObjectEntityTotal = 0;
		PreTerminateGameSpecificShutdown();
		for (i = 0; i < MAX_SFX_BANKS; i++)
			if (SampleManager.IsSampleBankLoaded(i))
				SampleManager.UnloadSampleBank(i);
		SampleManager.Terminate();
		m_bIsInitialised = FALSE;
		PostTerminateGameSpecificShutdown();
	}
}

void
cAudioManager::Service()
{
	GenerateIntegerRandomNumberTable();
	if (m_bTimerJustReset) {
		ResetAudioLogicTimers(m_nTimer);
		MusicManager.ResetTimers(m_nTimer);
		m_bTimerJustReset = FALSE;
	}
	if (m_bIsInitialised) {
		m_bWasPaused = m_bIsPaused;
		m_bIsPaused = CTimer::m_UserPause | FrontEndMenuManager.m_bMenuActive | FrontEndMenuManager.m_bWantToRestart |
			gMemoryStickLoadOK;
		UpdateReflections();
		ServiceSoundEffects();
		MusicManager.Service();
	}
}

int32
cAudioManager::CreateEntity(eAudioType type, void *entity)
{
	uint32 i = 0;
	if (m_bIsInitialised) {
		if (!entity)
			return AEHANDLE_ERROR_NOENTITY;
		if (type >= TOTAL_AUDIO_TYPES)
			return AEHANDLE_ERROR_BADAUDIOTYPE;
		for (; i < NUM_AUDIOENTITIES; i++) {
			if (!m_asAudioEntities[i].m_bIsUsed) {
				m_asAudioEntities[i].m_bIsUsed = TRUE;
				m_asAudioEntities[i].m_bStatus = FALSE;
				m_asAudioEntities[i].m_nType = type;
				m_asAudioEntities[i].m_pEntity = entity;
				for (uint8 j = 0; j < NUM_AUDIOENTITY_EVENTS; j++)
					m_asAudioEntities[i].m_awAudioEvent[j] = SOUND_NO_SOUND;
				m_asAudioEntities[i].m_AudioEvents = 0;
				m_aAudioEntityOrderList[m_nAudioEntitiesCount++] = i;
				return i;
			}
		}
		return AEHANDLE_ERROR_NOFREESLOT;
	}
	return AEHANDLE_ERROR_NOAUDIOSYS;
}

void
cAudioManager::DestroyEntity(int32 id)
{
	if (m_bIsInitialised && id >= 0 && id < NUM_AUDIOENTITIES && m_asAudioEntities[id].m_bIsUsed) {
		m_asAudioEntities[id].m_bIsUsed = FALSE;
		for (uint32 i = 0; i < m_nAudioEntitiesCount; i++) {
			if (id == m_aAudioEntityOrderList[i]) {
				if (i < NUM_AUDIOENTITIES - 1)
					memmove(&m_aAudioEntityOrderList[i], &m_aAudioEntityOrderList[i + 1],
						sizeof(uint32) * (m_nAudioEntitiesCount - (i + 1)));
				m_aAudioEntityOrderList[--m_nAudioEntitiesCount] = NUM_AUDIOENTITIES;
				return;
			}
		}
	}
}

void
cAudioManager::SetEntityStatus(int32 id, uint8 status)
{
	if (m_bIsInitialised && id >= 0 && id < NUM_AUDIOENTITIES && m_asAudioEntities[id].m_bIsUsed)
		m_asAudioEntities[id].m_bStatus = status;
}

static uint8 OneShotPriority[SOUND_TOTAL_SOUNDS] = { 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 5, 4, 2, 5, 5, 3, 5, 2, 2,
	1, 1, 3, 1, 3, 3, 1, 1, 1, 0, 4, 4, 4, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 6, 1, 1, 1, 1, 0, 1, 3, 4, 2, 0, 0,
	6, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1,
	0, 0, 0, 3, 1, 1, 1, 9, 0, 0, 0, 1, 2, 2, 0, 0, 2, 3, 3, 3, 5, 1, 1, 1, 1, 1, 2, 2, 1, 2, 2, 2, 2, 2, 2, 2, 2, 3, 4,
	7, 1, 4, 3, 4, 2, 2, 2, 3, 1, 2, 1, 3, 5, 3, 4, 6, 4, 6, 3, 0, 0, 0, 0, 0, 0, 3, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 3, 1, 1, 2, 1, 1, 0, 0, 0, 0, 0, 3, 3, 1, 1, 1, 0, 0, 0 };

void
cAudioManager::PlayOneShot(int32 index, uint16 sound, float vol)
{
	if (m_bIsInitialised) {
		if (index < 0)
			return;
		if (index < NUM_AUDIOENTITIES) {
			if (m_asAudioEntities[index].m_bIsUsed) {
				if (sound < SOUND_TOTAL_SOUNDS) {
					if (m_asAudioEntities[index].m_nType == AUDIOTYPE_SCRIPTOBJECT) {
						if (m_sAudioScriptObjectManager.m_nScriptObjectEntityTotal < NUM_SCRIPT_MAX_ENTITIES) {
							m_asAudioEntities[index].m_awAudioEvent[0] = sound;
							m_asAudioEntities[index].m_AudioEvents = 1;
							m_sAudioScriptObjectManager.m_anScriptObjectEntityIndices[m_sAudioScriptObjectManager
									.m_nScriptObjectEntityTotal++] = index;
						}
					} else {
						uint8 i;
						for (i = 0; i < m_asAudioEntities[index].m_AudioEvents; i++) {
							uint8 priority = OneShotPriority[m_asAudioEntities[index].m_awAudioEvent[i]];
							if (OneShotPriority[sound] < priority) {
								if (i < NUM_AUDIOENTITY_EVENTS - 1) {
									memmove(&m_asAudioEntities[index].m_awAudioEvent[i + 1],
										&m_asAudioEntities[index].m_awAudioEvent[i],
										(NUM_AUDIOENTITY_EVENTS - 1 - i) * sizeof(int16));
									memmove(&m_asAudioEntities[index].m_afVolume[i + 1],
										&m_asAudioEntities[index].m_afVolume[i],
										(NUM_AUDIOENTITY_EVENTS - 1 - i) * sizeof(float));
								}
								m_asAudioEntities[index].m_awAudioEvent[i] = sound;
								m_asAudioEntities[index].m_afVolume[i] = vol;
								if (m_asAudioEntities[index].m_AudioEvents < NUM_AUDIOENTITY_EVENTS) {
									m_asAudioEntities[index].m_AudioEvents++;
									return;
								}
								return;
							}
						}
						if (m_asAudioEntities[index].m_AudioEvents < NUM_AUDIOENTITY_EVENTS) {
							m_asAudioEntities[index].m_awAudioEvent[i] = sound;
							m_asAudioEntities[index].m_afVolume[i] = vol;
							m_asAudioEntities[index].m_AudioEvents++;
						}
					}
				}
			}
		}
	}
}

void
cAudioManager::SetEffectsMasterVolume(uint8 volume)
{
	SampleManager.SetEffectsMasterVolume(volume);
}
void
cAudioManager::SetMusicMasterVolume(uint8 volume)
{
	SampleManager.SetMusicMasterVolume(volume);
}
void
cAudioManager::SetEffectsFadeVol(uint8 volume)
{
	SampleManager.SetEffectsFadeVolume(volume);
}
void
cAudioManager::SetMusicFadeVol(uint8 volume)
{
	SampleManager.SetMusicFadeVolume(volume);
}
void
cAudioManager::SetOutputMode(uint8 surround)
{
}

void
cAudioManager::ResetTimers(uint32 time)
{
	if (m_bIsInitialised) {
		m_bTimerJustReset = TRUE;
		m_nTimer = time;
		ClearRequestedQueue();
		if (m_nActiveQueue == 0) {
			m_nActiveQueue = 1;
			ClearRequestedQueue();
			m_nActiveQueue = 0;
		} else {
			m_nActiveQueue = 0;
			ClearRequestedQueue();
			m_nActiveQueue = 1;
		}
		ClearActiveSamples();
		ClearMissionAudio(0);
		ClearMissionAudio(1);
		SampleManager.StopChannel(CHANNEL_POLICE_RADIO);
		SampleManager.StopChannel(CHANNEL_MISSION_AUDIO_1);
		SampleManager.StopChannel(CHANNEL_MISSION_AUDIO_2);
		SampleManager.StopChannel(CHANNEL_PLAYER_VEHICLE_ENGINE);
		SampleManager.SetEffectsFadeVolume(0);
		SampleManager.SetMusicFadeVolume(0);
		MusicManager.ResetMusicAfterReload();
		m_bIsPlayerShutUp = FALSE;
		SampleManager.Service();
		for (int32 i = ARRAY_SIZE(CommentWaitTime) - 1; i >= 0; i--)
			CommentWaitTime[i].m_nNextTime = 0;
	}
}

void
cAudioManager::DestroyAllGameCreatedEntities()
{
	cAudioScriptObject *entity;
	if (m_bIsInitialised) {
		for (uint32 i = 0; i < NUM_AUDIOENTITIES; i++) {
			if (m_asAudioEntities[i].m_bIsUsed) {
				switch (m_asAudioEntities[i].m_nType) {
				case AUDIOTYPE_SCRIPTOBJECT:
					entity = (cAudioScriptObject *)m_asAudioEntities[i].m_pEntity;
					if (entity)
						delete entity;
				case AUDIOTYPE_PHYSICAL:
				case AUDIOTYPE_EXPLOSION:
				case AUDIOTYPE_WEATHER:
				case AUDIOTYPE_GARAGE:
				case AUDIOTYPE_FIREHYDRANT: DestroyEntity(i); break;
				}
			}
		}
		m_sAudioScriptObjectManager.m_nScriptObjectEntityTotal = 0;
	}
}

void
cAudioManager::ServiceSoundEffects()
{
	if (m_FrameCounter++ % 5 == 0)
		m_bReduceReleasingPriority = TRUE;
	else
		m_bReduceReleasingPriority = FALSE;
	if (m_bIsPaused && !m_bWasPaused) {
		for (uint8 i = 0; i < NUM_CHANNELS_GENERIC; i++)
			SampleManager.StopChannel(i);
		SampleManager.SetChannelFrequency(CHANNEL_POLICE_RADIO, 0);
		SampleManager.SetChannelFrequency(CHANNEL_MISSION_AUDIO_1, 0);
		SampleManager.SetChannelFrequency(CHANNEL_MISSION_AUDIO_2, 0);
		SampleManager.StopChannel(CHANNEL_PLAYER_VEHICLE_ENGINE);
		int32 channel = m_bIsSurround ? CHANNEL_DTS_MISSION_AUDIO_1 : CHANNEL_MISSION_AUDIO_1;
		SampleManager.StopChannel(channel);
		SampleManager.StopChannel(channel + 1);
		ClearRequestedQueue();
		if (m_nActiveQueue == 0) {
			m_nActiveQueue = 1;
			ClearRequestedQueue();
			m_nActiveQueue = 0;
		} else {
			m_nActiveQueue = 0;
			ClearRequestedQueue();
			m_nActiveQueue = 1;
		}
		ClearActiveSamples();
	}
	if (m_nActiveQueue == 1)
		m_nActiveQueue = 0;
	else
		m_nActiveQueue = 1;
	ProcessSpecial();
	ClearRequestedQueue();
	InterrogateAudioEntities();
	if (!m_bIsPaused) {
		m_sPedComments.Process();
		ServiceCollisions();
	}
	AddReleasingSounds();
	if (!m_bIsPaused)
		ProcessMissionAudio();
	ProcessActiveQueues();
	SampleManager.Service();
	for (int32 i = 0; i < m_sAudioScriptObjectManager.m_nScriptObjectEntityTotal; i++) {
		cAudioScriptObject *object =
			(cAudioScriptObject *)m_asAudioEntities[m_sAudioScriptObjectManager.m_anScriptObjectEntityIndices[i]]
				.m_pEntity;
		delete object;
		DestroyEntity(m_sAudioScriptObjectManager.m_anScriptObjectEntityIndices[i]);
	}
	m_sAudioScriptObjectManager.m_nScriptObjectEntityTotal = 0;
}

uint8
cAudioManager::ComputeVolume(uint8 emittingVolume, float maxDistance, float distance)
{
	if (maxDistance <= 0.0f)
		return 0;
	float minDistance = maxDistance / 5.0f;
	if (minDistance > distance)
		;
	else {
		float range = maxDistance - minDistance;
		float ratio = (range - (distance - minDistance)) / range;
		uint8 vol = SQR(ratio) * emittingVolume;
		emittingVolume = MinV<int32>(127, vol);
	}
	return emittingVolume;
}

void
cAudioManager::TranslateEntity(CVector *in, CVector *out)
{
	CVector vec, unused; //! GUESS: the second one is unused, inferred from the size of the frame
	CMatrix mat;
	vec = *in - TheCamera.GetPosition();
	mat = TheCamera;
	out->x = DotProduct(mat.GetRight(), vec);
	out->y = DotProduct(mat.GetForward(), vec);
	out->z = DotProduct(mat.GetUp(), vec);
}

static const uint8 PanTable[64] = { 0, 3, 8, 12, 16, 19, 22, 24, 26, 28, 30, 31, 33, 34, 36, 37, 39, 40, 41, 42, 44, 45,
	46, 47, 48, 49, 49, 50, 51, 52, 53, 53, 54, 55, 55, 56, 56, 57, 57, 58, 58, 58, 59, 59, 59, 60, 60, 61, 61, 61, 61,
	62, 62, 62, 62, 62, 63, 63, 63, 63, 63, 63, 63, 63 };

//! MAYBE: a helper of ours, whether the original had one is not known
inline int64
AbsL(int64 x)
{
	return x < 0 ? -x : x;
}
template<class T> inline T
MaxV(T a, T b)
{
	return b < a ? a : b;
}
//! MAYBE: a helper of ours, whether the original had one is not known
inline int32
MaxI(int32 a, int32 b)
{
	return a < b ? b : a;
}
uint8
cAudioManager::ComputeFrontRearMix(float dist, CVector *vec)
{
	int32 index = vec->y / (dist / 64.0f);
	int32 i = MinV<int64>(63, AbsL(index));
	int32 pan;
	//! MAYBE: a variable of its own is needed for the match
	int32 centre = 63;
	if (vec->y <= 0.0f)
		pan = Min<int32>(PanTable[i] + centre, 127);
	else
		pan = Max<int32>(centre - PanTable[i], 0);
	return pan;
}

uint8
cAudioManager::ComputePan(float dist, CVector *vec)
{
	int32 index = vec->x / (dist / 64.0f);
	int32 i = MinV<int64>(63, AbsL(index));
	int32 pan;
	//! MAYBE: a variable of its own is needed for the match
	int32 centre = 63;
	if (vec->x <= 0.0f)
		pan = Min<int32>(PanTable[i] + centre, 107);
	else
		pan = Max<int32>(centre - PanTable[i], 20);
	return pan;
}

uint32
cAudioManager::ComputeDopplerEffectedFrequency(uint32 oldFreq, float position1, float position2, float speedMultiplier)
{
	if (TheCamera.Get_Just_Switched_Status())
		return oldFreq;
	if (speedMultiplier == 0.0f)
		return oldFreq;
	float dist = position2 - position1;
	if (dist == 0.0f)
		return oldFreq;
	float speedOfSource = (dist / m_nTimeSpent) * speedMultiplier;
	if (m_fSpeedOfSound <= Abs(speedOfSource))
		return oldFreq;
	if (speedOfSource >= 0.0f)
		return (oldFreq * m_fSpeedOfSound) / (m_fSpeedOfSound + MinF(speedOfSource, 1.5f));
	else
		return (oldFreq * m_fSpeedOfSound) / (m_fSpeedOfSound + MaxF(speedOfSource, -1.5f));
}

int32
cAudioManager::RandomDisplacement(uint32 seed)
{
	static bool8 bPos = TRUE;
	static uint32 Adjustment = 0;
	if (seed == 0)
		return 0;
	uint32 value = m_anRandomTable[(seed + Adjustment) % 5] % seed;
	Adjustment += value;
	if ((value & 1) != 0)
		bPos = !bPos;
	return bPos ? value : -value;
}

void
cAudioManager::InterrogateAudioEntities()
{
	for (uint32 i = 0; i < m_nAudioEntitiesCount; i++) {
		ProcessEntity(m_aAudioEntityOrderList[i]);
		m_asAudioEntities[m_aAudioEntityOrderList[i]].m_AudioEvents = 0;
	}
}

void
cAudioManager::AddSampleToRequestedQueue(uint8 unk)
{
	uint32 finalPriority;
	uint8 sampleIndex;
	bool8 bReflections;
	if (m_sQueueSample.m_nSampleIndex >= TOTAL_AUDIO_SAMPLES) {
		DebugPrintf("ILLEGAL SFX - DISCARDING\n");
		return;
	}
	finalPriority = (MAX_VOLUME - m_sQueueSample.m_nVolume) * m_sQueueSample.m_nPriority;
	if (m_nRequestedCount[m_nActiveQueue] < m_nActiveSamples) {
		sampleIndex = m_nRequestedCount[m_nActiveQueue];
		m_nRequestedCount[m_nActiveQueue] = sampleIndex + 1;
	} else {
		sampleIndex = m_aRequestedOrderList[m_nActiveQueue][m_nActiveSamples - 1];
		if (m_aRequestedQueue[m_nActiveQueue][sampleIndex].m_nFinalPriority <= finalPriority)
			return;
	}
	m_sQueueSample.m_nFinalPriority = finalPriority;
	m_sQueueSample.m_bIsPlayingFinished = FALSE;
	if (m_sQueueSample.m_bIs2D || CCullZones::InRoomForAudio()) {
		m_sQueueSample.m_bReflections = FALSE;
		m_sQueueSample.m_nReflectionDelay = 0;
	}
	if (m_bDynamicAcousticModelingStatus && m_sQueueSample.m_nLoopCount != 0)
		bReflections = m_sQueueSample.m_bReflections;
	else {
		bReflections = FALSE;
		m_sQueueSample.m_nReflectionDelay = 0;
	}
	m_sQueueSample.m_bReflections = FALSE;
	if (m_bIsSurround && m_sQueueSample.m_bIs2D)
		m_sQueueSample.m_nFrontRearPan = 30;
	m_sQueueSample.unk_51 = unk;
	m_aRequestedQueue[m_nActiveQueue][sampleIndex] = m_sQueueSample;
	AddDetailsToRequestedOrderList(sampleIndex);
	if (bReflections)
		AddReflectionsToRequestedQueue();
}

void
cAudioManager::AddDetailsToRequestedOrderList(uint8 sample)
{
	uint8 i = 0;
	{
		for (i = 0; i < sample; i++) {
			if (m_aRequestedQueue[m_nActiveQueue][m_aRequestedOrderList[m_nActiveQueue][i]].m_nFinalPriority >
				m_aRequestedQueue[m_nActiveQueue][sample].m_nFinalPriority) {
				memmove(&m_aRequestedOrderList[m_nActiveQueue][i + 1], &m_aRequestedOrderList[m_nActiveQueue][i],
					m_nActiveSamples - i - 1);
				break;
			}
		}
	}
	m_aRequestedOrderList[m_nActiveQueue][i] = sample;
}

void
cAudioManager::AddReflectionsToRequestedQueue()
{
	uint32 oldFreq;
	uint8 emittingVolume;
	uint32 oldCounter = m_sQueueSample.m_nCounter;
	float oldDist = m_sQueueSample.m_fDistance;
	CVector oldPos = m_sQueueSample.m_vecPos;
	if (CTimer::GetIsSlowMotionActive()) {
		emittingVolume = m_sQueueSample.m_nVolume;
		oldFreq = m_sQueueSample.m_nFrequency;
	} else
		emittingVolume = (m_sQueueSample.m_nVolume * 9) >> 4;
	m_sQueueSample.m_MaxDistance /= 2.0f;
	uint32 halfOldFreq = oldFreq >> 1;
	for (uint8 i = 0; i < MAX_REFLECTIONS; i++) {
		if (CTimer::GetIsSlowMotionActive())
			m_afReflectionsDistances[i] = (m_anRandomTable[i % 4] % 3) * 50.0f / 8.0f;
		if (m_afReflectionsDistances[i] > 0.0f && m_afReflectionsDistances[i] < 50.0f) {
			if (m_sQueueSample.m_MaxDistance <= m_afReflectionsDistances[i])
				continue;
			if (CTimer::GetIsSlowMotionActive())
				m_sQueueSample.m_nReflectionDelay =
					m_afReflectionsDistances[i] * 0.5830903f; // 600 / 1029 and 300 / 1029
			else
				m_sQueueSample.m_nReflectionDelay = m_afReflectionsDistances[i] * 0.29154515f;
			if (m_sQueueSample.m_nReflectionDelay > 3) {
				m_sQueueSample.m_fDistance = m_afReflectionsDistances[i];
				m_sQueueSample.m_nVolume =
					ComputeVolume(emittingVolume, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > emittingVolume >> 4) {
					m_sQueueSample.m_nCounter = oldCounter + ((i + 1) << 8);
					if (m_sQueueSample.m_nLoopCount != 0) {
						if (CTimer::GetIsSlowMotionActive())
							m_sQueueSample.m_nFrequency = halfOldFreq + halfOldFreq * i / MAX_REFLECTIONS;
						else {
							int32 noise = RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
							if (noise > 0)
								m_sQueueSample.m_nFrequency -= noise;
							else
								m_sQueueSample.m_nFrequency += noise;
						}
					}
					m_sQueueSample.m_nPriority += 20;
					m_sQueueSample.m_vecPos = m_avecReflectionsPos[i];
					AddSampleToRequestedQueue();
				}
			}
		}
	}
	m_sQueueSample.m_vecPos = oldPos;
	m_sQueueSample.m_fDistance = oldDist;
}

inline float
Distance(const CVector &v1, const CVector &v2)
{
	return (v2 - v1).Magnitude();
}
void
cAudioManager::UpdateReflections()
{
	CVector camPos;
	CColPoint colpoint;
	CEntity *ent;
	if (m_FrameCounter % 8 == 0) {
		camPos = TheCamera.GetPosition();
		m_avecReflectionsPos[0] = camPos;
		m_avecReflectionsPos[0].y = camPos.y + 50.0f;
		if (CWorld::ProcessLineOfSight(camPos, m_avecReflectionsPos[0], colpoint, ent, true, false, false, true, false,
				true, true, false, false))
			m_afReflectionsDistances[0] = Distance(camPos, colpoint.GetPoint());
		else
			m_afReflectionsDistances[0] = 50.0f;
	} else if ((m_FrameCounter + 1) % 8 == 0) {
		camPos = TheCamera.GetPosition();
		m_avecReflectionsPos[1] = camPos;
		m_avecReflectionsPos[1].y = camPos.y - 50.0f;
		if (CWorld::ProcessLineOfSight(camPos, m_avecReflectionsPos[1], colpoint, ent, true, false, false, true, false,
				true, true, false, false))
			m_afReflectionsDistances[1] = Distance(camPos, colpoint.GetPoint());
		else
			m_afReflectionsDistances[1] = 50.0f;
	} else if ((m_FrameCounter + 2) % 8 == 0) {
		camPos = TheCamera.GetPosition();
		m_avecReflectionsPos[2] = camPos;
		m_avecReflectionsPos[2].x = camPos.x - 50.0f;
		if (CWorld::ProcessLineOfSight(camPos, m_avecReflectionsPos[2], colpoint, ent, true, false, false, true, false,
				true, true, false, false))
			m_afReflectionsDistances[2] = Distance(camPos, colpoint.GetPoint());
		else
			m_afReflectionsDistances[2] = 50.0f;
	} else if ((m_FrameCounter + 3) % 8 == 0) {
		camPos = TheCamera.GetPosition();
		m_avecReflectionsPos[3] = camPos;
		m_avecReflectionsPos[3].x = camPos.x + 50.0f;
		if (CWorld::ProcessLineOfSight(camPos, m_avecReflectionsPos[3], colpoint, ent, true, false, false, true, false,
				true, true, false, false))
			m_afReflectionsDistances[3] = Distance(camPos, colpoint.GetPoint());
		else
			m_afReflectionsDistances[3] = 50.0f;
	} else if ((m_FrameCounter + 4) % 8 == 0) {
		camPos = TheCamera.GetPosition();
		m_avecReflectionsPos[4] = camPos;
		m_avecReflectionsPos[4].z = camPos.z + 50.0f;
		if (CWorld::ProcessVerticalLine(
				camPos, m_avecReflectionsPos[4].z, colpoint, ent, true, false, false, false, true, false, nil))
			m_afReflectionsDistances[4] = colpoint.GetPoint().z - camPos.z;
		else
			m_afReflectionsDistances[4] = 50.0f;
	}
}

void
cAudioManager::AddReleasingSounds()
{
	uint8 queue = m_nActiveQueue == 0;
	bool8 toProcess[44];
	for (uint8 i = 0; i < m_nRequestedCount[queue]; i++) {
		tSound &sample = m_aRequestedQueue[queue][m_aRequestedOrderList[queue][i]];
		if (sample.m_bIsPlayingFinished)
			continue;
		toProcess[i] = FALSE;
		for (uint8 j = 0; j < m_nRequestedCount[m_nActiveQueue]; j++) {
			tSound &other = m_aRequestedQueue[m_nActiveQueue][m_aRequestedOrderList[m_nActiveQueue][j]];
			if (sample.m_nEntityIndex == other.m_nEntityIndex) {
				if (sample.m_nCounter == other.m_nCounter) {
					toProcess[i] = TRUE;
					break;
				}
			}
		}
		if (!toProcess[i]) {
			if (sample.m_nCounter > 255 && sample.m_nReflectionDelay != 0) { // delayed reflection
				memcpy(&m_sQueueSample, &sample, sizeof(tSound));
				AddSampleToRequestedQueue();
			} else if (sample.m_nFramesToPlay != 0) {
				if (sample.m_nLoopCount == 0) {
					uint8 &volume = sample.m_nVolume;
					if (sample.m_nVolumeChange == -1) {
						sample.m_nVolumeChange = volume / sample.m_nFramesToPlay;
						if (sample.m_nVolumeChange <= 0)
							sample.m_nVolumeChange = 1;
					}
					if (volume <= (uint8)sample.m_nVolumeChange) {
						sample.m_nFramesToPlay = 0;
						continue;
					}
					volume -= sample.m_nVolumeChange;
					sample.m_nFramesToPlay--;
					if (m_bReduceReleasingPriority) {
						if (sample.m_nPriority < 20)
							sample.m_nPriority++;
					}
				}
				sample.m_bStatic = FALSE;
				memcpy(&m_sQueueSample, &sample, sizeof(tSound));
				AddSampleToRequestedQueue();
			}
		}
	}
}

inline int32
Clamp2(int32 v, int32 center, int32 radius)
{
	return center < v ? MinV(center + radius, v) : MaxI(v, center - radius);
}
inline bool8
cAudioManager::IsPhoneCallActive()
{
	for (int32 i = 0; i < MISSION_AUDIO_SLOTS; i++)
		if (m_bIsMissionAudioPhoneCall[i])
			return TRUE;
	return FALSE;
}

void
cAudioManager::ProcessActiveQueues()
{
	CVector position;
	uint8 i, j, index;
	int64 flag;
	uint32 freq = 0;
	uint8 channelOffset = 0;
	//! FAKE: always 1, but set again below
	uint32 framesToPlay = 1;
	tSound *sample = nil, *act = nil;
	int32 emittingVol = 0;
	for (index = 0; index < m_nActiveSamples; index++) {
		m_aRequestedQueue[m_nActiveQueue][index].m_bIsBeingPlayed = FALSE;
		m_asActiveSamples[index].m_bIsBeingPlayed = FALSE;
	}
	for (i = 0; i < m_nRequestedCount[m_nActiveQueue]; i++) {
		index = m_aRequestedOrderList[m_nActiveQueue][i];
		sample = &m_aRequestedQueue[m_nActiveQueue][index];
		if (sample->m_nSampleIndex != NO_SAMPLE) {
			for (j = 0; j < m_nActiveSamples; j++) {
				act = &m_asActiveSamples[j];
				if (sample->m_nEntityIndex == act->m_nEntityIndex && sample->m_nCounter == act->m_nCounter &&
					sample->m_nSampleIndex == act->m_nSampleIndex) {
					if (sample->m_nLoopCount != 0) {
						if (m_FrameCounter & 1)
							flag = j & 1;
						else
							flag = (j & 1) ^ 1;
						if (flag && !SampleManager.GetChannelUsedFlag(j)) {
							sample->m_bIsPlayingFinished = TRUE;
							act->m_nSampleIndex = NO_SAMPLE;
							act->m_nEntityIndex = AEHANDLE_NONE;
							act->m_bIsPlayingFinished = TRUE;
							continue;
						}
					}
					sample->m_bIsBeingPlayed = TRUE;
					act->m_bIsBeingPlayed = TRUE;
					sample->m_nVolumeChange = -1;
					if (sample->m_bStatic || (sample->m_nLoopCount == 0 && !SampleManager.GetChannelUsedFlag(j))) {
						sample->m_bIsBeingPlayed = FALSE;
						act->m_bIsBeingPlayed = FALSE;
						continue;
					}
					freq = sample->m_nFrequency;
					if (sample->m_bIs2D) {
						if (m_bDoubleVolume) {
							int32 x = sample->m_nVolume;
							emittingVol = 2 * Min<int32>(x, 63);
						} else
							emittingVol = sample->m_nVolume;
						SampleManager.SetChannelFrequency(j, freq);
						SampleManager.SetChannelPan(j, sample->m_nPan);
						SampleManager.SetChannelVolume(
							j, emittingVol, SampleManager.UsesMusicVolume(act->m_nSampleIndex) != 0);
					} else {
						//! FAKE: no effect, the original has another use of act
						int32 counter = act->m_nCounter;
						act->m_nCounter = counter;
						float position2 = sample->m_fDistance;
						float position1 = act->m_fDistance;
						act->m_fDistance = position2;
						sample->m_nFrequency = ComputeDopplerEffectedFrequency(
							sample->m_nFrequency, position1, position2, sample->m_fSpeedMultiplier);
						freq = sample->m_nFrequency;
						if (CTimer::GetIsSlowMotionActive())
							freq = freq * 0.75f;
						int32 currentFreq = act->m_nFrequency;
						int32 newFreq = sample->m_nFrequency;
						if (newFreq != currentFreq) {
							currentFreq = Clamp2(newFreq, currentFreq, 6000);
							act->m_nFrequency = currentFreq;
							if (CTimer::GetIsSlowMotionActive())
								currentFreq = currentFreq * 0.75f;
							SampleManager.SetChannelFrequency(j, currentFreq);
						}
						int32 vol = act->m_nVolume;
						if (sample->m_nVolume != vol) {
							vol = Clamp2(sample->m_nVolume, vol, 10);
							act->m_nVolume = vol;
						}
						emittingVol = m_bDoubleVolume ? 2 * Min<int32>(vol, 63) : vol;
						if (IsPhoneCallActive())
							SampleManager.SetChannelVolume(
								j, (uint8)(emittingVol * m_nGlobalSfxVolumeMultiplier / 127), false);
						else {
							if (m_nGlobalSfxVolumeMultiplier < 127)
								emittingVol = emittingVol * m_nGlobalSfxVolumeMultiplier / 127;
							SampleManager.SetChannelVolume(j, (uint8)emittingVol, false);
						}
						TranslateEntity(&sample->m_vecPos, &position);
						int32 pan = act->m_nPan;
						int32 newPan = ComputePan(sample->m_MaxDistance, &position);
						if (newPan != pan) {
							pan = Clamp2(newPan, pan, 10);
							act->m_nPan = pan;
						}
						SampleManager.SetChannelPan(j, (uint8)pan);
						if (m_bIsSurround) {
							int32 mix = act->m_nFrontRearPan;
							int32 newMix = ComputeFrontRearMix(sample->m_MaxDistance, &position);
							if (newMix != mix) {
								mix = Clamp2(newMix, mix, 10);
								act->m_nFrontRearPan = mix;
							}
							SampleManager.SetChannelFRMix(j, (uint8)mix);
						}
					}
					break;
				}
			}
		}
	}
	for (j = 0; j < m_nActiveSamples; j++) {
		act = &m_asActiveSamples[j];
		if (act->m_nSampleIndex != NO_SAMPLE && !act->m_bIsBeingPlayed) {
			SampleManager.StopChannel(j);
			act->m_nSampleIndex = NO_SAMPLE;
			act->m_nEntityIndex = AEHANDLE_NONE;
		}
	}
	for (i = 0; i < m_nRequestedCount[m_nActiveQueue]; i++) {
		index = m_aRequestedOrderList[m_nActiveQueue][i];
		sample = &m_aRequestedQueue[m_nActiveQueue][index];
		if (!sample->m_bIsBeingPlayed && !sample->m_bIsPlayingFinished &&
			m_asAudioEntities[sample->m_nEntityIndex].m_bIsUsed && sample->m_nSampleIndex < NO_SAMPLE) {
			if (sample->m_nCounter > 255 && sample->m_nLoopCount != 0 &&
				sample->m_nReflectionDelay != 0) { // reflection
				sample->m_nReflectionDelay--;
				//! GUESS: the condition, it leaves nothing in the code
				if (framesToPlay > 0)
					sample->m_nFramesToPlay = framesToPlay;
			} else {
				for (j = 0; j < m_nActiveSamples; j++) {
					uint8 k = (j + m_nChannelOffset) % m_nActiveSamples;
					act = &m_asActiveSamples[k];
					if (!act->m_bIsBeingPlayed) {
						if (sample->m_nLoopCount != 0) {
							uint32 samplesPerFrame = sample->m_nFrequency / m_nTimeSpent;
							SampleManager.GetSampleLength(sample->m_nSampleIndex);
							if (samplesPerFrame == 0)
								continue;
							framesToPlay = 1;
							sample->m_nFramesToPlay = 1;
						}
						memcpy(act, sample, sizeof(tSound));
						if (!act->m_bIs2D) {
							TranslateEntity(&act->m_vecPos, &position);
							act->m_nPan = ComputePan(act->m_MaxDistance, &position);
						}
						if (m_bDoubleVolume) {
							int32 x = act->m_nVolume;
							emittingVol = 2 * Min<int32>(x, 63);
						} else
							emittingVol = act->m_nVolume;
						SampleManager.InitialiseChannel(k, act->m_nSampleIndex, act->m_nBankIndex, 0, act->unk_51 != 0);
						uint32 freq = act->m_nFrequency;
						if (!act->m_bIs2D && CTimer::GetIsSlowMotionActive())
							freq = freq * 0.75f;
						SampleManager.SetChannelFrequency(k, freq);
						if (IsPhoneCallActive() && !act->m_bIs2D)
							SampleManager.SetChannelVolume(
								k, (uint8)(emittingVol * m_nGlobalSfxVolumeMultiplier / 127), false);
						else {
							if (m_nGlobalSfxVolumeMultiplier < 127)
								emittingVol = emittingVol * m_nGlobalSfxVolumeMultiplier / 127;
							SampleManager.SetChannelVolume(k, (uint8)emittingVol, false);
						}
						SampleManager.SetChannelPan(k, act->m_nPan);
						if (m_bIsSurround)
							SampleManager.SetChannelFRMix(k, act->m_nFrontRearPan);
						SampleManager.StartChannel(k);
						channelOffset++;
						act->m_bIsBeingPlayed = TRUE;
						sample->m_bIsBeingPlayed = TRUE;
						sample->m_nVolumeChange = -1;
						break;
					}
				}
			}
		}
	}
	m_nChannelOffset += channelOffset;
	m_nChannelOffset %= m_nActiveSamples;
}

void
cAudioManager::ClearRequestedQueue()
{
	for (uint32 i = 0; i < m_nActiveSamples; i++)
		m_aRequestedOrderList[m_nActiveQueue][i] = m_nActiveSamples;
	m_nRequestedCount[m_nActiveQueue] = 0;
}

void
cAudioManager::ClearActiveSamples()
{
	for (uint8 i = 0; i < m_nActiveSamples; i++) {
		m_asActiveSamples[i].m_nEntityIndex = AEHANDLE_NONE;
		m_asActiveSamples[i].m_nCounter = 0;
		m_asActiveSamples[i].m_nSampleIndex = NO_SAMPLE;
		m_asActiveSamples[i].m_nBankIndex = INVALID_SFX_BANK;
		m_asActiveSamples[i].m_bIs2D = FALSE;
		m_asActiveSamples[i].m_nPriority = 5;
		m_asActiveSamples[i].m_nFrequency = 0;
		m_asActiveSamples[i].m_nVolume = 0;
		m_asActiveSamples[i].m_fDistance = 0.0f;
		m_asActiveSamples[i].m_bIsBeingPlayed = FALSE;
		m_asActiveSamples[i].m_bIsPlayingFinished = FALSE;
		m_asActiveSamples[i].m_nLoopCount = 1;
		m_asActiveSamples[i].m_fSpeedMultiplier = 0.0f;
		m_asActiveSamples[i].m_MaxDistance = 200.0f;
		m_asActiveSamples[i].m_nPan = 63;
		m_asActiveSamples[i].m_bStatic = FALSE;
		m_asActiveSamples[i].m_nFinalPriority = 0;
		m_asActiveSamples[i].m_nFramesToPlay = 0;
		m_asActiveSamples[i].m_nVolumeChange = -1;
		m_asActiveSamples[i].m_vecPos.x = 0.0f;
		m_asActiveSamples[i].m_vecPos.y = 0.0f;
		m_asActiveSamples[i].m_vecPos.z = 0.0f;
		m_asActiveSamples[i].m_nReflectionDelay = 0;
		m_asActiveSamples[i].m_bReflections = FALSE;
	}
}

void
cAudioManager::GenerateIntegerRandomNumberTable()
{
	for (uint32 i = 0; i < ARRAY_SIZE(m_anRandomTable); i++)
		m_anRandomTable[i] = base::Random();
}

bool8
cAudioManager::LoadBankIfNecessary(uint8 bank)
{
	if (!SampleManager.IsSampleBankLoaded(bank)) {
		SampleManager.LoadSampleBank(bank);
		return FALSE;
	}
	return TRUE;
}

void
cAudioManager::DirectlyEnqueueSample(uint32 sample, uint8 bank, uint32 counter, uint32 priority, uint32 freq,
	uint8 volume, uint8 framesToPlay, uint32 mono)
{
	m_sQueueSample.m_nSampleIndex = sample;
	m_sQueueSample.m_nBankIndex = bank;
	m_sQueueSample.m_nCounter = counter;
	m_sQueueSample.m_nFrequency = freq;
	m_sQueueSample.m_nVolume = volume;
	m_sQueueSample.m_nPriority = priority;
	m_sQueueSample.m_nFramesToPlay = framesToPlay;
	m_sQueueSample.m_bReflections = FALSE;
	m_sQueueSample.m_nLoopCount = 0;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_nPan = 0;
	AudioManager.AddSampleToRequestedQueue();
	if (!mono) {
		m_sQueueSample.m_nPan = 127;
		AudioManager.AddSampleToRequestedQueue();
	}
}

cAudioManager AudioManager;
