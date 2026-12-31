// The display library: builds the list that the DMA controller sends to the vector unit and the Graphics Synthesizer.
// The PSP version has the class Display for it; the tables of the PS2 version have those names at wrong addresses, so
// nearly all names here are ours
#pragma once
#include "vector.h"
#include "texturematrix.h"
#include "stages.h"
class CMatrix;
class cShader;

// Two buffers of tags and data; while one is filled the other is sent
struct sDisplayList { // size 0x1CCD10
	enum { BUFFERSIZE = 0xE6670 };
	uint32 m_frame;  // 0x00
	volatile int32 m_vblanks; // 0x04, since the last picture
	volatile int32 m_ready;  // 0x08, buffer that waits to be drawn, -1: none
	volatile int32 m_drawing; // 0x0C, buffer whose picture is not yet shown
	int32 unk_10;
	int32 m_building; // 0x14, buffer that is filled
	uint8 *m_current; // 0x18
	uint8 *m_end;  // 0x1C: data that has to live as long as the list is taken from the end of the buffer
	uint8 m_buffers[2][BUFFERSIZE]; // 0x20
	int32 m_inFrame; // 0x1CCD00

	sDisplayList();  // 0x2B51B0
	void Open();  // 0x2B51F8
	void SendBuffer(); // 0x2B5398
	void EndFrame(); // 0x2B5400
	void VBlank();  // 0x2B5528
	void WaitForDrawing(); // 0x2B5540
	bool IsInUse(int32 buffer); // 0x2B55B0
	void BeginFrame(); // 0x2B5608
	void SelectBuffer(); // 0x2B5698
	// both ends of the buffer that is filled; with the 16 bytes that end the list
	uint32 GetUsed(); // 0x1D0318
	uint32 GetFree() { return BUFFERSIZE - GetUsed(); }

	void Add(uint64 v)
	{
		uint64 *p = (uint64 *)m_current;
		*p++ = v;
		m_current = (uint8 *)p;
	}  // names ours
	void Add32(uint32 v)
	{
		uint32 *p = (uint32 *)m_current;
		*p++ = v;
		m_current = (uint8 *)p;
	}
	void Add(const CVuVector &v)
	{
		CVuVector *p = (CVuVector *)m_current;
		*p++ = v;
		m_current = (uint8 *)p;
	} // the hardware ignores the lowest 4 bits: the list is aligned then
	uint8 *AllocQuads(uint32 num)
	{
		uint8 *p = m_current;
		m_current += num * 16;
		return p;
	} // name ours
	uint8 *Alloc(uint32 size)
	{
		uint8 *p = m_current;
		m_current = p + size;
		return p;
	}
	void AddCall(void *list)
	{
		uint64 *p = (uint64 *)m_current;
		*p++ = (uint64)(intptr)list << 32 | 0x50000000;
		m_current = (uint8 *)p;
		*p = 0;
		m_current = (uint8 *)(p + 1);
	} // DMA tag `call`, names ours
	uint8 *AllocFromEnd(uint32 size)
	{
		size = (size + 15) & ~15;
		m_end -= size;
		return m_end;
	} // name ours, CMemoryCard::FillFirstFileWithGuff
	uint8 *EndCall()
	{
		uint8 *tag = m_current;
		*(uint64 *)tag = 0x60000000;
		((uint32 *)tag)[2] = 0;
		((uint32 *)tag)[3] = 0;
		return tag;
	} // `ret`
	void AddTag(uint64 dma, uint64 vif)
	{
		Add(dma);
		Add(vif);
	}
} __attribute__((aligned(16)));
extern sDisplayList gDisplayList; // 0x43EA70

