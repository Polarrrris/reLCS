// CPlayerInfo. Offsets from CPlayerInfo::Clear; order as in Vice City
#pragma once
#include "ped.h"
#include "collision.h"
class CCivilianPed;
enum eWastedBustedState { WBSTATE_PLAYING, WBSTATE_WASTED, WBSTATE_BUSTED, WBSTATE_FAILED_CRITICAL_MISSION };
class CPlayerInfo {
public: // size 0x190
	CPlayerPed *m_pPed;  // 0x00 ok
	CVehicle *m_pRemoteVehicle; // 0x04
	CColModel m_ColModel;  // 0x10
	CVehicle *m_pVehicleEx;  // 0x70
	char m_aPlayerName[70];  // 0x74
	int32 m_nMoney;   // 0xBC
	int32 m_nVisibleMoney;  // 0xC0
	union {
		int32 m_nCollectedPackages, m_nPackages;
	}; // 0xC4 ok
	int32 m_nTotalPackages;  // 0xC8
	uint32 m_nLastBumpPlayerCarTimer; // 0xCC
	uint32 m_nUnusedTaxiTimer; // 0xD0
	uint8 m_bUnusedTaxiThing; // 0xD4
	uint32 m_nNextSexFrequencyUpdateTime; // 0xD8
	uint32 m_nNextSexMoneyUpdateTime; // 0xDC
	uint32 m_nSexFrequency;  // 0xE0 ok, unsigned (CCivilianPed::ProcessControl)
	CCivilianPed *m_pHooker; // 0xE4
	uint8 m_WBState;   // 0xE8
	uint32 m_nWBTime;  // 0xEC
	bool m_bInRemoteMode;  // 0xF0
	bool unk_F4, unk_F8;
	uint32 m_nTimeLostRemoteCar; // 0xFC
	uint32 m_nTimeLastHealthLoss; // 0x100
	uint32 m_nTimeLastArmourLoss; // 0x104
	uint32 m_nTimeTankShotGun; // 0x108
	uint32 m_nUpsideDownCounter; // 0x10C
	int32 unk_110;
	uint32 m_nTimeCarSpentOnTwoWheels; // 0x114
	float m_nDistanceCarTravelledOnTwoWheels;
	uint32 m_nTimeNotFullyOnGround;
	uint32 m_nTimeSpentOnWheelie;
	float m_nDistanceTravelledOnWheelie;
	uint32 m_nTimeSpentOnStoppie;
	float m_nDistanceTravelledOnStoppie;
	uint32 m_nCancelWheelStuntTimer; // 0x130
	uint32 m_nLastTimeCarSpentOnTwoWheels;
	float m_nLastDistanceCarTravelledOnTwoWheels;
	uint32 m_nLastTimeSpentOnWheelie;
	float m_nLastDistanceTravelledOnWheelie;
	uint32 m_nLastTimeSpentOnStoppie;
	float m_nLastDistanceTravelledOnStoppie; // 0x148
	uint16 m_nTrafficMultiplier; // 0x14C
	float m_fRoadDensity;  // 0x150
	uint32 m_nPreviousTimeRewardedForExplosion; // 0x154
	uint32 m_nExplosionsSinceLastReward; // 0x158
	int32 m_nHavocLevel;  // 0x15C ok
	float m_fMediaAttention; // 0x160
	uint8 m_nCarTransferTimer; // 0x164, name ours: frames in which leaving and entering a car is forced
	int32 unk_168;
	bool4 m_bInfiniteSprint;  // 0x16C ok (CPlayerPed::UseSprintEnergy)
	bool4 m_bFastReload;  // 0x170
	bool4 m_bFireproof;  // 0x174
	uint8 m_nMaxHealth;  // 0x178 ok
	uint8 m_nMaxArmour;  // 0x179 ok
	bool4 m_bGetOutOfJailFree; // 0x17C
	bool4 m_bGetOutOfHospitalFree; // 0x180
	bool4 m_bDriveByAllowed;  // 0x184
	uint8 m_nBustedAudioStatus; // 0x188
	uint16 m_nCurrentBustedAudio; // 0x18A
	void MakePlayerSafe(bool);
	CVector GetPos();
	CVector GetSpeed();
	void Process();
	void KillPlayer();
	void ArrestPlayer();
	bool IsPlayerInRemoteMode();
	void PlayerFailedCriticalMission();
	void Clear();
	void BlowUpRCBuggy(bool);
	void CancelPlayerEnteringCars(CVehicle *);
	void LoadPlayerInfo(uint8 *, uint32);
	void SavePlayerInfo(uint8 *, uint32 *); // 106548; the table gives the name to 0x2f5e70, which is writeDataBlock
	bool IsRestartingAfterDeath();
	bool IsRestartingAfterArrest();
	void EvaluateCarPosition(CEntity *, CPed *, float, float *, CVehicle **);
	void FindClosestCarSectorList(CPtrList &, CPed *, float, float, float, float, float *, CVehicle **);
	CPlayerPed *GetPed() const { return m_pPed; }
};
