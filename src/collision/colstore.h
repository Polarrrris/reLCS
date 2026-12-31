// CColStore
#pragma once
#include "game.h"
#include "pools.h"
#include "zones.h"

struct CColRect : public CRect {
	bool IsPointInside(const CVector2D &p)
	{
		if (p.x < left || p.x > right || p.y < top || p.y > bottom)
			return false;
		return true;
	}
	bool IsPointInside(const CVector2D &p, float extra)
	{
		if (p.x < left - extra || p.x > right + extra || p.y < top - extra || p.y > bottom + extra)
			return false;
		return true;
	}
};
struct ColDef {
	int32 unused;
	int32 isLoaded;
	CColRect bounds;
	char name[24];
	void *chunk;
}; // 0x34 bytes

class CColStore {
public:
	static CPool<ColDef, ColDef> *ms_pColPool;
	static bool m_onlyBB;
	static void Initialise(); // 0x113550
	static void Load(bool onlyBB, CPool<ColDef, ColDef> *pool);
	static ColDef *GetSlot(int32 slot) { return ms_pColPool->GetSlot(slot); }
	static char *GetColName(int32 slot);
	static void LoadColCHK(int32 slot, void *data, void *chunk);
	static void RemoveCol(int32 slot);
	static void RemoveAllCollision();
	static CColRect &GetBoundingBox(int32 slot);
	static eLevelName GetLevel(const CVector &pos);
	static void AddCollisionNeededAtPosn(const CVector &pos);
	static void LoadCollision(const CVector &pos, eLevelName level = LEVEL_GENERIC);
	static void RequestCollision(const CVector &pos);
	static void EnsureCollisionIsInMemory(const CVector &pos);
	static bool HasCollisionLoaded(const CVector &pos);
	static bool HasCollisionLoaded(eLevelName level);
	static bool DoScriptsWantThisIn(int32 slot);
};
