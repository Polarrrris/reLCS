// cWorldStream: the models of the level resource (new in LCS). Class and function names from the symbol tables, the
// member names are ours except mFade, mpHeader, mStreamSectorLen (in its messages).
#pragma once
#include "display.h"
#include "volatilestate.h"
#include "types.h"
#include "game.h"
#include "matrix.h"
#include "chunk.h"
#include "stl.h"
#include "singleton.h"
struct cUmdRequest;
enum {
	WORLDSTREAM_SECTORS_Y = 46,
	WORLDSTREAM_NUM_PASSES = 7,
	WORLDSTREAM_NUM_SWAPS = 50,
	WORLDSTREAM_NUM_RADAR = 9,
	WORLDSTREAM_NUM_ANIMATED = 32,
	WORLDSTREAM_NUM_DYNAMICS = 300,
	WORLDSTREAM_NUM_SORTED = 1024,
	WORLDSTREAM_LEVEL_SIZE = 0x735000,
	WORLDSTREAM_BUFFER_SIZE = 0x159000
};
enum { SWAP_BY_TIME_ALWAYS = 0xFF, SWAP_BY_TIME = 0x80 }; // sTimeSwap::type; otherwise the index of a building swap

struct sResource {
	void *data;
	void *allocation;
}; // allocation: memory block, bit 31 is set for a moment while the used ones are marked
struct sResourceData {
	int32 id;
	void *data;
}; // a resource in the data of a sector
struct sModelStrip { // size 22 ok
	uint16 texture;  // 0x00, resource, 0xFFFF: none
	uint16 sizeBits; // 0x02, size of the data, bit 15 is something else
	uint16 uvScale[2]; // 0x04, half floats
	int16 unk_8;  // 0x08, argument of SetShaderConstantArrayVec4F
	int16 boundMin[3], boundMax[3]; // 0x0A, 32768 is 1.0
	uint32 GetSize() const { return sizeBits & 0x7FFF; }
};
struct sModelData {
	uint16 numStrips;
	uint16 stripsSize;
	sModelStrip strips[1];
}; // the display lists follow the strips
struct sDynamic { // size 0x30 ok: where a movable object of the level stands for the renderer
	RslV3 scale;  // 0x00
	uint16 model, resource; // 0x0C
	RslV3 centre;  // 0x10
	uint8 damaged;  // 0x1C, name ours: second key of the order
	uint8 pass;  // 0x1D
	uint16 resource2; // 0x1E, transparent part
	int32 unk_20[4]; // 0x20
};
struct sInstance { // size 0x50 ok
	union {
		uint16 idBits; // 0x00
		struct {
			uint32 id : 15;
			uint32 hidden : 1;
			uint32 resource : 16;
		};
	};
	uint16 bound[4]; // 0x04, half floats: centre and radius
	RslMatrix *matrix; // 0x0C, nil: the one that follows
	float ownMatrix[16]; // 0x10, a RslMatrix; the structure is only aligned to 4 bytes (lw/sw for the bits of the first
						 // word)
	uint16 GetId() const { return idBits & 0x7FFF; }
	inline float GetBound(int32 i) const; // name ours
};
struct sBuildingSwap {
	uint8 type;
	uint8 state;
	uint16 id;
}; // size 4 ok; type: index of the swap or start hour with SWAP_BY_TIME; id: instance or extra sector
struct sSector {
	sResourceData *resources; // 0x00
	uint16 numResources; // 0x04
	sInstance *passes[WORLDSTREAM_NUM_PASSES + 1]; // 0x08, the last one is the end
	uint16 numSwaps; // 0x28
	sBuildingSwap *swaps; // 0x2C
};
struct sSectorRow {
	base::sChunkHeader *sectors;
	int32 start;
};
struct sInterior {
	uint8 x, y;
	uint8 swap, state;
	uint16 sector;
}; // size 6 ok
struct sLevelData {
	sResource *resources; // 0x000
	sSectorRow rows[WORLDSTREAM_SECTORS_Y + 1]; // 0x004, the sectors of the next row are the end
	int32 numResources; // 0x17C
	RslV3 animatedCentres[WORLDSTREAM_NUM_ANIMATED]; // 0x180
	int32 numSwaps;
	sBuildingSwap *swaps; // 0x300
	int32 numDynamics;
	sDynamic *dynamics; // 0x308, sorted by model
	int32 numInteriors;
	sInterior *interiors; // 0x310
	int32 numRadarSections;
	base::sChunkHeader *radarSections; // 0x318

