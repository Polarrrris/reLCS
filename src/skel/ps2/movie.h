// The player for the films (PSS files). It is built like the usual streaming example for the library libmpeg of the
// PS2: one thread decodes the video, the first one reads the file, sorts the stream and feeds the sound. Names ours
#pragma once
#include "types.h"

// ---- what is used of the libraries of the console
struct sGifTag {
	uint64 NLOOP : 15, EOP : 1, pad16 : 16, id : 14, PRE : 1, PRIM : 11, FLG : 2, NREG : 4;
	uint64 REGS0 : 4, REGS1 : 4, REGS2 : 4, REGS3 : 4, REGS4 : 4, REGS5 : 4, REGS6 : 4, REGS7 : 4, REGS8 : 4, REGS9 : 4,
		REGS10 : 4, REGS11 : 4, REGS12 : 4, REGS13 : 4, REGS14 : 4, REGS15 : 4;
};
struct sGsDispEnv {
	uint64 pmode, smode2, dispfb, display, bgcolor;
}; // 0x28
// 0x80
struct sGsDrawEnv {
	uint64 frame, frameAddr, zbuf, zbufAddr, xyoffset, xyoffsetAddr, scissor, scissorAddr, prmodecont, prmodecontAddr,
		colclamp, colclampAddr, dthe, dtheAddr, test, testAddr;
};
struct sGsClear {
	uint64 v[12];
}; // 0x60
// 0x230
struct sGsDoubleBuffer {
	sGsDispEnv disp[2];
	sGifTag giftag0;
	sGsDrawEnv draw0;
	sGsClear clear0;
	sGifTag giftag1;
	sGsDrawEnv draw1;
	sGsClear clear1;
} __attribute__((aligned(16)));
struct sGifPacket {
	uint128 *current, *base, *dmaTag, *gifTag;
};
struct sDmaChannel;
struct sSemaParam {
	int currentCount, maxCount, initCount, numWaitThreads;
	unsigned int attr, option;
};
// 0x24
struct sThreadParam {
	int status;
	void (*entry)(void *);
	void *stack;
	int stackSize;
	void *gpReg;
	int initPriority, currentPriority;
	unsigned int attr, option;
};
struct sSifDma {
	void *src, *dest;
	unsigned int size, mode;
};
struct sCdMode {
	uint8 tryCount, spindleControl, dataPattern, pad;
};
struct sCdFile {
	uint32 lsn, size;
	char name[16];
	uint8 date[8];
	uint32 flag;
}; // 0x24
// 0x48
struct sMpeg {
	int width, height, frameCount;
	int64 pts, dts;
	uint64 flags;
	int64 pts2nd, dts2nd;
	uint64 flags2nd;
	void *sys;
};
union sMpegCallbackData {
	int type;
	struct {
		int type;
		uint8 *header, *data;
		uint32 length;
		int64 pts, dts;
	} str;
	struct {
		int type;
		int64 pts, dts;
	} ts;
};
typedef int (*tMpegCallback)(sMpeg *, sMpegCallbackData *, void *);
extern "C" {
// 46a530, 46cb70, 46cbf8, 46cce0
void sceSifInitRpc(int mode);
int sceSifInitIopHeap();
void *sceSifAllocIopHeap(int size);
int sceSifFreeIopHeap(void *p);
unsigned int sceSifSetDma(sSifDma *dma, int num);
int sceSifDmaStat(unsigned int id); // 467a60, 467a40
	// 46bd30, 46bfc0, 46c378, 46c138
int sceOpen(const char *name, int mode, ...);
int sceClose(int fd);
int sceRead(int fd, void *buffer, int size);
int sceLseek(int fd, int offset, int whence);
// 44ed60, 44f068, 44f040, 44e480
int sceCdDiskReady(int mode);
int sceCdStatus();
int sceCdGetDiskType();
void *sceCdSearchFile(sCdFile *file, const char *name);
// 44f2c0, 44f2f0, 44f338, 44f370
int sceCdStInit(uint32 num, uint32 banks, uint32 iopBuffer);
int sceCdStStart(uint32 lsn, sCdMode *mode);
int sceCdStStop();
int sceCdStRead(uint32 num, uint32 *buffer, uint32 mode, uint32 *error);
int sceSdRemoteInit();
int sceSdRemote(int wait, int function, ...); // 45c1d8, 45c298
	// 447548, 447670, 447dd8, 4475e8
void sceGsResetPath();
void sceGsResetGraph(short mode, short interlace, short out, short ffmode);
int sceGsSyncV(int mode);
int sceGsSyncPath(int mode, unsigned short timeout);
// 447ae0, 447d78
void sceGsSetDefDBuff(sGsDoubleBuffer *db, short psm, short w, short h, short ztest, short zpsm, short clear);
int sceGsSwapDBuff(sGsDoubleBuffer *db, int id);
// 447810, 4479f8, 447e70
int sceGsSetDefDrawEnv(sGsDrawEnv *env, short psm, short w, short h, short ztest, short zpsm);
int sceGsPutDrawEnv(sGifTag *tag);
int sceGsSetHalfOffset(sGsDrawEnv *env, short x, short y, short half);
// 4486b0, 448688, 448970
int sceDmaReset(int mode);
sDmaChannel *sceDmaGetChan(int id);
void sceDmaSend(sDmaChannel *channel, void *tag);
// 448a98, 448aa8, 448ab8, 448b10, 448c20
void sceGifPkInit(sGifPacket *p, void *buffer);
void sceGifPkReset(sGifPacket *p);
void sceGifPkTerminate(sGifPacket *p);
void sceGifPkCnt(sGifPacket *p, unsigned int, unsigned int, unsigned int);
void sceGifPkEnd(sGifPacket *p, unsigned int, unsigned int, unsigned int);
// 448b88, 448c98
void sceGifPkRef(sGifPacket *p, void *data, unsigned int size, unsigned int, unsigned int, unsigned int);
void *sceGifPkReserve(sGifPacket *p, int numWords);
// 448cb0, 448cc8, 448d70
void sceGifPkOpenGifTag(sGifPacket *p, uint128 tag);
void sceGifPkCloseGifTag(sGifPacket *p);
void sceGifPkAddGsAD(sGifPacket *p, unsigned int reg, uint64 value);
// 452dc8, 452320, 452e78, 452ed8
int sceMpegInit();
int sceMpegCreate(sMpeg *mp, uint8 *work, int size);
int sceMpegDelete(sMpeg *mp);
void sceMpegReset(sMpeg *mp);
// 452f80, 4570c8
tMpegCallback sceMpegAddCallback(sMpeg *mp, int type, tMpegCallback func, void *data);
tMpegCallback sceMpegAddStrCallback(sMpeg *mp, int type, int channel, tMpegCallback func, void *data);
// 452e88, 452f58, 452f68, 456ce8
int sceMpegGetPicture(sMpeg *mp, void *image, int numBlocks);
int sceMpegIsEnd(sMpeg *mp);
int sceMpegIsRefBuffEmpty(sMpeg *mp);
int sceMpegDemuxPssRing(sMpeg *mp, uint8 *data, int size, uint8 *ring, int ringSize);
// 4674a0, 4674b0, 4683e0, 4674f0, 467550, 468318
int CreateThread(sThreadParam *param);
int DeleteThread(int id);
int StartThread(int id, void *arg);
int TerminateThread(int id);
int RotateThreadReadyQueue(int priority);
int DelayThread(uint32 usec);
// 4676a0, 4676b0, 4676c0, 4676e0
int CreateSema(sSemaParam *param);
int DeleteSema(int id);
int SignalSema(int id);
int WaitSema(int id);
// 467380, 4673a0, 467f78, 467f10
int AddIntcHandler(int cause, int (*handler)(int), int next);
int RemoveIntcHandler(int cause, int id);
int EnableIntc(int cause);
int DisableIntc(int cause);
// 4673b0, 4673d0, 468048, 467fe0
int AddDmacHandler(int channel, int (*handler)(int), int next);
int RemoveDmacHandler(int channel, int id);
int EnableDmac(int channel);
int DisableDmac(int channel);
int DIntr();
int EIntr();
void FlushCache(int mode); // 46d4a8, 46d4f8, 467920
extern char _gp; // 4d50f0
}
inline void
ExitHandler()
{
	SYNC();
	ENABLE_INTERRUPTS();
} // at the end of every interrupt handler
#define MIN(x, y) ((x) > (y) ? (y) : (x))
#define PHYSICAL(p) ((uint32)(p) & 0x0FFFFFFF)
#define UNCACHED(p) (((uint32)(p) & 0x0FFFFFFF) | 0x20000000)

