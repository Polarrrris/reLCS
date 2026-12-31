// The table of the weapons
#include "weapon.h"

extern CWeaponTables *gpWeaponTables;

CWeaponTables *gpWeaponTables; // 0x3D9B48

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
