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
		char *message;
	} m_error;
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
// 3804c8, 382b08, 382b90, 382c78
void sceSifInitRpc(int mode);
int sceSifInitIopHeap();
void *sceSifAllocIopHeap(int size);
int sceSifFreeIopHeap(void *p);
unsigned int sceSifSetDma(sSifDma *dma, int num);
int sceSifDmaStat(unsigned int id); // 37da20, 37da00
	// 381cc8, 381f58, 382310, 3820d0
int sceOpen(const char *name, int mode, ...);
int sceClose(int fd);
int sceRead(int fd, void *buffer, int size);
int sceLseek(int fd, int offset, int whence);
// 366038, 366340, 366318, 365758
int sceCdDiskReady(int mode);
int sceCdStatus();
int sceCdGetDiskType();
void *sceCdSearchFile(sCdFile *file, const char *name);
// 366598, 3665c8, 366610, 366648
int sceCdStInit(uint32 num, uint32 banks, uint32 iopBuffer);
int sceCdStStart(uint32 lsn, sCdMode *mode);
int sceCdStStop();
int sceCdStRead(uint32 num, uint32 *buffer, uint32 mode, uint32 *error);
int sceSdRemoteInit();
int sceSdRemote(int wait, int function, ...); // 3734a8, 373568
	// 35e820, 35e948, 35f0b0, 35e8c0
void sceGsResetPath();
void sceGsResetGraph(short mode, short interlace, short out, short ffmode);
int sceGsSyncV(int mode);
int sceGsSyncPath(int mode, unsigned short timeout);
// 35edb8, 35f050
void sceGsSetDefDBuff(sGsDoubleBuffer *db, short psm, short w, short h, short ztest, short zpsm, short clear);
int sceGsSwapDBuff(sGsDoubleBuffer *db, int id);
// 35eae8, 35ecd0, 35f148
int sceGsSetDefDrawEnv(sGsDrawEnv *env, short psm, short w, short h, short ztest, short zpsm);
int sceGsPutDrawEnv(sGifTag *tag);
int sceGsSetHalfOffset(sGsDrawEnv *env, short x, short y, short half);
// 35f988, 35f960, 35fc48
int sceDmaReset(int mode);
sDmaChannel *sceDmaGetChan(int id);
void sceDmaSend(sDmaChannel *channel, void *tag);
// 35fd70, 35fd80, 35fd90, 35fde8, 35fef8
void sceGifPkInit(sGifPacket *p, void *buffer);
void sceGifPkReset(sGifPacket *p);
void sceGifPkTerminate(sGifPacket *p);
void sceGifPkCnt(sGifPacket *p, unsigned int, unsigned int, unsigned int);
void sceGifPkEnd(sGifPacket *p, unsigned int, unsigned int, unsigned int);
// 35fe60, 35ff70
void sceGifPkRef(sGifPacket *p, void *data, unsigned int size, unsigned int, unsigned int, unsigned int);
void *sceGifPkReserve(sGifPacket *p, int numWords);
// 35ff88, 35ffa0, 360048
void sceGifPkOpenGifTag(sGifPacket *p, uint128 tag);
void sceGifPkCloseGifTag(sGifPacket *p);
void sceGifPkAddGsAD(sGifPacket *p, unsigned int reg, uint64 value);
// 36a0a0, 3695f8, 36a150, 36a1b0
int sceMpegInit();
int sceMpegCreate(sMpeg *mp, uint8 *work, int size);
int sceMpegDelete(sMpeg *mp);
void sceMpegReset(sMpeg *mp);
// 36a258, 36e3a0
tMpegCallback sceMpegAddCallback(sMpeg *mp, int type, tMpegCallback func, void *data);
tMpegCallback sceMpegAddStrCallback(sMpeg *mp, int type, int channel, tMpegCallback func, void *data);
// 36a160, 36a230, 36a240, 36dfc0
int sceMpegGetPicture(sMpeg *mp, void *image, int numBlocks);
int sceMpegIsEnd(sMpeg *mp);
int sceMpegIsRefBuffEmpty(sMpeg *mp);
int sceMpegDemuxPssRing(sMpeg *mp, uint8 *data, int size, uint8 *ring, int ringSize);
// 37d460, 37d470, 37e378, 37d4b0, 37d510, 37e2b0
int CreateThread(sThreadParam *param);
int DeleteThread(int id);
int StartThread(int id, void *arg);
int TerminateThread(int id);
int RotateThreadReadyQueue(int priority);
int DelayThread(uint32 usec);
// 37d660, 37d670, 37d680, 37d6a0
int CreateSema(sSemaParam *param);
int DeleteSema(int id);
int SignalSema(int id);
int WaitSema(int id);
// 37d340, 37d360, 37df10, 37dea8
int AddIntcHandler(int cause, int (*handler)(int), int next);
int RemoveIntcHandler(int cause, int id);
int EnableIntc(int cause);
int DisableIntc(int cause);
// 37d370, 37d390, 37dfe0, 37df78
int AddDmacHandler(int channel, int (*handler)(int), int next);
int RemoveDmacHandler(int channel, int id);
int EnableDmac(int channel);
int DisableDmac(int channel);
int DIntr();
int EIntr();
void FlushCache(int mode); // 383440, 383490, 37d8e0
extern char _gp; // 3d6ef0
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
int32 StrFileOpen(sStrFile *file, char *name); // 145268
int32 StrFileClose(sStrFile *file); // 145560
int32 StrFileRead(sStrFile *file, void *buffer, int32 size); // 1455b0

