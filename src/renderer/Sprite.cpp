#include "camera.h"
#include "render.h"
#include "rgba.h"
#include "particle.h"
#include "entityext.h"

float CSprite::m_f2DNearScreenZ;
float CSprite::m_f2DFarScreenZ;
float CSprite::m_fRecipNearClipPlane;
int32 CSprite::m_bFlushSpriteBufferSwitchZTest = 0;

// The sprites share the vertex buffer of the three-dimensional drawing: four vertices and six indices for each.
#define SPRITEBUFFERSIZE 96
#define SpriteBufferVerts ((cVertex2D *)TempVertexBuffer)
static int32 nSpriteBufferIndex = 0;
static cVertex2D verts[4];

// The colour in the two functions with a whole number of pixels has no alignment, unlike RslRGBA and CRGBA. Name ours.
struct SpriteColour {
	uint8 r, g, b, a;
};

// two triangles of the quad. A function: the compiler reloads nSpriteBufferIndex after these stores.
//! MAYBE: a helper of ours, whether the original had one is not known
inline void
SetQuadIndices(uint16 *indices, uint16 first)
{
	indices[0] = first + 0;
	indices[1] = first + 1;
	indices[2] = first + 2;
	indices[3] = first + 3;
	indices[4] = first + 0;
	indices[5] = first + 2;
}

// Buffers of the commands for the GS. Names ours.
#include "display.h"
extern int32 gFans2D; // 3d71f0, DrawImmediate.cpp: the particles are being drawn

float
CalcScreenZ(float z)
{
	return RslCalcScreenZ(z) >> 4;
}

bool
CSprite::CalcScreenCoors(const CVector &in, CVector *out, float *outw, float *outh, bool farclip)
{
	float w;
	RslCameraProjectPoint(
		in.x + gCurrentViewOffs.x, in.y + gCurrentViewOffs.y, in.z + gCurrentViewOffs.z, &out->x, &out->y, &out->z, &w);
	if (out->z < CDraw::GetNearClipZ())
		return false;
	if (out->z >= CDraw::GetFarClipZ() && farclip)
		return false;
	REPLAY(ReplayProjected(&in.x, &out->x);)
	float recip = 1.0f / out->z;
	*outh = recip * SCREEN_HEIGHT;
	*outw = *outh * (SCREEN_WIDTH / SCREEN_HEIGHT) / CDraw::GetAspectRatio();
	return true;
}

float
CSprite::CalcHorizonCoors()
{
	CVector p, unused, out; //! GUESS: unused is inferred from the size of the frame
	float w;
	p.y = TheCamera.GetPosition().y + TheCamera.CamFrontYNorm * 3000.0f;
	p.x = TheCamera.GetPosition().x + TheCamera.CamFrontXNorm * 3000.0f;
	p.z = 0.0f;
	CalcScreenCoors(p, &out, &w, &w, false);
	return out.y + 7.0f;
}

void
CSprite::FlushSpriteBuffer()
{
	if (gFans2D && gDisplayList.GetFree() < 0x25800) {
		nSpriteBufferIndex = 0;
		return;
	}
	if (nSpriteBufferIndex > 0) {
		REPLAY(ReplayFlush(nSpriteBufferIndex);)
		if (m_bFlushSpriteBufferSwitchZTest) {
			RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)false);
			Draw2DIndexedPrimitive(rslPRIMTYPETRILIST, SpriteBufferVerts, nSpriteBufferIndex * 4,
				TempBufferRenderIndexList, nSpriteBufferIndex * 6);
			RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
		} else
			Draw2DIndexedPrimitive(rslPRIMTYPETRILIST, SpriteBufferVerts, nSpriteBufferIndex * 4,
				TempBufferRenderIndexList, nSpriteBufferIndex * 6);
		nSpriteBufferIndex = 0;
	}
}

void
CSprite::InitSpriteBuffer()
{
	m_f2DNearScreenZ = GetNearScreenZ();
	m_f2DFarScreenZ = 1.0f;
}

void
CSprite::InitSpriteBuffer2D()
{
	m_fRecipNearClipPlane = 1.0f / RslCameraGetNearClipPlane(Scene.camera);
	InitSpriteBuffer();
}

