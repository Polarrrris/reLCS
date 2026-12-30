// CWaterLevel (Vice City: renderer/WaterLevel.cpp)
#include "waterlevel.h"
#include "camera.h"
#include "render.h"
#include "timer.h"
#include "clock.h"
#include "weather.h"
#include "timecycle.h"
#include "ZoneCull.h"
#include "general.h"
#include "particle.h"
#include "game.h"
#include "vehicle.h"
#include "modelinfo.h"
#include "entityext.h"
#include "texlist.h"
#include "occlusion.h"
#include "display.h"
#include "vumath.h"

// In the tables the parameter is a CVector by value; the code passes the address of the caller's variable without a copy, so in this file
// CVector had no copy constructor of its own. Likewise a CRGBA here is not aligned to 4 as in the other files.
#ifdef LCS_PC	// the table of the virtual functions is at the beginning of the objects: the real classes
#include "ferry.h"
#define gpFerryInst CFerry::mspInst
#else
class CFerry { public:
	uint8 unk_0[0x10]; CVector m_vecForward;	// 0x10
	const CVector &GetForward() const { return m_vecForward; }
};
struct CFerryManager {	// name ours: the object behind CFerry::mspInst
	uint8 unk_0[0x14]; CFerry *apFerrys[2];	// 0x14
	uint8 unk_1C[4]; uint16 nNumWakePoints[2];	// 0x20
	CVector2D avec2dWakePoints[2][64];	// 0x24
	float afWakePointLifeTime[2][64];	// 0x424
};
extern CFerryManager *gpFerryInst PC_NAME("_ZN6CFerry7mspInstE");	// CFerry::mspInst
#endif
// texture coordinates scale and offset. Names ours
#include "texturematrix.h"
void Draw3DPrimitive(uint32 type);
void DefinedState();
RslCamera *RslCameraGetCurrent(); RslNode *RslCameraGetNode(const RslCamera *camera); RslMatrix *RslNodeGetLTM(RslNode *node);


#ifndef LCS_PC	// volatileram.h has the same class; with it 25 instead of 11 instructions of WaterLevelInitialise2 are in another place
inline void *operator new(unsigned int, void *p) throw() { return p; }
extern "C" void *__builtin_new(uint32 size);
extern "C" void __builtin_delete(void *p);
// The callback list of the streaming memory. The original is an STLport vector of base::cCallBack1; only what push_back needs is written here.
class cVolatileCallBackBase { public:	// name ours
	int32 m_nRefs;	// 0x0
	cVolatileCallBackBase() : m_nRefs(0) {}
	virtual void Call(eVolatileCallbackState state);	// 0x4 vtable
	void Release() { if(--m_nRefs == 0) __builtin_delete(this); }
};
class cVolatileCallBackImpl : public cVolatileCallBackBase { public:	// base::cCallBack1::Impl<void, eVolatileCallbackState>
	void (*m_pFunc)(eVolatileCallbackState);	// 0x8
	cVolatileCallBackImpl(void (*func)(eVolatileCallbackState)) : m_pFunc(func) {}
	virtual void Call(eVolatileCallbackState state);
};
class cVolatileCallBack { public:	// base::cCallBack1<void, eVolatileCallbackState>
	cVolatileCallBackImpl *m_pImpl;
	cVolatileCallBack(void (*func)(eVolatileCallbackState)) : m_pImpl(new cVolatileCallBackImpl(func)) { if(m_pImpl) m_pImpl->m_nRefs++; }
	cVolatileCallBack(const cVolatileCallBack &other) : m_pImpl(other.m_pImpl) { if(m_pImpl) m_pImpl->m_nRefs++; }
	~cVolatileCallBack() { if(m_pImpl) m_pImpl->Release(); }
	void operator()(eVolatileCallbackState state) const { m_pImpl->Call(state); }
};
class cNodeAlloc { public: static void *Allocate(unsigned int size); static void Deallocate(void *p, unsigned int size); };	// STLport __node_alloc, names ours
struct cFalseType {};
template<class T> inline const T &StlMax(const T &a, const T &b) { return a < b ? b : a; }
template<class T> inline void Construct(T *p, const T &value) { new(p) T(value); }
template<class T> inline void Destroy(T *p) { p->~T(); }
template<class T> class cVector { public:
	T *m_pStart, *m_pFinish;	// 0x0, 0x4
	struct tEnd { uint8 alloc; T *data; } m_end;	// 0x8, 0xC
	uint32 size() const { return uint32(m_pFinish - m_pStart); }
	static void *NodeAllocate(uint32 bytes) { return bytes > 256 ? __builtin_new(bytes) : cNodeAlloc::Allocate(bytes); }
	static T *allocate(uint32 n)
	{
		return n != 0 ? (T*)NodeAllocate(n * sizeof(T)) : 0;
	}
	static void deallocate(T *p, uint32 n)
	{
		if(p){
			uint32 bytes = n * sizeof(T);
			if(bytes > 256)
				__builtin_delete(p);
			else
				cNodeAlloc::Deallocate(p, bytes);
		}
	}
	static T *UninitializedCopy(T *first, T *last, T *result)
	{
		T *cur = result;
		for(; first != last; ++first, ++cur)
			Construct(cur, *first);
		return cur;
	}
	static T *UninitializedFill(T *first, uint32 n, const T &x)
	{
		T *cur = first;
		for(; n > 0; --n, ++cur)
			Construct(cur, x);
		return cur;
	}
	static void DestroyAux(T *first, T *last) { for(; first != last; ++first) Destroy(first); }
	static void DestroyRange(T *first, T *last) { DestroyAux(first, last); }
	void Clear() { DestroyRange(m_pStart, m_pFinish); deallocate(m_pStart, m_end.data - m_pStart); }
	void Set(T *start, T *finish, T *end) { m_pStart = start; m_pFinish = finish; m_end.data = end; }
	void InsertOverflow(T *position, const T &x, uint32 fillLen)
	{
		const uint32 oldSize = size();
		const uint32 len = oldSize + StlMax(oldSize, fillLen);
		T *newStart = allocate(len);
		T *newFinish = newStart;
		newFinish = UninitializedCopy(m_pStart, position, newStart);
		if(fillLen == 1){
			Construct(newFinish, x);
			++newFinish;
		}else
			newFinish = UninitializedFill(newFinish, fillLen, x);
		Clear();
		Set(newStart, newFinish, newStart + len);
	}
	void push_back(const T &x)
	{
		T *&finish = m_pFinish;
		if(m_pFinish != m_end.data){
			Construct(m_pFinish, x);
			++m_pFinish;
		}else
			InsertOverflow(finish, x, 1);
	}
};
class cVolatileRam { public:
	static cVolatileRam msInstance;
	static cVolatileRam &Instance() { return msInstance; }
	uint8 unk_0[0x130];
	int32 m_nLocked;	// 0x130, name ours
	uint32 unk_134;
	cVector<cVolatileCallBack> m_callBacks;	// 0x138
	void AddCallBack(const cVolatileCallBack &callBack) { m_callBacks.push_back(callBack); if(m_nLocked) callBack(VOLATILE_SUSPEND); }	// name ours
};
#else
#include "volatileram.h"
#endif
static RslTexture *gpWaterTex = nil, *gpWaterEnvTex = nil, *gpWaterWakeTex = nil;

WaterBlock *CWaterLevel::msWavyWaterModel = nil;
CNoise *gpWaterNoise = nil;	// name ours
CWaterLevel *CWaterLevel::mspInst = nil;
RslPixelData *gpWaterPixelData = nil, *gpWaterEnvPixelData = nil, *gpWaterWakePixelData = nil;
uint8 CWaterLevel::m_nRenderWaterLayers = 0;
int32 CWaterLevel::mRecentlyRenderedWavySector = 0;
bool CWaterLevel::mbIncrementedRecentlyRenderedWavySector = false;
float TEXTURE_ADDU = 0.0f, TEXTURE_ADDV = 0.0f;
float _TEXTURE_WAKE_ADDU = 0.0f, _TEXTURE_WAKE_ADDV = 0.0f;
float _fWaterZOffset = 0.6f;
bool CWaterLevel::WavesCalculatedThisFrame;
WaterBlock *CWaterLevel::msWaterModel[4];

