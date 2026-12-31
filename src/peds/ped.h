// CPed. Order of the members as in the Vice City class; the offsets come from the constructor (0x1D1DF0) and the code
// that uses them
#pragma once
#include "physical.h"
#include "pedik.h"
#include "pedtype.h"
#include "weapon.h"
#include "eventlist.h"
#include "crime.h"
class CVehicle;
class CObject;
class CFire;
class CAccident;
class CPedAttractor;
class CPad;
enum { ATTACK_IN_PROGRESS, CANT_ATTACK, WATCH_UNTIL_HE_DISAPPEARS };
enum eFormation {
	FORMATION_UNDEFINED,
	FORMATION_REAR,
	FORMATION_REAR_LEFT,
	FORMATION_REAR_RIGHT,
	FORMATION_FRONT_LEFT,
	FORMATION_FRONT_RIGHT,
	FORMATION_LEFT,
	FORMATION_RIGHT,
	FORMATION_FRONT
};
enum FightState { FIGHTSTATE_MOVE_FINISHED = -2, FIGHTSTATE_JUST_ATTACKED, FIGHTSTATE_NO_MOVE, FIGHTSTATE_1 };
enum PedRouteType { PEDROUTE_STOP_WHEN_DONE = 1, PEDROUTE_GO_BACKWARD_WHEN_DONE, PEDROUTE_GO_TO_START_WHEN_DONE };
enum FightMoveHitLevel { HITLEVEL_NULL, HITLEVEL_GROUND, HITLEVEL_LOW, HITLEVEL_MEDIUM, HITLEVEL_HIGH };
enum ePedPieceTypes {
	PEDPIECE_TORSO,
	PEDPIECE_MID,
	PEDPIECE_LEFTARM,
	PEDPIECE_RIGHTARM,
	PEDPIECE_LEFTLEG,
	PEDPIECE_RIGHTLEG,
	PEDPIECE_HEAD
};
enum eWaitState {
	WAITSTATE_FALSE,
	WAITSTATE_TRAFFIC_LIGHTS,
	WAITSTATE_CROSS_ROAD,
	WAITSTATE_CROSS_ROAD_LOOK,
	WAITSTATE_LOOK_PED,
	WAITSTATE_LOOK_SHOP,
	WAITSTATE_LOOK_ACCIDENT,
	WAITSTATE_FACEOFF_GANG,
	WAITSTATE_DOUBLEBACK,
	WAITSTATE_HITWALL,
	WAITSTATE_TURN180,
	WAITSTATE_SURPRISE,
	WAITSTATE_STUCK,
	WAITSTATE_LOOK_ABOUT,
	WAITSTATE_PLAYANIM_DUCK,
	WAITSTATE_PLAYANIM_COWER,
	WAITSTATE_PLAYANIM_TAXI,
	WAITSTATE_PLAYANIM_HANDSUP,
	WAITSTATE_PLAYANIM_HANDSCOWER,
	WAITSTATE_PLAYANIM_CHAT,
	WAITSTATE_FINISH_FLEE,
	WAITSTATE_SIT_DOWN,
	WAITSTATE_SIT_DOWN_RVRS,
	WAITSTATE_SIT_UP,
	WAITSTATE_SIT_IDLE,
	WAITSTATE_USE_ATM,
	WAITSTATE_SUN_BATHE_PRE,
	WAITSTATE_SUN_BATHE_DOWN,
	WAITSTATE_SUN_BATHE_IDLE,
	WAITSTATE_RIOT,
	WAITSTATE_FAST_FALL,
	WAITSTATE_BOMBER,
	WAITSTATE_STRIPPER,
	WAITSTATE_GROUND_ATTACK,
	WAITSTATE_LANCESITTING,
	WAITSTATE_PLAYANIM_HANDSUP_SIMPLE
};
enum eObjective {
	OBJECTIVE_NONE,
	OBJECTIVE_WAIT_ON_FOOT,
	OBJECTIVE_WAIT_ON_FOOT_FOR_COP,
	OBJECTIVE_FLEE_ON_FOOT_TILL_SAFE,
	OBJECTIVE_GUARD_SPOT,
	OBJECTIVE_GUARD_AREA,
	OBJECTIVE_WAIT_IN_CAR,
	OBJECTIVE_WAIT_IN_CAR_THEN_GET_OUT,
	OBJECTIVE_KILL_CHAR_ON_FOOT,
	OBJECTIVE_KILL_CHAR_ANY_MEANS,
	OBJECTIVE_FLEE_CHAR_ON_FOOT_TILL_SAFE,
	OBJECTIVE_FLEE_CHAR_ON_FOOT_ALWAYS,
	OBJECTIVE_GOTO_CHAR_ON_FOOT,
	OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING,
	OBJECTIVE_HASSLE_CHAR,
	OBJECTIVE_FOLLOW_CHAR_IN_FORMATION,
	OBJECTIVE_LEAVE_CAR,
	OBJECTIVE_ENTER_CAR_AS_PASSENGER,
	OBJECTIVE_ENTER_CAR_AS_DRIVER,
	OBJECTIVE_FOLLOW_CAR_IN_CAR,
	OBJECTIVE_FIRE_AT_OBJECT_FROM_VEHICLE,
	OBJECTIVE_DESTROY_OBJECT,
	OBJECTIVE_DESTROY_CAR,
	OBJECTIVE_GOTO_AREA_ANY_MEANS,
	OBJECTIVE_GOTO_AREA_ON_FOOT,
	OBJECTIVE_RUN_TO_AREA,
	OBJECTIVE_GOTO_AREA_IN_CAR,
	OBJECTIVE_FOLLOW_CAR_ON_FOOT_WITH_OFFSET,
	OBJECTIVE_GUARD_ATTACK,
	OBJECTIVE_SET_LEADER,
	OBJECTIVE_FOLLOW_ROUTE,
	OBJECTIVE_SOLICIT_VEHICLE,
	OBJECTIVE_HAIL_TAXI,
	OBJECTIVE_CATCH_TRAIN,
	OBJECTIVE_BUY_ICE_CREAM,
	OBJECTIVE_STEAL_ANY_CAR,
	OBJECTIVE_STEAL_ANY_MISSION_CAR,
	OBJECTIVE_MUG_CHAR,
	OBJECTIVE_LEAVE_CAR_AND_DIE,
	OBJECTIVE_GOTO_SEAT_ON_FOOT,
	OBJECTIVE_GOTO_ATM_ON_FOOT,
	OBJECTIVE_FLEE_CAR,
	OBJECTIVE_SUN_BATHE,
	OBJECTIVE_GOTO_BUS_STOP_ON_FOOT,
	OBJECTIVE_GOTO_PIZZA_ON_FOOT,
	OBJECTIVE_GOTO_SHELTER_ON_FOOT,
	OBJECTIVE_AIM_GUN_AT,
	OBJECTIVE_WANDER,
	OBJECTIVE_WAIT_ON_FOOT_AT_SHELTER,
	OBJECTIVE_SPRINT_TO_AREA,
	OBJECTIVE_KILL_CHAR_ON_BOAT,
	OBJECTIVE_SOLICIT_FOOT,
	OBJECTIVE_WAIT_ON_FOOT_AT_BUS_STOP,
	OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT,
	OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN,
	OBJ_55,
	OBJ_56,
	OBJ_57,
	OBJ_58,
	OBJ_59
};
enum PedLineUpPhase { LINE_UP_TO_CAR_START, LINE_UP_TO_CAR_END, LINE_UP_TO_CAR_2, LINE_UP_TO_CAR_FALL };
enum PedOnGroundState { NO_PED, PED_IN_FRONT_OF_ATTACKER, PED_ON_THE_FLOOR, PED_DEAD_ON_THE_FLOOR };
enum PointBlankNecessity { NO_POINT_BLANK_PED, POINT_BLANK_FOR_WANTED_PED, POINT_BLANK_FOR_SOMEONE_ELSE };
enum PedState {
	PED_NONE,
	PED_IDLE,
	PED_LOOK_ENTITY,
	PED_LOOK_HEADING,
	PED_WANDER_RANGE,
	PED_WANDER_PATH,
	PED_SEEK_POS,
	PED_SEEK_ENTITY,
	PED_FLEE_POS,
	PED_FLEE_ENTITY,
	PED_PURSUE,
	PED_FOLLOW_PATH,
	PED_SNIPER_MODE,
	PED_ROCKET_MODE,
	PED_DUMMY,
	PED_PAUSE,
	PED_ATTACK,
	PED_FIGHT,
	PED_FACE_PHONE,
	PED_MAKE_CALL,
	PED_CHAT,
	PED_MUG,
	PED_AIM_GUN,
	PED_AI_CONTROL,
	PED_SEEK_CAR,
	PED_SEEK_IN_BOAT,
	PED_FOLLOW_ROUTE,
	PED_CPR,
	PED_SOLICIT,
	PED_BUY_ICECREAM,
	PED_INVESTIGATE,
	PED_STEP_AWAY,
	PED_ON_FIRE,
	PED_SUN_BATHE,
	PED_FLASH,
	PED_JOG,
	PED_ANSWER_MOBILE,
	PED_UNKNOWN,
	PED_STATES_NO_AI,
	PED_ABSEIL,
	PED_SIT,
	PED_JUMP,
	PED_FALL,
	PED_GETUP,
	PED_STAGGER,
	PED_DIVE_AWAY,
	PED_STATES_NO_ST,
	PED_ENTER_TRAIN,
	PED_EXIT_TRAIN,
	PED_ARREST_PLAYER,
	PED_DRIVING,
	PED_PASSENGER,
	PED_TAXI_PASSENGER,
	PED_OPEN_DOOR,
	PED_DIE,
	PED_DEAD,
	PED_CARJACK,
	PED_DRAG_FROM_CAR,
	PED_ENTER_CAR,
	PED_STEAL_CAR,
	PED_EXIT_CAR,
	PED_HANDS_UP,
	PED_ARRESTED,
	PED_DEPLOY_STINGER
};
enum eMoveState { PEDMOVE_NONE, PEDMOVE_STILL, PEDMOVE_WALK, PEDMOVE_JOG, PEDMOVE_RUN, PEDMOVE_SPRINT, PEDMOVE_THROWN };
enum PedNode {
	PED_TORSO = 0,
	PED_MID,
	PED_HEAD,
	PED_UPPERARML,
	PED_UPPERARMR,
	PED_HANDL,
	PED_HANDR,
	PED_UPPERLEGL,
	PED_UPPERLEGR,
	PED_FOOTL,
	PED_FOOTR,
	PED_LOWERLEGR,
	PED_LOWERLEGL,
	PED_FOREARML,
	PED_FOREARMR,
	PED_CLAVICLEL,
	PED_CLAVICLER,
	PED_NECK,
	PED_NODE_MAX
};
enum { ENDFIGHT_NORMAL, ENDFIGHT_WITH_A_STEP, ENDFIGHT_FAST };
enum { RANDOM_CHAR = 1, MISSION_CHAR, UNK_CHAR };
struct CPathNode { // size 0x14 ok; order of the members as in Vice City
	int16 prevIndex, nextIndex; // 0x0, -1 set by the constructor of CPathNodeObj
	int16 x, y, z;   // 0x4, eighths of a metre
	int16 distance;   // 0xA
	int16 firstLink;  // 0xC
	uint8 width;   // 0xE
	uint8 group;   // 0xF ok
	uint8 numLinks : 4, bDeadEnd : 1, bDisabled : 1, bBetweenLevels : 1, bUseInRoadBlock : 1; // 0x10 ok
	uint8 bWaterPath : 1, bOnlySmallBoats : 1, bSelected : 1, speedLimit : 2, : 3; // bits 8..12
	uint8 spawnRate : 4, flagsC : 4; // 0x12 ok
	uint8 unk_13;
	float GetX() { return x / 8.0f; }
	float GetY() { return y / 8.0f; }
	float GetZ() { return z / 8.0f; }
	bool HasDivider() { return width != 0; }
	int16 GetFirstLink()
	{
		return firstLink;
	} //! MAYBE: name ours; CCarCtrl::PickNextNodeToChaseCar reads the member through a function
	float GetDividerWidth() { return width / (2 * 8.0f); }
	CVector GetPosition() const { return CVector(x / 8.0f, y / 8.0f, z / 8.0f); }
	void GetPosition(CVector &pos) const
	{
		pos.x = x / 8.0f;
		pos.y = y / 8.0f;
		pos.z = z / 8.0f;
	}
	CVector2D GetPosition2D() const { return CVector2D(x / 8.0f, y / 8.0f); }
	void GetPosition2D(CVector2D &pos) const
	{
		pos.x = x / 8.0f;
		pos.y = y / 8.0f;
	}
	void SetPosition(const CVector *pos)
	{
		x = (int16)(pos->x * 8.0f);
		y = (int16)(pos->y * 8.0f);
		z = (int16)(pos->z * 8.0f);
	}
	CPathNode *GetPrev();
	CPathNode *GetNext();
	void SetPrev(CPathNode *node);
	void SetNext(CPathNode *node);
};
struct CPathNodeObj : public CPathNode {
	CPathNodeObj()
	{
		prevIndex = -1;
		nextIndex = -1;
	}
};
class CRange2D;
class CPedSpeech {
public: // size 0x10, a class of its own: the constructor of CPed fills it through its address; name ours
	uint32 m_lastSoundStart; // 0x0
	uint32 m_soundStart; // 0x4
	uint16 m_lastQueuedSound; // 0x8
	uint16 m_queuedSound; // 0xA
	uint8 m_canTalk; // 0xC
	void Init()
	{
		m_lastSoundStart = 0;
		m_soundStart = 0;
		m_lastQueuedSound = 209;
		m_queuedSound = 209;
		m_canTalk = 1;
	} // 209: SOUND_NO_SOUND
};
class CPed : public CPhysical {
public: // size 0x7F0 ok
	CStoredCollPoly m_collPoly; // 0x150, valid at 0x180
	float m_fCollisionSpeed; // 0x190 ok
	bool bIsStanding : 1; // 0x194 ok
	bool bWasStanding : 1; // ok
	uint32 bIsAttacking : 1;
	uint32 bIsPointingGunAt : 1;
	uint32 bIsLooking : 1;
	uint32 bKeepTryingToLook : 1;
	uint32 bIsRestoringLook : 1;
	uint32 bIsAimingGun : 1;
	uint32 bIsRestoringGun : 1;
	uint32 bCanPointGunAtTarget : 1;
	uint32 bIsTalking : 1;
	uint32 bIsInTheAir : 1;
	uint32 bIsLanding : 1;
	uint32 bIsRunning : 1;
	uint32 bHitSomethingLastFrame : 1;
	uint32 bVehEnterDoorIsBlocked : 1;
	uint32 bCanPedEnterSeekedCar : 1;
	uint32 bRespondsToThreats : 1;
	uint32 bRenderPedInCar : 1;
	uint32 bChangedSeat : 1;
	uint32 bUpdateAnimHeading : 1;
	uint32 bBodyPartJustCameOff : 1;
	uint32 bIsShooting : 1;
	uint32 bFindNewNodeAfterStateRestore : 1; // ok
	uint32 bHasACamera : 1; // ok
	uint32 bGonnaInvestigateEvent : 1;
	uint32 bPedIsBleeding : 1;
	uint32 bStopAndShoot : 1;
	uint32 bIsPedDieAnimPlaying : 1;
	uint32 bUsePedNodeSeek : 1;
	uint32 bObjectiveCompleted : 1;
	uint32 bScriptObjectiveCompleted : 1;
	uint32 bKindaStayInSamePlace : 1; // 0x198 bit 0
	uint32 bBeingChasedByPolice : 1;
	uint32 bNotAllowedToDuck : 1;
	uint32 bCrouchWhenShooting : 1;
	uint32 bIsDucking : 1;
	uint32 bGetUpAnimStarted : 1;
	uint32 bDoBloodyFootprints : 1;
	uint32 bFleeAfterExitingCar : 1;
	uint32 bWanderPathAfterExitingCar : 1;
	uint32 bIsLeader : 1;
	uint32 bDontDragMeOutCar : 1;
	uint32 m_ped_flagF8 : 1;
	uint32 bWillBeQuickJacked : 1;
	uint32 bCancelEnteringCar : 1;
	uint32 bObstacleShowedUpDuringKillObjective : 1;
	uint32 bDuckAndCover : 1;
	uint32 bStillOnValidPoly : 1; // bit 16
	uint32 bAllowMedicsToReviveMe : 1;
	uint32 bResetWalkAnims : 1;
	uint32 bStartWanderPathOnFoot : 1;
	uint32 bOnBoat : 1;
	uint32 bBusJacked : 1;
	uint32 bGonnaKillTheCarJacker : 1;
	uint32 bFadeOut : 1;
	uint32 bKnockedUpIntoAir : 1; // ok
	uint32 bHitSteepSlope : 1;
	uint32 bCullExtraFarAway : 1;
	uint32 bClearObjective : 1;
	uint32 bTryingToReachDryLand : 1;
	uint32 bCollidedWithMyVehicle : 1;
	uint32 bRichFromMugging : 1;
	uint32 bChrisCriminal : 1;
	uint32 bShakeFist : 1; // bit 32
	uint32 bNoCriticalHits : 1;
	uint32 bVehExitWillBeInstant : 1;
	uint32 bHasAlreadyBeenRecorded : 1;
	uint32 bFallenDown : 1;
	uint32 bDontAcceptIKLookAts : 1; // ok
	uint32 bReachedAttractorHeadingTarget : 1;
	uint32 bTurnedAroundOnAttractor : 1;
	uint32 bHasAlreadyUsedAttractor : 1; // bit 40
	uint32 bHasAlreadyStoleACar : 1;
	uint32 bCarPassenger : 1; // ok
	uint32 bFleeWhenStanding : 1;
	uint32 bGotUpOfMyOwnAccord : 1;
	uint32 bMiamiViceCop : 1; // ok
	uint32 bMoneyHasBeenGivenByScript : 1;
	uint32 bHasBeenPhotographed : 1;
	uint32 bIsDrowning : 1; // bit 48
	uint32 bDrownsInWater : 1; // ok
	uint32 bWaitForLeaderToComeCloser : 1;
	uint32 bHeldHostageInCar : 1;
	uint32 bUnk198_52 : 1; // one flag more than in Vice City between bits 50 and 57; which one is not settled
	uint32 bIsPlayerFriend : 1; // ok
	uint32 bHeadStuckInCollision : 1;
	uint32 bDeadPedInFrontOfCar : 1;
	uint32 bStayInCarOnJack : 1; // bit 56
	uint32 bDontFight : 1;
	uint32 bDoomAim : 1; // ok
	uint32 bCanBeShotInVehicle : 1; // ok
	uint32 bCanGiveUpSunbathing : 1; // ok
	uint32 bMakeFleeScream : 1;
	uint32 bPushedAlongByCar : 1;
	uint32 bRemoveMeWhenIGotIntoCar : 1;
	uint32 bIgnoreThreatsBehindObjects : 1; // 0x1A0 bit 0
	uint32 bNeverEverTargetThisPed : 1;
	uint32 bCrouchWhenScared : 1;
	uint32 bKnockedOffBike : 1; // ok
	uint32 b158_8 : 1;
	uint32 bCollectBusFare : 1;
	uint32 bBoughtIceCream : 1;
	uint32 bDonePositionOutOfCollision : 1;
	uint32 bCanAttackPlayerWithCops : 1;
	uint32 bNotAllowedToSitInFront : 1; // 9
	uint32 bOnlyAllowedToSitInFront : 1; // 10
	uint32 bUnk1A0_11 : 1;
	uint32 bUnk1A0_12 : 1;
	uint32 bOverrideMoveAnim : 1;
	uint16 m_gangFlags; // 0x1A2 ok
	uint32 bDoesntDropWeaponsOnDeath : 1; // bit 32 of 0x1A0: SetDead creates no pickups of the weapons of such a ped
	uint32 bUnk1A4_1 : 1; // set by the constructor
	uint32 bAttacksPlayerWithCops : 1;
	uint32 bUnk1A4_3 : 1;
	uint32 unk_1A4_4 : 4; // 4 in SetIdleAndResetAnim
	uint32 bCanBeTargettedByLeader
		: 1; // a follower of the player that can still be targeted (CPlayerPed::FindWeaponLockOnTarget)
	uint32 : 1;
	uint32 bUnk1A4_10 : 1;
	uint8 unk_1A6; // 100
	float unk_1A8; // 0x1A8, distance fallen: summed up in InTheAir, 11 = hard landing
	uint8 CharCreatedBy; // 0x1AC ok
	uint8 unk_1AD[0x23];
	CMatrix m_attachMatrix; // 0x1D0, name ours
	uint8 unk_220[0x30];
	eObjective m_objective; // 0x250 ok
	eObjective m_prevObjective; // ok
	CPed *m_pedInObjective; // 0x258
	CVehicle *m_carInObjective; // 0x25C
	CVector m_nextRoutePointPos; // 0x260
	float m_attractorHeading; // 0x270
	CPed *m_leader; // 0x274
	eFormation m_pedFormation; // 0x278
	uint32 m_fearFlags; // 0x27C ok
	CEntity *m_threatEntity; // 0x280
	CVector2D m_eventOrThreat; // 0x284
	int32 m_eventType; // 0x28C
	CEntity *m_pEventEntity; // 0x290
	float m_fAngleToEvent; // 0x294
	int8 unk_298; // -1
	AnimBlendNodeData *m_pFrames[PED_NODE_MAX]; // 0x29C ok
	RslElement *m_pWeaponModel; // 0x2E4 ok
	AssocGroupId m_animGroup; // 0x2E8
	CAnimBlendAssociation *m_pVehicleAnim; // 0x2EC
	CVector2D m_vecAnimMoveDelta; // 0x2F0
	CVector m_vecOffsetSeek; // 0x300
	CPedIK m_pedIK; // 0x310 ok
	CVector2D m_action; // 0x340 ok, one vector (constructor), m_actionX and m_actionY of Vice City
	uint32 m_nPedStateTimer; // 0x348
	PedState m_nPedState; // 0x34C ok
	PedState m_nLastPedState; // 0x350 ok
	eMoveState m_nMoveState; // 0x354 ok
	int32 m_nStoredMoveState; // 0x358
	int32 m_nPrevMoveState; // 0x35C ok
	eWaitState m_nWaitState; // 0x360
	eWaitState GetWaitState() { return m_nWaitState; } // name ours
	uint32 m_nWaitTimer; // 0x364
	CPathNode *m_pathNodesToGo[8]; // 0x368
	int16 m_nNumPathNodes, m_nCurPathNodeId; // 0x388
	CEntity *m_followPathWalkAroundEnt; // 0x38C ok
	CEntity *m_followPathTargetEnt; // 0x390 ok
	uint32 m_pathNodeTimer; // 0x394
	CPathNodeObj m_pathNodeObjPool[8]; // 0x398 ok
	CPathNode *m_pCurPathNode; // 0x438
	int8 unk_43C; // 0x43C, name lost: set to 2 by HoldPosition, 0 by the constructor
	CMatrix unk_440; // 0x440
	int8 m_nPathDir; // 0x490 ok
	CPathNode *m_pLastPathNode; // 0x494
	CPathNode *m_pNextPathNode; // 0x498
	CVector m_followPathDestPos; // 0x4A0
	float m_followPathAbortDist; // 0x4B0
	eMoveState m_followPathMoveState; // 0x4B4
	float m_fHealth; // 0x4B8
	float m_fArmour; // 0x4BC
	uint32 m_nExtendedRangeTimer; // 0x4C0
	uint32 unk_4C4; // ok unsigned (SetShootTimer), see SetShootTimer
	uint32 unk_4C8; // attack timer override, see SetAttackTimer
	int16 m_routeLastPoint; // 0x4CC
	uint16 m_routeStartPoint; // 0x4CE
	int16 m_routePointsPassed; // 0x4D0
	int16 m_routeType; // 0x4D2
	int16 m_routePointsBeingPassed; // 0x4D4
	CVector2D m_moved; // 0x4D8
	float m_fRotationCur; // 0x4E0 ok
	float m_fRotationDest; // 0x4E4
	float m_headingRate; // 0x4E8
	uint16 m_vehDoor; // 0x4EC ok
	uint16 m_walkAroundType; // 0x4EE
	CPhysical *m_pCurrentPhysSurface; // 0x4F0 ok
	CVector m_vecOffsetFromPhysSurface; // 0x500
	CEntity *m_pCurSurface; // 0x510
	CVector m_vecSeekPos; // 0x520
	CEntity *m_pSeekTarget; // 0x530
	CVehicle *m_pMyVehicle; // 0x534 ok
	uint32 bInVehicle; // 0x538 ok; not bool: assigned to a bool it is compared with 0 (Script5.cpp)
	float m_distanceToCountSeekDone; // 0x53C
	float m_acceptableHeadingOffset; // 0x540
	CVehicle *m_vehicleInAccident; // 0x544
	CPedAttractor *m_attractor; // 0x548 ok
	int32 m_positionInQueue; // 0x54C
	uint8 bRunningToPhone; // 0x550
	int16 m_phoneId; // 0x552
	eCrimeType m_crimeToReportOnPhone; // 0x554
	uint32 m_phoneTalkTimer; // 0x558
	CAccident *m_lastAccident; // 0x55C
	int32 m_nPedType; // 0x560 ok, signed (IsGangMember)
	CPedStats *m_pedStats; // 0x564 ok
	CVector2D m_fleeFromPos; // 0x568
	CEntity *m_fleeFrom; // 0x570
	uint32 m_fleeTimer; // 0x574
	CEntity *m_threatEx; // 0x578
	CEntity *m_collidingEntityWhileFleeing; // 0x57C
	uint32 m_collidingThingTimer; // 0x580
	CEntity *m_pCollidingEntity; // 0x584 ok
	int32 m_stateUnused; // 0x588
	uint32 m_timerUnused; // 0x58C
	CRange2D *m_wanderRangeBounds; // 0x590
	CWeapon m_weapons[TOTAL_WEAPON_SLOTS]; // 0x594 ok
	eWeaponType m_storedWeapon; // 0x6AC
	eWeaponType m_delayedWeapon; // 0x6B0 ok
	uint32 m_delayedWeaponAmmo; // 0x6B4 ok
	int8 m_currentWeapon; // 0x6B8 ok
	uint8 m_wepSkills; // 0x6B9
	uint8 m_wepAccuracy; // 0x6BA
	CEntity *m_pPointGunAt; // 0x6BC
	CVector m_vecHitLastPos; // 0x6C0
	int32 m_curFightMove; // 0x6D0
	uint32 m_lastFightMove; // 0x6D4
	uint8 m_fightButtonPressure; // 0x6D8
	int8 m_fightState; // 0x6D9
	int8 m_takeAStepAfterAttack; // 0x6DA, lb in Fight
	uint8 m_bleedCounter; // 0x6DB
	CFire *m_pFire; // 0x6DC ok
	CEntity *m_pLookTarget; // 0x6E0
	float m_fLookDirection; // 0x6E4
	int32 m_wepModelID; // 0x6E8 ok
	uint32 m_leaveCarTimer; // 0x6EC
	uint32 m_getUpTimer; // 0x6F0
	uint32 m_lookTimer; // 0x6F4
	uint32 m_chatTimer; // 0x6F8
	uint32 m_attackTimer; // 0x6FC ok
	uint32 m_shootTimer; // 0x700 ok
	uint32 m_carJackTimer; // 0x704
	uint32 m_objectiveTimer; // 0x708
	int32 m_duckTimer; // 0x70C
	uint32 m_duckAndCoverTimer; // 0x710
	uint32 m_bloodyFootprintCountOrDeathTime; // 0x714
	uint32 m_shotTime; // 0x718
	uint32 m_ceaseAttackTimer; // 0x71C
	uint8 m_panicCounter; // 0x720
	bool m_deadBleeding; // 0x724
	int8 m_bodyPartBleeding; // 0x728
	CPed *m_nearPeds[10]; // 0x72C
	uint16 m_numNearPeds; // 0x754
	uint16 unk_756; // 0x756
	uint16 m_nPedMoney; // 0x758
	int8 m_lastWepDam; // 0x75A
	CEntity *m_lastDamEntity; // 0x75C
	CEntity *m_attachedTo; // 0x760
	CVector m_vecAttachOffset; // 0x770
	uint16 m_attachType; // 0x780
	float m_attachRotStep; // 0x784
	int32 m_attachWepAmmo; // 0x788
	eWeaponType unk_78C; // 0x78C
	uint16 unk_790; // 0x790
	uint32 m_threatFlags; // 0x794
	uint32 m_threatCheckTimer; // 0x798
	uint32 m_threatCheckInterval; // 0x79C
	int32 m_delayedSoundID; // 0x7A0
	uint32 m_delayedSoundTimer; // 0x7A4
	CPedSpeech m_speech; // 0x7A8 ok
	uint32 m_lastComment; // 0x7B8
	int32 unk_7BC;
	CVector m_vecSpotToGuard; // 0x7C0
	float m_radiusToGuard; // 0x7D0
	int32 unk_7D4, unk_7D8;
	float m_fMaxHealth; // 0x7DC, 100, name ours: set together with the health by script command 1584
	int32 unk_7E0;

