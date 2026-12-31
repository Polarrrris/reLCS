#include "rsl.h"

extern "C" const char *
GetNodeNodeName(RslNode *node) // 0x2BA220
{
	if (RslNodeGetName(node))
		return RslNodeGetName(node);
	return "";
}
