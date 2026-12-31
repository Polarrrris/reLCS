// Files on the disc (0x2e5d18-0x2e65d8). Names see cdfile.h
#include "types.h"
#include "cdfile.h"
#include "cdstream.h"

enum { MAX_DISC_FILES = 512, MAX_OPEN_FILES = 32, DISC_NAMES_SIZE = 8192 };
enum { FIO_S_IFMT = 0xF000, FIO_S_IFDIR = 0x1000, FIO_S_IFREG = 0x2000 };

struct sceCdlFILE {
	uint32 lsn, size;
	char name[16];
	uint8 date[8];
	uint32 flag;
};
struct sceDirent {
	uint32 mode, attr, size;
	uint8 ctime[8], atime[8], mtime[8];
	uint32 hisize, privateData[6];
	char name[256];  // 0x40
	void *privateName;
};
struct sDiscEntry {
	const char *name;
	int32 unk_4;  // never set
	uint32 sector, size;
};
struct sDiscFile {
	const char *name; // 0x00, nil: free
	uint32 sector;  // 0x04
	int32 size;  // 0x08
	int32 position;  // 0x0C
	int32 id;  // 0x10
};

extern "C" {
int sceDopen(const char *name);
int sceDclose(int fd);
int sceDread(int fd, sceDirent *dirent);
int sceCdSearchFile(sceCdlFILE *file, const char *name);
#if !defined(LCS_PC) || __GNUC__ >= 16 // otherwise string.h is there: cmake/game_names.h
char *strstr(const char *, const char *);
#endif
char *strcat(char *, const char *);
void DelayThread(uint32);
}
void CdStreamUpdate(); // 0x1F4B58
void ReadDiscDirectory(const char *directory); // 0x2E5EB8
void MakeDiscName(char *out, const char *name); // 0x2E6048

bool gbCutsceneOverlayBusy = false; // 0x3D7BE8, name ours
int32 gDiscError = 0;  // 3d7bec
uint16 *gDiscErrorText = nil; // 3d7bf0, name ours

uint8 gUmdReadTail[16];  // 628a60
char gDiscNames[DISC_NAMES_SIZE]; // 628a70
sDiscEntry gDiscEntries[MAX_DISC_FILES]; // 62aa70
sDiscFile gDiscFiles[MAX_OPEN_FILES]; // 62ca70
int32 gLastReadSize;  // 3d9ac0

cUmdFile *
UmdOpen(const char *name)
{
	return (cUmdFile *)(intptr)CdFileOpen(name);
}

void
UmdClose(cUmdFile *file)
{
	CdFileClose((intptr)file);
}

int32
UmdSeek(cUmdFile *file, int32 offset, int32 origin)
{
	return CdFileSeek((intptr)file, offset, origin);
}

int32
UmdLength(cUmdFile *file)
{
	return CdFileGetSize((intptr)file);
}

int32
UmdRead(cUmdFile *file, void *buffer, uint32 size)
{
	uint32 fullSize = (size + 15) & ~15; // so much is written: keep what is behind the buffer
	if (fullSize != size)
		memcpy(gUmdReadTail, (uint8 *)buffer + size, fullSize - size);
	CdFileRead((intptr)file, buffer, size, nil, 5);
	while (CdStreamGetStatus(5) != STREAM_NONE) {
		CdStreamUpdate();
		DelayThread(1000);
	}
	if (fullSize != size)
		memcpy((uint8 *)buffer + size, gUmdReadTail, fullSize - size);
	return size;
}

void
UmdCancel(cUmdRequest *)
{
}

int32
UmdWait(cUmdRequest *, int32 *result)
{
	*result = gLastReadSize;
	return 1;
}

void
InitialiseDiscDirectory() // 0x2E5E88
{
	ReadDiscDirectory("cdrom0:");
}
int32 gDiscNamesUsed = 0; // 3d7c00
int32 gNumDiscEntries = 0; // 3d7c04

bool
IsDiscError()
{
	return gDiscError != 0;
}

void
ReadDiscDirectory(const char *directory)
{
	char name[256];
	sceDirent dirent;
	sceCdlFILE file;

	int32 fd = sceDopen(directory);
	if (fd < 0)
		return;
	int32 more;
	do {
		more = sceDread(fd, &dirent);
		if (more == 0)
			break;
		int32 mode = dirent.mode & FIO_S_IFMT;
		strcpy(name, directory);
		strcat(name, "\\");
		strcat(name, dirent.name);
		if (mode == FIO_S_IFREG) {
			char *discName = &gDiscNames[gDiscNamesUsed];
			strcpy(discName, name + 7); // without "cdrom0:"
			sceCdSearchFile(&file, discName);
			gDiscEntries[gNumDiscEntries].name = discName;
			gDiscEntries[gNumDiscEntries].sector = file.lsn;
			gDiscEntries[gNumDiscEntries].size = file.size;
			gDiscNamesUsed += strlen(discName) + 1;
			gNumDiscEntries++;
		}
		if (mode == FIO_S_IFDIR && strcmp(dirent.name, ".") != 0 && strcmp(dirent.name, "..") != 0)
			ReadDiscDirectory(name);
	} while (more != 0);
	sceDclose(fd);
}
int32 gNumOpenFiles = 0; // 3d7c1c
int32 gLastFileId = -1;  // 3d7c20

