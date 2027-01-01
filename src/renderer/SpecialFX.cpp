#include "specialfx.h"
#include "3dmarkers.h"
#include "camera.h"
#include "clock.h"
#include "coronas.h"
#include "dmaudio.h"
#include "font.h"
#include "general.h"
#include "main.h"
#include "ped.h"
#include "render.h"
#include "shadows.h"
#include "rsl.h"
#include "sprite2d.h"
#include "texlist.h"
#include "timecycle.h"
#include "timer.h"
#include "vehicle.h"
#include "world.h"

class cNavArrow {
public:
	static void Initialise();
	static void AddToScene();
};
class CColStore {
public:
	static bool HasCollisionLoaded(const CVector &pos);
};
bool FredIsInFirstPersonCam();
void EnableTextureMapping(int32 on); // 200788, name ours: writes state 0x10 of the renderer
void ActivateDirectional();
void SetBrightMarkerColours(float brightness); // the tables show a bool
void ReSetAmbientAndDirectionalColours();
RslMaterial *RslMaterialSetColor(RslMaterial *material, const RslRGBA *color);
RslElement *RslElementDuplicate(RslElement *element);
bool RslElementDestroy(RslElement *element);
RslElement *RslElementSetNode(RslElement *element, RslNode *node);
RslElement *ElementDefaultRenderCallBack(RslElement *element);
RslNode *RslNodeCreate();
RslMatrix *RslNodeGetLTM(RslNode *node);
bool RslNodeDestroy(RslNode *node);
RslNode *RslNodeUpdateObjects(RslNode *node);
RslElementGroup *RslElementGroupForAllElements(
	RslElementGroup *group, RslElement *(*callback)(RslElement *, void *), void *data);

#define SOUND_BULLETTRACE_1 184
#define SOUND_BULLETTRACE_2 185

cVertex3D TraceVertices[10];
uint16 StreakIndexList[12];
cVertex3D StreakVertices[4];
static uint16 TraceIndexList[48] = { 0, 5, 7, 0, 7, 2, 0, 7, 5, 0, 2, 7, 0, 4, 9, 0, 9, 5, 0, 9, 4, 0, 5, 9, 0, 1, 6, 0,
	6, 5, 0, 6, 1, 0, 5, 6, 0, 3, 8, 0, 8, 5, 0, 8, 3, 0, 5, 8 };

bool CSpecialFX::bVideoCam = false;
bool CSpecialFX::bLiftCam = false;
uint32 CSpecialFX::SnapShotFrames = 0;
bool CSpecialFX::bSnapShotActive = false;
RslTexture *gpSmokeTrailTexture = nil;
static uint8 gVideoCamField = 0; // 3d6754, name ours: which half of the lines is drawn

void
CSpecialFX::Init()
{
	CBulletTraces::Init();

	TraceVertices[0].SetU(0.0f);
	TraceVertices[0].SetV(0.0f);
	TraceVertices[1].SetU(1.0f);
	TraceVertices[1].SetV(0.0f);
	TraceVertices[2].SetU(1.0f);
	TraceVertices[2].SetV(0.0f);
	TraceVertices[3].SetU(1.0f);
	TraceVertices[3].SetV(0.0f);
	TraceVertices[4].SetU(1.0f);
	TraceVertices[4].SetV(0.0f);
	TraceVertices[5].SetU(0.0f);
	TraceVertices[6].SetU(1.0f);
	TraceVertices[7].SetU(1.0f);
	TraceVertices[8].SetU(1.0f);
	TraceVertices[9].SetU(1.0f);

	StreakIndexList[0] = 0;
	StreakIndexList[1] = 1;
	StreakIndexList[2] = 2;
	StreakIndexList[3] = 1;
	StreakIndexList[4] = 3;
	StreakIndexList[5] = 2;
	StreakIndexList[6] = 0;
	StreakIndexList[7] = 2;
	StreakIndexList[8] = 1;
	StreakIndexList[9] = 1;
	StreakIndexList[10] = 2;
	StreakIndexList[11] = 3;

	StreakVertices[0].SetU(0.0f);
	StreakVertices[0].SetV(0.0f);
	StreakVertices[1].SetU(1.0f);
	StreakVertices[1].SetV(0.0f);
	StreakVertices[2].SetU(0.0f);
	StreakVertices[2].SetV(0.0f);
	StreakVertices[3].SetU(1.0f);
	StreakVertices[3].SetV(0.0f);
	CMotionBlurStreaks::Init();
	CBrightLights::Init();
	CShinyTexts::Init();
	CMoneyMessages::Init();
	cNavArrow::Initialise();
	CSpecialFX::bVideoCam = false;
	CSpecialFX::bLiftCam = false;
	CSpecialFX::SnapShotFrames = 0;
	CSpecialFX::bSnapShotActive = false;
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("particle"));
	if (gpSmokeTrailTexture == nil)
		gpSmokeTrailTexture = RslTextureRead("smoketrail", nil);
	CTexListStore::PopCurrentTexList();
}

void
CSpecialFX::Shutdown()
{
	C3dMarkers::Shutdown();
	if (gpSmokeTrailTexture)
		gpSmokeTrailTexture = nil;
}

void
CSpecialFX::AddWeaponStreak(int type)
{
	static CMatrix matrix;

	if (FindPlayerPed() != nil && FindPlayerPed()->m_pWeaponModel != nil) {
		RslElement *model = FindPlayerPed()->m_pWeaponModel;
		if (type == WEAPONTYPE_BASEBALLBAT) {
			matrix = CMatrix(RslNodeGetLTM(RslObjectGetParent(model)), false);
			CVector start = matrix * CVector(0.02f, 0.05f, 0.07f);
			CVector end = matrix * CVector(0.246f, 0.0325f, 0.796f);
			CMotionBlurStreaks::RegisterStreak((uintptr)model, 200, 200, 200, start, end);
		} else if (type == WEAPONTYPE_GOLFCLUB) {
			matrix = CMatrix(RslNodeGetLTM(RslObjectGetParent(model)), false);
			CVector start = matrix * CVector(0.02f, 0.05f, 0.07f);
			CVector end = matrix * CVector(-0.054f, 0.0325f, 0.796f);
			CMotionBlurStreaks::RegisterStreak((uintptr)model, 200, 200, 200, start, end);
		} else if (type == WEAPONTYPE_KATANA) {
			matrix = CMatrix(RslNodeGetLTM(RslObjectGetParent(model)), false);
			CVector start = matrix * CVector(0.02f, 0.05f, 0.07f);
			CVector end = matrix * CVector(0.096f, -0.0175f, 1.096f);
			CMotionBlurStreaks::RegisterStreak((uintptr)model, 200, 200, 200, start, end);
		}
	}
}

void
CSpecialFX::Update()
{
	CMotionBlurStreaks::Update();
	CBulletTraces::Update();
}

void
CSpecialFX::Render()
{
	CMotionBlurStreaks::Render();
	CBulletTraces::Render();
	CBrightLights::Render();
	CShinyTexts::Render();
	CMoneyMessages::Render();
	DefinedState();
	cNavArrow::AddToScene();
	if (!FredIsInFirstPersonCam())
		C3dMarkers::Render();
}

void
CSpecialFX::Render2DFXs()
{
	if (CSpecialFX::bVideoCam) {
		gVideoCamField = gVideoCamField != 1;
		for (int32 i = 0; i < 448; i += 4) {
			gVideoCamField = gVideoCamField != 1;
			RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
			CSprite2d::Draw2DPolygon(0.0f, i + gVideoCamField, SCREEN_WIDTH, i + gVideoCamField, 0.0f,
				i + 2 + gVideoCamField, SCREEN_WIDTH, i + 2 + gVideoCamField, CRGBA(200, 200, 200, 30));
			RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
			CSprite2d::Draw2DPolygon(
				0.0f, i + 2, SCREEN_WIDTH, i + 2, 0.0f, i + 3, SCREEN_WIDTH, i + 3, CRGBA(0, 0, 0, 30));
		}
		int32 tmp = (CTimer::GetTimeInMilliseconds() & 0x7ff) * (SCREEN_HEIGHT + 40.0f) / 2048.0f;
		tmp = tmp - 40.0f;
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		CSprite2d::Draw2DPolygon(
			0.0f, tmp, SCREEN_WIDTH, tmp, 0.0f, tmp + 40.0f, SCREEN_WIDTH, tmp + 40.0f, CRGBA(0, 100, 0, 60));
		for (int32 i = 0; i < 200; i++) {
			int32 posX = CGeneral::GetRandomNumber() % 640u;
			int32 posY = CGeneral::GetRandomNumber() % 448u;
			CSprite2d::DrawRect(CRect(posX, posY, posX + 10, posY + 2), CRGBA(255, 255, 255, 10), true);
		}
	}
	if (CSpecialFX::bLiftCam) {
		for (int32 i = 0; i < 200; i++) {
			int32 posX = CGeneral::GetRandomNumber() % 640u;
			int32 posY = CGeneral::GetRandomNumber() % 448u;
			CSprite2d::DrawRect(CRect(posX, posY, posX + 20, posY + 2), CRGBA(255, 255, 255, 64), true);
		}
	}
	if (CSpecialFX::bSnapShotActive) {
		if (++CSpecialFX::SnapShotFrames > 20) {
			CSpecialFX::bSnapShotActive = false;
			CTimer::ms_fTimeScale = 1.0f;
		} else {
			CTimer::ms_fTimeScale = 0.0f;
			if (CSpecialFX::SnapShotFrames < 10) {
				uint32 tmp = 255 - 255 * CSpecialFX::SnapShotFrames / 10;
				tmp *= 0.65f;
				RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
				RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
				CSprite2d::Draw2DPolygon(0.0f, 0.0f, SCREEN_WIDTH, 0.0f, 0.0f, SCREEN_HEIGHT, SCREEN_WIDTH,
					SCREEN_HEIGHT, CRGBA(tmp, tmp, tmp, tmp));
				RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
				RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
			}
		}
	}
}

