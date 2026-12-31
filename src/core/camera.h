// CCam, CCamera. Offsets in comments; the order of the members is that of Vice City, except where the code shows
// otherwise
#pragma once
#include "entity.h"
#include "mblur.h"
#include "vehicle.h"
class CPed;
class CGarage;
struct CRunningVector;
enum EFrontResolve { EFrontResolve_0, EFrontResolve_1, EFrontResolve_2 }; // numbers only

enum {
	NUMBER_OF_VECTORS_FOR_AVERAGE = 2,
	MAX_NUM_OF_SPLINETYPES = 4,
	MAX_NUM_OF_NODES = 50 // for trains
};

enum { CAM_ZOOM_1STPRS, CAM_ZOOM_1, CAM_ZOOM_2, CAM_ZOOM_3, CAM_ZOOM_TOPDOWN, CAM_ZOOM_CINEMATIC };

class CCam // 0x2B0
{
public:
	enum {
		MODE_NONE = 0,
		MODE_TOPDOWN,
		MODE_GTACLASSIC,
		MODE_BEHINDCAR,
		MODE_FOLLOWPED,
		MODE_AIMING,
		MODE_DEBUG,
		MODE_SNIPER,
		MODE_ROCKETLAUNCHER,
		MODE_MODELVIEW,
		MODE_BILL,
		MODE_SYPHON,
		MODE_CIRCLE,
		MODE_CHEESYZOOM,
		MODE_WHEELCAM,
		MODE_FIXED,
		MODE_1STPERSON,
		MODE_FLYBY,
		MODE_CAM_ON_A_STRING,
		MODE_REACTION,
		MODE_FOLLOW_PED_WITH_BIND,
		MODE_CHRIS,
		MODE_BEHINDBOAT,
		MODE_PLAYER_FALLEN_WATER,
		MODE_CAM_ON_TRAIN_ROOF,
		MODE_CAM_RUNNING_SIDE_TRAIN,
		MODE_BLOOD_ON_THE_TRACKS,
		MODE_IM_THE_PASSENGER_WOOWOO,
		MODE_SYPHON_CRIM_IN_FRONT,
		MODE_PED_DEAD_BABY,
		MODE_PILLOWS_PAPS,
		MODE_LOOK_AT_CARS,
		MODE_ARRESTCAM_ONE,
		MODE_ARRESTCAM_TWO,
		MODE_M16_1STPERSON,
		MODE_SPECIAL_FIXED_FOR_SYPHON,
		MODE_FIGHT_CAM,
		MODE_TOP_DOWN_PED,
		MODE_LIGHTHOUSE,
		MODE_SNIPER_RUNABOUT,
		MODE_ROCKETLAUNCHER_RUNABOUT,
		MODE_1STPERSON_RUNABOUT,
		MODE_M16_1STPERSON_RUNABOUT,
		MODE_FIGHT_CAM_RUNABOUT,
		MODE_EDITOR,
		MODE_HELICANNON_1STPERSON,
		MODE_CAMERA
	};
	CVector unk_00;    // 0x00
	bool bBelowMinDist;   // 0x10
	bool bBehindPlayerDesired;  // 0x14
	bool m_bCamLookingAtVector;  // 0x18
	bool m_bCollisionChecksOn;  // 0x1C
	bool m_bFixingBeta;   // 0x20
	bool m_bTheHeightFixerVehicleIsATrain; // 0x24
	bool LookBehindCamWasInFront;  // 0x28
	bool LookingBehind;   // 0x2C ok
	bool LookingLeft;   // 0x30 ok
	bool LookingRight;   // 0x34 ok
	bool ResetStatics;   // 0x38
	bool Rotating;    // 0x3C
	int16 Mode;    // 0x40 ok
	uint32 m_uiFinishTime;   // 0x44
	int32 m_iDoCollisionChecksOnFrameNum; // 0x48
	int32 m_iDoCollisionCheckEveryNumOfFrames; // 0x4C
	int32 m_iFrameNumWereAt;  // 0x50
	int32 m_iRunningVectorArrayPos;  // 0x54
	int32 m_iRunningVectorCounter;  // 0x58
	int32 DirectionWasLooking;  // 0x5C
	float f_max_role_angle;   // 0x60
	float f_Roll;    // 0x64
	float f_rollSpeed;   // 0x68
	float m_fSyphonModeTargetZOffSet; // 0x6C
	float m_fAmountFractionObscured; // 0x70
	float m_fAlphaSpeedOverOneFrame; // 0x74
	float m_fBetaSpeedOverOneFrame;  // 0x78
	float m_fBufferedTargetBeta;  // 0x7C
	float m_fBufferedTargetOrientation; // 0x80
	float m_fBufferedTargetOrientationSpeed; // 0x84
	float m_fCamBufferedHeight;  // 0x88
	float m_fCamBufferedHeightSpeed; // 0x8C
	float m_fCloseInPedHeightOffset; // 0x90
	float m_fCloseInPedHeightOffsetSpeed; // 0x94
	float m_fCloseInCarHeightOffset; // 0x98
	float m_fCloseInCarHeightOffsetSpeed; // 0x9C
	float m_fDimensionOfHighestNearCar; // 0xA0
	float m_fDistanceBeforeChanges;  // 0xA4
	float m_fFovSpeedOverOneFrame;  // 0xA8
	float m_fMinDistAwayFromCamWhenInterPolating; // 0xAC
	float m_fPedBetweenCameraHeightOffset; // 0xB0
	float m_fPlayerInFrontSyphonAngleOffSet; // 0xB4
	float m_fRadiusForDead;   // 0xB8
	float m_fRealGroundDist;  // 0xBC
	float m_fTargetBeta;   // 0xC0
	float m_fTimeElapsedFloat;  // 0xC4
	float m_fTilt;    // 0xC8
	float m_fTiltSpeed;   // 0xCC
	float m_fTransitionBeta;  // 0xD0
	float m_fTrueBeta;   // 0xD4
	float m_fTrueAlpha;   // 0xD8
	float m_fInitialPlayerOrientation; // 0xDC
	float Alpha;    // 0xE0
	float AlphaSpeed;   // 0xE4
	float FOV;    // 0xE8
	float FOVSpeed;    // 0xEC
	float Beta;    // 0xF0
	float BetaSpeed;   // 0xF4
	float Distance;    // 0xF8
	float DistanceSpeed;   // 0xFC
	float CA_MIN_DISTANCE;   // 0x100
	float CA_MAX_DISTANCE;   // 0x104
	float SpeedVar;    // 0x108
	float m_fTargetZoomGroundOne;  // 0x10C
	float m_fTargetZoomGroundTwo;  // 0x110
	float m_fTargetZoomGroundThree;  // 0x114
	float m_fTargetZoomOneZExtra;  // 0x118
	float m_fTargetZoomTwoZExtra;  // 0x11C
	float m_fTargetZoomThreeZExtra;  // 0x120
	float m_fTargetZoomZCloseIn;  // 0x124
	float m_fMinRealGroundDist;  // 0x128
	float m_fTargetCloseInDist;  // 0x12C
	CVector m_cvecSourceSpeedOverOneFrame; // 0x130
	CVector m_cvecTargetSpeedOverOneFrame; // 0x140
	CVector m_cvecUpOverOneFrame;  // 0x150
	CVector m_cvecTargetCoorsForFudgeInter; // 0x160
	CVector m_cvecCamFixedModeVector; // 0x170
	CVector m_cvecCamFixedModeSource; // 0x180
	CVector m_cvecCamFixedModeUpOffSet; // 0x190
	CVector m_vecLastAboveWaterCamPosition; // 0x1A0
	CVector m_vecBufferedPlayerBodyOffset; // 0x1B0
	CVector Front;    // 0x1C0
	CVector Source;    // 0x1D0 ok
	CVector SourceBeforeLookBehind;  // 0x1E0
	CVector Up;    // 0x1F0
	CVector m_arrPreviousVectors[NUMBER_OF_VECTORS_FOR_AVERAGE]; // 0x200
	CVector unk_220[4];   // 0x220
	int32 unk_260[4];   // 0x260
	int32 unk_270;    // 0x270
	CEntity *CamTargetEntity;  // 0x274
	float m_fCameraDistance;  // 0x278
	float m_fIdealAlpha;   // 0x27C
	float m_fPlayerVelocity;  // 0x280
	CVehicle *m_pLastCarEntered;  // 0x284
	CPed *m_pLastPedLookedAt;  // 0x288
	bool m_bFirstPersonRunAboutActive; // 0x28C
	int32 unk_290, unk_294;   // 0x290
	uint8 unk_298[8];
	CVector unk_2A0;   // 0x2A0, copy of Source

