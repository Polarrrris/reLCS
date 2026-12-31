// What MODULES/CDSTREAM.IRX does with the sound: two RPC servers, the thread of the music (0x22E4), the thread of the
// channels (0x46B0) and the one that loads samples (0x51E4). Numbers behind the functions: addresses in the module,
// notes/audio.md. The third server (files, 0x65686577) belongs to the disc. Times of our own (assumptions): the drive
// (audio.h), TRANSFER for copies into the memory of the sound chip. Everything else follows from the sound itself
#include "audiolib.h"
#include "spu2.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
template<class T> static inline T
Min(const T &a, const T &b)
{
	return a < b ? a : b;
}
template<class T> static inline T
Max(const T &a, const T &b)
{
	return a > b ? a : b;
}

enum { SECTOR = 2048, VBLANK = 801, TRANSFER = 48 }; // TRANSFER: frames for 8 KB
enum { NUM_FILES = 65, NUM_BANKS = 67, NUM_SAMPLES = 5661, NUM_GAME_CHANNELS = 44 };
enum { MUSIC_VOICE_LEFT = 46, MUSIC_VOICE_RIGHT = 47, MUSIC_PITCH = 0xAAA }; // 32 kHz
enum { STREAM_BUFFER = 0x40000, STREAM_PART = 0x2000, LOAD_SECTORS = 0x41, LOAD_BYTES = LOAD_SECTORS * SECTOR };
enum { // the memory of the sound chip
	SPU_MUSIC_LEFT = 0x5010,
	SPU_MUSIC_RIGHT = 0x9010,
	SPU_VEHICLE_BANK = 0xD010,
	SPU_BUILDING_BANK = 0x26810,
	SPU_BUILDING_SIZE = 0x4800,
	SPU_COMMENTS = 0x2F810,
	SPU_COMMENT_SIZE = 0x5000,
	SPU_MISSION_0 = 0x52810,
	SPU_MISSION_1 = 0x5D810,
	SPU_PED_BANK = 0x68810,
	SPU_MISSION_2 = 0x6F010,
	SPU_MISSION_3 = 0x70010,
	SPU_MISSION_4 = 0x71010,
	SPU_MAIN_BANK = 0x78810
};
enum { VAG_HEADER = 0x30 }; // stands before every sample and is loaded with it

static const char *const gMusicNames[NUM_FILES] = { // 0x5884
	"MUSIC\\HEAD", "MUSIC\\DOUBLE", "MUSIC\\KJAH", "MUSIC\\RISE", "MUSIC\\LIPS", "MUSIC\\MUNDO", "MUSIC\\MSX",
	"MUSIC\\FLASH", "MUSIC\\LCJ", "MUSIC\\LCFR", "MUSIC\\CITY", "MUSIC\\WATER", "MUSIC\\SAWMILL", "MUSIC\\CITY",
	"MUSIC\\WATER", "MUSIC\\WATER", "MUSIC\\CITY", "MUSIC\\CITY", "MUSIC\\CITY", "MUSIC\\CITY", "MUSIC\\CITY",
	"MUSIC\\CITY", "MUSIC\\CITY", "MUSIC\\POLICE", "MUSIC\\TAXI", "NEWS\\NEWS_A", "NEWS\\NEWS_B", "NEWS\\NEWS_C",
	"NEWS\\NEWS_D", "NEWS\\NEWS_E", "NEWS\\NEWS_F", "NEWS\\NEWS_G", "NEWS\\NEWS_H", "NEWS\\NEWS_I", "NEWS\\NEWS_J",
	"NEWS\\NEWS_K", "NEWS\\NEWS_L", "NEWS\\NEWS_M", "NEWS\\NEWS_N", "CUTSCENE\\BIKER", "CUTSCENE\\BONEVOY",
	"CUTSCENE\\CAMPAIN", "CUTSCENE\\CASHCHP", "CUTSCENE\\CONTBAN", "CUTSCENE\\CRAZY69", "CUTSCENE\\CRAZY69",
	"CUTSCENE\\DEADLY", "CUTSCENE\\DONPROB", "CUTSCENE\\DRIVNMR", "CUTSCENE\\ELECTON", "CUTSCENE\\FINAL",
	"CUTSCENE\\FINAL_2", "CUTSCENE\\HOMSWET", "CUTSCENE\\HOTWHEL", "CUTSCENE\\KIDNAPP", "CUTSCENE\\LANDGRB",
	"CUTSCENE\\MORGUE", "CUTSCENE\\OVERDOS", "CUTSCENE\\RUFJUST", "CUTSCENE\\SAYONAR", "CUTSCENE\\SICILAN",
	"CUTSCENE\\THEOFER", "CUTSCENE\\INTRO", "MUSIC\\FINALE", "MUSIC\\MISCOM2"
};
struct tFile {
	int32 handle;
	uint32 size;
};

static tAudioConfig gConfig;
static uint32 gTime;
static int32
CopyFrames(int32 bytes)
{
	return (bytes * TRANSFER + 0x1FFF) / 0x2000;
}
static uint32
NextVblank()
{
	return (gTime / VBLANK + 1) * VBLANK;
} // WaitVblankEnd
static void
Log(const char *text)
{
	if (gConfig.log)
		gConfig.log(text);
}
static bool
OpenFile(tFile &f, const char *format, const char *name)
{
	char path[64];
	snprintf(path, sizeof(path), format, name);
	f.size = 0;
	f.handle = gConfig.open(path, &f.size);
	if (f.handle < 0)
		Log(path);
	return f.handle >= 0;
}

// The drive: one read at a time, in the order of the requests. Two users, as in the module: the music (its channel 2)
// and the samples (channel 3)
enum { DISC_MUSIC, DISC_SAMPLES, NUM_DISC_USERS };
struct tRead {
	bool wanted;
	int32 file;
	uint32 sector, sectors;
	uint8 *to;
};
static struct {
	tRead reads[NUM_DISC_USERS];
	int32 active, second, left; // second: who waits behind the active one
	int32 lastFile;
	uint32 lastSector;
} gDisc;

