// CarCtrl.cpp: CCarCtrl. Functions in address order (0x212938 ... 0x21F7C0)
#include "illegalcopy.h"
#include "carctrl.h"
#include "vehicle.h"
#include "ped.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "handling.h"
#include "camera.h"
#include "game.h"
#include "garages.h"
#include "carai.h"
#include "zones.h"
#include "streaming.h"
#include "pathfind.h"
#include "pools.h"
#include "effects.h"
#include "statlines.h"
#include "modelindices.h"
#include "accident.h"
#include "fire.h"
#include "playerinfo.h"
#include "population.h"
#include "animation.h"
#include "waterlevel.h"
#include "carctrlext.h"
#include "inifile.h"

#define DISTANCE_TO_SPAWN_ROADBLOCK_PEDS (51.0f)
#define DISTANCE_TO_SCAN_FOR_DANGER (14.0f)
#define DISTANCE_TO_SCAN_FOR_PED_DANGER (11.0f)
#define ONSCREEN_DESPAWN_RANGE (190.0f)
#define OFFSCREEN_DESPAWN_RANGE (60.0f)
#define REQUEST_ONSCREEN_DISTANCE (140.0f)
#define EXTENDED_RANGE_DESPAWN_MULTIPLIER (1.5f)

#define MAX_CARS_TO_KEEP (2)
#define ATTEMPTS_TO_FIND_NEXT_NODE (15)
#define LANE_WIDTH (5.0f)
#define PATH_LINK(i) gpThePaths->m_carPathLinks[i]
#define DISTANCE2D(a, b) Sqrt(((a).x - (b).x) * ((a).x - (b).x) + ((a).y - (b).y) * ((a).y - (b).y))

enum { PATH_DIRECTION_NONE, PATH_DIRECTION_STRAIGHT = 1, PATH_DIRECTION_RIGHT = 2, PATH_DIRECTION_LEFT = 4 };

CVehicle *apCarsToKeep[MAX_CARS_TO_KEEP];
uint32 aCarsToKeepTime[MAX_CARS_TO_KEEP];

float CCarCtrl::CarDensityMultiplier = 1.0f;
int32 CCarCtrl::NumRandomCars = 0;
int32 CCarCtrl::NumLawEnforcerCars = 0;
int32 CCarCtrl::NumMissionCars = 0;
int32 CCarCtrl::NumParkedCars = 0;
int32 CCarCtrl::NumPermanentVehicles = 0;
int32 CCarCtrl::NumAmbulancesOnDuty = 0;
int32 CCarCtrl::NumFiretrucksOnDuty = 0;
uint32 CCarCtrl::LastTimeAmbulanceCreated = 0;
uint32 CCarCtrl::LastTimeFireTruckCreated = 0;
uint32 CCarCtrl::LastTimeLawEnforcerCreated = 0;
uint8 CCarCtrl::CountDownToCarsAtStart = 0;
int32 *CCarCtrl::TotalNumOfCarsOfRating = nil;
bool CCarCtrl::bCarsGeneratedAroundCamera = false;
int32 CCarCtrl::MaxNumberOfCarsInUse = 30;
int32 CCarCtrl::MiamiViceCycle = 0;
uint32 CCarCtrl::LastTimeMiamiViceGenerated = 0;
bool CCarCtrl::bMadDriversCheat = false;

enum {
	POOR = 1,
	EXEC = 3,
	BIG = 5,
	FIRST_BOAT_RATING = 9,
	COPS = 11,
	COPS_BOAT = 21,
	FIRST_GANG_CAR_RATING = 12,
	NUM_GANG_CAR_CLASSES = 9
};

#ifdef LCS_LIBRW
extern int32 gMoreCars; // extras/World.cpp: SETTING_TRAFFIC over 100 %
// The original makes cars at two distances only, 40 m where nobody sees it and 110 m in front, and there is not always
// room. The additional ones come at any distance around these. -1: the original
static float gCarPlace = -1.0f;
#endif

void
CCarCtrl::GenerateRandomCars()
{
	if (CCutsceneMgr::IsRunning()) {
		CountDownToCarsAtStart = 2;
		return;
	}
	// with less than 8 places free the nearest car disappears, see RemoveCarsIfThePoolGetsFull
	REPLAY(const bool room = gMoreCars == 0 || CPools::GetVehiclePool()->GetNoOfFreeSpaces() > 14;)
	if (NumRandomCars < 30 REPLAY(+10 * gMoreCars) REPLAY(&&room)) {
		if (CountDownToCarsAtStart != 0) {
			if (--CountDownToCarsAtStart == 0) {
				for (int16 i = 0; i < 100; i++)
					GenerateOneRandomCar();
				CTheCarGenerators::GenerateEvenIfPlayerIsCloseCounter = 20;
			}
		} else
			GenerateOneRandomCar();
#ifdef LCS_LIBRW
		if (CountDownToCarsAtStart == 0) {
			for (int32 i = 0; i < 2 * gMoreCars; i++) {
				gCarPlace = CGeneral::GetRandomNumberInRange(0.0f, 1.0f);
				GenerateOneRandomCar();
			}
			gCarPlace = -1.0f;
		}
#endif
	}
	// about once in four seconds
	if ((CTimer::GetTimeInMilliseconds() & 0xFFFFF000) != (CTimer::GetPreviousTimeInMilliseconds() & 0xFFFFF000))
		GenerateEmergencyServicesCar();
}

static inline float
GetPositionAlongCurrentCurve(CVehicle *pVehicle)
{
	uint32 timeInCurve = CTimer::GetTimeInMilliseconds() - pVehicle->AutoPilot.m_nTimeEnteredCurve;
	return (float)timeInCurve / pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve;
}

void
CCarCtrl::GenerateOneRandomCar()
{
	CVector spawnPosition, direction2D, direction, finalPosition, vectorBetweenNodes, directionIncludingCurve;
	CVector speedDifferenceWithTarget, distanceToTarget, moveSpeed;
	CColPoint colPoint;
	CZoneInfo zone;
	int32 carClass, carModel;
	int32 curNodeId, nextNodeId;
	float positionBetweenNodes;
	float frontX, frontY, preferredDistance, angleLimit;
	int32 newLink;
	float distanceMultiplier;
	bool invertAngleLimitTest, testForCollision;
	bool bTopDownCamera = false;
	CPlayerInfo *pPlayer = &CWorld::Players[CWorld::PlayerInFocus];
	CVector vecTargetPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
	CVector vecPlayerSpeed = FindPlayerSpeed();
	gpTheZones->GetZoneInfoForTimeOfDay(&vecTargetPos, &zone);
	pPlayer->m_nTrafficMultiplier = zone.carDensity * pPlayer->m_fRoadDensity;
	if (NumRandomCars >= (uint16)pPlayer->m_nTrafficMultiplier * CarDensityMultiplier * CIniFile::CarNumberMultiplier)
		return;
	if (NumRandomCars + NumLawEnforcerCars + NumMissionCars + NumParkedCars + NumAmbulancesOnDuty +
			NumFiretrucksOnDuty >=
		MaxNumberOfCarsInUse)
		return;
	CPlayerPed *pPlayerPed = CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	if (pPlayerPed->m_Wanted.m_nWantedLevel > 1 &&
		NumLawEnforcerCars < pPlayerPed->m_Wanted.m_MaximumLawEnforcerVehicles &&
		pPlayerPed->m_Wanted.m_CurrentCops < pPlayerPed->m_Wanted.m_MaxCops && CGame::currArea == 0 &&
		(pPlayerPed->m_Wanted.m_nWantedLevel > 3 ||
			pPlayerPed->m_Wanted.m_nWantedLevel > 2 &&
				CTimer::GetTimeInMilliseconds() > LastTimeLawEnforcerCreated + 5000 ||
			CTimer::GetTimeInMilliseconds() > LastTimeLawEnforcerCreated + 8000)) {
		carModel = ChoosePoliceCarModel();
		carClass = COPS;
	} else {
		int32 attempts = 0;
		do {
			carModel = ChooseModel(&zone, &carClass);
			if (carModel == -1)
				return;
			attempts++;
		} while (carClass == COPS && CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel > 0 &&
			attempts < 5);
	}
	distanceMultiplier = 1.0f;
	if (TheCamera.GetForward().z < -0.9f) {
		// looking down: anywhere around the player
		bTopDownCamera = true;
		frontX = frontY = 0.707f;
		invertAngleLimitTest = true;
		angleLimit = -1.0f;
		preferredDistance = OFFSCREEN_DESPAWN_RANGE - 5.0f;
	} else {
		CVehicle *pPlayerVehicle = FindPlayerVehicle();
		if (pPlayerVehicle) {
			if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON &&
				!CMenuManager::m_PrefsFogLightEffects)
				distanceMultiplier = 0.9f;
			distanceMultiplier *= 0.65f;
			if (CMenuManager::m_PrefsFogLightEffects)
				distanceMultiplier *= 1.33333f;
			frontX = pPlayerVehicle->GetMoveSpeed().x;
			frontY = pPlayerVehicle->GetMoveSpeed().y;
			float speed = Sqrt(frontX * frontX + frontY * frontY);
			if (speed > 0.4f) {
				testForCollision = false;
				frontX /= speed;
				frontY /= speed;
				switch (CTimer::GetFrameCounter() & 3) {
				case 0:
				case 1:
					// in a narrow angle in front of the player
					invertAngleLimitTest = true;
					angleLimit = 0.85f;
					preferredDistance =
						TheCamera.GenerationDistMultiplier * REQUEST_ONSCREEN_DISTANCE * distanceMultiplier;
					break;
				case 2:
					invertAngleLimitTest = true;
					angleLimit = 0.707f;
					preferredDistance =
						TheCamera.GenerationDistMultiplier * REQUEST_ONSCREEN_DISTANCE * distanceMultiplier;
					break;
				case 3:
					// close to the player, at the side
					angleLimit = 0.707f;
					invertAngleLimitTest = false;
					preferredDistance = 40.0f;
					break;
				}
			} else if (speed > 0.1f) {
				testForCollision = false;
				frontX /= speed;
				frontY /= speed;
				switch (CTimer::GetFrameCounter() & 3) {
				case 0:
					invertAngleLimitTest = true;
					angleLimit = 0.85f;
					preferredDistance =
						TheCamera.GenerationDistMultiplier * REQUEST_ONSCREEN_DISTANCE * distanceMultiplier;
					break;
				case 1:
					invertAngleLimitTest = true;
					angleLimit = 0.707f;
					preferredDistance =
						TheCamera.GenerationDistMultiplier * REQUEST_ONSCREEN_DISTANCE * distanceMultiplier;
					break;
				case 2:
				case 3:
					angleLimit = 0.707f;
					invertAngleLimitTest = false;
					preferredDistance = 40.0f;
					break;
				}
			} else {
				frontX = TheCamera.CamFrontXNorm;
				frontY = TheCamera.CamFrontYNorm;
				testForCollision = true;
				switch (CTimer::GetFrameCounter() & 1) {
				case 0:
					invertAngleLimitTest = true;
					angleLimit = 0.707f;
					preferredDistance =
						TheCamera.GenerationDistMultiplier * REQUEST_ONSCREEN_DISTANCE * distanceMultiplier;
					break;
				case 1:
					angleLimit = 0.707f;
					invertAngleLimitTest = false;
					preferredDistance = 40.0f;
					break;
				}
			}
		} else {
			testForCollision = true;
			frontX = TheCamera.CamFrontXNorm;
			frontY = TheCamera.CamFrontYNorm;
			distanceMultiplier = 0.65f;
			if (CMenuManager::m_PrefsFogLightEffects)
				distanceMultiplier *= 1.33333f;
			switch (CTimer::GetFrameCounter() & 1) {
			case 0:
				invertAngleLimitTest = true;
				angleLimit = 0.707f;
				preferredDistance = TheCamera.GenerationDistMultiplier * REQUEST_ONSCREEN_DISTANCE * distanceMultiplier;
				break;
			case 1:
				angleLimit = 0.707f;
				invertAngleLimitTest = false;
				preferredDistance = 40.0f;
				break;
			}
		}
	}
#ifdef LCS_LIBRW
	if (gCarPlace >= 0.0f && !bTopDownCamera)
		preferredDistance *= preferredDistance == 40.0f ? 0.75f + 0.65f * gCarPlace : 1.0f + 0.35f * gCarPlace;
