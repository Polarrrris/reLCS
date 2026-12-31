// The pictures: size and place of the frame buffers, their swap at the end of a frame, copy to the picture that is
// shown, clearing (0x2D81A8-0x2D9BA8). All names ours, apart from the table's CreateOffscreenTextures
#include "types.h"

#define REG64(address) (*(volatile uint64 *)IOREG(address))
#define GS_PMODE REG64(0x12000000)
#define GS_SMODE2 REG64(0x12000020)
#define GS_DISPFB1 REG64(0x12000070)
#define GS_DISPLAY1 REG64(0x12000080)
#define GS_DISPFB2 REG64(0x12000090)
#define GS_DISPLAY2 REG64(0x120000A0)
#define GS_CSR REG64(0x12001000)

enum { VIDEO_NTSC = 2, VIDEO_PAL = 3, VIDEO_480P = 0x50 };
enum { CLEAR_NONE = 0, CLEAR_DEPTH = 1, CLEAR_COLOUR = 2, CLEAR_BOTH = 3 };

struct sDispFb {
	uint32 page : 9, width : 6, format : 5, : 12, x : 11, y : 11, : 10;
};
struct sDisplay {
	uint32 x : 12, y : 11, scaleX : 4, scaleY : 2, : 3, width : 12, height : 11, : 9;
};

struct sScreen { // 0x80 bytes, 0x60E4C0, used uncached
	uint64 m_pmode;   // 0x00: values of the registers of the video output
	uint64 m_smode2;  // 0x08
	sDisplay m_display1;  // 0x10
	sDisplay m_display2;  // 0x18
	sDispFb m_dispFb1[2];  // 0x20, for each of the two pictures
	sDispFb m_dispFb2[2];  // 0x30, the same one line lower: both together filter the flicker
	int16 m_page[2];  // 0x40, of the pictures that are drawn, in pages of 8 KB
	int32 m_picture;  // 0x44, 0 or 1
	int32 m_rebuild;  // 0x48: number of pictures whose lists have to be made again
	int16 m_depthPage;  // 0x4C
	int16 m_displayFormat;  // 0x4E: bit 1 16 bits per pixel
	int16 m_displayWidth, m_displayHeight; // 0x50
	int16 m_offsetX, m_offsetY; // 0x54
	int16 m_format;   // 0x58
	int16 m_width, m_height; // 0x5A
	int16 m_depthFormat;  // 0x5E
	int32 m_frameMode;  // 0x60
	int32 m_interlace;  // 0x64
	int32 m_videoMode;  // 0x68
	int32 m_noCopy;   // 0x6C, always 0: show the picture that was drawn, without a copy
	int32 m_halfLine;  // 0x70: draw half a line lower in every second field
	int32 m_clear;   // 0x74, CLEAR_...
	uint8 m_clearColour[4];  // 0x78
	int32 m_firstCircuit;  // 0x7C: switch on the first output as well
};

// Lists for the GS, made with the assembler of the vector unit (0x386DC0-0x3878B0): registers with their numbers, value
// first
struct sGsRegister {
	uint64 value, reg;
};
struct sGifTag {
	uint64 loop : 15, eop : 1, : 30, prim : 1, primValue : 11, mode : 2, numRegs : 4;
	uint64 reg0 : 4, : 60;
};
struct sDrawEnvironment {
	sGifTag tag;
	sGsRegister frame, zbuf, offset, scissor, primMode, clamp, dither, test, ditherMatrix, frame2, zbuf2, offset2,
		scissor2, test2;
}; // 0xF0
struct sClearRegisters {
	sGsRegister test, zbuf, frame, offset, dither, scissor;
};
struct sCopyRegisters {
	sGsRegister offset, test, zbuf, frame, dither, scissor, tex1, tex0, texFlush, clamp, ditherMatrix;
};
struct sClearStrips {
	uint32 tag[2];
	uint32 regs, numStrips;
	int32 colour[4];
	int32 from[4];
	int32 step[4];
}; // 0x40
struct sCopyStrips {
	uint32 tag[2];
	uint32 regs, numStrips;
	int32 colour[4];
	int32 uv0[4], xy0[4], uv1[4], xy1[4];
}; // 0x60; uv: s as a float, t in 1/16
struct sPictureLists { // 0x3C bytes, for each picture; pairs: first and last tag of a chain
	sDrawEnvironment *drawEnvironment; // 0x00
	void *copyClear, *copyClearEnd;  // 0x04
	void *clear, *clearEnd;   // 0x0C
	void *copy, *copyEnd;   // 0x14
	void *none, *noneEnd;   // 0x1C
	sClearStrips *clearStrips, *clearStrips2; // 0x24
	sClearRegisters *clearRegisters; // 0x2C
	sCopyStrips *copyStrips, *copyStrips2; // 0x30
	sCopyRegisters *copyRegisters;  // 0x38
};
extern sPictureLists gPictureLists[2]; // 0x398840

