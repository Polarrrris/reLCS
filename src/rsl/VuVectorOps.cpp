// CVuVector: operators and products (0x2BABF0). Names ours
#include "vufunction.h"

#ifndef LCS_PC
VU_FUNCTION(__pl__FRC9CVuVectorT0,
	"lqc2 vf01,0($5)\n"
	"lqc2 vf02,0($6)\n"
	"vadd.xyzw vf03,vf02,vf01\n"
	"nop\n"
	"nop\n"
	"nop\n"
	"sqc2 vf03,0($4)\n"
	"jr $31\n"
	"nop\n")

VU_FUNCTION(__mi__FRC9CVuVectorT0,
	"lqc2 vf01,0($5)\n"
	"lqc2 vf02,0($6)\n"
	"vsub.xyzw vf03,vf01,vf02\n"
	"nop\n"
	"nop\n"
	"nop\n"
	"sqc2 vf03,0($4)\n"
	"jr $31\n"
	"nop\n")

VU_FUNCTION(DotProduct4__FRC9CVuVectorT0,
	"vaddw.x vf04,vf00,vf00w\n"
	"lqc2 vf01,0($4)\n"
	"lqc2 vf02,0($5)\n"
	"vmul.xyzw vf03,vf02,vf01\n"
	"vmulax.x ACC,vf04,vf03x\n"
	"vmadday.x ACC,vf04,vf03y\n"
	"vmaddaz.x ACC,vf04,vf03z\n"
	"vmaddw.x vf02,vf04,vf03w\n"
	"nop\n"
	"nop\n"
	"nop\n"
	"qmfc2 $2,vf02\n"
	"nop\n"
	"mtc1 $2,$f0\n"
	"jr $31\n"
	"nop\n")

VU_FUNCTION(CrossProduct3__FRC9CVuVectorT0, // w = 0
	"lqc2 vf01,0($5)\n"
	"lqc2 vf02,0($6)\n"
	"vopmula.xyz ACC,vf01,vf02\n"
	"vopmsub.xyz vf03,vf02,vf01\n"
	"nop\n"
	"nop\n"
	"nop\n"
	"nop\n"
	"sqc2 vf03,0($4)\n"
	"jr $31\n"
	"sw $0,12($4)\n")

VU_FUNCTION(Normalise3__FR9CVuVector, // w = 0
	"lqc2 vf01,0($4)\n"
	"vmul.xyz vf02,vf01,vf01\n"
	"vmulax.w ACC,vf00,vf02x\n"
	"vmadday.w ACC,vf00,vf02y\n"
	"vmaddz.w vf02,vf00,vf02z\n"
	"vrsqrt Q,vf00w,vf02w\n"
	"vwaitq\n"
	"vmulq.xyzw vf01,vf01,Q\n"
	"sqc2 vf01,0($4)\n"
	"jr $31\n"
	"sw $0,12($4)\n")

VU_FUNCTION(NormaliseAndGetMagnitude3__FR9CVuVector, // w = 0
	"lqc2 vf01,0($4)\n"
	"vmul.xyz vf02,vf01,vf01\n"
	"vmulax.w ACC,vf00,vf02x\n"
	"vmadday.w ACC,vf00,vf02y\n"
	"vmaddz.w vf02,vf00,vf02z\n"
	"vrsqrt Q,vf00w,vf02w\n"
	"vwaitq\n"
	"vmulq.xyzw vf03,vf01,Q\n"
	"vsqrt Q,vf02w\n"
	"vwaitq\n"
	"vaddq.x vf02,vf00,Q\n"
	"nop\n"
	"qmfc2 $2,vf02\n"
	"nop\n"
	"mtc1 $2,$f0\n"
	"sqc2 vf03,0($4)\n"
	"jr $31\n"
	"sw $0,12($4)\n")

VU_FUNCTION(VectorToInt__FPv,
	"lqc2 vf01,0($4)\n"
	"vftoi0.xyzw vf01,vf01\n"
	"vnop\n"
	"vnop\n"
	"vnop\n"
	"jr $31\n"
	"sqc2 vf01,0($4)\n")

VU_FUNCTION(IntToVector__FPv,
	"lqc2 vf01,0($4)\n"
	"vitof0.xyzw vf01,vf01\n"
	"vnop\n"
	"vnop\n"
	"vnop\n"
	"jr $31\n"
	"sqc2 vf01,0($4)\n")

VU_FUNCTION(VectorToFixed4__FPv,
	"lqc2 vf01,0($4)\n"
	"vftoi4.xyzw vf01,vf01\n"
	"vnop\n"
	"vnop\n"
	"vnop\n"
	"jr $31\n"
	"sqc2 vf01,0($4)\n")

