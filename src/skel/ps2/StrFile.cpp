// Film player: the file, on the disc (streamed by the CD library) or on the host (0x145268-0x1455f0). Names ours
#include "movie.h"
#include "general.h"
#include "debug.h"
// the macro of ctype.h: the original reads the table here, no call
#define toupper(c) \
	({ \
		int c_ = (c); \
		(_ctype_ + 1)[c_] & 2 ? c_ - 'a' + 'A' : c_; \
	})
extern "C" {
char *index(const char *s, int c);
int sprintf(char *buf, const char *format, ...);
char *strncpy(char *dst, const char *src, unsigned int n);
}

int32
StrFileOpen(sStrFile *file, char *name)
{
	char path[256];
	char device[64];
	char *p = index(name, ':');
	if (p) {
		int32 length = p - name;
		strncpy(device, name, length);
		device[length] = '\0';
		p++;
		if (strcmp(device, "cdrom0") == 0) {
			int32 n = strlen(p);
			file->m_bOnDisc = true;
			for (int32 i = 0; i < n; i++) {
				if (p[i] == '/')
					p[i] = '\\';
				p[i] = toupper(p[i]);
			}
			const char *version = index(name, ';') ? "" : ";1";
			sprintf(path, "%s%s", p, version);
		} else {
			file->m_bOnDisc = false;
			sprintf(path, "%s:%s", device, p);
		}
	} else {
		strcpy(device, "host0");
		file->m_bOnDisc = false;
		sprintf(path, "%s:%s", device, name);
	}

	DebugPrintf("file: %s\n", path);
	if (file->m_bOnDisc) {
		sCdMode mode;
		if (!gMovie->m_bDiscReady) {
			sceCdDiskReady(0);
			gMovie->m_bDiscReady = true;
		}
		file->m_iopBuffer = sceSifAllocIopHeap(80 * 2048 + 16);
		if (!sceCdStInit(80, 5, ((uint32)file->m_iopBuffer + 15) / 16 * 16)) {
			DebugPrintf("CdStInit failed!\n");
			return false;
		}
		if (!sceCdSearchFile(&file->m_file, path)) {
			DebugPrintf("Cannot open '%s'(sceCdSearchFile)\n", path);
			return false;
		}
		file->m_size = file->m_file.size;
		mode.tryCount = 0;
		mode.spindleControl = 0;
		mode.dataPattern = 0;
		sceCdStStart(file->m_file.lsn, &mode);
	} else {
		file->m_handle = sceOpen(path, 1);
		if (file->m_handle < 0) {
			DebugPrintf("Cannot open '%s'(sceOpen)\n", path);
			return false;
		}
		file->m_size = sceLseek(file->m_handle, 0, 2);
		if (file->m_size < 0) {
			DebugPrintf("sceLseek() fails (%s): %d\n", path, file->m_size);
			sceClose(file->m_handle);
			return false;
		}
		if (sceLseek(file->m_handle, 0, 0) < 0) {
			DebugPrintf("sceLseek() fails (%s)\n", path);
			sceClose(file->m_handle);
			return false;
		}
	}
	return true;
}

int32
StrFileClose(sStrFile *file)
{
	if (file->m_bOnDisc) {
		sceCdStStop();
		sceSifFreeIopHeap(file->m_iopBuffer);
	} else
		sceClose(file->m_handle);
	return true;
}

int32
StrFileRead(sStrFile *file, void *buffer, int32 size)
{
	int32 count;
	if (file->m_bOnDisc) {
		uint32 error;
		count = sceCdStRead(size >> 11, (uint32 *)buffer, 1, &error) << 11;
	} else
		count = sceRead(file->m_handle, buffer, size);
	return count;
}