void
CSprite::RenderBufferedOneXLUSprite(
	float x, float y, float z, float w, float h, uint8 r, uint8 g, uint8 b, int16 intens, float recipz, uint8 a)
{
	m_bFlushSpriteBufferSwitchZTest = 0;
	float xs[4];
	float ys[4];
	float us[4];
	float vs[4];
	int32 i;

	xs[0] = x - w;
	xs[1] = x - w;
	xs[2] = x + w;
	xs[3] = x + w;

	ys[0] = y - h;
	ys[1] = y + h;
	ys[2] = y + h;
	ys[3] = y - h;

	us[0] = 0.0f;
	vs[0] = 0.0f;
	us[1] = 0.0f;
	vs[1] = 1.0f;
	us[2] = 1.0f;
	vs[2] = 1.0f;
	us[3] = 1.0f;
	vs[3] = 0.0f;

	// clip
	REPLAY(if (!gReplaying))
	for (i = 0; i < 4; i++) {
		if (xs[i] < 0.0f) {
			us[i] = xs[i] / w * -0.5f;
			xs[i] = 0.0f;
		}
		if (xs[i] > SCREEN_WIDTH) {
			us[i] = 1.0f - (xs[i] - SCREEN_WIDTH) * 0.5f / w;
			xs[i] = SCREEN_WIDTH;
		}
		if (ys[i] < 0.0f) {
			vs[i] = ys[i] / h * -0.5f;
			ys[i] = 0.0f;
		}
		if (ys[i] > SCREEN_HEIGHT) {
			float below = ys[i] - SCREEN_HEIGHT;
			vs[i] = 1.0f - below * 0.5f / h;
			ys[i] = SCREEN_HEIGHT;
		}
	}

	cVertex2D *verts = &SpriteBufferVerts[nSpriteBufferIndex * 4];
	verts[0].SetX(xs[0]);
	verts[1].SetX(xs[1]);
	verts[2].SetX(xs[2]);
	verts[3].SetX(xs[3]);
	verts[0].SetY(ys[0]);
	verts[1].SetY(ys[1]);
	verts[2].SetY(ys[2]);
	verts[3].SetY(ys[3]);
	int32 screenz = CalcScreenZ(z);
	RslRGBA colour;
	colour.r = r * intens >> 8;
	colour.g = g * intens >> 8;
	colour.b = b * intens >> 8;
	colour.a = a;
	for (i = 0; i < 4; i++) {
		verts[i].SetZ(screenz);
		verts[i].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	}
	verts[0].SetU(us[0]);
	verts[0].SetV(vs[0]);
	verts[1].SetU(us[1]);
	verts[1].SetV(vs[1]);
	verts[2].SetU(us[2]);
	verts[2].SetV(vs[2]);
	verts[3].SetU(us[3]);
	verts[3].SetV(vs[3]);
	SetQuadIndices(&TempBufferRenderIndexList[nSpriteBufferIndex * 6], nSpriteBufferIndex * 4);
	REPLAY(ReplaySprite(x, y, nSpriteBufferIndex);)
	nSpriteBufferIndex++;
	if (nSpriteBufferIndex >= SPRITEBUFFERSIZE)
		FlushSpriteBuffer();
}

