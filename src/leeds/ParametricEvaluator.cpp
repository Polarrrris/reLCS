// base::cParametricEvaluator (0x1d1388): curves for animated values
#include "types.h"

float floorf(float);
float sinf(float);
float cosf(float);
float tanf(float);
float powf(float, float);

namespace base {

enum eParametricFunction { // names ours; x is the parameter, "fraction" means of the part behind the decimal point
	PARAM_SIN,
	PARAM_COS,
	PARAM_TAN, // one period for each whole number
	PARAM_TRIANGLE, // -1 .. 0 .. -1 (as the code is written; the first half is 2x-1, the second 1-2x)
	PARAM_SQUARE, // 1, -1
	PARAM_SAW,
	PARAM_SAW_INVERSE, // 0..1, 1..0
	PARAM_SMOOTH_NOISE,
	PARAM_ZERO,
	PARAM_LINEAR,
	PARAM_RANDOM, // -1..1
	PARAM_NOISE,
	PARAM_SMOOTHSTEP,
	PARAM_SQUARED,
	PARAM_CUBED,
	PARAM_SQRT,
	PARAM_CBRT // of the fraction
};

class cParametricEvaluator {
public: // member names ours
	float m_value; // 0x0
	float m_base; // 0x4
	float m_amplitude; // 0x8
	float m_phase; // 0xC
	float m_frequency; // 0x10
	uint32 m_function; // 0x14
	int32 unk_18;
	float UpdateValue(float x);
};

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
inline float
Noise(int32 n) // the well known integer noise
{
	int32 m = (n << 13) ^ n;
	return 1.0f - ((m * (m * m * 15731 + 789221) + 1376312589) & 0x7FFFFFFF) * 9.313226e-10f;
}
inline float
SmoothStep(float a, float b, float x)
{
	if (x < a)
		return 0.0f;
	if (x >= b)
		return 1.0f;
	x = (x - a) / (b - a);
	return x * x * (3.0f - (x + x));
}
inline float
Lerp(float a, float b, float t)
{
	return a + (b - a) * t;
}
//! MAYBE: a helper of ours, whether the original had one is not known
inline float
SmoothNoise(float x)
{
	int32 n = x;
	float t = x - floorf(x);
	return Lerp(Noise(n), Noise(n + 1), SmoothStep(0.0f, 1.0f, t));
}

float
cParametricEvaluator::UpdateValue(float x)
{
	float y;

	x = (x + m_phase) * m_frequency;
	switch (m_function) {
	case PARAM_SIN:
		x -= floorf(x);
		y = sinf(x * 6.2831855f);
		break;
	case PARAM_COS:
		x -= floorf(x);
		y = cosf(x * 6.2831855f);
		break;
	case PARAM_TAN:
		x -= floorf(x);
		y = tanf(x * 6.2831855f);
		break;
	case PARAM_TRIANGLE:
		x -= floorf(x);
		if (x < 0.5f)
			y = x * 2.0f - 1.0f;
		else
			y = x * -2.0f + 1.0f;
		break;
	case PARAM_SQUARE:
		x -= floorf(x);
		y = x < 0.5f ? 1.0f : -1.0f;
		break;
	case PARAM_SAW: y = x - floorf(x); break;
	case PARAM_SAW_INVERSE:
		x -= floorf(x);
		y = 1.0f - x;
		break;
	case PARAM_SMOOTH_NOISE: y = SmoothNoise(x * 10000.0f); break;
	case PARAM_NOISE: y = Noise(x * 10000.0f); break;
	case PARAM_LINEAR: y = x; break;
	case PARAM_RANDOM: y = RandomReal() * 2.0f + -1.0f; break;
	case PARAM_SMOOTHSTEP:
		x -= floorf(x);
		y = SmoothStep(0.0f, 1.0f, x);
		break;
	case PARAM_CBRT:
		x -= floorf(x);
		y = powf(x, 0.33333334f);
		break;
	case PARAM_SQRT:
		x -= floorf(x);
		y = sqrtf(x);
		break;
	case PARAM_SQUARED: y = x * x; break;
	case PARAM_CUBED: y = x * x * x; break;
	default: y = 0.0f; break;
	}
	m_value = y * m_amplitude + m_base;
	return m_value;
}

}
