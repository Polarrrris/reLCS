// Types of the sound library. Not game/types.h: the library also runs in programs of 64 bits
#pragma once
#include <stddef.h>
#include <stdint.h>
typedef uint8_t uint8; typedef int8_t int8; typedef uint16_t uint16; typedef int16_t int16; typedef uint32_t uint32; typedef int32_t int32;
typedef unsigned long long uint64; typedef long long int64;	// as in game/platform.h
#ifndef nil
#define nil 0
#endif
