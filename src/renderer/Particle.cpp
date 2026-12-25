// CParticle (0x1cc6a8-0x1d0368) and CParticle::HandleShootableBirdsStuff (0x2a7518)
#include "types.h"
#include "particle.h"
#include "particleobject.h"
#include "camera.h"
#include "timer.h"
#include "clock.h"
#include "weather.h"
#include "general.h"
#include "game.h"
#include "render.h"
#include "texlist.h"
#include "shadows.h"
#include "waterlevel.h"
#include "world.h"
#include "dmaudio.h"
#include "main.h"
#include "stats.h"

#define MAX_PARTICLES_ON_SCREEN 750
#define DEGTORAD(x) ((x) * PI / 180.0f)
#define RADTODEG(x) ((x) * 180.0f / PI)

// the names of the textures are in .data at 392100-39231c
static char SmokeFiles[][7] =
{
	"smoke1",
	"smoke2",
	"smoke3",
	"smoke4",
	"smoke5"
};


static char RubberFiles[][8] =
{
	"rubber1",
	"rubber2",
	"rubber3",
	"rubber4",
	"rubber5"
};

static char RainSplashFiles[][8] =
{
	"splash1",
	"splash2",
	"splash3",
	"splash4",
	"splash5"
};

static char WatersprayFiles[][12] =
{
	"waterspray1",
	"waterspray2",
	"waterspray3"
};

static char ExplosionMediumFiles[][12] =
{
	"explo01",
	"explo02",
	"explo03",
	"explo04",
	"explo05",
	"explo06"
};

static char GunFlashFiles[][12] =
{
	"gunflash1",
	"gunflash2",
	"gunflash3",
	"gunflash4"
};

static char RainSplashupFiles[][12] =
{
	"splash_up1",
	"splash_up2"
};

static char BirdfrontFiles[][10] =
{
	"birdf_01",
	"birdf_02",
	"birdf_03",
	"birdf_04"
};

static char BoatFiles[][10] =
{
	"boats_01",
	"boats_02",
	"boats_03",
	"boats_04",
	"boats_05",
	"boats_06",
	"boats_07",
	"boats_08"
};

static char CardebrisFiles[][14] =
{
	"cardebris_01",
	"cardebris_02",
	"cardebris_03",
	"cardebris_04"
};
				
static char CarsplashFiles[][14] =
{
	"carsplash_01",
	"carsplash_02",
	"carsplash_03",
	"carsplash_04"
};

CParticle gParticleArray[MAX_PARTICLES_ON_SCREEN];	// 4182b0

RslTexture *gpSmokeTex[5];
RslRaster *gpSmokeRaster[5];
RslTexture *gpGunFlashTex[4];
RslRaster *gpGunFlashRaster[4];
RslTexture *gpRubberTex[5];
RslRaster *gpRubberRaster[5];
RslTexture *gpRainSplashTex[5];
RslRaster *gpRainSplashRaster[5];
RslTexture *gpWatersprayTex[3];
RslRaster *gpWatersprayRaster[3];
RslTexture *gpCarSplashTex[4];
RslRaster *gpCarSplashRaster[4];
RslTexture *gpExplosionMediumTex[6];
RslRaster *gpExplosionMediumRaster[6];
RslTexture *gpCarDebrisTex[4];
RslRaster *gpCarDebrisRaster[4];
RslTexture *gpBirdfrontTex[4];
RslRaster *gpBirdfrontRaster[4];
RslTexture *gpBoatTex[8];
RslRaster *gpBoatRaster[8];

// 3d975c-3d984c: the textures are reached by absolute address, the rasters through $gp
RslTexture *gpFlame1Tex; RslRaster *gpFlame1Raster = nil;
RslTexture *gpFlame5Tex; RslRaster *gpFlame5Raster = nil;
RslTexture *gpSmoke2Tex; RslRaster *gpSmoke2Raster;
RslTexture *gpBloodTex; RslRaster *gpBloodRaster = nil;
RslTexture *gpPointlightTex; RslRaster *gpPointlightPixelData = nil;	// 3d9780
RslTexture *gpBoatWakeTex; RslRaster *gpBoatWakeRaster = nil;
RslTexture *gpRainDropTex; RslRaster *gpRainDropRaster;
RslTexture *gpRainDropSmallTex; RslRaster *gpRainDropSmallRaster = nil;
RslTexture *gpRainSplashupTex[2]; RslRaster *gpRainSplashupRaster[2];
RslTexture *gpLeafTex[2]; RslRaster *gpLeafRaster[2];
RslTexture *gpGungeTex; RslRaster *gpGungeRaster = nil;
RslTexture *gpCloudTex1; RslRaster *gpCloudRaster1 = nil;
RslTexture *gpCloudTex4; RslRaster *gpCloudRaster4 = nil;
RslTexture *gpBloodSmallTex; RslRaster *gpBloodSmallRaster = nil;
RslTexture *gpBulletHitTex; RslRaster *gpBulletHitRaster = nil;
RslTexture *gpCollisionSmokeTex; RslRaster *gpCollisionSmokeRaster = nil;
RslTexture *gpGunShellTex; RslRaster *gpGunShellRaster = nil;
RslTexture *gpSparkTex; RslRaster *gpSparkRaster = nil;
RslTexture *gpNewspaperTex; RslRaster *gpNewspaperRaster = nil;
RslTexture *gpGunSmokeTex; RslRaster *gpGunSmokeRaster = nil;
RslTexture *gpDotTex; RslRaster *gpDotRaster = nil;	// 3d9814; nothing sets it
RslTexture *gpHeatHazeTex; RslRaster *gpHeatHazeRaster = nil;
RslTexture *gpBeastieTex; RslRaster *gpBeastieRaster = nil;
RslTexture *gpMpHitTex; RslRaster *gpMpHitRaster = nil;	// "mphit", names ours
RslTexture *gpRainDripTex[2]; RslRaster *gpRainDripRaster[2];
RslTexture *gpRainDripDarkTex[2]; RslRaster *gpRainDripDarkRaster[2];
RslTexture *gpFireHoseTex; RslRaster *gpFireHoseRaster;

float CParticle::ms_afRandTable[RAND_TABLE_SIZE];
float CParticle::m_SinTable[SIN_COS_TABLE_SIZE];
float CParticle::m_CosTable[SIN_COS_TABLE_SIZE];

static int32 Randomizer = 0;	// 3d4ce0
float PARTICLE_WIND_TEST_SCALE = 0.002f;	// 3d4d3c
int32 gbDontDrawParticles = 0;	// 3d4d40, name ours; nothing writes it
int32 gnFlyersMinSize = 12;	// 3d4d44, name ours

// Buffers of the commands for the GS, see Sprite.cpp
#include "display.h"
extern uint8 gbMenuActive;	// 3d8ba4: CMenuManager::m_bMenuActive (static in LCS), declared here until the class has its header
extern int32 gFans2D;	// 3d71f0, DrawImmediate.cpp: set to 1 while the particles are drawn
extern int32 gClipping2D;	// 3d71ec, DrawImmediate.cpp: set for the smoke types

void CParticle::ReloadConfig() {
	debug("Initialising CParticleMgr...");
	mod_ParticleSystemManager.Initialise();
	debug("Initialising CParticle...");

	m_pUnusedListHead = gParticleArray;
	for(int32 i = 0; i < MAX_PARTICLES_ON_SCREEN; i++) {
		if(i < MAX_PARTICLES_ON_SCREEN - 1)
			gParticleArray[i].m_pNext = &gParticleArray[i + 1];
		else
			gParticleArray[i].m_pNext = nil;
		gParticleArray[i].m_vecPosition = CVector(0.0f, 0.0f, 0.0f);
		gParticleArray[i].m_vecVelocity = CVector(0.0f, 0.0f, 0.0f);
		gParticleArray[i].m_nTimeWhenWillBeDestroyed = 0;
		gParticleArray[i].m_nTimeWhenColorWillBeChanged = 0;
		gParticleArray[i].m_fSize = 0.2f;
		gParticleArray[i].m_fExpansionRate = 0.0f;
		gParticleArray[i].m_nColorIntensity = 255;
		gParticleArray[i].m_nFadeToBlackTimer = 0;
		gParticleArray[i].m_nAlpha = 255;
		gParticleArray[i].m_nFadeAlphaTimer = 0;
		gParticleArray[i].m_nCurrentFrame = 0;
		gParticleArray[i].m_nAnimationSpeedTimer = 0;
		gParticleArray[i].m_nRotation = 0;
		gParticleArray[i].m_nRotationStep = 0;
	}
}

void cParticleSystemMgr::Initialise()
{
	for(int32 i = 0; i < MAX_PARTICLES; i++)
		m_aParticles[i].m_pParticles = nil;
}