CBulletTrace CBulletTraces::aTraces[NUMBULLETTRACES];

void
CBulletTraces::Init()
{
	for (int32 i = 0; i < NUMBULLETTRACES; i++)
		aTraces[i].m_bInUse = false;
}

void
CBulletTraces::AddTrace(CVector *start, CVector *end, int32 weaponType, CEntity *shooter)
{
	if (shooter == FindPlayerPed() || (FindPlayerVehicle() != nil && FindPlayerVehicle() == shooter)) {
		int16 camMode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
		if (camMode == CCam::MODE_M16_1STPERSON || camMode == CCam::MODE_SNIPER || camMode == CCam::MODE_CAMERA ||
			camMode == CCam::MODE_ROCKETLAUNCHER || camMode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
			camMode == CCam::MODE_SNIPER_RUNABOUT || camMode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
			camMode == CCam::MODE_HELICANNON_1STPERSON) {
			CVector speed;
			if (FindPlayerVehicle())
				speed = FindPlayerVehicle()->m_vecMoveSpeed;
			else
				speed = FindPlayerPed()->m_vecMoveSpeed;
			if (speed.Magnitude() < 0.05f)
				return;
		}
	}

	switch (weaponType) {
	case WEAPONTYPE_COLT45:
	default: CBulletTraces::AddTrace(start, end, 0.4f, 750, 150); break;
	case WEAPONTYPE_PYTHON:
	case WEAPONTYPE_SHOTGUN:
	case WEAPONTYPE_SPAS12_SHOTGUN:
	case WEAPONTYPE_STUBBY_SHOTGUN: CBulletTraces::AddTrace(start, end, 0.7f, 1000, 200); break;
	case WEAPONTYPE_M4:
	case WEAPONTYPE_RUGER:
	case WEAPONTYPE_SNIPERRIFLE:
	case WEAPONTYPE_LASERSCOPE:
	case WEAPONTYPE_M60:
	case WEAPONTYPE_MINIGUN:
	case WEAPONTYPE_HELICANNON: CBulletTraces::AddTrace(start, end, 1.0f, 2000, 220); break;
	}
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void // name ours: into the space of the camera
TransformInverse(CVector &out, const CVector &v, CMatrix &m)
{
	out.x = DotProduct(m.GetRight(), v);
	out.y = DotProduct(m.GetUp(), v);
	out.z = DotProduct(m.GetForward(), v);
}

void
CBulletTraces::AddTrace(CVector *start, CVector *end, float thickness, uint32 lifeTime, uint8 visibility)
{
	int32 i;
	int32 enabledCount = 0;
	for (i = 0; i < NUMBULLETTRACES; i++)
		if (aTraces[i].m_bInUse)
			enabledCount++;
	if (enabledCount >= 10)
		lifeTime = lifeTime * 0.25f;
	else if (enabledCount >= 5)
		lifeTime = lifeTime * 0.5f;

	for (i = 0; i < NUMBULLETTRACES && aTraces[i].m_bInUse; i++)
		;
	if (i < NUMBULLETTRACES) {
		aTraces[i].m_vecStartPos = *start;
		aTraces[i].m_vecEndPos = *end;
		aTraces[i].m_bInUse = true;
		aTraces[i].m_nCreationTime = CTimer::GetTimeInMilliseconds();
		aTraces[i].m_fVisibility = visibility;
		aTraces[i].m_fThickness = thickness / 60.0f;
		aTraces[i].m_nLifeTime = lifeTime / 10;
	}

	CVector startCam, endCam, pass;
	TransformInverse(startCam, *start - TheCamera.GetPosition(), TheCamera);
	TransformInverse(endCam, *end - TheCamera.GetPosition(), TheCamera);
	if (startCam.z * endCam.z < 0.0f) { // one end is behind us, the other before us
		float f = Abs(startCam.z) / (Abs(startCam.z) + Abs(endCam.z));
		pass = startCam + f * (endCam - startCam);
		float dist = pass.Magnitude2D();
		if (dist < 2.0f) {
			if (pass.x < 0.0f)
				DMAudio.PlayFrontEndSound(SOUND_BULLETTRACE_2, (1.0f - dist * 0.5f) * 127.0f);
			else
				DMAudio.PlayFrontEndSound(SOUND_BULLETTRACE_1, (1.0f - dist * 0.5f) * 127.0f);
		}
	}
}

void
CBulletTraces::Render()
{
	CVector unused1, unused2; //! GUESS: unused, inferred from the size of the frame
	for (int32 i = 0; i < NUMBULLETTRACES; i++) {
		if (!aTraces[i].m_bInUse)
			continue;
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
		EnableTextureMapping(0);

		REPLAY(ReplayKey((uintptr)&aTraces[i] ^ aTraces[i].m_nCreationTime);)
		uint32 timeAlive = CTimer::GetTimeInMilliseconds() - aTraces[i].m_nCreationTime;
		float traceThickness = timeAlive * aTraces[i].m_fThickness / aTraces[i].m_nLifeTime;

		CVector dir = aTraces[i].m_vecEndPos - aTraces[i].m_vecStartPos;
		dir.Normalise();
		dir *= traceThickness;
		CVector offset(dir.y, -dir.x, 0.0f);

		uint8 nAlphaValue = aTraces[i].m_fVisibility * (aTraces[i].m_nLifeTime - timeAlive) / aTraces[i].m_nLifeTime;

		CVector start = aTraces[i].m_vecStartPos;
		CVector end = aTraces[i].m_vecEndPos;
		float startDist = DotProduct(start - TheCamera.GetPosition(), TheCamera.GetForward());
		float endDist = DotProduct(end - TheCamera.GetPosition(), TheCamera.GetForward());
		float startProj = startDist - 0.7f;
		float endProj = endDist - 0.7f;
		if (startProj >= 0.0f || endProj >= 0.0f) { // not behind us
			if (startProj < 0.0f)
				start = (Abs(endProj) * start + Abs(startProj) * end) * (1.0f / (Abs(startProj) + Abs(endProj)));
			else if (endProj < 0.0f)
				end = (Abs(endProj) * start + Abs(startProj) * end) * (1.0f / (Abs(startProj) + Abs(endProj)));

			// three parts
			CVector start2 = (7.0f * start + end) / 8.0f;
			CVector end2 = (start + 7.0f * end) / 8.0f;

			TraceVertices[5].SetV(10.0f);
			TraceVertices[6].SetV(10.0f);
			TraceVertices[7].SetV(10.0f);
			TraceVertices[8].SetV(10.0f);
			TraceVertices[9].SetV(10.0f);

			TraceVertices[0].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), GS_COLOUR(nAlphaValue));
			TraceVertices[1].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), GS_COLOUR(nAlphaValue));
			TraceVertices[2].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), GS_COLOUR(nAlphaValue));
			TraceVertices[3].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), GS_COLOUR(nAlphaValue));
			TraceVertices[4].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), GS_COLOUR(nAlphaValue));
			TraceVertices[5].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), GS_COLOUR(nAlphaValue));
			TraceVertices[6].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), GS_COLOUR(nAlphaValue));
			TraceVertices[7].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), GS_COLOUR(nAlphaValue));
			TraceVertices[8].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), GS_COLOUR(nAlphaValue));
			TraceVertices[9].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), GS_COLOUR(nAlphaValue));

