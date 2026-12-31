// CSetPieces, CSetPiece (0x358c10-0x359ee0)
#include "types.h"
#include "ped.h"
#include "vehicle.h"
#include "setpieces.h"
#include "carai.h"
#include "modelinfo.h"
#include "timer.h"
#include "wanted.h"
#include "world.h"

CPlayerPed *FindPlayerPed();
CVehicle *FindPlayerVehicle();
#define DotProduct2D(speed, pos, from) ((pos.x - from.x) * speed.x + (pos.y - from.y) * speed.y)

bool CSetPieces::bDebug = false;

void
CSetPieces::Init()
{
	NumSetPieces = 0;
	bDebug = false;
}

void
CSetPieces::AddOne(uint8 type, CVector2D triggerInf, CVector2D triggerSup, CVector2D spawn1, CVector2D target1,
	CVector2D spawn2, CVector2D target2)
{
	if (NumSetPieces >= NUM_SETPIECES)
		return;
	aSetPieces[NumSetPieces].m_nType = type;
	aSetPieces[NumSetPieces].m_vTriggerInf.x = Min(triggerInf.x, triggerSup.x);
	aSetPieces[NumSetPieces].m_vTriggerInf.y = Min(triggerInf.y, triggerSup.y);
	aSetPieces[NumSetPieces].m_vTriggerSup.x = Max(triggerInf.x, triggerSup.x);
	aSetPieces[NumSetPieces].m_vTriggerSup.y = Max(triggerInf.y, triggerSup.y);
	aSetPieces[NumSetPieces].m_vSpawn1 = spawn1;
	aSetPieces[NumSetPieces].m_vTarget1 = target1;
	aSetPieces[NumSetPieces].m_vSpawn2 = spawn2;
	aSetPieces[NumSetPieces].m_vTarget2 = target2;
	NumSetPieces++;
}

