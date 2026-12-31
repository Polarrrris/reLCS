// Geometry of the renderer library (0x1f6910-0x1f6a08), as RpGeometry of RenderWare
#include "rsllib.h"

bool
RslGeometryDestroy(RslGeometry *geometry)
{
	geometry->refCount++;
	RslMaterialListDeinitialize(&geometry->materials);
	delete[] (uint8 *)geometry;
	return true;
}

int32
RslGeometryGetNumMaterials(const RslGeometry *geometry)
{
	return geometry->materials.num;
}

RslGeometry *
RslGeometryForAllMaterials(RslGeometry *geometry, RslMaterial *(*callback)(RslMaterial *, void *), void *data)
{
	int32 num = RslGeometryGetNumMaterials(geometry);
	for (int32 i = 0; i < num; i++)
		if (callback(geometry->materials.materials[i], data) == nil)
			return geometry;
	return geometry;
}

RslGeometry *
RslGeometryAddRef(RslGeometry *geometry)
{
	geometry->refCount++;
	return geometry;
}
