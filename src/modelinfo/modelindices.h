// Model ids that LCS loads from the level data (gpModelIndices). Names after the Vice City list that is tested in the same
// order; the tree entries have no known names.
#pragma once
#include "modelinfo.h"
// Fixed ids of pedestrians and weapons (vehicles: vehicle.h); weapons in the order of eWeaponType, MI_NIGHTSTICK etc. by the callers
enum { MI_MALE01 = 7, MI_TAXI_D = 9, MI_SPECIAL01 = 109, MI_NIGHTSTICK = 262, MI_WEAPON_292 = 292 };
enum { NUM_DEFAULT_MODELS = 300 };
enum { MI_PLAYER = 0, MI_COP = 1, MI_SWAT = 2, MI_FBI = 3, MI_ARMY = 4, MI_MEDIC = 5, MI_FIREMAN = 6 };	// fixed ids; ok, tested by CWanted::WorkOutPolicePresence
enum { MI_VICE1 = 97, MI_VICE2, MI_VICE3, MI_VICE4, MI_VICE5, MI_VICE6, MI_VICE7, MI_VICE8 };	// ok (CCopPed, CEmergencyPed)
struct CModelIndices {
	uint16 MI_TRAFFICLIGHTS;	// 0x00
	uint16 MI_TRAFFICLIGHTS_PART[4];	// 0x02, name ours: the four pieces of a broken traffic light (CObject::ObjectDamage)
	uint16 MI_TRAFFICLIGHTS_VERTICAL;	// 0x0A
	uint16 MI_TRAFFICLIGHTS_MIAMI;	// 0x0C
	uint16 MI_TRAFFICLIGHTS_TWOVERTICAL;	// 0x0E
	uint16 MI_SINGLESTREETLIGHTS1;	// 0x10
	uint16 MI_SINGLESTREETLIGHTS2;	// 0x12
	uint16 MI_SINGLESTREETLIGHTS3;	// 0x14
	uint16 MI_DOUBLESTREETLIGHTS;	// 0x16
	uint16 unk_18[4];
	uint16 MI_TREE[14];		// 0x20 ok
	uint16 MODELID_CRANE_1, MODELID_CRANE_2, MODELID_CRANE_3, MODELID_CRANE_4, MODELID_CRANE_5, MODELID_CRANE_6;	// 0x3C, ok: CCranes::InitCranes tests them in this order
	uint16 MI_PARKINGMETER;		// 0x48
	uint16 MI_PARKINGMETER2;	// 0x4A
	uint16 MI_MALLFAN, MI_HOTELFAN_NIGHT, MI_HOTELFAN_DAY, MI_HOTROOMFAN;	// 0x4C, tested in this order by CMovingThings
	uint16 MI_PHONEBOOTH1;		// 0x54 ok: CPhoneInfo::Initialise
	uint16 unk_56[6];
	uint16 MI_ROADWORKBARRIER1;	// 0x62
	uint16 unk_64[9];
	uint16 MI_FIRE_HYDRANT;		// 0x76
	uint16 MI_COLLECTABLE1;		// 0x78
	uint16 MI_MONEY;		// 0x7A
	uint16 MI_CARMINE;		// 0x7C
	uint16 MI_GARAGEDOOR[38];	// 0x7E ok (CGarages::IsModelIndexADoor)
	uint16 unk_CA[2];
	uint16 MI_NAUTICALMINE;		// 0xCE
	uint16 MI_CRUSHERBODY;		// 0xD0 ok
	uint16 MI_CRUSHERLID;		// 0xD2 ok
	uint16 unk_D4[3];
	uint16 MI_BRIEFCASE;		// 0xDA
	uint16 unk_DC[21];
	uint16 MI_BRIDGELIFT;		// 0x106, the order from CBridge::FindBridgeEntities
	uint16 MI_BRIDGEWEIGHT;		// 0x108
	uint16 MI_BRIDGEROADSEGMENT;	// 0x10A
	uint16 MI_EXPLODINGBARREL;	// 0x10C
	uint16 unk_10E;
	uint16 MI_PICKUP_RACE[5];	// 0x110, name ours; [4] gives the car handling (CPickups::GivePlayerGoodiesWithPickUpMI)
	uint16 MI_PICKUP_ADRENALINE;	// 0x11A ok
	uint16 MI_PICKUP_BODYARMOUR;	// 0x11C ok
	uint16 MI_PICKUP_INFO;		// 0x11E
	uint16 MI_PICKUP_HEALTH;	// 0x120 ok
	uint16 MI_PICKUP_BONUS;		// 0x122
	uint16 MI_PICKUP_BRIBE;		// 0x124 ok
	uint16 MI_PICKUP_KILLFRENZY;	// 0x126 ok
	uint16 MI_PICKUP_CAMERA;	// 0x128 ok
	uint16 MI_PICKUP_REVENUE;	// 0x12A
	uint16 MI_PICKUP_SAVEGAME;	// 0x12C ok
	uint16 MI_PICKUP_PROPERTY;	// 0x12E ok
	uint16 MI_PICKUP_PROPERTY_FORSALE;	// 0x130 ok
	uint16 MI_PICKUP_CLOTHES;	// 0x132 ok
	uint16 unk_134[6];
	uint16 MI_MAGNET;		// 0x140 ok, "DESTROYED CRANE MAGNET" in ~CObject
	uint16 unk_142;
	uint16 MI_FENCE;		// 0x144
	uint16 MI_FENCE2;		// 0x146
	uint16 MI_PETROLPUMP;		// 0x148
	uint16 MI_PETROLPUMP2;		// 0x14A
	uint16 unk_14C[7];
	uint16 MI_BUOY;			// 0x15A ok
	uint16 unk_15C[26];
	uint16 MI_LAMPPOST1;		// 0x190 (CPlayerPed::FindNewAttackPoints, also 0x1A6, 0x1AA, 0x1AC)
	uint16 unk_192[8];
	uint16 MI_MLAMPPOST;		// 0x1A2 ok
	uint16 unk_1A4;
	uint16 MI_LITTLEHA_POLICE;	// 0x1A6
	uint16 unk_1A8;
	uint16 MI_TRAFFICLIGHT01;	// 0x1AA
	uint16 MI_PARKBENCH;		// 0x1AC
	uint16 MI_PLC_STINGER;		// 0x1AE ok: CStingerSegment
	uint16 MI_LIGHTBEAM, MI_AIRPORTRADAR;	// 0x1B0
	uint16 MI_RCBOMB;		// 0x1B4 ok
	uint16 unk_1B6;
	uint16 MI_BEACHBALL;		// 0x1B8
	uint16 unk_1BA[23];
	uint16 MI_BLIMP_NIGHT, MI_BLIMP_DAY;	// 0x1E8
	uint16 MI_YT_MAIN_BODY;		// 0x1EC ok
	uint16 MI_YT_MAIN_BODY2;	// 0x1EE ok
	uint16 unk_1F0[33];
	uint16 MI_GARAGEDOOR39;		// 0x232, name ours
};
extern CModelIndices* gpModelIndices;
enum { MI_RCBANDIT = 169, MI_TRAIN = 197, MI_CAR_DOOR = 240, MI_CAR_BUMPER = 241, MI_CAR_PANEL = 242, MI_CAR_BONNET = 243, MI_CAR_BOOT = 244, MI_CAR_WHEEL = 245, MI_BODYPART1 = 246, MI_BODYPART2 = 247, MI_GOLFCLUB = 261, MI_GRENADE = 270, MI_TEARGAS = 271, MI_MOLOTOV = 272, MI_MISSILE = 273, MI_SHOTGUN = 277 };

