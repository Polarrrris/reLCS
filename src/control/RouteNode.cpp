// RouteNode.cpp: points of the routes that scripts give to peds
#include "routenode.h"

#define NUM_ROUTE_POINTS 200
struct CRoutePoint { int16 m_route; CVector m_pos; CRoutePoint() {} };	// size 0x20, name ours
static CRoutePoint gaRoutes[NUM_ROUTE_POINTS];	// 0x62EB10

void
CRouteNode::Initialise()
{
	for(uint16 i = 0; i < NUM_ROUTE_POINTS; i++){
		gaRoutes[i].m_route = -1;
		gaRoutes[i].m_pos = CVector(0.0f, 0.0f, 0.0f);
	}
}

void
CRouteNode::RemoveRoute(int16 route)
{
	uint16 first, last, i;
	for(first = 0; first < NUM_ROUTE_POINTS; first++)
		if(gaRoutes[first].m_route == route)
			break;
	if(first == NUM_ROUTE_POINTS)
		return;
	for(last = first; last < NUM_ROUTE_POINTS; last++)
		if(gaRoutes[first].m_route != route)	// a mistake of the original: always the first point, so everything behind it goes
			break;
	uint16 num = last - first;
	i = last;
	for(; first < i; first++, last++)
		PC_ONLY(if(last < NUM_ROUTE_POINTS)) gaRoutes[first] = gaRoutes[last];
	for(first = NUM_ROUTE_POINTS - num; first < NUM_ROUTE_POINTS; first++)
		gaRoutes[first].m_route = -1;
}

void
CRouteNode::AddRoutePoint(int16 route, CVector pos)
{
	uint16 i;
	for(i = 0; i < NUM_ROUTE_POINTS; i++)
		if(gaRoutes[i].m_route == -1)
			break;
	gaRoutes[i].m_route = route;
	gaRoutes[i].m_pos = pos;
}

int16
CRouteNode::GetRouteStart(int16 route)
{
	for(uint16 i = 0; i < NUM_ROUTE_POINTS; i++)
		if(gaRoutes[i].m_route == route)
			return i;
	return -1;
}

CVector
CRouteNode::GetPointPosition(int16 point)
{
	return gaRoutes[point].m_pos;
}

int16
CRouteNode::GetRouteThisPointIsOn(int16 point)
{
	return gaRoutes[point].m_route;
}