int32 gnWaterVolatile1 = 0, gnWaterVolatile3 = 0, gnWaterVolatile4 = 0; extern int32 gnWaterVolatile2;	// 3d5580, 3d5584, 3d558c, 3d5590; not known what they are

float fEnvScale = 0.5f;		// names from Vice City, matched by use
float fWave2Ampl = 0.1f;
float fNormMult = 2.0f;
float fNormMultB = 1.0f;
float fNormalDirectionScalar1 = 2.0f;
float fNormalDirectionScalar2 = 1.0f;
float fNoiseNormalScale = 0.2f;	// this and the following: names ours
float fNoiseUVScale = 0.0125f;
float fNoisePersistence = 0.8f;
float fWaterLightA = 96.0f, fWaterLightB = 10.0f, fWaterLightC = 90.0f;
int32 gbWakeStrips = 1;		// name ours
extern int32 unk_3D7C44;

float aAlphaFade[5] = { 0.0f, 0.8f, 0.2f, 0.8f, 0.0f };

void
CWaterLevel::CreateWavyElement()
{
	float step = 2.0f;
	float uvStep = 1.0f/16.0f;
	msWavyWaterModel = new WaterBlock(17, 17, 100, true);
	gpWaterNoise = new CNoise(3, 3, RandomFunc, 0.25f);

	for(int32 n = 0; n < 2; n++){
		float y = 0.0f, v = 0.0f;
		msWavyWaterModel->BeginVertices();
		for(int32 j = 0; j < 17; j++, y += step, v += uvStep){
			float x = 0.0f, u = 0.0f;
			for(int32 i = 0; i < 17; i++, x += step, u += uvStep){
				msWavyWaterModel->SelectVertex(i, j);
				msWavyWaterModel->SetPosition(x, y, 0.0f);
				msWavyWaterModel->SetUV(u, v);
				msWavyWaterModel->SetNormal(0.0f, 1.0f, 0.0f);
			}
		}
		msWavyWaterModel->EndVertices();
		msWavyWaterModel->FlipBuffers();
	}
	CVuVector min(0.0f, 0.0f, -10.0f, 0.0f);
	CVuVector max(32.0f, 32.0f, 10.0f, 0.0f);
	msWavyWaterModel->SetBoundingBox((CVector&)min, (CVector&)max);

	msWaterModel[0] = new WaterBlock(2, 2, 150, false);
	msWaterModel[1] = new WaterBlock(2, 2, 200, false);
	msWaterModel[2] = new WaterBlock(2, 2, 150, false);
	msWaterModel[3] = new WaterBlock(2, 2, 50, false);
	int32 size = 32;
	for(int32 m = 0; m < 4; m++){
		float scale = size / SMALL_SECTOR_SIZE;
		for(int32 n = 0; n < 2; n++){
			msWaterModel[m]->BeginVertices();
			for(int32 i = 0; i < 2; i++)
				for(int32 j = 0; j < 2; j++){
					msWaterModel[m]->SelectVertex(i, j);
					msWaterModel[m]->SetPosition(i * size, j * size, 0.0f);
					msWaterModel[m]->SetUV(i * scale, j * scale);
				}
			msWaterModel[m]->EndVertices();
			msWaterModel[m]->FlipBuffers();
		}
		CVuVector min(0.0f, 0.0f, -1.2f, 1.0f);
		CVuVector max(size, size, 1.2f, 1.0f);
		msWaterModel[m]->SetBoundingBox((CVector&)min, (CVector&)max);
		size *= 2;
	}
}

#define WATER_TO_SMALL_SECTOR(x) ((x) / SMALL_SECTOR_SIZE)
#define WATER_TO_HUGE_SECTOR(x) ((x) / HUGE_SECTOR_SIZE)
#define WATER_TWOPI 6.283f	// 2 * 3.1415, not the TWOPI of the other files
#define WATER_ANGLE ((CTimer::GetTimeInMilliseconds() & 4095) * (WATER_TWOPI / 4096.0f))

bool
CWaterLevel::GetWaterLevel(float fX, float fY, float fZ, float *pfOutLevel, bool bDontCheckZ)
{
	int32 x = WATER_TO_SMALL_SECTOR(fX + WATER_OFFSET);
	int32 y = WATER_TO_SMALL_SECTOR(fY + WATER_OFFSET);

	if(mspInst->aWaterFineBlockList[x][y] == NO_WATER)
		return false;

	*pfOutLevel = mspInst->ms_aWaterZs[mspInst->aWaterFineBlockList[x][y]];

	float fAngle = WATER_ANGLE;
	float fWave = Sin(fAngle + (fX + WATER_OFFSET - x * SMALL_SECTOR_SIZE + (fY + WATER_OFFSET - y * SMALL_SECTOR_SIZE)) * (WATER_TWOPI / SMALL_SECTOR_SIZE));
	float fWindFactor = CWeather::WindClipped * 0.4f + 0.2f;
	*pfOutLevel += fWindFactor * fWave;

	if(!bDontCheckZ && *pfOutLevel - fZ > 3.0f){
		*pfOutLevel = 0.0f;
		return false;
	}
	return true;
}

bool
CWaterLevel::GetWaterLevelNoWaves(float fX, float fY, float fZ, float *pfOutLevel)
{
	if(mspInst == nil){
		DebugPrintf("ANDYG: MOVE THE WATER INIT BACK\n");
		*pfOutLevel = 0.0f;
		return false;
	}
	int32 x = WATER_TO_SMALL_SECTOR(fX + WATER_OFFSET);
	int32 y = WATER_TO_SMALL_SECTOR(fY + WATER_OFFSET);
	if(mspInst->aWaterFineBlockList[x][y] == NO_WATER)
		return false;
	*pfOutLevel = mspInst->ms_aWaterZs[mspInst->aWaterFineBlockList[x][y]];
	return true;
}

CVector
CWaterLevel::GetWaterNormal(float fX, float fY)
{
	CVector norm;
	float fAngle = WATER_ANGLE;
	int32 x = WATER_TO_SMALL_SECTOR(fX + WATER_OFFSET);
	int32 y = WATER_TO_SMALL_SECTOR(fY + WATER_OFFSET);
	float fWave = fAngle + (fY + WATER_OFFSET - y * SMALL_SECTOR_SIZE + (fX + WATER_OFFSET - x * SMALL_SECTOR_SIZE)) * (WATER_TWOPI / SMALL_SECTOR_SIZE);

	CVector vA, vB;
	vA.x = 1.0f; vA.y = 0.0f;
	float fCos = Cos(fWave) * (WATER_TWOPI / SMALL_SECTOR_SIZE);
	vA.z = (CWeather::WindClipped * 0.4f + 0.2f) * fCos;
	vB.x = 0.0f; vB.y = 1.0f;
	fCos = Cos(fWave) * (WATER_TWOPI / SMALL_SECTOR_SIZE);
	vB.z = (CWeather::WindClipped * 0.4f + 0.2f) * fCos;

	norm = CrossProduct(vA, vB);
	norm.Normalise();
	return norm;
}

int32 CWaterLevel::NearWater() { return mRecentlyRenderedWavySector; }

inline float
_GetWaterDrawDist()
{
	if(TheCamera.GetPosition().z < 15.0f) return 1200.0f;
	if(TheCamera.GetPosition().z > 60.0f) return 2000.0f;
	return (TheCamera.GetPosition().z - 15.0f) * 800.0f / 45.0f + 1200.0f;
}

