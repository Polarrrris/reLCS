// The sound chip (SPU2) as far as the game uses it: 48 voices with ADPCM, pitch, envelope, volumes, interrupt address.
// notes/audio.md
#pragma once
#include "audiotypes.h"

enum { SPU_VOICES = 48, SPU_CORE_VOICES = 24, SPU_MEMORY = 0x200000, ADPCM_BLOCK = 16, ADPCM_SAMPLES = 28 };
enum { ADPCM_END = 1, ADPCM_REPEAT = 2, ADPCM_LOOP_START = 4 }; // second byte of a block

struct tAdpcmState {
	int32 last, last2;
};
void AdpcmDecode(const uint8 *block, tAdpcmState &state, int16 *out); // 16 bytes -> 28 samples

enum eEnvelope { ENV_OFF, ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE };
struct tSpuVoice {
	uint16 volumeLeft, volumeRight; // 0x3FFF: full
	uint16 pitch;   // 0x1000: 48 kHz
	uint16 adsr1, adsr2;
	uint32 start;   // byte addresses
	uint32 loop, next, current;
	tAdpcmState state;
	int16 samples[ADPCM_SAMPLES];
	int32 index;   // next one of samples[]
	int16 history[4];  // what the interpolation sees
	uint32 fraction;  // 12 bits
	int32 envelope;   // 0 to 0x7FFF
	int32 phase, wait;
};
struct tSpu {
	uint8 *memory;
	tSpuVoice voices[SPU_VOICES];
	uint16 masterLeft[2], masterRight[2];
	uint32 irqAddress;  // of the second core, the only one used
	bool irqOn, irqHappened;
};
extern tSpu gSpu;
void SpuInit();
void SpuKeyOn(int32 core, uint32 voices);
void SpuKeyOff(int32 core, uint32 voices);
extern bool gSpuLimiter; // for ears: what is too loud becomes quieter for a moment, as with OpenAL Soft in reVC; the
							// chip cuts it off at 16 bits, which crackles
void SpuTick(int32 *left, int32 *right); // one frame of 48 kHz, 16 bit
