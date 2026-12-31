// The disc: a directory of this machine, only read; what it has not comes from a second one (LCS_DATA2: another version
// of the game on the same handheld has the same sound). Every file gets a place on a disc of our own (sectors), the
// module cdstream of the second processor is played by DiscRpc. A read ends after a time as on a real drive; only then
// the data are written into the memory
#define _FILE_OFFSET_BITS 64
#define _TIME_BITS 64
#include <dirent.h>
#include <pthread.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "winfiles.h"
#include "skel.h"

sStops gStops;
uint64
StopClock()
{
	timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (uint64)t.tv_sec * 1000000 + t.tv_nsec / 1000;
}

enum { SECTOR = 2048, MAX_FILES = 512, MAX_CHANNELS = 16 };
struct sFile {
	char name[256];
	char path[512];
	uint32 lsn, size;
	int fd;
	bool directory;
}; // name: "\\DATA\\MAIN.SCM;1"
static sFile gFiles[MAX_FILES];
static int32 gNumFiles;
static uint32 gNextLsn = 300;

struct sName {
	char *name;
	const char *path;
	const char *other;
}; // other: a directory that both have, its name in the second one
static int
Compare(const void *a, const void *b)
{
	return strcasecmp(((sName *)a)->name, ((sName *)b)->name);
}

// What the second directory may give: the files of another version with the same names have other contents, and the
// table of the game (CdFile.cpp) is made for this disc
static bool
WantedFromSecond(const char *directory, const char *name)
{
	if (*directory == '\0')
		return strcasecmp(name, "AUDIO") == 0 || strcasecmp(name, "ANIM") == 0;
	if (strcasecmp(directory, "\\AUDIO") == 0)
		return strchr(name, '.') == nil; // its directories
	if (strcasecmp(directory, "\\ANIM") == 0)
		return strncasecmp(name, "CUTS.", 5) == 0;
	return true;
}

static int32
ReadNames(
	const char *path, sName *names, int32 n, int32 max, const char *second) // second: nil or the directory on the disc
{
	DIR *d = opendir(path);
	if (d == nil)
		PlatformFail("cannot open the directory %s (LCS_DATA)", path);
	int32 first = n; // those before are of the first directory
	while (struct dirent *e = readdir(d)) {
		if (e->d_name[0] == '.' || n >= max || (second && !WantedFromSecond(second, e->d_name)))
			continue;
		int32 i;
		for (i = 0; i < first; i++)
			if (strcasecmp(names[i].name, e->d_name) == 0)
				break;
		if (i < first)
			names[i].other = strdup(e->d_name);
		else {
			names[n].name = strdup(e->d_name);
			names[n].path = path;
			names[n++].other = nil;
		}
	}
	closedir(d);
	return n;
}

static void
AddDirectory(const char *first, const char *second, const char *name) // one of the two may be nil
{
	sName names[256];
	int32 n = 0;
	if (first)
		n = ReadNames(first, names, n, 256, nil);
	if (second)
		n = ReadNames(second, names, n, 256, name);
	qsort(names, n, sizeof(sName), Compare); // the same order on every machine
	for (int32 i = 0; i < n; i++) {
		if (gNumFiles == MAX_FILES)
			PlatformFail("too many files");
		sFile &f = gFiles[gNumFiles++];
		snprintf(f.path, sizeof(f.path), "%s/%s", names[i].path, names[i].name);
		struct stat st;
		if (stat(f.path, &st) < 0)
			PlatformFail("stat %s", f.path);
		f.directory = S_ISDIR(st.st_mode);
		snprintf(f.name, sizeof(f.name), f.directory ? "%s\\%s" : "%s\\%s;1", name, names[i].name);
		for (char *c = f.name; *c; c++)
			if (*c >= 'a' && *c <= 'z')
				*c -= 'a' - 'A';
		f.fd = -1;
		f.size = st.st_size;
		f.lsn = gNextLsn;
		if (f.directory) {
			char sub[256];
			strcpy(sub, f.name);
			char other[512];
			if (names[i].other)
				snprintf(other, sizeof(other), "%s/%s", second, names[i].other);
			AddDirectory(f.path, names[i].other ? other : nil, sub);
		} else
			gNextLsn += (f.size + SECTOR - 1) / SECTOR + 1;
		free(names[i].name);
		free((void *)names[i].other);
	}
}

