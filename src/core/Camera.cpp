// Camera.cpp: CCamera, CCamPathSplines
#include "illegalcopy.h"
#include "tostring.h"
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
#ifdef LCS_LIBRW
#include "../extras/mouselook.h"
#endif

#define DEFAULT_FOV 70.0f

bool bDidWeProcessAnyCinemaCam = false;
float fRangePlayerRadius = 0.5f;
float fCloseNearClipLimit = 0.15f;
float AIMWEAPON_LOCK_DAMPING_FIGHT = 0.9f; // 3d6c8c
float AIMWEAPON_LOCK_DAMPING_AIM = 0.9f; // 3d6c94
bool CCamera::m_bUseMouse3rdPerson = false;
float TargetCloseInDist = 2.0837801f; // the four are set in CCamera::Init; names ours
float TargetZoomGroundOne = -0.55f;
float TargetZoomGroundTwo = 1.5f;
float TargetZoomGroundThree = 3.5f;
// ---- CCamera::CamControl. The names of the tweakable statics are ours
static float fSyphonAngleForJumpCut = 30.0f; // 0x3D6CCC, degrees; not in reVC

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

enum {
	ARRESTCAM_OVERSHOULDER = 1,
	ARRESTCAM_ALONGGROUND,
	ARRESTCAM_ALONGGROUND_RIGHT,
	ARRESTCAM_ALONGGROUND_RIGHT_UP,
	ARRESTCAM_ALONGGROUND_LEFT,
	ARRESTCAM_ALONGGROUND_LEFT_UP,
	ARRESTCAM_LAMPPOST
};

struct AimCamData {
	float distBase, distAlpha, alphaMult, alphaStart, height, alphaMax, alphaMin;
}; // names ours; [0] guns, [1] melee

void FindSplinePathPositionFloat(float *out, float *spline, uint32 time, uint32 &marker);
void FindSplinePathPositionVector(CVector *out, float *spline, uint32 time, uint32 &marker);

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

CVehicle *FindPlayerTrain(); // 107318

#define MS(t) (uint32)((t) * 1000.0f)

extern CVector vecWheelCamBoatOffset;
extern CVector vecWheelCamBoatOffsetAlt;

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

float DrunkAngle = 0.0f;
static bool bSwitchedToObbeCam = false;
int16 DebugCamMode = 0;
float TrainSpeedToLeaveNodeCam = 0.001f; // name ours
float fClearGeomAmount = 0.0f;
float fClearGeomAmountSpeed = 0.0f;
float BOAT_1STPERSON_LR_OFFSETZ = 0.2f;
float BOAT_1STPERSON_L_OFFSETX = 0.7f;
float BOAT_1STPERSON_R_OFFSETX = 0.3f;
float fBike1stPersonOffsetZ = 0.15f;
float fDuckingRightOffset = 0.18f;
float fDuckingBackOffset = 0.5f;

// interpolation from MODE_SPECIAL_FIXED_FOR_SYPHON and to MODE_SYPHON; names ours
#define DEFAULT_NEAR 0.9f
#define CAM_DEFAULT_NEAR 0.1125f // name ours

float ZOOM_ONE_DISTANCE[] = { -1.0f, -0.2f, -3.2f, 0.05f, -2.41f };
float ZOOM_TWO_DISTANCE[] = { 2.0f, 2.2f, 1.65f, 2.9f, 6.49f };
float ZOOM_THREE_DISTANCE[] = { 6.0f, 6.0f, 15.9f, 15.9f, 15.0f };
float ZmOneAlphaOffset[] = { 0.12f, 0.08f, 0.15f, 0.08f, 0.08f };  // 0x393640
float ZmTwoAlphaOffset[] = { 0.1f, 0.08f, 0.3f, 0.08f, 0.08f };  // 0x393658
float ZmThreeAlphaOffset[] = { 0.065f, 0.05f, 0.15f, 0.06f, 0.08f }; // 0x393670
AimCamData gAimCamData[2] = { { 2.5f, 1.6f, 1.0f, 0.24f, 0.0f, DEGTORAD(45.0f), DEGTORAD(10.0f) },
	{ 2.5f, 0.7f, 1.0f, 0.24f, 0.15f, DEGTORAD(45.0f), DEGTORAD(10.0f) } };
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

