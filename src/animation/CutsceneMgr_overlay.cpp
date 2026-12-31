// CCutsceneMgr, the part that is needed only around a cutscene: loading, playing and removing it. The rest is
// CutsceneMgr.cpp
#define ISLOWER_FUNCTION
#include "cutscenemgr.h"
#include "animation.h"
#include "animblend.h"
#include "camera.h"
#include "carctrl.h"
#include "dmaudio.h"
#include "entityext.h"
#include "filemgr.h"
#include "game.h"
#include "general.h"
#include "hud.h"
#include "messages.h"
#include "modelinfo.h"
#include "object.h"
#include "ped.h"
#include "playerinfo.h"
#include "population.h"
#include "rubbish.h"
#include "streaming.h"
#include "text.h"
#include "timecycle.h"
#include "timer.h"
#include "weapon.h"
#include "world.h"

enum { MI_CUTOBJ01 = 120, NUM_CUTSCENE_MODELS = 10 }; // second name ours
//! MAYBE: a helper of ours, whether the original had one is not known
inline bool
IsCutsceneModel(int32 id)
{
	return (uint32)(id - MI_CUTOBJ01) < NUM_CUTSCENE_MODELS;
} // name ours

class CTempColModels {
public:
	static CColModel ms_colModelCutObj[];
}; // 40c870, 10 models (TempColModels.cpp). The code has the address of model 0 (409b70)
#define CUTOBJ_COLMODEL(id) \
	(CTempColModels::ms_colModelCutObj - \
		MI_CUTOBJ01)[id] // in this form the subtraction goes into the address, as in the original
extern char gString[];
const RslSphere *RslElementGetBoundingSphere(RslElement *element);
AnimBlendNodeData *RslAnimBlendElementGroupFindNodeByName(
	RslElementGroup *group, const char *name); // 145d88, name ours; 145e90 is the same with the key of the name

int32 CCutsceneMgr::ms_cutscenePlayStatus = 0;
int32 CCutsceneMgr::ms_numCutsceneObjs = 0;
int32 CCutsceneMgr::ms_numLoadObjectNames = 0;
int32 CCutsceneMgr::ms_numTextOutput = 0;
int32 CCutsceneMgr::ms_currTextOutput = 0;
int32 CCutsceneMgr::ms_numUncompressedCutsceneAnims = 0;
int32 CCutsceneMgr::ms_iNumHiddenEntities = 0;
int32 CCutsceneMgr::ms_numParticleEffects = 0;
int32 CCutsceneMgr::ms_iSavedExtraColour = 0;
bool CCutsceneMgr::ms_bSavedExtraColourOn = false;
int32 CCutsceneMgr::ms_iSkipFadeTime = 0;
bool CCutsceneMgr::ms_bSkipping = false;
bool CCutsceneMgr::ms_bWeaponsSaved = false;
bool CCutsceneMgr::ms_loaded = false;
CAnimBlendAssocGroup
	CCutsceneMgr::ms_cutsceneAssociations; // 638ec0; the other variables without a value are listed in cutscenemgr.h

// Weapons taken from the player for the cutscene (a second set beside the one of CutsceneMgr.cpp)
int32 gNumberOfSavedWeapons;  // 3d9b60, names ours
eWeaponType gSavedWeaponIDs[10];  // 638ef0
int32 gSavedWeaponAmmo[10];  // 638f18
bool gbCutsceneFadeStarted;  // 3d9b64

struct CutsceneMusic {
	const char *name;
	int32 track;
}; // names ours
static const CutsceneMusic gCutsceneMusic[] = { // 39a7c8
	{ "BIKER", 39 }, { "BONEVOY", 40 }, { "CAMPAIN", 41 }, { "CASHCHP", 42 }, { "CONTBAN", 43 }, { "CRAZY69", 44 },
	{ "CUTTEST", 45 }, { "DEADLY", 46 }, { "DONPROB", 47 }, { "DRIVNMR", 48 }, { "ELECTON", 49 }, { "FINAL", 50 },
	{ "FINAL_2", 51 }, { "HOMSWET", 52 }, { "HOTWHEL", 53 }, { "KIDNAPP", 54 }, { "LANDGRB", 55 }, { "MORGUE", 56 },
	{ "OVERDOS", 57 }, { "RUFJUST", 58 }, { "SAYONAR", 59 }, { "SICILAN", 60 }, { "THEOFER", 61 }, { "INTRO", 62 },
	{ "FINALE", 63 }, { nil, 0 }
};

// 0x356290
int32
FindCutsceneAudioTrackId(const char *name)
{
	DebugPrintf("looking for cutscene music track\n");
	for (const CutsceneMusic *music = gCutsceneMusic; music->name; music++) {
		if (!CGeneral::faststricmp(name, music->name)) {
			DebugPrintf("HUZZA! FOUND cutscene music track\n");
			return music->track;
		}
	}
	DebugPrintf("NOT FOUND cutscene music track\n");
	return -1;
}