#endif
	if (!gpThePaths->GenerateCarCreationCoors(vecTargetPos.x, vecTargetPos.y, frontX, frontY, preferredDistance,
			angleLimit, invertAngleLimitTest, &spawnPosition, &curNodeId, &nextNodeId, &positionBetweenNodes,
			carClass == COPS && CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel > 0))
		return;
	bool bBoatGenerated = false;
	uint32 spawnRate =
		Min<uint32>(gpThePaths->m_pathNodes[curNodeId].spawnRate, gpThePaths->m_pathNodes[nextNodeId].spawnRate);
	if (!CanGenerateRandomCar(spawnPosition))
		return;
	if ((CGeneral::GetRandomNumber() & 0xF) > spawnRate)
		return;
	if (gpThePaths->m_pathNodes[curNodeId].bWaterPath) {
		bBoatGenerated = true;
		if (carClass == COPS) {
			carClass = COPS_BOAT;
			carModel = MI_PREDATOR;
			if (!CStreaming::HasModelLoaded(MI_PREDATOR)) {
				CStreaming::RequestModel(MI_PREDATOR, STREAMFLAGS_DEPENDENCY);
				return;
			}
		} else {
			int32 i = 10;
			do {
				carClass = ChooseBoatRating(&zone);
				carModel = ChooseBoatModel(carClass);
				i--;
			} while ((carModel == -1 || !CStreaming::HasModelLoaded(carModel)) && i > 0);
			if (i == 0)
				return;
		}
		if ((gpThePaths->m_pathNodes[curNodeId].bOnlySmallBoats ||
				gpThePaths->m_pathNodes[nextNodeId].bOnlySmallBoats) &&
			BoatWithTallMast(carModel))
			return;
	}
	int16 colliding;
	CWorld::FindObjectsKindaColliding(
		spawnPosition, bBoatGenerated ? 40.0f : 10.0f, true, &colliding, 2, 0, false, true, true, false, false);
	if (colliding != 0)
		return;
	if (!bBoatGenerated) {
		bool reachable = gpThePaths->TestCoorsCloseness(spawnPosition, false, vecTargetPos);
		if (!reachable)
			return;
	}
	int16 idInNode = 0;
	while (idInNode < gpThePaths->m_pathNodes[curNodeId].numLinks &&
		gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNodeId].firstLink + idInNode) != nextNodeId)
		idInNode++;
	idInNode += gpThePaths->m_pathNodes[curNodeId].firstLink;
	int16 connectionId = gpThePaths->m_carPathConnections[idInNode];
	int16 lanesOnCurrentRoad;
	if (PATH_LINK(connectionId).pathNodeIndex == nextNodeId)
		lanesOnCurrentRoad = PATH_LINK(connectionId).numLeftLanes;
	else
		lanesOnCurrentRoad = PATH_LINK(connectionId).numRightLanes;
	if (lanesOnCurrentRoad == 0)
		return;
	CVehicle *pVehicle;
	if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(carModel))->m_vehicleType == VEHICLE_TYPE_BIKE)
		pVehicle = new CBike(carModel, RANDOM_VEHICLE);
	else if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(carModel))->m_vehicleType == VEHICLE_TYPE_BOAT)
		pVehicle = new CBoat(carModel, RANDOM_VEHICLE);
	else
		pVehicle = new CAutomobile(carModel, RANDOM_VEHICLE);
	pVehicle->AutoPilot.m_nPrevRouteNode = 0;
	pVehicle->AutoPilot.m_nCurrentRouteNode = curNodeId;
	pVehicle->AutoPilot.m_nNextRouteNode = nextNodeId;
	switch (carClass) {
	case COPS:
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		if (CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_nWantedLevel == 0) {
			pVehicle->AutoPilot.m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(12.0f, 16.0f);
			pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed;
			pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
			pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		} else {
			pVehicle->AutoPilot.m_nCruiseSpeed = CCarAI::FindPoliceCarSpeedForWantedLevel(pVehicle);
			pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed / 2;
			pVehicle->AutoPilot.m_nCarMission = CCarAI::FindPoliceCarMissionForWantedLevel();
			pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		}
		if (carModel == MI_FBICAR) {
			pVehicle->m_currentColour1 = 0;
			pVehicle->m_currentColour2 = 0;
		}
		pVehicle->bCreatedAsPoliceVehicle = true;
		break;
	case COPS_BOAT:
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		pVehicle->AutoPilot.m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(12.0f, 16.0f);
		pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed;
		pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		pVehicle->AutoPilot.m_nCarMission = CCarAI::FindPoliceBoatMissionForWantedLevel();
		pVehicle->bCreatedAsPoliceVehicle = true;
		break;
	default:
		pVehicle->AutoPilot.m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(9.0f, 14.0f);
		if (carClass == EXEC)
			pVehicle->AutoPilot.m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(12.0f, 18.0f);
		else if (carClass == POOR)
			pVehicle->AutoPilot.m_nCruiseSpeed = CGeneral::GetRandomNumberInRange(7.0f, 10.0f);
		if (pVehicle->GetColModel()->boundingBox.max.y - pVehicle->GetColModel()->boundingBox.min.y > 10.0f ||
			carClass == BIG)
			pVehicle->AutoPilot.m_nCruiseSpeed = pVehicle->AutoPilot.m_nCruiseSpeed * 3 / 4;
		pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed;
		pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		break;
	}
	if (pVehicle->GetModelIndex() == MI_MRWHOOP)
		pVehicle->m_bSirenOrAlarm = true;
	pVehicle->AutoPilot.m_nNextPathNodeInfo = connectionId;
	pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane =
		CGeneral::GetRandomNumber() % lanesOnCurrentRoad;
	CColModel *pColModel = CModelInfo::ms_modelInfoPtrs[pVehicle->GetModelIndex()]->GetColModel();
	float carLength = pColModel->boundingBox.max.y - pColModel->boundingBox.min.y;
	carLength = carLength / 2.0f + 1.0f;
	CVector2D curNodePos, nextNodePos;
	gpThePaths->m_pathNodes[curNodeId].GetPosition2D(curNodePos);
	gpThePaths->m_pathNodes[nextNodeId].GetPosition2D(nextNodePos);
	float distanceBetweenNodes = (curNodePos - nextNodePos).Magnitude();
	// a car that is longer than the link goes to its middle
	if (distanceBetweenNodes / 2.0f < carLength)
		positionBetweenNodes = 0.5f;
	else
		positionBetweenNodes =
			Min(Max(positionBetweenNodes, carLength / distanceBetweenNodes), 1.0f - carLength / distanceBetweenNodes);
	if (curNodeId >= nextNodeId)
		pVehicle->AutoPilot.m_nNextDirection = 1;
	else
		pVehicle->AutoPilot.m_nNextDirection = -1;
	if (gpThePaths->m_pathNodes[curNodeId].numLinks == 1) {
		// nowhere to go
		delete pVehicle;
		return;
	}
	int16 nextConnection = pVehicle->AutoPilot.m_nNextPathNodeInfo;
	while (nextConnection == pVehicle->AutoPilot.m_nNextPathNodeInfo) {
		newLink = CGeneral::GetRandomNumber() % gpThePaths->m_pathNodes[curNodeId].numLinks;
		nextConnection = gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[curNodeId].firstLink + newLink];
	}
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = nextConnection;
	if (gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNodeId].firstLink + newLink) < curNodeId)
		pVehicle->AutoPilot.m_nCurrentDirection = -1;
	else
		pVehicle->AutoPilot.m_nCurrentDirection = 1;
	direction = CVector(gpThePaths->m_pathNodes[nextNodeId].GetX(), gpThePaths->m_pathNodes[nextNodeId].GetY(),
					gpThePaths->m_pathNodes[nextNodeId].GetZ()) -
		CVector(gpThePaths->m_pathNodes[curNodeId].GetX(), gpThePaths->m_pathNodes[curNodeId].GetY(),
			gpThePaths->m_pathNodes[curNodeId].GetZ());
	CVector &dir = direction;
	direction2D = dir;
	float length = Sqrt(direction2D.x * direction2D.x + direction2D.y * direction2D.y);
	if (length == 0.0f)
		direction2D.x = 1.0f;
	else {
		direction2D.x /= length;
		direction2D.y /= length;
	}
	direction.Normalise();
	pVehicle->fx = direction.x;
	pVehicle->fy = direction.y;
	pVehicle->fz = direction.z;
	pVehicle->rx = direction2D.y;
	pVehicle->ry = -direction2D.x;
	pVehicle->rz = 0.0f;
	pVehicle->ux = 0.0f;
	pVehicle->uy = 0.0f;
	pVehicle->uz = 1.0f;
	float currentDir = pVehicle->GetCurrentDirection() / 100.0f;
	float nextDir = pVehicle->AutoPilot.m_nNextDirection / 100.0f;
	float currentPathLinkForwardX = PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirX * currentDir;
	float currentPathLinkForwardY = PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirY * currentDir;
	float nextPathLinkForwardX = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirX * nextDir;
	float nextPathLinkForwardY = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirY * nextDir;
	float currentLaneOffset = (pVehicle->AutoPilot.m_nCurrentLane +
								  PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).OneWayLaneOffset()) *
		LANE_WIDTH;
	float nextLaneOffset =
		(pVehicle->AutoPilot.m_nNextLane + PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).OneWayLaneOffset()) *
		LANE_WIDTH;
	CVector positionOnCurrentLinkIncludingLane(
		PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetX() + currentPathLinkForwardY * currentLaneOffset,
		PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetY() - currentPathLinkForwardX * currentLaneOffset,
		0.0f);
	CVector positionOnNextLinkIncludingLane(
		PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).GetX() + nextPathLinkForwardY * nextLaneOffset,
		PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).GetY() - nextPathLinkForwardX * nextLaneOffset, 0.0f);
	float directionCurrent = pVehicle->GetCurrentDirection() / 100.0f;
	float directionNext = pVehicle->AutoPilot.m_nNextDirection / 100.0f;
	float factor = CCurves::CalcSpeedScaleFactor(&positionOnCurrentLinkIncludingLane, &positionOnNextLinkIncludingLane,
		PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirX * directionCurrent,
		PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirY * directionCurrent,
		PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirX * directionNext,
		PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirY * directionNext);
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = 1000.0f / pVehicle->AutoPilot.m_fMaxTrafficSpeed * factor;
	pVehicle->AutoPilot.m_nTimeEnteredCurve = CTimer::GetTimeInMilliseconds() -
		pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve * (positionBetweenNodes + 0.5f);
	float positionAlongCurve = GetPositionAlongCurrentCurve(pVehicle);
	CVector directionCurrentLink(currentPathLinkForwardX, currentPathLinkForwardY, 0.0f);
	CVector directionNextLink(nextPathLinkForwardX, nextPathLinkForwardY, 0.0f);
	CCurves::CalcCurvePoint(&positionOnCurrentLinkIncludingLane, &positionOnNextLinkIncludingLane,
		&directionCurrentLink, &directionNextLink, positionAlongCurve, pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve,
		&spawnPosition, &directionIncludingCurve);
	vectorBetweenNodes = CVector(gpThePaths->m_pathNodes[curNodeId].GetX(), gpThePaths->m_pathNodes[curNodeId].GetY(),
							 gpThePaths->m_pathNodes[curNodeId].GetZ()) -
		CVector(gpThePaths->m_pathNodes[nextNodeId].GetX(), gpThePaths->m_pathNodes[nextNodeId].GetY(),
			gpThePaths->m_pathNodes[nextNodeId].GetZ());
	finalPosition = spawnPosition + vectorBetweenNodes * (2.0f / vectorBetweenNodes.Magnitude());
	finalPosition.z = CVector(gpThePaths->m_pathNodes[curNodeId].GetX(), gpThePaths->m_pathNodes[curNodeId].GetY(),
						  gpThePaths->m_pathNodes[curNodeId].GetZ())
						  .z *
			(1.0f - positionBetweenNodes) +
		CVector(gpThePaths->m_pathNodes[nextNodeId].GetX(), gpThePaths->m_pathNodes[nextNodeId].GetY(),
			gpThePaths->m_pathNodes[nextNodeId].GetZ())
				.z *
			positionBetweenNodes;
	float groundZ = 1000000000.0f;
	if (bBoatGenerated) {
		float waterLevel;
		if (!CWaterLevel::GetWaterLevel(finalPosition.x, finalPosition.y, finalPosition.z, &waterLevel, true)) {
			delete pVehicle;
			return;
		}
		groundZ = waterLevel;
	} else {
		CEntity *pEntity;
		if (CWorld::ProcessVerticalLine(
				finalPosition, 1000.0f, colPoint, pEntity, true, false, false, false, true, false, 0))
			groundZ = colPoint.GetPoint().z;
		if (CWorld::ProcessVerticalLine(
				finalPosition, -1000.0f, colPoint, pEntity, true, false, false, false, true, false, 0)) {
			bool closer = Abs(colPoint.GetPoint().z - finalPosition.z) < Abs(groundZ - finalPosition.z);
			if (closer)
				groundZ = colPoint.GetPoint().z;
		}
	}
	if (groundZ == 1000000000.0f || Abs(groundZ - finalPosition.z) > 7.0f) {
		delete pVehicle;
		return;
	}
	if (CModelInfo::IsBoatModel(pVehicle->GetModelIndex())) {
		finalPosition.z = groundZ;
		pVehicle->bExtendedRange = true;
	} else
		finalPosition.z = groundZ + pVehicle->GetHeightAboveRoad();
	pVehicle->SetPosition(finalPosition);
	moveSpeed = directionIncludingCurve / 60.0f;
	pVehicle->SetMoveSpeed(moveSpeed);
	speedDifferenceWithTarget = directionIncludingCurve / 60.0f - vecPlayerSpeed;
	distanceToTarget = spawnPosition - vecTargetPos;
	switch (carClass) {
	case COPS:
		if (pVehicle->AutoPilot.m_nCarMission == MISSION_CRUISE)
			pVehicle->SetStatus(STATUS_SIMPLE);
		else
			pVehicle->SetStatus(STATUS_PHYSICS);
		pVehicle->ChangeLawEnforcerState(1);
		break;
	case COPS_BOAT:
		pVehicle->ChangeLawEnforcerState(1);
		pVehicle->SetStatus(STATUS_PHYSICS);
		break;
	default:
		if (bBoatGenerated)
			pVehicle->SetStatus(STATUS_PHYSICS);
		else
			pVehicle->SetStatus(STATUS_SIMPLE);
		break;
	}
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)pVehicle->m_rslObject, 0);
	if (pVehicle->GetIsOnScreen()) {
		float distance = (vecTargetPos - pVehicle->GetPosition()).Magnitude2D();
		float limit = TheCamera.GenerationDistMultiplier * distanceMultiplier * ONSCREEN_DESPAWN_RANGE;
		if ((pVehicle->bExtendedRange ? distance > limit * EXTENDED_RANGE_DESPAWN_MULTIPLIER : distance > limit) ||
			distance < TheCamera.GenerationDistMultiplier * distanceMultiplier * 130.0f) {
			delete pVehicle;
			return;
		}
		bool tooClose = (TheCamera.GetPosition() - pVehicle->GetPosition()).Magnitude2D() <
				TheCamera.GenerationDistMultiplier * distanceMultiplier * 105.0f ||
			bTopDownCamera;
		if (tooClose) {
			delete pVehicle;
			return;
		}
		if (pVehicle->GetModelIndex() == MI_MARQUIS) {
			delete pVehicle;
			return;
		}
	} else {
		float distance = (vecTargetPos - pVehicle->GetPosition()).Magnitude2D();
		bool tooFar = (pVehicle->bExtendedRange ? distance > OFFSCREEN_DESPAWN_RANGE * EXTENDED_RANGE_DESPAWN_MULTIPLIER
												: distance > OFFSCREEN_DESPAWN_RANGE) &&
			!bTopDownCamera;
		if (tooFar) {
			delete pVehicle;
			return;
		}
	}
	if (testForCollision) {
		CWorld::FindObjectsKindaColliding(pVehicle->GetPosition(),
			CModelInfo::ms_modelInfoPtrs[pVehicle->GetModelIndex()]->GetColModel()->boundingSphere.radius +
				20.0f REPLAY(/ (1 + gMoreCars)),
			true, &colliding, 2, 0, false, true, false, false, false);
		if (colliding != 0) {
			delete pVehicle;
			return;
		}
	}
	CWorld::FindObjectsKindaColliding(
		pVehicle->GetPosition(), pVehicle->GetBoundRadius(), true, &colliding, 2, 0, false, true, true, false, false);
	if (colliding != 0) {
		delete pVehicle;
		return;
	}
	if (speedDifferenceWithTarget.x * distanceToTarget.x + speedDifferenceWithTarget.y * distanceToTarget.y < 0.0f) {
		((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))
			->AvoidSameVehicleColour(&pVehicle->m_currentColour1, &pVehicle->m_currentColour2);
		CWorld::Add(pVehicle);
		if (carClass == COPS || carClass == COPS_BOAT)
			CCarAI::AddPoliceCarOccupants(pVehicle);
		else {
			pVehicle->SetUpDriver();
			int32 passengers = 0;
			uint8 maxPassengers = pVehicle->m_nNumMaxPassengers;
			for (int32 i = 0; i < maxPassengers; i++)
				passengers += CGeneral::GetRandomNumberInRange(0.0f, 1.0f) < 0.125f ? 1 : 0;
			int32 id = pVehicle->GetModelIndex();
			if (CModelInfo::IsCarModel(id)) {
				int32 van = CAnimManager::GetAnimationBlockIndex("van");
				if (CModelInfo::GetModelInfo(id)->GetAnimFileIndex() == van && passengers >= 1)
					passengers = 1;
			}
			for (int32 i = 0; i < passengers; i++) {
				pVehicle->SetupPassenger(i);
				if (pVehicle->pPassengers[i]) {
					pVehicle->pPassengers[i]->bCarPassenger = true;
					CPopulation::ms_nTotalCarPassengerPeds++;
				}
			}
		}
		int32 nMadDrivers;
		switch (pVehicle->GetVehicleAppearance()) {
		case VEHICLE_APPEARANCE_BIKE: nMadDrivers = 20; break;
		case VEHICLE_APPEARANCE_BOAT: nMadDrivers = 40; break;
		default: nMadDrivers = 3; break;
		}
		if ((CGeneral::GetRandomNumber() & 0x7F) < nMadDrivers || bMadDriversCheat) {
			pVehicle->SetStatus(STATUS_PHYSICS);
			pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			pVehicle->AutoPilot.m_nCruiseSpeed += 10;
		}
		if (carClass == COPS)
			LastTimeLawEnforcerCreated = CTimer::GetTimeInMilliseconds();
		if (pVehicle->GetModelIndex() == MI_CADDY) {
			pVehicle->SetStatus(STATUS_PHYSICS);
			pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		}
		if (carClass == COPS && pVehicle->GetModelIndex() == MI_VICECHEE) {
			switch (MiamiViceCycle) {
			case 0:
				((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->SetVehicleColour(53, 77);
				break;
			case 1:
				((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->SetVehicleColour(15, 77);
				break;
			case 2:
				((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->SetVehicleColour(41, 77);
				break;
			case 3:
				((CVehicleModelInfo *)CModelInfo::GetModelInfo(pVehicle->GetModelIndex()))->SetVehicleColour(61, 77);
				break;
			}
		}
	} else {
		delete pVehicle;
		return;
	}
	float rnd = CGeneral::GetRandomNumberInRange(0.0f, 1.0f);
	if (rnd >= 0.995f && CModelInfo::IsCarModel(pVehicle->GetModelIndex()) && !pVehicle->bIsLawEnforcer) {
		CVector pos = pVehicle->GetPosition() + pVehicle->GetForward() * 6.0f;
		if (CPopulation::AddDeadPedInFrontOfCar(pos, pVehicle)) {
			pVehicle->AutoPilot.m_nCruiseSpeed = 0;
			pVehicle->SetMoveSpeed(0.0f, 0.0f, 0.0f);
			for (int32 i = 0; i < pVehicle->m_nNumPassengers; i++) {
				CPed *pPassenger = pVehicle->pPassengers[i];
				if (pPassenger) {
					pPassenger->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
					pPassenger->m_nLastPedState = PED_WANDER_PATH;
					pPassenger->m_vehicleInAccident = pVehicle;
					pPassenger->bDeadPedInFrontOfCar = true;
					pVehicle->RegisterReference((CEntity **)&pPassenger->m_vehicleInAccident);
				}
			}
			if (pVehicle->pDriver) {
				pVehicle->pDriver->SetObjective(OBJECTIVE_LEAVE_CAR, pVehicle);
				pVehicle->pDriver->m_nLastPedState = PED_WANDER_PATH;
				pVehicle->pDriver->m_vehicleInAccident = pVehicle;
				pVehicle->pDriver->bDeadPedInFrontOfCar = true;
				pVehicle->pDriver->m_vehicleInAccident->RegisterReference(
					(CEntity **)&pVehicle->pDriver->m_vehicleInAccident);
			}
		}
	}
}

int32
CCarCtrl::ChooseCarRating(CZoneInfo *pZoneInfo)
{
	int32 rnd = CGeneral::GetRandomNumberInRange(0, 1000);
	int32 i;
	for (i = 0; i < NUM_CAR_CLASSES - 1; i++) {
		if (rnd < pZoneInfo->carThreshold[i])
			return i;
	}
	return i;
}

int32
CCarCtrl::ChooseBoatRating(CZoneInfo *pZoneInfo)
{
	int32 rnd = CGeneral::GetRandomNumberInRange(0, 1000);
	int32 i;
	for (i = FIRST_BOAT_RATING; i < FIRST_BOAT_RATING + NUM_BOAT_CLASSES - 1; i++) {
		if (rnd < pZoneInfo->boatThreshold[i - FIRST_BOAT_RATING])
			return i;
	}
	return i;
}

int32
CCarCtrl::ChooseModel(CZoneInfo *pZone, int32 *pClass)
{
	int32 model;
	int32 i = 10;
	int32 rnd = CGeneral::GetRandomNumberInRange(0, 1000); // once for all attempts
	do {
		if (rnd < pZone->copThreshold) {
			*pClass = COPS;
			model = ChoosePoliceCarModel();
			continue;
		}
		int32 j;
		for (j = 0; j < NUM_GANG_CAR_CLASSES; j++) {
			if (rnd < pZone->gangThreshold[j]) {
				*pClass = j + FIRST_GANG_CAR_RATING;
				model = ChooseGangCarModel(j);
				break;
			}
		}
		if (j != NUM_GANG_CAR_CLASSES)
			continue;
		*pClass = ChooseCarRating(pZone);
		model = ChooseCarModel(*pClass);
	} while (--i > 0 && (model == -1 || !CStreaming::HasModelLoaded(model)));
	if (i == 0)
		return -1;
	CBaseModelInfo *mi = CModelInfo::GetModelInfo(model);
	if (mi == nil || mi->GetColModel() == nil || mi->GetColModel()->boundingSphere.radius > 20.0f)
		//! FAKE: `return -1` does not match
		goto noModel;
	return model;
noModel:
	return -1;
}

int32
CCarCtrl::ChooseCarModel(int32 vehclass)
{
	++NumRequestsOfCarRating[vehclass];
	if (NumOfLoadedCarsOfRating[vehclass] == 0)
		return -1;
	int32 rnd = CGeneral::GetRandomNumberInRange(0, CarFreqArrays[vehclass][NumOfLoadedCarsOfRating[vehclass] - 1]);
	int32 index = 0;
	while (rnd > CarFreqArrays[vehclass][index])
		index++;
	return LoadedCarsArray[vehclass][index];
}

int32
CCarCtrl::ChooseCarModelToLoad(int32 rating)
{
	return CarArrays[rating][CGeneral::GetRandomNumberInRange(0, TotalNumOfCarsOfRating[rating])];
}

int32
CCarCtrl::ChooseBoatModel(int32 rating)
{
	++NumRequestsOfCarRating[rating];
	return ChooseCarModel(rating);
}

int32
CCarCtrl::ChoosePoliceCarModel()
{
	if (FindPlayerPed()->m_Wanted.AreMiamiViceRequired() &&
		CTimer::GetTimeInMilliseconds() > LastTimeMiamiViceGenerated + 120000 &&
		CStreaming::HasModelLoaded(MI_VICECHEE)) {
		switch (MiamiViceCycle) {
		case 0:
			if (CStreaming::HasModelLoaded(MI_VICE1) && CStreaming::HasModelLoaded(MI_VICE2))
				return MI_VICECHEE;
			break;
		case 1:
			if (CStreaming::HasModelLoaded(MI_VICE3) && CStreaming::HasModelLoaded(MI_VICE4))
				return MI_VICECHEE;
			break;
		case 2:
			if (CStreaming::HasModelLoaded(MI_VICE5) && CStreaming::HasModelLoaded(MI_VICE6))
				return MI_VICECHEE;
			break;
		case 3:
			if (CStreaming::HasModelLoaded(MI_VICE7) && CStreaming::HasModelLoaded(MI_VICE8))
				return MI_VICECHEE;
			break;
		}
	}
	if (FindPlayerPed()->m_Wanted.AreSwatRequired() && CStreaming::HasModelLoaded(MI_ENFORCER) &&
		CStreaming::HasModelLoaded(MI_SWAT))
		return CGeneral::GetRandomNumberInRange(0, 3) != 2 ? MI_POLICE : MI_ENFORCER;
	if (FindPlayerPed()->m_Wanted.AreFbiRequired() && CStreaming::HasModelLoaded(MI_FBICAR) &&
		CStreaming::HasModelLoaded(MI_FBI))
		return MI_FBICAR;
	if (FindPlayerPed()->m_Wanted.AreArmyRequired() && CStreaming::HasModelLoaded(MI_RHINO) &&
		CStreaming::HasModelLoaded(MI_BARRACKS) && CStreaming::HasModelLoaded(MI_ARMY))
		return CGeneral::GetRandomNumberInRange(0, 2) ? MI_RHINO : MI_BARRACKS;
	return MI_POLICE;
}

int32
CCarCtrl::ChooseGangCarModel(int32 gang)
{
	if (!CStreaming::HasModelLoaded(CGangs::Gang[gang].m_nPedModel1MI) ||
		!CStreaming::HasModelLoaded(CGangs::Gang[gang].m_nPedModel2MI))
		return -1;
	return CGangs::GetGangVehicleModel(gang);
}

void
CCarCtrl::AddToLoadedVehicleArray(int32 mi, int32 rating, int32 freq)
{
	LoadedCarsArray[rating][NumOfLoadedCarsOfRating[rating]] = mi;
	CarFreqArrays[rating][NumOfLoadedCarsOfRating[rating]] = freq;
	if (NumOfLoadedCarsOfRating[rating])
		CarFreqArrays[rating][NumOfLoadedCarsOfRating[rating]] +=
			CarFreqArrays[rating][NumOfLoadedCarsOfRating[rating] - 1];
	NumOfLoadedCarsOfRating[rating]++;
}

void
CCarCtrl::RemoveFromLoadedVehicleArray(int32 mi, int32 rating)
{
	int32 index = 0;
	while (LoadedCarsArray[rating][index] != -1) {
		if (LoadedCarsArray[rating][index] == mi)
			break;
		index++;
	}
	int32 freq = CarFreqArrays[rating][index];
	if (index > 0)
		freq -= CarFreqArrays[rating][index - 1];
	while (LoadedCarsArray[rating][index + 1] != -1) {
		LoadedCarsArray[rating][index] = LoadedCarsArray[rating][index + 1];
		CarFreqArrays[rating][index] = CarFreqArrays[rating][index + 1] - freq;
		index++;
	}
	--NumOfLoadedCarsOfRating[rating];
}

void
CCarCtrl::RemoveDistantCars()
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (pVehicle == nil)
			continue;
		PossiblyRemoveVehicle(pVehicle);
		if (PC_ONLY(pool->GetSlot(i) &&) pVehicle->bCreateRoadBlockPeds) { // (it may be gone now)
			CVector playerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
			if (DISTANCE2D(pVehicle->GetPosition(), playerPos) < DISTANCE_TO_SPAWN_ROADBLOCK_PEDS) {
				CRoadBlocks::GenerateRoadBlockCopsForCar(pVehicle, pVehicle->m_nRoadblockType);
				pVehicle->bCreateRoadBlockPeds = false;
			}
		}
	}
}

void
CCarCtrl::RemoveCarsIfThePoolGetsFull()
{
	if ((CTimer::GetFrameCounter() & 7) != 2)
		return;
	CVehiclePool *pool = CPools::GetVehiclePool();
	if (pool->GetNoOfFreeSpaces() >= 8)
		return;
	int32 i = pool->GetSize();
	float md = 10000000.0f;
	CVehicle *pClosestVehicle = nil;
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (pVehicle == nil)
			continue;
		if (IsThisVehicleInteresting(pVehicle) || pVehicle->bIsLocked)
			continue;
		if (!pVehicle->CanBeDeleted() || CCranes::IsThisCarBeingTargettedByAnyCrane(pVehicle))
			continue;
		float distance = (TheCamera.GetPosition() - pVehicle->GetPosition()).Magnitude();
		if (distance < md) {
			md = distance;
			pClosestVehicle = pVehicle;
		}
	}
	if (pClosestVehicle) {
		DebugPrintf(":::::::::::'Nearest removed' cause pools was full -> NumRandomCars %d\n", NumRandomCars);
		CWorld::Remove(pClosestVehicle);
		delete pClosestVehicle;
	}
}

void
CCarCtrl::PossiblyRemoveVehicle(CVehicle *pVehicle)
{
	CVector vecPlayerPos, pos; //! @bug vecPlayerPos is set in the block below only, but used outside of it
	PC_ONLY(vecPlayerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);)
	if (!IsThisVehicleInteresting(pVehicle) && !pVehicle->bIsLocked && pVehicle->CanBeDeleted() &&
		!CCranes::IsThisCarBeingTargettedByAnyCrane(pVehicle)) {
		if (pVehicle->bFadeOut &&
			CVisibilityComponents::GetElementGroupAlpha((RslElementGroup *)pVehicle->m_rslObject) == 0) {
			CWorld::Remove(pVehicle);
			delete pVehicle;
			return;
		}
		vecPlayerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
		float multiplier = 1.0f;
		if (FindPlayerVehicle() && TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON &&
			!CMenuManager::m_PrefsFogLightEffects)
			multiplier = 0.75f;
		float distanceToPlayer = DISTANCE2D(pVehicle->GetPosition(), vecPlayerPos);
		float threshold;
		if (pVehicle->GetIsOnScreen() || TheCamera.Cams[TheCamera.ActiveCam].LookingLeft ||
			TheCamera.Cams[TheCamera.ActiveCam].LookingRight || TheCamera.Cams[TheCamera.ActiveCam].LookingBehind ||
			TheCamera.GetLookDirection() == 0 || pVehicle->VehicleCreatedBy == PARKED_VEHICLE ||
			pVehicle->GetModelIndex() == MI_AMBULAN || pVehicle->GetModelIndex() == MI_FIRETRUCK ||
			pVehicle->bIsLawEnforcer || pVehicle->bIsCarParkVehicle ||
			CTimer::GetTimeInMilliseconds() < pVehicle->m_nSetPieceExtendedRangeTime)
			threshold = ONSCREEN_DESPAWN_RANGE * (TheCamera.GenerationDistMultiplier * multiplier);
		else
			threshold = OFFSCREEN_DESPAWN_RANGE;
		if (TheCamera.GetForward().z < -0.9f)
			threshold = 70.0f;
		if (pVehicle->bExtendedRange)
			threshold *= EXTENDED_RANGE_DESPAWN_MULTIPLIER;
		if (distanceToPlayer > threshold) {
			pos = pVehicle->GetPosition();
			if (!CGarages::IsPointWithinHideOutGarage(pos)) {
				if (pVehicle->GetIsOnScreen())
					pVehicle->bFadeOut = true;
				else {
					CWorld::Remove(pVehicle);
					delete pVehicle;
				}
				return;
			}
		}
	}
	if ((pVehicle->GetStatus() == STATUS_SIMPLE ||
			pVehicle->GetStatus() == STATUS_PHYSICS &&
				(pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS ||
					pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS)) &&
		CTimer::GetTimeInMilliseconds() - pVehicle->AutoPilot.m_nTimeToStartMission > 5000 &&
		CTimer::GetTimeInMilliseconds() > pVehicle->m_nSetPieceExtendedRangeTime && !pVehicle->GetIsOnScreen()) {
		CVector dist = pVehicle->GetPosition() - vecPlayerPos;
		if (dist.Magnitude2D() > 22.0f && !IsThisVehicleInteresting(pVehicle) && !pVehicle->bIsLocked &&
			pVehicle->CanBeDeleted() && !CTrafficLights::ShouldCarStopForLight(pVehicle, true) &&
			!CTrafficLights::ShouldCarStopForBridge(pVehicle)) {
			pos = pVehicle->GetPosition();
			if (!CGarages::IsPointWithinHideOutGarage(pos)) {
				CWorld::Remove(pVehicle);
				delete pVehicle;
				return;
			}
		}
	}
	if (pVehicle->GetStatus() == STATUS_WRECKED) {
		if (pVehicle->m_nTimeOfDeath != 0) {
			if (CTimer::GetTimeInMilliseconds() > pVehicle->m_nTimeOfDeath + 60000 &&
				CTimer::GetTimeInMilliseconds() > pVehicle->m_nSetPieceExtendedRangeTime &&
				!pVehicle->GetIsOnScreen()) {
				CVector dist = pVehicle->GetPosition() - vecPlayerPos;
				if (dist.MagnitudeSqr() > SQR(6.5f)) {
					pos = pVehicle->GetPosition();
					if (!CGarages::IsPointWithinHideOutGarage(pos)) {
						CWorld::Remove(pVehicle);
						delete pVehicle;
					}
				}
			}
		}
	}
}

int32
CCarCtrl::CountCarsOfType(int32 mi)
{
	int32 total = 0;
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (pVehicle == nil)
			continue;
		if (pVehicle->GetModelIndex() == mi)
			total++;
	}
	return total;
}

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
static inline float
GetRandomOffsetX(int32 seed, int32 node)
{
	return (((seed + node) & 7) - 3) * 0.009f;
}
static inline float
GetRandomOffsetY(int32 seed, int32 node)
{
	return (((seed + node) >> 3 & 7) - 3) * 0.009f;
}

