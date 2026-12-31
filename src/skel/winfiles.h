// winfiles.h: the few calls for files that Windows has under other names. Included after the system's headers
#pragma once
#ifdef _WIN32
#include <io.h>
#include <direct.h>
#include <windows.h>
#undef near
#undef far
#undef min
#undef max
#undef GetObject
#define O_CLOEXEC O_NOINHERIT
inline ssize_t
pread(int file, void *out, size_t bytes, long long offset) // from several threads: the place of the file is not used
{
	OVERLAPPED at = {};
	at.Offset = (DWORD)offset;
	at.OffsetHigh = (DWORD)(offset >> 32);
	DWORD done = 0;
	if (!ReadFile((HANDLE)_get_osfhandle(file), out, (DWORD)bytes, &done, &at) && GetLastError() != ERROR_HANDLE_EOF)
		return -1;
	return done;
}
inline int
mkdir(const char *path, int)
{
	return _mkdir(path);
}
inline int
fsync(int file)
{
	return _commit(file);
}
#define lstat stat
inline int
RenameOver(const char *from, const char *to)
{
	return MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) ? 0 : -1;
} // rename does not replace there
#else
#define RenameOver rename
#endif
