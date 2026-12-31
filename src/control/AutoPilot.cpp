// AutoPilot.cpp
#include "autopilot.h"
#include "curves.h"
#include "pathfind.h"
#include "timer.h"

#define LANE_WIDTH 5.0f
#define PATH_LINK(i) gpThePaths->m_carPathLinks[i]

void
CAutoPilot::ModifySpeed(float speed)
{
	speed = Max(speed, 0.01f);
	float positionBetweenNodes =
		(float)(CTimer::GetTimeInMilliseconds() - m_nTimeEnteredCurve) / m_nTimeToSpendOnCurrentCurve;
	m_fMaxTrafficSpeed = speed;
	float currentDir = m_nCurrentDirection * 0.01f;
	float nextDir = m_nNextDirection * 0.01f;
	float currentPathLinkForwardX = PATH_LINK(m_nCurrentPathNodeInfo).dirX * currentDir;
	float currentPathLinkForwardY = PATH_LINK(m_nCurrentPathNodeInfo).dirY * currentDir;
	float nextPathLinkForwardX = PATH_LINK(m_nNextPathNodeInfo).dirX * nextDir;
	float nextPathLinkForwardY = PATH_LINK(m_nNextPathNodeInfo).dirY * nextDir;
	CVector positionOnCurrentLinkIncludingLane(
		PATH_LINK(m_nCurrentPathNodeInfo).GetX() + currentPathLinkForwardY * ((m_nCurrentLane + 0.5f) * LANE_WIDTH),
		PATH_LINK(m_nCurrentPathNodeInfo).GetY() - currentPathLinkForwardX * ((m_nCurrentLane + 0.5f) * LANE_WIDTH),
		0.0f);
	CVector positionOnNextLinkIncludingLane(
		PATH_LINK(m_nNextPathNodeInfo).GetX() + nextPathLinkForwardY * ((m_nNextLane + 0.5f) * LANE_WIDTH),
		PATH_LINK(m_nNextPathNodeInfo).GetY() - nextPathLinkForwardX * ((m_nNextLane + 0.5f) * LANE_WIDTH), 0.0f);
	float speedScale =
		CCurves::CalcSpeedScaleFactor(&positionOnCurrentLinkIncludingLane, &positionOnNextLinkIncludingLane,
			PATH_LINK(m_nCurrentPathNodeInfo).dirX * currentDir, PATH_LINK(m_nCurrentPathNodeInfo).dirY * currentDir,
			PATH_LINK(m_nNextPathNodeInfo).dirX * nextDir, PATH_LINK(m_nNextPathNodeInfo).dirY * nextDir);
	m_nTimeToSpendOnCurrentCurve = (1000.0f / m_fMaxTrafficSpeed) * speedScale;
	m_nTimeEnteredCurve = CTimer::GetTimeInMilliseconds() - positionBetweenNodes * m_nTimeToSpendOnCurrentCurve;
}

void
CAutoPilot::RemoveOnePathNode()
{
	--m_nPathFindNodesCount;
	for (int16 i = 0; i < m_nPathFindNodesCount; i++)
		m_aPathFindNodesInfo[i] = m_aPathFindNodesInfo[i + 1];
}
