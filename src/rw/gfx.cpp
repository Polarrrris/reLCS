// gfx.cpp : the state of the Graphics Synthesizer on librw (Vulkan). The only file with the shader programs, the tests
// and the blending
#include <rw.h>
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <math.h>
#include <vector>
#include <unordered_map>
#include "gfx.h"
#include "shaders.h"
#include "pipelines.inc" // pipeShaders, pipeDefaults
using namespace rw;

unsigned long long WindowClock(); // SdlWindow.cpp
namespace gfx {
struct Surface {
	Word width, height;  // for the game
	Word rasterWidth, rasterHeight;
	float scaleX, scaleY;  // raster / game
	Word samples; // for each pixel: multisampling
	bool half;
	Raster *raster, *depth;
	Raster *spare;   // the picture before the effects, see DrawEffect
	Camera *camera;
	Surface *copy;   // when it is drawn to and used as texture at the same time
	Word alphaVersion, stencilVersion; // the stencil holds alpha >= 0x80 of this version
	Word sameVersion;
	bool allOne;  // in this version all pixels have alpha >= 0x80, or none has
};

Counters gCounters;
static Word gPicture;  // number of EndFrame, for LCS_DRAWLIST
static void DrawWaiting(); // see DrawMesh
static SDL_Window *gWindow;
static Camera *gWindowCamera;
static Surface *gTarget;  // between beginUpdate and endUpdate
static gl3::Shader *gScreenShader, *gExactShader, *gCopyShader, *gMeshShaders[256];
enum {
	SIMPLE_TEXTURED = 1,
	SIMPLE_TEST = 2,
	SIMPLE_DIRECT = 4,
	NUM_SIMPLE = 8,
	SIMPLE_SHINE = 8,
	NUM_SIMPLE_MESH = 16
};
static gl3::Shader *gFlatShader, *gSimpleScreenShaders[NUM_SIMPLE], *gSimpleMeshShaders[256][NUM_SIMPLE_MESH];
static int32 gTextureInfoOffset;
static int32 u_pixel, u_target, u_vertex, u_bones, u_copy, u_simple, u_place, u_shine;

static void
NotSupported(const char *what, Word value)
{
	static std::vector<const char *> told;
	gCounters.notSupported++;
	for (size_t i = 0; i < told.size(); i++)
		if (told[i] == what)
			return;
	told.push_back(what);
	fprintf(stderr, "gfx: not supported: %s (%x)\n", what, value);
}

// ----- textures
// Many textures of the game have one size only, railings and fences most of all: far away whole bars fall between the
// pixels, and others do at the next step. With multisampling they get smaller levels too. Handhelds
// are too slow for it
#ifdef __aarch64__
enum { ALL_LEVELS = 0 };
#else
enum { ALL_LEVELS = 1 };
#endif

Texture *
CreateTexture(Word width, Word height, Word numLevels, const Word *const *levels)
{
	std::vector<Word> small; // the level that was made last
	Raster *r = Raster::create(
		width, height, 32, Raster::TEXTURE | Raster::C8888 | (numLevels > 1 || ALL_LEVELS ? Raster::MIPMAP : 0));
	TextureInfo *info = GetTextureInfo(r);
	memset(info, 0, sizeof(*info));
	while (1u << info->logWidth < width)
		info->logWidth++;
	while (1u << info->logHeight < height)
		info->logHeight++;
	info->numLevels = numLevels;
	info->minAlpha = 255;
	Word full = numLevels > 1 || ALL_LEVELS ? r->getNumLevels() : 1;
	// librw always has all levels down to 1 x 1; those that the game does not have are never used
	for (Word i = 0; i < full; i++) {
		Word w = width >> i ? width >> i : 1, h = height >> i ? height >> i : 1;
		uint8 *to = r->lock(i, Raster::LOCKWRITE | Raster::LOCKNOFETCH);
		if (i < numLevels) {
			small.assign(levels[i], levels[i] + w * h);
			for (Word k = 0; k < w * h; k++)
				if (small[k] >> 24 < info->minAlpha)
					info->minAlpha = small[k] >> 24;
			if (i == 0) {
				Word soft = 0;
				for (Word k = 0; k < w * h; k++)
					soft += small[k] >> 24 >= 8 && small[k] >> 24 < 0x78;
				info->soft = soft * 100 / (w * h);
			}
		} else { // not there in the game: the level before, half as large (the card may take it, see
				// gSimpleFragmentSource)
			Word fromW = width >> (i - 1) ? width >> (i - 1) : 1, stepX = fromW > 1,
				 stepY = (height >> (i - 1)) > 1 ? fromW : 0;
			std::vector<Word> large;
			large.swap(small);
			small.resize(w * h);
			for (Word y = 0; y < h; y++)
				for (Word x = 0; x < w; x++) {
					const Word *p = &large[(stepY ? 2 * y : y) * fromW + (stepX ? 2 * x : x)];
					const Word q[4] = { p[0], p[stepX], p[stepY], p[stepX + stepY] },
							   two = 0xFF00FF; // two bytes at a time
					const Word even = (q[0] & two) + (q[1] & two) + (q[2] & two) + (q[3] & two) + 0x20002;
					const Word odd =
						(q[0] >> 8 & two) + (q[1] >> 8 & two) + (q[2] >> 8 & two) + (q[3] >> 8 & two) + 0x20002;
					small[y * w + x] = (even >> 2 & two) | (odd >> 2 & two) << 8;
				}
		}
		memcpy(to, small.data(), w * h * 4);
		r->unlock(i);
	}
	gCounters.uploads++;
	return r;
}

static void ForgetLooks(const Texture *texture); // nil: all of them
void
DestroyTexture(Texture *t)
{
	DrawWaiting();
	if (t) {
		ForgetLooks(t);
		t->destroy();
	}
}
TextureInfo *
GetTextureInfo(Texture *t)
{
	return PLUGINOFFSET(TextureInfo, t, gTextureInfoOffset);
}

// ----- pictures
static rw::Texture *gBeforeName; // only names for rasters that belong to others, see Shutdown
static Surface *gStale, *gStaleFrom; // the first one should hold what is in the second, see ShowSurface
static Surface *gFresh;  // its depth was cleared and nothing is drawn yet, see IsSky
static void Restore(Surface *s);
static void ForgetAlpha(Surface *s);

static void
SetTarget(Surface *s)
{
	DrawWaiting();
	if (s && gStale && (s == gStale || s == gStaleFrom))
		Restore(gStale);
	if (s == gTarget)
		return;
	if (gTarget)
		gTarget->camera->endUpdate();
	gTarget = s;
	gCounters.targets++;
	if (s)
		s->camera->beginUpdate();
}

static Camera *
CreateCamera(Raster *picture, Raster *depth)
{
	Camera *c = Camera::create();
	c->setFrame(Frame::create());
	c->frameBuffer = picture;
	c->zBuffer = depth;
	return c;
}

static void
DestroyCamera(Camera *c)
{
	if (c->frameBuffer)
		c->frameBuffer->destroy();
	if (c->zBuffer)
		c->zBuffer->destroy();
	c->frameBuffer = c->zBuffer = nil;
	Frame *f = c->getFrame();
	c->setFrame(nil);
	f->destroy();
	c->destroy();
}

Surface *
CreateSurface(Word width, Word height, bool half, Word rasterWidth, Word rasterHeight, Word samples)
{
	Surface *s = new Surface;
	s->half = half;
	s->width = width;
	s->height = height;
	s->samples = samples;
	s->rasterWidth = rasterWidth ? rasterWidth : width;
	s->rasterHeight = rasterHeight ? rasterHeight : height;
	s->scaleX = (float)s->rasterWidth / width;
	s->scaleY = (float)s->rasterHeight / height;
	s->raster = Raster::create(s->rasterWidth, s->rasterHeight, 32, Raster::CAMERATEXTURE | Raster::C8888);
	s->depth = Raster::create(s->rasterWidth, s->rasterHeight, 0, Raster::ZBUFFER);
	if (samples > 1)
		gl3::setMultisampling(s->depth, samples);
	s->camera = CreateCamera(s->raster, s->depth);
	s->copy = nil;
	s->spare = nil;
	s->alphaVersion = 1;
	s->stencilVersion = s->sameVersion = 0;
	s->allOne = false;
	ClearSurface(s, 0, true);
	return s;
}

void
DestroySurface(Surface *s)
{
	DrawWaiting();
	if (s == nil)
		return;
	ForgetLooks(nil);
	if (gStaleFrom == s)
		Restore(gStale);
	if (gStale == s)
		gStale = nil;
	if (gFresh == s)
		gFresh = nil;
	ForgetAlpha(s);
	if (gTarget == s)
		SetTarget(nil);
	DestroySurface(s->copy);
	if (s->spare)
		s->spare->destroy();
	DestroyCamera(s->camera);
	delete s;
}

void
GetSurfaceSize(const Surface *s, Word *width, Word *height)
{
	*width = s->width;
	*height = s->height;
}
void
GetRasterSize(const Surface *s, Word *width, Word *height)
{
	*width = s->rasterWidth;
	*height = s->rasterHeight;
}
void
GetSurfaceScale(const Surface *s, float *x, float *y)
{
	*x = s ? s->scaleX : 1.0f;
	*y = s ? s->scaleY : 1.0f;
}
static bool
IsScaled(const Surface *s)
{
	return s->rasterWidth != s->width || s->rasterHeight != s->height;
}

static Word
AlphaToCard(Word a)
{
	return a >= 0x80 ? 255 : a * 255 / 128;
}

void
ClearSurface(Surface *s, Word colour, bool depth)
{
	DrawWaiting();
	RGBA c = makeRGBA(colour & 0xFF, colour >> 8 & 0xFF, colour >> 16 & 0xFF, AlphaToCard(colour >> 24));
	if (s == gStaleFrom)
		Restore(gStale);
	if (s == gStale)
		gStale = nil;
	SetTarget(nil);
	s->camera->clear(&c, Camera::CLEARIMAGE | (depth ? Camera::CLEARZ : 0));
	if (depth)
		gFresh = s;
	s->alphaVersion++;
}

void
ClearDepth(Surface *s)
{
	DrawWaiting();
	SetTarget(nil);
	RGBA c = makeRGBA(0, 0, 0, 0);
	s->camera->clear(&c, Camera::CLEARZ | (s == gStale ? Camera::CLEARIMAGE : 0));
	gFresh = s;
}

// The two pictures change places and nothing is copied. The game expects its old picture in the one that it draws, but
// always covers it: only when that does not happen (Restore) is it copied
bool
ShowSurface(Surface *drawn, Surface *shown)
{
	if (drawn->rasterWidth != shown->rasterWidth || drawn->rasterHeight != shown->rasterHeight ||
		drawn->half != shown->half)
		return false;
	DrawWaiting();
	Restore(drawn);
	SetTarget(nil);
	Raster *r = drawn->raster;
	drawn->raster = drawn->camera->frameBuffer = shown->raster;
	shown->raster = shown->camera->frameBuffer = r;
	drawn->alphaVersion++;
	shown->alphaVersion++;
	gStale = drawn;
	gStaleFrom = shown;
	return true;
}

bool
ReadSurface(Surface *s, Word *pixels)
{
	DrawWaiting();
	Restore(s);
	SetTarget(nil);
	uint8 *from = s->raster->lock(0, Raster::LOCKREAD);
	if (from == nil)
		return false;
	for (Word i = 0; i < s->rasterWidth * s->rasterHeight; i++)
		pixels[i] = from[i * 4] | from[i * 4 + 1] << 8 | from[i * 4 + 2] << 16 |
			(Word)((from[i * 4 + 3] * 128 + 127) / 255) << 24;
	s->raster->unlock(0);
	return true;
}

// ----- state
// The smaller levels that only ALL_LEVELS has; and then a floor that runs into the distance stays sharp
static void
SetModelFilter(const State &st)
{
	const bool many = st.target->samples > 1;
	SetRenderState(TEXTUREFILTER,
		st.texture && GetTextureInfo(st.texture)->numLevels == 1 && !many ? rw::Texture::LINEAR
																		  : rw::Texture::LINEARMIPLINEAR);
	if (many)
		gl3::setAnisotropy(8);
}
static int gLastLook = -1;  // what DrawLook has set and nobody changed since

static void
ResetState() // for draws that do not come from the game
{
	gLastLook = -1;
	SetRenderState(ZTESTENABLE, 0);
	SetRenderState(ZWRITEENABLE, 0);
	SetRenderState(CULLMODE, CULLNONE);
	SetRenderState(STENCILENABLE, 0);
	SetRenderState(FOGENABLE, 0);
	gl3::setAlphaReplace(0);
}

static void
SetBlend(bool on, uint32 source, uint32 dest) // after the texture: librw switches blending on and off with it
{
	if (on) {
		SetRenderState(SRCBLEND, source);
		SetRenderState(DESTBLEND, dest);
	}
	gl3::setAlphaBlend(on);
}

struct CopyVertex {
	float x, y, u, v;
};
static void
DrawCopy(Raster *source, float mode, int filter, float x = 1.0f, float y = 1.0f,
	gl3::Shader *shader = nil) // into the target that is set; x, y: the part of it, around the centre
{
	CopyVertex vertices[4] = { { -x, y, 0, 0 }, { x, y, 1, 0 }, { -x, -y, 0, 1 }, { x, -y, 1, 1 } };
	static uint16 indices[6] = { 0, 1, 2, 2, 1, 3 };
	gl3::AttribDesc a = { 0, gl3::ATTRIBTYPE_FLOAT, 0, 4, sizeof(CopyVertex), 0 };
	float copy[4] = { mode, 0, 0, 0 };
	gl3::setUniform(u_copy, copy);
	SetRenderStatePtr(TEXTURERASTER, source);
	SetRenderState(TEXTUREFILTER, filter);
	SetRenderState(TEXTUREADDRESS, rw::Texture::CLAMP);
	gl3::im2dOverrideShader = shader ? shader : gCopyShader;
	gl3::im2DRenderIndexedPrimitiveCustom(PRIMTYPETRILIST, &a, 1, vertices, 4, indices, 6);
	gl3::im2dOverrideShader = nil;
}

// LCS_DRAWLIST=n: every draw of picture n in the log: what, shader (stages, short one), triangles, passes, and which
// part of the state is another one than before
static void
ListDraw(const char *what, const State &st, const void *mesh, Word stages, int how, Word numIndices, int pass)
{
	static const char *wanted = getenv(GAME_ENV "DRAWLIST");
	static State last;
	static const void *lastMesh;
	if (wanted == nil || gPicture != (Word)atoi(wanted))
		return;
	printf("DRAW %s stages %x how %d indices %u pass %d mesh %p texture %p%s%s%s%s%s%s%s%s\n", what, stages, how,
		numIndices, pass, mesh, (void *)st.texture, mesh != lastMesh ? " MESH" : "",
		st.texture != last.texture ? " TEXTURE" : "", st.alpha != last.alpha ? " ALPHA" : "",
		st.test != last.test ? " TEST" : "", st.tex1 != last.tex1 ? " TEX1" : "",
		st.clamp != last.clamp ? " CLAMP" : "", st.target != last.target ? " TARGET" : "",
		st.prim & 0x40 ? " mixed" : " opaque");
	if (st.prim & 0x40 || what[0] == 'm')
		printf("MIXED test %llx alpha %llx zbuf %llx\n", st.test, st.alpha, st.zbuf);
	last = st;
	lastMesh = mesh;
}

static Raster *
CopyOf(Surface *s) // a picture cannot be read while it is drawn to
{
	if (s->copy == nil)
		s->copy = CreateSurface(s->width, s->height, s->half, s->rasterWidth, s->rasterHeight);
	Surface *before = gTarget;
	gCounters.copies++;
	ClearSurface(s->copy, 0, true); // nothing of the old one is read
	SetTarget(s->copy);
	ResetState();
	gl3::setAlphaBlend(0);
	SetRenderStatePtr(TEXTURERASTER, s->raster);
	SetBlend(false, 0, 0);
	DrawCopy(s->raster, 0, rw::Texture::NEAREST);
	SetTarget(before);
	return s->copy->raster;
}

static void
MarkAlpha(Surface *s) // alpha >= 0x80 of the picture -> stencil 1, for the test of the destination alpha
{
	Raster *copy = CopyOf(s);
	gCounters.marks++;
	SetTarget(nil);
	RGBA c = makeRGBA(0, 0, 0, 0);
	s->camera->clear(&c, Camera::CLEARSTENCIL);
	SetTarget(s);
	ResetState();
	SetRenderState(STENCILENABLE, 1);
	SetRenderState(STENCILFUNCTION, STENCILALWAYS);
	SetRenderState(STENCILFUNCTIONREF, 1);
	SetRenderState(STENCILFUNCTIONMASK, 0xFF);
	SetRenderState(STENCILFUNCTIONWRITEMASK, 0xFF);
	SetRenderState(STENCILPASS, STENCILREPLACE);
	SetRenderState(STENCILFAIL, STENCILKEEP);
	SetRenderState(STENCILZFAIL, STENCILKEEP);
	SetRenderStatePtr(TEXTURERASTER, copy);
	SetBlend(true, BLENDZERO, BLENDONE);
	DrawCopy(copy, 1, rw::Texture::NEAREST);
	SetRenderState(STENCILENABLE, 0);
	s->stencilVersion = s->alphaVersion;
}

static void
Restore(Surface *s)
{
	if (s == nil || s != gStale)
		return;
	gStale = nil;
	Surface *before = gTarget;
	gCounters.copies++;
	SetTarget(s);
	ResetState();
	SetRenderStatePtr(TEXTURERASTER, gStaleFrom->raster);
	SetBlend(false, 0, 0);
	DrawCopy(gStaleFrom->raster, 0, rw::Texture::NEAREST);
	SetTarget(before);
}

enum { MAX_PASSES = 4 };
struct Pass {
	float test, split;
	bool colour, depth, stencilZero, stencilOne;
}; // test, split: see S_TEST in shaders.cpp
struct Prepared {
	float pixel[12][4];
	Pass passes[MAX_PASSES];
	int numPasses;
	bool blend, replaceAlpha, destAlpha;
	uint32 source, dest;
	bool zTest, wantOne;
	Raster *raster;  // of the texture
	bool linear;  // the card filters
	uint32 wrapU, wrapV;
	float place[4];  // u_target
	Raster *before; // the target as it was, for the shader that blends by itself; nil: the card blends
};
#define BITS(r, at, n) ((Word)((r) >> (at)) & ((1u << (n)) - 1))

// The registers -> constants of the shader and passes. False: nothing would be drawn
static bool
Prepare(const State &st, bool cut, float nearZ, float farZ, Prepared *p, bool exact = false,
	bool dry = false) // dry: only p, nothing is set
{
	memset(p, 0, sizeof(*p));
	Surface *target = st.target;
	if (target == nil)
		return false;
	if (dry && (st.textureSurface || BITS(st.test, 14, 1)))
		return false;
	if (!dry) {
		Restore(target);
		Restore(st.textureSurface);
	}
	Word mask = (Word)(st.frame >> 32);
	bool writeColour = (mask & 0xFFFFFF) != 0xFFFFFF, writeAlpha = mask >> 24 != 0xFF;
	if ((mask & 0xFFFFFF) != 0 && writeColour)
		NotSupported("FRAME: a mask for single bits", mask);
	bool writeZ = !BITS(st.zbuf, 32, 1);

	// texture
	float (*f)[4] = p->pixel;
	bool textured = (st.prim & 0x10) != 0 && (st.texture || st.textureSurface);
	Raster *raster = nil;
	float width = 1, height = 1;
	f[11][0] = target->scaleX;
	f[11][1] = target->scaleY;
	if (textured) {
		width = (float)(1 << BITS(st.tex0, 26, 4));
		height = (float)(1 << BITS(st.tex0, 30, 4));
		if (st.textureSurface)
			raster = st.textureSurface == target ? CopyOf(target) : st.textureSurface->raster;
		else
			raster = st.texture;
	}
	f[0][0] = (float)BITS(st.tex0, 35, 2);
	f[0][1] = (float)BITS(st.tex0, 34, 1);
	f[0][2] = textured;
	f[0][3] = (st.prim & 0x20) != 0;
	f[1][0] = width;
	f[1][1] = height;
	f[1][2] = (float)BITS(st.clamp, 0, 2);
	f[1][3] = (float)BITS(st.clamp, 2, 2);
	f[2][0] = (float)BITS(st.clamp, 4, 10);
	f[2][1] = (float)BITS(st.clamp, 14, 10);
	f[2][2] = (float)BITS(st.clamp, 24, 10);
	f[2][3] = (float)BITS(st.clamp, 34, 10);
	if (textured && st.textureSurface &&
		IsScaled(st.textureSurface)) { // a vertex at pixel x of the target means x + 0.5 of the texture: in both the
																		// middle of a pixel
		const Surface *s = st.textureSurface;
		f[1][0] = width * s->scaleX;
		f[1][1] = height * s->scaleY;
		f[1][2] = f[1][3] = 1.0f; // the size is no power of 2: no repetition
		if (!cut) {
			f[11][2] = 0.5f * s->scaleX * (1.0f - 1.0f / target->scaleX);
			f[11][3] = 0.5f * s->scaleY * (1.0f - 1.0f / target->scaleY);
		}
	}
	Word last = BITS(st.tex1, 2, 3);
	if (!st.texture)
		last = 0;
	else if (last > GetTextureInfo(st.texture)->numLevels - 1u)
		last = GetTextureInfo(st.texture)->numLevels - 1u;
	int k = (int)BITS(st.tex1, 32, 12);
	if (k & 0x800)
		k -= 0x1000;
	f[3][0] = (float)(1 << BITS(st.tex1, 19, 2));
	f[3][1] = k / 16.0f;
	f[3][2] = (float)last;
	f[3][3] = (float)BITS(st.tex1, 0, 1);
	if (IsScaled(target) && f[3][3] == 0.0f)
		f[3][1] -= log2f(sqrtf(target->scaleX * target->scaleY)); // the level for the pixels that are there
	f[4][0] = (float)BITS(st.tex1, 5, 1);
	f[4][1] = (float)BITS(st.tex1, 6, 3);
	f[4][2] = !st.textureSurface ? 255.0f : st.textureSurface->half ? 0.0f : 128.0f;
	f[4][3] = cut;
	f[6][0] = (float)BITS(st.fogColour, 0, 8);
	f[6][1] = (float)BITS(st.fogColour, 8, 8);
	f[6][2] = (float)BITS(st.fogColour, 16, 8);
	f[8][0] = (float)BITS(st.scissor, 0, 11);
	f[8][1] = (float)BITS(st.scissor, 32, 11);
	f[8][2] = (float)BITS(st.scissor, 16, 11);
	f[8][3] = (float)BITS(st.scissor, 48, 11);
	f[9][0] = nearZ;
	f[9][1] = farZ;

	// blending: (A - B) * C + D
	if (!writeColour) {
		p->blend = true;
		p->source = BLENDZERO;
		p->dest = BLENDONE;
	} else if (exact && (st.prim & 0x40)) {
		for (int i = 0; i < 4; i++)
			f[10][i] = (float)BITS(st.alpha, i * 2, 2);
		f[7][3] = (float)BITS(st.alpha, 32, 8);
		p->before = CopyOf(target);
	} else if (st.prim & 0x40) {
		Word a = BITS(st.alpha, 0, 2), b = BITS(st.alpha, 2, 2), c = BITS(st.alpha, 4, 2), d = BITS(st.alpha, 6, 2);
		if (a == 3)
			a = 2;
		if (b == 3)
			b = 2;
		if (c == 3)
			c = 2;
		if (d == 3)
			d = 2;
		Word fix = BITS(st.alpha, 32, 8);
		f[7][2] = c == 0;
		f[7][3] = (float)fix;
		float inAlpha = c == 0 ? 0.0f : 2.0f; // the alpha of the source is there anyway
		if (c == 1) { // alpha of the picture
			if (a == 0 && b == 1 && d == 1) {
				p->blend = true;
				p->source = BLENDDESTALPHA;
				p->dest = BLENDINVDESTALPHA;
			} else if (a == 0 && b == 2 && d == 1) {
				p->blend = true;
				p->source = BLENDDESTALPHA;
				p->dest = BLENDONE;
			} else
				NotSupported("ALPHA with destination alpha", (Word)st.alpha & 0xFF);
		} else if (a == b) {
			if (d == 1) {
				p->blend = true;
				p->source = BLENDZERO;
				p->dest = BLENDONE;
			} else if (d == 2) {
				p->blend = true;
				p->source = BLENDZERO;
				p->dest = BLENDZERO;
			}
		} else if (a == 0 && b == 1 && d == 1) {
			p->blend = true;
			p->source = BLENDSRCALPHA;
			p->dest = BLENDINVSRCALPHA;
			f[7][0] = inAlpha;
		} else if (a == 0 && b == 2 && d == 1) {
			p->blend = true;
			p->source = BLENDONE;
			p->dest = BLENDONE;
			f[7][0] = 1;
		} else if (a == 0 && b == 2 && d == 2)
			f[7][0] = 1;
		else if (a == 1 && b == 2 && d == 2) {
			p->blend = true;
			p->source = BLENDZERO;
			p->dest = BLENDSRCALPHA;
			f[7][0] = inAlpha;
		} else if (a == 1 && b == 2 && d == 0) {
			p->blend = true;
			p->source = BLENDONE;
			p->dest = BLENDSRCALPHA;
			f[7][0] = inAlpha;
		} else if (a == 1 && b == 0 && d == 0) {
			p->blend = true;
			p->source = BLENDINVSRCALPHA;
			p->dest = BLENDSRCALPHA;
			f[7][0] = inAlpha;
		} else if (a == 1 && b == 2 && d == 1) {
			p->blend = true;
			p->source = BLENDDESTCOLOR;
			p->dest = BLENDONE;
			f[7][0] = 3;
		} else if (a == 2 && b == 1 && d == 1) {
			p->blend = true;
			p->source = BLENDZERO;
			p->dest = BLENDINVSRCALPHA;
			f[7][0] = inAlpha;
		} else
			NotSupported("ALPHA", (Word)st.alpha & 0xFF);
	}

	// tests
	bool zte = BITS(st.test, 16, 1);
	Word ztst = zte ? BITS(st.test, 17, 2) : 1;
	if (ztst == 0)
		return false;
	if (ztst == 3)
		NotSupported("TEST: GREATER for the depth, GEQUAL is used", 3);
	p->zTest = ztst >= 2;
	Word atst = BITS(st.test, 0, 1) ? BITS(st.test, 1, 3) : 1, fail = BITS(st.test, 12, 2);
	f[5][0] = (float)atst;
	f[5][1] = (float)BITS(st.test, 4, 8);
	Pass whole = { 0, 0, writeColour || writeAlpha, writeZ, false, false };
	if (atst == 1) {
		p->passes[p->numPasses++] = whole;
	} else {
		Pass good = whole, bad = whole;
		good.test = 1;
		bad.test = 2;
		switch (fail) {
		case 0: bad.colour = bad.depth = false; break;
		case 1: bad.depth = false; break;
		case 2: bad.colour = false; break;
		case 3:
			bad.depth = false;
			if (writeAlpha)
				NotSupported("TEST: RGB_ONLY, alpha is written too", 3);
			break;
		}
		if (good.colour == bad.colour && good.depth == bad.depth)
			p->passes[p->numPasses++] = whole;
		else {
			if (atst != 0 && (good.colour || good.depth))
				p->passes[p->numPasses++] = good;
			if (bad.colour || bad.depth)
				p->passes[p->numPasses++] = bad;
		}
	}
	int n = 0;
	for (int i = 0; i < p->numPasses; i++)
		if (p->passes[i].colour || p->passes[i].depth)
			p->passes[n++] = p->passes[i];
	p->numPasses = n;
	if (n == 0)
		return false;

	// alpha of the picture: the stencil has to follow what is written to it
	// the same for all pixels
	if (BITS(st.test, 14, 1) && !writeAlpha && target->sameVersion == target->alphaVersion) {
		if (target->allOne != (BITS(st.test, 15, 1) != 0))
			return false;
	} else if (BITS(st.test, 14, 1)) {
		p->destAlpha = true;
		p->wantOne = BITS(st.test, 15, 1);
		if (target->stencilVersion != target->alphaVersion)
			MarkAlpha(target);
		if (writeAlpha) {
			Prepared old = *p;
			p->numPasses = 0;
			for (int i = 0; i < old.numPasses; i++) {
				Pass a = old.passes[i], b = a;
				if (!a.colour) {
					p->passes[p->numPasses++] = a;
					continue;
				}
				a.split = 1;
				b.split = 2;
				a.stencilOne = !p->wantOne;
				b.stencilZero = p->wantOne;
				p->passes[p->numPasses++] = a;
				p->passes[p->numPasses++] = b;
			}
		}
	} else if (writeAlpha && !dry)
		target->alphaVersion++;

	p->raster = raster;
	if (!dry) {
		SetTarget(target);
		SetRenderStatePtr(TEXTURERASTER, raster);
		SetRenderState(TEXTUREFILTER, rw::Texture::NEAREST);
	}
	// More pixels than the game knows: nobody compares them with those of the GS. The card filters by itself, one read
	// in place of eight, and finer
	Word mag = BITS(st.tex1, 5, 1), min = BITS(st.tex1, 6, 3);
	if (textured && mag == 1 && (min == 1 || min >= 4) && f[1][2] < 2 && f[1][3] < 2 && f[4][2] != 0.0f) {
		f[7][1] = 1;
		p->linear = true;
		p->wrapU = f[1][2] == 0 ? rw::Texture::WRAP : rw::Texture::CLAMP;
		p->wrapV = f[1][3] == 0 ? rw::Texture::WRAP : rw::Texture::CLAMP;
	}
	if (p->linear && !dry) {
		SetModelFilter(st);
		SetRenderState(rw::TEXTUREADDRESSU, p->wrapU);
		SetRenderState(rw::TEXTUREADDRESSV, p->wrapV);
	}
	if (!dry) {
		SetRenderState(CULLMODE, CULLNONE);
		SetRenderState(ZTESTENABLE, p->zTest);
	}
	p->replaceAlpha = writeAlpha && f[7][0] != 2.0f;
	bool scaled = IsScaled(target);
	float t[4] = { 2.0f / target->width, 2.0f / target->height, scaled ? 0.5f / target->scaleX : 0.5f,
		scaled ? 0.5f / target->scaleY : 0.5f };
	if (scaled && t[2] == 0.5f && t[3] == 0.5f)
		t[2] = 0.50001f;
	memcpy(p->place, t, sizeof(t));
	if (!dry)
		gl3::setUniform(u_target, t);
	return true;
}

static void
SetPass(Prepared *p, int i)
{
	gLastLook = -1;
	Pass &pass = p->passes[i];
	p->pixel[5][2] = pass.test;
	p->pixel[5][3] = pass.split;
	SetRenderState(ZWRITEENABLE, pass.depth);
	gl3::setAlphaReplace(pass.colour && p->replaceAlpha);
	if (pass.colour)
		SetBlend(p->blend, p->source, p->dest);
	else
		SetBlend(true, BLENDZERO, BLENDONE);
	SetRenderState(STENCILENABLE, p->destAlpha);
	if (p->destAlpha) {
		SetRenderState(STENCILFUNCTION, STENCILEQUAL);
		SetRenderState(STENCILFUNCTIONREF, p->wantOne);
		SetRenderState(STENCILFUNCTIONMASK, 0xFF);
		SetRenderState(STENCILFUNCTIONWRITEMASK, 0xFF);
		SetRenderState(STENCILFAIL, STENCILKEEP);
		SetRenderState(STENCILZFAIL, STENCILKEEP);
		SetRenderState(STENCILPASS, pass.stencilZero ? STENCILZERO : pass.stencilOne ? STENCILINCSAT : STENCILKEEP);
	}
	gCounters.draws++;
}

static float gSimplePlace[4]; // and u_place
static float gSimpleNow[4][4]; // the constants that SimplePass made last

// The usual cases with the short shader: hardware filter, modulation, no part of the
// target cut off, no test of the alpha of the picture. Gives which of the shaders (SIMPLE_...) after setting its
// constants, or -1: the complete one has to do it
static int
SimplePass(
	const State &st, const Prepared &p, int i, float (*out)[4] = nil) // out: for the constants, instead of setting them
{
	const float (*f)[4] = p.pixel;
	const Surface *target = st.target;
	const Pass &pass = p.passes[i];
	int how = 0;
	if (p.before || pass.split != 0.0f || f[7][0] == 3.0f)
		return -1;
	if (f[8][0] > 0.0f || f[8][1] > 0.0f || f[8][2] < target->width - 1 || f[8][3] < target->height - 1)
		return -1;
	float s[4][4];
	memset(s, 0, sizeof(s));
	const float fixed = f[7][3] / 128.0f;
	const bool isAlpha = f[7][2] != 0.0f;
	s[0][0] = f[7][0] != 1.0f ? 1.0f : isAlpha ? 0.0f : fixed;
	s[0][1] = f[7][0] == 1.0f && isAlpha;
	s[0][2] = f[7][0] == 2.0f && !isAlpha ? fixed : 0.0f;
	s[0][3] = f[7][0] != 2.0f || isAlpha;
	if (f[0][2] != 0.0f && (pass.colour || pass.test != 0.0f)) {
		float place[4] = { 1.0f, 1.0f, 0.0f, 0.0f }; // s, t of the game -> of the raster: factor, offset
		if (f[0][0] != 0.0f && !(f[0][0] == 1.0f && f[0][1] == 0.0f && f[4][3] != 0.0f))
			return -1; // not modulated. Reflections on cars have the colour of the texture: DrawMeshNow tells the
					   // vertex program
		if (st.textureSurface) { // a picture may be smaller than its texture in the game, and have more pixels
			const Raster *raster = p.raster;
			if (f[4][2] == 0.0f && f[0][1] != 0.0f)
				return -1; // alpha of 16 bits
			if (f[7][1] == 0.0f && (f[4][0] != 0.0f || (f[4][1] != 0.0f && f[4][1] != 1.0f)))
				return -1;
			place[0] = f[1][0] / raster->width;
			place[1] = f[1][1] / raster->height;
			if (f[1][2] == 0.0f && place[0] != 1.0f || f[1][3] == 0.0f && place[1] != 1.0f)
				return -1; // repeated
			place[2] = -f[11][2] / raster->width;
			place[3] = -f[11][3] / raster->height;
			SetRenderState(rw::TEXTUREADDRESSU, f[1][2] == 0 ? rw::Texture::WRAP : rw::Texture::CLAMP);
			SetRenderState(rw::TEXTUREADDRESSV, f[1][3] == 0 ? rw::Texture::WRAP : rw::Texture::CLAMP);
		} else if (f[7][1] == 0.0f || (int)f[1][0] != st.texture->width || (int)f[1][1] != st.texture->height)
			return -1; // not filtered by the card
		memcpy(gSimplePlace, place, sizeof(place));
		if (out == nil)
			gl3::setUniform(u_place, place);
		how |= SIMPLE_TEXTURED;
		s[1][0] = f[0][1] == 0.0f;
		s[1][1] = f[0][1] != 0.0f ? f[4][2] / 128.0f : 0.0f;
		if (f[4][1] >= 4.0f && f[4][3] == 0.0f) { // levels; not for models, there the card finds them
			s[2][0] = f[3][1];
			s[2][1] = f[3][3] == 0.0f ? f[3][0] : 0.0f;
			s[2][2] = f[3][2];
		}
	}
	s[1][2] = f[0][3] == 0.0f;
	if (pass.test != 0.0f) {
		if (f[5][0] != 5.0f && f[5][0] != 6.0f)
			return -1; // GEQUAL, GREATER
		how |= SIMPLE_TEST;
		s[1][3] = (f[5][1] + (f[5][0] == 6.0f) - 0.25f) / 128.0f; // whole numbers there
		s[2][3] = pass.test == 1.0f ? 1.0f : -1.0f;
	}
	s[3][0] = f[6][0] / 255.0f;
	s[3][1] = f[6][1] / 255.0f;
	s[3][2] = f[6][2] / 255.0f;
	s[3][3] = f[0][3] == 0.0f ? 255.0f : 255.0f * 255.0f / 256.0f;
	if (s[0][0] == 1.0f && s[0][1] == 0.0f && s[0][2] == 0.0f && s[0][3] == 1.0f)
		how |= SIMPLE_DIRECT;
	memcpy(gSimpleNow, s, sizeof(s));
	if (out)
		memcpy(out, s, sizeof(s));
	else
		gl3::setUniform(u_simple, s);
	return how;
}

// ----- drawing
// The bloom of VCS (PictureEffects.cpp) subtracts a colour from the picture, (0 - source) * FIX + picture. The card has
// no blending for it, so these few draws blend in the shader, with a copy of the target. Their triangles do not lie
// over each other
static bool
ExactBlending(const State &state)
{
	return (state.prim & 0x40) && (state.alpha & 0x3) == 2 && (state.alpha >> 2 & 0x3) == 0 &&
		(state.frame >> 32 & 0xFFFFFF) == 0;
}

static gl3::Shader *GetSimpleScreenShader(int how);
static gl3::Shader *GetFlatShader();

static bool
IsSameState(const State &a, const State &b)
{
	const Long level = 3ull << 19 | 0xFFFull << 32;
	Long tex1 = a.tex1 ^ b.tex1;
	if (BITS(a.tex1, 6, 3) >= 4 && BITS(b.tex1, 6, 3) >= 4)
		tex1 &= ~level;
	return tex1 == 0 && a.texture == b.texture && a.test == b.test && a.alpha == b.alpha && a.zbuf == b.zbuf &&
		a.frame == b.frame && a.clamp == b.clamp && a.tex0 == b.tex0 && a.scissor == b.scissor &&
		a.fogColour == b.fogColour && a.prim == b.prim && a.textureSurface == b.textureSurface && a.target == b.target;
}

static bool
IsAllOne(const ScreenVertex *vertices, Word numVertices)
{
	for (Word i = 0; i < numVertices; i++)
		if ((*(const Word *)vertices[i].colour ^ 0x80808080) != 0)
			return false;
	return true;
}

// Nothing but colour * texture, without perspective, fog or smaller levels: after SimplePass. The clouds are drawn like
// that, many over each other, and were a third of the time of the card in the park
static bool
IsFlat(int how, const ScreenVertex *vertices, Word numVertices)
{
	const float (*s)[4] = gSimpleNow;
	if (how != (SIMPLE_TEXTURED | SIMPLE_DIRECT) || s[1][2] == 0.0f || fminf(s[2][0], s[2][2]) > 0.0f)
		return false;
	for (Word i = 0; i < numVertices; i++)
		if (vertices[i].q != 1.0f)
			return false;
	return true;
}

static bool
IsTestOff(Long test)
{
	return !BITS(test, 14, 1) && (!BITS(test, 0, 1) || BITS(test, 1, 3) == 1) &&
		(!BITS(test, 16, 1) || BITS(test, 17, 2) == 1);
}

// A picture over the whole target that nothing of the old one shows through: without this the card reads the old one
// first
static bool CoversTarget(const State &st, const ScreenVertex *v, Word numVertices, const Half *indices);
static bool
IsWholeTarget(const State &st, const ScreenVertex *v, Word numVertices, const Half *indices)
{
	const Surface *t = st.target;
	return t != gTarget && t != st.textureSurface && st.textureSurface && !(st.prim & 0x40) && st.frame >> 32 == 0 &&
		CoversTarget(st, v, numVertices, indices);
}

static bool
IsMixed(const State &st) // is what was there before still to be seen? The sky is drawn with the blending switched on,
						 // but with colour * 1 + 0
{
	const Word a = (Word)st.alpha;
	if (!(st.prim & 0x40))
		return false;
	return BITS(a, 4, 2) == 1 || BITS(a, 6, 2) == 1 ||
		(BITS(a, 0, 2) != BITS(a, 2, 2) && (BITS(a, 0, 2) == 1 || BITS(a, 2, 2) == 1));
}

static bool
CoversTarget(const State &st, const ScreenVertex *v, Word numVertices, const Half *indices)
{
	const Surface *t = st.target;
	if (t == nil || numVertices != 4 || indices || !IsTestOff(st.test))
		return false;
	if (BITS(st.scissor, 0, 11) || BITS(st.scissor, 32, 11) || BITS(st.scissor, 16, 11) < t->width - 1 ||
		BITS(st.scissor, 48, 11) < t->height - 1)
		return false;
	int corners = 0;
	for (int i = 0; i < 4; i++) {
		const bool left = v[i].x <= 0.0f, up = v[i].y <= 0.0f;
		if ((!left && v[i].x < t->width) || (!up && v[i].y < t->height))
			return false;
		corners |= 1 << (left + 2 * up);
	}
	return corners == 15;
}

// The alpha of all pixels that IsWithoutColour only noted. Where the game now changes the alpha of some pixels alone
// (the inside of boats, where no water is drawn), the others need it too: without it there was no water in front of the
// sky as soon as a boat was near
static struct {
	Surface *target;
	State state;
	Primitive primitive;
	ScreenVertex vertices[4];
} gUnwritten;
static void DrawScreenNow(const State &given, Primitive primitive, const ScreenVertex *vertices, Word numVertices,
	const Half *indices, Word numIndices);

static void
ForgetAlpha(Surface *s)
{
	if (gUnwritten.target == s)
		gUnwritten.target = nil;
}

static void
WriteAlpha(const State &st) // before a draw
{
	Surface *target = st.target;
	if (target == nil || gUnwritten.target != target || st.frame >> 56 == 0xFF ||
		(st.frame >> 32 & 0xFFFFFF) != 0xFFFFFF)
		return;
	gUnwritten.target = nil; // first: drawing comes back here
	if (target->sameVersion != target->alphaVersion)
		return;
	DrawScreenNow(gUnwritten.state, gUnwritten.primitive, gUnwritten.vertices, 4, nil, 0);
}

static void
DrawScreenNow(const State &given, Primitive primitive, const ScreenVertex *vertices, Word numVertices,
	const Half *indices, Word numIndices)
{
	WriteAlpha(given);
	static const PrimitiveType types[] = { PRIMTYPELINELIST, PRIMTYPEPOLYLINE, PRIMTYPETRILIST, PRIMTYPETRISTRIP,
		PRIMTYPETRIFAN };
	Prepared p;
	State state = given;
	if (state.target == gStale && gStale && !IsMixed(state) && state.frame >> 32 == 0 &&
		CoversTarget(state, vertices, numVertices, indices))
		gStale = nil;
	// the texture alone is the texture times 1
	if (BITS(state.tex0, 35, 2) == 1 && IsAllOne(vertices, numVertices))
		state.tex0 &= ~(3ull << 35);
	if (IsWholeTarget(state, vertices, numVertices, indices)) {
		RGBA c = makeRGBA(0, 0, 0, 0);
		SetTarget(nil);
		state.target->camera->clear(&c, Camera::CLEARIMAGE);
	}
	if (numVertices == 0 || !Prepare(state, false, 0, 0, &p, ExactBlending(state)))
		return;
	const bool hasIndices = indices != nil;
	std::vector<uint16> count;
	if (indices == nil) {
		count.resize(numVertices);
		for (Word i = 0; i < numVertices; i++)
			count[i] = i;
		indices = count.data();
		numIndices = numVertices;
	}
	gl3::AttribDesc a[3] = { { 0, gl3::ATTRIBTYPE_FLOAT, 0, 4, sizeof(ScreenVertex), 0 },
		{ 1, gl3::ATTRIBTYPE_FLOAT, 0, 3, sizeof(ScreenVertex), offsetof(ScreenVertex, s) },
		{ 2, gl3::ATTRIBTYPE_UBYTE, 0, 4, sizeof(ScreenVertex), offsetof(ScreenVertex, colour) } };
	if (p.before) {
		if (gBeforeName == nil)
			gBeforeName = rw::Texture::create(nil);
		gBeforeName->raster = p.before;
		gBeforeName->filterAddressing = rw::Texture::NEAREST | rw::Texture::CLAMP << 8 | rw::Texture::CLAMP << 12;
		gl3::setTexture(1, gBeforeName);
	}
	gl3::im2dOverrideShader = p.before ? gExactShader : gScreenShader;
	for (int i = 0; i < p.numPasses; i++) {
		SetPass(&p, i);
		int how = SimplePass(state, p, i);
		gCounters.complete += how < 0;
		if (how < 0)
			gl3::setUniform(u_pixel, p.pixel);
		gl3::im2dOverrideShader = how < 0        ? (p.before ? gExactShader : gScreenShader)
			: IsFlat(how, vertices, numVertices) ? GetFlatShader()
												 : GetSimpleScreenShader(how);
		ListDraw("screen", state, nil, 0, how, numIndices, i);
		if (getenv(GAME_ENV "DRAWLIST") && gPicture == (Word)atoi(getenv(GAME_ENV "DRAWLIST")) &&
			primitive >= TRIANGLES) {
			float area = 0.0f;
			const int step = primitive == TRIANGLES ? 3 : 1;
			for (Word k = 0; k + 2 < numIndices; k += step) {
				const ScreenVertex &a = vertices[indices[primitive == TRIANGLE_FAN ? 0 : k]],
								   &b = vertices[indices[k + 1]], &c = vertices[indices[k + 2]];
				area += fabsf((b.x - a.x) * (c.y - a.y) - (c.x - a.x) * (b.y - a.y)) * 0.5f;
			}
			printf(
				"AREA %.1f%% of %ux%u test %llx alpha %llx blend %d ztest %d zwrite %d colour %u %u %u %u z %.0f surface %p\n",
				area * 100.0f / (state.target->width * state.target->height), state.target->width, state.target->height,
				state.test, state.alpha, p.blend, p.zTest, p.passes[i].depth, vertices[0].colour[0],
				vertices[0].colour[1], vertices[0].colour[2], vertices[0].colour[3], vertices[0].z,
				(void *)state.textureSurface);
		}
		gl3::im2DRenderIndexedPrimitiveCustom(
			types[primitive], a, 3, (void *)vertices, numVertices, (void *)indices, numIndices);
	}
	// one alpha everywhere (the game does this before the waves)
	if ((state.frame >> 56 & 0xFF) == 0 && !p.destAlpha && !(state.prim & 0x10) && !hasIndices &&
		CoversTarget(state, vertices, numVertices, nil)) {
		bool one = true, none = true;
		for (Word i = 0; i < numVertices; i++)
			if (vertices[i].colour[3] >= 0x80)
				none = false;
			else
				one = false;
		if (one || none) {
			state.target->sameVersion = state.target->alphaVersion;
			state.target->allOne = one;
		}
	}
	gl3::im2dOverrideShader = nil;
	if (p.before)
		gl3::setTexture(1, nil);
}

// The blur and the colour filter of the original lay one picture over the target four times, each time a part of a
// pixel further: mixed with a fixed factor, at the end added. All of that is target * b + picture * a, so it
// is one draw, at the mean of the places
static Primitive gLayerPrimitive;
static struct {
	bool any;
	int num;
	State state;
	ScreenVertex vertices[4];
	float x[4], y[4], s[4], t[4], weight, a[3], b;
} gLayers;

static bool
IsLayer(const State &st, Primitive primitive, const ScreenVertex *v, Word numVertices, const Half *indices)
{
	if (numVertices != 4 || indices || (primitive != TRIANGLE_STRIP && primitive != TRIANGLE_FAN) ||
		!st.textureSurface || st.textureSurface == st.target)
		return false;
	const Word how = (Word)st.alpha & 0xFF; // (picture - target) * FIX + target; picture * FIX + target
	if ((st.prim & 0x70) != 0x50 || (how != 0x64 && how != 0x68) || BITS(st.tex0, 34, 3) != 0 || st.frame >> 32 != 0 ||
		!IsTestOff(st.test))
		return false;
	for (int i = 1; i < 4; i++)
		if (memcmp(v[i].colour, v[0].colour, 4) != 0)
			return false;
	return true;
}

static bool
IsOnLayers(const State &st, const ScreenVertex *v)
{
	State same = st;
	same.alpha = gLayers.state.alpha;
	if (!gLayers.any || !IsSameState(same, gLayers.state))
		return false;
	for (int i = 0; i < 4; i++) {
		const ScreenVertex &w = gLayers.vertices[i];
		if (fabsf(v[i].x - w.x) > 0.5f || fabsf(v[i].y - w.y) > 0.5f || fabsf(v[i].s - w.s) * 512.0f > 0.5f ||
			fabsf(v[i].t - w.t) * 512.0f > 0.5f || v[i].q != w.q)
			return false;
	}
	return true;
}

static void
AddLayer(const State &st, const ScreenVertex *v)
{
	const float factor = BITS(st.alpha, 32, 8) / 128.0f, left = ((Word)st.alpha & 0xFF) == 0x64 ? 1.0f - factor : 1.0f;
	if (!gLayers.any) {
		memset((void *)&gLayers, 0, sizeof(gLayers));
		gLayers.any = true;
		gLayers.state = st;
		gLayers.b = 1.0f;
		memcpy(gLayers.vertices, v, sizeof(gLayers.vertices));
	}
	gLayers.num++;
	gLayers.b *= left;
	for (int k = 0; k < 3; k++)
		gLayers.a[k] = gLayers.a[k] * left + factor * v[0].colour[k] / 128.0f;
	gLayers.weight = gLayers.weight * left + factor;
	for (int i = 0; i < 4; i++) {
		gLayers.x[i] = gLayers.x[i] * left + factor * v[i].x;
		gLayers.y[i] = gLayers.y[i] * left + factor * v[i].y;
		gLayers.s[i] = gLayers.s[i] * left + factor * v[i].s;
		gLayers.t[i] = gLayers.t[i] * left + factor * v[i].t;
	}
}

static void
DrawLayers(Primitive primitive)
{
	gLayers.any = false;
	if (gLayers.num > 1 && gLayers.weight > 0.0f && gLayers.b >= 0.0f) {
		gLayers.state.alpha =
			1 | 2 << 2 | 2 << 4 | 0 << 6 | (Long)(gLayers.b * 128.0f + 0.5f) << 32; // target * FIX + picture
		for (int i = 0; i < 4; i++) {
			ScreenVertex &v = gLayers.vertices[i];
			v.x = gLayers.x[i] / gLayers.weight;
			v.y = gLayers.y[i] / gLayers.weight;
			v.s = gLayers.s[i] / gLayers.weight;
			v.t = gLayers.t[i] / gLayers.weight;
			for (int k = 0; k < 3; k++) {
				float c = gLayers.a[k] * 128.0f + 0.5f;
				v.colour[k] = c > 255.0f ? 255 : (Byte)c;
			}
		}
	}
	DrawScreenNow(gLayers.state, primitive, gLayers.vertices, 4, nil, 0);
}

// The effects at the end of a picture. The original makes the picture smaller (512 x 512), lays that over it three
// times (softer, each time moved by two pixels to another side), then the picture before (trails), and clears the
// depth. Each of them fills the whole screen and reads it again, more work for a small card than the city itself. When
// all of it comes one after the other it is one draw from the picture into another raster, and the rasters change
// places. The small picture is not made then. The shader cuts off after each layer like the GS: a card that rounds
// makes the picture brighter
enum { MAX_EFFECT_LAYERS = 3 };
static struct {
	bool shrunk, trail, clearDepth, added;
	State shrink, trailState;
	ScreenVertex shrinkVertices[4], trailVertices[4];
	Primitive primitive;
	int numLayers;
	struct {
		float x, y, factor;
	} layers[MAX_EFFECT_LAYERS]; // moved by, in pixels
	Byte colour[4], addedColour[4]; // of all the layers; of the one that is added after them
} gEffect;

static bool
ReadsWholePicture(const State &st, const ScreenVertex *v, float width, float height,
	float move = 1.0f) // width, height: what of the texture holds the picture; move: so far it may lie beside its place
{
	const float w = (float)(1 << BITS(st.tex0, 26, 4)), h = (float)(1 << BITS(st.tex0, 30, 4));
	const Surface *t = st.target;
	int corners = 0;
	for (int i = 0; i < 4; i++) {
		const bool left = v[i].x < move + 1.0f, up = v[i].y < move + 1.0f;
		if (v[i].q != 1.0f || fabsf(v[i].x - (left ? 0.0f : t->width)) > move ||
			fabsf(v[i].y - (up ? 0.0f : t->height)) > move || fabsf(v[i].s * w - (left ? 0.0f : width)) > 1.0f ||
			fabsf(v[i].t * h - (up ? 0.0f : height)) > 1.0f)
			return false;
		corners |= 1 << (left + 2 * up);
	}
	return corners == 15;
}

static bool
AddToEffect(const State &st, Primitive primitive, const ScreenVertex *v, Word numVertices, const Half *indices)
{
	if (numVertices != 4 || indices || (primitive != TRIANGLE_STRIP && primitive != TRIANGLE_FAN) || st.target == nil)
		return false;
	if (!gEffect.shrunk) {
		if (st.target->width != 512 || !IsWholeTarget(st, v, numVertices, indices) ||
			!ReadsWholePicture(st, v, (float)st.textureSurface->width, (float)st.textureSurface->height))
			return false;
		DrawWaiting();
		gEffect.shrunk = true;
		gEffect.trail = gEffect.clearDepth = gEffect.added = false;
		gEffect.numLayers = 0;
		gEffect.shrink = st;
		gEffect.primitive = primitive;
		memcpy(gEffect.shrinkVertices, v, sizeof(gEffect.shrinkVertices));
		return true;
	}
	if (st.target != gEffect.shrink.textureSurface || gEffect.clearDepth)
		return false;
	if (IsLayer(st, primitive, v, numVertices, indices)) {
		const bool added = ((Word)st.alpha & 0xFF) == 0x68;
		if (gEffect.trail)
			return false;
		if (st.textureSurface == gEffect.shrink.target) {
			if (!ReadsWholePicture(st, v, 512.0f, 512.0f, 4.0f))
				return false;
			if (added) { // in VCS always black, which does nothing; in LCS the colour of the hour
				if ((v[0].colour[0] | v[0].colour[1] | v[0].colour[2]) == 0)
					return true;
				if (!gEffect.numLayers || gEffect.added || BITS(st.alpha, 32, 8) != 0x80)
					return false;
				gEffect.added = true;
				memcpy(gEffect.addedColour, v[0].colour, 4);
				return true;
			}
			if (gEffect.added || gEffect.numLayers == MAX_EFFECT_LAYERS ||
				(gEffect.numLayers && memcmp(gEffect.colour, v[0].colour, 3) != 0))
				return false;
			auto &l = gEffect.layers[gEffect.numLayers++];
			l.x = v[0].x;
			l.y = v[0].y;
			for (int i = 1; i < 4; i++) {
				l.x = fminf(l.x, v[i].x);
				l.y = fminf(l.y, v[i].y);
			}
			l.factor = (float)BITS(st.alpha, 32, 8);
			memcpy(gEffect.colour, v[0].colour, 4);
			return true;
		}
		if (!gEffect.numLayers || added ||
			!ReadsWholePicture(st, v, (float)st.textureSurface->width, (float)st.textureSurface->height))
			return false;
		gEffect.trail = true;
		gEffect.trailState = st;
		memcpy(gEffect.trailVertices, v, sizeof(gEffect.trailVertices));
		return true;
	}
	if (gEffect.numLayers && st.frame >> 32 == 0xFFFFFFFF && !BITS(st.zbuf, 32, 1) &&
		CoversTarget(st, v, numVertices, indices) && v[0].z == 0.0f && v[1].z == 0.0f && v[2].z == 0.0f &&
		v[3].z == 0.0f) {
		gEffect.clearDepth = true;
		return true;
	}
	return false;
}

static void
DrawEffect() // what AddToEffect has taken
{
	auto e = gEffect;
	gEffect.shrunk = false; // first: drawing comes back here
	if (e.numLayers == 0) {
		DrawScreenNow(e.shrink, e.primitive, e.shrinkVertices, 4, nil, 0);
		return;
	}
	Surface *s = e.shrink.textureSurface;
	Raster *from = s->raster;
	if (s->spare == nil)
		s->spare = Raster::create(s->rasterWidth, s->rasterHeight, 32, Raster::CAMERATEXTURE | Raster::C8888);
	SetTarget(nil);
	s->raster = s->spare;
	s->spare = from;
	s->camera->frameBuffer = s->raster;
	RGBA c = makeRGBA(0, 0, 0, 0);
	s->camera->clear(&c, Camera::CLEARIMAGE | (e.clearDepth ? Camera::CLEARZ : 0));
	SetTarget(s);
	ResetState();
	gl3::PS2Final f;
	memset(&f, 0, sizeof(f));
	f.numLayers = e.numLayers;
	for (int i = 0; i < e.numLayers; i++) {
		f.layers[i].x = e.layers[i].x / s->width;
		f.layers[i].y = e.layers[i].y / s->height;
		f.layers[i].factor = e.layers[i].factor / 128.0f;
	}
	for (int k = 0; k < 3; k++) {
		f.colour[k] = e.colour[k] / 128.0f;
		if (e.added)
			f.addedColour[k] = e.addedColour[k] / 128.0f;
		if (e.trail)
			f.trailColour[k] = e.trailVertices[0].colour[k] / 128.0f;
	}
	if (e.trail)
		f.trailFactor = BITS(e.trailState.alpha, 32, 8) / 128.0f;
	gl3::drawPS2Final(from, e.trail ? e.trailState.textureSurface->raster : nil, &f);
	ListDraw("effects", e.shrink, nil, e.numLayers, e.trail | e.clearDepth << 1, 6, 0);
	s->alphaVersion++;
	s->sameVersion = s->alphaVersion;
	s->allOne = false;
}

static void
DrawBlur(const State &st, const ScreenVertex *v) // BLUR in gfx.h
{
	Surface *s = st.target, *from = st.textureSurface;
	if (s == nil || from == nil || s == from)
		return;
	if (s == gStale)
		gStale = nil;
	SetTarget(s);
	RGBA c = makeRGBA(0, 0, 0, 0);
	s->camera->clear(&c, Camera::CLEARIMAGE);
	ResetState();
	gl3::PS2Bloom b;
	for (int i = 0; i < 4; i++) {
		b.moves[i][0] = v[i].s;
		b.moves[i][1] = v[i].t;
	}
	b.brightness = v[0].colour[0] / 128.0f;
	b.limit = v[0].z;
	b.width = s->width;
	gl3::drawPS2Bloom(from->raster, &b);
	ListDraw("blur", st, nil, 0, 0, 6, 0);
	s->alphaVersion++;
	s->sameVersion = s->alphaVersion;
	s->allOne = true;
}

// Two draws over the whole target that show nothing: the game clears the depth with one, and sets the alpha of all
// pixels with the other
static bool
IsWithoutColour(const State &st, Primitive primitive, const ScreenVertex *v, Word numVertices, const Half *indices)
{
	if (((Word)(st.frame >> 32) & 0xFFFFFF) != 0xFFFFFF || !CoversTarget(st, v, numVertices, indices))
		return false;
	const bool writeAlpha = st.frame >> 56 != 0xFF, writeZ = !BITS(st.zbuf, 32, 1);
	if (writeAlpha) {
		if (writeZ || (st.prim & 0x10 && BITS(st.tex0, 34, 1)))
			return false;
		const bool one = v[0].colour[3] >= 0x80;
		for (int i = 1; i < 4; i++)
			if ((v[i].colour[3] >= 0x80) != one)
				return false;
		st.target->alphaVersion++; // only the test of the destination alpha asks for it, see Prepare; the alpha itself
								   // is not written, unless WriteAlpha has to
		gUnwritten.target = st.target;
		gUnwritten.state = st;
		gUnwritten.primitive = primitive;
		memcpy(gUnwritten.vertices, v, sizeof(gUnwritten.vertices));
		st.target->sameVersion = st.target->alphaVersion;
		st.target->allOne = one;
		return true;
	}
	if (writeZ) {
		for (int i = 0; i < 4; i++)
			if (v[i].z != 0.0f)
				return false;
		SetTarget(st.target);
		st.target->camera->clear(nil, Camera::CLEARZ);
	}
	return true;
}

// A part waits: the next one is mostly the next piece of the same model with the same state, and
// both are one draw. The game sets the level of the texture (K, L of TEX1) for each piece; there the card finds the
// level by itself, so it does not count
static struct {
	bool any;
	State state;
	Word stages;
	Constants constants;
	Mesh *mesh;
	gl3::InstanceData inst;
	bool shines;
	State shine;
} gWaiting; // shine: the reflection on it

// The sky fills the screen several times (colours, clouds), and most of it is hidden by the city that comes next. So it
// waits for the solid things at the beginning of a picture, and is then drawn where the depth is still that of the
// cleared picture
struct SkyDraw {
	State state;
	Primitive primitive;
	bool indexed;
	std::vector<ScreenVertex> vertices;
	std::vector<Half> indices;
};
static std::vector<SkyDraw> gSky;

static bool
IsSky(const State &st, const ScreenVertex *v, Word numVertices, const Half *indices)
{
	if (gFresh == nil || st.target != gFresh || st.textureSurface || BITS(st.test, 14, 1) || !BITS(st.zbuf, 32, 1) ||
		(BITS(st.test, 16, 1) && BITS(st.test, 17, 2) != 1))
		return false;
	if (st.frame >> 32 != 0)
		return false;
	return gSky.size() || (!IsMixed(st) && CoversTarget(st, v, numVertices, indices));
}

static bool IsDepthSolid(const State &st);
static bool
IsSolid(const State &st)
{
	return gSky.size() && st.target == gSky[0].state.target && IsDepthSolid(st);
}

static void DrawWaitingMesh();
static bool gHold; // nothing that waits is drawn now
static void DrawSky();

// Rain, shadows, letters, the map: many small draws one after the other with the same state. As the buffers of Vice
// City they wait here and become one
static struct {
	bool any, lines;
	State state;
	std::vector<ScreenVertex> vertices;
	std::vector<Half> indices;
} gJoined;

static bool
CanJoin(const State &st, const ScreenVertex *v, Word numVertices, const Half *indices)
{
	if (st.target == nil || st.textureSurface || numVertices > 4096 || BITS(st.test, 14, 1) ||
		CoversTarget(st, v, numVertices, indices))
		return false;
	return !BITS(st.test, 0, 1) || BITS(st.test, 1, 3) == 1 || BITS(st.test, 12, 2) == 0 ||
		BITS(st.zbuf, 32, 1); // one pass: the order stays
}

static void
Join(const State &given, Primitive primitive, const ScreenVertex *vertices, Word numVertices, const Half *indices,
	Word numIndices)
{
	State state = given;
	const bool lines = primitive == LINES || primitive == LINE_STRIP;
	if (BITS(state.tex0, 35, 2) == 1 && IsAllOne(vertices, numVertices))
		state.tex0 &= ~(3ull << 35); // as DrawScreenNow
	if (!gJoined.any || gJoined.lines != lines || gJoined.vertices.size() + numVertices > 16384 ||
		!IsSameState(gJoined.state, state)) {
		DrawWaiting();
		gJoined.any = true;
		gJoined.lines = lines;
		gJoined.state = state;
		gJoined.vertices.clear();
		gJoined.indices.clear();
	}
	const Word first = gJoined.vertices.size(), n = indices ? numIndices : numVertices;
	gJoined.vertices.insert(gJoined.vertices.end(), vertices, vertices + numVertices);
	auto add = [&](Word i) { gJoined.indices.push_back(first + (indices ? indices[i] : i)); };
	switch (primitive) {
	case LINES:
		for (Word i = 0; i + 1 < n; i += 2) {
			add(i);
			add(i + 1);
		}
		break;
	case LINE_STRIP:
		for (Word i = 0; i + 1 < n; i++) {
			add(i);
			add(i + 1);
		}
		break;
	case TRIANGLES:
		for (Word i = 0; i + 2 < n; i += 3) {
			add(i);
			add(i + 1);
			add(i + 2);
		}
		break;
	case TRIANGLE_STRIP:
		for (Word i = 0; i + 2 < n; i++) {
			add(i);
			add(i + 1);
			add(i + 2);
		}
		break;
	case TRIANGLE_FAN:
		for (Word i = 1; i + 1 < n; i++) {
			add(0);
			add(i);
			add(i + 1);
		}
		break;
	}
}

static void
DrawJoined()
{
	gJoined.any = false; // first: drawing comes back here
	if (gJoined.indices.size())
		DrawScreenNow(gJoined.state, gJoined.lines ? LINES : TRIANGLES, gJoined.vertices.data(),
			gJoined.vertices.size(), gJoined.indices.data(), gJoined.indices.size());
}

static void
DrawSky()
{
	std::vector<SkyDraw> sky;
	sky.swap(gSky); // first: drawing comes back here
	Surface *target = sky[0].state.target;
	const bool same = target->sameVersion == target->alphaVersion,
			   one = target->allOne; // the game has set the alpha of all pixels while the sky was waiting
	for (SkyDraw &d : sky) {
		d.state.test = (d.state.test & ~(7ull << 16)) | 1 << 16 | 2 << 17;
		for (ScreenVertex &v : d.vertices)
			v.z = 0.0f;
		const Half *indices = d.indexed ? d.indices.data() : nil;
		if (CanJoin(d.state, d.vertices.data(), d.vertices.size(), indices))
			Join(d.state, d.primitive, d.vertices.data(), d.vertices.size(), indices, d.indices.size());
		else {
			DrawWaiting();
			DrawScreenNow(d.state, d.primitive, d.vertices.data(), d.vertices.size(), indices, d.indices.size());
		}
	}
	if (gJoined.any)
		DrawJoined();
	target->alphaVersion++; // not one alpha everywhere. But for the game this was before all of them were set:
							// otherwise the water, which is drawn only where the alpha is
	if (same) {
		target->sameVersion = target->alphaVersion;
		target->allOne = one;
	} // still that one, had holes where the sky has another
}

// The small picture for the reflections on cars. The game makes it in the middle of a picture from what is there so
// far, and once more after the effects. Changing the target is dear on a small card (the whole picture is written and
// read again), so it is made once. LCS: from the finished scene before the effects, the cars show the picture before.
// VCS: the one in the middle. The finished scene has the car itself in it and the brighter colours of the end, and what
// a car reflects of itself adds up from picture to picture: green cars
static Surface *gReflection;
static Word gReflectionPicture;
enum Reflection { NO_REFLECTION, REFLECTION_LEFT_OUT, REFLECTION_NOW }; // now: before the effects that wait

static Reflection
IsReflection(const State &st, const ScreenVertex *vertices, Word numVertices, const Half *indices)
{
	static Reflection how;
	if (st.target == nil || st.target->width != 128)
		return how = NO_REFLECTION;
	if (st.textureSurface && st.textureSurface->width >= 512) {
		const bool end = gEffect.shrunk && gEffect.numLayers && gEffect.shrink.textureSurface == st.textureSurface;
#ifdef GTA_VCS
		how = !end                                                       ? NO_REFLECTION
			: gReflection == st.target && gReflectionPicture == gPicture ? REFLECTION_LEFT_OUT
																		 : REFLECTION_NOW;
		if (!end) {
			gReflection = st.target;
			gReflectionPicture = gPicture;
		}
#else
		how = end                                                            ? REFLECTION_NOW
			: gReflection == st.target && gPicture - gReflectionPicture <= 2 ? REFLECTION_LEFT_OUT
																			 : NO_REFLECTION;
		if (end) {
			gReflection = st.target;
			gReflectionPicture = gPicture;
		}
#endif
	}
	return how;
}

void
DrawScreen(const State &state, Primitive primitive, const ScreenVertex *vertices, Word numVertices, const Half *indices,
	Word numIndices)
{
	if (primitive == BLUR) {
		DrawWaiting();
		DrawBlur(state, vertices);
		return;
	}
	if (AddToEffect(state, primitive, vertices, numVertices, indices))
		return;
	if (const Reflection how = IsReflection(state, vertices, numVertices, indices)) {
		if (how == REFLECTION_NOW && gEffect.shrunk) {
			gHold = true;
			DrawScreenNow(state, primitive, vertices, numVertices, indices, numIndices);
			gHold = false;
		}
		return;
	}
	if (IsSky(state, vertices, numVertices, indices)) {
		if (state.target == gStale)
			gStale = nil;
		SkyDraw d = { state, primitive, indices != nil };
		d.vertices.assign(vertices, vertices + numVertices);
		if (indices)
			d.indices.assign(indices, indices + numIndices);
		gSky.push_back(d);
		return;
	}
	if (gSky.size() && state.target == gSky[0].state.target && state.frame >> 56 != 0xFF &&
		BITS(state.zbuf, 32, 1)) { // only the alpha of all pixels: the sky can go on waiting
		DrawWaitingMesh();
		if (IsWithoutColour(state, primitive, vertices, numVertices, indices))
			return;
	}
	gFresh = nil;
	if (gSky.size())
		DrawWaiting();
	if (gEffect.shrunk)
		DrawWaiting();
	if (IsLayer(state, primitive, vertices, numVertices, indices)) {
		if (gLayers.any && (primitive != gLayerPrimitive || !IsOnLayers(state, vertices)))
			DrawWaiting();
		if (!gLayers.any)
			DrawWaiting();
		AddLayer(state, vertices);
		gLayerPrimitive = primitive;
		return;
	}
	if (CanJoin(state, vertices, numVertices, indices)) {
		if (gLayers.any || gWaiting.any)
			DrawWaiting();
		Join(state, primitive, vertices, numVertices, indices, numIndices);
		return;
	}
	DrawWaiting();
	if (IsWithoutColour(state, primitive, vertices, numVertices, indices))
		return;
	DrawScreenNow(state, primitive, vertices, numVertices, indices, numIndices);
}

struct Box { // of each part of a mesh: where its vertices lie, and how it was drawn last (two: the game draws into two
			 // pictures in turn)
	short low[3], high[3];
	struct {
		int base, look;
		Word serial;
		const Texture *texture;
		bool solid, full;
	} kept[2];
};
static Box *
Boxes(const Mesh *m)
{
	return (Box *)(m->inst + m->numMeshes);
}

static Mesh *
MakeMesh(const void *vertices, gl3::AttribDesc *a, int numAttribs, Word numVertices, const Half *indices,
	Word numIndices, const Part *parts, Word numParts)
{
	Mesh *m = gl3::createInstanceData(PRIMTYPETRILIST, a, numAttribs, vertices, numVertices, indices, numIndices);
	m->inst = (gl3::InstanceData *)rwResize(m->inst, numParts * (sizeof(gl3::InstanceData) + sizeof(Box)),
		MEMDUR_EVENT | ID_GEOMETRY); // the boxes lie behind them
	m->numMeshes = numParts;
	for (Word i = 0; i < numParts; i++) {
		memset(&m->inst[i], 0, sizeof(m->inst[i]));
		m->inst[i].offset = parts[i].firstIndex * sizeof(Half);
		m->inst[i].numIndex = parts[i].numIndices;
		m->inst[i].numVertices = numVertices;
		m->inst[i].material = parts[i].material;
		m->inst[i].minVert = parts[i].group; // not used by the card here
	}
	gCounters.uploads++;
	return m;
}

static Mesh *
MakeModel(const void *vertices, Word stride, bool skin, Word numVertices, const Half *indices, Word numIndices,
	const Part *parts, Word numParts, bool plain = false)
{
	gl3::AttribDesc a[6] = { { 0, gl3::ATTRIBTYPE_SHORT, 0, 4, stride, offsetof(MeshVertex, position) },
		{ 1, gl3::ATTRIBTYPE_UBYTE, 0, 2, stride, offsetof(MeshVertex, uv) },
		{ 2, gl3::ATTRIBTYPE_UBYTE, 0, 4, stride, offsetof(MeshVertex, colour) },
		{ 3, gl3::ATTRIBTYPE_BYTE, 0, 4, stride, offsetof(MeshVertex, normal) },
		{ 4, gl3::ATTRIBTYPE_FLOAT, 0, 4, stride, offsetof(SkinVertex, weights) },
		{ 5, gl3::ATTRIBTYPE_UBYTE, 0, 4, stride, offsetof(SkinVertex, bones) } };
	if (plain) {
		a[1].type = gl3::ATTRIBTYPE_FLOAT;
		a[1].offset = offsetof(PlainVertex, uv);
	}
	Mesh *m = MakeMesh(vertices, a, skin ? 6 : 4, numVertices, indices, numIndices, parts, numParts);
	for (Word i = 0; i < numParts; i++) {
		Word least = 255;
		for (Word k = 0; k < parts[i].numIndices; k++) {
			const Word alpha =
				((const MeshVertex *)((const Byte *)vertices + indices[parts[i].firstIndex + k] * stride))->colour[3];
			if (alpha < least)
				least = alpha;
		}
		m->inst[i].vertexAlpha = least; // here a number: the smallest one of the part
		Box &box = Boxes(m)[i];
		memset(&box, 0, sizeof(box)); // serial 0: nothing is kept
		for (int j = 0; j < 3; j++) {
			box.low[j] = 32767;
			box.high[j] = -32768;
		}
		for (Word k = 0; k < parts[i].numIndices; k++) {
			const short *p =
				((const MeshVertex *)((const Byte *)vertices + indices[parts[i].firstIndex + k] * stride))->position;
			for (int j = 0; j < 3; j++) {
				if (p[j] < box.low[j])
					box.low[j] = p[j];
				if (p[j] > box.high[j])
					box.high[j] = p[j];
			}
		}
	}
	return m;
}
Mesh *
CreateMesh(
	const MeshVertex *v, Word numVertices, const Half *indices, Word numIndices, const Part *parts, Word numParts)
{
	return MakeModel(v, sizeof(*v), false, numVertices, indices, numIndices, parts, numParts);
}
Mesh *
CreateMesh(
	const SkinVertex *v, Word numVertices, const Half *indices, Word numIndices, const Part *parts, Word numParts)
{
	return MakeModel(v, sizeof(*v), true, numVertices, indices, numIndices, parts, numParts);
}
Mesh *
CreateMesh(
	const PlainVertex *v, Word numVertices, const Half *indices, Word numIndices, const Part *parts, Word numParts)
{
	return MakeModel(v, sizeof(*v), false, numVertices, indices, numIndices, parts, numParts, true);
}

Mesh *
CreateMesh(const WaterVertex *vertices, Word numVertices, const Half *indices, Word numIndices, const Part *parts,
	Word numParts)
{
	gl3::AttribDesc a[3] = { // three attributes: this is how DrawMesh knows them
		{ 0, gl3::ATTRIBTYPE_FLOAT, 0, 3, sizeof(WaterVertex), offsetof(WaterVertex, position) },
		{ 1, gl3::ATTRIBTYPE_FLOAT, 0, 2, sizeof(WaterVertex), offsetof(WaterVertex, uv) },
		{ 3, gl3::ATTRIBTYPE_FLOAT, 0, 3, sizeof(WaterVertex), offsetof(WaterVertex, normal) }
	};
	return MakeMesh(vertices, a, 3, numVertices, indices, numIndices, parts, numParts);
}

void
DestroyMesh(Mesh *m)
{
	if (gWaiting.any && gWaiting.mesh == m)
		DrawWaitingMesh();
	if (m)
		gl3::destroyInstanceData(m);
}

static gl3::Shader *
MakeShader(const char *defines, const char *vertex, const char *fragment)
{
#ifdef __aarch64__
	const char *fine = ""; // handhelds: not measured there
#else
	const char *fine = "#define FINE\n"; // see gSimpleFragmentSource
#endif
	const char *vs[] = { gl3::shaderDecl, fine, defines, vertex, nil },
			   *fs[] = { gl3::shaderDecl, fine, defines, fragment, nil };
	gl3::Shader *s = gl3::Shader::create(vs, fs);
	if (s == nil)
		fprintf(stderr, "gfx: a shader cannot be made: %s\n", defines);
	return s;
}

enum {
	STAGE_WATER = 0x20,
	STAGE_PLAIN = 0x40,
	STAGE_WORLD = 0x80
}; // vertices are WaterVertex, PlainVertex, WorldVertex
static const char *
SimpleDefines(int how)
{
	static char text[80];
	snprintf(text, sizeof(text), "%s%s%s%s", how & SIMPLE_TEXTURED ? "#define TEXTURED\n" : "",
		how & SIMPLE_TEST ? "#define TEST\n" : "", how & SIMPLE_DIRECT ? "#define DIRECT\n" : "",
		how & SIMPLE_SHINE ? "#define SHINE\n" : "");
	return text;
}

static gl3::Shader *
GetSimpleScreenShader(int how)
{
	if (gSimpleScreenShaders[how] == nil) {
		char defines[200] = "#define SIMPLE\n#define SCREEN\n";
		strcat(defines, SimpleDefines(how));
		gSimpleScreenShaders[how] = MakeShader(defines, gScreenVertexSource, gSimpleFragmentSource);
	}
	return gSimpleScreenShaders[how];
}

static gl3::Shader *
GetFlatShader()
{
	if (gFlatShader == nil)
		gFlatShader =
			MakeShader("#define SIMPLE\n#define SCREEN\n#define FLAT\n", gScreenVertexSource, gFlatFragmentSource);
	return gFlatShader;
}

static bool gMakingShaders;
static const char *
GetShaderList()
{
	static char name[512];
	snprintf(name, sizeof(name), "%s/shaders.txt", gl3::vkCacheDir());
	return name;
}

static gl3::Shader *
GetMeshShader(Word stages, int how = -1) // how: SimplePass
{
	stages &= 255;
	gl3::Shader *&shader = how < 0 ? gMeshShaders[stages] : gSimpleMeshShaders[stages][how];
	if (shader == nil) {
		char defines[300] = "";
		if (how >= 0) {
			strcat(defines, "#define SIMPLE\n");
			strcat(defines, SimpleDefines(how));
		}
		if (stages & STAGE_COLOUR)
			strcat(defines, "#define COLOUR\n");
		if (stages & STAGE_LIGHTS)
			strcat(defines, "#define LIGHTS\n");
		if (stages & STAGE_REFLECTION)
			strcat(defines, "#define REFLECTION\n");
		if (stages & STAGE_FADE)
			strcat(defines, "#define FADE\n");
		if (stages & STAGE_SKIN)
			strcat(defines, "#define SKIN\n");
		if (stages & STAGE_WATER)
			strcat(defines, "#define WATER\n");
		if (stages & (STAGE_PLAIN | STAGE_WORLD))
			strcat(defines, "#define PLAIN\n");
		if (stages & STAGE_WORLD)
			strcat(defines, "#define WORLD\n");
		shader = MakeShader(defines, gMeshVertexSource, how < 0 ? gFragmentSource : gSimpleFragmentSource);
		if (!gMakingShaders)
			if (FILE *f = fopen(GetShaderList(), "a")) {
				fprintf(f, "%u %d\n", stages, how);
				fclose(f);
			}
	}
	return shader;
}

static void
MakeUsedShaders() // a slow computer needs a second for a new one: those of the runs before are made at the start, with
				  // their pipelines
{
	gMakingShaders = true;
	for (int how = 0; how < NUM_SIMPLE; how++)
		GetSimpleScreenShader(how);
	GetFlatShader();
	if (getenv(GAME_ENV "NOPIPELINES") == nil) // see pc/record_pipelines.sh
		for (auto &s : pipeShaders)
			GetMeshShader(s[0], s[1]);
	if (FILE *f = fopen(GetShaderList(), "r")) {
		unsigned stages;
		int how;
		for (int n = 0; n < 72 && fscanf(f, "%u %d", &stages, &how) == 2; n++)
			if (stages < 256 && how >= -1 && how < NUM_SIMPLE_MESH)
				GetMeshShader(stages, how);
		fclose(f);
	}
	gMakingShaders = false;
}

static bool
IsPlain(const Mesh *mesh)
{
	return mesh->numAttribs == 4 && mesh->attribDesc[1].type == gl3::ATTRIBTYPE_FLOAT;
}

// The reflection for a part that is drawn anyway, on the second texture. False: it is not one of the usual cases
static bool
SetShine(const State &state, const Constants &c)
{
	Prepared p;
	float s[4][4];
	if (!Prepare(state, true, c.nearZ, c.farZ, &p) || p.numPasses != 1 || p.destAlpha)
		return false;
	const int how = SimplePass(state, p, 0, s);
	if (how < 0 || (how & (SIMPLE_TEXTURED | SIMPLE_TEST)) != SIMPLE_TEXTURED)
		return false;
	const float shine[3][4] = { { gSimplePlace[0], gSimplePlace[1], gSimplePlace[2], gSimplePlace[3] },
		{ s[0][0], s[1][2], (float)(p.pixel[0][0] == 1.0f), 0.0f }, { s[1][0], s[1][1], 0.0f, 0.0f } };
	gl3::setUniform(u_shine, shine);
	static rw::Texture *texture = rw::Texture::create(nil);
	texture->raster = p.raster;
	texture->setFilter(p.linear ? rw::Texture::LINEARMIPLINEAR : rw::Texture::NEAREST);
	texture->setAddressU(p.pixel[1][2] == 0.0f ? rw::Texture::WRAP : rw::Texture::CLAMP);
	texture->setAddressV(p.pixel[1][3] == 0.0f ? rw::Texture::WRAP : rw::Texture::CLAMP);
	gl3::setTexture(1, texture);
	texture->raster = nil;
	return true;
}

static bool
DrawMeshNow(const State &state, Word stages, const Constants &c, Mesh *mesh, gl3::InstanceData *inst,
	const State *shine = nil) // false: nothing was drawn
{
	WriteAlpha(state);
	Prepared p;
	if (shine && !SetShine(*shine, c))
		return false;
	if (mesh->numAttribs < 6)
		stages &= ~STAGE_SKIN;
	if (mesh->numAttribs == 3)
		stages = stages & ~(STAGE_COLOUR | STAGE_LIGHTS) | STAGE_WATER;
	if (IsPlain(mesh))
		stages |= STAGE_PLAIN;
	if (!Prepare(state, true, c.nearZ, c.farZ, &p))
		return false;
	if (shine && (p.numPasses != 1 || p.destAlpha))
		return false;
	float v[28][4];
	memset(v, 0, sizeof(v));
	memcpy(v[0], c.toScreen, 64);
	memcpy(v[4], c.positionScale, 16);
	memcpy(v[5], c.positionOffset, 16);
	memcpy(v[6], c.uv, 48);
	v[9][0] = c.fogScale;
	v[9][1] = c.fogOffset;
	v[9][2] = c.nearZ;
	v[9][3] = p.pixel[0][2] != 0.0f && p.pixel[0][0] == 1.0f;
	float nearFog = c.nearZ * c.fogScale + c.fogOffset;
	p.pixel[9][2] = nearFog < 0.0f ? 0.0f : nearFog > 255.0f ? 255.0f : nearFog;
	memcpy(v[10], c.colour, 16);
	memcpy(v[11], c.ambient, 16);
	memcpy(v[12], c.diffuse, 16);
	memcpy(v[13], c.maximum, 16);
	memcpy(v[14], c.lightDirs, 48);
	memcpy(v[17], c.lightColours, 64);
	memcpy(v[21], c.lightAmbient, 16);
	memcpy(v[22], c.lightMaximum, 16);
	memcpy(v[23], c.reflection, 48);
	memcpy(v[26], c.fadeColour, 16);
	memcpy(v[27], c.fade, 16);
	gl3::setUniform(u_vertex, v);
	if (stages & STAGE_SKIN) {
		static float bones[MAX_BONES][16];
		Word n = c.numBones < (Word)MAX_BONES ? c.numBones : (Word)MAX_BONES;
		memcpy(bones, c.bones, n * 64);
		gl3::setUniform(u_bones, bones);
	}
	gl3::setupVertexInput(mesh);
	for (int i = 0; i < p.numPasses; i++) {
		SetPass(&p, i);
		int how = SimplePass(state, p, i);
		gCounters.complete += how < 0;
		if (shine) {
			if ((how & ~SIMPLE_TEXTURED) != SIMPLE_DIRECT)
				return false;
			how |= SIMPLE_SHINE;
		}
		if (how < 0)
			gl3::setUniform(u_pixel, p.pixel);
		gl3::Shader *shader = GetMeshShader(shine ? stages | STAGE_REFLECTION : stages, how);
		if (shader == nil)
			return false;
		ListDraw("mesh", state, mesh, stages, how, inst->numIndex, i);
		shader->use();
		gl3::drawInst_simple(mesh, inst);
	}
	return true;
}

static void
DrawWaiting()
{
	if (gHold)
		return;
	if (gEffect.shrunk)
		DrawEffect();
	if (gLayers.any)
		DrawLayers(gLayerPrimitive);
	if (gJoined.any)
		DrawJoined();
	DrawWaitingMesh();
	if (gSky.size())
		DrawSky();
}

static void
DrawWaitingMesh() // only this, the sky waits on
{
	if (!gWaiting.any)
		return;
	gWaiting.any = false;
	const bool before = gHold;
	gHold = true;
	if (!gWaiting.shines)
		DrawMeshNow(gWaiting.state, gWaiting.stages, gWaiting.constants, gWaiting.mesh, &gWaiting.inst);
	else if (!DrawMeshNow(gWaiting.state, gWaiting.stages, gWaiting.constants, gWaiting.mesh, &gWaiting.inst,
				 &gWaiting.shine)) { // one after the other, as the game says
		DrawMeshNow(gWaiting.state, gWaiting.stages, gWaiting.constants, gWaiting.mesh, &gWaiting.inst);
		DrawMeshNow(
			gWaiting.shine, gWaiting.stages | STAGE_REFLECTION, gWaiting.constants, gWaiting.mesh, &gWaiting.inst);
	}
	gHold = before;
}

// The game draws everything mixed with what is there, also what covers it completely, and tests every alpha. A card
// that knows that nothing shines through leaves out the pixels behind; so where the smallest alpha of the texture and
// the vertices is enough, mixing and test are switched off. Same picture
static void
FindOpaque(State *st, Word stages, const Constants &c, const Mesh *mesh, const gl3::InstanceData *inst)
{
	if (stages & STAGE_FADE)
		return;
	float least = c.colour[3];
	if (stages & STAGE_COLOUR && mesh->numAttribs != 3) {
		if (c.ambient[3] < 0.0f)
			return;
		least = inst->vertexAlpha * c.ambient[3] + c.diffuse[3];
		if (least > c.maximum[3])
			least = c.maximum[3];
	}
	least = floorf(least);
	if (st->prim & 0x10 && BITS(st->tex0, 34, 1)) {
		if (st->texture == nil)
			return;
		least = floorf(least * GetTextureInfo(st->texture)->minAlpha / 128.0f);
	}
	const Word how = BITS(st->test, 1, 3);
	if (BITS(st->test, 0, 1) &&
		((how == 5 && least >= BITS(st->test, 4, 8)) || (how == 6 && least > BITS(st->test, 4, 8))))
		st->test &= ~0x300Full; // all of them pass
	const Word mix = (Word)st->alpha & 0xFF, fix = BITS(st->alpha, 32, 8);
	if ((mix == 0x44 && least >= 128.0f) || (mix == 0x64 && (fix == 0x7F || fix == 0x80)))
		st->prim &= ~0x40;
}

static bool
IsSameConstants(const Constants &a, const Constants &b, const Mesh *mesh)
{
	return memcmp(&a, &b, offsetof(Constants, uv)) == 0 && (IsPlain(mesh) || memcmp(a.uv, b.uv, sizeof(a.uv)) == 0) &&
		memcmp(&a.fogScale, &b.fogScale, offsetof(Constants, bones) - offsetof(Constants, fogScale)) == 0;
}

static bool
IsDepthSolid(const State &st) // covers what is behind it: neither mixed, nor without depth
{
	return !(st.prim & 0x40) && (st.frame >> 32 & 0xFFFFFF) == 0 && !BITS(st.zbuf, 32, 1) && BITS(st.test, 16, 1) &&
		BITS(st.test, 17, 2) == 2 && (!BITS(st.test, 14, 1) || st.target->sameVersion == st.target->alphaVersion) &&
		(!BITS(st.test, 0, 1) || BITS(st.test, 1, 3) == 1 || BITS(st.test, 12, 2) == 0);
}

Range
GetRange(State *state, Word stages, const Constants &c, Mesh *mesh, Word part)
{
	const gl3::InstanceData *inst = &mesh->inst[part];
	if (inst->numIndex)
		FindOpaque(state, stages, c, mesh, inst);
	Range r = { (Word)(inst->offset / sizeof(Half)), (Word)inst->numIndex, (Word)inst->minVert, IsDepthSolid(*state),
		!(stages & STAGE_COLOUR) || inst->vertexAlpha * c.ambient[3] + c.diffuse[3] >= 128.0f, inst->program != 0 };
	const Box &box = Boxes(mesh)[part];
	memcpy(r.low, box.low, sizeof(r.low));
	memcpy(r.high, box.high, sizeof(r.high));
	return r;
}

static bool
JoinIndices(Range *r, const Range &next)
{
	if (r->layer != next.layer)
		return false;
	if (r->solid && next.solid && r->group &&
		r->group == next.group) { // what lies between them is not seen, or drawn as well
		const Word end = r->firstIndex + r->numIndices, nextEnd = next.firstIndex + next.numIndices;
		if (next.firstIndex < r->firstIndex)
			r->firstIndex = next.firstIndex;
		r->numIndices = (nextEnd > end ? nextEnd : end) - r->firstIndex;
		return true;
	}
	if (r->firstIndex + r->numIndices != next.firstIndex)
		return false;
	r->numIndices += next.numIndices;
	if (r->group != next.group)
		r->group = 0;
	r->solid = r->solid && next.solid;
	r->full = r->full && next.full;
	return true;
}

bool
JoinRange(Range *r, const Range &next)
{
	const Range old = *r;
	if (!JoinIndices(r, next))
		return false;
	for (int i = 0; i < 3; i++) {
		r->low[i] = old.low[i] < next.low[i] ? old.low[i] : next.low[i];
		r->high[i] = old.high[i] > next.high[i] ? old.high[i] : next.high[i];
	}
	return true;
}

// ----- the city: most of the draws of a picture, all of the same kind
struct Look {
	State state;
	Raster *raster;
	uint32 wrapU, wrapV, source, dest;
	bool full, solid, writeAlpha, blend, replaceAlpha, zTest;
	float place[4];
	int numPasses;
	struct {
		gl3::Shader *shader, *world;
		bool depth;
		float simple[4][4];
	} passes[2];
	Word serial; // 0: its texture is gone
	Long key;
};
static std::vector<Look> gLooks;
static std::unordered_multimap<Long, int> gLookNumbers;

static std::vector<int> gFreeLooks;
static Word gLookSerial, gLooksVersion;
Word
LooksVersion()
{
	return gLooksVersion;
}
static Mesh *gIndexBuffers[5]; // of the joined city: the card may still draw with those of the ticks before
static int gIndexBuffer;

struct Base {
	State state;
	float alphas[4];
	Word stages;
};
static std::vector<Base> gBases;
static int gLastBase;

static void
ForgetLooks(const Texture *texture)
{
	if (texture == nil) {
		for (size_t i = 0; i < gLooks.size(); i++)
			if (gLooks[i].serial)
				gFreeLooks.push_back(i);
		for (Look &l : gLooks)
			l.serial = 0;
		gLookNumbers.clear();
		gBases.clear();
		gLastBase = 0;
		gLooksVersion++;
		return;
	}
	for (size_t i = 0; i < gLooks.size(); i++) {
		Look &l = gLooks[i];
		if (l.serial == 0 || l.state.texture != texture)
			continue;
		auto range = gLookNumbers.equal_range(l.key);
		for (auto it = range.first; it != range.second; ++it)
			if (it->second == (int)i) {
				gLookNumbers.erase(it);
				break;
			}
		l.serial = 0;
		gLooksVersion++;
		gFreeLooks.push_back(i);
	}
}

void
StartLooks()
{
	gLastLook = -1;
	if (gLooks.size() - gFreeLooks.size() > 4096 || gBases.size() > 64)
		ForgetLooks(nil);
}

int
FindBase(const State &st, Word stages, const Constants &c)
{
	// from 4 on the card finds the level, the bias of the texture does not count
	if (stages & ~(Word)STAGE_COLOUR || st.textureSurface || BITS(st.tex1, 6, 3) < 4)
		return -1;
	Base b;
	memset((void *)&b, 0, sizeof(b));
	b.state = st;
	b.state.texture = nil;
	b.state.tex0 &= ~0x7FFFFFFFFull;
	b.state.clamp = 0;
	b.state.tex1 &= 0x1E0;
	b.state.fogColour = 0;
	b.alphas[0] = c.colour[3];
	b.alphas[1] = c.ambient[3];
	b.alphas[2] = c.diffuse[3];
	b.alphas[3] = c.maximum[3]; // see FindOpaque
	b.stages = stages;
	auto same = [&](const Base &o) {
		return o.stages == b.stages && memcmp(o.alphas, b.alphas, sizeof(b.alphas)) == 0 &&
			IsSameState(o.state, b.state);
	};
	if (gLastBase < (int)gBases.size() && same(gBases[gLastBase]))
		return gLastBase;
	for (size_t i = 0; i < gBases.size(); i++)
		if (same(gBases[i]))
			return gLastBase = i;
	gBases.push_back(b);
	return gLastBase = gBases.size() - 1;
}

bool
FindPart(Mesh *mesh, Word part, int base, Texture *texture, int *look, Range *r)
{
	const Box &box = Boxes(mesh)[part];
	for (int i = 0; i < 2; i++) {
		const auto &k = box.kept[i];
		if (k.serial == 0 || k.base != base || k.texture != texture || gLooks[k.look].serial != k.serial)
			continue;
		const gl3::InstanceData *inst = &mesh->inst[part];
		r->firstIndex = inst->offset / sizeof(Half);
		r->numIndices = inst->numIndex;
		r->group = inst->minVert;
		r->solid = k.solid;
		r->full = k.full;
		r->layer = inst->program != 0;
		memcpy(r->low, box.low, sizeof(r->low));
		memcpy(r->high, box.high, sizeof(r->high));
		*look = k.look;
		return true;
	}
	return false;
}

void
KeepPart(Mesh *mesh, Word part, int base, Texture *texture, int look, const Range &r)
{
	Box &box = Boxes(mesh)[part];
	box.kept[1] = box.kept[0];
	auto &k = box.kept[0];
	k.base = base;
	k.look = look;
	k.serial = gLooks[look].serial;
	k.texture = texture;
	k.solid = r.solid;
	k.full = r.full;
}

int
MakeLook(const State &given, Word stages, const Constants &c, const Mesh *mesh, bool full)
{
	State st = given;
	st.fogColour = 0; // comes with the constants
	if (!IsPlain(mesh) || stages & ~(Word)STAGE_COLOUR)
		return -1;
	Long key = st.test;
	const Long parts[] = { st.alpha, st.zbuf, st.frame, st.clamp, st.tex0, st.scissor, st.fogColour, st.prim,
		(Long)(size_t)st.texture, (Long)(size_t)st.target, stages | (Word)full << 8 };
	for (Long l : parts)
		key = (key ^ l) * 0x9E3779B97F4A7C15ull, key ^= key >> 29;
	auto range = gLookNumbers.equal_range(key);
	for (auto it = range.first; it != range.second; ++it)
		if (gLooks[it->second].full == full && IsSameState(gLooks[it->second].state, st))
			return it->second;
	Prepared p;
	if (!Prepare(st, true, c.nearZ, c.farZ, &p, false, true) || p.before || p.numPasses > 2 || (p.raster && !p.linear))
		return -1;
	Look l;
	memset((void *)&l, 0, sizeof(l));
	l.state = st;
	l.raster = p.raster;
	l.wrapU = p.wrapU;
	l.wrapV = p.wrapV;
	l.source = p.source;
	l.dest = p.dest;
	l.full = full;
	l.solid = IsDepthSolid(st);
	l.writeAlpha = st.frame >> 56 != 0xFF;
	l.blend = p.blend;
	l.replaceAlpha = p.replaceAlpha;
	l.zTest = p.zTest;
	memcpy(l.place, p.place, sizeof(l.place));
	l.numPasses = p.numPasses;
	for (int i = 0; i < p.numPasses; i++) {
		p.pixel[5][2] = p.passes[i].test;
		p.pixel[5][3] = p.passes[i].split;
		const int how = SimplePass(st, p, i, l.passes[i].simple);
		if (how < 0 || !p.passes[i].colour)
			return -1;
		l.passes[i].depth = p.passes[i].depth;
		if ((l.passes[i].shader = GetMeshShader(stages | STAGE_PLAIN, how)) == nil ||
			(l.passes[i].world = GetMeshShader(stages | STAGE_WORLD, how)) == nil)
			return -1;
	}
	// Leaves, fences: the game draws them twice, the solid pixels with depth and the edges without. If the texture has
	// hardly anything but solid and empty pixels they are drawn once: from half of the alpha on solid (mixed edges with
	// depth would show the sky around the leaves). Glass stays as it is. With multisampling all of
	// them are drawn twice: hard edges would flicker. SOFTEDGES 1: always twice, as the game
	static const bool softEdges = getenv(GAME_ENV "SOFTEDGES") && atoi(getenv(GAME_ENV "SOFTEDGES"));
	if (!softEdges && st.target->samples == 1 && l.numPasses == 2 && full && st.texture &&
		GetTextureInfo(st.texture)->soft <= 25 && ((Word)st.alpha & 0xFF) == 0x44 && l.passes[0].depth &&
		!l.passes[1].depth && p.passes[0].test == 1.0f && p.passes[1].test == 2.0f) {
		l.numPasses = 1;
		l.passes[0].simple[1][3] = 63.75f / 128.0f;
		l.blend = false;
	}
	l.key = key;
	l.serial = ++gLookSerial;
	int number = gLooks.size();
	if (gFreeLooks.empty())
		gLooks.push_back(l);
	else {
		number = gFreeLooks.back();
		gFreeLooks.pop_back();
		gLooks[number] = l;
	}
	gLookNumbers.insert({ key, number });
	return number;
}

void
GetLookConstants(float (*v)[4], const State &st,
	const Constants &c) // rows 4 to 13 of u_vertex, as in DrawMeshNow; without the texture matrix
{
	memset(v, 0, CITY_ROWS * 16);
	for (int i = 0; i < 3; i++)
		v[LOOK_ROWS][i] = (float)BITS(st.fogColour, i * 8, 8) / 255.0f;
	memcpy(v[0], c.positionScale, 16);
	memcpy(v[1], c.positionOffset, 16);
	v[5][0] = c.fogScale;
	v[5][1] = c.fogOffset;
	v[5][2] = c.nearZ;
	memcpy(v[6], c.colour, 16);
	memcpy(v[7], c.ambient, 16);
	memcpy(v[8], c.diffuse, 16);
	memcpy(v[9], c.maximum, 16);
}

static void
DrawLook(
	int number, const float *toScreen, const float (*rows)[4], Mesh *mesh, Word firstIndex, Word numIndices, bool page)
{
	static bool lastPage;
	static float vertex[28][4];
	static const float *lastToScreen, (*lastRows)[4];
	static float one[4] = { 1.0f, 1.0f, 0.0f, 0.0f };
	Look &l = gLooks[number];
	gFresh = nil;
	if (gLayers.any || gEffect.shrunk || gJoined.any ||
		(gSky.size() && !(l.solid && l.state.target == gSky[0].state.target)))
		DrawWaiting();
	DrawWaitingMesh();
	if (l.writeAlpha)
		l.state.target->alphaVersion++;
	if (gTarget != l.state.target || gStale == l.state.target) {
		const bool before = gHold;
		gHold = true;
		SetTarget(l.state.target);
		gHold = before;
		gLastLook = -1;
	}
	if (gLastLook != number) {
		const Look *last = gLastLook < 0 ? nil : &gLooks[gLastLook];
		SetRenderStatePtr(TEXTURERASTER, l.raster);
		if (l.raster) {
			SetModelFilter(l.state);
			SetRenderState(rw::TEXTUREADDRESSU, l.wrapU);
			SetRenderState(rw::TEXTUREADDRESSV, l.wrapV);
		}
		SetBlend(l.blend, l.source, l.dest);
		if (last == nil || last->zTest != l.zTest)
			SetRenderState(ZTESTENABLE, l.zTest);
		if (last == nil || last->replaceAlpha != l.replaceAlpha)
			gl3::setAlphaReplace(l.replaceAlpha);
		if (last == nil) {
			SetRenderState(CULLMODE, CULLNONE);
			SetRenderState(STENCILENABLE, 0);
			gl3::setUniform(u_target, l.place);
			gl3::setUniform(u_place, one);
		}
	}
	const bool newRows = gLastLook < 0 || rows != lastRows || page != lastPage;
	lastPage = page;
	if (newRows || toScreen != lastToScreen) {
		memcpy(vertex[0], toScreen, 64);
		memcpy(vertex[4], rows, LOOK_ROWS * 16);
		gl3::setUniform(u_vertex, vertex);
		lastToScreen = toScreen;
		lastRows = rows;
	}
	gl3::InstanceData inst;
	inst.offset = firstIndex * sizeof(Half);
	inst.numIndex = numIndices;
	if (!page)
		gl3::setupVertexInput(mesh);
	for (int i = 0; i < l.numPasses; i++) {
		if (gLastLook != number || l.numPasses > 1 || newRows) {
			memcpy(l.passes[i].simple[3], rows[LOOK_ROWS], 12); // the last one belongs to the pass
			SetRenderState(ZWRITEENABLE, l.passes[i].depth);
			gl3::setUniform(u_simple, l.passes[i].simple);
			(page ? l.passes[i].world : l.passes[i].shader)->use();
		}
		ListDraw(l.solid ? "city" : "city-mixed", l.state, mesh, 1, 1, numIndices, i);
		if (page)
			gl3::drawInstIndexedBy(mesh, gIndexBuffers[gIndexBuffer], firstIndex, numIndices);
		else
			gl3::drawInst_simple(mesh, &inst);
		gCounters.draws++;
	}
	gLastLook = number;
}

void
DrawLook(int look, const float *toScreen, const float (*rows)[4], Mesh *mesh, const Range &r)
{
	DrawLook(look, toScreen, rows, mesh, r.firstIndex, r.numIndices, false);
}
void
DrawLookOfPage(int look, const float *toScreen, const float (*rows)[4], Mesh *page, Word first, Word num)
{
	DrawLook(look, toScreen, rows, page, first, num, true);
}

Mesh *
CreateWorldPage(Word numVertices)
{
	const int32 stride = sizeof(WorldVertex);
	gl3::AttribDesc a[3] = { { 0, gl3::ATTRIBTYPE_FLOAT, 0, 3, stride, offsetof(WorldVertex, position) },
		{ 1, gl3::ATTRIBTYPE_FLOAT, 0, 2, stride, offsetof(WorldVertex, uv) },
		{ 2, gl3::ATTRIBTYPE_UBYTE, 0, 4, stride, offsetof(WorldVertex, colour) } };
	return gl3::createInstanceData(PRIMTYPETRILIST, a, 3, nil, numVertices, nil, 0);
}
void
SetWorldVertices(Mesh *page, Word first, const WorldVertex *vertices, Word num)
{
	gl3::updateInstanceVertices(page, first * sizeof(WorldVertex), num * sizeof(WorldVertex), vertices);
}

void
SetWorldIndices(const Half *indices, Word num)
{
	gIndexBuffer = (gIndexBuffer + 1) % 5;
	Mesh *&m = gIndexBuffers[gIndexBuffer];
	if (m && m->totalNumIndex < num) {
		gl3::destroyInstanceData(m);
		m = nil;
	}
	if (m == nil) {
		gl3::AttribDesc a = { 0, gl3::ATTRIBTYPE_FLOAT, 0, 3, 12, 0 };
		m = gl3::createInstanceData(PRIMTYPETRILIST, &a, 1, nil, 1, nil, (num + num / 4 + 0x7FFF) & ~0x7FFFu);
	}
	gl3::updateInstanceIndices(m, 0, num * sizeof(Half), indices);
}

// The game draws a part that reflects twice, the second time with what the car reflects added. Is that the second one
// of the part that waits? Not for glass: the alpha that stays in the picture is the one of the reflection. Where two
// faces lie at the same depth the reflection is added once, as in reVC
static bool
IsShineOfWaiting(const State &state, Word stages, const Constants &c, const Mesh *mesh, const gl3::InstanceData *inst)
{
	const State &base = gWaiting.state;
	const Long both = 1ull << 14 | 1; // tests of alpha
	return gWaiting.any && !gWaiting.shines && gWaiting.mesh == mesh &&
		!(gWaiting.stages & (STAGE_REFLECTION | STAGE_FADE)) && stages == (gWaiting.stages | STAGE_REFLECTION) &&
		gWaiting.inst.offset == inst->offset && gWaiting.inst.numIndex == inst->numIndex && state.prim & 0x40 &&
		(state.alpha & 0xFF) == 0x68 && (BITS(state.zbuf, 32, 1) || !BITS(base.zbuf, 32, 1)) &&
		!((state.test | base.test) & both) && BITS(state.test, 16, 3) == BITS(base.test, 16, 3) &&
		!(base.prim & 0x40) && state.frame == base.frame && state.target == base.target &&
		state.scissor == base.scissor && state.fogColour == base.fogColour &&
		IsSameConstants(gWaiting.constants, c, mesh);
}

void
DrawMesh(const State &given, Word stages, const Constants &c, Mesh *mesh, Word part)
{
	gl3::InstanceData *inst = &mesh->inst[part];
	if (inst->numIndex == 0)
		return;
	State state = given;
	FindOpaque(&state, stages, c, mesh, inst);
	gFresh = nil;
	if (IsShineOfWaiting(state, stages, c, mesh, inst)) {
		gWaiting.shines = true;
		gWaiting.shine = state;
		return;
	}
	if (gLayers.any || gEffect.shrunk || gJoined.any || (gSky.size() && !IsSolid(state)))
		DrawWaiting();
	if (stages & STAGE_SKIN) { // the bones belong to the caller
		DrawWaiting();
		DrawMeshNow(state, stages, c, mesh, inst);
		return;
	}
	if (gWaiting.any && !gWaiting.shines && gWaiting.mesh == mesh && gWaiting.stages == stages &&
		gWaiting.inst.offset + gWaiting.inst.numIndex * sizeof(Half) == inst->offset &&
		IsSameState(gWaiting.state, state) && IsSameConstants(gWaiting.constants, c, mesh)) {
		gWaiting.inst.numIndex += inst->numIndex;
		return;
	}
	DrawWaitingMesh();
	gWaiting.any = true;
	gWaiting.shines = false;
	gWaiting.state = state;
	gWaiting.stages = stages;
	gWaiting.constants = c;
	gWaiting.mesh = mesh;
	gWaiting.inst = *inst;
}

// ----- device
float
PipelineTime()
{
	return gl3::pipelineTime;
}
bool
HasOwnMemory()
{
	return gl3::hasOwnMemory != 0;
}

static bool gWholeScreen; // handhelds: no desktop, the program has the screen for itself, and only in a size that the
						  // screen knows

bool
Init(const InitParams &given)
{
	EngineOpenParams open;
	InitParams params = given;
	if (SDL_InitSubSystem(SDL_INIT_VIDEO) == 0) {
		const char *driver = SDL_GetCurrentVideoDriver();
		SDL_DisplayMode mode;
		gWholeScreen = driver && strcmp(driver, "KMSDRM") == 0;
		if (gWholeScreen && SDL_GetCurrentDisplayMode(0, &mode) == 0 && mode.w > 0 && mode.h > 0) {
			params.width = mode.w;
			params.height = mode.h;
		}
	}
#ifdef _WIN32
	if (getenv("RW_VK_ASTC") == nil)
		_putenv("RW_VK_ASTC=0");
#else
	setenv("RW_VK_ASTC", "0", 0); // textures stay exact
#endif
	memset(&open, 0, sizeof(open));
	open.window = &gWindow;
	open.width = params.width;
	open.height = params.height;
	open.windowtitle = params.title;
	if (!Engine::init())
		return false;
	gTextureInfoOffset = Raster::registerPlugin(sizeof(TextureInfo), 0x4C4353, nil, nil, nil);
	if (params.registerPlugins)
		params.registerPlugins();
	if (getenv(GAME_ENV "NOPIPELINES") == nil)
		gl3::setPipelineList(pipeDefaults, sizeof(pipeDefaults) / sizeof(pipeDefaults[0]));
	if (!Engine::open(&open) || !Engine::start()) {
		fprintf(stderr, "gfx: %s\n", SDL_GetError());
		return false;
	}
	gWindowCamera = CreateCamera(Raster::create(params.width, params.height, 0, Raster::CAMERA),
		Raster::create(params.width, params.height, 0, Raster::ZBUFFER));
	u_pixel = gl3::registerUniform("u_pixel", gl3::UNIFORM_VEC4, 12);
	u_target = gl3::registerUniform("u_target", gl3::UNIFORM_VEC4, 1);
	u_vertex = gl3::registerUniform("u_vertex", gl3::UNIFORM_VEC4, 28);
	u_bones = gl3::registerUniform("u_bones", gl3::UNIFORM_MAT4, MAX_BONES);
	u_copy = gl3::registerUniform("u_copy", gl3::UNIFORM_VEC4, 1);
	u_simple = gl3::registerUniform("u_simple", gl3::UNIFORM_VEC4, 4);
	u_place = gl3::registerUniform("u_place", gl3::UNIFORM_VEC4, 1);
	u_shine = gl3::registerUniform("u_shine", gl3::UNIFORM_VEC4, 3);
	gScreenShader = MakeShader("", gScreenVertexSource, gFragmentSource);
	gExactShader = MakeShader("#define EXACT\n", gScreenVertexSource, gFragmentSource);
	gCopyShader = MakeShader("", gCopyVertexSource, gCopyFragmentSource);
	gl3::setPS2Effects(params.effects);
	if (!gl3::openPS2Effects())
		return false;
	MakeUsedShaders();
	return gScreenShader && gExactShader && gCopyShader;
}

void
SetEffects(Word effects)
{
	gl3::setPS2Effects(effects);
}
bool
HasEffect(Effect which)
{
	return (gl3::getPS2Effects() & which) != 0;
}

void
Shutdown()
{
	if (getenv(GAME_ENV "RATE"))
		fprintf(stderr, "pipelines: %.1f ms while drawing\n",
			gl3::pipelineTime); // what pipelines.inc and the cache did not prevent
	DrawWaiting();
	SetTarget(nil);
	for (int i = 0; i < 256; i++)
		if (gMeshShaders[i]) {
			gMeshShaders[i]->destroy();
			gMeshShaders[i] = nil;
		}
	for (int i = 0; i < 256 * NUM_SIMPLE_MESH; i++)
		if (gSimpleMeshShaders[i / NUM_SIMPLE_MESH][i % NUM_SIMPLE_MESH])
			gSimpleMeshShaders[i / NUM_SIMPLE_MESH][i % NUM_SIMPLE_MESH]->destroy();
	for (int i = 0; i < NUM_SIMPLE; i++)
		if (gSimpleScreenShaders[i])
			gSimpleScreenShaders[i]->destroy();
	gScreenShader->destroy();
	gCopyShader->destroy();
	gl3::closePS2Effects();
	if (gFlatShader)
		gFlatShader->destroy();
	if (gBeforeName)
		gBeforeName->raster =
			nil; // the engine destroys the textures, and with them their rasters, which are gone or have another owner
	DestroyCamera(gWindowCamera);
	Engine::stop();
	Engine::close();
	Engine::term();
}

sWork gWork;
sWorkTime::sWorkTime(Long &s) : sum(s), start(WindowClock()) {}
sWorkTime::~sWorkTime() { sum += WindowClock() - start; }

static Output gOutput;
static bool gOutputByLibrw;

void
SetOutput(const Output &o)
{
	static gl3::PS2Options plain;
	static bool first = true;
	if (memcmp(&o, &gOutput, sizeof(o)) == 0)
		return;
	if (first)
		gl3::getPS2Options(&plain);
	first = false;
	gOutput = o;
	gOutputByLibrw = o.softening || o.colours16;
	gl3::PS2Options options = plain;
	if (gOutputByLibrw) {
		options.enabled = 1;
		options.width = o.width;
		options.height = o.height;
		options.flicker = o.softening;
		options.dither16 = o.colours16;
		options.nearest = o.sharp;
		options.columns = o.columns;
		options.lines = o.lines;
		options.aspect = o.shownWidth && o.shownHeight ? (float)o.shownWidth / o.shownHeight : 0.0f;
	}
	gl3::setPS2OutputOnly(1); // the shaders here do the sums of the GS
	gl3::setPS2Options(&options);
}

float
GetScreenRate()
{
	SDL_DisplayMode mode;
	int display = gWindow ? SDL_GetWindowDisplayIndex(gWindow) : -1;
	return display >= 0 && SDL_GetCurrentDisplayMode(display, &mode) == 0 ? mode.refresh_rate : 0;
}

void
EndFrame(Surface *picture, bool vsync)
{
	sWorkTime time(gWork.show);
	DrawWaiting();
	SetTarget(nil);
	float x = 1.0f, y = 1.0f;
	if (picture && gOutput.shownWidth && gOutput.shownHeight && !gOutputByLibrw) {
		Word w, h;
		GetWindowSize(&w, &h);
		if (w && h) {
			x = (float)gOutput.shownWidth / w;
			y = (float)gOutput.shownHeight / h;
			float most = x > y ? x : y; // the window may just have changed
			x /= most;
			y /= most;
		}
	}
	RGBA black = makeRGBA(0, 0, 0, 255);
	gWindowCamera->clear(&black, Camera::CLEARIMAGE | Camera::CLEARZ);
	gWindowCamera->beginUpdate();
	if (picture) {
		ResetState();
		SetRenderStatePtr(TEXTURERASTER, picture->raster);
		SetBlend(false, 0, 0);
		DrawCopy(picture->raster, 2, gOutput.sharp ? rw::Texture::NEAREST : rw::Texture::LINEAR, x, y);
	}
	gWindowCamera->endUpdate();
	gWindowCamera->showRaster(vsync ? Raster::FLIPWAITVSYNCH : 0);
	gPicture++;
}

void
GetWindowSize(Word *width, Word *height)
{
	int w = 0, h = 0;
	if (gWindow)
		SDL_GetWindowSizeInPixels(gWindow, &w, &h);
	*width = w;
	*height = h;
}

void
SetFullscreen(bool on)
{
	if (gWindow && !gWholeScreen)
		SDL_SetWindowFullscreen(gWindow, on ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}
bool
HasDesktop()
{
	return gWindow && !gWholeScreen;
}
void
GetDesktopSize(Word *width, Word *height)
{
	SDL_Rect r = {};
	const int display = gWindow ? SDL_GetWindowDisplayIndex(gWindow) : -1;
	if (display >= 0)
		SDL_GetDisplayBounds(display, &r);
	*width = r.w;
	*height = r.h;
}
void
SetWindowSize(Word width, Word height)
{
	if (!HasDesktop() || IsFullscreen())
		return;
	const int display = SDL_GetWindowDisplayIndex(gWindow);
	SDL_RestoreWindow(gWindow);
	SDL_SetWindowSize(gWindow, width, height);
	if (display >= 0)
		SDL_SetWindowPosition(
			gWindow, SDL_WINDOWPOS_CENTERED_DISPLAY(display), SDL_WINDOWPOS_CENTERED_DISPLAY(display));
}
bool
IsFullscreen()
{
	return gWindow && (SDL_GetWindowFlags(gWindow) & SDL_WINDOW_FULLSCREEN) != 0;
}
}