static void
BeginRead(int32 user)
{
	const tRead &r = gDisc.reads[user];
	gDisc.active = user;
	gDisc.left = r.sectors * AUDIO_RATE / (gConfig.sectorsPerSecond ? gConfig.sectorsPerSecond : AUDIO_SPEED) + 1;
	if (r.file != gDisc.lastFile || r.sector != gDisc.lastSector)
		gDisc.left += gConfig.seekFrames ? gConfig.seekFrames : AUDIO_SEEK;
	if (gConfig.willRead)
		gConfig.willRead(r.file, r.sector * SECTOR, r.sectors * SECTOR);
	gDisc.lastFile = r.file;
	gDisc.lastSector = r.sector + r.sectors;
}
static bool
DiscRead(int32 user, int32 file, uint32 sector, uint32 sectors, uint8 *to) // 0x45C
{
	tRead &r = gDisc.reads[user];
	if (r.wanted)
		return false;
	r.wanted = true;
	r.file = file;
	r.sector = sector;
	r.sectors = sectors;
	r.to = to;
	if (gDisc.active < 0)
		BeginRead(user);
	else
		gDisc.second = user;
	return true;
}
static bool
DiscBusy(int32 user)
{
	return gDisc.reads[user].wanted;
}
static void
DiscTick()
{
	if (gDisc.active < 0 || --gDisc.left > 0)
		return;
	tRead &r = gDisc.reads[gDisc.active];
	uint32 bytes = r.sectors * SECTOR;
	int32 n = gConfig.read(r.file, r.sector * SECTOR, r.to, bytes);
	if (n < 0)
		n = 0;
	if ((uint32)n < bytes) // behind the end of the file; on the disc the next file follows there
		memset(r.to + n, 0, bytes - n);
	r.wanted = false;
	gDisc.active = -1;
	if (gDisc.second >= 0) {
		int32 next = gDisc.second;
		gDisc.second = -1;
		BeginRead(next);
	}
}

// ---- Music ----
enum eMusicStatus { // 0x6AF0. The game sees it through 0x80E00: anything but 0 is "playing"
	MUSIC_IDLE = 0,
	MUSIC_FIRST = 0x1000,
	MUSIC_THIRD = 0x2000,
	MUSIC_LOADED = 0x3000,
	MUSIC_READY = 0x4000,
	MUSIC_PLAYING = 0x5000,
	MUSIC_STOPPING = 0x6000,
	MUSIC_SECOND = 0x7000,
	MUSIC_FOURTH = 0x8000,
	MUSIC_START = 0x80200
};
enum eBufferState { BUFFER_NONE, BUFFER_PLAYING, BUFFER_LOADING, BUFFER_LOADED, BUFFER_EMPTY, BUFFER_WANTED }; // 0x6B04
enum { THREAD_WAITS, THREAD_LOADS, THREAD_COPIES, THREAD_PRELOADED }; // where the thread stands
struct tStreamBuffer {
	uint32 pos, size;
	uint8 *data;
}; // 0x6DF8
static struct {
	int32 status, thread, file, startPos; // 0x6AF0, -, 0x6AFC, 0x6E10
	bool wake, wakeAgain, stop, irqDuringTransfer, volumeChanged, mono, preloading,
		startPreloaded; // 0x6ABC (semaphore, two), 0x6ADC, 0x6B0C, 0x6AD0, 0x6AE4, 0x6AE0, 0x6AE8
	uint32 volume; // 0x6D98: left and right, 16 bits each
	uint32 size, readPos; // 0x6DEC. Read position in the file: the end of what is loaded
	int32 loop; // 0x6DF4
	tStreamBuffer buffers[2];
	int32 states[2];
	int32 current, other; // 0x6B00, the thread's own
	int32 step, half; // 0x6AF8, the thread's own
	uint32 want,
		wantFromStart; // sizes of the read in the background: up to the end of the file, and from its beginning
	int32 loadIndex, loadPart;
	uint32 loadSize;
	bool loadAsked;
	uint32 loadTime; // for THREAD_LOADS
	int32 transfer;
	const uint8 *from;
	uint32 to; // copy to the sound chip under way
	uint32 copied; // time at which the last one ended
	int32 result; // 0x6B18
} gMusic;
static tFile gMusicFiles[NUM_FILES];
static uint8 *gStreamMemory;

static void
WakeMusic() // a signal to a thread that is not waiting is kept, but only one
{
	if (gMusic.thread == THREAD_WAITS && !gMusic.wake)
		gMusic.wake = true;
	else
		gMusic.wakeAgain = true;
}
static uint32
FileLength(uint32 size)
{
	return size * 7 / 256;
} // milliseconds: two channels, 28 samples in 16 bytes, 32 kHz

static void
SetMusicVolume(uint32 volume) // 0x1E2C
{
	gMusic.volume = volume;
	tSpuVoice *v = gSpu.voices;
	uint32 left = volume >> 16;
	uint32 right = volume & 0xFFFF;
	if (gMusic.mono) {
		uint32 both = (left + right) / 3;
		v[MUSIC_VOICE_LEFT].volumeLeft = v[MUSIC_VOICE_LEFT].volumeRight = v[MUSIC_VOICE_RIGHT].volumeLeft =
			v[MUSIC_VOICE_RIGHT].volumeRight = both;
	} else {
		v[MUSIC_VOICE_LEFT].volumeLeft = left;
		v[MUSIC_VOICE_LEFT].volumeRight = 0;
		v[MUSIC_VOICE_RIGHT].volumeLeft = 0;
		v[MUSIC_VOICE_RIGHT].volumeRight = right;
	}
	gSpu.masterLeft[1] = gSpu.masterRight[1] = 0x3FFF;
}
static uint32
MusicLength(int32 file) // 0x1FDC
{
	if ((uint32)file >= NUM_FILES) {
		Log("length of a music file that does not exist");
		return (uint32)-1;
	}
	return FileLength(gMusicFiles[file].size);
}
static int32
MusicPosition() // 0x20AC. Counts what has been copied to the sound chip, so it runs ahead of the ear and goes on in
				// steps
{
	if (gMusic.file == -1)
		return 0;
	int32 pos = gMusic.readPos;
	int32 state = gMusic.states[gMusic.current];
	if (state == BUFFER_PLAYING || state == BUFFER_LOADED) {
		if (gMusic.states[!gMusic.current] == BUFFER_LOADED) {
			pos -= STREAM_BUFFER;
			if (pos < 0)
				pos += gMusic.size;
		}
		if (pos < STREAM_BUFFER)
			pos += gMusic.size;
		pos += gMusic.buffers[gMusic.current].pos - STREAM_BUFFER;
	}
	return (int32)((uint32)pos * 7) / 8 / 32;
}
static int32
StartMusic(int32 file, int32 pos) // 0x142C
{
	if (gMusic.status != MUSIC_IDLE || pos < 0)
		return 0;
	gMusic.file = file;
	gMusic.startPos = pos;
	gMusic.status = MUSIC_START;
	gMusic.wake = true;
	return 1;
}
static int32
StopMusic() // 0x1C58: only asks for it. The thread looks when it wakes up the next time, that is when half of the
			// buffer has been played
{
	if (gMusic.status == MUSIC_IDLE || gMusic.status == MUSIC_STOPPING)
		return -1;
	gMusic.stop = true;
	return 0;
}
static bool
StopWanted() // 0x22B0
{
	if (!gMusic.stop)
		return false;
	gMusic.stop = false;
	gMusic.status = MUSIC_STOPPING;
	return true;
}

