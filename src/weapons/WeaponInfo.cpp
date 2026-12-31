// The table of the weapons
#include "weapon.h"

CWeaponTables *gpWeaponTables; // 0x3D9B48
int32 CWeaponInfo::ms_aMaxAmmoForWeapon[37] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
	-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 }; // 0x39A6C0
uint16 CWeaponInfo::ms_aReloadSampleTime[38] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 250, 250, 150, 650,
	150, 400, 400, 400, 400, 400, 250, 423, 423, 400, 0, 300, 300, 0, 0, 0, 0 }; // 0x39A758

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
