// What the game uses of the memory card library, the clock of the console and the configuration library (Sony SDK,
// names from there)
#pragma once
#include "types.h"
enum { sceMcTypeNoCard = 0, sceMcTypePS1 = 1, sceMcTypePS2 = 2 };
enum {
	sceMcResSucceed = 0,
	sceMcResChangedCard = -1,
	sceMcResNoFormat = -2,
	sceMcResFullDevice = -3,
	sceMcResNoEntry = -4,
	sceMcResDeniedPermit = -5,
	sceMcResNotEmpty = -6,
	sceMcResUpLimitHandle = -7,
	sceMcResFailReplace = -8
};
enum {
	sceMcFuncNoCardInfo = 1,
	sceMcFuncNoOpen,
	sceMcFuncNoClose,
	sceMcFuncNoSeek,
	sceMcFuncNoRead,
	sceMcFuncNoWrite,
	sceMcFuncNoFlush = 10,
	sceMcFuncNoMkdir,
	sceMcFuncNoChDir,
	sceMcFuncNoGetDir,
	sceMcFuncNoFileInfo,
	sceMcFuncNoDelete,
	sceMcFuncNoFormat,
	sceMcFuncNoUnformat,
	sceMcFuncNoEntSpace
};
enum { sceMcFileAttrClosed = 0x80 };
enum { SCE_RDONLY = 1, SCE_RDWR = 3, SCE_CREAT = 0x200 };
struct sceMcStDateTime {
	uint8 Resv2, Sec, Min, Hour, Day, Month;
	uint16 Year;
};
struct sceMcTblGetDir { // 0x40
	sceMcStDateTime _Create, _Modify; // 0x0
	uint32 FileSizeByte; // 0x10
	uint16 AttrFile; // 0x14
	uint16 Reserve1;
	uint32 Reserve2, PdaAplNo;
	uint8 EntryName[32]; // 0x20
} __attribute__((aligned(64)));
typedef int32 sceVu0IVECTOR[4] __attribute__((aligned(16)));
typedef float sceVu0FVECTOR[4] __attribute__((aligned(16)));
struct sceMcIconSys { // 0x3C4
	char Head[4];
	uint16 Reserv1, OffsLF;
	uint32 Reserv2, TransRate;
	int32 BgColor[4][4]; // 0x10
	float LightDir[3][4], LightColor[3][4], Ambient[4]; // 0x50
	char TitleName[68]; // 0xC0
	char FnameView[64], FnameCopy[64], FnameDel[64]; // 0x104
	uint8 Reserve3[512];
};
struct sceCdCLOCK {
	uint8 stat, second, minute, hour, pad, day, month, year;
}; // binary coded decimal
extern "C" {
int sceMcInit();
int sceMcOpen(int port, int slot, const char *name, int mode);
int sceMcMkdir(int port, int slot, const char *name);
int sceMcClose(int fd);
int sceMcRead(int fd, void *buf, int size);
int sceMcWrite(int fd, const void *buf, int size);
int sceMcSync(int mode, int *cmd, int *result);
int sceMcGetInfo(int port, int slot, int *type, int *free, int *format);
int sceMcGetDir(int port, int slot, const char *name, unsigned int mode, int maxent, sceMcTblGetDir *table);
int sceMcChdir(int port, int slot, const char *path, char *pwd);
int sceMcFormat(int port, int slot);
int sceMcDelete(int port, int slot, const char *name);
int sceMcFlush(int fd);
int sceMcSetFileInfo(int port, int slot, const char *name, const char *info, unsigned int valid);
int sceMcGetEntSpace(int port, int slot, const char *path);
int sceCdReadClock(sceCdCLOCK *clock);
void sceScfGetLocalTimefromRTC(sceCdCLOCK *clock);
}
