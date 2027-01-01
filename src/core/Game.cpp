// Game.cpp: start, restart and the frame of the game
#include "illegalcopy.h"
#include "tostring.h"
#include "game.h"
#include "accident.h"
#include "camera.h"
#include "carctrl.h"
#include "clock.h"
#include "clouds.h"
#include "coronas.h"
#include "credits.h"
#include "dmaudio.h"
#include "collision.h"
#include "eventlist.h"
#include "filemgr.h"
#include "fire.h"
#include "font.h"
#include "frontend.h"
#include "gangs.h"
#include "heap.h"
#include "hud.h"
#include "messages.h"
#include "particle.h"
#include "particleobject.h"
#include "phones.h"
#include "pickups.h"
#include "playerinfo.h"
#include "pools.h"
#include "population.h"
#include "radar.h"
#include "render.h"
#include "renderer.h"
#include "rubbish.h"
#include "shadows.h"
#include "sprite2d.h"
#include "stats.h"
#include "streaming.h"
#include "text.h"
#include "timecycle.h"
#include "timer.h"
#include "volatileram.h"
#include "weapon.h"
#include "weather.h"
#include "world.h"
#include "worldstream.h"
#include "ZoneCull.h"
#include "glass.h"
#include "zones.h"

#include "script.h"
#include "garages.h"
#include "gamelogic.h"
#include "scriptpath.h"
#include "setpieces.h"
#include "onscreentimer.h"
#include "restart.h"
#include "cargen.h"
#include "routenode.h"
#include "roadblocks.h"
#include "antennas.h"
#include "heli.h"
#include "cranes.h"
#include "fluff.h"
#include "ropes.h"
#include "watercannon.h"
#include "ferry.h"
#include "plane.h"
#include "weaponeffects.h"
#include "bridge.h"
#include "tempcolmodels.h"
#include "windmodifiers.h"
#include "skidmarks.h"
#include "train.h"
#include "audiomanager.h"
#ifdef LCS_LIBRW
#include "../extras/missionretry.h"
#include "../extras/typedcheats.h"
#endif
extern CTempColModels *gpTempColModels;

void ResetLoadingScreenBar();
void LoadingScreen(const char *text1, const char *text2, const char *splash,
	int32 unused); // 1f5270, the tables call it CMenuManager::MessageScreen
RslTexture *LoadSplash(const char *name);
bool DoRslStuffBeginFrame(
	int16 topRed, int16 topGreen, int16 topBlue, int16 bottomRed, int16 bottomGreen, int16 bottomBlue, int16 alpha);
void DoRslStuffEndFrame(bool);
void InitRadioStationPositionList();
bool RestoreForStartLoad();  // 2f7840
void DmaStartChain(void *chain, uint32 mode); // 18a140, name ours
void DmaWait();    // 18a120, name ours
void DebugInitTextBuffer();  // 1f2ea8
uint32 GetTimeInMicroseconds(); // 2b50d0, in Timer.cpp
void unk_18B718(int32);   // empty
void unk_2E2A58();   // empty
void unk_1CAF28();   // empty

extern bool b_FoundRecentSavedGameWantToLoad;
extern int32 gbSplashOnScreen;  // 3d505c, name ours
extern bool gbLoadCancelled;  // 3da198, name ours
extern int32 gUnk3D9200, gUnk3D9204;
extern char gaDatFile[];  // 670a78, name ours
extern uint8 gaGifStart[];  // 3865f0

bool gGameInit = false;

bool CGame::bDemoMode = true; // 0x3D842C
eLevelName CGame::currLevel;
int32 CGame::currArea = AREA_MAIN_MAP;
bool CGame::nastyGame = true; // 0x3D8434

extern "C" void CdStreamInit(int32 numChannels);
void LightsCreate();
void LoadResourceImage();
RslCamera *CameraCreate(int32 width, int32 height, int32 depth);
void CameraSize(RslCamera *camera, void *rect, float viewWindow, float aspectRatio);
extern bool gbInitialisingLanguage; // 3d5084, in Main.cpp

// 0x2FAC78
bool
CGame::InitialiseOnceBeforeRsl3DEngine()
{
	CdStreamInit(6);
	CFileMgr::Initialise();
	debug("size of matrix %d\n", sizeof(CMatrix));
	debug("size of placeable %d\n", sizeof(CPlaceable));
	debug("size of entity %d\n", sizeof(CEntity));
	debug("size of building %d\n", sizeof(CBuilding));
	debug("size of dummy %d\n", sizeof(CDummy));
	return true;
}