void CParticle::Initialise() {
	ReloadConfig();
	CParticleObject::Initialise();

	float randVal = -1.0f;
	for(int32 i = 0; i < RAND_TABLE_SIZE; i++) {
		ms_afRandTable[i] = randVal;
		randVal += 0.1f;
	}
	for(int32 i = 0; i < SIN_COS_TABLE_SIZE; i++) {
		float angle = float(i) * 0.3515625f;	// 360 / 1024
		angle *= 0.0174532943f;
		m_SinTable[i] = ::Sin(angle);
		m_CosTable[i] = ::Cos(angle);
	}

	int slot = CTexListStore::FindTexListSlot("particle");
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(slot);

	for(int32 i = 0; i < 5; i++) {
		gpSmokeTex[i] = RslTextureRead(SmokeFiles[i], nil);
		gpSmokeRaster[i] = RslTextureGetRaster(gpSmokeTex[i]);
	}
	gpSmoke2Tex = RslTextureRead("smokeII_3", nil);
	gpSmoke2Raster = RslTextureGetRaster(gpSmoke2Tex);
	for(int32 i = 0; i < 5; i++) {
		gpRubberTex[i] = RslTextureRead(RubberFiles[i], nil);
		gpRubberRaster[i] = RslTextureGetRaster(gpRubberTex[i]);
	}
	for(int32 i = 0; i < 5; i++) {
		gpRainSplashTex[i] = RslTextureRead(RainSplashFiles[i], nil);
		gpRainSplashRaster[i] = RslTextureGetRaster(gpRainSplashTex[i]);
	}
	for(int32 i = 0; i < 3; i++) {
		gpWatersprayTex[i] = RslTextureRead(WatersprayFiles[i], nil);
		gpWatersprayRaster[i] = RslTextureGetRaster(gpWatersprayTex[i]);
	}
	for(int32 i = 0; i < 6; i++) {
		gpExplosionMediumTex[i] = RslTextureRead(ExplosionMediumFiles[i], nil);
		gpExplosionMediumRaster[i] = RslTextureGetRaster(gpExplosionMediumTex[i]);
	}
	for(int32 i = 0; i < 4; i++) {
		gpGunFlashTex[i] = RslTextureRead(GunFlashFiles[i], nil);
		gpGunFlashRaster[i] = RslTextureGetRaster(gpGunFlashTex[i]);
	}
	gpRainDropTex = RslTextureRead("raindrop4", nil);
	gpRainDropRaster = RslTextureGetRaster(gpRainDropTex);
	for(int32 i = 0; i < 2; i++) {
		gpRainSplashupTex[i] = RslTextureRead(RainSplashupFiles[i], nil);
		gpRainSplashupRaster[i] = RslTextureGetRaster(gpRainSplashupTex[i]);
	}
	for(int32 i = 0; i < 4; i++) {
		gpBirdfrontTex[i] = RslTextureRead(BirdfrontFiles[i], nil);
		gpBirdfrontRaster[i] = RslTextureGetRaster(gpBirdfrontTex[i]);
	}
	for(int32 i = 0; i < 8; i++) {
		gpBoatTex[i] = RslTextureRead(BoatFiles[i], nil);
		gpBoatRaster[i] = RslTextureGetRaster(gpBoatTex[i]);
	}
	for(int32 i = 0; i < 4; i++) {
		gpCarDebrisTex[i] = RslTextureRead(CardebrisFiles[i], nil);
		gpCarDebrisRaster[i] = RslTextureGetRaster(gpCarDebrisTex[i]);
	}
	for(int32 i = 0; i < 4; i++) {
		gpCarSplashTex[i] = RslTextureRead(CarsplashFiles[i], nil);
		gpCarSplashRaster[i] = RslTextureGetRaster(gpCarSplashTex[i]);
	}
	gpBoatWakeTex = RslTextureRead("boatwake2", nil);
	gpBoatWakeRaster = RslTextureGetRaster(gpBoatWakeTex);
	gpFlame1Tex = RslTextureRead("flame1", nil);
	gpFlame1Raster = RslTextureGetRaster(gpFlame1Tex);
	gpFlame5Tex = RslTextureRead("flame5", nil);
	gpFlame5Raster = RslTextureGetRaster(gpFlame1Tex);	// the bug of the original: the raster of flame1
	gpRainDropSmallTex = RslTextureRead("rainsmall", nil);
	gpRainDropSmallRaster = RslTextureGetRaster(gpRainDropSmallTex);
	gpBloodTex = RslTextureRead("blood", nil);
	gpBloodRaster = RslTextureGetRaster(gpBloodTex);
	gpLeafTex[0] = RslTextureRead("gameleaf01_64", nil);
	gpLeafRaster[0] = RslTextureGetRaster(gpLeafTex[0]);
	gpLeafTex[1] = RslTextureRead("letter", nil);
	gpLeafRaster[1] = RslTextureGetRaster(gpLeafTex[1]);
	gpCloudTex1 = RslTextureRead("cloud3", nil);
	gpCloudRaster1 = RslTextureGetRaster(gpCloudTex1);
	gpCloudTex4 = RslTextureRead("cloudmasked", nil);
	gpCloudRaster4 = RslTextureGetRaster(gpCloudTex4);
	gpBloodSmallTex = RslTextureRead("bloodsplat2", nil);
	gpBloodSmallRaster = RslTextureGetRaster(gpBloodSmallTex);
	gpGungeTex = RslTextureRead("gunge", nil);
	gpGungeRaster = RslTextureGetRaster(gpGungeTex);
	gpCollisionSmokeTex = RslTextureRead("collisionsmoke", nil);
	gpCollisionSmokeRaster = RslTextureGetRaster(gpCollisionSmokeTex);
	gpBulletHitTex = RslTextureRead("bullethitsmoke", nil);
	gpBulletHitRaster = RslTextureGetRaster(gpBulletHitTex);
	gpGunShellTex = RslTextureRead("gunshell", nil);
	gpGunShellRaster = RslTextureGetRaster(gpGunShellTex);
	gpPointlightTex = RslTextureRead("pointlight", nil);
	gpPointlightPixelData = RslTextureGetRaster(gpPointlightTex);
	gpSparkTex = RslTextureRead("spark", nil);
	gpSparkRaster = RslTextureGetRaster(gpSparkTex);
	gpNewspaperTex = RslTextureRead("ballot_paper", nil);
	gpNewspaperRaster = RslTextureGetRaster(gpNewspaperTex);
	gpGunSmokeTex = RslTextureRead("gunsmoke3", nil);
	gpGunSmokeRaster = RslTextureGetRaster(gpGunSmokeTex);
	gpHeatHazeTex = RslTextureRead("heathaze", nil);
	gpHeatHazeRaster = RslTextureGetRaster(gpHeatHazeTex);
	gpBeastieTex = RslTextureRead("beastie", nil);
	gpBeastieRaster = RslTextureGetRaster(gpBeastieTex);
	gpRainDripTex[0] = RslTextureRead("raindrip64", nil);
	gpRainDripRaster[0] = RslTextureGetRaster(gpRainDripTex[0]);
	gpRainDripTex[1] = RslTextureRead("raindripb64", nil);
	gpRainDripRaster[1] = RslTextureGetRaster(gpRainDripTex[1]);
	gpRainDripDarkTex[0] = RslTextureRead("raindrip64_d", nil);
	gpRainDripDarkRaster[0] = RslTextureGetRaster(gpRainDripDarkTex[0]);
	gpMpHitTex = RslTextureRead("mphit", nil);
	gpMpHitRaster = RslTextureGetRaster(gpMpHitTex);
	gpFireHoseTex = RslTextureRead("firehose", nil);
	gpFireHoseRaster = RslTextureGetRaster(gpFireHoseTex);

	CTexListStore::PopCurrentTexList();

	for(int32 i = 0; i < NUM_PARTICLE_SYSTEMS; i++) {
		tParticleSystemData *entry = &mod_ParticleSystemManager.m_aParticles[i];
		switch(i) {
		case PARTICLE_SPARK:
			entry->m_ppRaster = &gpRainDropSmallRaster;
			break;
		case PARTICLE_SPARK_SMALL:
			entry->m_ppRaster = &gpRainDropSmallRaster;
			break;
		case PARTICLE_WATER_SPARK:
			entry->m_ppRaster = &gpSparkRaster;
			break;
		case PARTICLE_WHEEL_DIRT:
			entry->m_ppRaster = &gpSmoke2Raster;
			break;
		case PARTICLE_SAND:
			entry->m_ppRaster = &gpSmoke2Raster;
			break;
		case PARTICLE_WHEEL_WATER:
			entry->m_ppRaster = gpSmokeRaster;
			break;
		case PARTICLE_BLOOD:
			entry->m_ppRaster = &gpBloodRaster;
			break;
		case PARTICLE_BLOOD_SMALL:
			entry->m_ppRaster = &gpBloodSmallRaster;
			break;
		case PARTICLE_BLOOD_SPURT:
			entry->m_ppRaster = &gpBloodSmallRaster;
			break;
		case PARTICLE_DEBRIS:
			entry->m_ppRaster = gpLeafRaster;
			break;
		case PARTICLE_DEBRIS2:
			entry->m_ppRaster = &gpGungeRaster;
			break;
		case PARTICLE_FLYERS:
			entry->m_ppRaster = &gpNewspaperRaster;
			break;
		case PARTICLE_WATER:
			entry->m_ppRaster = gpSmokeRaster;
			break;
		case PARTICLE_FLAME:
			entry->m_ppRaster = &gpFlame1Raster;
			break;
		case PARTICLE_FIREBALL:
			entry->m_ppRaster = &gpFlame5Raster;
			break;
		case PARTICLE_GUNFLASH:
			entry->m_ppRaster = gpGunFlashRaster;
			break;
		case PARTICLE_GUNFLASH_NOANIM:
			entry->m_ppRaster = gpGunFlashRaster;
			break;
		case PARTICLE_GUNSMOKE:
			entry->m_ppRaster = nil;
			break;
		case PARTICLE_GUNSMOKE2:
			entry->m_ppRaster = gpRubberRaster;
			break;
		case PARTICLE_CIGARETTE_SMOKE:
			entry->m_ppRaster = &gpGunSmokeRaster;
			break;
		case PARTICLE_TEARGAS:
			entry->m_ppRaster = &gpHeatHazeRaster;
			break;
		case PARTICLE_SMOKE:
		case PARTICLE_SMOKE_SLOWMOTION:
		case PARTICLE_DRY_ICE:
			entry->m_ppRaster = gpSmokeRaster;
			break;
		case PARTICLE_GARAGEPAINT_SPRAY:
			entry->m_ppRaster = gpSmokeRaster;
			break;
		case PARTICLE_SHARD:
			entry->m_ppRaster = &gpRainDropRaster;
			break;
		case PARTICLE_SPLASH:
			entry->m_ppRaster = gpCarSplashRaster;
			break;
		case PARTICLE_CARFLAME:
			entry->m_ppRaster = &gpFlame1Raster;
			break;
		case PARTICLE_STEAM:
			entry->m_ppRaster = gpSmokeRaster;
			break;
		case PARTICLE_STEAM2:
			entry->m_ppRaster = &gpSmoke2Raster;
			break;
		case PARTICLE_STEAM_NY:
		case PARTICLE_STEAM_NY_SLOWMOTION:
		case PARTICLE_GROUND_STEAM:
		case PARTICLE_HYDRANT_STEAM:
			entry->m_ppRaster = &gpSmoke2Raster;
			break;
		case PARTICLE_ENGINE_STEAM:
			entry->m_ppRaster = &gpSmoke2Raster;
			break;
		case PARTICLE_RAINDROP:
			entry->m_ppRaster = &gpRainDropRaster;
			break;
		case PARTICLE_RAINDROP_SMALL:
			entry->m_ppRaster = &gpRainDropSmallRaster;
			break;
		case PARTICLE_RAIN_SPLASH:
		case PARTICLE_RAIN_SPLASH_BIGGROW:
			entry->m_ppRaster = gpRainSplashRaster;
			break;
		case PARTICLE_RAIN_SPLASHUP:
			entry->m_ppRaster = gpRainSplashupRaster;
			break;
		case PARTICLE_WATERSPRAY:
			entry->m_ppRaster = gpWatersprayRaster;
			break;
		case PARTICLE_RAINDROP_2D:
			entry->m_ppRaster = &gpRainDropRaster;
			break;
		case PARTICLE_EXPLOSION_MEDIUM:
			entry->m_ppRaster = gpExplosionMediumRaster;
			break;
		case PARTICLE_EXPLOSION_LARGE:
			entry->m_ppRaster = gpExplosionMediumRaster;
			break;
		case PARTICLE_EXPLOSION_MFAST:
			entry->m_ppRaster = gpExplosionMediumRaster;
			break;
		case PARTICLE_EXPLOSION_LFAST:
			entry->m_ppRaster = gpExplosionMediumRaster;
			break;
		case PARTICLE_CAR_SPLASH:
			entry->m_ppRaster = gpCarSplashRaster;
			break;
		case PARTICLE_BOAT_SPLASH:
			entry->m_ppRaster = &gpBoatWakeRaster;
			break;
		case PARTICLE_BOAT_THRUSTJET:
			entry->m_ppRaster = gpRubberRaster;
			break;
		case PARTICLE_WATER_HYDRANT:
			entry->m_ppRaster = gpCarSplashRaster;
			break;
		case PARTICLE_WATER_CANNON:
			entry->m_ppRaster = gpSmokeRaster;
			break;
		case PARTICLE_EXTINGUISH_STEAM:
			entry->m_ppRaster = gpSmokeRaster;
			break;
		case PARTICLE_PED_SPLASH:
			entry->m_ppRaster = gpCarSplashRaster;
			break;
		case PARTICLE_PEDFOOT_DUST:
			entry->m_ppRaster = &gpSmoke2Raster;
			break;
		case PARTICLE_CAR_DUST:
			entry->m_ppRaster = &gpSmoke2Raster;
			break;
		case PARTICLE_HELI_DUST:
			entry->m_ppRaster = gpSmokeRaster;
			break;
		case PARTICLE_HELI_ATTACK:
			entry->m_ppRaster = &gpRainDropSmallRaster;
			break;
		case PARTICLE_ENGINE_SMOKE:
			entry->m_ppRaster = &gpCloudRaster4;
			break;
		case PARTICLE_ENGINE_SMOKE2:
		case PARTICLE_ROCKET_SMOKE:
			entry->m_ppRaster = &gpCloudRaster4;
			break;
		case PARTICLE_CARFLAME_SMOKE:
			entry->m_ppRaster = &gpCloudRaster4;
			break;
		case PARTICLE_FIREBALL_SMOKE:
			entry->m_ppRaster = &gpCloudRaster4;
			break;
		case PARTICLE_PAINT_SMOKE:
			entry->m_ppRaster = gpSmokeRaster;
			break;
		case PARTICLE_TREE_LEAVES:
			entry->m_ppRaster = gpLeafRaster;
			break;
		case PARTICLE_CARCOLLISION_DUST:
			entry->m_ppRaster = &gpCollisionSmokeRaster;
			break;
		case PARTICLE_CAR_DEBRIS:
		case PARTICLE_BIRD_DEBRIS:
		case PARTICLE_HELI_DEBRIS:
			entry->m_ppRaster = gpCarDebrisRaster;
			break;
		case PARTICLE_EXHAUST_FUMES:
			entry->m_ppRaster = &gpSmoke2Raster;
			break;
		case PARTICLE_RUBBER_SMOKE:
			entry->m_ppRaster = gpRubberRaster;
			break;
		case PARTICLE_BURNINGRUBBER_SMOKE:
			entry->m_ppRaster = &gpCollisionSmokeRaster;
			break;
		case PARTICLE_BULLETHIT_SMOKE:
			entry->m_ppRaster = gpSmokeRaster;
			break;
		case PARTICLE_GUNSHELL_FIRST:
			entry->m_ppRaster = &gpGunShellRaster;
			break;
		case PARTICLE_GUNSHELL:
			entry->m_ppRaster = &gpGunShellRaster;
			break;
		case PARTICLE_GUNSHELL_BUMP1:
			entry->m_ppRaster = &gpGunShellRaster;
			break;
		case PARTICLE_GUNSHELL_BUMP2:
			entry->m_ppRaster = &gpGunShellRaster;
			break;
		case PARTICLE_TEST:
			entry->m_ppRaster = &gpCloudRaster4;
			break;
		case PARTICLE_BIRD_FRONT:
			entry->m_ppRaster = gpBirdfrontRaster;
			break;
		case PARTICLE_SHIP_SIDE:
			entry->m_ppRaster = gpBoatRaster;
			break;
		case PARTICLE_BEASTIE:
			entry->m_ppRaster = &gpBeastieRaster;
			break;
		case PARTICLE_HEATHAZE:
			entry->m_ppRaster = gpSmokeRaster;
			break;
		case PARTICLE_HEATHAZE_IN_DIST:
			entry->m_ppRaster = &gpMpHitRaster;
			break;
		}
	}

	debug("CParticle ready");
}

