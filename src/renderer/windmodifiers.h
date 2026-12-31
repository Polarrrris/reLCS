// CWindModifiers
#pragma once
#include "vector.h"
class CWindModifiers {
public:
	CVector m_pos; /* 0x00 */
	int32 m_type; /* 0x10 */
	static int32 Number;
	static void RegisterOne(CVector pos, int32 power);
	static int32 FindWindModifier(CVector pos, float *x, float *y);
};