// ---- StrFile.cpp: the file, from the disc or from the host
struct sStrFile { // 0x34
	int32 m_bOnDisc;
	int32 m_size;
	sCdFile m_file; // 0x8
	void *m_iopBuffer; // 0x2C
	int32 m_handle; // 0x30
};
int32 StrFileOpen(sStrFile *file, char *name); // 1e78f0
int32 StrFileClose(sStrFile *file); // 1e7b70
int32 StrFileRead(sStrFile *file, void *buffer, int32 size); // 1e7bc0

// ---- ReadBuffer.cpp: ring buffer for the file
#define READ_BUFFER_SIZE 0x50000
struct sReadBuffer {
	uint8 m_data[READ_BUFFER_SIZE];
	int32 m_put, m_count, m_size;
};
void ReadBufferCreate(sReadBuffer *b); // 365bd0
void ReadBufferDelete(sReadBuffer *b); // 365be8
int32 ReadBufferBeginPut(sReadBuffer *b, uint8 **data); // 365bf0
int32 ReadBufferEndPut(sReadBuffer *b, int32 size); // 365c20
int32 ReadBufferBeginGet(sReadBuffer *b, uint8 **data); // 365c68
int32 ReadBufferEndGet(sReadBuffer *b, int32 size); // 365cb0

