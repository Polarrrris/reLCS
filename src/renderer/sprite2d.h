// Two-dimensional drawing
#pragma once
#include "rgba.h"
struct cVertex2D;

class CSprite2d {
public:
	RslTexture *m_pTexture;

	static float ScaleX, ScaleY; // from 480 x 272 to 640 x 448; names ours
	static float ExtraYScale;
	static int32 mbAspectScalingEnabled;
	static int32 nextBufferVertex, nextBufferIndex;
	static uint32 NearScreenZ;
	static float RecipNearClip;
	static cVertex2D maVertices[8];

	CSprite2d();
	~CSprite2d();
	void Delete();
	void SetTexture(const char *name);
	void SetTexture(const char *name, const char *mask);
	void SetRenderState();

	void Draw(float x, float y, float w, float h, const CRGBA &col);
	void Draw(const CRect &rect, const CRGBA &col);
	void Draw(const CRect &rect, const CRGBA &col, float u0, float v0, float u1, float v1, float u3, float v3, float u2,
		float v2);
	void Draw(const CRect &rect, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3);
	void Draw(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, const CRGBA &col);

	static void SetRecipNearClip();
	static void InitPerFrame();
	static void SetScaleValues();
	static void AddToBuffer(const CRect &rect, const CRGBA &col, float u0, float v0, float u1, float v1, float u3,
		float v3, float u2, float v2);
	static bool IsVertexBufferFull();
	static void RenderVertexBuffer();
	static void Draw2DPolygon(
		float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, const CRGBA &col);
	static void SetVertices(
		const CRect &rect, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3, bool scale);
	static void SetVertices(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4,
		const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3);
	static void SetVertices(const CRect &rect, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3,
		float u0, float v0, float u1, float v1, float u3, float v3, float u2, float v2);
	static void SetVertices(int32 n, float *positions, float *uvs, const CRGBA &col);
	static void SetMaskVertices(int32 n, float *positions);
	static void SetVertices(cVertex2D *verts, const CRect &rect, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2,
		const CRGBA &c3, float u0, float v0, float u1, float v1, float u3, float v3, float u2, float v2);
	static void DrawRect(const CRect &rect, const CRGBA &col, bool scale);
	static void DrawRect(const CRect &rect, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3);
	static void DrawAnyRect(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4,
		const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3);
};
