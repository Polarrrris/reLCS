#ifndef PS2_SETJMP_H
#define PS2_SETJMP_H
typedef int jump_register __attribute__((mode(TI))); // 128 bits
typedef jump_register jmp_buf[14];
#ifdef __cplusplus
extern "C" {
#endif
int setjmp(jmp_buf buffer);
void longjmp(jmp_buf buffer, int value);
#ifdef __cplusplus
}
#endif
#endif