inline void
_GetCamBounds(bool *bUseCamStartY, bool *bUseCamEndY, bool *bUseCamStartX, bool *bUseCamEndX)
{
	if(TheCamera.GetMatrix().GetForward().z > -0.8f){
		if(Abs(TheCamera.GetMatrix().GetForward().y) < Abs(TheCamera.GetMatrix().GetForward().x)){
			if(TheCamera.GetMatrix().GetForward().x > 0.0f)
				*bUseCamStartX = true;
			else
				*bUseCamEndX = true;
		}else{
			if(TheCamera.GetMatrix().GetForward().y > 0.0f)
				*bUseCamStartY = true;
			else
				*bUseCamEndY = true;
		}
	}
}

inline void
BeginWaterBlock(int32 model, const CRGBA &colour)
{
	CWaterLevel::msWaterModel[model]->SetAlphaRef(255);
	CWaterLevel::msWaterModel[model]->SetColour((colour.a << 24) + (colour.b << 16) + (colour.g << 8) | colour.r);
	CWaterLevel::msWaterModel[model]->Begin();
}

inline void
UpdateFlatWaterUVs(int32 first, int32 last)
{
	for(int32 m = first; m < last; m++){
		CWaterLevel::msWaterModel[m]->BeginVertices();
		float scale = (32 << m) / SMALL_SECTOR_SIZE;
		for(int32 i = 0; i < 2; i++)
			for(int32 j = 0; j < 2; j++){
				CWaterLevel::msWaterModel[m]->SelectVertex(i, j);
				CWaterLevel::msWaterModel[m]->SetUV(i * scale + TEXTURE_ADDU, j * scale + TEXTURE_ADDV);
			}
		CWaterLevel::msWaterModel[m]->EndVertices();
		CWaterLevel::msWaterModel[m]->End();
		CWaterLevel::msWaterModel[m]->FlipBuffers();
	}
}

void
CWaterLevel::RenderWater()
{
	if(mRecentlyRenderedWavySector > 0)
		mRecentlyRenderedWavySector--;
	mbIncrementedRecentlyRenderedWavySector = false;

	if(!CGame::CanSeeWaterFromCurrArea())
		return;

	float windAddUV = CWeather::WindClipped * 0.0005f + 0.0006f;
	float fAngle = WATER_ANGLE;

	if(!CTimer::m_UserPause && !CTimer::m_CodePause){
		TEXTURE_ADDU += windAddUV;
		TEXTURE_ADDV += windAddUV;
		_TEXTURE_WAKE_ADDU -= windAddUV + Sin(fAngle) * 0.0003f;
		_TEXTURE_WAKE_ADDV += windAddUV + Cos(fAngle * 0.7f) * 0.0003f;
	}
	if(_TEXTURE_WAKE_ADDU <= 0.0f)
		_TEXTURE_WAKE_ADDU = 1.0f;
	if(_TEXTURE_WAKE_ADDV >= 1.0f)
		_TEXTURE_WAKE_ADDV = 0.0f;
	if(TEXTURE_ADDU >= 1.0f)
		TEXTURE_ADDU = 0.0f;
	if(TEXTURE_ADDV >= 1.0f)
		TEXTURE_ADDV = 0.0f;

	uint8 red = pTimeCycle->m_fCurrentWaterRed;
	uint8 green = pTimeCycle->m_fCurrentWaterGreen;
	uint8 blue = pTimeCycle->m_fCurrentWaterBlue;
	uint32 color = red | (green << 8) | (blue << 16) | 0xFF000000;

	TempBufferVerticesStored = 0;
	TempBufferIndicesStored = 0;
	WavesCalculatedThisFrame = false;

	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void*)1);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void*)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void*)rslBLENDZERO);

	float fHugeSectorMaxRenderDist = _GetWaterDrawDist();
	float fHugeSectorMaxRenderDistSqr = SQR(fHugeSectorMaxRenderDist);

	float fCamX = TheCamera.GetPosition().x;
	float fCamY = TheCamera.GetPosition().y;

	int32 nStartX = WATER_TO_HUGE_SECTOR(fCamX - fHugeSectorMaxRenderDist + WATER_OFFSET);
	int32 nEndX   = WATER_TO_HUGE_SECTOR(fCamX + fHugeSectorMaxRenderDist + WATER_OFFSET) + 1.0f;
	int32 nStartY = WATER_TO_HUGE_SECTOR(fCamY - fHugeSectorMaxRenderDist + WATER_OFFSET);
	int32 nEndY   = WATER_TO_HUGE_SECTOR(fCamY + fHugeSectorMaxRenderDist + WATER_OFFSET) + 1.0f;

	nStartX = Min(Max(nStartX, 0), MAX_HUGE_SECTORS - 1);
	nEndX   = Min(Max(nEndX, 0), MAX_HUGE_SECTORS - 1);
	nStartY = Min(Max(nStartY, 0), MAX_HUGE_SECTORS - 1);
	nEndY   = Min(Max(nEndY, 0), MAX_HUGE_SECTORS - 1);

	CRGBA blockColour(color, color >> 8, color >> 16, color >> 24);
	blockColour.r /= 2;
	blockColour.g /= 2;
	blockColour.b /= 2;
	blockColour.a /= 2;
	for(int32 i = 2; i < 4; i++)
		BeginWaterBlock(i, blockColour);

	float fCentreX, fCentreY, fDist;
	for(int32 x = nStartX; x <= nEndX; x++){
		for(int32 y = nStartY; y <= nEndY; y++){
			if(!(mspInst->aWaterBlockList[2*x+0][2*y+0] & NO_WATER) || !(mspInst->aWaterBlockList[2*x+1][2*y+0] & NO_WATER) ||
			   !(mspInst->aWaterBlockList[2*x+0][2*y+1] & NO_WATER) || !(mspInst->aWaterBlockList[2*x+1][2*y+1] & NO_WATER)){
				float fX = (x - 16) * HUGE_SECTOR_SIZE;
				float fY = (y - 16) * HUGE_SECTOR_SIZE;
				fCentreX = fX + HUGE_SECTOR_SIZE/2;
				fCentreY = fY + HUGE_SECTOR_SIZE/2;
				fDist = SQR(fCamX - fCentreX) + SQR(fCamY - fCentreY);

				if(fHugeSectorMaxRenderDistSqr >= fDist){
					WavesCalculatedThisFrame = true;

					float fZ;
					if(!(mspInst->aWaterBlockList[2*x+0][2*y+0] & NO_WATER))
						fZ = mspInst->ms_aWaterZs[mspInst->aWaterBlockList[2*x+0][2*y+0]];
					if(!(mspInst->aWaterBlockList[2*x+1][2*y+0] & NO_WATER))
						fZ = mspInst->ms_aWaterZs[mspInst->aWaterBlockList[2*x+1][2*y+0]];
					if(!(mspInst->aWaterBlockList[2*x+0][2*y+1] & NO_WATER))
						fZ = mspInst->ms_aWaterZs[mspInst->aWaterBlockList[2*x+0][2*y+1]];
					if(!(mspInst->aWaterBlockList[2*x+1][2*y+1] & NO_WATER))
						fZ = mspInst->ms_aWaterZs[mspInst->aWaterBlockList[2*x+1][2*y+1]];

					if(fZ < 60.0f){
						if(fDist < SQR(372.0f))
							continue;
						RenderOneFlatHugeWaterPoly(fX, fY, fZ, (RslRGBA&)color);
					}
				}
			}
		}
	}

	int32 i, j;
	for(i = 0; i < 26; i++){
		for(j = 0; j < 5; j++){
			float fX = i * EXTRAHUGE_SECTOR_SIZE - WATER_OFFSET - 1280.0f;
			float fY = j * EXTRAHUGE_SECTOR_SIZE - WATER_OFFSET - 1280.0f;
			{
				fCentreX = fX + EXTRAHUGE_SECTOR_SIZE/2;
				fCentreY = fY + EXTRAHUGE_SECTOR_SIZE/2;
				fDist = Sqrt(SQR(fCentreX - fCamX) + SQR(fCentreY - fCamY));
				if(fDist <= fHugeSectorMaxRenderDistSqr)
					RenderOneFlatExtraHugeWaterPoly(fCentreX - EXTRAHUGE_SECTOR_SIZE/2, fCentreY - EXTRAHUGE_SECTOR_SIZE/2, 0.0f, (RslRGBA&)color);
			}
			{
				fCentreX = fX + EXTRAHUGE_SECTOR_SIZE/2;
				fCentreY = -(fY + EXTRAHUGE_SECTOR_SIZE/2);
				fDist = Sqrt(SQR(fCentreX - fCamX) + SQR(fCentreY - fCamY));
				if(fDist <= fHugeSectorMaxRenderDistSqr)
					RenderOneFlatExtraHugeWaterPoly(fCentreX - EXTRAHUGE_SECTOR_SIZE/2, fCentreY - EXTRAHUGE_SECTOR_SIZE/2, 0.0f, (RslRGBA&)color);
			}
		}
	}

	for(i = 5; i < 21; i++){
		for(j = 0; j < 5; j++){
			float fX = j * EXTRAHUGE_SECTOR_SIZE - WATER_OFFSET - 1280.0f;
			float fY = i * EXTRAHUGE_SECTOR_SIZE - WATER_OFFSET - 1280.0f;
			{
				fCentreX = fX + EXTRAHUGE_SECTOR_SIZE/2;
				fCentreY = fY + EXTRAHUGE_SECTOR_SIZE/2;
				fDist = Sqrt(SQR(fCentreX - fCamX) + SQR(fCentreY - fCamY));
				if(fDist <= fHugeSectorMaxRenderDistSqr)
					RenderOneFlatExtraHugeWaterPoly(fCentreX - EXTRAHUGE_SECTOR_SIZE/2, fCentreY - EXTRAHUGE_SECTOR_SIZE/2, 0.0f, (RslRGBA&)color);
			}
			{
				float fX2 = -j * EXTRAHUGE_SECTOR_SIZE + WATER_OFFSET + 1280.0f;
				fCentreX = fX2 - EXTRAHUGE_SECTOR_SIZE/2;
				fCentreY = fY + EXTRAHUGE_SECTOR_SIZE/2;
				fDist = Sqrt(SQR(fCentreX - fCamX) + SQR(fCentreY - fCamY));
				if(fDist <= fHugeSectorMaxRenderDistSqr)
					RenderOneFlatExtraHugeWaterPoly(fCentreX - EXTRAHUGE_SECTOR_SIZE/2, fCentreY - EXTRAHUGE_SECTOR_SIZE/2, 0.0f, (RslRGBA&)color);
			}
		}
	}

	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	UpdateFlatWaterUVs(2, 4);
	RenderAndEmptyRenderBuffer(false);

	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void*)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void*)rslBLENDINVSRCALPHA);

	if(WavesCalculatedThisFrame)
		RenderSeaBirds();

	DefinedState();
}