void
DiscInit(const char *directory, const char *second)
{
	AddDirectory(directory, second, "");
	PlatformLog("disc: %d files, %u sectors\n", gNumFiles, gNextLsn);
}

const char *
DiscPath(const char *name)
{
	for (int32 i = 0; i < gNumFiles; i++)
		if (!gFiles[i].directory && strcasecmp(gFiles[i].name, name) == 0)
			return gFiles[i].path;
	return nil;
}

static sFile &
FileAt(uint32 lsn, uint32 bytes) // opened
{
	for (int32 i = 0; i < gNumFiles; i++) {
		sFile &f = gFiles[i];
		uint32 sectors = (f.size + SECTOR - 1) / SECTOR;
		if (f.directory || lsn < f.lsn || lsn >= f.lsn + sectors)
			continue;
		if (lsn + (bytes + SECTOR - 1) / SECTOR > f.lsn + sectors)
			PlatformLog("disc: read of sector %u, %u bytes goes over the end of %s\n", lsn - f.lsn, bytes, f.name);
		if (f.fd < 0 && (f.fd = open(f.path, O_RDONLY)) < 0)
			PlatformFail("cannot open %s", f.path);
		return f;
	}
	PlatformFail("disc: no file at sector %u", lsn);
}

static void
ReadFrom(int fd, off_t offset, uint8 *out, uint32 bytes) // also in the thread below
{
	uint32 done = 0;
	while (done < bytes) {
		ssize_t n = pread(fd, out + done, bytes - done, offset + done);
		if (n <= 0)
			break;
		done += n;
	}
	memset(out + done, 0, bytes - done); // behind the end of the file: the rest of the last sector
}

static void
ReadSectors(uint32 lsn, uint8 *out, uint32 bytes)
{
	const sFile &f = FileAt(lsn, bytes);
	ReadFrom(f.fd, (off_t)(lsn - f.lsn) * SECTOR, out, bytes);
}

// In real time a thread of its own reads, as the second processor of the PS2 and the thread of reVC (CdStreamPosix.cpp)
// do: a card may need 70 ms for one read, and without it the game stands still for so long. One read at a time, in the
// order of the requests; the game sees the end of it in DiscUpdate. For tests LCS_DISCSLOW=N: every read takes N ms
// more, and it is reported when somebody writes into the memory that is waiting for the data
static struct {
	pthread_mutex_t mutex;
	pthread_cond_t start, end;
	bool running, wanted, done;
	int fd;
	off_t offset;
	uint8 *out;
	uint32 bytes, before, time; // time: of this read, microseconds
} gReader = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, PTHREAD_COND_INITIALIZER, false, false, false, -1, 0,
	nil, 0, 0, 0 };
static int32 gSlow;

static uint32
Sum(const uint8 *p, uint32 bytes)
{
	uint32 h = 2166136261u;
	for (uint32 i = 0; i < bytes; i++)
		h = (h ^ p[i]) * 16777619u;
	return h;
}

static void *
ReaderThread(void *)
{
	pthread_mutex_lock(&gReader.mutex);
	while (true) {
		while (!gReader.wanted)
			pthread_cond_wait(&gReader.start, &gReader.mutex);
		gReader.wanted = false;
		pthread_mutex_unlock(&gReader.mutex);
		const uint64 from = StopClock();
		if (gSlow > 0) {
			usleep(gSlow * 1000);
			if (Sum(gReader.out, gReader.bytes) != gReader.before)
				PlatformLog("disc: MEMORY of a read was written to while it waited, %u bytes at %p\n", gReader.bytes,
					gReader.out);
		}
		ReadFrom(gReader.fd, gReader.offset, gReader.out, gReader.bytes);
		pthread_mutex_lock(&gReader.mutex);
		gReader.time = StopClock() - from;
		gReader.done = true;
		pthread_cond_signal(&gReader.end);
	}
	return nil;
}

static bool
UseReader()
{
	static int32 state = -1;
	if (state < 0) {
		const char *slow = getenv(GAME_ENV "DISCSLOW");
		state = gRealTime;
		gSlow = slow ? atoi(slow) : 0;
		pthread_t thread;
		if (state && pthread_create(&thread, nil, ReaderThread, nil) != 0) {
			PlatformLog("disc: no thread, the game waits for each read\n");
			state = 0;
		}
	}
	return state != 0;
}