#define SET_TRACE(a, b) \
	TraceVertices[0].SetPos(a.x, a.y, a.z); \
	TraceVertices[1].SetPos(a.x, a.y, a.z + traceThickness); \
	TraceVertices[2].SetPos(a.x + offset.x, a.y + offset.y, a.z); \
	TraceVertices[3].SetPos(a.x, a.y, a.z - traceThickness); \
	TraceVertices[4].SetPos(a.x - offset.x, a.y - offset.x, a.z); \
	TraceVertices[5].SetPos(b.x, b.y, b.z); \
	TraceVertices[6].SetPos(b.x, b.y, b.z + traceThickness); \
	TraceVertices[7].SetPos(b.x + offset.x, b.y + offset.y, b.z); \
	TraceVertices[8].SetPos(b.x, b.y, b.z - traceThickness); \
	TraceVertices[9].SetPos(b.x - offset.x, b.y - offset.x, b.z);

			SET_TRACE(start2, end2)
			if (Draw3DBegin(TraceVertices, 10, nil, 1)) {
				Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TraceIndexList, 48);
				Draw3DEnd();
			}

			TraceVertices[5].SetV(2.0f);
			TraceVertices[6].SetV(2.0f);
			TraceVertices[7].SetV(2.0f);
			TraceVertices[8].SetV(2.0f);
			TraceVertices[9].SetV(2.0f);
			TraceVertices[0].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), 0);
			TraceVertices[1].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), 0);
			TraceVertices[2].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), 0);
			TraceVertices[3].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), 0);
			TraceVertices[4].SetRGBA(GS_COLOUR(255), GS_COLOUR(152), GS_COLOUR(34), 0);
			SET_TRACE(start, start2)
			if (Draw3DBegin(TraceVertices, 10, nil, 1)) {
				Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TraceIndexList, 48);
				Draw3DEnd();
			}

			SET_TRACE(end, end2)
			if (Draw3DBegin(TraceVertices, 10, nil, 1)) {
				Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TraceIndexList, 48);
				Draw3DEnd();
			}
		}
	}
	REPLAY(ReplayKey(0);)
	EnableTextureMapping(1);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
}

void
CBulletTraces::Update()
{
	for (int32 i = 0; i < NUMBULLETTRACES; i++)
		if (aTraces[i].m_bInUse)
			aTraces[i].Update();
}

void
CBulletTrace::Update()
{
	CVector unused; //! GUESS: unused, inferred from the size of the frame
	if (CTimer::GetTimeInMilliseconds() - m_nCreationTime >= m_nLifeTime)
		m_bInUse = false;
}

CRegisteredMotionBlurStreak CMotionBlurStreaks::aStreaks[NUMMBLURSTREAKS];

void
CMotionBlurStreaks::Init()
{
	for (int32 i = 0; i < NUMMBLURSTREAKS; i++)
		aStreaks[i].m_id = 0;
}

void
CMotionBlurStreaks::Update()
{
	for (int32 i = 0; i < NUMMBLURSTREAKS; i++)
		if (aStreaks[i].m_id != 0)
			aStreaks[i].Update();
}

void
CMotionBlurStreaks::Render()
{
	bool setRenderStates = false;
	for (int32 i = 0; i < NUMMBLURSTREAKS; i++)
		if (aStreaks[i].m_id != 0) {
			if (!setRenderStates) {
				RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
				setRenderStates = true;
				RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
				RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)true);
				RslRenderStateSet(rslRENDERSTATEFOGCOLOR,
					(void *)(uintptr)MakeColour(pTimeCycle->m_nCurrentFogColourRed,
						pTimeCycle->m_nCurrentFogColourGreen, pTimeCycle->m_nCurrentFogColourBlue, 255));
				RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
				RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
				EnableTextureMapping(0);
			}
			aStreaks[i].Render();
		}
	if (setRenderStates) {
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
		EnableTextureMapping(1);
	}
}

void
CMotionBlurStreaks::RegisterStreak(uintptr id, uint8 r, uint8 g, uint8 b, CVector p1, CVector p2)
{
	int32 i;

	for (i = 0; i < NUMMBLURSTREAKS; i++) {
		if (aStreaks[i].m_id == id) {
			// found a streak from last frame
			aStreaks[i].m_red = r;
			aStreaks[i].m_green = g;
			aStreaks[i].m_blue = b;
			aStreaks[i].m_pos1[0] = p1;
			aStreaks[i].m_pos2[0] = p2;
			aStreaks[i].m_isValid[0] = true;
			return;
		}
	}

	for (i = 0; i < NUMMBLURSTREAKS; i++) {
		if (aStreaks[i].m_id == 0) {
			aStreaks[i].m_id = id;
			aStreaks[i].m_red = r;
			aStreaks[i].m_green = g;
			aStreaks[i].m_blue = b;
			aStreaks[i].m_pos1[0] = p1;
			aStreaks[i].m_pos2[0] = p2;
			aStreaks[i].m_isValid[0] = true;
			for (int32 j = 1; j < 3; j++)
				aStreaks[i].m_isValid[j] = false;
			return;
		}
	}
}

void
CRegisteredMotionBlurStreak::Update()
{
	bool wasUpdated;
	bool lastWasUpdated = false;
	for (int32 i = 2; i > 0; i--) {
		m_pos1[i] = m_pos1[i - 1];
		m_pos2[i] = m_pos2[i - 1];
		m_isValid[i] = m_isValid[i - 1];
		wasUpdated = false;
		if (lastWasUpdated || m_isValid[i])
			wasUpdated = true;
		lastWasUpdated = wasUpdated;
	}
	m_isValid[0] = false;
	if (!wasUpdated)
		m_id = 0;
}

void
CRegisteredMotionBlurStreak::Render()
{
	for (int32 i = 0; i < 2; i++)
		if (m_isValid[i] && m_isValid[i + 1]) {
			uint8 a1 = 65 * (3 - i) / 3 >> 1;
			uint8 a2 = 65 * (2 - i) / 3 >> 1;
			StreakVertices[0].SetRGBA(m_red / 2, m_green / 2, m_blue / 2, a1);
			StreakVertices[1].SetRGBA(m_red / 2, m_green / 2, m_blue / 2, a1);
			StreakVertices[2].SetRGBA(m_red / 2, m_green / 2, m_blue / 2, a2);
			StreakVertices[3].SetRGBA(m_red / 2, m_green / 2, m_blue / 2, a2);
			StreakVertices[0].SetPos(m_pos1[i].x, m_pos1[i].y, m_pos1[i].z);
			StreakVertices[1].SetPos(m_pos2[i].x, m_pos2[i].y, m_pos2[i].z);
			StreakVertices[2].SetPos(m_pos1[i + 1].x, m_pos1[i + 1].y, m_pos1[i + 1].z);
			StreakVertices[3].SetPos(m_pos2[i + 1].x, m_pos2[i + 1].y, m_pos2[i + 1].z);
			if (Draw3DBegin(StreakVertices, 4, nil, 1)) {
				REPLAY(ReplayKey((uintptr)&m_pos1[i]);)
				Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, StreakIndexList, 12);
				REPLAY(ReplayKey(0);)
				Draw3DEnd();
			}
		}
}

#define BRIGHTLIGHTS_MAX_DIST 60.0f
#define BRIGHTLIGHTS_FADE_DIST 45.0f
#define CARLIGHTS_MAX_DIST 30.0f
#define CARLIGHTS_FADE_DIST 15.0f
#define TEMPBUFFERVERTSIZE 512
#define TEMPBUFFERINDEXSIZE 1024

int32 CBrightLights::NumBrightLights;
CBrightLight CBrightLights::aBrightLights[NUMBRIGHTLIGHTS];

static float TrafficLightsSide[6] = { -0.09f, 0.09f, 0.162f, 0.09f, -0.09f, -0.162f };
static float TrafficLightsUp[6] = { 0.162f, 0.162f, 0.0f, -0.162f, -0.162f, 0.0f };
static uint16 TrafficLightIndices[4 * 3] = { 0, 1, 5, 1, 2, 3, 1, 3, 4, 1, 4, 5 };
static float LongCarHeadLightsSide[8] = { -0.2f, 0.2f, -0.2f, 0.2f, -0.2f, 0.2f, -0.2f, 0.2f };
static float LongCarHeadLightsFront[8] = { 0.1f, 0.1f, -0.1f, -0.1f, 0.1f, 0.1f, -0.1f, -0.1f };
static float LongCarHeadLightsUp[8] = { 0.1f, 0.1f, 0.1f, 0.1f, -0.1f, -0.1f, -0.1f, -0.1f };
static float SmallCarHeadLightsSide[8] = { -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f };
static float SmallCarHeadLightsFront[8] = { 0.08f, 0.08f, -0.08f, -0.08f, 0.08f, 0.08f, -0.08f, -0.08f };
static float SmallCarHeadLightsUp[8] = { 0.08f, 0.08f, 0.08f, 0.08f, -0.08f, -0.08f, -0.08f, -0.08f };
static float BigCarHeadLightsSide[8] = { -0.15f, 0.15f, -0.15f, 0.15f, -0.15f, 0.15f, -0.15f, 0.15f };
static float BigCarHeadLightsFront[8] = { 0.15f, 0.15f, -0.15f, -0.15f, 0.15f, 0.15f, -0.15f, -0.15f };
static float BigCarHeadLightsUp[8] = { 0.15f, 0.15f, 0.15f, 0.15f, -0.15f, -0.15f, -0.15f, -0.15f };
static float TallCarHeadLightsSide[8] = { -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f, -0.08f, 0.08f };
static float TallCarHeadLightsFront[8] = { 0.08f, 0.08f, -0.08f, -0.08f, 0.08f, 0.08f, -0.08f, -0.08f };
static float TallCarHeadLightsUp[8] = { 0.2f, 0.2f, 0.2f, 0.2f, -0.2f, -0.2f, -0.2f, -0.2f };
static uint16 CubeIndices[12 * 3] = { 0, 2, 1, 1, 2, 3, 3, 5, 1, 3, 7, 5, 2, 7, 3, 2, 6, 7, 4, 0, 1, 4, 1, 5, 6, 0, 4,
	6, 2, 0, 6, 5, 7, 6, 4, 5 };
