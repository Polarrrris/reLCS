// cDMAudio: the interface of the audio code to the game
#include "tostring.h"
#include "dmaudio.h"
#include "audiomanager.h"
#include "audioscriptobject.h"
#include "musicmanager.h"

extern int32 gbNoPspAudio; // name from the tables

void
cDMAudio::Initialise()
{
	AudioManager.Initialise();
}
void
cDMAudio::Terminate()
{
	AudioManager.Terminate();
}
void
cDMAudio::Service()
{
	AudioManager.Service();
}
int32
cDMAudio::CreateEntity(eAudioType type, void *entity)
{
	return AudioManager.CreateEntity(type, entity);
}
void
cDMAudio::DestroyEntity(int32 id)
{
	AudioManager.DestroyEntity(id);
}
void
cDMAudio::SetEntityStatus(int32 id, uint8 status)
{
	AudioManager.SetEntityStatus(id, status);
}
void
cDMAudio::PlayOneShot(int32 id, uint16 sound, float volume)
{
	AudioManager.PlayOneShot(id, sound, volume);
}
void
cDMAudio::DestroyAllGameCreatedEntities()
{
	AudioManager.DestroyAllGameCreatedEntities();
}

void
cDMAudio::SetEffectsMasterVolume(uint8 volume)
{
	uint8 vol = volume;
	if (vol > MAX_VOLUME)
		vol = MAX_VOLUME;
	AudioManager.SetEffectsMasterVolume(vol);
}
void
cDMAudio::SetMusicMasterVolume(uint8 volume)
{
	uint8 vol = volume;
	if (vol > MAX_VOLUME)
		vol = MAX_VOLUME;
	AudioManager.SetMusicMasterVolume(vol);
}
void
cDMAudio::SetEffectsFadeVol(uint8 volume)
{
	uint8 vol = volume;
	if (vol > MAX_VOLUME)
		vol = MAX_VOLUME;
	AudioManager.SetEffectsFadeVol(vol);
}
void
cDMAudio::SetMusicFadeVol(uint8 volume)
{
	uint8 vol = volume;
	if (vol > MAX_VOLUME)
		vol = MAX_VOLUME;
	AudioManager.SetMusicFadeVol(vol);
}
void
cDMAudio::ReportCrime(eCrimeType crime, const CVector &pos)
{
	AudioManager.ReportCrime(crime, pos);
}

