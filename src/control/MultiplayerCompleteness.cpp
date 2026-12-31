#include "stats.h"

extern bool gDeveloperFlag; // 3d91f8

bool gMultiplayerCheat1 = false, gMultiplayerCheat2 = false, gMultiplayerCheat3 = false,
	 gMultiplayerCheat4 = false; // 3d02dc..3d02e8

// Data that is declared elsewhere; values from the original executable (pc/data.py)
bool gDeveloperFlag; // 0x3D91F8

// 0 at the start, 1 to 3 after each island, 4 with 100 %
int32
GetLevelOfCompleteness()
{
	int32 level = 0;
	if (CStats::IndustrialPassed || gMultiplayerCheat1)
		level = 1;
	if (CStats::CommercialPassed || gMultiplayerCheat2)
		level = 2;
	if (CStats::SuburbanPassed || gMultiplayerCheat3)
		level = 3;
	if (CStats::GetPercentageProgress() >= 100.0f || gMultiplayerCheat4 || gDeveloperFlag)
		level = 4;
	return level;
}
