#include "script.h"
#include "scriptcommands.h"
#include "world.h"
#include "pools.h"
#include "timer.h"
#include "zones.h"
#include "camera.h"
#include "timecycle.h"
#include "weather.h"
#include "streaming.h"
#include "hud.h"
#include "text.h"
#include "heap.h"
#include "coronas.h"
#include "dmaudio.h"
#include "specialfx.h"
#include "population.h"
#include "carctrl.h"
#include "roadblocks.h"
#include "colstore.h"
#include "filemgr.h"
#include "routenode.h"
#include "onscreentimer.h"
#include "messages.h"
#include "genericgamestorage.h"
#include "cranes.h"
#include "entityext.h"
#include "general.h"
#include "modelinfo.h"
#include "ped.h"
#include "autopilot.h"
#include "modelindices.h"
#include "clock.h"
#include "vehicle.h"
#include "animation.h"
#include "remote.h"
#include "audiomanager.h"
#include "object.h"
#include "playerinfo.h"
#include "debug.h"
#include "memorycard.h"

extern int16 nThreatReactionRangeMultiplier, nEnterCarRangeMultiplier;
extern int32 gIslandA, gIslandB; // set to 0 in CMissionCleanup::Process and in CTheScripts::Init
extern CPad Pads[2];
//! MAYBE: a helper of ours, whether the original had one is not known
inline CPlayerInfo *
FindPlayerInfo()
{
	return &CWorld::Players[CWorld::PlayerInFocus];
} // name ours

// initialised data (0x3CF0F0)
int32 gScriptsFile = -1;
uint8 *CTheScripts::ScriptSpace = nil;
uint16 *CTheScripts::SavedVarIndices = nil;
uint8 gbPrintRequests = false;
int32 CTheScripts::NextProcessId = 1;
// 0x3D9BF0
int32 gIslandA;
int32 gIslandB;
int32 CTheScripts::StoreVehicleIndex;
uint8 CTheScripts::StoreVehicleWasRandom;
uint8 CTheScripts::bPlayerHasMetDebbieHarry;
CRunningScript *CTheScripts::pActiveScripts;
CRunningScript *CTheScripts::pIdleScripts;
int32 CTheScripts::NumSavedVars;
uint32 CTheScripts::FSDestroyedFlag;
uint32 CTheScripts::OnAMissionFlag;
uint32 CTheScripts::LastMissionPassedTime;
int32 CTheScripts::LastRandomPedId;
int32 CTheScripts::NextFreeCollectiveIndex;
uint16 CTheScripts::NumberOfUsedObjects;
uint32 CTheScripts::MainScriptSize;
uint8 CTheScripts::bUsingAMultiScriptFile;
uint8 CTheScripts::bAlreadyRunningAMissionScript;
uint32 CTheScripts::LargestMissionScriptSize;
int16 CTheScripts::NumberOfMissionScripts;
int16 CTheScripts::NumberOfExclusiveMissionScripts;
uint8 CTheScripts::FailCurrentMission;
uint32 CTheScripts::CountdownToMakePlayerUnsafe;
uint8 CTheScripts::RiotIntensity;
uint8 CTheScripts::bPlayerIsInTheStadium;
uint8 CTheScripts::DbgFlag;
uint16 CTheScripts::NumberOfIntroTextLinesThisFrame;
uint8 CTheScripts::UseTextCommands;
uint16 CTheScripts::NumberOfIntroRectanglesThisFrame;
CRunningScript *CTheScripts::pCurrent;

CMissionCleanup::CMissionCleanup() { Init(); }

void
CMissionCleanup::Init()
{
	m_nCount = 0;
	for (uint16 i = 0; i < MAX_CLEANUP; i++) {
		m_sEntities[i].type = CLEANUP_UNUSED;
		m_sEntities[i].id = 0;
	}
}

cleanup_entity_struct *
CMissionCleanup::FindFree()
{
	cleanup_entity_struct *entity = m_sEntities;
	for (uint16 i = 0; i < MAX_CLEANUP; i++, entity++)
		if (entity->type == CLEANUP_UNUSED)
			return entity;
	return nil;
}

void
SleepThisPed(cleanup_entity_struct *cleanup, CPed *ped)
{
	DebugPrintf("*** SLEEPING PED %i %i\n", cleanup->id, ped->GetModelIndex());
	if (!ped->GetIsStatic())
		ped->RemoveFromMovingList();
	ped->bIsStaticWaitingForCollision = true;
}

void
WakeThisPed(cleanup_entity_struct *cleanup, CPed *ped)
{
	DebugPrintf("*** WAKING UP PED %i %i\n", cleanup->id, ped->GetModelIndex());
	ped->bIsStaticWaitingForCollision = false;
	if (!ped->GetIsStatic())
		ped->AddToMovingList();
}

void
CMissionCleanup::CheckIfCollisionHasLoadedForMissionObjects()
{
	uint16 i;
	cleanup_entity_struct *entity = m_sEntities;
	for (i = 0; i < MAX_CLEANUP; i++, entity++) {
		if (entity->type == CLEANUP_UNUSED)
			continue;
		switch (entity->type) {
		case CLEANUP_CAR: {
			CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(entity->id);
			if (vehicle) {
				eLevelName level = gpTheZones->GetLevelFromPosition(&vehicle->GetPosition());
				if (CColStore::HasCollisionLoaded(level != LEVEL_GENERIC ? level : CGame::currLevel)) {
					if (vehicle->bIsStaticWaitingForCollision != 0) {
						vehicle->bIsStaticWaitingForCollision = false;
						DebugPrintf("*** WAKING UP VEHICLE %i %i\n", entity->id, vehicle->GetModelIndex());
						if (!vehicle->GetIsStatic())
							vehicle->AddToMovingList();
					}
				} else if (vehicle->bIsStaticWaitingForCollision == 0 && vehicle->m_vehType != VEHICLE_TYPE_HELI &&
					vehicle->m_vehType != VEHICLE_TYPE_PLANE &&
					vehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_HELI &&
					vehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_BOAT &&
					vehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_PLANE) {
					DebugPrintf("*** SLEEPING VEHICLE %i %i\n", entity->id, vehicle->GetModelIndex());
					if (!vehicle->GetIsStatic())
						vehicle->RemoveFromMovingList();
					vehicle->bIsStaticWaitingForCollision = true;
				}
			}
			break;
		}
		case CLEANUP_CHAR: break;
		case CLEANUP_OBJECT: {
			CObject *object = CPools::GetObjectPool()->GetAt(entity->id);
			if (object) {
				eLevelName level = gpTheZones->GetLevelFromPosition(&object->GetPosition());
				if (CColStore::HasCollisionLoaded(level != LEVEL_GENERIC ? level : CGame::currLevel)) {
					if (object->bIsStaticWaitingForCollision != 0) {
						object->bIsStaticWaitingForCollision = false;
						if (!object->GetIsStatic())
							object->AddToMovingList();
					}
				} else {
					if (!object->GetIsStatic())
						object->RemoveFromMovingList();
					object->bIsStaticWaitingForCollision = true;
				}
			}
			break;
		}
		}
	}
	entity = m_sEntities;
	for (i = 0; i < MAX_CLEANUP; i++, entity++) {
		if (entity->type == CLEANUP_UNUSED)
			continue;
		switch (entity->type) {
		case CLEANUP_CHAR: {
			CPed *ped = CPools::GetPedPool()->GetAt(entity->id);
			if (!ped)
				continue;
			eLevelName level = gpTheZones->GetLevelFromPosition(&ped->GetPosition());
			if (level == LEVEL_GENERIC)
				level = CGame::currLevel;
			if (ped->bIsStaticWaitingForCollision != 0) {
				if (ped->bInVehicle && !ped->m_pMyVehicle->GetIsStatic()) {
					WakeThisPed(entity, ped);
					continue;
				}
				if (!CColStore::HasCollisionLoaded(level))
					continue;
				bool wake = true;
				if (ped->bInVehicle && ped->m_pMyVehicle->GetIsStatic())
					wake = false;
				if (ped->m_attachedTo && ped->m_attachedTo->GetIsStatic())
					wake = false;
				if (wake)
					WakeThisPed(entity, ped);
			} else {
				if (ped->bInVehicle && ped->m_pMyVehicle->GetIsStatic()) {
					SleepThisPed(entity, ped);
					continue;
				}
				if (CColStore::HasCollisionLoaded(level))
					continue;
				bool sleep = true;
				if (ped->bInVehicle && !ped->m_pMyVehicle->GetIsStatic())
					sleep = false;
				if (ped->m_attachedTo && !ped->m_attachedTo->GetIsStatic())
					sleep = false;
				if (sleep)
					SleepThisPed(entity, ped);
			}
			break;
		}
		}
	}
}

void
CMissionCleanup::AddEntityToList(int32 id, uint8 type)
{
	cleanup_entity_struct *pNew = FindFree();
	if (!pNew)
		return;
	pNew->id = id;
	pNew->type = type;
	m_nCount++;
}

void
CMissionCleanup::RemoveEntityFromList(int32 id, uint8 type)
{
	cleanup_entity_struct *entity = m_sEntities;
	for (uint16 i = 0; i < MAX_CLEANUP; i++, entity++) {
		if (entity->type == type && entity->id == id) {
			if (entity->type != CLEANUP_UNUSED) {
				switch (entity->type) {
				case CLEANUP_CAR: {
					CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(entity->id);
					if (vehicle && vehicle->bIsStaticWaitingForCollision != 0) {
						vehicle->bIsStaticWaitingForCollision = false;
						if (!vehicle->GetIsStatic())
							vehicle->AddToMovingList();
					}
					break;
				}
				case CLEANUP_CHAR: {
					CPed *ped = CPools::GetPedPool()->GetAt(entity->id);
					if (ped && ped->bIsStaticWaitingForCollision != 0) {
						ped->bIsStaticWaitingForCollision = false;
						if (!ped->GetIsStatic())
							ped->AddToMovingList();
					}
					break;
				}
				case CLEANUP_OBJECT: {
					CObject *object = CPools::GetObjectPool()->GetAt(entity->id);
					if (object && object->bIsStaticWaitingForCollision != 0) {
						object->bIsStaticWaitingForCollision = false;
						if (!object->GetIsStatic())
							object->AddToMovingList();
					}
					break;
				}
				}
			}
			entity->id = 0;
			entity->type = CLEANUP_UNUSED;
			m_nCount--;
		}
	}
}

void
CMissionCleanup::Process()
{
	uint16 i;
	CPopulation::m_AllRandomPedsThisType = -1;
	nEnterCarRangeMultiplier = 1;
	nThreatReactionRangeMultiplier = 1;
	gIslandA = 0;
	gIslandB = 0;
	CPopulation::PedDensityMultiplier = 1.0f;
	CCarCtrl::CarDensityMultiplier = 1.0f;
	FindPlayerPed()->m_Wanted.m_fCrimeSensitivity = 1.0f;
	CRoadBlocks::ClearScriptRoadBlocks();
	CRouteNode::Initialise();
	if (!FindPlayerInfo()->m_pRemoteVehicle)
		TheCamera.Restore();
	TheCamera.SetWideScreenOff();
	CSpecialFX::bLiftCam = false;
	gClockEventWarning = 0;
	gClockWarningOn = 0;
	pTimeCycle->StopExtraColour(false);
	for (i = 0; i < MISSION_AUDIO_SLOTS; i++)
		DMAudio.ClearMissionAudio(i);
	CWeather::ReleaseWeather();
	for (i = 0; i < NUM_OF_SPECIAL_CHARS; i++)
		CStreaming::SetMissionDoesntRequireSpecialChar(i);
	CStreaming::ms_disableStreaming = false;
	if (CHud::m_ItemToFlash != ITEM_ARMOUR && CHud::m_ItemToFlash != ITEM_HEALTH)
		CHud::m_ItemToFlash = -1;
	CHud::SetHelpMessage(nil, false, false, true);
	CUserDisplay::OnscnTimer.m_bDisabled = false;
	CWorld::Players[0].m_pPed->m_Wanted.m_bIgnoredByCops = false;
	CWorld::Players[0].m_pPed->m_Wanted.m_bIgnoredByEveryone = false;
	CWorld::Players[0].MakePlayerSafe(false);
	CWorld::Players[0].m_pPed->m_nFadeDrunkenness = 1;
	CWorld::Players[0].m_pPed->m_nDrunkCountdown = 0;
	CPad::GetPad(0)->SetDrunkInputDelay(0);
	CWorld::Players[0].m_bDriveByAllowed = true;
	CPad::GetPad(0)->m_fLeftStickMultiplier = 1.0f;
	CPad::GetPad(0)->m_fRightStickMultiplier = 0.5f;
	DMAudio.ShutUpPlayerTalking(0);
	CTheScripts::StoreVehicleIndex = -1;
	CTheScripts::StoreVehicleWasRandom = true;
	CVehicle::bDisableRemoteDetonation = false;
	CVehicle::bDisableRemoteDetonationOnContact = false;
	CTheScripts::RiotIntensity = 0; // 3d9bfd
	CTheScripts::UpsideDownCars.Init();
	CTheScripts::StuckCars.Init();
	cleanup_entity_struct *entity = m_sEntities;
	for (i = 0; i < MAX_CLEANUP; i++, entity++) {
		if (entity->type == CLEANUP_UNUSED)
			continue;
		switch (entity->type) {
		case CLEANUP_CAR: {
			CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(entity->id);
			if (vehicle)
				CTheScripts::CleanUpThisVehicle(vehicle);
			break;
		}
		case CLEANUP_CHAR: {
			CPed *ped = CPools::GetPedPool()->GetAt(entity->id);
			if (ped)
				CTheScripts::CleanUpThisPed(ped);
			break;
		}
		case CLEANUP_OBJECT: {
			CObject *object = CPools::GetObjectPool()->GetAt(entity->id);
			if (object)
				CTheScripts::CleanUpThisObject(object);
			break;
		}
		}
		RemoveEntityFromList(entity->id, entity->type);
	}
	for (int i = 1; i < 4900; i++)
		if (CStreaming::IsMissionModel(i))
			CStreaming::SetMissionDoesntRequireModel(i);
}

