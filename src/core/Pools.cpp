#include "illegalcopy.h"
#include "pools.h"
#include "world.h"
#include "heap.h"
class CProjectileInfo {
public:
	static bool RemoveIfThisIsAProjectile(CObject *object);
};
enum { NUMPEDS = 70, NUMVEHICLES = 70, NUMOBJECTS = 475, NUMAUDIOSCRIPTOBJECTS = 192 };

CCPtrNodePool *CPools::ms_pPtrNodePool = nil;
CPool<CEntryInfoNode> *CPools::ms_pEntryInfoNodePool = nil;
CPedPool *CPools::ms_pPedPool = nil;
CVehiclePool *CPools::ms_pVehiclePool = nil;
CPool<CBuilding> *CPools::ms_pBuildingPool = nil;
CPool<CTreadable> *CPools::ms_pTreadablePool = nil;
CObjectPool *CPools::ms_pObjectPool = nil;
CPool<CDummy> *CPools::ms_pDummyPool = nil;
CAudioScriptObjectPool *CPools::ms_pAudioScriptObjectPool = nil;

void
CPools::Initialise()
{
	gMainHeap.PushMemId(MEMID_POOLS);
	ms_pPedPool = new CPedPool(NUMPEDS, "Peds");
	ms_pVehiclePool = new CVehiclePool(NUMVEHICLES, "Vehicles");
	ms_pObjectPool = new CObjectPool(NUMOBJECTS, "Objects");
	ms_pAudioScriptObjectPool = new CAudioScriptObjectPool(NUMAUDIOSCRIPTOBJECTS, "AudioScriptObj");
	gMainHeap.PopMemId();
}

void
CPools::CheckPoolsEmpty()
{
	ms_pPedPool->GetNoOfUsedSpaces();
	ms_pVehiclePool->GetNoOfUsedSpaces();
	debug("pools have beem cleared \n");
}

int32
CPools::GetPedRef(CPed *ped)
{
	return ms_pPedPool->GetIndex(ped);
}
CPed *
CPools::GetPed(int32 handle)
{
	return ms_pPedPool->GetAt(handle);
}
int32
CPools::GetVehicleRef(CVehicle *vehicle)
{
	return ms_pVehiclePool->GetIndex(vehicle);
}
CVehicle *
CPools::GetVehicle(int32 handle)
{
	return ms_pVehiclePool->GetAt(handle);
}
int32
CPools::GetObjectRef(CObject *object)
{
	return ms_pObjectPool->GetIndex(object);
}
CObject *
CPools::GetObject(int32 handle)
{
	return ms_pObjectPool->GetAt(handle);
}

void
CPools::MakeSureSlotInObjectPoolIsEmpty(int32 slot)
{
	if (ms_pObjectPool->GetIsFree(slot))
		return;

	CObject *object = ms_pObjectPool->GetSlot(slot);
	if (object->ObjectCreatedBy == TEMP_OBJECT) {
		CWorld::Remove(object);
		delete object;
	} else if (!CProjectileInfo::RemoveIfThisIsAProjectile(object)) {
		// relocate to another slot
		CObject *newObject = new CObject(object->GetModelIndex(), false);
		CWorld::Remove(object);
		memcpy(newObject, object, ms_pObjectPool->GetMaxEntrySize());
		CWorld::Add(newObject);
		object->m_rslObject = nil;
		delete object;
		newObject->m_pFirstReference = nil;
	}
}
