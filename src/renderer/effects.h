// 2d effects (lights, steam, sun glare) and what the drawing code of CEntity calls
#pragma once
#include "entityext.h"
#include "rgba.h"
#include "clock.h"
#include "timecycle.h"
#include "coronas.h"
#include "shadows.h"
#include "camera.h"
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
public: // size 0x40 ok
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
	CVector pos; // 0x00 ok
	CRGBA col; // 0x10 ok
	uint8 type; // 0x14 ok
	union {
		Light light;
		Particle particle;
	}; // 0x18
};
C2dEffect *Get2dEffects(); // 1f1a70, name ours

#include "particleobject.h"
#include "bridge.h"
#include "pointlights.h"
class CMotionBlurStreaks {
public:
	static void RegisterStreak(uintptr id, uint8 r, uint8 g, uint8 b, CVector p1, CVector p2);
};
class CPickups {
public:
	static void CreateSomeMoney(CVector pos, int32 amount);
	static void DoCollectableEffects(CEntity *entity);
	static void DoMoneyEffects(CEntity *entity);
	static void DoMineEffects(CEntity *entity);
	static void DoPickUpEffects(CEntity *entity);
};
#include "trafficlights.h"
extern RslTexture *gpShadowExplosionTex, *gpShadowPedTex;
#include "occlusion.h"
