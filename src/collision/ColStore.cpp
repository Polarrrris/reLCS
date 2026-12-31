#include "collision.h"
#include "modelinfo.h"
#include "streaming.h"
#include "heap.h"
#include "world.h"
#include "zones.h"
#include "pools.h"
#include "game.h"
#include "script.h"
#include "timer.h"
#include "script.h"
#include "garages.h"
#include "colstore.h"

enum { COLSTORESIZE = 15, MODELINFOSIZE = 4900 };

struct ColModelEntry {
	int32 modelIndex;
	CColModel *colModel;
};

CPool<ColDef, ColDef> *CColStore::ms_pColPool = 0;
bool CColStore::m_onlyBB = false;

static struct {
	int32 active;
} bLoadAtSecondPosition; // the original order of the stores shows that it is not a plain variable
static CVector secondPosition;

void
CColStore::Initialise()
{
	bLoadAtSecondPosition.active = false;
}

char *
CColStore::GetColName(int32 slot)
{
	return GetSlot(slot)->name;
}

#ifdef LCS_64
#include "../rw/DiscObjects.h"
static void *gColChunks[COLSTORESIZE], *gColObjects[COLSTORESIZE]; // copy of the chunk, the models made from it
#endif

void
CColStore::LoadColCHK(int32 slot, void *data, void *chunk)
{
	ColDef *def = GetSlot(slot);
	def->chunk = chunk;
	CStreaming::RegisterPointer(&def->chunk, 1, true);
#ifdef LCS_64
	{
		base::sChunkHeader *header = (base::sChunkHeader *)data - 1;
		cDiscObjects disc(header, "collision");
		int32 num = 0;
		while (((const int32 *)data)[num * 2] != -1) // 8 bytes for each in the file
			num++;
		ColModelEntry *entries = (ColModelEntry *)disc.Array(cDiscObjects::Address(data), DISC_ColModelEntry, num + 1);
		disc.Finish();
		disc.NumUnused();
		gColChunks[slot] = header;
		gColObjects[slot] = disc.TakeMemory();
		data = entries;
	}
#endif
	for (; ((ColModelEntry *)data)->modelIndex != -1; data = (ColModelEntry *)data + 1) {
		CBaseModelInfo *mi = CModelInfo::GetModelInfo(((ColModelEntry *)data)->modelIndex);
		mi->m_colModel = ((ColModelEntry *)data)->colModel;
		mi->m_bOwnsColModel = true;
		CStreaming::RegisterPointer(&mi->m_colModel, 1, true);
	}
	def->isLoaded = true;
}

void
CColStore::RemoveCol(int32 slot)
{
	int32 id;
	ColDef *def = GetSlot(slot);
	DebugPrintf("rem col %d :- %s\n", slot, def->name);
	def->isLoaded = false;
	for (id = 0; id < MODELINFOSIZE; id++)
		if (CModelInfo::GetModelInfo(id) && CModelInfo::GetModelInfo(id)->GetColModel() &&
			CModelInfo::ms_modelInfoPtrs[id]->GetColModel()->level == slot)
			CModelInfo::ms_modelInfoPtrs[id]->GetColModel()->RemoveCollisionVolumes();
	for (id = 0; id < MODELINFOSIZE; id++)
		if (CModelInfo::GetModelInfo(id) && CModelInfo::GetModelInfo(id)->GetColModel() &&
			CModelInfo::ms_modelInfoPtrs[id]->GetColModel()->level == slot) {
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(id);
			mi->m_colModel = &nullCollision;
			mi->m_bOwnsColModel = false;
			CStreaming::UnregisterPointer(&mi->m_colModel, 1);
		}
	if (def->chunk) {
		CStreaming::UnregisterPointer(&def->chunk, 1);
		cSmallHeap::msInstance.Free(def->chunk);
		def->chunk = 0;
	}
#ifdef LCS_64
	if (gColChunks[slot]) {
		cMainMemoryManager::Instance()->Free(gColChunks[slot]);
		cDiscObjects::FreeMemory(gColObjects[slot]);
		gColChunks[slot] = gColObjects[slot] = nil;
	}
#endif
}

CColRect &
CColStore::GetBoundingBox(int32 slot)
{
	return GetSlot(slot)->bounds;
}

CVector &
LevelPos(eLevelName level)
{
	static CVector levelPos[4] = { CVector(1060.0f, -800.0f, 0.0f), CVector(1060.0f, -800.0f, 0.0f),
		CVector(350.0f, -624.0f, 0.0f), CVector(-670.0f, -511.0f, 0.0f) };
	//! @bug reads behind the end of the table for the tunnel and finds this
	PC_ONLY(if (level == LEVEL_ANY) return secondPosition;)
	return levelPos[level];
}

