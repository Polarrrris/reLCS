// wholecity.h : what cWorldStream (renderer/WorldStream.cpp) and WorldModels.cpp need of WholeCity.cpp
#pragma once
#include "worldstream.h"
void WholeCityLevel(cWorldStream *stream);
bool IsWholeCityDrawn(cWorldStream *stream); // makes it the first time
void UpdateWholeCity(cWorldStream *stream); // once a tick
// its resources in the place of those of the level while it is drawn; old: what the first call has returned
sResource *SetWholeCityResources(cWorldStream *stream, sResource *old);
bool IsOfWholeCity(const sResource *resource);
// the next one that can be seen, nil: no more. i: -1 at first
sInstance *NextOfWholeCity(int32 pass, int32 *i, RslV4 *bound);
