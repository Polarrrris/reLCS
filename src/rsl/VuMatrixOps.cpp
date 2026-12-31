// cVuMatrix: copy and products (0x192B00). Names ours
#include "vufunction.h"

#ifndef LCS_PC
VU_FUNCTION(__as__9cVuMatrixRC9cVuMatrix, // returns the source
	"lq $2,0($5)\n"
	"lq $3,16($5)\n"
	"sq $2,0($4)\n"
	"sq $3,16($4)\n"
	"lq $2,32($5)\n"
	"lq $3,48($5)\n"
	"sq $2,32($4)\n"
	"sq $3,48($4)\n"
	"jr $31\n"
	"add $2,$0,$5\n")

VU_FUNCTION(__ml__FRC9cVuMatrixT0, // a * b
	"lqc2 vf05,0($5)\n"
	"lqc2 vf06,16($5)\n"
	"lqc2 vf07,32($5)\n"
	"lqc2 vf08,48($5)\n"
	"lqc2 vf01,0($6)\n"
	"lqc2 vf02,16($6)\n"
	"lqc2 vf03,32($6)\n"
	"lqc2 vf04,48($6)\n"
	"vmulax.xyzw ACC,vf05,vf01x\n"
	"vmadday.xyzw ACC,vf06,vf01y\n"
	"vmaddaz.xyzw ACC,vf07,vf01z\n"
	"vmaddw.xyzw vf09,vf08,vf01w\n"
	"vmulax.xyzw ACC,vf05,vf02x\n"
	"vmadday.xyzw ACC,vf06,vf02y\n"
	"vmaddaz.xyzw ACC,vf07,vf02z\n"
	"vmaddw.xyzw vf10,vf08,vf02w\n"
	"vmulax.xyzw ACC,vf05,vf03x\n"
	"vmadday.xyzw ACC,vf06,vf03y\n"
	"vmaddaz.xyzw ACC,vf07,vf03z\n"
	"vmaddw.xyzw vf11,vf08,vf03w\n"
	"vmulax.xyzw ACC,vf05,vf04x\n"
	"vmadday.xyzw ACC,vf06,vf04y\n"
	"vmaddaz.xyzw ACC,vf07,vf04z\n"
	"vmaddw.xyzw vf12,vf08,vf04w\n"
	"sqc2 vf09,0($4)\n"
	"sqc2 vf10,16($4)\n"
	"sqc2 vf11,32($4)\n"
	"sqc2 vf12,48($4)\n"
	"jr $31\n"
	"nop\n")

VU_FUNCTION(__ml__FRC9cVuMatrixRC9CVuVector, // m * v
	"lqc2 vf05,0($6)\n"
	"lqc2 vf01,0($5)\n"
	"lqc2 vf02,16($5)\n"
	"lqc2 vf03,32($5)\n"
	"lqc2 vf04,48($5)\n"
	"vmulax.xyzw ACC,vf01,vf05x\n"
	"vmadday.xyzw ACC,vf02,vf05y\n"
	"vmaddaz.xyzw ACC,vf03,vf05z\n"
	"vmaddw.xyzw vf02,vf04,vf05w\n"
	"sqc2 vf02,0($4)\n"
	"jr $31\n"
	"nop\n")

#else

cVuMatrix &
cVuMatrix::operator=(const cVuMatrix &src)
{
	right = src.right;
	up = src.up;
	at = src.at;
	pos = src.pos;
	return (cVuMatrix &)src; // the original returns the source as well
}

CVuVector
operator*(const cVuMatrix &m, const CVuVector &v)
{
	CVuVector r;
#ifdef LCS_NEON
	vst1q_f32(&r.x, Transform(Load(m), vld1q_f32(&v.x)));
	return r;
#endif
	r.x = m.right.x * v.x + m.up.x * v.y + m.at.x * v.z + m.pos.x * v.w;
	r.y = m.right.y * v.x + m.up.y * v.y + m.at.y * v.z + m.pos.y * v.w;
	r.z = m.right.z * v.x + m.up.z * v.y + m.at.z * v.z + m.pos.z * v.w;
	r.w = m.right.w * v.x + m.up.w * v.y + m.at.w * v.z + m.pos.w * v.w;
	return r;
}

cVuMatrix
operator*(const cVuMatrix &a, const cVuMatrix &b)
{
	cVuMatrix r;
#ifdef LCS_NEON
	Multiply(&r, a, b);
	return r;
#endif
	r.right = a * b.right;
	r.up = a * b.up;
	r.at = a * b.at;
	r.pos = a * b.pos;
	return r;
}
#endif
