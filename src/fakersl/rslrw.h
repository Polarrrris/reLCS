// fakersl/rslrw.h : the types of the renderer library ARE those of librw (RslElement = rw::Atomic ...), as RpAtomic is
// in re3, reVC and reSA. Included by game/rsl.h if LCS_LIBRW is set (`pc`). `ps2` and `pc-ref` have the structures of
// the original there. The Rsl* functions keep the names and the results of the original; where it differs from
// RenderWare (order in lists, reference counts) the original counts. What librw has no field for is in plugins
// (RslPlugins.cpp).
#pragma once
#undef nil
#undef NULL
#define __need_NULL // also when stddef.h has been included before
#include <stddef.h>
#include <rw.h>
#undef nil
#define nil 0

typedef rw::V3d RslV3;
typedef rw::V2d RslV2;
struct RslV4 {
	float x, y, z, w;
};
typedef rw::Sphere RslSphere;
typedef rw::Matrix RslMatrix __attribute__((aligned(16))); // the flags are not kept up to date by the game: never give
														   // such a matrix to functions of librw that read them
typedef rw::LLLink RslLLLink;
typedef rw::LinkList RslLinkList;
typedef rw::Object RslObject; // type: 1 element, 2 element group, 3 light, 4 camera; the numbers are the same
typedef rw::Frame RslNode;
typedef rw::Atomic RslElement;
typedef rw::Clump RslElementGroup;
typedef rw::Geometry RslGeometry;
typedef rw::Material RslMaterial;
typedef rw::MaterialList RslMaterialList;
typedef rw::MatFX RslMatFX;
typedef rw::Texture RslTexture;
typedef rw::TexDictionary RslTexList;
typedef rw::Raster RslRaster; // C_Texture and RslPixelData of the game code mean the same
typedef rw::Camera RslCamera;
typedef rw::Light RslLight;
typedef rw::Skin RslSkin;
typedef rw::HAnimHierarchy RslTAnimTree;
typedef rw::HAnimNodeInfo RslTAnimNodeInfo;
typedef rw::Animation RslTAnimAnimation;
struct RslRGBA {
	uint8 r, g, b, a;
} __attribute__((aligned(4))); // rw::RGBA with the names of the game
struct RslV4Box {
	RslV4 min, max;
};
struct CAnimBlendElementGroupData;

enum { RSL_ELEMENT = 1, RSL_ELEMENTGROUP = 2 };
enum { rslELEMENT = 1, rslELEMENTGROUP = 2 };
enum { rslGEOMETRYMODULATEMATERIALCOLOR = rw::Geometry::MODULATE };

// ----- plugins
// place, treePlace: see sHeapPlace in native.h
struct sNodePlugin {
	const char *name;
	int32 treeId;
	void *place, *treePlace[3];
};
struct sElementPlugin {
	int16 modelId;
	uint16 visibilityFlags;
	void *place;
	uint32 lowered;
}; // lowered: unk_30 of the original's RslElement, see RslElementSetLowered
struct sElementGroupPlugin {
	bool (*visibilityCallback)(RslElementGroup *);
	int32 alpha;
	CAnimBlendElementGroupData *animBlend;
	void *place;
};
struct sGeometryMeshInfo {
	float uvScale[2];
	int32 mipmapBias;
}; // of one mesh; its material is in the instance data
struct sGeometryPlugin { // what the converter of the game wrote for the drawing (sGeometryData in RslElement.cpp of the
						 // original)
	uint8 flags; // the byte of the file; the bits are not all known
	uint32 lightFlags, vertexFormat, size;
	RslV4 boundingSphere;
	RslV3 scale, position; // position of a vertex = (whole number * 2 + 1) / 65535 * scale + position
	uint32 numMeshes;
	sGeometryMeshInfo *meshes;
};
extern int32 gNodePluginOffset, gElementPluginOffset, gElementGroupPluginOffset, gGeometryPluginOffset;
inline sNodePlugin *
GetNodePlugin(const RslNode *node)
{
	return PLUGINOFFSET(sNodePlugin, node, gNodePluginOffset);
}
inline sElementPlugin *
GetElementPlugin(const RslElement *element)
{
	return PLUGINOFFSET(sElementPlugin, element, gElementPluginOffset);
}
inline sElementGroupPlugin *
GetElementGroupPlugin(const RslElementGroup *group)
{
	return PLUGINOFFSET(sElementGroupPlugin, group, gElementGroupPluginOffset);
}
inline sGeometryPlugin *
GetGeometryPlugin(const RslGeometry *geometry)
{
	return PLUGINOFFSET(sGeometryPlugin, geometry, gGeometryPluginOffset);
}
void RegisterRslPlugins(); // between Engine::init and Engine::open

