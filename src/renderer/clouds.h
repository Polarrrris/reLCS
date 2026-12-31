// CClouds
#pragma once
#include "rgba.h"
class CClouds {
public:
	static float CloudRotation;
	static uint32 IndividualRotation;
	static float ms_cameraRoll, ms_HorizonTilt, ms_horizonZ;
	static CRGBA ms_colourTop, ms_colourBottom, ms_colourBkGrd;
	static void Init();
	static void Update();
	static void Render();
	static void RenderHorizon();
	static void RenderBackground(
		int16 topred, int16 topgreen, int16 topblue, int16 botred, int16 botgreen, int16 botblue, int16 alpha);
};