void
CSprite::RenderOneXLUSprite(
	float x, float y, float z, float w, float h, uint8 r, uint8 g, uint8 b, int16 intens, float recipz, uint8 a)
{
	float xs[4];
	float ys[4];
	float us[4];
	float vs[4];
	int32 i;

	xs[0] = x - w;
	xs[1] = x - w;
	xs[2] = x + w;
	xs[3] = x + w;

	ys[0] = y - h;
	ys[1] = y + h;
	ys[2] = y + h;
	ys[3] = y - h;

	us[0] = 0.0f;
	vs[0] = 0.0f;
	us[1] = 0.0f;
	vs[1] = 1.0f;
	us[2] = 1.0f;
	vs[2] = 1.0f;
	us[3] = 1.0f;
	vs[3] = 0.0f;

	// clip
	REPLAY(if (!gReplaying))
	for (i = 0; i < 4; i++) {
		if (xs[i] < 0.0f) {
			us[i] = xs[i] / w * -0.5f;
			xs[i] = 0.0f;
		}
		if (xs[i] > SCREEN_WIDTH) {
			us[i] = 1.0f - (xs[i] - SCREEN_WIDTH) * 0.5f / w;
			xs[i] = SCREEN_WIDTH;
		}
		if (ys[i] < 0.0f) {
			vs[i] = ys[i] / h * -0.5f;
			ys[i] = 0.0f;
		}
		if (ys[i] > SCREEN_HEIGHT) {
			float below = ys[i] - SCREEN_HEIGHT;
			vs[i] = 1.0f - below * 0.5f / h;
			ys[i] = SCREEN_HEIGHT;
		}
	}

	verts[0].SetX(xs[0]);
	verts[1].SetX(xs[1]);
	verts[2].SetX(xs[2]);
	verts[3].SetX(xs[3]);
	verts[0].SetY(ys[0]);
	verts[1].SetY(ys[1]);
	verts[2].SetY(ys[2]);
	verts[3].SetY(ys[3]);
	int32 screenz = CalcScreenZ(z);
	RslRGBA colour;
	colour.r = r * intens >> 8;
	colour.g = g * intens >> 8;
	colour.b = b * intens >> 8;
	colour.a = a;
	verts[0].SetZ(screenz);
	verts[1].SetZ(screenz);
	verts[2].SetZ(screenz);
	verts[3].SetZ(screenz);
	verts[0].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	verts[1].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	verts[2].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	verts[3].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	verts[0].SetU(us[0]);
	verts[0].SetV(vs[0]);
	verts[1].SetU(us[1]);
	verts[1].SetV(vs[1]);
	verts[2].SetU(us[2]);
	verts[2].SetV(vs[2]);
	verts[3].SetU(us[3]);
	verts[3].SetV(vs[3]);
	REPLAY(ReplaySprite(x, y, -1);)
	Draw2DPrimitive(rslPRIMTYPETRIFAN, verts, 4);
}

void
CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(float x, float y, float z, float w, float h, uint8 r, uint8 g,
	uint8 b, int16 intens, float recipz, float rotation, uint8 a)
{
	m_bFlushSpriteBufferSwitchZTest = 0;
	float s = Sin(rotation);
	float c = Cos(rotation);

	float xs[4];
	float ys[4];
	float us[4];
	float vs[4];
	int32 i;

	xs[0] = x + w * (-c - s);
	xs[1] = x + w * (-c + s);
	xs[2] = x + w * (+c + s);
	xs[3] = x + w * (+c - s);

	ys[0] = y + h * (-c + s);
	ys[1] = y + h * (+c + s);
	ys[2] = y + h * (+c - s);
	ys[3] = y + h * (-c - s);

	us[0] = 0.0f;
	vs[0] = 0.0f;
	us[1] = 0.0f;
	vs[1] = 1.0f;
	us[2] = 1.0f;
	vs[2] = 1.0f;
	us[3] = 1.0f;
	vs[3] = 0.0f;

	// no clipping, just culling
	REPLAY(if (!gReplaying) {)
	if(xs[0] < 0.0f && xs[1] < 0.0f && xs[2] < 0.0f && xs[3] < 0.0f) return;
		if (ys[0] < 0.0f && ys[1] < 0.0f && ys[2] < 0.0f && ys[3] < 0.0f)
			return;
		if (xs[0] > SCREEN_WIDTH && xs[1] > SCREEN_WIDTH && xs[2] > SCREEN_WIDTH && xs[3] > SCREEN_WIDTH)
			return;
		if (ys[0] > SCREEN_HEIGHT && ys[1] > SCREEN_HEIGHT && ys[2] > SCREEN_HEIGHT && ys[3] > SCREEN_HEIGHT)
			return;
	REPLAY(
	})

	cVertex2D *verts = &SpriteBufferVerts[nSpriteBufferIndex * 4];
	verts[0].SetX(xs[0]);
	verts[1].SetX(xs[1]);
	verts[2].SetX(xs[2]);
	verts[3].SetX(xs[3]);
	verts[0].SetY(ys[0]);
	verts[1].SetY(ys[1]);
	verts[2].SetY(ys[2]);
	verts[3].SetY(ys[3]);
	int32 screenz = CalcScreenZ(z);
	RslRGBA colour;
	colour.r = r * intens >> 8;
	colour.g = g * intens >> 8;
	colour.b = b * intens >> 8;
	colour.a = a;
	for (i = 0; i < 4; i++) {
		verts[i].SetZ(screenz);
		verts[i].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	}
	verts[0].SetU(us[0]);
	verts[0].SetV(vs[0]);
	verts[1].SetU(us[1]);
	verts[1].SetV(vs[1]);
	verts[2].SetU(us[2]);
	verts[2].SetV(vs[2]);
	verts[3].SetU(us[3]);
	verts[3].SetV(vs[3]);
	SetQuadIndices(&TempBufferRenderIndexList[nSpriteBufferIndex * 6], nSpriteBufferIndex * 4);
	REPLAY(ReplaySprite(x, y, nSpriteBufferIndex);)
	nSpriteBufferIndex++;
	if (nSpriteBufferIndex >= SPRITEBUFFERSIZE)
		FlushSpriteBuffer();
}

