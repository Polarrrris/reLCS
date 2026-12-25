// fakersl/PictureEffects.cpp : effects over the whole picture and the rectangles for them. The same functions as game/PictureEffects.cpp;
// the state (registers, pictures in the memory of the GS) is set as there, the rectangles go to DrawScreenVertices.
// The original draws strips 32 pixels wide, because the GS is faster then; only SoftenPicture needs them for its picture.
// The two functions that make lists for the movie player are missing: there are no lists here
#include "display.h"
#include "stages.h"
#include "rgba.h"
#include "camera.h"
#include "coronas.h"
#include "lights.h"
#include "render.h"
#include "fakersl.h"

int32 GetDrawnPictureAddress();
int32 GetShownPictureAddress();
int32 GetScreenX();		// page of the depth buffer
int32 GetScreenWidth();
int32 GetScreenHeight();
int32 GetPictureFormat();
int32 GetDepthFormat();
extern int32 gVideoMemoryStart;
extern "C" float atan2f(float, float);

inline CRGBA MakeColour(uint32 rgba) { CRGBA c; c.r = rgba >> 24; c.g = rgba >> 16; c.b = rgba >> 8; c.a = rgba; return c; }

inline uint64 PackAlpha(uint32 a, uint32 b, uint32 c, uint32 d, int8 fix) { return (int64)fix << 32 | (uint64)d << 6 | (uint64)c << 4 | (uint64)b << 2 | (uint64)a; }	// (a - b) * c + d
enum { GS_XYOFFSET_2 = 0x19 };

static void
SetVertex(sScreenVertex *v, float x, float y, uint32 z, float s, float t, CRGBA colour)	// colour: 0x80 is 1.0
{
	v->x = x;
	v->y = y;
	v->z = z;
	v->s = s;
	v->t = t;
	v->q = 1.0f;
	v->r = colour.r;
	v->g = colour.g;
	v->b = colour.b;
	v->a = colour.a;
	v->fog = 255;
}
inline CRGBA HalfColour(const CRGBA &c) { return CRGBA(c.r >> 1, c.g >> 1, c.b >> 1, c.a >> 1); }

// Coordinates of the GS -> pixels of the picture
static void
GetOrigin(int32 context, float *x, float *y)
{
	const uint64 offset = GetGsState().context[context].xyoffset;
	*x = (float)(uint32)(offset & 0xFFFF) * (1.0f / 16.0f);
	*y = (float)(uint32)(offset >> 32 & 0xFFFF) * (1.0f / 16.0f);
}

static void DrawRectangle(const sDisplayRect *source, const sDisplayRect *dest, uint32 x, uint32 y, uint32 primitive, CRGBA colour);

