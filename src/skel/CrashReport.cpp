// What a player's log.txt says when the program crashes: why, and which functions were running. Windows and Linux.
// The program always lies at the same addresses, and the packages keep the names of the functions, so the program of
// the same version turns the addresses into names:
//   addr2line -f -C -e reVCS 0x4a5f3c ...        (reVCS.exe: x86_64-w64-mingw32-addr2line)
// Nothing here takes memory or uses the C library's output: both may be what is broken
#include <stdio.h>
#ifdef _WIN32
#include <signal.h>
#include <windows.h>
#else
#include <link.h>
#include <signal.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>
#include <unwind.h>
#endif
extern unsigned int gNumPictures;
#ifdef GTA_VCS
static const char PROGRAM[] = "reVCS";
#else
static const char PROGRAM[] = "reLCS";
#endif
typedef unsigned long long Address;
const int MAX_PLACES = 48;

static void
Write(const char *text, unsigned int length)
{
#ifdef _WIN32
	DWORD done;
	WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), text, length, &done, nullptr);
#else
	if (write(1, text, length) < 0)
		return;
#endif
}

struct Line { // one line of the log
	char text[400];
	unsigned int length = 0;
	Line &operator<<(const char *s)
	{
		while (*s && length < sizeof(text) - 1)
			text[length++] = *s++;
		return *this;
	}
	Line &Number(Address n, unsigned int base)
	{
		char digits[24];
		int i = sizeof(digits) - 1;
		digits[i] = 0;
		do
			digits[--i] = "0123456789abcdef"[n % base];
		while (n /= base);
		return *this << (base == 16 ? "0x" : "") << digits + i;
	}
	~Line()
	{
		text[length++] = '\n';
		Write(text, length);
	}
};

// The file that a place belongs to, without its folder, and where the place is in it. nullptr: none, for example after
// a jump to 0
static const char *
Module(Address place, Address &base, char *room, unsigned int size)
{
#ifdef _WIN32
	HMODULE module;
	if (place < 0x10000 ||
		!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			(LPCSTR)place, &module))
		return nullptr;
	base = module == GetModuleHandleA(nullptr) ? 0 : (Address)module;
	if (base == 0)
		return PROGRAM;
	room[GetModuleFileNameA(module, room, size - 1)] = 0;
	const char *name = strrchr(room, '\\');
	return name ? name + 1 : room;
#else
	struct Search {
		Address place, base;
		const char *name;
	} search = { place, 0, nullptr };
	dl_iterate_phdr(
		[](dl_phdr_info *info, size_t, void *data) -> int {
			Search &s = *(Search *)data;
			for (int i = 0; i < info->dlpi_phnum; i++) {
				const ElfW(Phdr) &part = info->dlpi_phdr[i];
				if (part.p_type == PT_LOAD && s.place - info->dlpi_addr - part.p_vaddr < part.p_memsz) {
					s.base = info->dlpi_addr;
					s.name = info->dlpi_name && *info->dlpi_name ? info->dlpi_name : PROGRAM;
					return 1;
				}
			}
			return 0;
		},
		&search);
	base = search.base;
	if (search.name == nullptr)
		return nullptr;
	const char *name = strrchr(search.name, '/');
	return name ? name + 1 : search.name;
#endif
}

static void
Place(int number, Address place) // "#3 reVCS 0x4a5f3c", "#4 libvulkan_radeon.so +0x1234"
{
	char room[300];
	Address base = 0;
	const char *module = Module(place, base, room, sizeof(room));
	Line line;
	line << "  #";
	line.Number(number, 10) << " " << (module ? module : "?") << (base ? " +" : " ");
	line.Number(place - base, 16);
}

