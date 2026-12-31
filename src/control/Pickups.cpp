#include "pickups.h"
#include "world.h"
#include "pools.h"
#include "timer.h"
#include "camera.h"
#include "streaming.h"
#include "hud.h"
#include "text.h"
#include "font.h"
#include "statlines.h"
#include "messages.h"
#include "dmaudio.h"
#include "general.h"
#include "modelinfo.h"
#include "modelindices.h"
#include "ped.h"
#include "weapon.h"
#include "vehicle.h"
#include "object.h"
#include "playerinfo.h"
#include "game.h"
#include "garages.h"
#include "darkel.h"
#include "explosion.h"
#include "waterlevel.h"
#include "coronas.h"
#include "shadows.h"
#include "pointlights.h"
#include "render.h"
#include "script.h"
#include "debug.h"

#define HALFPI_ 1.57079637f
#define EFFECT_PI 3.13f // the turning objects use 6.26 for a full circle

int32 CPickups::PlayerOnWeaponPickup = 0;
int32 CollectPickupBuffer = 0;
uint16 CPickups::NumMessages;
uint16 CPickups::CollectedPickUpIndex;
bool CPickups::bPickUpcamActivated;
CVehicle *CPickups::pPlayerVehicle;
uint32 CPickups::StaticCamStartTime;

extern uint16 AmmoForWeapon[]; // 391EB0
extern uint16 AmmoForWeapon_OnStreet[]; // 391F00
extern int16 CostOfWeapon[]; // 391F50
struct tPickupColor {
	uint8 r, g, b;
	float unk;
};
extern tPickupColor aPickupColors[]; // 391FA0
extern char gString[];

void
CPickups::Init()
{
	NumMessages = 0;
	int16 i;
	for (i = 0; i < NUMPICKUPS; i++) {
		aPickUps[i].m_eType = PICKUP_NONE;
		aPickUps[i].m_nIndex = 1;
		aPickUps[i].m_pObject = nil;
		aPickUps[i].m_pExtraObject = nil;
		aPickUps[i].unk_35 = 0;
		aPickUps[i].m_nLastPickedUpBy = -1;
	}

	for (i = 0; i < NUMCOLLECTEDPICKUPS; i++)
		aPickUpsCollected[i] = 0;

	CollectedPickUpIndex = 0;
}

void
CPickups::Update()
{
	int32 span = 6;
	if (CPad::GetPad(0)->ForceCameraBehindPlayerJustDown())
		CollectPickupBuffer = span;
	else
		CollectPickupBuffer = Max(0, CollectPickupBuffer - 1);

	if (PlayerOnWeaponPickup)
		PlayerOnWeaponPickup = Max(0, PlayerOnWeaponPickup - 1);

	int32 frame = CTimer::m_FrameCounter % span;
	int32 i;
	for (i = frame * (NUMGENERALPICKUPS / span); i < (frame + 1) * (NUMGENERALPICKUPS / span); i++) {
		if (aPickUps[i].m_eType != PICKUP_NONE &&
			aPickUps[i].Update(FindPlayerPed(), FindPlayerVehicle(), CWorld::PlayerInFocus))
			AddToCollectedPickupsArray(i);
	}
	for (i = NUMGENERALPICKUPS; i < NUMPICKUPS; i++) {
		if (aPickUps[i].m_eType != PICKUP_NONE &&
			aPickUps[i].Update(FindPlayerPed(), FindPlayerVehicle(), CWorld::PlayerInFocus))
			AddToCollectedPickupsArray(i);
	}
}

int32
CPickups::GenerateNewOne(
	CVector pos, uint32 modelIndex, uint8 type, uint32 quantity, uint32 rate, bool highPriority, char *pText)
{
	if (CPools::GetObjectPool()->GetNoOfFreeSpaces() < 8) // new in LCS
		return -1;

	bool bFreeFound = false;
	int32 slot;

	if (type == PICKUP_FLOATINGPACKAGE || type == PICKUP_NAUTICAL_MINE_INACTIVE || highPriority) {
		slot = NUMPICKUPS - 1;
		while (slot >= 0 && aPickUps[slot].m_eType != PICKUP_NONE)
			slot--;
		if (slot >= 0)
			bFreeFound = true;
	}
	if (!bFreeFound) {
		slot = 0;
		while (slot < NUMGENERALPICKUPS && aPickUps[slot].m_eType != PICKUP_NONE)
			slot++;
		if (slot < NUMGENERALPICKUPS)
			bFreeFound = true;
	}

	if (!bFreeFound) {
		slot = 0;
		while (slot < NUMGENERALPICKUPS && aPickUps[slot].m_eType != PICKUP_MONEY)
			slot++;

		if (slot >= NUMGENERALPICKUPS) {
			slot = 0;
			while (slot < NUMGENERALPICKUPS && aPickUps[slot].m_eType != PICKUP_ONCE_TIMEOUT &&
				aPickUps[slot].m_eType != PICKUP_ONCE_TIMEOUT_SLOW)
				slot++;

			if (slot >= NUMGENERALPICKUPS)
				return -1;
		}
	}

	if (slot >= NUMPICKUPS)
		return -1;

	aPickUps[slot].m_eType = type;
	aPickUps[slot].m_bRemoved = false;
	aPickUps[slot].m_nQuantity = quantity;
	aPickUps[slot].m_nMoneySpeed = rate;
	aPickUps[slot].m_fRevenue = 0.0f;
	aPickUps[slot].m_nTimer = CTimer::GetTimeInMilliseconds();
	aPickUps[slot].m_nLastPickedUpBy = -1;
	aPickUps[slot].m_bWasAmmoCollected = highPriority;
	aPickUps[slot].m_bWasControlMessageShown = false;
	if (type == PICKUP_ONCE_TIMEOUT_SECONDS)
		aPickUps[slot].m_nTimer = CTimer::GetTimeInMilliseconds() + quantity * 1000;
	if (type == PICKUP_ONCE_TIMEOUT)
		aPickUps[slot].m_nTimer = CTimer::GetTimeInMilliseconds() + 20000;
	if (type == PICKUP_ONCE_TIMEOUT_SLOW)
		aPickUps[slot].m_nTimer = CTimer::GetTimeInMilliseconds() + 120000;
	if (type == PICKUP_MONEY)
		aPickUps[slot].m_nTimer = CTimer::GetTimeInMilliseconds() + 22000;
	if (type == PICKUP_MINE_INACTIVE || type == PICKUP_MINE_ARMED) {
		aPickUps[slot].m_eType = PICKUP_MINE_INACTIVE;
		aPickUps[slot].m_nTimer = CTimer::GetTimeInMilliseconds() + 1500;
	}
	if (type == PICKUP_NAUTICAL_MINE_INACTIVE || type == PICKUP_NAUTICAL_MINE_ARMED) {
		aPickUps[slot].m_eType = PICKUP_NAUTICAL_MINE_INACTIVE;
		aPickUps[slot].m_nTimer = CTimer::GetTimeInMilliseconds() + 1500;
	}
	aPickUps[slot].m_eModelIndex = modelIndex;
	if (pText)
		strncpy(aPickUps[slot].m_sTextKey, pText, 8);
	else
		aPickUps[slot].m_sTextKey[0] = '\0';

	aPickUps[slot].m_vecPos = pos;
	aPickUps[slot].GiveUsAPickUpObject(&aPickUps[slot].m_pObject, &aPickUps[slot].m_pExtraObject, -1, -1);
	if (aPickUps[slot].m_pObject)
		CWorld::Add(aPickUps[slot].m_pObject);
	if (aPickUps[slot].m_pExtraObject)
		CWorld::Add(aPickUps[slot].m_pExtraObject);
	return GetNewUniquePickupIndex(slot);
}

int32
CPickups::GenerateNewOne_WeaponType(
	CVector pos, eWeaponType weaponType, uint8 type, uint32 quantity, bool highPriority, char *pText)
{
	return GenerateNewOne(pos, ModelForWeapon(weaponType), type, quantity, 0, highPriority, pText);
}

bool
CPickups::TryToMerge_WeaponType(CVector pos, eWeaponType weapon, uint8 type, uint32 quantity, bool unused)
{
	int32 model = ModelForWeapon(weapon);
	for (int i = 0; i < NUMPICKUPS; i++) {
		if (aPickUps[i].m_eType == type && aPickUps[i].m_eModelIndex == model) {
			if ((aPickUps[i].m_vecPos - pos).Magnitude() < 7.5f) {
				aPickUps[i].m_nQuantity += quantity;
				return true;
			}
		}
	}
	return false;
}

int32
CPickups::ModelForWeapon(eWeaponType weaponType)
{
	return CWeaponInfo::GetWeaponInfo(weaponType)->m_nModelId;
}

