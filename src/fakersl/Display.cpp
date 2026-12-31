// Display.cpp : the state of the display library (Display.cpp of the original), without a list: the functions set
// variables, a draw reads them. Registers of the GS wait in gaGSRegisters as in the original, because game code writes
// them there; GetGsState takes them over
#include "vumath.h"
#include "display.h"
#include "matrix.h"
#include "rsl.h"
#include "draw.h"
#include "native.h"
#include "replay.h"

void VuSetPlanes(uint32 program, const cVuMatrix *planes); // VuMath.cpp: the tests of visibility
void VuSetMatrix(uint32 program, const cVuMatrix *matrix);
void VuTestSphere(uint32 program, const CVuVector *sphere, int32 *outside, int32 *inside);
void VuTestBox(uint32 program, const CVuVector *box, int32 *outside, int32 *inside);
enum {
	VU0_TEST_SPHERE = 0x180,
	VU0_TEST_SPHERE2 = 0x182,
	VU0_TEST_BOX = 0x19D,
	VU0_TEST_BOX2 = 0x19F,
	VU0_SET_PLANES = 0x1C6,
	VU0_SET_VIEW = 0x1D3,
	VU0_SET_WORLD = 0x1D7
}; // addresses there
void InitCharTables();
int32 GetDrawnPictureAddress();
int32 GetScreenX(); // page of the depth buffer
void ScaleV4(RslV4 *v, float f);

struct sFrustum {
	float width, height, nearZ, farZ;
};

int32 gNumGSRegisters = 0;
tGSRegister gaGSRegisters[256];
static sGsState gGs;
static uint64 gTex0[2], gTex1[2];
static bool gTex0Dirty[2], gTex1Dirty[2]; // changed since the last draw: only then the registers are written again
static gfx::Texture *gTexture[2];
static uint32 gTextureAddress[2] = { 0xFFFFFFFF,
	0xFFFFFFFF }; // of a picture in the memory of the GS; address 0 is one as well
static const uint32 NO_PICTURE = 0xFFFFFFFF;
static uint32 gPrimitive[2] = { PRIM_IIP | 4, PRIM_IIP | 4 };
static cShader *gShader, *gDefaultShader;
static uint32 gMaterialColour = 0x80808080;
static bool gClipping = true, gFog;
static int32 gNoFogInCutscene;
static float gFogScale, gFogOffset;
static cTextureMatrix gTextureMatrix;
static RslV3 gPositionScale, gPositionOffset;
static cVuMatrix gWorldMatrix, gViewMatrix, gProjectionMatrix, gViewportMatrix, gIdentity;
static cVuMatrix gViewToScreen, gProjectionToScreen;
static const RslMatrix *gWorldPtr;
static CVuVector gViewAxes[3], gViewPosition, gViewOffset;
static sFrustum gFrustum = { 1.0f, 1.0f, 10.0f, 1000.0f };
static sDisplayRect gViewport = { 0.0f, 0.0f, 640.0f, 480.0f };
static float gViewportOffsetX = 1728.0f, gViewportOffsetY = 1824.0f;
static RslV2 gGuardBand;
static float gDepthNear[2] = { 0.01f, 0.01f }, gDepthFar[2] = { 0.99f, 0.99f }; // second value: with offset
static int32 gDepthOffset, gDepthBits = 24;
static uint32 gCullingDirty = 7; // 1 projection, 2 view, 4 world
static int32 gVisibility;
static int32 gTextureSpace;
bool cVertex2D::fine;

void
InitDisplay()
{
	ReserveHeapOfDisplay();
	cStageList *stages = new cStageList;
	gDefaultShader = new cShader(stages); // position and texture coordinates
	gDefaultShader->Begin();
	gDefaultShader->End();
	gWorldMatrix.SetIdentity();
	gViewMatrix.SetIdentity();
	gIdentity.SetIdentity();
	gTextureMatrix.Set(1.0f, 0.0f, 1.0f, 0.0f);
	SetPositionRange(1.0f, 1.0f, 1.0f);
	SetShader(gDefaultShader);
	InitCharTables();
}

void
SetDrawBuffers(const int32 *texture, const int32 *, const int32 *, const int32 *)
{
	ResetGSState();
	if (texture)
		gTextureSpace = texture[0];
	gWorldPtr = nil;
}

void
ClearDrawDisplayListVerts()
{
}
void
WaitForVU1()
{
}
void
unk_2A1920()
{
}

// ----- matrices
void
SetWorldMatrix2(CMatrix &matrix)
{
	gWorldMatrix = (cVuMatrix &)matrix;
#ifdef __SANITIZE_ADDRESS__ // CMatrix does not fill the 4th numbers by itself; left as they were they pull the model
							// across the picture
	if (gWorldMatrix.right.w != 0.0f || gWorldMatrix.up.w != 0.0f || gWorldMatrix.at.w != 0.0f ||
		gWorldMatrix.pos.w != 1.0f)
		printf("MATRIX not filled: %g %g %g %g from %p\n", gWorldMatrix.right.w, gWorldMatrix.up.w, gWorldMatrix.at.w,
			gWorldMatrix.pos.w, __builtin_return_address(0));
#endif
	gWorldPtr = nil;
	gCullingDirty |= 4;
}

