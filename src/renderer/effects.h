// 2d effects (lights, steam, sun glare) and what the drawing code of CEntity calls
#pragma once
#include "entityext.h"
#include "effect2d.h"
#include "rgba.h"
#include "clock.h"
#include "timecycle.h"
#include "coronas.h"
#include "shadows.h"
#include "camera.h"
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
