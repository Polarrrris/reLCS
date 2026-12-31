// CWorld
#include "world.h"
#include "pools.h"
#include "modelinfo.h"
#include "dmaudio.h"
#include "population.h"
#include "projectileinfo.h"
#include "carctrl.h"
#include "fire.h"
#include "explosion.h"
#include "pathfind.h"
#include "pickups.h"
#include "shadows.h"
#include "waterlevel.h"
#include "weapon.h"
#include "glass.h"
#include "particleobject.h"
#include "modelindices.h"
#include "eventlist.h"
#include "camera.h"
#include "game.h"
#include "garages.h"

class CMessages {
public:
	static void Process();
};
extern CColPoint gaTempSphereColPoints[];

CSector *CWorld::ms_aSectors = nil;
uint16 CWorld::ms_nCurrentScanCode = 0;
CPtrList *CWorld::ms_bigBuildingsList = nil;
int32 CWorld::ms_nNumSirens = 0;
static float gStuckPlayerSpeedMult = 0.707f; // name ours
#define MAP_Z_LOW_LIMIT -100.0f
#define SQR(x) ((x) * (x))
inline bool
IsInRange(float a, float b, float range)
{
	return Abs(a - b) < range;
} // name ours
//! MAYBE: this helper and the next one are ours, whether the original had them is not known
inline bool
IsInRangeRef(float a, float b, float range)
{
	return AbsRef(a - b) < range;
} // name ours
inline CColSphere &
GetSphere(CColModel *colModel, int32 i)
{
	return colModel->spheres[i];
} // name ours
// inline in the original (CCollision::TestSphereBox in Vice City)
inline bool
TestSphereBox(const CSphere &sph, const CBox &box)
{
	if (sph.center.x + sph.radius < box.min.x)
		return false;
	if (sph.center.x - sph.radius > box.max.x)
		return false;
	if (sph.center.y + sph.radius < box.min.y)
		return false;
	if (sph.center.y - sph.radius > box.max.y)
		return false;
	if (sph.center.z + sph.radius < box.min.z)
		return false;
	if (sph.center.z - sph.radius > box.max.z)
		return false;
	return true;
}
// name ours; LCS has its own limits for the line of sight
//! MAYBE: a helper of ours, whether the original had one is not known
inline bool
IsInWorld(float x, float y)
{
	return x > -2000.0f && x < 2000.0f && y > -2000.0f && y < 2000.0f;
}
extern CVehicle *gapSirenVehicles[MAX_SIRENS];

void
CWorld::Initialise()
{
	bDoingCarCollisions = false;
	bNoMoreCollisionTorque = false;
	bIncludeDeadPeds = false;
	bIncludeCarTyres = false;
	bIncludeBikers = false;
	bForceProcessControl = false;
	bProcessCutsceneOnly = false;
	bSecondShift = false;
	pIgnoreEntity = nil;
}

void
CWorld::ClearForRestart()
{
	if (CCutsceneMgr::HasLoaded())
		CCutsceneMgr::DeleteCutsceneData();
	CProjectileInfo::RemoveAllProjectiles();
	CObject::DeleteAllTempObjects();
	CObject::DeleteAllMissionObjects();
	CPopulation::ConvertAllObjectsToDummyObjects();
	for (int32 i = 0; i < NUMPLAYERS; i++) {
		if (Players[i].m_pPed) {
			Remove(Players[i].m_pPed);
			delete Players[i].m_pPed;
			Players[i].m_pPed = nil;
		}
		Players[i].Clear();
	}
	for (int32 i = 0; i < NUMSECTORS; i++) {
		CSector *sector = &ms_aSectors[i];
		CPtrNode *node = sector->m_lists[ENTITYLIST_PEDS].first;
		while (node) {
			CEntity *e = (CEntity *)node->item;
			CPtrNode *next = node->next;
			Remove(e);
			delete e;
			node = next;
		}
		node = GetBigBuildingList(0).first;
		while (node) {
			CEntity *e = (CEntity *)node->item;
			CPtrNode *next = node->next;
			if (e->IsVehicle() && ((CVehicle *)e)->m_vehType == VEHICLE_TYPE_PLANE) {
				Remove(e);
				delete e;
			}
			node = next;
		}
		node = sector->m_lists[ENTITYLIST_VEHICLES].first;
		while (node) {
			CEntity *e = (CEntity *)node->item;
			CPtrNode *next = node->next;
			Remove(e);
			delete e;
			node = next;
		}
	}
	for (int32 i = 0; i < NUMSECTORS; i++) {}
	CPools::CheckPoolsEmpty();
}

void
CWorld::Add(CEntity *ent)
{
	if (ent->GetType() == ENTITY_TYPE_VEHICLE || ent->GetType() == ENTITY_TYPE_PED)
		DMAudio.SetEntityStatus(((CPhysical *)ent)->m_audioEntityId, true);
	if (ent->bIsBIGBuilding == true) {
		CPtrNode *node = new CPtrNode(ent);
		ms_bigBuildingsList[ent->m_level].InsertNode(node);
	} else
		ent->Add();
	if (ent->IsBuilding() || ent->IsDummy())
		return;
	if (!ent->GetIsStatic())
		((CPhysical *)ent)->AddToMovingList();
}

void
CWorld::Remove(CEntity *ent)
{
	if (ent->GetType() == ENTITY_TYPE_VEHICLE || ent->GetType() == ENTITY_TYPE_PED)
		DMAudio.SetEntityStatus(((CPhysical *)ent)->m_audioEntityId, false);
	if (ent->bIsBIGBuilding == true) {
		CPtrNode *node = ms_bigBuildingsList[ent->m_level].first;
		while (node) {
			if (node->item == ent) {
				CPtrNode *found = node;
				node = node->next;
				ms_bigBuildingsList[ent->m_level].DeleteNode(found);
			} else
				node = node->next;
		}
	} else
		ent->Remove();
	if (ent->IsBuilding() || ent->IsDummy())
		return;
	if (!ent->GetIsStatic())
		((CPhysical *)ent)->RemoveFromMovingList();
}

bool
CWorld::GetIsLineOfSightClear(const CVector &point1, const CVector &point2, bool checkBuildings, bool checkVehicles,
	bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects,
	bool ignoreFallenLights)
{
	int32 xstart, xend;
	int32 ystart, yend;
	float fy;

	AdvanceCurrentScanCode();

	xstart = GetSectorIndexX(point1.x);
	ystart = GetSectorIndexY(point1.y);
	xend = GetSectorIndexX(point2.x);
	yend = GetSectorIndexY(point2.y);

#define LOSARGS \
	CColLine(point1, point2), checkBuildings, checkVehicles, checkPeds, checkObjects, checkDummies, ignoreSeeThrough, \
		ignoreSomeObjects, ignoreFallenLights
	if (xstart == xend && ystart == yend) {
		// Only one sector
		return GetIsLineOfSightSectorClear(*GetSector(xstart, ystart), LOSARGS);
	} else if (xstart == xend) {
		// Only step in y
		if (ystart < yend) {
			for (int32 y = ystart; y <= yend; y++)
				if (!GetIsLineOfSightSectorClear(*GetSector(xstart, y), LOSARGS))
					return false;
		} else
			for (int32 y = ystart; y >= yend; y--)
				if (!GetIsLineOfSightSectorClear(*GetSector(xstart, y), LOSARGS))
					return false;
		return true;
	} else if (ystart == yend) {
		// Only step in x
		if (xstart < xend) {
			for (int32 x = xstart; x <= xend; x++)
				if (!GetIsLineOfSightSectorClear(*GetSector(x, ystart), LOSARGS))
					return false;
		} else
			for (int32 x = xstart; x >= xend; x--)
				if (!GetIsLineOfSightSectorClear(*GetSector(x, ystart), LOSARGS))
					return false;
		return true;
	} else {
		if (point1.x < point2.x) {
			// Step from left to right
			float m = (point2.y - point1.y) / (point2.x - point1.x);
			int32 y1 = ystart, y2;

			fy = point1.y + (GetWorldX(xstart + 1) - point1.x) * m;
			y2 = GetSectorIndexY(fy);
			if (y1 < y2) {
				for (int32 y = y1; y <= y2; y++)
					if (!GetIsLineOfSightSectorClear(*GetSector(xstart, y), LOSARGS))
						return false;
			} else
				for (int32 y = y1; y >= y2; y--)
					if (!GetIsLineOfSightSectorClear(*GetSector(xstart, y), LOSARGS))
						return false;

			y1 = y2;
			for (int32 x = xstart + 1; x < xend; y1 = y2, x++) {
				fy = point1.y + (GetWorldX(x + 1) - point1.x) * m;
				y2 = GetSectorIndexY(fy);
				if (y1 < y2) {
					for (int32 y = y1; y <= y2; y++)
						if (!GetIsLineOfSightSectorClear(*GetSector(x, y), LOSARGS))
							return false;
				} else
					for (int32 y = y1; y >= y2; y--)
						if (!GetIsLineOfSightSectorClear(*GetSector(x, y), LOSARGS))
							return false;
			}

			if (y2 < yend) {
				for (int32 y = y2; y <= yend; y++)
					if (!GetIsLineOfSightSectorClear(*GetSector(xend, y), LOSARGS))
						return false;
			} else
				for (int32 y = y2; y >= yend; y--)
					if (!GetIsLineOfSightSectorClear(*GetSector(xend, y), LOSARGS))
						return false;
		} else {
			// Step from right to left
			float m = (point2.y - point1.y) / (point2.x - point1.x);
			int32 y1 = ystart, y2;

			fy = point1.y + (GetWorldX(xstart) - point1.x) * m;
			y2 = GetSectorIndexY(fy);
			if (y1 < y2) {
				for (int32 y = y1; y <= y2; y++)
					if (!GetIsLineOfSightSectorClear(*GetSector(xstart, y), LOSARGS))
						return false;
			} else
				for (int32 y = y1; y >= y2; y--)
					if (!GetIsLineOfSightSectorClear(*GetSector(xstart, y), LOSARGS))
						return false;

			y1 = y2;
			for (int32 x = xstart - 1; x > xend; y1 = y2, x--) {
				fy = point1.y + (GetWorldX(x) - point1.x) * m;
				y2 = GetSectorIndexY(fy);
				if (y1 < y2) {
					for (int32 y = y1; y <= y2; y++)
						if (!GetIsLineOfSightSectorClear(*GetSector(x, y), LOSARGS))
							return false;
				} else
					for (int32 y = y1; y >= y2; y--)
						if (!GetIsLineOfSightSectorClear(*GetSector(x, y), LOSARGS))
							return false;
			}

			if (y2 < yend) {
				for (int32 y = y2; y <= yend; y++)
					if (!GetIsLineOfSightSectorClear(*GetSector(xend, y), LOSARGS))
						return false;
			} else
				for (int32 y = y2; y >= yend; y--)
					if (!GetIsLineOfSightSectorClear(*GetSector(xend, y), LOSARGS))
						return false;
		}
		return true;
	}
#undef LOSARGS
}

