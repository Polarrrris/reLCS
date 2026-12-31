// The tables of the ped types and their statistics; the names of the two functions are ours
#include "pedtype.h"

// Data that is declared elsewhere; values from the original executable (pc/data.py)
CPedType **CPedType::ms_apPedType; // 0x3D7970

void
SetPedTypes(CPedType **types)
{
	CPedType::ms_apPedType = types;
} // 0x2E2A50

void
unk_2E2A58()
{
}

CPedStats **CPedStats::ms_apPedStats; // 0x3D9DB8

void
SetPedStats(CPedStats **stats)
{
	CPedStats::ms_apPedStats = stats;
} // 0x2E2A70