// Glow: a small copy of the picture (1 << logSize pixels wide and high) is drawn over the picture three times, each time shifted a little,
// then the copy, coloured with the inverted colour, is added. Called with alpha 64, logSize 9, format 0
void
DrawGlow(int32 alpha, int32 logSize, int32 format, CRGBA colour, float shiftX, float shiftY)	// 0x1D17D8
{
	colour.r = 255 - colour.r;
	colour.g = 255 - colour.g;
	colour.b = 255 - colour.b;
	uint32 picture = GetDrawnPictureAddress() << 11;
	uint32 width = GetScreenWidth();
	uint32 height = GetScreenHeight();
	uint32 pictureFormat = GetPictureFormat();
	uint32 depth = GetScreenX() << 11;
	uint32 depthFormat = GetDepthFormat();
	uint32 size = 1 << logSize;
	uint32 address = ((uint32)0x400000 - ((format == 2 ? 2 : 4) << (logSize * 2))) >> 2;	// at the end of the memory of the GS
	SetFrameBuffer(1, address, size, size, format, 0);
	SetZBuffer(1, depth, depthFormat, 1);

	sDisplayRect source, dest;
	uint32 logWidth, logHeight;
	for(logWidth = 0; (uint32)(1 << logWidth) < width; logWidth++);
	for(logHeight = 0; (uint32)(1 << logHeight) < height; logHeight++);
	SetTextureInMemory(1, pictureFormat, width >> 6, logWidth, logHeight, false, picture);
	SetTextureFunction(1, 0);
	SetGSRegister(GS_XYOFFSET_2, 0);
	SetGSRegister(GS_TEST_2, 0x30003);
	SetGSRegister(GS_SCISSOR_2, (uint64)(uint32)(1 << logSize) << 16 | (uint64)(uint32)(1 << logSize) << 48);
	FlushState();
	source.x = 0.0f;
	source.y = 0.0f;
	source.w = width;
	source.h = height;
	dest.x = 0.0f;
	dest.y = 0.0f;
	dest.w = dest.h = (float)(1 << logSize);
	DrawRectangle(&source, &dest, 0, 0, PRIMTYPE_TRISTRIP | PRIM_IIP | PRIM_TME, MakeColour(0xFFFFFFFF));

	SetFrameBuffer(1, picture, width, height, pictureFormat, 0);
	SetTextureInMemory(1, format, 1 << (logSize - 6), logSize, logSize, false, address);
	uint64 scissor = (uint64)height << 48 | (uint64)width << 16;
	SetGSRegister(GS_SCISSOR_2, scissor);
	SetGSRegister(GS_ALPHA_2, PackAlpha(0, 1, 2, 1, (uint32)alpha >> 1));	// picture + (copy - picture) * alpha
	FlushState();
	source.x = shiftX;
	DrawRectangle(&dest, &source, 0, 0, PRIMTYPE_TRISTRIP | PRIM_IIP | PRIM_TME | PRIM_ABE, MakeColour(0xFFFFFFFF));
	source.x = shiftX;
	source.y = shiftY;
	DrawRectangle(&dest, &source, 0, 0, PRIMTYPE_TRISTRIP | PRIM_IIP | PRIM_TME | PRIM_ABE, MakeColour(0xFFFFFFFF));
	source.y = shiftY;
	source.x = 0.0f;
	DrawRectangle(&dest, &source, 0, 0, PRIMTYPE_TRISTRIP | PRIM_IIP | PRIM_TME | PRIM_ABE, MakeColour(0xFFFFFFFF));
	source.x = 0.0f;
	SetGSRegister(GS_ALPHA_2, PackAlpha(0, 2, 2, 1, 0x80));	// picture + copy * 1.0
	FlushState();
	source.y = 0.0f;
	DrawRectangle(&dest, &source, 0, 0, PRIMTYPE_TRISTRIP | PRIM_IIP | PRIM_TME | PRIM_ABE, colour);

	SetZBuffer(1, depth, depthFormat, 0);
	SetGSRegister(GS_XYOFFSET_2, (uint64)((0x800 - (height >> 1)) << 4) << 32 | (0x800 - (width >> 1)) << 4);
	SetGSRegister(GS_SCISSOR_2, scissor);
	FlushState();
}

// Draws a rectangle in one colour with context 1; x and y in the coordinates of the GS (centre 0x800)
void
ClearRectangle(uint32 width, uint32 height, uint32 a, uint32 b, uint32 g, uint32 r, uint32 x, uint32 y)
{
	sScreenVertex vertices[4];
	float originX, originY;
	FlushState();
	GetOrigin(0, &originX, &originY);
	const float left = x - originX, top = y - originY;
	const CRGBA colour(r, g, b, a);
	SetVertex(&vertices[0], left, top, 0, 0.0f, 0.0f, colour);
	SetVertex(&vertices[1], left, top + height, 0, 0.0f, 0.0f, colour);
	SetVertex(&vertices[2], left + width, top, 0, 0.0f, 0.0f, colour);
	SetVertex(&vertices[3], left + width, top + height, 0, 0.0f, 0.0f, colour);
	DrawScreenVertices(0, PRIMTYPE_TRISTRIP | PRIM_IIP, vertices, 4, nil, 0);
}

