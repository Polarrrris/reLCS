// Drawing of vertices that the game makes itself, in two and three dimensions (0x2B0C40-0x2B25A8). Names without a
// remark at the declaration are ours
#include "vumath.h"
#include "display.h"
#include "vertexformats.h"
#include "rsl.h"
#include "render.h"
#include "lights.h"

#define DMA_CNT 0x10000000

struct sGifTag {
	uint64 lo, hi;
} __attribute__((aligned(16))); // copied as a whole

//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
AddQuad(const sGifTag &q)
{
	sGifTag *p = (sGifTag *)gDisplayList.m_current;
	*p++ = q;
	gDisplayList.m_current = (uint8 *)p;
}
static inline uint16
GetIndex(const uint16 *indices, uint32 i)
{
	return indices ? indices[i] : i;
}
//! MAYBE: this helper and the next one are ours, whether the original had them is not known
static inline const cVertex2D *
GetVertex(const cVertex2D *vertices, const uint16 *indices, uint32 i)
{
	return vertices + GetIndex(indices, i);
}
static inline int32
GsPrimitive(uint64 type, uint64 smooth, uint64 textured, uint64 blended, uint64 context)
{
	return type | smooth << 3 | textured << 4 | blended << 6 | context << 9;
}

void InitDisplay(); // 0x29CF80
extern uint8 StagePosition, StageUV; // 0x24BC70, 0x24CB50
extern uint8 Stage3D, Stage3DEnd; // 0x11B820, 0x11B8B0

int32 gHalfColours2D = 1; // 0x3D71C0: the colours for the GS go to 128; CClouds::RenderBackground switches it off
static cVertex3D *gVertices3D = nil; // 0x3D71D0
static uint32 gNumVertices3D = 0; // 0x3D71D4
static cStageList *gStages3D = nil; // 0x3D71D8
static cShader *gShader3D = nil; // 0x3D71DC
static void *gFunctions3D[2] = { &Stage3D, (void *)-1 }; // 0x3D71E0
static int32 gNoDrawing2D = false; // 0x3D71E8, never set
int32 gClipping2D = false;  // 0x3D71EC, set by CParticle::Render for the smoke types
int32 gFans2D = false;   // 0x3D71F0, set by CParticle::Render: draw two triangles as a fan
static sLinePoint gLine[2];  // 0x43DEC0
static cVertex2D gClipped[16];  // 0x43DEF0, size not known

static void Init3D();

void
InitDrawVertBuffers()
{
	InitDisplay();
	Init3D();
	GetDisplayState();
}

static void
Init3D() // 0x2B0C70
{
	gStages3D = new cStageList;
	gStages3D->Add(&Stage3D, &Stage3DEnd, 0, gFunctions3D, nil, nil);
	gStages3D->SetLit(true);
	gShader3D = new cShader(gStages3D);
	gShader3D->Begin();
	gShader3D->AddStage(&StagePosition);
	gShader3D->AddStage(&Stage3D);
	gShader3D->AddStage(&StageUV);
	gShader3D->End();
}

static void
unk_2B0D28(uint32 type, uint32 flags, uint32 num, uint16 *indices, cVertex2D *vertices)
{
} // empty

// The area that the GS can draw without errors, a bit smaller
#define GUARD_LEFT -1726.0f
#define GUARD_TOP -1822.0f
#define GUARD_RIGHT 2366.0f
#define GUARD_BOTTOM 2270.0f

static bool
IsOutside(const cVertex2D *v) // 0x2B0D30
{
	int32 x = v->x;
	int32 y = v->y;
	if (x < GUARD_LEFT)
		return true;
	if (y < GUARD_TOP)
		return true;
	if (x >= GUARD_RIGHT)
		return true;
	if (y >= GUARD_BOTTOM)
		return true;
	return false;
}

static float
DistanceToSide(const cVertex2D *v, int32 side) // 0x2B0DE0
{
	switch (side) {
	case 0: return v->y - GUARD_TOP;
	case 1: return GUARD_BOTTOM - v->y;
	case 2: return v->x - GUARD_LEFT;
	case 3: return GUARD_RIGHT - v->x;
	}
	return 0.0f;
}

static float
Interpolate(float a, float b, float t) // 0x2B0E98
{
	return a + (b - a) * t;
}

