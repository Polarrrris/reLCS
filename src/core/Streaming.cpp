// CStreaming
#include "stl.h"
#include "streaming.h"
#include "world.h"
#include "pools.h"
#include "modelinfo.h"
#include "modelindices.h"
#include "general.h"
#include "timer.h"
#include "camera.h"
#include "zones.h"
#include "gangs.h"
#include "population.h"
#include "carctrl.h"
#include "wanted.h"
#include "radar.h"
#include "renderer.h"
#include "dmaudio.h"
#include "game.h"
#include "script.h"
#include "pad.h"
#include "animation.h"
#include "heap.h"
#include "chunk.h"
#include "cdstream.h"
#include "worldstream.h"
#include "entityext.h"
#include "script.h"

class CColStore {
public:
	static char *GetColName(int32 slot);
	static void LoadColCHK(int32 slot, void *data, void *chunk);
	static void RemoveCol(int32 slot);
	static void AddCollisionNeededAtPosn(const CVector &pos);
	static void LoadCollision(const CVector &pos, eLevelName level = LEVEL_GENERIC);
	static void EnsureCollisionIsInMemory(const CVector &pos);
};
class CMattRenderer : public base::cSingleton<CMattRenderer> {
public:
	void Reset();
};
//! MAYBE: a helper of ours, whether the original had one is not known
inline TexListDef *
GetTexList(int32 slot)
{
	return CTexListStore::ms_pTexListPool->GetSlot(slot);
} // name ours
bool FileExistsOnMemCard(uint32 id);
void debugstub(const char *fmt, ...); // name ours: empty function with variable arguments (0x192AA8)
const char *GetLevelSplashScreen(int level);
void LoadSplash(const char *name);
void LoadingIslandScreen(const char *name);
bool FindCdImage(const char *name, uint32 *offset, uint32 *size); // 0x146F80, name ours: position of a file on the disc
void gpuFlush(); // 0x31ED18, name ours
extern "C" int sprintf(char *str, const char *fmt, ...);
extern char gString[];
extern int32 gNumBlocksMoved; // 0x3D9CA0, name ours: set by cMemoryManager::Defragment
struct sPointerKey {
	uintptr address;
	sPointerKey(void *p) : address((uintptr)p) {}
	sPointerKey(uintptr a) : address(a) {}
	operator uintptr() const { return address; }
}; // name ours: a class of its own, the lookups make a temporary
namespace _STL {
template<> struct hash<sPointerKey> {
	uint32 operator()(uintptr x) const { return x; }
	uint32 operator()(void *p) const { return (uintptr)p; }
};
}
extern _STL::hash_set<sPointerKey>
	gRegisteredPointers; // 0x40A1D0, names ours: pointers into the heap that have to follow when a block is moved
extern int32 gNumRegisteredPointers[]; // 0x38E2B0
RslTexList *RslTexListForAllTextures(
	const RslTexList *texList, RslTexture *(*callback)(RslTexture *, void *), void *data);
void DelayThread(int32 usec); // 0x37E2B0
void gpuReleaseReferences(); // 0x31EBA0, name ours: gives up the references of the finished display lists to models and
							 // texture lists
uint32 EnsureSpaceForBigFile(
	uint32 size); // 0x331E10, name ours: defragments everything for a file of more than 700,000 bytes; returns size

void AnimBlockRemoved(int32 block); // 0x18A0F8, name ours: empty

template<class T> inline void
Fill(T *first, T *last, const T &value)
{
	for (; first != last; ++first)
		*first = value;
} // std::fill
RslElement *SetElementModelId(RslElement *element, void *data); // 0x18DED0, name ours

extern uint8 gbPrintRequests; // 0x3CF0FC, name ours

CStreamingData *CStreaming::mspInst = nil;
int32 CStreaming::desiredNumVehiclesLoaded = 12;

const char *IGnames[] /* 0x38E210 */ = { "plr", "plr2", "plr3", "plr4", "plr5", "plr6", "plr7", "plr8", "plr9", "plr10",
	"plr11", "plr12", "plr13", "plr14", "plr15", "plr16", "" };
const char *CSnames[] /* 0x38E258 */ = { "csplr", "csplr2", "csplr3", "csplr4", "csplr5", "csplr6", "csplr7", "csplr8",
	"csplr9", "csplr10", "csplr11", "csplr12", "csplr13", "csplr14", "csplr15", "csplr16", "" };

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
inline int32
GetStreamId(CStreamingInfo *si)
{
	return si - CStreaming::mspInst->ms_aInfoForModel;
} // name ours
inline bool
IsTexListId(int32 id)
{
	return id >= STREAM_OFFSET_TXD && id < STREAM_OFFSET_COL;
} // name ours
inline bool
IsAreaVisible(int32 area, int32 entityArea)
{
	if (entityArea == area || entityArea == AREA_EVERYWHERE)
		return true;
	return false;
} // name ours
//! MAYBE: a helper of ours, whether the original had one is not known
inline bool
TexListNotLoaded(int32 slot)
{
	return !CStreaming::HasTexListLoaded(slot) &&
		CStreaming::mspInst->ms_aInfoForModel[STREAM_OFFSET_TXD + slot].m_loadState != STREAMSTATE_READING;
}
inline bool
AnimNotLoaded(int32 block)
{
	return block != -1 && !CStreaming::HasModelLoaded(STREAM_OFFSET_ANIM + block) &&
		CStreaming::mspInst->ms_aInfoForModel[STREAM_OFFSET_ANIM + block].m_loadState != STREAMSTATE_READING;
}
inline void
ReRequestModel(int32 id)
{
	CStreaming::RequestModel(id, CStreaming::mspInst->ms_aInfoForModel[id].m_flags);
}

void
CStreamingInfo::AddToList(CStreamingInfo *link)
{
	m_next = link->m_next;
	m_prev = link;
	link->m_next = this;
	m_next->m_prev = this;
}

void
CStreamingInfo::RemoveFromList()
{
	m_next->m_prev = m_prev;
	m_prev->m_next = m_next;
	m_next = nil;
	m_prev = nil;
}

uint32
CStreamingInfo::GetCdSize()
{
	return m_size;
}

bool
CStreamingInfo::GetCdPosnAndSize(uint32 &posn, uint32 &size)
{
	if (m_size == 0)
		return false;
	posn = m_position;
	size = m_size;
	return true;
}

void
CStreamingInfo::SetCdPosnAndSize(uint32 posn, uint32 size)
{
	m_position = posn;
	m_size = size;
}

void
CStreaming::Init(CStreamingData *data)
{
	int32 i;

	mspInst = data;
	ms_channelError = -1;
	ms_oldSectorX = 0;
	ms_oldSectorY = 0;
	ms_disableStreaming = false;
	ms_channel[0].state = CHANNELSTATE_IDLE;
	ms_channel[1].state = CHANNELSTATE_IDLE;
	for (i = 0; i < NUMCHANNELFILES; i++) {
		ms_channel[0].streamIds[i] = -1;
		ms_channel[1].streamIds[i] = -1;
	}

	if (mspInst) {
		FindCdImage("\\MODELS\\GTA3PS2.IMG;1", &mspInst->ms_imageOffsets[0], &mspInst->ms_imageOffsets[1]);
		sprintf(gString, "MODELS/GTA3%s.IMG", "PS2");
		CdStreamAddImage(gString);
		mspInst->ms_memoryUsed = 0;
	}
	debug("Streaming buffer size is %d sectors\n", mspInst->unk_1E324);
}

void
CStreaming::ReInit()
{
	int32 i;

	FlushRequestList();
	DeleteAllRslObjects();
	for (i = 0; i < STREAM_OFFSET_TXD; i++)
		if (CModelInfo::GetModelInfo(i)) {
			SetMissionDoesntRequireModel(i);
			SetAmbientMissionDoesntRequireModel(i);
		}
	RemoveAllUnusedModels();
	ms_disableStreaming = false;
}

void
CStreaming::DeleteFarAwayRslObjects(const CVector &pos)
{
	int32 posx, posy;
	int32 x, y;
	int32 r, i;

	posx = GetSectorIndexX(pos.x);
	posy = GetSectorIndexY(pos.y);

	// Move the old sector to the new one and delete the objects in its wake for every step
	while (posx != ms_oldSectorX) {
		if (posx < ms_oldSectorX) {
			for (r = 2; r <= 10; r++) {
				x = ms_oldSectorX + r;
				if (x < 0)
					continue;
				if (x >= NUMSECTORS_X)
					break;
				for (i = -r; i <= r; i++) {
					y = ms_oldSectorY + i;
					if (y < 0)
						continue;
					if (y >= NUMSECTORS_Y)
						break;
					DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS]);
					DeleteRslObjectsInOverlapSectorList(
						CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], ms_oldSectorX, ms_oldSectorY);
					DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS]);
					DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES]);
				}
			}
			ms_oldSectorX--;
		} else {
			for (r = 2; r <= 10; r++) {
				x = ms_oldSectorX - r;
				if (x < 0)
					break;
				if (x >= NUMSECTORS_X)
					continue;
				for (i = -r; i <= r; i++) {
					y = ms_oldSectorY + i;
					if (y < 0)
						continue;
					if (y >= NUMSECTORS_Y)
						break;
					DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS]);
					DeleteRslObjectsInOverlapSectorList(
						CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], ms_oldSectorX, ms_oldSectorY);
					DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS]);
					DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES]);
				}
			}
			ms_oldSectorX++;
		}
	}
	while (posy != ms_oldSectorY) {
		if (posy < ms_oldSectorY) {
			for (r = 2; r <= 10; r++) {
				y = ms_oldSectorY + r;
				if (y < 0)
					continue;
				if (y >= NUMSECTORS_Y)
					break;
				for (i = -r; i <= r; i++) {
					x = ms_oldSectorX + i;
					if (x < 0)
						continue;
					if (x >= NUMSECTORS_X)
						break;
					DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS]);
					DeleteRslObjectsInOverlapSectorList(
						CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], ms_oldSectorX, ms_oldSectorY);
					DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS]);
					DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES]);
				}
			}
			ms_oldSectorY--;
		} else {
			for (r = 2; r <= 10; r++) {
				y = ms_oldSectorY - r;
				if (y < 0)
					break;
				if (y >= NUMSECTORS_Y)
					continue;
				for (i = -r; i <= r; i++) {
					x = ms_oldSectorX + i;
					if (x < 0)
						continue;
					if (x >= NUMSECTORS_X)
						break;
					DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS]);
					DeleteRslObjectsInOverlapSectorList(
						CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], ms_oldSectorX, ms_oldSectorY);
					DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS]);
					DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES]);
				}
			}
			ms_oldSectorY++;
		}
	}
}

void
CStreaming::DeleteAllRslObjects()
{
	int32 x, y;
	CVector pos = TheCamera.GetPosition(); // not used

	for (x = 0; x < NUMSECTORS_X; x++)
		for (y = 0; y < NUMSECTORS_Y; y++) {
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS_OVERLAP]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
		}
}

void
CStreaming::DeleteRslObjectsAfterDeath(const CVector &pos)
{
	int32 ix, iy;
	int32 x, y;
	CVector camPos = TheCamera.GetPosition(); // not used

	ix = GetSectorIndexX(pos.x);
	iy = GetSectorIndexY(pos.y);

	for (x = 0; x < NUMSECTORS_X; x++)
		for (y = 0; y < NUMSECTORS_Y; y++) {
			if (Abs((float)(ix - x)) <= 3.0f)
				continue;
			if (Abs((float)(iy - y)) <= 3.0f)
				continue;
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_BUILDINGS_OVERLAP]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_OBJECTS_OVERLAP]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES]);
			DeleteRslObjectsInSectorList(CWorld::GetSector(x, y)->m_lists[ENTITYLIST_DUMMIES_OVERLAP]);
		}
}

void
CStreaming::DeleteRslObjectsInSectorList(CPtrList &list)
{
	CPtrNode *node = list.first;

	while (node) {
		CEntity *e = (CEntity *)node->item;
		node = node->next;
		if (e->bStreamingDontDelete == false && e->bImBeingRendered == false)
			e->DeleteRslObject();
	}
}

void
CStreaming::DeleteRslObjectsInOverlapSectorList(CPtrList &list, int32 x, int32 y)
{
	CPtrNode *node = list.first;

	while (node) {
		CEntity *e = (CEntity *)node->item;
		node = node->next;
		if (e->m_rslObject && e->bStreamingDontDelete == false && e->bImBeingRendered == false) {
			if (abs(GetSectorIndexX(e->GetPosition().x) - x) >= 2.0f) {
				e->DeleteRslObject();
				return; // sic
			}
			if (abs(GetSectorIndexY(e->GetPosition().y) - y) >= 2.0f)
				e->DeleteRslObject();
		}
	}
}

void
CStreaming::UpdateMemoryUsed()
{
}

void
CStreaming::Update()
{
	static int32 framesUntilLoad = 0; // name ours
	CStreamingInfo *si, *prev;

	UpdateMemoryUsed();

	if (ms_channelError != -1) {
		RetryLoadFile(ms_channelError);
		return;
	}

	if (CTimer::m_UserPause || CTimer::m_CodePause)
		return;

	WorldStream.Update();
	LoadBigBuildingsWhenNeeded();
	DeleteFarAwayRslObjects(TheCamera.GetPosition());

	if (!WorldStream.IsStreamingComplete())
		framesUntilLoad = 3;
	else if (framesUntilLoad)
		framesUntilLoad--;

	if (!ms_disableStreaming && !CCutsceneMgr::IsCutsceneProcessing() && ms_numModelsRequested < 5 &&
		!CRenderer::m_loadingPriority && framesUntilLoad == 0 && CGame::currArea == AREA_MAIN_MAP) {
		StreamVehiclesAndPeds();
		StreamZoneModels(FindPlayerCoors());
	}

	LoadRequestedModels();

	if (!CCutsceneMgr::IsCutsceneProcessing()) {
		if (CWorld::Players[0].m_pRemoteVehicle) {
			CColStore::AddCollisionNeededAtPosn(FindPlayerCoors());
			CColStore::LoadCollision(CWorld::Players[0].m_pRemoteVehicle->GetPosition());
			CColStore::EnsureCollisionIsInMemory(CWorld::Players[0].m_pRemoteVehicle->GetPosition());
		} else {
			CColStore::LoadCollision(FindPlayerCoors());
			CColStore::EnsureCollisionIsInMemory(FindPlayerCoors());
		}
	}

	for (si = mspInst->ms_endRequestedList.m_prev; si != &mspInst->ms_startRequestedList; si = prev) {
		int32 streamId = GetStreamId(si);
		prev = si->m_prev;
		if ((si->m_flags & (STREAMFLAGS_KEEP_IN_MEMORY | STREAMFLAGS_PRIORITY)) == 0)
			RemoveModel(streamId);
	}
}

