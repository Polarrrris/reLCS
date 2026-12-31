// Treadable.cpp (0x2b7110-0x2b7298)
#include "pools.h"

CTreadable::CTreadable() {}
CTreadable::~CTreadable() {}
void
CTreadable::operator delete(void *p)
{
	CPools::GetTreadablePool()->Delete((CTreadable *)p);
}

namespace base {
class cRelocatableChunkClassInfo {
public:
	uint8 unk_0[4 * sizeof(void *)];
	cRelocatableChunkClassInfo(const char *name, const void *instance, int size);
};
}
// for the address of the virtual table in relocatable chunks
static CTreadable sInstance; // 60b850
static base::cRelocatableChunkClassInfo sClassInfo("CTreadable", &sInstance, 0x60); // 60b8b0