struct C_Texture { // the real raster; flags ok, name from the tables
	void *data;
	union {
		int32 flags; // for reading single bits of the whole word
		struct {
			uint32 logWidth : 6;
			uint32 logHeight : 6;
			uint32 depth : 6; // 4 or 8 bits
			uint32 wrapU : 1;
			uint32 wrapV : 1;
			uint32 numMipmaps : 4; // smaller pictures
			uint32 swizzled : 8;
		};
	};
	int32 GetWrapU() { return flags >> 18 & 1; }
	int32 GetWrapV() { return flags >> 19 & 1; }
	uint32 GetNumMipmaps() { return (uint32)flags >> 20 & 0xF; }
};

// The texture unit; from here on size 0x24
class cGSDevice {
public:
	float m_scaleU, m_scaleV; // 0x00
	int32 m_wrapU, m_wrapV;  // 0x08
	int32 m_mipmapBias;  // 0x10
	float m_mipmapFactor;  // 0x14, copy of gMipmapFactor
	int32 m_mipmapFactorLog; // 0x18: its logarithm in 1/16
	C_Texture *m_textures[2]; // 0x1C, for both contexts
	cGSDevice();  // 0x2B5720
	void Flush();  // 0x2B5748, forgets the values
	void SetTextureScale(float u, float v); // 0x2B57A8
	void GetWrap(int32 &u, int32 &v); // 0x2B5858
	void SetWrap(int32 u, int32 v);  // 0x2B5878: SetSamplerState in the tables
	void SetRegion(int32 u, int32 v, int32 minU, int32 maxU, int32 minV,
		int32 maxV); // 0x2B58D8, name ours: repeats a part of the texture only
	void SetTextureStage(C_Texture *texture, int32 stage, int32 isOpaque); // 0x2B5A18
	void FlushTextures(); // 0x2B5B78, name ours
	void SetShaderConstantArrayVec4F(int32 bias); // 0x2B5968, name of the tables; bias of the smaller pictures in 1/16
};
extern cGSDevice gGSDevice; // 0x60B780

struct sDisplayRect {
	float x, y, w, h;
};

// State. Flags of what has to be sent before something is drawn
enum {
	DIRTY_PROGRAM = 1,
	DIRTY_SHADER = 2,
	DIRTY_FORMAT = 4,
	DIRTY_CONSTANTS = 8,
	DIRTY_LIGHTS = 0x10,
	DIRTY_TEX1 = 0x20,
	DIRTY_TEX1_2 = 0x40,
	DIRTY_TEX0 = 0x80,
	DIRTY_TEX0_2 = 0x100,
	DIRTY_WORLD = 0x200,
	DIRTY_VIEW = 0x400,
	DIRTY_PROJECTION = 0x800,
	DIRTY_VIEWPORT = 0x1000,
	DIRTY_BATCHMODE = 0x2000,
	DIRTY_TEXTURES = DIRTY_TEX1 | DIRTY_TEX1_2 | DIRTY_TEX0 | DIRTY_TEX0_2,
	DIRTY_PART = 0x80000000
};
enum {
	PRIM_LINE = 1,
	PRIM_TRIANGLE_FAN = 5,
	PRIM_IIP = 8,
	PRIM_TME = 0x10,
	PRIM_FGE = 0x20,
	PRIM_ABE = 0x40,
	PRIM_CTXT = 0x200
}; // GS register PRIM
void SetDrawBuffers(const int32 *texture, const int32 *clut, const int32 *texture2,
	const int32 *clut2); // 0x29D360: where in the memory of the GS there is room for textures and their colours
						 // (address, size), for both contexts