static float SirenLightsSide[6] = { -0.04f, 0.04f, 0.06f, 0.04f, -0.04f, -0.06f };
static float SirenLightsUp[6] = { 0.06f, 0.06f, 0.0f, -0.06f, -0.06f, 0.0f };

void
CBrightLights::Init()
{
	NumBrightLights = 0;
}

void
CBrightLights::Render()
{
	int32 i, j, k;

	if (NumBrightLights == 0)
		return;

	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, 0);

	TempBufferIndicesStored = 0;
	TempBufferVerticesStored = 0;

	for (i = 0; i < NumBrightLights; i++) {
		if (TempBufferIndicesStored > TEMPBUFFERINDEXSIZE - 40 || TempBufferVerticesStored > TEMPBUFFERVERTSIZE - 40)
			RenderOutGeometryBuffer();

		uint8 r, g, b, a;
		float flicker = (CGeneral::GetRandomNumber() & 0xFF) * 0.2f;
		switch (aBrightLights[i].m_type) {
		case BRIGHTLIGHT_TRAFFIC_RED:
			r = 255;
			g = flicker;
			b = flicker;
			break;
		case BRIGHTLIGHT_TRAFFIC_GREEN:
			r = flicker;
			g = 255;
			b = flicker;
			break;
		case BRIGHTLIGHT_TRAFFIC_YELLOW:
			r = 255;
			g = 128;
			b = flicker;
			break;
		case BRIGHTLIGHT_FRONT_LONG:
		case BRIGHTLIGHT_FRONT_SMALL:
		case BRIGHTLIGHT_FRONT_BIG:
		case BRIGHTLIGHT_FRONT_TALL: r = g = b = 255; break;
		case BRIGHTLIGHT_REAR_LONG:
		case BRIGHTLIGHT_REAR_SMALL:
		case BRIGHTLIGHT_REAR_BIG:
		case BRIGHTLIGHT_REAR_TALL:
			r = 255;
			g = flicker;
			b = flicker;
			break;
		case BRIGHTLIGHT_SIREN:
			r = aBrightLights[i].m_red;
			g = aBrightLights[i].m_green;
			b = aBrightLights[i].m_blue;
			break;
		}

		if (aBrightLights[i].m_camDist < BRIGHTLIGHTS_FADE_DIST)
			a = 255;
		else
			a = 255 *
				(1.0f -
					(aBrightLights[i].m_camDist - BRIGHTLIGHTS_FADE_DIST) /
						(BRIGHTLIGHTS_MAX_DIST - BRIGHTLIGHTS_FADE_DIST));
		// fade car lights down to 31 as they come near
		if (aBrightLights[i].m_type >= BRIGHTLIGHT_FRONT_LONG && aBrightLights[i].m_type <= BRIGHTLIGHT_REAR_TALL) {
			if (aBrightLights[i].m_camDist < CARLIGHTS_FADE_DIST)
				a = 31;
			else if (aBrightLights[i].m_camDist < CARLIGHTS_MAX_DIST)
				a = 31 +
					(255 - 31) *
						((aBrightLights[i].m_camDist - CARLIGHTS_FADE_DIST) /
							(CARLIGHTS_MAX_DIST - CARLIGHTS_FADE_DIST));
		}

		switch (aBrightLights[i].m_type) {
		case BRIGHTLIGHT_TRAFFIC_GREEN:
		case BRIGHTLIGHT_TRAFFIC_YELLOW:
		case BRIGHTLIGHT_TRAFFIC_RED:
			for (j = 0; j < 6; j++) {
				TempVertexBuffer[TempBufferVerticesStored + j].SetRGBA(
					GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(a));
				TempVertexBuffer[TempBufferVerticesStored + j].SetPos(aBrightLights[i].m_pos.x +
						TrafficLightsUp[j] * aBrightLights[i].m_up.x + TrafficLightsSide[j] * aBrightLights[i].m_side.x,
					aBrightLights[i].m_pos.y + TrafficLightsUp[j] * aBrightLights[i].m_up.y +
						TrafficLightsSide[j] * aBrightLights[i].m_side.y,
					aBrightLights[i].m_pos.z + TrafficLightsUp[j] * aBrightLights[i].m_up.z +
						TrafficLightsSide[j] * aBrightLights[i].m_side.z);
			}
			for (k = 0; k < 4 * 3; k++)
				TempBufferRenderIndexList[TempBufferIndicesStored + k] =
					TempBufferVerticesStored + TrafficLightIndices[k];
			TempBufferIndicesStored += 4 * 3;
			TempBufferVerticesStored += 6;
			break;

		case BRIGHTLIGHT_FRONT_LONG:
		case BRIGHTLIGHT_REAR_LONG:
			for (j = 0; j < 8; j++) {
				TempVertexBuffer[TempBufferVerticesStored + j].SetRGBA(
					GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(a));
				TempVertexBuffer[TempBufferVerticesStored + j].SetPos(aBrightLights[i].m_pos.x +
						LongCarHeadLightsUp[j] * aBrightLights[i].m_up.x +
						LongCarHeadLightsSide[j] * aBrightLights[i].m_side.x +
						LongCarHeadLightsFront[j] * aBrightLights[i].m_front.x,
					aBrightLights[i].m_pos.y + LongCarHeadLightsUp[j] * aBrightLights[i].m_up.y +
						LongCarHeadLightsSide[j] * aBrightLights[i].m_side.y +
						LongCarHeadLightsFront[j] * aBrightLights[i].m_front.y,
					aBrightLights[i].m_pos.z + LongCarHeadLightsUp[j] * aBrightLights[i].m_up.z +
						LongCarHeadLightsSide[j] * aBrightLights[i].m_side.z +
						LongCarHeadLightsFront[j] * aBrightLights[i].m_front.z);
			}
			for (k = 0; k < 12 * 3; k++)
				TempBufferRenderIndexList[TempBufferIndicesStored + k] = TempBufferVerticesStored + CubeIndices[k];
			TempBufferIndicesStored += 12 * 3;
			TempBufferVerticesStored += 8;
			break;

		case BRIGHTLIGHT_FRONT_SMALL:
		case BRIGHTLIGHT_REAR_SMALL:
			for (j = 0; j < 8; j++) {
				TempVertexBuffer[TempBufferVerticesStored + j].SetRGBA(
					GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(a));
				TempVertexBuffer[TempBufferVerticesStored + j].SetPos(aBrightLights[i].m_pos.x +
						SmallCarHeadLightsUp[j] * aBrightLights[i].m_up.x +
						SmallCarHeadLightsSide[j] * aBrightLights[i].m_side.x +
						SmallCarHeadLightsFront[j] * aBrightLights[i].m_front.x,
					aBrightLights[i].m_pos.y + SmallCarHeadLightsUp[j] * aBrightLights[i].m_up.y +
						SmallCarHeadLightsSide[j] * aBrightLights[i].m_side.y +
						SmallCarHeadLightsFront[j] * aBrightLights[i].m_front.y,
					aBrightLights[i].m_pos.z + SmallCarHeadLightsUp[j] * aBrightLights[i].m_up.z +
						SmallCarHeadLightsSide[j] * aBrightLights[i].m_side.z +
						SmallCarHeadLightsFront[j] * aBrightLights[i].m_front.z);
			}
			for (k = 0; k < 12 * 3; k++)
				TempBufferRenderIndexList[TempBufferIndicesStored + k] = TempBufferVerticesStored + CubeIndices[k];
			TempBufferIndicesStored += 12 * 3;
			TempBufferVerticesStored += 8;
			break;

		case BRIGHTLIGHT_FRONT_BIG:
		case BRIGHTLIGHT_REAR_BIG:
			for (j = 0; j < 8; j++) {
				TempVertexBuffer[TempBufferVerticesStored + j].SetRGBA(
					GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(a));
				TempVertexBuffer[TempBufferVerticesStored + j].SetPos(aBrightLights[i].m_pos.x +
						BigCarHeadLightsUp[j] * aBrightLights[i].m_up.x +
						BigCarHeadLightsSide[j] * aBrightLights[i].m_side.x +
						BigCarHeadLightsFront[j] * aBrightLights[i].m_front.x,
					aBrightLights[i].m_pos.y + BigCarHeadLightsUp[j] * aBrightLights[i].m_up.y +
						BigCarHeadLightsSide[j] * aBrightLights[i].m_side.y +
						BigCarHeadLightsFront[j] * aBrightLights[i].m_front.y,
					aBrightLights[i].m_pos.z + BigCarHeadLightsUp[j] * aBrightLights[i].m_up.z +
						BigCarHeadLightsSide[j] * aBrightLights[i].m_side.z +
						BigCarHeadLightsFront[j] * aBrightLights[i].m_front.z);
			}
			for (k = 0; k < 12 * 3; k++)
				TempBufferRenderIndexList[TempBufferIndicesStored + k] = TempBufferVerticesStored + CubeIndices[k];
			TempBufferIndicesStored += 12 * 3;
			TempBufferVerticesStored += 8;
			break;

		case BRIGHTLIGHT_FRONT_TALL:
		case BRIGHTLIGHT_REAR_TALL:
			for (j = 0; j < 8; j++) {
				TempVertexBuffer[TempBufferVerticesStored + j].SetRGBA(
					GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(a));
				TempVertexBuffer[TempBufferVerticesStored + j].SetPos(aBrightLights[i].m_pos.x +
						TallCarHeadLightsUp[j] * aBrightLights[i].m_up.x +
						TallCarHeadLightsSide[j] * aBrightLights[i].m_side.x +
						TallCarHeadLightsFront[j] * aBrightLights[i].m_front.x,
					aBrightLights[i].m_pos.y + TallCarHeadLightsUp[j] * aBrightLights[i].m_up.y +
						TallCarHeadLightsSide[j] * aBrightLights[i].m_side.y +
						TallCarHeadLightsFront[j] * aBrightLights[i].m_front.y,
					aBrightLights[i].m_pos.z + TallCarHeadLightsUp[j] * aBrightLights[i].m_up.z +
						TallCarHeadLightsSide[j] * aBrightLights[i].m_side.z +
						TallCarHeadLightsFront[j] * aBrightLights[i].m_front.z);
			}
			for (k = 0; k < 12 * 3; k++)
				TempBufferRenderIndexList[TempBufferIndicesStored + k] = TempBufferVerticesStored + CubeIndices[k];
			TempBufferIndicesStored += 12 * 3;
			TempBufferVerticesStored += 8;
			break;

		case BRIGHTLIGHT_SIREN:
			for (j = 0; j < 6; j++) {
				TempVertexBuffer[TempBufferVerticesStored + j].SetRGBA(
					GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(a));
				TempVertexBuffer[TempBufferVerticesStored + j].SetPos(aBrightLights[i].m_pos.x +
						SirenLightsUp[j] * TheCamera.GetUp().x + SirenLightsSide[j] * TheCamera.GetRight().x,
					aBrightLights[i].m_pos.y + SirenLightsUp[j] * TheCamera.GetUp().y +
						SirenLightsSide[j] * TheCamera.GetRight().y,
					aBrightLights[i].m_pos.z + SirenLightsUp[j] * TheCamera.GetUp().z +
						SirenLightsSide[j] * TheCamera.GetRight().z);
			}
			for (k = 0; k < 4 * 3; k++)
				TempBufferRenderIndexList[TempBufferIndicesStored + k] =
					TempBufferVerticesStored + TrafficLightIndices[k];
			TempBufferIndicesStored += 4 * 3;
			TempBufferVerticesStored += 6;
			break;
		}
	}

	RenderOutGeometryBuffer();
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
	NumBrightLights = 0;
}

