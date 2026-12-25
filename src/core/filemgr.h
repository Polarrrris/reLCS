// CFileMgr
#pragma once
#include "types.h"
class CFileMgr { public:
	static void Initialise();
	static void SetDir(const char *dir);
	static uintptr OpenFile(const char *file, const char *mode);
	static size_t Read(uintptr fd, char *buf, size_t len);
	static int32 Seek(uintptr fd, int32 offset, int32 whence);
	static bool ReadLine(uintptr fd, char *buf, int32 len);
	static int32 CloseFile(uintptr fd);
	static int32 LoadFile(const char *file, uint8 *buf, int32 maxlen, const char *mode);
};
