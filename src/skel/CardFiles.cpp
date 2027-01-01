// Memory card in port 1: a directory of this machine (environment variable LCS_SAVE). Calls are done at once, sceMcSync
// gives the result. Port 2 is empty
#define _FILE_OFFSET_BITS 64
#define _TIME_BITS 64
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "winfiles.h"
#include "skel.h"
#include "libmc.h"

static char gRoot[400], gCurrent[256]; // gCurrent: "" or "/BASLUS-21423..."
static int32 gCommand, gResult;
static bool gPending;
static bool gFormatted = true;
static int gHandles[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
static char gWritten[8][1024]; // path of the file that is being written, "" for the others
static bool gFailed[8]; // not everything could be written into it (the disk is full)
static bool gOldFiles; // there are files with the end OLD
static bool gSaveFailed; // until the next picture: a file of this save could not be written. The rest of it fails too,
						 // and nothing is deleted: when the only save of a card fails, the game takes the directory for
						 // damaged and deletes all of it, with the old save

// The game deletes the old save, then writes the new one. If the program is killed in between or the power goes, a save
// must not be lost or half there. So a file is written as NAME.new and gets its name when it is complete and on the
// disk; what the game deletes becomes NAME.old and is really deleted with the next picture (CardPicture), when the game
// has done everything that belongs together. What is left over from a killed program is put in order at the start
// (Restore). The game sees none of these names, nor the save for a mission that has failed (MissionRetry.cpp)
#define OLD ".old"
#define NEW ".new"
#define RETRY ".retry"

static bool
EndsWith(const char *name, const char *end)
{
	uint32 n = strlen(name), m = strlen(end);
	return n > m && strcmp(name + n - m, end) == 0;
}

static void
SyncDirectoryOf(const char *path) // the names in it are on the disk
{
#ifndef _WIN32 // there RenameOver has seen to it
	char dir[1024];
	snprintf(dir, sizeof(dir), "%s", path);
	if (char *p = strrchr(dir, '/'))
		*p = 0;
	int f = open(dir, O_RDONLY | O_DIRECTORY);
	if (f >= 0) {
		fsync(f);
		close(f);
	}
#endif
}

// restore false: the files with the end OLD are not needed any more. True: only if there is a new one: the same name,
// or for a save (its name begins with the number of the slot) any with this number
static void
CleanDirectory(const char *path, bool restore)
{
	enum { MAX_FILES = 256 };
	char *names[MAX_FILES], from[1400], to[1400];
	int32 num = 0;
	DIR *d = opendir(path);
	if (d == nil)
		return;
	while (struct dirent *e = readdir(d))
		if (num < MAX_FILES)
			names[num++] = strdup(e->d_name);
	closedir(d);
	bool changed = false;
	for (int32 i = 0; i < num; i++) {
		snprintf(from, sizeof(from), "%s/%s", path, names[i]);
		if (EndsWith(names[i], NEW)) {
			if (restore)
				changed |= unlink(from) == 0;
		} else if (EndsWith(names[i], OLD)) {
			const uint32 length = strlen(names[i]) - strlen(OLD);
			bool replaced = !restore;
			for (int32 j = 0; j < num && !replaced; j++)
				if (!EndsWith(names[j], OLD) && !EndsWith(names[j], NEW))
					replaced = names[i][0] >= '0' && names[i][0] <= '9'
						? names[j][0] == names[i][0]
						: strlen(names[j]) == length && strncmp(names[j], names[i], length) == 0;
			snprintf(to, sizeof(to), "%s/%.*s", path, (int)length, names[i]);
			changed |= (replaced ? unlink(from) : RenameOver(from, to)) == 0;
			if (!replaced)
				PlatformLog("memory card: %s was not replaced completely, the old one is back\n", to);
		}
	}
	if (changed)
		SyncDirectoryOf(from);
	for (int32 i = 0; i < num; i++)
		free(names[i]);
}

static void
CleanCard(bool restore)
{
	DIR *d = opendir(gRoot);
	if (d == nil)
		return;
	while (struct dirent *e = readdir(d)) {
		char path[1024];
		snprintf(path, sizeof(path), "%s/%s", gRoot, e->d_name);
		struct stat st;
		if (e->d_name[0] != '.' && lstat(path, &st) == 0 && S_ISDIR(st.st_mode))
			CleanDirectory(path, restore);
	}
	closedir(d);
}

// A file could not be written: what the game has deleted for it comes back at once, before the next picture throws it
// away
static void
KeepOldFiles(const char *path)
{
	char dir[1024];
	snprintf(dir, sizeof(dir), "%s", path);
	if (char *p = strrchr(dir, '/'))
		*p = 0;
	PlatformLog("memory card: %s could not be written\n", path);
	CleanDirectory(dir, true);
	gOldFiles = false;
	gSaveFailed = true;
}

// after each picture
void
CardPicture()
{
	if (gOldFiles)
		CleanCard(false);
	gOldFiles = gSaveFailed = false;
}

bool
CardIsWriting()
{
	for (int32 i = 0; i < 8; i++)
		if (gHandles[i] >= 0 && gWritten[i][0])
			return true;
	return false;
}

static bool gEscaped; // the disk does not take every name (exFAT and FAT of the handhelds: "1: Slacker"): such letters
					  // are written as %3A

void
CardDirectory(const char *path)
{
	if (path == nil)
		return;
	snprintf(gRoot, sizeof(gRoot), "%s", path);
	char plain[420], hard[420];
	snprintf(plain, sizeof(plain), "%s/.test", gRoot);
	snprintf(hard, sizeof(hard), "%s/.te:st.", gRoot);
	const int a = open(plain, O_WRONLY | O_CREAT, 0644), b = open(hard, O_WRONLY | O_CREAT, 0644);
	gEscaped = (a >= 0 && b < 0) || getenv(GAME_ENV "CARDNAMES"); // LCS_CARDNAMES: test
	if (a >= 0) {
		close(a);
		unlink(plain);
	}
	if (b >= 0) {
		close(b);
		unlink(hard);
	}
#ifdef _WIN32
	gEscaped = true; // "a:b" can be opened there, but it is a hidden part of the file "a"
#endif
	CleanCard(true);
}

static void
Escape(char *out, uint32 size, const char *path)
{
	uint32 n = 0;
	for (const char *p = path; *p && n + 4 < size; p++) {
		const bool last = p[1] == 0 || p[1] == '/',
				   dot = (*p == '.' || *p == ' ') && last && p > path &&
			p[-1] != '/'; // at the end of a name they get lost
		if (gEscaped && ((uint8)*p < 32 || (uint8)*p >= 127 || strchr(":*?\"<>|\\%", *p) || dot))
			n += snprintf(out + n, size - n, "%%%02X", (uint8)*p);
		else
			out[n++] = *p;
	}
	out[n] = 0;
}

static void
Unescape(char *name)
{
	if (!gEscaped)
		return;
	char *to = name;
	for (const char *p = name; *p; p++) {
		unsigned int c;
		if (*p == '%' && sscanf(p + 1, "%2x", &c) == 1 && p[1] && p[2]) {
			*to++ = c;
			p += 2;
		} else
			*to++ = *p;
	}
	*to = 0;
}

static int
Done(int32 command, int32 result)
{
	gCommand = command;
	gResult = result;
	gPending = true;
	PlatformSpend(CYCLES_PER_MS);
	return 0;
}
static bool
Present(int port)
{
	return port == 0 && gRoot[0];
}

// Path of a file on the card; never outside of the directory
static bool
Path(char *out, uint32 size, const char *name)
{
	char full[512];
	if (name[0] == '/')
		snprintf(full, sizeof(full), "%s", name);
	else
		snprintf(full, sizeof(full), "%s/%s", gCurrent, name);
	for (const char *p = full; (p = strstr(p, ".."));
		p += 2) // the part ".." is refused; "1: In the beginning..." is the name of a save
		if ((p == full || p[-1] == '/') && (p[2] == 0 || p[2] == '/'))
			return false;
	char name2[1000];
	Escape(name2, sizeof(name2), full);
	snprintf(out, size, "%s%s", gRoot, name2);
	for (uint32 n = strlen(out); n && out[n - 1] == '/'; n--)
		out[n - 1] = 0;
	return true;
}

static void
Date(sceMcStDateTime *out, time_t t)
{
	struct tm *d = gmtime(&t);
	out->Resv2 = 0;
	out->Sec = d->tm_sec;
	out->Min = d->tm_min;
	out->Hour = d->tm_hour;
	out->Day = d->tm_mday;
	out->Month = d->tm_mon + 1;
	out->Year = d->tm_year + 1900;
}

// The card lists its files in the order in which they were made. The game writes ".", "..", its first file, icon.sys
// and the icon before the saves, whose names begin with a digit, and looks for saves from the 6th entry on
static int32
ListGroup(const char *name)
{
	return name[0] == '.' ? 0 : name[0] >= '0' && name[0] <= '9' ? 2 : 1;
}
static bool
IsListedBefore(const char *a, const char *b)
{
	int32 x = ListGroup(a), y = ListGroup(b);
	return x != y ? x < y : strcmp(a, b) < 0;
}

static bool
Matches(const char *pattern, const char *name)
{
	if (*pattern == '*')
		return Matches(pattern + 1, name) || (*name && Matches(pattern, name + 1));
	if (*pattern == 0)
		return *name == 0;
	return *name && (*pattern == '?' || *pattern == *name) && Matches(pattern + 1, name + 1);
}

extern "C" {
int
sceMcInit()
{
	return 0;
}
int
sceMcSync(int mode, int *cmd, int *result)
{
	if (!gPending)
		return -1;
	gPending = false;
	if (cmd)
		*cmd = gCommand;
	if (result)
		*result = gResult;
	return 1;
}
int
sceMcGetInfo(int port, int slot, int *type, int *free, int *format)
{
	if (type)
		*type = Present(port) ? sceMcTypePS2 : sceMcTypeNoCard;
	if (free)
		*free = Present(port) ? 7000 : 0;
	if (format)
		*format = Present(port) && gFormatted;
	return Done(sceMcFuncNoCardInfo, Present(port) ? sceMcResSucceed : -10);
}
int
sceMcOpen(int port, int slot, const char *name, int mode)
{
	char path[1024];
	if (!Present(port) || !Path(path, sizeof(path), name))
		return Done(sceMcFuncNoOpen, sceMcResNoEntry);
	for (int32 i = 0; i < 8; i++)
		if (gHandles[i] < 0) {
			gWritten[i][0] = 0;
			gFailed[i] = false;
			if (mode & SCE_CREAT) { // the game makes only new files, or writes the old ones again from the beginning
				strcpy(gWritten[i], path);
				strcat(path, NEW);
				gHandles[i] = open(path, O_RDWR | O_CREAT | O_TRUNC, 0644);
				if (gHandles[i] < 0)
					KeepOldFiles(gWritten[i]);
			} else
				gHandles[i] = open(path,
					((mode & 3) == SCE_RDONLY ? O_RDONLY
							: (mode & 3) == 2 ? O_WRONLY
											  : O_RDWR) |
						(mode & SCE_CREAT ? O_CREAT : 0),
					0644);
			return Done(sceMcFuncNoOpen, gHandles[i] < 0 ? sceMcResNoEntry : i);
		}
	return Done(sceMcFuncNoOpen, sceMcResUpLimitHandle);
}
int
sceMcClose(int fd)
{
	if ((uint32)fd >= 8 || gHandles[fd] < 0)
		return Done(sceMcFuncNoClose, sceMcResNoEntry);
	bool ok = true;
	if (gWritten[fd][0]) {
		char path[1040];
		snprintf(path, sizeof(path), "%s%s", gWritten[fd], NEW);
		const bool lasting = !EndsWith(gWritten[fd], RETRY); // that one is only for now, do not wait for the disk
		ok = !lasting || fsync(gHandles[fd]) == 0;
		// first: Windows does not rename an open file
		ok = close(gHandles[fd]) == 0 && ok && !gFailed[fd] && !gSaveFailed;
		ok = ok && RenameOver(path, gWritten[fd]) == 0;
		if (!ok)
			KeepOldFiles(gWritten[fd]);
		if (lasting)
			SyncDirectoryOf(path);
	} else
		close(gHandles[fd]);
	gHandles[fd] = -1;
	return Done(sceMcFuncNoClose, ok ? sceMcResSucceed : sceMcResNoEntry);
}
int
sceMcRead(int fd, void *buf, int size)
{
	return Done(sceMcFuncNoRead,
		(uint32)fd < 8 && gHandles[fd] >= 0 ? (int32)read(gHandles[fd], buf, size) : (int32)sceMcResNoEntry);
}
int
sceMcWrite(int fd, const void *buf, int size)
{
	if ((uint32)fd >= 8 || gHandles[fd] < 0)
		return Done(sceMcFuncNoWrite, sceMcResNoEntry);
	const int32 written = (int32)write(gHandles[fd], buf, size);
	if (written != size)
		gFailed[fd] = true; // the game looks only at the result of sceMcClose
	return Done(sceMcFuncNoWrite, written);
}
int
sceMcFlush(int fd)
{
	return Done(sceMcFuncNoFlush, sceMcResSucceed);
}
int
sceMcMkdir(int port, int slot, const char *name)
{
	char path[1024];
	if (!Present(port) || !Path(path, sizeof(path), name))
		return Done(sceMcFuncNoMkdir, sceMcResNoEntry);
	return Done(sceMcFuncNoMkdir, mkdir(path, 0755) == 0 ? sceMcResSucceed : sceMcResNoEntry);
}
int
sceMcChdir(int port, int slot, const char *name, char *pwd)
{
	char path[1024];
	struct stat st;
	if (pwd)
		strcpy(pwd, gCurrent[0] ? gCurrent : "/");
	if (!Present(port) || !Path(path, sizeof(path), name) || stat(path, &st) < 0 || !S_ISDIR(st.st_mode))
		return Done(sceMcFuncNoChDir, sceMcResNoEntry);
	snprintf(gCurrent, sizeof(gCurrent), "%s", path + strlen(gRoot));
	Unescape(gCurrent);
	return Done(sceMcFuncNoChDir, sceMcResSucceed);
}
int
sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table)
{
	char path[1024];
	if (!Present(port) || !Path(path, sizeof(path), name))
		return Done(sceMcFuncNoGetDir, sceMcResNoEntry);
	char *pattern = strrchr(path, '/');
	*pattern++ = 0;
	Unescape(pattern);
	DIR *d = opendir(path);
	if (d == nil)
		return Done(sceMcFuncNoGetDir, sceMcResNoEntry);
	enum { MAX_FILES = 256 };
	char *names[MAX_FILES];
	int32 numNames = 0, n = 0;
	while (struct dirent *e = readdir(d))
		if (numNames < MAX_FILES && !EndsWith(e->d_name, OLD) && !EndsWith(e->d_name, NEW) &&
			!EndsWith(e->d_name, RETRY)) {
			Unescape(e->d_name);
			int32 i = numNames++;
			for (; i > 0 && IsListedBefore(e->d_name, names[i - 1]); i--)
				names[i] = names[i - 1];
			names[i] = strdup(e->d_name);
		}
	closedir(d);
	bool root = strcmp(path, gRoot) == 0;
	for (int32 i = 0; i < numNames; free(names[i++])) {
		if (n >= maxent || !Matches(pattern, names[i]) || (root && names[i][0] == '.'))
			continue;
		char file[2100], onDisk[1000];
		struct stat st;
		Escape(onDisk, sizeof(onDisk), names[i]);
		snprintf(file, sizeof(file), "%s/%s", path, names[i][0] == '.' ? names[i] : onDisk);
		if (stat(file, &st) < 0)
			continue;
		memset(&table[n], 0, sizeof(table[n]));
		Date(&table[n]._Create, st.st_mtime);
		Date(&table[n]._Modify, st.st_mtime);
		table[n].FileSizeByte = S_ISDIR(st.st_mode) ? 2 : st.st_size;
		table[n].AttrFile = (S_ISDIR(st.st_mode) ? 0x8427 : 0x8417) | sceMcFileAttrClosed;
		snprintf((char *)table[n].EntryName, sizeof(table[n].EntryName), "%s", names[i]);
		n++;
	}
	return Done(sceMcFuncNoGetDir, n);
}
int
sceMcDelete(int port, int slot, const char *name)
{
	char path[1024];
	if (gSaveFailed || !Present(port) || !Path(path, sizeof(path), name) || strlen(path) <= strlen(gRoot) + 1)
		return Done(sceMcFuncNoDelete, sceMcResNoEntry);
	struct stat st;
	bool ok = false;
	if (stat(path, &st) == 0) {
		if (S_ISDIR(st.st_mode)) {
			CleanDirectory(path, false); // it is empty for the game
			ok = rmdir(path) == 0;
		} else {
			char old[1040];
			snprintf(old, sizeof(old), "%s%s", path, OLD);
			gOldFiles = true;
			ok = RenameOver(path, old) == 0;
		}
	}
	return Done(sceMcFuncNoDelete, ok ? sceMcResSucceed : sceMcResNoEntry);
}
int
sceMcFormat(int port, int slot)
{
	return Done(sceMcFuncNoFormat, Present(port) ? sceMcResSucceed : sceMcResNoEntry);
} // nothing is deleted
int
sceMcSetFileInfo(int port, int slot, const char *name, const char *info, unsigned int valid)
{
	return Done(sceMcFuncNoFileInfo, Present(port) ? sceMcResSucceed : sceMcResNoEntry);
}
int
sceMcGetEntSpace(int port, int slot, const char *path)
{
	return Done(sceMcFuncNoEntSpace, Present(port) ? 100 : (int32)sceMcResNoEntry);
}

// The clock of the console: the day the program was built plus the virtual time, so that every run is the same; in real
// time the clock of this machine
#define BCD(n) ((n) / 10 * 16 + (n) % 10)
int
sceCdReadClock(sceCdCLOCK *c)
{
	if (gRealTime) {
		time_t now = time(0);
		struct tm *d = localtime(&now);
		c->stat = 0;
		c->pad = 0;
		c->second = BCD(d->tm_sec);
		c->minute = BCD(d->tm_min);
		c->hour = BCD(d->tm_hour);
		c->day = BCD(d->tm_mday);
		c->month = BCD(d->tm_mon + 1);
		c->year = BCD(d->tm_year % 100);
		return 1;
	}
	uint32 s = (uint32)(gNow / CYCLES_PER_MS / 1000) + 12 * 3600;
	c->stat = 0;
	c->pad = 0;
	c->second = BCD(s % 60);
	c->minute = BCD(s / 60 % 60);
	c->hour = BCD(s / 3600 % 24);
	c->day = BCD(11 + s / 86400 % 18);
	c->month = 5;
	c->year = 6;
	return 1;
}
void
sceScfGetLocalTimefromRTC(sceCdCLOCK *clock)
{
}
}
