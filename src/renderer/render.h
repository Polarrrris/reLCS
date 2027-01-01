// Drawing interface used by the weather, corona and cloud code. Numbers proven by the calls in Weather.cpp.
#pragma once
#include "vector.h"
#include "math_vu.h"
class CRGBA;

#define SCREEN_WIDTH 640.0f
#define SCREEN_HEIGHT 448.0f
enum RslRenderState {
	rslRENDERSTATETEXTURERASTER = 1,
	rslRENDERSTATETEXTUREADDRESS = 2,
	rslRENDERSTATETEXTUREPERSPECTIVE = 3,
	rslRENDERSTATEZTESTENABLE = 4,
	rslRENDERSTATESHADEMODE = 5,
	rslRENDERSTATEZWRITEENABLE = 6,
	rslRENDERSTATETEXTUREFILTER = 7,
	rslRENDERSTATESRCBLEND = 8,
	rslRENDERSTATEDESTBLEND = 9,
	rslRENDERSTATEVERTEXALPHAENABLE = 10,
	rslRENDERSTATEFOGENABLE = 11,
	rslRENDERSTATEFOGCOLOR = 12,
	rslRENDERSTATEFOGTYPE = 13,
	rslRENDERSTATE_14 = 14
};
enum {
	rslBLENDZERO = 1,
	rslBLENDONE = 2,
	rslBLENDINVSRCCOLOR = 4,
	rslBLENDSRCALPHA = 5,
	rslBLENDINVSRCALPHA = 6,
	rslBLENDDESTALPHA = 7,
	rslBLENDINVDESTALPHA = 8
};
enum { rslSHADEMODEFLAT = 1, rslSHADEMODEGOURAUD = 2 };
enum { rslFILTERNEAREST = 1, rslFILTERLINEAR = 2 };
enum { rslPRIMTYPETRILIST = 3, rslPRIMTYPETRIFAN = 5 };
int32 RslRenderStateSet(RslRenderState state, void *value);
void EnableTextureMapping(int32 on); // 200788, name ours: writes state 0x10 of the renderer

#define GS_COLOUR(x) ((x) >> 1) // the GS takes 128 as full brightness
struct cVertex3D {
	float x, y, z, u, v;
	uint8 r, g, b, a;
	uint32 unk_18[2]; // 0x20 bytes
	void SetPos(float x_, float y_, float z_)
	{
		x = x_;
		y = y_;
		z = z_;
	}
	void SetRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
	{
		r = r_;
		g = g_;
		b = b_;
		a = a_;
	}
	void SetUV(float u_, float v_)
	{
		u = u_;
		v = v_;
	}
	void SetU(float u_) { u = u_; }
	void SetV(float v_) { v = v_; }
} __attribute__((aligned(16)));
bool Draw3DBegin(cVertex3D *vertices, uint32 numVertices, RslMatrix *matrix, uint32 flags);
bool Draw3DIndexedPrimitive(uint32 type, uint16 *indices, int32 numIndices);
bool Draw3DLine(int32 vertex1, int32 vertex2);
bool Draw3DEnd();

extern int32 TempBufferIndicesStored, TempBufferVerticesStored;
extern cVertex3D TempVertexBuffer[];
extern uint16 TempBufferRenderIndexList[];

// two-dimensional vertex: 0x10 bytes, whole pixels
struct cVertex2D {
	uint16 u, v;
	uint8 r, g, b, a;
	int16 x, y; // u and v: 0x8000 is 1.0; z as CalcScreenZ gives it
#ifndef LCS_LIBRW
	int32 z;
	void SetPos(int16 x_, int16 y_)
	{
		x = x_;
		y = y_;
	}
	void SetX(float x_) { x = x_; }
	void SetY(float y_) { y = y_; }
	void SetZ(int32 z_) { z = z_; }
#else // with more pixels than the PS2 has: 1/16 of a pixel in the upper bits of z, which has 24
	uint32 z : 24, partX : 4, partY : 4;
	static bool fine; // off: whole pixels as in the original
	static bool finePos; // the same for SetPos: the radar, when there are pictures between the ticks
	static int32 Sixteenths(float f) { return (int32)(f * 16.0f + 1048576.0f) - 1048576; }
	template<class X, class Y> void SetPos(X x_, Y y_)
	{
		if (finePos) {
			const int32 i = Sixteenths(x_), k = Sixteenths(y_);
			x = i >> 4;
			partX = i & 15;
			y = k >> 4;
			partY = k & 15;
			return;
		}
		x = (int16)x_;
		y = (int16)y_;
		partX = partY = 0;
	}
	void SetX(float x_)
	{
		x = x_;
		partX = 0;
		if (fine) {
			int32 i = Sixteenths(x_);
			x = i >> 4;
			partX = i & 15;
		}
	}
	void SetY(float y_)
	{
		y = y_;
		partY = 0;
		if (fine) {
			int32 i = Sixteenths(y_);
			y = i >> 4;
			partY = i & 15;
		}
	}
	void SetZ(int32 z_) { z = z_; }
#endif
	void SetU(float u_) { u = (int32)(u_ * 32768.0f + 0.5f); }
	void SetV(float v_) { v = (int32)(v_ * 32768.0f + 0.5f); }
	void SetRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
	{
		r = r_;
		g = g_;
		b = b_;
		a = a_;
	}
} __attribute__((aligned(16))); // copied as quadwords (Draw2DLine)
bool Draw2DLine(cVertex2D *vertices, int32 numVertices, int32 vertex1, int32 vertex2);
bool Draw2DPrimitive(
	uint32 type, cVertex2D *vertices, int32 numVertices); // name ours; the tables call it SetSprite2DShader()
