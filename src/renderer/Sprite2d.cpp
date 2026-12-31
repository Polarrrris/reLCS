#include "render.h"
#include "sprite2d.h"
#include "statlines.h"

float CSprite2d::ScaleX = 1.0f;
float CSprite2d::ScaleY = 1.0f;
float CSprite2d::ExtraYScale = 1.0f;
int32 CSprite2d::mbAspectScalingEnabled = 1;
int32 CSprite2d::nextBufferVertex;
int32 CSprite2d::nextBufferIndex;
uint32 CSprite2d::NearScreenZ;
float CSprite2d::RecipNearClip;
cVertex2D CSprite2d::maVertices[8];

#define SPRITE2DVERTS ((cVertex2D *)TempVertexBuffer)
#define SPRITE2DVERTICES 384
#define SPRITE2DINDICES 1024

CSprite2d::CSprite2d() : m_pTexture(0) {}

CSprite2d::~CSprite2d() { Delete(); }

void
CSprite2d::Delete()
{
#ifdef LCS_LIBRW
	if (m_pTexture)
		m_pTexture->destroy(); // SetTexture counted it
#endif
	if (m_pTexture)
		m_pTexture = 0;
}

void
CSprite2d::SetRecipNearClip()
{
}

void
CSprite2d::SetTexture(const char *name)
{
	Delete();
	if (name)
		m_pTexture = RslTextureRead(name, 0);
}

void
CSprite2d::SetTexture(const char *name, const char *mask)
{
	if (name && mask)
		m_pTexture = RslTextureRead(name, mask);
}

void
CSprite2d::InitPerFrame()
{
	nextBufferVertex = 0;
	nextBufferIndex = 0;
	RecipNearClip = 1.0f / RslCameraGetNearClipPlane(Scene.camera);
	NearScreenZ = NEAR_SCREEN_Z;
	SetScaleValues();
}

void
CSprite2d::SetScaleValues()
{
	ScaleX = SCREEN_WIDTH / 480.0f;
	ScaleY = SCREEN_HEIGHT / 272.0f;
	if (CMenuManager::m_PrefsFogLightEffects || !mbAspectScalingEnabled)
		ExtraYScale = 1.0f;
	else
		ExtraYScale = 0.75f;
}

void
CSprite2d::AddToBuffer(
	const CRect &rect, const CRGBA &col, float u0, float v0, float u1, float v1, float u3, float v3, float u2, float v2)
{
#ifdef LCS_LIBRW
	if (cVertex2D::fine && u1 > u0) { // letters: with more pixels the filter shows the first column of the next letter
									  // in the texture (512 wide). A little less of both sides
		const float part = 0.6f / 512.0f / (u1 - u0), width = rect.right - rect.left, du = 0.6f / 512.0f;
		SetVertices(&SPRITE2DVERTS[nextBufferVertex],
			CRect(rect.left + width * part, rect.top, rect.right - width * part, rect.bottom), col, col, col, col,
			u0 + du, v0, u1 - du, v1, u3 + du, v3, u2 - du, v2);
	} else
#endif
		SetVertices(&SPRITE2DVERTS[nextBufferVertex], rect, col, col, col, col, u0, v0, u1, v1, u3, v3, u2, v2);
	uint16 *indices = &TempBufferRenderIndexList[nextBufferIndex];
	indices[0] = nextBufferVertex + 0;
	indices[1] = nextBufferVertex + 1;
	indices[2] = nextBufferVertex + 2;
	indices[3] = nextBufferVertex + 3;
	indices[4] = nextBufferVertex + 0;
	indices[5] = nextBufferVertex + 2;
	nextBufferIndex += 6;
	nextBufferVertex += 4;
	if (IsVertexBufferFull())
		RenderVertexBuffer();
}

bool
CSprite2d::IsVertexBufferFull()
{
	return nextBufferVertex >= SPRITE2DVERTICES - 3 || nextBufferIndex >= SPRITE2DINDICES - 5;
}

void
CSprite2d::RenderVertexBuffer()
{
	if (nextBufferVertex > 0) {
		RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
		Draw2DIndexedPrimitive(
			rslPRIMTYPETRILIST, SPRITE2DVERTS, nextBufferVertex, TempBufferRenderIndexList, nextBufferIndex);
		nextBufferVertex = 0;
		nextBufferIndex = 0;
	}
}

void
CSprite2d::Draw(float x, float y, float w, float h, const CRGBA &col)
{
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)0);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)0);
	SetVertices(CRect(x, y, x + w, y + h), col, col, col, col, true);
	SetRenderState();
	Draw2DPrimitive(rslPRIMTYPETRIFAN, maVertices, 4);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)1);
}

void
CSprite2d::Draw(const CRect &rect, const CRGBA &col)
{
	SetVertices(rect, col, col, col, col, true);
	SetRenderState();
	Draw2DPrimitive(rslPRIMTYPETRIFAN, maVertices, 4);
}

