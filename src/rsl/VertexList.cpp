// cVertexList (0x17C9E0-0x17CEB4) and cMatrixState (0x2EA220-0x2EA290)
#include "matrix.h"
#include "display.h"
#include "stages.h"
#include "vertexlist.h"

struct sVifTag { uint64 dma; uint32 vif0, vif1; };	// one quadword
enum { DMA_CNT = 0x10000000, DMA_REF = 0x30000000, DMA_RET = 0x60000000 };
enum { VIF_FLUSHE = 0x10000000, VIF_MSCAL = 0x14000000, VIF_STMASK = 0x20000000, VIF_STROW = 0x30000000, VIF_UNPACK_V4_32 = 0x6C000000, VIF_UNPACK_V4_32_MASK = 0x7C000000 };

inline void
AddTag(sVifTag *&p, uint64 dma, uint32 vif0, uint32 vif1)
{
	p->dma = dma;
	p->vif0 = vif0;
	p->vif1 = vif1;
	p++;
}

// the elements of the mask come from row instead of from memory
inline void
AddMask(sVifTag *&p, uint32 mask, float x, float y, float z, float w)
{
	AddTag(p, DMA_REF, VIF_STMASK, mask);
	AddTag(p, DMA_CNT | 1, 0, VIF_STROW);
	*(CVuVector*)p = CVuVector(x, y, z, w);
	p++;
}

inline void
AddStream(sVifTag *&p, void *stream, uint32 first, uint32 num, uint32 command, uint32 address)
{
	AddTag(p, (uint64)(num | DMA_REF) | (uint64)((uint32)stream + first * 16) << 32, 0, address | command | num << 16);
}

// A batch has at most layout->numVertices vertices; the next one repeats the last two, because it is a strip
cVertexList *
CreateVertexList(tVertexStreams *streams, uint32 numVertices, int32 format, cVertexFormat *layout)
{
	uint32 numParts = 0;
	uint32 first, next;
	for(first = 0; first != numVertices; first = next){
		next = first + layout->numVertices;
		if(next < numVertices)
			next -= 2;
		else
			next = numVertices;
		numParts++;
	}

	uint32 hasPositions = format & 1;
	uint32 hasUVs = format & 4;
	int32 numTags = 3;
	for(uint32 bits = format; bits; bits >>= 1)
		numTags += bits & 1;
	if(hasPositions)
		numTags += 3;
	if(hasUVs)
		numTags += 3;
	sVifTag *p = (sVifTag*)new uint8[numTags * numParts * sizeof(sVifTag)];
	cVertexList *list = new cVertexList(numParts, p);

	uint32 part = 0;
	for(first = 0; first != numVertices; first = next){
		uint32 num = layout->numVertices;
		if(first + num >= numVertices){
			next = numVertices;
			num = numVertices - first;
		}else
			next = first + num - 2;
		list->m_parts[part++] = p;

		AddTag(p, DMA_CNT | 1, VIF_FLUSHE, (layout->commands[4] - 1) | VIF_UNPACK_V4_32 | 1 << 16);
		uint32 *header = (uint32*)p;
		header[0] = 0;
		header[1] = 0;
		header[2] = num;
		header[3] = num | 0x8000;
		p++;
		if(hasPositions){
			AddMask(p, 0x40404040, 0.0f, 0.0f, 0.0f, 0.0f);
			AddStream(p, streams->positions, first, num, VIF_UNPACK_V4_32_MASK, layout->commands[4]);
		}
		if(format & 2)
			AddStream(p, streams->normals, first, num, VIF_UNPACK_V4_32, layout->commands[5]);
		if(hasUVs){
			AddMask(p, 0x50505050, 0.0f, 0.0f, 1.0f, 0.0f);
			AddStream(p, streams->uvs, first, num, VIF_UNPACK_V4_32_MASK, layout->commands[6]);
		}
		if(format & 8)
			AddStream(p, streams->unk_8, first, num, VIF_UNPACK_V4_32, layout->commands[7]);
		if(format & 0x10)
			AddStream(p, streams->unk_10, first, num, VIF_UNPACK_V4_32, layout->commands[8]);
		if(format & 0x20)
			AddStream(p, streams->unk_14, first, num, VIF_UNPACK_V4_32, layout->commands[9]);
		AddTag(p, DMA_RET, 0, 0);
	}
	return list;
}

cVertexList::cVertexList(uint32 numParts, void *buffer)
{
	m_numParts = numParts;
	m_parts = new void*[numParts];
	m_buffer = buffer;
}

uint32 cVertexList::GetNumParts() { return m_numParts; }
void *cVertexList::GetPart(uint32 n) { return m_parts[n]; }

extern uint8 vuProgram, VuMatrixProgram;	// 0x24B5A0, 0x24B860: code of vector unit 1, the start and the program that prepares the matrices

void
cMatrixState::Init()
{
	m_dma = DMA_RET | 4;
	m_unpack = VIF_UNPACK_V4_32 | 4 << 16 | 0x8000;
	*(uint32*)&m_matrix[0] = 0;
	m_start = (uint32)(&VuMatrixProgram - &vuProgram) >> 3 | VIF_MSCAL;
}

void
cMatrixState::SetModelMatrix(CMatrix &matrix)
{
	for(uint32 i = 0; i < 16; i++)
		m_matrix[i] = ((float*)&matrix)[i];
}
