// Small classes of which only a few members are known
#pragma once
// CDarkel, CTheScripts and CPad: darkel.h, script.h, pad.h
#include "vector.h"
#include "darkel.h"
class CEntity;
enum eLevelName {
	LEVEL_GENERIC,
	LEVEL_INDUSTRIAL,
	LEVEL_COMMERCIAL,
	LEVEL_SUBURBAN,
	LEVEL_ANY
}; // LEVEL_ANY: name ours; a zone of this level does not replace a level found before
enum { AREA_MAIN_MAP = 0, AREA_EVERYWHERE = 13 }; // ok
class CObject;
class CGame {
public:
	static bool InitialiseOnceBeforeRsl3DEngine(); /* 0x2FAC78, name after Vice City */
	static bool InitialiseRsl3DEngine(); /* 0x2FACF0, the same */
	static bool InitialiseOnceAfterRsl3DEngine();
	static int32 Initialise(const char *datFile);
	static int32 ReInitGameObjectVariables(bool restart);
	static void ShutDownForRestart();
	static void InitialiseWhenRestarting();
	static void Process();
	static void unk_2FBEE0();
	static bool playingIntro; /* 3d8444 */
	static bool bDemoMode; /* 3d842c */
	static bool nastyGame, germanGame, frenchGame, noProstitutes; /* 3d8434, 3d8438, 3d843c */
	static eLevelName currLevel;
	static int32 currArea;
	static bool CanSeeOutSideFromCurrArea();
	static bool CanSeeWaterFromCurrArea();
};
#include "cutscenemgr.h"
class CSpecialFX {
public:
	static bool bVideoCam, bLiftCam, bSnapShotActive;
	static uint32 SnapShotFrames;
	static void Init();
	static void Shutdown();
	static void AddWeaponStreak(int type);
	static void Update();
	static void Render();
	static void Render2DFXs();
};
enum { RECORDSTATE_0, RECORDSTATE_1, RECORDSTATE_2 };
class CRecordDataForGame {
public:
	static void Init();
	static void SaveOrRetrieveDataForThisFrame();
	static int16 RecordingState;
	static bool IsRecording() { return RecordingState == RECORDSTATE_1; }
	static bool IsPlayingBack() { return RecordingState == RECORDSTATE_2; }
};
class CRecordDataForChase {
public:
	static void Init();
	static void SaveOrRetrieveDataForThisFrame();
	static bool ShouldThisPadBeLeftAlone(
		uint8 pad); /* 3270a8, always false; the tables call it cDeviceManager::Refresh */
	static uint8 Status;
	static bool IsRecording() { return Status == RECORDSTATE_1; }
	static void ProcessControlCars();
	static void SaveOrRetrieveCarPositions();
};
class CGarages; // garages.h
class CTheScripts; // script.h
enum {
	PLAYERCONTROL_CAMERA = 1,
	PLAYERCONTROL_GARAGE = 4,
	PLAYERCONTROL_PLAYERINFO = 0x20,
	PLAYERCONTROL_CUTSCENE = 0x80,
	PLAYERCONTROL_SHORTCUT_TAXI = 0x100
};
#include "pad.h"
#include "darkel.h"
#include "credits.h"