void
CUpsideDownCarCheck::Init()
{
	for (uint16 i = 0; i < MAX_UPSIDEDOWN_CAR_CHECKS; i++) {
		m_sCars[i].m_nVehicleIndex = -1;
		m_sCars[i].m_nUpsideDownTimer = 0;
	}
}

bool
CUpsideDownCarCheck::IsCarUpsideDown(int32 id)
{
	CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(id);
	CVector up = vehicle->GetUp();
	if (up.z <= -0.97f && vehicle->GetMoveSpeed().Magnitude() < 0.01f && vehicle->GetTurnSpeed().Magnitude() < 0.02f)
		return true;
	return false;
}

void
CUpsideDownCarCheck::UpdateTimers()
{
	uint32 timeStep = CTimer::GetTimeStepInMilliseconds();
	for (uint16 i = 0; i < MAX_UPSIDEDOWN_CAR_CHECKS; i++) {
		CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(m_sCars[i].m_nVehicleIndex);
		if (vehicle) {
			if (IsCarUpsideDown(m_sCars[i].m_nVehicleIndex))
				m_sCars[i].m_nUpsideDownTimer += timeStep;
			else
				m_sCars[i].m_nUpsideDownTimer = 0;
		} else {
			m_sCars[i].m_nVehicleIndex = -1;
			m_sCars[i].m_nUpsideDownTimer = 0;
		}
	}
}

void
CUpsideDownCarCheck::AddCarToCheck(int32 id)
{
	uint16 index;
	//! GUESS: a loop without a body, probably a check of the debug version
	for (index = 0; index < MAX_UPSIDEDOWN_CAR_CHECKS;)
		index++;
	index = 0;
	while (index < MAX_UPSIDEDOWN_CAR_CHECKS && m_sCars[index].m_nVehicleIndex >= 0)
		index++;
	m_sCars[index].m_nVehicleIndex = id;
	m_sCars[index].m_nUpsideDownTimer = 0;
}

void
CUpsideDownCarCheck::RemoveCarFromCheck(int32 id)
{
	for (uint16 i = 0; i < MAX_UPSIDEDOWN_CAR_CHECKS; i++) {
		if (m_sCars[i].m_nVehicleIndex == id) {
			m_sCars[i].m_nVehicleIndex = -1;
			m_sCars[i].m_nUpsideDownTimer = 0;
		}
	}
}

bool
CUpsideDownCarCheck::HasCarBeenUpsideDownForAWhile(int32 id)
{
	for (uint16 i = 0; i < MAX_UPSIDEDOWN_CAR_CHECKS; i++)
		if (m_sCars[i].m_nVehicleIndex == id) {
			if (m_sCars[i].m_nUpsideDownTimer > 1000)
				return true;
			return false;
		}
	return false;
}

void
CStuckCarCheck::Init()
{
	for (uint16 i = 0; i < MAX_STUCK_CAR_CHECKS; i++) {
		float farAway = -5000.0f;
		m_sCars[i].m_nVehicleIndex = -1;
		m_sCars[i].m_vecPos = CVector(farAway, farAway, farAway);
		m_sCars[i].m_nLastCheck = -1;
		m_sCars[i].m_fRadius = 0.0f;
		m_sCars[i].m_nStuckTime = 0;
		m_sCars[i].m_bStuck = false;
	}
}

void
CStuckCarCheck::Process()
{
	uint32 timer = CTimer::GetTimeInMilliseconds();
	for (uint32 i = 0; i < MAX_STUCK_CAR_CHECKS; i++) {
		if (m_sCars[i].m_nVehicleIndex >= 0 && timer > m_sCars[i].m_nLastCheck + m_sCars[i].m_nStuckTime) {
			CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(m_sCars[i].m_nVehicleIndex);
			CVector diff;
			if (vehicle) {
				const CVector &pos = vehicle->GetPosition();
				diff = pos - m_sCars[i].m_vecPos;
				if (diff.Magnitude() < m_sCars[i].m_fRadius)
					m_sCars[i].m_bStuck = true;
				else
					m_sCars[i].m_bStuck = false;
				m_sCars[i].m_vecPos = pos;
				m_sCars[i].m_nLastCheck = timer;
			} else
				m_sCars[i].Reset();
		}
	}
}

void
CStuckCarCheck::AddCarToCheck(int32 id, float radius, uint32 time)
{
	CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(id);
	if (!vehicle)
		return;
	uint16 index = 0;
	while (index < MAX_STUCK_CAR_CHECKS)
		index++;
	index = 0;
	while (index < MAX_STUCK_CAR_CHECKS && m_sCars[index].m_nVehicleIndex >= 0)
		index++;
	m_sCars[index].m_nVehicleIndex = id;
	m_sCars[index].m_vecPos = vehicle->GetPosition();
	m_sCars[index].m_nLastCheck = CTimer::GetTimeInMilliseconds();
	m_sCars[index].m_fRadius = radius;
	m_sCars[index].m_nStuckTime = time;
	m_sCars[index].m_bStuck = false;
}

void
CStuckCarCheck::RemoveCarFromCheck(int32 id)
{
	for (uint16 i = 0; i < MAX_STUCK_CAR_CHECKS; i++)
		if (m_sCars[i].m_nVehicleIndex == id)
			m_sCars[i].Reset();
}

bool
CStuckCarCheck::HasCarBeenStuckForAWhile(int32 id)
{
	for (uint16 i = 0; i < MAX_STUCK_CAR_CHECKS; i++)
		if (m_sCars[i].m_nVehicleIndex == id) {
			if (m_sCars[i].m_bStuck)
				return true;
			return false;
		}
	return false;
}

int32
CRunningScript::CollectParameters(uint32 *pIp, int count, int32 *params)
{
	while (count--) {
		uint32 ip = *pIp;
		int32 type = CTheScripts::Read1UByteFromScript(pIp);
		switch (type) {
		case ARGUMENT_END: return count;
		case ARGUMENT_INT_ZERO: *params = 0; break;
		case ARGUMENT_FLOAT_ZERO: *(float *)params = 0.0f; break;
		case ARGUMENT_INT8: *params = CTheScripts::Read1ByteFromScript(pIp); break;
		case ARGUMENT_INT16: *params = CTheScripts::Read2BytesFromScript(pIp); break;
		case ARGUMENT_FLOAT_1BYTE: *params = CTheScripts::Read1UByteFromScript(pIp) << 24; break;
		case ARGUMENT_FLOAT_2BYTES: *params = CTheScripts::Read2UBytesFromScript(pIp) << 16; break;
		case ARGUMENT_FLOAT_3BYTES: {
			int32 low = CTheScripts::Read1UByteFromScript(pIp) << 8;
			*params = low | CTheScripts::Read2UBytesFromScript(pIp) << 16;
			break;
		}
		case ARGUMENT_INT32:
		case ARGUMENT_FLOAT: *params = CTheScripts::Read4BytesFromScript(pIp); break;
		default:
			*pIp = ip;
			*params = *GetPointerToScriptVariable(pIp, 0);
			break;
		}
		params++;
	}
	return 0;
}

int32
CRunningScript::CollectNextParameterWithoutIncreasingPC(uint32 ip)
{
	uint32 start = ip;
	int32 type = CTheScripts::Read1UByteFromScript(&ip);
	switch (type) {
	case ARGUMENT_INT_ZERO: return 0;
	case ARGUMENT_FLOAT_ZERO: {
		float zero = 0.0f;
		return *(int32 *)&zero;
	}
	case ARGUMENT_INT8: return CTheScripts::Read1ByteFromScript(&ip);
	case ARGUMENT_INT16: return CTheScripts::Read2BytesFromScript(&ip);
	case ARGUMENT_FLOAT_1BYTE: return CTheScripts::Read1UByteFromScript(&ip) << 24;
	case ARGUMENT_FLOAT_2BYTES: return CTheScripts::Read2UBytesFromScript(&ip) << 16;
	case ARGUMENT_FLOAT_3BYTES: {
		int32 low = CTheScripts::Read1UByteFromScript(&ip) << 8;
		return low | CTheScripts::Read2UBytesFromScript(&ip) << 16;
	}
	case ARGUMENT_INT32:
	case ARGUMENT_FLOAT: return CTheScripts::Read4BytesFromScript(&ip);
	}
	ip = start;
	return *GetPointerToScriptVariable(&ip, 0);
}

void
CRunningScript::StoreParameters(uint32 *pIp, int16 number)
{
	for (int i = 0; i < number; i++)
		*GetPointerToScriptVariable(pIp, 0) = ScriptParams[i];
}

// pointer to the variable whose description stands at *pIp
int32 *
GetPointerToScriptVariable(CRunningScript *script, uint32 *pIp, uint8 vartype)
{
	int32 type = CTheScripts::Read1UByteFromScript(pIp);
	if (type < ARGUMENT_GLOBAL) {
		int32 index;
		if (type < ARGUMENT_LOCAL_ARRAY) {
			if (type < ARGUMENT_LOCAL)
				index = type + (LOCAL_TIMERS_START - ARGUMENT_TIMER);
			else {
				int32 first = script->m_nLocalsPointer - ARGUMENT_LOCAL;
				index = type + first;
			}
		} else {
			int32 var = CTheScripts::Read1UByteFromScript(pIp);
			int32 element = var + script->m_nLocalsPointer;
			int32 size = CTheScripts::Read1UByteFromScript(pIp);
			element = script->m_anLocalVariables[element];
			if (element >= size)
				element = size - 1;
			int32 first = script->m_nLocalsPointer - ARGUMENT_LOCAL_ARRAY;
			index = type + first + element;
		}
		return &script->m_anLocalVariables[index];
	}
	int32 index = CTheScripts::Read1UByteFromScript(pIp);
	if (type < ARGUMENT_GLOBAL_ARRAY)
		index += (type - ARGUMENT_GLOBAL) << 8;
	else {
		int32 var = CTheScripts::Read1UByteFromScript(pIp);
		int32 element = var + script->m_nLocalsPointer;
		int32 size = CTheScripts::Read1UByteFromScript(pIp);
		element = script->m_anLocalVariables[element];
		if (element >= size)
			element = size - 1;
		index += ((type - ARGUMENT_GLOBAL_ARRAY) << 8) + element;
	}
	return (int32 *)&CTheScripts::ScriptSpace[index * 4];
}

int32 *
CRunningScript::GetPointerToScriptVariable(uint32 *pIp, uint8 type)
{
	return ::GetPointerToScriptVariable(this, pIp, type);
}

int32
CTheScripts::GetSaveVarIndex(int32 var)
{
	for (int32 i = 0; i < NumSavedVars; i++)
		if (SavedVarIndices[i] == var)
			return i;
	return -1;
}

void
CRunningScript::Init()
{
	sprintf(m_abScriptName, "id%02i", m_nId);
	prev = nil;
	next = nil;
	m_nIp = 0;
	for (uint16 i = 0; i < MAX_STACK_DEPTH; i++)
		m_anStack[i] = 0;
	m_nStackPointer = 0;
	m_nWakeTime = 0;
	m_bIsActive = false;
	m_bCondResult = false;
	m_bIsMissionScript = false;
	m_bSkipWakeTime = false;
	for (uint16 i = 0; i < LOCAL_TIMERS_START + NUM_TIMERS; i++)
		m_anLocalVariables[i] = 0;
	m_nLocalsPointer = 0;
	m_nAndOrState = ANDOR_NONE;
	m_bNotFlag = false;
	m_bDeatharrestEnabled = true;
	m_bDeatharrestExecuted = false;
	m_bMissionFlag = false;
}