struct sSemaphore {
	int32 count, maxCount, initCount, numWait;
	uint32 attr, option;
};

extern "C" {
int32 DIntr();
int32 EIntr();  // 0x383440, 0x383490
int32 CreateSema(sSemaphore *);
int32 AddInterruptHandler(int32 cause, int32 (*handler)(int32), int32 next, void *arg); // 0x29A0F8
int32 RemoveInterruptHandler(int32 cause, int32 id); // 0x29A158
void sceGsResetGraph(int16 mode, int16 interlace, int16 videoMode, int16 frameMode); // 0x35E948
void sceGsResetPath();   // 0x35E820
}
void DmaFlush();   // 0x212610
void DmaSendChainFirst(void *chain, void *tag); // 0x2126E8
void RepeatPicture();   // 0x2B5370, DisplayList.cpp

static sScreen gScreenStruct __attribute__((aligned(64))); // 0x60E4C0
static sSemaphore gScreenSemaphoreParam; // 0x60E480
static int32 (*gVBlankCallbacks[8])(void *); // 0x60E540
static void *gVBlankData[8];  // 0x670798
static sScreen *gScreen = 0;  // 0x3D77BC
static int32 gNumSwaps = 0;  // 0x3D77C0
static int32 gVBlankHandler = -1; // 0x3D77C4
static int32 gVBlankEndHandler = -1; // 0x3D77C8
static int32 gInstalled = false; // 0x3D77CC
static int32 gScreenSemaphore = -1; // 0x3D77D0, not used
static volatile int32 gVBlankCount = 0;  // 0x3D77D4
static int32 gFirstSwap;  // 0x3D9A40: keeps the output switched off for one picture
static volatile int32 gVBlank;  // 0x3D9A44
static uint64 gDefaultTest;  // 0x3DA118

// Number of pages that a picture takes
//! MAYBE: a helper of ours, whether the original had one is not known
static inline int16
GetNumPages(int16 width, int16 height, int16 format)
{
	width = (width + 63) / 64;
	if (format & 2)
		height = (height + 63) / 64;
	else
		height = (height + 31) / 32;
	return width * height;
}

