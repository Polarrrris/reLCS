// CGlass, CFallingGlassPane (0x11e260-0x122170)
#include "types.h"
#include "object.h"
#include "vehicle.h"
#include "glass.h"
#include "camera.h"
#include "collision.h"
#include "dmaudio.h"
#include "general.h"
#include "main.h"
#include "modelindices.h"
#include "modelinfo.h"
#include "particle.h"
#include "pools.h"
#include "render.h"
#include "shadows.h"
#include "surface.h"
#include "timecycle.h"
#include "timer.h"
#include "world.h"

extern RslRaster *gpCarSplashRaster[4]; // Particle.cpp

extern float CentersWithTriangle[NUM_GLASSTRIANGLES * 2];
extern float CoorsWithTriangle[NUM_GLASSTRIANGLES * 6]; // 3891c0

#define TEMPBUFFERVERTHILIGHTOFFSET 0
#define TEMPBUFFERINDEXHILIGHTOFFSET 0
#define TEMPBUFFERVERTHILIGHTSIZE 256
#define TEMPBUFFERINDEXHILIGHTSIZE 512

#define TEMPBUFFERVERTSHATTEREDOFFSET TEMPBUFFERVERTHILIGHTSIZE
#define TEMPBUFFERINDEXSHATTEREDOFFSET TEMPBUFFERINDEXHILIGHTSIZE
#define TEMPBUFFERVERTSHATTEREDSIZE 384
#define TEMPBUFFERINDEXSHATTEREDSIZE 768

#define TEMPBUFFERVERTREFLECTIONOFFSET TEMPBUFFERVERTSHATTEREDSIZE
#define TEMPBUFFERINDEXREFLECTIONOFFSET TEMPBUFFERINDEXSHATTEREDSIZE
#define TEMPBUFFERVERTREFLECTIONSIZE 512
#define TEMPBUFFERINDEXREFLECTIONSIZE 1024

// Declared here, defined at the end: the original reaches all of them by absolute address
extern int32 TempBufferIndicesStoredHiLight;
extern int32 TempBufferVerticesStoredHiLight;
extern int32 TempBufferIndicesStoredShattered;
extern int32 TempBufferVerticesStoredShattered;
extern int32 TempBufferIndicesStoredReflection;
extern int32 TempBufferVerticesStoredReflection;

void
CGlass::Init()
{
	for (int32 i = 0; i < NUM_GLASSPANES; i++)
		aGlassPanes[i].m_bActive = false;
	for (uint32 i = 0; i < NUM_GLASSTRIANGLES; i++) {
		const float *coors = &CoorsWithTriangle[i * 6];
		CentersWithTriangle[i * 2 + 0] = (coors[0] + coors[2] + coors[4]) / 3;
		CentersWithTriangle[i * 2 + 1] = (coors[1] + coors[3] + coors[5]) / 3;
	}
}

void
CGlass::Update()
{
	for (int32 i = 0; i < NUM_GLASSPANES; i++)
		if (aGlassPanes[i].m_bActive)
			aGlassPanes[i].Update();
}

void
CFallingGlassPane::Update()
{
	if (CTimer::GetTimeInMilliseconds() >= m_nTimer) {
		if (m_bCarGlass) {
			px += m_vecMoveSpeed.x * CTimer::GetTimeStep() * 0.35f;
			py += m_vecMoveSpeed.y * CTimer::GetTimeStep() * 0.35f;
			pz += m_vecMoveSpeed.z * CTimer::GetTimeStep() * 0.35f;
			m_vecMoveSpeed.z -= CTimer::GetTimeStep() * 0.01f;
		} else {
			px += m_vecMoveSpeed.x * CTimer::GetTimeStep();
			py += m_vecMoveSpeed.y * CTimer::GetTimeStep();
			pz += m_vecMoveSpeed.z * CTimer::GetTimeStep();
			m_vecMoveSpeed.z -= CTimer::GetTimeStep() * 0.02f;
		}

		CVector turn = CrossProduct(m_vecTurn, GetRight());
		rx += turn.x;
		ry += turn.y;
		rz += turn.z;
		turn = CrossProduct(m_vecTurn, GetForward());
		fx += turn.x;
		fy += turn.y;
		fz += turn.z;
		turn = CrossProduct(m_vecTurn, GetUp());
		ux += turn.x;
		uy += turn.y;
		uz += turn.z;
		if (pz < m_fGroundZ) {
			m_bActive = false;
			CVector pos(px, py, m_fGroundZ);
			PlayOneShotScriptObject(SCRIPT_SOUND_GLASS_LIGHT_BREAK, pos);
			if (!m_bCarGlass) {
				static uint8 nFrameGen = 0;
				RslRGBA color = { 255, 255, 255, 255 };
				CVector partPos = pos;
				for (int32 i = 0; i < 4; i++) {
					CVector dir;
					dir.x = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
					dir.y = CGeneral::GetRandomNumberInRange(-0.35f, 0.35f);
					dir.z = CGeneral::GetRandomNumberInRange(0.05f, 0.2f);
					int32 rotSpeed = CGeneral::GetRandomNumberInRange(-40, 40);
					int32 frame = ++nFrameGen & 3;
					CParticle::AddParticle(PARTICLE_CAR_DEBRIS, partPos, dir, nil,
						CGeneral::GetRandomNumberInRange(0.02f, 0.2f), color, rotSpeed, 0, frame, 500);
				}
			}
		}
	}
}

