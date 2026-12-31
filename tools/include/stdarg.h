#ifndef PS2_STDARG_H
#define PS2_STDARG_H
// all optional arguments lie one after another on the stack, 8 bytes each
typedef void *va_list;
#define va_start(list, last) (list = (va_list)((char *)__builtin_next_arg(last) - (8 - __builtin_args_info(2)) * 8))
#define va_arg(list, type) (*(type *)(list = (va_list)((char *)(list) + 8), (char *)(list) - 8))
#define va_end(list)
#endif