// ---- ViBuffer.cpp: the video stream on its way to the IPU, a ring of pieces with a DMA tag for each
#define VI_PIECE_SIZE 2048
#define TS_NONE ((int64) - 1)
struct sTimeStamp {
	int64 pts, dts;
	int32 pos, len;
}; // 0x18
struct sDmaTag {
	uint64 value, pad;
};
struct sIpuState {
	uint32 d4madr, d4tadr, d4qwc, d4chcr, d3madr, d3qwc, d3chcr, ipubp, ipuctrl;
};
struct sViBuffer { // 0x60
	uint8 *m_data;
	sDmaTag *m_tags;
	int32 m_num; // 0x8
	int32 m_dmaStart, m_dmaNum; // 0xC
	int32 m_readBytes; // 0x14
	int32 m_size;
	sIpuState m_state; // 0x1C
	int32 m_semaphore; // 0x40
	int32 m_bActive;
	int64 m_totalBytes; // 0x48
	sTimeStamp *m_timeStamps; // 0x50
	int32 m_numTimeStamps, m_countTimeStamps, m_putTimeStamp;
};
// 2738c0
int32 ViBufferCreate(sViBuffer *f, uint8 *data, sDmaTag *tags, int32 num, sTimeStamp *timeStamps, int32 numTimeStamps);
int32 ViBufferReset(sViBuffer *f); // 273938
void ViBufferBeginPut(sViBuffer *f, uint8 **data1, int32 *size1, uint8 **data2, int32 *size2); // 273a98
void ViBufferEndPut(sViBuffer *f, int32 size); // 273b90
int32 ViBufferAddDma(sViBuffer *f); // 273be8
int32 ViBufferStopDma(sViBuffer *f); // 273de8
int32 ViBufferRestartDma(sViBuffer *f); // 273ef8
int32 ViBufferDelete(sViBuffer *f); // 274228
int32 ViBufferCount(sViBuffer *f); // 274280
void ViBufferFlush(sViBuffer *f); // 2742d0
int32 ViBufferModifyTimeStamps(sViBuffer *f, sTimeStamp *ts); // 274328
int32 ViBufferPutTimeStamp(sViBuffer *f, sTimeStamp *ts); // 274488
int32 ViBufferGetTimeStamp(sViBuffer *f, sTimeStamp *ts); // 274598

// ---- VideoDecoder.cpp
enum { VD_STATE_NORMAL, VD_STATE_ABORT, VD_STATE_FLUSH, VD_STATE_END };
struct sVideoDecoder { // 0xB0
	sMpeg m_mpeg;
	sViBuffer m_buffer; // 0x48
	uint32 m_state;  // 0xA8
};
// 31a398
int32 VideoDecoderCreate(sVideoDecoder *vd, uint8 *work, int32 workSize, uint8 *data, sDmaTag *tags, int32 num,
	sTimeStamp *timeStamps, int32 numTimeStamps);