	sResource *GetResource(int32 i) { return resources + i; } // name ours
	base::sChunkHeader *GetSector(int32 x, int32 y)
	{ // name ours
		if ((uint32)y >= WORLDSTREAM_SECTORS_Y)
			return nil;
		sSectorRow *row = &rows[y];
		x -= row->start;
		if (x < 0)
			return nil;
		base::sChunkHeader *header = &row->sectors[x];
		return header < row[1].sectors ? header : nil;
	}
};
struct sAnimatedMatrix { // size 0xD0 ok: instances with an id below 32 can be moved
	CMatrix matrix; // 0x00
	union {
		struct {
			RslV3 centre;
			float radius;
		};
		RslV4 sphere;
	}; // 0x50
	RslV3 scale;
	float unk_6C; // 0x60
	CMatrix original; // 0x70
	int32 active; // 0xC0
	int32 changed; // 0xC4
	int32 unk_C8[2];
	sAnimatedMatrix() : active(0), changed(0) {}
};
struct sSortedInstance { // size 0x0C ok, filled by Render for the transparent passes; names ours
	float dist;
	sInstance *instance;
	uint32 visible : 4;
	uint8 pass : 4;
	uint8 alpha;
	uint8 old;
	uint8 dynamic; // 0x08; old: belongs to the sector that is faded out; dynamic: instance is a sDynamicItem
	bool operator<(const sSortedInstance &other) const { return dist > other.dist; }
};
struct sDynamicItem {
	float dist;
	uint16 next;
	uint16 resource;
	float *matrix;
	int32 visible;
}; // size 0x10 ok

class cWorldStream : public base::cSingleton<cWorldStream> {
public:
	cWorldStream();
	// 0x08 vtable; the destructor is made by the compiler
	uint32 m_levelSize; // 0x0C
	int32 m_currentLevel; // 0x10
	sLevelData *m_level; // 0x14, nil: no level loaded
	uint8 *m_levelBuffer; // 0x18
	void *m_oldBuffer; // 0x1C
	void *m_currentData; // 0x20
	_STL::vector<sSector *> m_currentSectors; // 0x24, the first one is the sector itself, the others are building swaps
	int32 m_currentX, m_currentY; // 0x34
	float m_currentHeight; // 0x3C, height the matrices of the instances are relative to: -gCurrentViewOffs.z when they
						   // were moved last
	int32 m_currentNumLists; // 0x40, display lists that use it
	int32 m_currentLoaded; // 0x44
	sInterior *m_interior; // 0x48
	int32 mFade; // 0x4C
	// m_next: the old sector while mFade is not 0
	void *m_nextData; // 0x50
	_STL::vector<sSector *> m_nextSectors; // 0x54, the first one is the sector itself, the others are building swaps
	int32 m_nextX, m_nextY; // 0x64
	float m_nextHeight; // 0x6C
	int32 m_nextNumLists; // 0x70, display lists that use it
	int32 m_nextLoaded; // 0x74
	_STL::vector<void *> m_deleted; // 0x78, models that are given up when the display lists are through
	void *m_streamBuffer; // 0x88
	void *m_streamPosition; // 0x8C
	sSector *m_streamedSectors[32]; // 0x90
	int32 m_numStreamedSectors; // 0x110
	int32 m_streamX, m_streamY; // 0x114
	float m_streamHeight; // 0x11C
	int32 m_streamNumLists; // 0x120
	int32 m_swapsRequested; // 0x124
	int32 m_sceneRequested; // 0x128
	int32 m_streamLoaded; // 0x12C
	int32 m_cancel; // 0x130
	int32 m_eventFlag, m_semaphore; // 0x134
	int32 m_file; // 0x13C
	cUmdRequest *m_request; // 0x140
	base::sChunkHeader *mpHeader; // 0x144
	int32 mStreamSector, mStreamSectorLen; // 0x148
	base::sChunkHeader *m_queue[48]; // 0x150
	int32 m_numQueued; // 0x210
	int32 m_swapStates[WORLDSTREAM_NUM_SWAPS]; // 0x214
	int32 m_numRadarToLoad;
	int32 m_radarToLoad[WORLDSTREAM_NUM_RADAR];
	void *m_radarBuffers[WORLDSTREAM_NUM_RADAR]; // 0x2DC
	int32 m_numRadarLoaded;
	void *m_radarLoaded[WORLDSTREAM_NUM_RADAR]; // 0x328
	uint8 unk_350[4];
	float m_depthOffset;
	int32 m_decal; // 0x354, set for the passes 0, 4 and 5; names ours
	int32 m_memoryUsed; // 0x35C
	sAnimatedMatrix m_animated[WORLDSTREAM_NUM_ANIMATED]; // 0x360
	int32 m_numDynamics; // 0x1D60
	sDynamicItem m_dynamics[WORLDSTREAM_NUM_DYNAMICS]; // 0x1D64
	uint16 m_dynamicLists[WORLDSTREAM_NUM_PASSES]; // 0x3024
	sSortedInstance *m_sorted; // 0x3034, WORLDSTREAM_NUM_SORTED
	sSortedInstance *m_sortedEnd; // 0x3038

