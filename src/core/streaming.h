// CStreaming
#pragma once
#include "rsl.h"
#include "ptrlist.h"
enum { NUM_OF_SPECIAL_CHARS = 21 };
class CEntity;
class CVector;
class CDirectory {
public: // as the files on the disc; names of the members after Vice City
	struct DirectoryInfo {
		uint32 offset, size;
		char name[24];
	};
	DirectoryInfo *entries;
	int32 unk_4;
	int32 numEntries; // 0x8 ok
	bool FindItem(const char *name, uint32 &posn, uint32 &size);
}; // return type as in Vice City

enum {
	STREAM_OFFSET_MODEL = 0,
	STREAM_OFFSET_TXD = 4900,
	STREAM_OFFSET_COL = 6100,
	STREAM_OFFSET_ANIM = 6115,
	NUMSTREAMINFO = 6175,
	TXDSTORESIZE = STREAM_OFFSET_COL - STREAM_OFFSET_TXD,
	NUMCOLFILES = STREAM_OFFSET_ANIM - STREAM_OFFSET_COL,
	NUMANIMBLOCKS = NUMSTREAMINFO - STREAM_OFFSET_ANIM
};
enum StreamFlags {
	STREAMFLAGS_DONT_REMOVE = 1,
	STREAMFLAGS_SCRIPTOWNED = 2,
	STREAMFLAGS_DEPENDENCY = 4, // is this right?
	STREAMFLAGS_PRIORITY = 8,
	STREAMFLAGS_NOFADE = 0x10,
	STREAMFLAGS_20 =
		0x20,  // keeps a texture list from being removed by RemoveReferencedTexLists, cleared at the end of LoadScene
	STREAMFLAGS_IN_LEVEL = 0x40, // name ours: model of the level resource, cannot be removed
	STREAMFLAGS_AMBIENT_SCRIPT_OWNED = 0x80,
	STREAMFLAGS_CANT_REMOVE = STREAMFLAGS_DONT_REMOVE | STREAMFLAGS_SCRIPTOWNED | STREAMFLAGS_AMBIENT_SCRIPT_OWNED,
	STREAMFLAGS_KEEP_IN_MEMORY = STREAMFLAGS_CANT_REMOVE | STREAMFLAGS_DEPENDENCY
};
enum StreamLoadState {
	STREAMSTATE_NOTLOADED,
	STREAMSTATE_LOADED,
	STREAMSTATE_INQUEUE,
	STREAMSTATE_READING,
	STREAMSTATE_STARTED
};
enum ChannelState { CHANNELSTATE_IDLE, CHANNELSTATE_READING, CHANNELSTATE_ERROR };
enum {
	NUMCDIMAGES = 1,
	NUMSTREAMCHANNELS = 2,
	NUMCHANNELFILES = 1,
	MAXVEHICLESLOADED = 20,
	NUMMODELSPERPEDGROUP = 16,
	MAXZONEPEDSLOADED = 8
};

class CStreamingInfo {
public: // size 0x14 ok
	CStreamingInfo *m_next; // 0x0 ok
	CStreamingInfo *m_prev; // 0x4 ok
	uint8 m_loadState; // 0x8 ok
	uint8 m_flags;  // 0x9 ok
	int16 m_nextID;  // 0xA ok
	uint32 m_position; // 0xC ok
	uint32 m_size;  // 0x10 ok
	bool GetCdPosnAndSize(uint32 &posn, uint32 &size);
	void SetCdPosnAndSize(uint32 posn, uint32 size);
	void AddToList(CStreamingInfo *link);
	void RemoveFromList();
	uint32 GetCdSize();
	bool CanRemove() { return (m_flags & STREAMFLAGS_DONT_REMOVE) == 0; } // name ours
	uint32 IsPriority() { return m_flags & STREAMFLAGS_PRIORITY; }
};

struct CStreamingChannel { // size 0x20 ok
	int32 streamIds[NUMCHANNELFILES]; // 0x00
	uint8 *buffers[NUMCHANNELFILES]; // 0x04, allocated for each file in LCS
	int32 state;  // 0x08
	int32 field24;  // 0x0C
	int32 position;  // 0x10
	int32 size;  // 0x14
	int32 numTries;  // 0x18
	int32 status;  // 0x1C
};

