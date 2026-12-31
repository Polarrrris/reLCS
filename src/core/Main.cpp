// main.cpp (0x1f5020-0x1f67d0): the loop of the game and what is drawn in each frame
#include "game.h"
#include "camera.h"
#include "clouds.h"
#include "coronas.h"
#include "credits.h"
#include "dmaudio.h"
#include "font.h"
#include "frontend.h"
#include "fluff.h"
#include "general.h"
#include "glass.h"
#include "heap.h"
#include "hud.h"
#include "main.h"
#include "mattrenderer.h"
#include "messages.h"
#include "musicmanager.h"
#include "memorycard.h"
#include "onscreentimer.h"
#include "pad.h"
#include "skeleton.h"
#include "cdfile.h"
#include "particle.h"
#include "pickups.h"
#include "pointlights.h"
#include "render.h"
#include "renderer.h"
#include "rubbish.h"
#include "shadows.h"
#include "skidmarks.h"
#include "sprite2d.h"
#include "text.h"
#include "timecycle.h"
#include "timer.h"
#include "visibility.h"
#include "volatileram.h"
#include "watercannon.h"
#include "waterlevel.h"
#include "weaponeffects.h"
#include "weather.h"
#include "ZoneCull.h"
#include "3dmarkers.h"
#include "antennas.h"
#include "ropes.h"
#include "basestring.h"
#include "chunk.h"
#include "cdstream.h"
#include "memorycard.h"
#include "pools.h"
#include "ped.h"
#include "vehicle.h"
#include "streaming.h"
#include "texlist.h"
#include "usertracks.h"
#include "world.h"
#include "worldstream.h"
#include "script.h"
#include "garages.h"

#ifdef LCS_LIBRW
#include "native.h"
#ifdef LCS_LIBRW
#include "../extras/settings.h"
#endif
#endif

// Functions of the platform code and of files that are not written, only what is called here
CSprite2d *LoadSplash(const char *name);
bool DoRslStuffBeginFrame(
	int16 topRed, int16 topGreen, int16 topBlue, int16 bottomRed, int16 bottomGreen, int16 bottomBlue, int16 alpha);
bool DoRslStuffBeginFrame_Setup(
	int16 topRed, int16 topGreen, int16 topBlue, int16 bottomRed, int16 bottomGreen, int16 bottomBlue, int16 alpha);
void DoRslStuffEndFrame(bool flip);
void DoRslRenderHorizon();
void SetLightsWithTimeOfDayColour();
void DoFade();
void DrawLoadingText();
void gpuFlush();
void CameraSize(RslCamera *camera, void *rect, float viewWindow, float aspectRatio);
RslCamera *RslCameraClear(RslCamera *camera, void *colour, int32 mode); // 0x100740, empty; name after RenderWare
RslCamera *RslCameraSetFogDistance(RslCamera *camera, float distance); // 0x100748, empty
bool Initialise3D(void *param); // 0x1F4D80, name after Vice City, the tables call it CColModel::CalculateTrianglePlanes
bool AttachInput(); // ComponentAttach
int32 GetScreenX(); // 0x2D9AB0
int32 GetTextureScissor(); // 0x2A1BA0
void SetTextureScissor(int32 value); // 0x2A1B90, names ours: a register value for 2D drawing
void WaitForVU1();
void unk_2C9700(); // calls MakeEnvironmentTexture
void unk_325C98(); // empty
void unk_1CAF30(); // empty, probably CFluff::Render or snow
void CdStreamUpdateError();
RslCamera *RslCameraBeginUpdate(RslCamera *camera);
RslCamera *RslCameraEndUpdate(RslCamera *camera);
void RenderScene();
void RenderDebugShit();
void RenderEffects();
void Render2dStuff();
void RenderMenus();
void Render2dStuffAfterFade();
void LoadResourceImage();
bool UnloadResourceImage(); // 0x104970, name ours
void CreateOffscreenTextures(int32 interlace, int32 kind, int16 displayWidth, int16 displayHeight, int16 displayFormat,
	int16 width, int16 height, int16 format, int16 depthFormat); // 0x2D9420
bool DestroyOffscreenTextures(); // 0x2D95E8, name ours
int32 GetVBlankCount(); // 0x2D9350, name ours
float GetTimeInSeconds(); // 0x2B5118, name ours: from the cycle counter
void SkyRegisterFileOnCd(const char *name);
void PlayMovie(const char *name, int32 x, int32 y); // 0x35A020, name ours
uint32 EnsureSpaceForBigFile(uint32 size);
void BeginBatch();
extern "C" void __main();
void ParseArguments(int32 argc, char **argv); // 0x1F30F8, name ours
void unk_1CC5D0();
void unk_146F10();
void unk_1F30F0();
void unk_146F48();
void unk_1F30E0();
void unk_1F30E8();
void unk_1F3F90(); // empty or only for the log
void MoviePlayerOpen();
void MoviePlayerClose(); // 0x359F40, 0x35A000, names ours: called around the films
void InitialiseDiscDirectory();
void unk_1F2EB0(); // empty
void RslTexListSetCurrent(RslTexList *list);
RslTexture *TextureDefaultFind(const char *name);
void SystemInit();
void LoadingScreen(const char *text1, const char *text2, const char *splash, int32 final);
RslTexture *RslTexListFindNamedTexture(RslTexList *list, const char *name);
void InitialiseLanguage();
void PlayIntroMovies(); // 0x1F3728, name ours
void GameInit(bool onlyRenderer);
void GameStart();

volatile bool gbStartNewGame = false; // 3d5054, name ours; volatile: GameCoreTick reads it again after every branch
bool gMemoryStickLoadOK = false; // 3d5078
float gNumberOfChunksLoaded = 0.0f; // 3d5090, name after Vice City
bool gbMultiplayerSplashScreen = false; // 3d50c8, name ours
bool gInGameCore = false; // 3d50d0
int32 gNextSplashScreen = 0; // 3d5108, name ours
int32 gLoadingScreenMsg = 0; // 3d5130, name ours: 0 none, 1 loading, 2 loading the last saved game, 3 loading failed
extern uint8 gSplashScreens[6][2]; // 3925a8, name ours
extern const char *gLevelSplashScreens[]; // 3925b8, name ours
extern char gSplashName[]; // 427d90
extern bool gbSlowMode; // 3d08e4, name ours; never set
extern int32 gPointLightsUsed PC_NAME("_ZN12CPointLights9NumLightsE"); // 3d9dcc = CPointLights::NumLights
extern CRGBA gColourTop; // 3d9870
bool requestSplashScreen = false; // 3d5058
bool4 gbSplashOnScreen = BOOL4(false); // 3d505c, Game.cpp reads it as int32

