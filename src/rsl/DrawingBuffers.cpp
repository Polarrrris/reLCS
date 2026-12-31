// Test of the graphics chip: a picture that is drawn in its own size and then stretched to the size of the television,
// all of it with one fixed list for the DMA controller. Nothing in the game calls it; names ours
#include "display.h"
#include "rgba.h"
#include "drawtarget.h"
#include "pixelformats.h"

extern "C" void sceGsResetPath(void); // 0x35E820
extern "C" void sceGsResetGraph(int16 mode, int16 interlace, int16 videoMode, int16 fieldMode); // 0x35E948
enum { GS_CONTEXT_PRMODECONT = 0x1A };
#define TEST_DEPTH(test) ((test) << 17 | 1 << 16 | 2) // ZTST: 1 always, 2 not farther away

// Registers for the picture on the screen
struct sPMode {
	uint64 EN1 : 1, EN2 : 1, CRTMD : 3, MMOD : 1, AMOD : 1, SLBG : 1, ALP : 8, pad : 48;
};
struct sSMode2 {
	uint64 INT : 1, FFMD : 1, DPMS : 2, pad : 60;
};
struct sDispFb {
	uint64 FBP : 9, FBW : 6, PSM : 5, pad0 : 12, DBX : 11, DBY : 11, pad1 : 10;
};
struct sDisplay {
	uint64 DX : 12, DY : 11, MAGH : 4, MAGV : 2, pad0 : 3, DW : 12, DH : 11, pad1 : 9;
};
struct sFieldRegisters {
	sDispFb dispfb1, dispfb2;
	sDisplay display1, display2;
};

struct sDrawingFormat {
	int32 m_mode;  // 0x00: 0 PAL, 1 NTSC
	int32 m_screenFormat; // 0x04: 0 32 bits, 1 24, 2 16
	uint32 m_magnification; // 0x08: width on the screen is 2560 / (n + 1)
	uint32 m_width, m_height; // 0x0C
	int32 m_format;  // 0x14, of the picture that is drawn
	int32 m_depthFormat; // 0x18
};

uint32 GetBytesPerPixel(int32 format); // 0x31F7D0

class cDrawingBuffers {
public:
	enum { NUM_MARKS = 400 };
	sPMode m_pmode;   // 0x00
	sSMode2 m_smode2;  // 0x08
	uint64 m_bgcolor;  // 0x10
	sFieldRegisters m_fields[2]; // 0x18
	uint64 unk_58;
	// the list
	sListTag m_startTag;  // 0x60
	sGifTag m_startGif;  // 0x70
	tGSRegister m_prmodecont; // 0x80
	sDrawTarget m_clearTarget; // 0x90
	sListTag m_callClear;  // 0x100
	sDrawTarget m_targets[2]; // 0x110
	sListTag m_callScene;  // 0x1F0
	sListTag m_wait;  // 0x200
	sDrawTarget m_screenTarget; // 0x210
	sListTag m_callCopy;  // 0x280
	sGifTag m_copyGif;  // 0x290
	tGSRegister m_tex0, m_tex1, m_clamp, m_texflush; // 0x2A0
	sListTag m_marks[NUM_MARKS]; // 0x2E0
	sListTag m_end;   // 0x1BE0
	sDrawingFormat m_desc;  // 0x1BF0
	uint32 m_logWidth, m_logHeight; // 0x1C0C
	uint32 m_screenPage, m_page, m_depthPage; // 0x1C14, addresses in the memory of the GS in 2048 words
	uint32 m_endAddress;  // 0x1C20
	uint32 m_screenWidth, m_screenHeight; // 0x1C24
	uint32 m_screenPsm, m_psm, m_depthPsm; // 0x1C2C
	int32 unk_1C38;
	uint8 unk_1C3C[0x10];
	int32 unk_1C4C;
	sGsList *m_copyList;  // 0x1C50
	sGsList *m_clearList;  // 0x1C54

	void Init(const sDrawingFormat &desc, bool reset);
};