void
CSprite::RenderOneXLUSprite_Rotate_Aspect(float x, float y, float z, float w, float h, uint8 r, uint8 g, uint8 b,
	int16 intens, float recipz, float rotation, uint8 a)
{
	// fade out when too near
	if (z < 2.3f) {
		if (z < 1.3f)
			return;
		int32 f = (z - 1.3f) / (2.3f - 1.3f) * 255;
		r = f * r >> 8;
		g = f * g >> 8;
		b = f * b >> 8;
		intens = f * intens >> 8;
	}

	float s = Sin(rotation);
	float c = Cos(rotation);

	float xs[4];
	float ys[4];
	float us[4];
	float vs[4];
	int32 i;

	xs[0] = x + w * (-c - s);
	xs[1] = x + w * (-c + s);
	xs[2] = x + w * (+c + s);
	xs[3] = x + w * (+c - s);

	ys[0] = y + h * (-c + s);
	ys[1] = y + h * (+c + s);
	ys[2] = y + h * (+c - s);
	ys[3] = y + h * (-c - s);

	us[0] = 0.0f;
	vs[0] = 0.0f;
	us[1] = 0.0f;
	vs[1] = 1.0f;
	us[2] = 1.0f;
	vs[2] = 1.0f;
	us[3] = 1.0f;
	vs[3] = 0.0f;

	// no clipping, just culling
	REPLAY(if (!gReplaying) {)
	if(xs[0] < 0.0f && xs[1] < 0.0f && xs[2] < 0.0f && xs[3] < 0.0f) return;
		if (ys[0] < 0.0f && ys[1] < 0.0f && ys[2] < 0.0f && ys[3] < 0.0f)
			return;
		if (xs[0] > SCREEN_WIDTH && xs[1] > SCREEN_WIDTH && xs[2] > SCREEN_WIDTH && xs[3] > SCREEN_WIDTH)
			return;
		if (ys[0] > SCREEN_HEIGHT && ys[1] > SCREEN_HEIGHT && ys[2] > SCREEN_HEIGHT && ys[3] > SCREEN_HEIGHT)
			return;
	REPLAY(
	})

	verts[0].SetX(xs[0]);
	verts[1].SetX(xs[1]);
	verts[2].SetX(xs[2]);
	verts[3].SetX(xs[3]);
	verts[0].SetY(ys[0]);
	verts[1].SetY(ys[1]);
	verts[2].SetY(ys[2]);
	verts[3].SetY(ys[3]);
	int32 screenz = CalcScreenZ(z);
	RslRGBA colour;
	colour.r = r * intens >> 8;
	colour.g = g * intens >> 8;
	colour.b = b * intens >> 8;
	colour.a = a;
	verts[0].SetZ(screenz);
	verts[1].SetZ(screenz);
	verts[2].SetZ(screenz);
	verts[3].SetZ(screenz);
	verts[0].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	verts[1].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	verts[2].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	verts[3].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	verts[0].SetU(us[0]);
	verts[0].SetV(vs[0]);
	verts[1].SetU(us[1]);
	//! FAKE: without effect; the compiler then keeps the numbers in the registers of the original
	colour.b = colour.b;
	verts[1].SetV(vs[1]);
	verts[2].SetU(us[2]);
	verts[2].SetV(vs[2]);
	verts[3].SetU(us[3]);
	verts[3].SetV(vs[3]);
	REPLAY(ReplaySprite(x, y, -1);)
	Draw2DPrimitive(rslPRIMTYPETRIFAN, verts, 4);
}