void
CBrightLights::RenderOutGeometryBuffer()
{
	if (TempBufferIndicesStored != 0) {
		if (Draw3DBegin(TempVertexBuffer, TempBufferVerticesStored, 0, 1)) {
			Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
			Draw3DEnd();
		}
		TempBufferVerticesStored = 0;
		TempBufferIndicesStored = 0;
	}
}

void
CBrightLights::RegisterOne(
	CVector pos, CVector up, CVector side, CVector front, uint8 type, uint8 red, uint8 green, uint8 blue)
{
	// lights of cars are not drawn any more
	if (type >= BRIGHTLIGHT_FRONT_LONG && type <= BRIGHTLIGHT_REAR_TALL)
		return;
	if (NumBrightLights >= NUMBRIGHTLIGHTS)
		return;

	aBrightLights[NumBrightLights].m_camDist = (pos - TheCamera.GetPosition()).Magnitude();
	if (aBrightLights[NumBrightLights].m_camDist <= BRIGHTLIGHTS_MAX_DIST) {
		aBrightLights[NumBrightLights].m_pos = pos;
		aBrightLights[NumBrightLights].m_up = up;
		aBrightLights[NumBrightLights].m_side = side;
		aBrightLights[NumBrightLights].m_front = front;
		aBrightLights[NumBrightLights].m_type = type;
		aBrightLights[NumBrightLights].m_red = red;
		aBrightLights[NumBrightLights].m_green = green;
		aBrightLights[NumBrightLights].m_blue = blue;
		NumBrightLights++;
	}
}

int32 CShinyTexts::NumShinyTexts;
CShinyText CShinyTexts::aShinyTexts[NUMSHINYTEXTS];

void
CShinyTexts::Init()
{
	NumShinyTexts = 0;
}

void
CShinyTexts::Render()
{
	RslTexture *lastTex = nil;

	if (NumShinyTexts == 0)
		return;

	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
	TempBufferIndicesStored = 0;
	TempBufferVerticesStored = 0;

	for (int32 i = 0; i < NumShinyTexts; i++) {
		if (TempBufferIndicesStored > TEMPBUFFERINDEXSIZE - 64 || TempBufferVerticesStored > TEMPBUFFERVERTSIZE - 64)
			RenderOutGeometryBuffer();

		uint8 r = aShinyTexts[i].m_red;
		uint8 g = aShinyTexts[i].m_green;
		uint8 b = aShinyTexts[i].m_blue;

		switch (aShinyTexts[i].m_type) {
		case SHINYTEXT_WALK:
			if (lastTex != gpWalkDontTex) {
				RenderOutGeometryBuffer();
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpWalkDontTex));
				lastTex = gpWalkDontTex;
			}
			TempVertexBuffer[TempBufferVerticesStored + 0].SetRGBA(
				GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(255));
			TempVertexBuffer[TempBufferVerticesStored + 0].SetPos(
				aShinyTexts[i].m_verts[0].x, aShinyTexts[i].m_verts[0].y, aShinyTexts[i].m_verts[0].z);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetU(aShinyTexts[i].m_texCoords[0].x);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetV(aShinyTexts[i].m_texCoords[0].y);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetRGBA(
				GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(255));
			TempVertexBuffer[TempBufferVerticesStored + 1].SetPos(
				aShinyTexts[i].m_verts[1].x, aShinyTexts[i].m_verts[1].y, aShinyTexts[i].m_verts[1].z);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetU(aShinyTexts[i].m_texCoords[1].x);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetV(aShinyTexts[i].m_texCoords[1].y);
			TempVertexBuffer[TempBufferVerticesStored + 2].SetRGBA(
				GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(255));
			TempVertexBuffer[TempBufferVerticesStored + 2].SetPos(
				aShinyTexts[i].m_verts[2].x, aShinyTexts[i].m_verts[2].y, aShinyTexts[i].m_verts[2].z);
			TempVertexBuffer[TempBufferVerticesStored + 2].SetU(aShinyTexts[i].m_texCoords[2].x);
			TempVertexBuffer[TempBufferVerticesStored + 2].SetV(aShinyTexts[i].m_texCoords[2].y);
			TempVertexBuffer[TempBufferVerticesStored + 3].SetRGBA(
				GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(255));
			TempVertexBuffer[TempBufferVerticesStored + 3].SetPos(
				aShinyTexts[i].m_verts[3].x, aShinyTexts[i].m_verts[3].y, aShinyTexts[i].m_verts[3].z);
			TempVertexBuffer[TempBufferVerticesStored + 3].SetU(aShinyTexts[i].m_texCoords[3].x);
			TempVertexBuffer[TempBufferVerticesStored + 3].SetV(aShinyTexts[i].m_texCoords[3].y);
			TempBufferRenderIndexList[TempBufferIndicesStored + 0] = TempBufferVerticesStored + 0;
			TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored + 1;
			TempBufferRenderIndexList[TempBufferIndicesStored + 2] = TempBufferVerticesStored + 2;
			TempBufferRenderIndexList[TempBufferIndicesStored + 3] = TempBufferVerticesStored + 2;
			TempBufferRenderIndexList[TempBufferIndicesStored + 4] = TempBufferVerticesStored + 1;
			TempBufferRenderIndexList[TempBufferIndicesStored + 5] = TempBufferVerticesStored + 3;
			TempBufferIndicesStored += 6;
			TempBufferVerticesStored += 4;
			break;

		case SHINYTEXT_FLAT:
			if (lastTex != nil) {
				RenderOutGeometryBuffer();
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
				lastTex = nil;
			}
			TempVertexBuffer[TempBufferVerticesStored + 0].SetRGBA(
				GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(255));
			TempVertexBuffer[TempBufferVerticesStored + 0].SetPos(
				aShinyTexts[i].m_verts[0].x, aShinyTexts[i].m_verts[0].y, aShinyTexts[i].m_verts[0].z);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetU(aShinyTexts[i].m_texCoords[0].x);
			TempVertexBuffer[TempBufferVerticesStored + 0].SetV(aShinyTexts[i].m_texCoords[0].y);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetRGBA(
				GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(255));
			TempVertexBuffer[TempBufferVerticesStored + 1].SetPos(
				aShinyTexts[i].m_verts[1].x, aShinyTexts[i].m_verts[1].y, aShinyTexts[i].m_verts[1].z);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetU(aShinyTexts[i].m_texCoords[1].x);
			TempVertexBuffer[TempBufferVerticesStored + 1].SetV(aShinyTexts[i].m_texCoords[1].y);
			TempVertexBuffer[TempBufferVerticesStored + 2].SetRGBA(
				GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(255));
			TempVertexBuffer[TempBufferVerticesStored + 2].SetPos(
				aShinyTexts[i].m_verts[2].x, aShinyTexts[i].m_verts[2].y, aShinyTexts[i].m_verts[2].z);
			TempVertexBuffer[TempBufferVerticesStored + 2].SetU(aShinyTexts[i].m_texCoords[2].x);
			TempVertexBuffer[TempBufferVerticesStored + 2].SetV(aShinyTexts[i].m_texCoords[2].y);
			TempVertexBuffer[TempBufferVerticesStored + 3].SetRGBA(
				GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(255));
			TempVertexBuffer[TempBufferVerticesStored + 3].SetPos(
				aShinyTexts[i].m_verts[3].x, aShinyTexts[i].m_verts[3].y, aShinyTexts[i].m_verts[3].z);
			TempVertexBuffer[TempBufferVerticesStored + 3].SetU(aShinyTexts[i].m_texCoords[3].x);
			TempVertexBuffer[TempBufferVerticesStored + 3].SetV(aShinyTexts[i].m_texCoords[3].y);
			TempBufferRenderIndexList[TempBufferIndicesStored + 0] = TempBufferVerticesStored + 0;
			TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored + 1;
			TempBufferRenderIndexList[TempBufferIndicesStored + 2] = TempBufferVerticesStored + 2;
			TempBufferRenderIndexList[TempBufferIndicesStored + 3] = TempBufferVerticesStored + 2;
			TempBufferRenderIndexList[TempBufferIndicesStored + 4] = TempBufferVerticesStored + 1;
			TempBufferRenderIndexList[TempBufferIndicesStored + 5] = TempBufferVerticesStored + 3;
			TempBufferIndicesStored += 6;
			TempBufferVerticesStored += 4;
			break;
		}
	}

	RenderOutGeometryBuffer();
	NumShinyTexts = 0;

	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
}