void
CTheScripts::Shutdown()
{
	DebugPrintf("closing down the scripts\n");
	if (gScriptsFile != -1) {
		CFileMgr::CloseFile(gScriptsFile);
		gScriptsFile = -1;
	}
	uint8 *space = ScriptSpace;
	if (space) {
		cMainMemoryManager::Instance()->Free(space);
		FSDestroyedFlag = 0;
		OnAMissionFlag = 0;
		ScriptSpace = nil;
	}
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void *
AllocateNamed(uint32 size, const char *name)
{
	return cMainMemoryManager::Instance()->Allocate(size);
} // name ours; the name of the block is not used in the release

int32
CTheScripts::Init(bool loading)
{
	int i, j;
	int32 result = 0;
	DebugPrintf("CTheScripts::Init\n");
	pActiveScripts = pIdleScripts = nil;
	for (i = 0; i < MAX_NUM_SCRIPTS; i++) {
		ScriptsArray[i].Init();
		ScriptsArray[i].AddScriptToList(&pIdleScripts);
	}
	MissionCleanUp.Init();
	UpsideDownCars.Init();
	StuckCars.Init();
	StoreVehicleIndex = -1;
	StoreVehicleWasRandom = true;
	OnAMissionFlag = 0;
	LastMissionPassedTime = -1;
	FSDestroyedFlag = 0;
	for (i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		CollectiveArray[i].colIndex = -1;
		CollectiveArray[i].pedIndex = 0;
	}
	NextFreeCollectiveIndex = 0;
	LastRandomPedId = -1;
	for (i = 0; i < MAX_NUM_USED_OBJECTS; i++) {
		for (j = 0; j < USED_OBJECT_NAME_LENGTH; j++)
			UsedObjectArray[i].name[j] = 0;
		UsedObjectArray[i].index = 0;
	}
	NumberOfUsedObjects = 0;
	if (ScriptSpace)
		Shutdown();
	CFileMgr::SetDir("DATA");
	uintptr file = CFileMgr::OpenFile("main.scm", "rb");
	CFileMgr::Read(file, (char *)&MainScriptSize, sizeof(MainScriptSize));
	int32 missionScriptSize = 0;
	CFileMgr::Read(file, (char *)&missionScriptSize, sizeof(missionScriptSize));
	cSmallHeap::msInstance.InitialiseOnce();
	ScriptSpace = (uint8 *)AllocateNamed(MainScriptSize + missionScriptSize, "ScriptSpace");
	memset(ScriptSpace, 0, MainScriptSize + missionScriptSize);
	CFileMgr::Read(file, (char *)ScriptSpace, MainScriptSize);
	gScriptsFile = file;
	CFileMgr::SetDir("");
	ReadObjectNamesFromScript();
	UpdateObjectIndices();
	bUsingAMultiScriptFile = true;
	bAlreadyRunningAMissionScript = false;
	for (i = 0; i < MAX_NUM_MISSION_SCRIPTS; i++)
		MultiScriptArray[i] = 0;
	LargestMissionScriptSize = 0;
	NumberOfMissionScripts = 0;
	NumberOfExclusiveMissionScripts = 0;
	ReadMultiScriptFileOffsetsFromScript();
	FailCurrentMission = 0;
	CountdownToMakePlayerUnsafe = 0;
	bPlayerHasMetDebbieHarry = false; // 3d9c3c
	RiotIntensity = 0; // 3d9bfd
	bPlayerIsInTheStadium = false;
	DbgFlag = false;
	for (i = 0; i < MAX_NUM_SCRIPT_SPHERES; i++) {
		ScriptSphereArray[i].m_bInUse = false;
		ScriptSphereArray[i].m_Index = 1;
		ScriptSphereArray[i].m_Id = 0;
		ScriptSphereArray[i].m_vecCenter = CVector(0.0f, 0.0f, 0.0f);
		ScriptSphereArray[i].m_fRadius = 0.0f;
	}
	for (i = 0; i < MAX_NUM_INTRO_TEXT_LINES; i++) {
		IntroTextLines[i].m_fScaleX = 0.48f;
		IntroTextLines[i].m_fScaleY = 1.12f;
		IntroTextLines[i].m_sColor = CRGBA(225, 225, 225, 255);
		IntroTextLines[i].m_bJustify = false;
		IntroTextLines[i].m_bRightJustify = false;
		IntroTextLines[i].m_bCentered = false;
		IntroTextLines[i].m_bBackground = false;
		IntroTextLines[i].m_bBackgroundOnly = false;
		IntroTextLines[i].m_fWrapX = 182.0f;
		IntroTextLines[i].m_fCenterSize = 640.0f;
		IntroTextLines[i].m_sBackgroundColor = CRGBA(128, 128, 128, 128);
		IntroTextLines[i].m_bTextProportional = true;
		IntroTextLines[i].m_bTextBeforeFade = false;
		IntroTextLines[i].m_nFont = FONT_STANDARD;
		IntroTextLines[i].m_fAtX = 0.0f;
		IntroTextLines[i].m_fAtY = 0.0f;
		for (j = 0; j < SCRIPT_TEXT_MAX_LENGTH; j++)
			IntroTextLines[i].m_Text[j] = 0;
	}
	NumberOfIntroTextLinesThisFrame = 0;
	UseTextCommands = 0;
	for (i = 0; i < MAX_NUM_INTRO_RECTANGLES; i++) {
		IntroRectangles[i].m_bIsUsed = false;
		IntroRectangles[i].m_bBeforeFade = false;
		IntroRectangles[i].m_nTextureId = -1;
		IntroRectangles[i].m_sRect.left = 0.0f;
		IntroRectangles[i].m_sRect.bottom = 0.0f;
		IntroRectangles[i].m_sRect.right = 0.0f;
		IntroRectangles[i].m_sRect.top = 0.0f;
		IntroRectangles[i].m_sColor = CRGBA(255, 255, 255, 255);
	}
	NumberOfIntroRectanglesThisFrame = 0;
	for (i = 0; i < MAX_NUM_BUILDING_SWAPS; i++) {
		BuildingSwapArray[i].m_pBuilding = nil;
		BuildingSwapArray[i].m_nNewModel = -1;
		BuildingSwapArray[i].m_nOldModel = -1;
	}
	for (i = 0; i < MAX_NUM_INVISIBILITY_SETTINGS; i++)
		InvisibilitySettingArray[i] = nil;
	if (loading) {
		DebugPrintf("loaddata = true\n");
		result = GenericLoad();
	}
	gIslandA = 0;
	gIslandB = 0;
	return result;
}

void
CRunningScript::RemoveScriptFromList(CRunningScript **list)
{
	if (prev)
		prev->next = next;
	else
		*list = next;
	if (next)
		next->prev = prev;
}

void
CRunningScript::AddScriptToList(CRunningScript **list)
{
	next = *list;
	prev = nil;
	if (*list)
		(*list)->prev = this;
	*list = this;
}

CRunningScript *
CTheScripts::StartNewScript(int32 ip)
{
	CRunningScript *pNew = pIdleScripts;
	pNew->RemoveScriptFromList(&pIdleScripts);
	pNew->m_nId = NextProcessId++;
	pNew->Init();
	pNew->SetIP(ip);
	pNew->AddScriptToList(&pActiveScripts);
	pNew->m_bIsActive = true;
	return pNew;
}

void
CTheScripts::Process()
{
	uint16 i, j;
	if (!ScriptSpace)
		return;
	uint32 timeStep = CTimer::GetTimeStepInMilliseconds();
	UpsideDownCars.UpdateTimers();
	StuckCars.Process();
	MissionCleanUp.CheckIfCollisionHasLoadedForMissionObjects();
	DrawScriptSpheres();
	if (FailCurrentMission)
		--FailCurrentMission;
	if (UseTextCommands) {
		for (i = 0; i < MAX_NUM_INTRO_TEXT_LINES; i++) {
			IntroTextLines[i].m_fScaleX = 0.48f;
			IntroTextLines[i].m_fScaleY = 1.12f;
			IntroTextLines[i].m_sColor = CRGBA(225, 225, 225, 255);
			IntroTextLines[i].m_bJustify = false;
			IntroTextLines[i].m_bRightJustify = false;
			IntroTextLines[i].m_bCentered = false;
			IntroTextLines[i].m_bBackground = false;
			IntroTextLines[i].m_bBackgroundOnly = false;
			IntroTextLines[i].m_fWrapX = 182.0f;
			IntroTextLines[i].m_fCenterSize = 640.0f;
			IntroTextLines[i].m_sBackgroundColor = CRGBA(128, 128, 128, 128);
			IntroTextLines[i].m_bTextProportional = true;
			IntroTextLines[i].m_bTextBeforeFade = false;
			IntroTextLines[i].m_nFont = FONT_STANDARD;
			IntroTextLines[i].m_fAtX = 0.0f;
			IntroTextLines[i].m_fAtY = 0.0f;
			for (j = 0; j < SCRIPT_TEXT_MAX_LENGTH; j++)
				IntroTextLines[i].m_Text[j] = 0;
		}
		NumberOfIntroTextLinesThisFrame = 0;
		for (i = 0; i < MAX_NUM_INTRO_RECTANGLES; i++) {
			IntroRectangles[i].m_bIsUsed = false;
			IntroRectangles[i].m_bBeforeFade = false;
		}
		NumberOfIntroRectanglesThisFrame = 0;
		if (UseTextCommands == 1)
			UseTextCommands = 0;
	}
	gbPrintRequests = true;
	CRunningScript *script = pActiveScripts;
	while (script != nil) {
		CRunningScript *next = script->GetNext();
		script->UpdateTimers(timeStep);
		script->Process();
		script = next;
		if (script && !script->m_bIsActive)
			script = nil;
	}
	gbPrintRequests = false;
	for (cSList<tScriptCorona>::iterator it = mCoronas.begin(); it != mCoronas.end(); ++it) {
		tScriptCorona *corona = *it;
		CCoronas::RegisterCorona((uintptr)corona, corona->r, corona->g, corona->b, 255,
			CVector(corona->x, corona->y, corona->z), -corona->size, 450.0f, corona->type, corona->flare, 1, 0, 0, 0.0f,
			false, 1.5f);
	}
	DbgFlag = false;
}

CRunningScript *
CTheScripts::StartTestScript()
{
	return StartNewScript(0);
}

bool
CTheScripts::IsPlayerOnAMission()
{
	if (OnAMissionFlag && *(int32 *)&ScriptSpace[OnAMissionFlag] == 1)
		return true;
	return false;
}

void
CRunningScript::Process()
{
	CTheScripts::pCurrent = this;
	if (m_bIsMissionScript)
		DoDeatharrestCheck();
	if (m_bMissionFlag && CTheScripts::FailCurrentMission == 1 && m_nStackPointer == 1)
		m_nIp = m_anStack[--m_nStackPointer];
	if (CTimer::GetTimeInMilliseconds() >= m_nWakeTime) {
		while (!ProcessOneCommand())
			;
		return;
	}
	if (m_bSkipWakeTime && Pads[0].GetCrossJustDown_()) {
		m_nWakeTime = 0;
		for (int16 i = 0; i < NUMBIGMESSAGES; i++)
			if (CMessages::BIGMessages[i].m_Stack[0].m_pText)
				CMessages::BIGMessages[i].m_Stack[0].m_nStartTime = 0;
		if (CMessages::BriefMessages[0].m_pText)
			CMessages::BriefMessages[0].m_nStartTime = 0;
	}
}

PC_ONLY(void ScriptRuns(uint32 ip);) // TestActivity.cpp: which commands have run
int8
CRunningScript::ProcessOneCommand()
{
	PC_ONLY(ScriptRuns(m_nIp);)
	int32 command = CTheScripts::Read2BytesFromScript(&m_nIp);
	if (command & 0x8000)
		m_bNotFlag = true;
	else
		m_bNotFlag = false;
	command &= 0x7FFF;
	int8 retval = -1;
	if (command >= 0 && command < 100)
		retval = ProcessCommands0To99(command);
	else if (command < 200)
		retval = ProcessCommands100To199(command);
	else if (command < 305)
		retval = ProcessCommands200To299(command);
	else if (command < 405)
		retval = ProcessCommands300To399(command);
	else if (command < 505)
		retval = ProcessCommands400To499(command);
	else if (command < 605)
		retval = ProcessCommands500To599(command);
	else if (command < 705)
		retval = ProcessCommands600To699(command);
	else if (command < 805)
		retval = ProcessCommands700To799(command);
	else if (command < 905)
		retval = ProcessCommands800To899(command);
	else if (command < 1005)
		retval = ProcessCommands900To999(command);
	else if (command < 1105)
		retval = ProcessCommands1000To1099(command);
	else if (command < 1205)
		retval = ProcessCommands1100To1199(command);
	else if (command < 1305)
		retval = ProcessCommands1200To1299(command);
	else if (command < 1405)
		retval = ProcessCommands1300To1399(command);
	else if (command < 1497)
		retval = ProcessCommands1400To1499(command);
	else if (command < 1600)
		retval = ProcessCommands1500To1599(command);
	else if (command < 1700)
		retval = ProcessCommands1600To1699(command);
	return retval;
}

//@@0
int8
CRunningScript::ProcessCommands0To99(int32 command)
{
	int32 *ptr;
	int32 index;
	CVector pos;
	CPlayerInfo *pPlayer;
	switch (command) {
	case COMMAND_WAIT:
		CollectParameters(&m_nIp, 1);
		m_nWakeTime = ScriptParams[0] + CTimer::GetTimeInMilliseconds();
		m_bSkipWakeTime = false;
		return 1;
	case COMMAND_GOTO:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] < 0)
			SetIP(CTheScripts::MainScriptSize - ScriptParams[0]);
		else
			SetIP(ScriptParams[0]);
		return 0;
	case COMMAND_SHAKE_CAM:
		CollectParameters(&m_nIp, 1);
		CamShakeNoPos(&TheCamera, ScriptParams[0] / 1000.0f);
		return 0;
	case COMMAND_NOP: return 0;
	case COMMAND_SET_VAR_INT:
	case COMMAND_SET_VAR_FLOAT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		*ptr = ScriptParams[0];
		return 0;
	}
	case COMMAND_SET_LVAR_INT:
	case COMMAND_SET_LVAR_FLOAT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		*ptr = ScriptParams[0];
		return 0;
	}
	case COMMAND_ADD_VAL_TO_INT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		*ptr += ScriptParams[0];
		return 0;
	}
	case COMMAND_ADD_VAL_TO_FLOAT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		*(float *)ptr += GET_FLOAT_PARAM(0);
		return 0;
	}
	case COMMAND_ADD_VAL_TO_INT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		*ptr += ScriptParams[0];
		return 0;
	}
	case COMMAND_ADD_VAL_TO_FLOAT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		*(float *)ptr += GET_FLOAT_PARAM(0);
		return 0;
	}
	case COMMAND_SUB_VAL_FROM_INT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		*ptr -= ScriptParams[0];
		return 0;
	}
	case COMMAND_SUB_VAL_FROM_FLOAT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		*(float *)ptr -= GET_FLOAT_PARAM(0);
		return 0;
	}
	case COMMAND_SUB_VAL_FROM_INT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		*ptr -= ScriptParams[0];
		return 0;
	}
	case COMMAND_SUB_VAL_FROM_FLOAT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		*(float *)ptr -= GET_FLOAT_PARAM(0);
		return 0;
	}
	case COMMAND_MULT_INT_VAR_BY_VAL: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		*ptr *= ScriptParams[0];
		return 0;
	}
	case COMMAND_MULT_FLOAT_VAR_BY_VAL: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		*(float *)ptr *= GET_FLOAT_PARAM(0);
		return 0;
	}
	case COMMAND_MULT_INT_LVAR_BY_VAL: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		*ptr *= ScriptParams[0];
		return 0;
	}
	case COMMAND_MULT_FLOAT_LVAR_BY_VAL: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		*(float *)ptr *= GET_FLOAT_PARAM(0);
		return 0;
	}
	case COMMAND_DIV_INT_VAR_BY_VAL: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		*ptr /= ScriptParams[0];
		return 0;
	}
	case COMMAND_DIV_FLOAT_VAR_BY_VAL: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		*(float *)ptr /= GET_FLOAT_PARAM(0);
		return 0;
	}
	case COMMAND_DIV_INT_LVAR_BY_VAL: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		*ptr /= ScriptParams[0];
		return 0;
	}
	case COMMAND_DIV_FLOAT_LVAR_BY_VAL: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		*(float *)ptr /= GET_FLOAT_PARAM(0);
		return 0;
	}
	case COMMAND_IS_INT_VAR_GREATER_THAN_NUMBER: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*ptr > ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_GREATER_THAN_NUMBER: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*ptr > ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_NUMBER_GREATER_THAN_INT_VAR: {
		CollectParameters(&m_nIp, 1);
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(ScriptParams[0] > *ptr);
		return 0;
	}
	case COMMAND_IS_NUMBER_GREATER_THAN_INT_LVAR: {
		CollectParameters(&m_nIp, 1);
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(ScriptParams[0] > *ptr);
		return 0;
	}
	case COMMAND_IS_INT_VAR_GREATER_THAN_INT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(*ptr > *ptr2);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_GREATER_THAN_INT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*ptr > *ptr2);
		return 0;
	}
	case COMMAND_IS_INT_VAR_GREATER_THAN_INT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*ptr > *ptr2);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_GREATER_THAN_INT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(*ptr > *ptr2);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_GREATER_THAN_NUMBER: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag((*(float *)ptr > GET_FLOAT_PARAM(0)) != false);
		return 0;
	}
	case COMMAND_IS_FLOAT_LVAR_GREATER_THAN_NUMBER: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag((*(float *)ptr > GET_FLOAT_PARAM(0)) != false);
		return 0;
	}
	case COMMAND_IS_NUMBER_GREATER_THAN_FLOAT_VAR: {
		CollectParameters(&m_nIp, 1);
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag((GET_FLOAT_PARAM(0) > *(float *)ptr) != false);
		return 0;
	}
	case COMMAND_IS_NUMBER_GREATER_THAN_FLOAT_LVAR: {
		CollectParameters(&m_nIp, 1);
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag((GET_FLOAT_PARAM(0) > *(float *)ptr) != false);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_GREATER_THAN_FLOAT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag((*(float *)ptr > *(float *)ptr2) != false);
		return 0;
	}
	case COMMAND_IS_FLOAT_LVAR_GREATER_THAN_FLOAT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag((*(float *)ptr > *(float *)ptr2) != false);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_GREATER_THAN_FLOAT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag((*(float *)ptr > *(float *)ptr2) != false);
		return 0;
	}
	case COMMAND_IS_FLOAT_LVAR_GREATER_THAN_FLOAT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag((*(float *)ptr > *(float *)ptr2) != false);
		return 0;
	}
	case COMMAND_IS_INT_VAR_GREATER_OR_EQUAL_TO_NUMBER: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*ptr >= ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_GREATER_OR_EQUAL_TO_NUMBER: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*ptr >= ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_INT_VAR: {
		CollectParameters(&m_nIp, 1);
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(ScriptParams[0] >= *ptr);
		return 0;
	}
	case COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_INT_LVAR: {
		CollectParameters(&m_nIp, 1);
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(ScriptParams[0] >= *ptr);
		return 0;
	}
	case COMMAND_IS_INT_VAR_GREATER_OR_EQUAL_TO_INT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(*ptr >= *ptr2);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_GREATER_OR_EQUAL_TO_INT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*ptr >= *ptr2);
		return 0;
	}
	case COMMAND_IS_INT_VAR_GREATER_OR_EQUAL_TO_INT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*ptr >= *ptr2);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_GREATER_OR_EQUAL_TO_INT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(*ptr >= *ptr2);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_GREATER_OR_EQUAL_TO_NUMBER: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag((*(float *)ptr >= GET_FLOAT_PARAM(0)) != false);
		return 0;
	}
	case COMMAND_IS_FLOAT_LVAR_GREATER_OR_EQUAL_TO_NUMBER: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag((*(float *)ptr >= GET_FLOAT_PARAM(0)) != false);
		return 0;
	}
	case COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_FLOAT_VAR: {
		CollectParameters(&m_nIp, 1);
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag((GET_FLOAT_PARAM(0) >= *(float *)ptr) != false);
		return 0;
	}
	case COMMAND_IS_NUMBER_GREATER_OR_EQUAL_TO_FLOAT_LVAR: {
		CollectParameters(&m_nIp, 1);
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag((GET_FLOAT_PARAM(0) >= *(float *)ptr) != false);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_GREATER_OR_EQUAL_TO_FLOAT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag((*(float *)ptr >= *(float *)ptr2) != false);
		return 0;
	}
	case COMMAND_IS_FLOAT_LVAR_GREATER_OR_EQUAL_TO_FLOAT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag((*(float *)ptr >= *(float *)ptr2) != false);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_GREATER_OR_EQUAL_TO_FLOAT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag((*(float *)ptr >= *(float *)ptr2) != false);
		return 0;
	}
	case COMMAND_IS_FLOAT_LVAR_GREATER_OR_EQUAL_TO_FLOAT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag((*(float *)ptr >= *(float *)ptr2) != false);
		return 0;
	}
	case COMMAND_IS_INT_VAR_EQUAL_TO_NUMBER: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*ptr == ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_EQUAL_TO_NUMBER: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(*ptr == ScriptParams[0]);
		return 0;
	}
	case COMMAND_IS_INT_VAR_EQUAL_TO_INT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag(*ptr == *ptr2);
		return 0;
	}
	case COMMAND_IS_INT_LVAR_EQUAL_TO_INT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*ptr == *ptr2);
		return 0;
	}
	case COMMAND_IS_INT_VAR_EQUAL_TO_INT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag(*ptr == *ptr2);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_EQUAL_TO_NUMBER: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag((*(float *)ptr == GET_FLOAT_PARAM(0)) != false);
		return 0;
	}
	case COMMAND_IS_FLOAT_LVAR_EQUAL_TO_NUMBER: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag((*(float *)ptr == GET_FLOAT_PARAM(0)) != false);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_EQUAL_TO_FLOAT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		UpdateCompareFlag((*(float *)ptr == *(float *)ptr2) != false);
		return 0;
	}
	case COMMAND_IS_FLOAT_LVAR_EQUAL_TO_FLOAT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag((*(float *)ptr == *(float *)ptr2) != false);
		return 0;
	}
	case COMMAND_IS_FLOAT_VAR_EQUAL_TO_FLOAT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		int32 *ptr2 = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		UpdateCompareFlag((*(float *)ptr == *(float *)ptr2) != false);
		return 0;
	}
	case COMMAND_GOTO_IF_TRUE:
		CollectParameters(&m_nIp, 1);
		if (m_bCondResult)
			if (ScriptParams[0] < 0)
				SetIP(CTheScripts::MainScriptSize - ScriptParams[0]);
			else
				SetIP(ScriptParams[0]);
		return 0;
	case COMMAND_GOTO_IF_FALSE:
		CollectParameters(&m_nIp, 1);
		if (!m_bCondResult)
			if (ScriptParams[0] < 0)
				SetIP(CTheScripts::MainScriptSize - ScriptParams[0]);
			else
				SetIP(ScriptParams[0]);
		return 0;
	case COMMAND_TERMINATE_THIS_SCRIPT:
		if (m_bMissionFlag)
			CTheScripts::bAlreadyRunningAMissionScript = false;
		RemoveScriptFromList(&CTheScripts::pActiveScripts);
		AddScriptToList(&CTheScripts::pIdleScripts);
		m_bIsActive = false;
		return 1;
	case COMMAND_START_NEW_SCRIPT: {
		CollectParameters(&m_nIp, 1);
		int32 ip; //! @bug never set for a label of a mission script (below 0)
		if (ScriptParams[0] >= 0)
			ip = ScriptParams[0];
		CRunningScript *pNew = CTheScripts::StartNewScript(ip);
		CollectParameters(&m_nIp, NUM_LOCAL_VARS, pNew->m_anLocalVariables);
		return 0;
	}
	case COMMAND_GOSUB:
		CollectParameters(&m_nIp, 1);
		m_anStack[m_nStackPointer++] = m_nIp;
		if (ScriptParams[0] < 0)
			SetIP(CTheScripts::MainScriptSize - ScriptParams[0]);
		else
			SetIP(ScriptParams[0]);
		return 0;
	case COMMAND_RETURN: ReturnFromGosubOrFunction(); return 0;
	case COMMAND_LINE: CollectParameters(&m_nIp, 6); return 0;
	case COMMAND_CREATE_PLAYER: {
		CollectParameters(&m_nIp, 4);
		index = ScriptParams[0];
		debug("&&&&&&&&&&&&&Creating player: %d\n", index);
		if (!CStreaming::HasModelLoaded(MI_PLAYER)) {
			CStreaming::RequestSpecialModel(MI_PLAYER, "player", STREAMFLAGS_DONT_REMOVE | STREAMFLAGS_DEPENDENCY);
			CStreaming::LoadAllRequestedModels(false);
		}
		CPlayerPed::SetupPlayerPed(index);
		CWorld::Players[index].m_pPed->CharCreatedBy = MISSION_CHAR;
		CPlayerPed::DeactivatePlayerPed(index);
		float x = GET_FLOAT_PARAM(1);
		float y = GET_FLOAT_PARAM(2);
		float z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		z += CWorld::Players[index].m_pPed->GetDistanceFromCentreOfMassToBaseOfModel();
		CWorld::Players[index].m_pPed->SetPosition(x, y, z);
		CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), CWorld::Players[index].m_pPed);
		CPlayerPed::ReactivatePlayerPed(index);
		ScriptParams[0] = index;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_GET_PLAYER_COORDINATES: {
		CollectParameters(&m_nIp, 1);
		index = ScriptParams[0];
		if (CWorld::Players[index].m_pPed->bInVehicle && CWorld::Players[index].m_pPed->m_pMyVehicle)
			pos = CWorld::Players[index].m_pPed->m_pMyVehicle->GetPosition();
		else
			pos = CWorld::Players[index].m_pPed->GetPosition();
		SET_VECTOR_PARAM(0, pos);
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_SET_PLAYER_COORDINATES: {
		CollectParameters(&m_nIp, 4);
		pos.x = GET_FLOAT_PARAM(1);
		pos.y = GET_FLOAT_PARAM(2);
		pos.z = GET_FLOAT_PARAM(3);
		index = ScriptParams[0];
		if (pos.z <= MAP_Z_LOW_LIMIT)
			pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
		if (CWorld::Players[index].m_pPed->bInVehicle && CWorld::Players[index].m_pPed->m_pMyVehicle) {
			pos.z += CWorld::Players[index].m_pPed->m_pMyVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
			if (CWorld::Players[index].m_pPed->m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BOAT) {
				CWorld::Players[index].m_pPed->m_pMyVehicle->Teleport(pos);
				CTheScripts::ClearSpaceForMissionEntity(pos, CWorld::Players[index].m_pPed->m_pMyVehicle);
			} else if (CWorld::Players[index].m_pPed->m_pMyVehicle->GetVehicleType() == VEHICLE_TYPE_BIKE) {
				CWorld::Players[index].m_pPed->m_pMyVehicle->Teleport(pos);
				CTheScripts::ClearSpaceForMissionEntity(pos, CWorld::Players[index].m_pPed->m_pMyVehicle);
			} else {
				CWorld::Players[index].m_pPed->m_pMyVehicle->Teleport(pos);
				CTheScripts::ClearSpaceForMissionEntity(pos, CWorld::Players[index].m_pPed->m_pMyVehicle);
			}
		} else {
			pos.z += CWorld::Players[index].m_pPed->GetDistanceFromCentreOfMassToBaseOfModel();
			CVector vOldPos = CWorld::Players[index].m_pPed->GetPosition();
			CWorld::Players[index].m_pPed->Teleport(pos);
			CTheScripts::ClearSpaceForMissionEntity(pos, CWorld::Players[index].m_pPed);
			CPlayerPed *ped = CWorld::Players[index].m_pPed;
			if (ped) {
				for (int i = 0; i < ped->m_numNearPeds; i++) {
					CPed *pTestedPed = ped->m_nearPeds[i];
					if (!pTestedPed || !IsPedPointerValid(pTestedPed))
						continue;
					if (pTestedPed->m_pedInObjective == ped &&
						pTestedPed->m_objective == OBJECTIVE_FOLLOW_CHAR_IN_FORMATION && !pTestedPed->bIsFrozen) {
						CVector vFollowerPos = pTestedPed->GetFormationPosition();
						CTheScripts::ClearSpaceForMissionEntity(vFollowerPos, pTestedPed);
						bool bFound = false;
						float groundZ = 1.0f +
							CWorld::FindGroundZFor3DCoord(
								vFollowerPos.x, vFollowerPos.y, vFollowerPos.z + 1.0f, &bFound);
						if (bFound) {
							vFollowerPos.z = groundZ;
							if (CWorld::GetIsLineOfSightClear(
									vFollowerPos, ped->GetPosition(), true, false, false, true, false, false)) {
								pTestedPed->Teleport(vFollowerPos);
							}
						}
					} else if (pTestedPed->m_leader == ped && !pTestedPed->bIsFrozen) {
						CVector vFollowerPos;
						if (pTestedPed->m_pedFormation == FORMATION_UNDEFINED)
							vFollowerPos = ped->GetPosition() + pTestedPed->GetPosition() - vOldPos;
						else
							vFollowerPos = pTestedPed->GetFormationPosition();
						CTheScripts::ClearSpaceForMissionEntity(vFollowerPos, pTestedPed);
						bool bFound = false;
						float groundZ = 1.0f +
							CWorld::FindGroundZFor3DCoord(
								vFollowerPos.x, vFollowerPos.y, vFollowerPos.z + 1.0f, &bFound);
						if (bFound) {
							vFollowerPos.z = groundZ;
							if (CWorld::GetIsLineOfSightClear(
									vFollowerPos, ped->GetPosition(), true, false, false, true, false, false)) {
								pTestedPed->Teleport(vFollowerPos);
							}
						}
					}
				}
			}
		}
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_AREA_2D: {
		CollectParameters(&m_nIp, 6);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (pPlayer->m_pPed->bInVehicle && pPlayer->m_pPed->m_pMyVehicle) {
			if (pPlayer->m_pPed->m_pMyVehicle->IsWithinArea(
					GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4)))
				UpdateCompareFlag(true);
			else
				UpdateCompareFlag(false);
		} else {
			if (pPlayer->m_pPed->IsWithinArea(
					GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4)))
				UpdateCompareFlag(true);
			else
				UpdateCompareFlag(false);
		}
		if (ScriptParams[5])
			CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
				GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4), MAP_Z_LOW_LIMIT);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_AREA_3D: {
		CollectParameters(&m_nIp, 8);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (pPlayer->m_pPed->bInVehicle && pPlayer->m_pPed->m_pMyVehicle) {
			if (pPlayer->m_pPed->m_pMyVehicle->IsWithinArea(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3),
					GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), GET_FLOAT_PARAM(6)))
				UpdateCompareFlag(true);
			else
				UpdateCompareFlag(false);
		} else {
			if (pPlayer->m_pPed->IsWithinArea(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3),
					GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), GET_FLOAT_PARAM(6)))
				UpdateCompareFlag(true);
			else
				UpdateCompareFlag(false);
		}
		if (ScriptParams[7])
			CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
				GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), (GET_FLOAT_PARAM(3) + GET_FLOAT_PARAM(6)) / 2.0f);
		return 0;
	}
	case COMMAND_ADD_INT_VAR_TO_INT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr += *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_ADD_FLOAT_VAR_TO_FLOAT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr += *(float *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_ADD_INT_LVAR_TO_INT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr += *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_ADD_FLOAT_LVAR_TO_FLOAT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr += *(float *)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_ADD_INT_VAR_TO_INT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr += *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_ADD_FLOAT_VAR_TO_FLOAT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr += *(float *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_ADD_INT_LVAR_TO_INT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr += *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_ADD_FLOAT_LVAR_TO_FLOAT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr += *(float *)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_SUB_INT_VAR_FROM_INT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr -= *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_SUB_FLOAT_VAR_FROM_FLOAT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr -= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_SUB_INT_LVAR_FROM_INT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr -= *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_SUB_FLOAT_LVAR_FROM_FLOAT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr -= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	return -1;
}
//@@end 0
//@@100
int8
CRunningScript::ProcessCommands100To199(int32 command)
{
	CPed *pPed;
	CVehicle *pVehicle;
	CVector pos;
	float x, y, z;
	int32 *ptr;
	uint16 *text;
	bool bResult;
	switch (command) {
	case COMMAND_SUB_INT_VAR_FROM_INT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr -= *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_SUB_FLOAT_VAR_FROM_FLOAT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr -= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_SUB_INT_LVAR_FROM_INT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr -= *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_SUB_FLOAT_LVAR_FROM_FLOAT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr -= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_MULT_INT_VAR_BY_INT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr *= *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_MULT_FLOAT_VAR_BY_FLOAT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr *= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_MULT_INT_LVAR_BY_INT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr *= *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_MULT_FLOAT_LVAR_BY_FLOAT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr *= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_MULT_INT_VAR_BY_INT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr *= *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_MULT_FLOAT_VAR_BY_FLOAT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr *= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_MULT_INT_LVAR_BY_INT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr *= *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_MULT_FLOAT_LVAR_BY_FLOAT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr *= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_DIV_INT_VAR_BY_INT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr /= *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_DIV_FLOAT_VAR_BY_FLOAT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr /= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_DIV_INT_LVAR_BY_INT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr /= *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_DIV_FLOAT_LVAR_BY_FLOAT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr /= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_DIV_INT_VAR_BY_INT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr /= *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_DIV_FLOAT_VAR_BY_FLOAT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr /= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	case COMMAND_DIV_INT_LVAR_BY_INT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr /= *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_DIV_FLOAT_LVAR_BY_FLOAT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr /= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	case COMMAND_ADD_TIMED_VAL_TO_FLOAT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		*(float *)ptr += GET_FLOAT_PARAM(0) * CTimer::GetTimeStep();
		return 0;
	}
	case COMMAND_ADD_TIMED_VAL_TO_FLOAT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		*(float *)ptr += GET_FLOAT_PARAM(0) * CTimer::GetTimeStep();
		return 0;
	}
	case COMMAND_ADD_TIMED_FLOAT_VAR_TO_FLOAT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr += *(float *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) * CTimer::GetTimeStep();
		return 0;
	case COMMAND_ADD_TIMED_FLOAT_LVAR_TO_FLOAT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr += *(float *)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL) * CTimer::GetTimeStep();
		return 0;
	case COMMAND_ADD_TIMED_FLOAT_VAR_TO_FLOAT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr += *(float *)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL) * CTimer::GetTimeStep();
		return 0;
	case COMMAND_ADD_TIMED_FLOAT_LVAR_TO_FLOAT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr += *(float *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) * CTimer::GetTimeStep();
		return 0;
	case COMMAND_SUB_TIMED_VAL_FROM_FLOAT_VAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CollectParameters(&m_nIp, 1);
		*(float *)ptr -= GET_FLOAT_PARAM(0) * CTimer::GetTimeStep();
		return 0;
	}
	case COMMAND_SUB_TIMED_VAL_FROM_FLOAT_LVAR: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		CollectParameters(&m_nIp, 1);
		*(float *)ptr -= GET_FLOAT_PARAM(0) * CTimer::GetTimeStep();
		return 0;
	}
	case COMMAND_SUB_TIMED_FLOAT_VAR_FROM_FLOAT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr -= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) * CTimer::GetTimeStep();
		return 0;
	case COMMAND_SUB_TIMED_FLOAT_LVAR_FROM_FLOAT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr -= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL) * CTimer::GetTimeStep();
		return 0;
	case COMMAND_SUB_TIMED_FLOAT_VAR_FROM_FLOAT_LVAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr -= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL) * CTimer::GetTimeStep();
		return 0;
	case COMMAND_SUB_TIMED_FLOAT_LVAR_FROM_FLOAT_VAR:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr -= *(float *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL) * CTimer::GetTimeStep();
		return 0;
	case COMMAND_SET_VAR_INT_TO_VAR_INT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_SET_LVAR_INT_TO_LVAR_INT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_SET_VAR_FLOAT_TO_VAR_FLOAT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_SET_LVAR_FLOAT_TO_LVAR_FLOAT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_SET_VAR_FLOAT_TO_LVAR_FLOAT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_SET_VAR_INT_TO_LVAR_INT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_SET_LVAR_FLOAT_TO_VAR_FLOAT:
	case COMMAND_SET_LVAR_INT_TO_VAR_INT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_CSET_VAR_INT_TO_VAR_FLOAT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = *(float *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_CSET_VAR_FLOAT_TO_VAR_INT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr = *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_CSET_LVAR_INT_TO_VAR_FLOAT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = *(float *)GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_CSET_LVAR_FLOAT_TO_VAR_INT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr = *GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		return 0;
	}
	case COMMAND_CSET_VAR_INT_TO_LVAR_FLOAT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = *(float *)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_CSET_VAR_FLOAT_TO_LVAR_INT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr = *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_CSET_LVAR_INT_TO_LVAR_FLOAT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = *(float *)GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_CSET_LVAR_FLOAT_TO_LVAR_INT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr = *GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		return 0;
	}
	case COMMAND_ABS_VAR_INT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = Abs(*ptr);
		return 0;
	}
	case COMMAND_ABS_LVAR_INT: {
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*ptr = Abs(*ptr);
		return 0;
	}
	case COMMAND_ABS_VAR_FLOAT:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*(float *)ptr = Abs(*(float *)ptr);
		return 0;
	case COMMAND_ABS_LVAR_FLOAT:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_LOCAL);
		*(float *)ptr = Abs(*(float *)ptr);
		return 0;
	case COMMAND_GENERATE_RANDOM_FLOAT:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		CGeneral::GetRandomNumber();
		CGeneral::GetRandomNumber();
		CGeneral::GetRandomNumber(); // to make it EXTRA random
		*(float *)ptr = CGeneral::GetRandomNumber() / 65536.0f;
		return 0;
	case COMMAND_GENERATE_RANDOM_INT:
		ptr = GetPointerToScriptVariable(&m_nIp, VAR_GLOBAL);
		*ptr = CGeneral::GetRandomNumber();
		return 0;
	case COMMAND_CREATE_CHAR: {
		CollectParameters(&m_nIp, 5);
		switch (ScriptParams[1]) {
		case MI_COP:
			if (ScriptParams[0] == PEDTYPE_COP)
				ScriptParams[1] = COP_STREET;
			break;
		case MI_SWAT:
			if (ScriptParams[0] == PEDTYPE_COP)
				ScriptParams[1] = COP_SWAT;
			break;
		case MI_FBI:
			if (ScriptParams[0] == PEDTYPE_COP)
				ScriptParams[1] = COP_FBI;
			break;
		case MI_ARMY:
			if (ScriptParams[0] == PEDTYPE_COP)
				ScriptParams[1] = COP_ARMY;
			break;
		case MI_MEDIC:
			if (ScriptParams[0] == PEDTYPE_EMERGENCY)
				ScriptParams[1] = PEDTYPE_EMERGENCY;
			break;
		case MI_FIREMAN:
			if (ScriptParams[0] == PEDTYPE_FIREMAN)
				ScriptParams[1] = PEDTYPE_FIREMAN;
			break;
		default: break;
		}
		if (ScriptParams[0] == PEDTYPE_COP)
			pPed = new CCopPed((eCopType)ScriptParams[1]);
		else if (ScriptParams[0] == PEDTYPE_EMERGENCY || ScriptParams[0] == PEDTYPE_FIREMAN)
			pPed = new CEmergencyPed(ScriptParams[1]);
		else
			pPed = new CCivilianPed((ePedType)ScriptParams[0], ScriptParams[1]);
		pPed->CharCreatedBy = MISSION_CHAR;
		pPed->bRespondsToThreats = false;
		pPed->bAllowMedicsToReviveMe = false;
		pPed->bIsPlayerFriend = false;
		x = GET_FLOAT_PARAM(2);
		y = GET_FLOAT_PARAM(3);
		z = GET_FLOAT_PARAM(4);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		z += 1.0f;
		pos = CVector(x, y, z);
		pPed->SetPosition(pos);
		pPed->SetOrientation(0.0f, 0.0f, 0.0f);
		CTheScripts::ClearSpaceForMissionEntity(pos, pPed);
		if (m_bIsMissionScript)
			pPed->bIsStaticWaitingForCollision = true;
		CWorld::Add(pPed);
		pPed->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
		CPopulation::ms_nTotalMissionPeds++;
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
		StoreParameters(&m_nIp, 1);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_DELETE_CHAR: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CTheScripts::RemoveThisPed(pPed);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_CHAR_WANDER_DIR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->ClearAll();
		int32 path;
		if (ScriptParams[1] < 0 || ScriptParams[1] > 7)
			path = CGeneral::GetRandomNumberInRange(0, 7);
		else
			path = ScriptParams[1];
		pPed->SetWanderPath(path);
		return 0;
	}
	case COMMAND_CHAR_FOLLOW_PATH: {
		CollectParameters(&m_nIp, 6);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed->m_nPedState == PED_ATTACK || pPed->m_nPedState == PED_FIGHT || !pPed->IsPedInControl())
			return 0;
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		float radius;
		radius = GET_FLOAT_PARAM(4);
		eMoveState state;
		switch (ScriptParams[5]) {
		case 0: state = PEDMOVE_WALK; break;
		case 1: state = PEDMOVE_RUN; break;
		default:
			state = PEDMOVE_WALK;
			break; // not set in the source of the original, its machine code gives this value
		}
		pPed->ClearAll();
		pPed->m_pathNodeTimer = 0;
		pPed->SetFollowPath(CVector(x, y, z), radius, state, nil, nil, 999999);
		return 0;
	}
	case COMMAND_CHAR_SET_IDLE: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->SetObjective(OBJECTIVE_WAIT_ON_FOOT);
		return 0;
	}
	case COMMAND_GET_CHAR_COORDINATES: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed->bInVehicle)
			pVehicle = pPed->m_pMyVehicle;
		else
			pVehicle = nil;
		if (pVehicle)
			pos = pVehicle->GetPosition();
		else
			pos = pPed->GetPosition();
		ScriptParams[0] = *(int32 *)&pos.x;
		ScriptParams[1] = *(int32 *)&pos.y;
		ScriptParams[2] = *(int32 *)&pos.z;
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_SET_CHAR_COORDINATES: {
		CollectParameters(&m_nIp, 4);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = pPed->bInVehicle ? pPed->m_pMyVehicle : nil;
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		if (pVehicle) {
			z += pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
			if (pVehicle->GetVehicleType() == VEHICLE_TYPE_BOAT) {
				pVehicle->Teleport(CVector(x, y, z));
				CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pVehicle);
			} else if (pVehicle->GetVehicleType() == VEHICLE_TYPE_BIKE) {
				pVehicle->Teleport(CVector(x, y, z));
				CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pVehicle);
			} else {
				pVehicle->Teleport(CVector(x, y, z));
				CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pVehicle);
			}
		} else {
			z += pPed->GetDistanceFromCentreOfMassToBaseOfModel();
			pPed->Teleport(CVector(x, y, z));
			CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pPed);
			for (int i = 0; i < pPed->m_numNearPeds; i++) {
				if (PC_ONLY(pPed->m_nearPeds[i] && pPed->m_nearPeds[i]->IsPointerValid() &&) pPed->m_nearPeds[i]
						->m_leader == pPed) { // (the list is renewed only now and then)
					pPed->m_nearPeds[i]->Teleport(CVector(x, y, z));
					pPed->m_nearPeds[i]->PositionAnyPedOutOfCollision();
				}
			}
		}
		return 0;
	}
	case COMMAND_IS_CHAR_STILL_ALIVE: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed) {
			if (pPed->GetPedState() == PED_DEAD || pPed->GetPedState() == PED_DIE)
				bResult = false;
			else
				bResult = true;
		} else
			bResult = false;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_AREA_2D: {
		CollectParameters(&m_nIp, 6);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = pPed->bInVehicle ? pPed->m_pMyVehicle : nil;
		if (pVehicle)
			bResult = pVehicle->IsWithinArea(
						  GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4)) != false;
		else
			bResult = pPed->IsWithinArea(
						  GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4)) != false;
		UpdateCompareFlag(bResult);
		if (ScriptParams[5])
			CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
				GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4), MAP_Z_LOW_LIMIT);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_AREA_3D: {
		CollectParameters(&m_nIp, 8);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = pPed->bInVehicle ? pPed->m_pMyVehicle : nil;
		if (pVehicle)
			bResult = pVehicle->IsWithinArea(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3),
						  GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), GET_FLOAT_PARAM(6)) != false;
		else
			bResult = pPed->IsWithinArea(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4),
						  GET_FLOAT_PARAM(5), GET_FLOAT_PARAM(6)) != false;
		UpdateCompareFlag(bResult);
		if (ScriptParams[7])
			CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
				GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), (GET_FLOAT_PARAM(3) + GET_FLOAT_PARAM(6)) / 2);
		return 0;
	}
	case COMMAND_CREATE_CAR: {
		CollectParameters(&m_nIp, 4);
		if (CModelInfo::IsBoatModel(ScriptParams[0])) {
			CBoat *boat = new CBoat(ScriptParams[0], MISSION_VEHICLE);
			x = GET_FLOAT_PARAM(1);
			y = GET_FLOAT_PARAM(2);
			z = GET_FLOAT_PARAM(3);
			if (z <= MAP_Z_LOW_LIMIT)
				z = CWorld::FindGroundZForCoord(x, y);
			z += boat->GetDistanceFromCentreOfMassToBaseOfModel();
			boat->SetPosition(x, y, z);
			CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), boat);
			boat->SetStatus(STATUS_ABANDONED);
			boat->bIsLocked = true;
			boat->AutoPilot.m_nCarMission = MISSION_NONE;
			boat->AutoPilot.m_nTempAction = TEMPACT_NONE;
			boat->AutoPilot.m_nCruiseSpeed = boat->AutoPilot.m_fMaxTrafficSpeed = 20.0f;
			if (m_bIsMissionScript)
				boat->bIsStaticWaitingForCollision = true;
			CWorld::Add(boat);
			ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(boat);
			StoreParameters(&m_nIp, 1);
		} else {
			CVehicle *pCar;
			if (CModelInfo::IsBikeModel(ScriptParams[0])) {
				CBike *bike = new CBike(ScriptParams[0], MISSION_VEHICLE);
				pCar = bike;
				bike->bIsStanding = true;
			} else
				pCar = new CAutomobile(ScriptParams[0], MISSION_VEHICLE);
			x = GET_FLOAT_PARAM(1);
			y = GET_FLOAT_PARAM(2);
			z = GET_FLOAT_PARAM(3);
			if (z <= MAP_Z_LOW_LIMIT)
				z = CWorld::FindGroundZForCoord(x, y);
			z += pCar->GetDistanceFromCentreOfMassToBaseOfModel();
			pos = CVector(x, y, z);
			pCar->SetPosition(pos);
			CTheScripts::ClearSpaceForMissionEntity(pos, pCar);
			pCar->SetStatus(STATUS_ABANDONED);
			pCar->bIsLocked = true;
			CCarCtrl::JoinCarWithRoadSystem(pCar);
			pCar->AutoPilot.m_nCarMission = MISSION_NONE;
			pCar->AutoPilot.m_nTempAction = TEMPACT_NONE;
			pCar->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
			pCar->AutoPilot.m_nCruiseSpeed = pCar->AutoPilot.m_fMaxTrafficSpeed = 9.0f;
			pCar->AutoPilot.m_nNextLane = pCar->AutoPilot.m_nCurrentLane = 0;
			pCar->bEngineOn = false;
			pCar->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
			pCar->bHasBeenOwnedByPlayer = true;
			if (m_bIsMissionScript)
				pCar->bIsStaticWaitingForCollision = true;
			CWorld::Add(pCar);
			ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(pCar);
			StoreParameters(&m_nIp, 1);
		}
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CAR);
		return 0;
	}
	case COMMAND_DELETE_CAR: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle) {
			CWorld::Remove(pVehicle);
			CWorld::RemoveReferencesToDeletedObject(pVehicle);
			delete pVehicle;
		}
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_CAR);
		return 0;
	}
	case COMMAND_CAR_GOTO_COORDINATES: {
		CollectParameters(&m_nIp, 4);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		z += pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
		int32 oldMission = pVehicle->AutoPilot.m_nCarMission;
		if (CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, CVector(x, y, z), false))
			pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_STRAIGHT;
		else
			pVehicle->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS;
		pVehicle->SetStatus(STATUS_PHYSICS);
		pVehicle->bEngineOn = true;
		int32 speed = pVehicle->AutoPilot.m_nCruiseSpeed;
		pVehicle->AutoPilot.m_nCruiseSpeed = Max(speed, 1);
		if (oldMission != pVehicle->AutoPilot.m_nCarMission)
			pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		return 0;
	}
	case COMMAND_CAR_WANDER_RANDOMLY: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		CCarCtrl::JoinCarWithRoadSystem(pVehicle);
		pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
		pVehicle->bEngineOn = true;
		int32 speed = pVehicle->AutoPilot.m_nCruiseSpeed;
		pVehicle->AutoPilot.m_nCruiseSpeed = Max(speed, 1);
		pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		return 0;
	}
	case COMMAND_CAR_SET_IDLE: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
		return 0;
	}
	case COMMAND_GET_CAR_COORDINATES: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pos = pVehicle->GetPosition();
		ScriptParams[0] = *(int32 *)&pos.x;
		ScriptParams[1] = *(int32 *)&pos.y;
		ScriptParams[2] = *(int32 *)&pos.z;
		StoreParameters(&m_nIp, 3);
		return 0;
	}
	case COMMAND_SET_CAR_COORDINATES: {
		CollectParameters(&m_nIp, 4);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		z += pVehicle->GetDistanceFromCentreOfMassToBaseOfModel();
		pVehicle->SetIsStatic(false);
		if (pVehicle->m_vehType == VEHICLE_TYPE_BOAT) {
			pVehicle->Teleport(CVector(x, y, z));
			CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pVehicle);
		} else {
			pVehicle->Teleport(CVector(x, y, z));
			CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pVehicle);
			switch (pVehicle->AutoPilot.m_nCarMission) {
			case MISSION_NONE: break;
			case MISSION_CRUISE: CCarCtrl::JoinCarWithRoadSystem(pVehicle); break;
			case MISSION_RAMPLAYER_FARAWAY:
			case MISSION_RAMPLAYER_CLOSE:
			case MISSION_BLOCKPLAYER_FARAWAY:
			case MISSION_BLOCKPLAYER_CLOSE:
			case MISSION_BLOCKPLAYER_HANDBRAKESTOP:
				CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, FindPlayerCoors(), false);
				break;
			case MISSION_GOTOCOORDS:
			case MISSION_GOTOCOORDS_STRAIGHT:
				CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, pVehicle->AutoPilot.m_vecDestinationCoors, false);
				break;
			case MISSION_GOTOCOORDS_ACCURATE:
			case MISSION_GOTO_COORDS_STRAIGHT_ACCURATE:
				CCarCtrl::JoinCarWithRoadSystemGotoCoors(pVehicle, pVehicle->AutoPilot.m_vecDestinationCoors, false);
				break;
			case MISSION_RAMCAR_FARAWAY:
			case MISSION_RAMCAR_CLOSE:
			case MISSION_BLOCKCAR_FARAWAY:
			case MISSION_BLOCKCAR_CLOSE:
			case MISSION_BLOCKCAR_HANDBRAKESTOP:
				CCarCtrl::JoinCarWithRoadSystemGotoCoors(
					pVehicle, pVehicle->AutoPilot.m_pTargetCar->GetPosition(), false);
				break;
			case MISSION_WAITFORDELETION:
			case MISSION_EMERGENCYVEHICLE_STOP:
			case MISSION_STOP_FOREVER:
			case MISSION_GOTOCOORDS_ASTHECROWSWIMS:
			case MISSION_HELI_FLYTOCOORS:
			case MISSION_ATTACKPLAYER:
			case MISSION_PLANE_FLYTOCOORS: break;
			default: break;
			}
		}
		return 0;
	}
	case COMMAND_IS_CAR_STILL_ALIVE: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle && pVehicle->GetStatus() != STATUS_WRECKED) {
			bResult = true;
			if (pVehicle->m_vehType != VEHICLE_TYPE_BOAT && pVehicle->bIsInWater)
				bResult = false;
		} else
			bResult = false;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_SET_CAR_CRUISE_SPEED: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->AutoPilot.m_nCruiseSpeed = GET_FLOAT_PARAM(1);
		pVehicle->AutoPilot.m_nCruiseSpeed = Min(
			(float)pVehicle->AutoPilot.m_nCruiseSpeed, 60.0f * pVehicle->pHandling->Transmission.fMaxCruiseVelocity);
		return 0;
	}
	case COMMAND_SET_CAR_DRIVING_STYLE: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		pVehicle->AutoPilot.m_nDrivingStyle = (uint8)ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_CAR_MISSION: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle->AutoPilot.m_nCarMission != ScriptParams[1]) {
			pVehicle->AutoPilot.m_nCarMission = ScriptParams[1];
			pVehicle->AutoPilot.m_nAntiReverseTimer = CTimer::GetTimeInMilliseconds();
		}
		pVehicle->bEngineOn = true;
		return 0;
	}
	case COMMAND_IS_CAR_IN_AREA_2D: {
		CollectParameters(&m_nIp, 6);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(
			pVehicle->IsWithinArea(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4)));
		if (ScriptParams[5])
			CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
				GET_FLOAT_PARAM(3), GET_FLOAT_PARAM(4), MAP_Z_LOW_LIMIT);
		return 0;
	}
	case COMMAND_IS_CAR_IN_AREA_3D: {
		CollectParameters(&m_nIp, 8);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		UpdateCompareFlag(pVehicle->IsWithinArea(GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2), GET_FLOAT_PARAM(3),
			GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), GET_FLOAT_PARAM(6)));
		if (ScriptParams[7])
			CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, GET_FLOAT_PARAM(1), GET_FLOAT_PARAM(2),
				GET_FLOAT_PARAM(4), GET_FLOAT_PARAM(5), (GET_FLOAT_PARAM(3) + GET_FLOAT_PARAM(6)) / 2);
		return 0;
	}
	case COMMAND_PRINT_BIG: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 2);
		CMessages::AddBigMessage(text, ScriptParams[0], ScriptParams[1] - 1);
		return 0;
	}
	case COMMAND_PRINT: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 2);
		CMessages::AddMessage(text, ScriptParams[0], ScriptParams[1]);
		return 0;
	}
	case COMMAND_PRINT_NOW: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 2);
		CMessages::AddMessageJumpQ(text, ScriptParams[0], ScriptParams[1], false, true);
		return 0;
	}
	case COMMAND_PRINT_SOON: {
		text = GetTextByKeyFromScript();
		CollectParameters(&m_nIp, 2);
		CMessages::AddMessageSoon(text, ScriptParams[0], ScriptParams[1]);
		return 0;
	}
	case COMMAND_CLEAR_PRINTS: CMessages::ClearMessages(); return 0;
	case COMMAND_GET_TIME_OF_DAY:
		ScriptParams[0] = CClock::GetHours();
		ScriptParams[1] = CClock::GetMinutes();
		StoreParameters(&m_nIp, 2);
		return 0;
	case COMMAND_SET_TIME_OF_DAY:
		CollectParameters(&m_nIp, 2);
		CClock::SetGameClock(ScriptParams[0], ScriptParams[1]);
		return 0;
	case COMMAND_GET_MINUTES_TO_TIME_OF_DAY:
		CollectParameters(&m_nIp, 2);
		ScriptParams[0] = CClock::GetGameClockMinutesUntil(ScriptParams[0], ScriptParams[1]);
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_IS_POINT_ON_SCREEN: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(0);
		y = GET_FLOAT_PARAM(1);
		z = GET_FLOAT_PARAM(2);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		UpdateCompareFlag(TheCamera.IsSphereVisible(CVector(x, y, z), GET_FLOAT_PARAM(3)));
		return 0;
	}
	case COMMAND_RETURN_TRUE:
		UpdateCompareFlag(true);
		ReturnFromGosubOrFunction();
		return 0;
	case COMMAND_RETURN_FALSE:
		UpdateCompareFlag(false);
		ReturnFromGosubOrFunction();
		return 0;
	}
	return -1;
}
//@@end 100
//@@200
int8
CRunningScript::ProcessCommands200To299(int32 command)
{
	CVector pos;
	char label[12];
	float x, y, z;
	bool bResult;
	int32 i;
	CPlayerInfo *pPlayer;
	CPed *pPed;
	CVehicle *pVehicle;
	switch (command) {
	case COMMAND_ANDOR:
		CollectParameters(&m_nIp, 1);
		m_nAndOrState = ScriptParams[0];
		if (m_nAndOrState == ANDOR_NONE)
			return 0;
		if (m_nAndOrState <= ANDS_8)
			m_bCondResult = true;
		else
			m_bCondResult = false;
		return 0;
	case COMMAND_LAUNCH_MISSION: {
		CollectParameters(&m_nIp, 1);
		CRunningScript *pNew = CTheScripts::StartNewScript(ScriptParams[0]);
		pNew->m_bIsMissionScript = true;
		return 0;
	}
	case COMMAND_MISSION_HAS_FINISHED: {
		if (!m_bIsMissionScript)
			return 0;
		CTheScripts::MissionCleanUp.Process();
		return 0;
	}
	case COMMAND_STORE_CAR_CHAR_IS_IN: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		CVehicle *pCurrent = nil;
		if (pPed->bInVehicle) {
			pCurrent = pPed->m_pMyVehicle;
		}
		int handle = CPools::GetVehiclePool()->GetIndex(pCurrent);
		if (handle != CTheScripts::StoreVehicleIndex && m_bIsMissionScript) {
			CVehicle *pOld = CPools::GetVehiclePool()->GetAt(CTheScripts::StoreVehicleIndex);
			if (pOld) {
				CCarCtrl::RemoveFromInterestingVehicleList(pOld);
				if (pOld->VehicleCreatedBy == MISSION_VEHICLE && CTheScripts::StoreVehicleWasRandom) {
					pOld->VehicleCreatedBy = RANDOM_VEHICLE;
					pOld->bIsLocked = false;
					CCarCtrl::NumRandomCars++;
					CCarCtrl::NumMissionCars--;
					CTheScripts::MissionCleanUp.RemoveEntityFromList(CTheScripts::StoreVehicleIndex, CLEANUP_CAR);
				}
			}

			CTheScripts::StoreVehicleIndex = handle;
			switch (pCurrent->VehicleCreatedBy) {
			case RANDOM_VEHICLE:
				pCurrent->VehicleCreatedBy = MISSION_VEHICLE;
				CCarCtrl::NumMissionCars++;
				CCarCtrl::NumRandomCars--;
				CTheScripts::StoreVehicleWasRandom = true;
				CTheScripts::MissionCleanUp.AddEntityToList(CTheScripts::StoreVehicleIndex, CLEANUP_CAR);
				break;
			case PARKED_VEHICLE:
				pCurrent->VehicleCreatedBy = MISSION_VEHICLE;
				CCarCtrl::NumMissionCars++;
				CCarCtrl::NumParkedCars--;
				CTheScripts::StoreVehicleWasRandom = true;
				CTheScripts::MissionCleanUp.AddEntityToList(CTheScripts::StoreVehicleIndex, CLEANUP_CAR);
				break;
			case MISSION_VEHICLE:
			case PERMANENT_VEHICLE: CTheScripts::StoreVehicleWasRandom = false; break;
			default: break;
			}
		}
		ScriptParams[0] = CTheScripts::StoreVehicleIndex;
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_STORE_CAR_PLAYER_IS_IN: {
		CollectParameters(&m_nIp, 1);
		CPed *pPed = CWorld::Players[ScriptParams[0]].m_pPed;
		if (pPed->bInVehicle) {
			pVehicle = pPed->m_pMyVehicle;
			int handle = CPools::GetVehiclePool()->GetIndex(pVehicle);
			if (handle != CTheScripts::StoreVehicleIndex && m_bIsMissionScript) {
				CVehicle *pOld = CPools::GetVehiclePool()->GetAt(CTheScripts::StoreVehicleIndex);
				if (pOld) {
					CCarCtrl::RemoveFromInterestingVehicleList(pOld);
					if (pOld->VehicleCreatedBy == MISSION_VEHICLE && CTheScripts::StoreVehicleWasRandom) {
						pOld->VehicleCreatedBy = RANDOM_VEHICLE;
						pOld->bIsLocked = false;
						CCarCtrl::NumRandomCars++;
						CCarCtrl::NumMissionCars--;
						CTheScripts::MissionCleanUp.RemoveEntityFromList(CTheScripts::StoreVehicleIndex, CLEANUP_CAR);
					}
				}

				CTheScripts::StoreVehicleIndex = handle;
				switch (pVehicle->VehicleCreatedBy) {
				case RANDOM_VEHICLE:
					pVehicle->VehicleCreatedBy = MISSION_VEHICLE;
					CCarCtrl::NumMissionCars++;
					CCarCtrl::NumRandomCars--;
					CTheScripts::StoreVehicleWasRandom = true;
					CTheScripts::MissionCleanUp.AddEntityToList(CTheScripts::StoreVehicleIndex, CLEANUP_CAR);
					break;
				case PARKED_VEHICLE:
					pVehicle->VehicleCreatedBy = MISSION_VEHICLE;
					CCarCtrl::NumMissionCars++;
					CCarCtrl::NumParkedCars--;
					CTheScripts::StoreVehicleWasRandom = true;
					CTheScripts::MissionCleanUp.AddEntityToList(CTheScripts::StoreVehicleIndex, CLEANUP_CAR);
					break;
				case MISSION_VEHICLE:
				case PERMANENT_VEHICLE: CTheScripts::StoreVehicleWasRandom = false; break;
				default: break;
				}
			}
			ScriptParams[0] = CTheScripts::StoreVehicleIndex;
			StoreParameters(&m_nIp, 1);
		}
		return 0;
	}
	case COMMAND_IS_CHAR_IN_CAR: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		CVehicle *pActualVehicle = pPed->bInVehicle ? pPed->m_pMyVehicle : nil;
		bResult = false;
		if (pActualVehicle)
			bResult = pActualVehicle == pVehicle;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_CAR: {
		CollectParameters(&m_nIp, 2);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
		CPed *pPed = CWorld::Players[ScriptParams[0]].m_pPed;
		bResult = false;
		if (pPed->bInVehicle)
			bResult = pPed->m_pMyVehicle == pVehicle;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_MODEL: {
		pVehicle = nil;
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed->bInVehicle)
			pVehicle = pPed->m_pMyVehicle;
		bResult = false;
		if (pVehicle)
			bResult = pVehicle->GetModelIndex() == ScriptParams[1];
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_MODEL: {
		CollectParameters(&m_nIp, 2);
		CPed *pPed = CWorld::Players[ScriptParams[0]].m_pPed;
		bResult = false;
		if (pPed->bInVehicle && pPed->m_pMyVehicle)
			bResult = pPed->m_pMyVehicle->GetModelIndex() == ScriptParams[1];
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CHAR_IN_ANY_CAR: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		bResult = false;
		if (pPed->bInVehicle)
			bResult = pPed->m_pMyVehicle != nil;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_ANY_CAR: {
		CollectParameters(&m_nIp, 1);
		CPed *pPed = CWorld::Players[ScriptParams[0]].m_pPed;
		bResult = false;
		if (pPed->bInVehicle)
			bResult = pPed->m_pMyVehicle != nil;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_BUTTON_PRESSED: {
		CollectParameters(&m_nIp, 2);
		UpdateCompareFlag(GetPadState(ScriptParams[0], ScriptParams[1]) != 0);
		return 0;
	}
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_2D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_2D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_2D:
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_3D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_3D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_3D: LocatePlayerCommand(command, &m_nIp); return 0;
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_2D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_2D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_2D:
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_3D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_3D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_3D: LocatePlayerCharCommand(command, &m_nIp); return 0;
	case COMMAND_LOCATE_CHAR_ANY_MEANS_2D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_2D:
	case COMMAND_LOCATE_CHAR_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_2D:
	case COMMAND_LOCATE_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D: LocateCharCommand(command, &m_nIp); return 0;
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_2D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_2D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_2D:
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_3D: LocateCharCharCommand(command, &m_nIp); return 0;
	case COMMAND_CREATE_OBJECT: {
		CollectParameters(&m_nIp, 4);
		int32 mi = ScriptParams[0] >= 0 ? ScriptParams[0] : CTheScripts::UsedObjectArray[-ScriptParams[0]].index;
		//! GUESS: an empty macro (debug output of another build?): the original has a barrier for the first cse pass
		//! here
		do {
		} while (0);
		CObject *pObject = new CObject(mi, false);
		pObject->ObjectCreatedBy = MISSION_OBJECT;
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		z += pObject->GetDistanceFromCentreOfMassToBaseOfModel();
		pObject->SetPosition(x, y, z);
		pObject->SetOrientation(0.0f, 0.0f, 0.0f);
		pObject->GetMatrix().UpdateRW();
		pObject->UpdateRslNode();
		CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pObject);
		CWorld::Add(pObject);
		ScriptParams[0] = CPools::GetObjectPool()->GetIndex(pObject);
		StoreParameters(&m_nIp, 1);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_OBJECT);
		return 0;
	}
	case COMMAND_DELETE_OBJECT: {
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] > 122112) // not a handle of an object
			return 0;
		CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
		if (pObject) {
			CWorld::Remove(pObject);
			CWorld::RemoveReferencesToDeletedObject(pObject);
			delete pObject;
		}
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.RemoveEntityFromList(ScriptParams[0], CLEANUP_OBJECT);
		return 0;
	}
	case COMMAND_ADD_SCORE:
		CollectParameters(&m_nIp, 2);
		i = ScriptParams[0];
		CWorld::Players[i].m_nMoney += ScriptParams[1];
		if (CWorld::Players[i].m_nMoney < 0)
			CWorld::Players[i].m_nMoney = 0;
		return 0;
	case COMMAND_IS_SCORE_GREATER:
		CollectParameters(&m_nIp, 2);
		i = ScriptParams[0];
		UpdateCompareFlag(CWorld::Players[i].m_nMoney > ScriptParams[1]);
		return 0;
	case COMMAND_STORE_SCORE:
		CollectParameters(&m_nIp, 1);
		i = ScriptParams[0];
		ScriptParams[0] = CWorld::Players[i].m_nMoney;
		StoreParameters(&m_nIp, 1);
		return 0;
	case COMMAND_GIVE_REMOTE_CONTROLLED_CAR_TO_PLAYER: {
		CollectParameters(&m_nIp, 5);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		pVehicle = CRemote::GivePlayerRemoteControlledCar(x, y, z, DEGTORAD(GET_FLOAT_PARAM(4)), MI_RCBANDIT);
		ScriptParams[0] = CPools::GetVehiclePool()->GetIndex(pVehicle);
		StoreParameters(&m_nIp, 1);
		return 0;
	}
	case COMMAND_ALTER_WANTED_LEVEL:
		CollectParameters(&m_nIp, 2);
		i = ScriptParams[0];
		CWorld::Players[i].m_pPed->SetWantedLevel(ScriptParams[1]);
		return 0;
	case COMMAND_ALTER_WANTED_LEVEL_NO_DROP:
		CollectParameters(&m_nIp, 2);
		i = ScriptParams[0];
		CWorld::Players[i].m_pPed->SetWantedLevelNoDrop(ScriptParams[1]);
		return 0;
	case COMMAND_IS_WANTED_LEVEL_GREATER:
		CollectParameters(&m_nIp, 2);
		i = ScriptParams[0];
		UpdateCompareFlag(CWorld::Players[i].m_pPed->m_Wanted.GetWantedLevel() > ScriptParams[1]);
		return 0;
	case COMMAND_CLEAR_WANTED_LEVEL:
		CollectParameters(&m_nIp, 1);
		i = ScriptParams[0];
		CWorld::Players[i].m_pPed->SetWantedLevel(0);
		return 0;
	case COMMAND_SET_DEATHARREST_STATE:
		CollectParameters(&m_nIp, 1);
		if (ScriptParams[0] != 0)
			m_bDeatharrestEnabled = true;
		else
			m_bDeatharrestEnabled = false;
		return 0;
	case COMMAND_HAS_DEATHARREST_BEEN_EXECUTED: UpdateCompareFlag(m_bDeatharrestExecuted); return 0;
	case COMMAND_ADD_AMMO_TO_CHAR: {
		CollectParameters(&m_nIp, 3);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->GrantAmmo((eWeaponType)ScriptParams[1], ScriptParams[2]);
		return 0;
	}
	case COMMAND_IS_PLAYER_STILL_ALIVE:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CWorld::Players[ScriptParams[0]].m_WBState != WBSTATE_WASTED);
		return 0;
	case COMMAND_IS_PLAYER_DEAD:
		CollectParameters(&m_nIp, 1);
		UpdateCompareFlag(CWorld::Players[ScriptParams[0]].m_WBState == WBSTATE_WASTED);
		return 0;
	case COMMAND_IS_CHAR_DEAD: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		if (pPed) {
			if (pPed->GetPedState() == PED_DEAD || pPed->GetPedState() == PED_DIE ||
				pPed->m_objective == OBJECTIVE_LEAVE_CAR_AND_DIE)
				bResult = true;
			else
				bResult = false;
		} else
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CAR_DEAD: {
		CollectParameters(&m_nIp, 1);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		if (pVehicle && pVehicle->GetStatus() != STATUS_WRECKED) {
			if (pVehicle->bIsDrowning)
				bResult = true;
			else
				bResult = false;
		} else
			bResult = true;
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_SET_CHAR_THREAT_SEARCH: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->m_fearFlags |= ScriptParams[1];
		return 0;
	}
	case COMMAND_SET_CHAR_OBJ_NO_OBJ: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPed->bScriptObjectiveCompleted = false;
		pPed->ClearObjective();
		return 0;
	}
	case COMMAND_IS_PLAYER_IN_ZONE: {
		CollectParameters(&m_nIp, 1);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		READ_TEXT_LABEL(label);
		int zoneToCheck = gpTheZones->FindZoneByLabelAndReturnIndex(label, ZONE_DEFAULT);
		if (zoneToCheck != -1)
			m_nIp += KEY_LENGTH_IN_SCRIPT;
		pos = pPlayer->GetPos();
		CZone *pZone = gpTheZones->GetNavigationZone(zoneToCheck);
		bResult = gpTheZones->PointLiesWithinZone(&pos, pZone);
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_PLAYER_PRESSING_HORN:
		CollectParameters(&m_nIp, 1);
		if (CWorld::Players[ScriptParams[0]].m_pPed->GetPedState() == PED_DRIVING)
			bResult = CPad::GetPad(ScriptParams[0])->GetHorn() != false;
		else
			bResult = false;
		UpdateCompareFlag(bResult);
		return 0;
	case COMMAND_HAS_CHAR_SPOTTED_PLAYER: {
		CollectParameters(&m_nIp, 2);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		pPlayer = &CWorld::Players[ScriptParams[1]];
		bResult = pPed->OurPedCanSeeThisOne(pPlayer->m_pPed);
		UpdateCompareFlag(bResult);
		return 0;
	}
	case COMMAND_IS_CHAR_OBJECTIVE_PASSED: {
		CollectParameters(&m_nIp, 1);
		pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
		bool flag = true;
		if (!pPed->bScriptObjectiveCompleted)
			flag = false;
		UpdateCompareFlag(flag);
		return 0;
	}
	case COMMAND_CREATE_CHAR_INSIDE_CAR: {
		CollectParameters(&m_nIp, 3);
		pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
		switch (ScriptParams[2]) {
		case MI_COP:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_STREET;
			break;
		case MI_SWAT:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_SWAT;
			break;
		case MI_FBI:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_FBI;
			break;
		case MI_ARMY:
			if (ScriptParams[1] == PEDTYPE_COP)
				ScriptParams[2] = COP_ARMY;
			break;
		case MI_MEDIC:
			if (ScriptParams[1] == PEDTYPE_EMERGENCY)
				ScriptParams[2] = PEDTYPE_EMERGENCY;
			break;
		case MI_FIREMAN:
			if (ScriptParams[1] == PEDTYPE_FIREMAN)
				ScriptParams[2] = PEDTYPE_FIREMAN;
			break;
		default: break;
		}
		if (ScriptParams[1] == PEDTYPE_COP)
			pPed = new CCopPed((eCopType)ScriptParams[2], 0);
		else if (ScriptParams[1] == PEDTYPE_EMERGENCY || ScriptParams[1] == PEDTYPE_FIREMAN)
			pPed = new CEmergencyPed(ScriptParams[2]);
		else
			pPed = new CCivilianPed((ePedType)ScriptParams[1], ScriptParams[2]);
		pPed->CharCreatedBy = MISSION_CHAR;
		pPed->bRespondsToThreats = false;
		pPed->bAllowMedicsToReviveMe = false;
		pPed->bIsPlayerFriend = false;
		if (pVehicle->bIsBus)
			pPed->bRenderPedInCar = false;
		pos = pVehicle->GetPosition();
		pPed->SetPosition(pos);
		pPed->SetOrientation(0.0f, 0.0f, 0.0f);
		pPed->SetPedState(PED_DRIVING);
		pVehicle->pDriver = pPed;
		pVehicle->pDriver->RegisterReference((CEntity **)&pVehicle->pDriver);
		pPed->m_pMyVehicle = pVehicle;
		pPed->m_pMyVehicle->RegisterReference((CEntity **)&pPed->m_pMyVehicle);
		pPed->bInVehicle = true;
		pVehicle->SetStatus(STATUS_PHYSICS);
		if (pVehicle->m_vehType != VEHICLE_TYPE_BOAT)
			pVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
		pVehicle->bEngineOn = true;
		pPed->bUsesCollision = false;
		pPed->AddInCarAnims(pVehicle, true);
		pPed->m_nZoneLevel = gpTheZones->GetLevelFromPosition(&pos);
		CWorld::Add(pPed);
		CPopulation::ms_nTotalMissionPeds++;
		ScriptParams[0] = CPools::GetPedPool()->GetIndex(pPed);
		StoreParameters(&m_nIp, 1);
		if (m_bIsMissionScript)
			CTheScripts::MissionCleanUp.AddEntityToList(ScriptParams[0], CLEANUP_CHAR);
		return 0;
	}
	case COMMAND_WARP_PLAYER_FROM_CAR_TO_COORD: {
		CollectParameters(&m_nIp, 4);
		x = GET_FLOAT_PARAM(1);
		y = GET_FLOAT_PARAM(2);
		z = GET_FLOAT_PARAM(3);
		pPlayer = &CWorld::Players[ScriptParams[0]];
		if (z <= MAP_Z_LOW_LIMIT)
			z = CWorld::FindGroundZForCoord(x, y);
		if (pPlayer->m_pPed->bInVehicle && pPlayer->m_pPed->m_pMyVehicle) {
			if (pPlayer->m_pPed->m_pMyVehicle->bIsBus)
				pPlayer->m_pPed->bRenderPedInCar = true;
			if (pPlayer->m_pPed->m_pMyVehicle->pDriver == pPlayer->m_pPed) {
				pPlayer->m_pPed->m_pMyVehicle->RemoveDriver();
				pPlayer->m_pPed->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
				pPlayer->m_pPed->m_pMyVehicle->bEngineOn = false;
				pPlayer->m_pPed->m_pMyVehicle->AutoPilot.m_nCruiseSpeed = 0;
			} else {
				pPlayer->m_pPed->m_pMyVehicle->RemovePassenger(pPlayer->m_pPed);
			}
		}
		pPlayer->m_pPed->RemoveInCarAnims(true);
		pPlayer->m_pPed->bInVehicle = false;
		pPlayer->m_pPed->m_pMyVehicle = nil;
		pPlayer->m_pPed->SetPedState(PED_IDLE);
		pPlayer->m_pPed->SetUsesCollision(true);
		pPlayer->m_pPed->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		pPlayer->m_pPed->ReplaceWeaponWhenExitingVehicle();
		if (pPlayer->m_pPed->m_pVehicleAnim)
			pPlayer->m_pPed->m_pVehicleAnim->blendDelta = -1000.0f;
		pPlayer->m_pPed->m_pVehicleAnim = nil;
		pPlayer->m_pPed->SetMoveState(PEDMOVE_NONE);
		CAnimManager::BlendAnimation(pPlayer->m_pPed->GetClump(), pPlayer->m_pPed->m_animGroup, ANIM_STD_IDLE, 1000.0f);
		pPlayer->m_pPed->RestartNonPartialAnims();
		AudioManager.PlayerJustLeftCar();
		z += pPlayer->m_pPed->GetDistanceFromCentreOfMassToBaseOfModel();
		pPlayer->m_pPed->Teleport(CVector(x, y, z));
		CTheScripts::ClearSpaceForMissionEntity(CVector(x, y, z), pPlayer->m_pPed);
		return 0;
	}
	}
	return -1;
}
//@@end 200

