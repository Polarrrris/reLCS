// CTrafficLights (0x23c0c8-0x23e2e8)
#pragma once
#include "types.h"
class CEntity;
class CVehicle;
enum {
	PED_LIGHTS_WALK,
	PED_LIGHTS_WALK_BLINK,
	PED_LIGHTS_DONT_WALK,
	CAR_LIGHTS_GREEN = 0,
	CAR_LIGHTS_YELLOW,
	CAR_LIGHTS_RED,
	CAR_LIGHTS_NONE
};
class CTrafficLights {
public:
	static bool bGreenLightsCheat; // a word
	static void DisplayActualLight(CEntity *ent);
	static int32 FindTrafficLightType(CEntity *light);
	static int32 LightForPeds();
	static int32 LightForCars1();
	static int32 LightForCars2();
	static int32 LightForCars1_Visual();
	static int32 LightForCars2_Visual();
	static bool ShouldCarStopForLight(CVehicle *vehicle, bool alwaysStop);
	static bool ShouldCarStopForBridge(CVehicle *vehicle);
};