	void Reset();
	void Suspend(eVolatileCallbackState state);
	void Init();
	void LoadLevel(eLevelName level);
	void LoadScene(const CVector &pos);
	void UpdateBlips();
	void FinishedList();
	bool RemoveAllModels(); // 0x1FE4E0, name ours
	void Update();
	void PrepareRadarStreaming();
	void RemoveOldSectorModels();
	void FreeDeletedModels(); // 0x1FF4B8, name ours (the table calls it sceKernelPollEventFlag)
	void DeleteOldSector();
	bool StreamBuildingSwaps();
	void CheckForInteriors(int32 swap);
	void SwapBuilding(int32 swap, int32 state);
	void QueueBuildingSwaps();
	void SwapToStreamedSector();
	void SetViewMatrix();
	void Render(int32 pass);
	void RenderModel(sModelData *model, bool clip); // 0x203270, names of these three ours
	void RenderInstance(sInstance *instance, bool clip); // 0x2035D8
	void RenderDynamic(sDynamicItem *item); // 0x204460
	// inline functions of Render, names ours
	sAnimatedMatrix *GetAnimated(int32 i);
	void SetDepthOffset(float offset);
	void SetDecal(bool on);
	void SetupPass(int32 pass);
	void FinishPass(int32 pass);
	void ResetPassState();
	void AddSorted(sInstance *instance, int32 pass, int32 alpha, bool old);
	void AddSorted(sDynamicItem *item);
	void RenderIfVisible(sInstance *instance);
	void RenderDynamics(int32 pass);
	void Validate();
	void PollStreaming(bool wait);
	void SwapInStreamingBuffer();
	void Stream(base::sChunkHeader *header);
	void CleanupRadarSections();
	void CancelStreaming(bool removeOld);
	void AcquireLock(); // 0x2040D8
	void ReleaseLock(); // 0x204118
	void SignalError();
	void SignalComplete();
	void StreamingCallback(cUmdRequest *request);
	bool IsStreamingComplete() const;
	void *GrabFrontendMemory();
	const sDynamic *HasInstanceOfModel(
		int32 id, int32 damaged); // 0x2043D0, name ours: nil if the model is not in the level data
	void ClearDynamics(); // 0x2044B8
	void AddDynamic(const sDynamic *dynamic, const CMatrix *matrix);

	// names of the inline functions are ours
	void QueueSector(base::sChunkHeader *header) { m_queue[m_numQueued++] = header; }
	bool IsCancelled() const { return m_cancel != 0; }
};
#define WorldStream (*cWorldStream::Instance())
