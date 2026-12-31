// Physical data of the objects
#pragma once
#include "types.h"
class CObject;
class CObjectInfo {
public: // size 0x20, as in Vice City
	float m_fMass, m_fTurnMass, m_fAirResistance, m_fElasticity, m_fBuoyancy, m_fUprootLimit,
		m_fCollisionDamageMultiplier;
	uint8 m_nCollisionDamageEffect, m_nSpecialCollisionResponseCases, m_bCameraToAvoidThisObject;
};
class CObjectData {
public:
	static CObjectInfo *ms_aObjectInfo;
	static void SetObjectData(int32 modelId, CObject &object);
};