eWeaponType
CPickups::WeaponForModel(int32 model)
{
	if (model == gpModelIndices->MI_PICKUP_BODYARMOUR)
		return WEAPONTYPE_ARMOUR;
	if (model == gpModelIndices->MI_PICKUP_HEALTH)
		return WEAPONTYPE_HEALTH;
	if (model == gpModelIndices->MI_PICKUP_ADRENALINE)
		return WEAPONTYPE_ARMOUR;
	if (model != -1)
		return (eWeaponType)((CWeaponModelInfo *)CModelInfo::GetModelInfo(model))->GetWeaponInfo();
	return WEAPONTYPE_UNARMED;
}

bool
CPickups::IsPickUpPickedUp(int32 pickupId)
{
	for (uint32 i = 0; i < NUMCOLLECTEDPICKUPS; i++) {
		if (aPickUpsCollected[i] == pickupId) {
			aPickUpsCollected[i] = 0;
			return true;
		}
	}
	return false;
}

void
CPickups::RemovePickUp(int32 pickupIndex)
{
	int32 index = GetActualPickupIndex(pickupIndex);
	if (index == -1)
		return;

	if (aPickUps[index].m_pObject) {
		CWorld::Remove(aPickUps[index].m_pObject);
		delete aPickUps[index].m_pObject;
		aPickUps[index].m_pObject = nil;
	}
	if (aPickUps[index].m_pExtraObject) {
		CWorld::Remove(aPickUps[index].m_pExtraObject);
		delete aPickUps[index].m_pExtraObject;
		aPickUps[index].m_pExtraObject = nil;
	}
	aPickUps[index].m_eType = PICKUP_NONE;
	aPickUps[index].m_bRemoved = true;
}

float
CPickups::GetValue(int32 pickupIndex)
{
	int32 index = GetActualPickupIndex(pickupIndex);
	float value;
	if (index == -1)
		value = 0.0f;
	else
		value = aPickUps[index].m_fRevenue;
	return value;
}

void
CPickups::SetValue(int32 pickupIndex, float value)
{
	int32 index = GetActualPickupIndex(pickupIndex);
	if (index == -1)
		return;
	aPickUps[index].m_fRevenue = value;
}

void
ModifyStringLabelForControlSetting(char *str)
{
	int32 len = strlen(str);
	if (len <= 2)
		return;

	if (str[len - 2] != '_')
		return;

	switch (CPad::GetPad(0)->Mode) {
	case 0:
	case 1: str[len - 1] = 'L'; break;
	case 3: str[len - 1] = 'T'; break;
	case 4: str[len - 1] = 'C'; break;
	default: return;
	}
}

inline bool
CPickup::CanBePickedUp(CPlayerPed *player, int32 playerId)
{
	return (m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_BODYARMOUR ||
			   player->m_fArmour <= CWorld::Players[playerId].m_nMaxArmour - 0.2f) &&
		(m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_HEALTH ||
			player->m_fHealth <= CWorld::Players[playerId].m_nMaxHealth - 0.2f) &&
		(m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_BRIBE || player->m_Wanted.m_nWantedLevel != 0) &&
		(m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_KILLFRENZY || !CTheScripts::IsPlayerOnAMission()) &&
		(m_eType != PICKUP_ASSET_REVENUE || m_fRevenue >= 10.0f);
}