// 0x2FACF0
bool
CGame::InitialiseRsl3DEngine()
{
	Scene.camera = CameraCreate(640, 448, true);
	if (Scene.camera == nil)
		return false;
	RslCameraSetFarClipPlane(Scene.camera, 2000.0f);
	RslCameraSetNearClipPlane(Scene.camera, 0.9f);
	CameraSize(Scene.camera, nil, 0.7f, 4.0f / 3.0f);
	LightsCreate();
	CVisibilityComponents::Initialise();
	LoadResourceImage();
	CTexListStore::Initialise();
	gMainHeap.PushMemId(12);
	CFont::Initialise();
	if (!gbInitialisingLanguage)
		CHud::Initialise();
	gMainHeap.PopMemId();
	return true;
}

// 0x2FADD8
bool
CGame::InitialiseOnceAfterRsl3DEngine()
{
	TheText.Load();
	CTimer::Initialise();
	gpTempColModels->Initialise();
	DMAudio.Initialise();
	return true;
}

// 0x2FAE40. Returns what CTheScripts::Init says
int32
CGame::Initialise(const char *datFile)
{
	ResetLoadingScreenBar();
#ifndef LCS_LIBRW
	DmaStartChain(gaGifStart, 0x40000040);
#endif
	strcpy(gaDatFile, datFile);
	CPools::Initialise();
	gGameInit = true;
#ifndef LCS_LIBRW
	DmaWait();
#endif
	currLevel = LEVEL_INDUSTRIAL;
	currArea = AREA_MAIN_MAP;

	gMainHeap.PushMemId(12);
	LoadingScreen("Loading the Game", "Setup game variables", "loadsc0", 0);
	gMainHeap.PopMemId();
	CGameLogic::InitAtStartOfGame();
	CReferences::Init();
	TheCamera.Init();
	TheCamera.SetRslCamera(Scene.camera);
	DebugInitTextBuffer();
	CScriptPaths::Init();
	CWeather::Init();
	CCollision::Init();
	CSetPieces::Init();
	CUserDisplay::Init();
	CMessages::Init();
	CMessages::ClearAllMessagesDisplayedByGame();
	CRecordDataForGame::Init();
	CRestart::Initialise();

	gMainHeap.PushMemId(2);
	CWorld::Initialise();
	gMainHeap.PopMemId();
	gMainHeap.PushMemId(12);
	CParticle::Initialise();
	gMainHeap.PopMemId();
	gMainHeap.PushMemId(17);
	CCarCtrl::Init();
	gMainHeap.PopMemId();
	gMainHeap.PushMemId(5);
	CPickups::Init();
	CTheCarGenerators::Init();
	gMainHeap.PopMemId();

	for (int32 i = 0; i < 1; i++)
		CWorld::Players[i].Clear();
	CDraw::SetFOV(120.0f);
	CDraw::ms_fLODDistance = 500.0f;

	LoadingScreen("Loading the Game", "Setup streaming", nil, 0);
	CStreaming::LoadAllRequestedModels(false);
	CStreaming::LoadInitialVehicles();
	CStreaming::LoadInitialPeds();
	CStreaming::LoadAllRequestedModels(false);
	CStreaming::LoadAllRequestedModels(false);
	CRouteNode::Initialise();
	CEventList::Initialise();
	CStreaming::LoadInitialWeapons();
	CStreaming::LoadAllRequestedModels(false);
	CRenderer::Init();
	LoadingScreen("Loading the Game", "Setup game variables", nil, 0);
	CRadar::Initialise();
	CRadar::LoadTextures();
	CWeapon::InitialiseWeapons();
	LoadingScreen("Loading the Game", "Setup traffic lights", nil, 0);
	CRoadBlocks::Init();
	LoadingScreen("Loading the Game", "Setup game variables", nil, 0);
	CPopulation::Initialise();
	CWorld::PlayerInFocus = 0;
	CCoronas::Init();
	CShadows::Init();
	CWeaponEffects::Init();
	CSkidmarks::Init();
	CAntennas::Init();
	CGlass::Init();
	gPhoneInfo.Initialise();
	LoadingScreen("Loading the Game", "Load scripts", nil, 0);
	CClock::Initialise(1000);
	gMainHeap.PushMemId(16);
	CStats::Init();
	CGarages::Init();
	int32 loaded = CTheScripts::Init(FrontEndMenuManager.m_bGameRestarted);
	FrontEndMenuManager.m_bGameRestarted = false;
	CGangs::Initialise();
	gMainHeap.PopMemId();
	LoadingScreen("Loading the Game", "Setup game variables", nil, 0);
	CHeli::InitHelis();
	CCranes::InitCranes();
	CMovingThings::Init();
	CDarkel::Init();
	CPacManPickups::Init();
	CRubbish::Init();
	CClouds::Init();
	CSpecialFX::Init();
	CRopes::Init();
	CWaterCannons::Init();
	CBridge::Init();
	LoadingScreen("Loading the Game", "Start script", "loadsc1", 0);
	LoadingScreen("Loading the Game", "Position dynamic objects", nil, 0);
	LoadingScreen("Loading the Game", "Initialise vehicle paths", nil, 0);
	CFerry::InitFerrys();
	CTrain::InitTrains();
	CPlane::InitPlanes();
	DebugPrintf("Loading #1\n");
	CCredits::Init();
	CRecordDataForChase::Init();
	CTheScripts::StartTestScript();
	CTheScripts::Process();
	TheCamera.Process();
	CStreaming::LoadScene(TheCamera.GetPosition());
	DebugPrintf("Loading #2\n");
	LoadingScreen("Loading the Game", "Load scene", nil, 0);
	CCollision::ms_collisionInMemory = currLevel;
	DebugPrintf("Loading #3\n");
	CPad::GetPad(0)->Clear(true);
	CPad::GetPad(1)->Clear(true);
	DebugPrintf("Loading #4\n");
	DMAudio.ChangeMusicMode(1);
	DebugPrintf("Loading #5\n");
	return loaded;
}

