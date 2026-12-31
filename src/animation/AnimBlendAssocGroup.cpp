// CAnimBlendAssocGroup (0x1B9818-0x1B9FF0). Shape after animation/AnimBlendAssocGroup.cpp of reVC, code from LCS
#include "animblend.h"
#include "general.h"

void
CAnimBlendAssocGroup::CreateAssociations(const char *name)
{
	int32 i;

	if (assocList)
		DestroyAssociations();

	animBlock = CAnimManager::GetAnimationBlock(name);
	assocList = new CAnimBlendAssociation[animBlock->numAnims];
	numAssociations = 0;
	for (i = 0; i < animBlock->numAnims; i++) {
		CAnimBlendTree *anim = &CAnimManager::mspInst->trees[i + animBlock->firstIndex];
		CBaseModelInfo *model = GetModelFromName(anim->name);
		if (model == nil) {
			debug("\n\nCANNOT FIND MODELINFO WITH NAME %s\n\n\n", anim->name);
			numAssociations++;
		} else {
			RslElementGroup *group = (RslElementGroup *)model->CreateInstance();
			RslAnimBlendElementGroupInit(group);
			assocList[i].Init(group, anim);
			if (IsElementGroupSkinned(group))
				RslElementGroupForAllElements(group, ElementRemoveAnimFromSkinCB, nil);
			RslElementGroupDestroy(group);
			assocList[i].SetAnimId(i + firstAnimId);
			assocList[i].SetGroupId(groupId);
			numAssociations++;
		}
	}
	numAssociations = animBlock->numAnims;
}

void
CAnimBlendAssocGroup::CreateAssociations(
	const char *blockName, const char *animNames, const char *modelNames, int32 stride)
{
	int32 i, j;

	if (modelNames == nil) {
		CreateAssociations(blockName);
		return;
	}
	if (assocList)
		DestroyAssociations();

	animBlock = CAnimManager::GetAnimationBlock(blockName);
	assocList = new CAnimBlendAssociation[animBlock->numAnims];
	numAssociations = 0;
	for (i = 0; i < animBlock->numAnims; i++) {
		int32 found = -1;
		CAnimBlendTree *anim = &CAnimManager::mspInst->trees[i + animBlock->firstIndex];
		const char *name = animNames;
		for (j = 0; j < animBlock->numAnims; j++) {
			if (strcmp(anim->name, name) == 0)
				found = j;
			name += stride;
		}
		if (found == -1) {
			DebugPrintf("CANNOT FIND ANIM WITH NAME %s IN ASSOCIATIONS OF ANIMBLOCK %s\n", anim->name, blockName);
			continue;
		}
		CBaseModelInfo *model = GetModelFromName(modelNames + stride * found);
		if (model == nil) {
			DebugPrintf("CANNOT FIND MODELINFO WITH NAME %s\n", anim->name);
			continue;
		}
		RslElementGroup *group = (RslElementGroup *)model->CreateInstance();
		RslAnimBlendElementGroupInit(group);
		assocList[numAssociations].Init(group, anim);
		if (IsElementGroupSkinned(group))
			RslElementGroupForAllElements(group, ElementRemoveAnimFromSkinCB, nil);
		RslElementGroupDestroy(group);
		assocList[numAssociations].SetAnimId(i + firstAnimId);
		assocList[numAssociations].SetGroupId(groupId);
		numAssociations++;
	}
}

void
CAnimBlendAssocGroup::CreateAssociations(
	const char *blockName, RslElementGroup *group, const char **animNames, int32 numAssocs)
{
	int32 i;

	if (assocList)
		DestroyAssociations();

	animBlock = CAnimManager::GetAnimationBlock(blockName);
	assocList = new CAnimBlendAssociation[numAssocs];
	numAssociations = 0;
	for (i = 0; i < numAssocs; i++) {
		CAnimBlendTree *anim = CAnimManager::GetAnimation(animNames[i], animBlock);
		assocList[i].Init(group, anim);
		assocList[i].SetAnimId(i + firstAnimId);
		assocList[i].SetGroupId(groupId);
		numAssociations++;
	}
	numAssociations = numAssocs;
}

void
CAnimBlendAssocGroup::DestroyAssociations()
{
	if (assocList) {
		delete[] assocList;
		assocList = nil;
		numAssociations = 0;
		animBlock = nil;
	}
}

CAnimBlendAssociation *
CAnimBlendAssocGroup::GetAnimation(const char *name)
{
	int32 i;

	for (i = 0; i < numAssociations; i++)
		if (!CGeneral::faststricmp(assocList[i].hierarchy->name, name))
			return &assocList[i];
	debug("\n\nCan't find the fucking animation %s\n\n\n", name);
	return nil;
}

CAnimBlendAssociation *
CAnimBlendAssocGroup::GetAnimation(uint32 id)
{
	return &assocList[id - firstAnimId];
}

CAnimBlendAssociation *
CAnimBlendAssocGroup::CopyAnimation(const char *name)
{
	CAnimBlendAssociation *anim = GetAnimation(name);
	if (anim)
		return new CAnimBlendAssociation(*anim);
	return nil;
}

CAnimBlendAssociation *
CAnimBlendAssocGroup::CopyAnimation(uint32 id)
{
	CAnimBlendAssociation *anim = GetAnimation(id);
	if (anim)
		return new CAnimBlendAssociation(*anim);
	return nil;
}

CAnimBlendAssocGroup::CAnimBlendAssocGroup()
{
	animBlock = nil;
	assocList = nil;
	numAssociations = 0;
	firstAnimId = 0;
}
