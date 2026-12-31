// Work of VU0, the vector unit of the PS2: small macro mode functions and the calls of the collision micro programs.
// PS2: the assembler code of the original. PC: plain C++ with the same results per component, read from the micro code
// (0x386600, programs 0x20, 0x68, 0x3A0). Rounding: VU0 cuts off (no rounding to nearest), its adder keeps one guard
// bit, there is no infinity (1/0 is the largest number) and numbers below 1.2e-38 are 0. The PC versions differ from
// that in the last bits, so a hit exactly on an edge can go the other way.
#pragma once
#include "collision.h"

#ifndef LCS_PC
inline void
LineToTriangleCollision(const CVuVector &p0, const CVuVector &p1, const CVuVector &v0, const CVuVector &v1,
	const CVuVector &v2, const CVuVector &plane)
{
	__asm__ volatile(
		"lqc2 vf12,0(%0)\n\tlqc2 vf13,0(%1)\n\tlqc2 vf14,0(%2)\n\tlqc2 vf15,0(%3)\n\tlqc2 vf16,0(%4)\n\tlqc2 vf17,0(%5)\n\tvcallms 0x68"
		:
		: "r"(&p0), "r"(&p1), "r"(&v0), "r"(&v1), "r"(&v2), "r"(&plane));
}
inline void
LineToTriangleCollisionCompressed(const CVuVector &p0, const CVuVector &p1, const VuTriangleData &tri)
{
	__asm__ volatile(
		"lqc2 vf12,0(%0)\n\tlqc2 vf13,0(%1)\n\tlqc2 vf14,0(%2)\n\tlqc2 vf15,16(%2)\n\tlqc2 vf16,32(%2)\n\tlqc2 vf17,48(%2)\n\tvcallms 0x20"
		:
		: "r"(&p0), "r"(&p1), "r"(&tri));
}
inline void
SphereToTriangleCollisionCompressed(const CVuVector &sphere, const VuTriangleData &tri)
{
	__asm__ volatile(
		"lqc2 vf12,0(%0)\n\tlqc2 vf14,0(%1)\n\tlqc2 vf15,16(%1)\n\tlqc2 vf16,32(%1)\n\tlqc2 vf17,48(%1)\n\tvcallms 0x3A0"
		:
		: "r"(&sphere), "r"(&tri));
}
// cfc2.i waits until VU0 has finished
inline int32
GetVUresult()
{
	int32 ret;
	__asm__ volatile("cfc2.i %0,vi01" : "=r"(ret));
	return ret;
}
inline int32
GetVUresult(CVuVector &point, CVuVector &normal, float &dist)
{
	int32 ret;
	__asm__ volatile("cfc2.i %0,vi01\n\tsqc2 vf01,(%1)\n\tsqc2 vf02,(%2)\n\tqmfc2 $12,vf03\n\tsw $12,(%3)"
		: "=&r"(ret)
		: "r"(&point), "r"(&normal), "r"(&dist)
		: "$12");
	return ret;
}

// ---- both of these work in place: VU0 macro mode, result written from vf06
inline void
TransformPoint(CVuVector &out, const CMatrix &mat, const RslV3 &in)
{
	__asm__ volatile(
		"ldr $8,0(%2)\n\tldl $8,7(%2)\n\tlw $9,8(%2)\n\tpcpyld $10,$9,$8\n\tqmtc2 $10,vf01\n\tlqc2 vf02,0(%1)\n\tlqc2 vf03,16(%1)\n\tlqc2 vf04,32(%1)\n\tlqc2 vf05,48(%1)\n\t"
		"vmulax.xyz ACC,vf02,vf01x\n\tvmadday.xyz ACC,vf03,vf01y\n\tvmaddaz.xyz ACC,vf04,vf01z\n\tvmaddw.xyz vf06,vf05,vf00w\n\tsqc2 vf06,0(%0)"
		:
		: "r"(&out), "r"(&mat), "r"(&in)
		: "$8", "$9", "$10");
}
inline void
TransformPoint(CVector &out, const CMatrix &mat, const CVector &in)
{
	__asm__ volatile(
		"lqc2 vf01,0(%2)\n\tlqc2 vf02,0(%1)\n\tlqc2 vf03,16(%1)\n\tlqc2 vf04,32(%1)\n\tlqc2 vf05,48(%1)\n\t"
		"vmulax.xyz ACC,vf02,vf01x\n\tvmadday.xyz ACC,vf03,vf01y\n\tvmaddaz.xyz ACC,vf04,vf01z\n\tvmaddw.xyz vf06,vf05,vf00w\n\tsqc2 vf06,0(%0)"
		:
		: "r"(&out), "r"(&mat), "r"(&in));
}
inline void
RotateVector(CVector &out, const CMatrix &mat, const CVector &in)
{
	__asm__ volatile(
		"lqc2 vf01,0(%2)\n\tlqc2 vf02,0(%1)\n\tlqc2 vf03,16(%1)\n\tlqc2 vf04,32(%1)\n\t"
		"vmulax.xyz ACC,vf02,vf01x\n\tvmadday.xyz ACC,vf03,vf01y\n\tvmaddz.xyz vf06,vf04,vf01z\n\tsqc2 vf06,0(%0)"
		:
		: "r"(&out), "r"(&mat), "r"(&in));
}
// with a break instruction in front, only in CCamera::IsSphereVisible
inline void
TransformPointBreak(CVector &out, const CMatrix &m, const CVector &in)
{
	__asm__ volatile(
		"break\n\tldr $8,0(%2)\n\tldl $8,7(%2)\n\tlw $9,8(%2)\n\tpcpyld $10,$9,$8\n\tqmtc2 $10,vf01\n\tlqc2 vf02,0(%1)\n\tlqc2 vf03,16(%1)\n\tlqc2 vf04,32(%1)\n\tlqc2 vf05,48(%1)\n\t"
		"vmulax.xyz ACC,vf02,vf01x\n\tvmadday.xyz ACC,vf03,vf01y\n\tvmaddaz.xyz ACC,vf04,vf01z\n\tvmaddw.xyz vf06,vf05,vf00w\n\tsqc2 vf06,0(%0)"
		:
		: "r"(&out), "r"(&m), "r"(&in)
		: "$8", "$9", "$10");
}

