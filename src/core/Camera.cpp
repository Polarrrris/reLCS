// Camera.cpp: CCamera, CCamPathSplines
#include "vu0.h"
#include "camera.h"
#include "garages.h"
#include "world.h"
#include "ped.h"
#include "vehicle.h"
#include "train.h"
#include "timer.h"
#include "general.h"
#include "render.h"
#include "renderer.h"
#include "sprite2d.h"
#include "game.h"
#include "hud.h"
#include "dmaudio.h"
#include "streaming.h"
#include "heap.h"
#include "filemgr.h"
#include "frontend.h"
#include "mblur.h"
#include "entityext.h"
#include "waterlevel.h"
#include "ZoneCull.h"
#include "particle.h"

// the comparisons need the index as an int32; CPhysical::ProcessShiftSectorList needs GetModelIndex() as an int16

// abbreviate a few things
#define PLAYER (CWorld::Players[CWorld::PlayerInFocus].m_pPed)

enum {
	OBBE_WHEEL,
	OBBE_1,
	OBBE_2,
	OBBE_3,
	OBBE_1STPERSON,
	OBBE_5,
	OBBE_ONSTRING,
	OBBE_COPCAR,
	OBBE_COPCAR_WHEEL,
	OBBE_9,
	OBBE_10,
	OBBE_11,
	OBBE_12,
	OBBE_13,
	OBBE_14,
	OBBE_15,
	OBBE_16,
	OBBE_17,
	OBBE_18,
	OBBE_19,
	OBBE_ONSTRING_HELI,
	OBBE_INVALID
};

bool bDidWeProcessAnyCinemaCam = false;
float TargetCloseInDist = 2.0837801f; // the four are set in CCamera::Init; names ours
float TargetZoomGroundOne = -0.55f;
float TargetZoomGroundTwo = 1.5f;
float TargetZoomGroundThree = 3.5f;
static bool bSwitchedToObbeCam = false;
float TrainSpeedToLeaveNodeCam = 0.001f; // name ours
float fRangePlayerRadius = 0.5f;
float fCloseNearClipLimit = 0.15f;
float fAvoidProbTimerDamp = 0.9f;
float fAvoidTweakFOV = 1.15f;
bool bAvoidTest1 = false;
// interpolation from MODE_SPECIAL_FIXED_FOR_SYPHON and to MODE_SYPHON; names ours
float FixedSyphonStopMoving = 0.2f;
float FixedSyphonStopCatchUp = 0.8f;
uint32 FixedSyphonDuration = 1000;
float SyphonStopMoving = 0.0f;
float SyphonStopCatchUp = 1.0f;
uint32 SyphonDuration = 400;
#define DEFAULT_NEAR 0.9f
#define CAM_DEFAULT_NEAR 0.1125f // name ours
int16 DebugCamMode = 0;

const float ZOOM_ONE_DISTANCE[] = { -1.0f, -0.2f, -3.2f, 0.05f, -2.41f };
const float ZOOM_TWO_DISTANCE[] = { 2.0f, 2.2f, 1.65f, 2.9f, 6.49f };
const float ZOOM_THREE_DISTANCE[] = { 6.0f, 6.0f, 15.9f, 15.9f, 15.0f };

int32 WideScreenBorderTop = -22; // names ours
int32 WideScreenBorderBottom = 46;

int32 SequenceOfCarCams[16] = {
	OBBE_WHEEL, OBBE_COPCAR, OBBE_3, OBBE_1, OBBE_3, OBBE_COPCAR_WHEEL, OBBE_2, OBBE_3, OBBE_COPCAR_WHEEL, OBBE_COPCAR,
	OBBE_2, OBBE_3, OBBE_5, OBBE_3,
	OBBE_ONSTRING // actually unused...
};
int32 SequenceOfHeliCams[6] = { OBBE_14, OBBE_15, OBBE_16, OBBE_17, OBBE_18, OBBE_19 };
int32 SequenceOfPedCams[5] = { OBBE_9, OBBE_10, OBBE_11, OBBE_12, OBBE_13 };

void EnsureAsMuchOfStreamingMemIsAsMovableAsPossible();

// 287b78
void
CCamera::AvoidTheGeometry(const CVector &Source, const CVector &TargetPos, CVector &NewSource, float FOV)
{
	static float fClearGeomAmount = 0.0f;
	static float fClearGeomAmountSpeed = 0.0f;
	float Beta = 0.0f;
	float Alpha = 0.0f;
	CVector vDist = TargetPos - Source;
	m_vecClearGeometryVec = CVector(0.0f, 0.0f, 0.0f);
	float fDistOnGround = vDist.Magnitude2D();
	float fDist = Sqrt(vDist.MagnitudeSqr());

	if (vDist.x != 0.0f || vDist.y != 0.0f)
		Beta = CGeneral::GetATanOfXY(vDist.x, vDist.y);
	else
		Beta = CGeneral::GetATanOfXY(fx, fy);
	if (fDistOnGround != 0.0f || vDist.z != 0.0f)
		Alpha = CGeneral::GetATanOfXY(fDistOnGround, vDist.z);

	CVector Front(Cos(Beta) * Cos(Alpha), Sin(Beta) * Cos(Alpha), Sin(Alpha));
	CVector ClipPoint1 = TargetPos - Front * fDist;
	NewSource = ClipPoint1;
	Front.Normalise();

	// Clip camera source
	CColPoint point;
	CEntity *entity = nil;
	CWorld::pIgnoreEntity = pTargetEntity;
	if (CWorld::ProcessLineOfSight(
			TargetPos, NewSource, point, entity, true, false, false, true, false, false, true, false, false)) {
		ClipPoint1 = point.GetPoint();
		NewSource = point.GetPoint();
		if (bAvoidTest1) {
			if (CWorld::ProcessLineOfSight(
					NewSource, TargetPos, point, entity, false, true, true, true, false, false, true, false, false)) {
				if ((NewSource - point.GetPoint()).Magnitude() < RslCameraGetNearClipPlane(Scene.camera))
					NewSource = point.GetPoint();
				else if ((NewSource - ClipPoint1).Magnitude() < RslCameraGetNearClipPlane(Scene.camera))
					NewSource = ClipPoint1;
			}
		}
	}
	CWorld::pIgnoreEntity = nil;

	CVector vNewDist = TargetPos - NewSource;
	vDist = vNewDist;
	fDist = vDist.Magnitude();
	if (FindPlayerPed()) {
		fDist -= fRangePlayerRadius;
		if (fDist < RslCameraGetNearClipPlane(Scene.camera))
			RslCameraSetNearClipPlane(Scene.camera, Max(fDist, fCloseNearClipLimit));
	}

	float ViewPlaneSize = Tan(DEGTORAD(FOV) / 2.0f);
	if (CMenuManager::m_PrefsFogLightEffects) // both arms gave the same code; perhaps the wide screen setting
		ViewPlaneSize *= fAvoidTweakFOV * CDraw::GetAspectRatio();
	else
		ViewPlaneSize *= fAvoidTweakFOV * CDraw::GetAspectRatio();
	float Near = RslCameraGetNearClipPlane(Scene.camera);
	float fClearGeomTarget = 0.0f;
	float ViewPlaneWidth = Near * ViewPlaneSize;
	// centre of the near plane
	ClipPoint1.x = NewSource.x + Near * Front.x;
	ClipPoint1.y = NewSource.y + Near * Front.y;
	ClipPoint1.z = NewSource.z + Near * Front.z;
	if (CWorld::TestSphereAgainstWorld(
			ClipPoint1, ViewPlaneWidth, nil, true, false, false, true, false, true, false, false)) {
		CVector CenterToCol = gaTempSphereColPoints[0].GetPoint() - ClipPoint1;
		CVector CamToCol = gaTempSphereColPoints[0].GetPoint() - NewSource;
		float FrontDist = DotProduct(CamToCol, Front);
		if (FrontDist > fCloseNearClipLimit && FrontDist < DEFAULT_NEAR) {
			if (FrontDist < RslCameraGetNearClipPlane(Scene.camera))
				RslCameraSetNearClipPlane(Scene.camera, FrontDist);
		} else if (FrontDist < fCloseNearClipLimit)
			RslCameraSetNearClipPlane(Scene.camera, fCloseNearClipLimit);

		float ColDepth = ViewPlaneWidth - CenterToCol.Magnitude(); // amount of radius in collision
		CenterToCol.Normalise();
		CVector Normal = gaTempSphereColPoints[0].GetNormal();
		Normal.Normalise();
		CVector Move = ColDepth * CenterToCol;
		if (DotProduct(Normal, -CenterToCol) < 0.0f)
			Normal = -Normal; // always push away from col surface

		m_vecClearGeometryVec = DotProduct(Normal, -Move) * Normal; // move source so this point is out of collision
		fClearGeomTarget = 1.0f;

		if (pTargetEntity && pTargetEntity->IsPed() &&
			RslCameraGetNearClipPlane(Scene.camera) < 2.0f * fCloseNearClipLimit) {
			float TargetNormalDir = DotProduct(Normal, pTargetEntity->GetForward());
			if (TargetNormalDir < 0.0f) {
				// target looking towards collision
				if (m_fAvoidTheGeometryProbsTimer < 0.0f)
					m_fAvoidTheGeometryProbsTimer = 0.0f;
				m_fAvoidTheGeometryProbsTimer += CTimer::GetTimeStep();
			} else if (TargetNormalDir > 0.5f) {
				// target looking away from collision
				if (m_fAvoidTheGeometryProbsTimer > 0.0f)
					m_fAvoidTheGeometryProbsTimer = 0.0f;
				m_fAvoidTheGeometryProbsTimer -= CTimer::GetTimeStep();
			}

			if (m_nAvoidTheGeometryProbsDirn == 0) {
				if (CrossProduct(EntityPos(pTargetEntity) - NewSource, Normal).z > 0.0f)
					m_nAvoidTheGeometryProbsDirn = -1;
				else
					m_nAvoidTheGeometryProbsDirn = 1;
			}
		}
	}

	m_fAvoidTheGeometryProbsTimer *= Pow(fAvoidProbTimerDamp, CTimer::GetTimeStep());
	WellBufferMe(fClearGeomTarget, &fClearGeomAmount, &fClearGeomAmountSpeed, 0.2f, 0.05f, false);

	m_vecClearGeometryVec = fClearGeomAmount * m_vecClearGeometryVec;
	m_bMoveCamToAvoidGeom = true;
}

// 28cc58
void
CamShakeNoPos(CCamera *camera, float strength)
{
	float curForce = MaxA(
		MinA(camera->m_fCamShakeForce - (CTimer::GetTimeInMilliseconds() - camera->m_uiCamShakeStart) / 1000.0f, 2.0f),
		0.0f);
	if (strength > curForce) {
		camera->m_fCamShakeForce = strength;
		camera->m_uiCamShakeStart = CTimer::GetTimeInMilliseconds();
	}
}

// 28ccf0
void
CCamera::CamShake(float strength, float x, float y, float z)
{
	CVector dist;
	dist.x = Cams[ActiveCam].Source.x - x;
	dist.y = Cams[ActiveCam].Source.y - y;
	dist.z = Cams[ActiveCam].Source.z - z;
	// a bit complicated...
	float dist2d = Sqrt(SQR(dist.x) + SQR(dist.y));
	float dist3d = Sqrt(SQR(dist2d) + SQR(dist.z));
	if (dist3d > 100.0f)
		dist3d = 100.0f;
	if (dist3d < 0.0f)
		dist3d = 0.0f;
	float mult = 1.0f + dist3d * -0.01f;

	float curForce = MaxA(
		MinA((m_fCamShakeForce - (CTimer::GetTimeInMilliseconds() - m_uiCamShakeStart) / 1000.0f) * mult, 2.0f), 0.0f);
	strength = mult * strength;
	if (strength > curForce) {
		m_fCamShakeForce = strength;
		m_uiCamShakeStart = CTimer::GetTimeInMilliseconds();
	}
}

// 28ce60
void
CCamera::ClearPlayerWeaponMode()
{
	if (CSpecialFX::bSnapShotActive == true)
		return;
	m_mblur.ClearSniperBlur();
	PlayerWeaponMode.Mode = CCam::MODE_NONE;
	PlayerWeaponMode.MaxZoom = 1;
	PlayerWeaponMode.MinZoom = -1;
	PlayerWeaponMode.Duration = 0.0f;
	if (!CHud::unk_3da048)
		CHud::bScriptDontDisplayRadar = false;
}

// 28ceb0
void
CCamera::DeleteCutSceneCamDataMemory()
{
	for (int32 i = 0; i < MAX_NUM_OF_SPLINETYPES; i++)
		if (m_arrPathArray[i].m_arr_PathData) {
			delete[] m_arrPathArray[i].m_arr_PathData;
			m_arrPathArray[i].m_arr_PathData = nil;
		}
}

// 28cf00
void
CCamera::DontProcessObbeCinemaCamera()
{
	bDidWeProcessAnyCinemaCam = false;
}

// 28cf08
void
CCamera::DrawBordersForWideScreen()
{
	if (!CMenuManager::m_PrefsFogLightEffects) {
		CSprite2d::DrawRect(CRect(0.0f, m_ScreenReductionPercentage * 1.36f - WideScreenBorderTop, 480.0f, -5.0f),
			CRGBA(0, 0, 0, 255), true);
		CSprite2d::DrawRect(
			CRect(0.0f, 272.0f, 480.0f, 272.0f - m_ScreenReductionPercentage * 1.36f - WideScreenBorderBottom),
			CRGBA(0, 0, 0, 255), true);
	}
}

// 28d038
void
CCamera::Fade(float timeout, int16 direction)
{
	if (GetScreenFadeStatus() == FADE_2 && direction != FADE_OUT) {
		FrontEndMenuManager.unk_342a40();
		CTimer::Suspend();
		Process();
		DebugPrintf(
			"---- Loading Scene for Camera at {%f, %f, %f} ----\n", GetPosition().x, GetPosition().y, GetPosition().z);
		CStreaming::LoadScene(GetPosition());
		EnsureAsMuchOfStreamingMemIsAsMovableAsPossible();
		cSmallHeap::msInstance.DefragmentAll();
		CStreaming::FixupAfterDefrag();
		CTimer::Resume();
	}
	m_bFading = true;
	m_bFadingStatusForScript = true;
	m_iFadingDirection = direction;
	m_fTimeToFadeOut = timeout;
	m_uiFadeTimeStarted = CTimer::GetTimeInMilliseconds();
	if (!m_bIgnoreFadingStuffForMusic) {
		m_bMusicFading = true;
		m_iMusicFadingDirection = direction;
		m_fTimeToFadeMusic = timeout;
		m_uiFadeTimeStartedMusic = CTimer::GetTimeInMilliseconds();
	}
}

// 28d170
void
CCamera::FinishCutscene()
{
	SetPercentAlongCutScene(100.0f);
	m_fPositionAlongSpline = 1.0f;
	m_bcutsceneFinished = true;
}

CCamera TheCamera; // 299710 (table: CCamera::CCamera) is the static initialiser of this file and Cam.cpp together
CVector vecHeadCamOffset(0.06f, 0.05f, 0.0f); // 0x43D900, set at 299710, no reader left
CVector vecWheelCamBoatOffset(-0.5f, -0.8f, 0.3f);
CVector vecWheelCamBoatOffsetAlt(0.2f, -0.2f, 0.3f);
// 28d1b0
bool
CCamera::Find3rdPersonCamTargetVector(float dist, CVector pos, CVector &source, CVector &target)
{
	if (CPad::GetPad(0)->GetLookBehindForPed()) {
		source = pos;
		target = source + dist * Cams[ActiveCam].CamTargetEntity->GetForward();
	} else {
		float multX = 1.8f * CDraw::GetAspectRatio();
		float halfFov = 0.5f * Cams[ActiveCam].FOV;
		float multY = 0.9f * Cams[ActiveCam].FOV;
		float angleX = DEGTORAD((m_f3rdPersonCHairMultX - 0.5f) * multX * halfFov);
		float angleY = DEGTORAD((0.5f - m_f3rdPersonCHairMultY) * multY);
		source = Cams[ActiveCam].Source;
		target = Cams[ActiveCam].Front;
		target += Cams[ActiveCam].Up * Tan(angleY);
		target += CrossProduct(Cams[ActiveCam].Front, Cams[ActiveCam].Up) * Tan(angleX);
		target.Normalise();
		source += DotProduct(pos - source, target) * target;
		target = source + dist * target;
		return true;
	}
	return false;
}

// 28d570
float
CCamera::Find3rdPersonQuickAimPitch()
{
	float mult = 0.9f * Cams[ActiveCam].FOV;
	float rot = (0.5f - m_f3rdPersonCHairMultY) * mult;
	rot = DEGTORAD(rot);
	rot += Asin(Max(-1.0f, Min(1.0f, Cams[ActiveCam].Front.z)));
	return -rot;
}

// 28d618
uint32
CCamera::GetCutSceneFinishTime()
{
	uint32 cam = ActiveCam;
	if (Cams[cam].Mode == CCam::MODE_FLYBY)
		return Cams[cam].m_uiFinishTime;
	uint32 nextCam = (cam + 1) % 2;
	if (Cams[nextCam].Mode == CCam::MODE_FLYBY)
		return Cams[nextCam].m_uiFinishTime;
	return 0;
}

// 28d668
uint8
CCamera::GetFading()
{
	return m_bFading;
}

// 28d670
uint8
CCamera::GetFadingStatusForScript()
{
	return m_bFadingStatusForScript;
}

// 28d678
int32
CCamera::GetFadingDirection()
{
	if (!m_bFading)
		return FADE_NONE;
	return m_iFadingDirection == FADE_IN;
}

// 28d6a0
uint8
CCamera::Get_Just_Switched_Status()
{
	return m_bJust_Switched;
}

// 28d6a8
int32
CCamera::GetScreenFadeStatus()
{
	if (m_fFLOATingFade == 0.0f)
		return FADE_0;
	if (m_fFLOATingFade == 255.0f)
		return FADE_2;
	return FADE_1;
}

// 28d6f0
CVector &
CCamera::GetGameCamPosition()
{
	return m_vecGameCamPos;
}

// 28d6f8
bool
CCamera::GetLookingLRBFirstPerson()
{
	if (Cams[ActiveCam].Mode == CCam::MODE_1STPERSON && Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD)
		return true;
	return false;
}

