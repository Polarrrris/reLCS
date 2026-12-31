// The resource image (0x1045a8-0x104b80): GAME.DTZ holds the tables that Vice City reads from text files, with the
// pools and the paths
#include "illegalcopy.h"
#include "tostring.h"
#include "types.h"
#include "heap.h"
#include "chunk.h"
#include "cdfile.h"
#include "rsl.h"
#include "render.h"
#include "pools.h"
#include "pathfind.h"
#include "carctrl.h"
#include "zones.h"
#include "world.h"
#include "modelinfo.h"
#include "modelindices.h"
#include "texlist.h"
#include "tempcolmodels.h"
#include "objectdata.h"
#include "animation.h"
#include "streaming.h"
#include "pedtype.h"
#include "ZoneCull.h"
#include "waterlevel.h"
#include "handling.h"
#include "surface.h"
#include "timecycle.h"
#include "population.h"
#include "particle.h"
#include "weapon.h"
#include "3dmarkers.h"
#include "cutscenemgr.h"
#include "ferry.h"
#include "train.h"
#include "plane.h"
#include "frontend.h"
#include "font.h"
#include "colstore.h"

enum { RESOURCE_IMAGE_SIZE = 0x5DC000, CHUNK_GAME = 0x47544147 /* 'GTAG' */ };

const char gLevelName[] = "PS2"; // 0x3CEFB0, name ours

struct FightMove;
struct CPedAnimInfo;
#ifdef LCS_LIBRW
void NativeResourceImage(CPool<TexListDef, TexListDef> *texLists, CBaseModelInfo **models, uint32 numModels,
	C2dEffect *effects, uint32 numEffects, void *markers); // fakersl/NativeImage.cpp
#endif
struct sResourceImage { // all names ours
	CPathFind *paths;   // 0x00
	CPool<CBuilding> *buildingPool;  // 0x04
	CPool<CTreadable> *treadablePool; // 0x08
	CPool<CDummy> *dummyPool;  // 0x0C
	CPool<CEntryInfoNode> *entryInfoNodePool; // 0x10
	CCPtrNodePool *ptrNodePool;  // 0x14
	uint32 numModelInfos;   // 0x18
	CBaseModelInfo **modelInfos;  // 0x1C
	int32 (*carArrays)[CCarCtrl::MAX_CAR_MODELS_IN_ARRAY]; // 0x20
	int32 *totalNumOfCarsOfRating;  // 0x24
	CTheZones *zones;   // 0x28
	CSector *sectors;   // 0x2C
	CPtrList *bigBuildingsList;  // 0x30
	uint32 num2dEffects;   // 0x34
	C2dEffect *effects2d;   // 0x38
	CModelIndices *modelIndices;  // 0x3C
	CPool<TexListDef, TexListDef> *texListPool;  // 0x40
	RslTexList *texList;   // 0x44
	CPool<ColDef, ColDef> *colPool;   // 0x48
	bool4 onlyBoundingBoxes;   // 0x4C
	CTempColModels *tempColModels;  // 0x50
	CObjectInfo *objectInfo;  // 0x54
	void *vehicleModelInfo;   // 0x58: colours and so on
	CStreamingData *streaming;  // 0x5C
	CAnimManager::Data *animManager; // 0x60
	FightMove *fightMoves;   // 0x64
	CPedAnimInfo *pedAnimInfo;  // 0x68
	CPedType **pedTypes;   // 0x6C
	CPedStats **pedStats;   // 0x70
	int32 numCullZones;   // 0x74
	CAttributeZone *cullZones;  // 0x78
	void *occluders[2];   // 0x7C, the number first (stored as it is)
	CWaterLevel *waterLevel;  // 0x84
	cHandlingDataMgr *handling;  // 0x88
	float *adhesiveLimits;   // 0x8C
	CTimeCycle *timeCycle;   // 0x90, copied
	PedGroup *pedGroups;   // 0x94
	void *particleSystemMgr;  // 0x98
	CWeaponTables *weaponTables;  // 0x9C
	void *markers3d;   // 0xA0
	void *cutsceneMgr;   // 0xA4
	CFerryData *ferries;   // 0xA8
	CTrainData *trains;   // 0xAC
	CPlaneData *planes;   // 0xB0
	void *frontendTextures;   // 0xB4, compressed
	int32 fontTexListSize;   // 0xB8
	void *fontTexList;   // 0xBC, compressed
};