void
CGlass::Render()
{
	TempBufferVerticesStoredHiLight = 0;
	TempBufferIndicesStoredHiLight = 0;
	TempBufferVerticesStoredShattered = TEMPBUFFERVERTSHATTEREDOFFSET;
	TempBufferIndicesStoredShattered = TEMPBUFFERINDEXSHATTEREDOFFSET;
	TempBufferVerticesStoredReflection = TEMPBUFFERVERTREFLECTIONOFFSET;
	TempBufferIndicesStoredReflection = TEMPBUFFERINDEXREFLECTIONOFFSET;

	DefinedState();
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEFOGCOLOR,
		(void *)(uintptr)MakeColour(pTimeCycle->m_nCurrentFogColourRed, pTimeCycle->m_nCurrentFogColourGreen,
			pTimeCycle->m_nCurrentFogColourBlue, 255));
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	EnableTextureMapping(0);

	for (int32 i = 0; i < NUM_GLASSPANES; i++)
		if (aGlassPanes[i].m_bActive)
			aGlassPanes[i].Render();

	for (uint32 i = 0; i < NumGlassEntities; i++)
		RenderEntityInGlass(apEntitiesToBeRendered[i]);
	NumGlassEntities = 0;

	RenderHiLightPolys();
	RenderShatteredPolys();
	RenderReflectionPolys();

	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
	EnableTextureMapping(1);
}

CFallingGlassPane *
CGlass::FindFreePane()
{
	for (int32 i = 0; i < NUM_GLASSPANES; i++)
		if (!aGlassPanes[i].m_bActive)
			return &aGlassPanes[i];
	return nil;
}

template<class T, class U> static inline T
MaxV2(const T &a, const U &b)
{
	return a < b ? b : a;
}

