// RslAnimBlendElementGroup* (0x145DF8-0x146510) and RslAnimBlendElementGroupUpdateAnimations' group data. Shape after
// animation/RpAnimBlend.cpp of reVC, code from LCS
#include "animblend.h"
#include "visibility.h"
#include "general.h"

AnimBlendNodeData *pNodeDataFound = nil; // 0x3D02D8, after pFrameDataFound

// the same with the name itself; Vice City has only this kind
void
NodeFindByStringCBskin(AnimBlendNodeData *node, void *arg) // 0x145BE0
{
	const char *name = ConvertBoneTag2BoneName(node->nodeID);
	if (name)
		if (!CGeneral::faststricmp((const char *)arg, name))
			pNodeDataFound = node;
}

void
NodeFindByStringCBnonskin(AnimBlendNodeData *node, void *arg) // 0x145CB8
{
	if (!CGeneral::faststricmp((const char *)arg, GetNodeNodeName(node->node)))
		pNodeDataFound = node;
}

AnimBlendNodeData *
RslAnimBlendElementGroupFindNodeByName(RslElementGroup *group, const char *name) // 0x145D88
{
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);
	pNodeDataFound = nil;
	if (IsElementGroupSkinned(group))
		data->ForAllNodes(NodeFindByStringCBskin, (void *)name);
	else
		data->ForAllNodes(NodeFindByStringCBnonskin, (void *)name);
	return pNodeDataFound;
}

void
NodeFindByNameCBskin(AnimBlendNodeData *node, void *arg) // 0x145DF8
{
	const char *name = ConvertBoneTag2BoneName(node->nodeID);
	if (name)
		if (CKeyGen::GetUppercaseKey(name) == (uintptr)arg)
			pNodeDataFound = node;
}

void
NodeFindByNameCBnonskin(AnimBlendNodeData *node, void *arg) // 0x145E48
{
	if (CKeyGen::GetUppercaseKey(GetNodeNodeName(node->node)) == (uintptr)arg)
		pNodeDataFound = node;
}

AnimBlendNodeData *
RslAnimBlendElementGroupFindNode(RslElementGroup *group, const char *name)
{
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);
	pNodeDataFound = nil;
	if (IsElementGroupSkinned(group))
		data->ForAllNodes(NodeFindByNameCBskin, (void *)name);
	else
		data->ForAllNodes(NodeFindByNameCBnonskin, (void *)name);
	return pNodeDataFound;
}

void
NodeFindBoneCB(AnimBlendNodeData *node, void *arg) // 0x145F00
{
	if ((intptr)arg == node->nodeID)
		pNodeDataFound = node;
}

AnimBlendNodeData *
RslAnimBlendElementGroupFindBone(RslElementGroup *group, uint32 bone)
{
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);
	pNodeDataFound = nil;
	data->ForAllNodes(NodeFindBoneCB, (void *)(uintptr)bone);
	return pNodeDataFound;
}

void
FillNodeArrayCBnonskin(AnimBlendNodeData *node, void *arg) // 0x145F48
{
	AnimBlendNodeData **nodes = (AnimBlendNodeData **)arg;
	nodes[CVisibilityComponents::GetNodeTreeId(node->node)] = node;
}

void
RslAnimBlendElementGroupFillNodeArraySkin(RslElementGroup *group, AnimBlendNodeData **nodes) // 0x145F88
{
	int32 i;
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(group);
	for (i = 1; i < 18; i++)
		nodes[i] = &data->nodes[RslTAnimIDGetIndex(tree, ConvertPedNode2BoneTag(i))];
}

void
RslAnimBlendElementGroupFillNodeArray(RslElementGroup *group, AnimBlendNodeData **nodes)
{
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);
	if (IsElementGroupSkinned(group))
		RslAnimBlendElementGroupFillNodeArraySkin(group, nodes);
	else
		data->ForAllNodes(FillNodeArrayCBnonskin, nodes);
}

void
NodeInitCBskin(AnimBlendNodeData *node, void *) // 0x146080
{
	node->flag = 0;
}

void
RslAnimBlendElementGroupInitSkinned(RslElementGroup *group) // 0x146088
{
	RslV3 boneTab[64];
	int32 i, numBones;
	RslTAnimTree *tree;
	AnimBlendNodeData *nodes;
	CAnimBlendElementGroupData *data;

	AllocateAnimBlendElementGroupData(group);
	data = RslElementGroupGetAnimBlend(group);
	numBones = RslSkinGetNumBones(RslSkinGeometryGetSkin(RslElementGetGeometry(GetFirstElement(group))));
	data->SetNumberOfBones(numBones);
	tree = GetAnimTreeFromSkinElementGroup(group);
	memset(boneTab, 0, sizeof(boneTab));
	SkinGetBonePositionsToTable(group, boneTab);
	nodes = data->nodes;
	for (i = 0; i < numBones; i++) {
		int32 id = RslTAnimTreeGetNodeId(tree, i);
		nodes[i].hanimFrame = RslTAnimTreeGetFrame(tree, i);
		nodes[i].nodeID = id;
		nodes[i].resetPos = boneTab[i];
	}
	data->ForAllNodes(NodeInitCBskin, nil);
	data->nodes[0].flag |= AnimBlendNodeData::VELOCITY_EXTRACTION;
}

