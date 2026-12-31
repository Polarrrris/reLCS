#include "ZoneCull.h"
#include "train.h"
#include "timer.h"
#include "camera.h"
#include "pools.h"

int32 CCullZones::NumAttributeZones;
CAttributeZone *CCullZones::aAttributeZones;
int32 CCullZones::CurrentWantedLevelDrop_Player;
int32 CCullZones::CurrentFlags_Player;
int32 CCullZones::CurrentFlags_Camera;
bool CCullZones::bCurrentSubwayIsInvisible;
bool CCullZones::bAtBeachForAudio = false;

void
CCullZones::Init(int32 numZones, CAttributeZone *zones)
{
	NumAttributeZones = numZones;
	aAttributeZones = zones;
	CurrentWantedLevelDrop_Player = 0;
	CurrentFlags_Player = 0;
	CurrentFlags_Camera = 0;
	bCurrentSubwayIsInvisible = false;
}

void
CCullZones::Update()
{
	CVector coors;
	bool invisible;

	switch (CTimer::m_FrameCounter & 7) {
	case 2:
		// Update camera attributes
		coors = TheCamera.GetGameCamPosition();
		CurrentFlags_Camera = FindAttributesForCoors(coors, 0);
		if (CurrentFlags_Camera & ATTRZONE_SUBWAYVISIBLE)
			invisible = false;
		else
			invisible = true;
		if (invisible != bCurrentSubwayIsInvisible) {
			if (coors.z < 5.0f)
				MarkSubwayAsInvisible(true);
			else
				MarkSubwayAsInvisible(!invisible);
			bCurrentSubwayIsInvisible = invisible;
		}
		break;
	case 4: UpdateAtBeachForAudio(); break;
	case 6:
		// Update player attributes
		coors = FindPlayerCoors();
		CurrentFlags_Player = FindAttributesForCoors(coors, &CurrentWantedLevelDrop_Player);
		break;
	}
	if (TheCamera.m_bRestoreByJumpCut) {
		coors = FindPlayerCoors();
		CurrentFlags_Player = FindAttributesForCoors(coors, &CurrentWantedLevelDrop_Player);
	}
}

void
CCullZones::ForceCullZoneCoors(CVector coors)
{
}

int32
CCullZones::FindAttributesForCoors(CVector coors, int32 *wantedLevel)
{
	int32 attribs = 0;
	if (wantedLevel)
		*wantedLevel = 0;
	for (int32 i = 0; i < NumAttributeZones; i++)
		if (coors.x > aAttributeZones[i].minx && coors.x < aAttributeZones[i].maxx &&
			coors.y > aAttributeZones[i].miny && coors.y < aAttributeZones[i].maxy &&
			coors.z > aAttributeZones[i].minz && coors.z < aAttributeZones[i].maxz) {
			attribs |= aAttributeZones[i].attributes;
			if (wantedLevel)
				*wantedLevel =
					*wantedLevel > aAttributeZones[i].wantedLevel ? *wantedLevel : aAttributeZones[i].wantedLevel;
		}
	return attribs;
}

CAttributeZone *
CCullZones::FindZoneWithStairsAttributeForPlayer()
{
	CVector coors = FindPlayerCoors();
	for (int32 i = 0; i < NumAttributeZones; i++)
		if (aAttributeZones[i].attributes & ATTRZONE_STAIRS && coors.x > aAttributeZones[i].minx &&
			coors.x < aAttributeZones[i].maxx && coors.y > aAttributeZones[i].miny &&
			coors.y < aAttributeZones[i].maxy && coors.z > aAttributeZones[i].minz && coors.z < aAttributeZones[i].maxz)
			return &aAttributeZones[i];
	return 0;
}

void
CCullZones::MarkSubwayAsInvisible(bool visible)
{
	int32 i;
	CPool<CBuilding> *buildings = CPools::ms_pBuildingPool;
	CPool<CTreadable> *treadables = CPools::ms_pTreadablePool;
	CVehiclePool *vehicles = CPools::ms_pVehiclePool;

	i = buildings->GetSize();
	while (--i != -1) {
		CEntity *e = buildings->GetSlot(i);
		if (e && e->bIsSubway == true)
			e->bIsVisible = visible;
	}
	i = treadables->GetSize();
	while (--i != -1) {
		CEntity *e = treadables->GetSlot(i);
		if (e && e->bIsSubway == true)
			e->bIsVisible = visible;
	}
	i = vehicles->GetSize();
	while (--i != -1) {
		CVehicle *v = vehicles->GetSlot(i);
		if (v && v->m_vehType == VEHICLE_TYPE_TRAIN && ((CTrain *)v)->m_nTrackId != 0)
			v->bIsVisible = visible;
	}
}

bool
CCullZones::CamCloseInForPlayer()
{
	return (CurrentFlags_Player & ATTRZONE_CAMCLOSEIN) > 0;
}
bool
CCullZones::CamStairsForPlayer()
{
	return (CurrentFlags_Player & ATTRZONE_STAIRS) > 0;
}
bool
CCullZones::Cam1stPersonForPlayer()
{
	return (CurrentFlags_Player & ATTRZONE_1STPERSON) > 0;
}
bool
CCullZones::NoPolice()
{
	return (CurrentFlags_Player & ATTRZONE_NOPOLICE) > 0;
}
bool
CCullZones::PoliceAbandonCars()
{
	return (CurrentFlags_Player & ATTRZONE_POLICEABANDONCARS) > 0;
}
bool
CCullZones::InRoomForAudio()
{
	return (CurrentFlags_Camera & ATTRZONE_ROOMFORAUDIO) > 0;
}
bool
CCullZones::CamNoRain()
{
	return (CurrentFlags_Camera & ATTRZONE_NORAIN) > 0;
}
bool
CCullZones::PlayerNoRain()
{
	return (CurrentFlags_Player & ATTRZONE_NORAIN) > 0;
}
int32
CCullZones::GetWantedLevelDrop()
{
	return CurrentWantedLevelDrop_Player;
}

bool
IsPointWithinArbitraryArea(
	float px, float py, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4)
{
	if ((px - x1) * (y2 - y1) - (py - y1) * (x2 - x1) < 0.0f)
		return false;
	if ((px - x2) * (y3 - y2) - (py - y2) * (x3 - x2) < 0.0f)
		return false;
	if ((px - x3) * (y4 - y3) - (py - y3) * (x4 - x3) < 0.0f)
		return false;
	if ((px - x4) * (y1 - y4) - (py - y4) * (x1 - x4) < 0.0f)
		return false;
	return true;
}

void
CCullZones::UpdateAtBeachForAudio()
{
	bAtBeachForAudio = IsPointWithinArbitraryArea(TheCamera.GetPosition().x, TheCamera.GetPosition().y, 400.0f,
		-1644.4f, 751.9f, 1267.8f, 971.9f, 1216.2f, 840.0f, -1744.0f);
}