void
CFallingGlassPane::Render()
{
	CVector v0, v1, v2;
	CVector fwdNorm;
	float distToCamera = (TheCamera.GetPosition() - CVector(px, py, pz)).Magnitude();
	fwdNorm = GetForward();
	fwdNorm.Normalise();
	uint8 alpha = CGlass::CalcAlphaWithNormal(&fwdNorm);

	int32 time = CTimer::GetTimeInMilliseconds() - m_nTimer;
	time = MaxR(time, 0);
	time = MinV(500, time);
	float fade = float(time) / 500.0f;
	alpha = int32(float(alpha) * fade);

	if (TempBufferIndicesStoredHiLight >= TEMPBUFFERINDEXHILIGHTSIZE - 7 ||
		TempBufferVerticesStoredHiLight >= TEMPBUFFERVERTHILIGHTSIZE - 4)
		CGlass::RenderHiLightPolys();

	if (m_bCarGlass)
		alpha = MaxV2(alpha, 64);

	TempVertexBuffer[TempBufferVerticesStoredHiLight + 0].SetRGBA(alpha >> 1, alpha >> 1, alpha >> 1, alpha >> 1);
	TempVertexBuffer[TempBufferVerticesStoredHiLight + 1].SetRGBA(alpha >> 1, alpha >> 1, alpha >> 1, alpha >> 1);
	TempVertexBuffer[TempBufferVerticesStoredHiLight + 2].SetRGBA(alpha >> 1, alpha >> 1, alpha >> 1, alpha >> 1);

	TempVertexBuffer[TempBufferVerticesStoredHiLight + 0].SetU(0.5f);
	TempVertexBuffer[TempBufferVerticesStoredHiLight + 0].SetV(0.5f);
	TempVertexBuffer[TempBufferVerticesStoredHiLight + 1].SetU(0.5f);
	TempVertexBuffer[TempBufferVerticesStoredHiLight + 1].SetV(0.6f);
	TempVertexBuffer[TempBufferVerticesStoredHiLight + 2].SetU(0.6f);
	TempVertexBuffer[TempBufferVerticesStoredHiLight + 2].SetV(0.6f);

	v0 = *this *
		CVector(CoorsWithTriangle[m_nTriIndex * 6 + 0] - CentersWithTriangle[m_nTriIndex * 2 + 0], 0.0f,
			CoorsWithTriangle[m_nTriIndex * 6 + 1] - CentersWithTriangle[m_nTriIndex * 2 + 1]);
	v1 = *this *
		CVector(CoorsWithTriangle[m_nTriIndex * 6 + 2] - CentersWithTriangle[m_nTriIndex * 2 + 0], 0.0f,
			CoorsWithTriangle[m_nTriIndex * 6 + 3] - CentersWithTriangle[m_nTriIndex * 2 + 1]);
	v2 = *this *
		CVector(CoorsWithTriangle[m_nTriIndex * 6 + 4] - CentersWithTriangle[m_nTriIndex * 2 + 0], 0.0f,
			CoorsWithTriangle[m_nTriIndex * 6 + 5] - CentersWithTriangle[m_nTriIndex * 2 + 1]);

	TempVertexBuffer[TempBufferVerticesStoredHiLight + 0].SetPos(v0.x, v0.y, v0.z);
	TempVertexBuffer[TempBufferVerticesStoredHiLight + 1].SetPos(v1.x, v1.y, v1.z);
	TempVertexBuffer[TempBufferVerticesStoredHiLight + 2].SetPos(v2.x, v2.y, v2.z);

	TempBufferRenderIndexList[TempBufferIndicesStoredHiLight + 0] =
		TempBufferVerticesStoredHiLight - TEMPBUFFERVERTHILIGHTOFFSET + 0;
	TempBufferRenderIndexList[TempBufferIndicesStoredHiLight + 1] =
		TempBufferVerticesStoredHiLight - TEMPBUFFERVERTHILIGHTOFFSET + 1;
	TempBufferRenderIndexList[TempBufferIndicesStoredHiLight + 2] =
		TempBufferVerticesStoredHiLight - TEMPBUFFERVERTHILIGHTOFFSET + 2;
	TempBufferRenderIndexList[TempBufferIndicesStoredHiLight + 3] =
		TempBufferVerticesStoredHiLight - TEMPBUFFERVERTHILIGHTOFFSET + 0;
	TempBufferRenderIndexList[TempBufferIndicesStoredHiLight + 4] =
		TempBufferVerticesStoredHiLight - TEMPBUFFERVERTHILIGHTOFFSET + 2;
	TempBufferRenderIndexList[TempBufferIndicesStoredHiLight + 5] =
		TempBufferVerticesStoredHiLight - TEMPBUFFERVERTHILIGHTOFFSET + 1;

	REPLAY(ReplayPart((uintptr)this ^ (uintptr)m_nTimer << 16, TempBufferIndicesStoredHiLight, 0);)
	TempBufferIndicesStoredHiLight += 6;
	TempBufferVerticesStoredHiLight += 3;

	if (m_bShattered) {
		if (TempBufferIndicesStoredShattered >= TEMPBUFFERINDEXSHATTEREDSIZE - 7 ||
			TempBufferVerticesStoredShattered >= TEMPBUFFERVERTSHATTEREDSIZE - 4)
			CGlass::RenderShatteredPolys();

		alpha = 255;
		if (distToCamera > 30.0f)
			alpha = int32((1.0f - (distToCamera - 30.0f) * 4.0f / 40.0f) * 255);

		TempVertexBuffer[TempBufferVerticesStoredShattered + 0].SetRGBA(125, 125, 125, alpha >> 1);
		TempVertexBuffer[TempBufferVerticesStoredShattered + 1].SetRGBA(125, 125, 125, alpha >> 1);
		TempVertexBuffer[TempBufferVerticesStoredShattered + 2].SetRGBA(125, 125, 125, alpha >> 1);

		TempVertexBuffer[TempBufferVerticesStoredShattered + 0].SetU(
			CoorsWithTriangle[m_nTriIndex * 6 + 0] * 4.0f * m_fStep);
		TempVertexBuffer[TempBufferVerticesStoredShattered + 0].SetV(
			CoorsWithTriangle[m_nTriIndex * 6 + 1] * 4.0f * m_fStep);
		TempVertexBuffer[TempBufferVerticesStoredShattered + 1].SetU(
			CoorsWithTriangle[m_nTriIndex * 6 + 2] * 4.0f * m_fStep);
		TempVertexBuffer[TempBufferVerticesStoredShattered + 1].SetV(
			CoorsWithTriangle[m_nTriIndex * 6 + 3] * 4.0f * m_fStep);
		TempVertexBuffer[TempBufferVerticesStoredShattered + 2].SetU(
			CoorsWithTriangle[m_nTriIndex * 6 + 4] * 4.0f * m_fStep);
		TempVertexBuffer[TempBufferVerticesStoredShattered + 2].SetV(
			CoorsWithTriangle[m_nTriIndex * 6 + 5] * 4.0f * m_fStep);

		TempVertexBuffer[TempBufferVerticesStoredShattered + 0].SetPos(v0.x, v0.y, v0.z);
		TempVertexBuffer[TempBufferVerticesStoredShattered + 1].SetPos(v1.x, v1.y, v1.z);
		TempVertexBuffer[TempBufferVerticesStoredShattered + 2].SetPos(v2.x, v2.y, v2.z);

		TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 0] =
			TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 0;
		TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 1] =
			TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 1;
		TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 2] =
			TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 2;
		TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 3] =
			TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 0;
		TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 4] =
			TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 2;
		TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 5] =
			TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 1;

		REPLAY(ReplayPart(((uintptr)this ^ (uintptr)m_nTimer << 16) + 1,
			TempBufferIndicesStoredShattered - TEMPBUFFERINDEXSHATTEREDOFFSET, 1);)
		TempBufferIndicesStoredShattered += 6;
		TempBufferVerticesStoredShattered += 3;
	}
}