struct CStreamingData { // part of the game data resource; the statics of Vice City
	int32 ms_memoryUsed;     // 0x0
	CStreamingInfo ms_aInfoForModel[NUMSTREAMINFO];  // 0x4
	uint32 ms_imageOffsets[2];    // 0x1E270
	uint32 ms_imageSize;     // 0x1E278
	int32 unk_1E27C;
	int32 ms_vehiclesLoaded[MAXVEHICLESLOADED];  // 0x1E280
	bool4 ms_bIsPedFromPedGroupLoaded[NUMMODELSPERPEDGROUP]; // 0x1E2D0
	int32 ms_numVehiclesLoaded;    // 0x1E310
	int32 ms_numPedsLoaded;     // 0x1E314
	int32 ms_currentPedGrp;     // 0x1E318
	int16 ms_loadedGangs;     // 0x1E31C
	int16 ms_loadedGangCars;    // 0x1E31E
	int32 unk_1E320;
	int32 unk_1E324;     // printed by Init
	CDirectory *ms_pExtraObjectsDir;   // 0x1E328
	CStreamingInfo ms_startLoadedList, ms_endLoadedList; // 0x1E32C
	CStreamingInfo ms_startRequestedList, ms_endRequestedList; // 0x1E354
	int32 islandLODindust, islandLODcomInd, islandLODcomSub, islandLODsubInd, islandLODsubCom; // 0x1E37C
	CEntity *pIslandLODindustEntity, *pIslandLODcomIndEntity, *pIslandLODcomSubEntity, *pIslandLODsubIndEntity,
		*pIslandLODsubComEntity; // 0x1E390
	int32 GetStreamId(CStreamingInfo *info) { return info - ms_aInfoForModel; }
};

