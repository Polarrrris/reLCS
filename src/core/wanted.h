// CWanted. All offsets proven by Wanted.cpp
#pragma once
#include "dmaudio.h"
class CCopPed;
struct CCrimeBeingQd { // 0x30 bytes
	eCrimeType m_nType; // 0x00
	uintptr m_nId;  // 0x04
	uint32 m_nTime;  // 0x08
	CVector m_vecPosn; // 0x10
	bool m_bReported; // 0x20
	bool m_bPoliceDoesntCare; // 0x24
};
class CWanted {
public:
	enum { NUM_CRIMES_QUEUED = 16, MAX_COPS = 10 };
	int32 m_nChaos;  // 0x00
	int32 m_nMinChaos; // 0x04
	uint32 m_nLastUpdateTime; // 0x08
	uint32 m_nLastWantedLevelChange; // 0x0C
	uint32 m_nMinLevelSetTime; // 0x10
	float m_fCrimeSensitivity; // 0x14
	uint8 m_CurrentCops, m_MaxCops, m_MaximumLawEnforcerVehicles, m_CopsBeatingSuspect; // 0x18
	uint16 m_RoadblockDensity; // 0x1C
	uint64 m_bIgnoredByCops : 1, m_bIgnoredByEveryone : 1, m_bSwatRequired : 1, m_bFbiRequired : 1,
		m_bArmyRequired : 1; // 0x1E
	int32 m_nWantedLevel; // 0x20
	int32 GetWantedLevel() const { return m_nWantedLevel; }
	int32 m_nMinWantedLevel; // 0x24
	CCrimeBeingQd m_aCrimes[NUM_CRIMES_QUEUED]; // 0x30
	CCopPed *m_pCops[MAX_COPS]; // 0x330
	static int32 MaximumWantedLevel, nMaximumWantedLevel;
	void Initialise();
	void Reset();
	void Update();
	void UpdateWantedLevel();
	void RegisterCrime(eCrimeType type, const CVector &coors, uintptr id, bool policeDontCare);
	void RegisterCrime_Immediately(eCrimeType type, const CVector &coors, uintptr id, bool policeDontCare);
	void SetWantedLevel(int32 level);
	void CheatWantedLevel(int32 level);
	void SetWantedLevelNoDrop(int32 level);
	static void SetMaximumWantedLevel(int32 level);
	bool AreMiamiViceRequired();
	bool AreSwatRequired();
	bool AreFbiRequired();
	bool AreArmyRequired();
	int32 NumOfHelisRequired();
	bool IsIgnored() { return m_bIgnoredByCops || m_bIgnoredByEveryone; }
	void ResetPolicePursuit();
	static int32 WorkOutPolicePresence(CVector posn, float radius);
	void ClearQdCrimes();
	bool AddCrimeToQ(eCrimeType type, uintptr id, const CVector &coors, bool reported, bool policeDontCare);
	void UpdateCrimesQ();
	void ReportCrimeNow(eCrimeType type, const CVector &coors, bool policeDontCare);
};