RslNode *
CountNodesCB(RslNode *node, void *arg) // 0x1461A8
{
	(*(int32 *)arg)++;
	RslNodeForAllChildren(node, CountNodesCB, arg);
	return node;
}

void
NodeInitCBnonskin(AnimBlendNodeData *node, void *) // 0x1461F0
{
	node->flag = 0;
	node->resetPos = RslNodeGetMatrix(node->node)->pos;
	node->nodeID = -1;
}

RslNode *
CollectNodesCB(RslNode *node, void *arg) // 0x146220
{
	AnimBlendNodeData **p = (AnimBlendNodeData **)arg;
	(*p)->node = node;
	(*p)++;
	RslNodeForAllChildren(node, CollectNodesCB, arg);
	return node;
}

void
RslAnimBlendElementGroupInitNonSkinned(RslElementGroup *group) // 0x146270
{
	int32 numNodes = 0;
	AnimBlendNodeData *nodes;
	RslNode *root;
	CAnimBlendElementGroupData *data;

	AllocateAnimBlendElementGroupData(group);
	root = RslObjectGetParent(group);
	data = RslElementGroupGetAnimBlend(group);
	RslNodeForAllChildren(root, CountNodesCB, &numNodes);
	data->SetNumberOfBones(numNodes);
	nodes = data->nodes;
	RslNodeForAllChildren(root, CollectNodesCB, &nodes);
	data->ForAllNodes(NodeInitCBnonskin, nil);
	data->nodes[0].flag |= AnimBlendNodeData::VELOCITY_EXTRACTION;
}

void
RslAnimBlendElementGroupInit(RslElementGroup *group)
{
	if (IsElementGroupSkinned(group))
		RslAnimBlendElementGroupInitSkinned(group);
	else
		RslAnimBlendElementGroupInitNonSkinned(group);
}

bool
RslAnimBlendElementGroupIsInitialized(RslElementGroup *group)
{
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);
	return data && data->numNodes != 0;
}

void
RslAnimBlendElementGroupSetBlendDeltas(RslElementGroup *group, uint32 mask, float delta)
{
	CAnimBlendAssociation *assoc, *next;
	for (assoc = (CAnimBlendAssociation *)RslElementGroupGetAnimBlend(group)->link.next; assoc; assoc = next) {
		next = assoc->next;
		if (mask == 0 || assoc->flags & mask)
			assoc->blendDelta = delta;
	}
}

void
RslAnimBlendElementGroupRemoveAllAssociations(RslElementGroup *group)
{
	RslAnimBlendElementGroupRemoveAssociations(group, 0);
}

void
RslAnimBlendElementGroupRemoveAssociations(RslElementGroup *group, uint32 mask)
{
	CAnimBlendAssociation *assoc, *next;
	if (RslElementGroupGetAnimBlend(group) == nil)
		return;
	for (assoc = (CAnimBlendAssociation *)RslElementGroupGetAnimBlend(group)->link.next; assoc; assoc = next) {
		next = assoc->next;
		if (mask == 0 || assoc->flags & mask)
			delete assoc;
	}
}

CAnimBlendAssociation *
RslAnimBlendElementGroupGetAssociation(RslElementGroup *group, uint32 id)
{
	CAnimBlendAssociation *assoc;
	for (assoc = (CAnimBlendAssociation *)RslElementGroupGetAnimBlend(group)->link.next; assoc; assoc = assoc->next)
		if (assoc->animId == id)
			return assoc;
	return nil;
}

CAnimBlendAssociation *
RslAnimBlendElementGroupGetFirstAssociation(RslElementGroup *group, uint32 mask)
{
	CAnimBlendAssociation *assoc;
	for (assoc = (CAnimBlendAssociation *)RslElementGroupGetAnimBlend(group)->link.next; assoc; assoc = assoc->next)
		if (assoc->flags & mask)
			return assoc;
	return nil;
}

CAnimBlendAssociation *
RslAnimBlendGetNextAssociation(CAnimBlendAssociation *assoc)
{
	return assoc->next;
}

CAnimBlendAssociation *
RslAnimBlendGetNextAssociation(CAnimBlendAssociation *assoc, uint32 mask)
{
	for (assoc = assoc->next; assoc; assoc = assoc->next)
		if (assoc->flags & mask)
			return assoc;
	return nil;
}
