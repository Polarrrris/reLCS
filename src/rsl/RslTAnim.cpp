// 0x3332D8 - 0x333844: RslTAnim (RpHAnim of RenderWare)
#include "animblend.h"
#include "rsllib.h"

struct RslSkin {
	int32 numBones;
	uint8 unk_4[8];
	RslMatrix *skinToBoneMatrices;
}; // only the start

RslSkin *
RslSkinGeometryGetSkin(RslGeometry *geometry)
{
	return geometry->skin;
}
int32
RslSkinGetNumBones(RslSkin *skin)
{
	return skin->numBones;
}

RslTAnimTree *
RslTAnimTreeCreate(int32 numNodes, uint32 *nodeFlags, int32 *nodeIDs, RslTAnimTreeFlag flags, int32 maxKeyFrameSize)
{
	int32 i;

	if ((uint32)maxKeyFrameSize < sizeof(RslTAnimInterpFrame))
		maxKeyFrameSize = sizeof(RslTAnimInterpFrame);
	RslTAnimTree *tree = (RslTAnimTree *)new uint8[sizeof(RslTAnimTree) + maxKeyFrameSize * numNodes];
	memset(tree, 0, sizeof(RslTAnimTree));
	tree->keyFrameSize = sizeof(RslTAnimInterpFrame);
	tree->maxKeyFrameSize = maxKeyFrameSize;
	tree->flags = flags;
	tree->numNodes = numNodes;
	tree->parentNode = nil;
	if ((flags & 2) == 0) // 2: rpHANIMHIERARCHYNOMATRICES
		tree->matrixArray = (RslMatrix *)new uint8[numNodes * sizeof(RslMatrix)];
	else
		tree->matrixArray = nil;
	tree->nodeInfo = (RslTAnimNodeInfo *)new uint8[numNodes * sizeof(RslTAnimNodeInfo)];
	for (i = 0; i < numNodes; i++) {
		tree->nodeInfo[i].node = nil;
		if (nodeIDs)
			tree->nodeInfo[i].nodeID = nodeIDs[i];
		tree->nodeInfo[i].nodeIndex = i;
		if (nodeFlags)
			tree->nodeInfo[i].flags = nodeFlags[i];
		RslTAnimInterpFrame *frame = (RslTAnimInterpFrame *)((uint8 *)(tree + 1) + i * tree->keyFrameSize);
		RslQuat *q = &frame->q;
		q->imag.x = 0.0f;
		q->imag.y = 0.0f;
		q->imag.z = 0.0f;
		q->real = 1.0f;
		frame->t.x = frame->t.y = frame->t.z = 0.0f;
	}
	tree->parentTree = tree;
	return tree;
}

RslTAnimAnimation *
RslTAnimAnimationCreate(int32 typeID, int32 numFrames, int32 flags, float duration)
{
	RslTAnimAnimation *anim =
		(RslTAnimAnimation *)new uint8[numFrames * sizeof(RslTAnimInterpFrame) + sizeof(RslTAnimAnimation)];
	anim->numFrames = numFrames;
	anim->duration = duration;
	anim->flags = flags;
	anim->frames = (RslTAnimInterpFrame *)(anim + 1);
	return anim;
}

RslTAnimTree *
RslTAnimTreeDestroy(RslTAnimTree *tree)
{
	delete[] (uint8 *)tree->matrixArray;
	delete[] (uint8 *)tree->nodeInfo;
	delete[] (uint8 *)tree;
	return nil;
}

RslMatrix *
RslTAnimTreeGetMatrixArray(RslTAnimTree *tree)
{
	return tree->matrixArray;
}

int32
RslTAnimIDGetIndex(RslTAnimTree *tree, int32 id)
{
	RslTAnimNodeInfo *info;
	for (info = tree->nodeInfo; info != tree->nodeInfo + tree->numNodes; info++)
		if (info->nodeID == id)
			return info - tree->nodeInfo;
	return 0; // not -1 as in RenderWare
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
RslTAnimFrameToMatrix(RslTAnimInterpFrame *frame, RslMatrix *m)
{
	RslQuatConvertToMatrix(&frame->q, m);
	m->pos = frame->t;
}

int32
RslTAnimTreeUpdateMatrices(RslTAnimTree *tree)
{
	int32 i;
	RslMatrix *stack[32];
	RslMatrix root;
	RslMatrix **sp;
	RslMatrix *parent = &root;
	RslTAnimInterpFrame *frame;
	RslTAnimNodeInfo *info;
	RslMatrix *matrix;
	RslMatrix m;

	if (tree->parentNode && RslObjectGetParent(tree->parentNode)) {
		RslNode *node = RslObjectGetParent(tree->parentNode);
		if (!RslNodeDirty(node)) {
			root = *RslNodeGetLTM(node);
		} else {
			root = *RslNodeGetMatrix(node);
			for (node = RslObjectGetParent(node); node; node = RslObjectGetParent(node)) {
				m = root;
				RslMatrixMultiply(&root, &m, RslNodeGetMatrix(node));
			}
		}
	} else {
		RslMatrixSetIdentity(&root);
	}

	sp = &stack[1];
	frame = (RslTAnimInterpFrame *)(tree + 1);
	info = tree->nodeInfo;
	matrix = tree->matrixArray;
	for (i = 0; i < tree->numNodes; i++) {
		RslTAnimFrameToMatrix(frame, &m);
		RslMatrixMultiply(matrix, &m, parent);
		RslNode *node = info->node;
		if (node) {
			RslMatrixCopy(&node->modelling, &m);
			RslMatrixCopy(&node->ltm, matrix);
			node->object.privateFlags &= ~2;
		}
		switch (info->flags & 3) {
		case 0: parent = matrix; break;
		case 1: // pop
			parent = *--sp;
			break;
		case 2: // push
			*sp++ = parent;
			parent = matrix;
			break;
		}
		frame++;
		matrix++;
		info++;
	}
	return 1;
}

RslTAnimAnimation *
RslTAnimAnimationDestroy(RslTAnimAnimation *anim)
{
	delete[] (uint8 *)anim;
	return nil;
}

RslMatrix *
RslSkinGetSkinToBoneMatrices(RslSkin *skin)
{
	return skin->skinToBoneMatrices;
}

RslTAnimTree *
RslTAnimFrameGetTree(RslNode *node)
{
	return node->tree;
}

int32
RslTAnimTreeSetCurrentAnim(RslTAnimTree *tree, RslTAnimAnimation *anim)
{
	tree->currentAnim = anim;
	return 1;
}

RslTAnimTree *
RslSkinElementGetTAnimTree(const RslElement *element)
{
	return element->animTree;
}

RslElement *
RslSkinElementSetTAnimTree(RslElement *element, RslTAnimTree *tree) // 0x333850
{
	RslElementSetTAnimTree(element, tree);
	return element;
}