bool
CPickup::Update(CPlayerPed *player, CVehicle *vehicle, int32 playerId)
{
	bool result = false;
	float waterLevel;

	if (m_pObject) {
		m_pObject->SetPosition(m_vecPos);
		if (m_pExtraObject)
			m_pExtraObject->SetPosition(m_vecPos);
	}
	if (m_eType == PICKUP_ASSET_REVENUE) {
		uint32 timePassed = CTimer::GetTimeInMilliseconds() - m_nTimer;
		m_nTimer = CTimer::GetTimeInMilliseconds();
		if ((FindPlayerCoors() - m_vecPos).Magnitude() > 10.0f)
			m_fRevenue += (float)(timePassed * m_nMoneySpeed) / SQR(1200.0f);
		float *pRevenue = &m_fRevenue;
		m_fRevenue = MinOp((float)m_nQuantity, *pRevenue);
		if (m_fRevenue < 10.0f)
			m_pObject->m_nCostValue = 0;
		else
			m_pObject->m_nCostValue = m_fRevenue;
	}

	if (!m_bRemoved) {
		if (!m_pObject) {
			GiveUsAPickUpObject(&m_pObject, &m_pExtraObject, -1, -1);
			if (m_pObject)
				CWorld::Add(m_pObject);
			if (m_pExtraObject)
				CWorld::Add(m_pExtraObject);
		}
		if (m_pObject) {
			if (IsMine()) {
				switch (m_eType) {
				case PICKUP_MINE_INACTIVE:
					if (vehicle != nil &&
						!vehicle->IsSphereTouchingVehicle(
							m_pObject->GetPosition().x, m_pObject->GetPosition().y, m_pObject->GetPosition().z, 2.0f)) {
						m_eType = PICKUP_MINE_ARMED;
						m_nTimer = CTimer::GetTimeInMilliseconds() + 10000;
					}
					break;
				case PICKUP_NAUTICAL_MINE_ARMED:
					if (CWaterLevel::GetWaterLevel(
							m_pObject->px, m_pObject->py, m_pObject->pz + 5.0f, &waterLevel, false))
						m_pObject->pz = waterLevel + 0.6f;
					m_pObject->GetMatrix().UpdateRW();
					m_pObject->UpdateRslNode();
					// fall through
				case PICKUP_MINE_ARMED: {
					bool explode = CTimer::GetTimeInMilliseconds() > m_nTimer;
					CVehiclePool *pool = CPools::GetVehiclePool();
					int i = pool->GetSize();
					while (i--) {
						CVehicle *pVehicle = pool->GetSlot(i);
						if (pVehicle &&
							pVehicle->IsSphereTouchingVehicle(m_pObject->GetPosition().x, m_pObject->GetPosition().y,
								m_pObject->GetPosition().z, 1.5f))
							explode = true;
					}
					if (explode) {
						CExplosion::AddExplosion(
							nil, nil, EXPLOSION_MINE, m_pObject->GetPosition(), 0, true, true, false);
						Remove();
					}
				} break;
				case PICKUP_NAUTICAL_MINE_INACTIVE:
					if (CWaterLevel::GetWaterLevel(
							m_pObject->px, m_pObject->py, m_pObject->pz + 5.0f, &waterLevel, false))
						m_pObject->pz = waterLevel + 0.6f;
					m_pObject->GetMatrix().UpdateRW();
					m_pObject->UpdateRslNode();
					{
						bool touched = false;
						CVehiclePool *pool = CPools::GetVehiclePool();
						int i = pool->GetSize();
						while (i--) {
							CVehicle *pVehicle = pool->GetSlot(i);
							if (pVehicle &&
								pVehicle->IsSphereTouchingVehicle(m_pObject->GetPosition().x,
									m_pObject->GetPosition().y, m_pObject->GetPosition().z, 2.0f))
								touched = true;
						}
						if (!touched) {
							m_eType = PICKUP_NAUTICAL_MINE_ARMED;
							m_nTimer = CTimer::GetTimeInMilliseconds() + 10000;
						}
					}
					break;
				case PICKUP_FLOATINGPACKAGE:
					m_pObject->m_vecMoveSpeed.z -= CTimer::GetTimeStep() * 0.01f;
					m_pObject->SetPosition(
						m_pObject->GetPosition() + CTimer::GetTimeStep() * m_pObject->m_vecMoveSpeed);
					m_pObject->GetMatrix().UpdateRW();
					m_pObject->UpdateRslNode();
					if (CWaterLevel::GetWaterLevel(
							m_pObject->px, m_pObject->py, m_pObject->pz + 5.0f, &waterLevel, false) &&
						m_pObject->pz <= waterLevel)
						m_eType = PICKUP_FLOATINGPACKAGE_FLOATING;
					break;
				case PICKUP_FLOATINGPACKAGE_FLOATING:
					if (CWaterLevel::GetWaterLevel(
							m_pObject->px, m_pObject->py, m_pObject->pz + 5.0f, &waterLevel, false))
						m_pObject->pz = waterLevel;
					m_pObject->GetMatrix().UpdateRW();
					m_pObject->UpdateRslNode();
					if (vehicle != nil &&
						vehicle->IsSphereTouchingVehicle(
							m_pObject->GetPosition().x, m_pObject->GetPosition().y, m_pObject->GetPosition().z, 2.0f)) {
						Remove();
						result = true;
						DMAudio.PlayFrontEndSound(SOUND_PICKUP_FLOAT_PACKAGE, 0);
					}
					break;
				}
			} else {
				bool isPickupTouched = false;
				if (CPickups::CanPickUpInCar(m_pObject->GetModelIndex())) {
					if (vehicle)
						isPickupTouched = vehicle->IsSphereTouchingVehicle(m_pObject->GetPosition().x,
											  m_pObject->GetPosition().y, m_pObject->GetPosition().z, 2.0f) != false;
					else
						isPickupTouched = HasPlayerPassedOverMe(1.8f) != false;
				} else if (!vehicle)
					isPickupTouched = HasPlayerPassedOverMe(1.8f) != false;
				if (player->m_fHealth <= 0.0f)
					isPickupTouched = false;

				if (isPickupTouched) {
					eWeaponType weaponType = CPickups::WeaponForModel(m_pObject->GetModelIndex());
					if (weaponType < WEAPONTYPE_TOTALWEAPONS) {
						if (CDarkel::FrenzyOnGoing() && m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_BRIBE &&
							m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_HEALTH &&
							m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_BODYARMOUR &&
							m_pObject->GetModelIndex() != gpModelIndices->MI_MONEY) {
							isPickupTouched = false;
							m_bWasControlMessageShown = false;
						} else if (weaponType < WEAPONTYPE_TOTALWEAPONS && weaponType != WEAPONTYPE_UNARMED) {
							CWeaponInfo *info = CWeaponInfo::GetWeaponInfo(weaponType);
							int32 slot = info->m_nWeaponSlot;
							CWeaponInfo *playerInfo =
								CWeaponInfo::GetWeaponInfo(FindPlayerPed()->m_weapons[slot].m_eWeaponType);
							eWeaponType playerWeapon = FindPlayerPed()->m_weapons[slot].m_eWeaponType;
							if (playerWeapon != weaponType) {
								if (info->m_nWeaponSlot == playerInfo->m_nWeaponSlot &&
									FindPlayerPed()->m_weapons[slot].GetAmmoTotal() <= 0)
									isPickupTouched = true;
								else if (!CStreaming::HasModelLoaded(m_pObject->GetModelIndex()))
									isPickupTouched = false;
								else if (playerWeapon == WEAPONTYPE_UNARMED) {
									if (CTimer::GetTimeInMilliseconds() -
											FindPlayerPed()->m_nPadDownPressedInMilliseconds <
										1500) {
										CPickups::PlayerOnWeaponPickup = 6;
										isPickupTouched = false;
									}
								} else {
									CPickups::PlayerOnWeaponPickup = 6;
									if (CWeaponInfo::IsWeaponSlotAmmoMergeable(slot)) {
										if (m_eType == PICKUP_ONCE_TIMEOUT || m_eType == PICKUP_ONCE ||
											m_eType == PICKUP_ON_STREET) {
											ExtractAmmoFromPickup(player);
											FindPlayerPed()->m_weapons[slot].Reload();
										}
									}
									if (!m_bWasControlMessageShown) {
										CHud::SetHelpMessage(TheText.Get("PU_CF"), false, false, true);
										m_bWasControlMessageShown = true;
									}
									if (CollectPickupBuffer == 0)
										isPickupTouched = false;
									else if (m_bWasControlMessageShown)
										CHud::SetHelpMessage(nil, false, false, true);
									if (CTimer::GetTimeInMilliseconds() -
											FindPlayerPed()->m_nPadDownPressedInMilliseconds <
										1500)
										isPickupTouched = false;
								}
							}
						}
					}
				} else if (m_bWasControlMessageShown) {
					CHud::SetHelpMessage(nil, false, false, true);
					m_bWasControlMessageShown = false;
				}
				if (isPickupTouched &&
					(m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_BODYARMOUR ||
						player->m_fArmour <= CWorld::Players[playerId].m_nMaxArmour - 0.2f) &&
					(m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_HEALTH ||
						player->m_fHealth <= CWorld::Players[playerId].m_nMaxHealth - 0.2f) &&
					(m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_BRIBE ||
						player->m_Wanted.m_nWantedLevel != 0) &&
					(m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_KILLFRENZY ||
						!CTheScripts::IsPlayerOnAMission()) &&
					(m_eType != PICKUP_ASSET_REVENUE || m_fRevenue >= 10.0f)) {
					m_nLastPickedUpBy = playerId;
					DebugPrintf("Last picked up by set to %d\n", m_nLastPickedUpBy);
					result = PickupTheDamnPickup(player, vehicle, playerId, 100);
					if (m_bWasControlMessageShown && result)
						CHud::SetHelpMessage(nil, false, false, true);
				}
			}

			if (!m_bRemoved &&
				(m_eType == PICKUP_ONCE_TIMEOUT_SECONDS || m_eType == PICKUP_ONCE_TIMEOUT ||
					m_eType == PICKUP_ONCE_TIMEOUT_SLOW || m_eType == PICKUP_MONEY) &&
				CTimer::GetTimeInMilliseconds() > m_nTimer)
				Remove();
		}
	} else {
		int32 shopType = PICKUP_IN_SHOP; //! GUESS: the original has the 1 in a register before the time is looked at
		if (CTimer::GetTimeInMilliseconds() > m_nTimer) {
			float dist = (FindPlayerCoors().x - m_vecPos.x) * (FindPlayerCoors().x - m_vecPos.x) +
				(FindPlayerCoors().y - m_vecPos.y) * (FindPlayerCoors().y - m_vecPos.y);
			if (dist > 100.0f || m_eType == shopType && dist > 2.4f) {
				GiveUsAPickUpObject(&m_pObject, &m_pExtraObject, -1, -1);
				if (m_pObject) {
					CWorld::Add(m_pObject);
					m_bRemoved = false;
					if (m_pExtraObject)
						CWorld::Add(m_pExtraObject);
				}
			}
		}
	}
	return result;
}

bool
CPickup::HasPlayerPassedOverMe(float radius)
{
	CVector playerPos = FindPlayerPed()->GetPosition();
	CVector pos = m_vecPos;
	if (__builtin_fabsf(playerPos.z - pos.z) < 2.0f) {
		return (playerPos.x - pos.x) * (playerPos.x - pos.x) + (playerPos.y - pos.y) * (playerPos.y - pos.y) < radius;
	}
	return false;
}

