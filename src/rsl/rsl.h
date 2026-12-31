// Types and functions of the renderer library (Rsl) that the game code uses
#pragma once
#include "types.h"
#ifdef LCS_LIBRW // `pc`: the types are those of librw
#include "rslrw.h"
#else // `ps2`, `pc-ref`: the types of the original
struct RslV3 {
	float x, y, z;
};
struct RslV4 {
	float x, y, z, w;
};
struct RslMatrix { // size 0x40
	RslV3 right;
	uint32 flags; // 0x00
	RslV3 up;
	uint32 pad1;  // 0x10
	RslV3 at;
	uint32 pad2;  // 0x20
	RslV3 pos;
	uint32 pad3;  // 0x30
} __attribute__((aligned(16)));
bool RslMatrixDestroy(RslMatrix *matrix);
RslV3 *RslV3TransformPoints(RslV3 *out, const RslV3 *in, int num, const RslMatrix *matrix);

struct RslSphere {
	RslV3 center;
	float radius;
};
struct RslV2 {
	float x, y;
};
struct RslNode;
struct RslElement;
struct RslElementGroup;
struct RslGeometry;
struct RslMaterial;
struct RslTexList;
struct RslRaster;
struct RslCamera;
struct RslSkin;
struct RslTAnimAnimation;
struct RslTAnimTree;
struct RslLLLink {
	RslLLLink *next, *prev;
}; // as in RenderWare
struct RslTexture { // size 0x54, as RwTexture
	RslRaster *raster; // 0x00 ok
	RslTexList *list; // 0x04
	RslLLLink link;  // 0x08 ok, in the list
	char name[32];  // 0x10 ok
	char mask[32];  // 0x30
	int32 refCount;  // 0x50 ok
};
struct RslMatFX {
	uint8 unk_0[4];
	RslTexture *texture;
	float coefficient;
	int32 type;
}; // name ours; type 2: environment map (ElementDefaultRenderCallBack 0x2E87A0)
struct RslMaterial {
	RslTexture *texture;
	struct {
		uint8 r, g, b, a;
	} color;
	int32 refCount;
	RslMatFX *matfx;
}; // size 0x10; alpha at 0x7 ok, refCount at 0x8 ok (0x337EF8), 0xC ok
struct RslMaterialList {
	RslMaterial **materials;
	int32 num, space;
}; // as RpMaterialList
struct RslGeometry {
	uint8 unk_0[2];
	uint8 flags;
	uint8 privateFlags;
	uint8 unk_4[4];
	int16 refCount;
	int16 unk_A;
	RslMaterialList materials;
	RslSkin *skin;
	uint8 unk_1C[4];
	float boundingSphere[4];
	uint8 unk_30[4];
	uint32 lightFlags;
}; // 0x34: PSPLightsForElement 0x1850c8
		// flags 0x2 ok, 0xC ok, 0x20 ok
struct RslRGBA {
	uint8 r, g, b, a;
} __attribute__((aligned(4)));
struct RslV4Box {
	RslV4 min, max;
};
enum { RSL_ELEMENT = 1, RSL_ELEMENTGROUP = 2 }; // RslObject::type, names ours
struct RslObject;
void RslObjectInitialize(RslObject *object, int32 type); // 0x100AE8, name ours
struct RslObject { // type 1 = element, 2 = element group, 3 = light, 4 = camera
	uint8 type, subType, flags, privateFlags;
	RslNode *parent;
	RslObject(int32 t) { RslObjectInitialize(this, t); }
	RslObject &operator=(const RslObject &o)
	{
		type = o.type;
		flags = o.flags;
		privateFlags = o.privateFlags;
		return *this;
	} // subType and parent are not copied (0x207E38, 0x2E8188)
};
struct RslLinkList {
	RslLLLink link;
	RslLLLink *GetTerminator() { return &link; }
	RslLinkList() { link.next = link.prev = GetTerminator(); }
}; // as RwLinkList
struct RslObjectHasNode {
	RslObject object;
	RslLLLink link;
	void *sync;
	RslObjectHasNode(int32 t) : object(t) {}
}; // size 0x14, as RwObjectHasFrame
struct RslNode { // size 0xB0, as RwFrame
	RslObject object;
	RslLinkList objectList;
	RslMatrix modelling;
	RslMatrix ltm;
	RslNode *child, *next, *root; // 0x90
	int32 unk_9C; // -1
	RslTAnimTree *tree;
	const char *name;
	int32 treeId;
	RslNode() : object(0) {}
}; // tree at 0xA0 ok	// matrix at 0x10, treeId at 0xA8 ok, only the start
struct CAnimBlendElementGroupData;
struct RslElementGroup {
	RslObject object;
	RslLinkList elements;
	bool (*visibilityCallback)(RslElementGroup *);
	int32 alpha;
	CAnimBlendElementGroupData *animBlend;
	RslElementGroup() : object(2) {}
}; // size 0x1C; alpha at 0x14 ok, animation data at 0x18 ok
struct RslElement {
	RslObject object; // 0x00
	RslLLLink nodeLink; // 0x08 ok
	void *sync;  // 0x10, never set
	RslGeometry *geometry; // 0x14 ok
	RslElementGroup *group; // 0x18 ok
	RslLLLink link;  // 0x1C ok, in the group
	RslElement *(*renderCallback)(RslElement *); // 0x24 ok
	int16 modelId;  // 0x28 ok, set by CVisibilityComponents::SetElementModelInfo
	uint16 visibilityFlags; // 0x2A ok, ELEMENT_FLAG_*
	RslTAnimTree *animTree; // 0x2C ok
	uint32 unk_30;
	RslElement() : object(1) {}
}; // size 0x34
enum { rslELEMENT = 1, rslELEMENTGROUP = 2 };
inline int32
RslObjectGetType(RslObject *obj)
{
	return obj->type;
}
inline RslNode *
RslElementGetNode(RslElement *element)
{
	return (RslNode *)((RslObject *)element)->parent;
}
bool RslElementDestroy(RslElement *element);
bool RslNodeDestroy(RslNode *node);
inline RslNode *
RslObjectGetParent(void *obj)
{
	return ((RslObject *)obj)->parent;
}
RslNode *RslNodeCreate();
RslNode *RslNodeForAllObjects(RslNode *node, RslObject *(*callback)(RslObject *, void *), void *data);
RslMatrix *RslNodeGetLTM(RslNode *node);
RslElement *RslElementDuplicate(RslElement *element);
RslElement *RslElementSetNode(RslElement *element, RslNode *node);
RslObject *GetFirstObject(RslNode *node);
RslElementGroup *RslElementGroupForAllElements(
	RslElementGroup *group, RslElement *(*callback)(RslElement *, void *), void *data);