void
CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension(float x, float y, float z, float w, float h, uint8 r, uint8 g,
	uint8 b, int16 intens, float recipz, float rotation, uint8 a)
{
	m_bFlushSpriteBufferSwitchZTest = 0;
	int32 angle = (int32)(rotation * (1024.0f / TWOPI)) & 1023;
	float c = CParticle::Cos(angle);
	float s = CParticle::Sin(angle);

	float xs[4];
	float ys[4];
	float us[4];
	float vs[4];
	int32 i;

	xs[0] = x - c * w - s * h;
	xs[1] = x - c * w + s * h;
	xs[2] = x + c * w + s * h;
	xs[3] = x + c * w - s * h;

	ys[0] = y - c * h + s * w;
	ys[1] = y + c * h + s * w;
	ys[2] = y + c * h - s * w;
	ys[3] = y - c * h - s * w;

	us[0] = 0.0f;
	vs[0] = 0.0f;
	us[1] = 0.0f;
	vs[1] = 1.0f;
	us[2] = 1.0f;
	vs[2] = 1.0f;
	us[3] = 1.0f;
	vs[3] = 0.0f;

	// no clipping, just culling
	REPLAY(if (!gReplaying) {)
	if(xs[0] < 0.0f && xs[1] < 0.0f && xs[2] < 0.0f && xs[3] < 0.0f) return;
		if (ys[0] < 0.0f && ys[1] < 0.0f && ys[2] < 0.0f && ys[3] < 0.0f)
			return;
		if (xs[0] > SCREEN_WIDTH && xs[1] > SCREEN_WIDTH && xs[2] > SCREEN_WIDTH && xs[3] > SCREEN_WIDTH)
			return;
		if (ys[0] > SCREEN_HEIGHT && ys[1] > SCREEN_HEIGHT && ys[2] > SCREEN_HEIGHT && ys[3] > SCREEN_HEIGHT)
			return;
	REPLAY(
	})

	cVertex2D *verts = &SpriteBufferVerts[nSpriteBufferIndex * 4];
	verts[0].SetX(xs[0]);
	verts[1].SetX(xs[1]);
	verts[2].SetX(xs[2]);
	verts[3].SetX(xs[3]);
	verts[0].SetY(ys[0]);
	verts[1].SetY(ys[1]);
	verts[2].SetY(ys[2]);
	verts[3].SetY(ys[3]);
	int32 screenz = CalcScreenZ(z);
	RslRGBA colour;
	colour.r = r * intens >> 8;
	colour.g = g * intens >> 8;
	colour.b = b * intens >> 8;
	colour.a = a;
	for (i = 0; i < 4; i++) {
		verts[i].SetZ(screenz);
		verts[i].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	}
	verts[0].SetU(us[0]);
	//! FAKE: without effect; the compiler then gives two numbers the registers of the original
	colour.r = colour.r;
	verts[0].SetV(vs[0]);
	verts[1].SetU(us[1]);
	verts[1].SetV(vs[1]);
	verts[2].SetU(us[2]);
	verts[2].SetV(vs[2]);
	verts[3].SetU(us[3]);
	verts[3].SetV(vs[3]);
	SetQuadIndices(&TempBufferRenderIndexList[nSpriteBufferIndex * 6], nSpriteBufferIndex * 4);
	REPLAY(ReplaySprite(x, y, nSpriteBufferIndex);)
	nSpriteBufferIndex++;
	if (nSpriteBufferIndex >= SPRITEBUFFERSIZE)
		FlushSpriteBuffer();
}

//! FAKE: a value handed through; the compiler then gives two numbers in the function below the registers of the
//! original
static inline uint8
PassOn(uint8 value)
{
	return value;
}