bool gb3DInitialised = false; // 3d507c, name ours
bool gbTexturesDestroyed = false; // 3d5080, name ours
bool gbInitialisingLanguage = false; // 3d5084, name ours
bool gbInStreamingFailure = false; // 3d50b4, name ours
bool gbInMainFailure = false; // 3d50b8, name ours
float gBlackScreenTime = 0.0f; // 3d50cc: when the screen got black, 0: it is not
float gLoadingTextLastTime = 0.0f; // 3d50d4, name ours
float gLoadingTextAlpha = 0.0f; // 3d50e0, name ours
bool gbLoadingTextVisible = false; // 3d50e4, name ours
float gDiscErrorTime = 0.0f; // 3d50e8, name ours
RslTexList *gSplashTexList = nil; // 3d50f8, name ours
extern CSprite2d gSplashSprite; // 3d9880, name ours
int32 gLastVBlankCount = 0; // 3d9868, name ours
extern uint16 *gDiscErrorText; // 3d7bf0, name ours
int32 OS_Language = 0; // 3d5060, CMenuManager::OS_Language
extern bool gGameInit; // 3d8428
extern uint8 unk_3D8BAE PC_NAME("_ZN12CMenuManager10unk_3d8baeE"); // a byte of the menu settings
extern int32 unk_3D8B98;
extern uint8 unk_3D8B9C; // only written by SystemInit

bool gbHDScripts = false; // 3d50ac, name ours

void
unk_1F30E0()
{
}
void
unk_1F30E8()
{
}
void
unk_1F30F0()
{
}

void
ParseArguments(int32, char **)
{
	if (gbHDScripts)
		DebugPrintf("HD Scripts Enabled!\n");
}

// Handlers for a full heap: free something and try again

void
EnsureAsMuchOfStreamingMemIsAsMovableAsPossible()
{
	CStreaming::FlushChannels();
	if (!WorldStream.IsStreamingComplete())
		WorldStream.PollStreaming(true);
	gpuFlush();
}

void *
ShMemoryFailureHandler(base::cMemoryManager *manager, uint32 size)
{
	if (!gbInStreamingFailure) {
		DebugPrintf("*********************************************\n");
		DebugPrintf("*********************************************\n");
		DebugPrintf("*********************************************\n");
		DebugPrintf("     STREAMING MEMORY ALLOCATION FAILURE\n");
		DebugPrintf("*********************************************\n");
		DebugPrintf("*********************************************\n");
		DebugPrintf("*********************************************\n");
		gbInStreamingFailure = true;
		EnsureAsMuchOfStreamingMemIsAsMovableAsPossible();
		gpuFlush();
		cSmallHeap::msInstance.DefragmentAll();
		CStreaming::FixupAfterDefrag();
		CStreaming::MakeSpaceFor(size);
		gpuFlush();
		cSmallHeap::msInstance.DefragmentAll();
		CStreaming::FixupAfterDefrag();
		void *p = manager->Allocate(size);
		gbInStreamingFailure = false;
		return p;
	}
	return nil;
}

void *
VolMemoryFailureHandler(base::cMemoryManager *manager, uint32 size)
{
	DebugPrintf("*********************************************\n");
	DebugPrintf("*********************************************\n");
	DebugPrintf("*********************************************\n");
	DebugPrintf("     VOLATILE MEMORY ALLOCATION FAILURE\n");
	DebugPrintf("*********************************************\n");
	DebugPrintf("*********************************************\n");
	DebugPrintf("*********************************************\n");
	cVolatileRam::msInstance.Unlock(false);
	cVolatileRam::msInstance.Lock(false);
	return manager->Allocate(size);
}

void *
MainMemoryFailureHandler(base::cMemoryManager *manager, uint32 size)
{
	if (!gbInMainFailure) {
		DebugPrintf("*********************************************\n");
		DebugPrintf("*********************************************\n");
		DebugPrintf("*********************************************\n");
		DebugPrintf("     MAIN MEMORY ALLOCATION FAILURE\n");
		DebugPrintf("*********************************************\n");
		DebugPrintf("*********************************************\n");
		DebugPrintf("*********************************************\n");
		if (WorldStream.RemoveAllModels())
			return manager->Allocate(size);
		gbInMainFailure = true;
		int32 i;
		CPedPool *peds = CPools::ms_pPedPool;
		for (i = 0; i < peds->GetSize(); i++) {
			CPed *ped = peds->GetAt(i);
			if (ped && ped->CanBeDeleted()) {
				CWorld::Remove(ped);
				DebugPrintf("freed a ped\n");
				delete ped;
			}
		}
		CVehiclePool *vehicles = CPools::ms_pVehiclePool;
		for (i = 0; i < vehicles->GetSize(); i++) {
			CVehicle *veh = vehicles->GetAt(i);
			if (veh && veh->CanBeDeleted()) {
				DebugPrintf("freed a vechicle\n");
				CWorld::Remove(veh);
				delete veh;
			}
		}
		DebugPrintf("I'VE FREED ALL I CAN NOW CROSS YOUR FINGERS!\n");
		gbInMainFailure = false;
		return manager->Allocate(size);
	}
	gbInMainFailure = false;
	return nil;
}

int32
LucidGameInit(int32 argc, char **argv)
{
	cSmallHeap::msInstance.SetFailureHandler(ShMemoryFailureHandler);
	cVolatileRam::msInstance.SetFailureHandler(VolMemoryFailureHandler);
	cMainMemoryManager::Instance()->SetFailureHandler(MainMemoryFailureHandler);
	base::SeedRandom((int32)ReadCycleCounter());
	SystemInit();
	InitialiseDiscDirectory();
	WorldStream.Init();
	cUserTracks::Instance();
	if (!RslEventHandler(rsINITIALIZE, nil))
		return 0;
	cSmallHeap::msInstance.Initialise();
	InitialiseLanguage();
	PlayIntroMovies();
	GameInit(false);
	BeginBatch();
	CGame::InitialiseOnceAfterRsl3DEngine();
	GameStart();
	return 0;
}

int32
GTAGameInit(int32 argc, char **argv)
{
	__main();
	ParseArguments(argc, argv);
	return LucidGameInit(argc, argv);
}

void
SystemInit()
{
	unk_1CC5D0();
	unk_146F10();
	unk_1F30F0();
	unk_146F48();
	unk_1F30E0();
	unk_1F30E8();
	unk_1F3F90();
	CPad::Initialise();
	CPad::GetPad(0)->Mode = 0;
	CGame::nastyGame = true;
	unk_3D8B9C = 1;
	unk_3D8B98 = 0;
	CGame::frenchGame = false;
	CGame::germanGame = false;
	CMenuManager::m_PrefsFogLightEffects = 0;
	REPLAY(CMenuManager::m_PrefsFogLightEffects = SettingWide();)
	TheMemoryCard.Init();
	CGame::nastyGame = true;
	CGame::germanGame = false;
	unk_3D8B9C = 0;
}

void
PlayIntroMovies()
{
	MoviePlayerOpen();
	PlayMovie("cdrom0:\\MOVIES\\RSNY.PSS;1", 0, 0);
	PlayMovie("cdrom0:\\MOVIES\\RSLEEDS.PSS;1", 0, 10);
	PlayMovie("cdrom0:\\MOVIES\\RSNORTH.PSS;1", 0, 10);
	PlayMovie("cdrom0:\\MOVIES\\DM.PSS;1", 0, 10);
	MoviePlayerClose();
	memset((void *)SCRATCHPAD(0), 0, 0x4000); // the scratch pad
}

