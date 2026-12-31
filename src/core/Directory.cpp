// CDirectory (0x1450D8)
#include "general.h"
#include "streaming.h"

bool
CDirectory::FindItem(const char *name, uint32 &posn, uint32 &size)
{
	for (int32 i = 0; i < numEntries; i++)
		if (!CGeneral::faststricmp(entries[i].name, name)) {
			size = entries[i].size;
			posn = entries[i].offset;
			return true;
		}
	return false;
}
