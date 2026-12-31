// mesh.h : the display lists of models -> plain vertices and triangles. No container: gfx::CreateMesh takes the result,
// an rw::Geometry could as well
#pragma once
#include "gfx.h"
#include <vector>
namespace gfx {
struct MeshData {
	std::vector<MeshVertex> vertices;
	std::vector<SkinVertex> skinVertices; // instead of vertices if the list has weights
	std::vector<Half> indices; // triangles, the order of the strips is kept
	std::vector<Word> batches; // number of vertices of each batch
	bool hasNormals, hasColours;
};
// The codes for the VIF from data to data + size. False: a code that is not known, or data that ends in the middle;
// nothing is used then
bool DecodeStrip(const void *data, Word size, MeshData *out);
// The same with the tag for the DMA controller in front (meshes of RslGeometry): `ret` with the size
bool DecodeDisplayList(const void *list, MeshData *out);
}
