// A texture with its colours and smaller pictures as a list for the DMA controller that can be called again and again.
// Nothing in the game calls it; names ours. The same steps as LoadTexture and LoadClut in Display.cpp
#include "display.h"
#include "pixelformats.h"

// 0x20CC38
void UploadTexture(
	uint8 *list, uint32 format, uint32 logWidth, uint32 logHeight, uint32 size, const void *data, uint32 address);

struct sGifTag {
	uint64 tag, regs;
};
struct sTextureListEnd {
	uint64 dma;
	uint32 vif0, vif1;
	sGifTag tag;
	tGSRegister regs[4];
};

struct sTextureDescription {
	uint32 m_context; // 0x00
	uint32 m_format; // 0x04
	int32 m_clutFormat; // 0x08
	uint32 m_logWidth; // 0x0C
	uint32 m_logHeight; // 0x10
	uint32 m_numMipmaps; // 0x14, with the large picture
	int32 m_alpha;  // 0x18
	uint8 m_transparency; // 0x1C
	const uint8 *m_data; // 0x20
	const void *m_clut; // 0x24
};

static inline uint64
PackMipmaps(uint32 address1, uint32 width1, uint32 address2, uint32 width2, uint32 address3, uint32 width3)
{
	return (uint64)width3 << 54 | (uint64)address3 << 40 | (uint64)width2 << 34 | (uint64)address2 << 20 |
		(uint64)width1 << 14 | address1;
}
static inline uint64
PackTexture(uint32 address, uint32 width, uint32 format, uint32 logWidth, uint32 logHeight, uint64 alpha)
{
	return (uint64)logHeight << 30 | alpha | (uint64)logWidth << 26 | (uint64)format << 20 | (uint64)width << 14 |
		address;
}
class cTextureListMaker {
public:
	uint8 unk_00[0x20];
	uint32 m_textureSpace[2]; // 0x20, addresses in the memory of the GS
	uint32 m_clutSpace[2];  // 0x28
	uint8 *(*m_alloc)(uint32 numQuads, void *data); // 0x30
	int32 unk_34;
	void *m_allocData;  // 0x38

	uint8 *Make(const sTextureDescription *texture, uint64 *tex0);
};

// tex0: the value for the register that selects the texture. Returns the list
uint8 *
cTextureListMaker::Make(const sTextureDescription *texture, uint64 *tex0) // 0x22EEB8
{
	uint32 address[8];
	uint32 bufferWidth[8]; // log2, in 64 pixels

	uint32 numUploads = texture->m_numMipmaps;
	*tex0 = 0;
	if (texture->m_clut)
		numUploads++;
	uint8 *list = m_alloc((numUploads * 0x80 + 0x60) >> 4, m_allocData);
	uint8 *current = list;
	if (texture->m_clut) {
		uint32 clutBits;
		switch (texture->m_clutFormat) {
		case PSM_CT32: clutBits = 32; break;
		case PSM_CT16:
		case PSM_CT16S: clutBits = 16; break;
		}
		if (texture->m_format == PSM_T8)
			UploadTexture(
				list, texture->m_clutFormat, 4, 4, clutBits << 5, texture->m_clut, m_clutSpace[texture->m_context]);
		else
			UploadTexture(
				list, texture->m_clutFormat, 3, 1, clutBits << 1, texture->m_clut, m_clutSpace[texture->m_context]);
		current += 0x80;
		//! @bug the format of the texture instead of the format of the colours
		*tex0 = (uint64)(m_clutSpace[texture->m_context] >> 6) << 37 | (uint64)texture->m_format << 51 | 1ULL << 61;
	}
	if (texture->m_data) {
		const uint8 *data = texture->m_data;
		uint32 bitsPerPixel;
		switch (texture->m_format) {
		case PSM_CT32: bitsPerPixel = 32; break;
		case PSM_CT24: bitsPerPixel = 24; break;
		case PSM_CT16:
		case PSM_CT16S: bitsPerPixel = 16; break;
		case PSM_T8:
		case PSM_T8H: bitsPerPixel = 8; break;
		case PSM_T4:
		case PSM_T4HL:
		case PSM_T4HH: bitsPerPixel = 4; break;
		}
		uint32 w = texture->m_logWidth, h = texture->m_logHeight;
		uint32 space = m_textureSpace[texture->m_context];
		for (uint32 i = 0; i < texture->m_numMipmaps; i++) {
			uint32 size = bitsPerPixel << (w + h) >> 3;
			address[i] = space;
			UploadTexture(current, texture->m_format, w, h, size, data, space);
			if (w < 6)
				bufferWidth[i] = 0;
			else
				bufferWidth[i] = w - 6;
			space += size >> 2;
			space = (space + 63) & ~63;
			data += size;
			if (w)
				w--;
			if (h)
				h--;
			current += 0x80;
		}

		sTextureListEnd *packet = (sTextureListEnd *)current;
		packet->dma = 0x60000000 | 5; // `ret`
		packet->vif0 = 0;
		packet->vif1 = 0x50000000 | 5; // DIRECT
		packet->tag.tag = 1ULL << 60 | 1 << 15 | 4;
		packet->tag.regs = 0xE;
		packet->regs[0].reg = GS_TEXA;
		packet->regs[0].value = (uint64)texture->m_transparency << 32;
		packet->regs[1].reg = (uint32)(texture->m_context + GS_MIPTBP1_1);
		packet->regs[1].value = PackMipmaps(address[1] >> 6, 1 << bufferWidth[1], address[2] >> 6, 1 << bufferWidth[2],
			address[3] >> 6, 1 << bufferWidth[3]);
		packet->regs[2].reg = (uint32)(texture->m_context + GS_MIPTBP2_1);
		packet->regs[2].value = PackMipmaps(address[4] >> 6, 1 << bufferWidth[4], address[5] >> 6, 1 << bufferWidth[6],
			address[6] >> 6, 1 << bufferWidth[6]);
		packet->regs[3].reg = GS_TEXFLUSH;
		packet->regs[3].value = 0x42; // any value

		space = m_textureSpace[texture->m_context];
		//! MAYBE: set before the branch, needed for the match
		uint64 useAlpha = 1ULL << 34; // TCC, set before the branch as in LoadTexture (Display.cpp)
		if (texture->m_alpha)
			*tex0 |= PackTexture(space >> 6, 1 << bufferWidth[0], texture->m_format, texture->m_logWidth,
				texture->m_logHeight, useAlpha);
		else
			*tex0 |= PackTexture(
				space >> 6, 1 << bufferWidth[0], texture->m_format, texture->m_logWidth, texture->m_logHeight, 0);
	}
	return list;
}