bool
CWorld::ProcessLineOfSight(const CVector &point1, const CVector &point2, CColPoint &point, CEntity *&entity,
	bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
	bool ignoreSeeThrough, bool ignoreSomeObjects, bool ignoreShootThrough, bool unk)
{
	int32 xstart, xend;
	int32 ystart, yend;
	float fy;
	float dist;

	AdvanceCurrentScanCode();

	entity = nil;
	if (!IsInWorld(point1.x, point1.y) || !IsInWorld(point2.x, point2.y))
		return false;
	xstart = Max(0, Min(NUMSECTORS_X - 1, GetSectorIndexX(point1.x)));
	ystart = Max(0, Min(NUMSECTORS_X - 1, GetSectorIndexY(point1.y)));
	xend = Max(0, Min(NUMSECTORS_X - 1, GetSectorIndexX(point2.x)));
	yend = Max(0, Min(NUMSECTORS_X - 1, GetSectorIndexY(point2.y)));
	dist = 1.0f;

#define LOSARGS \
	CColLine(point1, point2), point, dist, entity, checkBuildings, checkVehicles, checkPeds, checkObjects, \
		checkDummies, ignoreSeeThrough, ignoreSomeObjects, ignoreShootThrough, unk
	if (xstart == xend && ystart == yend) {
		// Only one sector
		return ProcessLineOfSightSector(*GetSector(xstart, ystart), LOSARGS);
	} else if (xstart == xend) {
		// Only step in y
		if (ystart < yend) {
			for (int32 y = ystart; y <= yend; y++)
				ProcessLineOfSightSector(*GetSector(xstart, y), LOSARGS);
		} else
			for (int32 y = ystart; y >= yend; y--)
				ProcessLineOfSightSector(*GetSector(xstart, y), LOSARGS);
		return dist < 1.0f;
	} else if (ystart == yend) {
		// Only step in x
		if (xstart < xend) {
			for (int32 x = xstart; x <= xend; x++)
				ProcessLineOfSightSector(*GetSector(x, ystart), LOSARGS);
		} else
			for (int32 x = xstart; x >= xend; x--)
				ProcessLineOfSightSector(*GetSector(x, ystart), LOSARGS);
		return dist < 1.0f;
	} else {
		// not clamped any more
		if (point1.x < point2.x) {
			// Step from left to right
			float m = (point2.y - point1.y) / (point2.x - point1.x);
			int32 xstart = GetSectorIndexX(point1.x);
			int32 ystart = GetSectorIndexY(point1.y);
			int32 xend = GetSectorIndexX(point2.x);
			int32 yend = GetSectorIndexY(point2.y);
			int32 y1 = ystart, y2;

			fy = point1.y + (GetWorldX(xstart + 1) - point1.x) * m;
			y2 = GetSectorIndexY(fy);
			if (y1 < y2) {
				for (int32 y = y1; y <= y2; y++)
					ProcessLineOfSightSector(*GetSector(xstart, y), LOSARGS);
			} else
				for (int32 y = y1; y >= y2; y--)
					ProcessLineOfSightSector(*GetSector(xstart, y), LOSARGS);

			y1 = y2;
			for (int32 x = xstart + 1; x < xend; y1 = y2, x++) {
				fy = point1.y + (GetWorldX(x + 1) - point1.x) * m;
				y2 = GetSectorIndexY(fy);
				if (y1 < y2) {
					for (int32 y = y1; y <= y2; y++)
						ProcessLineOfSightSector(*GetSector(x, y), LOSARGS);
				} else
					for (int32 y = y1; y >= y2; y--)
						ProcessLineOfSightSector(*GetSector(x, y), LOSARGS);
			}

			if (y2 < yend) {
				for (int32 y = y2; y <= yend; y++)
					ProcessLineOfSightSector(*GetSector(xend, y), LOSARGS);
			} else
				for (int32 y = y2; y >= yend; y--)
					ProcessLineOfSightSector(*GetSector(xend, y), LOSARGS);
		} else {
			// Step from right to left
			float m = (point2.y - point1.y) / (point2.x - point1.x);
			int32 xstart = GetSectorIndexX(point1.x);
			int32 ystart = GetSectorIndexY(point1.y);
			int32 xend = GetSectorIndexX(point2.x);
			int32 yend = GetSectorIndexY(point2.y);
			int32 y1 = ystart, y2;

			fy = point1.y + (GetWorldX(xstart) - point1.x) * m;
			y2 = GetSectorIndexY(fy);
			if (y1 < y2) {
				for (int32 y = y1; y <= y2; y++)
					ProcessLineOfSightSector(*GetSector(xstart, y), LOSARGS);
			} else
				for (int32 y = y1; y >= y2; y--)
					ProcessLineOfSightSector(*GetSector(xstart, y), LOSARGS);

			y1 = y2;
			for (int32 x = xstart - 1; x > xend; y1 = y2, x--) {
				fy = point1.y + (GetWorldX(x) - point1.x) * m;
				y2 = GetSectorIndexY(fy);
				if (y1 < y2) {
					for (int32 y = y1; y <= y2; y++)
						ProcessLineOfSightSector(*GetSector(x, y), LOSARGS);
				} else
					for (int32 y = y1; y >= y2; y--)
						ProcessLineOfSightSector(*GetSector(x, y), LOSARGS);
			}

			if (y2 < yend) {
				for (int32 y = y2; y <= yend; y++)
					ProcessLineOfSightSector(*GetSector(xend, y), LOSARGS);
			} else
				for (int32 y = y2; y >= yend; y--)
					ProcessLineOfSightSector(*GetSector(xend, y), LOSARGS);
		}
		return dist < 1.0f;
	}
#undef LOSARGS
}

bool
CWorld::ProcessLineOfSightSector(CSector &sector, const CColLine &line, CColPoint &point, float &dist, CEntity *&entity,
	bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
	bool ignoreSeeThrough, bool ignoreSomeObjects, bool ignoreShootThrough, bool unk)
{
	float mindist = dist;
	bool deadPeds = !!bIncludeDeadPeds;
	bool bikers = !!bIncludeBikers;
	bIncludeDeadPeds = false;
	bIncludeBikers = false;

	if (checkBuildings) {
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_BUILDINGS], line, point, mindist, entity,
			ignoreSeeThrough, false, ignoreShootThrough);
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_BUILDINGS_OVERLAP], line, point, mindist, entity,
			ignoreSeeThrough, false, ignoreShootThrough);
	}
	if (checkVehicles) {
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_VEHICLES], line, point, mindist, entity,
			ignoreSeeThrough, false, ignoreShootThrough);
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_VEHICLES_OVERLAP], line, point, mindist, entity,
			ignoreSeeThrough, false, ignoreShootThrough);
	}
	if (checkPeds) {
		if (deadPeds)
			bIncludeDeadPeds = true;
		if (bikers)
			bIncludeBikers = true;
		ProcessLineOfSightSectorList(
			sector.m_lists[ENTITYLIST_PEDS], line, point, mindist, entity, ignoreSeeThrough, false, ignoreShootThrough);
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_PEDS_OVERLAP], line, point, mindist, entity,
			ignoreSeeThrough, false, ignoreShootThrough);
		bIncludeDeadPeds = false;
		bIncludeBikers = false;
	}
	if (checkObjects) {
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_OBJECTS], line, point, mindist, entity, ignoreSeeThrough,
			ignoreSomeObjects, ignoreShootThrough);
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_OBJECTS_OVERLAP], line, point, mindist, entity,
			ignoreSeeThrough, ignoreSomeObjects, ignoreShootThrough);
	}
	if (unk)
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_2], line, point, mindist, entity, ignoreSeeThrough,
			ignoreSomeObjects, ignoreShootThrough);
	if (checkDummies) {
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_DUMMIES], line, point, mindist, entity, ignoreSeeThrough,
			false, ignoreShootThrough);
		ProcessLineOfSightSectorList(sector.m_lists[ENTITYLIST_DUMMIES_OVERLAP], line, point, mindist, entity,
			ignoreSeeThrough, false, ignoreShootThrough);
	}

	bIncludeDeadPeds = deadPeds;
	bIncludeBikers = bikers;

	if (mindist < dist) {
		dist = mindist;
		return true;
	} else
		return false;
}

bool
CWorld::ProcessLineOfSightSectorList(CPtrList &list, const CColLine &line, CColPoint &point, float &dist,
	CEntity *&entity, bool ignoreSeeThrough, bool ignoreSomeObjects, bool ignoreShootThrough)
{
	bool deadPeds = false;
	bool bikers = false;
	bool carTyres = false;
	float mindist = dist;
	CPtrNode *node = list.first;
	CEntity *e;
	CColModel *colmodel;
	CColPoint tyreColPoint;
	CColModel tyreCol;
	CColSphere tyreSpheres[6];
	float tyreDist;

	if (bIncludeCarTyres && node && ((CEntity *)node->item)->IsVehicle()) {
		carTyres = true;
		tyreCol.numLines = 0;
		tyreCol.numBoxes = 0;
		tyreCol.numTriangles = 0;
		tyreCol.spheres = tyreSpheres;
		tyreCol.numSpheres = ARRAY_SIZE(tyreSpheres);
	}
	if (node && bIncludeDeadPeds && ((CEntity *)node->item)->IsPed())
		deadPeds = true;
	if (node && bIncludeBikers && ((CEntity *)node->item)->IsPed())
		bikers = true;

	while (node) {
		e = (CEntity *)node->item;
		node = node->next;
		if (e->m_scanCode != GetCurrentScanCode() && e != pIgnoreEntity && (e->bUsesCollision || deadPeds || bikers) &&
			!(ignoreSomeObjects && CameraToIgnoreThisObject(e))) {
			colmodel = nil;
			e->m_scanCode = GetCurrentScanCode();
			tyreDist = mindist;

			if (e->IsPed()) {
				if (e->bUsesCollision || deadPeds && ((CPed *)e)->m_nPedState == PED_DEAD ||
					bikers && ((CPed *)e)->bInVehicle && ((CPed *)e)->m_pMyVehicle &&
						(((CPed *)e)->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BIKE ||
							((CPed *)e)->m_pMyVehicle->m_vehType == VEHICLE_TYPE_BOAT))
					colmodel = ((CPedModelInfo *)CModelInfo::GetModelInfo(e->GetModelIndex()))
								   ->AnimatePedColModelSkinned(((CPed *)e)->GetClump());
				else
					colmodel = nil;
			} else if (e->bUsesCollision)
				colmodel = CModelInfo::GetColModel(e->GetModelIndex());

			if (colmodel &&
				CCollision::ProcessLineOfSight(
					line, e->GetMatrix(), *colmodel, point, mindist, ignoreSeeThrough, ignoreShootThrough))
				entity = e;
			if (carTyres && ((CVehicle *)e)->SetUpWheelColModel(&tyreCol) &&
				CCollision::ProcessLineOfSight(
					line, e->GetMatrix(), tyreCol, tyreColPoint, tyreDist, false, ignoreShootThrough)) {
				if (tyreDist < mindist) {
					mindist = tyreDist;
					point = tyreColPoint;
					entity = e;
				} else {
					float dp1 = DotProduct(line.p1 - line.p0, e->GetRight());
					float dp2 = DotProduct(point.point - e->GetPosition(), e->GetRight());
					if (dp1 < -0.85f && dp2 > 0.0f || dp1 > 0.85f && dp2 < 0.0f) {
						mindist = tyreDist;
						point = tyreColPoint;
						entity = e;
					}
				}
			}
		}
	}
	tyreCol.spheres = nil;

	if (mindist < dist) {
		dist = mindist;
		return true;
	} else
		return false;
}

bool
CWorld::ProcessVerticalLine(const CVector &point1, float z2, CColPoint &point, CEntity *&entity, bool checkBuildings,
	bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough,
	CStoredCollPoly *poly, bool ignoreFallenLights)
{
	AdvanceCurrentScanCode();
	CSector *sector = GetSector(Max(0, Min(NUMSECTORS_X - 1, GetSectorIndexX(point1.x))),
		Max(0, Min(NUMSECTORS_X - 1, GetSectorIndexY(point1.y))));
	CColLine line(point1, CVector(point1.x, point1.y, z2));
	return ProcessVerticalLineSector(*sector, line, point, entity, checkBuildings, checkVehicles, checkPeds,
		checkObjects, checkDummies, ignoreSeeThrough, poly, ignoreFallenLights);
}