// 0x3563B8: copies the next line that is not empty and returns the position behind it, nil at the end
char *
ReadCutsceneLine(char *src, char *dst, int32 size)
{
	while (*src == '\n' || *src == '\r')
		src++;
	if (*src == '\0')
		return nil;
	while (*src != '\n' && *src != '\r' && *src != '\0')
		*dst++ = *src++;
	*dst = '\0';
	return src;
}

enum {
	SECTION_NONE,
	SECTION_INFO,
	SECTION_MODEL,
	SECTION_TEXT,
	SECTION_UNCOMPRESS,
	SECTION_ATTACH,
	SECTION_REMOVE,
	SECTION_PEFFECT,
	SECTION_EXTRACOL
};

// 0x356450
void
CCutsceneMgr::LoadCutsceneData_preload()
{
	char line[1024];
	uint32 offset, size;
	char *buffer, *p;
	int32 numSpecialModels = 0;
	int32 i;

	if (CGeneral::faststricmp(ms_cutsceneName, "finale")) {
		DMAudio.ChangeMusicMode(2);
		int32 track = FindCutsceneAudioTrackId(ms_cutsceneName);
		if (track != -1)
			DMAudio.PreloadCutSceneMusic(track);
	}

	for (i = MI_CUTOBJ01; i < MI_CUTOBJ01 + NUM_CUTSCENE_MODELS; i++) {
		if (CModelInfo::GetModelInfo(i)->GetNumRefs() <= 0) {
			if (CStreaming::HasModelLoaded(i))
				CStreaming::RemoveModel(i);
			CModelInfo::GetModelInfo(i)->SetModelName("&*%");
		}
	}

	ms_iSavedExtraColour = pTimeCycle->m_ExtraColour;
	ms_bSavedExtraColourOn = pTimeCycle->m_bExtraColourOn != 0;
	ms_fSavedPedDensity = CPopulation::PedDensityMultiplier;
	ms_fSavedCarDensity = CCarCtrl::CarDensityMultiplier;
	ms_cutsceneOffset = CVector(0.0f, 0.0f, 0.0f);
	ms_numTextOutput = 0;
	ms_currTextOutput = 0;
	ms_numLoadObjectNames = 0;
	ms_numUncompressedCutsceneAnims = 0;
	ms_numAttachedObjects = 0;
	ms_iNumHiddenEntities = 0;
	ms_numParticleEffects = 0;
	gbCutsceneFadeStarted = false;
	for (i = 0; i < 8; i++)
		ms_aUncompressedCutsceneAnims[i][0] = '\0';
	for (i = 0; i < NUMCUTSCENEOBJECTS; i++)
		ms_iModelIndex[i] = 0;

	CRubbish::SetVisibility(false);
	CPlayerPed *player = FindPlayerPed();
	CPlayerInfo *info = &CWorld::Players[CWorld::PlayerInFocus];
	player->m_Wanted.ClearQdCrimes();
	player->bIsVisible = false;
	player->m_fCurrentStamina = player->m_fMaxStamina;
	CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_CUTSCENE);
	info->MakePlayerSafe(true);

	sprintf(gString, "%s.CUT", ms_cutsceneName);
	if (!ms_pCutsceneDir->FindItem(gString, offset, size)) {
		LoadCutsceneData_postload();
		return;
	}

	bool extraColourSet = false;
	int32 section = SECTION_NONE;
	offset <<= 11;
	size <<= 11;
	buffer = new char[size];
	p = buffer;
	RslStream *stream = RslStreamOpen(rslSTREAMFILENAME, rslSTREAMREAD, "ANIM\\CUTS.IMG");
	RslStreamSkip(stream, offset);
	RslStreamRead(stream, buffer, size);
	RslStreamClose(stream, nil);

	while ((p = ReadCutsceneLine(p, line, sizeof(line))) != nil) {
		if (!CGeneral::faststrcmp(line, "end"))
			section = SECTION_NONE;
		else
			switch (section) {
			case SECTION_NONE:
				if (!CGeneral::faststrcmp(line, "info"))
					section = SECTION_INFO;
				if (!CGeneral::faststrcmp(line, "model"))
					section = SECTION_MODEL;
				if (!CGeneral::faststrcmp(line, "text"))
					section = SECTION_TEXT;
				if (!CGeneral::faststrcmp(line, "uncompress"))
					section = SECTION_UNCOMPRESS;
				if (!CGeneral::faststrcmp(line, "attach"))
					section = SECTION_ATTACH;
				if (!CGeneral::faststrcmp(line, "remove"))
					section = SECTION_REMOVE;
				if (!CGeneral::faststrcmp(line, "peffect"))
					section = SECTION_PEFFECT;
				if (!CGeneral::faststrcmp(line, "extracol"))
					section = SECTION_EXTRACOL;
				break;
			case SECTION_EXTRACOL:
				if (!extraColourSet) {
					int32 colour;
					sscanf(line, "%d", &colour);
					if (colour != 0) {
						colour--;
						extraColourSet = true;
						pTimeCycle->StartExtraColour(colour, false);
					}
				}
				break;
			case SECTION_INFO:
				if (!CGeneral::faststrncmp(line, "offset", 6)) {
					float x, y, z;
					sscanf(line + 7, "%f %f %f", &x, &y, &z);
					FindPlayerPed();
					ms_cutsceneOffset = CVector(x, y, z);
				}
				break;
			case SECTION_MODEL: {
				int32 id;
				char objectName[32], animName[32];
				bool first = true;
				sscanf(strtok(line, " ,"), "%d", &id);
				char *token = strtok(nil, " ,");
				strcpy(objectName, token);
				token = strtok(nil, " ,");
				strlwr(objectName);
				while (token) {
					animName[0] = '\0';
					strcpy(animName, token);
					strlwr(animName);
					strcpy(ms_cLoadObjectName[ms_numLoadObjectNames], objectName);
					strcpy(ms_cLoadAnimName[ms_numLoadObjectNames], animName);
					if (first) {
						first = false;
						ms_iModelIndex[ms_numLoadObjectNames] = 2;
						ms_bAnimOnly[ms_numLoadObjectNames] = false;
					} else {
						ms_bAnimOnly[ms_numLoadObjectNames] = true;
						ms_iModelIndex[ms_numLoadObjectNames] = 3;
					}
					ms_numLoadObjectNames++;
					token = strtok(nil, " ,");
				}
				break;
			}
			case SECTION_TEXT: {
				int32 start, duration;
				char key[16];
				sscanf(line, "%d,%d,%s", &start, &duration, key);
				for (uint8 i = 0; i < strlen(key); i++)
					if (key[i] >= 'a' && key[i] <= 'z')
						key[i] -= 'a' - 'A';
				strcpy(ms_cTextOutput[ms_numTextOutput].key, key);
				ms_iTextStartTime[ms_numTextOutput] = start;
				ms_iTextDuration[ms_numTextOutput] = duration;
				ms_numTextOutput++;
				break;
			}
			case SECTION_UNCOMPRESS: LoadAnimationUncompressed(strtok(line, " ,")); break;
			case SECTION_ATTACH: {
				int32 attachTo, object, bone;
				sscanf(line, "%d,%d,%d", &attachTo, &object, &bone);
				ms_attachInfo[ms_numAttachedObjects].m_attachTo = attachTo;
				ms_attachInfo[ms_numAttachedObjects].m_object = object;
				ms_attachInfo[ms_numAttachedObjects].m_bone = bone;
				ms_numAttachedObjects++;
				break;
			}
			case SECTION_REMOVE: {
				float x, y, z;
				char name[32];
				sscanf(line, "%f,%f,%f,%s", &x, &y, &z, name);
				ms_hideInfo[ms_iNumHiddenEntities].x = x;
				ms_hideInfo[ms_iNumHiddenEntities].y = y;
				ms_hideInfo[ms_iNumHiddenEntities].z = z;
				strcpy(ms_hideInfo[ms_iNumHiddenEntities].name, name);
				ms_iNumHiddenEntities++;
				break;
			}
			case SECTION_PEFFECT: {
				char name[32], name2[32];
				memset(name, 0, sizeof(name));
				memset(name2, 0, sizeof(name2));
				strncpy(name, strtok(line, ","), 31);
				int32 a = atoi(strtok(nil, ","));
				int32 b = atoi(strtok(nil, ","));
				int32 c = atoi(strtok(nil, ","));
				strncpy(name2, strtok(nil, ","), 31);
				float f1 = atof(strtok(nil, ","));
				float f2 = atof(strtok(nil, ","));
				float f3 = atof(strtok(nil, ","));
				float f4 = atof(strtok(nil, ","));
				float f5 = atof(strtok(nil, ","));
				float f6 = atof(strtok(nil, ","));
				ms_particleEffects[ms_numParticleEffects].unk_20 = 0;
				ms_particleEffects[ms_numParticleEffects].unk_24[0] = a;
				ms_particleEffects[ms_numParticleEffects].unk_24[1] = b;
				ms_particleEffects[ms_numParticleEffects].unk_24[2] = c;
				strcpy(ms_particleEffects[ms_numParticleEffects].name2, name2);
				ms_particleEffects[ms_numParticleEffects].unk_50[0] = f1;
				ms_particleEffects[ms_numParticleEffects].unk_50[1] = f2;
				ms_particleEffects[ms_numParticleEffects].unk_50[2] = f3;
				ms_particleEffects[ms_numParticleEffects].unk_50[3] = f4;
				ms_particleEffects[ms_numParticleEffects].unk_50[4] = f5;
				ms_particleEffects[ms_numParticleEffects].unk_50[5] = f6;
				ms_particleEffects[ms_numParticleEffects].unk_68 = 0;
				ms_particleEffects[ms_numParticleEffects].unk_6C = 0;
				strcpy(ms_particleEffects[ms_numParticleEffects].name, name);
				ms_numParticleEffects++;
				break;
			}
			}
	}
	delete[] buffer;

	for (i = 0; i < ms_numExtraModels; i++) {
		strcpy(ms_cLoadObjectName[ms_numLoadObjectNames], ms_cExtraObjectName[i]);
		strcpy(ms_cLoadAnimName[ms_numLoadObjectNames], ms_cExtraAnimName[i]);
		ms_iModelIndex[ms_numLoadObjectNames] = 2;
		ms_numLoadObjectNames++;
	}
	ms_numExtraModels = 0;

	if (ms_numLoadObjectNames == 0) {
		LoadCutsceneData_postload();
		return;
	}

	for (i = 0; i < ms_numLoadObjectNames; i++) {
		if (strcasecmp(ms_cLoadObjectName[i], "csplay") == 0)
			ms_iModelIndex[i] = 1;
		else if (ms_iModelIndex[i] == 2) {
			int32 id;
			if (CModelInfo::GetModelInfo(ms_cLoadObjectName[i], &id)) {
				ms_iModelIndex[i] = id;
				CStreaming::RequestModel(id, STREAMFLAGS_SCRIPTOWNED | STREAMFLAGS_DEPENDENCY | STREAMFLAGS_PRIORITY);
			} else {
				ms_iModelIndex[i] = MI_CUTOBJ01 + numSpecialModels;
				CStreaming::RequestSpecialModel(MI_CUTOBJ01 + numSpecialModels, ms_cLoadObjectName[i],
					STREAMFLAGS_SCRIPTOWNED | STREAMFLAGS_DEPENDENCY | STREAMFLAGS_PRIORITY);
				numSpecialModels++;
				while (CStreaming::HasModelLoaded(MI_CUTOBJ01 + numSpecialModels))
					numSpecialModels++;
			}
		} else if (ms_iModelIndex[i] == 3)
			ms_iModelIndex[i] = ms_iModelIndex[i - 1];
	}
	CStreaming::LoadAllRequestedModels(true);
	ms_cutsceneLoadStatus = CUTSCENE_LOADING;
}

