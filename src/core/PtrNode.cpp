#include "pools.h"
void *
CPtrNode::operator new(size_t)
{
	return CPools::GetPtrNodePool()->New();
}
void
CPtrNode::operator delete(void *p)
{
	CPools::GetPtrNodePool()->Delete((CPtrNode *)p);
}
