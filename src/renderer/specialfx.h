// CSpecialFX, CBulletTraces, CMotionBlurStreaks, CBrightLights, CMoneyMessages
#pragma once
#include "vector.h"
#include "rgba.h"
#include "game.h"
enum { NUMBRIGHTLIGHTS = 32 };
enum {
	BRIGHTLIGHT_INVALID,
	BRIGHTLIGHT_TRAFFIC_GREEN,
	BRIGHTLIGHT_TRAFFIC_YELLOW,
	BRIGHTLIGHT_TRAFFIC_RED,
	BRIGHTLIGHT_FRONT_LONG,
	BRIGHTLIGHT_FRONT_SMALL,
	BRIGHTLIGHT_FRONT_BIG,
	BRIGHTLIGHT_FRONT_TALL, // white
	BRIGHTLIGHT_REAR_LONG,
	BRIGHTLIGHT_REAR_SMALL,
	BRIGHTLIGHT_REAR_BIG,
	BRIGHTLIGHT_REAR_TALL, // red
	BRIGHTLIGHT_SIREN // colour from the light
};
class CBrightLight {
public: // size 0x50 ok
	CVector m_pos; // 0x00
	CVector m_up; // 0x10
	CVector m_side; // 0x20
	CVector m_front; // 0x30
	float m_camDist; // 0x40
	uint8 m_type; // 0x44
	uint8 m_red, m_green, m_blue; // 0x45
	CBrightLight() {}
};
class CBrightLights {
public:
	static int32 NumBrightLights;
	static CBrightLight aBrightLights[NUMBRIGHTLIGHTS];
	static void Init();
	static void Render();
	static void RenderOutGeometryBuffer();
	static void RegisterOne(
		CVector pos, CVector up, CVector side, CVector front, uint8 type, uint8 red, uint8 green, uint8 blue);
};

#define NUMSHINYTEXTS 32
enum { SHINYTEXT_WALK = 1, SHINYTEXT_FLAT };
class CShinyText {
public: // size 0x70 ok
	CPlainVector m_verts[4]; // 0x00
	RslV2 m_texCoords[4]; // 0x40
	float m_camDist; // 0x60
	uint8 m_type; // 0x64
	uint8 m_red, m_green, m_blue;
	CShinyText() {}
};
class CShinyTexts {
public:
	static int32 NumShinyTexts;
	static CShinyText aShinyTexts[NUMSHINYTEXTS];
	static void Init();
	static void Render();
	static void RenderOutGeometryBuffer();
	static void RegisterOne(CVector p0, CVector p1, CVector p2, CVector p3, float u0, float v0, float u1, float v1,
		float u2, float v2, float u3, float v3, uint8 type, uint8 red, uint8 green, uint8 blue, float maxDist);
};

#define NUMBULLETTRACES 16
class CBulletTrace {
public: // size 0x40 ok
	CVector m_vecStartPos; // 0x00
	CVector m_vecEndPos; // 0x10
	bool m_bInUse; // 0x20
	uint32 m_nCreationTime; // 0x24
	uint32 m_nLifeTime; // 0x28
	float m_fThickness; // 0x2C
	uint8 m_fVisibility; // 0x30
	CBulletTrace() {}
	void Update();
};
class CEntity;
class CBulletTraces {
public:
	static CBulletTrace aTraces[NUMBULLETTRACES];
	static void Init();
	static void AddTrace(CVector *start, CVector *end, float thickness, uint32 lifeTime, uint8 visibility);
	static void AddTrace(CVector *start, CVector *end, int32 weaponType, CEntity *shooter);
	static void Render();
	static void Update();
};

#define NUMMBLURSTREAKS 4
class CRegisteredMotionBlurStreak {
public: // size 0x80 ok
	uintptr m_id; // 0x00
	uint8 m_red, m_green, m_blue; // 0x04
	CVector m_pos1[3]; // 0x10
	CVector m_pos2[3]; // 0x40
	bool m_isValid[3]; // 0x70
	CRegisteredMotionBlurStreak() {}
	void Update();
	void Render();
};
class CMotionBlurStreaks {
public:
	static CRegisteredMotionBlurStreak aStreaks[NUMMBLURSTREAKS];
	static void Init();
	static void Update();
	static void RegisterStreak(uintptr id, uint8 r, uint8 g, uint8 b, CVector p1, CVector p2);
	static void Render();
};

#define NUMMONEYMESSAGES 16
class CMoneyMessage {
public: // size 0x50 ok
	uint32 m_nTimeRegistered; // 0x00
	CVector m_vecPosition; // 0x10
	uint16 m_aText[16]; // 0x20
	RslRGBA m_Colour; // 0x40
	float m_fSize; // 0x44
	float m_fOpacity; // 0x48
	CMoneyMessage() {}
	void Render();
};
class CMoneyMessages {
public:
	static CMoneyMessage aMoneyMessages[NUMMONEYMESSAGES];
	static void Init();
	static void Render();
	static void RegisterOne(
		CVector vecPos, char *pText, uint8 bRed, uint8 bGreen, uint8 bBlue, float fSize, float fOpacity);
};