// 0x357388
void
CCutsceneMgr::HideRequestedObjects()
{
	int32 num = ms_iNumHiddenEntities;
	ms_iNumHiddenEntities = 0;
	for (int32 i = 0; i < num; i++) {
		int32 id;
		if (CModelInfo::GetModelInfo(ms_hideInfo[i].name, &id)) {
			CEntity *objects[32];
			int16 numObjects;
			CWorld::FindObjectsOfTypeInRange(id, CVector(ms_hideInfo[i].x, ms_hideInfo[i].y, ms_hideInfo[i].z), 1.5f,
				true, &numObjects, 32, objects, true, false, false, true, true);
			for (int32 j = 0; j < numObjects; j++) {
				if (objects[j]->bIsVisible) {
					ms_pHiddenEntities[ms_iNumHiddenEntities] = objects[j];
					objects[j]->RegisterReference(&ms_pHiddenEntities[ms_iNumHiddenEntities]);
					ms_pHiddenEntities[ms_iNumHiddenEntities]->bIsVisible = false;
					ms_iNumHiddenEntities++;
				}
			}
		}
	}
}

// 0x357530
void
CCutsceneMgr::LoadCutsceneData_postload()
{
	uint32 offset, size;

	CMessages::ClearThisBigPrintNow(0);
	CPopulation::PedDensityMultiplier = 0.0f;
	CCarCtrl::CarDensityMultiplier = 0.0f;
	CStreaming::ms_disableStreaming = false;

	RslStream *stream = RslStreamOpen(rslSTREAMFILENAME, rslSTREAMREAD, "ANIM\\CUTS.IMG");
	sprintf(gString, "%s.IFP", ms_cutsceneName);
	if (ms_pCutsceneDir->FindItem(gString, offset, size)) {
		CStreaming::MakeSpaceFor(size << 10);
		CStreaming::ImGonnaUseStreamingMemory();
		RslStreamSkip(stream, offset << 11);
		CAnimManager::LoadAnimFile(stream, true, ms_aUncompressedCutsceneAnims);
		ms_cutsceneAssociations.CreateAssociations(ms_cutsceneName, ms_cLoadAnimName[0], ms_cLoadObjectName[0], 32);
		CStreaming::IHaveUsedStreamingMemory();
		ms_animLoaded = true;
	} else
		ms_animLoaded = false;
	RslStreamClose(stream, nil);

	uintptr file = CFileMgr::OpenFile("ANIM\\CUTS.IMG", "rb");
	sprintf(gString, "%s.DAT", ms_cutsceneName);
	if (ms_pCutsceneDir->FindItem(gString, offset, size)) {
		CStreaming::ImGonnaUseStreamingMemory();
		CFileMgr::Seek(file, offset << 11, 0);
		TheCamera.LoadPathSplines(file);
		CStreaming::IHaveUsedStreamingMemory();
		ms_loaded = true;
	} else
		ms_loaded = false;
	CFileMgr::CloseFile(file);

	ms_cutsceneTimer = 0.0f;
	ms_cutsceneLoadStatus = CUTSCENE_LOADED;
	FindPlayerPed()->m_Wanted.ClearQdCrimes();
}

