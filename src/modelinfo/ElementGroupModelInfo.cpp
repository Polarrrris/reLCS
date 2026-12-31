// CElementGroupModelInfo (CClumpModelInfo in Vice City)
#include "illegalcopy.h"
#include "animblend.h"
#include "visibility.h"
#ifdef LCS_LIBRW
#include "native.h"
#endif

void
CElementGroupModelInfo::DeleteRslObject()
{
	if (m_group) {
		CStreaming::UnregisterElementGroup(m_group);
		CStreaming::UnregisterPointer(&m_group, 2);
#ifdef LCS_LIBRW
		RslElementGroupDestroy(m_group);
#endif
		DeleteChunk();
		m_group = nil;
		RemoveTexListRef();
		if (GetAnimFileIndex() != -1)
			CAnimManager::RemoveAnimBlockRef(GetAnimFileIndex());
	}
}

static RslElement *
SetHierarchyForSkinAtomic(RslElement *element, void *data) // 0x26CAC8, name of Vice City
{
	RslSkinElementSetTAnimTree(element, (RslTAnimTree *)data);
	return nil;
}

RslObject *
CElementGroupModelInfo::CreateInstance(RslMatrix *matrix)
{
	if (m_group == nil)
		return nil;
	RslElementGroup *group = (RslElementGroup *)CreateInstance();
	*RslNodeGetMatrix((RslNode *)RslObjectGetParent(group)) = *matrix;
	CStreaming::RegisterInstance(group);
	return (RslObject *)group;
}

RslObject *
CElementGroupModelInfo::CreateInstance()
{
	if (m_group == nil)
		return nil;
	RslElementGroup *group = RslElementGroupDuplicate(m_group);
	if (IsElementGroupSkinned(group)) {
		RslTAnimTree *tree = GetAnimTreeFromElementGroup(group);
		RslElementGroupForAllElements(group, SetHierarchyForSkinAtomic, tree);
		RslTAnimTreeSetCurrentAnim(tree, TAnimAnimationCreateForTree(tree));
		RslTAnimTreeSetFlags(tree, 0x3000); // rpHANIMHIERARCHYUPDATEMODELLINGMATRICES | UPDATELTMS
	}
	return (RslObject *)group;
}

void
CElementGroupModelInfo::SetAnimFile(const char *file)
{
	if (strcasecmp(file, "null") == 0)
		return;
	m_animFileName = new char[strlen(file) + 1];
	strcpy(m_animFileName, file);
}

void
CElementGroupModelInfo::ConvertAnimFileIndex()
{
	if (m_animFileIndex != -1) {
		int32 index = CAnimManager::GetAnimationBlockIndex(m_animFileName);
		delete[] m_animFileName;
		m_animFileIndex = index;
	}
}

RslNode *
FindNodeFromIdCB(RslNode *node, void *data) // 0x26CCD0, name of Vice City
{
	RslObjectIdAssociation *assoc = (RslObjectIdAssociation *)data;
	if (assoc->id != CVisibilityComponents::GetNodeTreeId(node)) {
		RslNodeForAllChildren(node, FindNodeFromIdCB, assoc);
		return assoc->node ? nil : node;
	}
	assoc->node = node;
	return nil;
}

RslNode *
CElementGroupModelInfo::FillNodeArrayCB(RslNode *node, void *data)
{
	int32 id = CVisibilityComponents::GetNodeTreeId(node);
	RslNode **nodes = (RslNode **)data;
	if (id > 0)
		nodes[id] = node;
	RslNodeForAllChildren(node, FillNodeArrayCB, data);
	return node;
}

RslNode *
CElementGroupModelInfo::GetNodeFromId(RslElementGroup *group, int32 id)
{
	RslObjectIdAssociation assoc;
	assoc.id = id;
	assoc.node = nil;
	RslNodeForAllChildren((RslNode *)RslObjectGetParent(group), FindNodeFromIdCB, &assoc);
	return assoc.node;
}

void
CElementGroupModelInfo::FillNodeArray(RslElementGroup *group, RslNode **nodes)
{
	RslNodeForAllChildren((RslNode *)RslObjectGetParent(group), FillNodeArrayCB, nodes);
}

#ifdef LCS_LIBRW
void
CElementGroupModelInfo::LoadModel(void *group, const void *chunk)
{
	cNativeReader reader(group);
	SetGroup(reader.Group(group), chunk);
}

void
CElementGroupModelInfo::SetGroup(RslElementGroup *group, const void *chunk)
#else
void
CElementGroupModelInfo::LoadModel(void *group, const void *chunk)
#endif
{
	m_chunk = (void *)chunk;
	m_group = (RslElementGroup *)group;
	LoadResource(m_group);
	CStreaming::RegisterPointer(&m_chunk, 2, true);
	CStreaming::RegisterElementGroup(m_group);
	CStreaming::RegisterPointer(&m_group, 2, true);
}

namespace base {
class cRelocatableChunkClassInfo {
public:
	uint8 unk_0[4 * sizeof(void *)];
	cRelocatableChunkClassInfo(const char *name, const void *instance, int size);
};
}
// see SimpleModelInfo.cpp
static CElementGroupModelInfo sInstance; // 43ab08
static base::cRelocatableChunkClassInfo sClassInfo("CElementGroupModelInfo", &sInstance, 0x24); // 43ab38

RslObject *
CElementGroupModelInfo::GetRslObject()
{
	return (RslObject *)m_group;
}
int
CElementGroupModelInfo::GetAnimFileIndex()
{
	return m_animFileIndex;
}