// 0x2DACD0: registering files on the CD does nothing any more, and most of the files are those of Vice City
void
GameInit(bool onlyRenderer)
{
	if (onlyRenderer == true) {
		Initialise3D(nil);
		gb3DInitialised = true;
		return;
	}
	if (!gb3DInitialised)
		Initialise3D(nil);
	else if (gbTexturesDestroyed) { // by InitialiseLanguage
		CreateOffscreenTextures(3, 3, 640, 448, 0, 640, 448, 0, 49);
		LoadResourceImage();
		CHud::Initialise();
		CFont::Initialise();
	}
	LoadingScreen(nil, nil, "SCEALE", 0);
	LoadingScreen(nil, nil, nil, 0);
	SkyRegisterFileOnCd("\\ANIM\\CUTS.IMG;1");
	SkyRegisterFileOnCd("\\ANIM\\CUTS.DIR;1");
	SkyRegisterFileOnCd("\\ANIM\\PED.IFP;1");
	SkyRegisterFileOnCd("\\MODELS\\FRONTEN1.TXD;1");
	SkyRegisterFileOnCd("\\MODELS\\FRONTEN2.TXD;1");
	SkyRegisterFileOnCd("\\MODELS\\FONTS.TXD;1");
	SkyRegisterFileOnCd("\\MODELS\\HUD.TXD;1");
	SkyRegisterFileOnCd("\\MODELS\\PARTICLE.TXD;1");
	SkyRegisterFileOnCd("\\MODELS\\MISC.TXD;1");
	SkyRegisterFileOnCd("\\MODELS\\GENERIC.TXD;1");
	SkyRegisterFileOnCd("\\MODELS\\GTA3.DIR;1");
	SkyRegisterFileOnCd("\\TEXT\\AMERICAN.GXT;1");
	SkyRegisterFileOnCd("\\TEXT\\FRENCH.GXT;1");
	SkyRegisterFileOnCd("\\TEXT\\GERMAN.GXT;1");
	SkyRegisterFileOnCd("\\TEXT\\ITALIAN.GXT;1");
	SkyRegisterFileOnCd("\\TEXT\\SPANISH.GXT;1");
	SkyRegisterFileOnCd("\\MODELS\\COLL\\GENERIC.COL;1");
	SkyRegisterFileOnCd("\\MODELS\\COLL\\VEHICLES.COL;1");
	SkyRegisterFileOnCd("\\MODELS\\COLL\\PEDS.COL;1");
	SkyRegisterFileOnCd("\\MODELS\\COLL\\WEAPONS.COL;1");
	SkyRegisterFileOnCd("\\MODELS\\GENERIC\\AIR_VLO.DFF;1");
	SkyRegisterFileOnCd("\\MODELS\\GENERIC\\WHEELS.DFF;1");
	SkyRegisterFileOnCd("\\MODELS\\GENERIC\\ARROW.DFF;1");
	SkyRegisterFileOnCd("\\MODELS\\GENERIC\\ZONECYLB.DFF;1");
	SkyRegisterFileOnCd("\\DATA\\HANDLING.CFG;1");
	SkyRegisterFileOnCd("\\DATA\\SURFACE.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\PEDSTATS.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\TIMECYC.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\PARTICLE.CFG;1");
	SkyRegisterFileOnCd("\\DATA\\DEFAULT.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\DEFAULT.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\GTA_VC.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\OBJECT.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\MAP.ZON;1");
	SkyRegisterFileOnCd("\\DATA\\NAVIG.ZON;1");
	SkyRegisterFileOnCd("\\DATA\\INFO.ZON;1");
	SkyRegisterFileOnCd("\\DATA\\WATERPRO.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\MAIN.SCM;1");
	SkyRegisterFileOnCd("\\DATA\\CARCOLS.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\PED.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\FISTFITE.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\WEAPON.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\PEDGRP.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\PATHS\\FLIGHT.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\PATHS\\FLIGHT2.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\PATHS\\FLIGHT3.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\PATHS\\SPATH0.DAT;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\LITTLEHA\\LITTLEHA.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\DOWNTOWN\\DOWNTOWN.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\DOWNTOWS\\DOWNTOWS.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\DOCKS\\DOCKS.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\WASHINTN\\WASHINTN.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\WASHINTS\\WASHINTS.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\OCEANDRV\\OCEANDRV.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\OCEANDN\\OCEANDN.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\GOLF\\GOLF.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\BRIDGE\\BRIDGE.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\STARISL\\STARISL.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\NBEACHBT\\NBEACHBT.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\NBEACHW\\NBEACHW.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\NBEACH\\NBEACH.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\BANK\\BANK.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\MALL\\MALL.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\YACHT\\YACHT.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\CISLAND\\CISLAND.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\CLUB\\CLUB.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\HOTEL\\HOTEL.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\LAWYERS\\LAWYERS.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\STRIPCLB\\STRIPCLB.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\AIRPORT\\AIRPORT.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\HAITI\\HAITI.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\HAITIN\\HAITIN.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\CONCERTH\\CONCERTH.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\MANSION\\MANSION.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\ISLANDSF\\ISLANDSF.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\LITTLEHA\\LITTLEHA.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\DOWNTOWN\\DOWNTOWN.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\DOWNTOWS\\DOWNTOWS.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\DOCKS\\DOCKS.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\WASHINTN\\WASHINTN.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\WASHINTS\\WASHINTS.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\OCEANDRV\\OCEANDRV.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\OCEANDN\\OCEANDN.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\GOLF\\GOLF.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\BRIDGE\\BRIDGE.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\STARISL\\STARISL.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\NBEACHBT\\NBEACHBT.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\NBEACH\\NBEACH.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\NBEACHW\\NBEACHW.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\CISLAND\\CISLAND.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\AIRPORT\\AIRPORT.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\HAITI\\HAITI.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\HAITIN\\HAITIN.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\ISLANDSF\\ISLANDSF.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\BANK\\BANK.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\MALL\\MALL.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\YACHT\\YACHT.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\CLUB\\CLUB.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\HOTEL\\HOTEL.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\LAWYERS\\LAWYERS.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\STRIPCLB\\STRIPCLB.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\CONCERTH\\CONCERTH.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\MANSION\\MANSION.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\GENERIC.IDE;1");
	SkyRegisterFileOnCd("\\DATA\\OCCLU.IPL;1");
	SkyRegisterFileOnCd("\\DATA\\MAPS\\PATHS.IPL;1");
	SkyRegisterFileOnCd("\\TXD\\LOADSC0.TXD;1");
	SkyRegisterFileOnCd("\\TXD\\LOADSC1.TXD;1");
	SkyRegisterFileOnCd("\\TXD\\LOADSC2.TXD;1");
	SkyRegisterFileOnCd("\\TXD\\LOADSC3.TXD;1");
	SkyRegisterFileOnCd("\\TXD\\LOADSC4.TXD;1");
	SkyRegisterFileOnCd("\\TXD\\LOADSC5.TXD;1");
	SkyRegisterFileOnCd("\\TXD\\LOADSC6.TXD;1");
	SkyRegisterFileOnCd("\\TXD\\LOADSC7.TXD;1");
	SkyRegisterFileOnCd("\\TXD\\LOADSC8.TXD;1");
	SkyRegisterFileOnCd("\\TXD\\LOADSC9.TXD;1");
	SkyRegisterFileOnCd("\\TXD\\LOADSC10.TXD;1");
	SkyRegisterFileOnCd("\\TXD\\LOADSC11.TXD;1");
	SkyRegisterFileOnCd("\\TXD\\LOADSC12.TXD;1");
	SkyRegisterFileOnCd("\\TXD\\LOADSC13.TXD;1");
	SkyRegisterFileOnCd("\\TXD\\SPLASH1.TXD;1");
}

