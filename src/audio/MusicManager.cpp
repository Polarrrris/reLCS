// cMusicManager: radio, ambience, cutscene and front end music
#include "musicmanager.h"
#include "audiomanager.h"
#include "sampman.h"
#include "usertracks.h"
#include "dmaudio.h"
#include "camera.h"
#include "font.h"
#include "hud.h"
#include "pad.h"
#include "text.h"
#include "timer.h"
#include "world.h"
#include "stats.h"
#include "script.h"
#include "ZoneCull.h"
#include "weather.h"
#include "waterlevel.h"
#include "statlines.h"
#include "general.h"

class CGame {
public:
	static int32 currArea;
}; // the full class is in game.h, which clashes with script.h

extern "C" void DelayThread(int32 microseconds); // 37E2B0

cMusicManager MusicManager;
CVector vecRiotPosition(300.7f, -322.0f, 12.0f); // 408C10

int32 gNumRetunePresses = 0; // 3D0790
int32 gRadioStatic = 255; // 3D0794, not used
bool8 g_bAnnouncementReadPosAlready = FALSE; // 3D0798
int32 gWaterAmbienceCounter = 0; // 3D079C, 0 to 75
extern int32 gRetuneCounter; // 3D96E8
extern const int32 aRadioStartPos[]; // 3AC908, ends with 0. Name ours

//! MAYBE: a helper of ours, whether the original had one is not known
inline float
GetRandomFloat()
{
	return CGeneral::GetRandomNumberInRange(0.0f, 1.0f);
}

cMusicManager::cMusicManager()
{
	m_bIsInitialised = FALSE;
	unk_10 = FALSE;
	m_bDisabled = FALSE;
	m_nFrontendTrack = NO_TRACK;
	m_nPlayingTrack = NO_TRACK;
	m_nUpcomingMusicMode = MUSICMODE_DISABLED;
	m_nMusicMode = MUSICMODE_DISABLED;
	m_bSetNextStation = FALSE;
	unk_1 = TRUE;
	for (int32 i = 0; i < NUM_RADIOS; i++)
		aListenTimeArray[i] = 0.0f;
	unk_14 = -1;
	m_nLastTrackServiceTime = 0.0f;
	m_nVolumeLatency = 0;
	m_nCurrentVolume = 0;
	m_nMaxVolume = 0;
	unk_4 = 0;
	m_nAnnouncement = NO_TRACK;
	m_bAnnouncementInProgress = FALSE;
	m_nSavedAnnouncement = NO_TRACK;
	m_bSavedAnnouncementInProgress = FALSE;
	m_nAnnouncementPos = 0;
	unk_38C = 0;
	unk_390 = 0;
	unk_398 = 0;
	unk_39C = FALSE;
}

void
cMusicManager::ResetMusicAfterReload()
{
	m_bRadioSetByScript = FALSE;
	m_nRadioStationScript = 0;
	m_nRadioPosition = -1;
	m_nAnnouncement = NO_TRACK;
	m_bAnnouncementInProgress = FALSE;
	bool wasListened;
	m_bSetNextStation = FALSE;
	m_nSavedAnnouncement = NO_TRACK;
	m_bSavedAnnouncementInProgress = FALSE;
	gNumRetunePresses = 0;
	gRetuneCounter = 0;
	m_nFrontendTrack = NO_TRACK;
	m_nPlayingTrack = NO_TRACK;
	m_FrontendLoopFlag = FALSE;
	m_bTrackChangeStarted = FALSE;
	m_nNextTrack = NO_TRACK;
	m_nNextLoopFlag = FALSE;
	m_bVerifyNextTrackStartedToPlay = FALSE;
	m_bGameplayAllowsRadio = FALSE;
	m_bRadioStreamReady = FALSE;
	nFramesSinceCutsceneEnded = -1;
	float afRadioTime[NUM_RADIOS];
	m_bUserResumedGame = FALSE;
	m_bMusicModeChangeStarted = FALSE;
	m_bEarlyFrontendTrack = FALSE;
	m_nVolumeLatency = 0;
	m_nCurrentVolume = 0;
	m_nMaxVolume = 0;
	uint32 startPos = aRadioStartPos[++unk_38C];
	if (startPos == 0)
		unk_38C = 0;
	for (int32 i = 0; i < NUM_RADIOS; i++) {
		uint32 random = CGeneral::GetRandomNumberInRange(0, 0xFFFF) << 10;
		uint32 pos = m_aTracks[i].m_nLength * GetRandomFloat();
		pos += m_aTracks[i].m_nPosition + AudioManager.m_anRandomTable[i % 5] + random + startPos;
		pos %= m_aTracks[i].m_nLength;
		if (pos > m_aTracks[i].m_nLength) {
			debug("Radio Track %d saved position is %d, Length is only %d\n", i, pos, m_aTracks[i].m_nLength);
			pos %= m_aTracks[i].m_nLength;
		}
		DebugPrintf("radioStartPos = %d\n", pos);
		m_aTracks[i].m_nPosition = pos;
		m_aTracks[i].m_nLastPosCheckTimer = 0;
	}
	int32 i;
	wasListened = false;
	for (i = 0; i < NUM_RADIOS; i++) {
		afRadioTime[i] = CStats::GetFavoriteRadioStationList(i);
		if (!wasListened && afRadioTime[i] != 0.0f)
			wasListened = true;
	}
	if (wasListened)
		for (i = 0; i < NUM_RADIOS; i++)
			aListenTimeArray[i] = afRadioTime[i];
}

uint8
cMusicManager::Initialise()
{
	if (!m_bIsInitialised) {
		base::Random();
		cMusicStreamer::Init();
		for (uint8 i = 0; i < TOTAL_STREAMED_SOUNDS; i++) {
			bool8 isRadio = i < NUM_RADIOS;
			uint32 random = CGeneral::GetRandomNumberInRange(0, 0xFFFF) << 10;
			if (isRadio)
				m_aTracks[i].m_nLength = SampleManager.GetStreamedFileLength(i);
			else
				m_aTracks[i].m_nLength = 100;
			if (isRadio)
				m_aTracks[i].m_nPosition = AudioManager.m_anRandomTable[i % 5] * random % m_aTracks[i].m_nLength;
			//! FAKE: the same calculation a second time
			else if (i < 25)
				m_aTracks[i].m_nPosition = AudioManager.m_anRandomTable[i % 5] * random % m_aTracks[i].m_nLength;
			else
				m_aTracks[i].m_nPosition = 0;
			m_aTracks[i].m_nLastPosCheckTimer = 0;
		}
		m_bResetTimers = FALSE;
		m_nResetTime = 0;
		m_bRadioSetByScript = FALSE;
		m_nRadioStationScript = 0;
		m_nRadioPosition = -1;
		m_nRadioInCar = NO_TRACK;
		gNumRetunePresses = 0;
		gRetuneCounter = 0;
		m_nFrontendTrack = NO_TRACK;
		m_nPlayingTrack = NO_TRACK;
		m_nUpcomingMusicMode = MUSICMODE_DISABLED;
		m_nMusicMode = MUSICMODE_DISABLED;
		m_bIsInitialised = TRUE;
		m_FrontendLoopFlag = FALSE;
		m_bTrackChangeStarted = FALSE;
		m_nNextLoopFlag = FALSE;
		m_bVerifyNextTrackStartedToPlay = FALSE;
		m_bGameplayAllowsRadio = FALSE;
		m_bRadioStreamReady = FALSE;
		m_bUserResumedGame = FALSE;
		m_nNextTrack = NO_TRACK;
		m_bMusicModeChangeStarted = FALSE;
		m_bEarlyFrontendTrack = FALSE;
		m_nVolumeLatency = 0;
		nFramesSinceCutsceneEnded = -1;
		m_nMusicModeToBeSet = MUSICMODE_DISABLED;
		m_nCurrentVolume = 0;
		m_nMaxVolume = 0;
	}
	return m_bIsInitialised;
}

void
cMusicManager::Terminate()
{
	if (m_bIsInitialised) {
		if (cMusicStreamer::IsFilePlaying())
			cMusicStreamer::StopPlayFile(false);
		m_bIsInitialised = FALSE;
	}
}