bool Draw2DIndexedPrimitive(
	uint32 type, cVertex2D *vertices, int32 numVertices, uint16 *indices, int32 numIndices); // name ours
float CalcScreenZ(float z);
void RslCameraProjectPoint(float x, float y, float z, float *outx, float *outy, float *outw,
	float *outz); // name ours; the tables call it Multiply4x4(CVector const&, CMatrix const&)
uint32 RslCalcScreenZ(float z); // name ours
class CDraw {
public:
	static uint8 FadeRed, FadeGreen, FadeBlue, FadeValue;
	static float ms_fNearClipZ, ms_fFarClipZ, ms_fAspectRatio, ms_fFOV, ms_fLODDistance;
	static void SetFOV(float fov);
	static float CalculateAspectRatio();
	static float GetFOV() { return ms_fFOV; }
	static void SetFadeColour(uint8 r, uint8 g, uint8 b)
	{
		FadeRed = r;
		FadeGreen = g;
		FadeBlue = b;
	}
	static float GetNearClipZ() { return ms_fNearClipZ; }
	static float GetFarClipZ() { return ms_fFarClipZ; }
	static float GetAspectRatio() { return ms_fAspectRatio; }
};

RslNode *RslCameraGetNode(const RslCamera *camera);
RslMatrix *RslCameraGetViewMatrix(RslCamera *camera);
RslCamera *RslCameraSetNearClipPlane(RslCamera *camera, float clip);
RslCamera *RslCameraSetFarClipPlane(RslCamera *camera, float clip);
float RslCameraGetFarClipPlane(const RslCamera *camera);
float RslCameraGetNearClipPlane(const RslCamera *camera);
RslTexture *RslTextureRead(
	const char *name, const char *maskName); // the tables show a third parameter (bool), the PS2 callers do not pass it
struct GlobalScene {
	RslCamera *camera;
};
extern GlobalScene Scene;
#define NEAR_SCREEN_Z 0xFFFFFE
inline int32
GetNearScreenZ()
{
	return 0xFFFFFE;
} // an int: the conversion to float stays in the code

class CSprite {
public:
	static float m_f2DNearScreenZ, m_f2DFarScreenZ, m_fRecipNearClipPlane;
	static int32 m_bFlushSpriteBufferSwitchZTest;
	static bool CalcScreenCoors(const CVector &in, CVector *out, float *outw, float *outh, bool farclip);
	static float CalcHorizonCoors();
	static void InitSpriteBuffer();
	static void InitSpriteBuffer2D();
	static void FlushSpriteBuffer();
	static void RenderOneXLUSprite(
		float x, float y, float z, float w, float h, uint8 r, uint8 g, uint8 b, int16 intens, float recipz, uint8 a);
	static void RenderBufferedOneXLUSprite(
		float x, float y, float z, float w, float h, uint8 r, uint8 g, uint8 b, int16 intens, float recipz, uint8 a);
	static void RenderOneXLUSprite_Rotate_Aspect(float x, float y, float z, float w, float h, uint8 r, uint8 g, uint8 b,
		int16 intens, float recipz, float roll, uint8 a);
	static void RenderBufferedOneXLUSprite_Rotate_Aspect(float x, float y, float z, float w, float h, uint8 r, uint8 g,
		uint8 b, int16 intens, float recipz, float roll, uint8 a);
	static void RenderOneXLUSprite_Rotate_Dimension(float x, float y, float z, float w, float h, uint8 r, uint8 g,
		uint8 b, int16 intens, float recipz, float roll, uint8 a);
	static void RenderBufferedOneXLUSprite_Rotate_Dimension(float x, float y, float z, float w, float h, uint8 r,
		uint8 g, uint8 b, int16 intens, float recipz, float roll, uint8 a);
	static void RenderBufferedOneXLUSprite_Rotate_2Colours(float x, float y, float z, float w, float h, uint8 r1,
		uint8 g1, uint8 b1, uint8 r2, uint8 g2, uint8 b2, float cx, float cy, float recipz, float rotation, uint8 a);
	static void RenderBufferedOneXLUSprite2D(
		float x, float y, float w, float h, const RslRGBA &colour, int16 intens, uint8 a);
	static void RenderBufferedOneXLUSprite2D_Rotate_Dimension(
		float x, float y, float w, float h, const RslRGBA &colour, int16 intens, float rotation, uint8 a);
	static void Set4Vertices2D(
		cVertex2D *verts, const CRect &r, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3);
	static void Set4Vertices2D(cVertex2D *verts, float x1, float y1, float x2, float y2, float x3, float y3, float x4,
		float y4, const CRGBA &c0, const CRGBA &c1, const CRGBA &c2, const CRGBA &c3);
};
// as RWRGBALONG of Vice City; an inline function here, the original reads the parts from the last argument to the first
inline uint32
MakeColour(int32 r, int32 g, int32 b, int32 a)
{
	return a << 24 | b << 16 | g << 8 | r;
}