void
InitialiseLanguage()
{
	bool noPad = false;
	int32 state = TheMemoryCard.CheckCardStateAtGameStartUp(0);
	for (int32 i = 99; i >= 0; i--)
		CPad::UpdatePads();
	if (CPad::bDisplayNoControllerMessage) {
		state = 1;
		noPad = true;
	} else if (CPad::bObsoleteControllerMessage) {
		state = 1;
		noPad = true;
	}
	if (state == 0)
		OS_Language = 1;
	else if ((uint32)state < 4) {
		CText::GetInstance()->Unload();
		CText::GetInstance()->Load();
		gbInitialisingLanguage = true;
		GameInit(true);
		FrontEndMenuManager.LoadAllTextures();
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		FrontEndMenuManager.CheckMemoryCard(noPad);
		gbInitialisingLanguage = false;
		FrontEndMenuManager.UnloadTextures(false);
		CFont::Shutdown();
		UnloadResourceImage();
		DestroyOffscreenTextures();
		gbTexturesDestroyed = true;
	} else
		unk_3D8BAE = 0;
}

void
unk_1F3F90()
{
}

bool
DoRslStuffBeginFrame(
	int16 topRed, int16 topGreen, int16 topBlue, int16 bottomRed, int16 bottomGreen, int16 bottomBlue, int16 alpha)
{
	CRGBA top, bottom;
	CDraw::CalculateAspectRatio();
	top.r = topRed;
	top.g = topGreen;
	top.b = topBlue;
	top.a = alpha;
	bottom.r = bottomRed;
	bottom.g = bottomGreen;
	bottom.b = bottomBlue;
	bottom.a = alpha;
	CameraSize(Scene.camera, nil, tanf(CDraw::ms_fFOV * 0.008726647f), CDraw::ms_fAspectRatio);
	CVisibilityComponents::SetRslCamera(Scene.camera);
	RslCameraClear(Scene.camera, &top, 2);
	if (!RsCameraBeginUpdate(Scene.camera)) {
		DebugPrintf("FAILED RsCameraBeginUpdate!!!!\n");
		return false;
	}
	CSprite2d::InitPerFrame();
	if (alpha != 0)
		CSprite2d::DrawRect(CRect(0.0f, 0.0f, 640.0f, 448.0f), bottom, bottom, top, top);
	return true;
}

bool
DoRslStuffBeginFrame_Setup(
	int16 topRed, int16 topGreen, int16 topBlue, int16 bottomRed, int16 bottomGreen, int16 bottomBlue, int16 alpha)
{
	float viewWindow = tanf(CDraw::ms_fFOV * 0.008726647f);
	//! GUESS: three divisions by 3 without a use, only their check for zero is left in the original
	int32 averageRed = topRed / 3, averageGreen = topGreen / 3, averageBlue = topBlue / 3;
	CDraw::CalculateAspectRatio();
	CameraSize(Scene.camera, nil, viewWindow, CDraw::ms_fAspectRatio);
	CVisibilityComponents::SetRslCamera(Scene.camera);
	if (!RsCameraBeginUpdate(Scene.camera))
		return false;
	RslCameraClear(Scene.camera, &gColourTop, 2);
	TheCamera.UpdateViewMatrix();
	REPLAY(ReplayScene();)
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
	CClouds::RenderBackground(topRed, topGreen, topBlue, bottomRed, bottomGreen, bottomBlue, alpha);
	return true;
}

void
DoRslRenderHorizon()
{
	CClouds::RenderHorizon();
}

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
inline int32
MinC(int32 a, int32 b)
{
	return a < b ? a : b;
}
inline int32
MaxC(int32 a, int32 b)
{
	return a < b ? b : a;
}
void
DoFade()
{
	if (!requestSplashScreen && (CTimer::m_UserPause || CTimer::m_CodePause))
		return;
	if (!requestSplashScreen && CDraw::FadeValue == 0 && CMenuManager::m_PrefsBrightness >= 256)
		return;
	CSprite2d *splash = LoadSplash(nil);
	int32 fade = CDraw::FadeValue;
	CRGBA colour;
	CRect rect;
	int32 value = CMenuManager::m_PrefsBrightness;
	int32 brightness = MinC(256, value);
	brightness = MaxC(50, brightness);
	if (TheCamera.m_FadeTargetIsSplashScreen)
		fade = 0;
	if (FrontEndMenuManager.m_bMenuActive)
		brightness = 256;
	int32 sum = fade + 256;
	if (sum == brightness) {
		colour.a = 0;
		colour.b = 0;
		colour.g = 0;
		colour.r = 0;
	} else {
		int32 divisor = sum - brightness;
		int32 alpha = 255 - (256 - fade) * brightness / 256;
		//! MAYBE: a variable of its own is needed for the match
		int32 opacity = 0;
		if (alpha >= 0)
			opacity = alpha;
		colour.r = CDraw::FadeRed * fade / divisor;
		colour.g = CDraw::FadeGreen * fade / divisor;
		colour.b = CDraw::FadeBlue * fade / divisor;
		colour.a = opacity;
		colour.a = Min(255, colour.a + (int32)(colour.a * 0.234375f));
	}
	rect = CRect(0.0f, 0.0f, 480.0f, 272.0f);
	CSprite2d::mbAspectScalingEnabled = false;
	CSprite2d::SetScaleValues();
	CSprite2d::DrawRect(rect, colour, true);
	CSprite2d::mbAspectScalingEnabled = true;
	CSprite2d::SetScaleValues();
	if (CDraw::FadeValue != 0 && TheCamera.m_FadeTargetIsSplashScreen) {
		colour.r = 255;
		colour.g = 255;
		colour.b = 255;
		colour.a = CDraw::FadeValue;
		CSprite2d::mbAspectScalingEnabled = false;
		CSprite2d::SetScaleValues();
		splash->Draw(CRect(0.0f, 0.0f, 480.0f, 272.0f), colour, colour, colour, colour);
		CSprite2d::mbAspectScalingEnabled = true;
		CSprite2d::SetScaleValues();
	} else
		requestSplashScreen = false;
}