// 0x357720
void
CCutsceneMgr::LoadCutsceneData_loading()
{
	int32 i;
	for (i = 0; i < ms_numLoadObjectNames; i++)
		if (IsCutsceneModel(ms_iModelIndex[i]) && !CStreaming::HasModelLoaded(ms_iModelIndex[i]))
			return;

	LoadCutsceneData_postload();
	CCutsceneObject *object PC_ONLY(= nil); //! @bug no value if the first entry has only an animation
	for (i = 0; i < ms_numLoadObjectNames; i++) {
		if (!ms_bAnimOnly[i])
			object = CreateCutsceneObject(ms_iModelIndex[i]);
		if (PC_ONLY(object &&) ms_cLoadAnimName[i][0] != '\0')
			SetCutsceneAnim(ms_cLoadAnimName[i], object);
	}
	for (i = 0; i < ms_numAttachedObjects; i++)
		AttachObjectToBone(ms_pCutsceneObjects[ms_attachInfo[i].m_object],
			ms_pCutsceneObjects[ms_attachInfo[i].m_attachTo], ms_attachInfo[i].m_bone);
}

// 0x357890
void
CCutsceneMgr::LoadCutsceneData_overlay(const char *name)
{
	CTimer::Suspend();
	ms_cutsceneProcessing = true;
	ms_wasCutsceneSkipped = false;
	if (!ms_bWeaponsSaved)
		CStreaming::RemoveCurrentZonesModels();
	CStreaming::RemoveUnusedModelsInLoadedList();
	strcpy(ms_cutsceneName, name);
	LoadCutsceneData_preload();
	CTimer::Resume();
}