void
CWaterLevel::RenderSeaBirds()
{
	CVector cur_pos = TheCamera.GetPosition();
	int32 hours = CClock::GetHours();

	if(!CCullZones::CamNoRain() && !CCullZones::PlayerNoRain() &&
	   (CWeather::NewWeatherType == WEATHER_SUNNY || CWeather::NewWeatherType == WEATHER_EXTRA_SUNNY) &&
	   (hours > 6 && hours < 20)){
		static CVector prev_pos(0.0f, 0.0f, 0.0f);
		static CVector prev_front(0.0f, 0.0f, 0.0f);
		static uint32 timecounter;

		CVector dist = prev_pos - cur_pos;
		if(Abs(dist.x) + Abs(dist.y) + Abs(dist.z) <= 1.5f){
			if(CTimer::GetTimeInMilliseconds() - timecounter > 5000){
				static uint32 birdgenTime = 0;
				if(CTimer::GetTimeInMilliseconds() - birdgenTime > 1000){
					birdgenTime = CTimer::GetTimeInMilliseconds();

					CVector vecPos = cur_pos;
					float fAngle = CGeneral::GetRandomNumberInRange(90.0f, 150.0f);
					uint32 nSinCosIdx = CGeneral::GetRandomNumber() % 1024;
					float fCos = CParticle::Cos(nSinCosIdx);
					float fSin = CParticle::Sin(nSinCosIdx);

					vecPos.x += fAngle * (fCos - fSin);
					vecPos.y += fAngle * (fSin + fCos);
					vecPos.z += CGeneral::GetRandomNumberInRange(10.0f, 30.0f);

					CVector vecDir;
					vecDir.x = CGeneral::GetRandomNumberInRange(-1.0f, 1.0f);
					vecDir.y = CGeneral::GetRandomNumberInRange(-1.0f, 1.0f);
					vecDir.z = 0.0f;
					CParticle::AddParticle((tParticleType)75, vecPos, vecDir);
				}
			}
		}else{
			prev_pos = cur_pos;
			timecounter = CTimer::GetTimeInMilliseconds();
		}
	}
}


