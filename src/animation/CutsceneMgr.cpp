// CutsceneMgr.cpp: the part of CCutsceneMgr that is always in memory
#include "cutscenemgr.h"
#include "game.h"
#include "ped.h"
#include "playerinfo.h"
#include "streaming.h"
#include "weapon.h"
#include "world.h"

int32 CCutsceneMgr::ms_cutsceneLoadStatus = 0;
bool CCutsceneMgr::ms_animLoaded = false;
bool CCutsceneMgr::ms_running = false;
bool CCutsceneMgr::ms_cutsceneProcessing = false;
bool CCutsceneMgr::ms_useLodMultiplier = false;
bool CCutsceneMgr::ms_useCutsceneShadows = true;
bool CCutsceneMgr::ms_wasCutsceneSkipped = false;
bool CCutsceneMgr::ms_bUnk5AD4 = false;
int32 CCutsceneMgr::ms_numExtraModels = 0;
bool CCutsceneMgr::ms_bReloadEverything = false;
CDirectory *CCutsceneMgr::ms_pCutsceneDir;
extern bool gbCutsceneOverlayBusy; // 3d7be8, name ours

extern int32 NumberOfSavedWeapons;  // 3d98e0, names after Vice City
extern eWeaponType SavedWeaponIDs[];  // 42d050
extern int32 SavedWeaponAmmo[];  // 42d078

// 0x22D888
void
CCutsceneMgr::Initialise(void *dir)
{
	ms_pCutsceneDir = (CDirectory *)dir;
	ms_cutsceneLoadStatus = CUTSCENE_NOT_LOADED;
	ms_running = false;
	ms_animLoaded = false;
	ms_cutsceneProcessing = false;
	ms_useLodMultiplier = false;
	ms_wasCutsceneSkipped = false;
	ms_bUnk5AD4 = false;
}

// 0x22D8B0
void
CCutsceneMgr::LoadAnimationUncompressed(const char *name)
{
	strcpy(ms_aUncompressedCutsceneAnims[ms_numUncompressedCutsceneAnims], name);
	ms_numUncompressedCutsceneAnims++;
	ms_aUncompressedCutsceneAnims[ms_numUncompressedCutsceneAnims][0] = '\0';
}

// 0x22D910
void
CCutsceneMgr::LoadCutsceneData(const char *name)
{
	gbCutsceneOverlayBusy = true;
	LoadCutsceneData_overlay(name);
	gbCutsceneOverlayBusy = false;
}

// 0x22D938
void
CCutsceneMgr::DeleteCutsceneData()
{
	DeleteCutsceneData_overlay();
	if (ms_bReloadEverything)
		LoadEverythingBecauseCutsceneDeletedAllOfIt();
}

// 0x22D970
void
CCutsceneMgr::LoadEverythingBecauseCutsceneDeletedAllOfIt()
{
	ms_bReloadEverything = false;
	CStreaming::LoadInitialPeds();
	CStreaming::LoadInitialWeapons();
	CPlayerPed *player = FindPlayerPed();
	for (int32 i = 0; i < NumberOfSavedWeapons; i++) {
		int32 model = CWeaponInfo::GetWeaponInfo(SavedWeaponIDs[i])->m_nModelId;
		uint8 flags = CStreaming::mspInst->ms_aInfoForModel[model].m_flags;
		CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
		CStreaming::LoadAllRequestedModels(false);
		if (CWeaponInfo::GetWeaponInfo(SavedWeaponIDs[i])->m_nModel2Id != -1) {
			CStreaming::RequestModel(CWeaponInfo::GetWeaponInfo(SavedWeaponIDs[i])->m_nModel2Id, 0);
			CStreaming::LoadAllRequestedModels(false);
		}
		if (!(flags & STREAMFLAGS_DONT_REMOVE))
			CStreaming::SetModelIsDeletable(model);
		player->GiveWeapon(SavedWeaponIDs[i], SavedWeaponAmmo[i], true);
	}
	NumberOfSavedWeapons = 0;
}

// 0x22DAC0
void
CCutsceneMgr::Update()
{
	if (ms_cutsceneLoadStatus != CUTSCENE_NOT_LOADED)
		Update_overlay();
}

// 0x22DAE8
bool
CCutsceneMgr::IsCutsceneSkipButtonBeingPressed()
{
	return CPad::GetPad(0)->GetCrossJustDown_();
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
bool gbCutsceneOverlayBusy; // 0x3D7BE8
int32 NumberOfSavedWeapons; // 0x3D98E0
eWeaponType SavedWeaponIDs[10]; // 0x42D050
int32 SavedWeaponAmmo[10]; // 0x42D078