	void ResetPlayerVelocity() { m_fPlayerVelocity = 0.0f; } // inline in CCamera::Init, name ours
	CCam() { Init(); }
	void Init();
	void Process();
	void ProcessSpecialHeightRoutines();
	void GetVectorsReadyForRsl();
	bool GetBoatLook_L_R_HeightOffset(float &offset);
	void LookBehind();
	void LookLeft(); // 278f90, not in the tables
	void LookRight(); // 279778, not in the tables
	void ClipIfPedInFrontOfPlayer();
	void KeepTrackOfTheSpeed(const CVector &source, const CVector &target, const CVector &up, const float &alpha,
		const float &beta, const float &fov);
	bool Using3rdPersonMouseCam();
	bool GetWeaponFirstPersonOn();
	void SetPlayerVelocity(float velocity) { m_fPlayerVelocity = velocity; }
	bool IsTargetInWater(const CVector &camCoors);
	void MakePedsCloseToCamVanish();
	CVector GetFreeAimPositionAbovePlayer(CPed *ped);
	bool RotCamIfInFrontCar(const CVector &targetCoors, float targetOrientation);
	void Process_1stPerson(const CVector &cameraTarget, float, float, float);
	void Process_BehindCar(const CVector &cameraTarget, float targetOrientation, float, float);
	void Process_Fight_Cam(const CVector &cameraTarget, float targetOrientation, float, float);
	void Process_Fixed(const CVector &cameraTarget, float, float, float);
	void Process_FlyBy(const CVector &, float, float, float);
	void Process_M16_1stPerson(const CVector &cameraTarget, float, float, float);
	void Process_Player_Fallen_Water(const CVector &cameraTarget, float targetOrientation, float, float);
	void Process_SpecialFixedForSyphon(const CVector &cameraTarget, float, float, float);
	bool Process_WheelCam(const CVector &, float, float, float);
	bool unk_2999d0();   // always false
	void ClampSourceInArea(); // 0x299930, name ours
	void Process_AimWeapon(const CVector &cameraTarget, float targetOrientation, float, float);
	void Process_FollowPed_SA(const CVector &cameraTarget, float targetOrientation, float, float);
	void Process_FollowCar_SA(const CVector &cameraTarget, float targetOrientation, float, float);
	void Process_LightHouse(const CVector &cameraTarget, float, float, float);
	void Process_Circle(const CVector &cameraTarget, float, float, float);
	void ProcessPedsDeadBaby();
	bool ProcessArrestCamOne();
	bool ProcessArrestCamTwo();
	bool GetLookAlongGroundPos(CEntity *target, CPed *cop, CVector &targetCoors, CVector &sourceOut);
	bool GetLookFromLampPostPos(CEntity *target, CPed *cop, CVector &targetCoors, CVector &sourceOut);
	bool GetLookOverShoulderPos(CEntity *target, CPed *cop, CVector &targetCoors, CVector &sourceOut);
	float CalculateBoundingSphereForCam();
	void ShrinkCamUntilItFits(float minNear);
	bool DoGeometryAvoidance(const CVector &targetCoors, EFrontResolve resolve);
	void FixSourceAboveWaterLevel(const CVector &targetCoors);
};