// 0x357900
void
CCutsceneMgr::DeleteCutsceneData_overlay()
{
	if (ms_cutsceneLoadStatus == CUTSCENE_NOT_LOADED)
		return;

	CTimer::Suspend();
	CPopulation::PedDensityMultiplier = ms_fSavedPedDensity;
	CCarCtrl::CarDensityMultiplier = ms_fSavedCarDensity;
	if (ms_bSavedExtraColourOn)
		pTimeCycle->StartExtraColour(ms_iSavedExtraColour, false);
	else
		pTimeCycle->StopExtraColour(false);

	for (int32 i = 0; i < ms_iNumHiddenEntities; i++) {
		if (ms_pHiddenEntities[i]) {
			ms_pHiddenEntities[i]->CleanUpOldReference(&ms_pHiddenEntities[i]);
			//! MAYBE: a variable of its own is needed for the match
			bool visible = true;
			ms_pHiddenEntities[i]->bIsVisible = visible;
		}
	}
	ms_iNumHiddenEntities = 0;
	ms_numParticleEffects = 0;
	CMessages::ClearMessages();
	CRubbish::SetVisibility(true);
	ms_cutsceneProcessing = false;
	ms_useLodMultiplier = false;
	ms_useCutsceneShadows = false;

	for (--ms_numCutsceneObjs; ms_numCutsceneObjs != -1; --ms_numCutsceneObjs) {
		CWorld::Remove(ms_pCutsceneObjects[ms_numCutsceneObjs]);
		ms_pCutsceneObjects[ms_numCutsceneObjs]->DeleteRslObject();
		delete ms_pCutsceneObjects[ms_numCutsceneObjs];
		ms_pCutsceneObjects[ms_numCutsceneObjs] = nil;
	}
	ms_numCutsceneObjs = 0;

	if (ms_animLoaded)
		CAnimManager::RemoveLastAnimFile(true);
	ms_animLoaded = false;
	ms_cutsceneAssociations.DestroyAssociations();
	ms_aUncompressedCutsceneAnims[0][0] = '\0';
	ms_numUncompressedCutsceneAnims = 0;

	if (ms_loaded) {
		TheCamera.RestoreWithJumpCut(true);
		TheCamera.SetWideScreenOff();
		TheCamera.DeleteCutSceneCamDataMemory();
	}
	ms_cutsceneLoadStatus = CUTSCENE_NOT_LOADED;
	ms_running = false;
	CEntity *ped = FindPlayerPed();
	CPlayerInfo *info = &CWorld::Players[CWorld::PlayerInFocus];
	ped->bIsVisible = true;
	CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_CUTSCENE);
	info->MakePlayerSafe(false);

	if (CGeneral::faststricmp(ms_cutsceneName, "finale")) {
		DMAudio.StopCutSceneMusic();
		DMAudio.ChangeMusicMode(1);
	}
	CStreaming::ms_disableStreaming = false;
	CWorld::bProcessCutsceneOnly = false;
	CPad::GetPad(0)->Clear(false);

	if (ms_bWeaponsSaved) {
		CStreaming::LoadInitialPeds();
		CStreaming::LoadInitialWeapons();
		CStreaming::LoadInitialVehicles();
		ms_bWeaponsSaved = false;
		CPlayerPed *player = FindPlayerPed();
		for (int32 i = 0; i < gNumberOfSavedWeapons; i++) {
			int32 model = CWeaponInfo::GetWeaponInfo(gSavedWeaponIDs[i])->m_nModelId;
			uint8 flags = CStreaming::mspInst->ms_aInfoForModel[model].m_flags;
			CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
			CStreaming::LoadAllRequestedModels(false);
			if (CWeaponInfo::GetWeaponInfo(gSavedWeaponIDs[i])->m_nModel2Id != -1) {
				CStreaming::RequestModel(CWeaponInfo::GetWeaponInfo(gSavedWeaponIDs[i])->m_nModel2Id, 0);
				CStreaming::LoadAllRequestedModels(false);
			}
			if (!(flags & STREAMFLAGS_DONT_REMOVE))
				CStreaming::SetModelIsDeletable(model);
			player->GiveWeapon(gSavedWeaponIDs[i], gSavedWeaponAmmo[i], true);
		}
		gNumberOfSavedWeapons = 0;
	}

	for (int32 i = 0; i < ms_numLoadObjectNames; i++)
		CStreaming::SetMissionDoesntRequireModel(ms_iModelIndex[i]);
	CStreaming::SetMissionDoesntRequireModel(1);
	CStreaming::StreamZoneModels(FindPlayerCoors());
	CTimer::Resume();
}