class CStreaming {
public:
	static CStreamingData *mspInst;
	static int32 desiredNumVehiclesLoaded;
	static int32 ms_disableStreaming, ms_channelError, ms_oldSectorX, ms_oldSectorY, ms_lastImageRead,
		ms_numModelsRequested, ms_numPriorityRequests, ms_lastVehicleDeleted;
	static CStreamingChannel ms_channel[];
	static void Init(CStreamingData *data);
	static void ReInit();
	static void DeleteFarAwayRslObjects(const CVector &pos);
	static void DeleteAllRslObjects();
	static void DeleteRslObjectsAfterDeath(const CVector &pos);
	static void DeleteRslObjectsInSectorList(CPtrList &list);
	static void DeleteRslObjectsInOverlapSectorList(CPtrList &list, int32 x, int32 y);
	static void UpdateMemoryUsed();
	static void Update();
	static void RetryLoadFile(int32 ch);
	static void InstanceLoadedModels(const CVector &pos);
	static void InstanceLoadedModelsInSectorList(CPtrList &list);
	static void RequestModel(int32 id, int32 flags);
	static void RequestBigBuildings(int32 level, const CVector &pos);
	static void LoadBigBuildingsWhenNeeded();
	static void RemoveUnusedBuildings(int32 level);
	static void RemoveBuildings(int32 level);
	static void RemoveBuildingsNotInArea(int32 area);
	static void RemoveUnusedBigBuildings(int32 level);
	static void RemoveBigBuildings(int32 level);
	static void RemoveIslandsNotUsed(int32 level);
	static void RemoveModel(int32 id);
	static void _MoveMemory(int32 size, bool all); // 0x1916A8
	static void RemoveAllUnusedModels();
	static void RemoveUnusedModelsInLoadedList();
	static bool RemoveLeastUsedModel(uint32 excludeMask);
	static void DeleteRslObjectsBehindCamera(int32 size);
	static bool DeleteRslObjectsBehindCameraInSectorList(CPtrList &list, int32 size);
	static bool DeleteRslObjectsNotInFrustumInSectorList(CPtrList &list, int32 size);
	static bool RemoveReferencedTexLists(int32 size);
	static bool IsTexListUsedByRequestedModels(int32 slot);
	static bool AreAnimsUsedByRequestedModels(int32 block);
	static bool ConvertModelBufferChunk(uint8 *buf, int32 streamId);
	static bool ConvertTextureBufferChunk(uint8 *buf, int32 streamId, bool isStreamId);
	static bool ConvertAnimBufferChunk(uint8 *buf, int32 streamId);
	static bool ConvertCollisionBufferChunk(uint8 *buf, int32 streamId);
	static bool ConvertBufferToObject(uint8 *buf, int32 streamId);
	static void MakeSpaceFor(int32 size);
	static void ImGonnaUseStreamingMemory();
	static void IHaveUsedStreamingMemory();
	static bool ProcessLoadingChannel(int32 ch);
	static int32 GetNextFileOnCd(int32 lastPosn, bool priority);
	static uint32 GetCdImageOffset(int32 lastPosn);
	static void RequestModelStream(int32 ch);
	static void LoadRequestedModels();
	static bool LoadAllRequestedModels(bool priority);
	static void FlushChannels();
	static void FlushRequestList();
	static void LoadScene(const CVector &pos);
	static void LoadSceneCollision(const CVector &pos);
	static void SetModelIsDeletable(int32 id);
	static void SetModelTexListIsDeletable(int32 id);
	static void SetMissionDoesntRequireModel(int32 id);
	static void SetAmbientMissionDoesntRequireModel(int32 id);
	static void RequestSpecialModel(int32 modelId, const char *modelName, int32 flags);
	static void LoadInitialPeds();
	static void LoadInitialWeapons();
	static void StreamZoneModels(const CVector &pos);
	static void RemoveCurrentZonesModels();
	static bool RemoveLoadedZoneModel();
	static void RequestSpecialChar(int32 charId, const char *modelName, int32 flags);
	static bool HasSpecialCharLoaded(int32 id);
	static void SetMissionDoesntRequireSpecialChar(int32 id);
	static void SetAmbientMissionDoesntRequireSpecialChar(int32 id);
	static void LoadInitialVehicles();
	static void LoadZoneVehicle(const CVector &pos);
	static void StreamVehiclesAndPeds();
	static bool AddToLoadedVehiclesList(int32 modelId);
	static int32 GetAvailableVehicleSlot();
	static bool RemoveLoadedVehicle();
	// names of the two pointer functions are ours: they enter / remove a pointer in the table that is fixed up when a
	// chunk moves
	static void FixupAfterDefrag(); // 0x191780, name ours
	static void RegisterPointer(void *pointer, int32 type, bool onlyInSmallHeap);
	static void UnregisterPointer(void *pointer, int32 type);
	static RslElement *RegisterInstance(RslElement *element, void *data);
	static void RegisterInstance(RslElementGroup *group);
	static RslElement *UnregisterInstance(RslElement *element, void *data);
	static void UnregisterInstance(RslElementGroup *group);
	static RslElement *RegisterElement(RslElement *element, void *data);
	static RslElement *UnregisterElement(RslElement *element, void *data);
	static void RegisterElementGroup(RslElementGroup *group);
	static void UnregisterElementGroup(RslElementGroup *group);
	static bool HasModelLoaded(int32 id)
	{
		PC_ONLY(if (id < 0) return false;) return mspInst->ms_aInfoForModel[id].m_loadState == STREAMSTATE_LOADED;
	}
	static bool CanRemoveModel(int32 id)
	{
		return (mspInst->ms_aInfoForModel[id].m_flags & STREAMFLAGS_CANT_REMOVE) == 0;
	}
	static bool HasTexListLoaded(int32 id) { return HasModelLoaded(STREAM_OFFSET_TXD + id); }
	static bool CanRemoveTexList(int32 id) { return CanRemoveModel(STREAM_OFFSET_TXD + id); }
	static void RequestTexList(int32 id, int32 flags) { RequestModel(STREAM_OFFSET_TXD + id, flags); }
	static void RemoveTexList(int32 id) { RemoveModel(STREAM_OFFSET_TXD + id); }
	static bool CanRemoveCol(int32 id) { return CanRemoveModel(STREAM_OFFSET_COL + id); }
	static void RequestCol(int32 id, int32 flags) { RequestModel(STREAM_OFFSET_COL + id, flags); }
	static void RemoveCol(int32 id) { RemoveModel(STREAM_OFFSET_COL + id); }
	static void RequestAnim(int32 id, int32 flags) { RequestModel(STREAM_OFFSET_ANIM + id, flags); }
	static void RemoveAnim(int32 id) { RemoveModel(STREAM_OFFSET_ANIM + id); }
	static int32 IsMissionModel(int32 id) { return mspInst->ms_aInfoForModel[id].m_flags & STREAMFLAGS_SCRIPTOWNED; }
};
