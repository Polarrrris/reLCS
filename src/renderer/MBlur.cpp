#include "camera.h"
#include "render.h"
#include "rgba.h"
#include "general.h"
#include "timer.h"
#include "timecycle.h"
#include "statlines.h"
#include "hud.h"
#include "particle.h"
#include "main.h"
#include "mblur.h"
#include "picture.h"

extern RslRaster *gpDotRaster, *gpHeatHazeRaster, *gpRainDripRaster[2], *gpRainDripDarkRaster[2],
	*gpCarSplashRaster[4]; // Particle.cpp

// not identified
void MakeEnvironmentTexture();

int32 CMBlur::BlurOn = 1;

// a second effect that MotionBlurRender draws before the others, and the lowest alpha of the colour. Names not known.
static int32 unk_3D0E54 = 1;
static uint8 unk_3D0E58 = 28;
static int32 unk_3D0E5C = 1;
static float unk_3D0E60 = 0.188f;
static int32 unk_3D0E64 = 64;
static int32 unk_3D0E68 = 9;
static uint8 unk_3D0E6C = 0;

static cVertex2D Vertex[4];
static cVertex2D Vertex2[4];
static uint16 Index[6] = { 0, 1, 2, 0, 2, 3 };

#define NUM_RENDER_FX 64

static RslRect fxRect[NUM_RENDER_FX];
static FxType fxType[NUM_RENDER_FX];
static float fxZ[NUM_RENDER_FX];

CMBlur::CMBlur()
{
	pFrontBuffer = 0;
	Drunkness = 0.0f;
	Reset();
}

void
CMBlur::Reset()
{
	m_BlurAlpha = 0;
	BlurType = MOTION_BLUR_NONE;
	m_DrunkBlurRed = m_DrunkBlurGreen = m_DrunkBlurBlue = -1;
	m_BlurRed = m_BlurGreen = m_BlurBlue = -1;
}

void
CMBlur::CreateImmediateModeData(RslCamera *cam, RslRect *rect, cVertex2D *verts, RslRGBA color, float u1Off,
	float v1Off, float u2Off, float v2Off, float z, int32 fullTexture)
{
}

void
CMBlur::OverlayRender(RslCamera *cam, RslPixelData *raster, RslRGBA color, int32 type, int32 bluralpha)
{
	DefinedState();

	color = GetFinalColour();

	if (!BlurOn) {
		float ovR = color.r * 0.6f;
		if (ovR > 255.0f)
			ovR = 255.0f;
		float ovG = color.g * 0.6f;
		if (ovG > 255.0f)
			ovG = 255.0f;
		float ovB = color.b * 0.6f;
		if (ovB > 255.0f)
			ovB = 255.0f;
		float ovA;
		if (type != MOTION_BLUR_SNIPER) {
			ovA = color.a * 0.6f;
			if (ovA > 255.0f)
				ovA = 255.0f;
		} else
			ovA = color.a;
		Vertex[0].SetRGBA(ovR, ovG, ovB, ovA);
		Vertex[1].SetRGBA(ovR, ovG, ovB, ovA);
		Vertex[2].SetRGBA(ovR, ovG, ovB, ovA);
		Vertex[3].SetRGBA(ovR, ovG, ovB, ovA);
	} else {
		Vertex[0].SetRGBA(color.r, color.g, color.b, color.a);
		Vertex[1].SetRGBA(color.r, color.g, color.b, color.a);
		Vertex[2].SetRGBA(color.r, color.g, color.b, color.a);
		Vertex[3].SetRGBA(color.r, color.g, color.b, color.a);
		Vertex2[0].SetRGBA(color.r, color.g, color.b, color.a);
		Vertex2[1].SetRGBA(color.r, color.g, color.b, color.a);
		Vertex2[2].SetRGBA(color.r, color.g, color.b, color.a);
		Vertex2[3].SetRGBA(color.r, color.g, color.b, color.a);
	}

	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERNEAREST);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)0);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)0);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)0);

	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, raster);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);

	if (BlurOn == 1) {
		if (type == MOTION_BLUR_SNIPER) {
			Vertex2[0].SetRGBA(color.r, color.g, color.b, 80);
			Vertex2[1].SetRGBA(color.r, color.g, color.b, 80);
			Vertex2[2].SetRGBA(color.r, color.g, color.b, 80);
			Vertex2[3].SetRGBA(color.r, color.g, color.b, 80);
			RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
			pBufVertCount = 0;
		} else {
			Vertex2[0].SetRGBA(color.r * 2, color.g * 2, color.b * 2, 30);
			Vertex2[1].SetRGBA(color.r * 2, color.g * 2, color.b * 2, 30);
			Vertex2[2].SetRGBA(color.r * 2, color.g * 2, color.b * 2, 30);
			Vertex2[3].SetRGBA(color.r * 2, color.g * 2, color.b * 2, 30);
			RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);

			Draw2DIndexedPrimitive(rslPRIMTYPETRILIST, Vertex2, 4, Index, 6);

			RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);

			Vertex[0].SetRGBA(color.r, color.g, color.b, color.a);
			Vertex[1].SetRGBA(color.r, color.g, color.b, color.a);
			Vertex[2].SetRGBA(color.r, color.g, color.b, color.a);
			Vertex[3].SetRGBA(color.r, color.g, color.b, color.a);
			Vertex2[0].SetRGBA(color.r, color.g, color.b, color.a);
			Vertex2[1].SetRGBA(color.r, color.g, color.b, color.a);
			Vertex2[2].SetRGBA(color.r, color.g, color.b, color.a);
			Vertex2[3].SetRGBA(color.r, color.g, color.b, color.a);
		}
	}

	int32 DrunkBlurAlpha = 175.0f * Drunkness;
	if (DrunkBlurAlpha != 0) {
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		Vertex[0].SetRGBA(255, 255, 255, DrunkBlurAlpha);
		Vertex[1].SetRGBA(255, 255, 255, DrunkBlurAlpha);
		Vertex[2].SetRGBA(255, 255, 255, DrunkBlurAlpha);
		Vertex[3].SetRGBA(255, 255, 255, DrunkBlurAlpha);
		Draw2DIndexedPrimitive(rslPRIMTYPETRILIST, Vertex, 4, Index, 6);
	}

	if (type != MOTION_BLUR_SNIPER)
		OverlayRenderFx(cam, pFrontBuffer);

	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)0);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, 0);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)0);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
}

