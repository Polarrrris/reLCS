// The part of stdarg.h that is needed (no system headers here): in this ABI all optional arguments lie one after
// another on the stack, 8 bytes each
#pragma once
#include "platform.h"
#ifndef LCS_PC
typedef void *va_list;
#define va_start(list, last) (list = (va_list)((char *)__builtin_next_arg(last) - (8 - __builtin_args_info(0)) * 8))
#define va_end(list)
#else
typedef __builtin_va_list va_list;
#define va_start(list, last) __builtin_va_start(list, last)
#define va_end(list) __builtin_va_end(list)
#endif
