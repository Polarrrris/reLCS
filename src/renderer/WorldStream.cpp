// cWorldStream: reads the sectors of the level resource around the camera and draws them
#include "illegalcopy.h"
#include "lights.h"
#include "worldstream.h"
#include "texturematrix.h"
#include "world.h"
#include "camera.h"
#include "clock.h"
#include "streaming.h"
#include "texlist.h"
#include "pools.h"
#include "radar.h"
#include "playerinfo.h"
#include "heap.h"
#include "cdstream.h"
#include "cdfile.h"
#include "render.h"
#include "timecycle.h"
#include "volatileram.h"

#ifdef LCS_PC // skel/Kernel.cpp does this work there
int32 sceKernelCreateEventFlag(const char *name, uint32 attributes, uint32 bits, void *options);
void sceKernelSetEventFlag(uint32 flag, uint32 bits);
void sceKernelClearEventFlag(uint32 flag, uint32 bits);
int32 sceKernelPollEventFlag(uint32 flag, uint32 bits, uint32 mode, uint32 *result);
int32 sceKernelCreateSema(const char *name, uint32 attributes, int32 initial, int32 max, void *options);
int32 sceKernelSignalSema(int32 sema, int32 count);
int32 sceKernelWaitSema(int32 sema, int32 count, uint32 *timeout);
int32 sceKernelGetThreadId();
#else
// Threads, semaphores and event flags as the PSP has them, on the PlayStation 2. The semaphores are those of the
// console; it has no event flags, so they are words in memory
enum {
	NUM_EVENT_FLAGS = 256,

	// how sceKernelPollEventFlag looks at the bits; names ours
	EVENT_WAIT_ALL = 1, // otherwise one of them is enough
	EVENT_CLEAR_BITS = 4,
	EVENT_CLEAR_ALL = 8,
};
struct sSemaParam {
	int currentCount, maxCount, initCount, numWaitThreads;
	unsigned int attr, option;
};
extern "C" {
int CreateSema(sSemaParam *param);
int SignalSema(int id);
int WaitSema(int id);
int GetThreadId();
int DIntr();
int EIntr();
}

uint32 gNumEventFlags = 0; // 0x3D5300, number 0 stays free
volatile uint32 gEventFlags[NUM_EVENT_FLAGS]; // 0x42ABD8

// GUESS: the order of the two ways out of sceKernelCreateEventFlag needs a second test of the number there, which the
// compiler drops
inline void
InitEventFlag(uint32 flag, uint32 bits)
{
	if (flag < NUM_EVENT_FLAGS)
		gEventFlags[flag] = bits;
}

int32
sceKernelCreateSema(const char *name, uint32 attributes, int32 initial, int32 max, void *options) // 0x1FD088, name ours
{
	sSemaParam param;
	param.currentCount = initial;
	param.maxCount = max;
	param.initCount = initial;
	param.numWaitThreads = 1;
	param.attr = 0;
	param.option = 0;
	return CreateSema(&param);
}

int32
sceKernelGetThreadId() // 0x1FD0D0, name ours
{
	return GetThreadId();
}

int32
sceKernelSignalSema(int32 sema, int32 count) // 0x1FD0F0, name ours
{
	return SignalSema(sema);
}

int32
sceKernelWaitSema(int32 sema, int32 count, uint32 *timeout) // 0x1FD118, name ours
{
	return WaitSema(sema);
}

void
sceKernelSetEventFlag(uint32 flag, uint32 bits) // 0x1FD140
{
	if (flag < NUM_EVENT_FLAGS) {
		DIntr();
		gEventFlags[flag] |= bits;
		EIntr();
	}
}

void
sceKernelClearEventFlag(uint32 flag, uint32 bits) // 0x1FD1A0
{
	if (flag < NUM_EVENT_FLAGS) {
		DIntr();
		gEventFlags[flag] &= bits;
		EIntr();
	}
}

int32
sceKernelCreateEventFlag(const char *name, uint32 attributes, uint32 bits, void *options) // 0x1FD200
{
	if (++gNumEventFlags >= NUM_EVENT_FLAGS)
		return -1;
	InitEventFlag(gNumEventFlags, bits);
	return gNumEventFlags;
}

int32
sceKernelPollEventFlag(uint32 flag, uint32 bits, uint32 mode, uint32 *result) // 0x1FD248
{
	if (flag < NUM_EVENT_FLAGS) {
		DIntr();
		uint32 set = gEventFlags[flag] & bits;
		if (result)
			*result = set;
		int32 error;
		if (mode & EVENT_WAIT_ALL)
			error = set == bits ? 0 : -1;
		else
			error = set != 0 ? 0 : -1;
		if (error == 0) {
			if (mode & EVENT_CLEAR_BITS)
				sceKernelClearEventFlag(flag, ~bits);
			if (mode & EVENT_CLEAR_ALL)
				sceKernelClearEventFlag(flag, 0);
		}
		EIntr();
		return error;
	}
	return 0;
}
#endif

//! MAYBE: a helper of ours, whether the original had one is not known
inline TexListDef *
GetTexList(int32 slot)
{
	return CTexListStore::ms_pTexListPool->GetSlot(slot);
} // name ours

void SetViewOffset(const CVector &offset); // 0x100000, name ours
void DelayThread(int32 usec);
bool FindCdImage(const char *name, uint32 *offset, uint32 *size);
void CdStreamUpdate(); // 0x1F4B58, name ours
void gpuFlush();
uint32 EnsureSpaceForBigFile(uint32 size);
void Inflate(void *dst, void *src, uint32 size);
float HalfToFloat(uint16 half); // 0x1459D8, name ours
void StreamingCallbackWrapper(cUmdRequest *request);
void ScaleV4(RslV4 *v, float scale); // 0x2BB658, names of these ours
void SetTextureScale(float u, float v); // 0x1FE3C8
uint16 FloatToHalf(float value); // 0x145A28, name ours
class cGuList {
public:
	int32 unk_0[6];
	cGuList();
}; // 0x192E80
extern float gMipmapBias, gMipmapBiasOpaque, gMipmapBiasTransparent; // 0x3D940C, names ours
extern uint32 gWorldDiffuse; // 0x3D9730
static uint32 gWorldAmbient; // 0x3D98A4
//! MAYBE: this helper and the next three are ours, whether the original had them is not known
inline int32
ClampInt(int32 v, int32 low, int32 high)
{
	return v < low ? low : v > high ? high : v;
}
inline int32
ToByte(float f)
{
	int32 v = (int32)(f * 255.0f), r;
	if (v < 0)
		r = 0;
	else {
		r = v;
		int32 m = 255;
		if (m < r)
			r = m;
	}
	return r;
}
inline void
SetAmbient(uint8 r, uint8 g, uint8 b, int32 unk, int32 unk2)
{
	GetDisplayState()->material->SetAmbient(r, g, b, unk, unk2);
}
inline void
SetDiffuse(uint8 r, uint8 g, uint8 b)
{
	GetDisplayState()->material->SetDiffuse(r, g, b);
}
enum { GU_NEVER, GU_ALWAYS, GU_EQUAL, GU_NOTEQUAL, GU_LESS, GU_LEQUAL, GU_GREATER, GU_GEQUAL };
extern int32 gRadarTexListIds[];
extern int32 gRadarSectionNeeded[]; // 0x3F7BD0, name ours
extern CVector gCurrentViewOffs;
extern uint32 gLvzOffsets[5], gLvzSizes[5], gImgOffsets[5],
	gImgSizes[5]; // 0x42AFD8 etc., names ours; index: eLevelName

#define SECTOR_WIDTH (100.0f)
#define SECTOR_HEIGHT (86.6f)

// Origin of a sector; the rows are shifted by half a sector against each other. Names of the inline functions are ours.
//! MAYBE: this helper and the next one are ours, whether the original had them is not known
inline float
GetSectorHeight()
{
	float z = (float)((int32)(TheCamera.GetPosition().z + 16.0f) & ~31);
	if (z < 0.0f || CGame::currLevel == LEVEL_INDUSTRIAL)
		z = 0.0f;
	if (!CCutsceneMgr::HasLoaded())
		z = 0.0f;
	return z;
}
inline CVector
GetSectorPosition(float x, float y)
{
	float z = GetSectorHeight();
	return CVector(
		(x + 0.5f - ((int32)y & 1) * 0.5f) * SECTOR_WIDTH + -2000.0f, (y + 0.5f) * SECTOR_HEIGHT + -2000.0f, z);
}
inline int32
GetSectorY(float y)
{
	return (int32)((y - -2000.0f) * (1.0f / SECTOR_HEIGHT));
}
inline int32
GetSectorX(float x, int32 y)
{
	return (int32)((x - -2000.0f) * (1.0f / SECTOR_WIDTH) + (y & 1) * 0.5f);
}

const uintptr ALLOCATION_USED = (uintptr)1
	<< (sizeof(uintptr) * 8 - 1); // the highest bit of an address, never set in ours
//! MAYBE: a helper of ours, whether the original had one is not known
inline void
MarkUsed(sResource &resource)
{
	resource.allocation = (void *)((uintptr)resource.allocation | ALLOCATION_USED);
} // name ours

#ifdef LCS_LIBRW
void DestroyNativeResource(void *allocation); // fakersl/WorldModels.cpp
bool IsNextSectorReady();
#include "wholecity.h" // fakersl: the near models of the whole island
#endif
//! MAYBE: a helper of ours, whether the original had one is not known
inline void
FreeModel(void *model) // 0x205560, name ours
{
	if (model) {
#ifdef LCS_LIBRW
		DestroyNativeResource(model);
#endif
		cWorldStream *stream = cWorldStream::Instance();
		stream->m_memoryUsed -= cMainMemoryManager::Instance()->GetBlockSize(model);
		cMainMemoryManager::Instance()->Free(model);
	}
}