static void
Interpolate(const cVertex2D *a, const cVertex2D *b, cVertex2D *out, float t) // 0x2B0EA8
{
	out->x = Interpolate(a->x, b->x, t);
	out->y = Interpolate(a->y, b->y, t);
	out->z = Interpolate(a->z, b->z, t);
	out->u = (int32)(Interpolate(a->u * (1.0f / 32768.0f), b->u * (1.0f / 32768.0f), t) * 32768.0f + 0.5f);
	out->v = (int32)(Interpolate(a->v * (1.0f / 32768.0f), b->v * (1.0f / 32768.0f), t) * 32768.0f + 0.5f);
	uint8 red = (int32)Interpolate(a->r, b->r, t);
	uint8 green = (int32)Interpolate(a->g, b->g, t);
	uint8 blue = (int32)Interpolate(a->b, b->b, t);
	uint8 alpha = (int32)Interpolate(a->a, b->a, t);
	out->r = red;
	out->g = green;
	out->b = blue;
	out->a = alpha;
}

// Cuts a polygon at the four sides. The result goes to gClipped; false: nothing to cut
static bool
ClipPolygon(const cVertex2D *vertices, const uint16 *indices, int32 *num) // 0x2B1120
{
	cVertex2D buffers[2][16];
	bool cut = false;
	int32 current = 0;
	int32 i;
	for (i = 0; i != *num; i++) {
		const cVertex2D *w = GetVertex(vertices, indices, i);
		cVertex2D *v = &buffers[0][i];
		*v = *w;
		if (IsOutside(v))
			cut = true;
	}
	if (!cut)
		return false;
	for (i = 0; i != 4; i++) {
		int32 other = current ^ 1;
		cVertex2D *in = buffers[current];
		cVertex2D *first = in;
		cVertex2D *out = buffers[other];
		cVertex2D *start = out;
		for (int32 j = 0; j != *num; j++, in++) {
			cVertex2D *next = j == *num - 1 ? first : in + 1;
			float distance1 = DistanceToSide(in, i);
			float distance2 = DistanceToSide(next, i);
			bool outside1 = distance1 < 0.0f;
			bool outside2 = distance2 < 0.0f;
			if (!outside1 && outside2) {
				*out++ = *in;
				Interpolate(in, next, out++, distance1 / (distance1 - distance2));
			} else if (outside1 && !outside2) {
				Interpolate(in, next, out, distance1 / (distance1 - distance2));
				out++;
			} else if (!outside1 && !outside2)
				*out++ = *in;
		}
		current ^= 1;
		*num = out - start;
		if ((uint32)*num < 3)
			return true;
	}
	for (i = 0; i != *num; i++)
		gClipped[i] = buffers[current][i];
	return true;
}

// Puts the vertices into the list. In pixels: x and y with the origin of the GS already added
static void
AddVertices2D(int32 primitive, uint32 num, const cVertex2D *vertices, const uint16 *indices, int32 context,
	int32 inPixels) // 0x2B1390
{
	sGifTag tag;
	if (gNoDrawing2D)
		return;
	uint32 size = (num * 3 + 1) * 16 >> 4;
	uint64 dma = size;
	dma |= DMA_CNT;
	gDisplayList.AddTag(dma, (uint64)(size | 0x50000000) << 32);
	C_Texture *texture = gGSDevice.m_textures[context];
	tag.hi = 0x512;  // ST, RGBAQ, XYZ2
	tag.lo = (uint64)(num | 0x8000) |
		((uint64)GsPrimitive(primitive, 1, texture != nil, 1, context) << 47 | 1ULL << 46) | 3ULL << 60;
	AddQuad(tag);
	float t = 0.0f, s = 0.0f;
	float q = 1.0f;
	for (uint32 i = 0; i != num; i++) {
		const cVertex2D *v = &vertices[GetIndex(indices, i)];
		if (texture) {
			s = v->u * (1.0f / 32768.0f);
			t = v->v * (1.0f / 32768.0f);
		}
		tag.lo = (uint64) * (uint32 *)&t << 32 | *(uint32 *)&s;
		tag.hi = *(uint32 *)&q;
		AddQuad(tag);
		if (gHalfColours2D) {
			uint64 r = v->r >> 1, g = v->g >> 1, b = v->b >> 1, alpha = v->a >> 1;
			tag.lo = g << 32 | r;
			tag.hi = alpha << 32 | b;
			AddQuad(tag);
		} else {
			tag.lo = (uint64)v->g << 32 | v->r;
			tag.hi = (uint64)v->a >> 1 << 32 | v->b;
			AddQuad(tag);
		}
		if (!inPixels) {
			float z = v->z;
			float x = v->x;
			float y = v->y;
			tag.hi = (int32)z;
			uint64 screenX = (uint64)((int32)x + (2048 - 320)) * 16 - 8;
			uint64 screenY = (uint64)((int32)y + (2048 - 224)) * 16 - 8;
			tag.lo = screenY << 32 | screenX;
			AddQuad(tag);
		} else {
			float z = v->z;
			float x = v->x << 4;
			float y = v->y << 4;
			tag.hi = (int32)z;
			tag.lo = (uint64)(int32)y << 32 | (int32)x;
			AddQuad(tag);
		}
	}
}

