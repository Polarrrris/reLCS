// CGameLogic, names as in Vice City
#pragma once
#include "vector.h"
class CAutomobile; class CPlayerPed;
enum { NUM_SHORTCUT_START_POINTS = 16 };	// ok
class CGameLogic { public:
	enum {
		SHORTCUT_NONE = 0,
		SHORTCUT_INIT,
		SHORTCUT_IDLE,
		SHORTCUT_GETTING_IN,
		SHORTCUT_TRANSITION,
		SHORTCUT_ARRIVING,
		SHORTCUT_GETTING_OUT
	};

	static void InitAtStartOfGame();
	static void PassTime(uint32 time);
	static void SortOutStreamingAndMemory(const CVector &pos);
	static void Update();
	static void RestorePlayerStuffDuringResurrection(CPlayerPed *pPlayerPed, CVector pos, float angle);

	static void ClearShortCut();
	static void SetUpShortCut(CVector, float, CVector, float);
	static void AbandonShortCutIfTaxiHasBeenMessedWith();
	static void AbandonShortCutIfPlayerMilesAway();
	static void UpdateShortCut();
	static void AddShortCutPointAfterDeath(CVector, float);
	static void AddShortCutDropOffPointForMission(CVector, float);
	static void RemoveShortCutDropOffPointForMission();
	static void AfterDeathArrestSetUpShortCutTaxi();


	static char mStoredPlayerOutfit[8];	// 3d5358
	static uint8 ActivePlayers;	// 3d9de9
	static uint8 ShortCutState;	// 3d9de8
	static CAutomobile* pShortCutTaxi;
	static int32 NumAfterDeathStartPoints;
	static CVector ShortCutStart;	// 42b040
	static float ShortCutStartOrientation;	// 3d9df0
	static CVector ShortCutDestination;	// 42b050
	static float ShortCutDestinationOrientation;	// 3d9df4
	static uint32 ShortCutTimer;	// 3d9df8
	static CVector AfterDeathStartPoints[NUM_SHORTCUT_START_POINTS];	// 42b060
	static float AfterDeathStartPointOrientation[NUM_SHORTCUT_START_POINTS];	// 665090
	static CVector ShortCutDropOffForMission;	// 42b160
	static float ShortCutDropOffOrientationForMission;	// 3d9dfc
	static bool MissionDropOffReadyToBeUsed;
};
