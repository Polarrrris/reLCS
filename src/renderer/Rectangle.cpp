// Rectangles in one colour. They are drawn in strips 32 pixels wide: that is the size of the pages of the texture
// memory, the GS is faster then. Names ours
#include "picture.h"

static void SetRectangleColour(uint32 r, uint32 g, uint32 b, uint32 a, sGsList *list);
static uint32 *AllocFromDisplayList(uint32 numQuads);
static uint32 *AllocFromHeap(uint32 numQuads);
static sGsList *MakeRectangle(uint32 width, uint32 height, uint32 x, uint32 y, uint32 *(*alloc)(uint32), int32 forCall);
static uint32 ToFixed4(float x);

// Draws a rectangle in one colour with context 1; x and y in the coordinates of the GS (centre 0x800)
void
ClearRectangle(uint32 width, uint32 height, uint32 a, uint32 b, uint32 g, uint32 r, uint32 x, uint32 y) // 0x20CD68
{
	sGsList *list = MakeRectangle(width, height, x, y, AllocFromDisplayList, 0);
	SetRectangleColour(r, g, b, a, list);
}

// The same as a list on the heap that can be called; only the movie player uses it
sGsList *
CreateRectangleList(uint32 width, uint32 height, uint32 a, uint32 b, uint32 g, uint32 r, uint32 x, uint32 y) // 0x20CDE0
{
	sGsList *list = MakeRectangle(width, height, x, y, AllocFromHeap, 1);
	SetRectangleColour(r, g, b, a, list);
	return list;
}

static void
SetRectangleColour(uint32 r, uint32 g, uint32 b, uint32 a, sGsList *list) // 0x20CE68
{
	list->data[1].value = (uint64)(uint8)a << 24 | (uint64)(uint8)b << 16 | (uint64)(uint8)g << 8 | (uint8)r;
}

static uint32 *
AllocFromDisplayList(uint32 numQuads)
{
	return (uint32 *)gDisplayList.Alloc(numQuads * 16);
} // 0x20CE98
static uint32 *
AllocFromHeap(uint32 numQuads)
{
	return (uint32 *)new uint64[numQuads * 2];
} // 0x20CEB8

static sGsList *
MakeRectangle(uint32 width, uint32 height, uint32 x, uint32 y, uint32 *(*alloc)(uint32), int32 forCall) // 0x20CED8
{
	uint32 numVertices = ((width >> 5) + 1) * 2;
	sGsList *list = (sGsList *)alloc(numVertices + 4);
	if (forCall) {
		list->dma = numVertices + 3 | 0x60000000; // `ret`
		list->vif0 = 0;
		list->vif1 = numVertices + 3 | 0x50000000; // DIRECT
	} else {
		list->dma = numVertices + 3 | 0x10000000; // `cnt`
		list->vif0 = 0;
		list->vif1 = numVertices + 3 | 0x50000000; // DIRECT
	}
	list->gif = PackGifTag(numVertices + 2, 1);
	list->regs = 0xE;
	list->data[0].value = 0x10C; // strip of triangles, IIP, FST
	list->data[0].reg = GS_PRIM;
	list->data[1].reg = GS_RGBAQ;
	list->data[1].value = 0x80808080; // the caller puts the colour here
	float left = x;
	//! MAYBE: a variable of its own is needed for the match
	float step = 32.0f;
	sGsRegister *p = &list->data[2];
	for (uint32 i = 0; i < numVertices >> 1; i++) {
		p[0].reg = GS_XYZ2;
		p[0].value = PackXY(ToFixed4(left), ToFixed4(y));
		p[1].reg = GS_XYZ2;
		p[1].value = PackXY(ToFixed4(left), ToFixed4(y + height));
		p += 2;
		left += step;
	}
	return list;
}

static uint32
ToFixed4(float x) // 0x20D130: four bits behind the point; the same function as ToFixed4, each of the two
				  // original files has its own
{
	return x * 16.0f;
}