void
CStreaming::RetryLoadFile(int32 ch)
{
	int32 status;

	CPad::StopPadsShaking();

	switch (ms_channel[ch].state) {
	case CHANNELSTATE_ERROR:
		ms_channel[ch].numTries++;
		status = CdStreamGetStatus(ch);
		if (status == STREAM_READING) {
			status = CdStreamGetStatus(ch);
			if (status == STREAM_READING)
				break;
		} else if (status == STREAM_WAITING)
			break;
	case CHANNELSTATE_IDLE:
		CdStreamRead(ch, ms_channel[ch].buffers[0], ms_channel[ch].position, ms_channel[ch].size);
		ms_channel[ch].state = CHANNELSTATE_READING;
		ms_channel[ch].field24 = -600;
		break;
	case CHANNELSTATE_READING:
		if (ProcessLoadingChannel(ch))
			ms_channelError = -1;
		break;
	}
}

void
CStreaming::InstanceLoadedModels(const CVector &pos)
{
	int32 minX = Max(GetSectorIndexX(pos.x - 80.0f), 0);
	int32 minY = Max(GetSectorIndexY(pos.y - 80.0f), 0);
	int32 maxX = Min(GetSectorIndexX(pos.x + 80.0f), NUMSECTORS_X - 1);
	int32 maxY = Min(GetSectorIndexY(pos.y + 80.0f), NUMSECTORS_Y - 1);

	int32 x, y;
	for (y = minY; y <= maxY; y++) {
		for (x = minX; x <= maxX; x++) {
			CSector *sector = CWorld::GetSector(x, y);
			InstanceLoadedModelsInSectorList(sector->m_lists[ENTITYLIST_OBJECTS]);
			InstanceLoadedModelsInSectorList(sector->m_lists[ENTITYLIST_DUMMIES]);
		}
	}
}

void
CStreaming::InstanceLoadedModelsInSectorList(CPtrList &list)
{
	CPtrNode *node = list.first;

	while (node) {
		CEntity *e = (CEntity *)node->item;
		node = node->next;
		if (e->m_rslObject == nil && !(WorldStream.m_level && WorldStream.HasInstanceOfModel(e->GetModelIndex(), 0)))
			e->CreateRslObject();
	}
}

void
CStreaming::RequestModel(int32 id, int32 flags)
{
	if (gbPrintRequests)
		debugstub("REQUEST_MODEL %i %i - current status = %i", id, flags, mspInst->ms_aInfoForModel[id].m_loadState);

	if (id < STREAM_OFFSET_TXD && WorldStream.m_level && WorldStream.HasInstanceOfModel(id, 0))
		return;

	if (mspInst->ms_aInfoForModel[id].m_loadState == STREAMSTATE_INQUEUE) {
		// updgrade to priority
		if (flags & STREAMFLAGS_PRIORITY && !mspInst->ms_aInfoForModel[id].IsPriority()) {
			ms_numPriorityRequests++;
			mspInst->ms_aInfoForModel[id].m_flags |= STREAMFLAGS_PRIORITY;
		}
	} else if (mspInst->ms_aInfoForModel[id].m_loadState != STREAMSTATE_NOTLOADED) {
		flags &= ~STREAMFLAGS_PRIORITY;
	}
	mspInst->ms_aInfoForModel[id].m_flags |= flags;

	if (mspInst->ms_aInfoForModel[id].m_loadState == STREAMSTATE_LOADED) {
		if (mspInst->ms_aInfoForModel[id].m_flags & STREAMFLAGS_NOFADE && id < STREAM_OFFSET_TXD) {
			CSimpleModelInfo *mi = (CSimpleModelInfo *)CModelInfo::GetModelInfo(id);
			if (mi->GetModelType() == MITYPE_SIMPLE || mi->GetModelType() == MITYPE_TIME ||
				mi->GetModelType() == MITYPE_WEAPON)
				mi->m_alpha = 255;
		}
		// reinsert into list
		if (mspInst->ms_aInfoForModel[id].m_next) {
			mspInst->ms_aInfoForModel[id].RemoveFromList();
			if (CanRemoveModel(id))
				mspInst->ms_aInfoForModel[id].AddToList(&mspInst->ms_startLoadedList);
		}
		return;
	}
	if (mspInst->ms_aInfoForModel[id].m_loadState == STREAMSTATE_INQUEUE ||
		mspInst->ms_aInfoForModel[id].m_loadState == STREAMSTATE_READING)
		return;

	if (mspInst->ms_aInfoForModel[id].m_loadState == STREAMSTATE_NOTLOADED) {
		if (id < STREAM_OFFSET_TXD) {
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(id);
			RequestTexList(mi->GetTexListSlot(), flags);
			int32 anim = mi->GetAnimFileIndex();
			if (anim != -1)
				RequestAnim(anim, STREAMFLAGS_DEPENDENCY);
		}
		mspInst->ms_aInfoForModel[id].AddToList(&mspInst->ms_startRequestedList);
		ms_numModelsRequested++;
		if (flags & STREAMFLAGS_PRIORITY)
			ms_numPriorityRequests++;
	}

	mspInst->ms_aInfoForModel[id].m_loadState = STREAMSTATE_INQUEUE;
	mspInst->ms_aInfoForModel[id].m_flags = flags;
}

void
CStreaming::RequestBigBuildings(int32 level, const CVector &pos)
{
}

static const char *islandScreens[] = {
	"", "IND_ZON", "COM_ZON" // name ours; the third island is missing, its name is not used
#ifdef LCS_PC
	,
	"SUB_ZON", ""
#endif
};

void
LoadIslandScreen(int32 level) // name ours
{
	LoadingIslandScreen(islandScreens[level]);
	LoadingIslandScreen(islandScreens[level]);
}

void
CStreaming::LoadBigBuildingsWhenNeeded()
{
	if (CCutsceneMgr::IsCutsceneProcessing())
		return;
	eLevelName level = gpTheZones->m_CurrLevel;
	if (level == LEVEL_GENERIC || level == CGame::currLevel)
		return;

	debug("gone into level = %d\n", level);
	CTimer::Suspend();
	CGame::currLevel = level;
	DMAudio.ChangeMusicMode(2);
	DMAudio.SetEffectsFadeVol(0);
	CPad::StopPadsShaking();
	LoadIslandScreen(CGame::currLevel);
	CMattRenderer::Instance()->Reset();
	DMAudio.Service();
	RemoveUnusedBigBuildings(CGame::currLevel);
	RemoveUnusedBuildings(CGame::currLevel);
	RemoveUnusedModelsInLoadedList();
	if (CGame::currLevel != LEVEL_GENERIC)
		LoadSplash(GetLevelSplashScreen(CGame::currLevel));
	WorldStream.LoadLevel(CGame::currLevel);
	RequestBigBuildings(CGame::currLevel, TheCamera.GetPosition());
	LoadAllRequestedModels(false);
	CTimer::Resume();
	DMAudio.ChangeMusicMode(1);
	DMAudio.SetEffectsFadeVol(127);
}

void
CStreaming::RemoveUnusedBuildings(int32 level)
{
	for (int32 i = LEVEL_INDUSTRIAL; i < 5; i++)
		if (level != i)
			RemoveBuildings(i);
}

void
CStreaming::RemoveBuildings(int32 level)
{
	int32 i;
	CEntity *e;

	CPool<CBuilding> *buildingPool = CPools::GetBuildingPool();
	i = buildingPool->GetSize();
	while (i--) {
		e = buildingPool->GetSlot(i);
		if (e && e->m_level == level) {
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(e->GetModelIndex());
			if (e->bImBeingRendered == false) {
				e->DeleteRslObject();
				if (mi->GetNumRefs() == 0)
					RemoveModel(e->GetModelIndex());
			}
		}
	}

	CPool<CTreadable> *treadablePool = CPools::GetTreadablePool();
	i = treadablePool->GetSize();
	while (i--) {
		e = treadablePool->GetSlot(i);
		if (e && e->m_level == level) {
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(e->GetModelIndex());
			if (e->bImBeingRendered == false) {
				e->DeleteRslObject();
				if (mi->GetNumRefs() == 0)
					RemoveModel(e->GetModelIndex());
			}
		}
	}

	CObjectPool *objectPool = CPools::GetObjectPool();
	i = objectPool->GetSize();
	while (i--) {
		e = objectPool->GetSlot(i);
		if (e && e->m_level == level) {
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(e->GetModelIndex());
			if (e->bImBeingRendered == false && ((CObject *)e)->ObjectCreatedBy == GAME_OBJECT) {
				e->DeleteRslObject();
				if (mi->GetNumRefs() == 0)
					RemoveModel(e->GetModelIndex());
			}
		}
	}

	CPool<CDummy> *dummyPool = CPools::GetDummyPool();
	i = dummyPool->GetSize();
	while (i--) {
		e = dummyPool->GetSlot(i);
		if (e && e->m_level == level) {
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(e->GetModelIndex());
			if (e->bImBeingRendered == false) {
				e->DeleteRslObject();
				if (mi->GetNumRefs() == 0)
					RemoveModel(e->GetModelIndex());
			}
		}
	}
}

void
CStreaming::RemoveBuildingsNotInArea(int32 area)
{
	int32 i;
	CEntity *e;

	CPool<CBuilding> *buildingPool = CPools::GetBuildingPool();
	i = buildingPool->GetSize();
	while (i--) {
		e = buildingPool->GetSlot(i);
		if (e && e->m_rslObject && !IsAreaVisible(area, e->m_area) &&
			(e->bIsBIGBuilding == false || e->bStreamBIGBuilding == true)) {
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(e->GetModelIndex()); // not used
			if (e->bIsBIGBuilding == true)
				RequestModel(e->GetModelIndex(), 0);
			if (e->bImBeingRendered == false)
				e->DeleteRslObject();
		}
	}

	CPool<CTreadable> *treadablePool = CPools::GetTreadablePool();
	i = treadablePool->GetSize();
	while (i--) {
		e = treadablePool->GetSlot(i);
		if (e && e->m_rslObject && !IsAreaVisible(area, e->m_area) &&
			(e->bIsBIGBuilding == false || e->bStreamBIGBuilding == true)) {
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(e->GetModelIndex()); // not used
			if (e->bIsBIGBuilding == true)
				RequestModel(e->GetModelIndex(), 0);
			if (e->bImBeingRendered == false)
				e->DeleteRslObject();
		}
	}

	CObjectPool *objectPool = CPools::GetObjectPool();
	i = objectPool->GetSize();
	while (i--) {
		CObject *e = objectPool->GetSlot(i);
		if (e && e->m_rslObject && !IsAreaVisible(area, e->m_area) && e->bImBeingRendered == false &&
			e->ObjectCreatedBy == GAME_OBJECT)
			e->DeleteRslObject();
	}

	CPool<CDummy> *dummyPool = CPools::GetDummyPool();
	i = dummyPool->GetSize();
	while (i--) {
		e = dummyPool->GetSlot(i);
		if (e && e->m_rslObject && !IsAreaVisible(area, e->m_area) && e->bImBeingRendered == false)
			e->DeleteRslObject();
	}
}

void
CStreaming::RemoveUnusedBigBuildings(int32 level)
{
	for (int32 i = LEVEL_INDUSTRIAL; i < 5; i++)
		if (level != i)
			RemoveBigBuildings(i);
	RemoveIslandsNotUsed(level);
}

void
CStreaming::RemoveBigBuildings(int32 level)
{
	int32 i;
	CEntity *e;
	CBaseModelInfo *mi;

	CPool<CBuilding> *buildingPool = CPools::GetBuildingPool();
	i = buildingPool->GetSize();
	while (i--) {
		e = buildingPool->GetSlot(i);
		if (e && e->bIsBIGBuilding == true && e->m_level == level) {
			mi = CModelInfo::GetModelInfo(e->GetModelIndex());
			if (e->bImBeingRendered == false) {
				e->DeleteRslObject();
				if (mi->GetNumRefs() == 0)
					RemoveModel(e->GetModelIndex());
			}
		}
	}
}

void
DeleteIsland(CEntity *island)
{
	if (island == nil)
		return;
	if (island->bImBeingRendered == false) {
		island->DeleteRslObject();
		CStreaming::RemoveModel(island->GetModelIndex());
	} else
		debug("Didn't delete island because it was being rendered\n");
}

void
CStreaming::RemoveIslandsNotUsed(int32 level)
{
	int32 i;

	if (mspInst->pIslandLODindustEntity == nil) {
		CPool<CBuilding> *buildingPool = CPools::GetBuildingPool();
		i = buildingPool->GetSize();
		while (i--) {
			CBuilding *building = buildingPool->GetSlot(i);
			if (building == nil)
				continue;
			if (building->GetModelIndex() == mspInst->islandLODindust)
				mspInst->pIslandLODindustEntity = building;
			else if (building->GetModelIndex() == mspInst->islandLODcomInd)
				mspInst->pIslandLODcomIndEntity = building;
			else if (building->GetModelIndex() == mspInst->islandLODcomSub)
				mspInst->pIslandLODcomSubEntity = building;
			else if (building->GetModelIndex() == mspInst->islandLODsubInd)
				mspInst->pIslandLODsubIndEntity = building;
			else if (building->GetModelIndex() == mspInst->islandLODsubCom)
				mspInst->pIslandLODsubComEntity = building;
		}
	}

	if (level == LEVEL_INDUSTRIAL) {
		DeleteIsland(mspInst->pIslandLODindustEntity);
		DeleteIsland(mspInst->pIslandLODcomSubEntity);
		DeleteIsland(mspInst->pIslandLODsubComEntity);
	} else if (level == LEVEL_COMMERCIAL) {
		DeleteIsland(mspInst->pIslandLODcomIndEntity);
		DeleteIsland(mspInst->pIslandLODcomSubEntity);
		DeleteIsland(mspInst->pIslandLODsubIndEntity);
	} else if (level == LEVEL_SUBURBAN) {
		DeleteIsland(mspInst->pIslandLODsubIndEntity);
		DeleteIsland(mspInst->pIslandLODsubComEntity);
		DeleteIsland(mspInst->pIslandLODcomIndEntity);
	} else {
		DeleteIsland(mspInst->pIslandLODindustEntity);
		DeleteIsland(mspInst->pIslandLODcomIndEntity);
		DeleteIsland(mspInst->pIslandLODcomSubEntity);
		DeleteIsland(mspInst->pIslandLODsubIndEntity);
		DeleteIsland(mspInst->pIslandLODsubComEntity);
	}
}