cWorldStream::cWorldStream()
	: m_levelSize(0), m_level(nil), m_levelBuffer(nil), m_currentX(0), m_currentY(0), m_currentNumLists(0),
	  m_interior(nil), mFade(0), m_nextNumLists(0), m_streamX(0), m_streamY(0), m_streamNumLists(0),
	  m_swapsRequested(0), m_sceneRequested(0), m_cancel(0), m_request(nil), mpHeader(nil), m_numRadarToLoad(0),
	  m_numRadarLoaded(0)
{
	_STL::fill(m_swapStates, m_swapStates + WORLDSTREAM_NUM_SWAPS, 0);
	m_currentData = nil;
	m_nextData = nil;
	m_streamBuffer = nil;
	m_streamPosition = nil;
	m_numStreamedSectors = 0;
	m_numQueued = 0;
	ClearDynamics();
	m_memoryUsed = 0;
	cVolatileRam *volatileRam = &cVolatileRam::msInstance;
	volatileRam->AddCallback(MakeVolatileCallback2(&cWorldStream::Suspend, this));
	m_sorted = new sSortedInstance[WORLDSTREAM_NUM_SORTED];
}

void
cWorldStream::Reset()
{
	CancelStreaming(true);
	_STL::fill(m_swapStates, m_swapStates + WORLDSTREAM_NUM_SWAPS, 0);
	m_currentLoaded = false;
	m_nextLoaded = false;
	m_streamLoaded = false;
	m_currentHeight = 0.0f;
	m_nextHeight = 0.0f;
	m_streamHeight = 0.0f;
	m_interior = nil;
}

void
cWorldStream::Suspend(eVolatileCallbackState state)
{
	if (state == VOLATILE_RESUME || state == VOLATILE_SUSPEND) {
		m_currentData = cMainMemoryManager::Instance()->Allocate(WORLDSTREAM_BUFFER_SIZE);
		m_nextData = cMainMemoryManager::Instance()->Allocate(WORLDSTREAM_BUFFER_SIZE);
		m_streamBuffer = cMainMemoryManager::Instance()->Allocate(WORLDSTREAM_BUFFER_SIZE);
		if (m_nextData == m_oldBuffer)
			_STL::swap(m_currentData, m_nextData);
		else if (m_streamBuffer == m_oldBuffer)
			_STL::swap(m_currentData, m_streamBuffer);
		m_streamPosition = m_streamBuffer;
		m_currentSectors.clear();
		m_currentHeight = 0.0f;
	} else {
		Validate();
		CancelStreaming(true);
		Validate();
		RemoveOldSectorModels();
		_STL::swap(m_currentSectors, m_nextSectors);
		_STL::swap(m_currentHeight, m_nextHeight);
		RemoveOldSectorModels();
		FreeDeletedModels();
		m_oldBuffer = nil;
		m_currentSectors.clear();
		m_currentHeight = 0.0f;
		if (m_level)
			for (int32 i = 0; i < m_level->numResources; i++)
				m_level->resources[i].allocation = nil;
		m_numStreamedSectors = 0;
		m_nextSectors.clear();
		m_streamPosition = nil;
		m_streamHeight = 0.0f;
		m_nextHeight = 0.0f;
		m_currentData = nil;
		m_nextData = nil;
		m_streamBuffer = nil;
		//! FAKE: the number is read and written back; it is already 0 here
		int32 num = m_numStreamedSectors;
		m_numStreamedSectors = 0;
		m_numStreamedSectors = num;
	}
}

void
cWorldStream::Init()
{
	for (int32 i = 0; i < WORLDSTREAM_NUM_RADAR; i++) {
		m_radarBuffers[i] = nil;
		m_radarLoaded[i] = nil;
	}
	if (m_levelBuffer)
		return;

	m_currentHeight = 0.0f;
	m_nextHeight = 0.0f;
	m_streamHeight = 0.0f;
	m_levelSize = WORLDSTREAM_LEVEL_SIZE;
	m_levelBuffer = (uint8 *)cMainMemoryManager::Instance()->Allocate(m_levelSize);
	m_eventFlag = sceKernelCreateEventFlag("WorldStreamEventFlag", 1, 0, nil);
	m_semaphore = sceKernelCreateSema("WorldStreamSema", 2, 1, 1, nil);
	if (!cVolatileRam::msInstance.m_locked)
		cVolatileRam::msInstance.Lock(false);

	for (int32 i = LEVEL_INDUSTRIAL; i <= LEVEL_ANY; i++) {
		uint32 offset, size;
		const char *lvz = nil;
		const char *img = nil;
		switch (i) {
		case LEVEL_INDUSTRIAL:
			lvz = "\\MODELS\\INDUST.LVZ;1";
			img = "\\MODELS\\INDUST.IMG;1";
			break;
		case LEVEL_COMMERCIAL:
			lvz = "\\MODELS\\COMMER.LVZ;1";
			img = "\\MODELS\\COMMER.IMG;1";
			break;
		case LEVEL_SUBURBAN:
			lvz = "\\MODELS\\SUBURB.LVZ;1";
			img = "\\MODELS\\SUBURB.IMG";
			break;
		case LEVEL_ANY:
			lvz = "\\MODELS\\UNDERG.LVZ;1";
			img = "\\MODELS\\UNDERG.IMG;1";
			break;
		}
		FindCdImage(lvz, &offset, &size);
		gLvzOffsets[i] = offset;
		gLvzSizes[i] = size;
		FindCdImage(img, &offset, &size);
		gImgOffsets[i] = offset;
		gImgSizes[i] = size;
	}
}

#ifdef LCS_64
#include "../rw/DiscObjects.h"
static void *gLevelObjects;
struct sSectorObjects {
	const uint8 *data;
	uint32 size;
	void *memory;
}; // what was made from the data of a sector
static std::vector<sSectorObjects> gSectorObjects;

static sLevelData *
MakeLevelObjects(void *chunk)
{
	cDiscObjects disc(chunk, "level");
	sLevelData *level = (sLevelData *)disc.Root(DISC_sLevelData);
	disc.Of(level->resources, DISC_sResource, level->numResources);
	disc.Finish();
	disc.NumUnused();
	cDiscObjects::FreeMemory(gLevelObjects);
	gLevelObjects = disc.TakeMemory();
	return level;
}

static sSector *
MakeSectorObjects(const base::sChunkHeader &header, void *data, bool swap)
{
	for (uint32 i = 0; i < gSectorObjects.size();) // those whose data have been written over now
		if (gSectorObjects[i].data < (uint8 *)data + header.dataSize &&
			(uint8 *)data < gSectorObjects[i].data + gSectorObjects[i].size) {
			cDiscObjects::FreeMemory(gSectorObjects[i].memory);
			gSectorObjects[i] = gSectorObjects.back();
			gSectorObjects.pop_back();
		} else
			i++;
	cDiscObjects disc(header, data, "sector");
	sSector *sector;
	if (swap) { // has only the resources and their number, other data begin behind that
		const uint32 *file = (const uint32 *)data;
		sector = (sSector *)disc.Allocate(sizeof(sSector));
		sector->numResources = file[1];
		sector->resources = (sResourceData *)disc.Array(file[0], DISC_sResourceData, sector->numResources);
	} else {
		sector = (sSector *)disc.Root(DISC_sSector);
		disc.Of(sector->resources, DISC_sResourceData, sector->numResources);
		disc.Of(sector->passes[0], DISC_sInstance,
			(disc.At(&sector->passes[WORLDSTREAM_NUM_PASSES]) - disc.At(&sector->passes[0])) / 0x50);
	}
	disc.Finish();
	disc.NumUnused();
	sSectorObjects objects = { (uint8 *)data, header.dataSize, disc.TakeMemory() };
	gSectorObjects.push_back(objects);
	return sector;
}
#endif

void
cWorldStream::LoadLevel(eLevelName level)
{
	CancelStreaming(true);
	if (m_currentLevel == level)
		return;

	const char *lvz = nil;
	const char *img = nil;
	switch (level) {
	case LEVEL_INDUSTRIAL:
		lvz = "cdrom0:\\MODELS/INDUST.LVZ";
		img = "cdrom0:\\MODELS/INDUST.IMG";
		break;
	case LEVEL_COMMERCIAL:
		lvz = "cdrom0:\\MODELS/COMMER.LVZ";
		img = "cdrom0:\\MODELS/COMMER.IMG";
		break;
	case LEVEL_SUBURBAN:
		lvz = "cdrom0:\\MODELS/SUBURB.LVZ";
		img = "cdrom0:\\MODELS/SUBURB.IMG";
		break;
	case LEVEL_ANY:
		lvz = "cdrom0:\\MODELS/UNDERG.LVZ";
		img = "cdrom0:\\MODELS/UNDERG.IMG";
		break;
	}

	if (m_level) {
		for (int32 i = 0; i < m_level->numResources; i++)
			FreeModel(m_level->resources[i].allocation);
		m_level = nil;
		CdFileClose(m_file);
	}

	cUmdFile *file = UmdOpen(lvz);
	uint8 *buffer = m_levelBuffer + m_levelSize - (UmdLength(file) + 15 & ~15);
	UmdRead(file, buffer, UmdLength(file));
	UmdClose(file);
	Inflate(m_levelBuffer, buffer, m_levelSize);
	base::cRelocatableChunk chunk(CHUNK_LEVEL);
#ifdef LCS_64
	chunk.Fixup(m_levelBuffer);
	m_level = MakeLevelObjects(m_levelBuffer);
#else
	m_level = (sLevelData *)(chunk.m_data = chunk.Fixup(m_levelBuffer, false));
#endif
	m_file = CdFileOpen(img);
	REPLAY(WholeCityLevel(this);)

	bool hadNext = !m_nextSectors.empty();
	m_currentLevel = level;
	mFade = 0;
	DeleteOldSector();
	m_currentSectors.clear();
	m_currentHeight = 0.0f;
	CheckForInteriors(-1);
	if (hadNext)
		LoadScene(GetSectorPosition(m_currentX, m_currentY));
}