int32 VideoDecoderSetStream(sVideoDecoder *vd, int32 type, int32 channel, tMpegCallback func, void *data); // 31a4a0
void VideoDecoderBeginPut(sVideoDecoder *vd, uint8 **data1, int32 *size1, uint8 **data2, int32 *size2); // 31a4c0
void VideoDecoderEndPut(sVideoDecoder *vd, int32 size); // 31a4e0
void VideoDecoderReset(sVideoDecoder *vd); // 31a500
int32 VideoDecoderDelete(sVideoDecoder *vd); // 31a508
uint32 VideoDecoderGetState(sVideoDecoder *vd); // 31a548
uint32 VideoDecoderSetState(sVideoDecoder *vd, uint32 state); // 31a550, returns the old one
int32 VideoDecoderPutTimeStamp(sVideoDecoder *vd, int64 pts, int64 dts, uint8 *data, int32 size); // 31a560
int32 VideoDecoderInputCount(sVideoDecoder *vd); // 31a5a8
int32 VideoDecoderFlush(sVideoDecoder *vd); // 31a5d0
int32 VideoDecoderIsFlushed(sVideoDecoder *vd); // 31a6a8
void VideoDecoderMain(void *vd); // 31a6f0, the thread
int32 DecodeVideo(sVideoDecoder *vd); // 31a780
int32 MpegNoData(sMpeg *mp, sMpegCallbackData *data, void *arg); // 31a988
int32 MpegStopDma(sMpeg *mp, sMpegCallbackData *data, void *arg); // 31a9c0
int32 MpegRestartDma(sMpeg *mp, sMpegCallbackData *data, void *arg); // 31a9f0
int32 MpegTimeStamp(sMpeg *mp, sMpegCallbackData *data, void *arg); // 31aa20

// ---- VoBuffer.cpp: the decoded pictures
#define MAX_PICTURE_WIDTH 720
#define MAX_PICTURE_HEIGHT 576
#define NUM_PICTURES 2
#define MAX_BLOCKS ((MAX_PICTURE_WIDTH / 16) * (MAX_PICTURE_HEIGHT / 16))
struct sPicture {
	uint8 m_pixels[MAX_PICTURE_WIDTH * MAX_PICTURE_HEIGHT * 4];
}; // 0x195000
enum { PICTURE_EMPTY, PICTURE_HALF, PICTURE_FULL };
// 0x4CE40
struct sPictureTags {
	int32 m_status;
	int32 pad[15];
	uint8 m_tags[2][(120 + 6 * MAX_BLOCKS) * 16];
} __attribute__((aligned(64)));
struct sVoBuffer { // 0x14
	sPicture *m_pictures;
	sPictureTags *m_tags;
	volatile int32 m_put, m_count; // 0x8
	int32 m_num;
};
void VoBufferCreate(sVoBuffer *f, sPicture *pictures, sPictureTags *tags, int32 num); // 288c80
void VoBufferDelete(sVoBuffer *f); // 288cc8
void VoBufferReset(sVoBuffer *f); // 288cd0
bool VoBufferIsFull(sVoBuffer *f); // 288ce0
void VoBufferIncCount(sVoBuffer *f); // 288cf8
sPicture *VoBufferGetPicture(sVoBuffer *f); // 288d70
bool VoBufferIsEmpty(sVoBuffer *f); // 288db8
sPictureTags *VoBufferGetTags(sVoBuffer *f); // 288dc8
void VoBufferDecCount(sVoBuffer *f); // 288e30

// ---- AudioDecoder.cpp: the sound is not compressed; it goes through a ring to the IOP
enum { AD_STATE_INIT, AD_STATE_PRESET, AD_STATE_PLAY, AD_STATE_PAUSE };
// 0x20
struct sSpuHeader {
	char m_id[4];
	int32 m_size, m_type, m_rate, m_numChannels, m_interSize, m_loopStart, m_loopEnd;
};
struct sSpuBody {
	char m_id[4];
	int32 m_size;
}; // 0x8
struct sAudioDecoder { // 0x5C
	int32 m_state;
	sSpuHeader m_header; // 0x4
	sSpuBody m_body; // 0x24
	int32 m_headerCount; // 0x2C
	uint8 *m_data;  // 0x30
	int32 m_put, m_count, m_size, m_totalBytes; // 0x34
	int32 m_iopBuffer, m_iopBufferSize; // 0x44
	int32 m_iopLastPos, m_iopPausePos, m_totalBytesSent; // 0x4C
	int32 m_iopZero; // 0x58
};
int32 AudioDecoderCreate(sAudioDecoder *ad, uint8 *data, int32 size, int32 iopSize); // 1ec578
int32 AudioDecoderDelete(sAudioDecoder *ad); // 1ec628
void AudioDecoderPause(sAudioDecoder *ad); // 1ec668
void AudioDecoderResume(sAudioDecoder *ad); // 1ec6f0
void AudioDecoderStart(sAudioDecoder *ad); // 1ec760
void AudioDecoderReset(sAudioDecoder *ad); // 1ec780
void AudioDecoderBeginPut(sAudioDecoder *ad, uint8 **data1, int32 *size1, uint8 **data2, int32 *size2); // 1ec7c8
void AudioDecoderEndPut(sAudioDecoder *ad, int32 size); // 1ec878
bool AudioDecoderIsPreset(sAudioDecoder *ad); // 1ec8f8
int32 AudioDecoderSendToIop(sAudioDecoder *ad); // 1ec910
void SetInputVolume(uint32 volume); // 1ecd30
void SetMasterVolume(uint32 volume); // 1ecd98

