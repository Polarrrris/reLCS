#ifndef PS2_STDIO_H
#define PS2_STDIO_H
#include <stddef.h>
typedef struct FILE {
	unsigned char *_p; // the next character
	int _r; // how many are left in the buffer
} FILE;
struct _reent {
	int _errno;
	FILE *_stdin, *_stdout, *_stderr;
};
#define stdin (_impure_ptr->_stdin)
#define stdout (_impure_ptr->_stdout)
#define stderr (_impure_ptr->_stderr)
#define EOF (-1)
#define BUFSIZ 1024
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#ifdef __cplusplus
extern "C" {
#endif
extern struct _reent *_impure_ptr;
int __srget(FILE *f);
#define getc(f) (--(f)->_r < 0 ? __srget(f) : (int)(*(f)->_p++))
FILE *fopen(const char *name, const char *mode);
int fclose(FILE *f);
size_t fread(void *data, size_t size, size_t count, FILE *f);
size_t fwrite(const void *data, size_t size, size_t count, FILE *f);
char *fgets(char *s, int size, FILE *f);
int fputs(const char *s, FILE *f);
int ungetc(int c, FILE *f);
int fprintf(FILE *f, const char *format, ...);
int fscanf(FILE *f, const char *format, ...);
int sprintf(char *to, const char *format, ...);
int feof(FILE *f);
int ferror(FILE *f);
void clearerr(FILE *f);
int fflush(FILE *f);
int fseek(FILE *f, long offset, int from);
long ftell(FILE *f);
#ifdef __cplusplus
}
#endif
#endif