bool
CPickup::PickupTheDamnPickup(CPlayerPed *player, CVehicle *vehicle, int32 playerId, uint8 unk)
{
	DebugPrintf("~~~~~ Player %d Picking up an item\n", playerId);
	if (!m_pObject) {
		DebugPrintf("Something, somewhere has gone horribly wrong.. %x\n", this);
		return false;
	}
	bool result = false;
	if (m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_PROPERTY &&
		m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_PROPERTY_FORSALE)
		CPad::GetPad(0)->StartShake(120, 100);
	eWeaponType weaponType = CPickups::WeaponForModel(m_pObject->GetModelIndex());
	switch (m_eType) {
	case PICKUP_IN_SHOP:
		if (CWorld::Players[playerId].m_nMoney >= CostOfWeapon[weaponType]) {
			if (!CPickups::GivePlayerGoodiesWithPickUpMI(m_pObject->GetModelIndex(), playerId)) {
				if (!player->DoesPlayerWantNewWeapon(weaponType, false))
					break;
				player->GiveWeapon(weaponType, AmmoForWeapon[weaponType], true);
				player->m_nSelectedWepSlot = player->GetWeaponSlot(weaponType);
				DMAudio.PlayFrontEndSound(SOUND_PICKUP_WEAPON_BOUGHT, m_pObject->GetModelIndex() - MI_GRENADE);
			}
			CWorld::Players[playerId].m_nMoney -= CostOfWeapon[weaponType];
			result = true;
			GetRidOfObjects();
			m_nTimer = CTimer::GetTimeInMilliseconds() + 5000;
			m_bRemoved = true;
		} else
			CGarages::TriggerMessage("PU_MONY", -1, 6000, -1);
		break;
	case PICKUP_ON_STREET:
	case PICKUP_ON_STREET_SLOW:
		if (playerId >= 0 && !CPickups::GivePlayerGoodiesWithPickUpMI(m_pObject->GetModelIndex(), playerId)) {
			if (!player->DoesPlayerWantNewWeapon(weaponType, false))
				break;
			if (weaponType != WEAPONTYPE_UNARMED) {
				if (m_nQuantity != 0)
					player->GiveWeapon(weaponType, m_nQuantity, true);
				else if (!m_bWasAmmoCollected)
					player->GiveWeapon(weaponType, AmmoForWeapon_OnStreet[weaponType], true);
				else
					player->GiveWeapon(weaponType, 0, true);
				if (player->m_nSelectedWepSlot == player->GetWeaponSlot(WEAPONTYPE_UNARMED))
					player->m_nSelectedWepSlot = player->GetWeaponSlot(weaponType);
				DMAudio.PlayFrontEndSound(SOUND_PICKUP_WEAPON, m_pObject->GetModelIndex() - MI_GRENADE);
			} else if (m_pObject->GetModelIndex() == gpModelIndices->MI_PICKUP_CAMERA && vehicle != nil) {
				DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
				CPickups::bPickUpcamActivated = true;
				CPickups::pPlayerVehicle = FindPlayerVehicle();
				CPickups::StaticCamCoors = m_pObject->GetPosition();
				CPickups::StaticCamStartTime = CTimer::GetTimeInMilliseconds();
			}
		}
		switch (m_eType) {
		case PICKUP_ON_STREET: m_nTimer = CTimer::GetTimeInMilliseconds() + 30000; break;
		case PICKUP_ON_STREET_SLOW:
			if (m_pObject->GetModelIndex() == gpModelIndices->MI_PICKUP_BRIBE)
				m_nTimer = CTimer::GetTimeInMilliseconds() + 300000;
			else
				m_nTimer = CTimer::GetTimeInMilliseconds() + 360000;
			break;
		}
		GetRidOfObjects();
		result = true;
		m_bRemoved = true;
		DebugPrintf("REMOVED WEAPON FROM WORLD\n");
		break;
	case PICKUP_ONCE:
	case PICKUP_ONCE_TIMEOUT:
	case PICKUP_ONCE_TIMEOUT_SLOW:
		if (playerId >= 0 && !CPickups::GivePlayerGoodiesWithPickUpMI(m_pObject->GetModelIndex(), playerId)) {
			if (!player->DoesPlayerWantNewWeapon(weaponType, false)) {
				ExtractAmmoFromPickup(player);
				break;
			}
			if (weaponType != WEAPONTYPE_UNARMED) {
				if (m_nQuantity != 0)
					player->GiveWeapon(weaponType, m_nQuantity, true);
				else if (m_bWasAmmoCollected)
					player->GiveWeapon(weaponType, 0, true);
				else
					player->GiveWeapon(weaponType, AmmoForWeapon[weaponType], true);
				if (player->m_nSelectedWepSlot == player->GetWeaponSlot(WEAPONTYPE_UNARMED))
					player->m_nSelectedWepSlot = player->GetWeaponSlot(weaponType);
			}
			if (m_pObject->GetModelIndex() != gpModelIndices->MI_PICKUP_SAVEGAME)
				DMAudio.PlayFrontEndSound(SOUND_PICKUP_WEAPON, m_pObject->GetModelIndex() - MI_GRENADE);
			else
				DMAudio.PlayFrontEndSound(SOUND_FRONTEND_MENU_STARTING, 0);
		}
		result = true;
		Remove();
		break;
	case PICKUP_COLLECTABLE1:
		CWorld::Players[playerId].m_nCollectedPackages++;
		CWorld::Players[playerId].m_nMoney += 100;
		if (CWorld::Players[playerId].m_nCollectedPackages == CWorld::Players[playerId].m_nTotalPackages) {
			debug("All collectables have been picked up\n");
			CGarages::TriggerMessage("CO_ALL", -1, 5000, -1);
			CWorld::Players[CWorld::PlayerInFocus].m_nMoney += 100000;
		} else
			CGarages::TriggerMessage("CO_ONE", CWorld::Players[CWorld::PlayerInFocus].m_nCollectedPackages, 5000,
				CWorld::Players[CWorld::PlayerInFocus].m_nTotalPackages);
		result = true;
		Remove();
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_HIDDEN_PACKAGE, 0);
		break;
	case PICKUP_MONEY:
		CWorld::Players[playerId].m_nMoney += m_nQuantity;
		sprintf(gString, "$%d", m_nQuantity);
		result = true;
		Remove();
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_MONEY, 0);
		player->Say(SOUND_PED_MUGGING);
		break;
	case PICKUP_ASSET_REVENUE:
		CWorld::Players[playerId].m_nMoney += m_fRevenue;
		m_fRevenue = 0.0f;
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_MONEY, 0);
		break;
	case PICKUP_PROPERTY_LOCKED:
		if (!m_bWasControlMessageShown) {
			m_bWasControlMessageShown = true;
			CHud::SetHelpMessage(TheText.Get(m_sTextKey), false, false, true);
		}
		break;
	case PICKUP_PROPERTY_FORSALE:
		AmmoForWeapon[weaponType] = AmmoForWeapon[weaponType]; //! FAKE: no effect; one more use of weaponType surely
																//! stood somewhere in this function
		ModifyStringLabelForControlSetting(m_sTextKey);
		CMessages::InsertNumberInString(TheText.Get(m_sTextKey), m_nQuantity, 0, 0, 0, 0, 0, gUString);
		if (!CHud::IsHelpMessageBeingDisplayed())
			CHud::SetHelpMessage(gUString, false, false, true);
		if (CollectPickupBuffer == 0)
			break;
		if (CTheScripts::IsPlayerOnAMission())
			CHud::SetHelpMessage(TheText.Get("PROP_2"), true, false, true);
		else if (CWorld::Players[CWorld::PlayerInFocus].m_nMoney >= m_nQuantity) {
			CWorld::Players[CWorld::PlayerInFocus].m_nMoney -= m_nQuantity;
			CHud::SetHelpMessage(nil, true, false, true);
			result = true;
			Remove();
		} else
			CHud::SetHelpMessage(TheText.Get("PROP_1"), true, false, true);
		break;
	case PICKUP_19:
	case PICKUP_ONCE_TIMEOUT_SECONDS: break;
	}
	return result;
}

void
CPickup::ExtractAmmoFromPickup(CPlayerPed *player)
{
	eWeaponType weaponType = CPickups::WeaponForModel(m_pObject->GetModelIndex());
	int32 slot = CWeaponInfo::GetWeaponInfo(weaponType)->m_nWeaponSlot;
	if (m_eType == PICKUP_IN_SHOP || !CWeaponInfo::IsWeaponSlotAmmoMergeable(slot))
		return;
	if (m_nQuantity != 0) {
		player->GrantAmmo(weaponType, m_nQuantity);
		DMAudio.PlayOneShot(player->m_audioEntityId, SOUND_WEAPON_RELOAD, (uint32)weaponType);
	} else if (!m_bWasAmmoCollected) {
		player->GrantAmmo(weaponType, AmmoForWeapon_OnStreet[weaponType]);
		DMAudio.PlayOneShot(player->m_audioEntityId, SOUND_WEAPON_RELOAD, (uint32)weaponType);
	}
	m_nQuantity = 0;
	m_bWasAmmoCollected = true;
}

void
CPickup::GetRidOfObjects()
{
	if (m_pObject) {
		CWorld::Remove(m_pObject);
		delete m_pObject;
		m_pObject = nil;
	}
	if (m_pExtraObject) {
		CWorld::Remove(m_pExtraObject);
		delete m_pExtraObject;
		m_pExtraObject = nil;
	}
}