void
cWorldStream::LoadScene(const CVector &pos)
{
	Validate();
	if (m_swapsRequested)
		return;

	int32 y = GetSectorY(pos.y);
	int32 x = GetSectorX(pos.x, y);
	if (!m_currentSectors.empty() && m_currentX == x && m_currentY == y && m_currentLoaded) {
		DebugPrintf("ALREADY LOADED\n");
		if (mFade > 0) {
			DebugPrintf("RESETTING mFade");
			RemoveOldSectorModels();
			mFade = -1;
		}
		return;
	}
	Validate();
	if (!m_nextSectors.empty() && m_nextX == x && m_nextY == y && m_nextLoaded) {
		DebugPrintf("ALREADY LOADED (SECONDARY)\n");
		if (mFade < 0) {
			DebugPrintf("waiting to clear\n");
			gpuFlush();
			m_nextNumLists = 0;
			FreeDeletedModels();
			DebugPrintf("ok\n");
		}
		mFade = 0;
		m_sceneRequested = true;
		SwapToStreamedSector();
	} else {
		Validate();
		if (IsStreamingComplete() || m_streamX != x || m_streamY != y || !m_streamLoaded) {
			CancelStreaming(true);
			RemoveOldSectorModels();
			FreeDeletedModels();
			DeleteOldSector();
			if (m_currentLevel != CGame::currLevel)
				LoadLevel(CGame::currLevel);
			m_sceneRequested = true;
			if (m_interior) {
				DebugPrintf("--STREAMING INTERIOR %i %i--\n", m_interior->swap, m_interior->sector);
				m_streamX = m_interior->x;
				m_streamY = m_interior->y;
				PrepareRadarStreaming();
				Stream(&m_level->rows[0].sectors[m_interior->sector]);
			} else {
				m_streamY = GetSectorY(pos.y);
				m_streamX = GetSectorX(pos.x, m_streamX); // sic
				PrepareRadarStreaming();
				Stream(m_level->GetSector(m_streamX, m_streamY));
			}
			m_streamLoaded = true;
		} else {
			DebugPrintf("ALREADY STREAMING IT\n");
			if (mFade >= -1) {
				DebugPrintf("removing old\n");
				RemoveOldSectorModels();
			}
			if (m_nextNumLists)
				gpuFlush();
			m_nextNumLists = 0;
			mFade = 0;
			FreeDeletedModels();
			DeleteOldSector();
			m_sceneRequested = true;
		}
		if (!IsStreamingComplete())
			PollStreaming(true);
		if (!m_nextSectors.empty())
			SwapToStreamedSector();
		Validate();
	}
	if (mFade == 0)
		m_sceneRequested = false;
}

void
cWorldStream::UpdateBlips()
{
}

void
cWorldStream::FinishedList()
{
	if (m_nextNumLists)
		m_nextNumLists--;
	if (m_currentNumLists)
		m_currentNumLists--;
	if (m_streamNumLists)
		m_streamNumLists--;
}

void
SetTextureScale(float u, float v)
{
	static cTextureMatrix matrix;
	int32 wrapU, wrapV;

	gGSDevice.GetWrap(wrapU, wrapV);
	float offsetU = wrapU == 0 ? -floorf(u * 0.5f) : 0.0f;
	float offsetV = wrapV == 0 ? -floorf(v * 0.5f) : 0.0f;
	matrix.Set(u, offsetU, v, offsetV);
	Draw3DSetTextureMatrix(&matrix);
}

bool
cWorldStream::RemoveAllModels()
{
	bool removed = false;

	if (gDisplayList.m_inFrame)
		return false;
	gpuFlush();
	m_nextNumLists = 0;
	FreeDeletedModels();
	for (int32 i = 0; i < m_level->numResources; i++) {
		if (m_level->resources[i].allocation) {
			DebugPrintf("freed a cached display list\n");
			removed = true;
			FreeModel(m_level->resources[i].allocation);
			m_level->resources[i].allocation = nil;
		}
	}
	return removed;
}

void
cWorldStream::Update()
{
	Validate();
	if (m_level == nil)
		return;
	FinishedList();
	Validate();
	Validate();
	if (m_request && !CdStreamGetStatus(4))
		cWorldStream::Instance()->StreamingCallback(m_request);
	if (mFade) {
		mFade -= 32;
		if (mFade == -1)
			RemoveOldSectorModels();
		Validate();
		if (mFade < 0 && m_nextNumLists == 0) {
			mFade = 0;
			FreeDeletedModels();
		}
	}

	CVector pos = TheCamera.GetPosition();
	float currentDist, nextDist, closest, streamDist;
	{
		CVector dist = GetSectorPosition(m_currentX, m_currentY) - pos;
		currentDist = dist.Magnitude2D();
	}
	{
		CVector dist = GetSectorPosition(m_nextX, m_nextY) - pos;
		nextDist = dist.Magnitude2D();
		closest = nextDist;
	}
	{
		CVector dist = GetSectorPosition(m_streamX, m_streamY) - pos;
		streamDist = dist.Magnitude2D();
	}

	if (mFade == 0 && IsStreamingComplete() && m_numStreamedSectors && m_streamLoaded &&
		(streamDist < currentDist && streamDist < nextDist || !m_nextLoaded) REPLAY(&&IsNextSectorReady())) {
		SwapInStreamingBuffer();
		closest = streamDist;
	}
	Validate();
	if (m_currentSectors.empty()) {
		LoadScene(pos);
		Validate();
	}
	if (mFade >= 0 && !m_sceneRequested && !m_swapsRequested && (closest < currentDist || !m_currentLoaded) &&
		m_nextLoaded && !m_nextSectors.empty()) {
		Validate();
		SwapToStreamedSector();
		Validate();
	}
	if (!IsStreamingComplete()) {
		if (mFade == 0)
			PollStreaming(false);
	} else if (!m_swapsRequested && FindPlayerPed()) {
		CVector ahead = TheCamera.GetForward() * 50.0f + CWorld::Players[CWorld::PlayerInFocus].GetSpeed() * 150.0f;
		int32 y = GetSectorY(pos.y + ahead.y);
		int32 x = GetSectorX(pos.x + ahead.x, y);
		if ((x == m_nextX && y == m_nextY || m_interior) && !m_nextSectors.empty() && m_nextLoaded)
			return;
		if ((x == m_currentX && y == m_currentY || m_interior) && !m_currentSectors.empty() && m_currentLoaded)
			return;
		if ((x == m_streamX && y == m_streamY || m_interior) && m_numStreamedSectors && m_streamLoaded)
			return;
		if (m_streamNumLists)
			return;
		m_streamPosition = m_streamBuffer;
		m_numQueued = 0;
		m_numStreamedSectors = 0;
		m_streamHeight = 0.0f;
		if (m_interior) {
			m_streamX = m_interior->x;
			m_streamY = m_interior->y;
			PrepareRadarStreaming();
			Stream(&m_level->rows[0].sectors[m_interior->sector]);
		} else {
			m_streamX = x;
			m_streamY = y;
			PrepareRadarStreaming();
			Stream(m_level->GetSector(x, y));
		}
		m_streamLoaded = true;
		UpdateBlips();
		Validate();
	}
}

void
cWorldStream::PrepareRadarStreaming()
{
	base::sChunkHeader *section, *end;

	CRadar::StreamRadarSections(GetSectorPosition(m_streamX, m_streamY));
	CleanupRadarSections();
	section = m_level->radarSections;
	end = section + m_level->numRadarSections;
	for (; section != end; section++) {
		int32 id = section->shrink;
		if (gRadarSectionNeeded[id] && GetTexList(gRadarTexListIds[id])->texList == nil) {
			bool found = false;
			for (int32 i = 0; i < m_numRadarToLoad; i++)
				if (m_radarToLoad[i] == id) {
					found = true;
					break;
				}
			if (!found) {
				m_radarToLoad[m_numRadarToLoad] = id;
				int32 size = section->fileSize + CDSTREAM_SECTOR_SIZE - 1 & ~(CDSTREAM_SECTOR_SIZE - 1);
				CStreaming::MakeSpaceFor(size);
				m_radarBuffers[m_numRadarToLoad] = cSmallHeap::msInstance.Allocate(EnsureSpaceForBigFile(size));
				m_numRadarToLoad++;
				if (m_numRadarToLoad >= WORLDSTREAM_NUM_RADAR)
					break;
			}
		}
	}
}

void
cWorldStream::RemoveOldSectorModels()
{
	if (m_level == nil)
		return;
	Validate();
	if (!m_currentSectors.empty()) {
		sSector *sector = m_currentSectors.front();
		sInstance *end = sector->passes[WORLDSTREAM_NUM_PASSES];
		for (sInstance *inst = sector->passes[0]; inst != end; inst++) {
			MarkUsed(m_level->resources[inst->resource]);
			sModelData *model = (sModelData *)m_level->resources[inst->resource].data;
			if (model) {
				sModelStrip *strip = model->strips;
				sModelStrip *stripEnd = strip + model->numStrips;
				for (; strip != stripEnd; strip++) {
					int32 texture = strip->texture;
					if (texture != 0xFFFF)
						MarkUsed(m_level->resources[texture]);
				}
			}
		}
	}
	Validate();
	for (uint32 i = 0; i < m_level->numResources; i++) {
		uintptr used = (uintptr)m_level->resources[i].allocation & ALLOCATION_USED;
		void *&allocation = m_level->resources[i].allocation;
		if (used)
			allocation = (void *)((uintptr)allocation & ~ALLOCATION_USED);
		else if (allocation) {
			m_deleted.push_back(allocation);
			m_level->resources[i].allocation = nil;
		}
	}
	Validate();
	for (sSector **sector = m_nextSectors.begin(); sector != m_nextSectors.end(); sector++)
		if (*sector) {
			sResourceData *res = (*sector)->resources;
			sResourceData *resEnd = res + (*sector)->numResources;
			for (; res != resEnd; res++) {
				sResource *resource = &m_level->resources[res->id];
				if (resource->data == res->data)
					resource->data = nil;
			}
		}
	Validate();
}

