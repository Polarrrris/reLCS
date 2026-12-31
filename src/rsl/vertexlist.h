// Vertices of a model as chains for the DMA controller, one chain per batch. Names of the classes and functions ours
#pragma once
#include "types.h"
class CMatrix;
struct cVertexFormat;
struct tVertexStreams {
	void *positions, *normals, *unk_8, *uvs, *unk_10, *unk_14;
}; // 16 bytes per vertex each
class cVertexList {
public: // size 0xC
	uint32 m_numParts;
	void **m_parts;  // the chain of each batch
	void *m_buffer;
	cVertexList(uint32 numParts, void *buffer); // 0x17CE50
	uint32 GetNumParts();  // 0x17CE98
	void *GetPart(uint32 n); // 0x17CEA0
};
// bit 0: positions, 1: normals, 2: texture coordinates, 3: unk_8, 4: unk_10, 5: unk_14
cVertexList *CreateVertexList(
	tVertexStreams *streams, uint32 numVertices, int32 format, cVertexFormat *layout); // 0x17C9E0
class cMatrixState {
public: // size 0x50: a chain that loads a matrix and starts the program that prepares it
	uint64 m_dma;  // 0x00
	uint32 m_unpack; // 0x08
	float m_matrix[16]; // 0x0C
	uint32 m_start;  // 0x4C
	void Init();  // 0x2EA220
	void SetModelMatrix(CMatrix &matrix); // 0x2EA268
};