static void
SetDisplayRegisters(sScreen *s) // 0x2D81A8
{
	int32 linesLess;
	s->m_pmode = 0x8026;
	if (s->m_interlace == 1)
		if (s->m_frameMode == 1)
			s->m_smode2 = 3;
		else
			s->m_smode2 = 1;
	else
		s->m_smode2 = 2;
	int32 width = s->m_displayWidth;
	int32 height = s->m_displayHeight;
	int32 x = s->m_offsetX;
	int32 y = s->m_offsetY;
	s->m_dispFb1[0].width = width >> 6;
	s->m_dispFb1[0].format = s->m_displayFormat;
	s->m_dispFb1[0].x = 0;
	if (s->m_noCopy) {
		s->m_dispFb1[0].y = 0;
		s->m_dispFb1[1].y = 0;
		s->m_dispFb1[1].page = s->m_page[1];
		s->m_dispFb1[0].page = s->m_page[0];
		linesLess = 1;
	} else {
		s->m_dispFb1[0].y = 1;
		s->m_dispFb1[1].y = 1;
		s->m_dispFb1[0].page = s->m_dispFb1[1].page = 0;
		linesLess = 3;
	}
	s->m_dispFb1[1].width = s->m_displayWidth >> 6;
	s->m_dispFb1[1].format = s->m_displayFormat;
	s->m_dispFb1[1].x = 0;

	if (s->m_videoMode == VIDEO_NTSC) {
		if (s->m_interlace == 1) {
			*(uint64 *)&s->m_display1 = (uint64)(x * ((width + 2559) / width) + 636 & 0xFFF) |
				(uint64)(y + 50 & 0xFFF) << 12 | (uint64)(((width + 2559) / width) - 1) << 23 |
				(uint64)(((width + 2559) / width) * width - 1) << 32 |
				(uint64)(s->m_frameMode ? height * 2 - linesLess : height - linesLess) << 44;
		} else {
			*(uint64 *)&s->m_display1 = (uint64)(x * ((width + 2559) / width) + 636 & 0xFFF) |
				(uint64)(y + 25 & 0xFFF) << 12 | (uint64)(((width + 2559) / width) - 1) << 23 |
				(uint64)(((width + 2559) / width) * width - 1) << 32 | (uint64)(height - linesLess) << 44;
		}
	} else if (s->m_videoMode == VIDEO_PAL) {
		if (s->m_interlace == 1) {
			*(uint64 *)&s->m_display1 = ((uint64)(x * ((width + 2559) / width)) + 656 & 0xFFF) |
				(uint64)(y + 72 & 0xFFF) << 12 | (uint64)(((width + 2559) / width) - 1) << 23 |
				(uint64)(((width + 2559) / width) * width - 1) << 32 |
				(uint64)(s->m_frameMode ? height * 2 - linesLess : height - linesLess) << 44;
		} else {
			*(uint64 *)&s->m_display1 = ((uint64)(x * ((width + 2559) / width)) + 656 & 0xFFF) |
				(uint64)(y + 36 & 0xFFF) << 12 | (uint64)(((width + 2559) / width) - 1) << 23 |
				(uint64)(((width + 2559) / width) * width - 1) << 32 | (uint64)(height - linesLess) << 44;
		}
	} else {
		*(uint64 *)&s->m_display1 = (uint64)(x + 232) | (uint64)(y + 35) << 12 | (uint64)((1550 / width) - 1) << 23 |
			(uint64)(width * (1550 / width) - 1) << 32 | (uint64)(height - linesLess) << 44;
	}
	if (gScreen->m_firstCircuit)
		gScreen->m_pmode |= 1;
}

// Second output circuit: the same picture one line higher, first one a line lower
static void
SetOutput(sScreen *s) // 0x2D8558
{
	SetDisplayRegisters(s);
	s->m_dispFb2[0] = s->m_dispFb1[0];
	s->m_dispFb2[1] = s->m_dispFb1[1];
	s->m_display2 = s->m_display1;
	s->m_dispFb1[0].y = s->m_dispFb1[1].y = s->m_dispFb1[0].y + 1;
	s->m_display1.height--;
}

// The registers of the second context get the values of the first
static void
CopyContext(sDrawEnvironment *e) // 0x2D8648
{
	e->frame2.reg = 0x4D;
	e->zbuf2.reg = 0x4F;
	e->offset2.reg = 0x19;
	e->scissor2.reg = 0x41;
	e->test2.reg = 0x48;
	e->frame2.value = e->frame.value;
	e->zbuf2.value = e->zbuf.value;
	e->offset2.value = e->offset.value;
	e->scissor2.value = e->scissor.value;
	e->test2.value = e->test.value;
}

static void
SetDrawEnvironment(sDrawEnvironment *e, int16 page, int16 format, int16 width, int16 height, int16 depthPage,
	int16 depthFormat) // 0x2D86A0
{
	*(uint128 *)&e->tag = 0;
	e->tag.loop = 14;
	e->tag.eop = 1;
	e->tag.numRegs = 1;
	e->tag.reg0 = 0xE;
	e->frame.reg = 0x4C;
	e->zbuf.reg = 0x4E;
	e->offset.reg = 0x18;
	e->scissor.reg = 0x40;
	e->primMode.reg = 0x1A;
	e->clamp.reg = 0x46;
	e->dither.reg = 0x45;
	e->test.reg = 0x47;
	e->ditherMatrix.reg = 0x44;
	e->frame.value = page | (uint64)((width + 63 >> 6) & 63) << 16 | (uint64)(format & 15) << 24;
	if ((int32)(e->test.value >> 16 & 1) == 0) {
		e->zbuf.value = depthPage | (uint64)(depthFormat & 15) << 24 | 1ULL << 32; // no depth test: do not write
		e->test.value = (e->test.value | 0x10000) & ~0x60000 | 0x20000;
	} else
		e->zbuf.value = depthPage | (uint64)(depthFormat & 15) << 24;
	e->scissor.value = (uint64)(width - 1) << 16 | (uint64)(height - 1) << 48;
	e->primMode.value |= 1;
	e->clamp.value |= 1;
	e->ditherMatrix.value = 0x0716524334256170;
	if (format & 2)
		e->dither.value |= 1;
	else
		e->dither.value &= ~1;
	SYNC();
}