extern int32 gFontTexListSize; // 3d073c, in Font.cpp
extern bool gbInitialisingLanguage; // 3d5084, in Main.cpp
extern cParticleSystemMgr *gpParticleSystemMgr;
extern FightMove *tFightMoves;
int32 Inflate(void *dst, void *src, uint32 size);
// one line each: they set the pointer of their file
void SetVehicleModelInfoData(void *data); // 0x2B9B70
void SetAnimManagerData(CAnimManager::Data *data); // 0x1F72C8
void SetFightMoves(FightMove *moves); // 0x1C1560
void SetPedAnimInfo(CPedAnimInfo *info); // 0x3162F8
void SetPedTypes(CPedType **types); // 0x2E2A50
void SetPedStats(CPedStats **stats); // 0x2E2A70
void SetOccluders(void *a, void *b); // 0x275690
void SetWaterLevel(int32 unk, CWaterLevel *water); // 0x20D168
void SetWeaponTables(CWeaponTables *tables); // 0x34F2E0
void InitStreamingLists(); // 0x191548: the lists of the models in CStreaming::mspInst
#include "surface.h"

// The original copies the object as one block; our CVector has an operator=, which keeps the compiler from that
struct sTimeCycleCopy {
	uint8 data[sizeof(CTimeCycle)];
} __attribute__((aligned(16)));

void *gpResourceImage = nil; // 3cefc4, name ours

#ifdef LCS_64
#include "../rw/DiscObjects.h"
static void *gImageObjects;

