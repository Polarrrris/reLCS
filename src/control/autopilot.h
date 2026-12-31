// CAutoPilot
#pragma once
#include "vector.h"
#include "timer.h"
class CVehicle;
struct CPathNode;
enum { NUM_PATH_NODES_IN_AUTOPILOT = 8 };
enum eCarMission {
	MISSION_NONE,
	MISSION_CRUISE,
	MISSION_RAMPLAYER_FARAWAY,
	MISSION_RAMPLAYER_CLOSE,
	MISSION_BLOCKPLAYER_FARAWAY,
	MISSION_BLOCKPLAYER_CLOSE,
	MISSION_BLOCKPLAYER_HANDBRAKESTOP,
	MISSION_WAITFORDELETION,
	MISSION_GOTOCOORDS,
	MISSION_GOTOCOORDS_STRAIGHT,
	MISSION_EMERGENCYVEHICLE_STOP,
	MISSION_STOP_FOREVER,
	MISSION_GOTOCOORDS_ACCURATE,
	MISSION_GOTO_COORDS_STRAIGHT_ACCURATE,
	MISSION_GOTOCOORDS_ASTHECROWSWIMS,
	MISSION_RAMCAR_FARAWAY,
	MISSION_RAMCAR_CLOSE,
	MISSION_BLOCKCAR_FARAWAY,
	MISSION_BLOCKCAR_CLOSE,
	MISSION_BLOCKCAR_HANDBRAKESTOP,
	MISSION_HELI_FLYTOCOORS,
	MISSION_ATTACKPLAYER,
	MISSION_PLANE_FLYTOCOORS,
	MISSION_HELI_LAND,
	MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_1,
	MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_2,
	MISSION_BLOCKPLAYER_FORWARDANDBACK
};
enum eCarTempAction {
	TEMPACT_NONE,
	TEMPACT_WAIT,
	TEMPACT_REVERSE,
	TEMPACT_HANDBRAKETURNLEFT,
	TEMPACT_HANDBRAKETURNRIGHT,
	TEMPACT_HANDBRAKESTRAIGHT,
	TEMPACT_TURNLEFT,
	TEMPACT_TURNRIGHT,
	TEMPACT_GOFORWARD,
	TEMPACT_SWERVELEFT,
	TEMPACT_SWERVERIGHT
};
enum eCarDrivingStyle {
	DRIVINGSTYLE_STOP_FOR_CARS,
	DRIVINGSTYLE_SLOW_DOWN_FOR_CARS,
	DRIVINGSTYLE_AVOID_CARS,
	DRIVINGSTYLE_PLOUGH_THROUGH,
	DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS
};
class CAutoPilot {
public: // 0x160 in CVehicle, size 0x90
	int32 m_nCurrentRouteNode; // 0x160
	int32 m_nNextRouteNode;  // 0x164
	int32 m_nPrevRouteNode;  // 0x168
	int32 m_nTimeEnteredCurve; // 0x16C
	int32 m_nTimeToSpendOnCurrentCurve; // 0x170
	int32 m_nCurrentPathNodeInfo; // 0x174
	int32 m_nNextPathNodeInfo; // 0x178
	int32 m_nPreviousPathNodeInfo; // 0x17C
	uint32 m_nAntiReverseTimer; // 0x180
	uint32 m_nTimeToStartMission; // 0x184
	int8 m_nPreviousDirection; // 0x188
	int8 m_nCurrentDirection; // 0x189
	int8 m_nNextDirection;  // 0x18A
	int8 m_nCurrentLane;  // 0x18B
	int8 m_nNextLane;  // 0x18C
	int8 m_nDrivingStyle;  // 0x18D ok
	int8 m_nCarMission;  // 0x18E ok
	int8 m_nTempAction;  // 0x18F
	uint32 m_nTimeTempAction; // 0x190
	float m_fMaxTrafficSpeed; // 0x194
	int8 m_nCruiseSpeed;  // 0x198 ok
	uint8 m_nCruiseSpeedMultiplierType; // 0x199
	float m_fCruiseSpeedMultiplier; // 0x19C
	uint8 m_bSlowedDownBecauseOfCars : 1; // 0x1A0
	uint8 m_bSlowedDownBecauseOfPeds : 1;
	uint8 m_bStayInCurrentLevel : 1;
	uint8 m_bStayInFastLane : 1;
	uint8 m_bIgnorePathfinding : 1;
	uint8 m_nSwitchDistance; // 0x1A1
	CVector m_vecDestinationCoors; // 0x1B0
	CPathNode *m_aPathFindNodesInfo[NUM_PATH_NODES_IN_AUTOPILOT]; // 0x1C0
	int16 m_nPathFindNodesCount; // 0x1E0
	CVehicle *m_pTargetCar;  // 0x1E4

	void SetSlowedDownBecauseOfPeds(bool on) { m_bSlowedDownBecauseOfPeds = on; }

	CAutoPilot()
	{
		m_nCurrentRouteNode = m_nNextRouteNode = m_nPrevRouteNode = 0;
		m_nTimeEnteredCurve = 0;
		m_nTimeToSpendOnCurrentCurve = 1000;
		m_nPreviousPathNodeInfo = 0;
		m_nNextPathNodeInfo = m_nPreviousPathNodeInfo;
		m_nCurrentPathNodeInfo = m_nNextPathNodeInfo;
		m_nNextDirection = 1;
		m_nCurrentDirection = m_nNextDirection;
		m_nCurrentLane = m_nNextLane = 0;
		m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		m_nCarMission = MISSION_NONE;
		m_nTempAction = TEMPACT_NONE;
		m_nCruiseSpeed = 10;
		m_fMaxTrafficSpeed = 10.0f;
		m_bSlowedDownBecauseOfPeds = false;
		m_bSlowedDownBecauseOfCars = false;
		m_nPathFindNodesCount = 0;
		m_pTargetCar = nil;
		m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		m_nTimeToStartMission = m_nAntiReverseTimer;
		m_bStayInFastLane = false;
		m_nCruiseSpeedMultiplierType = 0;
		m_fCruiseSpeedMultiplier = 1.0f;
	}
	void ModifySpeed(float speed);
	void RemoveOnePathNode();
	int8 GetCruiseSpeed() { return m_nCruiseSpeed; }
};
