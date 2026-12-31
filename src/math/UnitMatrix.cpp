// Two constants behind Occlusion.cpp in the original, a file without functions. File name ours
#include "types.h"

//! GUESS: a matrix of zeros and the unit matrix, their type is ours; nothing reads them, only the constructors are left
struct sUnkRow2 {
	float w, x, y;
	sUnkRow2(float a, float b)
	{
		x = a;
		y = b;
	}
};
struct sUnkRow3 {
	float x, y, z;
	sUnkRow3(float a, float b, float c)
	{
		x = a;
		y = b;
		z = c;
	}
};
struct sUnkMatrix3 {
	int32 unk_0;
	sUnkRow2 a, b;
	sUnkRow3 c;
	sUnkMatrix3(const sUnkRow2 &r0, const sUnkRow2 &r1, const sUnkRow3 &r2) : a(r0), b(r1), c(r2) {}
};
sUnkMatrix3 gUnk712450(sUnkRow2(0.0f, 0.0f), sUnkRow2(0.0f, 0.0f), sUnkRow3(0.0f, 0.0f, 0.0f));
sUnkMatrix3 gUnk712478(sUnkRow2(1.0f, 0.0f), sUnkRow2(0.0f, 1.0f), sUnkRow3(0.0f, 0.0f, 1.0f));