// Where to start reading. 32-bit products as in the module: with files over about 90 MB they overflow in the last part
// of an eighth (notes/audio.md)
static void
SeekMusic() // 0x149C
{
	const uint32 size = gMusicFiles[gMusic.file].size;
	const int32 length = MusicLength(gMusic.file);
	gMusic.size = size;
	if (gMusic.startPos >= length)
		gMusic.startPos = 0;
	const int32 second = gMusic.startPos / 1000;
	const int32 seconds = length / 1000;
	const int32 eighth = seconds >> 3;
	uint32 pos = 0;
	if (gMusic.startPos > 0 && eighth > 0) { // the time is cut into 1/2 + 1/4 + 1/8, the rest in proportion
		const int32 sixteenth = size / 2 >> 3; // of the file, an eighth of one channel
		int32 time = 0, place = 0;
		if (second > (seconds >> 1)) {
			time = seconds >> 1;
			place = size / 2 >> 1;
		}
		if (second > time + (seconds >> 2)) {
			time += seconds >> 2;
			place += size / 2 >> 2;
		}
		if (second > time + eighth) {
			time += eighth;
			place += sixteenth;
		}
		pos = (uint32)(place + (int32)((uint32)sixteenth * (uint32)(second - time)) / eighth) * 2;
	}
	if (size - 4 * STREAM_PART < pos)
		pos = 0;
	gMusic.readPos = pos & ~(2 * STREAM_PART - 1);
	for (int32 i = 0; i < 2; i++)
		gMusic.buffers[i].pos = gMusic.buffers[i].size = 0;
	gMusic.startPos = 0;
}
static void
SetUpMusicVoice(int32 voice, uint32 start) // 0x1D14
{
	tSpuVoice &v = gSpu.voices[voice];
	v.volumeLeft = v.volumeRight = 0;
	v.pitch = MUSIC_PITCH;
	v.adsr1 = 0xF;
	v.adsr2 = 0x1FC0;
	v.start = start;
}

static bool
ReadMusic(int32 index, uint32 offset, uint32 sector, uint32 bytes)
{
	return DiscRead(DISC_MUSIC, gMusicFiles[gMusic.file].handle, sector, (bytes + SECTOR - 1) / SECTOR,
		gMusic.buffers[index].data + offset);
}
static void
BeginLoad(int32 index) // 0x17DC, both buffers at the start of a file; the thread waits for the drive here
{
	for (; index < 2; index++) {
		int32 rest = gMusic.size - gMusic.readPos;
		gMusic.states[index] = BUFFER_LOADING;
		if (gMusic.loop && rest < SECTOR) {
			gMusic.readPos = 0;
			rest = gMusic.size;
		}
		if (rest < SECTOR) {
			gMusic.buffers[index].size = 0;
			gMusic.states[index] = BUFFER_EMPTY;
			continue;
		}
		gMusic.loadIndex = index;
		gMusic.loadPart = 0;
		gMusic.loadSize = Min<int32>(rest, STREAM_BUFFER);
		gMusic.readPos = (gMusic.readPos + 8) & ~15;
		gMusic.thread = THREAD_LOADS;
		gMusic.loadTime = 0;
		gMusic.loadAsked = false;
		return;
	}
	gMusic.thread = THREAD_WAITS;
	gMusic.status = MUSIC_FIRST;
	gMusic.wakeAgain = true;
}
static void
ContinueLoad()
{
	const int32 i = gMusic.loadIndex;
	if (!gMusic.loadAsked) {
		if (gMusic.loadPart == 0)
			gMusic.loadAsked = ReadMusic(i, 0, gMusic.readPos / SECTOR, gMusic.loadSize);
		else
			gMusic.loadAsked = ReadMusic(i, gMusic.loadSize, 0, STREAM_BUFFER - gMusic.loadSize);
		return;
	}
	if (gMusic.loadPart == 0) {
		gMusic.buffers[i].size = gMusic.loadSize;
		gMusic.readPos += gMusic.loadSize;
		if (gMusic.readPos >= gMusic.size && gMusic.loop &&
			gMusic.loadSize < STREAM_BUFFER) { // go on with the beginning of the file
			gMusic.readPos = 0;
			gMusic.loadPart = 1;
			gMusic.loadAsked = false;
			gMusic.loadTime = 0;
			return;
		}
	} else {
		gMusic.buffers[i].size = STREAM_BUFFER;
		gMusic.readPos += STREAM_BUFFER - gMusic.loadSize;
	}
	gMusic.states[i] = BUFFER_LOADED;
	BeginLoad(i + 1);
}

static void
CopyToSpu(const uint8 *from, uint32 to)
{
	gMusic.from = from;
	gMusic.to = to;
	gMusic.transfer = TRANSFER;
}
static void
MusicTransferTick()
{
	if (gMusic.transfer && --gMusic.transfer == 0) {
		memcpy(gSpu.memory + gMusic.to, gMusic.from, STREAM_PART);
		gMusic.copied = gTime;
		WakeMusic(); // 0x21B4
	}
}
static void
MarkFirst(uint8 *p)
{
	p[1] = ADPCM_LOOP_START | ADPCM_REPEAT;
	p[ADPCM_BLOCK + 1] = ADPCM_REPEAT;
}

static void
EndMusic() // 0x31AC
{
	gSpu.irqOn = false;
	gMusic.irqDuringTransfer = false;
	for (int32 i = MUSIC_VOICE_LEFT; i <= MUSIC_VOICE_RIGHT; i++)
		gSpu.voices[i].volumeLeft = gSpu.voices[i].volumeRight = 0;
	gMusic.other = 1;
	SpuKeyOff(1, 3 << (MUSIC_VOICE_LEFT - SPU_CORE_VOICES));
	if (gMusic.file >= 0)
		gMusic.file = -1;
	gMusic.states[0] = gMusic.states[1] = BUFFER_NONE;
	gMusic.current = 0;
	gMusic.stop = false;
	gMusic.status = MUSIC_IDLE;
}
static void
KeyOnMusic() // 0x3290
{
	SetMusicVolume(gMusic.volume);
	gSpu.irqOn = true;
	SpuKeyOn(1, 3 << (MUSIC_VOICE_LEFT - SPU_CORE_VOICES));
}