void
CMBlur::OverlayRenderFx(RslCamera *cam, RslPixelData *frontBuf)
{
	cVertex2D verts[4];
	int32 drawWaterDrops = false;
	int8 i;
	int32 bright;
	float u1Off, v1Off, u2Off, v2Off;
	float fred = (pTimeCycle->m_fCurrentAmbientRed + 0.75f * pTimeCycle->m_fCurrentDirectionalRed) * 255.0f;
	float fgreen = (pTimeCycle->m_fCurrentAmbientGreen + 0.75f * pTimeCycle->m_fCurrentDirectionalGreen) * 255.0f;
	float fblue = (pTimeCycle->m_fCurrentAmbientBlue + 0.75f * pTimeCycle->m_fCurrentDirectionalBlue) * 255.0f;
	int32 red = fred * 0.55f;
	int32 green = fgreen * 0.55f;
	int32 blue = fblue * 0.55f;
	if (red < 0)
		red = 0;
	else if (red > 255)
		red = 255;
	if (green < 0)
		green = 0;
	else if (green > 255)
		green = 255;
	if (blue < 0)
		blue = 0;
	else if (blue > 255)
		blue = 255;

	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)1);

	uint8 alpha = 192;
	for (i = 0; i < pBufVertCount; i++) {
		switch (fxType[i]) {
		case FXTYPE_WATER1:
		case FXTYPE_WATER2:
		case FXTYPE_BLOOD1:
		case FXTYPE_BLOOD2: {
			drawWaterDrops = true;
			u1Off = u2Off = (fxRect[i].w - fxRect[i].x) / 1024.0f;
			u2Off -= (fxRect[i].w - fxRect[i].x + 0.5f) * 0.66f / 1024.0f;
			v1Off = (fxRect[i].h - fxRect[i].y + 0.5f) * 0.25f / 512.0f;
			v2Off = -v1Off;

			CreateImmediateModeData(
				cam, &fxRect[i], verts, CRGBA(32, 32, 32, 225), 0.0f, 0.0f, 0.0f, 0.0f, fxZ[i], true);

			RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpDotRaster);
			RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
			Draw2DIndexedPrimitive(rslPRIMTYPETRILIST, verts, 4, Index, 6);

			if (fxType[i] == FXTYPE_BLOOD1 || fxType[i] == FXTYPE_BLOOD2)
				CreateImmediateModeData(
					cam, &fxRect[i], verts, CRGBA(255, 0, 0, 255), u1Off, v1Off, u2Off, v2Off, fxZ[i], false);
			else
				CreateImmediateModeData(
					cam, &fxRect[i], verts, CRGBA(225, 225, 225, 160), u1Off, v1Off, u2Off, v2Off, fxZ[i], false);
			RslRenderStateSet(rslRENDERSTATETEXTURERASTER, frontBuf);
			RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDDESTALPHA);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVDESTALPHA);
			Draw2DIndexedPrimitive(rslPRIMTYPETRILIST, verts, 4, Index, 6);
			break;
		}

		case FXTYPE_HEATHAZE:
			if (TheCamera.GetScreenFadeStatus() == 0) {
				int32 bright;
				if (CMenuManager::m_PrefsBrightness > 255)
					bright = CMenuManager::m_PrefsBrightness - 90;
				else
					bright = CMenuManager::m_PrefsBrightness - 130;
				bright = Min(bright, 200);
				bright = Max(bright, 16);
				float low = -0.002f, high = 0.002f;

				CreateImmediateModeData(
					cam, &fxRect[i], verts, CRGBA(0, 0, 0, bright), 0.0f, 0.0f, 0.0f, 0.0f, fxZ[i], true);
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpHeatHazeRaster);
				RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
				RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
				Draw2DIndexedPrimitive(rslPRIMTYPETRILIST, verts, 4, Index, 6);

				float u1Off = CGeneral::GetRandomNumberInRange(low, high);
				v1Off = CGeneral::GetRandomNumberInRange(low, high);
				u2Off = CGeneral::GetRandomNumberInRange(low, high);
				v2Off = CGeneral::GetRandomNumberInRange(low, high);
				CreateImmediateModeData(
					cam, &fxRect[i], verts, CRGBA(255, 255, 255, bright), u1Off, v1Off, u2Off, v2Off, fxZ[i], false);
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, frontBuf);
				RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDDESTALPHA);
				RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVDESTALPHA);
				Draw2DIndexedPrimitive(rslPRIMTYPETRILIST, verts, 4, Index, 6);
			}
			break;
		}
	}

	if (drawWaterDrops) {
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);

		// Draw drops
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpRainDripRaster[0]);
		for (i = 0; i < pBufVertCount; i++)
			if (fxType[i] == FXTYPE_WATER1 || fxType[i] == FXTYPE_BLOOD1) {
				if (fxType[i] == FXTYPE_BLOOD1)
					CreateImmediateModeData(
						cam, &fxRect[i], verts, CRGBA(red, green, blue, 255), 0.0f, 0.0f, 0.0f, 0.0f, fxZ[i], true);
				else
					CreateImmediateModeData(
						cam, &fxRect[i], verts, CRGBA(red, green, blue, 192), 0.0f, 0.0f, 0.0f, 0.0f, fxZ[i], true);
				Draw2DIndexedPrimitive(rslPRIMTYPETRILIST, verts, 4, Index, 6);
			}
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpRainDripRaster[1]);
		for (i = 0; i < pBufVertCount; i++)
			if (fxType[i] == FXTYPE_WATER2 || fxType[i] == FXTYPE_BLOOD2) {
				if (fxType[i] == FXTYPE_BLOOD2)
					CreateImmediateModeData(
						cam, &fxRect[i], verts, CRGBA(red, green, blue, 255), 0.0f, 0.0f, 0.0f, 0.0f, fxZ[i], true);
				else
					CreateImmediateModeData(
						cam, &fxRect[i], verts, CRGBA(red, green, blue, 192), 0.0f, 0.0f, 0.0f, 0.0f, fxZ[i], true);
				Draw2DIndexedPrimitive(rslPRIMTYPETRILIST, verts, 4, Index, 6);
			}
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpCarSplashRaster[0]);
		for (i = 0; i < pBufVertCount; i++)
			if (fxType[i] == FXTYPE_SPLASH1 || fxType[i] == FXTYPE_SPLASH2 || fxType[i] == FXTYPE_SPLASH3) {
				CreateImmediateModeData(
					cam, &fxRect[i], verts, CRGBA(200, 200, 200, 255), 0.0f, 0.0f, 0.0f, 0.0f, fxZ[i], true);
				Draw2DIndexedPrimitive(rslPRIMTYPETRILIST, verts, 4, Index, 6);
			}

		// Darken the water drops
		alpha = alpha * 0.5f;
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);

		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpRainDripDarkRaster[0]);
		for (i = 0; i < pBufVertCount; i++)
			if (fxType[i] == FXTYPE_WATER1) {
				CreateImmediateModeData(
					cam, &fxRect[i], verts, CRGBA(red, green, blue, alpha), 0.0f, 0.0f, 0.0f, 0.0f, fxZ[i], true);
				Draw2DIndexedPrimitive(rslPRIMTYPETRILIST, verts, 4, Index, 6);
			}
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpRainDripDarkRaster[1]);
		for (i = 0; i < pBufVertCount; i++)
			if (fxType[i] == FXTYPE_WATER2) {
				CreateImmediateModeData(
					cam, &fxRect[i], verts, CRGBA(red, green, blue, alpha), 0.0f, 0.0f, 0.0f, 0.0f, fxZ[i], true);
				Draw2DIndexedPrimitive(rslPRIMTYPETRILIST, verts, 4, Index, 6);
			}
	}

	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)0);
	pBufVertCount = 0;
}