void
SetClipMatrix(const CMatrix *matrix, const CVector *viewOffset)
{
	const CVuVector *m = (const CVuVector *)matrix;
	gWorldMatrix.right = m[0];
	gWorldMatrix.up = m[1];
	gWorldMatrix.at = m[2];
	gWorldMatrix.pos = m[3] + *(const CVuVector *)viewOffset;
	gWorldMatrix.right.w = gWorldMatrix.up.w = gWorldMatrix.at.w = 0.0f;
	gWorldMatrix.pos.w = 1.0f;
	gWorldPtr = nil;
	gCullingDirty |= 4;
}

void
SetWorldMatrix(const RslMatrix *matrix)
{
	if (matrix != gWorldPtr) { // as in the original: the same matrix with other contents is not noticed
		gWorldPtr = matrix;
		gWorldMatrix = *(const cVuMatrix *)matrix;
		gCullingDirty |= 4;
	}
}

void
SetSkinWorldMatrix()
{
	SetWorldMatrix((const RslMatrix *)&gIdentity);
}

void
#ifndef GTA_VCS
SetViewMatrix(const CVuVector *axes, const CVuVector *position,
	const CVector
		&offset) // offset: in position already. (Not gCurrentViewOffs: cWorldStream::Render sets that afterwards)
#else /* GTA_VCS */
SetViewMatrix(const CVuVector *axes, const CVuVector *position)
#endif /* GTA_VCS */
{
	cVuMatrix rotation, translation;
	for (int32 i = 0; i < 3; i++)
		gViewAxes[i] = CVuVector(axes[i].x, axes[i].y, axes[i].z, 0.0f);
	gViewPosition = CVuVector(position->x, position->y, position->z, 1.0f);
#ifndef GTA_VCS
	gViewOffset = CVuVector(offset.x, offset.y, offset.z, 0.0f);
#else /* GTA_VCS */
	gViewOffset = CVuVector(gCurrentViewOffs.x, gCurrentViewOffs.y, gCurrentViewOffs.z, 0.0f);
#endif /* GTA_VCS */
	rotation.SetIdentity();
	translation.SetTranslate((const CVector &)(const RslV3 &)(-1.0f * *position));
	rotation.SetRow(1, axes[0].x, axes[0].y, axes[0].z, 0.0f);
	rotation.SetRow(2, axes[1].x, axes[1].y, axes[1].z, 0.0f);
	rotation.SetRow(3, axes[2].x, axes[2].y, axes[2].z, 0.0f);
	gViewMatrix = rotation * translation;
	gCullingDirty |= 2;
}

void
SetProjection(float width, float height, float nearZ, float farZ)
{
	gFrustum.width = width;
	gFrustum.height = height;
	gFrustum.nearZ = nearZ;
	gFrustum.farZ = farZ;
	gProjectionMatrix.SetProjection(nearZ, farZ, width, height);
	gCullingDirty |= 1;
}

void
SetViewport(const sDisplayRect *rect, int32 depthBits, float offsetX, float offsetY)
{
	float maxZ = (1 << depthBits) - 1;
	float nearZ = -gDepthNear[gDepthOffset] * maxZ + maxZ; // the depth buffer is turned round: near is large
	float farZ = -gDepthFar[gDepthOffset] * maxZ + maxZ;
	gViewport = *rect;
	gDepthBits = depthBits;
	gViewportOffsetX = offsetX;
	gViewportOffsetY = offsetY;
	gViewportMatrix.SetViewport(nearZ * (1.0f / 16.0f), farZ * (1.0f / 16.0f), rect, offsetX,
		offsetY); // the last 4 of the 24 bits are lost on the way to the GS
	float x = offsetX + rect->x + rect->w * 0.5f;
	float y = offsetY + rect->y + rect->h * 0.5f;
	gGuardBand.x = rect->w * 0.5f / (x < 2048.0f ? x : 4096.0f - x);
	gGuardBand.y = rect->h * 0.5f / (y < 2048.0f ? y : 4096.0f - y);
	SetScissor(0, rect);
	SetScissor(1, rect);
	gCullingDirty |= 1;
}

static void
UpdateViewport()
{
	SetViewport(&gViewport, gDepthBits, gViewportOffsetX, gViewportOffsetY);
}

void
SetDepthRange(float nearZ, float farZ)
{
	gDepthNear[1] = nearZ;
	gDepthFar[1] = farZ;
	UpdateViewport();
}

void
EnableDepthOffset(bool on)
{
	gDepthOffset = on ? 1 : 0;
	UpdateViewport();
}

void
SetPositionRange(float x, float y, float z) // positions are 16 bit numbers for -x to x
{
	gPositionScale.x = (x + x) / 65535.0f;
	gPositionScale.y = (y + y) / 65535.0f;
	gPositionScale.z = (z + z) / 65535.0f;
	gPositionOffset.x = -x + gPositionScale.x * 32768.0f;
	gPositionOffset.y = -y + gPositionScale.y * 32768.0f;
	gPositionOffset.z = -z + gPositionScale.z * 32768.0f;
}

const cVuMatrix &
GetWorldMatrix()
{
	return gWorldMatrix;
}

