// CEntryInfoNode, CEntryInfoList (0x21F800-0x21F9B8)
#include "pools.h"
#include "ptrlist.h"

void *
CEntryInfoNode::operator new(size_t size)
{
	return CPools::ms_pEntryInfoNodePool->New();
}
void
CEntryInfoNode::operator delete(void *p)
{
	CPools::ms_pEntryInfoNodePool->Delete((CEntryInfoNode *)p);
}

void
CEntryInfoList::Flush()
{
	CEntryInfoNode *node, *next;
	for (next = first; next;) {
		node = next;
		next = node->next;
		DeleteNode(node);
	}
}