void CParticle::AddParticlesAlongLine(tParticleType type, const CVector &vecStart, const CVector &vecEnd, const CVector &vecDir, float fPower, CEntity *pEntity, float fSize, int32 nRotationSpeed, int32 nRotation, int32 nCurFrame, int32 nLifeSpan) {
	CVector vecStep = vecEnd - vecStart;
	int32 numParticles = Max(1.0f, vecStep.Magnitude() / fPower);
	vecStep *= 1.0f / (float)numParticles;

	for(int32 i = 0; i < numParticles; i++) {
		CVector vecPos;
		vecPos = vecStart + (float)i * vecStep;
		AddParticle(type, vecPos, vecDir, pEntity, fSize, nRotationSpeed, nRotation, nCurFrame, nLifeSpan);
	}
}

CParticle *CParticle::AddParticle(tParticleType type, const CVector &vecPos, const CVector &vecDir, CEntity *pEntity, float fSize, int32 nRotationSpeed, int32 nRotation, int32 nCurFrame, int32 nLifeSpan) {
	RslRGBA color = { 0, 0, 0, 0 };
	return AddParticle(type, vecPos, vecDir, pEntity, fSize, color, nRotationSpeed, nRotation, nCurFrame, nLifeSpan);
}

CParticle *CParticle::AddParticle(tParticleType type, const CVector &vecPos, const CVector &vecDir, CEntity *pEntity, float fSize, RslRGBA const &color, int32 nRotationSpeed, int32 nRotation, int32 nCurFrame, int32 nLifeSpan)
{
	if(CTimer::m_UserPause || CTimer::m_CodePause || gbMenuActive)
		return nil;

	CParticle *pParticle = m_pUnusedListHead;

	if ( pParticle == nil )
		return nil;

	tParticleSystemData *psystem = &mod_ParticleSystemManager.m_aParticles[type];

	if(psystem->m_fCreateRange != 0.0f) {
		CVector vecDist = TheCamera.GetPosition() - vecPos;
		if(psystem->m_fCreateRange < vecDist.MagnitudeSqr())
			return nil;
	}

	pParticle->m_fSize = psystem->m_fDefaultInitialRadius;
	pParticle->m_fExpansionRate = psystem->m_fExpansionRate;

	if ( nLifeSpan != 0 )
		pParticle->m_nTimeWhenWillBeDestroyed = CTimer::GetTimeInMilliseconds() + nLifeSpan;
	else
		pParticle->m_nTimeWhenWillBeDestroyed = CTimer::GetTimeInMilliseconds() + psystem->m_nLifeSpan;

	pParticle->m_nColorIntensity = psystem->m_nFadeToBlackInitialIntensity;

	pParticle->m_nFadeToBlackTimer = psystem->m_nFadeToBlackAmount;

	if ( psystem->m_nFadeToBlackTime )
		pParticle->m_nFadeToBlackTimer /= psystem->m_nFadeToBlackTime;

	pParticle->m_nAlpha = psystem->m_nFadeAlphaInitialIntensity;

	pParticle->m_nFadeAlphaTimer = psystem->m_nFadeAlphaAmount;

	if ( psystem->m_nFadeAlphaTime )
		pParticle->m_nFadeAlphaTimer /= psystem->m_nFadeAlphaTime;


	if ( nCurFrame != 0 )
		pParticle->m_nCurrentFrame = nCurFrame;
	else
		pParticle->m_nCurrentFrame = psystem->m_nStartAnimationFrame;

	pParticle->m_nAnimationSpeedTimer = 0;
	pParticle->m_fZGround = 0.0f;

	pParticle->m_vecPosition = vecPos;
	pParticle->m_vecVelocity = vecDir;

	pParticle->m_nTimeWhenColorWillBeChanged = 0;

	if ( color.a != 0 )
		pParticle->m_Color = color;
	else
	{
		pParticle->m_Color = psystem->m_RenderColouring;

		if ( psystem->m_ColorFadeTime != 0 )
			pParticle->m_nTimeWhenColorWillBeChanged = CTimer::GetTimeInMilliseconds() + psystem->m_ColorFadeTime;

		if ( psystem->m_InitialColorVariation != 0 )
		{
			float ColorVariation = CGeneral::GetRandomNumberInRange(-psystem->m_InitialColorVariation, (int32)psystem->m_InitialColorVariation) / 100.0f;

			int32 r = pParticle->m_Color.r;
			int32 g = pParticle->m_Color.g;
			int32 b = pParticle->m_Color.b;
			r += (int32)((float)r * ColorVariation);
			g += (int32)((float)g * ColorVariation);
			b += (int32)((float)b * ColorVariation);
			if(r < 0) r = 0; else if(r > 255) r = 255;
			if(g < 0) g = 0; else if(g > 255) g = 255;
			if(b < 0) b = 0; else if(b > 255) b = 255;
			pParticle->m_Color.r = r;
			pParticle->m_Color.g = g;
			pParticle->m_Color.b = b;
		}
	}

	pParticle->m_nRotation = nRotation;

	if ( nRotationSpeed != 0 )
		pParticle->m_nRotationStep = nRotationSpeed;
	else
		pParticle->m_nRotationStep = psystem->m_nRotationSpeed;

	if ( CGeneral::GetRandomNumber() & 1 )
		pParticle->m_nRotationStep = -pParticle->m_nRotationStep;

	if ( psystem->m_fPositionRandomError != 0.0f )
	{
		pParticle->m_vecPosition.x += psystem->m_fPositionRandomError * ms_afRandTable[CGeneral::GetRandomNumber() % RAND_TABLE_SIZE];
		pParticle->m_vecPosition.y += psystem->m_fPositionRandomError * ms_afRandTable[CGeneral::GetRandomNumber() % RAND_TABLE_SIZE];

		if ( psystem->Flags & RAND_VERT_V )
			pParticle->m_vecPosition.z += psystem->m_fPositionRandomError * ms_afRandTable[CGeneral::GetRandomNumber() % RAND_TABLE_SIZE];
	}

	if ( psystem->m_fVelocityRandomError != 0.0f )
	{
		pParticle->m_vecVelocity.x += psystem->m_fVelocityRandomError * ms_afRandTable[CGeneral::GetRandomNumber() % RAND_TABLE_SIZE];
		pParticle->m_vecVelocity.y += psystem->m_fVelocityRandomError * ms_afRandTable[CGeneral::GetRandomNumber() % RAND_TABLE_SIZE];

		if ( psystem->Flags & RAND_VERT_V )
			pParticle->m_vecVelocity.z += psystem->m_fVelocityRandomError * ms_afRandTable[CGeneral::GetRandomNumber() % RAND_TABLE_SIZE];
	}

	if ( psystem->m_fExpansionRateError != 0.0f && !(psystem->Flags & SCREEN_TRAIL) )
		pParticle->m_fExpansionRate += psystem->m_fExpansionRateError + psystem->m_fExpansionRateError * ms_afRandTable[CGeneral::GetRandomNumber() % RAND_TABLE_SIZE];

	if ( psystem->m_nRotationRateError != 0 )
		pParticle->m_nRotationStep += CGeneral::GetRandomNumber() % (uint32)(psystem->m_nRotationRateError * 2) - psystem->m_nRotationRateError;

	if ( psystem->m_nLifeSpanErrorShape != 0 )
	{
		uint16 rnd = CGeneral::GetRandomNumber() % RAND_TABLE_SIZE;
		if(ms_afRandTable[rnd] > 0.0f)
			pParticle->m_nTimeWhenWillBeDestroyed += ms_afRandTable[rnd] * psystem->m_nLifeSpan * psystem->m_nLifeSpanErrorShape;
		else
			pParticle->m_nTimeWhenWillBeDestroyed += ms_afRandTable[rnd] * psystem->m_nLifeSpan / psystem->m_nLifeSpanErrorShape;
	}

	if ( psystem->Flags & ZCHECK_FIRST )
	{
		static bool bValidGroundFound = false;
		static CVector LastTestCoors;
		static float LastTestGroundZ;

		if(bValidGroundFound && (vecPos.x == LastTestCoors.x && vecPos.y == LastTestCoors.y && vecPos.z == LastTestCoors.z)) {
			pParticle->m_fZGround = LastTestGroundZ;
		} else {
			CColPoint point;
			CEntity *entity;
			CVector offset(0.0f, 0.0f, 0.5f);

			bValidGroundFound = false;
			CVector vecTest = pParticle->m_vecPosition + offset;
			bool found = CWorld::ProcessVerticalLine(vecTest, -100.0f, point, entity, true, true, false, false, true, false, nil);
			if(!found)
				return nil;
			if(!(point.point.z < pParticle->m_vecPosition.z))
				return nil;
			pParticle->m_fZGround = point.point.z;
			LastTestCoors = vecPos;
			LastTestGroundZ = point.point.z;
			bValidGroundFound = true;
		}
	}

	if ( psystem->Flags & ZCHECK_BUMP )
	{
		static float Z_Ground = 0.0f;

		if ( psystem->Flags & ZCHECK_BUMP_FIRST )
		{
			bool bZFound = false;

			Z_Ground = CWorld::FindGroundZFor3DCoord(vecPos.x, vecPos.y, vecPos.z, (bool *)&bZFound);

			if ( bZFound == false )
				return nil;

			pParticle->m_fZGround = Z_Ground;
		}

		pParticle->m_fZGround = Z_Ground;
	}

	switch ( type )
	{
		case PARTICLE_DEBRIS:
			pParticle->m_vecVelocity.z *= CGeneral::GetRandomNumberInRange(0.5f, 3.0f);
			break;

		case PARTICLE_EXPLOSION_MEDIUM:
			pParticle->m_nColorIntensity -= 30 * (CGeneral::GetRandomNumber() & 1); // mb "+= -30 * rand" here ?
			pParticle->m_nAnimationSpeedTimer = CGeneral::GetRandomNumber() & 7;
			pParticle->m_fSize = CGeneral::GetRandomNumberInRange(0.3f, 0.8f);
			pParticle->m_vecPosition.z -= CGeneral::GetRandomNumberInRange(-0.1f, 0.1f);
			break;

		case PARTICLE_EXPLOSION_LARGE:
			pParticle->m_nColorIntensity -= 30 * (CGeneral::GetRandomNumber() & 1); // mb "+= -30 * rand" here ?
			pParticle->m_nAnimationSpeedTimer = CGeneral::GetRandomNumber() & 7;
			pParticle->m_fSize = CGeneral::GetRandomNumberInRange(0.8f, 1.4f);
			pParticle->m_vecPosition.z -= CGeneral::GetRandomNumberInRange(-0.3f, 0.3f);
			break;

		case PARTICLE_WATER_HYDRANT:
			pParticle->m_vecPosition.z += 20.0f * psystem->m_fPositionRandomError * ms_afRandTable[CGeneral::GetRandomNumber() % RAND_TABLE_SIZE];
			break;
		default: break;
	}

	if ( fSize != 0.0f )
		pParticle->m_fSize = fSize;

	m_pUnusedListHead = pParticle->m_pNext;

	pParticle->m_pNext = psystem->m_pParticles;

	psystem->m_pParticles = pParticle;

	return pParticle;
}