void
CPickups::DoPickUpEffects(CEntity *entity)
{
	int16 colorId = 0;
	CPickup *pickup = FindPickUpForThisObject((CObject *)entity);
	bool doOuterGlow = true;
	bool doInnerGlow = false;
	if (!pickup)
		return;

	if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_KILLFRENZY) {
		if (CTheScripts::IsPlayerOnAMission() || CDarkel::FrenzyOnGoing())
			entity->bDoNotRender = true;
		else
			entity->bDoNotRender = false;
	}

	if (entity->bDoNotRender == false) {
		if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_ADRENALINE ||
			entity->GetModelIndex() == gpModelIndices->MI_PICKUP_CAMERA) {
			colorId = 37;
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_BODYARMOUR) {
			colorId = WEAPONTYPE_ARMOUR;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_BRIBE) {
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_INFO ||
			entity->GetModelIndex() == gpModelIndices->MI_PICKUP_KILLFRENZY) {
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_HEALTH ||
			entity->GetModelIndex() == gpModelIndices->MI_PICKUP_BONUS) {
			doOuterGlow = false;
			doInnerGlow = true;
			colorId = WEAPONTYPE_HEALTH;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_PROPERTY) {
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_PROPERTY_FORSALE) {
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_REVENUE) {
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_SAVEGAME) {
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_CLOTHES) {
			doOuterGlow = false;
			doInnerGlow = true;
			colorId = 37;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_RACE[0]) {
			doOuterGlow = false;
			doInnerGlow = true;
			colorId = 37;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_RACE[1]) {
			doOuterGlow = false;
			doInnerGlow = true;
			colorId = 37;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_RACE[2]) {
			doOuterGlow = false;
			doInnerGlow = true;
			colorId = 37;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_RACE[3]) {
			doInnerGlow = true;
			doOuterGlow = false;
		} else if (entity->GetModelIndex() == gpModelIndices->MI_PICKUP_RACE[4]) {
			doInnerGlow = true;
			doOuterGlow = false;
		} else
			colorId = WeaponForModel(entity->GetModelIndex());

		CVector pos = pickup->m_vecPos;
		if (doOuterGlow) {
			bool corona1 = false;
			bool corona2 = false;
			int timerVal = (CTimer::GetTimeInMilliseconds() >> 9) & 7;

			if (timerVal < 3)
				corona1 = false;
			else if (timerVal == 3)
				corona1 = (CGeneral::GetRandomNumber() & 3) != 0;
			else
				corona1 = true;

			timerVal = (timerVal - 1) & 7;
			if (timerVal < 3)
				corona2 = false;
			else if (timerVal == 3)
				corona2 = (CGeneral::GetRandomNumber() & 3) != 0;
			else
				corona2 = true;

			if (((CObject *)entity)->bAmmoCollected) {
				corona2 = false;
				corona1 = false;
			}

			if (corona1) {
				CCoronas::RegisterCorona((uintptr)entity, aPickupColors[colorId].r * 0.45f,
					aPickupColors[colorId].g * 0.45f, aPickupColors[colorId].b * 0.45f, 255, pos, -0.76f, 65.0f,
					CCoronas::TYPE_HEX, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF,
					CCoronas::STREAK_OFF, 0.0f, false, -0.4f);
				CShadows::StoreStaticShadow((uint32)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f,
					0.0f, -2.0f, 0, aPickupColors[colorId].r * 0.3f, aPickupColors[colorId].g * 0.3f,
					aPickupColors[colorId].b * 0.3f, 4.0f, 1.0f, 40.0f, false, 0.0f);
				CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f),
					(CGeneral::GetRandomNumber() & 0xF) * 0.1f + 3.0f, aPickupColors[colorId].r / 256.0f,
					aPickupColors[colorId].g / 256.0f, aPickupColors[colorId].b / 256.0f, CPointLights::FOG_NONE, true);
			} else
				CCoronas::RegisterCorona((uintptr)entity, 0, 0, 0, 255, pos, -0.57f, 65.0f, CCoronas::TYPE_HEX,
					CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);

			if (corona2) {
				CCoronas::RegisterCorona((uintptr)entity + 1, aPickupColors[colorId].r * 0.55f,
					aPickupColors[colorId].g * 0.55f, aPickupColors[colorId].b * 0.55f, 255, pos, -0.6f, 65.0f,
					CCoronas::TYPE_HEX, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF,
					CCoronas::STREAK_OFF, 0.0f, false, -0.4f);
				if (!corona1)
					CShadows::StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f,
						0.0f, 0.0f, -2.0f, 0, aPickupColors[colorId].r * 0.25f, aPickupColors[colorId].g * 0.25f,
						aPickupColors[colorId].b * 0.25f, 4.0f, 1.0f, 40.0f, false, 0.0f);
			} else
				CCoronas::RegisterCorona((uintptr)entity + 1, 0, 0, 0, 255, pos, -0.45f, 65.0f, CCoronas::TYPE_HEX,
					CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
		}

		CObject *object = (CObject *)entity;
		if (object->bPickupObjWithMessage || object->bOutOfStock || object->m_nBonusValue || object->m_nCostValue) {
			float dist = Sqrt(SQR(TheCamera.GetPosition().x - entity->GetPosition().x) +
				SQR(TheCamera.GetPosition().y - entity->GetPosition().y));
			const float MAXDIST = 14.0f;

			if (dist < MAXDIST && NumMessages < NUMPICKUPMESSAGES) {
				CVector vecOut;
				float fDistX, fDistY;
				if (CSprite::CalcScreenCoors(
						CVector(entity->GetPosition().x, entity->GetPosition().y, entity->GetPosition().z + 1.2f),
						&vecOut, &fDistX, &fDistY, true)) {
					aMessages[NumMessages].m_pos.x = vecOut.x * 0.75f;
					aMessages[NumMessages].m_pos.y = vecOut.y;
					aMessages[NumMessages].m_dist.x = fDistX;
					aMessages[NumMessages].m_dist.y = fDistY;
					aMessages[NumMessages].m_weaponType = WeaponForModel(entity->GetModelIndex());
					aMessages[NumMessages].m_color.r = aPickupColors[colorId].r;
					aMessages[NumMessages].m_color.g = aPickupColors[colorId].g;
					aMessages[NumMessages].m_color.b = aPickupColors[colorId].b;
					aMessages[NumMessages].m_color.a = (1.0f - dist / MAXDIST) * 255.0f;
					if (object->bOutOfStock)
						aMessages[NumMessages].m_bOutOfStock = true;
					else
						aMessages[NumMessages].m_bOutOfStock = false;
					aMessages[NumMessages].m_quantity = object->m_nBonusValue;
					aMessages[NumMessages].money = object->m_nCostValue;
					NumMessages++;
				}
			}
		}

		uint32 model = entity->GetModelIndex();
		CColModel *colModel = entity->GetColModel();
		float lengthY = colModel->boundingBox.GetMax().y - colModel->boundingBox.GetMin().y;
		float lengthX = -colModel->boundingBox.min.x + colModel->boundingBox.max.x;
		float lengthZ = colModel->boundingBox.GetMax().z - colModel->boundingBox.GetMin().z;
		float maxDimension = FMax(FMax(lengthZ, lengthY), lengthX);
		if (maxDimension <= 0.0f)
			return;

		float scale = Max(1.0f, 1.2f / maxDimension);
		scale = (scale - 1.0f) * 0.6f + 1.0f;
		if (model == MI_MINIGUN || model == MI_MINIGUN2)
			scale = 1.2f;

		float angle = (float)(CTimer::GetTimeInMilliseconds() & 0x7FF) * (2.0f * EFFECT_PI / 0x800);
		float c = cosf(angle) * scale;
		float s = sinf(angle) * scale;
		entity->rx = c;
		entity->ry = s;
		entity->rz = 0.0f;
		entity->fx = -s;
		entity->fy = c;
		entity->fz = 0.0f;
		entity->ux = 0.0f;
		entity->uy = 0.0f;
		entity->uz = scale;

		if (entity->GetModelIndex() == MI_MINIGUN2) {
			CMatrix matrix1;
			//! GUESS: unused, inferred from the size of the frame
			CMatrix matrix2;
			entity->px = pickup->m_vecPos.x;
			entity->py = pickup->m_vecPos.y;
			entity->pz = pickup->m_vecPos.z;
			matrix1.SetRotateX(0.0f);
			matrix1.Rotate(DEGTORAD(4.477f), DEGTORAD(-29.731f), DEGTORAD(-1.064f));
			matrix1.Translate(CVector(0.829f, -0.001f, 0.226f));
			*(CMatrix *)entity = *(CMatrix *)entity * matrix1;
		}

		if (doOuterGlow) {
			CVector scale;
			CVector pos;
			if (lengthX == maxDimension)
				scale = CVector(
					entity->GetColModel()->boundingBox.max.x - entity->GetColModel()->boundingBox.min.x, 0.0f, 0.0f);
			else if (lengthY == maxDimension)
				scale = CVector(
					0.0f, entity->GetColModel()->boundingBox.max.y - entity->GetColModel()->boundingBox.min.y, 0.0f);
			else
				scale = CVector(
					0.0f, 0.0f, entity->GetColModel()->boundingBox.max.z - entity->GetColModel()->boundingBox.min.z);

			for (int i = 0; i < 4; i++) {
				pos = scale * ((float)i / 3.0f);
				pos = *entity * pos;
				CCoronas::RegisterCorona((uintptr)entity + 8 + i, aPickupColors[colorId].r * 0.15f,
					aPickupColors[colorId].g * 0.15f, aPickupColors[colorId].b * 0.15f, 255, pos, -1.0f, 65.0f,
					CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF,
					CCoronas::STREAK_OFF, 0.0f, false, -0.5f);
			}
		}

		if (doInnerGlow)
			CCoronas::RegisterCorona((uintptr)entity + 9, 82, 94, 150, 255, entity->GetPosition(), -1.2f, 50.0f,
				CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF,
				CCoronas::STREAK_ON, 0.0f);
	}
}