static bool
ReaderDone(uint32 wait) // at most so many microseconds
{
	pthread_mutex_lock(&gReader.mutex);
	if (!gReader.done && wait) {
		timespec t;
		clock_gettime(CLOCK_REALTIME, &t);
		t.tv_nsec += wait * 1000;
		if (t.tv_nsec >= 1000000000) {
			t.tv_nsec -= 1000000000;
			t.tv_sec++;
		}
		pthread_cond_timedwait(&gReader.end, &gReader.mutex, &t);
	}
	const bool done = gReader.done;
	pthread_mutex_unlock(&gReader.mutex);
	return done;
}

// Directory for CdFile.cpp
struct sceDirent {
	uint32 mode, attr, size;
	uint8 ctime[8], atime[8], mtime[8];
	uint32 hisize, privateData[6];
	char name[256];
	void *privateName;
};
struct sceCdlFILE {
	uint32 lsn, size;
	char name[16];
	uint8 date[8];
	uint32 flag;
};
static struct {
	bool used;
	int32 next;
	char name[256];
} gDirs[16];
extern "C" int
sceDopen(const char *name)
{
	if (strncmp(name, "cdrom0:", 7) != 0)
		return -1;
	for (int32 i = 0; i < 16; i++)
		if (!gDirs[i].used) {
			gDirs[i].used = true;
			gDirs[i].next = 0;
			strcpy(gDirs[i].name, name + 7);
			return i;
		}
	return -1;
}
#ifdef GTA_VCS
extern "C" int
sceCdDiskReady(int mode)
{
	return 2;
} // ready
#endif /* GTA_VCS */
extern "C" int
sceDclose(int fd)
{
	gDirs[fd].used = false;
	return 0;
}
extern "C" int
sceDread(int fd, sceDirent *out)
{
	uint32 length = strlen(gDirs[fd].name);
	while (gDirs[fd].next < gNumFiles) {
		sFile &f = gFiles[gDirs[fd].next++];
		if (strncmp(f.name, gDirs[fd].name, length) != 0 || f.name[length] != '\\' || strchr(f.name + length + 1, '\\'))
			continue;
		memset(out, 0, sizeof(*out));
		out->mode = f.directory ? 0x1000 : 0x2000;
		out->size = f.size;
		strcpy(out->name, f.name + length + 1);
		return 1;
	}
	return 0;
}
extern "C" int
sceCdSearchFile(sceCdlFILE *out, const char *name)
{
	for (int32 i = 0; i < gNumFiles; i++)
		if (!gFiles[i].directory && strcmp(gFiles[i].name, name) == 0) {
			out->lsn = gFiles[i].lsn;
			out->size = gFiles[i].size;
			return 1;
		}
	return 0;
}

// The module that reads in the background: one drive, requests one after the other
struct sRequest {
	int32 channel;
	uint8 *buffer;
	uint32 sector;
	int32 size;
};
// asked: a request was taken and the game has not looked since. "do status = CdStreamRead(...); while(status);" relies
// on a drive that is slower than the loop: the second call finds the channel busy, gets 0 and the loop ends. In real
// time the read is over by then, so the same request gets this 0 once
static struct {
	bool busy, asked;
	uint32 order;
	sRequest request;
} gChannels[MAX_CHANNELS];
static int32 gActive = -1;
static uint32 gOrder, gHead, gLastPosn;
static uint64 gEnd;
static void
LogRead(uint32 lsn, uint32 bytes) // the same lines as refrun -disclog
{
	for (int32 i = 0; i < gNumFiles; i++) {
		const sFile &f = gFiles[i];
		if (!f.directory && lsn >= f.lsn && lsn < f.lsn + (f.size + SECTOR - 1) / SECTOR)
			printf("[%u] disc: %s sector %u, %u bytes\n", gNumPictures, f.name, lsn - f.lsn, bytes);
	}
}

uint32 gNumDiscReads;