void
CGlass::GeneratePanesForWindow(uint32 type, CVector pos, CVector up, CVector right, CVector speed, CVector center,
	float moveSpeed, bool cracked, bool explosion, int32 stepmul, bool carGlass)
{
	float upLen = up.Magnitude();
	float rightLen = right.Magnitude();

	int32 minSteps = 1, maxSteps = 3;
	uint32 ysteps = (int32)MaxOp(upLen + 0.75f, minSteps);
	uint32 xsteps = (int32)MaxOp(rightLen + 0.75f, minSteps);
	ysteps *= stepmul;
	xsteps *= stepmul;
	ysteps = MinOp(ysteps, maxSteps);
	xsteps = MinOp(xsteps, maxSteps);

	if (explosion) {
		ysteps = MinOp(ysteps, minSteps);
		xsteps = MinOp(xsteps, minSteps);
	}

	float upScl = upLen / float(ysteps);
	float rightScl = rightLen / float(xsteps);

	bool bZFound;
	float groundZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &bZFound);
	if (!bZFound)
		groundZ = pos.z - 2.0f;

	for (uint32 y = 0; y < ysteps; y++) {
		for (uint32 x = 0; x < xsteps; x++) {
			float stepy = float(y) * upLen / float(ysteps);
			float stepx = float(x) * rightLen / float(xsteps);

			for (uint32 i = 0; i < NUM_GLASSTRIANGLES; i++) {
				CFallingGlassPane *pane = FindFreePane();
				if (pane) {
					pane->m_nTriIndex = i;

					pane->rx = right.x * rightScl / rightLen;
					pane->ry = right.y * rightScl / rightLen;
					pane->rz = right.z * rightScl / rightLen;
					pane->ux = up.x * upScl / upLen;
					pane->uy = up.y * upScl / upLen;
					pane->uz = up.z * upScl / upLen;

					CVector fwd, dist;
					fwd = CrossProduct(pane->GetRight(), pane->GetUp());
					fwd.Normalise();
					pane->fx = fwd.x;
					pane->fy = fwd.y;
					pane->fz = fwd.z;

					pane->px = pos.x + (stepy + upScl * CentersWithTriangle[i * 2 + 1]) * (up.x / upLen) +
						(stepx + rightScl * CentersWithTriangle[i * 2 + 0]) * (right.x / rightLen);
					pane->py = pos.y + (stepy + upScl * CentersWithTriangle[i * 2 + 1]) * (up.y / upLen) +
						(stepx + rightScl * CentersWithTriangle[i * 2 + 0]) * (right.y / rightLen);
					pane->pz = pos.z + (stepy + upScl * CentersWithTriangle[i * 2 + 1]) * (up.z / upLen) +
						(stepx + rightScl * CentersWithTriangle[i * 2 + 0]) * (right.z / rightLen);

					float randx = float((CGeneral::GetRandomNumber() & 127) - 64) * 0.0015f;
					float randy = float((CGeneral::GetRandomNumber() & 127) - 64) * 0.0015f;
					pane->m_vecMoveSpeed = speed + CVector(randx, randy, 0.0f);

					if (moveSpeed > 0.0001f) {
						dist = pane->GetPosition() - center;
						if (dist.MagnitudeSqr() > 0.0001f)
							dist.Normalise();
						else
							dist = CVector(1.0f, 0.0f, 0.0f);
						pane->m_vecMoveSpeed += moveSpeed * dist;
					}

					float turnx = float((CGeneral::GetRandomNumber() & 127) - 64) * 0.002f;
					float turny = float((CGeneral::GetRandomNumber() & 127) - 64) * 0.002f;
					float turnz = float((CGeneral::GetRandomNumber() & 127) - 64) * 0.002f;
					pane->m_vecTurn = CVector(turnx, turny, turnz);

					switch (type) {
					case 0:
					case 2: pane->m_nTimer = CTimer::GetTimeInMilliseconds(); break;
					case 1: {
						float dist = (pane->GetPosition() - center).Magnitude();
						pane->m_nTimer = uint32(CTimer::GetTimeInMilliseconds() + dist * 100.0f);
						break;
					}
					}

					pane->m_fGroundZ = groundZ;
					pane->m_bShattered = cracked;
					pane->m_fStep = upLen / float(ysteps);
					pane->m_bCarGlass = carGlass;
					pane->m_bActive = true;
				}
			}
		}
	}
}

void
CGlass::AskForObjectToBeRenderedInGlass(CEntity *entity)
{
	if (NumGlassEntities < NUM_GLASSENTITIES - 1)
		apEntitiesToBeRendered[NumGlassEntities++] = entity;
}

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
static inline void
GetTrianglePoints(const CColModel *col, int32 i, CVector &a, CVector &b, CVector &c) // name ours
{
	const CColTriangle &tri = col->triangles[i];
	const CompressedVector *verts = col->vertices;
	GetVertex(verts, tri.a).Get(a);
	GetVertex(verts, tri.b).Get(b);
	GetVertex(verts, tri.c).Get(c);
}

inline void
GetTrianglePoints(
	const CompressedVector *verts, const CColTriangle &tri, CVector &a, CVector &b, CVector &c) // name ours
{
	GetVertex(verts, tri.a).Get(a);
	GetVertex(verts, tri.b).Get(b);
	GetVertex(verts, tri.c).Get(c);
}