void
CShinyTexts::RenderOutGeometryBuffer()
{
	if (TempBufferIndicesStored != 0) {
		if (Draw3DBegin(TempVertexBuffer, TempBufferVerticesStored, nil, 1)) {
			Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
			Draw3DEnd();
		}
		TempBufferVerticesStored = 0;
		TempBufferIndicesStored = 0;
	}
}

void
CShinyTexts::RegisterOne(CVector p0, CVector p1, CVector p2, CVector p3, float u0, float v0, float u1, float v1,
	float u2, float v2, float u3, float v3, uint8 type, uint8 red, uint8 green, uint8 blue, float maxDist)
{
	if (type >= 4 && type <= 11)
		return;
	if (NumShinyTexts >= NUMSHINYTEXTS)
		return;

	aShinyTexts[NumShinyTexts].m_camDist = (p0 - TheCamera.GetPosition()).Magnitude();
	if (aShinyTexts[NumShinyTexts].m_camDist <= maxDist) {
		aShinyTexts[NumShinyTexts].m_verts[0] = p0;
		aShinyTexts[NumShinyTexts].m_verts[1] = p1;
		aShinyTexts[NumShinyTexts].m_verts[2] = p2;
		aShinyTexts[NumShinyTexts].m_verts[3] = p3;
		aShinyTexts[NumShinyTexts].m_texCoords[0].x = u0;
		aShinyTexts[NumShinyTexts].m_texCoords[0].y = v0;
		aShinyTexts[NumShinyTexts].m_texCoords[1].x = u1;
		aShinyTexts[NumShinyTexts].m_texCoords[1].y = v1;
		aShinyTexts[NumShinyTexts].m_texCoords[2].x = u2;
		aShinyTexts[NumShinyTexts].m_texCoords[2].y = v2;
		aShinyTexts[NumShinyTexts].m_texCoords[3].x = u3;
		aShinyTexts[NumShinyTexts].m_texCoords[3].y = v3;
		aShinyTexts[NumShinyTexts].m_type = type;
		aShinyTexts[NumShinyTexts].m_red = red;
		aShinyTexts[NumShinyTexts].m_green = green;
		aShinyTexts[NumShinyTexts].m_blue = blue;
		// fade out from half the distance on
		float halfDist = maxDist * 0.5f;
		if (aShinyTexts[NumShinyTexts].m_camDist > halfDist) {
			float f = 1.0f - (aShinyTexts[NumShinyTexts].m_camDist - halfDist) / halfDist;
			aShinyTexts[NumShinyTexts].m_red *= f;
			aShinyTexts[NumShinyTexts].m_green *= f;
			aShinyTexts[NumShinyTexts].m_blue *= f;
		}
		NumShinyTexts++;
	}
}

C3dMarker C3dMarkers::m_aMarkerArray[NUM3DMARKERS];
CMoneyMessage CMoneyMessages::aMoneyMessages[NUMMONEYMESSAGES];

void
CMoneyMessage::Render()
{
	uint32 nLifeTime = CTimer::GetTimeInMilliseconds() - m_nTimeRegistered;
	if (nLifeTime < 2000) {
		float fLifeTime = nLifeTime / 2000.0f;
		CVector vecIn;
		CVector vecOut;
		vecIn = m_vecPosition + CVector(0.0f, 0.0f, fLifeTime);
		float fDistX, fDistY;
		if (CSprite::CalcScreenCoors(vecIn, &vecOut, &fDistX, &fDistY, true)) {
			fDistX *= (0.7f * fLifeTime + 2.0f) * m_fSize;
			fDistY *= (0.7f * fLifeTime + 2.0f) * m_fSize;
			CFont::SetPropOn();
			CFont::SetBackgroundOff();
			CFont::SetScale(FMin(fDistX / 100.0f, 4.0f), FMin(fDistY / 100.0f, 4.0f));
			CFont::SetCentreOn();
			CFont::SetCentreSize(SCREEN_WIDTH);
			CFont::SetJustifyOff();
			CFont::SetColor(CRGBA(m_Colour.r, m_Colour.g, m_Colour.b, (255.0f - 255.0f * fLifeTime) * m_fOpacity));
			CFont::SetBackGroundOnlyTextOff();
			CFont::SetFontStyle(1);
			CFont::PrintString(vecOut.x, vecOut.y, m_aText);
		}
	} else
		m_nTimeRegistered = 0;
}

void
CMoneyMessages::Init()
{
	for (int32 i = 0; i < NUMMONEYMESSAGES; i++)
		aMoneyMessages[i].m_nTimeRegistered = 0;
}

void
CMoneyMessages::Render()
{
	for (int32 i = 0; i < NUMMONEYMESSAGES; i++)
		if (aMoneyMessages[i].m_nTimeRegistered != 0)
			aMoneyMessages[i].Render();
}

void
CMoneyMessages::RegisterOne(
	CVector vecPos, char *pText, uint8 bRed, uint8 bGreen, uint8 bBlue, float fSize, float fOpacity)
{
	int32 i;
	for (i = 0; aMoneyMessages[i].m_nTimeRegistered != 0 && i < NUMMONEYMESSAGES; i++)
		;

	if (i < NUMMONEYMESSAGES) {
		aMoneyMessages[i].m_nTimeRegistered = CTimer::GetTimeInMilliseconds();
		AsciiToUnicode(pText, aMoneyMessages[i].m_aText);
		aMoneyMessages[i].m_vecPosition = vecPos;
		aMoneyMessages[i].m_Colour.r = bRed;
		aMoneyMessages[i].m_Colour.g = bGreen;
		aMoneyMessages[i].m_Colour.b = bBlue;
		aMoneyMessages[i].m_fSize = fSize;
		aMoneyMessages[i].m_fOpacity = fOpacity;
	}
}

RslElement *
MarkerElementCB(RslElement *element, void *data)
{
	*(RslElement **)data = element;
	return element;
}

