// Start and render states of the renderer library (0x1449c0-0x144dc0)
#include "rsllib.h"
#include "render.h"
#include "display.h"

static int32 gSrcBlend = rslBLENDSRCALPHA; // 0x3D0240, names ours
static int32 gDestBlend = rslBLENDINVSRCALPHA; // 0x3D0244
extern uint32 gFogColour;
void InitDrawVertBuffers();
void CreateOffscreenTextures(int32 interlace, int32 kind, int16 displayWidth, int16 displayHeight, int16 displayFormat,
	int16 width, int16 height, int16 format, int16 depthFormat);

bool
RslEngineInit(uint32 unk)
{
	InitDrawVertBuffers();
	return true;
}

bool
RslEngineOpen(
	bool offscreenTextures) // the tables call it CMenuManager::DeferredApplySettings; the argument is not used
{
	CreateOffscreenTextures(3, 3, 640, 448, 0, 640, 448, 0, 0x31);
	gDisplayList.Open();
	return true;
}

bool
RslEngineStart()
{
	return true;
}

void
SetGSRegister(int32 reg, uint64 value) // 0x144A38
{
	SetGSRegister(&gDisplayList, reg, value);
}

// ALPHA: (A - B) * C + D, two bits each: 0 source, 1 frame buffer, 2 zero; C: 0 source alpha, 1 alpha of the frame
// buffer, 2 fixed
#define GS_ALPHA(a, b, c, d) ((a) | (b) << 2 | (c) << 4 | (d) << 6)

void
UpdateBlendMode()
{
	if (gSrcBlend == rslBLENDZERO && gDestBlend == rslBLENDONE)
		SetGSRegister(GS_ALPHA_1, GS_ALPHA(2, 2, 2, 1)); // only the frame buffer stays
	else if (gSrcBlend == rslBLENDONE && gDestBlend == rslBLENDZERO)
		SetGSRegister(GS_ALPHA_1, 0x80ULL << 32 | GS_ALPHA(0, 2, 2, 2));
	else if (gSrcBlend == rslBLENDONE && gDestBlend == rslBLENDONE)
		SetGSRegister(GS_ALPHA_1, 0x80ULL << 32 | GS_ALPHA(0, 2, 2, 1));
	else if (gSrcBlend == rslBLENDSRCALPHA && gDestBlend == rslBLENDINVSRCALPHA)
		SetGSRegister(GS_ALPHA_1, GS_ALPHA(0, 1, 0, 1));
	else if (gSrcBlend == rslBLENDSRCALPHA && gDestBlend == rslBLENDONE)
		SetGSRegister(GS_ALPHA_1, GS_ALPHA(0, 2, 0, 1));
	else
		SetGSRegister(GS_ALPHA_1, 0x80ULL << 32 | GS_ALPHA(0, 2, 2, 2)); // everything else: no blending
}

int32
RslRenderStateSet(RslRenderState state, void *value)
{
	switch (state) {
	case rslRENDERSTATETEXTURERASTER: SetTexture((C_Texture *)value, 1.0f); break;
	case rslRENDERSTATESRCBLEND:
		gSrcBlend = (int32)value;
		UpdateBlendMode();
		break;
	case rslRENDERSTATEDESTBLEND:
		gDestBlend = (int32)value;
		UpdateBlendMode();
		break;
	case rslRENDERSTATEZTESTENABLE:
		SetGSRegister(GS_TEST_1, value ? 0x50000 : 0x30000); // GEQUAL or ALWAYS
		break;
	case rslRENDERSTATEZWRITEENABLE: {
		uint64 zBuffer = value ? 0 : 1ULL << 32; // mask
		zBuffer |= 0x31000000; // 24 bits
		zBuffer |= 0x118; // address
		SetGSRegister(GS_ZBUF_1, zBuffer);
	} break;
	case rslRENDERSTATEFOGENABLE: EnableFog(0, value != nil); break;
	case rslRENDERSTATEFOGCOLOR: gFogColour = (uint32)value; break;
	}
	return true;
}

RslV3 *
RslV3TransformPoints(RslV3 *out, const RslV3 *in, int num, const RslMatrix *matrix)
{
	while (num--) {
		float x = in->x, y = in->y, z = in->z;
		float tx = matrix->right.x * x + matrix->up.x * y + matrix->at.x * z + matrix->pos.x;
		float ty = matrix->right.y * x + matrix->up.y * y + matrix->at.y * z + matrix->pos.y;
		float tz = matrix->right.z * x + matrix->up.z * y + matrix->at.z * z + matrix->pos.z;
		out->x = tx;
		out->y = ty;
		out->z = tz;
		out++;
		in++;
	}
	return out; // behind the last one
}

CVector *
RslV3TransformPoints(CVector *out, const CVector *in, int num, const RslMatrix *matrix)
{
	while (num--) {
		float x = in->x, y = in->y, z = in->z;
		float tx = matrix->right.x * x + matrix->up.x * y + matrix->at.x * z + matrix->pos.x;
		float ty = matrix->right.y * x + matrix->up.y * y + matrix->at.y * z + matrix->pos.y;
		float tz = matrix->right.z * x + matrix->up.z * y + matrix->at.z * z + matrix->pos.z;
		out->x = tx;
		out->y = ty;
		out->z = tz;
		out++;
		in++;
	}
	return out; // behind the last one
}

int32
RslEngineStop()
{
	return 0;
}
int32
RslEngineClose()
{
	return 0;
}
int32
RslEngineTerm()
{
	return 0;
}

uint32 gFogColour; // 0x3D96C8
