/* What the three C files of Sony's DMA debugger share: GifCheck.c, DmaCheck.c and DebugText.c. File and names ours */
#ifndef SONYDEBUG_H
#define SONYDEBUG_H

typedef signed int int32;
typedef unsigned char uint8;
typedef unsigned int uint32;
typedef unsigned int size_t;

#define nil 0
#define false 0
#define true 1

int printf(const char *format, ...);
int puts(const char *string);
int sprintf(char *to, const char *format, ...);
size_t strlen(const char *s);
char *strcat(char *to, const char *from);
int strcmp(const char *a, const char *b);
char *strchr(const char *s, int c);
char *strstr(const char *s, const char *what);
void *memmove(void *to, const void *from, size_t size);
void Exit(int code); // 0x3838C0, of the kernel library

#define ESC "\x1B"
// with the line of the original
#define DEBUG_ERROR(line, text) \
	{ \
		printf("Line %d: ", line); \
		printf text; \
		printf("\n"); \
		Exit(1); \
	}

enum { DEBUG_FATAL = 2, DEBUG_EXIT = 4, DEBUG_WARNING = 8 }; // kinds and results of DebugMessage
enum { FIELD_NAME, FIELD_VALUE, FIELD_LINE }; // types of DEBUG_addField

int32 DebugAddLine(char *text);
int32 DebugMessage(int32 number, int32 kind, const char *text);
void DEBUG_addField(uint32 type, char *line, char *format, ...);
extern char gDebugInitError[256]; // 0x6600E8, the size is not known

#endif
