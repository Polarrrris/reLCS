// RslTAnim.cpp : skeletons on rw::HAnimHierarchy and rw::Animation. The matrices are computed as in the original, with
// its order of the operations
#include "rsllib.h"
#include "native.h"
#include <vector>

void
RslTAnimTreeInitFrames(RslTAnimTree *tree) // name ours: librw leaves them unset
{
	tree->interpolator->currentInterpKeyFrameSize = sizeof(RslTAnimInterpFrame);
	for (int32 i = 0; i < tree->numNodes; i++) {
		RslTAnimInterpFrame *frame = RslTAnimTreeGetFrame(tree, i);
		memset(frame, 0, sizeof(*frame));
		frame->q.real = 1.0f;
	}
}

RslTAnimTree *
#ifndef GTA_VCS
RslTAnimTreeCreate(int32 numNodes, uint32 *nodeFlags, int32 *nodeIDs, RslTAnimTreeFlag flags, int32 maxKeyFrameSize)
#else /* GTA_VCS */
RslTAnimTreeCreate(int32 numNodes, uint32 *nodeFlags, int32 *nodeIDs, RslTAnimTreeFlag flags)
#endif /* GTA_VCS */
{
#ifndef GTA_VCS
	if ((uint32)maxKeyFrameSize < sizeof(RslTAnimInterpFrame))
		maxKeyFrameSize = sizeof(RslTAnimInterpFrame);
	RslTAnimTree *tree = RslTAnimTree::create(numNodes, (int32 *)nodeFlags, nodeIDs, flags, maxKeyFrameSize);
#else /* GTA_VCS */
	RslTAnimTree *tree =
		RslTAnimTree::create(numNodes, (int32 *)nodeFlags, nodeIDs, flags, sizeof(RslTAnimInterpFrame));
#endif /* GTA_VCS */
	RslTAnimTreeInitFrames(tree);
	return tree;
}

RslTAnimTree *
RslTAnimTreeDestroy(RslTAnimTree *tree)
{
	tree->destroy();
	return nil;
}

struct sAnimationPlace {
	RslTAnimAnimation *animation;
	void *place;
}; // rw::Animation has no plugins. They are few: one for each person
static std::vector<sAnimationPlace> gAnimationPlaces;

RslTAnimAnimation *
RslTAnimAnimationCreate(int32 typeID, int32 numFrames, int32 flags, float duration)
{
	RslTAnimAnimation *anim =
		RslTAnimAnimation::create(rw::AnimInterpolatorInfo::find(typeID), numFrames, flags, duration);
	sAnimationPlace entry = { anim, HeapPlace(numFrames * sizeof(RslTAnimInterpFrame) + 0x14) };
	gAnimationPlaces.push_back(entry);
	return anim;
}

RslTAnimAnimation *
RslTAnimAnimationDestroy(RslTAnimAnimation *anim)
{
	for (size_t i = 0; i < gAnimationPlaces.size(); i++)
		if (gAnimationPlaces[i].animation == anim) {
			FreeHeapPlace(gAnimationPlaces[i].place);
			gAnimationPlaces[i] = gAnimationPlaces.back();
			gAnimationPlaces.pop_back();
			break;
		}
	anim->destroy();
	return nil;
}

RslMatrix *
RslTAnimTreeGetMatrixArray(RslTAnimTree *tree)
{
	return tree->matrices;
}
RslTAnimTree *
RslTAnimFrameGetTree(RslNode *node)
{
	return RslTAnimTree::get(node);
}
int32
RslTAnimTreeSetCurrentAnim(RslTAnimTree *tree, RslTAnimAnimation *anim)
{
	tree->interpolator->currentAnim = anim;
	return 1;
} // the frames stay as they are

int32
RslTAnimIDGetIndex(RslTAnimTree *tree, int32 id)
{
	int32 i = tree->getIndex(id);
	return i < 0 ? 0 : i; // not -1 as in RenderWare
}

int32
RslTAnimTreeUpdateMatrices(RslTAnimTree *tree)
{
	RslMatrix *stack[32];
	RslMatrix **sp = &stack[1];
	RslMatrix root, m;
	RslMatrix *parent = &root;

	RslNode *node = tree->parentFrame ? RslNodeGetParent(tree->parentFrame) : nil;
	if (node == nil)
		RslMatrixSetIdentity(&root);
	else if (!RslNodeDirty(node))
		root = *RslNodeGetLTM(node);
	else {
		root = *RslNodeGetMatrix(node);
		for (node = RslNodeGetParent(node); node; node = RslNodeGetParent(node)) {
			m = root;
			RslMatrixMultiply(&root, &m, RslNodeGetMatrix(node));
		}
	}

	RslMatrix *matrix = tree->matrices;
	RslTAnimNodeInfo *info = tree->nodeInfo;
	for (int32 i = 0; i < tree->numNodes; i++, matrix++, info++) {
		RslTAnimInterpFrame *frame = RslTAnimTreeGetFrame(tree, i);
		RslQuatConvertToMatrix(&frame->q, &m);
		m.pos = frame->t;
		RslMatrixMultiply(matrix, &m, parent);
		if (info->frame) {
			info->frame->matrix = m;
			info->frame->ltm = *matrix;
			info->frame->object.privateFlags &= ~RslNode::SUBTREESYNCLTM;
		}
		switch (info->flags & 3) {
		case 0: parent = matrix; break;
		case RslTAnimTree::POP: parent = *--sp; break;
		case RslTAnimTree::PUSH:
			*sp++ = parent;
			parent = matrix;
			break;
		}
	}
	return 1;
}

RslElement *
RslSkinElementSetTAnimTree(RslElement *element, RslTAnimTree *tree)
{
	RslElementSetTAnimTree(element, tree);
	return element;
}
