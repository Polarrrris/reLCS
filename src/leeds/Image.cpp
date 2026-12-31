// base::cImage (0x1B5860-0x1B7A24): pictures in memory for the tool code; see image.h
#include "types.h"
#include "heap.h"
#include "stl.h"
#include "image.h"
#include "colourquantizer.h"

extern "C" float expf(float);

namespace base {

uint32
sPixel565::GetRed(uint16 pixel)
{
	return (pixel & 0x1F) << 3;
}

uint32
sPixel565::GetGreen(uint16 pixel)
{
	return (pixel & 0x7E0) >> 3;
}

uint32
sPixel565::GetBlue(uint16 pixel)
{
	return (pixel & 0xF800) >> 8;
}

uint32
sPixel565::GetAlpha(uint16 pixel)
{
	return 255;
}

uint16
sPixel565::Pack(uint8 r, uint8 g, uint8 b, uint8 a)
{
	return (b << 8 & 0xF800) | (g << 3 & 0x7E0) | r >> 3;
}

uint32
sPixel1555::GetRed(uint16 pixel)
{
	return (pixel & 0x1F) << 3;
}

uint32
sPixel1555::GetGreen(uint16 pixel)
{
	return (pixel & 0x3E0) >> 2;
}

uint32
sPixel1555::GetBlue(uint16 pixel)
{
	return (pixel & 0x7C00) >> 7;
}

uint32
sPixel1555::GetAlpha(uint16 pixel)
{
	return pixel & 0x8000 ? 255 : 0;
}

uint16
sPixel1555::Pack(uint8 r, uint8 g, uint8 b, uint8 a)
{
	int32 pixel = (b << 7 & 0x7C00) | (g << 2 & 0x3E0) | r >> 3;
	return a > 127 ? pixel | 0x8000 : pixel;
}

uint32
sPixel4444::GetRed(uint16 pixel)
{
	return (pixel & 0xF) << 4;
}

uint32
sPixel4444::GetGreen(uint16 pixel)
{
	return pixel & 0xF0;
}

uint32
sPixel4444::GetBlue(uint16 pixel)
{
	return (pixel & 0xF00) >> 4;
}

uint32
sPixel4444::GetAlpha(uint16 pixel)
{
	return (pixel & 0xF000) >> 8;
}

uint16
sPixel4444::Pack(uint8 r, uint8 g, uint8 b, uint8 a)
{
	uint16 pixel = (a << 8 & 0xF000) | (b << 4 & 0xF00);
	return pixel | (g & 0xF0) | r >> 4;
}

cImage::cImage()
{
	m_width = 0;
	m_pitch = 0;
	m_minPitch = 0;
	m_height = 0;
	m_format = FORMAT_8888;
	m_palette = nil;
	m_pixels = nil;
}

cImage::~cImage()
{
	if (m_palette)
		delete[] m_palette;
	if (m_pixels)
		delete[] m_pixels;
}

template<class T> static inline void
SwapValues(T &a, T &b)
{
	T old = a;
	a = b;
	b = old;
}

void
cImage::Swap(cImage &image)
{
	SwapValues(m_width, image.m_width);
	SwapValues(m_pitch, image.m_pitch);
	SwapValues(m_height, image.m_height);
	SwapValues(m_format, image.m_format);
	SwapValues(m_minPitch, image.m_minPitch);
	SwapValues(m_paletteFormat, image.m_paletteFormat);
	SwapValues(m_numColours, image.m_numColours);
	SwapValues(m_pixels, image.m_pixels);
	SwapValues(m_palette, image.m_palette);
}

cImage::cImage(const cImage &image)
{
	m_width = image.m_width;
	m_pitch = image.m_pitch;
	m_minPitch = image.m_minPitch;
	m_height = image.m_height;
	m_format = image.m_format;
	m_numColours = image.m_numColours;
	m_paletteFormat = image.m_paletteFormat;
	if (m_numColours) {
		m_palette = new uint8[GetPaletteSize()];
		uint32 size = GetPaletteSize();
		memcpy(m_palette, image.m_palette, size);
	} else
		m_palette = nil;
	if (image.m_pixels) {
		m_pixels = new uint8[m_pitch * m_height];
		memcpy(m_pixels, image.m_pixels, m_pitch * m_height);
	} else
		m_pixels = nil;
}

cImage &
cImage::operator=(const cImage &image)
{
	if (this == &image)
		return *this;
	{
		uint32 oldSize = m_pitch * m_height;
		uint32 oldPaletteSize = GetPaletteSize();
		m_width = image.m_width;
		m_pitch = image.m_pitch;
		m_minPitch = image.m_minPitch;
		m_height = image.m_height;
		m_format = image.m_format;
		m_paletteFormat = image.m_paletteFormat;
		m_numColours = image.m_numColours;
		if (m_numColours) {
			uint32 size = GetPaletteSize();
			if (m_palette) {
				// compares the size in bytes with the number of colours
				if (oldPaletteSize != m_numColours)
					m_palette = (uint8 *)cMainMemoryManager::Instance()->Realloc(m_palette, size, true);
			} else
				m_palette = new uint8[size];
			memcpy(m_palette, image.m_palette, size);
		} else {
			if (m_palette)
				delete[] m_palette;
			m_palette = nil;
		}
		if (image.m_pixels) {
			uint32 size = m_pitch * m_height;
			if (m_pixels) {
				if (size != oldSize)
					m_pixels = (uint8 *)cMainMemoryManager::Instance()->Realloc(m_pixels, size, true);
			} else
				m_pixels = new uint8[size];
			memcpy(m_pixels, image.m_pixels, size);
		} else {
			if (m_pixels)
				delete[] m_pixels;
			m_pixels = nil;
		}
	}
	return *this;
}

void
cImage::Clear()
{
	m_width = 0;
	m_pitch = 0;
	m_height = 0;
	m_numColours = 0;
	if (m_palette)
		delete[] m_palette;
	if (m_pixels)
		delete[] m_pixels;
	m_pixels = nil;
	m_palette = nil;
}

double
cImage::GetFilterRadius(eFilterTypes filter)
{
	switch (filter) {
	case FILTER_TRIANGLE: return 1.0;
	case FILTER_QUADRATIC: return 1.5;
	case FILTER_CUBIC_BSPLINE: return 2.0;
	case FILTER_CATMULL_ROM: return 2.0;
	case FILTER_GAUSSIAN: return 1.25;
	case FILTER_BOX:
	default: return 1.0;
	}
}

// Weight of a pixel at the distance x
double
cImage::Filter(double x, eFilterTypes filter)
{
	switch (filter) {
	case FILTER_TRIANGLE:
		if (x < -1.0)
			return 0.0;
		if (x < 0.0)
			return x + 1.0;
		if (x < 1.0)
			return 1.0 - x;
		return 0.0;
	case FILTER_QUADRATIC: {
		double t;
		if (x < -1.5)
			return 0.0;
		if (x < -0.5) {
			t = x + 1.5;
			return 0.5 * t * t;
		}
		if (x < 0.5)
			return 0.75 - x * x;
		if (x < 1.5) {
			t = x - 1.5;
			return 0.5 * t * t;
		}
		return 0.0;
	}
	case FILTER_CUBIC_BSPLINE: {
		double t;
		if (x < -2.0)
			return 0.0;
		if (x < -1.0) {
			t = x + 2.0;
			return t * t * t / 6.0;
		}
		if (x < 0.0)
			return (x * x * (-3.0 * x + -6.0) + 4.0) / 6.0;
		if (x < 1.0)
			return (x * x * (3.0 * x + -6.0) + 4.0) / 6.0;
		if (x < 2.0) {
			t = 2.0 - x;
			return t * t * t / 6.0;
		}
		return 0.0;
	}
	case FILTER_CATMULL_ROM:
		if (x < -2.0)
			return 0.0;
		if (x < -1.0)
			return 0.5 * (4.0 + x * (8.0 + x * (5.0 + x)));
		if (x < 0.0)
			return 0.5 * (2.0 + x * x * (-3.0 * x + -5.0));
		if (x < 1.0)
			return 0.5 * (2.0 + x * x * (3.0 * x + -5.0));
		if (x < 2.0)
			return 0.5 * (4.0 + x * (-8.0 + x * (5.0 - x)));
		return 0.0;
	case FILTER_GAUSSIAN: return expf(-2.0 * x * x) * __builtin_sqrtf(2.0f / PI);
	case FILTER_BOX:
	default:
		if (x < -0.5)
			return 0.0;
		if (x < 0.5)
			return 1.0;
		return 0.0;
	}
}

void
cImage::Create(uint32 width, uint32 height, eFormat format, uint32 minPitch, bool clear)
{
	Clear();
	m_width = width;
	m_minPitch = minPitch;
	m_format = format;
	uint32 pitch = (m_width * GetBitsPerPixel(format) + 7) / 8;
	m_height = height;
	m_pitch = pitch < m_minPitch ? m_minPitch : pitch;
	m_pixels = new uint8[m_pitch * height];
	if (clear)
		memset(m_pixels, 0, m_pitch * m_height);
}

sImageColour
cImage::Unpack(uint32 pixel, eFormat format)
{
	sImageColour colour;
	switch (format) {
	case FORMAT_8888: return *(sImageColour *)&pixel;
	case FORMAT_565:
		colour.r = sPixel565::GetRed(pixel);
		colour.g = sPixel565::GetGreen(pixel);
		colour.b = sPixel565::GetBlue(pixel);
		colour.a = sPixel565::GetAlpha(pixel);
		break;
	case FORMAT_1555:
		colour.r = sPixel1555::GetRed(pixel);
		colour.g = sPixel1555::GetGreen(pixel);
		colour.b = sPixel1555::GetBlue(pixel);
		colour.a = sPixel1555::GetAlpha(pixel);
		break;
	case FORMAT_4444:
		colour.r = sPixel4444::GetRed(pixel);
		colour.g = sPixel4444::GetGreen(pixel);
		colour.b = sPixel4444::GetBlue(pixel);
		colour.a = sPixel4444::GetAlpha(pixel);
		break;
	}
	return colour;
}

sImageColour
cImage::GetPixel(uint32 x, uint32 y) const
{
	const uint8 *row = m_pixels + m_pitch * y;
	// x becomes the value of the pixel
	if (GetBitsPerPixel(m_format) == 4) {
		if (x & 1)
			x = row[x / 2] >> 4;
		else
			x = row[x / 2] & 0xF;
	} else if (GetBitsPerPixel(m_format) == 8)
		x = row[x];
	else if (GetBitsPerPixel(m_format) == 16)
		x = ((uint16 *)row)[x];
	else
		x = ((uint32 *)row)[x];
	eFormat format = m_format;
	if (IsPalettised(format)) {
		if (GetBitsPerPixel(m_paletteFormat) == 16)
			x = ((uint16 *)m_palette)[x];
		else
			x = ((uint32 *)m_palette)[x];
		format = m_paletteFormat;
	}
	return Unpack(x, format);
}

void
cImage::SetRawPixel(uint32 x, uint32 y, uint32 pixel)
{
	uint8 *row = m_pixels + m_pitch * y;
	if (GetBitsPerPixel(m_format) == 4) {
		if (x & 1)
			row[x / 2] = (row[x / 2] & 0xF) | pixel << 4;
		else
			row[x / 2] = (row[x / 2] & 0xF0) | (pixel & 0xF);
	} else if (GetBitsPerPixel(m_format) == 8)
		row[x] = pixel;
	else if (GetBitsPerPixel(m_format) == 16)
		((uint16 *)row)[x] = pixel;
	else
		((uint32 *)row)[x] = pixel;
}

static inline uint32
PackColour(const sImageColour &colour, cImage::eFormat format)
{
	switch (format) {
	case cImage::FORMAT_8888: return *(uint32 *)&colour;
	case cImage::FORMAT_565: return sPixel565::Pack(colour.r, colour.g, colour.b, colour.a);
	case cImage::FORMAT_1555: return sPixel1555::Pack(colour.r, colour.g, colour.b, colour.a);
	case cImage::FORMAT_4444: return sPixel4444::Pack(colour.r, colour.g, colour.b, colour.a);
	default: return 0;
	}
}

void
cImage::SetPixel(uint32 x, uint32 y, sImageColour colour)
{
	uint32 pixel;
	if (IsPalettised(m_format))
		pixel = FindNearestColour(colour.r, colour.g, colour.b, colour.a);
	else
		pixel = PackColour(colour, m_format);
	SetRawPixel(x, y, pixel);
}

// What the dithering adds to the pixels that follow
struct sColourError {
	int32 r, g, b, a;
};

template<class T> static inline T
ClampColour(const T &value, const T &low, const T &high)
{
	return value < low ? low : high < value ? high : value;
}

// The last row stands for the row of the picture that is being changed, the ones before for the rows above
static const int32 FloydSteinberg[2][3] = { { 3, 5, 1 }, { 7, 0, 0 } };
static const int32 Jarvis[3][5] = { { 1, 3, 5, 3, 1 }, { 3, 5, 7, 5, 3 }, { 5, 7, 0, 0, 0 } };

// False if the picture has too many colours for the new format
bool
cImage::ChangeFormat(eFormat format, eDitherTypes dither, cColourQuantizer *quantizer, float ditherAmount)
{
	if (m_format == format)
		return true;
	if (IsPalettised(format)) {
		if (m_numColours == 0 || m_palette == nil || quantizer->m_numColours != 0) {
			if (quantizer->m_numColours == 0) {
				quantizer->AddImage(*this);
				if (format == FORMAT_PAL4)
					m_numColours = 16;
				else
					m_numColours = 256;
				quantizer->Build(m_numColours);
			}
			if (m_palette)
				delete[] m_palette;
			m_paletteFormat = FORMAT_8888;
			m_numColours = quantizer->m_numColours;
			m_palette = new uint8[m_numColours * 4];
			for (uint32 i = 0; i < m_numColours; i++) {
				const sQuantizerEntry &entry = quantizer->m_colours[i];
				m_palette[i * 4] = entry.m_blue;
				m_palette[i * 4 + 1] = entry.m_green;
				m_palette[i * 4 + 2] = entry.m_red;
				m_palette[i * 4 + 3] = entry.m_alpha;
			}
		}
	}
	if (format == FORMAT_PAL4 && m_numColours > 16)
		return false;
	if (format == FORMAT_PAL8 && m_numColours > 256)
		return false;

	cImage image;
	image.Create(m_width, m_height, format, m_minPitch, false);
	image.SetPalette(m_palette, m_numColours, m_paletteFormat);
	if (dither == DITHER_OFF || GetBitsPerPixel(format) == 32) {
		if (IsPalettised(format)) {
			for (uint32 y = 0; y < m_height; y++)
				for (uint32 x = 0; x < m_width; x++) {
					sImageColour colour = GetPixel(x, y);
					image.SetRawPixel(x, y, quantizer->Find(colour.a, colour.r, colour.g, colour.b));
				}
		} else {
			for (uint32 y = 0; y < m_height; y++)
				for (uint32 x = 0; x < m_width; x++)
					image.SetPixel(x, y, GetPixel(x, y));
		}
	} else if (dither == DITHER_FLOYD_STEINBERG || dither == DITHER_JARVIS) {
		sColourError *errors[3]; // of this row and the two before, with two pixels more at both ends
		for (uint32 i = 0; i < 3; i++) {
			errors[i] = new sColourError[m_width + 4];
			_STL::fill((int32 *)errors[i], (int32 *)(errors[i] + m_width + 4), 0);
		}
		int32 turn = -1;
		int32 direction = 1; // every second row runs backwards
		for (uint32 y = 0; y < m_height; y++) {
			for (int32 x = direction == 1 ? 0 : m_width - 1; x < m_width && x >= 0; x += direction) {
				sImageColour colour = GetPixel(x, y);
				int32 r = 0, g = 0, b = 0, a = 0;
				if (dither == DITHER_FLOYD_STEINBERG) {
					for (int32 i = -1; i < 2; i++)
						for (int32 j = 0; j < 2; j++) {
							int32 weight = FloydSteinberg[1 - j][i + 1];
							if (weight > 0) {
								int32 offset = i * direction + 2;
								r += errors[j][x + offset].r * weight;
								g += errors[j][x + offset].g * weight;
								b += errors[j][x + offset].b * weight;
								a += errors[j][x + offset].a * weight;
							}
						}
					r /= 160;
					g /= 160;
					b /= 160;
					a /= 160;
				} else {
					for (int32 i = -2; i < 3; i++)
						for (int32 j = 0; j < 3; j++) {
							int32 weight = Jarvis[2 - j][i + 2];
							if (weight > 0) {
								int32 offset = i * direction + 2;
								r += errors[j][x + offset].r * weight;
								g += errors[j][x + offset].g * weight;
								b += errors[j][x + offset].b * weight;
								a += errors[j][x + offset].a * weight;
							}
						}
					r /= 480;
					g /= 480;
					b /= 480;
					a /= 480;
				}
				colour.r = ClampColour(colour.r + r, 0, 255);
				colour.g = ClampColour(colour.g + g, 0, 255);
				colour.b = ClampColour(colour.b + b, 0, 255);
				colour.a = ClampColour(colour.a + a, 0, 255);
				if (IsPalettised(format))
					image.SetRawPixel(x, y, quantizer->Find(colour.a, colour.r, colour.g, colour.b));
				else
					image.SetPixel(x, y, colour);
				sImageColour result = image.GetPixel(x, y);
				errors[0][x + 2].r = (colour.r - result.r) * ditherAmount;
				errors[0][x + 2].g = (colour.g - result.g) * ditherAmount;
				errors[0][x + 2].b = (colour.b - result.b) * ditherAmount;
				errors[0][x + 2].a = (colour.a - result.a) * ditherAmount;
			}
			sColourError *oldest = errors[2];
			errors[2] = errors[1];
			errors[1] = errors[0];
			errors[0] = oldest;
			_STL::fill((int32 *)errors[0], (int32 *)(errors[0] + m_width + 4), 0);
			direction *= turn;
		}
		for (int32 i = 0; i < 3; i++)
			if (errors[i])
				delete[] errors[i];
	}
	Swap(image);
	return true;
}

void
cImage::SetPalette(const uint8 *palette, uint32 numColours, eFormat format)
{
	if (m_palette)
		delete[] m_palette;
	if (palette) {
		uint32 size = numColours * GetBitsPerPixel(format) / 8;
		m_palette = new uint8[size];
		memcpy(m_palette, palette, size);
		m_numColours = numColours;
		m_paletteFormat = format;
	} else {
		m_palette = nil;
		m_numColours = 0;
	}
}

static inline int32
Square(int32 x)
{
	return x * x;
}

uint32
cImage::FindNearestColour(uint8 r, uint8 g, uint8 b, uint8 a) const
{
	switch (m_paletteFormat) {
	case FORMAT_8888: {
		uint32 bestDistance = 0xFFFFFFFF;
		uint32 best = 0;
		const sImageColour *palette = (sImageColour *)m_palette;
		for (const sImageColour *colour = palette; colour != palette + m_numColours; colour++) {
			uint32 distance =
				Square(colour->r - r) + Square(colour->g - g) + Square(colour->b - b) + Square(colour->a - a);
			if (distance < bestDistance) {
				bestDistance = distance;
				best = colour - palette;
				if (distance == 0)
					return best;
			}
		}
		return best;
	}
	case FORMAT_565: {
		uint32 bestDistance = 0xFFFFFFFF;
		uint32 best = 0;
		const uint16 *palette = (uint16 *)m_palette;
		for (const uint16 *colour = palette; colour != palette + m_numColours; colour++) {
			uint32 distance = Square(sPixel565::GetRed(*colour) - r) + Square(sPixel565::GetGreen(*colour) - g) +
				Square(sPixel565::GetBlue(*colour) - b) + Square(sPixel565::GetAlpha(*colour) - a);
			if (distance < bestDistance) {
				bestDistance = distance;
				best = colour - palette;
				if (distance == 0)
					return best;
			}
		}
		return best;
	}
	case FORMAT_1555: {
		uint32 bestDistance = 0xFFFFFFFF;
		uint32 best = 0;
		const uint16 *palette = (uint16 *)m_palette;
		for (const uint16 *colour = palette; colour != palette + m_numColours; colour++) {
			uint32 distance = Square(sPixel1555::GetRed(*colour) - r) + Square(sPixel1555::GetGreen(*colour) - g) +
				Square(sPixel1555::GetBlue(*colour) - b) + Square(sPixel1555::GetAlpha(*colour) - a);
			if (distance < bestDistance) {
				bestDistance = distance;
				best = colour - palette;
				if (distance == 0)
					return best;
			}
		}
		return best;
	}
	case FORMAT_4444: {
		uint32 bestDistance = 0xFFFFFFFF;
		uint32 best = 0;
		const uint16 *palette = (uint16 *)m_palette;
		for (const uint16 *colour = palette; colour != palette + m_numColours; colour++) {
			uint32 distance = Square(sPixel4444::GetRed(*colour) - r) + Square(sPixel4444::GetGreen(*colour) - g) +
				Square(sPixel4444::GetBlue(*colour) - b) + Square(sPixel4444::GetAlpha(*colour) - a);
			if (distance < bestDistance) {
				bestDistance = distance;
				best = colour - palette;
				if (distance == 0)
					return best;
			}
		}
		return best;
	}
	default: return 0;
	}
}

}
