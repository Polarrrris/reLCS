// What every program needs that uses the sound library in virtual time: files of the disc, a WAV file with everything
// that is heard, a list of the calls. Used by Sound.cpp and SdlSound.cpp (the program) and pc/audio/refrun.sh (the
// original program in refrun), so both hear and answer the same
#pragma once
#include "audiotypes.h"

struct tSoundHost {
	const char *data; // directory of the disc, only read
	const char *wav; // file for the sound, nil or "": none (the mixer runs all the same)
	const char *calls; // file for the list of the calls, nil or "": none
	const char *(*path)(const char *name); // where a file of the disc is ("\\AUDIO\\MUSIC\\HEAD.VB;1"), nil: not there.
										   // No function: in the directory
};
bool SoundHostInit(const tSoundHost *host);
// One call of the game at the time `now` (in frames of 48 kHz since the start). picture: only for the list. Result:
// frames for which the call stops the game
int32 SoundHostCall(uint64 now, uint32 picture, uint32 server, uint32 command, const void *send, void *receive);
void SoundHostMix(uint64 now, int16 *sound = nil); // lets the sound go on until then; sound: place for all the frames
												   // since the last time, left and right, or nil
void SoundHostClose(); // ends the files