void
CSetPiece::Update()
{
	CVehicle *vehicle1, *vehicle2;
	CCopPed *cop1, *cop2;
	float z;

	if (m_nLastTimeCreated != 0 && CTimer::GetTimeInMilliseconds() <= m_nLastTimeCreated + 20000)
		return;
	CVector pos = FindPlayerCoors();
	if (pos.x < m_vTriggerInf.x || pos.x > m_vTriggerSup.x || pos.y < m_vTriggerInf.y || pos.y > m_vTriggerSup.y)
		return;

	switch (m_nType) {
	case SETPIECE_TWOCOPCARSINALLEY:
		if (FindPlayerPed()->m_Wanted.m_nWantedLevel < 1 || FindPlayerVehicle())
			return;
		vehicle1 = TryToGenerateCopCar(m_vSpawn1, m_vTarget1);
		if (vehicle1 == nil)
			return;
		vehicle2 = TryToGenerateCopCar(m_vSpawn2, m_vTarget2);
		if (vehicle2) {
			vehicle1->SetStatus(STATUS_PHYSICS);
			vehicle1->AutoPilot.m_nCruiseSpeed = 4;
			vehicle1->AutoPilot.m_fMaxTrafficSpeed = vehicle1->AutoPilot.m_nCruiseSpeed;
			vehicle1->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_SLOW_DOWN_FOR_CARS;
			vehicle1->AutoPilot.m_nCarMission = MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_1;
			vehicle1->AutoPilot.m_vecDestinationCoors = CVector(m_vTarget1.x, m_vTarget1.y, 0.0f);
			vehicle1->m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 25000;
			CCarAI::AddPoliceCarOccupants(vehicle1);
			vehicle2->SetStatus(STATUS_PHYSICS);
			vehicle2->AutoPilot.m_nCruiseSpeed = 4;
			vehicle2->AutoPilot.m_fMaxTrafficSpeed = vehicle2->AutoPilot.m_nCruiseSpeed;
			vehicle2->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_SLOW_DOWN_FOR_CARS;
			vehicle2->AutoPilot.m_nCarMission = MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_1;
			vehicle2->AutoPilot.m_vecDestinationCoors = CVector(m_vTarget2.x, m_vTarget2.y, 0.0f);
			vehicle2->m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 25000;
			CCarAI::AddPoliceCarOccupants(vehicle2);
			m_nLastTimeCreated = CTimer::GetTimeInMilliseconds();
		} else {
			CWorld::Remove(vehicle1);
			delete vehicle1;
		}
		break;
	case SETPIECE_CARBLOCKINGPLAYERFROMSIDE:
		if (FindPlayerPed()->m_Wanted.m_nWantedLevel < 2 || FindPlayerVehicle() == nil)
			return;
		if (DotProduct2D(FindPlayerSpeed(), FindPlayerCoors(), m_vSpawn1) < 0.0f) {
			vehicle1 = TryToGenerateCopCar(m_vSpawn1, m_vTarget1);
			if (vehicle1) {
				vehicle1->SetStatus(STATUS_PHYSICS);
				vehicle1->AutoPilot.m_nCruiseSpeed = 16;
				vehicle1->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_PLOUGH_THROUGH;
				vehicle1->AutoPilot.m_nCarMission = MISSION_BLOCKPLAYER_FORWARDANDBACK;
				vehicle1->AutoPilot.m_nTempAction = TEMPACT_GOFORWARD;
				vehicle1->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 100;
				vehicle1->m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 10000;
				vehicle1->SetMoveSpeed(vehicle1->GetForward() * (2.0f / 3.0f));
				CCarAI::AddPoliceCarOccupants(vehicle1);
				m_nLastTimeCreated = CTimer::GetTimeInMilliseconds();
			}
		}
		break;
	case SETPIECE_CARRAMMINGPLAYERFROMSIDE:
		if (FindPlayerPed()->m_Wanted.m_nWantedLevel < 2 || FindPlayerVehicle() == nil)
			return;
		if (DotProduct2D(FindPlayerSpeed(), FindPlayerCoors(), m_vSpawn1) < 0.0f) {
			vehicle1 = TryToGenerateCopCar(m_vSpawn1, m_vTarget1);
			if (vehicle1) {
				vehicle1->SetStatus(STATUS_PHYSICS);
				vehicle1->AutoPilot.m_nCruiseSpeed = 16;
				vehicle1->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
				vehicle1->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_CLOSE;
				vehicle1->AutoPilot.m_nTempAction = TEMPACT_GOFORWARD;
				vehicle1->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 100;
				vehicle1->m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 10000;
				vehicle1->SetMoveSpeed(vehicle1->GetForward() * (2.0f / 3.0f));
				CCarAI::AddPoliceCarOccupants(vehicle1);
				m_nLastTimeCreated = CTimer::GetTimeInMilliseconds();
			}
		}
		break;
	case SETPIECE_CREATECOPPERONFOOT:
		if (FindPlayerPed()->m_Wanted.m_nWantedLevel < 1 || FindPlayerVehicle())
			return;
		cop1 = TryToGenerateCopPed(m_vSpawn1);
		if (cop1 == nil)
			return;
		z = CWorld::FindGroundZForCoord(m_vTarget1.x, m_vTarget1.y);
		cop1->bScriptObjectiveCompleted = false;
		cop1->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(m_vTarget1.x, m_vTarget1.y, z));
		cop1->m_nExtendedRangeTimer = CTimer::GetTimeInMilliseconds() + 10000;
		m_nLastTimeCreated = CTimer::GetTimeInMilliseconds();
		break;
	case SETPIECE_CREATETWOCOPPERSONFOOT:
		if (FindPlayerPed()->m_Wanted.m_nWantedLevel < 1 || FindPlayerVehicle())
			return;
		cop1 = TryToGenerateCopPed(m_vSpawn1);
		if (cop1 == nil)
			return;
		z = CWorld::FindGroundZForCoord(m_vTarget1.x, m_vTarget1.y);
		cop1->bScriptObjectiveCompleted = false;
		cop1->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(m_vTarget1.x, m_vTarget1.y, z));
		cop1->m_nExtendedRangeTimer = CTimer::GetTimeInMilliseconds() + 10000;
		cop2 = TryToGenerateCopPed(m_vSpawn2);
		if (cop2) {
			z = CWorld::FindGroundZForCoord(m_vTarget2.x, m_vTarget2.y);
			cop2->bScriptObjectiveCompleted = false;
			cop2->SetObjective(OBJECTIVE_GOTO_AREA_ON_FOOT, CVector(m_vTarget2.x, m_vTarget2.y, z));
			cop2->m_nExtendedRangeTimer = CTimer::GetTimeInMilliseconds() + 10000;
			m_nLastTimeCreated = CTimer::GetTimeInMilliseconds();
		} else {
			CWorld::Remove(cop1);
			delete cop1;
		}
		break;
	case SETPIECE_TWOCARSBLOCKINGPLAYERFROMSIDE:
		if (FindPlayerPed()->m_Wanted.m_nWantedLevel < 2 || FindPlayerVehicle() == nil)
			return;
		if (DotProduct2D(FindPlayerSpeed(), FindPlayerCoors(), m_vSpawn1) < 0.0f) {
			vehicle1 = TryToGenerateCopCar(m_vSpawn1, m_vTarget1);
			if (vehicle1) {
				vehicle1->SetStatus(STATUS_PHYSICS);
				vehicle1->AutoPilot.m_nCruiseSpeed = 16;
				vehicle1->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_PLOUGH_THROUGH;
				vehicle1->AutoPilot.m_nCarMission = MISSION_BLOCKPLAYER_FORWARDANDBACK;
				vehicle1->AutoPilot.m_nTempAction = TEMPACT_GOFORWARD;
				vehicle1->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 100;
				vehicle1->m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 10000;
				vehicle1->SetMoveSpeed(vehicle1->GetForward() * (2.0f / 3.0f));
				CCarAI::AddPoliceCarOccupants(vehicle1);
				m_nLastTimeCreated = CTimer::GetTimeInMilliseconds();
			}
		}
		if (DotProduct2D(FindPlayerSpeed(), FindPlayerCoors(), m_vSpawn2) < 0.0f) {
			vehicle2 = TryToGenerateCopCar(m_vSpawn2, m_vTarget2);
			if (vehicle2) {
				vehicle2->SetStatus(STATUS_PHYSICS);
				vehicle2->AutoPilot.m_nCruiseSpeed = 16;
				vehicle2->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_PLOUGH_THROUGH;
				vehicle2->AutoPilot.m_nCarMission = MISSION_BLOCKPLAYER_FORWARDANDBACK;
				vehicle2->AutoPilot.m_nTempAction = TEMPACT_GOFORWARD;
				vehicle2->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 100;
				vehicle2->m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 10000;
				vehicle2->SetMoveSpeed(vehicle2->GetForward() * (2.0f / 3.0f));
				CCarAI::AddPoliceCarOccupants(vehicle2);
				m_nLastTimeCreated = CTimer::GetTimeInMilliseconds();
			}
		}
		break;
	case SETPIECE_TWOCARSRAMMINGPLAYERFROMSIDE:
		if (FindPlayerPed()->m_Wanted.m_nWantedLevel < 2 || FindPlayerVehicle() == nil)
			return;
		if (DotProduct2D(FindPlayerSpeed(), FindPlayerCoors(), m_vSpawn1) < 0.0f) {
			vehicle1 = TryToGenerateCopCar(m_vSpawn1, m_vTarget1);
			if (vehicle1) {
				vehicle1->SetStatus(STATUS_PHYSICS);
				vehicle1->AutoPilot.m_nCruiseSpeed = 16;
				vehicle1->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
				vehicle1->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_CLOSE;
				vehicle1->AutoPilot.m_nTempAction = TEMPACT_GOFORWARD;
				vehicle1->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 100;
				vehicle1->m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 10000;
				vehicle1->SetMoveSpeed(vehicle1->GetForward() * (2.0f / 3.0f));
				CCarAI::AddPoliceCarOccupants(vehicle1);
				m_nLastTimeCreated = CTimer::GetTimeInMilliseconds();
			}
		}
		if (DotProduct2D(FindPlayerSpeed(), FindPlayerCoors(), m_vSpawn2) < 0.0f) {
			vehicle2 = TryToGenerateCopCar(m_vSpawn2, m_vTarget2);
			if (vehicle2) {
				vehicle2->SetStatus(STATUS_PHYSICS);
				vehicle2->AutoPilot.m_nCruiseSpeed = 16;
				vehicle2->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
				vehicle2->AutoPilot.m_nCarMission = MISSION_RAMPLAYER_CLOSE;
				vehicle2->AutoPilot.m_nTempAction = TEMPACT_GOFORWARD;
				vehicle2->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 100;
				vehicle2->m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 10000;
				vehicle2->SetMoveSpeed(vehicle2->GetForward() * (2.0f / 3.0f));
				CCarAI::AddPoliceCarOccupants(vehicle2);
				m_nLastTimeCreated = CTimer::GetTimeInMilliseconds();
			}
		}
		break;
	}
}

