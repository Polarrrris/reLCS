// cVertexList (0x17C9E0-0x17CEB4) and cMatrixState (0x2EA220-0x2EA290)
#include "matrix.h"
#include "display.h"
#include "vertexformats.h"
#include "stages.h"
#include "vertexlist.h"

struct sVifTag {
	uint64 dma;
	uint32 vif0, vif1; // one quadword
	void Set(uint32 a, uint32 b, uint32 d, uint32 addr = 0)
	{
		dma = d | (uint64)addr << 32;
		vif0 = a;
		vif1 = b;
	}
};
enum { DMA_CNT = 0x10000000, DMA_REF = 0x30000000, DMA_RET = 0x60000000 };
enum {
	VIF_FLUSHE = 0x10000000,
	VIF_MSCAL = 0x14000000,
	VIF_STMASK = 0x20000000,
	VIF_STROW = 0x30000000,
	VIF_UNPACK_V4_32 = 0x6C000000,
	VIF_UNPACK_V4_32_MASK = 0x7C000000
};

//! MAYBE: this helper and the next two are ours, whether the original had them is not known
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
	*(CVuVector *)p = CVuVector(x, y, z, w);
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
	uint32 first = 0;
	while (first != numVertices) {
		uint32 num = layout->numVertices;
		uint32 next;
		if (first + num >= numVertices)
			next = numVertices;
		else
			next = first + num - 2;
		first = next;
		numParts++;
	}

	uint32 bits = format;
	int32 numTags = 3;
	for (; bits; bits >>= 1)
		numTags += bits & 1;
	if (format & VERTEX_POSITIONS)
		numTags += 3;
	if (format & VERTEX_UVS)
		numTags += 3;
	sVifTag *p = (sVifTag *)new uint8[numTags * numParts * sizeof(sVifTag)];
	cVertexList *list = new cVertexList(numParts, p);

	uint32 part = 0;
	first = 0;
	while (first != numVertices) {
		uint32 next;
		uint32 num = layout->numVertices;
		if (first + num >= numVertices) {
			next = numVertices;
			num = numVertices - first;
		} else
			next = first + num - 2;
		list->m_parts[part++] = p;

		p->Set(VIF_FLUSHE, (layout->commands[4] - 1) | VIF_UNPACK_V4_32 | 1 << 16, DMA_CNT | 1);
		p++;
		uint32 *header = (uint32 *)p;
		header[0] = 0;
		header[1] = 0;
		header[2] = num;
		header[3] = num | 0x8000;
		p++;
		if (format & VERTEX_POSITIONS) {
			p->Set(VIF_STMASK, 0x40404040, DMA_REF);
			p++;
			p->Set(0, VIF_STROW, DMA_CNT | 1);
			p++;
			*(CVuVector *)p = CVuVector(0.0f, 0.0f, 0.0f, 0.0f);
			p++;
			uint32 address = first * 16 + (uint32)streams->positions;
			uint32 command = layout->commands[4] | VIF_UNPACK_V4_32_MASK;
			p->Set(0, num << 16 | command, num | DMA_REF, address);
			p++;
		}
		if (format & VERTEX_NORMALS) {
			uint32 address = first * 16 + (uint32)streams->normals;
			uint32 command = layout->commands[5] | VIF_UNPACK_V4_32;
			p->Set(0, num << 16 | command, num | DMA_REF, address);
			p++;
		}
		if (format & VERTEX_UVS) {
			p->Set(VIF_STMASK, 0x50505050, DMA_REF);
			p++;
			p->Set(0, VIF_STROW, DMA_CNT | 1);
			p++;
			*(CVuVector *)p = CVuVector(0.0f, 0.0f, 1.0f, 0.0f);
			p++;
			uint32 address = first * 16 + (uint32)streams->uvs;
			uint32 command = layout->commands[6] | VIF_UNPACK_V4_32_MASK;
			p->Set(0, num << 16 | command, num | DMA_REF, address);
			p++;
		}
		if (format & VERTEX_COLOURS) {
			uint32 address = first * 16 + (uint32)streams->unk_8;
			uint32 command = layout->commands[7] | VIF_UNPACK_V4_32;
			p->Set(0, num << 16 | command, num | DMA_REF, address);
			p++;
		}
		if (format & VERTEX_WEIGHTS) {
			uint32 address = first * 16 + (uint32)streams->unk_10;
			uint32 command = layout->commands[8] | VIF_UNPACK_V4_32;
			p->Set(0, num << 16 | command, num | DMA_REF, address);
			p++;
		}
		if (format & VERTEX_UNK_20) {
			uint32 address = first * 16 + (uint32)streams->unk_14;
			uint32 command = layout->commands[9] | VIF_UNPACK_V4_32;
			p->Set(0, num << 16 | command, num | DMA_REF, address);
			p++;
		}
		p->Set(0, 0, DMA_RET);
		p++;
		first = next;
	}
	return list;
}

cVertexList::cVertexList(uint32 numParts, void *buffer)
{
	m_numParts = numParts;
	m_parts = new void *[numParts];
	m_buffer = buffer;
}

uint32
cVertexList::GetNumParts()
{
	return m_numParts;
}
void *
cVertexList::GetPart(uint32 n)
{
	return m_parts[n];
}

extern uint8 vuProgram,
	VuMatrixProgram; // 0x24B5A0, 0x24B860: code of vector unit 1, the start and the program that prepares the matrices

void
cMatrixState::Init()
{
	m_dma = DMA_RET | 4;
	m_unpack = VIF_UNPACK_V4_32 | 4 << 16 | 0x8000;
	*(uint32 *)&m_matrix[0] = 0;
	m_start = (uint32)(&VuMatrixProgram - &vuProgram) >> 3 | VIF_MSCAL;
}

void
cMatrixState::SetModelMatrix(CMatrix &matrix)
{
	for (uint32 i = 0; i < 16; i++)
		m_matrix[i] = ((float *)&matrix)[i];
}
