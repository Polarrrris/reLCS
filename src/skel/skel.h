// What the files of the platform layer (src/skel) share. The game itself only sees platform.h
// pc links all of them; pc-ref all without SDL (Sdl*.cpp, EmptyDevice.cpp, Situation.cpp), pc/platform_window.cpp
// stands in for them there. LCS_SDL is set for pc. Two clocks. Virtual (pc-ref, and pc with LCS_CLOCK=virtual): time
// goes on only where the game waits (PlatformWait, DelayThread, looking at the disc), so every run is the same and
// nothing really waits. Real: gNow follows the clock of this machine, who waits sleeps.
#pragma once
#undef NULL // from the headers of the C library
#include "types.h"
#include "window.h"
#ifdef LCS_LIBRW // the headers of the C library come with librw
#include <string.h>
#else
extern "C" {
char *strstr(const char *, const char *);
char *strrchr(const char *, int);
}
#endif
extern "C" {
int printf(const char *, ...);
int fprintf(struct _IO_FILE *, const char *, ...);
int snprintf(char *, size_t, const char *, ...);
char *getenv(const char *);
void exit(int) __attribute__((noreturn));
void abort() __attribute__((noreturn));
char *strcat(char *, const char *);
char *strdup(const char *);
int strncmp(const char *, const char *, size_t);
int memcmp(const void *, const void *, size_t);
#ifdef _WIN32 // those of its own library do not know every format
#define vsnprintf __mingw_vsnprintf
#define vfprintf __mingw_vfprintf
#define vsscanf __mingw_vsscanf
#else
extern struct _IO_FILE *stdout, *stderr;
#endif
int fflush(struct _IO_FILE *);
}
const uint64 CYCLES_PER_VBLANK = 2460049; // 59.94 pictures a second
extern uint64 gNow;  // virtual time in cycles
extern bool gRealTime;  // which clock; set before the game starts
void PlatformAdvance(
	uint64 cycles); // waits: time goes on by so much (real: at least); vertical blanks and the end of disc reads happen
void PlatformSpend(
	uint64 cycles); // something was done that takes the PS2 so long. Real: nobody waits, the time is looked up
void PlatformWait(); // until the next event (beginning or end of a vertical blank)

// Disc: DiscFiles.cpp
// Where the time of a long tick went, in microseconds. Replay.cpp sets it to 0 and writes it to the log (LCS_RATE)
struct sStops {
	uint64 disc, sound, models, textures;
	uint32 numReads, numModels, numTextures, longestRead;
}; // disc: how long the game waited for reads; longestRead: in the background
extern sStops gStops;
uint64 StopClock();
// The state of a small device (Linux): once a second a look, for the log a mean since the last time. DeviceState.cpp
double ThreadTime(); // ms that this thread was really working
void DeviceLook();
const char *DeviceState();
void DiscInit(const char *directory, const char *second); // second: nil or LCS_DATA2
void DiscUpdate(); // finishes reads whose time has come
void DiscRpc(uint32 function, const void *send, void *receive);
// Sound: Sound.cpp, the library in audio/
const char *DiscPath(const char *name); // a file of the disc on this machine, nil: not there
void SoundInit(const char *directory);
void SampleRpc(uint32 function, const void *send, void *receive);
void StreamRpc(uint32 function, const void *send, void *receive);
// Pads: Input.cpp. The state is the script of LCS_PAD or, without a script, what WindowPad gives
void PadScriptInit(const char *file);
void LeavePicture(); // after each picture: ends the program when SELECT and START are held

void CardDirectory(const char *path); // CardFiles.cpp
void CardPicture();
bool CardIsWriting(); // a file is open for writing
// Pictures
struct sDmaPiece { // what one tag of a chain sends
	const uint32 *tag; // the tag itself; its second half (tag + 2, 8 bytes) is sent before the data when tagSent. nil:
					   // a transfer without chain
	bool tagSent;
	const uint32 *data;
	uint32 numQuads; // 16 bytes each
};
// As long as src/rsl is in the program: pc/platform_dma.cpp reads the chains. The only place that sees what is to be
// drawn: pc/platform_display.cpp. channel: 0 vector unit 0, 1 vector unit 1 (all pictures), 2 graphics chip
void ReceiveDisplayList(const sDmaPiece *pieces, int32 numPieces, int32 channel);
void PictureList(const sDmaPiece *pieces, int32 numPieces,
	int32 channel); // pc/platform_picture.cpp (pc-ref): draws them when LCS_PNG or LCS_GSREC is set
void PictureEnd(); // the same
struct sDisplayStats {
	uint32 lists, pieces, quads, vifCodes, programStarts, gifTags, imageQuads, errors;
}; // since the last picture
extern sDisplayStats gDisplayStats;
bool IsOurMemory(const void *p, uint32 size);
extern uint32 gNumPictures; // Program.cpp
// Trace.cpp, for tests
void TraceInit();
void TracePicture();
void TestScriptInit(); // TestScript.cpp
void TestScriptPicture(); // called when the game reads the first pad: outside of the drawing, in both programs at the
						  // same point
void TraceRpc(uint32 server, uint32 function, const uint32 *send, int32 size);
void TraceExit();
