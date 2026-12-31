// CFileMgr: thin layer over the file functions of the RSL library
#include "types.h"
#include "filemgr.h"

extern "C" {
void SkySetDirectory(const char *dir);
char *strcat(char *, const char *);
}
void *RslfOpen(const char *name, const char *mode); // the table has a third argument (int), which nobody passes
int32 RslfRead(void *buf, uint32 size, uint32 count, void *file); // 2daa90
int32 RslfSeek(void *file, long offset, int32 whence);
int32 RslfClose(void *file);

static char ms_rootDirName[] = "cdrom0:\\";
static char ms_dirName[128];

void
CFileMgr::Initialise()
{
	SkySetDirectory("cdrom0:\\");
}

void
CFileMgr::SetDir(const char *dir)
{
	strcpy(ms_dirName, ms_rootDirName);
	if (*dir != '\0') {
		strcat(ms_dirName, dir);
		if (dir[strlen(dir) - 1] != '\\')
			strcat(ms_dirName, "\\");
	}
	SkySetDirectory(ms_dirName);
}

int32
CFileMgr::LoadFile(const char *file, uint8 *buf, int32 maxlen, const char *mode)
{
	void *f = RslfOpen(file, mode);
	if (f == nil)
		return -1;
	int32 len = 0;
	int32 n;
	do {
		n = RslfRead(buf + len, 1, 0x4000, f);
		if (n < 0)
			return -1; // the file stays open
		len += n;
	} while (n == 0x4000);
	buf[len] = '\0';
	RslfClose(f);
	return len;
}

uintptr
CFileMgr::OpenFile(const char *file, const char *mode)
{
	return (uintptr)RslfOpen(file, mode);
}

size_t
CFileMgr::Read(uintptr fd, char *buf, size_t len)
{
	return RslfRead(buf, 1, len, (void *)fd);
}

int32
CFileMgr::Seek(uintptr fd, int32 offset, int32 whence)
{
	return RslfSeek((void *)fd, offset, whence) != 0;
}

int32
CFileMgr::CloseFile(uintptr fd)
{
	return RslfClose((void *)fd);
}