void
CCarCtrl::UpdateCarOnRails(CVehicle *pVehicle)
{
	CVector positionIncludingCurve;
	CVector directionIncludingCurve;
	CVector unused; //! GUESS: unused, inferred from the size of the frame
	if (pVehicle->AutoPilot.m_nTempAction == TEMPACT_WAIT) {
		pVehicle->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
		pVehicle->AutoPilot.ModifySpeed(0.0f);
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction) {
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
			pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
			pVehicle->AutoPilot.m_nTimeToStartMission = CTimer::GetTimeInMilliseconds();
		}
		return;
	}
	SlowCarOnRailsDownForTrafficAndLights(pVehicle);
	if ((int64)CTimer::GetTimeInMilliseconds() >=
		pVehicle->AutoPilot.m_nTimeEnteredCurve + pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve)
		PickNextNodeAccordingStrategy(pVehicle);
	if (pVehicle->GetStatus() == STATUS_PHYSICS)
		return;
	float between = (float)(CTimer::GetTimeInMilliseconds() - pVehicle->AutoPilot.m_nTimeEnteredCurve) /
		pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve;
	float currentDirection = pVehicle->AutoPilot.m_nCurrentDirection * 0.01f;
	float nextDirection = pVehicle->AutoPilot.m_nNextDirection * 0.01f;
	float currentPathLinkForwardX =
		gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].dirX * currentDirection;
	float currentPathLinkForwardY =
		gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].dirY * currentDirection;
	float nextPathLinkForwardX =
		gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].dirX * nextDirection;
	float nextPathLinkForwardY =
		gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].dirY * nextDirection;
	float currentLaneOffset =
		(pVehicle->AutoPilot.m_nCurrentLane +
			gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].OneWayLaneOffset()) *
		LANE_WIDTH;
	float nextLaneOffset = (pVehicle->AutoPilot.m_nNextLane +
							   gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].OneWayLaneOffset()) *
		LANE_WIDTH;
	CVector directionCurrentLink, directionNextLink;
	directionCurrentLink.x =
		GetRandomOffsetX(pVehicle->m_randomSeed, pVehicle->AutoPilot.m_nCurrentPathNodeInfo) + currentPathLinkForwardX;
	directionCurrentLink.y =
		GetRandomOffsetY(pVehicle->m_randomSeed, pVehicle->AutoPilot.m_nCurrentPathNodeInfo) + currentPathLinkForwardY;
	directionNextLink.x =
		GetRandomOffsetX(pVehicle->m_randomSeed, pVehicle->AutoPilot.m_nNextPathNodeInfo) + nextPathLinkForwardX;
	directionNextLink.y =
		GetRandomOffsetY(pVehicle->m_randomSeed, pVehicle->AutoPilot.m_nNextPathNodeInfo) + nextPathLinkForwardY;
	directionCurrentLink.z = directionNextLink.z = 0.0f;
	directionCurrentLink.Normalise();
	directionNextLink.Normalise();
	CVector positionOnCurrentLinkIncludingLane(
		gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].GetX() +
			currentPathLinkForwardY * currentLaneOffset,
		gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].GetY() -
			currentPathLinkForwardX * currentLaneOffset,
		0.0f);
	CVector positionOnNextLinkIncludingLane(gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].GetX() +
			nextPathLinkForwardY * nextLaneOffset,
		gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].GetY() -
			nextPathLinkForwardX * nextLaneOffset,
		0.0f);
	CCurves::CalcCurvePoint(&positionOnCurrentLinkIncludingLane, &positionOnNextLinkIncludingLane,
		&directionCurrentLink, &directionNextLink, between, pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve,
		&positionIncludingCurve, &directionIncludingCurve);
	positionIncludingCurve.z = 15.0f;
	DragCarToPoint(pVehicle, &positionIncludingCurve);
	directionIncludingCurve *= 1.0f / 60.0f;
	pVehicle->SetMoveSpeed(directionIncludingCurve);
}

static inline float
GetCruiseSpeed(CVehicle *pVehicle)
{
	return pVehicle->AutoPilot.m_nCruiseSpeed * pVehicle->AutoPilot.m_fCruiseSpeedMultiplier;
}

float
CCarCtrl::FindMaximumSpeedForThisCarInTraffic(CVehicle *pVehicle)
{
	if (pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS ||
		pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_PLOUGH_THROUGH)
		return GetCruiseSpeed(pVehicle);
	float left = pVehicle->GetPosition().x - DISTANCE_TO_SCAN_FOR_DANGER;
	float top = pVehicle->GetPosition().y - DISTANCE_TO_SCAN_FOR_DANGER;
	float right = pVehicle->GetPosition().x + DISTANCE_TO_SCAN_FOR_DANGER;
	float bottom = pVehicle->GetPosition().y + DISTANCE_TO_SCAN_FOR_DANGER;
	int32 xstart = Max(CWorld::GetSectorIndex(left), 0);
	int32 ystart = Max(CWorld::GetSectorIndex(top), 0);
	int32 xend = Min(CWorld::GetSectorIndex(right), NUMSECTORS_X - 1);
	int32 yend = Min(CWorld::GetSectorIndex(bottom), NUMSECTORS_Y - 1);

	CWorld::AdvanceCurrentScanCode();

	float maxSpeed = GetCruiseSpeed(pVehicle);
	for (int32 y = ystart; y <= yend; y++) {
		for (int32 x = xstart; x <= xend; x++) {
			CSector *s = CWorld::GetSector(x, y);
			SlowCarDownForCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES], pVehicle, left, top, right, bottom, &maxSpeed,
				GetCruiseSpeed(pVehicle));
			SlowCarDownForCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES_OVERLAP], pVehicle, left, top, right, bottom,
				&maxSpeed, GetCruiseSpeed(pVehicle));
			SlowCarDownForCarsSectorList(s->m_lists[ENTITYLIST_2], pVehicle, left, top, right, bottom, &maxSpeed,
				pVehicle->AutoPilot.m_nCruiseSpeed);
			SlowCarDownForPedsSectorList(
				s->m_lists[ENTITYLIST_PEDS], pVehicle, left, top, right, bottom, &maxSpeed, GetCruiseSpeed(pVehicle));
			SlowCarDownForPedsSectorList(s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle, left, top, right, bottom,
				&maxSpeed, GetCruiseSpeed(pVehicle));
		}
	}
	pVehicle->bWarnedPeds = true;
	if (pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS ||
		pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS)
		return maxSpeed;
	return (maxSpeed + GetCruiseSpeed(pVehicle)) / 2.0f;
}

void
CCarCtrl::ScanForPedDanger(CVehicle *pVehicle)
{
	uint8 storedSlowDownFlag = pVehicle->AutoPilot.m_bSlowedDownBecauseOfPeds;
	float left = pVehicle->GetPosition().x - DISTANCE_TO_SCAN_FOR_PED_DANGER;
	float top = pVehicle->GetPosition().y - DISTANCE_TO_SCAN_FOR_PED_DANGER;
	float right = pVehicle->GetPosition().x + DISTANCE_TO_SCAN_FOR_PED_DANGER;
	float bottom = pVehicle->GetPosition().y + DISTANCE_TO_SCAN_FOR_PED_DANGER;
	int32 xstart = Max(CWorld::GetSectorIndex(left), 0);
	int32 ystart = Max(CWorld::GetSectorIndex(top), 0);
	int32 xend = Min(CWorld::GetSectorIndex(right), NUMSECTORS_X - 1);
	int32 yend = Min(CWorld::GetSectorIndex(bottom), NUMSECTORS_Y - 1);

	CWorld::AdvanceCurrentScanCode();

	float maxSpeed = pVehicle->AutoPilot.m_nCruiseSpeed;
	for (int32 y = ystart; y <= yend; y++) {
		for (int32 x = xstart; x <= xend; x++) {
			CSector *s = CWorld::GetSector(x, y);
			SlowCarDownForPedsSectorList(s->m_lists[ENTITYLIST_PEDS], pVehicle, left, top, right, bottom, &maxSpeed,
				pVehicle->AutoPilot.m_nCruiseSpeed);
			SlowCarDownForPedsSectorList(s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle, left, top, right, bottom,
				&maxSpeed, pVehicle->AutoPilot.m_nCruiseSpeed);
		}
	}
	pVehicle->bWarnedPeds = true;
	pVehicle->AutoPilot.m_bSlowedDownBecauseOfPeds = storedSlowDownFlag;
}

void
CCarCtrl::SlowCarOnRailsDownForTrafficAndLights(CVehicle *pVehicle)
{
	float maxSpeed;
	if (CTrafficLights::ShouldCarStopForLight(pVehicle, false) || CTrafficLights::ShouldCarStopForBridge(pVehicle)) {
		CCarAI::CarHasReasonToStop(pVehicle);
		maxSpeed = 0.0f;
	} else
		maxSpeed = FindMaximumSpeedForThisCarInTraffic(pVehicle);
	float curSpeed = pVehicle->AutoPilot.m_fMaxTrafficSpeed;
	if (maxSpeed < curSpeed) {
		if (curSpeed != 0.0f) {
			if (curSpeed < 0.1f) {
				if (curSpeed != 0.0f)
					pVehicle->AutoPilot.ModifySpeed(0.0f);
			} else
				pVehicle->AutoPilot.ModifySpeed(MaxF(maxSpeed, curSpeed - 0.7f * CTimer::GetTimeStep()));
		}
	} else if (maxSpeed > curSpeed)
		pVehicle->AutoPilot.ModifySpeed(MinF(maxSpeed, curSpeed + 0.05f * CTimer::GetTimeStep()));
}

template<class T> static inline void
Normalise2D(T &v)
{
	float length = Sqrt(v.x * v.x + v.y * v.y);
	if (length != 0.0f) {
		v.x /= length;
		v.y /= length;
	} else
		v.x = 1.0f;
}

void
CCarCtrl::SlowCarDownForPedsSectorList(CPtrList &lst, CVehicle *pVehicle, float x_inf, float y_inf, float x_sup,
	float y_sup, float *pSpeed, float curSpeed)
{
	CVector vecToPed;
	float frontOffset = pVehicle->GetColModel()->boundingBox.max.y;
	for (CPtrNode *pNode = lst.first; pNode;) {
		CPed *pPed = (CPed *)pNode->item;
		pNode = pNode->next;
		if (pPed->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		if (!pPed->bUsesCollision)
			continue;
		pPed->m_scanCode = CWorld::GetCurrentScanCode();
		CVector vecPedPos = pPed->GetPosition();
		if (vecPedPos.x > x_inf && vecPedPos.x < x_sup && vecPedPos.y > y_inf && vecPedPos.y < y_sup &&
			Abs(vecPedPos.z - pVehicle->GetPosition().z) < 4.0f) {
			vecToPed = vecPedPos - pVehicle->GetPosition();
			float dotDirection = DotProduct(pVehicle->GetForward(), vecToPed);
			float dotVelocity = DotProduct(pVehicle->GetForward(), pVehicle->m_vecMoveSpeed);
			// if already run him over, don't care
			if (dotDirection > frontOffset) {
				// if car isn't projected to hit a ped in 4 seconds, don't care
				if (dotDirection - frontOffset < 200.0f * dotVelocity) {
					float sidewaysDistance = Abs(DotProduct(pVehicle->GetRight(), vecToPed));
					float sideLength = pVehicle->GetColModel()->boundingBox.max.x;
					if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE)
						sideLength *= 1.6f;
					if (sidewaysDistance <= sideLength + 0.5f) {
						if (pPed->IsPed()) {
							if (pPed->m_nPedState != PED_STEP_AWAY && pPed->m_nPedState != PED_DIVE_AWAY) {
								if (dotDirection - frontOffset < 50.0f * dotVelocity) {
									// very close, time to evade
									if (pVehicle->GetModelIndex() == MI_RCBANDIT) {
										if (dotDirection - frontOffset < 25.0f * dotVelocity)
											pPed->SetEvasiveStep(pVehicle, 0);
									} else if (dotVelocity > 0.3f) {
										if (sidewaysDistance <= sideLength + 0.1f)
											pPed->SetEvasiveDive(pVehicle, 0);
										else
											pPed->SetEvasiveStep(pVehicle, 0);
									} else if (dotVelocity > 0.1f) {
										if (sidewaysDistance <= sideLength + -0.5f)
											pPed->SetEvasiveDive(pVehicle, 0);
										else
											pPed->SetEvasiveStep(pVehicle, 0);
									}
								} else {
									// relatively safe but annoying
									if (pVehicle->GetStatus() == STATUS_PLAYER &&
										pPed->m_nPedState != PED_FLEE_ENTITY && pPed->CharCreatedBy == RANDOM_CHAR) {
										float angleCarToPed = atan2f(pPed->GetPosition().x - pVehicle->GetPosition().x,
											pVehicle->GetPosition().y - pPed->GetPosition().y);
										angleCarToPed = CGeneral::LimitRadianAngle(angleCarToPed);
										pPed->m_fRotationCur = CGeneral::LimitRadianAngle(pPed->m_fRotationCur);
										float visibilityAngle = Abs(angleCarToPed - pPed->m_fRotationCur);
										if (visibilityAngle > PI)
											visibilityAngle = TWOPI - visibilityAngle;
										if (visibilityAngle < HALFPI || pVehicle->m_nCarHornTimer) {
											// if ped sees the danger or if car horn is on
											pPed->SetFlee(pVehicle, 2000);
											pPed->bUsePedNodeSeek = false;
											pPed->SetMoveState(PEDMOVE_RUN);
										}
									} else {
										CPlayerPed *pPlayerPed = (CPlayerPed *)pPed;
										if (pPlayerPed->IsPlayer() && dotDirection < frontOffset + 3.0f &&
											pPlayerPed->IsPedInControl() && pPlayerPed->m_fMoveSpeed < 1.0f &&
											!pPlayerPed->bIsLooking &&
											CTimer::GetTimeInMilliseconds() > pPlayerPed->m_lookTimer) {
											pPlayerPed->AnnoyPlayerPed(false);
											pPlayerPed->SetLookFlag(pVehicle, true);
											pPlayerPed->SetLookTimer(1500);
											if (pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED ||
												pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_BASEBALLBAT ||
												pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_COLT45 ||
												pPlayerPed->GetWeapon()->m_eWeaponType == WEAPONTYPE_UZI)
												pPlayerPed->bShakeFist = true;
										}
									}
								}
							}
						}
						// ped stuff done, now vehicle stuff
						if (dotDirection - frontOffset < 10.0f) {
							if (pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS ||
								pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS ||
								pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_SLOW_DOWN_FOR_CARS) {
								*pSpeed = Min(*pSpeed, Max(0.0f, dotDirection - frontOffset - 1.0f) / 10.0f * curSpeed);
								pVehicle->AutoPilot.m_bSlowedDownBecauseOfPeds = true;
								if (dotDirection - frontOffset < 2.0f) {
									pVehicle->AutoPilot.m_nTempAction = TEMPACT_WAIT;
									pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 3000;
								}
							}
						}
					}
				}
			}
		}
	}
}

