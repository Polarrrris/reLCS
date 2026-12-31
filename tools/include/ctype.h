#ifndef PS2_CTYPE_H
#define PS2_CTYPE_H
#ifdef __cplusplus
extern "C"
#endif
	const char _ctype_[];
#define isupper(c) ((_ctype_ + 1)[(unsigned)(c)] & 1)
#define islower(c) ((_ctype_ + 1)[(unsigned)(c)] & 2)
#define isalpha(c) ((_ctype_ + 1)[(unsigned)(c)] & 3)
#define isdigit(c) ((_ctype_ + 1)[(unsigned)(c)] & 4)
#define isalnum(c) ((_ctype_ + 1)[(unsigned)(c)] & 7)
#define isspace(c) ((_ctype_ + 1)[(unsigned)(c)] & 8)
#define ispunct(c) ((_ctype_ + 1)[(unsigned)(c)] & 0x10)
#define iscntrl(c) ((_ctype_ + 1)[(unsigned)(c)] & 0x20)
#define isxdigit(c) ((_ctype_ + 1)[(unsigned)(c)] & 0x44)
#define isprint(c) ((_ctype_ + 1)[(unsigned)(c)] & 0x97)
#define toupper(c) \
	({ \
		int c_ = (c); \
		islower(c_) ? c_ - 'a' + 'A' : c_; \
	})
#define tolower(c) \
	({ \
		int c_ = (c); \
		isupper(c_) ? c_ - 'A' + 'a' : c_; \
	})
#endif