cVuMatrix
GetPictureMatrix(int32 context)
{
	cVuMatrix viewport = gViewportMatrix;
	uint64 offset = GetGsState().context[context].xyoffset;
	viewport.pos.x -= (offset & 0xFFFF) / 16.0f;
	viewport.pos.y -= (offset >> 32 & 0xFFFF) / 16.0f;
	return viewport * gProjectionMatrix;
}

void
GetView(sView *v)
{
	uint64 offset = GetGsState().context[0].xyoffset;
	v->viewport = gViewportMatrix;
	v->viewport.pos.x -= (offset & 0xFFFF) / 16.0f;
	v->viewport.pos.y -= (offset >> 32 & 0xFFFF) / 16.0f;
	for (int32 i = 0; i < 3; i++)
		v->axes[i] = gViewAxes[i];
	v->position = gViewPosition;
	v->offset = gViewOffset;
	v->width = gFrustum.width;
	v->height = gFrustum.height;
	v->nearZ = gFrustum.nearZ;
	v->farZ = gFrustum.farZ;
}

static cVuMatrix
MakeViewMatrix(const CVuVector *axes, const CVuVector &position)
{
	cVuMatrix rotation, translation;
	rotation.SetIdentity();
	translation.SetTranslate((const CVector &)(const RslV3 &)(-1.0f * position));
	for (int32 i = 0; i < 3; i++)
		rotation.SetRow(i + 1, axes[i].x, axes[i].y, axes[i].z, 0.0f);
	return rotation * translation;
}

void
GetScreenMatrix(cVuMatrix *out, const sView &v)
{
	cVuMatrix projection;
	projection.SetProjection(v.nearZ, v.farZ, v.width, v.height);
	*out = v.viewport * projection * MakeViewMatrix(v.axes, v.position);
}

void
GetPointMatrix(cVuMatrix *toScreen, float *limit, float *factor, const sView &v)
{
	cVuMatrix projection, viewport;
	projection.SetProjection(v.nearZ, v.farZ, v.width, v.height);
	float maxZ = (1 << gDepthBits) - 1;
	viewport.SetViewport(-gDepthNear[0] * maxZ + maxZ, -gDepthFar[0] * maxZ + maxZ, &gViewport, 0.0f, 0.0f);
	cVuMatrix all = viewport * projection;
	*limit = all.at.z;
	*factor = all.pos.z;
	*toScreen = all *
		MakeViewMatrix(
			v.axes, CVuVector(v.position.x - v.offset.x, v.position.y - v.offset.y, v.position.z - v.offset.z, 1.0f));
}

void
UpdateViewProjection()
{
	cVuMatrix projection, viewport;
	projection.SetProjection(gFrustum.nearZ, gFrustum.farZ, gFrustum.width, gFrustum.height);
	float maxZ = (1 << gDepthBits) - 1;
	viewport.SetViewport(
		-gDepthNear[gDepthOffset] * maxZ + maxZ, -gDepthFar[gDepthOffset] * maxZ + maxZ, &gViewport, 0.0f, 0.0f);
	gViewToScreen = viewport * projection * gViewMatrix;
	gProjectionToScreen = viewport * projection;
}

void
RslCameraProjectPoint(float x, float y, float z, float *outX, float *outY, float *outW, float *outZ)
{
	CVuVector v(x, y, z, 1.0f);
	v = gViewToScreen * v;
	*outW = v.w;
	if (v.w <= 0.0f) {
		*outX = *outY = *outZ = *outW = 0.0f;
	} else {
		ScaleV4((RslV4 *)&v, 1.0f / v.w);
		*outX = v.x;
		*outY = v.y;
		*outZ = v.z;
	}
}

uint32
RslCalcScreenZ(float z)
{
	return (uint32)((gProjectionToScreen.at.z * z + gProjectionToScreen.pos.z) / (gProjectionToScreen.at.w * z));
}

// ----- vertex program
void
SetShader(cShader *shader)
{
	gShader = shader;
}
cShader *
GetCurrentShader()
{
	return gShader;
}
void
SetVertexFormat(int32)
{
}  // a mesh knows its format
void
SetBatchMode(int32)
{
}
void
SetClipping(bool on)
{
	gClipping = on;
} // the card always cuts
bool
IsClipping()
{
	return gClipping;
}
void
SetMaterialColour(uint32 colour)
{
	gMaterialColour = colour;
}
void
SetLightsDirty()
{
}
void
ClearDirty(uint32)
{
}
void
FlushConstants()
{
}
void
Draw3DSetTextureMatrix(const cTextureMatrix *matrix)
{
	gTextureMatrix = *matrix;
}

void
SetDirty(uint32 flags) // everything else counts as sent
{
	if (flags & DIRTY_TEX0)
		gTex0Dirty[0] = true;
	if (flags & DIRTY_TEX1)
		gTex1Dirty[0] = true;
}

extern "C" int strncmp(const char *a, const char *b, size_t n) throw();
void
SetCutsceneName(const char *name)
{
	gNoFogInCutscene = strncmp(name, "HOMSWET", 8) == 0;
} // no fog in this cutscene
void
ClearCutsceneName()
{
	gNoFogInCutscene = false;
}