static void
LoadBehind() // 0x237C to 0x2628: the buffer that is not played
{
	const int32 i = gMusic.other;
	tStreamBuffer &current = gMusic.buffers[gMusic.current];
	if (gMusic.states[gMusic.current] == BUFFER_EMPTY && gMusic.readPos >= gMusic.size && current.pos >= current.size)
		gMusic.status = MUSIC_STOPPING; // the last part has only just begun: it is never heard
	if (gMusic.states[i] == BUFFER_WANTED) {
		if ((int32)gMusic.wantFromStart > 0 ? ReadMusic(i, gMusic.want, 0, gMusic.wantFromStart)
											: ReadMusic(i, 0, gMusic.readPos / SECTOR, gMusic.want))
			gMusic.states[i] = BUFFER_LOADING;
	} else if (gMusic.states[i] == BUFFER_LOADING && !DiscBusy(DISC_MUSIC)) {
		tStreamBuffer &b = gMusic.buffers[i];
		b.pos = 0;
		if ((int32)gMusic.wantFromStart > 0) {
			b.size += gMusic.wantFromStart;
			gMusic.readPos = gMusic.wantFromStart;
		} else {
			b.size = gMusic.want;
			gMusic.readPos += gMusic.want;
		}
		gMusic.wantFromStart = 0;
		gMusic.states[i] = BUFFER_LOADED;
		if (gMusic.readPos >= gMusic.size && gMusic.loop) {
			gMusic.readPos = 0;
			gMusic.wantFromStart = STREAM_BUFFER - gMusic.want;
			if ((int32)gMusic.wantFromStart < STREAM_BUFFER)
				gMusic.states[i] = BUFFER_WANTED;
		}
	}
}
static uint8 *
HalfOf(const tStreamBuffer &b) // the loop switched on during a file under 256 KB lets the size of the buffer grow; the
							   // module then plays (and marks) what lies behind its memory
{
	return gStreamMemory + (b.data - gStreamMemory + b.pos) % (2 * STREAM_BUFFER);
}
static void
CopyHalf() // 0x2D94, 0x2F94
{
	tStreamBuffer &b = gMusic.buffers[gMusic.current];
	CopyToSpu(HalfOf(b), (gMusic.step == 1 ? SPU_MUSIC_LEFT : SPU_MUSIC_RIGHT) + gMusic.half * STREAM_PART);
	b.pos += STREAM_PART;
	if (gMusic.step == 2 && gMusic.irqDuringTransfer) {
		gMusic.irqDuringTransfer = false;
		gSpu.irqOn = true;
	}
}
static void
RefillHalf() // 0x2B8C: one half of the ring in the sound chip, left, right, then on to the next one
{
	tStreamBuffer &b = gMusic.buffers[gMusic.current];
	int32 &state = gMusic.states[gMusic.current];
	if (state == BUFFER_LOADED)
		state = BUFFER_PLAYING;
	if (state != BUFFER_PLAYING)
		return;
	if (gMusic.step < 2) {
		if (gMusic.step == 0)
			gSpu.irqOn = false;
		uint8 *p = HalfOf(b);
		MarkFirst(p);
		if (gMusic.half == 0)
			p[STREAM_PART - ADPCM_BLOCK + 1] = ADPCM_REPEAT;
		else {
			p[1] = ADPCM_REPEAT;
			p[STREAM_PART - ADPCM_BLOCK + 1] = ADPCM_REPEAT | ADPCM_END;
		}
		gMusic.step++;
		if (gMusic.transfer) // only if another voice has run into the interrupt address
			gMusic.thread = THREAD_COPIES;
		else
			CopyHalf();
		return;
	}
	gMusic.step = 0;
	gSpu.irqAddress = SPU_MUSIC_LEFT + gMusic.half * STREAM_PART;
	gMusic.half = !gMusic.half;
	if (b.pos >= b.size) {
		const int32 behind = gMusic.states[gMusic.other];
		if (behind == BUFFER_WANTED || behind == BUFFER_LOADING) {
			Log("Previous load hasnt finished");
			b.pos = 0; // the same 7.2 seconds again
		} else {
			state = BUFFER_EMPTY;
			gMusic.other = gMusic.current;
			gMusic.current = !gMusic.current;
			if (gMusic.loop && gMusic.readPos >= gMusic.size)
				gMusic.readPos = 0;
			if (gMusic.readPos < gMusic.size) {
				state = BUFFER_WANTED;
				gMusic.want = Min<int32>(gMusic.size - gMusic.readPos, STREAM_BUFFER);
			}
		}
	}
	gSpu.irqOn = true;
}
static void
FillRing(int32 next) // 0x2714 to 0x2B14: the whole ring before the start, in four parts
{
	tStreamBuffer &b = gMusic.buffers[gMusic.current];
	uint8 *p;
	switch (gMusic.status) {
	case MUSIC_FIRST:
	case MUSIC_THIRD:
		if (gMusic.status == MUSIC_FIRST) {
			gMusic.half = 0;
			gMusic.step = 1;
		} else {
			b.pos += STREAM_PART;
			gMusic.step = 2;
		}
		p = b.data + b.pos;
		MarkFirst(p);
		p[3 * STREAM_PART - ADPCM_BLOCK + 1] = ADPCM_REPEAT | ADPCM_END;
		CopyToSpu(p, b.pos ? SPU_MUSIC_RIGHT : SPU_MUSIC_LEFT);
		break;
	case MUSIC_SECOND: CopyToSpu(b.data + 2 * STREAM_PART, SPU_MUSIC_LEFT + STREAM_PART); break;
	case MUSIC_FOURTH:
		CopyToSpu(b.data + b.pos + 2 * STREAM_PART, SPU_MUSIC_RIGHT + STREAM_PART);
		b.pos += 3 * STREAM_PART;
		break;
	}
	gMusic.status = next;
}

static void
MusicThread() // 0x22E4
{
	for (;;) {
		if (gMusic.thread == THREAD_LOADS) {
			if (!gMusic.loadAsked &&
				gMusic.loadTime == 0) { // at once, but a read of the last file may still be under way ..
				ContinueLoad();
				gMusic.loadTime = ~0u;
			}
			if (DiscBusy(DISC_MUSIC))
				return;
			if (!gMusic.loadAsked) { // .. then again with the picture after it
				if (gMusic.loadTime == ~0u)
					gMusic.loadTime = NextVblank();
				if (gTime < gMusic.loadTime)
					return;
			}
			ContinueLoad();
			continue;
		}
		if (gMusic.thread == THREAD_COPIES) { // sceSdVoiceTransStatus waits
			if (gMusic.transfer)
				return;
			gMusic.thread = THREAD_WAITS;
			CopyHalf();
			continue;
		}
		if (gMusic.thread == THREAD_PRELOADED) {
			if (!gMusic.startPreloaded)
				return;
			gMusic.startPreloaded = false;
			gMusic.preloading = false;
			gMusic.thread = THREAD_WAITS;
			KeyOnMusic();
			continue;
		}
		if (gMusic.wake)
			gMusic.wake = false;
		else if (gMusic.wakeAgain)
			gMusic.wakeAgain = false;
		else
			return;
		if (gMusic.volumeChanged) {
			gMusic.volumeChanged = false;
			SetMusicVolume(gMusic.volume);
		}
		if (gMusic.status == MUSIC_PLAYING)
			LoadBehind();
		if (gMusic.status == MUSIC_STOPPING || (gMusic.status != MUSIC_IDLE && StopWanted())) {
			EndMusic();
			continue;
		}
		switch (gMusic.status) {
		case MUSIC_START:
			SeekMusic();
			SetUpMusicVoice(MUSIC_VOICE_LEFT, SPU_MUSIC_LEFT);
			SetUpMusicVoice(MUSIC_VOICE_RIGHT, SPU_MUSIC_RIGHT);
			gMusic.step = 0;
			SetMusicVolume(gMusic.volume);
			BeginLoad(0);
			break;
		case MUSIC_FIRST: FillRing(MUSIC_SECOND); break;
		case MUSIC_SECOND: FillRing(MUSIC_THIRD); break;
		case MUSIC_THIRD: FillRing(MUSIC_FOURTH); break;
		case MUSIC_FOURTH: FillRing(MUSIC_LOADED); break;
		case MUSIC_LOADED:
			gMusic.step = 0;
			gSpu.irqAddress = SPU_MUSIC_LEFT + STREAM_PART;
			gMusic.status = MUSIC_PLAYING; // MUSIC_READY in between is never seen
			if (gMusic.preloading)
				gMusic.thread = THREAD_PRELOADED; // the caller of "preload" goes on now
			else
				KeyOnMusic();
			break;
		case MUSIC_PLAYING: RefillHalf(); break;
		}
	}
}

