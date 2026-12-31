// cVuMatrix (0x272058). Names ours
#include "vumath.h"
#include "display.h"

struct CQuad {
	uint128 q;
};

cVuMatrix::cVuMatrix() {}

void
cVuMatrix::SetIdentity()
{
	float *p = (float *)this;
	for (int32 i = 15; i >= 0; i--)
		*p++ = 0.0f;
	right.x = 1.0f;
	up.y = 1.0f;
	at.z = 1.0f;
	pos.w = 1.0f;
}

void
cVuMatrix::SetRow(int32 row, float x, float y, float z, float w)
{
	switch (row) {
	case 1:
		right.x = x;
		up.x = y;
		at.x = z;
		pos.x = w;
		break;
	case 2:
		right.y = x;
		up.y = y;
		at.y = z;
		pos.y = w;
		break;
	case 3:
		right.z = x;
		up.z = y;
		at.z = z;
		pos.z = w;
		break;
	case 4:
		right.w = x;
		up.w = y;
		at.w = z;
		pos.w = w;
		break;
	}
}

void
cVuMatrix::SetTranslate(const CVector &v)
{
	SetIdentity();
	*(CQuad *)&pos = *(const CQuad *)&v;
	pos.w = 1.0f;
}

void
cVuMatrix::SetViewport(float nearZ, float farZ, const sDisplayRect *rect, float offsetX, float offsetY)
{
	float w = rect->w * 0.5f;
	float x = w + offsetX + rect->x;
	float h = rect->h * -0.5f;
	float y = rect->h * 0.5f + offsetY + rect->y;
	float depth = (farZ - nearZ) * 0.5f;
	float z = (nearZ + farZ) * 0.5f;
	SetIdentity();
	right.x = w;
	pos.x = x;
	up.y = h;
	pos.y = y;
	at.z = depth;
	pos.z = z;
}

void
cVuMatrix::SetProjection(float nearZ, float farZ, float width, float height)
{
	SetIdentity();
	right.x = 1.0f / width;
	up.y = height / width;
	at.z = -(farZ + nearZ) / (nearZ - farZ);
	at.w = 1.0f;
	pos.z = 2.0f * farZ * nearZ / (nearZ - farZ);
	pos.w = 0.0f;
}