void
CSprite::RenderOneXLUSprite_Rotate_Dimension(float x, float y, float z, float w, float h, uint8 r, uint8 g, uint8 b,
	int16 intens, float recipz, float rotation, uint8 a)
{
	int32 angle = (int32)(rotation * (1024.0f / TWOPI)) & 1023;
	float c = CParticle::Cos(angle);
	float s = CParticle::Sin(angle);

	float xs[4];
	float ys[4];
	float us[4];
	float vs[4];
	int32 i;

	xs[0] = x - c * w - s * h;
	xs[1] = x - c * w + s * h;
	xs[2] = x + c * w + s * h;
	xs[3] = x + c * w - s * h;

	ys[0] = y - c * h + s * w;
	ys[1] = y + c * h + s * w;
	ys[2] = y + c * h - s * w;
	ys[3] = y - c * h - s * w;

	us[0] = 0.0f;
	vs[0] = 0.0f;
	us[1] = 0.0f;
	vs[1] = 1.0f;
	us[2] = 1.0f;
	vs[2] = 1.0f;
	us[3] = 1.0f;
	vs[3] = 0.0f;

	// no clipping, just culling
	REPLAY(if (!gReplaying) {)
	if(xs[0] < 0.0f && xs[1] < 0.0f && xs[2] < 0.0f && xs[3] < 0.0f) return;
		if (ys[0] < 0.0f && ys[1] < 0.0f && ys[2] < 0.0f && ys[3] < 0.0f)
			return;
		if (xs[0] > SCREEN_WIDTH && xs[1] > SCREEN_WIDTH && xs[2] > SCREEN_WIDTH && xs[3] > SCREEN_WIDTH)
			return;
		if (ys[0] > SCREEN_HEIGHT && ys[1] > SCREEN_HEIGHT && ys[2] > SCREEN_HEIGHT && ys[3] > SCREEN_HEIGHT)
			return;
	REPLAY(
	})

	verts[0].SetX(xs[0]);
	verts[1].SetX(xs[1]);
	verts[2].SetX(xs[2]);
	verts[3].SetX(xs[3]);
	verts[0].SetY(ys[0]);
	verts[1].SetY(ys[1]);
	verts[2].SetY(ys[2]);
	verts[3].SetY(ys[3]);
	int32 screenz = CalcScreenZ(z);
	RslRGBA colour;
	colour.r = r * intens >> 8;
	colour.g = g * intens >> 8;
	colour.b = b * intens >> 8;
	colour.a = a;
	verts[0].SetZ(screenz);
	verts[1].SetZ(screenz);
	verts[2].SetZ(screenz);
	verts[3].SetZ(screenz);
	verts[0].SetRGBA(colour.r, colour.g, colour.b, PassOn(colour.a));
	verts[1].SetRGBA(colour.r, colour.g, colour.b, PassOn(colour.a));
	verts[2].SetRGBA(colour.r, colour.g, colour.b, PassOn(colour.a));
	verts[3].SetRGBA(colour.r, colour.g, colour.b, PassOn(colour.a));
	verts[0].SetU(us[0]);
	verts[0].SetV(vs[0]);
	verts[1].SetU(us[1]);
	verts[1].SetV(vs[1]);
	verts[2].SetU(us[2]);
	verts[2].SetV(vs[2]);
	verts[3].SetU(us[3]);
	verts[3].SetV(vs[3]);
	REPLAY(ReplaySprite(x, y, -1);)
	Draw2DPrimitive(rslPRIMTYPETRIFAN, verts, 4);
}