bool
CWorld::ProcessVerticalLineSector(CSector &sector, const CColLine &line, CColPoint &point, CEntity *&entity,
	bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
	bool ignoreSeeThrough, CStoredCollPoly *poly, bool ignoreFallenLights)
{
	float mindist = 1.0f;
	if (checkBuildings) {
		ProcessVerticalLineSectorList(
			sector.m_lists[ENTITYLIST_BUILDINGS], line, point, mindist, entity, ignoreSeeThrough, poly, false);
		ProcessVerticalLineSectorList(
			sector.m_lists[ENTITYLIST_BUILDINGS_OVERLAP], line, point, mindist, entity, ignoreSeeThrough, poly, false);
	}
	if (checkVehicles) {
		ProcessVerticalLineSectorList(
			sector.m_lists[ENTITYLIST_VEHICLES], line, point, mindist, entity, ignoreSeeThrough, poly, false);
		ProcessVerticalLineSectorList(
			sector.m_lists[ENTITYLIST_VEHICLES_OVERLAP], line, point, mindist, entity, ignoreSeeThrough, poly, false);
	}
	if (checkPeds) {
		ProcessVerticalLineSectorList(
			sector.m_lists[ENTITYLIST_PEDS], line, point, mindist, entity, ignoreSeeThrough, poly, false);
		ProcessVerticalLineSectorList(
			sector.m_lists[ENTITYLIST_PEDS_OVERLAP], line, point, mindist, entity, ignoreSeeThrough, poly, false);
	}
	if (checkObjects) {
		ProcessVerticalLineSectorList(sector.m_lists[ENTITYLIST_OBJECTS], line, point, mindist, entity,
			ignoreSeeThrough, poly, ignoreFallenLights);
		ProcessVerticalLineSectorList(sector.m_lists[ENTITYLIST_OBJECTS_OVERLAP], line, point, mindist, entity,
			ignoreSeeThrough, poly, ignoreFallenLights);
	}
	if (checkDummies) {
		ProcessVerticalLineSectorList(
			sector.m_lists[ENTITYLIST_DUMMIES], line, point, mindist, entity, ignoreSeeThrough, poly, false);
		ProcessVerticalLineSectorList(
			sector.m_lists[ENTITYLIST_DUMMIES_OVERLAP], line, point, mindist, entity, ignoreSeeThrough, poly, false);
	}
	return mindist < 1.0f;
}

bool
CWorld::ProcessVerticalLineSectorList(CPtrList &list, const CColLine &line, CColPoint &point, float &dist,
	CEntity *&entity, bool ignoreSeeThrough, CStoredCollPoly *poly, bool ignoreFallenLights)
{
	float mindist = dist;
	CPtrNode *node = list.first;
	while (node) {
		CEntity *e = (CEntity *)node->item;
		node = node->next;
		if (!e)
			continue;
		if (!(e->IsObject() && ((CObject *)e)->bIsStreetLight == true && ignoreFallenLights) || e->GetUp().z >= 0.66f)
			if (e->m_scanCode != GetCurrentScanCode() && e->bUsesCollision) {
				e->m_scanCode = GetCurrentScanCode();
				if (CCollision::ProcessVerticalLine(
						line, e->GetMatrix(), *e->GetColModel(), point, mindist, ignoreSeeThrough, false, poly))
					entity = e;
			}
	}
	if (mindist < dist) {
		dist = mindist;
		return true;
	}
	return false;
}

void
CWorld::TriggerExplosion(
	const CVector &position, float radius, float power, CEntity *creator, bool processVehicleBombTimer, bool unk)
{
	int32 minX = Max(GetSectorIndexX(position.x - radius), 0);
	int32 minY = Max(GetSectorIndexY(position.y - radius), 0);
	int32 maxX = Min(GetSectorIndexX(position.x + radius), 99);
	int32 maxY = Min(GetSectorIndexY(position.y + radius), 99);

	for (int32 y = minY; y <= maxY; y++) {
		for (int32 x = minX; x <= maxX; x++) {
			CSector *sector = GetSector(x, y);
			TriggerExplosionSectorList(
				sector->m_lists[ENTITYLIST_VEHICLES], position, radius, power, creator, processVehicleBombTimer, unk);
			TriggerExplosionSectorList(
				sector->m_lists[ENTITYLIST_PEDS], position, radius, power, creator, processVehicleBombTimer, unk);
			TriggerExplosionSectorList(
				sector->m_lists[ENTITYLIST_OBJECTS], position, radius, power, creator, processVehicleBombTimer, unk);
		}
	}
}

void
CWorld::TriggerExplosionSectorList(CPtrList &list, const CVector &position, float radius, float power, CEntity *creator,
	bool processVehicleBombTimer, bool unk)
{
	CPtrNode *node = list.first;
	float damageMultiplier;
	while (node) {
		CPhysical *e = (CPhysical *)node->item;
		node = node->next;
		CVector entityPos = e->GetPosition();
		CVector diff = e->GetPosition() - position;
		float distance = diff.Magnitude();
		if (radius > distance) {
			CWeapon::BlowUpExplosiveThings(e);
			CPed *ped = (CPed *)e;
			CObject *object = (CObject *)e;
			CVehicle *vehicle = (CVehicle *)e;
			if (!e->GetExplosionProof() && !(e->IsPed() && ped->bInVehicle)) {
				if (e->GetIsStatic()) {
					if (e->IsObject()) {
						if (power > object->m_fUprootLimit || object->GetModelIndex() == gpModelIndices->MI_FENCE ||
							object->GetModelIndex() == gpModelIndices->MI_FENCE2) {
							if (IsGlass(object->GetModelIndex())) {
								CGlass::WindowRespondsToExplosion(object, position);
							} else {
								object->SetIsStatic(false);
								object->AddToMovingList();
								if (object->GetModelIndex() == gpModelIndices->MI_FIRE_HYDRANT &&
									object->bHasBeenDamaged == false) {
									CVector pos = e->GetPosition();
									pos.z -= 0.5f;
									CParticleObject::AddObject(5, pos, true);
									CParticleObject::AddObject(6, pos, true);
									object->bHasBeenDamaged = true;
								} else if (e->IsObject() && !IsExplosiveThingModel(object->GetModelIndex()))
									object->bHasBeenDamaged = true;
							}
						}
						if (e->GetIsStatic()) {
							damageMultiplier = Min((radius - distance) * 2.0f / radius, 1.0f);
							object->ObjectDamage(300.0f * damageMultiplier, nil);
						}
					} else {
						e->SetIsStatic(false);
						e->AddToMovingList();
					}
				}
				if (!e->GetIsStatic()) {
					damageMultiplier = Min((radius - distance) * 2.0f / radius, 1.0f);
					// Both in one line, as the padding of the original shows
					// clang-format off
					float impulse = damageMultiplier / 1400.0f, force = power * e->m_fMass * impulse / Max(0.01f, distance);
					// clang-format on
					CVector forceDir = diff * force;
					if (forceDir.z < 0.0f)
						forceDir.z = 0.0f;
					if (e == FindPlayerPed())
						forceDir.z = Min(forceDir.z, 1.0f);
					e->ApplyMoveForce(forceDir);
					if (!e->bPedPhysics) {
						float boundRadius = e->GetBoundRadius();
						float pointZ = Min(Max(position.z - entityPos.z, -boundRadius), boundRadius);
						e->ApplyTurnForce(forceDir, CVector(0.0f, 0.0f, pointZ));
					}
					if (e->IsVehicle()) {
						if (e->GetStatus() == STATUS_SIMPLE) {
							e->SetStatus(STATUS_PHYSICS);
							CCarCtrl::SwitchVehicleToRealPhysics(vehicle);
						}
						int32 multiplier = unk ? 2 : 1;
						float damage = multiplier * 1100.0f;
						vehicle->InflictDamage(
							creator, WEAPONTYPE_EXPLOSION, damageMultiplier * damage, CVector(0.0f, 0.0f, 0.0f));
						if (processVehicleBombTimer) {
							if (vehicle->m_nBombTimer)
								vehicle->m_nBombTimer /= 10;
						}
					} else if (e->IsPed()) {
						if (!(e == FindPlayerPed() &&
								TheCamera.PlayerWeaponMode.Mode == CCam::MODE_HELICANNON_1STPERSON &&
								ped->m_nPedState == PED_SNIPER_MODE)) {
							int32 direction = ped->GetLocalDirection(CVector2D(-forceDir.x, -forceDir.y));
							if (ped->m_attachedTo && ped->m_attachedTo->IsVehicle() &&
								ped->m_attachedTo->GetStatus() == STATUS_WRECKED)
								ped->InflictDamage(creator, WEAPONTYPE_EXPLOSION, 1000.0f, PEDPIECE_TORSO, direction);
							else {
								if (ped->m_attachedTo == nil) {
									ped->bIsStanding = false;
									ped->ApplyMoveForce(CVector(0.0f, 0.0f, 2.0f));
								}
								int32 multiplier = unk ? 2 : 1;
								float damage = multiplier * 250.0f;
								ped->InflictDamage(creator, WEAPONTYPE_EXPLOSION, damageMultiplier * damage,
									PEDPIECE_TORSO, direction);
							}
							if (ped->m_nPedState != PED_DIE)
								ped->SetFall(2000, (AnimationId)(direction + ANIM_STD_HIGHIMPACT_FRONT), 0);
							if (creator && creator->IsPed()) {
								if (ped->m_nPedType == PEDTYPE_COP)
									CEventList::RegisterEvent(
										EVENT_SHOOT_COP, EVENT_ENTITY_PED, e, (CPed *)creator, 10000);
								else
									CEventList::RegisterEvent(
										EVENT_SHOOT_PED, EVENT_ENTITY_PED, e, (CPed *)creator, 10000);
								ped->RegisterThreatWithGangPeds(creator);
							}
						}
					} else if (e->IsObject())
						object->ObjectDamage(300.0f * damageMultiplier, nil);
				}
			}
		}
	}
}

