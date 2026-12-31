#include "zones.h"

#include "text.h"
#include "clock.h"
#include "world.h"
// the vehicle the player drives by remote control; only the flag word is known here

uint16 *
CZone::GetTranslatedName()
{
	return TheText.Get(name);
}

void
CTheZones::Update()
{
	CPlayerInfo *player = &CWorld::Players[CWorld::PlayerInFocus];
	if (player->m_pPed) {
		CVector pos;
		if (player->m_pRemoteVehicle && player->m_pRemoteVehicle->bIsLocked)
			pos = player->m_pRemoteVehicle->GetPosition();
		else
			pos = FindPlayerCoors();
		m_CurrLevel = GetLevelFromPosition(&pos);
	}
}

bool
CTheZones::PointLiesWithinZone(const CVector *v, CZone *zone)
{
	if (v->x >= zone->minx && v->x <= zone->maxx && v->y >= zone->miny && v->y <= zone->maxy && v->z >= zone->minz &&
		v->z <= zone->maxz)
		return true;
	return false;
}

int16
CTheZones::FindZoneByLabelAndReturnIndex(char *name, eZoneType type)
{
	union {
		char str[8];
		uint64 key;
	};
	key = 0;
	strcpy(str, name);
	switch (type) {
	case ZONE_DEFAULT:
	case ZONE_NAVIG:
		for (FindIndex = 0; FindIndex < TotalNumberOfNavigationZones; FindIndex++)
			if (GetNavigationZone(FindIndex)->nameKey == key)
				return FindIndex;
		break;

	case ZONE_INFO:
		for (FindIndex = 0; FindIndex < TotalNumberOfInfoZones; FindIndex++)
			if (GetInfoZone(FindIndex)->nameKey == key)
				return FindIndex;
		break;

	case ZONE_MAPZONE:
		for (FindIndex = 0; FindIndex < TotalNumberOfMapZones; FindIndex++)
			if (GetMapZone(FindIndex)->nameKey == key)
				return FindIndex;
		break;
	}
	return -1;
}

int16
CTheZones::FindNextZoneByLabelAndReturnIndex(char *name, eZoneType type)
{
	union {
		char str[8];
		uint64 key;
	};
	++FindIndex;
	key = 0;
	strcpy(str, name);
	switch (type) {
	case ZONE_DEFAULT:
	case ZONE_NAVIG:
		for (; FindIndex < TotalNumberOfNavigationZones; FindIndex++)
			if (GetNavigationZone(FindIndex)->nameKey == key)
				return FindIndex;
		break;

	case ZONE_INFO:
		for (; FindIndex < TotalNumberOfInfoZones; FindIndex++)
			if (GetInfoZone(FindIndex)->nameKey == key)
				return FindIndex;
		break;

	case ZONE_MAPZONE:
		for (; FindIndex < TotalNumberOfMapZones; FindIndex++)
			if (GetMapZone(FindIndex)->nameKey == key)
				return FindIndex;
		break;
	}
	return -1;
}

eLevelName
CTheZones::GetLevelFromPosition(const CVector *v)
{
	char tmp[100];
	if (!PointLiesWithinZone(v, &MapZoneArray[0]))
		sprintf(tmp, "x = %.3f y = %.3f z= %.3f\n", v->x, v->y, v->z);
	eLevelName level = LEVEL_GENERIC;
	for (uint16 i = 1; i < TotalNumberOfMapZones; i++)
		if (PointLiesWithinZone(v, &MapZoneArray[i])) {
			if (MapZoneArray[i].level == CGame::currLevel)
				return MapZoneArray[i].level;
			if (level == LEVEL_GENERIC)
				level = MapZoneArray[i].level;
			if (CGame::currLevel == LEVEL_ANY)
				level = MapZoneArray[i].level;
			else if (MapZoneArray[i].level != LEVEL_ANY)
				level = MapZoneArray[i].level;
		}
	return level;
}

CZone *
CTheZones::FindInformationZoneForPosition(const CVector *v)
{
	char tmp[100];
	if (!PointLiesWithinZone(v, &InfoZoneArray[0]))
		sprintf(tmp, "x = %.3f y = %.3f z= %.3f\n", v->x, v->y, v->z);
	CZone *zone = &InfoZoneArray[0];
	for (uint16 i = 1; i < TotalNumberOfInfoZones; i++)
		if (PointLiesWithinZone(v, &InfoZoneArray[i])) {
			zone = &InfoZoneArray[i];
			break;
		}
	return zone;
}