class CCamPathSplines {
public:
	float *m_arr_PathData;
	CCamPathSplines() { m_arr_PathData = nil; }
};

struct CTrainCamNode // 0x50
{
	CVector m_cvecCamPosition;
	CVector m_cvecPointToLookAt;
	CVector m_cvecMinPointInRange;
	CVector m_cvecMaxPointInRange;
	float m_fDesiredFOV; // 0x40
	float m_fNearClip; // 0x44
};

struct CQueuedMode // 0xC
{
	int16 Mode;
	float Duration;
	int16 MinZoom;
	int16 MaxZoom;
};

enum { LOOKING_BEHIND, LOOKING_LEFT, LOOKING_RIGHT, LOOKING_FORWARD };
enum { FADE_0, FADE_1, FADE_2, FADE_OUT = 0, FADE_IN, FADE_NONE };
enum { NONE = 0, INTERPOLATION, JUMP_CUT };
enum { CAMCONTROL_GAME, CAMCONTROL_SCRIPT, CAMCONTROL_OBBE };

class CCamera : public CPlaceable {
public:
	bool m_bAboveGroundTrainNodesLoaded; // 0x50
	bool m_bBelowGroundTrainNodesLoaded; // 0x54
	bool m_bCamDirectlyBehind;  // 0x58
	bool m_bCamDirectlyInFront;  // 0x5C
	bool m_bCameraJustRestored;  // 0x60
	bool m_bcutsceneFinished;  // 0x64
	bool m_bCullZoneChecksOn;  // 0x68
	bool m_bFirstPersonBeingUsed;  // 0x6C
	bool m_bJustJumpedOutOf1stPersonBecauseOfTarget; // 0x70
	bool m_bIdleOn;    // 0x74
	bool m_bInATunnelAndABigVehicle; // 0x78
	bool m_bInitialNodeFound;  // 0x7C
	bool m_bInitialNoNodeStaticsSet; // 0x80
	bool m_bIgnoreFadingStuffForMusic; // 0x84
	bool m_bPlayerIsInGarage;  // 0x88
	bool m_bPlayerWasOnBike;  // 0x8C
	bool m_bJustCameOutOfGarage;  // 0x90
	bool m_bJustInitalised;   // 0x94
	uint8 m_bJust_Switched;   // 0x98 ok
	bool m_bLookingAtPlayer;  // 0x9C
	bool m_bLookingAtVector;  // 0xA0
	bool m_bMoveCamToAvoidGeom;  // 0xA4
	bool m_bObbeCinematicPedCamOn;  // 0xA8
	bool m_bObbeCinematicCarCamOn;  // 0xAC
	bool m_bRestoreByJumpCut;  // 0xB0
	bool m_bUseNearClipScript;  // 0xB4
	bool m_bStartInterScript;  // 0xB8
	uint8 m_bStartingSpline;  // 0xBC
	bool m_bTargetJustBeenOnTrain;  // 0xC0
	bool m_bTargetJustCameOffTrain;  // 0xC4
	bool m_bUseSpecialFovTrain;  // 0xC8
	bool m_bUseTransitionBeta;  // 0xCC
	bool m_bUseScriptZoomValuePed;  // 0xD0
	bool m_bUseScriptZoomValueCar;  // 0xD4
	bool m_bWaitForInterpolToFinish; // 0xD8
	bool m_bItsOkToLookJustAtThePlayer; // 0xDC
	bool m_bWantsToSwitchWidescreenOff; // 0xE0
	bool m_WideScreenOn;   // 0xE4
	bool m_1rstPersonRunCloseToAWall; // 0xE8
	bool m_bHeadBob;   // 0xEC
	bool m_bVehicleSuspenHigh;  // 0xF0
	bool m_bEnable1rstPersonCamCntrlsScript; // 0xF4
	bool m_bAllow1rstPersonWeaponsCamera; // 0xF8
	bool m_bPedZoomSwitchFrozen;    // 0xFC
	bool m_bFailedCullZoneTestPreviously; // 0x100
	bool m_FadeTargetIsSplashScreen; // 0x104
	bool WorldViewerBeingUsed;  // 0x108
	uint8 ActiveCam;   // 0x10C ok
	uint32 m_uiCamShakeStart;  // 0x110 ok
	uint32 m_uiFirstPersonCamLastInputTime; // 0x114
	uint32 m_uiLongestTimeInMill;  // 0x118
	uint32 m_uiNumberOfTrainCamNodes; // 0x11C
	uint8 m_uiTransitionJUSTStarted; // 0x120
	uint8 m_uiTransitionState;  // 0x121
	uint32 m_uiTimeLastChange;  // 0x124
	uint32 m_uiTimeWeLeftIdle_StillNoInput; // 0x128
	uint32 m_uiTimeWeEnteredIdle;  // 0x12C
	uint32 m_uiTimeTransitionStart;  // 0x130
	uint32 m_uiTransitionDuration;  // 0x134
	uint32 m_uiTransitionDurationTargetCoors; // 0x138
	int32 m_iWorkOutSpeedThisNumFrames; // 0x13C
	int32 m_iNumFramesSoFar;  // 0x140
	int32 m_iCurrentTrainCamNode;  // 0x144
	int32 m_iCheckCullZoneThisNumFrames; // 0x148
	int32 m_iZoneCullFrameNumWereAt; // 0x14C
	int32 WhoIsInControlOfTheCamera; // 0x150
	float CamFrontXNorm;   // 0x154 ok
	float CamFrontYNorm;   // 0x158 ok
	float CarZoomIndicator;   // 0x15C
	float CarZoomValue;   // 0x160
	float CarZoomValueSmooth;  // 0x164
	float DistanceToWater;   // 0x168
	float FOVDuringInter;   // 0x16C
	float LODDistMultiplier;  // 0x170 ok
	float GenerationDistMultiplier;  // 0x174
	float m_fAlphaSpeedAtStartInter; // 0x178
	float m_fAlphaWhenInterPol;  // 0x17C
	float m_fAlphaDuringInterPol;  // 0x180
	float m_fBetaDuringInterPol;  // 0x184
	float m_fBetaSpeedAtStartInter;  // 0x188
	float m_fBetaWhenInterPol;  // 0x18C
	float m_fFOVWhenInterPol;  // 0x190
	float m_fFOVSpeedAtStartInter;  // 0x194
	float m_fStartingBetaForInterPol; // 0x198
	float m_fStartingAlphaForInterPol; // 0x19C
	float m_PedOrientForBehindOrInFront; // 0x1A0
	float m_CameraAverageSpeed;  // 0x1A4 ok
	float m_CameraSpeedSoFar;  // 0x1A8
	float m_fCamShakeForce;   // 0x1AC ok
	float m_fCarZoomValueScript;  // 0x1B0
	float m_fFovForTrain;   // 0x1B4
	float m_fFOV_Wide_Screen;  // 0x1B8
	float m_fNearClipScript;  // 0x1BC
	float m_fOldBetaDiff;   // 0x1C0
	float m_fPedZoomValue;   // 0x1C4
	float m_fPedZoomValueScript;  // 0x1C8
	float m_fPedZoomValueSmooth;  // 0x1CC
	float m_fPositionAlongSpline;  // 0x1D0
	float m_ScreenReductionPercentage; // 0x1D4
	float m_ScreenReductionSpeed;  // 0x1D8
	float m_AlphaForPlayerAnim1rstPerson; // 0x1DC
	float Orientation;   // 0x1E0 ok
	float PedZoomIndicator;   // 0x1E4
	float PlayerExhaustion;   // 0x1E8
	float SoundDistUp;   // 0x1EC
	float SoundDistUpAsRead;  // 0x1F0
	float SoundDistUpAsReadOld;  // 0x1F4
	float m_fAvoidTheGeometryProbsTimer; // 0x1F8
	int16 m_nAvoidTheGeometryProbsDirn; // 0x1FC
	float m_fWideScreenReductionAmount; // 0x200
	float m_fStartingFOVForInterPol; // 0x204
	float m_fMouseAccelHorzntl;  // 0x208 static in Vice City
	float m_fMouseAccelVertical;  // 0x20C
	float m_f3rdPersonCHairMultX;  // 0x210
	float m_f3rdPersonCHairMultY;  // 0x214
	CCam Cams[3];    // 0x220 ok
	CGarage *pToGarageWeAreIn;  // 0xA30
	CGarage *pToGarageWeAreInForHackAvoidFirstPerson; // 0xA34
	CQueuedMode m_PlayerMode;  // 0xA38
	CQueuedMode PlayerWeaponMode;  // 0xA44 ok
	CVector m_PreviousCameraPosition; // 0xA50
	CVector m_RealPreviousCameraPosition; // 0xA60 ok
	CVector m_cvecAimingTargetCoors; // 0xA70
	CVector m_vecFixedModeVector;  // 0xA80
	CVector m_vecFixedModeSource;  // 0xA90
	CVector m_vecFixedModeUpOffSet;  // 0xAA0
	CVector m_vecCutSceneOffset;  // 0xAB0
	CVector m_cvecStartingSourceForInterPol; // 0xAC0
	CVector m_cvecStartingTargetForInterPol; // 0xAD0
	CVector m_cvecStartingUpForInterPol; // 0xAE0
	CVector m_cvecSourceSpeedAtStartInter; // 0xAF0
	CVector m_cvecTargetSpeedAtStartInter; // 0xB00
	CVector m_cvecUpSpeedAtStartInter; // 0xB10
	CVector m_vecSourceWhenInterPol; // 0xB20
	CVector m_vecTargetWhenInterPol; // 0xB30
	CVector m_vecUpWhenInterPol;  // 0xB40
	CVector m_vecClearGeometryVec;  // 0xB50
	CVector m_vecGameCamPos;  // 0xB60 ok
	CVector SourceDuringInter;  // 0xB70
	CVector TargetDuringInter;  // 0xB80
	CVector UpDuringInter;   // 0xB90
	RslCamera *m_pRslCamera;  // 0xBA0
	CEntity *pTargetEntity;   // 0xBA4 ok
	CCamPathSplines m_arrPathArray[MAX_NUM_OF_SPLINETYPES]; // 0xBA8
	CTrainCamNode m_arrTrainCamNode[MAX_NUM_OF_NODES]; // 0xBC0
	CMatrix m_cameraMatrix;   // 0x1B60
	uint8 m_bFading;   // 0x1BB0 ok
	uint8 m_bFadingStatusForScript;  // 0x1BB1 ok
	float m_fFLOATingFade;   // 0x1BB4 ok
	bool m_bGarageFixedCamPositionSet; // 0x1BB8
	bool m_vecDoingSpecialInterPolation; // 0x1BBC
	bool m_bScriptParametersSetForInterPol; // 0x1BC0
	uint8 m_bMusicFading;   // 0x1BC4
	uint8 unk_1BC5;    // 0x1BC5
	int32 unk_1BC8, unk_1BCC;  // 0x1BC8, not seen in use
	CMatrix m_viewMatrix;   // 0x1BD0
	const CMatrix &GetViewMatrix() const { return m_viewMatrix; }
	CVector m_vecFrustumNormalRight;  // 0x1C20
	CVector m_vecFrustumNormalLeft;  // 0x1C30
	CVector m_vecFrustumNormalBottom;  // 0x1C40
	CVector m_vecFrustumNormalTop;  // 0x1C50
	CVector m_vecOldSourceForInter;  // 0x1C60
	CVector m_vecOldFrontForInter;  // 0x1C70
	CVector m_vecOldUpForInter;  // 0x1C80
	float m_vecOldFOVForInter;  // 0x1C90
	float m_fFLOATingFadeMusic;  // 0x1C94
	float m_fTimeToFadeOut;   // 0x1C98
	float m_fTimeToFadeMusic;  // 0x1C9C
	float m_fFractionInterToStopMoving; // 0x1CA0
	float m_fFractionInterToStopCatchUp; // 0x1CA4
	float m_fFractionInterToStopMovingTarget; // 0x1CA8
	float m_fFractionInterToStopCatchUpTarget; // 0x1CAC
	float m_fGaitSwayBuffer;  // 0x1CB0
	float m_fScriptPercentageInterToStopMoving; // 0x1CB4
	float m_fScriptPercentageInterToCatchUp; // 0x1CB8
	uint32 m_fScriptTimeForInterPolation; // 0x1CBC
	int16 m_iFadingDirection;  // 0x1CC0
	int32 m_iModeObbeCamIsInForCar;  // 0x1CC4
	int16 m_iModeToGoTo;   // 0x1CC8
	int16 m_iMusicFadingDirection;  // 0x1CCA
	int16 m_iTypeOfSwitch;   // 0x1CCC
	uint32 m_uiFadeTimeStarted;  // 0x1CD0
	uint32 m_uiFadeTimeStartedMusic; // 0x1CD4
	CMBlur m_mblur;    // 0x1CD8
	void SetDrunkBlur(float f) { m_mblur.SetDrunkBlur(f); }
	int32 m_imotionBlurAddAlpha;  // 0x1D08
	int32 unk_1D0C;    // 0x1D0C