void
CWorld::Process()
{
	CPtrNode *node;
	CPhysical *e;

	if (!(CTimer::m_FrameCounter & 63))
		CReferences::PruneAllReferencesInWorld();

	if (bProcessCutsceneOnly) {
		for (int32 i = 0; i < CCutsceneMgr::NUMCUTSCENEOBJECTS; i++) {
			e = CCutsceneMgr::GetCutsceneObject(i);
			if (e && e->m_entryInfoList.first) {
				e->UpdateAnim();
				e->ProcessControl();
				e->ProcessCollision();
				e->GetMatrix().UpdateRW();
				e->UpdateRslNode();
			}
		}
		CRecordDataForChase::ProcessControlCars();
		CRecordDataForChase::SaveOrRetrieveCarPositions();
	} else {
		node = ms_listMovingEntityPtrs.first;
		while (node) {
			e = (CPhysical *)node->item;
			node = node->next;
			if (e->bRemoveFromWorld == false)
				e->UpdateAnim();
		}
		MakeSirenList();
		node = ms_listMovingEntityPtrs.first;
		while (node) {
			e = (CPhysical *)node->item;
			node = node->next;
			if (e->bRemoveFromWorld == true)
				RemoveEntityInsteadOfProcessingIt(e);
			else {
				if (!CCutsceneMgr::IsCutsceneProcessing() || e->UpdatesInCutscene())
					e->ProcessControl();
				if (e->GetIsStatic())
					e->RemoveFromMovingList();
			}
		}
		bForceProcessControl = true;
		node = ms_listMovingEntityPtrs.first;
		while (node) {
			e = (CPhysical *)node->item;
			node = node->next;
			if (e->bWasPostponed) {
				if (e->bRemoveFromWorld == true)
					RemoveEntityInsteadOfProcessingIt(e);
				else {
					e->ProcessControl();
					if (e->GetIsStatic())
						e->RemoveFromMovingList();
				}
			}
		}
		bForceProcessControl = false;
		bNoMoreCollisionTorque = false;
		node = ms_listMovingEntityPtrs.first;
		while (node) {
			e = (CPhysical *)node->item;
			node = node->next;
			if (!e->bIsInSafePosition) {
				e->ProcessCollision();
				e->GetMatrix().UpdateRW();
				e->UpdateRslNode();
			}
		}
		bNoMoreCollisionTorque = true;
		for (int32 i = 0; i < 4; i++) {
			node = ms_listMovingEntityPtrs.first;
			while (node) {
				e = (CPhysical *)node->item;
				node = node->next;
				if (!e->bIsInSafePosition) {
					e->ProcessCollision();
					e->GetMatrix().UpdateRW();
					e->UpdateRslNode();
				}
			}
		}
		node = ms_listMovingEntityPtrs.first;
		while (node) {
			e = (CPhysical *)node->item;
			node = node->next;
			if (!e->bIsInSafePosition) {
				e->SetIsStuck(true);
				e->ProcessCollision();
				e->GetMatrix().UpdateRW();
				e->UpdateRslNode();
				if (!e->bIsInSafePosition)
					e->SetIsStuck(true);
			}
		}
		bSecondShift = false;
		node = ms_listMovingEntityPtrs.first;
		while (node) {
			e = (CPhysical *)node->item;
			node = node->next;
			if (!e->bIsInSafePosition) {
				e->ProcessShift();
				e->GetMatrix().UpdateRW();
				e->UpdateRslNode();
				if (!e->bIsInSafePosition)
					e->SetIsStuck(true);
			}
		}
		bSecondShift = true;
		node = ms_listMovingEntityPtrs.first;
		while (node) {
			e = (CPhysical *)node->item;
			node = node->next;
			if (!e->bIsInSafePosition) {
				e->ProcessShift();
				e->GetMatrix().UpdateRW();
				e->UpdateRslNode();
				if (!e->bIsInSafePosition) {
					e->SetIsStuck(true);
					if (e->IsPlayerStatus()) {
						e->m_vecMoveSpeed *= powf(gStuckPlayerSpeedMult, CTimer::GetTimeStep());
						e->ApplyMoveSpeed();
						e->ApplyTurnSpeed();
					}
				}
			}
			do { //! GUESS: an empty macro, shown by the padding behind the loop
			} while (0);
		}
		node = ms_listMovingEntityPtrs.first;
		while (node) {
			e = (CPhysical *)node->item;
			node = node->next;
			if (e->GetType() == ENTITY_TYPE_PED) {
				CPed *ped = (CPed *)e;
				if (ped->bInVehicle && ped->m_nPedState != PED_EXIT_TRAIN || ped->m_nPedState == PED_ENTER_CAR ||
					ped->m_nPedState == PED_CARJACK) {
					CVehicle *vehicle = ped->m_pMyVehicle;
					if (vehicle) {
						if (vehicle->m_vehType == VEHICLE_TYPE_TRAIN)
							ped->SetPedPositionInTrain();
						else
							switch (ped->m_nPedState) {
							case PED_ENTER_CAR:
							case PED_CARJACK: ped->EnterCar(); break;
							case PED_ARRESTED:
								if (ped->m_nLastPedState != PED_DRAG_FROM_CAR) {
									ped->SetPedPositionInCar();
									break;
								}
								// fall through
							case PED_DRAG_FROM_CAR: ped->BeingDraggedFromCar(); break;
							case PED_EXIT_CAR: ped->ExitCar(); break;
							default: ped->SetPedPositionInCar(); break;
							}
						ped->GetMatrix().UpdateRW();
						ped->UpdateRslNode();
					} else {
						ped->bInVehicle = false;
						ped->QuitEnteringCar();
					}
				} else if (ped->m_attachedTo) {
					ped->PositionAttachedPed();
					ped->GetMatrix().UpdateRW();
					ped->UpdateRslNode();
				}
			} else if (e->GetType() == ENTITY_TYPE_OBJECT) {
				CObject *object = (CObject *)e;
				if (object->m_attachedTo) {
					object->PositionAttachedObject();
					object->GetMatrix().UpdateRW();
					object->UpdateRslNode();
				}
			}
		}
		CMessages::Process();
		if (Players[PlayerInFocus].m_pPed)
			Players[PlayerInFocus].Process();
		CRecordDataForChase::SaveOrRetrieveCarPositions();
		if ((CTimer::m_FrameCounter & 7) == 1)
			RemoveFallenPeds();
		else if ((CTimer::m_FrameCounter & 7) == 5)
			RemoveFallenCars();
	}
}

CVehicle *
CWorld::GetClosestSirenVehicle(int32 i)
{
	if (i >= ms_nNumSirens)
		return nil;
	return gapSirenVehicles[i];
}

void
CWorld::MakeSirenList()
{
	int32 distances[MAX_SIRENS];
	ms_nNumSirens = 0;
	CPtrNode *node = ms_listMovingEntityPtrs.first;
	CPed *player = FindPlayerPed();
	for (; node; node = node->next) {
		CVehicle *vehicle = (CVehicle *)node->item;
		if (vehicle->GetType() == ENTITY_TYPE_VEHICLE && (vehicle->m_bSirenOrAlarm || vehicle->IsAlarmOn()) &&
			FindPlayerVehicle() != vehicle) {
			gapSirenVehicles[ms_nNumSirens] = vehicle;
			distances[ms_nNumSirens] = (int32)Sqrt(SQR(player->GetPosition().x - vehicle->GetPosition().x) +
				SQR(player->GetPosition().y - vehicle->GetPosition().y));
			ms_nNumSirens++;
			if (ms_nNumSirens >= MAX_SIRENS)
				break;
		}
	}
	bool swapped;
	do {
		swapped = false;
		for (int32 i = 0; i < ms_nNumSirens - 1; i++) {
			if (distances[i] > distances[i + 1]) {
				int32 dist = distances[i];
				CVehicle *vehicle = gapSirenVehicles[i];
				distances[i] = distances[i + 1];
				gapSirenVehicles[i] = gapSirenVehicles[i + 1];
				distances[i + 1] = dist;
				gapSirenVehicles[i + 1] = vehicle;
				swapped = true;
			}
		}
	} while (swapped);
}

void
CWorld::ClearScanCodes()
{
	for (int32 i = 0; i < NUMSECTORS; i++) {
		CSector *s = &ms_aSectors[i];
		CPtrNode *node;
		for (node = s->m_lists[ENTITYLIST_BUILDINGS].first; node; node = node->next)
			((CEntity *)node->item)->m_scanCode = 0;
		for (node = s->m_lists[ENTITYLIST_VEHICLES].first; node; node = node->next)
			((CEntity *)node->item)->m_scanCode = 0;
		for (node = s->m_lists[ENTITYLIST_PEDS].first; node; node = node->next)
			((CEntity *)node->item)->m_scanCode = 0;
		for (node = s->m_lists[ENTITYLIST_OBJECTS].first; node; node = node->next)
			((CEntity *)node->item)->m_scanCode = 0;
		for (node = s->m_lists[ENTITYLIST_DUMMIES].first; node; node = node->next)
			((CEntity *)node->item)->m_scanCode = 0;
	}
}

bool
CWorld::GetIsLineOfSightSectorClear(CSector &sector, const CColLine &line, bool checkBuildings, bool checkVehicles,
	bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSeeThrough, bool ignoreSomeObjects,
	bool ignoreFallenLights)
{
	if (checkBuildings) {
		if (!GetIsLineOfSightSectorListClear(
				sector.m_lists[ENTITYLIST_BUILDINGS], line, ignoreSeeThrough, false, false))
			return false;
		if (!GetIsLineOfSightSectorListClear(
				sector.m_lists[ENTITYLIST_BUILDINGS_OVERLAP], line, ignoreSeeThrough, false, false))
			return false;
	}
	if (checkVehicles) {
		if (!GetIsLineOfSightSectorListClear(sector.m_lists[ENTITYLIST_VEHICLES], line, ignoreSeeThrough, false, false))
			return false;
		if (!GetIsLineOfSightSectorListClear(
				sector.m_lists[ENTITYLIST_VEHICLES_OVERLAP], line, ignoreSeeThrough, false, false))
			return false;
	}
	if (checkPeds) {
		if (!GetIsLineOfSightSectorListClear(sector.m_lists[ENTITYLIST_PEDS], line, ignoreSeeThrough, false, false))
			return false;
		if (!GetIsLineOfSightSectorListClear(
				sector.m_lists[ENTITYLIST_PEDS_OVERLAP], line, ignoreSeeThrough, false, false))
			return false;
	}
	if (checkObjects) {
		if (!GetIsLineOfSightSectorListClear(
				sector.m_lists[ENTITYLIST_OBJECTS], line, ignoreSeeThrough, ignoreSomeObjects, ignoreFallenLights))
			return false;
		if (!GetIsLineOfSightSectorListClear(sector.m_lists[ENTITYLIST_OBJECTS_OVERLAP], line, ignoreSeeThrough,
				ignoreSomeObjects, ignoreFallenLights))
			return false;
	}
	if (checkDummies) {
		if (!GetIsLineOfSightSectorListClear(sector.m_lists[ENTITYLIST_DUMMIES], line, ignoreSeeThrough, false, false))
			return false;
		if (!GetIsLineOfSightSectorListClear(
				sector.m_lists[ENTITYLIST_DUMMIES_OVERLAP], line, ignoreSeeThrough, false, false))
			return false;
	}
	return true;
}

bool
CWorld::GetIsLineOfSightSectorListClear(
	CPtrList &list, const CColLine &line, bool ignoreSeeThrough, bool ignoreSomeObjects, bool ignoreFallenLights)
{
	CPtrNode *node = list.first;
	while (node) {
		CEntity *e = (CEntity *)node->item;
		node = node->next;
		if (!e)
			continue;
		if (!(e->IsObject() && ((CObject *)e)->bIsStreetLight == true && ignoreFallenLights) || e->GetUp().z >= 0.66f)
			if (e->m_scanCode != GetCurrentScanCode() && e->bUsesCollision) {
				e->m_scanCode = GetCurrentScanCode();
				if (e != pIgnoreEntity && !(ignoreSomeObjects && CameraToIgnoreThisObject(e))) {
					if (CCollision::TestLineOfSight(line, e->GetMatrix(), *e->GetColModel(), ignoreSeeThrough, false))
						return false;
				}
			}
	}
	return true;
}

void
CWorld::FindObjectsInRange(const CVector &centre, float radius, bool ignoreZ, int16 *numObjects, int16 lastObject,
	CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies,
	bool)
{
	int32 minX = Max(GetSectorIndexX(centre.x - radius), 0);
	int32 minY = Max(GetSectorIndexY(centre.y - radius), 0);
	int32 maxX = Min(GetSectorIndexX(centre.x + radius), NUMSECTORS_X - 1);
	int32 maxY = Min(GetSectorIndexY(centre.y + radius), NUMSECTORS_X - 1);
	AdvanceCurrentScanCode();
	*numObjects = 0;
	for (int32 y = minY; y <= maxY; y++)
		for (int32 x = minX; x <= maxX; x++) {
			CSector *sector = GetSector(x, y);
			if (checkBuildings) {
				FindObjectsInRangeSectorList(
					sector->m_lists[ENTITYLIST_BUILDINGS], centre, radius, ignoreZ, numObjects, lastObject, objects);
				FindObjectsInRangeSectorList(sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], centre, radius, ignoreZ,
					numObjects, lastObject, objects);
			}
			if (checkVehicles) {
				FindObjectsInRangeSectorList(
					sector->m_lists[ENTITYLIST_VEHICLES], centre, radius, ignoreZ, numObjects, lastObject, objects);
				FindObjectsInRangeSectorList(sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], centre, radius, ignoreZ,
					numObjects, lastObject, objects);
			}
			if (checkPeds) {
				FindObjectsInRangeSectorList(
					sector->m_lists[ENTITYLIST_PEDS], centre, radius, ignoreZ, numObjects, lastObject, objects);
				FindObjectsInRangeSectorList(
					sector->m_lists[ENTITYLIST_PEDS_OVERLAP], centre, radius, ignoreZ, numObjects, lastObject, objects);
			}
			if (checkObjects) {
				FindObjectsInRangeSectorList(
					sector->m_lists[ENTITYLIST_OBJECTS], centre, radius, ignoreZ, numObjects, lastObject, objects);
				FindObjectsInRangeSectorList(sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], centre, radius, ignoreZ,
					numObjects, lastObject, objects);
			}
			if (checkDummies) {
				FindObjectsInRangeSectorList(
					sector->m_lists[ENTITYLIST_DUMMIES], centre, radius, ignoreZ, numObjects, lastObject, objects);
				FindObjectsInRangeSectorList(sector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], centre, radius, ignoreZ,
					numObjects, lastObject, objects);
			}
		}
}