void
CPickups::DoCollectableEffects(CEntity *entity)
{
	CVector pos = entity->GetPosition();
	float dist = (TheCamera.GetPosition() - pos).Magnitude();
	const float MAXDIST = 14.0f;

	if (dist < MAXDIST) {
		float s = sinf((float)((CTimer::GetTimeInMilliseconds() + (uintptr)entity) & 0x7FF) * (6.28f / 0x800));

		float intensity = (0.5f * s + 0.5f) * (MAXDIST - dist) / MAXDIST;
		int32 color = intensity * 255.0f;
		CShadows::StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f,
			-2.0f, 0, color, color, color, 4.0f, 1.0f, 40.0f, false, 0.0f);
		CCoronas::RegisterCorona((uintptr)entity, color, color, color, 255, pos, -0.6f, 40.0f, CCoronas::TYPE_HEX,
			CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	}

	float angle = (float)(CTimer::GetTimeInMilliseconds() & 0xFFF) * (2.0f * EFFECT_PI / 0x1000);
	float c = cosf(angle);
	float s = sinf(angle);
	entity->rx = c;
	entity->ry = s;
	entity->rz = 0.0f;
	entity->fx = -s;
	entity->fy = c;
	entity->fz = 0.0f;
	entity->ux = 0.0f;
	entity->uy = 0.0f;
	entity->uz = 1.0f;
}

void
CPickups::DoMoneyEffects(CEntity *entity)
{
	CVector pos = entity->GetPosition();
	float dist = (TheCamera.GetPosition() - pos).Magnitude();
	const float MAXDIST = 20.0f;

	if (dist < MAXDIST) {
		float s = sinf((float)((CTimer::GetTimeInMilliseconds() + (uintptr)entity) & 0x3FF) * (6.28f / 0x400));

		float intensity = (0.2f * s + 0.3f) * (MAXDIST - dist) / MAXDIST;
		int32 green = intensity * 64.0f;
		CShadows::StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f,
			-2.0f, 0, 0, green, 0, 4.0f, 1.0f, 40.0f, false, 0.0f);
		CCoronas::RegisterCorona((uintptr)entity, 0, green, 0, 255, pos, -0.4f, 40.0f, CCoronas::TYPE_HEX,
			CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	}

	float angle = (float)(CTimer::GetTimeInMilliseconds() & 0x7FF) * (2.0f * EFFECT_PI / 0x800);
	float c = cosf(angle);
	float s = sinf(angle);
	entity->rx = c;
	entity->ry = s;
	entity->rz = 0.0f;
	entity->fx = -s;
	entity->fy = c;
	entity->fz = 0.0f;
	entity->ux = 0.0f;
	entity->uy = 0.0f;
	entity->uz = 1.0f;
}

void
CPickups::DoMineEffects(CEntity *entity)
{
	CVector pos = entity->GetPosition();
	float dist = (TheCamera.GetPosition() - pos).Magnitude();
	const float MAXDIST = 20.0f;

	if (dist < MAXDIST) {
		float s = sinf((float)((CTimer::GetTimeInMilliseconds() + (uintptr)entity) & 0x1FF) * (6.28f / 0x200));

		float intensity = (0.5f * s + 0.5f) * (MAXDIST - dist) / MAXDIST;
		int32 red = intensity * 64.0f;
		CShadows::StoreStaticShadow((uintptr)entity, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 2.0f, 0.0f, 0.0f,
			-2.0f, 0, red, 0, 0, 4.0f, 1.0f, 40.0f, false, 0.0f);
		CCoronas::RegisterCorona((uintptr)entity, red, 0, 0, 255, pos, -0.6f, 60.0f, CCoronas::TYPE_HEX,
			CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	}

	float angle = (float)(CTimer::GetTimeInMilliseconds() & 0x3FF) * (2.0f * EFFECT_PI / 0x400);
	float c = cosf(angle);
	float s = sinf(angle);
	entity->rx = c;
	entity->ry = s;
	entity->rz = 0.0f;
	entity->fx = -s;
	entity->fy = c;
	entity->fz = 0.0f;
	entity->ux = 0.0f;
	entity->uy = 0.0f;
	entity->uz = 1.0f;
}

void
CPickups::RenderPickUpText()
{
	uint16 *strToPrint; //! @bug no value when the first message has a quantity above 13
	for (int16 i = 0; i < NumMessages; i++) {
		if (aMessages[i].money != 0) {
			sprintf(gString, "$%d", aMessages[i].money);
			AsciiToUnicode(gString, gUString);
			strToPrint = gUString;
		} else {
			switch (aMessages[i].m_quantity) {
			case 0:
				if (aMessages[i].m_weaponType == WEAPONTYPE_HEALTH || aMessages[i].m_weaponType == WEAPONTYPE_ARMOUR) {
					strToPrint = nil;
				} else {
					if (aMessages[i].m_bOutOfStock)
						strToPrint = TheText.Get("STOCK");
					else {
						sprintf(gString, "$%d", CostOfWeapon[aMessages[i].m_weaponType]);
						AsciiToUnicode(gString, gUString);
						strToPrint = gUString;
					}
				}
				break;
			case 1: strToPrint = TheText.Get("OUTFT1"); break;
			case 2: strToPrint = TheText.Get("OUTFT2"); break;
			case 3: strToPrint = TheText.Get("OUTFT3"); break;
			case 4: strToPrint = TheText.Get("OUTFT4"); break;
			case 5: strToPrint = TheText.Get("OUTFT5"); break;
			case 6: strToPrint = TheText.Get("OUTFT6"); break;
			case 7: strToPrint = TheText.Get("OUTFT7"); break;
			case 8: strToPrint = TheText.Get("OUTFT8"); break;
			case 9: strToPrint = TheText.Get("OUTFT9"); break;
			case 10: strToPrint = TheText.Get("OUTFT10"); break;
			case 11: strToPrint = TheText.Get("OUTFT11"); break;
			case 12: strToPrint = TheText.Get("OUTFT12"); break;
			case 13: strToPrint = TheText.Get("OUTFT13"); break;
			default: break;
			}
		}
		if (strToPrint == nil)
			continue;
		CFont::SetPropOn();
		CFont::SetBackgroundOff();

		float fScaleX = MinOp(aMessages[i].m_dist.x / 30.0f, 1.0f);
		float fScaleY = MinOp(aMessages[i].m_dist.y / 30.0f, 1.0f);
		CFont::SetScale(fScaleX, fScaleY);
		CFont::SetCentreOn();
		CFont::SetCentreSize(640.0f);
		CFont::SetJustifyOff();

		CFont::SetColor(
			CRGBA(aMessages[i].m_color.r, aMessages[i].m_color.g, aMessages[i].m_color.b, aMessages[i].m_color.a));
		CFont::SetBackGroundOnlyTextOff();
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::PrintString(aMessages[i].m_pos.x, aMessages[i].m_pos.y, strToPrint);
	}
	NumMessages = 0;
}

CPickup *
CPickups::FindPickUpForThisObject(CObject *object)
{
	for (int i = 0; i < NUMPICKUPS; i++) {
		if (aPickUps[i].m_eType != PICKUP_NONE &&
			(aPickUps[i].m_pObject == object || aPickUps[i].m_pExtraObject == object))
			return &aPickUps[i];
	}
	return nil;
}

void
CPickups::RemoveUnnecessaryPickups(const CVector &center, float radius)
{
	for (int i = 0; i < NUMPICKUPS; i++) {
		if (aPickUps[i].m_eType == PICKUP_ONCE_TIMEOUT || aPickUps[i].m_eType == PICKUP_MONEY) {
			if ((aPickUps[i].m_vecPos - center).Magnitude() < radius) {
				aPickUps[i].GetRidOfObjects();
				aPickUps[i].m_bRemoved = true;
				aPickUps[i].m_eType = PICKUP_NONE;
			}
		}
	}
}

void
CPacManPickups::Init()
{
}

void
unk_1CAF28()
{
}
void
unk_1CAF30()
{
}

void
CPed::CreateDeadPedMoney()
{
	CVector pos; //! GUESS: unused, inferred from the size of the frame

	if (!CGame::nastyGame)
		return;

	int mi = GetModelIndex();

	if (mi == MI_COP)
		return;
	if (mi == MI_SWAT)
		return;
	if (mi == MI_FBI)
		return;
	if (mi == MI_ARMY)
		return;
	if (mi == MI_MEDIC)
		return;
	if (mi == MI_FIREMAN)
		return;
	if ((CharCreatedBy == MISSION_CHAR && !bMoneyHasBeenGivenByScript) || bInVehicle)
		return;

	if (m_nPedMoney < 10)
		return;

	CPickups::CreateSomeMoney(GetPosition(), m_nPedMoney);
	m_nPedMoney = 0;
}

void
CPickups::CreateSomeMoney(CVector pos, int money)
{
	bool found;

	int pickupCount = Min(money / 30 + 1, 4);
	int moneyPerPickup = money / pickupCount;

	for (int i = 0; i < pickupCount; i++) {
		pos.x += 1.5f * sinf((CGeneral::GetRandomNumber() & 0xFF) * (PI / 128));
		pos.y += 1.5f * cosf((CGeneral::GetRandomNumber() & 0xFF) * (PI / 128));
		pos.z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &found) + 0.5f;
		if (found) {
			GenerateNewOne(pos, gpModelIndices->MI_MONEY, PICKUP_MONEY,
				moneyPerPickup + (CGeneral::GetRandomNumber() & 3), 0, false, nil);
		}
	}
}

