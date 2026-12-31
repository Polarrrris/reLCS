// The output module of Sony's DMA debugger (0x2F37E0-0x2F4494): warnings, errors and fields go to a buffer, with
// colours by escape sequences. Only the dump of GIF tags and the check of DMA chains use it, and nothing in the
// released game calls those. The name of DEBUG_addField is in the program, the others are ours
#include "sonydebug.h"

void *MainMemoryAllocateAligned2(uint32 alignment, uint32 size);
void MainMemoryFree2(void *p);

extern const char _ctype_[];
#define isdigit(c) ((_ctype_ + 1)[c] & 4)

// The part of stdarg.h that is needed: in this ABI all optional arguments lie one after another on the stack, 8 bytes
// each
typedef void *va_list;
#define va_start(list, last) (list = (va_list)((char *)__builtin_next_arg(last) - (8 - __builtin_args_info(2)) * 8))
#define va_arg(list, type) (list = (va_list)((char *)list + 8), *(type *)((char *)list - 8))
#define va_end(list)

enum { MAX_WARNING_MASKS = 100, MIN_LINE_WIDTH = 26, MAX_WARNINGS = 25, FIELD_WIDTH = 24 };

int32 gDebugInitialised = 0; // 0x3D7DC8
int32 gNumWarningMasks = 0; // 0x3D7DCC, -1: no warnings
char *gDebugBuffer = nil; // 0x3D7DD0
int32 gDebugScroll = 1;  // 0x3D7DD4
static int32 gDebugLineWidth;  // 0x3D9AD8
static int32 gDebugNoColours;  // 0x3D9ADC
static int32 gDebugMaxErrors;  // 0x3D9AE0
static int32 gWarningsAreErrors; // 0x3D9AE4
static int32 gNumDebugErrors;  // 0x3D9AE8
static int32 gNumDebugWarnings; // 0x3D9AEC
static int32 gWarningMasks[MAX_WARNING_MASKS]; // 0x62E580
static char gDebugMessage[1024]; // 0x62E710
static char *gDebugOut;  // 0x3D9AF0, end of the text in the buffer
char gDebugInitError[256]; // 0x6600E8, the size is not known
int32 gDebugBufferSize;  // 0x3DA18C, in KB

void DebugReset(void);

// A number in the options
int32
DebugReadNumber(const char *text, const char *option)
{
	int32 number = 0;
	sprintf(gDebugInitError, "Invalid debug initialisation string at '%s'!", option);
	if (!isdigit(*text))
		DEBUG_ERROR(184, (gDebugInitError));
	while (isdigit(*text)) {
		number = number * 10 + (*text - '0');
		text++;
	}
	return number;
}

// Options: -w no warnings, -L<n> width of a line, -E<n> number of errors before it stops, -W<n> leave out warning n,
// -We warnings are errors, -B<n> size of the buffer in KB, -noscroll, -nocols
void
DebugInit(const char *options)
{
	const char *p;

	if (gDebugBuffer)
		MainMemoryFree2(gDebugBuffer);
	gNumDebugErrors = 0;
	gNumDebugWarnings = 0;
	gDebugMaxErrors = 6;
	gWarningsAreErrors = 0;
	gNumWarningMasks = 0;
	gDebugLineWidth = 100;
	gDebugNoColours = 0;
	gDebugBufferSize = 100;
	gDebugScroll = 1;
	if (options) {
		if (strstr(options, "-w"))
			gNumWarningMasks = -1;
		p = strstr(options, "-L");
		if (p) {
			gDebugLineWidth = DebugReadNumber(p + 2, "-L");
			if (gDebugLineWidth < MIN_LINE_WIDTH && gDebugLineWidth != 0)
				DEBUG_ERROR(221, ("Invalid debug initialisation, Line Width too small (must be >25)!"));
		}
		p = strstr(options, "-E");
		if (p)
			gDebugMaxErrors = DebugReadNumber(p + 2, "-E");
		p = options;
		while ((p = strstr(p, "-W")) != nil) {
			p += 2;
			if (*p == '\0')
				DEBUG_ERROR(233, ("Invalid debug initialisation string at '-W'!"));
			if (*p == 'e')
				gWarningsAreErrors = 1;
			else {
				int32 mask = DebugReadNumber(p, "-W");
				if (gNumWarningMasks >= MAX_WARNING_MASKS)
					DEBUG_ERROR(241, ("Invalid initialisation string at '-W'! Too many warning masks!"));
				gWarningMasks[gNumWarningMasks++] = mask;
			}
		}
		p = strstr(options, "-B");
		if (p) {
			gDebugBufferSize = DebugReadNumber(p + 2, "-B");
			if (gDebugBufferSize == 0)
				DEBUG_ERROR(249, ("Invalid parameter for buffer size (-B)! Must be a number > 0"));
		}
		if (strstr(options, "-noscroll"))
			gDebugScroll = 0;
		if (strstr(options, "-nocols"))
			gDebugNoColours = 1;
	}
	gDebugBuffer = (char *)MainMemoryAllocateAligned2(4, gDebugBufferSize * 1024);
	if (gDebugBuffer == nil)
		DEBUG_ERROR(265, ("ERROR in Debug module! Could not allocate output buffer"));
	gDebugInitialised = 1;
	DebugReset();
}