// ---- MovieCallbacks.cpp: the library gives the parts of the stream
int32 VideoCallback(sMpeg *mp, sMpegCallbackData *data, void *arg); // 174c88
int32 AudioCallback(sMpeg *mp, sMpegCallbackData *data, void *arg); // 174dc8

// ---- MovieDisplay.cpp
void ClearScreen(int32 r, int32 g, int32 b, int32 width, int32 height); // 3e2ce8
void MakePictureTags(uint8 *tags, uint8 *pixels, int32 field, int32 width, int32 height); // 3e2f98
int32 MovieVBlankHandler(int32 cause); // 3e3318
int32 PictureSentHandler(int32 channel); // 3e3518
void StartDisplay(int32 field); // 3e3570
void EndDisplay(); // 3e35d8

// ---- MovieMemory.cpp: everything the player needs, allocated for the time of the film
struct sMovie { // 0x673300
	uint8 m_silence[2048];
	volatile int32 m_bDisplay; // 0x800
	volatile int32 m_numFrames;
	volatile int32 m_bPictureSent; // 0x808
	volatile int32 m_field;
	int32 m_gsState; // 0x810
	sPicture m_pictures[NUM_PICTURES] __attribute__((aligned(64))); // 0x840
	sPictureTags m_pictureTags[NUM_PICTURES]; // 0x32A840
	sDmaTag m_viTags[256 + 1] __attribute__((aligned(64))); // 0x3C44C0
	uint8 m_mpegWork[0x1CA200] __attribute__((aligned(64))); // 0x3C5500
	uint8 m_idleStack[2048] __attribute__((aligned(16))); // 0x58F700
	sReadBuffer m_readBuffer __attribute__((aligned(64))); // 0x58FF00
	uint8 m_audioData[0xC000] __attribute__((aligned(64))); // 0x5DFF40
	uint8 m_viData[256 * VI_PIECE_SIZE] __attribute__((aligned(64))); // 0x5EBF40
	uint8 m_videoStack[0x4000] __attribute__((aligned(16))); // 0x66BF40
	sTimeStamp m_timeStamps[512]; // 0x66FF40
	int32 m_videoThread, m_idleThread; // 0x672F40
	sStrFile m_file; // 0x672F48
	sVideoDecoder m_video; // 0x672F80
	int32 m_dmaHandler, m_vblankHandler; // 0x673030
	sAudioDecoder m_audio; // 0x673038
	sVoBuffer m_voBuffer; // 0x673094
	int32 m_numLateFrames; // 0x6730A8
	int32 m_bSound;  // 0x6730AC
	int32 unk_6730B0;
	int32 unk_6730B4;
	sGsDoubleBuffer m_buffers; // 0x6730C0
	int32 m_bDiscReady; // 0x6732F0
} __attribute__((aligned(64)));
extern sMovie *gMovie; // 0x3D4CD0
void CreateMovieMemory(); // 1e37c0
void DeleteMovieMemory(); // 1e3860

// ---- MoviePlayer.cpp
void MoviePlayerOpen(); // 40d7d8
void MoviePlayerClose(); // 40d898
void PlayMovie(const char *name, int32 bCanSkip, int32 skipAfter); // 40d8b8
void unk_35A0C0(); // empty
int32 PlayStream(sVideoDecoder *vd, sReadBuffer *buffer, sStrFile *file, int32 bCanSkip, int32 skipAfter); // 40d930
void SwitchThread(); // 40dc30
bool IsAudioReady(); // 40dc50
void WaitForDisc(); // 40dc98
void InitMovie(char *name); // 40dd30
void ShutdownMovie(); // 40e008
void IdleThread(void *); // 40e110
void MovieError(const char *text); // 40e130, does nothing
void FeedAudio(); // 40e138