void
CWorld::FindObjectsInRangeSectorList(CPtrList &list, const CVector &centre, float radius, bool ignoreZ,
	int16 *numObjects, int16 lastObject, CEntity **objects)
{
	float radiusSqr = radius * radius;
	CPtrNode *node = list.first;
	while (node) {
		CEntity *e = (CEntity *)node->item;
		node = node->next;
		if (e->m_scanCode != GetCurrentScanCode()) {
			e->m_scanCode = GetCurrentScanCode();
			CVector diff;
			diff = centre - e->GetPosition();
			float distSqr;
			if (ignoreZ)
				distSqr = diff.MagnitudeSqr2D();
			else
				distSqr = diff.MagnitudeSqr();
			if (distSqr < radiusSqr && *numObjects < lastObject) {
				if (objects)
					objects[*numObjects] = e;
				(*numObjects)++;
			}
		}
	}
}

void
CWorld::FindObjectsOfTypeInRange(uint32 modelId, const CVector &position, float radius, bool check2DOnly,
	int16 *numObjects, int16 lastObject, CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds,
	bool checkObjects, bool checkDummies)
{
	int32 minX = Max(GetSectorIndexX(position.x - radius), 0);
	int32 minY = Max(GetSectorIndexY(position.y - radius), 0);
	int32 maxX = Min(GetSectorIndexX(position.x + radius), NUMSECTORS_X);
	int32 maxY = Min(GetSectorIndexY(position.y + radius), NUMSECTORS_X);
	AdvanceCurrentScanCode();
	*numObjects = 0;
	for (int32 y = minY; y <= maxY; y++)
		for (int32 x = minX; x <= maxX; x++) {
			CSector *sector = GetSector(x, y);
			if (checkBuildings) {
				FindObjectsOfTypeInRangeSectorList(modelId, sector->m_lists[ENTITYLIST_BUILDINGS], position, radius,
					check2DOnly, numObjects, lastObject, objects);
				FindObjectsOfTypeInRangeSectorList(modelId, sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], position,
					radius, check2DOnly, numObjects, lastObject, objects);
			}
			if (checkVehicles) {
				FindObjectsOfTypeInRangeSectorList(modelId, sector->m_lists[ENTITYLIST_VEHICLES], position, radius,
					check2DOnly, numObjects, lastObject, objects);
				FindObjectsOfTypeInRangeSectorList(modelId, sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], position,
					radius, check2DOnly, numObjects, lastObject, objects);
			}
			if (checkPeds) {
				FindObjectsOfTypeInRangeSectorList(modelId, sector->m_lists[ENTITYLIST_PEDS], position, radius,
					check2DOnly, numObjects, lastObject, objects);
				FindObjectsOfTypeInRangeSectorList(modelId, sector->m_lists[ENTITYLIST_PEDS_OVERLAP], position, radius,
					check2DOnly, numObjects, lastObject, objects);
			}
			if (checkObjects) {
				FindObjectsOfTypeInRangeSectorList(modelId, sector->m_lists[ENTITYLIST_OBJECTS], position, radius,
					check2DOnly, numObjects, lastObject, objects);
				FindObjectsOfTypeInRangeSectorList(modelId, sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], position,
					radius, check2DOnly, numObjects, lastObject, objects);
			}
			if (checkDummies) {
				FindObjectsOfTypeInRangeSectorList(modelId, sector->m_lists[ENTITYLIST_DUMMIES], position, radius,
					check2DOnly, numObjects, lastObject, objects);
				FindObjectsOfTypeInRangeSectorList(modelId, sector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], position,
					radius, check2DOnly, numObjects, lastObject, objects);
			}
		}
}

void
CWorld::FindObjectsOfTypeInRangeSectorList(uint32 modelId, CPtrList &list, const CVector &position, float radius,
	bool check2DOnly, int16 *numObjects, int16 lastObject, CEntity **objects)
{
	float radiusSqr = radius * radius;
	CPtrNode *node = list.first;
	while (node) {
		CEntity *e = (CEntity *)node->item;
		node = node->next;
		if (e->m_scanCode != GetCurrentScanCode()) {
			e->m_scanCode = GetCurrentScanCode();
			if (e->GetModelIndex() == modelId) {
				CVector diff;
				diff = position - e->GetPosition();
				float distSqr;
				if (check2DOnly)
					distSqr = diff.MagnitudeSqr2D();
				else
					distSqr = diff.MagnitudeSqr();
				if (distSqr < radiusSqr && *numObjects < lastObject) {
					if (objects)
						objects[*numObjects] = e;
					(*numObjects)++;
				}
			}
		}
	}
}

void
CWorld::FindObjectsKindaColliding(const CVector &position, float radius, bool check2DOnly, int16 *numObjects,
	int16 lastObject, CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects,
	bool checkDummies)
{
	int32 minX = Max(GetSectorIndexX(position.x - radius), 0);
	int32 minY = Max(GetSectorIndexY(position.y - radius), 0);
	int32 maxX = Min(GetSectorIndexX(position.x + radius), NUMSECTORS_X);
	int32 maxY = Min(GetSectorIndexY(position.y + radius), NUMSECTORS_X);
	AdvanceCurrentScanCode();
	*numObjects = 0;
	for (int32 y = minY; y <= maxY; y++)
		for (int32 x = minX; x <= maxX; x++) {
			CSector *sector = GetSector(x, y);
			if (checkBuildings) {
				FindObjectsKindaCollidingSectorList(sector->m_lists[ENTITYLIST_BUILDINGS], position, radius,
					check2DOnly, numObjects, lastObject, objects);
				FindObjectsKindaCollidingSectorList(sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], position, radius,
					check2DOnly, numObjects, lastObject, objects);
			}
			if (checkVehicles) {
				FindObjectsKindaCollidingSectorList(sector->m_lists[ENTITYLIST_VEHICLES], position, radius, check2DOnly,
					numObjects, lastObject, objects);
				FindObjectsKindaCollidingSectorList(sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], position, radius,
					check2DOnly, numObjects, lastObject, objects);
				FindObjectsKindaCollidingSectorList(
					sector->m_lists[ENTITYLIST_2], position, radius, check2DOnly, numObjects, lastObject, objects);
			}
			if (checkPeds) {
				FindObjectsKindaCollidingSectorList(
					sector->m_lists[ENTITYLIST_PEDS], position, radius, check2DOnly, numObjects, lastObject, objects);
				FindObjectsKindaCollidingSectorList(sector->m_lists[ENTITYLIST_PEDS_OVERLAP], position, radius,
					check2DOnly, numObjects, lastObject, objects);
			}
			if (checkObjects) {
				FindObjectsKindaCollidingSectorList(sector->m_lists[ENTITYLIST_OBJECTS], position, radius, check2DOnly,
					numObjects, lastObject, objects);
				FindObjectsKindaCollidingSectorList(sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], position, radius,
					check2DOnly, numObjects, lastObject, objects);
			}
			if (checkDummies) {
				FindObjectsKindaCollidingSectorList(sector->m_lists[ENTITYLIST_DUMMIES], position, radius, check2DOnly,
					numObjects, lastObject, objects);
				FindObjectsKindaCollidingSectorList(sector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], position, radius,
					check2DOnly, numObjects, lastObject, objects);
			}
		}
}

void
CWorld::FindObjectsKindaCollidingSectorList(CPtrList &list, const CVector &position, float radius, bool check2DOnly,
	int16 *numObjects, int16 lastObject, CEntity **objects)
{
	CPtrNode *node = list.first;
	while (node) {
		CEntity *e = (CEntity *)node->item;
		node = node->next;
		if (e->m_scanCode != GetCurrentScanCode()) {
			e->m_scanCode = GetCurrentScanCode();
			CVector diff;
			diff = position - e->GetPosition();
			float dist;
			if (check2DOnly)
				dist = diff.Magnitude2D();
			else
				dist = diff.Magnitude();
			if (dist < radius + e->GetBoundRadius() && *numObjects < lastObject) {
				if (objects)
					objects[*numObjects] = e;
				(*numObjects)++;
			}
		}
	}
}

void
CWorld::FindObjectsIntersectingCube(const CVector &start, const CVector &end, int16 *numObjects, int16 lastObject,
	CEntity **objects, bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies)
{
	int32 minX = Max(GetSectorIndexX(start.x), 0);
	int32 minY = Max(GetSectorIndexY(start.y), 0);
	int32 maxX = Min(GetSectorIndexX(end.x), NUMSECTORS_X);
	int32 maxY = Min(GetSectorIndexY(end.y), NUMSECTORS_X);
	AdvanceCurrentScanCode();
	*numObjects = 0;
	for (int32 y = minY; y <= maxY; y++)
		for (int32 x = minX; x <= maxX; x++) {
			CSector *sector = GetSector(x, y);
			if (checkBuildings) {
				FindObjectsIntersectingCubeSectorList(
					sector->m_lists[ENTITYLIST_BUILDINGS], start, end, numObjects, lastObject, objects);
				FindObjectsIntersectingCubeSectorList(
					sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], start, end, numObjects, lastObject, objects);
			}
			if (checkVehicles) {
				FindObjectsIntersectingCubeSectorList(
					sector->m_lists[ENTITYLIST_VEHICLES], start, end, numObjects, lastObject, objects);
				FindObjectsIntersectingCubeSectorList(
					sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], start, end, numObjects, lastObject, objects);
			}
			if (checkPeds) {
				FindObjectsIntersectingCubeSectorList(
					sector->m_lists[ENTITYLIST_PEDS], start, end, numObjects, lastObject, objects);
				FindObjectsIntersectingCubeSectorList(
					sector->m_lists[ENTITYLIST_PEDS_OVERLAP], start, end, numObjects, lastObject, objects);
			}
			if (checkObjects) {
				FindObjectsIntersectingCubeSectorList(
					sector->m_lists[ENTITYLIST_OBJECTS], start, end, numObjects, lastObject, objects);
				FindObjectsIntersectingCubeSectorList(
					sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], start, end, numObjects, lastObject, objects);
			}
			if (checkDummies) {
				FindObjectsIntersectingCubeSectorList(
					sector->m_lists[ENTITYLIST_DUMMIES], start, end, numObjects, lastObject, objects);
				FindObjectsIntersectingCubeSectorList(
					sector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], start, end, numObjects, lastObject, objects);
			}
		}
}

void
CWorld::FindObjectsIntersectingCubeSectorList(
	CPtrList &list, const CVector &start, const CVector &end, int16 *numObjects, int16 lastObject, CEntity **objects)
{
	CPtrNode *node = list.first;
	while (node) {
		CEntity *e = (CEntity *)node->item;
		node = node->next;
		if (e->m_scanCode != GetCurrentScanCode()) {
			e->m_scanCode = GetCurrentScanCode();
			CVector unused; //! GUESS: unused, inferred from the size of the frame
			float radius = e->GetBoundRadius();
			const CVector &pos = e->GetPosition();
			if (pos.x + radius >= start.x && pos.x - radius <= end.x && pos.y + radius >= start.y &&
				pos.y - radius <= end.y && pos.z + radius >= start.z && pos.z - radius <= end.z &&
				*numObjects < lastObject) {
				if (objects)
					objects[*numObjects] = e;
				(*numObjects)++;
			}
		}
	}
}