void
CPed::CreateDeadPedWeaponPickups()
{
	CVector pickupPos;
	CVector unused1, unused2; //! GUESS: unused, inferred from the size of the frame

	if (bInVehicle)
		return;

	for (int16 i = 0; i < 10; i++) {
		if (m_weapons[i].m_eWeaponType == WEAPONTYPE_UNARMED || m_weapons[i].m_eWeaponType == WEAPONTYPE_DETONATOR ||
			(m_weapons[i].m_nAmmoTotal == 0 && !m_weapons[i].IsTypeMelee()))
			continue;
		CreateDeadPedPickupCoors(&pickupPos.x, &pickupPos.y, &pickupPos.z);
		pickupPos.z += 0.3f;
		if (!CPickups::TryToMerge_WeaponType(pickupPos, m_weapons[i].m_eWeaponType, PICKUP_ONCE_TIMEOUT,
				MinV(m_weapons[i].GetAmmoTotal(), AmmoForWeapon_OnStreet[m_weapons[i].m_eWeaponType] / 2), false))
			CPickups::GenerateNewOne_WeaponType(pickupPos, m_weapons[i].m_eWeaponType, PICKUP_ONCE_TIMEOUT,
				MinV(m_weapons[i].GetAmmoTotal(), AmmoForWeapon_OnStreet[m_weapons[i].m_eWeaponType] / 2), false, nil);
	}
	ClearWeapons();
}

void
CPed::CreateDeadPedPickupCoors(float *x, float *y, float *z)
{
	bool found;
	CVector pickupPos;

	for (int i = 0; i < 32; i++) {
		pickupPos = GetPosition();
		pickupPos.x += 1.5f * sinf((CGeneral::GetRandomNumber() & 0xFF) * (PI / 128));
		pickupPos.y += 1.5f * cosf((CGeneral::GetRandomNumber() & 0xFF) * (PI / 128));
		pickupPos.z = CWorld::FindGroundZFor3DCoord(pickupPos.x, pickupPos.y, pickupPos.z, &found) + 0.5f;

		if (!found)
			continue;

		CVector pedPos = GetPosition();
		pedPos.z += 0.3f;

		// outer edge of the pickup
		CVector pickupPos2 = pickupPos;
		pickupPos2 = pedPos +
			((pickupPos2 - pedPos).Magnitude() + 0.4f) / (pickupPos2 - pedPos).Magnitude() * (pickupPos2 - pedPos);

		float distToPlayer = Sqrt(SQR(pickupPos.x - FindPlayerCoors().x) + SQR(pickupPos.y - FindPlayerCoors().y));
		if (distToPlayer > 2.0f || i > 32 / 2) {
			if (i > 32 / 2 || !CPickups::TestForPickupsInBubble(pickupPos, 1.3f)) {
				if (CWorld::GetIsLineOfSightClear(
						pickupPos2, pedPos, true, i < 32 / 2, false, i < 32 / 2, false, false, false)) {
					if (i > 32 / 2 ||
						!CWorld::TestSphereAgainstWorld(
							pickupPos, 1.2f, nil, false, true, false, false, false, false, false, false)) {
						*x = pickupPos.x;
						*y = pickupPos.y;
						*z = pickupPos.z;
						return;
					}
				}
			}
		}
	}
	*x = GetPosition().x;
	*y = GetPosition().y;
	*z = GetPosition().z + 0.4f;
}

bool
CPickups::TestForPickupsInBubble(CVector pos, float range)
{
	for (int i = 0; i < NUMPICKUPS; i++) {
		if ((aPickUps[i].m_vecPos - pos).Magnitude() < range)
			return true;
	}
	return false;
}

bool
CPickups::GivePlayerGoodiesWithPickUpMI(uint16 modelIndex, int32 playerIndex)
{
	CPlayerPed *player;

	if (playerIndex > 0)
		player = CWorld::Players[playerIndex].m_pPed;
	else
		player = CWorld::Players[CWorld::PlayerInFocus].m_pPed;

	if (modelIndex == gpModelIndices->MI_PICKUP_ADRENALINE) {
		player->m_bAdrenalineActive = true;
		player->m_nAdrenalineTime = CTimer::GetTimeInMilliseconds() + 20000;
		player->m_fCurrentStamina = player->m_fMaxStamina;
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_ADRENALINE, 0);
		return true;
	} else if (modelIndex == gpModelIndices->MI_PICKUP_BODYARMOUR) {
		player->m_fArmour = CWorld::Players[playerIndex].m_nMaxArmour;
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_ARMOUR, 0);
		return true;
	} else if (modelIndex == gpModelIndices->MI_PICKUP_INFO) {
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	} else if (modelIndex == gpModelIndices->MI_PICKUP_HEALTH) {
		player->m_fHealth = CWorld::Players[playerIndex].m_nMaxHealth;
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_HEALTH, 0);
		return true;
	} else if (modelIndex == gpModelIndices->MI_PICKUP_BONUS) {
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	} else if (modelIndex == gpModelIndices->MI_PICKUP_BRIBE) {
		int32 level = Max(0, FindPlayerPed()->m_Wanted.m_nWantedLevel - 1);
		player->SetWantedLevel(level);
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	} else if (modelIndex == gpModelIndices->MI_PICKUP_KILLFRENZY) {
		DMAudio.PlayFrontEndSound(SOUND_PICKUP_BONUS, 0);
		return true;
	}
	if (modelIndex == gpModelIndices->MI_PICKUP_RACE[3]) {
		FindPlayerPed();
		return true;
	}
	if (modelIndex == gpModelIndices->MI_PICKUP_RACE[4]) {
		if (player->bInVehicle) {
			DebugPrintf("BAD RACE PICKUP\n");
			CMessages::AddBigMessage(TheText.Get("MRCPU06"), 1000, 1);
			FindPlayerPed()->GiveCarHandling(30000);
		}
		return true;
	}
	return false;
}

void
CPickups::PassTime(uint32 time)
{
	for (int i = 0; i < NUMPICKUPS; i++) {
		if (aPickUps[i].m_eType != PICKUP_NONE && aPickUps[i].m_eType != PICKUP_ASSET_REVENUE) {
			if (aPickUps[i].m_nTimer > time)
				aPickUps[i].m_nTimer -= time;
			else
				aPickUps[i].m_nTimer = 0;
		}
	}
}