inline bool IsExplosiveThingModel(int16 id)
{
	if(id == gpModelIndices->MI_EXPLODINGBARREL || id == gpModelIndices->MI_PETROLPUMP || id == gpModelIndices->MI_PETROLPUMP2)
		return true;
	return false;
}
inline bool IsLightObject(int16 id)
{
	return id == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI || id == gpModelIndices->MI_MLAMPPOST ||
		id == gpModelIndices->MI_SINGLESTREETLIGHTS1 || id == gpModelIndices->MI_SINGLESTREETLIGHTS2 || id == gpModelIndices->MI_SINGLESTREETLIGHTS3 ||
		id == gpModelIndices->MI_DOUBLESTREETLIGHTS || id == gpModelIndices->MI_TRAFFICLIGHTS_TWOVERTICAL ||
		id == gpModelIndices->MI_TRAFFICLIGHTS || id == gpModelIndices->MI_FENCE || id == gpModelIndices->MI_FENCE2;
}
inline bool IsTreeModel(int16 id)
{
	if(id == gpModelIndices->MI_TREE[4] ||
		id == gpModelIndices->MI_TREE[0] ||
		id == gpModelIndices->MI_TREE[1] ||
		id == gpModelIndices->MI_TREE[5] ||
		id == gpModelIndices->MI_TREE[6] ||
		id == gpModelIndices->MI_TREE[2] ||
		id == gpModelIndices->MI_TREE[7] ||
		id == gpModelIndices->MI_TREE[3] ||
		id == gpModelIndices->MI_TREE[8] ||
		id == gpModelIndices->MI_TREE[9] ||
		id == gpModelIndices->MI_TREE[10] ||
		id == gpModelIndices->MI_TREE[11] ||
		id == gpModelIndices->MI_TREE[12] ||
		id == gpModelIndices->MI_TREE[13])
		return true;
	return false;
}
inline bool IsGlass(int id)
{
	CSimpleModelInfo *mi = (CSimpleModelInfo*)CModelInfo::GetModelInfo(id);
	if(!(mi->GetModelType() == MITYPE_SIMPLE || mi->GetModelType() == MITYPE_TIME))
		return false;
	return mi->IsCodeGlass() || mi->IsArtistGlass();
}
