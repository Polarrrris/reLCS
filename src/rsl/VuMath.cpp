// The mathematics of the display library in plain C++ (0x192b00-0x192bcc, 0x272058-0x27232c, 0x2babf0-0x2badd8,
// 0x183858-0x1838c4). The originals of nearly all of these are written for vector unit 0 and cannot be the same
// instructions. Differences in the last bit are possible: the vector unit rounds towards zero and has no NaN and no
// denormals
#include "vumath.h"
#include "display.h"
#if defined(LCS_PC) && defined(__ARM_NEON) // the same multiplications and additions in the same order, four at a time
#include <arm_neon.h>
#define LCS_NEON
// In place, not as calls: a CVuVector goes back in four registers and from there through memory, for which a small
// processor waits every time
struct sRows {
	float32x4_t right, up, at, pos;
};
static inline sRows
Load(const cVuMatrix &m)
{
	return { vld1q_f32(&m.right.x), vld1q_f32(&m.up.x), vld1q_f32(&m.at.x), vld1q_f32(&m.pos.x) };
}

static inline float32x4_t
Transform(const sRows &m, float32x4_t v)
{
	float32x4_t sum = vmulq_laneq_f32(m.right, v, 0);
	sum = vaddq_f32(sum, vmulq_laneq_f32(m.up, v, 1));
	sum = vaddq_f32(sum, vmulq_laneq_f32(m.at, v, 2));
	return vaddq_f32(sum, vmulq_laneq_f32(m.pos, v, 3));
}
static inline void
Multiply(cVuMatrix *r, const cVuMatrix &a, const cVuMatrix &b) // r may be a or b
{
	const sRows m = Load(a), n = Load(b);
	vst1q_f32(&r->right.x, Transform(m, n.right));
	vst1q_f32(&r->up.x, Transform(m, n.up));
	vst1q_f32(&r->at.x, Transform(m, n.at));
	vst1q_f32(&r->pos.x, Transform(m, n.pos));
}
#endif

struct CQuad {
	uint128 q;
};

cVuMatrix::cVuMatrix() {}