void CParticle::Update()
{
	if(CTimer::m_UserPause || CTimer::m_CodePause || gbMenuActive)
		return;

	RslRGBA color = { 0, 0, 0, 0 };

	float fTimeStep = CTimer::GetTimeStep();
	float fFricDeccel50 = powf(0.50f, fTimeStep);
	float fFricDeccel80 = powf(0.80f, fTimeStep);
	float fFricDeccel90 = powf(0.90f, fTimeStep);
	float fFricDeccel95 = powf(0.95f, fTimeStep);
	float fFricDeccel96 = powf(0.96f, fTimeStep);
	float fFricDeccel99 = powf(0.99f, fTimeStep);

	CParticleObject::UpdateAll();

	// ejaculation at 23:00, 23:15, 23:30, 23:45 
	if ( CClock::ms_nGameClockHours == 23 &&
		(	   CClock::ms_nGameClockMinutes == 0 
			|| CClock::ms_nGameClockMinutes == 15 
			|| CClock::ms_nGameClockMinutes == 30
			|| CClock::ms_nGameClockMinutes == 45 ) )
	{
		AddParticle(PARTICLE_CAR_SPLASH,
					CVector(557.029f, -4.0f, 151.464f),
					CVector(0.0f, 0.0f, 2.5f),
					NULL,
					2.0f,
					CRGBA(255, 255, 255, 255),
					0,
					0,
					1,
					1000);
	}

	for ( int32 i = 0; i < NUM_PARTICLE_SYSTEMS; i++ )
	{
		tParticleSystemData *psystem = &mod_ParticleSystemManager.m_aParticles[i];
		CParticle *particle = psystem->m_pParticles;
		CParticle *prevParticle = nil;
		bool bRemoveParticle;

		if ( particle == nil )
			continue;

		for ( ; particle != nil; _Next(particle, prevParticle, psystem, bRemoveParticle) )
		{
			CVector vecWind(0.0f, 0.0f, 0.0f);

			bRemoveParticle = false;

			CVector vecMoveStep = particle->m_vecVelocity * CTimer::GetTimeStep();
			CVector vecPos = particle->m_vecPosition;

			if ( psystem->m_Type == PARTICLE_BEASTIE )
			{
				int32 nSinCosIndex = (int32)((float)particle->m_nRotation * 2.8444445f) & (SIN_COS_TABLE_SIZE - 1);
				particle->m_vecVelocity.z = Sin(nSinCosIndex) * 0.25f;
				particle->m_vecVelocity.y = Cos(nSinCosIndex);
				particle->m_vecVelocity.x = Cos(nSinCosIndex) * 0.5f;

				if ( particle->m_vecVelocity.Magnitude() > 2.0f
						|| vecPos.z > 40.0f
						|| (TheCamera.GetPosition() - vecPos).Magnitude() < 60.0f
					)
				{
					bRemoveParticle = true;
					continue;
				}
			}

			vecPos += vecMoveStep;

			if ( CWeather::Wind > 0.0f )
			{
				if ( vecMoveStep.Magnitude() != 0.0f )
				{
					vecWind.x = -CWeather::Wind * CGeneral::GetRandomNumberInRange(0.75f, 1.25f);
					vecWind.y = -CWeather::Wind * CGeneral::GetRandomNumberInRange(0.75f, 1.25f);
					vecWind *= PARTICLE_WIND_TEST_SCALE * psystem->m_fWindFactor * CTimer::GetTimeStep();
					particle->m_vecVelocity += vecWind;
				}
			}

			if(psystem->m_Type == PARTICLE_CAR_SPLASH || psystem->m_Type == PARTICLE_BOAT_SPLASH || psystem->m_Type == PARTICLE_RAINDROP_2D
				|| psystem->m_Type == PARTICLE_RAINDROP || psystem->m_Type == PARTICLE_RAINDROP_SMALL
				|| psystem->m_Type == PARTICLE_RAIN_SPLASH || psystem->m_Type == PARTICLE_RAIN_SPLASH_BIGGROW)
			{
				CGeneral::GetRandomNumber();
				if(psystem->m_Type == PARTICLE_BOAT_SPLASH || psystem->m_Type == PARTICLE_CAR_SPLASH) {
					float fWaterLevel = 0.0f;
					CWaterLevel::GetWaterLevelNoWaves(vecPos.x, vecPos.y, vecPos.z, &fWaterLevel);
					if(vecPos.z + particle->m_fSize < fWaterLevel) {
						bRemoveParticle = true;
						continue;
					}
					// left over from the water drops on the screen of Vice City
					TheCamera.GetLookDirection();
					CVector vecDist = TheCamera.GetPosition() - vecPos;
				}
			}

			if (  CTimer::GetTimeInMilliseconds() > particle->m_nTimeWhenWillBeDestroyed || particle->m_nAlpha == 0 )
			{
				bRemoveParticle = true;
				continue;
			}

			if ( particle->m_nTimeWhenColorWillBeChanged != 0 )
			{
				if ( particle->m_nTimeWhenColorWillBeChanged > CTimer::GetTimeInMilliseconds() )
				{
					float colorMul = 1.0f - float(particle->m_nTimeWhenColorWillBeChanged - CTimer::GetTimeInMilliseconds()) / float(psystem->m_ColorFadeTime);

					int32 r = psystem->m_RenderColouring.r;
					int32 g = psystem->m_RenderColouring.g;
					int32 b = psystem->m_RenderColouring.b;
					r += (int32)((float)(psystem->m_FadeDestinationColor.r - r) * colorMul);
					g += (int32)((float)(psystem->m_FadeDestinationColor.g - g) * colorMul);
					b += (int32)((float)(psystem->m_FadeDestinationColor.b - b) * colorMul);
					if(r < 0) r = 0; else if(r > 255) r = 255;
					if(g < 0) g = 0; else if(g > 255) g = 255;
					if(b < 0) b = 0; else if(b > 255) b = 255;
					particle->m_Color.r = r;
					particle->m_Color.g = g;
					particle->m_Color.b = b;
				}
				else
					particle->m_Color = psystem->m_FadeDestinationColor;
			}

			if ( psystem->Flags & CLIPOUT2D )
			{
				if ( particle->m_vecPosition.x < -10.0f || particle->m_vecPosition.x > SCREEN_WIDTH + 10.0f
					|| particle->m_vecPosition.y < -10.0f || particle->m_vecPosition.y > SCREEN_HEIGHT + 10.0f )
				{
					bRemoveParticle = true;
					continue;
				}
			}

			if ( !(psystem->Flags & SCREEN_TRAIL) )
			{
				float size;

				if ( particle->m_fExpansionRate > 0.0f )
				{
					float speed = Max(vecWind.Magnitude(), vecMoveStep.Magnitude());

					if ( psystem->m_Type == PARTICLE_EXHAUST_FUMES || psystem->m_Type == PARTICLE_ENGINE_STEAM )
						speed *= 2.0f;

					if ( ( psystem->m_Type == PARTICLE_BOAT_SPLASH || psystem->m_Type == PARTICLE_CAR_SPLASH )
							&& particle->m_fSize > 1.2f )
					{
						size = particle->m_fSize - (speed * particle->m_fExpansionRate + particle->m_fExpansionRate);
						particle->m_vecVelocity.z -= 0.15f;
					}
					else
						size = particle->m_fSize + (speed * particle->m_fExpansionRate + particle->m_fExpansionRate);
				}
				else
					size = particle->m_fSize + particle->m_fExpansionRate;

				if ( size < 0.0f )
				{
					bRemoveParticle = true;
					continue;
				}

				particle->m_fSize = size;
			}

			switch ( psystem->m_nFrictionDecceleration )
			{
				case 50:
					particle->m_vecVelocity *= fFricDeccel50;
					break;

				case 80:
					particle->m_vecVelocity *= fFricDeccel80;
					break;

				case 90:
					particle->m_vecVelocity *= fFricDeccel90;
					break;

				case 95:
					particle->m_vecVelocity *= fFricDeccel95;
					break;

				case 96:
					particle->m_vecVelocity *= fFricDeccel96;
					break;

				case 99:
					particle->m_vecVelocity *= fFricDeccel99;
					break;				
			}

			if ( psystem->m_fGravitationalAcceleration > 0.0f )
			{
				if ( -50.0f * psystem->m_fGravitationalAcceleration < particle->m_vecVelocity.z )
					particle->m_vecVelocity.z -= psystem->m_fGravitationalAcceleration * CTimer::GetTimeStep();

				if ( psystem->Flags & ZCHECK_FIRST )
				{
					if ( particle->m_vecPosition.z < particle->m_fZGround )
					{
						switch ( psystem->m_Type )
						{
							case PARTICLE_RAINDROP:
							case PARTICLE_RAINDROP_SMALL:
								{
									bRemoveParticle = true;

									if ( CGeneral::GetRandomNumber() & 1 )
									{
										AddParticle(PARTICLE_RAIN_SPLASH,
													CVector
													(
														particle->m_vecPosition.x,
														particle->m_vecPosition.y,
														0.05f + particle->m_fZGround
													),
													CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);
									}
									else
									{
										AddParticle(PARTICLE_RAIN_SPLASHUP,
													CVector
													(
														particle->m_vecPosition.x,
														particle->m_vecPosition.y,
														0.05f + particle->m_fZGround
													),
													CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);
									}

									continue;
								}
								break;

							case PARTICLE_WHEEL_WATER:
								{
									bRemoveParticle = true;

									uint16 randVal = CGeneral::GetRandomNumber();

									if ( randVal & 1 )
									{
										if ( (randVal % 5) == 0 )
										{
											AddParticle(PARTICLE_RAIN_SPLASH,
														CVector
														(
															particle->m_vecPosition.x,
															particle->m_vecPosition.y,
															0.05f + particle->m_fZGround
														),
														CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);
										}
										else
										{
											AddParticle(PARTICLE_RAIN_SPLASHUP,
														CVector
														(
															particle->m_vecPosition.x,
															particle->m_vecPosition.y,
															0.05f + particle->m_fZGround
														),
														CVector(0.0f, 0.0f, 0.0f), nil, 0.0f, 0, 0, 0, 0);
										}

									}
									continue;
								}
								break;

							case PARTICLE_BLOOD:
							case PARTICLE_BLOOD_SMALL:
								{
									bRemoveParticle = true;

									CVector vecPosn = particle->m_vecPosition;
									vecPosn.z += 1.0f;

									Randomizer++;
									int32 randVal = int32(Randomizer & 7);

									if ( randVal == 5 )
									{
										CShadows::AddPermanentShadow(1, gpBloodPoolTex, &vecPosn,
												0.1f, 0.0f, 0.0f, -0.1f,
												255,
												255, 0, 0,
												4.0f, (CGeneral::GetRandomNumber() & 4095) + 2000, 1.0f);
									}
									else if ( randVal == 2 )
									{
										CShadows::AddPermanentShadow(1, gpBloodPoolTex, &vecPosn,
												0.2f, 0.0f, 0.0f, -0.2f,
												255,
												255, 0, 0,
												4.0f, (CGeneral::GetRandomNumber() & 4095) + 8000, 1.0f);
									}
									continue;
								}
								break;
							default: break;
						}
					}
				}
				else if ( psystem->Flags & ZCHECK_STEP )
				{
					CColPoint point;
					CEntity *entity;

					if ( CWorld::ProcessVerticalLine(particle->m_vecPosition, vecPos.z, point, entity, 
														true, true, false, false, true, false, nil) )
					{
						if ( vecPos.z <= point.point.z )
						{
							vecPos.z = point.point.z;
							if ( psystem->m_Type == PARTICLE_DEBRIS2 )
							{
								particle->m_vecVelocity.x *= 0.8f;
								particle->m_vecVelocity.y *= 0.8f;
								particle->m_vecVelocity.z *= -0.4f;
								if ( particle->m_vecVelocity.z < 0.005f )
									particle->m_vecVelocity.z = 0.0f;
							}
						}
					}
				}
				else if ( psystem->Flags & ZCHECK_BUMP )
				{
					if ( particle->m_vecPosition.z < particle->m_fZGround )
					{
						switch ( psystem->m_Type )
						{
							case PARTICLE_GUNSHELL_FIRST:
							case PARTICLE_GUNSHELL:
								{
									bRemoveParticle = true;

									AddParticle(PARTICLE_GUNSHELL_BUMP1,
												CVector
												(
													particle->m_vecPosition.x,
													particle->m_vecPosition.y,
													0.05f + particle->m_fZGround
												),
												CVector
												(
													CGeneral::GetRandomNumberInRange(-0.02f, 0.02f),
													CGeneral::GetRandomNumberInRange(-0.02f, 0.02f),
													CGeneral::GetRandomNumberInRange(0.05f, 0.1f)
												),
												nil,
												particle->m_fSize, color, particle->m_nRotationStep, 0, 0, 0);

									PlayOneShotScriptObject(86, particle->m_vecPosition);
								}
								break;

							case PARTICLE_GUNSHELL_BUMP1:
								{
									bRemoveParticle = true;

									AddParticle(PARTICLE_GUNSHELL_BUMP2,
												CVector
												(
													particle->m_vecPosition.x,
													particle->m_vecPosition.y,
													0.05f + particle->m_fZGround
												),
												CVector(0.0f, 0.0f, CGeneral::GetRandomNumberInRange(0.03f, 0.06f)),
												nil,
												particle->m_fSize, color, 0, 0, 0, 0);

									PlayOneShotScriptObject(87, particle->m_vecPosition);
								}
								break;

							case PARTICLE_GUNSHELL_BUMP2:
								{
									bRemoveParticle = true;
									continue;
								}
								break;
							default: break;
						}
					}
				}
			}
			else
			{
				if ( psystem->m_fGravitationalAcceleration < 0.0f )
				{
					if ( -5.0f * psystem->m_fGravitationalAcceleration > particle->m_vecVelocity.z )
						particle->m_vecVelocity.z -= psystem->m_fGravitationalAcceleration * CTimer::GetTimeStep();
				}
				else
				{
					if ( psystem->Flags & ZCHECK_STEP )
					{
						CColPoint point;
						CEntity *entity;

						if ( CWorld::ProcessVerticalLine(particle->m_vecPosition, vecPos.z, point, entity,
														true, false, false, false, true, false, nil) )
						{
							if ( vecPos.z <= point.point.z )
							{
								vecPos.z = point.point.z;
								if ( psystem->m_Type == PARTICLE_HELI_ATTACK )
								{
									bRemoveParticle = true;
									AddParticle(PARTICLE_STEAM, vecPos, CVector(0.0f, 0.0f, 0.05f), nil, 0.2f, 0, 0, 0, 0);
									continue;
								}
							}
						}
					}
				}
			}

			if ( particle->m_nFadeToBlackTimer != 0 )
			{
				particle->m_nColorIntensity = Clamp(particle->m_nColorIntensity - particle->m_nFadeToBlackTimer,
														0, 255);
			}

			if ( particle->m_nFadeAlphaTimer != 0 )
			{
				particle->m_nAlpha = Clamp(particle->m_nAlpha - particle->m_nFadeAlphaTimer,
														0, 255);
				if ( particle->m_nAlpha == 0 )
				{
					bRemoveParticle = true;
					continue;
				}
			}

			if ( psystem->m_nAnimationSpeed != 0 )
			{
				if ( particle->m_nAnimationSpeedTimer > psystem->m_nAnimationSpeed )
				{
					particle->m_nAnimationSpeedTimer = 0;

					if ( ++particle->m_nCurrentFrame > psystem->m_nFinalAnimationFrame )
					{
						if ( psystem->Flags & CYCLE_ANIM )
							particle->m_nCurrentFrame = psystem->m_nStartAnimationFrame;
						else
							--particle->m_nCurrentFrame;
					}	
				}
				else
					++particle->m_nAnimationSpeedTimer;
			}

			if ( particle->m_nRotationStep != 0 )
				particle->m_nRotation += particle->m_nRotationStep;

			particle->m_vecPosition = vecPos;
		}
	}
}

