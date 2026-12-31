// The picture that is drawn and the one that is shown, and lists for rectangles. Names ours
#pragma once
#include "display.h"
#include "rgba.h"

int32 GetDrawnPictureAddress();
int32 GetShownPictureAddress();
int32 GetScreenX();  // page of the depth buffer
int32 GetScreenWidth();
int32 GetScreenHeight();
int32 GetPictureFormat();
int32 GetDepthFormat();
void WaitForVU1();
extern int32 gVideoMemoryStart;

struct sGsRegister {
	uint64 value, reg;
};
struct sGsList {
	uint64 dma;
	uint32 vif0, vif1;
	uint64 gif, regs;
	sGsRegister data[1];
}; // DMA tag with the code DIRECT, GIF tag A+D

//! MAYBE: this helper and the next three are ours, whether the original had them is not known
inline uint64
PackXY(uint32 x, uint32 y)
{
	return (uint64)y << 16 | (uint64)x;
}
inline uint64
PackXYZ(uint32 x, uint32 y, uint32 z)
{
	return (uint64)z << 32 | (uint64)y << 16 | (uint64)x;
}
inline uint64
PackColour(uint8 r, uint8 g, uint8 b)
{
	return (uint64)r | ((uint64)b << 16 | (uint64)g << 8);
}
inline uint64
PackGifTag(uint32 num, uint32 eop, uint32 numRegs = 1)
{
	return (uint64)num | (uint64)numRegs << 60 | (uint64)eop << 15;
}

enum { GS_PRIM = 0, GS_RGBAQ = 1, GS_UV = 3, GS_XYZ2 = 5, GS_XYOFFSET_1 = 0x18, GS_XYOFFSET_2 = 0x19 };

sGsList *CreateRectangleList(uint32 width, uint32 height, uint32 a, uint32 b, uint32 g, uint32 r, uint32 x, uint32 y);
sGsList *CreateTexturedRectangleList(
	const sDisplayRect *source, const sDisplayRect *dest, uint32 x, uint32 y, uint64 primitive, CRGBA colour);
void DrawGlow(int32 alpha, int32 logSize, int32 format, CRGBA colour, float shiftX, float shiftY);
void ClearRectangle(uint32 width, uint32 height, uint32 a, uint32 b, uint32 g, uint32 r, uint32 x, uint32 y);
void ClearDepthBuffer(int32 contexts, uint32 mask, bool noDepth);
void DrawFullScreenAlpha(uint32 colour);
void DrawLastPicture(CRGBA colour);
void SoftenPicture();
void SoftenPicture(CRGBA colour);
void ClearDepth();
void DrawRectangle(
	const sDisplayRect *source, const sDisplayRect *dest, uint32 x, uint32 y, uint64 primitive, CRGBA colour);