void
CStreaming::RemoveModel(int32 id)
{
	int32 i;

	if (mspInst->ms_aInfoForModel[id].m_loadState == STREAMSTATE_NOTLOADED)
		return;

	if (mspInst->ms_aInfoForModel[id].m_flags & STREAMFLAGS_IN_LEVEL) {
		DebugPrintf("ERROR: trying to delete model residing in resource image!\n");
		DebugPrintf("Cannot Delete\n");
		return;
	}

	if (mspInst->ms_aInfoForModel[id].m_loadState == STREAMSTATE_LOADED) {
		if (id < STREAM_OFFSET_TXD) {
			CModelInfo::GetModelInfo(id)->DeleteRslObject();
			debugstub("UNLOADING MODEL ID %i \n", id);
		} else if (id - STREAM_OFFSET_TXD >= 0 && id - STREAM_OFFSET_TXD < TXDSTORESIZE)
			CTexListStore::RemoveTexList(id - STREAM_OFFSET_TXD, false);
		else if (id - STREAM_OFFSET_COL >= 0 && id - STREAM_OFFSET_COL < NUMCOLFILES)
			CColStore::RemoveCol(id - STREAM_OFFSET_COL);
		else if (id >= STREAM_OFFSET_ANIM) {
			if (AreAnimsUsedByRequestedModels(id - STREAM_OFFSET_ANIM))
				return;
			CAnimManager::RemoveAnimBlock(id - STREAM_OFFSET_ANIM);
		}
		mspInst->ms_memoryUsed -= mspInst->ms_aInfoForModel[id].GetCdSize() * CDSTREAM_SECTOR_SIZE;
	}

	if (mspInst->ms_aInfoForModel[id].m_next) {
		// Remove from list, model is neither loaded nor requested
		if (mspInst->ms_aInfoForModel[id].m_loadState == STREAMSTATE_INQUEUE) {
			ms_numModelsRequested--;
			if (mspInst->ms_aInfoForModel[id].m_flags & STREAMFLAGS_PRIORITY) {
				mspInst->ms_aInfoForModel[id].m_flags &= ~STREAMFLAGS_PRIORITY;
				ms_numPriorityRequests--;
			}
		}
		mspInst->ms_aInfoForModel[id].RemoveFromList();
	} else if (mspInst->ms_aInfoForModel[id].m_loadState == STREAMSTATE_READING) {
		for (i = 0; i < NUMCHANNELFILES; i++) {
			if (ms_channel[0].streamIds[i] == id)
				ms_channel[0].streamIds[i] = -1;
			if (ms_channel[1].streamIds[i] == id)
				ms_channel[1].streamIds[i] = -1;
		}
	}

	mspInst->ms_aInfoForModel[id].m_loadState = STREAMSTATE_NOTLOADED;
}

void
CStreaming::RemoveAllUnusedModels()
{
	int32 i;

	for (i = 0; i < MAXVEHICLESLOADED; i++)
		RemoveLoadedVehicle();

	for (i = NUM_DEFAULT_MODELS; i < STREAM_OFFSET_TXD; i++) {
		if (mspInst->ms_aInfoForModel[i].m_loadState == STREAMSTATE_LOADED &&
			CModelInfo::GetModelInfo(i)->GetNumRefs() == 0) {
			RemoveModel(i);
			mspInst->ms_aInfoForModel[i].m_flags = 0;
		}
	}
}

void
CStreaming::RemoveUnusedModelsInLoadedList()
{
	int32 i;
	CStreamingInfo *si;

	for (i = 0; i < MAXVEHICLESLOADED; i++)
		RemoveLoadedVehicle();

	si = mspInst->ms_endLoadedList.m_prev;
	while (si != &mspInst->ms_startLoadedList) {
		int32 streamId = GetStreamId(si);
		si = si->m_prev;
		if (streamId < STREAM_OFFSET_TXD) {
			if (CModelInfo::GetModelInfo(streamId)->GetNumRefs() == 0) {
				RemoveModel(streamId);
				si = mspInst->ms_endLoadedList.m_prev;
			}
		} else if (streamId - STREAM_OFFSET_TXD >= 0 && streamId - STREAM_OFFSET_TXD < TXDSTORESIZE) {
			if (CTexListStore::GetNumRefs(streamId - STREAM_OFFSET_TXD) == 0 &&
				!IsTexListUsedByRequestedModels(streamId - STREAM_OFFSET_TXD))
				RemoveModel(streamId);
		}
	}
}

bool
CStreaming::RemoveLeastUsedModel(uint32 excludeMask)
{
	CStreamingInfo *si;
	int32 i, streamId;

	si = mspInst->ms_endLoadedList.m_prev;
	while (si != &mspInst->ms_startLoadedList) {
		streamId = GetStreamId(si);
		int32 id = streamId;
		if (si->m_flags & excludeMask) {
			si = si->m_prev;
			continue;
		}
		if (streamId < STREAM_OFFSET_TXD) {
			if (CModelInfo::GetModelInfo(streamId)->GetNumRefs() <= 0) {
				RemoveModel(streamId);
				return true;
			}
		} else if (streamId - STREAM_OFFSET_TXD >= 0 && streamId - STREAM_OFFSET_TXD < TXDSTORESIZE) {
			streamId -= STREAM_OFFSET_TXD;
			if (CTexListStore::GetNumRefs(streamId) <= 0 && !IsTexListUsedByRequestedModels(streamId)) {
				RemoveTexList(streamId);
				return true;
			}
		} else if (streamId >= STREAM_OFFSET_ANIM) {
			streamId -= STREAM_OFFSET_ANIM;
			if (CAnimManager::GetNumRefsToAnimBlock(streamId) <= 0 && !AreAnimsUsedByRequestedModels(streamId)) {
				RemoveModel(id);
				AnimBlockRemoved(streamId);
				return true;
			}
		}
		si = si->m_prev;
	}

	if (mspInst->ms_numVehiclesLoaded > 4 && RemoveLoadedVehicle())
		return true;

	for (i = STREAM_OFFSET_TXD - 1; i > 0; i--) {
		if (!HasModelLoaded(i))
			continue;
		if (mspInst->ms_aInfoForModel[i].m_flags & excludeMask)
			continue;
		if (CModelInfo::GetModelInfo(i)->GetNumRefs() == 0) {
			DebugPrintf("WARNING! REMOVING UNUSED MODEL %i THAT WASN'T IN THE LOADED LIST", i);
			RemoveModel(i);
			return true;
		}
	}
	return false;
}

void
CStreaming::DeleteRslObjectsBehindCamera(int32 size)
{
	int32 ix, iy;
	int32 inc;
	int32 i, j, imin, imax, jmin, jmax;

	_MoveMemory(size, false);
	if (cSmallHeap::msInstance.GetLargestFreeBlock() >= size)
		return;

	ix = GetSectorIndexX(TheCamera.GetPosition().x);
	iy = GetSectorIndexY(TheCamera.GetPosition().y);
	float forwardX = TheCamera.GetForward().x;
	float forwardY = TheCamera.GetForward().y;

	if (Abs(forwardX) > Abs(forwardY)) {
		// looking west/east

		jmin = Max(iy - 10, 0);
		jmax = Min(iy + 10, NUMSECTORS_Y - 1);

		// Delete a block of sectors that we know is behind the camera
		if (forwardX > 0.0f) {
			// looking east
			imin = Max(ix - 10, 0);
			imax = Max(ix - 2, 0);
			inc = 1;
		} else {
			// looking west
			imax = Min(ix + 2, NUMSECTORS_X - 1);
			imin = Min(ix + 10, NUMSECTORS_X - 1);
			inc = -1;
		}
		for (i = imin; i != imax; i += inc)
			for (j = jmin; j <= jmax; j++)
				if (DeleteRslObjectsBehindCameraInSectorList(
						CWorld::GetSector(i, j)->m_lists[ENTITYLIST_BUILDINGS], size) ||
					DeleteRslObjectsBehindCameraInSectorList(
						CWorld::GetSector(i, j)->m_lists[ENTITYLIST_DUMMIES], size) ||
					DeleteRslObjectsBehindCameraInSectorList(
						CWorld::GetSector(i, j)->m_lists[ENTITYLIST_OBJECTS], size))
					return;

		while (RemoveLoadedZoneModel()) {
			_MoveMemory(size, false);
			if (cSmallHeap::msInstance.GetLargestFreeBlock() >= size)
				return;
		}

		// Now a block that intersects with the camera's frustum
		if (forwardX > 0.0f) {
			// looking east
			imin = Max(ix - 2, 0);
			imax = Min(ix + 10, NUMSECTORS_X - 1);
			inc = 1;
		} else {
			// looking west
			imin = Min(ix + 2, NUMSECTORS_X - 1);
			imax = Max(ix - 10, 0);
			inc = -1;
		}
		for (i = imax; i != imin; i -= inc)
			for (j = jmin; j <= jmax; j++)
				if (DeleteRslObjectsNotInFrustumInSectorList(
						CWorld::GetSector(i, j)->m_lists[ENTITYLIST_BUILDINGS], size) ||
					DeleteRslObjectsNotInFrustumInSectorList(
						CWorld::GetSector(i, j)->m_lists[ENTITYLIST_DUMMIES], size) ||
					DeleteRslObjectsNotInFrustumInSectorList(
						CWorld::GetSector(i, j)->m_lists[ENTITYLIST_OBJECTS], size))
					return;

		if (RemoveReferencedTexLists(size))
			return;

		// As last resort, delete objects from the last step more aggressively
		for (i = imax; i != imin; i -= inc)
			for (j = jmin; j <= jmax; j++)
				if (DeleteRslObjectsBehindCameraInSectorList(
						CWorld::GetSector(i, j)->m_lists[ENTITYLIST_BUILDINGS], size) ||
					DeleteRslObjectsBehindCameraInSectorList(
						CWorld::GetSector(i, j)->m_lists[ENTITYLIST_DUMMIES], size) ||
					DeleteRslObjectsBehindCameraInSectorList(
						CWorld::GetSector(i, j)->m_lists[ENTITYLIST_OBJECTS], size))
					return;
	} else {
		// looking north/south

		jmin = Max(ix - 10, 0);
		jmax = Min(ix + 10, NUMSECTORS_X - 1);

		// Delete a block of sectors that we know is behind the camera
		if (forwardY > 0.0f) {
			// looking north
			imin = Max(iy - 10, 0);
			imax = Max(iy - 2, 0);
			inc = 1;
		} else {
			// looking south
			imax = Min(iy + 2, NUMSECTORS_Y - 1);
			imin = Min(iy + 10, NUMSECTORS_Y - 1);
			inc = -1;
		}
		for (i = imin; i != imax; i += inc)
			for (j = jmin; j <= jmax; j++)
				if (DeleteRslObjectsBehindCameraInSectorList(
						CWorld::GetSector(j, i)->m_lists[ENTITYLIST_BUILDINGS], size) ||
					DeleteRslObjectsBehindCameraInSectorList(
						CWorld::GetSector(j, i)->m_lists[ENTITYLIST_DUMMIES], size) ||
					DeleteRslObjectsBehindCameraInSectorList(
						CWorld::GetSector(j, i)->m_lists[ENTITYLIST_OBJECTS], size))
					return;

		while (RemoveLoadedZoneModel()) {
			_MoveMemory(size, false);
			if (cSmallHeap::msInstance.GetLargestFreeBlock() >= size)
				return;
		}

		// Now a block that intersects with the camera's frustum
		if (forwardY > 0.0f) {
			// looking north
			imin = Max(iy - 2, 0);
			imax = Min(iy + 10, NUMSECTORS_Y - 1);
			inc = 1;
		} else {
			// looking south
			imin = Min(iy + 2, NUMSECTORS_Y - 1);
			imax = Max(iy - 10, 0);
			inc = -1;
		}
		for (i = imax; i != imin; i -= inc)
			for (j = jmin; j <= jmax; j++)
				if (DeleteRslObjectsNotInFrustumInSectorList(
						CWorld::GetSector(j, i)->m_lists[ENTITYLIST_BUILDINGS], size) ||
					DeleteRslObjectsNotInFrustumInSectorList(
						CWorld::GetSector(j, i)->m_lists[ENTITYLIST_DUMMIES], size) ||
					DeleteRslObjectsNotInFrustumInSectorList(
						CWorld::GetSector(j, i)->m_lists[ENTITYLIST_OBJECTS], size))
					return;

		if (RemoveReferencedTexLists(size))
			return;

		// As last resort, delete objects from the last step more aggressively
		for (i = imax; i != imin; i -= inc)
			for (j = jmin; j <= jmax; j++)
				if (DeleteRslObjectsBehindCameraInSectorList(
						CWorld::GetSector(j, i)->m_lists[ENTITYLIST_BUILDINGS], size) ||
					DeleteRslObjectsBehindCameraInSectorList(
						CWorld::GetSector(j, i)->m_lists[ENTITYLIST_DUMMIES], size) ||
					DeleteRslObjectsBehindCameraInSectorList(
						CWorld::GetSector(j, i)->m_lists[ENTITYLIST_OBJECTS], size))
					return;
	}

	while (cSmallHeap::msInstance.GetLargestFreeBlock() < size && RemoveLeastUsedModel(STREAMFLAGS_CANT_REMOVE))
		_MoveMemory(size, false);
	_MoveMemory(size, true);

	CRadar::StreamRadarSections(FindPlayerCentreOfWorld_NoSniperShift());
	while (cSmallHeap::msInstance.GetLargestFreeBlock() < size && RemoveLeastUsedModel(STREAMFLAGS_CANT_REMOVE))
		_MoveMemory(size, false);

	if (cSmallHeap::msInstance.GetLargestFreeBlock() < size) {
		int32 models[32];
		int32 counts[32];
		int32 numModels = 0;

		DebugPrintf("PED POOL CULL\n");
		CPedPool *pedPool = CPools::GetPedPool();
		for (int32 i = 0; i < pedPool->GetSize() && numModels < 32; i++) {
			CPed *ped = pedPool->GetSlot(i);
			if (ped && ped->CanBeDeleted()) {
				int32 model = ped->GetModelIndex();
				if (!CanRemoveModel(model))
					continue;
				int32 j;
				for (j = 0; j < numModels; j++)
					if (models[j] == model)
						break;
				if (j == numModels) {
					models[numModels] = model;
					counts[numModels] = 0;
					numModels++;
				}
				if (ped->GetIsOnScreen())
					counts[j] += 5;
				else
					counts[j]++;
			}
		}

		while (cSmallHeap::msInstance.GetLargestFreeBlock() < size) {
			int32 minCount = 10000;
			int32 minModel = -1;
			for (int32 j = 0; j < numModels; j++)
				if (models[j] != -1 && counts[j] < minCount) {
					minCount = counts[j];
					minModel = j;
				}
			if (minModel == -1) {
				DebugPrintf("NO PEDS TO DELETE\n");
				break;
			}

			int32 model = models[minModel];
			SetModelIsDeletable(model);
			SetModelTexListIsDeletable(model);
			for (int32 i = 0; i < pedPool->GetSize(); i++) {
				CPed *ped = pedPool->GetSlot(i);
				if (ped && ped->CanBeDeleted() && ped->GetModelIndex() == model)
					CPopulation::RemovePed(ped);
			}
			models[minModel] = -1;
			DebugPrintf("TRYING TO REMOVE PED MODEL %i\n", model);
			if (RemoveLoadedZoneModel() || RemoveLeastUsedModel(STREAMFLAGS_CANT_REMOVE)) {
				DebugPrintf("SUCCEEDED\n");
				_MoveMemory(size, true);
			} else
				DebugPrintf("FAILED\n");
		}
	}

	bool noVehicles = false;
	while (cSmallHeap::msInstance.GetLargestFreeBlock() < size && !noVehicles) {
		int32 failed[MAXVEHICLESLOADED];

		DebugPrintf("EMERGENCY VEHICLE CULLING ACTIVATED\n");
		CVehiclePool *vehiclePool = CPools::GetVehiclePool();
		Fill(failed, failed + MAXVEHICLESLOADED, 0);
		for (;;) {
			int32 minCount = 10000;
			int32 minModel = -1;
			for (int32 j = 0; j < MAXVEHICLESLOADED; j++) {
				int32 model = mspInst->ms_vehiclesLoaded[j];
				if (model != -1 && !failed[j] && HasModelLoaded(model) && CanRemoveModel(model)) {
					int32 count = CModelInfo::GetModelInfo(model)->GetNumRefs();
					for (int32 i = 0; i < vehiclePool->GetSize(); i++) {
						CVehicle *vehicle = vehiclePool->GetSlot(i);
						if (vehicle && vehicle->GetModelIndex() == model && vehicle->GetIsOnScreen())
							count += 5;
					}
					if (count < minCount) {
						minCount = count;
						minModel = j;
					}
				}
			}
			if (minModel == -1) {
				DebugPrintf("NO VEHICLES TO DELETE\n");
				noVehicles = true;
				break;
			}

			int32 model = mspInst->ms_vehiclesLoaded[minModel];
			for (int32 i = 0; i < vehiclePool->GetSize(); i++) {
				CVehicle *vehicle = vehiclePool->GetSlot(i);
				if (vehicle && vehicle->GetModelIndex() == model && vehicle->CanBeDeleted()) {
					CWorld::Remove(vehicle);
					delete vehicle;
				}
			}
			DebugPrintf("TRYING TO REMOVE VEHICLE MODEL %i\n", model);
			if (RemoveLoadedVehicle()) {
				DebugPrintf("SUCCEEDED\n");
				_MoveMemory(size, true);
				break;
			}
			failed[minModel] = true;
			DebugPrintf("FAILED\n");
		}
	}
}

