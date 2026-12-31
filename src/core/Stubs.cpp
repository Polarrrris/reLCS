// Functions that are empty (or nearly) in the PS2 version, and others of a line or two that stand alone. Addresses at
// the functions; the names unk_... and those marked are ours. The files they belong to are not known
#include "camera.h"
#include "entity.h"
#include "debug.h"
#include "heap.h"
#include "display.h"
#include "animation.h"
#include "effect2d.h"
#include "modelinfo.h"
#include "volatileram.h"
#include "singleton.h"
#include "animblend.h"
#include "game.h"
#include "texlist.h"
#include "varargs.h"

// output for the developers. Error, debug and debugstub are three separate empty functions
void
debug(const char *format, ...)
{
	PC_ONLY(__builtin_va_list a; __builtin_va_start(a, format); PlatformDebugPrint(format, a); __builtin_va_end(a);)
}  // 0x104530
int
DebugPrintf(const char *format, ...)
{
	PC_ONLY(__builtin_va_list a; __builtin_va_start(a, format); PlatformDebugPrint(format, a); __builtin_va_end(a);)
	return 0;
} // 0x104BA0
void
Error(const char *format, ...)
{
	PC_ONLY(__builtin_va_list a; __builtin_va_start(a, format); PlatformDebugPrint(format, a); __builtin_va_end(a);)
}  // 0x1530B0
void
debugstub(const char *format, ...)
{
} // 0x192AA8, name ours

void
CMemoryHeap::RegisterMemPointer(void *ptr)
{
} // 0x1CC5B0
void
CMemoryHeap::PushMemId(int32 id)
{
}  // 0x1CC5B8
void
CMemoryHeap::PopMemId()
{
}    // 0x1CC5C0

static int16 numDebugLines = 0; // 0x3D9DC8, name ours, never read
void
DebugInitTextBuffer()
{
	numDebugLines = 0;
} // 0x1F2EA8
void
unk_1F2EB0()
{
}
void
unk_18B718(int32)
{
}
void
unk_1CAF28()
{
}
void
unk_1CAF30()
{
}
void
unk_1CC5D0()
{
}
void
unk_2E2A58()
{
}
void
unk_325C98()
{
	uint8 unused[0x20];
}

// 0x18A0F8, one function in the original; two names are in use here
void
AnimBlockRemoved(int32 animBlock)
{
}
void
RemoveAnimBlockReference(int32 animBlock)
{
}

bool
CCam::unk_2999d0()
{
	return false;
}
bool
DefaultElementGroupVisibilityCB(RslElementGroup *group)
{
	return true;
} // 0x2D7A10

// For the version for the developers' machine: other data from the memory card
bool
FileExistsOnMemCard(uint32 id)
{
	uint8 unused[0x100];
	return false;
} // 0x18A330

RslTexture *
RslTextureDestroyDispList(RslTexture *texture, void *data)
{
	return texture;
} // 0x3506A8

extern "C" const char *
GetNodeNodeName(RslNode *node) // 0x2BA220
{
	if (RslNodeGetName(node))
		return RslNodeGetName(node);
	return "";
}

RslElement *
RslSkinElementSetTAnimTree(RslElement *element, RslTAnimTree *tree) // 0x333850
{
	RslElementSetTAnimTree(element, tree);
	return element;
}

void
RsSetScreenOffset(int32 x, int32 y)
{
	SetPictureOffset(x, y);
} // 0x100448

void
SetTexture(C_Texture *texture, float scale)
{
	gGSDevice.SetTextureStage(texture, 0, 0);
} // 0x3506C0

void
MainMemoryFreeAligned(void *p)
{
	cMainMemoryManager::Instance()->Free(p);
} // 0x1CC628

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

void
EnableAlphaBlending(int32 on)
{
	SetPrimitiveBits(0, 0x40, on);
} // 0x200760
void
EnableTextureMapping(int32 on)
{
	SetPrimitiveBits(0, 0x10, on);
} // 0x200788

// loads the first modules of the second processor (0x112E60, SDK level: left out). mode 2: from the DVD
extern "C" void InitIOPModules(int32 mode, int32 reset, const char *directory, int32 unk);
extern int32 gModulesFromHost; // 0x3D91FC, name ours
void
unk_146F10()
{
	InitIOPModules(2, gModulesFromHost ^ 1, "MODULES", 0);
}
void
unk_146F48()
{
	DebugPrintf("****PS2 PLACEHOLDER : %s****\n", "CFileMgr::InitCd()");
}

int32 FindCdFile(const char *name, const char **entryName, uint32 *sector, uint32 *size); // 0x2E60F8
bool
FindCdImage(const char *name, uint32 *offset, uint32 *size)
{
	return FindCdFile(name, nil, offset, size) != 0;
} // 0x146F80

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int32 gModulesFromHost; // 0x3D91FC