// Copy of the drawn picture to the shown one at page 0, in strips of 32 pixels
static void
SetCopyLists(sScreen *s) // 0x2D88C0
{
	int32 numStrips = s->m_displayWidth >> 6;
	sCopyStrips *strips = gPictureLists[s->m_picture].copyStrips;
	sCopyRegisters *r = gPictureLists[s->m_picture].copyRegisters;
	sCopyStrips *strips2 = gPictureLists[s->m_picture].copyStrips2;
	r->offset.value = 0;
	r->test.value = 0x30000;
	r->zbuf.value = s->m_depthPage | (uint64)(s->m_displayFormat & 15) << 24 | 1ULL << 32;
	r->frame.value = (int64)(s->m_displayWidth >> 6) << 16 | (int64)s->m_displayFormat << 24;
	r->dither.value = s->m_displayFormat >> 1 & 1;
	r->scissor.value = (int64)(s->m_displayWidth - 1) << 16 | (int64)(s->m_displayHeight - 1) << 48;
	r->tex1.value = 0x100000261;
	r->tex0.value = (int64)s->m_page[0] << 5 | (int64)(s->m_width >> 6) << 14 | (int64)s->m_format << 20 | 0xEA8000000;

	*(uint64 *)strips->tag = 0x508B400000008001;
	strips->numStrips = numStrips;
	strips->colour[0] = 128;
	strips->colour[1] = 128;
	strips->colour[2] = 128;
	strips->colour[3] = 128;
	strips->uv0[0] = 0x3F800008;
	strips->uv0[1] = 8;
	strips->xy0[0] = 0x3F800000;
	strips->xy0[1] = 0;
	// the numbers are added in the last bits of 1.0; the program of the vector unit uses the difference
	volatile union {
		int32 i;
		float f;
	} u;
	u.i = s->m_width * 16 / (numStrips * 2);
	u.i += 0x3F800000;
	u.f -= 1.0f;
	strips->uv1[0] = u.i;
	strips->uv1[1] = s->m_height * 16 + 8;
	u.i = 0x3F800200;
	u.f -= 1.0f;
	strips->xy1[0] = u.i;
	strips->xy1[1] = s->m_displayHeight * 16;
	*strips2 = *strips;
}

