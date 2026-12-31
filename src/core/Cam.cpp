// Cam.cpp: CCam
#include "camera.h"
#include "world.h"
#include "ped.h"
#include "vehicle.h"
#include "timer.h"
#include "general.h"
#include "render.h"
#include "sprite2d.h"
#include "game.h"
#include "hud.h"
#include "modelindices.h"
#include "frontend.h"
#include "mblur.h"
#include "entityext.h"
#include "waterlevel.h"
#include "ZoneCull.h"

#define PLAYER (CWorld::Players[CWorld::PlayerInFocus].m_pPed)
#define DEFAULT_NEAR 0.9f
#define DEFAULT_FOV 70.0f

#ifndef CAMERA_CPP
// Camera.cpp and Cam.cpp were one file (one static initialiser, 299710); Camera.cpp includes this one.
// These are defined in Camera.cpp; here only for a build of this file alone
bool CCamera::m_bUseMouse3rdPerson = false;
#endif

// the five tests need the index as in the original order of the list; the names of the added entries are not known
#ifndef LCS_PC
#define MODEL_INDEX_FROM_14C(i) gpModelIndices->unk_14C[i] // behind the end of the array: 0x1A2 and 0x1A8
#else
#define MODEL_INDEX_FROM_14C(i) ((const uint16 *)gpModelIndices)[0x14C / 2 + (i)]
#endif
#define IsLampPost(id) \
	((id) == gpModelIndices->MI_SINGLESTREETLIGHTS1 || (id) == gpModelIndices->MI_SINGLESTREETLIGHTS2 || \
		(id) == gpModelIndices->MI_SINGLESTREETLIGHTS3 || (id) == gpModelIndices->unk_134[0] || \
		(id) == MODEL_INDEX_FROM_14C(43) || (id) == gpModelIndices->unk_18[0] || (id) == gpModelIndices->unk_18[1] || \
		(id) == MODEL_INDEX_FROM_14C(46) || (id) == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI || \
		(id) == gpModelIndices->MI_TRAFFICLIGHTS_TWOVERTICAL)

float BOAT_1STPERSON_LR_OFFSETZ = 0.2f;
float BOAT_1STPERSON_L_OFFSETX = 0.7f;
float BOAT_1STPERSON_R_OFFSETX = 0.3f;
float fBike1stPersonOffsetZ = 0.15f;
float fDuckingRightOffset = 0.18f;
float fDuckingBackOffset = 0.5f;
float FIGHT_HORIZ_DIST = 3.0f;
float FIGHT_VERT_DIST = 1.0f;
float FIGHT_BETA_ANGLE = 125.0f;
float fWheelCamCarXOffset = 0.33f;
float fWheelCamBikeXOffset = 0.2f;
float DEADCAM_HEIGHT_START = 2.0f;
float DEADCAM_HEIGHT_RATE = 0.04f;
float DEADCAM_WAFT_AMPLITUDE = 2.0f;
float DEADCAM_WAFT_RATE = 600.0f;
float fSpecialHeightTime = 75.0f; // name ours
extern CVector vecWheelCamBoatOffset, vecWheelCamBoatOffsetAlt; // Camera.cpp: one static initialiser for both files
enum {
	ARRESTCAM_OVERSHOULDER = 1,
	ARRESTCAM_ALONGGROUND,
	ARRESTCAM_ALONGGROUND_RIGHT,
	ARRESTCAM_ALONGGROUND_RIGHT_UP,
	ARRESTCAM_ALONGGROUND_LEFT,
	ARRESTCAM_ALONGGROUND_LEFT_UP,
	ARRESTCAM_LAMPPOST
};
// names of the next block ours, except AIMWEAPON_STICK_SENS
float AIMWEAPON_STICK_SENS = 0.007f;
float AIMWEAPON_LOCK_SPEED = 0.1f;
float AIMWEAPON_RIFLE_FOV = 50.0f;
int32 gAimWeaponStarted = 0;
int32 gAimWeaponTimer = 0;
float gAimWeaponHeight = -1001.0f;
int32 gAimWeaponCounter = 0;
float AIMWEAPON_FOV_SPEED = 1.0f;
float AIMWEAPON_MELEE_ALPHA = 3.0f;
float AIMWEAPON_MELEE_BETA = 20.0f;
float AIMWEAPON_MELEE_DAMPING = 0.96f;
float gAimWeaponMeleeZ = 0.0f;
float AIMWEAPON_MELEE_TARGETZ = 0.75f;
float AIMWEAPON_STICK_DAMPING = 0.8f;
float AIMWEAPON_STICK_DAMPING_NOINPUT = 0.5f;
float AIMWEAPON_LOCK_DAMPING_FIGHT = 0.9f; // 3d6c8c
float AIMWEAPON_LOCK_DAMPING_AIM = 0.9f; // 3d6c94
struct AimCamData {
	float distBase, distAlpha, alphaMult, alphaStart, height, alphaMax, alphaMin;
}; // names ours; [0] guns, [1] melee
AimCamData gAimCamData[2] = { { 2.5f, 1.6f, 1.0f, 0.24f, 0.0f, DEGTORAD(45.0f), DEGTORAD(10.0f) },
	{ 2.5f, 0.7f, 1.0f, 0.24f, 0.15f, DEGTORAD(45.0f), DEGTORAD(10.0f) } };
int32 nUsingWhichCamera = 0;
CPed *pStoredCopPed = nil;
float ARRESTCAM_ROTATION_SPEED = 0.1f;
float ARRESTCAM_ROTATION_UP = 0.05f;
float ARRESTCAM_S_ROTATION_UP = 0.1f;
float ARRESTDIST_ALONG_GROUND = 5.0f;
float ARRESTDIST_SIDE_GROUND = 10.0f;
float ARRESTDIST_ABOVE_GROUND = 0.7f;
float ARRESTCAM_LAMPPOST_ROTATEDIST = 10.0f;
float ARRESTCAM_LAMPPOST_TRANSLATE = 0.1f;
float ARRESTCAM_LAMP_BEST_DIST = 17.0f;
float LightHouseTimer = 0.0f; // name ours
float LightHouseTime = 24.0f; // name ours
float ARRESTDIST_BEHIND_COP = 5.0f;
float ARRESTDIST_RIGHTOF_COP = 3.0f;
float ARRESTDIST_MINFROM_PLAYER = 8.0f;
float CamSphereRadiusMult = 1.55f; // name ours

// 277cf8
void
WellBufferMe(float target, float *currentValue, float *currentSpeed, float maxSpeed, float acceleration, bool isAngle)
{
	float delta = target - *currentValue;
	if (isAngle == true)
		delta = CGeneral::LimitRadianAngle(delta);

	float targetSpeed = delta * maxSpeed;
	// Add or subtract absolute depending on sign, genius!
	if (targetSpeed - *currentSpeed > 0.0f)
		*currentSpeed += acceleration * Abs(targetSpeed - *currentSpeed) * CTimer::GetTimeStep();
	else
		*currentSpeed -= acceleration * Abs(targetSpeed - *currentSpeed) * CTimer::GetTimeStep();

	// Clamp speed if we overshot
	if (targetSpeed < 0.0f && *currentSpeed < targetSpeed)
		*currentSpeed = targetSpeed;
	else if (targetSpeed > 0.0f && *currentSpeed > targetSpeed)
		*currentSpeed = targetSpeed;

	*currentValue += *currentSpeed * MinOp(10.0f, CTimer::GetTimeStep());
}

// 277e28
void
MakeAngleLessThan180(float &angle)
{
	angle = CGeneral::LimitRadianAngle(angle);
}

// 277e58
void
CCam::ClipIfPedInFrontOfPlayer()
{
	float FwdAngle, PedAngle, DeltaAngle, fDist, Near;
	CPed *Player;
	bool found = false;
	int ped = 0;

	CVector vToTarget = EntityPos(TheCamera.pTargetEntity) - TheCamera.GetGameCamPosition();
	CGeneral::GetATanOfXY(vToTarget.x, vToTarget.y);
	FwdAngle = CGeneral::GetATanOfXY(TheCamera.GetForward().x, TheCamera.GetForward().y);
	Player = PLAYER;
	while (ped < Player->m_numNearPeds && !found)
		if (Player->m_nearPeds[ped] && Player->m_nearPeds[ped]->GetPedState() != PED_DEAD)
			found = true;
		else
			ped++;
	if (found) {
		CVector vDist = Player->m_nearPeds[ped]->GetPosition() - TheCamera.GetGameCamPosition();
		PedAngle = CGeneral::GetATanOfXY(vDist.x, vDist.y);
		DeltaAngle = CGeneral::LimitRadianAngle(FwdAngle - PedAngle);

		if (Abs(DeltaAngle) < HALFPI) {
			fDist = vDist.Magnitude2D();
			if (fDist < 1.25f) {
				Near = DEFAULT_NEAR - (1.25f - fDist);
				if (Near < 0.05f)
					Near = 0.05f;
				RslCameraSetNearClipPlane(Scene.camera, Near);
			}
		}
	}
}

// 2780d0
bool
CCam::GetBoatLook_L_R_HeightOffset(float &offset)
{
	if (CamTargetEntity == nil)
		return false;

	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CamTargetEntity->GetModelIndex());
	tBoatHandlingData *handling = pmod_HandlingManager->GetBoatPointer(mi->m_handlingId);
	if (handling) {
		offset = handling->fLook_L_R_BehindCamHeight;
		return true;
	}
	return false; // can't happen, we always get a boat pointer back
}

// 278148
void
CCam::GetVectorsReadyForRsl()
{
	CVector right;
	Up = CVector(0.0f, 0.0f, 1.0f);
	Front.Normalise();
	if (Front.x == 0.0f && Front.y == 0.0f) {
		Front.x = 0.0001f;
		Front.y = 0.0001f;
	}
	right = CrossProduct(Front, Up);
	right.Normalise();
	Up = CrossProduct(right, Front);
}

// 278338
bool
CCam::GetWeaponFirstPersonOn()
{
	if (CamTargetEntity && CamTargetEntity->IsPed())
		return ((CPed *)CamTargetEntity)->GetWeapon()->m_bAddRotOffset;
	return false;
}

// 278390
void
CCam::Init()
{
	unk_00 = CVector(0.0f, 0.0f, 0.0f);
	Mode = MODE_FOLLOWPED;
	Front = CVector(0.0f, 0.0f, -1.0f);
	Up = CVector(0.0f, 0.0f, 1.0f);
	Rotating = false;
	m_iDoCollisionChecksOnFrameNum = 1;
	m_iDoCollisionCheckEveryNumOfFrames = 9;
	m_iFrameNumWereAt = 0;
	m_bCollisionChecksOn = true;
	m_fRealGroundDist = 0.0f;
	BetaSpeed = 0.0f;
	AlphaSpeed = 0.0f;
	DistanceSpeed = 0.0f;
	f_max_role_angle = DEGTORAD(2.0f);
	Distance = 30.0f;
	DistanceSpeed = 0.0f;
	m_pLastCarEntered = nil;
	m_pLastPedLookedAt = nil;
	ResetStatics = true;
	Beta = 0.0f;
	m_fTilt = 0.0f;
	m_fTiltSpeed = 0.0f;
	m_bFixingBeta = false;
	CA_MIN_DISTANCE = 0.0f;
	CA_MAX_DISTANCE = 0.0f;
	LookingBehind = false;
	LookingLeft = false;
	LookingRight = false;
	m_fPlayerInFrontSyphonAngleOffSet = DEGTORAD(20.0f);
	m_fSyphonModeTargetZOffSet = 0.5f;
	m_fRadiusForDead = 1.5f;
	DirectionWasLooking = LOOKING_FORWARD;
	LookBehindCamWasInFront = false;
	f_Roll = 0.0f;
	f_rollSpeed = 0.0f;
	m_fCloseInPedHeightOffset = 0.0f;
	m_fCloseInPedHeightOffsetSpeed = 0.0f;
	m_fCloseInCarHeightOffset = 0.0f;
	m_fCloseInCarHeightOffsetSpeed = 0.0f;
	m_fPedBetweenCameraHeightOffset = 0.0f;
	m_fTargetBeta = 0.0f;
	m_fBufferedTargetBeta = 0.0f;
	m_fBufferedTargetOrientation = 0.0f;
	m_fBufferedTargetOrientationSpeed = 0.0f;
	m_fDimensionOfHighestNearCar = 0.0f;
	CVector zero(0.0f, 0.0f, 0.0f);
	for (int i = 0; i < 4; i++) {
		unk_220[i] = zero;
		unk_260[i] = 0;
	}
	unk_270 = 0;
	unk_290 = 0;
	unk_294 = 0;
}

// 278558
bool
CCam::IsTargetInWater(const CVector &camCoors)
{
	if (CamTargetEntity == nil)
		return false;

	float WaterZ = -6000.0f;
	CVector pos = EntityPos(CamTargetEntity);
	if (!CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &WaterZ, false))
		WaterZ = -6000.0f;

	if (CamTargetEntity->IsPed()) {
		if (((CPed *)CamTargetEntity)->bIsDrowning)
			return true;
		if (((CPed *)CamTargetEntity)->bIsInWater && pos.z < WaterZ)
			return true;
		m_vecLastAboveWaterCamPosition = Source;
		return false;
	}

	if (((CVehicle *)CamTargetEntity)->bIsDrowning)
		return true;
	if (((CVehicle *)CamTargetEntity)->bIsInWater && pos.z < WaterZ)
		return true;
	m_vecLastAboveWaterCamPosition = Source;
	return false;
}