void
CGlass::RenderEntityInGlass(CEntity *entity)
{
	CObject *object = (CObject *)entity;

	if (object->bGlassBroken)
		return;

	CVector fwdNorm;
	float distToCamera = (TheCamera.GetPosition() - object->GetPosition()).Magnitude();
	if (distToCamera > 40.0f)
		return;

	fwdNorm = object->GetForward();
	fwdNorm.Normalise();
	uint8 alpha = CalcAlphaWithNormal(&fwdNorm); // not used here, as in Vice City
	if (distToCamera > 30.0f)
		alpha = int32((1.0f - (distToCamera - 30.0f) * 4.0f / 40.0f) * alpha);

	//! MAYBE: a variable for the table is needed for the match
	CBaseModelInfo **models = CModelInfo::ms_modelInfoPtrs;
	CColModel *col = models[object->GetModelIndex()]->GetColModel();
	if (col->numTriangles >= 2) {
		CVector v[6];
		GetTrianglePoints(col, 0, v[0], v[1], v[2]);
		GetTrianglePoints(col, 1, v[3], v[4], v[5]);
		for (int i = 0; i < 6; i++)
			v[i] = *object * v[i];

		if (object->bGlassCracked) {
			alpha = 60;
			if (distToCamera > 30.0f)
				alpha = int32((1.0f - (distToCamera - 30.0f) * 4.0f / 40.0f) * alpha);

			if (TempBufferIndicesStoredShattered >= TEMPBUFFERINDEXSHATTEREDSIZE - 13 ||
				TempBufferVerticesStoredShattered >= TEMPBUFFERVERTSHATTEREDSIZE - 5)
				RenderShatteredPolys();

			TempVertexBuffer[TempBufferVerticesStoredShattered + 0].SetU(0.0f);
			TempVertexBuffer[TempBufferVerticesStoredShattered + 0].SetV(0.0f);
			TempVertexBuffer[TempBufferVerticesStoredShattered + 1].SetU(8.0f);
			TempVertexBuffer[TempBufferVerticesStoredShattered + 1].SetV(0.0f);
			TempVertexBuffer[TempBufferVerticesStoredShattered + 2].SetU(0.0f);
			TempVertexBuffer[TempBufferVerticesStoredShattered + 2].SetV(8.0f);
			TempVertexBuffer[TempBufferVerticesStoredShattered + 3].SetU(8.0f);
			TempVertexBuffer[TempBufferVerticesStoredShattered + 3].SetV(8.0f);
			TempVertexBuffer[TempBufferVerticesStoredShattered + 4].SetU(0.0f);
			TempVertexBuffer[TempBufferVerticesStoredShattered + 4].SetV(8.0f);
			TempVertexBuffer[TempBufferVerticesStoredShattered + 5].SetU(8.0f);
			TempVertexBuffer[TempBufferVerticesStoredShattered + 5].SetV(0.0f);

			for (int i = 0; i < 6; i++) {
				TempVertexBuffer[TempBufferVerticesStoredShattered + i].SetPos(v[i].x, v[i].y, v[i].z);
				TempVertexBuffer[TempBufferVerticesStoredShattered + i].SetRGBA(120, 120, 120, alpha >> 1);
			}

			TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 0] =
				TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 0;
			TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 1] =
				TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 1;
			TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 2] =
				TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 2;
			TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 3] =
				TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 3;
			TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 4] =
				TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 4;
			TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 5] =
				TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 5;
			TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 6] =
				TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 0;
			TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 7] =
				TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 2;
			TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 8] =
				TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 1;
			TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 9] =
				TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 3;
			TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 10] =
				TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 5;
			TempBufferRenderIndexList[TempBufferIndicesStoredShattered + 11] =
				TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET + 4;

			REPLAY(ReplayPart((uintptr)object, TempBufferIndicesStoredShattered - TEMPBUFFERINDEXSHATTEREDOFFSET, 1);)
			TempBufferIndicesStoredShattered += 12;
			TempBufferVerticesStoredShattered += 6;
		}

		if (TempBufferIndicesStoredReflection >= TEMPBUFFERINDEXREFLECTIONSIZE - 13 ||
			TempBufferVerticesStoredReflection >= TEMPBUFFERVERTREFLECTIONSIZE - 5)
			RenderReflectionPolys();

		alpha = 20;
		if (distToCamera > 30.0f)
			alpha = int32((1.0f - (distToCamera - 30.0f) * 4.0f / 40.0f) * alpha);

		float v_ = 2.0f * TheCamera.GetForward().z * 0.2f;
		float FwdAngle = CGeneral::GetATanOfXY(TheCamera.GetForward().x, TheCamera.GetForward().y);
		float u_ = FwdAngle / TWOPI;
		u_ += float(object->m_randomSeed & 15) * 0.02f;
		TempVertexBuffer[TempBufferVerticesStoredReflection + 0].SetU(u_);
		TempVertexBuffer[TempBufferVerticesStoredReflection + 0].SetV(v_);
		TempVertexBuffer[TempBufferVerticesStoredReflection + 1].SetU(u_ + 0.2f);
		TempVertexBuffer[TempBufferVerticesStoredReflection + 1].SetV(v_);
		TempVertexBuffer[TempBufferVerticesStoredReflection + 2].SetU(u_);
		TempVertexBuffer[TempBufferVerticesStoredReflection + 2].SetV(v_ + 0.2f);
		TempVertexBuffer[TempBufferVerticesStoredReflection + 3].SetU(u_ + 0.2f);
		TempVertexBuffer[TempBufferVerticesStoredReflection + 3].SetV(v_ + 0.2f);
		TempVertexBuffer[TempBufferVerticesStoredReflection + 4].SetU(u_);
		TempVertexBuffer[TempBufferVerticesStoredReflection + 4].SetV(v_ + 0.2f);
		TempVertexBuffer[TempBufferVerticesStoredReflection + 5].SetU(u_ + 0.2f);
		TempVertexBuffer[TempBufferVerticesStoredReflection + 5].SetV(v_);

		for (int i = 0; i < 6; i++) {
			TempVertexBuffer[TempBufferVerticesStoredReflection + i].SetRGBA(120, 120, 120, alpha >> 1);
			TempVertexBuffer[TempBufferVerticesStoredReflection + i].SetPos(v[i].x, v[i].y, v[i].z);
		}

		TempBufferRenderIndexList[TempBufferIndicesStoredReflection + 0] =
			TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET + 0;
		TempBufferRenderIndexList[TempBufferIndicesStoredReflection + 1] =
			TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET + 1;
		TempBufferRenderIndexList[TempBufferIndicesStoredReflection + 2] =
			TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET + 2;
		TempBufferRenderIndexList[TempBufferIndicesStoredReflection + 3] =
			TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET + 3;
		TempBufferRenderIndexList[TempBufferIndicesStoredReflection + 4] =
			TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET + 4;
		TempBufferRenderIndexList[TempBufferIndicesStoredReflection + 5] =
			TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET + 5;
		TempBufferRenderIndexList[TempBufferIndicesStoredReflection + 6] =
			TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET + 0;
		TempBufferRenderIndexList[TempBufferIndicesStoredReflection + 7] =
			TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET + 2;
		TempBufferRenderIndexList[TempBufferIndicesStoredReflection + 8] =
			TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET + 1;
		TempBufferRenderIndexList[TempBufferIndicesStoredReflection + 9] =
			TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET + 3;
		TempBufferRenderIndexList[TempBufferIndicesStoredReflection + 10] =
			TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET + 5;
		TempBufferRenderIndexList[TempBufferIndicesStoredReflection + 11] =
			TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET + 4;

		TempBufferIndicesStoredReflection += 12;
		TempBufferVerticesStoredReflection += 6;
	}
}