bool
CStreaming::DeleteRslObjectsBehindCameraInSectorList(CPtrList &list, int32 size)
{
	CPtrNode *node = list.first;

	while (node) {
		CEntity *e = (CEntity *)node->item;
		node = node->next;
		if (e->bStreamingDontDelete == false && e->bImBeingRendered == false && e->m_rslObject) {
			int32 id = e->GetModelIndex();
			if (mspInst->ms_aInfoForModel[id].m_next && FindPlayerPed()->m_pCurSurface != e) {
				e->DeleteRslObject();
				if (CModelInfo::GetModelInfo(id)->GetNumRefs() == 0) {
					RemoveModel(id);
					_MoveMemory(size, false);
					if (cSmallHeap::msInstance.GetLargestFreeBlock() >= size)
						return true;
				}
			}
		}
	}
	return false;
}

bool
CStreaming::DeleteRslObjectsNotInFrustumInSectorList(CPtrList &list, int32 size)
{
	CPtrNode *node = list.first;

	while (node) {
		CEntity *e = (CEntity *)node->item;
		node = node->next;
		if (e->bStreamingDontDelete == false && e->bImBeingRendered == false && e->m_rslObject &&
			(!e->IsVisible() || e->bOffscreen == true)) {
			int32 id = e->GetModelIndex();
			if (mspInst->ms_aInfoForModel[id].m_next) {
				e->DeleteRslObject();
				if (CModelInfo::GetModelInfo(id)->GetNumRefs() == 0) {
					RemoveModel(id);
					_MoveMemory(size, false);
					if (cSmallHeap::msInstance.GetLargestFreeBlock() >= size)
						return true;
				}
			}
		}
	}
	return false;
}

bool
CStreaming::RemoveReferencedTexLists(int32 size)
{
	CStreamingInfo *si, *prev;
	int32 streamId;

	for (si = mspInst->ms_endLoadedList.m_prev; si != &mspInst->ms_startLoadedList; si = prev) {
		streamId = GetStreamId(si);
		prev = si->m_prev;
		if (streamId - STREAM_OFFSET_TXD >= 0 && streamId - STREAM_OFFSET_TXD < TXDSTORESIZE &&
			(si->m_flags & STREAMFLAGS_20) == 0 && CTexListStore::GetNumRefs(streamId - STREAM_OFFSET_TXD) == 0 &&
			!IsTexListUsedByRequestedModels(streamId - STREAM_OFFSET_TXD)) {
			RemoveModel(streamId);
			_MoveMemory(size, false);
			if (cSmallHeap::msInstance.GetLargestFreeBlock() >= size)
				return true;
		}
	}
	return false;
}

bool
CStreaming::IsTexListUsedByRequestedModels(int32 slot)
{
	CStreamingInfo *si;
	int32 i;

	for (si = mspInst->ms_startRequestedList.m_next; si != &mspInst->ms_endRequestedList; si = si->m_next) {
		i = GetStreamId(si);
		if (i < STREAM_OFFSET_TXD && CModelInfo::GetModelInfo(i)->GetTexListSlot() == slot)
			return true;
	}

	for (i = 0; i < NUMCHANNELFILES; i++) {
		int32 streamId = ms_channel[0].streamIds[i];
		if (streamId != -1 && streamId < STREAM_OFFSET_TXD &&
			CModelInfo::GetModelInfo(streamId)->GetTexListSlot() == slot)
			return true;
		streamId = ms_channel[1].streamIds[i];
		if (streamId != -1 && streamId < STREAM_OFFSET_TXD &&
			CModelInfo::GetModelInfo(streamId)->GetTexListSlot() == slot)
			return true;
	}
	return false;
}

bool
CStreaming::AreAnimsUsedByRequestedModels(int32 block)
{
	CStreamingInfo *si;
	CBaseModelInfo *mi;
	int32 i;

	for (si = mspInst->ms_startRequestedList.m_next; si != &mspInst->ms_endRequestedList; si = si->m_next) {
		i = GetStreamId(si);
		if (i < STREAM_OFFSET_TXD) {
			mi = CModelInfo::GetModelInfo(i);
			if (mi->GetAnimFileIndex() == block)
				return true;
		}
	}

	for (i = 0; i < NUMCHANNELFILES; i++) {
		int32 streamId = ms_channel[0].streamIds[i];
		if (streamId != -1 && streamId < STREAM_OFFSET_TXD) {
			mi = CModelInfo::GetModelInfo(streamId);
			if (mi->GetAnimFileIndex() == block)
				return true;
		}
		streamId = ms_channel[1].streamIds[i];
		if (streamId != -1 && streamId < STREAM_OFFSET_TXD) {
			mi = CModelInfo::GetModelInfo(streamId);
			if (mi->GetAnimFileIndex() == block)
				return true;
		}
	}
	return false;
}

RslElement *
SetElementModelId(RslElement *element, void *id) // 0x18DED0, a callback
{
	if (RslElementGetModelId(element) == -1)
		RslElementSetModelId(element, (int16)(intptr)id);
	return element;
}

bool
CStreaming::ConvertModelBufferChunk(uint8 *buf, int32 streamId)
{
	CBaseModelInfo *mi = CModelInfo::GetModelInfo(streamId);
	base::sChunkHeader *header = (base::sChunkHeader *)buf;
	uint32 cdSize = mspInst->ms_aInfoForModel[streamId].GetCdSize() * CDSTREAM_SECTOR_SIZE;

	if (header->ident != CHUNK_MODEL || header->fileSize > cdSize || header->relocTab > cdSize ||
		header->relocTab + header->numRelocs * sizeof(uint32) > cdSize) {
		DebugPrintf(
			"BAD MODEL CHUNK FILE LOADED id = %i size = %i cdsize = %i!!!!!\n", streamId, header->fileSize, cdSize);
		return false;
	}

	base::cRelocatableChunk chunk(header->ident);
	chunk.m_data = chunk.Fixup(buf, false);
	mi->LoadModel(chunk.m_data, buf);

	if (RslObjectGetType(mi->GetRslObject()) == RSL_ELEMENTGROUP)
		RslElementGroupForAllElements(
			(RslElementGroup *)mi->GetRslObject(), SetElementModelId, (void *)(intptr)streamId);
	else if (RslObjectGetType(mi->GetRslObject()) == RSL_ELEMENT)
		SetElementModelId((RslElement *)mi->GetRslObject(), (void *)(intptr)streamId);

	mi->GetRslObject();
	mi->GetNumTexListRefs();
	mi->GetNumTexListRefs();
	mi->AddTexListRef();
	if (mi->GetAnimFileIndex() != -1)
		CAnimManager::AddAnimBlockRef(mi->GetAnimFileIndex());

	// forget the relocations that do not point into the data any more
	sMemoryBlock *block = (sMemoryBlock *)buf - 1;
	uint32 *relocs = (uint32 *)(buf + header->relocTab);
	for (uint32 *reloc = relocs; reloc != relocs + header->numRelocs; reloc++) {
		uint32 *ptr = (uint32 *)(buf + *reloc);
		if (*reloc < sizeof(base::sChunkHeader) || *reloc >= header->dataSize ||
			*ptr < (uint32)(buf + sizeof(base::sChunkHeader)) || *ptr >= (uint32)(buf + header->dataSize))
			*reloc = 0;
	}
	block->flags |= MEMBLOCK_MOVABLE;
	return true;
}

bool
CStreaming::ConvertTextureBufferChunk(uint8 *buf, int32 streamId, bool isStreamId)
{
	base::sChunkHeader *header = (base::sChunkHeader *)buf;

	if (isStreamId) {
		uint32 cdSize = mspInst->ms_aInfoForModel[streamId].GetCdSize() * CDSTREAM_SECTOR_SIZE;
		if (header->fileSize > cdSize || header->relocTab > cdSize ||
			header->relocTab + header->numRelocs * sizeof(uint32) > cdSize) {
			DebugPrintf("BAD TEXTURE CHUNK FILE LOADED id = %i size = %i cdsize = %i!!!!!\n", streamId,
				header->fileSize, cdSize);
			return false;
		}
	}
	if (header->ident != CHUNK_TEXLIST || header->relocTab > header->fileSize) {
		DebugPrintf("BAD TEXTURE CHUNK FILE LOADED!!!!!\n");
		return false;
	}

	base::cRelocatableChunk chunk(header->ident);
	chunk.m_data = chunk.Fixup(buf, false);
	if (isStreamId)
		CTexListStore::LoadTexList(streamId - STREAM_OFFSET_TXD, chunk.m_data, buf);
	else
		CTexListStore::LoadTexList(streamId, chunk.m_data, buf);
	sMemoryBlock *block = (sMemoryBlock *)buf - 1;
	block->flags |= MEMBLOCK_MOVABLE;
	return true;
}

#ifdef LCS_64
// The blocks of the streaming heap move (DefragmentHeap) and the pointers in our objects would not follow. So the
// objects point into a copy, which goes with them; the block stays as long as in the original, because the room in that
// heap decides what is loaded and thrown out
static void *
CopyChunk(base::cRelocatableChunk &chunk, uint8 *buf)
{
	uint32 size = ((base::sChunkHeader *)buf)->fileSize;
	void *copy = cMainMemoryManager::Instance()->Allocate(size);
	memcpy(copy, buf, size);
	chunk.Fixup(copy);
	return copy;
}
#endif

bool
CStreaming::ConvertAnimBufferChunk(uint8 *buf, int32 streamId)
{
	base::sChunkHeader *header = (base::sChunkHeader *)buf;
	uint32 cdSize = mspInst->ms_aInfoForModel[streamId].GetCdSize() * CDSTREAM_SECTOR_SIZE;

	if (header->ident != CHUNK_ANIM || header->fileSize > cdSize || header->relocTab > cdSize ||
		header->relocTab + header->numRelocs * sizeof(uint32) > cdSize) {
		DebugPrintf(
			"BAD ANIM CHUNK FILE LOADED id = %i size = %i cdsize = %i!!!!!\n", streamId, header->fileSize, cdSize);
		return false;
	}

	base::cRelocatableChunk chunk(header->ident);
#ifdef LCS_64
	void *copy = CopyChunk(chunk, buf);
	CAnimManager::LoadAnimBlock(streamId - STREAM_OFFSET_ANIM, (base::sChunkHeader *)copy + 1, buf);
#else
	chunk.m_data = chunk.Fixup(buf, false);
	CAnimManager::LoadAnimBlock(streamId - STREAM_OFFSET_ANIM, chunk.m_data, buf);
#endif
	sMemoryBlock *block = (sMemoryBlock *)buf - 1;
	block->flags |= MEMBLOCK_MOVABLE;
	return true;
}

