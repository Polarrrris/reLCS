// What the C library of the PS2 has and that of this machine has not, or has in another way
#include "skel.h"
extern "C" {
int tolower(int);
char *strlwr(char *s) { for(char *p = s; *p; p++) *p = tolower(*p); return s; }
#undef rand
int rand_(void) __asm__("rand");
// float to unsigned: what does not fit gives the nearest value, cvt.w.s of the PS2 the largest integer
uint32 fptoui(float f) { return f >= 2147483648.0f ? 0x7FFFFFFF : f <= -2147483648.0f ? 0x80000000 : (uint32)(int32)f; }
void *__cxa_pure_virtual_(void) __asm__("__cxa_pure_virtual");
void *__cxa_pure_virtual_(void) { PlatformFail("a pure virtual function was called"); }
void *__builtin_new_(uint32) __asm__("__builtin_new");
void *__builtin_new_(uint32 size) { return ::operator new(size); }
void __builtin_delete_(void *p) __asm__("__builtin_delete");
void __builtin_delete_(void *p) { ::operator delete(p); }
}
int rand() { return rand_(); }
int32 FloatToInt(float f) { return (int32)fptoui(f); }

// The allocator of the STL is written in NodeAlloc.cpp, as a class of its own
class cNodeAlloc { public: static void *Allocate(uint32 size); static void Deallocate(void *p, uint32 size); };
namespace _STL { struct __node_alloc { static void *_M_allocate(uint32 n); static void _M_deallocate(void *p, uint32 n); };
void *__node_alloc::_M_allocate(uint32 n) { return cNodeAlloc::Allocate(n); }
void __node_alloc::_M_deallocate(void *p, uint32 n) { cNodeAlloc::Deallocate(p, n); } }