CZone *
CTheZones::FindSmallestNavigationZoneForPosition(const CVector *v, bool findDefault, bool findNavig)
{
	PointLiesWithinZone(v, &NavigationZoneArray[0]);
	CZone *best = findDefault && NavigationZoneArray[0].type == ZONE_DEFAULT ||
			findNavig && NavigationZoneArray[0].type == ZONE_NAVIG
		? &NavigationZoneArray[0]
		: nil;
	// zone to test next
	CZone *zone = NavigationZoneArray[0].child;
	bool done = false;
	while (!done)
		if (zone == nil)
			done = true;
		// if in zone, descend into children
		else if (PointLiesWithinZone(v, zone)) {
			if (findDefault && zone->type == ZONE_DEFAULT || findNavig && zone->type == ZONE_NAVIG)
				best = zone;
			zone = zone->child;
			// otherwise try next zone
		} else
			zone = zone->next;
	return best;
}

CZoneInfo *
CTheZones::GetZoneInfo(const CVector *v, uint8 day)
{
	CZone *zone = FindInformationZoneForPosition(v);
	return zone ? (day ? &ZoneInfoArray[zone->zoneinfoDay] : &ZoneInfoArray[zone->zoneinfoNight]) : &ZoneInfoArray[0];
}

void
CTheZones::SetZoneCarInfo(int zoneid, uint8 day, int16 carDensity, int16 copCarDensity, const int16 *gangCarDensities)
{
	CZone *zone = GetInfoZone(zoneid);
	CZoneInfo *info = day ? &ZoneInfoArray[zone->zoneinfoDay] : &ZoneInfoArray[zone->zoneinfoNight];

	info->carDensity = carDensity;
	info->copThreshold = copCarDensity;
	info->gangThreshold[0] = copCarDensity + gangCarDensities[0];
	for (int i = 1; i < NUM_GANGS; i++)
		info->gangThreshold[i] = gangCarDensities[i] + info->gangThreshold[i - 1];
}

void
CTheZones::SetZoneCivilianCarInfo(int zoneid, uint8 day, const int16 *carDensities, const int16 *boatDensities)
{
	int i;
	CZone *zone = GetInfoZone(zoneid);
	CZoneInfo *info = day ? &ZoneInfoArray[zone->zoneinfoDay] : &ZoneInfoArray[zone->zoneinfoNight];

	info->carThreshold[0] = carDensities[0];
	for (i = 1; i < NUM_CAR_CLASSES; i++)
		info->carThreshold[i] = carDensities[i] + info->carThreshold[i - 1];
	info->boatThreshold[0] = boatDensities[0];
	for (i = 1; i < NUM_BOAT_CLASSES; i++)
		info->boatThreshold[i] = boatDensities[i] + info->boatThreshold[i - 1];
}

void
CTheZones::SetZonePedInfo(int zoneid, uint8 day, const int16 pedDensity, const int16 gang0Density,
	const int16 gang1Density, const int16 gang2Density, const int16 gang3Density, const int16 gang4Density,
	const int16 gang5Density, const int16 gang6Density, const int16 gang7Density, const int16 gang8Density,
	const int16 copDensity)
{
	CZone *zone = GetInfoZone(zoneid);
	CZoneInfo *info = day ? &ZoneInfoArray[zone->zoneinfoDay] : &ZoneInfoArray[zone->zoneinfoNight];

	info->pedDensity = pedDensity;
	info->gangPedThreshold[1] = gang1Density;
	info->gangPedThreshold[2] = gang2Density;
	info->gangPedThreshold[3] = gang3Density;
	info->gangPedThreshold[4] = gang4Density;
	info->gangPedThreshold[5] = gang5Density;
	info->gangPedThreshold[6] = gang6Density;
	info->gangPedThreshold[7] = gang7Density;
	info->gangPedThreshold[8] = gang8Density;
	info->gangPedThreshold[0] = gang0Density + copDensity;
	info->copPedThreshold = copDensity;
	for (int i = 1; i < NUM_GANGS; i++)
		info->gangPedThreshold[i] += info->gangPedThreshold[i - 1];
}

void
CTheZones::SetCarDensity(uint16 zoneid, uint8 day, uint16 cardensity)
{
	CZone *zone = GetInfoZone(zoneid);
	uint16 id = day ? zone->zoneinfoDay : zone->zoneinfoNight;
	ZoneInfoArray[id].carDensity = cardensity;
}

void
CTheZones::SetPedDensity(uint16 zoneid, uint8 day, uint16 peddensity)
{
	CZone *zone = GetInfoZone(zoneid);
	uint16 id = day ? zone->zoneinfoDay : zone->zoneinfoNight;
	ZoneInfoArray[id].pedDensity = peddensity;
}

