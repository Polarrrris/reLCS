// Vectors and matrices of the display library. The originals are VU0 code; the files Vu*.cpp have plain C++ that
// computes the same. tNoise, Transform and the operators in Noise.cpp are the same functions
#pragma once
#include "vector.h"
#include "rsl.h"
class CMatrix;

class cVuMatrix {
public: // name ours; v' = right * x + up * y + at * z + pos * w
	CVuVector right, up, at, pos;
	cVuMatrix();  // 0x272058, empty
	cVuMatrix &operator=(const cVuMatrix &src); // 0x192B00 (returns src)
	void SetIdentity(); // 0x272060
	void SetRow(int32 row, float x, float y, float z, float w); // 0x2720B0, row 1 to 4
	void SetTranslate(const CVector &pos); // 0x272158
	void SetViewport(
		float nearZ, float farZ, const struct sDisplayRect *rect, float offsetX, float offsetY); // 0x2721B8
	void SetProjection(float nearZ, float farZ, float width, float height); // 0x272278
};
cVuMatrix operator*(const cVuMatrix &a, const cVuMatrix &b); // 0x192B28, b is applied first
CVuVector operator*(const cVuMatrix &m, const CVuVector &v); // 0x192BA0
CVuVector operator+(const CVuVector &a, const CVuVector &b); // 0x2BABF0
CVuVector operator*(float f, const CVuVector &v); // 0x2BAD98
#ifdef LCS_PC
CVuVector operator*(const CVuVector &v, float f) = delete; // else the one of CVector is taken, without w
#endif
float DotProduct4(const CVuVector &a, const CVuVector &b); // 0x2BAC38
void Normalise3(CVuVector &v); // 0x2BACA8, w = 0

struct cIntVector {
	uint32 x, y, z, w;
} __attribute__((aligned(16)));
void VectorToFixed4(void *v); // 0x2BAD54, in place: float to integers with 4 bits behind the point
void VectorToInt(void *v); // 0x2BAD1C
void IntToVector(void *v); // 0x2BAD38
uint32 GetClipFlags(const CVuVector &v); // 0x2BAD70: bit 0 x > w, 1 x < -w, 2 y > w, 3 y < -w, 4 z > w, 5 z < -w

class cVuPlane {
public: // name ours; in the space of the camera
	float x, y, z, d;
	cVuPlane(); // 0x183858, empty
	void Set(const CVuVector &normal, const CVuVector &point); // 0x183868
	float Distance(const CVuVector &v) const
	{
		return v.x * x + v.y * y + v.w * z + d;
	} // v after the projection: its w is the depth
} __attribute__((aligned(16)));
CVuVector Min(const CVuVector &a, const CVuVector &b); // 0x2BADB4, 0x2BADC8: by component, name ours
CVuVector Max(const CVuVector &a, const CVuVector &b);
