// CTempColModels: in LCS one object, made by InitHelis' and HandlingMgr's use of gpTempColModels
#pragma once
#include "collision.h"
class CTempColModels { public:
	CColModel ms_colModelBBox, ms_colModelPed1;	// 0x60 ok (CHeli::InitHelis)
	static CColModel ms_colModelFerryDocked;	// 0x40CFF0
	static CColModel ms_colModelPedGroundHit;	// 0x40CC90 (CWeapon::FireMelee)
	void Initialise();
};
extern CTempColModels *gpTempColModels;
