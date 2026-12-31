// CAnimManager (0x1F72D0-0x1F8760). Shape after animation/AnimManager.cpp of reVC
#include "illegalcopy.h"
#include "animblend.h"
#include "modelinfo.h"
#include "general.h"

struct RslStream;
uint32 RslStreamRead(RslStream *stream, void *buffer, uint32 length);
extern "C" int strncmp(const char *, const char *, size_t);
uint32 EnsureSpaceForBigFile(uint32 size);
void AnimBlockRemoved(int32 block);

void
SetAnimManagerData(CAnimManager::Data *data)
{
	CAnimManager::mspInst = data;
} // 0x1F72C8

CAnimBlock *
CAnimManager::GetAnimationBlock(const char *name)
{
	int32 i;

	for (i = 0; i < mspInst->numAnimBlocks; i++)
		if (strcasecmp(mspInst->animBlocks[i].name, name) == 0)
			return &mspInst->animBlocks[i];
	return nil;
}

int32
CAnimManager::GetAnimationBlockIndex(const char *name)
{
	CAnimBlock *block = GetAnimationBlock(name);
	if (block == nil)
		return -1;
	return block - mspInst->animBlocks;
}

CAnimBlendTree *
CAnimManager::GetAnimation(const char *name, CAnimBlock *block)
{
	int32 i;
	CAnimBlendTree *tree = &mspInst->trees[block->firstIndex];

	for (i = 0; i < block->numAnims; i++) {
		if (strcasecmp(tree->name, name) == 0)
			return tree;
		tree++;
	}
	return nil;
}

const char *
CAnimManager::GetAnimGroupName(AssocGroupId group)
{
	return ms_aAnimAssocDefinitions[group].name;
}

CAnimBlendAssociation *
CAnimManager::CreateAnimAssociation(AssocGroupId group, AnimationId anim)
{
	return mspInst->assocGroups[group].CopyAnimation(anim);
}

CAnimBlendAssociation *
CAnimManager::GetAnimAssociation(AssocGroupId group, AnimationId anim)
{
	return mspInst->assocGroups[group].GetAnimation(anim);
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
PrependAssociation(
	CAnimBlendElementGroupData *data, CAnimBlendAssociation *anim) // CAnimBlendLink::Prepend of Vice City
{
	if (data->link.next)
		data->link.next->prev = (CAnimBlendLink *)anim;
	anim->next = (CAnimBlendAssociation *)data->link.next;
	anim->prev = (CAnimBlendAssociation *)data;
	data->link.next = (CAnimBlendLink *)anim;
}

CAnimBlendAssociation *
CAnimManager::AddAnimation(RslElementGroup *group, AssocGroupId groupId, AnimationId animId)
{
	CAnimBlendAssociation *anim = CreateAnimAssociation(groupId, animId);
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);
	if (anim->flags & ASSOC_MOVEMENT) {
		CAnimBlendAssociation *sync;
		for (sync = (CAnimBlendAssociation *)data->link.next; sync; sync = sync->next)
			if (sync->flags & ASSOC_MOVEMENT)
				break;
		if (sync) {
			anim->SyncAnimation(sync);
			anim->flags |= ASSOC_RUNNING;
		} else
			anim->Start(0.0f);
	} else
		anim->Start(0.0f);

	anim->unk_40 = 1;
	PrependAssociation(data, anim);
	return anim;
}

CAnimBlendAssociation *
CAnimManager::AddAnimationAndSync(
	RslElementGroup *group, CAnimBlendAssociation *sync, AssocGroupId groupId, AnimationId animId)
{
	CAnimBlendAssociation *anim = CreateAnimAssociation(groupId, animId);
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);
	if (anim->flags & ASSOC_MOVEMENT && sync) {
		anim->SyncAnimation(sync);
		anim->flags |= ASSOC_RUNNING;
	} else
		anim->Start(0.0f);

	PrependAssociation(data, anim);
	anim->unk_40 = 1;
	return anim;
}