void
cMusicManager::SetRadioChannelByScript(uint8 station, int32 pos)
{
	if (m_bIsInitialised) {
		if (station < NO_TRACK) {
			m_bRadioSetByScript = TRUE;
			m_nRadioStationScript = station;
			if (pos != -1)
				m_nRadioPosition = pos % m_aTracks[station].m_nLength;
			else
				m_nRadioPosition = pos;
		}
	}
}

uint8
cMusicManager::GetRadioInCar()
{
	if (m_bIsInitialised) {
		if (PlayerInCar()) {
			CVehicle *veh = AudioManager.FindVehicleOfPlayer();
			if (veh) {
				if (UsesNoRadio(veh) || UsesPoliceRadio(veh)) {
					if (m_nRadioInCar != NO_TRACK)
						return m_nRadioInCar;
					return 23;
				}
				if (cUserTracks::Instance()->IsActive())
					return STREAMED_SOUND_CUSTOM_TRACK;
				return veh->m_nRadioStation;
			}
			if (m_nRadioInCar != NO_TRACK)
				return m_nRadioInCar;
			return RADIO_OFF;
		}
		if (m_nRadioInCar != NO_TRACK)
			return m_nRadioInCar;
		return RADIO_OFF;
	}
	return 0;
}

bool
cMusicManager::IsChannelPlaying(uint8 station)
{
	if (cMusicStreamer::IsFilePlaying())
		if (m_nPlayingTrack == station)
			return true;
	return false;
}

void
cMusicManager::SetRadioInCar(uint32 station)
{
	if (m_bIsInitialised) {
		if (PlayerInCar()) {
			CVehicle *veh = AudioManager.FindVehicleOfPlayer();
			if (veh) {
				if (UsesNoRadio(veh) || UsesPoliceRadio(veh))
					m_nRadioInCar = station;
				else
					veh->m_nRadioStation = station;
			}
		} else
			m_nRadioInCar = station;
	}
}