static void
unk_194178(CRGBA color)
{
	if (unk_3D0E5C)
		DrawGlow(unk_3D0E64, unk_3D0E68, 0, color, unk_3D0E60, unk_3D0E60);
}

void
CMBlur::MotionBlurRender(RslCamera *cam)
{
	RslRGBA color = GetFinalColour();
	unk_194178((CRGBA &)color);
	uint8 alpha = color.a;
	DrawLastPicture(CRGBA(255, 255, 255, alpha));
	ClearDepth();
	WaitForVU1();
	MakeEnvironmentTexture();
	if (BlurOn && pFrontBuffer) {
		RslRGBA color = { m_DrunkBlurRed, m_DrunkBlurGreen, m_DrunkBlurBlue, m_BlurAlpha };
		if (ms_bJustInitialised)
			ms_bJustInitialised = false;
		else
			OverlayRender(cam, pFrontBuffer, color, BlurType, 0);
	}
}

bool
CMBlur::PosInside(RslRect *rect, float x1, float y1, float x2, float y2)
{
	if ((rect->x >= x1 - 10.0f && rect->x <= x2 + 10.0f && rect->y >= y1 - 10.0f && rect->y <= y2 + 10.0f) ||
		(rect->w >= x1 - 10.0f && rect->w <= x2 + 10.0f && rect->h >= y1 - 10.0f && rect->h <= y2 + 10.0f) ||
		(rect->x >= x1 - 10.0f && rect->x <= x2 + 10.0f && rect->h >= y1 - 10.0f && rect->h <= y2 + 10.0f) ||
		(rect->w >= x1 - 10.0f && rect->w <= x2 + 10.0f && rect->y >= y1 - 10.0f && rect->y <= y2 + 10.0f))
		return true;
	return false;
}