int32
CGlass::CalcAlphaWithNormal(
	CVector *normal) // the calculation of Vice City has become a constant; it still reserves its 0x50 bytes
{
	CVector unused1, unused2, unused3, unused4, unused5; //! GUESS: unused, inferred from the size of the frame
	return 245;
}

void
CGlass::RenderHiLightPolys()
{
	if (TempBufferVerticesStoredHiLight != TEMPBUFFERVERTHILIGHTOFFSET) {
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpShadowExplosionTex));
		if (Draw3DBegin(TempVertexBuffer, TempBufferVerticesStoredHiLight, nil, 1)) {
			Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStoredHiLight);
			Draw3DEnd();
		}
		REPLAY(ReplayPart(0, 0, 0);)
		TempBufferIndicesStoredHiLight = TEMPBUFFERINDEXHILIGHTOFFSET;
		TempBufferVerticesStoredHiLight = TEMPBUFFERVERTHILIGHTOFFSET;
	}
}

void
CGlass::RenderShatteredPolys()
{
	if (TempBufferVerticesStoredShattered != TEMPBUFFERVERTSHATTEREDOFFSET) {
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpCarSplashRaster[2]);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		REPLAY(ReplayPartList(1);)
		if (Draw3DBegin(&TempVertexBuffer[TEMPBUFFERVERTSHATTEREDOFFSET],
				TempBufferVerticesStoredShattered - TEMPBUFFERVERTSHATTEREDOFFSET, nil, 1)) {
			Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, &TempBufferRenderIndexList[TEMPBUFFERINDEXSHATTEREDOFFSET],
				TempBufferIndicesStoredShattered - TEMPBUFFERINDEXSHATTEREDOFFSET);
			Draw3DEnd();
		}
		REPLAY(ReplayPartList(0); ReplayPart(0, 0, 1);)
		TempBufferIndicesStoredShattered = TEMPBUFFERINDEXSHATTEREDOFFSET;
		TempBufferVerticesStoredShattered = TEMPBUFFERVERTSHATTEREDOFFSET;
	}
}

void
CGlass::RenderReflectionPolys()
{
	if (TempBufferVerticesStoredReflection != TEMPBUFFERVERTREFLECTIONOFFSET) {
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpShadowHeadLightsTex));
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		if (Draw3DBegin(&TempVertexBuffer[TEMPBUFFERVERTREFLECTIONOFFSET],
				TempBufferVerticesStoredReflection - TEMPBUFFERVERTREFLECTIONOFFSET, nil, 1)) {
			Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, &TempBufferRenderIndexList[TEMPBUFFERINDEXREFLECTIONOFFSET],
				TempBufferIndicesStoredReflection - TEMPBUFFERINDEXREFLECTIONOFFSET);
			Draw3DEnd();
		}
		TempBufferIndicesStoredReflection = TEMPBUFFERINDEXREFLECTIONOFFSET;
		TempBufferVerticesStoredReflection = TEMPBUFFERVERTREFLECTIONOFFSET;
	}
}

void
CGlass::WindowRespondsToCollision(CEntity *entity, float amount, CVector speed, CVector point, bool explosion)
{
	CObject *object = (CObject *)entity;
	CVector v[4];

	if (object->bGlassBroken)
		return;

	object->bGlassCracked = true;

	CColModel *col = object->GetColModel();
	if (col->numTriangles == 2) {
		col->vertices[0].Get(v[0]);
		col->vertices[1].Get(v[1]);
		col->vertices[2].Get(v[2]);
		col->vertices[3].Get(v[3]);

		float minx = Min(Min(v[0].x, v[1].x), Min(v[2].x, v[3].x));
		float maxx = Max(Max(v[0].x, v[1].x), Max(v[2].x, v[3].x));
		float miny = Min(Min(v[0].y, v[1].y), Min(v[2].y, v[3].y));
		float maxy = Max(Max(v[0].y, v[1].y), Max(v[2].y, v[3].y));
		float minz = Min(Min(v[0].z, v[1].z), Min(v[2].z, v[3].z));
		float maxz = Max(Max(v[0].z, v[1].z), Max(v[2].z, v[3].z));

		CVector pa = *object * CVector(minx, miny, minz);
		CVector pb = *object * CVector(maxx, maxy, minz);

		if (amount > 300.0f) {
			PlayOneShotScriptObject(SCRIPT_SOUND_GLASS_BREAK_L, object->GetPosition());
			GeneratePanesForWindow(0, pa, CVector(0.0f, 0.0f, maxz - minz), pb - pa, speed, point, 0.1f,
				object->bGlassCracked, explosion, 1, false);
		} else {
			PlayOneShotScriptObject(SCRIPT_SOUND_GLASS_BREAK_S, object->GetPosition());
			GeneratePanesForWindow(1, pa, CVector(0.0f, 0.0f, maxz - minz), pb - pa, speed, point, 0.1f,
				object->bGlassCracked, explosion, 1, false);
		}
	}

	object->bGlassBroken = true;
	object->bIsVisible = false;
	object->bUsesCollision = false;
}

