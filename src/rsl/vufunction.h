// For the functions written in assembler for vector unit 0: the results by value go straight to the address in $4,
// which is not returned in $2, and most of the functions do not start at a multiple of 8. Next to each group stands the
// same in C++ for other machines. Differences in the last bit are possible: the vector unit rounds towards zero and has
// no NaN and no denormals
#pragma once
#include "vumath.h"

#ifndef LCS_PC
#define VU_FUNCTION(name, code) \
	__asm__(".text\n.align 3\n.globl " #name "\n.ent " #name "\n" #name ":\n.set noreorder\n.set noat\n" code \
			".set at\n.set reorder\n.end " #name "\n");
#endif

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
