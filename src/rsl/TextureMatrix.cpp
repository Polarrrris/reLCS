// cTextureMatrix (0x338088-0x338118)
#include "types.h"
#include "texturematrix.h"

cTextureMatrix::cTextureMatrix()
{
	m[0][0] = 1.0f;
	m[1][0] = 0.0f;
	m[2][0] = 0.0f;
	m[0][1] = 0.0f;
	m[1][1] = 1.0f;
	m[2][1] = 0.0f;
	m[0][2] = 0.0f;
	m[1][2] = 0.0f;
	m[2][2] = 1.0f;
}

cTextureMatrix::~cTextureMatrix() {}

void cTextureMatrix::Set(float scaleU, float offsetU, float scaleV, float offsetV)
{
	m[0][0] = scaleU;
	m[1][0] = 0.0f;
	m[2][0] = offsetU;
	m[0][1] = 0.0f;
	m[1][1] = scaleV;
	m[2][1] = offsetV;
	m[0][2] = 0.0f;
	m[1][2] = 0.0f;
	m[2][2] = 1.0f;
}
