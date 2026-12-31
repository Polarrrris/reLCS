// CRGBA
#pragma once
#include "vector.h"
// Element of the colour arrays in CHeli::UpdateHelis and CPlane::ProcessControl: they are destroyed by a loop, but not
// constructed by one, and each CRGBA(..) is made in a temporary first. A type of its own does that (name ours; how the
// original spelled it is open)
struct CRGBAValue {
	RslRGBA rgba;
	~CRGBAValue() {}
	operator RslRGBA &() { return rgba; }
} __attribute__((aligned(4)));
class cHSV;
class CRGBA {
public:
	uint8 r, g, b, a;
	CRGBA() {}
	explicit CRGBA(uint32 rgba)
	{
		r = rgba >> 24;
		g = rgba >> 16;
		b = rgba >> 8;
		a = rgba;
	}
	~CRGBA() {
	} // proven by the stack: a variable is in memory from its declaration on (CRadar::DrawBlips, CMenuManager::DrawBox)
	CRGBA(uint8 red, uint8 green, uint8 blue, uint8 alpha);
	CRGBA &operator=(const CRGBA &other)
	{
		r = other.r;
		g = other.g;
		b = other.b;
		a = other.a;
		return *this;
	}
	CRGBA &operator=(const cHSV &hsv); // 2b9d18
	void Set(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
	{
		r = r_;
		g = g_;
		b = b_;
		a = a_;
	}
	operator RslRGBA &() { return *(RslRGBA *)this; }
	operator CRGBAValue &() { return *(CRGBAValue *)this; }
	bool operator==(const CRGBA &other) const { return r == other.r && g == other.g && b == other.b && a == other.a; }
} __attribute__((aligned(4))); // the alignment is proven by the stack layout of CClouds::RenderBackground
