// CCullZones
#pragma once
#include "vector.h"
struct CAttributeZone {
	int16 minx, maxx, miny, maxy, minz, maxz, attributes, wantedLevel;
};

enum eZoneAttribs {
	ATTRZONE_CAMCLOSEIN = 1,
	ATTRZONE_STAIRS = 2,
	ATTRZONE_1STPERSON = 4,
	ATTRZONE_NORAIN = 8,
	ATTRZONE_NOPOLICE = 0x10,
	ATTRZONE_SUBWAYVISIBLE = 0x80,
	ATTRZONE_POLICEABANDONCARS = 0x100,
	ATTRZONE_ROOMFORAUDIO = 0x200
};
class CCullZones {
public:
	static int32 NumAttributeZones;
	static CAttributeZone *aAttributeZones;
	static int32 CurrentWantedLevelDrop_Player, CurrentFlags_Player, CurrentFlags_Camera;
	static bool bCurrentSubwayIsInvisible, bAtBeachForAudio;
	static void Init(int32 numZones, CAttributeZone *zones);
	static void Update();
	static void ForceCullZoneCoors(CVector coors);
	static int32 FindAttributesForCoors(CVector coors, int32 *wantedLevel);
	static CAttributeZone *FindZoneWithStairsAttributeForPlayer();
	static void MarkSubwayAsInvisible(bool visible);
	static bool CamCloseInForPlayer();
	static bool CamStairsForPlayer();
	static bool Cam1stPersonForPlayer();
	static bool NoPolice();
	static bool PoliceAbandonCars();
	static bool InRoomForAudio();
	static bool CamNoRain();
	static bool PlayerNoRain();
	static int32 GetWantedLevelDrop();
	static void UpdateAtBeachForAudio();
};