void
CGlass::WindowRespondsToSoftCollision(CEntity *entity, float amount)
{
	CObject *object = (CObject *)entity;

	if (object->bUsesCollision && amount > 50.0f && !object->bGlassCracked) {
		PlayOneShotScriptObject(SCRIPT_SOUND_GLASS_CRACK, object->GetPosition());
		object->bGlassCracked = true;
	}
}

void
CGlass::WasGlassHitByBullet(CEntity *entity, CVector point)
{
	CObject *object = (CObject *)entity;

	if (IsGlass(object->GetModelIndex())) {
		if (object->bUsesCollision && !object->bGlassCracked) {
			PlayOneShotScriptObject(SCRIPT_SOUND_GLASS_CRACK, object->GetPosition());
			object->bGlassCracked = true;
			WindowRespondsToCollision(object, 0.0f, CVector(0.0f, 0.0f, 0.0f), point, false);
		}
	}
}

void
CGlass::WindowRespondsToExplosion(CEntity *entity, CVector point)
{
	CObject *object = (CObject *)entity;

	if (object->bUsesCollision) {
		CVector distToGlass;
		distToGlass = object->GetPosition() - point;
		float fDistToGlass = distToGlass.Magnitude();

		if (fDistToGlass < 10.0f) {
			distToGlass *= 0.3f / fDistToGlass;
			WindowRespondsToCollision(object, 10000.0f, distToGlass, object->GetPosition(), true);
		} else {
			if (fDistToGlass < 30.0f)
				object->bGlassCracked = true;
		}
	}
}

void
CGlass::CarWindscreenShatters(CVehicle *vehicle, bool)
{
	CVector v[6];
	CVector planeNormal, vec1, vec2;
	float proj1[6];
	float proj2[6];

	CColModel *col = vehicle->GetColModel();
	if (col->numTriangles < 2)
		return;

	CColTriangle *tria = nil;
	CColTriangle *trib = nil;
	int16 triIndex = -1;
	for (int32 i = 0; i < col->numTriangles; i++) {
		if (col->triangles[i].surface == SURFACE_GLASS) {
			if (tria == nil) {
				tria = &col->triangles[i];
				triIndex = i;
			} else {
				trib = &col->triangles[i];
				break;
			}
		}
	}
	if (trib == nil)
		return;

	col->trianglePlanes[triIndex].GetNormal(planeNormal);
	planeNormal = Multiply3x3(*vehicle, planeNormal);

	vec1 = CrossProduct(vehicle->GetRight(), planeNormal);
	vec1.Normalise();
	vec2 = CrossProduct(planeNormal, vehicle->GetUp());
	vec2.Normalise();

	GetTrianglePoints(col->vertices, *tria, v[0], v[1], v[2]);
	GetTrianglePoints(col->vertices, *trib, v[3], v[4], v[5]);

	v[0] = *vehicle * v[0];
	v[1] = *vehicle * v[1];
	v[2] = *vehicle * v[2];
	v[3] = *vehicle * v[3];
	v[4] = *vehicle * v[4];
	v[5] = *vehicle * v[5];

	proj1[0] = DotProduct(v[0], vec1);
	proj2[0] = DotProduct(v[0], vec2);
	proj1[1] = DotProduct(v[1], vec1);
	proj2[1] = DotProduct(v[1], vec2);
	proj1[2] = DotProduct(v[2], vec1);
	proj2[2] = DotProduct(v[2], vec2);
	proj1[3] = DotProduct(v[3], vec1);
	proj2[3] = DotProduct(v[3], vec2);
	proj1[4] = DotProduct(v[4], vec1);
	proj2[4] = DotProduct(v[4], vec2);
	proj1[5] = DotProduct(v[5], vec1);
	proj2[5] = DotProduct(v[5], vec2);

	int32 originIndex = 0;
	float origin = proj1[0] + proj2[0];
	float max1 = proj1[0];
	float max2 = proj2[0];
	for (int16 i = 1; i < 6; i++) {
		float o = proj1[i] + proj2[i];
		if (o < origin) {
			origin = o;
			originIndex = i;
		}
		if (proj1[i] > max1)
			max1 = proj1[i];
		if (proj2[i] > max2)
			max2 = proj2[i];
	}

	max1 -= proj1[originIndex];
	max2 -= proj2[originIndex];

	GeneratePanesForWindow(2, v[originIndex], max1 * vec1, max2 * vec2, vehicle->m_vecMoveSpeed,
		v[originIndex] + (0.5f * max1) * vec1 + (0.5f * max2) * vec2, 0.1f, false, false, 2, true);

	PlayOneShotScriptObject(SCRIPT_SOUND_GLASS_BREAK_L, vehicle->GetPosition());
}

bool
CGlass::HasGlassBeenShatteredAtCoors(float x, float y, float z)
{
	CEntity *entity = nil;
	float dist = 20.0f;

	float left = x - 30.0f;
	float right = x + 30.0f;
	float top = y - 30.0f;
	float bottom = y + 30.0f;
	int32 nStartX = Max(GetSectorIndexX(left), 0);
	int32 nStartY = Max(GetSectorIndexY(top), 0);
	int32 nEndX = Min(GetSectorIndexX(right), NUMSECTORS_X - 1);
	int32 nEndY = Min(GetSectorIndexY(bottom), NUMSECTORS_Y - 1);

	CWorld::AdvanceCurrentScanCode();

	for (int32 ys = nStartY; ys <= nEndY; ys++) {
		for (int32 xs = nStartX; xs <= nEndX; xs++) {
			CSector *sector = CWorld::GetSector(xs, ys);
			FindWindowSectorList(sector->m_lists[ENTITYLIST_OBJECTS], &dist, &entity, x, y, z);
			FindWindowSectorList(sector->m_lists[ENTITYLIST_DUMMIES], &dist, &entity, x, y, z);
		}
	}

	if (entity) {
		if (entity->IsDummy())
			return false;
		return ((CObject *)entity)->bGlassBroken;
	}
	return false;
}