void
EnableFog(int32 context, bool on)
{
	if (gNoFogInCutscene)
		on = false;
	if (on != gFog) {  // one flag for both contexts, as in the original
		gFog = on;
		SetPrimitiveBits(context, PRIM_FGE, on);
	}
}

void
SetFogRange(float start, float end)
{
	float range = end - start;
	gFogScale = -255.0f / range;
	gFogOffset = (start / range + 1.0f) * 255.0f;
}

void
SetPrimitive(int32 context, uint32 bits)
{
	gPrimitive[context] = context == 0 ? bits & ~PRIM_CTXT : bits | PRIM_CTXT;
}

void
SetPrimitiveBits(int32 context, uint32 bits, int32 on)
{
	SetPrimitive(context, on ? gPrimitive[context] | bits : gPrimitive[context] & ~bits);
}

uint32
GetPrimitiveBits(int32 context)
{
	return gPrimitive[context];
}

// ----- registers
void
SetFogColour(uint32 colour) // the register has red in the lowest byte
{
	SetGSRegister((uint64)GS_FOGCOL, (colour & 0xFF) << 16 | (colour & 0xFF00) | (colour >> 16 & 0xFF));
}

void
SetScissor(int32 context, const sDisplayRect *rect)
{
	uint32 x0 = (uint32)(rect->x);
	uint32 y0 = (uint32)(rect->y);
	uint32 x1 = (uint32)(rect->x + rect->w - 1.0f);
	uint32 y1 = (uint32)(rect->y + rect->h - 1.0f);
	SetGSRegister((uint64)(context == 0 ? GS_SCISSOR_1 : GS_SCISSOR_2),
		(uint64)y1 << 48 | (uint64)y0 << 32 | (uint64)x1 << 16 | x0);
}

void
SetFrameBuffer(int32 context, uint32 address, uint32 width, uint32 height, uint32 format, uint32 mask)
{
	sDisplayRect rect = { 0.0f, 0.0f, (float)width, (float)height };
	GetSurface(address, width, height, false); // remembers the size
	SetGSRegister((uint64)(context == 0 ? GS_FRAME_1 : GS_FRAME_2),
		(uint64)(format << 24) | (uint64)mask << 32 | (width >> 6) << 16 | address >> 11);
	SetScissor(context, &rect);
}

void
SetZBuffer(int32 context, uint32 address, uint32 format, uint32 mask)
{
	SetGSRegister((uint64)(context == 0 ? GS_ZBUF_1 : GS_ZBUF_2),
		(uint64)mask << 32 | (uint64)(format & 0xF) << 24 | address >> 11);
}

uint64
GetTex0(int32 context)
{
	return gTex0[context];
}

static void
ChangeTex0(int32 context, uint64 mask, uint64 bits)
{
	if ((gTex0[context] & mask) != bits) {
		gTex0[context] = gTex0[context] & ~mask | bits;
		gTex0Dirty[context] = true;
	}
}

static void
ChangeTex1(int32 context, uint64 mask, uint64 bits)
{
	if ((gTex1[context] & mask) != bits) {
		gTex1[context] = gTex1[context] & ~mask | bits;
		gTex1Dirty[context] = true;
	}
}

void
SetTextureFunction(int32 context, uint32 function)
{
	ChangeTex0(context, 3ULL << 35, (uint64)function << 35);
}
void
SetMinFilter(int32 context, uint32 filter)
{
	ChangeTex1(context, 7 << 6, filter << 6);
}
void
SetMagFilter(int32 context, uint32 filter)
{
	ChangeTex1(context, 1 << 5, filter << 5);
}
void
SetTextureMipmaps(int32 context, int32 num)
{
	ChangeTex1(context, 7 << 2, (uint32)(num - 1) << 2);
}

void
SetMipmapBias(int32 context, uint32 l, uint32 k, uint32 fixed)
{
	ChangeTex1(context, 0xFFFULL << 32 | 3 << 19 | 1, (uint64)(k & 0xFFF) << 32 | (uint64)l << 19 | fixed);
}

bool
IsMipmapBiasNew()
{
	return gTex1Dirty[0];
} // WorldModels.cpp

float
Log2(float x) // as in the original: exponent plus a polynomial for the mantissa
{
	int32 bits;
	memcpy(&bits, &x, 4);
	int32 mantissa = bits & ~0x3F800000 | 0x3F800000;
	int32 exponent = (bits >> 23 & 0x7F) - 127; // only 7 bits: wrong for 2.0 and more
	memcpy(&x, &mantissa, 4);
	CVuVector powers(x * x * x, x * x, x, 1.0f), coefficients(0.15400505f, -1.0349731f, 3.0270138f, -2.1460390f);
	return (float)exponent + DotProduct4(powers, coefficients);
}

// A picture that is in the memory of the GS already
void
SetTextureInMemory(
	int32 context, uint32 format, uint32 bufferWidth, uint32 logWidth, uint32 logHeight, bool alpha, uint32 address)
{
	gTexture[context] = nil;
	gTextureAddress[context] = address;
	gTex0[context] = gTex0[context] & ~0x7FFFFFFFFULL | (uint64)logHeight << 30 | (uint64)alpha << 34 |
		(uint64)logWidth << 26 | (uint64)format << 20 | (uint64)bufferWidth << 14 | address >> 6;
	gTex0Dirty[context] = true;
	SetTextureMipmaps(context, 1);
}

