#include "modelinfo.h"
#include "streaming.h"
CBaseModelInfo **CModelInfo::ms_modelInfoPtrs = nil;
int32 CModelInfo::ms_numModelInfos;
C2dEffect *CModelInfo::ms_2dEffects;

CBaseModelInfo *
CModelInfo::GetModelInfo(const char *name, int *id)
{
	uint32 key = CKeyGen::GetUppercaseKey(name);
	for (int i = 0; i < ms_numModelInfos; i++) {
		CBaseModelInfo *modelinfo = ms_modelInfoPtrs[i];
		if (modelinfo && modelinfo->m_nameKey == key) {
			if (id)
				*id = i;
			return modelinfo;
		}
	}
	return nil;
}

CBaseModelInfo *
CModelInfo::GetModelInfoFromHashKey(uint32 key, int *id)
{
	for (int i = 0; i < ms_numModelInfos; i++) {
		CBaseModelInfo *modelinfo = ms_modelInfoPtrs[i];
		if (modelinfo && modelinfo->m_nameKey == key) {
			if (id)
				*id = i;
			return modelinfo;
		}
	}
	return nil;
}

void
CModelInfo::Load2dEffects(uint32 num, C2dEffect *effects)
{
	ms_2dEffects = effects;
}

bool
CModelInfo::IsBoatModel(int32 id)
{
	CBaseModelInfo *mi = GetModelInfo(id);
	if (mi == nil)
		return false;
	if (mi->GetModelType() == MITYPE_VEHICLE &&
		((CVehicleModelInfo *)GetModelInfo(id))->m_vehicleType == VEHICLE_TYPE_BOAT)
		return true;
	return false;
}

bool
CModelInfo::IsCarModel(int32 id)
{
	CBaseModelInfo *mi = GetModelInfo(id);
	if (mi == nil)
		return false;
	if (mi->GetModelType() == MITYPE_VEHICLE &&
		((CVehicleModelInfo *)GetModelInfo(id))->m_vehicleType == VEHICLE_TYPE_CAR)
		return true;
	return false;
}

bool
CModelInfo::IsBikeModel(int32 id)
{
	CBaseModelInfo *mi = GetModelInfo(id);
	if (mi == nil)
		return false;
	if (mi->GetModelType() == MITYPE_VEHICLE &&
		((CVehicleModelInfo *)GetModelInfo(id))->m_vehicleType == VEHICLE_TYPE_BIKE)
		return true;
	return false;
}

void
CModelInfo::Load(uint32 num, CBaseModelInfo **ptrs)
{
	ms_numModelInfos = num;
	ms_modelInfoPtrs = ptrs;
	for (uint32 i = 0; i < ms_numModelInfos; i++) {
		if (ms_modelInfoPtrs[i] && ms_modelInfoPtrs[i]->GetModelType() == MITYPE_VEHICLE)
			if (ms_modelInfoPtrs[i]->GetRslObject())
				((CVehicleModelInfo *)ms_modelInfoPtrs[i])->SetElementRenderCallbacks();
	}
}

C2dEffect *
Get2dEffects()
{
	return CModelInfo::ms_2dEffects;
} // 0x1F1A70