// Takes the escape sequences out of the text if colours are not wanted
void
DebugRemoveColours(char *text)
{
	char *to;

	if (gDebugNoColours) {
		to = text;
		while (*text) {
			if (*text == '\x1B') {
				text++;
				do
					;
				while (*text++ != 'm');
			} else
				*to++ = *text++;
		}
		*to = '\0';
	}
}

void
DebugNotInitialised(void)
{
	DebugInit("-S");
	puts(
		ESC "[41m" ESC "[30m" ESC
			"[5mWARNING WARNING: An attempt was made to use the DEBUG module without initialising it first!" ESC "[0m");
	puts(
		ESC "[41m" ESC "[30m" ESC
			"[5mWARNING WARNING: An attempt was made to use the DEBUG module without initialising it first!" ESC "[0m");
}

void
DebugReset(void)
{
	if (!gDebugInitialised)
		DebugNotInitialised();
	gDebugBuffer[0] = '\0';
	gDebugOut = gDebugBuffer;
}

// Appends a line to the buffer; when it is full, the oldest 20 lines go
int32
DebugAddLine(char *text)
{
	int32 length;
	char *from;
	int32 lines;

	if (!gDebugInitialised)
		DebugNotInitialised();
	DebugRemoveColours(text);
	length = strlen(text);
	if (gDebugOut + length + 100 > gDebugBuffer + gDebugBufferSize * 1024) {
		if (!gDebugScroll) {
			strcat(gDebugOut, "\n\n" ESC "[41m" ESC "[30m" ESC "[5mDEBUG MODULE - OUTPUT BUFFER FULL" ESC "[0m\n");
			return DEBUG_EXIT;
		}
		from = gDebugBuffer;
		lines = 20;
		do {
			if (lines <= 0)
				break;
			if (*from++ == '\n')
				lines--;
		} while (from < gDebugOut);
		if (lines > 0 || from >= gDebugOut)
			from = gDebugOut;
		memmove(gDebugBuffer, from, strlen(from) + 1);
		gDebugOut = gDebugBuffer + strlen(gDebugBuffer);
		if (gDebugOut + length + 100 > gDebugBuffer + gDebugBufferSize * 1024)
			DEBUG_ERROR(353, ("Error - could not fit string into Output Buffer, even after scrolling."));
	}
	strcat(gDebugOut, text);
	strcat(gDebugOut, ESC "[0m\n");
	gDebugOut += strlen(gDebugOut);
	return 0;
}

