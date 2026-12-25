// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "ped.h"
class CPedPlacement { public:
	static bool IsPositionClearForPed(const CVector &, float = -1.0f, int32 = -1, CEntity ** = 0);
	static CEntity *IsPositionClearOfCars(CVector *);
	static bool FindZCoorForPed(CVector *, bool);
};
