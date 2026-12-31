// CAnimBlendElementGroupData (0x337D88-0x337EF8), the CAnimBlendClumpData of Vice City
#include "animblend.h"

CAnimBlendElementGroupData::CAnimBlendElementGroupData()
{
	velocity3d = nil;
	nodes = nil;
	numNodes = 0;
	link.next = nil;
	link.prev = nil;
}

CAnimBlendElementGroupData::~CAnimBlendElementGroupData()
{
	if (link.prev)
		link.prev->next = link.next;
	if (link.next)
		link.next->prev = link.prev;
	link.next = nil;
	link.prev = nil;
	if (nodes)
		MainMemoryFreeAligned(nodes);
}

void
CAnimBlendElementGroupData::SetNumberOfBones(int32 n)
{
	if (nodes)
		MainMemoryFreeAligned(nodes);
	nodes = (AnimBlendNodeData *)new uint8[n * sizeof(AnimBlendNodeData)];
	numNodes = n;
}

void
CAnimBlendElementGroupData::ForAllNodes(void (*callback)(AnimBlendNodeData *, void *), void *arg)
{
	int32 i;
	for (i = 0; i < numNodes; i++)
		(*callback)(&nodes[i], arg);
}

void
AllocateAnimBlendElementGroupData(RslElementGroup *group) // 0x2D6578, name ours
{
	RslElementGroupSetAnimBlend(group, new CAnimBlendElementGroupData);
}