void CParticle::Render()
{
	gFans2D = 1;

	RslRenderStateSet((RslRenderState)2, (void*)0);
	RslRenderStateSet((RslRenderState)3, (void*)1);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void*)0);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void*)0);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void*)1);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void*)5);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void*)6);

	CSprite::InitSpriteBuffer2D();

	uint32 flags = DRAW_OPAQUE;

	RslRaster *prevFrame = nil;

	for ( int32 i = 0; i < NUM_PARTICLE_SYSTEMS; i++ )
	{
		tParticleSystemData *psystem = &mod_ParticleSystemManager.m_aParticles[i];
		gClipping2D = false;
		CParticle *particle = psystem->m_pParticles;

		RslRaster **frames = psystem->m_ppRaster;
		tParticleType type = psystem->m_Type;

		if ( type == PARTICLE_ENGINE_SMOKE
			|| type == PARTICLE_ENGINE_SMOKE2
			|| type == PARTICLE_ENGINE_STEAM
			|| type == PARTICLE_CARFLAME_SMOKE
						|| type == PARTICLE_RUBBER_SMOKE || type == PARTICLE_BURNINGRUBBER_SMOKE
						|| type == PARTICLE_EXHAUST_FUMES || type == PARTICLE_CARCOLLISION_DUST )
		{
			gClipping2D = true;
		}

		if ( particle )
		{
			if ( (flags & DRAW_OPAQUE) != (psystem->Flags & DRAW_OPAQUE)
				|| (flags & DRAW_DARK) != (psystem->Flags & DRAW_DARK) )
			{
				CSprite::FlushSpriteBuffer();

				if ( psystem->Flags & DRAW_OPAQUE )
				{
					RslRenderStateSet(rslRENDERSTATESRCBLEND, (void*)5);
					RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void*)6);
				}
				else
				{
					if ( psystem->Flags & DRAW_DARK )
						RslRenderStateSet(rslRENDERSTATESRCBLEND, (void*)5);
					else
						RslRenderStateSet(rslRENDERSTATESRCBLEND, (void*)2);

					RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void*)2);
				}

				flags = psystem->Flags;
			}

			if ( frames != nil )
			{
				RslRaster *curFrame = *frames;
				if ( curFrame != prevFrame )
				{
					CSprite::FlushSpriteBuffer();
					RslRenderStateSet(rslRENDERSTATETEXTURERASTER, (void*)curFrame);
					prevFrame = curFrame;
				}
			}
		}

		float minStretch = 0.1f, maxStretch = 1.0f;
		while ( particle != nil )
		{
			bool canDraw = particle->m_nAlpha != 0;
			if(gDisplayList.GetFree() < 0x25800 || gbDontDrawParticles)
				canDraw = false;

			if ( canDraw && psystem->m_nFinalAnimationFrame != 0 && frames != nil )
			{
				RslRaster *curFrame = frames[particle->m_nCurrentFrame];
				if ( prevFrame != curFrame )
				{
					CSprite::FlushSpriteBuffer();
					RslRenderStateSet(rslRENDERSTATETEXTURERASTER, (void*)curFrame);
					prevFrame = curFrame;
				}
			}

			RslRGBA color = particle->m_Color;
			uint8 b = color.b;
			uint8 r = color.r;
			uint8 g = color.g;

			if(!canDraw) {
				particle = particle->m_pNext;
				continue;
			}
			if ( psystem->Flags & DRAWTOP2D )
			{
				CalcScreenZ(particle->m_vecPosition.z);
				float stretchTexW;
				float stretchTexH;

				if ( i == PARTICLE_RAINDROP || i == PARTICLE_RAINDROP_SMALL || i == PARTICLE_RAINDROP_2D )
				{
					stretchTexW = psystem->m_vecTextureStretch.x * CGeneral::GetRandomNumberInRange(minStretch, maxStretch) * (float)particle->m_nCurrentFrame + 63.0f;
					stretchTexH = psystem->m_vecTextureStretch.y * CGeneral::GetRandomNumberInRange(minStretch, maxStretch) * (float)particle->m_nCurrentFrame + 63.0f;
				}
				else
				{
					stretchTexW = psystem->m_vecTextureStretch.x * CGeneral::GetRandomNumberInRange(minStretch, maxStretch) + 63.0f;
					stretchTexH = psystem->m_vecTextureStretch.y * CGeneral::GetRandomNumberInRange(minStretch, maxStretch) + 63.0f;
				}

				if ( canDraw )
				{
					if ( particle->m_nRotation != 0 )
					{
						CSprite::RenderBufferedOneXLUSprite2D_Rotate_Dimension(
								particle->m_vecPosition.x,
								particle->m_vecPosition.y,
								particle->m_fSize * stretchTexW,
								particle->m_fSize * stretchTexH,
								color,
								particle->m_nColorIntensity,
								DEGTORAD((float)particle->m_nRotation),
								particle->m_nAlpha);
					}
					else
					{
						CSprite::RenderBufferedOneXLUSprite2D(
								particle->m_vecPosition.x,
								particle->m_vecPosition.y,
								particle->m_fSize * stretchTexW,
								particle->m_fSize * stretchTexH,
								color,
								particle->m_nColorIntensity,
								particle->m_nAlpha);
					}
				}

				canDraw = false;
			}

			if ( canDraw )
			{
				struct { int32 x, y, w, h; } rect;
				CVector coors;
				float w;
				float h;

				REPLAY(ReplayKey((uintptr)particle);)
				if ( CSprite::CalcScreenCoors(particle->m_vecPosition, &coors, &w, &h, true) )
				{

					if ( i == PARTICLE_ENGINE_SMOKE || i == PARTICLE_ENGINE_SMOKE2
						|| i == PARTICLE_ENGINE_STEAM
						|| i == PARTICLE_CARFLAME_SMOKE
						|| i == PARTICLE_RUBBER_SMOKE || i == PARTICLE_BURNINGRUBBER_SMOKE
						|| i == PARTICLE_EXHAUST_FUMES || i == PARTICLE_CARCOLLISION_DUST )
					{
						switch ( TheCamera.GetLookDirection() )
						{
							case LOOKING_LEFT:
							case LOOKING_RIGHT:
								w += psystem->m_vecTextureStretch.x * CGeneral::GetRandomNumberInRange(maxStretch, 7.5f);
								h += psystem->m_vecTextureStretch.y * CGeneral::GetRandomNumberInRange(minStretch, maxStretch);
								break;

							default:
								w += psystem->m_vecTextureStretch.x * CGeneral::GetRandomNumberInRange(minStretch, maxStretch);
								h += psystem->m_vecTextureStretch.y * CGeneral::GetRandomNumberInRange(minStretch, maxStretch);
								break;
						}
					}
					else if ( i == PARTICLE_WATER_HYDRANT )
					{
						w += psystem->m_vecTextureStretch.x * (1.0f - (float)((particle->m_nTimeWhenWillBeDestroyed - CTimer::GetTimeInMilliseconds()) / particle->m_nTimeWhenWillBeDestroyed));
						h += psystem->m_vecTextureStretch.y * (1.0f - (float)((particle->m_nTimeWhenWillBeDestroyed - CTimer::GetTimeInMilliseconds()) / particle->m_nTimeWhenWillBeDestroyed));
					}
					else if ( i == PARTICLE_FLYERS )
					{
						w += psystem->m_vecTextureStretch.x;
						h += psystem->m_vecTextureStretch.y;

						w = Max(w, (float)gnFlyersMinSize);
						h = Max(h, (float)gnFlyersMinSize);
					}
					else
					{
						w += psystem->m_vecTextureStretch.x * CGeneral::GetRandomNumberInRange(minStretch, maxStretch);
						h += psystem->m_vecTextureStretch.y * CGeneral::GetRandomNumberInRange(minStretch, maxStretch);
					}

					{
						if ( i == PARTICLE_WATER_HYDRANT )
						{
							// The rectangle of Vice City's CMBlur::AddRenderFx is still computed, but nothing uses it.
							CalcScreenZ(particle->m_vecPosition.z);
							if(w > 0.0f) {
								rect.x = int32(coors.x - particle->m_fSize * w);
								rect.w = int32(coors.x + particle->m_fSize * w);
							} else {
								rect.w = int32(coors.x - particle->m_fSize * w);
								rect.x = int32(coors.x + particle->m_fSize * w);
							}
							if(h > 0.0f) {
								rect.y = int32(coors.y - particle->m_fSize * h);
								rect.h = int32(coors.y + particle->m_fSize * h);
							} else {
								rect.h = int32(coors.y - particle->m_fSize * h);
								rect.y = int32(coors.y + particle->m_fSize * h);
							}
						}
						else
						{
							if ( particle->m_nRotation != 0 && i != PARTICLE_BEASTIE )
							{					
								CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension(coors.x, coors.y, coors.z,
										particle->m_fSize * w, particle->m_fSize * h,
										r,
										g,
										b,
										particle->m_nColorIntensity,
										1.0f / coors.z,
										DEGTORAD((float)particle->m_nRotation),
										particle->m_nAlpha);
							}
							else if ( psystem->Flags & SCREEN_TRAIL )
							{
								float fRotation;
								float fTrailLength;

								if ( particle->m_fZGround == 0.0f )
								{
									fTrailLength = 0.0f;
									fRotation = 0.0f;
								}
								else
								{
									float distX = coors.x - particle->m_fZGround;
									float distY = coors.y - particle->m_fExpansionRate;

									float fDist = Sqrt(distX * distX + distY * distY);
									if(fDist == 0.0f)
										fDist = 1.0f;

									fTrailLength = fDist;

									float fRot = asinf(Clamp(distX / fDist, -1.0f, 1.0f));

									fRotation = fRot;

									if ( distY < 0.0f )
										fRotation = PI - fRot;

									float fSpeed = particle->m_vecVelocity.Magnitude();

									float fNewTrailLength = fSpeed * CTimer::GetTimeStep() * w * 2.0f;

									if ( fDist > fNewTrailLength )
										fTrailLength = fNewTrailLength;
								}

								CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension(coors.x, coors.y, coors.z,
										particle->m_fSize * w,
										particle->m_fSize * h + fTrailLength * psystem->m_fTrailLengthMultiplier,
										r,
										g,
										b,
										particle->m_nColorIntensity,
										1.0f / coors.z,
										fRotation,
										particle->m_nAlpha);

								particle->m_fZGround = coors.x;				// WTF ?
								particle->m_fExpansionRate =  coors.y;		// WTF ?
							}
							else if ( psystem->Flags & SPEED_TRAIL )
							{
								CVector vecPrevPos = particle->m_vecPosition - particle->m_vecVelocity;
								float fRotation;
								float fTrailLength;
								CVector vecScreenPosition;

								if ( CSprite::CalcScreenCoors(vecPrevPos, &vecScreenPosition, &fTrailLength, &fRotation, true) )
								{
									float distX = coors.x - vecScreenPosition.x;
									float distY = coors.y - vecScreenPosition.y;

									float fDist = Sqrt(distX * distX + distY * distY);

									fTrailLength = fDist;

									float fRot = asinf(Clamp(distX / fDist, -1.0f, 1.0f));

									fRotation = fRot;

									if ( distY < 0.0f )
										fRotation = PI - fRot;
								}
								else
								{
									fRotation = 0.0f;
									fTrailLength = 0.0f;
								}

								CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension(coors.x, coors.y, coors.z,
										particle->m_fSize * w,
										particle->m_fSize * h + fTrailLength * psystem->m_fTrailLengthMultiplier,
										r,
										g,
										b,
										particle->m_nColorIntensity,
										1.0f / coors.z,
										fRotation,
										particle->m_nAlpha);
							}
							else if ( psystem->Flags & VERT_TRAIL )
							{
								float fTrailLength = Abs(particle->m_vecVelocity.z * 10.0f);

								CSprite::RenderBufferedOneXLUSprite(coors.x, coors.y, coors.z,
										particle->m_fSize * w,
										(particle->m_fSize + fTrailLength * psystem->m_fTrailLengthMultiplier) * h,
										r,
										g,
										b,
										particle->m_nColorIntensity,
										1.0f / coors.z,
										particle->m_nAlpha);
							}
							else if ( i == PARTICLE_RAINDROP_SMALL )
							{
								CSprite::RenderBufferedOneXLUSprite(coors.x, coors.y, coors.z,
										particle->m_fSize * w * 0.05f,
										particle->m_fSize * h,
										r,
										g,
										b,
										particle->m_nColorIntensity,
										1.0f / coors.z,
										particle->m_nAlpha);
							}
							/*else if ( i == PARTICLE_BOAT_WAKE )*/
							else
							{							
								CSprite::RenderBufferedOneXLUSprite(coors.x, coors.y, coors.z,
										particle->m_fSize * w,
										particle->m_fSize * h,
										r,
										g,
										b,
										particle->m_nColorIntensity,
										1.0f / coors.z,
										particle->m_nAlpha);
							}
						}
					}
				}
			}

			particle = particle->m_pNext;
		}

		CSprite::FlushSpriteBuffer();
		REPLAY(ReplayKey(0);)

	}

	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void*)0);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void*)1);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void*)1);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void*)5);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void*)6);

	gClipping2D = false;
	gFans2D = 0;
}