void
CSprite2d::Draw(
	const CRect &rect, const CRGBA &col, float u0, float v0, float u1, float v1, float u3, float v3, float u2, float v2)
{
	SetVertices(rect, col, col, col, col, u0, v0, u1, v1, u3, v3, u2, v2);
	SetRenderState();
	Draw2DPrimitive(rslPRIMTYPETRIFAN, maVertices, 4);
}

void
CSprite2d::Draw(const CRect &rect, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3)
{
	SetVertices(rect, c0, c1, c2, c3, true);
	SetRenderState();
	Draw2DPrimitive(rslPRIMTYPETRIFAN, maVertices, 4);
}

void
CSprite2d::Draw(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, const CRGBA &col)
{
	SetVertices(x1 * ScaleX, y1 * ScaleY, x2 * ScaleX, y2 * ScaleY, x3 * ScaleX, y3 * ScaleY, x4 * ScaleX, y4 * ScaleY,
		col, col, col, col);
	SetRenderState();
	Draw2DPrimitive(rslPRIMTYPETRIFAN, maVertices, 4);
}

void
CSprite2d::Draw2DPolygon(
	float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, const CRGBA &col)
{
	SetVertices(x1 * ScaleX, y1 * ScaleY, x2 * ScaleX, y2 * ScaleY, x3 * ScaleX, y3 * ScaleY, x4 * ScaleX, y4 * ScaleY,
		col, col, col, col);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, 0);
	RslRenderStateSet(rslRENDERSTATESHADEMODE, (void *)rslSHADEMODEFLAT);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)0);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)0);
	if (col.a == 255)
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)0);
	else
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)1);
	Draw2DPrimitive(rslPRIMTYPETRIFAN, maVertices, 4);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATESHADEMODE, (void *)rslSHADEMODEGOURAUD);
}

void
CSprite2d::SetVertices(
	const CRect &rect, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3, bool scale)
{
	CRect r = rect;
	if (scale) {
		r.left *= ScaleX;
		r.top *= ScaleY;
		r.right *= ScaleX;
		r.bottom *= ScaleY;
	}
	maVertices[0].SetPos(r.left, r.top);
	maVertices[0].SetZ(NearScreenZ);
	maVertices[0].SetU(0.0f);
	maVertices[0].SetV(0.0f);
	maVertices[0].SetRGBA(c2.r, c2.g, c2.b, c2.a);
	maVertices[1].SetPos(r.right, r.top);
	maVertices[1].SetZ(NearScreenZ);
	maVertices[1].SetU(1.0f);
	maVertices[1].SetV(0.0f);
	maVertices[1].SetRGBA(c3.r, c3.g, c3.b, c3.a);
	maVertices[2].SetPos(r.right, r.bottom);
	maVertices[2].SetZ(NearScreenZ);
	maVertices[2].SetU(1.0f);
	maVertices[2].SetV(1.0f);
	maVertices[2].SetRGBA(c1.r, c1.g, c1.b, c1.a);
	maVertices[3].SetPos(r.left, r.bottom);
	maVertices[3].SetZ(NearScreenZ);
	maVertices[3].SetU(0.0f);
	maVertices[3].SetV(1.0f);
	maVertices[3].SetRGBA(c0.r, c0.g, c0.b, c0.a);
}

void
CSprite2d::SetVertices(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, const CRGBA &c0,
	const CRGBA &c1, const CRGBA &c2, const CRGBA &c3)
{
	maVertices[0].SetPos(x3, y3);
	maVertices[0].SetZ(NearScreenZ);
	maVertices[0].SetU(0.0f);
	maVertices[0].SetV(0.0f);
	maVertices[0].SetRGBA(c2.r, c2.g, c2.b, c2.a);
	maVertices[1].SetPos(x4, y4);
	maVertices[1].SetZ(NearScreenZ);
	maVertices[1].SetU(1.0f);
	maVertices[1].SetV(0.0f);
	maVertices[1].SetRGBA(c3.r, c3.g, c3.b, c3.a);
	maVertices[2].SetPos(x2, y2);
	maVertices[2].SetZ(NearScreenZ);
	maVertices[2].SetU(1.0f);
	maVertices[2].SetV(1.0f);
	maVertices[2].SetRGBA(c1.r, c1.g, c1.b, c1.a);
	maVertices[3].SetPos(x1, y1);
	maVertices[3].SetZ(NearScreenZ);
	maVertices[3].SetU(0.0f);
	maVertices[3].SetV(1.0f);
	maVertices[3].SetRGBA(c0.r, c0.g, c0.b, c0.a);
}

