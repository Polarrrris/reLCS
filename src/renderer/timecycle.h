// CTimeCycle as LCS has it: one object (pTimeCycle), all members non-static. Offsets proven by Timecycle.cpp.
#pragma once
#include "vector.h"
enum { NUMHOURS = 24, NUMWEATHERS = 8, WEATHER_EXTRACOLOURS = 6 };
class CTimeCycle {
public:
	CVector m_VectorToSun[16]; // 0x000
	float m_fShadowFrontX[16], m_fShadowFrontY[16], m_fShadowSideX[16], m_fShadowSideY[16], m_fShadowDisplacementX[16],
		m_fShadowDisplacementY[16]; // 0x100
#define TABLE(type, name) type name[NUMHOURS][NUMWEATHERS]
	TABLE(uint8, m_nAmbientRed);
	TABLE(uint8, m_nAmbientGreen);
	TABLE(uint8, m_nAmbientBlue); // 0x280
	TABLE(uint8, m_nAmbientRed_Obj);
	TABLE(uint8, m_nAmbientGreen_Obj);
	TABLE(uint8, m_nAmbientBlue_Obj);
	TABLE(uint8, m_nAmbientRed_Bl);
	TABLE(uint8, m_nAmbientGreen_Bl);
	TABLE(uint8, m_nAmbientBlue_Bl);
	TABLE(uint8, m_nAmbientRed_Obj_Bl);
	TABLE(uint8, m_nAmbientGreen_Obj_Bl);
	TABLE(uint8, m_nAmbientBlue_Obj_Bl);
	TABLE(uint8, m_nDirectionalRed);
	TABLE(uint8, m_nDirectionalGreen);
	TABLE(uint8, m_nDirectionalBlue); // 0xB80
	TABLE(uint8, m_nSkyTopRed);
	TABLE(uint8, m_nSkyTopGreen);
	TABLE(uint8, m_nSkyTopBlue); // 0xDC0
	TABLE(uint8, m_nSkyBottomRed);
	TABLE(uint8, m_nSkyBottomGreen);
	TABLE(uint8, m_nSkyBottomBlue);
	TABLE(uint8, m_nSunCoreRed);
	TABLE(uint8, m_nSunCoreGreen);
	TABLE(uint8, m_nSunCoreBlue); // 0x1240
	TABLE(uint8, m_nSunCoronaRed);
	TABLE(uint8, m_nSunCoronaGreen);
	TABLE(uint8, m_nSunCoronaBlue);
	TABLE(int8, m_fSunSize);
	TABLE(int8, m_fSpriteSize);
	TABLE(int8, m_fSpriteBrightness); // 0x16C0
	TABLE(uint8, m_nShadowStrength);
	TABLE(uint8, m_nLightShadowStrength);
	TABLE(uint8, m_nPoleShadowStrength); // 0x1900
	TABLE(int16, m_fFarClip);
	TABLE(int16, m_fFogStart); // 0x1B40
	TABLE(uint8, m_fLightsOnGroundBrightness); // 0x1E40
	TABLE(uint8, m_nLowCloudsRed);
	TABLE(uint8, m_nLowCloudsGreen);
	TABLE(uint8, m_nLowCloudsBlue); // 0x1F00
	TABLE(uint8, m_nFluffyCloudsTopRed);
	TABLE(uint8, m_nFluffyCloudsTopGreen);
	TABLE(uint8, m_nFluffyCloudsTopBlue);
	TABLE(uint8, m_nFluffyCloudsBottomRed);
	TABLE(uint8, m_nFluffyCloudsBottomGreen);
	TABLE(uint8, m_nFluffyCloudsBottomBlue);
	TABLE(uint8, m_fBlurRed);
	TABLE(uint8, m_fBlurGreen);
	TABLE(uint8, m_fBlurBlue); // 0x25C0
	TABLE(uint8, m_fWaterRed);
	TABLE(uint8, m_fWaterGreen);
	TABLE(uint8, m_fWaterBlue);
	TABLE(uint8, m_fWaterAlpha); // 0x2800
#undef TABLE
	float GetAmbientRed() { return m_fCurrentAmbientRed; }
	float GetAmbientGreen() { return m_fCurrentAmbientGreen; }
	float GetAmbientBlue() { return m_fCurrentAmbientBlue; }
	float GetDirectionalRed() { return m_fCurrentDirectionalRed; }
	float GetDirectionalGreen() { return m_fCurrentDirectionalGreen; }
	float GetDirectionalBlue() { return m_fCurrentDirectionalBlue; }
	float m_fCurrentAmbientRed, m_fCurrentAmbientGreen, m_fCurrentAmbientBlue; // 0x2B00
	float m_fCurrentAmbientRed_Obj, m_fCurrentAmbientGreen_Obj, m_fCurrentAmbientBlue_Obj;
	float m_fCurrentAmbientRed_Bl, m_fCurrentAmbientGreen_Bl, m_fCurrentAmbientBlue_Bl;
	float m_fCurrentAmbientRed_Obj_Bl, m_fCurrentAmbientGreen_Obj_Bl, m_fCurrentAmbientBlue_Obj_Bl;
	float m_fCurrentDirectionalRed, m_fCurrentDirectionalGreen, m_fCurrentDirectionalBlue; // 0x2B30
	int32 m_nCurrentSkyTopRed, m_nCurrentSkyTopGreen, m_nCurrentSkyTopBlue; // 0x2B3C
	int32 m_nCurrentSkyBottomRed, m_nCurrentSkyBottomGreen, m_nCurrentSkyBottomBlue; // 0x2B48
	int32 m_nCurrentFogColourRed, m_nCurrentFogColourGreen, m_nCurrentFogColourBlue; // 0x2B54
	int32 m_nCurrentSunCoreRed, m_nCurrentSunCoreGreen, m_nCurrentSunCoreBlue; // 0x2B60
	int32 m_nCurrentSunCoronaRed, m_nCurrentSunCoronaGreen, m_nCurrentSunCoronaBlue; // 0x2B6C
	float m_fCurrentSunSize, m_fCurrentSpriteSize, m_fCurrentSpriteBrightness; // 0x2B78
	int16 m_nCurrentShadowStrength, m_nCurrentLightShadowStrength, m_nCurrentPoleShadowStrength; // 0x2B84
	float m_fCurrentFarClip, m_fCurrentFogStart, m_fCurrentLightsOnGroundBrightness; // 0x2B8C
	int32 m_nCurrentLowCloudsRed, m_nCurrentLowCloudsGreen, m_nCurrentLowCloudsBlue; // 0x2B98
	int32 m_nCurrentFluffyCloudsTopRed, m_nCurrentFluffyCloudsTopGreen, m_nCurrentFluffyCloudsTopBlue;
	int32 m_nCurrentFluffyCloudsBottomRed, m_nCurrentFluffyCloudsBottomGreen, m_nCurrentFluffyCloudsBottomBlue;
	float m_fCurrentBlurRed, m_fCurrentBlurGreen, m_fCurrentBlurBlue; // 0x2BBC
	float m_fCurrentWaterRed, m_fCurrentWaterGreen, m_fCurrentWaterBlue, m_fCurrentWaterAlpha; // 0x2BC8
	int32 m_CurrentStoredValue, m_FogReduction, m_ExtraColour, m_bExtraColourOn;
	float m_ExtraColourInter; // 0x2BD8

	int32 GetShadowStrength() { return m_nCurrentShadowStrength; }
	float GetSpriteBrightness() { return m_fCurrentSpriteBrightness; }
	CVector &GetSunDirection() { return m_VectorToSun[m_CurrentStoredValue]; }
	float Interpolate(uint8 *a, uint8 *b);
	float Interpolate(int8 *a, int8 *b);
	float Interpolate(int16 *a, int16 *b);
	void Update();
	void ForceUpdate();
	void StartExtraColour(int32 colour, bool fade);
	void StopExtraColour(bool fade);
};
extern CTimeCycle *pTimeCycle;
