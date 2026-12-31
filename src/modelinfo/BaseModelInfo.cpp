#include "illegalcopy.h"
#include "modelinfo.h"
#include "streaming.h"
#include "heap.h"
CBaseModelInfo::CBaseModelInfo(ModelInfoType type)
{
	m_type = type;
	m_num2dEffects = 0;
	m_bOwnsColModel = false;
	m_colModel = nil;
	m_2dEffectsID = -1;
	m_objectId = -1;
	m_texlistSlot = -1;
	m_refCount = 0;
	m_chunk = nil;
	m_nameKey = 0;
	m_nextUsed[0] = nil;
	m_nextUsed[1] = nil;
}

void
CBaseModelInfo::Shutdown()
{
	DeleteCollisionModel();
	DeleteRslObject();
	DeleteChunk();
	m_2dEffectsID = -1;
	m_num2dEffects = 0;
	m_texlistSlot = -1;
}

void
CBaseModelInfo::DeleteCollisionModel()
{
	if (m_colModel && m_bOwnsColModel)
		delete m_colModel;
	m_colModel = nil;
}

void
CBaseModelInfo::SetTexList(const char *name)
{
	m_texlistSlot = CTexListStore::FindTexListSlot(name);
	if (m_texlistSlot == -1)
		m_texlistSlot = CTexListStore::AddTexListSlot(name);
}

void
CBaseModelInfo::ClearTexList()
{
	m_texlistSlot = -1;
}
int
CBaseModelInfo::GetNumTexListRefs()
{
	return CTexListStore::GetNumRefs(m_texlistSlot);
}
void
CBaseModelInfo::AddTexListRef()
{
	CTexListStore::AddRef(m_texlistSlot);
}
void
CBaseModelInfo::AddTexListRefGu()
{
	CTexListStore::AddRefGu(m_texlistSlot);
}
void
CBaseModelInfo::RemoveTexListRef()
{
	CTexListStore::RemoveRef(m_texlistSlot);
}
void
CBaseModelInfo::RemoveTexListRefGu()
{
	CTexListStore::RemoveRefGu(m_texlistSlot);
}

void
CBaseModelInfo::AddRef()
{
	m_refCount++;
	AddTexListRef();
}

void
CBaseModelInfo::RemoveRef()
{
	if (m_refCount > 0) {
		m_refCount--;
		RemoveTexListRef();
	}
}

void
CBaseModelInfo::SetModelName(const char *name)
{
	m_nameKey = CKeyGen::GetUppercaseKey(name);
}

void
CBaseModelInfo::DeleteChunk()
{
	if (m_chunk) {
		CStreaming::UnregisterPointer(&m_chunk, 2);
		cSmallHeap::msInstance.Free(m_chunk);
		m_chunk = nil;
	}
}