int32 SequenceOfCarCams[16] = {
	OBBE_WHEEL, OBBE_COPCAR, OBBE_3, OBBE_1, OBBE_3, OBBE_COPCAR_WHEEL, OBBE_2, OBBE_3, OBBE_COPCAR_WHEEL, OBBE_COPCAR,
	OBBE_2, OBBE_3, OBBE_5, OBBE_3,
	OBBE_ONSTRING // actually unused...
};
int32 SequenceOfHeliCams[6] = { OBBE_14, OBBE_15, OBBE_16, OBBE_17, OBBE_18, OBBE_19 };
int32 SequenceOfPedCams[5] = { OBBE_9, OBBE_10, OBBE_11, OBBE_12, OBBE_13 };

void EnsureAsMuchOfStreamingMemIsAsMovableAsPossible();

const CVector &
EntityPos(CEntity *entity)
{
	return entity->GetPosition();
}

void
FindSplinePathPositionVector(CVector *out, float *spline, uint32 time, uint32 &marker)
{
	// marker is at time
	uint32 numFrames = spline[0];
	uint32 timeDelta = MS(spline[marker] - spline[marker - 10]);
	uint32 endTime = MS(spline[10 * (numFrames - 1) + 1]);
	if (time < endTime) {
		bool canAdvance = true;
		if ((marker - 1) / 10 > numFrames) {
			canAdvance = false;
			marker = 10 * (numFrames - 1) + 1;
		}
		// skips short pieces
		while (timeDelta <= 75 && canAdvance == true) {
			marker += 10;
			if ((marker - 1) / 10 > numFrames) {
				canAdvance = false;
				marker = 10 * (numFrames - 1) + 1;
			}
			timeDelta = MS(spline[marker] - spline[marker - 10]);
		}
	}

	if ((marker - 1) / 10 > numFrames) {
		debug("Arraymarker %i \n", marker);
		debug("Path zero %i \n", numFrames);
	}

	uint32 startTime = MS(spline[marker - 10]);
	float a = ((float)time - (float)startTime) / (float)timeDelta;
	if (a > 1.0f)
		a = 1.0f;
	if (a < 0.0f)
		a = 0.0f;
	if (time > endTime)
		a = 1.0f;
	float b = 1.0f - a;
	bool linear = false;
	float b2 = b * b;
	float b3 = b2 * b;
	CVector p1, p2;
	p1.x = spline[marker - 3];
	p1.y = spline[marker - 2];
	p1.z = spline[marker - 1];
	p2.x = spline[marker + 4];
	p2.y = spline[marker + 5];
	p2.z = spline[marker + 6];
	if (p1.x == spline[marker - 9] && p1.y == spline[marker - 8] && p1.z == spline[marker - 7]) // new in LCS
		linear = true;
	if (!linear) {
		float a2 = a * a;
		float b2_3 = b2 * 3.0f;
		float a_3 = a * 3.0f;
		float c1 = a * b2_3;
		float c2 = a * a_3;
		float a3 = a2 * a;
		out->x = b3 * spline[marker - 9] + c1 * p1.x + c2 * p2.x * b + a3 * spline[marker + 1];
		out->y = b3 * spline[marker - 8] + c1 * p1.y + c2 * p2.y * b + a3 * spline[marker + 2];
		out->z = b3 * spline[marker - 7] + c1 * p1.z + c2 * p2.z * b + a3 * spline[marker + 3];
	} else {
		out->x = spline[marker - 9] + a * (spline[marker + 1] - spline[marker - 9]);
		out->y = spline[marker - 8] + a * (spline[marker + 2] - spline[marker - 8]);
		out->z = spline[marker - 7] + a * (spline[marker + 3] - spline[marker - 7]);
	}
	*out += TheCamera.m_vecCutSceneOffset;
}

