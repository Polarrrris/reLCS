// CCarGenerator, CTheCarGenerators (0x31fba0-0x320780)
#include "illegalcopy.h"
#include "types.h"
#include "ped.h"
#include "vehicle.h"
#include "cargen.h"
#include "camera.h"
#include "carctrl.h"
#include "game.h"
#include "general.h"
#include "main.h"
#include "modelinfo.h"
#include "occlusion.h"
#include "playerinfo.h"
#include "pools.h"
#include "streaming.h"
#include "timer.h"
#include "visibility.h"
#include "world.h"
#include "zones.h"
#include "train.h"

void
CCarGenerator::SwitchOff()
{
	m_nUsesRemaining = 0;
	--CTheCarGenerators::CurrentActiveCount;
}

void
CCarGenerator::SwitchOn()
{
	m_nUsesRemaining = 0xFFFF;
	m_nTimer = CalcNextGen();
	++CTheCarGenerators::CurrentActiveCount;
}

uint32
CCarGenerator::CalcNextGen()
{
	return CTimer::GetTimeInMilliseconds() + 4;
}

void
CCarGenerator::DoInternalProcessing()
{
	int32 mi;
	CVector start;
	CColPoint cp;
	CZoneInfo zone;
	CEntity *pEntity;
	bool groundFound;

	if (CCarCtrl::NumParkedCars >= 10)
		return;
	if (m_nModelIndex < 0) {
		if (m_nModelIndex != -1 && CStreaming::HasModelLoaded(-m_nModelIndex))
			mi = -m_nModelIndex;
		else {
			CVector pos = FindPlayerCoors();
			gpTheZones->GetZoneInfoForTimeOfDay(&pos, &zone);
			mi = CCarCtrl::ChooseCarModel(CCarCtrl::ChooseCarRating(&zone));
			if (mi < 0)
				return;
			m_nModelIndex = -mi;
			m_nColor1 = -1;
			m_nColor2 = -1;
		}
		if (CheckForBlockage(mi)) {
			m_nTimer += 4;
			return;
		}
	} else {
		if (CheckForBlockage(m_nModelIndex)) {
			m_nTimer += 4;
			return;
		}
		CStreaming::RequestModel(m_nModelIndex, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_PRIORITY);
		mi = m_nModelIndex;
	}
	if (!CStreaming::HasModelLoaded(mi))
		return;

	CVehicle *pVehicle;
	float z;
	if (CModelInfo::IsBoatModel(mi)) {
		CBoat *pBoat = new CBoat(mi, PARKED_VEHICLE);
		z = m_vecPos.z;
		pVehicle = pBoat;
		if (z <= -100.0f)
			z = CWorld::FindGroundZForCoord(m_vecPos.x, m_vecPos.y);
		pBoat->bExtendedRange = true;
	} else {
		z = m_vecPos.z;
		if (z <= -100.0f) {
			start.x = m_vecPos.x;
			start.y = m_vecPos.y;
			start.z = 1000.0f;
			groundFound = false;
			groundFound =
				CWorld::ProcessVerticalLine(start, -1000.0f, cp, pEntity, true, false, false, false, false, false, nil);
			if (groundFound)
				z = cp.GetPoint().z;
		} else
			z = CWorld::FindGroundZFor3DCoord(m_vecPos.x, m_vecPos.y, z, &groundFound);
		if (groundFound) {
			if (((CVehicleModelInfo *)CModelInfo::GetModelInfo(mi))->m_vehicleType == VEHICLE_TYPE_BIKE) {
				pVehicle = new CBike(mi, PARKED_VEHICLE);
				((CBike *)pVehicle)->bIsStanding = true;
			} else {
				CAutomobile *pCar = new CAutomobile(mi, PARKED_VEHICLE);
				pVehicle = pCar;
			}
			pVehicle->GetDistanceFromCentreOfMassToBaseOfModel(); // result unused in the original
			pVehicle->bLightsOn = false;
		} else {
			debug("CCarGenerator::DoInternalProcessing - can't find ground z for new car x = %f y = %f \n", m_vecPos.x,
				m_vecPos.y);
			return;
		}
	}
	pVehicle->bIsStatic = false;
	pVehicle->bEngineOn = false;
	pVehicle->SetPosition(m_vecPos.x, m_vecPos.y, z + pVehicle->GetDistanceFromCentreOfMassToBaseOfModel());
	pVehicle->SetOrientation(0.0f, 0.0f, m_fAngle * PI / 180.0f);
	pVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
	pVehicle->SetStatus(STATUS_ABANDONED);
	CWorld::Add(pVehicle);
	if (CGeneral::GetRandomNumberInRange(0, 100) < m_nAlarm)
		pVehicle->m_nAlarmState = -1;
	if (CGeneral::GetRandomNumberInRange(0, 100) < m_nDoorlock)
		pVehicle->m_nDoorLock = CARLOCK_LOCKED;
	if (m_nColor1 != -1 && m_nColor2 != -1) {
		pVehicle->m_currentColour1 = m_nColor1;
		pVehicle->m_currentColour2 = m_nColor2;
	} else if (m_nModelIndex < -1) {
		m_nColor1 = pVehicle->m_currentColour1;
		m_nColor2 = pVehicle->m_currentColour2;
	}
	CVisibilityComponents::SetElementGroupAlpha((RslElementGroup *)pVehicle->m_rslObject, 0);
	m_nVehicleHandle = CPools::GetVehiclePool()->GetIndex(pVehicle);
	if (m_nUsesRemaining < ~0) //! @bug never true: the number of uses does not go down
		--m_nUsesRemaining;
	m_nTimer = CalcNextGen();
	if (m_nUsesRemaining == 0)
		--CTheCarGenerators::CurrentActiveCount;
}

