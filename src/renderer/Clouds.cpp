#include "clouds.h"
#include "timer.h"
#include "clock.h"
#include "general.h"
#include "timecycle.h"
#include "camera.h"
#include "render.h"
#include "sprite2d.h"
#include "coronas.h"
#include "weather.h"
#include "game.h"
#include "texlist.h"

#define SMALLSTRIPHEIGHT 4.0f
#define HORIZSTRIPHEIGHT 32.0f

RslTexture *gpCloudTex[5];
static uint8 bCloudOnScreen[37];

float CClouds::CloudRotation;
uint32 CClouds::IndividualRotation;
float CClouds::ms_cameraRoll;
float CClouds::ms_HorizonTilt;
float CClouds::ms_horizonZ;
CRGBA CClouds::ms_colourTop;
CRGBA CClouds::ms_colourBottom;
CRGBA CClouds::ms_colourBkGrd;
// 0 while RenderBackground works, 1 otherwise. Defined in another file; the real name is not known.
extern int32 gHalfColours2D; // 3d71c0, DrawImmediate.cpp

static float LowCloudsX[12] = { 1.0f, 0.7f, 0.0f, -0.7f, -1.0f, -0.7f, 0.0f, 0.7f, 0.8f, -0.8f, 0.4f, -0.4f };
static float LowCloudsY[12] = { 0.0f, -0.7f, -1.0f, -0.7f, 0.0f, 0.7f, 1.0f, 0.7f, 0.4f, 0.4f, -0.8f, -0.8f };
static float LowCloudsZ[12] = { 0.0f, 1.0f, 0.5f, 0.0f, 1.0f, 0.3f, 0.9f, 0.4f, 1.3f, 1.4f, 1.2f, 1.7f };

static float CoorsOffsetX[37] = { 0.0f, 60.0f, 72.0f, 48.0f, 21.0f, 12.0f, 9.0f, -3.0f, -8.4f, -18.0f, -15.0f, -36.0f,
	-40.0f, -48.0f, -60.0f, -24.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f,
	-30.0f, -20.0f, 10.0f, 30.0f, 0.0f, -100.0f, -100.0f, -100.0f, -100.0f, -100.0f, -100.0f };
static float CoorsOffsetY[37] = { 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f,
	100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, -30.0f, 10.0f, -25.0f, -5.0f, 28.0f, -10.0f, 10.0f, 0.0f, 15.0f,
	40.0f, -100.0f, -100.0f, -100.0f, -100.0f, -100.0f, -40.0f, -20.0f, 0.0f, 10.0f, 30.0f, 35.0f };
static float CoorsOffsetZ[37] = { 2.0f, 1.0f, 0.0f, 0.3f, 0.7f, 1.4f, 1.7f, 0.24f, 0.7f, 1.3f, 1.6f, 1.0f, 1.2f, 0.3f,
	0.7f, 1.4f, 0.0f, 0.1f, 0.5f, 0.4f, 0.55f, 0.75f, 1.0f, 1.4f, 1.7f, 2.0f, 2.0f, 2.3f, 1.9f, 2.4f, 2.0f, 2.0f, 1.5f,
	1.2f, 1.7f, 1.5f, 2.1f };

// the R* logo
static float StarCoorsX[9] = { 0.0f, 0.05f, 0.13f, 0.4f, 0.7f, 0.6f, 0.27f, 0.55f, 0.75f };
static float StarCoorsY[9] = { 0.0f, 0.45f, 0.9f, 1.0f, 0.85f, 0.52f, 0.48f, 0.35f, 0.2f };
static float StarSizes[9] = { 1.0f, 1.4f, 0.9f, 1.0f, 0.6f, 1.5f, 1.3f, 1.0f, 0.8f };

