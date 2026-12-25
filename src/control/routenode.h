// CRouteNode: the points of the routes that scripts give to peds
#pragma once
#include "vector.h"
class CRouteNode { public:
	static void Initialise();
	static void RemoveRoute(int16 route);
	static void AddRoutePoint(int16 route, CVector pos);
	static int16 GetRouteStart(int16 route);
	static CVector GetPointPosition(int16 point);
	static int16 GetRouteThisPointIsOn(int16 point);
};
