// cLightingStage (0x2EA298-0x2EAB20): reflections, a texture whose coordinates come from the normals; it is drawn with
// the second context of the GS. Names ours
#include "vumath.h"
#include "display.h"

extern uint8 vuReflectionCode, vuReflectionCodeEnd; // 0x2E2AA0, 0x2E2E20
extern uint8 vuReflectionCode2, vuReflectionCode2End; // 0x2E2E20, 0x2E3150: without colours (?)
extern uint32 vuReflectionStart,
	vuReflectionStart2; // first instruction of the programs; the original has two labels there
extern uint8 vuReflectionData, vuReflectionDataEnd; // 0x3A4720, 0x3A47A0
extern void *gReflectionFunctions[], *gReflectionFunctions2[]; // 0x398950, 0x398968

cLightingStage::cLightingStage(int32 fromMemory)
{
	m_flags = 1;
	if (fromMemory)
		m_flags = 3;
	SetVectors(CVuVector(1.0f, 0.0f, 0.0f, 0.0f), CVuVector(0.0f, 1.0f, 0.0f, 0.0f));
	SetAlpha(0x40);
	SetType(0);
	SetMode(0);
	SetFlags(0);
}

void
cLightingStage::SetVectors(const CVuVector &right, const CVuVector &up)
{
	m_axes[0] = right;
	m_axes[1] = up;
	m_flags |= 1;
	SetLightsDirty();
}

void
cLightingStage::SetAlpha(uint8 alpha)
{
	if (m_alpha != alpha) {
		m_alpha = alpha;
		m_flags |= 1;
		SetLightsDirty();
	}
}

void
cLightingStage::SetType(int32 type)
{
	if (type == 4)
		m_flags |= 4;
	else
		m_flags &= ~4;
}

void
cLightingStage::SetMode(int32 mode)
{
	if (mode == 8)
		m_flags |= 8;
	else
		m_flags &= ~8;
}

void
cLightingStage::SetFlags(int32 flag)
{
	if (flag == 16)
		m_flags |= 16;
	else
		m_flags &= ~16;
}

#ifndef LCS_LIBRW
static uint64 *WriteRectangle(
	uint32 sourceWidth, uint32 sourceHeight, uint32 width, uint32 height, uint64 *p); // 0x2EA6A0
#else
#include "fakersl.h"
#endif

// Copies a picture in the memory of the GS to a smaller texture
void
cLightingStage::MakeTexture(uint32 source, uint32 sourceFormat, uint32 sourceWidth, uint32 sourceHeight,
	uint32 zAddress, uint32 zFormat, uint32 address, uint32 logWidth, uint32 logHeight, uint32 format)
{
	uint32 sourceLogWidth = 0;
	uint32 sourceLogHeight = 0;
	m_logWidth = logWidth;
	m_logHeight = logHeight;
	m_address = address;
	m_format = format;
	SetFrameBuffer(1, address, 1 << logWidth, 1 << logHeight, format, 0);
	SetZBuffer(1, zAddress, zFormat, 1);
	while ((uint32)(1 << sourceLogWidth) < sourceWidth)
		sourceLogWidth++;
	while ((uint32)(1 << sourceLogHeight) < sourceHeight)
		sourceLogHeight++;
	SetTextureInMemory(1, sourceFormat, sourceWidth >> 6, sourceLogWidth, sourceLogHeight, false, source);
	FlushState();
#ifdef LCS_LIBRW
	uint32 width = 1 << logWidth;
	uint32 height = 1 << logHeight;
	SetGSRegister(0x19, 0x8000ULL << 32 | 0x8000);
	SetGSRegister(GS_TEST_2, 0x30003);
	SetGSRegister(GS_SCISSOR_2, (uint64)height << 48 | (uint64)width << 16);
	sScreenVertex vertices[4];
	memset(vertices, 0, sizeof(vertices));
	for (int32 i = 0; i < 4; i++) {
		vertices[i].x = i & 2 ? width : 0.0f;
		vertices[i].y = i & 1 ? height : 0.0f;
		vertices[i].s = i & 2 ? sourceWidth / (float)(1 << sourceLogWidth) : 0.0f;
		vertices[i].t = i & 1 ? sourceHeight / (float)(1 << sourceLogHeight) : 0.0f;
		vertices[i].q = 1.0f;
		vertices[i].r = vertices[i].g = vertices[i].b = vertices[i].a = 0x80;
	}
	DrawScreenVertices(1, PRIMTYPE_TRISTRIP | PRIM_IIP | PRIM_TME, vertices, 4, nil, 0);
#else
	uint64 *p = (uint64 *)gDisplayList.Alloc(0x120);
	uint32 width = 1 << logWidth;
	uint32 height = 1 << logHeight;
	((uint32 *)p)[2] = 0;
	((uint32 *)p)[3] = 0x51000011; // VIF: direct
	p[0] = 0x10000011;
	p[2] = 1ULL << 60 | 0x8010; // 16 registers
	p[3] = 0xE;
	p[5] = 0x19;   // XYOFFSET_2
	p[4] = 0x8000ULL << 32 | 0x8000;
	p[7] = GS_TEST_2;
	p[6] = 0x30003;
	p[9] = GS_SCISSOR_2;
	p[8] = (uint64)height << 48 | (uint64)width << 16;
	p[11] = 0;   // PRIM
	p[10] = 0x31C;   // strip of triangles, texture, second context
	WriteRectangle(sourceWidth, sourceHeight, width, height, &p[12]);
#endif
}