void
CSprite::RenderBufferedOneXLUSprite_Rotate_2Colours(float x, float y, float z, float w, float h, uint8 r1, uint8 g1,
	uint8 b1, uint8 r2, uint8 g2, uint8 b2, float cx, float cy, float recipz, float rotation, uint8 a)
{
	m_bFlushSpriteBufferSwitchZTest = 0;
	float s = Sin(rotation);
	float c = Cos(rotation);

	float xs[4];
	float ys[4];
	float us[4];
	float vs[4];
	int32 i;

	xs[0] = x + w * (-c - s);
	xs[1] = x + w * (-c + s);
	xs[2] = x + w * (+c + s);
	xs[3] = x + w * (+c - s);

	ys[0] = y + h * (-c + s);
	ys[1] = y + h * (+c + s);
	ys[2] = y + h * (+c - s);
	ys[3] = y + h * (-c - s);

	us[0] = 0.0f;
	vs[0] = 0.0f;
	us[1] = 0.0f;
	vs[1] = 1.0f;
	us[2] = 1.0f;
	vs[2] = 1.0f;
	us[3] = 1.0f;
	vs[3] = 0.0f;

	// no clipping, just culling
	REPLAY(if (!gReplaying) {)
	if(xs[0] < 0.0f && xs[1] < 0.0f && xs[2] < 0.0f && xs[3] < 0.0f) return;
		if (ys[0] < 0.0f && ys[1] < 0.0f && ys[2] < 0.0f && ys[3] < 0.0f)
			return;
		if (xs[0] > SCREEN_WIDTH && xs[1] > SCREEN_WIDTH && xs[2] > SCREEN_WIDTH && xs[3] > SCREEN_WIDTH)
			return;
		if (ys[0] > SCREEN_HEIGHT && ys[1] > SCREEN_HEIGHT && ys[2] > SCREEN_HEIGHT && ys[3] > SCREEN_HEIGHT)
			return;
	REPLAY(
	})

	cVertex2D *verts = &SpriteBufferVerts[nSpriteBufferIndex * 4];
	verts[0].SetX(xs[0]);
	verts[1].SetX(xs[1]);
	verts[2].SetX(xs[2]);
	verts[3].SetX(xs[3]);
	verts[0].SetY(ys[0]);
	verts[1].SetY(ys[1]);
	verts[2].SetY(ys[2]);
	verts[3].SetY(ys[3]);
	int32 screenz = CalcScreenZ(z);
	//! MAYBE: the six copies as float are needed for the match
	float fr1 = r1;
	float fr2 = r2;
	float fg1 = g1;
	float fg2 = g2;
	float fb1 = b1;
	float fb2 = b2;
	for (i = 0; i < 4; i++)
		verts[i].SetZ(screenz);

	// colour factors, cx/cy is the direction in which the colours change from rgb1 to rgb2
	float f, inv;
	f = ((-c - s) * cx + (-c + s) * cy) * 0.5f + 0.5f;
	float cf0 = MinF(MaxF(0.0f, f), 1.0f);
	f = ((-c + s) * cx + (+c + s) * cy) * 0.5f + 0.5f;
	float cf1 = MinF(MaxF(0.0f, f), 1.0f);
	f = ((+c + s) * cx + (+c - s) * cy) * 0.5f + 0.5f;
	float cf2 = MinF(MaxF(0.0f, f), 1.0f);
	f = ((+c - s) * cx + (-c - s) * cy) * 0.5f + 0.5f;
	float cf3 = MinF(MaxF(0.0f, f), 1.0f);
	RslRGBA colour;
	colour.a = a;
	inv = 1.0f - cf0;
	colour.r = fr1 * cf0 + fr2 * inv;
	colour.g = fg1 * cf0 + fg2 * inv;
	colour.b = fb1 * cf0 + fb2 * inv;
	verts[0].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	inv = 1.0f - cf1;
	colour.r = fr1 * cf1 + fr2 * inv;
	colour.g = fg1 * cf1 + fg2 * inv;
	colour.b = fb1 * cf1 + fb2 * inv;
	verts[1].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	inv = 1.0f - cf2;
	colour.r = fr1 * cf2 + fr2 * inv;
	colour.g = fg1 * cf2 + fg2 * inv;
	colour.b = fb1 * cf2 + fb2 * inv;
	verts[2].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	inv = 1.0f - cf3;
	colour.r = fr1 * cf3 + fr2 * inv;
	colour.g = fg1 * cf3 + fg2 * inv;
	colour.b = fb1 * cf3 + fb2 * inv;
	verts[3].SetRGBA(colour.r, colour.g, colour.b, colour.a);
	verts[0].SetU(us[0]);
	verts[0].SetV(vs[0]);
	verts[1].SetU(us[1]);
	verts[1].SetV(vs[1]);
	verts[2].SetU(us[2]);
	verts[2].SetV(vs[2]);
	verts[3].SetU(us[3]);
	verts[3].SetV(vs[3]);
	SetQuadIndices(&TempBufferRenderIndexList[nSpriteBufferIndex * 6], nSpriteBufferIndex * 4);
	REPLAY(ReplaySprite(x, y, nSpriteBufferIndex);)
	nSpriteBufferIndex++;
	if (nSpriteBufferIndex >= SPRITEBUFFERSIZE)
		FlushSpriteBuffer();
}

void
CSprite::RenderBufferedOneXLUSprite2D(float x, float y, float w, float h, const RslRGBA &colour, int16 intens, uint8 a)
{
	m_bFlushSpriteBufferSwitchZTest = 1;
	SpriteColour col;
	col.r = colour.r * intens >> 8;
	col.g = colour.g * intens >> 8;
	col.b = colour.b * intens >> 8;
	col.a = a;
	cVertex2D *verts = &SpriteBufferVerts[nSpriteBufferIndex * 4];
	CRect rect(x - w, y - h, x + w, y + h);
	Set4Vertices2D(verts, rect, (CRGBA &)col, (CRGBA &)col, (CRGBA &)col, (CRGBA &)col);
	SetQuadIndices(&TempBufferRenderIndexList[nSpriteBufferIndex * 6], nSpriteBufferIndex * 4);
	REPLAY(ReplaySprite(x, y, nSpriteBufferIndex);)
	nSpriteBufferIndex++;
	if (nSpriteBufferIndex >= SPRITEBUFFERSIZE)
		FlushSpriteBuffer();
}