void
CCarCtrl::SlowCarDownForCarsSectorList(CPtrList &lst, CVehicle *pVehicle, float x_inf, float y_inf, float x_sup,
	float y_sup, float *pSpeed, float curSpeed)
{
	for (CPtrNode *pNode = lst.first; pNode;) {
		CVehicle *pTestVehicle = (CVehicle *)pNode->item;
		pNode = pNode->next;
		if (pTestVehicle == pVehicle)
			continue;
		if (pTestVehicle->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		if (!pTestVehicle->bUsesCollision)
			continue;
		pTestVehicle->m_scanCode = CWorld::GetCurrentScanCode();
		CVector boundCenter = pTestVehicle->GetBoundCentre();
		if (boundCenter.x > x_inf && boundCenter.x < x_sup && boundCenter.y > y_inf && boundCenter.y < y_sup) {
			if (Abs(boundCenter.z - pVehicle->GetPosition().z) < 5.0f)
				SlowCarDownForOtherCar(pTestVehicle, pVehicle, pSpeed, curSpeed);
		}
	}
}

void
CCarCtrl::SlowCarDownForOtherCar(CEntity *pOtherEntity, CVehicle *pVehicle, float *pSpeed, float curSpeed)
{
	CVector forwardA, forwardB;
	forwardA.x = pVehicle->GetForward().x;
	forwardA.y = pVehicle->GetForward().y;
	Normalise2D(forwardA);
	if ((pOtherEntity->GetPosition().x - pVehicle->GetPosition().x) * forwardA.x +
			(pOtherEntity->GetPosition().y - pVehicle->GetPosition().y) * forwardA.y <
		0.0f)
		return;
	CVehicle *pOtherVehicle = (CVehicle *)pOtherEntity;
	float otherX = 60.0f * pOtherVehicle->GetMoveSpeed().x;
	float otherY = 60.0f * pOtherVehicle->GetMoveSpeed().y;
	float speedX = forwardA.x * curSpeed;
	float speedY = forwardA.y * curSpeed;
	forwardA.z = 0.0f;
	forwardB = CVector(pOtherEntity->fx, pOtherEntity->fy, 0.0f);
	Normalise2D(forwardB);
	float projectionX = otherX - speedX;
	float projectionY = otherY - speedY;
	float proximityA =
		TestCollisionBetween2MovingRects(pOtherVehicle, pVehicle, projectionX, projectionY, &forwardA, &forwardB, 0);
	float proximityB =
		TestCollisionBetween2MovingRects(pVehicle, pOtherVehicle, -projectionX, -projectionY, &forwardB, &forwardA, 1);
	proximityA = Min(proximityA, proximityB);
	if (proximityA >= 0.0f && proximityA < 1.5f) {
		proximityA = Max(0.0f, (proximityA - 0.2f) / 1.3f);
		pVehicle->AutoPilot.m_bSlowedDownBecauseOfCars = true;
		*pSpeed = Min(*pSpeed, proximityA * curSpeed);
	}
	if (proximityA >= 0.0f && proximityA < 0.5f && pOtherEntity->IsVehicle() &&
		CTimer::GetTimeInMilliseconds() - pVehicle->AutoPilot.m_nTimeToStartMission > 15000 &&
		CTimer::GetTimeInMilliseconds() - pOtherVehicle->AutoPilot.m_nTimeToStartMission > 15000) {
		// if cars are standing for 15 seconds, annoy one of them and make it avoid cars
		float dot = pVehicle->GetForward().x * pOtherVehicle->GetForward().x +
			pVehicle->GetForward().y * pOtherVehicle->GetForward().y;
		if (pOtherEntity != FindPlayerVehicle() && dot < -0.5f && pVehicle < pOtherVehicle) {
			*pSpeed = Max(*pSpeed, curSpeed / 5.0f);
			if (pVehicle->GetStatus() == STATUS_SIMPLE) {
				pVehicle->SetStatus(STATUS_PHYSICS);
				SwitchVehicleToRealPhysics(pVehicle);
			}
			pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 1000;
		}
	}
}

float
CCarCtrl::TestCollisionBetween2MovingRects(CVehicle *pVehicleA, CVehicle *pVehicleB, float projectionX,
	float projectionY, CVector *pForwardA, CVector *pForwardB, uint8 id)
{
	float distX = pVehicleA->GetPosition().x - pVehicleB->GetPosition().x;
	float distY = pVehicleA->GetPosition().y - pVehicleB->GetPosition().y;
	CVector2D testedOffset;
	float lenB = pVehicleB->GetColModel()->boundingBox.max.y;
	float widthB = pVehicleB->GetColModel()->boundingBox.max.x;
	float backLenB = -pVehicleB->GetColModel()->boundingBox.min.y;
	float lenA = pVehicleA->GetColModel()->boundingBox.max.y;
	float widthA = pVehicleA->GetColModel()->boundingBox.max.x;
	float backLenA = -pVehicleA->GetColModel()->boundingBox.min.y;
	float proximity = 1.0f;
	for (int16 i = 0; i < 4; i++) {
		switch (i) {
		case 0: // front right corner
			testedOffset.x = distX + lenA * pForwardB->x + widthA * pForwardB->y;
			testedOffset.y = distY + lenA * pForwardB->y - widthA * pForwardB->x;
			break;
		case 1: // front left corner
			testedOffset.x = distX + lenA * pForwardB->x - widthA * pForwardB->y;
			testedOffset.y = distY + lenA * pForwardB->y + widthA * pForwardB->x;
			break;
		case 2: // rear right corner
			testedOffset.x = distX - backLenA * pForwardB->x + widthA * pForwardB->y;
			testedOffset.y = distY - backLenA * pForwardB->y - widthA * pForwardB->x;
			break;
		case 3: // rear left corner
			testedOffset.x = distX - backLenA * pForwardB->x - widthA * pForwardB->y;
			testedOffset.y = distY - backLenA * pForwardB->y + widthA * pForwardB->x;
			break;
		}
		// testing width collision
		float baseWidthProximity = 0.0f;
		float fullWidthProximity = 1.0f;
		float distance = testedOffset.x * pForwardA->y - testedOffset.y * pForwardA->x;
		float projection = projectionX * pForwardA->y - projectionY * pForwardA->x;
		if (distance > widthB) {
			if (projection < 0.0f) {
				float proximityWidth = (widthB - distance) / projection;
				if (proximityWidth < 1.0f) {
					baseWidthProximity = proximityWidth;
					proximityWidth = proximityWidth - (widthB + widthB) / projection;
					if (proximityWidth < 1.0f)
						fullWidthProximity = proximityWidth;
				} else
					baseWidthProximity = 1.0f;
			} else
				baseWidthProximity = 1.0f;
		} else if (distance < -widthB) {
			if (projection > 0.0f) {
				float proximityWidth = -(distance + widthB) / projection;
				if (proximityWidth < 1.0f) {
					baseWidthProximity = proximityWidth;
					proximityWidth = proximityWidth + (widthB + widthB) / projection;
					if (proximityWidth < 1.0f)
						fullWidthProximity = proximityWidth;
				} else
					baseWidthProximity = 1.0f;
			} else
				baseWidthProximity = 1.0f;
		} else if (projection > 0.0f)
			fullWidthProximity = (widthB - distance) / projection;
		else if (projection < 0.0f)
			fullWidthProximity = -(widthB + distance) / projection;
		// testing length collision
		float baseLengthProximity = 0.0f;
		float fullLengthProximity = 1.0f;
		distance = testedOffset.x * pForwardA->x + testedOffset.y * pForwardA->y;
		projection = projectionX * pForwardA->x + projectionY * pForwardA->y;
		if (distance > lenB) {
			if (projection < 0.0f) {
				float proximityLength = (lenB - distance) / projection;
				if (proximityLength < 1.0f) {
					baseLengthProximity = proximityLength;
					proximityLength = proximityLength - (lenB + backLenB) / projection;
					if (proximityLength < 1.0f)
						fullLengthProximity = proximityLength;
				} else
					baseLengthProximity = 1.0f;
			} else
				baseLengthProximity = 1.0f;
		} else if (distance < -backLenB) {
			if (projection > 0.0f) {
				float proximityLength = -(distance + backLenB) / projection;
				if (proximityLength < 1.0f) {
					baseLengthProximity = proximityLength;
					proximityLength = proximityLength + (lenB + backLenB) / projection;
					if (proximityLength < 1.0f)
						fullLengthProximity = proximityLength;
				} else
					baseLengthProximity = 1.0f;
			} else
				baseLengthProximity = 1.0f;
		} else if (projection > 0.0f)
			fullLengthProximity = (lenB - distance) / projection;
		else if (projection < 0.0f)
			fullLengthProximity = -(backLenB + distance) / projection;
		float baseProximity = Max(baseWidthProximity, baseLengthProximity);
		if (baseProximity < fullWidthProximity && baseProximity < fullLengthProximity)
			proximity = Min(proximity, baseProximity);
	}
	return proximity;
}

float
CCarCtrl::FindAngleToWeaveThroughTraffic(
	CVehicle *pVehicle, CPhysical *pTarget, float angleToTarget, float angleForward)
{
	float distanceToTest = MinF(2.0f, pVehicle->GetMoveSpeed().Magnitude2D() / 0.4f + 1.0f) * 12.0f;
	float left = pVehicle->GetPosition().x - distanceToTest;
	float top = pVehicle->GetPosition().y - distanceToTest;
	float right = pVehicle->GetPosition().x + distanceToTest;
	float bottom = pVehicle->GetPosition().y + distanceToTest;
	int32 xstart = Max(CWorld::GetSectorIndex(left), 0);
	int32 ystart = Max(CWorld::GetSectorIndex(top), 0);
	int32 xend = Min(CWorld::GetSectorIndex(right), NUMSECTORS_X - 1);
	int32 yend = Min(CWorld::GetSectorIndex(bottom), NUMSECTORS_Y - 1);

	float angleToWeaveLeft, angleToWeaveRight;
	angleToWeaveLeft = angleToWeaveRight = angleToTarget;

	CWorld::AdvanceCurrentScanCode();

	float angleDiffFromActualToTarget = angleForward - angleToTarget;
	float angleToWeaveLeftLastIteration = -9999.9f;
	float angleToWeaveRightLastIteration = -9999.9f;
	if (angleToWeaveLeftLastIteration != angleToWeaveLeft || angleToWeaveRightLastIteration != angleToWeaveRight)
		while (true) {
			angleToWeaveLeftLastIteration = angleToWeaveLeft;
			angleToWeaveRightLastIteration = angleToWeaveRight;
			for (int32 y = ystart; y <= yend; y++) {
				for (int32 x = xstart; x <= xend; x++) {
					CSector *s = CWorld::GetSector(x, y);
					WeaveThroughCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES], pVehicle, pTarget, left, top, right,
						bottom, &angleToWeaveLeft, &angleToWeaveRight);
					WeaveThroughCarsSectorList(s->m_lists[ENTITYLIST_VEHICLES_OVERLAP], pVehicle, pTarget, left, top,
						right, bottom, &angleToWeaveLeft, &angleToWeaveRight);
					WeaveThroughPedsSectorList(s->m_lists[ENTITYLIST_PEDS], pVehicle, pTarget, left, top, right, bottom,
						&angleToWeaveLeft, &angleToWeaveRight);
					WeaveThroughPedsSectorList(s->m_lists[ENTITYLIST_PEDS_OVERLAP], pVehicle, pTarget, left, top, right,
						bottom, &angleToWeaveLeft, &angleToWeaveRight);
					WeaveThroughObjectsSectorList(s->m_lists[ENTITYLIST_OBJECTS], pVehicle, left, top, right, bottom,
						&angleToWeaveLeft, &angleToWeaveRight);
					WeaveThroughObjectsSectorList(s->m_lists[ENTITYLIST_OBJECTS_OVERLAP], pVehicle, left, top, right,
						bottom, &angleToWeaveLeft, &angleToWeaveRight);
				}
			}
			float newRight = angleToWeaveRight;
			if (angleToWeaveLeftLastIteration == angleToWeaveLeft && angleToWeaveRightLastIteration == newRight)
				break;
		}
	angleToTarget =
		CGeneral::LimitRadianAngle(angleToTarget + CGeneral::LimitRadianAngle(angleDiffFromActualToTarget) / 2.0f);
	float angleDiffLeft = angleToWeaveLeft - angleToTarget;
	float angleDiffRight = angleToWeaveRight - angleToTarget;
	float absLeft = Abs(CGeneral::LimitRadianAngle(angleDiffLeft));
	float absRight = Abs(CGeneral::LimitRadianAngle(angleDiffRight));
	if (absLeft > HALFPI && absRight > HALFPI)
		return angleToTarget;
	if (Abs(absLeft - absRight) < 0.08f)
		return angleToWeaveRight;
	return absLeft < absRight ? angleToWeaveLeft : angleToWeaveRight;
}

void
CCarCtrl::WeaveThroughCarsSectorList(CPtrList &lst, CVehicle *pVehicle, CPhysical *pTarget, float x_inf, float y_inf,
	float x_sup, float y_sup, float *pAngleToWeaveLeft, float *pAngleToWeaveRight)
{
	for (CPtrNode *pNode = lst.first; pNode;) {
		CVehicle *pTestVehicle = (CVehicle *)pNode->item;
		pNode = pNode->next;
		if (pTestVehicle->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		if (!pTestVehicle->bUsesCollision)
			continue;
		if (pTestVehicle == pTarget)
			continue;
		pTestVehicle->m_scanCode = CWorld::GetCurrentScanCode();
		if (pTestVehicle->GetBoundCentre().x > x_inf && pTestVehicle->GetBoundCentre().x < x_sup &&
			pTestVehicle->GetBoundCentre().y > y_inf && pTestVehicle->GetBoundCentre().y < y_sup &&
			Abs(pTestVehicle->GetPosition().z - pVehicle->GetPosition().z) < 4.0f) {
			if (pTestVehicle != pVehicle && (!pVehicle->bPartOfConvoy || !pTestVehicle->bPartOfConvoy))
				WeaveForOtherCar(pTestVehicle, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
		}
	}
}

void
CCarCtrl::WeaveThroughPedsSectorList(CPtrList &lst, CVehicle *pVehicle, CPhysical *pTarget, float x_inf, float y_inf,
	float x_sup, float y_sup, float *pAngleToWeaveLeft, float *pAngleToWeaveRight)
{
	for (CPtrNode *pNode = lst.first; pNode;) {
		CPed *pPed = (CPed *)pNode->item;
		pNode = pNode->next;
		if (pPed->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		if (!pPed->bUsesCollision)
			continue;
		if (pPed == pTarget)
			continue;
		pPed->m_scanCode = CWorld::GetCurrentScanCode();
		if (pPed->GetPosition().x > x_inf && pPed->GetPosition().x < x_sup && pPed->GetPosition().y > y_inf &&
			pPed->GetPosition().y < y_sup && Abs(pPed->GetPosition().z - pVehicle->GetPosition().z) < 4.0f) {
			if (pPed->m_pCurSurface != pVehicle && pPed->m_attachedTo != pVehicle)
				WeaveForPed(pPed, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
		}
	}
}

void
CCarCtrl::WeaveThroughObjectsSectorList(CPtrList &lst, CVehicle *pVehicle, float x_inf, float y_inf, float x_sup,
	float y_sup, float *pAngleToWeaveLeft, float *pAngleToWeaveRight)
{
	for (CPtrNode *pNode = lst.first; pNode;) {
		CObject *pObject = (CObject *)pNode->item;
		pNode = pNode->next;
		if (pObject->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		if (!pObject->bUsesCollision)
			continue;
		pObject->m_scanCode = CWorld::GetCurrentScanCode();
		bool weave = pObject->GetPosition().x > x_inf && pObject->GetPosition().x < x_sup &&
			pObject->GetPosition().y > y_inf && pObject->GetPosition().y < y_sup &&
			Abs(pObject->GetPosition().z - pVehicle->GetPosition().z) < 8.0f && pObject->GetUp().z > 0.9f;
		if (weave)
			WeaveForObject(pObject, pVehicle, pAngleToWeaveLeft, pAngleToWeaveRight);
	}
}

bool
CCarCtrl::PickNextNodeAccordingStrategy(CVehicle *pVehicle)
{
	pVehicle->AutoPilot.m_nCruiseSpeedMultiplierType =
		gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode].speedLimit;
	switch (pVehicle->AutoPilot.m_nCarMission) {
	case MISSION_RAMPLAYER_FARAWAY:
	case MISSION_BLOCKPLAYER_FARAWAY:
		PickNextNodeToChaseCar(pVehicle, FindPlayerCoors().x, FindPlayerCoors().y, FindPlayerVehicle());
		return false;
	case MISSION_RAMCAR_FARAWAY:
	case MISSION_BLOCKCAR_FARAWAY:
		PickNextNodeToChaseCar(pVehicle, pVehicle->AutoPilot.m_pTargetCar->GetPosition().x,
			pVehicle->AutoPilot.m_pTargetCar->GetPosition().y, pVehicle->AutoPilot.m_pTargetCar);
		return false;
	case MISSION_GOTOCOORDS:
	case MISSION_GOTOCOORDS_ACCURATE: return PickNextNodeToFollowPath(pVehicle);
	default:
		PickNextNodeRandomly(pVehicle);
		if (gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode].bOnlySmallBoats &&
			BoatWithTallMast(pVehicle->GetModelIndex()))
			pVehicle->AutoPilot.m_nCruiseSpeed = 0;
		return false;
	}
}

void
CCarCtrl::PickNextNodeRandomly(CVehicle *pVehicle)
{
	if (pVehicle->m_nRouteSeed != 0) {
		CGeneral::SetRandomSeed(pVehicle->m_nRouteSeed);
		pVehicle->m_nRouteSeed++;
	}
	int32 curNode = pVehicle->AutoPilot.m_nNextRouteNode;
	int32 prevNode = pVehicle->AutoPilot.m_nCurrentRouteNode;
	uint8 totalLinks = gpThePaths->m_pathNodes[curNode].numLinks;
	int32 curLink = pVehicle->AutoPilot.m_nNextPathNodeInfo;
	int8 lanes;
	bool isOnOneWayRoad;
	if (gpThePaths->m_carPathLinks[curLink].pathNodeIndex == curNode) {
		lanes = gpThePaths->m_carPathLinks[curLink].numLeftLanes;
		isOnOneWayRoad = gpThePaths->m_carPathLinks[curLink].numRightLanes == 0;
	} else {
		lanes = gpThePaths->m_carPathLinks[curLink].numRightLanes;
		isOnOneWayRoad = gpThePaths->m_carPathLinks[curLink].numLeftLanes == 0;
	}
	uint8 allowedDirections = PATH_DIRECTION_NONE;
	if (pVehicle->AutoPilot.m_nNextLane == 0) // we are always allowed to turn left from the leftmost lane
		allowedDirections |= PATH_DIRECTION_LEFT;
	if (pVehicle->AutoPilot.m_nNextLane == lanes - 1) // and right from the rightmost lane
		allowedDirections |= PATH_DIRECTION_RIGHT;
	if (lanes < 3 ||
		allowedDirections == PATH_DIRECTION_NONE) // straight on small roads or from one of the middle lanes
		allowedDirections |= PATH_DIRECTION_STRAIGHT;
	pVehicle->AutoPilot.m_nPrevRouteNode = pVehicle->AutoPilot.m_nCurrentRouteNode;
	pVehicle->AutoPilot.m_nCurrentRouteNode = pVehicle->AutoPilot.m_nNextRouteNode;
	int16 attempt;
	int16 nextLink;
	int32 linkId;
	bool goingAgainstOneWayRoad;
	bool nextNodeIsOneWayRoad;
	uint8 direction;
	for (attempt = 0; attempt == 0 ||
		(attempt < ATTEMPTS_TO_FIND_NEXT_NODE &&
			(prevNode == pVehicle->AutoPilot.m_nNextRouteNode || !(direction & allowedDirections) ||
				(gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode].bDeadEnd &&
					!gpThePaths->m_pathNodes[prevNode].bDeadEnd) ||
				(gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode].bDisabled &&
					!gpThePaths->m_pathNodes[prevNode].bDisabled) ||
				(pVehicle->AutoPilot.m_bStayInCurrentLevel &&
					gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode].bBetweenLevels &&
					!gpThePaths->m_pathNodes[prevNode].bBetweenLevels) ||
				goingAgainstOneWayRoad || (isOnOneWayRoad && nextNodeIsOneWayRoad)));
		attempt++) {
		nextLink = CGeneral::GetRandomNumber() % totalLinks;
		pVehicle->AutoPilot.m_nNextRouteNode =
			gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNode].firstLink + nextLink);
		direction =
			FindPathDirection(prevNode, pVehicle->AutoPilot.m_nCurrentRouteNode, pVehicle->AutoPilot.m_nNextRouteNode);
		linkId = gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[curNode].firstLink + nextLink];
		if (gpThePaths->m_carPathLinks[linkId].pathNodeIndex == curNode) {
			goingAgainstOneWayRoad = gpThePaths->m_carPathLinks[linkId].HasNoRightLanes();
			nextNodeIsOneWayRoad = gpThePaths->m_carPathLinks[linkId].HasNoLeftLanes();
		} else {
			goingAgainstOneWayRoad = gpThePaths->m_carPathLinks[linkId].HasNoLeftLanes();
			nextNodeIsOneWayRoad = gpThePaths->m_carPathLinks[linkId].HasNoRightLanes();
		}
	}
	if (attempt >= ATTEMPTS_TO_FIND_NEXT_NODE) {
		// if we failed 15 times, then remove dead end, one way road and current lane limitations
		for (attempt = 0; attempt == 0 ||
			(attempt < ATTEMPTS_TO_FIND_NEXT_NODE &&
				(prevNode == pVehicle->AutoPilot.m_nNextRouteNode ||
					(gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode].bDisabled &&
						!gpThePaths->m_pathNodes[prevNode].bDisabled) ||
					(pVehicle->AutoPilot.m_bStayInCurrentLevel &&
						gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode].bBetweenLevels &&
						!gpThePaths->m_pathNodes[prevNode].bBetweenLevels) ||
					goingAgainstOneWayRoad));
			attempt++) {
			nextLink = CGeneral::GetRandomNumber() % totalLinks;
			pVehicle->AutoPilot.m_nNextRouteNode =
				gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNode].firstLink + nextLink);
			linkId = gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[curNode].firstLink + nextLink];
			if (gpThePaths->m_carPathLinks[linkId].pathNodeIndex == curNode)
				goingAgainstOneWayRoad = gpThePaths->m_carPathLinks[linkId].HasNoRightLanes();
			else
				goingAgainstOneWayRoad = gpThePaths->m_carPathLinks[linkId].HasNoLeftLanes();
		}
	}
	if (attempt >= ATTEMPTS_TO_FIND_NEXT_NODE) {
		// if we failed again, remove the U-turn limitation and remove randomness
		for (nextLink = 0; nextLink < totalLinks; nextLink++) {
			pVehicle->AutoPilot.m_nNextRouteNode =
				gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNode].firstLink + nextLink);
			linkId = gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[curNode].firstLink + nextLink];
			if (gpThePaths->m_carPathLinks[linkId].pathNodeIndex == curNode) {
				goingAgainstOneWayRoad = gpThePaths->m_carPathLinks[linkId].HasNoRightLanes();
			} else {
				goingAgainstOneWayRoad = gpThePaths->m_carPathLinks[linkId].HasNoLeftLanes();
			}
			if (!goingAgainstOneWayRoad &&
				(!gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode].bDisabled ||
					gpThePaths->m_pathNodes[prevNode].bDisabled) &&
				(!pVehicle->AutoPilot.m_bStayInCurrentLevel ||
					!gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode].bBetweenLevels ||
					gpThePaths->m_pathNodes[prevNode].bBetweenLevels))
				break;
		}
		if (nextLink >= totalLinks) {
			DebugPrintf("Couldn't find ANYTHING. Just go back from where we came.\n");
			pVehicle->AutoPilot.m_nNextRouteNode = prevNode;
			nextLink = 0;
		}
	}
	if (prevNode == pVehicle->AutoPilot.m_nNextRouteNode) {
		// we can no longer shift the vehicle without physics if we have to turn it around
		pVehicle->SetStatus(STATUS_PHYSICS);
		SwitchVehicleToRealPhysics(pVehicle);
	}
	pVehicle->AutoPilot.m_nTimeEnteredCurve += pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve;
	pVehicle->AutoPilot.m_nPreviousPathNodeInfo = pVehicle->AutoPilot.m_nCurrentPathNodeInfo;
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = pVehicle->AutoPilot.m_nNextPathNodeInfo;
	pVehicle->AutoPilot.m_nPreviousDirection = pVehicle->AutoPilot.m_nCurrentDirection;
	pVehicle->AutoPilot.m_nCurrentDirection = pVehicle->AutoPilot.m_nNextDirection;
	pVehicle->AutoPilot.m_nCurrentLane = pVehicle->AutoPilot.m_nNextLane;
	pVehicle->AutoPilot.m_nNextPathNodeInfo =
		gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[curNode].firstLink + nextLink];
	if (curNode < pVehicle->AutoPilot.m_nNextRouteNode) {
		pVehicle->AutoPilot.m_nNextDirection = -1;
		lanes = gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].numRightLanes;
	} else {
		pVehicle->AutoPilot.m_nNextDirection = 1;
		lanes = gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].numLeftLanes;
	}
	float currentDirection = pVehicle->AutoPilot.m_nCurrentDirection / 100.0f;
	float currentPathLinkForwardX =
		gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].dirX * currentDirection;
	float nextDirection = pVehicle->AutoPilot.m_nNextDirection / 100.0f;
	float nextPathLinkForwardX =
		gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].dirX * nextDirection;
	if (lanes < 0)
		pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane;
	else {
		if ((CGeneral::GetRandomNumber() & 0x600) == 0) {
			// 25% chance the vehicle will try to switch lane
			CVector2D posCur, posNext;
			gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode].GetPosition2D(posCur);
			gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nNextRouteNode].GetPosition2D(posNext);
			CVector2D dist(posNext.x - posCur.x, posNext.y - posCur.y);
			if (dist.MagnitudeSqr() < 14.0f * 14.0f) {
			} else {
				if (CGeneral::GetRandomNumberInRange(0, 2) == 0)
					pVehicle->AutoPilot.m_nNextLane++;
				else
					pVehicle->AutoPilot.m_nNextLane--;
			}
		}
		int32 lane = pVehicle->AutoPilot.m_nNextLane;
		int32 lastLane = lanes - 1;
		lane = lane < lastLane ? lane : lastLane;
		pVehicle->AutoPilot.m_nNextLane = Max(lane, 0);
	}
	if (pVehicle->AutoPilot.m_bStayInFastLane)
		pVehicle->AutoPilot.m_nNextLane = 0;
	float currentLaneOffset =
		(pVehicle->AutoPilot.m_nCurrentLane +
			gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].OneWayLaneOffset()) *
		LANE_WIDTH;
	float nextLaneOffset = (pVehicle->AutoPilot.m_nNextLane +
							   gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].OneWayLaneOffset()) *
		LANE_WIDTH;
	CVector positionOnCurrentLinkIncludingLane(
		gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].GetX() + currentLaneOffset,
		gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].GetY() -
			currentPathLinkForwardX * currentLaneOffset,
		0.0f);
	CVector positionOnNextLinkIncludingLane(
		gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].GetX() + nextLaneOffset,
		gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].GetY() -
			nextPathLinkForwardX * nextLaneOffset,
		0.0f);
	float currentDir = pVehicle->AutoPilot.m_nCurrentDirection / 100.0f;
	float nextDir = pVehicle->AutoPilot.m_nNextDirection / 100.0f;
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = 1000.0f / pVehicle->AutoPilot.m_fMaxTrafficSpeed *
		CCurves::CalcSpeedScaleFactor(&positionOnCurrentLinkIncludingLane, &positionOnNextLinkIncludingLane,
			gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].dirX * currentDir,
			gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nCurrentPathNodeInfo].dirY * currentDir,
			gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].dirX * nextDir,
			gpThePaths->m_carPathLinks[pVehicle->AutoPilot.m_nNextPathNodeInfo].dirY * nextDir);
	if (pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve < 10)
		debug("fout\n");
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = Max(pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve, 10);
}

