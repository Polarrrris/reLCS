// Vectors
#pragma once
#include "rsl.h"
// 16 bytes, 16-byte aligned; w is copied but never set. Every copy is four float loads and stores (written-out copy
// constructor and operator=)
struct CompressedAnimVector;
class CVector;
void UncompressVector(CVector &v, const CompressedAnimVector &c); // 0x22E648, name ours
class CVector2D;
class CVector : public RslV3 {
public:
	float w;
	CVector() {}
	CVector(float a, float b, float c)
	{
		x = a;
		y = b;
		z = c;
	}
	CVector(const CVector &v)
	{
		x = v.x;
		y = v.y;
		z = v.z;
		w = v.w;
	}
	CVector(const CompressedAnimVector &c) { UncompressVector(*this, c); }
	CVector(const RslV3 &v)
	{
		x = v.x;
		y = v.y;
		z = v.z;
	}
	CVector(const RslV4 &v)
	{
		x = v.x;
		y = v.y;
		z = v.z;
		w = v.w;
	}
	CVector &operator=(const CVector &v)
	{
		x = v.x;
		y = v.y;
		z = v.z;
		w = v.w;
		return *this;
	}
	CVector &operator=(const RslV4 &v)
	{
		x = v.x;
		y = v.y;
		z = v.z;
		w = v.w;
		return *this;
	}
	float MagnitudeSqr() const { return x * x + y * y + z * z; }
	float Magnitude() const { return sqrtf(x * x + y * y + z * z); }
	float Heading() const { return Atan2(-x, y); }
	float MagnitudeSqr2D() const { return x * x + y * y; }
	float Magnitude2D() const { return sqrtf(x * x + y * y); }
	bool operator==(const CVector &right) const { return x == right.x && y == right.y && z == right.z; }
	bool operator!=(const CVector &right) const { return !(*this == right); } // CAutomobile::PreRender
	CVector2D To2D() const; // name ours
	CVector &operator+=(const CVector &v)
	{
		x += v.x;
		y += v.y;
		z += v.z;
		return *this;
	}
	CVector &operator-=(const CVector &v)
	{
		x -= v.x;
		y -= v.y;
		z -= v.z;
		return *this;
	}
	void Invert()
	{
		x = -x;
		y = -y;
		z = -z;
	} // CPedAttractorManager::IsApproachable, name ours
	CVector &operator*=(float f)
	{
		x *= f;
		y *= f;
		z *= f;
		return *this;
	}
	CVector &operator/=(float f)
	{
		float r = 1.0f / f;
		x *= r;
		y *= r;
		z *= r;
		return *this;
	}
	void Normalise()
	{
		float sqmag = MagnitudeSqr();
		if (sqmag <= 0.0f)
			x = 1.0f;
		else {
			float invsqrt = RecipSqrt(sqmag);
			x *= invsqrt;
			y *= invsqrt;
			z *= invsqrt;
		}
	}
} __attribute__((aligned(16)));
inline CVector
operator+(const CVector &a, const CVector &b)
{
	return CVector(a.x + b.x, a.y + b.y, a.z + b.z);
}
inline CVector
operator-(const CVector &a, const CVector &b)
{
	return CVector(a.x - b.x, a.y - b.y, a.z - b.z);
}
inline CVector
operator-(const CVector &a)
{
	return CVector(-a.x, -a.y, -a.z);
}
inline CVector
operator*(const CVector &a, float f)
{
	return CVector(f * a.x, f * a.y, f * a.z);
}
inline CVector
operator*(float f, const CVector &a)
{
	return CVector(f * a.x, f * a.y, f * a.z);
}
inline CVector
operator/(const CVector &a, float f)
{
	float r = 1.0f / f;
	return CVector(r * a.x, r * a.y, r * a.z);
}
inline float
DotProduct(const CVector &a, const CVector &b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline float
DistanceSqr(const CVector &a, const CVector &b)
{
	return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z);
} // name ours (CPed::PositionAnyPedOutOfCollision: no temporary vector)
inline float
DistSqr(const CVector &a, const CVector &b)
{
	CVector dist = a - b;
	return dist.MagnitudeSqr();
} // name ours; the same with the vector on the stack (CCopPed::ClearPursuit)
CVector CrossProduct(const CVector &a, const CVector &b);
inline float
Distance2D(const CVector &v, float x, float y)
{
	return sqrtf((v.x - x) * (v.x - x) + (v.y - y) * (v.y - y));
}

// 16 bytes, copied as one quadword (lq/sq). Converted to CVector through the RslV3 part
class CVuVector : public RslV3 {
public:
	float w;
	CVuVector(float a, float b, float c, float d); // not inline
	CVuVector(float a, float b, float c); // 0x2BB620, not inline
	CVuVector() {}
	CVuVector(const RslV3 &v)
	{
		x = v.x;
		y = v.y;
		z = v.z;
	}
	CVuVector(const CVector &v) { CopyQuad(this, &v); }
	CVuVector &operator=(const CVector &v)
	{
		CopyQuad(this, &v);
		return *this;
	}
	float MagnitudeSqr() const;
	CVuVector &operator*=(float f);
	void Normalise()
	{
		float scale = 1.0f / Sqrt(MagnitudeSqr());
		*this *= scale;
	}
} __attribute__((aligned(16)));

