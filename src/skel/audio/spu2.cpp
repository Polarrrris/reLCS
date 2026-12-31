// The sound chip. Written from the public description of the hardware (ADPCM, envelope, pitch); the interpolation table
// is our own, see notes/audio.md
#include <stdint.h>
#include "spu2.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

tSpu gSpu;
static int16 gKernel[256][4]; // weights of four neighbours, sum 0x8000

static inline int32
Clamp16(int32 x)
{
	return x < -0x8000 ? -0x8000 : x > 0x7FFF ? 0x7FFF : x;
}

void
AdpcmDecode(const uint8 *block, tAdpcmState &state, int16 *out)
{
	static const int32 filters[5][2] = { { 0, 0 }, { 60, 0 }, { 115, -52 }, { 98, -55 }, { 122, -60 } }; // 64ths
	int32 shift = block[0] & 15;
	int32 filter = block[0] >> 4;
	if (shift > 12)
		shift = 9;
	if (filter > 4)
		filter = 4;
	for (int32 i = 0; i < ADPCM_SAMPLES; i++) {
		int32 nibble = i & 1 ? block[2 + i / 2] >> 4 : block[2 + i / 2] & 15;
		int32 x = (int16)(nibble << 12) >> shift;
		x = Clamp16(x + ((state.last * filters[filter][0] + state.last2 * filters[filter][1] + 32) >> 6));
		state.last2 = state.last;
		state.last = x;
		out[i] = x;
	}
}

void
SpuInit()
{
	uint8 *memory = gSpu.memory;
	if (memory == nil)
		memory = (uint8 *)malloc(SPU_MEMORY);
	memset(memory, 0, SPU_MEMORY);
	memset(&gSpu, 0, sizeof(gSpu));
	gSpu.memory = memory;
	// The hardware has a table of 512 numbers that follows a bell curve: a sample next to the wanted place weighs about
	// a fifth of it The result does not depend on the rounding mode, in which the game differs from the system. Do not
	// change the mode here: fegetround sees only the x87 unit
	for (int32 i = 0; i < 256; i++) {
		double w[4], sum = 0.0;
		for (int32 k = 0; k < 4; k++) {
			double x = k - 1 - i / 256.0;
			w[k] = exp(-x * x * 1.56);
			sum += w[k];
		}
		for (int32 k = 0; k < 4; k++)
			gKernel[i][k] = (int16)floor(w[k] / sum * 32767.0 + 0.5);
	}
}

static void
NextBlock(int32 number, tSpuVoice &v)
{
	v.current = v.next;
	const uint8 *block = gSpu.memory + v.current;
	if (gSpu.irqOn && number >= SPU_CORE_VOICES && v.current == gSpu.irqAddress) {
		gSpu.irqHappened = true;
		gSpu.irqOn = false; // until the program switches it on again
	}
	if (block[1] & ADPCM_LOOP_START)
		v.loop = v.current;
	AdpcmDecode(block, v.state, v.samples);
	v.index = 0;
	v.next = (v.current + ADPCM_BLOCK) & (SPU_MEMORY - 1);
}

static void
Envelope(tSpuVoice &v)
{
	int32 rate = 0, target = 0;
	bool exponential = false, down = true;
	switch (v.phase) {
	case ENV_ATTACK:
		rate = v.adsr1 >> 8 & 0x7F;
		exponential = v.adsr1 >> 15;
		down = false;
		break;
	case ENV_DECAY:
		rate = (v.adsr1 >> 4 & 15) << 2;
		exponential = true;
		target = ((v.adsr1 & 15) + 1) * 0x800;
		break;
	case ENV_SUSTAIN:
		rate = v.adsr2 >> 6 & 0x7F;
		exponential = v.adsr2 >> 15;
		down = v.adsr2 >> 14 & 1;
		break;
	case ENV_RELEASE:
		rate = (v.adsr2 & 31) << 2;
		exponential = v.adsr2 >> 5 & 1;
		break;
	}
	if (v.phase == ENV_DECAY && v.envelope <= target) {
		v.phase = ENV_SUSTAIN;
		return;
	}
	if (rate == 0x7F || --v.wait > 0)
		return;
	int32 shift = rate >> 2;
	int32 step = down ? (rate & 3) - 8 : 7 - (rate & 3);
	v.wait = shift > 11 ? 1 << (shift - 11) : 1;
	if (shift < 11)
		step *= 1 << (11 - shift);
	if (exponential) {
		if (down)
			step = step * v.envelope >> 15;
		else if (v.envelope > 0x6000)
			v.wait *= 4;
	}
	v.envelope += step;
	if (v.envelope >= 0x7FFF) {
		v.envelope = 0x7FFF;
		if (v.phase == ENV_ATTACK) {
			v.phase = ENV_DECAY;
			v.wait = 0;
		}
	}
	if (v.envelope <= 0) {
		v.envelope = 0;
		if (v.phase == ENV_RELEASE)
			v.phase = ENV_OFF;
	}
}

