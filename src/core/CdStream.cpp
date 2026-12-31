// CdStream (0x1f6a08-0x1f6f64): requests for the module of the IOP that reads the disc
#include "types.h"
#include "cdstream.h"
#include "cdfile.h"
#include "text.h"
#include "timer.h"

int32 CdStreamGetError();
enum { CDSTREAM_RPC_ID = 0x65686577 };
enum {
	CDSTREAM_INIT,
	CDSTREAM_READ,
	CDSTREAM_GETSTATUS,
	CDSTREAM_SYNC,
	CDSTREAM_GETLASTPOSN,
	CDSTREAM_GETERROR
}; // names ours
enum { DISCERROR_FIRST = 251 };

struct sceSifClientData {
	int32 rpc[9];
	void *serve;
	int32 unk[2];
}; // serve at 0x24
struct sCdStreamRequest {
	int32 channel;
	void *buffer;
	uint32 offset;
	int32 size;
	int32 unk;
	int32 pad[3];
};
struct sCdStreamResult {
	int32 value;
	int32 error;
	int32 pad[2];
};

extern "C" {
void sceSifInitRpc(uint32 mode);
int sceSifBindRpc(sceSifClientData *client, uint32 id, uint32 mode);
int sceSifCallRpc(sceSifClientData *client, uint32 function, uint32 mode, void *send, int sendSize, void *receive,
	int receiveSize, void (*end)(void *), void *endParam);
void sceSifWriteBackDCache(void *start, void *end); // as the table's AddToQueue
}
void SetDiscError(int32 error);
extern int32 gDiscError; // in CdFile.cpp
uint16 *gDiscErrorText = nil; // 3d7bf0, name ours

char gCdImageNames[8][64]; // 427e40
sceSifClientData gCdStreamClient __attribute__((aligned(64))); // 428040
sCdStreamRequest gCdStreamRequest __attribute__((aligned(64))); // 428080
sCdStreamResult gCdStreamResult __attribute__((aligned(64))); // 4280c0
int32 gNumImages; // 3d9890, as in Vice City

extern "C" void
CdStreamInit(int32 numChannels)
{
	sceSifInitRpc(0);
	while (true) {
		if (sceSifBindRpc(&gCdStreamClient, CDSTREAM_RPC_ID, 0) < 0)
			debug("sceSifBindRpc to Cdvd Stream module failed");
		if (gCdStreamClient.serve != nil)
			break;
		for (int32 i = 10000; i != 0; i--)
			;
	}
	gCdStreamRequest.channel = numChannels;
	sceSifCallRpc(&gCdStreamClient, CDSTREAM_INIT, 0, &gCdStreamRequest, 4 * sizeof(void *), nil, 0, nil, nil);
}

void
SetDiscError(int32 error)
{
	bool pause = false;
	uint16 *text = nil;

	switch (error) {
	case DISCERROR_FIRST:
		text = CText::GetInstance()->Get("OPENCD");
		pause = true;
		break;
	case DISCERROR_FIRST + 1:
		text = CText::GetInstance()->Get("WRONGCD");
		pause = true;
		break;
	case DISCERROR_FIRST + 2:
		text = CText::GetInstance()->Get("NOCD");
		pause = true;
		break;
	case DISCERROR_FIRST + 3:
		text = CText::GetInstance()->Get("LOADIN2");
		pause = true;
		break;
	case DISCERROR_FIRST + 4:
		text = CText::GetInstance()->Get("CDERROR");
		pause = true;
		break;
	}
	gDiscError = error;
	gDiscErrorText = text;
	if (pause)
		CTimer::m_CodePause = pause;
}

void
CdStreamUpdateError() // 0x1F6C78
{
	CdStreamGetError();
	SetDiscError(gCdStreamResult.error);
}

extern "C" int32
CdStreamRead(int32 channel, void *buffer, uint32 offset, uint32 size)
{
	// a negative size: bytes, not sectors
	int32 bytes = (int32)size < 0 ? -(int32)size : (int32)size * CDSTREAM_SECTOR_SIZE;
	sceSifWriteBackDCache(buffer, (uint8 *)buffer + ((bytes + CDSTREAM_SECTOR_SIZE - 1) & ~(CDSTREAM_SECTOR_SIZE - 1)));
	gCdStreamRequest.channel = channel;
	gCdStreamRequest.buffer = buffer;
	gCdStreamRequest.offset = offset;
	gCdStreamRequest.size = size;
	gCdStreamRequest.unk = 0;
	sceSifCallRpc(
		&gCdStreamClient, CDSTREAM_READ, 0, &gCdStreamRequest, 4 * sizeof(void *), &gCdStreamResult, 16, nil, nil);
	SetDiscError(gCdStreamResult.error);
	return gCdStreamResult.value;
}

extern "C" int32
CdStreamGetStatus(int32 channel)
{
	gCdStreamRequest.channel = channel;
	sceSifCallRpc(
		&gCdStreamClient, CDSTREAM_GETSTATUS, 0, &gCdStreamRequest, 4 * sizeof(void *), &gCdStreamResult, 16, nil, nil);
	SetDiscError(gCdStreamResult.error);
	return gCdStreamResult.value;
}

int32
CdStreamGetLastPosn()
{
	sceSifCallRpc(&gCdStreamClient, CDSTREAM_GETLASTPOSN, 0, nil, 0, &gCdStreamResult, 16, nil, nil);
	SetDiscError(gCdStreamResult.error);
	return gCdStreamResult.value;
}

int32
CdStreamGetError()
{
	sceSifCallRpc(&gCdStreamClient, CDSTREAM_GETERROR, 0, nil, 0, &gCdStreamResult, 16, nil, nil);
	return gCdStreamResult.value;
}

void CdStreamUpdate(); // 0x1F4B58, in Main.cpp

extern "C" int32
CdStreamSync(int32 channel)
{
	gCdStreamRequest.channel = channel;
	sceSifCallRpc(
		&gCdStreamClient, CDSTREAM_SYNC, 0, &gCdStreamRequest, 4 * sizeof(void *), &gCdStreamResult, 16, nil, nil);
	SetDiscError(gCdStreamResult.error);
	CdStreamUpdate();
	return gCdStreamResult.value;
}

bool
CdStreamAddImage(const char *name)
{
	strcpy(gCdImageNames[gNumImages], name);
	gNumImages++;
	return true;
}