// ---- 0x263FD8
void
ClearDepthBuffer(int32 contexts, uint32 mask, bool noDepth)	// name not good: sets the picture as target again. contexts 1, 2 or both; mask: colours that are written
{
	int32 picture = GetDrawnPictureAddress();
	uint32 width = GetScreenWidth();
	uint32 height = GetScreenHeight();
	int32 depth = GetScreenX();
	uint32 format = GetPictureFormat();
	uint32 depthFormat = GetDepthFormat();
	if(contexts & 1){
		SetZBuffer(0, depth << 11, depthFormat, noDepth);
		SetFrameBuffer(0, picture << 11, width, height, format, ~mask);
	}
	if(contexts & 2){
		SetZBuffer(1, depth << 11, depthFormat, noDepth);
		SetFrameBuffer(1, picture << 11, width, height, format, ~mask);
	}
	FlushState();
}

void
DrawFullScreenAlpha(uint32 colour)	// 0x2640E8
{
	uint32 width = GetScreenWidth();
	uint32 height = GetScreenHeight();
	ClearRectangle(width, height, colour >> 24, colour >> 16 & 0xFF, colour >> 8 & 0xFF, colour & 0xFF, 0x800 - (width >> 1), 0x800 - (height >> 1));
}

// ---- 0x272348
// Draws the picture that is on the screen over the new one, with half of the alpha of the colour: trails
void
DrawLastPicture(CRGBA colour)	// 0x272348
{
	uint32 logWidth = 0, logHeight = 0;
	uint8 r = colour.r >> 1, g = colour.g >> 1, b = colour.b >> 1, a = colour.a >> 1;
	int32 source = GetShownPictureAddress();
	int32 width = GetScreenWidth();
	int32 height = GetScreenHeight();
	uint32 format = GetPictureFormat();
	int32 depth = GetScreenX();
	uint32 depthFormat = GetDepthFormat();
	SetZBuffer(0, depth << 11, depthFormat, 1);
	while((1 << logWidth) < width)
		logWidth++;
	while((1 << logHeight) < height)
		logHeight++;
	SetTextureInMemory(0, format, width >> 6, logWidth, logHeight, false, source << 11);
	SetGSRegister(GS_TEST_1, 0x30003);	// all pixels
	SetGSRegister(GS_ALPHA_1, PackAlpha(0, 1, 2, 1, a));
	FlushState();

	sScreenVertex vertices[4];
	const float scaleS = 1.0f / (1 << logWidth), scaleT = 1.0f / (1 << logHeight);
	const CRGBA half(r, g, b, 0);
	for(int32 i = 0; i != 4; i++){
		const float x = i & 2 ? width : 0.0f;
		const float y = i & 1 ? height : 0.0f;
		SetVertex(&vertices[i], x, y, 0, (x + 0.5f) * scaleS, (y + 0.5f) * scaleT, half);
	}
	DrawScreenVertices(0, PRIMTYPE_TRISTRIP | PRIM_IIP | PRIM_TME | PRIM_ABE, vertices, 4, nil, 0);
	SetZBuffer(0, depth << 11, depthFormat, 0);
	SetGSRegister(GS_TEST_1, 0x50003);
	FlushState();
}

// ---- 0x274910
void
ClearDepth()	// 0x274910: sets the depth buffer to 0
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

// ---- 0x2BA240
static int32 gSoftenPicture = 1;	// 3D7498
static int32 gSoftenStretch = 16;	// 3D749C, these in 1/16 pixels
static int32 gSoftenBottom = 32;	// 3D74A0
static int32 gSoftenU = 15;		// 3D74A4
static int32 gSoftenV = 15;		// 3D74A8

