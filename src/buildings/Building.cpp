// Building.cpp
#include "illegalcopy.h"
#include "pools.h"
#include "modelinfo.h"
#include "streaming.h"
#include "world.h"
#include "game.h"

CBuilding::CBuilding()
{
	m_type = ENTITY_TYPE_BUILDING;
	SetUsesCollision(true);
}

CBuilding::~CBuilding() {}
void
CBuilding::operator delete(void *p)
{
	CPools::GetBuildingPool()->Delete((CBuilding *)p);
}

void
CBuilding::ReplaceWithNewModel(int32 id)
{
	DeleteRslObject();

	if (CModelInfo::GetModelInfo(m_modelIndex)->GetNumRefs() == 0)
		CStreaming::RemoveModel(m_modelIndex);
	m_modelIndex = id;

	if (bIsBIGBuilding == true && (m_level == LEVEL_GENERIC || m_level == CGame::currLevel))
		CStreaming::RequestModel(id, STREAMFLAGS_DONT_REMOVE);
	CWorld::Remove(this);
	CWorld::Add(this);
}

bool
IsBuildingPointerValid(CBuilding *building)
{
	if (building == nil)
		return false;
	if (building->GetIsATreadable()) {
		int32 index = CPools::GetTreadablePool()->GetJustIndex_NoFreeAssert((CTreadable *)building);
		return index >= 0 && index <= CPools::GetTreadablePool()->GetSize();
	} else {
		int32 index = CPools::GetBuildingPool()->GetJustIndex_NoFreeAssert(building);
		return index >= 0 && index <= CPools::GetBuildingPool()->GetSize();
	}
}

namespace base {
class cRelocatableChunkClassInfo {
public:
	uint8 unk_0[4 * sizeof(void *)];
	cRelocatableChunkClassInfo(const char *name, const void *instance, int size);
};
}
// for the address of the virtual table in relocatable chunks
static CBuilding sInstance; // 60bea0
static base::cRelocatableChunkClassInfo sClassInfo("CBuilding", &sInstance, 0x60); // 60bf00
