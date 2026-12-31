// Police radio, part of cAudioManager. The radio messages themselves are no longer played on the PS2:
// ServicePoliceRadio is gone and SetupCrimeReport has no caller
#include "audiomanager.h"
#include "musicmanager.h"
#include "sampman.h"
#include "ped.h"
#include "zones.h"

extern "C" char *strcpy(char *, const char *);
struct tPoliceRadioZone { // size 0x10
	union {
		char m_aName[8];
		uint64 m_nNameKey;
	}; // 0x00
	uint32 m_nSampleIndex; // 0x08
	int32 field_12;
};
tPoliceRadioZone ZoneSfx[CTheZones::NUMAUDIOZONES]; // 0x42CDC0
bool8 gSpecialSuspectLastSeenReport = FALSE;
uint32 g_nMissionAudioSfx = NO_SAMPLE; // 0x3D59C4
uint8 g_nMissionAudioPlayingStatus = PLAY_STATUS_FINISHED; // 0x3D59C8
static uint32 unk_3D59CC = NO_SAMPLE;
static uint32 unk_3D59D0 = NO_SAMPLE;
static bool8 unk_3D59D4 = FALSE;
static bool8 unk_3D59D5 = FALSE;
uint32 gMinTimeToNextReport[NUM_CRIME_TYPES];
enum { CHANNEL_POLICE_RADIO_SURROUND = 18 };
enum {
	SFX_CRIME_1 = 3857,
	SFX_POLICE_RADIO_MESSAGE_NOISE_1 = 248,
	SFX_WEVE_GOT = 311,
	SFX_A_10 = 10,
	SFX_IN = 204,
	SFX_NORTH = 229,
	SFX_SOUTH = 283,
	SFX_EAST = 163,
	SFX_WEST = 310,
	SFX_CENTRAL = 96,
	SFX_POLICE_RADIO_SUSPECT = 250,
	SFX_POLICE_RADIO_LAST_SEEN = 246,
	SFX_POLICE_RADIO_CRACKLE = 243
};

void
cAudioManager::InitialisePoliceRadioZones()
{
	for (uint16 i = 0; i < CTheZones::NUMAUDIOZONES; i++)
		ZoneSfx[i].m_nNameKey = 0;
#define SETZONESFX(i, name, sample) \
	strcpy(ZoneSfx[i].m_aName, name); \
	ZoneSfx[i].m_nSampleIndex = sample;
	SETZONESFX(0, "VICE_C", 3955);
	SETZONESFX(1, "IND_ZON", 3956);
	SETZONESFX(2, "COM_ZON", 3957);
	SETZONESFX(3, "BEACH1", 3931);
	SETZONESFX(4, "BEACH2", 3959);
	SETZONESFX(5, "BEACH3", 3958);
	SETZONESFX(6, "GOLFC", 3925);
	SETZONESFX(7, "STARI", 3945);
	SETZONESFX(8, "DOCKS", 3954);
	SETZONESFX(9, "HAVANA", 3927);
	SETZONESFX(10, "HAITI", 3926);
	SETZONESFX(11, "PORNI", 3937);
	SETZONESFX(12, "DTOWN", 3915);
	SETZONESFX(13, "A_PORT", 3916);
#undef SETZONESFX
}

void
cAudioManager::InitialisePoliceRadio()
{
	m_sPoliceRadioQueue.Reset();
	uint8 i;
	for (i = 0; i < 10; i++)
		m_aCrimes[i].type = CRIME_NONE;
	gSpecialSuspectLastSeenReport = FALSE;
	for (i = 0; i < NUM_CRIME_TYPES; i++)
		gMinTimeToNextReport[i] = m_FrameCounter;
}

void
cAudioManager::ResetPoliceRadio()
{
	if (!m_bIsInitialised)
		return;
	if (m_bIsSurround) {
		if (SampleManager.GetChannelUsedFlag(CHANNEL_POLICE_RADIO_SURROUND))
			SampleManager.StopChannel(CHANNEL_POLICE_RADIO_SURROUND);
	} else {
		if (SampleManager.GetChannelUsedFlag(CHANNEL_POLICE_RADIO))
			SampleManager.StopChannel(CHANNEL_POLICE_RADIO);
	}
	InitialisePoliceRadio();
	unk_3D59D4 = FALSE;
	unk_3D59CC = NO_SAMPLE;
	unk_3D59D0 = NO_SAMPLE;
	unk_3D59D5 = FALSE;
}

