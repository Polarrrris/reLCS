// Vector and matrix functions that stand alone in the original (addresses at the functions)
#include "matrix.h"
#include "rsl.h"

CQuaternion::CQuaternion(float x_, float y_, float z_, float w_)	// 0x1415B0
{
	w = w_;
	x = x_;
	y = y_;
	z = z_;
}

void
CMatrix::SetTranslateOnly(float x, float y, float z)	// 0x104568
{
	px = x;
	py = y;
	pz = z;
}

// The originals of the next four use the vector unit (0x26FCA0, 0x2E7F98, 0x2E8008) or the accumulator of the FPU (0x26FCC0)
CVuVector &
CVuVector::operator*=(float f)	// w stays as it is
{
	x *= f;
	y *= f;
	z *= f;
	return *this;
}

float
CVuVector::MagnitudeSqr() const
{
	return x * x + y * y + z * z;
}

// out: n vectors of 16 bytes. The original stores in w what an earlier vector program has left in the register; here it is not touched
static inline void
TransformPoint(CVuVector *out, const CMatrix &mat, const RslV3 *in)
{
	float x = in->x, y = in->y, z = in->z;
	out->x = mat.rx * x + mat.fx * y + mat.ux * z + mat.px;
	out->y = mat.ry * x + mat.fy * y + mat.uy * z + mat.py;
	out->z = mat.rz * x + mat.fz * y + mat.uz * z + mat.pz;
}

void
TransformPoints(CVuVector *out, int32 n, const CMatrix &mat, const RslV3 *in, int32 stride)
{
	do{
		TransformPoint(out++, mat, in);
		in = (const RslV3*)((const uint8*)in + stride);
	}while(--n != 0);
}

void
TransformPoints(CVuVector *out, int32 n, const CMatrix &mat, const CVector *in, int32 stride)
{
	do{
		TransformPoint(out++, mat, (const RslV3*)in);
		in = (const CVector*)((const uint8*)in + stride);
	}while(--n != 0);
}

void
ScaleV4(RslV4 *v, float f)	// 0x2BB658
{
	v->x *= f;
	v->y *= f;
	v->z *= f;
	v->w *= f;
}

CVector
CrossProduct(const CVector &a, const CVector &b)	// 0x2D7F40
{
	CVector r;
	r.x = a.y * b.z - a.z * b.y;
	r.y = -a.x * b.z + a.z * b.x;
	r.z = a.x * b.y - a.y * b.x;
	return r;
}

CVector
Multiply3x3(const CMatrix &m, const CVector &v)	// 0x2D7FB0
{
	CVector r;
	r.x = m.rx * v.x + m.fx * v.y + m.ux * v.z;
	r.y = m.ry * v.x + m.fy * v.y + m.uy * v.z;
	r.z = m.rz * v.x + m.fz * v.y + m.uz * v.z;
	return r;
}

CVector
Multiply3x3(const CVector &v, const CMatrix &m)	// 0x2D8050
{
	CVector r;
	r.x = m.rx * v.x + m.ry * v.y + m.rz * v.z;
	r.y = m.fx * v.x + m.fy * v.y + m.fz * v.z;
	r.z = m.ux * v.x + m.uy * v.y + m.uz * v.z;
	return r;
}

CVector
operator*(const CMatrix &m, const CVector &v)	// 0x2D80F0
{
	CVector r;
	r.x = m.rx * v.x + m.fx * v.y + m.ux * v.z + m.px;
	r.y = m.ry * v.x + m.fy * v.y + m.uy * v.z + m.py;
	r.z = m.rz * v.x + m.fz * v.y + m.uz * v.z + m.pz;
	return r;
}

RslMatrix *
RslMatrixInvert(RslMatrix *dst, const RslMatrix *src)	// 0x32FA90
{
	Invert(*(const CMatrix*)src, *(CMatrix*)dst);
	return dst;
}