	static bool unk_3d4e84, bNastyLimbsCheat, bFannyMagnetCheat, bPedCheat3;
	static int32 nCloseBlockedLosWaitTime; // lw in SetAttack
	static int32 nFarBlockedLosWaitTime; // 0x3D4E98, name ours
	static void *operator new(size_t size);
	static void operator delete(void *p);
	void DeadPedMakesTyresBloody();
	void MakeTyresMuddySectorList(CPtrList &);
	void SetPointGunAt(CEntity *);
	void PointGunAt();
	void ClearPointGunAt();
	void SetAttack(CEntity *);
	void ClearAttack();
	void ClearAttackByRemovingAnim();
	static void FinishedAttackCB(CAnimBlendAssociation *, void *);
	static void FinishedReloadCB(CAnimBlendAssociation *, void *);
	uint8 CheckForPointBlankPeds(CPed *, bool = false);
	void SetShootTimer(uint32 time); // 1e4088, no name in the table
	void Attack();
	void StartFightAttack(uint8);
	void StartFightDefend(CPed *, uint8, uint8, uint8);
	CAnimBlendAssociation *StartFightMove(bool);
	void Fight();
	int32 ChooseAttackAI(uint8, bool);
	int32 ChooseAttackPlayer(uint8, bool);
	void EndFight(uint8);
	void PlayHitSound(CPed *);
	bool FightStrike(CVector &, bool);
	void FightHitPed(CPhysical *, CVector &, CVector &, int16);
	static void FinishFightMoveCB(CAnimBlendAssociation *, void *);
	void SetInvestigateEvent(eEventType, CVector2D, float, uint16, float);
	void InvestigateEvent();
	void ClearInvestigateEvent();
	bool InflictDamage(void *, eWeaponType, float, ePedPieceTypes, uint8);
	void RemoveBodyPart(int32, int8);
	bool IsPedHeadAbovePos(float);
	bool GetPedBoneWorldPosition(CVector &, int32) const;
	bool PlacePedOnDryLand();
	void CollideWithPed(CPed *);
	void KillPedWithCar(CPhysical *, float);
	void DriveVehicle();
	void RemoveWeaponAnims(int32, float);
	bool CanStrikeLockonTarget() const;
	void CreateDeadPedMoney();
	void CreateDeadPedWeaponPickups();
	void CreateDeadPedPickupCoors(float *, float *, float *);
	// Animation of a weapon, from its flags (inline in the original too)
	static AnimationId Get3rdFireAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_COP3_RD))
			return ANIM_WEAPON_FIRE_3RD;
		else
			return (AnimationId)0;
	}

	static AnimationId GetFireAnimGround(CWeaponInfo *weapon, bool kickFloorIfNone = true)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_GROUND_2ND))
			return ANIM_WEAPON_CROUCHFIRE;
		else if (weapon->IsFlagSet(WEAPONFLAG_GROUND_3RD))
			return ANIM_WEAPON_FIRE_3RD;
		else if (kickFloorIfNone)
			return ANIM_STD_KICKGROUND;
		else
			return (AnimationId)0;
	}

	static AnimationId GetPrimaryFireAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_ANIMDETONATE))
			return ANIM_STD_DETONATE;
		else
			return ANIM_WEAPON_FIRE;
	}

	AnimationId GetFireAnimNotDucking(CWeaponInfo *weapon)
	{
		if (m_nPedType == PEDTYPE_COP && Get3rdFireAnim(weapon))
			return Get3rdFireAnim(weapon);
		else
			return GetPrimaryFireAnim(weapon);
	}

	static AnimationId GetCrouchReloadAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_RELOAD))
			return ANIM_WEAPON_CROUCHRELOAD;
		else
			return (AnimationId)0;
	}

	static AnimationId GetCrouchFireAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_CROUCHFIRE))
			return ANIM_WEAPON_CROUCHFIRE;
		else
			return (AnimationId)0;
	}

	static AnimationId GetReloadAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_RELOAD))
			return ANIM_WEAPON_RELOAD;
		else
			return (AnimationId)0;
	}

	static AnimationId GetFightIdleWithMeleeAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_FIGHTMODE))
			return ANIM_MELEE_IDLE_FIGHTMODE;
		else
			return (AnimationId)0;
	}

	static AnimationId GetFinishingAttackAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_FINISH_3RD))
			return ANIM_MELEE_ATTACK_FINISH;
		else
			return (AnimationId)0;
	}

	static AnimationId GetSecondFireAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_USE_2ND))
			return ANIM_WEAPON_FIRE_2ND;
		else
			return (AnimationId)0;
	}

	static AnimationId GetMeleeStartAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_PARTIALATTACK))
			return ANIM_MELEE_ATTACK_START;
		else
			return (AnimationId)0;
	}

	static AnimationId GetThrowAnim(CWeaponInfo *weapon)
	{
		if (weapon->IsFlagSet(WEAPONFLAG_THROW))
			return ANIM_THROWABLE_START_THROW;
		else
			return (AnimationId)0;
	}
	inline void TransformToNode(CVector &pos, int32 node);
	CVector &GetBonePosition(CVector &pos, uint32 node); // 0x1DC0F8, name ours
	inline CVector GetNodePosition(int32 node);
	bool IsNotInWreckedVehicle()
	{
		return m_pMyVehicle != NULL && ((CEntity *)m_pMyVehicle)->GetStatus() != STATUS_WRECKED;
	}
	eObjective GetObjective() const { return m_objective; } // name ours; keeps compares apart
	CAnimBlendAssociation *GetVehicleAnim() { return m_pVehicleAnim; }
	bool IsUseAttractorObjective(eObjective obj)
	{
		return obj == OBJECTIVE_GOTO_ATM_ON_FOOT || obj == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT ||
			obj == OBJECTIVE_GOTO_PIZZA_ON_FOOT || obj == OBJECTIVE_GOTO_SEAT_ON_FOOT ||
			obj == OBJECTIVE_GOTO_SHELTER_ON_FOOT || obj == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT;
	}
	void SetFindPathAndFlee(CEntity *fleeFrom, int time, bool walk = false)
	{
		SetFlee(fleeFrom, time);
		bUsePedNodeSeek = true;
		m_pNextPathNode = NULL;
		if (walk)
			SetMoveState(PEDMOVE_WALK);
	}
	void SetFindPathAndFlee(CVector2D const &from, int time, bool walk = false)
	{
		SetFlee(from, time);
		bUsePedNodeSeek = true;
		m_pNextPathNode = NULL;
		if (walk)
			SetMoveState(PEDMOVE_WALK);
	}
	CPed(uint32);
	virtual ~CPed();
	void SetModelIndex(uint32);
	void SetPedStats(ePedStats);
	void DeleteRslObject();
	void BuildPedLists();
	bool OurPedCanSeeThisOne(CEntity *, bool = false);
	void SortPeds(CPhysical **, int32, int32);
	void SetMoveSpeed(float x, float y, float z) { m_vecMoveSpeed = CVector(x, y, z); }
	void SetMoveState(eMoveState);
	virtual void SetMoveAnim();
	void StopNonPartialAnims();
	void RestartNonPartialAnims();
	void SetStoredState();
	void SetRespondsToThreats(bool value) { bRespondsToThreats = value; } // name ours
	void SetStayInSamePlace(bool value) { bKindaStayInSamePlace = value; } // name ours
	void SetLastPedState(PedState state) { m_nLastPedState = state; } // name ours
	void RestorePreviousState();
	uint32 ScanForThreats();
	void ScanForDelayedResponseThreats();
	void CheckThreatValidity();
	bool CanUseTorsoWhenLooking();
	void SetLookFlag(float, bool, bool = false);
	bool IsSexyPedNear(CPed *ped); // name ours
	void SetLookFlag(CEntity *, bool, bool = false);
	void ClearLookFlag();
	void MoveHeadToLook();
	void RestoreHeadPosition();
	void SetAimFlag(float);
	void SetAimFlag(CEntity *);
	void ClearAimFlag();
	void AimGun();
	void RestoreGunPosition();
	bool CanWeRunAndFireWithWeapon();
	void ScanForInterestingStuff();
	bool WillChat(CPed *);
	void CalculateNewVelocity();
	float WorkOutHeadingForMovingFirstPerson(float);
	void UpdatePosition();
	void CalculateNewOrientation();
	void ClearAll();
	void ProcessBuoyancy();
	void ProcessControl();
	int32 ProcessEntityCollision(CEntity *, CColPoint *);
	void SetWeaponLockOnTarget(CEntity *);
	void PlayFootSteps();
	static int32 GetLocalDirection(float, const CVector2D &);
	int32 GetLocalDirection(const CVector2D &);
	void SetDirectionToWalkAroundVehicle(CPhysical *);
	void SetDirectionToWalkAroundObject(CEntity *);
	bool IsPedInControl();
	bool IsPedShootable();
	bool UseGroundColModel();
	bool CanPedReturnToState();
	bool CanSetPedState();
	bool CanStrafeOrMouseControl();
	static void PedGetupCB(CAnimBlendAssociation *, void *);
	static void PedLandCB(CAnimBlendAssociation *, void *);
	static void PedSetOutCarCB(CAnimBlendAssociation *, void *);
	static void PedSetDraggedOutCarCB(CAnimBlendAssociation *, void *);
	static void PedSetInCarCB(CAnimBlendAssociation *, void *);
	bool CanBeDeleted();
	bool CanBeDeletedEvenInVehicle();
	void AddWeaponModel(int32);
	void RemoveWeaponModel(int32);
	void RequestDelayedWeapon();
	void GiveDelayedWeapon(eWeaponType, uint32);
	int32 GiveWeapon(eWeaponType, uint32, bool = true);
	int32 GetWeaponSlot(eWeaponType);
	void SetCurrentWeapon(int32);
	void SetCurrentWeapon(eWeaponType);
	void GrantAmmo(eWeaponType, uint32);
	void SetAmmo(eWeaponType, uint32);
	void ClearWeapons(); // 1e16c8, without the bool of the symbol table: no caller sets a1
	void RemoveWeaponWhenEnteringVehicle();
	void ReplaceWeaponWhenExitingVehicle();
	void PreRender();
	void Render();
	void SetIdleAndResetAnim();
	void SetIdle();
	void Idle();
	void ClearPause();
	void Pause();
	void SetFall(int32, AnimationId, uint8);
	void ClearFall();
	void Fall();
	bool CheckIfInTheAir();
	void SetInTheAir();
	void InTheAir();
	void SetLanding();
	void SetGetUp();
	void Mug();
	void SetLook(CEntity *);
	void SetLookTimer(uint32);
	void SetAttackTimer(uint32);
	void ClearLook();
	void Look();
	bool TurnBody();
	void SetSeek(CVector, float);
	void SetSeek(CEntity *, float);
	void ClearSeek();
	bool Seek();
	void SetFlee(const CVector2D &, int32);
	void SetFlee(CEntity *, int32);
	void ClearFlee();
	void Flee();
	bool SetWanderPath(int8);
	void WanderPath();
	void Avoid();
	CVector *SeekFollowingPath();
	bool SetFollowPath(const CVector &, float, eMoveState, CEntity *, CEntity *, int32);
	bool SetFollowPathStatic();
	bool SetFollowPathDynamic();
	void FollowPath();
	void SetEvasiveStep(CPhysical *, uint8);
	void SetEvasiveDive(CPhysical *, uint8);
	static void PedEvadeCB(CAnimBlendAssociation *, void *);
	void SetDie(AnimationId = ANIM_STD_KO_FRONT, float = 4.0f, float = 0.0f);
	static void FinishDieAnimCB(CAnimBlendAssociation *, void *);
	void SetDead();
	void SetChat(CEntity *, uint32);
	void Chat();
	void ClearChat();
	bool FacePhone();
	bool MakePhonecall();
	void SetAnswerMobile();
	void ClearAnswerMobile();
	void AnswerMobile();
	void Teleport(CVector);
	void SetSeekCar(CVehicle *, uint32);
	void SeekCar();
	bool CheckForExplosions(CVector2D &);
	CPed *CheckForGunShots();
	CPed *CheckForDeadPeds();
	bool IsPlayer() const;
	bool IsGangMember() const;
	bool IsPointerValid();
	void SetPedPositionInCar();
	void LookForSexyPeds();
	void LookForSexyCars();
	bool LookForInterestingNodes();
	void ClearWaitState();
	void SetWaitState(eWaitState, void * = 0, bool = false);
	void Wait();
	static void DeleteSunbatheIdleAnimCB(CAnimBlendAssociation *, void *);
	static void FinishedWaitCB(CAnimBlendAssociation *, void *);
	void RestoreHeadingRate();
	static void RestoreHeadingRateCB(CAnimBlendAssociation *, void *);
	void FlagToDestroyWhenNextProcessed();
	void Die(); // 0x1E9528, empty
	void SetSolicit(uint32);
	void Solicit();
	void SetBuyIceCream();
	void BuyIceCream();
	bool PossiblyFindBetterPosToSeekCar(CVector *, CVehicle *);
	void SetLeader(CPed *);
	bool CanPedJumpThis(CEntity *, CVector * = 0);
	void SetJump();
	static void FinishLaunchCB(CAnimBlendAssociation *, void *);
	static void FinishJumpCB(CAnimBlendAssociation *, void *);
	static void FinishHitHeadCB(CAnimBlendAssociation *, void *);
	bool CanPedDriveOff();
	void SetRadioStation();
	void WarpPedIntoCar(CVehicle *);
	void WarpPedIntoCarAsPassenger(CVehicle *, int32);
	bool HasAttractor() const;
	void SetNewAttraction(CPedAttractor *, const CVector &, float, float, int32);
	CEntity *AttachPedToEntity(CEntity *, CVector, uint16, float, eWeaponType);
	void DettachPedFromEntity();
	void PositionAttachedPed();
	void Undress(char *);
	void Dress();
	void Say(uint16, int32);
	void AdjustFrontSeatPosition(CVector &);
	void HoldPosition();
	static CVector2D ms_vec2DFleePosition; // 0x3D9860 (Flee)
	void NailToSubwayTracks();
	bool RunToReportCrime(eCrimeType);
	bool ServiceTalkingWhenDead();
	void StopNextCommentPhrase();
	void ServiceTalking();
	void Say(uint16);
	bool IsPedDoingDriveByShooting();
	bool SetupLighting();
	void RemoveLighting(bool);
	void SetObjectiveTimer(uint32);
	void SetStoredObjective(); // 0x3080C8
	void ForceStoredObjective(eObjective);
	bool IsTemporaryObjective(eObjective);
	void SetObjective(eObjective);
	void SetObjective(eObjective, void *);
	void SetObjective(eObjective, CVector, float);
	void SetObjective(eObjective, int16, int16);
	void SetObjective(eObjective, CVector);
	void SetObjective(eObjective, float, const CVector &);
	void ClearObjective();
	void ClearLeader();
	void UpdateFromLeader();
	void RestorePreviousObjective();
	void ProcessObjective();
	void SetFollowRoute(int16, int16);
	int16 GetNextPointOnRoute();
	bool HaveReachedNextPointOnRoute(float);
	bool CanSeeEntity(CEntity *, float = 1.047198f);
	bool SelectGunIfArmed();
	void ReactToPointGun(CEntity *);
	void ReactToAttack(CEntity *);
	static void PedAnimAlignCB(CAnimBlendAssociation *, void *);
	static void PedAnimDoorOpenCB(CAnimBlendAssociation *, void *);
	static void PedAnimPullPedOutCB(CAnimBlendAssociation *, void *);
	static void PedAnimGetInCB(CAnimBlendAssociation *, void *);
	void PedShuffle();
	static void PedAnimDoorCloseCB(CAnimBlendAssociation *, void *);
	void SetFormation(eFormation);
	CVector GetFormationPosition();
	static void PedAnimStepOutCarCB(CAnimBlendAssociation *, void *);
	void LineUpPedWithCar(uint32);
	void SetCarJack(CVehicle *);
	void SetCarJack_AllClear(CVehicle *, uint32, uint32);
	void SetBeingDraggedFromCar(CVehicle *, uint32, bool);
	void DoBumpNoiseWhenPassengerPulledOut();
	void BeingDraggedFromCar();
	void unk_312B88(); // empty; called by ProcessControl in state 64
	void SetEnterCar(CVehicle *, uint32);
	void SetEnterCar_AllClear(CVehicle *, uint32, uint32);
	void EnterCar();
	void QuitEnteringCar();
	void SetExitBoat(CVehicle *);
	void SetExitCar(CVehicle *, uint32);
	void ExitCar();
	static CVector GetPositionToOpenCarDoor(CVehicle *, uint32, CPed * = 0);
	void GetNearestDoor(CVehicle *, CVector &);
	bool GetNearestPassengerDoor(CVehicle *, CVector &);
	void GoToNearestDoor(CVehicle *);
	static void PedSetQuickDraggedOutCarPositionCB(CAnimBlendAssociation *, void *);
	static void PedSetDraggedOutCarPositionCB(CAnimBlendAssociation *, void *);
	bool GetNearestTrainDoor(CVehicle *, CVector &);
	uint8 GetNearestTrainPedPosition(CVehicle *, CVector &);
	static void PedSetInTrainCB(CAnimBlendAssociation *, void *);
	void SetEnterTrain(CVehicle *, uint32);
	void EnterTrain();
	void SetPedPositionInTrain();
	void LineUpPedWithTrain();
	void SetExitTrain(CVehicle *);
	void ExitTrain();
	static void PedWanky180CB(CAnimBlendAssociation *, void *);
	static void PedSetOutTrainCB(CAnimBlendAssociation *, void *);
	void RegisterThreatWithGangPeds(CEntity *);
	bool FindBestCoordsFromNodes(CVector, CVector *);
	bool DuckAndCover();
	static CVector GetPositionToOpenCarDoor(CVehicle *, uint32, float, CPed * = 0);
	static CVector GetLocalPositionToOpenCarDoor(
		CVehicle *, uint32, float, CPed *, uint32); // the callers pass the ped and the component again
	void SetDuck(int32, bool = false);
	void Duck();
	void ClearDuck(bool);
	void InformMyGangOfAttack(CEntity *);
	static void PedAnimDoorCloseRollingCB(CAnimBlendAssociation *, void *);
	void SetSeekBoatPosition(CVehicle *);
	void SeekBoatPosition();
	bool IsRoomToBeCarJacked();
	void AddInCarAnims(CVehicle *, bool);
	void RemoveDrivebyAnims();
	void RemoveInCarAnims(bool);
	bool PositionPedOutOfCollision();
	bool PositionPedOutOfCollisionSlow();
	bool PositionAnyPedOutOfCollision();
	bool WarpPedToNearLeaderOffScreen();
	bool WarpPedToNearEntityOffScreen(CEntity *);
	int32 KillCharOnFootArmed(CVector &, CVector &, CVector &);
	int32 KillCharOnFootMelee(CVector &, CVector &, CVector &);
	bool CanBeDamagedByThisGangMember(CPed *);
	bool IsFemale() { return m_nPedType == PEDTYPE_PROSTITUTE || m_nPedType == PEDTYPE_CIVFEMALE; }
	bool HasWeaponSlot(uint8 slot) { return m_weapons[slot].m_eWeaponType != WEAPONTYPE_UNARMED; }
	CWeapon &GetWeapon(uint8 slot) { return m_weapons[slot]; }
	CWeapon &GetWeaponInSlot(int32 slot) { return m_weapons[slot]; } // name ours (AttachPedToEntity)
	CWeapon *GetWeapon() { return &m_weapons[m_currentWeapon]; }
	void SetIsStanding(bool state) { bIsStanding = state; }
	void SetWasStanding(bool state) { bWasStanding = state; }
	void SetScriptObjectiveCompleted(bool on) { bScriptObjectiveCompleted = on; } // name ours
	RslElementGroup *GetClump() { return (RslElementGroup *)m_rslObject; }
	PedState GetPedState() { return m_nPedState; }
	eMoveState GetMoveState() { return m_nMoveState; }
	void ClearFollowPath();
	void SetPedState(PedState state) // ok
	{
		if (m_nPedState == PED_FOLLOW_PATH && state != PED_FOLLOW_PATH) {
			if (m_followPathTargetEnt) {
				m_followPathTargetEnt->CleanUpOldReference(&m_followPathTargetEnt);
				m_followPathTargetEnt = nil;
			}
			ClearFollowPath();
		}
		m_nPedState = state;
	}
	uint32 GetPedType() { return m_nPedType; } // accessor: "a == x || a == y" is not folded into a range
	bool Dead() { return m_nPedState == PED_DEAD; }
	bool Dying() { return m_nPedState == PED_DIE; }
	bool IsDying() { return m_nPedState == PED_DIE; } // separate tests in the original (SetAnswerMobile)
	bool IsDead() { return m_nPedState == PED_DEAD; }
	void SetUnk1A0_9(bool set) { bNotAllowedToSitInFront = set; } // inline, name ours
	bool DyingOrDead() { return m_nPedState == PED_DIE || m_nPedState == PED_DEAD; }
	bool OnGround() { return m_nPedState == PED_FALL || m_nPedState == PED_DIE || m_nPedState == PED_DEAD; }
	bool OnGroundOrGettingUp() { return OnGround() || m_nPedState == PED_GETUP; }
	bool Driving() { return m_nPedState == PED_DRIVING; }
	bool InVehicle() { return bInVehicle && m_pMyVehicle; }
	bool EnteringCar() { return m_nPedState == PED_ENTER_CAR || m_nPedState == PED_CARJACK; }
	uint16 GetVehDoor() { return m_vehDoor; }
};
#include "wanted.h"
enum eCopType { COP_STREET, COP_FBI, COP_SWAT, COP_HELI_SWAT, COP_ARMY, COP_MIAMIVICE };
class CPlayerInfo;
class CPlayerPed : public CPed {
public: // size 0xCD0 ok; members after the Vice City class, offsets from the constructor
	CWanted m_Wanted; // 0x7F0 ok
	CCopPed *m_pArrestingCop; // 0xB50
	float m_fMoveSpeed; // 0xB54
	float m_fCurrentStamina; // 0xB58
	float m_fMaxStamina; // 0xB5C
	float m_fStaminaProgress; // 0xB60
	int8 m_nSelectedWepSlot; // 0xB64 ok
	bool m_bSpeedTimerFlag; // 0xB68
	uint8 m_nEvadeAmount; // 0xB6C
	uint32 m_nSpeedTimer; // 0xB70
	uint32 m_nHitAnimDelayTimer; // 0xB74
	float m_fAttackButtonCounter; // 0xB78
	uint8 m_bHaveTargetSelected; // 0xB7C
	CEntity *m_pEvadingFrom; // 0xB80
	int32 m_nTargettableObjects[4]; // 0xB84
	uint32 m_nAdrenalineTime; // 0xB94
	uint8 m_nDrunkenness, m_nFadeDrunkenness, m_nDrunkCountdown; // 0xB98
	bool m_bAdrenalineActive; // 0xB9C
	bool m_bHasLockOnTarget; // 0xBA0
	bool m_bCanBeDamaged; // 0xBA4
	bool m_bNoPosForMeleeAttack; // 0xBA8
	bool unk_BAC; // 1
	CVector unk_BB0; // 0xBB0
	uint8 unk_BC0[0x10];
	uint8 unk_BD0;
	CVector m_vecSafePos[6]; // 0xBE0
	CPed *m_pPedAtSafePos[6]; // 0xC40
	CPed *m_pMeleeList[6]; // 0xC58
	int16 m_nAttackDirToCheck; // 0xC70
	float m_fWalkAngle; // 0xC74 ok
	float m_fFPSMoveHeading; // 0xC78
	RslElement *m_pMinigunTopAtomic; // 0xC7C ok
	float m_fGunSpinSpeed; // 0xC80
	float m_fGunSpinAngle; // 0xC84
	uint8 unk_C88;
	uint32 m_nPadDownPressedInMilliseconds; // 0xC8C
	uint32 m_nLastBusFareCollected; // 0xC90
	int32 unk_C94; // cleared with the weapon target
	CVector unk_CA0; // 0xCA0
	int32 unk_CB0, unk_CB4;
	uint8 m_bQuadDamage; // 0xCB8 (HasQuadDamage)
	int32 m_bFreeAim; // 0xCBC, name ours: 0 when the target is locked
	CEntity *m_pFreeAimTarget; // 0xCC0, name ours
	static bool bDontAllowWeaponChange; // 0x3D9034
	CPlayerPed();
	~CPlayerPed();
	static void SetupPlayerPed(int32);
	static void DeactivatePlayerPed(int32);
	static void ReactivatePlayerPed(int32);
	void SetInitialState();
	void ProcessControl();
	void ReApplyMoveAnims();
	void SetRealMoveAnim();
	void UseSprintEnergy();
	void RestoreSprintEnergy(float);
	float DoWeaponSmoothSpray();
	void PlayerControl1stPersonRunAround(CPad *padUsed); // 349b00, name from Vice City
	void PlayerControlZelda(CPad *);
	void DoJumpingStuff(CPad *);
	void PlayIdleAnimations(CPad *);
	void PlayerControlFighter(CPad *);
	void PlayerControlSniper(CPad *);
	void PlayerControlM16(CPad *);
	void PlayerControlFreeAim(CPad *);
	bool DoesPlayerWantNewWeapon(eWeaponType, bool);
	void ProcessPlayerWeapon(CPad *);
	void ProcessWeaponSwitch(CPad *);
	void UpdateCameraWeaponModes(CPad *);
	void MakeChangesForNewWeapon(int32);
	void MakeChangesForNewWeapon(eWeaponType);
	void ProcessAnimGroups();
	void ClearWeaponTarget();
	bool FindWeaponLockOnTarget();
	void RotatePlayerToTrackTarget();
	bool MovementDisabledBecauseOfTargeting();
	bool FindNextWeaponLockOnTarget(CEntity *, bool);
	void EvaluateTarget(CEntity *, CEntity **, float *, float, float, bool);
	void EvaluateNeighbouringTarget(CEntity *, CEntity **, float *, float, float, bool, bool);
	bool IsThisPedAnAimingPriority(CPed *);
	void SetWantedLevel(int32);
	void SetWantedLevelNoDrop(int32);
	void RunningLand(CPad *);
	void MakeObjectTargettable(int32);
	bool DoesTargetHaveToBeBroken(CVector, CWeapon *);
	bool CanIKReachThisTarget(CVector, CWeapon *, bool);
	void KeepAreaAroundPlayerClear();
	CPlayerInfo *GetPlayerInfoForThisPlayerPed();
	void DoStuffToGoOnFire();
	void AnnoyPlayerPed(bool);
	void ClearAdrenaline();
	void FindNewAttackPoints();
	void UpdateMeleeAttackers();
	void GetMeleeAttackCoords(CVector &, int8, float);
	void RemovePedFromMeleeList(CPed *);
	void SetNearbyPedsToInteractWithPlayer();
	bool HasQuadDamage() const;
	void GiveCarHandling(uint32);
	CVector GetInitialFreeAimPosition() const;
	void Render();
	void SetMoveAnim() {}
};
class CStinger;
class CCopPed : public CPed {
public: // offsets from the constructor (0x352D08)
	CVehicle *m_nRoadblockVeh; // 0x7F0
	float m_fDistanceToTarget; // 0x7F4
	bool m_bIsInPursuit;  // 0x7F8 ok
	bool m_bIsDisabledCop;  // 0x7FC
	bool field_5FE;   // 0x800
	bool m_bBeatingSuspect;  // 0x804
	bool m_bStopAndShootDisabledZone; // 0x808 ok
	bool m_bDragsPlayerFromCar; // 0x80C
	bool m_bZoneDisabled;  // 0x810
	float m_fAbseilPos;  // 0x814
	eCopType m_nCopType;  // 0x818 ok
	bool m_bThrowsSpikeTrap; // 0x81C
	CEntity *m_pRopeEntity;  // 0x820
	uintptr m_nRopeID;  // 0x824 an address
	uint32 m_nHassleTimer;  // 0x828
	uint32 field_61C;  // 0x82C ok
	CStinger *m_pStinger;  // 0x830 ok
	int32 field_624;  // 0x834
	int8 field_628;   // 0x838 ok
	CCopPed(eCopType type, int32 modifier = 0);
	~CCopPed();
	void ClearPursuit();
	void ProcessControl();
	void SetArrestPlayer(CPed *);
	void SetPursuit(bool);
	void ArrestPlayer();
	void ScanForCrimes();
	void CopAI();
	void ProcessHeliSwat();
	void ProcessStingerCop();
};
class CCivilianPed : public CPed {
public: // offsets from the constructor (0x264B50)
	bool m_bLookForVacantCars; // 0x7F0 ok
	uint32 m_nLookForVacantCarsCounter; // 0x7F4
	bool m_bStealCarEvenIfThereIsSomeoneInIt; // 0x7F8
	bool m_bJustStoleACar;  // 0x7FC
	uint32 m_nStealWishList[16]; // 0x800 ok
	bool m_bAttractorUnk;  // 0x840 ok
	int32 m_nAttractorCycleState; // 0x844
	CCivilianPed(ePedType, uint32);
	~CCivilianPed() {}
	void CivilianAI();
	void ProcessControl();
	void UseNearbyAttractors();
	bool IsAttractedTo(int32) const;
	void EnterVacantNearbyCars();
	bool IsOnStealWishList(int32 model);
};
class CAccident;
class CFire;
enum EmergencyPedState {
	EMERGENCY_PED_READY = 0,
	EMERGENCY_PED_DETERMINE_NEXT_STATE = 1,
	EMERGENCY_PED_START_CPR = 2,
	EMERGENCY_PED_FLAG_4 = 4,
	EMERGENCY_PED_FLAG_8 = 8,
	EMERGENCY_PED_FACE_TO_PATIENT = 0x10,
	EMERGENCY_PED_PERFORM_CPR = 0x20,
	EMERGENCY_PED_STOP_CPR = 0x40,
	EMERGENCY_PED_STAND_STILL = 0x80,
	EMERGENCY_PED_STOP = 0x100
};
class CEmergencyPed : public CPed {
public: // offsets from the constructor (0x2E48E0)
	CPed *m_pRevivedPed;  // 0x7F0 ok
	uint32 m_nEmergencyPedState; // 0x7F4 ok
	CAccident *m_pAttendedAccident; // 0x7F8
	CFire *m_pAttendedFire;  // 0x7FC
	bool m_bStartedToCPR;  // 0x800
	int32 unk_804;
	int32 field_1360;  // 0x808
	CEmergencyPed(uint32);
	~CEmergencyPed() {}
	bool InRange(CPed *);
	void ProcessControl();
	void FiremanAI();
	void MedicAI();
};
CPlayerPed *FindPlayerPed();
CVector FindPlayerCoors();
inline bool
CWeaponInfo::IsFlagSet(uint32 flag) const
{
	return (m_Flags & flag) != 0;
} // must follow CPed, see weapon.h
inline void
GetPedMidPosition(CPed *ped, CVector &pos)
{
	ped->m_pedIK.GetComponentPosition(pos, PED_MID);
} //! MAYBE: a helper of ours
