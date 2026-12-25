// cMusicManager: radio stations, ambience, cutscene and front end music
#pragma once
#include "audio_enums.h"
enum eStreamedSounds {	// 0 to 9: radio stations
	STREAMED_SOUND_RADIO_0 = 0, STREAMED_SOUND_CITY_AMBIENT = 10, STREAMED_SOUND_WATER_AMBIENT = 11, STREAMED_SOUND_HAVANA_CITY_AMBIENT = 13, STREAMED_SOUND_HAVANA_WATER_AMBIENT = 14,
	STREAMED_SOUND_HAVANA_BEACH_AMBIENT = 15, STREAMED_SOUND_STRIPCLUB_AMBIENT = 17, STREAMED_SOUND_MALIBU_AMBIENT = 18, STREAMED_SOUND_RADIO_POLICE = 24, 
	STREAMED_SOUND_38 = 38, STREAMED_SOUND_MISSION_COMPLETED = 63, STREAMED_SOUND_64 = 64, STREAMED_SOUND_CUSTOM_TRACK = 65, TOTAL_STREAMED_SOUNDS = 66, NO_TRACK = 67
};
enum { NUM_RADIOS = 10, RADIO_OFF = 10 };
class tStreamedSample { public:	// size 0xC
	uint32 m_nLength;	// 0x0
	uint32 m_nPosition;	// 0x4
	uint32 m_nLastPosCheckTimer;	// 0x8
};
class cMusicStreamer { public:	// static functions around the stream part of SampleManager
	static void Initialise();	// 16AEE0, empty, name ours
	static bool IsFilePlaying();	// 16ADF8, no argument is passed (later tables: bool)
	static void StopFile(bool unk);	// 16AE20
	static void SetVolumeAndPan(uint8 volume, uint8 pan, uint8 unk, uint8 effect);	// 16AE40
	static void PlayFile(uint8 &unk1, int32 file, uint32 pos, bool preload, int32 unk2);	// 16AE80
	static void PlayPreLoadedFile();	// 16AEC0
};
class CVehicle; class CPed;
class cMusicManager { public:	// size 0x3A0
	bool8 m_bIsInitialised;	// 0x0
	bool8 unk_1;
	bool8 m_bDisabled;	// 0x2
	bool8 m_bSetNextStation;	// 0x3
	uint8 unk_4;	// 1: next custom track
	uint8 m_nVolumeLatency;	// 0x5
	uint8 m_nCurrentVolume;	// 0x6
	uint8 m_nMaxVolume;	// 0x7
	uint8 m_nAnnouncement;	// 0x8
	bool8 m_bAnnouncementInProgress;	// 0x9
	uint8 m_nSavedAnnouncement;	// 0xA
	bool8 m_bSavedAnnouncementInProgress;	// 0xB
	uint32 m_nAnnouncementPos;	// 0xC
	bool8 unk_10;
	int32 unk_14;	// OnMemstickChange
	tStreamedSample m_aTracks[NO_TRACK];	// 0x18
	bool8 m_bResetTimers;	// 0x33C
	uint32 m_nResetTime;	// 0x340
	bool8 m_bRadioSetByScript;	// 0x344
	uint8 m_nRadioStationScript;	// 0x345
	int32 m_nRadioPosition;	// 0x348
	uint8 m_nRadioInCar;	// 0x34C
	uint8 m_nFrontendTrack;	// 0x34D
	uint8 m_nPlayingTrack;	// 0x34E
	uint8 m_nUpcomingMusicMode;	// 0x34F
	uint8 m_nMusicMode;	// 0x350
	bool8 m_FrontendLoopFlag;	// 0x351
	bool8 m_bTrackChangeStarted;	// 0x352
	int8 m_nNextTrack;	// 0x353, signed
	bool8 m_nNextLoopFlag;	// 0x354
	bool8 m_bVerifyNextTrackStartedToPlay;	// 0x355
	bool8 m_bGameplayAllowsRadio;	// 0x356
	bool8 m_bRadioStreamReady;	// 0x357
	int8 nFramesSinceCutsceneEnded;	// 0x358
	bool8 m_bUserResumedGame;	// 0x359
	bool8 m_bMusicModeChangeStarted;	// 0x35A
	uint8 m_nMusicModeToBeSet;	// 0x35B
	bool8 m_bEarlyFrontendTrack;	// 0x35C
	float aListenTimeArray[NUM_RADIOS];	// 0x360
	float m_nLastTrackServiceTime;	// 0x388
	int32 unk_38C;
	uint32 unk_390;	// 0x390, set by the clock tick sound (ProcessFrontEnd): mission audio is ducked
	bool8 unk_394;
	uint32 unk_398;
	bool8 unk_39C;
	cMusicManager();	// 167490
	uint8 GetMusicMode() { return m_nMusicMode; }
	uint32 GetCurrentTrack() { return m_nPlayingTrack; }
	void ResetMusicAfterReload();	// 167540
	uint8 Initialise();	// 167800, the later tables have a bool parameter
	void Terminate();	// 1679F8
	void SetRadioChannelByScript(uint8 station, int32 pos);	// 167A40
	uint8 GetRadioInCar();	// 167AA0
	bool IsChannelPlaying(uint8 station);	// 167B88
	void SetRadioInCar(uint32 station);	// 167BD0
	void ChangeMusicMode(uint8 mode);	// 167C60
	int32 SaveAnnouncementsWhenMissionPassedPlayed();	// 167DB8
	void ResetTimers(uint32 time);	// 167DD8
	void OnMemstickChange(bool state);	// 167DE8
	void FixRequestedTrack();	// 167DF8
	void Service();	// 167E88
	void ServiceFrontEndMode();	// 1680E0
	void ServiceGameMode();	// 1684D0
	void SetUpCorrectAmbienceTrack();	// 168C70
	void ComputeAmbienceVol(uint8 reset, uint8 &outVolume);	// 168F48
	bool ServiceAnnouncement(uint32 pos);	// 1692C8
	void ServiceTrack(CVehicle *veh, CPed *ped);	// 169488
	bool SpecialFullVolumeTrack();	// 169C28
	void PreloadCutSceneMusic(uint8 track);	// 169C60
	void PlayPreloadedCutSceneMusic();	// 169D38
	void StopCutSceneMusic();	// 169DB8
	void PlayFrontEndTrack(uint8 track, uint8 loopFlag, uint8 unk);	// 169E40
	void StopFrontEndTrack();	// 169F58
	void PlayAnnouncement(uint8 announcement);	// 169F80
	void UpdateTrackTimers();	// 169FB0
	uint32 GetTrackStartPos(uint8 track);	// 169FF0
	bool PlayerInCar();	// 16A058
	uint8 GetCarTuning();	// 16A100
	uint8 GetNextCarTuning();	// 16A1A8
	bool UsesNoRadio(CVehicle *veh);	// 16A298, name ours
	bool UsesPoliceRadio(CVehicle *veh);	// 16A310
	void SetStartListenTime(uint32 track);	// 16A360
	void RecordRadioStats();	// 16A3B0
	float *GetListenTimeArray();	// 16A430
	uint32 GetFavouriteRadioStation();	// 16A440
	void SetMalibuClubTrackPos(uint8 scriptObject);	// 16A488
	void SetStripClubTrackPos(uint8 scriptObject);	// 16A530
	bool StationsAreSame(const uint16 *station1, const uint16 *station2) const;	// 16A5D0
	void DisplayRadioStationName();	// 16A670
};
extern cMusicManager MusicManager;