uint8
CCarCtrl::FindPathDirection(int32 prevNode, int32 curNode, int32 nextNode)
{
	CVector2D cur, prev, next;
	gpThePaths->m_pathNodes[curNode].GetPosition2D(cur);
	gpThePaths->m_pathNodes[nextNode].GetPosition2D(next);
	gpThePaths->m_pathNodes[prevNode].GetPosition2D(prev);
	float prevToCurX = cur.x - prev.x;
	float prevToCurY = cur.y - prev.y;
	float curToNextX = next.x - cur.x;
	float curToNextY = next.y - cur.y;
	float dist = Sqrt(prevToCurX * prevToCurX + prevToCurY * prevToCurY);
	if (dist == 0.0f)
		return PATH_DIRECTION_NONE;
	prevToCurX /= dist;
	prevToCurY /= dist;
	dist = Sqrt(curToNextX * curToNextX + curToNextY * curToNextY);
	if (dist == 0.0f)
		return PATH_DIRECTION_NONE;
	curToNextX /= dist;
	curToNextY /= dist;
	float sinDirection = prevToCurX * curToNextY - prevToCurY * curToNextX;
	if (sinDirection > 0.77f)
		return PATH_DIRECTION_LEFT;
	if (sinDirection < -0.77f)
		return PATH_DIRECTION_RIGHT;
	return PATH_DIRECTION_STRAIGHT;
}

// gives the lane of the next link and the time that the vehicle needs for the curve

void
CCarCtrl::PickNextNodeToChaseCar(CVehicle *pVehicle, float targetX, float targetY, CVehicle *pTarget)
{
	if (pVehicle->m_nRouteSeed != 0) {
		CGeneral::SetRandomSeed(pVehicle->m_nRouteSeed);
		pVehicle->m_nRouteSeed++;
	}
	int32 curNode = pVehicle->AutoPilot.m_nNextRouteNode;
	int32 prevNode = pVehicle->AutoPilot.m_nCurrentRouteNode;
	CPathNode *pTargetNode[2];
	int16 numNodes;
	float distanceToTargetNode;
	gpThePaths->DoPathSearch(0,
		CVector(gpThePaths->m_pathNodes[curNode].GetX(), gpThePaths->m_pathNodes[curNode].GetY(),
			gpThePaths->m_pathNodes[curNode].GetZ()),
		curNode, CVector(targetX, targetY, 0.0f), pTargetNode, &numNodes, 2, pVehicle, &distanceToTargetNode, 100.0f,
		-1);
	int32 newNextNode;
	int16 nextLink;
	if ((numNodes == 1 || numNodes == 2) && pTargetNode[0] != &gpThePaths->m_pathNodes[curNode]) {
		newNextNode = pTargetNode[0] - gpThePaths->m_pathNodes;
		for (nextLink = 0;
			gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNode].GetFirstLink() + nextLink) != newNextNode;
			nextLink++)
			;
	} else if (numNodes == 2 && pTargetNode[1] != &gpThePaths->m_pathNodes[curNode]) {
		newNextNode = pTargetNode[1] - gpThePaths->m_pathNodes;
		for (nextLink = 0;
			gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNode].GetFirstLink() + nextLink) != newNextNode;
			nextLink++)
			;
	} else {
		float angleToTarget =
			CGeneral::GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y);
		int32 numLinks = gpThePaths->m_pathNodes[curNode].numLinks;
		nextLink = 0;
		newNextNode = 0;
		float lowestAngleChange = 10.0f;
		for (int16 i = 0; i < numLinks; i++) {
			int32 conNode = gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[curNode].firstLink + i);
			if (conNode == prevNode && numLinks > 1)
				continue;
			CVector2D posCur, posCon;
			gpThePaths->m_pathNodes[conNode].GetPosition2D(posCon);
			gpThePaths->m_pathNodes[curNode].GetPosition2D(posCur);
			float angle = CGeneral::GetATanOfXY(posCon.x - posCur.x, posCon.y - posCur.y);
			angle = CGeneral::LimitRadianAngle(angle - angleToTarget);
			angle = Abs(angle);
			if (angle <= lowestAngleChange) {
				nextLink = i;
				lowestAngleChange = angle;
				newNextNode = conNode;
			}
		}
	}
	pVehicle->AutoPilot.m_nPrevRouteNode = pVehicle->AutoPilot.m_nCurrentRouteNode;
	pVehicle->AutoPilot.m_nCurrentRouteNode = pVehicle->AutoPilot.m_nNextRouteNode;
	pVehicle->AutoPilot.m_nNextRouteNode = newNextNode;
	pVehicle->AutoPilot.m_nTimeEnteredCurve += pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve;
	pVehicle->AutoPilot.m_nPreviousPathNodeInfo = pVehicle->AutoPilot.m_nCurrentPathNodeInfo;
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = pVehicle->AutoPilot.m_nNextPathNodeInfo;
	pVehicle->AutoPilot.m_nPreviousDirection = pVehicle->AutoPilot.m_nCurrentDirection;
	pVehicle->AutoPilot.m_nCurrentDirection = pVehicle->AutoPilot.m_nNextDirection;
	pVehicle->AutoPilot.m_nCurrentLane = pVehicle->AutoPilot.m_nNextLane;
	pVehicle->AutoPilot.m_nNextPathNodeInfo =
		gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[curNode].firstLink + nextLink];
	int8 lanesOnNextNode;
	if (curNode < pVehicle->AutoPilot.m_nNextRouteNode) {
		pVehicle->AutoPilot.m_nNextDirection = -1;
		lanesOnNextNode = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).numLeftLanes;
	} else {
		pVehicle->AutoPilot.m_nNextDirection = 1;
		lanesOnNextNode = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).numRightLanes;
	}
	float currentDirection = pVehicle->AutoPilot.m_nCurrentDirection / 100.0f;
	float nextDirection = pVehicle->AutoPilot.m_nNextDirection / 100.0f;
	float currentPathLinkForwardX = PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirX * currentDirection;
	float currentPathLinkForwardY = PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirY * currentDirection;
	float nextPathLinkForwardX = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirX * nextDirection;
	float nextPathLinkForwardY = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirY * nextDirection;
	if (lanesOnNextNode < 0)
		pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane;
	else {
		float dx = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).GetX() -
			PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetX();
		float dy = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).GetY() -
			PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetY();
		if (dx * dx + dy * dy > 7.0f * 7.0f) {
			// 25% chance the vehicle will try to switch lane, but not when it follows a car from far away
			if (pVehicle->AutoPilot.m_nCarMission != MISSION_RAMPLAYER_FARAWAY &&
				pVehicle->AutoPilot.m_nCarMission != MISSION_BLOCKPLAYER_FARAWAY &&
				pVehicle->AutoPilot.m_nCarMission != MISSION_RAMCAR_FARAWAY &&
				pVehicle->AutoPilot.m_nCarMission != MISSION_BLOCKCAR_FARAWAY &&
				(CGeneral::GetRandomNumber() & 0x600) == 0) {
				if (CGeneral::GetRandomNumberInRange(0, 2) == 0)
					pVehicle->AutoPilot.m_nNextLane++;
				else
					pVehicle->AutoPilot.m_nNextLane--;
			}
		}
		int32 lane = pVehicle->AutoPilot.m_nNextLane;
		int32 lastLane = lanesOnNextNode - 1;
		lane = lane < lastLane ? lane : lastLane;
		pVehicle->AutoPilot.m_nNextLane = Max(lane, 0);
	}
	if (pVehicle->AutoPilot.m_bStayInFastLane)
		pVehicle->AutoPilot.m_nNextLane = 0;
	float currentLaneOffset = (pVehicle->AutoPilot.m_nCurrentLane +
								  PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).OneWayLaneOffset()) *
		LANE_WIDTH;
	float nextLaneOffset =
		(pVehicle->AutoPilot.m_nNextLane + PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).OneWayLaneOffset()) *
		LANE_WIDTH;
	CVector positionOnCurrentLinkIncludingLane(
		PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetX() + currentPathLinkForwardY * currentLaneOffset,
		PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetY() - currentPathLinkForwardX * currentLaneOffset,
		0.0f);
	CVector positionOnNextLinkIncludingLane(
		PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).GetX() + nextPathLinkForwardY * nextLaneOffset,
		PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).GetY() - nextPathLinkForwardX * nextLaneOffset, 0.0f);
	float currentDir = pVehicle->AutoPilot.m_nCurrentDirection / 100.0f;
	float nextDir = pVehicle->AutoPilot.m_nNextDirection / 100.0f;
	int32 timeToSpend = 1000.0f / pVehicle->AutoPilot.m_fMaxTrafficSpeed *
		CCurves::CalcSpeedScaleFactor(&positionOnCurrentLinkIncludingLane, &positionOnNextLinkIncludingLane,
			PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirX * currentDir,
			PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirY * currentDir,
			PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirX * nextDir,
			PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirY * nextDir);
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = Max(timeToSpend, 10);
}

bool
CCarCtrl::PickNextNodeToFollowPath(CVehicle *pVehicle)
{
	if (pVehicle->m_nRouteSeed != 0) {
		CGeneral::SetRandomSeed(pVehicle->m_nRouteSeed);
		pVehicle->m_nRouteSeed++;
	}
	int32 curNode = pVehicle->AutoPilot.m_nNextRouteNode;
	if (pVehicle->AutoPilot.m_nPathFindNodesCount == 0) {
		gpThePaths->DoPathSearch(0, pVehicle->GetPosition(), curNode, pVehicle->AutoPilot.m_vecDestinationCoors,
			pVehicle->AutoPilot.m_aPathFindNodesInfo, &pVehicle->AutoPilot.m_nPathFindNodesCount,
			NUM_PATH_NODES_IN_AUTOPILOT, pVehicle, 0, 100.0f, -1);
		if (pVehicle->AutoPilot.m_nPathFindNodesCount < 2)
			return true;
		pVehicle->AutoPilot.RemoveOnePathNode();
	}
	pVehicle->AutoPilot.m_nPrevRouteNode = pVehicle->AutoPilot.m_nCurrentRouteNode;
	pVehicle->AutoPilot.m_nCurrentRouteNode = pVehicle->AutoPilot.m_nNextRouteNode;
	pVehicle->AutoPilot.m_nNextRouteNode = pVehicle->AutoPilot.m_aPathFindNodesInfo[0] - gpThePaths->m_pathNodes;
	pVehicle->AutoPilot.RemoveOnePathNode();
	pVehicle->AutoPilot.m_nTimeEnteredCurve += pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve;
	pVehicle->AutoPilot.m_nPreviousPathNodeInfo = pVehicle->AutoPilot.m_nCurrentPathNodeInfo;
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = pVehicle->AutoPilot.m_nNextPathNodeInfo;
	pVehicle->AutoPilot.m_nPreviousDirection = pVehicle->AutoPilot.m_nCurrentDirection;
	pVehicle->AutoPilot.m_nCurrentDirection = pVehicle->AutoPilot.m_nNextDirection;
	pVehicle->AutoPilot.m_nCurrentLane = pVehicle->AutoPilot.m_nNextLane;
	int16 nextLink;
	for (nextLink = 0;
		gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode].firstLink +
			nextLink) != pVehicle->AutoPilot.m_nNextRouteNode;
		nextLink++)
		;
	pVehicle->AutoPilot.m_nNextPathNodeInfo =
		gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode].firstLink +
			nextLink];
	int8 lanesOnNextNode;
	if (curNode < pVehicle->AutoPilot.m_nNextRouteNode) {
		pVehicle->AutoPilot.m_nNextDirection = -1;
		lanesOnNextNode = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).numLeftLanes;
	} else {
		pVehicle->AutoPilot.m_nNextDirection = 1;
		lanesOnNextNode = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).numRightLanes;
	}
	float currentDirection = pVehicle->AutoPilot.m_nCurrentDirection / 100.0f;
	float nextDirection = pVehicle->AutoPilot.m_nNextDirection / 100.0f;
	float currentPathLinkForwardX = PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirX * currentDirection;
	float currentPathLinkForwardY = PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirY * currentDirection;
	float nextPathLinkForwardX = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirX * nextDirection;
	float nextPathLinkForwardY = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirY * nextDirection;
	if (lanesOnNextNode < 0)
		pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane;
	else {
		float dx = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).GetX() -
			PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetX();
		float dy = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).GetY() -
			PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetY();
		if (dx * dx + dy * dy > 7.0f * 7.0f && (CGeneral::GetRandomNumber() & 0x600) == 0) {
			if (CGeneral::GetRandomNumberInRange(0, 2) == 0)
				pVehicle->AutoPilot.m_nNextLane++;
			else
				pVehicle->AutoPilot.m_nNextLane--;
		}
		int32 lane = pVehicle->AutoPilot.m_nNextLane;
		int32 lastLane = lanesOnNextNode - 1;
		lane = lane < lastLane ? lane : lastLane;
		pVehicle->AutoPilot.m_nNextLane = Max(lane, 0);
	}
	if (pVehicle->AutoPilot.m_bStayInFastLane)
		pVehicle->AutoPilot.m_nNextLane = 0;
	float currentLaneOffset = (pVehicle->AutoPilot.m_nCurrentLane +
								  PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).OneWayLaneOffset()) *
		LANE_WIDTH;
	float nextLaneOffset =
		(pVehicle->AutoPilot.m_nNextLane + PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).OneWayLaneOffset()) *
		LANE_WIDTH;
	CVector positionOnCurrentLinkIncludingLane(
		PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetX() + currentPathLinkForwardY * currentLaneOffset,
		PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetY() - currentPathLinkForwardX * currentLaneOffset,
		0.0f);
	CVector positionOnNextLinkIncludingLane(
		PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).GetX() + nextPathLinkForwardY * nextLaneOffset,
		PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).GetY() - nextPathLinkForwardX * nextLaneOffset, 0.0f);
	float currentDir = pVehicle->AutoPilot.m_nCurrentDirection / 100.0f;
	float nextDir = pVehicle->AutoPilot.m_nNextDirection / 100.0f;
	int32 timeToSpend = 1000.0f / pVehicle->AutoPilot.m_fMaxTrafficSpeed *
		CCurves::CalcSpeedScaleFactor(&positionOnCurrentLinkIncludingLane, &positionOnNextLinkIncludingLane,
			PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirX * currentDir,
			PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirY * currentDir,
			PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirX * nextDir,
			PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirY * nextDir);
	pVehicle->AutoPilot.m_nTimeToSpendOnCurrentCurve = Max(timeToSpend, 10);
	return false;
}

void
CCarCtrl::Init()
{
	NumRandomCars = 0;
	NumLawEnforcerCars = 0;
	NumMissionCars = 0;
	NumParkedCars = 0;
	NumPermanentVehicles = 0;
	NumAmbulancesOnDuty = 0;
	NumFiretrucksOnDuty = 0;
	LastTimeAmbulanceCreated = 0;
	LastTimeFireTruckCreated = 0;
	bCarsGeneratedAroundCamera = false;
	CountDownToCarsAtStart = 2;
	CarDensityMultiplier = 1.0f;
	int32 i, j;
	for (i = 0; i < MAX_CARS_TO_KEEP; i++)
		apCarsToKeep[i] = 0;
	for (i = 0; i < NUM_CLASSES; i++) {
		for (j = 0; j < MAX_CAR_MODELS_IN_ARRAY; j++)
			LoadedCarsArray[i][j] = -1;
		NumRequestsOfCarRating[i] = 0;
	}
}

void
CCarCtrl::ReInit()
{
	NumRandomCars = 0;
	NumLawEnforcerCars = 0;
	NumMissionCars = 0;
	NumParkedCars = 0;
	NumPermanentVehicles = 0;
	NumAmbulancesOnDuty = 0;
	NumFiretrucksOnDuty = 0;
	CountDownToCarsAtStart = 2;
	CarDensityMultiplier = 1.0f;
	for (int32 i = 0; i < MAX_CARS_TO_KEEP; i++)
		apCarsToKeep[i] = 0;
	for (int32 i = 0; i < NUM_CLASSES; i++)
		NumRequestsOfCarRating[i] = 0;
}

void
CCarCtrl::DragCarToPoint(CVehicle *pVehicle, CVector *pPoint)
{
	CVector posTarget, midPos, forward, pos;
	CColPoint point;
	CVector testPoint, up;
	CEntity *pRoadObject;
	forward = pVehicle->GetForward();
	float behindX = pVehicle->GetPosition().x - 1.5f * forward.x;
	float behindY = pVehicle->GetPosition().y - 1.5f * forward.y;
	posTarget.x = pPoint->x;
	posTarget.y = pPoint->y;
	float dx = posTarget.x - behindX;
	float dy = posTarget.y - behindY;
	float scale = RecipSqrt(3.0f, dx * dx + dy * dy);
	midPos.x = posTarget.x + (behindX - posTarget.x) * scale;
	midPos.y = posTarget.y + (behindY - posTarget.y) * scale;
	posTarget.z = pVehicle->GetPosition().z - 3.0f;
	testPoint = posTarget;
	testPoint.z = pVehicle->GetPosition().z + 3.0f;
	if (!CCollision::IsStoredPolyStillValidVerticalLine(testPoint, posTarget.z, point, &pVehicle->m_aCollPolys[0])) {
		posTarget.z = pVehicle->GetPosition().z - 2.0f;
		testPoint.z = pVehicle->GetPosition().z + 1.5f;
		if (CWorld::ProcessVerticalLine(testPoint, posTarget.z, point, pRoadObject, true, false, false, false, false,
				false, &pVehicle->m_aCollPolys[0])) {
			pVehicle->m_pCurGroundEntity = pRoadObject;
			posTarget.z = point.GetPoint().z;
			if (ThisRoadObjectCouldMove(pRoadObject->GetModelIndex()))
				pVehicle->m_aCollPolys[0].valid = false;
		} else {
			testPoint.z = pVehicle->GetPosition().z + 3.0f;
			posTarget.z = pVehicle->GetPosition().z - 3.0f;
			if (CWorld::ProcessVerticalLine(testPoint, posTarget.z, point, pRoadObject, true, false, false, false,
					false, false, &pVehicle->m_aCollPolys[0])) {
				pVehicle->m_pCurGroundEntity = pRoadObject;
				posTarget.z = point.GetPoint().z;
				if (ThisRoadObjectCouldMove(pRoadObject->GetModelIndex()))
					pVehicle->m_aCollPolys[0].valid = false;
			} else
				posTarget.z = pVehicle->m_fMapObjectHeightAhead;
		}
	} else
		posTarget.z = point.GetPoint().z;
	pVehicle->m_fMapObjectHeightAhead = posTarget.z;
	midPos.z = pVehicle->GetPosition().z - 3.0f;
	testPoint = midPos;
	testPoint.z = pVehicle->GetPosition().z + 3.0f;
	if (!CCollision::IsStoredPolyStillValidVerticalLine(testPoint, midPos.z, point, &pVehicle->m_aCollPolys[1])) {
		midPos.z = pVehicle->GetPosition().z - 2.0f;
		testPoint.z = pVehicle->GetPosition().z + 1.5f;
		if (CWorld::ProcessVerticalLine(testPoint, midPos.z, point, pRoadObject, true, false, false, false, false,
				false, &pVehicle->m_aCollPolys[1])) {
			midPos.z = point.GetPoint().z;
			pVehicle->m_pCurGroundEntity = pRoadObject;
			if (ThisRoadObjectCouldMove(pRoadObject->GetModelIndex()))
				pVehicle->m_aCollPolys[1].valid = false;
		} else {
			midPos.z = pVehicle->GetPosition().z - 3.0f;
			testPoint.z = pVehicle->GetPosition().z + 3.0f;
			if (CWorld::ProcessVerticalLine(testPoint, midPos.z, point, pRoadObject, true, false, false, false, false,
					false, &pVehicle->m_aCollPolys[1])) {
				midPos.z = point.GetPoint().z;
				pVehicle->m_pCurGroundEntity = pRoadObject;
				if (ThisRoadObjectCouldMove(pRoadObject->GetModelIndex()))
					pVehicle->m_aCollPolys[1].valid = false;
			} else
				midPos.z = pVehicle->m_fMapObjectHeightBehind;
		}
	} else
		midPos.z = point.GetPoint().z;
	pVehicle->m_fMapObjectHeightBehind = midPos.z;
	float angleZ = Atan((posTarget.z - midPos.z) / 3.0f);
	float cosZ = Cos(angleZ);
	float sinZ = Sin(angleZ);
	pVehicle->rx = (posTarget.y - midPos.y) / 3.0f;
	pVehicle->ry = -(posTarget.x - midPos.x) / 3.0f;
	pVehicle->rz = 0.0f;
	pVehicle->fx = -cosZ * pVehicle->ry;
	pVehicle->fy = cosZ * pVehicle->rx;
	pVehicle->fz = sinZ;
	up = CrossProduct(pVehicle->GetRight(), pVehicle->GetForward());
	pVehicle->ux = up.x;
	pVehicle->uy = up.y;
	pVehicle->uz = up.z;
	pos = (posTarget + midPos) / 2.0f;
	pos.z += pVehicle->GetHeightAboveRoad();
	pVehicle->SetPosition(pos);
}

float
CCarCtrl::FindSpeedMultiplier(float angleChange, float minAngle, float maxAngle, float coef)
{
	angleChange = CGeneral::LimitRadianAngle(angleChange);
	float n = Max(0.0f, Abs(angleChange) - minAngle);
	float d = maxAngle - minAngle;
	float mult = 1.0f - n / d * (1.0f - coef);
	if (n > d)
		mult = coef;
	return mult;
}