CAnimBlendAssociation *
CAnimManager::BlendAnimation(RslElementGroup *group, AssocGroupId groupId, AnimationId animId, float delta)
{
	CAnimBlendAssociation *anim, *movementAnim, *found;
	int32 removePrevAnim;
	found = nil;
	removePrevAnim = 0;
	movementAnim = nil;
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);
	bool isMovement = GetAnimAssociation(groupId, animId)->HasFlag(ASSOC_MOVEMENT) != 0;
	bool isPartial = GetAnimAssociation(groupId, animId)->HasFlag(ASSOC_PARTIAL) != 0;

	for (anim = (CAnimBlendAssociation *)data->link.next; anim; anim = anim->next) {
		if (isMovement && anim->flags & ASSOC_MOVEMENT)
			movementAnim = anim;
		if (anim->animId == animId)
			found = anim;
		else {
			if ((anim->HasFlag(ASSOC_PARTIAL) != 0) == isPartial) {
				if (anim->blendAmount > 0.0f) {
					float blendDelta = -delta * anim->blendAmount;
					if (blendDelta < anim->blendDelta || !isPartial)
						anim->blendDelta = blendDelta;
				} else
					anim->blendDelta = -1.0f;
				anim->flags |= ASSOC_DELETEFADEDOUT;
				removePrevAnim = 1;
			}
		}
	}
	if (found == nil) {
		found = AddAnimationAndSync(group, movementAnim, groupId, animId);
		if (!removePrevAnim && !isPartial) {
			found->blendAmount = 1.0f;
			return found;
		}
		found->blendDelta = delta;
		found->blendAmount = 0.0f;
	} else {
		found->blendDelta = (1.0f - found->blendAmount) * delta;
		if ((found->flags & ASSOC_RUNNING) == 0 && found->currentTime == found->hierarchy->totalLength)
			found->Start(0.0f);
	}
	return found;
}

void
CAnimManager::CreateAnimAssocGroups()
{
	int32 i;
	uint32 j;

	for (i = 0; i < NUM_ANIM_ASSOC_GROUPS; i++) {
		mspInst->assocGroups[i].groupId = i;
		CAnimBlock *block = GetAnimationBlock(ms_aAnimAssocDefinitions[i].blockName);
		if (block == nil || !block->isLoaded || mspInst->assocGroups[i].animBlock)
			continue;

		CBaseModelInfo *mi = CModelInfo::GetModelInfo(ms_aAnimAssocDefinitions[i].modelIndex);
		mi->GetRslObject(); // result unused
		RslElementGroup *group = (RslElementGroup *)mi->CreateInstance();
		RslAnimBlendElementGroupInit(group);
		mspInst->assocGroups[i].firstAnimId = ms_aAnimAssocDefinitions[i].animDescs[0].animId;
		mspInst->assocGroups[i].CreateAssociations(ms_aAnimAssocDefinitions[i].blockName, group,
			ms_aAnimAssocDefinitions[i].animNames, ms_aAnimAssocDefinitions[i].numAnims);
		for (j = 0; j < mspInst->assocGroups[i].GetNumAssociations(); j++) {
			const AnimAssocDesc *desc = &ms_aAnimAssocDefinitions[i].animDescs[j];
			mspInst->assocGroups[i].GetAnimation(desc->animId)->SetFlags(desc->flags);
		}
		if (IsElementGroupSkinned(group))
			RslElementGroupForAllElements(group, ElementRemoveAnimFromSkinCB, nil);
		RslElementGroupDestroy(group);
	}
}

#define ROUNDSIZE(x) (x) = ((x) + 3) & ~3
struct IfpHeader {
	char ident[4];
	int32 size;
};

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
inline const char *
GetAnimName(const CAnimBlendTree *tree)
{
	return tree->name;
}

inline CQuaternion
ReadRotation(const float *fbuf)
{
	return CQuaternion(fbuf[0], fbuf[1], fbuf[2], fbuf[3]);
}

inline void
SetRotation(KeyFrame *frame, const CQuaternion &rot) // names ours
{
	CompressedAnimQuat q;
	q.x.v = FloatToHalf(rot.x);
	q.y.v = FloatToHalf(rot.y);
	q.z.v = FloatToHalf(rot.z);
	q.w.v = FloatToHalf(rot.w);
	frame->rotation.x.v = q.x.v;
	frame->rotation.y.v = q.y.v;
	frame->rotation.z.v = q.z.v;
	frame->rotation.w.v = q.w.v;
}
inline void
SetTranslation(KeyFrameTrans *frame, const CVector &trans)
{
	frame->translation.x.v = FloatToHalf(trans.x);
	frame->translation.y.v = FloatToHalf(trans.y);
	frame->translation.z.v = FloatToHalf(trans.z);
}