void
cWorldStream::FreeDeletedModels()
{
	Validate();
	_STL::for_each(m_deleted.begin(), m_deleted.end(), FreeModel);
	m_deleted.clear();
	if (m_swapsRequested || m_sceneRequested) {
		m_swapsRequested = false;
		m_sceneRequested = false;
		DeleteOldSector();
	}
	Validate();
}

void
cWorldStream::DeleteOldSector()
{
	m_nextHeight = 0.0f;
	m_nextSectors.clear();
}

bool
cWorldStream::StreamBuildingSwaps()
{
	Validate();
	if (mFade)
		return false;
	CancelStreaming(false);
	m_swapsRequested = true;
	m_streamX = m_currentX;
	m_streamY = m_currentY;
	Stream(m_level->GetSector(m_currentX, m_currentY));
	Validate();
	return true;
}

void
cWorldStream::CheckForInteriors(int32 swap)
{
	if (m_level == nil)
		return;
	m_interior = nil;
	for (sInterior *interior = m_level->interiors; interior != m_level->interiors + m_level->numInteriors; interior++) {
		if (m_swapStates[interior->swap] == interior->state) {
			if (m_interior == nil)
				m_interior = interior;
			else if (interior->swap == swap) {
				m_swapStates[m_interior->swap] = 0;
				m_interior = interior;
			}
		}
	}
}

void
cWorldStream::SwapBuilding(int32 swap, int32 state)
{
	Validate();
	if (m_swapStates[swap] != state) {
		m_swapStates[swap] = state;
		m_streamLoaded = false;
		m_nextLoaded = false;
		m_currentLoaded = false;
		CheckForInteriors(swap);
	}
	Validate();
}

void
cWorldStream::QueueBuildingSwaps()
{
	int32 dists[12];
	base::sChunkHeader *nearest[12];

	Validate();
	_STL::fill(nearest, nearest + m_numRadarToLoad, (base::sChunkHeader *)nil);
	int32 position = CdFileTell(m_file);
	base::sChunkHeader *section = m_level->radarSections;
	base::sChunkHeader *end = section + m_level->numRadarSections;
	for (; section != end; section++) {
		int32 id = section->shrink;
		for (int32 i = 0; i < m_numRadarToLoad; i++)
			if (m_radarToLoad[i] == id) {
				int32 dist = (int32)Abs((float)(int32)(position - section->globalTab));
				if (nearest[i] == nil || dist < dists[i]) {
					dists[i] = dist;
					nearest[i] = section;
				}
			}
	}
	Validate();
	for (int32 i = 0; i < m_numRadarToLoad; i++)
		if (nearest[i]) {
			DebugPrintf("Streaming radar TXD %i from %x (dist %i)\n", i, nearest[i]->globalTab, dists[i]);
			QueueSector(nearest[i]);
		}
	Validate();
	sBuildingSwap *first = m_streamedSectors[0]->swaps;
	sBuildingSwap *swap = first + m_streamedSectors[0]->numSwaps;
	while (swap-- != first) {
		bool on = false;
		if (swap->type == SWAP_BY_TIME_ALWAYS)
			on = true;
		else if (swap->type & SWAP_BY_TIME)
			on = CClock::GetIsTimeInRange(swap->state, swap->type & 0x7F);
		else if (swap->state == m_swapStates[swap->type])
			on = true;
		if (on)
			QueueSector(&m_level->rows[0].sectors[swap->id]);
	}
	Validate();
}

inline sAnimatedMatrix *
cWorldStream::GetAnimated(int32 i)
{
	return &m_animated[i];
}
void
cWorldStream::SwapToStreamedSector()
{
	Validate();
	if (m_nextSectors.empty()) {
		TheCamera.Fade(0.0f, 0);
		return;
	}

	CVector offset = GetSectorPosition(m_nextX, m_nextY);
	_STL::swap(m_nextData, m_currentData);
	_STL::swap(m_nextSectors, m_currentSectors);
	_STL::swap(m_nextHeight, m_currentHeight);
	_STL::swap(m_nextX, m_currentX);
	_STL::swap(m_nextY, m_currentY);
	_STL::swap(m_nextNumLists, m_currentNumLists);
	_STL::swap(m_nextLoaded, m_currentLoaded);
	UpdateBlips();
	Validate();
	if (!m_nextSectors.empty() && !m_swapsRequested && !m_sceneRequested && TheCamera.GetScreenFadeStatus() != 2 &&
		!TheCamera.Get_Just_Switched_Status())
		mFade = mFade > 0 ? 510 - mFade : 479;
	else {
		Validate();
		RemoveOldSectorModels();
		Validate();
		mFade = -1;
	}

	if (mFade >= 0)
		for (sSector **sector = m_nextSectors.begin(); sector != m_nextSectors.end(); sector++)
			if (*sector) {
				sResourceData *res = (*sector)->resources;
				sResourceData *resEnd = res + (*sector)->numResources;
				for (; res != resEnd; res++)
					m_level->GetResource(res->id)->data = nil;
			}
	Validate();
	for (sSector **sector = m_currentSectors.begin(); sector != m_currentSectors.end(); sector++) {
		sResourceData *res = (*sector)->resources;
		sResourceData *resEnd = res + (*sector)->numResources;
		for (; res != resEnd; res++) {
			sResource *resource = &m_level->resources[res->id];
			resource->data = res->data;
			if (resource->allocation) {
				m_deleted.push_back(resource->allocation);
				resource->allocation = nil;
			}
		}
	}
	Validate();
	sInstance *instEnd = m_currentSectors.front()->passes[WORLDSTREAM_NUM_PASSES];
	for (sInstance *inst = m_currentSectors.front()->passes[0]; inst != instEnd; inst++) {
		if (m_level->resources[inst->resource].data == nil)
			inst->hidden = true;
		else {
			inst->hidden = false;
			for (sBuildingSwap *swap = m_level->swaps; swap != m_level->swaps + m_level->numSwaps; swap++)
				if (swap->id == inst->GetId()) {
					if (swap->type == SWAP_BY_TIME_ALWAYS)
						inst->hidden = true;
					else if ((swap->type & SWAP_BY_TIME) == 0)
						inst->hidden = m_swapStates[swap->type] != swap->state;
					else
						inst->hidden = !CClock::GetIsTimeInRange(swap->state, swap->type & 0x7F);
				}
		}
	}
	Validate();
	if (mFade >= 0)
		for (sSector **sector = m_nextSectors.begin(); sector != m_nextSectors.end(); sector++)
			if (*sector) {
				sResourceData *res = (*sector)->resources;
				sResourceData *resEnd = res + (*sector)->numResources;
				for (; res != resEnd; res++)
					if (m_level->GetResource(res->id)->data == nil)
						m_level->GetResource(res->id)->data = res->data;
			}
	Validate();
	for (int32 pass = 0; pass < WORLDSTREAM_NUM_PASSES; pass++) {
		sInstance *inst = m_currentSectors.front()->passes[pass];
		sInstance *instEnd = m_currentSectors.front()->passes[pass + 1];
		for (; inst != instEnd && (inst->idBits & 0x7FFF) < WORLDSTREAM_NUM_ANIMATED; inst++) {
			sAnimatedMatrix *anim = GetAnimated(inst->GetId());
			if (!anim->active) {
				RslMatrix *matrix = inst->matrix;
				inst->matrix = nil;
				anim->active = true;
				if (matrix == nil)
					matrix = (RslMatrix *)inst->ownMatrix;
				anim->matrix.rx = matrix->right.x;
				anim->matrix.ry = matrix->right.y;
				anim->matrix.rz = matrix->right.z;
				anim->matrix.fx = matrix->up.x;
				anim->matrix.fy = matrix->up.y;
				anim->matrix.fz = matrix->up.z;
				anim->matrix.ux = matrix->at.x;
				anim->matrix.uy = matrix->at.y;
				anim->matrix.uz = matrix->at.z;
				anim->matrix.px = matrix->pos.x + offset.x;
				anim->matrix.py = matrix->pos.y + offset.y;
				anim->matrix.pz = matrix->pos.z;
				anim->scale.x = anim->matrix.GetRight().Magnitude();
				anim->scale.y = anim->matrix.GetForward().Magnitude();
				anim->scale.z = anim->matrix.GetUp().Magnitude();
				anim->matrix.GetRight() *= 1.0f / anim->scale.x;
				anim->matrix.GetForward() *= 1.0f / anim->scale.y;
				anim->matrix.GetUp() *= 1.0f / anim->scale.z;
				anim->matrix.GetPosition() -= Multiply3x3(m_level->animatedCentres[inst->GetId()], anim->matrix);
				CMatrix inverse;
				Invert(anim->matrix, inverse);
				RslV4 &sphere = anim->sphere;
				sphere.x = HalfToFloat(inst->bound[0]);
				sphere.y = HalfToFloat(inst->bound[1]);
				sphere.z = HalfToFloat(inst->bound[2]);
				sphere.w = HalfToFloat(inst->bound[3]) * 1.1f;
				(RslV3 &)sphere = inverse * (RslV3 &)sphere;
				if (!anim->changed)
					anim->original = anim->matrix;
			}
		}
	}
	Validate();
}

void
cWorldStream::SetViewMatrix()
{
	CVector offset;
	CVector pos = GetSectorPosition(m_currentX, m_currentY);
	offset.x = -pos.x;
	offset.y = -pos.y;
	offset.z = -pos.z;
	gCurrentViewOffs = offset;
	SetViewOffset(offset);
}

void
PS2WorldStreamDepthMask(bool on)
{
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)!on);
}