// Draws the picture over itself, moved by nearly a pixel and stretched by one or two: with the filter that softens it
void
SoftenPicture(CRGBA colour)	// 0x2BA280
{
	uint32 logWidth = 0, logHeight = 0;
	uint8 r = colour.r >> 1, g = colour.g >> 1, b = colour.b >> 1;
	int32 source = GetDrawnPictureAddress();
	int32 width = GetScreenWidth();
	int32 height = GetScreenHeight();
	uint32 format = GetPictureFormat();
	int32 depth = GetScreenX();
	uint32 depthFormat = GetDepthFormat();
	SetZBuffer(0, depth << 11, depthFormat, 1);
	while((1 << logWidth) < width)
		logWidth++;
	while((1 << logHeight) < height)
		logHeight++;
	SetTextureInMemory(0, format, width >> 6, logWidth, logHeight, false, source << 11);
	gGSDevice.SetRegion(1, 1, 0, width - 1, 0, height - 1);
	SetGSRegister(GS_TEST_1, 0x50003);
	SetMinFilter(0, 0);
	SetMagFilter(0, 0);
	FlushState();

	enum { MAX_STRIPS = 64 };
	sScreenVertex vertices[(MAX_STRIPS + 1) * 2];
	const uint32 numStrips = Min(width >> 5, (int32)MAX_STRIPS);
	const float step = 512.0f + (float)gSoftenStretch / (float)numStrips;
	const float scaleS = 1.0f / (16 << logWidth), scaleT = 1.0f / (16 << logHeight);
	const float t1 = gSoftenV * scaleT;
	const float t2 = (gSoftenV + (height << 4) + gSoftenBottom) * scaleT;
	const CRGBA half(r, g, b, 0);
	float u = gSoftenU;
	for(uint32 i = 0; i <= numStrips; i++){
		const float s = (int32)u * scaleS;	// cut off to 1/16: without filter this decides which pixel is taken
		SetVertex(&vertices[i * 2], i * 32.0f, 0.0f, 1, s, t1, half);
		SetVertex(&vertices[i * 2 + 1], i * 32.0f, height, 1, s, t2, half);
		u += step;
	}
	DrawScreenVertices(0, PRIMTYPE_TRISTRIP | PRIM_IIP | PRIM_TME, vertices, (numStrips + 1) * 2, nil, 0);
	SetZBuffer(0, depth << 11, depthFormat, 0);
	SetGSRegister(GS_TEST_1, 0x50003);
	SetMinFilter(0, 5);
	SetMagFilter(0, 1);
	gGSDevice.SetWrap(0, 0);
	FlushState();
}

void
SoftenPicture()	// 0x2BA240
{
	float x, y;
	gfx::GetSurfaceScale(GetSurface(GetDrawnPictureAddress() << 11, 0, 0, false), &x, &y);
	if(gSoftenPicture && x == 1.0f && y == 1.0f)	// moves the picture by less than one of its pixels: nothing to do when it has more
		SoftenPicture(CRGBA(255, 255, 255, 255));
}

// ---- 0x2C9288
bool DrawVertices2D(uint32 type, uint32 flags, uint32 num, uint16 *indices, cVertex2D *vertices, int32 context, int32 inPixels);

inline void SetVertexColour(cVertex2D *v, uint32 rgba) { v->r = rgba >> 24; v->g = rgba >> 16; v->b = rgba >> 8; v->a = rgba; }

static void
DrawWholeTexture(int32 left, int32 top, int32 right, int32 bottom)	// 0x2C9288, for pictures without XYOFFSET of their own: the coordinates are those of the GS
{
	cVertex2D vertices[4];
	int16 x1 = left + 0x800;
	int16 y1 = top + 0x800;
	int16 x2 = right + 0x800;
	int16 y2 = bottom + 0x800;
	vertices[0].SetPos(x1, y1); vertices[0].u = 0; vertices[0].v = 0;
	vertices[1].SetPos(x2, y1); vertices[1].u = 0x8000; vertices[1].v = 0;
	vertices[2].SetPos(x1, y2); vertices[2].u = 0; vertices[2].v = 0x8000;
	vertices[3].SetPos(x2, y2); vertices[3].u = 0x8000; vertices[3].v = 0x8000;
	for(int32 i = 0; i != 4; i++){
		SetVertexColour(&vertices[i], 0xFFFFFFFF);
		vertices[i].z = 0;
	}
	DrawVertices2D(4, 0, 4, 0, vertices, 1, 1);
}