#else

inline float
VuDiv(float a, float b)
{
	if (b == 0.0f)
		return __builtin_signbit(a) != __builtin_signbit(b) ? -3.40282347e+38f : 3.40282347e+38f;
	return a / b;
}

// what the micro program leaves in vi01, vf01, vf02, vf03x
struct CVu0Result {
	int32 hit;
	CVuVector point, normal;
	float dist;
};
extern CVu0Result gVu0Result; // pc/vu0.cpp

// signs of the components that are looked at: the axes along which the normal is larger than limit. Bits 7, 6, 5 as in
// the MAC flags
inline int32
VuSigns(const RslV3 &v)
{
	return (__builtin_signbit(v.x) ? 0x80 : 0) | (__builtin_signbit(v.y) ? 0x40 : 0) |
		(__builtin_signbit(v.z) ? 0x20 : 0);
}
inline int32
VuAxes(const RslV3 &n, float limit)
{
	return (Abs(n.x) > limit ? 0x80 : 0) | (Abs(n.y) > limit ? 0x40 : 0) | (Abs(n.z) > limit ? 0x20 : 0);
}
void Vu0LineToTriangle(const CVuVector &p0, const CVuVector &p1, const CVuVector &v0, const CVuVector &v1,
	const CVuVector &v2, const CVuVector &plane);
void Vu0SphereToTriangle(
	const CVuVector &sphere, const CVuVector &v0, const CVuVector &v1, const CVuVector &v2, const CVuVector &plane);
// itof0, muli. The normal is scaled with 0.00024414, not with exactly 1/4096
inline CVuVector
VuScale(const uint128 &q, float xyz, float w)
{
	CVuVector v;
	v.x = (int32)q.w[0] * xyz;
	v.y = (int32)q.w[1] * xyz;
	v.z = (int32)q.w[2] * xyz;
	v.w = (int32)q.w[3] * w;
	return v;
}
inline void
LineToTriangleCollision(const CVuVector &p0, const CVuVector &p1, const CVuVector &v0, const CVuVector &v1,
	const CVuVector &v2, const CVuVector &plane)
{
	Vu0LineToTriangle(p0, p1, v0, v1, v2, plane);
}
inline void
LineToTriangleCollisionCompressed(const CVuVector &p0, const CVuVector &p1, const VuTriangleData &tri)
{
	Vu0LineToTriangle(p0, p1, VuScale(tri.v0, 1.0f / 128, 1.0f / 128), VuScale(tri.v1, 1.0f / 128, 1.0f / 128),
		VuScale(tri.v2, 1.0f / 128, 1.0f / 128), VuScale(tri.plane, 0.00024414f, 1.0f / 128));
}
inline void
SphereToTriangleCollisionCompressed(const CVuVector &sphere, const VuTriangleData &tri)
{
	Vu0SphereToTriangle(sphere, VuScale(tri.v0, 1.0f / 128, 1.0f / 128), VuScale(tri.v1, 1.0f / 128, 1.0f / 128),
		VuScale(tri.v2, 1.0f / 128, 1.0f / 128), VuScale(tri.plane, 0.00024414f, 1.0f / 128));
}
inline int32
GetVUresult()
{
	return gVu0Result.hit;
}
inline int32
GetVUresult(CVuVector &point, CVuVector &normal, float &dist)
{
	point = gVu0Result.point;
	normal = gVu0Result.normal;
	dist = gVu0Result.dist;
	return gVu0Result.hit;
}

// the matrix may not be out, but in and out may be the same. w: the original stores what is left in the register, here
// it stays
inline void
VuTransform(RslV3 &out, const CMatrix &m, const RslV3 &in, float w)
{
	float x = in.x, y = in.y, z = in.z;
	out.x = m.f[0][0] * x + m.f[1][0] * y + m.f[2][0] * z + m.f[3][0] * w;
	out.y = m.f[0][1] * x + m.f[1][1] * y + m.f[2][1] * z + m.f[3][1] * w;
	out.z = m.f[0][2] * x + m.f[1][2] * y + m.f[2][2] * z + m.f[3][2] * w;
}
inline void
TransformPoint(CVuVector &out, const CMatrix &mat, const RslV3 &in)
{
	VuTransform(out, mat, in, 1.0f);
}
inline void
TransformPoint(CVector &out, const CMatrix &mat, const CVector &in)
{
	VuTransform(out, mat, in, 1.0f);
}
inline void
RotateVector(CVector &out, const CMatrix &mat, const CVector &in)
{
	float x = in.x, y = in.y, z = in.z;
	out.x = mat.f[0][0] * x + mat.f[1][0] * y + mat.f[2][0] * z;
	out.y = mat.f[0][1] * x + mat.f[1][1] * y + mat.f[2][1] * z;
	out.z = mat.f[0][2] * x + mat.f[1][2] * y + mat.f[2][2] * z;
}
inline void
TransformPointBreak(CVector &out, const CMatrix &m, const CVector &in)
{
	VuTransform(out, m, in, 1.0f);
} // the break is left out
#endif
