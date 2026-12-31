// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "ped.h"
enum { PATH_CAR, PATH_PED };
struct CCarPathLink { // size 0xC ok
	int16 x, y;  // 0x0, eighths of a metre ok
	int16 pathNodeIndex; // 0x4 ok
	int8 dirX, dirY; // 0x6, hundredths ok
	uint8 numLeftLanes : 3, numRightLanes : 3, trafficLightDirection : 1, : 1;
	uint8 trafficLightType : 2, bBridgeLights : 1; // 0x8 ok except the direction
	uint8 width;  // 0xA
	float GetX() { return x / 8.0f; }
	float GetY() { return y / 8.0f; }
	float GetDirX() { return dirX / 100.0f; }
	float GetDirY() { return dirY / 100.0f; }
	float GetLaneOffset() { return width / (2 * 8.0f * 5.0f); } // 5.0f: LANE_WIDTH
	float OneWayLaneOffset();
	bool HasNoLeftLanes()
	{
		if (numLeftLanes == 0)
			return true;
		return false;
	} // names ours; spelled with two returns (movn)
	bool HasNoRightLanes()
	{
		if (numRightLanes == 0)
			return true;
		return false;
	}
};
class CPathFind {
public:
	enum { NUM_SEARCHNODES = 512, NUM_SECTORS = 100 };
	struct CSectorNodes { // name ours; the nodes that lie in a square of 40 m
		uint16 *nodes[2]; // 0x0, by PATH_CAR / PATH_PED
		uint16 numNodes[2]; // 0x8
	};
	CPathNode *m_pathNodes; // 0x0 ok
	CCarPathLink *m_carPathLinks; // 0x4 ok
	uint16 *m_connections; // 0x8 ok, 14 bits node number, 0x4000 traffic light, 0x8000 crosses a road
	uint8 *m_distances; // 0xC ok
	int16 *m_carPathConnections; // 0x10 ok
	int32 m_numPathNodes; // 0x14 ok
	int32 m_numCarPathNodes; // 0x18 ok
	int32 m_numPedPathNodes; // 0x1C ok
	int32 unk_20;
	int32 unk_24;
	int32 m_numCarPathLinks; // 0x28 ok
	uint8 unk_2C[4];
	uint8 m_numGroups[2]; // 0x30, by position
	CPathNode m_searchNodes[NUM_SEARCHNODES]; // 0x32 ok
	uint8 unk_2832[0x2E80 - 0x2832];
	CSectorNodes m_sectorNodes[NUM_SECTORS][NUM_SECTORS]; // 0x2E80 ok, [x][y]
	int32 ConnectedNode(int32 id) { return m_connections[id] & 0x3FFF; }
	bool ConnectionCrossesRoad(int32 id)
	{
		if (m_connections[id] >> 15 & 1)
			return true;
		return false;
	}
	bool ConnectionHasTrafficLight(int32 id)
	{
		if (m_connections[id] >> 14 & 1)
			return true;
		return false;
	}
	void DoPathSearch(uint8, CVector, int32, CVector, CPathNode **, int16 *, int16, CVehicle *, float *, float, int32);
	void RemoveBadStartNode(CVector, CPathNode **, int16 *);
	void FindNextNodeWandering(uint8, CVector, CPathNode **, CPathNode **, uint8, uint8 *);
	bool GenerateCarCreationCoors(
		float, float, float, float, float, float, bool, CVector *, int32 *, int32 *, float *, bool);
	bool GeneratePedCreationCoors(
		float, float, float, float, float, float, CVector *, int32 *, int32 *, float *, CMatrix *);
	bool TestCoorsCloseness(CVector, uint8, CVector);
	float CalcRoadDensity(float, float);
	void RemoveNodeFromList(CPathNode *);
	void AddNodeToList(CPathNode *, int32);
	void GetNodesToCheck(CVector, uint8, float, CRect *);
	int32 FindNodeClosestToCoors(CVector, uint8, float, bool = false, bool = false, bool = false, bool = false);
	int32 FindNthNodeClosestToCoors(CVector, uint8, float, bool, bool, int32, bool);
	int32 RecordNodeIndexesInCircle(const CVector &, float, uint8, int32, uint16 *, bool, bool, bool, bool);
	int32 FindNodeClosestToCoorsFavourDirection(CVector, uint8, float, float);
	void FindNodePairClosestToCoors(CVector, uint8, int32 *, int32 *, float *, float, float, bool, bool, bool);
	float FindNodeOrientationForCarPlacement(uint32);
	void SwitchRoadsOffInArea(float, float, float, float, float, float, bool);
	void SwitchPedRoadsOffInArea(float, float, float, float, float, float, bool);
	void SwitchRoadsInAngledArea(float, float, float, float, float, float, float, uint8, uint8);
	void SwitchOffNodeAndNeighbours(int32, bool);
	void MarkRoadsBetweenLevelsInArea(float, float, float, float, float, float);
	void MarkRoadsBetweenLevelsNodeAndNeighbours(int32);
	bool TestForPedTrafficLight(CPathNode *, CPathNode *);
	bool TestCrossesRoad(CPathNode *, CPathNode *);
	void SetLinksBridgeLights(float, float, float, float, bool);
	CVector FindNodeCoorsForScript(int32);
	static CVector TakeWidthIntoAccountForWandering(CPathNode *, uint16);
	static void TakeWidthIntoAccountForCoors(CPathNode *, CPathNode *, uint16, float *, float *);
};
extern CPathFind *gpThePaths;
// Numbers below 512 are the heads of the lists
inline CPathNode *
CPathNode::GetPrev()
{
	if (prevIndex < 0)
		return nil;
	if (prevIndex < CPathFind::NUM_SEARCHNODES)
		return &gpThePaths->m_searchNodes[prevIndex];
	return &gpThePaths->m_pathNodes[prevIndex - CPathFind::NUM_SEARCHNODES];
}
inline CPathNode *
CPathNode::GetNext()
{
	if (nextIndex < 0)
		return nil;
	if (nextIndex < CPathFind::NUM_SEARCHNODES)
		return &gpThePaths->m_searchNodes[nextIndex];
	return &gpThePaths->m_pathNodes[nextIndex - CPathFind::NUM_SEARCHNODES];
}
inline void
CPathNode::SetPrev(CPathNode *node)
{
	if (node == nil)
		prevIndex = -1;
	else if (node >= &gpThePaths->m_searchNodes[0] && node < &gpThePaths->m_searchNodes[CPathFind::NUM_SEARCHNODES])
		prevIndex = node - gpThePaths->m_searchNodes;
	else
		prevIndex = node - gpThePaths->m_pathNodes + CPathFind::NUM_SEARCHNODES;
}
inline void
CPathNode::SetNext(CPathNode *node)
{
	if (node == nil)
		nextIndex = -1;
	else if (node >= &gpThePaths->m_searchNodes[0] && node < &gpThePaths->m_searchNodes[CPathFind::NUM_SEARCHNODES])
		nextIndex = node - gpThePaths->m_searchNodes;
	else
		nextIndex = node - gpThePaths->m_pathNodes + CPathFind::NUM_SEARCHNODES;
}
