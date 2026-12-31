// DiscObjects.h : the files of the disc hold objects as they lie in the memory of the PS2, with pointers of 32 bits.
// The 64-bit program makes objects of its own from them, member by member (the table is DiscLayouts.cpp, made by
// tools64/layouts.sh from the debug information of both programs). What has no pointers in it stays in the chunk. The
// 32-bit program uses the objects of the file where they are, as the original does. Names ours.
#pragma once
#ifdef LCS_64
#include "types.h"
#include "chunk.h"
#include "DiscTypes.h"
#include <map>
#include <vector>

enum eDiscMember { DISC_BYTES, DISC_NUMBER, DISC_STRUCT, DISC_POINTER, DISC_VTABLE }; // NUMBER: 4 bytes there, 8 here
struct sDiscMember {
	uint32 disc, native;
	uint8 kind;
	int16 type;
	int32 num;
}; // num: of BYTES the size, otherwise of elements
struct sDiscType {
	const char *name;
	uint32 discSize, nativeSize;
	const sDiscMember *members;
	int32 numMembers;
};
extern const sDiscType gDiscTypes[];

class cDiscObjects {
public:
	cDiscObjects(void *chunk,
		const char *name); // with its header, after cRelocatableChunk::Fixup and before its relocations are released
	cDiscObjects(const base::sChunkHeader &header, void *data, const char *name); // the header is somewhere else
	~cDiscObjects();
	// objects that lie one behind the other. The members that are no pointers are there at once, the pointers after
	// Finish()
	void *Array(uint32 address, eDiscType type, int32 num,
		eDiscType element = DISC_RAW); // element: what DISC_POINTERS point to
	void *Root(eDiscType type) { return Array(Address(m_data + sizeof(base::sChunkHeader)), type, 1); }
	uint32 At(const void *pointer) const; // the address that the file has for a pointer in one of the objects made
	// Array() for a pointer in an object that is made already
	template<class T> T *Of(T *const &pointer, eDiscType type, int32 num, eDiscType element = DISC_RAW)
	{
		return (T *)Array(At(&pointer), type, num, element);
	}
	uint8 *Allocate(uint32 size); // set to 0; belongs to the objects
	void Finish();  // sets the pointers. A pointer to something that was not made yet makes one object of its type
	void *TakeMemory(); // the objects belong to the caller now: FreeMemory
	static void FreeMemory(void *memory);
	int32 NumUnused(bool print = true); // pointers in the file that nobody has asked for: a type or a length is wrong
	bool IsUsed() const { return m_memory != nil; }
	// The blocks of the streaming heap move (DefragmentHeap) and the pointers in our objects would not follow. So the
	// objects point into a copy of the chunk, which goes with them; the block stays as long as in the original, because
	// the room in that heap decides what is loaded and thrown out. The copy lies in the main heap, after Fixup
	static void *CopyChunk(const void *chunk);
	static uint32 Address(const void *p); // as Fixup writes it, FromDisc() is the way back
private:
	struct sArray {
		uint32 address, size;
		uint8 *native;
		int16 type, element;
		int32 num;
	};
	std::map<uint32, sArray> m_arrays;
	std::map<std::pair<uint32, int32>, void *>
		m_ends; // where the arrays end, by address and type: sSector::passes points there
	std::vector<uint32> m_queue;
	std::vector<bool> m_isPointer, m_used; // for each word of the chunk
	const char *m_name;
	uint8 *m_data;
	uint32 m_size;
	void *m_memory;
	uint8 *m_free, *m_end;
	const sArray *Find(uint32 address) const;
	void Copy(const uint8 *from, uint8 *to, const sDiscType &type);
	void Pointers(const uint8 *from, uint8 *to, const sDiscType &type);
	void *Pointer(const uint8 *at, int32 type);
	void Start(const base::sChunkHeader &header);
	void *Inside(const sArray &array, uint32 address);
	int32 ClassOf(uint32 address);
};
#endif