void
ResetGSState()
{
	gTexture[0] = gTexture[1] = nil;
	gTextureAddress[0] = gTextureAddress[1] = NO_PICTURE;
}
void
SetTextureScissor(int32 address)
{
	gTextureSpace = address;
}
int32
GetTextureScissor()
{
	return gTextureSpace;
}

// Empties the queue of SetGSRegister (display.h), which has 256 places and no check. Every draw does it; who sets
// registers in a loop without drawing calls it there
void
TakeGSRegisters()
{
	for (int32 i = 0; i < gNumGSRegisters; i++) {
		uint64 value = gaGSRegisters[i].value;
		uint32 reg = gaGSRegisters[i].reg;
		sGsContext *c = gGs.context;
		switch (reg) {
		case GS_TEX0_1:
		case GS_TEX0_2: c[reg - GS_TEX0_1].tex0 = value; break;
		case GS_CLAMP_1:
		case GS_CLAMP_2: c[reg - GS_CLAMP_1].clamp = value; break;
		case GS_TEX1_1:
		case GS_TEX1_2: c[reg - GS_TEX1_1].tex1 = value; break;
		case 0x18:
		case 0x19: c[reg - 0x18].xyoffset = value; break;
		case GS_FOGCOL: gGs.fogColour = value; break;
		case GS_SCISSOR_1:
		case GS_SCISSOR_2: c[reg - GS_SCISSOR_1].scissor = value; break;
		case GS_ALPHA_1:
		case GS_ALPHA_2: c[reg - GS_ALPHA_1].alpha = value; break;
		case GS_TEST_1:
		case GS_TEST_2: c[reg - GS_TEST_1].test = value; break;
		case GS_FRAME_1:
		case GS_FRAME_2: c[reg - GS_FRAME_1].frame = value; break;
		case GS_ZBUF_1:
		case GS_ZBUF_2: c[reg - GS_ZBUF_1].zbuf = value; break;
		}
	}
	gNumGSRegisters = 0;
}

const sGsState &
GetGsState()
{
	TakeGSRegisters();
	gGs.prim = gPrimitive[0]; // for DrawWorldVertices
	for (int32 i = 0; i < 2; i++) {
		if (gTex0Dirty[i])
			gGs.context[i].tex0 = gTex0[i];
		if (gTex1Dirty[i])
			gGs.context[i].tex1 = gTex1[i];
		gTex0Dirty[i] = gTex1Dirty[i] = false;
		gGs.context[i].texture = gTexture[i];
		gGs.context[i].surface = gTextureAddress[i] != NO_PICTURE ? GetSurface(gTextureAddress[i], 0, 0, false) : nil;
	}
	return gGs;
}

void
FlushState()
{
	GetGsState();
}
void
FlushGSRegisters()
{
	GetGsState();
}

// The start of a picture: what the PictureManager of the original sends before the list
void
ResetGsContexts(uint32 picturePage, uint32 depthPage)
{
	static const uint32 first[2] = { 0, 1 };
	for (int32 i = 0; i < 2; i++) {
		SetGSRegister((uint64)(GS_FRAME_1 + first[i]), 10 << 16 | picturePage);
		SetGSRegister((uint64)(GS_ZBUF_1 + first[i]), 1 << 24 | depthPage);
		SetGSRegister((uint64)(0x18 + first[i]), 1824ULL << 36 | 1728 << 4);
		SetGSRegister((uint64)(GS_SCISSOR_1 + first[i]), 447ULL << 48 | 639 << 16);
		SetGSRegister((uint64)(GS_TEST_1 + first[i]), 0x50000);
		SetGSRegister((uint64)(GS_CLAMP_1 + first[i]), 0);
	}
	GetGsState();
}

// ----- pictures in the memory of the GS
// The bloom, the glow and the texture of the reflections take turns at the same address, with other sizes, in every
// picture. Each size keeps its surface: making them anew each time costs time and forgets what the renderer has kept.
// What is in an old one does not matter, the game always fills it completely first
struct sNamedSurface {
	uint32 page, width, height;
	bool current;
	gfx::Surface *surface;
}; // current: the size that was set last for the page
static sNamedSurface gSurfaces[32];
static uint32 gRasterWidth = FAKERSL_PICTURE_WIDTH,
			  gRasterHeight = FAKERSL_PICTURE_HEIGHT; // pixels that the picture of the game really has
static const uint32 LARGE_PICTURE =
	512; // those of the whole screen, and the copy for the glow; not the texture of the reflections

void
SetPictureRaster(uint32 width, uint32 height)
{
	if (width == gRasterWidth && height == gRasterHeight)
		return;
	gRasterWidth = width;
	gRasterHeight = height;
	cVertex2D::fine = width != FAKERSL_PICTURE_WIDTH || height != FAKERSL_PICTURE_HEIGHT;
	for (uint32 i = 0; i < ARRAY_SIZE(gSurfaces); i++)
		if (gSurfaces[i].surface && gSurfaces[i].width >= LARGE_PICTURE) { // made again when it is needed
			LaterDestroySurface(gSurfaces[i].surface);
			gSurfaces[i].surface = nil;
		}
	GetGsState(); // has pointers to them
}

