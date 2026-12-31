// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "entity.h"
#include "rgba.h"
enum tParticleType {
	PARTICLE_SPARK = 0,
	PARTICLE_SPARK_SMALL,
	PARTICLE_WATER_SPARK,
	PARTICLE_WHEEL_DIRT,
	PARTICLE_SAND,
	PARTICLE_WHEEL_WATER,
	PARTICLE_BLOOD,
	PARTICLE_BLOOD_SMALL,
	PARTICLE_BLOOD_SPURT,
	PARTICLE_DEBRIS,
	PARTICLE_DEBRIS2,
	PARTICLE_FLYERS,
	PARTICLE_WATER,
	PARTICLE_FLAME,
	PARTICLE_FIREBALL,
	PARTICLE_GUNFLASH,
	PARTICLE_GUNFLASH_NOANIM,
	PARTICLE_GUNSMOKE,
	PARTICLE_GUNSMOKE2,
	PARTICLE_CIGARETTE_SMOKE,
	PARTICLE_SMOKE,
	PARTICLE_SMOKE_SLOWMOTION,
	PARTICLE_DRY_ICE,
	PARTICLE_TEARGAS,
	PARTICLE_GARAGEPAINT_SPRAY,
	PARTICLE_SHARD,
	PARTICLE_SPLASH,
	PARTICLE_CARFLAME,
	PARTICLE_STEAM,
	PARTICLE_STEAM2,
	PARTICLE_STEAM_NY,
	PARTICLE_STEAM_NY_SLOWMOTION,
	PARTICLE_GROUND_STEAM,
	PARTICLE_ENGINE_STEAM,
	PARTICLE_RAINDROP,
	PARTICLE_RAINDROP_SMALL,
	PARTICLE_RAIN_SPLASH,
	PARTICLE_RAIN_SPLASH_BIGGROW,
	PARTICLE_RAIN_SPLASHUP,
	PARTICLE_WATERSPRAY,
	/* no WATERDROP and BLOODDROP in LCS */ PARTICLE_EXPLOSION_MEDIUM,
	PARTICLE_EXPLOSION_LARGE,
	PARTICLE_EXPLOSION_MFAST,
	PARTICLE_EXPLOSION_LFAST,
	PARTICLE_CAR_SPLASH,
	PARTICLE_BOAT_SPLASH,
	PARTICLE_BOAT_THRUSTJET,
	PARTICLE_WATER_HYDRANT,
	PARTICLE_WATER_CANNON,
	PARTICLE_EXTINGUISH_STEAM,
	PARTICLE_PED_SPLASH,
	PARTICLE_PEDFOOT_DUST,
	PARTICLE_CAR_DUST,
	PARTICLE_HELI_DUST,
	PARTICLE_HELI_ATTACK,
	PARTICLE_ENGINE_SMOKE,
	PARTICLE_ENGINE_SMOKE2,
	PARTICLE_CARFLAME_SMOKE,
	PARTICLE_FIREBALL_SMOKE,
	PARTICLE_PAINT_SMOKE,
	PARTICLE_TREE_LEAVES,
	PARTICLE_CARCOLLISION_DUST,
	PARTICLE_CAR_DEBRIS,
	PARTICLE_BIRD_DEBRIS,
	PARTICLE_HELI_DEBRIS,
	PARTICLE_EXHAUST_FUMES,
	PARTICLE_RUBBER_SMOKE,
	PARTICLE_BURNINGRUBBER_SMOKE,
	PARTICLE_BULLETHIT_SMOKE,
	PARTICLE_GUNSHELL_FIRST,
	PARTICLE_GUNSHELL,
	PARTICLE_GUNSHELL_BUMP1,
	PARTICLE_GUNSHELL_BUMP2,
	PARTICLE_ROCKET_SMOKE,
	PARTICLE_TEST,
	PARTICLE_BIRD_FRONT,
	PARTICLE_SHIP_SIDE,
	PARTICLE_BEASTIE,
	PARTICLE_RAINDROP_2D,
	PARTICLE_HEATHAZE,
	PARTICLE_HEATHAZE_IN_DIST,
	PARTICLE_HYDRANT_STEAM /* 81, name ours: the steam of POBJECT_FIRE_HYDRANT_STEAM */,
	MAX_PARTICLES,
	NUM_PARTICLE_SYSTEMS = MAX_PARTICLES,
	PARTICLE_FIRST = PARTICLE_SPARK,
	PARTICLE_LAST = PARTICLE_HYDRANT_STEAM
};
class CParticle;
enum { // tParticleSystemData::Flags, names from Vice City
	ZCHECK_FIRST = 1,
	ZCHECK_STEP = 2,
	DRAW_OPAQUE = 4,
	SCREEN_TRAIL = 8,
	SPEED_TRAIL = 0x10,
	RAND_VERT_V = 0x20,
	CYCLE_ANIM = 0x40,
	DRAW_DARK = 0x80,
	VERT_TRAIL = 0x100,
	DRAWTOP2D = 0x400,
	CLIPOUT2D = 0x800,
	ZCHECK_BUMP = 0x1000,
	ZCHECK_BUMP_FIRST = 0x2000
};
struct tParticleSystemData { // size 0x94 ok
	tParticleType m_Type;  // 0x00
	char m_aName[20];  // 0x04
	float m_fCreateRange;  // 0x18 ok
	float m_fDefaultInitialRadius; // 0x1C ok
	float m_fExpansionRate;  // 0x20 ok
	uint16 m_nZRotationInitialAngle;
	int16 m_nZRotationAngleChangeAmount;
	uint16 m_nZRotationChangeTime, m_nZRadiusChangeTime; // 0x24, not used in LCS
	float m_fInitialZRadius, m_fZRadiusChangeAmount; // 0x2C, not used in LCS
	uint16 m_nFadeToBlackTime; // 0x34 ok
	uint8 m_nFadeToBlackInitialIntensity; // 0x36 ok
	int16 m_nFadeToBlackAmount; // 0x38 ok
	uint8 m_nFadeAlphaInitialIntensity; // 0x3A ok
	uint16 m_nFadeAlphaTime; // 0x3C ok
	int16 m_nFadeAlphaAmount; // 0x3E ok
	uint8 m_nStartAnimationFrame, m_nFinalAnimationFrame; // 0x40, 0x41 ok
	uint16 m_nAnimationSpeed; // 0x42 ok
	uint16 m_nRotationSpeed; // 0x44 ok
	float m_fGravitationalAcceleration; // 0x48 ok
	uint32 m_nFrictionDecceleration; // 0x4C ok
	uint32 m_nLifeSpan;  // 0x50 ok, unsigned conversion to float, unsigned conversion to float
	float m_fPositionRandomError, m_fVelocityRandomError, m_fExpansionRateError; // 0x54, 0x58, 0x5C ok
	int32 m_nRotationRateError; // 0x60 ok
	uint32 m_nLifeSpanErrorShape; // 0x64 ok
	float m_fTrailLengthMultiplier; // 0x68 ok
	uint32 Flags;   // 0x6C ok
	RslRGBA m_RenderColouring; // 0x70 ok
	uint8 m_InitialColorVariation; // 0x74 ok
	RslRGBA m_FadeDestinationColor; // 0x78 ok
	uint32 m_ColorFadeTime;  // 0x7C ok
	struct {
		float x, y;
	} m_vecTextureStretch; // 0x80 ok
	float m_fWindFactor;  // 0x88 ok
	RslRaster **m_ppRaster;  // 0x8C ok
	CParticle *m_pParticles; // 0x90 ok
};
class cParticleSystemMgr {
public:
	cParticleSystemMgr();
	tParticleSystemData *m_aParticles; // a pointer in LCS: the table is loaded with the game data
	void Initialise();
};
extern cParticleSystemMgr mod_ParticleSystemManager; // 3d9af8
class CParticle {
public: // size 0x50 ok
	enum { RAND_TABLE_SIZE = 20, SIN_COS_TABLE_SIZE = 1024 };
	CVector m_vecPosition;  // 0x00 ok
	CVector m_vecVelocity;  // 0x10 ok
	uint32 m_nTimeWhenWillBeDestroyed; // 0x20 ok
	uint32 m_nTimeWhenColorWillBeChanged; // 0x24 ok
	float m_fZGround;  // 0x28 ok
	uint8 m_nColorIntensity, m_nAlpha; // 0x2C, 0x2D ok
	float m_fSize;   // 0x30 ok
	float m_fExpansionRate;  // 0x34 ok
	int16 m_nFadeToBlackTimer, m_nFadeAlphaTimer; // 0x38, 0x3A ok
	uint16 m_nAnimationSpeedTimer; // 0x3C ok
	int16 m_nRotationStep;  // 0x3E ok
	int16 m_nRotation;  // 0x40 ok
	uint8 m_nCurrentFrame;  // 0x42 ok
	RslRGBA m_Color;  // 0x44 ok
	CParticle *m_pNext;  // 0x48 ok

