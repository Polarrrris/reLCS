#include "illegalcopy.h"
#include "modelinfo.h"
#include "streaming.h"
#include "heap.h"
#include "camera.h"
#ifdef LCS_LIBRW
#include "native.h"
#endif
RslElement *RslElementDuplicate(RslElement *element);
RslElement *RslElementSetNode(RslElement *element, RslNode *node);
RslNode *RslNodeCreate();
void LoadResource(RslElement *element);

RslElement *
CSimpleModelInfo::GetElementFromDistance(float dist)
{
	if (m_elements == nil)
		return nil;
	int i = 0;
	if (m_flags & FLAG_IS_DAMAGED)
		i = m_flags & FLAG_FIRST_DAMAGED;
	for (; i < m_numElements; i++)
		if (dist < m_lodDistances[i] * TheCamera.LODDistMultiplier)
			return m_elements[i];
	return nil;
}

float
CSimpleModelInfo::GetLargestLodDistance()
{
	if ((m_flags & FLAG_FIRST_DAMAGED) == 0 || m_flags & FLAG_IS_DAMAGED)
		return m_lodDistances[m_numElements - 1] * TheCamera.LODDistMultiplier;
	return m_lodDistances[(m_flags & FLAG_FIRST_DAMAGED) - 1] * TheCamera.LODDistMultiplier;
}

RslElement *
CSimpleModelInfo::GetLastElement(float dist)
{
	if (m_elements == nil)
		return nil;
	int n = m_numElements - 1;
	if ((m_flags & FLAG_FIRST_DAMAGED) != 0 && !(m_flags & FLAG_IS_DAMAGED))
		n = (m_flags & FLAG_FIRST_DAMAGED) - 1;
	if (dist < m_lodDistances[n] * TheCamera.LODDistMultiplier)
		return m_elements[n];
	return nil;
}

RslObject *
CSimpleModelInfo::CreateInstance(RslMatrix *matrix)
{
	if (m_elements == nil || m_elements[0] == nil)
		return nil;
	RslElement *element = RslElementDuplicate(m_elements[0]);
	RslNode *node = RslNodeCreate();
	*RslNodeGetMatrix(node) = *matrix;
	RslElementSetNode(element, node);
	CStreaming::RegisterInstance(element, nil);
	return (RslObject *)element;
}

RslObject *
CSimpleModelInfo::CreateInstance()
{
	if (m_elements == nil || m_elements[0] == nil)
		return nil;
	RslElement *element = RslElementDuplicate(m_elements[0]);
	RslElementSetNode(element, RslNodeCreate());
	CStreaming::RegisterInstance(element, nil);
	return (RslObject *)element;
}

void
CSimpleModelInfo::LoadModel(void *atomics, const void *chunk)
{
	m_chunk = (void *)chunk;
#ifndef LCS_LIBRW
	m_elements = (RslElement **)atomics;
#else
	m_elements = NativeElements(atomics, m_numElements);
#endif
	CStreaming::RegisterPointer(&m_chunk, 2, true);
	CStreaming::RegisterPointer(&m_elements, 2, true);
	for (uint32 i = 0; i < m_numElements; i++) {
		LoadResource(m_elements[i]);
		CStreaming::RegisterElement(m_elements[i], nil);
	}
}

void
CSimpleModelInfo::DeleteRslObject()
{
	if (m_elements) {
		if (m_chunk == nil) {
			DebugPrintf("ERROR! TRYING TO DELETE A NON CHUNKED MODEL!\n");
			return;
		}
		CStreaming::UnregisterPointer(&m_elements, 2);
		for (uint32 i = 0; i < m_numElements; i++)
			CStreaming::UnregisterElement(m_elements[i], nil);
#ifdef LCS_LIBRW
		DestroyNativeElements(m_elements, m_numElements);
#endif
		DeleteChunk();
		RemoveTexListRef();
		if (GetAnimFileIndex() != -1)
			CAnimManager::RemoveAnimBlockRef(GetAnimFileIndex());
		m_elements = nil;
	}
}

RslObject *
CSimpleModelInfo::GetRslObject()
{
	return m_elements ? (RslObject *)m_elements[0] : nil;
}

namespace base {
class cRelocatableChunkClassInfo {
public:
	uint8 unk_0[4 * sizeof(void *)];
	cRelocatableChunkClassInfo(const char *name, const void *instance, int size);
};
}
// registers the class so that the vtable pointers inside a loaded resource chunk can be set.
// Not solved: ours also registers a destructor call for sInstance, the original (2e9648) has none
static CSimpleModelInfo sInstance;
static base::cRelocatableChunkClassInfo sClassInfo("CSimpleModelInfo", &sInstance, 0x24);
