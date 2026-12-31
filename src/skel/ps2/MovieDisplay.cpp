// Film player: the pictures on the screen. The graphics chip gets them from two lists of DMA tags, one for each field
// (0x1fc2c0-0x1fcbf0). Names ours
#include "movie.h"

enum {
	GS_PRIM = 0x00,
	GS_RGBAQ = 0x01,
	GS_UV = 0x03,
	GS_XYZ2 = 0x05,
	GS_TEX0_1 = 0x06,
	GS_TEX1_1 = 0x14,
	GS_TEXFLUSH = 0x3F,
	GS_BITBLTBUF = 0x50,
	GS_TRXPOS = 0x51,
	GS_TRXREG = 0x52,
	GS_TRXDIR = 0x53
};
#define GS_CSR (*(volatile uint64 *)0x12001000)
#define DMA_GIF 2
#define VRAM_MOVIE 0x1B00
#define VRAM_MOVIE_WIDTH 12

extern "C" void *MainMemoryAllocateAligned2(uint32 alignment, uint32 size);
extern "C" void MainMemoryFree2(void *p);
struct sGifTagWords {
	uint64 value, registers;
};
struct sScreenRect {
	int32 x, y, w, h;
};

void
ClearScreen(int32 r, int32 g, int32 b, int32 width, int32 height) // 0x1fc2c0
{
	sGifTagWords tag = { (uint64)1 << 60 | 1 << 15, 14 };
	sGifPacket packet;
	void *buffer = MainMemoryAllocateAligned2(16, 96);
	sDmaChannel *channel = sceDmaGetChan(DMA_GIF);
	ClearQuad(&gMovie->m_buffers.giftag0);
	gMovie->m_buffers.giftag0.NLOOP = 8;
	gMovie->m_buffers.giftag0.EOP = 1;
	gMovie->m_buffers.giftag0.NREG = 1;
	gMovie->m_buffers.giftag0.REGS0 = 14;
	sceGsSetDefDrawEnv(&gMovie->m_buffers.draw0, 0, width, ((height / 2 + 31) / 32 + (height + 31) / 32) * 64, 0, 0);
	gMovie->m_buffers.draw0.xyoffset = 0;
	FlushCache(0);
	sceGsSyncPath(0, 0);
	sceGsPutDrawEnv(&gMovie->m_buffers.giftag0);

	sceGifPkInit(&packet, buffer);
	sceGifPkReset(&packet);
	sceGifPkEnd(&packet, 0, 0, 0);
	sceGifPkOpenGifTag(&packet, *(uint128 *)&tag);
	sceGifPkAddGsAD(&packet, GS_PRIM, 6);
	sceGifPkAddGsAD(&packet, GS_RGBAQ, (uint64)r | (uint64)g << 8 | (uint64)b << 16);
	sceGifPkAddGsAD(&packet, GS_XYZ2, 0);
	sceGifPkAddGsAD(&packet, GS_XYZ2, (uint64)(720 << 4) | (uint64)(2880 << 4) << 16);
	sceGifPkCloseGifTag(&packet);
	sceGifPkTerminate(&packet);
	FlushCache(0);
	sceGsSyncPath(0, 0);
	sceDmaSend(channel, packet.base);
	sceGsSyncPath(0, 0);
	MainMemoryFree2(buffer);
}