void
CCarCtrl::SteerAICarWithPhysics(CVehicle *pVehicle)
{
	float swerve = 0.0f;
	float accel = 0.0f;
	float brake = 0.0f;
	bool handbrake;
	switch (pVehicle->AutoPilot.m_nTempAction) {
	case TEMPACT_WAIT:
		handbrake = false;
		accel = 0.0f;
		swerve = 0.0f;
		brake = 0.2f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction) {
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
			pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
			pVehicle->AutoPilot.m_nTimeToStartMission = CTimer::GetTimeInMilliseconds();
		}
		break;
	case TEMPACT_REVERSE:
		SteerAICarWithPhysics_OnlyMission(pVehicle, &swerve, &accel, &brake, &handbrake);
		handbrake = false;
		swerve = -swerve;
		if (DotProduct(pVehicle->GetMoveSpeed(), pVehicle->GetForward()) > 0.04f) {
			accel = 0.0f;
			brake = 0.5f;
		} else {
			accel = -0.5f;
			brake = 0.0f;
		}
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction) {
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
			if (pVehicle->VehicleCreatedBy == MISSION_VEHICLE &&
				pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_STOP_FOR_CARS)
				pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		}
		break;
	case TEMPACT_HANDBRAKETURNLEFT:
		handbrake = true;
		swerve = 1.0f;
		accel = 0.0f;
		brake = 0.0f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_HANDBRAKETURNRIGHT:
		handbrake = true;
		swerve = -1.0f;
		accel = 0.0f;
		brake = 0.0f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_HANDBRAKESTRAIGHT:
		handbrake = true;
		swerve = 0.0f;
		accel = 0.0f;
		brake = 0.0f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_TURNLEFT:
		handbrake = false;
		swerve = 1.0f;
		accel = 1.0f;
		brake = 0.0f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_TURNRIGHT:
		handbrake = false;
		swerve = -1.0f;
		accel = 1.0f;
		brake = 0.0f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_GOFORWARD:
		handbrake = false;
		swerve = 0.0f;
		accel = 0.5f;
		brake = 0.0f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	case TEMPACT_SWERVELEFT:
	case TEMPACT_SWERVERIGHT:
		handbrake = false;
		swerve = -0.15f;
		if (pVehicle->AutoPilot.m_nTempAction == TEMPACT_SWERVERIGHT)
			swerve = 0.15f;
		accel = 0.0f;
		brake = 0.001f;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction - 1000)
			swerve = -swerve;
		if (CTimer::GetTimeInMilliseconds() > pVehicle->AutoPilot.m_nTimeTempAction)
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		break;
	default: SteerAICarWithPhysics_OnlyMission(pVehicle, &swerve, &accel, &brake, &handbrake); break;
	}
	pVehicle->m_fSteerAngle = swerve;
	pVehicle->bIsHandbrakeOn = handbrake;
	pVehicle->m_fGasPedal = accel;
	pVehicle->m_fBrakePedal = brake;
}

void
CCarCtrl::SteerAICarWithPhysics_OnlyMission(
	CVehicle *pVehicle, float *pSwerve, float *pAccel, float *pBrake, bool *pHandbrake)
{
	switch (pVehicle->AutoPilot.m_nCarMission) {
	case MISSION_RAMPLAYER_CLOSE: {
		CVector targetPos = FindPlayerCoors();
		if (FindPlayerVehicle()) {
			if (pVehicle->m_randomSeed & 1 &&
				DotProduct(FindPlayerVehicle()->GetForward(), pVehicle->GetForward()) > 0.5f) {
				float targetWidth = FindPlayerVehicle()->GetColModel()->boundingBox.max.x;
				float ownWidth = pVehicle->GetColModel()->boundingBox.max.x;
				if (pVehicle->m_randomSeed & 2) {
					targetPos.x += FindPlayerVehicle()->GetRight().x * (targetWidth + ownWidth - 0.2f);
					targetPos.y += FindPlayerVehicle()->GetRight().y * (targetWidth + ownWidth - 0.2f);
				} else {
					targetPos.x -= FindPlayerVehicle()->GetRight().x * (targetWidth + ownWidth - 0.2f);
					targetPos.y -= FindPlayerVehicle()->GetRight().y * (targetWidth + ownWidth - 0.2f);
				}
				CVector speedDiff = FindPlayerVehicle()->GetMoveSpeed() - pVehicle->GetMoveSpeed();
				float dx = pVehicle->GetPosition().x - targetPos.x;
				float dy = pVehicle->GetPosition().y - targetPos.y;
				if (Sqrt(dx * dx + dy * dy) < 12.0f * speedDiff.Magnitude() + 2.0f &&
					pVehicle->AutoPilot.m_nTempAction == TEMPACT_NONE) {
					if (pVehicle->m_randomSeed & 2)
						pVehicle->AutoPilot.m_nTempAction = TEMPACT_TURNLEFT;
					else
						pVehicle->AutoPilot.m_nTempAction = TEMPACT_TURNRIGHT;
					pVehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 250;
				}
			} else {
				targetPos.x += FindPlayerVehicle()->GetRight().x * 0.00625f * ((pVehicle->m_randomSeed & 0xFF) - 128);
				targetPos.y += FindPlayerVehicle()->GetRight().y * 0.00625f * ((pVehicle->m_randomSeed & 0xFF) - 128);
			}
		}
		SteerAICarWithPhysicsHeadingForTarget(
			pVehicle, FindPlayerVehicle(), targetPos.x, targetPos.y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	}
	case MISSION_RAMCAR_CLOSE:
		if (pVehicle->AutoPilot.m_pTargetCar)
			SteerAICarWithPhysicsHeadingForTarget(pVehicle, pVehicle->AutoPilot.m_pTargetCar,
				pVehicle->AutoPilot.m_pTargetCar->GetPosition().x, pVehicle->AutoPilot.m_pTargetCar->GetPosition().y,
				pSwerve, pAccel, pBrake, pHandbrake);
		else
			DebugPrintf("NO TARGET VEHICLE FOR MISSION_RAMCAR_CLOSE\n");
		return;
	case MISSION_BLOCKPLAYER_CLOSE:
		SteerAICarWithPhysicsTryingToBlockTarget(pVehicle, FindPlayerCoors().x, FindPlayerCoors().y,
			FindPlayerSpeed().x, FindPlayerSpeed().y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKCAR_CLOSE:
		if (pVehicle->AutoPilot.m_pTargetCar)
			SteerAICarWithPhysicsTryingToBlockTarget(pVehicle, pVehicle->AutoPilot.m_pTargetCar->GetPosition().x,
				pVehicle->AutoPilot.m_pTargetCar->GetPosition().y, pVehicle->AutoPilot.m_pTargetCar->GetMoveSpeed().x,
				pVehicle->AutoPilot.m_pTargetCar->GetMoveSpeed().y, pSwerve, pAccel, pBrake, pHandbrake);
		else
			DebugPrintf("NO TARGET VEHICLE FOR MISSION_BLOCKCAR_CLOSE\n");
		return;
	case MISSION_BLOCKPLAYER_HANDBRAKESTOP:
		SteerAICarWithPhysicsTryingToBlockTarget_Stop(pVehicle, FindPlayerCoors().x, FindPlayerCoors().y,
			FindPlayerSpeed().x, FindPlayerSpeed().y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKCAR_HANDBRAKESTOP:
		if (pVehicle->AutoPilot.m_pTargetCar)
			SteerAICarWithPhysicsTryingToBlockTarget_Stop(pVehicle, pVehicle->AutoPilot.m_pTargetCar->GetPosition().x,
				pVehicle->AutoPilot.m_pTargetCar->GetPosition().y, pVehicle->AutoPilot.m_pTargetCar->GetMoveSpeed().x,
				pVehicle->AutoPilot.m_pTargetCar->GetMoveSpeed().y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_GOTOCOORDS_STRAIGHT:
	case MISSION_GOTO_COORDS_STRAIGHT_ACCURATE:
		SteerAICarWithPhysicsHeadingForTarget(pVehicle, 0, pVehicle->AutoPilot.m_vecDestinationCoors.x,
			pVehicle->AutoPilot.m_vecDestinationCoors.y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_NONE:
		*pSwerve = 0.0f;
		*pAccel = 0.0f;
		*pHandbrake = true;
		*pBrake = 0.5f;
		return;
	case MISSION_EMERGENCYVEHICLE_STOP:
	case MISSION_STOP_FOREVER:
		*pSwerve = 0.0f;
		*pAccel = 0.0f;
		*pHandbrake = true;
		*pBrake = 0.5f;
		return;
	case MISSION_CRUISE:
		if (CTrafficLights::ShouldCarStopForBridge(pVehicle)) {
			*pAccel = 0.0f;
			*pHandbrake = true;
			*pBrake = 1.0f;
			return;
		}
		if (pVehicle->AutoPilot.m_bIgnorePathfinding) {
			*pSwerve = 0.0f;
			*pAccel = 1.0f;
			*pHandbrake = false;
			*pBrake = 0.0f;
		} else
			SteerAICarWithPhysicsFollowPath(pVehicle, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_RAMPLAYER_FARAWAY:
	case MISSION_BLOCKPLAYER_FARAWAY:
	case MISSION_GOTOCOORDS:
	case MISSION_GOTOCOORDS_ACCURATE:
	case MISSION_RAMCAR_FARAWAY:
	case MISSION_BLOCKCAR_FARAWAY:
		if (pVehicle->AutoPilot.m_bIgnorePathfinding) {
			*pSwerve = 0.0f;
			*pAccel = 1.0f;
			*pHandbrake = false;
			*pBrake = 0.0f;
		} else
			SteerAICarWithPhysicsFollowPath(pVehicle, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_HELI_FLYTOCOORS: SteerAIHeliTowardsTargetCoors((CAutomobile *)pVehicle); return;
	case MISSION_PLANE_FLYTOCOORS: SteerAIPlaneTowardsTargetCoors((CAutomobile *)pVehicle); return;
	case MISSION_GOTOCOORDS_ASTHECROWSWIMS:
		SteerAIBoatWithPhysicsHeadingForTarget(pVehicle, pVehicle->AutoPilot.m_vecDestinationCoors.x,
			pVehicle->AutoPilot.m_vecDestinationCoors.y, pSwerve, pAccel, pBrake);
		*pHandbrake = false;
		return;
	case MISSION_ATTACKPLAYER:
		SteerAIBoatWithPhysicsAttackingPlayer(pVehicle, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_1:
		SteerAICarWithPhysicsHeadingForTarget(pVehicle, 0, pVehicle->AutoPilot.m_vecDestinationCoors.x,
			pVehicle->AutoPilot.m_vecDestinationCoors.y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_SLOWLY_DRIVE_TOWARDS_PLAYER_2:
		SteerAICarWithPhysicsHeadingForTarget(
			pVehicle, 0, FindPlayerCoors().x, FindPlayerCoors().y, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	case MISSION_BLOCKPLAYER_FORWARDANDBACK:
		SteerAICarBlockingPlayerForwardAndBack(pVehicle, pSwerve, pAccel, pBrake, pHandbrake);
		return;
	}
}

float
CCarCtrl::FindMaxSteerAngle(CVehicle *pVehicle)
{
	float maxAngle = 0.7f;
	if (pVehicle->GetModelIndex() != MI_ENFORCER)
		maxAngle = 0.5f;
	return maxAngle;
}

void
CCarCtrl::SteerAICarWithPhysicsFollowPath(
	CVehicle *pVehicle, float *pSwerve, float *pAccel, float *pBrake, bool *pHandbrake)
{
	float forwardX = pVehicle->GetForward().x;
	float forwardY = pVehicle->GetForward().y;
	float length = Sqrt(forwardX * forwardX + forwardY * forwardY);
	if (length != 0.0f) {
		forwardX /= length;
		forwardY /= length;
	} else
		forwardX = 1.0f;
	float currentDirection = pVehicle->AutoPilot.m_nCurrentDirection / 100.0f;
	float nextDirection = pVehicle->AutoPilot.m_nNextDirection / 100.0f;
	float currentPathLinkForwardX = PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirX * currentDirection;
	float currentPathLinkForwardY = PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirY * currentDirection;
	float nextPathLinkForwardX = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirX * nextDirection;
	float nextPathLinkForwardY = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirY * nextDirection;
	float currentLaneOffset = (pVehicle->AutoPilot.m_nCurrentLane +
								  PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).OneWayLaneOffset()) *
		LANE_WIDTH;
	float nextLaneOffset =
		(pVehicle->AutoPilot.m_nNextLane + PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).OneWayLaneOffset()) *
		LANE_WIDTH;
	float currentX =
		PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetX() + currentPathLinkForwardY * currentLaneOffset;
	float currentY =
		PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetY() - currentPathLinkForwardX * currentLaneOffset;
	float nextX = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).GetX() + nextPathLinkForwardY * nextLaneOffset;
	float nextY = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).GetY() - nextPathLinkForwardX * nextLaneOffset;
	float distX = pVehicle->GetPosition().x - currentX;
	float distY = pVehicle->GetPosition().y - currentY;
	float distanceToNextNode = Sqrt(distX * distX + distY * distY);
	float betweenX = nextX - currentX;
	float betweenY = nextY - currentY;
	float distanceBetweenNodes = Sqrt(betweenX * betweenX + betweenY * betweenY);
	float dp = betweenX * distX + betweenY * distY;
	if (distanceToNextNode < 5.0f || (dp > 0.0f && distanceToNextNode < 8.0f) ||
		dp / (distanceToNextNode * distanceBetweenNodes) > 0.7f ||
		pVehicle->AutoPilot.m_nNextPathNodeInfo == pVehicle->AutoPilot.m_nCurrentPathNodeInfo) {
		if (PickNextNodeAccordingStrategy(pVehicle)) {
			switch (pVehicle->AutoPilot.m_nCarMission) {
			case MISSION_GOTOCOORDS:
				pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
				SteerAICarWithPhysicsHeadingForTarget(pVehicle, 0, pVehicle->AutoPilot.m_vecDestinationCoors.x,
					pVehicle->AutoPilot.m_vecDestinationCoors.y, pSwerve, pAccel, pBrake, pHandbrake);
				return;
			case MISSION_GOTOCOORDS_ACCURATE:
				pVehicle->AutoPilot.m_nCarMission = MISSION_GOTO_COORDS_STRAIGHT_ACCURATE;
				SteerAICarWithPhysicsHeadingForTarget(pVehicle, 0, pVehicle->AutoPilot.m_vecDestinationCoors.x,
					pVehicle->AutoPilot.m_vecDestinationCoors.y, pSwerve, pAccel, pBrake, pHandbrake);
				return;
			}
		}
		currentLaneOffset = (pVehicle->AutoPilot.m_nCurrentLane +
								PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).OneWayLaneOffset()) *
			LANE_WIDTH;
		distX = PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetX() +
			currentPathLinkForwardY * currentLaneOffset - pVehicle->GetPosition().x;
		distY = PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetY() -
			currentPathLinkForwardX * currentLaneOffset - pVehicle->GetPosition().y;
		distanceToNextNode = Sqrt(distX * distX + distY * distY);
		float currentDir = pVehicle->AutoPilot.m_nCurrentDirection / 100.0f;
		float nextDir = pVehicle->AutoPilot.m_nNextDirection / 100.0f;
		currentPathLinkForwardX = PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirX * currentDir;
		currentPathLinkForwardY = PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).dirY * currentDir;
		nextPathLinkForwardX = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirX * nextDir;
		nextPathLinkForwardY = PATH_LINK(pVehicle->AutoPilot.m_nNextPathNodeInfo).dirY * nextDir;
	}
	CVector projectedPosition, positionOnNextLink; // the second one is not used
	CVector positionOnCurrentLink(
		PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetX() + currentPathLinkForwardY * currentLaneOffset,
		PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetY() - currentPathLinkForwardX * currentLaneOffset,
		0.0f);
	projectedPosition = positionOnCurrentLink;
	projectedPosition.x -= currentPathLinkForwardX * distanceToNextNode * 0.4f;
	projectedPosition.y -= currentPathLinkForwardY * distanceToNextNode * 0.4f;
	if (distanceToNextNode > 40.0f) {
		float x =
			PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetX() + currentPathLinkForwardY * currentLaneOffset;
		float y =
			PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetY() - currentPathLinkForwardX * currentLaneOffset;
		positionOnCurrentLink.x = x;
		positionOnCurrentLink.y = y;
		projectedPosition = positionOnCurrentLink;
	}
	float angleCurrentLink = CGeneral::GetATanOfXY(
		projectedPosition.x - pVehicle->GetPosition().x, projectedPosition.y - pVehicle->GetPosition().y);
	float angleForward = CGeneral::GetATanOfXY(forwardX, forwardY);
	if (pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS)
		angleCurrentLink = FindAngleToWeaveThroughTraffic(pVehicle, 0, angleCurrentLink, angleForward);
	float steerAngle = CGeneral::LimitRadianAngle(angleCurrentLink - angleForward);
	float maxAngle = FindMaxSteerAngle(pVehicle);
	if (steerAngle < -maxAngle)
		steerAngle = -maxAngle;
	if (steerAngle > maxAngle)
		steerAngle = maxAngle;
	if (pVehicle->GetMoveSpeed().Magnitude() > 0.45f) {
		if (steerAngle < -0.2f)
			steerAngle = -0.2f;
		if (steerAngle > 0.2f)
			steerAngle = 0.2f;
	}
	float currentForwardSpeed = DotProduct(pVehicle->GetMoveSpeed(), pVehicle->GetForward());
	currentForwardSpeed *= 60.0f;
	float speedStyleMultiplier;
	switch (pVehicle->AutoPilot.m_nDrivingStyle) {
	case DRIVINGSTYLE_STOP_FOR_CARS:
	case DRIVINGSTYLE_SLOW_DOWN_FOR_CARS:
	case DRIVINGSTYLE_STOP_FOR_CARS_IGNORE_LIGHTS:
		if (pVehicle->AutoPilot.m_nCruiseSpeed != 0)
			speedStyleMultiplier = FindMaximumSpeedForThisCarInTraffic(pVehicle) / pVehicle->AutoPilot.m_nCruiseSpeed;
		else
			speedStyleMultiplier = FindMaximumSpeedForThisCarInTraffic(pVehicle);
		break;
	default: speedStyleMultiplier = 1.0f; break;
	}
	switch (pVehicle->AutoPilot.m_nDrivingStyle) {
	case DRIVINGSTYLE_STOP_FOR_CARS:
	case DRIVINGSTYLE_SLOW_DOWN_FOR_CARS:
		if (CTrafficLights::ShouldCarStopForLight(pVehicle, false)) {
			CCarAI::CarHasReasonToStop(pVehicle);
			speedStyleMultiplier = 0.0f;
		}
		break;
	}
	if (CTrafficLights::ShouldCarStopForBridge(pVehicle)) {
		CCarAI::CarHasReasonToStop(pVehicle);
		speedStyleMultiplier = 0.0f;
	}
	currentLaneOffset = (pVehicle->AutoPilot.m_nCurrentLane +
							PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).OneWayLaneOffset()) *
		LANE_WIDTH;
	float trajectoryX = PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetX() +
		currentPathLinkForwardY * currentLaneOffset - pVehicle->GetPosition().x;
	float trajectoryY = PATH_LINK(pVehicle->AutoPilot.m_nCurrentPathNodeInfo).GetY() -
		currentPathLinkForwardX * currentLaneOffset - pVehicle->GetPosition().y;
	float speedAngleMultiplier =
		FindSpeedMultiplier(CGeneral::GetATanOfXY(trajectoryX, trajectoryY) - angleForward, 0.4f, 1.2f, 0.4f);
	float angleCurrent = CGeneral::GetATanOfXY(currentPathLinkForwardX, currentPathLinkForwardY);
	float speedNodesMultiplier = FindSpeedMultiplier(
		angleCurrent - CGeneral::GetATanOfXY(nextPathLinkForwardX, nextPathLinkForwardY), 0.1f, 1.2f, 0.4f);
	if (distanceToNextNode > 40.0f || pVehicle->AutoPilot.m_nCruiseSpeed < 12)
		speedNodesMultiplier = 1.0f;
	else
		speedNodesMultiplier = 1.0f - (1.0f - speedNodesMultiplier) * (1.0f - distanceToNextNode / 40.0f);
	speedAngleMultiplier = Min(Min(speedAngleMultiplier, speedNodesMultiplier), speedStyleMultiplier);
	float speed = pVehicle->AutoPilot.m_nCruiseSpeed * speedAngleMultiplier;
	float speedDifference = speed - currentForwardSpeed;
	*pBrake = 0.0f;
	if (speed < 0.05f && speedDifference < 0.03f) {
		*pBrake = 1.0f;
		*pAccel = 0.0f;
	} else if (speedDifference > 0.0f) {
		if (currentForwardSpeed < 2.0f)
			*pAccel = MinF(speedDifference * 0.25f, 1.0f);
		else
			*pAccel = MinF(speedDifference * 0.125f, 1.0f);
	} else {
		*pAccel = 0.0f;
		*pBrake = MinF(-speedDifference * 0.05f, 0.5f);
	}
	*pSwerve = steerAngle;
	*pHandbrake = false;
}

void
CCarCtrl::SteerAICarWithPhysicsHeadingForTarget(CVehicle *pVehicle, CPhysical *pTarget, float targetX, float targetY,
	float *pSwerve, float *pAccel, float *pBrake, bool *pHandbrake)
{
	*pHandbrake = false;
	float forwardX = pVehicle->GetForward().x;
	float forwardY = pVehicle->GetForward().y;
	float length = Sqrt(forwardX * forwardX + forwardY * forwardY);
	if (length != 0.0f) {
		forwardX /= length;
		forwardY /= length;
	} else
		forwardX = 1.0f;
	float angleToTarget =
		CGeneral::GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y);
	float angleForward = CGeneral::GetATanOfXY(forwardX, forwardY);
	if (pVehicle->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS)
		angleToTarget = FindAngleToWeaveThroughTraffic(pVehicle, pTarget, angleToTarget, angleForward);
	float steerAngle = CGeneral::LimitRadianAngle(angleToTarget - angleForward);
	if (pVehicle->GetMoveSpeed().Magnitude() > 0.3f && Abs(steerAngle) > 0.7f)
		*pHandbrake = true;
	float maxAngle = FindMaxSteerAngle(pVehicle);
	if (steerAngle < -maxAngle)
		steerAngle = -maxAngle;
	if (steerAngle > maxAngle)
		steerAngle = maxAngle;
	float speedMultiplier = FindSpeedMultiplier(
		CGeneral::GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y) - angleForward,
		0.4f, 1.2f, 0.4f);
	CVector speed = pVehicle->GetMoveSpeed();
	float currentSpeed = speed.Magnitude() * 60.0f;
	float speedDiff = pVehicle->AutoPilot.m_nCruiseSpeed * speedMultiplier - currentSpeed;
	*pBrake = 0.0f;
	if (speedDiff > 0.0f) {
		if (currentSpeed < 25.0f)
			*pAccel = MinF(speedDiff * 0.1f, 1.0f);
		else
			*pAccel = 1.0f;
	} else {
		*pAccel = 0.0f;
		*pBrake = MinF(-speedDiff * 0.05f, 0.5f);
	}
	*pSwerve = steerAngle;
}

void
CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget(CVehicle *pVehicle, float targetX, float targetY, float targetSpeedX,
	float targetSpeedY, float *pSwerve, float *pAccel, float *pBrake, bool *pHandbrake)
{
	float trajectoryLen = Sqrt(targetSpeedX * targetSpeedX + targetSpeedY * targetSpeedY);
	if (trajectoryLen > 0.13f) {
		float scale = 0.13f / trajectoryLen;
		targetSpeedX *= scale;
		targetSpeedY *= scale;
	}
	float x = targetX + targetSpeedX * 60.0f;
	float y = targetY + targetSpeedY * 60.0f;
	pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	SteerAICarWithPhysicsHeadingForTarget(pVehicle, 0, x, y, pSwerve, pAccel, pBrake, pHandbrake);
	x -= pVehicle->GetPosition().x;
	y -= pVehicle->GetPosition().y;
	if (x * x + y * y < 5.0f * 5.0f) {
		if (pVehicle->AutoPilot.m_nCarMission == MISSION_BLOCKCAR_CLOSE)
			pVehicle->AutoPilot.m_nCarMission = MISSION_BLOCKCAR_HANDBRAKESTOP;
		else
			pVehicle->AutoPilot.m_nCarMission = MISSION_BLOCKPLAYER_HANDBRAKESTOP;
	}
}

void
CCarCtrl::SteerAICarWithPhysicsTryingToBlockTarget_Stop(CVehicle *pVehicle, float targetX, float targetY,
	float targetSpeedX, float targetSpeedY, float *pSwerve, float *pAccel, float *pBrake, bool *pHandbrake)
{
	*pSwerve = 0.0f;
	*pAccel = 0.0f;
	*pBrake = 1.0f;
	*pHandbrake = true;
	float dx = pVehicle->GetPosition().x - targetX;
	float dy = pVehicle->GetPosition().y - targetY;
	float distanceSqr = dx * dx + dy * dy;
	if (distanceSqr > 10.0f * 10.0f) {
		if (pVehicle->AutoPilot.m_nCarMission == MISSION_BLOCKCAR_HANDBRAKESTOP)
			pVehicle->AutoPilot.m_nCarMission = MISSION_BLOCKCAR_CLOSE;
		else
			pVehicle->AutoPilot.m_nCarMission = MISSION_BLOCKPLAYER_CLOSE;
	} else if (pVehicle->AutoPilot.m_nCarMission == MISSION_BLOCKCAR_HANDBRAKESTOP) {
		if (pVehicle->GetMoveSpeed().x * pVehicle->GetMoveSpeed().x +
					pVehicle->GetMoveSpeed().y * pVehicle->GetMoveSpeed().y <
				0.01f * 0.01f &&
			targetSpeedX * targetSpeedX + targetSpeedY * targetSpeedY < 0.02f * 0.02f && pVehicle->bIsLawEnforcer) {
			CCarAI::TellOccupantsToLeaveCar(pVehicle);
			pVehicle->AutoPilot.m_nCruiseSpeed = 0;
			pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		}
	} else {
		if (FindPlayerVehicle() && FindPlayerVehicle()->GetMoveSpeed().Magnitude() < 0.05f)
			pVehicle->m_nTimeBlocked += CTimer::GetTimeStep() * Quotient(1000.0f, 60.0f);
		else
			pVehicle->m_nTimeBlocked = 0;
		if (FindPlayerVehicle() == 0 || FindPlayerVehicle()->IsUpsideDown() ||
			(FindPlayerVehicle()->GetMoveSpeed().Magnitude() < 0.05f && pVehicle->m_nTimeBlocked > 2500)) {
			if (pVehicle->bIsLawEnforcer && distanceSqr < 10.0f * 10.0f) {
				CCarAI::TellOccupantsToLeaveCar(pVehicle);
				pVehicle->AutoPilot.m_nCruiseSpeed = 0;
				pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
			}
		}
	}
}

void
CCarCtrl::SteerAICarBlockingPlayerForwardAndBack(
	CVehicle *pVehicle, float *pSwerve, float *pAccel, float *pBrake, bool *pHandbrake)
{
	*pSwerve = 0.0f;
	*pHandbrake = false;
	CVector right, player, forward;
	player = FindPlayerSpeed();
	player += FindPlayerEntity()->GetForward() * 0.1f;
	player.z = 0.0f;
	right = pVehicle->GetRight();
	right.z = 0.0f;
	right.Normalise();
	forward = pVehicle->GetForward();
	forward.z = 0.0f;
	forward.Normalise();
	float dpDiffAndRight = DotProduct(FindPlayerCoors() - pVehicle->GetPosition(), right);
	float dpPlayerAndRight = DotProduct(player, right);
	if (dpPlayerAndRight == 0.0f)
		dpPlayerAndRight = 0.01f;
	float time = -dpDiffAndRight / dpPlayerAndRight;
	if (time < 0.0f) {
		*pAccel = 0.0f;
		*pBrake = 0.0f;
		return;
	}
	float distance =
		DotProduct(FindPlayerCoors() - pVehicle->GetPosition(), forward) + time * DotProduct(player, forward);
	float dpSpeedAndForward = DotProduct(pVehicle->GetMoveSpeed(), forward);
	distance -= dpSpeedAndForward * time;
	if (distance > 0.0f) {
		*pAccel = MinF(distance * 0.1f, 1.0f);
		*pBrake = 0.0f;
	} else if (dpSpeedAndForward > 0.0f) {
		*pAccel = 0.0f;
		*pBrake = MinF(-distance * 0.1f, 1.0f);
		if (*pBrake > 0.95f)
			*pHandbrake = true;
	} else {
		*pAccel = MaxF(distance * 0.1f, -1.0f);
		*pBrake = 0.0f;
	}
}

void
CCarCtrl::SteerAIBoatWithPhysicsHeadingForTarget(
	CVehicle *pVehicle, float targetX, float targetY, float *pSwerve, float *pAccel, float *pBrake)
{
	float forwardX = pVehicle->GetForward().x;
	float forwardY = pVehicle->GetForward().y;
	float length = Sqrt(forwardX * forwardX + forwardY * forwardY);
	if (length != 0.0f) {
		forwardX /= length;
		forwardY /= length;
	} else
		forwardX = 1.0f;
	float angleToTarget =
		CGeneral::GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y);
	float angleForward = CGeneral::GetATanOfXY(forwardX, forwardY);
	float steerAngle = CGeneral::LimitRadianAngle(angleToTarget - angleForward);
	if (steerAngle < -0.5f)
		steerAngle = -0.5f;
	if (steerAngle > 0.5f)
		steerAngle = 0.5f;
	CVector speed = pVehicle->GetMoveSpeed();
	speed.z = 0.0f;
	float speedTarget = pVehicle->AutoPilot.m_nCruiseSpeed;
	float speedDiff = speedTarget - speed.Magnitude() * 60.0f;
	if (speedDiff <= 0.0f) {
		*pAccel = -0.1f;
		if (speedDiff < -5.0f)
			*pAccel = -0.2f;
		steerAngle = -steerAngle;
	} else if (speedDiff / speedTarget > 0.25f)
		*pAccel = 1.0f;
	else
		*pAccel = 1.0f - (0.25f - speedDiff / speedTarget) * 4.0f;
	*pBrake = 0.0f;
	*pSwerve = steerAngle;
}