static float gReflectionLight1X = 0.20000002f;		// 3D757C, position and size of the two lights, 1.0 is the width of the texture
static float gReflectionLight1Y = 0.0f;		// 3D7580
static float gReflectionLight1Size = 0.7f;	// 3D7584
static float gReflectionLight2X = 0.9f;		// 3D7588
static float gReflectionLight2Y = 0.1f;		// 3D758C
static float gReflectionLight2Size = 0.3f;	// 3D7590

// Makes the texture that the cars reflect: a small copy of the last picture (128 x 128) and two coronas, which move with the direction of the camera
void
MakeEnvironmentTexture()	// 0x2C9378
{
	int32 picture = GetDrawnPictureAddress();
	int32 width = GetScreenWidth();
	int32 height = GetScreenHeight();
	uint32 format = GetPictureFormat();
	int32 depth = GetScreenX();
	uint32 depthFormat = GetDepthFormat();
	GetDisplayState()->environment->MakeTexture(picture << 11, format, width, height, depth, depthFormat, gVideoMemoryStart, 7, 7, 2);

	float angle = Atan2(-TheCamera.GetForward().x, TheCamera.GetForward().y);
	int32 shift = (int32)((angle * (1.0f / TWOPI) + 0.5f) * 128.0f);
	int32 x = gReflectionLight1X * 128.0f;
	int32 y = gReflectionLight1Y * 128.0f;
	int32 size = gReflectionLight1Size * 128.0f;
	int32 shift2 = shift - 128;
	gGSDevice.SetTextureStage((C_Texture*)RslTextureGetRaster(gpCoronaTexture[0]), 1, 0);
	SetGSRegister(GS_ALPHA_2, (uint64)0xFF << 32 | 0x68);	// add
	DrawWholeTexture(shift + x, y, shift + x + size, y + size);
	DrawWholeTexture(shift2 + x, y, shift2 + x + size, y + size);
	x = gReflectionLight2X * 128.0f;
	y = gReflectionLight2Y * 128.0f;
	size = gReflectionLight2Size * 128.0f;
	DrawWholeTexture(shift + x, y, shift + x + size, y + size);
	DrawWholeTexture(shift2 + x, y, shift2 + x + size, y + size);

	SetFrameBuffer(1, picture << 11, width, height, format, 0);
	SetZBuffer(1, depth << 11, depthFormat, 0);
	SetGSRegister(GS_XYOFFSET_2, (uint64)(uint32)((0x800 - (width >> 1)) << 4) | (uint64)(uint32)((0x800 - (height >> 1)) << 4) << 32);
	SetGSRegister(GS_TEST_2, 0x50002);
	gGSDevice.FlushTextures();
}

void unk_2C9700() { MakeEnvironmentTexture(); }	// 0x2C9700, does nothing else

// Draws a part of the texture of context 2 into a rectangle. x and y: origin, in the coordinates of the GS.
// The right edge is cut to a whole pixel as in the original: a shifted rectangle must not reach beyond the picture
static void
DrawRectangle(const sDisplayRect *source, const sDisplayRect *dest, uint32 x, uint32 y, uint32 primitive, CRGBA colour)	// 0x2E75A8
{
	sScreenVertex vertices[4];
	float originX, originY;
	const uint64 tex0 = GetGsState().context[1].tex0;
	const float scaleS = 1.0f / (1 << (uint32)(tex0 >> 26 & 0xF)), scaleT = 1.0f / (1 << (uint32)(tex0 >> 30 & 0xF));
	GetOrigin(1, &originX, &originY);
	const float width = (float)(uint32)(dest->x + dest->w) - dest->x;
	const float sourceWidth = width * source->w / dest->w;
	for(int32 i = 0; i != 4; i++){
		const float right = i & 2 ? 1.0f : 0.0f, bottom = i & 1 ? 1.0f : 0.0f;
		SetVertex(&vertices[i], dest->x + right * width + x - originX, dest->y + bottom * dest->h + y - originY, 0,
		          (source->x + right * sourceWidth + 0.5f) * scaleS, (source->y + bottom * source->h + 0.5f) * scaleT, HalfColour(colour));
	}
	DrawScreenVertices(1, primitive, vertices, 4, nil, 0);
}