// 0x2FB388. Returns what CTheScripts::Init says: true when a game was loaded
int32
CGame::ReInitGameObjectVariables(bool restart)
{
	CClock::Initialise(1000);
	CGameLogic::InitAtStartOfGame();
	TheCamera.Init();
	TheCamera.SetRslCamera(Scene.camera);
	DebugInitTextBuffer();
	CWeather::Init();
	CUserDisplay::Init();
	CMessages::Init();
	CRestart::Initialise();
	CWorld::bDoingCarCollisions = false;
	CHud::ReInitialise();
	CRadar::Initialise();
	CCarCtrl::ReInit();
	CDraw::SetFOV(120.0f);
	CDraw::ms_fLODDistance = 500.0f;
	cWorldStream::Instance()->Reset();
	unk_18B718(0);
	CStreaming::RemoveIslandsNotUsed(LEVEL_INDUSTRIAL);
	CStreaming::RemoveIslandsNotUsed(LEVEL_COMMERCIAL);
	CStreaming::RemoveIslandsNotUsed(LEVEL_SUBURBAN);
	CStreaming::LoadAllRequestedModels(false);
	currArea = AREA_MAIN_MAP;
	CEventList::Initialise();
	CWeapon::InitialiseWeapons();
	CPopulation::Initialise();
	for (int16 i = 0; i < 1; i++)
		CWorld::Players[i].Clear();
	CWorld::PlayerInFocus = 0;
	CAntennas::Init();
	CGlass::Init();
	gPhoneInfo.Initialise();
	CStats::Init();
	gMainHeap.PushMemId(16);
	int32 loaded = CTheScripts::Init(restart);
	CGangs::Initialise();
	gMainHeap.PopMemId();
	CTimer::Initialise();
	CTheCarGenerators::Init();
	CHeli::InitHelis();
	CMovingThings::Init();
	CDarkel::Init();
	CPickups::Init();
	CPacManPickups::Init();
	if (!restart)
		CGarages::Init();
	CSpecialFX::Init();
	CRopes::Init();
	CWaterCannons::Init();
	CScriptPaths::Init();
	CParticle::ReloadConfig();
	DebugPrintf("Reinitialising stuff for multiplayer\n");
	CCranes::InitCranes();
	CPlane::InitPlanes();
	CFerry::InitFerrys();
	CTrain::InitTrains();
	DebugPrintf("Reinitialising stuff for multiplayer DONE\n");
	CPad::GetPad(0)->Clear(true);
	CPad::GetPad(1)->Clear(true);
	return loaded;
}

// 0x2FB600
void
CGame::ShutDownForRestart()
{
	DMAudio.DestroyAllGameCreatedEntities();
	CMovingThings::Shutdown();
	for (int16 i = 0; i < 1; i++)
		CWorld::Players[i].Clear();
	CGarages::SetAllDoorsBackToOriginalHeight();
	CGarages::Shutdown();
	CTheScripts::UndoBuildingSwaps();
	CTheScripts::UndoEntityInvisibilitySettings();
	CWorld::ClearForRestart();
	CGameLogic::ClearShortCut();
	CTimer::Shutdown();
	CStreaming::ReInit();
	CRadar::RemoveRadarSections();
	FrontEndMenuManager.UnloadTextures(true);
	CParticleObject::RemoveAllExpireableParticleObjects();
	CSetPieces::Init();
	unk_2E2A58();
	CSpecialFX::Shutdown();
	CPools::GetPedPool()->ResetFlags();
	CPools::GetVehiclePool()->ResetFlags();
	CPools::GetObjectPool()->ResetFlags();
}