// 28d738
int32
CCamera::GetLookDirection()
{
	if (Cams[ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING || Cams[ActiveCam].Mode == CCam::MODE_1STPERSON ||
		Cams[ActiveCam].Mode == CCam::MODE_BEHINDBOAT || Cams[ActiveCam].Mode == CCam::MODE_FOLLOWPED)
		if (Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD)
			return Cams[ActiveCam].DirectionWasLooking;
	return LOOKING_FORWARD;
}

// 28d7b0
bool
CCamera::GetLookingForwardFirstPerson()
{
	if (Cams[ActiveCam].Mode == CCam::MODE_1STPERSON && Cams[ActiveCam].DirectionWasLooking == LOOKING_FORWARD)
		return true;
	return false;
}

// 28d7f0
bool
CCamera::GetArrPosForVehicleType(eVehicleAppearance apperance, int32 &index)
{
	switch (apperance) {
	case VEHICLE_APPEARANCE_CAR: index = 0; return true;
	case VEHICLE_APPEARANCE_BIKE: index = 1; return true;
	case VEHICLE_APPEARANCE_HELI: index = 2; return true;
	case VEHICLE_APPEARANCE_PLANE: index = 3; return true;
	case VEHICLE_APPEARANCE_BOAT: index = 4; return true;
	default: return false;
	}
}

// 28d858
float
CCamera::GetPositionAlongSpline()
{
	return m_fPositionAlongSpline;
}

// 28d860
void
CCamera::Init()
{
	memset(this, 0, sizeof(CCamera)); // this is fine, no vtable
	m_pRslCamera = nil;
	m_bPlayerWasOnBike = false;
	m_1rstPersonRunCloseToAWall = false;
	m_fPositionAlongSpline = 0.0f;
	m_bCameraJustRestored = false;
	m_bPedZoomSwitchFrozen = false;
	Cams[0].Init();
	Cams[1].Init();
	Cams[2].Init();
	Cams[0].Mode = CCam::MODE_FOLLOWPED;
	Cams[1].Mode = CCam::MODE_FOLLOWPED;
	m_bEnable1rstPersonCamCntrlsScript = false;
	m_bAllow1rstPersonWeaponsCamera = false;
	m_bVehicleSuspenHigh = false;
	Cams[0].m_fMinRealGroundDist = 1.85f;
	Cams[0].m_fTargetCloseInDist = TargetCloseInDist - Cams[0].m_fMinRealGroundDist;
	Cams[0].m_fTargetZoomGroundOne = TargetZoomGroundOne;
	Cams[0].m_fTargetZoomGroundTwo = TargetZoomGroundTwo;
	Cams[0].m_fTargetZoomGroundThree = TargetZoomGroundThree;
	Cams[0].m_fTargetZoomOneZExtra = 0.06f;
	Cams[0].m_fTargetZoomTwoZExtra = -0.1f;
	Cams[0].m_fTargetZoomThreeZExtra = -0.07f;
	Cams[0].m_fTargetZoomZCloseIn = 0.90040702f;
	m_bMoveCamToAvoidGeom = false;
	ClearPlayerWeaponMode();
	m_bInATunnelAndABigVehicle = false;
	m_iModeObbeCamIsInForCar = OBBE_INVALID;
	Cams[0].CamTargetEntity = nil;
	Cams[1].CamTargetEntity = nil;
	Cams[2].CamTargetEntity = nil;
	Cams[0].m_fCamBufferedHeight = 0.0f;
	Cams[0].m_fCamBufferedHeightSpeed = 0.0f;
	Cams[1].m_fCamBufferedHeight = 0.0f;
	Cams[1].m_fCamBufferedHeightSpeed = 0.0f;
	Cams[0].m_bCamLookingAtVector = false;
	Cams[1].m_bCamLookingAtVector = false;
	Cams[2].m_bCamLookingAtVector = false;
	Cams[0].ResetPlayerVelocity();
	Cams[1].ResetPlayerVelocity();
	Cams[2].ResetPlayerVelocity();
	m_bHeadBob = false;
	m_fFractionInterToStopMoving = 0.25f;
	m_fFractionInterToStopCatchUp = 0.75f;
	m_fGaitSwayBuffer = 0.85f;
	m_imotionBlurAddAlpha = 0;
	m_bScriptParametersSetForInterPol = false;
	m_uiCamShakeStart = 0;
	m_fCamShakeForce = 0.0f;
	m_iModeObbeCamIsInForCar = OBBE_INVALID;
	m_bIgnoreFadingStuffForMusic = false;
	m_bWaitForInterpolToFinish = false;
	pToGarageWeAreIn = nil;
	pToGarageWeAreInForHackAvoidFirstPerson = nil;
	m_bPlayerIsInGarage = false;
	m_bJustCameOutOfGarage = false;
	m_fNearClipScript = 0.9f;
	m_bUseNearClipScript = false;
	m_vecDoingSpecialInterPolation = false;
	m_bAboveGroundTrainNodesLoaded = false;
	m_bBelowGroundTrainNodesLoaded = false;
	unk_1BC5 = false;
	m_WideScreenOn = false;
	m_fFOV_Wide_Screen = 0.0f;
	m_bRestoreByJumpCut = false;
	CarZoomIndicator = CAM_ZOOM_2;
	PedZoomIndicator = CAM_ZOOM_2;
	CarZoomValueSmooth = 0.0f;
	m_fPedZoomValueSmooth = 0.0f;
	pTargetEntity = nil;
	if (FindPlayerVehicle() == nil)
		pTargetEntity = PLAYER;
	else
		pTargetEntity = FindPlayerVehicle();
	m_bInitialNodeFound = false;
	m_ScreenReductionPercentage = 0.0f;
	m_ScreenReductionSpeed = 0.0f;
	m_WideScreenOn = false;
	m_bWantsToSwitchWidescreenOff = false;
	WorldViewerBeingUsed = false;
	PlayerExhaustion = 1.0f;
	DebugCamMode = CCam::MODE_NONE;
	m_PedOrientForBehindOrInFront = 0.0f;
	if (!FrontEndMenuManager.m_bWantToRestart) {
		m_bFading = false;
		m_bFadingStatusForScript = false;
		CDraw::FadeValue = 0;
		m_fFLOATingFade = 0.0f;
		m_bMusicFading = false;
		m_fTimeToFadeMusic = 0.0f;
		m_fFLOATingFadeMusic = 0.0f;
		m_fMouseAccelHorzntl = 0.0025f;
		m_fMouseAccelVertical = 0.003f;
	}
	if (FrontEndMenuManager.m_bWantToRestart == 1)
		m_fTimeToFadeMusic = 0.0f;
	m_bStartingSpline = false;
	m_iTypeOfSwitch = INTERPOLATION;
	m_bUseScriptZoomValuePed = false;
	m_bUseScriptZoomValueCar = false;
	m_fPedZoomValueScript = 0.0f;
	m_fCarZoomValueScript = 0.0f;
	m_bUseSpecialFovTrain = false;
	m_fFovForTrain = 70.0f;
	m_iModeToGoTo = CCam::MODE_FOLLOWPED;
	m_bJust_Switched = false;
	m_bUseTransitionBeta = false;
	SetScale(1.0f);
	m_bTargetJustBeenOnTrain = false;
	m_bInitialNoNodeStaticsSet = false;
	m_uiLongestTimeInMill = 5000;
	m_uiTimeLastChange = 0;
	m_uiTimeWeEnteredIdle = 0;
	m_bIdleOn = false;
	m_uiTimeWeLeftIdle_StillNoInput = 0;
	m_uiTimeWeEnteredIdle = 0;
	LODDistMultiplier = 1.0f;
	m_bCamDirectlyBehind = false;
	m_bCamDirectlyInFront = false;
	m_bGarageFixedCamPositionSet = false;
	m_mblur.Reset();
	m_bCullZoneChecksOn = false;
	m_bFailedCullZoneTestPreviously = false;
	m_iCheckCullZoneThisNumFrames = 6;
	m_iZoneCullFrameNumWereAt = 0;
	m_CameraAverageSpeed = 0.0f;
	m_CameraSpeedSoFar = 0.0f;
	m_PreviousCameraPosition = CVector(0.0f, 0.0f, 0.0f);
	m_iWorkOutSpeedThisNumFrames = 4;
	m_iNumFramesSoFar = 0;
	m_bJustInitalised = true;
	m_uiTransitionState = 0;
	m_uiTimeTransitionStart = 0;
	m_bLookingAtPlayer = true;
	m_f3rdPersonCHairMultX = 0.53f;
	m_f3rdPersonCHairMultY = 0.47f;
	m_fAvoidTheGeometryProbsTimer = 0.0f;
	m_nAvoidTheGeometryProbsDirn = 0;
	m_fFLOATingFade = 255.0f;
	CDraw::FadeValue = 255;
	unk_1D0C = 0;
}

// 28dc50
bool
CCamera::IsItTimeForNewcam(int32 obbeMode, int32 time)
{
	CVehicle *veh;
	uint32 t = time;
	CVector fwd;

	if (obbeMode < 0)
		return true;
	switch (obbeMode) {
	case OBBE_WHEEL:
		veh = FindPlayerVehicle();
		if (veh) {
			if (veh->m_vehType == VEHICLE_TYPE_BOAT && ModelIndexOf(pTargetEntity) != (uint32)MI_SKIMMER)
				return true;
			if (veh->GetModelIndex() == MI_RHINO)
				return true;
			if (!CWorld::GetIsLineOfSightClear(EntityPos(pTargetEntity), Cams[ActiveCam].Source, true, false, false,
					false, false, false, false, false))
				return true;
		}
		if (CTimer::GetTimeInMilliseconds() > t + 5000)
			return true;
		TheCamera.SetNearClipScript(0.6f);
		break;

	case OBBE_1:
		if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT &&
			ModelIndexOf(pTargetEntity) != (uint32)MI_SKIMMER)
			return true;
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false,
				false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - TheCamera.m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 40.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		// too close
		if (fwd.Magnitude() < 2.5f)
			return true;
		break;

	case OBBE_2:
		if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT &&
			ModelIndexOf(pTargetEntity) != (uint32)MI_SKIMMER)
			return true;
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false,
				false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - TheCamera.m_vecFixedModeSource;
		fwd.z = 0.0f;
		if (fwd.Magnitude() < 2.0f) {
			// very close, fix near clip
			float clip = fwd.Magnitude() * 0.5f;
			if (clip < 0.05f)
				clip = 0.05f;
			TheCamera.SetNearClipScript(clip);
		}
		// too far and driving away from cam
		if (fwd.Magnitude() > 29.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		// too close
		if (fwd.Magnitude() < 2.0f)
			return true;
		break;

	case OBBE_3:
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false,
				false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - TheCamera.m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 48.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		break;

	case OBBE_1STPERSON:
		if (CTimer::GetTimeInMilliseconds() > t + 3000)
			return true;
		break;

	case OBBE_5:
		if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT &&
			ModelIndexOf(pTargetEntity) != (uint32)MI_SKIMMER)
			return true;
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false,
				false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - TheCamera.m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 38.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		break;

	case OBBE_ONSTRING:
		if (CTimer::GetTimeInMilliseconds() > t + 3000)
			return true;
		break;
	case OBBE_COPCAR:
		if (CTimer::GetTimeInMilliseconds() > t + 2000 && !FindPlayerVehicle()->GetIsOnScreen())
			return true;
		break;

	case OBBE_COPCAR_WHEEL:
		if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT &&
			ModelIndexOf(pTargetEntity) != (uint32)MI_SKIMMER)
			return true;
		if (!CWorld::GetIsLineOfSightClear(EntityPos(pTargetEntity), Cams[ActiveCam].Source, true, false, false, false,
				false, false, false, false))
			return true;
		if (CTimer::GetTimeInMilliseconds() > t + 1000)
			return true;
		TheCamera.SetNearClipScript(0.6f);
		break;

	// Ped modes
	case OBBE_9:
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false,
				false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - TheCamera.m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 20.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		break;

	case OBBE_10:
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false,
				false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - TheCamera.m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 8.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		break;

	case OBBE_11:
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false,
				false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - TheCamera.m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 25.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		break;

	case OBBE_12:
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false,
				false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - TheCamera.m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 8.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		break;

	case OBBE_13:
		if (CTimer::GetTimeInMilliseconds() > t + 5000)
			return true;
		break;

	// Heli modes
	case OBBE_14:
		if (FindPlayerVehicle())
			if (!CWorld::GetIsLineOfSightClear(EntityPos(pTargetEntity), Cams[ActiveCam].Source, true, false, false,
					false, false, false, false, false))
				return true;
		if (CTimer::GetTimeInMilliseconds() > t + 8000)
			return true;
		TheCamera.SetNearClipScript(0.6f);
		break;

	case OBBE_15:
		if (FindPlayerVehicle() == nil)
			return false;
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false,
				false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - TheCamera.m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 44.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		// too close
		if (fwd.Magnitude() < 3.0f)
			return true;
		break;

	case OBBE_16:
		if (FindPlayerVehicle() == nil)
			return false;
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false,
				false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - TheCamera.m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far
		if (fwd.Magnitude() > 50.0f)
			return true;
		// too close
		if (fwd.Magnitude() < 3.0f)
			return true;
		break;

	case OBBE_17:
		if (FindPlayerVehicle() == nil)
			return false;
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false,
				false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - TheCamera.m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 50.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return true;
		// too close
		if (fwd.Magnitude() < 2.0f)
			return true;
		break;

	case OBBE_18:
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false,
				false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - TheCamera.m_vecFixedModeSource;
		// too far
		if (fwd.Magnitude() > 57.0f)
			return true;
		// too close
		if (fwd.Magnitude() < 1.0f)
			return true;
		break;

	case OBBE_19:
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), TheCamera.m_vecFixedModeSource, true, false, false, false,
				false, false, false, false))
			return true;
		fwd = FindPlayerCoors() - TheCamera.m_vecFixedModeSource;
		fwd.z = 0.0f;
		// too far
		if (fwd.Magnitude() > 36.0f)
			return true;
		// too close
		if (fwd.Magnitude() < 2.0f)
			return true;
		break;

	case OBBE_ONSTRING_HELI:
		if (CTimer::GetTimeInMilliseconds() > t + 5000)
			return true;
		break;
	}
	return false;
}

// 28f018
void
CCamera::LoadTrainCamNodes(const char *name)
{
	CFileMgr::SetDir("data");

	char token[15] = { 0 };
	char filename[16] = "0\0\0\0\0\0\0\0\0\0\0\0\0\0\0";
	uint8 *buf;
	int32 bufpos = 0;
	int32 field = 0;
	int32 tokpos = 0;
	int32 i;
	int32 len;

	strcpy(filename, name);
	int32 n = strlen(filename);
	filename[n] = '.';
	filename[n + 1] = 'd';
	filename[n + 2] = 'a';
	filename[n + 3] = 't';

	m_uiNumberOfTrainCamNodes = 0;

	buf = new uint8[16384];
	len = CFileMgr::LoadFile(filename, buf, 16384, "r");

	for (i = 0; i < 50; i++) {
		TheCamera.m_arrTrainCamNode[i].m_cvecCamPosition ==
			CVector(0.0f, 0.0f, 0.0f); // sic: comparison, not assignment
		TheCamera.m_arrTrainCamNode[i].m_cvecPointToLookAt = CVector(0.0f, 0.0f, 0.0f);
		TheCamera.m_arrTrainCamNode[i].m_cvecMinPointInRange = CVector(0.0f, 0.0f, 0.0f);
		TheCamera.m_arrTrainCamNode[i].m_cvecMaxPointInRange = CVector(0.0f, 0.0f, 0.0f);
		TheCamera.m_arrTrainCamNode[i].m_fDesiredFOV = 0.0f;
		TheCamera.m_arrTrainCamNode[i].m_fNearClip = 0.0f;
	}

	while (bufpos <= len) {
		switch (buf[bufpos]) {
		case '-':
		case '.':
		case '0':
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		case '6':
		case '7':
		case '8':
		case '9':
		case '10':
		case '11':
		case '12':
		case '13': // sic
			token[tokpos] = buf[bufpos];
			tokpos++;
			bufpos++;
			break;

		case ',':
			switch ((field + 14) % 14) {
			case 0: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecCamPosition.x = atof(token); break;
			case 1: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecCamPosition.y = atof(token); break;
			case 2: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecCamPosition.z = atof(token); break;
			case 3: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.x = atof(token); break;
			case 4: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.y = atof(token); break;
			case 5: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.z = atof(token); break;
			case 6: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.x = atof(token); break;
			case 7: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.y = atof(token); break;
			case 8: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.z = atof(token); break;
			case 9: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.x = atof(token); break;
			case 10:
				TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.y = atof(token);
				break;
			case 11:
				TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.z = atof(token);
				break;
			case 12: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_fDesiredFOV = atof(token); break;
			case 13:
				TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_fNearClip = atof(token);
				m_uiNumberOfTrainCamNodes++;
				break;
			}
			bufpos++;
			field++;
			for (tokpos = 0; tokpos < 14; tokpos++)
				token[tokpos] = 0;
			tokpos = 0;
			break;

		case ';': // the same code again
			switch ((field + 14) % 14) {
			case 0: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecCamPosition.x = atof(token); break;
			case 1: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecCamPosition.y = atof(token); break;
			case 2: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecCamPosition.z = atof(token); break;
			case 3: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.x = atof(token); break;
			case 4: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.y = atof(token); break;
			case 5: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecPointToLookAt.z = atof(token); break;
			case 6: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.x = atof(token); break;
			case 7: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.y = atof(token); break;
			case 8: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMinPointInRange.z = atof(token); break;
			case 9: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.x = atof(token); break;
			case 10:
				TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.y = atof(token);
				break;
			case 11:
				TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_cvecMaxPointInRange.z = atof(token);
				break;
			case 12: TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_fDesiredFOV = atof(token);
			//! @bug a break is missing here
			case 13:
				TheCamera.m_arrTrainCamNode[m_uiNumberOfTrainCamNodes].m_fNearClip = atof(token);
				m_uiNumberOfTrainCamNodes++;
				break;
			}
			bufpos++;
			field++;
			for (tokpos = 0; tokpos < 14; tokpos++)
				token[tokpos] = 0;
			tokpos = 0;
			break;

		default: bufpos++; break;
		}
	}

	delete[] buf;
	CFileMgr::SetDir("");
}

// 28f8a0
void
CCamera::LoadPathSplines(uint32 file)
{
	char token[15 PC_ONLY(+49)], token2[15 PC_ONLY(+49)],
		c; // some numbers of the files are longer than the original's 15
	int32 i, n, j = 0;
	bool reading = true;

	memset(token, 0, sizeof(token));
	n = 0;
	memset(token2, 0, sizeof(token2));
	DeleteCutSceneCamDataMemory();
	for (i = 0; i < MAX_NUM_OF_SPLINETYPES; i++)
		m_arrPathArray[i].m_arr_PathData = new float[800];

	TheCamera.m_bStartingSpline = false;

	i = 0;
	while (reading) {
		CFileMgr::Read(file, &c, 1);
		switch (c) {
		case '+':
		case '-':
		case '.':
		case '0':
		case '1':
		case '2':
		case '3':
		case '4':
		case '5':
		case '6':
		case '7':
		case '8':
		case '9':
		case 'e':
		case 'E': token[n++] = c; break;
		case ',':
			m_arrPathArray[i].m_arr_PathData[j] = atof(token);
			j++;
			for (n = 0; n < 14; n++)
				token[n] = 0;
			n = 0;
			break;
		case ';':
			m_arrPathArray[i].m_arr_PathData[j] = atof(token);
			j = 0;
			i++;
			if (i == MAX_NUM_OF_SPLINETYPES)
				reading = false;
			for (n = 0; n < 14; n++)
				token[n] = 0;
			n = 0;
			break;
		case '\0': reading = false; break;
		}
	}
}

