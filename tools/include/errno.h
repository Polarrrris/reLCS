#ifndef PS2_ERRNO_H
#define PS2_ERRNO_H
#ifdef __cplusplus
extern "C"
#endif
	int *__errno(void);
#define errno (*__errno())
#endif
