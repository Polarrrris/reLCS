// TexListStore.cpp
#define ISLOWER_FUNCTION
#include "types.h"
extern "C" int islower(int c);
#include "texlist.h"
#include "pools.h"
#include "general.h"
#include "streaming.h"
#include "heap.h"
#include "chunk.h"
#ifdef LCS_LIBRW
#include "native.h"
#endif

#define TEXLISTSTORESIZE 1200
RslTexList *RslTexListGetCurrent();
void RslTexListSetCurrent(RslTexList *list);
RslTexList *RslTexListForAllTextures(const RslTexList *list, RslTexture *(*callback)(RslTexture *, void *), void *data);
RslTexture *RslTextureDestroyDispList(RslTexture *texture, void *data); // 0x3506A8, empty
extern "C" int strncasecmp(const char *a, const char *b, size_t n);

CPool<TexListDef, TexListDef> *CTexListStore::ms_pTexListPool = nil;
RslTexList *CTexListStore::ms_pStoredTexList = nil;
//! MAYBE: a helper of ours, whether the original had one is not known
static inline TexListDef *
GetTexListDef(int slot)
{
	return CTexListStore::ms_pTexListPool->GetSlot(slot);
} // name ours

void
CTexListStore::Initialise()
{
	if (ms_pTexListPool == nil)
		ms_pTexListPool = new CPool<TexListDef, TexListDef>(TEXLISTSTORESIZE, "TexList");
}

int
CTexListStore::AddTexListSlot(const char *name)
{
	TexListDef *def = ms_pTexListPool->New();
	def->texList = nil;
	def->refCount = 0;
	def->refCountGu = 0;
	strcpy(def->name, name);
	return ms_pTexListPool->GetJustIndex_NoFreeAssert(def);
}

const char *
CTexListStore::GetTexListName(int slot)
{
	return GetTexListDef(slot)->name;
}

int
CTexListStore::FindTexListSlot(const char *name)
{
	for (int32 i = 0; i < ms_pTexListPool->GetSize(); i++) {
		TexListDef *def = GetTexListDef(i);
		if (def && !CGeneral::faststricmp(name, def->name))
			return i;
	}
	return -1;
}

bool
CTexListStore::LoadTexList(int slot, void *data, void *)
{
	TexListDef *def = GetTexListDef(slot);
#ifndef LCS_LIBRW
	def->texList = (RslTexList *)data;
#else // `pc`: data is only the source; the block of the chunk is still the one that is counted, held and freed
	if (def->texList)
		RslTexListDestroy(def->texList);
	def->texList = data ? NativeTexList(data, (base::sChunkHeader *)data - 1) : nil;
	if (def->texList)
		CStreaming::RegisterPointer(&GetTexListPlugin(def->texList)->chunk, 3, true);
#endif
	if (strncasecmp(def->name, "radar", 5)) {
		def->refCount = 0;
		def->refCountGu = 0;
	}
	CStreaming::RegisterPointer(def, 3, true);
	return def->texList != nil;
}

void
CTexListStore::RemoveTexList(int slot, bool)
{
	TexListDef *def = GetTexListDef(slot);
	if (def->texList) {
		RslTexListForAllTextures(def->texList, RslTextureDestroyDispList, nil);
		CStreaming::UnregisterPointer(def, 3);
#ifndef LCS_LIBRW
		cSmallHeap::msInstance.Free((uint8 *)def->texList - sizeof(base::sChunkHeader));
#else
		CStreaming::UnregisterPointer(&GetTexListPlugin(def->texList)->chunk, 3);
		cSmallHeap::msInstance.Free(GetTexListPlugin(def->texList)->chunk);
		RslTexListDestroy(def->texList);
#endif
	}
	def->texList = nil;
	def->refCount = 0;
	def->refCountGu = 0;
}

void
CTexListStore::SetCurrentTexList(int slot)
{
	RslTexListSetCurrent(GetTexListDef(slot)->texList);
}

void
CTexListStore::PushCurrentTexList()
{
	ms_pStoredTexList = RslTexListGetCurrent();
}

void
CTexListStore::PopCurrentTexList()
{
	RslTexListSetCurrent(ms_pStoredTexList);
	ms_pStoredTexList = nil;
}

void
CTexListStore::AddRef(int slot)
{
	GetTexListDef(slot)->refCount++;
}

void
CTexListStore::AddRefEvenIfNotInMemory(int slot)
{
	GetTexListDef(slot)->refCount++;
}

void
CTexListStore::AddRefGu(int slot)
{
	TexListDef *def = GetTexListDef(slot);
	def->refCount++;
	if (def->refCountGu == 0) {
		if (def->texList) {
#ifndef LCS_LIBRW
			base::cMemoryBlock *block = (base::cMemoryBlock *)((uint8 *)def->texList -
				0x28); // the header of the chunk and that of the heap block
#else
			sMemoryBlock *block = (sMemoryBlock *)GetTexListPlugin(def->texList)->chunk - 1;
#endif
			block->flags &= ~MEMBLOCK_MOVABLE;
		}
	}
	def->refCountGu++;
}

void
CTexListStore::RemoveRef(int slot)
{
	if (--GetTexListDef(slot)->refCount <= 0)
		CStreaming::RemoveTexList(slot);
}

void
CTexListStore::RemoveRefGu(int slot)
{
	TexListDef *def = GetTexListDef(slot);
	def->refCount--;
	def->refCountGu--;
	if (def->refCountGu == 0) {
		if (def->texList) {
#ifndef LCS_LIBRW
			base::cMemoryBlock *block = (base::cMemoryBlock *)((uint8 *)def->texList - 0x28);
#else
			sMemoryBlock *block = (sMemoryBlock *)GetTexListPlugin(def->texList)->chunk - 1;
#endif
			block->flags |= MEMBLOCK_MOVABLE;
		}
	}
}

void
CTexListStore::RemoveRefWithoutDelete(int slot)
{
	GetTexListDef(slot)->refCount--;
}

int
CTexListStore::GetNumRefs(int slot)
{
	return GetTexListDef(slot)->refCount;
}

void
CTexListStore::Load(RslTexList *stored, CPool<TexListDef, TexListDef> *pool)
{
	ms_pTexListPool = pool;
	ms_pStoredTexList = stored;
	for (int32 i = 0; i < TEXLISTSTORESIZE; i++)
		if (GetTexListDef(i))
			GetTexListDef(i)->refCount = GetTexListDef(i)->texList != nil;
}