void
CCarGenerator::Process()
{
	if (m_nVehicleHandle == -1 &&
		(CTheCarGenerators::GenerateEvenIfPlayerIsCloseCounter || CTimer::GetTimeInMilliseconds() >= m_nTimer) &&
		m_nUsesRemaining != 0 && CheckIfWithinRangeOfAnyPlayers())
		DoInternalProcessing();
	if (m_nVehicleHandle == -1)
		return;
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(m_nVehicleHandle);
	if (pVehicle) {
		if (pVehicle->GetStatus() == STATUS_PLAYER) {
			m_nTimer += 60000;
			m_nVehicleHandle = -1;
			m_bIsBlocking = true;
			pVehicle->bExtendedRange = false;
			if (m_nModelIndex < 0)
				m_nModelIndex = -1;
		}
	} else
		m_nVehicleHandle = -1;
}

void
CCarGenerator::Setup(float x, float y, float z, float angle, int32 mi, int16 color1, int16 color2, uint8 force,
	uint8 alarm, uint8 lock, uint16 min_delay, uint16 max_delay)
{
	m_vecPos.x = x;
	m_vecPos.y = y;
	m_vecPos.z = z;
	m_fAngle = angle;
	m_nModelIndex = mi;
	m_nColor1 = color1;
	m_nColor2 = color2;
	m_bForceSpawn = force;
	m_nAlarm = alarm;
	m_nDoorlock = lock;
	m_nMinDelay = min_delay;
	m_nMaxDelay = max_delay;
	m_nVehicleHandle = -1;
	m_nTimer = CTimer::GetTimeInMilliseconds() + 1;
	m_nUsesRemaining = 0;
	m_bIsBlocking = false;
}

