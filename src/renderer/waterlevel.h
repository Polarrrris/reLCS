// CWaterLevel: in LCS one object that is read from the level file, with static members beside it
#pragma once
#include "vector.h"
#include "rgba.h"
class CMatrix;
struct RslPixelData;
class CBoat;

// A grid of vertices that is drawn many times. Two sets of vertex data: one is written while the other is drawn. Member names ours
struct tWaterVertexPair { CVuVector first, second; tWaterVertexPair() {} };	// neighbours in the strip
class cShader; class cLightingStage; class cFadeStage; class cStageList; class cVertexList; class cMatrixState;	// of the renderer, names ours
class WaterBlock { public:	// 0x90 bytes
	bool m_bLit;			// 0x00
	tWaterVertexPair *m_apPositions[2];	// 0x04
	tWaterVertexPair *m_apUVs[2];	// 0x0C
	tWaterVertexPair *m_apNormals[2];	// 0x14, nil without light
	uint32 m_nNumSelected;		// 0x1C: a vertex inside the grid is in two strips
	uint32 m_aSelected[2];		// 0x20
	cVertexList *m_apVertexLists[2];	// 0x28
	cStageList *m_pStages;		// 0x30
	cShader *m_pShader;		// 0x34
	cLightingStage *m_pLighting;	// 0x38
	cFadeStage *m_pFade;		// 0x3C
	CVuVector m_vecMin, m_vecMax;	// 0x40
	uint32 m_nNumInside, m_nNumClipped, m_nMaxInstances;	// 0x60
	cMatrixState **m_apInside, **m_apClipped;	// 0x6C
	uint32 m_nCurrent;		// 0x74, 0 or 1
	uint32 m_nNumX, m_nNumY;	// 0x78
	uint32 m_nColour;		// 0x80
	uint8 m_nAlphaRef;		// 0x84
	WaterBlock(uint32 numX, uint32 numY, uint32 maxInstances, bool lit);
	void BeginVertices();			// empty; name ours
	void SelectVertex(uint32 x, uint32 y);	// name ours: the calls below write to this vertex
	void SetPosition(float x, float y, float z);
	void SetPositionComponent(float value, uint32 component);
	void SetUV(float u, float v);
	void SetNormal(float x, float y, float z);
	void EndVertices();			// name ours
	void SetBoundingBox(CVector &min, CVector &max);
	void Begin();
	void RegisterInstance(CMatrix &matrix);
	void End();
	void FlipBuffers();
	void SetColour(uint32 colour);		// name ours, 0xAABBGGRR
	void SetAlphaRef(uint8 value);		// name ours, always 255
	void SetAmbient(uint32 colour);		// name ours, 0xRRGGBB
	void SetLight(float a, float b, float c);	// name ours
	void SetEnvironment(const CVuVector &right, const CVuVector &up);	// 0x154618, name ours
} __attribute__((aligned(16)));

// Noise that moves with time; four values for each point. Names ours
typedef CVuVector tNoise;

class CNoise { public:
	int32 m_logWidth, m_logHeight;	// 0x00
	tNoise **m_fields[2];		// 0x08, two random fields: [x][y], the last column and row repeat the first
	uint32 m_current, m_next;	// 0x10
	float m_timeCurrent, m_timeNext;	// 0x18, seconds from now
	float m_period;			// 0x20
	float m_blend;			// 0x24
	uint32 m_maskX, m_maskY;	// 0x28
	float (*m_random)();		// 0x30
	CNoise(int32 logWidth, int32 logHeight, float (*random)(), float period);
	tNoise Get(float x, float y);
	void Update(float timeStep);
	void SetPersistence(float period);
	void GetOctave(tNoise *current, tNoise *next, uint32 octave, float x, float y);	// 0x302C10
	void Generate();		// 0x302E78
	void Generate(uint32 field);	// 0x302EE0
};

enum { NO_WATER = 0x80, MAX_HUGE_SECTORS = 32, MAX_LARGE_SECTORS = 64, MAX_SMALL_SECTORS = 128 };
#define SMALL_SECTOR_SIZE 32.0f
#define LARGE_SECTOR_SIZE 64.0f
#define HUGE_SECTOR_SIZE 128.0f
#define EXTRAHUGE_SECTOR_SIZE 256.0f
#define WATER_OFFSET 2048.0f

#include "volatilestate.h"

class CWaterLevel { public:
	int32 unk_0;
	float *ms_aWaterZs;	// 0x04
	void *unk_8;	// a pointer in the file
	uint8 aWaterBlockList[MAX_LARGE_SECTORS][MAX_LARGE_SECTORS];		// 0x0C
	uint8 aWaterFineBlockList[MAX_SMALL_SECTORS][MAX_SMALL_SECTORS];	// 0x100C

	static CWaterLevel *mspInst;
	static WaterBlock *msWavyWaterModel, *msWaterModel[4];
	static uint8 m_nRenderWaterLayers;
	static int32 mRecentlyRenderedWavySector;
	static bool mbIncrementedRecentlyRenderedWavySector, WavesCalculatedThisFrame;

	static void CreateWavyElement();
	static bool GetWaterLevel(float fX, float fY, float fZ, float *pfOutLevel, bool bDontCheckZ);
	static bool GetWaterLevelNoWaves(float fX, float fY, float fZ, float *pfOutLevel);
	static CVector GetWaterNormal(float fX, float fY);
	static int32 NearWater();
	static void RenderWater();
	static void RenderSeaBirds();
	static void RenderTransparentWater();
	static void RenderOneFlatLargeWaterPoly(float fX, float fY, float fZ, const RslRGBA &color);
	static void RenderOneFlatHugeWaterPoly(float fX, float fY, float fZ, const RslRGBA &color);
	static void RenderOneFlatExtraHugeWaterPoly(float fX, float fY, float fZ, const RslRGBA &color);
	static void CalcWaves();
	static void RenderOneWavySector(float fX, float fY, float fZ, const RslRGBA &color, bool bDontRender);
	static void RenderBoatWakes();
	static void RenderFerryWakes();
	static void RenderWakeSegment(CVector2D &vecA, CVector2D &vecB, CVector2D &vecC, CVector2D &vecD, float &fSizeA, float &fSizeB, float &fAlphaA, float &fAlphaB, float &fWakeZ);
	static void RenderWakeSegment_Strips(CVector2D &vecA, CVector2D &vecB, CVector2D &vecC, CVector2D &vecD, float &fAlphaA, float &fAlphaB, float &fWakeZ);
	static void RenderOneFlatSmallWaterPolyBlended(float fX, float fY, float fZ, float fCamX, float fCamY, const RslRGBA &color, const RslRGBA &colorTrans, float fDrawDist);
	static float CalcDistanceToWater(float fX, float fY);
	static void RenderAndEmptyRenderBuffer(bool bWake);
	static void RenderAndEmptyRenderBuffer_Strips();
	static void SuspendHandler(eVolatileCallbackState state);
	static float RandomFunc();
	static void DoCodeForAmbienceVolume();
};
extern RslPixelData *gpWaterPixelData, *gpWaterEnvPixelData, *gpWaterWakePixelData;
