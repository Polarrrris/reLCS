#include "picture.h"

void
ClearDepth() // 0x274910: sets the depth buffer to 0
{
	uint32 picture = GetDrawnPictureAddress() << 11;
	uint32 width = GetScreenWidth();
	uint32 height = GetScreenHeight();
	uint32 format = GetPictureFormat();
	uint32 depth = GetScreenX() << 11;
	uint32 depthFormat = GetDepthFormat();
	SetFrameBuffer(0, picture, width, height, format, 0xFFFFFFFF);
	SetZBuffer(0, depth, depthFormat, 0);
	SetGSRegister(GS_TEST_1, 0x30002);
	FlushState();
	ClearRectangle(width, height, 0, 0, 0, 0, 0x800 - (width >> 1), 0x800 - (height >> 1));
	SetFrameBuffer(0, picture, width, height, format, 0);
	SetZBuffer(0, depth, depthFormat, 0);
	FlushState();
}