// "LOADIN2" blinks while the screen has been black for a while; messages about the disc
void
DrawLoadingText()
{
	if (!CText::GetInstance()->IsLoaded() || !CText::GetInstance()->Exists("CDERROR"))
		return;
	if (!gGameInit)
		return;
	float delay = 1.0f;
	if (gInGameCore)
		delay = 5.0f;
	CTimer::m_CodePause = IsDiscError();
	bool wasVisible = gbLoadingTextVisible;
	bool white = false;
	gbLoadingTextVisible = false;
	if (CDraw::FadeRed == 255 && CDraw::FadeGreen == 255 && CDraw::FadeBlue == 255)
		white = true;
	if (gBlackScreenTime != 0.0f && !FrontEndMenuManager.m_bMenuActive) {
		bool show = true;
		if (white) { // death and arrest fade to white
			show = false;
			if (FindPlayerPed()) {
				if (FindPlayerPed()->m_nPedState == PED_DIE || FindPlayerPed()->m_nPedState == PED_DEAD ||
					FindPlayerPed()->m_nPedState == PED_ARRESTED)
					show = true;
			}
		}
		if (gLoadingTextLastTime != 0.0f) {
			if (gLoadingTextLastTime > GetTimeInSeconds()) { // the counter began again
				float now = GetTimeInSeconds();
				float passed = gLoadingTextLastTime - gBlackScreenTime;
				if (passed < now)
					gBlackScreenTime = now - passed;
				else
					gBlackScreenTime = now * 0.5f;
			}
		}
		float time = GetTimeInSeconds() - gBlackScreenTime;
		if (show && time > delay) {
			gbLoadingTextVisible = true;
			if (!wasVisible) {
				time = delay;
				gBlackScreenTime = GetTimeInSeconds() - time;
			}
			gLoadingTextAlpha = Abs(fmodf(time * 2.0f - 1.0f, 2.0f) - 1.0f) * 255.0f;
		}
	}
	gLoadingTextLastTime = GetTimeInSeconds();
	if (!gbLoadingTextVisible && gLoadingTextAlpha != 0.0f) {
		gLoadingTextAlpha -= 32.0f;
		if (gLoadingTextAlpha < 0.0f)
			gLoadingTextAlpha = 0.0f;
	}

	bool error = false;
	if (IsDiscError()) {
		if (gDiscErrorTime == 0.0f)
			gDiscErrorTime = GetTimeInSeconds();
		error = true;
		GetTimeInSeconds();
	} else
		gDiscErrorTime = 0.0f;
	if (error || gLoadingTextAlpha != 0.0f) {
		CFont::SetBackgroundOff();
		CFont::SetPropOn();
		CFont::SetJustifyOn();
		CFont::SetFontStyle(1);
		CFont::SetWrapx(480.0f);
		CFont::SetScale(0.54f * 0.88f, 0.88f);
		if (error) {
			if (white)
				CFont::SetColor(CRGBA(0, 0, 0, 255));
			else
				CFont::SetColor(CRGBA(255, 255, 255, 255));
			CFont::SetScale(0.54f * 0.67f, 0.67f);
			CFont::SetCentreOn();
			if (gDiscErrorText) {
				CPad::GetPad(0)->StopShaking(0);
				if (!gInGameCore || gBlackScreenTime != 0.0f)
					CSprite2d::DrawRect(CRect(0.0f, 0.0f, 480.0f, 272.0f), CRGBA(0, 0, 0, 255), true);
				else
					CSprite2d::DrawRect(CRect(0.0f, 128.0f, 480.0f, 160.0f), CRGBA(0, 0, 0, 255), true);
				CFont::PrintString(240.0f, 136.0f, gDiscErrorText, nil);
			}
			FrontEndMenuManager.unk_8 = 1;
		}
		if (gLoadingTextAlpha != 0.0f) {
			CFont::SetCentreOff();
			CFont::SetRightJustifyOn();
			if (white)
				CFont::SetColor(CRGBA(0, 0, 0, (int32)gLoadingTextAlpha));
			else
				CFont::SetColor(CRGBA(255, 255, 255, (int32)gLoadingTextAlpha));
			CFont::PrintString(475.0f, 5.0f, CText::GetInstance()->Get("LOADIN2"), nil);
		}
	} else
		FrontEndMenuManager.unk_8 = 0;
}

// once per picture of the television while something is loaded and the screen is black: the table calls it
// CdStreamUpdate
void
CdStreamUpdate()
{
	if (GetVBlankCount() == gLastVBlankCount)
		return;
	gLastVBlankCount = GetVBlankCount();
	if (gbSplashOnScreen)
		return;
	if (!CText::GetInstance()->IsLoaded() || !CText::GetInstance()->Exists("CDERROR"))
		return;
	if (!gGameInit)
		return;
	if (gBlackScreenTime == 0.0f)
		return;
	if (!DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255))
		return;
	CSprite2d::SetRecipNearClip();
	CSprite2d::InitPerFrame();
	CFont::InitPerFrame();
	DefinedState();
	DoFade();
	Render2dStuffAfterFade();
	DoRslStuffEndFrame(true);
}

void
DoRslStuffEndFrame(bool flip)
{
	if (flip) {
		if (TheCamera.GetScreenFadeStatus() == FADE_2) {
			if (gBlackScreenTime == 0.0f)
				gBlackScreenTime = GetTimeInSeconds();
			if (FrontEndMenuManager.m_bMenuActive)
				gBlackScreenTime = 0.0f;
		} else if (TheCamera.GetScreenFadeStatus() == FADE_0)
			gBlackScreenTime = 0.0f;
		else if (TheCamera.GetFading() && TheCamera.GetFadingDirection() == FADE_IN &&
			TheCamera.m_fFLOATingFade < 248.0f)
			gBlackScreenTime = 0.0f;
	} else
		gBlackScreenTime = 0.0f;
	unk_1F2EB0();
	RslCameraEndUpdate(Scene.camera);
	RsCameraShowPixelData(Scene.camera);
}

bool
AttachInput()
{
	return true;
}

bool
Initialise3D(void *param)
{
	gMainHeap.PushMemId(18);
	if (RslInitialize(param)) {
		gMainHeap.PopMemId();
		return CGame::InitialiseRsl3DEngine();
	}
	gMainHeap.PopMemId();
	return false;
}

bool
IsSplashActive()
{
	return requestSplashScreen;
}

