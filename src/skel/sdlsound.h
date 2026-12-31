// Sound of the program: the calls that the game sends to the second processor of the PS2 go to the sound library
// (skel/audio, notes/audio.md), its sound to SDL2. Two ways to run, chosen at the start:
//   device: the sound device drives the time of the library. A call that stops the game on the PS2 ("preload") makes
//   the calling thread wait no device: the caller gives the time. For tests in virtual time, and what is left when no
//   device can be opened
#pragma once
#include "audio/audiotypes.h"

struct tSkelAudio {
	const char *data; // directory of the disc
	bool device;
	const char *deviceName; // nil: the default one
	const char *wav, *calls; // files for the sound and for the list of the calls, nil: none
	void (*log)(const char *text); // may be nil
	const char *(*path)(const char *name); // tSoundHost
};
bool SkelAudioInit(const tSkelAudio *config); // false: the library could not start. A device that does not open is no
												// mistake, see SkelAudioHasDevice
bool SkelAudioHasDevice();
// server: AUDIO_SERVER_MUSIC or AUDIO_SERVER_SAMPLES. now: time in frames of 48 kHz since the start, picture: number
// for the list; both only count without a device. Result: frames for which the call stops the game. With a device the
// function has waited for them already and gives 0
int32 SkelAudioCall(uint64 now, uint32 picture, uint32 server, uint32 command, const void *send, void *receive);
void SkelAudioPause(bool pause); // the program is in the background: time and sound stop. The game must not go on
									// meanwhile: it would wait for the music for ever
void SkelAudioSetVolume(int32 volume); // 0 to 256, of everything
void SkelAudioShutdown();