// 0x2FB700
void
CGame::InitialiseWhenRestarting()
{
	DebugPrintf("Initialise when restarting\n");
	CRect rect(0.0f, 0.0f, 640.0f, 448.0f);
	CRGBA white(255, 255, 255, 255);
	CTimer::Initialise();
	CSprite2d::SetRecipNearClip();
	TheCamera.Init();

	if (b_FoundRecentSavedGameWantToLoad == true || !FrontEndMenuManager.m_bGameRestarted) {
		LoadSplash("splash1");
		DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
		DoRslStuffEndFrame(true);
		DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
		DoRslStuffEndFrame(true);
		gbSplashOnScreen = true;
		if (FrontEndMenuManager.m_bGameRestarted || b_FoundRecentSavedGameWantToLoad) {
			RestoreForStartLoad();
			for (int32 i = 0; i < 40 REPLAY(&&!IsRetryLoading()); i++)
				FrontEndMenuManager.DrawLoadingText("FELD_WR", true);
		} else {
			for (int32 i = 0; i < 40; i++)
				FrontEndMenuManager.DrawLoadingText("RESTART", true);
		}
	}
	b_FoundRecentSavedGameWantToLoad = false;

	int32 loaded = ReInitGameObjectVariables(FrontEndMenuManager.m_bGameRestarted);
	if (FrontEndMenuManager.m_bGameRestarted) {
		InitRadioStationPositionList();
		if (loaded == true) {
			DMAudio.ResetTimers(CTimer::GetTimeInMilliseconds());
			CFerry::InitFerrys();
			CTrain::InitTrains();
			CPlane::InitPlanes();
			DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
			int32 i = 0;
			DoRslStuffEndFrame(true);
			DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
			DoRslStuffEndFrame(true);
			for (; i < 70 REPLAY(&&!IsRetryLoading()); i++)
				FrontEndMenuManager.DrawLoadingText("FESZ_LS", true);
		} else {
			if (gbLoadCancelled) {
				gbLoadCancelled = false;
				DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
				DoRslStuffEndFrame(true);
				DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
				DoRslStuffEndFrame(true);
				for (int32 i = 0; i < 70; i++)
					FrontEndMenuManager.DrawLoadingText("FES_LOQ", true);
				TheCamera.SetFadeColour(0, 0, 0);
				ShutDownForRestart();
				CTimer::Stop();
				CTimer::Initialise();
				ReInitGameObjectVariables(false);
				currLevel = LEVEL_GENERIC;
			} else {
				DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
				DoRslStuffEndFrame(true);
				DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255);
				DoRslStuffEndFrame(true);
				for (int32 i = 0; i < 70; i++)
					FrontEndMenuManager.DrawLoadingText("FES_LOE", true);
				TheCamera.SetFadeColour(0, 0, 0);
				ShutDownForRestart();
				CTimer::Stop();
				CTimer::Initialise();
				ReInitGameObjectVariables(false);
				currLevel = LEVEL_GENERIC;
			}
		}
	}
	FrontEndMenuManager.m_bGameRestarted = true;
	CTimer::Update();
	DMAudio.ChangeMusicMode(1);
	gUnk3D9200 = 0;
	gUnk3D9204 = 0;
	DebugPrintf("Initialise when restarting DONE\n");
	gbSplashOnScreen = false;
}