// 28fac8
void
CCamera::Process()
{
	static float PlayerMinDist = 1.3f;
	static bool WasPreviouslyInterSyhonFollowPed = false; // only written
	static float DrunkAngle = 0.0f;
	float shakeOffset = 0.0f;
	float oldBeta = 0.0f;
	float FOV = 0.0f;
	float newBeta;
	float deltaBeta = 0.0f;
	bool lookLRBVehicle = false;
	CVector CamLeft, CamSource, CamFront, CamUp;
	//! GUESS: unused, inferred from the size of the frame
	RslMatrix unused; // the frame has 0x40 bytes here that no instruction touches
	CVector CamRight, Target;

	TheCamera.m_bJust_Switched = false;
	m_RealPreviousCameraPosition = TheCamera.GetPosition();

	// Update target entity
	if (m_bLookingAtPlayer == true || m_bTargetJustBeenOnTrain == true || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE)
		UpdateTargetEntity();
	if (pTargetEntity == nil)
		pTargetEntity = FindPlayerPed();
	if (Cams[ActiveCam].CamTargetEntity == nil)
		Cams[ActiveCam].CamTargetEntity = pTargetEntity;
	if (Cams[(ActiveCam + 1) % 2].CamTargetEntity == nil)
		Cams[(ActiveCam + 1) % 2].CamTargetEntity = pTargetEntity;

	CamControl();
	ProcessFade();
	if (m_bMusicFading)
		ProcessMusicFade();
	if (m_WideScreenOn)
		ProcessWideScreenOn();

	RslCameraSetNearClipPlane(Scene.camera, CAM_DEFAULT_NEAR);

	if (Cams[ActiveCam].Front.x == 0.0f && Cams[ActiveCam].Front.y == 0.0f)
		oldBeta = 0.0f;
	else
		oldBeta = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);

	Cams[ActiveCam].Process();
	Cams[ActiveCam].ProcessSpecialHeightRoutines();

	if (Cams[ActiveCam].Front.x == 0.0f && Cams[ActiveCam].Front.y == 0.0f)
		newBeta = 0.0f;
	else
		newBeta = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);

	// Stop transition when it's done
	if (m_uiTransitionState != 0) {
		if (CTimer::GetTimeInMilliseconds() > m_uiTimeTransitionStart + m_uiTransitionDuration) {
			m_uiTransitionState = 0;
			m_vecDoingSpecialInterPolation = false;
			m_bWaitForInterpolToFinish = false;
		}
	}

	if (m_bUseNearClipScript)
		RslCameraSetNearClipPlane(Scene.camera, m_fNearClipScript);

	deltaBeta = CGeneral::LimitRadianAngle(newBeta - oldBeta);
	if (Abs(deltaBeta) > 0.3f)
		m_bJust_Switched = true;

	if (Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD && pTargetEntity->IsVehicle())
		lookLRBVehicle = true;

	if (m_uiTransitionState == 0 || lookLRBVehicle) {
		// No transition, take Cam values directly
		CamSource = Cams[ActiveCam].Source;
		CamUp = Cams[ActiveCam].Up;
		if (m_bMoveCamToAvoidGeom) {
			CamSource += m_vecClearGeometryVec;
			CamFront = Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter - CamSource;
			CamFront.Normalise();
			CVector Right = CrossProduct(CamFront, CamUp);
			Right.Normalise();
			CamUp = CrossProduct(Right, CamFront);
			CamUp.Normalise();
		} else {
			CamFront = Cams[ActiveCam].Front;
			CamUp = Cams[ActiveCam].Up;
		}
		FOV = Cams[ActiveCam].FOV;
		WasPreviouslyInterSyhonFollowPed = false;
	} else {
		// Process transition
		CVector unused2; //! GUESS: unused, inferred from the size of the frame
		uint32 currentTime = Min(CTimer::GetTimeInMilliseconds() - m_uiTimeTransitionStart, m_uiTransitionDuration);
		float fractionInter = (float)currentTime / m_uiTransitionDuration;
		float fractionInterTarget = (float)currentTime / m_uiTransitionDurationTargetCoors;
		if (fractionInterTarget < 0.0f)
			fractionInterTarget = 0.0f;
		else if (fractionInterTarget > 1.0f)
			fractionInterTarget = 1.0f;

		float targetInter;
		// Interpolate target separately
		if (fractionInterTarget <= m_fFractionInterToStopMovingTarget) {
			if (m_fFractionInterToStopMovingTarget == 0.0f)
				targetInter = 0.0f;
			else
				targetInter =
					(m_fFractionInterToStopMovingTarget - fractionInterTarget) / m_fFractionInterToStopMovingTarget;
			targetInter = 0.5f - 0.5f * Cos(targetInter * PI); // smooth it
			m_vecTargetWhenInterPol = m_cvecStartingTargetForInterPol + targetInter * m_cvecTargetSpeedAtStartInter;
			Target = m_vecTargetWhenInterPol;
		} else if (fractionInterTarget > m_fFractionInterToStopMovingTarget) {
			if (m_fFractionInterToStopCatchUp == 0.0f)
				targetInter = 1.0f;
			else
				targetInter =
					(fractionInterTarget - m_fFractionInterToStopMovingTarget) / m_fFractionInterToStopCatchUpTarget;
			targetInter = 0.5f - 0.5f * Cos(targetInter * PI); // smooth it
			Target = m_vecTargetWhenInterPol +
				targetInter * (Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter - m_vecTargetWhenInterPol);
		}

		float inter;
		if (fractionInter <= m_fFractionInterToStopMoving) {
			if (m_fFractionInterToStopMoving == 0.0f)
				inter = 0.0f;
			else
				inter = (m_fFractionInterToStopMoving - fractionInter) / m_fFractionInterToStopMoving;
			inter = 0.5f - 0.5f * Cos(inter * PI); // smooth it
			m_vecSourceWhenInterPol = m_cvecStartingSourceForInterPol + inter * m_cvecSourceSpeedAtStartInter;

			if (m_bLookingAtPlayer) {
				CVector ToCam = m_vecSourceWhenInterPol - Target;
				if (ToCam.Magnitude2D() < PlayerMinDist) {
					float beta = CGeneral::GetATanOfXY(ToCam.x, ToCam.y);
					m_vecSourceWhenInterPol.x = Target.x + PlayerMinDist * Cos(beta);
					m_vecSourceWhenInterPol.y = Target.y + PlayerMinDist * Sin(beta);
				}
			}

			m_vecUpWhenInterPol = m_cvecStartingUpForInterPol + inter * m_cvecUpSpeedAtStartInter;
			m_fFOVWhenInterPol = m_fStartingFOVForInterPol + m_fFOVSpeedAtStartInter * inter;

			CamSource = m_vecSourceWhenInterPol;
			CamFront = Target - CamSource;
			StoreValuesDuringInterPol(CamSource, m_vecTargetWhenInterPol, m_vecUpWhenInterPol, m_fFOVWhenInterPol);
			CamFront.Normalise();
			if (m_bLookingAtPlayer == true)
				CamUp = CVector(0.0f, 0.0f, 1.0f);
			else
				CamUp = m_vecUpWhenInterPol;
			CamUp.Normalise();

			if (Cams[ActiveCam].Mode != CCam::MODE_TOPDOWN && Cams[ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED) {
				CamFront.Normalise();
				CamUp.Normalise();
				CamRight = CrossProduct(CamFront, CamUp);
				CamRight.Normalise();
				CamUp = CrossProduct(CamRight, CamFront);
				CamUp.Normalise();
			} else {
				CamFront.Normalise();
				CamRight = CVector(-1.0f, 0.0f, 0.0f);
				CamUp = CrossProduct(CamFront, CamRight);
				CamUp.Normalise();
			}
			FOV = m_fFOVWhenInterPol;
		} else if (fractionInter > m_fFractionInterToStopMoving && fractionInter <= 1.0f) {
			if (m_fFractionInterToStopCatchUp == 0.0f)
				inter = 1.0f;
			else
				inter = (fractionInter - m_fFractionInterToStopMoving) / m_fFractionInterToStopCatchUp;
			inter = 0.5f - 0.5f * Cos(inter * PI); // smooth it

			if (m_vecSourceWhenInterPol != CVector(0.0f, 0.0f, 0.0f))
				CamSource = m_vecSourceWhenInterPol + inter * (Cams[ActiveCam].Source - m_vecSourceWhenInterPol);
			else
				CamSource = Cams[ActiveCam].Source;

			if (m_bLookingAtPlayer) {
				CVector ToCam = CamSource - Target;
				if (ToCam.Magnitude2D() < PlayerMinDist) {
					float beta = CGeneral::GetATanOfXY(ToCam.x, ToCam.y);
					CamSource.x = Target.x + PlayerMinDist * Cos(beta);
					CamSource.y = Target.y + PlayerMinDist * Sin(beta);
				}
			}

			if (m_fFOVWhenInterPol != 0.0f) //! @bug FOV was already interpolated but m_fFOVWhenInterPol was not
				FOV = m_fFOVWhenInterPol + (Cams[ActiveCam].FOV - m_fFOVWhenInterPol) * inter;
			else
				FOV = Cams[ActiveCam].FOV;

			if (m_vecUpWhenInterPol != CVector(0.0f, 0.0f, 0.0f))
				CamUp = m_vecUpWhenInterPol + inter * (Cams[ActiveCam].Up - m_vecUpWhenInterPol);
			else
				CamUp = Cams[ActiveCam].Up;

			deltaBeta = Cams[ActiveCam].m_fTrueBeta - m_fBetaWhenInterPol;
			MakeAngleLessThan180(deltaBeta);

			CamFront = Target - CamSource;
			StoreValuesDuringInterPol(CamSource, Target, CamUp, FOV);
			CamFront.Normalise();
			if (m_bLookingAtPlayer == true)
				CamUp = CVector(0.0f, 0.0f, 1.0f);

			if (Cams[ActiveCam].Mode != CCam::MODE_TOPDOWN && Cams[ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED) {
				CamFront.Normalise();
				CamUp.Normalise();
				CamRight = CrossProduct(CamFront, CamUp);
				CamRight.Normalise();
				CamUp = CrossProduct(CamRight, CamFront);
				CamUp.Normalise();
			} else {
				CamFront.Normalise();
				CamRight = CVector(-1.0f, 0.0f, 0.0f);
				CamUp = CrossProduct(CamFront, CamRight);
				CamUp.Normalise();
			}
			//! @bug FOV was already interpolated but m_fFOVWhenInterPol was not
			if (m_fFOVWhenInterPol != 0.0f)
				FOV = m_fFOVWhenInterPol;
			else
				FOV = Cams[ActiveCam].FOV;
		}

		CVector Dist = CamSource - Target;
		float DistOnGround = Dist.Magnitude2D();
		float Alpha = CGeneral::GetATanOfXY(DistOnGround, Dist.z);
		float Beta = CGeneral::GetATanOfXY(Dist.x, Dist.y);
		Cams[ActiveCam].KeepTrackOfTheSpeed(CamSource, Target, CamUp, Alpha, Beta, FOV);
	}

	if (m_uiTransitionState != 0 && !m_bLookingAtVector && m_bLookingAtPlayer == true &&
		!CCullZones::CamStairsForPlayer() && !m_bPlayerIsInGarage) {
		CEntity *entity = nil;
		CColPoint colPoint;
		if (CWorld::ProcessLineOfSight(EntityPos(pTargetEntity), CamSource, colPoint, entity, true, false, false, true,
				false, true, true, false, false)) {
			CamSource = colPoint.GetPoint();
			RslCameraSetNearClipPlane(Scene.camera, 0.00625f);
		}
	}

	float drunk = m_mblur.GetDrunkness();
	if (drunk > 0.0f) {
		int32 tableIndex = (int32)(DrunkAngle / 360.0f * 1024) & 1023;
		DrunkAngle += 5.0f;
		Cams[ActiveCam].FOV *= 1.0f + drunk;

		float amount = drunk * -0.02f;
		CamSource.x += CParticle::Cos(tableIndex) * amount;
		CamSource.z += CParticle::Sin(tableIndex) * amount;

		amount = drunk * 0.05f;
		CamUp.x += CParticle::Cos(tableIndex) * amount;
		CamUp.y += CParticle::Sin(tableIndex) * amount;
		CamUp.Normalise();

		amount = drunk * -0.1f;
		CamFront.x += CParticle::Cos(tableIndex) * amount;
		CamFront.y += CParticle::Sin(tableIndex) * amount;
		CamFront.Normalise();
	}

	CamLeft = CrossProduct(CamUp, CamFront);
	rx = CamLeft.x;
	fx = CamFront.x;
	ux = CamUp.x;
	ry = CamLeft.y;
	fy = CamFront.y;
	uy = CamUp.y;
	rz = CamLeft.z;
	fz = CamFront.z;
	uz = CamUp.z;
	px = CamSource.x;
	py = CamSource.y;
	pz = CamSource.z;

	// Process Shake
	shakeOffset = m_fCamShakeForce - 0.28f * (CTimer::GetTimeInMilliseconds() - m_uiCamShakeStart) / 1000.0f;
	shakeOffset = Min(shakeOffset, 2.0f);
	shakeOffset = Max(shakeOffset, 0.0f);
	float shakeStrength = shakeOffset;
	uint32 shakeRand = CGeneral::GetRandomNumber();
	shakeOffset *= 0.1f;
	px += (int32)((shakeRand & 0xF) - 7) * shakeOffset;
	py += (int32)(((shakeRand & 0xF0) >> 4) - 7) * shakeOffset;
	pz += (int32)(((shakeRand & 0xF00) >> 8) - 7) * shakeOffset;

	if (shakeOffset > 0.0f && TheCamera.m_mblur.BlurType != MOTION_BLUR_SNIPER) {
		int32 alpha = (int32)(shakeStrength * 255.0f) + 25;
		if (alpha > 150)
			alpha = 150;
		m_mblur.SetShakeBlur(alpha);
	} else
		m_mblur.ClearShakeBlur();

	UpdatePlayerVehicleSpeedBlur();
	CalculateDerivedValues();
	CDraw::SetFOV(FOV);

	// Set the engine's camera
	RslNode *node = RslCameraGetNode(m_pRslCamera);
	RslMatrix *mat = RslNodeGetMatrix(node);
	m_vecGameCamPos.x = mat->pos.x = px;
	m_vecGameCamPos.y = mat->pos.y = py;
	m_vecGameCamPos.z = mat->pos.z = pz;
	mat->at.x = fx;
	mat->at.y = fy;
	mat->at.z = fz;
	mat->up.x = ux;
	mat->up.y = uy;
	mat->up.z = uz;
	mat->right.x = rx;
	mat->right.y = ry;
	mat->right.z = rz;
	RslNodeUpdateObjects(node);

	UpdateSoundDistances();

	if ((CTimer::GetFrameCounter() & 0xF) == 3)
		DistanceToWater = CWaterLevel::CalcDistanceToWater(px, py);

	// LOD dist
	if (CCutsceneMgr::IsRunning() && !CCutsceneMgr::UseLodMultiplier())
		LODDistMultiplier = 1.0f;
	else {
		if (!CMenuManager::m_PrefsFogLightEffects)
			LODDistMultiplier = 70.0f / CDraw::GetFOV() * (4.0f / 3.0f);
		else
			LODDistMultiplier = 70.0f / CDraw::GetFOV();

		if (TheCamera.pz > 55.0f && FindPlayerVehicle() &&
				FindPlayerVehicle()->pHandling->Flags & (HANDLING_IS_HELI | HANDLING_IS_PLANE) ||
			FindPlayerPed()->m_attachedTo) {
			LODDistMultiplier *= Max((TheCamera.GetPosition().z - 55.0f) / 60.0f, 0.0f) + 1.0f;
			float NewNear = CAM_DEFAULT_NEAR * (1.0f + Min((TheCamera.GetPosition().z - 55.0f) / 60.0f, 1.0f));
			if (RslCameraGetNearClipPlane(Scene.camera) >= CAM_DEFAULT_NEAR)
				RslCameraSetNearClipPlane(Scene.camera, NewNear);
		}
		if (LODDistMultiplier > 2.0f)
			LODDistMultiplier = 2.0f;
	}
	CDraw::ms_fNearClipZ = RslCameraGetNearClipPlane(m_pRslCamera);
	CDraw::ms_fFarClipZ = RslCameraGetFarClipPlane(m_pRslCamera);
	GenerationDistMultiplier = LODDistMultiplier;
	LODDistMultiplier *= CRenderer::ms_lodDistScale;

	// Keep track of speed
	if (m_bJustInitalised == true || m_bJust_Switched == true) {
		m_PreviousCameraPosition.x = px;
		m_PreviousCameraPosition.y = py;
		m_PreviousCameraPosition.z = pz;
		TheCamera.m_bJustInitalised = false;
	}
	m_CameraSpeedSoFar +=
		CVector(px - m_PreviousCameraPosition.x, py - m_PreviousCameraPosition.y, pz - m_PreviousCameraPosition.z)
			.Magnitude();
	m_iNumFramesSoFar++;
	if (m_iNumFramesSoFar == m_iWorkOutSpeedThisNumFrames) {
		m_CameraAverageSpeed = m_CameraSpeedSoFar / m_iWorkOutSpeedThisNumFrames;
		m_CameraSpeedSoFar = 0.0f;
		m_iNumFramesSoFar = 0;
	}
	m_PreviousCameraPosition.x = px;
	m_PreviousCameraPosition.y = py;
	m_PreviousCameraPosition.z = pz;

	float OppositeOrientation = Orientation + PI;
	if (Cams[ActiveCam].DirectionWasLooking != LOOKING_FORWARD && Cams[ActiveCam].Mode != CCam::MODE_TOP_DOWN_PED) {
		Cams[ActiveCam].Source = Cams[ActiveCam].SourceBeforeLookBehind;
		Orientation = OppositeOrientation;
	}

	if (TheCamera.m_uiTransitionState != 0) {
		uint32 cam = ActiveCam;
		uint32 OtherCam = (cam + 1) % 2;
		if (Cams[OtherCam].CamTargetEntity && TheCamera.pTargetEntity && TheCamera.pTargetEntity->IsPed() &&
			!Cams[OtherCam].CamTargetEntity->IsVehicle() && Cams[cam].Mode != CCam::MODE_TOP_DOWN_PED &&
			Cams[OtherCam].DirectionWasLooking != LOOKING_FORWARD) {
			Cams[OtherCam].Source = Cams[cam % 2].SourceBeforeLookBehind;
			Orientation = OppositeOrientation;
		}
	}

	m_bCameraJustRestored = false;
	m_bMoveCamToAvoidGeom = false;
#ifdef LCS_PC // some places set these without a reference (here as in Vice City): a vehicle that is deleted while a
				// transition still looks at it would leave a pointer to nothing
	if (pTargetEntity)
		pTargetEntity->RegisterReference(&pTargetEntity);
	for (int32 i = 0; i < 3; i++)
		if (Cams[i].CamTargetEntity)
			Cams[i].CamTargetEntity->RegisterReference(&Cams[i].CamTargetEntity);
#endif
}

// 291e88
void
CCamera::UpdatePlayerVehicleSpeedBlur()
{
}

// 291e90
void
CCamera::CalculateDerivedValues()
{
	m_cameraMatrix = Invert(GetMatrix());

	float hfov = CDraw::GetFOV() * 0.5f * 3.1415f / 180.0f;
	float c = cosf(hfov);
	float s = sinf(hfov);

	// right plane
	m_vecFrustumNormalRight = CVector(c, -s, 0.0f);
	// left plane
	m_vecFrustumNormalLeft = CVector(-c, -s, 0.0f);

	c = cosf(hfov * 0.7f);
	s = sinf(hfov * 0.7f);
	// bottom plane
	m_vecFrustumNormalBottom = CVector(0.0f, -s, -c);
	// top plane
	m_vecFrustumNormalTop = CVector(0.0f, -s, c);

	if (fx == 0.0f && fy == 0.0f)
		fx = 0.0001f;
	else
		Orientation = Atan2(fx, fy);

	CamFrontXNorm = fx;
	CamFrontYNorm = fy;
	float l = Sqrt(SQR(CamFrontXNorm) + SQR(CamFrontYNorm));
	if (l == 0.0f)
		CamFrontXNorm = 1.0f;
	else {
		CamFrontXNorm /= l;
		CamFrontYNorm /= l;
	}
}

// 2920e0
void
CCamera::ProcessFade()
{
	if (m_bFading) {
		if (m_iFadingDirection == FADE_IN) {
			if (m_fTimeToFadeOut == 0.0f)
				m_fFLOATingFade = 0.0f;
			else
				m_fFLOATingFade -= CTimer::GetTimeStepInSeconds() * 255.0f / m_fTimeToFadeOut;
			if (m_fFLOATingFade <= 0.0f) {
				m_bFading = false;
				m_fFLOATingFade = 0.0f;
			}
		} else if (m_iFadingDirection == FADE_OUT) {
			if (m_fTimeToFadeOut == 0.0f)
				m_fFLOATingFade = 255.0f;
			else
				m_fFLOATingFade += CTimer::GetTimeStepInSeconds() * 255.0f / m_fTimeToFadeOut;
			if (m_fFLOATingFade >= 255.0f) {
				m_bFading = false;
				m_fFLOATingFade = 255.0f;
			}
		}
		CDraw::FadeValue = m_fFLOATingFade;
	} else
		m_bFadingStatusForScript = false;
}

// 292208
void
CCamera::ProcessMusicFade()
{
	if (m_bMusicFading) {
		if (m_iMusicFadingDirection == FADE_IN) {
			if (m_fTimeToFadeMusic == 0.0f)
				m_fFLOATingFadeMusic = 0.0f;
			else
				m_fFLOATingFadeMusic -= CTimer::GetTimeStepInSeconds() * 255.0f / m_fTimeToFadeMusic;
			if (m_fFLOATingFadeMusic <= 0.0f) {
				m_bMusicFading = false;
				m_fFLOATingFadeMusic = 0.0f;
			}
		} else if (m_iFadingDirection == FADE_OUT) {
			if (m_fTimeToFadeMusic == 0.0f)
				m_fFLOATingFadeMusic = 255.0f;
			else
				m_fFLOATingFadeMusic += CTimer::GetTimeStepInSeconds() * 255.0f / m_fTimeToFadeMusic;
			if (m_fFLOATingFadeMusic >= 255.0f) {
				m_bMusicFading = false;
				m_fFLOATingFadeMusic = 255.0f;
			}
		}
		uint8 volume = 127 - m_fFLOATingFadeMusic / 255.0f * 127;
		DMAudio.SetEffectsFadeVol(volume);
		DMAudio.SetMusicFadeVol(volume);
	} else if (unk_1BC5) {
		unk_1BC5 = false;
		m_bIgnoreFadingStuffForMusic = true;
		DMAudio.SetEffectsFadeVol(127);
		DMAudio.SetMusicFadeVol(127);
	}
}

// 2923b8
void
CCamera::ProcessObbeCinemaCameraCar()
{
	static int32 OldMode = -1;
	static int32 TimeForNext = 0;
	int32 i = 0;

	if (!bDidWeProcessAnyCinemaCam) {
		OldMode = -1;
		bSwitchedToObbeCam = true;
	}

	if (!bDidWeProcessAnyCinemaCam || IsItTimeForNewcam(SequenceOfCarCams[OldMode], TimeForNext)) {
		// This is very strange code...
		for (OldMode = (OldMode + 1) % 14; !TryToStartNewCamMode(SequenceOfCarCams[OldMode]) && i <= 14;
			OldMode = (OldMode + 1) % 14)
			i++;
		TimeForNext = CTimer::GetTimeInMilliseconds();
		if (i >= 14) {
			OldMode = 14;
			TryToStartNewCamMode(SequenceOfCarCams[14]);
		}
	}

	m_iModeObbeCamIsInForCar = OldMode;
	bDidWeProcessAnyCinemaCam = true;
}

// 2924e8
void
CCamera::ProcessObbeCinemaCameraHeli()
{
	static int32 OldMode = 14;
	static int32 TimeForNext = 0;
	int32 i = 0;

	if (!bDidWeProcessAnyCinemaCam) {
		OldMode = -1;
		bSwitchedToObbeCam = true;
	}

	if (!bDidWeProcessAnyCinemaCam || IsItTimeForNewcam(SequenceOfHeliCams[OldMode], TimeForNext)) {
		if (++OldMode >= 6)
			OldMode = 0;
		while (!TryToStartNewCamMode(SequenceOfHeliCams[OldMode]) && i <= 6) {
			if (++OldMode >= 6)
				OldMode = 0;
			i++;
		}
		if (i >= 6) {
			OldMode = 6;
			if (Cams[ActiveCam].Mode != CCam::MODE_CAM_ON_A_STRING) {
				TryToStartNewCamMode(OBBE_ONSTRING_HELI);
				TimeForNext = CTimer::GetTimeInMilliseconds();
			}
		} else
			TimeForNext = CTimer::GetTimeInMilliseconds();
	}

	m_iModeObbeCamIsInForCar = OldMode;
	bDidWeProcessAnyCinemaCam = true;
}

// 292628
void
CCamera::ProcessObbeCinemaCameraPed()
{
	static int32 PedOldMode = -1;
	static int32 PedTimeForNext = 0;

	if (!bDidWeProcessAnyCinemaCam)
		PedOldMode = -1;

	if (!bDidWeProcessAnyCinemaCam || IsItTimeForNewcam(SequenceOfPedCams[PedOldMode], PedTimeForNext)) {
		for (PedOldMode = (PedOldMode + 1) % 5; !TryToStartNewCamMode(SequenceOfPedCams[PedOldMode]);
			PedOldMode = (PedOldMode + 1) % 5)
			;
		PedTimeForNext = CTimer::GetTimeInMilliseconds();
	}
	bDidWeProcessAnyCinemaCam = true;
}

// 292710
void
CCamera::Process_Train_Camera_Control()
{
	bool found = false;
	CTrain *target = (CTrain *)TheCamera.pTargetEntity;
	m_bUseSpecialFovTrain = true;
	static bool OKtoGoBackToNodeCam = true; // only ever set to true

	if (target->m_nTrackId == 0 && !m_bAboveGroundTrainNodesLoaded) {
		m_bAboveGroundTrainNodesLoaded = true;
		m_bBelowGroundTrainNodesLoaded = false;
		LoadTrainCamNodes("Train");
		m_uiTimeLastChange = CTimer::GetTimeInMilliseconds();
		OKtoGoBackToNodeCam = true;
		m_iCurrentTrainCamNode = 0;
	}
	if (target->m_nTrackId == 1 && !m_bBelowGroundTrainNodesLoaded) {
		m_bBelowGroundTrainNodesLoaded = true;
		m_bAboveGroundTrainNodesLoaded = false;
		LoadTrainCamNodes("Train2");
		m_uiTimeLastChange = CTimer::GetTimeInMilliseconds();
		OKtoGoBackToNodeCam = true;
		m_iCurrentTrainCamNode = 0;
	}

	m_bTargetJustBeenOnTrain = true;
	uint32 node = m_iCurrentTrainCamNode;
	for (uint32 i = 0; i < m_uiNumberOfTrainCamNodes && !found; i++) {
		if (target->IsWithinArea(m_arrTrainCamNode[node].m_cvecMinPointInRange.x,
				m_arrTrainCamNode[node].m_cvecMinPointInRange.y, m_arrTrainCamNode[node].m_cvecMinPointInRange.z,
				m_arrTrainCamNode[node].m_cvecMaxPointInRange.x, m_arrTrainCamNode[node].m_cvecMaxPointInRange.y,
				m_arrTrainCamNode[node].m_cvecMaxPointInRange.z)) {
			m_iCurrentTrainCamNode = node;
			found = true;
		}
		node++;
		if (node >= m_uiNumberOfTrainCamNodes)
			node = 0;
	}

	if (found == true) {
		SetWideScreenOn();
		if (DotProduct(((CPhysical *)pTargetEntity)->GetMoveSpeed(), pTargetEntity->GetForward()) <
			TrainSpeedToLeaveNodeCam) {
			TheCamera.TakeControl(FindPlayerPed(), CCam::MODE_FOLLOWPED, JUMP_CUT, CAMCONTROL_SCRIPT);
			if (target->Doors[0].IsFullyOpen())
				SetWideScreenOff();
		} else {
			CVector unused; //! GUESS: unused, inferred from the size of the frame
			SetCamPositionForFixedMode(
				m_arrTrainCamNode[m_iCurrentTrainCamNode].m_cvecCamPosition, CVector(0.0f, 0.0f, 0.0f));
			if (m_arrTrainCamNode[m_iCurrentTrainCamNode].m_cvecPointToLookAt.x == 999.0f &&
				m_arrTrainCamNode[m_iCurrentTrainCamNode].m_cvecPointToLookAt.y == 999.0f &&
				m_arrTrainCamNode[m_iCurrentTrainCamNode].m_cvecPointToLookAt.z == 999.0f)
				TheCamera.TakeControl(target, CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_SCRIPT);
			else
				TheCamera.TakeControlNoEntity(
					m_arrTrainCamNode[m_iCurrentTrainCamNode].m_cvecPointToLookAt, JUMP_CUT, CAMCONTROL_SCRIPT);
			RslCameraSetNearClipPlane(Scene.camera, m_arrTrainCamNode[m_iCurrentTrainCamNode].m_fNearClip);
		}
	} else {
		if (DotProduct(((CPhysical *)pTargetEntity)->GetMoveSpeed(), pTargetEntity->GetForward()) <
			TrainSpeedToLeaveNodeCam) {
			TheCamera.TakeControl(FindPlayerPed(), CCam::MODE_FOLLOWPED, JUMP_CUT, CAMCONTROL_SCRIPT);
			if (target->Doors[0].IsFullyOpen())
				SetWideScreenOff();
		}
	}
}

// 292a80
void
CCamera::ProcessWideScreenOn()
{
	if (!m_bWantsToSwitchWidescreenOff) {
		m_fFOV_Wide_Screen = 0.0625f * Cams[ActiveCam].FOV;
		m_fWideScreenReductionAmount = 1.0f;
		m_ScreenReductionPercentage = 6.25f;
	} else {
		m_bWantsToSwitchWidescreenOff = false;
		m_WideScreenOn = false;
		m_ScreenReductionPercentage = 0.0f;
		m_fFOV_Wide_Screen = 0.0f;
		m_fWideScreenReductionAmount = 0.0f;
	}
}

// 292ae0
void
CCamera::RenderMotionBlur()
{
	m_mblur.MotionBlurRender(m_pRslCamera);
}

// 292b00
void
CCamera::Restore()
{
	if (unk_1D0C)
		return;
	m_bLookingAtPlayer = true;
	m_bLookingAtVector = false;
	m_iTypeOfSwitch = INTERPOLATION;
	m_bUseNearClipScript = false;
	m_iModeObbeCamIsInForCar = OBBE_INVALID;
	m_fPositionAlongSpline = 0.0f;
	m_bStartingSpline = false;
	m_bScriptParametersSetForInterPol = false;
	WhoIsInControlOfTheCamera = CAMCONTROL_GAME;

	if (!FindPlayerVehicle()) {
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		TheCamera.pTargetEntity = PLAYER;
	} else {
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		TheCamera.pTargetEntity = FindPlayerVehicle();
	}

	if (PLAYER->GetPedState() == PED_ENTER_CAR) {
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		TheCamera.pTargetEntity = PLAYER->m_pSeekTarget;
	}
	if (PLAYER->GetPedState() == PED_CARJACK || PLAYER->GetPedState() == PED_OPEN_DOOR) {
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		TheCamera.pTargetEntity = PLAYER->m_pSeekTarget;
	}
	if (PLAYER->GetPedState() == PED_EXIT_CAR) {
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		TheCamera.pTargetEntity = PLAYER;
	}

	m_bEnable1rstPersonCamCntrlsScript = false;
	m_bAllow1rstPersonWeaponsCamera = false;
	m_bUseScriptZoomValuePed = false;
	m_bUseScriptZoomValueCar = false;
	m_bStartInterScript = true;
	m_bCameraJustRestored = true;
	m_fAvoidTheGeometryProbsTimer = 0.0f;
}

// 292cd8
void
CCamera::RestoreWithJumpCut(bool force)
{
	if (unk_1D0C && !force)
		return;
	unk_1D0C = 0;
	m_bRestoreByJumpCut = true;
	m_bLookingAtPlayer = true;
	m_bLookingAtVector = false;
	m_iTypeOfSwitch = JUMP_CUT;
	WhoIsInControlOfTheCamera = CAMCONTROL_GAME;
	m_iModeObbeCamIsInForCar = OBBE_INVALID;
	m_fPositionAlongSpline = 0.0f;
	m_bStartingSpline = false;
	m_bUseNearClipScript = false;
	m_bScriptParametersSetForInterPol = false;
	m_bCameraJustRestored = true;
	m_bEnable1rstPersonCamCntrlsScript = false;
	m_bAllow1rstPersonWeaponsCamera = false;

	if (!FindPlayerVehicle()) {
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		TheCamera.pTargetEntity = PLAYER;
	} else {
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		TheCamera.pTargetEntity = FindPlayerVehicle();
	}

	if (PLAYER->GetPedState() == PED_ENTER_CAR) {
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		TheCamera.pTargetEntity = PLAYER->m_pSeekTarget;
	}
	if (PLAYER->GetPedState() == PED_CARJACK || PLAYER->GetPedState() == PED_OPEN_DOOR) {
		m_iModeToGoTo = CCam::MODE_CAM_ON_A_STRING;
		TheCamera.pTargetEntity = PLAYER->m_pSeekTarget;
	}
	if (PLAYER->GetPedState() == PED_EXIT_CAR) {
		m_iModeToGoTo = CCam::MODE_FOLLOWPED;
		TheCamera.pTargetEntity = PLAYER;
	}

	m_bUseScriptZoomValuePed = false;
	m_bUseScriptZoomValueCar = false;
}

// 292eb8
void
CCamera::SetCamCutSceneOffSet(const CVector &pos)
{
	m_vecCutSceneOffset = pos;
}

// 292ee0
void
CCamera::SetCameraDirectlyBehindForFollowPed_CamOnAString()
{
	m_bCamDirectlyBehind = true;
	CPlayerPed *player = FindPlayerPed();
	if (player)
		m_PedOrientForBehindOrInFront = CGeneral::GetATanOfXY(player->GetForward().x, player->GetForward().y);
}

// 292f50
void
CCamera::SetCameraDirectlyInFrontForFollowPed_CamOnAString()
{
	m_bCamDirectlyInFront = true;
	CPlayerPed *player = FindPlayerPed();
	if (player)
		m_PedOrientForBehindOrInFront = CGeneral::GetATanOfXY(player->GetForward().x, player->GetForward().y);
}

// 292fc0
void
CCamera::SetCamPositionForFixedMode(const CVector &source, const CVector &upOffset)
{
	m_vecFixedModeSource = source;
	m_vecFixedModeUpOffSet = upOffset;
	m_bGarageFixedCamPositionSet = false;
}

// 293010
void
CCamera::SetFadeColour(uint8 r, uint8 g, uint8 b)
{
	if (m_bFading)
		return;
	if ((float)CDraw::FadeValue == 255.0f)
		return;
	DebugPrintf("fade colour set to %d %d %d\n", r, g, b);
	m_FadeTargetIsSplashScreen = false;
	if (r == 2 && g == 2 && b == 2)
		m_FadeTargetIsSplashScreen = true;
	CDraw::SetFadeColour(r, g, b);
}

// 2930e0
void
CCamera::SetNearClipScript(float clip)
{
	m_fNearClipScript = clip;
	m_bUseNearClipScript = true;
}

// 2930f0
void
CCamera::SetNewPlayerWeaponMode(int16 mode, int16 minZoom, int16 maxZoom)
{
	if (CSpecialFX::bSnapShotActive == true)
		return;
	PlayerWeaponMode.Mode = mode;
	PlayerWeaponMode.MaxZoom = maxZoom;
	PlayerWeaponMode.MinZoom = minZoom;
	PlayerWeaponMode.Duration = 0.0f;
	if (!m_bPlayerIsInGarage && !CHud::unk_3da048 && Cams[ActiveCam].Mode != CCam::MODE_FIXED &&
		(mode == CCam::MODE_SNIPER || mode == CCam::MODE_ROCKETLAUNCHER || mode == CCam::MODE_CAMERA ||
			mode == CCam::MODE_M16_1STPERSON))
		CHud::bScriptDontDisplayRadar = true;
}

// 293198
bool
CCamera::Using1stPersonWeaponMode()
{
	if (PlayerWeaponMode.Mode == CCam::MODE_SNIPER || PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON ||
		PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER ||
		PlayerWeaponMode.Mode == CCam::MODE_HELICANNON_1STPERSON || PlayerWeaponMode.Mode == CCam::MODE_CAMERA)
		return true;
	return false;
}

// 2931d8
void
CCamera::SetParametersForScriptInterpolation(float stopMoving, float catchUp, uint32 time)
{
	m_fScriptPercentageInterToStopMoving = stopMoving * 0.01f;
	m_fScriptPercentageInterToCatchUp = catchUp * 0.01f;
	m_fScriptTimeForInterPolation = time;
	m_bScriptParametersSetForInterPol = true;
}

// 293208
void
CCamera::SetPercentAlongCutScene(float percent)
{
	uint32 cam = ActiveCam;
	if (Cams[cam].Mode == CCam::MODE_FLYBY)
		Cams[cam].m_fTimeElapsedFloat = percent / 100.0f * Cams[cam].m_uiFinishTime;
	else {
		uint32 nextCam = (cam + 1) % 2;
		if (Cams[nextCam].Mode == CCam::MODE_FLYBY)
			Cams[nextCam].m_fTimeElapsedFloat = percent / 100.0f * Cams[nextCam].m_uiFinishTime;
	}
}

// 2932f8
void
CCamera::SetRslCamera(RslCamera *camera)
{
	m_pRslCamera = camera;
	m_viewMatrix.Attach(RslCameraGetViewMatrix(m_pRslCamera), false);
	m_mblur.MotionBlurOpen(m_pRslCamera);
}

// 293398
void
CCamera::SetWideScreenOn()
{
	m_WideScreenOn = true;
	CHud::m_Wants_To_Draw_Hud = false;
}

// 2933a8
void
CCamera::SetWideScreenOff()
{
	if (m_WideScreenOn == true)
		m_bWantsToSwitchWidescreenOff = m_WideScreenOn;
	else
		m_bWantsToSwitchWidescreenOff = false;
	CHud::m_Wants_To_Draw_Hud = true;
	CHud::m_pLastZoneName = CHud::m_pZoneName;
}

// 2933d8
void
CCamera::SetZoomValueFollowPedScript(int16 dist)
{
	if (dist == 0)
		m_fPedZoomValueScript = 0.0f;
	else if (dist == 1)
		m_fPedZoomValueScript = 2.5f;
	else if (dist == 2)
		m_fPedZoomValueScript = 3.5f;
	m_bUseScriptZoomValuePed = true;
}

// 293428
void
CCamera::SetZoomValueCamStringScript(int16 dist)
{
	if (!Cams[0].CamTargetEntity->IsVehicle())
		TheCamera.SetZoomValueFollowPedScript(dist);
	else {
		eVehicleAppearance appearance =
			(eVehicleAppearance)((CVehicle *)Cams[0].CamTargetEntity)->GetVehicleAppearance();
		int32 index = 0;
		TheCamera.GetArrPosForVehicleType(appearance, index);

		if (dist == 0)
			m_fCarZoomValueScript = ZOOM_ONE_DISTANCE[index];
		else if (dist == 1)
			m_fCarZoomValueScript = ZOOM_TWO_DISTANCE[index];
		else if (dist == 2)
			m_fCarZoomValueScript = ZOOM_THREE_DISTANCE[index];

		m_bUseScriptZoomValueCar = true;
	}
}

// 293520
void
CCamera::StartTransition(int16 newMode)
{
	int16 oldMode = Cams[ActiveCam].Mode;
	float betaOffset, targetBeta, camBeta, deltaBeta;

	m_bItsOkToLookJustAtThePlayer = false;
	m_fFractionInterToStopMoving = 0.25f;
	m_fFractionInterToStopCatchUp = 0.75f;
	m_bUseTransitionBeta = false;

	if ((Cams[ActiveCam].Mode == CCam::MODE_SNIPER || Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
			Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_CAMERA ||
			Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT) &&
		TheCamera.pTargetEntity->IsPed()) {
		float angle = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y) - HALFPI;
		((CPed *)TheCamera.pTargetEntity)->m_fRotationCur = angle;
		((CPed *)TheCamera.pTargetEntity)->m_fRotationDest = angle;
	}

	Cams[ActiveCam].m_cvecCamFixedModeVector = TheCamera.m_vecFixedModeVector;
	if (Cams[ActiveCam].CamTargetEntity)
		Cams[ActiveCam].CamTargetEntity->CleanUpOldReference(&Cams[ActiveCam].CamTargetEntity);
	Cams[ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;
	Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
	Cams[ActiveCam].m_cvecCamFixedModeSource = TheCamera.m_vecFixedModeSource;
	Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = TheCamera.m_vecFixedModeUpOffSet;
	Cams[ActiveCam].m_bCamLookingAtVector = TheCamera.m_bLookingAtVector;

	switch (newMode) {
	case CCam::MODE_SNIPER:
	case CCam::MODE_ROCKETLAUNCHER:
	case CCam::MODE_M16_1STPERSON:
	case CCam::MODE_SNIPER_RUNABOUT:
	case CCam::MODE_ROCKETLAUNCHER_RUNABOUT:
	case CCam::MODE_1STPERSON_RUNABOUT:
	case CCam::MODE_M16_1STPERSON_RUNABOUT:
	case CCam::MODE_FIGHT_CAM_RUNABOUT:
	case CCam::MODE_HELICANNON_1STPERSON:
	case CCam::MODE_CAMERA:
		if (FindPlayerVehicle())
			Cams[ActiveCam].Beta = Atan2(FindPlayerVehicle()->fx, FindPlayerVehicle()->fy);
		else
			Cams[ActiveCam].Beta = Atan2(PLAYER->fx, PLAYER->fy);
		Cams[ActiveCam].Alpha = 0.0f;
		break;

	case CCam::MODE_FOLLOWPED:
		betaOffset = DEGTORAD(55.0f);
		if (m_bJustCameOutOfGarage) {
			Cams[ActiveCam].Beta = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y) + PI;
			Cams[ActiveCam].m_fTransitionBeta = 0.0f;
		}
		if (m_bTargetJustCameOffTrain)
			m_bCamDirectlyInFront = true;
		if (Cams[ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING) {
			bool front = false;
			m_bUseTransitionBeta = true;
			camBeta = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);
			targetBeta = camBeta;
			deltaBeta = CGeneral::LimitRadianAngle(targetBeta - camBeta);
			if (Abs(deltaBeta) > HALFPI)
				front = true;
			if (front)
				Cams[ActiveCam].m_fTransitionBeta = targetBeta + betaOffset;
			else
				Cams[ActiveCam].m_fTransitionBeta = targetBeta + PI + betaOffset;
		}
		break;

	case CCam::MODE_BEHINDCAR:
	case CCam::MODE_BEHINDBOAT: Cams[ActiveCam].BetaSpeed = 0.0f; break;

	case CCam::MODE_CAM_ON_A_STRING:
		if (m_bLookingAtPlayer == true && !m_bJustCameOutOfGarage) {
			bool fromFixed;
			m_bUseTransitionBeta = true;
			if (Cams[ActiveCam].Mode == CCam::MODE_FIXED)
				fromFixed = true;
			else
				fromFixed = false;
			camBeta = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y);
			if (fromFixed) // both arms gave the same code
				Cams[ActiveCam].m_fTransitionBeta = camBeta;
			else
				Cams[ActiveCam].m_fTransitionBeta = camBeta;
		}
		break;

	case CCam::MODE_PED_DEAD_BABY: Cams[ActiveCam].Alpha = DEGTORAD(15.0f); break;
	}

	float beta = Cams[ActiveCam].Beta;
	if (Cams[ActiveCam].Mode == CCam::MODE_FOLLOWPED && newMode == CCam::MODE_CAM_ON_A_STRING ||
		Cams[ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING && newMode == CCam::MODE_FOLLOWPED)
		Cams[ActiveCam].Mode = newMode;
	else {
		Cams[ActiveCam].Init();
		Cams[ActiveCam].Mode = newMode;
		Cams[ActiveCam].Beta = beta;
	}

	bool switchPedMode = false;
	m_uiTransitionDuration = 1350;
	if (newMode == CCam::MODE_SYPHON && oldMode == CCam::MODE_SYPHON_CRIM_IN_FRONT)
		m_uiTransitionDuration = 1800;
	else if (newMode == CCam::MODE_CAM_ON_A_STRING &&
		(oldMode == CCam::MODE_SYPHON_CRIM_IN_FRONT || oldMode == CCam::MODE_FOLLOWPED ||
			oldMode == CCam::MODE_SYPHON || oldMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON)) {
		m_fFractionInterToStopMoving = 0.1f;
		m_fFractionInterToStopCatchUp = 0.9f;
		m_uiTransitionDuration = 750;
	} else if (oldMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON) {
		m_fFractionInterToStopMoving = FixedSyphonStopMoving;
		m_fFractionInterToStopCatchUp = FixedSyphonStopCatchUp;
		m_uiTransitionDuration = FixedSyphonDuration;
	} else if (oldMode == CCam::MODE_FIXED) {
		m_fFractionInterToStopMoving = 0.05f;
		m_fFractionInterToStopCatchUp = 0.95f;
	} else if (m_bPlayerWasOnBike && newMode == CCam::MODE_FOLLOWPED && oldMode == CCam::MODE_CAM_ON_A_STRING) {
		m_uiTransitionDuration = 800;
		m_fFractionInterToStopMoving = 0.02f;
		m_fFractionInterToStopCatchUp = 0.98f;
	} else if ((newMode == CCam::MODE_CAM_ON_A_STRING || newMode == CCam::MODE_BEHINDBOAT) &&
		(oldMode == CCam::MODE_SNIPER_RUNABOUT || oldMode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
			oldMode == CCam::MODE_1STPERSON_RUNABOUT || oldMode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
			oldMode == CCam::MODE_CAMERA)) {
		m_uiTransitionDuration = 1;
		m_fFractionInterToStopMoving = 0.0f;
		m_fFractionInterToStopCatchUp = 1.0f;
	} else if (newMode == CCam::MODE_SYPHON) {
		m_fFractionInterToStopMoving = SyphonStopMoving;
		m_fFractionInterToStopCatchUp = SyphonStopCatchUp;
		m_uiTransitionDuration = SyphonDuration;
		switchPedMode = true;
	} else if ((newMode == CCam::MODE_FOLLOWPED || newMode == CCam::MODE_SYPHON_CRIM_IN_FRONT ||
				   newMode == CCam::MODE_SYPHON || newMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON) &&
		(oldMode == CCam::MODE_SYPHON_CRIM_IN_FRONT || oldMode == CCam::MODE_FOLLOWPED ||
			oldMode == CCam::MODE_SYPHON || oldMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON)) {
		m_fFractionInterToStopMoving = 0.1f;
		m_fFractionInterToStopCatchUp = 0.9f;
		m_uiTransitionDuration = 350;
		switchPedMode = true;
	} else
		m_uiTransitionDuration = 1350; // already set above

	m_uiTransitionState = 1;
	m_uiTimeTransitionStart = CTimer::GetTimeInMilliseconds();
	m_uiTransitionJUSTStarted = 1;
	if (m_vecDoingSpecialInterPolation) {
		m_cvecStartingSourceForInterPol = SourceDuringInter;
		m_cvecStartingTargetForInterPol = TargetDuringInter;
		m_cvecStartingUpForInterPol = UpDuringInter;
		m_fStartingAlphaForInterPol = m_fAlphaDuringInterPol;
		m_fStartingBetaForInterPol = m_fBetaDuringInterPol;
	} else {
		m_cvecStartingSourceForInterPol = Cams[ActiveCam].Source;
		m_cvecStartingTargetForInterPol = Cams[ActiveCam].m_cvecTargetCoorsForFudgeInter;
		m_cvecStartingUpForInterPol = Cams[ActiveCam].Up;
		m_fStartingAlphaForInterPol = Cams[ActiveCam].m_fTrueAlpha;
		m_fStartingBetaForInterPol = Cams[ActiveCam].m_fTrueBeta;
	}

	Cams[ActiveCam].m_bCamLookingAtVector = m_bLookingAtVector;
	Cams[ActiveCam].m_cvecCamFixedModeVector = TheCamera.m_vecFixedModeVector;
	Cams[ActiveCam].m_cvecCamFixedModeSource = TheCamera.m_vecFixedModeSource;
	Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = TheCamera.m_vecFixedModeUpOffSet;
	TheCamera.Cams[ActiveCam].Mode = newMode; // already done above
	Cams[ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;
	m_uiTransitionState = 1; // these three already done above
	m_uiTimeTransitionStart = CTimer::GetTimeInMilliseconds();
	m_uiTransitionJUSTStarted = 1;
	m_fStartingFOVForInterPol = TheCamera.Cams[ActiveCam].FOV;
	m_cvecSourceSpeedAtStartInter = Cams[ActiveCam].m_cvecSourceSpeedOverOneFrame;
	m_cvecTargetSpeedAtStartInter = Cams[ActiveCam].m_cvecTargetSpeedOverOneFrame;
	m_cvecUpSpeedAtStartInter = Cams[ActiveCam].m_cvecUpOverOneFrame;
	m_fAlphaSpeedAtStartInter = Cams[ActiveCam].m_fAlphaSpeedOverOneFrame;
	m_fBetaSpeedAtStartInter = Cams[ActiveCam].m_fBetaSpeedOverOneFrame;
	m_fFOVSpeedAtStartInter = Cams[ActiveCam].m_fFovSpeedOverOneFrame;
	Cams[ActiveCam].ResetStatics = true;

	if (!m_bLookingAtPlayer) {
		if (m_bScriptParametersSetForInterPol == true) {
			m_fFractionInterToStopMoving = m_fScriptPercentageInterToStopMoving;
			m_fFractionInterToStopCatchUp = m_fScriptPercentageInterToCatchUp;
			m_uiTransitionDuration = m_fScriptTimeForInterPolation;
		}
		m_uiTransitionDurationTargetCoors = m_uiTransitionDuration;
		m_fFractionInterToStopMovingTarget = m_fFractionInterToStopMoving;
		m_fFractionInterToStopCatchUpTarget = m_fFractionInterToStopCatchUp;
	} else {
		if (switchPedMode)
			m_uiTransitionDurationTargetCoors = 350;
		else
			m_uiTransitionDurationTargetCoors = 600;
		m_fFractionInterToStopMovingTarget = 0.0f;
		m_fFractionInterToStopCatchUpTarget = 1.0f;
	}
}

// 294130
void
CCamera::StartTransitionWhenNotFinishedInter(int16 mode)
{
	m_vecDoingSpecialInterPolation = true;
	StartTransition(mode);
}

// 294160
void
CCamera::StoreValuesDuringInterPol(CVector &source, CVector &target, CVector &up, float &fov)
{
	SourceDuringInter = source;
	TargetDuringInter = target;
	UpDuringInter = up;
	FOVDuringInter = fov;
	CVector dist = source - TargetDuringInter;
	float distOnGround = dist.Magnitude2D();
	m_fBetaDuringInterPol = CGeneral::GetATanOfXY(dist.x, dist.y);
	m_fAlphaDuringInterPol = CGeneral::GetATanOfXY(distOnGround, dist.z);
}

// 2942b8
void
CCamera::UpdateSoundDistances()
{
	CVector center, end;
	CEntity *entity;
	CColPoint colPoint;
	float f;
	int8 n;

	if ((Cams[ActiveCam].Mode == CCam::MODE_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_SNIPER ||
			Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT ||
			Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_CAMERA ||
			Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER) &&
		pTargetEntity->IsPed())
		center = GetPosition() + 0.5f * GetForward();
	else
		center = GetPosition() + 5.0f * GetForward();

	// check up
	n = CTimer::GetFrameCounter() % 12;
	if (n == 0) {
		SoundDistUpAsReadOld = SoundDistUpAsRead;
		if (CWorld::ProcessVerticalLine(
				center, center.z + 20.0f, colPoint, entity, true, false, false, false, true, false, nil))
			SoundDistUpAsRead = colPoint.GetPoint().z - center.z;
		else
			SoundDistUpAsRead = 20.0f;
	}
	f = (n + 1) / 6.0f;
	SoundDistUp = SoundDistUpAsRead * f + SoundDistUpAsReadOld * (1.0f - f);
}

// 2944f8
void
CCamera::UpdateTargetEntity()
{
	bool enteringCar = false;
	bool obbeCam = false;

	m_bPlayerWasOnBike = false;
	if (TheCamera.pTargetEntity && TheCamera.pTargetEntity->IsVehicle() &&
		((CVehicle *)TheCamera.pTargetEntity)->m_vehType == VEHICLE_TYPE_BIKE)
		m_bPlayerWasOnBike = true;

	if (WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) {
		obbeCam = true;
		if (m_iModeObbeCamIsInForCar == OBBE_COPCAR_WHEEL || m_iModeObbeCamIsInForCar == OBBE_COPCAR) {
			if (FindPlayerPed()->GetPedState() != PED_ARRESTED)
				obbeCam = false;
			if (FindPlayerVehicle() == nil)
				TheCamera.pTargetEntity = FindPlayerPed();
		}
	}

	if ((m_bLookingAtPlayer == true || obbeCam) && m_uiTransitionState == 0 || TheCamera.pTargetEntity == nil ||
		m_bTargetJustBeenOnTrain == true) {
		if (FindPlayerVehicle() == nil) {
			TheCamera.pTargetEntity = FindPlayerPed();
			if (TheCamera.pTargetEntity) {
				// this keeps the camera on the player while entering cars
				if (FindPlayerPed()->GetPedState() == PED_ENTER_CAR || FindPlayerPed()->GetPedState() == PED_CARJACK ||
					FindPlayerPed()->GetPedState() == PED_OPEN_DOOR)
					enteringCar = true;

				if (!enteringCar)
					if (pTargetEntity != Cams[ActiveCam].CamTargetEntity)
						Cams[ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;
			}
		} else
			TheCamera.pTargetEntity = FindPlayerVehicle();

		bool cantOpen = true;
		if (PLAYER) {
			if (PLAYER->m_pMyVehicle) {
				if (FindPlayerPed()->m_pMyVehicle->CanPedOpenLocks(FindPlayerPed()))
					cantOpen = false;
			} else if (FindPlayerPed()->m_carInObjective &&
				(FindPlayerPed()->GetPedState() == PED_ENTER_CAR || FindPlayerPed()->GetPedState() == PED_CARJACK ||
					FindPlayerPed()->GetPedState() == PED_OPEN_DOOR)) {
				if (FindPlayerPed()->m_carInObjective->CanPedOpenLocks(FindPlayerPed()))
					cantOpen = false;
			}
		}

		if (PLAYER) {
			if (PLAYER->GetPedState() == PED_ENTER_CAR && !cantOpen) {
				if (!enteringCar && CarZoomIndicator != CAM_ZOOM_1STPRS) {
					TheCamera.pTargetEntity = PLAYER->m_pMyVehicle;
					if (PLAYER->m_pMyVehicle == nil)
						TheCamera.pTargetEntity = FindPlayerPed();
				}
			}

			if ((PLAYER->GetPedState() == PED_CARJACK || PLAYER->GetPedState() == PED_OPEN_DOOR) && !cantOpen) {
				if (!enteringCar && CarZoomIndicator != CAM_ZOOM_1STPRS)
					TheCamera.pTargetEntity = PLAYER->m_pMyVehicle;
				if (PLAYER->m_pMyVehicle == nil)
					TheCamera.pTargetEntity = FindPlayerPed();
			}

			if (PLAYER->GetPedState() == PED_EXIT_CAR)
				TheCamera.pTargetEntity = FindPlayerPed();
			if (PLAYER->GetPedState() == PED_DRAG_FROM_CAR)
				TheCamera.pTargetEntity = FindPlayerPed();
		}
	}
	if (FindPlayerPed() && TheCamera.pTargetEntity->IsVehicle() && CarZoomIndicator == CAM_ZOOM_1STPRS &&
		FindPlayerPed()->GetPedState() == PED_ARRESTED)
		TheCamera.pTargetEntity = FindPlayerPed();
}

// 2949e0
void
CCamera::TakeControl(CEntity *target, int16 mode, int16 typeOfSwitch, int32 controller)
{
	bool doSwitch = true;
	if (controller == CAMCONTROL_OBBE && WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT)
		doSwitch = false;
	if (doSwitch) {
		WhoIsInControlOfTheCamera = controller;
		if (target == nil) {
			if (FindPlayerVehicle())
				target = FindPlayerVehicle();
			else
				target = PLAYER;
		} else if (mode == CCam::MODE_NONE) {
			// Why are we checking the old entity?
			if (TheCamera.pTargetEntity->IsPed())
				mode = CCam::MODE_FOLLOWPED;
			else if (TheCamera.pTargetEntity->IsVehicle())
				mode = CCam::MODE_CAM_ON_A_STRING;
		}

		m_bLookingAtVector = false;
		TheCamera.pTargetEntity = target;
		m_iModeToGoTo = mode;
		m_iTypeOfSwitch = typeOfSwitch;
		m_bLookingAtPlayer = false;
		m_bStartInterScript = true;
		FindPlayerPed();
	}
}

// 294b10
void
CCamera::TakeControlNoEntity(const CVector &position, int16 typeOfSwitch, int32 controller)
{
	bool doSwitch = true;
	if (controller == CAMCONTROL_OBBE && WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT)
		doSwitch = false;
	if (doSwitch) {
		WhoIsInControlOfTheCamera = controller;
		m_bLookingAtVector = true;
		m_bLookingAtPlayer = false;
		m_iModeToGoTo = CCam::MODE_FIXED;
		m_vecFixedModeVector = position;
		m_iTypeOfSwitch = typeOfSwitch;
		m_bStartInterScript = true;
	}
}

// 294b88
void
CCamera::TakeControlWithSpline(int16 typeOfSwitch)
{
	m_iModeToGoTo = CCam::MODE_FLYBY;
	m_iTypeOfSwitch = typeOfSwitch;
	unk_1D0C = 1;
	m_bLookingAtPlayer = false;
	m_bLookingAtVector = false;
	m_bcutsceneFinished = false;
	m_bStartInterScript = true;
}

// not in reVC, names ours
static float fHeliCamWaterOffset = 1.0f; // 0x3D6FE0
static float fBoatCamWaterOffset = 1.0f; // 0x3D6FE4

// 294bb0
bool
CCamera::TryToStartNewCamMode(int32 obbeMode)
{
	CVector camPos, playerSpeed, fwd;
	float ground;
	bool foundGround;

	switch (obbeMode) {
	case OBBE_WHEEL: {
		CVehicle *veh = FindPlayerVehicle();
		if (veh == nil || (veh->m_vehType == VEHICLE_TYPE_BOAT && ModelIndexOf(pTargetEntity) != (uint32)MI_SKIMMER) ||
			veh->GetModelIndex() == MI_RHINO)
			return false;
		CVector target, forward;
		target = Multiply3x3(FindPlayerVehicle()->GetMatrix(), CVector(-1.4f, -2.3f, 0.3f));
		target += FindPlayerVehicle()->GetPosition();
		forward = FindPlayerVehicle()->GetForward();
		if (!CWorld::GetIsLineOfSightClear(veh->GetPosition(), target, true, false, false, false, false, false))
			return false;
		TheCamera.TakeControl(veh, CCam::MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	}
	case OBBE_1:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 20.0f * playerSpeed;
		camPos += CVector(playerSpeed.y * 3.0f, -playerSpeed.x * 3.0f, 0.0f);
		if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT &&
			ModelIndexOf(pTargetEntity) != (uint32)MI_SKIMMER)
			return false;
		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z + 5.0f, &foundGround);
		if (foundGround)
			camPos.z = ground + 1.5f;
		else {
			ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z - 5.0f, &foundGround);
			if (foundGround)
				camPos.z = ground + 1.5f;
		}
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		fwd = FindPlayerCoors() - camPos;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 40.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return false;
		// too close
		if (fwd.Magnitude() < 2.5f)
			return false;
		TheCamera.SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_2:
		if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT &&
			ModelIndexOf(pTargetEntity) != (uint32)MI_SKIMMER)
			return false;
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 16.0f * playerSpeed;
		camPos += CVector(playerSpeed.y * 2.5f, -playerSpeed.x * 2.5f, 0.0f);
		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z + 5.0f, &foundGround);
		if (foundGround)
			camPos.z = ground + 0.5f;
		else {
			ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z - 5.0f, &foundGround);
			if (foundGround)
				camPos.z = ground + 0.5f;
		}
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		fwd = FindPlayerCoors() - camPos;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwd.Magnitude() > 29.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return false;
		// too close
		if (fwd.Magnitude() < 2.0f)
			return false;
		TheCamera.SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_3:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 30.0f * playerSpeed;
		camPos += CVector(8.0f * playerSpeed.y, -8.0f * playerSpeed.x, 0.0f);
		camPos.z += 16.0f;
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		TheCamera.SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_1STPERSON:
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_1STPERSON, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_5:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 30.0f * playerSpeed;
		camPos += CVector(-6.0f * playerSpeed.y, 6.0f * playerSpeed.x, 0.0f);
		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z + 5.0f, &foundGround);
		if (foundGround)
			camPos.z = ground + 3.5f;
		else {
			ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z - 5.0f, &foundGround);
			if (foundGround)
				camPos.z = ground + 3.5f;
		}
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		TheCamera.SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_ONSTRING:
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_COPCAR:
		if (FindPlayerPed()->m_Wanted.m_nWantedLevel <= 0)
			return false;
		if (FindPlayerVehicle() == nil)
			return false;
		if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT &&
			ModelIndexOf(pTargetEntity) != (uint32)MI_SKIMMER)
			return false;
		{
			CVehiclePool *pool = CPools::GetVehiclePool();
			int32 i = pool->GetSize();
			while (i--) {
				CVehicle *veh = pool->GetSlot(i);
				if (veh && veh->IsCar() && veh != FindPlayerVehicle() && veh->bIsLawEnforcer &&
					veh->GetStatus() == STATUS_PHYSICS) {
					float dx = veh->GetPosition().x - FindPlayerCoors().x;
					float dy = veh->GetPosition().y - FindPlayerCoors().y;
					if ((FindPlayerCoors() - veh->GetPosition()).Magnitude() < 30.0f) {
						if (dx * FindPlayerVehicle()->GetForward().x + dy * FindPlayerVehicle()->GetForward().y <
								0.0f &&
							veh->GetForward().x * FindPlayerVehicle()->GetForward().x +
									veh->GetForward().y * FindPlayerVehicle()->GetForward().y >
								0.8f) {
							TheCamera.TakeControl(veh, CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
							return true;
						}
					}
				}
			}
			return false;
		}
	case OBBE_COPCAR_WHEEL:
		if (FindPlayerPed()->m_Wanted.m_nWantedLevel <= 0)
			return false;
		if (FindPlayerVehicle() == nil)
			return false;
		{
			CVehiclePool *pool = CPools::GetVehiclePool();
			int32 i = pool->GetSize();
			if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT &&
				ModelIndexOf(pTargetEntity) != (uint32)MI_SKIMMER)
				return false;
			while (i--) {
				CVehicle *veh = pool->GetSlot(i);
				if (veh && veh->IsCar() && veh != FindPlayerVehicle() && veh->bIsLawEnforcer) {
					float dx = veh->GetPosition().x - FindPlayerCoors().x;
					float dy = veh->GetPosition().y - FindPlayerCoors().y;
					if ((FindPlayerCoors() - veh->GetPosition()).Magnitude() < 30.0f) {
						if (dx * FindPlayerVehicle()->GetForward().x + dy * FindPlayerVehicle()->GetForward().y <
								0.0f &&
							veh->GetForward().x * FindPlayerVehicle()->GetForward().x +
									veh->GetForward().y * FindPlayerVehicle()->GetForward().y >
								0.8f) {
							CVector target, forward;
							target = Multiply3x3(veh->GetMatrix(), CVector(-1.4f, -2.3f, 0.3f));
							target += veh->GetPosition();
							forward = veh->GetForward();
							if (!CWorld::GetIsLineOfSightClear(
									veh->GetPosition(), target, true, false, false, false, false, false))
								return false;
							TheCamera.TakeControl(veh, CCam::MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
							return true;
						}
					}
				}
			}
			return false;
		}
	case OBBE_9:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 15.0f * playerSpeed;
		camPos += CVector(2.0f, 1.0f, 0.0f);
		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z + 5.0f, &foundGround);
		if (foundGround)
			camPos.z = ground + 0.5f;
		else {
			ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z - 5.0f, &foundGround);
			if (foundGround)
				camPos.z = ground + 0.5f;
		}
		TheCamera.SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_10:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 5.0f * playerSpeed;
		camPos += CVector(2.0f, 1.0f, 0.5f);
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		TheCamera.SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_11:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 20.0f * playerSpeed;
		camPos += CVector(2.0f, 1.0f, 20.0f);
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		TheCamera.SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_12:
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 5.0f * playerSpeed;
		camPos += CVector(2.0f, 1.0f, 10.5f);
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		TheCamera.SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	case OBBE_13: TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_TOPDOWN, JUMP_CUT, CAMCONTROL_OBBE); return true;
	// Heli modes
	case OBBE_14: {
		CVehicle *veh = FindPlayerVehicle();
		if (veh == nil)
			return false;
		CVector target, forward;
		target = Multiply3x3(FindPlayerVehicle()->GetMatrix(), CVector(-1.4f, -2.3f, 0.3f));
		target += FindPlayerVehicle()->GetPosition();
		forward = FindPlayerVehicle()->GetForward();
		if (veh->m_vehType != VEHICLE_TYPE_BOAT &&
			!CWorld::GetIsLineOfSightClear(veh->GetPosition(), target, true, false, false, false, false, false))
			return false;
		TheCamera.TakeControl(veh, CCam::MODE_WHEELCAM, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	}
	case OBBE_15: {
		if (FindPlayerVehicle() == nil)
			return false;
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		if (playerSpeed.MagnitudeSqr() > 0.0f)
			playerSpeed.Normalise();
		else
			playerSpeed.x = 1.0f;
		camPos += 34.0f * playerSpeed;
		camPos.z = FindPlayerCoors().z + 0.5f;
		if (FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT)
			camPos.z += 1.0f;
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		CVector fwdTotal = FindPlayerCoors() - camPos;
		fwd = FindPlayerCoors() - camPos;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwdTotal.Magnitude() > 44.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return false;
		// too close
		if (fwdTotal.Magnitude() < 3.0f)
			return false;
		TheCamera.SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	}
	case OBBE_16: {
		if (FindPlayerVehicle() == nil)
			return false;
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		float angle = CGeneral::GetATanOfXY(playerSpeed.x, playerSpeed.y) + DEGTORAD(60.0f);
		playerSpeed += CVector(Cos(angle), Sin(angle), 0.0f);
		playerSpeed.Normalise();
		camPos += 30.0f * playerSpeed;
		camPos.z = FindPlayerCoors().z - 5.5f;
		bool foundGround = false;
		float ground;
		ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z, &foundGround);
		if (foundGround == true)
			camPos.z = ground + 0.5f;
		else if (CWaterLevel::GetWaterLevelNoWaves(camPos.x, camPos.y, camPos.z, &ground)) {
			float waterOffset = fHeliCamWaterOffset;
			if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT)
				waterOffset = fBoatCamWaterOffset;
			if (camPos.z < ground + waterOffset)
				camPos.z = ground + waterOffset;
		}
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		CVector fwdTotal = FindPlayerCoors() - camPos;
		// too far
		if (fwdTotal.Magnitude() > 50.0f)
			return false;
		// too close
		if (fwdTotal.Magnitude() < 3.0f)
			return false;
		TheCamera.SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	}
	case OBBE_17: {
		if (FindPlayerVehicle() == nil)
			return false;
		camPos = FindPlayerCoors();
		playerSpeed = FindPlayerSpeed();
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		float angle = CGeneral::GetATanOfXY(playerSpeed.x, playerSpeed.y) + DEGTORAD(190.0f);
		playerSpeed += CVector(Cos(angle), Sin(angle), 0.0f);
		playerSpeed.Normalise();
		camPos += 25.0f * playerSpeed;
		camPos.z = FindPlayerCoors().z - 1.0f;
		bool foundGround = false;
		float ground;
		ground = CWorld::FindRoofZFor3DCoord(camPos.x, camPos.y, camPos.z, &foundGround);
		if (foundGround == true)
			camPos.z = ground + 0.5f;
		else if (CWaterLevel::GetWaterLevelNoWaves(camPos.x, camPos.y, camPos.z, &ground)) {
			float waterOffset = fHeliCamWaterOffset;
			if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT)
				waterOffset = fBoatCamWaterOffset;
			if (camPos.z < ground + waterOffset)
				camPos.z = ground + waterOffset;
		}
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		CVector fwdTotal = FindPlayerCoors() - camPos;
		fwd = FindPlayerCoors() - camPos;
		fwd.z = 0.0f;
		// too far and driving away from cam
		if (fwdTotal.Magnitude() > 50.0f && DotProduct(FindPlayerSpeed(), fwd) > 0.0f)
			return false;
		// too close
		if (fwdTotal.Magnitude() < 2.0f)
			return false;
		TheCamera.SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	}
	case OBBE_18: {
		camPos = FindPlayerCoors();
		if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT)
			camPos.z += 23.0f;
		else
			camPos.z -= 23.0f;
		playerSpeed = FindPlayerSpeed();
		float angle = CGeneral::GetATanOfXY(playerSpeed.x, playerSpeed.y) + DEGTORAD(145.0f);
		playerSpeed += CVector(Cos(angle), Sin(angle), 0.0f);
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		camPos += 15.0f * playerSpeed;
		bool foundGround = false;
		float ground;
		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z, &foundGround);
		if (foundGround) {
			if (camPos.z < ground)
				camPos.z = ground + 0.5f;
		} else if (CWaterLevel::GetWaterLevelNoWaves(camPos.x, camPos.y, camPos.z, &ground)) {
			float waterOffset = fHeliCamWaterOffset;
			if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT)
				waterOffset = fBoatCamWaterOffset;
			if (camPos.z < ground + waterOffset)
				camPos.z = ground + waterOffset;
		}
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		CVector fwdTotal = FindPlayerCoors() - camPos;
		// too far
		if (fwdTotal.Magnitude() > 57.0f)
			return false;
		// too close
		if (fwdTotal.Magnitude() < 1.0f)
			return false;
		TheCamera.SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	}
	case OBBE_19: {
		camPos = FindPlayerCoors();
		if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT)
			camPos.z += 4.0f;
		else
			camPos.z -= 1.0f;
		playerSpeed = FindPlayerSpeed();
		float angle = CGeneral::GetATanOfXY(playerSpeed.x, playerSpeed.y) + DEGTORAD(28.0f);
		playerSpeed += CVector(Cos(angle), Sin(angle), 0.0f);
		playerSpeed.z = 0.0f;
		playerSpeed.Normalise();
		camPos += 12.5f * playerSpeed;
		bool foundGround = false;
		float ground;
		ground = CWorld::FindGroundZFor3DCoord(camPos.x, camPos.y, camPos.z, &foundGround);
		if (foundGround) {
			if (camPos.z < ground)
				camPos.z = ground + 0.5f;
		} else if (CWaterLevel::GetWaterLevelNoWaves(camPos.x, camPos.y, camPos.z, &ground)) {
			float waterOffset = fHeliCamWaterOffset;
			if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BOAT)
				waterOffset = fBoatCamWaterOffset;
			if (camPos.z < ground + waterOffset)
				camPos.z = ground + waterOffset;
		}
		if (!CWorld::GetIsLineOfSightClear(FindPlayerCoors(), camPos, true, false, false, false, false, false))
			return false;
		CVector fwdTotal = FindPlayerCoors() - camPos;
		// too far
		if (fwdTotal.Magnitude() > 36.0f)
			return false;
		// too close
		if (fwdTotal.Magnitude() < 2.0f)
			return false;
		TheCamera.SetCamPositionForFixedMode(camPos, CVector(0.0f, 0.0f, 0.0f));
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_FIXED, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	}
	case OBBE_ONSTRING_HELI:
		TheCamera.TakeControl(FindPlayerEntity(), CCam::MODE_CAM_ON_A_STRING, JUMP_CUT, CAMCONTROL_OBBE);
		return true;
	default: return false;
	}
}