// nil: the last one
CSprite2d *
LoadSplash(const char *name)
{
	requestSplashScreen = true;
	RslTexture *texture = nil;
	if (name == nil)
		return &gSplashSprite;
	RslTexList *list = gSplashTexList;
	if (list)
		texture = RslTexListFindNamedTexture(list, name);
	if (texture == nil) {
		CStreaming::ImGonnaUseStreamingMemory();
		if (list) {
			gpuFlush();
			CStreaming::UnregisterPointer(&gSplashTexList, 3);
			CStreaming::UnregisterPointer(&gSplashSprite, 3);
#ifndef LCS_LIBRW
			cSmallHeap::msInstance.Free((base::sChunkHeader *)list - 1);
#else
			CStreaming::UnregisterPointer(&GetTexListPlugin(list)->chunk, 3);
			cSmallHeap::msInstance.Free(GetTexListPlugin(list)->chunk);
			RslTexListDestroy(list);
#endif
			DebugPrintf("deleted splash screen mem\n");
		}
		base::cStringT<char> file;
		file += "cdrom0:\\SPLASH/";
		file += name;
		file += ".CHK";
		cUmdFile *f = UmdOpen(file.m_data);
		if (f) {
			uint32 size = UmdLength(f);
			CStreaming::MakeSpaceFor(size);
			void *data = cSmallHeap::msInstance.Allocate(EnsureSpaceForBigFile(size));
			UmdRead(f, data, size);
			UmdClose(f);
			base::cRelocatableChunk chunk(CHUNK_TEXLIST);
			chunk.m_data = chunk.Fixup(data, false);
#ifndef LCS_LIBRW
			gSplashTexList = (RslTexList *)chunk.m_data;
#else
			gSplashTexList = NativeTexList(chunk.m_data, data);
			CStreaming::RegisterPointer(&GetTexListPlugin(gSplashTexList)->chunk, 3, true);
#endif
			RslTexListSetCurrent(gSplashTexList);
			gSplashSprite.m_pTexture = TextureDefaultFind(name);
			CStreaming::RegisterPointer(&gSplashTexList, 3, true);
			CStreaming::RegisterPointer(&gSplashSprite, 3, true);
			sMemoryBlock *block = (sMemoryBlock *)data - 1;
			block->flags |= MEMBLOCK_MOVABLE;
			CStreaming::IHaveUsedStreamingMemory();
			DebugPrintf("loaded a new splash screen\n");
		} else
			DebugPrintf("error loading %s\n", file.m_data);
	}
	return &gSplashSprite;
}

const char *
GetRandomSplashScreen()
{
	int32 index = CGeneral::GetRandomNumberInRange(0, 2) + gNextSplashScreen * 2;
	gNextSplashScreen++;
	int32 splash = ((uint8 *)gSplashScreens)[index];
	if (gNextSplashScreen == 6)
		gNextSplashScreen = 0;
	sprintf(gSplashName, "loadsc%d", splash);
	return gSplashName;
}

const char *
GetLevelSplashScreen(int32 level)
{
	return gLevelSplashScreens[level];
}

void
ResetLoadingScreenBar()
{
	gNumberOfChunksLoaded = 0.0f;
}

void
DrawLoadingBar(float progress)
{
	CSprite2d::DrawRect(CRect(36.0f, 242.0f, 168.0f, 250.0f), CRGBA(0, 0, 0, 204), true);
	CSprite2d::DrawRect(CRect(33.0f, 239.0f, 165.0f, 247.0f), CRGBA(0, 0, 0, 255), true);
	CSprite2d::DrawRect(CRect(34.0f, 240.0f, 164.0f, 246.0f), CRGBA(200, 200, 200, 255), true);
	CSprite2d::DrawRect(CRect(34.0f, 240.0f, 34.0f + progress * 130.0f, 246.0f), CRGBA(255, 30, 0, 255), true);
}

void
setLoadingScreenMsg(int32 msg)
{
	gLoadingScreenMsg = msg;
}

// the tables call it CMenuManager::MessageScreen. text1: not nil = with the bar; text2 is not read; final: 11 steps
// instead of 12
void
LoadingScreen(const char *text1, const char *text2, const char *splash, int32 final)
{
	uint8 unused[0xA0]; //! GUESS: unused, inferred from the size of the frame
	CSprite2d *splashSprite = LoadSplash(splash);
	DebugPrintf("SPLASH SCREEN LOADED : %s\n", splash);
	if (RslGlobal.quit)
		return;
	if (!DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255))
		return;
	CSprite2d::mbAspectScalingEnabled = false;
	CSprite2d::SetScaleValues();
	CSprite2d::SetRecipNearClip();
	CSprite2d::InitPerFrame();
	CFont::InitPerFrame();
	DefinedState();
	CRect rect(0.0f, 0.0f, 480.0f, 272.0f);
	CRGBA white(255, 255, 255, 255);
	RslRenderStateSet(RslRenderState(2), (void *)true);
	rect.left -= 1.0f;
	rect.top -= 1.0f;
	rect.right += 1.0f;
	rect.bottom += 1.0f;
	int32 scissor = GetTextureScissor();
	SetTextureScissor(GetScreenX() << 11);
	WaitForVU1();
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)false);
	splashSprite->Draw(rect, white);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
	SetTextureScissor(scissor);
	rect = CRect(0.0f, 0.0f, 640.0f, 448.0f);
	CSprite2d::mbAspectScalingEnabled = true;
	CSprite2d::SetScaleValues();

	if (gLoadingScreenMsg != 0) {
		CFont::SetColor(CRGBA(255, 255, 255, 255));
		CFont::SetPropOn();
		CFont::SetBackgroundOff();
		CFont::SetRightJustifyOff();
		CFont::SetRightJustifyWrap(0.0f);
		CFont::SetBackGroundOnlyTextOff();
		CFont::SetFontStyle(1);
		CFont::SetCentreSize(400.0f);
		CFont::SetWrapx(200.0f);
		CFont::SetCentreOn();
		CFont::SetScale(0.54f * 0.88f, 0.88f);
		if (gLoadingScreenMsg == 1)
			CFont::PrintString(240.0f, 240.0f, CText::GetInstance()->Get("LOADING"), nil);
		else if (gLoadingScreenMsg == 2)
			CFont::PrintString(240.0f, 96.0f, CText::GetInstance()->Get("AUTOLD"), nil);
		else if (gLoadingScreenMsg == 3) {
			CFont::PrintString(240.0f, 96.0f, CText::GetInstance()->Get("LDFAIL"), nil);
			uint16 text[128];
			memset(text, 0, sizeof(text));
			CMessages::HandleButtonIcons(CText::GetInstance()->Get("LDWAIT"), text);
			CFont::PrintString(240.0f, 150.0f, text, nil);
		}
	}

	if (text1) {
		gNumberOfChunksLoaded += 1.0f;
		float progress;
		if (final) {
			if (gNumberOfChunksLoaded > 11.0f)
				gNumberOfChunksLoaded = 11.0f;
			progress = gNumberOfChunksLoaded * (1.0f / 11.0f);
		} else
			progress = gNumberOfChunksLoaded * (1.0f / 12.0f);
		CSprite2d::mbAspectScalingEnabled = false;
		CSprite2d::SetScaleValues();
		DrawLoadingBar(progress);
		CSprite2d::mbAspectScalingEnabled = true;
		CSprite2d::SetScaleValues();
		CFont::SetBackgroundOff();
		CFont::SetScale(2.0f, 2.0f);
		CFont::SetPropOn();
		CFont::SetRightJustifyOn();
		CFont::SetDropShadowPosition(0);
		CFont::SetDropColor(CRGBA(0, 0, 0, 255));
		CFont::SetFontStyle(1);
	}
	CFont::DrawFonts();
	DoRslStuffEndFrame(false);
}