void
CTheZones::SetPedGroup(uint16 zoneid, uint8 day, uint16 pedgroup)
{
	CZone *zone = GetInfoZone(zoneid);
	uint16 id = day ? zone->zoneinfoDay : zone->zoneinfoNight;
	ZoneInfoArray[id].pedGroup = pedgroup;
}

CZone *
CTheZones::GetInfoZone(uint16 i)
{
	return &InfoZoneArray[i];
}
CZone *
CTheZones::GetNavigationZone(uint16 i)
{
	return &NavigationZoneArray[i];
}
CZone *
CTheZones::GetMapZone(uint16 i)
{
	return &MapZoneArray[i];
}

void
CTheZones::GetZoneInfoForTimeOfDay(const CVector *pos, CZoneInfo *info)
{
	float n, d;
	int i;
	CZoneInfo *day = GetZoneInfo(pos, 1);
	CZoneInfo *night = GetZoneInfo(pos, 0);

	if (CClock::GetIsTimeInRange(8, 19)) {
		info->carDensity = day->carDensity;
		for (i = 0; i < NUM_CAR_CLASSES; i++)
			info->carThreshold[i] = day->carThreshold[i];
		for (i = 0; i < NUM_BOAT_CLASSES; i++)
			info->boatThreshold[i] = day->boatThreshold[i];
		for (i = 0; i < NUM_GANGS; i++)
			info->gangThreshold[i] = day->gangThreshold[i];
		info->copThreshold = day->copThreshold;
		info->pedDensity = day->pedDensity;
		info->copPedThreshold = day->copPedThreshold;
		for (i = 0; i < NUM_GANGS; i++)
			info->gangPedThreshold[i] = day->gangPedThreshold[i];
	} else if (CClock::GetIsTimeInRange(22, 5)) {
		info->carDensity = night->carDensity;
		for (i = 0; i < NUM_CAR_CLASSES; i++)
			info->carThreshold[i] = night->carThreshold[i];
		for (i = 0; i < NUM_BOAT_CLASSES; i++)
			info->boatThreshold[i] = night->boatThreshold[i];
		for (i = 0; i < NUM_GANGS; i++)
			info->gangThreshold[i] = night->gangThreshold[i];
		info->copThreshold = night->copThreshold;
		info->pedDensity = night->pedDensity;
		info->copPedThreshold = night->copPedThreshold;
		for (i = 0; i < NUM_GANGS; i++)
			info->gangPedThreshold[i] = night->gangPedThreshold[i];
	} else {
		if (CClock::GetIsTimeInRange(19, 22)) {
			n = (uint8)(CClock::GetHours() - 19) / 3.0f;
			d = 1.0f - n;
		} else {
			d = (uint8)(CClock::GetHours() - 5) / 3.0f;
			n = 1.0f - d;
		}
		//! @bug only the first line blends day and night (and does it the wrong way round); the rest uses the night
		//! values twice. Vice City has the same mistake
		info->carDensity = day->carDensity * n + night->carDensity * d;
		for (i = 0; i < NUM_CAR_CLASSES; i++)
			info->carThreshold[i] = night->carThreshold[i] * n + night->carThreshold[i] * d;
		for (i = 0; i < NUM_BOAT_CLASSES; i++)
			info->boatThreshold[i] = night->boatThreshold[i] * n + night->boatThreshold[i] * d;
		for (i = 0; i < NUM_GANGS; i++)
			info->gangThreshold[i] = night->gangThreshold[i] * n + night->gangThreshold[i] * d;
		info->copThreshold = night->copThreshold * n + night->copThreshold * d;
		info->pedDensity = night->pedDensity * n + night->pedDensity * d;
		info->copPedThreshold = night->copPedThreshold * n + night->copPedThreshold * d;
		for (i = 0; i < NUM_GANGS; i++)
			info->gangPedThreshold[i] = night->gangPedThreshold[i] * n + night->gangPedThreshold[i] * d;
	}

	if (CClock::GetIsTimeInRange(5, 19))
		info->pedGroup = day->pedGroup;
	else
		info->pedGroup = night->pedGroup;
}

int16
CTheZones::FindAudioZone(CVector *pos)
{
	for (uint16 i = 0; i < NumberOfAudioZones; i++)
		if (PointLiesWithinZone(pos, GetNavigationZone(AudioZoneArray[i])))
			return i;
	return -1;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
CTheZones *gpTheZones; // 0x3D7750