// The list for the first field also carries the picture, in blocks of 16x16
void
MakePictureTags(uint8 *tags, uint8 *pixels, int32 field, int32 width, int32 height) // 0x1fc588
{
	sScreenRect uv, xy;
	sGifPacket packet;
	sGifTagWords tag = { (uint64)1 << 60, 14 };
	sGifTagWords lastTag = { (uint64)1 << 60 | 1 << 15, 14 };
	int32 numX = width >> 4;
	int32 numY = height >> 4;
	sceGifPkInit(&packet, (void *)UNCACHED(tags));
	sceGifPkReset(&packet);
	if (field == 0) {
		int32 blockHeight = 16;
		uint32 direction = 0; // from the memory to the graphics chip
		sceGifPkCnt(&packet, 0, 0, 0);
		sceGifPkOpenGifTag(&packet, *(uint128 *)&tag);
		sceGifPkAddGsAD(&packet, GS_BITBLTBUF, (uint64)VRAM_MOVIE << 32 | (uint64)VRAM_MOVIE_WIDTH << 48);
		sceGifPkAddGsAD(&packet, GS_TRXREG, 16 | (uint64)blockHeight << 32);
		sceGifPkCloseGifTag(&packet);
		for (int32 x = 0; x < numX; x++) {
			for (int32 y = 0; y < numY; y++) {
				uint32 dx = x * 16;
				uint32 dy = y * blockHeight;
				sceGifPkCnt(&packet, 0, 0, 0);
				sceGifPkOpenGifTag(&packet, *(uint128 *)&tag);
				sceGifPkAddGsAD(&packet, GS_TRXPOS, (uint64)dx << 32 | (uint64)dy << 48);
				sceGifPkAddGsAD(&packet, GS_TRXDIR, direction);
				sceGifPkCloseGifTag(&packet);
				uint64 *p = (uint64 *)sceGifPkReserve(&packet, 4);
				p[0] = 64 | (uint64)2 << 58;
				p[1] = 0;
				sceGifPkRef(&packet, (void *)PHYSICAL(pixels), 64, 0, 0, 0);
				pixels += 16 * 16 * 4;
			}
		}
	}
	uv.x = 8;
	uv.y = 8;
	uv.w = width << 4;
	uv.h = height << 4;
	xy.x = 0x6C00;
	xy.y = 0x7880;
	xy.w = 640 << 4;
	xy.h = 240 << 4;
	sceGifPkEnd(&packet, 0, 0, 0);
	sceGifPkOpenGifTag(&packet, *(uint128 *)&lastTag);
	sceGifPkAddGsAD(&packet, GS_TEXFLUSH, 0);
	sceGifPkAddGsAD(&packet, GS_TEX1_1, 0x60);
	sceGifPkAddGsAD(&packet, GS_TEX0_1,
		(uint64)VRAM_MOVIE | (uint64)VRAM_MOVIE_WIDTH << 14 | (uint64)10 << 26 | (uint64)10 << 30 | (uint64)1 << 35);
	sceGifPkAddGsAD(&packet, GS_PRIM, 0x116);
	sceGifPkAddGsAD(&packet, GS_UV, (uint64)uv.x | (uint64)uv.y << 16);
	sceGifPkAddGsAD(&packet, GS_XYZ2, (uint64)xy.x | (uint64)xy.y << 16);
	sceGifPkAddGsAD(&packet, GS_UV, (uint64)(uv.x + uv.w) | (uint64)(uv.y + uv.h) << 16);
	sceGifPkAddGsAD(&packet, GS_XYZ2, (uint64)(xy.x + xy.w) | (uint64)(xy.y + xy.h) << 16);
	sceGifPkCloseGifTag(&packet);
	sceGifPkTerminate(&packet);
}

int32
MovieVBlankHandler(int32 cause) // 0x1fc908
{
	sDmaChannel *channel = sceDmaGetChan(DMA_GIF);
	gMovie->m_field = GS_CSR >> 13 & 1;
	if (gMovie->m_bDisplay) {
		gMovie->m_numFrames++;
		gMovie->m_gsState = sceGsSyncPath(1, 0);
		if (!gMovie->m_gsState) {
			sPictureTags *tags = VoBufferGetTags(&gMovie->m_voBuffer);
			if (!tags) {
				gMovie->m_numLateFrames++;
				ExitHandler();
				return 0;
			}
			sceGsSetHalfOffset(
				(sGsDrawEnv *)UNCACHED(gMovie->m_field & 1 ? &gMovie->m_buffers.draw1 : &gMovie->m_buffers.draw0), 2048,
				2048, gMovie->m_field ^ 1);
			if (gMovie->m_field == 0 && tags->m_status == PICTURE_FULL) {
				sceGsSwapDBuff(&gMovie->m_buffers, 0);
				sceGsSyncPath(0, 0);
				sceDmaSend(channel, tags->m_tags[0]);
				tags->m_status = PICTURE_HALF;
			} else if (gMovie->m_field == 1 && tags->m_status == PICTURE_HALF) {
				sceGsSwapDBuff(&gMovie->m_buffers, 1);
				sceGsSyncPath(0, 0);
				sceDmaSend(channel, tags->m_tags[1]);
				tags->m_status = PICTURE_EMPTY;
				gMovie->m_bPictureSent = true;
			}
		}
	}
	ExitHandler();
	return 0;
}

int32
PictureSentHandler(int32 channel) // 0x1fcb18
{
	if (gMovie->m_bPictureSent) {
		VoBufferDecCount(&gMovie->m_voBuffer);
		gMovie->m_bPictureSent = false;
	}
	ExitHandler();
	return 0;
}

void
StartDisplay(int32 field) // 0x1fcb68
{
	while (sceGsSyncV(0) == field)
		;
	gMovie->m_numLateFrames = 0;
	gMovie->m_bDisplay = true;
	gMovie->m_numFrames = 0;
}

void
EndDisplay() // 0x1fcbc8
{
	gMovie->m_bDisplay = false;
	gMovie->m_numLateFrames = 0;
}