#ifndef LCS_LIBRW
static uint64 *
WriteRectangle(uint32 sourceWidth, uint32 sourceHeight, uint32 width, uint32 height, uint64 *p)
{
	uint64 v = (uint64)(sourceHeight * 16) << 16;
	uint64 u = sourceWidth * 16;
	uint64 y = (uint64)(height * 16 + 0x8000) << 16;
	uint64 x = width * 16 + 0x8000;
	p[1] = 3;
	p[0] = 0;  // UV
	p[3] = 1;
	p[2] = 0x80808080;  // RGBAQ
	p[5] = 5;
	p[4] = 0x80008000;  // XYZ2
	p += 6;
	p[1] = 3;
	p[0] = v;
	p[3] = 1;
	p[2] = 0x80808080;
	p[5] = 5;
	p[4] = y | 0x8000;
	p += 6;
	p[1] = 3;
	p[0] = u;
	p[3] = 1;
	p[2] = 0x80808080;
	p[5] = 5;
	p[4] = x | 0x80000000;
	p += 6;
	p[1] = 3;
	p[0] = v | u;
	p[3] = 1;
	p[2] = 0x80808080;
	p[5] = 5;
	p[4] = y | x;
	p += 6;
	return p;
}
#endif

static int32 SendReflection(uint32 data, cLightingStage *stage); // 0x2EA870
static int32 SendChangedReflection(uint32 data, cLightingStage *stage); // 0x2EAAF8

void
cLightingStage::Attach(cStageList *stages, int32 second)
{
	sStageRoutines routines;
	sStageFunctions functions;
	functions.setConstants = (tStageFunction)SendReflection;
	functions.setLights = (tStageFunction)SendChangedReflection;
	functions.arg1 = (intptr)this;
	if (!second) {
		routines.routine[0] = &vuReflectionStart;
		stages->Add(&vuReflectionCode, &vuReflectionCodeEnd, &vuReflectionData, &vuReflectionDataEnd,
			gReflectionFunctions, &routines, &functions);
	} else {
		routines.routine[0] = &vuReflectionStart2;
		stages->Add(&vuReflectionCode2, &vuReflectionCode2End, &vuReflectionData, &vuReflectionDataEnd,
			gReflectionFunctions2, &routines, &functions);
	}
}

struct sLightingQuad { // one quadword of the list, name ours
	union {
		uint32 w[4];
		uint64 d[2];
	};
	void SetTag(uint32 dma, uint32 vif0, uint32 vif1)
	{
		d[0] = dma;
		w[2] = vif0;
		w[3] = vif1;
	}
};

// The registers for both textures are sent with the data: the program changes between them
static int32
SendReflection(uint32 data, cLightingStage *stage)
{
	int32 context = 1; // the second texture
	sLightingQuad *p = (sLightingQuad *)gDisplayList.Alloc(0x60);
	// DMA: 5 quadwords from here; VIF: FLUSHE, then the registers to the data
	p->SetTag(0x10000005, 0x10000000, data | 0x6C050000);
	uint64 *q = (uint64 *)(p + 1);
	q[0] = 1ULL << 60 | 0x8001;
	q[1] = 0xE;
	q[2] = 0x45;
	q[3] = GS_TEXFLUSH;
	uint64 a = 0;
	((float *)q)[8] = stage->m_axes[0].x;
	((float *)q)[9] = stage->m_axes[1].x;
	((float *)q)[12] = stage->m_axes[0].y;
	((float *)q)[13] = stage->m_axes[1].y;
	((float *)q)[16] = stage->m_axes[0].z;
	((float *)q)[17] = stage->m_axes[1].z;
	q[5] = GetTex0(0);
	q[7] = GetTex0(1);
	SetPrimitiveBits(context, PRIM_IIP | PRIM_TME | PRIM_ABE, 1);
	// picture + texture * (alpha of the texture or a fixed one), or mixed with the picture
	uint32 factor = stage->m_flags & 16 ? 0 : 2;
	if (stage->m_flags & 4)
		SetGSRegister(GS_ALPHA_2, PackAlpha(a, 2, factor, 1, stage->m_alpha >> 1));
	else
		SetGSRegister(GS_ALPHA_2, PackAlpha(a, 1, factor, 1, stage->m_alpha >> 1));
	if (stage->m_flags & 8)
		SetTextureFunction(context, 0);
	else
		SetTextureFunction(context, 1);
	SetGSRegister(GS_CLAMP_2, 0);
	//! @bug probably: register 0x17 is TEX2_2; 0x60 is a value for TEX1_2 (0x15), smooth textures
	SetGSRegister(0x17, 0x60);
	if (stage->m_flags & 2)
		SetTextureInMemory(context, stage->m_format, context << (stage->m_logWidth - 6), stage->m_logWidth,
			stage->m_logHeight, false, stage->m_address);
	stage->m_flags &= ~1;
	PC_ONLY(return 0;)
}

static int32
SendChangedReflection(uint32 data, cLightingStage *stage)
{
	if (stage->m_flags & 1)
		SendReflection(data, stage);
	PC_ONLY(return 0;)
}