static void
PS2AlphaFunc(int32 func, int32 ref, int32 mask, bool writeColour) // name ours, GU_* are the values of the PSP version
{
	uint64 test = 1;
	switch (func) {
	case GU_NEVER: break;
	case GU_ALWAYS: test |= 1 << 1; break;
	case GU_EQUAL: test |= 4 << 1; break;
	case GU_NOTEQUAL: test |= 7 << 1; break;
	case GU_LESS: test |= 2 << 1; break;
	case GU_LEQUAL: test |= 3 << 1; break;
	case GU_GREATER: test |= 6 << 1; break;
	case GU_GEQUAL: test |= 5 << 1; break;
	}
	test |= (ref >> 1 & 0xFF) << 4;
	if (writeColour)
		test |= 1 << 12;
	test |= 1 << 16;
	test |= 2 << 17;
	SetGSRegister(&gDisplayList, 0x47, test);
}

void
PS2VehicleAlphaFunc()
{
	PS2AlphaFunc(GU_GEQUAL, 16, 255, false);
}

void
PS2SetDecal(bool on)
{
} // 0x2006D8, empty in this version; name ours

void
PS2SetDepthOffset(float offset) // name ours
{
	if (offset == 0.0f)
		EnableDepthOffset(false);
	else {
		EnableDepthOffset(true);
		SetDepthRange(0.01f - offset * 0.000001f, 0.99f - offset * 0.000001f);
	}
}

void
EnableAlphaBlending(int32 on)
{
	SetPrimitiveBits(0, 0x40, on);
} // 0x200760
void
EnableTextureMapping(int32 on)
{
	SetPrimitiveBits(0, 0x10, on);
} // 0x200788

inline void
cWorldStream::SetDepthOffset(float offset)
{
	m_depthOffset = offset;
	PS2SetDepthOffset(m_depthOffset);
}
inline void
cWorldStream::SetDecal(bool on)
{
	m_decal = on;
	PS2SetDecal(on);
}

inline void
cWorldStream::SetupPass(int32 pass)
{
	switch (pass) {
	case 0:
		SetDecal(true);
		SetDepthOffset(-4.0f);
		break;
	case 1: SetDepthOffset(-2.0f); break;
	case 4:
		PS2WorldStreamDepthMask(true);
		SetDepthOffset(2.0f);
		SetDecal(true);
		break;
	case 5:
		SetDecal(true);
		PS2AlphaFunc(GU_GEQUAL, 0, 255, false);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
		PS2WorldStreamDepthMask(true);
		break;
	case 6: break;
	}
}

inline void
cWorldStream::FinishPass(int32 pass)
{
	switch (pass) {
	case 0:
		SetDecal(false);
		SetDepthOffset(0.0f);
		break;
	case 1: SetDepthOffset(0.0f); break;
	case 4:
		PS2WorldStreamDepthMask(false);
		SetDepthOffset(0.0f);
		SetDecal(false);
		break;
	case 5:
		PS2AlphaFunc(GU_GEQUAL, 16, 255, false);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		SetDecal(false);
		PS2WorldStreamDepthMask(false);
		break;
	case 6: PS2AlphaFunc(GU_GEQUAL, 16, 255, false); break;
	}
}

inline void
cWorldStream::ResetPassState()
{
	SetDecal(false);
	PS2WorldStreamDepthMask(false);
	SetDepthOffset(0.0f);
	gGSDevice.Flush();
	gGSDevice.SetWrap(0, 0);
	PS2AlphaFunc(GU_GREATER, 16, 255, false);
}

inline float
sInstance::GetBound(int32 i) const
{
	return HalfToFloat(bound[i]);
}
static float gBoundScale = 1.02f; // 0x3D5324, names of these ours
static int32 gMaxSorted = 0; // 0x3D5328, most transparent instances so far

inline void
cWorldStream::AddSorted(sInstance *instance, int32 pass, int32 alpha, bool old)
{
	RslV4 bound;
	bound.x = instance->GetBound(0);
	bound.y = instance->GetBound(1);
	bound.z = instance->GetBound(2);
	bound.w = instance->GetBound(3) * gBoundScale;
	if (TheCamera.IsSphereVisible(CVector(bound.x, bound.y, bound.z), bound.w)) {
		sSortedInstance *sorted = m_sortedEnd;
		sorted->instance = instance;
		sorted->pass = pass;
		sorted->alpha = alpha;
		sorted->old = old;
		sorted->dynamic = false;
		sorted->dist = (CVector(bound.x, bound.y, bound.z) - TheCamera.GetPosition()).MagnitudeSqr();
		sorted->visible = GetCurrentVisibility();
		m_sortedEnd++;
	}
}

inline void
cWorldStream::RenderIfVisible(sInstance *instance)
{
	RslV4 bound;
	bound.x = instance->GetBound(0);
	bound.y = instance->GetBound(1);
	bound.z = instance->GetBound(2);
	bound.w = HalfToFloat(instance->bound[3]) *
		gBoundScale; //! MAYBE: without GetBound only here, needed for the match of Render
	if (TheCamera.IsSphereVisible(CVector(bound.x, bound.y, bound.z), bound.w))
		RenderInstance(instance, GetCurrentVisibility() == 2);
}

inline void
cWorldStream::AddSorted(sDynamicItem *item)
{
	m_sortedEnd->dist = item->dist;
	m_sortedEnd->visible = (uint8)item->visible;
	m_sortedEnd->instance = (sInstance *)item;
	m_sortedEnd->pass = 6;
	m_sortedEnd->alpha = 255;
	m_sortedEnd->old = false;
	m_sortedEnd->dynamic = true;
	m_sortedEnd++;
}

