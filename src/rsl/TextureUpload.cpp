// Transfers of pictures to the memory of the graphics chip (0x20CC38, 0x321C28-0x322018). Names ours
#include "types.h"

#define DIRECT6 0x51000006	// VIF: 6 quadwords for the GS
#define DIRECT 0x51000000
#define FLUSHE 0x10000000
#define DMA_CNT 0x10000000
#define DMA_REF 0x30000000

// The registers of one transfer: 6 quadwords
struct sUploadPacket {
	uint64 tag, tagRegisters;
	uint64 buffer, bufferRegister;		// BITBLTBUF
	uint64 position, positionRegister;	// TRXPOS
	uint64 size, sizeRegister;		// TRXREG
	uint64 direction, directionRegister;	// TRXDIR
	uint64 image, unk_58;			// tag for the data

	void Set(uint32 format, uint32 logWidth, uint32 logHeight, uint32 numQuads, uint32 address, uint32 logBufferWidth) {
		tag = 1ULL << 60 | 4;
		tagRegisters = 0xE;
		buffer = (uint64)format << 56 | (uint64)(1 << logBufferWidth) << 48 | (uint64)(address >> 6) << 32 | (uint64)format << 24;
		bufferRegister = 0x50;
		position = 0;
		positionRegister = 0x51;
		size = (uint64)(1 << logHeight) << 32 | (uint64)(1 << logWidth);
		sizeRegister = 0x52;
		direction = 0;
		directionRegister = 0x53;
		image = (uint64)numQuads | 1ULL << 59;
		unk_58 = 0;
	}
};

struct sDmaTag { uint64 tag; uint32 vif0, vif1; };


// Writes the registers and the reference to the data into a list of 128 bytes
void
UploadTexture(uint8 *list, uint32 format, uint32 logWidth, uint32 logHeight, uint32 size, const void *data, uint32 address)
{
	uint32 logBufferWidth = logWidth > 5 ? logWidth - 6 : 0;
	sDmaTag *tag = (sDmaTag*)list;
	uint32 numQuads = size >> 4;
	tag->tag = DMA_CNT | 6;
	tag->vif0 = FLUSHE;
	tag->vif1 = DIRECT6;
	((sUploadPacket*)(tag + 1))->Set(format, logWidth, logHeight, numQuads, address, logBufferWidth);
	tag = (sDmaTag*)(list + 0x70);
	tag->tag = (uint64)(numQuads | DMA_REF) | (uint64)(uint32)data << 32;
	tag->vif0 = 0;
	tag->vif1 = numQuads | DIRECT;
}

// Packets that were made once are kept in a tree and used again
struct sUploadKey { uint64 logWidth : 16, logHeight : 16, format : 16, address : 16; };
struct sUploadNode {	// 0x70 bytes
	sUploadPacket packet;
	union { sUploadKey key; uint64 sortKey; };	// 0x60
	sUploadNode *left, *right;	// 0x68

	sUploadNode() { left = 0; right = 0; }
	~sUploadNode() {}
} PC_ONLY(__attribute__((aligned(16))));	// the number of elements that `new[]` writes in front takes 16 bytes on the PS2
static uint32 gUploadPoolSize;		// 0x3DA1B8
static uint32 gUploadPoolUsed;		// 0x3DA1BC
static sUploadNode *gUploadPool = 0;	// 0x3D87B0
static sUploadNode gUploadRoot;		// 0x633C50

void
InitTextureQueue(uint32 size)	// 0x321C28
{
	uint64 key;	// the key of the root is not set
	gUploadRoot.sortKey = key;
	gUploadPool = new sUploadNode[size];
	gUploadPoolSize = size;
	gUploadPoolUsed = 0;
}

// The node with the key, or the place for it. result: 0 found, 1 belongs left of the returned node, 2 right
static inline sUploadNode*
FindNode(sUploadNode *node, const uint64 &key, int32 *result)
{
	for(;;){
		if(key < node->sortKey){
			if(node->left == 0){
				*result = 1;
				break;
			}
			node = node->left;
		}else if(node->sortKey < key){
			if(node->right == 0){
				*result = 2;
				break;
			}
			node = node->right;
		}else{
			*result = 0;
			break;
		}
	}
	return node;
}

// The list takes 32 bytes: two references. Empty when there are no more nodes
void
UploadTextureQueued(uint8 *list, uint32 format, uint32 logWidth, uint32 logHeight, uint32 size, const void *data, uint32 address)	// 0x321CB0
{
	union { sUploadKey key; uint64 sortKey; };
	key.address = address >> 6;
	key.format = format;
	key.logWidth = logWidth;
	key.logHeight = logHeight;
	uint32 logBufferWidth = logWidth > 5 ? logWidth - 6 : 0;
	sDmaTag *tag = (sDmaTag*)list;
	sDmaTag *second = tag + 1;
	int32 result;
	sUploadNode *node = FindNode(&gUploadRoot, sortKey, &result);
	if(result != 0)
		node = 0;
	if(node == 0 && gUploadPoolUsed < gUploadPoolSize){
		node = &gUploadPool[gUploadPoolUsed++];
		node->sortKey = sortKey;
		int32 side;
		sUploadNode *parent = FindNode(&gUploadRoot, node->sortKey, &side);
		if(side == 1)
			parent->left = node;
		else if(side == 2)
			parent->right = node;
		node->packet.Set(format, logWidth, logHeight, size >> 4, address, logBufferWidth);
	}
	if(node){
		tag->tag = (uint64)(uint32)node << 32 | (DMA_REF | 6);
		tag->vif0 = FLUSHE;
		tag->vif1 = DIRECT6;
		second->tag = (uint64)(size >> 4 | DMA_REF) | (uint64)(uint32)data << 32;
		second->vif1 = size >> 4 | DIRECT;
	}else{
		tag->vif0 = 0;
		second->tag = DMA_REF;
		tag->tag = DMA_REF;
		tag->vif1 = 0;
		second->vif1 = 0;
	}
	second->vif0 = 0;	// in both cases (0x321FCC)
}
