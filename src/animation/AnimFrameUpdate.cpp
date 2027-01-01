// RslAnimBlendElementGroupUpdateAnimations and the callbacks that write the blended key frames into the nodes
// (0x13FA48-0x1415A8). Shape after animation/FrameUpdate.cpp and RpAnimBlend.cpp of reVC, code from LCS
#include "illegalcopy.h"
#include "animblend.h"
#ifdef LCS_LIBRW
#include "../extras/mouselook.h"
#endif

CAnimBlendElementGroupData *gpAnimBlendElementGroup = nil; // 0x3CF930

void NodeUpdateCallBackWithVelocityExtractionSkinned(AnimBlendNodeData *node, void *arg);
void NodeUpdateCallBackWith3dVelocityExtractionSkinned(AnimBlendNodeData *node, void *arg);
void NodeUpdateCallBackWithVelocityExtractionNonSkinned(AnimBlendNodeData *node, void *arg);
void NodeUpdateCallBackWith3dVelocityExtractionNonSkinned(AnimBlendNodeData *node, void *arg);
void NodeUpdateCallBackSkinned(AnimBlendNodeData *node, void *arg);
void NodeUpdateCallBackNonSkinned(AnimBlendNodeData *node, void *arg);
void NodeUpdateCallBackOffscreen(AnimBlendNodeData *node, void *arg);
void RslAnimBlendNodeUpdateKeyframes(AnimBlendNodeData *nodes, AnimBlendUpdateData *updateData, int32 numNodes);

void
RslAnimBlendElementGroupUpdateAnimations(RslElementGroup *group, float timeDelta, bool update)
{
	int32 i;
	CAnimBlendAssociation *assoc, *next;
	AnimBlendUpdateData updateData;
	float totalLength = 0.0f;
	float totalBlend = 0.0f;
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);

	gpAnimBlendElementGroup = data;
	next = (CAnimBlendAssociation *)data->link.next;
	if (next == nil)
		return;
	updateData.hasPartial = 0;
	i = 0;
	do {
		assoc = next;
		next = assoc->next;
		if (timeDelta != 0.0f && !assoc->UpdateBlend(timeDelta))
			continue;
		if (assoc->hierarchy->sequences == nil) {
			debug("anim %s is not loaded\n", assoc->hierarchy->name);
			continue;
		}
		updateData.nodes[i] = assoc->GetNode(0);
		i++;
		if (assoc->flags & ASSOC_MOVEMENT) {
			totalBlend += assoc->blendAmount;
			totalLength += assoc->hierarchy->totalLength / assoc->speed * assoc->blendAmount;
		} else
			updateData.hasPartial = 1;
	} while (next && i < 11);
	updateData.nodes[i] = nil;

	AnimBlendNodeData *nodes = data->nodes;
	int32 numNodes = data->numNodes;
	bool offscreen = !!(nodes->flag & AnimBlendNodeData::OFFSCREEN);
	if (update) {
		if (offscreen)
			RslAnimBlendNodeUpdateKeyframes(nodes, &updateData, numNodes);
		if (IsElementGroupSkinned(group))
			data->ForAllNodes(NodeUpdateCallBackSkinned, &updateData);
		else
			data->ForAllNodes(NodeUpdateCallBackNonSkinned, &updateData);
		REPLAY(TurnUpperBody(group);)
		data->nodes->flag &= ~AnimBlendNodeData::OFFSCREEN;
	} else {
		data->ForAllNodes(NodeUpdateCallBackOffscreen, &updateData);
		data->nodes->flag |= AnimBlendNodeData::OFFSCREEN;
	}

	if (timeDelta > 0.0f)
		for (next = (CAnimBlendAssociation *)data->link.next; next; next = next->next) {
			if (totalLength == 0.0f)
				next->UpdateTime(timeDelta, 1.0f);
			else
				next->UpdateTime(timeDelta, totalBlend / totalLength);
		}
	RslNodeUpdateObjects(RslObjectGetParent(group));
}