static int32
InitMusic() // 0x1050
{
	if (gStreamMemory == nil)
		gStreamMemory = (uint8 *)malloc(2 * STREAM_BUFFER);
	gMusic.buffers[0].data = gStreamMemory;
	gMusic.buffers[1].data = gStreamMemory + STREAM_BUFFER;
	for (int32 i = 0; i < NUM_FILES; i++) // the module tries again for ever if a file is missing
		OpenFile(gMusicFiles[i], "\\AUDIO\\%s.VB;1", gMusicNames[i]);
	return 1; // number of the thread
}

// ---- Samples ----
struct tSample {
	uint32 offset, length, frequency;
}; // SFXn_PS.SDT
struct tChannels { // what the game sends in every frame, tChannelTable in game/sampman.h
	uint32 unk_0[3], start[2], stop[2], unk_1C[2];
	int32 sample[NUM_GAME_CHANNELS], bank[NUM_GAME_CHANNELS], type[NUM_GAME_CHANNELS], loop[NUM_GAME_CHANNELS],
		frequency[NUM_GAME_CHANNELS], pan[NUM_GAME_CHANNELS], volume[NUM_GAME_CHANNELS], unk_4F4[NUM_GAME_CHANNELS];
};
enum {
	BANK_COMMENTS = 2,
	BANK_FIRST_VEHICLE = 3,
	BANK_FIRST_BUILDING = 40,
	BANK_FIRST_PED = 61,
	NO_BANK = 0x44
}; // one of each group at a time; 0 and 1 stay
enum {
	FIRST_COMMENT = 0x13A,
	NUM_COMMENTS = 0x1451,
	FIRST_MISSION_COMMENT = 0xF3E,
	FIRST_PLAYER_COMMENT = 0x1085,
	NUM_PLAYER_COMMENTS = 0x39F
};
enum { NUM_KEPT_COMMENTS = 7, SLOT_ANY = 0xFF, NUM_SLOTS = 5, CHANNEL_MISSION_0 = 41, CHANNEL_MISSION_1 = 42 };
static struct {
	bool ready;
	int32 masterVolume; // 0x6B40, 127
	tSample samples[NUM_SAMPLES]; // 0x85B0
	tFile files[NUM_BANKS]; // 0x18F10
	uint32 addresses[NUM_BANKS]; // 0x6B48
	uint8 loaded[NUM_BANKS]; // 0x8540
	tChannels channels; // 0x6E60
	int32 bankWanted, comment, commentSlot; // 0x6C54 (and 0x6C58), 0x6C60 (and 0x6C64), 0x6C70; -1: nothing
	int32 kept[NUM_KEPT_COMMENTS];
	uint32 keptAddresses[NUM_KEPT_COMMENTS];
	int32 nextKept, loadedKept; // 0x8590, 0x8410, 0x6C5C
	int32 slots[NUM_SLOTS]; // 0x6C68, 0x6C6C, 0x6C78, 0x6C7C, 0x6C80
	int32 pedBank; // 0x6C74
	int32 buildings[2], building; // 0x7510, 0x6C84
	int32 result; // 0x6C98
	// the thread that loads
	enum { NOTHING, ASKING, READING, WAITING, COPYING } load;
	uint32 file, sector, sectors, skip, done, address;
	int32 bytes, chunk, chunkSectors, wait;
	uint32 askTime;
} gSamples;
static uint8 gLoadBuffer[LOAD_BYTES + 64]; // 0x6B44

static int32
FirstSample(int32 bank) // 0x8430
{
	static const uint16 first[NUM_BANKS + 1] = { 0, 313, 314, 5515, 5523, 5526, 5529, 5532, 5535, 5538, 5541, 5544,
		5547, 5550, 5553, 5556, 5559, 5562, 5565, 5567, 5568, 5572, 5576, 5580, 5584, 5585, 5586, 5587, 5588, 5589,
		5590, 5594, 5595, 5596, 5597, 5598, 5603, 5604, 5605, 5606, 5607, 5608, 5609, 5610, 5611, 5612, 5613, 5614,
		5615, 5616, 5617, 5618, 5619, 5620, 5621, 5624, 5625, 5629, 5630, 5631, 5632, 5633, 5638, 5643, 5648, 5653,
		5657, NUM_SAMPLES };
	return first[bank];
}
static int32
InitSamples() // 0x3704
{
	if (gSamples.ready)
		return 1;
	for (int32 i = 0; i < NUM_BANKS; i++) { // 0x43C0
		char name[16];
		tFile table;
		snprintf(name, sizeof(name), "%d\\SFX%d", i / 10, i);
		uint32 size = (FirstSample(i + 1) - FirstSample(i)) * sizeof(tSample);
		if (!OpenFile(table, "\\AUDIO\\SET%s_PS.SDT;1", name) ||
			!OpenFile(gSamples.files[i], "\\AUDIO\\SET%s_PS.RAW;1", name))
			return 0;
		if (gConfig.read(table.handle, 0, &gSamples.samples[FirstSample(i)], size) != (int32)size)
			return 0;
		gSamples.addresses[i] = i < BANK_COMMENTS ? SPU_MAIN_BANK
			: i == BANK_COMMENTS                  ? SPU_COMMENTS
			: i < BANK_FIRST_BUILDING             ? SPU_VEHICLE_BANK
			: i < BANK_FIRST_PED                  ? SPU_BUILDING_BANK
												  : SPU_PED_BANK;
	}
	for (int32 i = 0; i < 2; i++) {
		gSpu.masterLeft[i] = gSpu.masterRight[i] = 0x3FFF;
		gSamples.buildings[i] = NO_BANK;
	}
	for (int32 i = 0; i < SPU_VOICES; i++) {
		gSpu.voices[i].adsr1 = 0xF0F;
		gSpu.voices[i].adsr2 = 0x1FC7;
	}
	memset(gSamples.channels.sample, 0xFF, sizeof(gSamples.channels.sample)); // and these too: -1, nothing to change
	memset(gSamples.channels.bank, 0xFF, sizeof(gSamples.channels.bank));
	memset(gSamples.channels.volume, 0xFF, sizeof(gSamples.channels.volume));
	memset(gSamples.kept, 0xFF, sizeof(gSamples.kept));
	memset(gSamples.keptAddresses, 0xFF, sizeof(gSamples.keptAddresses));
	memset(gSamples.slots, 0xFF, sizeof(gSamples.slots));
	gSamples.masterVolume = 127;
	gSamples.bankWanted = gSamples.comment = gSamples.pedBank = gSamples.building = -1;
	gSamples.commentSlot = SLOT_ANY;
	gSamples.ready = true;
	return 1;
}