bool
CMBlur::CheckWithinHudArea(RslRect *rect)
{
	// radar
	if (PosInside(rect, CHud::GetRadarPosX(), CHud::GetRadarPosY(), CHud::GetRadarPosX() + CHud::GetRadarSizeX(),
			CHud::GetRadarPosY() + CHud::GetRadarSizeY()))
		return true;
	// HUD
	if (PosInside(rect, 400.0f, 0.0f, SCREEN_WIDTH, 90.0f))
		return true;
	// vehicle name
	if (CHud::m_VehicleState != 0 && PosInside(rect, SCREEN_WIDTH / 2, 350.0f, SCREEN_WIDTH, SCREEN_HEIGHT))
		return true;
	// zone name
	if (CHud::m_ZoneState != 0 && PosInside(rect, SCREEN_WIDTH / 2, 350.0f, SCREEN_WIDTH, SCREEN_HEIGHT))
		return true;
	return false;
}

bool
CMBlur::AddRenderFx(RslCamera *cam, RslRect *rect, float z, FxType type)
{
	if (pBufVertCount >= NUM_RENDER_FX)
		return false;

	rect->x = Max(rect->x, 0);
	rect->y = Max(rect->y, 0);
	rect->w = Min(rect->w, (int32)SCREEN_WIDTH);
	rect->h = Min(rect->h, (int32)SCREEN_HEIGHT);
	if (rect->x >= rect->w || rect->y >= rect->h)
		return false;

	switch (type) {
	case FXTYPE_WATER1:
	case FXTYPE_WATER2:
	case FXTYPE_BLOOD1:
	case FXTYPE_BLOOD2:
		for (int32 i = 0; i < pBufVertCount; i++)
			if (fxType[i] == type &&
				PosInside(rect, fxRect[i].x - 10.0f, fxRect[i].y - 10.0f, fxRect[i].w + 10.0f, fxRect[i].h + 10.0f))
				return false;
		if (CheckWithinHudArea(rect))
			return false;
		break;
	case FXTYPE_HEATHAZE:
		for (int32 i = 0; i < pBufVertCount; i++)
			if (fxType[i] == type &&
				PosInside(rect, fxRect[i].x - 10.0f, fxRect[i].y - 10.0f, fxRect[i].w + 10.0f, fxRect[i].h + 10.0f))
				return false;
		if (CheckWithinHudArea(rect))
			return false;
		break;
	case FXTYPE_SPLASH1:
	case FXTYPE_SPLASH2:
	case FXTYPE_SPLASH3: break;
	}

	fxRect[pBufVertCount].x = rect->x;
	fxRect[pBufVertCount].y = rect->y;
	fxRect[pBufVertCount].w = rect->w;
	fxRect[pBufVertCount].h = rect->h;
	fxZ[pBufVertCount] = z;
	fxType[pBufVertCount] = type;
	pBufVertCount++;

	return true;
}