void
LoadingIslandScreen(const char *)
{
	CSprite2d *splashSprite = LoadSplash(GetLevelSplashScreen(CGame::currLevel));
	DebugPrintf("LoadingIslandScreen: before begin frame\n");
	if (!DoRslStuffBeginFrame(0, 0, 0, 0, 0, 0, 255))
		return;
	DebugPrintf("LoadingIslandScreen: after begin frame\n");
	CSprite2d::SetRecipNearClip();
	CSprite2d::InitPerFrame();
	CFont::InitPerFrame();
	DefinedState();
	CRect rect(0.0f, 0.0f, 480.0f, 272.0f);
	CRGBA white(255, 255, 255, 255);
	DebugPrintf("LoadingIslandScreen: before drawing\n");
	CSprite2d::mbAspectScalingEnabled = false;
	CSprite2d::SetScaleValues();
	CSprite2d::DrawRect(CRect(0.0f, 0.0f, 480.0f, 272.0f), CRGBA(0, 0, 0, 255), true);
	if (FrontEndMenuManager.unk_152 == 0)
		splashSprite->Draw(rect, white, white, white, white);
	else
		DebugPrintf("not showing LoadingIslandScreen\n");
	CSprite2d::mbAspectScalingEnabled = true;
	CSprite2d::SetScaleValues();
	DebugPrintf("LoadingIslandScreen: before end frame stuff\n");
	CFont::DrawFonts();
	DoRslStuffEndFrame(false);
	gpuFlush();
	DebugPrintf("LoadingIslandScreen: end of func\n");
}

void
MemoryCardVersionCheck()
{
}

// stands still until start or select of the second controller is pressed
void
ProcessSlowMode()
{
	bool first = true;
	CControllerState state = CPad::GetPad(0)->NewState;
	while (!CPad::GetPad(1)->GetSelectJustDown() && !CPad::GetPad(1)->NewState.Start) {
		if (first) {
			first = false;
			CTimer::Stop();
		}
		CPad::UpdatePads();
		RslCameraBeginUpdate(Scene.camera);
		RslCameraEndUpdate(Scene.camera);
		if (CPad::GetPad(1)->GetSelectJustDown() || CPad::GetPad(1)->NewState.Start)
			break;
	}
	CPad::GetPad(0)->OldState = state;
	CPad::GetPad(0)->NewState = state;
}

void
MemoryCardShit()
{
}

// returns false when the game is to be started again
bool
GameCoreTick()
{
	CdStreamUpdateError();
	cMainMemoryManager::Instance()->CheckHeap();
	cSmallHeap::msInstance.CheckHeap();
	if (cVolatileRam::msInstance.m_locked)
		cVolatileRam::msInstance.CheckHeap();
	CSprite2d::InitPerFrame();
	CFont::InitPerFrame();
	CPointLights::NumLights = 0;
	gMainHeap.PushMemId(15);
	gInGameCore = true;
	CGame::Process();
	gInGameCore = false;
	gMainHeap.PopMemId();
	if (!FrontEndMenuManager.m_bGameRestarted)
		DMAudio.Service();
	if (!gbStartNewGame && (FrontEndMenuManager.m_bWantToRestart == true || b_FoundRecentSavedGameWantToLoad == true))
		return false;
	SetLightsWithTimeOfDayColour();
	bool on = true; //! GUESS: a variable, because the 1 is kept over three calls
	gMainHeap.PushMemId(18);
	if (gbStartNewGame) {
		TheCamera.Fade(0.0f, FADE_OUT);
		LoadSplash(GetRandomSplashScreen());
		TheCamera.m_FadeTargetIsSplashScreen = on;
		CDraw::FadeValue = 255;
		gbStartNewGame = false;
	}
	if (TheCamera.GetScreenFadeStatus() == FADE_2) {
		CMessages::DisplayAfterFade();
		if (gMemoryStickLoadOK) {
			gMemoryStickLoadOK = false;
			FrontEndMenuManager.m_bGameRestarted = on;
			FrontEndMenuManager.m_bWantToRestart = on;
		}
	}
	if (!gbMultiplayerSplashScreen) {
		if ((!FrontEndMenuManager.m_bMenuActive || FrontEndMenuManager.unk_47A == 1) &&
			TheCamera.GetScreenFadeStatus() != FADE_2) {
			if (CWeather::LightningFlash && !CCullZones::CamNoRain())
				DoRslStuffBeginFrame_Setup(255, 255, 255, 255, 255, 255, 255);
			else
				DoRslStuffBeginFrame_Setup(pTimeCycle->m_nCurrentSkyTopRed, pTimeCycle->m_nCurrentSkyTopGreen,
					pTimeCycle->m_nCurrentSkyTopBlue, pTimeCycle->m_nCurrentSkyBottomRed,
					pTimeCycle->m_nCurrentSkyBottomGreen, pTimeCycle->m_nCurrentSkyBottomBlue, 255);
			DefinedState();
			RslCameraSetFarClipPlane(Scene.camera, pTimeCycle->m_fCurrentFarClip);
			RslCameraSetFogDistance(Scene.camera, pTimeCycle->m_fCurrentFogStart);
			RenderScene();
			RenderEffects();
			RenderDebugShit();
			if (TheCamera.m_mblur.BlurType == 0 || TheCamera.m_mblur.BlurType == 2)
				on = false; //! GUESS: without effect; only the test is left in the machine code
			TheCamera.RenderMotionBlur();
			Render2dStuff();
			if (FrontEndMenuManager.unk_152)
				FrontEndMenuManager.unk_152 = 0;
		} else {
			CDraw::CalculateAspectRatio();
			CameraSize(Scene.camera, nil, tanf(CDraw::ms_fFOV * 0.008726647f), CDraw::ms_fAspectRatio);
			CVisibilityComponents::SetRslCamera(Scene.camera);
			RsCameraBeginUpdate(Scene.camera);
			RslCameraClear(Scene.camera, &gColourTop, 2);
		}
		RenderMenus();
		DoFade();
		if (!gbStartNewGame && FrontEndMenuManager.m_bGameRestarted == true) {
			gMainHeap.PopMemId();
			return false;
		}
		gInGameCore = false;
		CCredits::Render();
		gInGameCore = true;
		Render2dStuffAfterFade();
		DoRslStuffEndFrame(true);
	}
	if (gbStartNewGame) {
		LoadSplash(GetRandomSplashScreen());
		TheCamera.Fade(0.5f, FADE_OUT);
		TheCamera.m_FadeTargetIsSplashScreen = true;
		CDraw::FadeValue = 255;
		gbStartNewGame = false;
	}
	CTimer::Update();
	gMainHeap.PopMemId();
	MemoryCardShit();
	if (gbSlowMode)
		ProcessSlowMode();
	return true;
}

void
GameStart()
{
	setLoadingScreenMsg(0);
	debug("Into TheGame!!!\n");
	gMainHeap.PushMemId(1);
	CTimer::Initialise();
	DebugPrintf("start game init\n");
	CGame::Initialise("DATA\\GTA_VC.DAT");
	DebugPrintf("game init DONE!\n");
	LoadingScreen("Starting Game", nil, nil, 0);
	MemoryCardVersionCheck();
	if (b_FoundRecentSavedGameWantToLoad)
		LoadSplash(GetLevelSplashScreen(CGame::currLevel));
	CTimer::Update();
	LookForRecentSave();
	while (true) {
		DebugPrintf("****PS2 PLACEHOLDER : %s****\n", "____RestartGame:");
		while (GameCoreTick())
			;
		CPad::ResetCheats();
		CPad::StopPadsShaking();
		DMAudio.ChangeMusicMode(3);
		CGame::ShutDownForRestart();
		CTimer::Stop();
		if (FrontEndMenuManager.m_bWantToRestart != true && b_FoundRecentSavedGameWantToLoad != true)
			break;
		if (b_FoundRecentSavedGameWantToLoad == true) {
			FrontEndMenuManager.m_bWantToRestart = true;
			FrontEndMenuManager.m_bGameRestarted = true;
		}
		CGame::InitialiseWhenRestarting();
		FrontEndMenuManager.m_bWantToRestart = false;
		DMAudio.ChangeMusicMode(1);
	}
	DMAudio.Terminate();
}