// 0x357DF0
RslElement *
CalculateBoundingSphereRadiusCB(RslElement *element, void *data)
{
	if (RslGeometryGetSkin(RslElementGetGeometry(element))) {
		for (int32 i = 0; i < RslGeometryCountMaterials(RslElementGetGeometry(element)); i++) {
			RslMatFX *matfx = RslMaterialGetMatFX(RslGeometryGetMaterial(RslElementGetGeometry(element), i));
			if (matfx)
				RslMatFXSetType(matfx, 0);
		}
	}
	float radius = RslElementGetBoundingSphere(element)->radius;
	RslV3 centre = RslElementGetBoundingSphere(element)->center;
	RslNode *node = RslElementGetNode(element);
	while (RslNodeGetParent(node)) {
		RslV3TransformPoints(&centre, &centre, 1, RslNodeGetMatrix(node));
		node = RslNodeGetParent(node);
	}
	radius += Sqrt(centre.x * centre.x + centre.y * centre.y + centre.z * centre.z);
	if (*(float *)data < radius)
		*(float *)data = radius;
	return element;
}

// 0x357F28
void
UpdateCutsceneObjectBoundingBox(RslElementGroup *group, int32 modelId)
{
	float radius = CTempColModels::ms_colModelCutObj[modelId - MI_CUTOBJ01].GetBoundSphere().radius;
	float limit = radius;
	RslElementGroupForAllElements(group, CalculateBoundingSphereRadiusCB, &radius);
	if (limit < 20.0f)
		limit = 20.0f;
	if (radius > limit) {
		DebugPrintf("Limiting cutscene object radius %f\n", radius);
		radius = limit;
	}
	CTempColModels::ms_colModelCutObj[modelId - MI_CUTOBJ01].GetBoundSphere().radius = radius;
	CTempColModels::ms_colModelCutObj[modelId - MI_CUTOBJ01].GetBoundBox().min = CVector(-radius, -radius, -radius);
	CTempColModels::ms_colModelCutObj[modelId - MI_CUTOBJ01].GetBoundBox().max = CVector(radius, radius, radius);
}

// 0x358060
CCutsceneObject *
CCutsceneMgr::CreateCutsceneObject(int32 modelId)
{
	CStreaming::ImGonnaUseStreamingMemory();
	if (IsCutsceneModel(modelId)) {
		CModelInfo::GetModelInfo(modelId)->SetColModel(&CUTOBJ_COLMODEL(modelId), false);
		RslElementGroup *group = (RslElementGroup *)CModelInfo::GetModelInfo(modelId)->GetRslObject();
		CUTOBJ_COLMODEL(modelId).boundingSphere.radius = 0.0f;
		UpdateCutsceneObjectBoundingBox(group, modelId);
	}
	CCutsceneObject *object = new CCutsceneObject;
	object->SetModelIndex(modelId);
	if (ms_useCutsceneShadows)
		object->CreateShadow();
	ms_pCutsceneObjects[ms_numCutsceneObjs] = object;
	ms_numCutsceneObjs++;
	CStreaming::IHaveUsedStreamingMemory();
	return object;
}

// 0x3581A8
void
CCutsceneMgr::SetCutsceneAnim(const char *animName, CObject *object)
{
	RslElementGroup *group = (RslElementGroup *)object->m_rslObject;
	DebugPrintf("Give cutscene anim %s\n", animName);
	CStreaming::ImGonnaUseStreamingMemory();
	CAnimBlendAssociation *assoc = ms_cutsceneAssociations.CopyAnimation(animName);
	CStreaming::IHaveUsedStreamingMemory();
	assoc->SetCurrentTime(0.0f);
	assoc->flags |= ASSOC_HAS_TRANSLATION;
	assoc->flags &= ~ASSOC_RUNNING;
	RslElementGroupGetAnimBlend(group)->PrependLink((CAnimBlendLink *)assoc);
}