void
CGlass::FindWindowSectorList(CPtrList &list, float *dist, CEntity **entity, float x, float y, float z)
{
	CPtrNode *node = list.first;
	while (node) {
		CEntity *ent = (CEntity *)node->item;
		node = node->next;
		if (IsGlass(ent->GetModelIndex())) {
			if (ent->m_scanCode != CWorld::GetCurrentScanCode()) {
				ent->m_scanCode = CWorld::GetCurrentScanCode();
				float dst = Sqrt((x - ent->GetPosition().x) * (x - ent->GetPosition().x) +
					(y - ent->GetPosition().y) * (y - ent->GetPosition().y) +
					(z - ent->GetPosition().z) * (z - ent->GetPosition().z));
				if (dst < *dist) {
					*dist = dst;
					*entity = ent;
				}
			}
		}
	}
}

void
CGlass::BreakGlassPhysically(CVector pos, float radius)
{
	static uint32 breakTime = 0;

	CObjectPool *pool = CPools::GetObjectPool();
	int32 n = pool->GetSize();

	if (CTimer::GetTimeInMilliseconds() < breakTime + 1000)
		return;

	CColSphere sphere;
	sphere.radius = radius;
	sphere.surface.piece = 0;
	sphere.surface.type = 0;

	while (n--) {
		CObject *object = pool->GetSlot(n);
		if (object && IsGlass(object->GetModelIndex()) && object->bUsesCollision) {
			CColModel *col = object->GetColModel();
			if (col->numTriangles < 2)
				continue;

			bool hit = false;
			CMatrix &matrix = object->GetMatrix();
			CVector dist;
			dist = pos - matrix.GetPosition();
			sphere.center.x = DotProduct(dist, object->GetRight());
			sphere.center.y = DotProduct(dist, object->GetForward());
			sphere.center.z = DotProduct(dist, object->GetUp());

			CCollision::CalculateTrianglePlanes(col);
			for (int32 j = 0; j < col->numTriangles; j++)
				if (CCollision::TestSphereTriangle(sphere, col->vertices, col->triangles[j], col->trianglePlanes[j]))
					hit = true;

			if (hit) {
				breakTime = CTimer::GetTimeInMilliseconds();

				if (object->bGlassCracked) {
					CVector v[4];
					col->vertices[0].Get(v[0]);
					col->vertices[1].Get(v[1]);
					col->vertices[2].Get(v[2]);
					col->vertices[3].Get(v[3]);

					float minx = Min(Min(v[0].x, v[1].x), Min(v[2].x, v[3].x));
					float maxx = Max(Max(v[0].x, v[1].x), Max(v[2].x, v[3].x));
					float miny = Min(Min(v[0].y, v[1].y), Min(v[2].y, v[3].y));
					float maxy = Max(Max(v[0].y, v[1].y), Max(v[2].y, v[3].y));
					float minz = Min(Min(v[0].z, v[1].z), Min(v[2].z, v[3].z));
					float maxz = Max(Max(v[0].z, v[1].z), Max(v[2].z, v[3].z));

					CVector pa = *object * CVector(minx, miny, minz);
					CVector pb = *object * CVector(maxx, maxy, minz);

					PlayOneShotScriptObject(SCRIPT_SOUND_GLASS_BREAK_S, object->GetPosition());
					GeneratePanesForWindow(1, pa, CVector(0.0f, 0.0f, maxz - minz), pb - pa, CVector(0.0f, 0.0f, 0.0f),
						pos, 0.1f, object->bGlassCracked, false, 1, false);

					object->bGlassBroken = true;
					object->bIsVisible = false;
					object->bUsesCollision = false;
				} else {
					PlayOneShotScriptObject(SCRIPT_SOUND_GLASS_CRACK, object->GetPosition());
					object->bGlassCracked = true;
				}
			}
		}
	}
}

uint32 CGlass::NumGlassEntities;
CEntity *CGlass::apEntitiesToBeRendered[NUM_GLASSENTITIES];
CFallingGlassPane CGlass::aGlassPanes[NUM_GLASSPANES];

int32 TempBufferIndicesStoredHiLight;
int32 TempBufferVerticesStoredHiLight;
int32 TempBufferIndicesStoredShattered;
int32 TempBufferVerticesStoredShattered;
int32 TempBufferIndicesStoredReflection;
int32 TempBufferVerticesStoredReflection;

float CoorsWithTriangle[5 * 6] = {
	0.0f,
	0.0f,
	0.0f,
	1.0f,
	0.4f,
	0.5f,
	0.0f,
	1.0f,
	1.0f,
	1.0f,
	0.4f,
	0.5f,
	0.0f,
	0.0f,
	0.4f,
	0.5f,
	0.7f,
	0.0f,
	0.7f,
	0.0f,
	0.4f,
	0.5f,
	1.0f,
	1.0f,
	0.7f,
	0.0f,
	1.0f,
	1.0f,
	1.0f,
	0.0f,
}; // 0x3891C0
#ifdef LCS_PC // on the PS2 it is declared only: defined here it changes the static initialiser of this file
float CentersWithTriangle[5 * 2]; // 0x3F9620
#endif
