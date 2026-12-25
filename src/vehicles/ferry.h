// CFerry. New in Liberty City Stories; made after CTrain. Offsets from the constructor (0x13CCA8) and ProcessControl (0x13DDE0)
#pragma once
#include "vehicle.h"
#include "ptrlist.h"
enum { FERRY_DOOR_CLOSED, FERRY_DOOR_OPENING, FERRY_DOOR_OPEN, FERRY_DOOR_CLOSING };
enum { FERRY_POS_LIGHT_FRONT, FERRY_POS_LIGHT_REAR, FERRY_POS_CHIMNEY, FERRY_POS_CAR_ENTRY, FERRY_POS_PED_ENTRY };	// names ours
enum { NUM_FERRYS = 2, NUM_FERRY_NODES = 5, NUM_FERRY_WAKE_POINTS = 64 };
enum { FERRY_COL_UNDOCKED, FERRY_COL_DOCKED };	// names ours
struct CFerryNode { float x, y, z; float t; };	// position, xy-distance from the start of the path; 0x10 bytes
struct CFerryInterpolationLine { uint8 type; float time, position, speed, acceleration; };	// 0x14 bytes
struct CFerryPath {	// name ours, the same as the track of the trains
	float totalLength;		// 0x00
	float totalDuration;		// 0x04
	int16 numPathNodes;		// 0x08
	CFerryNode *pPathNodes;		// 0x0C
	CFerryInterpolationLine *aLineBits;	// 0x10
};
class CFerry;
struct CFerryData {	// name ours
	CFerryPath *pPaths[1];		// 0x00, one for each pair of ferries
	float FerryPosition[NUM_FERRYS];	// 0x04
	float FerrySpeed[NUM_FERRYS];	// 0x0C
	CFerry *apFerrys[NUM_FERRYS];	// 0x14
	bool4 bDisabled;		// 0x1C
	uint16 nNumWakePoints[NUM_FERRYS];	// 0x20
	CVector2D avec2dWakePoints[NUM_FERRYS][NUM_FERRY_WAKE_POINTS];	// 0x24
	float afWakePointLifeTime[NUM_FERRYS][NUM_FERRY_WAKE_POINTS];	// 0x424
};
class CFerry : public CVehicle { public:	// size 0x480 ok
	enum eSpaceUse { SPACE_CAR, SPACE_PED };	// enumerators ours
	enum eSpaceStyle { SPACE_NORMAL, SPACE_MIRRORED };
	int16 m_nFerryId;		// 0x350
	int16 m_isFarAway;		// 0x352
	int16 m_nCurPathNode;		// 0x354
	float m_fSpeed;			// 0x358
	bool m_bDocked;			// 0x35C
	uint32 m_nDoorTimer;		// 0x360
	uint32 m_nTimeUndocked;		// 0x364, the last time it was not docked
	int16 m_nDoorState;		// 0x368
	bool m_bArriving;		// 0x36C, name ours
	uint8 m_nSkipState;		// 0x370, 1: skip to the next dock, 2: done, turn round
	uint32 m_nTime;			// 0x374, position in the time table
	int32 m_nDoorSide;		// 0x378
	CVector m_vecDirection;		// 0x380, to the next node
	CColModel *m_pColModel;		// 0x390, that of the model
	uint8 m_nCollisionType;		// 0x394
	CDoor Doors[4];			// 0x3A0
	RslNode *m_aFerryNodes[NUM_FERRY_NODES];	// 0x460
	uint8 m_bRendered;		// 0x474
	uint8 m_bHornPlayed;		// 0x475

	static CFerryData *mspInst;

	CFerry(int32 id, uint8 CreatedBy);
	virtual ~CFerry();
	virtual void SetModelIndex(uint32 id);
	virtual void ProcessControl();
	virtual void PreRender();
	virtual void Render();
	virtual void OpenDoor();	// vtable 0x150
	virtual bool IsDoorClosed();	// 0x158
	void CloseDoor();
	bool IsDoorOpen();
	bool IsDocked();
	void CompleteDorrMovement();
	void OpenFerryDoor(float ratio);
	void FerryHitStuff(CPtrList &list);
	CVector GetBoardingSpace(eSpaceUse use, eSpaceStyle style, uint8 index);
	void SkipFerryToNextDock();
	void PruneWakeTrail();
	void AddWakePoint(CVector point);
	void PlayArrivedHorn();
	static void SetData(CFerryData *data);	// 0x13CF38, name ours
	static void InitFerrys();
	static void UpdateFerrys();
	static void SwitchFerryCollision(int32 type);
	static void RenderAllRemaning();
	static CFerry *GetClosestFerry(float x, float y);
	static void DissableFerryPath(int32 path);
	static void EnableFerryPath(int32 path);
};