// ---- ReadBuffer.cpp: ring buffer for the file
#define READ_BUFFER_SIZE 0x50000
struct sReadBuffer {
	uint8 m_data[READ_BUFFER_SIZE];
	int32 m_put, m_count, m_size;
};
void ReadBufferCreate(sReadBuffer *b); // 23e650
void ReadBufferDelete(sReadBuffer *b); // 23e668
int32 ReadBufferBeginPut(sReadBuffer *b, uint8 **data); // 23e670
int32 ReadBufferEndPut(sReadBuffer *b, int32 size); // 23e6a0
int32 ReadBufferBeginGet(sReadBuffer *b, uint8 **data); // 23e6e8
int32 ReadBufferEndGet(sReadBuffer *b, int32 size); // 23e730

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
// 224358
int32 ViBufferCreate(sViBuffer *f, uint8 *data, sDmaTag *tags, int32 num, sTimeStamp *timeStamps, int32 numTimeStamps);
int32 ViBufferReset(sViBuffer *f); // 2243d0
void ViBufferBeginPut(sViBuffer *f, uint8 **data1, int32 *size1, uint8 **data2, int32 *size2); // 224530
void ViBufferEndPut(sViBuffer *f, int32 size); // 224628
int32 ViBufferAddDma(sViBuffer *f); // 224680
int32 ViBufferStopDma(sViBuffer *f); // 224880
int32 ViBufferRestartDma(sViBuffer *f); // 224990
int32 ViBufferDelete(sViBuffer *f); // 224cc0
int32 ViBufferCount(sViBuffer *f); // 224d18
void ViBufferFlush(sViBuffer *f); // 224d68
int32 ViBufferModifyTimeStamps(sViBuffer *f, sTimeStamp *ts); // 224dc0
int32 ViBufferPutTimeStamp(sViBuffer *f, sTimeStamp *ts); // 224f20
int32 ViBufferGetTimeStamp(sViBuffer *f, sTimeStamp *ts); // 225030

// ---- VideoDecoder.cpp
enum { VD_STATE_NORMAL, VD_STATE_ABORT, VD_STATE_FLUSH, VD_STATE_END };
struct sVideoDecoder { // 0xB0
	sMpeg m_mpeg;
	sViBuffer m_buffer; // 0x48
	uint32 m_state;  // 0xA8
};
// 2b68e8
int32 VideoDecoderCreate(sVideoDecoder *vd, uint8 *work, int32 workSize, uint8 *data, sDmaTag *tags, int32 num,
	sTimeStamp *timeStamps, int32 numTimeStamps);