static bool
IsKept(int32 sample, int32 howMany, int32 *index) // the last ones, not the oldest of the seven
{
	for (int32 i = 0; i < howMany; i++) {
		*index = (gSamples.nextKept - i - 1 + NUM_KEPT_COMMENTS) % NUM_KEPT_COMMENTS;
		if (gSamples.kept[*index] == sample)
			return true;
	}
	return false;
}
static int32
IsCommentLoaded(int32 sample, int32 slot) // 0x3E34: 1 there, 2 on the way, 0
{
	int32 index;
	const bool waiting = gSamples.comment != -1;
	if (waiting && gSamples.comment == sample)
		return slot == gSamples.commentSlot ? 2 : 0;
	if (slot == SLOT_ANY)
		return (!waiting || sample < FIRST_MISSION_COMMENT) && IsKept(sample, 3, &index);
	if (slot >= NUM_SLOTS || gSamples.slots[slot] != sample)
		return 0;
	return slot >= 2 || waiting || gSamples.loaded[BANK_COMMENTS] == 1;
}
static int32
LoadComment(int32 sample, int32 slot) // 0x3DA0
{
	if (!gSamples.ready || gSamples.bankWanted != -1 || gSamples.comment != -1)
		return 0;
	if ((uint32)(sample - FIRST_COMMENT) >= NUM_COMMENTS)
		return 1;
	gSamples.comment = sample;
	gSamples.commentSlot = slot;
	gSamples.bankWanted = BANK_COMMENTS;
	return 1;
}
static int32
IsBankLoaded(int32 bank, int32 slot) // 0x4304. While a bank is on the way no other one is "loaded"
{
	if ((uint32)bank >= NUM_BANKS)
		return -1;
	if (slot != SLOT_ANY)
		return 0;
	if (gSamples.bankWanted == -1 || gSamples.bankWanted == BANK_COMMENTS)
		return gSamples.loaded[bank] == 1;
	return gSamples.bankWanted == bank ? 2 : 0;
}
static void
ChooseBuildingPlace() // 0x4128: a free one of the two, or the one whose bank is heard least
{
	for (int32 i = 0; i < 2; i++)
		if (gSamples.buildings[i] == NO_BANK) {
			gSamples.building = i;
			return;
		}
	int32 loudest[NUM_BANKS + 2];
	memset(loudest, 0, sizeof(loudest));
	for (int32 i = 0; i < NUM_GAME_CHANNELS; i++) {
		int32 bank = gSamples.channels.bank[i];
		if (bank != -1)
			loudest[bank] = Max(loudest[bank], gSamples.channels.volume[i]);
	}
	gSamples.building = loudest[gSamples.buildings[1]] < loudest[gSamples.buildings[0]];
	gSamples.loaded[gSamples.buildings[gSamples.building]] = 0;
}
static int32
LoadBank(int32 bank, int32 slot) // 0x4074
{
	if (!gSamples.ready || gSamples.bankWanted != -1)
		return 0;
	if ((uint32)bank >= NUM_BANKS)
		return -1;
	if (gSamples.loaded[bank])
		return 1;
	if (slot != SLOT_ANY)
		return 0;
	if (bank >= BANK_FIRST_VEHICLE && bank < BANK_FIRST_BUILDING)
		memset(&gSamples.loaded[BANK_FIRST_VEHICLE], 0, BANK_FIRST_BUILDING - BANK_FIRST_VEHICLE);
	else if (bank >= BANK_FIRST_BUILDING && bank < BANK_FIRST_PED)
		ChooseBuildingPlace();
	else if (bank >= BANK_FIRST_PED) {
		if (gSamples.pedBank == bank)
			return 1;
		if (gSamples.pedBank != -1)
			gSamples.loaded[gSamples.pedBank] = 0;
	}
	gSamples.bankWanted = bank;
	return 1;
}