// flags: 1 not drawn at all, 2 with indices
void
DrawVertices2D(uint32 type, uint32 flags, uint32 numVertices, uint16 *indices, cVertex2D *vertices, int32 context,
	int32 inPixels) // 0x2B16D0
{
	int32 num = numVertices;
	FlushGSRegisters();
	bool special = (flags & ~2) == 1;
	if (special) {
		unk_2B0D28(type, flags, num, indices, vertices);
		return;
	}
	int32 primitive;
	uint32 i;
	cVertex2D *v = vertices;
	switch (type) {
	case 2: primitive = 2; break;
	case 5: primitive = 5; break;
	case 4: primitive = 4; break;
	case 3: primitive = 3; break;
	default: BREAKPOINT(); break;
	}
	if (type == 3 && gClipping2D) {
		for (i = 0; i != num; i++)
			if (IsOutside(&vertices[GetIndex(indices, i)]))
				break;
		if (i != num) {
			uint32 numTriangles = (uint32)num / 3;
			for (i = 0; i != numTriangles; i++) {
				num = 3;
				if (ClipPolygon(v, indices, &num)) {
					if ((uint32)num >= 3)
						AddVertices2D(5, num, gClipped, nil, context, inPixels);
				} else
					AddVertices2D(primitive, num, v, indices, context, inPixels);
				if (indices)
					indices += 3;
				else
					v += 3;
			}
			return;
		}
	}
	if (type == 3 && (uint32)num % 6 == 0 && gFans2D) {
		uint32 numQuads = (uint32)num / 6;
		for (i = 0; i != numQuads; i++) {
			cVertex2D quad[4]; // not used
			quad[0] = *GetVertex(v, indices, 0);
			quad[1] = *GetVertex(v, indices, 1);
			quad[2] = *GetVertex(v, indices, 2);
			quad[3] = *GetVertex(v, indices, 3);
			AddVertices2D(5, 4, v, indices, 0, false);
			if (indices)
				indices += 6;
			else
				v += 6;
		}
		return;
	}
	AddVertices2D(primitive, num, vertices, indices, context, inPixels);
}

static void
DrawVertices2D(uint32 type, uint32 flags, uint32 num, uint16 *indices, cVertex2D *vertices) // 0x2B19E8
{
	DrawVertices2D(type, flags, num, indices, vertices, 0, false);
}

static void
unk_2B1A08(cVertex2D *vertices, int32 num)
{
} // empty

bool
Draw2DLine(cVertex2D *vertices, int32 numVertices, int32 vertex1, int32 vertex2)
{
	cVertex2D v[2];
	v[0] = vertices[vertex1];
	v[1] = vertices[vertex2];
	unk_2B1A08(v, 2);
	DrawVertices2D(2, 0, 2, nil, v);
	return true;
}

bool
Draw2DPrimitive(uint32 type, cVertex2D *vertices, int32 numVertices)
{
	unk_2B1A08(vertices, numVertices);
	DrawVertices2D(type, 0, numVertices, nil, vertices);
	return true;
}

bool
Draw2DIndexedPrimitive(uint32 type, cVertex2D *vertices, int32 numVertices, uint16 *indices, int32 numIndices)
{
	unk_2B1A08(vertices, numVertices);
	DrawVertices2D(type, 2, numIndices, indices, vertices);
	return true;
}