void
CClouds::Init()
{
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("particle"));
	gpCloudTex[0] = RslTextureRead("cloud1", 0);
	gpCloudTex[1] = RslTextureRead("cloud2", 0);
	gpCloudTex[2] = RslTextureRead("cloud3", 0);
	gpCloudTex[3] = RslTextureRead("cloudhilit", 0);
	gpCloudTex[4] = RslTextureRead("cloudmasked", 0);
	CTexListStore::PopCurrentTexList();
	CloudRotation = 0.0f;
}

void
CClouds::Update()
{
	float s = sinf(TheCamera.Orientation - 0.85f);
	float speed = CWeather::Wind * 0.001f;
	CloudRotation += s * speed;
	float timeStep = CTimer::ms_fTimeStep;
	IndividualRotation = (uint32)(IndividualRotation + (timeStep * CWeather::Wind * 0.5f + 0.3f) * 60.0f);
}

static inline float
GetATanOfXY(float x, float y)
{
	float angle = atan2f(y, x);
	if (angle < 0.0f)
		angle += 2.0f * PI;
	return angle;
}

void
CClouds::Render()
{
	CVector screenpos;
	float szx, szy;

	if (!CGame::CanSeeOutSideFromCurrArea())
		return;

	CCoronas::SunBlockedByClouds = false;
	float rot_sin = sinf(CloudRotation);
	float rot_cos = cosf(CloudRotation);

	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
	CSprite::InitSpriteBuffer();

	float minute = CClock::GetMinutes() + CClock::GetHours() * 60 + CClock::ms_nGameClockSeconds / 60.0f;

	// Moon: fully visible at 3AM, fades in and out for three hours
	int32 brightness = (int32)Abs(minute - 180.0f);
	if (brightness < 180) {
		brightness = 180 - brightness;
		float coverage = FMax(CWeather::Foggyness, CWeather::CloudCoverage);
		brightness = (int32)(brightness * (1.0f - coverage));
		CVector worldpos(0.0f, -100.0f, 15.0f);
		worldpos += TheCamera.GetPosition();
		REPLAY(ReplayKey(0x5F0);)
		if (CSprite::CalcScreenCoors(worldpos, &screenpos, &szx, &szy, false)) {
			float recipz = 1.0f / screenpos.z;
			RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCoronaTexture[CCoronas::TYPE_MOON]));
			CSprite::RenderOneXLUSprite(screenpos.x, screenpos.y, screenpos.z, (CCoronas::MoonSize * 2.0f + 4.0f) * szx,
				(CCoronas::MoonSize * 2.0f + 4.0f) * szy, brightness, brightness, brightness, 255, recipz, 255);
		}
	}

	// The R* logo
	int32 starintens;
	if (CClock::ms_nGameClockHours < 22 && CClock::ms_nGameClockHours > 5)
		starintens = 0;
	else if (CClock::ms_nGameClockHours > 22 || CClock::ms_nGameClockHours < 5)
		starintens = 255;
	else if (CClock::ms_nGameClockHours == 22)
		starintens = 255 * CClock::GetMinutes() / 60;
	else
		starintens = 255 * (60 - CClock::GetMinutes()) / 60;
	if (starintens != 0) {
		float coverage = FMax(CWeather::Foggyness, CWeather::CloudCoverage);
		starintens = (int32)(starintens * (1.0f - coverage));

		// R
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCoronaTexture[CCoronas::TYPE_STAR]));
		for (int32 i = 0; i < 11; i++) {
			CVector worldpos(100.0f, 0.0f, 10.0f);
			if (i >= 9)
				worldpos.x = -worldpos.x;
			worldpos += TheCamera.GetPosition();
			worldpos.y -= StarCoorsX[i % 9] * 90.0f;
			worldpos.z += StarCoorsY[i % 9] * 80.0f;
			REPLAY(ReplayKey(0x600 + i);)
			if (CSprite::CalcScreenCoors(worldpos, &screenpos, &szx, &szy, false)) {
				float recipz = 1.0f / screenpos.z;
				uint8 intensity = (int32)(starintens * (1.0f - (CGeneral::GetRandomNumber() & 31) * 0.015f)); // twinkle
				float w = szx * 0.8f;
				float width = StarSizes[i % 9] * w;
				//! FAKE: the index is calculated twice, before szy is read
				float size = StarSizes[i % 9];
				float h = szy * 0.8f;
				float height = size * h;
				CSprite::RenderBufferedOneXLUSprite(screenpos.x, screenpos.y, screenpos.z, width, height, intensity,
					intensity, intensity, 255, recipz, 255);
			}
		}
		CSprite::FlushSpriteBuffer();

		// *
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCoronaTexture[CCoronas::TYPE_STAR]));
		CVector worldpos(100.0f, -0.0f, 10.0f); // the original has a negative zero here
		worldpos += TheCamera.GetPosition();
		worldpos.y -= 90.0f;
		REPLAY(ReplayKey(0x5F1);)
		if (CSprite::CalcScreenCoors(worldpos, &screenpos, &szx, &szy, false)) {
			float recipz = 1.0f / screenpos.z;
			starintens = (int32)(starintens * ((CGeneral::GetRandomNumber() & 127) * (1.0f / 640.0f) + 0.5f));
			CSprite::RenderOneXLUSprite(screenpos.x, screenpos.y, screenpos.z, szx * 5.0f, szy * 5.0f, starintens,
				starintens, starintens, 255, recipz, 255);
		}
	}

	// Low clouds
	uint8 r = (int32)(float)pTimeCycle->m_nCurrentLowCloudsRed;
	uint8 g = (int32)(float)pTimeCycle->m_nCurrentLowCloudsGreen;
	uint8 b = (int32)(float)pTimeCycle->m_nCurrentLowCloudsBlue;
	for (int32 cloudtype = 0; cloudtype < 3; cloudtype++) {
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCloudTex[cloudtype]));
		for (int32 i = cloudtype; i < 12; i += 3) {
			CVector worldpos = TheCamera.GetPosition();
			worldpos.x += LowCloudsX[i] * 800.0f;
			worldpos.y += LowCloudsY[i] * 800.0f;
			worldpos.z = LowCloudsZ[i] * 60.0f + 40.0f;
			REPLAY(ReplayKey(0x620 + i);)
			if (CSprite::CalcScreenCoors(worldpos, &screenpos, &szx, &szy, false)) {
				float recipz = 1.0f / screenpos.z;
				CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension(screenpos.x, screenpos.y, screenpos.z,
					szx * 320.0f, szy * 40.0f, r, g, b, 255, recipz, ms_cameraRoll, 255);
			}
		}
		CSprite::FlushSpriteBuffer();
	}

	// Fluffy clouds
	uint8 fluffyalpha = (int32)(160.0f - FMax(CWeather::ExtraSunnyness, CWeather::Foggyness) * 160.0f);
	if (fluffyalpha != 0) {
		// these keep the value of the last cloud for the highlights below, as in the original
		float sundist, hilight, sundx, sundy;

		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCloudTex[4]));
		for (int32 i = 0; i < 37; i++) {
			float y = CoorsOffsetY[i] * 2.0f;
			float x = CoorsOffsetX[i] * 2.0f;
			CVector worldpos = TheCamera.GetPosition();
			worldpos.x += rot_cos * x + rot_sin * y;
			worldpos.y += rot_sin * x - rot_cos * y;
			worldpos.z = CoorsOffsetZ[i] * 40.0f + 40.0f;
			REPLAY(ReplayKey(0x640 + i);)

			if (CSprite::CalcScreenCoors(worldpos, &screenpos, &szx, &szy, false)) {
				sundx = screenpos.x - CCoronas::SunScreenX;
				sundy = screenpos.y - CCoronas::SunScreenY;
				sundist = SqrtF(SQR(sundx) + SQR(sundy));
				uint8 tr = pTimeCycle->m_nCurrentFluffyCloudsTopRed;
				uint8 tg = pTimeCycle->m_nCurrentFluffyCloudsTopGreen;
				uint8 tb = pTimeCycle->m_nCurrentFluffyCloudsTopBlue;
				uint8 br = pTimeCycle->m_nCurrentFluffyCloudsBottomRed;
				uint8 bg = pTimeCycle->m_nCurrentFluffyCloudsBottomGreen;
				uint8 bb = pTimeCycle->m_nCurrentFluffyCloudsBottomBlue;
				if (sundist < 480.0f) {
					hilight = 1.0f - sundist * (1.0f / 480.0f);
					hilight *= 1.0f - FMax(CWeather::Foggyness, CWeather::CloudCoverage);
					tr = (int32)(tr * (1.0f - hilight) + hilight * 255.0f);
					tg = (int32)(tg * (1.0f - hilight) + hilight * 190.0f);
					tb = (int32)(tb * (1.0f - hilight) + hilight * 190.0f);
					br = (int32)(br * (1.0f - hilight) + hilight * 255.0f);
					bg = (int32)(bg * (1.0f - hilight) + hilight * 190.0f);
					bb = (int32)(bb * (1.0f - hilight) + hilight * 190.0f);
					if (sundist < 64.0f) {
						CCoronas::SunBlockedByClouds = true;
					}
				} else
					hilight = 0.0f;
				float recipz = 1.0f / screenpos.z;
				CSprite::RenderBufferedOneXLUSprite_Rotate_2Colours(screenpos.x, screenpos.y, screenpos.z, szx * 55.0f,
					szy * 55.0f, tr, tg, tb, br, bg, bb, 0.0f, -1.0f, recipz,
					(IndividualRotation & 0xFFFF) * (6.28f / 65536.0f) + ms_cameraRoll, fluffyalpha);
				bCloudOnScreen[i] = true;
			} else
				bCloudOnScreen[i] = false;
		}
		CSprite::FlushSpriteBuffer();

		// Highlights
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCloudTex[3]));
		for (int32 i = 0; i < 37; i++) {
			float y = CoorsOffsetY[i] * 2.0f;
			float x = CoorsOffsetX[i] * 2.0f;
			CVector worldpos = TheCamera.GetPosition();
			worldpos.x += rot_cos * x + rot_sin * y;
			worldpos.y += rot_sin * x - rot_cos * y;
			worldpos.z = CoorsOffsetZ[i] * 40.0f + 40.0f;
			REPLAY(ReplayKey(0x680 + i);)

			if (bCloudOnScreen[i] && CSprite::CalcScreenCoors(worldpos, &screenpos, &szx, &szy, false) &&
				hilight > 0.0f) {
				float angle = GetATanOfXY(sundx, sundy);
				if (sundist < 213.0f) {
					float recipz = 1.0f / screenpos.z;
					CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(screenpos.x, screenpos.y, screenpos.z,
						szx * 30.0f, szy * 30.0f, (int32)(hilight * 200.0f), 0, 0, 255, recipz,
						1.7f - angle + ms_cameraRoll, 255);
				}
			}
		}
		CSprite::FlushSpriteBuffer();
		//! GUESS: an empty loop, as a macro that is empty in the finished game leaves it
		do {
		} while (0);
	}

	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	REPLAY(ReplayKey(0);)
}