inline void
RslElementSetFlags(RslElement *element, uint8 flags)
{
	element->object.flags = flags;
}
RslElement *ElementDefaultRenderCallBack(RslElement *element);
inline RslElement *
RslElementRender(RslElement *element)
{
	return element->renderCallback ? element->renderCallback(element) : ElementDefaultRenderCallBack(element);
}
inline uint8
RslElementGetFlags(RslElement *element)
{
	return element->object.flags;
}
inline RslMatrix *
RslNodeGetMatrix(RslNode *node)
{
	return &node->modelling;
}
inline RslNode *
RslNodeGetParent(RslNode *node)
{
	return node->object.parent;
}
inline void
RslV3Sub(RslV3 *out, const RslV3 *a, const RslV3 *b)
{
	out->x = a->x - b->x;
	out->y = a->y - b->y;
	out->z = a->z - b->z;
}
inline float
RslV3DotProduct(const RslV3 *a, const RslV3 *b)
{
	return a->x * b->x + a->y * b->y + a->z * b->z;
}
struct RslTAnimNodeInfo {
	uint8 nodeID, nodeIndex, flags, pad;
	RslNode *node;
}; // size 8, after RpHAnimNodeInfo
struct RslTAnimTree { // size 0x5C, after RpHAnimHierarchy; the key frames (keyFrameSize each) follow
	int32 flags;  // 0x00 ok
	int32 numNodes;  // 0x04 ok
	RslTAnimAnimation *currentAnim; // 0x08 ok
	uint8 unk_C[0x1C];
	RslMatrix *matrixArray; // 0x28 ok
	int32 unk_2C;
	RslTAnimNodeInfo *nodeInfo; // 0x30 ok
	RslNode *parentNode; // 0x34 ok
	int32 maxKeyFrameSize; // 0x38 ok
	int32 keyFrameSize; // 0x3C ok
	uint8 unk_40[0x10];
	RslTAnimTree *parentTree; // 0x50 ok
	uint8 unk_54[8];
};

