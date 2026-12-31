// cAudioManager: sounds of the pedestrians, mood of the player, queue of the comments (part of AudioLogic.cpp in the
// original)
#include "audiomanager.h"
#include "sampman.h"
#include "camera.h"
#include "ped.h"
#include "script.h"
#include "surface.h"
#include "timer.h"
#include "vehicle.h"
#include "world.h"
extern "C" void *memmove(void *dst, const void *src, size_t n);
extern uint32 D_3D8B90 PC_NAME(
	"_ZN12CMenuManager20m_LastTimeMenuClosedE"); // a time (menu statics); the chainsaws of others are nearly silent
																			// for 1.5 s after it
enum { MISSION_AUDIO_PLAYER_COMMENT = 4, PLAYER_COMMENTS_START = 4229, PLAYER_COMMENTS_END = 5155 };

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

struct tPedCommentQuads {
	uint128 q[3];
}; // tPedComment is copied in units of 16 bytes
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

#define FIRST_COMMENT m_aPedCommentQueue[m_nActiveQueue][m_aPedCommentOrderList[m_nActiveQueue][0]]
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