void
CWorld::FindObjectsIntersectingAngledCollisionBox(const CBox &box, const CMatrix &matrix, const CVector &position,
	float startX, float startY, float endX, float endY, int16 *numObjects, int16 lastObject, CEntity **objects,
	bool checkBuildings, bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies)
{
	int32 minX = Max(GetSectorIndexX(startX), 0);
	int32 minY = Max(GetSectorIndexY(startY), 0);
	int32 maxX = Min(GetSectorIndexX(endX), NUMSECTORS_X);
	int32 maxY = Min(GetSectorIndexY(endY), NUMSECTORS_X);
	AdvanceCurrentScanCode();
	*numObjects = 0;
	for (int32 y = minY; y <= maxY; y++)
		for (int32 x = minX; x <= maxX; x++) {
			CSector *sector = GetSector(x, y);
			if (checkBuildings) {
				FindObjectsIntersectingAngledCollisionBoxSectorList(
					sector->m_lists[ENTITYLIST_BUILDINGS], box, matrix, position, numObjects, lastObject, objects);
				FindObjectsIntersectingAngledCollisionBoxSectorList(sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], box,
					matrix, position, numObjects, lastObject, objects);
			}
			if (checkVehicles) {
				FindObjectsIntersectingAngledCollisionBoxSectorList(
					sector->m_lists[ENTITYLIST_VEHICLES], box, matrix, position, numObjects, lastObject, objects);
				FindObjectsIntersectingAngledCollisionBoxSectorList(sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], box,
					matrix, position, numObjects, lastObject, objects);
			}
			if (checkPeds) {
				FindObjectsIntersectingAngledCollisionBoxSectorList(
					sector->m_lists[ENTITYLIST_PEDS], box, matrix, position, numObjects, lastObject, objects);
				FindObjectsIntersectingAngledCollisionBoxSectorList(
					sector->m_lists[ENTITYLIST_PEDS_OVERLAP], box, matrix, position, numObjects, lastObject, objects);
			}
			if (checkObjects) {
				FindObjectsIntersectingAngledCollisionBoxSectorList(
					sector->m_lists[ENTITYLIST_OBJECTS], box, matrix, position, numObjects, lastObject, objects);
				FindObjectsIntersectingAngledCollisionBoxSectorList(sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], box,
					matrix, position, numObjects, lastObject, objects);
			}
			if (checkDummies) {
				FindObjectsIntersectingAngledCollisionBoxSectorList(
					sector->m_lists[ENTITYLIST_DUMMIES], box, matrix, position, numObjects, lastObject, objects);
				FindObjectsIntersectingAngledCollisionBoxSectorList(sector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], box,
					matrix, position, numObjects, lastObject, objects);
			}
		}
}

void
CWorld::FindObjectsIntersectingAngledCollisionBoxSectorList(CPtrList &list, const CBox &box, const CMatrix &matrix,
	const CVector &position, int16 *numObjects, int16 lastObject, CEntity **objects)
{
	CPtrNode *node = list.first;
	while (node) {
		CEntity *e = (CEntity *)node->item;
		node = node->next;
		if (e->m_scanCode != GetCurrentScanCode()) {
			e->m_scanCode = GetCurrentScanCode();
			CColSphere sphere;
			sphere.center = Multiply3x3(e->GetPosition() - position, matrix);
			sphere.radius = e->GetBoundRadius();
			if (TestSphereBox(sphere, box) && *numObjects < lastObject) {
				if (objects)
					objects[*numObjects] = e;
				(*numObjects)++;
			}
		}
	}
}

void
CWorld::FindMissionEntitiesIntersectingCube(const CVector &start, const CVector &end, int16 *numObjects,
	int16 lastObject, CEntity **objects, bool checkVehicles, bool checkPeds, bool checkObjects)
{
	int32 minX = Max(GetSectorIndexX(start.x), 0);
	int32 minY = Max(GetSectorIndexY(start.y), 0);
	int32 maxX = Min(GetSectorIndexX(end.x), NUMSECTORS_X);
	int32 maxY = Min(GetSectorIndexY(end.y), NUMSECTORS_X);
	AdvanceCurrentScanCode();
	*numObjects = 0;
	for (int32 y = minY; y <= maxY; y++)
		for (int32 x = minX; x <= maxX; x++) {
			CSector *sector = GetSector(x, y);
			if (checkVehicles) {
				FindMissionEntitiesIntersectingCubeSectorList(sector->m_lists[ENTITYLIST_VEHICLES], start, end,
					numObjects, lastObject, objects, true, false, false);
				FindMissionEntitiesIntersectingCubeSectorList(sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], start, end,
					numObjects, lastObject, objects, true, false, false);
			}
			if (checkPeds) {
				FindMissionEntitiesIntersectingCubeSectorList(
					sector->m_lists[ENTITYLIST_PEDS], start, end, numObjects, lastObject, objects, false, true, false);
				FindMissionEntitiesIntersectingCubeSectorList(sector->m_lists[ENTITYLIST_PEDS_OVERLAP], start, end,
					numObjects, lastObject, objects, false, true, false);
			}
			if (checkObjects) {
				FindMissionEntitiesIntersectingCubeSectorList(sector->m_lists[ENTITYLIST_OBJECTS], start, end,
					numObjects, lastObject, objects, false, false, true);
				FindMissionEntitiesIntersectingCubeSectorList(sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], start, end,
					numObjects, lastObject, objects, false, false, true);
			}
		}
}

void
CWorld::FindMissionEntitiesIntersectingCubeSectorList(CPtrList &list, const CVector &start, const CVector &end,
	int16 *numObjects, int16 lastObject, CEntity **objects, bool isVehicleList, bool isPedList, bool isObjectList)
{
	CPtrNode *node = list.first;
	while (node) {
		CEntity *e = (CEntity *)node->item;
		node = node->next;
		if (e->m_scanCode != GetCurrentScanCode()) {
			e->m_scanCode = GetCurrentScanCode();
			CVector unused; //! GUESS: unused, inferred from the size of the frame
			bool isMissionEntity = false;
			if (isVehicleList) {
				if (((CVehicle *)e)->VehicleCreatedBy == MISSION_VEHICLE)
					isMissionEntity = true;
			} else if (isPedList) {
				if (((CPed *)e)->CharCreatedBy == MISSION_CHAR)
					isMissionEntity = true;
			} else {
				if (((CObject *)e)->ObjectCreatedBy == MISSION_OBJECT)
					isMissionEntity = true;
			}
			if (!isMissionEntity)
				continue;
			float radius = e->GetBoundRadius();
			const CVector &pos = e->GetPosition();
			if (pos.x + radius >= start.x && pos.x - radius <= end.x && pos.y + radius >= start.y &&
				pos.y - radius <= end.y && pos.z + radius >= start.z && pos.z - radius <= end.z &&
				*numObjects < lastObject) {
				if (objects)
					objects[*numObjects] = e;
				(*numObjects)++;
			}
		}
	}
}

float
CWorld::FindGroundZForCoord(float x, float y)
{
	CVector pos;
	pos.x = x;
	pos.y = y;
	pos.z = 1000.0f;
	CColPoint point;
	CEntity *ent;
	if (ProcessVerticalLine(pos, -1000.0f, point, ent, true, false, false, false, true, false, nil))
		return point.GetPoint().z;
	return 20.0f;
}

float
CWorld::FindGroundZFor3DCoord(float x, float y, float z, bool *found)
{
	CVector pos(x, y, z);
	CColPoint point;
	CEntity *ent;
	if (!ProcessVerticalLine(pos, -1000.0f, point, ent, true, false, false, false, false, false, nil)) {
		if (found)
			*found = false;
		return 0.0f;
	}
	if (found)
		*found = true;
	return point.GetPoint().z;
}

float
CWorld::FindRoofZFor3DCoord(float x, float y, float z, bool *found)
{
	CVector pos(x, y, z);
	CColPoint point;
	CEntity *ent;
	if (!ProcessVerticalLine(pos, 1000.0f, point, ent, true, false, false, false, true, false, nil)) {
		if (found == nil)
			debug("THERE IS NO MAP BELOW THE FOLLOWING COORS:%f %f %f. (FindGroundZFor3DCoord)\n", pos.x, pos.y, pos.z);
		if (found)
			*found = false;
		return 20.0f;
	}
	if (found)
		*found = true;
	return point.GetPoint().z;
}

void
CWorld::RemoveReferencesToDeletedObject(CEntity *deletedObject)
{
	CPedPool *pedPool = CPools::GetPedPool();
	int32 i = pedPool->GetSize();
	while (i--) {
		CPed *ped = pedPool->GetSlot(i);
		if (ped && ped != deletedObject) {
			ped->RemoveRefsToEntity(deletedObject);
			if (ped->m_pCurrentPhysSurface == deletedObject)
				ped->m_pCurrentPhysSurface = nil;
		}
	}
	CVehiclePool *vehiclePool = CPools::GetVehiclePool();
	i = vehiclePool->GetSize();
	while (i--) {
		CVehicle *vehicle = vehiclePool->GetSlot(i);
		if (vehicle && vehicle != deletedObject) {
			vehicle->RemoveRefsToEntity(deletedObject);
			vehicle->RemoveRefsToVehicle(deletedObject);
		}
	}
	CObjectPool *objectPool = CPools::GetObjectPool();
	i = objectPool->GetSize();
	while (i--) {
		CObject *object = objectPool->GetSlot(i);
		if (object && object != deletedObject)
			object->RemoveRefsToEntity(deletedObject);
	}
}

void
CWorld::SetPedsOnFire(float x, float y, float z, float radius, CEntity *reason)
{
	CPedPool *pool = CPools::GetPedPool();
	int32 i = pool->GetSize();
	while (i--) {
		CPed *ped = pool->GetSlot(i);
		if (ped && ped->m_nPedState != PED_DEAD && !ped->bInVehicle && ped->m_pFire == nil &&
			ped->bFireProof == false) {
			if (AbsRef(ped->GetPosition().z - z) < 5.0f)
				if (IsInRangeRef(ped->GetPosition().x, x, radius))
					if (IsInRangeRef(ped->GetPosition().y, y, radius))
						gFireManager.StartFire(ped, reason, 0.8f, true, true);
		}
	}
}

void
CWorld::SetPedsChoking(float x, float y, float z, float radius, CEntity *reason)
{
	CPedPool *pool = CPools::GetPedPool();
	int32 i = pool->GetSize();
	while (i--) {
		CPed *ped = pool->GetSlot(i);
		if (ped && ped->m_nPedState != PED_DEAD && !ped->bInVehicle && ped->m_pFire == nil &&
			ped->bFireProof == false) {
			if (Abs(ped->GetPosition().z - z) < 5.0f && IsInRange(ped->GetPosition().x, x, radius) &&
				IsInRange(ped->GetPosition().y, y, radius)) {
				if (!ped->IsPlayer())
					ped->SetFlee(CVector2D(x, y), 10000);
				ped->InflictDamage(reason, WEAPONTYPE_TEARGAS, 1.0f, PEDPIECE_TORSO, 0);
			}
		}
	}
}

void
CWorld::SetCarsOnFire(float x, float y, float z, float radius, CEntity *reason)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	while (i--) {
		CVehicle *vehicle = pool->GetSlot(i);
		if (vehicle && vehicle->GetStatus() != STATUS_WRECKED && vehicle->m_pCarFire == nil &&
			vehicle->bFireProof == false) {
			if (AbsRef(vehicle->GetPosition().z - z) < 5.0f)
				if (IsInRangeRef(vehicle->GetPosition().x, x, radius))
					if (IsInRangeRef(vehicle->GetPosition().y, y, radius))
						gFireManager.StartFire(vehicle, reason, 0.8f, true, true);
		}
	}
}

