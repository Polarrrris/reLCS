// What the two display lists use (0x31EAB0-0x31ED3C): a model or a texture list keeps its references and its place in
// memory until the GS has drawn the list. All names ours ("Gu" is the name of the PSP graphics library, in
// AddTexListRefGu)
#include "illegalcopy.h"
#include "modelinfo.h"
#include "texlist.h"
#include "heap.h"
#include "display.h"

#define END_OF_LIST ((CBaseModelInfo *)-1)

static CBaseModelInfo *gUsedModels[2] = { END_OF_LIST, END_OF_LIST }; // 0x3D8708
static int32 gNumUsedTexLists[2] = { 0, 0 }; // 0x3D8710
static int32 gUsedTexLists[2][16]; // 0x6333D0. No test for more than 16

//! MAYBE: a helper of ours, whether the original had one is not known
static inline base::cMemoryBlock *
GetBlock(void *p)
{
	return (base::cMemoryBlock *)((uint8 *)p - 8);
}

void
gpuAddReference(CBaseModelInfo *mi) // 0x31EAB0
{
	int32 list = gDisplayList.m_building;
	if (mi->m_chunk) {
		CBaseModelInfo **used = &mi->m_nextUsed[list];
		if (*used == nil) {
			mi->AddRef();
			mi->AddTexListRefGu();
			*used = gUsedModels[list];
			gUsedModels[list] = mi;
			GetBlock(mi->m_chunk)->flags &= ~MEMBLOCK_MOVABLE;
		}
	}
}

void
AddTexListRefForFrame(int32 slot) // 0x31EB48
{
	int32 list = gDisplayList.m_building;
	gUsedTexLists[list][gNumUsedTexLists[list]++] = slot;
	CTexListStore::AddRefGu(slot);
}

void
gpuReleaseReferences() // 0x31EBA0
{
	for (int32 list = 0; list < 2; list++)
		if (!gDisplayList.IsInUse(list)) {
			CBaseModelInfo *next;
			for (CBaseModelInfo *mi = gUsedModels[list]; mi != END_OF_LIST; mi = next) {
				next = mi->m_nextUsed[list];
				mi->m_nextUsed[list] = nil;
				if (mi->m_nextUsed[list ^ 1] == nil && mi->m_chunk)
					GetBlock(mi->m_chunk)->flags |= MEMBLOCK_MOVABLE;
				mi->RemoveRef();
				mi->RemoveTexListRefGu();
			}
			gUsedModels[list] = END_OF_LIST;
			for (int32 i = 0; i < gNumUsedTexLists[list]; i++)
				CTexListStore::RemoveRefGu(gUsedTexLists[list][i]);
			gNumUsedTexLists[list] = 0;
		}
}

void
gpuFlush() // 0x31ED18
{
	gDisplayList.WaitForDrawing();
	gpuReleaseReferences();
}