void
CSprite::RenderBufferedOneXLUSprite2D_Rotate_Dimension(
	float x, float y, float w, float h, const RslRGBA &colour, int16 intens, float rotation, uint8 a)
{
	m_bFlushSpriteBufferSwitchZTest = 1;
	int32 angle = (int32)(rotation * (1024.0f / TWOPI)) & 1023;
	float s = CParticle::Sin(angle);
	float c = CParticle::Cos(angle);

	SpriteColour col;
	col.r = colour.r * intens >> 8;
	col.g = colour.g * intens >> 8;
	col.b = colour.b * intens >> 8;
	col.a = a;
	Set4Vertices2D(&SpriteBufferVerts[nSpriteBufferIndex * 4], x + c * w - s * h, y - c * h - s * w, x + c * w + s * h,
		y + c * h - s * w, x - c * w - s * h, y - c * h + s * w, x - c * w + s * h, y + c * h + s * w, (CRGBA &)col,
		(CRGBA &)col, (CRGBA &)col, (CRGBA &)col);
	SetQuadIndices(&TempBufferRenderIndexList[nSpriteBufferIndex * 6], nSpriteBufferIndex * 4);
	REPLAY(ReplaySprite(x, y, nSpriteBufferIndex);)
	nSpriteBufferIndex++;
	if (nSpriteBufferIndex >= SPRITEBUFFERSIZE)
		FlushSpriteBuffer();
}

void
CSprite::Set4Vertices2D(
	cVertex2D *verts, const CRect &r, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3)
{
	int32 screenz = m_f2DNearScreenZ;
	cVertex2D *v;
	v = &verts[0];
	v->SetX(r.left);
	v->SetY(r.top);
	v->SetZ(screenz);
	v->SetU(0.0f);
	v->SetV(0.0f);
	v->SetRGBA(c2.r, c2.g, c2.b, c2.a);
	v = &verts[1];
	v->SetX(r.right);
	v->SetY(r.top);
	v->SetZ(screenz);
	v->SetU(1.0f);
	v->SetV(0.0f);
	v->SetRGBA(c3.r, c3.g, c3.b, c3.a);
	v = &verts[2];
	v->SetX(r.right);
	v->SetY(r.bottom);
	v->SetZ(screenz);
	v->SetU(1.0f);
	v->SetV(1.0f);
	v->SetRGBA(c1.r, c1.g, c1.b, c1.a);
	v = &verts[3];
	v->SetX(r.left);
	v->SetY(r.bottom);
	v->SetZ(screenz);
	v->SetU(0.0f);
	v->SetV(1.0f);
	v->SetRGBA(c0.r, c0.g, c0.b, c0.a);
}

void
CSprite::Set4Vertices2D(cVertex2D *verts, float x1, float y1, float x2, float y2, float x3, float y3, float x4,
	float y4, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3)
{
	int32 screenz = m_f2DNearScreenZ;
	cVertex2D *v;
	v = &verts[0];
	v->SetX(x3);
	v->SetY(y3);
	v->SetZ(screenz);
	v->SetU(0.0f);
	v->SetV(0.0f);
	v->SetRGBA(c2.r, c2.g, c2.b, c2.a);
	v = &verts[1];
	v->SetX(x4);
	v->SetY(y4);
	v->SetZ(screenz);
	v->SetU(1.0f);
	v->SetV(0.0f);
	v->SetRGBA(c3.r, c3.g, c3.b, c3.a);
	v = &verts[2];
	v->SetX(x2);
	v->SetY(y2);
	v->SetZ(screenz);
	v->SetU(1.0f);
	v->SetV(1.0f);
	v->SetRGBA(c1.r, c1.g, c1.b, c1.a);
	v = &verts[3];
	v->SetX(x1);
	v->SetY(y1);
	v->SetZ(screenz);
	v->SetU(0.0f);
	v->SetV(1.0f);
	v->SetRGBA(c0.r, c0.g, c0.b, c0.a);
}