bool
CStreaming::ConvertCollisionBufferChunk(uint8 *buf, int32 streamId)
{
	base::sChunkHeader *header = (base::sChunkHeader *)buf;
	uint32 cdSize = mspInst->ms_aInfoForModel[streamId].GetCdSize() * CDSTREAM_SECTOR_SIZE;

	if (header->ident != CHUNK_COLLISION || header->fileSize > cdSize || header->relocTab > cdSize ||
		header->relocTab + header->numRelocs * sizeof(uint32) > cdSize) {
		DebugPrintf(
			"BAD COLLISION CHUNK FILE LOADED id = %i size = %i cdsize = %i!!!!!\n", streamId, header->fileSize, cdSize);
		return false;
	}

	base::cRelocatableChunk chunk(header->ident);
#ifdef LCS_64
	void *copy = CopyChunk(chunk, buf);
	CColStore::LoadColCHK(streamId - STREAM_OFFSET_COL, (base::sChunkHeader *)copy + 1, buf);
#else
	chunk.m_data = chunk.Fixup(buf, false);
	CColStore::LoadColCHK(streamId - STREAM_OFFSET_COL, chunk.m_data, buf);
#endif
	sMemoryBlock *block = (sMemoryBlock *)buf - 1;
	block->flags |= MEMBLOCK_MOVABLE;
	return true;
}

bool
CStreaming::ConvertBufferToObject(uint8 *buf, int32 streamId)
{
	CStreamingInfo *si = &mspInst->ms_aInfoForModel[streamId];
	CBaseModelInfo *mi = nil;
	bool success;

	uint32 startTime = CTimer::GetCyclesPerFrame() / CTimer::GetCyclesPerMillisecond(); // not used any more
	struct {
		uint8 *data;
		uint32 size;
	} file;
	uint32 size = si->GetCdSize() * CDSTREAM_SECTOR_SIZE;
	file.data = buf;
	file.size = size;

	if (streamId < STREAM_OFFSET_TXD) {
		CBaseModelInfo *modelInfo = CModelInfo::GetModelInfo(streamId);
		mi = modelInfo;
		int32 animId = mi->GetAnimFileIndex();

		// Texture list and animations have to be there
		if (GetTexList(mi->GetTexListSlot())->texList &&
			(animId == -1 || CAnimManager::GetAnimationBlock(animId)->isLoaded)) {
			CTexListStore::AddRef(modelInfo->GetTexListSlot());
			if (animId != -1)
				CAnimManager::AddAnimBlockRef(animId);
			gMainHeap.PushMemId(MEMID_STREAM_MODELS);
			CTexListStore::SetCurrentTexList(modelInfo->GetTexListSlot());
			if (modelInfo->GetModelType() == MITYPE_SIMPLE || modelInfo->GetModelType() == MITYPE_TIME ||
				modelInfo->GetModelType() == MITYPE_WEAPON)
				success = ConvertModelBufferChunk(buf, streamId);
			else {
				success = ConvertModelBufferChunk(buf, streamId);
				if (success && modelInfo->GetModelType() == MITYPE_VEHICLE)
					success = AddToLoadedVehiclesList(streamId);
			}
			gMainHeap.PopMemId();
			UpdateMemoryUsed();
			CTexListStore::RemoveRefWithoutDelete(modelInfo->GetTexListSlot());
			if (animId != -1)
				CAnimManager::RemoveAnimBlockRefWithoutDelete(animId);
			if (!success) {
				RemoveModel(streamId);
				ReRequestModel(streamId);
				return false;
			}
		} else {
			RemoveModel(streamId);
			ReRequestModel(streamId);
			return false;
		}
	} else if (streamId - STREAM_OFFSET_TXD >= 0 && streamId - STREAM_OFFSET_TXD < TXDSTORESIZE) {
		if ((mspInst->ms_aInfoForModel[streamId].m_flags & STREAMFLAGS_KEEP_IN_MEMORY) == 0 &&
			!IsTexListUsedByRequestedModels(streamId - STREAM_OFFSET_TXD)) {
			RemoveModel(streamId);
			return false;
		}
		gMainHeap.PushMemId(MEMID_STREAM_TEXTURES);
		success = ConvertTextureBufferChunk(buf, streamId, true);
		gMainHeap.PopMemId();
		UpdateMemoryUsed();
		if (!success) {
			debug("Failed to load %s.txd\n", CTexListStore::GetTexListName(streamId - STREAM_OFFSET_TXD));
			RemoveModel(streamId);
			ReRequestModel(streamId);
			return false;
		}
	} else if (streamId - STREAM_OFFSET_COL >= 0 && streamId - STREAM_OFFSET_COL < NUMCOLFILES) {
		gMainHeap.PushMemId(MEMID_STREAM_COLLISION);
		success = ConvertCollisionBufferChunk(buf, streamId);
		gMainHeap.PopMemId();
		if (!success) {
			debug("Failed to load %s.col\n", CColStore::GetColName(streamId - STREAM_OFFSET_COL));
			RemoveModel(streamId);
			ReRequestModel(streamId);
			return false;
		}
	} else if (streamId >= STREAM_OFFSET_ANIM) {
		if ((mspInst->ms_aInfoForModel[streamId].m_flags & STREAMFLAGS_KEEP_IN_MEMORY) == 0 &&
			!AreAnimsUsedByRequestedModels(streamId - STREAM_OFFSET_ANIM)) {
			RemoveModel(streamId);
			return false;
		}
		gMainHeap.PushMemId(MEMID_STREAM_ANIMATION);
		ConvertAnimBufferChunk(buf, streamId);
		CAnimManager::CreateAnimAssocGroups();
		gMainHeap.PopMemId();
	} else
		DebugPrintf("Loading Unknown index %d!!!\n", streamId);

	if (streamId < STREAM_OFFSET_TXD) {
		if (mi->GetModelType() != MITYPE_VEHICLE && mi->GetModelType() != MITYPE_PED) {
			CSimpleModelInfo *simple = (CSimpleModelInfo *)mi;
			if ((mi->GetModelType() == MITYPE_SIMPLE || mi->GetModelType() == MITYPE_TIME ||
					mi->GetModelType() == MITYPE_WEAPON) &&
				(simple->m_flags & 0x10) == 0) {
				if (mspInst->ms_aInfoForModel[streamId].m_flags & STREAMFLAGS_NOFADE)
					simple->m_alpha = 255;
				else
					simple->m_alpha = 0;
			}
			if ((si->m_flags & STREAMFLAGS_CANT_REMOVE) == 0)
				si->AddToList(&mspInst->ms_startLoadedList);
		}
	} else if (streamId - STREAM_OFFSET_TXD >= 0 && streamId - STREAM_OFFSET_TXD < TXDSTORESIZE) {
		if (si->CanRemove())
			si->AddToList(&mspInst->ms_startLoadedList);
	} else if (streamId >= STREAM_OFFSET_ANIM) {
		if (si->CanRemove())
			si->AddToList(&mspInst->ms_startLoadedList);
	}

	// Mark objects as loaded
	si->m_loadState = STREAMSTATE_LOADED;
	mspInst->ms_memoryUsed += mspInst->ms_aInfoForModel[streamId].GetCdSize() * CDSTREAM_SECTOR_SIZE;
	return true;
}

void
CStreaming::MakeSpaceFor(int32 size)
{
	gpuReleaseReferences();
	while (cSmallHeap::msInstance.GetLargestFreeBlock() < (uint32)size) {
		if (!RemoveLeastUsedModel(STREAMFLAGS_20 | STREAMFLAGS_CANT_REMOVE)) {
			DeleteRslObjectsBehindCamera(size);
			break;
		}
		_MoveMemory(size, false);
	}
}

void
CStreaming::ImGonnaUseStreamingMemory()
{
	gMainHeap.PushMemId(MEMID_STREAM);
}

void
CStreaming::IHaveUsedStreamingMemory()
{
	gMainHeap.PopMemId();
	UpdateMemoryUsed();
}

bool
CStreaming::ProcessLoadingChannel(int32 ch)
{
	int32 status;
	int32 i, id;

	status = CdStreamGetStatus(ch);
	if (status == STREAM_NONE) {
		ms_channel[ch].state = CHANNELSTATE_IDLE;
		for (i = 0; i < NUMCHANNELFILES; i++) {
			if (ms_channel[ch].streamIds[i] == -1)
				continue;
			id = ms_channel[ch].streamIds[i];

			mspInst->ms_aInfoForModel[id].GetCdSize();
			if (id < STREAM_OFFSET_TXD && CModelInfo::GetModelInfo(id)->GetModelType() == MITYPE_VEHICLE &&
				mspInst->ms_numVehiclesLoaded >= desiredNumVehiclesLoaded && !RemoveLoadedVehicle() &&
				((mspInst->ms_aInfoForModel[id].m_flags & STREAMFLAGS_CANT_REMOVE) == 0 ||
					GetAvailableVehicleSlot() == -1)) {
				// can't load vehicle
				int32 slot = CModelInfo::GetModelInfo(id)->GetTexListSlot();
				RemoveModel(id);
				if (mspInst->ms_aInfoForModel[id].m_flags & STREAMFLAGS_CANT_REMOVE)
					ReRequestModel(id);
				else if (CTexListStore::GetNumRefs(slot) == 0)
					RemoveTexList(slot);
			} else {
				if (!ConvertBufferToObject(ms_channel[ch].buffers[0], id))
					cSmallHeap::msInstance.Free(ms_channel[ch].buffers[0]);
				ms_channel[ch].buffers[0] = nil;
				ms_channel[ch].streamIds[i] = -1;
			}
		}
		return true;
	}
	if (status != STREAM_READING && status != STREAM_WAITING) {
		ms_channel[ch].state = CHANNELSTATE_ERROR;
		ms_channel[ch].status = status;
		ms_channelError = ch;
	}
	return false;
}

//! GUESS: a state chosen by a parameter, because the original keeps the constant apart
inline uint8
GetRequestState(bool needsReading)
{
	if (needsReading)
		return STREAMSTATE_READING;
	return STREAMSTATE_LOADED;
}

int32
CStreaming::GetNextFileOnCd(int32 lastPosn, bool priority)
{
	CStreamingInfo *si, *next;
	int32 streamId;
	uint32 posn, size;
	int32 streamIdFirst, streamIdNext;
	uint32 posnFirst, posnNext;

	posnNext = 0xFFFFFFFF;
	posnFirst = 0xFFFFFFFF;
	streamIdFirst = -1;
	streamIdNext = -1;

	si = mspInst->ms_startRequestedList.m_next;
	while (si != &mspInst->ms_endRequestedList) {
		streamId = GetStreamId(si);
		next = si->m_next;

		// only priority requests if there are any
		if (priority && ms_numPriorityRequests != 0 && !si->IsPriority()) {
			si = next;
			continue;
		}

		// request texture list if necessary
		if (streamId < STREAM_OFFSET_TXD) {
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(streamId);
			if (mspInst->ms_aInfoForModel[STREAM_OFFSET_TXD + mi->GetTexListSlot()].m_loadState != STREAMSTATE_LOADED &&
				mspInst->ms_aInfoForModel[STREAM_OFFSET_TXD + mi->GetTexListSlot()].m_loadState !=
					STREAMSTATE_READING) {
				si = next;
				RequestTexList(mi->GetTexListSlot(), mspInst->ms_aInfoForModel[streamId].m_flags);
				continue;
			}
			int32 animId = mi->GetAnimFileIndex();
			if (animId != -1 &&
				mspInst->ms_aInfoForModel[STREAM_OFFSET_ANIM + animId].m_loadState != STREAMSTATE_LOADED &&
				mspInst->ms_aInfoForModel[STREAM_OFFSET_ANIM + animId].m_loadState != STREAMSTATE_READING) {
				si = next;
				RequestAnim(animId, mspInst->ms_aInfoForModel[streamId].m_flags);
				continue;
			}
		} else if (streamId >= STREAM_OFFSET_ANIM) {
			if (CCutsceneMgr::IsCutsceneProcessing() ||
				mspInst->ms_aInfoForModel[MI_MALE01].m_loadState != STREAMSTATE_LOADED) {
				si = next;
				continue;
			}
		}

		if (mspInst->ms_aInfoForModel[streamId].GetCdPosnAndSize(posn, size)) {
			if (posn < posnFirst) {
				// find first requested file in image
				posnFirst = posn;
				streamIdFirst = streamId;
			}
			if (posn < posnNext && posn >= lastPosn) {
				// find first requested file after last read position
				posnNext = posn;
				streamIdNext = streamId;
			}
		} else {
			// empty file
			ms_numModelsRequested--;
			if (mspInst->ms_aInfoForModel[streamId].m_flags & STREAMFLAGS_PRIORITY) {
				mspInst->ms_aInfoForModel[streamId].m_flags &= ~STREAMFLAGS_PRIORITY;
				ms_numPriorityRequests--;
			}
			si->RemoveFromList();
			si->m_loadState = GetRequestState(false);
		}
		si = next;
	}

	if (streamIdNext == -1) {
		// wrap around
		streamIdNext = streamIdFirst;
		if (streamIdNext == -1 && ms_numPriorityRequests != 0) {
			// try non-priority files
			ms_numPriorityRequests = 0;
			streamIdNext = GetNextFileOnCd(lastPosn, false);
		}
	}

	return streamIdNext;
}

uint32
CStreaming::GetCdImageOffset(int32 lastPosn)
{
	int32 i, img;
	int32 offset, minOffset;
	uint32 position = lastPosn;

	img = -1;
	minOffset = 0x7FFFFFFF;

	if (mspInst->ms_imageOffsets[ms_lastImageRead] < position &&
		mspInst->ms_imageOffsets[ms_lastImageRead] + mspInst->ms_imageSize >= position)
		return mspInst->ms_imageOffsets[ms_lastImageRead];

	for (i = 0; i < NUMCDIMAGES; i++) {
		if (mspInst->ms_imageOffsets[i] == 0xFFFFFFFF)
			continue;
		if (mspInst->ms_imageOffsets[i] >= position)
			offset = mspInst->ms_imageOffsets[i] - position;
		else
			offset = position - (mspInst->ms_imageOffsets[i] + mspInst->ms_imageSize);
		if (offset < minOffset) {
			minOffset = offset;
			img = i;
		}
	}
	ms_lastImageRead = img;
	return mspInst->ms_imageOffsets[img];
}

