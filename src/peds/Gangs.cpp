// Gangs.cpp
#include "gangs.h"
#include "general.h"
#include "weapon.h"

enum {
	GANG_MAFIA,
	GANG_TRIAD,
	GANG_DIABLO,
	GANG_YAKUZA,
	GANG_YARDIE,
	GANG_COLUMB,
	GANG_HOOD,
	GANG_FORELLI,
	GANG_SINDACCO
}; // after the order of their cars; names partly ours

CGangInfo CGangs::Gang[NUM_GANGS];
bool CGangs::GangAttackWithCops[NUM_GANGS] = { false };

void
CGangs::SetWillAttackPlayerWithCops(ePedType type, bool will)
{
	if (type >= PEDTYPE_GANG1 && type <= PEDTYPE_GANG9)
		GangAttackWithCops[type - PEDTYPE_GANG1] = will;
}

bool
CGangs::GetWillAttackPlayerWithCops(ePedType type)
{
	if (type < PEDTYPE_GANG1 || type > PEDTYPE_GANG9)
		return false;
	return GangAttackWithCops[type - PEDTYPE_GANG1];
}

CGangInfo::CGangInfo()
	: m_nVehicleMI(-1), m_nPedModel1MI(-1), m_nPedModel2MI(-1), m_nPedModelOverride(-1), m_Weapon1(WEAPONTYPE_UNARMED),
	  m_Weapon2(WEAPONTYPE_UNARMED)
{
}

void
CGangs::Initialise()
{
	SetGangPedModels(0, 79, 80);
	SetGangPedModels(1, 81, 82);
	SetGangPedModels(2, 83, 84);
	SetGangPedModels(3, 85, 86);
	SetGangPedModels(4, 87, 88);
	SetGangPedModels(5, 89, 90);
	SetGangPedModels(6, 91, 92);
	SetGangPedModels(7, 93, 94);
	SetGangPedModels(8, 95, 96);
	SetGangVehicleModel(0, 172);
	SetGangVehicleModel(1, 170);
	SetGangVehicleModel(2, 175);
	SetGangVehicleModel(3, 174);
	SetGangVehicleModel(4, 173);
	SetGangVehicleModel(5, 176);
	SetGangVehicleModel(6, 177);
	SetGangVehicleModel(7, 191);
	SetGangVehicleModel(8, 190);
}

void
CGangs::SetGangVehicleModel(int16 gang, int32 mi)
{
	GetGangInfo(gang)->m_nVehicleMI = mi;
}

void
CGangs::SetGangPedModels(int16 gang, int32 mi1, int32 mi2)
{
	GetGangInfo(gang)->m_nPedModel1MI = mi1;
	GetGangInfo(gang)->m_nPedModel2MI = mi2;
}

void
CGangs::SetGangWeapons(int16 gang, int32 weapon1, int32 weapon2)
{
	CGangInfo *info = GetGangInfo(gang);
	info->m_Weapon1 = weapon1;
	info->m_Weapon2 = weapon2;
}

int32
CGangs::ChooseGangPedModel(int16 gang)
{
	CGangInfo *info = GetGangInfo(gang);
	if (info->m_nPedModelOverride == -1 && CGeneral::GetRandomNumberInRange(0, 2) != 0)
		return info->m_nPedModel2MI;
	else
		return info->m_nPedModel1MI;
}
