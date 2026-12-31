// NavArrow.cpp
#include "navarrow.h"
#include "3dmarkers.h"
#include "camera.h"
#include "world.h"
#include "playerinfo.h"

bool cNavArrow::mDraw = false;
static CVector gNavArrowTarget; // 0x406E80, name ours

void
cNavArrow::Initialise()
{
}

void
cNavArrow::SetTarget(float x, float y, float z)
{
	mDraw = true;
	if (z <= -100.0f)
		z = CWorld::FindGroundZForCoord(x, y);
	gNavArrowTarget.x = x;
	gNavArrowTarget.y = y;
	gNavArrowTarget.z = z;
}

void
cNavArrow::ClearTarget()
{
	mDraw = false;
}

void
cNavArrow::AddToScene()
{
	if (!mDraw)
		return;
	FindPlayerPed();
	CVector pos = TheCamera.GetPosition();
	pos += TheCamera.GetForward() * 3.0f;
	pos.z += 0.8f;
	C3dMarkers::PlaceMarker(
		-1, MARKERTYPE_ARROW2, pos, 0.8f, 0, 139, 64, 200, 1, 1.0f, 1, &gNavArrowTarget, 0.0f, 0, 0);
}