void
cAudioManager::SetMissionScriptPoliceAudio(uint32 sfx)
{
	if (!m_bIsInitialised)
		return;
	if (g_nMissionAudioPlayingStatus != PLAY_STATUS_PLAYING) {
		g_nMissionAudioPlayingStatus = PLAY_STATUS_STOPPED;
		g_nMissionAudioSfx = sfx;
	}
}

void
cAudioManager::DoPoliceRadioCrackle()
{
	m_sQueueSample.m_nEntityIndex = m_nPoliceChannelEntity;
	m_sQueueSample.m_nCounter = 0;
	m_sQueueSample.m_nSampleIndex = SFX_POLICE_RADIO_CRACKLE;
	m_sQueueSample.m_nBankIndex = 0;
	m_sQueueSample.m_bIs2D = TRUE;
	m_sQueueSample.m_nPriority = 10;
	m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_POLICE_RADIO_CRACKLE);
	m_sQueueSample.m_nVolume = m_anRandomTable[2] % 25 + 20;
	m_sQueueSample.m_nLoopCount = 0;
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_nPan = 63;
	m_sQueueSample.m_nFramesToPlay = 3;
	m_sQueueSample.m_bReflections = FALSE;
	AddSampleToRequestedQueue();
}

bool8
cAudioManager::SetupCrimeReport()
{
	uint8 i, j;
	uint32 sampleIndex;
	bool8 processed = FALSE;
	if (MusicManager.m_nMusicMode == MUSICMODE_CUTSCENE)
		return TRUE;
	if (m_sPoliceRadioQueue.GetFreeSpace() > 9) {
		for (i = 0; i < 10; i++)
			if (m_aCrimes[i].type != CRIME_NONE)
				break;
		if (i == 10)
			return FALSE;
		int16 audioZoneId = gpTheZones->FindAudioZone(&m_aCrimes[i].position);
		if (audioZoneId >= 0 && audioZoneId < CTheZones::NUMAUDIOZONES) {
			CZone *zone = &gpTheZones->NavigationZoneArray[(int16)gpTheZones->AudioZoneArray[audioZoneId]];
			for (j = 0; j < CTheZones::NUMAUDIOZONES; j++) {
				if (zone->nameKey == ZoneSfx[j].m_nNameKey) {
					sampleIndex = ZoneSfx[j].m_nSampleIndex;
					break;
				}
			}
			if (j < CTheZones::NUMAUDIOZONES) {
				m_sPoliceRadioQueue.Add(SFX_POLICE_RADIO_MESSAGE_NOISE_1);
				m_sPoliceRadioQueue.Add(m_anRandomTable[0] % 3 + SFX_WEVE_GOT);
				m_sPoliceRadioQueue.Add(SFX_A_10);
				switch (m_aCrimes[i].type) {
				case CRIME_PED_BURNED:
				case CRIME_HIT_PED_NASTYWEAPON: m_aCrimes[i].type = CRIME_HIT_PED; break;
				case CRIME_COP_BURNED:
				case CRIME_HIT_COP_NASTYWEAPON: m_aCrimes[i].type = CRIME_HIT_COP; break;
				case CRIME_DESTROYED_CESSNA: m_aCrimes[i].type = CRIME_SHOOT_HELI; break;
				case CRIME_VEHICLE_BURNED:
				case CRIME_EXPLOSION: m_aCrimes[i].type = CRIME_STEAL_CAR; break;
				}
				m_sPoliceRadioQueue.Add(m_aCrimes[i].type + SFX_CRIME_1 - 1);
				m_sPoliceRadioQueue.Add(SFX_IN);
				float rangeX = zone->maxx - zone->minx;
				float rangeY = zone->maxy - zone->miny;
				float halfX = zone->minx + 0.5f * rangeX;
				float halfY = zone->miny + 0.5f * rangeY;
				float quarterX = 0.25f * rangeX;
				float quarterY = 0.25f * rangeY;
				if (m_aCrimes[i].position.y > halfY + quarterY) {
					m_sPoliceRadioQueue.Add(SFX_NORTH);
					processed = TRUE;
				} else if (m_aCrimes[i].position.y < halfY - quarterY) {
					m_sPoliceRadioQueue.Add(SFX_SOUTH);
					processed = TRUE;
				}
				if (m_aCrimes[i].position.x > halfX + quarterX)
					m_sPoliceRadioQueue.Add(SFX_EAST);
				else if (m_aCrimes[i].position.x < halfX - quarterX)
					m_sPoliceRadioQueue.Add(SFX_WEST);
				else if (!processed)
					m_sPoliceRadioQueue.Add(SFX_CENTRAL);
				m_sPoliceRadioQueue.Add(sampleIndex);
				m_sPoliceRadioQueue.Add(SFX_POLICE_RADIO_MESSAGE_NOISE_1);
				m_sPoliceRadioQueue.Add(NO_SAMPLE);
			}
		}
		m_aCrimes[i].type = CRIME_NONE;
	}
	AgeCrimes();
	return TRUE;
}