static void
SetClearLists(sScreen *s, int32 what) // 0x2D8B60
{
	int32 halfDepthPages = GetNumPages(s->m_width, s->m_height, s->m_depthFormat) >> 1;
	int32 halfPages = GetNumPages(s->m_width, s->m_height, s->m_format) >> 1;
	int32 numStrips = s->m_width >> 6;
	int32 height = s->m_height;
	sClearStrips *strips = gPictureLists[s->m_picture].clearStrips;
	sClearRegisters *r = gPictureLists[s->m_picture].clearRegisters;
	sClearStrips *strips2 = gPictureLists[s->m_picture].clearStrips2;
	int32 page = s->m_page[s->m_picture ^ 1];
	bool odd;
	strips->colour[0] = 0;
	strips->colour[1] = 0;
	strips->colour[2] = 0;
	strips->colour[3] = 0;
	strips->from[2] = 0;
	strips->step[2] = 0;
	if (s->m_format & 2)
		*(uint32 *)s->m_clearColour &= 0xFFF8F8F8;

	switch ((uint32)what) {
	case CLEAR_NONE: break;
	case CLEAR_DEPTH:
		// the lower half is cleared as depth, the upper half as colour in the same pass: twice as fast. Only when half
		// of the height is a whole number of pages
		odd = s->m_format & 2 || s->m_depthFormat & 2 ? s->m_height % 128 : s->m_height % 64;
		if (odd) {
			height = s->m_height;
			r->zbuf.value = s->m_depthPage | (int64)s->m_depthFormat << 24;
			r->frame.value = page | (int64)(s->m_width >> 6) << 16 | (int64)s->m_format << 24 | 0xFFFFFFFF00000000;
		} else {
			height = s->m_height >> 1;
			r->zbuf.value = s->m_depthPage + halfDepthPages | (int64)s->m_depthFormat << 24;
			r->frame.value = s->m_depthPage | (int64)(s->m_width >> 6) << 16 | (int64)s->m_format << 24;
		}
		break;
	case CLEAR_COLOUR:
		odd = s->m_format & 2 || s->m_depthFormat & 2 ? s->m_height % 128 : s->m_height % 64;
		if (odd) {
			height = s->m_height;
			r->zbuf.value = s->m_depthPage | (int64)s->m_depthFormat << 24 | 1ULL << 32;
		} else {
			height = s->m_height >> 1;
			r->zbuf.value = page + halfPages | (int64)s->m_depthFormat << 24;
		}
		r->frame.value = page | (int64)(s->m_width >> 6) << 16 | (int64)s->m_format << 24;
		break;
	case CLEAR_BOTH:
		height = s->m_height;
		strips->colour[0] = s->m_clearColour[0];
		strips->colour[1] = s->m_clearColour[1];
		strips->colour[2] = s->m_clearColour[2];
		strips->colour[3] = s->m_clearColour[3];
		odd = s->m_format & 2 || s->m_depthFormat & 2 ? (s->m_height & 0x3F) != 0 : (s->m_height & 0x1F) != 0;
		if (s->m_format & 2 && s->m_depthFormat & 2 && !odd && *(int32 *)s->m_clearColour == 0) {
			// black: 16 bit pictures as 32 bit ones of half the height
			height >>= 1;
			r->frame.value = page | (int64)(s->m_width >> 6) << 16;
			r->zbuf.value = s->m_depthPage | 0x30000000;
		} else {
			r->frame.value = page | (int64)(s->m_width >> 6) << 16 | (int64)s->m_format << 24;
			r->zbuf.value = s->m_depthPage | (int64)s->m_depthFormat << 24;
		}
		break;
	}
	if (what) {
		r->offset.value = 0;
		r->test.value = 0x30000;
		r->dither.value = 0;
		r->scissor.value = (int64)(s->m_width - 1) << 16 | (int64)(s->m_height - 1) << 48;
		*(uint64 *)strips->tag = 0x3003400000008001;
		strips->numStrips = numStrips;
		strips->step[0] = 0x200;
		strips->step[1] = height << 4;
		strips->from[0] = 0;
		strips->from[1] = 0;
		*strips2 = *strips;
	}
}

static void
SetVideoMode(uint32 kind, uint32 interlace) // 0x2D9018
{
	int32 oldInterlace = gScreen->m_interlace;
	int32 mode;
	switch (kind) {
	case 2: mode = VIDEO_PAL; break;
	case 4:
		mode = VIDEO_480P;
		interlace = 0;
		break;
	case 3: mode = VIDEO_NTSC; break;
	default: mode = VIDEO_NTSC; break;
	}
	switch (interlace) {
	case 0:
		gScreen->m_interlace = 0;
		gScreen->m_frameMode = 1;
		gScreen->m_halfLine = 0;
		break;
	case 2:
	case 3:
		gScreen->m_interlace = 1;
		gScreen->m_frameMode = 0;
		gScreen->m_halfLine = 0;
		break;
	case 1:
		gScreen->m_interlace = 1;
		gScreen->m_frameMode = 1;
		gScreen->m_halfLine = 1;
		break;
	}
	if (gScreen->m_videoMode != mode || oldInterlace != gScreen->m_interlace) {
		gScreen->m_videoMode = mode;
		sceGsResetGraph(0, gScreen->m_interlace, gScreen->m_videoMode, gScreen->m_frameMode);
	}
}

static void
SetSizes(int16 displayWidth, int16 displayHeight, int16 displayFormat, int16 width, int16 height, int16 format,
	int16 depthFormat) // 0x2D9118
{
	*(int32 *)gScreen->m_clearColour = 0;
	gScreen->m_displayWidth = displayWidth;
	gScreen->m_displayHeight = displayHeight;
	gScreen->m_displayFormat = displayFormat;
	gScreen->m_width = width;
	gScreen->m_height = height;
	gScreen->m_format = format;
	gScreen->m_depthFormat = depthFormat;
	gScreen->m_clear = CLEAR_BOTH;
	gScreen->m_page[1] = gScreen->m_page[0] = GetNumPages(
		displayWidth, displayHeight, displayFormat); // behind the shown picture; both drawn ones are the same
	gScreen->m_depthPage = gScreen->m_page[0] + GetNumPages(width, height, format);
	if (height > 288)
		gScreen->m_halfLine = 0;
	gScreen->m_noCopy = false;
	gScreen->m_rebuild = 2;
	SetOutput(gScreen);
}

