// native.h : chunks of the disc -> objects of librw (NativeModel.cpp, NativeTexture.cpp). Names ours.
// A chunk is only the source: when the objects are made nothing points into it any more. Its block stays in the heap of
// the streaming as long as in the original, because the sizes, the order and the gaps there decide what is loaded and
// thrown out; the contents are not used again.
#pragma once
#include "rsl.h"

// The objects that the original makes with new while the game runs (instances of models) lie in its main heap; those of
// librw do not. What is free in the heap decides what the streaming loads and throws out, so a block of the size of the
// original's object is taken for each: made and freed with it. Not for the objects made from a chunk: their place is
// the chunk
void *HeapPlace(uint32 size);
void FreeHeapPlace(void *place);
void ReserveHeapOfDisplay(); // what the original's library takes once, at the start
enum {
	NODE_PLACE = 0xB0,
	ELEMENT_PLACE = 0x34,
	GROUP_PLACE = 0x1C
}; // sizes of RslNode, RslElement, RslElementGroup of the original
extern int32 gLoadingChunk; // > 0: cNativeReader is at work

// An address in the data of a chunk: 32 bits in the file; cRelocatableChunk::Fixup has made an address in memory of it.
// In the 64-bit program it stays a number, counted from the beginning of the game's heap (rw/DiscObjects.cpp)
#ifdef LCS_64
const uint8 *FromDisc(uint32 address);
namespace base {
void *GetChunkFunction(uint32 number);
}
inline void *
FunctionFromDisc(uint32 number)
{
	return base::GetChunkFunction(number);
}
#else
inline void *
FunctionFromDisc(uint32 address)
{
	return (void *)(__UINTPTR_TYPE__)address;
}
inline const uint8 *
FromDisc(uint32 address)
{
	return (const uint8 *)(__UINTPTR_TYPE__)address;
}
#endif

struct sTexListPlugin {
	void *chunk;
}; // the block of the chunk that the list was made from, with its header
extern int32 gTexListPluginOffset;
inline sTexListPlugin *
GetTexListPlugin(const RslTexList *list)
{
	return PLUGINOFFSET(sTexListPlugin, list, gTexListPluginOffset);
}

// data: behind the header of the chunk, after cRelocatableChunk::Fixup
RslTexList *NativeTexList(const void *data, void *chunk, void (*callback)(const void *from, RslTexture *to) = nil);
RslRaster *NativeRaster(const void *pixels, uint32 flags); // C_Texture of the original: data and flags
void RslTexListDestroy(RslTexList *list);

// Models. The reader remembers what has been made already, so two pointers to one object of the chunk stay pointers to
// one object. The names of the textures are looked up in the current texture list (LoadResource in the original)
class cNativeReader {
public:
	cNativeReader(const void *data,
		RslTexture *(*findTexture)(
			const void *) = nil); // findTexture: the materials point to textures, not to names (NativeImage.cpp)
	~cNativeReader();
	RslElementGroup *Group(const void *group); // with its nodes, elements and tree
	RslElement *Element(const void *element); // alone, with its node
	RslMaterial *Material(const void *material); // nil if no element used it
private:
	struct sEntry {
		const void *from;
		void *to;
	};
	sEntry *m_entries;
	int32 m_num, m_space;
	const uint8 *m_data;
	RslTexture *(*m_findTexture)(const void *);
	RslTexture *Texture(const uint8 *texture);
	void *Find(const void *from);
	void Add(const void *from, void *to);
	RslNode *Node(const uint8 *node);
	RslNode *NodeTree(const uint8 *node, RslNode *parent, RslNode *root);
	void Trees(const uint8 *node);
	RslTAnimTree *Tree(const uint8 *tree);
	RslGeometry *Geometry(const uint8 *geometry);
};
// Arrays of elements as models have them (levels of detail, extra parts). elements: pointers of the file; freed with
// DestroyNativeElements, with their nodes
RslElement **NativeElements(const void *elements, int32 num, cNativeReader *reader = nil);
void DestroyNativeElements(
	RslElement **elements, int32 num, RslNode *keep = nil); // keep: a tree of nodes that belongs to somebody else