static void
ReadPart()
{
	gSamples.chunkSectors = Min<int32>(gSamples.sectors, LOAD_SECTORS);
	gSamples.chunk = (int32)gSamples.sectors > LOAD_SECTORS ? (int32)LOAD_BYTES : gSamples.bytes;
	DiscRead(DISC_SAMPLES, gSamples.files[gSamples.file].handle, gSamples.sector, gSamples.chunkSectors, gLoadBuffer);
	gSamples.load = gSamples.READING;
}
static void
LoadDone(int32 bank) // 0x501C
{
	if (bank == BANK_COMMENTS) {
		if (gSamples.commentSlot == SLOT_ANY)
			gSamples.kept[gSamples.loadedKept] = gSamples.comment;
		else if (gSamples.commentSlot < NUM_SLOTS)
			gSamples.slots[gSamples.commentSlot] = gSamples.comment;
		gSamples.comment = -1;
	} else if (bank >= BANK_FIRST_PED)
		gSamples.pedBank = bank;
	else if (bank >= BANK_FIRST_BUILDING) {
		gSamples.buildings[gSamples.building] = bank;
		gSamples.building = -1;
	}
	gSamples.loaded[bank] = 1;
	gSamples.bankWanted = -1;
	gSamples.load = gSamples.NOTHING;
}
static void
LoaderThread() // 0x4BD8
{
	const int32 bank = gSamples.bankWanted;
	if (gSamples.load == gSamples.NOTHING) {
		if (bank == -1)
			return;
		uint32 offset = 0;
		gSamples.file = bank;
		gSamples.bytes = gSamples.files[bank].size;
		if (bank == BANK_COMMENTS) {
			static const uint32 places[NUM_SLOTS] = { SPU_MISSION_0, SPU_MISSION_1, SPU_MISSION_2, SPU_MISSION_3,
				SPU_MISSION_4 };
			if (gSamples.commentSlot == SLOT_ANY) {
				int32 i = gSamples.nextKept;
				gSamples.loadedKept = i;
				gSamples.addresses[bank] = gSamples.keptAddresses[i] = SPU_COMMENTS + i * SPU_COMMENT_SIZE;
				gSamples.nextKept = (i + 1) % NUM_KEPT_COMMENTS;
			} else if (gSamples.commentSlot < NUM_SLOTS)
				gSamples.addresses[bank] = places[gSamples.commentSlot];
			gSamples.bytes =
				0; // "load bank 2" without a comment: the module finds zeros before its table and is ready at once
			if (gSamples.comment >= 0) {
				offset = gSamples.samples[gSamples.comment].offset;
				gSamples.bytes = gSamples.samples[gSamples.comment].length;
			}
		} else if (bank >= BANK_FIRST_BUILDING && bank < BANK_FIRST_PED)
			gSamples.addresses[bank] = SPU_BUILDING_BANK + gSamples.building * SPU_BUILDING_SIZE;
		gSamples.sector = offset / SECTOR;
		gSamples.skip = offset % SECTOR;
		gSamples.sectors = (gSamples.bytes + gSamples.skip + SECTOR - 1) / SECTOR;
		gSamples.done = 0;
		gSamples.load = gSamples.ASKING;
		gSamples.askTime = NextVblank(); // 4EC4: it waits for a picture before every request
		if (gSamples.bytes <= 0) {
			LoadDone(bank);
			return;
		}
	}
	if (gSamples.load == gSamples.ASKING) {
		if (gTime < gSamples.askTime)
			return;
		ReadPart();
	}
	if (gSamples.load == gSamples.READING) {
		if (DiscBusy(DISC_SAMPLES))
			return;
		memmove(gLoadBuffer, gLoadBuffer + gSamples.skip, gSamples.chunkSectors * SECTOR - gSamples.skip);
		gSamples.load = gSamples.WAITING;
		gSamples.askTime = gTime;
	}
	if (gSamples.load == gSamples.WAITING) { // 4F5C: for the copies of the music too
		if (gMusic.transfer &&
			!(gMusic.copied == gTime &&
				gSamples.askTime <
					gTime)) // who waited for a copy goes on at its end, even if the music has begun the next one
			return;
		gSamples.load = gSamples.COPYING;
		gSamples.wait = CopyFrames(gSamples.chunk);
	}
	if (gSamples.load == gSamples.COPYING) {
		if (gSamples.wait > 0)
			return;
		uint32 to = gSamples.addresses[bank] + gSamples.done;
		memcpy(gSpu.memory + to, gLoadBuffer, Min<uint32>((gSamples.chunk + 63) & ~63, SPU_MEMORY - to));
		gSamples.done += LOAD_BYTES;
		gSamples.bytes -= gSamples.chunk;
		gSamples.sectors -= gSamples.chunkSectors;
		gSamples.sector += gSamples.chunkSectors;
		if (gSamples.bytes > 0) {
			gSamples.load = gSamples.ASKING;
			gSamples.askTime = NextVblank();
			return;
		}
		LoadDone(bank);
	}
}

static void
UpdateChannels() // 0x46B0
{
	const tChannels &t = gSamples.channels;
	uint32 notLoaded[2] = { 0, 0 };
	for (int32 i = 0; i < 2; i++)
		if (t.stop[i])
			SpuKeyOff(i, t.stop[i] & 0xFFFFFF);
	for (int32 i = 0; i < NUM_GAME_CHANNELS; i++) {
		tSpuVoice &v = gSpu.voices[i];
		const int32 sample = t.sample[i];
		const int32 bank = t.bank[i];
		if (sample != -1 && bank != -1) {
			if ((uint32)bank >= NUM_BANKS || (uint32)sample >= NUM_SAMPLES || gSamples.loaded[bank] != 1) {
				notLoaded[i / SPU_CORE_VOICES] |= 1 << i % SPU_CORE_VOICES;
				continue;
			}
			uint32 address;
			int32 index;
			if (bank != BANK_COMMENTS)
				address = gSamples.samples[sample].offset + gSamples.addresses[bank];
			else if (i == CHANNEL_MISSION_0)
				address = SPU_MISSION_0;
			else if (i == CHANNEL_MISSION_1)
				address = SPU_MISSION_1;
			else if ((uint32)(sample - FIRST_PLAYER_COMMENT) < NUM_PLAYER_COMMENTS)
				address = SPU_MISSION_4;
			else if (IsKept(sample, 4, &index))
				address = gSamples.keptAddresses[index];
			else
				continue; // but the channel is started all the same, with what it played before
			v.start = (address + VAG_HEADER) & (SPU_MEMORY - 1) & ~(ADPCM_BLOCK - 1);
		}
		if (t.frequency[i] != -1)
			v.pitch = (int32)((uint32)t.frequency[i] << 12) / AUDIO_RATE;
		const int32 volume = t.volume[i];
		const int32 pan = t.pan[i];
		if (volume != -1 && pan != -1) {
			v.volumeLeft = Min(volume * (127 - pan) / 127 * 2, volume) * gSamples.masterVolume;
			v.volumeRight = Min(volume * pan / 127 * 2, volume) * gSamples.masterVolume;
		}
	}
	for (int32 i = 0; i < 2; i++) {
		uint32 start = t.start[i] & ~notLoaded[i] & 0xFFFFFF;
		if (start) {
			SpuKeyOff(i, start);
			SpuKeyOn(i, start);
		}
	}
}

// ---- Time and commands ----
enum { MAX_KEPT_FRAMES = AUDIO_RATE * 4 };
static int16 *gKeptFrames; // sound of calls that blocked
static int32 gNumKept, gKeptStart;

static void
Threads()
{
	MusicThread();
	LoaderThread();
}
static void
TickChip(int16 *out)
{
	int32 left, right;
	SpuTick(&left, &right);
	if (out) {
		out[0] = left;
		out[1] = right;
	}
	gTime++;
	DiscTick();
	MusicTransferTick();
	if (gSpu.irqHappened) { // 0x21EC
		gSpu.irqHappened = false;
		gMusic.irqDuringTransfer = true;
		WakeMusic();
	}
	if (gSamples.wait > 0)
		gSamples.wait--;
}
static void
Tick(int16 *out)
{
	TickChip(out);
	Threads();
}

