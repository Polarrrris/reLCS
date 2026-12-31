// Pools
#pragma once
#include "ptrlist.h"
#include "ped.h"
#include "vehicle.h"
#include "object.h"
#ifdef LCS_LIBRW
// Not in the original. A full pool gives nil there, about fifty places use the result without a test, and the PS2
// survives the access near address 0; the PC does not. So these pools have places behind the original's size, taken
// only when all others are in use: until then every object gets the same place as in the original. GetSize() counts
// them (all loops use it), GetNoOfFreeSpaces() does not: the game then tidies up as with a full pool. No new member:
// the pools of the disc data have this layout.
template<class T> struct PoolReserve {
	enum { NUM = 0 };
};
template<> struct PoolReserve<CPed> {
	enum { NUM = 40 };
};
template<> struct PoolReserve<CVehicle> {
	enum { NUM = 20 };
};
template<> struct PoolReserve<CObject> {
	enum { NUM = 100 };
};
#define POOL_RESERVE PoolReserve<T>::NUM
#ifdef __SANITIZE_ADDRESS__ // the checked program reports who still uses a deleted person, vehicle or object
extern "C" void __asan_poison_memory_region(const volatile void *, __SIZE_TYPE__);
extern "C" void __asan_unpoison_memory_region(const volatile void *, __SIZE_TYPE__);
#define POOL_CLOSE(i) \
	if (POOL_RESERVE != 0) \
		__asan_poison_memory_region(&m_entries[i], sizeof(U));
#define POOL_OPEN(i) \
	if (POOL_RESERVE != 0) \
		__asan_unpoison_memory_region(&m_entries[i], sizeof(U));
#endif
#else
#define POOL_RESERVE 0
#endif
#ifndef POOL_CLOSE
#define POOL_CLOSE(i)
#define POOL_OPEN(i)
#endif

template<class T, class U = T> class CPool {
public:
	U *m_entries;  // 0x0
	uint8 *m_flags;  // 0x4
	int32 m_size;  // 0x8
	int32 m_allocPtr; // 0xC
	CPool(int32 size, const char *name);
	int GetId(int i) const { return m_flags[i] & 0x7F; }
	bool GetIsFree(int i) const { return m_flags[i] >> 7; }
	void SetId(int i, int id) { m_flags[i] = (m_flags[i] & 0x80) | (id & 0x7F); }
	void SetIsFree(int i, bool isFree)
	{
		if (isFree)
			m_flags[i] |= 0x80;
		else
			m_flags[i] &= ~0x80;
	}
	int32 GetSize() const { return m_size + POOL_RESERVE; }
	int32 GetSizeWithoutReserve() const
	{
		return m_size;
	} // name and function ours: where the original shares the pool out over several frames
	T *New();
	void ResetFlags(); // name ours
	T *New(int32 handle);
	void SetNotFreeAt(int32 handle);
	void Delete(T *entry);
	T *GetSlot(int i)
	{
		if (m_flags[i] & 0x80)
			return nil;
		return (T *)&m_entries[i];
	}
	T *GetAt(int handle);
	int32 GetIndex(T *entry);
	// Names from Vice City. Without the asserts both are the same code, but the original has two functions (for objects
	// 0x14E9C0 and 0x104430): the garages and the scripts call the first, the tests of pointers the second
	int32 GetJustIndex(T *entry);
	int32 GetJustIndex_NoFreeAssert(T *entry);
	int32 GetNoOfUsedSpaces() const;
	int32 GetNoOfFreeSpaces() const; // 0x21EFB0 for the vehicle pool
	uint32 GetMaxEntrySize() const { return sizeof(U); }
};
template<class T, class U> int32
CPool<T, U>::GetNoOfFreeSpaces() const
{
	return m_size - GetNoOfUsedSpaces();
}
template<class T, class U> CPool<T, U>::CPool(int32 size, const char *name)
{
	m_entries = (U *)new uint8[sizeof(U) * size];
	m_flags = new uint8[size];
#ifdef LCS_LIBRW
	if (POOL_RESERVE != 0) { // The blocks above stay, unused: the streaming looks at what is left of the game's heap.
							 // With the reserve in it other models are thrown out than in the original
		m_entries = (U *)__builtin_calloc(size + POOL_RESERVE, sizeof(U));
		m_flags = (uint8 *)__builtin_calloc(size + POOL_RESERVE, 1);
	}
#endif
	m_size = size;
	m_allocPtr = -1;
	for (int i = 0; i < size + POOL_RESERVE; i++) {
		SetIsFree(i, true);
		SetId(i, 0);
	}
}
template<class T, class U> void
CPool<T, U>::ResetFlags()
{
	for (int i = 0; i < m_size + POOL_RESERVE; i++) {
		SetIsFree(i, true);
		SetId(i, 0);
	}
}
template<class T, class U> T *
CPool<T, U>::New()
{
	bool wrapped = false;
	do {
		if (++m_allocPtr == m_size) {
			if (wrapped) {
#ifdef LCS_LIBRW
				m_allocPtr =
					m_size - 1; // the original leaves it at m_size, and the next search runs on behind the pool
				for (int i = m_size; i < m_size + POOL_RESERVE; i++)
					if (GetIsFree(i)) {
						SetIsFree(i, false);
						SetId(i, GetId(i) + 1);
						POOL_OPEN(i)
						__builtin_memset((void *)&m_entries[i], 0, sizeof(U));
						return (T *)&m_entries[i];
					}
#endif
				return nil;
			}
			wrapped = true;
			m_allocPtr = 0;
		}
	} while (!GetIsFree(m_allocPtr));
	SetIsFree(m_allocPtr, false);
	SetId(m_allocPtr, GetId(m_allocPtr) + 1);
	POOL_OPEN(m_allocPtr)
	PC_ONLY(__builtin_memset((void *)&m_entries[m_allocPtr], 0,
		sizeof(
			U));) // the constructors leave members out (CBike::m_aWheelColPoints: the surface below a wheel that has
				  // not touched the ground yet), and what the last user left there are addresses, different each time
	return (T *)&m_entries[m_allocPtr];
}
template<class T, class U> T *
CPool<T, U>::New(int32 handle)
{
	T *entry = (T *)&m_entries[handle >> 8];
	SetNotFreeAt(handle);
	return entry;
}
template<class T, class U> void
CPool<T, U>::SetNotFreeAt(int32 handle)
{
	int idx = handle >> 8;
	SetIsFree(idx, false);
	SetId(idx, handle & 0x7F);
	POOL_OPEN(idx)
	m_allocPtr = 0;
	while (!GetIsFree(m_allocPtr)) // no test of the size, unlike Vice City (0x2240C8)
		m_allocPtr++;
#ifdef LCS_LIBRW
	if (m_allocPtr >= m_size)
		m_allocPtr = m_size - 1; // only the reserve is free: New() searches from the start
#endif
}
template<class T, class U> void
CPool<T, U>::Delete(T *entry)
{
	int i = (U *)entry - m_entries;
	SetIsFree(i, true);
	POOL_CLOSE(i)
	if (i < m_allocPtr)
		m_allocPtr = i;
}
template<class T, class U> T *
CPool<T, U>::GetAt(int handle)
{
	PC_ONLY(if ((uint32)(handle >> 8) >=
		(uint32)GetSize()) return nil;) // -1: the original looks at the byte before the flags
	if (m_flags[handle >> 8] == (handle & 0xFF))
		return (T *)&m_entries[handle >> 8];
	return nil;
}
template<class T, class U> int32
CPool<T, U>::GetIndex(T *entry)
{
	int i = (U *)entry - m_entries;
	if ((uint32)i < (uint32)(m_size + POOL_RESERVE))
		return (i << 8) | m_flags[i];
	return -1;
}
template<class T, class U> int32
CPool<T, U>::GetJustIndex(T *entry)
{
	return (U *)entry - m_entries;
}
template<class T, class U> int32
CPool<T, U>::GetJustIndex_NoFreeAssert(T *entry)
{
	return (U *)entry - m_entries;
}
template<class T, class U> int32
CPool<T, U>::GetNoOfUsedSpaces() const
{
	int n = 0;
	for (int i = 0; i < m_size + POOL_RESERVE; i++)
		if (!GetIsFree(i))
			n++;
	return n;
}

