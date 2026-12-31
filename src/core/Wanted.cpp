#include "wanted.h"
#include "timer.h"
#include "general.h"
#include "stats.h"
#include "game.h"
#include "darkel.h"
#include "ZoneCull.h"
#include "pools.h"
#include "modelindices.h"
#include "darkel.h"

int32 CWanted::MaximumWantedLevel = 6;
int32 CWanted::nMaximumWantedLevel = 9600;

void
CWanted::Initialise()
{
	m_CurrentCops = 0;
	m_MaxCops = 0;
	m_MaximumLawEnforcerVehicles = 0;
	m_RoadblockDensity = 0;
	m_bIgnoredByCops = false;
	m_bIgnoredByEveryone = false;
	m_bSwatRequired = false;
	m_bFbiRequired = false;
	m_bArmyRequired = false;
	m_fCrimeSensitivity = 1.0f;
	m_nChaos = 0;
	m_nMinChaos = 0;
	m_nLastUpdateTime = 0;
	m_nLastWantedLevelChange = 0;
	m_nMinLevelSetTime = 0;
	m_nWantedLevel = 0;
	m_nMinWantedLevel = 0;
	m_CopsBeatingSuspect = 0;
	for (int i = 0; i < MAX_COPS; i++)
		m_pCops[i] = nil;
	ClearQdCrimes();
}

void
CWanted::Reset()
{
	ResetPolicePursuit();
	Initialise();
}

void
CWanted::Update()
{
	if (CTimer::GetTimeInMilliseconds() > m_nMinLevelSetTime + 20000) {
		m_nMinChaos = 0;
		m_nMinWantedLevel = 0;
	}
	if (CTimer::GetTimeInMilliseconds() - m_nLastUpdateTime > 1000) {
		if (m_nWantedLevel <= 1) {
			if (!WorkOutPolicePresence(FindPlayerCoors(), 18.0f)) {
				m_nLastUpdateTime = CTimer::GetTimeInMilliseconds();
				m_nChaos = Max(0, m_nChaos - 1);
				UpdateWantedLevel();
			}
		} else
			m_nLastUpdateTime = CTimer::GetTimeInMilliseconds();
		UpdateCrimesQ();

		uint8 i, numCops = 0;
		bool gap, empty; // empty is used again below, as in the original
		i = 0;
		empty = false;
		gap = false;
		for (; i < MAX_COPS; i++) {
			if (m_pCops[i]) {
				numCops++;
				if (empty)
					gap = true;
			} else
				empty = true;
		}
		if (numCops != m_CurrentCops) {
			debug("CopPursuit total messed up: re-setting\n");
			m_CurrentCops = numCops;
		}
		if (gap) {
			debug("CopPursuit pointer list messed up: re-sorting\n");
			empty = true;
			for (i = 0; i < MAX_COPS; i++) {
				if (!m_pCops[i]) {
					for (uint8 j = i; j < MAX_COPS; j++) {
						if (m_pCops[j]) {
							m_pCops[i] = m_pCops[j];
							m_pCops[j] = nil;
							empty = false;
							break;
						}
					}
					if (empty)
						break;
				}
			}
		}
	}
}

