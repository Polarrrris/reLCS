// The registers of the target, and a rectangle over the whole screen. Names ours
#include "picture.h"

void
ClearDepthBuffer(int32 contexts, uint32 mask, bool noDepth) // name not good: sets the picture as target again. contexts
															// 1, 2 or both; mask: colours that are written
{
	int32 picture = GetDrawnPictureAddress();
	uint32 width = GetScreenWidth();
	uint32 height = GetScreenHeight();
	int32 depth = GetScreenX();
	uint32 format = GetPictureFormat();
	uint32 depthFormat = GetDepthFormat();
	if (contexts & 1) {
		SetZBuffer(0, depth << 11, depthFormat, noDepth);
		SetFrameBuffer(0, picture << 11, width, height, format, ~mask);
	}
	if (contexts & 2) {
		SetZBuffer(1, depth << 11, depthFormat, noDepth);
		SetFrameBuffer(1, picture << 11, width, height, format, ~mask);
	}
	FlushState();
}

void
DrawFullScreenAlpha(uint32 colour) // 0x2640E8
{
	uint32 width = GetScreenWidth();
	uint32 height = GetScreenHeight();
	uint32 x = 0x800 - (width >> 1);
	uint32 y = 0x800 - (height >> 1);
	ClearRectangle(width, height, colour >> 24, colour >> 16 & 0xFF, colour >> 8 & 0xFF, colour & 0xFF, x, y);
}
