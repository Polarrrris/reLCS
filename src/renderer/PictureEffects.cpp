// Effects over the whole picture and the two functions that draw rectangles for them. All names ours.
// Rectangles are drawn in strips 32 pixels wide: that is the size of the pages of the texture memory, the GS is faster
// then
#include "picture.h"
#include "stages.h"
#include "camera.h"
#include "coronas.h"
#include "lights.h"
#include "render.h"

extern "C" float atan2f(float, float);

static int32 gSoftenPicture = 1; // 3D7498
static int32 gSoftenStretch = 16; // 3D749C, these in 1/16 pixels
static int32 gSoftenBottom = 32; // 3D74A0
static int32 gSoftenU = 15; // 3D74A4
static int32 gSoftenV = 15; // 3D74A8

//! MAYBE: this helper and the next three are ours, whether the original had them is not known
inline uint8
GetGSRed(const CRGBA &c)
{
	return GS_COLOUR(c.r);
}
inline uint8
GetGSGreen(const CRGBA &c)
{
	return GS_COLOUR(c.g);
}
inline uint8
GetGSBlue(const CRGBA &c)
{
	return GS_COLOUR(c.b);
}

inline void
GetScreenOrigin(int32 width, int32 height, int32 &left, int32 &top)
{
	left = 0x800 - (width >> 1);
	top = 0x800 - (height >> 1);
}

void
SoftenPicture() // 0x2BA240
{
	if (gSoftenPicture)
		SoftenPicture(CRGBA(255, 255, 255, 255));
}

// Draws the picture over itself, moved by nearly a pixel and stretched by one or two: with the filter that softens it
void
SoftenPicture(CRGBA colour) // 0x2BA280
{
	uint32 logWidth = 0, logHeight = 0;
	uint32 r = GetGSRed(colour), g = GetGSGreen(colour), b = GetGSBlue(colour);
	int32 source = GetDrawnPictureAddress();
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
	gGSDevice.SetRegion(1, 1, 0, width - 1, 0, height - 1);
	SetGSRegister(GS_TEST_1, 0x50003);
	SetGSRegister(GS_PRIM, 0x11C); // strip, IIP, TME, FST
	SetMinFilter(0, 0);
	SetMagFilter(0, 0);
	FlushState();

	uint32 numStrips = width >> 5;
	uint32 num = (numStrips + 1) * 6;
	sGsList *list = (sGsList *)gDisplayList.Alloc(num * 16 + 0x20);
	//! MAYBE: calculated before the list is written, needed for the match
	uint32 direct = (num + 1) | 0x51000000;
	list->dma = (num + 1) | 0x10000000;
	list->vif0 = 0;
	list->vif1 = direct;
	list->gif = PackGifTag(num, 1);
	list->regs = 0xE;
	int32 left, top;
	GetScreenOrigin(width, height, left, top);
	sGsRegister *p = list->data;
	float step = 512.0f;
	step += (float)gSoftenStretch / (float)numStrips;
	uint32 v1 = gSoftenV;
	uint32 v2 = gSoftenV + (height << 4) + gSoftenBottom;
	uint32 y1 = top << 4;
	uint32 y2 = (top + height) << 4;
	uint32 x = left << 4;
	uint64 rgba = PackColour(r, g, b);
	float u = gSoftenU;
	for (uint32 i = 0; i <= numStrips; i++) {
		uint32 iu = (int32)u;
		p[0].reg = GS_UV;
		p[0].value = PackXY(iu, v1);
		p[1].reg = GS_RGBAQ;
		p[1].value = rgba;
		p[2].reg = GS_XYZ2;
		p[2].value = PackXYZ(x, y1, 1);
		p[3].reg = GS_UV;
		p[3].value = PackXY(iu, v2);
		p[4].reg = GS_RGBAQ;
		p[4].value = rgba;
		p[5].reg = GS_XYZ2;
		p[5].value = PackXYZ(x, y2, 1);
		x += 32 << 4;
		u += step;
		p += 6;
	}
	FlushState();
	WaitForVU1();
	SetZBuffer(0, depth << 11, depthFormat, 0);
	SetGSRegister(GS_TEST_1, 0x50003);
	SetGSRegister(GS_PRIM, 0x15C);
	SetMinFilter(0, 5);
	SetMagFilter(0, 1);
	gGSDevice.SetWrap(0, 0);
	FlushState();
	WaitForVU1();
}
