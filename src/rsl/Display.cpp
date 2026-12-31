// The display library, state and drawing (0x29cf80-0x2a1d90); see display.h.
// All of it goes into gDisplayList as tags of the DMA controller, codes for the unpacker of vector unit 1 (VIF) and
// packets for the GS
#include "vumath.h"
#include "display.h"
#include "pixelformats.h"
#include "matrix.h"
#include "rsl.h"

void WaitForVU1();
extern "C" int strncmp(const char *a, const char *b, size_t n);
void UploadTexture(uint8 *list, uint32 format, uint32 logWidth, uint32 logHeight, uint32 size, const void *data,
	uint32 address); // 0x20CC38, copies the tags for 128 bytes; names ours
void UploadTextureQueued(uint8 *list, uint32 format, uint32 logWidth, uint32 logHeight, uint32 size, const void *data,
	uint32 address); // 0x321CB0, 32 bytes
void InitTextureQueue(uint32 size); // 0x321C28
void InitCharTables();  // 0x332FF8, in BlendTables.cpp

// Programs and data of the vector units; all addresses are relative to the first one, in 8 bytes (programs) or 16 bytes
// (data)
extern uint8 vuProgram; // 0x24B5A0
extern uint8 vuSetWorld, vuLightsAfterWorld, vuLightsAfterView, vuSetView,
	vuSetProjection; // 24B780, 24B7F0, 24B948, 24B9B8, 24BA18
extern uint8 vuNoClipping, vuClipping; // 24BC90, 24BCE8
extern uint8 vuData; // 0x3A1F40
extern uint8 vuDataView, vuDataProjection, vuDataViewport, vuDataCamera, vuDataTextureMatrix, vuDataVertexFormat,
	vuDataConstants, vuDataPlanes,
	vuDataGuardBand; // 3A1F80, 3A1FC0, 3A2000, 3A2140, 3A2200, 3A2230, 3A2250, 3A22F0, 3A2350
extern uint8 vu0TestSphere, vu0TestSphere2, vu0TestBox, vu0TestBox2, vu0SetPlanes, vu0SetView, vu0SetWorld,
	vu0End; // 2FA800, 2FA810, 2FA8E8, 2FA8F8, 2FAA30, 2FAA98, 2FAAB8, 2FABB0

extern uint8 StagePosition, StageUV; // 0x24BC70, 0x24CB50
// each end has a label of its own, at the address of the next start (loaded twice in InitDisplay)
extern uint8 vu2D4790End, vu2D4BC0End, vu22F3B0End, vu22F790End, vu146690End, vu146930End;
extern uint8 vu2D4790, vu2D4BC0, vu2D4FC0, vu2D5110, vu22F3B0, vu22F790, vu22FB40, vu22FC70, vu146690, vu146930,
	vu146BF0, vu146D20; // programs for the kinds of primitives, three parts each: names are addresses
void EnableAlphaTest(bool on);
void SetAlphaScale(float alpha);
void ScaleV4(RslV4 *v, float f); // 0x2BB658
void VuSetData(uint32 address); // 0x2E3E88: address of the planes in the memory of vector unit 0
void VuTestSphere(uint32 program, const CVuVector *sphere, int32 *outside, int32 *inside); // 0x2E3DB8
void VuTestBox(uint32 program, const CVuVector *box, int32 *outside, int32 *inside); // 0x2E3DE4
void VuSetPlanes(uint32 program, const cVuMatrix *planes); // 0x2E3E10
void VuSetMatrix(uint32 program, const cVuMatrix *matrix); // 0x2E3E50

#define VIF_FLUSHE 0x10000000
#define VIF_FLUSHA 0x13000000
#define VIF_FLUSH 0x11000000
#define VIF_STCYCL 0x01000101
#define VIF_DIRECT(n) (0x51000000 | (n))
#define VIF_UNPACK(num, label) (0x6C000000 | (num) << 16 | (uint32)((uint8 *)(label) - (uint8 *)&vuData) >> 4)
#define VIF_MSCAL(label) (0x14000000 | (uint32)((uint8 *)(label) - (uint8 *)&vuProgram) >> 3)
#define VIF_CODES(first, second) ((uint64)(uint32)(second) << 32 | (uint32)(first))
#define DMA_CNT 0x10000000
#define DMA_REF 0x30000000
#define DMA_CALL 0x50000000
#define DMA_TAG(tag, address) ((uint64)(int32)(address) << 32 | (tag))
#define GIF_PACKED_AD(num) ((uint64)(num) | 1ULL << 60 | 0x8000)
//! MAYBE: a helper of ours, whether the original had one is not known
inline uint64
GifTag(uint32 num, uint32 end, uint32 numRegisters)
{
	return (uint64)num | (uint64)numRegisters << 60 | (uint64)end << 15;
}

struct sGifTag {
	uint64 tag, regs;
};
struct sConstants { // size 0x50
	sGifTag primitives[2]; // 0x00, for each context
	uint32 colour[4]; // 0x20
	uint32 clipRoutine; // 0x30
	uint32 flags; // 0x34: 1 alpha test (?), 2 fog
	uint32 unk_38;
	float alpha; // 0x3C
	float unk_40, unk_44;
	float fogOffset, fogScale; // 0x48
};
struct sFrustum {
	float width, height, nearZ, farZ;
};

static uint32 gDirty = 0; // 3D7078
static cStageList *gStageList = nil; // 3D707C
static cShader *gShader = nil; // 3D7080
static int32 gVertexFormat = 0; // 3D7084
static int32 gDrawingParts = false; // 3D7088
static uint32 gMaterialColour = 0; // 3D708C
static const RslMatrix *gWorldPtr = nil; // 3D7090: if set, the list refers to the matrix instead of a copy
static float gDepthNear[2] = { 0.0f, 0.0f }; // 3D7098, second value: with offset
static float gDepthFar[2] = { 1.0f, 1.0f }; // 3D70A0
static int32 gDepthOffset = 0; // 3D70A8
static uint32 gCullingDirty = 0; // 3D70AC: 1 projection, 2 view, 4 world
static cVu0Program *gCullingProgram = nil; // 3D70B0
static cStageList *gDefaultStages = nil; // 3D70B4
static const void *gCurrentCluts[2] = { nil, nil }; // 3D70B8
int32 gNumGSRegisters = 0; // 3D70C0
static void *gCurrentPart = nil; // 3D70C4
static sConstants *gpConstants = nil; // 3D70C8, never read
static int32 gNoFogInCutscene = false; // 3D70CC
static int32 gQueueTextures = true; // 3D70D8, never changed

static cVuMatrix gWorldMatrix; // 43D9B0
static cVuMatrix gViewMatrix; // 43D9F0
static cVuMatrix gProjectionMatrix; // 43DA30
static cVuMatrix gViewportMatrix; // 43DA70
static CVuVector gCameraMatrix[4]; // 43DAB0
static cVuPlane gFrustumPlanes[6]; // 43DAF0
static cVuMatrix gViewToScreen; // 43DB50
static cVuMatrix gProjectionToScreen; // 43DB90
static cVuMatrix gWorldToClip; // 43DBD0
static RslV4 gGuardBand; // 43DC10: size of the picture against the area that needs no clipping
static cVuMatrix gCullingPlanes[3]; // 43DC20
static cVuMatrix gCullingPlanes2[3]; // 43DCE0, not used
static cVuMatrix gCullingPlanes3[3]; // 43DDA0, not used
static cVuMatrix gIdentity; // 43DE60
static uint32 gLogCoefficients[4]; // 43DEA0
tGSRegister gaGSRegisters[256]; // 65EFD8, the next variable starts 0x1008 bytes further
static cBatchProgram *gBatchPrograms[4]; // 66AC60
static sFrustum gFrustum; // 66AC70
static sDisplayRect gViewport; // 66AC80
static sConstants gConstants; // 66AC90
static struct {
	uint32 address, size;
} gTextureSpace[2]; // 66ACE0
static struct {
	uint32 address, size;
} gClutSpace[2]; // 66ACF0
static uint64 gTextureKeys[2]; // 66AD00
static uint64 gTex0[2] = { 0, 0 }; // 3939D8
static uint64 gTex1[2] = { 0, 0 }; // 3939E8
static cShader *gDefaultShader; // 3DA0BC
static float gViewportOffset[2]; // 3DA0C0
static int32 gDepthBits; // 3DA0C8
static int32 gBatchMode; // 3DA0CC
static int32 gVisibility; // 3DA0D0

