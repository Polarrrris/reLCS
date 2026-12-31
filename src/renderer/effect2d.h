// The effects of a model: lights, particles, sun glare and the attractors for peds
#pragma once
#include "modelinfo.h"
#include "vector.h"
#include "rgba.h"
enum ePedAttractorType {
	ATTRACTOR_ATM,
	ATTRACTOR_SEAT,
	ATTRACTOR_STOP,
	ATTRACTOR_PIZZA,
	ATTRACTOR_SHELTER,
	ATTRACTOR_ICECREAM
}; // ok (CPed::SetNewAttraction)
enum { ATTRACTORTYPE_ICECREAM, ATTRACTORTYPE_STARE };
enum { EFFECT_LIGHT, EFFECT_PARTICLE, EFFECT_ATTRACTOR, EFFECT_PED_ATTRACTOR, EFFECT_SUNGLARE };
enum {
	LIGHT_ON,
	LIGHT_ON_NIGHT,
	LIGHT_FLICKER,
	LIGHT_FLICKER_NIGHT,
	LIGHT_FLASH1,
	LIGHT_FLASH1_NIGHT,
	LIGHT_FLASH2,
	LIGHT_FLASH2_NIGHT,
	LIGHT_FLASH3,
	LIGHT_FLASH3_NIGHT,
	LIGHT_RANDOM_FLICKER,
	LIGHT_RANDOM_FLICKER_NIGHT,
	LIGHT_SPECIAL,
	LIGHT_BRIDGE_FLASH1,
	LIGHT_BRIDGE_FLASH2
};
enum {
	LIGHTFLAG_LOSCHECK = 1,
	LIGHTFLAG_FOG_NORMAL = 2,
	LIGHTFLAG_FOG_ALWAYS = 4,
	LIGHTFLAG_HIDE_OBJECT = 8,
	LIGHTFLAG_LONG_DIST = 16,
	LIGHTFLAG_FOG = LIGHTFLAG_FOG_NORMAL | LIGHTFLAG_FOG_ALWAYS
};
class C2dEffect {
public: // size 0x40
	C2dEffect() {}
	~C2dEffect() {} // ~CVehicleToEffect has the loop over the array
	struct Light {
		float dist;  // 0x18 ok
		float range;  // 0x1C ok, of the point light
		float size;  // 0x20 ok
		float shadowSize; // 0x24 ok
		uint8 lightType; // 0x28 ok
		uint8 roadReflection; // 0x29 ok
		uint8 flareType; // 0x2A ok
		uint8 shadowIntensity; // 0x2B
		uint8 flags;  // 0x2C ok
		RslTexture *corona; // 0x30 ok
		RslTexture *shadow; // 0x34 ok
	};
	struct Particle {
		int32 particleType; // 0x18 ok
		RslV3 dir;  // 0x1C ok
		float scale;  // 0x28 ok
	};
	struct Attractor {
		RslV3 dir;
		uint8 type, probability;
	};
	struct PedAttractor {
		RslV3 queueDir;
		RslV3 useDir;
		uint8 type;
	}; // 0x18, 0x24 ok (proven by the constructor of CPedAttractor), type at 0x30 ok
	CVector pos; // 0x00 ok
	CRGBA col; // 0x10
	uint8 type; // 0x14 ok
	union {
		Light light;
		Particle particle;
		Attractor attractor;
		PedAttractor pedattr;
	}; // 0x18
};
C2dEffect *Get2dEffects(); // 1f1a70, name ours
inline C2dEffect *
CBaseModelInfo::Get2dEffect(int32 n)
{
	if (m_2dEffectsID >= 0)
		return &Get2dEffects()[m_2dEffectsID + n];
	return nil;
}

inline C2dEffect *
Get2dEffects()
{
	return CModelInfo::ms_2dEffects;
} // 0x1F1A70