// 0x2FBAF0
void
CGame::Process()
{
	if (FrontEndMenuManager.m_bGameRestarted) {
		CTheScripts::StartTestScript();
		CTheScripts::Process();
		REPLAY(EndOfRetryLoading();)
		TheCamera.Process();
		CStreaming::LoadScene(TheCamera.GetPosition());
		unk_2FBEE0();
		if (!CStreaming::HasModelLoaded(0)) {
			CStreaming::RequestSpecialModel(0, "player", STREAMFLAGS_DEPENDENCY | STREAMFLAGS_DONT_REMOVE);
			CStreaming::LoadAllRequestedModels(false);
		}
		AudioManager.m_bIsPaused = FALSE; // 433d19
		TheCamera.Process();
		CStreaming::LoadScene(TheCamera.GetPosition());
		FrontEndMenuManager.m_bGameRestarted = false;
	}

	CPad::UpdatePads();
	if (cVolatileRam::msInstance.m_lockWanted == true && !cVolatileRam::msInstance.m_locked)
		cVolatileRam::msInstance.Lock(false);
	CCutsceneMgr::Update();
	if (!CCutsceneMgr::IsCutsceneProcessing() && !CTimer::m_CodePause)
		FrontEndMenuManager.Process();
	if (!FrontEndMenuManager.m_bGameRestarted) {
		gpTheZones->Update();
		GetTimeInMicroseconds(); // not used
		CStreaming::Update();
		GetTimeInMicroseconds(); // not used
	}
	CWindModifiers::Number = 0;
	if (CTimer::m_UserPause || CTimer::m_CodePause)
		return;

	CSprite2d::SetRecipNearClip();
	CSprite2d::InitPerFrame();
	CFont::InitPerFrame();
	CRecordDataForGame::SaveOrRetrieveDataForThisFrame();
	CRecordDataForChase::SaveOrRetrieveDataForThisFrame();
	CPad::DoCheats();
	CClock::Update();
	if (!FrontEndMenuManager.m_bGameRestarted)
		CWeather::Update();
	gMainHeap.PushMemId(16);
	CTheScripts::Process();
	gMainHeap.PopMemId();
	if (!FrontEndMenuManager.m_bGameRestarted) {
		CScriptPaths::Update();
		CFerry::UpdateFerrys();
		CTrain::UpdateTrains();
		CPlane::UpdatePlanes();
		CHeli::UpdateHelis();
		CDarkel::Update();
		CSkidmarks::Update();
		CAntennas::Update();
		CGlass::Update();
	}
	CEventList::Update();
	CParticle::Update();
	gFireManager.Update();
	if (!FrontEndMenuManager.m_bGameRestarted) {
		GetTimeInMicroseconds(); // not used
		CPopulation::Update(true);
		uint32 time = CTimer::GetCyclesPerFrame() / CTimer::GetCyclesPerMillisecond(); // not used
	}
	CWeapon::UpdateWeapons();
	if (!CCutsceneMgr::IsRunning())
		CTheCarGenerators::Process();
	CCranes::UpdateCranes();
	CClouds::Update();
	CMovingThings::Update();
	CWaterCannons::Update();
	if (!FrontEndMenuManager.m_bGameRestarted)
		CUserDisplay::Process();
	gMainHeap.PushMemId(2);
	CWorld::Process();
	gMainHeap.PopMemId();
	gAccidentManager.Update();
	unk_1CAF28();
	CPickups::Update();
	CGarages::Update();
	CRubbish::Update();
	CSpecialFX::Update();
	CRopes::Update();
	pTimeCycle->Update();
	CCullZones::Update();
	if (!FrontEndMenuManager.m_bGameRestarted && !FrontEndMenuManager.m_bWantToRestart)
		TheCamera.Process();
	CGameLogic::Update();
	REPLAY(ProcessMissionRetry(); ProcessTypedCheats();)
	CBridge::Update();
	if (!FrontEndMenuManager.m_bGameRestarted) {
		CCoronas::DoSunAndMoon();
		CCoronas::Update();
		CShadows::UpdateStaticShadows();
		CShadows::UpdatePermanentShadows();
		gPhoneInfo.Update();
	}
	gMainHeap.PushMemId(17);
	CCarCtrl::GenerateRandomCars();
	CRoadBlocks::GenerateRoadBlocks();
	CCarCtrl::RemoveDistantCars();
	CCarCtrl::RemoveCarsIfThePoolGetsFull();
	gMainHeap.PopMemId();
}

// 0x2FBEE0
void
CGame::unk_2FBEE0()
{
}

// 0x2FBEE8
bool
CGame::CanSeeOutSideFromCurrArea()
{
	return currArea == AREA_MAIN_MAP || currArea == 4 || currArea == 2 || currArea == 1;
}

// 0x2FBF20
bool
CGame::CanSeeWaterFromCurrArea()
{
	return currArea == AREA_MAIN_MAP || currArea == 2 || currArea == 1;
}

bool CGame::germanGame; // 0x3D8438
bool CGame::frenchGame; // 0x3D843C
bool CGame::noProstitutes; // 0x3D8440
bool CGame::playingIntro; // 0x3D8444
bool gbLoadCancelled; // 0x3DA198
char gaDatFile[544]; // 0x670A78