void
CWaterLevel::RenderTransparentWater()
{
	bool bUseCamStartX = false, bUseCamEndX = false, bUseCamStartY = false, bUseCamEndY = false;

	if(!CGame::CanSeeWaterFromCurrArea())
		return;

	float fWaterDrawDist = 120.0f;
	float fWaterDrawDistLarge = fWaterDrawDist + 30.0f;
	float fWavySectorMaxRenderDistSqr = SQR(fWaterDrawDist);

	_GetCamBounds(&bUseCamStartY, &bUseCamEndY, &bUseCamStartX, &bUseCamEndX);

	float fHugeSectorMaxRenderDist = _GetWaterDrawDist();
	float fHugeSectorMaxRenderDistSqr = SQR(fHugeSectorMaxRenderDist);

	float fDist;
	float fCX, fCY;
	float fPX, fPY;
	RslRGBA color = { 0, 0, 0, 0 };
	color.r = pTimeCycle->m_fCurrentWaterRed;
	color.g = pTimeCycle->m_fCurrentWaterGreen;
	color.b = pTimeCycle->m_fCurrentWaterBlue;
	color.a = 255;
	RslRGBA colorTrans = color;

	TempBufferVerticesStored = 0;
	TempBufferIndicesStored = 0;
	WavesCalculatedThisFrame = false;

	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void*)1);

	float fCamX = TheCamera.GetPosition().x;
	float fCamY = TheCamera.GetPosition().y;

	int32 nStartX = WATER_TO_HUGE_SECTOR(fCamX - fHugeSectorMaxRenderDist + WATER_OFFSET);
	int32 nEndX   = WATER_TO_HUGE_SECTOR(fCamX + fHugeSectorMaxRenderDist + WATER_OFFSET) + 1.0f;
	int32 nStartY = WATER_TO_HUGE_SECTOR(fCamY - fHugeSectorMaxRenderDist + WATER_OFFSET);
	int32 nEndY   = WATER_TO_HUGE_SECTOR(fCamY + fHugeSectorMaxRenderDist + WATER_OFFSET) + 1.0f;

	if(bUseCamStartX)
		nStartX = WATER_TO_HUGE_SECTOR(fCamX + WATER_OFFSET);
	if(bUseCamEndX)
		nEndX   = WATER_TO_HUGE_SECTOR(fCamX + WATER_OFFSET);
	if(bUseCamStartY)
		nStartY = WATER_TO_HUGE_SECTOR(fCamY + WATER_OFFSET);
	if(bUseCamEndY)
		nEndY   = WATER_TO_HUGE_SECTOR(fCamY + WATER_OFFSET);

	nStartX = Min(Max(nStartX, 0), MAX_HUGE_SECTORS - 1);
	nEndX   = Min(Max(nEndX, 0), MAX_HUGE_SECTORS - 1);
	nStartY = Min(Max(nStartY, 0), MAX_HUGE_SECTORS - 1);
	nEndY   = Min(Max(nEndY, 0), MAX_HUGE_SECTORS - 1);

	CRGBA blockColour(color.r, color.g, color.b, color.a);
	blockColour.r /= 2;
	blockColour.g /= 2;
	blockColour.b /= 2;
	blockColour.a /= 2;
	for(int32 i = 0; i < 2; i++)
		BeginWaterBlock(i, blockColour);

	for(int32 x = nStartX; x <= nEndX; x++){
		for(int32 y = nStartY; y <= nEndY; y++){
			if(!(mspInst->aWaterBlockList[2*x+0][2*y+0] & NO_WATER) || !(mspInst->aWaterBlockList[2*x+1][2*y+0] & NO_WATER) ||
			   !(mspInst->aWaterBlockList[2*x+0][2*y+1] & NO_WATER) || !(mspInst->aWaterBlockList[2*x+1][2*y+1] & NO_WATER)){
				fPX = (x - 16) * HUGE_SECTOR_SIZE;
				fPY = (y - 16) * HUGE_SECTOR_SIZE;
				fCX = fPX + HUGE_SECTOR_SIZE/2;
				fCY = fPY + HUGE_SECTOR_SIZE/2;
				fDist = SQR(fCamX - fCX) + SQR(fCamY - fCY);

				if(fDist < fHugeSectorMaxRenderDistSqr &&
				   TheCamera.IsSphereVisible(CVector(fCX, fCY, 0.0f), HUGE_SECTOR_SIZE * 1.42f)){
					bool bDetailed = false;
					if(fDist < SQR(500.0f))
						bDetailed = true;
					else if(fDist < 2.0f * SQR(500.0f)){
						float fZ = 0.0f;
						if(!(mspInst->aWaterBlockList[2*x+0][2*y+0] & NO_WATER))
							fZ = mspInst->ms_aWaterZs[mspInst->aWaterBlockList[2*x+0][2*y+0]];
						if(!(mspInst->aWaterBlockList[2*x+1][2*y+0] & NO_WATER))
							fZ = mspInst->ms_aWaterZs[mspInst->aWaterBlockList[2*x+1][2*y+0]];
						if(!(mspInst->aWaterBlockList[2*x+0][2*y+1] & NO_WATER))
							fZ = mspInst->ms_aWaterZs[mspInst->aWaterBlockList[2*x+0][2*y+1]];
						if(!(mspInst->aWaterBlockList[2*x+1][2*y+1] & NO_WATER))
							fZ = mspInst->ms_aWaterZs[mspInst->aWaterBlockList[2*x+1][2*y+1]];
						if(fZ >= 60.0f)
							bDetailed = true;
					}

					if(bDetailed){
						for(int32 x2 = 2*x; x2 <= 2*x+1; x2++){
							for(int32 y2 = 2*y; y2 <= 2*y+1; y2++){
								if(!(mspInst->aWaterBlockList[x2][y2] & NO_WATER)){
									fPX = (x2 - 32) * LARGE_SECTOR_SIZE;
									fPY = (y2 - 32) * LARGE_SECTOR_SIZE;
									fCX = fPX + LARGE_SECTOR_SIZE/2;
									fCY = fPY + LARGE_SECTOR_SIZE/2;
									fDist = SQR(fCamX - fCX) + SQR(fCamY - fCY);

									if(fDist < fHugeSectorMaxRenderDistSqr &&
									   TheCamera.IsSphereVisible(CVector(fCX, fCY, 0.0f), LARGE_SECTOR_SIZE * 1.42f)){
										float fZ;
										if(fDist < SQR(fWaterDrawDistLarge + 16.0f) || (fZ = mspInst->ms_aWaterZs[mspInst->aWaterBlockList[x2][y2]]) >= 60.0f){
											float centreX, centreY;
											if(!(mspInst->aWaterFineBlockList[2*x2+0][2*y2+0] & NO_WATER)){
												centreX = fPX + SMALL_SECTOR_SIZE/2;
												centreY = fPY + SMALL_SECTOR_SIZE/2;
												fDist = SQR(fCamX - centreX) + SQR(fCamY - centreY);
												if(fDist < fWavySectorMaxRenderDistSqr)
													RenderOneWavySector(fPX, fPY, mspInst->ms_aWaterZs[mspInst->aWaterFineBlockList[2*x2+0][2*y2+0]], colorTrans, false);
												else
													RenderOneFlatSmallWaterPolyBlended(fPX, fPY, mspInst->ms_aWaterZs[mspInst->aWaterFineBlockList[2*x2+0][2*y2+0]], fCamX, fCamY, color, colorTrans, fWaterDrawDist);
											}
											if(!(mspInst->aWaterFineBlockList[2*x2+1][2*y2+0] & NO_WATER)){
												centreX = fPX + SMALL_SECTOR_SIZE/2 + LARGE_SECTOR_SIZE/2;
												centreY = fPY + SMALL_SECTOR_SIZE/2;
												fDist = SQR(fCamX - centreX) + SQR(fCamY - centreY);
												if(fDist < fWavySectorMaxRenderDistSqr)
													RenderOneWavySector(fPX + LARGE_SECTOR_SIZE/2, fPY, mspInst->ms_aWaterZs[mspInst->aWaterFineBlockList[2*x2+1][2*y2+0]], colorTrans, false);
												else
													RenderOneFlatSmallWaterPolyBlended(fPX + LARGE_SECTOR_SIZE/2, fPY, mspInst->ms_aWaterZs[mspInst->aWaterFineBlockList[2*x2+1][2*y2+0]], fCamX, fCamY, color, colorTrans, fWaterDrawDist);
											}
											if(!(mspInst->aWaterFineBlockList[2*x2+0][2*y2+1] & NO_WATER)){
												centreX = fPX + SMALL_SECTOR_SIZE/2;
												centreY = fPY + SMALL_SECTOR_SIZE/2 + LARGE_SECTOR_SIZE/2;
												fDist = SQR(fCamX - centreX) + SQR(fCamY - centreY);
												if(fDist < fWavySectorMaxRenderDistSqr)
													RenderOneWavySector(fPX, fPY + LARGE_SECTOR_SIZE/2, mspInst->ms_aWaterZs[mspInst->aWaterFineBlockList[2*x2+0][2*y2+1]], colorTrans, false);
												else
													RenderOneFlatSmallWaterPolyBlended(fPX, fPY + LARGE_SECTOR_SIZE/2, mspInst->ms_aWaterZs[mspInst->aWaterFineBlockList[2*x2+0][2*y2+1]], fCamX, fCamY, color, colorTrans, fWaterDrawDist);
											}
											if(!(mspInst->aWaterFineBlockList[2*x2+1][2*y2+1] & NO_WATER)){
												centreX = fPX + SMALL_SECTOR_SIZE/2 + LARGE_SECTOR_SIZE/2;
												centreY = fPY + SMALL_SECTOR_SIZE/2 + LARGE_SECTOR_SIZE/2;
												fDist = SQR(fCamX - centreX) + SQR(fCamY - centreY);
												if(fDist < fWavySectorMaxRenderDistSqr)
													RenderOneWavySector(fPX + LARGE_SECTOR_SIZE/2, fPY + LARGE_SECTOR_SIZE/2, mspInst->ms_aWaterZs[mspInst->aWaterFineBlockList[2*x2+1][2*y2+1]], colorTrans, false);
												else
													RenderOneFlatSmallWaterPolyBlended(fPX + LARGE_SECTOR_SIZE/2, fPY + LARGE_SECTOR_SIZE/2, mspInst->ms_aWaterZs[mspInst->aWaterFineBlockList[2*x2+1][2*y2+1]], fCamX, fCamY, color, colorTrans, fWaterDrawDist);
											}
										}else
											RenderOneFlatLargeWaterPoly(fPX, fPY, fZ, color);
									}
								}
							}
						}
					}
				}
			}
		}
	}

	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	UpdateFlatWaterUVs(0, 2);
	if(WavesCalculatedThisFrame){
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
		SetGSRegister(0x48, 0x5C002);	// TEST_2: no alpha test, depth test on
		gGSDevice.SetTextureStage((C_Texture*)gpWaterEnvPixelData, 1, 1);
		FlushGSRegisters();
		msWavyWaterModel->End();
		msWavyWaterModel->FlipBuffers();
	}
	RenderAndEmptyRenderBuffer(false);
	RenderBoatWakes();
	RenderFerryWakes();
	DefinedState();
}