// 0x358240
void
CCutsceneMgr::SetCutsceneAnimToLoop(const char *animName)
{
	ms_cutsceneAssociations.GetAnimation(animName)->flags |= ASSOC_REPEAT;
}

// 0x358270
void
CCutsceneMgr::AttachObjectToBone(CObject *object, CObject *attachTo, int32 bone)
{
	RslTAnimTree *tree = GetAnimTreeFromSkinElementGroup((RslElementGroup *)attachTo->m_rslObject);
	int32 id = RslTAnimIDGetIndex(tree, bone);
	((CCutsceneObject *)object)->m_pAttachTo = attachTo;
	((CCutsceneObject *)object)->m_attachMatrix = id;
}

// 0x3582C8
void
CCutsceneMgr::AttachObjectToFrame(CObject *object, CEntity *attachTo, const char *frame)
{
	AnimBlendNodeData *data = RslAnimBlendElementGroupFindNodeByName((RslElementGroup *)attachTo->m_rslObject, frame);
	((CCutsceneObject *)object)->m_pAttachNode = (RslNode *)data->hanimFrame; // a node where the object has no skeleton
	((CCutsceneObject *)object)->m_pAttachTo = nil;
}

// 0x358300
void
CCutsceneMgr::AttachObjectToParent(CObject *object, CEntity *attachTo)
{
	((CCutsceneObject *)object)->m_pAttachNode = RslObjectGetParent(attachTo->m_rslObject);
	((CCutsceneObject *)object)->m_pAttachTo = nil;
}

// 0x358318
void
CCutsceneMgr::StartCutscene()
{
	ms_cutscenePlayStatus = CUTSCENE_PLAY_START;
	if (ms_loaded) {
		TheCamera.SetWideScreenOn();
		CHud::SetHelpMessage(nil, true, false, true);
	}
}

inline void
GetTranslation(CVector &v, const CompressedAnimVector &c)
{
	v.x = CompressedFloatToFloat(c.x);
	v.y = CompressedFloatToFloat(c.y);
	v.z = CompressedFloatToFloat(c.z);
}

// 0x358360
bool
CCutsceneMgr::SetupCutsceneToStart()
{
	int32 i = ms_numCutsceneObjs;
	if (ms_loaded) {
		TheCamera.SetCamCutSceneOffSet(ms_cutsceneOffset);
		TheCamera.TakeControlWithSpline(2);
		TheCamera.SetWideScreenOn();
		CHud::SetHelpMessage(nil, true, false, true);
	}
	ms_cutsceneOffset.z += 1.0f;
	for (; i--;) {
		CAnimBlendAssociation *assoc =
			RslAnimBlendElementGroupGetFirstAssociation((RslElementGroup *)ms_pCutsceneObjects[i]->m_rslObject);
		if (assoc) {
			if (ms_pCutsceneObjects[i]->m_pAttachNode)
				assoc->flags &= ~ASSOC_HAS_TRANSLATION;
			else {
				CVector trans;
				GetTranslation(trans, ((KeyFrameTrans *)assoc->hierarchy->sequences->GetKeyFrame(0))->translation);
				ms_pCutsceneObjects[i]->SetTranslateOnly(ms_cutsceneOffset + trans);
				ms_pCutsceneObjects[i]->m_vecOffset = ms_cutsceneOffset + trans;
			}
			assoc->SetRun();
		} else {
			ms_pCutsceneObjects[i]->SetTranslateOnly(ms_cutsceneOffset);
			ms_pCutsceneObjects[i]->m_vecOffset = ms_cutsceneOffset;
		}
		CWorld::Add(ms_pCutsceneObjects[i]);
		if (RslObjectGetType((RslObject *)ms_pCutsceneObjects[i]->m_rslObject) == RSL_ELEMENTGROUP)
			ms_pCutsceneObjects[i]->UpdateRslTAnim();
	}
	CTimer::Update();
	CTimer::Update();
	ms_cutsceneTimer = 0.0f;
	ms_running = true;
	ms_iSkipFadeTime = 0;
	ms_bSkipping = false;
	return true;
}