inline void
cWorldStream::RenderDynamics(int32 pass)
{
	if (pass >= 6) {
		for (int32 i = (int16)m_dynamicLists[pass]; i >= 0; i = (int16)m_dynamics[i].next) {
			AddSorted(&m_dynamics[i]);
		}
	} else {
		for (int32 i = (int16)m_dynamicLists[pass]; i >= 0; i = (int16)m_dynamics[i].next)
			RenderDynamic(&m_dynamics[i]);
	}
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
SetCurrentViewOffset(const CVector &offset) // name ours
{
	SetViewOffset(offset);
	gCurrentViewOffs = offset;
}
struct sUnalignedMatrix {
	float f[4][4];
}; // name ours

#ifdef LCS_LIBRW
// Of the plants and fences of the whole city, those from which the original has nothing yet come before the lights
// (pass 5), or they would cover lights in front of them
#define FAR_PLANTS (150.0f)
struct sFarPlant {
	float dist;
	sInstance *instance;
	bool clip;
	bool operator<(const sFarPlant &other) const { return dist > other.dist; }
};
static void
RenderFarPlants(cWorldStream *stream)
{
	static std::vector<sFarPlant> plants;
	plants.clear();
	int32 next = -1;
	RslV4 bound;
	while (sInstance *inst = NextOfWholeCity(6, &next, &bound)) {
		const float dist = (CVector(bound.x, bound.y, bound.z) - TheCamera.GetPosition()).MagnitudeSqr();
		const sFarPlant plant = { dist, inst, GetCurrentVisibility() == 2 };
		if (dist > SQR(FAR_PLANTS))
			plants.push_back(plant);
	}
	if (plants.empty())
		return;
	_STL::sort(&plants[0], &plants[0] + plants.size());
	PS2AlphaFunc(GU_GEQUAL, 240, 255, true);
	for (const sFarPlant &plant : plants)
		stream->RenderInstance(plant.instance, plant.clip);
	PS2AlphaFunc(GU_GEQUAL, 16, 255, false);
}
#endif

void
cWorldStream::Render(int32 pass)
{
	cVolatileRam *volatileRam = &cVolatileRam::msInstance;
	while (!volatileRam->IsLocked())
		volatileRam->Lock(false);
	Validate();
	if (m_currentSectors.empty())
		return;

	if (m_currentHeight != -gCurrentViewOffs.z) {
		float diff = m_currentHeight + gCurrentViewOffs.z;
		sInstance *end = m_currentSectors.front()->passes[WORLDSTREAM_NUM_PASSES];
		for (sInstance *inst = m_currentSectors.front()->passes[0]; inst != end; inst++)
			inst->ownMatrix[14] += diff;
		m_currentHeight = -gCurrentViewOffs.z;
	}

	int32 firstPass = 0, lastPass = WORLDSTREAM_NUM_PASSES;
	switch (pass) {
	case 0:
		firstPass = 0;
		lastPass = 3;
		gMipmapBias = gMipmapBiasOpaque;
		break;
	case 1:
		firstPass = 3;
		lastPass = 5;
		gMipmapBias = gMipmapBiasTransparent;
		break;
	case 2:
		firstPass = 5;
		gMipmapBias = gMipmapBiasTransparent;
		break;
	}

	CVector offset = -GetSectorPosition(m_currentX, m_currentY);
	{
		for (int32 i = firstPass; i < lastPass; i++) {
			sInstance *inst = m_currentSectors.front()->passes[i];
			sInstance *end = m_currentSectors.front()->passes[i + 1];
			for (; inst != end && (inst->idBits & 0x7FFF) < WORLDSTREAM_NUM_ANIMATED; inst++) {
				sAnimatedMatrix *anim = GetAnimated(inst->GetId());
				if (anim->changed) {
					CMatrix matrix(anim->original);
					matrix.GetPosition() = anim->original * CVector(m_level->animatedCentres[inst->GetId()]);
					matrix.GetRight() *= anim->scale.x;
					matrix.GetForward() *= anim->scale.y;
					matrix.GetUp() *= anim->scale.z;
					offset.z += m_currentHeight + gCurrentViewOffs.z;
					matrix.Translate(offset.x, offset.y, offset.z);
					matrix.fw = matrix.uw = 0.0f;
					matrix.pw = 1.0f;
					matrix.rw = 0.0f;
					*(sUnalignedMatrix *)inst->ownMatrix = *(sUnalignedMatrix *)&matrix;
					CVector centre = anim->original * CVector(anim->centre);
					inst->bound[0] = FloatToHalf(centre.x);
					inst->bound[1] = FloatToHalf(centre.y);
					inst->bound[2] = FloatToHalf(centre.z);
					inst->bound[3] = FloatToHalf(anim->sphere.w);
				}
			}
		}
	}

	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	DeActivateDirectional();
	SetAmbientColours();
	CVector currentOffset = -GetSectorPosition(m_currentX, m_currentY);
	//! GUESS: unused, inferred from the size of the frame
	cGuList list; // not used
	gWorldAmbient = ToByte(pTimeCycle->m_fCurrentAmbientRed) << 16 | ToByte(pTimeCycle->m_fCurrentAmbientGreen) << 8 |
		ToByte(pTimeCycle->m_fCurrentAmbientBlue);
	SetAmbient(gWorldAmbient >> 16, gWorldAmbient >> 8, gWorldAmbient, 1, 1);
	SetDiffuse(gWorldDiffuse >> 16, gWorldDiffuse >> 8, gWorldDiffuse);
	EnableTextureMapping(1);
	SetVertexFormat(13);
	SetMaterialColour(0x80FFFFFF);
	SetShader(GetDisplayState()->shader);
	SetClipping(false);
	if (pass == 0)
		m_sortedEnd = m_sorted;

	CVector oldOffset = -GetSectorPosition(m_nextX, m_nextY);
	m_currentNumLists = 3;
#ifdef LCS_LIBRW
	sResource *levelResources = nil;
	if (IsWholeCityDrawn(this)) {
		if (pass == 0)
			UpdateWholeCity(this);
		if (mFade > 0) // the streaming waits for the sector that is faded out, as if it were drawn
			m_nextNumLists = 3;
		levelResources = SetWholeCityResources(this, nil);
		// what the game moves has the offset and the models of the current sector: it takes the place of the old one
		oldOffset = currentOffset;
		currentOffset = CVector(0.0f, 0.0f, 0.0f);
		SetCurrentViewOffset(currentOffset);
		if (pass == 2)
			RenderFarPlants(this);
		for (int32 i = firstPass; i < lastPass; i++) {
			if (i < 6)
				SetupPass(i);
			int32 next = -1;
			RslV4 bound;
			while (sInstance *inst = NextOfWholeCity(i, &next, &bound)) {
				const float dist = (CVector(bound.x, bound.y, bound.z) - TheCamera.GetPosition()).MagnitudeSqr();
				if (i < 6)
					RenderInstance(inst, GetCurrentVisibility() == 2);
				else if (dist <= SQR(FAR_PLANTS) && m_sortedEnd != m_sorted + WORLDSTREAM_NUM_SORTED) {
					sSortedInstance *sorted = m_sortedEnd++;
					sorted->instance = inst;
					sorted->pass = i;
					sorted->alpha = 255;
					sorted->old = false;
					sorted->dynamic = false;
					sorted->dist = dist;
					sorted->visible = GetCurrentVisibility();
				}
			}
			if (m_dynamicLists[i] != (uint16)-1) {
				SetWholeCityResources(this, levelResources);
				SetCurrentViewOffset(oldOffset);
				sSortedInstance *first = m_sortedEnd;
				RenderDynamics(i);
				for (; first != m_sortedEnd; first++)
					first->old = true;
				SetCurrentViewOffset(currentOffset);
				SetWholeCityResources(this, nil);
			}
			FinishPass(i);
		}
		ResetPassState();
	} else
#endif
		if (mFade > 0) {
		m_nextNumLists = 3;
		sInstance *old, *inst;
		if (mFade >= 255)
			gCurrentViewOffs = oldOffset;
		{
			old = m_nextSectors.front()->passes[firstPass];
			inst = m_currentSectors.front()->passes[firstPass];
			for (int32 i = firstPass; i < lastPass; i++) {
				if (i < 6)
					SetupPass(i);
				sInstance *oldEnd = m_nextSectors.front()->passes[i + 1];
				sInstance *end = m_currentSectors.front()->passes[i + 1];
				if (mFade >= 255) {
					gCurrentViewOffs = oldOffset;
					SetViewOffset(oldOffset);
					while (old != oldEnd) {
						while (inst != end && (old == oldEnd || (inst->idBits & 0x7FFF) < (old->idBits & 0x7FFF)))
							inst++;
						if (i >= 6) {
							while (old != oldEnd && (inst == end || old->GetId() < inst->GetId())) {
								if (!old->hidden)
									AddSorted(old, i, 255, true);
								old++;
							}
							while (inst != end && old != oldEnd && old->id == inst->id) {
								if (!old->hidden)
									AddSorted(old, i, 255, true);
								inst++;
								old++;
							}
						} else {
							while (old != oldEnd && (inst == end || old->GetId() < inst->GetId())) {
								if (!old->hidden)
									RenderIfVisible(old);
								old++;
							}
							while (inst != end && old != oldEnd && old->id == inst->id) {
								if (!old->hidden)
									RenderIfVisible(old);
								inst++;
								old++;
							}
						}
					}
					gCurrentViewOffs = currentOffset;
					SetViewOffset(currentOffset);
				} else {
					while (inst != end) {
						if (i >= 6) {
							while (inst != end && (old == oldEnd || (inst->idBits & 0x7FFF) < (old->idBits & 0x7FFF))) {
								if (!inst->hidden)
									AddSorted(inst, i, 255, false);
								inst++;
							}
							while (old != oldEnd && (inst == end || old->GetId() < inst->GetId()))
								old++;
							while (inst != end && old != oldEnd && old->id == inst->id) {
								if (!inst->hidden)
									AddSorted(inst, i, 255, false);
								inst++;
								old++;
							}
						} else {
							while (inst != end && (old == oldEnd || (inst->idBits & 0x7FFF) < (old->idBits & 0x7FFF))) {
								if (!inst->hidden)
									RenderIfVisible(inst);
								inst++;
							}
							while (old != oldEnd && (inst == end || old->GetId() < inst->GetId()))
								old++;
							while (inst != end && old != oldEnd && old->id == inst->id) {
								if (!inst->hidden)
									RenderIfVisible(inst);
								inst++;
								old++;
							}
						}
					}
				}
				RenderDynamics(i);
				FinishPass(i);
			}
		}
		ResetPassState();

		int32 alpha;
		if (mFade < 255) {
			alpha = mFade;
			SetCurrentViewOffset(oldOffset);
		} else
			alpha = Min(255, 512 - mFade);
		{
			old = m_nextSectors.front()->passes[firstPass];
			inst = m_currentSectors.front()->passes[firstPass];
			for (int32 i = firstPass; i < lastPass; i++) {
				sInstance *oldEnd = m_nextSectors.front()->passes[i + 1];
				sInstance *end = m_currentSectors.front()->passes[i + 1];
				if (mFade >= 255) {
					while (inst != end || old != oldEnd) {
						while (inst != end && (old == oldEnd || (inst->idBits & 0x7FFF) < (old->idBits & 0x7FFF))) {
							if (!inst->hidden)
								AddSorted(inst, i, alpha, false);
							inst++;
						}
						while (old != oldEnd && (inst == end || old->GetId() < inst->GetId()))
							old++;
						while (inst != end && old != oldEnd && old->id == inst->id) {
							if (old->hidden && !inst->hidden)
								AddSorted(inst, i, alpha, false);
							inst++;
							old++;
						}
					}
				} else {
					while (inst != end || old != oldEnd) {
						while (inst != end && (old == oldEnd || (inst->idBits & 0x7FFF) < (old->idBits & 0x7FFF)))
							inst++;
						while (old != oldEnd && (inst == end || old->GetId() < inst->GetId())) {
							if (!old->hidden)
								AddSorted(old, i, alpha, true);
							old++;
						}
						while (inst != end && old != oldEnd && old->id == inst->id) {
							if (inst->hidden && !old->hidden)
								AddSorted(old, i, alpha, true);
							inst++;
							old++;
						}
					}
				}
			}
		}
		SetViewOffset(currentOffset);
		gCurrentViewOffs = currentOffset;
	} else {
		sInstance *inst = m_currentSectors.front()->passes[firstPass];
		for (int32 i = firstPass; i < lastPass; i++) {
			if (i < 6)
				SetupPass(i);
			sInstance *end = m_currentSectors.front()->passes[i + 1];
			if (i < 6) {
				for (; inst != end; inst++)
					if (!inst->hidden)
						RenderIfVisible(inst);
			} else {
				for (; inst != end; inst++)
					if (!inst->hidden)
						AddSorted(inst, i, 255, false);
			}
			RenderDynamics(i);
			FinishPass(i);
		}
		ResetPassState();
	}

	if (pass == 2) {
		gMaxSorted = Max(gMaxSorted, PC_ONLY((int32))(m_sortedEnd - m_sorted));
		_STL::sort(m_sorted, m_sortedEnd);
		int32 currentPass = -1;
		int32 alpha = -1;
		int32 old = false;
		for (sSortedInstance *sorted = m_sorted; sorted != m_sortedEnd; sorted++) {
			if (sorted->old != old) {
				old = sorted->old;
				REPLAY(if (levelResources) SetWholeCityResources(this, old ? levelResources : nil);)
				if (old)
					SetCurrentViewOffset(oldOffset);
				else {
					SetViewOffset(currentOffset);
					gCurrentViewOffs = currentOffset;
				}
			}
			if (sorted->alpha != alpha) {
				alpha = sorted->alpha;
				GetDisplayState()->material->SetAlpha(alpha);
			}
			if (sorted->pass != currentPass) {
				if (currentPass != -1)
					FinishPass(currentPass);
				currentPass = sorted->pass;
				SetupPass(currentPass);
				if (currentPass == 6)
					PS2AlphaFunc(GU_GEQUAL, 240, 255, true);
			}
			if (sorted->dynamic)
				RenderDynamic((sDynamicItem *)sorted->instance);
			else
				RenderInstance(sorted->instance, sorted->visible == 2);
		}
	}
#ifdef LCS_LIBRW
	if (levelResources) {
		SetWholeCityResources(this, levelResources);
		currentOffset = oldOffset;
	}
#endif
	PS2AlphaFunc(GU_GREATER, 16, 255, false);
	PS2WorldStreamDepthMask(false);
	PS2SetDepthOffset(m_depthOffset = 0.0f);
	SetViewOffset(currentOffset);
	gCurrentViewOffs = currentOffset;
	SetAmbient(255, 255, 255, 0, 0);
	GetDisplayState()->material->SetAlpha(255);
	Validate();
}

#ifndef LCS_LIBRW // fakersl/WorldModels.cpp
void
cWorldStream::RenderModel(sModelData *model, bool clip)
{
	sModelStrip *strip = model->strips;
	sModelStrip *end = strip + model->numStrips;
	uint8 *data = (uint8 *)strip + model->stripsSize;

	while (strip != end) {
		if (clip) {
			RslV4 bound[2];
			bound[0].x = strip->boundMin[0];
			bound[0].y = strip->boundMin[1];
			bound[0].z = strip->boundMin[2];
			bound[1].x = strip->boundMax[0];
			bound[1].y = strip->boundMax[1];
			bound[1].z = strip->boundMax[2];
			ScaleV4(&bound[0], 1.0f / 32768.0f);
			ScaleV4(&bound[1], 1.0f / 32768.0f);
			bound[0].w = 1.0f;
			bound[1].w = 1.0f;
			int32 visible = TestBound(bound, 1);
			if (visible == 0) {
				data += strip->GetSize();
				strip++;
				continue;
			}
			SetClipping(visible == 2);
		}
		uint32 texId = strip->texture;
		if (texId != 0xFFFF && m_level->resources[texId].data) {
			sResource *resource = &m_level->resources[texId];
			cGSDevice *device = &gGSDevice;
			device->SetShaderConstantArrayVec4F(strip->unk_8);
			if (resource->allocation) {
				C_Texture *texture = (C_Texture *)resource->data;
				device->Flush();
				device->SetWrap(texture->GetWrapU(), texture->GetWrapV());
				float u = HalfToFloat(strip->uvScale[0]) * 2.0f;
				float v = HalfToFloat(strip->uvScale[1]) * 2.0f;
				SetTextureScale(u, v);
				gDisplayList.AddCall(resource->allocation);
				ClearDirty(128);
				SetTextureMipmaps(0, ((C_Texture *)resource->data)->GetNumMipmaps());
			} else {
				SetDirty(128);
				ResetGSState();
				device->Flush();
				C_Texture *texture = (C_Texture *)resource->data;
				device->SetWrap(texture->GetWrapU(), texture->GetWrapV());
				float u = HalfToFloat(strip->uvScale[0]) * 2.0f;
				float v = HalfToFloat(strip->uvScale[1]) * 2.0f;
				SetTextureScale(u, v);
				uint8 *start = gDisplayList.m_current;
				SetTexture(texture, 1.0f);
				FlushGSRegisters();
				uint8 *listEnd = gDisplayList.EndCall();
				uint32 size = listEnd - start + 16;
				resource->allocation = cMainMemoryManager::Instance()->Allocate(size);
				m_memoryUsed += cMainMemoryManager::Instance()->GetBlockSize(resource->allocation);
				memcpy(resource->allocation, start, size);
			}
		} else
			SetTexture(nil, 1.0f);
		DrawStrip(data, strip->GetSize() >> 4);
		data += strip->GetSize();
		strip++;
	}
	if (clip)
		SetClipping(false);
}

void
cWorldStream::RenderInstance(sInstance *instance, bool clip)
{
	sResource *resource = m_level->GetResource(instance->resource);
	sModelData *model = (sModelData *)resource->data;
	FlushState();
	if (resource->allocation == nil) {
		gGSDevice.Flush();
		SetDirty(160);
		ResetGSState();
		uint8 *start = gDisplayList.m_current;
		RenderModel((sModelData *)resource->data, false);
		uint8 *listEnd = gDisplayList.EndCall();
		int32 size = listEnd - start + 16;
		resource->allocation = cMainMemoryManager::Instance()->Allocate(size);
		m_memoryUsed += cMainMemoryManager::Instance()->GetBlockSize(resource->allocation);
		memcpy(resource->allocation, start, size);
		gDisplayList.m_current += (1 - size / 16) * 16;
	}
	SetWorldMatrix(instance->matrix ? instance->matrix : (RslMatrix *)instance->ownMatrix);
	if (clip) {
		RslV4 bound[2];
		bound[0].x = -1.0f;
		bound[0].y = -1.0f;
		bound[0].z = -1.0f;
		bound[0].w = 1.0f;
		bound[1].x = 1.0f;
		bound[1].y = 1.0f;
		bound[1].z = 1.0f;
		bound[1].w = 1.0f;
		int32 visible = TestBound(bound, 1);
		if (visible == 0)
			return;
		if (visible == 2) {
			RenderModel(model, true);
			return;
		}
	}
	if (CDraw::ms_fFOV < 60.0f)
		RenderModel(model, false);
	else {
		CallDisplayList(resource->allocation);
		gGSDevice.Flush();
		SetDirty(160);
		ResetGSState();
	}
}
#endif

void
cWorldStream::Validate()
{
}

void
cWorldStream::PollStreaming(bool wait)
{
	uint32 bits;
	int32 result;

	if (!wait) {
		result = sceKernelPollEventFlag(m_eventFlag, 3, 8, &bits);
		if (result == -1)
			return;
	} else {
		DebugPrintf("PollStreaming blocking\n");
		while (true) {
			if (m_request && !CdStreamGetStatus(4))
				cWorldStream::Instance()->StreamingCallback(m_request);
			CdStreamUpdate();
			if (m_numStreamedSectors == 0 && m_numQueued == 0) {
				DebugPrintf("PollStreaming exit due to sleep mode in loop\n");
				sceKernelSetEventFlag(m_eventFlag, 2);
			}
			result = sceKernelPollEventFlag(m_eventFlag, 3, 8, &bits);
			if (result != -1)
				break;
			DelayThread(1000);
		}
		DebugPrintf("PollStreaming exit: err 0x%08x result %i\n", result, bits);
	}
	Validate();
	sceKernelClearEventFlag(m_eventFlag, 0);
	if (IsCancelled() || result != 0 || bits & 2) {
		DebugPrintf("PollStreaming error: %x %x\n", result, bits);
		m_numQueued = 0;
		m_numStreamedSectors = 0;
		m_streamHeight = 0.0f;
		m_streamPosition = m_streamBuffer;
		UpdateBlips();
	} else
		SwapInStreamingBuffer();
}

void
cWorldStream::SwapInStreamingBuffer()
{
	Validate();
	for (int32 i = 0; i < m_numRadarLoaded; i++) {
		CStreaming::ConvertTextureBufferChunk(
			(uint8 *)m_radarLoaded[i], gRadarTexListIds[((base::sChunkHeader *)m_radarLoaded[i])->shrink], false);
		m_radarLoaded[i] = nil;
	}
	m_numRadarLoaded = 0;
	_STL::swap(m_nextData, m_streamBuffer);
	m_streamPosition = m_streamBuffer;
	m_numQueued = 0;
	_STL::vector<sSector *> sectors(m_streamedSectors, m_streamedSectors + m_numStreamedSectors);
	_STL::copy(m_nextSectors.begin(), m_nextSectors.end(), m_streamedSectors);
	m_numStreamedSectors = m_nextSectors.size();
	_STL::swap(sectors, m_nextSectors);
	_STL::swap(m_nextHeight, m_streamHeight);
	_STL::swap(m_nextX, m_streamX);
	_STL::swap(m_nextY, m_streamY);
	_STL::swap(m_nextNumLists, m_streamNumLists);
	_STL::swap(m_nextLoaded, m_streamLoaded);
	UpdateBlips();
	Validate();
}

void
StreamingCallbackWrapper(cUmdRequest *request)
{
	cWorldStream::Instance()->StreamingCallback(request);
}

void
cWorldStream::Stream(base::sChunkHeader *header)
{
	if (header == nil) {
		DebugPrintf("NULL SECTOR -I CANT STREAM THIS!\n");
		CleanupRadarSections();
		return;
	}
	DebugPrintf("%x cWorldStream::Stream %p\n", sceKernelGetThreadId(), header);
	if (m_cancel) {
		DebugPrintf("cWorldStream::Stream CANCELLED\n");
		return;
	}
	AcquireLock();
	if (m_request) {
		DebugPrintf("ERROR! cWorldStream trying to stream two things at once!!");
		PollStreaming(true);
	}
	sceKernelClearEventFlag(m_eventFlag, 0);
	sceKernelSetEventFlag(m_eventFlag, 4);
	mpHeader = header;
	mStreamSector = header->globalTab;
	mStreamSectorLen = (int32)(header->fileSize + CDSTREAM_SECTOR_SIZE - 1) & ~(CDSTREAM_SECTOR_SIZE - 1);
	CdFileSeek(m_file, mStreamSector, 0);
	if (header->ident == CHUNK_TEXLIST) {
		m_numRadarToLoad--;
		m_streamPosition = m_radarBuffers[m_numRadarToLoad];
		m_radarBuffers[m_numRadarToLoad] = nil;
		*(base::sChunkHeader *)m_streamPosition = *header;
		m_request = CdFileReadAsync(m_file, (base::sChunkHeader *)m_streamPosition + 1,
			mStreamSectorLen - sizeof(base::sChunkHeader), 500, StreamingCallbackWrapper);
	} else {
		m_streamedSectors[m_numStreamedSectors++] = (sSector *)m_streamPosition;
		m_streamPosition = (uint8 *)m_streamPosition + (mpHeader->dataSize + 15 & ~15);
		m_request = CdFileReadAsync(
			m_file, m_streamedSectors[m_numStreamedSectors - 1], mStreamSectorLen, 500, StreamingCallbackWrapper);
	}
	ReleaseLock();
	Validate();
}

void
cWorldStream::CleanupRadarSections()
{
	for (int32 i = 0; i < m_numRadarLoaded; i++) {
		cSmallHeap::msInstance.Free(m_radarLoaded[i]);
		m_radarLoaded[i] = nil;
	}
	m_numRadarLoaded = 0;
	for (int32 i = 0; i < m_numRadarToLoad; i++) {
		cSmallHeap::msInstance.Free(m_radarBuffers[i]);
		m_radarBuffers[i] = nil;
	}
	m_numRadarToLoad = 0;
}

void
cWorldStream::CancelStreaming(bool removeOld)
{
	Validate();
	if (removeOld) {
		if (m_nextNumLists || m_currentNumLists)
			gpuFlush();
		m_currentNumLists = 0;
		m_nextNumLists = 0;
		if (mFade) {
			RemoveOldSectorModels();
			FreeDeletedModels();
		}
		DebugPrintf("=CancelStreaming RESETTING mFade\n");
		mFade = 0;
	}
	Validate();
	if (!IsStreamingComplete()) {
		DebugPrintf("--Calling UmdCancel\n");
		AcquireLock();
		m_cancel = true;
		UmdCancel(m_request);
		ReleaseLock();
		DebugPrintf("--Calling UmdWait\n");
		PollStreaming(true);
		DebugPrintf("--Cancelled ok\n");
		m_cancel = false;
		if (mpHeader && mpHeader->ident == CHUNK_TEXLIST) {
			if (cSmallHeap::msInstance.IsOutside(mpHeader))
				DebugPrintf("radar memory cockup\n");
			else
				cSmallHeap::msInstance.Free(m_streamPosition);
		}
	}
	Validate();
	CleanupRadarSections();
	mpHeader = nil;
	m_numQueued = 0;
	m_numStreamedSectors = 0;
	m_streamHeight = 0.0f;
	m_streamPosition = m_streamBuffer;
	sceKernelClearEventFlag(m_eventFlag, 0);
}

void
cWorldStream::AcquireLock()
{
	int32 error = sceKernelWaitSema(m_semaphore, 1, nil);
	if (error < 0)
		DebugPrintf("cUmdStream::AcquireLock error %x\n", error);
}

void
cWorldStream::ReleaseLock()
{
	int32 error = sceKernelSignalSema(m_semaphore, 1);
	if (error < 0)
		DebugPrintf("cUmdStream::ReleaseLock error %x\n", error);
}

void
cWorldStream::SignalError()
{
	sceKernelSetEventFlag(m_eventFlag, 2);
}

void
cWorldStream::SignalComplete()
{
	sceKernelSetEventFlag(m_eventFlag, 1);
}

void
cWorldStream::StreamingCallback(cUmdRequest *request)
{
	int32 result = -1;

	UmdWait(request, &result);
	m_request = nil;
	if (m_cancel) {
		SignalError();
		return;
	}
	base::sChunkHeader *header = mpHeader;
	if (header == nil) {
		DebugPrintf("StreamingCallback: mpHeader is NULL!\n");
		SignalError();
		return;
	}
	int32 expected = mStreamSectorLen;
	if (header->ident == CHUNK_TEXLIST)
		expected -= sizeof(base::sChunkHeader);
	if (result < expected) {
		DebugPrintf("StreamingCallback: Error %x expected %x\n", result, expected);
		SignalError();
		return;
	}
	if (header->ident == CHUNK_TEXLIST) {
		m_radarLoaded[m_numRadarLoaded++] = m_streamPosition;
		m_streamPosition = nil;
	} else {
		if (m_numStreamedSectors == 0) {
			DebugPrintf("cWorldStream::StreamingCallback : !mStreamSectorLen :(\n");
			return;
		}
		base::cRelocatableChunk chunk(header->ident, header->shrink);
		chunk.m_data = m_streamedSectors[m_numStreamedSectors - 1];
		chunk.Fixup(*header, chunk.m_data);
#ifdef LCS_64
		if (chunk.m_data)
			m_streamedSectors[m_numStreamedSectors - 1] =
				MakeSectorObjects(*header, chunk.m_data, m_numStreamedSectors > 1);
#endif
		if (chunk.m_data == nil) {
			SignalError();
			return;
		}
		Validate();
		if (m_numStreamedSectors == 1)
			QueueBuildingSwaps();
		Validate();
	}
	mpHeader = nil;
	Validate();
	if (m_numQueued) {
		m_numQueued--;
		Stream(m_queue[m_numQueued]);
		if (m_request == nil) {
			DebugPrintf("StreamingCallback: ABORTING CANCELLED STREAM REQUEST\n");
			SignalError();
		}
	} else
		SignalComplete();
	Validate();
}

bool
cWorldStream::IsStreamingComplete() const
{
	uint32 bits;

	int32 result = sceKernelPollEventFlag(m_eventFlag, 4, 0, &bits);
	return result == -1 && m_request == nil;
}

void *
cWorldStream::GrabFrontendMemory()
{
	CancelStreaming(false);
	DebugPrintf("*GRABBED FRONTEND MEMORY\n");
	return m_streamBuffer;
}

const sDynamic *
cWorldStream::HasInstanceOfModel(int32 id, int32 damaged)
{
	const sDynamic *first = m_level->dynamics;
	int32 len = m_level->numDynamics;
	while (len > 0) {
		int32 half = len / 2;
		const sDynamic *mid = first + half;
		if ((mid->model == id && mid->damaged < damaged) || mid->model < id) {
			first = mid + 1;
			len += -1 - half;
		} else
			len = half;
	}
	return first->model == id && first->damaged == damaged ? first : nil;
}

REPLAY(static struct {
	const CMatrix *thing;
	const sDynamic *dynamic;
} gDynamicThings[WORLDSTREAM_NUM_DYNAMICS];) // whose matrix it is

void
cWorldStream::RenderDynamic(sDynamicItem *item)
{
	if (m_level->GetResource(item->resource)->data) {
		sInstance instance;
		instance.resource = item->resource;
		instance.matrix = (RslMatrix *)item->matrix;
		REPLAY(ReplayMover(gDynamicThings[item - m_dynamics].thing, item->matrix,
			&gDynamicThings[item - m_dynamics].dynamic->centre.x, &gDynamicThings[item - m_dynamics].dynamic->scale.x);)
		RenderInstance(&instance, item->visible == 2);
		REPLAY(ReplayMover(nil, nil, nil, nil);)
	}
}

void
cWorldStream::ClearDynamics()
{
	_STL::fill(m_dynamicLists, m_dynamicLists + WORLDSTREAM_NUM_PASSES, -1);
	m_numDynamics = 0;
}

void
MakePs2DynamicMatrix(float *out, const CMatrix &matrix, const RslV3 &scale, const RslV3 &centre)
{
	CVector offset = Multiply3x3(matrix, centre) + gCurrentViewOffs;
	*out++ = matrix.rx * scale.x;
	*out++ = matrix.ry * scale.x;
	*out++ = matrix.rz * scale.x;
	*out++ = 0.0f;
	*out++ = matrix.fx * scale.y;
	*out++ = matrix.fy * scale.y;
	*out++ = matrix.fz * scale.y;
	*out++ = 0.0f;
	*out++ = matrix.ux * scale.z;
	*out++ = matrix.uy * scale.z;
	*out++ = matrix.uz * scale.z;
	*out++ = 0.0f;
	*out++ = matrix.px + offset.x;
	*out++ = matrix.py + offset.y;
	*out++ = matrix.pz + offset.z;
	*out++ = 1.0f;
}

void
cWorldStream::AddDynamic(const sDynamic *dynamic, const CMatrix *matrix)
{
	if (m_numDynamics >= WORLDSTREAM_NUM_DYNAMICS) {
		DebugPrintf("TOO MANY DYNAMICS\n");
		return;
	}
	float dist = (matrix->GetPosition() - TheCamera.GetPosition()).MagnitudeSqr();
	if (dist > SQR(100.0f))
		return;
	sDynamicItem *item = &m_dynamics[m_numDynamics];
	item->resource = dynamic->resource;
	item->visible = GetCurrentVisibility();
	gDisplayList.m_end -= 1024;
	item->matrix = (float *)gDisplayList.m_end;
	MakePs2DynamicMatrix(item->matrix, *matrix, dynamic->scale, dynamic->centre);
	REPLAY(gDynamicThings[m_numDynamics].thing = matrix; gDynamicThings[m_numDynamics].dynamic = dynamic;)
	item->next = m_dynamicLists[dynamic->pass];
	m_dynamicLists[dynamic->pass] = m_numDynamics++;
	if (dynamic->pass == 6)
		item->dist = sqrtf(dist);
	else if (dynamic->resource2 != 0 && m_numDynamics < WORLDSTREAM_NUM_DYNAMICS) {
		float distance = sqrtf(dist);
		sDynamicItem *item2 = &m_dynamics[m_numDynamics];
		REPLAY(gDynamicThings[m_numDynamics].thing = matrix; gDynamicThings[m_numDynamics].dynamic = dynamic;)
		item2->resource = dynamic->resource2;
		item2->visible = item->visible;
		item2->matrix = item->matrix;
		item2->next = m_dynamicLists[6];
		item->dist = distance;
		m_dynamicLists[6] = m_numDynamics++;
	}
}

int32
cVolatileRam::IsLocked()
{
	return m_locked;
} // 0x205558

uint32 gLvzOffsets[5]; // 0x42AFD8
uint32 gLvzSizes[5]; // 0x42AFF0
uint32 gImgOffsets[5]; // 0x42B008
uint32 gImgSizes[5]; // 0x42B020
