// The part of skel.h that knows no header of the game: for files that include SDL or librw (their C headers and types.h
// do not go together)
#pragma once
const unsigned long long CYCLES_PER_MS =
	147456; // of the bus; the timers and the cycle counter of the game are in this unit
void PlatformFail(const char *format, ...)
	__attribute__((noreturn)); // something the platform layer does not know: message and abort
void PlatformLog(const char *format, ...);

// Floats: outside of the game (SDL, librw, C library, pc/gs) the processor rounds as usual. Every call that goes there
// stands behind a sNormalFloats
#ifdef __arm__
enum { FLOATS_NORMAL = 0, FLOATS_PS2 = 0x01C00000 }; // FPSCR: denormals are 0, toward zero
inline unsigned int
FloatMode()
{
	return __builtin_arm_get_fpscr();
}
inline void
SetFloatMode(unsigned int mode)
{
	__builtin_arm_set_fpscr(mode);
}
#elif defined(__aarch64__)
enum { FLOATS_NORMAL = 0, FLOATS_PS2 = 0x01C00000 }; // FPCR: the same bits
inline unsigned int
FloatMode()
{
	return __builtin_aarch64_get_fpcr();
}
inline void
SetFloatMode(unsigned int mode)
{
	__builtin_aarch64_set_fpcr(mode);
}
#else
enum { FLOATS_NORMAL = 0x1F80, FLOATS_PS2 = 0xFFC0 }; // MXCSR: FTZ, toward zero, no exceptions, DAZ
inline unsigned int
FloatMode()
{
	return __builtin_ia32_stmxcsr();
}
inline void
SetFloatMode(unsigned int mode)
{
	__builtin_ia32_ldmxcsr(mode);
}
#endif
struct sNormalFloats {
	unsigned int old;
	sNormalFloats() : old(FloatMode()) { SetFloatMode(FLOATS_NORMAL); }
	~sNormalFloats() { SetFloatMode(old); }
};

// The window: SdlWindow.cpp (pc) or pc/platform_window.cpp (pc-ref: no window)
struct sPadState {
	unsigned short buttons;
	unsigned char leftX, leftY, rightX, rightY;
}; // buttons as libpad gives them, 1 = pressed; sticks 0-255, 128 = middle
void WindowInit();
// a picture is complete: show it (when the render layer has not done it), take the events. Ends the program when the
// window was closed
void WindowPicture();
void WindowExit(); // before the program ends
void WindowQuit(); // as if the player had closed the window
// keyboard, mouse and game controllers as one pad. again: as the last time. false: nothing there
bool WindowPad(int port, sPadState *state, bool again);
unsigned short WindowControllers(); // buttons held on the game controllers alone
void WindowShake(int port, bool small, unsigned char large); // the two motors of the pad
unsigned long long WindowClock(); // real time in cycles, from any start
void WindowSleep(unsigned long long cycles);
void PlatformResume(); // Kernel.cpp: the program has stood still, the real clock goes on from here
void SoundExit(); // Sound.cpp
void PlatformExit(int code) __attribute__((noreturn)); // Program.cpp
