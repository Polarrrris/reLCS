// Inside of the renderer library (Rsl), after RenderWare 3. Only the files Rsl*.cpp use it
#pragma once
#include "animation.h"
#include "animblend.h"

RslTAnimTree *RslTAnimTreeCreate(
	int32 numNodes, uint32 *nodeFlags, int32 *nodeIDs, RslTAnimTreeFlag flags, int32 maxKeyFrameSize);
RslTAnimTree *RslTAnimTreeDestroy(RslTAnimTree *tree);
#ifdef LCS_LIBRW
void RslTAnimTreeInitFrames(RslTAnimTree *tree);
RslElement *RslElementCreate();
RslElementGroup *RslElementGroupCreate();
#endif

enum {
	rslHIERARCHYSYNCLTM = 1,
	rslSUBTREESYNCLTM = 2
}; // RslNode::object.privateFlags; names after RenderWare (rwFRAMEPRIVATE...)
enum { rslELEMENTRENDER = 4 }; // RslElement::object.flags

inline void
RslObjectInit(RslObject *object, uint8 type)
{
	object->type = type;
	object->privateFlags = 0;
	object->flags = 0;
	object->parent = nil;
}
inline void
RslLinkListInitialize(RslLinkList *list)
{
	list->link.next = list->link.prev = &list->link;
}
inline void
RslLinkListAddLink(RslLinkList *list, RslLLLink *link)
{
	link->next = list->link.next;
	link->prev = &list->link;
	list->link.next->prev = link;
	list->link.next = link;
}
inline void
RslLinkListRemoveLLLink(RslLLLink *link)
{
	link->prev->next = link->next;
	link->next->prev = link->prev;
}
struct RslMatrixRow {
	float x, y, z, w;
} __attribute__((aligned(16))); // name ours: copied as a quadword
inline void
RslMatrixCopy(RslMatrix *dst, const RslMatrix *src)
{
	((RslMatrixRow *)dst)[0] = ((const RslMatrixRow *)src)[0];
	((RslMatrixRow *)dst)[1] = ((const RslMatrixRow *)src)[1];
	((RslMatrixRow *)dst)[2] = ((const RslMatrixRow *)src)[2];
	((RslMatrixRow *)dst)[3] = ((const RslMatrixRow *)src)[3];
}
inline void
RslV3Scale(RslV3 *out, const RslV3 *in, float scale)
{
	out->x = in->x * scale;
	out->y = in->y * scale;
	out->z = in->z * scale;
}
inline float
RslV3Normalize(RslV3 *out, const RslV3 *in) // as RwV3dNormalize: returns the length
{
	float length = __builtin_sqrtf(in->x * in->x + in->y * in->y + in->z * in->z);
	float recip = 1.0f / length;
	out->x = in->x * recip;
	out->y = in->y * recip;
	out->z = in->z * recip;
	return length;
}
inline void
RslMatrixSetIdentity(RslMatrix *m)
{
	m->right.x = m->up.y = m->at.z = 1.0f;
	m->right.y = m->right.z = m->up.x = 0.0f;
	m->up.z = m->at.x = m->at.y = 0.0f;
	m->pos.x = m->pos.y = m->pos.z = 0.0f;
}

RslMatrix *RslMatrixRotate(RslMatrix *matrix, const RslV3 *axis, float angle, RslOpCombineType op);
RslMatrix *RslMatrixRotateOneMinusCosineSine(
	RslMatrix *matrix, const RslV3 *axis, float oneMinusCosine, float sine, RslOpCombineType op);
RslMatrix *RslMatrixScale(RslMatrix *matrix, const RslV3 *scale, RslOpCombineType op);
RslNode *RslNodeRemoveChild(RslNode *child);
void RslObjectHasNodeSetNode(void *object, RslNode *node);
void RslObjectHasNodeReleaseNode(void *object);
void nodeDestroyRecurseDeInitLeaf(RslNode *node);
void rslNodeDestroyRecurseDestroyLeaf(RslNode *node);
void rslNodeDestroyRecurse(RslNode *node);
bool RslNodeDestroyTree(RslNode *node);
RslNode *rslNodeDuplicateRecurse(RslNode *node, RslNode *root);
RslNode *Rsl_NodeDuplicateAndLinkDuplicates(RslNode *node);
void Rsl_NodePurgeDuplicate(RslNode *node);
void nodeSyncTreeRecurse(RslNode *node, int32 flags);
void Rsl_NodeSyncTreeLTM(RslNode *node);

RslGeometry *RslGeometryAddRef(RslGeometry *geometry);
bool RslGeometryDestroy(RslGeometry *geometry);
int32 RslGeometryGetNumMaterials(const RslGeometry *geometry);

RslMaterial *RslMaterialSetTexture(RslMaterial *material, RslTexture *texture);
bool RslMaterialDestroy(RslMaterial *material);
int32 RslMaterialGetEffects(const RslMaterial *material);
float RslMaterialGetEnvMapCoefficient(const RslMaterial *material);
RslMaterialList *RslMaterialListDeinitialize(RslMaterialList *list);
RslElement *RslElementSetGeometry(RslElement *element, RslGeometry *geometry, uint32 flags);
bool RslElementDestroy(RslElement *element);

#ifndef LCS_LIBRW
struct RslTexList {
	RslObject object;
	RslLinkList textures;
	RslLLLink link;
}; // size 0x18, as RwTexDictionary; the link of the list of all lists at 0x10
#endif

struct RslMemory {
	uint8 *start;
	uint32 length;
}; // as RwMemory
enum { rslNASTREAM, rslSTREAMFILE, rslSTREAMFILENAME_UNUSED, rslSTREAMMEMORY }; // as in RenderWare
struct RslStream { // size 0x1C, as RwStream
	int32 type, access; // 0x00
	int32 unk_8;
	union {
		void *file;
		uint32 position;
	}; // 0x0C
	uint32 size;  // 0x10
	uint8 *memory;  // 0x14
	int32 unk_18;
};
