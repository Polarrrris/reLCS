// Functions of one or two lines that set the pointer of a file to its part of the level data; called by
// ResourceImage.cpp. In the original each stands in the file of its class; names ours unless noted. SetWaterLevel,
// InitStreamingLists and SetOccluders are in WaterLevel.cpp, Streaming.cpp, Occlusion.cpp
#include "animation.h"
#include "camera.h"
#include "modelinfo.h"
#include "pedmisc.h"
#include "pedtype.h"
#include "ped.h"
#include "weapon.h"

extern CWeaponTables *gpWeaponTables;

void
SetFightMoves(FightMove *moves)
{
	tFightMoves = moves;
} // 0x1C1560
void
SetAnimManagerData(CAnimManager::Data *data)
{
	CAnimManager::mspInst = data;
} // 0x1F72C8
void
SetVehicleModelInfoData(void *data)
{
	CVehicleModelInfo::mspInfo = (CVehicleModelInfo::Info *)data;
} // 0x2B9B70
void
SetPedTypes(CPedType **types)
{
	CPedType::ms_apPedType = types;
} // 0x2E2A50
void
SetPedStats(CPedStats **stats)
{
	CPedStats::ms_apPedStats = stats;
} // 0x2E2A70
void
SetPedAnimInfo(CPedAnimInfo *info)
{
	PedAnimInfo = info;
} // 0x3162F8
void
SetWeaponTables(CWeaponTables *tables)
{
	gpWeaponTables = tables;
} // 0x34F2E0

CWeaponInfo *
CWeaponInfo::GetWeaponInfo(eWeaponType weaponType) // 0x34F2F0
{
	return &gpWeaponTables->info[weaponType];
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
CPedType **CPedType::ms_apPedType; // 0x3D7970
CWeaponTables *gpWeaponTables; // 0x3D9B48
CPedStats **CPedStats::ms_apPedStats; // 0x3D9DB8
