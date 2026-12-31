// C2dEffect with the attractor members; the light and particle part is in effects.h of the drawing code, the same class
// with this layout
#pragma once
#include "vector.h"
#include "rgba.h"
enum ePedAttractorType {
	ATTRACTOR_ATM,
	ATTRACTOR_SEAT,
	ATTRACTOR_STOP,
	ATTRACTOR_PIZZA,
	ATTRACTOR_SHELTER,
	ATTRACTOR_ICECREAM
}; // ok (CPed::SetNewAttraction)
enum { ATTRACTORTYPE_ICECREAM, ATTRACTORTYPE_STARE };
enum { EFFECT_LIGHT, EFFECT_PARTICLE, EFFECT_ATTRACTOR, EFFECT_PED_ATTRACTOR, EFFECT_SUNGLARE };
class C2dEffect {
public: // size 0x40
	C2dEffect() {}
	~C2dEffect() {} // ~CVehicleToEffect has the loop over the array
	struct Attractor {
		RslV3 dir;
		uint8 type, probability;
	};
	struct PedAttractor {
		RslV3 queueDir;
		RslV3 useDir;
		uint8 type;
	}; // 0x18, 0x24 ok (proven by the constructor of CPedAttractor), type at 0x30 ok
	CVector pos; // 0x00 ok
	CRGBA col; // 0x10
	uint8 type; // 0x14 ok
	union {
		Attractor attractor;
		PedAttractor pedattr;
	}; // 0x18
};
C2dEffect *Get2dEffects(); // 1f1a70, name ours
inline C2dEffect *
CBaseModelInfo::Get2dEffect(int32 n)
{
	return m_2dEffectsID >= 0 ? &Get2dEffects()[m_2dEffectsID + n] : 0;
}