void
CWanted::UpdateWantedLevel()
{
	int32 oldWantedLevel = m_nWantedLevel;
	if (m_nChaos > nMaximumWantedLevel)
		m_nChaos = nMaximumWantedLevel;
	if (m_nChaos >= 4800) {
		CStats::WantedStarsAttained += 6 - m_nWantedLevel;
		m_nWantedLevel = 6;
		m_MaximumLawEnforcerVehicles = 3;
		m_MaxCops = 10;
		m_RoadblockDensity = 30;
	} else if (m_nChaos >= 2400) {
		CStats::WantedStarsAttained += 5 - m_nWantedLevel;
		m_nWantedLevel = 5;
		m_MaximumLawEnforcerVehicles = 3;
		m_MaxCops = 8;
		m_RoadblockDensity = 24;
	} else if (m_nChaos >= 1200) {
		CStats::WantedStarsAttained += 4 - m_nWantedLevel;
		m_nWantedLevel = 4;
		m_MaximumLawEnforcerVehicles = 2;
		m_MaxCops = 6;
		m_RoadblockDensity = 18;
	} else if (m_nChaos >= 550) {
		CStats::WantedStarsAttained += 3 - m_nWantedLevel;
		m_nWantedLevel = 3;
		m_MaximumLawEnforcerVehicles = 2;
		m_MaxCops = 4;
		m_RoadblockDensity = 12;
	} else if (m_nChaos >= 180) {
		CStats::WantedStarsAttained += 2 - m_nWantedLevel;
		m_nWantedLevel = 2;
		m_MaximumLawEnforcerVehicles = 2;
		m_MaxCops = 3;
		m_RoadblockDensity = 0;
	} else if (m_nChaos >= 50) {
		CStats::WantedStarsAttained += 1 - m_nWantedLevel;
		m_nWantedLevel = 1;
		m_MaximumLawEnforcerVehicles = 1;
		m_MaxCops = 1;
		m_RoadblockDensity = 0;
	} else {
		if (m_nWantedLevel == 1)
			CStats::WantedStarsEvaded++;
		m_nWantedLevel = 0;
		m_MaximumLawEnforcerVehicles = 0;
		m_MaxCops = 0;
		m_RoadblockDensity = 0;
	}
	if (oldWantedLevel != m_nWantedLevel)
		m_nLastWantedLevelChange = CTimer::GetTimeInMilliseconds();
}

void
CWanted::RegisterCrime(eCrimeType type, const CVector &coors, uintptr id, bool policeDontCare)
{
	AddCrimeToQ(type, id, coors, false, policeDontCare);
}

void
CWanted::RegisterCrime_Immediately(eCrimeType type, const CVector &coors, uintptr id, bool policeDontCare)
{
	if (!AddCrimeToQ(type, id, coors, false, policeDontCare))
		ReportCrimeNow(type, coors, policeDontCare);
}

void
CWanted::SetWantedLevel(int32 level)
{
	if (level > MaximumWantedLevel)
		level = MaximumWantedLevel;
	ClearQdCrimes();
	switch (level) {
	case 1: m_nChaos = 70; break;
	case 2: m_nChaos = 200; break;
	case 3: m_nChaos = 570; break;
	case 4: m_nChaos = 1220; break;
	case 5: m_nChaos = 2420; break;
	case 6: m_nChaos = 4820; break;
	case 0: m_nChaos = 0; break;
	}
	UpdateWantedLevel();
}

void
CWanted::CheatWantedLevel(int32 level)
{
	SetMaximumWantedLevel(level);
	SetWantedLevel(level);
	UpdateWantedLevel();
}

void
CWanted::SetWantedLevelNoDrop(int32 level)
{
	if (m_nWantedLevel < m_nMinWantedLevel)
		SetWantedLevel(m_nMinWantedLevel);
	if (m_nWantedLevel < level)
		SetWantedLevel(level);
}

void
CWanted::SetMaximumWantedLevel(int32 level)
{
	switch (level) {
	case 1:
		MaximumWantedLevel = 1;
		nMaximumWantedLevel = 115;
		break;
	case 2:
		MaximumWantedLevel = 2;
		nMaximumWantedLevel = 365;
		break;
	case 3:
		MaximumWantedLevel = 3;
		nMaximumWantedLevel = 875;
		break;
	case 4:
		MaximumWantedLevel = 4;
		nMaximumWantedLevel = 1800;
		break;
	case 5:
		MaximumWantedLevel = 5;
		nMaximumWantedLevel = 3600;
		break;
	case 6:
		MaximumWantedLevel = 6;
		nMaximumWantedLevel = 7200;
		break;
	case 0:
		MaximumWantedLevel = 0;
		nMaximumWantedLevel = 0;
		break;
	}
}

