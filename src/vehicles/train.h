// CTrain. Offsets from the constructor (0x322028) and ProcessControl (0x323260); the track data is one block of a resource file in LCS
#pragma once
#include "vehicle.h"
#include "ptrlist.h"
enum { TRACK_ELTRAIN, TRACK_SUBWAY };
enum { TRAIN_DOOR_CLOSED, TRAIN_DOOR_OPENING, TRAIN_DOOR_OPEN, TRAIN_DOOR_CLOSING };
enum { TRAIN_POS_LIGHT_FRONT, TRAIN_POS_LIGHT_REAR, TRAIN_POS_LEFT_ENTRY, TRAIN_POS_MID_ENTRY, TRAIN_POS_RIGHT_ENTRY };
enum eTrainNodes { TRAIN_DOOR_LHS = 1, TRAIN_DOOR_RHS, NUM_TRAIN_NODES };
struct CTrainNode { float x, y, z; float t; };	// position, xy-distance from the start of the track; 0x10 bytes
struct CTrainInterpolationLine { uint8 type; float time, position, speed, acceleration; };	// 0x14 bytes
struct CTrainTrack {	// name ours
	float totalLength;		// 0x00
	float totalDuration;		// 0x04
	int16 numTrackNodes;		// 0x08
	CTrainNode *pTrackNodes;	// 0x0C
	CTrainInterpolationLine *aLineBits;	// 0x10
};
struct CTrainData {	// name ours
	CVector aStationCoors[3];	// 0x00
	CVector aStationCoors_S[4];	// 0x30
	CTrainTrack *pTracks[2];	// 0x70, indexed with TRACK_*
	float EngineTrackPosition[2];	// 0x78
	float EngineTrackSpeed[2];	// 0x80
	float EngineTrackPosition_S[4];	// 0x88
	float EngineTrackSpeed_S[4];	// 0x98
};
class CTrain : public CVehicle { public:	// size 0x3C0
	float m_fWagonPosition;		// 0x350
	int16 m_nWagonId;		// 0x354
	int16 m_isFarAway;		// 0x356, don't update so often
	int16 m_nCurTrackNode;		// 0x358
	int16 m_nWagonGroup;		// 0x35A
	float m_fSpeed;			// 0x35C
	bool m_bProcessDoor;		// 0x360
	bool m_bTrainStopping;		// 0x364
	bool m_bIsFirstWagon;		// 0x368
	bool m_bIsLastWagon;		// 0x36C
	int32 m_nTrackId;		// 0x370
	uint32 m_nDoorTimer;		// 0x374
	int16 m_nDoorState;		// 0x378
	CTrainDoor Doors[2];		// 0x37C
	RslNode *m_aTrainNodes[NUM_TRAIN_NODES];	// 0x3B4

	static CTrainData *mspInst;

	CTrain(int32 id, uint8 CreatedBy);
	virtual ~CTrain();
	virtual void SetModelIndex(uint32 id);
	virtual void ProcessControl();
	virtual void PreRender();
	virtual void Render();
	void AddPassenger(CPed *ped);
	void OpenTrainDoor(float ratio);
	void TrainHitStuff(CPtrList &list);
	static void SetData(CTrainData *data);	// 0x322840, name ours
	static void InitTrains();
	static void UpdateTrains();
	static CTrainNode *GetNearestTrainNode(CVector pos);
};
CVehicle *FindPlayerTrain();