void
CWorld::CheckObjectsEffectedByFire(float x, float y, float z, float radius, CEntity *reason)
{
	CObjectPool *pool = CPools::GetObjectPool();
	int32 i = pool->GetSize();
	while (i--) {
		CObject *object = pool->GetSlot(i);
		if (object) {
			if (Abs(object->GetPosition().z - z) < 5.0f && IsInRange(object->GetPosition().x, x, radius) &&
				IsInRange(object->GetPosition().y, y, radius))
				object->m_nLastWeaponToDamage = WEAPONTYPE_FLAMETHROWER;
		}
	}
}

void
CWorld::RemoveFallenPeds()
{
	CPedPool *pool = CPools::GetPedPool();
	int32 i = pool->GetSize();
	while (i--) {
		CPed *ped = pool->GetSlot(i);
		if (ped && ped->GetPosition().z < MAP_Z_LOW_LIMIT) {
			if (ped->CharCreatedBy == RANDOM_CHAR && !ped->IsPlayer())
				CPopulation::RemovePed(ped);
			else {
				int32 node = gpThePaths->FindNodeClosestToCoors(
					ped->GetPosition(), PATH_PED, 999999.9f, false, false, false, false);
				CVector pos;
				gpThePaths->m_pathNodes[node].GetPosition(pos);
				ped->Teleport(pos + CVector(0.0f, 0.0f, 2.0f));
				ped->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			}
		}
	}
}

void
CWorld::RemoveFallenCars()
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	while (i--) {
		CVehicle *vehicle = pool->GetSlot(i);
		if (vehicle && vehicle->GetPosition().z < MAP_Z_LOW_LIMIT) {
			if ((vehicle->VehicleCreatedBy == MISSION_VEHICLE && vehicle->bRenderScorched == false) ||
				vehicle == FindPlayerVehicle() || (vehicle->pDriver && vehicle->pDriver->IsPlayer())) {
				int32 node = gpThePaths->FindNodeClosestToCoors(
					vehicle->GetPosition(), PATH_CAR, 999999.9f, false, false, false, false);
				CVector pos;
				gpThePaths->m_pathNodes[node].GetPosition(pos);
				vehicle->Teleport(pos + CVector(0.0f, 0.0f, 3.0f));
				vehicle->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			} else if (vehicle->VehicleCreatedBy == RANDOM_VEHICLE || vehicle->VehicleCreatedBy == PARKED_VEHICLE) {
				Remove(vehicle);
				delete vehicle;
			}
		}
	}
}

void
CWorld::UseDetonator(CEntity *entity)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	while (i--) {
		CAutomobile *car = (CAutomobile *)pool->GetSlot(i);
		if (car && car->IsCar() && car->m_bombType == CARBOMB_REMOTE && car->m_pBombRigger == entity &&
			(car->m_nBombTimer == 0 || car->m_nBombTimer > 500)) {
			car->m_nBombTimer = 500;
			car->m_pBlowUpEntity = car->m_pBombRigger;
			if (car->m_pBlowUpEntity)
				car->m_pBlowUpEntity->RegisterReference(&car->m_pBlowUpEntity);
		}
	}
	CProjectileInfo::RemoveDetonatorProjectiles(-1);
}

CEntity *
CWorld::TestSphereAgainstWorld(CVector centre, float radius, CEntity *entityToIgnore, bool checkBuildings,
	bool checkVehicles, bool checkPeds, bool checkObjects, bool checkDummies, bool ignoreSomeObjects, bool unk,
	bool ignoreFallenLights)
{
	CEntity *foundE = nil;
	int32 minX = Max(GetSectorIndexX(centre.x - radius), 0);
	int32 minY = Max(GetSectorIndexY(centre.y - radius), 0);
	int32 maxX = Min(GetSectorIndexX(centre.x + radius), NUMSECTORS_X);
	int32 maxY = Min(GetSectorIndexY(centre.y + radius), NUMSECTORS_X);

	AdvanceCurrentScanCode();

	for (int32 y = minY; y <= maxY; y++) {
		for (int32 x = minX; x <= maxX; x++) {
			CSector *sector = GetSector(x, y);
			if (checkBuildings) {
				foundE = TestSphereAgainstSectorList(
					sector->m_lists[ENTITYLIST_BUILDINGS], centre, radius, entityToIgnore, false, false);
				if (foundE)
					return foundE;
				foundE = TestSphereAgainstSectorList(
					sector->m_lists[ENTITYLIST_BUILDINGS_OVERLAP], centre, radius, entityToIgnore, false, false);
				if (foundE)
					return foundE;
			}
			if (checkVehicles) {
				foundE = TestSphereAgainstSectorList(
					sector->m_lists[ENTITYLIST_VEHICLES], centre, radius, entityToIgnore, false, false);
				if (foundE)
					return foundE;
				foundE = TestSphereAgainstSectorList(
					sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], centre, radius, entityToIgnore, false, false);
				if (foundE)
					return foundE;
			}
			if (checkPeds) {
				foundE = TestSphereAgainstSectorList(
					sector->m_lists[ENTITYLIST_PEDS], centre, radius, entityToIgnore, false, false);
				if (foundE)
					return foundE;
				foundE = TestSphereAgainstSectorList(
					sector->m_lists[ENTITYLIST_PEDS_OVERLAP], centre, radius, entityToIgnore, false, false);
				if (foundE)
					return foundE;
			}
			if (checkObjects) {
				foundE = TestSphereAgainstSectorList(sector->m_lists[ENTITYLIST_OBJECTS], centre, radius,
					entityToIgnore, ignoreSomeObjects, ignoreFallenLights);
				if (foundE)
					return foundE;
				foundE = TestSphereAgainstSectorList(sector->m_lists[ENTITYLIST_OBJECTS_OVERLAP], centre, radius,
					entityToIgnore, ignoreSomeObjects, ignoreFallenLights);
				if (foundE)
					return foundE;
			}
			if (checkDummies) {
				foundE = TestSphereAgainstSectorList(
					sector->m_lists[ENTITYLIST_DUMMIES], centre, radius, entityToIgnore, false, false);
				if (foundE)
					return foundE;
				foundE = TestSphereAgainstSectorList(
					sector->m_lists[ENTITYLIST_DUMMIES_OVERLAP], centre, radius, entityToIgnore, false, false);
				if (foundE)
					return foundE;
			}
			if (unk) {
				foundE = TestSphereAgainstSectorList(
					sector->m_lists[ENTITYLIST_2], centre, radius, entityToIgnore, false, false);
				if (foundE)
					return foundE;
			}
		}
	}
	return foundE;
}

CEntity *
CWorld::TestSphereAgainstSectorList(CPtrList &list, CVector spherePos, float radius, CEntity *entityToIgnore,
	bool ignoreSomeObjects, bool ignoreFallenLights)
{
	CVector diff;
	CMatrix sphereMat;
	CColSphere sphere;
	static CColModel OurColModel;

	OurColModel.boundingSphere.center = CVector(0.0f, 0.0f, 0.0f);
	OurColModel.boundingSphere.radius = radius;
	OurColModel.boundingBox.min.x = -radius;
	OurColModel.boundingBox.min.y = -radius;
	OurColModel.boundingBox.min.z = -radius;
	OurColModel.boundingBox.max.x = radius;
	OurColModel.boundingBox.max.y = radius;
	OurColModel.boundingBox.max.z = radius;
	OurColModel.numSpheres = 1;
	OurColModel.spheres = &sphere;
	OurColModel.numLines = 0;
	OurColModel.numBoxes = 0;
	OurColModel.numTriangles = 0;
	sphere.center = CVector(0.0f, 0.0f, 0.0f);
	sphere.radius = radius;

	sphereMat.SetTranslate(spherePos.x, spherePos.y, spherePos.z);

	CPtrNode *node = list.first;
	while (node) {
		CEntity *e = (CEntity *)node->item;
		node = node->next;
		if (e &&
			(!(e->IsObject() && ((CObject *)e)->bIsStreetLight == true && ignoreFallenLights) ||
				e->GetUp().z >= 0.66f)) {
			if (e->m_scanCode != GetCurrentScanCode()) {
				e->m_scanCode = GetCurrentScanCode();
				if (e != entityToIgnore && e->bUsesCollision && !(ignoreSomeObjects && CameraToIgnoreThisObject(e))) {
					diff = spherePos - e->GetBoundCentre();
					float distance = diff.Magnitude();

					if (radius + e->GetBoundRadius() > distance) {
						CColModel *eCol = e->GetColModel();
						int32 collidedSpheres = CCollision::ProcessColModels(
							sphereMat, OurColModel, e->GetMatrix(), *eCol, gaTempSphereColPoints, nil, nil);
						if (collidedSpheres == 0 && e->IsVehicle() && ((CVehicle *)e)->m_vehType == VEHICLE_TYPE_CAR &&
							e->GetModelIndex() != MI_DODO && radius + eCol->boundingBox.max.x > distance)
							collidedSpheres = 1;
						if (collidedSpheres != 0)
							return e;
					}
				}
			}
		}
	}
	return nil;
}

void
CWorld::RemoveEntityInsteadOfProcessingIt(CEntity *ent)
{
	if (ent->bImBeingRendered == true)
		return;
	if (ent->GetType() == ENTITY_TYPE_PED) {
		if (FindPlayerPed() == ent)
			Remove(ent);
		else
			CPopulation::RemovePed((CPed *)ent);
	} else {
		Remove(ent);
		delete ent;
	}
}

void
CWorld::ClearExcitingStuffFromArea(const CVector &pos, float radius, uint8 removeProjectilesAndTidyUpShadows)
{
	CPedPool *pedPool = CPools::GetPedPool();
	CVehiclePool *vehiclePool = CPools::GetVehiclePool();
	CVector entityPos;
	float distSqr;
	int32 i;
	int32 size = pedPool->GetSize();
	for (i = 0; i < size; i++) {
		CPed *ped = pedPool->GetSlot(i);
		if (ped && !ped->IsPlayer() && ped->CanBeDeleted()) {
			entityPos = ped->GetPosition();
			distSqr = SQR(entityPos.x - pos.x) + SQR(entityPos.y - pos.y);
			if (distSqr < SQR(radius))
				CPopulation::RemovePed(ped);
		}
	}
	size = vehiclePool->GetSize();
	for (i = 0; i < size; i++) {
		CVehicle *vehicle = vehiclePool->GetSlot(i);
		if (vehicle) {
			entityPos = vehicle->GetPosition();
			distSqr = SQR(entityPos.x - pos.x) + SQR(entityPos.y - pos.y);
			if (distSqr < SQR(radius) && (vehicle->bIsLocked == false || vehicle->GetModelIndex() == MI_POLICE) &&
				vehicle->CanBeDeleted()) {
				if (vehicle->pDriver) {
					CPopulation::RemovePed(vehicle->pDriver);
					vehicle->pDriver = nil;
				}
				for (int32 j = 0; j < vehicle->m_nNumMaxPassengers; j++) {
					if (vehicle->pPassengers[j]) {
						CPopulation::RemovePed(vehicle->pPassengers[j]);
						vehicle->pPassengers[j] = nil;
						vehicle->m_nNumPassengers--;
					}
				}
				CCarCtrl::RemoveFromInterestingVehicleList(vehicle);
				Remove(vehicle);
				delete vehicle;
			}
		}
	}
	CObject::DeleteAllTempObjectsInArea(pos, radius);
	gFireManager.ExtinguishPoint(pos, radius);
	ExtinguishAllCarFiresInArea(pos, radius);
	CExplosion::RemoveAllExplosionsInArea(pos, radius);
	if (removeProjectilesAndTidyUpShadows) {
		CProjectileInfo::RemoveAllProjectiles();
		CShadows::TidyUpShadows();
	}
	CPickups::RemoveUnnecessaryPickups(pos, radius);
}

