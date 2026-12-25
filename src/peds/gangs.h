// CGangs
#pragma once
#include "types.h"
#include "zones.h"
#include "pedtype.h"
class CGangInfo { public:	// size 0x18 ok
	int32 m_nVehicleMI;	// 0x0 ok
	int32 m_nPedModel1MI, m_nPedModel2MI;	// 0x4 ok
	int8 m_nPedModelOverride;	// 0xC
	int32 m_Weapon1, m_Weapon2;	// 0x10 ok
	CGangInfo();	// 0x2D2260
};
class CGangs { public:
	static void Initialise();
	static CGangInfo Gang[NUM_GANGS];
	static bool GangAttackWithCops[NUM_GANGS];	// 0x398750
	static bool HaveGangModelsLoaded(int32 gang);	// inline, in carctrlext.h
	static CGangInfo *GetGangInfo(int32 gang) { return Gang + gang; }
	static int32 ChooseGangPedModel(int16 gang);
	static void SetGangPedModels(int16 gang, int32 mi1, int32 mi2);
	static void SetGangVehicleModel(int16 gang, int32 mi);
	static void SetGangWeapons(int16 gang, int32 weapon1, int32 weapon2);
	static bool GetWillAttackPlayerWithCops(ePedType type);
	static void SetWillAttackPlayerWithCops(ePedType type, bool will);
	static int32 GetGangVehicleModel(int32 gang) { return Gang[gang].m_nVehicleMI; }
	static int32 GetGangWeapon1(int32 gang) { return Gang[gang].m_Weapon1; }
	static int32 GetGangWeapon2(int32 gang) { return Gang[gang].m_Weapon2; }
	static int32 GetGangPedModel1(int32 gang) { return Gang[gang].m_nPedModel1MI; }
	static int32 GetGangPedModel2(int32 gang) { return Gang[gang].m_nPedModel2MI; }
};
