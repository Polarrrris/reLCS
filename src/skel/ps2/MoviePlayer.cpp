// Film player: start, main loop and end (0x40d7d8-0x40e168). Names ours
#include "movie.h"
#include "pad.h"

#define D_CTRL (*(volatile uint32 *)0x1000E000)
#define D_STAT (*(volatile uint32 *)0x1000E010)
#define READ_SIZE 0x10000

static int32 gNumMovies = 0; // 0x3D93C0

void
MoviePlayerOpen() // 0x40d7d8
{
	CreateMovieMemory();
	sceSifInitRpc(0);
	sceSifInitIopHeap();
	sceGsResetPath();
	sceDmaReset(1);
	sceGsResetGraph(0, 1, 2, 1);
	ClearScreen(0, 0, 0, 640, 480);
	sceGsSetDefDBuff(&gMovie->m_buffers, 0, 640, 240, 0, 0, 1);
	FlushCache(0);
	sceMpegInit();
	sceSdRemoteInit();
	sceSdRemote(1, 0x8000, 0);
}

void
MoviePlayerClose() // 0x40d898
{
	DeleteMovieMemory();
}

void
PlayMovie(const char *name, int32 bCanSkip, int32 skipAfter) // 0x40d8b8
{
	DebugPrintf("========================== decode MPEG2 ============= %d ===========\n", gNumMovies++);
	InitMovie((char *)name);
	PlayStream(&gMovie->m_video, &gMovie->m_readBuffer, &gMovie->m_file, bCanSkip, skipAfter);
	ShutdownMovie();
}

void
unk_35A0C0()
{
} // 0x40d928

int32
PlayStream(sVideoDecoder *vd, sReadBuffer *buffer, sStrFile *file, int32 bCanSkip, int32 skipAfter) // 0x40d930
{
	bool bStarted = false;
	int32 toPlay = file->m_size;
	int32 toRead = toPlay;
	int32 running = 1;
	int32 skipLimit = toPlay;
	if (skipAfter)
		skipLimit = skipAfter;
	skipLimit = toPlay - skipLimit;
	uint8 *put, *get;

	while (running == 1 && toPlay >= 5 && VideoDecoderGetState(vd) != VD_STATE_END) {
		CPad::UpdatePads();
		if (CPad::GetPad(0)->NewState.LeftShoulder1 && CPad::GetPad(0)->NewState.RightShoulder1 &&
			CPad::GetPad(0)->NewState.Cross && CPad::GetPad(0)->GetDPadDown())
			unk_35A0C0();
		if (!bCanSkip && toPlay < skipLimit)
			bCanSkip = true;
		if (bCanSkip) {
			if (CPad::GetPad(0)->GetCrossJustDown_()) {
				running = 0;
				SetInputVolume(0);
				SetMasterVolume(0);
				VideoDecoderSetState(vd, VD_STATE_ABORT);
			}
		}

		int32 space = ReadBufferBeginPut(buffer, &put);
		if (toRead > 0 && space >= READ_SIZE) {
			int32 n = StrFileRead(file, put, READ_SIZE);
			ReadBufferEndPut(buffer, n);
			toRead -= n;
		}
		SwitchThread();

		int32 count = ReadBufferBeginGet(buffer, &get);
		if (count > 0) {
			int32 n = sceMpegDemuxPssRing(&vd->m_mpeg, get, count, buffer->m_data, buffer->m_size);
			ReadBufferEndGet(buffer, n);
			toPlay -= n;
		}
		FeedAudio();
		if (!bStarted && VoBufferIsFull(&gMovie->m_voBuffer) && IsAudioReady()) {
			StartDisplay(1);
			if (gMovie->m_bSound)
				AudioDecoderStart(&gMovie->m_audio);
			bStarted = true;
		}
	}

	while (!VideoDecoderFlush(vd))
		SwitchThread();
	while (!VideoDecoderIsFlushed(vd) && VideoDecoderGetState(vd) != VD_STATE_END)
		SwitchThread();
	EndDisplay();
	if (gMovie->m_bSound)
		AudioDecoderReset(&gMovie->m_audio);
	return true;
}

