// DummyObject.cpp
#include "object.h"

CDummyObject::CDummyObject() {}

CDummyObject::CDummyObject(CObject *obj)
{
	SetModelIndexNoCreate(obj->GetModelIndex());
	if (obj->m_rslObject)
		AttachToRslObject(obj->m_rslObject);
	obj->DetachFromRslObject();
	m_level = obj->m_level;
	m_area = obj->m_area;
}

CDummyObject::~CDummyObject() {}

namespace base {
class cRelocatableChunkClassInfo {
public:
	uint8 unk_0[4 * sizeof(void *)];
	cRelocatableChunkClassInfo(const char *name, const void *instance, int size);
};
}
// see SimpleModelInfo.cpp
static CDummyObject sInstance;
static base::cRelocatableChunkClassInfo sClassInfo("CDummyObject", &sInstance, 0x60);