void
InitDisplay() // 0x29CF80
{
	gDefaultStages = new cStageList;
	gDefaultStages->SetLit(false);
	gDefaultShader = new cShader(gDefaultStages);
	gDefaultShader->Begin();
	gDefaultShader->AddStage(&StagePosition);
	gDefaultShader->AddStage(&StageUV);
	gDefaultShader->End();
	gBatchPrograms[0] = new cBatchProgram(&vu2D4790, &vu2D4790End, &vu2D4BC0, &vu2D4BC0End, &vu2D4FC0, &vu2D5110);
	gBatchPrograms[1] = new cBatchProgram(&vu22F3B0, &vu22F3B0End, &vu22F790, &vu22F790End, &vu22FB40, &vu22FC70);
	gBatchPrograms[3] = new cBatchProgram(&vu146690, &vu146690End, &vu146930, &vu146930End, &vu146BF0, &vu146D20);
	gCullingProgram = new cVu0Program(&vu0TestSphere, &vu0End, 0x180);
	gWorldMatrix.SetIdentity();
	gCameraMatrix[0] = CVuVector(1.0f, 0.0f, 0.0f, 0.0f);
	gCameraMatrix[1] = CVuVector(0.0f, 1.0f, 0.0f, 0.0f);
	gCameraMatrix[2] = CVuVector(0.0f, 0.0f, 1.0f, 0.0f);
	gCameraMatrix[3] = CVuVector(0.0f, 0.0f, 0.0f, 0.0f);
	gFrustum.width = 1.0f;
	gFrustum.height = 1.0f;
	gFrustum.nearZ = 10.0f;
	gFrustum.farZ = 1000.0f;
	gViewport.x = 0.0f;
	gViewport.y = 0.0f;
	gViewport.w = 640.0f;
	gViewport.h = 480.0f;
	gDepthNear[1] = gDepthNear[0] = 0.01f;
	gDepthFar[1] = gDepthFar[0] = 0.99f;
	//! @bug behind the end of the array, where gDepthBits and gBatchMode lie
	gViewportOffset[3] = gViewportOffset[2] = 2048.0f;
	gDepthBits = 24; // the compiler puts this before the second of the two stores above: 2048.0f stays
	gConstants.primitives[0].regs = 0x412;
	gConstants.primitives[0].tag = 3ULL << 60 | 1ULL << 46 | 0x8000;
	gConstants.primitives[1].regs = 0x412;
	gConstants.primitives[1].tag = 3ULL << 60 | 1ULL << 46 | 0x8000;
	gConstants.flags = 0;
	SetPrimitive(0, 8 | 4);
	SetPrimitive(1, 8 | 4);
	SetClipping(true);
	EnableAlphaTest(false);
	SetAlphaScale(1.0f);
	EnableFog(0, false);
	EnableFog(1, false);
	SetMaterialColour(0x80808080);
	SetShader(gDefaultShader);
	SetVertexFormat(1);
	SetBatchMode(0);
	gLogCoefficients[0] = 0x3E1DB380; // 0.15400505
	gLogCoefficients[1] = 0xBF847A00; // -1.0349731
	gLogCoefficients[2] = 0x4041BA98; // 3.0270138
	gLogCoefficients[3] = 0xC00958B4; // -2.1460390
	gConstants.unk_40 = 0.0f;
	gConstants.unk_44 = 0.0f;
	gpConstants = &gConstants;
	gIdentity.SetIdentity();
	InitTextureQueue(256);
	InitCharTables();
}

void
SetDrawBuffers(const int32 *texture, const int32 *clut, const int32 *texture2, const int32 *clut2)
{
	gDisplayList.Add(DMA_CNT);
	gDisplayList.Add(VIF_CODES(VIF_STCYCL, VIF_FLUSHA));
	gDisplayList.Add(DMA_TAG(DMA_CALL, gDefaultStages->GetList()));
	gDisplayList.Add((uint64)VIF_FLUSHE << 32);
	gDirty = 0x3E1F; // everything but the textures
	ResetGSState();
	SetLightsDirty();
	if (texture) {
		gTextureSpace[0].address = texture[0];
		gTextureSpace[0].size = texture[1];
	}
	if (clut) {
		gClutSpace[0].address = clut[0];
		gClutSpace[0].size = clut[1];
	}
	if (texture2) {
		gTextureSpace[1].address = texture2[0];
		gTextureSpace[1].size = texture2[1];
	}
	if (clut2) {
		gClutSpace[1].address = clut2[0];
		gClutSpace[1].size = clut2[1];
	}
	gWorldPtr = nil;
}

void
ClearDrawDisplayListVerts()
{
	gDisplayList.Add(DMA_CNT);
	gDisplayList.Add(VIF_CODES(VIF_STCYCL, VIF_FLUSHA));
}

void
SetWorldMatrix2(CMatrix &matrix)
{
	gWorldMatrix = (cVuMatrix &)matrix;
	gWorldPtr = nil;
	gDirty |= DIRTY_WORLD;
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
	gWorldMatrix.right.w = 0.0f;
	gWorldMatrix.up.w = 0.0f;
	gWorldMatrix.at.w = 0.0f;
	gWorldMatrix.pos.w = 1.0f;
	gWorldPtr = nil;
	gDirty |= DIRTY_WORLD;
	gCullingDirty |= 4;
}

void
SetWorldMatrix(const RslMatrix *matrix)
{
	if (matrix != gWorldPtr) {
		gWorldPtr = matrix;
		gWorldMatrix = *(const cVuMatrix *)matrix;
		gDirty |= DIRTY_WORLD;
		gCullingDirty |= 4;
	}
}

void
SetSkinWorldMatrix()
{
	SetWorldMatrix((const RslMatrix *)&gIdentity);
}

void
SetViewMatrix(const CVuVector *axes, const CVuVector *position)
{
	cVuMatrix rotation, translation, view;
	gCameraMatrix[0] = axes[0];
	gCameraMatrix[1] = axes[1];
	gCameraMatrix[2] = axes[2];
	gCameraMatrix[3] = *position;
	rotation.SetIdentity();
	translation.SetIdentity();
	translation.SetTranslate((const CVector &)(const RslV3 &)(-1.0f * *position));
	rotation.SetRow(1, axes[0].x, axes[0].y, axes[0].z, 0.0f);
	rotation.SetRow(2, axes[1].x, axes[1].y, axes[1].z, 0.0f);
	rotation.SetRow(3, axes[2].x, axes[2].y, axes[2].z, 0.0f);
	view = rotation * translation;
	gViewMatrix = view;
	gDirty |= DIRTY_VIEW;
	gCullingDirty |= 2;
}

