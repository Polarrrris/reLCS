// CdStream: reading in the background
#pragma once
#include "types.h"
enum { CDSTREAM_SECTOR_SIZE = 2048 };
enum {
	STREAM_NONE = 0,
	STREAM_SUCCESS = 1,
	STREAM_WAITING = 250,
	STREAM_READING = 255
}; // as in Vice City; 0, 250 and 255 ok
extern "C" { // names without parameters in the table
int32 CdStreamRead(int32 channel, void *buffer, uint32 offset, uint32 size);
int32 CdStreamGetStatus(int32 channel);
int32 CdStreamSync(int32 channel);
}
int32 CdStreamGetLastPosn();
bool CdStreamAddImage(const char *name); // 0x1F6F18