gfx::Surface *
GetSurface(uint32 address, uint32 width, uint32 height, bool make)
{
	uint32 page = address >> 11;
	sNamedSurface *s = nil, *end = gSurfaces;
	for (; end < &gSurfaces[ARRAY_SIZE(gSurfaces)] && end->width; end++)
		if (end->page == page && (width ? end->width == width && end->height == height : end->current))
			s = end;
	if (width == 0 && s == nil)
		return nil;
	if (width && (s == nil || !s->current)) {
		if (s == nil) {
			s = end < &gSurfaces[ARRAY_SIZE(gSurfaces)] ? end : end - 1;
			if (s->surface)
				LaterDestroySurface(s->surface);
			s->page = page;
			s->width = width;
			s->height = height;
			s->surface = nil;
		}
		for (sNamedSurface *other = gSurfaces; other < &gSurfaces[ARRAY_SIZE(gSurfaces)]; other++)
			if (other->page == page)
				other->current = false;
		s->current = true;
	}
	if (make && s->surface == nil)
		s->surface = s->width < LARGE_PICTURE
			? gfx::CreateSurface(s->width, s->height)
			: gfx::CreateSurface(s->width, s->height, false, s->width * gRasterWidth / FAKERSL_PICTURE_WIDTH,
				  s->height * gRasterHeight / FAKERSL_PICTURE_HEIGHT);
	return s->surface;
}

gfx::State
MakeGfxState(int32 context, uint32 primitive)
{
	const sGsState &gs = GetGsState();
	const sGsContext &c = gs.context[context];
	gfx::State s;
	s.test = c.test;
	s.alpha = c.alpha;
	s.zbuf = c.zbuf;
	s.frame = c.frame;
	s.clamp = c.clamp;
	s.tex0 = c.tex0;
	s.tex1 = c.tex1;
	s.scissor = c.scissor;
	s.fogColour = gs.fogColour;
	s.prim = primitive;
	s.texture = c.texture;
	s.textureSurface = c.surface;
	uint32 page = c.frame & 0x1FF, width = (c.frame >> 16 & 63) * 64;
	s.target = GetSurface(page << 11, 0, 0, true);
	if (s.target == nil && width) // the register was written directly
		s.target = GetSurface(
			page << 11, width, width == FAKERSL_PICTURE_WIDTH ? (uint32)FAKERSL_PICTURE_HEIGHT : width, true);
	return s;
}

// Everything that the parts of the city take from the state but the matrix of the model and the texture. keep: remember
// it; otherwise: is it the same?
bool
IsSameCityState(bool keep)
{
	struct sCityState {
		cVuMatrix view, projection, viewport;
		CVuVector axes[3], position, offset;
		uint64 test, alpha, zbuf, frame, scissor, xyoffset, tex0, tex1, fogColour;
		float ambient[4], diffuse[4], maximum[4], fogScale, fogOffset, nearZ, farZ, width, height;
		uint32 prim, colour;
		cShader *shader;
	};
	static sCityState last;
	sCityState s;
	memset((void *)&s, 0, sizeof(s));
	const sGsState &gs = GetGsState();
	const sGsContext &c = gs.context[0];
	const sShaderStages stages = GetShaderStages(GetCurrentShader());
	s.view = gViewMatrix;
	s.projection = gProjectionMatrix;
	s.viewport = gViewportMatrix;
	for (int32 i = 0; i < 3; i++)
		s.axes[i] = gViewAxes[i];
	s.position = gViewPosition;
	s.offset = gViewOffset;
	s.test = c.test;
	s.alpha = c.alpha;
	s.zbuf = c.zbuf;
	s.frame = c.frame;
	s.scissor = c.scissor;
	s.xyoffset = c.xyoffset;
	s.tex0 = c.tex0 & ~0x7FFFFFFFFull;
	s.tex1 = c.tex1 & 0x1E0; // as gfx::FindBase
	s.fogColour = gs.fogColour;
	if (stages.material) {
		memcpy(s.ambient, stages.material->ambient, 16);
		memcpy(s.diffuse, stages.material->diffuse, 16);
		memcpy(s.maximum, stages.material->colour, 16);
	}
	s.fogScale = gFogScale;
	s.fogOffset = gFogOffset;
	s.nearZ = gFrustum.nearZ;
	s.farZ = gFrustum.farZ;
	s.width = gFrustum.width;
	s.height = gFrustum.height;
	s.prim = GetPrimitiveBits(0);
	s.colour = gMaterialColour;
	s.shader = GetCurrentShader();
	if (keep) {
		last = s;
		return true;
	}
	return memcmp((const void *)&last, (const void *)&s, sizeof(s)) == 0;
}