void
SetProjection(float width, float height, float nearZ, float farZ)
{
	gFrustum.width = width;
	gFrustum.height = height;
	gFrustum.nearZ = nearZ;
	gFrustum.farZ = farZ;
	gFrustumPlanes[0].Set(CVuVector(1.0f, 0.0f, -1.0f), CVuVector(0.0f, 0.0f, 0.0f));
	gFrustumPlanes[1].Set(CVuVector(-1.0f, 0.0f, -1.0f), CVuVector(0.0f, 0.0f, 0.0f));
	gFrustumPlanes[2].Set(CVuVector(0.0f, 1.0f, -1.0f), CVuVector(0.0f, 0.0f, 0.0f));
	gFrustumPlanes[3].Set(CVuVector(0.0f, -1.0f, -1.0f), CVuVector(0.0f, 0.0f, 0.0f));
	gFrustumPlanes[4].Set(CVuVector(0.0f, 0.0f, 1.0f), CVuVector(0.0f, 0.0f, gFrustum.farZ));
	gFrustumPlanes[5].Set(CVuVector(0.0f, 0.0f, -1.0f), CVuVector(0.0f, 0.0f, gFrustum.nearZ));
	gProjectionMatrix.SetProjection(nearZ, farZ, width, height);
	gDirty |= DIRTY_PROJECTION;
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
	gViewportOffset[0] = offsetX;
	gViewportOffset[1] = offsetY;
	gViewportMatrix.SetViewport(nearZ * (1.0f / 16.0f), farZ * (1.0f / 16.0f), rect, offsetX, offsetY);
	float x = offsetX + rect->x + rect->w * 0.5f;
	float y = offsetY + rect->y + rect->h * 0.5f;
	if (x < 2048.0f)
		gGuardBand.x = rect->w * 0.5f / x;
	else
		gGuardBand.x = rect->w * 0.5f / (4096.0f - x);
	if (y < 2048.0f)
		gGuardBand.y = rect->h * 0.5f / y;
	else
		gGuardBand.y = rect->h * 0.5f / (4096.0f - y);
	gGuardBand.w = gGuardBand.z = 1.0f;
	SetScissor(0, rect);
	SetScissor(1, rect);
	gDirty |= DIRTY_VIEWPORT;
	gCullingDirty |= 1;
}

void
SetDepthRange(float nearZ, float farZ)
{
	gDepthNear[1] = nearZ;
	gDepthFar[1] = farZ;
	SetViewport(&gViewport, gDepthBits, gViewportOffset[0], gViewportOffset[1]);
}

void
EnableDepthOffset(bool on)
{
	if (on)
		gDepthOffset = 1;
	else
		gDepthOffset = 0;
	SetViewport(&gViewport, gDepthBits, gViewportOffset[0], gViewportOffset[1]);
}

void
SetShader(cShader *shader)
{
	if (shader != gShader) {
		gShader = shader;
		gDirty |= DIRTY_SHADER;
	}
	if (shader->m_stages != gStageList) {
		gDirty |= DIRTY_PROGRAM | DIRTY_FORMAT;
		gStageList = shader->m_stages;
		if (gBatchMode)
			gDirty |= DIRTY_BATCHMODE;
	}
}

void
SetVertexFormat(int32 format)
{
	if (format != gVertexFormat) {
		gVertexFormat = format;
		gDirty |= DIRTY_FORMAT;
	}
}

void
SetBatchMode(int32 mode)
{
	if (mode != gBatchMode) {
		gBatchMode = mode;
		gDirty |= DIRTY_BATCHMODE;
	}
}

void
EnableAlphaTest(bool on) // 0x29DD48, name ours: bit 0 of the flags for the vertex program, never set
{
	if (on) {
		if (!(gConstants.flags & 1)) {
			gConstants.flags |= 1;
			gDirty |= DIRTY_CONSTANTS;
		}
	} else {
		if (gConstants.flags & 1) {
			gConstants.flags &= ~1;
			gDirty |= DIRTY_CONSTANTS;
		}
	}
}

void
SetAlphaScale(float alpha) // 0x29DDB0, name ours
{
	if (gConstants.alpha != alpha)
		gDirty |= DIRTY_CONSTANTS;
	gConstants.alpha = alpha;
}

#define VU_PROGRAM(label) ((uint32)((uint8 *)(label) - (uint8 *)&vuProgram) >> 3)

void
SetClipping(bool on)
{
	if (IsClipping() != on) {
		if (on)
			gConstants.clipRoutine = VU_PROGRAM(&vuClipping);
		else
			gConstants.clipRoutine = VU_PROGRAM(&vuNoClipping);
		gDirty |= DIRTY_CONSTANTS;
	}
}

void
SetMaterialColour(uint32 colour)
{
	if (gMaterialColour != colour) {
		gMaterialColour = colour;
		gConstants.colour[0] = colour & 0xFF;
		gConstants.colour[1] = colour >> 8 & 0xFF;
		gConstants.colour[2] = colour >> 16 & 0xFF;
		gConstants.colour[3] = colour >> 24;
		gDirty |= DIRTY_CONSTANTS;
	}
}

void
SetCutsceneName(const char *name) // 0x29DEA8: no fog in this cutscene
{
	if (strncmp(name, "HOMSWET", 8) == 0)
		gNoFogInCutscene = true;
	else
		gNoFogInCutscene = false;
}

void
ClearCutsceneName() // 0x29DEE0
{
	gNoFogInCutscene = false;
}

void
EnableFog(int32 context, bool on)
{
	if (gNoFogInCutscene)
		on = false;
	if (on) {
		if (!(gConstants.flags & 2)) {
			gConstants.flags |= 2;
			gDirty |= DIRTY_CONSTANTS;
			SetPrimitiveBits(context, PRIM_FGE, true);
		}
	} else {
		if (gConstants.flags & 2) {
			gConstants.flags &= ~2;
			gDirty |= DIRTY_CONSTANTS;
			SetPrimitiveBits(context, PRIM_FGE, false);
		}
	}
}

void
SetFogColour(uint32 colour) // the register has red in the lowest byte
{
	SetGSRegister((uint64)GS_FOGCOL, (colour & 0xFF) << 16 | (colour & 0xFF00) | (colour >> 16 & 0xFF));
}

void
SetFogRange(float start, float end)
{
	float range = end - start;
	float scale = -255.0f / range;
	float offset = (start / range + 1.0f) * 255.0f;
	if (scale != gConstants.fogScale || offset != gConstants.fogOffset) {
		gConstants.fogScale = scale;
		gConstants.fogOffset = offset;
		gDirty |= DIRTY_CONSTANTS;
	}
}

void
SetScissor(int32 context, const sDisplayRect *rect)
{
	uint32 x0 = (uint32)(rect->x);
	uint32 y0 = (uint32)(rect->y);
	uint32 x1 = (uint32)(rect->x + rect->w - 1.0f);
	uint32 y1 = (uint32)(rect->y + rect->h - 1.0f);
	uint64 value = (uint64)y1 << 48 | (uint64)y0 << 32 | (uint64)x1 << 16 | x0;
	if (context == 0)
		SetGSRegister((uint64)GS_SCISSOR_1, value);
	else
		SetGSRegister((uint64)GS_SCISSOR_2, value);
}

bool
IsClipping()
{
	uint32 routine = VU_PROGRAM(&vuClipping);
	return gConstants.clipRoutine == routine;
}

void
SetPrimitive(int32 context, uint32 bits)
{
	uint64 old = gConstants.primitives[context].tag;
	if (context == 0)
		bits &= ~PRIM_CTXT;
	else
		bits |= PRIM_CTXT;
	gConstants.primitives[context].tag = old & ~(0x3FFULL << 47) | (uint64)bits << 47;
	if (old != gConstants.primitives[context].tag)
		gDirty |= DIRTY_CONSTANTS;
	// the upper half of the registers holds the same with triangle fan as primitive, for the clipping
	uint32 *tag = (uint32 *)&gConstants.primitives[context];
	tag[3] = tag[1] & ~(7 << 15) | PRIM_TRIANGLE_FAN << 15;
}

void
SetPrimitiveBits(int32 context, uint32 bits, int32 on)
{
	uint32 primitive = gConstants.primitives[context].tag >> 47;
	if (on)
		primitive |= bits;
	else
		primitive &= ~bits;
	SetPrimitive(context, primitive);
}

union tTextureKey {
	struct {
		uint32 data;
		uint8 logWidth, logHeight, numMipmaps, format;
	} s;
	uint64 all;
};
struct sRegisterPacket {
	sGifTag tag;
	tGSRegister regs[4];
};

