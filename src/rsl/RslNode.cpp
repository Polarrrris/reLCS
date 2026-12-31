// Nodes of the renderer library (0x2077a0-0x208270), as RwFrame of RenderWare
#include "rsllib.h"

RslNode *
RslNodeForAllChildren(RslNode *node, RslNode *(*callback)(RslNode *, void *), void *data)
{
	RslNode *child = node->child;
	while (child) {
		RslNode *next = child->next;
		if (callback(child, data) == nil)
			return node;
		child = next;
	}
	return node;
}

RslNode *
RslNodeUpdateObjects(RslNode *node)
{
	node->root->object.privateFlags |= rslHIERARCHYSYNCLTM;
	node->object.privateFlags |= rslSUBTREESYNCLTM;
	return node;
}

RslNode *
RslNodeCreate()
{
	RslNode *node = new RslNode;
	RslObjectInit(&node->object, 0);
	RslLinkListInitialize(&node->objectList);
	RslMatrixSetIdentity(&node->modelling);
	RslMatrixSetIdentity(&node->ltm);
	node->child = nil;
	node->next = nil;
	node->root = node;
	node->unk_9C = -1;
	node->treeId = 0;
	node->tree = nil;
	node->name = 0;
	return node;
}

RslNode *
RslNodeForAllObjects(RslNode *node, RslObject *(*callback)(RslObject *, void *), void *data)
{
	RslLLLink *link = node->objectList.link.next;
	const RslLLLink *end = &node->objectList.link;
	while (link != end) {
		RslLLLink *next = link->next;
		if (callback((RslObject *)((uint8 *)link - 8), data) == nil)
			return node;
		link = next;
	}
	return node;
}

static void
nodeSetHierarchyRoot(RslNode *node, RslNode *root) // 0x2079A0, name after RenderWare's rwSetHierarchyRoot
{
	node->root = root;
	for (node = node->child; node; node = node->next)
		nodeSetHierarchyRoot(node, root);
}

RslNode *
RslNodeAddChild(RslNode *parent, RslNode *child)
{
	if (child->object.parent)
		RslNodeRemoveChild(child);
	child->next = parent->child;
	parent->child = child;
	child->object.parent = parent;
	child->root = parent->root; // not the nodes under it, unlike RenderWare
	RslNodeUpdateObjects(child);
	return parent;
}

RslNode *
RslNodeTransform(RslNode *node, const RslMatrix *matrix, RslOpCombineType op)
{
	RslMatrixTransform(&node->modelling, matrix, op);
	RslNodeUpdateObjects(node);
	return node;
}

RslNode *
RslNodeRotate(RslNode *node, const RslV3 *axis, float angle, RslOpCombineType op)
{
	RslMatrixRotate(&node->modelling, axis, angle, op);
	RslNodeUpdateObjects(node);
	return node;
}

RslNode *
RslNodeScale(RslNode *node, const RslV3 *scale, RslOpCombineType op)
{
	RslMatrixScale(&node->modelling, scale, op);
	RslNodeUpdateObjects(node);
	return node;
}