void CParticle::RemovePSystem(tParticleType type)
{
	tParticleSystemData *psystemdata = &mod_ParticleSystemManager.m_aParticles[type];

	for ( CParticle *particle = psystemdata->m_pParticles; particle; particle = psystemdata->m_pParticles )
		RemoveParticle(particle, nil, psystemdata);
}

void CParticle::RemoveParticle(CParticle *pParticle, CParticle *pPrevParticle, tParticleSystemData *pPSystemData)
{
	if ( pPrevParticle )
		pPrevParticle->m_pNext = pParticle->m_pNext;
	else
		pPSystemData->m_pParticles = pParticle->m_pNext;

	pParticle->m_pNext = m_pUnusedListHead;
	m_pUnusedListHead = pParticle;
}

void CParticle::AddJetExplosion(const CVector &vecPos, float fPower, float fSize)
{
	RslRGBA color = { 240, 240, 240, 255 };

	if ( fPower < 1.0f )
		fPower = 1.0f;

	CVector vecRandOffset;
	vecRandOffset.x = CGeneral::GetRandomNumberInRange(-0.4f, 0.4f);
	vecRandOffset.y = CGeneral::GetRandomNumberInRange(-0.4f, 0.4f);
	vecRandOffset.z = CGeneral::GetRandomNumberInRange(0.1f, 0.3f);
	vecRandOffset *= 2.0f;

	CVector vecStepPos = vecPos;
	float min1 = -0.02f, max1 = 0.02f, zero = 0.0f;
	float min2 = -0.04f, max2 = 0.04f, maxZ = 0.07f;
	float x, y, z;

	for(int32 i = 0; i < int32(fPower * 4.0f); i++) {
		x = CGeneral::GetRandomNumberInRange(min1, max1);
		y = CGeneral::GetRandomNumberInRange(min1, max1);
		z = CGeneral::GetRandomNumberInRange(min1, zero);
		AddParticle(PARTICLE_EXPLOSION_MFAST, vecStepPos, CVector(x, y, z), nil, fSize, color, 0, 0, 0, 0);

		x = CGeneral::GetRandomNumberInRange(min2, max2);
		y = CGeneral::GetRandomNumberInRange(min2, max2);
		z = CGeneral::GetRandomNumberInRange(zero, maxZ);
		AddParticle(PARTICLE_EXPLOSION_MFAST, vecStepPos, CVector(x, y, z), nil, fSize, color, 0, 0, 0, 0);

		x = CGeneral::GetRandomNumberInRange(min2, max2);
		y = CGeneral::GetRandomNumberInRange(min2, max2);
		z = CGeneral::GetRandomNumberInRange(zero, maxZ);
		AddParticle(PARTICLE_EXPLOSION_MFAST, vecStepPos, CVector(x, y, z), nil, fSize, color, 0, 0, 0, 0);

		vecStepPos += vecRandOffset;
	}
}

