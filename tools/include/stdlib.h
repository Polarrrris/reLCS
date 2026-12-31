#ifndef PS2_STDLIB_H
#define PS2_STDLIB_H
#include <stddef.h>
#define EXIT_FAILURE 1
#define RAND_MAX 0x7FFFFFFF
#ifdef __cplusplus
extern "C" {
#endif
void exit(int status);
void srand(unsigned int seed);
double strtod(const char *s, char **end);
unsigned long strtoul(const char *s, char **end, int base);
#ifdef __cplusplus
}
#endif
#endif