CVehicle *
CSetPiece::TryToGenerateCopCar(CVector2D spawn, CVector2D target)
{
	CVehicle *vehicle = new CAutomobile(MI_POLICE, RANDOM_VEHICLE);
	CVector pos, direction;
	CColPoint point;
	int16 total;
	CEntity *entity;
	pos.x = spawn.x;
	pos.y = spawn.y;
	pos.z = 1000.0f;
	if (CWorld::ProcessVerticalLine(pos, -1000.0f, point, entity, true, false, false, false, true, false, nil))
		pos.z = point.GetPoint().z + vehicle->GetHeightAboveRoad();
	direction = CVector(target.x - spawn.x, target.y - spawn.y, 0.0f);
	direction.Normalise();
	vehicle->fx = direction.x;
	vehicle->fy = direction.y;
	vehicle->fz = 0.0f;
	vehicle->rx = direction.y;
	vehicle->ry = -direction.x;
	vehicle->rz = 0.0f;
	vehicle->ux = 0.0f;
	vehicle->uy = 0.0f;
	vehicle->uz = 1.0f;
	vehicle->px = pos.x;
	vehicle->py = pos.y;
	vehicle->pz = pos.z;
	float radius = vehicle->GetColModel()->boundingSphere.radius;
	CWorld::FindObjectsKindaColliding(pos, radius, false, &total, 16, nil, false, true, true, false, false);
	if (total == 0) {
		vehicle->ChangeLawEnforcerState(true);
		CWorld::Add(vehicle);
		return vehicle;
	}
	delete vehicle;
	return nil;
}

CCopPed *
CSetPiece::TryToGenerateCopPed(CVector2D spawn)
{
	CCopPed *cop = new CCopPed(COP_STREET, 0);
	CVector pos;
	CColPoint point;
	int16 total;
	CEntity *entity;
	pos.x = spawn.x;
	pos.y = spawn.y;
	pos.z = 1000.0f;
	if (CWorld::ProcessVerticalLine(pos, -1000.0f, point, entity, true, false, false, false, true, false, nil))
		pos.z = point.GetPoint().z + 0.9f;
	cop->px = pos.x;
	cop->py = pos.y;
	cop->pz = pos.z;
	float radius = cop->GetColModel()->boundingSphere.radius;
	CWorld::FindObjectsKindaColliding(pos, radius, false, &total, 16, nil, false, true, true, false, false);
	if (total == 0) {
		CWorld::Add(cop);
		return cop;
	}
	delete cop;
	return nil;
}

CSetPiece CSetPieces::aSetPieces[NUM_SETPIECES];
int32 CSetPieces::NumSetPieces;
