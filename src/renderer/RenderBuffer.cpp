// Buffers for vertices and indices that the effects fill, as RenderBuffer.cpp in Vice City
#include "render.h"

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int32 TempBufferIndicesStored;	// 0x3D9AB0
int32 TempBufferVerticesStored;	// 0x3D9AB4
cVertex3D TempVertexBuffer[512];	// 0x6239E0
uint16 TempBufferRenderIndexList[1024];	// 0x6279E0
