// Lists for the DMA controller with the registers of a target; names ours
#pragma once
#include "picture.h"

enum {
	DMA_REF_NEXT = 0x30000000,
	DMA_CALL_TAG = 0x50000000,
	DMA_CNT_TAG = 0x10000000,
	DMA_RET_TAG = 0x60000000,
	DMA_END_TAG = 0x70000000
};
enum { VIF_MARK_CODE = 0x07000000, VIF_FLUSHA_CODE = 0x13000000, VIF_DIRECT_CODE = 0x50000000 };
#define GIF_REGISTERS(num) (1ULL << 60 | 1 << 15 | (num))

struct sGifTag {
	uint64 tag, regs;
	// the numbers of the registers are in the data
	void Set(uint32 numRegisters)
	{
		tag = GIF_REGISTERS(numRegisters);
		regs = 0xE;
	}
};
struct sListTag {
	uint64 dma;
	uint32 vif0, vif1;
	void Set(uint64 dma_, uint32 count, uint32 vif0_, uint32 vif1_)
	{
		dma = dma_ | count;
		vif0 = vif0_;
		vif1 = vif1_;
	}
	//! MAYBE: a helper of ours, whether the original had one is not known
	void SetCall(sGsList *next, uint32 count, uint32 vif0_, uint32 vif1_)
	{
		uint32 tag = DMA_CALL_TAG | count;
		Set((uint64)(uint32)next << 32 | tag, 0, vif0_, vif1_);
	}
};

// Registers of the GS that say where a context draws
struct sDrawTarget { // size 0x70
	sListTag m_tag;  // 0x00
	sGifTag m_gif;  // 0x10
	tGSRegister m_frame, m_zbuf, m_offset, m_scissor, m_test; // 0x20

	// 0x34FFE0
	void Set(uint32 context, uint32 address, int32 format, uint32 width, uint32 height, uint32 mask,
		uint32 depthAddress, uint32 depthFormat, int32 depthWrite, uint64 test, int32 forCall);
	uint32 GetOffsetX(); // 0x350160
	uint32 GetOffsetY(); // 0x350178
};
