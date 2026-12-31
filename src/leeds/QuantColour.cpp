// base::sQuantColour (0x2E9720-0x2EA218): from and to red, green and blue; see colourquantizer.h
#include "types.h"
#include "colourquantizer.h"

extern "C" float powf(float, float);

namespace base {

static inline double
Clamp(double x, const double &low, float high)
{
	return x < low ? low : x > high ? high : x;
}

// With the curve of a screen: a third of the exponent and a straight factor for dark colours, as in CIE Lab
static inline double
ToCurve(double x, float gamma)
{
	if (x >= 2.0f / 17.0f)
		return powf(x, 3.0 / gamma);
	return powf(x, 1.0 / gamma) * 0.14291365f;
}

static inline double
FromCurve(double x, float gamma)
{
	if (x >= 0.05402696132659912)
		return powf(x, gamma * (1.0 / 3.0));
	return powf(x * 6.9972320270743555, gamma);
}

static inline float
ToUnit(const float &x)
{
	return ::Clamp(x, 0.0f, 1.0f);
}

void
sQuantColour::FromRGB(float alpha, float red, float green, float blue, float gamma)
{
	double r = red;
	double g = green;
	double b = blue;
	r = ToCurve(r, gamma);
	g = ToCurve(g, gamma);
	b = ToCurve(b, gamma);
	r = Clamp(r, 1e-8f, 1.0f);
	g = Clamp(g, 1e-8f, 1.0f);
	b = Clamp(b, 1e-8f, 1.0f);
	x = r * 0.2989f + g * 0.5866f + b * 0.1145f;
	y = -r * 0.135f - g * 0.265f + b * 0.4f;
	z = r * 0.4f - g * 0.3346f - b * 0.0653f;
	a = alpha;
}

void
sQuantColour::ToRGB(float gamma, float &alpha, float &red, float &green, float &blue) const
{
	double r = x * 0.9998247f + y * -0.000044452972f + z * 1.752866f;
	double g = x * 1.0000893f + y * -0.43208134f + z * -0.8931442f;
	double b = x + y * 2.213731f + z * -0.000115762945f;
	r = Clamp(r, 1e-8f, 1.0f);
	g = Clamp(g, 1e-8f, 1.0f);
	b = Clamp(b, 1e-8f, 1.0f);
	r = FromCurve(r, gamma);
	double green2 = FromCurve(g, gamma);
	double blue2 = FromCurve(b, gamma);
	red = ToUnit(r);
	green = ToUnit(green2);
	blue = ToUnit(blue2);
	alpha = ToUnit(a);
}

}