VU_FUNCTION(GetClipFlags__FRC9CVuVector,
	"ctc2 $0,vi18\n"
	"lqc2 vf01,0($4)\n"
	"vclipw.xyz vf01,vf01w\n"
	"vnop\n"
	"vnop\n"
	"vnop\n"
	"vnop\n"
	"cfc2 $2,vi18\n"
	"jr $31\n"
	"nop\n")

VU_FUNCTION(__ml__FfRC9CVuVector,
	"mfc1 $2,$f12\n"
	"lqc2 vf01,0($5)\n"
	"qmtc2 $2,vf02\n"
	"vmulx.xyzw vf01,vf01,vf02x\n"
	"sqc2 vf01,0($4)\n"
	"jr $31\n"
	"nop\n")

VU_FUNCTION(Min__FRC9CVuVectorT0,
	"lqc2 vf01,0($5)\n"
	"lqc2 vf02,0($6)\n"
	"vmini.xyzw vf03,vf02,vf01\n"
	"jr $31\n"
	"sqc2 vf03,0($4)\n")

VU_FUNCTION(Max__FRC9CVuVectorT0,
	"lqc2 vf01,0($5)\n"
	"lqc2 vf02,0($6)\n"
	"vmax.xyzw vf03,vf02,vf01\n"
	"jr $31\n"
	"sqc2 vf03,0($4)\n")

#else

CVuVector
operator+(const CVuVector &a, const CVuVector &b)
{
	CVuVector r;
	r.x = a.x + b.x;
	r.y = a.y + b.y;
	r.z = a.z + b.z;
	r.w = a.w + b.w;
	return r;
}

CVuVector
operator-(const CVuVector &a, const CVuVector &b) // 0x2BAC14
{
	CVuVector r;
	r.x = a.x - b.x;
	r.y = a.y - b.y;
	r.z = a.z - b.z;
	r.w = a.w - b.w;
	return r;
}

float
DotProduct4(const CVuVector &a, const CVuVector &b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

CVuVector
CrossProduct3(const CVuVector &a, const CVuVector &b) // 0x2BAC78
{
	CVuVector r;
	r.x = a.y * b.z - a.z * b.y;
	r.y = a.z * b.x - a.x * b.z;
	r.z = a.x * b.y - a.y * b.x;
	r.w = 0.0f;
	return r;
}

void
Normalise3(CVuVector &v)
{
	float f = 1.0f / Sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
	PC_ONLY(f = MinOp(f, 3.40282347e+38f);) // 1/0 is the largest number on the PS2, so a vector of zeros stays one
											// (cLightState::cLightState)
	v.x *= f;
	v.y *= f;
	v.z *= f;
	v.w = 0.0f;
}

float
NormaliseAndGetMagnitude3(CVuVector &v) // 0x2BACD4
{
	float magnitude = Sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
	float f = 1.0f / magnitude;
	v.x *= f;
	v.y *= f;
	v.z *= f;
	v.w = 0.0f;
	return magnitude;
}

void
VectorToInt(void *v)
{
	for (int32 i = 0; i < 4; i++)
		((int32 *)v)[i] = (int32)((float *)v)[i];
}

void
IntToVector(void *v)
{
	for (int32 i = 0; i < 4; i++)
		((float *)v)[i] = ((int32 *)v)[i];
}

void
VectorToFixed4(void *v)
{
	for (int32 i = 0; i < 4; i++)
		((int32 *)v)[i] = (int32)(((float *)v)[i] * 16.0f);
}

uint32
GetClipFlags(const CVuVector &v) // against the absolute value of w; the original empties the clipping register first
{
	float w = v.w < 0.0f ? -v.w : v.w;
	uint32 flags = 0;
	if (v.x > w)
		flags |= 1;
	if (v.x < -w)
		flags |= 2;
	if (v.y > w)
		flags |= 4;
	if (v.y < -w)
		flags |= 8;
	if (v.z > w)
		flags |= 0x10;
	if (v.z < -w)
		flags |= 0x20;
	return flags;
}

CVuVector
operator*(float f, const CVuVector &v)
{
	CVuVector r;
	r.x = v.x * f;
	r.y = v.y * f;
	r.z = v.z * f;
	r.w = v.w * f;
	return r;
}

CVuVector
Min(const CVuVector &a, const CVuVector &b) // 0x2BADB4
{
	CVuVector r;
	r.x = Min(a.x, b.x);
	r.y = Min(a.y, b.y);
	r.z = Min(a.z, b.z);
	r.w = Min(a.w, b.w);
	return r;
}

CVuVector
Max(const CVuVector &a, const CVuVector &b) // 0x2BADC8
{
	CVuVector r;
	r.x = Max(a.x, b.x);
	r.y = Max(a.y, b.y);
	r.z = Max(a.z, b.z);
	r.w = Max(a.w, b.w);
	return r;
}
#endif