void
CStreaming::RequestModelStream(int32 ch)
{
	uint32 posn, size, unused; //! GUESS: unused: inferred from the size of the frame
	int32 streamId;
	int32 totalSize;
	int32 lastPosn;
	uint32 imageOffset;
	bool havePed;
	int32 i;

	lastPosn = CdStreamGetLastPosn();
	totalSize = 0;
	uint8 reading =
		STREAMSTATE_READING; //! GUESS: the value for the two tests below stands in a variable, why is not known
	havePed = false;
	imageOffset = GetCdImageOffset(lastPosn);
	streamId = GetNextFileOnCd(lastPosn - imageOffset, true);

	if (streamId == -1)
		return;

	// remove texture lists and animations that aren't requested anymore
	while ((mspInst->ms_aInfoForModel[streamId].m_flags & STREAMFLAGS_KEEP_IN_MEMORY) == 0 &&
		(streamId - STREAM_OFFSET_TXD >= 0 && streamId - STREAM_OFFSET_TXD < TXDSTORESIZE &&
				!IsTexListUsedByRequestedModels(streamId - STREAM_OFFSET_TXD) ||
			streamId >= STREAM_OFFSET_ANIM && !AreAnimsUsedByRequestedModels(streamId - STREAM_OFFSET_ANIM))) {
		RemoveModel(streamId);
		// so try next file
		mspInst->ms_aInfoForModel[streamId].GetCdPosnAndSize(posn, size);
		streamId = GetNextFileOnCd(posn + size, true);
		if (streamId == -1)
			return;
	}

	if (streamId == -1)
		return;

	mspInst->ms_aInfoForModel[streamId].GetCdPosnAndSize(posn, size);
	DebugPrintf("STREAM MODEL ID %i (%i k)\n", streamId, size * 2);

	for (i = 0; i < NUMCHANNELFILES; i++) {
		// no more files to read
		if (streamId == -1 || mspInst->ms_aInfoForModel[streamId].m_loadState != STREAMSTATE_INQUEUE)
			break;

		mspInst->ms_aInfoForModel[streamId].GetCdPosnAndSize(unused, size);
		if (FileExistsOnMemCard(streamId))
			size = 0;

		// also stop at non-priority files
		if (ms_numPriorityRequests != 0 && (mspInst->ms_aInfoForModel[streamId].m_flags & STREAMFLAGS_PRIORITY) == 0)
			break;

		// Can't load certain combinations of files together
		if (streamId < STREAM_OFFSET_TXD) {
			CBaseModelInfo *mi = CModelInfo::GetModelInfo(streamId);
			if (havePed && mi->GetModelType() == MITYPE_PED)
				break;
			if (mspInst->ms_aInfoForModel[STREAM_OFFSET_TXD + mi->GetTexListSlot()].m_loadState != STREAMSTATE_LOADED &&
				mspInst->ms_aInfoForModel[STREAM_OFFSET_TXD + mi->GetTexListSlot()].m_loadState != reading)
				break;
			int32 animId = mi->GetAnimFileIndex();
			if (animId != -1) {
				animId += STREAM_OFFSET_ANIM;
				if (mspInst->ms_aInfoForModel[animId].m_loadState != STREAMSTATE_LOADED &&
					mspInst->ms_aInfoForModel[animId].m_loadState != reading)
					break;
			}
		} else if (streamId >= STREAM_OFFSET_ANIM) {
			if (CCutsceneMgr::IsCutsceneProcessing() ||
				mspInst->ms_aInfoForModel[MI_MALE01].m_loadState != STREAMSTATE_LOADED)
				break;
		}

		ms_channel[ch].streamIds[i] = streamId;
		cSmallHeap::msInstance.Free(ms_channel[ch].buffers[0]);
		MakeSpaceFor(size * CDSTREAM_SECTOR_SIZE);
		ms_channel[ch].buffers[0] =
			(uint8 *)cSmallHeap::msInstance.Allocate(EnsureSpaceForBigFile(size * CDSTREAM_SECTOR_SIZE));
		totalSize += size;

		if (streamId < STREAM_OFFSET_TXD)
			if (CModelInfo::GetModelInfo(streamId)->GetModelType() == MITYPE_PED)
				havePed = true;

		CStreamingInfo *si = &mspInst->ms_aInfoForModel[streamId];
		si->m_loadState = STREAMSTATE_READING;
		si->RemoveFromList();
		ms_numModelsRequested--;
		if (mspInst->ms_aInfoForModel[streamId].m_flags & STREAMFLAGS_PRIORITY) {
			mspInst->ms_aInfoForModel[streamId].m_flags &= ~STREAMFLAGS_PRIORITY;
			ms_numPriorityRequests--;
		}

		streamId = mspInst->ms_aInfoForModel[streamId].m_nextID;
	}

	// clear remaining slots
	for (; i < NUMCHANNELFILES; i++)
		ms_channel[ch].streamIds[i] = -1;

	if (CdStreamRead(ch, ms_channel[ch].buffers[0], posn + imageOffset, totalSize) == 0)
		debug("FUCKFUCKFUCK\n");
	ms_channel[ch].state = CHANNELSTATE_READING;
	ms_channel[ch].field24 = 0;
	ms_channel[ch].size = totalSize;
	ms_channel[ch].position = posn + imageOffset;
	ms_channel[ch].numTries = 0;
}

void
CStreaming::LoadRequestedModels()
{
	static int32 currentChannel = 0;

	// We can't read with channel 1 while channel 0 is using its buffer
	if (ms_channel[currentChannel].state == CHANNELSTATE_READING)
		ProcessLoadingChannel(currentChannel);

	if (ms_channelError == -1 && ms_channel[currentChannel].state == CHANNELSTATE_IDLE)
		RequestModelStream(currentChannel);
}

bool
CStreaming::LoadAllRequestedModels(bool priority)
{
	static bool bInsideLoadAll = false;
	int32 imageOffset, streamId, status;
	int32 i;
	uint32 posn, size;

	if (bInsideLoadAll)
		return true;

	bInsideLoadAll = true;
	FlushChannels();
	imageOffset = GetCdImageOffset(CdStreamGetLastPosn());

	while (mspInst->ms_endRequestedList.m_prev != &mspInst->ms_startRequestedList) {
		streamId = GetNextFileOnCd(0, priority);
		if (streamId == -1)
			break;

		CStreamingInfo *si = &mspInst->ms_aInfoForModel[streamId];
		si->RemoveFromList();
		ms_channel[0].streamIds[0] = streamId;
		ms_numModelsRequested--;
		if (mspInst->ms_aInfoForModel[streamId].m_flags & STREAMFLAGS_PRIORITY) {
			mspInst->ms_aInfoForModel[streamId].m_flags &= ~STREAMFLAGS_PRIORITY;
			ms_numPriorityRequests--;
		}

		if (mspInst->ms_aInfoForModel[streamId].GetCdPosnAndSize(posn, size)) {
			DebugPrintf("STREAM MODEL ID %i (%i k)\n", streamId, size * 2);
			cSmallHeap::msInstance.Free(ms_channel[0].buffers[0]);
			MakeSpaceFor(size * CDSTREAM_SECTOR_SIZE);
			ms_channel[0].buffers[0] =
				(uint8 *)cSmallHeap::msInstance.Allocate(EnsureSpaceForBigFile(size * CDSTREAM_SECTOR_SIZE));

			do {
				status = CdStreamRead(0, ms_channel[0].buffers[0], posn + imageOffset, size);
				DelayThread(1000);
			} while (status);
			while (CdStreamSync(0))
				DelayThread(1000);
		} else {
			si->m_loadState = STREAMSTATE_LOADED; // empty
			continue;
		}

		si->m_loadState = STREAMSTATE_READING;
		if (!ConvertBufferToObject(ms_channel[0].buffers[0], streamId)) {
			DebugPrintf("FAILED LOADING MODEL %i\n", streamId);
			cSmallHeap::msInstance.Free(ms_channel[0].buffers[0]);
		}
		ms_channel[0].buffers[0] = nil;

		if (streamId < STREAM_OFFSET_TXD) {
			CSimpleModelInfo *mi = (CSimpleModelInfo *)CModelInfo::GetModelInfo(streamId);
			if (mi->GetModelType() == MITYPE_SIMPLE || mi->GetModelType() == MITYPE_TIME ||
				mi->GetModelType() == MITYPE_WEAPON)
				mi->m_alpha = 255;
		}
	}

	for (i = 0; i < NUMCHANNELFILES; i++)
		ms_channel[1].streamIds[i] = -1;
	ms_channel[1].state = CHANNELSTATE_IDLE;
	bInsideLoadAll = false;
	return true;
}

void
CStreaming::FlushChannels()
{
	if (ms_channel[0].state == CHANNELSTATE_READING) {
		CdStreamSync(0);
		ProcessLoadingChannel(0);
	}
	if (ms_channel[1].state == CHANNELSTATE_READING) {
		CdStreamSync(1);
		ProcessLoadingChannel(1);
	}
}

void
CStreaming::FlushRequestList()
{
	CStreamingInfo *si, *next;

	for (si = mspInst->ms_startRequestedList.m_next; si != &mspInst->ms_endRequestedList; si = next) {
		next = si->m_next;
		RemoveModel(GetStreamId(si));
	}
	FlushChannels();
}

void
CStreaming::LoadScene(const CVector &pos)
{
	CStreamingInfo *si, *prev;
	eLevelName level;

	level = gpTheZones->GetLevelFromPosition(&pos);
	DebugPrintf("Start load scene\n");
	CMattRenderer::Instance()->Reset();
	for (si = mspInst->ms_endRequestedList.m_prev; si != &mspInst->ms_startRequestedList; si = prev) {
		int32 streamId = GetStreamId(si);
		prev = si->m_prev;
		if ((si->m_flags & (STREAMFLAGS_KEEP_IN_MEMORY | STREAMFLAGS_PRIORITY)) == 0)
			RemoveModel(streamId);
	}
	FlushRequestList();
	CRenderer::m_loadingPriority = false;
	DeleteAllRslObjects();
	if (level == LEVEL_GENERIC)
		level = CGame::currLevel;
	if (!CCutsceneMgr::IsCutsceneProcessing())
		LoadSceneCollision(pos);
	CGame::currLevel = level;
	RemoveUnusedBigBuildings(level);
	RequestBigBuildings(level, pos);
	RequestBigBuildings(LEVEL_GENERIC, pos);
	RemoveIslandsNotUsed(level);
	LoadAllRequestedModels(false);
	CRadar::StreamRadarSections(pos);
	WorldStream.LoadScene(pos);

	if (CGame::currArea == AREA_MAIN_MAP)
		for (int32 i = 0; i < 5; i++)
			LoadZoneVehicle(pos);
	LoadAllRequestedModels(false);
	InstanceLoadedModels(pos);

	for (int32 i = 0; i < NUMSTREAMINFO; i++)
		mspInst->ms_aInfoForModel[i].m_flags &= ~STREAMFLAGS_20;
	debug("End load scene\n");
}

void
CStreaming::LoadSceneCollision(const CVector &pos)
{
	CColStore::LoadCollision(pos);
	LoadAllRequestedModels(false);
}

void
CStreaming::SetModelIsDeletable(int32 id)
{
	mspInst->ms_aInfoForModel[id].m_flags &= ~STREAMFLAGS_DONT_REMOVE;
	if ((id - STREAM_OFFSET_TXD >= 0 && id - STREAM_OFFSET_TXD < TXDSTORESIZE ||
			CModelInfo::GetModelInfo(id)->GetModelType() != MITYPE_VEHICLE) &&
		(mspInst->ms_aInfoForModel[id].m_flags & (STREAMFLAGS_SCRIPTOWNED | STREAMFLAGS_AMBIENT_SCRIPT_OWNED)) == 0) {
		if (mspInst->ms_aInfoForModel[id].m_loadState == STREAMSTATE_LOADED) {
			if (mspInst->ms_aInfoForModel[id].m_next == nil)
				mspInst->ms_aInfoForModel[id].AddToList(&mspInst->ms_startLoadedList);
		} else
			RemoveModel(id);
	}
}

void
CStreaming::SetModelTexListIsDeletable(int32 id)
{
	SetModelIsDeletable(STREAM_OFFSET_TXD + CModelInfo::GetModelInfo(id)->GetTexListSlot());
}

void
CStreaming::SetMissionDoesntRequireModel(int32 id)
{
	if (mspInst->ms_aInfoForModel[id].m_flags & STREAMFLAGS_SCRIPTOWNED)
		debugstub("SETTING MISSION DOESN'T REQUIRE MODEL %i\n", id);
	mspInst->ms_aInfoForModel[id].m_flags &= ~STREAMFLAGS_SCRIPTOWNED;
	if ((id - STREAM_OFFSET_TXD >= 0 && id - STREAM_OFFSET_TXD < TXDSTORESIZE ||
			CModelInfo::GetModelInfo(id)->GetModelType() != MITYPE_VEHICLE) &&
		(mspInst->ms_aInfoForModel[id].m_flags & (STREAMFLAGS_DONT_REMOVE | STREAMFLAGS_AMBIENT_SCRIPT_OWNED)) == 0) {
		if (mspInst->ms_aInfoForModel[id].m_loadState == STREAMSTATE_LOADED) {
			if (mspInst->ms_aInfoForModel[id].m_next == nil)
				mspInst->ms_aInfoForModel[id].AddToList(&mspInst->ms_startLoadedList);
		} else
			RemoveModel(id);
	}
}

void
CStreaming::SetAmbientMissionDoesntRequireModel(int32 id)
{
	if (mspInst->ms_aInfoForModel[id].m_flags & STREAMFLAGS_AMBIENT_SCRIPT_OWNED)
		debugstub("SETTING AMBIENT MISSION DOESN'T REQUIRE MODEL %i\n", id);
	mspInst->ms_aInfoForModel[id].m_flags &= ~STREAMFLAGS_AMBIENT_SCRIPT_OWNED;
	if ((id - STREAM_OFFSET_TXD >= 0 && id - STREAM_OFFSET_TXD < TXDSTORESIZE ||
			CModelInfo::GetModelInfo(id)->GetModelType() != MITYPE_VEHICLE) &&
		(mspInst->ms_aInfoForModel[id].m_flags & (STREAMFLAGS_DONT_REMOVE | STREAMFLAGS_SCRIPTOWNED)) == 0) {
		if (mspInst->ms_aInfoForModel[id].m_loadState == STREAMSTATE_LOADED) {
			if (mspInst->ms_aInfoForModel[id].m_next == nil)
				mspInst->ms_aInfoForModel[id].AddToList(&mspInst->ms_startLoadedList);
		} else
			RemoveModel(id);
	}
}

