// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "ped.h"
class CVehicle; class CRGBA;
enum { KILLFRENZY_NONE, KILLFRENZY_ONGOING, KILLFRENZY_PASSED, KILLFRENZY_FAILED };
class CDarkel { public:
	static int32 WeaponType;		// 0x3D9DBC
	static uint16 Status;			// 0x3D9FA8
	static int32 TimeOfFrenzyStart;		// 0x3D9FAC
	static int32 TimeLimit;			// 0x3D9FB0
	static bool bStandardSoundAndMessages;	// 0x3D9FB4
	static int32 KillsNeeded;		// 0x3D9FB8
	static int32 PreviousTime;		// 0x3D9FBC
	static bool bProperKillFrenzy;		// 0x3D9FC0
	static uint16 *pStartMessage;		// 0x3D9FC4
	static int32 KillsTotal;		// 0x3D9FC8, new in LCS, name ours: "%d/%d" on the screen
	static int32 ModelToKill;		// 0x3D9FCC
	static bool bNeedHeadShot;		// 0x3D9FD0
	static int32 ModelToKill2;		// 0x3D9FD4
	static int32 ModelToKill3;		// 0x3D9FD8
	static int32 ModelToKill4;		// 0x3D9FDC
	static int32 InterruptedWeaponType;	// 0x3D9FE0
	static int32 AmmoInterruptedWeapon;	// 0x3D9FE4
	static int32 InterruptedWeaponSelected;	// 0x3D9FE8
	static int16 RegisteredKills[240];	// 0x668A70
	static void Init();
	static void Update();
	static void DrawMessages();
	static void DrawTimer(uint32, const CRGBA &);
	static uint16 ReadStatus();
	static bool FrenzyOnGoing();
	static void ResetOnPlayerDeath();
	static void RegisterKillByPlayer(CPed *, eWeaponType, bool = false);
	static void RegisterKillNotByPlayer(CPed *, eWeaponType);
	static void RegisterCarBlownUpByPlayer(CVehicle *);
	static void StartFrenzy(eWeaponType, int32, uint16, int32, uint16 *, int32, int32, int32, bool, bool);
	static void ResetModelsKilledByPlayer();
	static int16 QueryModelsKilledByPlayer(int32);
	static uint8 CalcFade(uint32, uint32, uint32);
	static void DealWithWeaponChangeAtEndOfFrenzy();
};