bool
C3dMarker::AddMarker(uintptr identifier, uint16 type, float size, uint8 r, uint8 g, uint8 b, uint8 a,
	uint16 pulsePeriod, float pulseFraction, int16 rotateRate)
{
	m_nIdentifier = identifier;

	m_Matrix.SetUnity();

	RslElement *origElement = nil;
	RslElementGroupForAllElements(C3dMarkers::m_pRslElementGroupArray[type], MarkerElementCB, &origElement);

	RslElement *element = RslElementDuplicate(origElement);
	RslNode *node = RslNodeCreate();
	RslElementSetNode(element, node);
	CVisibilityComponents::SetElementRenderCallback(element, nil);

	RslGeometry *geometry = RslElementGetGeometry(element);
	RslGeometryAddFlags(geometry, rslGEOMETRYMODULATEMATERIALCOLOR);

	m_pElement = element;
	m_Matrix.Attach(RslNodeGetMatrix(RslObjectGetParent(element)), false);
	m_pMaterial = RslGeometryGetMaterial(geometry, 0);
	m_fSize = size;
	m_fStdSize = m_fSize;
	m_Color.r = r;
	m_Color.g = g;
	m_Color.b = b;
	m_Color.a = a;
	m_nPulsePeriod = pulsePeriod;
	m_fPulseFraction = pulseFraction;
	m_nRotateRate = rotateRate;
	m_nStartTime = CTimer::GetTimeInMilliseconds();
	m_nType = type;
	return m_pElement != nil;
}

void
C3dMarker::DeleteMarkerObject()
{
	m_nIdentifier = 0;
	m_nStartTime = 0;
	m_bIsUsed = false;
	m_bFindZOnNextPlacement = false;
	m_nType = MARKERTYPE_INVALID;

	RslNode *node = RslObjectGetParent(m_pElement);
	RslElementDestroy(m_pElement);
	RslNodeDestroy(node);
	m_pElement = nil;
}

void
C3dMarker::Render()
{
	if (m_pElement == nil)
		return;

	RslMaterialSetColor(m_pMaterial, &m_Color);

	CMatrix matrix;
	matrix.Attach(m_Matrix.m_attachment, false);
	matrix.Scale(m_fSize, m_fSize, m_fSizeZ);
	matrix.UpdateRW();

	RslNodeUpdateObjects(RslObjectGetParent(m_pElement));
	SetBrightMarkerColours(m_fBrightness);
	if (m_nType != MARKERTYPE_ARROW && m_nType != MARKERTYPE_ARROW2)
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	float *sphere = (float *)RslGeometryGetBoundingSphere(RslElementGetGeometry(m_pElement));
	float radius = sphere[3];
	if (m_nType == MARKERTYPE_CYLINDER)
		sphere[3] = radius * m_fSizeZ;
	RslElementRender(m_pElement);
	if (m_nType != MARKERTYPE_ARROW && m_nType != MARKERTYPE_ARROW2)
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	ReSetAmbientAndDirectionalColours();
	sphere[3] = radius;
}

int32 C3dMarkers::NumActiveMarkers;
RslElementGroup **C3dMarkers::m_pRslElementGroupArray;

void
C3dMarkers::Init(void *data)
{
	for (int32 i = 0; i < NUM3DMARKERS; i++) {
		m_aMarkerArray[i].m_pElement = nil;
		m_aMarkerArray[i].m_nType = MARKERTYPE_INVALID;
		m_aMarkerArray[i].m_bIsUsed = false;
		m_aMarkerArray[i].m_bFindZOnNextPlacement = false;
		m_aMarkerArray[i].m_nIdentifier = 0;
		m_aMarkerArray[i].m_Color.r = 255;
		m_aMarkerArray[i].m_Color.g = 255;
		m_aMarkerArray[i].m_Color.b = 255;
		m_aMarkerArray[i].m_Color.a = 255;
		m_aMarkerArray[i].m_nPulsePeriod = 1024;
		m_aMarkerArray[i].m_nRotateRate = 5;
		m_aMarkerArray[i].m_nStartTime = 0;
		m_aMarkerArray[i].m_fPulseFraction = 0.25f;
		m_aMarkerArray[i].m_fStdSize = 1.0f;
		m_aMarkerArray[i].m_fSize = 1.0f;
		m_aMarkerArray[i].m_fBrightness = 1.0f;
		m_aMarkerArray[i].m_fCameraRange = 0.0f;
		m_aMarkerArray[i].m_bFadeOut = false;
	}
	NumActiveMarkers = 0;
	m_pRslElementGroupArray = (RslElementGroup **)data;
}

void
C3dMarkers::Shutdown()
{
	for (int32 i = 0; i < NUM3DMARKERS; i++)
		if (m_aMarkerArray[i].m_pElement != nil)
			m_aMarkerArray[i].DeleteMarkerObject();
}

void
C3dMarkers::Render()
{
	NumActiveMarkers = 0;
	ActivateDirectional();
	for (int32 i = 0; i < NUM3DMARKERS; i++) {
		C3dMarker *marker = &m_aMarkerArray[i];
		if (marker->m_bIsUsed) {
			if (marker->m_fSize != marker->m_fSizeZ || marker->m_fCameraRange < 150.0f) {
				marker->m_Matrix.UpdateRW();
				bool render = true;
				if (marker->m_bFadeOut) {
					marker->m_Color.a -= 12;
					if (marker->m_Color.a == 0 || marker->m_Color.a > 243) {
						marker->DeleteMarkerObject();
						continue;
					}
				}
				if (i > 0)
					for (int32 j = 0; j < i; j++)
						if (m_aMarkerArray[j].m_Matrix == marker->m_Matrix) {
							render = false;
							break;
						}
				if (render) {
					marker->Render();
					if (marker->m_nType == MARKERTYPE_ARROW)
						CCoronas::RegisterCorona((uintptr)marker, marker->m_Color.r, marker->m_Color.g,
							marker->m_Color.b, 132, marker->m_Matrix.GetPosition(), 2.2f * marker->m_fSize,
							50.0f * TheCamera.LODDistMultiplier, (uint8)CCoronas::TYPE_STAR, 0, 0, 0, 0, 0.0f);
				}
			}
			if (!marker->m_bFadeOut)
				marker->m_bIsUsed = false;
			NumActiveMarkers++;
		} else if (marker->m_pElement != nil)
			marker->DeleteMarkerObject();
	}
}

#define IS_ARROW(type) ((type) == MARKERTYPE_ARROW || (type) == MARKERTYPE_ARROW2)

// turn the arrow towards the target (the original has this code three times in PlaceMarker)
#define POINT_MARKER_AT(marker, pos, target) \
	{ \
		marker->m_Matrix.SetRotateX(DEGTORAD(-20.0f)); \
		marker->m_Matrix.px = 0.0f; \
		marker->m_Matrix.py = 0.0f; \
		marker->m_Matrix.pz = 0.0f; \
		marker->m_Matrix.pw = 1.0f; \
		CVector fwd(target->x - pos.x, target->y - pos.y, 0.0f); \
		if (fwd.MagnitudeSqr() < 0.0001f) \
			fwd.x = 1.0f; \
		fwd.Normalise(); \
		CVector up(0.0f, 0.0f, 1.0f); \
		CVector right = CrossProduct(up, fwd); \
		right.Normalise(); \
		CMatrix mat; \
		mat.rx = right.x; \
		mat.ry = right.y; \
		mat.rz = right.z; \
		mat.fx = fwd.x; \
		mat.fy = fwd.y; \
		mat.fz = fwd.z; \
		mat.ux = up.x; \
		mat.uy = up.y; \
		mat.uz = up.z; \
		mat.rw = 1.0f; \
		mat.fw = 1.0f; \
		mat.uw = 1.0f; \
		mat.pw = 1.0f; \
		mat.px = 0.0f; \
		mat.py = 0.0f; \
		mat.pz = 0.0f; \
		mat *= marker->m_Matrix; \
		marker->m_Matrix = mat; \
	}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
SetMarkerPos(C3dMarker *marker, const CVector &pos)
{
	marker->m_Matrix.px = pos.x;
	marker->m_Matrix.py = pos.y;
	marker->m_Matrix.pz = pos.z;
} // name ours