void
RslAnimBlendNodeUpdateKeyframes(AnimBlendNodeData *nodes, AnimBlendUpdateData *updateData, int32 numNodes)
{
	CAnimBlendNode **node;
	int32 i;

	for (node = updateData->nodes; *node; node++) {
		CAnimBlendAssociation *assoc = (*node)->association;
		for (i = 0; i < numNodes; i++) {
			if ((nodes[i].flag & AnimBlendNodeData::VELOCITY_EXTRACTION) == 0 ||
				gpAnimBlendElementGroup->velocity2d == nil) {
				CAnimBlendNode *n = &(*node)[i];
				if (n->sequence)
					(*node)[i].FindKeyFrame(assoc->currentTime - assoc->timeStep);
			}
		}
	}
}

#define SUM_PARTIAL \
	if (updateData->hasPartial) \
		for (anim = updateData->nodes; *anim; anim++) \
			if ((*anim)->sequence && (*anim)->association->flags & ASSOC_PARTIAL) \
				totalBlend += (*anim)->association->blendAmount;
// the skinned and the 3d versions take the first node for granted
#define SUM_PARTIAL_UNCHECKED \
	if (updateData->hasPartial) { \
		CAnimBlendNode **partial = updateData->nodes; \
		do { \
			if ((*partial)->sequence && (*partial)->association->flags & ASSOC_PARTIAL) \
				totalBlend += (*partial)->association->blendAmount; \
			partial++; \
		} while (*partial); \
	}

void
NodeUpdateCallBackSkinned(AnimBlendNodeData *node, void *arg)
{
	AnimBlendUpdateData *updateData = (AnimBlendUpdateData *)arg;

	if (node->flag & AnimBlendNodeData::VELOCITY_EXTRACTION && gpAnimBlendElementGroup->velocity2d) {
		if (node->flag & AnimBlendNodeData::VELOCITY_EXTRACTION_3D)
			NodeUpdateCallBackWith3dVelocityExtractionSkinned(node, arg);
		else
			NodeUpdateCallBackWithVelocityExtractionSkinned(node, arg);
		return;
	}

	RslTAnimInterpFrame *xform = node->hanimFrame;
	CAnimBlendNode **anim;
	CVector vec, pos(0.0f, 0.0f, 0.0f);
	CQuaternion q, rot(0.0f, 0.0f, 0.0f, 0.0f);
	float transBlend = 0.0f;
	float totalBlend = 0.0f;

	SUM_PARTIAL_UNCHECKED
	anim = updateData->nodes;

	if (updateData->nodes[0]) {
		do {
			if ((*anim)->sequence) {
				(*anim)->Update(vec, q, 1.0f - totalBlend);
				if (DotProduct(rot, q) < 0.0f)
					rot -= q;
				else
					rot += q;
			}
			++*anim;
			anim++;
		} while (*anim);
	} else
		DebugPrintf("*ppAnimBlendNode was NULL in FrameUpdateCallbackSkinned warning.");

	if ((node->flag & AnimBlendNodeData::IGNORE_ROTATION) == 0) {
		rot.Normalise();
		xform->q.imag.x = rot.x;
		xform->q.imag.y = rot.y;
		xform->q.imag.z = rot.z;
		xform->q.real = rot.w;
	}
	if ((node->flag & AnimBlendNodeData::IGNORE_TRANSLATION) == 0) {
		CVector t = transBlend * pos;
		xform->t = t;
		xform->t.x += node->resetPos.x * (1.0f - transBlend);
		xform->t.y += node->resetPos.y * (1.0f - transBlend);
		xform->t.z += node->resetPos.z * (1.0f - transBlend);
	}
}

void
NodeUpdateCallBackOffscreen(AnimBlendNodeData *node, void *arg)
{
	if (node->flag & AnimBlendNodeData::VELOCITY_EXTRACTION && gpAnimBlendElementGroup->velocity2d)
		NodeUpdateCallBackWithVelocityExtractionSkinned(node, arg);
}