// Assembler for vector unit 0 and the accumulator of the FPU in the original
#ifndef LCS_PC
inline CVuVector &
CVuVector::operator*=(float f) // 0x26FCA0, w stays as it is
{
	__asm__ volatile("lqc2 vf01,0(%0)\n\tmfc1 $8,%1\n\tqmtc2 $8,vf02\n\tvmulx.xyz vf01,vf01,vf02x\n\tsqc2 vf01,0(%0)"
		:
		: "r"(this), "f"(f)
		: "$8");
	return *this;
}

inline float
CVuVector::MagnitudeSqr() const // 0x26FCC0
{
	float sq;
	__asm__ volatile(
		"lwc1 $f2,0(%1)\n\tlwc1 $f3,4(%1)\n\tlwc1 $f4,8(%1)\n\tmula.s $f2,$f2\n\tmadda.s $f3,$f3\n\tmadd.s %0,$f4,$f4"
		: "=f"(sq)
		: "r"(this)
		: "$f2", "$f3", "$f4");
	return sq;
}
#else
inline CVuVector &
CVuVector::operator*=(float f) // w stays as it is
{
	x *= f;
	y *= f;
	z *= f;
	return *this;
}

inline float
CVuVector::MagnitudeSqr() const
{
	return x * x + y * y + z * z;
}
#endif

//! MAYBE: name ours. A vector without a constructor: the original runs none for the elements of the arrays that have
//! this type here, but copies them like a CVector, as one quadword
struct CPlainVector {
	float x, y, z;
	CPlainVector &operator=(const CVector &v)
	{
		*(CVector *)this = v;
		return *this;
	}
} __attribute__((aligned(16)));

class CVector2D {
public:
	float x, y;
	CVector2D() {}
	CVector2D(float a, float b)
	{
		x = a;
		y = b;
	}
	CVector2D &operator=(const CVector2D &v)
	{
		x = v.x;
		y = v.y;
		return *this;
	} // ok, two float copies
	CVector2D(const CVector &v)
	{
		x = v.x;
		y = v.y;
	}
	void Set(const CVector &v)
	{
		x = v.x;
		y = v.y;
	} // name ours
	float Heading() const { return Atan2(-x, y); }
	CVector2D &operator/=(float f)
	{
		x /= f;
		y /= f;
		return *this;
	}
	float MagnitudeSqr() const { return x * x + y * y; }
	float Magnitude() const { return sqrtf(x * x + y * y); }
	CVector2D operator-(const CVector2D &b) const { return CVector2D(x - b.x, y - b.y); }
	CVector2D operator+(const CVector2D &b) const { return CVector2D(x + b.x, y + b.y); }
	CVector2D operator*(float f) const { return CVector2D(x * f, y * f); }
	CVector2D &operator-=(const CVector2D &b)
	{
		x -= b.x;
		y -= b.y;
		return *this;
	}
	void Normalise();
	CVector2D &operator*=(float f);
	CVector2D &operator+=(const CVector2D &b)
	{
		x += b.x;
		y += b.y;
		return *this;
	}
	bool operator==(const CVector2D &b) const { return x == b.x && y == b.y; }
	bool operator!=(const CVector2D &b) const { return !(*this == b); } // CPed::ProcessControl
};
CVector *RslV3TransformPoints(CVector *out, const CVector *in, int32 num, const RslMatrix *matrix); // 0x144CF0
inline CVector2D
CVector::To2D() const
{
	return CVector2D(x, y);
}
inline CVector2D
operator*(float f, const CVector2D &a)
{
	return CVector2D(f * a.x, f * a.y);
}
// The scaling is used before its definition and so stays a call (0x14c278, copy in PathFind.o)
inline void
CVector2D::Normalise()
{
	float sq = MagnitudeSqr();
	if (sq <= 0.0f)
		x = 1.0f;
	else
		*this *= RecipSqrt(sq);
}
inline CVector2D &
CVector2D::operator*=(float f)
{
	x *= f;
	y *= f;
	return *this;
}
inline float
DotProduct2D(const CVector2D &a, const CVector2D &b)
{
	return a.x * b.x + a.y * b.y;
}
inline float
CrossProduct2D(const CVector2D &a, const CVector2D &b)
{
	return a.x * b.y - a.y * b.x;
}
// three floats without the padding of CVector
class CUVector {
public:
	float x, y, z;
	CUVector &operator=(const CVector &v)
	{
		x = v.x;
		y = v.y;
		z = v.z;
		return *this;
	}
	CUVector &operator+=(const CVector &v)
	{
		x += v.x;
		y += v.y;
		z += v.z;
		return *this;
	}
	operator CVector() const { return CVector(x, y, z); }
};

class CRect {
public:
	float left; // 0x0 x min
	float bottom; // 0x4 y max
	float right; // 0x8 x max
	float top; // 0xC y min
	CRect();
	CRect(float l, float b, float r, float t);
	void ContainPoint(float x, float y)
	{
		if (x < left)
			left = x;
		if (x > right)
			right = x;
		if (y < top)
			top = y;
		if (y > bottom)
			bottom = y;
	}
	void ContainPoint(const CVector2D &v)
	{
		if (v.x < left)
			left = v.x;
		if (v.x > right)
			right = v.x;
		if (v.y < top)
			top = v.y;
		if (v.y > bottom)
			bottom = v.y;
	}
};