static int32
VBlankHandler(int32 cause) // 0x2D92B0, interrupt
{
	if (cause == 2) {  // begin of the pause
		gVBlank = true;
		gVBlankCount++;
		for (int32 i = 0; i < 8; i++)
			if (gVBlankCallbacks[i])
				gVBlankCallbacks[i](gVBlankData[i]);
	} else
		gVBlank = false;
	SYNC();
	ENABLE_INTERRUPTS();
	return 0;
}

int32
GetVBlankCount()
{
	return gVBlankCount;
} // 0x2D9350

void
WaitForVBlank() // 0x2D9360
{
	while (!gVBlank)
		PC_ONLY(PlatformWait());
	gVBlank = false;
}

void
AddVBlankCallback(int32 (*function)(void *), void *data) // 0x2D9390
{
	DIntr();
	for (int32 i = 0; i < 8; i++)
		if (gVBlankCallbacks[i] == 0) {
			gVBlankCallbacks[i] = function;
			gVBlankData[i] = data;
			break;
		}
	EIntr();
}

// interlace: 0 no, 1 with half lines, 2, 3 (both outputs); kind: 2 PAL, 4 480p, otherwise NTSC
void
CreateOffscreenTextures(int32 interlace, int32 kind, int16 displayWidth, int16 displayHeight, int16 displayFormat,
	int16 width, int16 height, int16 format, int16 depthFormat)
{
	gFirstSwap = true;
	if (!gInstalled) {
		gScreen = (sScreen *)UNCACHED(&gScreenStruct);
		gScreen->m_videoMode = -1;
		gScreen->m_interlace = -1;
		gScreen->m_offsetX = 0;
		gScreen->m_offsetY = 0;
		gScreen->m_picture = 0;
	}
	if (interlace == 3)
		gScreen->m_firstCircuit = true;
	else
		gScreen->m_firstCircuit = false;
	SetVideoMode(kind, interlace);
	if (!gInstalled) {
		for (uint32 i = 0; i < 30; i++)
			((uint32 *)gPictureLists)[i] = UNCACHED(((uint32 *)gPictureLists)[i]);
		sceGsResetPath();
		gScreenSemaphoreParam.initCount = 0;
		gScreenSemaphoreParam.maxCount = 1;
		gScreenSemaphore = CreateSema(&gScreenSemaphoreParam);
		gVBlankHandler = AddInterruptHandler(2, VBlankHandler, 0, 0);
		gVBlankEndHandler = AddInterruptHandler(3, VBlankHandler, 0, 0);
		gInstalled = true;
		gDefaultTest = 0x50000;
	}
	SetSizes(displayWidth, displayHeight, displayFormat, width, height, format, depthFormat);
}

bool
DestroyOffscreenTextures() // 0x2D95E8
{
	if (gVBlankHandler < 0)
		return false;
	if (gVBlankEndHandler < 0)
		return false;
	gInstalled = false;
	RemoveInterruptHandler(2, gVBlankHandler);
	RemoveInterruptHandler(3, gVBlankEndHandler);
	return true;
}