void
CStreaming::RequestSpecialModel(int32 modelId, const char *modelName, int32 flags)
{
	CBaseModelInfo *mi = CModelInfo::GetModelInfo(modelId);
	uint32 posn, size;
	int32 i;

	if (CKeyGen::GetUppercaseKey(modelName) == CKeyGen::GetUppercaseKey("cstoni_a")) {
		// cutscene model for the clothes that the player wears
		for (int32 i = 0; CSnames[i][0]; i++) {
			uint32 playerKey = CModelInfo::GetModelInfo(0)->m_nameKey;
			if (playerKey == CKeyGen::GetUppercaseKey(IGnames[i])) {
				modelName = CSnames[i];
				break;
			}
		}
	}
	if (CKeyGen::GetUppercaseKey(modelName) == mi->m_nameKey) {
		// Already have the correct name, just request it
		RequestModel(modelId, flags);
		return;
	}

	if (mi->GetNumRefs() > 0) {
		i = CPools::GetPedPool()->GetSize();
		while (i-- && mi->GetNumRefs() > 0) {
			CPed *ped = CPools::GetPedPool()->GetSlot(i);
			if (ped && ped->GetModelIndex() == modelId && !ped->IsPlayer() && ped->CanBeDeletedEvenInVehicle())
				CTheScripts::RemoveThisPed(ped);
		}
		i = CPools::GetObjectPool()->GetSize();
		while (i-- && mi->GetNumRefs() > 0) {
			CObject *obj = CPools::GetObjectPool()->GetSlot(i);
			if (obj && obj->GetModelIndex() == modelId && obj->CanBeDeleted()) {
				CWorld::Remove(obj);
				CWorld::RemoveReferencesToDeletedObject(obj);
				delete obj;
			}
		}
	}

	uint32 oldKey = mi->m_nameKey;
	mi->SetModelName(modelName);

	// What exactly is going on here?
	CBaseModelInfo *other = CModelInfo::GetModelInfoFromHashKey(oldKey, nil);
	if (other) {
		int32 slot = other->GetTexListSlot();
		if (slot != -1 && GetTexList(slot)->texList) {
			CTexListStore::AddRef(slot);
			RemoveModel(modelId);
			CTexListStore::RemoveRefWithoutDelete(slot);
		} else
			RemoveModel(modelId);
	} else
		RemoveModel(modelId);

	mspInst->ms_pExtraObjectsDir->FindItem(modelName, posn, size);
	mi->ClearTexList();
	if (CTexListStore::FindTexListSlot(modelName) == -1)
		mi->SetTexList("generic");
	else
		mi->SetTexList(modelName);
	mspInst->ms_aInfoForModel[modelId].SetCdPosnAndSize(posn, size);
	mspInst->ms_aInfoForModel[modelId].m_loadState = STREAMSTATE_NOTLOADED;
	RequestModel(modelId, flags);
}

void
CStreaming::LoadInitialPeds()
{
	RequestModel(MI_MALE01, STREAMFLAGS_DONT_REMOVE);
	RequestModel(MI_COP, STREAMFLAGS_DONT_REMOVE);
	RequestModel(MI_TAXI_D, STREAMFLAGS_DONT_REMOVE);
}

void
CStreaming::LoadInitialWeapons()
{
	RequestModel(MI_NIGHTSTICK, STREAMFLAGS_DONT_REMOVE);
	RequestModel(MI_WEAPON_292, STREAMFLAGS_DONT_REMOVE);
	RequestModel(MI_MISSILE, STREAMFLAGS_DONT_REMOVE);
}

void
CStreaming::StreamZoneModels(const CVector &pos)
{
	int32 i, model;
	int32 gangsToLoad, gangCarsToLoad, bit;
	CZoneInfo info;
	static int32 timeBeforeNextLoad = 0;

	gpTheZones->GetZoneInfoForTimeOfDay(&pos, &info);

	if (info.pedGroup != mspInst->ms_currentPedGrp) {
		// unload previous group
		if (mspInst->ms_currentPedGrp != -1)
			for (i = 0; i < NUMMODELSPERPEDGROUP; i++) {
				mspInst->ms_bIsPedFromPedGroupLoaded[i] = false;
				model = CPopulation::ms_pPedGroups[mspInst->ms_currentPedGrp].GetModel(i);
				if (model != -1) {
					SetModelIsDeletable(model);
					SetModelTexListIsDeletable(model);
				}
			}

		mspInst->ms_currentPedGrp = info.pedGroup;

		for (i = 0; i < MAXZONEPEDSLOADED; i++) {
			do
				model = CGeneral::GetRandomNumberInRange(0, NUMMODELSPERPEDGROUP);
			while (mspInst->ms_bIsPedFromPedGroupLoaded[model]);
			mspInst->ms_bIsPedFromPedGroupLoaded[model] = true;
			model = CPopulation::ms_pPedGroups[mspInst->ms_currentPedGrp].GetModel(model);
			if (model != -1)
				RequestModel(model, STREAMFLAGS_DEPENDENCY);
		}
		timeBeforeNextLoad = 300;
		mspInst->ms_numPedsLoaded = MAXZONEPEDSLOADED;
	}

	if (timeBeforeNextLoad >= 0)
		timeBeforeNextLoad--;
	else {
		// Switch a ped
		// Find a ped to unload
		for (i = 0; i < NUMMODELSPERPEDGROUP; i++)
			if (mspInst->ms_bIsPedFromPedGroupLoaded[i]) {
				model = CPopulation::ms_pPedGroups[mspInst->ms_currentPedGrp].GetModel(i);
				if (model != -1 && CModelInfo::GetModelInfo(model)->GetNumRefs() == 0)
					break;
			}
		// And load a new one
		if (i != NUMMODELSPERPEDGROUP || mspInst->ms_numPedsLoaded < MAXZONEPEDSLOADED) {
			int32 newModel;
			do
				newModel = CGeneral::GetRandomNumberInRange(0, NUMMODELSPERPEDGROUP);
			while (mspInst->ms_bIsPedFromPedGroupLoaded[newModel]);
			if (mspInst->ms_numPedsLoaded == MAXZONEPEDSLOADED)
				mspInst->ms_bIsPedFromPedGroupLoaded[i] = false;
			mspInst->ms_bIsPedFromPedGroupLoaded[newModel] = true;
			newModel = CPopulation::ms_pPedGroups[mspInst->ms_currentPedGrp].GetModel(newModel);
			if (newModel != model) {
				RequestModel(newModel, STREAMFLAGS_DEPENDENCY);
				if (mspInst->ms_numPedsLoaded == MAXZONEPEDSLOADED) {
					SetModelIsDeletable(model);
					SetModelTexListIsDeletable(model);
				} else
					mspInst->ms_numPedsLoaded++;
				timeBeforeNextLoad = 300;
			}
		}
	}

	if (!HasModelLoaded(MI_MALE01))
		RequestModel(MI_MALE01, STREAMFLAGS_DONT_REMOVE);
	if (!HasModelLoaded(MI_TAXI_D))
		RequestModel(MI_TAXI_D, STREAMFLAGS_DONT_REMOVE);

	gangsToLoad = info.gangPedThreshold[0] != info.copPedThreshold;
	gangCarsToLoad = 0;
	for (i = 1; i < NUM_GANGS; i++)
		if (info.gangPedThreshold[i] != info.gangPedThreshold[i - 1])
			gangsToLoad |= 1 << i;
	if (info.gangThreshold[0] != info.copThreshold)
		gangCarsToLoad |= 1;
	for (i = 1; i < NUM_GANGS; i++)
		if (info.gangThreshold[i] != info.gangThreshold[i - 1])
			gangCarsToLoad |= 1 << i;

	gangsToLoad |= gangCarsToLoad;
	if (gangsToLoad != mspInst->ms_loadedGangs || gangCarsToLoad != mspInst->ms_loadedGangCars) {
		for (i = 0; i < NUM_GANGS; i++) {
			bit = 1 << i;

			if (gangsToLoad & bit) {
				if ((mspInst->ms_loadedGangs & bit) == 0) {
					RequestModel(CGangs::GetGangPedModel1(i), STREAMFLAGS_DEPENDENCY);
					RequestModel(CGangs::GetGangPedModel2(i), STREAMFLAGS_DEPENDENCY);
					mspInst->ms_loadedGangs |= bit;
				}
			} else if (mspInst->ms_loadedGangs & bit) {
				SetModelIsDeletable(CGangs::GetGangPedModel1(i));
				SetModelIsDeletable(CGangs::GetGangPedModel2(i));
				SetModelTexListIsDeletable(CGangs::GetGangPedModel1(i));
				SetModelTexListIsDeletable(CGangs::GetGangPedModel2(i));
				mspInst->ms_loadedGangs &= ~bit;
			}

			if (CGangs::GetGangVehicleModel(i) != -1) {
				if (gangCarsToLoad & bit) {
					if ((mspInst->ms_loadedGangCars & bit) == 0)
						RequestModel(CGangs::GetGangVehicleModel(i), STREAMFLAGS_DEPENDENCY);
				} else if (mspInst->ms_loadedGangCars & bit) {
					SetModelIsDeletable(CGangs::GetGangVehicleModel(i));
					SetModelTexListIsDeletable(CGangs::GetGangVehicleModel(i));
				}
			}
		}
		mspInst->ms_loadedGangCars = gangCarsToLoad;
	}
}

void
CStreaming::RemoveCurrentZonesModels()
{
	int32 i;

	if (mspInst->ms_currentPedGrp != -1)
		for (i = 0; i < NUMMODELSPERPEDGROUP; i++) {
			mspInst->ms_bIsPedFromPedGroupLoaded[i] = false;
			int32 model = CPopulation::ms_pPedGroups[mspInst->ms_currentPedGrp].GetModel(i);
			if (model != -1) {
				SetModelIsDeletable(model);
				SetModelTexListIsDeletable(model);
			}
		}

	RequestModel(MI_MALE01, STREAMFLAGS_DONT_REMOVE);
	RequestModel(MI_TAXI_D, STREAMFLAGS_DONT_REMOVE);

	for (i = 0; i < NUM_GANGS; i++) {
		if (CGangs::GetGangPedModel1(i) != -1) {
			SetModelIsDeletable(CGangs::GetGangPedModel1(i));
			SetModelTexListIsDeletable(CGangs::GetGangPedModel1(i));
		}
		if (CGangs::GetGangPedModel2(i) != -1) {
			SetModelIsDeletable(CGangs::GetGangPedModel2(i));
			SetModelTexListIsDeletable(CGangs::GetGangPedModel2(i));
		}
		if (CGangs::GetGangVehicleModel(i) != -1) {
			SetModelIsDeletable(CGangs::GetGangVehicleModel(i));
			SetModelTexListIsDeletable(CGangs::GetGangVehicleModel(i));
		}
	}

	mspInst->ms_currentPedGrp = -1;
	mspInst->ms_loadedGangs = 0;
	mspInst->ms_loadedGangCars = 0;
}

bool
CStreaming::RemoveLoadedZoneModel()
{
	int32 i;

	if (mspInst->ms_currentPedGrp == -1)
		return false;

	for (i = 0; i < NUMMODELSPERPEDGROUP; i++) {
		int32 model = CPopulation::ms_pPedGroups[mspInst->ms_currentPedGrp].GetModel(i);
		if (model != -1 && mspInst->ms_bIsPedFromPedGroupLoaded[i] && HasModelLoaded(model) && CanRemoveModel(model) &&
			CModelInfo::GetModelInfo(model)->GetNumRefs() == 0) {
			RemoveModel(model);
			mspInst->ms_bIsPedFromPedGroupLoaded[i] = false;
			mspInst->ms_numPedsLoaded--;
			return true;
		}
	}
	return false;
}

void
CStreaming::RequestSpecialChar(int32 charId, const char *modelName, int32 flags)
{
	RequestSpecialModel(MI_SPECIAL01 + charId, modelName, flags);
}

bool
CStreaming::HasSpecialCharLoaded(int32 id)
{
	return HasModelLoaded(MI_SPECIAL01 + id);
}

void
CStreaming::SetMissionDoesntRequireSpecialChar(int32 id)
{
	SetMissionDoesntRequireModel(MI_SPECIAL01 + id);
}

void
CStreaming::SetAmbientMissionDoesntRequireSpecialChar(int32 id)
{
	SetAmbientMissionDoesntRequireModel(MI_SPECIAL01 + id);
}

void
CStreaming::LoadInitialVehicles()
{
	mspInst->ms_numVehiclesLoaded = 0;
	ms_lastVehicleDeleted = 0;

	RequestModel(MI_POLICE, STREAMFLAGS_DONT_REMOVE);
}

void
CStreaming::LoadZoneVehicle(const CVector &pos)
{
	CZoneInfo zone;

	gpTheZones->GetZoneInfoForTimeOfDay(&pos, &zone);
	int32 model = CCarCtrl::ChooseCarModelToLoad(CCarCtrl::ChooseCarRating(&zone));
	RequestModel(model, STREAMFLAGS_DEPENDENCY);
}