bool
Draw3DBegin(cVertex3D *vertices, uint32 numVertices, RslMatrix *matrix, uint32 flags)
{
	cVuMatrix world;
	gVertices3D = vertices;
	gNumVertices3D = numVertices;
	if (matrix) {
		world.right.x = matrix->right.x;
		world.right.y = matrix->right.y;
		world.right.z = matrix->right.z;
		*(int32 *)&world.right.w = 0;
		world.up.x = matrix->up.x;
		world.up.y = matrix->up.y;
		world.up.z = matrix->up.z;
		*(int32 *)&world.up.w = 0;
		world.at.x = matrix->at.x;
		world.at.y = matrix->at.y;
		world.at.z = matrix->at.z;
		*(int32 *)&world.at.w = 0;
		world.pos.x = matrix->pos.x;
		world.pos.y = matrix->pos.y;
		world.pos.z = matrix->pos.z;
		world.pos.w = 1.0f;
	} else
		world.SetIdentity();
	world.pos.x += gCurrentViewOffs.x;
	world.pos.y += gCurrentViewOffs.y;
	world.pos.z += gCurrentViewOffs.z;
	SetWorldMatrix2((CMatrix &)world);
	SetShader(gShader3D);
	SetClipping(true);
	SetVertexFormat(VERTEXFORMAT_PRELIT);
	SetBatchMode(1);
	return true;
}

bool
Draw3DLine(int32 vertex1, int32 vertex2)
{
	sLinePoint points[2];
	points[0].x = gVertices3D[vertex1].x;
	points[0].y = gVertices3D[vertex1].y;
	points[0].z = gVertices3D[vertex1].z;
	points[0].u = 0.0f;
	points[0].v = 0.0f;
	*(uint32 *)points[0].colour = (gVertices3D[vertex1].a << 24) + (gVertices3D[vertex1].b << 16) +
		(gVertices3D[vertex1].g << 8) + gVertices3D[vertex1].r;
	points[1].x = gVertices3D[vertex2].x;
	points[1].y = gVertices3D[vertex2].y;
	points[1].z = gVertices3D[vertex2].z;
	points[1].u = 1.0f;
	points[1].v = 1.0f;
	*(uint32 *)points[1].colour = (gVertices3D[vertex2].a << 24) + (gVertices3D[vertex2].b << 16) +
		(gVertices3D[vertex2].g << 8) + gVertices3D[vertex2].r;
	BeginLines();
	DrawLine(0, PRIM_IIP, &points[0], &points[1]);
	EndLines();
	return true;
}

bool
Draw3DEnd()
{
	SetBatchMode(0);
	return true;
}

struct sStreams {
	float *positions;
	void *normals;
	int32 *colours;
	int32 *uvs;
	void *unk_10, *unk_14;
	sStreams()
	{
		positions = nil;
		normals = nil;
		colours = nil;
		uvs = nil;
		unk_10 = nil;
		unk_14 = nil;
	}
};

static void
CopyVertex(const cVertex3D *v, sStreams *streams, uint32 i) // 0x2B1D88
{
	streams->positions[i * 4] = v->x;
	streams->positions[i * 4 + 1] = v->y;
	streams->positions[i * 4 + 2] = v->z;
	((int32 *)streams->positions)[i * 4 + 3] = 0;
	streams->colours[i * 4] = v->r;
	streams->colours[i * 4 + 1] = v->g;
	streams->colours[i * 4 + 2] = v->b;
	streams->colours[i * 4 + 3] = v->a;
	streams->uvs[i * 4] = v->u * 255.0f;
	streams->uvs[i * 4 + 1] = v->v * 255.0f;
	streams->uvs[i * 4 + 2] = 255;
}

static void
unk_2B1E58(cVertex3D *v)
{
} // empty

#define MAX_FLOAT 3.40282347e38f

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
AllocStreams(sStreams *streams, uint32 num)
{
	uint32 size = num * 16;
	uint8 *positions = gDisplayList.m_end - size;
	streams->positions = (float *)positions;
	uint8 *colours = positions - size;
	streams->colours = (int32 *)colours;
	uint8 *uvs = colours - size;
	gDisplayList.m_end = uvs;
	streams->uvs = (int32 *)uvs;
}