// Shows the picture that was drawn and prepares the next one
void
SwapPictures() // 0x2D9640
{
	int32 clear = gScreen->m_clear;
	gNumSwaps++;
	uint64 field = GS_CSR >> 13 & 1;
	gScreen->m_picture ^= 1;
	if (gFirstSwap) {
		GS_PMODE = 4;
		gFirstSwap = false;
	} else {
		sScreen *s = gScreen;
		GS_PMODE = s->m_pmode;
		GS_SMODE2 = s->m_smode2;
		GS_DISPLAY1 = *(uint64 *)&s->m_display1;
		GS_DISPLAY2 = *(uint64 *)&s->m_display2;
		GS_DISPFB1 = *(uint64 *)&s->m_dispFb1[s->m_picture];
		GS_DISPFB2 = *(uint64 *)&s->m_dispFb2[s->m_picture];
	}
	gPictureLists[gScreen->m_picture].drawEnvironment->test.value = gDefaultTest;
	if (gScreen->m_rebuild) {
		if (gScreen->m_picture == 0) {
			SetDrawEnvironment(gPictureLists[0].drawEnvironment, gScreen->m_page[1], gScreen->m_format,
				gScreen->m_width, gScreen->m_height, gScreen->m_depthPage, gScreen->m_depthFormat);
			CopyContext(gPictureLists[0].drawEnvironment);
		} else {
			SetDrawEnvironment(gPictureLists[1].drawEnvironment, gScreen->m_page[0], gScreen->m_format,
				gScreen->m_width, gScreen->m_height, gScreen->m_depthPage, gScreen->m_depthFormat);
			CopyContext(gPictureLists[1].drawEnvironment);
		}
		SetCopyLists(gScreen);
		SetClearLists(gScreen, clear);
		gScreen->m_rebuild--;
	}

	if (gScreen->m_halfLine) {
		int32 x = 2048 - (gScreen->m_width >> 1);
		int32 y = 2048 - (gScreen->m_height >> 1);
		gPictureLists[gScreen->m_picture].drawEnvironment->offset.value =
			(int64)x << 4 | (int64)((y << 4) + (field == 0 ? 8 : 0)) << 32;
		sDrawEnvironment *e = gPictureLists[gScreen->m_picture].drawEnvironment;
		e->offset2.value = e->offset.value;
	} else {
		gPictureLists[gScreen->m_picture].drawEnvironment->offset.value =
			(int64)(2048 - (gScreen->m_width >> 1)) << 4 | (int64)(2048 - (gScreen->m_height >> 1)) << 36;
		sDrawEnvironment *e = gPictureLists[gScreen->m_picture].drawEnvironment;
		e->offset2.value = e->offset.value;
	}

	if (!gScreen->m_noCopy) {
		sCopyStrips *strips = gPictureLists[gScreen->m_picture].copyStrips;
		sCopyStrips *strips2 = gPictureLists[gScreen->m_picture].copyStrips2;
		sCopyRegisters *r = gPictureLists[gScreen->m_picture].copyRegisters;
		int32 offset; // in 1/16 lines
		if (gScreen->m_height == gScreen->m_displayHeight)
			offset = 0;
		else if (!gScreen->m_interlace || field != 0)
			offset = 3;
		else
			offset = 12;
		strips->xy0[1] = offset;
		strips->xy1[1] = offset + (gScreen->m_displayHeight << 4);
		strips2->xy0[1] = offset;
		strips2->xy1[1] = offset + (gScreen->m_displayHeight << 4);
		r->tex1.value = 0x100000261;
		if (clear)
			DmaSendChainFirst(
				gPictureLists[gScreen->m_picture].copyClear, gPictureLists[gScreen->m_picture].copyClearEnd);
		else
			DmaSendChainFirst(gPictureLists[gScreen->m_picture].copy, gPictureLists[gScreen->m_picture].copyEnd);
	} else {
		if (clear)
			DmaSendChainFirst(gPictureLists[gScreen->m_picture].clear, gPictureLists[gScreen->m_picture].clearEnd);
		else
			DmaSendChainFirst(gPictureLists[gScreen->m_picture].none, gPictureLists[gScreen->m_picture].noneEnd);
	}
	RepeatPicture();
	DmaFlush();
	PC_ONLY(PlatformShowPicture();)
}

void
EnablePicture(int32 clear) // 0x2D9A60: name not good, it says what is cleared at the beginning of the pictures
{
	gScreen->m_clear = clear;
	gScreen->m_rebuild = 2;
}

int32
GetDrawnPictureAddress()
{
	return gScreen->m_page[gScreen->m_picture];
} // 0x2D9A78, in pages
int32
GetShownPictureAddress()
{
	return gScreen->m_dispFb1[gScreen->m_picture ^ 1].page;
} // 0x2D9A90
int32
GetScreenX()
{
	return gScreen->m_depthPage;
} // 0x2D9AB0: name not good, page of the depth buffer
int32
GetScreenWidth()
{
	return gScreen->m_width;
} // 0x2D9AC0
int32
GetScreenHeight()
{
	return gScreen->m_height;
} // 0x2D9AD0
int32
GetPictureFormat()
{
	return gScreen->m_format;
} // 0x2D9AE0
int32
GetDepthFormat()
{
	return gScreen->m_depthFormat;
} // 0x2D9AF0

int32
GetFreeVideoMemory() // 0x2D9B00
{
	return gScreen->m_depthPage + GetNumPages(gScreen->m_width, gScreen->m_height, gScreen->m_depthFormat);
}

void
SetPictureOffset(int32 x, int32 y) // 0x2D9B80
{
	gScreen->m_offsetX = x;
	gScreen->m_offsetY = y;
	SetOutput(gScreen);
}
