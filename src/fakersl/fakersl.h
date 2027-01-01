// fakersl.h : the display library on librw. What the files of src/fakersl share with each other.
// Game code does not include this; it goes on using display.h, render.h, rsl.h and stages.h, whose functions fakersl
// has as well. The state is that of the original: matrices, shader, vertex format and the registers of the GS
// (SetGSRegister, SetTexture ...). Nothing is sent when the state is set. A draw reads the state and turns it into one
// or two draws of librw (src/rw/gfx.h).
#pragma once
#include "display.h"
#include "render.h"
#include "../rw/gfx.h"

enum { FAKERSL_PICTURE_WIDTH = 640, FAKERSL_PICTURE_HEIGHT = 448 };

// The registers of one context of the GS, as they were set last. Owner: fakersl/Display.cpp
struct sGsContext {
	uint64 test, alpha, zbuf, frame, clamp, tex0, tex1, scissor, xyoffset;
	gfx::Texture *texture;  // the texture that tex0 means (= RslTexture::raster); nil: none. Set by
								// cGSDevice::SetTextureStage and SetTextureInMemory
	gfx::Surface *surface;  // the same, if it is a picture in the memory of the GS
};
struct sGsState {
	sGsContext context[2];
	uint64 fogColour, prim;
};
const sGsState &GetGsState(); // takes over the registers that wait in gaGSRegisters first

// ----- for everything that the game draws in coordinates of the screen: DrawImmediate, PictureEffects, PictureManager,
// Noise ----- One vertex as the GS gets it. x and y are pixels of the picture that is drawn to (0..640, 0..448),
// XYOFFSET is already subtracted.
struct sScreenVertex {
	float x, y;
	uint32 z; // 0 far .. 0xFFFFFF near, as in the depth buffer of the GS
	float s, t, q; // texture coordinates are s / q, t / q; without perspective q = 1. For the register UV: s = u / (16
				   // * width), t likewise
	uint8 r, g, b, a; // 0x80 is 1.0
	uint8 fog; // 255: no fog; only used with PRIM_FGE
};
enum {
	PRIMTYPE_LINE = 1,
	PRIMTYPE_LINESTRIP = 2,
	PRIMTYPE_TRIANGLE = 3,
	PRIMTYPE_TRISTRIP = 4,
	PRIMTYPE_TRIFAN = 5,
	PRIMTYPE_SPRITE = 6
}; // lowest 3 bits of PRIM

// Draws with the state of the context: texture, TEX0 function, TEX1, CLAMP, TEST, ALPHA, ZBUF, FRAME, SCISSOR.
// primitive: as in the register PRIM: type, PRIM_IIP, PRIM_TME, PRIM_FGE, PRIM_ABE; the bit for the context is ignored,
// the argument counts. indices: nil for 0, 1, 2 ...  The data is copied.
void DrawScreenVertices(int32 context, uint32 primitive, const sScreenVertex *vertices, uint32 numVertices,
	const uint16 *indices, uint32 numIndices);

// Vertices in space with the current world, view and projection matrix (Draw3DIndexedPrimitive). Colours: 0x80 is 1.0
void DrawWorldVertices(
	uint32 primitive, const cVertex3D *vertices, uint32 numVertices, const uint16 *indices, uint32 numIndices);

// ----- pictures in the memory of the GS: addresses stay as names for them -----
// SetFrameBuffer(context, address ...) draws to such a picture, SetTextureInMemory(context, ..., address) takes one as
// texture: both work as in the original, also for the picture itself (GetDrawnPictureAddress). A picture is made when
// it is first drawn to. Address as in the functions of display.h: in words, page << 11.
gfx::Surface *GetSurface(uint32 address, uint32 width, uint32 height, bool make);
uint32 WantedEffects(); // gfx::Effect, from the settings
// pixels of the window for the 640 x 448 of the game: large pictures are made with as many
void SetPictureRaster(uint32 width, uint32 height, uint32 samples);

// ----- a frame. Owner: fakersl/DisplayList.cpp -----
// sDisplayList::BeginFrame opens it, EndFrame shows it. gDisplayList is only memory that lives until the end of the
// frame: AllocFromEnd and m_end work; Add, Alloc, AddCall and EndCall must not be used, nobody reads the list.
