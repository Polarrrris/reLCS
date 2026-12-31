// ObjectData.cpp
#include "objectdata.h"
#include "modelinfo.h"
#include "object.h"

CObjectInfo *CObjectData::ms_aObjectInfo = nil;

void
CObjectData::SetObjectData(int32 modelId, CObject &object)
{
	if (!CModelInfo::GetModelInfo(modelId)->HasObjectData())
		return;
	CObjectInfo *info = &ms_aObjectInfo[CModelInfo::GetModelInfo(modelId)->GetObjectID()];
	object.m_fMass = info->m_fMass;
	object.m_fTurnMass = info->m_fTurnMass;
	object.m_fAirResistance = info->m_fAirResistance;
	object.m_fElasticity = info->m_fElasticity;
	object.m_fBuoyancy = info->m_fBuoyancy;
	object.m_fUprootLimit = info->m_fUprootLimit;
	object.m_fCollisionDamageMultiplier = info->m_fCollisionDamageMultiplier;
	object.m_nCollisionDamageEffect = info->m_nCollisionDamageEffect;
	object.m_nSpecialCollisionResponseCases = info->m_nSpecialCollisionResponseCases;
	object.m_bCameraToAvoidThisObject = info->m_bCameraToAvoidThisObject;
	if (info->m_fMass >= 99998.0f) {
		object.bInfiniteMass = true;
		object.m_phy_flagA08 = true;
		object.bAffectedByGravity = false;
		object.SetExplosionProof(true);
	}
}
