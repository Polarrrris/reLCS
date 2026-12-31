// The sound of the PS2 on the PC: what the game's program on the second processor (MODULES/CDSTREAM.IRX) and the sound
// chip do. notes/audio.md No threads, no sound device, no clock of its own: time goes on only in AudioMix (and in calls
// that block on the PS2 too)
#pragma once
#include "audiotypes.h"

enum { AUDIO_RATE = 48000 };
enum {
	AUDIO_SERVER_MUSIC = 0x65686578,
	AUDIO_SERVER_SAMPLES = 0x65686579
}; // numbers of the RPC servers, as in sceSifBindRpc

struct tAudioConfig {
	int32 (*open)(const char *name, uint32 *size); // "\\AUDIO\\MUSIC\\HEAD.VB;1" -> any number >= 0, or -1
	int32 (*read)(int32 file, uint32 offset, void *buffer, uint32 bytes); // -> bytes read
	void (*log)(const char *text); // may be nil
	int32 seekFrames; // model of the drive, in frames of 48 kHz: before a read that does not follow the last one ..
	int32 sectorsPerSecond; // .. and its speed. 0 and 0: AUDIO_SEEK, AUDIO_SPEED. Both are assumptions, not measured
	void (*willRead)(int32 file, uint32 offset,
		uint32 bytes); // may be nil. Comes when the drive begins, "read" when it has finished
};
enum { AUDIO_SEEK = AUDIO_RATE / 10, AUDIO_SPEED = 2500 };

bool AudioInit(const tAudioConfig *config); // may be called again: everything starts anew
// One call of the game. Result: frames for which the PS2 stops the game in this call (0 except for "preload a file").
// Their sound is kept and comes out of the next AudioMix first, so the caller lets its clock go on by that many frames
// and mixes the time that has passed, as always
int32 AudioRpc(uint32 server, uint32 command, const void *send, void *receive);
void AudioMix(int16 *out, int32 frames); // left, right, ..; out may be nil: time goes on without sound

// To look at, for tests
struct tAudioVoice {
	bool on, keyedOff;
	uint16 volumeLeft, volumeRight, pitch;
	uint32 start, position;
	int32 envelope;
};
void AudioGetVoice(int32 voice, tAudioVoice *info); // 0-43 the channels of the game, 46 and 47 the music
uint32 AudioTime(); // frames since AudioInit