void
cAudioManager::ReportCrime(eCrimeType type, const CVector &pos)
{
	uint8 lastCrime = 10;
	if (!m_bIsInitialised)
		return;
	if (MusicManager.m_nMusicMode == MUSICMODE_CUTSCENE)
		return;
	if (FindPlayerPed()->m_Wanted.m_nWantedLevel <= 0)
		return;
	if (m_FrameCounter < gMinTimeToNextReport[type])
		return;
	for (uint8 i = 0; i < 10; i++) {
		if (m_aCrimes[i].type != CRIME_NONE) {
			if (m_aCrimes[i].type == type) {
				m_aCrimes[i].position = pos;
				m_aCrimes[i].timer = 0;
				return;
			}
		} else
			lastCrime = i;
	}
	if (lastCrime < 10) {
		m_aCrimes[lastCrime].type = type;
		m_aCrimes[lastCrime].position = pos;
		m_aCrimes[lastCrime].timer = 0;
		gMinTimeToNextReport[type] = m_FrameCounter + 500;
	}
}

void
cAudioManager::PlaySuspectLastSeen(float x, float y, float z)
{
	uint8 j;
	uint32 sampleIndex;
	bool8 processed = FALSE;
	if (!m_bIsInitialised)
		return;
	if (MusicManager.m_nMusicMode == MUSICMODE_CUTSCENE)
		return;
	if (m_sPoliceRadioQueue.GetFreeSpace() <= 9)
		return;
	CVector vec;
	vec = CVector(x, y, z);
	int16 audioZoneId = gpTheZones->FindAudioZone(&vec);
	if (audioZoneId >= 0 && audioZoneId < CTheZones::NUMAUDIOZONES) {
		CZone *zone = &gpTheZones->NavigationZoneArray[(int16)gpTheZones->AudioZoneArray[audioZoneId]];
		for (j = 0; j < CTheZones::NUMAUDIOZONES; j++) {
			if (zone->nameKey == ZoneSfx[j].m_nNameKey) {
				sampleIndex = ZoneSfx[j].m_nSampleIndex;
				break;
			}
		}
		if (j < CTheZones::NUMAUDIOZONES) {
			m_sPoliceRadioQueue.Add(SFX_POLICE_RADIO_MESSAGE_NOISE_1);
			m_sPoliceRadioQueue.Add(SFX_POLICE_RADIO_SUSPECT);
			m_sPoliceRadioQueue.Add(SFX_POLICE_RADIO_LAST_SEEN);
			m_sPoliceRadioQueue.Add(SFX_IN);
			float rangeX = zone->maxx - zone->minx;
			float rangeY = zone->maxy - zone->miny;
			float halfX = zone->minx + 0.5f * rangeX;
			float halfY = zone->miny + 0.5f * rangeY;
			float quarterX = 0.25f * rangeX;
			float quarterY = 0.25f * rangeY;
			if (vec.y > halfY + quarterY) {
				m_sPoliceRadioQueue.Add(SFX_NORTH);
				processed = TRUE;
			} else if (vec.y < halfY - quarterY) {
				m_sPoliceRadioQueue.Add(SFX_SOUTH);
				processed = TRUE;
			}
			if (vec.x > halfX + quarterX)
				m_sPoliceRadioQueue.Add(SFX_EAST);
			else if (vec.x < halfX - quarterX)
				m_sPoliceRadioQueue.Add(SFX_WEST);
			else if (!processed)
				m_sPoliceRadioQueue.Add(SFX_CENTRAL);
			m_sPoliceRadioQueue.Add(sampleIndex);
			m_sPoliceRadioQueue.Add(SFX_POLICE_RADIO_MESSAGE_NOISE_1);
			m_sPoliceRadioQueue.Add(NO_SAMPLE);
			gSpecialSuspectLastSeenReport = TRUE;
		}
	}
}

void
cAudioManager::AgeCrimes()
{
	for (uint8 i = 0; i < 10; i++) {
		if (m_aCrimes[i].type != CRIME_NONE) {
			if (++m_aCrimes[i].timer > 900)
				m_aCrimes[i].type = CRIME_NONE;
		}
	}
}

uint8
cAudioManager::GetMissionScriptPoliceAudioPlayingStatus()
{
	return g_nMissionAudioPlayingStatus;
}