void
CRunningScript::ReturnFromGosubOrFunction()
{
	m_nIp = m_anStack[--m_nStackPointer];
	if (!(m_nIp & 0x800000)) // a function call: the upper bits describe it
		return;
	if (m_nIp & 0x400000)
		m_bCondResult = !m_bCondResult;
	uint32 ip = m_nIp;
	uint32 codeSize = ip >> 24; // of what follows the call in the script
	m_nIp = ip & 0x3FFFFF;
	int32 firstReturnValue = CTheScripts::Read1UByteFromScript(&m_nIp);
	int32 numReturnValues = CTheScripts::Read1UByteFromScript(&m_nIp);
	int32 numLocals = CTheScripts::Read1UByteFromScript(&m_nIp);
	int32 *values = &m_anLocalVariables[m_nLocalsPointer + firstReturnValue];
	for (int i = 0; i < numReturnValues; i++)
		ScriptParams[i] = values[i];
	m_nIp += codeSize;
	m_nLocalsPointer -= numLocals;
	StoreParameters(&m_nIp, numReturnValues);
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int16 CTheScripts::FirstMissionVar; // 0x3D9C4C
int16 CTheScripts::NumMissionVars; // 0x3D9C4E
//! GUESS: nobody reads it any more, only its three zeros are certain
CVector gUnk3DBBF0 = CVector(0.0f, 0.0f, 0.0f);
CMissionCleanup CTheScripts::MissionCleanUp; // 0x3DBC00
CStuckCarCheck CTheScripts::StuckCars; // 0x3DBDA0
script_sphere_struct CTheScripts::ScriptSphereArray[16]; // 0x3DC0A0
intro_text_line CTheScripts::IntroTextLines[48]; // 0x3DC3A0
intro_script_rectangle CTheScripts::IntroRectangles[16]; // 0x3DF160
CSprite2d CTheScripts::ScriptSprites[16]; // 0x3DF2E0
cSList<tScriptCorona> CTheScripts::mCoronas; // 0x3D9420
int32 ScriptParams[32]; // 0x3DF320
CUpsideDownCarCheck CTheScripts::UpsideDownCars; // 0x64B0E0
CRunningScript CTheScripts::ScriptsArray[128]; // 0x64B110
tCollectiveData CTheScripts::CollectiveArray[32]; // 0x65BF10
tUsedObject CTheScripts::UsedObjectArray[305]; // 0x65C010
int32 CTheScripts::MultiScriptArray[150]; // 0x65E170
tBuildingSwap CTheScripts::BuildingSwapArray[80]; // 0x65E3C8
CEntity *CTheScripts::InvisibilitySettingArray[52]; // 0x65E788
