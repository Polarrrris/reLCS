// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "ped.h"
#include "rgba.h"
enum ePickupType {
	PICKUP_NONE = 0,
	PICKUP_IN_SHOP,
	PICKUP_ON_STREET,
	PICKUP_ONCE,
	PICKUP_ONCE_TIMEOUT,
	PICKUP_ONCE_TIMEOUT_SLOW,
	PICKUP_COLLECTABLE1,
	PICKUP_IN_SHOP_OUT_OF_STOCK,
	PICKUP_MONEY,
	PICKUP_MINE_INACTIVE,
	PICKUP_MINE_ARMED,
	PICKUP_NAUTICAL_MINE_INACTIVE,
	PICKUP_NAUTICAL_MINE_ARMED,
	PICKUP_FLOATINGPACKAGE,
	PICKUP_FLOATINGPACKAGE_FLOATING,
	PICKUP_ON_STREET_SLOW,
	PICKUP_ASSET_REVENUE,
	PICKUP_PROPERTY_LOCKED,
	PICKUP_PROPERTY_FORSALE,
	PICKUP_19,
	PICKUP_ONCE_TIMEOUT_SECONDS, // 20, name ours: the quantity is the time in seconds
	PICKUP_NUMOFTYPES
};
enum { NUMGENERALPICKUPS = 320, NUMPICKUPS = 336, NUMCOLLECTEDPICKUPS = 20, NUMPICKUPMESSAGES = 16 };
class CObject;
class CPickup {
public:
	CVector m_vecPos;
	float m_fRevenue; // 0x10
	CObject *m_pObject; // 0x14
	CObject *m_pExtraObject; // 0x18
	uint32 m_nQuantity; // 0x1C
	uint32 m_nTimer; // 0x20
	uint16 m_nMoneySpeed; // 0x24
	uint16 m_eModelIndex; // 0x26
	uint16 m_nIndex; // 0x28
	char m_sTextKey[8]; // 0x2A
	uint8 m_eType;  // 0x32
	uint8 m_bRemoved; // 0x33
	uint8 m_bWasAmmoCollected : 1; // 0x34
	uint8 m_bWasControlMessageShown : 1;
	uint8 unk_35;  // 0x35, cleared by CPickups::Init
	uint8 unk_36[0x1A];
	int8 m_nLastPickedUpBy; // 0x50, name ours (debug text "Last picked up by set to %d")
	uint8 unk_51[0xF];
	bool Update(CPlayerPed *player, CVehicle *vehicle, int32 playerId);
	bool HasPlayerPassedOverMe(float radius);
	bool PickupTheDamnPickup(CPlayerPed *player, CVehicle *vehicle, int32 playerId, uint8 unk);
	void ExtractAmmoFromPickup(CPlayerPed *player);
	void GetRidOfObjects();
	void GiveUsAPickUpObject(CObject **object, CObject **extraObject, int32 handle, int32 extraHandle);
	void Remove()
	{
		GetRidOfObjects();
		m_bRemoved = true;
		m_eType = PICKUP_NONE;
	}
	bool IsMine() { return m_eType >= PICKUP_MINE_INACTIVE && m_eType <= PICKUP_FLOATINGPACKAGE_FLOATING; }
	bool CanBePickedUp(CPlayerPed *player, int32 playerId);
}; // size 0x60 ok
struct tPickupMessage {
	CVector2D m_pos;
	eWeaponType m_weaponType; // 0x08
	CVector2D m_dist; // 0x0C
	CRGBA m_color;  // 0x14
	uint8 m_bOutOfStock : 1; // 0x18
	uint8 m_quantity; // 0x19
	uint16 money;  // 0x1A
}; // size 0x1C ok
class CPickups {
public:
	static void Init();
	static CPickup aPickUps[NUMPICKUPS]; // 410300
	static int32 aPickUpsCollected[NUMCOLLECTEDPICKUPS]; // 662218
	static tPickupMessage aMessages[NUMPICKUPMESSAGES]; // 662268
	static uint16 NumMessages; // 3d9da0
	static uint16 CollectedPickUpIndex; // 3d9da2
	static bool bPickUpcamActivated; // 3d9da4
	static CVehicle *pPlayerVehicle; // 3d9da8
	static uint32 StaticCamStartTime; // 3d9dac
	static CVector StaticCamCoors; // 418100
	static int32 PlayerOnWeaponPickup; // 3d4b2c
	static void Update();
	static int32 GenerateNewOne(CVector, uint32, uint8, uint32, uint32, bool, char *);
	static int32 GenerateNewOne_WeaponType(CVector, eWeaponType, uint8, uint32, bool, char *);
	static bool TryToMerge_WeaponType(CVector, eWeaponType, uint8, uint32, bool);
	static int32 ModelForWeapon(eWeaponType);
	static eWeaponType WeaponForModel(int32);
	static bool IsPickUpPickedUp(int32);
	static void RemovePickUp(int32);
	static float GetValue(int32);
	static void SetValue(int32, float);
	static void DoPickUpEffects(CEntity *);
	static void DoCollectableEffects(CEntity *);
	static void DoMoneyEffects(CEntity *);
	static void DoMineEffects(CEntity *);
	static void RenderPickUpText();
	static CPickup *FindPickUpForThisObject(CObject *);
	static void RemoveUnnecessaryPickups(const CVector &, float);
	static void CreateSomeMoney(CVector, int32);
	static bool TestForPickupsInBubble(CVector, float);
	static bool TestForPickupsInBubble_(
		CVector pos, float range) // the same as an inline function: stands in IS_ANY_PICKUP_AT_COORDS
	{
		CVector dist;
		bool bFound = false;
		for (int32 i = 0; i < NUMPICKUPS && !bFound; i++) {
			if (aPickUps[i].m_eType != PICKUP_NONE) {
				dist = aPickUps[i].m_vecPos - pos;
				if (dist.Magnitude() < range)
					bFound = true;
			}
		}
		return bFound;
	}
	static bool GivePlayerGoodiesWithPickUpMI(uint16, int32);
	static void PassTime(uint32);
	static void AddToCollectedPickupsArray(int32);
	static int32 GetNewUniquePickupIndex(int32);
	static int32 GetUniquePickupIndex(int32 index)
	{
		return index | (aPickUps[index].m_nIndex << 16);
	} // inline, name ours
	static int32 GetActualPickupIndex(int32);
	static void RemoveAllPickupsOfACertainWeaponGroupWithNoAmmo(eWeaponType);
	static bool CanPickUpInCar(uint32);
};
class CPacManPickups {
public:
	static void Init();
}; // 1caf20, empty
