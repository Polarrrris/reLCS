#pragma once
#include "types.h"

// base::cImage: a picture in memory with a pixel format and, for the two palettised ones, a palette. Only the tool code
// in the program uses it (the conversion with the colour quantizer); nothing in the released game calls it. The class
// and eFormat, eFilterTypes, Format, Resample are names from the table, the rest is ours. Red is the lowest component
// of the 16-bit formats, as in the GS
namespace base {

class cColourQuantizer;

// one pixel as it stands in a 32-bit picture
struct sImageColour {
	uint8 b, g, r, a;

	sImageColour() {}
	sImageColour(const sImageColour &colour) { *this = colour; }
};

struct sPixel565 {
	static uint32 GetRed(uint16 pixel);
	static uint32 GetGreen(uint16 pixel);
	static uint32 GetBlue(uint16 pixel);
	static uint32 GetAlpha(uint16 pixel);
	static uint16 Pack(uint8 r, uint8 g, uint8 b, uint8 a);
};

struct sPixel1555 {
	static uint32 GetRed(uint16 pixel);
	static uint32 GetGreen(uint16 pixel);
	static uint32 GetBlue(uint16 pixel);
	static uint32 GetAlpha(uint16 pixel);
	static uint16 Pack(uint8 r, uint8 g, uint8 b, uint8 a);
};

struct sPixel4444 {
	static uint32 GetRed(uint16 pixel);
	static uint32 GetGreen(uint16 pixel);
	static uint32 GetBlue(uint16 pixel);
	static uint32 GetAlpha(uint16 pixel);
	static uint16 Pack(uint8 r, uint8 g, uint8 b, uint8 a);
};

class cImage {
public:
	enum eFormat { FORMAT_8888, FORMAT_565, FORMAT_1555, FORMAT_4444, FORMAT_PAL8, FORMAT_PAL4 };
	// see Filter
	enum eFilterTypes {
		FILTER_BOX,
		FILTER_TRIANGLE,
		FILTER_QUADRATIC,
		FILTER_CUBIC_BSPLINE,
		FILTER_CATMULL_ROM,
		FILTER_GAUSSIAN
	};
	enum eDitherTypes { DITHER_OFF, DITHER_NEAREST, DITHER_FLOYD_STEINBERG, DITHER_JARVIS };

	uint32 m_width; // 0x00
	uint32 m_pitch; // 0x04: bytes of a row
	uint32 m_minPitch; // 0x08
	uint32 m_height; // 0x0C
	eFormat m_format; // 0x10
	uint32 m_numColours; // 0x14: of the palette
	eFormat m_paletteFormat; // 0x18
	uint8 *m_palette; // 0x1C
	uint8 *m_pixels; // 0x20

	static inline uint32 GetBitsPerPixel(eFormat format)
	{
		switch (format) {
		case FORMAT_8888: return 32;
		case FORMAT_565:
		case FORMAT_1555:
		case FORMAT_4444: return 16;
		case FORMAT_PAL8: return 8;
		case FORMAT_PAL4: return 4;
		default: return 0;
		}
	}
	static inline bool IsPalettised(eFormat format)
	{
		switch (format) {
		case FORMAT_8888:
		case FORMAT_565:
		case FORMAT_1555:
		case FORMAT_4444: return false;
		case FORMAT_PAL8:
		case FORMAT_PAL4: return true;
		default: return false;
		}
	}
	uint32 GetPaletteSize() const { return m_numColours * GetBitsPerPixel(m_paletteFormat) / 8; }

	cImage(); // 0x1B59A0
	~cImage(); // 0x1B59C8
	void Swap(cImage &image); // 0x1B5A30
	cImage(const cImage &image); // 0x1B5AC8
	cImage &operator=(const cImage &image); // 0x1B5C48
	void Clear(); // 0x1B5E78
	double GetFilterRadius(eFilterTypes filter); // 0x1B5ED8
	double Filter(double x, eFilterTypes filter); // 0x1B5F48
	void Create(uint32 width, uint32 height, eFormat format, uint32 minPitch, bool clear); // 0x1B64F0
	static sImageColour Unpack(uint32 pixel, eFormat format); // 0x1B6610
	sImageColour GetPixel(uint32 x, uint32 y) const; // 0x1B6738
	void SetRawPixel(uint32 x, uint32 y, uint32 pixel); // 0x1B6978
	void SetPixel(uint32 x, uint32 y, sImageColour colour); // 0x1B6AF0
	// 0x1B6C28
	bool ChangeFormat(eFormat format, eDitherTypes dither, cColourQuantizer *quantizer, float ditherAmount);
	void SetPalette(const uint8 *palette, uint32 numColours, eFormat format); // 0x1B75A8
	uint32 FindNearestColour(uint8 r, uint8 g, uint8 b, uint8 a) const; // 0x1B7690
};

}
