#include "pools.h"

CReference CReferences::aRefs[NUMREFERENCES];
CReference *CReferences::pEmptyList;

void
CReferences::Init()
{
	int16 i;
	pEmptyList = &aRefs[0];
	for (i = 0; i < NUMREFERENCES; i++) {
		aRefs[i].pentity = nil;
		aRefs[i].next = &aRefs[i + 1];
	}
	aRefs[NUMREFERENCES - 1].next = nil;
}

void
CEntity::RegisterReference(CEntity **pent)
{
	if (IsBuilding())
		return;
	CReference *ref;
	// check if already registered
	for (ref = m_pFirstReference; ref; ref = ref->next)
		if (ref->pentity == pent)
			return;
	// have to allocate new reference
	CReference *newref = CReferences::pEmptyList;
	if (newref) {
		CReferences::pEmptyList = newref->next;

		newref->next = m_pFirstReference;
		m_pFirstReference = newref;
		newref->pentity = pent;
	}
}

// Clean up the reference from *pent -> 'this'
void
CEntity::CleanUpOldReference(CEntity **pent)
{
	CReference *ref, **lastnextp;
	if (m_pFirstReference) {
		ref = m_pFirstReference;
		lastnextp = &m_pFirstReference;
		do {
			if (ref->pentity == pent) {
				*lastnextp = ref->next;
				ref->next = CReferences::pEmptyList;
				CReferences::pEmptyList = ref;
				return;
			}
			lastnextp = &ref->next;
			ref = ref->next;
		} while (ref);
	}
}

// Clear all references to this entity
void
CEntity::ResolveReferences()
{
	if (IsDummy())
		return;
	CReference *ref;
	// clear pointers to this entity
	for (ref = m_pFirstReference; ref; ref = ref->next)
		if (*ref->pentity == this)
			*ref->pentity = nil;
	// free list
	if (m_pFirstReference) {
		for (ref = m_pFirstReference; ref->next; ref = ref->next)
			;
		ref->next = CReferences::pEmptyList;
		CReferences::pEmptyList = m_pFirstReference;
		m_pFirstReference = nil;
	}
}

// Free all references that no longer point to this entity
void
CEntity::PruneReferences()
{
	CReference *ref, *next, **lastnextp;
	lastnextp = &m_pFirstReference;
	ref = m_pFirstReference;
	while (ref) {
		if (*ref->pentity != this) {
			next = ref->next;
			*lastnextp = next;
			ref->next = CReferences::pEmptyList;
			CReferences::pEmptyList = ref;
			ref = next;
		} else {
			lastnextp = &ref->next;
			ref = ref->next;
		}
	}
}

void
CReferences::RemoveReferencesToPlayer()
{
	if (FindPlayerVehicle())
		FindPlayerVehicle()->ResolveReferences();
	if (FindPlayerPed())
		FindPlayerPed()->ResolveReferences();
}

void
CReferences::PruneAllReferencesInWorld()
{
	int32 i;
	CEntity *e;

	CPedPool *pedPool = CPools::GetPedPool();
	i = pedPool->GetSize();
	while (--i != -1) {
		e = pedPool->GetSlot(i);
		if (e)
			e->PruneReferences();
	}

	CVehiclePool *vehiclePool = CPools::GetVehiclePool();
	i = vehiclePool->GetSize();
	while (--i != -1) {
		e = vehiclePool->GetSlot(i);
		if (e)
			e->PruneReferences();
	}

	CObjectPool *objectPool = CPools::GetObjectPool();
	i = objectPool->GetSize();
	while (--i != -1) {
		e = objectPool->GetSlot(i);
		if (e)
			e->PruneReferences();
	}
}
