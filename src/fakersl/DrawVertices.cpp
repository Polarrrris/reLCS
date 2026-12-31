// DrawVertices.cpp : vertices that the game makes for one draw, on the screen and in space
#include "matrix.h"
#include "rsl.h"
#include "draw.h"
#include "replay.h"

static gfx::ScreenVertex *gBuffer;
static uint32 gBufferSize;

static gfx::ScreenVertex *
GetBuffer(uint32 num)
{
	if (num > gBufferSize) {
		gBufferSize = num + 1024;
		gBuffer = rwResizeT(gfx::ScreenVertex, gBuffer, gBufferSize, 0);
	}
	return gBuffer;
}

static bool
GetPrimitive(uint32 type, gfx::Primitive *out)
{
	switch (type & 7) {
	case PRIMTYPE_LINE: *out = gfx::LINES; return true;
	case PRIMTYPE_LINESTRIP: *out = gfx::LINE_STRIP; return true;
	case PRIMTYPE_TRIANGLE: *out = gfx::TRIANGLES; return true;
	case PRIMTYPE_TRISTRIP: *out = gfx::TRIANGLE_STRIP; return true;
	case PRIMTYPE_TRIFAN: *out = gfx::TRIANGLE_FAN; return true;
	}
	return false;
}

static void
Convert(gfx::ScreenVertex *out, const sScreenVertex &v)
{
	out->x = v.x;
	out->y = v.y;
	out->z = v.z;
	out->fog = v.fog;
	out->s = v.s;
	out->t = v.t;
	out->q = v.q;
	out->colour[0] = v.r;
	out->colour[1] = v.g;
	out->colour[2] = v.b;
	out->colour[3] = v.a;
}

void
DrawScreenVertices(int32 context, uint32 primitive, const sScreenVertex *vertices, uint32 numVertices,
	const uint16 *indices, uint32 numIndices)
{
	gfx::Primitive kind;
	gfx::State state = MakeGfxState(context, primitive);
	if ((primitive & 7) == PRIMTYPE_SPRITE) {  // two corners; colour, z and fog of the second one count
		static const uint8 corners[6] = { 0, 1, 2, 2, 1, 3 };
		uint32 num = (indices ? numIndices : numVertices) / 2;
		gfx::ScreenVertex *to = GetBuffer(num * 6);
		for (uint32 i = 0; i < num; i++) {
			const sScreenVertex &a = vertices[indices ? indices[i * 2] : i * 2],
								&b = vertices[indices ? indices[i * 2 + 1] : i * 2 + 1];
			for (int32 k = 0; k < 6; k++, to++) {
				Convert(to, b);
				if (!(corners[k] & 1)) {
					to->x = a.x;
					to->s = a.s;
				}
				if (!(corners[k] & 2)) {
					to->y = a.y;
					to->t = a.t;
				}
			}
		}
		SubmitScreen(state, gfx::TRIANGLES, gBuffer, num * 6, nil, 0);
		return;
	}
	if (!GetPrimitive(primitive, &kind))
		return;
	gfx::ScreenVertex *to = GetBuffer(numVertices);
	for (uint32 i = 0; i < numVertices; i++)
		Convert(&to[i], vertices[i]);
	SubmitScreen(state, kind, to, numVertices, indices, numIndices);
}

// ----- in space. The vertices are few and different each time: they are moved here, not on the card. Cut in front of
// the near and behind the far plane; the sides are cut by the card
struct sClipVertex {
	CVuVector pos;
	float s, t, colour[4];
}; // pos: x, y of the picture and z of the GS, all times w
struct sTransform {
	cVuMatrix matrix;
	gfx::Constants constants;
};

static void
Transform(sClipVertex *out, const sTransform &t, float x, float y, float z, float u, float v, const uint8 *colour)
{
	const float (*uv)[4] = t.constants.uv;
	out->pos = t.matrix * CVuVector(x, y, z, 1.0f);
	out->s = uv[0][0] * u + uv[1][0] * v + uv[2][0];
	out->t = uv[0][1] * u + uv[1][1] * v + uv[2][1];
	for (int32 i = 0; i < 4; i++)
		out->colour[i] = colour[i];
}

static void
Mix(sClipVertex *out, const sClipVertex &a, const sClipVertex &b, float t)
{
	out->pos = (1.0f - t) * a.pos + t * b.pos;
	out->s = a.s * (1.0f - t) + b.s * t;
	out->t = a.t * (1.0f - t) + b.t * t;
	for (int32 i = 0; i < 4; i++)
		out->colour[i] = a.colour[i] * (1.0f - t) + b.colour[i] * t;
}

static int32
Cut(const sClipVertex *in, int32 num, sClipVertex *out, float limit,
	float sign) // what lies at w * sign >= limit * sign
{
	int32 n = 0;
	for (int32 i = 0; i < num; i++) {
		const sClipVertex &a = in[i], &b = in[(i + 1) % num];
		float da = (a.pos.w - limit) * sign, db = (b.pos.w - limit) * sign;
		if (da >= 0.0f)
			out[n++] = a;
		if ((da >= 0.0f) != (db >= 0.0f))
			Mix(&out[n++], a, b, da / (da - db));
	}
	return n;
}

