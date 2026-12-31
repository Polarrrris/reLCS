// Floats as on the PS2: results are cut off (round toward zero) and there are no denormal numbers. Set before the first
// constructor of a global variable runs; the program has only one thread. The C library: what turns numbers into text
// and back works on doubles, which the PS2 calculates in software with normal rounding, so these functions run in the
// normal mode. sinf, cosf, tanf, atan2f, asinf, acosf, atanf, powf, fmodf, floorf, ceilf are the original's own
// (game/libm) and run in the mode of the game.
#include "skel.h"
extern "C" {
typedef __builtin_va_list va_list_;
int vsnprintf(char *, size_t, const char *, va_list_);
int vsscanf(const char *, const char *, va_list_);
int vfprintf(struct _IO_FILE *, const char *, va_list_);
float strtof(const char *, char **);
}

static void
SetGameFloats()
{
	SetFloatMode(FLOATS_PS2);
}
#ifdef _WIN32
#define FIRST_OF_ALL ".CRT$XCB"
#else
#define FIRST_OF_ALL ".preinit_array"
#endif
static void (*gBeforeConstructors)() __attribute__((section(FIRST_OF_ALL), used)) = SetGameFloats;

// How much vsnprintf may write from here on: buffer + size must not pass the end of the memory, or it writes nothing at
// all (buffers on the stack of a 32-bit program)
static size_t
Room(const char *to)
{
	size_t room = ~(size_t)to;
	return room < 0x7FFFFFFF ? room : 0x7FFFFFFF;
}

extern "C" {
double
atof(const char *s)
{
	sNormalFloats n;
	return strtof(s, nil);
} // every caller wants a float
int
vsprintf(char *to, const char *format, va_list_ a)
{
	sNormalFloats n;
	return vsnprintf(to, Room(to), format, a);
}
int
sprintf(char *to, const char *format, ...)
{
	sNormalFloats n;
	va_list_ a;
	__builtin_va_start(a, format);
	int r = vsnprintf(to, Room(to), format, a);
	__builtin_va_end(a);
	return r;
}
int
snprintf(char *to, size_t size, const char *format, ...)
{
	sNormalFloats n;
	va_list_ a;
	__builtin_va_start(a, format);
	int r = vsnprintf(to, size, format, a);
	__builtin_va_end(a);
	return r;
}
int
printf(const char *format, ...)
{
	sNormalFloats n;
	va_list_ a;
	__builtin_va_start(a, format);
	int r = vfprintf(stdout, format, a);
	__builtin_va_end(a);
	return r;
}
int
sscanf(const char *s, const char *format, ...)
{
	sNormalFloats n;
	va_list_ a;
	__builtin_va_start(a, format);
	int r = vsscanf(s, format, a);
	__builtin_va_end(a);
	return r;
}
}