// ----- Access to the fields for the game code. With librw (src/fakersl) the types are those of librw and these
// functions reach its fields, so outside of the renderer files nothing names a field of RslTexture, RslMaterial,
// RslGeometry, RslNode, RslElement, RslElementGroup, RslObject, RslTAnimTree, RslLight. Exception: code that relocates
// pointers inside a loaded chunk. Names after RenderWare where it has the function (RpAtomicGetGeometry ..), otherwise
// ours
inline RslRaster *
RslTextureGetRaster(RslTexture *texture)
{
	return texture->raster;
}
inline void
RslMaterialSetAlpha(RslMaterial *material, uint8 alpha)
{
	material->color.a = alpha;
}
inline void
RslMaterialSetRed(RslMaterial *material, uint8 r)
{
	material->color.r = r;
} // one by one: together the compiler orders the loads differently (CVehicleModelInfo::SetVehicleColour)
inline void
RslMaterialSetGreen(RslMaterial *material, uint8 g)
{
	material->color.g = g;
}
inline void
RslMaterialSetBlue(RslMaterial *material, uint8 b)
{
	material->color.b = b;
}
inline RslMatFX *
RslMaterialGetMatFX(RslMaterial *material)
{
	return material->matfx;
}
inline void
RslMatFXSetType(RslMatFX *matfx, int32 type)
{
	matfx->type = type;
}
enum { rslGEOMETRYMODULATEMATERIALCOLOR = 0x40 }; // as in RenderWare
inline uint8
RslGeometryGetFlags(RslGeometry *geometry)
{
	return geometry->flags;
}
inline void
RslGeometrySetFlags(RslGeometry *geometry, uint8 flags)
{
	geometry->flags = flags;
}
inline void
RslGeometryAddFlags(RslGeometry *geometry, uint8 flags)
{
	geometry->flags |= flags;
}
inline RslMaterial *
RslGeometryGetMaterial(RslGeometry *geometry, int32 i)
{
	return geometry->materials.materials[i];
}
#define RslGeometryCountMaterials(geometry) \
	((geometry)->materials.num) // RslGeometryGetNumMaterials is a function of the library that is called
inline RslSkin *
RslGeometryGetSkin(RslGeometry *geometry)
{
	return geometry->skin;
} // likewise RslSkinGeometryGetSkin
inline RslSphere *
RslGeometryGetBoundingSphere(RslGeometry *geometry)
{
	return (RslSphere *)geometry->boundingSphere;
}
inline uint32
RslGeometryGetLightFlags(RslGeometry *geometry)
{
	return geometry->lightFlags;
}
inline int32
RslNodeGetTreeId(RslNode *node)
{
	return node->treeId;
}
inline const char *
RslNodeGetName(RslNode *node)
{
	return node->name;
}
#define RslElementGetGeometry(element) \
	((element)->geometry) // macros as in RenderWare: an inline function changes the loop in
																// CalculateBoundingSphereRadiusCB
inline RslElementGroup *
RslElementGetGroup(RslElement *element)
{
	return element->group;
}
inline void
RslElementSetRenderCallBack(RslElement *element, RslElement *(*callback)(RslElement *))
{
	element->renderCallback = callback ? callback : ElementDefaultRenderCallBack;
}
inline int32
RslElementGetModelId(RslElement *element)
{
	return element->modelId;
}
inline void
RslElementSetModelId(RslElement *element, int32 id)
{
	element->modelId = id;
}
inline uint16
RslElementGetVisibilityFlags(RslElement *element)
{
	return element->visibilityFlags;
}
inline void
RslElementSetVisibilityFlags(RslElement *element, uint16 flags)
{
	element->visibilityFlags = flags;
}
inline void
RslElementSetTAnimTree(RslElement *element, RslTAnimTree *tree)
{
	element->animTree = tree;
}
inline int32
RslElementGroupGetType(RslElementGroup *group)
{
	return group->object.type;
}
inline RslNode *
RslElementGroupGetNode(RslElementGroup *group)
{
	return group->object.parent;
}
inline CAnimBlendElementGroupData *
RslElementGroupGetAnimBlend(RslElementGroup *group)
{
	return group->animBlend;
}
inline void
RslElementGroupSetAnimBlend(RslElementGroup *group, CAnimBlendElementGroupData *data)
{
	group->animBlend = data;
}
inline int32
RslElementGroupGetAlpha(RslElementGroup *group)
{
	return group->alpha;
}
inline void
RslElementGroupSetAlpha(RslElementGroup *group, int32 alpha)
{
	group->alpha = alpha;
}
inline void
RslTAnimTreeSetFlags(RslTAnimTree *tree, int32 flags)
{
	tree->flags = flags;
}
inline int32
RslTAnimTreeGetNumNodes(RslTAnimTree *tree)
{
	return tree->numNodes;
}
inline int32
RslTAnimTreeGetNodeId(RslTAnimTree *tree, int32 i)
{
	return tree->nodeInfo[i].nodeID;
}
inline struct RslTAnimInterpFrame *
RslTAnimTreeGetFrame(RslTAnimTree *tree, int32 i)
{
	return (struct RslTAnimInterpFrame *)((uint8 *)(tree + 1) + i * tree->keyFrameSize);
}
inline int32
RslTAnimTreeGetNodeFlags(RslTAnimTree *tree, int32 i)
{
	return tree->nodeInfo[i].flags;
}
inline RslTAnimAnimation *
RslTAnimTreeGetAnim(RslTAnimTree *tree)
{
	return tree->currentAnim;
} // RslTAnimTreeSetCurrentAnim is a function of the library
inline void
RslTAnimTreeClearAnim(RslTAnimTree *tree)
{
	tree->currentAnim = nil;
}
#endif