#ifdef _WIN32
static void
Places(CONTEXT context)
{
	for (int i = 0; i < MAX_PLACES; i++) {
		Place(i, context.Rip);
		DWORD64 base, frame;
		void *data;
		if (RUNTIME_FUNCTION *function = RtlLookupFunctionEntry(context.Rip, &base, nullptr))
			RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, context.Rip, function, &context, &data, &frame, nullptr);
		else { // a function that calls no other, or a jump to nowhere: the way back lies on top of the stack
			MEMORY_BASIC_INFORMATION memory;
			if (!VirtualQuery((void *)context.Rsp, &memory, sizeof(memory)) || memory.State != MEM_COMMIT ||
				(memory.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
				break;
			context.Rip = *(DWORD64 *)context.Rsp;
			context.Rsp += 8;
		}
		if (context.Rip == 0)
			break;
	}
}

static LONG WINAPI
Crashed(EXCEPTION_POINTERS *e)
{
	static LONG before;
	const EXCEPTION_RECORD &r = *e->ExceptionRecord;
	if (InterlockedExchange(&before, 1) == 0) {
		{
			Line line;
			line << "\nCRASH ";
			line.Number(r.ExceptionCode, 16);
			if (r.ExceptionCode == EXCEPTION_ACCESS_VIOLATION && r.NumberParameters >= 2) {
				line << (r.ExceptionInformation[0] == 0  ? " (reading "
						: r.ExceptionInformation[0] == 1 ? " (writing "
														 : " (running ");
				line.Number(r.ExceptionInformation[1], 16) << ")";
			} else if (r.ExceptionCode == EXCEPTION_STACK_OVERFLOW)
				line << " (stack overflow)";
			line << " picture ";
			line.Number(gNumPictures, 10);
		}
		Places(*e->ContextRecord);
	}
	TerminateProcess(GetCurrentProcess(), r.ExceptionCode);
	return EXCEPTION_EXECUTE_HANDLER;
}

static void
Aborted(int) // PlatformFail has said why
{
	CONTEXT context;
	RtlCaptureContext(&context);
	{
		Line line;
		line << "\nCRASH (gave up) picture ";
		line.Number(gNumPictures, 10);
	}
	Places(context);
	TerminateProcess(GetCurrentProcess(), 3);
}

__attribute__((constructor(101))) static void
CrashReportInit() // before the constructors of the game
{
	setvbuf(stdout, nullptr, _IONBF, 0); // nothing that was printed gets lost. There are no line buffers on Windows
	ULONG room = 32768;
	SetThreadStackGuarantee(&room); // something is left after a stack overflow
	SetUnhandledExceptionFilter(Crashed);
	signal(SIGABRT, Aborted);
}
#else
struct sWalk {
	Address start;
	int number;
	bool found;
};
static _Unwind_Reason_Code
Step(_Unwind_Context *context, void *data)
{
	sWalk &walk = *(sWalk *)data;
	Address place = _Unwind_GetIP(context);
	if (!walk.found)
		walk.found = place == walk.start; // first come this file and the system's call of it
	else if (place)
		Place(walk.number++, place);
	return walk.number < MAX_PLACES ? _URC_NO_REASON : _URC_END_OF_STACK;
}

static char gStack[65536];
static void
Crashed(int signal, siginfo_t *info, void *data)
{
	static int before;
	const mcontext_t &m = ((ucontext_t *)data)->uc_mcontext;
	if (__atomic_exchange_n(&before, 1, __ATOMIC_SEQ_CST) == 0) {
		struct sigaction plain = {};
		plain.sa_handler = SIG_DFL;
		sigaction(SIGALRM, &plain, nullptr);
		alarm(5); // should this hang, for example because a library was just being loaded
#if defined(__aarch64__)
		const unsigned long place = m.pc, back = m.regs[30];
#elif defined(__arm__)
		const unsigned long place = m.arm_pc, back = m.arm_lr;
#elif defined(__x86_64__)
		const unsigned long place = m.gregs[REG_RIP], *back = (unsigned long *)m.gregs[REG_RSP];
#else
		const unsigned long place = m.gregs[REG_EIP], *back = (unsigned long *)m.gregs[REG_ESP];
#endif
		{
			Line line;
			line << "\nCRASH signal ";
			line.Number(signal, 10);
			line << (signal == SIGSEGV  ? " (memory)"
					: signal == SIGBUS  ? " (bus)"
					: signal == SIGFPE  ? " (arithmetic)"
					: signal == SIGILL  ? " (instruction)"
					: signal == SIGABRT ? " (gave up)"
										: "");
			if (signal == SIGSEGV || signal == SIGBUS) {
				line << " at ";
				line.Number((unsigned long)info->si_addr, 16);
			}
			line << " picture ";
			line.Number(gNumPictures, 10);
		}
		Place(0, place);
		char room[300];
		Address base;
		if (Module(place, base, room, sizeof(room)) ==
			nullptr) { // a jump to nowhere: who called is all that can be found
#if defined(__aarch64__) || defined(__arm__)
			Place(1, back);
#else
			Place(1, *back);
#endif
		} else {
			sWalk walk = { place, 1, false };
			_Unwind_Backtrace(Step, &walk);
		}
	}
	raise(signal); // again, now without this function: the program ends the way it would have
}

__attribute__((constructor(101))) static void
CrashReportInit() // before the constructors of the game
{
	setvbuf(stdout, nullptr, _IOLBF, 4096); // nothing that was printed gets lost
	stack_t stack = {};
	stack.ss_sp = gStack;
	stack.ss_size = sizeof(gStack);
	sigaltstack(&stack, nullptr); // for a stack overflow
	struct sigaction a = {};
	a.sa_sigaction = Crashed;
	a.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_RESETHAND;
	const int signals[] = { SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT, SIGTRAP };
	for (int signal : signals)
		sigaction(signal, &a, nullptr);
}
#endif
