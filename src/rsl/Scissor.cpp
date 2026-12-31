#include "display.h"

void SetScissor(int32 x, int32 y, int32 w, int32 h); // 144dc0, name ours: in the size of the PSP

// from the size of the PSP's screen to ours
void
SetScissor(int32 x, int32 y, int32 w, int32 h) // 0x144DC0
{
	sDisplayRect rect;
	rect.x = x * (640.0f / 480.0f);
	rect.y = y * (448.0f / 272.0f);
	rect.h = h * (448.0f / 272.0f);
	rect.w = w * (640.0f / 480.0f);
	SetScissor(0, &rect);
	SetScissor(1, &rect);
	FlushState();
}
