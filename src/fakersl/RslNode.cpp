// RslNode.cpp : nodes on rw::Frame. As in the original: a node is marked as changed, its LTM is computed when somebody
// asks for it. The list of the changed frames of librw is not used: at the begin of a camera it would compute the LTMs
// earlier than the original does, and the game changes matrices without marking the node.
#include "rsllib.h"
#include "native.h"

inline void
MarkChanged(RslNode *node)
{
	node->root->object.privateFlags |= RslNode::HIERARCHYSYNCLTM;
	node->object.privateFlags |= RslNode::SUBTREESYNCLTM;
}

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
	MarkChanged(node);
	return node;
}

RslNode *
RslNodeCreate()
{
	RslNode *node = RslNode::create();
	node->matrix.flags = node->ltm.flags = 0; // see RslMatrix in rsl.h
	GetNodePlugin(node)->place = HeapPlace(NODE_PLACE);
	return node;
}

RslNode *
RslNodeForAllObjects(RslNode *node, RslObject *(*callback)(RslObject *, void *), void *data)
{
	FORLIST(link, node->objectList)
	if (callback(&rw::ObjectWithFrame::fromFrame(link)->object, data) == nil)
		return node;
	return node;
}

static void
SetHierarchyRoot(RslNode *node, RslNode *root)
{
	node->root = root;
	for (node = node->child; node; node = node->next)
		SetHierarchyRoot(node, root);
}

RslNode *
RslNodeAddChild(RslNode *parent, RslNode *child)
{
	if (child->object.parent)
		RslNodeRemoveChild(child);
	child->next = parent->child;
	parent->child = child;
	child->object.parent = parent;
	child->root = parent->root; // not the nodes under it, as in the original
	MarkChanged(child);
	return parent;
}

RslNode *
RslNodeTransform(RslNode *node, const RslMatrix *matrix, RslOpCombineType op)
{
	RslMatrixTransform(&node->matrix, matrix, op);
	MarkChanged(node);
	return node;
}

RslNode *
RslNodeRotate(RslNode *node, const RslV3 *axis, float angle, RslOpCombineType op)
{
	RslMatrixRotate(&node->matrix, axis, angle, op);
	MarkChanged(node);
	return node;
}

RslNode *
RslNodeScale(RslNode *node, const RslV3 *scale, RslOpCombineType op)
{
	RslMatrixScale(&node->matrix, scale, op);
	MarkChanged(node);
	return node;
}

RslNode *
RslNodeRemoveChild(RslNode *child)
{
	RslNode *parent = RslNodeGetParent(child);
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
	MarkChanged(child);
	return child;
}

// The objects stay without a node. (In the original those of a whole tree keep a pointer to freed memory)
static void
DetachObjects(RslNode *node)
{
	FORLIST(link, node->objectList)
	rw::ObjectWithFrame::fromFrame(link)->object.parent = nil;
	node->objectList.init();
}

bool
RslNodeDestroy(RslNode *node)
{
	if (node->object.parent)
		RslNodeRemoveChild(node);
	for (RslNode *child = node->child; child; child = child->next) {
		child->object.parent = nil;
		SetHierarchyRoot(child, child); // otherwise it points to freed memory
		MarkChanged(child);
	}
	DetachObjects(node);
	node->object.privateFlags = 0; // it is in no list of librw
	node->destroy();
	return true;
}

static void
PrepareDestroy(RslNode *node)
{
	DetachObjects(node);
	node->object.privateFlags = 0;
	for (node = node->child; node; node = node->next)
		PrepareDestroy(node);
}

bool
RslNodeDestroyTree(RslNode *node)
{
	PrepareDestroy(node);
	node->destroyHierarchy();
	return true;
}

void
RslObjectHasNodeSetNode(void *obj, RslNode *node)
{
	rw::ObjectWithFrame *object = (rw::ObjectWithFrame *)obj;
	if (object->object.parent)
		object->inFrame.remove();
	object->object.parent = node;
	if (node) {
		node->objectList.add(&object->inFrame);
		MarkChanged(node);
	}
}

static void
FinishDuplicate(RslNode *node)
{
	RslTAnimTree *tree = rw::HAnimHierarchy::get(node);
	if (tree) {
		RslTAnimTreeInitFrames(tree);
#ifndef GTA_VCS
		const uint32 sizes[3] = { 0x5C + (uint32)tree->interpolator->maxInterpKeyFrameSize * tree->numNodes,
			0x40 * (uint32)tree->numNodes,
			8 * (uint32)tree->numNodes }; // RslTAnimTree, its matrices and RslTAnimNodeInfo of the original
#else /* GTA_VCS */
		const uint32 sizes[3] = { 0x38 + (uint32)tree->interpolator->maxInterpKeyFrameSize * tree->numNodes,
			0x40 * (uint32)tree->numNodes,
			8 * (uint32)tree->numNodes }; // RslTAnimTree, its matrices and RslTAnimNodeInfo of the original
#endif /* GTA_VCS */
		for (int32 i = 0; i < 3; i++)
			GetNodePlugin(node)->treePlace[i] = HeapPlace(sizes[i]);
	}
	for (node = node->child; node; node = node->next)
		FinishDuplicate(node);
}

// The children come in the opposite order, in librw as in the original. root of each old node leads to the new one
// until Rsl_NodePurgeDuplicate
RslNode *
Rsl_NodeDuplicateAndLinkDuplicates(RslNode *oldNode)
{
	RslNode *node = oldNode->cloneAndLink();
	if (node) {
		node->inDirtyList.remove(); // see above
		node->object.privateFlags &= ~(RslNode::HIERARCHYSYNC | RslNode::SUBTREESYNCOBJ);
		MarkChanged(node);
		FinishDuplicate(node);
	}
	return node;
}

void
Rsl_NodePurgeDuplicate(RslNode *node)
{
	node->purgeClone();
}

int32
RslNodeDirty(const RslNode *node)
{
	return node->root->object.privateFlags & RslNode::HIERARCHYSYNCLTM;
}

static void
SyncTree(RslNode *node, int32 flags)
{
	while (node) {
		int32 nodeFlags = flags | node->object.privateFlags;
		if (nodeFlags & RslNode::SUBTREESYNCLTM) {
			RslMatrixMultiply(&node->ltm, &node->matrix, &RslNodeGetParent(node)->ltm);
			node->object.privateFlags &= ~RslNode::SUBTREESYNCLTM;
		}
		SyncTree(node->child, nodeFlags);
		node = node->next;
	}
}

RslMatrix *
RslNodeGetLTM(RslNode *node)
{
	RslNode *root = node->root;
	int32 flags = root->object.privateFlags;
	if (flags & RslNode::HIERARCHYSYNCLTM) {
		if (flags & RslNode::SUBTREESYNCLTM)
			RslMatrixCopy(&root->ltm, &root->matrix);
		SyncTree(root->child, flags);
		root->object.privateFlags = flags & ~(RslNode::HIERARCHYSYNCLTM | RslNode::SUBTREESYNCLTM);
	}
	return &node->ltm;
}