void
CCarCtrl::SteerAIBoatWithPhysicsAttackingPlayer(
	CVehicle *pVehicle, float *pSwerve, float *pAccel, float *pBrake, bool *pHandbrake)
{
	CVector speed;
	float distanceToPlayer = (FindPlayerCoors() - pVehicle->GetPosition()).Magnitude();
	float projection = Min(distanceToPlayer / 20.0f, 2.0f);
	float forwardX = pVehicle->GetForward().x;
	float forwardY = pVehicle->GetForward().y;
	float length = sqrtf(forwardX * forwardX + forwardY * forwardY);
	if (length != 0.0f) {
		forwardX /= length;
		forwardY /= length;
	} else
		forwardX = 1.0f;
	float targetX = FindPlayerCoors().x + FindPlayerSpeed().x * projection * 60.0f;
	float targetY = FindPlayerCoors().y + FindPlayerSpeed().y * projection * 60.0f;
	float angleToTarget =
		CGeneral::GetATanOfXY(targetX - pVehicle->GetPosition().x, targetY - pVehicle->GetPosition().y);
	float angleForward = CGeneral::GetATanOfXY(forwardX, forwardY);
	float steerAngle = CGeneral::LimitRadianAngle(angleToTarget - angleForward);
	speed = pVehicle->GetMoveSpeed();
	speed.z = 0.0f;
	float speedTarget = pVehicle->AutoPilot.m_nCruiseSpeed;
	float speedDiff = speedTarget - speed.Magnitude() * 60.0f;
	if (speedDiff <= 0.0f) {
		*pAccel = -0.1f;
		if (speedDiff < -5.0f)
			*pAccel = -0.2f;
	} else if (speedDiff / speedTarget > 0.25f)
		*pAccel = 1.0f;
	else
		*pAccel = 1.0f - (0.25f - speedDiff / speedTarget) * 4.0f;
	*pBrake = 0.0f;
	*pSwerve = steerAngle;
	*pHandbrake = false;
	if (pVehicle->GetModelIndex() == MI_PREDATOR && distanceToPlayer < 40.0f && steerAngle < 0.15f)
		pVehicle->FireFixedMachineGuns();
}

void
CCarCtrl::SteerAIHeliTowardsTargetCoors(CAutomobile *pHeli)
{
	if (pHeli->m_aWheelSpeed[1] < 0.22f)
		pHeli->m_aWheelSpeed[1] += 0.001f;
	if (pHeli->m_aWheelSpeed[1] < 0.15f)
		return;
	float toTargetX = pHeli->AutoPilot.m_vecDestinationCoors.x - pHeli->px;
	float toTargetY = pHeli->AutoPilot.m_vecDestinationCoors.y - pHeli->py;
	float distanceToTarget = Sqrt(toTargetX * toTargetX + toTargetY * toTargetY);
	float speed = pHeli->AutoPilot.m_nCruiseSpeed * 0.01f;
	if (distanceToTarget > 100.0f)
		;
	else if (distanceToTarget > 75.0f)
		speed *= 0.7f;
	else if (distanceToTarget > 10.0f)
		speed *= 0.4f;
	else
		speed *= 0.2f;
	if (distanceToTarget != 0.0f) {
		toTargetX /= distanceToTarget;
		toTargetY /= distanceToTarget;
	} else
		toTargetX = 1.0f;
	float speedTargetX = toTargetX * speed;
	float speedTargetY = toTargetY * speed;
	float resistance = Pow(0.997f, CTimer::GetTimeStep());
	pHeli->m_vecMoveSpeed.x *= resistance;
	pHeli->m_vecMoveSpeed.y *= resistance;
	float changeX = speedTargetX - pHeli->m_vecMoveSpeed.x;
	float changeY = speedTargetY - pHeli->m_vecMoveSpeed.y;
	float changeLength = Sqrt(changeX * changeX + changeY * changeY);
	if (changeLength == 0.0f)
		changeX = 1.0f;
	else {
		changeX /= changeLength;
		changeY /= changeLength;
	}
	float maxChange = CTimer::GetTimeStep() * 0.002f;
	if (distanceToTarget < 5.0f)
		maxChange /= 5.0f;
	if (changeLength < maxChange) {
		pHeli->m_vecMoveSpeed.x = speedTargetX;
		pHeli->m_vecMoveSpeed.y = speedTargetY;
	} else {
		pHeli->m_vecMoveSpeed.x += changeX * maxChange;
		pHeli->m_vecMoveSpeed.y += changeY * maxChange;
	}
	pHeli->px += pHeli->m_vecMoveSpeed.x * CTimer::GetTimeStep();
	pHeli->py += pHeli->m_vecMoveSpeed.y * CTimer::GetTimeStep();
	float targetZ = pHeli->AutoPilot.m_vecDestinationCoors.z;
	if (CTimer::GetTimeInMilliseconds() & 0x800) // switch every 2 seconds
		targetZ += 2.0f;
	float speedTargetZ = (targetZ - pHeli->pz) * 0.01f;
	float changeZ = speedTargetZ - pHeli->m_vecMoveSpeed.z;
	float maxChangeZ = CTimer::GetTimeStep() * 0.001f;
	if (!pHeli->bHeliDestroyed) {
		if (Abs(changeZ) < maxChangeZ)
			pHeli->m_vecMoveSpeed.z = speedTargetZ;
		else if (changeZ < 0.0f)
			pHeli->m_vecMoveSpeed.z -= maxChangeZ;
		else
			pHeli->m_vecMoveSpeed.z += maxChangeZ * 1.5f;
	}
	pHeli->pz += pHeli->m_vecMoveSpeed.z * CTimer::GetTimeStep();
	pHeli->m_vecTurnSpeed.z *= Pow(0.99f, CTimer::GetTimeStep());
	float turnSpeedTarget;
	if (distanceToTarget < 8.0f && pHeli->m_fHeliOrientation < 0.0f)
		turnSpeedTarget = 0.0f;
	else {
		float angleTarget = CGeneral::GetATanOfXY(toTargetX, toTargetY) + PI;
		if (pHeli->m_fHeliOrientation >= 0.0f)
			angleTarget = pHeli->m_fHeliOrientation;
		float angleDiff = CGeneral::LimitRadianAngle(angleTarget - pHeli->m_fOrientation);
		if (Abs(angleDiff) > 0.4f) {
			if (angleDiff < 0.0f)
				turnSpeedTarget = -0.03f;
			else
				turnSpeedTarget = 0.03f;
		} else
			turnSpeedTarget = 0.0f;
	}
	float turnChange = turnSpeedTarget - pHeli->m_vecTurnSpeed.z;
	float maxTurnChange = CTimer::GetTimeStep() * 0.0002f;
	if (Abs(turnChange) < maxTurnChange)
		pHeli->m_vecTurnSpeed.z = turnSpeedTarget;
	else if (turnChange < 0.0f)
		pHeli->m_vecTurnSpeed.z -= maxTurnChange;
	else
		pHeli->m_vecTurnSpeed.z += maxTurnChange;
	pHeli->m_fOrientation += CTimer::GetTimeStep() * pHeli->m_vecTurnSpeed.z;
	CVector up;
	if (pHeli->bHeliMinimumTilt) {
		up.x = pHeli->m_vecMoveSpeed.x * 0.5f;
		up.y = pHeli->m_vecMoveSpeed.y * 0.5f;
	} else {
		up.x = pHeli->m_vecMoveSpeed.x * 3.0f;
		up.y = pHeli->m_vecMoveSpeed.y * 3.0f;
	}
	up.z = 1.0f;
	up.Normalise();
	CVector forward;
	forward.x = Cos(pHeli->m_fOrientation);
	forward.y = Sin(pHeli->m_fOrientation);
	forward.z = 0.0f;
	CVector right;
	right = CrossProduct(up, forward);
	forward = CrossProduct(up, right);
	pHeli->rx = right.x;
	pHeli->ry = right.y;
	pHeli->rz = right.z;
	pHeli->fx = forward.x;
	pHeli->fy = forward.y;
	pHeli->fz = forward.z;
	pHeli->ux = up.x;
	pHeli->uy = up.y;
	pHeli->uz = up.z;
}

void
CCarCtrl::SteerAIPlaneTowardsTargetCoors(CAutomobile *pPlane)
{
	float toTargetX = pPlane->AutoPilot.m_vecDestinationCoors.x - pPlane->GetPosition().x;
	float toTargetY = pPlane->AutoPilot.m_vecDestinationCoors.y - pPlane->GetPosition().y;
	float forwardZ = RecipSqrt(pPlane->AutoPilot.m_vecDestinationCoors.z - pPlane->GetPosition().z,
		toTargetX * toTargetX + toTargetY * toTargetY);
	if (forwardZ < -0.3f)
		forwardZ = -0.3f;
	if (forwardZ > 0.3f)
		forwardZ = 0.3f;
	float angle = CGeneral::GetATanOfXY(toTargetX, toTargetY);
	while (angle > TWOPI)
		angle -= TWOPI;
	float difference = CGeneral::LimitRadianAngle(angle - pPlane->m_fOrientation);
	float steer = difference > 0.0f ? 0.04f : -0.04f;
	if (Abs(difference) < 0.2f)
		steer *= 5.0f * Abs(difference);
	pPlane->m_fPlaneSteer *= Pow(0.96f, CTimer::GetTimeStep());
	float steerChange = steer - pPlane->m_fPlaneSteer;
	float maxChange = CTimer::GetTimeStep() * 0.003f;
	if (Abs(steerChange) < maxChange)
		pPlane->m_fPlaneSteer = steer;
	else if (steerChange < 0.0f)
		pPlane->m_fPlaneSteer -= maxChange;
	else
		pPlane->m_fPlaneSteer += maxChange;
	pPlane->m_fOrientation += CTimer::GetTimeStep() * pPlane->m_fPlaneSteer;
	CVector up(0.0f, 0.0f, 1.0f);
	up.Normalise();
	CVector forward;
	forward.x = Cos(pPlane->m_fOrientation);
	forward.y = Sin(pPlane->m_fOrientation);
	forward.z = forwardZ;
	forward.Normalise();
	CVector right;
	right = CrossProduct(up, forward);
	right.z -= 5.0f * pPlane->m_fPlaneSteer;
	right.Normalise();
	up = CrossProduct(forward, right);
	up.Normalise();
	right = CrossProduct(forward, up);
	pPlane->rx = right.x;
	pPlane->ry = right.y;
	pPlane->rz = right.z;
	pPlane->fx = forward.x;
	pPlane->fy = forward.y;
	pPlane->fz = forward.z;
	pPlane->ux = up.x;
	pPlane->uy = up.y;
	pPlane->uz = up.z;
	float newSplit = 1.0f - Pow(0.95f, CTimer::GetTimeStep());
	float oldSplit = 1.0f - newSplit;
	float speed = pPlane->AutoPilot.m_nCruiseSpeed * 0.01f;
	pPlane->m_vecMoveSpeed.x = forward.x * speed * newSplit + pPlane->m_vecMoveSpeed.x * oldSplit;
	pPlane->m_vecMoveSpeed.y = forward.y * speed * newSplit + pPlane->m_vecMoveSpeed.y * oldSplit;
	pPlane->m_vecMoveSpeed.z = forward.z * speed * newSplit + pPlane->m_vecMoveSpeed.z * oldSplit;
	pPlane->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
}

void
CCarCtrl::RegisterVehicleOfInterest(CVehicle *pVehicle)
{
	int16 i;
	for (i = 0; i < MAX_CARS_TO_KEEP; i++) {
		if (pVehicle == apCarsToKeep[i]) {
			aCarsToKeepTime[i] = CTimer::GetTimeInMilliseconds();
			return;
		}
	}
	for (i = 0; i < MAX_CARS_TO_KEEP; i++) {
		if (apCarsToKeep[i] == 0) {
			apCarsToKeep[i] = pVehicle;
			aCarsToKeepTime[i] = CTimer::GetTimeInMilliseconds();
			return;
		}
	}
	uint32 oldestTime = 0xFFFFFFFF;
	int32 oldestIndex = 0;
	for (i = 0; i < MAX_CARS_TO_KEEP; i++) {
		if (apCarsToKeep[i] && aCarsToKeepTime[i] < oldestTime) {
			oldestIndex = i;
			oldestTime = aCarsToKeepTime[i];
		}
	}
	apCarsToKeep[oldestIndex] = pVehicle;
	aCarsToKeepTime[oldestIndex] = CTimer::GetTimeInMilliseconds();
}

bool
CCarCtrl::IsThisVehicleInteresting(CVehicle *pVehicle)
{
	for (int16 i = 0; i < MAX_CARS_TO_KEEP; i++) {
		if (apCarsToKeep[i] == pVehicle)
			return true;
	}
	return false;
}

void
CCarCtrl::RemoveFromInterestingVehicleList(CVehicle *pVehicle)
{
	for (int16 i = 0; i < MAX_CARS_TO_KEEP; i++) {
		if (apCarsToKeep[i] == pVehicle)
			apCarsToKeep[i] = 0;
	}
}

void
CCarCtrl::ClearInterestingVehicleList()
{
	for (int32 i = 0; i < MAX_CARS_TO_KEEP; i++)
		apCarsToKeep[i] = 0;
}

void
CCarCtrl::SwitchVehicleToRealPhysics(CVehicle *pVehicle)
{
	pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
	pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
	pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
	pVehicle->AutoPilot.m_nTimeToStartMission = CTimer::GetTimeInMilliseconds();
}

void
CCarCtrl::JoinCarWithRoadSystem(CVehicle *pVehicle)
{
	pVehicle->AutoPilot.m_nPrevRouteNode = pVehicle->AutoPilot.m_nCurrentRouteNode =
		pVehicle->AutoPilot.m_nNextRouteNode = 0;
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = pVehicle->AutoPilot.m_nPreviousPathNodeInfo =
		pVehicle->AutoPilot.m_nNextPathNodeInfo = 0;
	int32 nodeId = gpThePaths->FindNodeClosestToCoorsFavourDirection(
		pVehicle->GetPosition(), 0, pVehicle->GetForward().x, pVehicle->GetForward().y);
	CVector2D posNode, posOther;
	float minDistance = 999999.9f;
	int32 prevNodeId = -1;
	int32 numLinks = gpThePaths->m_pathNodes[nodeId].numLinks;
	gpThePaths->m_pathNodes[nodeId].GetPosition2D(posNode);
	for (int16 i = 0; i < numLinks; i++) {
		int32 candidateId = gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[nodeId].firstLink + i);
		CPathNode *pCandidate = &gpThePaths->m_pathNodes[candidateId];
		//! @bug overwrites the position of the closest node and compares with a position that is not set yet
		posNode.x = pCandidate->GetX();
		posNode.y = pCandidate->GetY();
		CVector2D dist(posOther.x - posNode.x, posOther.y - posNode.y);
		float distance = dist.Magnitude();
		if (distance < minDistance) {
			minDistance = distance;
			prevNodeId = candidateId;
		}
	}
	if (prevNodeId < 0)
		return;
	float forwardX = pVehicle->GetForward().x;
	float forwardY = pVehicle->GetForward().y;
	if (forwardX == 0.0f && forwardY == 0.0f)
		forwardX = 1.0f;
	gpThePaths->m_pathNodes[prevNodeId].GetPosition2D(posOther);
	if (forwardX * (posNode.x - posOther.x) + forwardY * (posNode.y - posOther.y) < 0.0f) {
		int32 tmp = prevNodeId;
		prevNodeId = nodeId;
		nodeId = tmp;
	}
	pVehicle->AutoPilot.m_nPrevRouteNode = 0;
	pVehicle->AutoPilot.m_nCurrentRouteNode = prevNodeId;
	pVehicle->AutoPilot.m_nNextRouteNode = nodeId;
	pVehicle->AutoPilot.m_nPathFindNodesCount = 0;
	FindLinksToGoWithTheseNodes(pVehicle);
	pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane = 0;
}

