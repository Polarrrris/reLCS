#include "timecycle.h"
#include "timer.h"
#include "clock.h"
#include "general.h"
#include "camera.h"
#include "weather.h"
#include "ZoneCull.h"
#include "shadows.h"
#include "game.h"
#include "math_vu.h"

static CTimeCycle TimeCycle;
CTimeCycle *pTimeCycle = &TimeCycle;

static float interp_c0, interp_c2, interp_c1, interp_c3;

float
CTimeCycle::Interpolate(uint8 *a, uint8 *b)
{
	return interp_c0 * a[CWeather::OldWeatherType] + interp_c1 * b[CWeather::OldWeatherType] +
		interp_c2 * a[CWeather::NewWeatherType] + interp_c3 * b[CWeather::NewWeatherType];
}

float
CTimeCycle::Interpolate(int8 *a, int8 *b)
{
	return interp_c0 * a[CWeather::OldWeatherType] + interp_c1 * b[CWeather::OldWeatherType] +
		interp_c2 * a[CWeather::NewWeatherType] + interp_c3 * b[CWeather::NewWeatherType];
}

float
CTimeCycle::Interpolate(int16 *a, int16 *b)
{
	return interp_c0 * a[CWeather::OldWeatherType] + interp_c1 * b[CWeather::OldWeatherType] +
		interp_c2 * a[CWeather::NewWeatherType] + interp_c3 * b[CWeather::NewWeatherType];
}

void
CTimeCycle::Update()
{
	if ((CTimer::m_FrameCounter & 0xF) == 0)
		ForceUpdate();
}