// 2786b8
void
CCam::LookBehind()
{
	float Dist, TargetOrientation, Angle;
	CVector TargetCoors;

	if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_TRAIN)
		return;

	TargetCoors = EntityPos(CamTargetEntity);
	Front = EntityPos(CamTargetEntity) - Source;

	if ((Mode == MODE_CAM_ON_A_STRING || Mode == MODE_BEHINDBOAT || Mode == MODE_BEHINDCAR) &&
		CamTargetEntity->IsVehicle()) {
		LookingBehind = true;
		Dist = Mode == MODE_CAM_ON_A_STRING ? CA_MAX_DISTANCE : 15.5f;
		CVector TargetFwd = CamTargetEntity->GetForward();
		TargetFwd.Normalise();
		TargetOrientation = CGeneral::GetATanOfXY(TargetFwd.x, TargetFwd.y);
		Source.x = TargetCoors.x + Dist * Cos(TargetOrientation);
		Source.y = TargetCoors.y + Dist * Sin(TargetOrientation);
		CVector OrigSource = Source;
		CVector OrigTarget = TargetCoors;
		TheCamera.AvoidTheGeometry(OrigSource, OrigTarget, Source, FOV);
		Front = EntityPos(CamTargetEntity) - Source;
		GetVectorsReadyForRsl();
	}
	if (Mode == MODE_1STPERSON && CamTargetEntity->IsVehicle()) {
		LookingBehind = true;
		float FrontDist = 0.25f;
		RslCameraSetNearClipPlane(Scene.camera, 0.03125f);
		Front = CamTargetEntity->GetForward();
		Front.Normalise();
		if (((CVehicle *)CamTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT)
			Source.z -= 0.5f;
		if (((CVehicle *)CamTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE) {
			FrontDist = 1.1f;
			if (((CVehicle *)CamTargetEntity)->pDriver) {
				CVector ExtraFwd(0.0f, 0.0f, 0.0f);
				((CVehicle *)CamTargetEntity)->pDriver->m_pedIK.GetComponentPosition(ExtraFwd, PED_HEAD);
				ExtraFwd +=
					CTimer::GetTimeStep() * ((CVehicle *)CamTargetEntity)->m_vecMoveSpeed - EntityPos(CamTargetEntity);
				FrontDist += 0.2f + MaxF(DotProduct(ExtraFwd, CamTargetEntity->GetForward()), 0.0f);
			}
			Source += FrontDist * Front;
			Front = -Front;
			Up = CamTargetEntity->GetUp();
		} else if (((CVehicle *)CamTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI) {
			Front = -CamTargetEntity->GetUp();
			Up = CamTargetEntity->GetForward();
			Source += FrontDist * Front;
		} else {
			Source += FrontDist * Front;
			Front = -Front;
		}
	}
	if (CamTargetEntity->IsPed()) {
		CVector Dist;
		Dist = Source - TargetCoors;
		Angle = CGeneral::GetATanOfXY(Dist.x, Dist.y) + PI;
		Source = TargetCoors + 4.5f * CVector(Cos(Angle), Sin(Angle), 0.0f);
		Source.z += 1.15f;
		CVector OrigSource = Source;
		TheCamera.AvoidTheGeometry(OrigSource, TargetCoors, Source, FOV);
		Front = TargetCoors - Source;
		GetVectorsReadyForRsl();
	}
}

// 278f90
void
CCam::LookLeft()
{
	float Dist, TargetOrientation;
	CVector unused1, unused2; //! GUESS: unused, inferred from the size of the frame
	CColPoint colPoint;

	if ((Mode == MODE_CAM_ON_A_STRING || Mode == MODE_BEHINDBOAT || Mode == MODE_BEHINDCAR) &&
		CamTargetEntity->IsVehicle()) {
		LookingLeft = true;
		CVector TargetCoors = EntityPos(CamTargetEntity);
		if (Mode == MODE_CAM_ON_A_STRING)
			Dist = CA_MAX_DISTANCE;
		else if (Mode == MODE_BEHINDBOAT) {
			Dist = 9.0f;
			float Offset = 0.0f;
			if (GetBoatLook_L_R_HeightOffset(Offset) && !CCullZones::Cam1stPersonForPlayer())
				Source.z = TargetCoors.z + Offset;
		} else
			Dist = 9.0f;
		CVector TargetFwd = CamTargetEntity->GetForward();
		TargetFwd.Normalise();
		TargetOrientation = CGeneral::GetATanOfXY(TargetFwd.x, TargetFwd.y);
		Source.x = TargetCoors.x + Dist * Cos(TargetOrientation - HALFPI);
		Source.y = TargetCoors.y + Dist * Sin(TargetOrientation - HALFPI);

		float OrigZ = Source.z;
		CColModel *colModel = CamTargetEntity->GetColModel();
		const CVector &max = colModel->boundingBox.max;
		CVector OrigSource = Source;
		CVector OrigTarget = TargetCoors;
		TheCamera.AvoidTheGeometry(OrigSource, OrigTarget, Source, FOV);
		CVector TopRight = EntityPos(CamTargetEntity);
		TopRight += max.x * CamTargetEntity->GetRight();
		TopRight += max.z * CamTargetEntity->GetUp();
		float Height = MinF(MaxF(TopRight.z, m_cvecTargetCoorsForFudgeInter.z) + 0.1f, OrigZ);
		Source.z = MaxF(Source.z, Height);
		Front = EntityPos(CamTargetEntity) - Source;
		Front.z += 1.1f;
		if (Mode == MODE_BEHINDBOAT)
			Front.z += 1.2f;
		GetVectorsReadyForRsl();
	}
	if (Mode == MODE_1STPERSON && CamTargetEntity->IsVehicle()) {
		LookingLeft = true;
		RslCameraSetNearClipPlane(Scene.camera, 0.03125f);
		if (((CVehicle *)CamTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT) {
			if (((CVehicle *)CamTargetEntity)->pDriver) {
				CVector neck(0.0f, 0.0f, 0.0f);
				CPed *driver = ((CVehicle *)CamTargetEntity)->pDriver;
				driver->SetPedPositionInCar();
				driver->GetMatrix().UpdateRW();
				driver->UpdateRslNode();
				driver->UpdateRslTAnim();
				driver->m_pedIK.GetComponentPosition(neck, PED_NECK);
				neck += BOAT_1STPERSON_L_OFFSETX * CamTargetEntity->GetRight();
				neck += BOAT_1STPERSON_LR_OFFSETZ * CamTargetEntity->GetUp();
				Source = neck;
			} else
				Source.z -= 0.5f;
		}
		Up = CamTargetEntity->GetUp();
		Up.Normalise();
		Front = CamTargetEntity->GetForward();
		Front.Normalise();
		Front = -CrossProduct(Front, Up);
		Front.Normalise();
		if (((CVehicle *)CamTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE)
			Source -= 1.45f * Front;
	}
}

// 279778
void
CCam::LookRight()
{
	float Dist, TargetOrientation;

	if ((Mode == MODE_CAM_ON_A_STRING || Mode == MODE_BEHINDBOAT || Mode == MODE_BEHINDCAR) &&
		CamTargetEntity->IsVehicle()) {
		CVector TargetCoors = EntityPos(CamTargetEntity);
		LookingRight = true;
		if (Mode == MODE_CAM_ON_A_STRING)
			Dist = CA_MAX_DISTANCE;
		else if (Mode == MODE_BEHINDBOAT) {
			Dist = 9.0f;
			float Offset = 0.0f;
			if (GetBoatLook_L_R_HeightOffset(Offset) && !CCullZones::Cam1stPersonForPlayer())
				Source.z = TargetCoors.z + Offset;
		} else
			Dist = 9.0f;
		//! GUESS: unused, inferred from the size of the frame
		CColPoint colPoint;
		CVector TargetFwd = CamTargetEntity->GetForward();
		TargetFwd.Normalise();
		TargetOrientation = CGeneral::GetATanOfXY(TargetFwd.x, TargetFwd.y);
		Source.x = TargetCoors.x + Dist * Cos(TargetOrientation + HALFPI);
		Source.y = TargetCoors.y + Dist * Sin(TargetOrientation + HALFPI);

		float OrigZ = Source.z;
		CColModel *colModel = CamTargetEntity->GetColModel();
		const CVector &max = colModel->boundingBox.max;
		CVector OrigSource = Source;
		CVector OrigTarget = TargetCoors;
		TheCamera.AvoidTheGeometry(OrigSource, OrigTarget, Source, FOV);
		CVector TopLeft = EntityPos(CamTargetEntity);
		TopLeft += colModel->boundingBox.min.x * CamTargetEntity->GetRight();
		TopLeft += max.z * CamTargetEntity->GetUp();
		float Height = MinF(MaxF(TopLeft.z, m_cvecTargetCoorsForFudgeInter.z) + 0.1f, OrigZ);
		Source.z = MaxF(Source.z, Height);
		Front = EntityPos(CamTargetEntity) - Source;
		Front.z += 1.1f;
		if (Mode == MODE_BEHINDBOAT)
			Front.z += 1.2f;
		GetVectorsReadyForRsl();
	} else if (Mode == MODE_1STPERSON && CamTargetEntity->IsVehicle()) {
		LookingRight = true;
		RslCameraSetNearClipPlane(Scene.camera, 0.03125f);
		if (((CVehicle *)CamTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT) {
			if (((CVehicle *)CamTargetEntity)->pDriver) {
				CVector neck(0.0f, 0.0f, 0.0f);
				CPed *driver = ((CVehicle *)CamTargetEntity)->pDriver;
				driver->SetPedPositionInCar();
				driver->GetMatrix().UpdateRW();
				driver->UpdateRslNode();
				driver->UpdateRslTAnim();
				driver->m_pedIK.GetComponentPosition(neck, PED_NECK);
				neck += BOAT_1STPERSON_R_OFFSETX * CamTargetEntity->GetRight();
				neck += BOAT_1STPERSON_LR_OFFSETZ * CamTargetEntity->GetUp();
				Source = neck;
			} else
				Source.z -= 0.5f;
		}
		if (((CVehicle *)CamTargetEntity)->m_vehType != VEHICLE_TYPE_BIKE)
			Source -= 0.35f * CamTargetEntity->GetRight();
		Up = CamTargetEntity->GetUp();
		Up.Normalise();
		Front = CamTargetEntity->GetForward();
		Front.Normalise();
		Front = CrossProduct(Front, Up);
		Front.Normalise();
		if (((CVehicle *)CamTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE)
			Source -= 1.45f * Front;
	}
}

// 279fc0
void
CCam::KeepTrackOfTheSpeed(const CVector &source, const CVector &target, const CVector &up, const float &alpha,
	const float &beta, const float &fov)
{
	static CVector PreviousSource = source;
	static CVector PreviousTarget = target;
	static CVector PreviousUp = up;
	static float PreviousBeta = beta;
	static float PreviousAlpha = alpha;
	static float PreviousFov = fov;

	if (TheCamera.m_bJust_Switched) {
		PreviousSource = source;
		PreviousTarget = target;
		PreviousUp = up;
	}

	m_cvecSourceSpeedOverOneFrame = source - PreviousSource;
	m_cvecTargetSpeedOverOneFrame = target - PreviousTarget;
	m_cvecUpOverOneFrame = up - PreviousUp;
	m_fFovSpeedOverOneFrame = fov - PreviousFov;
	m_fBetaSpeedOverOneFrame = beta - PreviousBeta;
	MakeAngleLessThan180(m_fBetaSpeedOverOneFrame);
	m_fAlphaSpeedOverOneFrame = alpha - PreviousAlpha;
	MakeAngleLessThan180(m_fAlphaSpeedOverOneFrame);

	PreviousSource = source;
	PreviousTarget = target;
	PreviousUp = up;
	PreviousBeta = beta;
	PreviousAlpha = alpha;
	PreviousFov = fov;
}

// 27a380
void
CCam::Process()
{
	CVector CameraTarget;
	float TargetSpeedVar = 0.0f;
	float TargetOrientation = 0.0f;
	static CVector SmoothedPos(0.0f, 0.0f, 10000.0f);
	static CVector SmoothedSpeed(0.0f, 0.0f, 0.0f);

	if (CamTargetEntity == nil)
		CamTargetEntity = TheCamera.pTargetEntity;

	m_iFrameNumWereAt++;
	if (m_iFrameNumWereAt > m_iDoCollisionCheckEveryNumOfFrames)
		m_iFrameNumWereAt = 1;
	if (m_iFrameNumWereAt == m_iDoCollisionChecksOnFrameNum)
		m_bCollisionChecksOn = true;
	else
		m_bCollisionChecksOn = false;

	if (!m_bCamLookingAtVector) {
		if (CamTargetEntity->IsVehicle()) {
			CameraTarget = EntityPos(CamTargetEntity);

			if (CamTargetEntity->fx == 0.0f && CamTargetEntity->fy == 0.0f)
				TargetOrientation = 0.0f;
			else
				TargetOrientation =
					CGeneral::GetATanOfXY(CamTargetEntity->GetForward().x, CamTargetEntity->GetForward().y);

			CVector Fwd(0.0f, 0.0f, 0.0f);
			Fwd.x = CamTargetEntity->GetForward().x;
			Fwd.y = CamTargetEntity->GetForward().y;
			Fwd.Normalise();
			float FwdLength = Fwd.Magnitude2D();
			if (FwdLength != 0.0f) {
				Fwd.x /= FwdLength;
				Fwd.y /= FwdLength;
			}

			float FwdSpeedX = Fwd.x * ((CVehicle *)CamTargetEntity)->GetMoveSpeed().x;
			float FwdSpeedY = Fwd.y * ((CVehicle *)CamTargetEntity)->GetMoveSpeed().y;
			CVector unused1, unused2, unused3, unused4, unused5, unused6,
				unused7; // frame size; the smoothing for peds of Vice City is gone
			if (FwdSpeedX + FwdSpeedY > 0.0f)
				TargetSpeedVar = Min(1.0f, Sqrt(SQR(FwdSpeedX) + SQR(FwdSpeedY)) / 0.1125f);
			else
				TargetSpeedVar = -MinF(Sqrt(SQR(FwdSpeedX) + SQR(FwdSpeedY)) / 0.225f, 0.5f);
			float last = 0.895f * SpeedVar;
			SpeedVar = (1.0f - 0.895f) * TargetSpeedVar + 0.895f * SpeedVar;

			if (DirectionWasLooking != LOOKING_FORWARD) {
				if (!CPad::GetPad(0)->GetLookBehindForCar() || CPad::GetPad(0)->GetLookLeft() ||
					CPad::GetPad(0)->GetLookRight())
					TheCamera.m_bCamDirectlyBehind = true;
			}
		} else {
			CameraTarget = EntityPos(CamTargetEntity);

			if (CamTargetEntity->fx == 0.0f && CamTargetEntity->fy == 0.0f)
				TargetOrientation = 0.0f;
			else
				TargetOrientation =
					CGeneral::GetATanOfXY(CamTargetEntity->GetForward().x, CamTargetEntity->GetForward().y);
			TargetSpeedVar = 0.0f;
			SpeedVar = 0.0f;
		}
	} else
		CameraTarget = m_cvecCamFixedModeVector;

	if (Mode != MODE_FOLLOWPED)
		unk_00 = CVector(0.0f, 0.0f, 0.0f);

	switch (Mode) {
	case MODE_TOPDOWN:
	case MODE_GTACLASSIC:
	case MODE_TOP_DOWN_PED: break;
	case MODE_BEHINDCAR: Process_BehindCar(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_FOLLOWPED: Process_FollowPed_SA(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_SNIPER:
	case MODE_ROCKETLAUNCHER:
	case MODE_M16_1STPERSON:
	case MODE_HELICANNON_1STPERSON:
	case MODE_CAMERA: Process_M16_1stPerson(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_CAM_ON_A_STRING:
	case MODE_BEHINDBOAT: Process_FollowCar_SA(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_PLAYER_FALLEN_WATER:
		Process_Player_Fallen_Water(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_SPECIAL_FIXED_FOR_SYPHON:
		Process_SpecialFixedForSyphon(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar);
		break;
	case MODE_SYPHON:
	case MODE_SYPHON_CRIM_IN_FRONT: Process_AimWeapon(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_CIRCLE: Process_Circle(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_WHEELCAM: Process_WheelCam(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_FIXED: Process_Fixed(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_1STPERSON: Process_1stPerson(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_FLYBY: Process_FlyBy(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_FIGHT_CAM: Process_Fight_Cam(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_PED_DEAD_BABY: ProcessPedsDeadBaby(); break;
	case MODE_LIGHTHOUSE: Process_LightHouse(CameraTarget, TargetOrientation, SpeedVar, TargetSpeedVar); break;
	case MODE_ARRESTCAM_ONE: ProcessArrestCamOne(); break;
	case MODE_ARRESTCAM_TWO: ProcessArrestCamTwo(); break;
	default:
		Source = CVector(0.0f, 0.0f, 0.0f);
		Front = CVector(0.0f, 1.0f, 0.0f);
		Up = CVector(0.0f, 0.0f, 1.0f);
	}
	CVector TargetToCam = Source - m_cvecTargetCoorsForFudgeInter;
	float DistOnGround = TargetToCam.Magnitude2D();
	m_fTrueBeta = CGeneral::GetATanOfXY(TargetToCam.x, TargetToCam.y);
	m_fTrueAlpha = CGeneral::GetATanOfXY(DistOnGround, TargetToCam.z);
	if (TheCamera.m_uiTransitionState == 0)
		KeepTrackOfTheSpeed(Source, m_cvecTargetCoorsForFudgeInter, Up, m_fTrueAlpha, m_fTrueBeta, FOV);
	// Look Behind, Left, Right
	LookingBehind = false;
	LookingLeft = false;
	LookingRight = false;
	SourceBeforeLookBehind = Source;
	if (&TheCamera.Cams[TheCamera.ActiveCam] == this) {
		bool bDisableLR = false;
		if ((Mode == MODE_CAM_ON_A_STRING || Mode == MODE_1STPERSON || Mode == MODE_BEHINDBOAT ||
				Mode == MODE_BEHINDCAR) &&
			CamTargetEntity->IsVehicle()) {
			if (CamTargetEntity) {
				if (((CVehicle *)CamTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
					ModelIndexOf(CamTargetEntity) == (uint32)MI_RCBARON)
					bDisableLR = true;
			}
			if (CPad::GetPad(0)->GetLookBehindForCar()) {
				LookBehind();
				if (DirectionWasLooking != LOOKING_BEHIND)
					TheCamera.m_bJust_Switched = true;
				DirectionWasLooking = LOOKING_BEHIND;
			} else if (bDisableLR) {
				if (DirectionWasLooking != LOOKING_FORWARD)
					TheCamera.m_bJust_Switched = true;
				DirectionWasLooking = LOOKING_FORWARD;
			} else if (CPad::GetPad(0)->GetLookLeft()) {
				LookLeft();
				if (DirectionWasLooking != LOOKING_LEFT)
					TheCamera.m_bJust_Switched = true;
				DirectionWasLooking = LOOKING_LEFT;
			} else if (CPad::GetPad(0)->GetLookRight()) {
				LookRight();
				if (DirectionWasLooking != LOOKING_RIGHT)
					TheCamera.m_bJust_Switched = true;
				DirectionWasLooking = LOOKING_RIGHT;
			} else {
				if (DirectionWasLooking != LOOKING_FORWARD)
					TheCamera.m_bJust_Switched = true;
				DirectionWasLooking = LOOKING_FORWARD;
			}
		}
		if (Mode == MODE_FOLLOWPED && CamTargetEntity->IsPed()) {
			if (CPad::GetPad(0)->GetLookBehindForPed()) {
				LookBehind();
				if (DirectionWasLooking != LOOKING_BEHIND)
					TheCamera.m_bJust_Switched = true;
				DirectionWasLooking = LOOKING_BEHIND;
			} else
				DirectionWasLooking = LOOKING_FORWARD;
		}
	}
	if (Mode == MODE_SNIPER || Mode == MODE_ROCKETLAUNCHER || Mode == MODE_M16_1STPERSON || Mode == MODE_1STPERSON ||
		Mode == MODE_HELICANNON_1STPERSON || Mode == MODE_CAMERA || GetWeaponFirstPersonOn())
		ClipIfPedInFrontOfPlayer();
}

void FindSplinePathPositionFloat(float *out, float *spline, uint32 time, uint32 &marker); // not in Cam.cpp
void FindSplinePathPositionVector(CVector *out, float *spline, uint32 time, uint32 &marker);

// 27aea0
void
CCam::Process_1stPerson(const CVector &cameraTarget, float targetOrientation, float, float)
{
	float MaxAlpha = DEGTORAD(60.0f);
	float MinAlpha = DEGTORAD(89.5f);
	//! MAYBE: the three as variables are needed for the match
	float HeadOffset = 0.1f, SeatForward = 0.08f, SeatHeight = 0.62f;
	float BackOffset = 0.3f;
	static float DontLookThroughWorldFixer = 0.0f;
	CVector TargetCoors;

	TargetCoors = cameraTarget;
	FOV = DEFAULT_FOV;
	float BetaInput = 0.0f, AlphaInput = 0.0f;
	float LookLeftRight, LookUpDown;
	if (CamTargetEntity->m_rslObject == nil)
		return;

	if (ResetStatics) {
		Beta = targetOrientation;
		Alpha = 0.0f;
		m_fInitialPlayerOrientation = targetOrientation;
		if (CamTargetEntity->IsPed()) {
			Beta = ((CPed *)CamTargetEntity)->m_fRotationCur + HALFPI;
			Alpha = 0.0f;
			m_fInitialPlayerOrientation = ((CPed *)CamTargetEntity)->m_fRotationCur + HALFPI;
		}
		TheCamera.m_fAvoidTheGeometryProbsTimer = 0.0f;
		DontLookThroughWorldFixer = 0.0f;
	}

	if (CamTargetEntity->IsPed()) {
		static bool FailedTestTwelveFramesAgo = false;
		CVector HeadPos;

		if (((CPed *)CamTargetEntity)->bIsDucking)
			BackOffset = 0.8f;
		TargetCoors = cameraTarget;
		if (ResetStatics) {
			Beta = ((CPed *)CamTargetEntity)->m_fRotationCur + HALFPI;
			Alpha = 0.0f;
			m_fInitialPlayerOrientation = ((CPed *)CamTargetEntity)->m_fRotationCur + HALFPI;
			ResetStatics = false;
			FailedTestTwelveFramesAgo = false;
			m_bCollisionChecksOn = true;
		}

		CamTargetEntity->GetMatrix().UpdateRW();
		CamTargetEntity->UpdateRslNode();
		CamTargetEntity->UpdateRslTAnim();
		((CPed *)CamTargetEntity)->m_pedIK.GetComponentPosition(HeadPos, PED_HEAD);
		Source = HeadPos;
		Source.z += HeadOffset;
		if (((CPed *)CamTargetEntity)->bIsDucking) {
			Source.x -= fDuckingBackOffset * CamTargetEntity->GetForward().x;
			Source.y -= fDuckingBackOffset * CamTargetEntity->GetForward().y;
			Source.x -= fDuckingRightOffset * CamTargetEntity->GetRight().x;
			Source.y -= fDuckingRightOffset * CamTargetEntity->GetRight().y;
		} else {
			Source.x -= BackOffset * CamTargetEntity->GetForward().x;
			Source.y -= BackOffset * CamTargetEntity->GetForward().y;
		}

		LookLeftRight = -CPad::GetPad(0)->LookAroundLeftRight();
		LookUpDown = CPad::GetPad(0)->LookAroundUpDown();

		float ydir = 1.0f, xdir = 1.0f;
		if (LookLeftRight < 0.0f)
			xdir = -1.0f;
		if (LookUpDown < 0.0f)
			ydir = -1.0f;
		float b2 = LookLeftRight / 100.0f;
		float a2 = LookUpDown / 150.0f;
		float b = xdir / 100.0f;
		float b3 = LookLeftRight * b2;
		float a3 = LookUpDown * a2;
		float a = ydir / 150.0f;
		b *= b3;
		a *= a3;
		b *= Quotient(Quotient(0.8f, 14.0f), 80.0f);
		a *= 1.0f / 14.0f / 80.0f;
		BetaInput = b * FOV;
		AlphaInput = a * FOV;
		Beta += BetaInput;
		Alpha += AlphaInput;
		Beta = CGeneral::LimitRadianAngle(Beta);
		if (Beta < 0.0f)
			Beta += TWOPI;
		if (Alpha > MaxAlpha)
			Alpha = MaxAlpha;
		else if (Alpha < -MinAlpha)
			Alpha = -MinAlpha;

		TargetCoors = Source + 3.0f * CVector(Cos(Beta) * Cos(Alpha), Sin(Beta) * Cos(Alpha), Sin(Alpha));
		Front = TargetCoors - Source;
		Front.Normalise();
		Source += 0.4f * Front;

		if (m_bCollisionChecksOn == true) {
			if (!CWorld::GetIsLineOfSightClear(
					TargetCoors, Source, true, true, false, true, false, true, true, false)) {
				RslCameraSetNearClipPlane(Scene.camera, 0.05f);
				FailedTestTwelveFramesAgo = true;
			} else {
				CVector TestPoint;
				TestPoint = Source +
					3.0f *
						CVector(Cos(Beta + DEGTORAD(35.0f)) * Cos(Alpha - DEGTORAD(20.0f)),
							Sin(Beta + DEGTORAD(35.0f)) * Cos(Alpha - DEGTORAD(20.0f)), Sin(Alpha - DEGTORAD(20.0f)));
				if (!CWorld::GetIsLineOfSightClear(
						TestPoint, Source, true, true, false, true, false, true, true, false)) {
					RslCameraSetNearClipPlane(Scene.camera, 0.05f);
					FailedTestTwelveFramesAgo = true;
				} else {
					TestPoint = Source +
						3.0f *
							CVector(Cos(Beta - DEGTORAD(35.0f)) * Cos(Alpha - DEGTORAD(20.0f)),
								Sin(Beta - DEGTORAD(35.0f)) * Cos(Alpha - DEGTORAD(20.0f)),
								Sin(Alpha - DEGTORAD(20.0f)));
					if (!CWorld::GetIsLineOfSightClear(
							TestPoint, Source, true, true, false, true, false, true, true, false)) {
						RslCameraSetNearClipPlane(Scene.camera, 0.05f);
						FailedTestTwelveFramesAgo = true;
					} else
						FailedTestTwelveFramesAgo = false;
				}
			}
		}
		if (FailedTestTwelveFramesAgo)
			RslCameraSetNearClipPlane(Scene.camera, 0.05f);
		Source -= 0.4f * Front;

		GetVectorsReadyForRsl();
		float Rotation = CGeneral::GetATanOfXY(Front.x, Front.y) - HALFPI;
		((CPed *)TheCamera.pTargetEntity)->m_fRotationCur = Rotation;
		((CPed *)TheCamera.pTargetEntity)->m_fRotationDest = Rotation;
	} else {
		CMatrix *matrix = &CamTargetEntity->GetMatrix();
		float BoatOffset = 0.5f; //! GUESS: one of the 0.5f below stands in a variable, which one is not known
		if (((CVehicle *)CamTargetEntity)->m_vehType == VEHICLE_TYPE_BIKE) {
			((CBike *)CamTargetEntity)->CalculateLeanMatrix();
			matrix = &((CBike *)CamTargetEntity)->GetLeanMatrix();
		}

		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(CamTargetEntity->GetModelIndex());
		CVector Right;
		CVector CamPos = mi->GetFrontSeatPosn();
		CamPos.x = 0.0f;
		CamPos.y += SeatForward;
		CamPos.z += SeatHeight;
		FOV = 60.0f;
		Source = Multiply3x3(*matrix, CamPos);
		Source += EntityPos(CamTargetEntity);
		if (((CVehicle *)CamTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT)
			Source.z += BoatOffset;
		else if (VEHICLE_TYPE_BIKE == ((CVehicle *)CamTargetEntity)->m_vehType &&
			((CVehicle *)CamTargetEntity)->pDriver) {
			CVector Neck(0.0f, 0.0f, 0.0f);
			((CVehicle *)CamTargetEntity)->pDriver->m_pedIK.GetComponentPosition(Neck, PED_NECK);
			Neck += CTimer::GetTimeStep() * ((CVehicle *)CamTargetEntity)->m_vecMoveSpeed;
			Source.z = Neck.z + fBike1stPersonOffsetZ;
		}

		if (((CVehicle *)CamTargetEntity)->IsUpsideDown()) {
			if (DontLookThroughWorldFixer < 0.5f)
				DontLookThroughWorldFixer += 0.03f;
			else
				DontLookThroughWorldFixer = 0.5f;
		} else {
			if (DontLookThroughWorldFixer < 0.0f)
				DontLookThroughWorldFixer -= 0.03f;
			else
				DontLookThroughWorldFixer = 0.0f;
		}
		Source.z += DontLookThroughWorldFixer;
		Front = matrix->GetForward();
		Front.Normalise();
		Up = matrix->GetUp();
		Up.Normalise();
		Right = CrossProduct(Front, Up);
		Right.Normalise();
		Up = CrossProduct(Right, Front);
		Up.Normalise();
	}

	ResetStatics = false;
	if (((CVehicle *)CamTargetEntity)->m_vehType == VEHICLE_TYPE_BIKE) {
		Source -= 0.7f * Up;
		Source += CVector(0.0f, 0.0f, 1.0f);
		ShrinkCamUntilItFits(0.1f);
		GetVectorsReadyForRsl();
	}
}

// 27bd68
CVector
CCam::GetFreeAimPositionAbovePlayer(CPed *ped)
{
	struct FreeAimData {
		float unk_0, unk_4, unk_8, unk_C, height, unk_14, unk_18;
	}; // names ours; the first is for guns, the second for melee weapons
	FreeAimData data[2] = { { 2.5f, 1.6f, 1.0f, 0.24f, 0.0f, DEGTORAD(45.0f), DEGTORAD(10.0f) },
		{ 2.5f, 0.7f, 1.0f, 0.24f, 0.15f, DEGTORAD(45.0f), DEGTORAD(10.0f) } };
	CVector pos(0.0f, 0.0f, 0.0f);
	bool melee = ped->GetWeapon()->IsTypeMelee() != 0;
	CVector pedPos = ped->GetPosition();
	pos = ped->GetPosition() + CVector(0.0f, 0.0f, 0.6f);
	pos.z += data[melee].height;
	if (FOV < DEFAULT_FOV) {
		//! MAYBE: a variable of its own is needed for the match
		float range = 20.0f;
		pos.z += MinF((DEFAULT_FOV - FOV) / range, 1.0f) * 0.1f;
	}
	float dist = 0.55f;
	//! MAYBE: a variable of its own is needed for the match
	float range2 = 35.0f;
	if (FOV < DEFAULT_FOV)
		dist += MinF((DEFAULT_FOV - FOV) / range2, 1.0f) * 0.1f;
	pos.x += dist * ped->GetRight().x;
	pos.y += dist * ped->GetRight().y;
	pos.z += dist * ped->GetRight().z;
	CVector target = pos;
	CColPoint point;
	CEntity *entity = nil;
	if (CWorld::ProcessLineOfSight(
			pedPos, target, point, entity, true, false, false, false, false, false, false, false, false)) {
		pos = point.GetPoint();
		pos += 0.1f * point.GetNormal();
	}
	return pos;
}

// 27c088
void
CCam::Process_BehindCar(const CVector &cameraTarget, float targetOrientation, float, float)
{
	CVector Dist, TargetCoors;

	FOV = DEFAULT_FOV;
	if (!CamTargetEntity->IsVehicle())
		return;

	TargetCoors = cameraTarget;
	TargetCoors.z -= 0.2f;
	CA_MAX_DISTANCE = 9.95f;
	CA_MIN_DISTANCE = 8.5f;

	Dist = Source - TargetCoors;
	float Length = Dist.Magnitude2D();
	m_fDistanceBeforeChanges = Length;
	if (Length < 0.002f)
		Length = 0.002f;
	Beta = CGeneral::GetATanOfXY(TargetCoors.x - Source.x, TargetCoors.y - Source.y);
	if (Length > CA_MAX_DISTANCE) {
		Source.x = TargetCoors.x + Dist.x * (CA_MAX_DISTANCE / Length);
		Source.y = TargetCoors.y + Dist.y * (CA_MAX_DISTANCE / Length);
	} else if (Length < CA_MIN_DISTANCE) {
		Source.x = TargetCoors.x + Dist.x * (CA_MIN_DISTANCE / Length);
		Source.y = TargetCoors.y + Dist.y * (CA_MIN_DISTANCE / Length);
	}
	TargetCoors.z += 0.8f;

	Alpha = DEGTORAD(25.0f);
	Source.z = TargetCoors.z + CA_MAX_DISTANCE * Sin(Alpha);
	RotCamIfInFrontCar(TargetCoors, targetOrientation);
	m_cvecTargetCoorsForFudgeInter = TargetCoors;

	CVector OrigSource = Source;
	TheCamera.AvoidTheGeometry(OrigSource, m_cvecTargetCoorsForFudgeInter, Source, FOV);
	Front = TargetCoors - Source;
	ResetStatics = false;
	GetVectorsReadyForRsl();
}

// 27c368
void
CCam::Process_Fight_Cam(const CVector &cameraTarget, float targetOrientation, float, float)
{
	if (!CamTargetEntity->IsPed())
		return;

	FOV = DEFAULT_FOV;
	float HorizDist = FIGHT_HORIZ_DIST;
	float VertDist = FIGHT_VERT_DIST;
	float BetaLeft, BetaRight, DeltaBetaLeft, DeltaBetaRight;
	float TargetCamHeight;
	CVector TargetCoors;

	m_fMinDistAwayFromCamWhenInterPolating = FIGHT_HORIZ_DIST;
	Front = Source - cameraTarget;
	if (ResetStatics)
		Beta = CGeneral::GetATanOfXY(Front.x, Front.y);
	targetOrientation = CGeneral::LimitRadianAngle(targetOrientation);
	Beta = CGeneral::LimitRadianAngle(Beta);

	// Figure out Beta
	BetaLeft = targetOrientation - DEGTORAD(FIGHT_BETA_ANGLE);
	BetaRight = targetOrientation + DEGTORAD(FIGHT_BETA_ANGLE);
	DeltaBetaLeft = CGeneral::LimitRadianAngle(Beta - BetaLeft);
	DeltaBetaRight = CGeneral::LimitRadianAngle(Beta - BetaRight);

	if (ResetStatics) {
		if (Abs(DeltaBetaLeft) < Abs(DeltaBetaRight))
			m_fTargetBeta = BetaLeft;
		else
			m_fTargetBeta = BetaRight;
		m_fBufferedTargetOrientation = targetOrientation;
		m_fBufferedTargetOrientationSpeed = 0.0f;
		m_bCollisionChecksOn = true;
		BetaSpeed = 0.0f;
	} else if (CPad::GetPad(0)->WeaponJustDown()) {
		if (Abs(DeltaBetaLeft) < Abs(DeltaBetaRight))
			m_fTargetBeta = BetaLeft;
		else
			m_fTargetBeta = BetaRight;
	}

	WellBufferMe(m_fTargetBeta, &Beta, &BetaSpeed, 0.015f, 0.007f, true);
	Source = cameraTarget + HorizDist * CVector(Cos(Beta), Sin(Beta), 0.0f);
	Source.z += VertDist;

	WellBufferMe(
		targetOrientation, &m_fBufferedTargetOrientation, &m_fBufferedTargetOrientationSpeed, 0.07f, 0.004f, true);
	TargetCoors =
		cameraTarget + 0.1f * CVector(Cos(m_fBufferedTargetOrientation), Sin(m_fBufferedTargetOrientation), 0.0f);

	TargetCamHeight =
		cameraTarget.z + MaxF(m_fPedBetweenCameraHeightOffset, m_fDimensionOfHighestNearCar) - Source.z + VertDist;
	if (TargetCamHeight > m_fCamBufferedHeight)
		WellBufferMe(TargetCamHeight, &m_fCamBufferedHeight, &m_fCamBufferedHeightSpeed, 0.15f, 0.04f, false);
	else
		WellBufferMe(0.0f, &m_fCamBufferedHeight, &m_fCamBufferedHeightSpeed, 0.08f, 0.0175f, false);
	Source.z += m_fCamBufferedHeight;

	m_cvecTargetCoorsForFudgeInter = TargetCoors;
	CVector OrigSource = Source;
	TheCamera.AvoidTheGeometry(OrigSource, TargetCoors, Source, FOV);
	Front = TargetCoors - Source;
	Front.Normalise();
	GetVectorsReadyForRsl();
	ResetStatics = false;
}

// 27c878
void
CCam::Process_Fixed(const CVector &cameraTarget, float, float, float)
{
	if (DirectionWasLooking != LOOKING_FORWARD)
		DirectionWasLooking = LOOKING_FORWARD;

	Source = m_cvecCamFixedModeSource;
	Front = cameraTarget - Source;
	Front.Normalise();
	m_cvecTargetCoorsForFudgeInter = cameraTarget;
	GetVectorsReadyForRsl();

	Up = CVector(0.0f, 0.0f, 1.0f);
	Up += m_cvecCamFixedModeUpOffSet;
	Up.Normalise();
	CVector Right = CrossProduct(Front, Up);
	Right.Normalise();
	Up = CrossProduct(Right, Front);

	FOV = DEFAULT_FOV;
	if (TheCamera.m_bUseSpecialFovTrain == true)
		FOV = TheCamera.m_fFovForTrain;
}

// 27cb58
void
CCam::Process_FlyBy(const CVector &, float, float, float)
{
	CVector Left, unused; //! GUESS: unused: inferred from the size of the frame
	float UpAngle = 0.0f;
	static float FirstFOVValue = 0.0f;
	static uint32 ArrayMarkerSource;
	static uint32 ArrayMarkerFront;
	static uint32 ArrayMarkerUp;
	static uint32 ArrayMarkerFOV;
	static float PsuedoFOV;

	if (TheCamera.m_bcutsceneFinished)
		return;

	Up = CVector(0.0f, 0.0f, 1.0f);
	if (!TheCamera.m_bStartingSpline) {
		m_fTimeElapsedFloat = 0.0f;
		m_uiFinishTime = TheCamera.m_arrPathArray[2]
							 .m_arr_PathData[10 * ((int)TheCamera.m_arrPathArray[2].m_arr_PathData[0] - 1) + 1] *
			1000.0f;
		TheCamera.m_bStartingSpline = true;
		ArrayMarkerSource = 11;
		ArrayMarkerFront = 11;
		ArrayMarkerUp = 5;
		ArrayMarkerFOV = 5;
		PsuedoFOV = FirstFOVValue = TheCamera.m_arrPathArray[0].m_arr_PathData[2];
	} else
		m_fTimeElapsedFloat += CTimer::GetTimeStepNonClippedInSeconds() * 1000.0f;

	uint32 uiTime = m_fTimeElapsedFloat;
	if (uiTime < m_uiFinishTime) {
		TheCamera.m_fPositionAlongSpline = (float)uiTime / m_uiFinishTime;

		while ((TheCamera.m_arrPathArray[2].m_arr_PathData[ArrayMarkerSource] -
				   TheCamera.m_arrPathArray[2].m_arr_PathData[1]) *
				1000.0f <=
			uiTime)
			ArrayMarkerSource += 10;
		FindSplinePathPositionVector(&Source, TheCamera.m_arrPathArray[2].m_arr_PathData, uiTime, ArrayMarkerSource);

		while ((TheCamera.m_arrPathArray[3].m_arr_PathData[ArrayMarkerFront] -
				   TheCamera.m_arrPathArray[3].m_arr_PathData[1]) *
				1000.0f <=
			uiTime)
			ArrayMarkerFront += 10;
		FindSplinePathPositionVector(&Front, TheCamera.m_arrPathArray[3].m_arr_PathData, uiTime, ArrayMarkerFront);

		while ((TheCamera.m_arrPathArray[1].m_arr_PathData[ArrayMarkerUp] -
				   TheCamera.m_arrPathArray[1].m_arr_PathData[1]) *
				1000.0f <=
			uiTime)
			ArrayMarkerUp += 4;
		FindSplinePathPositionFloat(&UpAngle, TheCamera.m_arrPathArray[1].m_arr_PathData, uiTime, ArrayMarkerUp);
		UpAngle = DEGTORAD(UpAngle) + HALFPI;
		Up.x = Cos(UpAngle);
		Up.z = Sin(UpAngle);

		while ((TheCamera.m_arrPathArray[0].m_arr_PathData[ArrayMarkerFOV] -
				   TheCamera.m_arrPathArray[0].m_arr_PathData[1]) *
				1000.0f <=
			uiTime)
			ArrayMarkerFOV += 4;
		FindSplinePathPositionFloat(&PsuedoFOV, TheCamera.m_arrPathArray[0].m_arr_PathData, uiTime, ArrayMarkerFOV);

		m_cvecTargetCoorsForFudgeInter = Front;
		Front = Front - Source;
		Front.Normalise();
		Left = CrossProduct(Up, Front);
		Up = CrossProduct(Front, Left);
		Up.Normalise();
	} else {
		// end
		ArrayMarkerSource = (TheCamera.m_arrPathArray[2].m_arr_PathData[0] - 1) * 10 + 1;
		ArrayMarkerFront = (TheCamera.m_arrPathArray[3].m_arr_PathData[0] - 1) * 10 + 1;
		ArrayMarkerUp = (TheCamera.m_arrPathArray[1].m_arr_PathData[0] - 1) * 4 + 1;
		ArrayMarkerFOV = (TheCamera.m_arrPathArray[0].m_arr_PathData[0] - 1) * 4 + 1;

		FindSplinePathPositionVector(&Source, TheCamera.m_arrPathArray[2].m_arr_PathData, uiTime, ArrayMarkerSource);
		FindSplinePathPositionVector(&Front, TheCamera.m_arrPathArray[3].m_arr_PathData, uiTime, ArrayMarkerFront);
		FindSplinePathPositionFloat(&UpAngle, TheCamera.m_arrPathArray[1].m_arr_PathData, uiTime, ArrayMarkerUp);
		UpAngle = DEGTORAD(UpAngle) + HALFPI;
		Up.x = Cos(UpAngle);
		Up.z = Sin(UpAngle);
		FindSplinePathPositionFloat(&PsuedoFOV, TheCamera.m_arrPathArray[0].m_arr_PathData, uiTime, ArrayMarkerFOV);
		TheCamera.m_fPositionAlongSpline = 1.0f;
		ArrayMarkerSource = 0;
		ArrayMarkerFront = 0;
		ArrayMarkerUp = 0;
		ArrayMarkerFOV = 0;

		m_cvecTargetCoorsForFudgeInter = Front;
		Front = Front - Source;
		Front.Normalise();
		Left = CrossProduct(Up, Front);
		Up = CrossProduct(Front, Left);
		Up.Normalise();
	}
	FOV = PsuedoFOV;
}

// 27d440
void
CCam::Process_M16_1stPerson(const CVector &cameraTarget, float, float, float)
{
	static bool FailedTestTwelveFramesAgo = false;
	static float TargetFOV = 0.0f;
	static float SpeedDamping = 0.9f;
	static float SpeedDampingNoInput = 0.5f;
	static float SpeedInput = 0.8f;

	if (Mode == MODE_CAMERA && CSpecialFX::bSnapShotActive) {
		RslCameraSetNearClipPlane(Scene.camera, 0.05f);
		return;
	}
	if (CamTargetEntity->IsPed()) {
		CVector TargetCoors;
		float MaxAlpha = DEGTORAD(60.0f);
		float MinAlpha = DEGTORAD(89.5f);
		if (Mode == MODE_HELICANNON_1STPERSON)
			MinAlpha = DEGTORAD(30.5f);
		float BetaInput = 0.0f, AlphaInput = 0.0f;
		//! MAYBE: a variable of its own is needed for the match
		float UpOffset = 0.1f;
		float BackOffset = 0.3f;
		bool isAttached = ((CPed *)CamTargetEntity)->IsPlayer() && ((CPed *)CamTargetEntity)->m_attachedTo;
		TargetCoors = cameraTarget;
		if (ResetStatics) {
			if (isAttached)
				Beta = 0.0f;
			else
				Beta = ((CPed *)CamTargetEntity)->m_fRotationCur + HALFPI;
			Alpha = 0.0f;
			m_fInitialPlayerOrientation = ((CPed *)CamTargetEntity)->m_fRotationCur + HALFPI;
			ResetStatics = false;
			FailedTestTwelveFramesAgo = false;
			m_bCollisionChecksOn = true;
			AlphaSpeed = 0.0f;
			BetaSpeed = 0.0f;
			FOVSpeed = 0.0f;
			TargetFOV = FOV;
		}

		if (Mode == MODE_SNIPER || Mode == MODE_CAMERA) {
			if (CPad::GetPad(0)->SniperZoomOut()) {
				FOV *= (255.0f * CTimer::GetTimeStep() + 10000.0f) / 10000.0f;
				FOVSpeed = 0.0f;
				TargetFOV = FOV;
			} else if (CPad::GetPad(0)->SniperZoomIn()) {
				FOV /= (255.0f * CTimer::GetTimeStep() + 10000.0f) / 10000.0f;
				FOVSpeed = 0.0f;
				TargetFOV = FOV;
			} else if (Abs(TargetFOV - FOV) > 0.5f)
				WellBufferMe(TargetFOV, &FOV, &FOVSpeed, 0.5f, 0.25f, false);
			else
				FOVSpeed = 0.0f;
			if (FOV > DEFAULT_FOV)
				FOV = DEFAULT_FOV;
			else if (Mode == MODE_CAMERA) {
				if (FOV < 3.0f)
					FOV = 3.0f;
			} else {
				if (FOV < 15.0f)
					FOV = 15.0f;
			}
			TheCamera.m_mblur.BlurType = MOTION_BLUR_SNIPER;
		} else
			FOV = DEFAULT_FOV;

		float LookLeftRight, LookUpDown;
		LookLeftRight = -CPad::GetPad(0)->SniperModeLookLeftRight();
		LookUpDown = CPad::GetPad(0)->SniperModeLookUpDown();
		if (isAttached) {
			BetaInput = LookLeftRight / 128.0f;
			AlphaInput = LookUpDown / 128.0f;
			float b = Abs(BetaInput) * BetaInput;
			float a = Abs(AlphaInput) * AlphaInput;
			b *= Quotient(Quotient(0.56f, 14.0f), 80.0f);
			a *= Quotient(Quotient(0.48f, 14.0f), 80.0f);
			b *= FOV;
			a *= FOV;
			BetaInput = b * CTimer::GetTimeStep();
			AlphaInput = a * CTimer::GetTimeStep();
		} else {
			float ydir = 1.0f, xdir = 1.0f;
			if (LookLeftRight < 0.0f)
				xdir = -1.0f;
			if (LookUpDown < 0.0f)
				ydir = -1.0f;
			float b = xdir / 100.0f;
			float b2 = LookLeftRight / 100.0f;
			float b3 = LookLeftRight * b2;
			float a = ydir / 150.0f;
			float a2 = LookUpDown / 150.0f;
			float a3 = LookUpDown * a2;
			b *= b3;
			a *= a3;
			b *= Quotient(Quotient(0.8f, 14.0f), 80.0f);
			a *= 1.0f / 14.0f / 80.0f;
			b *= FOV;
			a *= FOV;
			BetaInput = b * CTimer::GetTimeStep();
			AlphaInput = a * CTimer::GetTimeStep();
		}
		float Damping = SpeedDamping;
		if (Abs(LookLeftRight) < 2.0f && Abs(LookUpDown) < 2.0f)
			Damping = SpeedDampingNoInput;
		Damping = Pow(Damping, CTimer::GetTimeStep());
		BetaSpeed = Damping * BetaSpeed + (1.0f - Damping) * BetaInput * SpeedInput;
		AlphaSpeed = Damping * AlphaSpeed + (1.0f - Damping) * AlphaInput * SpeedInput;
		Beta += BetaSpeed;
		Alpha += AlphaSpeed;

		if (!isAttached) {
			Beta = CGeneral::LimitRadianAngle(Beta);
			if (Beta < 0.0f)
				Beta += TWOPI;
		}
		if (Alpha > MaxAlpha)
			Alpha = MaxAlpha;
		else if (Alpha < -MinAlpha)
			Alpha = -MinAlpha;

		CPed *TargetPed = (CPed *)CamTargetEntity;
		if (TargetPed->bIsDucking)
			BackOffset = 0.8f;
		if (isAttached) {
			CMatrix mat, rot;

			TargetPed->PositionAttachedPed();
			TargetPed->GetMatrix().UpdateRW();
			TargetPed->UpdateRslNode();
			TargetPed->UpdateRslTAnim();
			CVector HeadPos(0.0f, 0.0f, 0.0f);
			((CPed *)CamTargetEntity)->m_pedIK.GetComponentPosition(HeadPos, PED_HEAD);
			Source = HeadPos;
			Source += UpOffset * CamTargetEntity->GetUp();
			Source -= BackOffset * CamTargetEntity->GetForward();

			if (TargetPed->m_attachRotStep >= PI)
				Beta = CGeneral::LimitRadianAngle(Beta);
			else if (Beta > TargetPed->m_attachRotStep) {
				Beta = TargetPed->m_attachRotStep;
				CAutomobile *heli = (CAutomobile *)TargetPed->m_attachedTo;
				if (heli->IsVehicle() && heli->IsCar() && (heli->pHandling->Flags & HANDLING_IS_HELI) &&
					heli->m_fHeliOrientation > 0.0f) {
					float heliOrient = heli->m_fHeliOrientation + CTimer::GetTimeStep() * 0.01f;
					if (heliOrient < 0.0f)
						heliOrient += TWOPI;
					else if (heliOrient > TWOPI)
						heliOrient -= TWOPI;
					((CAutomobile *)TargetPed->m_attachedTo)->SetHeliOrientation(heliOrient);
				}
			} else if (Beta < -TargetPed->m_attachRotStep) {
				Beta = -TargetPed->m_attachRotStep;
				CAutomobile *heli = (CAutomobile *)TargetPed->m_attachedTo;
				if (heli->IsVehicle() && heli->IsCar() && (heli->pHandling->Flags & HANDLING_IS_HELI) &&
					heli->m_fHeliOrientation > 0.0f) {
					float heliOrient = heli->m_fHeliOrientation - CTimer::GetTimeStep() * 0.01f;
					if (heliOrient < 0.0f)
						heliOrient += TWOPI;
					else if (heliOrient > TWOPI)
						heliOrient -= TWOPI;
					((CAutomobile *)TargetPed->m_attachedTo)->SetHeliOrientation(heliOrient);
				}
			}

			mat = TargetPed->m_attachedTo->GetMatrix();
			rot.SetRotateX(Alpha);
			switch (TargetPed->m_attachType) {
			case 0: rot.RotateZ(Beta); break;
			case 1: rot.RotateZ(Beta + HALFPI); break;
			case 2: rot.RotateZ(Beta + PI); break;
			case 3: rot.RotateZ(Beta + -HALFPI); break;
			}
			mat *= rot;
			Front = mat.GetForward();
			Up = mat.GetUp();
			TargetCoors = Source + 3.0f * Front;
			RslCameraSetNearClipPlane(Scene.camera, 0.05f);
			float Rotation = CGeneral::GetATanOfXY(Front.x, Front.y) - HALFPI;
			((CPed *)TheCamera.pTargetEntity)->m_fRotationCur = Rotation;
			((CPed *)TheCamera.pTargetEntity)->m_fRotationDest = Rotation;
		} else {
			TargetPed->GetMatrix().UpdateRW();
			CamTargetEntity->UpdateRslNode();
			CamTargetEntity->UpdateRslTAnim();
			CVector HeadPos(0.0f, 0.0f, 0.0f);
			((CPed *)CamTargetEntity)->m_pedIK.GetComponentPosition(HeadPos, PED_HEAD);
			Source = HeadPos;
			Source.z += UpOffset;
			TargetCoors = Source + 3.0f * CVector(Cos(Beta) * Cos(Alpha), Sin(Beta) * Cos(Alpha), Sin(Alpha));
			Front = TargetCoors - Source;
			Front.Normalise();
			if (((CPed *)CamTargetEntity)->bIsDucking) {
				Source.x -= fDuckingBackOffset * CamTargetEntity->GetForward().x;
				Source.y -= fDuckingBackOffset * CamTargetEntity->GetForward().y;
				Source.x -= fDuckingRightOffset * CamTargetEntity->GetRight().x;
				Source.y -= fDuckingRightOffset * CamTargetEntity->GetRight().y;
			} else {
				Source.x -= Front.x * BackOffset;
				Source.y -= Front.y * BackOffset;
			}
		}
		float Rotation = CGeneral::GetATanOfXY(Front.x, Front.y) - HALFPI;
		((CPed *)TheCamera.pTargetEntity)->m_fRotationCur = Rotation;
		((CPed *)TheCamera.pTargetEntity)->m_fRotationDest = Rotation;
	}

	CPlayerPed *player = FindPlayerPed();
	if (player && player->m_attachedTo)
		Source += 0.3f * Front;
	if (CGame::currArea != AREA_MAIN_MAP)
		RslCameraSetNearClipPlane(Scene.camera, 0.05f);
	else
		RslCameraSetNearClipPlane(Scene.camera, 0.125f);

	CVector start = Source;
	Source -= 0.4f * Front;
	CColPoint point;
	CEntity *entity = nil;
	CVector target = Source + 10.0f * Front;
	int i = 0;
	do {
		if (!CWorld::ProcessLineOfSight(
				start, Source, point, entity, true, false, false, false, false, false, true, false, false))
			break;
		start = Source;
		Source = point.GetPoint();
		Source += 0.11f * point.GetNormal();
	} while (++i != 2);
	ShrinkCamUntilItFits(0.1f);
	Front = target - Source;
	Front.Normalise();
	GetVectorsReadyForRsl();
}

// 27e610
void
CCam::Process_Player_Fallen_Water(const CVector &cameraTarget, float, float, float)
{
	TheCamera.m_uiTransitionState = 0;
	FOV = DEFAULT_FOV;
	Source = m_vecLastAboveWaterCamPosition;
	Source.z = m_vecLastAboveWaterCamPosition.z + 4.0f;
	Front = cameraTarget - Source;
	Front.Normalise();
	GetVectorsReadyForRsl();
}

// 27e738
void
CCam::Process_SpecialFixedForSyphon(const CVector &cameraTarget, float, float, float)
{
	Source = m_cvecCamFixedModeSource;
	m_cvecTargetCoorsForFudgeInter = cameraTarget;
	m_cvecTargetCoorsForFudgeInter.z += m_fSyphonModeTargetZOffSet;
	Front = cameraTarget - Source;
	CVector OrigSource = Source;
	TheCamera.AvoidTheGeometry(OrigSource, m_cvecTargetCoorsForFudgeInter, Source, FOV);
	Front.z += m_fSyphonModeTargetZOffSet;
	GetVectorsReadyForRsl();
	Up += m_cvecCamFixedModeUpOffSet;
	Up.Normalise();
	CVector Left = CrossProduct(Up, Front);
	Left.Normalise();
	Front = CrossProduct(Left, Up);
	Front.Normalise();
	FOV = DEFAULT_FOV;
}

// 283d00
void
CCam::MakePedsCloseToCamVanish()
{
	CEntity *entity =
		CWorld::TestSphereAgainstWorld(Source, 1.0f, nil, false, false, true, false, false, false, false, false);
	if (entity && entity->IsPed()) {
		if (entity == FindPlayerPed()) {
			float dist = (gaTempSphereColPoints[0].GetPoint() - Source).Magnitude();
			if (dist < RslCameraGetNearClipPlane(Scene.camera) + 0.1f) {
				entity->bUnk19 = true;
				entity->bIsVisible = false;
			}
		} else {
			entity->bUnk19 = true;
			entity->bIsVisible = false;
		}
	}
}

// 286f88
bool
CCam::Using3rdPersonMouseCam()
{
	if (CCamera::m_bUseMouse3rdPerson &&
		(Mode == MODE_FOLLOWPED ||
			TheCamera.m_bPlayerIsInGarage && FindPlayerPed() && FindPlayerPed()->GetPedState() != PED_DRIVING &&
				Mode != MODE_TOPDOWN && CamTargetEntity == FindPlayerPed()))
		return true;
	return false;
}

// 27ea40
bool
CCam::Process_WheelCam(const CVector &, float, float, float)
{
	CVector Right, NewUp, WheelPos;
	float Roll = 0.0f;

	FOV = DEFAULT_FOV;
	if (CamTargetEntity->IsPed()) {
		Source = Multiply3x3(CamTargetEntity->GetMatrix(), CVector(-0.3f, -0.5f, 0.1f));
		Source += EntityPos(CamTargetEntity);
		Front = CVector(1.0f, 0.0f, 0.0f);
	} else {
		WheelPos = CamTargetEntity->GetColModel()->boundingBox.min;
		WheelPos.x -= fWheelCamCarXOffset;
		WheelPos.y = -2.3f;
		WheelPos.z = 0.3f;
		Source = CamTargetEntity->GetMatrix() * WheelPos;
		Front = CamTargetEntity->GetForward();
	}

	if (CamTargetEntity->IsVehicle() &&
		(((CVehicle *)CamTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI ||
			((CVehicle *)CamTargetEntity)->GetVehicleAppearance() == VEHICLE_APPEARANCE_PLANE)) {
		Right = CamTargetEntity->GetRight();
		NewUp = CamTargetEntity->GetUp();
		WheelPos.x = -1.55f;
		Source = CamTargetEntity->GetMatrix() * WheelPos;
	} else if (CamTargetEntity->IsVehicle() && ((CVehicle *)CamTargetEntity)->m_vehType == VEHICLE_TYPE_BOAT) {
		NewUp = CVector(0.0f, 0.0f, 1.0f);
		Right = CrossProduct(Front, NewUp);
		Right.Normalise();
		NewUp = CrossProduct(Right, Front);
		NewUp.Normalise();
		CVector BoatCamPos(0.0f, 0.0f, 0.0f);
		if (((CVehicle *)CamTargetEntity)->pDriver) {
			((CVehicle *)CamTargetEntity)->pDriver->m_pedIK.GetComponentPosition(BoatCamPos, PED_HEAD);
			BoatCamPos += CTimer::GetTimeStep() * ((CVehicle *)CamTargetEntity)->m_vecMoveSpeed;
			BoatCamPos += vecWheelCamBoatOffset.x * Right;
			BoatCamPos += vecWheelCamBoatOffset.y * CamTargetEntity->GetForward();
			BoatCamPos.z += vecWheelCamBoatOffset.z;
			if (CamTargetEntity->GetModelIndex() == MI_PREDATOR) {
				BoatCamPos += vecWheelCamBoatOffsetAlt.x * Right;
				BoatCamPos += vecWheelCamBoatOffsetAlt.y * CamTargetEntity->GetForward();
				BoatCamPos.z += vecWheelCamBoatOffsetAlt.z;
			}
			Source = BoatCamPos;
		} else
			Source.z += 2.0f * vecWheelCamBoatOffset.z;
	} else if (CamTargetEntity->IsVehicle() && ((CVehicle *)CamTargetEntity)->m_vehType == VEHICLE_TYPE_BIKE) {
		Right = CamTargetEntity->GetRight();
		NewUp = CVector(0.0f, 0.0f, 1.0f);
		Front = CrossProduct(NewUp, Right);
		Front.Normalise();
		Right = CrossProduct(Front, NewUp);
		Right.Normalise();
		WheelPos.x += fWheelCamCarXOffset - fWheelCamBikeXOffset;
		Source = EntityPos(CamTargetEntity);
		Source += WheelPos.x * CamTargetEntity->GetRight();
		Source += WheelPos.y * Front;
		Source += WheelPos.z * NewUp;
	} else {
		NewUp = CVector(0.0f, 0.0f, 1.0f);
		Right = CrossProduct(Front, NewUp);
		Right.Normalise();
		NewUp = CrossProduct(Right, Front);
		NewUp.Normalise();
	}

	Roll = Cos((CTimer::GetTimeInMilliseconds() & 0x1FFFF) / (float)0x20000 * TWOPI);
	Up = Cos(Roll * 0.4f) * NewUp + Sin(Roll * 0.4f) * Right;

	bool Visible = true;
	CColPoint point;
	CEntity *entity = nil;
	CWorld::pIgnoreEntity = CamTargetEntity;
	if (CWorld::ProcessLineOfSight(Source, EntityPos(CamTargetEntity), point, entity, true, false, false, true, false,
			false, true, false, false))
		Visible = false;
	CWorld::pIgnoreEntity = nil;
	return Visible;
}

// 27f698
bool
CCam::ProcessArrestCamOne()
{
	CVector CamSource, TargetPos, unused1, unused2, unused3, unused4, unused5,
		unused6; //! GUESS: unused1, unused2, unused3, unused4, unused5, unused6: inferred from the size of the frame
	bool foundPos = false;
	CPed *cop = nil;
	int ArrestModes[5] = { -1, -1, -1, -1, -1 };

	FOV = 45.0f;
	if (ResetStatics) {
		CPed *targetPed;
		nUsingWhichCamera = 0;
		if (TheCamera.pTargetEntity->IsPed()) {
			targetPed = (CPed *)TheCamera.pTargetEntity;
			targetPed->m_pedIK.GetComponentPosition(TargetPos, PED_MID);
			if (FindPlayerPed() && FindPlayerPed()->m_pArrestingCop)
				cop = FindPlayerPed()->m_pArrestingCop;
			if (cop && CGeneral::GetRandomNumberInRange(0.0f, 1.0f) > 0.5f) {
				ArrestModes[0] = ARRESTCAM_OVERSHOULDER;
				ArrestModes[1] = ARRESTCAM_ALONGGROUND;
				ArrestModes[2] = ARRESTCAM_OVERSHOULDER;
				ArrestModes[3] = ARRESTCAM_LAMPPOST;
			} else {
				ArrestModes[0] = ARRESTCAM_ALONGGROUND;
				ArrestModes[1] = ARRESTCAM_OVERSHOULDER;
				ArrestModes[2] = ARRESTCAM_LAMPPOST;
			}
		} else if (TheCamera.pTargetEntity->IsVehicle()) {
			CVehicle *targetVehicle = (CVehicle *)TheCamera.pTargetEntity;
			if (targetVehicle->pDriver && targetVehicle->pDriver->IsPlayer()) {
				targetPed = targetVehicle->pDriver;
				targetPed->m_pedIK.GetComponentPosition(TargetPos, PED_MID);
			} else {
				targetPed = nil;
				TargetPos = targetVehicle->GetPosition();
			}
			if (FindPlayerPed() && FindPlayerPed()->m_pArrestingCop)
				cop = FindPlayerPed()->m_pArrestingCop;
			if (cop && CGeneral::GetRandomNumberInRange(0.0f, 1.0f) > 0.65f) {
				ArrestModes[0] = ARRESTCAM_OVERSHOULDER;
				ArrestModes[1] = ARRESTCAM_LAMPPOST;
				ArrestModes[2] = ARRESTCAM_ALONGGROUND;
				ArrestModes[3] = ARRESTCAM_OVERSHOULDER;
			} else {
				ArrestModes[0] = ARRESTCAM_LAMPPOST;
				ArrestModes[1] = ARRESTCAM_ALONGGROUND;
				ArrestModes[2] = ARRESTCAM_OVERSHOULDER;
			}
		} else
			return false;

		float MinRnd = 0.0f;
		for (int i = 0; nUsingWhichCamera == 0 && i < 5 && ArrestModes[i] > 0; i++) {
			switch (ArrestModes[i]) {
			case ARRESTCAM_OVERSHOULDER:
				if (cop) {
					foundPos = GetLookOverShoulderPos(TheCamera.pTargetEntity, cop, TargetPos, CamSource);
					pStoredCopPed = cop;
					cop = nil;
				} else if (targetPed) {
					for (int j = 0; j < targetPed->m_numNearPeds; j++) {
						CPed *nearPed = targetPed->m_nearPeds[j];
						if (nearPed->GetPedState() == PED_ARREST_PLAYER)
							foundPos = GetLookOverShoulderPos(TheCamera.pTargetEntity, nearPed, TargetPos, CamSource);
						if (foundPos) {
							pStoredCopPed = targetPed->m_nearPeds[j];
							break;
						}
					}
				}
				break;
			case ARRESTCAM_ALONGGROUND:
				if (cop) {
					foundPos = GetLookAlongGroundPos(TheCamera.pTargetEntity, cop, TargetPos, CamSource);
					pStoredCopPed = cop;
					cop = nil;
				} else if (targetPed) {
					for (int j = 0; j < targetPed->m_numNearPeds; j++) {
						CPed *nearPed = targetPed->m_nearPeds[j];
						if (nearPed->GetPedState() == PED_ARREST_PLAYER)
							foundPos = GetLookAlongGroundPos(TheCamera.pTargetEntity, nearPed, TargetPos, CamSource);
						if (foundPos) {
							pStoredCopPed = targetPed->m_nearPeds[j];
							break;
						}
					}
				}
				break;
			case ARRESTCAM_LAMPPOST:
				foundPos = GetLookFromLampPostPos(TheCamera.pTargetEntity, cop, TargetPos, CamSource);
				break;
			}

			if (foundPos) {
				if (pStoredCopPed)
					pStoredCopPed->RegisterReference((CEntity **)&pStoredCopPed);
				nUsingWhichCamera = ArrestModes[i];
				if (ArrestModes[i] == ARRESTCAM_ALONGGROUND) {
					float rnd = CGeneral::GetRandomNumberInRange(MinRnd, 5.0f);
					if (rnd < 1.0f)
						nUsingWhichCamera = ARRESTCAM_ALONGGROUND;
					else if (rnd < 2.0f)
						nUsingWhichCamera = ARRESTCAM_ALONGGROUND_RIGHT;
					else if (rnd < 3.0f)
						nUsingWhichCamera = ARRESTCAM_ALONGGROUND_RIGHT_UP;
					else if (rnd < 4.0f)
						nUsingWhichCamera = ARRESTCAM_ALONGGROUND_LEFT;
					else
						nUsingWhichCamera = ARRESTCAM_ALONGGROUND_LEFT_UP;
				}
			} else
				pStoredCopPed = nil;
		}

		Source = CamSource;
		CVector OrigSource = Source;
		TheCamera.AvoidTheGeometry(OrigSource, TargetPos, Source, FOV);
		Front = TargetPos - Source;
		Front.Normalise();
		Up = CVector(0.0f, 0.0f, 1.0f);
		CVector Right = CrossProduct(Front, Up);
		Right.Normalise();
		Up = CrossProduct(Right, Front);
		if (nUsingWhichCamera != 0)
			ResetStatics = false;
		return true;
	}

	if (TheCamera.pTargetEntity->IsPed()) {
		((CPed *)TheCamera.pTargetEntity)->m_pedIK.GetComponentPosition(TargetPos, PED_MID);
	} else if (TheCamera.pTargetEntity->IsVehicle()) {
		if (((CVehicle *)TheCamera.pTargetEntity)->pDriver &&
			((CVehicle *)TheCamera.pTargetEntity)->pDriver->IsPlayer())
			((CVehicle *)TheCamera.pTargetEntity)->pDriver->m_pedIK.GetComponentPosition(TargetPos, PED_MID);
		else
			TargetPos = EntityPos(TheCamera.pTargetEntity);
	} else
		return false;

	if (nUsingWhichCamera == ARRESTCAM_OVERSHOULDER && pStoredCopPed) {
		foundPos = GetLookOverShoulderPos(TheCamera.pTargetEntity, pStoredCopPed, TargetPos, CamSource);
		float newZ = Source.z + ARRESTCAM_S_ROTATION_UP * CTimer::GetTimeStep();
		if (newZ < CamSource.z)
			CamSource.z = newZ;
	} else if (nUsingWhichCamera >= ARRESTCAM_ALONGGROUND_RIGHT && nUsingWhichCamera <= ARRESTCAM_ALONGGROUND_LEFT_UP) {
		CamSource = Source;
		Front = TargetPos - Source;
		Front.Normalise();
		Up = CVector(0.0f, 0.0f, 1.0f);
		CVector Right = CrossProduct(Front, Up);
		Right.Normalise();
		if (nUsingWhichCamera == ARRESTCAM_ALONGGROUND_LEFT || nUsingWhichCamera == ARRESTCAM_ALONGGROUND_LEFT_UP)
			Right *= -1.0f;
		if (CWorld::TestSphereAgainstWorld(Source + Right * 0.5f, 0.4f, TheCamera.pTargetEntity, true, true, false,
				true, false, true, false, false) == nil) {
			foundPos = true;
			CamSource += CTimer::GetTimeStep() * (ARRESTCAM_ROTATION_SPEED * Right);
			if (nUsingWhichCamera == ARRESTCAM_ALONGGROUND_RIGHT_UP ||
				nUsingWhichCamera == ARRESTCAM_ALONGGROUND_LEFT_UP) {
				CamSource.z += ARRESTCAM_ROTATION_UP * CTimer::GetTimeStep();
			} else {
				bool found = false;
				float ground = CWorld::FindGroundZFor3DCoord(CamSource.x, CamSource.y, CamSource.z, &found);
				if (found)
					CamSource.z = ground + ARRESTDIST_ABOVE_GROUND;
			}
		}
	} else if (nUsingWhichCamera == ARRESTCAM_LAMPPOST) {
		CamSource = Source;
		Front = TargetPos - CamSource;
		Front.z = 0.0f;
		Front.Normalise();
		Up = CVector(0.0f, 0.0f, 1.0f);
		CVector Right = CrossProduct(Front, Up);
		Right.Normalise();
		Front = TargetPos - CamSource + ARRESTCAM_LAMPPOST_ROTATEDIST * Right;
		Front.z = 0.0f;
		Front.Normalise();
		if (CWorld::TestSphereAgainstWorld(CamSource + Front * 0.5f, 0.4f, TheCamera.pTargetEntity, true, true, false,
				true, false, true, false, false) == nil) {
			foundPos = true;
			CamSource += CTimer::GetTimeStep() * (ARRESTCAM_LAMPPOST_TRANSLATE * Front);
		}
	}

	if (foundPos) {
		Source = CamSource;
		CVector OrigSource = Source;
		TheCamera.AvoidTheGeometry(OrigSource, TargetPos, Source, FOV);
		Front = TargetPos - Source;
		Front.Normalise();
		Up = CVector(0.0f, 0.0f, 1.0f);
		CVector Right = CrossProduct(Front, Up);
		Right.Normalise();
		Up = CrossProduct(Right, Front);
	} else {
		CVector OrigSource = Source;
		TheCamera.AvoidTheGeometry(OrigSource, TargetPos, Source, FOV);
	}
	return true;
}

// 2809b0
bool
CCam::ProcessArrestCamTwo()
{
	CPed *player = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	//! MAYBE: a variable of its own is needed for the match
	float Dist = 11.5f;

	if (ResetStatics) {
		ResetStatics = false;

		CVector TargetCoors, Delta, OtherSource;
		if (&TheCamera.Cams[TheCamera.ActiveCam] == this)
			OtherSource = TheCamera.Cams[(uint32)(TheCamera.ActiveCam + 1) % 2].Source;
		else
			OtherSource = TheCamera.Cams[TheCamera.ActiveCam].Source;

		for (int i = 0; i <= 1; i++) {
			FOV = 60.0f;
			int Dir = i == 0 ? 1 : -1;
			TargetCoors = player->GetPosition();
			Delta = TargetCoors - OtherSource;
			float angle = CGeneral::GetATanOfXY(Delta.x, Delta.y);
			Beta = angle;
			float BetaOffset = DEGTORAD(Dir * 80);
			Source = TargetCoors + Dist * CVector(Cos(Beta + BetaOffset), Sin(Beta + BetaOffset), 0.0f);

			CVector ToCamera = Source - TargetCoors;
			ToCamera.Normalise();
			TargetCoors.x += ToCamera.x * 0.4f;
			TargetCoors.y += ToCamera.y * 0.4f;
			if (CWorld::GetIsLineOfSightClear(Source, TargetCoors, true, true, false, true, false, true, true, false)) {
				TargetCoors.x -= ToCamera.x * 0.8f;
				TargetCoors.y -= ToCamera.y * 0.8f;
				TargetCoors.z += 2.2f;
				Source.z += 5.5f;
				m_cvecTargetCoorsForFudgeInter = TargetCoors;
				Front = TargetCoors - Source;
				ResetStatics = false;
				GetVectorsReadyForRsl();
				return true;
			}
		}
		return false;
	}
	return true;
}

// 280e28
void
CCam::Process_AimWeapon(const CVector &cameraTarget, float, float, float)
{
	static CVector LockPos(0.0f, 0.0f, 0.0f);

	if (!CamTargetEntity->IsPed() || !((CPed *)CamTargetEntity)->IsPlayer())
		return;

	CPed *player = (CPed *)CamTargetEntity;
	CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(player->GetWeapon()->m_eWeaponType);
	int melee = player->GetWeapon()->IsTypeMelee() ? 1 : 0;
	float TargetFOV = DEFAULT_FOV;
	if (player->GetWeapon()->m_eWeaponType == WEAPONTYPE_RUGER || player->GetWeapon()->m_eWeaponType == WEAPONTYPE_M4)
		TargetFOV = AIMWEAPON_RIFLE_FOV;

	if (TheCamera.m_uiTransitionState == 0) {
		if (ResetStatics)
			FOV = TargetFOV;
		else if (FOV + AIMWEAPON_FOV_SPEED * CTimer::GetTimeStep() < TargetFOV)
			FOV += AIMWEAPON_FOV_SPEED * CTimer::GetTimeStep();
		else if (FOV - AIMWEAPON_FOV_SPEED * CTimer::GetTimeStep() > TargetFOV)
			FOV -= AIMWEAPON_FOV_SPEED * CTimer::GetTimeStep();
		else
			FOV = TargetFOV;
	}

	float AlphaOffset, BetaOffset;
	if (weaponInfo->m_eWeaponFire == 0) {
		static float MeleeAlpha = AIMWEAPON_MELEE_ALPHA;
		static float MeleeBeta = AIMWEAPON_MELEE_BETA;
		float TargetAlpha = AIMWEAPON_MELEE_ALPHA;
		float TargetBeta = AIMWEAPON_MELEE_BETA;
		if (ResetStatics) {
			MeleeAlpha = TargetAlpha;
			MeleeBeta = TargetBeta;
			gAimWeaponMeleeZ = 0.0f;
		} else if (TheCamera.m_uiTransitionState == 0) {
			float f = Pow(AIMWEAPON_MELEE_DAMPING, CTimer::GetTimeStep());
			MeleeAlpha = f * MeleeAlpha + (1.0f - f) * TargetAlpha;
			MeleeBeta = f * MeleeBeta + (1.0f - f) * TargetBeta;
			gAimWeaponMeleeZ = f * gAimWeaponMeleeZ;
		}
		AlphaOffset = MeleeAlpha;
		BetaOffset = MeleeBeta;
		AlphaOffset = DEGTORAD(AlphaOffset);
		BetaOffset = DEGTORAD(BetaOffset);
	} else {
		float HalfFOV = DEGTORAD(FOV) * 0.5f;
		float offset = (TheCamera.m_f3rdPersonCHairMultX - 0.5f) * 2.0f;
		BetaOffset = Atan(offset * Tan(HalfFOV));
		offset = (0.5f - TheCamera.m_f3rdPersonCHairMultY) * 2.0f;
		float aspect = CDraw::GetAspectRatio();
		float tangent = Tan(HalfFOV);
		float invAspect = 1.0f / aspect;
		AlphaOffset = Atan(offset * invAspect * tangent);
		gAimWeaponMeleeZ = 0.0f;
	}

	if (ResetStatics) {
		Rotating = false;
		m_bCollisionChecksOn = true;
		gAimWeaponStarted = 1;
		gAimWeaponTimer = 60000;
		gAimWeaponHeight = -1001.0f;
		gAimWeaponCounter = 0;
		AlphaSpeed = 0.0f;
		BetaSpeed = 0.0f;
		Alpha = gAimCamData[melee].alphaStart;
		if (player->m_pPointGunAt == nil)
			Beta = player->m_fRotationCur - HALFPI + BetaOffset;
	}

	CVector unused1; //! GUESS: unused, inferred from the size of the frame
	CVector TargetCoors = cameraTarget;
	CVector unused2(0.0f, 0.0f, 0.0f);
	float HeightDiff = cameraTarget.z;
	TargetCoors = GetFreeAimPositionAbovePlayer(player);
	HeightDiff = TargetCoors.z - HeightDiff;

	if (player->m_pPointGunAt) {
		CVector AimPos(0.0f, 0.0f, 0.0f);
		if (player->m_pPointGunAt->IsPed() && weaponInfo->m_eWeaponFire != 0)
			((CPed *)player->m_pPointGunAt)->m_pedIK.GetComponentPosition(AimPos, PED_MID);
		else
			AimPos = player->m_pPointGunAt->GetPosition();
		if (weaponInfo->m_eWeaponFire == 0)
			AimPos.z += AIMWEAPON_MELEE_TARGETZ * HeightDiff;

		if (player->GetPedState() == PED_AIM_GUN && player->m_pPointGunAt->Is6()) {
			if (ResetStatics)
				LockPos = AimPos;
			else {
				float f = Pow(AIMWEAPON_LOCK_DAMPING_AIM, CTimer::GetTimeStep());
				LockPos = f * LockPos + (1.0f - f) * AimPos;
			}
		} else if (ResetStatics || player->GetPedState() != PED_FIGHT)
			LockPos = AimPos;
		else {
			float f = Pow(AIMWEAPON_LOCK_DAMPING_FIGHT, CTimer::GetTimeStep());
			LockPos = f * LockPos + (1.0f - f) * AimPos;
		}
	}

	if (player->m_pPointGunAt) {
		CVector ToTarget = LockPos - TargetCoors;
		float TargetBeta = ToTarget.Heading();
		TargetBeta -= HALFPI;
		float TargetAlpha = 0.0f;
		TargetAlpha = Atan2(ToTarget.z, ToTarget.Magnitude2D());
		if (weaponInfo->m_eWeaponFire == 0)
			TargetAlpha *= Cos(BetaOffset);
		else {
			CVector ToSource = TargetCoors - Source;
			CVector unused3, unused4, unused5, unused6; //! GUESS: unused, inferred from the size of the frame
			float Dist = ToTarget.Magnitude();
			float ratio = Min(ToSource.Magnitude(), gAimCamData[melee].distBase) + Dist;
			ratio /= Dist;
			AlphaOffset *= ratio;
			BetaOffset *= ratio;
		}
		if (player != FindPlayerPed() || !FindPlayerPed()->m_bFreeAim) {
			TargetBeta += BetaOffset;
			TargetAlpha -= AlphaOffset;
		}
		if (TargetAlpha < -PI)
			TargetAlpha += TWOPI;
		else if (TargetAlpha > PI)
			TargetAlpha -= TWOPI;

		float Speed = AIMWEAPON_LOCK_SPEED * CTimer::GetTimeStep();
		if (ResetStatics)
			Speed = 1000.0f;

		float Delta = TargetAlpha - Alpha;
		if (Abs(Delta) < Speed)
			Alpha = TargetAlpha;
		else if (Delta < 0.0f)
			Alpha -= Speed;
		else
			Alpha += Speed;

		if (TargetBeta - Beta > PI)
			TargetBeta -= TWOPI;
		else if (TargetBeta - Beta < -PI)
			TargetBeta += TWOPI;
		Delta = TargetBeta - Beta;
		if (Abs(Delta) < Speed)
			Beta = TargetBeta;
		else if (Delta < 0.0f)
			Beta -= Speed;
		else
			Beta += Speed;
		AlphaSpeed = 0.0f;
		BetaSpeed = 0.0f;
	} else {
		float LookLeftRight = -CPad::GetPad(0)->SniperModeLookLeftRight();
		float LookUpDown = CPad::GetPad(0)->SniperModeLookUpDown();
		float BetaInput = AIMWEAPON_STICK_SENS * AIMWEAPON_STICK_SENS * Abs(LookLeftRight) * LookLeftRight;
		float AlphaInput = AIMWEAPON_STICK_SENS * AIMWEAPON_STICK_SENS * Abs(LookUpDown) * LookUpDown;
		BetaInput *= 1.0f / 14.0f / 80.0f;
		AlphaInput *= Quotient(Quotient(0.6f, 14.0f), 80.0f);
		BetaInput *= FOV;
		AlphaInput *= FOV;
		float AlphaSpeedInput = AlphaInput * CTimer::GetTimeStep();
		float BetaSpeedInput = BetaInput * CTimer::GetTimeStep();
		float Damping = AIMWEAPON_STICK_DAMPING;
		if (Abs(LookLeftRight) < 2.0f && Abs(LookUpDown) < 2.0f)
			Damping = AIMWEAPON_STICK_DAMPING_NOINPUT;
		Damping = Pow(Damping, CTimer::GetTimeStep());
		float NewBetaSpeed = Damping * BetaSpeed + (1.0f - Damping) * BetaSpeedInput;
		BetaSpeed = NewBetaSpeed;
		float NewAlphaSpeed = Damping * AlphaSpeed + (1.0f - Damping) * AlphaSpeedInput;
		AlphaSpeed = NewAlphaSpeed;
		gAimWeaponHeight = -1001.0f;
		Beta += NewBetaSpeed;
		Alpha += NewAlphaSpeed;
	}

	Beta = CGeneral::LimitRadianAngle(Beta);
	if (Beta < 0.0f)
		Beta += TWOPI;
	if (!FindPlayerPed()->m_bFreeAim) {
		if (Alpha > gAimCamData[melee].alphaMax)
			Alpha = gAimCamData[melee].alphaMax;
		else if (Alpha < -gAimCamData[melee].alphaMin)
			Alpha = -gAimCamData[melee].alphaMin;
	}

	float Dist = gAimCamData[melee].distBase;
	if (Alpha > 0.0f) {
		float DistAlpha = gAimCamData[melee].alphaMult * Alpha;
		Dist += gAimCamData[melee].distAlpha * Cos(MinOp(DistAlpha, HALFPI));
	} else
		Dist += gAimCamData[melee].distAlpha * Cos(Alpha);

	Front = CVector(-Cos(Beta) * Cos(Alpha), -Sin(Beta) * Cos(Alpha), Sin(Alpha));
	Source = TargetCoors - Dist * Front;
	m_cvecTargetCoorsForFudgeInter = TargetCoors;

	CColPoint colPoint;
	CEntity *entity = nil;
	CWorld::pIgnoreEntity = CamTargetEntity;
	if (CWorld::ProcessLineOfSight(
			TargetCoors, Source, colPoint, entity, true, true, true, true, false, false, true, false, false)) {
		float PointDist = (TargetCoors - colPoint.GetPoint()).Magnitude();
		float DistBehind = Dist - PointDist;
		if (entity->IsPed() && DistBehind > 0.2125f) {
			CWorld::pIgnoreEntity = entity;
			if (CWorld::ProcessLineOfSight(colPoint.GetPoint(), Source, colPoint, entity, true, true, true, true, false,
					false, true, false, false)) {
				PointDist = (TargetCoors - colPoint.GetPoint()).Magnitude();
				Source = colPoint.GetPoint();
				if (PointDist < 0.41250002f)
					RslCameraSetNearClipPlane(Scene.camera, Max(0.05f, PointDist - 0.3f));
			} else
				RslCameraSetNearClipPlane(Scene.camera, MinOp(DistBehind - 0.35f, 0.9f));
		} else {
			Source = colPoint.GetPoint();
			if (PointDist < 0.41250002f)
				RslCameraSetNearClipPlane(Scene.camera, Max(0.05f, PointDist - 0.3f));
		}
		CVector Normal = colPoint.GetNormal();
		Normal.Normalise();
		if (DotProduct(Normal, colPoint.GetNormal()) < 0.0f) {
			Normal *= 0.11f;
			Source += Normal;
		}
	}
	CWorld::pIgnoreEntity = nil;

	float ViewPlaneSize = Tan(DEGTORAD(FOV) * 0.5f);
	ViewPlaneSize *= CMenuManager::m_PrefsUseWideScreen ? 16.0f / 9.0f : 4.0f / 3.0f;
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	ClampSourceInArea();
	FixSourceAboveWaterLevel(cameraTarget);
	ShrinkCamUntilItFits(0.1f);
	CVector unused4; //! GUESS: unused, inferred from the size of the frame
	Front = TargetCoors - Source;
	GetVectorsReadyForRsl();
	MakePedsCloseToCamVanish();
	ResetStatics = false;
}

struct FollowCamData // 0x3C, names ours
{
	float heightOver; // 0x00
	float distBase;  // 0x04
	float alphaOver; // 0x08
	float distMin;  // 0x0C
	float distMax;  // 0x10
	float alphaDamping; // 0x14
	float alphaMaxSpeed; // 0x18
	float unk_1C;
	float stickDamping; // 0x20
	float stickMaxSpeed; // 0x24
	float betaSpeed; // 0x28
	float betaMaxSpeed; // 0x2C
	float stickMult; // 0x30
	float alphaMax;  // 0x34
	float alphaMin;  // 0x38
};
FollowCamData gFollowPedData[3] = { // 0x3936d0, [0] outside, [1] inside
	{ 0.6f, 2.0f, 0.15f, 2.0f, 4.0f, 0.8f, 0.1f, 0.5f, 0.8f, 0.1f, 0.1f, 0.02f, 1.0f, DEGTORAD(45.0f),
		DEGTORAD(85.0f) },
	{ 0.6f, 1.6f, 0.15f, 2.0f, 3.0f, 0.9f, 0.1f, 1.0f, 0.8f, 0.1f, 0.3f, 0.03f, 1.0f, DEGTORAD(45.0f),
		DEGTORAD(45.0f) },
	{ 0.6f, 2.0f, 0.15f, 2.0f, 4.0f, 0.8f, 0.1f, 0.5f, 0.8f, 0.1f, 0.1f, 0.02f, 1.0f, DEGTORAD(45.0f), DEGTORAD(85.0f) }
};
FollowCamData gFollowCarData[8] = { // 0x393788
	{ 1.3f, 1.0f, 0.4f, 10.0f, 15.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.8f, DEGTORAD(45.0f),
		DEGTORAD(89.0f) },
	{ 1.3f, 1.0f, 0.4f, 10.0f, 15.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.8f, -0.18f, 0.7f },
	{ 1.1f, 1.0f, 0.1f, 10.0f, 11.0f, 0.5f, 1.0f, 1.0f, 0.85f, 0.2f, 0.075f, 0.05f, 0.75f, DEGTORAD(45.0f),
		DEGTORAD(89.0f) },
	{ 1.1f, 1.0f, 0.2f, 10.0f, 15.0f, 0.05f, 0.05f, 0.0f, 0.9f, 0.05f, 0.01f, 0.05f, 1.0f, DEGTORAD(10.0f),
		DEGTORAD(70.0f) },
	{ 1.1f, 3.5f, 0.2f, 10.0f, 25.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(89.0f),
		DEGTORAD(89.0f) },
	{ 0.9f, 1.0f, 0.1f, 10.0f, 15.0f, 0.5f, 1.0f, 0.0f, 0.9f, 0.05f, 0.005f, 0.05f, 1.0f, -0.2f, DEGTORAD(70.0f) },
	{ 1.1f, 1.0f, 0.2f, 10.0f, 5.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(45.0f),
		DEGTORAD(89.0f) },
	{ 1.1f, 1.0f, 0.2f, 10.0f, 5.0f, 0.5f, 1.0f, 1.0f, 0.75f, 0.1f, 0.005f, 0.2f, 1.0f, DEGTORAD(20.0f),
		DEGTORAD(70.0f) }
};
const float ZmOneAlphaOffset[] = { 0.12f, 0.08f, 0.15f, 0.08f, 0.08f };  // 0x393640
const float ZmTwoAlphaOffset[] = { 0.1f, 0.08f, 0.3f, 0.08f, 0.08f };  // 0x393658
const float ZmThreeAlphaOffset[] = { 0.065f, 0.05f, 0.15f, 0.06f, 0.08f }; // 0x393670

// names ours, except gForceCamBehindPlayer
float gFollowPedLastDist = 0.0f;  // 3d6e60
float gFollowPedSourceDist = 1000.0f;  // 3d6e64
float FOLLOWCAR_FOV_SPEED_START = 0.4f;  // 3d6e94
float FOLLOWCAR_FOV_DAMPING = 0.98f;  // 3d6e98
bool gFollowPedGoBehind = false;  // 3d6e9c
bool gForceCamBehindPlayer = false;  // 3d6ea0
float gFollowPedAvoidBeta = 0.0f;  // 3d6ea4
int32 gFollowPedAvoidTimer = 0;   // 3d6ea8
float gFollowPedLastAlpha = -9999.0f;  // 3d6eac
float gFollowPedLastBeta = -9999.0f;  // 3d6eb0
float FOLLOWPED_BEHIND_BETASPEED = 1.0f; // 3d6eb4
float FOLLOWPED_BEHIND_BETAMAX = 2.0f;  // 3d6eb8
float FOLLOWCAR_ALPHAOVER_MULT = 0.3f;  // 3d6ebc
float FOLLOWCAR_BACK_MARGIN = 1.5f;  // 3d6ec0
float FOLLOWCAR_SIDE_MARGIN = 1.2f;  // 3d6ec4
float FOLLOWCAR_GROUND_MULT = 1.2f;  // 3d6ec8
float FOLLOWCAR_BETA_EPS = 0.0001f;  // 3d6ecc
float FOLLOWCAR_ALPHA_RETURN = 0.075f;  // 3d6ed0
float FOLLOWCAR_ALPHA_EPS = 0.0001f;  // 3d6ed4
float gFollowCarLastAlpha = -9999.0f;  // 3d6ed8
float gFollowCarLastBeta = -9999.0f;  // 3d6edc
float FOLLOWCAR_ALPHA_SNAP = 0.0001f;  // 3d6ee0
float FOLLOWCAR_BETA_SNAP = 0.0001f;  // 3d6ee4
float gFollowCarSpeed = 0.0f;   // 3d6ee8
float FOLLOWCAR_HELI_HEIGHT = 0.6f;  // 3d6d48
float FOLLOWCAR_VIEWPLANE_MULT = 1.1f;  // 3d6dd0

CVehicle *FindPlayerTrain(); // 107318
// 281e90
void
CCam::Process_FollowPed_SA(const CVector &cameraTarget, float, float, float)
{
	if (!CamTargetEntity->IsPed() || !((CPed *)CamTargetEntity)->IsPlayer())
		return;

	if (CGame::currArea == 1) {
		RslCameraSetNearClipPlane(Scene.camera, 0.3f);
		RslCameraSetFarClipPlane(Scene.camera, 1000.0f);
	}

	CColPoint colPoint;
	CVector TargetCoors = cameraTarget;
	CPed *player = (CPed *)CamTargetEntity;
	CEntity *entity = nil;
	CPad *pad = CPad::GetPad(0);

	if (gForceCamBehindPlayer) {
		gForceCamBehindPlayer = false;
		gFollowPedAvoidBeta = 0.0f;
	}

	bool Blocked;
	bool StickMoved = false;
	if (pad->NewState.LeftShoulder1 ||
		(int16)Abs(pad->NewState.RightStickX) + (int16)Abs(pad->NewState.RightStickY) > 0)
		StickMoved = true;
	bool Moving = player->m_vecMoveSpeed.Magnitude() > 0.0f ? true : false;

	if (!StickMoved && gFollowPedAvoidTimer == 0) {
		int hits = 0;
		CVector Point = TargetCoors;
		Point -= 0.3f * Front;
		CVector Right = CrossProduct(Up, Front);
		Right.Normalise();
		Right *= 0.17f;
		Point -= Right + Right;
		for (int i = 0; i != 5; i++) {
			if (CWorld::ProcessLineOfSight(
					Point, Source, colPoint, entity, true, false, false, false, false, false, false, false, false)) {
				CVector Dist = Source - colPoint.GetPoint();
				bool Far = Dist.Magnitude() > RslCameraGetNearClipPlane(Scene.camera) ? true : false;
				if (Far) {
					if (Moving)
						gFollowPedAvoidBeta += (i - 2) * 0.03f;
					hits++;
				}
			}
			Point += Right;
		}
		Blocked = hits == 5;
	} else
		Blocked = true;

	if (gFollowPedAvoidTimer)
		gFollowPedAvoidTimer--;
	if (Blocked)
		gFollowPedAvoidBeta = 0.0f;
	else {
		Beta += gFollowPedAvoidBeta;
		gFollowPedAvoidBeta *= 0.95f;
	}

	int area = CGame::currArea != 0 ? 1 : 0;
	float Dist = TheCamera.m_fPedZoomValueSmooth + gFollowPedData[area].distBase;
	float DistMin = gFollowPedData[area].distMin;
	float DistMax = gFollowPedData[area].distMax;
	float AlphaMax = gFollowPedData[area].alphaMax;
	float AlphaMin = gFollowPedData[area].alphaMin;
	float BaseDist = TheCamera.m_fPedZoomValueSmooth + gFollowPedData[area].distBase;
	if (gFollowPedLastDist < Dist)
		DistMin = Dist;
	gFollowPedLastDist = Dist;
	float AlphaOver = gFollowPedData[area].alphaOver;
	if (TheCamera.PedZoomIndicator == 1.0f)
		AlphaOver += m_fTargetZoomOneZExtra;
	else if (TheCamera.PedZoomIndicator == 2.0f)
		AlphaOver += m_fTargetZoomTwoZExtra;
	else if (TheCamera.PedZoomIndicator == 3.0f)
		AlphaOver += m_fTargetZoomThreeZExtra;

	float WeaponMult = 0.0f;
	float StandMult = 0.0f;
	if (TheCamera.m_uiTransitionState == 0) {
		float TargetFOV = DEFAULT_FOV;
		if (ResetStatics)
			FOV = TargetFOV;
		else if (FOV + AIMWEAPON_FOV_SPEED * CTimer::GetTimeStep() < TargetFOV)
			FOV += AIMWEAPON_FOV_SPEED * CTimer::GetTimeStep();
		else if (FOV - AIMWEAPON_FOV_SPEED * CTimer::GetTimeStep() > TargetFOV)
			FOV -= AIMWEAPON_FOV_SPEED * CTimer::GetTimeStep();
		else
			FOV = TargetFOV;
	}

	TargetCoors.z += gFollowPedData[area].heightOver;
	DistMax = Max(BaseDist, DistMax);

	if (ResetStatics || TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront) {
		Rotating = false;
		gFollowPedGoBehind = false;
		gFollowPedSourceDist = 1000.0f;
		m_bCollisionChecksOn = true;
		if (!TheCamera.m_bJustCameOutOfGarage) {
			Beta = Atan2(-player->fx, player->fy) - HALFPI;
			if (TheCamera.m_bCamDirectlyInFront)
				Beta += PI;
		}
		BetaSpeed = 0.0f;
		AlphaSpeed = 0.0f;
		Distance = 1000.0f;
		if (!TheCamera.m_bJustCameOutOfGarage)
			Alpha = 0.0f;
		Front = CVector(-Cos(Beta) * Cos(Alpha), -Sin(Beta) * Cos(Alpha), Sin(Alpha));
		unk_220[0] = TargetCoors - DistMax * Front;
		unk_260[0] = CTimer::GetTimeInMilliseconds();
		unk_220[1] = TargetCoors - BaseDist * Front;
		unk_270 = 0;
		if (!TheCamera.m_bJustCameOutOfGarage)
			Alpha = -AlphaOver;
	}

	Front = TargetCoors - unk_220[0];
	Front.Normalise();
	float Length = (TargetCoors - unk_220[1]).Magnitude();
	if (Length < BaseDist && gFollowPedData[area].distMin < BaseDist)
		Dist = Max(DistMin, Length);

	float BetaRate = 0.0f;
	float Change = 0.0f;
	float BetaMax = 0.0f;
	float TargetBeta = Atan2(-Front.x, Front.y) - HALFPI;
	if (TargetBeta < -PI)
		TargetBeta += TWOPI;
	float PlayerBeta = Atan2(-player->fx, player->fy) - HALFPI;
	if (PlayerBeta - TargetBeta > PI)
		PlayerBeta -= TWOPI;
	else if (PlayerBeta - TargetBeta < -PI)
		PlayerBeta += TWOPI;

	CPed *ped = (CPed *)CamTargetEntity;
	if (CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType)->m_eWeaponFire == 1 ||
		ped->GetWeapon()->m_eWeaponType == 31) {
		if (ped->GetWeapon()->IsType2Handed() && CPad::GetPad(0)->GetWeapon()) {
			gFollowPedGoBehind = true;
			WeaponMult = 2.5f;
		}
	}

	if (pad->ForceCameraBehindPlayer()) {
		gFollowPedGoBehind = true;
	} else {
		if (gFollowPedGoBehind) {
			if (player->m_vecMoveSpeed.MagnitudeSqr() > 0.001f)
				gFollowPedGoBehind = false;
			else if (Abs(PlayerBeta - TargetBeta) < 0.01f)
				gFollowPedGoBehind = false;
		}
	}

	float TargetAlpha = Asin(MaxA(-1.0f, MinA(1.0f, Front.z)));
	if (Abs(PlayerBeta - TargetBeta) > HALFPI && player->m_vecMoveSpeed.MagnitudeSqr() > 0.002f) {
		float Limit = Abs(PlayerBeta - TargetBeta) - HALFPI;
		Limit = Min(1.0f, Limit * (1.0f / (HALFPI - DEGTORAD(15.0f))));
		Limit = HALFPI - Limit * (HALFPI - DEGTORAD(20.0f));
		float f = Pow(0.9f, CTimer::GetTimeStep());
		if (TargetAlpha > Limit)
			TargetAlpha = f * TargetAlpha + (1.0f - f) * Limit;
		else if (TargetAlpha < -Limit)
			TargetAlpha = f * TargetAlpha - (1.0f - f) * Limit;
	}

	if (Abs(PlayerBeta - TargetBeta) < DEGTORAD(170.0f) || gFollowPedGoBehind || WeaponMult != 0.0f) {
		BetaRate = gFollowPedData[area].betaSpeed * CTimer::GetTimeStep();
		BetaMax = gFollowPedData[area].betaMaxSpeed * CTimer::GetTimeStep();
		if (gFollowPedGoBehind || WeaponMult != 0.0f) {
			BetaRate = Min(1.0f, BetaRate * FOLLOWPED_BEHIND_BETASPEED);
			BetaMax *= FOLLOWPED_BEHIND_BETAMAX;
			if (WeaponMult != 0.0f) {
				BetaRate *= WeaponMult;
				BetaMax *= WeaponMult;
			}
		} else if (player->m_pCurrentPhysSurface)
			BetaRate = Min(
				1.0f, (player->m_vecMoveSpeed - player->m_pCurrentPhysSurface->m_vecMoveSpeed).Magnitude() * BetaRate);
		else
			BetaRate = MinA(1.0f, player->m_vecMoveSpeed.Magnitude() * BetaRate);
		Change = BetaRate * (PlayerBeta - TargetBeta);
		if (Change > BetaMax)
			Change = BetaMax;
		else if (Change < -BetaMax)
			Change = -BetaMax;
	}
	TargetBeta += Change;
	if (TargetBeta > Beta + PI)
		TargetBeta -= TWOPI;
	else if (TargetBeta < Beta - PI)
		TargetBeta += TWOPI;
	Change = 0.0f;
	float TimeStep = MaxOp(CTimer::GetTimeStep(), 1.0f);
	float BetaInput = (TargetBeta - Beta) / TimeStep;

	if (StandMult != 0.0f || (gFollowPedGoBehind && player->bIsStanding)) {
		BetaRate = MinA(1.0f, BetaRate);
		BetaMax *= 4.0f;
		if (StandMult != 0.0f) {
			BetaRate *= StandMult;
			BetaMax *= StandMult;
		}
		Change = BetaRate * -TargetAlpha;
		if (Change > BetaMax)
			Change = BetaMax;
		else if (Change < -BetaMax)
			Change = -BetaMax;
	}
	TargetAlpha += Change;
	TargetAlpha -= AlphaOver;
	if (TargetAlpha > AlphaMax)
		TargetAlpha = AlphaMax;
	else if (TargetAlpha < -AlphaMin)
		TargetAlpha = -AlphaMin;

	Change = gFollowPedData[area].alphaDamping;
	float Damping = Pow(Change, CTimer::GetTimeStep());
	Change = (1.0f - Damping) * (TargetAlpha - Alpha);
	BetaMax = gFollowPedData[area].alphaMaxSpeed * CTimer::GetTimeStep();
	if (Change > BetaMax)
		Change = BetaMax;
	else if (Change < -BetaMax)
		Change = -BetaMax;

	float LookLeftRight = -pad->LookAroundLeftRight();
	float LookUpDown = pad->LookAroundUpDown();
	if (FindPlayerTrain()) {
		LookUpDown = 0.0f;
		LookLeftRight = 0.0f;
	}
	float LookLeftRightInput = AIMWEAPON_STICK_SENS * AIMWEAPON_STICK_SENS * Abs(LookLeftRight) * LookLeftRight;
	float LookUpDownInput = AIMWEAPON_STICK_SENS * AIMWEAPON_STICK_SENS * Abs(LookUpDown) * LookUpDown;
	LookLeftRightInput *= 1.0f / 14.0f / 80.0f;
	LookUpDownInput *= Quotient(Quotient(0.6f, 14.0f), 80.0f);
	LookLeftRight = LookLeftRightInput * FOV;
	LookUpDown = LookUpDownInput * FOV;
	float Change2 = gFollowPedData[area].stickDamping;
	BetaRate = Pow(Change2, CTimer::GetTimeStep());
	BetaInput += LookLeftRight;
	BetaMax = gFollowPedData[area].stickMaxSpeed;
	if (BetaInput > BetaMax)
		BetaInput = BetaMax;
	else if (BetaInput < -BetaMax)
		BetaInput = -BetaMax;
	BetaSpeed = BetaRate * BetaSpeed + (1.0f - BetaRate) * BetaInput;
	if (Abs(BetaSpeed) < 0.0001f)
		BetaSpeed = 0.0f;
	if (!Using3rdPersonMouseCam())
		Beta += BetaSpeed * CTimer::GetTimeStep();
	Beta = CGeneral::LimitRadianAngle(Beta);
	if (Beta < 0.0f)
		Beta += TWOPI;

	AlphaSpeed = BetaRate * LookUpDown + (1.0f - BetaRate) * AlphaSpeed;
	if (AlphaSpeed > BetaMax)
		AlphaSpeed = BetaMax;
	else if (AlphaSpeed < -BetaMax)
		AlphaSpeed = -BetaMax;
	if (Abs(AlphaSpeed) < 0.0001f)
		AlphaSpeed = 0.0f;
	TargetAlpha += AlphaSpeed * CTimer::GetTimeStep();
	if (!unk_2999d0())
		Alpha += Change;
	if (Alpha > AlphaMax) {
		Alpha = AlphaMax;
		AlphaSpeed = 0.0f;
	} else if (Alpha < -AlphaMin) {
		Alpha = -AlphaMin;
		AlphaSpeed = 0.0f;
	}

	if (Abs(gFollowPedLastAlpha - Alpha) < 0.0001f)
		Alpha = gFollowPedLastAlpha;
	gFollowPedLastAlpha = Alpha;
	if (Abs(gFollowPedLastBeta - Beta) < 0.0001f)
		Beta = gFollowPedLastBeta;
	gFollowPedLastBeta = Beta;

	Front = CVector(-Cos(Beta) * Cos(Alpha), -Sin(Beta) * Cos(Alpha), Sin(Alpha));
	GetVectorsReadyForRsl();
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	Source = TargetCoors - Dist * Front;
	TargetAlpha += AlphaOver;
	unk_220[0] =
		TargetCoors - DistMax * CVector(-Cos(Beta) * Cos(TargetAlpha), -Sin(Beta) * Cos(TargetAlpha), Sin(TargetAlpha));
	unk_220[1] =
		TargetCoors - Dist * CVector(-Cos(Beta) * Cos(TargetAlpha), -Sin(Beta) * Cos(TargetAlpha), Sin(TargetAlpha));
	m_cvecTargetCoorsForFudgeInter = TargetCoors;

	CWorld::pIgnoreEntity = CamTargetEntity;
	if (Blocked &&
		CWorld::ProcessLineOfSight(
			TargetCoors, Source, colPoint, entity, true, true, true, true, false, false, true, false, false)) {
		gFollowPedAvoidTimer = 2;
		if (CGame::currArea == 1) {
			CVector Dir = TargetCoors - Source;
			Dir.Normalise();
			//! GUESS: a factor that is 1 here, what it was is not known
			Dir *= 1.0f;
			Source += Dir;
		} else {
			float radius = CalculateBoundingSphereForCam();
			Source = colPoint.GetPoint();
			Source += (radius + 0.01f) * colPoint.GetNormal();
		}
		float PointDist = (TargetCoors - colPoint.GetPoint()).Magnitude();
		float DistBehind = Dist - PointDist;
		if (entity->IsPed() && DistBehind > 0.2125f) {
			CWorld::pIgnoreEntity = entity;
			if (CWorld::ProcessLineOfSight(colPoint.GetPoint(), Source, colPoint, entity, true, true, true, true, false,
					false, true, false, false)) {
				CVector Dir = TargetCoors - colPoint.GetPoint();
				Dir.Normalise();
				float PointDist = (TargetCoors - colPoint.GetPoint()).Magnitude();
				Source = colPoint.GetPoint();
				Source += 0.004f * Dir;
				if (PointDist < 0.41250002f)
					RslCameraSetNearClipPlane(Scene.camera, MaxF(PointDist - 0.3f, 0.05f));
			} else
				RslCameraSetNearClipPlane(Scene.camera, Min(0.9f, DistBehind - 0.35f));
		} else {
			CVector Dir = TargetCoors - colPoint.GetPoint();
			Dir.Normalise();
			Source = colPoint.GetPoint();
			Source += 0.004f * Dir;
			if (PointDist < 0.41250002f)
				RslCameraSetNearClipPlane(Scene.camera, MaxF(PointDist - 0.3f, 0.05f));
		}
	}

	CVector Dir = TargetCoors - Source;
	Dir.Normalise();
	CVector SourceDiff = TargetCoors - Source;
	float SourceDist = SourceDiff.Magnitude();
	CWorld::pIgnoreEntity = nil;
	float ViewPlaneSize = Tan(DEGTORAD(FOV) * 0.5f); // not used
	if (CMenuManager::m_PrefsUseWideScreen)
		ViewPlaneSize *= 16.0f / 9.0f;
	else
		ViewPlaneSize *= 4.0f / 3.0f;
	RslCameraGetNearClipPlane(Scene.camera);
	ClampSourceInArea();
	FixSourceAboveWaterLevel(cameraTarget);
	Front = TargetCoors - Source;
	GetVectorsReadyForRsl();
	SourceDist = (TargetCoors - Source).Magnitude();
	float MaxChange = CTimer::GetTimeStep() * 0.01f;
	if (SourceDist > gFollowPedSourceDist + Dist * MaxChange) {
	} else
		gFollowPedSourceDist = SourceDist;
	unk_2A0 = Source;
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	ResetStatics = false;
	if (CGame::currArea == 1) {
		RslCameraSetNearClipPlane(Scene.camera, 0.3f);
		RslCameraSetFarClipPlane(Scene.camera, 1000.0f);
	}
	DoGeometryAvoidance(TargetCoors, (EFrontResolve)(StickMoved ? 2 : 1));
	if (!CPad::GetPad(0)->GetLookBehindForPed())
		MakePedsCloseToCamVanish();
}

// 283eb8
void
CCam::Process_FollowCar_SA(const CVector &cameraTarget, float, float, float)
{
	if (!CamTargetEntity->IsVehicle())
		return;

	CVehicle *car = (CVehicle *)CamTargetEntity;
	CVector TargetCoors = cameraTarget;
	CPad *pad = CPad::GetPad(0);
	CColModel *colModel = CModelInfo::GetModelInfo(car->GetModelIndex())->GetColModel();

	int index = 0;
	if (car->GetModelIndex() == MI_RCBANDIT || ModelIndexOf(car) == (uint32)MI_RCBARON)
		index = 6;
	else if (car->GetModelIndex() == MI_RCRAIDER || car->GetModelIndex() == MI_RCGOBLIN)
		index = 7;
	else if (car->m_vehType == VEHICLE_TYPE_BIKE)
		index = 2;
	else if (car->m_vehType == VEHICLE_TYPE_BOAT)
		index = 5;
	if (car->GetModelIndex() == MI_FIRETRUCK)
		index = 1;

	int32 appearance = 0;
	float CarDist = TheCamera.CarZoomValueSmooth + gFollowCarData[index].distBase;
	TheCamera.GetArrPosForVehicleType((eVehicleAppearance)car->GetVehicleAppearance(), appearance);
	float AlphaOver = 0.0f;
	if (car->GetStatus() == STATUS_PLAYER_REMOTE)
		AlphaOver = ZmTwoAlphaOffset[appearance];
	else if (TheCamera.CarZoomIndicator == 1.0f)
		AlphaOver = ZmOneAlphaOffset[appearance];
	else if (TheCamera.CarZoomIndicator == 2.0f)
		AlphaOver = ZmTwoAlphaOffset[appearance];
	else if (TheCamera.CarZoomIndicator == 3.0f)
		AlphaOver = ZmThreeAlphaOffset[appearance];

	const CVector &colMin = colModel->boundingBox.min;
	float CarHeight = colModel->boundingBox.max.z;
	float CarLength = Abs(colModel->boundingBox.GetMin().y) * 2.0f;
	float DistMin = gFollowCarData[index].distMin * CarLength;
	float Dist = CarDist + CarLength;
	CarDist = Dist;
	if (car->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI && car->GetStatus() != STATUS_PLAYER_REMOTE)
		TargetCoors += CarHeight * (FOLLOWCAR_HELI_HEIGHT * car->GetUp());
	else {
		float Over = CarHeight * gFollowCarData[index].heightOver - gFollowCarData[index].alphaOver;
		if (Over > 0.0f) {
			TargetCoors.z += Over;
			Dist = CarDist + Over;
			AlphaOver += FOLLOWCAR_ALPHAOVER_MULT * Over / (CarDist + Over);
		}
	}

	float DistMax = gFollowCarData[index].distMax;
	if (TheCamera.CarZoomIndicator == 1.0f && (index == 0 || index == 2 || index == 1))
		DistMax *= 0.65f;
	CA_MIN_DISTANCE = 3.5f;
	CA_MAX_DISTANCE = Dist;
	DistMax = Max(Dist, DistMax);

	if (ResetStatics)
		FOV = DEFAULT_FOV;
	else {
		if (car->m_vehType == VEHICLE_TYPE_CAR || car->m_vehType == VEHICLE_TYPE_BIKE) {
			float FwdSpeed = DotProduct(car->m_vecMoveSpeed, car->GetForward());
			if (FwdSpeed > FOLLOWCAR_FOV_SPEED_START)
				FOV += (FwdSpeed - FOLLOWCAR_FOV_SPEED_START) * CTimer::GetTimeStep();
		}
		if (FOV > DEFAULT_FOV)
			FOV = (FOV - DEFAULT_FOV) * Pow(FOLLOWCAR_FOV_DAMPING, CTimer::GetTimeStep()) + DEFAULT_FOV;
		if (FOV > 100.0f)
			FOV = 100.0f;
		else if (FOV < DEFAULT_FOV)
			FOV = DEFAULT_FOV;
	}

	if (ResetStatics || TheCamera.m_bCamDirectlyBehind || TheCamera.m_bCamDirectlyInFront ||
		CPad::GetPad(0)->unk_172220()) {
		ResetStatics = false;
		Rotating = false;
		m_bCollisionChecksOn = true;
		if (!TheCamera.m_bJustCameOutOfGarage) {
			Alpha = 0.0f;
			Beta = Atan2(-car->fx, car->fy) - HALFPI;
			if (TheCamera.m_bCamDirectlyInFront)
				Beta += PI;
		}
		BetaSpeed = 0.0f;
		AlphaSpeed = 0.0f;
		Distance = 1000.0f;
		Front = CVector(-Cos(Beta) * Cos(Alpha), -Sin(Beta) * Cos(Alpha), Sin(Alpha));
		unk_220[0] = TargetCoors - DistMax * Front;
		unk_260[0] = CTimer::GetTimeInMilliseconds();
		unk_220[1] = TargetCoors - Dist * Front;
		unk_270 = 0;
		if (!TheCamera.m_bJustCameOutOfGarage)
			Alpha = -AlphaOver;
	}

	Front = TargetCoors - unk_220[0];
	Front.Normalise();
	float Length = (TargetCoors - unk_220[1]).Magnitude();
	float TargetBeta = Atan2(-Front.x, Front.y) - HALFPI;
	if (TargetBeta < -PI)
		TargetBeta += TWOPI;
	float CarBeta = 0.0f;
	if (car->m_vecMoveSpeed.Magnitude2D() > 0.02f)
		CarBeta = Atan2(-car->m_vecMoveSpeed.x, car->GetMoveSpeed().y) - HALFPI;
	else
		CarBeta = TargetBeta;
	if (CarBeta > TargetBeta + PI)
		CarBeta -= TWOPI;
	else if (CarBeta < TargetBeta - PI)
		CarBeta += TWOPI;

	float MaxSpeed = gFollowCarData[index].betaMaxSpeed * CTimer::GetTimeStep();
	float BetaRate = gFollowCarData[index].betaSpeed * CTimer::GetTimeStep();
	BetaRate = Min(1.0f, (car->m_vecMoveSpeed - DotProduct(Front, car->m_vecMoveSpeed) * Front).Magnitude() * BetaRate);
	float Change = BetaRate * (CarBeta - TargetBeta);
	if (Change > MaxSpeed)
		Change = MaxSpeed;
	else if (Change < -MaxSpeed)
		Change = -MaxSpeed;
	TargetBeta += Change;
	if (TargetBeta > Beta + PI)
		TargetBeta -= TWOPI;
	else if (TargetBeta < Beta - PI)
		TargetBeta += TWOPI;
	float BetaInput = (TargetBeta - Beta) / MaxF(CTimer::GetTimeStep(), 1.0f);

	float TargetAlpha = Asin(Max(-1.0f, MinOp(1.0f, Front.z)));
	if (Length < Dist && DistMin < Dist)
		Dist = Max(DistMin, Length);

	float AlphaMax = gFollowCarData[index].alphaMax;
	if (car->GetModelIndex() != MI_FIRETRUCK && car->m_vecMoveSpeed.MagnitudeSqr() < 0.2f * 0.2f &&
		(car->m_vehType != VEHICLE_TYPE_BIKE || ((CBike *)car)->m_nWheelsOnGround > 3) &&
		car->m_vehType != VEHICLE_TYPE_HELI &&
		(car->m_vehType != VEHICLE_TYPE_PLANE || ((CAutomobile *)car)->m_nWheelsOnGround != 0)) {
		CVector CarRight = CrossProduct(car->GetForward(), CVector(0.0f, 0.0f, 1.0f));
		CarRight.Normalise();
		CVector CarUp = CrossProduct(CarRight, car->GetForward());
		CarUp.Normalise();
		if (DotProduct(Front, CarUp) > 0.0f) {
			float Height = car->GetHeightAboveRoad() + (TargetCoors.z - car->GetPosition().z);
			float CornerAngle = Atan2(colModel->boundingBox.max.x, -colModel->boundingBox.GetMin().y);
			float Angle = Abs(Sin(Beta - (Atan2(-car->fx, car->fy) - HALFPI)));
			Angle = Asin(Angle);
			float EdgeDist;
			if (Angle > CornerAngle) {
				float c = Cos(Max(0.0f, HALFPI - Angle));
				EdgeDist = (colModel->boundingBox.max.x + FOLLOWCAR_SIDE_MARGIN) / c;
			} else {
				float c = Cos(Angle);
				EdgeDist = (FOLLOWCAR_BACK_MARGIN - colModel->boundingBox.GetMin().y) / c;
			}
			EdgeDist *= FOLLOWCAR_GROUND_MULT;
			float GroundAngle = Atan2(Height, EdgeDist);
			float FwdCos = Cos(Beta - (Atan2(-car->fx, car->fy) - HALFPI));
			AlphaMax = GroundAngle + FwdCos * Atan2(car->GetForward().z, car->GetForward().Magnitude2D());
			if (car->m_vehType == VEHICLE_TYPE_CAR && ((CAutomobile *)car)->m_nWheelsOnGround > 1 &&
				Abs(DotProduct(car->m_vecTurnSpeed, car->GetForward())) < 0.05f) {
				float SideCos = Cos(Beta - (Atan2(-car->fx, car->fy) - HALFPI) + HALFPI);
				AlphaMax += SideCos * Atan2(car->GetRight().z, car->GetRight().Magnitude2D());
			}
		}
	}

	TargetAlpha -= AlphaOver;
	if (TargetAlpha > AlphaMax)
		TargetAlpha = AlphaMax;
	else if (TargetAlpha < -gFollowCarData[index].alphaMin)
		TargetAlpha = -gFollowCarData[index].alphaMin;

	Change = gFollowCarData[index].alphaDamping;
	BetaRate = Pow(Change, CTimer::GetTimeStep());
	Change = (1.0f - BetaRate) * (TargetAlpha - Alpha);
	MaxSpeed = gFollowCarData[index].alphaMaxSpeed * CTimer::GetTimeStep();
	if (Change > MaxSpeed)
		Change = MaxSpeed;
	else if (Change < -MaxSpeed)
		Change = -MaxSpeed;

	float LookLeftRight = -pad->LookAroundLeftRight();
	float LookUpDown = pad->LookAroundUpDown();
	if (CPad::GetPad(0)->Mode == 4) {
		LookLeftRight = -pad->GetCarGunLeftRight(false);
		LookUpDown = pad->GetCarGunUpDown();
	}
	float LookLeftRightInput = AIMWEAPON_STICK_SENS * AIMWEAPON_STICK_SENS * Abs(LookLeftRight) * LookLeftRight;
	float LookUpDownInput = AIMWEAPON_STICK_SENS * AIMWEAPON_STICK_SENS * Abs(LookUpDown) * LookUpDown;
	LookLeftRightInput *= 1.0f / 14.0f / 80.0f;
	LookUpDownInput *= Quotient(Quotient(0.6f, 14.0f), 80.0f);
	LookLeftRight = LookLeftRightInput * FOV;
	LookUpDown = LookUpDownInput * FOV;
	if (DirectionWasLooking != LOOKING_FORWARD) {
		LookUpDown = 0.0f;
		LookLeftRight = 0.0f;
	}

	if ((index == 0 || index == 1) && Abs(float(pad->GetSteeringUpDown())) > 125.0f &&
		Abs(float(pad->GetSteeringLeftRight())) < 20.0f && car->pDriver && car->pDriver->GetPedState() == PED_DRIVING) {
		float Steer = pad->GetSteeringUpDown();
		float Input = AIMWEAPON_STICK_SENS * 0.5f * AIMWEAPON_STICK_SENS * Abs(Steer) * Steer;
		Input *= Quotient(Quotient(0.6f, 14.0f), 80.0f);
		Steer = Input * FOV;
		LookUpDown += Steer;
	} else if (index == 6 && Abs(float(pad->GetSteeringUpDown())) > 125.0f &&
		Abs(float(pad->GetSteeringLeftRight())) < 20.0f) {
		float Steer = pad->GetSteeringUpDown();
		float Input = AIMWEAPON_STICK_SENS * 0.5f * AIMWEAPON_STICK_SENS * Abs(Steer) * Steer;
		Input *= Quotient(Quotient(0.6f, 14.0f), 80.0f);
		Steer = Input * FOV;
		LookUpDown += Steer;
	}
	if (car->GetModelIndex() == MI_RHINO) {
		LookUpDown = 0.0f;
		LookLeftRight = 0.0f;
	}
	if (LookUpDown > 0.0f)
		LookUpDown *= 0.5f;
	LookLeftRight *= gFollowCarData[index].stickMult;
	LookUpDown *= gFollowCarData[index].stickMult;
	float Damping = gFollowCarData[index].stickDamping;
	BetaRate = Pow(Damping, CTimer::GetTimeStep());
	MaxSpeed = gFollowCarData[index].stickMaxSpeed;
	BetaInput += LookLeftRight;
	if (BetaInput > MaxSpeed)
		BetaInput = MaxSpeed;
	else if (BetaInput < -MaxSpeed)
		BetaInput = -MaxSpeed;
	BetaSpeed = BetaRate * BetaSpeed + (1.0f - BetaRate) * BetaInput;
	if (Abs(BetaSpeed) < FOLLOWCAR_BETA_EPS)
		BetaSpeed = 0.0f;
	Beta += BetaSpeed * CTimer::GetTimeStep();
	if (TheCamera.m_bJustCameOutOfGarage)
		Beta = CGeneral::GetATanOfXY(Front.x, Front.y) + PI;
	Beta = CGeneral::LimitRadianAngle(Beta);
	if (Beta < 0.0f)
		Beta += TWOPI;

	if (index < 3 && TargetAlpha < Alpha && Length >= Dist) {
		int wheels = 0;
		if (car->m_vehType == VEHICLE_TYPE_CAR)
			wheels = ((CAutomobile *)car)->m_nWheelsOnGround;
		else if (car->m_vehType == VEHICLE_TYPE_BIKE)
			wheels = ((CBike *)car)->m_nWheelsOnGround;
		if (wheels > 1)
			LookUpDown += (TargetAlpha - Alpha) * FOLLOWCAR_ALPHA_RETURN;
	}
	AlphaSpeed = BetaRate * AlphaSpeed + (1.0f - BetaRate) * LookUpDown;
	if (LookUpDown > 0.0f)
		MaxSpeed *= 0.5f;
	if (AlphaSpeed > MaxSpeed)
		AlphaSpeed = MaxSpeed;
	else if (AlphaSpeed < -MaxSpeed)
		AlphaSpeed = -MaxSpeed;
	if (Abs(AlphaSpeed) < FOLLOWCAR_ALPHA_EPS)
		AlphaSpeed = 0.0f;
	TargetAlpha += AlphaSpeed * CTimer::GetTimeStep();
	if (!unk_2999d0())
		Alpha += Change;
	if (Alpha > AlphaMax) {
		Alpha = AlphaMax;
		AlphaSpeed = 0.0f;
	} else if (Alpha < -gFollowCarData[index].alphaMin) {
		Alpha = -gFollowCarData[index].alphaMin;
		AlphaSpeed = 0.0f;
	}

	if (Abs(gFollowCarLastAlpha - Alpha) < FOLLOWCAR_ALPHA_SNAP)
		Alpha = gFollowCarLastAlpha;
	gFollowCarLastAlpha = Alpha;
	if (Abs(gFollowCarLastBeta - Beta) < FOLLOWCAR_BETA_SNAP)
		Beta = gFollowCarLastBeta;
	gFollowCarLastBeta = Beta;

	bool CheckVehicles = false;
	Front = CVector(-Cos(Beta) * Cos(Alpha), -Sin(Beta) * Cos(Alpha), Sin(Alpha));
	GetVectorsReadyForRsl();
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	Source = TargetCoors - Dist * Front;
	m_cvecTargetCoorsForFudgeInter = TargetCoors;
	unk_220[2] = unk_220[0];
	TargetAlpha += AlphaOver;
	unk_220[0] =
		TargetCoors - DistMax * CVector(-Cos(Beta) * Cos(TargetAlpha), -Sin(Beta) * Cos(TargetAlpha), Sin(TargetAlpha));
	unk_220[1] =
		TargetCoors - Dist * CVector(-Cos(Beta) * Cos(TargetAlpha), -Sin(Beta) * Cos(TargetAlpha), Sin(TargetAlpha));

	CColPoint colPoint;
	CEntity *entity = nil;
	float f = Pow(0.99f, CTimer::GetTimeStep());
	gFollowCarSpeed = f * gFollowCarSpeed + (1.0f - f) * car->m_vecMoveSpeed.Magnitude();
	if (gFollowCarSpeed < 0.1f)
		CheckVehicles = true;
	CWorld::pIgnoreEntity = CamTargetEntity;
	if (CWorld::ProcessLineOfSight(
			TargetCoors, Source, colPoint, entity, true, CheckVehicles, false, true, false, true, true, false, false)) {
		float PointDist = (TargetCoors - colPoint.GetPoint()).Magnitude();
		float DistBehind = Dist - PointDist;
		if (entity->IsPed() && DistBehind > 0.2125f) {
			if (CWorld::ProcessLineOfSight(colPoint.GetPoint(), Source, colPoint, entity, true, CheckVehicles, false,
					true, false, true, true, false, false)) {
				float PointDist = (TargetCoors - colPoint.GetPoint()).Magnitude();
				Source = colPoint.GetPoint();
				if (PointDist < 0.41250002f)
					RslCameraSetNearClipPlane(Scene.camera, Max(0.05f, PointDist - 0.3f));
			} else
				RslCameraSetNearClipPlane(Scene.camera, Min(0.9f, DistBehind - 0.35f));
		} else {
			Source = colPoint.GetPoint();
			if (PointDist < 0.41250002f)
				RslCameraSetNearClipPlane(Scene.camera, Max(0.05f, PointDist - 0.3f));
		}
	}
	CWorld::pIgnoreEntity = nil;

	int i = 0;
	float ViewPlaneWidth = Tan(DEGTORAD(FOV) * 0.5f);
	if (CMenuManager::m_PrefsUseWideScreen)
		ViewPlaneWidth *= FOLLOWCAR_VIEWPLANE_MULT * CDraw::GetAspectRatio();
	else
		ViewPlaneWidth *= FOLLOWCAR_VIEWPLANE_MULT * CDraw::GetAspectRatio();
	float Near = RslCameraGetNearClipPlane(Scene.camera);
	CVector CamToCol;
	CEntity *hit = CWorld::TestSphereAgainstWorld(
		Source + Near * Front, Near * ViewPlaneWidth, nil, true, true, false, true, false, true, false, false);
	while (hit) {
		CamToCol = gaTempSphereColPoints[0].point - Source;
		float frontDist = DotProduct(CamToCol, Front);
		CamToCol = CamToCol - frontDist * Front;
		float dist = Max(0.1f, MinOp(CamToCol.Magnitude() / ViewPlaneWidth, Near));
		if (dist < Near)
			RslCameraSetNearClipPlane(Scene.camera, dist);
		if (dist == 0.1f)
			Source = Source + 0.3f * (TargetCoors - Source);
		Near = RslCameraGetNearClipPlane(Scene.camera);
		float radius = Near * Tan(DEGTORAD(FOV) * 0.5f);
		hit = CWorld::TestSphereAgainstWorld(
			Source + Near * Front, radius, nil, true, true, false, true, false, true, false, false);
		if (++i > 5)
			hit = nil;
	}

	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	if (index == 5 && Source.z < 1.0f)
		Source.z = 1.0f;
	ClampSourceInArea();
	FixSourceAboveWaterLevel(cameraTarget);
	Front = TargetCoors - Source;
	GetVectorsReadyForRsl();
}

// 286000
void
CCam::ProcessPedsDeadBaby()
{
	CVector TargetCoors, CamPos, Right;

	if (TheCamera.pTargetEntity->IsPed()) {
		if (TheCamera.pTargetEntity->m_rslObject)
			GetPedMidPosition((CPed *)TheCamera.pTargetEntity, TargetCoors);
		else
			TargetCoors = EntityPos(TheCamera.pTargetEntity);
	} else if (TheCamera.pTargetEntity->IsVehicle()) {
		TargetCoors = EntityPos(TheCamera.pTargetEntity);
		TargetCoors.z += TheCamera.pTargetEntity->GetColModel()->boundingBox.max.z;
	} else
		return;

	if (ResetStatics) {
		TheCamera.m_uiTimeLastChange = CTimer::GetTimeInMilliseconds();
		CamPos = TargetCoors;
		CamPos.z += DEADCAM_HEIGHT_START;
		float WaterZ = 0.0f;
		if (CWaterLevel::GetWaterLevelNoWaves(CamPos.x, CamPos.y, CamPos.z, &WaterZ)) {
			if (CamPos.z < WaterZ + 1.5f)
				CamPos.z = WaterZ + 1.5f;
		}
		Right = CrossProduct(TheCamera.pTargetEntity->GetForward(), CVector(0.0f, 0.0f, 1.0f));
		Right.z = 0.0f;
		Right.Normalise();
		Front = TargetCoors - CamPos;
		Front.Normalise();
		Up = CrossProduct(Right, Front);
		Up.Normalise();
		ResetStatics = false;
	} else {
		CamPos = Source;
		if (CWorld::TestSphereAgainstWorld(CamPos + 0.2f * CVector(0.0f, 0.0f, 1.0f), 0.3f, TheCamera.pTargetEntity,
				true, true, false, true, false, true, false, false) == nil)
			CamPos.z += DEADCAM_HEIGHT_RATE * CTimer::GetTimeStep();
		Right = CrossProduct(TheCamera.pTargetEntity->GetForward(), CVector(0.0f, 0.0f, 1.0f));
		Right.z = 0.0f;
		Right.Normalise();
		float Time = CTimer::GetTimeInMilliseconds() - TheCamera.m_uiTimeLastChange;
		CVector WaftPos;
		float Waft = MinF(Time, 1000.0f) / 1000.0f * Sin(Time / DEADCAM_WAFT_RATE);
		WaftPos.x = Waft * (DEADCAM_WAFT_AMPLITUDE * Right.x) + TargetCoors.x;
		WaftPos.y = Waft * (DEADCAM_WAFT_AMPLITUDE * Right.y) + TargetCoors.y;
		WaftPos.z = CamPos.z;
		CVector WaftFront = WaftPos - CamPos;
		WaftFront.Normalise();
		CWorld::TestSphereAgainstWorld(CamPos + 0.2f * WaftFront, 0.3f, TheCamera.pTargetEntity, true, true, false,
			true, false, true, false, false);
		Front = CVector(0.0f, 0.0f, -1.0f);
		Front.Normalise();
		CMatrix rot;
		rot.SetRotateZ(Time * 0.0002f * 2.0f * PI);
		Right = rot * Right;
		Up = CrossProduct(Right, Front);
		Up.Normalise();
	}
	Source = CamPos;
	CVector OrigSource = Source;
	TheCamera.AvoidTheGeometry(OrigSource, TargetCoors, Source, FOV);
	TheCamera.m_bMoveCamToAvoidGeom = false;
}

// 286978
bool
CCam::RotCamIfInFrontCar(const CVector &targetCoors, float targetOrientation)
{
	bool MovingForward = false;
	float BetaMaxSpeed = 0.15f;
	float BetaAcceleration = 0.007f;
	float MaxDiffBeta = DEGTORAD(160.0f);
	float Length = 0.0f;
	CVector Dist, offset;
	CPhysical *phys = (CPhysical *)CamTargetEntity;

	if (DotProduct(phys->GetForward(), phys->GetSpeed()) > 0.02f)
		MovingForward = true;

	CVehicle *veh = (CVehicle *)CamTargetEntity;
	if (veh->IsVehicle() == true &&
		(ModelIndexOf(veh) == (uint32)MI_SPARROW || ModelIndexOf(veh) == (uint32)MI_HUNTER)) {
		BetaMaxSpeed = 0.1f;
		BetaAcceleration = 0.003f;
		CVector speed = veh->GetSpeed();
		speed.z = 0.0f;
		if (50.0f * speed.Magnitude2D() > 3.13f)
			targetOrientation = CGeneral::GetATanOfXY(speed.x, speed.y);
	}

	Dist = Source - targetCoors;
	Length = Dist.Magnitude2D();

	float DeltaBeta = CGeneral::LimitRadianAngle(targetOrientation - Beta);
	if (Abs(DeltaBeta) > PI - MaxDiffBeta && MovingForward && TheCamera.m_uiTransitionState == 0)
		m_bFixingBeta = true;

	if (!(CPad::GetPad(0)->GetLookBehindForCar() || CPad::GetPad(0)->GetLookBehindForPed() ||
			CPad::GetPad(0)->GetLookLeft() || CPad::GetPad(0)->GetLookRight()))
		if (DirectionWasLooking != LOOKING_FORWARD)
			TheCamera.m_bCamDirectlyBehind = true;

	if (!m_bFixingBeta && !TheCamera.m_bUseTransitionBeta && TheCamera.m_bCamDirectlyBehind == false &&
		TheCamera.m_bCamDirectlyInFront == false)
		return false;

	bool SetBeta = false;
	if (TheCamera.m_bCamDirectlyBehind == true || TheCamera.m_bCamDirectlyInFront == true ||
		TheCamera.m_bUseTransitionBeta == true)
		if (&TheCamera.Cams[TheCamera.ActiveCam] == this)
			SetBeta = true;

	if (m_bFixingBeta || SetBeta) {
		WellBufferMe(targetOrientation, &Beta, &BetaSpeed, BetaMaxSpeed, BetaAcceleration, true);

		if (TheCamera.m_bCamDirectlyBehind == true && &TheCamera.Cams[TheCamera.ActiveCam] == this)
			Beta = targetOrientation;
		if (TheCamera.m_bCamDirectlyInFront == true && &TheCamera.Cams[TheCamera.ActiveCam] == this)
			Beta = targetOrientation + PI;
		if (TheCamera.m_bUseTransitionBeta && &TheCamera.Cams[TheCamera.ActiveCam] == this)
			Beta = m_fTransitionBeta;

		offset.x = Length * -Cos(Beta);
		offset.y = Length * -Sin(Beta);
		Source.x = targetCoors.x + offset.x;
		Source.y = targetCoors.y + offset.y;

		if (Abs(CGeneral::LimitRadianAngle(targetOrientation - Beta)) < DEGTORAD(2.0f))
			m_bFixingBeta = false;
	}
	TheCamera.m_bCamDirectlyBehind = false;
	TheCamera.m_bCamDirectlyInFront = false;
	return true;
}

// 287020
void
CCam::ProcessSpecialHeightRoutines()
{
	bool StandingOnBoat = false;
	float DistOnGround, BetaAngle;
	CPed *Player;

	CVector CamToTarget = EntityPos(TheCamera.pTargetEntity) - TheCamera.GetGameCamPosition();
	DistOnGround = Sqrt(SQR(CamToTarget.x) + SQR(CamToTarget.y));
	BetaAngle = CGeneral::GetATanOfXY(CamToTarget.x, CamToTarget.y);
	m_bTheHeightFixerVehicleIsATrain = false;
	float PedRadius = 2.1f;
	CGeneral::GetATanOfXY(TheCamera.GetForward().x, TheCamera.GetForward().y);
	Player = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	m_bTheHeightFixerVehicleIsATrain = false;

	if (DistOnGround > 10.0f)
		DistOnGround = 10.0f;

	if (CamTargetEntity && CamTargetEntity->IsPed()) {
		if (FindPlayerPed()->m_pCurSurface && FindPlayerPed()->m_pCurSurface->IsVehicle())
			StandingOnBoat = ((CVehicle *)FindPlayerPed()->m_pCurSurface)->m_vehType == VEHICLE_TYPE_BOAT;

		float FoundPedZ = -100.0f;
		CVector CamPos = TheCamera.GetGameCamPosition();
		CamPos.z -= m_fCamBufferedHeight;

		// Move up the camera if there is a ped close to it
		if (Mode == MODE_FOLLOWPED || Mode == MODE_FIGHT_CAM || Mode == MODE_PILLOWS_PAPS) {
			for (int i = 0; i < Player->m_numNearPeds; i++) {
				CPed *nearPed = Player->m_nearPeds[i];
				if (nearPed PC_ONLY(&&nearPed->IsPointerValid()) && nearPed->GetPedState() != PED_DEAD) {
					CVector CamToPed = nearPed->GetPosition() - CamPos;
					if (Abs(CamToPed.z) < 1.0f) {
						float Dist = CamToPed.MagnitudeSqr();
						if (Dist < SQR(PedRadius)) {
							if (Player->m_nearPeds[i]->pz > FoundPedZ)
								FoundPedZ = Player->m_nearPeds[i]->pz;
						} else {
							Dist = Sqrt(Dist);
							CamToPed *= 1.0f / Dist;
							float SpeedDiff = DotProduct(DotProduct(Front, Player->m_vecMoveSpeed) * Front -
									Player->m_nearPeds[i]->m_vecMoveSpeed,
								CamToPed);
							if (SpeedDiff > 0.01f &&
								(m_fPedBetweenCameraHeightOffset > 0.0f &&
										(Dist - PedRadius) / SpeedDiff < fSpecialHeightTime ||
									m_fPedBetweenCameraHeightOffset <= 0.0f &&
										(Dist - PedRadius) / SpeedDiff < fSpecialHeightTime * 0.1f))
								if (Player->m_nearPeds[i]->pz > FoundPedZ)
									FoundPedZ = Player->m_nearPeds[i]->pz;
						}
					}
				}
			}

			if (FoundPedZ > -99.0f) {
				float Offset = 0.0f;
				float PedZDist = 0.0f;
				if (FoundPedZ > Player->GetPosition().z)
					PedZDist = FoundPedZ - Player->GetPosition().z;
				if (Mode == MODE_FOLLOWPED) {
					if (TheCamera.PedZoomIndicator == CAM_ZOOM_1 && Player->GetPedState() != PED_ENTER_CAR &&
						Player->GetPedState() != PED_CARJACK)
						Offset = 0.45f + PedZDist;
					if (TheCamera.PedZoomIndicator == CAM_ZOOM_2 || TheCamera.PedZoomIndicator == CAM_ZOOM_1)
						Offset = 0.35f + PedZDist;
					if (TheCamera.PedZoomIndicator == CAM_ZOOM_3)
						Offset = 0.25f + PedZDist;
					m_fPedBetweenCameraHeightOffset = Offset + 1.3f;
				} else if (Mode == MODE_FIGHT_CAM) {
					Offset = PedZDist + 0.5f;
					m_fPedBetweenCameraHeightOffset = Offset + 1.3f;
				} else if (Mode == MODE_PILLOWS_PAPS) {
					Offset = PedZDist + 0.45f;
					m_fPedBetweenCameraHeightOffset = Offset + 1.3f;
				}
			} else
				m_fPedBetweenCameraHeightOffset = 0.0f;
		}

		// Move camera up for vehicles in the way
		if (m_bCollisionChecksOn && (Mode == MODE_FOLLOWPED || Mode == MODE_FIGHT_CAM)) {
			bool FoundCar = false;
			float TestAngle = DEGTORAD(28.0f);
			float TestDist = DistOnGround + 1.25f;
			CEntity *vehicle = nil;
			float HighestCar = 0.0f;
			CVector TestPoint, size, TestBase;
			CColPoint colPoint;

			if (m_fDimensionOfHighestNearCar > 0.0f)
				TestDist += 0.3f;
			TestBase = CamTargetEntity->GetPosition();
			TestBase.z -= 0.15f;

			TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle), Sin(BetaAngle), 0.0f);
			if (CWorld::ProcessLineOfSight(CamTargetEntity->GetPosition(), TestPoint, colPoint, vehicle, false, true,
					false, false, false, false, false, false, false) &&
				vehicle->IsVehicle()) {
				size = vehicle->GetColModel()->boundingBox.max;
				size -= vehicle->GetColModel()->boundingBox.min;
				FoundCar = true;
				HighestCar = size.z;
				if (((CVehicle *)vehicle)->m_vehType == VEHICLE_TYPE_TRAIN)
					m_bTheHeightFixerVehicleIsATrain = true;
			}
			TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle + TestAngle), Sin(BetaAngle + TestAngle), 0.0f);
			if (CWorld::ProcessLineOfSight(CamTargetEntity->GetPosition(), TestPoint, colPoint, vehicle, false, true,
					false, false, false, false, false, false, false) &&
				vehicle->IsVehicle()) {
				size = vehicle->GetColModel()->boundingBox.max;
				size -= vehicle->GetColModel()->boundingBox.min;
				if (FoundCar)
					HighestCar = MaxF(size.z, HighestCar);
				else {
					HighestCar = size.z;
					FoundCar = true;
				}
				if (((CVehicle *)vehicle)->m_vehType == VEHICLE_TYPE_TRAIN)
					m_bTheHeightFixerVehicleIsATrain = true;
			}
			TestPoint = TestBase - TestDist * CVector(Cos(BetaAngle - TestAngle), Sin(BetaAngle - TestAngle), 0.0f);
			if (CWorld::ProcessLineOfSight(CamTargetEntity->GetPosition(), TestPoint, colPoint, vehicle, false, true,
					false, false, false, false, false, false, false) &&
				vehicle->IsVehicle()) {
				size = vehicle->GetColModel()->boundingBox.max;
				size -= vehicle->GetColModel()->boundingBox.min;
				if (FoundCar)
					HighestCar = MaxF(size.z, HighestCar);
				else {
					HighestCar = size.z;
					FoundCar = true;
				}
				if (((CVehicle *)vehicle)->m_vehType == VEHICLE_TYPE_TRAIN)
					m_bTheHeightFixerVehicleIsATrain = true;
			}

			if (FoundCar) {
				m_fDimensionOfHighestNearCar = HighestCar + 0.1f;
				if (Mode == MODE_FIGHT_CAM)
					m_fDimensionOfHighestNearCar += 0.75f;
			} else
				m_fDimensionOfHighestNearCar = 0.0f;
		}
	}

	if (StandingOnBoat) {
		m_fDimensionOfHighestNearCar = 1.0f;
		m_fPedBetweenCameraHeightOffset = 0.0f;
	}
}

// 297a30
void
CCam::Process_LightHouse(const CVector &cameraTarget, float, float, float)
{
	int32 state;

	Source = cameraTarget;
	Source.x = 474.3f;
	Source.y = -1717.6f;
	if (cameraTarget.z > 57.0f && (cameraTarget - Source).Magnitude2D() > 3.2f) {
		if (LightHouseTimer > 0.0f) {
			LightHouseTimer -= CTimer::GetTimeStep();
			state = 1;
		} else {
			LightHouseTimer = -LightHouseTime;
			state = 2;
		}
	} else if (cameraTarget.z > 57.0f) {
		if (LightHouseTimer < 0.0f) {
			LightHouseTimer += CTimer::GetTimeStep();
			state = 2;
		} else {
			LightHouseTimer = LightHouseTime;
			state = 1;
		}
	} else {
		LightHouseTimer = 0.0f;
		state = 0;
	}

	if (state == 2) {
		Source.z = 57.5f;
		Front = Source - cameraTarget;
		Front.Normalise();
		Source.x = cameraTarget.x - 5.0f * Front.x;
		Source.y = cameraTarget.y - 5.0f * Front.y;
	} else if (state == 1) {
		Front = cameraTarget - Source;
		Front.Normalise();
		Source.x -= 2.0f * Front.x;
		Source.y -= 2.0f * Front.y;
	} else {
		Source.z += 4.0f;
		Front = cameraTarget - Source;
		Front.Normalise();
		Source -= 4.0f * Front;
		Source.z = Min(Source.z, 55.0f);
		Front = cameraTarget - Source;
	}

	m_cvecTargetCoorsForFudgeInter = cameraTarget;
	GetVectorsReadyForRsl();

	Up = CVector(0.0f, 0.0f, 1.0f);
	Up += m_cvecCamFixedModeUpOffSet;
	Up.Normalise();
	CVector right = CrossProduct(Front, Up);
	right.Normalise();
	Up = CrossProduct(right, Front);

	FOV = DEFAULT_FOV;
	if (TheCamera.m_bUseSpecialFovTrain == true)
		FOV = TheCamera.m_fFovForTrain;
}

// 2980e8
bool
CCam::GetLookOverShoulderPos(CEntity *target, CPed *cop, CVector &targetCoors, CVector &sourceOut)
{
	if (target == nil || cop == nil)
		return false;

	CVector CopCoors = cop->GetPosition();
	CVector CopToTarget = targetCoors - CopCoors;
	//! MAYBE: a variable of its own is needed for the match
	float horizontal = 0.0f;
	CVector Side = CrossProduct(CopToTarget, CVector(horizontal, horizontal, 1.0f));
	Side.Normalise();
	CopCoors += ARRESTDIST_RIGHTOF_COP * Side;
	CopToTarget.Normalise();
	if (CopToTarget.z < -0.7071f) {
		CopToTarget.z = -0.7071f;
		float GroundDist = 1.4142271f * CopToTarget.Magnitude2D();
		if (GroundDist > 0.0f) {
			CopToTarget.x /= GroundDist;
			CopToTarget.y /= GroundDist;
		}
		CopToTarget.Normalise();
	} else {
		if (CopToTarget.z > 0.0f) {
			CopToTarget.z = 0.0f;
			CopToTarget.Normalise();
		}
	}
	CopCoors -= ARRESTDIST_BEHIND_COP * CopToTarget;
	CopToTarget = targetCoors - CopCoors;
	float Dist = CopToTarget.Magnitude();
	if (Dist < ARRESTDIST_MINFROM_PLAYER && Dist > 0.0f)
		CopToTarget *= ARRESTDIST_MINFROM_PLAYER / Dist;
	sourceOut = targetCoors - CopToTarget;
	return true;
}

// 298528
bool
CCam::GetLookAlongGroundPos(CEntity *target, CPed *cop, CVector &targetCoors, CVector &sourceOut)
{
	if (target == nil || cop == nil)
		return false;

	CVector CopCoors = cop->GetPosition();
	CVector CopToTarget = targetCoors - CopCoors;
	CopToTarget.z = 0.0f;
	CopToTarget.Normalise();
	sourceOut = targetCoors + ARRESTDIST_ALONG_GROUND * CopToTarget;
	sourceOut += ARRESTDIST_SIDE_GROUND * CrossProduct(CopToTarget, CVector(0.0f, 0.0f, 1.0f));
	sourceOut.z = targetCoors.z + 5.0f;
	bool found = false;
	float ground = CWorld::FindGroundZFor3DCoord(sourceOut.x, sourceOut.y, sourceOut.z, &found);
	if (found)
		sourceOut.z = ground + ARRESTDIST_ABOVE_GROUND;
	return true;
}

// 298708
bool
CCam::GetLookFromLampPostPos(CEntity *target, CPed *cop, CVector &targetCoors, CVector &sourceOut)
{
	int16 i;
	CEntity *Objects[16];
	CVector TestEnd, TestStart;
	int16 NumObjects;
	CEntity *NearestLampPost = nil;

	CWorld::FindObjectsInRange(targetCoors, 30.0f, true, &NumObjects, 15, Objects, false, false, false, true, true);
	float NearestDist = 10000.0f;
	for (i = 0; i < NumObjects; i++) {
		if (Objects[i]->GetIsStatic() && Objects[i]->GetUp().z > 0.9f && IsLampPost(Objects[i]->GetModelIndex())) {
			float Dist = (Objects[i]->GetPosition() - targetCoors).Magnitude2D();
			if (Abs(ARRESTCAM_LAMP_BEST_DIST - Dist) < NearestDist) {
				TestStart = Objects[i]->GetColModel()->boundingBox.max;
				TestStart = Objects[i]->GetMatrix() * TestStart;
				TestEnd = TestStart - targetCoors;
				TestEnd.Normalise();
				TestEnd += targetCoors;
				if (CWorld::GetIsLineOfSightClear(
						TestStart, TestEnd, true, false, false, false, false, true, true, false)) {
					NearestDist = Abs(ARRESTCAM_LAMP_BEST_DIST - Dist);
					NearestLampPost = Objects[i];
					sourceOut = TestStart;
				}
			}
		}
	}
	return NearestLampPost != nil;
}

// 298ab8
void
CCam::Process_Circle(const CVector &cameraTarget, float, float, float)
{
	CVector unused; //! GUESS: unused, inferred from the size of the frame
	FOV = DEFAULT_FOV;

	Front = CVector(Cos(0.7f) * Sin((CTimer::GetTimeInMilliseconds() & 0xFFF) * (TWOPI / 0x1000)),
		Cos(0.7f) * Cos((CTimer::GetTimeInMilliseconds() & 0xFFF) * (TWOPI / 0x1000)), -Sin(0.7f));
	Source = cameraTarget - 4.0f * Front;
	Source.z += 1.0f;
	GetVectorsReadyForRsl();
}

// 298e48
float
CCam::CalculateBoundingSphereForCam()
{
	float t = Tan(DEGTORAD(FOV * 0.5f));
	return RslCameraGetNearClipPlane(Scene.camera) * t * CamSphereRadiusMult;
}

// 298e98
void
CCam::ShrinkCamUntilItFits(float minNear)
{
	while (true) {
		float t = Tan(DEGTORAD(FOV * 0.5f));
		float nearClip = RslCameraGetNearClipPlane(Scene.camera);
		if (nearClip < minNear)
			break;
		//! GUESS: the offset is copied once more through its RslV3 part (seen in the frame), how it was written is not
		//! known
		if (!CWorld::TestSphereAgainstWorld(Source + (const RslV3 &)(nearClip * Front),
				(nearClip * t) * CamSphereRadiusMult, CamTargetEntity, true, false, false, false, false, false, false,
				false))
			break;
		RslCameraSetNearClipPlane(Scene.camera, nearClip * 0.75f);
	}
}

static float fLastNearClip = 0.0f;
static float fLastRadius = 0.0f;

// 298fd8
bool
CCam::DoGeometryAvoidance(const CVector &targetCoors, EFrontResolve resolve)
{
	CEntity *entity = nil;
	bool bTooClose = false;
	float t = Tan(DEGTORAD(FOV * 0.5f));
	float nearClip = RslCameraGetNearClipPlane(Scene.camera);
	CColPoint point;
	CVector pos;
	CVector oldSource = Source;
	int32 i;
	float radius;

	while (true) {
		nearClip = RslCameraGetNearClipPlane(Scene.camera);
		radius = nearClip * t * CamSphereRadiusMult;
		pos = Source + nearClip * Front;
		i = 0;
		while (CWorld::TestSphereAgainstWorld(
			pos, radius, CamTargetEntity, true, false, false, false, false, false, false, false)) {
			pos = gaTempSphereColPoints[0].GetPoint();
			pos += (radius + 0.01f) * gaTempSphereColPoints[0].GetNormal();
			if (++i == 4)
				break;
		}

		bool bBlocked = false;
		if (i == 4 &&
			CWorld::TestSphereAgainstWorld(
				pos, radius, CamTargetEntity, true, false, false, false, false, false, false, false))
			bBlocked = true;
		else if (CWorld::ProcessLineOfSight(
					 pos, unk_00, point, entity, true, false, false, false, false, false, false, false, false)) {
			if (DotProduct(point.GetPoint() - pos, point.GetNormal()) > 0.0f)
				bBlocked = true;
		}
		if (!bBlocked)
			break;
		nearClip *= 0.75f;
		if (nearClip < 0.15f) {
			bTooClose = true;
			break;
		}
		RslCameraSetNearClipPlane(Scene.camera, nearClip);
	}

	bool bRestore = bTooClose && unk_00 != CVector(0.0f, 0.0f, 0.0f);
	if (bRestore) {
		gForceCamBehindPlayer = true;
		pos = unk_00;
		nearClip = fLastNearClip;
		RslCameraSetNearClipPlane(Scene.camera, nearClip);
	} else {
		unk_00 = pos;
		fLastRadius = radius;
		fLastNearClip = RslCameraGetNearClipPlane(Scene.camera);
	}

	if (resolve != 0) {
		if (resolve == 1)
			Front = targetCoors - pos;
		else
			Front = targetCoors - Source;
		Front.Normalise();
		GetVectorsReadyForRsl();
	}
	pos = pos - nearClip * Front;
	Source = pos;
	CVector dist;
	dist = targetCoors - Source;
	if (dist.Magnitude() > 8.0f) {
		Source = oldSource;
		unk_00 = Source;
	}
	return true;
}

// 299678
void
CCam::FixSourceAboveWaterLevel(const CVector &targetCoors)
{
	if (targetCoors.z < -2.0f)
		return;
	float level = -6000.0f;
	if (CWaterLevel::GetWaterLevelNoWaves(Source.x, Source.y, Source.z, &level))
		if (Source.z < level)
			Source.z = level;
}

// 299930, name ours: keeps the camera above a floor in one area of the map
void
CCam::ClampSourceInArea()
{
	if (Source.x > 11.0f && Source.x < 91.0f && Source.y > -680.0f && Source.y < -600.0f) {
		if (Source.z < 24.4f)
			Source.z = 24.4f;
	}
}
