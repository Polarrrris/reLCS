#include "animblend.h"

void
AllocateAnimBlendElementGroupData(RslElementGroup *group) // 0x2D6578, name ours
{
	RslElementGroupSetAnimBlend(group, new CAnimBlendElementGroupData);
}
