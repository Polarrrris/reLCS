// Forced in front of every file of the game (CMakeLists.txt). The game has its own operator new (its heap) and its own versions of some functions of the C library
// (platform layer: rounding). Without other names the linker would give them to SDL, librw, glslang and the drivers of the graphics card as well.
#pragma once
#ifdef _WIN32	// first of all: later <new> would switch it to functions of its own, which cannot get other names
#define __CRT__NO_INLINE	// powf in its math.h is (float)pow(x, y), not the function of src/libm
#undef __USE_MINGW_ANSI_STDIO
#define __USE_MINGW_ANSI_STDIO 0
#include <stdio.h>
#define snprintf GameSnprintf	// the other one has its body in the header
#define _IO_FILE _iobuf
#define SetTimer GameSetTimer	// Windows has one too, and SDL calls it
#endif
#ifndef LCS_SYSTEM_NEW	// src/fakersl, src/rw: they work with librw and take their memory from the system. An object that the game has made goes back with MainMemoryFreeAligned
void *operator new(__SIZE_TYPE__) __asm__("Game_new");
void *operator new[](__SIZE_TYPE__) __asm__("Game_new_array");
void operator delete(void *) throw() __asm__("Game_delete");
void operator delete[](void *) throw() __asm__("Game_delete_array");	// no version with the size: -fno-sized-deallocation
#endif
extern "C" {
double atof(const char *) __asm__("Game_atof");
int printf(const char *, ...) __asm__("Game_printf");
int sprintf(char *, const char *, ...) __asm__("Game_sprintf");
int snprintf(char *, __SIZE_TYPE__, const char *, ...) __asm__("Game_snprintf");
int vsprintf(char *, const char *, __builtin_va_list) __asm__("Game_vsprintf");
int sscanf(const char *, const char *, ...) __asm__("Game_sscanf");
}
#if __cplusplus < 201103L && __GNUC__ < 16
#define static_assert(...)	// in librw's headers
#endif
#if __GNUC__ < 16
#include <string.h>	// newer ones find strstr and strchr without it
#endif
