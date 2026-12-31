// Vector and matrix functions that stand alone in the original (addresses at the functions)
#include "matrix.h"
#include "rsl.h"

void
CQuaternion::Set(float x_, float y_, float z_, float w_) // 0x1415B0
{
	x = x_;
	y = y_;
	z = z_;
	w = w_;
}

void
CMatrix::SetTranslateOnly(float x, float y, float z) // 0x104568
{
	px = x;
	py = y;
	pz = z;
}

// Assembler for vector unit 0 and the accumulator of the FPU in the original
#ifndef LCS_PC
CVuVector &
CVuVector::operator*=(float f) // 0x26FCA0, w stays as it is
{
	__asm__ volatile("lqc2 vf01,0(%0)\n\tmfc1 $8,%1\n\tqmtc2 $8,vf02\n\tvmulx.xyz vf01,vf01,vf02x\n\tsqc2 vf01,0(%0)"
		:
		: "r"(this), "f"(f)
		: "$8");
	return *this;
}

float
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
CVuVector &
CVuVector::operator*=(float f) // w stays as it is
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
#endif

// n points of 12 bytes, stride bytes apart, to vectors of 16 bytes: assembler for vector unit 0 in the original. Its w
// is what an earlier vector program has left in the register; the C++ for other machines does not touch it
#ifndef LCS_PC
#define TRANSFORM_POINTS(name) \
	__asm__(".text\n.align 3\n.globl " #name "\n.ent " #name "\n" #name ":\n.set noreorder\n" \
			"move $2,$8\n" \
			"lqc2 vf02,0($6)\n" \
			"lqc2 vf03,16($6)\n" \
			"lqc2 vf04,32($6)\n" \
			"lqc2 vf05,48($6)\n" \
			"ldr $8,0($7)\n" \
			"ldl $8,7($7)\n" \
			"lw $9,8($7)\n" \
			"pcpyld $10,$9,$8\n" \
			"qmtc2 $10,vf01\n" \
			"1:\n" \
			"vmulax.xyz ACC,vf02,vf01x\n" \
			"vmadday.xyz ACC,vf03,vf01y\n" \
			"vmaddaz.xyz ACC,vf04,vf01z\n" \
			"vmaddw.xyz vf06,vf05,vf00w\n" \
			"add $7,$7,$2\n" \
			"ldr $8,0($7)\n" \
			"ldl $8,7($7)\n" \
			"lw $9,8($7)\n" \
			"pcpyld $10,$9,$8\n" \
			"qmtc2 $10,vf01\n" \
			"addi $5,$5,-1\n" \
			"addiu $4,$4,16\n" \
			"sqc2 vf06,-16($4)\n" \
			"bnez $5,1b\n" \
			"nop\n" \
			"nop\n" \
			"jr $31\n" \
			"nop\n" \
			".set reorder\n.end " #name "\n");

TRANSFORM_POINTS(TransformPoints__FP9CVuVectoriRC7CMatrixPC5RslV3i) // 0x2E7F98
TRANSFORM_POINTS(TransformPoints__FP9CVuVectoriRC7CMatrixPC7CVectori) // 0x2E8008

#else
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
	do {
		TransformPoint(out++, mat, in);
		in = (const RslV3 *)((const uint8 *)in + stride);
	} while (--n != 0);
}

void
TransformPoints(CVuVector *out, int32 n, const CMatrix &mat, const CVector *in, int32 stride)
{
	do {
		TransformPoint(out++, mat, (const RslV3 *)in);
		in = (const CVector *)((const uint8 *)in + stride);
	} while (--n != 0);
}
#endif

void
ScaleV4(RslV4 *v, float f) // 0x2BB658
{
	v->x *= f;
	v->y *= f;
	v->z *= f;
	v->w *= f;
}

CVector
CrossProduct(const CVector &a, const CVector &b) // 0x2D7F40
{
	CVector r;
	r.x = a.y * b.z - a.z * b.y;
	r.y = -a.x * b.z + a.z * b.x;
	r.z = a.x * b.y - a.y * b.x;
	return r;
}

CVector
Multiply3x3(const CMatrix &m, const CVector &v) // 0x2D7FB0
{
	CVector r;
	r.x = m.rx * v.x + m.fx * v.y + m.ux * v.z;
	r.y = m.ry * v.x + m.fy * v.y + m.uy * v.z;
	r.z = m.rz * v.x + m.fz * v.y + m.uz * v.z;
	return r;
}

CVector
Multiply3x3(const CVector &v, const CMatrix &m) // 0x2D8050
{
	CVector r;
	r.x = m.rx * v.x + m.ry * v.y + m.rz * v.z;
	r.y = m.fx * v.x + m.fy * v.y + m.fz * v.z;
	r.z = m.ux * v.x + m.uy * v.y + m.uz * v.z;
	return r;
}

CVector
operator*(const CMatrix &m, const CVector &v) // 0x2D80F0
{
	CVector r;
	r.x = m.rx * v.x + m.fx * v.y + m.ux * v.z + m.px;
	r.y = m.ry * v.x + m.fy * v.y + m.uy * v.z + m.py;
	r.z = m.rz * v.x + m.fz * v.y + m.uz * v.z + m.pz;
	return r;
}

RslMatrix *
RslMatrixInvert(RslMatrix *dst, const RslMatrix *src) // 0x32FA90
{
	Invert(*(const CMatrix *)src, *(CMatrix *)dst);
	return dst;
}