inline void
RegisterWaterBlock(int32 model, float fX, float fY, float fZ)
{
	cVuMatrix mat;
	mat.SetIdentity();
	CVector pos(fX + gCurrentViewOffs.x, fY + gCurrentViewOffs.y, fZ - _fWaterZOffset + gCurrentViewOffs.z);
	pos.w = 1.0f;
	mat.SetTranslate(pos);
	CWaterLevel::msWaterModel[model]->RegisterInstance((CMatrix&)mat);
}

void CWaterLevel::RenderOneFlatLargeWaterPoly(float fX, float fY, float fZ, const RslRGBA &color) { RegisterWaterBlock(1, fX, fY, fZ); }
void CWaterLevel::RenderOneFlatHugeWaterPoly(float fX, float fY, float fZ, const RslRGBA &color) { RegisterWaterBlock(2, fX, fY, fZ); }
void CWaterLevel::RenderOneFlatExtraHugeWaterPoly(float fX, float fY, float fZ, const RslRGBA &color) { RegisterWaterBlock(3, fX, fY, fZ); }

void
CWaterLevel::CalcWaves()
{
	float fAngle = WATER_ANGLE;
	float fTime = CTimer::GetTimeStep() * 0.02f;

	gpWaterNoise->SetPersistence(fNoisePersistence);
	gpWaterNoise->Update(fTime);
	msWavyWaterModel->SetAmbient(0x7F7F7F);
	msWavyWaterModel->SetLight(fWaterLightA, fWaterLightB, fWaterLightC);

	float waveA[33];	// by x + y
	float waveB[33];	// by x - y
	for(int32 i = 0; i < 33; i++){
		waveA[i] = (CWeather::WindClipped * 0.4f + 0.2f) * Sin(fAngle + i * (WATER_TWOPI / 16.0f));
		waveB[i] = (CWeather::WindClipped * 0.1f + 0.05f) * Sin(fAngle + (i - 17) * (WATER_TWOPI / 16.0f));
	}

	float step = 1.0f / 16.0f;
	RslMatrix *camMat = RslNodeGetLTM(RslCameraGetNode(RslCameraGetCurrent()));
	float camX = camMat->at.x, camY = camMat->at.y;
	float dirA = fNormMult + fNormalDirectionScalar1 * Abs(camX + camY);
	float dirB = fNormMultB + fNormalDirectionScalar2 * Abs(camY - camX);
	float windA = CWeather::WindClipped * 0.4f + 0.2f;
	float windB = CWeather::WindClipped * 0.2f + 0.1f;
	float normA = dirA * windA * (WATER_TWOPI / 16.0f);
	float normB = dirB * windB * (WATER_TWOPI / (fEnvScale * 16.0f));

	msWavyWaterModel->BeginVertices();
	float fx = 0.0f;
	for(int32 i = 0; i < 17; i++, fx += step){
		float fy = 0.0f;
		for(int32 j = 0; j < 17; j++, fy += 1.0f / 16.0f){
			msWavyWaterModel->SelectVertex(i, j);
			int32 y = i;
			int32 x = j;
			if(i == 16) y = 0;
			if(j == 16) x = 0;
			int32 ia = x + y;
			int32 ib = x - y + 17;
			float *a = &waveA[ia];
			float *b = &waveB[ib];
			msWavyWaterModel->SetPositionComponent(*a + *b, 2);

			CVector vA, vB;
			vA.x = 1.0f; vA.y = 0.0f;
			vB.x = 0.0f; vB.y = 1.0f;
			float cosA = Cos(*a);
			float cosB = Cos(*b);
			vA.z = normA * cosA - normB * cosB;
			vB.z = normA * cosA + normB * cosB;
			CVector norm = CrossProduct(vA, vB);
			norm.Normalise();

			tNoise noise = gpWaterNoise->Get(fx, fy);
			norm.x += fNoiseNormalScale * noise.x;
			norm.y += fNoiseNormalScale * noise.y;
			norm.Normalise();
			msWavyWaterModel->SetNormal(norm.x, norm.y, norm.z);
			msWavyWaterModel->SetUV(i / 16.0f + TEXTURE_ADDU + fNoiseUVScale * noise.z, j / 16.0f + TEXTURE_ADDV + fNoiseUVScale * noise.w);
		}
	}
	msWavyWaterModel->EndVertices();
}

void
CWaterLevel::RenderOneWavySector(float fX, float fY, float fZ, const RslRGBA &color, bool bDontRender)
{
	DoCodeForAmbienceVolume();
	if(!WavesCalculatedThisFrame){
		WavesCalculatedThisFrame = true;
		CalcWaves();
		msWavyWaterModel->SetAlphaRef(255);
		CRGBA blockColour(color.r, color.g, color.b, color.a);
		blockColour.r /= 2;
		blockColour.g /= 2;
		blockColour.b /= 2;
		blockColour.a /= 2;
		msWavyWaterModel->SetColour((blockColour.a << 24) + (blockColour.b << 16) + (blockColour.g << 8) | blockColour.r);
		msWavyWaterModel->Begin();
	}

	CVector pos(fX + SMALL_SECTOR_SIZE/2, fY + SMALL_SECTOR_SIZE/2, fZ + 2.0f);
	if(COcclusion::IsAABoxOccluded(pos, SMALL_SECTOR_SIZE, SMALL_SECTOR_SIZE, 4.0f))
		return;
	if(bDontRender)
		return;
	if(m_nRenderWaterLayers != 2 && m_nRenderWaterLayers != 4 && m_nRenderWaterLayers != 6){
		cVuMatrix mat;
		mat.SetIdentity();
		pos.x = fX + gCurrentViewOffs.x;
		pos.y = fY + gCurrentViewOffs.y;
		pos.z = fZ + gCurrentViewOffs.z;
		pos.w = 1.0f;
		mat.SetTranslate(pos);
		msWavyWaterModel->RegisterInstance((CMatrix&)mat);
		unk_3D7C44 = 0;
	}
}

