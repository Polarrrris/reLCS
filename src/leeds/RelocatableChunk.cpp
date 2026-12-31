// base::cRelocatableChunk, base::cRelocatableChunkClassInfo (0x22c3f8-0x22c6d0): resource files with pointers
#include "types.h"
#include "chunk.h"
#include "heap.h"
#ifdef LCS_64
#include "../rw/DiscObjects.h"
#include "../fakersl/native.h"
#endif

namespace base {

uint32 CalcHashKey(const char *name);

// An instance of each class whose objects are stored in chunks, so that the virtual tables can be filled in
class cRelocatableChunkClassInfo {
public:
	uint32 m_hash; // 0x0
	const int32 *m_vtable; // 0x4, where the virtual table stands in the instance
	int32 m_vtableOffset; // 0x8, plus 4
	cRelocatableChunkClassInfo(const char *name, const void *instance, int32 size);
};
extern cRelocatableChunkClassInfo *gChunkClasses[]; // 0x42CC40, name ours
int32 gNumChunkClasses = 0; // 0x3D5934, name ours
int32 gNumChunkFunctions = 0; // 0x3D5938, name ours
extern void *gChunkFunctions[]; // 0x42CCC0, name ours

cRelocatableChunkClassInfo::cRelocatableChunkClassInfo(const char *name, const void *instance, int32 size)
{
	m_hash = CalcHashKey(name);
	m_vtable = (const int32 *)instance;
	m_vtableOffset = size;
	gChunkClasses[gNumChunkClasses++] = this;
#ifndef LCS_PC
	// the pointer to the virtual table is behind the data of the base class, perhaps with padding (0) behind it
	m_vtable = (const int32 *)((const uint8 *)m_vtable + m_vtableOffset);
	m_vtable--;
	uint32 i = 0;
	while (i < 3 && *m_vtable == 0) {
		m_vtableOffset -= 4; // as in the original: the pointer is moved once more here
		m_vtable--;
		i++;
	}
#else
	m_vtableOffset -= 4; // the place in the file; here the pointer is the first word of the object (g++ ABI)
#endif
}

void
cRelocatableChunk::ReleaseRelocations(sChunkHeader *header)
{
	cMainMemoryManager::Instance()->Realloc(header, header->dataSize, false);
} // 0x22C698

void
RegisterRelocatableChunkFunc(const void *func)
{
	gChunkFunctions[gNumChunkFunctions++] = (void *)func;
} // 0x22C4B8

void *
cRelocatableChunk::Fixup(void *chunk, bool release)
{
	Fixup(chunk);
	if (release)
		ReleaseRelocations((sChunkHeader *)chunk);
	return (sChunkHeader *)chunk + 1;
}

void
cRelocatableChunk::Fixup(void *chunk)
{
	Fixup(*(sChunkHeader *)chunk, (sChunkHeader *)chunk + 1);
}

#ifdef LCS_64
// The pointers stay in their 32 bits: FromDisc() makes addresses of them. Objects are made by cDiscObjects
// (rw/DiscObjects.cpp), which looks for the classes itself
void
cRelocatableChunk::Fixup(const sChunkHeader &header, void *data)
{
	uint8 *base = (uint8 *)data - sizeof(sChunkHeader);
	const uint32 *relocs = (const uint32 *)(base + header.relocTab);
	for (const uint32 *p = relocs; p != relocs + header.numRelocs; p++)
		*(uint32 *)(base + *p) += cDiscObjects::Address(base);

	const uint32 *funcs = (const uint32 *)(base + header.globalTab) + header.numClasses;
	for (const uint32 *p = funcs; p != funcs + header.numFuncs; p++)
		++*(uint32 *)FromDisc(*p); // the number of the function, see FunctionFromDisc; 0: none
}

void *
GetChunkFunction(uint32 number)
{
	return number - 1 < (uint32)gNumChunkFunctions ? gChunkFunctions[number - 1] : nil;
} // the groups of the 3d markers have a number without meaning there

const void *
GetChunkClassTable(uint32 hash)
{
	for (int32 i = 0; i < gNumChunkClasses; i++)
		if (gChunkClasses[i]->m_hash == hash)
			return *(const void *const *)gChunkClasses[i]->m_vtable;
	DebugPrintf("CHUNK: UNKNOWN CLASS %x\n", hash);
	return nil;
}
#else
void
cRelocatableChunk::Fixup(const sChunkHeader &header, void *data)
{
	int32 base = (int32)data - sizeof(sChunkHeader); // offsets count from the header
	int32 *relocs = (int32 *)(base + header.relocTab);
	for (int32 *p = relocs; p != relocs + header.numRelocs; p++) {
		int32 *ptr = (int32 *)(base + *p);
		*ptr = base + *ptr;
	}

	int32 *classes = (int32 *)(base + header.globalTab);
	for (int32 *p = classes; p != classes + header.numClasses; p++) {
		uint32 hash = *(uint32 *)*p;
		cRelocatableChunkClassInfo **info;
		for (info = gChunkClasses; (*info)->m_hash != hash; info++)
			;
		uint32 *q = (uint32 *)*p;
#ifdef LCS_PC
		// the file has the pointer behind the members of the base class (q), g++ wants it before them: these members
		// move up by one word
		uint8 *object = (uint8 *)q - (*info)->m_vtableOffset;
		__builtin_memmove(object + 4, object, (*info)->m_vtableOffset);
		q = (uint32 *)object;
#endif
		*q = *(*info)->m_vtable;
	}

	int32 *funcs = classes + header.numClasses;
	for (int32 *p = funcs; p != funcs + header.numFuncs; p++)
		*(void **)*p = gChunkFunctions[*(int32 *)*p];
}
#endif

}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
base::cRelocatableChunkClassInfo *base::gChunkClasses[32]; // 0x42CC40
void *base::gChunkFunctions[64]; // 0x42CCC0

//! GUESS: an object of which only the constructor is left: it sets one byte to 0
struct sUnk3D98D8 {
	uint8 unk_0;
	sUnk3D98D8() { unk_0 = 0; }
} gUnk3D98D8;
