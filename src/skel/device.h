// The graphics device as skel sees it: part of rw/gfx.h. While the render layer has no gfx.cpp, EmptyDevice.cpp opens
// librw and shows an empty picture (CMakeLists.txt sets LCS_EMPTY_DEVICE)
#pragma once
#ifndef LCS_EMPTY_DEVICE
#include "gfx.h"
#else
namespace gfx {
struct Surface;
struct InitParams {
	const char *title;
	unsigned int width, height;
};
bool Init(const InitParams &params); // opens the window
void Shutdown();
void EndFrame(Surface *picture);
}
#endif
