// RslEngine.cpp : start of the renderer library and its render states
#include "rsllib.h"
#include "render.h"
#include "display.h"
#include "draw.h"
#include "native.h"
#include "fakersl.h"
#include "gameside.h"
#include "../extras/settings.h"
#include "../extras/windowrows.h"

static int32 gSrcBlend = rslBLENDSRCALPHA, gDestBlend = rslBLENDINVSRCALPHA;
extern uint32 gFogColour;
void InitDrawVertBuffers();
void CreateOffscreenTextures(int32 interlace, int32 kind, int16 displayWidth, int16 displayHeight, int16 displayFormat,
	int16 width, int16 height, int16 format, int16 depthFormat);

bool
RslEngineInit(uint32)
{
	gfx::InitParams params = { GAME_TITLE, FAKERSL_PICTURE_WIDTH, FAKERSL_PICTURE_HEIGHT, RegisterRslPlugins,
		WantedEffects() };
	SettingSize(&params.width, &params.height); // tests without a window
	if (SettingAdapt() && !SettingSize(&params.width, &params.height)) { // the picture follows the window
		const int32 width = GetSetting(SETTING_WINDOWWIDTH), height = GetSetting(SETTING_WINDOWHEIGHT);
		const bool known = width >= 320 && height >= 200;
		params.width = known ? width : 1280;
		params.height = known ? height : 720;
	}
	if (!gfx::Init(params))
		return false;
	if (GetSetting(SETTING_FULLSCREEN))
		gfx::SetFullscreen(true);
	else
		FirstWindowSize();
	InitDrawVertBuffers();
	return true;
}

bool
RslEngineOpen(bool)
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
	gfx::Shutdown();
	return 0;
}

void
SetGSRegister(sDisplayList *, int32 reg, uint64 value)
{
	SetGSRegister((uint64)reg, value);
}
void
SetGSRegister(int32 reg, uint64 value)
{
	SetGSRegister((uint64)reg, value);
}

// ALPHA: (A - B) * C + D, two bits each: 0 source, 1 frame buffer, 2 zero; C: 0 source alpha, 1 alpha of the frame
// buffer, 2 fixed
#define GS_ALPHA(a, b, c, d) ((a) | (b) << 2 | (c) << 4 | (d) << 6)

void
UpdateBlendMode()
{
	uint64 value = 0x80ULL << 32 | GS_ALPHA(0, 2, 2, 2); // no blending
	if (gSrcBlend == rslBLENDZERO && gDestBlend == rslBLENDONE)
		value = GS_ALPHA(2, 2, 2, 1);
	else if (gSrcBlend == rslBLENDONE && gDestBlend == rslBLENDONE)
		value = 0x80ULL << 32 | GS_ALPHA(0, 2, 2, 1);
	else if (gSrcBlend == rslBLENDSRCALPHA && gDestBlend == rslBLENDINVSRCALPHA)
		value = GS_ALPHA(0, 1, 0, 1);
	else if (gSrcBlend == rslBLENDSRCALPHA && gDestBlend == rslBLENDONE)
		value = GS_ALPHA(0, 2, 0, 1);
	SetGSRegister((uint64)GS_ALPHA_1, value);
}

int32
RslRenderStateSet(RslRenderState state, void *value)
{
	switch (state) {
	case rslRENDERSTATETEXTURERASTER: SetTexture((C_Texture *)value, 1.0f); break;
	case rslRENDERSTATESRCBLEND:
		gSrcBlend = (int32)(intptr_t)value;
		UpdateBlendMode();
		break;
	case rslRENDERSTATEDESTBLEND:
		gDestBlend = (int32)(intptr_t)value;
		UpdateBlendMode();
		break;
	case rslRENDERSTATEZTESTENABLE:
		SetGSRegister((uint64)GS_TEST_1, value ? 0x50000 : 0x30000); // GEQUAL or ALWAYS
		break;
	case rslRENDERSTATEZWRITEENABLE:
		SetGSRegister((uint64)GS_ZBUF_1, (value ? 0 : 1ULL << 32) | 0x31000000 | 0x118);
		break;
	case rslRENDERSTATEFOGENABLE: EnableFog(0, value != nil); break;
	case rslRENDERSTATEFOGCOLOR: gFogColour = (uint32)(uintptr_t)value; break;
	}
	return true;
}

template<class V, class W> static V *
TransformPoints(V *out, const W *in, int num, const RslMatrix *matrix)
{
	while (num--) {
		float x = in->x, y = in->y, z = in->z;
		out->x = matrix->right.x * x + matrix->up.x * y + matrix->at.x * z + matrix->pos.x;
		out->y = matrix->right.y * x + matrix->up.y * y + matrix->at.y * z + matrix->pos.y;
		out->z = matrix->right.z * x + matrix->up.z * y + matrix->at.z * z + matrix->pos.z;
		out++;
		in++;
	}
	return out; // behind the last one
}
RslV3 *
RslV3TransformPoints(RslV3 *out, const RslV3 *in, int num, const RslMatrix *matrix)
{
	return TransformPoints(out, in, num, matrix);
}
CVector *
RslV3TransformPoints(CVector *out, const CVector *in, int num, const RslMatrix *matrix)
{
	return TransformPoints(out, in, num, matrix);
}