bool
CWanted::AreMiamiViceRequired()
{
	return m_nWantedLevel >= 3;
}
bool
CWanted::AreSwatRequired()
{
	return m_nWantedLevel == 4 || m_bSwatRequired;
}
bool
CWanted::AreFbiRequired()
{
	return m_nWantedLevel == 5 || m_bFbiRequired;
}
bool
CWanted::AreArmyRequired()
{
	return m_nWantedLevel == 6 || m_bArmyRequired;
}

int32
CWanted::NumOfHelisRequired()
{
	if (m_bIgnoredByCops || m_bIgnoredByEveryone)
		return 0;
	switch (m_nWantedLevel) {
	case 3:
	case 4: return 1;
	case 5:
	case 6: return 1;
	default: return 0;
	}
}

void
CWanted::ResetPolicePursuit()
{
	for (int i = 0; i < MAX_COPS; i++) {
		CCopPed *cop = m_pCops[i];
		if (cop) {
			cop->m_bIsInPursuit = false;
			cop->m_objective = OBJECTIVE_NONE;
			cop->m_prevObjective = OBJECTIVE_NONE;
			cop->m_nLastPedState = PED_NONE;
			if (cop->m_nPedState != PED_DEAD)
				if (cop->m_nPedState != PED_DIE)
					cop->SetWanderPath(CGeneral::GetRandomNumberInRange(0, 8));
			m_pCops[i] = nil;
		}
	}
	m_CurrentCops = 0;
}

int32
CWanted::WorkOutPolicePresence(CVector posn, float radius)
{
	int32 numPolice = 0;
	CPedPool *peds = CPools::ms_pPedPool;
	int32 i = peds->GetSize();
	while (--i != -1) {
		CPed *ped = peds->GetSlot(i);
		if (ped &&
			(ped->GetModelIndex() == MI_COP || ped->GetModelIndex() == MI_SWAT || ped->GetModelIndex() == MI_FBI ||
				ped->GetModelIndex() == MI_ARMY) &&
			(posn - ped->GetPosition()).Magnitude() < radius)
			numPolice++;
	}
	CVehiclePool *vehicles = CPools::ms_pVehiclePool;
	i = vehicles->GetSize();
	while (--i != -1) {
		CVehicle *vehicle = vehicles->GetSlot(i);
		if (vehicle &&
			(vehicle->bIsLawEnforcer || vehicle->GetModelIndex() == MI_CHOPPER ||
				vehicle->GetModelIndex() == MI_PREDATOR || vehicle->GetModelIndex() == MI_POLICE ||
				vehicle->GetModelIndex() == MI_ENFORCER) &&
			vehicle != FindPlayerVehicle() && vehicle->GetStatus() != STATUS_ABANDONED &&
			vehicle->GetStatus() != STATUS_WRECKED && (posn - vehicle->GetPosition()).Magnitude() < radius)
			numPolice++;
	}
	return numPolice;
}

void
CWanted::ClearQdCrimes()
{
	for (int i = 0; i < NUM_CRIMES_QUEUED; i++)
		m_aCrimes[i].m_nType = CRIME_NONE;
}

bool
CWanted::AddCrimeToQ(eCrimeType type, uintptr id, const CVector &coors, bool reported, bool policeDontCare)
{
	int i;
	for (i = 0; i < NUM_CRIMES_QUEUED; i++)
		if (m_aCrimes[i].m_nType == type && m_aCrimes[i].m_nId == id) {
			if (m_aCrimes[i].m_bReported)
				return true;
			if (reported)
				m_aCrimes[i].m_bReported = reported;
			return false;
		}
	for (i = 0; i < NUM_CRIMES_QUEUED && m_aCrimes[i].m_nType != CRIME_NONE; i++)
		;
	if (i < NUM_CRIMES_QUEUED) {
		m_aCrimes[i].m_nType = type;
		m_aCrimes[i].m_nId = id;
		m_aCrimes[i].m_vecPosn = coors;
		m_aCrimes[i].m_nTime = CTimer::GetTimeInMilliseconds();
		m_aCrimes[i].m_bReported = reported;
		m_aCrimes[i].m_bPoliceDoesntCare = policeDontCare;
	}
	return false;
}

