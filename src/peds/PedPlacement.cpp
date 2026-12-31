// CPedPlacement. Functions in the order of the original
#include "ped.h"
#include "animation.h"
#include "modelinfo.h"
#include "world.h"
#include "vehicle.h"
#include "object.h"
#include "general.h"
#include "timer.h"
#include "pools.h"
#include "streaming.h"
#include "camera.h"
#include "dmaudio.h"
#include "surface.h"
#include "weather.h"
#include "stats.h"
#include "pad.h"
#include "pathfind.h"
#include "population.h"
#include "fire.h"
#include "pickups.h"
#include "phones.h"
#include "accident.h"
#include "explosion.h"
#include "particle.h"
#include "script.h"
#include "carctrl.h"
#include "radar.h"
#include "waterlevel.h"
#include "pointlights.h"
#include "shotinfo.h"
#include "bulletinfo.h"
#include "projectileinfo.h"
#include "darkel.h"
#include "pedplacement.h"
#include "particleobject.h"
#include "glass.h"
#include "carai.h"
#include "collision.h"
#include "pedmisc.h"

bool
CPedPlacement::IsPositionClearForPed(const CVector &pos, float radius, int32 maxNum, CEntity **entities) // 0x346650
{
	int16 count;
	if (radius == -1.0f)
		radius = 0.75f;
	if (maxNum == -1)
		maxNum = 2;
	CWorld::FindObjectsKindaColliding(pos, radius, true, &count, maxNum, entities, false, true, true, false, false);
	return count == 0;
}

CEntity *
CPedPlacement::IsPositionClearOfCars(CVector *pos) // 0x3466C0; returns what is in the way
{
	return CWorld::TestSphereAgainstWorld(*pos, 0.25f, nil, false, true, false, false, false, false);
}

bool
CPedPlacement::FindZCoorForPed(CVector *pos, bool checkObjects)
{
	float foundColZ = -100.0f;
	float foundColZ2 = -100.0f;
	CColPoint foundCol;
	CVector vec, unused; //! GUESS: the second one is unused, inferred from the size of the frame
	vec = *pos + CVector(0.0f, 0.0f, 1.0f);
	CEntity *foundEnt;
	if (CWorld::ProcessVerticalLine(
			vec, pos->z - 100.0f, foundCol, foundEnt, true, false, false, checkObjects, true, false, NULL))
		foundColZ = foundCol.GetPoint().z;
	// a second time a little to the side
	vec.x += 0.1f;
	vec.y += 0.1f;
	if (CWorld::ProcessVerticalLine(
			vec, pos->z - 100.0f, foundCol, foundEnt, true, false, false, checkObjects, true, false, NULL))
		foundColZ2 = foundCol.GetPoint().z;
	if (Max(foundColZ, foundColZ2) > -99.0f) {
		pos->z = Max(foundColZ, foundColZ2) + FEET_OFFSET;
		return true;
	}
	return false;
}