void
CAnimManager::LoadAnimFile(RslStream *stream, bool compress, const char (*uncompressedAnims)[32])
{
	IfpHeader anpk, dgan, info;
	char buf[256];
	int32 i, j, l;

	RslStreamRead(stream, &anpk, sizeof(IfpHeader));
	ROUNDSIZE(anpk.size);
	RslStreamRead(stream, &info, sizeof(IfpHeader));
	ROUNDSIZE(info.size);
	RslStreamRead(stream, buf, info.size);
	CAnimBlock *block = GetAnimationBlock(buf + 4);
	if (block == nil) {
		block = &mspInst->animBlocks[mspInst->numAnimBlocks++];
		strncpy(block->name, buf + 4, 20);
		block->numAnims = *(int32 *)buf;
		block->firstIndex = mspInst->numAnimations;
	} else if (block->numAnims == 0) {
		block->numAnims = *(int32 *)buf;
		block->firstIndex = mspInst->numAnimations;
	}

	debug("Loading ANIMS %s\n", block->name);
	block->isLoaded = true;
	block->chunk = nil;

	int32 animIndex = block->firstIndex;
	for (j = 0; j < block->numAnims; j++) {
		// animation name
		RslStreamRead(stream, &info, sizeof(IfpHeader));
		ROUNDSIZE(info.size);
		RslStreamRead(stream, buf, info.size);
		CAnimBlendTree *tree = &mspInst->trees[animIndex++];
		tree->SetName(buf);

		if (uncompressedAnims)
			for (i = 0; uncompressedAnims[i][0]; i++)
				if (strcasecmp(uncompressedAnims[i], tree->name) == 0)
					debug("Loading %s uncompressed\n", tree->name);

		// number of sequences
		RslStreamRead(stream, &dgan, sizeof(IfpHeader));
		ROUNDSIZE(dgan.size);
		RslStreamRead(stream, &info, sizeof(IfpHeader));
		ROUNDSIZE(info.size);
		RslStreamRead(stream, buf, info.size);
		int32 numSequences = *(int32 *)buf;
		tree->numSequences = numSequences;
		tree->sequences = new CAnimBlendSequence[numSequences];

		for (i = 0; i < numSequences; i++) {
			RslStreamRead(stream, &info, sizeof(IfpHeader));
			ROUNDSIZE(info.size);
			RslStreamRead(stream, &info, sizeof(IfpHeader));
			ROUNDSIZE(info.size);
			RslStreamRead(stream, buf, info.size);
			CAnimBlendSequence *seq = &tree->sequences[i];
			seq->SetName(buf);
			if (info.size == 44)
				seq->SetBoneTag(*(int32 *)(buf + 40));
			if (*(int32 *)(buf + 28) == 0)
				continue;

			bool hasScale = false;
			RslStreamRead(stream, &info, sizeof(IfpHeader));
			bool hasTranslation = false;
			if (strncmp(info.ident, "KRTS", 4) == 0) {
				hasScale = true;
				seq->SetNumFrames(*(int32 *)(buf + 28), true, false);
			} else if (strncmp(info.ident, "KRT0", 4) == 0) {
				hasTranslation = true;
				seq->SetNumFrames(*(int32 *)(buf + 28), true, false);
			} else if (strncmp(info.ident, "KR00", 4) == 0)
				seq->SetNumFrames(*(int32 *)(buf + 28), false, false);
			if (CKeyGen::GetUppercaseKey("L Toe") == seq->nameKey)
				debug("anim %s has toe keyframes\n", GetAnimName(tree));

			for (l = 0; l < seq->numFrames; l++) {
				KeyFrame *frame;
				if (hasScale) {
					float fbuf[11];
					RslStreamRead(stream, fbuf, sizeof(fbuf));
					CQuaternion rot;
					rot = ReadRotation(fbuf);
					rot.Invert();
					frame = seq->GetKeyFrame(l);
					SetRotation(frame, rot);
					CVector trans(fbuf[4], fbuf[5], fbuf[6]);
					SetTranslation((KeyFrameTrans *)frame, trans);
					// the scale fbuf[7..9] is dropped
					frame->deltaTime.v = FloatToHalf(fbuf[10]);
				} else if (hasTranslation) {
					float fbuf[8];
					RslStreamRead(stream, fbuf, sizeof(fbuf));
					CQuaternion rot;
					rot = ReadRotation(fbuf);
					rot.Invert();
					frame = seq->GetKeyFrame(l);
					SetRotation(frame, rot);
					CVector trans(fbuf[4], fbuf[5], fbuf[6]);
					SetTranslation((KeyFrameTrans *)frame, trans);
					frame->deltaTime.v = FloatToHalf(fbuf[7]);
				} else {
					float fbuf[5];
					RslStreamRead(stream, fbuf, sizeof(fbuf));
					CQuaternion rot;
					rot = ReadRotation(fbuf);
					rot.Invert();
					frame = seq->GetKeyFrame(l);
					SetRotation(frame, rot);
					frame->deltaTime.v = FloatToHalf(fbuf[4]);
				}
			}
		}
		tree->RemoveQuaternionFlips();
		tree->CalcTotalTime();
	}
	if (animIndex > mspInst->numAnimations)
		mspInst->numAnimations = animIndex;
}

