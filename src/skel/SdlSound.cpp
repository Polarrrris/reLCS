#include <SDL.h>
#include <stdlib.h>
#include <string.h>
#include "sdlsound.h"
#include "audio/audiolib.h"
#include "audio/host.h"
#include "audio/spu2.h"

enum {
	DEVICE_FRAMES = 1024
}; // 21 ms. The library works in steps of its own (448 ms for the music), one picture of the game is 33 ms

static SDL_AudioDeviceID gDevice;
static SDL_mutex *gLock; // the library knows no threads: AudioMix comes from the thread of the device, the calls from
							// that of the game
static bool gPaused;
static SDL_AudioStream
	*gStream; // turns the 48000 Hz of the library into what the device has, see LCS_AUDIO_RATE; nil: the same
static int32 gRate, gFrames; // of the device, and of one block
static SDL_atomic_t gVolume;
static uint64 gDeviceTime; // frames given to the device, under gLock
static struct {
	uint32 blocks, late, empty;
	uint64 longest, longestAt, last, longestPause;
} gFill; // empty: the device came so late that it had nothing left to play.	// late: took longer than the block
																									// lasts, one hears a gap. longest: in ticks of SDL_GetPerformanceCounter
static void (*gLog)(const char *text);

static void
Log(const char *what, const char *why)
{
	char text[512];
	if (gLog) {
		SDL_snprintf(text, sizeof(text), "sound: %s: %s", what, why);
		gLog(text);
	}
}

enum { PIECE = 256 };
static void
MixPieces(int16 *out, int32 frames) // the game never waits longer than one piece takes
{
	for (int32 n; frames > 0; frames -= n, out += 2 * n) {
		n = frames < PIECE ? frames : PIECE;
		SDL_LockMutex(gLock);
		gDeviceTime += n;
		SoundHostMix(gDeviceTime, out);
		SDL_UnlockMutex(gLock);
	}
}

static void SDLCALL
Fill(void *, Uint8 *stream, int bytes)
{
	const uint64 begin = SDL_GetPerformanceCounter();
	int16 *out = (int16 *)stream;
	const int32 frames = bytes / 4;
	if (gFill.last) {
		const uint64 pause = begin - gFill.last;
		if (pause > gFill.longestPause)
			gFill.longestPause = pause;
		gFill.empty += pause * gRate > (uint64)frames * 2 * SDL_GetPerformanceFrequency(); // two blocks is what it has
	}
	gFill.last = begin;
	if (gStream == nil)
		MixPieces(out, frames);
	else {
		static int16 piece[2 * PIECE];
		while (SDL_AudioStreamAvailable(gStream) < bytes) {
			MixPieces(piece, PIECE);
			if (SDL_AudioStreamPut(gStream, piece, sizeof(piece)) < 0)
				break;
		}
		const int got = SDL_AudioStreamGet(gStream, stream, bytes);
		if (got < bytes)
			memset(stream + (got > 0 ? got : 0), 0, bytes - (got > 0 ? got : 0));
	}
	const int32 volume = SDL_AtomicGet(&gVolume);
	if (volume != 256)
		for (int32 i = 0; i < 2 * frames; i++)
			out[i] = out[i] * volume >> 8;
	const uint64 took = SDL_GetPerformanceCounter() - begin;
	gFill.blocks++;
	gFill.late += took * gRate > (uint64)frames * SDL_GetPerformanceFrequency();
	if (took > gFill.longest) {
		gFill.longest = took;
		gFill.longestAt = gDeviceTime;
	}
}

// ALSA without SDL, for LCS_AUDIO_BUFFER: SDL always takes the smallest buffer, two blocks, and on a handheld one is
// late now and then
typedef struct snd_pcm snd_pcm_t;
typedef struct snd_pcm_hw_params snd_pcm_hw_params_t;
static struct {
	void *library;
	snd_pcm_t *pcm;
	SDL_Thread *thread;
	SDL_atomic_t quit, pause;
	int32 gaps;
	bool busy; // another program has the device
	long (*write)(snd_pcm_t *, const void *, unsigned long);
	int (*recover)(snd_pcm_t *, int, int), (*close)(snd_pcm_t *);
} gAlsa;

