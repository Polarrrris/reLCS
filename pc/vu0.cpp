// pc/vu0.cpp: the two collision programs of VU0 in plain C++ (PC only), read from the micro code of the original
// (0x386600, 8 bytes per step). Same steps in the same order, so that every value has its counterpart. Differences: see
// game/vu0.h
#include "vu0.h"

CVu0Result gVu0Result;
uint8 gScratchPad[0x4000] __attribute__((aligned(16)));

static inline RslV3
Sub(const RslV3 &a, const RslV3 &b)
{
	RslV3 r = { a.x - b.x, a.y - b.y, a.z - b.z };
	return r;
}
static inline RslV3
Scale(const RslV3 &a, float f)
{
	RslV3 r = { a.x * f, a.y * f, a.z * f };
	return r;
}
static inline float
Dot(const RslV3 &a, const RslV3 &b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z;
}
static inline RslV3
Cross(const RslV3 &a, const RslV3 &b)
{
	RslV3 r = { a.y * b.z - b.y * a.z, a.z * b.x - b.z * a.x, a.x * b.y - b.x * a.y };
	return r;
} // opmula, opmsub
static inline void
Set(CVuVector &out, const RslV3 &v)
{
	out.x = v.x;
	out.y = v.y;
	out.z = v.z;
	out.w = 0.0f;
}

// 0x68: the line p0 p1 against a triangle. Hit: point, normal of the plane, dist 0..1 along the line. No hit: only hit
// = 0 has a meaning (in the original too)
void
Vu0LineToTriangle(const CVuVector &p0, const CVuVector &p1, const CVuVector &v0, const CVuVector &v1,
	const CVuVector &v2, const CVuVector &plane)
{
	gVu0Result.hit = 0;
	float d0 = Dot(plane, p0), d1 = Dot(plane, p1);
	// both ends on the same side
	if (__builtin_signbit(plane.w - d0) == __builtin_signbit(plane.w - d1))
		return;
	float t = VuDiv(plane.w - d0, d1 - d0);
	RslV3 dir = Sub(p1, p0);
	RslV3 p = { p0.x + dir.x * t, p0.y + dir.y * t, p0.z + dir.z * t };
	// the point has to lie on the same side of all three edges, seen along the axes where the normal is large
	int32 axes = VuAxes(plane, 0.5f);
	int32 s0 = VuSigns(Cross(Sub(p, v0), Sub(v1, v0))) & axes;
	int32 s1 = VuSigns(Cross(Sub(p, v1), Sub(v2, v1))) & axes;
	int32 s2 = VuSigns(Cross(Sub(p, v2), Sub(v0, v2))) & axes;
	if (s1 != s0 || s2 != s0)
		return;
	Set(gVu0Result.point, p);
	Set(gVu0Result.normal, plane);
	gVu0Result.dist = t;
	gVu0Result.hit = 1;
}

// 0x228: the point of the edge a, a + d that is nearest to c, and its squared distance
static float
NearestPointOnEdge(RslV3 &out, const RslV3 &c, const RslV3 &a, const RslV3 &d)
{
	RslV3 ac = Sub(c, a);
	float dot = Dot(ac, d);
	if (__builtin_signbit(dot)) {
		out = a;
		return Dot(ac, ac);
	}
	float t = VuDiv(dot, Dot(d, d));
	if (t > 1.0f) {
		out.x = a.x + d.x;
		out.y = a.y + d.y;
		out.z = a.z + d.z;
	} else {
		out.x = a.x + d.x * t;
		out.y = a.y + d.y * t;
		out.z = a.z + d.z * t;
	}
	RslV3 e = Sub(out, c);
	return Dot(e, e);
}

// 0x3A0: a sphere (radius in w) against a triangle. Hit: nearest point of the triangle, direction from there to the
// centre, distance
void
Vu0SphereToTriangle(
	const CVuVector &sphere, const CVuVector &v0, const CVuVector &v1, const CVuVector &v2, const CVuVector &plane)
{
	gVu0Result.hit = 0;
	float s = Dot(sphere, plane) - plane.w;
	if (!(sphere.w > Abs(s) || sphere.w < -Abs(s))) // the clip test looks at both sides; a radius is never negative
		return;
	RslV3 p = { sphere.x - plane.x * s, sphere.y - plane.y * s, sphere.z - plane.z * s };
	RslV3 e0 = Sub(v1, v0), e1 = Sub(v2, v1), e2 = Sub(v0, v2);
	int32 axes = VuAxes(plane, 0.1f);
	int32 signs = VuSigns(plane) & axes;
	bool in0 = (VuSigns(Cross(Sub(p, v0), e0)) & axes) == signs;
	bool in1 = (VuSigns(Cross(Sub(p, v1), e1)) & axes) == signs;
	bool in2 = (VuSigns(Cross(Sub(p, v2), e2)) & axes) == signs;
	int32 inside = in0 + in1 + in2;
	RslV3 nearest;
	if (inside == 3) {
		RslV3 dir = Sub(sphere, p);
		Set(gVu0Result.point, p);
		Set(gVu0Result.normal, Scale(dir, VuDiv(1.0f, Sqrt(Dot(dir, dir)))));
		gVu0Result.dist = Abs(s);
		gVu0Result.hit = 1;
		return;
	}
	float distSqr;
	if (inside == 2) {
		if (!in0)
			distSqr = NearestPointOnEdge(nearest, sphere, v0, e0);
		else if (!in1)
			distSqr = NearestPointOnEdge(nearest, sphere, v1, e1);
		else
			distSqr = NearestPointOnEdge(nearest, sphere, v2, e2);
	} else {
		// only inside of one edge: the corner opposite of it. Inside of none cannot happen except by rounding; the
		// original then takes a register that was not set
		nearest = in2 ? v1 : in1 ? v0 : v2;
		RslV3 d = Sub(nearest, sphere);
		distSqr = Dot(d, d);
	}
	if (!(sphere.w * sphere.w > distSqr))
		return;
	float dist = Sqrt(distSqr);
	Set(gVu0Result.point, nearest);
	Set(gVu0Result.normal, Scale(Sub(sphere, nearest), VuDiv(1.0f, dist)));
	gVu0Result.dist = dist;
	gVu0Result.hit = 1;
}
