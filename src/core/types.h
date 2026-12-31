// Basic types and helpers of the LCS PS2 source (C++98, SN GCC 2.95.3)
#pragma once
#define HALFPI 1.57079633f
#define RADTODEG(r) ((r) * 180.0f / PI)
#define DEGTORAD(d) ((d) * PI / 180.0f)
#define NULL 0
#define TRUE 1
#define FALSE 0
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
typedef unsigned int uint32;
typedef unsigned short uint16;
typedef unsigned char uint8;
typedef int int32;
typedef short int16;
typedef signed char int8;
#include "platform.h" // uint64, int64, uint128, MinOp, MaxOp, MinA, MaxA, CopyQuad
#ifndef LCS_PC
typedef unsigned int size_t;
#else
typedef __SIZE_TYPE__ size_t;
#endif
#define nil 0
#define NULL 0
#define TRUE 1
#define FALSE 0
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#define PI 3.14159265f
#define TWOPI 6.28318531f
#define HALFPI 1.57079633f
#ifndef LCS_PC
#define DEGTORAD(d) ((d) * PI / 180.0f)
#define RADTODEG(r) ((r) * 180.0f / PI)
#define Quotient(a, b) \
	((a) / (b)) // of two literals, for data; inside functions pc/foldplugin.cpp calculates as the old compiler did
#else // the old compiler (-ffast-math) multiplies with the rounded reciprocal
#undef DEGTORAD
#undef RADTODEG
#define DEGTORAD(d) ((d) * PI * (1.0f / 180.0f))
#define RADTODEG(r) ((r) * 180.0f * (1.0f / PI))
#define Quotient(a, b) ((a) * (1.0f / (b)))
#endif
extern "C" {
float sinf(float);
float cosf(float);
float tanf(float);
float asinf(float);
float acosf(float);
float atan2f(float y, float x);
float atanf(float);
#ifdef LCS_PC
float sqrtf(float);
#else
inline float
sqrtf(float x)
{
	return __builtin_sqrtf(x);
}
#endif
float fmodf(float, float);
float floorf(float);
float ceilf(float);
float powf(float x, float y);
float __builtin_fabsf(float);
void *memcpy(void *, const void *, size_t);
void *memset(void *, int, size_t);
char *strcpy(char *, const char *);
int strcmp(const char *, const char *);
int strcasecmp(const char *, const char *);
int abs(int);
double atof(const char *);
size_t strlen(const char *);
int islower(int);
int atoi(const char *);
int sscanf(const char *, const char *, ...);
char *strtok(char *, const char *);
char *strncpy(char *, const char *, size_t);
char *strlwr(char *);
#ifndef LCS_LIBRW // with librw the headers of the C library are there as well: two functions in C++
char *strchr(const char *, int);
#endif
int sprintf(char *buf, const char *format, ...);
}
extern "C" uint32 fptoui(
	float f); // 0x2E3E94, assembler; also what the compiler calls for (uint32)float. Called explicitly the memory is
									// read again after it (CPlayerPed::PlayerControlSniper, PlayerControlM16)
namespace base {
int32 Random();
float RandomReal();
void SeedRandom(int32 seed);
}

// The game was built with -ffast-math: for floats these are min.s, max.s, abs.s, sqrt.s and rsqrt.s.
// Which operand comes first can be seen in the code, so there are two spellings of each.
template<class T> inline T
Min(const T &a, const T &b)
{
	return a < b ? a : b;
}
template<class T> inline T
Max(const T &a, const T &b)
{
	return a > b ? a : b;
}
inline float
MinF(float a, float b)
{
	return b < a ? b : a;
}
inline float
MaxF(float a, float b)
{
	return a < b ? b : a;
}
template<class T> inline T
MinV(T a, T b)
{
	return a < b ? a : b;
}
template<class T> inline T
MaxR(const T &a, const T &b)
{
	return a < b ? b : a;
} // from the vehicles tree
template<class T> inline T
Clamp(const T &v, const T &lo, const T &hi)
{
	return v < lo ? lo : MinV(hi, v);
}
inline float
Abs(float x)
{
	return __builtin_fabsf(x);
}
inline float
AbsRef(const float &x)
{
	return __builtin_fabsf(x);
} // name ours: some functions have the code of a reference parameter (CPed::SetDirectionToWalkAroundObject,
																	// CAutomobile::TankControl, CCarAI::UpdateCarAI)
inline int32
Abs(int32 x)
{
	return x < 0 ? -x : x;
}
inline float
Sin(float x)
{
	return sinf(x);
}
inline float
Cos(float x)
{
	return cosf(x);
}
inline float
Asin(float x)
{
	return asinf(Clamp(x, -1.0f, 1.0f));
}
inline float
Acos(float x)
{
	return acosf(Clamp(x, -1.0f, 1.0f));
}
inline float
Atan2(float y, float x)
{
	if (y == 0.0f && x == 0.0f)
		return 0.0f;
	return atan2f(y, x);
}
inline float
Atan(float x)
{
	return atanf(x);
}
inline float
Tan(float x)
{
	return tanf(x);
}
inline float
Sqrt(float x)
{
	return __builtin_sqrtf(x);
}
inline float
RecipSqrt(float x)
{
	return 1.0f / __builtin_sqrtf(x);
}
inline float
RecipSqrt(float x, float y)
{
	return x / __builtin_sqrtf(y);
}
template<class T> inline T
MinR(const T &a, const T &b)
{
	return a < b ? a : b;
}
template<class T> inline T
MaxRef(const T &a, const T &b)
{
	T m = a;
	if (m < b)
		m = b;
	return m;
}
inline float
Pow(const float &x, const float &y)
{
	return powf(x, y);
}
inline float
sq(float x)
{
	return x * x;
}
#define SQR(x) ((x) * (x))

// Some global counters are members of a small object in the original: the compiler assumes that a store to them can
// touch a member of any class, which it does not do for a plain global. What the object was is not known.
template<class T> struct InStruct {
	T value;
	operator T() const { return value; }
	T operator->() const { return value; }
	InStruct &operator=(T v)
	{
		value = v;
		return *this;
	}
	void operator++(int) { value++; }
	void operator--(int) { value--; }
};

#define HALFPI 1.57079633f

// Output for the developers: four separate empty functions
inline void
debug(const char *format, ...)
{
	PC_ONLY(__builtin_va_list a; __builtin_va_start(a, format); PlatformDebugPrint(format, a); __builtin_va_end(a);)
}  // 0x104530

inline int
DebugPrintf(const char *format, ...)
{
	PC_ONLY(__builtin_va_list a; __builtin_va_start(a, format); PlatformDebugPrint(format, a); __builtin_va_end(a);)
	return 0;
} // 0x104BA0

inline void
Error(const char *format, ...)
{
	PC_ONLY(__builtin_va_list a; __builtin_va_start(a, format); PlatformDebugPrint(format, a); __builtin_va_end(a);)
}  // 0x1530B0

inline void
debugstub(const char *format, ...)
{
} // 0x192AA8, name ours
