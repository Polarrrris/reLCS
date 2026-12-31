// The two sound programs of the second processor: their calls go to the sound library (audio/, notes/audio.md).
// Real clock (pc): the sound device gives the time. Virtual clock (pc-ref, tests): no device, the sound goes on with
// gNow and every run is the same. LCS_WAV=FILE writes what is heard, LCS_CALLS=FILE a list of the calls
// (pc/audio/compare.sh)
#include "skel.h"
#include "audio/audiolib.h"
#include "audio/host.h"
#ifdef LCS_SDL
#include "sdlsound.h"
static void
SoundLog(const char *text)
{
	PlatformLog("%s\n", text);
}
#endif

const uint64 CYCLES_PER_FRAME = CYCLES_PER_MS / 48; // of 48 kHz: 3072

void
SoundInit(const char *directory)
{
	sNormalFloats normal; // also for the thread of the device
#ifdef LCS_SDL
	const tSkelAudio config = { directory, gRealTime, getenv(GAME_ENV "AUDIO_DEVICE"), getenv(GAME_ENV "WAV"),
		getenv(GAME_ENV "CALLS"), SoundLog, DiscPath };
	const bool ok = SkelAudioInit(&config);
#else
	const tSoundHost config = { directory, getenv(GAME_ENV "WAV"), getenv(GAME_ENV "CALLS"), DiscPath };
	const bool ok = SoundHostInit(&config);
#endif
	if (!ok)
		PlatformFail(
			"no sound library: a file in AUDIO on the disc is missing, or LCS_WAV or LCS_CALLS cannot be written");
}

static void
Call(uint32 server, uint32 function, const void *send, void *receive)
{
	int32 frames;
	const uint64 from = StopClock();
	{
		sNormalFloats normal;
#ifdef LCS_SDL
		frames = SkelAudioCall(gNow / CYCLES_PER_FRAME, gNumPictures, server, function, send, receive);
#else
		frames = SoundHostCall(gNow / CYCLES_PER_FRAME, gNumPictures, server, function, send, receive);
#endif
	}
	gStops.sound += StopClock() - from;
	if (frames > 0) // the game stands still so long
		PlatformAdvance(frames * CYCLES_PER_FRAME);
}
void
SampleRpc(uint32 function, const void *send, void *receive)
{
	Call(AUDIO_SERVER_SAMPLES, function, send, receive);
}
void
StreamRpc(uint32 function, const void *send, void *receive)
{
	Call(AUDIO_SERVER_MUSIC, function, send, receive);
}

void
SoundExit()
{
	sNormalFloats normal;
#ifdef LCS_SDL
	SkelAudioShutdown();
#else
	SoundHostClose();
#endif
}
