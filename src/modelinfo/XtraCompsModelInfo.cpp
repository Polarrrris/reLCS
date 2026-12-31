// CXtraCompsModelInfo (0x29CE90-0x29CF7C), as in Vice City: parts for changed vehicles, not used by the game. Only the
// instance for the chunks and the virtual functions exist
#include "modelinfo.h"
#include "animblend.h"

namespace base {
class cRelocatableChunkClassInfo {
public:
	uint8 unk_0[4 * sizeof(void *)];
	cRelocatableChunkClassInfo(const char *name, const void *instance, int size);
};
}

class CXtraCompsModelInfo : public CElementGroupModelInfo {
public: // size 0x30
	int32 unk_2C;
	CXtraCompsModelInfo() : CElementGroupModelInfo(MITYPE_XTRACOMPS) { unk_2C = 0; }
	virtual void Shutdown() {}   // 0x29CEB0
	virtual RslObject *CreateInstance() { return nil; } // 0x29CF58
	virtual RslObject *CreateInstance(RslMatrix *matrix)
	{
		return CElementGroupModelInfo::CreateInstance(matrix);
	} // 0x29CE90
};

static CXtraCompsModelInfo sInstance; // 0x43D970
static base::cRelocatableChunkClassInfo sClassInfo("CXtraCompsModelInfo", &sInstance, 0x24); // 0x43D9A0
