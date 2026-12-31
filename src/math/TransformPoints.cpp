#include "matrix.h"
#include "rsl.h"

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