void
NodeUpdateCallBackWithVelocityExtractionSkinned(AnimBlendNodeData *node, void *arg)
{
	AnimBlendUpdateData *updateData = (AnimBlendUpdateData *)arg;
	CVector cur(0.0f, 0.0f, 0.0f);
	RslTAnimInterpFrame *xform = node->hanimFrame;
	CVector trans(0.0f, 0.0f, 0.0f), end(0.0f, 0.0f, 0.0f), vec, pos(0.0f, 0.0f, 0.0f);
	CQuaternion q, rot(0.0f, 0.0f, 0.0f, 0.0f);
	float totalBlend = 0.0f;
	bool looped = false;
	CAnimBlendNode **anim;

	if (updateData->nodes[0] == nil)
		return;

	SUM_PARTIAL_UNCHECKED

	anim = updateData->nodes;
	do {
		if ((*anim)->sequence && (*anim)->sequence->type & CAnimBlendSequence::KF_TRANS &&
			(*anim)->association->flags & ASSOC_HAS_TRANSLATION) {
			(*anim)->GetCurrentTranslation(vec, 1.0f - totalBlend);
			cur.y += vec.y;
			if ((*anim)->association->flags & ASSOC_HAS_X_TRANSLATION)
				cur.x += vec.x;
		}
		anim++;
	} while (*anim);

	anim = updateData->nodes;
	do {
		if ((*anim)->sequence) {
			bool nodelooped = (*anim)->Update(vec, q, 1.0f - totalBlend);
			if (DotProduct(rot, q) < 0.0f)
				rot -= q;
			else
				rot += q;
			if ((*anim)->sequence->type & CAnimBlendSequence::KF_TRANS) {
				pos += vec;
				if ((*anim)->association->flags & ASSOC_HAS_TRANSLATION) {
					trans.y += vec.y;
					if ((*anim)->association->flags & ASSOC_HAS_X_TRANSLATION)
						trans.x += vec.x;
					looped |= nodelooped;
					if (nodelooped) {
						(*anim)->GetEndTranslation(vec, 1.0f - totalBlend);
						end.y += vec.y;
						if ((*anim)->association->flags & ASSOC_HAS_X_TRANSLATION)
							end.x += vec.x;
					}
				}
			}
		}
		++*anim;
		anim++;
	} while (*anim);

	if ((node->flag & AnimBlendNodeData::IGNORE_ROTATION) == 0) {
		rot.Normalise();
		xform->q.imag.x = rot.x;
		xform->q.imag.y = rot.y;
		xform->q.imag.z = rot.z;
		xform->q.real = rot.w;
	}
	if ((node->flag & AnimBlendNodeData::IGNORE_TRANSLATION) == 0) {
		gpAnimBlendElementGroup->velocity2d->x = trans.x - cur.x;
		gpAnimBlendElementGroup->velocity2d->y = trans.y - cur.y;
		if (looped) {
			gpAnimBlendElementGroup->velocity2d->x += end.x;
			gpAnimBlendElementGroup->velocity2d->y += end.y;
		}
		pos.x -= trans.x;
		pos.y -= trans.y;
		xform->t = pos;
		//! FAKE: an empty branch in place of a condition the other way round
		if (xform->t.z < -0.8f) {
		} else {
			if (xform->t.z < -0.4f)
				xform->t.z += node->resetPos.z * (2.5f * xform->t.z + 2.0f);
			else
				xform->t.z += node->resetPos.z;
		}
		xform->t.x += node->resetPos.x;
		xform->t.y += node->resetPos.y;
	}
}

