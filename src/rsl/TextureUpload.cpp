// Transfers of pictures to the memory of the graphics chip (0x20CC38, 0x321C28-0x322018). Names ours
#include "types.h"

#define DIRECT6 0x51000006 // VIF: 6 quadwords for the GS
#define DIRECT 0x51000000
#define FLUSHE 0x10000000
#define DMA_CNT 0x10000000
#define DMA_REF 0x30000000

//! MAYBE: this helper and the next three are ours, whether the original had them is not known
inline uint64
PackUploadTag(uint32 num, uint32 end)
{
	return (uint64)num | (uint64)1 << 60 | (uint64)end << 15;
}
inline uint64
PackImageTag(uint32 num)
{
	return (uint64)num | (uint64)2 << 58;
}
inline uint64
PackTransferBuffer(uint32 format, uint32 width, uint32 address)
{
	return (uint64)format << 56 | (uint64)width << 48 | (uint64)address << 32 | (uint64)format << 24;
}
inline uint64
PackTransferSize(uint32 width, uint32 height)
{
	return (uint64)height << 32 | (uint64)width;
}

// The registers of one transfer: 6 quadwords
struct sUploadPacket {
	uint64 tag, tagRegisters;
	uint64 buffer, bufferRegister;  // BITBLTBUF
	uint64 position, positionRegister; // TRXPOS
	uint64 size, sizeRegister;  // TRXREG
	uint64 direction, directionRegister; // TRXDIR
	uint64 image, unk_58;   // tag for the data

	void Set(uint32 format, uint32 logWidth, uint32 logHeight, uint32 numQuads, uint32 address, uint32 logBufferWidth)
	{
		tag = PackUploadTag(4, 0);
		tagRegisters = 0xE;
		bufferRegister = 0x50;
		buffer = PackTransferBuffer(format, 1 << logBufferWidth, address >> 6);
		positionRegister = 0x51;
		position = 0;
		sizeRegister = 0x52;
		size = PackTransferSize(1 << logWidth, 1 << logHeight);
		directionRegister = 0x53;
		direction = 0;
		image = PackImageTag(numQuads);
		unk_58 = 0;
	}
};

struct sDmaTag {
	uint64 tag;
	uint32 vif0, vif1;
	void SetCount(uint32 count, uint32 v0, uint32 v1)
	{
		tag = count | DMA_CNT;
		vif0 = v0;
		vif1 = v1;
	}
	void Set(uint32 count, const void *addr, uint32 v0, uint32 v1)
	{
		tag = (count | DMA_REF) | (uint64)(uint32)addr << 32;
		vif0 = v0;
		vif1 = v1;
	}
};

// Writes the registers and the reference to the data into a list of 128 bytes
void
UploadTexture(
	uint8 *list, uint32 format, uint32 logWidth, uint32 logHeight, uint32 size, const void *data, uint32 address)
{
	uint32 logBufferWidth = logWidth - 6;
	if (logWidth <= 5)
		logBufferWidth = 0;
	uint32 width = 1 << logWidth;
	uint32 bufferWidth = 1 << logBufferWidth;
	uint32 height = 1 << logHeight;
	uint32 numQuads = size >> 4;
	uint64 *p = (uint64 *)list;
	uint32 refTag = numQuads | DMA_REF;
	uint64 buffer = PackTransferBuffer(format, bufferWidth, address >> 6);
	uint64 transferSize = PackTransferSize(width, height);
	p[14] = (uint64)refTag | (uint64)(uint32)data << 32;
	((sDmaTag *)p)->SetCount(6, FLUSHE, DIRECT6);
	p[2] = PackUploadTag(4, 0);
	p[3] = 0xE;
	p[5] = 0x50;
	p[4] = buffer;
	p[7] = 0x51;
	p[6] = 0;
	p[9] = 0x52;
	p[8] = transferSize;
	p[11] = 0x53;
	p[10] = 0;
	p[12] = PackImageTag(numQuads);
	p[13] = 0;
	p += 14;
	((uint32 *)p)[2] = 0;
	((uint32 *)p)[3] = numQuads | DIRECT;
}