void ClearDrawDisplayListVerts(); // 0x29D4A0, name of the tables: waits until everything is drawn
void SetWorldMatrix2(CMatrix &matrix); // 0x29D4E0
void SetClipMatrix(const CMatrix *matrix, const CVector *viewOffset); // 0x29D520
void SetWorldMatrix(const RslMatrix *matrix); // 0x29D5B0
void SetSkinWorldMatrix(); // 0x29D600: the matrices of the bones contain it
#ifdef LCS_LIBRW
void SetViewMatrix(const CVuVector *axes, const CVuVector *position, const CVector &offset);
#else
void SetViewMatrix(const CVuVector *axes, const CVuVector *position); // 0x29D620
#endif
void SetProjection(float width, float height, float nearZ, float farZ); // 0x29D790
void SetViewport(const sDisplayRect *rect, int32 depthBits, float offsetX, float offsetY); // 0x29DA00
void SetDepthRange(float nearZ, float farZ); // 0x29DC10
void EnableDepthOffset(bool on); // 0x29DC58
void SetShader(cShader *shader); // 0x29DCA8
void SetVertexFormat(int32 format); // 0x29DD00
void SetBatchMode(int32 mode); // 0x29DD20
void SetClipping(bool on); // 0x29DDE0 (the tables call it Display::RenderTriList)
void SetMaterialColour(uint32 colour); // 0x29DE48
void EnableFog(int32 context, bool on); // 0x29DEE8
void SetFogColour(uint32 colour); // 0x29DF88
void SetFogRange(float start, float end); // 0x29DFD8
void SetScissor(int32 context, const sDisplayRect *rect); // 0x29E058
bool IsClipping(); // 0x29E158
void SetPrimitive(int32 context, uint32 bits); // 0x29E188
void SetPrimitiveBits(int32 context, uint32 bits, int32 on); // 0x29E228
void SetMinFilter(int32 context, uint32 filter); // 0x29ED28
void SetMagFilter(int32 context, uint32 filter); // 0x29ED98
void LoadTexture(int32 context, uint32 format, uint32 logWidth, uint32 logHeight, uint32 numMipmaps, bool alpha,
	uint32 transparency, const void *data, uint32 swizzled); // 0x29E278, this and the next: names ours
void SetTextureInMemory(int32 context, uint32 format, uint32 bufferWidth, uint32 logWidth, uint32 logHeight, bool alpha,
	uint32 address); // 0x29E8A8
void LoadClut(int32 context, const void *data, int32 format, int32 numColours, int32 flush); // 0x29E9B0
uint64 GetTex0(int32 context); // 0x29EC88
void SetTextureFunction(int32 context, uint32 function); // 0x29ECA0: 0 modulate, 1 decal, 2 and 3 highlight
void SetMipmapBias(int32 context, uint32 l, uint32 k, uint32 fixed); // 0x29EE08
float Log2(float x); // 0x29EEB8
void SetFrameBuffer(int32 context, uint32 address, uint32 width, uint32 height, uint32 format, uint32 mask); // 0x29F000
void SetZBuffer(int32 context, uint32 address, uint32 format, uint32 mask); // 0x29F120
void Draw3DSetTextureMatrix(const cTextureMatrix *matrix); // 0x29EF40
void ResetGSState(); // 0x29F198
void SetLightsDirty(); // 0x29F1C0
void SetDirty(uint32 flags); // 0x29F1D0
void ClearDirty(uint32 flags); // 0x29F200
void BeginBatch(); // 0x29F218
void EndBatch(); // 0x29F248
int32 GetCurrentVisibility(); // 0x29F250: 2 needs clipping
int32 IsSphereInFrustum(const CVuVector *sphere, int32 mode); // 0x29F258: 0 not visible, 1 inside, 2 needs clipping
int32 TestBound(const RslV4 *bound, int32 isBox); // 0x29F348
void FlushState(); // 0x29F708
void FlushGSRegisters(); // 0x29F8E0, the same function again
void CallDisplayList(void *list); // 0x29FAB8
void DrawStrip(void *data, uint32 size); // 0x29FBC0
void BeginParts();
void EndParts();
void SetPart(void *part);
void DrawPart(cMatrixState *matrix); // 0x29FCE8, 0x29FD00, 0x29FD18, 0x29FD40
void DrawStreams(const void *const *streams, uint32 numVertices, int32 format); // 0x29FE98
void FlushConstants(); // 0x2A02F0
void BeginLines(); // 0x2A0EA8
struct sLinePoint {
	float x, y, z;
	uint8 colour[4];
	float u, v;
};
void DrawLine(int32 context, uint32 primitive, const struct sLinePoint *a, const struct sLinePoint *b); // 0x2A10C8
void EndLines(); // 0x2A12D0, empty, name ours
void UpdateViewProjection(); // 0x2A17E0
uint32 RslCalcScreenZ(float z); // 0x2A1A10
void SetPositionRange(float x, float y, float z); // 0x2A1A58
void SetTextureScissor(int32 address);
int32 GetTextureScissor(); // 0x2A1B90, 0x2A1BA0: names wrong, the address of the room for textures of the first context
void unk_2A1920(); // empty
void SetTextureMipmaps(int32 stage, int32 num); // 0x2A1D20
void SetTexture(C_Texture *texture, float scale); // 0x3506C0
void EnableAlphaBlending(int32 on); // 0x200760
void EnableTextureMapping(int32 on); // 0x200788
void SetPictureOffset(int32 x, int32 y); // 0x2D9B80
int32
GetFreeVideoMemory(); // 0x2D9B00 (the tables call it Display::C_Culling::SetViewMatrix): the first free page of the GS
float GetTimeInSeconds(); // 0x2B5118

