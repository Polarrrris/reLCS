// WindowRows.cpp: whether the program fills the screen, and the shape and the resolution of its picture
#pragma once
#include "types.h"
enum { MAX_RESOLUTIONS = 14 };
bool IsWindowFixed(); // handhelds without a desktop: there is nothing to choose
bool IsFullScreen();
void SetFullScreen(bool on);
void SetShape(int32 shape); // SHAPE_..., and the nearest resolution of it
int32 NumResolutions(); // of this shape
int32 ResolutionIndex();
void SetResolutionIndex(int32 index);
bool GetResolution(int32 index, uint32 *width, uint32 *height);
void FirstWindowSize(); // when nothing was chosen yet: of the shape of the screen
// for PictureManager.cpp
void FitShape(uint32 *width, uint32 *height);
void GetDrawnSize(uint32 shownWidth, uint32 shownHeight, uint32 *width, uint32 *height);
