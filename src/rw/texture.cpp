// texture.cpp : textures of the disc -> RGBA. Palettes, and the order of the memory of the GS (GS User's Manual,
// chapter 8)
#include "gfx.h"
#include <vector>
namespace gfx {
// Place of a pixel in the memory of the GS. Pages of 8 KB with 32 blocks of 256 bytes, a block has 4 columns of 64
// bytes
static const Byte gBlocks32[4][8] = { { 0, 1, 4, 5, 16, 17, 20, 21 }, { 2, 3, 6, 7, 18, 19, 22, 23 },
	{ 8, 9, 12, 13, 24, 25, 28, 29 }, { 10, 11, 14, 15, 26, 27, 30, 31 } };
static const Byte gBlocks16[8][4] = { { 0, 2, 8, 10 }, { 1, 3, 9, 11 }, { 4, 6, 12, 14 }, { 5, 7, 13, 15 },
	{ 16, 18, 24, 26 }, { 17, 19, 25, 27 }, { 20, 22, 28, 30 }, { 21, 23, 29, 31 } };
static const Byte gColumn[2][8] = { { 0, 1, 4, 5, 8, 9, 12, 13 }, { 2, 3, 6, 7, 10, 11, 14, 15 } };

// width: of the buffer in 64 pixels. Results in the unit of the format
static Word
Place32(Word x, Word y, Word width)
{
	return ((y >> 5) * width + (x >> 6)) * 2048 + gBlocks32[y >> 3 & 3][x >> 3 & 7] * 64 + (y >> 1 & 3) * 16 +
		gColumn[y & 1][x & 7];
}
static Word
Place16(Word x, Word y, Word width)
{
	return ((y >> 6) * width + (x >> 6)) * 4096 + gBlocks16[y >> 3 & 7][x >> 4 & 3] * 128 +
		((y >> 1 & 3) * 16 + gColumn[y & 1][x & 7]) * 2 + (x >> 3 & 1);
}
static Word
ColumnOf(Word x, Word y)
{
	Word column = y >> 2 & 3, other = (column ^ y >> 1) & 1;
	return column * 16 + gColumn[y & 1][(x & 7) ^ other << 2];
}
static Word
Place8(Word x, Word y, Word width)
{
	return ((y >> 6) * (width >> 1) + (x >> 7)) * 8192 + gBlocks32[y >> 4 & 3][x >> 4 & 7] * 256 + ColumnOf(x, y) * 4 +
		(x >> 3 & 1) * 2 + (y >> 1 & 1);
}
static Word
Place4(Word x, Word y, Word width)
{
	return ((y >> 7) * (width >> 1) + (x >> 7)) * 16384 + gBlocks16[y >> 4 & 7][x >> 5 & 3] * 512 + ColumnOf(x, y) * 8 +
		(x >> 3 & 3) * 2 + (y >> 1 & 1);
}

static Word
BufferWidth(Word logWidth)
{
	return logWidth < 6 ? 1 : 1 << (logWidth - 6);
} // as in LoadTexture, 0x29E278

// Where the pixels of a swizzled picture lie in the data: the same for all of one size and depth, so it is worked out
// once. In bytes, or in halves of a byte
static const Word NOWHERE = 0xFFFFFFFF;  // not sent: 0
static std::vector<Word> gPlaces[2][16][16];

static const Word *
GetPlaces(Word w, Word h, bool eight)
{
	std::vector<Word> &places = gPlaces[eight][w & 15][h & 15];
	if (!places.empty())
		return places.data();
	// it was sent as a picture of half the size in both directions with four times the bits
	const Word width = 1 << w, height = 1 << h, lw = w - 1, lh = h - 1, bw = BufferWidth(lw),
			   pages = ((height >> 5) + 2) * ((width >> 6) + 2);
	const Word unit = eight ? 1 : 4; // pixels of the picture in the smallest thing that is sent: 8 bits of 32, 16 bits
	std::vector<Word> memory(pages * 2048 * (eight ? 4 : 2), NOWHERE);
	for (Word y = 0; y < 1u << lh; y++)
		for (Word x = 0; x < 1u << lw; x++) {
			const Word n = (y << lw) + x;
			if (eight) {
				for (Word k = 0; k < 4; k++)
					memory[Place32(x, y, bw) * 4 + k] = n * 4 + k;
			} else
				memory[Place16(x, y, bw)] = n * 4;
		}
	places.resize(width * height);
	const Word bw2 = BufferWidth(w);
	for (Word y = 0; y < height; y++)
		for (Word x = 0; x < width; x++) {
			const Word at = eight ? Place8(x, y, bw2) : Place4(x, y, bw2), from = memory[at / unit];
			places[(y << w) + x] = from == NOWHERE ? NOWHERE : from + at % unit;
		}
	return places.data();
}

void
DecodeTexture(const TextureData &d, Word level, Word *out)
{
	const Byte *pixels = (const Byte *)d.pixels;
	Word w = d.logWidth, h = d.logHeight, size = (d.depth << (w + h)) >> 3;
	for (Word i = 0; i < level; i++) {
		pixels += size;
		size >>= 2;
		if (w)
			w--;
		if (h)
			h--;
	}
	const bool eight = d.depth == 8;
	const Word num = 1 << (w + h);
	Word colours[256];
	for (Word i = 0; i < (eight ? 256u : 16u); i++) {
		const Byte *p = d.palette +
			(eight ? (i & 0xE7) | (i & 8) << 1 | (i & 0x10) >> 1 : i) * 4; // the palette lies in 16 x 16 colours, CSM1
		colours[i] = p[0] | p[1] << 8 | p[2] << 16 | (Word)p[3] << 24;
	}
	if (d.swizzled >> level & 1 && w && h) {
		const Word *places = GetPlaces(w, h, eight);
		if (eight)
			for (Word n = 0; n < num; n++)
				out[n] = colours[places[n] == NOWHERE ? 0 : pixels[places[n]]];
		else
			for (Word n = 0; n < num; n++)
				out[n] = colours[places[n] == NOWHERE ? 0 : pixels[places[n] >> 1] >> (places[n] & 1) * 4 & 0xF];
	} else if (eight)
		for (Word n = 0; n < num; n++)
			out[n] = colours[pixels[n]];
	else
		for (Word n = 0; n < num; n++)
			out[n] = colours[pixels[n >> 1] >> (n & 1) * 4 & 0xF];
}

Texture *
CreateTexture(const TextureData &d)
{
	Word *levels[8], num = d.numLevels < 1 ? 1 : d.numLevels > 7 ? 7 : d.numLevels;
	for (Word i = 0; i < num; i++) {
		Word w = d.logWidth > i ? d.logWidth - i : 0, h = d.logHeight > i ? d.logHeight - i : 0;
		levels[i] = new Word[1 << (w + h)];
		DecodeTexture(d, i, levels[i]);
	}
	Texture *texture = CreateTexture(1 << d.logWidth, 1 << d.logHeight, num, levels);
	for (Word i = 0; i < num; i++)
		delete[] levels[i];
	return texture;
}
}