void
NodeUpdateCallBackWith3dVelocityExtractionSkinned(AnimBlendNodeData *node, void *arg)
{
	AnimBlendUpdateData *updateData = (AnimBlendUpdateData *)arg;
	float totalBlend = 0.0f;
	CVector cur(0.0f, 0.0f, 0.0f);
	RslTAnimInterpFrame *xform = node->hanimFrame;
	CVector trans(0.0f, 0.0f, 0.0f), end(0.0f, 0.0f, 0.0f), vec, pos(0.0f, 0.0f, 0.0f);
	CQuaternion q, rot(0.0f, 0.0f, 0.0f, 0.0f);
	bool looped = false;
	CAnimBlendNode **anim;

	SUM_PARTIAL_UNCHECKED

	anim = updateData->nodes; // at least one, not checked
	do {
		if ((*anim)->sequence && (*anim)->sequence->type & CAnimBlendSequence::KF_TRANS &&
			(*anim)->association->flags & ASSOC_HAS_TRANSLATION) {
			(*anim)->GetCurrentTranslation(vec, 1.0f - totalBlend);
			cur += vec;
		}
		anim++;
	} while (*anim);

	anim = updateData->nodes;
	do {
		if ((*anim)->sequence) {
			bool nodelooped = (*anim)->Update(vec, q, 1.0f - totalBlend);
			rot += q;
			if ((*anim)->sequence->type & CAnimBlendSequence::KF_TRANS) {
				pos += vec;
				if ((*anim)->association->flags & ASSOC_HAS_TRANSLATION) {
					trans += vec;
					looped |= nodelooped;
					if (nodelooped) {
						(*anim)->GetEndTranslation(vec, 1.0f - totalBlend);
						end += vec;
					}
				}
			}
		}
		++*anim;
		anim++;
	} while (*anim);

	if ((node->flag & AnimBlendNodeData::IGNORE_ROTATION) == 0) {
		rot.Normalise();
		xform->q.imag.x = rot.x;
		xform->q.imag.y = rot.y;
		xform->q.imag.z = rot.z;
		xform->q.real = rot.w;
	}
	if ((node->flag & AnimBlendNodeData::IGNORE_TRANSLATION) == 0) {
		RslV3 *t = &xform->t;
		CVector *velocity = gpAnimBlendElementGroup->velocity3d;
		*velocity = trans - cur;
		if (looped)
			*gpAnimBlendElementGroup->velocity3d += end;
		pos -= trans;
		xform->t = pos;
		xform->t.x += node->resetPos.x;
		t->y += node->resetPos.y;
		t->z += node->resetPos.z;
	}
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
RslMatrixSetIdentity(RslMatrix *mat) // name ours
{
	mat->right.x = mat->up.y = mat->at.z = 1.0f;
	*(int32 *)&mat->right.y = *(int32 *)&mat->right.z = *(int32 *)&mat->up.x = 0;
	*(int32 *)&mat->up.z = *(int32 *)&mat->at.x = *(int32 *)&mat->at.y = 0;
	*(int32 *)&mat->pos.x = *(int32 *)&mat->pos.y = *(int32 *)&mat->pos.z = 0;
}

void
NodeUpdateCallBackNonSkinned(AnimBlendNodeData *node, void *arg)
{
	AnimBlendUpdateData *updateData = (AnimBlendUpdateData *)arg;

	if (node->flag & AnimBlendNodeData::VELOCITY_EXTRACTION && gpAnimBlendElementGroup->velocity2d) {
		if (node->flag & AnimBlendNodeData::VELOCITY_EXTRACTION_3D)
			NodeUpdateCallBackWith3dVelocityExtractionNonSkinned(node, arg);
		else
			NodeUpdateCallBackWithVelocityExtractionNonSkinned(node, arg);
		return;
	}

	float totalBlend = 0.0f;
	CVector vec;
	CQuaternion q;
	CVector pos(0.0f, 0.0f, 0.0f);
	RslMatrix *mat = RslNodeGetMatrix(node->node);
	CQuaternion rot(0.0f, 0.0f, 0.0f, 0.0f);
	CAnimBlendNode **anim;

	SUM_PARTIAL

	for (anim = updateData->nodes; *anim; anim++) {
		if ((*anim)->sequence) {
			(*anim)->Update(vec, q, 1.0f - totalBlend);
			if ((*anim)->sequence->type & CAnimBlendSequence::KF_TRANS)
				pos += vec;
			rot += q;
		}
		++*anim;
	}

	if ((node->flag & AnimBlendNodeData::IGNORE_ROTATION) == 0) {
		RslMatrixSetIdentity(mat);
		rot.Normalise();
		rot.Get(mat);
	}
	if ((node->flag & AnimBlendNodeData::IGNORE_TRANSLATION) == 0) {
		mat->pos = pos;
		mat->pos.x += node->resetPos.x;
		mat->pos.y += node->resetPos.y;
		mat->pos.z += node->resetPos.z;
	}
}

void
NodeUpdateCallBackWithVelocityExtractionNonSkinned(AnimBlendNodeData *node, void *arg)
{
	AnimBlendUpdateData *updateData = (AnimBlendUpdateData *)arg;
	float totalBlend = 0.0f;
	CVector cur(0.0f, 0.0f, 0.0f);
	RslMatrix *mat = RslNodeGetMatrix(node->node);
	CVector trans(0.0f, 0.0f, 0.0f), pos(0.0f, 0.0f, 0.0f), end(0.0f, 0.0f, 0.0f);
	CQuaternion rot(0.0f, 0.0f, 0.0f, 0.0f);
	CVector vec;
	CQuaternion q;
	bool looped = false;
	CAnimBlendNode **anim;

	SUM_PARTIAL

	for (anim = updateData->nodes; *anim; anim++)
		if ((*anim)->sequence && (*anim)->sequence->type & CAnimBlendSequence::KF_TRANS &&
			(*anim)->association->flags & ASSOC_HAS_TRANSLATION) {
			(*anim)->GetCurrentTranslation(vec, 1.0f - totalBlend);
			cur.y += vec.y;
			if ((*anim)->association->flags & ASSOC_HAS_X_TRANSLATION)
				cur.x += vec.x;
		}

	for (anim = updateData->nodes; *anim; anim++) {
		if ((*anim)->sequence) {
			bool nodelooped = (*anim)->Update(vec, q, 1.0f - totalBlend);
			rot += q;
			if ((*anim)->sequence->type & CAnimBlendSequence::KF_TRANS) {
				pos += vec;
				if ((*anim)->association->flags & ASSOC_HAS_TRANSLATION) {
					trans.y += vec.y;
					if ((*anim)->association->flags & ASSOC_HAS_X_TRANSLATION)
						trans.x += vec.x;
					looped |= nodelooped;
					if (nodelooped) {
						(*anim)->GetEndTranslation(vec, 1.0f - totalBlend);
						end.y += vec.y;
						if ((*anim)->association->flags & ASSOC_HAS_X_TRANSLATION)
							end.x += vec.x;
					}
				}
			}
		}
		++*anim;
	}

	if ((node->flag & AnimBlendNodeData::IGNORE_ROTATION) == 0) {
		RslMatrixSetIdentity(mat);
		rot.Normalise();
		rot.Get(mat);
	}
	if ((node->flag & AnimBlendNodeData::IGNORE_TRANSLATION) == 0) {
		gpAnimBlendElementGroup->velocity2d->x = trans.x - cur.x;
		gpAnimBlendElementGroup->velocity2d->y = trans.y - cur.y;
		if (looped) {
			gpAnimBlendElementGroup->velocity2d->x += end.x;
			gpAnimBlendElementGroup->velocity2d->y += end.y;
		}
		pos.x -= trans.x;
		pos.y -= trans.y;
		mat->pos = pos;
	}
}

void
NodeUpdateCallBackWith3dVelocityExtractionNonSkinned(AnimBlendNodeData *node, void *arg)
{
	AnimBlendUpdateData *updateData = (AnimBlendUpdateData *)arg;
	float totalBlend = 0.0f;
	CVector cur(0.0f, 0.0f, 0.0f);
	RslMatrix *mat = RslNodeGetMatrix(node->node);
	CVector trans(0.0f, 0.0f, 0.0f), end(0.0f, 0.0f, 0.0f), pos(0.0f, 0.0f, 0.0f);
	CQuaternion rot(0.0f, 0.0f, 0.0f, 0.0f);
	CVector vec;
	CQuaternion q;
	bool looped = false;
	CAnimBlendNode **anim;

	if (updateData->hasPartial) {
		anim = updateData->nodes;
		do {
			if ((*anim)->sequence && (*anim)->association->flags & ASSOC_PARTIAL)
				totalBlend += (*anim)->association->blendAmount;
			anim++;
		} while (*anim);
	}

	anim = updateData->nodes; // at least one, not checked
	do {
		if ((*anim)->sequence && (*anim)->sequence->type & CAnimBlendSequence::KF_TRANS &&
			(*anim)->association->flags & ASSOC_HAS_TRANSLATION) {
			(*anim)->GetCurrentTranslation(vec, 1.0f - totalBlend);
			cur += vec;
		}
		anim++;
	} while (*anim);

	anim = updateData->nodes;
	do {
		if ((*anim)->sequence) {
			bool nodelooped = (*anim)->Update(vec, q, 1.0f - totalBlend);
			rot += q;
			if ((*anim)->sequence->type & CAnimBlendSequence::KF_TRANS) {
				pos += vec;
				if ((*anim)->association->flags & ASSOC_HAS_TRANSLATION) {
					trans += vec;
					looped |= nodelooped;
					if (nodelooped) {
						(*anim)->GetEndTranslation(vec, 1.0f - totalBlend);
						end += vec;
					}
				}
			}
		}
		++*anim;
		anim++;
	} while (*anim);

	if ((node->flag & AnimBlendNodeData::IGNORE_ROTATION) == 0) {
		RslMatrixSetIdentity(mat);
		rot.Normalise();
		rot.Get(mat);
	}
	if ((node->flag & AnimBlendNodeData::IGNORE_TRANSLATION) == 0) {
		CVector *velocity = gpAnimBlendElementGroup->velocity3d;
		*velocity = trans - cur;
		if (looped)
			*gpAnimBlendElementGroup->velocity3d += end;
		pos -= trans;
		mat->pos = pos;
		mat->pos.x += node->resetPos.x;
		mat->pos.y += node->resetPos.y;
		mat->pos.z += node->resetPos.z;
	}
}

CAnimBlendAssociation *
RslAnimBlendElementGroupGetFirstAssociation(RslElementGroup *group)
{
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);
	if (RslAnimBlendElementGroupIsInitialized(group))
		return (CAnimBlendAssociation *)data->link.next;
	return nil;
}