// Packets that were made once are kept in a tree and used again
struct sUploadKey {
	uint64 logWidth : 16, logHeight : 16, format : 16, address : 16;
};
struct sUploadNode { // 0x70 bytes
	sUploadPacket packet;
	union {
		sUploadKey key;
		uint64 sortKey;
	}; // 0x60
	sUploadNode *left, *right; // 0x68

	sUploadNode()
	{
		left = 0;
		right = 0;
	}
	~sUploadNode() {}
} PC_ONLY(
	__attribute__((aligned(16)))); // the number of elements that `new[]` writes in front takes 16 bytes on the PS2
static uint32 gUploadPoolSize;  // 0x3DA1B8
static uint32 gUploadPoolUsed;  // 0x3DA1BC
static sUploadNode *gUploadPool = 0; // 0x3D87B0
static sUploadNode gUploadRoot;  // 0x633C50

void
InitTextureQueue(uint32 size) // 0x321C28
{
	uint64 key; //! @bug the key of the root is not set
	gUploadRoot.sortKey = key;
	gUploadPool = new sUploadNode[size];
	gUploadPoolSize = size;
	gUploadPoolUsed = 0;
}

// The node with the key, or the place for it. result: 0 found, 1 belongs left of the returned node, 2 right
//! MAYBE: a helper of ours, whether the original had one is not known
static inline sUploadNode *
FindNode(const uint64 &key, int32 *result, sUploadNode *node)
{
	for (;;) {
		if (key < node->sortKey) {
			if (node->left == 0) {
				*result = 1;
				break;
			}
			node = node->left;
		} else if (node->sortKey < key) {
			if (node->right == 0) {
				*result = 2;
				break;
			}
			node = node->right;
		} else {
			*result = 0;
			break;
		}
	}
	return node;
}

static inline sUploadNode *
Find(const uint64 &key)
{
	int32 result;
	sUploadNode *node = FindNode(key, &result, &gUploadRoot);
	return result == 0 ? node : 0;
}

// The list takes 32 bytes: two references. Empty when there are no more nodes
void
UploadTextureQueued(uint8 *list, uint32 format, uint32 logWidth, uint32 logHeight, uint32 size, const void *data,
	uint32 address) // 0x321CB0
{
	union {
		sUploadKey key;
		uint64 sortKey;
	};
	key.address = address >> 6;
	key.format = format;
	key.logWidth = logWidth;
	key.logHeight = logHeight;
	uint32 logBufferWidth = logWidth - 6;
	if (logWidth <= 5)
		logBufferWidth = 0;
	sDmaTag *tag = (sDmaTag *)list;
	sUploadNode *packet;
	sUploadNode *node = Find(sortKey);
	if (node == 0) {
		if (gUploadPoolUsed < gUploadPoolSize) {
			node = &gUploadPool[gUploadPoolUsed++];
			node->sortKey = sortKey;
			int32 side;
			sUploadNode *parent = FindNode(node->sortKey, &side, &gUploadRoot);
			if (side == 1)
				parent->left = node;
			else if (side == 2)
				parent->right = node;
			packet = node;
			packet->packet.Set(format, logWidth, logHeight, size >> 4, address, logBufferWidth);
		} else
			packet = 0;
	} else
		packet = node;
	sDmaTag *second = tag + 1;
	if (packet) {
		tag->Set(6, packet, FLUSHE, DIRECT6);
		second->Set(size >> 4, data, 0, size >> 4 | DIRECT);
	} else {
		tag->tag = DMA_REF;
		second->tag = DMA_REF;
		tag->vif1 = 0;
		tag->vif0 = 0;
		second->vif0 = 0;
		second->vif1 = 0;
	}
}
