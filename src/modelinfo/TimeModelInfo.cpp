// CTimeModelInfo (0x146510-0x1465CC): only the instance for the chunks and the destructor of the base class stand here
#include "modelinfo.h"
#include "animblend.h"

namespace base {
class cRelocatableChunkClassInfo {
public:
	uint8 unk_0[4 * sizeof(void *)];
	cRelocatableChunkClassInfo(const char *name, const void *instance, int size);
};
}

static CTimeModelInfo sInstance; // 0x3F97D8, for the address of the virtual table in relocatable chunks
static base::cRelocatableChunkClassInfo sClassInfo("CTimeModelInfo", &sInstance, 0x24); // 0x3F9820
