// CRGBA, cHSV (0x2b9cf8-0x2ba090)
#include "types.h"
#include "rgba.h"
#include "hsv.h"
#include "math_vu.h"

float floorf(float);

static void HSVToRGB(float &r, float &g, float &b, float h, float s, float v); // 2b9f30, name ours
static void RGBToHSV(float r, float g, float b, float &h, float &s,
	float &v); // 2b9e30, name ours; the tables call it cHSV::operator=(CRGBA const&)

CRGBA::CRGBA(uint8 red, uint8 green, uint8 blue, uint8 alpha) : r(red), g(green), b(blue), a(alpha) {}

CRGBA &
CRGBA::operator=(const cHSV &hsv) // alpha stays
{
	float fr, fg, fb;
	HSVToRGB(fr, fg, fb, hsv.h, hsv.s, hsv.v);
	r = (int32)(fr * 255.0f);
	g = (int32)(fg * 255.0f);
	b = (int32)(fb * 255.0f);
	return *this;
}

cHSV::cHSV(const CRGBA &col) // 2b9da8
{
	RGBToHSV(col.r / 255.0f, col.g / 255.0f, col.b / 255.0f, h, s, v);
}

static void
RGBToHSV(float r, float g, float b, float &h, float &s, float &v)
{
	float min, max;
	min = r < g ? FMin(b, r) : FMin(b, g);
	max = r > g ? FMax(b, r) : FMax(b, g);
	v = max;
	float delta = max - min;
	if (max == 0.0f) {
		s = 0.0f;
		h = -1.0f;
		return;
	}
	s = delta / max;
	if (r == max)
		h = (g - b) / delta;
	else if (g == max)
		h = (b - r) / delta + 2.0f;
	else
		h = (r - g) / delta + 4.0f;
	h *= 60.0f;
	if (h < 0.0f)
		h += 360.0f;
}

static void
HSVToRGB(float &r, float &g, float &b, float h, float s, float v)
{
	if (s == 0.0f) {
		r = g = b = v;
		return;
	}
	h /= 60.0f;
	int32 i = floorf(h);
	float f = h - i;
	float p = v * (1.0f - s);
	float q = v * (1.0f - s * f);
	float t = v * (1.0f - s * (1.0f - f));
	switch (i) {
	case 0:
		r = v;
		g = t;
		b = p;
		break;
	case 1:
		r = q;
		g = v;
		b = p;
		break;
	case 2:
		r = p;
		g = v;
		b = t;
		break;
	case 3:
		r = p;
		g = q;
		b = v;
		break;
	case 4:
		r = t;
		g = p;
		b = v;
		break;
	default:
		r = v;
		g = p;
		b = q;
		break;
	}
}