bool
Draw3DIndexedPrimitive(uint32 type, uint16 *indices, int32 numIndices)
{
	sStreams streams;
	CVuVector pos;
	RslV4 box[2];
	*(CVuVector *)&box[0] = CVuVector(MAX_FLOAT, MAX_FLOAT, MAX_FLOAT, 0.0f);
	*(CVuVector *)&box[1] = CVuVector(-MAX_FLOAT, -MAX_FLOAT, -MAX_FLOAT, 0.0f);
	uint32 i, n;
	uint32 num = numIndices;
	uint16 *index = indices;
	pos.w = 0.0f;
	for (i = 0; i < num; i++, index++) {
		pos.x = gVertices3D[*index].x;
		pos.y = gVertices3D[*index].y;
		pos.z = gVertices3D[*index].z;
		*(CVuVector *)&box[0] = Min(pos, *(CVuVector *)&box[0]);
		*(CVuVector *)&box[1] = Max(pos, *(CVuVector *)&box[1]);
	}
	int32 visible = TestBound(box, true);
	if (visible == 0)
		return true;
	if (visible == 1)
		SetClipping(false);
	else
		SetClipping(true);
	if (type == 4) {
		AllocStreams(&streams, num);
		for (i = 0; i < num; i++)
			CopyVertex(&gVertices3D[*indices++], &streams, i);
		DrawStreams((void **)&streams, num, VERTEXFORMAT_PRELIT);
		return true;
	}
	if (type == 3) {
		num = numIndices / 3;
		n = 0;
		AllocStreams(&streams, num * 5);
		for (i = 0; i < num; i++) { // one strip: the first and last vertex twice
			CopyVertex(&gVertices3D[*indices], &streams, n++);
			CopyVertex(&gVertices3D[*indices++], &streams, n++);
			CopyVertex(&gVertices3D[*indices++], &streams, n++);
			CopyVertex(&gVertices3D[*indices], &streams, n++);
			CopyVertex(&gVertices3D[*indices++], &streams, n++);
		}
		DrawStreams((void **)&streams, num * 5, VERTEXFORMAT_PRELIT);
		return true;
	}
	if (type == 2) {
		BeginLines();
		uint32 numLines = num - 1;
		for (uint32 l = 0; l != numLines; l++) {
			cVertex3D v[2];
			v[0] = gVertices3D[indices[0]];
			v[1] = gVertices3D[indices[1]];
			indices++;
			unk_2B1E58(&v[0]);
			unk_2B1E58(&v[1]);
			gLine[0].x = v[0].x;
			gLine[0].y = v[0].y;
			gLine[0].z = v[0].z;
			gLine[1].x = v[1].x;
			gLine[1].y = v[1].y;
			gLine[1].z = v[1].z;
			*(uint32 *)gLine[1].colour = *(uint32 *)gLine[0].colour = *(uint32 *)&v[0].r;
			DrawLine(0, PRIM_IIP | PRIM_ABE, &gLine[0], &gLine[1]);
		}
		EndLines();
		return true;
	}
	return false;
}

bool
Draw3DPrimitive(uint32 type)
{
	CVuVector pos;
	RslV4 box[2];
	*(CVuVector *)&box[0] = CVuVector(MAX_FLOAT, MAX_FLOAT, MAX_FLOAT, 0.0f);
	*(CVuVector *)&box[1] = CVuVector(-MAX_FLOAT, -MAX_FLOAT, -MAX_FLOAT, 0.0f);
	pos.w = 0.0f;
	for (uint32 i = 0; i < gNumVertices3D; i++) {
		pos.x = gVertices3D[i].x;
		pos.y = gVertices3D[i].y;
		pos.z = gVertices3D[i].z;
		*(CVuVector *)&box[0] = Min(pos, *(CVuVector *)&box[0]);
		*(CVuVector *)&box[1] = Max(pos, *(CVuVector *)&box[1]);
	}
	int32 visible = TestBound(box, true);
	if (visible == 0)
		return true;
	if (visible == 1)
		SetClipping(false);
	else
		SetClipping(true);
	sStreams streams;
	if (type == 4) {
		AllocStreams(&streams, gNumVertices3D);
		for (uint32 i = 0; i < gNumVertices3D; i++)
			CopyVertex(&gVertices3D[i], &streams, i);
		DrawStreams((void **)&streams, gNumVertices3D, VERTEXFORMAT_PRELIT);
		return true;
	}
	if (type == 3) {
		uint32 num = gNumVertices3D / 3;
		uint32 k = 0;
		uint32 n = 0;
		AllocStreams(&streams, num * 5);
		for (uint32 i = 0; i < num; i++) {
			CopyVertex(&gVertices3D[k], &streams, n++);
			CopyVertex(&gVertices3D[k++], &streams, n++);
			CopyVertex(&gVertices3D[k++], &streams, n++);
			CopyVertex(&gVertices3D[k], &streams, n++);
			CopyVertex(&gVertices3D[k++], &streams, n++);
		}
		DrawStreams((void **)&streams, num * 5, VERTEXFORMAT_PRELIT);
		return true;
	}
	return false;
}