// 0x358600
void
CCutsceneMgr::Update_overlay()
{
	if (ms_cutsceneLoadStatus == CUTSCENE_LOADING) {
		DebugPrintf("Loading Cutscene...\n");
		CTimer::Suspend();
		LoadCutsceneData_loading();
		CTimer::Resume();
		return;
	}
	if (ms_cutsceneLoadStatus != CUTSCENE_LOADED) {
		DebugPrintf("Cutscene Not Loaded!\n");
		return;
	}

	switch (ms_cutscenePlayStatus) {
	case 1:
		SetupCutsceneToStart();
		HideRequestedObjects();
		ms_cutscenePlayStatus++;
		break;
	case 2:
	case 3: ms_cutscenePlayStatus++; break;
	case 4:
		ms_cutscenePlayStatus = 0;
		if (CGeneral::faststricmp(ms_cutsceneName, "finale"))
			DMAudio.PlayPreloadedCutSceneMusic();
		break;
	}

	if (ms_running) {
		ms_cutsceneTimer += CTimer::GetTimeStepNonClippedInSeconds();
		uint32 time = GetCutsceneTimeInMilleseconds();
		if (ms_currTextOutput < ms_numTextOutput && ms_iTextStartTime[ms_currTextOutput] < time) {
			CMessages::AddMessageJumpQ(TheText.Get(ms_cTextOutput[ms_currTextOutput].key),
				ms_iTextDuration[ms_currTextOutput], 1, false, true);
			ms_currTextOutput++;
		}

		for (int32 i = 0; i < ms_numCutsceneObjs; i++) {
			int32 id = ms_pCutsceneObjects[i]->GetModelIndex();
			if (IsCutsceneModel(id))
				UpdateCutsceneObjectBoundingBox((RslElementGroup *)ms_pCutsceneObjects[i]->m_rslObject, id);
		}

		if (ms_loaded && CGeneral::faststricmp(ms_cutsceneName, "finale") &&
			TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FLYBY && ms_cutsceneLoadStatus == CUTSCENE_LOADED) {
			if (TheCamera.GetCutSceneFinishTime() < time + 1000 && !gbCutsceneFadeStarted) {
				gbCutsceneFadeStarted = true;
				TheCamera.Fade(1.0f, 0);
			}
			if (ms_bSkipping) {
				ms_iSkipFadeTime -= CTimer::GetTimeStepInMilliseconds();
				if (ms_iSkipFadeTime < 0) {
					CHud::m_BigMessage[1][0] = 0;
					ms_wasCutsceneSkipped = true;
					FinishCutscene();
					ms_bSkipping = false;
					ms_iSkipFadeTime = 0;
				}
			} else if (IsCutsceneSkipButtonBeingPressed() && PresubBodge()) {
				ms_bSkipping = true;
				ms_iSkipFadeTime = 1000;
				TheCamera.Fade(1.0f, 0);
			}
		}
	}
}

// 0x358A50
bool
CCutsceneMgr::PresubBodge()
{
	return true;
}

// 0x358A58
void
CCutsceneMgr::FinishCutscene()
{
	if (ms_loaded) {
		ms_cutsceneTimer = TheCamera.GetCutSceneFinishTime() * 0.001f;
		TheCamera.FinishCutscene();
	}
	CPlayerPed *player = FindPlayerPed();
	CPlayerInfo *info = &CWorld::Players[CWorld::PlayerInFocus];
	player->bIsVisible = true;
	info->MakePlayerSafe(false);
}

// 0x358B18
uint32
CCutsceneMgr::GetCutsceneTimeInMilleseconds()
{
	return ms_cutsceneTimer * 1000.0f;
}

// 0x358B48
bool
CCutsceneMgr::HasCutsceneFinished()
{
	if (ms_loaded)
		return TheCamera.GetPositionAlongSpline() == 1.0f;
	return true;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
char CCutsceneMgr::ms_cutsceneName[8]; // 0x3DA208
float CCutsceneMgr::ms_fSavedPedDensity; // 0x3DA210
float CCutsceneMgr::ms_fSavedCarDensity; // 0x3DA214
int32 CCutsceneMgr::ms_numAttachedObjects; // 0x3DA218
float CCutsceneMgr::ms_cutsceneTimer; // 0x3DA21C
CVector CCutsceneMgr::ms_cutsceneOffset; // 0x638EE0
CCutsceneObject *CCutsceneMgr::ms_pCutsceneObjects[50]; // 0x661848
char CCutsceneMgr::ms_cExtraObjectName[50][32]; // 0x667B28
char CCutsceneMgr::ms_cExtraAnimName[50][32]; // 0x668168
char CCutsceneMgr::ms_aUncompressedCutsceneAnims[8][32]; // 0x6687A8
int32 CCutsceneMgr::ms_iModelIndex[50]; // 0x671020
char CCutsceneMgr::ms_cLoadAnimName[50][32]; // 0x6710E8
bool CCutsceneMgr::ms_bAnimOnly[50]; // 0x671728
char CCutsceneMgr::ms_cLoadObjectName[50][32]; // 0x6717F0
CCutsceneMgr::TextOutput CCutsceneMgr::ms_cTextOutput[64]; // 0x671E30
uint32 CCutsceneMgr::ms_iTextStartTime[64]; // 0x672030
int32 CCutsceneMgr::ms_iTextDuration[64]; // 0x672130
CCutsceneMgr::AttachInfo CCutsceneMgr::ms_attachInfo[50]; // 0x672230
CCutsceneMgr::HideInfo CCutsceneMgr::ms_hideInfo[50]; // 0x672488
CCutsceneMgr::ParticleEffectInfo CCutsceneMgr::ms_particleEffects[8]; // 0x672D20
CEntity *CCutsceneMgr::ms_pHiddenEntities[50]; // 0x6730A0
