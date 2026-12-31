// Two short functions that stand alone in the original; the name of the file is ours
#include "camera.h"
#include "display.h"
#include "texlist.h"

RslTexture *
RslTextureDestroyDispList(RslTexture *texture, void *data)
{
	return texture;
} // 0x3506A8

void
SetTexture(C_Texture *texture, float scale)
{
	gGSDevice.SetTextureStage(texture, 0, 0);
} // 0x3506C0
