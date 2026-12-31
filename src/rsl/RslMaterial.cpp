// Materials of the renderer library (0x337ef8-0x338080), as RpMaterial of RenderWare. The tables call
// RslMaterialDestroy RslMaterialListDeinitialize, RslMaterialSetTexture RslMaterialDestroy and
// RslMaterialListDeinitialize GeometryAnnihilate
#include "rsllib.h"

bool
RslMaterialDestroy(RslMaterial *material)
{
	if (--material->refCount == 0) {
		if (material->matfx)
			delete material->matfx;
		RslMaterialSetTexture(material, nil);
		delete material;
	}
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
	if (texture)
		texture->refCount++;
	material->texture = texture; // the reference of the old one is not given back, unlike RenderWare
	return material;
}

const RslRGBA *
RslMaterialGetColor(const RslMaterial *material)
{
	return (const RslRGBA *)&material->color;
}

int32
RslMaterialGetEffects(const RslMaterial *material)
{
	return material->matfx ? material->matfx->type : 0;
} // 337f90, name ours

RslMaterialList *
RslMaterialListDeinitialize(RslMaterialList *list)
{
	if (list->materials) {
		for (int32 i = 0; i < list->num; i++) {
			RslMaterialDestroy(list->materials[i]);
			list->materials[i] = nil;
		}
		delete[] list->materials;
		list->materials = nil;
	}
	list->space = 0;
	list->num = 0;
	return list;
}

float
RslMaterialGetEnvMapCoefficient(const RslMaterial *material)
{
	return material->matfx->coefficient;
} // 338070, name ours
