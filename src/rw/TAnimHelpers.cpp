// 0x17C528 - 0x17C9DC: helpers for elements, skins and TAnim trees (RwHelper.cpp in Vice City, "TAnim" is HAnim there)
#include "animblend.h"

RslTexList *RslTexListForAllTextures(const RslTexList *list, RslTexture *(*callback)(RslTexture *, void *), void *data);

static RslElement *
GetFirstElementCallback(RslElement *element, void *data)
{
	*(RslElement **)data = element;
	return nil;
}

RslElement *
GetFirstElement(RslElementGroup *group)
{
	RslElement *element = nil;
	RslElementGroupForAllElements(group, GetFirstElementCallback, &element);
	return element;
}

static RslObject *
GetFirstObjectCallback(RslObject *object, void *data)
{
	*(RslObject **)data = object;
	return nil;
}

RslObject *
GetFirstObject(RslNode *node)
{
	RslObject *object = nil;
	RslNodeForAllObjects(node, GetFirstObjectCallback, &object);
	return object;
}

static RslTexture *
GetFirstTextureCallback(RslTexture *texture, void *data) // 0x17C5B8
{
	*(RslTexture **)data = texture;
	return nil;
}

RslTexture *
GetFirstTexture(RslTexList *texList)
{
	RslTexture *texture = nil;
	RslTexListForAllTextures(texList, GetFirstTextureCallback, &texture);
	return texture;
}

bool
IsElementGroupSkinned(RslElementGroup *group)
{
	RslElement *element = GetFirstElement(group);
	if (element)
		return RslSkinGeometryGetSkin(RslElementGetGeometry(element)) != nil;
	return false;
}

RslTAnimAnimation *
TAnimAnimationCreateForTree(RslTAnimTree *tree)
{
	if (tree == nil)
		return nil;
	int32 numNodes = RslTAnimTreeGetNumNodes(tree);
	RslTAnimAnimation *anim = RslTAnimAnimationCreate(1, numNodes, 0, 0.0f);
	if (anim == nil)
		return nil;
	RslTAnimKeyFrame *frames = RslTAnimAnimationGetFrames(anim);
	RslV3 zero;
	memset(&zero, 0, sizeof(zero));
	RslQuat q;
	q.imag.x = 0.0f;
	q.imag.y = 0.0f;
	q.imag.z = 0.0f;
	q.real = 1.0f;
	for (int32 i = 0; i < numNodes; i++) {
		frames[i].q = q;
		frames[i].t = zero;
		frames[i].time = 0.0f;
		frames[i].prev = nil;
	}
	return anim;
}

static RslElement *
SkinAnimTreeCallback(RslElement *element, void *data) // 0x17C730, name after SkinAnimHierarchyCB
{
	*(RslTAnimTree **)data = RslSkinElementGetTAnimTree(element);
	return nil;
}

RslTAnimTree *
GetAnimTreeFromSkinElementGroup(RslElementGroup *group)
{
	RslTAnimTree *tree = nil;
	RslElementGroupForAllElements(group, SkinAnimTreeCallback, &tree);
	return tree;
}

static RslNode *
AnimTreeCallback(RslNode *node, void *data) // 0x17C790, name after AnimHierarchyCB
{
	RslTAnimTree *tree = RslTAnimFrameGetTree(node);
	if (!tree) {
		RslNodeForAllChildren(node, AnimTreeCallback, data);
		return node;
	}
	*(RslTAnimTree **)data = tree;
	return nil;
}

RslTAnimTree *
GetAnimTreeFromElementGroup(RslElementGroup *group)
{
	RslTAnimTree *tree = nil;
	RslNodeForAllChildren((RslNode *)RslObjectGetParent(group), AnimTreeCallback, &tree);
	return tree;
}

// 0x17C818. The table calls it RslMatrixInvert, but it only copies the matrix of a bone. Name ours
void
SkinGetSkinToBoneMatrix(RslMatrix *matrix, RslSkin *skin, int32 bone)
{
	*matrix = RslSkinGetSkinToBoneMatrices(skin)[bone];
}

// 0x17C878, name ours
void
SkinGetBoneToSkinMatrix(RslMatrix *matrix, RslSkin *skin, int32 bone)
{
	RslMatrix m;
	SkinGetSkinToBoneMatrix(&m, skin, bone);
	RslMatrixInvert(matrix, &m);
}

void
SkinGetBonePositionsToTable(RslElementGroup *group, RslV3 *table)
{
	int32 i, numBones, parent;
	int32 stack[32];
	int32 sp;

	if (table == nil)
		return;

	i = 1;
	parent = 0;
	RslSkin *skin = RslSkinGeometryGetSkin(RslElementGetGeometry(GetFirstElement(group)));
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup(group);
	table[0].x = 0.0f;
	table[0].y = 0.0f;
	table[0].z = 0.0f;
	numBones = RslSkinGetNumBones(skin);
	sp = 0;
	for (; i < numBones; i++) {
		RslMatrix boneToSkin, invParent;
		SkinGetBoneToSkinMatrix(&boneToSkin, skin, i);
		SkinGetSkinToBoneMatrix(&invParent, skin, parent);
		RslV3TransformPoints(&table[i], (RslV3 *)&boneToSkin.pos, 1, &invParent);
		int32 flags = RslTAnimTreeGetNodeFlags(tree, i);
		if (flags & 2) // push
			stack[++sp] = parent;
		if (flags & 1) // pop
			parent = stack[sp--];
		else
			parent = i;
	}
}
