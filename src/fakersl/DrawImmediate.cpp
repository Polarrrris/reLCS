// fakersl/DrawImmediate.cpp : vertices that the game makes itself, in two and three dimensions. The same functions as
// game/DrawImmediate.cpp, but the vertices go to DrawScreenVertices and DrawWorldVertices (fakersl.h) and not into
// packets for the GS
#include "vumath.h"
#include "display.h"
#include "rsl.h"
#include "render.h"
#include "lights.h"
#include "fakersl.h"
#include "gameside.h"

static inline uint16
GetIndex(const uint16 *indices, uint32 i)
{
	return indices ? indices[i] : i;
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
int32 gClipping2D =
	false; // set by CParticle::Render for the smoke types: the GS cannot draw far outside of the picture. No limit here
int32 gFans2D = false; // 0x3D71F0, set by CParticle::Render: draw two triangles as a fan
static sLinePoint gLine[2]; // 0x43DEC0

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

// Vertices that are waiting for the draw. Grows and stays
static sScreenVertex *gScreenVertices;
static uint32 gMaxScreenVertices;

static sScreenVertex *
GetScreenVertices(uint32 num)
{
	if (num > gMaxScreenVertices) {
		delete[] gScreenVertices;
		gMaxScreenVertices = Max(num, (uint32)1024);
		gScreenVertices = new sScreenVertex[gMaxScreenVertices];
	}
	return gScreenVertices;
}

// ----- the layout of the screen displays. The game has two, for 4:3 and for 16:9: the one that is nearer to the window
// is used (WIDE_LAYOUT in platform.h). What is left of the difference: each group gets narrower or lower, keeps its
// form and stays at its corner of the picture (HudPlace), as SCREEN_SCALE_FROM_RIGHT of reVC does it. What reaches from
// edge to edge (fades, bars, the scope) stays
static bool gHudLayout;
static int32 gPlaceX, gPlaceY; // -1, 0, 1: left, centre, right; top, centre, bottom

bool
WideLayoutFits()
{
	return PictureAspect() > 1.54f;
} // between 4:3 and 16:9

// The pictures of the loading screen are made for 4:3: they keep that shape in the middle of the window, with black
// beside them, and the bar on them goes with them
CRect
FitToSplash(const CRect &rect)
{
	CRect r = rect;
	const float shape = IsWideWanted() ? PictureAspect() / (4.0f / 3.0f) : 1.0f;
	if (shape > 1.005f) {
		r.left = 240.0f + (r.left - 240.0f) / shape;
		r.right = 240.0f + (r.right - 240.0f) / shape;
	} else if (shape < 0.995f) {
		r.top = 136.0f + (r.top - 136.0f) * shape;
		r.bottom = 136.0f + (r.bottom - 136.0f) * shape;
	}
	return r;
}

static bool
GetLayout(float *x, float *y) // how much narrower and lower
{
	const float shape = PictureAspect() / (WideLayoutFits() ? 16.0f / 9.0f : 4.0f / 3.0f);
	*x = shape > 1.0f ? 1.0f / shape : 1.0f;
	*y = shape < 1.0f ? shape : 1.0f;
	return gHudLayout && (*x < 0.995f || *y < 0.995f);
}

void
HudPlace(int32 x, int32 y) // where the next group belongs
{
	float narrower, lower;
	if (x == gPlaceX && y == gPlaceY)
		return;
	if (GetLayout(&narrower, &lower))
		FlushTexts(); // those that wait belong to the group before
	gPlaceX = x;
	gPlaceY = y;
}

void
HudLayout(bool on)
{
	HudPlace(0, 0);
	on = on && IsWideWanted();
	if (on != gHudLayout)
		FlushTexts();
	gHudLayout = on;
}

static float
FromEdge(int32 place, float size)
{
	return (place + 1) * 0.5f * size;
}

// The clipping of the texts and of the panels goes with them; a side that reaches from edge to edge clips nothing and
// stays
void
HudClip(float *left, float *top, float *width, float *height)
{
	float x, y;
	if (!GetLayout(&x, &y))
		return;
	// to whole pixels inwards: the mask of the radar must cover all of its map
	if (x < 1.0f && *width < FAKERSL_PICTURE_WIDTH - 2.0f) {
		const float fixed = FromEdge(gPlaceX, FAKERSL_PICTURE_WIDTH), right = fixed + (*left + *width - fixed) * x;
		*left = __builtin_ceilf(fixed + (*left - fixed) * x);
		*width = right - *left;
	}
	if (y < 1.0f && *height < FAKERSL_PICTURE_HEIGHT - 2.0f) {
		const float fixed = FromEdge(gPlaceY, FAKERSL_PICTURE_HEIGHT), bottom = fixed + (*top + *height - fixed) * y;
		*top = __builtin_ceilf(fixed + (*top - fixed) * y);
		*height = bottom - *top;
	}
}

static void
FitLayout(int32 primitive, sScreenVertex *v, uint32 num)
{
	float x, y;
	if (!GetLayout(&x, &y))
		return;
	const float fixedX = FromEdge(gPlaceX, FAKERSL_PICTURE_WIDTH), fixedY = FromEdge(gPlaceY, FAKERSL_PICTURE_HEIGHT);
	const uint32 step = primitive == PRIMTYPE_TRIANGLE ? num % 6 == 0 ? 6 : 3 : num;
	for (uint32 i = 0; i + step <= num; i += step, v += step) {
		float left = v[0].x, right = left, top = v[0].y, bottom = top;
		for (uint32 k = 1; k < step; k++) {
			left = Min(left, v[k].x);
			right = Max(right, v[k].x);
			top = Min(top, v[k].y);
			bottom = Max(bottom, v[k].y);
		}
		if ((left <= 1.0f && right >= FAKERSL_PICTURE_WIDTH - 2.0f) ||
			(top <= 1.0f && bottom >= FAKERSL_PICTURE_HEIGHT - 2.0f))
			continue;
		for (uint32 k = 0; k < step; k++) {
			v[k].x = fixedX + (v[k].x - fixedX) * x;
			v[k].y = fixedY + (v[k].y - fixedY) * y;
		}
	}
}

// inPixels: x and y with the origin of the GS (XYOFFSET) already added. Otherwise the vertex lies half a pixel left and
// above, as the original has it
static void
AddVertices2D(
	int32 primitive, uint32 num, const cVertex2D *vertices, const uint16 *indices, int32 context, int32 inPixels)
{
	const bool textured = gGSDevice.m_textures[context] != nil;
	const uint64 offset = GetGsState().context[context].xyoffset;
	const float offsetX = (float)(uint32)(offset & 0xFFFF) * (1.0f / 16.0f);
	const float offsetY = (float)(uint32)(offset >> 32 & 0xFFFF) * (1.0f / 16.0f);
	float scaleX, scaleY; // half a pixel of those that are there
	const uint64 frame = GetGsState().context[context].frame;
	gfx::GetSurfaceScale(GetSurface((uint32)(frame & 0x1FF) << 11, 0, 0, false), &scaleX, &scaleY);
	const float originX = inPixels ? -offsetX : 2048 - 320 - 0.5f / scaleX - offsetX;
	const float originY = inPixels ? -offsetY : 2048 - 224 - 0.5f / scaleY - offsetY;
	sScreenVertex *out = GetScreenVertices(num);
	for (uint32 i = 0; i != num; i++, out++) {
		const cVertex2D *v = &vertices[GetIndex(indices, i)];
		out->x = v->x + v->partX * (1.0f / 16.0f) + originX;
		out->y = v->y + v->partY * (1.0f / 16.0f) + originY;
		out->z = v->z;
		out->s = textured ? v->u * (1.0f / 32768.0f) : 0.0f;
		out->t = textured ? v->v * (1.0f / 32768.0f) : 0.0f;
		out->q = 1.0f;
		out->r = gHalfColours2D ? v->r >> 1 : v->r;
		out->g = gHalfColours2D ? v->g >> 1 : v->g;
		out->b = gHalfColours2D ? v->b >> 1 : v->b;
		out->a = v->a >> 1;
		out->fog = 255;
	}
	if (gHudLayout && !inPixels)
		FitLayout(primitive, gScreenVertices, num);
	DrawScreenVertices(
		context, primitive | PRIM_IIP | (textured ? PRIM_TME : 0) | PRIM_ABE, gScreenVertices, num, nil, 0);
}

// flags: 1 not drawn at all, 2 with indices
void
DrawVertices2D(uint32 type, uint32 flags, uint32 numVertices, uint16 *indices, cVertex2D *vertices, int32 context,
	int32 inPixels) // 0x2B16D0
{
	int32 num = numVertices;
	FlushGSRegisters();
	if ((flags & ~2) == 1 || num <= 0)
		return;
	int32 primitive;
	cVertex2D *v = vertices;
	switch (type) {
	case 2: primitive = PRIMTYPE_LINESTRIP; break;
	case 3: primitive = PRIMTYPE_TRIANGLE; break;
	case 4: primitive = PRIMTYPE_TRISTRIP; break;
	case 5: primitive = PRIMTYPE_TRIFAN; break;
	default: return; // the original stops the program here
	}
	if (type == 3 && (uint32)num % 6 == 0 && gFans2D) {
		uint32 numQuads = (uint32)num / 6;
		for (uint32 i = 0; i != numQuads; i++) {
			AddVertices2D(PRIMTYPE_TRIFAN, 4, v, indices, 0, false);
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

bool
Draw2DLine(cVertex2D *vertices, int32 numVertices, int32 vertex1, int32 vertex2)
{
	cVertex2D v[2];
	v[0] = vertices[vertex1];
	v[1] = vertices[vertex2];
	DrawVertices2D(2, 0, 2, nil, v);
	return true;
}

bool
Draw2DPrimitive(uint32 type, cVertex2D *vertices, int32 numVertices)
{
	DrawVertices2D(type, 0, numVertices, nil, vertices);
	return true;
}

bool
Draw2DIndexedPrimitive(uint32 type, cVertex2D *vertices, int32 numVertices, uint16 *indices, int32 numIndices)
{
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
	SetVertexFormat(0xD);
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

#define MAX_FLOAT 3.40282347e38f

// nil: the vertices one after the other. The original has texture coordinates in steps of 1 / 255
static void
DrawVertices3D(uint32 primitive, const uint16 *indices, uint32 num)
{
	static cVertex3D *vertices;
	static uint32 maxVertices;
	if (num == 0)
		return;
	if (num > maxVertices) {
		delete[] vertices;
		maxVertices = Max(num, (uint32)1024);
		vertices = new cVertex3D[maxVertices];
	}
	for (uint32 i = 0; i < num; i++) {
		vertices[i] = gVertices3D[GetIndex(indices, i)];
		vertices[i].u = (int32)(vertices[i].u * 255.0f) * (1.0f / 255.0f);
		vertices[i].v = (int32)(vertices[i].v * 255.0f) * (1.0f / 255.0f);
	}
	DrawWorldVertices((GetGsState().prim & ~7) | primitive, vertices, num, nil, 0);
}

bool
Draw3DIndexedPrimitive(uint32 type, uint16 *indices, int32 numIndices)
{
	CVuVector pos;
	RslV4 box[2];
	*(CVuVector *)&box[0] = CVuVector(MAX_FLOAT, MAX_FLOAT, MAX_FLOAT, 0.0f);
	*(CVuVector *)&box[1] = CVuVector(-MAX_FLOAT, -MAX_FLOAT, -MAX_FLOAT, 0.0f);
	uint32 i;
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
		DrawVertices3D(PRIMTYPE_TRISTRIP, indices, num);
		return true;
	}
	if (type == 3) {
		DrawVertices3D(PRIMTYPE_TRIANGLE, indices, num / 3 * 3);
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
	if (type == 4) {
		DrawVertices3D(PRIMTYPE_TRISTRIP, nil, gNumVertices3D);
		return true;
	}
	if (type == 3) {
		DrawVertices3D(PRIMTYPE_TRIANGLE, nil, gNumVertices3D / 3 * 3);
		return true;
	}
	return false;
}