void
CSprite2d::SetVertices(const CRect &rect, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3, float u0,
	float v0, float u1, float v1, float u3, float v3, float u2, float v2)
{
	CRect r = rect;
	r.left *= ScaleX;
	r.top *= ScaleY;
	r.right *= ScaleX;
	r.bottom *= ScaleY;
	maVertices[0].SetPos(r.left, r.top);
	maVertices[0].SetZ(NearScreenZ);
	maVertices[0].SetU(u0);
	maVertices[0].SetV(v0);
	maVertices[0].SetRGBA(c2.r, c2.g, c2.b, c2.a);
	maVertices[1].SetPos(r.right, r.top);
	maVertices[1].SetZ(NearScreenZ);
	maVertices[1].SetU(u1);
	maVertices[1].SetV(v1);
	maVertices[1].SetRGBA(c3.r, c3.g, c3.b, c3.a);
	maVertices[2].SetPos(r.right, r.bottom);
	maVertices[2].SetZ(NearScreenZ);
	maVertices[2].SetU(u2);
	maVertices[2].SetV(v2);
	maVertices[2].SetRGBA(c1.r, c1.g, c1.b, c1.a);
	maVertices[3].SetPos(r.left, r.bottom);
	maVertices[3].SetZ(NearScreenZ);
	maVertices[3].SetU(u3);
	maVertices[3].SetV(v3);
	maVertices[3].SetRGBA(c0.r, c0.g, c0.b, c0.a);
}

void
CSprite2d::SetVertices(int32 n, float *positions, float *uvs, const CRGBA &col)
{
	uint32 z = NearScreenZ;
	for (int32 i = 0; i < n; i++) {
		maVertices[i].SetPos(positions[i * 2 + 0], positions[i * 2 + 1]);
		maVertices[i].SetZ(z - 1.0f);
		maVertices[i].SetU(uvs[i * 2 + 0]);
		maVertices[i].SetV(uvs[i * 2 + 1]);
		maVertices[i].SetRGBA(col.r, col.g, col.b, col.a);
	}
}

void
CSprite2d::SetMaskVertices(int32 n, float *positions)
{
	uint32 z = NearScreenZ;
	for (int32 i = 0; i < n; i++) {
		maVertices[i].SetPos(positions[i * 2 + 0], positions[i * 2 + 1]);
		maVertices[i].SetZ(z);
		maVertices[i].SetRGBA(255, 255, 255, 255);
	}
}

void
CSprite2d::SetVertices(cVertex2D *verts, const CRect &rect, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2,
	const CRGBA &c3, float u0, float v0, float u1, float v1, float u3, float v3, float u2, float v2)
{
	uint32 z = NearScreenZ;
	CRect r = rect;
	r.left *= ScaleX;
	r.top *= ScaleY;
	r.right *= ScaleX;
	r.bottom *= ScaleY;
	verts[0].SetX(r.left);
	verts[0].SetY(r.top);
	verts[0].SetZ(z);
	verts[0].SetU(u0);
	verts[0].SetV(v0);
	verts[0].SetRGBA(c2.r, c2.g, c2.b, c2.a);
	verts[1].SetX(r.right);
	verts[1].SetY(r.top);
	verts[1].SetZ(z);
	verts[1].SetU(u1);
	verts[1].SetV(v1);
	verts[1].SetRGBA(c3.r, c3.g, c3.b, c3.a);
	verts[2].SetX(r.right);
	verts[2].SetY(r.bottom);
	verts[2].SetZ(z);
	verts[2].SetU(u2);
	verts[2].SetV(v2);
	verts[2].SetRGBA(c1.r, c1.g, c1.b, c1.a);
	verts[3].SetX(r.left);
	verts[3].SetY(r.bottom);
	verts[3].SetZ(z);
	verts[3].SetU(u3);
	verts[3].SetV(v3);
	verts[3].SetRGBA(c0.r, c0.g, c0.b, c0.a);
}

void
CSprite2d::SetRenderState()
{
	if (m_pTexture == 0)
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, 0);
	else
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(m_pTexture));
}

void
CSprite2d::DrawRect(const CRect &rect, const CRGBA &col, bool scale)
{
	SetVertices(rect, col, col, col, col, scale);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, 0);
	RslRenderStateSet(rslRENDERSTATESHADEMODE, (void *)rslSHADEMODEFLAT);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)0);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)0);
	if (col.a == 255)
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)0);
	else
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)1);
	Draw2DPrimitive(rslPRIMTYPETRIFAN, maVertices, 4);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATESHADEMODE, (void *)rslSHADEMODEGOURAUD);
}

void
CSprite2d::DrawRect(const CRect &rect, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3)
{
	SetVertices(rect, c0, c1, c2, c3, true);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, 0);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)0);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)0);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)0);
	Draw2DPrimitive(rslPRIMTYPETRIFAN, maVertices, 4);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)1);
}

void
CSprite2d::DrawAnyRect(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, const CRGBA &c0,
	const CRGBA &c1, const CRGBA &c2, const CRGBA &c3)
{
	SetVertices(x1, y1, x2, y2, x3, y3, x4, y4, c0, c1, c2, c3);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, 0);
	RslRenderStateSet(rslRENDERSTATESHADEMODE, (void *)rslSHADEMODEGOURAUD);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)0);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)0);
	if (c0.a == 255 && c1.a == 255 && c2.a == 255 && c3.a == 255)
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)0);
	else
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)1);
	Draw2DPrimitive(rslPRIMTYPETRIFAN, maVertices, 4);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATESHADEMODE, (void *)rslSHADEMODEGOURAUD);
}