int32
cDMAudio::CreateLoopingScriptObject(cAudioScriptObject *scriptObject)
{
	int32 audioEntity = AudioManager.CreateEntity(AUDIOTYPE_SCRIPTOBJECT, scriptObject);
	if (audioEntity >= 0)
		AudioManager.SetEntityStatus(audioEntity, TRUE);
	return audioEntity;
}
void
cDMAudio::DestroyLoopingScriptObject(int32 id)
{
	AudioManager.DestroyEntity(id);
}
void
cDMAudio::CreateOneShotScriptObject(cAudioScriptObject *scriptObject)
{
	int32 audioEntity = AudioManager.CreateEntity(AUDIOTYPE_SCRIPTOBJECT, scriptObject);
	if (audioEntity >= 0) {
		AudioManager.SetEntityStatus(audioEntity, TRUE);
		AudioManager.PlayOneShot(audioEntity, scriptObject->AudioId, 0.0f);
	}
}
void
cDMAudio::PlaySuspectLastSeen(float x, float y, float z)
{
	AudioManager.PlaySuspectLastSeen(x, y, z);
}
void
cDMAudio::ReportCollision(
	CEntity *entityA, CEntity *entityB, uint8 surfaceA, uint8 surfaceB, float impulse, float speed)
{
	AudioManager.ReportCollision(entityA, entityB, surfaceA, surfaceB, impulse, speed);
}
void
cDMAudio::PlayFrontEndSound(uint16 sound, uint32 volume)
{
	AudioManager.PlayOneShot(AudioManager.m_nFrontEndEntity, sound, volume);
}
void
cDMAudio::PlayRadioAnnouncement(uint8 announcement)
{
	MusicManager.PlayAnnouncement(announcement);
}
void
cDMAudio::PlayFrontEndTrack(uint8 track, uint8 loop, uint8 unk)
{
	MusicManager.PlayFrontEndTrack(track, loop, unk);
}
int32
cDMAudio::SaveAnnouncementsWhenMissionPassedPlayed()
{
	return MusicManager.SaveAnnouncementsWhenMissionPassedPlayed();
}
void
cDMAudio::StopFrontEndTrack()
{
	MusicManager.StopFrontEndTrack();
}
void
cDMAudio::ResetTimers(uint32 time)
{
	AudioManager.ResetTimers(time);
}
void
cDMAudio::ChangeMusicMode(uint8 mode)
{
	MusicManager.ChangeMusicMode(mode);
}
void
cDMAudio::PreloadCutSceneMusic(uint8 track)
{
	MusicManager.PreloadCutSceneMusic(track);
}
void
cDMAudio::PlayPreloadedCutSceneMusic()
{
	MusicManager.PlayPreloadedCutSceneMusic();
}
void
cDMAudio::StopCutSceneMusic()
{
	MusicManager.StopCutSceneMusic();
}
void
cDMAudio::PreloadMissionAudio(uint8 slot, char *name)
{
	if (!gbNoPspAudio)
		AudioManager.PreloadMissionAudio(slot, name);
}
uint8
cDMAudio::GetMissionAudioLoadingStatus(uint8 slot)
{
	uint8 status;
	if (gbNoPspAudio)
		status = 1;
	else
		status = AudioManager.GetMissionAudioLoadingStatus(slot);
	return status;
}
void
cDMAudio::SetMissionAudioLocation(uint8 slot, float x, float y, float z)
{
	if (!gbNoPspAudio)
		AudioManager.SetMissionAudioLocation(slot, x, y, z);
}
void
cDMAudio::PlayLoadedMissionAudio(uint8 slot)
{
	if (!gbNoPspAudio)
		AudioManager.PlayLoadedMissionAudio(slot);
}
int32
cDMAudio::IsMissionAudioSampleFinished(uint8 slot)
{
	int32 ret;
	if (gbNoPspAudio)
		ret = 1;
	else
		ret = AudioManager.IsMissionAudioSampleFinished(slot);
	return ret;
}
void
cDMAudio::ClearMissionAudio(uint8 slot)
{
	if (!gbNoPspAudio)
		AudioManager.ClearMissionAudio(slot);
}
void
cDMAudio::SetOutputMode(uint8 surround)
{
	AudioManager.SetOutputMode(surround);
}
uint8
cDMAudio::GetRadioInCar()
{
	return MusicManager.GetRadioInCar();
}
void
cDMAudio::SetRadioInCar(uint32 radio)
{
	MusicManager.SetRadioInCar(radio);
}
void
cDMAudio::SetRadioChannel(uint8 radio, int32 position)
{
	MusicManager.SetRadioChannelByScript(radio, position);
}
int32
cDMAudio::IsChannelPlaying(uint8 radio)
{
	return MusicManager.IsChannelPlaying(radio);
}
float *
cDMAudio::GetListenTimeArray()
{
	return MusicManager.GetListenTimeArray();
}
uint32
cDMAudio::GetFavouriteRadioStation()
{
	return MusicManager.GetFavouriteRadioStation();
}
void
cDMAudio::SetPedTalkingStatus(CPed *ped, uint8 status)
{
	AudioManager.SetPedTalkingStatus(ped, status);
}
void
cDMAudio::SetPlayersMood(uint8 mood, uint32 time)
{
	AudioManager.SetPlayersMood(mood, time);
}
void
cDMAudio::ShutUpPlayerTalking(uint8 state)
{
	AudioManager.m_bIsPlayerShutUp = state;
}
cDMAudio DMAudio;