void
FillConstants(gfx::Constants *c, const sShaderStages &stages)
{
	memset(c, 0, sizeof(*c));
	// most draws have the matrices of the one before, or at least its camera
	static struct {
		cVuMatrix viewport, projection, view, world;
		uint64 offset;
	} last;
	static cVuMatrix camera, product;
	const uint64 offset = GetGsState().context[0].xyoffset;
	const bool sameCamera = last.offset == offset && memcmp((void *)&last.view, (void *)&gViewMatrix, 64) == 0 &&
		memcmp((void *)&last.projection, (void *)&gProjectionMatrix, 64) == 0 &&
		memcmp((void *)&last.viewport, (void *)&gViewportMatrix, 64) == 0;
	if (!sameCamera) {
		last.offset = offset;
		last.view = gViewMatrix;
		last.projection = gProjectionMatrix;
		last.viewport = gViewportMatrix;
		camera = GetPictureMatrix(0) * gViewMatrix;
	}
	if (!sameCamera || memcmp((void *)&last.world, (void *)&gWorldMatrix, 64) != 0) {
		last.world = gWorldMatrix;
		product = camera * gWorldMatrix;
	}
	memcpy(c->toScreen, &product, sizeof(c->toScreen));
	memcpy(c->positionScale, &gPositionScale, 12);
	memcpy(c->positionOffset, &gPositionOffset, 12);
	memcpy(c->uv, gTextureMatrix.m, sizeof(c->uv));
	c->fogScale = gFogScale;
	c->fogOffset = gFogOffset;
	c->nearZ = gFrustum.nearZ;
	c->farZ = gFrustum.farZ;
	for (int32 i = 0; i < 4; i++)
		c->colour[i] = gMaterialColour >> 8 * i & 0xFF;
	if (stages.material) {
		memcpy(c->ambient, stages.material->ambient, 16); // with alpha
		memcpy(c->diffuse, stages.material->diffuse, 16);
		memcpy(c->maximum, stages.material->colour, 16);
	}
	CVuVector axes[3] = { gWorldMatrix.right, gWorldMatrix.up, gWorldMatrix.at };
	for (int32 i = 0; i < 3 && (stages.lights || stages.environment); i++)
		Normalise3(axes[i]);
	if (stages.lights) {
		const cLightState *l = stages.lights;
		for (int32 axis = 0; axis < 3; axis++)
			for (int32 light = 0; light < 4; light++)
				c->lightDirs[axis][light] =
					(axes[axis].x * (&l->m_dirs[0].x)[light] + axes[axis].y * (&l->m_dirs[1].x)[light] +
						axes[axis].z * (&l->m_dirs[2].x)[light]) /
					128.0f;
		for (int32 k = 0; k < 3; k++) {
			float factor = c->colour[k] * 0.00196078f; // 128 is 1.0, and the lights go to 255
			for (int32 light = 0; light < 4; light++)
				c->lightColours[light][k] = (&l->m_colours[light].x)[k] * factor;
			c->lightAmbient[k] = (&l->m_ambient.x)[k] * factor;
			c->lightMaximum[k] = (&l->m_material.x)[k];
		}
	}
	if (stages.environment) {
		const CVuVector *view = stages.environment->m_axes;
		for (int32 axis = 0; axis < 3; axis++)
			for (int32 k = 0; k < 2; k++)
				c->reflection[axis][k] =
					(axes[axis].x * view[k].x + axes[axis].y * view[k].y + axes[axis].z * view[k].z) / 256.0f;
	}
	if (stages.fade) {
		const cFadeStage *f = stages.fade;
		c->fadeColour[0] = f->r;
		c->fadeColour[1] = f->g;
		c->fadeColour[2] = f->b;
		c->fade[0] = f->slope;
		c->fade[1] = f->offset;
		c->fade[2] = f->unk_18;
		c->fade[3] = f->unk_1C;
	}
	if (stages.skin && stages.skin->matrices[0]) {
		c->bones = (const float *)stages.skin->matrices[0];
		c->numBones = stages.skin->numMatrices;
	}
}

// ----- visibility
void
BeginBatch()
{
	gCullingDirty = 7;
}
void
RefreshCulling()
{
	gCullingDirty |= 1;
}
void
EndBatch()
{
}
int32
GetCurrentVisibility()
{
	return gVisibility;
}

#define SetPlane(matrix, row, A, B, C, D) \
	matrix.right.row = A; \
	matrix.up.row = B; \
	matrix.at.row = C; \
	matrix.pos.row = D

static void
UpdateCulling()
{
	if (gCullingDirty & 1) {
		cVuMatrix planes[3];
		float width = ReplayWiden(gFrustum.width);
		float widthLarge = width / gGuardBand.x;
		float height = ReplayWiden(gFrustum.width / gFrustum.height);
		float heightLarge = height / gGuardBand.y;
		CVuVector n(1.0f, -width, 0.0f, 0.0f);
		Normalise3(n);
		SetPlane(planes[2], z, -n.x, 0.0f, n.y, 0.0f);
		SetPlane(planes[2], w, n.x, 0.0f, n.y, 0.0f);
		n = CVuVector(1.0f, -height, 0.0f, 0.0f);
		Normalise3(n);
		SetPlane(planes[2], x, 0.0f, -n.x, n.y, 0.0f);
		SetPlane(planes[2], y, 0.0f, n.x, n.y, 0.0f);
		SetPlane(planes[1], z, 0.0f, 0.0f, -1.0f, gFrustum.nearZ);
		SetPlane(planes[1], w, 0.0f, 0.0f, 1.0f, -gFrustum.farZ);
		n = CVuVector(1.0f, -widthLarge, 0.0f, 0.0f);
		Normalise3(n);
		SetPlane(planes[1], x, -n.x, 0.0f, n.y, 0.0f);
		SetPlane(planes[1], y, n.x, 0.0f, n.y, 0.0f);
		n = CVuVector(1.0f, -heightLarge, 0.0f, 0.0f);
		Normalise3(n);
		SetPlane(planes[0], z, 0.0f, -n.x, n.y, 0.0f);
		SetPlane(planes[0], w, 0.0f, n.x, n.y, 0.0f);
		SetPlane(planes[0], x, 0.0f, 0.0f, -1.0f, gFrustum.nearZ);
		SetPlane(planes[0], y, 0.0f, 0.0f, 1.0f, -gFrustum.farZ);
		VuSetPlanes(VU0_SET_PLANES, planes);
		gCullingDirty |= 2;
	}
	if (gCullingDirty & 2)
		VuSetMatrix(VU0_SET_VIEW, &gViewMatrix);
	VuSetMatrix(VU0_SET_WORLD, &gWorldMatrix);
	gCullingDirty = 0;
}

