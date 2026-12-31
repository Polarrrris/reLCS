// CCutsceneMgr. The part that stays in memory is CutsceneMgr.cpp, the rest CutsceneMgr_overlay.cpp
#pragma once
#include "vector.h"
class CObject;
class CEntity;
class CCutsceneObject;
class CDirectory;
class CAnimBlendAssocGroup;
enum { CUTSCENENAMESIZE = 8 };
enum { CUTSCENE_NOT_LOADED, CUTSCENE_LOADING, CUTSCENE_LOADED }; // names ours
enum {
	CUTSCENE_PLAY_NONE,
	CUTSCENE_PLAY_START
}; // ms_cutscenePlayStatus: counted up from 1 to 4 by Update, then 0. Names ours

class CCutsceneMgr {
public:
	enum { NUMCUTSCENEOBJECTS = 50, NUMEXTRAMODELS = 50 };
	struct TextOutput {
		char key[8];
	}; // names of the structures ours
	struct AttachInfo {
		int32 m_attachTo;
		int32 m_object;
		int32 m_bone;
	};
	struct HideInfo {
		float x, y, z;
		char name[32];
	}; // 0x2C
	struct ParticleEffectInfo {
		char name[32];
		int32 unk_20;
		int32 unk_24[3];
		char name2[32];
		float unk_50[6];
		int32 unk_68, unk_6C;
	}; // 0x70

	static int32 ms_cutsceneLoadStatus; // 3d5ab8
	static bool ms_animLoaded;  // 3d5abc
	static bool ms_running;   // 3d5ac0
	static bool ms_cutsceneProcessing; // 3d5ac4
	static bool ms_useLodMultiplier; // 3d5ac8
	static bool ms_useCutsceneShadows; // 3d5acc
	static bool ms_wasCutsceneSkipped; // 3d5ad0
	static bool ms_bUnk5AD4;  // 3d5ad4, only cleared
	static int32 ms_numExtraModels;  // 3d5ad8, name ours
	static bool ms_bReloadEverything; // 3d5adc, name ours
	static CDirectory *ms_pCutsceneDir; // 3d9e3c

	static int32 ms_cutscenePlayStatus; // 3d9218
	static int32 ms_numCutsceneObjs; // 3d921c
	static int32 ms_numLoadObjectNames; // 3d9220
	static int32 ms_numTextOutput;  // 3d9224
	static int32 ms_currTextOutput;  // 3d9228
	static int32 ms_numUncompressedCutsceneAnims; // 3d922c
	static int32 ms_iNumHiddenEntities; // 3d9230
	static int32 ms_numParticleEffects; // 3d9234, name ours
	static int32 ms_iSavedExtraColour; // 3d9238, name ours
	static bool ms_bSavedExtraColourOn; // 3d923c, name ours
	static int32 ms_iSkipFadeTime;  // 3d9240, name ours
	static bool ms_bSkipping;  // 3d9244, name ours
	static bool ms_bWeaponsSaved;  // 3d9248, name ours
	static bool ms_loaded;   // 3d924c

	static char ms_cutsceneName[CUTSCENENAMESIZE]; // 3da208
	static float ms_fSavedPedDensity, ms_fSavedCarDensity; // 3da210, names ours
	static int32 ms_numAttachedObjects; // 3da218, name ours
	static float ms_cutsceneTimer;  // 3da21c
	static CAnimBlendAssocGroup ms_cutsceneAssociations; // 638ec0
	static CVector ms_cutsceneOffset; // 638ee0
	static CCutsceneObject *ms_pCutsceneObjects[NUMCUTSCENEOBJECTS]; // 661848
	static char ms_cExtraObjectName[NUMCUTSCENEOBJECTS][32]; // 667b28, name ours
	static char ms_cExtraAnimName[NUMCUTSCENEOBJECTS][32]; // 668168, name ours
	static char ms_aUncompressedCutsceneAnims[8][32]; // 6687a8
	static int32 ms_iModelIndex[NUMCUTSCENEOBJECTS]; // 671020
	static char ms_cLoadAnimName[NUMCUTSCENEOBJECTS][32]; // 6710e8
	static bool ms_bAnimOnly[NUMCUTSCENEOBJECTS];  // 671728, name ours: a further animation of the object before
	static char ms_cLoadObjectName[NUMCUTSCENEOBJECTS][32]; // 6717f0
	static TextOutput ms_cTextOutput[64]; // 671e30
	static uint32 ms_iTextStartTime[64]; // 672030
	static int32 ms_iTextDuration[64]; // 672130
	static AttachInfo ms_attachInfo[50]; // 672230
	static HideInfo ms_hideInfo[50]; // 672488
	static ParticleEffectInfo ms_particleEffects[8]; // 672d20
	static CEntity *ms_pHiddenEntities[]; // 6730a0

	static void DisableCutsceneShadows() { ms_useCutsceneShadows = false; }
	static void StartCutsceneProcessing() { ms_cutsceneProcessing = true; }
	static bool IsRunning() { return ms_running; }
	static bool HasLoaded() { return ms_cutsceneLoadStatus == CUTSCENE_LOADED; }
	static bool IsCutsceneProcessing() { return ms_cutsceneProcessing; }
	static bool WasCutsceneSkipped() { return ms_wasCutsceneSkipped; }
	static bool UseLodMultiplier() { return ms_useLodMultiplier; }
	static CCutsceneObject *GetCutsceneObject(int32 id) { return ms_pCutsceneObjects[id]; }
	static char *GetCutsceneName() { return ms_cutsceneName; }
	static void SetCutsceneOffset(const CVector &vec) { ms_cutsceneOffset = vec; }

	static void Initialise(void *dir);
	static void LoadAnimationUncompressed(const char *name);
	static void LoadCutsceneData(const char *name);
	static void DeleteCutsceneData();
	static void LoadEverythingBecauseCutsceneDeletedAllOfIt();
	static void Update();
	static bool IsCutsceneSkipButtonBeingPressed();

	static void LoadCutsceneData_overlay(const char *name);
	static void LoadCutsceneData_preload();
	static void LoadCutsceneData_loading();
	static void LoadCutsceneData_postload(); // the tables give it a bool, no caller passes one
	static void HideRequestedObjects();
	static void DeleteCutsceneData_overlay();
	static CCutsceneObject *CreateCutsceneObject(int32 modelId);
	static void SetCutsceneAnim(const char *animName, CObject *object);
	static void SetCutsceneAnimToLoop(const char *animName);
	static void AttachObjectToBone(CObject *object, CObject *attachTo, int32 bone);
	static void AttachObjectToFrame(CObject *object, CEntity *attachTo, const char *frame);
	static void AttachObjectToParent(CObject *object, CEntity *attachTo);
	static void StartCutscene();
	static bool SetupCutsceneToStart();
	static void Update_overlay();
	static bool PresubBodge();
	static void FinishCutscene();
	static uint32 GetCutsceneTimeInMilleseconds();
	static bool HasCutsceneFinished();
};
