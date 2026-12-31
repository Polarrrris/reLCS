// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "matrix.h"
class CEntity;
class CVehicle;
class CPtrList;
class CFallingGlassPane : public CMatrix {
public: // size 0x90 ok; the words from 0x44 to 0x4F belong to the entity flags in our CMatrix
	CVector m_vecMoveSpeed; // 0x50 ok
	CVector m_vecTurn; // 0x60 ok
	uint32 m_nTimer; // 0x70 ok
	float m_fGroundZ; // 0x74 ok
	float m_fStep;  // 0x78 ok
	uint8 m_nTriIndex; // 0x7C ok
	bool m_bActive;  // 0x80 ok
	bool m_bShattered; // 0x84 ok
	bool m_bCarGlass; // 0x88 ok
	CFallingGlassPane() {}
	void Update();
	void Render();
};
enum { NUM_GLASSTRIANGLES = 5, NUM_GLASSPANES = 45, NUM_GLASSENTITIES = 32 };
class CGlass {
public:
	static void Init(); // 11e1c0
	static uint32 NumGlassEntities;
	static CEntity *apEntitiesToBeRendered[NUM_GLASSENTITIES];
	static CFallingGlassPane aGlassPanes[NUM_GLASSPANES];
	static void Update();
	static void Render();
	static int32 CalcAlphaWithNormal(CVector *normal);
	static CFallingGlassPane *FindFreePane();
	static void GeneratePanesForWindow(
		uint32, CVector, CVector, CVector, CVector, CVector, float, bool, bool, int32, bool);
	static void AskForObjectToBeRenderedInGlass(CEntity *);
	static void RenderEntityInGlass(CEntity *);
	static void RenderHiLightPolys();
	static void RenderShatteredPolys();
	static void RenderReflectionPolys();
	static void WindowRespondsToCollision(CEntity *, float, CVector, CVector, bool);
	static void WindowRespondsToSoftCollision(CEntity *, float);
	static void WasGlassHitByBullet(CEntity *, CVector);
	static void WindowRespondsToExplosion(CEntity *, CVector);
	static void CarWindscreenShatters(CVehicle *, bool);
	static bool HasGlassBeenShatteredAtCoors(float, float, float);
	static void FindWindowSectorList(CPtrList &, float *, CEntity **, float, float, float);
	static void BreakGlassPhysically(CVector, float);
};