void
CStreaming::StreamVehiclesAndPeds()
{
	int32 i, model;
	static int32 timeBeforeNextLoad = 0;

	if (CRecordDataForGame::RecordingState == RECORDSTATE_1 || CRecordDataForGame::RecordingState == RECORDSTATE_2)
		return;

	if (FindPlayerPed() && FindPlayerPed()->m_Wanted.AreSwatRequired()) {
		RequestModel(MI_ENFORCER, STREAMFLAGS_DONT_REMOVE);
		RequestModel(MI_SWAT, STREAMFLAGS_DONT_REMOVE);
	} else {
		SetModelIsDeletable(MI_ENFORCER);
		if (!HasModelLoaded(MI_ENFORCER))
			SetModelIsDeletable(MI_SWAT);
	}

	if (FindPlayerPed() && FindPlayerPed()->m_Wanted.AreFbiRequired()) {
		RequestModel(MI_FBICAR, STREAMFLAGS_DONT_REMOVE);
		RequestModel(MI_FBI, STREAMFLAGS_DONT_REMOVE);
	} else {
		SetModelIsDeletable(MI_FBICAR);
		if (!HasModelLoaded(MI_FBICAR))
			SetModelIsDeletable(MI_FBI);
	}

	if (FindPlayerPed() && FindPlayerPed()->m_Wanted.AreArmyRequired()) {
		RequestModel(MI_RHINO, STREAMFLAGS_DONT_REMOVE);
		RequestModel(MI_BARRACKS, STREAMFLAGS_DONT_REMOVE);
		RequestModel(MI_ARMY, STREAMFLAGS_DONT_REMOVE);
	} else {
		SetModelIsDeletable(MI_BARRACKS);
		SetModelIsDeletable(MI_RHINO);
		if (!HasModelLoaded(MI_BARRACKS) && !HasModelLoaded(MI_RHINO))
			SetModelIsDeletable(MI_ARMY);
	}

	if (FindPlayerPed() && FindPlayerPed()->m_Wanted.NumOfHelisRequired() > 0)
		RequestModel(MI_CHOPPER, STREAMFLAGS_DONT_REMOVE);
	else
		SetModelIsDeletable(MI_CHOPPER);

	if (timeBeforeNextLoad < 0) {
		if (mspInst->ms_numVehiclesLoaded <= desiredNumVehiclesLoaded) {
			CVector coors = FindPlayerCoors();
			CZoneInfo zone;
			gpTheZones->GetZoneInfoForTimeOfDay(&coors, &zone);
			int32 maxReq = -1;
			int32 mostRequestedRating = -1;
			for (i = 0; i < CCarCtrl::TOTAL_CUSTOM_CLASSES; i++) {
				if (CCarCtrl::NumRequestsOfCarRating[i] > maxReq &&
					(i == 0 && zone.carThreshold[0] != 0 ||
						i > 0 && zone.carThreshold[i] != zone.carThreshold[i - 1])) {
					maxReq = CCarCtrl::NumRequestsOfCarRating[i];
					mostRequestedRating = i;
				}
			}
			model = CCarCtrl::ChooseCarModelToLoad(mostRequestedRating);
			if (mspInst->ms_aInfoForModel[model].m_loadState == STREAMSTATE_NOTLOADED) {
				CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(model);
				int32 level = 1 << (CGame::currLevel - 1);
				if (mi->m_levels & level) {
					RequestModel(model, STREAMFLAGS_DEPENDENCY);
					timeBeforeNextLoad = 350;
				}
			}
			CCarCtrl::NumRequestsOfCarRating[mostRequestedRating] = 0;
		}
	} else
		timeBeforeNextLoad--;
}

bool
CStreaming::AddToLoadedVehiclesList(int32 modelId)
{
	int32 i;
	int32 id = -1;
	int32 n = 0;

	if (mspInst->ms_numVehiclesLoaded < desiredNumVehiclesLoaded) {
		// still room for vehicles
		for (i = 0; i < MAXVEHICLESLOADED; i++) {
			if (mspInst->ms_vehiclesLoaded[ms_lastVehicleDeleted] == -1)
				break;
			ms_lastVehicleDeleted++;
			if (ms_lastVehicleDeleted == MAXVEHICLESLOADED)
				ms_lastVehicleDeleted = 0;
		}
		mspInst->ms_numVehiclesLoaded++;
	} else {
		// find vehicle we can remove
		while (id = mspInst->ms_vehiclesLoaded[ms_lastVehicleDeleted],
			id == -1 || !CanRemoveModel(id) || CModelInfo::GetModelInfo(id)->GetNumRefs() != 0) {
			ms_lastVehicleDeleted++;
			if (ms_lastVehicleDeleted == MAXVEHICLESLOADED)
				ms_lastVehicleDeleted = 0;
			if (++n > MAXVEHICLESLOADED) {
				id = -1;
				break;
			}
		}
		if (id != -1) {
			RemoveModel(id);
			CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(id);
			if (mi->m_vehicleClass != -1)
				CCarCtrl::RemoveFromLoadedVehicleArray(id, mi->m_vehicleClass);
		} else {
			// didn't find anything, try a free slot
			i = GetAvailableVehicleSlot();
			if (i == -1)
				return false; // still no luck
			ms_lastVehicleDeleted = i;
			// this is more than we wanted actually
			mspInst->ms_numVehiclesLoaded++;
		}
	}

	mspInst->ms_vehiclesLoaded[ms_lastVehicleDeleted] = modelId;
	ms_lastVehicleDeleted++;
	if (ms_lastVehicleDeleted == MAXVEHICLESLOADED)
		ms_lastVehicleDeleted = 0;
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(modelId);
	if (mi->m_vehicleClass != -1)
		CCarCtrl::AddToLoadedVehicleArray(modelId, mi->m_vehicleClass, mi->m_frequency);
	return true;
}

int32
CStreaming::GetAvailableVehicleSlot()
{
	int32 i;

	for (i = 0; i < MAXVEHICLESLOADED; i++)
		if (mspInst->ms_vehiclesLoaded[i] == -1)
			return i;
	return -1;
}

bool
CStreaming::RemoveLoadedVehicle()
{
	int32 i, id;

	i = 0;
	do {
		ms_lastVehicleDeleted++;
		if (ms_lastVehicleDeleted == MAXVEHICLESLOADED)
			ms_lastVehicleDeleted = 0;
		id = mspInst->ms_vehiclesLoaded[ms_lastVehicleDeleted];
		if (++i > MAXVEHICLESLOADED)
			return false;
	} while (id == -1 || !CanRemoveModel(id) || CModelInfo::GetModelInfo(id)->GetNumRefs() > 0 || !HasModelLoaded(id));

	RemoveModel(id);
	mspInst->ms_numVehiclesLoaded--;
	mspInst->ms_vehiclesLoaded[ms_lastVehicleDeleted] = -1;
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(id);
	if (mi->m_vehicleClass != -1)
		CCarCtrl::RemoveFromLoadedVehicleArray(id, mi->m_vehicleClass);
	return true;
}

void
InitStreamingLists() // 0x191548: makes the lists of the models empty
{
	CStreaming::mspInst->ms_startLoadedList.m_next = &CStreaming::mspInst->ms_endLoadedList;
	CStreaming::mspInst->ms_startLoadedList.m_prev = nil;
	CStreaming::mspInst->ms_endLoadedList.m_next = nil;
	CStreaming::mspInst->ms_endLoadedList.m_prev = &CStreaming::mspInst->ms_startLoadedList;
	CStreaming::mspInst->ms_startRequestedList.m_next = &CStreaming::mspInst->ms_endRequestedList;
	CStreaming::mspInst->ms_startRequestedList.m_prev = nil;
	CStreaming::mspInst->ms_endRequestedList.m_next = nil;
	CStreaming::mspInst->ms_endRequestedList.m_prev = &CStreaming::mspInst->ms_startRequestedList;
}

RslElement *
CStreaming::RegisterInstance(RslElement *element, void *data)
{
	RegisterPointer(&element->geometry, 2, true);
	return element;
}

void
CStreaming::RegisterInstance(RslElementGroup *group)
{
	RslElementGroupForAllElements(group, RegisterInstance, nil);
}

RslElement *
CStreaming::UnregisterInstance(RslElement *element, void *data)
{
	UnregisterPointer(&element->geometry, 2);
	return element;
}

void
CStreaming::UnregisterInstance(RslElementGroup *group)
{
	RslElementGroupForAllElements(group, UnregisterInstance, nil);
}

void
CStreaming::_MoveMemory(int32 size, bool all)
{
	if (cSmallHeap::msInstance.GetLargestFreeBlock() >= (uint32)size)
		return;
	if (!all && cSmallHeap::msInstance.GetFreeMemory() < 400000)
		return;

	cSmallHeap::msInstance.Defragment(size);
	if (gNumBlocksMoved == 0) {
		if (!all)
			return;
		DebugPrintf("MEMORY FRAGMENTATION CRITICAL! FLUSHING RENDER PIPELINE\n");
		gpuFlush();
		cSmallHeap::msInstance.Defragment(size);
	}
	if (gNumBlocksMoved == 0)
		DebugPrintf("TOTAL MEMORY FRAGMENTATION FUCK UP!!! OOH DEAR!\n");
	else
		FixupAfterDefrag();
}

static RslTexture *
FixupTexture(RslTexture *texture, void *data) // name ours
{
	return texture;
}

void
CStreaming::FixupAfterDefrag()
{
	_STL::vector<intptr> moved;
	int32 numBlocks = gNumBlocksMoved;

	_STL::hash_set<sPointerKey>::iterator it = gRegisteredPointers.begin();
	while (it != gRegisteredPointers.end()) {
		intptr pointer = *it;
		_STL::hash_set<sPointerKey>::iterator next = it;
		++next;

		intptr newPointer = pointer;
		cSmallHeap::msInstance.UpdatePointer(&newPointer);
		if (newPointer != pointer) {
			gRegisteredPointers.erase(it);
			moved.push_back(newPointer);
		}
		cSmallHeap::msInstance.UpdatePointer((void *)newPointer);
		it = next;
	}
	gRegisteredPointers.insert(moved.begin(), moved.end());

	sMovedBlock *block = gMovedBlocks;
	for (; numBlocks--; block++) {
		base::sChunkHeader *header = (base::sChunkHeader *)block->to;
		int32 offset = block->to - block->from;
		bool relocate = true;
		int32 slot = -1;

		switch (header->ident) {
		case CHUNK_MODEL: DebugPrintf("RELOCATING MODEL\n"); break;
		case CHUNK_TEXLIST:
			for (int32 i = 0; i < TXDSTORESIZE; i++)
				if (GetTexList(i) && GetTexList(i)->texList == (RslTexList *)(header + 1)) {
					DebugPrintf("RELOCATING texlist %i %s\n", i, CTexListStore::GetTexListName(i));
					slot = i;
					break;
				}
			break;
		case CHUNK_COLLISION: DebugPrintf("RELOCATING COLLISION\n"); break;
		case CHUNK_ANIM: DebugPrintf("RELOCATING ANIMATION\n"); break;
		default: relocate = false; break;
		}

		if (relocate) {
			uint32 *relocs = (uint32 *)((uint8 *)header + header->relocTab);
			for (uint32 *reloc = relocs; reloc != relocs + header->numRelocs; reloc++)
				if (*reloc)
					*(int32 *)((uint8 *)header + *reloc) += offset;
			if (slot != -1)
				RslTexListForAllTextures(GetTexList(slot)->texList, FixupTexture, nil);
		}
	}
}

void
CStreaming::RegisterPointer(void *pointer, int32 type, bool onlyInSmallHeap)
{
	if (!onlyInSmallHeap || cSmallHeap::msInstance.IsInside(*(void **)pointer))
		if (gRegisteredPointers.insert((intptr)pointer).second)
			gNumRegisteredPointers[type]++;
}

void
CStreaming::UnregisterPointer(void *pointer, int32 type)
{
	_STL::hash_set<sPointerKey>::iterator it = gRegisteredPointers.find(pointer);
	if (it != gRegisteredPointers.end()) {
		gRegisteredPointers.erase(it);
		gNumRegisteredPointers[type]--;
	}
}

#ifndef LCS_LIBRW
RslElement *
CStreaming::RegisterElement(RslElement *element, void *data)
{
	RslMaterialList *materials = &element->geometry->materials;
	int32 i;

	for (i = 0; i < materials->num; i++) {
		if (materials->materials[i]->texture)
			RegisterPointer(&materials->materials[i]->texture, 2, true);
		if (materials->materials[i]->matfx && materials->materials[i]->matfx->texture)
			RegisterPointer(&materials->materials[i]->matfx->texture, 2, true);
	}
	return element;
}

RslElement *
CStreaming::UnregisterElement(RslElement *element, void *data)
{
	RslMaterialList *materials = &element->geometry->materials;
	int32 i;

	for (i = 0; i < materials->num; i++) {
		if (materials->materials[i]->texture)
			UnregisterPointer(&materials->materials[i]->texture, 2);
		if (materials->materials[i]->matfx && materials->materials[i]->matfx->texture)
			UnregisterPointer(&materials->materials[i]->matfx->texture, 2);
	}
	return element;
}
#else // `pc`: materials are not in the heap of the streaming
RslElement *
CStreaming::RegisterElement(RslElement *element, void *data)
{
	return element;
}
RslElement *
CStreaming::UnregisterElement(RslElement *element, void *data)
{
	return element;
}
#endif

void
CStreaming::RegisterElementGroup(RslElementGroup *group)
{
	RslElementGroupForAllElements(group, RegisterElement, nil);
}

void
CStreaming::UnregisterElementGroup(RslElementGroup *group)
{
	RslElementGroupForAllElements(group, UnregisterElement, nil);
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
int32 gNumRegisteredPointers[20]; // 0x38E2B0
int32 CStreaming::ms_disableStreaming; // 0x3D9C5C
int32 CStreaming::ms_channelError; // 0x3D9D04
int32 CStreaming::ms_oldSectorX; // 0x3D9D08
int32 CStreaming::ms_oldSectorY; // 0x3D9D0C
int32 CStreaming::ms_lastImageRead; // 0x3D9D10
int32 CStreaming::ms_numModelsRequested; // 0x3D9D14
int32 CStreaming::ms_numPriorityRequests; // 0x3D9D18
int32 CStreaming::ms_lastVehicleDeleted; // 0x3D9D1C
#ifdef LCS_PC // in the original templates of the STLport headers (0x192220, 0x192AE0)
namespace _STL {
template<> uint32
hashtable<sPointerKey>::_M_next_size(uint32 n) const
{
	static const uint32 primes[] = { 53, 97, 193, 389, 769, 1543, 3079, 6151, 12289, 24593, 49157, 98317, 196613,
		393241, 786433 };
	uint32 i = 0;
	while (i < ARRAY_SIZE(primes) - 1 && primes[i] < n)
		i++;
	return primes[i];
}
template<> hash_set<sPointerKey>::hash_set() { _M_ht.resize(100); }
}
#endif
_STL::hash_set<sPointerKey> gRegisteredPointers; // 0x40A1D0
CStreamingChannel CStreaming::ms_channel[2]; // 0x661920
