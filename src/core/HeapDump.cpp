#include "types.h"
#include "varargs.h"

extern "C" int vsprintf(char *buffer, const char *format, va_list args);
extern "C" int puts(const char *string);

static char gHeapDumpText[256]; // 0x633450, size and name ours
void
HeapDumpPrintf(const char *format, ...) // 0x3561B8
{
	va_list args;
	va_start(args, format);
	vsprintf(gHeapDumpText, format, args);
	va_end(args);
	puts(gHeapDumpText);
}