// ----- functions of the library that are used all over the game
bool RslMatrixDestroy(RslMatrix *matrix);
RslV3 *RslV3TransformPoints(RslV3 *out, const RslV3 *in, int num, const RslMatrix *matrix);
bool RslElementDestroy(RslElement *element);
bool RslNodeDestroy(RslNode *node);
RslNode *RslNodeCreate();
RslNode *RslNodeForAllObjects(RslNode *node, RslObject *(*callback)(RslObject *, void *), void *data);
RslMatrix *RslNodeGetLTM(RslNode *node);
#ifndef GTA_VCS
RslElement *RslElementDuplicate(RslElement *element);
#else /* GTA_VCS */
RslElement *RslElementDuplicate(
	RslElement *element, bool copyGeometry); // the default value is in animblend.h and where else the game declares it
RslSphere *RslElementGetBoundingSphere(RslElement *element);
#endif /* GTA_VCS */
RslElement *RslElementSetNode(RslElement *element, RslNode *node);
RslObject *GetFirstObject(RslNode *node);
RslElementGroup *RslElementGroupForAllElements(
	RslElementGroup *group, RslElement *(*callback)(RslElement *, void *), void *data);
RslElement *ElementDefaultRenderCallBack(RslElement *element);

// ----- access to the fields, as at the end of game/rsl.h
inline int32
RslObjectGetType(RslObject *obj)
{
	return obj->type;
}
inline RslNode *
RslObjectGetParent(void *obj)
{
	return (RslNode *)((RslObject *)obj)->parent;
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

inline RslRaster *
RslTextureGetRaster(RslTexture *texture)
{
	return texture->raster;
}
inline uint8
RslMaterialGetAlpha(RslMaterial *material)
{
	return material->color.alpha;
}
inline void
RslMaterialSetAlpha(RslMaterial *material, uint8 alpha)
{
	material->color.alpha = alpha;
}
inline void
RslMaterialSetRed(RslMaterial *material, uint8 r)
{
	material->color.red = r;
}
inline void
RslMaterialSetGreen(RslMaterial *material, uint8 g)
{
	material->color.green = g;
}
inline void
RslMaterialSetBlue(RslMaterial *material, uint8 b)
{
	material->color.blue = b;
}
inline RslMatFX *
RslMaterialGetMatFX(RslMaterial *material)
{
	return RslMatFX::get(material);
}
inline void
RslMatFXSetType(RslMatFX *matfx, int32 type)
{
	matfx->type = type;
}

inline uint8
RslGeometryGetFlags(RslGeometry *geometry)
{
	return GetGeometryPlugin(geometry)->flags;
}
inline void
RslGeometrySetFlags(RslGeometry *geometry, uint8 flags)
{
	GetGeometryPlugin(geometry)->flags = flags;
}
inline void
RslGeometryAddFlags(RslGeometry *geometry, uint8 flags)
{
	GetGeometryPlugin(geometry)->flags |= flags;
}
inline RslMaterial *
RslGeometryGetMaterial(RslGeometry *geometry, int32 i)
{
	return geometry->matList.materials[i];
}
#define RslGeometryCountMaterials(geometry) ((geometry)->matList.numMaterials)
inline RslSkin *
RslGeometryGetSkin(RslGeometry *geometry)
{
	return RslSkin::get(geometry);
}
inline RslSphere *
RslGeometryGetBoundingSphere(RslGeometry *geometry)
{
	return &geometry->morphTargets[0].boundingSphere;
}
inline uint32
RslGeometryGetLightFlags(RslGeometry *geometry)
{
	return GetGeometryPlugin(geometry)->lightFlags;
}

inline RslMatrix *
RslNodeGetMatrix(RslNode *node)
{
	return &node->matrix;
}
inline RslNode *
RslNodeGetParent(RslNode *node)
{
	return (RslNode *)node->object.parent;
}
inline int32
RslNodeGetTreeId(RslNode *node)
{
	return GetNodePlugin(node)->treeId;
}
inline const char *
RslNodeGetName(RslNode *node)
{
	return GetNodePlugin(node)->name;
}

#define RslElementGetGeometry(element) ((element)->geometry)
inline RslNode *
RslElementGetNode(RslElement *element)
{
	return (RslNode *)element->object.object.parent;
}
inline RslElementGroup *
RslElementGetGroup(RslElement *element)
{
	return element->clump;
}
inline uint8
RslElementGetFlags(RslElement *element)
{
	return element->object.object.flags;
}
inline void
RslElementSetFlags(RslElement *element, uint8 flags)
{
	element->object.object.flags = flags;
}
typedef RslElement *(*RslElementRenderCallBack)(
	RslElement *); // librw expects no result; it is ignored there, as reVC does it
inline void
RslElementSetRenderCallBack(RslElement *element, RslElementRenderCallBack callback)
{
	element->renderCB = (RslElement::RenderCB)(callback ? callback : ElementDefaultRenderCallBack);
}
inline RslElement *
RslElementRender(RslElement *element)
{
	return ((RslElementRenderCallBack)element->renderCB)(element);
}
inline int32
RslElementGetModelId(RslElement *element)
{
	return GetElementPlugin(element)->modelId;
}
inline void
RslElementSetModelId(RslElement *element, int32 id)
{
	GetElementPlugin(element)->modelId = id;
}
inline uint16
RslElementGetVisibilityFlags(RslElement *element)
{
	return GetElementPlugin(element)->visibilityFlags;
}
inline void
RslElementSetVisibilityFlags(RslElement *element, uint16 flags)
{
	GetElementPlugin(element)->visibilityFlags = flags;
}
inline void
RslElementSetLowered(RslElement *element, uint32 on)
{
	GetElementPlugin(element)->lowered = on;
}
inline void
RslElementSetTAnimTree(RslElement *element, RslTAnimTree *tree)
{
	RslSkin::setHierarchy(element, tree);
}

inline int32
RslElementGroupGetType(RslElementGroup *group)
{
	return group->object.type;
}
inline RslNode *
RslElementGroupGetNode(RslElementGroup *group)
{
	return (RslNode *)group->object.parent;
}
inline CAnimBlendElementGroupData *
RslElementGroupGetAnimBlend(RslElementGroup *group)
{
	return GetElementGroupPlugin(group)->animBlend;
}
inline void
RslElementGroupSetAnimBlend(RslElementGroup *group, CAnimBlendElementGroupData *data)
{
	GetElementGroupPlugin(group)->animBlend = data;
}
inline int32
RslElementGroupGetAlpha(RslElementGroup *group)
{
	return GetElementGroupPlugin(group)->alpha;
}
inline void
RslElementGroupSetAlpha(RslElementGroup *group, int32 alpha)
{
	GetElementGroupPlugin(group)->alpha = alpha;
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
	return tree->nodeInfo[i].id;
}
inline struct RslTAnimInterpFrame *
RslTAnimTreeGetFrame(RslTAnimTree *tree, int32 i)
{
	return (struct RslTAnimInterpFrame *)tree->interpolator->getInterpFrame(i);
}
inline int32
RslTAnimTreeGetNodeFlags(RslTAnimTree *tree, int32 i)
{
	return tree->nodeInfo[i].flags;
}
inline RslTAnimAnimation *
RslTAnimTreeGetAnim(RslTAnimTree *tree)
{
	return tree->interpolator->currentAnim;
}
inline void
RslTAnimTreeClearAnim(RslTAnimTree *tree)
{
	tree->interpolator->currentAnim = nil;
}
