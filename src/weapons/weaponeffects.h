#pragma once
#include "vector.h"
#include "rgba.h"
class CEntity;

class CWeaponEffects {
public: // 0x40 bytes
	bool m_bActive;
	CVector m_vecPos; // 0x10
	float m_fSize;  // 0x20, set, not read
	float m_fRotation; // 0x24
	float m_fRotationLimit; // 0x28, name ours; always 0
	CRGBA m_colour;  // 0x2C
	CEntity *m_pEntity; // 0x30
	float m_fHealth; // 0x34, 0..1: the value (brightness) of the colour
	CWeaponEffects(); // empty
	static void Init();
	static void MarkTarget(CVector pos, uint8 red, uint8 green, uint8 blue, uint8 alpha, float size, CEntity *entity);
	static void ClearCrossHair();
	static void Render();
};
extern CWeaponEffects gCrossHair; // 0x60B810