// The level of a position. Near the player it is the level the game is in; remembers the last known one.
eLevelName
CColStore::GetLevel(const CVector &pos)
{
	static eLevelName lastPlayerLevel = LEVEL_INDUSTRIAL;
	static eLevelName lastZoneLevel = LEVEL_INDUSTRIAL;
	bool nearPlayer = Abs(FindPlayerCoors().x - pos.x) < 5.0f && Abs(FindPlayerCoors().y - pos.y) < 5.0f &&
		Abs(FindPlayerCoors().z - pos.z) < 5.0f;
	if (nearPlayer) {
		if (CGame::currLevel != LEVEL_GENERIC)
			lastPlayerLevel = CGame::currLevel;
		return lastPlayerLevel;
	}
	eLevelName level = gpTheZones->GetLevelFromPosition(&pos);
	if (level != LEVEL_GENERIC)
		lastZoneLevel = level;
	return lastZoneLevel;
}

void
CColStore::AddCollisionNeededAtPosn(const CVector &pos)
{
	bLoadAtSecondPosition.active = true;
	secondPosition = pos;
}

extern eLevelName gIslandA,
	gIslandB; // 3d9bf0, 3d9bf4: the two levels that are wanted while going from one to the other

//! MAYBE: a helper of ours, whether the original had one is not known
inline bool
IsSlotInLevel(int32 slot, bool isIndust, eLevelName level)
{
	return isIndust ? level == LEVEL_INDUSTRIAL : CColStore::GetBoundingBox(slot).IsPointInside(LevelPos(level));
}

void
CColStore::LoadCollision(const CVector &pos, eLevelName level)
{
	bool requested = false;

	if (CStreaming::ms_disableStreaming)
		return;

	eLevelName wantedLevel = level != LEVEL_GENERIC ? level : GetLevel(pos);
	eLevelName other = gIslandA;
	if (wantedLevel == other)
		other = gIslandB;

	for (int32 i = 1; i < COLSTORESIZE; i++) {
		if (GetSlot(i) && DoScriptsWantThisIn(i)) {
			bool isIndust = strcasecmp(GetColName(i), "indust") == 0;
			bool wanted = IsSlotInLevel(i, isIndust, wantedLevel);
			if (!wanted && other != LEVEL_GENERIC)
				wanted = IsSlotInLevel(i, isIndust, other);
			if (wanted) {
				if (!CStreaming::HasModelLoaded(STREAM_OFFSET_COL + i)) {
					CStreaming::RequestCol(i, STREAMFLAGS_PRIORITY);
					requested = true;
				}
			} else
				CStreaming::RemoveCol(i);
		}
	}
	bLoadAtSecondPosition.active = false;
	if (requested) {
		DebugPrintf("FREEZING GAME while loading requested collision!\n");
		CTimer::Suspend();
		CStreaming::LoadAllRequestedModels(false);
		CGarages::SetupAnyGaragesForThisIsland();
		CTimer::Resume();
	}
}

void
CColStore::EnsureCollisionIsInMemory(const CVector &pos)
{
}

void
CColStore::RequestCollision(const CVector &pos)
{
	for (int32 i = 1; i < COLSTORESIZE; i++)
		if (GetSlot(i) && DoScriptsWantThisIn(i) && GetBoundingBox(i).IsPointInside(LevelPos(GetLevel(pos)), -115.0f))
			CStreaming::RequestCol(i, STREAMFLAGS_PRIORITY);
}

bool
CColStore::HasCollisionLoaded(const CVector &pos)
{
	return HasCollisionLoaded(GetLevel(pos));
}

bool
CColStore::HasCollisionLoaded(eLevelName level)
{
	CVector pos = LevelPos(level);
	for (int32 i = 1; i < COLSTORESIZE; i++)
		if (GetSlot(i) && DoScriptsWantThisIn(i))
			if ((strcasecmp(GetColName(i), "indust") == 0 ? level == LEVEL_INDUSTRIAL
														  : GetBoundingBox(i).IsPointInside(pos)))
				if (!GetSlot(i)->isLoaded)
					return false;
	return true;
}

void
CColStore::RemoveAllCollision()
{
	for (int32 i = 1; i < COLSTORESIZE; i++)
		if (GetSlot(i) && CStreaming::CanRemoveCol(i))
			CStreaming::RemoveCol(i);
}

void
CColStore::Load(bool onlyBB, CPool<ColDef, ColDef> *pool)
{
	ms_pColPool = pool;
	m_onlyBB = onlyBB;
}

// Fort Staunton exists twice, before and after its destruction
bool
CColStore::DoScriptsWantThisIn(int32 slot)
{
	ColDef *def;
	if (ms_pColPool->m_flags[slot] & 0x80)
		def = 0;
	else
		def = &ms_pColPool->m_entries[slot];
	if (def) {
		if (strcmp(def->name, "fortstaunton") == 0) {
			if (CTheScripts::FSDestroyedFlag && *(int32 *)&CTheScripts::ScriptSpace[CTheScripts::FSDestroyedFlag] == 1)
				def = 0;
		} else if (strcmp(def->name, "fortdestroyed") == 0) {
			if (CTheScripts::FSDestroyedFlag && *(int32 *)&CTheScripts::ScriptSpace[CTheScripts::FSDestroyedFlag] != 1)
				def = 0;
		}
	}
	return def != 0;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
CColModel nullCollision; // 0x3DF510
