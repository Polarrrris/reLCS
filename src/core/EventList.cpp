// CEventList (0x22B4D0-0x22BD98)
#include "ped.h"
#include "eventlist.h"
#include "pools.h"
#include "timer.h"
#include "world.h"
#include "wanted.h"
#include "game.h"
#include "garages.h"
#include "crime.h"
#include "entityext.h"

enum { NUMEVENTS = 64 };
enum { EVENT_STATE_0, EVENT_STATE_CANDELETE, EVENT_STATE_CLEAR };

int32 CEventList::ms_nFirstFreeSlotIndex;
CEvent gaEvent[NUMEVENTS];

void
CEventList::Initialise()
{
	debug("Initialising CEventList...");
	for (int i = 0; i < NUMEVENTS; i++) {
		gaEvent[i].type = EVENT_NULL;
		gaEvent[i].entityType = EVENT_ENTITY_NONE;
		gaEvent[i].entityRef = 0;
		gaEvent[i].posn = CVector(0.0f, 0.0f, 0.0f);
		gaEvent[i].timeout = 0;
		gaEvent[i].state = EVENT_STATE_0;
	}
	ms_nFirstFreeSlotIndex = 0;
}

// Not in the original file any more, only its texts
void
CEventList::Shutdown()
{
	debug("Shutting down CEventList...");
	debug("CEventList shut down");
}

void
CEventList::Update()
{
	ms_nFirstFreeSlotIndex = 0;
	for (int i = 0; i < NUMEVENTS; i++) {
		if (gaEvent[i].type == EVENT_NULL)
			continue;
		if (CTimer::GetTimeInMilliseconds() > gaEvent[i].timeout || gaEvent[i].state == EVENT_STATE_CANDELETE) {
			gaEvent[i].type = EVENT_NULL;
			gaEvent[i].state = EVENT_STATE_0;
		}
		if (gaEvent[i].state == EVENT_STATE_CLEAR)
			gaEvent[i].state = EVENT_STATE_CANDELETE;
	}
}

void
CEventList::RegisterEvent(eEventType type, eEventEntity entityType, CEntity *ent, CPed *criminal, int32 timeout)
{
	int32 i;
	int32 ref, slot;
	bool found;

	switch (entityType) {
	case EVENT_ENTITY_PED: ref = CPools::GetPedRef((CPed *)ent); break;
	case EVENT_ENTITY_VEHICLE: ref = CPools::GetVehicleRef((CVehicle *)ent); break;
	case EVENT_ENTITY_OBJECT: ref = CPools::GetObjectRef((CObject *)ent); break;
	default:
		ref = 0;
		Error("Undefined entity type, RegisterEvent, EventList.cpp");
		break;
	}

	// only update time if event exists already
	for (i = 0, found = false; i < NUMEVENTS && !found; i++)
		if (gaEvent[i].type == type && gaEvent[i].entityType == entityType && gaEvent[i].entityRef == ref) {
			gaEvent[i].timeout = CTimer::GetTimeInMilliseconds() + timeout;
			found = true;
		}
	if (found)
		return;

	for (i = ms_nFirstFreeSlotIndex; i < NUMEVENTS; i++)
		if (gaEvent[i].type == EVENT_NULL) {
			ms_nFirstFreeSlotIndex = slot = i;
			break;
		}
	if (i < NUMEVENTS) {
		gaEvent[slot].type = type;
		gaEvent[slot].entityType = entityType;
		gaEvent[slot].timeout = CTimer::GetTimeInMilliseconds() + timeout;
		gaEvent[slot].entityRef = ref;
		gaEvent[slot].posn = ent->GetPosition();
		gaEvent[slot].criminal = criminal;
		if (gaEvent[slot].criminal)
			gaEvent[slot].criminal->RegisterReference((CEntity **)&gaEvent[slot].criminal);
		if (type == EVENT_GUNSHOT)
			gaEvent[slot].state = EVENT_STATE_CLEAR;
		else
			gaEvent[slot].state = EVENT_STATE_0;
	}

	if (criminal == (CPed *)FindPlayerPed())
		ReportCrimeForEvent(type, (uintptr)ent, false);
}

void
CEventList::RegisterEvent(eEventType type, CVector posn, int32 timeout)
{
	int32 i, slot;

	// only update time if event exists already
	for (i = 0; i < NUMEVENTS; i++)
		if (gaEvent[i].type == type && gaEvent[i].posn.x == posn.x && gaEvent[i].posn.y == posn.y &&
			gaEvent[i].posn.z == posn.z && gaEvent[i].entityType == EVENT_ENTITY_NONE) {
			gaEvent[i].timeout = CTimer::GetTimeInMilliseconds() + timeout;
			return;
		}

	for (i = ms_nFirstFreeSlotIndex; i < NUMEVENTS; i++)
		if (gaEvent[i].type == EVENT_NULL) {
			ms_nFirstFreeSlotIndex = slot = i;
			break;
		}
	if (i < NUMEVENTS) {
		gaEvent[slot].type = type;
		gaEvent[slot].entityType = EVENT_ENTITY_NONE;
		gaEvent[slot].timeout = CTimer::GetTimeInMilliseconds() + timeout;
		gaEvent[slot].posn = posn;
		gaEvent[slot].entityRef = 0;
		if (type == EVENT_GUNSHOT)
			gaEvent[slot].state = EVENT_STATE_CLEAR;
		else
			gaEvent[slot].state = EVENT_STATE_0;
	}
}