// 297a08
void
CCamera::UpdateAimingCoors(const CVector &coors)
{
	m_cvecAimingTargetCoors = coors;
}

// 298c98
void
CCamera::UpdateViewMatrix()
{
	m_viewMatrix.Update();
}

// 298cb8
bool
CCamera::IsSphereVisible(const CVector &center, float radius)
{
	CVuVector sphere;
	CVector pos = center + gCurrentViewOffs;
	*(uint128 *)&sphere = *(uint128 *)&pos;
	sphere.w = radius;
	return IsSphereInFrustum(&sphere, 0) != 0;
}

// 298d28
bool
CCamera::IsSphereVisible(const CVector &center, float radius, const CMatrix *mat)
{
	CVector c;
	const CVector *normal;
	TransformPointBreak(c, *mat, center);
	if (c.y + radius < CDraw::GetNearClipZ())
		return false;
	if (c.y - radius > CDraw::GetFarClipZ())
		return false;
	if (c.x * m_vecFrustumNormalRight.x + c.y * m_vecFrustumNormalRight.y > radius)
		return false;
	if (c.x * m_vecFrustumNormalLeft.x + c.y * m_vecFrustumNormalLeft.y > radius)
		return false;
	const CVector *normal2 = &m_vecFrustumNormalBottom;
	if (c.y * normal2->y + c.z * normal2->z > radius)
		return false;
	const CVector *normal3 = &m_vecFrustumNormalTop;
	if (c.y * normal3->y + c.z * normal3->z > radius)
		return false;
	return true;
}

