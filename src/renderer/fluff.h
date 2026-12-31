// Fluff: moving things, scrolling signs, plane trails and banners. Members after Vice City, offsets from the code
#pragma once
#include "entity.h"
class CPlaneTrail {
public: // size 0x140 ok
	CVector m_pos[16];
	int32 m_time[16]; // 0x100
	void Init();
	void Render(float visibility);
	void RegisterPoint(CVector pos);
};
class CPlaneTrails {
public:
	static CPlaneTrail aArray[6];
	static void Init();
	static void Update();
	static void Render();
	static void RegisterPoint(CVector pos, uint32 id);
};
class CPlaneBanner {
public: // size 0x80 ok
	CVector m_pos[8];
	void Init();
	void Update();
	void Render();
	void RegisterPoint(CVector pos);
};
class CPlaneBanners {
public:
	static CPlaneBanner aArray[5];
	static void Init();
	static void Update();
	static void Render();
	static void RegisterPoint(CVector pos, uint32 id);
};
class CMovingThing {
public: // size 0x30 ok
	CMovingThing *m_pNext, *m_pPrev; // 0x00
	uint16 m_nType;  // 0x08
	uint16 m_farAway; // 0x0A
	CVector m_vecPosn; // 0x10
	CEntity *m_pEntity; // 0x20
	void Update();
	void AddToList(CMovingThing *thing);
	void RemoveFromList();
};
enum { NUMMOVINGTHINGS = 48 };
class CMovingThings {
public:
	static CMovingThing StartCloseList, EndCloseList;
	static uint16 Num;
	static CMovingThing aMovingThings[NUMMOVINGTHINGS];
	static void Init();
	static void Shutdown();
	static void Update();
	static void Render();
	static void PossiblyAddThisEntity(CEntity *ent);
	static void RegisterOne(CEntity *ent, uint16 type);
};
class CScrollBar {
public: // size 0x80 ok
	uint32 m_Counter; // 0x00
	const char *m_pMessage; // 0x04
	CVector m_Position; // 0x10
	int32 unk_20;
	uint32 m_MessageCurrentChar, m_MessageLength; // 0x24
	RslV3 m_Size;  // 0x2C
	float m_fIntensity; // 0x38
	uint8 m_MessageBar[40]; // 0x3C
	uint8 m_Type;  // 0x64
	int32 m_bVisible; // 0x68
	uint8 m_uRed, m_uGreen, m_uBlue; // 0x6C
	float m_fScale;  // 0x70
	CScrollBar() { m_bVisible = false; }
	void SetVisibility(bool visible) { m_bVisible = visible; }
	int32 IsVisible() { return m_bVisible; }
	void Init(CVector pos1, CVector pos2, uint8 type, uint8 red, uint8 green, uint8 blue, float scale);
	void Update();
	void Render();
};
