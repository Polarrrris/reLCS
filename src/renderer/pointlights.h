// CPointLights
#pragma once
#include "vector.h"
enum { NUMPOINTLIGHTS = 32 };
class CRegisteredPointLight {
public: // size 0x40 ok
	CVector coors; // 0x00
	CVector dir; // 0x10
	float radius; // 0x20
	float red, green, blue; // 0x24
	uint8 type; // 0x30
	uint8 fogType; // 0x31
	bool castExtraShadows; // 0x34
	CRegisteredPointLight() {}
};
class CPointLights {
public:
	enum { LIGHT_POINT, LIGHT_DIRECTIONAL, LIGHT_DARKEN, LIGHT_FOGONLY_ALWAYS, LIGHT_FOGONLY };
	enum { FOG_NONE, FOG_NORMAL, FOG_ALWAYS };
	static int32 NumLights;
	static CRegisteredPointLight aLights[NUMPOINTLIGHTS];
	static CVector aCachedMapReads[32];
	static float aCachedMapReadResults[32];
	static int32 NextCachedValue;
	static void Init();
	static void AddLight(uint8 type, CVector coors, CVector dir, float radius, float red, float green, float blue,
		uint8 fogType, bool castExtraShadows);
	static float GenerateLightsAffectingObject(CVector *objCoors);
	static void RemoveLightsAffectingObject();
	static void RenderFogEffect();
	static bool ProcessVerticalLineUsingCache(CVector coors, float *groundZ);
};