// ---- CCamera::CamControl. The names of the tweakable statics are ours
static float fSyphonAngleForJumpCut = 30.0f; // 0x3D6CCC, degrees; not in reVC

// 2886d8
void
CCamera::CamControl()
{
	static int16 ReqMode;
	bool boatTarget = false;
	bool stairs = false;
	int32 PrevMode = Cams[ActiveCam].Mode;
	bool switchByJumpCut = false;
	//! GUESS: unused, inferred from the size of the frame
	CVector unk1;
	CVector garageCenter, garageDoorPos1, garageDoorPos2;
	//! GUESS: unused, inferred from the size of the frame
	CVector unk2;
	CVector targetPos;
	CVector garageCenterToDoor, garageCamPos;
	float distToDoor = 0.0f, distToDoor2 = 0.0f;
	float distGarageCam = 13.0f;
	int32 whichDoor = 0;
	bool stopArrestCam;

	m_bObbeCinematicPedCamOn = false;
	m_bObbeCinematicCarCamOn = false;
	m_bUseTransitionBeta = false;
	m_bUseSpecialFovTrain = false;
	m_bJustCameOutOfGarage = false;
	m_bTargetJustCameOffTrain = false;
	m_bInATunnelAndABigVehicle = false;
	m_bJustJumpedOutOf1stPersonBecauseOfTarget = false;
	bSwitchedToObbeCam = false;

	if (Cams[ActiveCam].CamTargetEntity == nil && pTargetEntity == nil)
		pTargetEntity = PLAYER;

	m_iZoneCullFrameNumWereAt++;
	if (m_iZoneCullFrameNumWereAt > m_iCheckCullZoneThisNumFrames)
		m_iZoneCullFrameNumWereAt = 1;
	if (m_iZoneCullFrameNumWereAt == m_iCheckCullZoneThisNumFrames)
		m_bCullZoneChecksOn = true;
	else
		m_bCullZoneChecksOn = false;
	//! MAYBE: read before the first test, needed for the match
	bool restoreByJumpCut = m_bRestoreByJumpCut;
	if (m_bCullZoneChecksOn == true || restoreByJumpCut) {
		if (CCullZones::CamCloseInForPlayer())
			m_bFailedCullZoneTestPreviously = true;
		else
			m_bFailedCullZoneTestPreviously = false;
	}

	if (m_bLookingAtPlayer == true) {
		CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_CAMERA);
		FindPlayerPed()->bIsVisible = true;
	}

	if (!CTimer::m_UserPause && !CTimer::m_CodePause && !m_bIdleOn) {
		float CloseInCarHeightTarget = 0.0f;
		float CloseInPedHeightTarget = 0.0f;

		if (m_bTargetJustBeenOnTrain == true) {
			// Getting off train
			bool bGotOff = false;
			if (!pTargetEntity->IsVehicle())
				bGotOff = true;
			else if (((CVehicle *)pTargetEntity)->GetVehicleType() != VEHICLE_TYPE_TRAIN)
				bGotOff = true;
			if (bGotOff) {
				Restore();
				m_bTargetJustBeenOnTrain = false;
				m_bTargetJustCameOffTrain = true;
				SetWideScreenOff();
			}
		}

		// Vehicle target
		if (pTargetEntity->IsVehicle()) {
			if (((CVehicle *)pTargetEntity)->m_vehType == VEHICLE_TYPE_TRAIN) {
				if (!m_bTargetJustBeenOnTrain) {
					m_bInitialNodeFound = false;
					m_bInitialNoNodeStaticsSet = false;
				}
				Process_Train_Camera_Control();
			} else {
				if (((CVehicle *)pTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT &&
					ModelIndexOf(pTargetEntity) != (uint32)MI_SKIMMER)
					boatTarget = true;

				// Change user selected mode
				if (CPad::GetPad(0)->CycleCameraModeUpJustDown() &&
					(m_bLookingAtPlayer == true || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) && !m_WideScreenOn) {
					CarZoomIndicator--;
					// disable topdown here
					if (CarZoomIndicator == CAM_ZOOM_TOPDOWN)
						CarZoomIndicator--;
				}
				if (CPad::GetPad(0)->CycleCameraModeDownJustDown() &&
					(m_bLookingAtPlayer == true || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) && !m_WideScreenOn) {
					CarZoomIndicator++;
					if (CarZoomIndicator == CAM_ZOOM_TOPDOWN)
						CarZoomIndicator++;
				}
				if (!m_bFailedCullZoneTestPreviously) {
					if (CarZoomIndicator > CAM_ZOOM_CINEMATIC)
						CarZoomIndicator = CAM_ZOOM_1STPRS;
					else if (CarZoomIndicator < CAM_ZOOM_1STPRS)
						CarZoomIndicator = CAM_ZOOM_CINEMATIC;
				}

				if (m_bFailedCullZoneTestPreviously)
					if (CarZoomIndicator != CAM_ZOOM_TOPDOWN && CarZoomIndicator != CAM_ZOOM_1STPRS)
						ReqMode = CCam::MODE_CAM_ON_A_STRING;

				int32 vehType = ((CVehicle *)pTargetEntity)->m_vehType;
				if (((CVehicle *)pTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT &&
					ModelIndexOf(pTargetEntity) == (uint32)MI_SKIMMER)
					vehType = VEHICLE_TYPE_CAR;
				if (vehType == VEHICLE_TYPE_CAR || vehType == VEHICLE_TYPE_BIKE) {
					CAttributeZone *stairsZone = nil;
					if (vehType == VEHICLE_TYPE_BIKE && CCullZones::CamStairsForPlayer()) {
						stairsZone = CCullZones::FindZoneWithStairsAttributeForPlayer();
						if (stairsZone)
							stairs = true;
					}

					if (CGarages::IsPointInAGarageCameraZone(EntityPos(pTargetEntity)) || stairs) {
						if (!m_bGarageFixedCamPositionSet && m_bLookingAtPlayer == true ||
							WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) {
							if (pToGarageWeAreIn || stairsZone) {
								float ground;
								bool foundGround;

								targetPos = EntityPos(pTargetEntity);
								if (pToGarageWeAreIn) {
									if (pToGarageWeAreIn->m_pDoor1) {
										garageDoorPos1.x = pToGarageWeAreIn->m_fDoor1X;
										garageDoorPos1.y = pToGarageWeAreIn->m_fDoor1Y;
										garageDoorPos1.z = 0.0f;
										targetPos.z = 0.0f;
										distToDoor = (targetPos - garageDoorPos1).Magnitude2D();
										whichDoor = 1;
									} else if (pToGarageWeAreIn->m_pDoor2) {
										if (whichDoor == 1) {
											garageDoorPos2.x = pToGarageWeAreIn->m_fDoor2X;
											garageDoorPos2.y = pToGarageWeAreIn->m_fDoor2Y;
											garageDoorPos2.z = 0.0f;
											targetPos.z = 0.0f;
											distToDoor2 = (targetPos - garageDoorPos2).Magnitude2D();
											if (distToDoor2 < distToDoor)
												whichDoor = 2;
										} else
											whichDoor = 2;
									} else {
										garageDoorPos1.x = EntityPos(pTargetEntity).x;
										garageDoorPos1.y = EntityPos(pTargetEntity).y;
										garageDoorPos2.z = 0.0f;
										whichDoor = 1;
									}
								} else {
									garageDoorPos1 = Cams[ActiveCam].Source;
									garageCenter = CVector((stairsZone->minx + stairsZone->maxx) / 2,
										(stairsZone->miny + stairsZone->maxy) / 2, 0.0f);
									whichDoor = 1;
									if ((garageCenter - garageDoorPos1).Magnitude2D() > 15.0f) {
										bool bClearViewOutside = true;
										CVector dirOutside = EntityPos(TheCamera.pTargetEntity) - garageCenter;
										dirOutside.z = 0.0f;
										dirOutside.Normalise();
										float zoneDim = Max(
											stairsZone->maxx - stairsZone->minx, stairsZone->maxy - stairsZone->miny);
										zoneDim *= 2.0f;
										CVector posOutside = EntityPos(TheCamera.pTargetEntity) + zoneDim * dirOutside;
										if (!CWorld::GetIsLineOfSightClear(EntityPos(TheCamera.pTargetEntity),
												posOutside, true, false, false, false, false, false, true)) {
											posOutside = EntityPos(TheCamera.pTargetEntity) - zoneDim * dirOutside;
											if (!CWorld::GetIsLineOfSightClear(EntityPos(TheCamera.pTargetEntity),
													posOutside, true, false, false, false, false, false, true))
												bClearViewOutside = false;
										}
										if (bClearViewOutside)
											garageDoorPos1 = posOutside;
									}
								}

								if (pToGarageWeAreIn)
									garageCenter = CVector(pToGarageWeAreIn->GetGarageCenterX(),
										pToGarageWeAreIn->GetGarageCenterY(), 0.0f);
								else {
									garageDoorPos1.z = 0.0f;
									if (stairsZone == nil)
										garageCenter =
											CVector(EntityPos(pTargetEntity).x, EntityPos(pTargetEntity).y, 0.0f);
								}
								if (whichDoor == 1)
									garageCenterToDoor = garageDoorPos1 - garageCenter;
								else
									garageCenterToDoor = garageDoorPos2 - garageCenter;
								targetPos = EntityPos(pTargetEntity);
								ground =
									CWorld::FindGroundZFor3DCoord(targetPos.x, targetPos.y, targetPos.z, &foundGround);
								if (!foundGround)
									ground = targetPos.z - 0.2f;
								garageCenterToDoor.z = 0.0f;
								garageCenterToDoor.Normalise();
								if (whichDoor == 1) {
									if (pToGarageWeAreIn == nil && stairsZone) {
										float zoneDim = Max(
											stairsZone->maxx - stairsZone->minx, stairsZone->maxy - stairsZone->miny);
										distGarageCam = zoneDim * 0.7f + 3.75f;
										garageCamPos = garageCenter + distGarageCam * garageCenterToDoor;
									} else
										garageCamPos = garageDoorPos1 + distGarageCam * garageCenterToDoor;
								} else
									garageCamPos = garageDoorPos2 + distGarageCam * garageCenterToDoor;
								garageCamPos.z = ground + 3.1f;

								if (pToGarageWeAreIn && pToGarageWeAreIn->m_eGarageType == GARAGE_RESPRAY) {
									// go outside, in front of the wall nearest to the target
									float ground2;
									bool foundGround2;
									CVector corners[4];
									corners[0] = CVector(pToGarageWeAreIn->m_fInfX, pToGarageWeAreIn->m_fInfY, 0.0f);
									corners[1] = CVector(pToGarageWeAreIn->m_fInfX, pToGarageWeAreIn->m_fSupY, 0.0f);
									corners[2] = CVector(pToGarageWeAreIn->m_fSupX, pToGarageWeAreIn->m_fInfY, 0.0f);
									corners[3] = CVector(pToGarageWeAreIn->m_fSupX, pToGarageWeAreIn->m_fSupY, 0.0f);
									CVector walls[4];
									walls[0] = corners[0] +
										CVector(
											(pToGarageWeAreIn->m_fSupX - pToGarageWeAreIn->m_fInfX) * 0.5f, 0.0f, 0.0f);
									walls[1] = corners[0] +
										CVector(
											0.0f, (pToGarageWeAreIn->m_fSupY - pToGarageWeAreIn->m_fInfY) * 0.5f, 0.0f);
									walls[2] = corners[0] +
										CVector((pToGarageWeAreIn->m_fSupX - pToGarageWeAreIn->m_fInfX) * 0.5f,
											pToGarageWeAreIn->m_fSupY - pToGarageWeAreIn->m_fInfY, 0.0f);
									walls[3] = corners[0] +
										CVector(pToGarageWeAreIn->m_fSupX - pToGarageWeAreIn->m_fInfX,
											(pToGarageWeAreIn->m_fSupY - pToGarageWeAreIn->m_fInfY) * 0.5f, 0.0f);
									CVector centre((pToGarageWeAreIn->m_fInfX + pToGarageWeAreIn->m_fSupX) * 0.5f,
										(pToGarageWeAreIn->m_fInfY + pToGarageWeAreIn->m_fSupY) * 0.5f, 0.0f);
									int32 nearestCorner = 0, nearestWall = 0;
									for (int32 i = 1; i < 4; i++) {
										if ((corners[nearestCorner] - targetPos).MagnitudeSqr() >
											(corners[i] - targetPos).MagnitudeSqr())
											nearestCorner = i;
										if ((walls[nearestWall] - targetPos).MagnitudeSqr() >
											(walls[i] - targetPos).MagnitudeSqr())
											nearestWall = i;
									}
									CVector dir = walls[nearestWall] - centre;
									dir.Normalise();
									garageCamPos = walls[nearestWall] + dir * 8.0f +
										(walls[nearestWall] - corners[nearestCorner]) * 0.7f;
									ground2 = CWorld::FindGroundZFor3DCoord(
										targetPos.x, targetPos.y, targetPos.z, &foundGround2);
									if (!foundGround2)
										ground2 = targetPos.z - 0.2f;
									garageCamPos.z = ground2 +
										TheCamera.m_fNearClipScript *
											Tan(DEGTORAD(TheCamera.Cams[TheCamera.ActiveCam].FOV * 0.5f)) +
										0.3f;
								}
								SetCamPositionForFixedMode(garageCamPos, CVector(0.0f, 0.0f, 0.0f));
								m_bGarageFixedCamPositionSet = true;
							}
						}
						if ((CGarages::CameraShouldBeOutside() || stairs) && m_bGarageFixedCamPositionSet == true &&
							(m_bLookingAtPlayer == true || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE)) {
							if (pToGarageWeAreIn || stairsZone) {
								ReqMode = CCam::MODE_FIXED;
								m_bPlayerIsInGarage = true;
							}
						} else {
							if (m_bPlayerIsInGarage) {
								m_bJustCameOutOfGarage = true;
								m_bPlayerIsInGarage = false;
							}
							ReqMode = CCam::MODE_CAM_ON_A_STRING;
						}
					} else {
						if (m_bPlayerIsInGarage) {
							m_bJustCameOutOfGarage = true;
							m_bPlayerIsInGarage = false;
						}
						m_bGarageFixedCamPositionSet = false;
						ReqMode = CCam::MODE_CAM_ON_A_STRING;
					}
				} else if (vehType == VEHICLE_TYPE_BOAT)
					ReqMode = CCam::MODE_BEHINDBOAT;

				eVehicleAppearance vehApp = (eVehicleAppearance)((CVehicle *)pTargetEntity)->GetVehicleAppearance();
				int32 vehArrPos = 0;
				TheCamera.GetArrPosForVehicleType(vehApp, vehArrPos);

				// Car zoom value
				if (CarZoomIndicator == CAM_ZOOM_1STPRS && !m_bPlayerIsInGarage) {
					CarZoomValue = 0.0f;
					ReqMode = CCam::MODE_1STPERSON;
				} else if (CarZoomIndicator == CAM_ZOOM_1)
					CarZoomValue = ZOOM_ONE_DISTANCE[vehArrPos];
				else if (CarZoomIndicator == CAM_ZOOM_2)
					CarZoomValue = ZOOM_TWO_DISTANCE[vehArrPos];
				else if (CarZoomIndicator == CAM_ZOOM_3)
					CarZoomValue = ZOOM_THREE_DISTANCE[vehArrPos];
				if (CarZoomIndicator == CAM_ZOOM_TOPDOWN && !m_bPlayerIsInGarage) {
					CarZoomValue = 1.0f;
					ReqMode = CCam::MODE_TOPDOWN;
				}

				// Check if we have to go into first person
				if (vehType == VEHICLE_TYPE_CAR && !m_bPlayerIsInGarage) {
					float vehHeight = pTargetEntity->GetColModel()->boundingBox.max.z -
						pTargetEntity->GetColModel()->boundingBox.min.z;
					if (CCullZones::Cam1stPersonForPlayer() && vehHeight >= 3.026f &&
						pToGarageWeAreInForHackAvoidFirstPerson == nil) {
						ReqMode = CCam::MODE_1STPERSON;
						m_bInATunnelAndABigVehicle = true;
					}
				}
				if (ReqMode == CCam::MODE_TOPDOWN &&
					(CCullZones::Cam1stPersonForPlayer() || CCullZones::CamNoRain() || CCullZones::PlayerNoRain()))
					ReqMode = CCam::MODE_1STPERSON;

				// Smooth zoom value - ugly code
				if (m_bUseScriptZoomValueCar == true) {
					if (CarZoomValueSmooth < m_fCarZoomValueScript) {
						CarZoomValueSmooth =
							MinF(CarZoomValueSmooth + CTimer::GetTimeStep() * 0.12f, m_fCarZoomValueScript);
					} else {
						CarZoomValueSmooth =
							Max(m_fCarZoomValueScript, CarZoomValueSmooth - CTimer::GetTimeStep() * 0.12f);
					}
				} else if (m_bFailedCullZoneTestPreviously) {
					float CarZoomedInVal = -0.65f;
					CloseInCarHeightTarget = 0.65f;
					if (CarZoomValueSmooth < CarZoomedInVal) {
						CarZoomValueSmooth = Min(CarZoomedInVal, CarZoomValueSmooth + CTimer::GetTimeStep() * 0.12f);
					} else {
						CarZoomValueSmooth = Max(CarZoomedInVal, CarZoomValueSmooth - CTimer::GetTimeStep() * 0.12f);
					}
				} else if (!m_bUseScriptZoomValueCar) {
					if (CarZoomValueSmooth < CarZoomValue) {
						CarZoomValueSmooth = Min(CarZoomValue, CarZoomValueSmooth + CTimer::GetTimeStep() * 0.12f);
					} else {
						CarZoomValueSmooth = Max(CarZoomValue, CarZoomValueSmooth - CTimer::GetTimeStep() * 0.12f);
					}
					if (CarZoomIndicator == CAM_ZOOM_3 && CarZoomValue == 0.0f)
						CarZoomValueSmooth = CarZoomValue;
				}

				WellBufferMe(CloseInCarHeightTarget, &Cams[ActiveCam].m_fCloseInCarHeightOffset,
					&Cams[ActiveCam].m_fCloseInCarHeightOffsetSpeed, 0.1f, 0.25f, false);

				// Fallen into water
				if (Cams[ActiveCam].IsTargetInWater(Cams[ActiveCam].Source) && !boatTarget &&
					!Cams[ActiveCam].CamTargetEntity->IsPed() && ModelIndexOf(pTargetEntity) != (uint32)MI_SKIMMER &&
					ModelIndexOf(pTargetEntity) != (uint32)MI_SEASPAR)
					ReqMode = CCam::MODE_PLAYER_FALLEN_WATER;
			}
		}
		// Ped target
		else if (pTargetEntity->IsPed()) {
			// Change user selected mode
			if (CPad::GetPad(0)->CycleCameraModeUpJustDown() &&
				(m_bLookingAtPlayer == true || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) && !m_WideScreenOn &&
				!m_bFailedCullZoneTestPreviously && !m_bFirstPersonBeingUsed && !m_bPedZoomSwitchFrozen &&
				CGame::currArea == 0)
				PedZoomIndicator--;
			if (CPad::GetPad(0)->CycleCameraModeDownJustDown() &&
				(m_bLookingAtPlayer == true || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) && !m_WideScreenOn &&
				!m_bFailedCullZoneTestPreviously && !m_bFirstPersonBeingUsed)
				PedZoomIndicator++;
			// disabled top down and obbe's cam here
			if (PedZoomIndicator > CAM_ZOOM_3)
				PedZoomIndicator = CAM_ZOOM_1;
			else if (PedZoomIndicator < CAM_ZOOM_1)
				PedZoomIndicator = CAM_ZOOM_3;

			ReqMode = CCam::MODE_FOLLOWPED;

			// Zoom value
			if (PedZoomIndicator == CAM_ZOOM_1)
				m_fPedZoomValue = 0.0f;
			else if (PedZoomIndicator == CAM_ZOOM_2)
				m_fPedZoomValue = 2.5f;
			else if (PedZoomIndicator == CAM_ZOOM_3)
				m_fPedZoomValue = 3.5f;
			if (FindPlayerPed()->GetPedState() == PED_ENTER_CAR && FindPlayerPed()->m_pSeekTarget &&
				FindPlayerPed()->m_pSeekTarget->GetModelIndex() == MI_RHINO)
				m_fPedZoomValue = 3.5f;

			// Smooth zoom value - ugly code
			if (m_bUseScriptZoomValuePed == true) {
				if (m_fPedZoomValueSmooth < m_fPedZoomValueScript) {
					m_fPedZoomValueSmooth =
						Min(m_fPedZoomValueScript, m_fPedZoomValueSmooth + CTimer::GetTimeStep() * 0.12f);
				} else {
					m_fPedZoomValueSmooth =
						Max(m_fPedZoomValueScript, m_fPedZoomValueSmooth - CTimer::GetTimeStep() * 0.12f);
				}
			} else if (m_bFailedCullZoneTestPreviously) {
				m_fPedZoomValue = 0.5f;
				CloseInPedHeightTarget = 0.7f;
				if (m_fPedZoomValueSmooth < m_fPedZoomValue) {
					m_fPedZoomValueSmooth = Min(m_fPedZoomValue, m_fPedZoomValueSmooth + CTimer::GetTimeStep() * 0.12f);
				} else {
					m_fPedZoomValueSmooth = Max(m_fPedZoomValue, m_fPedZoomValueSmooth - CTimer::GetTimeStep() * 0.12f);
				}
			} else if (!m_bUseScriptZoomValuePed) {
				if (m_fPedZoomValueSmooth < m_fPedZoomValue) {
					m_fPedZoomValueSmooth = Min(m_fPedZoomValue, m_fPedZoomValueSmooth + CTimer::GetTimeStep() * 0.12f);
				} else {
					m_fPedZoomValueSmooth = Max(m_fPedZoomValue, m_fPedZoomValueSmooth - CTimer::GetTimeStep() * 0.12f);
				}
				if (PedZoomIndicator == CAM_ZOOM_3 && m_fPedZoomValue == 0.0f)
					m_fPedZoomValueSmooth = m_fPedZoomValue;
			}

			WellBufferMe(CloseInPedHeightTarget, &Cams[ActiveCam].m_fCloseInPedHeightOffset,
				&Cams[ActiveCam].m_fCloseInPedHeightOffsetSpeed, 0.1f, 0.025f, false);

			// Garage cam
			CAttributeZone *stairsZone = nil;
			if (CCullZones::CamStairsForPlayer()) {
				stairsZone = CCullZones::FindZoneWithStairsAttributeForPlayer();
				stairs = stairsZone != nil;
			}

			if (CGarages::IsPointInAGarageCameraZone(EntityPos(pTargetEntity)) || stairs) {
				if (!m_bGarageFixedCamPositionSet && m_bLookingAtPlayer == true) {
					if (pToGarageWeAreIn || stairs) {
						float ground;
						bool foundGround;

						if (pToGarageWeAreIn) {
							targetPos = EntityPos(pTargetEntity);
							if (pToGarageWeAreIn->m_pDoor1) {
								garageDoorPos1.x = pToGarageWeAreIn->m_fDoor1X;
								garageDoorPos1.y = pToGarageWeAreIn->m_fDoor1Y;
								garageDoorPos1.z = 0.0f;
								targetPos.z = 0.0f;
								distToDoor = (targetPos - garageDoorPos1).Magnitude2D();
								whichDoor = 1;
							} else if (pToGarageWeAreIn->m_pDoor2) {
								if (whichDoor == 1) {
									garageDoorPos2.x = pToGarageWeAreIn->m_fDoor2X;
									garageDoorPos2.y = pToGarageWeAreIn->m_fDoor2Y;
									garageDoorPos2.z = 0.0f;
									targetPos.z = 0.0f;
									distToDoor2 = (targetPos - garageDoorPos2).Magnitude2D();
									if (distToDoor2 < distToDoor)
										whichDoor = 2;
								} else
									whichDoor = 2;
							} else {
								garageDoorPos1.x = EntityPos(pTargetEntity).x;
								garageDoorPos1.y = EntityPos(pTargetEntity).y;
								garageDoorPos2.z = 0.0f;
								whichDoor = 1;
							}
						} else {
							garageDoorPos1 = Cams[ActiveCam].Source;
							whichDoor = 1;
							if (stairsZone) { //! @bug probably: always true
								garageCenter = CVector((stairsZone->minx + stairsZone->maxx) / 2,
									(stairsZone->miny + stairsZone->maxy) / 2, 0.0f);
								if ((garageCenter - garageDoorPos1).Magnitude2D() > 15.0f) {
									bool bClearViewOutside = true;
									CVector dirOutside = EntityPos(TheCamera.pTargetEntity) - garageCenter;
									dirOutside.z = 0.0f;
									dirOutside.Normalise();
									float zoneDim =
										Max(stairsZone->maxx - stairsZone->minx, stairsZone->maxy - stairsZone->miny);
									zoneDim *= 2.0f;
									CVector posOutside = EntityPos(TheCamera.pTargetEntity) + zoneDim * dirOutside;
									if (!CWorld::GetIsLineOfSightClear(EntityPos(TheCamera.pTargetEntity), posOutside,
											true, false, false, false, false, false, true)) {
										posOutside = EntityPos(TheCamera.pTargetEntity) - zoneDim * dirOutside;
										if (!CWorld::GetIsLineOfSightClear(EntityPos(TheCamera.pTargetEntity),
												posOutside, true, false, false, false, false, false, true))
											bClearViewOutside = false;
									}
									if (bClearViewOutside)
										garageDoorPos1 = posOutside;
								}
							}
						}

						if (pToGarageWeAreIn)
							garageCenter = CVector(
								pToGarageWeAreIn->GetGarageCenterX(), pToGarageWeAreIn->GetGarageCenterY(), 0.0f);
						else {
							garageDoorPos1.z = 0.0f;
							if (stairsZone == nil)
								garageCenter = CVector(EntityPos(pTargetEntity).x, EntityPos(pTargetEntity).y, 0.0f);
						}
						if (whichDoor == 1)
							garageCenterToDoor = garageDoorPos1 - garageCenter;
						else
							garageCenterToDoor = garageDoorPos2 - garageCenter;
						targetPos = EntityPos(pTargetEntity);
						ground = CWorld::FindGroundZFor3DCoord(targetPos.x, targetPos.y, targetPos.z, &foundGround);
						if (!foundGround)
							ground = targetPos.z - 0.2f;
						garageCenterToDoor.z = 0.0f;
						if (whichDoor == 1) {
							if (pToGarageWeAreIn == nil && stairs) {
								garageCenterToDoor.Normalise();
								if (stairsZone) {
									float zoneDim =
										Max(stairsZone->maxx - stairsZone->minx, stairsZone->maxy - stairsZone->miny);
									distGarageCam = zoneDim * 0.7f + 3.75f;
									garageCamPos = garageCenter + distGarageCam * garageCenterToDoor;
								} else { // how can this be true?
									distGarageCam = 3.75f;
									garageCamPos = garageDoorPos1 + distGarageCam * garageCenterToDoor;
								}
							} else {
								garageCenterToDoor.Normalise();
								garageCamPos = garageDoorPos1 + distGarageCam * garageCenterToDoor;
							}
						} else {
							garageCenterToDoor.Normalise();
							garageCamPos = garageDoorPos2 + distGarageCam * garageCenterToDoor;
						}
						if (PedZoomIndicator == CAM_ZOOM_TOPDOWN && !stairs) {
							garageCamPos = garageCenter;
							garageCamPos.z += FindPlayerPed()->GetPosition().z + 2.1f;
							if (pToGarageWeAreIn && garageCamPos.z > pToGarageWeAreIn->m_fSupX) // What?
								garageCamPos.z = pToGarageWeAreIn->m_fSupX;
						} else
							garageCamPos.z = ground + 3.1f;
						SetCamPositionForFixedMode(garageCamPos, CVector(0.0f, 0.0f, 0.0f));
						m_bGarageFixedCamPositionSet = true;
					}
				}
				if ((CGarages::CameraShouldBeOutside() || stairs) && m_bLookingAtPlayer == true &&
					m_bGarageFixedCamPositionSet == true) {
					if (pToGarageWeAreIn || stairs) {
						ReqMode = CCam::MODE_FIXED;
						m_bPlayerIsInGarage = true;
					}
				} else {
					if (m_bPlayerIsInGarage) {
						m_bJustCameOutOfGarage = true;
						m_bPlayerIsInGarage = false;
					}
					ReqMode = CCam::MODE_FOLLOWPED;
				}
			} else {
				if (m_bPlayerIsInGarage) {
					m_bJustCameOutOfGarage = true;
					m_bPlayerIsInGarage = false;
				}
				m_bGarageFixedCamPositionSet = false;
			}

			// Lighthouse
			bool atLighthouse = false;
			if (!m_bFirstPersonBeingUsed &&
				(EntityPos(pTargetEntity) - CVector(474.3f, -1717.6f, 0.0f)).Magnitude2D() < 6.0f)
				if ((EntityPos(pTargetEntity) - CVector(474.3f, -1717.6f, 0.0f)).Magnitude2D() < 3.8f ||
					EntityPos(pTargetEntity).z > 50.0f)
					atLighthouse = true;
			if (atLighthouse)
				ReqMode = CCam::MODE_LIGHTHOUSE;

			// Fallen into water
			if (Cams[ActiveCam].IsTargetInWater(Cams[ActiveCam].Source) &&
				Cams[ActiveCam].CamTargetEntity->IsPed() == true)
				ReqMode = CCam::MODE_PLAYER_FALLEN_WATER;

			// Set top down
			if (PedZoomIndicator == CAM_ZOOM_TOPDOWN && !CCullZones::Cam1stPersonForPlayer() &&
				!CCullZones::CamNoRain() && !CCullZones::PlayerNoRain() && !m_bFirstPersonBeingUsed &&
				!m_bPlayerIsInGarage)
				ReqMode = CCam::MODE_TOP_DOWN_PED;

			// Weapon mode
			if (m_PlayerMode.Mode != CCam::MODE_NONE)
				ReqMode = m_PlayerMode.Mode;
			if (PlayerWeaponMode.Mode != CCam::MODE_NONE && !stairs) {
				if (PlayerWeaponMode.Mode == CCam::MODE_SNIPER || PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER ||
					PlayerWeaponMode.Mode == CCam::MODE_M16_1STPERSON ||
					PlayerWeaponMode.Mode == CCam::MODE_HELICANNON_1STPERSON ||
					PlayerWeaponMode.Mode == CCam::MODE_SNIPER || PlayerWeaponMode.Mode == CCam::MODE_CAMERA ||
					Cams[ActiveCam].GetWeaponFirstPersonOn()) {
					// First person weapon mode
					if (PLAYER->GetPedState() == PED_SEEK_CAR) {
						if (ReqMode == CCam::MODE_TOP_DOWN_PED || Cams[ActiveCam].GetWeaponFirstPersonOn())
							ReqMode = PlayerWeaponMode.Mode;
						else
							ReqMode = CCam::MODE_FOLLOWPED;
					} else
						ReqMode = PlayerWeaponMode.Mode;
				} else if (ReqMode != CCam::MODE_TOP_DOWN_PED) {
					// Syphon mode
					float deadPedDist = 4.0f;
					static float alivePedDist = 2.0f; // original name lost
					float pedDist;
					float playerTargetDist;
					bool targetDead = false;
					float fixedModeDist;
					float camAngle;
					CVector playerPos = EntityPos(pTargetEntity);
					CVector playerToTarget = m_cvecAimingTargetCoors - playerPos;
					CVector playerToCam = Cams[ActiveCam].Source - playerPos;

					if (PedZoomIndicator == CAM_ZOOM_1)
						deadPedDist = 2.25f;
					if (FindPlayerPed()->m_pPointGunAt) {
						CPed *target = (CPed *)FindPlayerPed()->m_pPointGunAt;
						pedDist = alivePedDist;
						//! @bug this need not be a ped!
						if (target && (target->GetPedState() == PED_DEAD || target->GetPedState() == PED_DIE)) {
							targetDead = true;
							pedDist = deadPedDist;
						} else
							pedDist = alivePedDist;
						playerTargetDist = playerToTarget.Magnitude2D();
						camAngle = CGeneral::GetATanOfXY(playerToCam.x, playerToCam.y);
						float targetAngle = CGeneral::GetATanOfXY(playerToTarget.x, playerToTarget.y);
						ReqMode = PlayerWeaponMode.Mode;

						// Check whether to go to special fixed mode
						static bool PlaceForFixedWhenSniperFound = false;
						fixedModeDist = 0.0f;
						if ((ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT || ReqMode == CCam::MODE_SYPHON) &&
							(TheCamera.m_uiTransitionState == 0 ||
								Cams[ActiveCam].Mode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON) &&
							playerTargetDist < pedDist && targetDead) {
							if (ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT)
								fixedModeDist = 5.0f;
							else
								fixedModeDist = 5.6f;
							ReqMode = CCam::MODE_SPECIAL_FIXED_FOR_SYPHON;
						}
						if (ReqMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON) {
							if (!PlaceForFixedWhenSniperFound) {
								// Find position
								CEntity *entity = nil;
								CVector fixedPos = EntityPos(pTargetEntity);
								CColPoint colPoint;
								fixedPos.x += Cos(camAngle) * fixedModeDist;
								fixedPos.y += Sin(camAngle) * fixedModeDist;
								fixedPos.z += 1.15f;
								if (CWorld::ProcessLineOfSight(EntityPos(pTargetEntity), fixedPos, colPoint, entity,
										true, false, false, true, false, true, true, false, false))
									SetCamPositionForFixedMode(colPoint.point, CVector(0.0f, 0.0f, 0.0f));
								else
									SetCamPositionForFixedMode(fixedPos, CVector(0.0f, 0.0f, 0.0f));
								PlaceForFixedWhenSniperFound = true;
							}
						} else
							PlaceForFixedWhenSniperFound = false;
					}
				}
			}
		}
	}

	if (DebugCamMode)
		ReqMode = DebugCamMode;

	// Process arrested player
	static int32 LastPedState;
	static int32 ThePickedArrestMode;
	bool startArrestCam = false;
	static bool beingArrested = false;
	stopArrestCam = false;
	CPed *player = PLAYER;
	if (player->GetPedState() == PED_ARRESTED)
		beingArrested = true;
	else if (beingArrested) {
		stopArrestCam = true;
		beingArrested = false;
	}
	if (LastPedState != PED_ARRESTED && player->GetPedState() == PED_ARRESTED) {
		if (CarZoomIndicator != CAM_ZOOM_1STPRS || !pTargetEntity->IsVehicle())
			startArrestCam = true;
	} else
		startArrestCam = false;
	LastPedState = player->GetPedState();
	if (startArrestCam == true) {
		ReqMode = CCam::MODE_ARRESTCAM_ONE;
		ThePickedArrestMode = CCam::MODE_ARRESTCAM_ONE;
		Cams[ActiveCam].ResetStatics = true;
	} else if (player->GetPedState() == PED_ARRESTED)
		ReqMode = ThePickedArrestMode;

	// Process dead player
	if (PLAYER->GetPedState() == PED_DEAD) {
		if (Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
			ReqMode = CCam::MODE_PED_DEAD_BABY;
		else {
			bool useArrestCam = false;
			CPed *target = (CPed *)pTargetEntity;
			if (target->IsPed()) {
				for (int32 i = 0; i < target->m_numNearPeds; i++) {
					CPed *ped = target->m_nearPeds[i];
					if (ped && ped->GetPedState() == PED_ARREST_PLAYER)
						if ((ped->GetPosition() - target->GetPosition()).Magnitude() < 4.0f) {
							ReqMode = CCam::MODE_ARRESTCAM_ONE;
							useArrestCam = true;
							Cams[ActiveCam].ResetStatics = true;
							break;
						}
				}
			}
			if (!useArrestCam) {
				ReqMode = CCam::MODE_PED_DEAD_BABY;
				Cams[ActiveCam].ResetStatics = true;
			}
		}
	}

	// Restore with a jump cut
	if (m_bRestoreByJumpCut == true) {
		if (ReqMode != CCam::MODE_FOLLOWPED && ReqMode != CCam::MODE_M16_1STPERSON && ReqMode != CCam::MODE_SNIPER &&
			ReqMode != CCam::MODE_ROCKETLAUNCHER && ReqMode != CCam::MODE_CAMERA && ReqMode != CCam::MODE_SYPHON &&
			ReqMode != CCam::MODE_SYPHON_CRIM_IN_FRONT && ReqMode != CCam::MODE_SPECIAL_FIXED_FOR_SYPHON &&
			ReqMode != CCam::MODE_CAM_ON_A_STRING && ReqMode != CCam::MODE_BEHINDCAR && !m_bUseMouse3rdPerson)
			TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();

		ReqMode = m_iModeToGoTo;
		Cams[ActiveCam].Mode = ReqMode;
		TheCamera.m_bJust_Switched = true;
		Cams[ActiveCam].ResetStatics = true;
		Cams[ActiveCam].m_cvecCamFixedModeVector = TheCamera.m_vecFixedModeVector;
		Cams[ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;
		Cams[ActiveCam].m_cvecCamFixedModeSource = TheCamera.m_vecFixedModeSource;
		Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = TheCamera.m_vecFixedModeUpOffSet;
		Cams[ActiveCam].m_bCamLookingAtVector = false;
		if (Cams[(uint32)(ActiveCam + 1) % 2].m_vecLastAboveWaterCamPosition != CVector(0.0f, 0.0f, 0.0f))
			Cams[ActiveCam].m_vecLastAboveWaterCamPosition =
				Cams[(uint32)(ActiveCam + 1) % 2].m_vecLastAboveWaterCamPosition;
		m_bRestoreByJumpCut = false;
		Cams[ActiveCam].ResetStatics = true;
		TheCamera.pTargetEntity->RegisterReference(&TheCamera.pTargetEntity);
		Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
		CarZoomValueSmooth = CarZoomValue;
		m_fPedZoomValueSmooth = m_fPedZoomValue;
		m_uiTransitionState = 0;
		m_vecDoingSpecialInterPolation = false;
	}

	if (CMenuManager::m_DisableGfxDetailOption) // gbModelViewer in reVC
		ReqMode = CCam::MODE_MODELVIEW;

	// Turn on Obbe's cam
	bool canUseObbeCam = true;
	if (pTargetEntity) {
		if (!pTargetEntity->IsVehicle()) {
			if (PedZoomIndicator == CAM_ZOOM_CINEMATIC)
				m_bObbeCinematicPedCamOn = true;
		} else {
			if (CarZoomIndicator == CAM_ZOOM_CINEMATIC)
				m_bObbeCinematicCarCamOn = true;
		}
	}
	if (m_bTargetJustBeenOnTrain == true || ReqMode == CCam::MODE_PED_DEAD_BABY ||
		ReqMode == CCam::MODE_PLAYER_FALLEN_WATER || ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT ||
		ReqMode == CCam::MODE_SYPHON || ReqMode == CCam::MODE_SNIPER ||
		ReqMode == CCam::MODE_SPECIAL_FIXED_FOR_SYPHON || ReqMode == CCam::MODE_ROCKETLAUNCHER ||
		ReqMode == CCam::MODE_PLAYER_FALLEN_WATER || ReqMode == CCam::MODE_ARRESTCAM_ONE ||
		ReqMode == CCam::MODE_ARRESTCAM_TWO || ReqMode == CCam::MODE_M16_1STPERSON || ReqMode == CCam::MODE_FIGHT_CAM ||
		ReqMode == CCam::MODE_SNIPER_RUNABOUT || ReqMode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
		ReqMode == CCam::MODE_M16_1STPERSON_RUNABOUT || ReqMode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
		ReqMode == CCam::MODE_1STPERSON_RUNABOUT || ReqMode == CCam::MODE_HELICANNON_1STPERSON ||
		ReqMode == CCam::MODE_CAMERA || WhoIsInControlOfTheCamera == CAMCONTROL_SCRIPT || m_bJustCameOutOfGarage ||
		m_bPlayerIsInGarage)
		canUseObbeCam = false;

	if (m_bObbeCinematicPedCamOn && canUseObbeCam == true)
		ProcessObbeCinemaCameraPed();
	else if (m_bObbeCinematicCarCamOn && canUseObbeCam == true) {
		if (pTargetEntity->IsVehicle() &&
			(((CVehicle *)pTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
				((CVehicle *)pTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT))
			ProcessObbeCinemaCameraHeli();
		else
			ProcessObbeCinemaCameraCar();
	} else {
		if (m_bPlayerIsInGarage)
			switchByJumpCut = m_bObbeCinematicCarCamOn != false;
		canUseObbeCam = false;
		DontProcessObbeCinemaCamera();
	}

	// Start the transition or do a jump cut
	if (m_bLookingAtPlayer == true) {
		// Going into top down modes normally needs a jump cut (but see below)
		if (ReqMode == CCam::MODE_TOPDOWN || ReqMode == CCam::MODE_1STPERSON || ReqMode == CCam::MODE_TOP_DOWN_PED)
			switchByJumpCut = true;
		// Going from top down to vehicle
		else if (ReqMode == CCam::MODE_CAM_ON_A_STRING || ReqMode == CCam::MODE_BEHINDBOAT) {
			switch (Cams[ActiveCam].Mode)
			case CCam::MODE_TOPDOWN:
			case CCam::MODE_1STPERSON:
			case CCam::MODE_TOP_DOWN_PED: switchByJumpCut = true;
		} else if (ReqMode == CCam::MODE_FIXED) {
			if (Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN)
				switchByJumpCut = true;
		}

		// Going into Syphon mode
		if ((ReqMode == CCam::MODE_SYPHON || ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT) && pTargetEntity &&
			pTargetEntity->IsPed()) {
			if (ReqMode == CCam::MODE_SYPHON && Cams[ActiveCam].Mode == CCam::MODE_FOLLOWPED) {
				CPed *ped = (CPed *)pTargetEntity;
				float heading = 0.0f;
				if (ped->m_pPointGunAt) {
					CVector dir = ped->m_pPointGunAt->GetPosition() - ped->GetPosition();
					heading = Atan2(-dir.x, dir.y) - HALFPI;
				} else
					heading = Atan2(-ped->GetForward().x, ped->GetForward().y) - HALFPI;
				if (Cams[ActiveCam].Beta + PI < heading)
					heading -= TWOPI;
				else if (heading < Cams[ActiveCam].Beta - PI)
					heading += TWOPI;
				if (Abs(heading - Cams[ActiveCam].Beta) > DEGTORAD(fSyphonAngleForJumpCut))
					switchByJumpCut = true;
			} else
				switchByJumpCut = true;
		}

		// Top down modes can interpolate between each other
		if (ReqMode == CCam::MODE_TOPDOWN) {
			if (Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED || Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
				switchByJumpCut = false;
		} else if (ReqMode == CCam::MODE_TOP_DOWN_PED) {
			if (Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN || Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY)
				switchByJumpCut = false;
		}

		if ((ReqMode == CCam::MODE_1STPERSON || ReqMode == CCam::MODE_SNIPER || ReqMode == CCam::MODE_M16_1STPERSON ||
				ReqMode == CCam::MODE_ROCKETLAUNCHER || ReqMode == CCam::MODE_SNIPER_RUNABOUT ||
				ReqMode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT || ReqMode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
				ReqMode == CCam::MODE_FIGHT_CAM_RUNABOUT || ReqMode == CCam::MODE_1STPERSON_RUNABOUT ||
				ReqMode == CCam::MODE_HELICANNON_1STPERSON || ReqMode == CCam::MODE_ARRESTCAM_ONE ||
				ReqMode == CCam::MODE_ARRESTCAM_TWO || ReqMode == CCam::MODE_CAMERA) &&
			pTargetEntity->IsPed()) {
			// Going into any 1st person mode is a jump cut
			switchByJumpCut = true;
		} else if (ReqMode == CCam::MODE_FIXED && m_bPlayerIsInGarage == true) {
			// Going from 1st peron mode into garage
			if (Cams[ActiveCam].Mode == CCam::MODE_SNIPER || Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
				Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER || Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
				Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED || stairs ||
				Cams[ActiveCam].Mode == CCam::MODE_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT || Cams[ActiveCam].Mode == CCam::MODE_CAMERA) {
				if (pTargetEntity && pTargetEntity->IsVehicle())
					switchByJumpCut = true;
			}
		} else if (ReqMode == CCam::MODE_FOLLOWPED) {
			bool syphonJumpCut = false;
			if (Cams[ActiveCam].Mode == CCam::MODE_SYPHON || Cams[ActiveCam].Mode == CCam::MODE_SYPHON_CRIM_IN_FRONT)
				if (!((CPed *)pTargetEntity)->CanWeRunAndFireWithWeapon())
					syphonJumpCut = true;
			if (Cams[ActiveCam].Mode == CCam::MODE_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_SNIPER ||
				Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
				Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY || Cams[ActiveCam].Mode == CCam::MODE_ARRESTCAM_ONE ||
				Cams[ActiveCam].Mode == CCam::MODE_ARRESTCAM_TWO || Cams[ActiveCam].Mode == CCam::MODE_PILLOWS_PAPS ||
				Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT ||
				Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_TOPDOWN ||
				Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED || Cams[ActiveCam].Mode == CCam::MODE_CAMERA ||
				syphonJumpCut || stopArrestCam) {
				if (!m_bJustCameOutOfGarage) {
					if (Cams[ActiveCam].Mode == CCam::MODE_SNIPER ||
						Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER ||
						Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON ||
						Cams[ActiveCam].Mode == CCam::MODE_1STPERSON ||
						Cams[ActiveCam].Mode == CCam::MODE_SNIPER_RUNABOUT ||
						Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT ||
						Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON_RUNABOUT ||
						Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM_RUNABOUT ||
						Cams[ActiveCam].Mode == CCam::MODE_1STPERSON_RUNABOUT ||
						Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
						Cams[ActiveCam].Mode == CCam::MODE_CAMERA) {
						float angle = CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y) - HALFPI;
						((CPed *)TheCamera.pTargetEntity)->m_fRotationCur = angle;
						((CPed *)TheCamera.pTargetEntity)->m_fRotationDest = angle;
					}
					switchByJumpCut = true;
					TheCamera.m_bUseTransitionBeta = true;
					if (Cams[ActiveCam].Mode == CCam::MODE_TOP_DOWN_PED) {
						CVector front = TheCamera.Cams[ActiveCam].Source - FindPlayerPed()->GetPosition();
						front.z = 0.0f;
						front.Normalise();
						// someone used = instead of == in the above check by accident
						front.x = 0.001f;
						front.y = 1.0f;
						TheCamera.Cams[ActiveCam].m_fTransitionBeta = CGeneral::GetATanOfXY(front.x, front.y);
					} else
						TheCamera.Cams[ActiveCam].m_fTransitionBeta =
							CGeneral::GetATanOfXY(Cams[ActiveCam].Front.x, Cams[ActiveCam].Front.y) + PI;
				}
			}
			if (m_bCameraJustRestored)
				switchByJumpCut = true;
		} else if (ReqMode == CCam::MODE_FIGHT_CAM) {
			if (Cams[ActiveCam].Mode == CCam::MODE_1STPERSON)
				switchByJumpCut = true;
		} else if (ReqMode == CCam::MODE_LIGHTHOUSE)
			switchByJumpCut = true;
		else if (ReqMode == CCam::MODE_ARRESTCAM_ONE || ReqMode == CCam::MODE_ARRESTCAM_TWO)
			switchByJumpCut = true;
		else if (ReqMode == CCam::MODE_PED_DEAD_BABY)
			switchByJumpCut = true;
		else if (TheCamera.Cams[ActiveCam].Mode == CCam::MODE_PED_DEAD_BABY && ReqMode != CCam::MODE_PED_DEAD_BABY)
			switchByJumpCut = true;

		if (ReqMode != TheCamera.Cams[ActiveCam].Mode && TheCamera.Cams[ActiveCam].CamTargetEntity == nil)
			switchByJumpCut = true;

		if (m_bPlayerIsInGarage && TheCamera.pToGarageWeAreIn) {
			if (TheCamera.pToGarageWeAreIn->m_eGarageType == GARAGE_BOMBSHOP1 ||
				TheCamera.pToGarageWeAreIn->m_eGarageType == GARAGE_BOMBSHOP2 ||
				TheCamera.pToGarageWeAreIn->m_eGarageType == GARAGE_BOMBSHOP3) {
				if (pTargetEntity->IsVehicle() && pTargetEntity->GetModelIndex() == MI_MRWHOOP &&
					ReqMode != Cams[ActiveCam].Mode)
					switchByJumpCut = true;
			}
		}

		if ((m_uiTransitionState == 0 || switchByJumpCut == true) && ReqMode != Cams[ActiveCam].Mode) {
			if (switchByJumpCut == true) {
				if (!m_bPlayerIsInGarage || m_bJustCameOutOfGarage) {
					if (ReqMode != CCam::MODE_FOLLOWPED && ReqMode != CCam::MODE_M16_1STPERSON &&
						ReqMode != CCam::MODE_SNIPER && ReqMode != CCam::MODE_ROCKETLAUNCHER &&
						ReqMode != CCam::MODE_CAMERA && ReqMode != CCam::MODE_SYPHON &&
						ReqMode != CCam::MODE_1STPERSON && ReqMode != CCam::MODE_SYPHON_CRIM_IN_FRONT &&
						ReqMode != CCam::MODE_SPECIAL_FIXED_FOR_SYPHON && !m_bUseMouse3rdPerson)
						TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
				}
				Cams[ActiveCam].Mode = ReqMode;
				TheCamera.m_bJust_Switched = true;
				Cams[ActiveCam].m_cvecCamFixedModeVector = TheCamera.m_vecFixedModeVector;
				Cams[ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;
				Cams[ActiveCam].m_cvecCamFixedModeSource = TheCamera.m_vecFixedModeSource;
				Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = TheCamera.m_vecFixedModeUpOffSet;
				Cams[ActiveCam].m_bCamLookingAtVector = TheCamera.m_bLookingAtVector;
				Cams[ActiveCam].m_vecLastAboveWaterCamPosition =
					Cams[(uint32)(ActiveCam + 1) % 2].m_vecLastAboveWaterCamPosition;
				CarZoomValueSmooth = CarZoomValue;
				m_fPedZoomValueSmooth = m_fPedZoomValue;
				m_uiTransitionState = 0;
				m_vecDoingSpecialInterPolation = false;
				m_bStartInterScript = false;
				Cams[ActiveCam].ResetStatics = true;
				TheCamera.pTargetEntity->RegisterReference(&TheCamera.pTargetEntity);
				Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
			} else if (!m_bWaitForInterpolToFinish) {
				StartTransition(ReqMode);
				TheCamera.pTargetEntity->RegisterReference(&TheCamera.pTargetEntity);
				Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
			}
		} else if (m_uiTransitionState != 0 && ReqMode != Cams[ActiveCam].Mode) {
			bool startTransition = true;
			if (ReqMode == CCam::MODE_FIGHT_CAM || Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM)
				startTransition = false;
			if (ReqMode == CCam::MODE_FOLLOWPED && Cams[ActiveCam].Mode == CCam::MODE_FIGHT_CAM)
				startTransition = false;

			if (!m_bWaitForInterpolToFinish && m_bLookingAtPlayer && m_uiTransitionState != 0) {
				CVector playerDist;
				playerDist.x = FindPlayerPed()->px - px;
				playerDist.y = FindPlayerPed()->py - py;
				playerDist.z = FindPlayerPed()->pz - pz;
				// if player is too far away, keep interpolating and don't transition
				if (pTargetEntity && pTargetEntity->IsPed()) {
					if (playerDist.Magnitude() > 17.5f &&
						(ReqMode == CCam::MODE_SYPHON || ReqMode == CCam::MODE_SYPHON_CRIM_IN_FRONT))
						m_bWaitForInterpolToFinish = true;
				}
			}
			if (m_bWaitForInterpolToFinish == true)
				startTransition = false;

			if (startTransition) {
				StartTransitionWhenNotFinishedInter(ReqMode);
				TheCamera.pTargetEntity->RegisterReference(&TheCamera.pTargetEntity);
				Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
			}
		} else if (ReqMode == CCam::MODE_FIXED &&
			TheCamera.pTargetEntity != TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity && m_bPlayerIsInGarage) {
			if (m_uiTransitionState == 0)
				StartTransition(ReqMode);
			else
				StartTransitionWhenNotFinishedInter(ReqMode);
			TheCamera.pTargetEntity->RegisterReference(&TheCamera.pTargetEntity);
			Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
		}
	} else {
		// not following player
		bool jumpCutTo1stPrs = false;
		bool useWeaponMode = false;
		if (m_bEnable1rstPersonCamCntrlsScript == true || m_bAllow1rstPersonWeaponsCamera == true) {
			if (ReqMode == CCam::MODE_1STPERSON) {
				if (Cams[ActiveCam].Mode != CCam::MODE_1STPERSON)
					jumpCutTo1stPrs = true;
			} else if ((PlayerWeaponMode.Mode == CCam::MODE_SNIPER || PlayerWeaponMode.Mode == CCam::MODE_1STPERSON ||
						   PlayerWeaponMode.Mode == CCam::MODE_ROCKETLAUNCHER) &&
				CPad::GetPad(0)->GetTarget() && m_bAllow1rstPersonWeaponsCamera) {
				jumpCutTo1stPrs = true;
				useWeaponMode = true;
			} else if (Cams[ActiveCam].Mode != m_iModeToGoTo) {
				m_bStartInterScript = true;
				m_iTypeOfSwitch = JUMP_CUT;
				CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_CAMERA);
			}
		}

		if (m_uiTransitionState == 0 && m_bStartInterScript == true && m_iTypeOfSwitch == INTERPOLATION) {
			ReqMode = m_iModeToGoTo;
			StartTransition(ReqMode);
			TheCamera.pTargetEntity->RegisterReference(&TheCamera.pTargetEntity);
			Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
		} else if (m_uiTransitionState != 0 && m_bStartInterScript == true && m_iTypeOfSwitch == INTERPOLATION) {
			ReqMode = m_iModeToGoTo;
			StartTransitionWhenNotFinishedInter(ReqMode);
			TheCamera.pTargetEntity->RegisterReference(&TheCamera.pTargetEntity);
			Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
		} else if (m_bStartInterScript == true && m_iTypeOfSwitch == JUMP_CUT || jumpCutTo1stPrs) {
			m_uiTransitionState = 0;
			m_vecDoingSpecialInterPolation = false;
			if (m_bEnable1rstPersonCamCntrlsScript == true && ReqMode == CCam::MODE_1STPERSON)
				Cams[ActiveCam].Mode = ReqMode;
			else if (useWeaponMode)
				Cams[ActiveCam].Mode = PlayerWeaponMode.Mode;
			else
				Cams[ActiveCam].Mode = m_iModeToGoTo;
			TheCamera.m_bJust_Switched = true;
			Cams[ActiveCam].ResetStatics = true;
			Cams[ActiveCam].m_cvecCamFixedModeVector = TheCamera.m_vecFixedModeVector;
			Cams[ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;
			Cams[ActiveCam].m_cvecCamFixedModeSource = TheCamera.m_vecFixedModeSource;
			Cams[ActiveCam].m_cvecCamFixedModeUpOffSet = TheCamera.m_vecFixedModeUpOffSet;
			Cams[ActiveCam].m_bCamLookingAtVector = TheCamera.m_bLookingAtVector;
			Cams[ActiveCam].m_vecLastAboveWaterCamPosition =
				Cams[(uint32)(ActiveCam + 1) % 2].m_vecLastAboveWaterCamPosition;
			TheCamera.m_bJust_Switched = true;
			TheCamera.pTargetEntity->RegisterReference(&TheCamera.pTargetEntity);
			Cams[ActiveCam].CamTargetEntity->RegisterReference(&Cams[ActiveCam].CamTargetEntity);
			CarZoomValueSmooth = CarZoomValue;
			m_fPedZoomValueSmooth = m_fPedZoomValue;
		}
	}

	m_bStartInterScript = false;

	if (Cams[ActiveCam].CamTargetEntity == nil)
		Cams[ActiveCam].CamTargetEntity = TheCamera.pTargetEntity;

	// Ped visibility
	if (Cams[ActiveCam].Mode == CCam::MODE_FLYBY ||
		pTargetEntity->IsPed() &&
			(Cams[ActiveCam].Mode == CCam::MODE_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_SNIPER ||
				Cams[ActiveCam].Mode == CCam::MODE_M16_1STPERSON || Cams[ActiveCam].Mode == CCam::MODE_CAMERA ||
				Cams[ActiveCam].Mode == CCam::MODE_HELICANNON_1STPERSON ||
				Cams[ActiveCam].Mode == CCam::MODE_ROCKETLAUNCHER))
		FindPlayerPed()->bIsVisible = false;
	else
		FindPlayerPed()->bIsVisible = true;

	bool switchedFromObbe = false;
	if (!canUseObbeCam && WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) {
		RestoreWithJumpCut(false);
		switchedFromObbe = true;
		SetCameraDirectlyBehindForFollowPed_CamOnAString();
	}

	if (PrevMode != Cams[ActiveCam].Mode || switchedFromObbe || PrevMode == CCam::MODE_FOLLOWPED ||
		PrevMode == CCam::MODE_CAM_ON_A_STRING)
		if (CPad::GetPad(0)->CycleCameraModeJustDown() &&
			(m_bLookingAtPlayer == true || WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) && !m_WideScreenOn) {
			if (WhoIsInControlOfTheCamera == CAMCONTROL_OBBE) {
				if (bSwitchedToObbeCam == true)
					DMAudio.PlayFrontEndSound(SOUND_HUD, 0);
			} else
				DMAudio.PlayFrontEndSound(SOUND_HUD, 0);
		}
}
