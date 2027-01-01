// What differs between the two compilers: the one of 2005 (SN GCC 2.95.3 for the PS2) and a modern one for the PC (g++
// -m32). LCS_PC is set for the PC program. The PS2 side has to stay as it is: it gives the code of the original byte
// for byte. The PS2 sources are preprocessed by the cpp of the host (match/cc.sh), so no macro of the old compiler is
// ever visible; g++ -m32 has __i386__, that cpp has not.
#pragma once
#if (defined(__i386__) || defined(LCS_64)) && !defined(LCS_PC)
#define LCS_PC
#endif

#ifndef LCS_PC
typedef unsigned long uint64;
typedef signed long int64; // 64 bits
typedef uint32 uintptr;
typedef int32 intptr; // a number that holds an address, as in reVC
typedef unsigned int uint128 __attribute__((mode(TI))); // one register, copied with lq/sq
// the minimum and maximum operators of old GCC: min.s, max.s with the operands in this order (with ?: the compiler
// exchanges them)
#define MinOp(a, b) ((a) <? (b))
#define MaxOp(a, b) ((a) >? (b))
// asm form: the compiler never writes the constant first with the result in the register of the variable.
// CCamera::CamShake, names ours
inline float
MinA(float x, float limit)
{
	float r;
	__asm__("min.s %0,%2,%1" : "=f"(r) : "f"(x), "f"(limit));
	return r;
}
inline float
MaxA(float x, float limit)
{
	float r;
	__asm__("max.s %0,%2,%1" : "=f"(r) : "f"(x), "f"(limit));
	return r;
}
inline float
SqrtAsm(float x)
{
	float r;
	asm("sqrt.s %0,%1" : "=f"(r) : "f"(x));
	return r;
} // 1.0f / SqrtAsm(x) stays sqrt.s and div.s
inline float
RecipSqrtAsm(float x)
{
	float r;
	asm("rsqrt.s %0,%1,%2" : "=f"(r) : "f"(1.0f), "f"(x));
	return r;
}
inline void
CopyQuad(void *dst, const void *src)
{
	__asm__ volatile("lq $8,0(%1)\n\tsq $8,0(%0)" : : "r"(dst), "r"(src) : "$8", "memory");
}
// 16-bit integers to one word each; with three the last word is not defined
#define UNPACK_3_INT16(q, p) \
	__asm__ volatile("lh $8,0(%1)\n\tlh $9,2(%1)\n\tlh $10,4(%1)\n\tpextlw $10,$10,$8\n\tpextlw %0,$9,$10" \
		: "=&r"(q) \
		: "r"(p) \
		: "$8", "$9", "$10")
#define UNPACK_4_INT16(q, p) \
	__asm__ volatile( \
		"lh $8,0(%1)\n\tlh $9,2(%1)\n\tlh $10,4(%1)\n\tlh $11,6(%1)\n\tpextlw $10,$10,$8\n\tpextlw $11,$11,$9\n\tpextlw %0,$11,$10" \
		: "=&r"(q) \
		: "r"(p) \
		: "$8", "$9", "$10", "$11")
typedef bool
	bool4; // a bool in data that comes from files or save games: 4 bytes there, as every bool of the old compiler
#define BOOL4(value) value // initial value of a global one
#define SCRATCHPAD(offset) (0x70000000 + (offset)) // 16 KB of fast memory in the processor
#define IOREG(address) (address) // register of the hardware (0x10000000-0x1000FFFF, 0x12000000-0x12001FFF)
#define UNCACHED(p) ((uint32)(p) | 0x20000000) // the same memory without the cache
#define SYNC() asm volatile("sync") // waits until everything is written
#define ENABLE_INTERRUPTS() asm volatile("ei")
#define PC_ONLY(...) // what only the PC program has: a defined result where the original has none (value or return
						// missing, index outside of an array). List: notes/pc.md
#define REPLAY(...) // see below
#define WIDE_LAYOUT(wanted) (wanted)
#define PC_NAME(symbol) // the same variable has another name in the file that defines it; on the PC this is the name
						// for the linker
#define BREAKPOINT() __asm__ volatile("break")
#define CopyDown(to, from, size) \
	memcpy(to, from, size) // to a lower address, the two may overlap: memcpy of the PS2 library goes upwards
// sq $zero; a macro, as an inline function it gives another order in ClearScreen (MovieDisplay)
#define ClearQuad(p) (*(uint128 *)(p) = 0)
#else
#if defined(__LP64__) && !defined(LCS_64) // LCS_64: from CMakeLists.txt
#error "64 bits: only with cmake (LCS_64)"
#endif
typedef unsigned long long uint64;
typedef signed long long int64;
typedef __UINTPTR_TYPE__ uintptr;
typedef __INTPTR_TYPE__ intptr;
struct uint128 {
	uint32 w[4];
} __attribute__((aligned(16)));
struct bool4 {
	uint32 v;
	operator bool() const { return v != 0; }
	bool4 &operator=(bool b)
	{
		v = b;
		return *this;
	}
}; // no constructor: it has to go into unions and unset memory
#define BOOL4(value) { value }
// min.s/max.s take the smaller/larger bit pattern: of -0 and +0 the minimum is -0, the maximum +0. The PS2 has no NaN
// and no infinity; here a NaN gives b
inline float
MinOp(float a, float b)
{
	if (a == b)
		return __builtin_signbit(a) ? a : b;
	return a < b ? a : b;
}
inline float
MaxOp(float a, float b)
{
	if (a == b)
		return __builtin_signbit(a) ? b : a;
	return a > b ? a : b;
}
inline float
MinA(float x, float limit)
{
	return MinOp(limit, x);
}
inline float
MaxA(float x, float limit)
{
	return MaxOp(limit, x);
}
inline float
SqrtAsm(float x)
{
	return __builtin_sqrtf(__builtin_fabsf(x));
} // sqrt.s ignores the sign
inline float
RecipSqrtAsm(float x)
{
	return x == 0.0f ? 3.40282347e+38f : 1.0f / __builtin_sqrtf(__builtin_fabsf(x));
} // rsqrt.s: no infinity, the sign is ignored
inline void
CopyQuad(void *dst, const void *src)
{
	__builtin_memcpy(dst, src, 16);
}
#define UNPACK_3_INT16(q, p) \
	((q).w[0] = ((const int16 *)(p))[0], (q).w[1] = ((const int16 *)(p))[1], (q).w[2] = ((const int16 *)(p))[2], \
		(q).w[3] = 0)