	CParticle(); // 1cc6a8, empty
	static float ms_afRandTable[RAND_TABLE_SIZE];
	static CParticle *m_pUnusedListHead; // 3d9db0
	static CParticle *_Next(
		CParticle *pParticle, CParticle *&pPrevParticle, tParticleSystemData *pPSystemData, bool bRemoveParticle)
	{
		if (bRemoveParticle) {
			RemoveParticle(pParticle, pPrevParticle, pPSystemData);
			if (pPrevParticle)
				return pPrevParticle->m_pNext;
			return pPSystemData->m_pParticles;
		}
		pPrevParticle = pParticle;
		return pParticle->m_pNext;
	}
	static float m_SinTable[SIN_COS_TABLE_SIZE], m_CosTable[SIN_COS_TABLE_SIZE];
	static float Sin(int32 value) { return m_SinTable[value]; }
	static float Cos(int32 value) { return m_CosTable[value]; }
	static void ReloadConfig();
	static void Initialise();
	static void Shutdown();
	static void AddParticlesAlongLine(tParticleType, const CVector &, const CVector &, const CVector &, float,
		CEntity *, float, int32, int32, int32, int32);
	static CParticle *AddParticle(tParticleType type, const CVector &pos, const CVector &dir, CEntity *entity = 0,
		float size = 0.0f, int32 rotationSpeed = 0, int32 rotation = 0, int32 frame = 0, int32 lifeSpan = 0);
	static CParticle *AddParticle(tParticleType type, const CVector &pos, const CVector &dir, CEntity *entity,
		float size, const RslRGBA &colour, int32 rotationSpeed = 0, int32 rotation = 0, int32 frame = 0,
		int32 lifeSpan = 0);
	static void Update();
	static void Render();
	static void RemovePSystem(tParticleType);
	static void RemoveParticle(CParticle *, CParticle *, tParticleSystemData *);
	static void AddJetExplosion(const CVector &, float, float);
	static void HandleShootableBirdsStuff(CEntity *, const CVector &);
};

// textures, names from Vice City
extern RslRaster *gpDotRaster, *gpHeatHazeRaster, *gpRainDripRaster[2], *gpRainDripDarkRaster[2], *gpCarSplashRaster[4];