#include "audioscriptobject.h"
typedef CPool<CPtrNode> CCPtrNodePool;
typedef CPool<CPed, CPlayerPed> CPedPool;
typedef CPool<CVehicle, CAutomobile> CVehiclePool;
typedef CPool<CObject, CCutsceneObject> CObjectPool;
typedef CPool<cAudioScriptObject> CAudioScriptObjectPool;

class CPools {
public: // declared in this order at 0x3D5AE0
	static CCPtrNodePool *ms_pPtrNodePool;
	static CPool<CEntryInfoNode> *ms_pEntryInfoNodePool;
	static CPedPool *ms_pPedPool;
	static CVehiclePool *ms_pVehiclePool;
	static CPool<CBuilding> *ms_pBuildingPool;
	static CPool<CTreadable> *ms_pTreadablePool;
	static CObjectPool *ms_pObjectPool;
	static CPool<CDummy> *ms_pDummyPool;
	static CAudioScriptObjectPool *ms_pAudioScriptObjectPool;
	static CCPtrNodePool *GetPtrNodePool() { return ms_pPtrNodePool; }
	static CPedPool *GetPedPool() { return ms_pPedPool; }
	static CVehiclePool *GetVehiclePool() { return ms_pVehiclePool; }
	static CObjectPool *GetObjectPool() { return ms_pObjectPool; }
	static CPool<CBuilding> *GetBuildingPool() { return ms_pBuildingPool; }
	static CPool<CTreadable> *GetTreadablePool() { return ms_pTreadablePool; }
	static CPool<CDummy> *GetDummyPool() { return ms_pDummyPool; }
	static void Initialise();
	static void CheckPoolsEmpty();
	static int32 GetPedRef(CPed *ped);
	static CPed *GetPed(int32 handle);
	static int32 GetVehicleRef(CVehicle *vehicle);
	static CVehicle *GetVehicle(int32 handle);
	static int32 GetObjectRef(CObject *object);
	static CObject *GetObject(int32 handle);
	static void MakeSureSlotInObjectPoolIsEmpty(int32 slot);
	static CAudioScriptObjectPool *GetAudioScriptObjectPool() { return ms_pAudioScriptObjectPool; }
};
