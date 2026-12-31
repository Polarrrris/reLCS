// CCoronas
#pragma once
#include "vector.h"
enum { NUMCORONAS = 56 };
struct CRegisteredCorona { // 0x80 bytes
	CVector coors;
	uintptr id, lastLOScheck;
	RslTexture *texture;
	float size, someAngle, drawDist, nearDist, heightAboveRoad;
	uint8 red, green, blue; // 0x30
	uint8 alpha; // alpha when fully visible
	uint8 fadeAlpha; // actual value used for rendering, faded
	uint8 registeredThisFrame, flareType, reflection;
	uint8 LOScheck : 1, offScreen : 1, firstUpdate : 1, drawStreak : 1, sightClear : 1, useNearDist : 1,
		renderReflection : 1; // 0x38
	int16 prevX[6], prevY[6]; // 0x3A
	uint8 prevRed[6], prevGreen[6], prevBlue[6];
	bool hasValue[6]; // 0x52
	void Update();
};

class CCoronas {
public:
	enum { SUN_CORE = 1, SUN_CORONA };
	enum {
		TYPE_STAR,
		TYPE_NORMAL,
		TYPE_MOON,
		TYPE_REFLECT,
		TYPE_HEADLIGHT,
		TYPE_HEX,
		TYPE_CIRCLE,
		TYPE_RING,
		TYPE_STREAK,
		NUM_TYPES
	};
	enum { FLARE_NONE, FLARE_SUN, FLARE_HEADLIGHTS };
	enum { REFLECTION_OFF, REFLECTION_ON };
	enum { LOSCHECK_OFF, LOSCHECK_ON };
	enum { STREAK_OFF, STREAK_ON };
	static CRegisteredCorona aCoronas[NUMCORONAS];
	static float LightsMult, SunScreenX, SunScreenY;
	static bool SunBlockedByClouds;
	static int32 bChangeBrightnessImmediately;
	static uint32 MoonSize;
	static void Update();
	static void Render();
	static void RenderReflections();
	static void RenderSunReflection();
	static void Init();
	static void RegisterCorona(uintptr id, uint8 red, uint8 green, uint8 blue, uint8 alpha, const CVector &coors,
		float size, float drawDist, uint8 type, uint8 flareType, uint8 reflection, uint8 LOScheck, uint8 drawStreak,
		float someAngle, bool useNearDist = false, float nearDist = 1.5f);
	static void RegisterCorona(uintptr id, uint8 red, uint8 green, uint8 blue, uint8 alpha, const CVector &coors,
		float size, float drawDist, RslTexture *texture, uint8 flareType, uint8 reflection, uint8 LOScheck,
		uint8 drawStreak, float someAngle, bool useNearDist = false, float nearDist = 1.5f);
	static void UpdateCoronaCoors(uintptr id, const CVector &coors, float drawDist, float someAngle);
	static void DoSunAndMoon();
};
extern RslTexture *gpCoronaTexture[CCoronas::NUM_TYPES];
