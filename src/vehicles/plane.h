// CPlane. Offsets from ProcessControl (0x261F10); the path data is one block of a resource file in LCS (UpdatePlanes)
#pragma once
#include "vehicle.h"
class CPlane;
#include "scriptpath.h"	// CPlaneNode
#include "fluff.h"	// CPlaneTrails, CPlaneBanners
struct CPlaneInterpolationLine { uint8 type; float time, position, speed, acceleration; };	// 0x14 bytes
struct CPlaneData {	// name ours
	CPlane *apPlanes[3];		// 0x00
	float TotalLengthOfFlightPath;	// 0x0C
	float TakeOffPoint;		// 0x10
	float LandingPoint;		// 0x14
	float TotalDurationOfFlightPath;	// 0x18
	float PlanePathPosition[3];	// 0x1C
	float OldPlanePathPosition[3];	// 0x28
	float PlanePathSpeed[3];	// 0x34
	int32 NumPathNodes;		// 0x40
	CPlaneNode *pPathNodes;		// 0x44
	CPlaneInterpolationLine aPlaneLineBits[6];	// 0x48
};
class CPlane : public CVehicle { public:	// size 0x370
	int16 m_nPlaneId;		// 0x350
	int16 m_isFarAway;		// 0x352
	int16 m_nCurPathNode;		// 0x354
	float m_fSpeed;			// 0x358
	uint32 m_nFrameWhenHit;		// 0x35C
	uint8 m_bHasBeenHit;		// 0x360
	uint8 m_bRendered;		// 0x361, name ours: set by Render, cleared by RenderAllRemaning

	static CPlaneData *mspInst;

	CPlane(int32 id, uint8 CreatedBy);
	virtual ~CPlane();
	virtual void SetModelIndex(uint32 id);
	virtual void DeleteRslObject();
	virtual void ProcessControl();
	virtual void PreRender();
	virtual void Render();
	virtual void FlagToDestroyWhenNextProcessed() { bRemoveFromWorld = true; }
	static void RenderAllRemaning();
	static void SetData(CPlaneData *data);	// 0x261BB8, name ours
	static void InitPlanes();
	static void UpdatePlanes();
	static bool TestRocketCollision(CVector *rocketPos);
};