// Written in assembler for vector unit 0 in the original: the results by value go straight to the address in $4, which
// is not returned in $2, and most of them do not start at a multiple of 8. Below the same in C++ for other machines
#ifndef LCS_PC
#define VU_FUNCTION(name, code) \
	__asm__(".text\n.align 3\n.globl " #name "\n.ent " #name "\n" #name ":\n.set noreorder\n.set noat\n" code \
			".set at\n.set reorder\n.end " #name "\n");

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

VU_FUNCTION(VuTestSphere__FUiPC9CVuVectorPiT2,
	"ctc2.i $4,vi27\n"
	"lqc2 vf01,0($5)\n"
	"vnop\n"
	"vcallmsr $vi27\n"
	"cfc2.i $4,vi01\n"
	"cfc2 $5,vi02\n"
	"sra $4,$4,4\n"
	"sra $5,$5,4\n"
	"sw $4,0($6)\n"
	"jr $31\n"
	"sw $5,0($7)\n")

VU_FUNCTION(VuTestBox__FUiPC9CVuVectorPiT2,
	"ctc2.i $4,vi27\n"
	"lqc2 vf01,0($5)\n"
	"lqc2 vf02,16($5)\n"
	"vcallmsr $vi27\n"
	"cfc2.i $4,vi01\n"
	"cfc2 $5,vi02\n"
	"sra $4,$4,4\n"
	"sra $5,$5,4\n"
	"sw $4,0($6)\n"
	"jr $31\n"
	"sw $5,0($7)\n")

VU_FUNCTION(VuSetPlanes__FUiPC9cVuMatrix,
	"ctc2.i $4,vi27\n"
	"lqc2 vf01,0($5)\n"
	"lqc2 vf02,16($5)\n"
	"lqc2 vf03,32($5)\n"
	"lqc2 vf04,48($5)\n"
	"lqc2 vf05,64($5)\n"
	"lqc2 vf06,80($5)\n"
	"lqc2 vf07,96($5)\n"
	"lqc2 vf08,112($5)\n"
	"lqc2 vf09,128($5)\n"
	"lqc2 vf10,144($5)\n"
	"lqc2 vf11,160($5)\n"
	"lqc2 vf12,176($5)\n"
	"vcallmsr $vi27\n"
	"jr $31\n"
	"nop\n")

VU_FUNCTION(VuSetMatrix__FUiPC9cVuMatrix,
	"ctc2.i $4,vi27\n"
	"lqc2 vf01,0($5)\n"
	"lqc2 vf02,16($5)\n"
	"lqc2 vf03,32($5)\n"
	"lqc2 vf04,48($5)\n"
	"vcallmsr $vi27\n"
	"jr $31\n"
	"nop\n")

VU_FUNCTION(VuSetData__FUi,
	"ctc2.i $4,vi15\n"
	"jr $31\n"
	"nop\n")
#endif

#ifdef LCS_PC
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

#ifdef LCS_PC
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
#endif

#ifdef LCS_PC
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

CVuVector::CVuVector(float a, float b, float c)
{
	x = a;
	y = b;
	z = c;
	w = 1.0f;
}

CVuVector::CVuVector(float a, float b, float c, float d)
{
	x = a;
	y = b;
	z = c;
	w = d;
}

cVuPlane::cVuPlane() {}

void
cVuPlane::Set(const CVuVector &normal, const CVuVector &point)
{
	CVuVector n = normal;
	CVuVector p = point;
	Normalise3(n);
	n.w = 0.0f;
	p.w = 0.0f;
	*(CVuVector *)this = n;
	d = -DotProduct4(n, p);
}

// ---- 0x2E3DB8-0x2E3E90: tests of visibility.
// The originals only load the arguments into the registers of vector unit 0, start one of the programs at
// 0x2FA800-0x2FABB0 and fetch the results; here is what these programs compute (read from their code). Loaded at 0x180
// (Display.cpp), so `program` has these values
enum {
	VU0_TEST_SPHERE = 0x180,
	VU0_TEST_SPHERE2 = 0x182,
	VU0_TEST_BOX = 0x19D,
	VU0_TEST_BOX2 = 0x19F,
	VU0_SET_PLANES = 0x1C6,
	VU0_SET_VIEW = 0x1D3,
	VU0_SET_WORLD = 0x1D7
};
static cVuMatrix
	gVu0Planes[3][3]; // 12 planes: [0] relative to the camera, [1] in the world, [2] in the space of the model. Four
					  // planes in each matrix: right, up, at: x, y, z of the normals, pos: distances
static uint32 gVu0Data; // the original keeps the planes at this address

#ifdef LCS_PC
void
VuSetData(uint32 address)
{
	gVu0Data = address;
}

// The bits of the four planes: x is the highest
static uint32
GetSigns(const CVuVector &v)
{
	return (v.x < 0.0f ? 8 : 0) | (v.y < 0.0f ? 4 : 0) | (v.z < 0.0f ? 2 : 0) | (v.w < 0.0f ? 1 : 0);
}

#ifdef LCS_NEON
static inline int32
GetSigns(float32x4_t v)
{
	static const uint32 bits[4] = { 8, 4, 2, 1 };
	return vaddvq_u32(vandq_u32(vcltzq_f32(v), vld1q_u32(bits)));
}
#endif

// outside: planes with the whole sphere on their positive side, inside: on their negative side; 12 bits, the first four
// planes are the highest. The second program uses the planes in the space of the model
void
VuTestSphere(uint32 program, const CVuVector *sphere, int32 *outside, int32 *inside)
{
	const cVuMatrix *planes = gVu0Planes[program == VU0_TEST_SPHERE ? 1 : 2];
	CVuVector centre = *sphere;
	centre.w = 1.0f;
	*outside = 0;
	*inside = 0;
#ifdef LCS_NEON
	const float32x4_t c = vld1q_f32(&centre.x), radius = vdupq_n_f32(sphere->w);
	for (int32 i = 0; i < 3; i++) {
		const float32x4_t d = Transform(Load(planes[i]), c);
		*outside = *outside << 4 | GetSigns(vsubq_f32(radius, d));
		*inside = *inside << 4 | GetSigns(vaddq_f32(d, radius));
	}
	return;
#endif
	for (int32 i = 0; i < 3; i++) {
		CVuVector distance = planes[i] * centre;
		CVuVector a, b;
		a.x = sphere->w - distance.x;
		b.x = distance.x + sphere->w;
		a.y = sphere->w - distance.y;
		b.y = distance.y + sphere->w;
		a.z = sphere->w - distance.z;
		b.z = distance.z + sphere->w;
		a.w = sphere->w - distance.w;
		b.w = distance.w + sphere->w;
		*outside = *outside << 4 | GetSigns(a);
		*inside = *inside << 4 | GetSigns(b);
	}
}

// The same for a box (min, max); but the first result has the planes with at least one corner on their negative side
void
VuTestBox(uint32 program, const CVuVector *box, int32 *outside, int32 *inside)
{
	const cVuMatrix *planes = gVu0Planes[program == VU0_TEST_BOX ? 1 : 2];
	CVuVector corner = box[0];
	corner.w = 1.0f;
	float size[3];
	size[0] = box[1].x - box[0].x;
	size[1] = box[1].y - box[0].y;
	size[2] = box[1].z - box[0].z;
	*outside = 0;
	*inside = 0;
	for (int32 i = 0; i < 3; i++) {
#ifdef LCS_NEON
		const sRows m = Load(planes[i]);
		float32x4_t n = Transform(m, vld1q_f32(&corner.x)), f = n;
		const float32x4_t moves[3] = { vmulq_n_f32(m.right, size[0]), vmulq_n_f32(m.up, size[1]),
			vmulq_n_f32(m.at, size[2]) };
		for (int32 axis = 0; axis < 3; axis++) {
			const float32x4_t d = moves[axis];
			const uint32x4_t less = vcltzq_f32(d);
			n = vbslq_f32(less, vaddq_f32(n, d), n);
			f = vbslq_f32(less, f, vaddq_f32(f, d));
		}
		*outside = *outside << 4 | GetSigns(n);
		*inside = *inside << 4 | GetSigns(f);
#else
		CVuVector nearest = planes[i] * corner;
		CVuVector farthest = nearest;
		const float *normal = &planes[i].right.x;
		for (int32 axis = 0; axis < 3; axis++)
			for (int32 k = 0; k < 4; k++) {
				float d = normal[axis * 4 + k] * size[axis];
				if (d < 0.0f)
					(&nearest.x)[k] += d;
				else
					(&farthest.x)[k] += d;
			}
		*outside = *outside << 4 | GetSigns(nearest);
		*inside = *inside << 4 | GetSigns(farthest);
#endif
	}
}

void
VuSetPlanes(uint32 program, const cVuMatrix *planes)
{
	for (int32 i = 0; i < 3; i++)
		gVu0Planes[0][i] = planes[i];
}

// Brings the planes into the space before the matrix: camera to world (view) or world to model (world)
void
VuSetMatrix(uint32 program, const cVuMatrix *matrix)
{
	int32 from = program == VU0_SET_VIEW ? 0 : 1;
	for (int32 i = 0; i < 3; i++)
#ifdef LCS_NEON
		Multiply(&gVu0Planes[from + 1][i], gVu0Planes[from][i], *matrix);
#else
		gVu0Planes[from + 1][i] = gVu0Planes[from][i] * *matrix;
#endif
}
#endif