RslNode *
RslNodeRemoveChild(RslNode *child)
{
	RslNode *parent = child->object.parent;
	RslNode *current = parent->child;
	if (current == child)
		parent->child = child->next;
	else {
		while (current->next != child)
			current = current->next;
		current->next = child->next;
	}
	child->object.parent = nil;
	child->next = nil;
	child->root = child;
	RslNodeUpdateObjects(child);
	return child;
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
DetachTree(RslNode *node) // name ours
{
	RslTAnimTree *tree = node->tree;
	if (tree) {
		for (int32 i = 0; i < tree->numNodes; i++)
			tree->nodeInfo[i].node = nil;
		if (tree->parentNode == node)
			RslTAnimTreeDestroy(tree);
	}
}

bool
RslNodeDestroy(RslNode *node)
{
	DetachTree(node);
	if (node->object.parent)
		RslNodeRemoveChild(node);
	for (RslNode *child = node->child; child; child = child->next)
		child->object.parent = nil;
	for (RslLLLink *link = node->objectList.link.next; link != &node->objectList.link; link = link->next)
		((RslObject *)((uint8 *)link - 8))->parent = nil;
	delete node;
	return true;
}

void
RslObjectHasNodeSetNode(void *obj, RslNode *node)
{
	RslObjectHasNode *object = (RslObjectHasNode *)obj;
	if (object->object.parent)
		RslLinkListRemoveLLLink(&object->link);
	object->object.parent = node;
	if (node) {
		RslLinkListAddLink(&node->objectList, &object->link);
		RslNodeUpdateObjects(node);
	}
}

void
RslObjectHasNodeReleaseNode(void *obj)
{
	RslObjectHasNode *object = (RslObjectHasNode *)obj;
	if (object->object.parent)
		RslLinkListRemoveLLLink(&object->link);
}

void
nodeDestroyRecurseDeInitLeaf(RslNode *node)
{
	DetachTree(node);
}

void
rslNodeDestroyRecurseDestroyLeaf(RslNode *node)
{
	nodeDestroyRecurseDeInitLeaf(node);
	delete node;
}

void
rslNodeDestroyRecurse(RslNode *node)
{
	if (node == nil)
		return;
	RslNode *child = node->child;
	while (child) {
		RslNode *next = child->next;
		rslNodeDestroyRecurse(child);
		child = next;
	}
	rslNodeDestroyRecurseDestroyLeaf(node);
}

bool
RslNodeDestroyTree(RslNode *node)
{
	rslNodeDestroyRecurse(node);
	return true;
}

RslNode *
rslNodeDuplicateRecurse(RslNode *oldNode, RslNode *root)
{
	RslNode *node = new RslNode;
	if (root == nil)
		root = node;
	*node = *oldNode;
	RslNode *child = oldNode->child;
	RslLinkListInitialize(&node->objectList);
	node->object.parent = nil;
	RslMatrixCopy(&node->modelling, &oldNode->modelling);
	oldNode->root = node; // RslElementGroupDuplicate finds the new node there; Rsl_NodePurgeDuplicate sets it back
	node->child = nil;
	node->next = nil;
	node->root = root;
	while (child) {
		RslNode *newChild = rslNodeDuplicateRecurse(child, root);
		if (newChild == nil) {
			RslNodeDestroyTree(node);
			return nil;
		}
		newChild->next = node->child;
		node->child = newChild;
		newChild->object.parent = node;
		child = child->next;
	}
	node->name = oldNode->name;
	node->treeId = oldNode->treeId;
	node->unk_9C = oldNode->unk_9C;

	RslTAnimTree *oldTree = oldNode->tree;
	if (oldTree) {
		RslTAnimTree *tree =
			RslTAnimTreeCreate(oldTree->numNodes, nil, nil, (RslTAnimTreeFlag)oldTree->flags, oldTree->maxKeyFrameSize);
		for (int32 i = 0; i < tree->numNodes; i++) {
			tree->nodeInfo[i].node = nil;
			tree->nodeInfo[i].flags = oldTree->nodeInfo[i].flags;
			tree->nodeInfo[i].nodeIndex = oldTree->nodeInfo[i].nodeIndex;
			tree->nodeInfo[i].nodeID = oldTree->nodeInfo[i].nodeID;
		}
		node->tree = tree;
		tree->parentNode = node;
	}
	return node;
}

RslNode *
Rsl_NodeDuplicateAndLinkDuplicates(RslNode *oldNode)
{
	RslNode *node = rslNodeDuplicateRecurse(oldNode, nil);
	if (node) {
		node->object.privateFlags &= ~rslHIERARCHYSYNCLTM;
		RslNodeUpdateObjects(node);
	}
	return node;
}

void
Rsl_NodePurgeDuplicate(RslNode *node)
{
	RslNode *parent = node->object.parent;
	if (parent)
		nodeSetHierarchyRoot(node, parent->root);
	else
		nodeSetHierarchyRoot(node, node);
}

int32
RslNodeDirty(const RslNode *node)
{
	return node->root->object.privateFlags & rslHIERARCHYSYNCLTM;
}

void
nodeSyncTreeRecurse(RslNode *node, int32 flags)
{
	while (node) {
		int32 nodeFlags = flags | node->object.privateFlags;
		if (nodeFlags & rslSUBTREESYNCLTM) {
			RslMatrixMultiply(&node->ltm, &node->modelling, &node->object.parent->ltm);
			node->object.privateFlags &= ~rslSUBTREESYNCLTM;
		}
		nodeSyncTreeRecurse(node->child, nodeFlags);
		node = node->next;
	}
}

void
Rsl_NodeSyncTreeLTM(RslNode *node)
{
	int32 flags = node->object.privateFlags;
	if (flags & rslSUBTREESYNCLTM)
		RslMatrixCopy(&node->ltm, &node->modelling);
	nodeSyncTreeRecurse(node->child, flags);
	node->object.privateFlags = flags & ~(rslHIERARCHYSYNCLTM | rslSUBTREESYNCLTM);
}

RslMatrix *
RslNodeGetLTM(RslNode *node)
{
	if (node->root->object.privateFlags & rslHIERARCHYSYNCLTM)
		Rsl_NodeSyncTreeLTM(node->root);
	return &node->ltm;
}