void
CTimeCycle::ForceUpdate()
{
	int16 h1 = CClock::GetHours();
	float timeInterp = (CClock::GetMinutes() + CClock::GetSeconds() * (1.0f / 60.0f)) * (1.0f / 60.0f);
	int16 h2 = (h1 + 1) % 24;
	// coefficients for a bilinear interpolation between the hours and the two weathers
	interp_c0 = (1.0f - timeInterp) * (1.0f - CWeather::InterpolationValue);
	interp_c1 = timeInterp * (1.0f - CWeather::InterpolationValue);
	interp_c2 = (1.0f - timeInterp) * CWeather::InterpolationValue;
	interp_c3 = timeInterp * CWeather::InterpolationValue;

#define INTERP(v) Interpolate(v[h1], v[h2])

	m_nCurrentSkyTopRed = INTERP(m_nSkyTopRed);
	m_nCurrentSkyTopGreen = INTERP(m_nSkyTopGreen);
	m_nCurrentSkyTopBlue = INTERP(m_nSkyTopBlue);

	m_nCurrentSkyBottomRed = INTERP(m_nSkyBottomRed);
	m_nCurrentSkyBottomGreen = INTERP(m_nSkyBottomGreen);
	m_nCurrentSkyBottomBlue = INTERP(m_nSkyBottomBlue);

	m_fCurrentAmbientRed = INTERP(m_nAmbientRed);
	m_fCurrentAmbientGreen = INTERP(m_nAmbientGreen);
	m_fCurrentAmbientBlue = INTERP(m_nAmbientBlue);

	m_fCurrentAmbientRed_Obj = INTERP(m_nAmbientRed_Obj);
	m_fCurrentAmbientGreen_Obj = INTERP(m_nAmbientGreen_Obj);
	m_fCurrentAmbientBlue_Obj = INTERP(m_nAmbientBlue_Obj);

	m_fCurrentAmbientRed_Bl = INTERP(m_nAmbientRed_Bl);
	m_fCurrentAmbientGreen_Bl = INTERP(m_nAmbientGreen_Bl);
	m_fCurrentAmbientBlue_Bl = INTERP(m_nAmbientBlue_Bl);

	m_fCurrentAmbientRed_Obj_Bl = INTERP(m_nAmbientRed_Obj_Bl);
	m_fCurrentAmbientGreen_Obj_Bl = INTERP(m_nAmbientGreen_Obj_Bl);
	m_fCurrentAmbientBlue_Obj_Bl = INTERP(m_nAmbientBlue_Obj_Bl);

	m_fCurrentDirectionalRed = INTERP(m_nDirectionalRed);
	m_fCurrentDirectionalGreen = INTERP(m_nDirectionalGreen);
	m_fCurrentDirectionalBlue = INTERP(m_nDirectionalBlue);

	m_nCurrentSunCoreRed = INTERP(m_nSunCoreRed);
	m_nCurrentSunCoreGreen = INTERP(m_nSunCoreGreen);
	m_nCurrentSunCoreBlue = INTERP(m_nSunCoreBlue);

	m_nCurrentSunCoronaRed = INTERP(m_nSunCoronaRed);
	m_nCurrentSunCoronaGreen = INTERP(m_nSunCoronaGreen);
	m_nCurrentSunCoronaBlue = INTERP(m_nSunCoronaBlue);

	m_fCurrentSunSize = INTERP(m_fSunSize) * 0.1f;
	m_fCurrentSpriteSize = INTERP(m_fSpriteSize) * 0.1f;
	m_fCurrentSpriteBrightness = INTERP(m_fSpriteBrightness) * 0.1f;
	m_nCurrentShadowStrength = INTERP(m_nShadowStrength);
	m_nCurrentLightShadowStrength = INTERP(m_nLightShadowStrength);
	m_nCurrentPoleShadowStrength = INTERP(m_nPoleShadowStrength);
	m_fCurrentFarClip = INTERP(m_fFarClip);
	m_fCurrentFogStart = INTERP(m_fFogStart);
	m_fCurrentLightsOnGroundBrightness = INTERP(m_fLightsOnGroundBrightness) * 0.1f;

	m_nCurrentLowCloudsRed = INTERP(m_nLowCloudsRed);
	m_nCurrentLowCloudsGreen = INTERP(m_nLowCloudsGreen);
	m_nCurrentLowCloudsBlue = INTERP(m_nLowCloudsBlue);

	m_nCurrentFluffyCloudsTopRed = INTERP(m_nFluffyCloudsTopRed);
	m_nCurrentFluffyCloudsTopGreen = INTERP(m_nFluffyCloudsTopGreen);
	m_nCurrentFluffyCloudsTopBlue = INTERP(m_nFluffyCloudsTopBlue);

	m_nCurrentFluffyCloudsBottomRed = INTERP(m_nFluffyCloudsBottomRed);
	m_nCurrentFluffyCloudsBottomGreen = INTERP(m_nFluffyCloudsBottomGreen);
	m_nCurrentFluffyCloudsBottomBlue = INTERP(m_nFluffyCloudsBottomBlue);

	m_fCurrentBlurRed = INTERP(m_fBlurRed);
	m_fCurrentBlurGreen = INTERP(m_fBlurGreen);
	m_fCurrentBlurBlue = INTERP(m_fBlurBlue);

	m_fCurrentWaterRed = INTERP(m_fWaterRed);
	m_fCurrentWaterGreen = INTERP(m_fWaterGreen);
	m_fCurrentWaterBlue = INTERP(m_fWaterBlue);
	m_fCurrentWaterAlpha = INTERP(m_fWaterAlpha);
#undef INTERP

	if (m_FogReduction != 0)
		m_fCurrentFarClip = FMax(m_FogReduction * (650.0f / 64.0f), m_fCurrentFarClip);

	m_CurrentStoredValue = (m_CurrentStoredValue + 1) & 0xF;

	// position of the sun in minutes of the day; in the middle of the day it does not move evenly
	float sunTime =
		CClock::ms_nGameClockMinutes + CClock::ms_nGameClockHours * 60 + CClock::ms_nGameClockSeconds * (1.0f / 60.0f);
	if (sunTime >= 360.0f && sunTime < 720.0f) {
		sunTime = (sunTime - 360.0f) * (90.0f / 360.0f);
		sunTime = (1.0f - cosf(sunTime * Quotient(PI, 180.0f))) * 360.0f;
		sunTime += 360.0f;
	} else if (sunTime >= 720.0f && sunTime < 1080.0f) {
		sunTime = (sunTime - 720.0f) * (90.0f / 360.0f);
		sunTime = sinf(sunTime * Quotient(PI, 180.0f)) * 360.0f;
		sunTime += 720.0f;
	}
	float sunAngle = sunTime * Quotient(2.0f * PI, 24 * 60);
	m_VectorToSun[m_CurrentStoredValue] = CVector(sinf(sunAngle), 1.0f, 0.2f - cosf(sunAngle));
	m_VectorToSun[m_CurrentStoredValue].Normalise();

	if (m_bExtraColourOn)
		m_ExtraColourInter = FMin(m_ExtraColourInter + CTimer::ms_fTimeStep * (1.0f / 120.0f), 1.0f);
	else
		m_ExtraColourInter = FMax(m_ExtraColourInter - CTimer::ms_fTimeStep * (1.0f / 120.0f), 0.0f);
	if (m_ExtraColourInter > 0.0f) {
		float keep = 1.0f - m_ExtraColourInter;
#define INTERP(extra, cur) (cur * keep + extra[m_ExtraColour][WEATHER_EXTRACOLOURS] * m_ExtraColourInter)
#define INTERPscl(extra, scl, cur) (cur * keep + extra[m_ExtraColour][WEATHER_EXTRACOLOURS] * scl * m_ExtraColourInter)
		if (m_nSkyTopRed[m_ExtraColour][WEATHER_EXTRACOLOURS] != 0 ||
			m_nSkyTopGreen[m_ExtraColour][WEATHER_EXTRACOLOURS] != 0 ||
			m_nSkyTopBlue[m_ExtraColour][WEATHER_EXTRACOLOURS] != 0) {
			m_nCurrentSkyTopRed = INTERP(m_nSkyTopRed, m_nCurrentSkyTopRed);
			m_nCurrentSkyTopGreen = INTERP(m_nSkyTopGreen, m_nCurrentSkyTopGreen);
			m_nCurrentSkyTopBlue = INTERP(m_nSkyTopBlue, m_nCurrentSkyTopBlue);

			m_nCurrentSkyBottomRed = INTERP(m_nSkyBottomRed, m_nCurrentSkyBottomRed);
			m_nCurrentSkyBottomGreen = INTERP(m_nSkyBottomGreen, m_nCurrentSkyBottomGreen);
			m_nCurrentSkyBottomBlue = INTERP(m_nSkyBottomBlue, m_nCurrentSkyBottomBlue);

			m_nCurrentSunCoreRed = INTERP(m_nSunCoreRed, m_nCurrentSunCoreRed);
			m_nCurrentSunCoreGreen = INTERP(m_nSunCoreGreen, m_nCurrentSunCoreGreen);
			m_nCurrentSunCoreBlue = INTERP(m_nSunCoreBlue, m_nCurrentSunCoreBlue);

			m_nCurrentSunCoronaRed = INTERP(m_nSunCoronaRed, m_nCurrentSunCoronaRed);
			m_nCurrentSunCoronaGreen = INTERP(m_nSunCoronaGreen, m_nCurrentSunCoronaGreen);
			m_nCurrentSunCoronaBlue = INTERP(m_nSunCoronaBlue, m_nCurrentSunCoronaBlue);

			m_fCurrentSunSize = INTERPscl(m_fSunSize, 0.1f, m_fCurrentSunSize);

			m_nCurrentLowCloudsRed = INTERP(m_nLowCloudsRed, m_nCurrentLowCloudsRed);
			m_nCurrentLowCloudsGreen = INTERP(m_nLowCloudsGreen, m_nCurrentLowCloudsGreen);
			m_nCurrentLowCloudsBlue = INTERP(m_nLowCloudsBlue, m_nCurrentLowCloudsBlue);

			m_nCurrentFluffyCloudsTopRed = INTERP(m_nFluffyCloudsTopRed, m_nCurrentFluffyCloudsTopRed);
			m_nCurrentFluffyCloudsTopGreen = INTERP(m_nFluffyCloudsTopGreen, m_nCurrentFluffyCloudsTopGreen);
			m_nCurrentFluffyCloudsTopBlue = INTERP(m_nFluffyCloudsTopBlue, m_nCurrentFluffyCloudsTopBlue);

			m_nCurrentFluffyCloudsBottomRed = INTERP(m_nFluffyCloudsBottomRed, m_nCurrentFluffyCloudsBottomRed);
			m_nCurrentFluffyCloudsBottomGreen = INTERP(m_nFluffyCloudsBottomGreen, m_nCurrentFluffyCloudsBottomGreen);
			m_nCurrentFluffyCloudsBottomBlue = INTERP(m_nFluffyCloudsBottomBlue, m_nCurrentFluffyCloudsBottomBlue);

			m_fCurrentWaterRed = INTERP(m_fWaterRed, m_fCurrentWaterRed);
			m_fCurrentWaterGreen = INTERP(m_fWaterGreen, m_fCurrentWaterGreen);
			m_fCurrentWaterBlue = INTERP(m_fWaterBlue, m_fCurrentWaterBlue);
			m_fCurrentWaterAlpha = INTERP(m_fWaterAlpha, m_fCurrentWaterAlpha);
		}

		m_fCurrentAmbientRed = INTERP(m_nAmbientRed, m_fCurrentAmbientRed);
		m_fCurrentAmbientGreen = INTERP(m_nAmbientGreen, m_fCurrentAmbientGreen);
		m_fCurrentAmbientBlue = INTERP(m_nAmbientBlue, m_fCurrentAmbientBlue);

		m_fCurrentAmbientRed_Obj = INTERP(m_nAmbientRed_Obj, m_fCurrentAmbientRed_Obj);
		m_fCurrentAmbientGreen_Obj = INTERP(m_nAmbientGreen_Obj, m_fCurrentAmbientGreen_Obj);
		m_fCurrentAmbientBlue_Obj = INTERP(m_nAmbientBlue_Obj, m_fCurrentAmbientBlue_Obj);

		m_fCurrentAmbientRed_Bl = INTERP(m_nAmbientRed_Bl, m_fCurrentAmbientRed_Bl);
		m_fCurrentAmbientGreen_Bl = INTERP(m_nAmbientGreen_Bl, m_fCurrentAmbientGreen_Bl);
		m_fCurrentAmbientBlue_Bl = INTERP(m_nAmbientBlue_Bl, m_fCurrentAmbientBlue_Bl);

		m_fCurrentAmbientRed_Obj_Bl = INTERP(m_nAmbientRed_Obj_Bl, m_fCurrentAmbientRed_Obj_Bl);
		m_fCurrentAmbientGreen_Obj_Bl = INTERP(m_nAmbientGreen_Obj_Bl, m_fCurrentAmbientGreen_Obj_Bl);
		m_fCurrentAmbientBlue_Obj_Bl = INTERP(m_nAmbientBlue_Obj_Bl, m_fCurrentAmbientBlue_Obj_Bl);

		m_fCurrentDirectionalRed = INTERP(m_nDirectionalRed, m_fCurrentDirectionalRed);
		m_fCurrentDirectionalGreen = INTERP(m_nDirectionalGreen, m_fCurrentDirectionalGreen);
		m_fCurrentDirectionalBlue = INTERP(m_nDirectionalBlue, m_fCurrentDirectionalBlue);

		m_fCurrentSpriteSize = INTERPscl(m_fSpriteSize, 0.1f, m_fCurrentSpriteSize);
		m_fCurrentSpriteBrightness = INTERPscl(m_fSpriteBrightness, 0.1f, m_fCurrentSpriteBrightness);
		m_nCurrentShadowStrength = INTERP(m_nShadowStrength, m_nCurrentShadowStrength);
		m_nCurrentLightShadowStrength = INTERP(m_nLightShadowStrength, m_nCurrentLightShadowStrength);
		m_nCurrentPoleShadowStrength = INTERP(m_nPoleShadowStrength, m_nCurrentPoleShadowStrength);
		m_fCurrentFarClip = INTERP(m_fFarClip, m_fCurrentFarClip);
		m_fCurrentFogStart = INTERP(m_fFogStart, m_fCurrentFogStart);
		m_fCurrentLightsOnGroundBrightness =
			INTERPscl(m_fLightsOnGroundBrightness, 0.1f, m_fCurrentLightsOnGroundBrightness);

		m_fCurrentBlurRed = INTERP(m_fBlurRed, m_fCurrentBlurRed);
		m_fCurrentBlurGreen = INTERP(m_fBlurGreen, m_fCurrentBlurGreen);
		m_fCurrentBlurBlue = INTERP(m_fBlurBlue, m_fCurrentBlurBlue);
#undef INTERP
#undef INTERPscl
	}

	CCamera &camera = TheCamera;
	CMBlur &blur = camera.m_mblur;
	if (blur.BlurType == MOTION_BLUR_NONE || blur.BlurType == MOTION_BLUR_LIGHT_SCENE) {
		blur.SetColour(m_fCurrentBlurRed, m_fCurrentBlurGreen, m_fCurrentBlurBlue);
	}

	m_fCurrentAmbientRed *= 1.0f / 255.0f;
	m_fCurrentAmbientGreen *= 1.0f / 255.0f;
	m_fCurrentAmbientBlue *= 1.0f / 255.0f;
	m_fCurrentAmbientRed_Obj *= 1.0f / 255.0f;
	m_fCurrentAmbientGreen_Obj *= 1.0f / 255.0f;
	m_fCurrentAmbientBlue_Obj *= 1.0f / 255.0f;
	m_fCurrentAmbientRed_Bl *= 1.0f / 255.0f;
	m_fCurrentAmbientGreen_Bl *= 1.0f / 255.0f;
	m_fCurrentAmbientBlue_Bl *= 1.0f / 255.0f;
	m_fCurrentAmbientRed_Obj_Bl *= 1.0f / 255.0f;
	m_fCurrentAmbientGreen_Obj_Bl *= 1.0f / 255.0f;
	m_fCurrentAmbientBlue_Obj_Bl *= 1.0f / 255.0f;
	m_fCurrentDirectionalRed *= 1.0f / 255.0f;
	m_fCurrentDirectionalGreen *= 1.0f / 255.0f;
	m_fCurrentDirectionalBlue *= 1.0f / 255.0f;

	m_nCurrentFogColourRed = (m_nCurrentSkyTopRed + 2 * m_nCurrentSkyBottomRed) / 3;
	m_nCurrentFogColourGreen = (m_nCurrentSkyTopGreen + 2 * m_nCurrentSkyBottomGreen) / 3;
	m_nCurrentFogColourBlue = (m_nCurrentSkyTopBlue + 2 * m_nCurrentSkyBottomBlue) / 3;

	CShadows::CalcPedShadowValues(m_VectorToSun[m_CurrentStoredValue], &m_fShadowFrontX[m_CurrentStoredValue],
		&m_fShadowFrontY[m_CurrentStoredValue], &m_fShadowSideX[m_CurrentStoredValue],
		&m_fShadowSideY[m_CurrentStoredValue], &m_fShadowDisplacementX[m_CurrentStoredValue],
		&m_fShadowDisplacementY[m_CurrentStoredValue]);

	if (TheCamera.GetForward().z < -0.9f ||
		!CWeather::bScriptsForceRain &&
			(CCullZones::PlayerNoRain() || CCullZones::CamNoRain() || CCutsceneMgr::ms_running)) {
		int32 reduction = m_FogReduction + 1;
		if (reduction >= 64)
			reduction = 64;
		m_FogReduction = reduction;
	} else {
		int32 reduction = m_FogReduction - 1;
		if (reduction <= 0)
			reduction = 0;
		m_FogReduction = reduction;
	}
}

void
CTimeCycle::StartExtraColour(int32 colour, bool fade)
{
	m_ExtraColour = colour;
	m_bExtraColourOn = true;
	if (fade)
		m_ExtraColourInter = 0.0f;
	else
		m_ExtraColourInter = 1.0f;
}

void
CTimeCycle::StopExtraColour(bool fade)
{
	m_bExtraColourOn = false;
	if (!fade)
		m_ExtraColourInter = 0.0f;
	// back to the default light direction
	CWeather::ExtraColourLightDir = CVector(0.7f, 0.7f, 1.0f);
	CWeather::ExtraColourLightDir.Normalise();
}