inline float
Clamp(float v, float low, float high)
{
	if (v < low)
		return low;
	return FMin(v, high);
}

bool
UseDarkBackground()
{
	return TheCamera.GetForward().z < -0.9f;
}

void
CClouds::RenderBackground(
	int16 topred, int16 topgreen, int16 topblue, int16 botred, int16 botgreen, int16 botblue, int16 alpha)
{
	gHalfColours2D = 0;
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDZERO);

	CVector right = CrossProduct(TheCamera.GetUp(), TheCamera.GetForward());
	right.Normalise();
	float c = SqrtF(right.MagnitudeSqr2D());
	if (c > 1.0f)
		c = 1.0f;
	ms_cameraRoll = acosf(Clamp(c, -1.0f, 1.0f));
	if (right.z < 0.0f)
		ms_cameraRoll = -ms_cameraRoll;
	ms_HorizonTilt = tanf(ms_cameraRoll) * (SCREEN_WIDTH / 2.0f);

	if (UseDarkBackground()) {
		ms_colourTop.r = 50;
		ms_colourTop.g = 50;
		ms_colourTop.b = 50;
		ms_colourTop.a = 255;
		ms_colourBottom = ms_colourTop;
		CSprite2d::DrawRect(CRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), ms_colourBottom, ms_colourBottom,
			ms_colourTop, ms_colourTop);
	} else {
		CRGBA black(32, 32, 32, 255);
		CSprite2d::DrawRect(CRect(0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT), black, black, black, black);

		uint8 fogr = (topred + 2 * botred) / 3;
		uint8 fogg = (topgreen + 2 * botgreen) / 3;
		uint8 fogb = (topblue + 2 * botblue) / 3;
		ms_horizonZ = CSprite::CalcHorizonCoors();

		REPLAY(ReplayKey(0x5C0);)
		// Draw top/bottom gradient
		float gradheight = SCREEN_HEIGHT / 2.0f;
		ms_colourTop.r = topred;
		ms_colourTop.g = topgreen;
		ms_colourTop.b = topblue;
		ms_colourTop.a = alpha;
		ms_colourBottom.r = botred;
		ms_colourBottom.g = botgreen;
		ms_colourBottom.b = botblue;
		ms_colourBottom.a = alpha;
		float botleft = ms_horizonZ + ms_HorizonTilt;
		float botright = ms_horizonZ - ms_HorizonTilt;
		float topright = botright - gradheight;
		float topleft = botleft - gradheight;
		CSprite2d::DrawAnyRect(0.0f, topleft, SCREEN_WIDTH, topright, 0.0f, botleft, SCREEN_WIDTH, botright,
			ms_colourTop, ms_colourTop, ms_colourBottom, ms_colourBottom);

		REPLAY(ReplayKey(0x5C1);)
		// draw the small stripe
		ms_colourTop.r = fogr;
		ms_colourTop.g = fogg;
		ms_colourTop.b = fogb;
		ms_colourTop.a = alpha;
		{
			float topleft = ms_horizonZ + ms_HorizonTilt;
			float topright = ms_horizonZ - ms_HorizonTilt;
			float botleft = topleft + SMALLSTRIPHEIGHT;
			float botright = topright + SMALLSTRIPHEIGHT;
			CSprite2d::DrawAnyRect(0.0f, topleft, SCREEN_WIDTH, topright, 0.0f, botleft, SCREEN_WIDTH, botright,
				ms_colourTop, ms_colourTop, ms_colourTop, ms_colourTop);
		}

		REPLAY(ReplayKey(0x5C2);)
		// Only top
#ifdef LCS_LIBRW // always and in one form, also above the picture: between two ticks the camera still looks higher, and
				 // without this the ground colour of the sky was to be seen there
		if (gReplaying) {
			ms_colourTop.r = topred;
			ms_colourTop.g = topgreen;
			ms_colourTop.b = topblue;
			ms_colourTop.a = alpha;
			const float above = 8.0f * SCREEN_HEIGHT;
			CSprite2d::DrawAnyRect(0.0f, topleft - above, SCREEN_WIDTH, topright - above, 0.0f, topleft, SCREEN_WIDTH,
				topright, ms_colourTop, ms_colourTop, ms_colourTop, ms_colourTop);
		} else
#endif
			if (ms_horizonZ + ms_HorizonTilt - gradheight > 0.0f || ms_horizonZ - ms_HorizonTilt - gradheight > 0.0f) {
			ms_colourTop.r = topred;
			ms_colourTop.g = topgreen;
			ms_colourTop.b = topblue;
			ms_colourTop.a = alpha;
			if (ms_horizonZ - Abs(ms_HorizonTilt) - gradheight > SCREEN_HEIGHT) {
				// only top is visible
				CSprite2d::DrawAnyRect(0.0f, 0.0f, SCREEN_WIDTH, 0.0f, 0.0f, SCREEN_HEIGHT, SCREEN_WIDTH, SCREEN_HEIGHT,
					ms_colourTop, ms_colourTop, ms_colourTop, ms_colourTop);
			} else {
				float botright = ms_horizonZ - ms_HorizonTilt - gradheight;
				float botleft = ms_horizonZ + ms_HorizonTilt - gradheight;
				float topright = FMin(ms_horizonZ - ms_HorizonTilt - 2.0f * SCREEN_HEIGHT, 0.0f);
				float topleft = FMin(ms_horizonZ + ms_HorizonTilt - 2.0f * SCREEN_HEIGHT, 0.0f);
				CSprite2d::DrawAnyRect(0.0f, topleft, SCREEN_WIDTH, topright, 0.0f, botleft, SCREEN_WIDTH, botright,
					ms_colourTop, ms_colourTop, ms_colourTop, ms_colourTop);
			}
		}

		REPLAY(ReplayKey(0);)
		// Set both to fog colour for RenderHorizon
		ms_colourTop.r = fogr;
		ms_colourTop.g = fogg;
		ms_colourTop.b = fogb;
		ms_colourBottom.r = fogr;
		ms_colourBottom.g = fogg;
		ms_colourBottom.b = fogb;
	}
	gHalfColours2D = 1;
}