static uint32
Bytes(const sRequest &r)
{
	return r.size < 0 ? -r.size : r.size * SECTOR;
} // negative: bytes
static void
CheckMemory(const sRequest &r)
{
	if (!IsOurMemory(r.buffer, Bytes(r)))
		PlatformFail("disc: read of %u bytes to %p, not our memory", Bytes(r), r.buffer);
	static const char *log = getenv(GAME_ENV "DISCLOG");
	if (log)
		LogRead(r.sector, Bytes(r));
}
static void
Begin()
{
	gActive = -1;
	for (int32 i = 0; i < MAX_CHANNELS; i++)
		if (gChannels[i].busy && (gActive < 0 || gChannels[i].order < gChannels[gActive].order))
			gActive = i;
	if (gActive < 0)
		return;
	sRequest &r = gChannels[gActive].request;
	gEnd = gRealTime ? gNow
					 : gNow + (r.sector == gHead ? 1 : 20) * CYCLES_PER_MS +
			(uint64)Bytes(r) * CYCLES_PER_MS / 4000; // 4 MB a second. In real time nobody has to wait for a drive
	gHead = r.sector + (Bytes(r) + SECTOR - 1) / SECTOR;
	gLastPosn = gHead;
	if (UseReader()) {
		const uint32 bytes = Bytes(r);
		CheckMemory(r);
		const sFile &f = FileAt(r.sector, bytes);
		pthread_mutex_lock(&gReader.mutex);
		gReader.fd = f.fd;
		gReader.offset = (off_t)(r.sector - f.lsn) * SECTOR;
		gReader.out = r.buffer;
		gReader.bytes = bytes;
		if (gSlow > 0)
			gReader.before = Sum(r.buffer, bytes);
		gReader.done = false;
		gReader.wanted = true;
		pthread_cond_signal(&gReader.start);
		pthread_mutex_unlock(&gReader.mutex);
	}
}
bool
DiscBusy()
{
	return gActive >= 0;
}
void
DiscUpdate()
{
	while (gActive >= 0 && gNow >= gEnd) {
		const sRequest &r = gChannels[gActive].request;
		if (UseReader()) {
			if (!ReaderDone(0))
				return;
			gStops.longestRead = Max(gStops.longestRead, gReader.time);
		} else {
			CheckMemory(r);
			const uint64 from = StopClock();
			if (gSlow > 0 && gRealTime)
				usleep(gSlow * 1000);
			ReadSectors(r.sector, r.buffer, Bytes(r));
			gStops.disc += StopClock() - from;
		}
		gStops.numReads++;
		gNumDiscReads++;
		gChannels[gActive].busy = false;
		Begin();
	}
}
void
DiscRpc(uint32 function, const void *send, void *receive)
{
	enum { INIT, READ, GETSTATUS, SYNC, GETLASTPOSN, GETERROR };
	const sRequest *r = (const sRequest *)send;
	int32 *out = (int32 *)receive; // value, error
	int32 value = 0;
	if (gRealTime)
		DiscUpdate(); // what is finished by now
	switch (function) {
	case INIT: return;
	case READ:
		if ((uint32)r->channel >= MAX_CHANNELS)
			PlatformFail("disc: channel %d", r->channel);
		if (gChannels[r->channel].busy)
			break; // 0: not taken
		if (gRealTime && gChannels[r->channel].asked && memcmp(&gChannels[r->channel].request, r, sizeof(*r)) == 0) {
			gChannels[r->channel].asked = false;
			break;
		}
		gChannels[r->channel].asked = true;
		gChannels[r->channel].busy = true;
		gChannels[r->channel].order = gOrder++;
		gChannels[r->channel].request = *r;
		if (gActive < 0)
			Begin();
		value = 1;
		break;
	case GETSTATUS:
		gChannels[r->channel].asked = false;
		value = !gChannels[r->channel].busy ? 0 : r->channel == gActive ? 255 : 250;
		break;
	case SYNC: {
		gChannels[r->channel].asked = false;
		const uint64 from = StopClock();
		const bool wait = UseReader() && gChannels[r->channel].busy;
		while (gChannels[r->channel].busy) {
			if (wait)
				ReaderDone(2000);
			PlatformAdvance(gEnd > gNow ? gEnd - gNow : 1);
		}
		if (wait)
			gStops.disc += StopClock() - from;
		break;
	}
	case GETLASTPOSN: value = gLastPosn; break;
	case GETERROR: break;
	default: PlatformFail("disc: function %u", function);
	}
	out[0] = value;
	out[1] = 0;
}

// For the sound: a whole small file. nil: does not exist
void *
DiscLoad(const char *name, uint32 *size)
{
	sceCdlFILE file;
	if (!sceCdSearchFile(&file, name))
		return nil;
	void *p = malloc((file.size + SECTOR) & ~(SECTOR - 1));
	ReadSectors(file.lsn, (uint8 *)p, file.size);
	*size = file.size;
	return p;
}