bool
CEventList::GetEvent(eEventType type, int32 *event)
{
	for (int i = 0; i < NUMEVENTS; i++)
		if (gaEvent[i].type == type) {
			*event = i;
			return true;
		}
	return false;
}

void
CEventList::ClearEvent(int32 event)
{
	if (gaEvent[event].state != EVENT_STATE_CANDELETE)
		gaEvent[event].state = EVENT_STATE_CLEAR;
}

bool
CEventList::FindClosestEvent(eEventType type, CVector posn, int32 *event)
{
	float dist;
	bool found = false;
	float mindist = 60.0f;

	for (int i = 0; i < NUMEVENTS; i++) {
		if (gaEvent[i].type != type)
			continue;
		CVector diff;
		diff = posn - gaEvent[i].posn;
		dist = diff.Magnitude();
		if (dist < mindist) {
			mindist = dist;
			found = true;
			*event = i;
		}
	}
	return found;
}

void
CEventList::ReportCrimeForEvent(eEventType type, uintptr crimeId, bool copsDontCare)
{
	eCrimeType crime;
	switch (type) {
	case EVENT_RUN_REDLIGHT: crime = CRIME_RUN_REDLIGHT; break;
	case EVENT_SHOOT_PED: crime = CRIME_SHOOT_PED; break;
	case EVENT_SHOOT_COP: crime = CRIME_SHOOT_COP; break;
	case EVENT_STEAL_CAR: crime = CRIME_STEAL_CAR; break;
	case EVENT_ASSAULT: crime = CRIME_HIT_PED; break;
	case EVENT_ASSAULT_POLICE: crime = CRIME_HIT_COP; break;
	case EVENT_GUNSHOT: crime = CRIME_POSSESSION_GUN; break;
	case EVENT_HIT_AND_RUN: crime = CRIME_RUNOVER_PED; break;
	case EVENT_HIT_AND_RUN_COP: crime = CRIME_RUNOVER_COP; break;
	case EVENT_PED_SET_ON_FIRE: crime = CRIME_PED_BURNED; break;
	case EVENT_COP_SET_ON_FIRE: crime = CRIME_COP_BURNED; break;
	case EVENT_CAR_SET_ON_FIRE: crime = CRIME_VEHICLE_BURNED; break;
	case EVENT_EXPLOSION: crime = CRIME_EXPLOSION; break;
	case EVENT_ASSAULT_NASTYWEAPON: crime = CRIME_HIT_PED_NASTYWEAPON; break;
	case EVENT_ASSAULT_NASTYWEAPON_POLICE: crime = CRIME_HIT_COP_NASTYWEAPON; break;
	default: crime = CRIME_NONE; break;
	}

	if (crime == CRIME_HIT_PED && IsPedPointerValid((CPed *)crimeId) &&
		FindPlayerPed()->m_Wanted.GetWantedLevel() == 0 && ((CPed *)crimeId)->bBeingChasedByPolice) {
		((CPed *)crimeId)->bBeingChasedByPolice = false;  // LCS
		if (((CPed *)crimeId)->GetPedState() != PED_DIE && ((CPed *)crimeId)->GetPedState() != PED_DEAD) {
			CGarages::TriggerMessage("GOODBOY", -1, 4000, -1);
			CWorld::Players[CWorld::PlayerInFocus].m_nMoney += 50;
		}
		return;
	}

	if (crime == CRIME_NONE)
		return;

	CVector playerPedCoors = FindPlayerPed()->GetPosition();

	if (CWanted::WorkOutPolicePresence(FindPlayerCoors(), 14.0f) != 0 ||
		(crime == CRIME_SHOOT_PED || crime == CRIME_SHOOT_COP || crime == CRIME_COP_BURNED ||
			crime == CRIME_VEHICLE_BURNED) &&
			CGame::germanGame) {
		FindPlayerPed()->m_Wanted.RegisterCrime_Immediately(crime, playerPedCoors, crimeId, copsDontCare);
		FindPlayerPed()->SetWantedLevelNoDrop(1);
	} else
		FindPlayerPed()->m_Wanted.RegisterCrime(crime, playerPedCoors, crimeId, copsDontCare);

	if (type == EVENT_ASSAULT_POLICE)
		FindPlayerPed()->SetWantedLevelNoDrop(1);
	if (type == EVENT_SHOOT_COP || type == EVENT_ASSAULT_NASTYWEAPON_POLICE)
		FindPlayerPed()->SetWantedLevelNoDrop(2);
}