// Copies a texture with its smaller pictures into the memory of the GS and selects it
void
LoadTexture(int32 context, uint32 format, uint32 logWidth, uint32 logHeight, uint32 numMipmaps, bool alpha,
	uint32 transparency, const void *data, uint32 swizzled)
{
	uint32 address[8];
	uint32 bufferWidth[8]; // log2, in 64 pixels
	uint32 i, bitsPerPixel;

	tTextureKey key;
	key.s.format = format;
	key.s.logWidth = logWidth;
	key.s.logHeight = logHeight;
	key.s.numMipmaps = numMipmaps;
	key.s.data = (uint32)data;
	if (alpha)
		key.s.data |= 0x80000000;
	if (key.all == gTextureKeys[context])
		return;
	gTextureKeys[context] = key.all;
	if (data == nil)
		return;

	switch (format) {
	case PSM_CT32: bitsPerPixel = 32; break;
	case PSM_CT24: bitsPerPixel = 24; break;
	case PSM_CT16:
	case PSM_CT16S: bitsPerPixel = 16; break;
	case PSM_T8:
	case PSM_T8H: bitsPerPixel = 8; break;
	case PSM_T4:
	case PSM_T4HL:
	case PSM_T4HH: bitsPerPixel = 4; break;
	}
	uint32 numQuads = sizeof(sRegisterPacket) / 16;
	uint8 *list = nil, *queue = nil;
	if (!gQueueTextures) {
		list = gDisplayList.Alloc(numMipmaps * 0x80);
	} else {
		queue = gDisplayList.Alloc(numMipmaps * 0x20);
	}
	uint32 w = logWidth, h = logHeight;
	uint32 current = gTextureSpace[context].address;
	for (i = 0; i < numMipmaps; i++) {
		uint32 size = bitsPerPixel << (w + h) >> 3;
		uint32 loadWidth = w, loadHeight = h, loadFormat = format;
		address[i] = current;
		if (swizzled & 1) { // stored as a smaller picture with more bits per pixel, which is faster
			if (loadFormat == PSM_T8) {
				loadFormat = PSM_CT32;
				loadWidth = w - 1;
				loadHeight = h - 1;
			}
			if (format == PSM_T4) {
				loadFormat = PSM_CT16;
				loadWidth--;
				loadHeight--;
			}
		}
		swizzled >>= 1;
		if (!gQueueTextures)
			UploadTexture(list + i * 0x80, loadFormat, loadWidth, loadHeight, size, data, current);
		else
			UploadTextureQueued(queue + i * 0x20, loadFormat, loadWidth, loadHeight, size, data, current);
		if (w < 6)
			bufferWidth[i] = 0;
		else
			bufferWidth[i] = w - 6;
		current += size >> 2;
		current = (current + 63) & ~63;
		data = (const uint8 *)data + size;
		if (w)
			w--;
		if (h)
			h--;
	}

	gDisplayList.AddTag(DMA_CNT | numQuads, (uint64)VIF_DIRECT(numQuads) << 32);
	sRegisterPacket *packet = (sRegisterPacket *)gDisplayList.Alloc(sizeof(sRegisterPacket));
	packet->tag.tag = GIF_PACKED_AD(4);
	packet->tag.regs = 0xE;
	packet->regs[0].reg = GS_TEXA;
	uint32 ta1 = (uint8)transparency;
	packet->regs[0].value = (uint64)ta1 << 32;
	packet->regs[1].reg = (uint32)(context + GS_MIPTBP1_1);
	uint32 base1 = address[1] >> 6;
	uint32 width1 = 1 << bufferWidth[1];
	uint32 base2 = address[2] >> 6;
	int32 width2 = 1 << bufferWidth[2];
	uint32 base3 = address[3] >> 6;
	int32 width3 = 1 << bufferWidth[3];
	packet->regs[1].value = (uint64)width3 << 54 | (uint64)base3 << 40 | (uint64)width2 << 34 | (uint64)base2 << 20 |
		(uint64)width1 << 14 | base1;
	packet->regs[2].reg = (uint32)(context + GS_MIPTBP2_1);
	uint32 base4 = address[4] >> 6;
	uint32 width4 = 1 << bufferWidth[4];
	uint32 base5 = address[5] >> 6;
	//! @bug the width of level 6 is used for level 5
	uint32 width5 = 1 << bufferWidth[6];
	uint32 base6 = address[6] >> 6;
	uint32 width6 = 1 << bufferWidth[6];
	packet->regs[2].value = (uint64)width6 << 54 | (uint64)base6 << 40 | (uint64)width5 << 34 | (uint64)base5 << 20 |
		(uint64)width4 << 14 | base4;
	packet->regs[3].reg = GS_TEXFLUSH;
	packet->regs[3].value = 0x42; // any value

	uint64 tex0;
	current = gTextureSpace[context].address;
	uint64 useAlpha = 1ULL << 34; // TCC
	if (alpha) {
		uint32 base = current >> 6;
		tex0 = (uint64)logHeight << 30 | useAlpha | (uint64)logWidth << 26 | (uint64)format << 20 |
			(uint64)(uint32)(1 << bufferWidth[0]) << 14 | base;
	} else {
		uint32 base = current >> 6;
		tex0 = (uint64)logHeight << 30 | (uint64)logWidth << 26 | (uint64)format << 20 |
			(uint64)(uint32)(1 << bufferWidth[0]) << 14 | base;
	}
	uint32 flags[2] = { DIRTY_TEX0, DIRTY_TEX0_2 };
	gTex0[context] = gTex0[context] & ~0x7FFFFFFFFULL | tex0;
	gDirty |= flags[context];
	SetTextureMipmaps(context, numMipmaps);
}

// A texture that is in the memory of the GS already, for example the picture itself
void
SetTextureInMemory(
	int32 context, uint32 format, uint32 bufferWidth, uint32 logWidth, uint32 logHeight, bool alpha, uint32 address)
{
	uint64 tex0;
	gTextureKeys[context] = 0;
	if (alpha) {
		//! FAKE: calculated in both branches
		uint32 base = address >> 6;
		tex0 = (uint64)logHeight << 30 | 1ULL << 34 | (uint64)logWidth << 26 | (uint64)format << 20 |
			(uint64)bufferWidth << 14 | base;
	} else {
		uint32 base = address >> 6;
		tex0 =
			(uint64)logHeight << 30 | (uint64)logWidth << 26 | (uint64)format << 20 | (uint64)bufferWidth << 14 | base;
	}
	uint32 flags[2] = { DIRTY_TEX0, DIRTY_TEX0_2 };
	gTex0[context] = gTex0[context] & ~0x7FFFFFFFFULL | tex0;
	SetTextureMipmaps(context, 1);
	gDirty |= flags[context];
}

void
LoadClut(int32 context, const void *data, int32 format, int32 numColours, int32 flush)
{
	uint32 flags[2] = { DIRTY_TEX0, DIRTY_TEX0_2 };
	if (data == gCurrentCluts[context])
		return;
	gCurrentCluts[context] = data;
	if (data == nil)
		return;
	uint8 *list = nil, *queue = nil;
	uint32 bitsPerPixel;
	if (!gQueueTextures)
		list = gDisplayList.Alloc(0x80);
	else
		queue = gDisplayList.Alloc(0x20);
	switch (format) {
	case PSM_CT32: bitsPerPixel = 32; break;
	case PSM_CT16:
	case PSM_CT16S: bitsPerPixel = 16; break;
	}
	if (!gQueueTextures) {
		if (numColours == 256)
			UploadTexture(list, format, 4, 4, bitsPerPixel << 5, data, gClutSpace[context].address);
		else
			UploadTexture(list, format, 3, 1, bitsPerPixel << 1, data, gClutSpace[context].address);
	} else {
		if (numColours == 256)
			UploadTextureQueued(queue, format, 4, 4, bitsPerPixel << 5, data, gClutSpace[context].address);
		else
			UploadTextureQueued(queue, format, 3, 1, bitsPerPixel << 1, data, gClutSpace[context].address);
	}
	if (flush) {
		gDisplayList.AddTag(DMA_CNT | 2, (uint64)VIF_DIRECT(2) << 32);
		sRegisterPacket *packet = (sRegisterPacket *)gDisplayList.Alloc(0x20);
		packet->tag.tag = GIF_PACKED_AD(1);
		packet->tag.regs = 0xE;
		packet->regs[0].reg = GS_TEXFLUSH; // any value
		packet->regs[0].value = 0x42;
	}
	uint64 bits = (uint64)(gClutSpace[context].address >> 6) << 37 | (uint64)format << 51 | 1ULL << 61;
	gTex0[context] = gTex0[context] & 0x1FFFFFFFFFULL | bits;
	gDirty |= flags[context];
}

