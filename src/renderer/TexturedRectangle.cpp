// Rectangles with a part of a texture, in strips like those of Rectangle.cpp. Names ours
#include "picture.h"

struct sLinear {
	float scale, offset;
};

static uint32 *AllocFromDisplayList(uint32 numQuads);
static uint32 *AllocFromHeap(uint32 numQuads);
static sGsList *MakeTexturedRectangle(const sDisplayRect *source, const sDisplayRect *dest, uint32 x, uint32 y,
	uint64 primitive, uint32 *(*alloc)(uint32), int32 forCall, CRGBA colour);
static uint32 ToFixed4(float x);
static float NextStrip(uint32 end, int32 *atEnd, float x);
static void GetMapping(const sDisplayRect *from, const sDisplayRect *to, sLinear *map);

void
DrawRectangle(const sDisplayRect *source, const sDisplayRect *dest, uint32 x, uint32 y, uint64 primitive,
	CRGBA colour) // 0x2E75A8
{
	MakeTexturedRectangle(source, dest, x, y, primitive, AllocFromDisplayList, 0, colour);
}

sGsList *
CreateTexturedRectangleList(const sDisplayRect *source, const sDisplayRect *dest, uint32 x, uint32 y, uint64 primitive,
	CRGBA colour) // 0x2E75D8, for the movie player
{
	return MakeTexturedRectangle(source, dest, x, y, primitive, AllocFromHeap, 1, colour);
}

static uint32 *
AllocFromDisplayList(uint32 numQuads)
{
	return (uint32 *)gDisplayList.Alloc(numQuads * 16);
} // 0x2E7608
static uint32 *
AllocFromHeap(uint32 numQuads)
{
	return (uint32 *)new uint64[numQuads * 2];
} // 0x2E7628

//! MAYBE: a helper of ours, whether the original had one is not known
inline uint64
HalfColour(const CRGBA &c)
{
	uint64 b = c.b;
	return (uint64)(c.a >> 1) << 24 | (b >> 1) << 16 | (uint64)(c.g >> 1) << 8 | (uint64)(c.r >> 1);
}

// Draws a part of a texture into a rectangle; a new strip begins where the page of the texture or of the picture
// changes
static sGsList *
MakeTexturedRectangle(const sDisplayRect *source, const sDisplayRect *dest, uint32 x, uint32 y, uint64 primitive,
	uint32 *(*alloc)(uint32), int32 forCall, CRGBA colour) // 0x2E7648
{
	sLinear toDest, toSource;
	GetMapping(source, dest, &toDest);
	GetMapping(dest, source, &toSource);
	int32 sourceEnd = 0, destEnd = 0;
	uint32 num = 2;
	float s = source->x;
	float left = dest->x;
	float d = NextStrip(dest->x + dest->w, &destEnd, left);
	while (!sourceEnd) {
		s = NextStrip(source->x + source->w, &sourceEnd, s);
		if (d <= toDest.scale * s + toDest.offset) {
			s = toSource.scale * d + toSource.offset;
			if (destEnd)
				sourceEnd = 1;
			else
				sourceEnd = 0;
			d = NextStrip(dest->x + dest->w, &destEnd, d);
		}
		num += 2;
	}
	num = num * 3 + 1;
	sGsList *list;
	if (forCall)
		list = (sGsList *)alloc((num * 16 + 0x30) >> 4);
	else
		list = (sGsList *)alloc((num * 16 + 0x20) >> 4);
	//! MAYBE: calculated before the list is written, needed for the match
	uint32 direct = (num + 1) | 0x51000000;
	list->dma = (num + 1) | 0x10000000;
	list->vif0 = 0;
	list->vif1 = direct;
	list->gif = PackGifTag(num, 1);
	list->regs = 0xE;
	list->data[0].value = primitive;
	list->data[0].reg = GS_PRIM;

	sGsRegister *p = &list->data[1];
	sourceEnd = 0;
	destEnd = 0;
	s = source->x;
	left = dest->x;
	d = NextStrip(dest->x + dest->w, &destEnd, left);
	p[0].reg = GS_UV;
	p[0].value = PackXY(ToFixed4(s + 0.5f), ToFixed4(source->y + 0.5f));
	p[1].reg = GS_RGBAQ;
	p[1].value = HalfColour(colour);
	p[2].reg = GS_XYZ2;
	p[2].value = PackXY(ToFixed4(left + x), ToFixed4(dest->y + y));
	p[3].reg = GS_UV;
	p[3].value = PackXY(ToFixed4(s + 0.5f), ToFixed4(source->y + source->h + 0.5f));
	p[4].reg = GS_RGBAQ;
	p[4].value = HalfColour(colour);
	p[5].reg = GS_XYZ2;
	p[5].value = PackXY(ToFixed4(left + x), ToFixed4(dest->y + y + dest->h));
	p += 6;
	while (!sourceEnd) {
		s = NextStrip(source->x + source->w, &sourceEnd, s);
		float mapped = toDest.scale * s + toDest.offset;
		if (d <= mapped) {
			left = d;
			s = toSource.scale * left + toSource.offset;
			if (destEnd)
				sourceEnd = 1;
			else
				sourceEnd = 0;
			d = NextStrip(dest->x + dest->w, &destEnd, d);
		} else
			left = mapped;
		p[0].reg = GS_UV;
		p[0].value = PackXY(ToFixed4(s + 0.5f), ToFixed4(source->y + 0.5f));
		p[1].reg = GS_RGBAQ;
		p[1].value = HalfColour(colour);
		p[2].reg = GS_XYZ2;
		p[2].value = PackXY(ToFixed4(left + x), ToFixed4(dest->y + y));
		p[3].reg = GS_UV;
		p[3].value = PackXY(ToFixed4(s + 0.5f), ToFixed4(source->y + source->h + 0.5f));
		p[4].reg = GS_RGBAQ;
		p[4].value = HalfColour(colour);
		p[5].reg = GS_XYZ2;
		p[5].value = PackXY(ToFixed4(left + x), ToFixed4(dest->y + y + dest->h));
		p += 6;
	}
	if (forCall) {
		sGsList *end = (sGsList *)p;
		end->dma = 0x60000000; // `ret`
		end->vif0 = 0;
		end->vif1 = 0;
	}
	return list;
}

static uint32
ToFixed4(float x) // 0x2E7E00: four bits behind the point
{
	return x * 16.0f;
}

static float
Truncate(
	float x) // 0x2E7E28: whole part of a number that is not negative, without the conversion to int; below 1 it is 0
{
	uint32 bits = *(uint32 *)&x;
	if (x < 1.0f)
		return 0.0f;
	bits &= ~(0x7FFFFF >> ((bits >> 23) + 1));
	return *(float *)&bits;
}

// The next multiple of 32, or the end
static float
NextStrip(uint32 end, int32 *atEnd, float x) // 0x2E7E78
{
	uint32 n = (uint32)(Truncate(x));
	*atEnd = 0;
	int32 step;
	if ((n & 31) == 0)
		step = 32;
	else
		step = ((n + 31) & ~31) - n;
	uint32 next = n + step;
	if (next >= end) {
		*atEnd = 1;
		return end;
	}
	*atEnd = 0;
	return next;
}

static void
GetMapping(const sDisplayRect *from, const sDisplayRect *to, sLinear *map) // 0x2E7F50: only across
{
	map->scale = to->w / from->w;
	map->offset = to->x - from->x * to->w / from->w;
}