void
cMusicManager::ChangeMusicMode(uint8 mode)
{
	if (!m_bIsInitialised)
		return;
	switch (mode) {
	case MUSICMODE_FRONTEND:
		m_nUpcomingMusicMode = MUSICMODE_FRONTEND;
		if (!m_bSavedAnnouncementInProgress) {
			m_bSavedAnnouncementInProgress = m_bAnnouncementInProgress;
			m_nSavedAnnouncement = m_nAnnouncement;
		}
		unk_10 = TRUE;
		break;
	case MUSICMODE_GAME:
		m_nUpcomingMusicMode = MUSICMODE_GAME;
		m_bAnnouncementInProgress = m_bSavedAnnouncementInProgress;
		m_nAnnouncement = m_nSavedAnnouncement;
		unk_10 = FALSE;
		break;
	case MUSICMODE_CUTSCENE:
		m_nUpcomingMusicMode = MUSICMODE_CUTSCENE;
		if (cMusicStreamer::IsFilePlaying()) {
			if (m_nPlayingTrack != NO_TRACK) {
				RecordRadioStats();
				m_aTracks[m_nPlayingTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
				m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
			}
		}
		while (cMusicStreamer::IsFilePlaying()) {
			cMusicStreamer::StopPlayFile(false);
			DelayThread(1000);
		}
		m_nMusicMode = m_nUpcomingMusicMode;
		m_bMusicModeChangeStarted = FALSE;
		m_bTrackChangeStarted = FALSE;
		m_nNextTrack = NO_TRACK;
		m_nNextLoopFlag = FALSE;
		m_bVerifyNextTrackStartedToPlay = FALSE;
		m_nPlayingTrack = NO_TRACK;
		m_nFrontendTrack = NO_TRACK;
		m_bAnnouncementInProgress = FALSE;
		m_nAnnouncement = NO_TRACK;
		g_bAnnouncementReadPosAlready = FALSE;
		break;
	case MUSICMODE_DISABLE: m_nUpcomingMusicMode = MUSICMODE_DISABLED; break;
	default: return;
	}
}

int32
cMusicManager::SaveAnnouncementsWhenMissionPassedPlayed()
{
	if (m_bAnnouncementInProgress) {
		m_bAnnouncementInProgress = FALSE;
		m_nAnnouncementPos = 1;
	}
	PC_ONLY(return 0;) // nobody looks at it
}

void
cMusicManager::ResetTimers(uint32 time)
{
	m_nResetTime = time;
	m_bResetTimers = TRUE;
}
// Empty: the only call (cUserTracks::Reset, 183b80) goes to 167df0; the store at 167de8 in front of it is never reached
void
cMusicManager::OnMemstickChange(bool state)
{
}

void
cMusicManager::FixRequestedTrack()
{
	if (m_nFrontendTrack == STREAMED_SOUND_CUSTOM_TRACK) {
		CVehicle *veh = AudioManager.FindVehicleOfPlayer();
		m_nFrontendTrack = veh ? veh->m_nRadioStation : STREAMED_SOUND_WATER_AMBIENT;
		if (m_nFrontendTrack == STREAMED_SOUND_CUSTOM_TRACK) {
			m_nFrontendTrack = CMenuManager::m_PrefsRadioStation;
			if (veh)
				veh->m_nRadioStation = m_nFrontendTrack;
			if (m_nFrontendTrack == STREAMED_SOUND_CUSTOM_TRACK) {
				m_nFrontendTrack = 0;
				if (veh)
					veh->m_nRadioStation = 0;
			}
		}
	}
}

void
cMusicManager::Service()
{
	if (m_bResetTimers) {
		m_bResetTimers = FALSE;
		m_nLastTrackServiceTime = m_nResetTime;
	}
	static bool8 bRadioStatsRecorded = FALSE; // 3D07A0
	if (m_bIsInitialised && !m_bDisabled) {
		if (!m_bMusicModeChangeStarted)
			m_nMusicModeToBeSet = m_nUpcomingMusicMode;
		if (m_nMusicModeToBeSet != m_nMusicMode) {
			m_bMusicModeChangeStarted = TRUE;
			if (!m_bUserResumedGame && !AudioManager.m_bIsPaused && AudioManager.m_bWasPaused)
				m_bUserResumedGame = TRUE;
			if (AudioManager.m_FrameCounter % 4 == 0) {
				gNumRetunePresses = 0;
				gRetuneCounter = 0;
				m_bSetNextStation = FALSE;
				if (cMusicStreamer::IsFilePlaying()) {
					if (m_nPlayingTrack != NO_TRACK && !bRadioStatsRecorded) {
						RecordRadioStats();
						m_aTracks[m_nPlayingTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
						m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
						bRadioStatsRecorded = TRUE;
					}
					cMusicStreamer::StopPlayFile(false);
				} else {
					bRadioStatsRecorded = FALSE;
					m_nMusicMode = m_nMusicModeToBeSet;
					m_bMusicModeChangeStarted = FALSE;
					m_bTrackChangeStarted = FALSE;
					m_nNextTrack = NO_TRACK;
					m_nNextLoopFlag = FALSE;
					m_bVerifyNextTrackStartedToPlay = FALSE;
					m_nPlayingTrack = NO_TRACK;
					if (!m_bEarlyFrontendTrack)
						m_nFrontendTrack = NO_TRACK;
					else
						m_bEarlyFrontendTrack = FALSE;
				}
			}
		} else if (AudioManager.m_bIsPaused && !AudioManager.m_bWasPaused && m_nMusicMode == MUSICMODE_FRONTEND)
			m_nMusicMode = MUSICMODE_DISABLED;
		else {
			switch (m_nMusicMode) {
			case MUSICMODE_FRONTEND: ServiceFrontEndMode(); break;
			case MUSICMODE_GAME: ServiceGameMode(); break;
			case MUSICMODE_CUTSCENE: cMusicStreamer::SetVolumeAndPan(MAX_VOLUME, 63, 30, TRUE); break;
			default: DebugPrintf("not a valid audio mode??"); break;
			}
		}
	}
}

void
cMusicManager::ServiceFrontEndMode()
{
	static bool8 bRadioStatsRecorded = FALSE; // 3D07A1
	if (m_bAnnouncementInProgress) {
		cMusicStreamer::StopPlayFile(false);
		m_nAnnouncementPos = SampleManager.GetStreamedFilePosition();
		if (cMusicStreamer::IsFilePlaying()) {
			UpdateTrackTimers();
			return;
		}
		g_bAnnouncementReadPosAlready = FALSE;
		m_nAnnouncement = NO_TRACK;
		m_bAnnouncementInProgress = FALSE;
		m_nNextTrack = NO_TRACK;
		m_nFrontendTrack = NO_TRACK;
		m_nPlayingTrack = NO_TRACK;
	} else if (m_nAnnouncementPos != 0) {
		g_bAnnouncementReadPosAlready = FALSE;
		m_nAnnouncement = NO_TRACK;
		m_bAnnouncementInProgress = FALSE;
	}
	if (AudioManager.m_FrameCounter % 4 != 0)
		return;
	if (!m_bTrackChangeStarted && !m_bVerifyNextTrackStartedToPlay) {
		m_nNextTrack = m_nFrontendTrack;
		m_nNextLoopFlag = m_FrontendLoopFlag;
	}
	if (m_nNextTrack != m_nPlayingTrack) {
		m_bTrackChangeStarted = TRUE;
		if (!m_bVerifyNextTrackStartedToPlay && cMusicStreamer::IsFilePlaying()) {
			if (m_nPlayingTrack != NO_TRACK && !bRadioStatsRecorded) {
				//! GUESS: the original has the size of an element in a register before the call; how it was written is
				//! not known
				uint32 *position = &m_aTracks->m_nPosition;
				int32 size = sizeof(tStreamedSample);
				uint32 pos = SampleManager.GetStreamedFilePosition();
				*(uint32 *)((uint8 *)position + m_nPlayingTrack * size) = pos;
				m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
				RecordRadioStats();
				bRadioStatsRecorded = TRUE;
			}
			cMusicStreamer::SetVolumeAndPan(0, 63, 30, FALSE);
			cMusicStreamer::StopPlayFile(false);
		} else {
			bRadioStatsRecorded = FALSE;
			if (cMusicStreamer::IsFilePlaying() || m_nNextTrack == NO_TRACK) {
				m_bTrackChangeStarted = FALSE;
				m_bVerifyNextTrackStartedToPlay = FALSE;
				m_nPlayingTrack = m_nNextTrack;
			} else {
				uint32 trackStartPos = m_nNextTrack < STREAMED_SOUND_RADIO_POLICE ? GetTrackStartPos(m_nNextTrack) : 0;
				if (m_nNextTrack != NO_TRACK) {
					SampleManager.SetStreamedFileLoopFlag(m_nNextLoopFlag != FALSE);
					cMusicStreamer::PlayFile(unk_4, m_nNextTrack, trackStartPos, false, 1);
					m_nVolumeLatency = 3;
					bool effect = FALSE;
					if (m_nNextTrack == STREAMED_SOUND_64) {
						m_nCurrentVolume = 100;
						effect = TRUE;
					} else
						m_nCurrentVolume = 0;
					m_nMaxVolume = 100;
					cMusicStreamer::SetVolumeAndPan(m_nCurrentVolume, 63, 30, effect);
					SetStartListenTime(m_nNextTrack);
					m_bVerifyNextTrackStartedToPlay = TRUE;
				}
			}
		}
	} else {
		if (!cMusicStreamer::IsFilePlaying()) {
			switch (m_nPlayingTrack) {
			case STREAMED_SOUND_64:
				if (!AudioManager.m_bIsPaused) {
					ChangeMusicMode(MUSICMODE_GAME);
					if (unk_394)
						cUserTracks::Instance()->SetActive(true);
					unk_394 = FALSE;
				}
				break;
			case 0:
			case 1:
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
			case 9:
			case STREAMED_SOUND_MISSION_COMPLETED:
				m_aTracks[m_nPlayingTrack].m_nPosition = 0;
				m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
				cMusicStreamer::PlayFile(unk_4, m_nPlayingTrack, 0, false, 1);
				DebugPrintf("RESTARTING TRACK \n");
				break;
			case STREAMED_SOUND_CUSTOM_TRACK:
				unk_4 = 1;
				cMusicStreamer::PlayFile(unk_4, m_nPlayingTrack, 0, false, 1);
				DebugPrintf("RESTARTING CUSTOM TRACK \n");
				break;
			}
		} else {
			if (m_nVolumeLatency > 0)
				m_nVolumeLatency--;
			else {
				if (m_nCurrentVolume < m_nMaxVolume)
					m_nCurrentVolume = MinV<int32>(m_nMaxVolume, m_nCurrentVolume + 6);
				cMusicStreamer::SetVolumeAndPan(m_nCurrentVolume, 63, 30, m_nPlayingTrack == STREAMED_SOUND_64);
			}
		}
	}
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
PlayFrontEnd(uint16 sound)
{
	AudioManager.PlayOneShot(AudioManager.m_nFrontEndEntity, sound, 0.0f);
}

void
cMusicManager::ServiceGameMode()
{
	static uint32 nLastStaticTime = 0; // 3D07A4
	unk_39C = FALSE;
	CPed *ped = FindPlayerPed();
	CVehicle *vehicle = AudioManager.FindVehicleOfPlayer();
	m_bRadioStreamReady = m_bGameplayAllowsRadio;
	m_bGameplayAllowsRadio = FALSE;
	switch (CGame::currArea) {
	case 1:
	case 4:
	case 5:
	case 14:
	case 15:
	case 16:
	case 17: m_bGameplayAllowsRadio = FALSE; break;
	default:
		if (SampleManager.m_nMusicVolume == 0)
			m_bGameplayAllowsRadio = FALSE;
		else if (PlayerInCar())
			m_bGameplayAllowsRadio = TRUE;
		break;
	}
	bool8 jumped = FALSE;
	if (m_bGameplayAllowsRadio) {
		if (ped && ped->m_nPedState != PED_DIE && ped->m_nPedState != PED_DEAD) {
			if (vehicle && vehicle->m_modelIndex == MI_FIRETRUCK)
				jumped = CPad::GetPad(0)->GetCarGunFired() != 0;
			if ((CPad::GetPad(0)->ChangeStationUpJustDown() || CPad::GetPad(0)->ChangeStationDownJustDown()) &&
				!jumped && vehicle && !UsesNoRadio(vehicle) && !UsesPoliceRadio(vehicle)) {
				gRetuneCounter = 9;
				if (CPad::GetPad(0)->ChangeStationUpJustDown()) {
					gNumRetunePresses++;
					if (m_nPlayingTrack == STREAMED_SOUND_CUSTOM_TRACK) {
						cUserTracks::Instance()->NextTrack();
						unk_4 = 1;
					}
				} else {
					gNumRetunePresses += 10;
					if (m_nPlayingTrack == STREAMED_SOUND_CUSTOM_TRACK) {
						cUserTracks::Instance()->PreviousTrack();
						unk_4 = 1;
					}
				}
				if ((uint32)gNumRetunePresses >= NUM_RADIOS + 1)
					gNumRetunePresses -= NUM_RADIOS + 1;
			}
		}
	} else {
		nFramesSinceCutsceneEnded = -1;
		gNumRetunePresses = 0;
		gRetuneCounter = 0;
		m_bSetNextStation = FALSE;
		if (m_bAnnouncementInProgress) {
			m_bSavedAnnouncementInProgress = m_bAnnouncementInProgress;
			m_nSavedAnnouncement = m_nAnnouncement;
			if (!m_bUserResumedGame)
				m_nAnnouncementPos = SampleManager.GetStreamedFilePosition();
			m_aTracks[m_nAnnouncement].m_nPosition = m_nAnnouncementPos;
			m_aTracks[m_nAnnouncement].m_nLastPosCheckTimer = 0;
		}
	}
	if (m_bUserResumedGame) {
		m_bRadioStreamReady = FALSE;
		m_bUserResumedGame = FALSE;
	}
	if (m_nPlayingTrack == NO_TRACK && m_nFrontendTrack == NO_TRACK)
		m_bRadioStreamReady = FALSE;
	uint32 announcementPos = 0;
	if (m_bSavedAnnouncementInProgress && PlayerInCar()) {
		m_bRadioStreamReady = TRUE;
		m_bSavedAnnouncementInProgress = FALSE;
		m_bAnnouncementInProgress = FALSE;
		m_nAnnouncement = m_nSavedAnnouncement;
		announcementPos = m_nAnnouncementPos;
	}
	if (m_bGameplayAllowsRadio) {
		if (m_bRadioStreamReady) {
			if (m_nAnnouncement < TOTAL_STREAMED_SOUNDS) {
				bool8 ready = TRUE;
				if (!m_bAnnouncementInProgress && m_nFrontendTrack != m_nPlayingTrack)
					ready = FALSE;
				if (ready && ServiceAnnouncement(announcementPos)) {
					if (m_bAnnouncementInProgress) {
						m_bSetNextStation = FALSE;
						gNumRetunePresses = 0;
						gRetuneCounter = 0;
						UpdateTrackTimers();
						return;
					}
					if (m_nAnnouncement == NO_TRACK) {
						m_nNextTrack = NO_TRACK;
						m_nFrontendTrack = GetCarTuning();
						m_bSetNextStation = FALSE;
						gNumRetunePresses = 0;
						gRetuneCounter = 0;
					}
				}
			}
			if (m_bRadioSetByScript) {
				if (UsesNoRadio(vehicle))
					m_nFrontendTrack = RADIO_OFF;
				else if (UsesPoliceRadio(vehicle))
					m_nFrontendTrack = STREAMED_SOUND_RADIO_POLICE;
				else {
					m_nFrontendTrack = m_nRadioStationScript;
					vehicle->m_nRadioStation = m_nRadioStationScript;
				}
				if (m_nRadioPosition != -1) {
					m_aTracks[m_nFrontendTrack].m_nPosition = m_nRadioPosition;
					m_aTracks[m_nFrontendTrack].m_nLastPosCheckTimer = 0;
				}
				gNumRetunePresses = 0;
				gRetuneCounter = 0;
				m_bSetNextStation = FALSE;
				m_bRadioSetByScript = FALSE;
			} else {
				if (gNumRetunePresses != 0) {
					gRetuneCounter--;
					if (gRetuneCounter == 0) {
						m_bSetNextStation = TRUE;
						gRetuneCounter = 0;
					}
				} else if (gRetuneCounter != 0)
					gRetuneCounter--;
				if (gRetuneCounter != 0)
					if (m_nPlayingTrack != STREAMED_SOUND_CUSTOM_TRACK)
						if (!cUserTracks::Instance()->IsActive()) {
							uint32 station = vehicle->m_nRadioStation + gNumRetunePresses;
							while (station >= NUM_RADIOS + 1)
								station -= NUM_RADIOS + 1;
							if (station == RADIO_OFF) {
								if (gRetuneCounter == 8)
									unk_1 = TRUE;
							} else {
								if (unk_1)
									unk_1 = FALSE;
								if (CTimer::GetTimeInMilliseconds() > nLastStaticTime + 100) {
									PlayFrontEnd(SOUND_RADIO_CHANGE);
									nLastStaticTime = CTimer::GetTimeInMilliseconds();
								}
								AudioManager.DoPoliceRadioCrackle();
							}
						}
				if (m_bSetNextStation) {
					int32 oldTrack = m_nFrontendTrack;
					m_nFrontendTrack = GetNextCarTuning();
					if (oldTrack != m_nFrontendTrack && (oldTrack == RADIO_OFF || m_nFrontendTrack == RADIO_OFF))
						PlayFrontEnd(SOUND_FRONTEND_RADIO_TURN_ON);
					gRetuneCounter = 0;
					gNumRetunePresses = 0;
				}
			}
			if (m_nFrontendTrack >= STREAMED_SOUND_CITY_AMBIENT && m_nFrontendTrack <= 22)
				SetUpCorrectAmbienceTrack();
			if (!unk_39C)
				ServiceTrack(vehicle, ped);
			if (m_bSetNextStation)
				m_bSetNextStation = FALSE;
		} else {
			if (vehicle) {
				if (m_bRadioSetByScript) {
					if (UsesNoRadio(vehicle))
						m_nFrontendTrack = RADIO_OFF;
					else if (UsesPoliceRadio(vehicle))
						m_nFrontendTrack = STREAMED_SOUND_RADIO_POLICE;
					else {
						m_nFrontendTrack = m_nRadioStationScript;
						vehicle->m_nRadioStation = m_nRadioStationScript;
					}
					if (m_nRadioPosition != -1) {
						m_aTracks[m_nFrontendTrack].m_nPosition = m_nRadioPosition;
						m_aTracks[m_nFrontendTrack].m_nLastPosCheckTimer = 0;
					}
					m_bRadioSetByScript = FALSE;
				} else
					m_nFrontendTrack = GetCarTuning();
			} else
				m_nFrontendTrack = 8;
		}
	} else {
		if (m_bAnnouncementInProgress) {
			cMusicStreamer::StopPlayFile(false);
			if (cMusicStreamer::IsFilePlaying()) {
				UpdateTrackTimers();
				return;
			}
			g_bAnnouncementReadPosAlready = FALSE;
			m_nAnnouncement = NO_TRACK;
			m_bAnnouncementInProgress = FALSE;
			m_nNextTrack = NO_TRACK;
			m_nFrontendTrack = NO_TRACK;
			m_nPlayingTrack = NO_TRACK;
		}
		SetUpCorrectAmbienceTrack();
		if (!unk_39C)
			ServiceTrack(nil, ped);
	}
	UpdateTrackTimers();
	if (m_nAnnouncementPos != 0) {
		m_nAnnouncementPos = ((m_aTracks[m_nSavedAnnouncement].m_nLastPosCheckTimer << 11) +
								 m_aTracks[m_nSavedAnnouncement].m_nPosition) >>
			11 << 11;
		if (m_nAnnouncementPos >= m_aTracks[m_nSavedAnnouncement].m_nLength) {
			m_bAnnouncementInProgress = FALSE;
			m_nAnnouncementPos = 0;
			m_nAnnouncement = NO_TRACK;
			m_bSavedAnnouncementInProgress = FALSE;
			m_nSavedAnnouncement = NO_TRACK;
		}
	}
	unk_390 = 0;
}

void
cMusicManager::SetUpCorrectAmbienceTrack()
{
	switch (CGame::currArea) {
	case 0:
	case 13:
		if (CTheScripts::RiotIntensity != 0 &&
			(TheCamera.GetPosition() - vecRiotPosition).MagnitudeSqr() < 65.0f * 65.0f) {
			m_nFrontendTrack = 21;
			break;
		}
		if (CWaterLevel::NearWater() == 75) {
			if (gWaterAmbienceCounter > 0)
				gWaterAmbienceCounter--;
		} else if (gWaterAmbienceCounter < 75)
			gWaterAmbienceCounter++;
		if (CWaterLevel::NearWater() <= 0) {
			if (gWaterAmbienceCounter == 0)
				goto water;
			if ((CWeather::OldWeatherType == WEATHER_HURRICANE || CWeather::NewWeatherType == WEATHER_HURRICANE) &&
				CWeather::Wind > 1.0f)
				m_nFrontendTrack = STREAMED_SOUND_HAVANA_CITY_AMBIENT;
			else
				m_nFrontendTrack = STREAMED_SOUND_CITY_AMBIENT;
		} else if (gWaterAmbienceCounter == 0) {
		water:
			if (CCullZones::bAtBeachForAudio) {
				if ((CWeather::OldWeatherType == WEATHER_HURRICANE || CWeather::NewWeatherType == WEATHER_HURRICANE) &&
					CWeather::Wind > 1.0f)
					m_nFrontendTrack = STREAMED_SOUND_HAVANA_BEACH_AMBIENT;
				else
					m_nFrontendTrack = STREAMED_SOUND_WATER_AMBIENT;
			} else if ((CWeather::OldWeatherType == WEATHER_HURRICANE ||
						   CWeather::NewWeatherType == WEATHER_HURRICANE) &&
				CWeather::Wind > 1.0f)
				m_nFrontendTrack = STREAMED_SOUND_HAVANA_WATER_AMBIENT;
			else
				m_nFrontendTrack = STREAMED_SOUND_WATER_AMBIENT;
		} else if (m_nPlayingTrack != STREAMED_SOUND_CITY_AMBIENT && m_nPlayingTrack != STREAMED_SOUND_WATER_AMBIENT) {
			if (CWaterLevel::mbIncrementedRecentlyRenderedWavySector)
				m_nFrontendTrack = STREAMED_SOUND_WATER_AMBIENT;
			else
				m_nFrontendTrack = STREAMED_SOUND_CITY_AMBIENT;
		}
		break;
	case 5: m_nFrontendTrack = STREAMED_SOUND_STRIPCLUB_AMBIENT; break;
	case 4: m_nFrontendTrack = 16; break;
	case 14:
	case 15:
	case 16: m_nFrontendTrack = 20; break;
	case 1:
	case 2: m_nFrontendTrack = 19; break;
	case 17: m_nFrontendTrack = STREAMED_SOUND_MALIBU_AMBIENT; break;
	case 3: m_nFrontendTrack = 12; break;
	case 6:
	case 7:
	case 8:
	case 9:
	case 10:
	case 11:
	case 12:
	default: m_nFrontendTrack = 22; break;
	}
}

float
GetHeightScale()
{
	float z = TheCamera.GetPosition().z;
	if (z <= 20.0f)
		return 1.0f;
	if (z >= 90.0f)
		return 0.0f;
	return 1.0f - (z - 20.0f) / 70.0f;
}

void
cMusicManager::ComputeAmbienceVol(uint8 reset, uint8 &outVolume)
{
	static float fVol = 0.0f; // 3D07A8
	float fHeightScale = GetHeightScale();
	if (CTheScripts::RiotIntensity > 0) {
		CVector unused, pos = TheCamera.GetPosition(); // the original keeps a slot of 16 bytes that it never writes
		CVector dist = pos - vecRiotPosition;
		float distSq = dist.MagnitudeSqr();
		if (distSq < 100.0f * 100.0f) {
			float vol;
			if (distSq < 65.0f * 65.0f) {
				if (distSq < 20.0f * 20.0f)
					outVolume = (uint8)(fHeightScale * 127.0f) * CTheScripts::RiotIntensity / 127;
				else {
					distSq = Sqrt(distSq);
					vol = (distSq - 20.0f) / 45.0f;
					vol = 1.0f - vol;
					float volume = vol * 127.0f;
					outVolume = (uint8)(fHeightScale * volume) * CTheScripts::RiotIntensity / 127;
				}
			} else {
				distSq = Sqrt(distSq);
				vol = distSq - 65.0f;
				vol /= 35.0f;
				float volume = vol * 127.0f;
				outVolume = fHeightScale * volume;
			}
			return;
		}
	}
	if (reset)
		fVol = 0.0f;
	else if (fVol < 110.0f) {
		if (m_nPlayingTrack >= STREAMED_SOUND_HAVANA_CITY_AMBIENT &&
			m_nPlayingTrack <= STREAMED_SOUND_HAVANA_BEACH_AMBIENT)
			fVol += 20.0f;
		else
			fVol += 110.0f / 60.0f;
		if (fVol > 110.0f)
			fVol = 110.0f;
	}
	float vol;
	if (m_nFrontendTrack == STREAMED_SOUND_WATER_AMBIENT) {
		vol = CWaterLevel::NearWater() / 75.0f;
		outVolume = vol * 110.0f;
		if (CGame::currArea == 2)
			outVolume >>= 2;
	} else if (m_nFrontendTrack == STREAMED_SOUND_CITY_AMBIENT) {
		vol = gWaterAmbienceCounter / 75.0f;
		outVolume = vol * 110.0f;
		if (CGame::currArea == 2)
			outVolume >>= 2;
	} else if (m_nFrontendTrack == 19) {
		outVolume = (uint8)(fVol * fHeightScale) * 0.3f;
	} else
		outVolume = fVol * fHeightScale;
}

bool
cMusicManager::ServiceAnnouncement(uint32 pos)
{
	if (m_bAnnouncementInProgress) {
		if (!cMusicStreamer::IsFilePlaying()) {
			if (m_nPlayingTrack != NO_TRACK) {
				m_bAnnouncementInProgress = FALSE;
				m_nAnnouncement = NO_TRACK;
				m_nAnnouncementPos = 0;
				m_bSavedAnnouncementInProgress = FALSE;
				m_nPlayingTrack = NO_TRACK;
				m_nSavedAnnouncement = NO_TRACK;
				cMusicStreamer::SetVolumeAndPan(MAX_VOLUME, 63, 30, FALSE);
			}
		} else {
			m_nPlayingTrack = m_nNextTrack;
			if (AudioManager.ShouldDuckMissionAudio(0) || AudioManager.ShouldDuckMissionAudio(1))
				cMusicStreamer::SetVolumeAndPan(31, 63, 30, FALSE);
			else
				cMusicStreamer::SetVolumeAndPan(MAX_VOLUME, 63, 30, FALSE);
		}
	} else if (cMusicStreamer::IsFilePlaying()) {
		if (m_nPlayingTrack != NO_TRACK && !g_bAnnouncementReadPosAlready) {
			RecordRadioStats();
			m_aTracks[m_nPlayingTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
			m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
			g_bAnnouncementReadPosAlready = TRUE;
		}
		cMusicStreamer::StopPlayFile(false);
		unk_39C = TRUE;
	} else {
		g_bAnnouncementReadPosAlready = FALSE;
		m_nNextTrack = m_nAnnouncement;
		m_nPlayingTrack = NO_TRACK;
		SampleManager.SetStreamedFileLoopFlag(FALSE);
		if (m_nAnnouncementPos != 0) {
			pos = m_nAnnouncementPos;
			m_nAnnouncementPos = 0;
		}
		cMusicStreamer::PlayFile(unk_4, m_nNextTrack, pos, false, 1);
		cMusicStreamer::SetVolumeAndPan(MAX_VOLUME, 63, 30, FALSE);
		m_bAnnouncementInProgress = TRUE;
	}
	return true;
}

void
cMusicManager::ServiceTrack(CVehicle *veh, CPed *ped)
{
	static bool8 bRadioStatsRecorded = FALSE; // 3D07AC
	static bool8 bRadioStatsRecorded2 = FALSE; // 3D07AD
	uint8 volume;
	if (!m_bTrackChangeStarted)
		m_nNextTrack = m_nFrontendTrack;
	if (gRetuneCounter != 0 || m_bSetNextStation) {
		if (cMusicStreamer::IsFilePlaying()) {
			if (m_nPlayingTrack != NO_TRACK && !bRadioStatsRecorded) {
				m_aTracks[m_nPlayingTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
				m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
				RecordRadioStats();
				bRadioStatsRecorded = TRUE;
			}
			cMusicStreamer::SetVolumeAndPan(0, 63, 30, FALSE);
			cMusicStreamer::StopPlayFile(false);
		}
		return;
	}
	if (bRadioStatsRecorded) {
		bRadioStatsRecorded = FALSE;
		m_nPlayingTrack = NO_TRACK;
	}
	if (m_nNextTrack != m_nPlayingTrack) {
		m_bTrackChangeStarted = TRUE;
		cMusicStreamer::SetVolumeAndPan(0, 63, 30, FALSE);
		if (AudioManager.m_FrameCounter & 1)
			return;
		if (!m_bVerifyNextTrackStartedToPlay && cMusicStreamer::IsFilePlaying()) {
			if (m_nPlayingTrack != NO_TRACK) {
				if (!bRadioStatsRecorded2) {
					m_aTracks[m_nPlayingTrack].m_nPosition = SampleManager.GetStreamedFilePosition();
					m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
					bRadioStatsRecorded2 = TRUE;
					RecordRadioStats();
					if (m_nPlayingTrack >= STREAMED_SOUND_HAVANA_CITY_AMBIENT &&
						m_nPlayingTrack <= STREAMED_SOUND_HAVANA_BEACH_AMBIENT &&
						(uint32)((uint8)m_nNextTrack - STREAMED_SOUND_HAVANA_CITY_AMBIENT) < 3)
						PlayFrontEnd(SOUND_FRONTEND_HURRICANE);
				}
			} else
				debug("m_nPlayingTrack == NO_TRACK, yet track playing - tidying up\n");
			cMusicStreamer::SetVolumeAndPan(0, 63, 30, FALSE);
			if (cMusicStreamer::IsFilePlaying())
				cMusicStreamer::StopPlayFile(false);
		} else {
			bRadioStatsRecorded2 = FALSE;
			if (cMusicStreamer::IsFilePlaying()) {
				m_nPlayingTrack = m_nNextTrack;
				m_bVerifyNextTrackStartedToPlay = FALSE;
				m_bTrackChangeStarted = FALSE;
				if (veh) {
					if (veh->m_nRadioStation >= STREAMED_SOUND_CITY_AMBIENT && veh->m_nRadioStation <= 22)
						veh->m_nRadioStation = RADIO_OFF;
					else
						veh->m_nRadioStation = m_nPlayingTrack;
				}
			} else {
				uint32 pos = GetTrackStartPos(m_nNextTrack);
				if (m_nNextTrack != NO_TRACK) {
					SampleManager.SetStreamedFileLoopFlag(TRUE);
					cMusicStreamer::PlayFile(unk_4, m_nNextTrack, pos, false, 1);
					if (m_nFrontendTrack >= STREAMED_SOUND_CITY_AMBIENT && m_nFrontendTrack <= 22) {
						ComputeAmbienceVol(TRUE, volume);
						cMusicStreamer::SetVolumeAndPan(volume, 63, 30, TRUE);
					} else {
						m_nMaxVolume = MAX_VOLUME;
						m_nVolumeLatency = 0;
						m_nCurrentVolume = 0;
						cMusicStreamer::SetVolumeAndPan(0, 63, 30, FALSE);
					}
					SetStartListenTime(m_nNextTrack);
					m_bVerifyNextTrackStartedToPlay = TRUE;
				}
			}
		}
		return;
	}
	if (!cMusicStreamer::IsFilePlaying()) {
		if (m_nPlayingTrack < 23) {
			DebugPrintf("Playing Track = %d\n", m_nPlayingTrack);
			m_aTracks[m_nPlayingTrack].m_nPosition = 0;
			m_aTracks[m_nPlayingTrack].m_nLastPosCheckTimer = 0;
			cMusicStreamer::PlayFile(unk_4, m_nPlayingTrack, 0, false, 1);
			DebugPrintf("RESTARTING TRACK \n");
		} else if (m_nPlayingTrack == STREAMED_SOUND_CUSTOM_TRACK) {
			unk_4 = 1;
			cMusicStreamer::PlayFile(unk_4, m_nPlayingTrack, 0, false, 1);
			DebugPrintf("RESTARTING CUSTOM TRACK \n");
		}
	}
	if (m_nPlayingTrack >= STREAMED_SOUND_CITY_AMBIENT && m_nPlayingTrack <= 22) {
		ComputeAmbienceVol(FALSE, volume);
		cMusicStreamer::SetVolumeAndPan(volume, 63, 30, TRUE);
		return;
	}
	if (CTimer::GetIsSlowMotionActive()) {
		if (TheCamera.pTargetEntity) {
			CVector dist;
			dist = TheCamera.pTargetEntity->GetPosition() - TheCamera.GetPosition();
			float distSq = dist.MagnitudeSqr();
			if (distSq < 55.0f * 55.0f) {
				if (distSq < 10.0f * 10.0f) {
					if (AudioManager.ShouldDuckMissionAudio(0) || AudioManager.ShouldDuckMissionAudio(1))
						cMusicStreamer::SetVolumeAndPan(m_nCurrentVolume >> 2, 63, 30, FALSE);
					else if (gRetuneCounter != 0)
						cMusicStreamer::SetVolumeAndPan(0, 63, 30, FALSE);
					else
						cMusicStreamer::SetVolumeAndPan(m_nCurrentVolume, 63, 30, FALSE);
				} else {
					volume = m_nCurrentVolume * ((45.0f - (Sqrt(distSq) - 10.0f)) / 45.0f);
					if (AudioManager.ShouldDuckMissionAudio(0) || AudioManager.ShouldDuckMissionAudio(1))
						volume >>= 2;
					uint8 pan;
					if (volume != 0) {
						CVector trans;
						AudioManager.TranslateEntity(&TheCamera.pTargetEntity->GetPosition(), &trans);
						pan = AudioManager.ComputePan(55.0f, &trans);
					} else
						pan = 0;
					if (gRetuneCounter != 0)
						volume = 0;
					cMusicStreamer::SetVolumeAndPan(volume, pan, 30, FALSE);
				}
			} else
				cMusicStreamer::SetVolumeAndPan(0, 63, 30, FALSE);
		}
	} else if (SpecialFullVolumeTrack())
		cMusicStreamer::SetVolumeAndPan(MAX_VOLUME, 63, 30, FALSE);
	else if (AudioManager.ShouldDuckMissionAudio(0) || AudioManager.ShouldDuckMissionAudio(1)) {
		if (m_nCurrentVolume < 31)
			cMusicStreamer::SetVolumeAndPan(m_nCurrentVolume, 63, 30, FALSE);
		else
			cMusicStreamer::SetVolumeAndPan(31, 63, 30, FALSE);
		nFramesSinceCutsceneEnded = 0;
	} else {
		if (nFramesSinceCutsceneEnded != -1) {
			if (nFramesSinceCutsceneEnded < 20) {
				if (m_nCurrentVolume < 31)
					volume = m_nCurrentVolume;
				else
					volume = 31;
				nFramesSinceCutsceneEnded++;
			} else if (nFramesSinceCutsceneEnded < 40) {
				volume = 4 * nFramesSinceCutsceneEnded - 49;
				if (m_nCurrentVolume < volume)
					volume = m_nCurrentVolume;
				nFramesSinceCutsceneEnded++;
			} else {
				nFramesSinceCutsceneEnded = -1;
				volume = m_nCurrentVolume;
			}
		} else
			volume = m_nCurrentVolume;
		if (gRetuneCounter != 0)
			volume = 0;
		cMusicStreamer::SetVolumeAndPan(volume, 63, 30, FALSE);
	}
	if (m_nVolumeLatency > 0)
		m_nVolumeLatency--;
	else if (m_nCurrentVolume < m_nMaxVolume)
		m_nCurrentVolume = MinV<int32>(m_nMaxVolume, m_nCurrentVolume + 6);
}

bool
cMusicManager::SpecialFullVolumeTrack()
{
	if (m_nPlayingTrack == STREAMED_SOUND_38) {
		DMAudio.SetMusicFadeVol(MAX_VOLUME);
		return true;
	}
	return false;
}

void
cMusicManager::PreloadCutSceneMusic(uint8 track)
{
	DebugPrintf("***PreloadCutSceneMusic\n");
	if (m_bIsInitialised && !m_bDisabled && track < TOTAL_STREAMED_SOUNDS && m_nMusicMode == MUSICMODE_CUTSCENE) {
		AudioManager.ResetPoliceRadio();
		while (cMusicStreamer::IsFilePlaying()) {
			cMusicStreamer::StopPlayFile(false);
			DelayThread(1000);
		}
		cMusicStreamer::PlayFile(unk_4, track, 0, true, 1);
		cMusicStreamer::SetVolumeAndPan(MAX_VOLUME, 63, 30, TRUE);
		m_nPlayingTrack = track;
	}
}

void
cMusicManager::PlayPreloadedCutSceneMusic()
{
	DebugPrintf("***PlayPreloadedCutSceneMusic\n");
	if (m_bIsInitialised && !m_bDisabled && m_nMusicMode == MUSICMODE_CUTSCENE) {
		if (m_bAnnouncementInProgress) {
			g_bAnnouncementReadPosAlready = FALSE;
			m_nAnnouncement = NO_TRACK;
			m_bAnnouncementInProgress = FALSE;
			m_nNextTrack = NO_TRACK;
			m_nFrontendTrack = NO_TRACK;
			m_nPlayingTrack = NO_TRACK;
		}
		cMusicStreamer::PlayPreLoadedFile();
	}
}

void
cMusicManager::StopCutSceneMusic()
{
	DebugPrintf("***StopCutSceneMusic\n");
	if (m_bIsInitialised && !m_bDisabled && m_nMusicMode == MUSICMODE_CUTSCENE) {
		while (cMusicStreamer::IsFilePlaying()) {
			cMusicStreamer::StopPlayFile(false);
			DelayThread(1000);
		}
		m_nPlayingTrack = NO_TRACK;
	}
}

void
cMusicManager::PlayFrontEndTrack(uint8 track, uint8 loopFlag, uint8 unk)
{
	unk_394 = FALSE;
	if (cUserTracks::Instance()->IsActive()) {
		if (unk) {
			if (cMusicStreamer::IsFilePlaying())
				cMusicStreamer::StopPlayFile(false);
			cUserTracks::Instance()->SetActive(false);
			unk_394 = TRUE;
		} else {
			track = STREAMED_SOUND_CUSTOM_TRACK;
			loopFlag = FALSE;
		}
	}
	if (m_bIsInitialised && !m_bDisabled && track < TOTAL_STREAMED_SOUNDS &&
		(m_nUpcomingMusicMode == MUSICMODE_FRONTEND || m_nMusicMode == MUSICMODE_FRONTEND)) {
		m_nFrontendTrack = track;
		m_FrontendLoopFlag = loopFlag;
		if (m_nMusicMode != MUSICMODE_FRONTEND)
			m_bEarlyFrontendTrack = TRUE;
	}
}

void
cMusicManager::StopFrontEndTrack()
{
	if (m_nUpcomingMusicMode == MUSICMODE_FRONTEND || m_nMusicMode == MUSICMODE_FRONTEND)
		m_nFrontendTrack = NO_TRACK;
}

void
cMusicManager::PlayAnnouncement(uint8 announcement)
{
	if (m_bIsInitialised && !m_bDisabled && !m_bAnnouncementInProgress)
		m_nAnnouncement = announcement;
}

void
cMusicManager::UpdateTrackTimers()
{
	for (uint8 i = 0; i < 39; i++)
		m_aTracks[i].m_nLastPosCheckTimer++;
}

uint32
cMusicManager::GetTrackStartPos(uint8 track)
{
	uint32 time = m_aTracks[track].m_nLastPosCheckTimer * 33;
	if (CMenuManager::mDisablePauseMenu)
		CMenuManager::mDisablePauseMenu = FALSE;
	uint32 pos = (m_aTracks[track].m_nPosition + time + 500) % m_aTracks[track].m_nLength;
	if (track >= NUM_RADIOS)
		pos = 0;
	return pos;
}

bool
cMusicManager::PlayerInCar()
{
	CVehicle *vehicle = AudioManager.FindVehicleOfPlayer();
	CPed *ped = FindPlayerPed();
	if (vehicle == nil)
		return false;
	if (ped->m_nPedState == PED_DRAG_FROM_CAR || ped->m_nPedState == PED_EXIT_CAR || ped->m_nPedState == PED_ARRESTED)
		return false;
	if (ped->bKnockedUpIntoAir || ped->bKnockedOffBike)
		return false;
	if (vehicle->GetStatus() == STATUS_WRECKED || vehicle->m_modelIndex == MI_RHINO ||
		vehicle->m_modelIndex == MI_TRAIN)
		return false;
	return true;
}

uint8
cMusicManager::GetCarTuning()
{
	CVehicle *veh = AudioManager.FindVehicleOfPlayer();
	if (veh) {
		if (UsesNoRadio(veh))
			return RADIO_OFF;
		if (UsesPoliceRadio(veh))
			return STREAMED_SOUND_RADIO_POLICE;
		if (cUserTracks::Instance()->IsActive())
			return STREAMED_SOUND_CUSTOM_TRACK;
		if (veh->m_nRadioStation == STREAMED_SOUND_CUSTOM_TRACK)
			return CMenuManager::m_PrefsRadioStation;
		return veh->m_nRadioStation;
	}
	return RADIO_OFF;
}

uint8
cMusicManager::GetNextCarTuning()
{
	CVehicle *veh = AudioManager.FindVehicleOfPlayer();
	if (veh) {
		if (UsesNoRadio(veh))
			return RADIO_OFF;
		if (UsesPoliceRadio(veh))
			return STREAMED_SOUND_RADIO_POLICE;
		if (cUserTracks::Instance()->IsActive())
			return STREAMED_SOUND_CUSTOM_TRACK;
		if (gNumRetunePresses != 0) {
			veh->m_nRadioStation += gNumRetunePresses;
			while (veh->m_nRadioStation >= NUM_RADIOS + 1)
				veh->m_nRadioStation -= NUM_RADIOS + 1;
			gNumRetunePresses = 0;
		}
		if (veh->m_nRadioStation == STREAMED_SOUND_CUSTOM_TRACK)
			return CMenuManager::m_PrefsRadioStation;
		return veh->m_nRadioStation;
	}
	return RADIO_OFF;
}

bool
cMusicManager::UsesNoRadio(CVehicle *veh)
{
	switch ((uint32)veh->m_modelIndex) {
	case MI_FIRETRUCK:
	case MI_AMBULAN:
	case MI_FBICAR:
	case MI_POLICE:
	case MI_ENFORCER:
	case MI_PREDATOR:
	case MI_FBIRANCH: return true;
	}
	return false;
}

bool
cMusicManager::UsesPoliceRadio(CVehicle *veh)
{
	switch ((uint32)veh->m_modelIndex) {
	case MI_TAXI:
	case MI_CABBIE:
	case MI_BORGNINE:
		return CTheScripts::bPlayerHasMetDebbieHarry != 0; // 3d9c3c, set by SET_PLAYER_HAS_MET_DEBBIE_HARRY
	}
	return false;
}

void
cMusicManager::SetStartListenTime(uint32 track)
{
	if (track < NUM_RADIOS)
		m_nLastTrackServiceTime = CTimer::GetTimeInMillisecondsPauseMode();
}

void
cMusicManager::RecordRadioStats()
{
	if (m_nPlayingTrack < NUM_RADIOS) {
		float time = CTimer::GetTimeInMillisecondsPauseMode();
		if (time > m_nLastTrackServiceTime)
			aListenTimeArray[m_nPlayingTrack] += time - m_nLastTrackServiceTime;
	}
}

float *
cMusicManager::GetListenTimeArray()
{
	return aListenTimeArray;
}

uint32
cMusicManager::GetFavouriteRadioStation()
{
	uint32 favstation = 0;
	float favtime = aListenTimeArray[0];
	for (uint32 i = 1; i < NUM_RADIOS; i++) {
		if (aListenTimeArray[i] > favtime) {
			favtime = aListenTimeArray[i];
			favstation = i;
		}
	}
	return favstation;
}

void
cMusicManager::SetMalibuClubTrackPos(uint8 scriptObject)
{
	if (m_nNextTrack != STREAMED_SOUND_MALIBU_AMBIENT && m_nPlayingTrack != STREAMED_SOUND_MALIBU_AMBIENT) {
		switch (scriptObject) {
		case 40:
			m_aTracks[STREAMED_SOUND_MALIBU_AMBIENT].m_nPosition = (AudioManager.m_anRandomTable[0] & 127) + 8640;
			m_aTracks[STREAMED_SOUND_MALIBU_AMBIENT].m_nLastPosCheckTimer = 0;
			break;
		case 41:
			m_aTracks[STREAMED_SOUND_MALIBU_AMBIENT].m_nPosition = (AudioManager.m_anRandomTable[0] & 127) + 286720;
			m_aTracks[STREAMED_SOUND_MALIBU_AMBIENT].m_nLastPosCheckTimer = 0;
			break;
		case 42:
			m_aTracks[STREAMED_SOUND_MALIBU_AMBIENT].m_nPosition = (AudioManager.m_anRandomTable[0] & 127) + 509120;
			m_aTracks[STREAMED_SOUND_MALIBU_AMBIENT].m_nLastPosCheckTimer = 0;
			break;
		}
	}
}

void
cMusicManager::SetStripClubTrackPos(uint8 scriptObject)
{
	if (m_nNextTrack != STREAMED_SOUND_STRIPCLUB_AMBIENT && m_nPlayingTrack != STREAMED_SOUND_STRIPCLUB_AMBIENT) {
		switch (scriptObject) {
		case 43:
			m_aTracks[STREAMED_SOUND_STRIPCLUB_AMBIENT].m_nPosition = AudioManager.m_anRandomTable[0] & 127;
			m_aTracks[STREAMED_SOUND_STRIPCLUB_AMBIENT].m_nLastPosCheckTimer = 0;
			break;
		case 44:
			m_aTracks[STREAMED_SOUND_STRIPCLUB_AMBIENT].m_nPosition = (AudioManager.m_anRandomTable[0] & 127) + 320200;
			m_aTracks[STREAMED_SOUND_STRIPCLUB_AMBIENT].m_nLastPosCheckTimer = 0;
			break;
		case 45:
			m_aTracks[STREAMED_SOUND_STRIPCLUB_AMBIENT].m_nPosition = (AudioManager.m_anRandomTable[0] & 127) + 672000;
			m_aTracks[STREAMED_SOUND_STRIPCLUB_AMBIENT].m_nLastPosCheckTimer = 0;
			break;
		}
	}
}

extern uint16 gUserTrackName[]; // 40A0F0
bool
cMusicManager::StationsAreSame(const uint16 *station1, const uint16 *station2) const
{
	if (cUserTracks::Instance()->IsActive()) {
		if (station2 != gUserTrackName)
			return true;
		return cUserTracks::Instance()->GetCurrentTrack() == unk_14;
	}
	return station1 == station2;
}

void
cMusicManager::DisplayRadioStationName()
{
	static uint8 nHelpMessageDelay = 0; // 3D0810
	static uint16 *pCurrentStation = nil; // 3D07B0
	static uint8 cDisplay = 0; // 3D07B4
	static uint8 nNumDisplays = 5; // 3D07B5
	uint16 string[72];
	uint16 dots[4];
	if (!(!CTimer::m_UserPause && !CTimer::m_CodePause && !TheCamera.m_WideScreenOn)) {
		nNumDisplays = 5;
		return;
	}
	if (!(PlayerInCar() &&
			(!FindPlayerVehicle() ||
				(!FindPlayerVehicle()->bIsLawEnforcer && FindPlayerVehicle()->m_modelIndex != MI_CHOPPER &&
					FindPlayerVehicle()->m_modelIndex != MI_PREDATOR &&
					FindPlayerVehicle()->m_modelIndex != MI_POLICE &&
					FindPlayerVehicle()->m_modelIndex != MI_ENFORCER)))) {
		nNumDisplays = 5;
		return;
	}
	CVehicle *vehicle = AudioManager.FindVehicleOfPlayer();
	if (!vehicle) {
		nNumDisplays = 5;
		return;
	}
	uint8 station = vehicle->m_nRadioStation;
	uint8 track;
	if (station >= STREAMED_SOUND_CITY_AMBIENT && station <= 22)
		station = RADIO_OFF;
	if (station > 11 && station != STREAMED_SOUND_CUSTOM_TRACK) {
		nNumDisplays = 5;
		return;
	}
	if (gNumRetunePresses != 0 && m_nFrontendTrack != STREAMED_SOUND_CUSTOM_TRACK) {
		track = station + gNumRetunePresses;
		while (track >= NUM_RADIOS + 1)
			track -= NUM_RADIOS + 1;
	} else
		track = m_nFrontendTrack;
	uint16 *name;
	switch (track) {
	case 0: name = TheText.Get("FEA_FM0"); break;
	case 1: name = TheText.Get("FEA_FM1"); break;
	case 2: name = TheText.Get("FEA_FM2"); break;
	case 3: name = TheText.Get("FEA_FM3"); break;
	case 4: name = TheText.Get("FEA_FM4"); break;
	case 5: name = TheText.Get("FEA_FM5"); break;
	case 6: name = TheText.Get("FEA_FM6"); break;
	case 7: name = TheText.Get("FEA_FM7"); break;
	case 8: name = TheText.Get("FEA_FM8"); break;
	case 9: name = TheText.Get("FEA_FM9"); break;
	case STREAMED_SOUND_CUSTOM_TRACK:
		if (cUserTracks::Instance()->IsEmpty() || !cUserTracks::Instance()->IsActive()) {
			if (m_nFrontendTrack == STREAMED_SOUND_CUSTOM_TRACK)
				FixRequestedTrack();
			track = m_nFrontendTrack;
			if (track == STREAMED_SOUND_CUSTOM_TRACK)
				return;
			name = TheText.Get("FEA_NON");
		} else
			name = cUserTracks::Instance()->GetTrackName();
		break;
	case 10:
	case 11:
	case 12:
	case 13:
	case 14:
	case 15:
	case 16:
	case 17:
	case 18:
	case 19:
	case 20:
	case 21:
	case 22: name = TheText.Get("FEA_NON"); break;
	default: return;
	}
	if (CHud::IsHelpMessageBeingDisplayed()) {
		nHelpMessageDelay = 30;
		nNumDisplays = 5;
		cDisplay = 0;
		return;
	}
	if (nHelpMessageDelay != 0) {
		nHelpMessageDelay--;
		nNumDisplays = 5;
		cDisplay = 0;
		return;
	}
	if (m_nAnnouncement != NO_TRACK)
		unk_398 = 1;
	if (StationsAreSame(pCurrentStation, name)) {
		if (cDisplay == 0) {
			nNumDisplays = 5;
			return;
		}
		cDisplay--;
	} else {
		pCurrentStation = name;
		if (track == STREAMED_SOUND_CUSTOM_TRACK)
			unk_14 = cUserTracks::Instance()->GetCurrentTrack();
		else
			unk_14 = -1;
		if (unk_398 != 0) {
			unk_398--;
			return;
		}
		if (unk_10) {
			cDisplay = 0;
			unk_10 = FALSE;
			nNumDisplays = 5;
			return;
		}
		cDisplay = 60;
	}
	if (cDisplay != 0 && nNumDisplays != 0) {
		cDisplay = 60;
		nNumDisplays--;
		return;
	}
	CFont::SetJustifyOff();
	CFont::SetBackgroundOff();
	CFont::SetPropOn();
	CFont::SetFontStyle(0);
	CFont::SetCentreOn();
	CFont::SetCentreSize(260.0f);
	CFont::SetDropColor(CRGBA(0, 0, 0, 255));
	if (track == STREAMED_SOUND_CUSTOM_TRACK) {
		CFont::SetDropShadowPosition(1);
		CFont::SetScale(0.425f, 0.748f);
	} else {
		CFont::SetDropShadowPosition(2);
		CFont::SetScale(0.5f, 0.88f);
	}
	if (gNumRetunePresses != 0)
		CFont::SetColor(CRGBA(77, 155, 210, 255));
	else
		CFont::SetColor(CRGBA(77, 155, 210, 255));
	UnicodeStrcpy(string, name);
	if (track == STREAMED_SOUND_CUSTOM_TRACK) {
		AsciiToUnicode("...", dots);
		if (cUserTracks::Instance()->GetTrackNameLength() > 64)
			UnicodeStrcat(string, dots);
	}
	CFont::PrintString(240.0f, 7.0f, string, nil);
	CFont::DrawFonts();
	CFont::SetCentreSize(480.0f);
	return;
}

bool
cMusicStreamer::IsFilePlaying()
{
	return SampleManager.IsStreamPlaying() != 0;
}
void
cMusicStreamer::StopPlayFile(bool unk)
{
	SampleManager.StopStreamedFile();
}
void
cMusicStreamer::SetVolumeAndPan(uint8 volume, uint8 pan, uint8 unk, uint8 effect)
{
	SampleManager.SetStreamedVolumeAndPan(volume, pan, unk, effect);
}
void
cMusicStreamer::PlayFile(uint8 &unk1, int32 file, uint32 pos, bool preload, int32 unk2)
{
	if (preload)
		SampleManager.PreloadStreamedFile(file);
	else
		SampleManager.StartStreamedFile(file, pos);
}
void
cMusicStreamer::PlayPreLoadedFile()
{
	SampleManager.StartPreloadedStreamedFile();
}

void
cMusicStreamer::Init()
{
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
const int32 aRadioStartPos[30] = { 1000000, 15000000, 22000000, 6000000, 19000000, 33000000, 18000000, 26000000,
	2000000, 14000000, 29000000, 10000000, 20000000, 34000000, 4000000, 17000000, 25000000, 31000000, 8000000, 16000000,
	5000000, 24000000, 30000000, 7000000, 11000000, 21000000, 12000000, 3000000, 23000000, 0 }; // 0x3AC908
int32 gRetuneCounter; // 0x3D96E8