bool
CCarCtrl::JoinCarWithRoadSystemGotoCoors(CVehicle *pVehicle, CVector vecTarget, bool isProperNow)
{
	pVehicle->AutoPilot.m_vecDestinationCoors = vecTarget;
	gpThePaths->DoPathSearch(0, pVehicle->GetPosition(), -1, vecTarget, pVehicle->AutoPilot.m_aPathFindNodesInfo,
		&pVehicle->AutoPilot.m_nPathFindNodesCount, NUM_PATH_NODES_IN_AUTOPILOT, pVehicle, 0, 100.0f, -1);
	gpThePaths->RemoveBadStartNode(
		pVehicle->GetPosition(), pVehicle->AutoPilot.m_aPathFindNodesInfo, &pVehicle->AutoPilot.m_nPathFindNodesCount);
	bool failed;
	if (pVehicle->AutoPilot.m_nPathFindNodesCount < 2) {
		pVehicle->AutoPilot.m_nPrevRouteNode = pVehicle->AutoPilot.m_nCurrentRouteNode =
			pVehicle->AutoPilot.m_nNextRouteNode = 0;
		pVehicle->AutoPilot.m_nPathFindNodesCount = 0;
		failed = true;
	} else {
		pVehicle->AutoPilot.m_nPrevRouteNode = 0;
		pVehicle->AutoPilot.m_nCurrentRouteNode = pVehicle->AutoPilot.m_aPathFindNodesInfo[0] - gpThePaths->m_pathNodes;
		pVehicle->AutoPilot.RemoveOnePathNode();
		pVehicle->AutoPilot.m_nNextRouteNode = pVehicle->AutoPilot.m_aPathFindNodesInfo[0] - gpThePaths->m_pathNodes;
		pVehicle->AutoPilot.RemoveOnePathNode();
		FindLinksToGoWithTheseNodes(pVehicle);
		pVehicle->AutoPilot.m_nNextLane = pVehicle->AutoPilot.m_nCurrentLane = 0;
		failed = false;
	}
	return failed;
}

void
CCarCtrl::FindLinksToGoWithTheseNodes(CVehicle *pVehicle)
{
	if (pVehicle->m_nRouteSeed != 0) {
		CGeneral::SetRandomSeed(pVehicle->m_nRouteSeed);
		pVehicle->m_nRouteSeed++;
	}
	int16 nextLink;
	for (nextLink = 0; nextLink < 12; nextLink++) {
		if (gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode].firstLink +
				nextLink) == pVehicle->AutoPilot.m_nNextRouteNode)
			break;
	}
	pVehicle->AutoPilot.m_nNextPathNodeInfo =
		gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode].firstLink +
			nextLink];
	if (pVehicle->AutoPilot.m_nCurrentRouteNode < pVehicle->AutoPilot.m_nNextRouteNode)
		pVehicle->AutoPilot.m_nNextDirection = -1;
	else
		pVehicle->AutoPilot.m_nNextDirection = 1;
	int32 curLink;
	int32 curConnection;
	if (gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode].numLinks == 1) {
		curLink = 0;
		curConnection =
			gpThePaths
				->m_carPathConnections[gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode].firstLink];
	} else {
		curLink = -1;
		float minDistance = 999999.9f;
		for (int32 i = 0; i < gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode].numLinks; i++) {
			int32 node = gpThePaths->ConnectedNode(
				gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode].firstLink + i);
			if (node != pVehicle->AutoPilot.m_nNextRouteNode) {
				CVector posCur(gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode].GetX(),
					gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode].GetY(),
					gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode].GetZ());
				CVector posNode(gpThePaths->m_pathNodes[node].GetX(), gpThePaths->m_pathNodes[node].GetY(),
					gpThePaths->m_pathNodes[node].GetZ());
				float distance = CCollision::DistToLine(&posCur, &posNode, &pVehicle->GetPosition());
				if (distance < minDistance) {
					minDistance = distance;
					curLink = i;
				}
			}
		}
		curConnection =
			gpThePaths
				->m_carPathConnections[gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode].firstLink +
					curLink];
	}
	pVehicle->AutoPilot.m_nCurrentPathNodeInfo = curConnection;
	if (gpThePaths->ConnectedNode(gpThePaths->m_pathNodes[pVehicle->AutoPilot.m_nCurrentRouteNode].firstLink +
			curLink) < pVehicle->AutoPilot.m_nCurrentRouteNode)
		pVehicle->AutoPilot.m_nCurrentDirection = -1;
	else
		pVehicle->AutoPilot.m_nCurrentDirection = 1;
}

void
CCarCtrl::GenerateEmergencyServicesCar()
{
	float distance;
	if (FindPlayerPed()->m_Wanted.m_nWantedLevel > 3)
		return;
	if (CGame::currArea != 0)
		return;
	if (TheCamera.m_WideScreenOn)
		return;
	if (NumRandomCars + NumLawEnforcerCars + NumMissionCars + NumParkedCars + NumAmbulancesOnDuty +
			NumFiretrucksOnDuty >
		MaxNumberOfCarsInUse)
		return;
	if (NumAmbulancesOnDuty == 0 && gbEmergencyVehiclesEnabled) {
		if (gAccidentManager.CountActiveAccidents() >= 2) {
			distance = 30.0f;
			CAccident *pNearestAccident = gAccidentManager.FindNearestAccident(FindPlayerCoors(), &distance);
			if (pNearestAccident && CountCarsOfType(MI_AMBULAN) < 2 &&
				CTimer::GetTimeInMilliseconds() > LastTimeAmbulanceCreated + 30000) {
				CStreaming::RequestModel(MI_AMBULAN, STREAMFLAGS_DEPENDENCY);
				CStreaming::RequestModel(MI_MEDIC, STREAMFLAGS_DONT_REMOVE);
				if (CStreaming::HasModelLoaded(MI_AMBULAN) && CStreaming::HasModelLoaded(MI_MEDIC)) {
					if (GenerateOneEmergencyServicesCar(MI_AMBULAN, pNearestAccident->m_pVictim->GetPosition()))
						LastTimeAmbulanceCreated = CTimer::GetTimeInMilliseconds();
				}
			}
		} else if (!CStreaming::HasModelLoaded(MI_AMBULAN))
			CStreaming::SetModelIsDeletable(MI_MEDIC);
	}
	if (NumFiretrucksOnDuty == 0 && gbEmergencyVehiclesEnabled) {
		if (gFireManager.m_nTotalFires >= 3) {
			distance = 30.0f;
			CFire *pNearestFire = gFireManager.FindNearestFire(FindPlayerCoors(), &distance);
			if (pNearestFire && CTimer::GetTimeInMilliseconds() > LastTimeFireTruckCreated + 35000 &&
				CountCarsOfType(MI_FIRETRUCK) < 2) {
				CStreaming::RequestModel(MI_FIRETRUCK, STREAMFLAGS_DEPENDENCY);
				CStreaming::RequestModel(MI_FIREMAN, STREAMFLAGS_DONT_REMOVE);
				if (CStreaming::HasModelLoaded(MI_FIRETRUCK) && CStreaming::HasModelLoaded(MI_FIREMAN)) {
					if (GenerateOneEmergencyServicesCar(MI_FIRETRUCK, pNearestFire->m_vecPos))
						LastTimeFireTruckCreated = CTimer::GetTimeInMilliseconds();
				}
			}
		} else if (!CStreaming::HasModelLoaded(MI_FIRETRUCK))
			CStreaming::SetModelIsDeletable(MI_FIREMAN);
	}
}

bool
CCarCtrl::GenerateOneEmergencyServicesCar(uint32 mi, CVector vecPos)
{
	CColPoint colPoint;
	CVector direction, spawnPos, newPos; // newPos, curNodePos, nextNodePos: not used
	CVector moveSpeed(0.0f, 0.0f, 0.0f), speed, curNodePos, nextNodePos;
	CVector playerPos = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
	int32 curNode, nextNode;
	float posBetweenNodes;
	int16 colliding[2];
	CEntity *pEntity;
	bool created = false;
	int16 attempts = 0;
	while (!created && attempts < 5) {
		if (gpThePaths->GenerateCarCreationCoors(playerPos.x, playerPos.y, 0.707f, 0.707f, 140.0f, -1.0f, true,
				&spawnPos, &curNode, &nextNode, &posBetweenNodes, false)) {
			if (!gpThePaths->m_pathNodes[curNode].bWaterPath) {
				CWorld::FindObjectsKindaColliding(
					spawnPos, 10.0f, true, colliding, 2, 0, false, true, true, false, false);
				if (colliding[0] == 0)
					created = true;
			}
		}
		attempts++;
	}
	if (attempts < 5) {
		CAutomobile *pVehicle = new CAutomobile(mi, RANDOM_VEHICLE);
		pVehicle->AutoPilot.m_vecDestinationCoors = vecPos;
		pVehicle->SetPosition(spawnPos);
		if (JoinCarWithRoadSystemGotoCoors(pVehicle, pVehicle->AutoPilot.m_vecDestinationCoors, false))
			pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
		else
			pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS;
		pVehicle->AutoPilot.m_fMaxTrafficSpeed = pVehicle->AutoPilot.m_nCruiseSpeed = 25;
		pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
		pVehicle->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		direction = pVehicle->AutoPilot.m_vecDestinationCoors - spawnPos;
		float length = Sqrt(direction.x * direction.x + direction.y * direction.y);
		if (length == 0.0f)
			direction.x = 1.0f;
		else {
			direction.x /= length;
			direction.y /= length;
		}
		pVehicle->fx = direction.x;
		pVehicle->fy = direction.y;
		pVehicle->fz = 0.0f;
		pVehicle->rx = direction.y;
		pVehicle->ry = -direction.x;
		pVehicle->rz = 0.0f;
		pVehicle->ux = 0.0f;
		pVehicle->uy = 0.0f;
		pVehicle->uz = 1.0f;
		spawnPos.z = CVector(gpThePaths->m_pathNodes[curNode].GetX(), gpThePaths->m_pathNodes[curNode].GetY(),
						 gpThePaths->m_pathNodes[curNode].GetZ())
						 .z *
				(1.0f - posBetweenNodes) +
			CVector(gpThePaths->m_pathNodes[nextNode].GetX(), gpThePaths->m_pathNodes[nextNode].GetY(),
				gpThePaths->m_pathNodes[nextNode].GetZ())
					.z *
				posBetweenNodes;
		float groundZ = 1000000000.0f;
		if (CWorld::ProcessVerticalLine(
				spawnPos, 1000.0f, colPoint, pEntity, true, false, false, false, true, false, 0))
			groundZ = colPoint.point.z;
		if (CWorld::ProcessVerticalLine(
				spawnPos, -1000.0f, colPoint, pEntity, true, false, false, false, true, false, 0)) {
			bool closer = Abs(colPoint.point.z - spawnPos.z) < Abs(groundZ - spawnPos.z);
			if (closer)
				groundZ = colPoint.point.z;
		}
		if (groundZ == 1000000000.0f) {
			delete pVehicle;
			return false;
		}
		spawnPos.z = groundZ + pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
		pVehicle->SetPosition(spawnPos);
		speed = moveSpeed / 60.0f;
		pVehicle->SetMoveSpeed(speed);
		pVehicle->SetStatus(STATUS_PHYSICS);
		switch (mi) {
		case MI_AMBULAN:
			pVehicle->bIsAmbulanceOnDuty = true;
			NumAmbulancesOnDuty++;
			CCarAI::AddAmbulanceOccupants(pVehicle);
			break;
		case MI_FIRETRUCK:
			pVehicle->bIsFireTruckOnDuty = true;
			NumFiretrucksOnDuty++;
			CCarAI::AddFiretruckOccupants(pVehicle);
			break;
		}
		pVehicle->m_bSirenOrAlarm = true;
		CWorld::Add(pVehicle);
		debug("CREATED EMERGENCY VEHICLE\n");
		return true;
	}
	return false;
}

void
CCarCtrl::UpdateCarCount(CVehicle *pVehicle, uint8 remove)
{
	if (!remove) {
		switch (pVehicle->VehicleCreatedBy) {
		case RANDOM_VEHICLE:
			if (pVehicle->bIsLawEnforcer)
				NumLawEnforcerCars++;
			NumRandomCars++;
			break;
		case MISSION_VEHICLE: NumMissionCars++; break;
		case PARKED_VEHICLE: NumParkedCars++; break;
		case PERMANENT_VEHICLE: NumPermanentVehicles++; break;
		}
	} else {
		switch (pVehicle->VehicleCreatedBy) {
		case RANDOM_VEHICLE:
			if (pVehicle->bIsLawEnforcer) {
				NumLawEnforcerCars--;
				if (NumLawEnforcerCars < 0)
					NumLawEnforcerCars = 0;
			}
			NumRandomCars--;
			if (NumRandomCars < 0)
				NumRandomCars = 0;
			break;
		case MISSION_VEHICLE:
			NumMissionCars--;
			if (NumMissionCars < 0)
				NumMissionCars = 0;
			break;
		case PARKED_VEHICLE:
			NumParkedCars--;
			if (NumParkedCars < 0)
				NumParkedCars = 0;
			break;
		case PERMANENT_VEHICLE:
			NumPermanentVehicles--;
			if (NumPermanentVehicles < 0)
				NumPermanentVehicles = 0;
			break;
		}
	}
}

bool
CCarCtrl::ThisRoadObjectCouldMove(uint32 mi)
{
	if (mi == gpModelIndices->MI_BRIDGELIFT)
		return true;
	return mi == gpModelIndices->MI_BRIDGEROADSEGMENT;
}

bool
CCarCtrl::MapCouldMoveInThisArea(float x, float y)
{
	// the bridge that moves up and down
	if (x > -342.0f && x < -219.0f && y > -677.0f && y < -580.0f)
		return true;
	return false;
}

bool
CCarCtrl::BoatWithTallMast(uint32 mi)
{
	switch (mi) {
	case MI_TROPIC:
	case MI_MARQUIS:
	case MI_RIO: return true;
	}
	return false;
}

bool
CanGenerateRandomCar(const CVector &)
{
	return true;
}

void
CCarCtrl::WeaveForOtherCar(
	CEntity *pOtherEntity, CVehicle *pVehicle, float *pAngleToWeaveLeft, float *pAngleToWeaveRight)
{
	CVehicle *pOtherCar = (CVehicle *)pOtherEntity;
	if (pVehicle->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE && pOtherEntity == FindPlayerVehicle())
		return;
	if (pVehicle->AutoPilot.m_nCarMission == MISSION_RAMCAR_CLOSE && pOtherEntity == pVehicle->AutoPilot.m_pTargetCar)
		return;
	float dx = pOtherCar->GetPosition().x - pVehicle->GetPosition().x;
	float dy = pOtherCar->GetPosition().y - pVehicle->GetPosition().y;
	float angleBetweenVehicles = CGeneral::GetATanOfXY(dx, dy);
	float distance = Sqrt(dx * dx + dy * dy);
	if (distance < 1.0f)
		return;
	if ((dx * (pVehicle->GetMoveSpeed().x - pOtherCar->GetMoveSpeed().x) +
			dy * (pVehicle->GetMoveSpeed().y - pOtherCar->GetMoveSpeed().y)) *
				110.0f -
			pOtherCar->GetColModel()->boundingSphere.radius - pVehicle->GetColModel()->boundingSphere.radius <
		distance)
		return;
	float forwardX = pVehicle->GetForward().x;
	float forwardY = pVehicle->GetForward().y;
	float length = Sqrt(forwardX * forwardX + forwardY * forwardY);
	if (length != 0.0f) {
		forwardX /= length;
		forwardY /= length;
	} else
		forwardX = 1.0f;
	float angleDiff = angleBetweenVehicles - CGeneral::GetATanOfXY(forwardX, forwardY);
	CVector &maxA = pOtherCar->GetColModel()->boundingBox.max;
	float widthProjection = Abs(Cos(angleDiff) * maxA.x);
	CVector &maxB = pOtherCar->GetColModel()->boundingBox.max;
	float lenProjection = Abs(Sin(angleDiff) * maxB.y);
	float widthToEvade =
		2.0f * (widthProjection + lenProjection) + 1.2f * 2.0f * pVehicle->GetColModel()->boundingBox.max.x;
	float lengthToEvade = widthToEvade / distance;
	float diffToLeftAngle = CGeneral::LimitRadianAngle(angleBetweenVehicles - *pAngleToWeaveLeft);
	diffToLeftAngle = Abs(diffToLeftAngle);
	lengthToEvade /= 2.0f;
	if (diffToLeftAngle < lengthToEvade)
		*pAngleToWeaveLeft = CGeneral::LimitRadianAngle(angleBetweenVehicles - lengthToEvade);
	float diffToRightAngle = CGeneral::LimitRadianAngle(angleBetweenVehicles - *pAngleToWeaveRight);
	diffToRightAngle = Abs(diffToRightAngle);
	if (diffToRightAngle < lengthToEvade)
		*pAngleToWeaveRight = CGeneral::LimitRadianAngle(angleBetweenVehicles + lengthToEvade);
}

void
CCarCtrl::WeaveForPed(CEntity *pOtherEntity, CVehicle *pVehicle, float *pAngleToWeaveLeft, float *pAngleToWeaveRight)
{
	if (pVehicle->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE && pOtherEntity == FindPlayerPed())
		return;
	CPed *pPed = (CPed *)pOtherEntity;
	float dx = pPed->GetPosition().x - pVehicle->GetPosition().x;
	float dy = pPed->GetPosition().y - pVehicle->GetPosition().y;
	float angleBetweenVehicleAndPed = CGeneral::GetATanOfXY(dx, dy);
	float distance = Sqrt(dx * dx + dy * dy);
	float lengthToEvade = 0.8f;
	lengthToEvade += 1.2f * 2.0f * pVehicle->GetColModel()->boundingBox.max.x;
	lengthToEvade /= distance;
	float diffToLeftAngle = CGeneral::LimitRadianAngle(angleBetweenVehicleAndPed - *pAngleToWeaveLeft);
	diffToLeftAngle = Abs(diffToLeftAngle);
	lengthToEvade /= 2.0f;
	if (diffToLeftAngle < lengthToEvade)
		*pAngleToWeaveLeft = CGeneral::LimitRadianAngle(angleBetweenVehicleAndPed - lengthToEvade);
	float diffToRightAngle = CGeneral::LimitRadianAngle(angleBetweenVehicleAndPed - *pAngleToWeaveRight);
	diffToRightAngle = Abs(diffToRightAngle);
	if (diffToRightAngle < lengthToEvade)
		*pAngleToWeaveRight = CGeneral::LimitRadianAngle(angleBetweenVehicleAndPed + lengthToEvade);
}

void
CCarCtrl::WeaveForObject(CEntity *pOtherEntity, CVehicle *pVehicle, float *pAngleToWeaveLeft, float *pAngleToWeaveRight)
{
	int16 model = pOtherEntity->GetModelIndex();
	CVector2D coef; // how far the pole is from the origin of the model
	if (model == gpModelIndices->MI_TRAFFICLIGHTS) {
		coef.x = 2.957f;
		coef.y = 0.147f;
	} else if (model == gpModelIndices->MI_SINGLESTREETLIGHTS1) {
		coef.x = 0.744f;
		coef.y = 0.0f;
	} else if (model == gpModelIndices->MI_SINGLESTREETLIGHTS2) {
		coef.x = 0.043f;
		coef.y = 0.0f;
	} else if (model == gpModelIndices->MI_SINGLESTREETLIGHTS3) {
		coef.x = 1.143f;
		coef.y = 0.145f;
	} else if (model == gpModelIndices->MI_DOUBLESTREETLIGHTS) {
		coef.x = 0.0f;
		coef.y = -0.048f;
	} else if (IsTreeModel(model)) {
		coef.x = 0.0f;
		coef.y = 0.0f;
	} else
		return;
	CObject *pObject = (CObject *)pOtherEntity;
	CVector pos = pObject->GetPosition();
	pos.x += coef.y * pObject->GetForward().x + coef.x * pObject->GetRight().x;
	pos.y += coef.y * pObject->GetForward().y + coef.x * pObject->GetRight().y;
	float dx = pos.x - pVehicle->GetPosition().x;
	float dy = pos.y - pVehicle->GetPosition().y;
	float angleBetweenVehicleAndObject = CGeneral::GetATanOfXY(dx, dy);
	float distance = Sqrt(dx * dx + dy * dy);
	float lengthToEvade = 0.3f;
	lengthToEvade += 1.2f * 2.0f * pVehicle->GetColModel()->boundingBox.max.x;
	lengthToEvade /= distance;
	float diffToLeftAngle = CGeneral::LimitRadianAngle(angleBetweenVehicleAndObject - *pAngleToWeaveLeft);
	diffToLeftAngle = Abs(diffToLeftAngle);
	lengthToEvade /= 2.0f;
	if (diffToLeftAngle < lengthToEvade)
		*pAngleToWeaveLeft = CGeneral::LimitRadianAngle(angleBetweenVehicleAndObject - lengthToEvade);
	float diffToRightAngle = CGeneral::LimitRadianAngle(angleBetweenVehicleAndObject - *pAngleToWeaveRight);
	diffToRightAngle = Abs(diffToRightAngle);
	if (diffToRightAngle < lengthToEvade)
		*pAngleToWeaveRight = CGeneral::LimitRadianAngle(angleBetweenVehicleAndObject + lengthToEvade);
}

int32 (*CCarCtrl::CarArrays)[25]; // 0x3D9B98
int32 CCarCtrl::NumRequestsOfCarRating[11]; // 0x661960
int32 CCarCtrl::NumOfLoadedCarsOfRating[11]; // 0x667258
int32 CCarCtrl::CarFreqArrays[11][25]; // 0x667288
int32 CCarCtrl::LoadedCarsArray[11][25]; // 0x6676D8
