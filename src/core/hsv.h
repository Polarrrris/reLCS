#pragma once
#include "rgba.h"
// Colour as hue (degrees, -1: none), saturation and value
class cHSV { public:
	float h, s, v;
	cHSV(const CRGBA &col);
};