void
MakeDiscName(char *out, const char *name)
{
	const char *in = name;
	char *end = out;
	while (*in != '\0') {
		char c = *in++;
		if (c == '/')
			c = '\\';
		else if (c >= 'a' && c <= 'z')
			c -= 'a' - 'A';
		*out++ = c;
		if (c != ' ') // blanks at the end are left out
			end = out;
	}
	*end = '\0';
	if (strstr(name, ";1") == nil)
		strcat(out, ";1");
}
int32 gNumReads = 0;  // 3d7c2c

int32
FindCdFile(const char *name, const char **entryName, uint32 *sector, uint32 *size)
{
	char discName[256];
	int32 i = 0;

	MakeDiscName(discName, name);
	const char *search = strstr(discName, "cdrom0:") ? discName + 7 : discName;
	for (; i < gNumDiscEntries; i++)
		if (strcmp(gDiscEntries[i].name, search) == 0)
			break;
	if (i == gNumDiscEntries)
		return 0;
	if (entryName)
		*entryName = gDiscEntries[i].name;
	if (sector)
		*sector = gDiscEntries[i].sector;
	if (size)
		*size = gDiscEntries[i].size;
	return 1;
}

int32
CdFileOpen(const char *name)
{
	char discName[256];
	int32 i = 0;

	MakeDiscName(discName, name);
	for (; i < gNumDiscEntries; i++)
		if (strcmp(gDiscEntries[i].name, discName + 7) == 0) // the name must begin with "cdrom0:"
			break;
	if (i == gNumDiscEntries)
		return 0;
	if (gLastFileId == -1)
		memset(gDiscFiles, 0, sizeof(gDiscFiles));
	int32 file = 1;  // 0 stands for an error
	while (file < MAX_OPEN_FILES && gDiscFiles[file].name != nil)
		file++;
	if (file == MAX_OPEN_FILES)
		return 0;
	gDiscFiles[file].name = gDiscEntries[i].name;
	gDiscFiles[file].sector = gDiscEntries[i].sector;
	gDiscFiles[file].size = gDiscEntries[i].size;
	gDiscFiles[file].id = ++gLastFileId;
	gDiscFiles[file].position = 0;
	gNumOpenFiles++;
	return file;
}

int32
CdFileClose(int32 file)
{
	gDiscFiles[file].name = nil;
	gNumOpenFiles--;
	return 0;
}

int32
CdFileSeek(int32 file, int32 offset, int32 origin)
{
	if (origin == 2)
		offset = gDiscFiles[file].size - offset;
	else if (origin == 1)
		offset += gDiscFiles[file].position;
	gDiscFiles[file].position = offset < 0 ? 0 : offset;
	gDiscFiles[file].position =
		gDiscFiles[file].size < gDiscFiles[file].position ? gDiscFiles[file].size : gDiscFiles[file].position;
	return 0;
}

int32
CdFileGetSize(int32 file)
{
	return gDiscFiles[file].size;
}

int32
CdFileTell(int32 file)
{
	return gDiscFiles[file].position;
}

cUmdRequest *
CdFileRead(int32 file, void *buffer, int32 size, void (*)(cUmdRequest *), int32 channel)
{
	//! GUESS: a second variable with the number of the file; without it a register differs
	int32 index = file;
	if (size & 31)
		DebugPrintf("UmdStreamRead %s (%x) size %x fpos %x\n", gDiscFiles[file].name, gDiscFiles[file].size, size,
			gDiscFiles[file].position);
	if (gDiscFiles[index].position & (CDSTREAM_SECTOR_SIZE - 1))
		DebugPrintf("UmdStreamRead %s (%x) size %x fpos %x\n", gDiscFiles[index].name, gDiscFiles[index].size, size,
			gDiscFiles[index].position);
	gLastReadSize = (uint32)(size + CDSTREAM_SECTOR_SIZE - 1) / CDSTREAM_SECTOR_SIZE * CDSTREAM_SECTOR_SIZE;
	// a negative size: bytes, not sectors
	CdStreamRead(channel, buffer, gDiscFiles[index].sector + gDiscFiles[index].position / CDSTREAM_SECTOR_SIZE, -size);
	int32 &position = gDiscFiles[index].position;
	int32 next = position + size;
	position = next < 0 ? 0 : next;
	position = gDiscFiles[index].size < position ? gDiscFiles[index].size : position;
	return (cUmdRequest *)++gNumReads;
}

cUmdRequest *
CdFileReadAsync(int32 file, void *buffer, int32 size, int32, void (*callback)(cUmdRequest *))
{
	return CdFileRead(file, buffer, size, callback, 4);
}
