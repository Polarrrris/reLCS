#include "picture.h"

// Glow: a small copy of the picture (1 << logSize pixels wide and high) is drawn over the picture three times, each
// time shifted a little, then the copy, coloured with the inverted colour, is added. Called with alpha 64, logSize 9,
// format 0
void
DrawGlow(int32 alpha, int32 logSize, int32 format, CRGBA colour, float shiftX, float shiftY) // 0x1D17D8
{
	uint32 logWidth = 0, logHeight = 0;
	colour.r = 255 - colour.r;
	colour.g = 255 - colour.g;
	colour.b = 255 - colour.b;
	uint32 picture = GetDrawnPictureAddress() << 11;
	uint32 width = GetScreenWidth();
	uint32 height = GetScreenHeight();
	uint32 pictureFormat = GetPictureFormat();
	uint32 depth = GetScreenX() << 11;
	uint32 depthFormat = GetDepthFormat();
	uint32 size = 1 << logSize;
	uint32 pixelSize = format == 2 ? 2 : 4;
	uint32 address = (0x400000 - (pixelSize << (logSize * 2))) >> 2; // at the end of the memory of the GS
	SetFrameBuffer(1, address, size, size, format, 0);
	SetZBuffer(1, depth, depthFormat, 1);

	sDisplayRect source, dest;
	while ((uint32)(1 << logWidth) < width)
		logWidth++;
	while ((uint32)(1 << logHeight) < height)
		logHeight++;
	SetTextureInMemory(1, pictureFormat, width >> 6, logWidth, logHeight, false, picture);
	SetTextureFunction(1, 0);
	SetGSRegister(GS_XYOFFSET_2, 0);
	SetGSRegister(GS_TEST_2, 0x30003);
	SetGSRegister(GS_SCISSOR_2, (uint64)(uint32)(1 << logSize) << 48 | (uint64)(uint32)(1 << logSize) << 16);
	FlushState();
	source.x = 0.0f;
	source.y = 0.0f;
	source.w = width;
	source.h = height;
	dest.x = 0.0f;
	dest.y = 0.0f;
	dest.w = 1 << logSize;
	dest.h = 1 << logSize;
	DrawRectangle(&source, &dest, 0, 0, 0x31C, CRGBA(0xFFFFFFFF));

	SetFrameBuffer(1, picture, width, height, pictureFormat, 0);
	SetTextureInMemory(1, format, 1 << (logSize - 6), logSize, logSize, false, address);
	uint64 scissor = (uint64)height << 48 | (uint64)width << 16;
	SetGSRegister(GS_SCISSOR_2, scissor);
	SetGSRegister(GS_ALPHA_2, PackAlpha(0, 1, 2, 1, (uint32)alpha >> 1)); // picture + (copy - picture) * alpha
	FlushState();
	source.x = shiftX;
	DrawRectangle(&dest, &source, 0, 0, 0x35C, CRGBA(0xFFFFFFFF));
	source.x = shiftX;
	source.y = shiftY;
	DrawRectangle(&dest, &source, 0, 0, 0x35C, CRGBA(0xFFFFFFFF));
	source.y = shiftY;
	source.x = 0.0f;
	DrawRectangle(&dest, &source, 0, 0, 0x35C, CRGBA(0xFFFFFFFF));
	source.x = 0.0f;
	source.y = 0.0f;
	SetGSRegister(GS_ALPHA_2, PackAlpha(0, 2, 2, 1, 0x80)); // picture + copy * 1.0
	FlushState();
	DrawRectangle(&dest, &source, 0, 0, 0x35C, colour);

	SetZBuffer(1, depth, depthFormat, 0);
	SetGSRegister(GS_XYOFFSET_2, (uint64)((0x800 - (height >> 1)) << 4) << 32 | (0x800 - (width >> 1)) << 4);
	SetGSRegister(GS_SCISSOR_2, scissor);
	FlushState();
}
