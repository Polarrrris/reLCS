// RslGeometry.cpp : geometries, materials and skins on rw::Geometry, rw::Material, rw::MatFX, rw::Skin
#include "rsllib.h"

bool
RslGeometryDestroy(RslGeometry *geometry)
{
	geometry->destroy();
	return true;
}
int32
RslGeometryGetNumMaterials(const RslGeometry *geometry)
{
	return geometry->matList.numMaterials;
}
RslGeometry *
RslGeometryAddRef(RslGeometry *geometry)
{
	geometry->addRef();
	return geometry;
}

RslGeometry *
RslGeometryForAllMaterials(RslGeometry *geometry, RslMaterial *(*callback)(RslMaterial *, void *), void *data)
{
	int32 num = geometry->matList.numMaterials;
	for (int32 i = 0; i < num; i++)
		if (callback(geometry->matList.materials[i], data) == nil)
			break;
	return geometry;
}

bool
RslMaterialDestroy(RslMaterial *material)
{
	material->destroy();
	return true;
}
RslMaterial *
RslMaterialSetColor(RslMaterial *material, const RslRGBA *color)
{
	*(RslRGBA *)&material->color = *color;
	return material;
}
RslMaterial *
RslMaterialSetTexture(RslMaterial *material, RslTexture *texture)
{
	material->setTexture(texture);
	return material;
} // gives the old one back
const RslRGBA *
RslMaterialGetColor(const RslMaterial *material)
{
	return (const RslRGBA *)&material->color;
}
int32
RslMaterialGetEffects(const RslMaterial *material)
{
	RslMatFX *fx = RslMatFX::get(material);
	return fx ? fx->type : 0;
}
float
RslMaterialGetEnvMapCoefficient(const RslMaterial *material)
{
	return RslMatFX::get(material)->fx[0].env.coefficient;
} // also while the effect is switched off

RslSkin *
RslSkinGeometryGetSkin(RslGeometry *geometry)
{
	return RslSkin::get(geometry);
}
int32
RslSkinGetNumBones(RslSkin *skin)
{
	return skin->numBones;
}
RslMatrix *
RslSkinGetSkinToBoneMatrices(RslSkin *skin)
{
	return (RslMatrix *)skin->inverseMatrices;
}
RslTAnimTree *
RslSkinElementGetTAnimTree(const RslElement *element)
{
	return RslSkin::getHierarchy(element);
}