// The objects of the image with pointers of 64 bits; tables without pointers are used where they lie in the memory of
// the file. The lengths are those of the pools and arrays in the file: an array that is too short or too long meets the
// next one or leaves pointers over (NumUnused)
static sResourceImage *
MakeImageObjects(void *memory)
{
	cDiscObjects disc(memory, "GAME.DTZ");
	sResourceImage *image = (sResourceImage *)disc.Root(DISC_sResourceImage);
#define POOL(member, type, element) \
	{ \
		CPool<element> *pool = (CPool<element> *)disc.Of(image->member, type, 1); \
		disc.Of(pool->m_entries, DISC_##element, pool->m_size); \
	}
	POOL(buildingPool, DISC_Pool_CBuilding, CBuilding)
	POOL(treadablePool, DISC_Pool_CTreadable, CTreadable)
	POOL(dummyPool, DISC_Pool_CDummy, CDummy)
	POOL(entryInfoNodePool, DISC_Pool_CEntryInfoNode, CEntryInfoNode)
	POOL(ptrNodePool, DISC_Pool_CPtrNode, CPtrNode)
	{
		CPool<TexListDef, TexListDef> *pool = disc.Of(image->texListPool, DISC_Pool_TexListDef, 1);
		disc.Of(pool->m_entries, DISC_TexListDef, pool->m_size);
	}
	{
		CPool<ColDef, ColDef> *pool = disc.Of(image->colPool, DISC_Pool_ColDef, 1);
		disc.Of(pool->m_entries, DISC_ColDef, pool->m_size);
	}
#undef POOL
	disc.Of(image->modelInfos, DISC_POINTERS, image->numModelInfos, DISC_MODEL);
	disc.Of(image->sectors, DISC_CSector, NUMSECTORS);
	disc.Of(image->bigBuildingsList, DISC_CPtrList,
		5); // one for each level and one more, CMovingThings::Init goes through all five
	disc.Of(image->pedTypes, DISC_POINTERS, NUM_PEDTYPES);
	disc.Of(image->pedStats, DISC_POINTERS, 42);
	disc.Of((void **&)image->markers3d, DISC_POINTERS, MARKERTYPE_CYLINDER + 1);
	disc.Array(disc.At(&image->tempColModels), DISC_CColModel, 2);
	disc.Array(disc.At(&image->particleSystemMgr), DISC_tParticleSystemData, 82);
	disc.Array(disc.At(&image->cutsceneMgr), DISC_CDirectory, 1);
	CTheZones *zones = disc.Of(image->zones, DISC_CTheZones, 1);
	disc.Of(zones->NavigationZoneArray, DISC_CZone, zones->TotalNumberOfNavigationZones);
	disc.Of(zones->InfoZoneArray, DISC_CZone, zones->TotalNumberOfInfoZones);
	disc.Of(zones->MapZoneArray, DISC_CZone, zones->TotalNumberOfMapZones);
	CAnimManager::Data *anims = disc.Of(image->animManager, DISC_CAnimManager_Data, 1);
	CAnimBlendTree *trees =
		disc.Of(anims->trees, DISC_CAnimBlendTree, 500); // there is room for so many, and for 60 blocks
	disc.Of(anims->animBlocks, DISC_CAnimBlock, 60);
	CAnimBlendAssocGroup *groups = disc.Of(anims->assocGroups, DISC_CAnimBlendAssocGroup, NUM_ANIM_ASSOC_GROUPS);
	for (int32 i = 0; i < anims->numAnimations; i++)
		if (disc.At(&trees[i].sequences))
			disc.Of(trees[i].sequences, DISC_CAnimBlendSequence, trees[i].numSequences);
	for (int32 i = 0; i < NUM_ANIM_ASSOC_GROUPS; i++)
		if (CAnimBlendAssociation *assocs =
				disc.Of(groups[i].assocList, DISC_CAnimBlendAssociation, groups[i].numAssociations))
			for (int32 j = 0; j < groups[i].numAssociations; j++)
				disc.Of(assocs[j].nodes, DISC_CAnimBlendNode, assocs[j].numNodes);
	disc.Finish();
	disc.NumUnused();
	gImageObjects = disc.TakeMemory();
	return image;
}
#endif

bool
LoadResourceImage()
{
	uint8 *memory = (uint8 *)cMainMemoryManager::Instance()->Allocate(RESOURCE_IMAGE_SIZE);
	gpResourceImage = memory;
	cUmdFile *file = UmdOpen("cdrom0:\\CHK\\PS2\\GAME.DTZ");
	// the packed file is read to the end of the memory for the unpacked one
	uint8 *packed = memory - (((UmdLength(file) + 15) & ~15) - RESOURCE_IMAGE_SIZE);
	UmdRead(file, packed, UmdLength(file));
	UmdClose(file);
	Inflate(memory, packed, RESOURCE_IMAGE_SIZE);

	base::cRelocatableChunk chunk(CHUNK_GAME, true);
#ifdef LCS_64
	chunk.Fixup(memory);
	sResourceImage *image = MakeImageObjects(memory);
	chunk.ReleaseRelocations((base::sChunkHeader *)memory);
#else
	sResourceImage *image = (sResourceImage *)chunk.Fixup(memory, true);
#endif
	chunk.m_data = image;
	if (image == nil) {
		DebugPrintf("Chunk pointer is NULL or unloaded! Failed to load Resource Image!\n");
		return false;
	}
#ifdef LCS_LIBRW
	NativeResourceImage(image->texListPool, image->modelInfos, image->numModelInfos, image->effects2d,
		image->num2dEffects, image->markers3d);
#endif
	gpThePaths = image->paths;
	CPools::ms_pBuildingPool = image->buildingPool;
	CPools::ms_pTreadablePool = image->treadablePool;
	CPools::ms_pDummyPool = image->dummyPool;
	CPools::ms_pEntryInfoNodePool = image->entryInfoNodePool;
	CPools::ms_pPtrNodePool = image->ptrNodePool;
	CCarCtrl::CarArrays = image->carArrays;
	CCarCtrl::TotalNumOfCarsOfRating = image->totalNumOfCarsOfRating;
	gpTheZones = image->zones;
	CWorld::ms_aSectors = image->sectors;
	CWorld::ms_bigBuildingsList = image->bigBuildingsList;
	CModelInfo::Load2dEffects(image->num2dEffects, image->effects2d);
	gpModelIndices = image->modelIndices;
	CTexListStore::Load(image->texList, image->texListPool);
	gpTempColModels = image->tempColModels;
	CColStore::Load(image->onlyBoundingBoxes, image->colPool);
	CObjectData::ms_aObjectInfo = image->objectInfo;
	SetVehicleModelInfoData(image->vehicleModelInfo);
	SetAnimManagerData(image->animManager);
	if (!gbInitialisingLanguage)
		CStreaming::Init(image->streaming);
	SetFightMoves(image->fightMoves);
	SetPedAnimInfo(image->pedAnimInfo);
	SetPedTypes(image->pedTypes);
	SetPedStats(image->pedStats);
	CCullZones::Init(image->numCullZones, image->cullZones);
	SetOccluders(image->occluders[0], image->occluders[1]);
	if (!gbInitialisingLanguage)
		SetWaterLevel(0, image->waterLevel);
	pmod_HandlingManager = image->handling;
	CSurfaceTable::ms_aAdhesiveLimitTable = image->adhesiveLimits;
	*(sTimeCycleCopy *)pTimeCycle = *(sTimeCycleCopy *)image->timeCycle;
	CPopulation::ms_pPedGroups = image->pedGroups;
	*(void **)&mod_ParticleSystemManager = image->particleSystemMgr;
	SetWeaponTables(image->weaponTables);
	C3dMarkers::Init(image->markers3d);
	CCutsceneMgr::Initialise(image->cutsceneMgr);
	CModelInfo::Load(image->numModelInfos, image->modelInfos);
	if (!gbInitialisingLanguage) {
		CFerry::Init(image->ferries);
		CTrain::Init(image->trains);
	}
	if (!gbInitialisingLanguage)
		CPlane::Init(image->planes);
	CMenuManager::ms_pCompressedTextures = image->frontendTextures;
	gFontTexListSize = image->fontTexListSize;
	CFont::mspCompressedTexList = image->fontTexList;
	if (!gbInitialisingLanguage)
		InitStreamingLists();
	CModelInfo::GetModelInfo(182)->SetAnimFile("van");
	CModelInfo::GetModelInfo(182)->ConvertAnimFileIndex();
	if (!gbInitialisingLanguage)
		CColStore::RemoveAllCollision();
	return true;
}

bool
UnloadResourceImage()
{
	void *image = gpResourceImage;
	if (image == nil)
		return false;
	cMainMemoryManager::Instance()->Free(image);
#ifdef LCS_64
	cDiscObjects::FreeMemory(gImageObjects);
	gImageObjects = nil;
#endif
	gpResourceImage = nil;
	return true;
}

RslElement *
PatchElementModelInfo(RslElement *element, void *)
{
	return element;
}

#ifndef LCS_LIBRW // `pc`: cNativeReader looks the names up when it makes the materials
// In a file of a model a material holds the names of its textures
void
PatchElementTextures(RslElement *element)
{
	RslGeometry *geometry = element->geometry;
	RslMaterialList *materials = &geometry->materials;
	if (geometry->privateFlags & 0x80)
		return;
	geometry->privateFlags |= 0x80;
	for (uint32 i = 0; i < materials->num; i++) {
		RslMatFX *fx = materials->materials[i]->matfx;
		if (fx && fx->texture)
			fx->texture = RslTextureRead((const char *)fx->texture, nil);
		const char *name = (const char *)materials->materials[i]->texture;
		if (name) {
			RslTexture *texture = RslTextureRead(name, nil);
			if (texture == nil)
				DebugPrintf("ERROR FINDING TEXTURE %s\n", name);
			materials->materials[i]->texture = texture;
		}
	}
}

void
PatchElementGroupTextures(RslElementGroup *group)
{
	RslLLLink *end = &group->elements.link;
	for (RslLLLink *link = end->next; link != end; link = link->next)
		PatchElementTextures((RslElement *)((uint8 *)link - 0x1C)); // RslElement::groupLink
}

#else
void
PatchElementTextures(RslElement *element)
{
}
void
PatchElementGroupTextures(RslElementGroup *group)
{
}
#endif

void
LoadResource(RslElement *element)
{
	PatchElementModelInfo(element, nil);
	PatchElementTextures(element);
}

void
LoadResource(RslElementGroup *group)
{
	RslElementGroupForAllElements(group, PatchElementModelInfo, nil);
	PatchElementGroupTextures(group);
}
