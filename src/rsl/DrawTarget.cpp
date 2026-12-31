// sDrawTarget, see DrawingBuffers.cpp. Names ours
#include "drawtarget.h"

void
sDrawTarget::Set(uint32 context, uint32 address, int32 format, uint32 width, uint32 height, uint32 mask,
	uint32 depthAddress, uint32 depthFormat, int32 depthWrite, uint64 test, int32 forCall)
{
	if (forCall)
		m_tag.Set(DMA_RET_TAG, 6, 0, VIF_DIRECT_CODE | 6);
	else
		m_tag.Set(DMA_CNT_TAG, 6, 0, VIF_DIRECT_CODE | 6);
	m_gif.Set(5);
	m_frame.reg = context + GS_FRAME_1;
	m_frame.value = (uint64)mask << 32 | format << 24 | (width >> 6) << 16 | address >> 11;
	m_zbuf.reg = context + GS_ZBUF_1;
	if (depthWrite)
		m_zbuf.value = (uint64)depthFormat << 24 | depthAddress >> 11;
	else
		m_zbuf.value = (uint64)depthFormat << 24 | 1ULL << 32 | depthAddress >> 11;
	m_offset.reg = context + GS_XYOFFSET_1;
	m_offset.value = (uint64)((2048 - (height >> 1)) << 4) << 32 | (2048 - (width >> 1)) << 4;
	m_scissor.reg = context + GS_SCISSOR_1;
	m_scissor.value = (uint64)height << 48 | (uint64)width << 16;
	m_test.reg = context + GS_TEST_1;
	m_test.value = test;
}

uint32
sDrawTarget::GetOffsetX()
{
	return m_offset.value >> 4;
}

uint32
sDrawTarget::GetOffsetY()
{
	return m_offset.value >> 36;
}
