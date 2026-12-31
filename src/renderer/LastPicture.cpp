#include "picture.h"

// Draws the picture that is on the screen over the new one, with half of the alpha of the colour: trails
void
DrawLastPicture(CRGBA colour) // 0x272348
{
	uint32 logWidth = 0, logHeight = 0;
	uint32 r = colour.r >> 1, g = colour.g >> 1, b = colour.b >> 1, a = colour.a >> 1;
	int32 source = GetShownPictureAddress();
	GetDrawnPictureAddress();
	int32 width = GetScreenWidth();
	int32 height = GetScreenHeight();
	uint32 format = GetPictureFormat();
	int32 depth = GetScreenX();
	uint32 depthFormat = GetDepthFormat();
	SetZBuffer(0, depth << 11, depthFormat, 1);
	while ((1 << logWidth) < width)
		logWidth++;
	while ((1 << logHeight) < height)
		logHeight++;
	SetTextureInMemory(0, format, width >> 6, logWidth, logHeight, false, source << 11);
	SetGSRegister(GS_TEST_1, 0x30003); // all pixels
	SetGSRegister(GS_PRIM, 0x15C); // strip, IIP, TME, ABE, FST
	SetGSRegister(GS_ALPHA_1, PackAlpha(0, 1, 2, 1, a));
	FlushState();

	uint32 numStrips = width >> 5;
	uint32 num = (numStrips + 1) * 6;
	sGsList *list = (sGsList *)gDisplayList.Alloc(num * 16 + 0x20);
	//! MAYBE: calculated before the list is written, needed for the match
	uint32 direct = (num + 1) | 0x51000000; // DIRECTHL
	list->dma = (num + 1) | 0x10000000;
	list->vif0 = 0;
	list->vif1 = direct;
	list->gif = PackGifTag(num, 1);
	list->regs = 0xE;
	int32 left = 0x800 - (width >> 1);
	int32 top = 0x800 - (height >> 1);
	sGsRegister *p = list->data;
	//! MAYBE: a variable of its own is needed for the match
	uint32 v1 = 8;
	uint32 y1 = top << 4;
	uint32 y2 = (top + height) << 4;
	uint32 v2 = (height << 4) + 8;
	uint64 rgba = PackColour(r, g, b);
	uint32 u = 8;
	for (uint32 i = 0; i <= numStrips; i++, u += 32 << 4) {
		uint32 x = (left + i * 32) << 4;
		p[i * 6 + 0].reg = GS_UV;
		p[i * 6 + 0].value = PackXY(u, v1);
		p[i * 6 + 1].reg = GS_RGBAQ;
		p[i * 6 + 1].value = rgba;
		p[i * 6 + 2].reg = GS_XYZ2;
		p[i * 6 + 2].value = PackXY(x, y1);
		p[i * 6 + 3].reg = GS_UV;
		p[i * 6 + 3].value = PackXY(u, v2);
		p[i * 6 + 4].reg = GS_RGBAQ;
		p[i * 6 + 4].value = rgba;
		p[i * 6 + 5].reg = GS_XYZ2;
		p[i * 6 + 5].value = PackXY(x, y2);
	}
	SetZBuffer(0, depth << 11, depthFormat, 0);
	SetGSRegister(GS_TEST_1, 0x50003);
	FlushState();
	WaitForVU1();
}