bool
CAnimBlendAssociation::UpdateTime(float timeDelta, float relSpeed)
{
	if ((flags & ASSOC_RUNNING) == 0)
		return true;
	if (currentTime >= hierarchy->totalLength) {
		flags &= ~ASSOC_RUNNING;
		return true;
	}

	float factor;
	if ((flags & ASSOC_MOVEMENT) == 0)
		factor = speed;
	else
		factor = hierarchy->totalLength * relSpeed;
	timeStep = factor * timeDelta;
	currentTime += timeStep;

	if (currentTime >= hierarchy->totalLength) {
		if (flags & ASSOC_REPEAT) {
			currentTime -= hierarchy->totalLength;
		} else {
			currentTime = hierarchy->totalLength;
			if (HasFlag(ASSOC_FADEOUTWHENDONE)) {
				flags |= ASSOC_DELETEFADEDOUT;
				blendDelta = -4.0f;
			}
			if (callbackType == 1) {
				callbackType = 0;
				callback(this, callbackArg);
			}
		}
	}
	return true;
}

bool
CAnimBlendAssociation::UpdateBlend(float timeDelta)
{
	blendAmount += blendDelta * timeDelta;

	if (blendAmount <= 0.0f && blendDelta < 0.0f) {
		blendAmount = 0.0f;
		blendDelta = 0.0f;
		if (flags & ASSOC_DELETEFADEDOUT) {
			if (callbackType == 1 || callbackType == 2)
				callback(this, callbackArg);
			delete this;
			return false;
		}
	}

	if (blendAmount > 1.0f) {
		blendAmount = 1.0f;
		if (blendDelta > 0.0f)
			blendDelta = 0.0f;
	}
	return true;
}