uint64
GetTex0(int32 context)
{
	return gTex0[context];
}

void
SetTextureFunction(int32 context, uint32 function)
{
	uint32 flags[2] = { DIRTY_TEX0, DIRTY_TEX0_2 };
	uint64 bits = (uint64)function << 35;
	if (bits != (gTex0[context] & 3ULL << 35)) {
		gTex0[context] = gTex0[context] & ~(3ULL << 35) | bits;
		gDirty |= flags[context];
	}
}

void
SetMinFilter(int32 context, uint32 filter)
{
	uint32 flags[2] = { DIRTY_TEX1, DIRTY_TEX1_2 };
	int32 bits = filter << 6;
	if ((gTex1[context] & 7 << 6) != bits) {
		gTex1[context] = gTex1[context] & ~(7ULL << 6) | bits;
		gDirty |= flags[context];
	}
}

void
SetMagFilter(int32 context, uint32 filter)
{
	uint32 flags[2] = { DIRTY_TEX1, DIRTY_TEX1_2 };
	int32 bits = filter << 5;
	if ((gTex1[context] & 1 << 5) != bits) {
		gTex1[context] = gTex1[context] & ~(1ULL << 5) | bits;
		gDirty |= flags[context];
	}
}

void
SetMipmapBias(int32 context, uint32 l, uint32 k, uint32 fixed)
{
	uint64 mask = 0xFFFULL << 32 | 3 << 19 | 1;
	uint32 flags[2] = { DIRTY_TEX1, DIRTY_TEX1_2 };
	uint64 bits = (uint64)k << 32 | (uint64)l << 19 | fixed;
	if ((gTex1[context] & mask) != bits) {
		gTex1[context] = gTex1[context] & ~mask | bits;
		gDirty |= flags[context];
	}
}

// Exponent plus a polynomial for the mantissa
float
Log2(float x)
{
	int32 bits = *(int32 *)&x;
	*(int32 *)&x = bits & ~0x3F800000 | 0x3F800000;
	int32 exponent = (bits >> 23 & 0x7F) - 127; //! @bug only 7 bits: wrong for 2.0 and more (its exponent is 128)
	CVuVector powers;
	powers.w = 1.0f;
	powers.z = x;
	powers.y = x * x;
	powers.x = x * x * x;
	return exponent + DotProduct4(powers, *(const CVuVector *)gLogCoefficients);
}

void
Draw3DSetTextureMatrix(const cTextureMatrix *matrix)
{
	struct sRows {
		uint32 v[12];
	};
	gDisplayList.AddTag(DMA_CNT | 3, VIF_CODES(VIF_FLUSHE, VIF_UNPACK(3, &vuDataTextureMatrix)));
	*(sRows *)gDisplayList.Alloc(sizeof(sRows)) = *(const sRows *)matrix;
}

void
SetFrameBuffer(int32 context, uint32 address, uint32 width, uint32 height, uint32 format, uint32 mask)
{
	uint64 registers[2] = { GS_FRAME_1, GS_FRAME_2 };
	sDisplayRect rect;
	rect.x = 0.0f;
	rect.y = 0.0f;
	rect.w = width;
	rect.h = height;
	SetGSRegister(
		registers[context], (uint64)mask << 32 | (uint64)(int32)(format << 24) | (width >> 6) << 16 | address >> 11);
	SetScissor(context, &rect);
}

void
SetZBuffer(int32 context, uint32 address, uint32 format, uint32 mask)
{
	uint64 registers[2] = { GS_ZBUF_1, GS_ZBUF_2 };
	SetGSRegister(registers[context], (uint64)mask << 32 | (uint64)(format & 0xF) << 24 | address >> 11);
}

void
ResetGSState()
{
	gCurrentCluts[0] = nil;
	gTextureKeys[0] = 0;
	gTextureKeys[1] = 0;
	gCurrentCluts[1] = nil;
}

void
SetLightsDirty()
{
	gDirty |= DIRTY_LIGHTS;
}

void
SetDirty(uint32 flags) // everything else is sent now
{
	ClearDirty(flags);
	FlushConstants();
	gDirty = flags;
}

void
ClearDirty(uint32 flags)
{
	gDirty &= ~flags;
}

