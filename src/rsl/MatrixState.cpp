#include "vertexlist.h"

enum { DMA_CNT = 0x10000000, DMA_REF = 0x30000000, DMA_RET = 0x60000000 };
enum {
	VIF_FLUSHE = 0x10000000,
	VIF_MSCAL = 0x14000000,
	VIF_STMASK = 0x20000000,
	VIF_STROW = 0x30000000,
	VIF_UNPACK_V4_32 = 0x6C000000,
	VIF_UNPACK_V4_32_MASK = 0x7C000000
};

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