void
RenderScene()
{
	CClouds::Render();
	DoRslRenderHorizon();
	MattRenderScene();
	DefinedState();
	CMattRenderer::Instance()->ResetRenderStates();
	CRenderer::RenderBoats();
}

void
RenderDebugShit()
{
}

bool
FredIsInFirstPersonCam()
{
	return TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON;
}

void
RenderEffects()
{
	CShadows::RenderStaticShadows();
	unk_2C9700();
	CShadows::RenderStoredShadows();
	CSkidmarks::Render();
	CRubbish::Render();
	DefinedState();
	if (!FredIsInFirstPersonCam()) {
		CRenderer::RenderVehicles();
		WorldStream.Render(2);
	} else {
		DefinedState();
		C3dMarkers::Render();
		WorldStream.Render(2);
		CRenderer::RenderVehicles();
	}
	CGlass::Render();
	CMattRenderer::Instance()->ResetRenderStates();
	DefinedState();
	unk_325C98();
	CWeather::RenderRainStreaks();
	CCoronas::RenderSunReflection();
	CWaterCannons::Render();
	CAntennas::Render();
	CSpecialFX::Render();
	CRopes::Render();
	CCoronas::Render();
	CParticle::Render();
	unk_1CAF30();
	CWeaponEffects::Render();
	CPointLights::RenderFogEffect();
	CMovingThings::Render();
	CRenderer::RenderFirstPersonVehicle();
}

void
Render2dStuff()
{
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	if (CSpecialFX::bVideoCam)
		CSpecialFX::Render2DFXs();
	CPickups::RenderPickUpText();
	REPLAY(HudLayout(true);)
	if (TheCamera.m_WideScreenOn)
		TheCamera.DrawBordersForWideScreen();

	int32 weapon = 0;
	CPlayerPed *player = FindPlayerPed();
	if (player)
		weapon = player->m_weapons[player->m_currentWeapon].m_eWeaponType;
	int32 mode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
	bool firstPerson = false;
	if (mode == CCam::MODE_SNIPER || mode == CCam::MODE_SNIPER_RUNABOUT || mode == CCam::MODE_ROCKETLAUNCHER ||
		mode == CCam::MODE_ROCKETLAUNCHER_RUNABOUT || mode == CCam::MODE_CAMERA)
		firstPerson = true;
	// black bars above and below the picture of the sight
	if ((weapon == 28 || weapon == 16 || weapon == 29) && firstPerson) {
		CRGBA black(0, 0, 0, 255);
		if (weapon == 16) {
			CSprite2d::DrawRect(CRect(0.0f, 0.0f, 480.0f, 136.0f - 180.0f), black, true);
			CSprite2d::DrawRect(CRect(0.0f, 306.0f, 480.0f, 272.0f), black, true);
		} else {
			CSprite2d::DrawRect(CRect(0.0f, 0.0f, 480.0f, 136.0f - 210.0f), black, true);
			CSprite2d::DrawRect(CRect(0.0f, 346.0f, 480.0f, 272.0f), black, true);
		}
	}
	REPLAY(HudPlace(0, -1);)
	MusicManager.DisplayRadioStationName();
	REPLAY(HudPlace(0, 0);)
	CHud::Draw();
	if (!CSpecialFX::bVideoCam) // with the video camera they were drawn before the texts
		CSpecialFX::Render2DFXs();
	CUserDisplay::OnscnTimer.ProcessForDisplay();
	CMessages::Display();
	CDarkel::DrawMessages();
	CGarages::PrintMessages();
	CFont::DrawFonts();
	REPLAY(HudLayout(false);)
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
ClampColour(int32 &v)
{
	int32 r = 0;
	if (v >= 0)
		r = MinC(255, v);
	v = r;
}
void
RenderMenus()
{
	if (!FrontEndMenuManager.m_bMenuActive)
		return;
	FrontEndMenuManager.ProcessMemoryCard();
	int32 brightness = CMenuManager::m_PrefsBrightness - 288;
	int32 alpha = brightness / 6;
	ClampColour(alpha);
	int32 grey = brightness / 2 + 255;
	ClampColour(grey);
	if (alpha == 0 && grey < 255) {
		alpha = 255 - grey;
		grey = 0;
	}
	CRGBA colour(grey, grey, grey, alpha);
	CSprite2d::DrawRect(CRect(0.0f, 0.0f, 640.0f, 448.0f), colour, true);
}

void
Render2dStuffAfterFade()
{
	REPLAY(HudLayout(true);)
	CHud::DrawAfterFade();
	REPLAY(HudPlace(0, 0);)
	DrawLoadingText();
	CFont::DrawFonts();
	REPLAY(HudLayout(false);)
}

int32
AppEventHandler(int32 event, void *param)
{
	switch (event) {
	case rsINITIALIZE:
		CGame::InitialiseOnceBeforeRsl3DEngine();
		return RsInitialize() ? rsEVENTPROCESSED : rsEVENTERROR;
	case rsCAMERASIZE:
		CameraSize(Scene.camera, param, tanf(CDraw::ms_fFOV * 0.008726647f), 16.0f / 9.0f);
		// fall through
	case rsRSLTERMINATE:
	case rsTERMINATE: return rsEVENTPROCESSED;
	case rsRSLINITIALIZE: return Initialise3D(param) ? rsEVENTPROCESSED : rsEVENTERROR;
	case rsPLUGINATTACH: return AttachInput() ? rsEVENTPROCESSED : rsEVENTERROR;
	default: return rsEVENTNOTPROCESSED;
	}
}

void
ClearMultiplayerSplashScreen()
{
	gbMultiplayerSplashScreen = false;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
uint8 gSplashScreens[6][2] = {
	{ 1, 2 },
	{ 3, 0 },
	{ 1, 2 },
	{ 3, 0 },
	{ 1, 2 },
	{ 3, 0 },
}; // 0x3925A8
const char *gLevelSplashScreens[5] = { nil, "splash1", "splash2", "splash3", "loadsc0" }; // 0x3925B8
bool gbSlowMode; // 0x3D08E4
int32 unk_3D8B98; // 0x3D8B98
uint8 unk_3D8B9C = 1; // 0x3D8B9C
uint8 gbMenuActive; // 0x3D8BA4
CRGBA gColourTop; // 0x3D9870
CSprite2d gSplashSprite; // 0x3D9880
char gString[256]; // 0x427790
uint16 gUString[256]; // 0x427990
uint16 gUString2[256]; // 0x427B90
char gSplashName[256]; // 0x427D90