// A warning or an error with its number. Returns the kind, with DEBUG_EXIT when there have been too many
int32
DebugMessage(int32 number, int32 kind, const char *text)
{
	int32 result = kind;
	int32 i;

	if (!gDebugInitialised)
		DebugNotInitialised();
	if (result == DEBUG_WARNING) {
		if (gNumWarningMasks == -1)
			return 0;
		for (i = 0; i < gNumWarningMasks; i++)
			if (gWarningMasks[i] == number)
				return 0;
		sprintf(gDebugMessage, ESC "[43m" ESC "[30m" ESC "[5mwarning (%d) : %s" ESC "[0m", number, text);
		if (gWarningsAreErrors) {
			if (++gNumDebugErrors > gDebugMaxErrors) {
				puts(ESC "[41m" ESC "[30m" ESC
						 "[5mDMAdebug - too many errors (treating warnings as errors), exiting." ESC "[0m");
				result = kind | DEBUG_EXIT;
			}
		} else if (++gNumDebugWarnings > MAX_WARNINGS) {
			puts(ESC "[41m" ESC "[30m" ESC "[5mDMAdebug - too many warnings, exiting." ESC "[0m");
			result = kind | DEBUG_EXIT;
		}
	} else {
		sprintf(gDebugMessage, ESC "[41m" ESC "[30m" ESC "[5mERROR (%d) : %s" ESC "[0m", number, text);
		if (++gNumDebugErrors > gDebugMaxErrors) {
			puts(ESC "[41m" ESC "[30m" ESC "[5mDMAdebug - too many errors, exiting." ESC "[0m");
			result |= DEBUG_EXIT;
		}
	}
	DebugRemoveColours(gDebugMessage);
	return result | DebugAddLine(gDebugMessage);
}

// Length on the screen, without the escape sequences
int32
DebugLength(const char *text)
{
	int32 length = strlen(text);
	while (*text) {
		if (*text == '\x1B') {
			do {
				text++;
				length--;
			} while (*text != 'm');
			length--;
		}
		text++;
	}
	return length;
}

// The next % that is not doubled
char *
DebugFindFormat(char *text)
{
	for (;;) {
		char *p = (char *)strchr(text, '%');
		if (p == nil)
			return nil;
		if (p[1] != '%')
			return p;
		text = p + 2;
	}
}

// Appends the name or a value of a field to the text of a line. The arguments are printed one by one, since they can be
// only words
void
DEBUG_addField(uint32 type, char *line, char *format, ...)
{
	char text[1024];
	va_list args;
	char *p, *out;
	int32 number = 0, length;

	va_start(args, format);
	for (p = format; *p; p++)
		if (*p == '%') {
			if (p[1] == '%')
				p++;
			else
				number++;
		}
	p = format;
	out = text;
	if (number == 0)
		sprintf(text, p);
	else {
		for (; number > 0; number--) {
			int32 value = va_arg(args, int32);
			char *next;
			if (number != 1) {
				next = DebugFindFormat(p);
				if (next == nil)
					DEBUG_ERROR(519, ("Logic error - should have found at least 1 '%%'\n"));
				next = DebugFindFormat(next + 1);
				if (next == nil)
					DEBUG_ERROR(522, ("Logic error - should have found at least 2 '%%'\n"));
				*next = '\0';
			} else
				next = nil;
			out += sprintf(out, p, value);
			if (next) {
				*next = '%';
				p = next;
			}
		}
	}
	va_end(args);

	p = line + strlen(line);
	switch (type) {
	case FIELD_NAME:
		length = FIELD_WIDTH - DebugLength(text);
		strcat(p, text);
		while (length-- > 0)
			strcat(p, " ");
		strcat(p, ":");
		break;
	case FIELD_VALUE:
		while (p > line && *p != '\n')
			p--;
		if (*p == '\n')
			p++;
		length = DebugLength(p);
		length += DebugLength(text);
		if (gDebugLineWidth != 0 && length > gDebugLineWidth && DebugLength(p) > MIN_LINE_WIDTH - 1)
			strcat(p, "\n                        :");
		strcat(p, " ");
		strcat(p, text);
		break;
	case FIELD_LINE:
		if (p > line && p[-1] != '\n')
			strcat(p, "\n");
		strcat(p, "                        : ");
		strcat(p, text);
		break;
	default: DEBUG_ERROR(580, ("LOGIC ERROR in DEBUG_addField - this type does not exist."));
	}
}