static void
Project(gfx::ScreenVertex *out, const sClipVertex &v, const gfx::Constants &c)
{
	float q = 1.0f / v.pos.w;
	out->x = v.pos.x * q;
	out->y = v.pos.y * q;
	out->z = Max(v.pos.z * q, 0.0f);
	out->fog = Clamp(v.pos.w * c.fogScale + c.fogOffset, 0.0f, 255.0f);
	out->s = v.s * q;
	out->t = v.t * q;
	out->q = q;
	for (int32 i = 0; i < 4; i++)
		out->colour[i] = (uint8)v.colour[i];
}

void
DrawWorldNow(const gfx::State &state, const gfx::Constants &constants, uint32 primitive, const cVertex3D *vertices,
	uint32 numVertices, const uint16 *indices, uint32 numIndices)
{
	sTransform transform;
	uint32 type = primitive & 7, num = indices ? numIndices : numVertices, n = 0;
	if (num == 0)
		return;
	transform.constants = constants;
	memcpy((void *)&transform.matrix, constants.toScreen, sizeof(transform.matrix));
	const gfx::Constants &c = transform.constants;
	bool lines = type == PRIMTYPE_LINE || type == PRIMTYPE_LINESTRIP;
	int32 corners = lines ? 2 : 3;
	int32 step = type == PRIMTYPE_LINE ? 2 : type == PRIMTYPE_TRIANGLE ? 3 : 1;
	GetBuffer(num * (lines ? 2 : 9)); // a triangle has five corners at most when it is cut
	for (uint32 i = 0; i + corners <= num; i += step) {
		sClipVertex a[8], b[8];
		for (int32 k = 0; k < corners; k++) {
			uint32 at = type == PRIMTYPE_TRIFAN && k == 0 ? 0 : i + k;
			const cVertex3D &v = vertices[indices ? indices[at] : at];
			Transform(&a[k], transform, v.x, v.y, v.z, v.u, v.v, &v.r);
		}
		if (lines) {
			sClipVertex *p = a;
			if ((p[0].pos.w < c.nearZ && p[1].pos.w < c.nearZ) || (p[0].pos.w > c.farZ && p[1].pos.w > c.farZ))
				continue;
			for (int32 k = 0; k < 2; k++) {
				float limit = p[k].pos.w < c.nearZ ? c.nearZ : c.farZ;
				if (p[k].pos.w < c.nearZ || p[k].pos.w > c.farZ) {
					Mix(&b[0], p[k], p[k ^ 1], (limit - p[k].pos.w) / (p[k ^ 1].pos.w - p[k].pos.w));
					p[k] = b[0];
				}
			}
			Project(&gBuffer[n++], p[0], c);
			Project(&gBuffer[n++], p[1], c);
			continue;
		}
		int32 left = Cut(b, Cut(a, 3, b, c.nearZ, 1.0f), a, c.farZ, -1.0f);
		for (int32 k = 2; k < left; k++) {
			Project(&gBuffer[n++], a[0], c);
			Project(&gBuffer[n++], a[k - 1], c);
			Project(&gBuffer[n++], a[k], c);
		}
	}
	const uint32 most = 65535 / 6 * 6; // indices have 16 bits
	for (uint32 i = 0; i < n; i += most)
		gfx::DrawScreen(state, lines ? gfx::LINES : gfx::TRIANGLES, gBuffer + i, Min(most, n - i), nil, 0);
}

void
DrawWorldVertices(
	uint32 primitive, const cVertex3D *vertices, uint32 numVertices, const uint16 *indices, uint32 numIndices)
{
	gfx::Constants constants;
	sShaderStages none = { 0, nil, nil, nil, nil, nil };
	if ((indices ? numIndices : numVertices) == 0)
		return;
	FillConstants(&constants, none);
	SubmitWorld(MakeGfxState(0, primitive), constants, primitive, vertices, numVertices, indices, numIndices);
}

// ----- lines (DrawLine of display.h)
void
BeginLines()
{
}
void
EndLines()
{
}

void
DrawLine(int32 context, uint32 primitive, const sLinePoint *a, const sLinePoint *b)
{
	cVertex3D v[2];
	const sLinePoint *points[2] = { a, b };
	for (int32 i = 0; i < 2; i++) {
		v[i].SetPos(points[i]->x, points[i]->y, points[i]->z);
		v[i].SetRGBA(points[i]->colour[0], points[i]->colour[1], points[i]->colour[2], points[i]->colour[3]);
		v[i].SetUV(points[i]->u, points[i]->v);
	}
	DrawWorldVertices(primitive & ~(7 | PRIM_FGE) | PRIMTYPE_LINE, v, 2, nil, 0); // no fog, as in the original
}
