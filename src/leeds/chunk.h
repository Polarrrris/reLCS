// Relocatable resource chunks (new in LCS)
#pragma once
#include "types.h"
namespace base {
struct sChunkHeader { // 0x20 bytes, the data follows
	uint32 ident; // 0x00
	uint32 shrink; // 0x04
	uint32 fileSize; // 0x08, header included
	uint32 dataSize; // 0x0C
	uint32 relocTab; // 0x10, offset of a table of offsets of pointers
	uint32 numRelocs; // 0x14
	uint32 globalTab; // 0x18
	uint16 numClasses, numFuncs; // 0x1C
};
class cRelocatableChunk {
public:
	uint32 m_ident; // 0x0
	uint32 unk_4;
	void *m_data; // 0x8
	cRelocatableChunk(uint32 ident, uint32 shrunk = 0)
	{
		m_ident = ident;
		unk_4 = shrunk;
	}
	cRelocatableChunk(const sChunkHeader &header)
	{
		m_ident = header.ident;
		unk_4 = header.shrink;
	}
	void *Fixup(void *chunk,
		bool shrunk); // 0x22C4E8 (the table takes it for a constructor), returns the data behind the header; name ours
	void Fixup(void *chunk);
	void ReleaseRelocations(sChunkHeader *header); // 0x22C698, name ours: gives back the memory behind the data
	void Fixup(const sChunkHeader &header, void *chunk);
	void *Load(void *chunk)
	{
		m_data = Fixup(chunk, false);
		return m_data;
	}
};
}
enum {
	CHUNK_LEVEL = 0x57524C44,
	CHUNK_MODEL = 0x6D646C,
	CHUNK_TEXLIST = 0x746578,
	CHUNK_ANIM = 0x616E696D,
	CHUNK_COLLISION = 0x636F6C32
}; // 'mdl', 'tex', 'anim', 'col2'	// names ours
extern const char gLevelName[]; // 3cefb0, "PS2", name ours: used by CStreaming