void
cDrawingBuffers::Init(const sDrawingFormat &desc, bool reset) // 0x31ED48
{
	uint32 left, top;
	m_desc = desc;
	if (m_desc.m_mode == 0) {
		left = 656;
		top = 72;
		m_screenHeight = 512;
	} else {
		left = 636;
		top = 50;
		m_screenHeight = 448;
	}
	if (reset) {
		if (m_desc.m_mode == 0)
			sceGsResetGraph(0, 1, 3, 0);
		else
			sceGsResetGraph(0, 1, 2, 0);
		sceGsResetPath();
	}
	switch (m_desc.m_magnification) {
	case 9: m_screenWidth = 256; break;
	case 8: m_screenWidth = 284; break;
	case 7: m_screenWidth = 320; break;
	case 6: m_screenWidth = 384; break;
	case 5: m_screenWidth = 426; break;
	case 4: m_screenWidth = 512; break;
	case 3: m_screenWidth = 640; break;
	case 2: m_screenWidth = 853; break;
	case 1: m_screenWidth = 1280; break;
	}
	m_logWidth = 0;
	m_logHeight = 0;
	while (1 << m_logWidth < m_desc.m_width)
		m_logWidth++;
	while (1 << m_logHeight < m_desc.m_height)
		m_logHeight++;

	uint32 address;
	m_screenPage = 0;
	address = (m_screenHeight * m_screenWidth * GetBytesPerPixel(m_desc.m_screenFormat) / 4 + 2047) & ~2047;
	m_page = address >> 11;
	address += m_desc.m_height * m_desc.m_width * GetBytesPerPixel(m_desc.m_format) / 4;
	address = (address + 2047) & ~2047;
	m_depthPage = address >> 11;
	address += m_desc.m_height * m_desc.m_width * GetBytesPerPixel(m_desc.m_depthFormat) / 4;
	m_endAddress = address;

	if (m_desc.m_screenFormat == 0)
		m_screenPsm = PSM_CT32;
	else if (m_desc.m_screenFormat == 1)
		m_screenPsm = PSM_CT24;
	else
		m_screenPsm = PSM_CT16S;
	if (m_desc.m_format == 0)
		m_psm = PSM_CT32;
	else if (m_desc.m_format == 1)
		m_psm = PSM_CT24;
	else
		m_psm = PSM_CT16S;
	if (m_desc.m_depthFormat == 0)
		m_depthPsm = 0; // with 0x30 that the chip adds itself
	else if (m_desc.m_depthFormat == 1)
		m_depthPsm = 1;
	else
		m_depthPsm = 10;

	// both circuits show the same picture, one of them a line lower: the average of two lines does not flicker
	m_pmode.EN1 = 1;
	m_pmode.EN2 = 1;
	m_pmode.CRTMD = 1;
	m_pmode.MMOD = 1;
	m_pmode.ALP = 0x80;
	m_pmode.SLBG = 0;
	m_pmode.AMOD = 0;
	m_smode2.INT = 1;
	m_smode2.FFMD = 0;
	m_smode2.DPMS = 0;
	m_fields[0].dispfb1.FBP = m_screenPage;
	m_fields[0].dispfb1.FBW = m_screenWidth >> 6;
	m_fields[0].dispfb1.PSM = m_screenPsm;
	m_fields[0].dispfb1.DBX = 0;
	m_fields[0].dispfb1.DBY = 0;
	m_fields[0].display1.DX = left;
	m_fields[0].display1.DY = top;
	m_fields[0].display1.MAGV = 0;
	m_fields[0].display1.MAGH = m_desc.m_magnification;
	m_fields[0].display1.DH = m_screenHeight - 1;
	m_fields[0].display1.DW = 2559;
	m_fields[0].dispfb2.FBP = m_screenPage;
	m_fields[0].dispfb2.FBW = m_screenWidth >> 6;
	m_fields[0].dispfb2.PSM = m_screenPsm;
	m_fields[0].dispfb2.DBX = 0;
	m_fields[0].dispfb2.DBY = 1;
	m_fields[0].display2.DX = left;
	m_fields[0].display2.DY = top;
	m_fields[0].display2.MAGV = 0;
	m_fields[0].display2.MAGH = m_desc.m_magnification;
	m_fields[0].display2.DH = m_screenHeight - 2;
	m_fields[0].display2.DW = 2559;
	m_fields[1].dispfb1.FBP = m_screenPage;
	m_fields[1].dispfb1.FBW = m_screenWidth >> 6;
	m_fields[1].dispfb1.PSM = m_screenPsm;
	m_fields[1].dispfb1.DBX = 0;
	m_fields[1].dispfb1.DBY = 1;
	m_fields[1].display1.DX = left;
	m_fields[1].display1.DY = top;
	m_fields[1].display1.MAGV = 0;
	m_fields[1].display1.MAGH = m_desc.m_magnification;
	m_fields[1].display1.DH = m_screenHeight - 2;
	m_fields[1].display1.DW = 2559;
	m_fields[1].dispfb2.FBP = m_screenPage;
	m_fields[1].dispfb2.FBW = m_screenWidth >> 6;
	m_fields[1].dispfb2.PSM = m_screenPsm;
	m_fields[1].dispfb2.DBX = 0;
	m_fields[1].dispfb2.DBY = 0;
	m_fields[1].display2.DX = left;
	m_fields[1].display2.DY = top;
	m_fields[1].display2.MAGV = 0;
	m_fields[1].display2.MAGH = m_desc.m_magnification;
	m_fields[1].display2.DH = m_screenHeight - 1;
	m_fields[1].display2.DW = 2559;
	unk_1C4C = 3;

	m_startTag.Set(DMA_CNT_TAG, 2, 0, VIF_DIRECT_CODE | 2);
	m_startGif.Set(1);
	m_prmodecont.reg = GS_CONTEXT_PRMODECONT;
	m_prmodecont.value = 1;
	uint64 test = TEST_DEPTH(1);
	m_clearTarget.Set(
		0, m_page << 11, m_psm, m_desc.m_width, m_desc.m_height, 0, m_depthPage << 11, m_depthPsm, 1, test, 0);
	m_clearList = CreateRectangleList(
		m_desc.m_width, m_desc.m_height, 0, 0, 0, 0, m_clearTarget.GetOffsetX(), m_clearTarget.GetOffsetY());
	//! FAKE: SetCall for a list that is empty; it gives the number of instructions the compiler's tables need
	m_callClear.SetCall(m_clearList, 0, 0, 0);
	uint32 i;
	test = TEST_DEPTH(2);
	for (i = 0; i < 2; i++)
		m_targets[i].Set(
			i, m_page << 11, m_psm, m_desc.m_width, m_desc.m_height, 0, m_depthPage << 11, m_depthPsm, 1, test, 0);
	m_callScene.Set(DMA_REF_NEXT, 0, 0, 0); // what is drawn comes here
	m_wait.Set(DMA_REF_NEXT, 0, VIF_FLUSHA_CODE, VIF_MARK_CODE | 0xEEEE);
	test = TEST_DEPTH(1);
	m_screenTarget.Set(0, m_screenPage << 11, m_screenPsm, m_screenWidth, m_screenHeight, 0, m_depthPage << 11,
		m_depthPsm, 0, test, 0);

	sDisplayRect source, dest;
	source.x = 0.0f;
	source.y = 0.0f;
	source.w = m_desc.m_width;
	source.h = m_desc.m_height;
	dest.x = 0.0f;
	dest.y = 0.0f;
	dest.w = m_screenWidth;
	dest.h = m_screenHeight;
	m_copyList = CreateTexturedRectangleList(
		&source, &dest, m_screenTarget.GetOffsetX(), m_screenTarget.GetOffsetY(), 0x11C, CRGBA(0xFFFFFFFF));
	m_callCopy.SetCall(m_copyList, 5, 0x80000000, VIF_DIRECT_CODE | 5); // interrupt
	m_copyGif.Set(4);
	m_tex0.reg = GS_TEX0_1;
	uint32 page = (m_page << 11) >> 6;
	uint32 width = m_desc.m_width >> 6;
	// decal: only the colour of the picture
	m_tex0.value = (uint64)m_logHeight << 30 | 1ULL << 35 | (uint64)m_logWidth << 26 | (uint64)m_psm << 20 |
		(uint64)width << 14 | page;
	m_tex1.reg = GS_TEX1_1;
	m_tex1.value = 0x60; // smooth
	m_clamp.reg = GS_CLAMP_1;
	m_clamp.value = 0;
	m_texflush.reg = GS_TEXFLUSH;
	m_texflush.value = 0x42; // any value
	for (i = 0; i < NUM_MARKS; i++)
		m_marks[i].Set(DMA_REF_NEXT, 0, VIF_MARK_CODE | i, 0);
	m_end.Set(DMA_END_TAG, 0, 0, 0);
	unk_1C38 = 0;
}

uint32
GetBytesPerPixel(int32 format) // 0x31F7D0
{
	uint32 size = 0;
	switch (format) {
	case 0: size = 4; break;
	case 1: size = 4; break;
	case 2: size = 2; break;
	}
	return size;
}