bool
CCarGenerator::CheckForBlockage(int32 mi)
{
	int16 entities;
	CEntity *pEntities[8];
	CColModel *pColModel = CModelInfo::GetColModel(mi);

	float radius = pColModel->boundingSphere.radius;
	CWorld::FindObjectsKindaColliding(CVector(m_vecPos.x, m_vecPos.y, m_vecPos.z), radius, true, &entities, 8,
		pEntities, false, true, true, false, false);
	for (int i = 0; i < entities; i++) {
		if (m_vecPos.z + pColModel->boundingBox.GetMin().z <
				pEntities[i]->GetPosition().z + pEntities[i]->GetColModel()->boundingBox.max.z + 1.0f &&
			m_vecPos.z + pColModel->boundingBox.GetMax().z >
				pEntities[i]->GetPosition().z + pEntities[i]->GetColModel()->boundingBox.min.z - 1.0f) {
			m_bIsBlocking = true;
			return true;
		}
	}
	return false;
}

bool
CCarGenerator::CheckIfWithinRangeOfAnyPlayers()
{
	const CVector &coors = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
	float dx = coors.x - m_vecPos.x;
	float dy = coors.y - m_vecPos.y;
	float distance = dx * dx + dy * dy;
	distance = Sqrt(distance);
	bool canBeRemoved = false;
	if (m_nModelIndex > 0 &&
		((CVehicleModelInfo *)CModelInfo::GetModelInfo(m_nModelIndex))->m_vehicleType == VEHICLE_TYPE_BOAT &&
		210.0f * TheCamera.GenerationDistMultiplier > distance &&
		TheCamera.IsSphereVisible(CVector(m_vecPos.x, m_vecPos.y, m_vecPos.z), 0.0f) &&
		!COcclusion::IsPositionOccluded(CVector(m_vecPos.x, m_vecPos.y, m_vecPos.z), 0.0f))
		canBeRemoved = true;
	float farclip = 140.0f * TheCamera.GenerationDistMultiplier;
	if (distance < farclip || canBeRemoved) {
		if (CTheCarGenerators::GenerateEvenIfPlayerIsCloseCounter)
			return true;
		if (m_bIsBlocking)
			return false;
		if (distance < farclip - 20.0f && !m_bForceSpawn)
			return false;
		const CVector &speed = FindPlayerSpeed();
		if (dx * speed.x + dy * speed.y > 0.0f)
			return false;
		return true;
	}
	if (m_bIsBlocking)
		m_bIsBlocking = false;
	return false;
}

void
CTheCarGenerators::Process()
{
	if (FindPlayerTrain() || CCutsceneMgr::IsCutsceneProcessing())
		return;
	if (++ProcessCounter == 4)
		ProcessCounter = 0;
	for (int32 i = ProcessCounter; i < NumOfCarGenerators; i += 4)
		CarGeneratorArray[i].Process();
	if (GenerateEvenIfPlayerIsCloseCounter)
		GenerateEvenIfPlayerIsCloseCounter--;
}

int32
CTheCarGenerators::CreateCarGenerator(float x, float y, float z, float angle, int32 mi, int16 color1, int16 color2,
	uint8 force, uint8 alarm, uint8 lock, uint16 min_delay, uint16 max_delay)
{
	if (NumOfCarGenerators < NUM_CARGENS) {
		CarGeneratorArray[NumOfCarGenerators].Setup(
			x, y, z, angle, mi, color1, color2, force, alarm, lock, min_delay, max_delay);
		NumOfCarGenerators++;
	}
	return NumOfCarGenerators - 1;
}

uint8 CTheCarGenerators::GenerateEvenIfPlayerIsCloseCounter;

void
CTheCarGenerators::Init()
{
	NumOfCarGenerators = 0;
	CurrentActiveCount = 0;
	ProcessCounter = 0;
	GenerateEvenIfPlayerIsCloseCounter = 0;
}

CCarGenerator CTheCarGenerators::CarGeneratorArray[NUM_CARGENS];
int32 CTheCarGenerators::NumOfCarGenerators;
int32 CTheCarGenerators::CurrentActiveCount;
uint8 CTheCarGenerators::ProcessCounter;