void
CClouds::RenderHorizon()
{
	if (UseDarkBackground())
		return;

	ms_colourBottom.a = 230;
	ms_colourTop.a = 80;

	REPLAY(ReplayKey(0x5C3);)
	float topleft = ms_horizonZ + ms_HorizonTilt;
	float topright = ms_horizonZ - ms_HorizonTilt;
	float botleft = topleft + SMALLSTRIPHEIGHT;
	float botright = topright + SMALLSTRIPHEIGHT;
	CSprite2d::DrawAnyRect(0.0f, topleft, SCREEN_WIDTH, topright, 0.0f, botleft, SCREEN_WIDTH, botright, ms_colourTop,
		ms_colourTop, ms_colourBottom, ms_colourBottom);

	ms_colourBkGrd.r = 100;
	ms_colourBkGrd.g = 100;
	ms_colourBkGrd.b = 100;
	ms_colourBkGrd.a = 0;

	float stripleft = ms_horizonZ + ms_HorizonTilt;
	float stripright = ms_horizonZ - ms_HorizonTilt;
	float bottomleft = stripleft + HORIZSTRIPHEIGHT + SMALLSTRIPHEIGHT;
	float bottomright = stripright + HORIZSTRIPHEIGHT + SMALLSTRIPHEIGHT;
	CSprite2d::DrawAnyRect(0.0f, stripleft + SMALLSTRIPHEIGHT, SCREEN_WIDTH, stripright + SMALLSTRIPHEIGHT, 0.0f,
		bottomleft, SCREEN_WIDTH, bottomright, ms_colourBottom, ms_colourBottom, ms_colourBkGrd, ms_colourBkGrd);

	if (ms_colourBkGrd.a != 0) {
		// never true: the alpha is 0
		int32 left = (int32)FMax(bottomleft, SCREEN_HEIGHT);
		int32 right = (int32)FMax(bottomright, SCREEN_HEIGHT);
		CSprite2d::DrawAnyRect(0.0f, bottomleft, SCREEN_WIDTH, bottomright, 0.0f, left, SCREEN_WIDTH, right,
			ms_colourBkGrd, ms_colourBkGrd, ms_colourBkGrd, ms_colourBkGrd);
	}
	REPLAY(ReplayKey(0);)
}
