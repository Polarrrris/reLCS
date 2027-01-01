// shaders.h : sources of the shaders, only for gfx.cpp
#pragma once
namespace gfx {
extern const char *gFragmentSource, *gScreenVertexSource, *gMeshVertexSource, *gCopyVertexSource, *gCopyFragmentSource;
extern const char *gFlatFragmentSource;  // sprites, see IsFlat in gfx.cpp
extern const char *gSimpleFragmentSource; // the usual cases: see SimplePass in gfx.cpp. The vertices with LIGHT defined
}