#ifdef LCS_64
#include "../rw/DiscObjects.h"
static void *gAnimChunks[60], *gAnimObjects[60]; // for each block: copy of the chunk, the trees made from it
#endif

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
UnloadAnimBlock(CAnimBlock *block) // name ours
{
	uint32 i;

	if (block->chunk) {
		for (i = 0; i < (uint32)block->numAnims; i++)
			CStreaming::UnregisterPointer(&CAnimManager::mspInst->trees[block->firstIndex + i], 4);
		CStreaming::UnregisterPointer(&block->chunk, 4);
		cSmallHeap::msInstance.Free(block->chunk);
	}
	block->chunk = nil;
#ifdef LCS_64
	int32 id = block - CAnimManager::mspInst->animBlocks;
	if (gAnimChunks[id]) {
		cMainMemoryManager::Instance()->Free(gAnimChunks[id]);
		cDiscObjects::FreeMemory(gAnimObjects[id]);
		gAnimChunks[id] = gAnimObjects[id] = nil;
	}
#endif
}

void
CAnimManager::RemoveLastAnimFile(bool all)
{
	int32 i;

	mspInst->numAnimBlocks--;
	mspInst->numAnimations = mspInst->animBlocks[mspInst->numAnimBlocks].firstIndex;
	if (all) {
		for (i = 0; i < mspInst->animBlocks[mspInst->numAnimBlocks].numAnims; i++)
			mspInst->trees[i + mspInst->animBlocks[mspInst->numAnimBlocks].firstIndex].Shutdown();
	} else
		UnloadAnimBlock(GetAnimationBlock(mspInst->numAnimBlocks));
	mspInst->animBlocks[mspInst->numAnimBlocks].isLoaded = false;
}

void
CAnimManager::RemoveAnimBlock(int32 id)
{
	int32 i;
	CAnimBlock *block = GetAnimationBlock(id);

	debug("Removing ANIMS %s\n", block->name);
	for (i = 0; i < NUM_ANIM_ASSOC_GROUPS; i++)
		if (mspInst->assocGroups[i].animBlock == block)
			mspInst->assocGroups[i].DestroyAssociations();
	UnloadAnimBlock(block);
	block->isLoaded = false;
	block->refCount = 0;
}

void
CAnimManager::AddAnimBlockRef(int32 id)
{
	GetAnimationBlock(id)->refCount++;
}

void
CAnimManager::RemoveAnimBlockRef(int32 id)
{
	if (--GetAnimationBlock(id)->refCount == 0) {
		CStreaming::RemoveModel(STREAM_OFFSET_ANIM + id);
		AnimBlockRemoved(id);
	}
}

void
CAnimManager::RemoveAnimBlockRefWithoutDelete(int32 id)
{
	GetAnimationBlock(id)->refCount--;
}

int32
CAnimManager::GetNumRefsToAnimBlock(int32 id)
{
	return GetAnimationBlock(id)->refCount;
}

bool
CAnimManager::IsAnimPlaying(RslElementGroup *group, AnimationId anim)
{
	CAnimBlendAssociation *assoc;

	for (assoc = (CAnimBlendAssociation *)RslElementGroupGetAnimBlend(group); assoc; assoc = assoc->next)
		if (assoc->animId != 0) //! @bug the parameter is not used
			return true;
	return false;
}

void
CAnimManager::LoadAnimBlock(int32 id, void *data, void *chunk)
{
	uint32 i;
	CAnimBlock *block = GetAnimationBlock(id);
	CAnimBlendTree **trees = (CAnimBlendTree **)data;

#ifdef LCS_64
	{
		base::sChunkHeader *header = (base::sChunkHeader *)data - 1;
		cDiscObjects disc(header, "animation");
		trees = (CAnimBlendTree **)disc.Array(
			cDiscObjects::Address(data), DISC_POINTERS, block->numAnims, DISC_CAnimBlendTree);
		for (i = 0; i < (uint32)block->numAnims; i++) {
			CAnimBlendTree *tree = disc.Of(trees[i], DISC_CAnimBlendTree, 1);
			disc.Of(tree->sequences, DISC_CAnimBlendSequence, tree->numSequences);
		}
		disc.Finish();
		disc.NumUnused();
		gAnimChunks[id] = header;
		gAnimObjects[id] = disc.TakeMemory();
	}
#endif
	for (i = 0; i < (uint32)block->numAnims; i++) {
		CAnimBlendTree *tree = &mspInst->trees[block->firstIndex + i];
		*tree = *trees[i];
		CStreaming::RegisterPointer(tree, 4, true);
	}
	CreateAnimAssocGroups();
	block->chunk = chunk;
	block->isLoaded = true;
	CStreaming::RegisterPointer(&block->chunk, 4, true);
}

CAnimManager::Data *CAnimManager::mspInst;
