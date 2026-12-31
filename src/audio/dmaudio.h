// cDMAudio: the calls the rest of the game makes; they go to cAudioManager and cMusicManager
#pragma once
#include "vector.h"
#include "crime.h"
#include "audio_enums.h"
class CEntity;
class CPed;
class cAudioScriptObject;
class cDMAudio {
public:
	~cDMAudio() {}
	void Initialise(); // 2a1db8; the tables have a parameter (bool), but CGame passes none and nobody reads it
	void Terminate();
	void Service();
	int32 CreateEntity(eAudioType type, void *entity);
	void DestroyEntity(int32 id);
	void SetEntityStatus(int32 id, uint8 status);
	void PlayOneShot(int32 id, uint16 sound, float volume);
	void DestroyAllGameCreatedEntities();
	void SetEffectsMasterVolume(uint8 volume);
	void SetMusicMasterVolume(uint8 volume);
	void SetEffectsFadeVol(uint8 volume);
	void SetMusicFadeVol(uint8 volume);
	void ReportCrime(eCrimeType crime, const CVector &pos);
	int32 CreateLoopingScriptObject(cAudioScriptObject *scriptObject);
	void DestroyLoopingScriptObject(int32 id);
	void CreateOneShotScriptObject(cAudioScriptObject *scriptObject);
	void PlaySuspectLastSeen(float x, float y, float z);
	void ReportCollision(
		CEntity *entityA, CEntity *entityB, uint8 surfaceA, uint8 surfaceB, float impulse, float speed);
	void PlayFrontEndSound(uint16 sound, uint32 volume);
	void PlayRadioAnnouncement(uint8 announcement);
	void PlayFrontEndTrack(uint8 track, uint8 loop, uint8 unk);
	int32 SaveAnnouncementsWhenMissionPassedPlayed();
	void StopFrontEndTrack();
	void ResetTimers(uint32 time);
	void ChangeMusicMode(uint8 mode);
	void PreloadCutSceneMusic(uint8 track);
	void PlayPreloadedCutSceneMusic();
	void StopCutSceneMusic();
	void PreloadMissionAudio(uint8 slot, char *name);
	uint8 GetMissionAudioLoadingStatus(uint8 slot);
	void SetMissionAudioLocation(uint8 slot, float x, float y, float z);
	void PlayLoadedMissionAudio(uint8 slot);
	int32 IsMissionAudioSampleFinished(uint8 slot);
	void ClearMissionAudio(uint8 slot);
	void SetOutputMode(uint8 surround);
	uint8 GetRadioInCar();
	void SetRadioInCar(uint32 radio);
	void SetRadioChannel(uint8 radio, int32 position);
	int32 IsChannelPlaying(uint8 radio);
	float *GetListenTimeArray();
	uint32 GetFavouriteRadioStation();
	void SetPedTalkingStatus(CPed *ped, uint8 status);
	void SetPlayersMood(uint8 mood, uint32 time);
	void ShutUpPlayerTalking(uint8 state);
	int32 SetPausedByOS(bool paused);
	uint8 IsAudioInitialised();
};
extern cDMAudio DMAudio;
void PlayOneShotScriptObject(uint8 id, const CVector &pos); // AudioScriptObject.cpp