static int32
VoiceTick(int32 number, tSpuVoice &v)
{
	v.fraction += v.pitch < 0x3FFF ? v.pitch : 0x3FFF;
	while (v.fraction >= 0x1000) {
		v.fraction -= 0x1000;
		if (v.index == ADPCM_SAMPLES) {
			uint8 flags = gSpu.memory[v.current + 1];
			if (flags & ADPCM_END) {
				v.next = v.loop;
				if (!(flags & ADPCM_REPEAT)) { // the sound is over
					v.phase = ENV_OFF;
					v.envelope = 0;
					return 0;
				}
			}
			NextBlock(number, v);
		}
		v.history[0] = v.history[1];
		v.history[1] = v.history[2];
		v.history[2] = v.history[3];
		v.history[3] = v.samples[v.index++];
	}
	const int16 *w = gKernel[v.fraction >> 4];
	int32 x = (v.history[0] * w[0] + v.history[1] * w[1] + v.history[2] * w[2] + v.history[3] * w[3]) >> 15;
	Envelope(v);
	return x * v.envelope >> 15;
}

void
SpuKeyOn(int32 core, uint32 voices)
{
	for (int32 i = 0; i < SPU_CORE_VOICES; i++) {
		if (!(voices & 1 << i))
			continue;
		int32 number = core * SPU_CORE_VOICES + i;
		tSpuVoice &v = gSpu.voices[number];
		v.next = v.loop = v.start;
		v.state.last = v.state.last2 = 0;
		memset(v.history, 0, sizeof(v.history));
		v.fraction = 0;
		v.envelope = 0;
		v.phase = ENV_ATTACK;
		v.wait = 0;
		NextBlock(number, v);
	}
}

void
SpuKeyOff(int32 core, uint32 voices)
{
	for (int32 i = 0; i < SPU_CORE_VOICES; i++) {
		tSpuVoice &v = gSpu.voices[core * SPU_CORE_VOICES + i];
		if (voices & 1 << i && v.phase != ENV_OFF && v.phase != ENV_RELEASE) {
			v.phase = ENV_RELEASE;
			v.wait = 0;
		}
	}
}

bool gSpuLimiter;

static void
Limit(
	int32 *left, int32 *right) // the sound comes AHEAD frames later, so the volume is down when the loud place arrives
{
	enum { AHEAD = 64 };
	const float MOST = 32000.0f, RELEASE = 1.0f / 9600.0f; // back in some 0.2 seconds
	static int32 kept[AHEAD][2];
	static float gain = 1.0f, goal = 1.0f, step;
	static uint32 at, hold;
	const int32 l = *left < 0 ? -*left : *left, r = *right < 0 ? -*right : *right;
	const float loud = l > r ? l : r;
	if (loud * goal > MOST) {
		goal = MOST / loud;
		const float needed = (goal - gain) / AHEAD;
		if (needed < step)
			step = needed;
		hold = AHEAD + 1;
	} else if (loud * goal > MOST * 0.98f)
		hold = AHEAD + 1;
	if (gain > goal) {
		gain += step;
		if (gain <= goal) {
			gain = goal;
			step = 0.0f;
		}
	}
	if (hold > 0)
		hold--;
	else if (gain < 1.0f) {
		gain += (1.0f - gain) * RELEASE + 1e-7f;
		if (gain > 1.0f)
			gain = 1.0f;
		goal = gain;
		step = 0.0f;
	}
	int32 *place = kept[at++ % AHEAD];
	const int32 outLeft = (int32)(place[0] * gain), outRight = (int32)(place[1] * gain);
	place[0] = *left;
	place[1] = *right;
	*left = Clamp16(outLeft);
	*right = Clamp16(outRight);
}

void
SpuTick(int32 *left, int32 *right)
{
	int32 sum[2] = { 0, 0 };
	for (int32 core = 0; core < 2; core++) { // what the first core gives goes into the second one
		for (int32 i = 0; i < SPU_CORE_VOICES; i++) {
			int32 number = core * SPU_CORE_VOICES + i;
			tSpuVoice &v = gSpu.voices[number];
			if (v.phase == ENV_OFF)
				continue;
			int32 x = VoiceTick(number, v);
			sum[0] += x * (int16)(v.volumeLeft << 1) >> 15;
			sum[1] += x * (int16)(v.volumeRight << 1) >> 15;
		}
		if (gSpuLimiter) {
			sum[0] = (int64_t)sum[0] * (int16)(gSpu.masterLeft[core] << 1) >> 15;
			sum[1] = (int64_t)sum[1] * (int16)(gSpu.masterRight[core] << 1) >> 15;
			continue;
		}
		sum[0] = Clamp16(sum[0]) * (int16)(gSpu.masterLeft[core] << 1) >> 15;
		sum[1] = Clamp16(sum[1]) * (int16)(gSpu.masterRight[core] << 1) >> 15;
	}
	*left = sum[0];
	*right = sum[1];
	if (gSpuLimiter)
		Limit(left, right);
}
