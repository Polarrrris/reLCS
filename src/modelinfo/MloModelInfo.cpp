// CMloModelInfo (0x2b9c28-0x2b9ce8): name from the string of the relocatable chunk class; nothing else of the class is
// in the executable
#include "modelinfo.h"

class CMloModelInfo : public CElementGroupModelInfo {
public:
	CMloModelInfo() : CElementGroupModelInfo(MITYPE_MLO) {}
};

namespace base {
class cRelocatableChunkClassInfo {
public:
	uint8 unk_0[4 * sizeof(void *)];
	cRelocatableChunkClassInfo(const char *name, const void *instance, int size);
};
}
// see SimpleModelInfo.cpp
static CMloModelInfo sInstance; // 60bde0
static base::cRelocatableChunkClassInfo sClassInfo("CMloModelInfo", &sInstance, 0x24); // 60be18