void
SwitchThread() // 0x40dc30
{
	RotateThreadReadyQueue(1);
}

bool
IsAudioReady() // 0x40dc50
{
	return gMovie->m_bSound ? AudioDecoderIsPreset(&gMovie->m_audio) : true;
}

// Until there is a DVD in the drive again
void
WaitForDisc() // 0x40dc98
{
	for (;;) {
		int32 status = sceCdStatus();
		int32 ready = sceCdDiskReady(1);
		if (status == 1 || ready == 6) {
			DelayThread(1000);
			continue;
		}
		sceCdDiskReady(0);
		if (sceCdGetDiskType() == 20)
			break;
		DelayThread(1000);
	}
}

void
InitMovie(char *name) // 0x40dd30
{
	sThreadParam param;
	D_CTRL |= 3;
	D_STAT = 4;
	ReadBufferCreate(&gMovie->m_readBuffer);
	VideoDecoderCreate(&gMovie->m_video, gMovie->m_mpegWork, sizeof(gMovie->m_mpegWork), gMovie->m_viData,
		gMovie->m_viTags, 256, gMovie->m_timeStamps, 512);
	AudioDecoderCreate(&gMovie->m_audio, gMovie->m_audioData, sizeof(gMovie->m_audioData), 0x6000);
	VideoDecoderSetStream(&gMovie->m_video, 0, 0, VideoCallback, &gMovie->m_readBuffer);
	if (gMovie->m_bSound)
		VideoDecoderSetStream(&gMovie->m_video, 2, 0, AudioCallback, &gMovie->m_readBuffer);
	VoBufferCreate(&gMovie->m_voBuffer, (sPicture *)UNCACHED(gMovie->m_pictures), gMovie->m_pictureTags, NUM_PICTURES);

	param.entry = IdleThread;
	param.stack = gMovie->m_idleStack;
	param.stackSize = sizeof(gMovie->m_idleStack);
	param.initPriority = 1;
	param.gpReg = &_gp;
	param.option = 0;
	gMovie->m_idleThread = CreateThread(&param);
	StartThread(gMovie->m_idleThread, nil);

	param.entry = VideoDecoderMain;
	param.stack = gMovie->m_videoStack;
	param.stackSize = sizeof(gMovie->m_videoStack);
	param.initPriority = 1;
	param.gpReg = &_gp;
	param.option = 0;
	gMovie->m_videoThread = CreateThread(&param);
	StartThread(gMovie->m_videoThread, &gMovie->m_video);

	while (!StrFileOpen(&gMovie->m_file, name)) {
		DebugPrintf("Can't Open file %s\n", name);
		WaitForDisc();
	}
	gMovie->m_vblankHandler = AddIntcHandler(2, MovieVBlankHandler, 0);
	EnableIntc(2);
	gMovie->m_dmaHandler = AddDmacHandler(2, PictureSentHandler, 0);
	EnableDmac(2);
}

void
ShutdownMovie() // 0x40e008
{
	ReadBufferDelete(&gMovie->m_readBuffer);
	VoBufferDelete(&gMovie->m_voBuffer);
	TerminateThread(gMovie->m_videoThread);
	DeleteThread(gMovie->m_videoThread);
	TerminateThread(gMovie->m_idleThread);
	DeleteThread(gMovie->m_idleThread);
	DisableDmac(2);
	RemoveDmacHandler(2, gMovie->m_dmaHandler);
	DisableIntc(2);
	RemoveIntcHandler(2, gMovie->m_vblankHandler);
	VideoDecoderDelete(&gMovie->m_video);
	AudioDecoderDelete(&gMovie->m_audio);
	StrFileClose(&gMovie->m_file);
}

void
IdleThread(void *) // 0x40e110
{
	for (;;)
		SwitchThread();
}

void
MovieError(const char *text)
{
	DebugPrintf("[ Error ] %s\n", text);
} // 0x40e130

void
FeedAudio() // 0x40e138
{
	AudioDecoderSendToIop(&gMovie->m_audio);
}