void
BeginBatch()
{
	gCullingProgram->Load();
	gCullingProgram->Wait();
	gCullingDirty = 7;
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

static void UpdateCulling();

// Six bits for the planes of the picture, six for those of the larger area in which the GS cuts by itself
int32
IsSphereInFrustum(const CVuVector *sphere, int32 mode)
{
	int32 outside, inside;
	VuSetData(0xDC);
	if (gCullingDirty)
		UpdateCulling();
	uint32 program;
	if (mode == 0)
		program = gCullingProgram->GetAddress(&vu0TestSphere);
	else
		program = gCullingProgram->GetAddress(&vu0TestSphere2);
	VuTestSphere(program, sphere, &outside, &inside);
	outside &= 0xFFF;
	inside &= 0xFFF;
	if ((inside & 0x3F) == 0x3F)
		return gVisibility = 1;
	if (outside & 0x3F)
		return gVisibility = 0;
	if ((inside & 0xFC0) == 0xFC0)
		return gVisibility = 1;
	return gVisibility = 2;
}

int32
TestBound(const RslV4 *bound, int32 isBox)
{
	int32 outside, inside;
	VuSetData(0xDC);
	if (gCullingDirty)
		UpdateCulling();
	uint32 program;
	if (isBox == 0)
		program = gCullingProgram->GetAddress(&vu0TestBox);
	else
		program = gCullingProgram->GetAddress(&vu0TestBox2);
	VuTestBox(program, (const CVuVector *)bound, &outside, &inside);
	outside &= 0xFFF;
	inside &= 0xFFF;
	if ((inside & 0x3F) == 0x3F)
		return gVisibility = 1;
	if ((outside & 0x3F) != 0x3F)
		return gVisibility = 0;
	if ((inside & 0xFC0) == 0xFC0)
		return gVisibility = 1;
	return gVisibility = 2;
}

#define SetPlane(matrix, row, A, B, C, D) \
	matrix.right.row = A; \
	matrix.up.row = B; \
	matrix.at.row = C; \
	matrix.pos.row = D

static void
UpdateCulling() // 0x29F438
{
	if (gCullingDirty & 1) {
		float width = gFrustum.width;
		float widthLarge = width / gGuardBand.x;
		float height = width / gFrustum.height;
		float heightLarge = height / gGuardBand.y;
		CVuVector n;
		n.y = -width;
		n.z = 0.0f;
		n.w = 0.0f;
		n.x = 1.0f;
		Normalise3(n);
		SetPlane(gCullingPlanes[2], w, n.x, 0.0f, n.y, 0.0f);
		SetPlane(gCullingPlanes[2], z, -n.x, 0.0f, n.y, 0.0f);
		n.x = 1.0f;
		n.y = -height;
		Normalise3(n);
		SetPlane(gCullingPlanes[2], y, 0.0f, n.x, n.y, 0.0f);
		SetPlane(gCullingPlanes[2], x, 0.0f, -n.x, n.y, 0.0f);
		SetPlane(gCullingPlanes[1], w, 0.0f, 0.0f, 1.0f, -gFrustum.farZ);
		SetPlane(gCullingPlanes[1], z, 0.0f, 0.0f, -1.0f, gFrustum.nearZ);
		n.x = 1.0f;
		n.y = -widthLarge;
		Normalise3(n);
		SetPlane(gCullingPlanes[1], y, n.x, 0.0f, n.y, 0.0f);
		SetPlane(gCullingPlanes[1], x, -n.x, 0.0f, n.y, 0.0f);
		n.x = 1.0f;
		n.y = -heightLarge;
		Normalise3(n);
		SetPlane(gCullingPlanes[0], w, 0.0f, n.x, n.y, 0.0f);
		SetPlane(gCullingPlanes[0], z, 0.0f, -n.x, n.y, 0.0f);
		SetPlane(gCullingPlanes[0], y, 0.0f, 0.0f, 1.0f, -gFrustum.farZ);
		SetPlane(gCullingPlanes[0], x, 0.0f, 0.0f, -1.0f, gFrustum.nearZ);
		VuSetPlanes(gCullingProgram->GetAddress(&vu0SetPlanes), gCullingPlanes);
		gCullingDirty |= 2 | 4;
	}
	if (gCullingDirty & 2) {
		VuSetMatrix(gCullingProgram->GetAddress(&vu0SetView), &gViewMatrix);
		gCullingDirty |= 4;
	}
	if (gCullingDirty & 4)
		VuSetMatrix(gCullingProgram->GetAddress(&vu0SetWorld), &gWorldMatrix);
	gCullingDirty = 0;
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
CollectTextureRegisters()
{
	if (gDirty & DIRTY_TEX0)
		SetGSRegister((uint64)GS_TEX0_1, gTex0[0]);
	if (gDirty & DIRTY_TEX0_2)
		SetGSRegister((uint64)GS_TEX0_2, gTex0[1]);
	if (gDirty & DIRTY_TEX1)
		SetGSRegister((uint64)GS_TEX1_1, gTex1[0]);
	if (gDirty & DIRTY_TEX1_2)
		SetGSRegister((uint64)GS_TEX1_2, gTex1[1]);
}

struct sRegisterList {
	uint64 dma;
	uint32 vif[2];
	sGifTag tag;
};

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
SendGSRegisters()
{
	if (gNumGSRegisters) {
		sRegisterList *list = (sRegisterList *)gDisplayList.AllocQuads(gNumGSRegisters + 2);
		uint32 size = gNumGSRegisters + 1;
		list->dma = size | DMA_CNT;
		list->vif[0] = VIF_FLUSHE;
		list->vif[1] = VIF_DIRECT(size);
		list->tag.tag = GifTag(gNumGSRegisters, 1, 1);
		list->tag.regs = 0xE;
		tGSRegister *regs = (tGSRegister *)list;
		for (uint32 i = 0; i < (uint32)gNumGSRegisters; i++) {
			regs[i + 2].value = gaGSRegisters[i].value;
			regs[i + 2].reg = gaGSRegisters[i].reg;
		}
		gNumGSRegisters = 0;
	}
}

void
FlushState()
{
	CollectTextureRegisters();
	gDirty &= ~DIRTY_TEXTURES;
	SendGSRegisters();
}

void
FlushGSRegisters()
{
	CollectTextureRegisters();
	gDirty &= ~DIRTY_TEXTURES;
	SendGSRegisters();
}

void
CallDisplayList(void *list)
{
	FlushConstants();
	SendGSRegisters();
	gDisplayList.Add(DMA_TAG(DMA_CALL, list));
	gDisplayList.Add(0);
}

void
DrawStrip(void *data, uint32 size) // size in 16 bytes
{
	FlushConstants();
	SendGSRegisters();
	uint64 tag = DMA_TAG(DMA_REF, data);
	tag |= size << 4 >> 4;
	gDisplayList.AddTag(tag, 0);
}

// The same model several times: one list with the vertices, one with the state for each instance
void
BeginParts()
{
	gDrawingParts = true;
	gDirty |= DIRTY_FORMAT;
}

void
EndParts()
{
	gDrawingParts = false;
	gCurrentPart = nil;
	gDirty |= DIRTY_FORMAT;
}

void
SetPart(void *part)
{
	if (gCurrentPart != part) {
		gCurrentPart = part;
		gDirty |= DIRTY_PART;
	}
}

void
DrawPart(cMatrixState *matrix)
{
	FlushConstants();
	SendGSRegisters();
	if (gDirty & DIRTY_PART) {
		gDisplayList.Add(DMA_TAG(DMA_CALL, gCurrentPart));
		gDisplayList.Add(0);
		gDirty &= ~DIRTY_PART;
	}
	gDisplayList.Add(DMA_TAG(DMA_CALL, matrix));
	gDisplayList.Add(0);
}

struct sStreamTag {
	void SetCommand(uint32 command)
	{
		*(uint64 *)this = DMA_CNT;
		vif[0] = 0;
		vif[1] = command;
	}
	uint32 dma, address, vif[2];
	void Set(uint32 first, uint32 second, uint64 tag)
	{
		*(uint64 *)this = tag;
		vif[0] = first;
		vif[1] = second;
	} // order of the parameters from the code; name ours
};
#define STREAM(bit, n, k, unpack) \
	if (format & (bit)) { \
		uint32 address = first * 16 + (uint32)streams[n]; \
		uint32 command = layout.commands[4 + (k)] | (unpack); \
		tag->Set(0, num << 16 | command, (uint64)(uint32)(num | DMA_REF) | (uint64)address << 32); \
		tag++; \
	}

// Vertices as separate streams of 16 bytes for each value, in batches that fit into the memory of the vector unit
void
DrawStreams(const void *const *streams, uint32 numVertices, int32 format)
{
	uint32 numBatches = 0;
	uint32 first = 0;
	FlushConstants();
	SendGSRegisters();
	cVertexFormat layout;
	layout.Create(gStageList->m_pVertexProgram, format, 0);
	while (first != numVertices) {
		uint32 end = first + layout.numVertices;
		//! MAYBE: a variable of its own is needed for the match
		bool more = end < numVertices;
		uint32 next = end - 2; // a strip: the last two vertices are used again
		if (!more)
			next = numVertices;
		first = next;
		numBatches++;
	}
	uint32 bits = format;
	uint32 numTags = 3;
	while (bits) {
		numTags += bits & 1;
		bits >>= 1;
	}
	sStreamTag *tag = (sStreamTag *)gDisplayList.AllocQuads(numTags * numBatches + 3);
	tag->Set(0x20000000, 0x40404040, DMA_REF); // STMASK: w comes from the row register
	tag++;
	tag->Set(0, 0x30000000, DMA_CNT | 1); // STROW
	tag++;
	*(CVuVector *)tag = CVuVector(0.0f, 0.0f, 0.0f, 0.0f);
	tag++;
	first = 0;
	while (first != numVertices) {
		uint32 num = layout.numVertices;
		uint32 next;
		if (first + num >= numVertices) {
			next = numVertices;
			num = numVertices - first;
		} else
			next = first + num - 2;
		uint32 command = layout.commands[4] - 1 | 0x6C018000;
		*(uint64 *)tag = DMA_CNT | 1;
		tag->vif[0] = 0;
		tag->vif[1] = command;
		tag++;
		((uint32 *)tag)[3] = num | 0x8000;
		((uint32 *)tag)[0] = 0;
		((uint32 *)tag)[1] = 0;
		((uint32 *)tag)[2] = num;
		tag++;
		STREAM(1, 0, 0, 0x7C008000)
		STREAM(2, 1, 1, 0x6C008000)
		STREAM(4, 3, 2, 0x7C008000)
		STREAM(8, 2, 3, 0x6C008000)
		STREAM(0x10, 4, 4, 0x6C008000)
		STREAM(0x20, 5, 5, 0x6C008000)
		tag->SetCommand(0x14000006); // MSCAL 6: draw
		first = next;
		tag++;
	}
}

// Sends everything that the vector unit needs and that has changed
void
FlushConstants() // 0x2A02F0
{
	if (gDirty & DIRTY_PROGRAM) {
		gDisplayList.AddTag(DMA_TAG(DMA_CALL, gStageList->GetList()), (uint64)VIF_FLUSHE << 32);
		cStageList *stages = gStageList;
		sStageRing *ring = &stages->m_stages;
		sStage::iterator end(ring->end());
		for (sStage::iterator stage(ring->begin()); !(stage == end); ++stage)
			if (stage->functions.begin)
				stage->functions.begin(stages, stage->functions.arg1, stage->functions.arg2);
	}
	if (gDirty & DIRTY_SHADER) {
		gDisplayList.AddTag(DMA_TAG(DMA_CALL, gShader), (uint64)VIF_FLUSHE << 32);
	}
	if (gDirty & DIRTY_FORMAT) {
		struct sCommands {
			uint32 v[12];
		};
		cVertexFormat layout;
		layout.Create(gStageList->m_pVertexProgram, gVertexFormat, gDrawingParts);
		gDisplayList.AddTag(DMA_CNT | 3, (uint64)VIF_FLUSHE << 32);
		*(sCommands *)gDisplayList.Alloc(sizeof(sCommands)) = *(sCommands *)layout.commands;
	}
	if (gDirty & DIRTY_PROGRAM) {
		cStageList *stages = gStageList;
		sStageRing *ring = &stages->m_stages;
		sStage::iterator end(ring->end());
		for (sStage::iterator stage(ring->begin()); !(stage == end); ++stage)
			if (stage->functions.setConstants)
				stage->functions.setConstants(stage->data, stage->functions.arg1, stage->functions.arg2);
	} else if (gDirty & DIRTY_LIGHTS) {
		cStageList *stages = gStageList;
		sStageRing *ring = &stages->m_stages;
		sStage::iterator end(ring->end());
		for (sStage::iterator stage(ring->begin()); !(stage == end); ++stage)
			if (stage->functions.setLights)
				stage->functions.setLights(stage->data, stage->functions.arg1, stage->functions.arg2);
	}
	if (gDirty & (DIRTY_PROGRAM | DIRTY_LIGHTS) &&
		(gDirty & (DIRTY_WORLD | DIRTY_VIEW)) != (DIRTY_WORLD | DIRTY_VIEW)) {
		uint32 view = 0, world = 0; // the parts of the program for matrices that will not be sent below
		if (!(gDirty & DIRTY_VIEW))
			view = VIF_MSCAL(&vuLightsAfterView);
		if (!(gDirty & DIRTY_WORLD))
			world = VIF_MSCAL(&vuLightsAfterWorld);
		gDisplayList.AddTag(DMA_CNT, VIF_CODES(view, world));
	}
	if (gDirty & DIRTY_BATCHMODE) {
		gDisplayList.AddTag(DMA_TAG(DMA_CALL, gBatchPrograms[gBatchMode]->parts[0]->list), VIF_FLUSHE);
		gDisplayList.AddTag(DMA_TAG(DMA_CALL, gBatchPrograms[gBatchMode]->parts[1]->list), 0);
		gDisplayList.AddTag(DMA_TAG(DMA_CALL, gBatchPrograms[gBatchMode]->parts[2]->list), 0);
	}
	if (gDirty & DIRTY_CONSTANTS) {
		gDisplayList.AddTag(DMA_CNT | 5, VIF_CODES(VIF_FLUSHE, VIF_UNPACK(5, &vuDataConstants)));
		*(sConstants *)gDisplayList.Alloc(sizeof(sConstants)) = gConstants;
	}
	if (gDirty & DIRTY_VIEWPORT) {
		gDisplayList.AddTag(DMA_CNT, VIF_FLUSHE);
		gDisplayList.Add(DMA_CNT | 5);
		gDisplayList.Add(VIF_CODES(VIF_STCYCL, VIF_UNPACK(4, &vuDataViewport)));
		uint32 program = VU_PROGRAM(&vuSetProjection);
		gDisplayList.Add(gViewportMatrix.right);
		gDisplayList.Add(gViewportMatrix.up);
		gDisplayList.Add(gViewportMatrix.at);
		gDisplayList.Add(gViewportMatrix.pos);
		gDisplayList.Add32(0x14000000 | program);
		gDisplayList.Add32(0);
		gDisplayList.Add32(0);
		gDisplayList.Add32(0);
		gDisplayList.AddTag(DMA_CNT | 1, VIF_CODES(VIF_FLUSHE, VIF_UNPACK(1, &vuDataGuardBand)));
		gDisplayList.Add((const CVuVector &)gGuardBand);
	}
	if (gDirty & DIRTY_PROJECTION) {
		gDisplayList.AddTag(DMA_CNT, VIF_FLUSHE);
		gDisplayList.Add(DMA_CNT | 5);
		gDisplayList.Add(VIF_CODES(VIF_STCYCL, VIF_UNPACK(4, &vuDataProjection)));
		uint32 program = VU_PROGRAM(&vuSetProjection);
		gDisplayList.Add(gProjectionMatrix.right);
		gDisplayList.Add(gProjectionMatrix.up);
		gDisplayList.Add(gProjectionMatrix.at);
		gDisplayList.Add(gProjectionMatrix.pos);
		gDisplayList.Add32(0x14000000 | program);
		gDisplayList.Add32(0);
		gDisplayList.Add32(0);
		gDisplayList.Add32(0);
		gDisplayList.Add(DMA_CNT | 6);
		gDisplayList.Add((uint64)VIF_UNPACK(6, &vuDataPlanes) << 32);
		struct sPlanes {
			cVuPlane v[6];
		};
		*(sPlanes *)gDisplayList.Alloc(sizeof(sPlanes)) = *(sPlanes *)gFrustumPlanes;
	}
	if (gDirty & DIRTY_VIEW) {
		gDisplayList.AddTag(DMA_CNT | 1, VIF_CODES(VIF_FLUSHE, VIF_UNPACK(1, &vuDataCamera)));
		gDisplayList.Add(gCameraMatrix[3]);
		gDisplayList.AddTag(DMA_CNT, VIF_FLUSHE);
		gDisplayList.Add(DMA_CNT | 5);
		gDisplayList.Add(VIF_CODES(VIF_STCYCL, VIF_UNPACK(4, &vuDataView)));
		uint32 program = VU_PROGRAM(&vuSetView);
		gDisplayList.Add(gViewMatrix.right);
		gDisplayList.Add(gViewMatrix.up);
		gDisplayList.Add(gViewMatrix.at);
		gDisplayList.Add(gViewMatrix.pos);
		gDisplayList.Add32(0x14000000 | program);
		gDisplayList.Add32(0);
		gDisplayList.Add32(0);
		gDisplayList.Add32(0);
	}
	if (gDirty & DIRTY_WORLD && !gDrawingParts) {
		const RslMatrix *world = gWorldPtr;
		if (world == nil) {
			gDisplayList.AddTag(
				DMA_CNT | 5, VIF_CODES(VIF_STCYCL, 0x6C048000)); // to the start of the buffer that is filled
			gDisplayList.Add(gWorldMatrix.right);
			gDisplayList.Add(gWorldMatrix.up);
			gDisplayList.Add(gWorldMatrix.at);
			gDisplayList.Add(gWorldMatrix.pos);
			gDisplayList.Add32(VIF_MSCAL(&vuSetWorld));
			gDisplayList.Add32(0);
			gDisplayList.Add32(0);
			gDisplayList.Add32(0);
		} else {
			uint64 tag = DMA_TAG(DMA_REF, world);
			tag |= 4;
			gDisplayList.AddTag(tag, (uint64)0x6C048000 << 32);
			gDisplayList.AddTag(DMA_CNT, VIF_MSCAL(&vuSetWorld));
		}
	}
	CollectTextureRegisters();
	gDirty &= DIRTY_PART;
}

void
BeginLines() // 0x2A0EA8, name ours
{
	WaitForVU1();
	gWorldToClip = gProjectionMatrix * gViewMatrix * gWorldMatrix;
	CollectTextureRegisters();
	SendGSRegisters();
}

struct sLineVertex { // size 0x40
	CVuVector pos;
	cIntVector colour; // floats after ToFloat
	CVuVector uv;
	uint32 clip; // 0x30
};
static void ClipLine(sLineVertex *a, sLineVertex *b, const cVuPlane *plane, uint32 flag);
static void SendLine(int32 context, uint32 primitive, const sLineVertex *a, const sLineVertex *b);

void
DrawLine(int32 context, uint32 primitive, const sLinePoint *a, const sLinePoint *b)
{
	uint32 mask = 0x3F;
	const sLinePoint *points[2];
	sLineVertex vertices[2];
	points[0] = a;
	points[1] = b;
	uint32 i;
	for (i = 0; i < 2; i++) {
		vertices[i].pos.x = points[i]->x;
		vertices[i].pos.y = points[i]->y;
		vertices[i].pos.z = points[i]->z;
		vertices[i].pos.w = 1.0f;
		((int32 *)&vertices[i].colour)[0] = points[i]->colour[0];
		((int32 *)&vertices[i].colour)[1] = points[i]->colour[1];
		((int32 *)&vertices[i].colour)[2] = points[i]->colour[2];
		((int32 *)&vertices[i].colour)[3] = points[i]->colour[3];
		IntToVector(&vertices[i].colour);
		vertices[i].uv.x = points[i]->u;
		vertices[i].uv.y = points[i]->v;
		vertices[i].uv.z = 1.0f;
		vertices[i].pos = gWorldToClip * vertices[i].pos;
		vertices[i].clip = GetClipFlags(vertices[i].pos);
	}
	const cVuPlane *plane = gFrustumPlanes;
	for (i = 0; i < 7; i++) {
		uint32 both = vertices[0].clip, other = vertices[1].clip;
		uint32 any = both | other;
		both &= other;
		if (both & mask)
			break; // both ends on the wrong side of a plane
		any &= mask;
		if (any == 0) {
			SendLine(context, primitive, &vertices[0], &vertices[1]);
			break;
		}
		if (any & 1 << i)
			ClipLine(&vertices[0], &vertices[1], plane, 1 << i);
		mask <<= 1;
		mask &= 0x3F;
		plane++;
	}
}

void
EndLines()
{
} // 0x2A12D0

static void
ClipLine(sLineVertex *a, sLineVertex *b, const cVuPlane *plane, uint32 flag) // 0x2A12D8
{
	float distA = plane->Distance(a->pos);
	float distB = plane->Distance(b->pos);
	sLineVertex result;
	if (a->clip & flag) {
		float t = -distB / (distA - distB);
		float s = 1.0f - t;
		result.pos = s * b->pos + t * a->pos;
		(CVuVector &)result.colour = s * (CVuVector &)b->colour + t * (CVuVector &)a->colour;
		result.uv = s * b->uv + t * a->uv;
		*a = result;
		a->clip = GetClipFlags(a->pos);
	} else {
		float t = -distA / (distB - distA);
		float s = 1.0f - t;
		result.pos = s * a->pos + t * b->pos;
		(CVuVector &)result.colour = s * (CVuVector &)a->colour + t * (CVuVector &)b->colour;
		result.uv = s * a->uv + t * b->uv;
		*b = result;
		b->clip = GetClipFlags(b->pos);
	}
}

struct sLinePacket {
	uint64 dma;
	uint32 vif[2];
	sGifTag tag;
	tGSRegister primitive;
	struct {
		tGSRegister st, rgbaq, xyzf;
	} vertices[2];
};

static void
SendLine(int32 context, uint32 primitive, const sLineVertex *a, const sLineVertex *b) // 0x2A1588
{
	const sLineVertex *vertices[2];
	vertices[0] = a;
	vertices[1] = b;
	uint32 direct = VIF_DIRECT(8);
	sLinePacket *packet = (sLinePacket *)gDisplayList.Alloc(sizeof(sLinePacket));
	uint32 flush = VIF_FLUSHE;
	packet->dma = DMA_CNT | 8;
	packet->vif[0] = flush;
	packet->vif[1] = direct;
	packet->tag.tag = GIF_PACKED_AD(7);
	packet->tag.regs = 0xE;
	tGSRegister *reg = &packet->primitive;
	if (context == 0)
		primitive &= ~PRIM_CTXT;
	else
		primitive |= PRIM_CTXT;
	primitive |= PRIM_LINE;
	reg->reg = 0; // PRIM
	reg->value = primitive;
	reg++;
	for (uint32 i = 0; i < 2; i++) {
		CVuVector uv;
		cIntVector colour = vertices[i]->colour;
		CVuVector pos = gViewportMatrix * vertices[i]->pos;
		float q = 1.0f / pos.w;
		pos = q * pos;
		uv = q * vertices[i]->uv;
		VectorToFixed4(&pos);
		VectorToInt(&colour);
		uint64 fog = 0xFFULL << 56; // 255: no fog
		reg[0].reg = 2; // ST
		reg[0].value = (uint64) * (uint32 *)&uv.y << 32 | *(uint32 *)&uv.x;
		reg[1].reg = 1; // RGBAQ
		reg[1].value = (uint64) * (uint32 *)&uv.z << 32 | (uint64)(uint8)colour.w << 24 |
			(uint64)(uint8)colour.z << 16 | (uint64)(uint8)colour.y << 8 | (uint8)colour.x;
		reg[2].reg = 4; // XYZF2
		uint64 value = (uint64)(*(uint32 *)&pos.z >> 4) << 32 | fog;
		value |= (uint64) * (uint32 *)&pos.y << 16;
		reg[2].value = value | *(uint32 *)&pos.x;
		reg += 3;
	}
}

// Lines in space are cut and projected here, the vector unit only does triangles
void
WaitForVU1()
{
	gDisplayList.Add(DMA_CNT);
	gDisplayList.Add((uint64)VIF_FLUSHA << 32);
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
unk_2A1920()
{
}

// Position on the screen
void
RslCameraProjectPoint(float x, float y, float z, float *outX, float *outY, float *outW,
	float *outZ) // 0x2A1928 (the tables call it Multiply4x4)
{
	CVuVector unused; //! GUESS: unused, inferred from the size of the frame
	CVuVector v;
	v.x = x;
	v.y = y;
	v.z = z;
	v.w = 1.0f;
	v = gViewToScreen * v;
	*outW = v.w;
	if (v.w <= 0.0f) {
		*outZ = 0.0f;
		*outW = 0.0f;
		*outY = 0.0f;
		*outX = 0.0f;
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
	float w = gProjectionToScreen.at.w * z;
	float screenZ = gProjectionToScreen.at.z * z + gProjectionToScreen.pos.z;
	return screenZ / w;
}

struct sPositionRange {
	RslV4 scale, offset;
	uint32 vif[4];
};

void
SetPositionRange(float x, float y, float z) // positions are 16 bit numbers for -x to x
{
	FlushConstants();
	gDisplayList.AddTag(DMA_CNT | 3, (uint64)0x6C028000 << 32);
	float *data = (float *)gDisplayList.Alloc(0x30);
	float minX = -x, minY = -y, minZ = -z;
	float steps = 65535.0f;
	float stepX = (x - minX) / steps, stepY = (y - minY) / steps, stepZ = (z - minZ) / steps;
	float *p = data;
	*p++ = stepX;
	*p++ = stepY;
	*p++ = stepZ;
	p++;
	*p++ = minX - stepX * -32768.0f;
	*p++ = minY - stepY * -32768.0f;
	*p++ = minZ - stepZ * -32768.0f;
	p++;
	data[7] = data[3] = 1.0f;
	*(uint32 *)p++ = 0;
	*(uint32 *)p++ = 0;
	*(uint32 *)p++ = 0;
	*(uint32 *)p++ = 0x14000000; // MSCAL 0
}

void
SetTextureScissor(int32 address)
{
	gTextureSpace[0].address = address;
}

int32
GetTextureScissor()
{
	return gTextureSpace[0].address;
}

void
SetTextureMipmaps(int32 stage, int32 num)
{
	uint32 flags[2] = { DIRTY_TEX1, DIRTY_TEX1_2 };
	uint64 bits = (uint32)((num - 1) << 2);
	if ((gTex1[stage] & 7 << 2) != bits) {
		gTex1[stage] = gTex1[stage] & ~(7ULL << 2) | bits;
		gDirty |= flags[stage];
	}
}