	static bool m_bUseMouse3rdPerson;

	CCamera() { Init(); }
	void Init();
	void Process();
	void CamControl();
	void UpdateTargetEntity();
	void UpdateSoundDistances();
	void CamShake(float strength, float x, float y, float z);
	uint8 Get_Just_Switched_Status();
	void AvoidTheGeometry(const CVector &source, const CVector &targetPos, CVector &newSource, float fov);
	bool GetArrPosForVehicleType(eVehicleAppearance apperance, int32 &index);
	void TakeControl(CEntity *target, int16 mode, int16 typeOfSwitch, int32 controller);
	void TakeControlNoEntity(const CVector &position, int16 typeOfSwitch, int32 controller);
	void TakeControlWithSpline(int16 typeOfSwitch);
	void Restore();
	void ClearDrunkBlur()
	{
		m_mblur.ClearDrunkBlur();
	} // inline, name ours: CGameLogic::RestorePlayerStuffDuringResurrection
	void ResetBlur() { m_mblur.Reset(); } // inline, name ours: COMMAND_SWITCH_SECURITY_CAMERA
	void RestoreWithJumpCut(bool unk);
	void SetCamPositionForFixedMode(const CVector &source, const CVector &upOffset);
	void StartTransition(int16 mode);
	void StartTransitionWhenNotFinishedInter(int16 mode);
	void StoreValuesDuringInterPol(CVector &source, CVector &target, CVector &up, float &fov);
	void SetWideScreenOn();
	void SetWideScreenOff();
	void ProcessWideScreenOn();
	void DrawBordersForWideScreen();
	bool IsItTimeForNewcam(int32 obbeMode, int32 time);
	bool TryToStartNewCamMode(int32 obbeMode);
	void DontProcessObbeCinemaCamera();
	void ProcessObbeCinemaCameraCar();
	void ProcessObbeCinemaCameraHeli();
	void ProcessObbeCinemaCameraPed();
	void LoadTrainCamNodes(const char *name);
	void Process_Train_Camera_Control();
	void LoadPathSplines(uint32 file);
	void DeleteCutSceneCamDataMemory();
	void FinishCutscene();
	float GetPositionAlongSpline();
	uint32 GetCutSceneFinishTime();
	void SetCamCutSceneOffSet(const CVector &pos);
	void SetPercentAlongCutScene(float percent);
	void SetParametersForScriptInterpolation(float stopMoving, float catchUp, uint32 time);
	void SetZoomValueFollowPedScript(int16 dist);
	void SetZoomValueCamStringScript(int16 dist);
	void SetNearClipScript(float clip);
	void ProcessFade();
	void ProcessMusicFade();
	void Fade(float timeout, int16 direction);
	void SetFadeColour(uint8 r, uint8 g, uint8 b);
	uint8 GetFading();
	uint8 GetFadingStatusForScript();
	int32 GetFadingDirection();
	int32 GetScreenFadeStatus();
	void RenderMotionBlur();
	void UpdatePlayerVehicleSpeedBlur();
	int32 GetLookDirection();
	bool GetLookingForwardFirstPerson();
	bool GetLookingLRBFirstPerson();
	void SetCameraDirectlyInFrontForFollowPed_CamOnAString();
	void SetCameraDirectlyBehindForFollowPed_CamOnAString();
	void SetNewPlayerWeaponMode(int16 mode, int16 minZoom, int16 maxZoom);
	void ClearPlayerWeaponMode();
	void UpdateAimingCoors(const CVector &coors);
	bool Find3rdPersonCamTargetVector(float dist, CVector pos, CVector &source, CVector &target);
	float Find3rdPersonQuickAimPitch();
	bool Using1stPersonWeaponMode();
	void SetRslCamera(RslCamera *camera);
	CVector &GetGameCamPosition();
	void CalculateDerivedValues();
	void UpdateViewMatrix();
	bool IsSphereVisible(const CVector &center, float radius, const CMatrix *mat);
	bool IsSphereVisible(const CVector &center, float radius);
};
extern CCamera TheCamera;
void MakeAngleLessThan180(float &angle); // 0x277E28
void CamShakeNoPos(CCamera *camera, float strength);
void WellBufferMe(
	float target, float *currentValue, float *currentSpeed, float maxSpeed, float acceleration, bool isAngle);