void
CWaterLevel::RenderBoatWakes()
{
	if(m_nRenderWaterLayers != 0 && m_nRenderWaterLayers != 4 && m_nRenderWaterLayers != 5)
		return;

	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterWakePixelData);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void*)1);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void*)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void*)rslBLENDINVSRCALPHA);

	CBoat::FillBoatList();

	float fWakeZ = 0.2f;
	float fWakeLifeTimeMult = 0.01f / CBoat::WAKE_LIFETIME;

	int16 idx = 0;
	while(idx < 4 && CBoat::apNodeWakeGeneratingBoats[idx]){
		CBoat *pBoat = CBoat::apNodeWakeGeneratingBoats[idx];

		CVector2D vecDistA, vecDistB, vecAA, vecAB, vecBA, vecBB;
		vecDistA = CVector2D(pBoat->GetForward());
		float fSize = pBoat->GetColModel()->boundingBox.max.x * 0.65f;
		if(pBoat->GetModelIndex() == -1000)	// Vice City: MI_SKIMMER
			fSize *= 0.4f;

		float fSizeA = fSize;
		float fAlphaA = 255.0f;
		float fAlphaB;
		float fSizeB;

		for(int16 wake = 1; wake < pBoat->m_nNumWakePoints; wake++){
			bool bRender = true;

			fSizeB = (fSize + wake * 0.19f - fWakeLifeTimeMult * MaxF(CBoat::WAKE_LIFETIME - pBoat->m_afWakePointLifeTime[wake], 0.0f)) / CBoat::MIN_WAKE_INTERVAL;
			if(fSizeB < 0.0f)
				fSizeB = 1.0f;

			if(wake == pBoat->m_nNumWakePoints - 1)
				fAlphaB = 0.0f;
			else{
				fAlphaB = 500.0f - (CBoat::WAKE_LIFETIME - pBoat->m_afWakePointLifeTime[wake]) * 600.0f / CBoat::WAKE_LIFETIME;
				fAlphaB = MaxF(MinF(fAlphaB, 255.0f), 0.0f);
			}

			vecDistB.x = pBoat->m_avec2dWakePoints[wake-1].x - pBoat->m_avec2dWakePoints[wake].x;
			vecDistB.y = pBoat->m_avec2dWakePoints[wake-1].y - pBoat->m_avec2dWakePoints[wake].y;
			float fDistSqr = vecDistB.x * vecDistB.x + vecDistB.y * vecDistB.y;
			if(fDistSqr > SQR(3.0f)){
				float fDist = Sqrt(fDistSqr);
				float fNorm = 1.0f / fDist;
				vecDistB = CVector2D(fNorm * vecDistB.x, fNorm * vecDistB.y);
				if(fDist > 13.0f)
					bRender = false;
			}

			vecAA.x = pBoat->m_avec2dWakePoints[wake-1].x - fSizeA * vecDistA.y;
			vecAA.y = pBoat->m_avec2dWakePoints[wake-1].y + fSizeA * vecDistA.x;
			vecAB.x = pBoat->m_avec2dWakePoints[wake-1].x + fSizeA * vecDistA.y;
			vecAB.y = pBoat->m_avec2dWakePoints[wake-1].y - fSizeA * vecDistA.x;
			vecBA.x = pBoat->m_avec2dWakePoints[wake].x + fSizeB * vecDistB.y;
			vecBA.y = pBoat->m_avec2dWakePoints[wake].y - fSizeB * vecDistB.x;
			vecBB.x = pBoat->m_avec2dWakePoints[wake].x - fSizeB * vecDistB.y;
			vecBB.y = pBoat->m_avec2dWakePoints[wake].y + fSizeB * vecDistB.x;

			if(bRender){
				if(gbWakeStrips)
					RenderWakeSegment_Strips(vecAA, vecAB, vecBA, vecBB, fAlphaA, fAlphaB, fWakeZ);
				else
					RenderWakeSegment(vecAA, vecAB, vecBA, vecBB, fSizeA, fSizeB, fAlphaA, fAlphaB, fWakeZ);
			}

			vecDistA = vecDistB;
			fSizeA = fSizeB;
			fAlphaA = fAlphaB;
		}
		idx++;
		if(gbWakeStrips)
			RenderAndEmptyRenderBuffer_Strips();
		else
			RenderAndEmptyRenderBuffer(true);
	}
}

void
CWaterLevel::RenderFerryWakes()
{
	if(m_nRenderWaterLayers != 0 && m_nRenderWaterLayers != 4 && m_nRenderWaterLayers != 5)
		return;

	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterWakePixelData);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void*)1);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void*)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void*)rslBLENDINVSRCALPHA);

	float fWakeZ = 0.2f;
	float fWakeLifeTimeMult = 0.01f / 900.0f;

	for(int16 idx = 0; idx < 2; idx++){
		if(gpFerryInst->apFerrys[idx]){
			CVector2D vecDistA, vecDistB, vecAA, vecAB, vecBA, vecBB;
			vecDistA = CVector2D(gpFerryInst->apFerrys[idx]->GetForward());
			float fSize = 35.0f;
			float fSizeA = 0.0f;
			float fAlphaA = 255.0f;
			float fAlphaB;
			float fSizeB;

			for(int16 wake = 1; wake < gpFerryInst->nNumWakePoints[idx]; wake++){
				bool bRender = true;

				fSizeB = (fSize + wake * 1.19f - fWakeLifeTimeMult * Abs(900.0f - gpFerryInst->afWakePointLifeTime[idx][wake])) * 0.5f;
				if(fSizeB < 0.0f)
					fSizeB = 1.0f;

				fAlphaB = 512.0f - 512.0f / gpFerryInst->nNumWakePoints[idx] * wake;
				fAlphaB = MinF(fAlphaB, 255.0f);

				vecDistB.x = gpFerryInst->avec2dWakePoints[idx][wake-1].x - gpFerryInst->avec2dWakePoints[idx][wake].x;
				vecDistB.y = gpFerryInst->avec2dWakePoints[idx][wake-1].y - gpFerryInst->avec2dWakePoints[idx][wake].y;
				float fDistSqr = vecDistB.x * vecDistB.x + vecDistB.y * vecDistB.y;
				if(fDistSqr > SQR(3.0f)){
					float fDist = Sqrt(fDistSqr);
					float fNorm = 1.0f / fDist;
					vecDistB = CVector2D(fNorm * vecDistB.x, fNorm * vecDistB.y);
					if(fDist > 13.0f)
						bRender = false;
				}

				vecAA.x = gpFerryInst->avec2dWakePoints[idx][wake-1].x - fSizeA * vecDistA.y;
				vecAA.y = gpFerryInst->avec2dWakePoints[idx][wake-1].y + fSizeA * vecDistA.x;
				vecAB.x = gpFerryInst->avec2dWakePoints[idx][wake-1].x + fSizeA * vecDistA.y;
				vecAB.y = gpFerryInst->avec2dWakePoints[idx][wake-1].y - fSizeA * vecDistA.x;
				vecBA.x = gpFerryInst->avec2dWakePoints[idx][wake].x + fSizeB * vecDistB.y;
				vecBA.y = gpFerryInst->avec2dWakePoints[idx][wake].y - fSizeB * vecDistB.x;
				vecBB.x = gpFerryInst->avec2dWakePoints[idx][wake].x - fSizeB * vecDistB.y;
				vecBB.y = gpFerryInst->avec2dWakePoints[idx][wake].y + fSizeB * vecDistB.x;

				if(bRender){
					if(gbWakeStrips)
						RenderWakeSegment_Strips(vecAA, vecAB, vecBA, vecBB, fAlphaA, fAlphaB, fWakeZ);
					else
						RenderWakeSegment(vecAA, vecAB, vecBA, vecBB, fSizeA, fSizeB, fAlphaA, fAlphaB, fWakeZ);
				}

				vecDistA = vecDistB;
				fSizeA = fSizeB;
				fAlphaA = fAlphaB;
			}
		}
		if(gbWakeStrips)
			RenderAndEmptyRenderBuffer_Strips();
		else
			RenderAndEmptyRenderBuffer(true);
	}
}

void
CWaterLevel::RenderWakeSegment(CVector2D &vecA, CVector2D &vecB, CVector2D &vecC, CVector2D &vecD, float &fSizeA, float &fSizeB, float &fAlphaA, float &fAlphaB, float &fWakeZ)
{
	char unk[0x40];
}

