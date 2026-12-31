// CWeaponModelInfo (0x333868-0x3339f0)
#include "modelinfo.h"
#include "animblend.h"

namespace base {
class cRelocatableChunkClassInfo {
public:
	uint8 unk_0[4 * sizeof(void *)];
	cRelocatableChunkClassInfo(const char *name, const void *instance, int size);
};
}

static CWeaponModelInfo sInstance; // for the address of the virtual table in relocatable chunks
static base::cRelocatableChunkClassInfo sClassInfo("CWeaponModelInfo", &sInstance, 0x24);

int32
CWeaponModelInfo::GetWeaponInfo()
{
	return m_weaponId;
}

void
CWeaponModelInfo::SetAnimFile(const char *file)
{
	if (strcasecmp(file, "null") == 0)
		return;
	m_animFileName = new char[strlen(file) + 1];
	strcpy(m_animFileName, file);
}

void
CWeaponModelInfo::ConvertAnimFileIndex()
{
	if (m_animFileIndex != -1) {
		int32 index = CAnimManager::GetAnimationBlockIndex(m_animFileName);
		delete[] m_animFileName;
		m_animFileIndex = index;
	}
}