static int32
PreloadMusic(int32 file) // 0x133C: comes back only when the old file has ended and the new one is ready
{
	int32 frames = 0;
	if (gMusic.preloading)
		return 0;
	StopMusic();
	for (bool ready = gMusic.status == MUSIC_IDLE; !ready && frames < MAX_KEPT_FRAMES - 1 - gNumKept;) {
		TickChip(gKeptFrames + 2 * (gNumKept + frames++));
		ready = gMusic.status == MUSIC_IDLE &&
			gTime % VBLANK == 0; // it looks once per picture, before the other threads have their turn
		if (!ready)
			Threads();
	}
	gMusic.loop = 0;
	const bool started = StartMusic(file, 0);
	if (started)
		gMusic.preloading = true;
	Threads();
	while (started && gMusic.thread != THREAD_PRELOADED && frames < MAX_KEPT_FRAMES - 1 - gNumKept)
		Tick(gKeptFrames + 2 * (gNumKept + frames++));
	if (gMusic.thread != THREAD_PRELOADED)
		Log("preload: not ready after 4 seconds");
	gNumKept += frames;
	return frames;
}

static int32
MusicCommand(uint32 command, uint32 arg, int32 *out) // 0x32D8
{
	int32 blocked = 0;
	switch (command & 0xFFF00) { // calls without an answer give back the last one
	case 0x80000: gMusic.result = InitMusic(); break;
	case 0x80200:
		if ((command & 0xFF) >= NUM_FILES ||
			gMusicFiles[command & 0xFF].handle < 0) { // ours: the module would read anything
			Log("music file that does not exist");
			gMusic.result = 0;
		} else
			gMusic.result = StartMusic(command & 0xFF, arg);
		break;
	case 0x80700: gMusic.result = StopMusic(); break;
	case 0x80E00: gMusic.result = gMusic.status; break;
	case 0x90000: gMusic.result = MusicLength(arg); break;
	case 0x90100: gMusic.result = MusicPosition(); break;
	case 0x90200:
		if ((command & 0xFF) < NUM_FILES && gMusicFiles[command & 0xFF].handle >= 0)
			blocked = PreloadMusic(command & 0xFF);
		gMusic.result = 1;
		break;
	case 0x90300:
		gMusic.result = gMusic.preloading;
		if (gMusic.preloading)
			gMusic.startPreloaded = true;
		break;
	case 0x90400:
		gMusic.mono = arg != 0;
		SetMusicVolume(gMusic.volume);
		break;
	case 0x90500: gMusic.loop = arg; break;
	case 0xB00:
		gMusic.volumeChanged = true;
		gMusic.volume = arg;
		break; // heard when the thread wakes up, up to 0.45 seconds later
	case 0xC00: SetMusicVolume(arg); break;
	default:
		Log("musicstream: unknown command");
		break; // also 0x100 (end) and 0xD00 (volume of a core), which the game never sends
	}
	*out = gMusic.result;
	return blocked;
}
static void
SampleCommand(uint32 command, const void *send, int32 *out) // 0x5210
{
	const int32 arg = *(const int32 *)send;
	const int32 what = arg >> 8;
	const int32 slot = arg & 0xFF;
	int32 i;
	switch (command & 0xFFF00) {
	case 0xA0000: gSamples.result = InitSamples(); break;
	case 0xA0200: // the sound stops, nothing else
		if (gSamples.ready) {
			SpuKeyOff(0, 0xFFFFFF);
			SpuKeyOff(1, 0xFFFFFF);
		}
		break;
	case 0xA0A00: // is the channel in use: the envelope is not 0
		i = command & 0xFF;
		gSamples.result = i < NUM_GAME_CHANNELS && (gSpu.voices[i].envelope != 0 || gSpu.voices[i].phase == ENV_ATTACK);
		break;
	case 0xA0B00:
		gSamples.result =
			gSamples.ready && (uint32)arg < NUM_SAMPLES ? (int32)(gSamples.samples[arg].length * 7 / 4) : -1;
		break;
	case 0xA0C00:
		gSamples.result = gSamples.ready && (uint32)arg < NUM_SAMPLES ? (int32)gSamples.samples[arg].frequency : -1;
		break;
	case 0xA0D00: gSamples.result = LoadBank(what, slot); break;
	case 0xA0F00:
		if (gSamples.ready)
			gSamples.masterVolume = (int8)arg;
		break;
	case 0xB0000:
		if (gSamples.ready) {
			memcpy(&gSamples.channels, send, sizeof(tChannels));
			UpdateChannels();
		}
		break;
	case 0xB0100: gSamples.result = IsBankLoaded(what, slot); break;
	case 0xB0200: gSamples.result = IsCommentLoaded(what, slot); break;
	case 0xB0300: gSamples.result = LoadComment(what, slot); break;
	default: Log("samples: unknown command"); break;
	}
	*out = gSamples.result;
}

bool
AudioInit(const tAudioConfig *config)
{
	gConfig = *config;
	SpuInit();
	uint8 *memory = gStreamMemory;
	memset(&gMusic, 0, sizeof(gMusic));
	memset(&gSamples, 0, sizeof(gSamples));
	memset(&gDisc, 0, sizeof(gDisc));
	gStreamMemory = memory;
	gDisc.active = gDisc.second = gDisc.lastFile = -1;
	gMusic.file = -1;
	gMusic.other = 1;
	gSamples.bankWanted = -1;
	if (gKeptFrames == nil)
		gKeptFrames = (int16 *)malloc(MAX_KEPT_FRAMES * 2 * sizeof(int16));
	gNumKept = gKeptStart = 0;
	gTime = 0;
	return gSpu.memory != nil && gKeptFrames != nil;
}
int32
AudioRpc(uint32 server, uint32 command, const void *send, void *receive)
{
	int32 blocked = 0;
	Threads(); // what the last call began
	if (server == AUDIO_SERVER_MUSIC)
		blocked = MusicCommand(command, *(const uint32 *)send, (int32 *)receive);
	else if (server == AUDIO_SERVER_SAMPLES)
		SampleCommand(command, send, (int32 *)receive);
	Threads();
	return blocked;
}
void
AudioMix(int16 *out, int32 frames)
{
	for (; frames > 0 && gNumKept > 0; frames--, gNumKept--, gKeptStart++)
		if (out) {
			*out++ = gKeptFrames[2 * gKeptStart];
			*out++ = gKeptFrames[2 * gKeptStart + 1];
		}
	if (gNumKept == 0)
		gKeptStart = 0;
	for (; frames > 0; frames--) {
		Tick(out);
		if (out)
			out += 2;
	}
}
uint32
AudioTime()
{
	return gTime;
}
void
AudioGetVoice(int32 voice, tAudioVoice *info)
{
	const tSpuVoice &v = gSpu.voices[voice];
	info->on = v.phase != ENV_OFF;
	info->keyedOff = v.phase == ENV_RELEASE;
	info->volumeLeft = v.volumeLeft;
	info->volumeRight = v.volumeRight;
	info->pitch = v.pitch;
	info->start = v.start;
	info->position = v.current;
	info->envelope = v.envelope;
}