extern CVector gCurrentViewOffs;

enum { // numbers of the registers of the GS
	GS_TEX0_1 = 0x06,
	GS_TEX0_2 = 0x07,
	GS_CLAMP_1 = 0x08,
	GS_CLAMP_2 = 0x09,
	GS_TEX1_1 = 0x14,
	GS_TEX1_2 = 0x15,
	GS_MIPTBP1_1 = 0x34,
	GS_MIPTBP2_1 = 0x36,
	GS_TEXA = 0x3B,
	GS_FOGCOL = 0x3D,
	GS_TEXFLUSH = 0x3F,
	GS_SCISSOR_1 = 0x40,
	GS_SCISSOR_2 = 0x41,
	GS_ALPHA_1 = 0x42,
	GS_ALPHA_2 = 0x43,
	GS_TEST_1 = 0x47,
	GS_TEST_2 = 0x48,
	GS_FRAME_1 = 0x4C,
	GS_FRAME_2 = 0x4D,
	GS_ZBUF_1 = 0x4E,
	GS_ZBUF_2 = 0x4F,
	GS_BITBLTBUF = 0x50,
	GS_TRXPOS = 0x51,
	GS_TRXREG = 0x52,
	GS_TRXDIR = 0x53
};
// GS registers that are collected here and go into the list with FlushState
struct tGSRegister {
	uint64 value, reg;
};
extern tGSRegister gaGSRegisters[]; // 0x65EFD8
extern int32 gNumGSRegisters; // 0x3D70C0
inline void
SetGSRegister(uint64 reg, uint64 value)
{
	gaGSRegisters[gNumGSRegisters].reg = reg;
	gaGSRegisters[gNumGSRegisters].value = value;
	gNumGSRegisters++;
}
void SetGSRegister(
	sDisplayList *list, int32 reg, uint64 value); // 0x2B56F0 (the tables call it Display::_SetSamplerState)
extern float gMipmapFactor PC_NAME(
	"gMipmapBias"); // 0x3D940C, name ours: by the width of the view, for the choice of the smaller pictures
inline uint64
PackAlpha(uint32 a, uint32 b, uint32 c, uint32 d, int8 fix)
{
	return (int64)fix << 32 | (uint64)d << 6 | (uint64)c << 4 | (uint64)b << 2 | (uint64)a;
} // ((a - b) * c >> 7) + d

struct sQuad {
	uint64 a, b;
};

inline uint32
sDisplayList::GetUsed() // 0x1D0318
{
	uint8 *buffer = m_buffers[m_building];
	sQuad *beforeStart = (sQuad *)(buffer - sizeof(sQuad));
	uint8 *end = buffer + BUFFERSIZE;
	return ((sQuad *)m_current - beforeStart) * sizeof(sQuad) + (end - m_end);
}
