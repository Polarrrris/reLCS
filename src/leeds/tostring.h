// Numbers as text. Only the format is proven: "%i" stands in front of the constants of 87 files, and at their end those
// of stllimits.h, so both come from a header that nearly nobody uses. The names are ours.
// Many files include this header without using it, as the original did: see tools/README.md
#pragma once
#include "types.h"
#include "stllimits.h"
inline void
IntToText(char *text, int32 value)
{
	sprintf(text, "%i", value);
}
