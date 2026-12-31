#define _FILE_OFFSET_BITS 64
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "../winfiles.h"
#include "host.h"
#include "audiolib.h"

// A read has been asked for and will be done when the drive of the PS2 would have finished it: the system can fetch the
// data now, so that the thread of the sound does not wait for it
static void
WillRead(int32 file, uint32 offset, uint32 bytes)
{
#ifdef POSIX_FADV_WILLNEED
	posix_fadvise(file, offset, bytes, POSIX_FADV_WILLNEED);
#endif
}

enum {
	CALL_TABLE = 0xB0000,
	TABLE_WORDS = 0x5A4 / 4,
	FIRST_SAMPLE = 9,
	NUM_HOST_CHANNELS = 44
}; // the table of all channels, tChannelTable in game/sampman.h
static const char *gDataDirectory;
static const char *(*gPathOf)(const char *);
static uint64 gMixed;  // frames given to the library
static FILE *gWav, *gCalls;
static uint32 gWavBytes;

static int32
OpenFile(const char *name, uint32 *size) // "\\AUDIO\\MUSIC\\HEAD.VB;1"
{
	char path[1024];
	if (gPathOf) {
		const char *known = gPathOf(name);
		if (known == nil)
			return -1;
		snprintf(path, sizeof(path), "%s", known);
	} else {
		snprintf(path, sizeof(path), "%s%s", gDataDirectory, name);
		for (char *c = path; *c; c++)
			if (*c == '\\')
				*c = '/';
			else if (*c == ';') {
				*c = '\0';
				break;
			}
	}
	struct stat st;
	int file = open(path, O_RDONLY | O_CLOEXEC);
	if (file < 0)
		return -1;
	if (fstat(file, &st) < 0) {
		close(file);
		return -1;
	}
	*size = st.st_size;
	return file;
}
static int32
ReadFile(int32 file, uint32 offset, void *buffer, uint32 bytes)
{
	ssize_t n = pread(file, buffer, bytes, offset);
	return n < 0 ? 0 : n;
}
static void
Message(const char *text)
{
	if (gCalls)
		fprintf(gCalls, "# %s\n", text);
}

static void
WavHeader()
{
	uint32 h[11] = { 0x46464952, 36 + gWavBytes, 0x45564157, 0x20746D66, 16, 1 | 2 << 16, AUDIO_RATE, AUDIO_RATE * 4,
		4 | 16 << 16, 0x61746164, gWavBytes };
	fseek(gWav, 0, SEEK_SET);
	fwrite(h, 4, 11, gWav);
	fseek(gWav, 0, SEEK_END);
}

void
SoundHostMix(uint64 now, int16 *sound)
{
	static int16 buffer[2 * 1024];
	while (gMixed < now) {
		int32 n = now - gMixed < 1024 ? now - gMixed : 1024;
		int16 *out = sound ? sound : gWav ? buffer : nil;
		AudioMix(out, n);
		if (sound)
			sound += 2 * n;
		gMixed += n;
		if (gWav) {
			uint32 second = gWavBytes / (AUDIO_RATE * 4);
			fwrite(out, 4, n, gWav);
			gWavBytes += n * 4;
			if (gWavBytes / (AUDIO_RATE * 4) != second) { // so that the file is right when the program is stopped
				WavHeader();
				fflush(gWav);
			}
		}
	}
}

void
SoundHostClose()
{
	if (gWav) {
		WavHeader();
		fclose(gWav);
	}
	if (gCalls)
		fclose(gCalls);
	gWav = gCalls = nil;
}

static void
ListTable(uint32 picture, const uint32 *t) // only what changes: channels that start or stop; the rest as a sum
{
	uint32 sum = 2166136261u;
	for (int32 i = 0; i < TABLE_WORDS; i++)
		sum = (sum ^ t[i]) * 16777619u;
	fprintf(gCalls, "%u table %08x", picture, sum);
	for (int32 i = 0; i < NUM_HOST_CHANNELS; i++) {
		const int32 word = i / 24, bit = i % 24;
		if (t[5 + word] >> bit & 1)
			fprintf(gCalls, " stop %d", i);
		if (t[3 + word] >> bit & 1) {
			const uint32 *c =
				t + FIRST_SAMPLE + i; // sample, bank, type, loop, frequency, pan, volume: one array after the other
			fprintf(gCalls, " start %d(sample %d bank %d loop %d freq %d pan %d vol %d)", i, c[0], c[NUM_HOST_CHANNELS],
				c[3 * NUM_HOST_CHANNELS], c[4 * NUM_HOST_CHANNELS], c[5 * NUM_HOST_CHANNELS], c[6 * NUM_HOST_CHANNELS]);
		}
	}
	fputc('\n', gCalls);
}

int32
SoundHostCall(uint64 now, uint32 picture, uint32 server, uint32 command, const void *send, void *receive)
{
	SoundHostMix(now);
	uint32 arg;
	memcpy(&arg, send, 4);
	if (gCalls && command == CALL_TABLE)
		ListTable(picture, (const uint32 *)send);
	int32 frames = AudioRpc(server, command, send, receive);
	if (gCalls && command != CALL_TABLE) {
		fprintf(gCalls, "%u %s %x (%x) = %x", picture, server == AUDIO_SERVER_MUSIC ? "music" : "sample", command, arg,
			*(const uint32 *)receive);
		if (frames)
			fprintf(gCalls, " after %d frames", frames);
		fputc('\n', gCalls);
	}
	return frames;
}

bool
SoundHostInit(const tSoundHost *host)
{
	gDataDirectory = host->data ? host->data : "";
	gPathOf = host->path;
	gMixed = 0;
	gWavBytes = 0;
	if (host->calls && *host->calls) {
		if ((gCalls = fopen(host->calls, "w")) == nil)
			return false;
		setvbuf(gCalls, nil, _IOLBF, 1 << 16); // the programs end without closing files
	}
	if (host->wav && *host->wav) {
		if ((gWav = fopen(host->wav, "wb")) == nil)
			return false;
		WavHeader();
	}
	tAudioConfig config = { OpenFile, ReadFile, Message, 0, 0, WillRead };
	return AudioInit(&config);
}