#define UNPACK_4_INT16(q, p) \
	((q).w[0] = ((const int16 *)(p))[0], (q).w[1] = ((const int16 *)(p))[1], (q).w[2] = ((const int16 *)(p))[2], \
		(q).w[3] = ((const int16 *)(p))[3])
extern uint8 gScratchPad[0x4000]; // pc/vu0.cpp, aligned to 16
#define SCRATCHPAD(offset) (gScratchPad + (offset))
extern uint8 gIoRegisters[0x12000]; // src/skel/Kernel.cpp
#define IOREG(address) \
	(gIoRegisters + ((address) >= 0x12000000 ? (address) - 0x12000000 + 0x10000 : (address) - 0x10000000))
#define UNCACHED(p) ((uint32)(p))
#define SYNC()
#define ENABLE_INTERRUPTS()
void PlatformDmaStart(
	int32 channel); // pc/platform_dma.cpp: the registers of the channel are set; does the whole transfer
void PlatformWait(); // src/skel/Kernel.cpp: called in loops that wait for an interrupt or another thread; time goes on
void PlatformShowPicture(); // src/skel/Program.cpp: the display lists of a picture are complete
void PlatformDebugPrint(
	const char *format, __builtin_va_list args); // src/skel/Program.cpp: the messages that the original throws away
extern "C" float fabsf(float);
#ifndef LCS_LIBRW
#define REPLAY(...)
#define WIDE_LAYOUT(wanted) (wanted)
#endif
#define PC_ONLY(...) __VA_ARGS__
#ifdef LCS_64
#define LCS_SYSTEM_NEW // stl.h: files that use DiscObjects.h have the real <new> as well
#endif
#ifdef LCS_LIBRW // more pixels and more pictures than the PS2: the program with fakersl only
#define REPLAY(...) __VA_ARGS__ // calls of the functions of src/fakersl/Replay.cpp and DrawImmediate.cpp
void ReplayScene(); // from here to the end of the picture the world is drawn
void ReplayKey(uintptr
		key); // what is drawn next belongs to this thing: any number that is the same in the next tick. 0: to nothing
void ReplayPart(uintptr key, int32 first,
	int32 list = 0); // many things in one draw: the corners from place first of the index list on are this thing, until
					 // the next call. 0, 0: none any more. list: 0 or 1, if two draws are filled at the same time
void ReplayPartList(int32 list); // what is drawn next consists of the things of this list
void ReplayMoves(uintptr key,
	const float *position); // the vertices that follow move with this point; several things may have the same key
void ReplayGround(const struct CStoredShadow &shadow); // after ReplayMoves: it lies on the ground, so between the ticks
													   // it is laid there again and not moved
void ReplayMover(const void *thing, const float *matrix, const float *centre,
	const float *scale); // cWorldStream: the model that follows can move (street lights, garage doors, bridges).
						 // matrix: of the model, 4 x 4; nil: the next ones cannot
void ReplayFlare(float factor); // the next sprite lies on the line from the centre of the picture to the last projected
								// point; 1: beside this point and moves with it
void ReplayRadar(const float *origin, float angle, float range); // CRadar: this is shown; its mask is drawn next
void ReplayRadarTile(const float *world, const float *uv); // the next draw is a piece of this tile of the map: its four
														   // corners (x, y) and their places on the picture
void ReplayMap(); // the map of the menu is drawn: pictures between the ticks for it too
void ReplayBlip(int32 blip, uint32 version); // as ReplayKey, for what lies on the map
void ReplayFlat(uintptr key); // the next sprite moves on the screen and not in the world (rain). key: as for ReplayKey
void ReplayFixed(); // the next sprite belongs to the screen (HUD) and to no point of the world
void ReplayProjected(const float *world, const float *screen); // CSprite: this point lies there (x, y, distance)
void ReplaySprite(
	float x, float y, int32 index); // CSprite: number index of the buffer has its centre there; -1: is drawn at once
void ReplayFlush(int32 num); // CSprite: so many are drawn now
void ReplayFrameTime(uint32 *cycles); // CTimer: how long the tick is shown
float ReplayWiden(float window); // tangent of the half angle of view, with room for the camera of the last tick
extern bool gReplaying; // pictures between the ticks are made: nothing may be cut off at the edge
void HudLayout(bool on); // 2D drawing keeps its shape in windows for which the game has no layout
void HudPlace(int32 x,
	int32 y); // the next group of it stays at this side of the picture: -1 left or top, 0 centre, 1 right or bottom
bool WideLayoutFits();
#define WIDE_LAYOUT(wanted) \
	((wanted) && WideLayoutFits()) // which of the two layouts of the game; not for the camera, that knows every shape
float PictureAspect(); // of the wide picture
class CRect FitToSplash(const class CRect &rect); // the place of a loading picture of 4:3, and of what lies on it
#endif
#define PC_NAME(symbol) __asm__(symbol)
#define BREAKPOINT() __builtin_trap()
#define CopyDown(to, from, size) __builtin_memmove(to, from, size)
#endif