#ifndef LCS_PC	// a second version from before; the one of the original (code identical) is in Weapon.cpp. Without it the count of the PS2 check changes, a program can only have one
void CParticle::HandleShootableBirdsStuff(CEntity *entity, const CVector &camPos) {
	float fHeadingRad;
	if(-entity->GetForward().x == 0.0f && entity->GetForward().y == 0.0f)
		fHeadingRad = 0.0f;
	else
		fHeadingRad = atan2f(-entity->GetForward().x, entity->GetForward().y);
	float fHeading = RADTODEG(fHeadingRad);
	CParticle *prevParticle = nil;
	float fBirdAngle = ::Cos(DEGTORAD(1.5f));

	tParticleSystemData *psystem = &mod_ParticleSystemManager.m_aParticles[PARTICLE_BIRD_FRONT];
	CParticle *particle = psystem->m_pParticles;
	bool bRemoveParticle;

	for(; particle != nil; _Next(particle, prevParticle, psystem, bRemoveParticle)) {
		bRemoveParticle = false;

		CVector vecOffset = particle->m_vecPosition - camPos;
		CVector2D vecDist(vecOffset.x, vecOffset.y);
		vecDist.Normalise();

		float fHead = fHeading * 0.0174532162f;	// 3c8efa0c, not the usual constant
		CVector2D vecDir(-::Sin(fHead), ::Cos(fHead));
		vecDir.Normalise();

		float fDot = DotProduct2D(vecDir, vecDist);
		if(fDot > 0.0f && fDot > fBirdAngle) {
			CVector vecToCam = camPos - particle->m_vecPosition;
			if(vecToCam.MagnitudeSqr() < 40000.0f) {
				CStats::SeagullsKilled++;
				bRemoveParticle = true;

				RslRGBA color = particle->m_Color;
				uint8 alpha = particle->m_nAlpha;
				for(int32 i = 0; i < 8; i++) {
					int32 frame = CGeneral::GetRandomNumber() & 3;
					int32 rotationSpeed = CGeneral::GetRandomNumberInRange(20, 40);
					CVector vecVel;
					vecVel.x = CGeneral::GetRandomNumberInRange(-3.0f, 3.0f);
					vecVel.y = CGeneral::GetRandomNumberInRange(-3.0f, 3.0f);
					vecVel.z = CGeneral::GetRandomNumberInRange(-3.0f, 3.0f);
					CParticle *pDebris = AddParticle(PARTICLE_BIRD_DEBRIS, particle->m_vecPosition, vecVel, nil, 0.3f, color, rotationSpeed, 0, frame, 200);
					if(pDebris)
						pDebris->m_nAlpha = alpha;
				}
			}
		}
	}
}
#endif

// at the end of the file: the functions reach it by absolute address
CParticle *CParticle::m_pUnusedListHead = nil;

CParticle::CParticle() {}	// 0x1CC6A8

// Data that is declared elsewhere; values from the original executable (pc/data.py)
cParticleSystemMgr mod_ParticleSystemManager;	// 0x3D9AF8