bool
CMBlur::MotionBlurOpen(RslCamera *cam)
{
	return false;
}

void
CMBlur::SetDrunkBlur(float drunkness)
{
	Drunkness = MaxF(0.0f, MinF(1.0f, drunkness));
}

void
CMBlur::ClearDrunkBlur()
{
	CTimer::ms_fTimeScale = 1.0f;
	Drunkness = 0.0f;
}

RslRGBA
CMBlur::GetFinalColour()
{
	int32 r = 255;
	int32 g = 255;
	int32 b = 255;
	int32 a = m_BlurAlpha;

	if (unk_3D0E54)
		if (a < unk_3D0E58)
			a = unk_3D0E58;

	if (m_BlurRed >= 0) {
		r = m_BlurRed;
		g = m_BlurGreen;
		b = m_BlurBlue;
		if (a < 0)
			a = 0;
	}
	if (m_DrunkBlurRed >= 0) {
		r = m_DrunkBlurRed;
		g = m_DrunkBlurGreen;
		b = m_DrunkBlurBlue;
	}

	switch (BlurType) {
	case MOTION_BLUR_SECURITY_CAM:
		r = 255;
		g = 180;
		b = 255;
		a = 0;
		break;
	case MOTION_BLUR_INTRO:
		r = 100;
		g = 220;
		b = 230;
		a = 158;
		break;
	case MOTION_BLUR_INTRO2:
		r = 80;
		g = 255;
		b = 230;
		a = 138;
		break;
	case MOTION_BLUR_INTRO3:
		r = 255;
		g = 60;
		b = 60;
		a = 200;
		break;
	case MOTION_BLUR_INTRO4:
		r = 255;
		g = 180;
		b = 180;
		a = 128;
		break;
	case unk_MOTION_BLUR_12:
		r = 255;
		g = 255;
		b = 255;
		a = 240;
		break;
	case MOTION_BLUR_SNIPER:
		r = 255;
		g = 180;
		b = 255;
		a = 120;
		break;
	}

	if (CDraw::FadeValue != 0) {
		if (CDraw::FadeRed >= 10 || CDraw::FadeGreen >= 10 || CDraw::FadeBlue >= 10) {
			float fade = CDraw::FadeValue;
			a = fade * (a * (-1.0f / 255.0f)) + a;
			r = r + (255 - r) * (fade / 255.0f);
			g = g + (255 - g) * (fade / 255.0f);
			b = b + (255 - b) * (fade / 255.0f);
		}
	}

	CRGBA color(r, g, b, a);
	if (IsSplashActive())
		color.Set(255, 255, 255, 0);
	else
		unk_3D0E6C = 0;
	return color;
}