void
CWanted::UpdateCrimesQ()
{
	for (int i = 0; i < NUM_CRIMES_QUEUED; i++)
		if (m_aCrimes[i].m_nType != CRIME_NONE) {
			if (CTimer::GetTimeInMilliseconds() > m_aCrimes[i].m_nTime + 500 && !m_aCrimes[i].m_bReported) {
				ReportCrimeNow(m_aCrimes[i].m_nType, m_aCrimes[i].m_vecPosn, m_aCrimes[i].m_bPoliceDoesntCare);
				m_aCrimes[i].m_bReported = true;
			}
			if (CTimer::GetTimeInMilliseconds() > m_aCrimes[i].m_nTime + 10000)
				m_aCrimes[i].m_nType = CRIME_NONE;
		}
}

void
CWanted::ReportCrimeNow(eCrimeType type, const CVector &coors, bool policeDontCare)
{
	float sensitivity;
	if (CDarkel::Status != 1)
		sensitivity = m_fCrimeSensitivity;
	else
		sensitivity = m_fCrimeSensitivity * 0.3f;
	int32 wantedLevelDrop = Min(100, CCullZones::GetWantedLevelDrop());
	sensitivity *= 1.0f - wantedLevelDrop * 0.01f;
	if (policeDontCare)
		sensitivity *= 0.333f;
	switch (type) {
	case CRIME_POSSESSION_GUN: break;
	case CRIME_HIT_PED: m_nChaos = (int32)(m_nChaos + sensitivity * 5.0f); break;
	case CRIME_HIT_COP: m_nChaos = (int32)(m_nChaos + sensitivity * 45.0f); break;
	case CRIME_HIT_PED_NASTYWEAPON: m_nChaos = (int32)(m_nChaos + sensitivity * 35.0f); break;
	case CRIME_HIT_COP_NASTYWEAPON: m_nChaos = (int32)(m_nChaos + sensitivity * 100.0f); break;
	case CRIME_SHOOT_PED: m_nChaos = (int32)(m_nChaos + sensitivity * 30.0f); break;
	case CRIME_SHOOT_COP: m_nChaos = (int32)(m_nChaos + sensitivity * 80.0f); break;
	case CRIME_STEAL_CAR: m_nChaos = (int32)(m_nChaos + sensitivity * 15.0f); break;
	case CRIME_RUN_REDLIGHT: m_nChaos = (int32)(m_nChaos + sensitivity * 10.0f); break;
	case CRIME_RECKLESS_DRIVING: m_nChaos = (int32)(m_nChaos + sensitivity * 5.0f); break;
	case CRIME_SPEEDING: m_nChaos = (int32)(m_nChaos + sensitivity * 5.0f); break;
	case CRIME_RUNOVER_PED: m_nChaos = (int32)(m_nChaos + sensitivity * 18.0f); break;
	case CRIME_RUNOVER_COP: m_nChaos = (int32)(m_nChaos + sensitivity * 80.0f); break;
	case CRIME_SHOOT_HELI: m_nChaos = (int32)(m_nChaos + sensitivity * 400.0f); break;
	case CRIME_PED_BURNED: m_nChaos = (int32)(m_nChaos + sensitivity * 20.0f); break;
	case CRIME_COP_BURNED: m_nChaos = (int32)(m_nChaos + sensitivity * 80.0f); break;
	case CRIME_VEHICLE_BURNED: m_nChaos = (int32)(m_nChaos + sensitivity * 20.0f); break;
	case CRIME_DESTROYED_CESSNA: m_nChaos = (int32)(m_nChaos + sensitivity * 500.0f); break;
	case CRIME_EXPLOSION: m_nChaos = (int32)(m_nChaos + sensitivity * 25.0f); break;
	default: Error("Undefined crime type, RegisterCrime, Crime.cpp");
	}
	m_nChaos = Max(m_nChaos, m_nMinChaos);
	DMAudio.ReportCrime(type, coors);
	UpdateWantedLevel();
}