void
CWorld::ClearCarsFromArea(float x1, float y1, float z1, float x2, float y2, float z2)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 size = pool->GetSize();
	for (int32 i = 0; i < size; i++) {
		CVehicle *vehicle = pool->GetSlot(i);
		if (vehicle) {
			CVector pos = vehicle->GetPosition();
			if (pos.x >= x1 && pos.x <= x2 && pos.y >= y1 && pos.y <= y2 && pos.z >= z1 && pos.z <= z2 &&
				vehicle->bIsLocked == false && vehicle->CanBeDeleted()) {
				if (vehicle->pDriver) {
					CPopulation::RemovePed(vehicle->pDriver);
					vehicle->pDriver = nil;
				}
				for (int32 j = 0; j < vehicle->m_nNumMaxPassengers; j++) {
					if (vehicle->pPassengers[j]) {
						CPopulation::RemovePed(vehicle->pPassengers[j]);
						vehicle->pPassengers[j] = nil;
						vehicle->m_nNumPassengers--;
					}
				}
				CCarCtrl::RemoveFromInterestingVehicleList(vehicle);
				Remove(vehicle);
				delete vehicle;
			}
		}
	}
}

void
CWorld::ClearPedsFromArea(float x1, float y1, float z1, float x2, float y2, float z2)
{
	CPedPool *pool = CPools::GetPedPool();
	int32 size = pool->GetSize();
	for (int32 i = 0; i < size; i++) {
		CPed *ped = pool->GetSlot(i);
		if (ped && !ped->IsPlayer() && ped->CanBeDeleted()) {
			CVector pos = ped->GetPosition();
			if (pos.x >= x1 && pos.x <= x2 && pos.y >= y1 && pos.y <= y2 && pos.z >= z1 && pos.z <= z2)
				CPopulation::RemovePed(ped);
		}
	}
}

void
CWorld::SetAllCarsCanBeDamaged(bool toggle)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 size = pool->GetSize();
	for (int32 i = 0; i < size; i++) {
		CVehicle *vehicle = pool->GetSlot(i);
		if (vehicle)
			vehicle->bCanBeDamaged = toggle;
	}
}

void
CWorld::ExtinguishAllCarFiresInArea(CVector point, float range)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 size = pool->GetSize();
	for (int32 i = 0; i < size; i++) {
		CVehicle *vehicle = pool->GetSlot(i);
		if (vehicle && DistanceSqr(point, vehicle->GetPosition()) < SQR(range))
			vehicle->ExtinguishCarFire();
	}
}

void
CWorld::CallOffChaseForArea(float x1, float y1, float x2, float y2)
{
	float startX = x1 - 20.0f;
	float endX = x2 + 20.0f;
	float startY = y1 - 20.0f;
	float endY = y2 + 20.0f;
	int32 minX = Max(GetSectorIndexX(startX), 0);
	int32 minY = Max(GetSectorIndexY(startY), 0);
	int32 maxX = Min(GetSectorIndexX(endX), NUMSECTORS_X);
	int32 maxY = Min(GetSectorIndexY(endY), NUMSECTORS_X);
	AdvanceCurrentScanCode();
	for (int32 y = minY; y <= maxY; y++)
		for (int32 x = minX; x <= maxX; x++) {
			CSector *sector = GetSector(x, y);
			CallOffChaseForAreaSectorListVehicles(
				sector->m_lists[ENTITYLIST_VEHICLES], x1, y1, x2, y2, startX, startY, endX, endY);
			CallOffChaseForAreaSectorListVehicles(
				sector->m_lists[ENTITYLIST_VEHICLES_OVERLAP], x1, y1, x2, y2, startX, startY, endX, endY);
			CallOffChaseForAreaSectorListPeds(
				sector->m_lists[ENTITYLIST_PEDS], x1, y1, x2, y2, startX, startY, endX, endY);
			CallOffChaseForAreaSectorListPeds(
				sector->m_lists[ENTITYLIST_PEDS_OVERLAP], x1, y1, x2, y2, startX, startY, endX, endY);
		}
}

void
CWorld::CallOffChaseForAreaSectorListVehicles(
	CPtrList &list, float x1, float y1, float x2, float y2, float startX, float startY, float endX, float endY)
{
	CPtrNode *node = list.first;
	while (node) {
		CVehicle *vehicle = (CVehicle *)node->item;
		node = node->next;
		if (vehicle->m_scanCode != GetCurrentScanCode()) {
			vehicle->m_scanCode = GetCurrentScanCode();
			if (vehicle != FindPlayerVehicle() && vehicle->GetPosition().x > startX &&
				vehicle->GetPosition().x < endX && vehicle->GetPosition().y > startY &&
				vehicle->GetPosition().y < endY && vehicle->bIsLawEnforcer == true &&
				(vehicle->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_FARAWAY ||
					vehicle->AutoPilot.m_nCarMission == MISSION_RAMPLAYER_CLOSE ||
					vehicle->AutoPilot.m_nCarMission == MISSION_BLOCKPLAYER_FARAWAY ||
					vehicle->AutoPilot.m_nCarMission == MISSION_BLOCKPLAYER_CLOSE)) {
				vehicle->AutoPilot.m_nTempAction = TEMPACT_WAIT;
				vehicle->AutoPilot.m_nTimeTempAction = CTimer::GetTimeInMilliseconds() + 2000;
				CColModel *colModel = vehicle->GetColModel();
				bool inside = false;
				for (int32 i = 0; i < colModel->numSpheres; i++) {
					CVector pos;
					pos = vehicle->GetMatrix() * CVector(GetSphere(colModel, i).center);
					float radius = GetSphere(colModel, i).radius;
					if (pos.x + radius > x1 && pos.x - radius < x2 && pos.y + radius > y1 && pos.y - radius < y2)
						inside = true;
				}
				if (inside) {
					if (vehicle->GetPosition().x > (x1 + x2) * 0.5f)
						vehicle->m_vecMoveSpeed.x = MaxF(vehicle->m_vecMoveSpeed.x, 0.0f);
					else
						vehicle->m_vecMoveSpeed.x = MinF(vehicle->m_vecMoveSpeed.x, 0.0f);
					if (vehicle->GetPosition().y > (y1 + y2) * 0.5f)
						vehicle->m_vecMoveSpeed.y = MaxF(vehicle->m_vecMoveSpeed.y, 0.0f);
					else
						vehicle->m_vecMoveSpeed.y = MinF(vehicle->m_vecMoveSpeed.y, 0.0f);
				}
			}
		}
	}
}

void
CWorld::CallOffChaseForAreaSectorListPeds(
	CPtrList &list, float x1, float y1, float x2, float y2, float startX, float startY, float endX, float endY)
{
	CPtrNode *node = list.first;
	while (node) {
		CPed *ped = (CPed *)node->item;
		node = node->next;
		if (ped->m_scanCode != GetCurrentScanCode()) {
			ped->m_scanCode = GetCurrentScanCode();
			if (ped != FindPlayerPed() && ped->m_leader != FindPlayerPed() && ped->GetPosition().x > x1 &&
				ped->GetPosition().x < x2 && ped->GetPosition().y > y1 && ped->GetPosition().y < y2 &&
				(ped->m_pedInObjective == FindPlayerPed() ||
					(ped->m_carInObjective && ped->m_carInObjective == FindPlayerVehicle())) &&
				ped->m_nPedState != PED_DEAD && ped->m_nPedState != PED_DIE &&
				(ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER ||
					ped->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS)) {
				if (ped->IsPedInControl()) {
					if (ped->m_nPedType == PEDTYPE_COP)
						((CCopPed *)ped)->ClearPursuit();
					else
						ped->SetIdle();
					ped->SetObjective(OBJECTIVE_NONE);
				} else {
					ped->m_prevObjective = OBJECTIVE_NONE;
					ped->SetLastPedState(PED_IDLE);
				}
			}
		}
	}
}

bool
CWorld::IsWanderPathClear(const CVector &point1, const CVector &point2, float distance, int32 maxSteps)
{
	if (Abs(point1.z - point2.z) > distance)
		return false;
	float z = Min(point1.z, point2.z);
	if (!GetIsLineOfSightClear(CVector(point1.x, point1.y, z), CVector(point2.x, point2.y, z), true, false, false,
			false, false, false, false, false))
		return false;
	CVector vecBetween = point2 - point1;
	int32 nSteps = floorf(vecBetween.Magnitude());
	if (nSteps > maxSteps)
		nSteps = maxSteps;
	if (nSteps == 0)
		return true;
	vecBetween.Normalise();
	for (int32 step = 1; step < nSteps; step++) {
		CVector posThisStep = point1 + vecBetween * step;
		float level;
		if (CWaterLevel::GetWaterLevel(posThisStep.x, posThisStep.y, posThisStep.z, &level, false)) {
			CColPoint colpoint;
			CEntity *entity = nil;
			CVector waterPos(posThisStep.x, posThisStep.y, level);
			if (!ProcessVerticalLine(waterPos, Max(point1.z, point2.z), colpoint, entity, true, false, false, false,
					false, false, nil, false))
				return false;
		}
	}

	CColPoint colpoint;
	CEntity *entity = nil;
	if (!ProcessVerticalLine(
			point1, point1.z - 5.0f, colpoint, entity, true, false, false, false, false, false, nil, false))
		return false;

	float heightNextStep = colpoint.GetPoint().z + 0.5f;
	for (int32 step = 1; step < nSteps; step++) {
		CVector posThisStep = point1 + vecBetween * step;
		posThisStep.z = heightNextStep;
		if (!ProcessVerticalLine(posThisStep, heightNextStep - 2.0f, colpoint, entity, true, false, false, false, false,
				false, nil, false))
			return false;
		if (Abs(colpoint.GetPoint().z - heightNextStep) > 1.0f)
			return false;
		heightNextStep = colpoint.GetPoint().z + 0.5f;
	}
	return true;
}

void
CWorld::StopAllLawEnforcersInTheirTracks()
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	while (i--) {
		CVehicle *vehicle = pool->GetSlot(i);
		if (vehicle && vehicle->bIsLawEnforcer == true)
			vehicle->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	}
}

bool
CWorld::CameraToIgnoreThisObject(CEntity *ent)
{
	if (CGarages::IsModelIndexADoor(ent->GetModelIndex()))
		return false;
	return ((CObject *)ent)->m_bCameraToAvoidThisObject != 1;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
uint8 CWorld::PlayerInFocus; // 0x3D9BC8
uint8 CWorld::bForceProcessControl; // 0x3D9C8D
CEntity *CWorld::pIgnoreEntity; // 0x3D9CA4
uint8 CWorld::bDoingCarCollisions; // 0x3D9CEE
uint8 CWorld::bNoMoreCollisionTorque; // 0x3D9CEF
uint8 CWorld::bIncludeDeadPeds; // 0x3D9CF0
uint8 CWorld::bIncludeCarTyres; // 0x3D9CF1
uint8 CWorld::bIncludeBikers; // 0x3D9CF2
uint8 CWorld::bProcessCutsceneOnly; // 0x3D9CF3
uint8 CWorld::bSecondShift; // 0x3D9CF4
CPlayerInfo CWorld::Players[1]; // 0x408E40
CPtrList CWorld::ms_listMovingEntityPtrs; // 0x3D9720
CColPoint CWorld::m_aTempColPts[32]; // 0x408FD0
CColPoint gaTempSphereColPoints[32]; // 0x4097D0
CVehicle *gapSirenVehicles[20]; // 0x409FD0