C3dMarker *
C3dMarkers::PlaceMarker(uintptr identifier, uint16 type, CVector pos, float size, uint8 r, uint8 g, uint8 b, uint8 a,
	uint16 pulsePeriod, float pulseFraction, int16 rotateRate, const CVector *target, float sizeZ, uint8 movePos,
	uint8 fadeOut)
{
	C3dMarker *pMarker = nil;
	float angle;
	CVector playerPos = FindPlayerCentreOfWorld(0);
	float dist = SQR(pos.x - playerPos.x) + SQR(pos.y - playerPos.y);
	dist = Sqrt(dist);

	if (type != MARKERTYPE_ARROW && type != MARKERTYPE_CYLINDER && type != MARKERTYPE_ARROW2)
		return nil;

	for (int32 i = 0; i < NUM3DMARKERS; i++)
		if (!m_aMarkerArray[i].m_bIsUsed && m_aMarkerArray[i].m_nIdentifier == identifier) {
			pMarker = &m_aMarkerArray[i];
			break;
		}

	if (pMarker == nil) {
		for (int32 i = 0; i < NUM3DMARKERS; i++)
			if (m_aMarkerArray[i].m_nType == MARKERTYPE_INVALID) {
				pMarker = &m_aMarkerArray[i];
				break;
			}
	}

	if (pMarker == nil && IS_ARROW(type)) {
		for (int32 i = 0; i < NUM3DMARKERS; i++)
			if (dist < m_aMarkerArray[i].m_fCameraRange && m_aMarkerArray[i].m_nType == MARKERTYPE_ARROW &&
				(pMarker == nil || m_aMarkerArray[i].m_fCameraRange > pMarker->m_fCameraRange))
				pMarker = &m_aMarkerArray[i];
		if (pMarker != nil)
			pMarker->m_nType = MARKERTYPE_INVALID;
	}

	if (pMarker == nil)
		return pMarker;

	pMarker->m_fCameraRange = dist;
	if (pMarker->m_nIdentifier == identifier && pMarker->m_nType == type) {
		if (IS_ARROW(type)) {
			pMarker->m_Color.r = r;
			pMarker->m_Color.g = g;
			pMarker->m_Color.b = b;
			if (dist < 25.0f) {
				if (dist > 5.0f) {
					float shrink = (25.0f - dist) * 0.3f;
					pMarker->m_fStdSize = size - size * shrink / 20.0f;
				} else
					pMarker->m_fStdSize = size - size * 0.3f;
			} else
				pMarker->m_fStdSize = size;
		} else if (type == MARKERTYPE_CYLINDER) {
			pMarker->m_Color.r = r;
			pMarker->m_Color.g = g;
			pMarker->m_Color.b = b;
			if (dist < size + 12.0f) {
				if (dist > size + 1.0f)
					pMarker->m_Color.a = (float)a * (1.0f - (size + 12.0f - dist) * 0.7f / 11.0f);
				else
					pMarker->m_Color.a = (float)a * 0.3f;
			} else
				pMarker->m_Color.a = a;
		}
		angle = ((CTimer::GetTimeInMilliseconds() - pMarker->m_nStartTime) & (pMarker->m_nPulsePeriod - 1));
		angle = angle * TWOPI / pMarker->m_nPulsePeriod;
		pMarker->m_fSize = pMarker->m_fStdSize - pulseFraction * pMarker->m_fStdSize * Sin(angle);
		if (sizeZ > 0.0f)
			pMarker->m_fSizeZ = sizeZ;
		else
			pMarker->m_fSizeZ = pMarker->m_fSize;

		if (IS_ARROW(type)) {
			float bob = Sin(angle) * 0.25f;
			pos.z += pMarker->m_fStdSize * bob;
		} else if (type == MARKERTYPE_0) {
			float s = Sin(angle);
			if (s > 0.0f) {
				float bob = s * 0.7f;
				pMarker->m_Color.a = a + a * bob;
			} else {
				float bob = s * 0.4f;
				pMarker->m_Color.a = a + a * bob;
			}
		}
		if (pMarker->m_nRotateRate != 0) {
			CVector oldPos = pMarker->m_Matrix.GetPosition();
			pMarker->m_Matrix.RotateZ(DEGTORAD(pMarker->m_nRotateRate * CTimer::GetTimeStep()));
			SetMarkerPos(pMarker, oldPos);
		}
		if (type == MARKERTYPE_ARROW) {
			if (target)
				POINT_MARKER_AT(pMarker, pos, target)
			SetMarkerPos(pMarker, pos);
		}
		if (IS_ARROW(type)) {
			if (target)
				POINT_MARKER_AT(pMarker, pos, target)
			SetMarkerPos(pMarker, pos);
		}
		if (movePos)
			SetMarkerPos(pMarker, pos);

		if (pMarker->m_bFindZOnNextPlacement) {
			if (SQR(playerPos.x - pos.x) + SQR(playerPos.y - pos.y) < SQR(100.0f) &&
				CColStore::HasCollisionLoaded(pos)) {
				float z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, nil);
				if (z != 0.0f)
					pMarker->m_Matrix.pz = z - 0.05f * size;
				pMarker->m_bFindZOnNextPlacement = false;
			}
		}
	} else {
		if (pMarker->m_nIdentifier != 0)
			pMarker->DeleteMarkerObject();

		pMarker->AddMarker(identifier, type, size, r, g, b, a, pulsePeriod, pulseFraction, rotateRate);
		if (type == MARKERTYPE_CYLINDER || type == MARKERTYPE_0 || type == MARKERTYPE_3) {
			if (SQR(playerPos.x - pos.x) + SQR(playerPos.y - pos.y) < SQR(100.0f) &&
				CColStore::HasCollisionLoaded(pos)) {
				float z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f, nil);
				if (z != 0.0f)
					pos.z = z - 0.05f * size;
				pMarker->m_bFindZOnNextPlacement = false;
			} else
				pMarker->m_bFindZOnNextPlacement = true;
		}
		if (sizeZ > 0.0f)
			pMarker->m_fSizeZ = sizeZ;
		else
			pMarker->m_fSizeZ = pMarker->m_fSize;
		pMarker->m_Matrix.SetTranslate(pos.x, pos.y, pos.z);
		if (type == MARKERTYPE_3) {
			pMarker->m_Matrix.RotateX(PI);
			SetMarkerPos(pMarker, pos);
		}
		if (IS_ARROW(type)) {
			if (dist < 25.0f) {
				if (dist > 5.0f) {
					float shrink = (25.0f - dist) * 0.3f;
					pMarker->m_fStdSize = size - size * shrink / 20.0f;
				} else
					pMarker->m_fStdSize = size - size * 0.3f;
			} else
				pMarker->m_fStdSize = size;
			if (IS_ARROW(type)) {
				float bob = Sin(0.0f) * 0.25f;
				pos.z += pMarker->m_fStdSize * bob;
			}
			if (target)
				POINT_MARKER_AT(pMarker, pos, target)
			SetMarkerPos(pMarker, pos);
			angle = ((CTimer::GetTimeInMilliseconds() - pMarker->m_nStartTime) & (pMarker->m_nPulsePeriod - 1));
			pMarker->m_fSize = pMarker->m_fStdSize -
				pulseFraction * pMarker->m_fStdSize * Sin(angle * TWOPI / pMarker->m_nPulsePeriod);
		} else if (type == MARKERTYPE_CYLINDER) {
			if (dist < size + 12.0f) {
				if (dist > size + 1.0f)
					pMarker->m_Color.a = (float)a * (1.0f - (size + 12.0f - dist) * 0.7f / 11.0f);
				else
					pMarker->m_Color.a = (float)a * 0.3f;
			} else
				pMarker->m_Color.a = a;
		}
		pMarker->m_Matrix.UpdateRW();
	}
	pMarker->m_bIsUsed = true;
	pMarker->m_bFadeOut = fadeOut != 0;
	return pMarker;
}

float gMarkerSetAlpha = 0.7f; // 3d6758, name ours

C3dMarker *
C3dMarkers::PlaceMarkerSet(uintptr id, uint16 type, CVector &pos, float size, uint8 r, uint8 g, uint8 b, uint8 a,
	uint16 pulsePeriod, float pulseFraction, int16 rotateRate)
{
	a = a * gMarkerSetAlpha;
	C3dMarker *marker = PlaceMarker(id, type, pos, size, r, g, b, a, pulsePeriod, pulseFraction, 1, nil, 0.0f, 0, 0);
	PlaceMarker(id, type, pos, size * 0.93f, r, g, b, a, pulsePeriod, pulseFraction, 2, nil, 0.0f, 0, 0);
	PlaceMarker(id, type, pos, size * 0.86f, r, g, b, a, pulsePeriod, pulseFraction, -1, nil, 0.0f, 0, 0);
	return marker;
}

C3dMarker *
C3dMarkers::CopyMarker(uintptr id, uintptr newId, uint8 movePos, uint8 fadeOut)
{
	for (int32 i = 0; i < NUM3DMARKERS; i++)
		if (m_aMarkerArray[i].m_nIdentifier == id)
			return PlaceMarker(newId, m_aMarkerArray[i].m_nType,
				CVector(m_aMarkerArray[i].m_Matrix.px, m_aMarkerArray[i].m_Matrix.py, m_aMarkerArray[i].m_Matrix.pz),
				m_aMarkerArray[i].m_fSize, m_aMarkerArray[i].m_Color.r, m_aMarkerArray[i].m_Color.g,
				m_aMarkerArray[i].m_Color.b, m_aMarkerArray[i].m_Color.a, m_aMarkerArray[i].m_nPulsePeriod,
				m_aMarkerArray[i].m_fPulseFraction, m_aMarkerArray[i].m_nRotateRate, nil, 100.0f, movePos, fadeOut);
	return nil;
}