void
FindSplinePathPositionFloat(float *out, float *spline, uint32 time, uint32 &marker)
{
	// marker is at time
	uint32 numFrames = spline[0];
	uint32 timeDelta = MS(spline[marker] - spline[marker - 4]);
	uint32 endTime = MS(spline[4 * (numFrames - 1) + 1]);
	if (time < endTime) {
		bool canAdvance = true;
		if ((marker - 1) / 4 > numFrames) {
			canAdvance = false;
			marker = 4 * (numFrames - 1) + 1;
		}
		while (timeDelta <= 75 && canAdvance == true) {
			marker += 4;
			if ((marker - 1) / 4 > numFrames) {
				canAdvance = false;
				marker = 4 * (numFrames - 1) + 1;
			}
			timeDelta = MS(spline[marker] - spline[marker - 4]);
		}
	}
	uint32 i = marker;
	timeDelta = MS(spline[i] - spline[i - 4]);
	uint32 startTime = MS(spline[i - 4]);
	float a = ((float)time - (float)startTime) / (float)timeDelta;
	if (a > 1.0f)
		a = 1.0f;
	if (a < 0.0f)
		a = 0.0f;
	if (time > endTime)
		a = 1.0f;
	float b = 1.0f - a;
	bool linear = false;
	float b2 = b * b;
	float b3 = b2 * b;
	float p1 = spline[i - 1];
	float p2 = spline[i + 2];
	if (p1 == spline[i - 3]) // new in LCS
		linear = true;
	if (!linear) {
		float a2 = a * a;
		float b2_3 = b2 * 3.0f;
		float a_3 = a * 3.0f;
		float c1 = a * b2_3;
		float c2 = a * a_3;
		float a3 = a2 * a;
		*out = b3 * spline[i - 3] + c1 * p1 + c2 * p2 * b + a3 * spline[i + 1];
	} else
		*out = spline[i - 3] + a * (spline[i + 1] - spline[i - 3]);
}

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
		REPLAY(MouseTurns(FOV, &Beta, &Alpha);)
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
float FOLLOWCAR_HELI_HEIGHT = 0.6f;  // 3d6d48
float FIGHT_HORIZ_DIST = 3.0f;
float FIGHT_VERT_DIST = 1.0f;
float FIGHT_BETA_ANGLE = 125.0f;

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
float FOLLOWCAR_VIEWPLANE_MULT = 1.1f;  // 3d6dd0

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
			REPLAY(if (!isAttached) TakeMouseView(VIEW_WALKING | VIEW_AIMING, &Beta, &Alpha);)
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
		REPLAY(MouseTurns(FOV, &Beta, &Alpha);)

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
	REPLAY(SeeMouseView(VIEW_AIMING, Front);)
	GetVectorsReadyForRsl();
}
float fWheelCamCarXOffset = 0.33f;
float fWheelCamBikeXOffset = 0.2f;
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
// names of the next block ours, except AIMWEAPON_STICK_SENS
float AIMWEAPON_STICK_SENS = 0.007f;
float AIMWEAPON_LOCK_SPEED = 0.1f;
float AIMWEAPON_RIFLE_FOV = 50.0f;
int32 gAimWeaponStarted = 0;
int32 gAimWeaponTimer = 0;
float gAimWeaponHeight = -1001.0f;
int32 gAimWeaponCounter = 0;
// names ours, except gForceCamBehindPlayer
float gFollowPedLastDist = 0.0f;  // 3d6e60
float gFollowPedSourceDist = 1000.0f;  // 3d6e64
float AIMWEAPON_FOV_SPEED = 1.0f;
float AIMWEAPON_MELEE_ALPHA = 3.0f;
float AIMWEAPON_MELEE_BETA = 20.0f;
float AIMWEAPON_MELEE_DAMPING = 0.96f;
float gAimWeaponMeleeZ = 0.0f;
float AIMWEAPON_MELEE_TARGETZ = 0.75f;
float AIMWEAPON_STICK_DAMPING = 0.8f;
float AIMWEAPON_STICK_DAMPING_NOINPUT = 0.5f;
float FOLLOWCAR_FOV_SPEED_START = 0.4f;  // 3d6e94
float FOLLOWCAR_FOV_DAMPING = 0.98f;  // 3d6e98
bool gFollowPedGoBehind = false;  // 3d6e9c
bool gForceCamBehindPlayer = false;  // 3d6ea0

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
		REPLAY(if (IsMouseUsed() && ((CPlayerPed *)player)->m_bFreeAim) LockPos = AimPos;)
	}

	if (player->m_pPointGunAt) {
		REPLAY(const bool AtOnce = IsMouseUsed() && ((CPlayerPed *)player)->m_bFreeAim;)
		CVector ToTarget = LockPos - TargetCoors;
		REPLAY(LookAlongAim(&ToTarget);)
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
		REPLAY(if (AtOnce) Speed = 1000.0f;)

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
		REPLAY(MouseTurns(FOV, &Beta, &Alpha);)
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
	REPLAY(SeeMouseView(VIEW_AIMING, Front);)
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

float gFollowPedAvoidBeta = 0.0f;  // 3d6ea4
int32 gFollowPedAvoidTimer = 0;   // 3d6ea8
float gFollowPedLastAlpha = -9999.0f;  // 3d6eac
float gFollowPedLastBeta = -9999.0f;  // 3d6eb0
float FOLLOWPED_BEHIND_BETASPEED = 1.0f; // 3d6eb4
float FOLLOWPED_BEHIND_BETAMAX = 2.0f;  // 3d6eb8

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
	REPLAY(if (IsMouseUsed()) StickMoved = true;)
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
#ifdef LCS_LIBRW
	if (ResetStatics && !TheCamera.m_bCamDirectlyBehind && !TheCamera.m_bCamDirectlyInFront &&
		TakeMouseView(VIEW_AIMING, &Beta, &Alpha))
		Beta += PI;
	const float OldBeta = Beta, OldAlpha = Alpha;
#endif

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

#ifdef LCS_LIBRW
	// with the mouse the camera stays where the player has turned it, also while he walks
	if (IsMouseUsed() && HasMouseMoved() && !pad->ForceCameraBehindPlayer())
		gFollowPedGoBehind = false;
	if (IsMouseUsed() && !gFollowPedGoBehind && pad->LookAroundLeftRight() == 0 && pad->LookAroundUpDown() == 0) {
		Beta = OldBeta;
		Alpha = OldAlpha;
		MouseTurns(FOV, &Beta, &Alpha);
		Beta = CGeneral::LimitRadianAngle(Beta);
		if (Beta < 0.0f)
			Beta += TWOPI;
		Alpha = Clamp(Alpha, -AlphaMin, AlphaMax);
		TargetAlpha = Alpha;
		AlphaSpeed = BetaSpeed = 0.0f;
	}
#endif
	if (Abs(gFollowPedLastAlpha - Alpha) < 0.0001f)
		Alpha = gFollowPedLastAlpha;
	gFollowPedLastAlpha = Alpha;
	if (Abs(gFollowPedLastBeta - Beta) < 0.0001f)
		Beta = gFollowPedLastBeta;
	gFollowPedLastBeta = Beta;

	Front = CVector(-Cos(Beta) * Cos(Alpha), -Sin(Beta) * Cos(Alpha), Sin(Alpha));
	REPLAY(SeeMouseView(VIEW_WALKING, Front);)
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
float DEADCAM_HEIGHT_START = 2.0f;
float DEADCAM_HEIGHT_RATE = 0.04f;
float DEADCAM_WAFT_AMPLITUDE = 2.0f;
float DEADCAM_WAFT_RATE = 600.0f;
float fSpecialHeightTime = 75.0f; // name ours
float fAvoidProbTimerDamp = 0.9f;
float fAvoidTweakFOV = 1.15f;
bool bAvoidTest1 = false;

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
	REPLAY(const float OldBeta = Beta, OldAlpha = Alpha;)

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

#ifdef LCS_LIBRW
	if (DoesMouseHoldCarCamera() && DirectionWasLooking == LOOKING_FORWARD) {
		Beta = OldBeta;
		Alpha = OldAlpha;
		MouseTurns(FOV, &Beta, &Alpha);
		Beta = CGeneral::LimitRadianAngle(Beta);
		if (Beta < 0.0f)
			Beta += TWOPI;
		Alpha = Clamp(Alpha, -gFollowCarData[index].alphaMin, AlphaMax);
		TargetAlpha = Alpha;
		AlphaSpeed = BetaSpeed = 0.0f;
	}
#endif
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

// 287b78
void
CCamera::AvoidTheGeometry(const CVector &Source, const CVector &TargetPos, CVector &NewSource, float FOV)
{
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

CCamera TheCamera;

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
					static bool PlaceForFixedWhenSniperFound = false;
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
	static int32 WideScreenBorderTop = -22; // names ours
	static int32 WideScreenBorderBottom = 46;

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
	static float FixedSyphonStopMoving = 0.2f; // names ours
	static float FixedSyphonStopCatchUp = 0.8f;
	static uint32 FixedSyphonDuration = 1000;
	static float SyphonStopMoving = 0.0f;
	static float SyphonStopCatchUp = 1.0f;
	static uint32 SyphonDuration = 400;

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
float LightHouseTimer = 0.0f; // name ours
float LightHouseTime = 24.0f; // name ours
float ARRESTDIST_BEHIND_COP = 5.0f;
float ARRESTDIST_RIGHTOF_COP = 3.0f;
float ARRESTDIST_MINFROM_PLAYER = 8.0f;
float ARRESTCAM_LAMP_BEST_DIST = 17.0f;
float CamSphereRadiusMult = 1.55f; // name ours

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

// 298fd8
bool
CCam::DoGeometryAvoidance(const CVector &targetCoors, EFrontResolve resolve)
{
	static float fLastNearClip;
	static float fLastRadius;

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

bool
CCam::unk_2999d0()
{
	return false;
}