int32
IsSphereInFrustum(const CVuVector *sphere, int32 mode)
{
	int32 outside, inside;
	if (gCullingDirty)
		UpdateCulling();
	VuTestSphere(mode == 0 ? VU0_TEST_SPHERE : VU0_TEST_SPHERE2, sphere, &outside, &inside);
	if ((inside & 0x3F) == 0x3F)
		return gVisibility = 1;
	if (outside & 0x3F)
		return gVisibility = 0;
	return gVisibility = (inside & 0xFC0) == 0xFC0 ? 1 : 2;
}

int32
TestBound(const RslV4 *bound, int32 isBox)
{
	int32 outside, inside;
	if (gCullingDirty)
		UpdateCulling();
	VuTestBox(isBox == 0 ? VU0_TEST_BOX : VU0_TEST_BOX2, (const CVuVector *)bound, &outside, &inside);
	if ((inside & 0x3F) == 0x3F)
		return gVisibility = 1;
	if ((outside & 0x3F) != 0x3F)
		return gVisibility = 0;
	return gVisibility = (inside & 0xFC0) == 0xFC0 ? 1 : 2;
}

// ----- the texture unit (cGSDevice)
cGSDevice gGSDevice;
cGSDevice::cGSDevice() { Flush(); }

void
cGSDevice::Flush()
{
	memset((void *)this, 0x88, sizeof(cGSDevice));
	m_textures[0] = nil;
	m_textures[1] = nil;
}

void
cGSDevice::SetTextureScale(float u, float v)
{
	m_scaleU = u;
	m_scaleV = v;
	gTextureMatrix.Set(u, 0.0f, v, 0.0f);
}

void
cGSDevice::GetWrap(int32 &u, int32 &v)
{
	u = m_wrapU != 0;
	v = m_wrapV != 0;
}

void
cGSDevice::SetWrap(int32 u, int32 v)
{
	if (u != m_wrapU || v != m_wrapV) {
		m_wrapU = u;
		m_wrapV = v;
		SetGSRegister((uint64)GS_CLAMP_1, (u != 0) | (v ? 4 : 0));
	}
}

void
cGSDevice::SetRegion(int32 u, int32 v, int32 minU, int32 maxU, int32 minV, int32 maxV)
{
	if (u != m_wrapU || v != m_wrapV) {
		m_wrapU = u;
		m_wrapV = v;
		uint64 clamp = 0;
		if (u)
			clamp = (uint64)(uint32)(minU << 4) | 2 | (uint64)(uint32)(maxU << 14);
		if (v)
			clamp = clamp | 8 | (uint64)(uint32)minV << 24 | (uint64)(uint32)maxV << 34;
		SetGSRegister((uint64)GS_CLAMP_1, clamp);
	}
}

void
cGSDevice::SetShaderConstantArrayVec4F(int32 bias)
{
	if (m_mipmapBias != bias || gMipmapFactor != m_mipmapFactor) {
		m_mipmapBias = bias;
		if (gMipmapFactor != m_mipmapFactor) {
			m_mipmapFactor = gMipmapFactor;
			m_mipmapFactorLog = Log2(gMipmapFactor) * 16.0f;
		}
		SetMipmapBias(0, 0, bias + m_mipmapFactorLog, 0);
	}
}

void
cGSDevice::SetTextureStage(C_Texture *texture, int32 stage, int32 isOpaque)
{
	if (texture == m_textures[stage])
		return;
	m_textures[stage] = texture;
	if (texture == nil)
		return;  // the old one stays, as in the original
	const gfx::TextureInfo *info = gfx::GetTextureInfo((gfx::Texture *)texture);
	gTexture[stage] = (gfx::Texture *)texture;
	gTextureAddress[stage] = NO_PICTURE;
	gTex0[stage] = gTex0[stage] & ~(0x7FFFFFFFFULL) | (uint64)info->logHeight << 30 | (uint64)(isOpaque == 0) << 34 |
		(uint64)info->logWidth << 26 | (uint64)(info->depth == 8 ? 0x13 : 0x14) << 20;
	gTex0Dirty[stage] = true;
	SetTextureMipmaps(stage, info->numLevels);
}

void
cGSDevice::FlushTextures()
{
	SetDirty(DIRTY_TEX0);
	ResetGSState();
}