int32 VideoDecoderSetStream(sVideoDecoder *vd, int32 type, int32 channel, tMpegCallback func, void *data); // 2b69f0
void VideoDecoderBeginPut(sVideoDecoder *vd, uint8 **data1, int32 *size1, uint8 **data2, int32 *size2); // 2b6a10
void VideoDecoderEndPut(sVideoDecoder *vd, int32 size); // 2b6a30
void VideoDecoderReset(sVideoDecoder *vd); // 2b6a50
int32 VideoDecoderDelete(sVideoDecoder *vd); // 2b6a58
uint32 VideoDecoderGetState(sVideoDecoder *vd); // 2b6a98
uint32 VideoDecoderSetState(sVideoDecoder *vd, uint32 state); // 2b6aa0, returns the old one
int32 VideoDecoderPutTimeStamp(sVideoDecoder *vd, int64 pts, int64 dts, uint8 *data, int32 size); // 2b6ab0
int32 VideoDecoderInputCount(sVideoDecoder *vd); // 2b6af8
int32 VideoDecoderFlush(sVideoDecoder *vd); // 2b6b20
int32 VideoDecoderIsFlushed(sVideoDecoder *vd); // 2b6bf8
void VideoDecoderMain(void *vd); // 2b6c40, the thread
int32 DecodeVideo(sVideoDecoder *vd); // 2b6cd0
int32 MpegNoData(sMpeg *mp, sMpegCallbackData *data, void *arg); // 2b6ef0
int32 MpegStopDma(sMpeg *mp, sMpegCallbackData *data, void *arg); // 2b6f28
int32 MpegRestartDma(sMpeg *mp, sMpegCallbackData *data, void *arg); // 2b6f58
int32 MpegTimeStamp(sMpeg *mp, sMpegCallbackData *data, void *arg); // 2b6f88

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
void VoBufferCreate(sVoBuffer *f, sPicture *pictures, sPictureTags *tags, int32 num); // 22ece0
void VoBufferDelete(sVoBuffer *f); // 22ed28
void VoBufferReset(sVoBuffer *f); // 22ed30
bool VoBufferIsFull(sVoBuffer *f); // 22ed40
void VoBufferIncCount(sVoBuffer *f); // 22ed58
sPicture *VoBufferGetPicture(sVoBuffer *f); // 22edd0
bool VoBufferIsEmpty(sVoBuffer *f); // 22ee18
sPictureTags *VoBufferGetTags(sVoBuffer *f); // 22ee28
void VoBufferDecCount(sVoBuffer *f); // 22ee90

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
int32 AudioDecoderCreate(sAudioDecoder *ad, uint8 *data, int32 size, int32 iopSize); // 1d0a40
int32 AudioDecoderDelete(sAudioDecoder *ad); // 1d0b30
void AudioDecoderPause(sAudioDecoder *ad); // 1d0b70
void AudioDecoderResume(sAudioDecoder *ad); // 1d0bf8
void AudioDecoderStart(sAudioDecoder *ad); // 1d0c68
void AudioDecoderReset(sAudioDecoder *ad); // 1d0c88
void AudioDecoderBeginPut(sAudioDecoder *ad, uint8 **data1, int32 *size1, uint8 **data2, int32 *size2); // 1d0cd0
void AudioDecoderEndPut(sAudioDecoder *ad, int32 size); // 1d0d80
bool AudioDecoderIsPreset(sAudioDecoder *ad); // 1d0ea0
int32 AudioDecoderSendToIop(sAudioDecoder *ad); // 1d0eb8
void SetInputVolume(uint32 volume); // 1d12d8
void SetMasterVolume(uint32 volume); // 1d1340

// ---- MovieCallbacks.cpp: the library gives the parts of the stream
int32 VideoCallback(sMpeg *mp, sMpegCallbackData *data, void *arg); // 207168
int32 AudioCallback(sMpeg *mp, sMpegCallbackData *data, void *arg); // 2072a0

// ---- MovieDisplay.cpp
void ClearScreen(int32 r, int32 g, int32 b, int32 width, int32 height); // 1fc2c0
void MakePictureTags(uint8 *tags, uint8 *pixels, int32 field, int32 width, int32 height); // 1fc588
int32 MovieVBlankHandler(int32 cause); // 1fc908
int32 PictureSentHandler(int32 channel); // 1fcb18
void StartDisplay(int32 field); // 1fcb68
void EndDisplay(); // 1fcbc8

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
void CreateMovieMemory(); // 1cc410
void DeleteMovieMemory(); // 1cc4a0

// ---- MoviePlayer.cpp
void MoviePlayerOpen(); // 359f40
void MoviePlayerClose(); // 35a000
void PlayMovie(const char *name, int32 bCanSkip, int32 skipAfter); // 35a020
void unk_35A0C0(); // empty
int32 PlayStream(sVideoDecoder *vd, sReadBuffer *buffer, sStrFile *file, int32 bCanSkip, int32 skipAfter); // 35a0c8
void SwitchThread(); // 35a3d8
bool IsAudioReady(); // 35a3f8
void WaitForDisc(); // 35a440
void InitMovie(char *name); // 35a4d8
void ShutdownMovie(); // 35a7e8
void IdleThread(void *); // 35a910
void MovieError(const char *text); // 35a930, does nothing
void FeedAudio(); // 35a958
