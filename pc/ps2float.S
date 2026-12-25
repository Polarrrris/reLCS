// ps2float.S: the float instructions of the PS2 that the PC does not have. Called by code that went through pc/ps2float.sed; MXCSR must be 0xFFC0 (cut off, denormals are 0).
// add.s, sub.s: before the addition the smaller operand loses everything below one guard bit; about every fifth subtraction ends in another last bit than exact arithmetic that is cut off.
// div.s: x / 0 is the largest number (here 0x7F7FFFFF, on the PS2 0x7FFFFFFF: that is NaN for the PC), no infinity, no NaN. sqrt.s: ignores the sign (done in the sed script). cvt.w.s: too large gives 0x7FFFFFFF.
// mul.s and overflow need nothing: with "cut off" the PC gives the largest number too. All registers and flags are kept: only SSE instructions, lea instead of sub.
#ifdef __x86_64__
#define SP %rsp
#else
#define SP %esp
#endif
	.data
	.globl ps2_a, ps2_b, ps2_r, ps2_abs
	.balign 16
ps2_abs: .long 0x7fffffff, 0x7fffffff, 0x7fffffff, 0x7fffffff
sign: .long 0x80000000, 0, 0, 0
one: .long 1, 0, 0, 0
c23: .long 23, 0, 0, 0
zero: .long 0, 0, 0, 0
big: .long 0x7f7fffff, 0, 0, 0
two31: .long 0x4f000000, 0x4f000000, 0x4f000000, 0x4f000000
	.balign 64
ps2_a: .long 0
ps2_b: .long 0
ps2_r: .long 0
	.text
	.macro ENTER
	lea -80(SP), SP
	movups %xmm0, (SP)
	movups %xmm1, 16(SP)
	movups %xmm2, 32(SP)
	movups %xmm3, 48(SP)
	movups %xmm4, 64(SP)
	.endm
	.macro LEAVE
	movups (SP), %xmm0
	movups 16(SP), %xmm1
	movups 32(SP), %xmm2
	movups 48(SP), %xmm3
	movups 64(SP), %xmm4
	lea 80(SP), SP
	ret
	.endm
	// operand \x keeps the bits that a shift by the distance \c leaves; from 24 on only its sign
	.macro CUT x, c, t
	pcmpeqd \t, \t
	pslld \c, \t
	pcmpgtd c23, \c
	pandn \t, \c
	por sign, \c
	pand \c, \x
	.endm
	.macro SUM
	movdqa %xmm0, %xmm2
	pslld $1, %xmm2
	psrld $24, %xmm2
	movdqa %xmm1, %xmm3
	pslld $1, %xmm3
	psrld $24, %xmm3
	movdqa %xmm2, %xmm4
	psubusw %xmm3, %xmm4
	psubusw one, %xmm4
	psubusw %xmm2, %xmm3
	psubusw one, %xmm3
	CUT %xmm1, %xmm4, %xmm2
	CUT %xmm0, %xmm3, %xmm2
	addss %xmm1, %xmm0
	movss %xmm0, ps2_r
	.endm
	.globl ps2_add, ps2_sub, ps2_div, ps2_toi
#ifdef __ELF__
	.type ps2_add, @function
	.type ps2_sub, @function
	.type ps2_div, @function
	.type ps2_toi, @function
#endif
	.balign 16
ps2_add:
	ENTER
	movss ps2_a, %xmm0
	movss ps2_b, %xmm1
	SUM
	LEAVE
	.balign 16
ps2_sub:
	ENTER
	movss ps2_a, %xmm0
	movss ps2_b, %xmm1
	pxor sign, %xmm1
	SUM
	LEAVE
	.balign 16
ps2_div:
	ENTER
	movss ps2_a, %xmm0
	movss ps2_b, %xmm1
	movdqa %xmm1, %xmm2
	pslld $1, %xmm2
	psrld $24, %xmm2
	pcmpeqd zero, %xmm2	// divisor is 0
	movdqa %xmm0, %xmm3
	pxor %xmm1, %xmm3
	pand sign, %xmm3
	por big, %xmm3
	divss %xmm1, %xmm0
	pand %xmm2, %xmm3
	pandn %xmm0, %xmm2
	por %xmm3, %xmm2
	movss %xmm2, ps2_r
	LEAVE
	.balign 16
ps2_toi:
	ENTER
	movss ps2_a, %xmm0
	movaps %xmm0, %xmm1
	cvttps2dq %xmm0, %xmm0
	movaps two31, %xmm2
	cmpleps %xmm1, %xmm2	// at least 2^31
	pxor %xmm2, %xmm0
	movd %xmm0, ps2_r
	LEAVE
#ifdef __ELF__
	.section .note.GNU-stack,"",@progbits
#endif