void
CPickup::GiveUsAPickUpObject(CObject **ppObject, CObject **ppExtraObject, int32 handle, int32 extraHandle)
{
	CObject *&object = *ppObject;
	CObject *&extraObject = *ppExtraObject;

	object = extraObject = nil;

	int16 modelId = -1;
	if (CModelInfo::GetModelInfo(m_eModelIndex)->m_type == MITYPE_WEAPON) {
		CWeaponInfo *weaponInfo = CWeaponInfo::GetWeaponInfo(
			(eWeaponType)((CWeaponModelInfo *)CModelInfo::GetModelInfo(m_eModelIndex))->GetWeaponInfo());
		modelId = weaponInfo->m_nModelId;
		if (modelId == m_eModelIndex)
			modelId = weaponInfo->m_nModel2Id;
	}

	if (handle >= 0) {
		CPools::MakeSureSlotInObjectPoolIsEmpty(handle);
		if (extraHandle >= 0)
			CPools::MakeSureSlotInObjectPoolIsEmpty(extraHandle);
		if (object == nil)
			object = new (handle << 8) CObject(m_eModelIndex, false);

		if (extraHandle >= 0 && modelId != -1 && extraObject == nil)
			extraObject = new (extraHandle << 8) CObject(modelId, false);
	} else {
		object = new CObject(m_eModelIndex, false);
		if (modelId != -1)
			extraObject = new CObject(modelId, false);
	}

	if (object == nil)
		return;
	object->ObjectCreatedBy = MISSION_OBJECT;
	object->SetPosition(m_vecPos);
	object->SetOrientation(0.0f, 0.0f, -HALFPI);
	object->UpdateRW();
	object->UpdateRslNode();

	object->bAffectedByGravity = false;
	object->SetExplosionProof(true);
	object->SetUsesCollision(false);
	object->bIsPickup = true;
	object->bAmmoCollected = m_bWasAmmoCollected;
	object->bHasPreRenderEffects = true;

	if (extraObject) {
		extraObject->ObjectCreatedBy = MISSION_OBJECT;
		extraObject->SetPosition(m_vecPos);
		extraObject->SetOrientation(0.0f, 0.0f, -HALFPI);
		extraObject->UpdateRW();
		extraObject->UpdateRslNode();

		extraObject->bAffectedByGravity = false;
		extraObject->SetExplosionProof(true);
		extraObject->SetUsesCollision(false);
		extraObject->bIsPickup = true;
		extraObject->bAmmoCollected = true;
		extraObject->bHasPreRenderEffects = true;
		extraObject->m_nBonusValue = 0;
		extraObject->bPickupObjWithMessage = false;
		extraObject->bOutOfStock = false;
	}

	if (m_eModelIndex == gpModelIndices->MI_PICKUP_BONUS || m_eModelIndex == gpModelIndices->MI_PICKUP_CLOTHES)
		object->m_nBonusValue = m_nQuantity;
	else
		object->m_nBonusValue = 0;

	switch (m_eType) {
	case PICKUP_IN_SHOP:
		object->bPickupObjWithMessage = true;
		object->bOutOfStock = false;
		if (m_eModelIndex != gpModelIndices->MI_PICKUP_HEALTH && m_eModelIndex != gpModelIndices->MI_PICKUP_ADRENALINE)
			object->m_nCostValue = CostOfWeapon[CPickups::WeaponForModel(m_eModelIndex)];
		else
			object->m_nCostValue = 0;
		break;
	case PICKUP_ON_STREET:
	case PICKUP_ONCE:
	case PICKUP_ONCE_TIMEOUT:
	case PICKUP_ONCE_TIMEOUT_SLOW:
	case PICKUP_COLLECTABLE1:
	case PICKUP_MONEY:
	case PICKUP_MINE_INACTIVE:
	case PICKUP_MINE_ARMED:
	case PICKUP_NAUTICAL_MINE_INACTIVE:
	case PICKUP_NAUTICAL_MINE_ARMED:
	case PICKUP_FLOATINGPACKAGE:
	case PICKUP_ON_STREET_SLOW:
	case PICKUP_ASSET_REVENUE:
	case PICKUP_PROPERTY_LOCKED:
	case PICKUP_PROPERTY_FORSALE:
	case PICKUP_19:
	case PICKUP_ONCE_TIMEOUT_SECONDS:
		object->bPickupObjWithMessage = false;
		object->bOutOfStock = false;
		break;
	case PICKUP_IN_SHOP_OUT_OF_STOCK:
		object->bPickupObjWithMessage = false;
		object->bOutOfStock = true;
		object->bRenderScorched = true;
		break;
	}
}

void
CPickups::AddToCollectedPickupsArray(int32 index)
{
	aPickUpsCollected[CollectedPickUpIndex] = GetUniquePickupIndex(index);
	if (++CollectedPickUpIndex >= NUMCOLLECTEDPICKUPS)
		CollectedPickUpIndex = 0;
}

int32
CPickups::GetNewUniquePickupIndex(int32 slot)
{
	if (aPickUps[slot].m_nIndex < 0xFFFE)
		aPickUps[slot].m_nIndex++;
	else
		aPickUps[slot].m_nIndex = 1;
	return slot | (aPickUps[slot].m_nIndex << 16);
}

int32
CPickups::GetActualPickupIndex(int32 index)
{
	//! MAYBE: taken before the test for -1, needed for the match
	uint16 slot = index & 0xFFFF;
	if (index != -1) {
		if ((uint32)index >> 16 == aPickUps[slot].m_nIndex)
			return slot;
		return -1;
	}
	return -1;
}

void
CPickups::RemoveAllPickupsOfACertainWeaponGroupWithNoAmmo(eWeaponType weaponType)
{
	int32 weaponSlot = CWeaponInfo::GetWeaponInfo(weaponType)->m_nWeaponSlot;
	if (CWeaponInfo::IsWeaponSlotAmmoMergeable(weaponSlot)) {
		for (int slot = 0; slot < NUMPICKUPS; slot++) {
			if (aPickUps[slot].m_eType == PICKUP_ONCE || aPickUps[slot].m_eType == PICKUP_ONCE_TIMEOUT ||
				aPickUps[slot].m_eType == PICKUP_ONCE_TIMEOUT_SLOW) {
				if (aPickUps[slot].m_pObject) {
					if (weaponSlot ==
							CWeaponInfo::GetWeaponInfo(WeaponForModel(aPickUps[slot].m_pObject->GetModelIndex()))
								->m_nWeaponSlot &&
						aPickUps[slot].m_nQuantity == 0) {
						CWorld::Remove(aPickUps[slot].m_pObject);
						delete aPickUps[slot].m_pObject;
						aPickUps[slot].m_bRemoved = true;
						aPickUps[slot].m_pObject = nil;
						aPickUps[slot].m_eType = PICKUP_NONE;
					}
				}
			}
		}
	}
}

bool
CPickups::CanPickUpInCar(uint32 model)
{
	if (model == gpModelIndices->MI_PICKUP_BRIBE)
		return true;
	if (model == gpModelIndices->MI_PICKUP_CAMERA || model == gpModelIndices->MI_PICKUP_RACE[3] ||
		model == gpModelIndices->MI_PICKUP_RACE[4] || model == gpModelIndices->MI_PICKUP_RACE[0] ||
		model == gpModelIndices->MI_PICKUP_RACE[1] || model == gpModelIndices->MI_PICKUP_RACE[2])
		return true;
	return false;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
uint16 AmmoForWeapon[37] = { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 8, 8, 8, 8, 8, 68, 24, 32, 28, 20, 200, 120, 120, 120,
	120, 120, 40, 28, 8, 300, 200, 1000, 1, 400, 36 }; // 0x391EB0
uint16 AmmoForWeapon_OnStreet[37] = { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 4, 4, 4, 4, 4, 34, 12, 16, 14, 10, 100, 60,
	60, 60, 60, 60, 20, 14, 4, 150, 100, 500, 1, 400, 36 }; // 0x391F00
int16 CostOfWeapon[39] = { 0, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 360, 1000, 1000, 400, 9000, 240, 400, 1500,
	1500, 1250, 800, 600, 650, 1200, 5400, 4200, 6000, 10000, 8000, 5500, 8000, 10000, 1000, 11000, 500, 20,
	240 }; // 0x391F50
tPickupColor aPickupColors[44] = { { 128, 128, 128, 1.0f }, { 128, 128, 128, 1.0f }, { 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f }, { 97, 194, 247, 1.0f }, { 97, 194, 247, 1.0f }, { 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f }, { 97, 194, 247, 1.0f }, { 97, 194, 247, 1.0f }, { 97, 194, 247, 1.0f },
	{ 97, 194, 247, 1.0f }, { 27, 89, 130, 1.0f }, { 27, 89, 130, 1.0f }, { 27, 89, 130, 1.0f }, { 27, 89, 130, 1.0f },
	{ 27, 89, 130, 1.0f }, { 149, 194, 24, 1.0f }, { 149, 194, 24, 1.0f }, { 45, 155, 90, 1.0f }, { 45, 155, 90, 1.0f },
	{ 45, 155, 90, 1.0f }, { 255, 227, 79, 1.0f }, { 255, 227, 79, 1.0f }, { 255, 227, 79, 1.0f },
	{ 255, 227, 79, 1.0f }, { 254, 137, 0, 1.0f }, { 254, 137, 0, 1.0f }, { 249, 131, 215, 1.0f },
	{ 249, 131, 215, 1.0f }, { 164, 40, 178, 1.0f }, { 164, 40, 178, 1.0f }, { 164, 40, 178, 1.0f },
	{ 164, 40, 178, 1.0f }, { 69, 69, 69, 1.0f }, { 69, 69, 69, 1.0f }, { 69, 69, 69, 1.0f }, { 255, 100, 100, 1.0f },
	{ 128, 255, 128, 1.0f }, { 100, 100, 255, 1.0f }, { 255, 255, 100, 1.0f }, { 255, 100, 100, 1.0f },
	{ 100, 255, 100, 1.0f }, { 255, 255, 255, 1.0f } }; // 0x391FA0
CPickup CPickups::aPickUps[336]; // 0x410300
CVector CPickups::StaticCamCoors; // 0x418100
int32 CPickups::aPickUpsCollected[20]; // 0x662218
tPickupMessage CPickups::aMessages[16]; // 0x662268