void
CWaterLevel::RenderWakeSegment_Strips(CVector2D &vecA, CVector2D &vecB, CVector2D &vecC, CVector2D &vecD, float &fAlphaA, float &fAlphaB, float &fWakeZ)
{
	if(TempBufferVerticesStored + 10 > 512)
		RenderAndEmptyRenderBuffer_Strips();

	float fAngle = WATER_ANGLE;
	int32 first = TempBufferVerticesStored;
	TempBufferVerticesStored++;	// filled at the end: doubles the first vertex

	float fMinU = floorf(vecA.x / 4.0f + _TEXTURE_WAKE_ADDU);
	float fMinV = floorf(vecA.y / 4.0f + _TEXTURE_WAKE_ADDU);	// sic, not ADDV

	for(int32 i = 0; i < 5; i++){
		float fStep = i / 4.0f;
		float fLeft = 1.0f - fStep;
		TempVertexBuffer[TempBufferVerticesStored].SetRGBA(127, 127, 127, (uint8)(fAlphaA * aAlphaFade[i]) / 2);
		TempVertexBuffer[TempBufferVerticesStored+1].SetRGBA(127, 127, 127, (uint8)(fAlphaB * aAlphaFade[i]) / 2);

		CVector2D PosA, PosB, PosC, PosD;
		PosA.x = fLeft * vecA.x + fStep * vecB.x;
		PosA.y = fLeft * vecA.y + fStep * vecB.y;
		PosD.x = fLeft * vecD.x + fStep * vecC.x;
		PosD.y = fLeft * vecD.y + fStep * vecC.y;

		TempVertexBuffer[TempBufferVerticesStored].SetUV(PosA.x / 4.0f + _TEXTURE_WAKE_ADDU - fMinU, PosA.y / 4.0f + _TEXTURE_WAKE_ADDV - fMinV);
		TempVertexBuffer[TempBufferVerticesStored+1].SetUV(PosD.x / 4.0f + _TEXTURE_WAKE_ADDU - fMinU, PosD.y / 4.0f + _TEXTURE_WAKE_ADDV - fMinV);

		float x, y, fWave, fZ;
		x = (PosA.x + WATER_OFFSET) / SMALL_SECTOR_SIZE;
		x -= floorf(x);
		y = (PosA.y + WATER_OFFSET) / SMALL_SECTOR_SIZE;
		y -= floorf(y);
		fWave = Sin(fAngle + (x + y) * TWOPI);
		fZ = fWakeZ + (CWeather::WindClipped * 0.4f + 0.2f) * fWave;
		TempVertexBuffer[TempBufferVerticesStored].SetPos(PosA.x, PosA.y, fZ);

		x = (PosD.x + WATER_OFFSET) / SMALL_SECTOR_SIZE;
		x -= floorf(x);
		y = (PosD.y + WATER_OFFSET) / SMALL_SECTOR_SIZE;
		y -= floorf(y);
		fWave = Sin(fAngle + (x + y) * TWOPI);
		fZ = fWakeZ + (CWeather::WindClipped * 0.4f + 0.2f) * fWave;
		TempVertexBuffer[TempBufferVerticesStored+1].SetPos(PosD.x, PosD.y, fZ);
		TempBufferVerticesStored += 2;
	}
	TempVertexBuffer[first] = TempVertexBuffer[first+1];
	TempVertexBuffer[TempBufferVerticesStored] = TempVertexBuffer[TempBufferVerticesStored-1];
	TempBufferVerticesStored++;
}

void
CWaterLevel::RenderOneFlatSmallWaterPolyBlended(float fX, float fY, float fZ, float fCamX, float fCamY, const RslRGBA &color, const RslRGBA &colorTrans, float fDrawDist)
{
	RegisterWaterBlock(0, fX, fY, fZ);
}

float
CWaterLevel::CalcDistanceToWater(float fX, float fY)
{
	const float fSectorMaxRenderDist = 75.0f;

	int32 nStartX = WATER_TO_SMALL_SECTOR(fX - fSectorMaxRenderDist + WATER_OFFSET) - 1.0f;
	int32 nEndX   = WATER_TO_SMALL_SECTOR(fX + fSectorMaxRenderDist + WATER_OFFSET) + 1.0f;
	int32 nStartY = WATER_TO_SMALL_SECTOR(fY - fSectorMaxRenderDist + WATER_OFFSET) - 1.0f;
	int32 nEndY   = WATER_TO_SMALL_SECTOR(fY + fSectorMaxRenderDist + WATER_OFFSET) + 1.0f;

	nStartX = Min(Max(nStartX, 0), MAX_SMALL_SECTORS - 1);
	nEndX   = Min(Max(nEndX, 0), MAX_SMALL_SECTORS - 1);
	nStartY = Min(Max(nStartY, 0), MAX_SMALL_SECTORS - 1);
	nEndY   = Min(Max(nEndY, 0), MAX_SMALL_SECTORS - 1);

	float fDistSqr = 1.0e10f;
	for(int32 x = nStartX; x <= nEndX; x++){
		for(int32 y = nStartY; y <= nEndY; y++){
			if(!(mspInst->aWaterFineBlockList[x][y] & NO_WATER)){
				float fSectorX = (x - 64) * SMALL_SECTOR_SIZE;
				float fSectorY = (y - 64) * SMALL_SECTOR_SIZE;
				float distX = fSectorX + SMALL_SECTOR_SIZE - fX;
				float distY = fSectorY + SMALL_SECTOR_SIZE - fY;
				float dist = distX * distX + distY * distY;
				if(dist < fDistSqr)
					fDistSqr = dist;
			}
		}
	}
	return MinF(fSectorMaxRenderDist, MaxF(Sqrt(fDistSqr) - 23.0f, 0.0f));
}

void
CWaterLevel::RenderAndEmptyRenderBuffer(bool bWake)
{
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	if(TempBufferVerticesStored){
		if(Draw3DBegin(TempVertexBuffer, TempBufferVerticesStored, nil, 1)){
			cTextureMatrix mat;
			if(!bWake)
				mat.Set(1.0f, TEXTURE_ADDU, 1.0f, TEXTURE_ADDV);
			else
				mat.Set(1.0f, _TEXTURE_WAKE_ADDU, 1.0f, _TEXTURE_WAKE_ADDV);
			Draw3DSetTextureMatrix(&mat);
			Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
			Draw3DEnd();
		}
	}
	TempBufferVerticesStored = 0;
	TempBufferIndicesStored = 0;
}

void
CWaterLevel::RenderAndEmptyRenderBuffer_Strips()
{
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	if(TempBufferVerticesStored){
		if(Draw3DBegin(TempVertexBuffer, TempBufferVerticesStored, nil, 1)){
			cTextureMatrix mat;
			mat.Set(1.0f, _TEXTURE_WAKE_ADDU, 1.0f, _TEXTURE_WAKE_ADDV);
			Draw3DSetTextureMatrix(&mat);
			Draw3DPrimitive(4);
			Draw3DEnd();
		}
	}
	TempBufferVerticesStored = 0;
	TempBufferIndicesStored = 0;
}

inline void ClearWaterVolatile() { gnWaterVolatile3 = 0; gnWaterVolatile4 = 0; gnWaterVolatile1 = 0; gnWaterVolatile2 = 0; }

void
CWaterLevel::SuspendHandler(eVolatileCallbackState state)
{
	switch(state){
	case VOLATILE_RESUME:
		ClearWaterVolatile();
		break;
	case VOLATILE_SUSPEND:
		ClearWaterVolatile();
		break;
	case VOLATILE_UNK1:
	case VOLATILE_UNK2:
		ClearWaterVolatile();
		break;
	}
}

float CWaterLevel::RandomFunc() { return CGeneral::GetRandomNumberInRange(-1.0f, 1.0f); }

void
CWaterLevel::DoCodeForAmbienceVolume()
{
	if(!mbIncrementedRecentlyRenderedWavySector){
		mbIncrementedRecentlyRenderedWavySector = true;
		mRecentlyRenderedWavySector += 2;
		if(mRecentlyRenderedWavySector > 75)
			mRecentlyRenderedWavySector = 75;
	}
}

void WaterLevelInitialise2();

void
SetWaterLevel(int32 unk, CWaterLevel *water)	// 0x20D168; the first argument is not used
{
	CWaterLevel::mspInst = water;
	WaterLevelInitialise2();
}

void
WaterLevelInitialise2()
{
#ifndef LCS_PC
	cVolatileRam::Instance().AddCallBack(cVolatileCallBack(CWaterLevel::SuspendHandler));
#else
	cVolatileRam::msInstance.AddCallback(MakeVolatileCallback(CWaterLevel::SuspendHandler));
#endif

	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("particle"));
	if(gpWaterTex == nil)
		gpWaterTex = RslTextureRead("waterclear256", nil);
	gpWaterPixelData = (RslPixelData*)RslTextureGetRaster(gpWaterTex);
	if(gpWaterEnvTex == nil)
		gpWaterEnvTex = RslTextureRead("waterreflection2", nil);
	gpWaterEnvPixelData = (RslPixelData*)RslTextureGetRaster(gpWaterEnvTex);
	if(gpWaterWakeTex == nil)
		gpWaterWakeTex = RslTextureRead("waterwake", nil);
	gpWaterWakePixelData = (RslPixelData*)RslTextureGetRaster(gpWaterWakeTex);
	CTexListStore::PopCurrentTexList();
	CWaterLevel::CreateWavyElement();
	debug("Done Initing waterlevels\n");
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int32 gnWaterVolatile2;	// 0x3D5584
int32 unk_3D7C44;	// 0x3D7C44