static int SDLCALL
AlsaThread(void *)
{
	SDL_SetThreadPriority(SDL_THREAD_PRIORITY_HIGH);
	int16 *block = (int16 *)SDL_calloc(gFrames, 4);
	while (block && !SDL_AtomicGet(&gAlsa.quit)) {
		if (SDL_AtomicGet(&gAlsa.pause)) {
			SDL_memset(block, 0, gFrames * 4);
			gFill.last = 0;
		} else
			Fill(nil, (Uint8 *)block, gFrames * 4);
		for (int32 done = 0; done < gFrames && !SDL_AtomicGet(&gAlsa.quit);) {
			const long n = gAlsa.write(gAlsa.pcm, block + 2 * done, gFrames - done);
			if (n >= 0)
				done += n;
			else {
				gAlsa.gaps++;
				if (gAlsa.recover(gAlsa.pcm, n, 1) < 0)
					SDL_Delay(20);
			}
		}
	}
	SDL_free(block);
	return 0;
}

static bool
OpenAlsa(const char *name, int32 buffer)
{
	if ((gAlsa.library = SDL_LoadObject("libasound.so.2")) == nil)
		return false;
#define ALSA(result, function, ...) \
	result (*function)(__VA_ARGS__) = (result (*)(__VA_ARGS__))SDL_LoadFunction(gAlsa.library, "snd_pcm_" #function)
	ALSA(int, open, snd_pcm_t **, const char *, int, int);
	ALSA(int, hw_params_malloc, snd_pcm_hw_params_t **);
	ALSA(void, hw_params_free, snd_pcm_hw_params_t *);
	ALSA(int, hw_params_any, snd_pcm_t *, snd_pcm_hw_params_t *);
	ALSA(int, hw_params_set_access, snd_pcm_t *, snd_pcm_hw_params_t *, int);
	ALSA(int, hw_params_set_format, snd_pcm_t *, snd_pcm_hw_params_t *, int);
	ALSA(int, hw_params_set_channels, snd_pcm_t *, snd_pcm_hw_params_t *, unsigned int);
	ALSA(int, hw_params_set_rate, snd_pcm_t *, snd_pcm_hw_params_t *, unsigned int, int);
	ALSA(int, hw_params_set_period_size_near, snd_pcm_t *, snd_pcm_hw_params_t *, unsigned long *, int *);
	ALSA(int, hw_params_set_buffer_size_near, snd_pcm_t *, snd_pcm_hw_params_t *, unsigned long *);
	ALSA(int, hw_params, snd_pcm_t *, snd_pcm_hw_params_t *);
	gAlsa.write = (long (*)(snd_pcm_t *, const void *, unsigned long))SDL_LoadFunction(gAlsa.library, "snd_pcm_writei");
	gAlsa.recover = (int (*)(snd_pcm_t *, int, int))SDL_LoadFunction(gAlsa.library, "snd_pcm_recover");
	gAlsa.close = (int (*)(snd_pcm_t *))SDL_LoadFunction(gAlsa.library, "snd_pcm_close");
#undef ALSA
	snd_pcm_hw_params_t *params = nil;
	unsigned long frames = gFrames, size = buffer;
	const int PLAYBACK = 0, INTERLEAVED = 3, S16_LE = 2;
	const int BUSY = -16; // -EBUSY
	int opened = -1;
	gAlsa.busy = false;
	bool ok = open && hw_params_malloc && hw_params_free && hw_params_any && hw_params_set_access &&
		hw_params_set_format && hw_params_set_channels && hw_params_set_rate && hw_params_set_period_size_near &&
		hw_params_set_buffer_size_near && hw_params && gAlsa.write && gAlsa.recover && gAlsa.close &&
		(opened = open(&gAlsa.pcm, name ? name : "default", PLAYBACK, 0)) >= 0;
	gAlsa.busy = opened == BUSY;
	if (ok) {
		ok = hw_params_malloc(&params) >= 0 && hw_params_any(gAlsa.pcm, params) >= 0 &&
			hw_params_set_access(gAlsa.pcm, params, INTERLEAVED) >= 0 &&
			hw_params_set_format(gAlsa.pcm, params, S16_LE) >= 0 && hw_params_set_channels(gAlsa.pcm, params, 2) >= 0 &&
			hw_params_set_rate(gAlsa.pcm, params, gRate, 0) >= 0 &&
			hw_params_set_period_size_near(gAlsa.pcm, params, &frames, nil) >= 0 &&
			hw_params_set_buffer_size_near(gAlsa.pcm, params, &size) >= 0 && hw_params(gAlsa.pcm, params) >= 0;
		if (params)
			hw_params_free(params);
		if (ok) {
			gFrames = frames;
			char text[80];
			SDL_snprintf(text, sizeof(text), "%d Hz, blocks of %d, buffer %d", gRate, gFrames, (int32)size);
			Log("ALSA", text);
			SDL_AtomicSet(&gAlsa.quit, 0);
			SDL_AtomicSet(&gAlsa.pause, 0);
			ok = (gAlsa.thread = SDL_CreateThread(AlsaThread, "sound", nil)) != nil;
		}
		if (!ok)
			gAlsa.close(gAlsa.pcm);
	}
	if (!ok) {
		SDL_UnloadObject(gAlsa.library);
		gAlsa.library = nil;
	}
	return ok;
}

bool
SkelAudioInit(const tSkelAudio *config)
{
	gLog = config->log;
	SDL_AtomicSet(&gVolume,
		getenv(GAME_ENV "VOLUME") ? SDL_clamp(atoi(getenv(GAME_ENV "VOLUME")), 0, 256)
								  : 256); // 0: tests with a device, without noise
	gDeviceTime = 0;
	gPaused = false;
	gSpuLimiter = config->device && !getenv(GAME_ENV "NOLIMITER");
	tSoundHost host = { config->data, config->wav, config->calls, config->path };
	if (!SoundHostInit(&host))
		return false;
	if (!config->device)
		return true;
	if (SDL_InitSubSystem(SDL_INIT_AUDIO) < 0) {
		Log("no sound", SDL_GetError());
		return true;
	}
	SDL_AudioSpec want, have;
	SDL_zero(want);
	// Handhelds: ALSA mixes at 44100 Hz and has only its coarsest converter
	const char *rate = getenv(GAME_ENV "AUDIO_RATE");
	gRate = rate && atoi(rate) >= 8000 && atoi(rate) <= 192000 ? atoi(rate) : AUDIO_RATE;
	want.freq = gRate;
	want.format = AUDIO_S16SYS;
	want.channels = 2;
	want.samples = gFrames = DEVICE_FRAMES;
	if (gRate != AUDIO_RATE)
		gStream = SDL_NewAudioStream(AUDIO_S16SYS, 2, AUDIO_RATE, AUDIO_S16SYS, 2, gRate);
	want.callback = Fill;
	gLock = SDL_CreateMutex();
	const char *buffer = getenv(GAME_ENV "AUDIO_BUFFER");
	const bool alsa = buffer && atoi(buffer) >= 2 * gFrames;
	// The program before this one (the menu of a handheld) may still have the device. With one try the game stayed
	// silent all the time then; as in reVC: up to 3 seconds
	enum { TRIES = 30, PAUSE = 100 };
	for (int32 tries = 0; gLock && tries < TRIES; tries++) {
		if (tries) {
			if (tries == 1)
				Log("the device does not open, trying again", alsa && gAlsa.busy ? "busy" : SDL_GetError());
			SDL_Delay(PAUSE);
		}
		if (alsa && OpenAlsa(config->deviceName, atoi(buffer)))
			return true;
		if (alsa && gAlsa.busy && tries < TRIES - 1)
			continue;
		gDevice = SDL_OpenAudioDevice(config->deviceName, 0, &want, &have,
			0); // no changes allowed: SDL converts if the device wants something else
		if (gDevice)
			break;
	}
	if (gDevice == 0) {
		Log("no sound", SDL_GetError());
		if (gLock)
			SDL_DestroyMutex(gLock);
		gLock = nil;
		SDL_QuitSubSystem(SDL_INIT_AUDIO);
		return true;
	}
	SDL_PauseAudioDevice(gDevice, 0);
	return true;
}

bool
SkelAudioHasDevice()
{
	return gDevice != 0 || gAlsa.thread;
}

int32
SkelAudioCall(uint64 now, uint32 picture, uint32 server, uint32 command, const void *send, void *receive)
{
	if (!SkelAudioHasDevice())
		return SoundHostCall(now, picture, server, command, send, receive);
	SDL_LockMutex(gLock);
	const uint64 start = gDeviceTime;
	const int32 frames = SoundHostCall(start, picture, server, command, send, receive);
	SDL_UnlockMutex(gLock);
	// The library is `frames` ahead now and has kept their sound. The game goes on when the device has taken it, else
	// every later sound would be late. Not longer than twice the time: a device that has been pulled out must not stop
	// the game
	const uint32 begin = SDL_GetTicks();
	for (bool wait = frames > 0; wait;) {
		SDL_Delay(1);
		SDL_LockMutex(gLock);
		wait = gDeviceTime < start + frames;
		SDL_UnlockMutex(gLock);
		if (SDL_GetTicks() - begin > (uint32)frames * 2 / (AUDIO_RATE / 1000) + 100)
			break;
	}
	return 0;
}

void
SkelAudioPause(bool pause)
{
	if (SkelAudioHasDevice() && pause != gPaused) {
		if (gAlsa.thread)
			SDL_AtomicSet(&gAlsa.pause, pause);
		else {
			SDL_PauseAudioDevice(gDevice, pause);
			gFill.last = 0;
		}
		gPaused = pause;
	}
}
void
SkelAudioSetVolume(int32 volume)
{
	SDL_AtomicSet(&gVolume, volume < 0 ? 0 : volume > 256 ? 256 : volume);
}

void
SkelAudioShutdown()
{
	if (SkelAudioHasDevice()) {
		if (gAlsa.thread) {
			SDL_AtomicSet(&gAlsa.quit, 1);
			SDL_WaitThread(gAlsa.thread, nil);
			gAlsa.thread = nil;
			gAlsa.close(gAlsa.pcm);
			SDL_UnloadObject(gAlsa.library);
			gFill.empty = gAlsa.gaps; // known here
		} else
			SDL_CloseAudioDevice(gDevice); // waits for the callback
		gDevice = 0;
		if (gStream)
			SDL_FreeAudioStream(gStream);
		gStream = nil;
		char text[200];
		SDL_snprintf(text, sizeof(text),
			"%u blocks, %u too late, %u times empty (longest pause %.1f ms), the longest took %.2f ms of %.1f, at %.1f s",
			gFill.blocks, gFill.late, gFill.empty, gFill.longestPause * 1000.0 / SDL_GetPerformanceFrequency(),
			gFill.longest * 1000.0 / SDL_GetPerformanceFrequency(), gFrames * 1000.0 / gRate,
			(double)gFill.longestAt / AUDIO_RATE);
		Log("end", text);
		SDL_DestroyMutex(gLock);
		gLock = nil;
		SDL_QuitSubSystem(SDL_INIT_AUDIO);
	}
	SoundHostClose();
}
