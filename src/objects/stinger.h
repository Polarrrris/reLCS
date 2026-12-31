// CStingerSegment, CStinger (0x2e65f8-0x2e75a8)
#pragma once
#include "object.h"
class CPed;
class CStingerSegment : public CObject {
public:
	uint8 unk_1F0[0x10]; // never used: the original allocates 0x200 bytes
	CStingerSegment();
	virtual ~CStingerSegment();
};
enum { NUM_STINGER_SEGMENTS = 12, NUM_STINGER_POSITIONS = 60 };
enum {
	STINGERSTATE_NONE,
	STINGERSTATE_DEPLOYING,
	STINGERSTATE_DEPLOYED,
	STINGERSTATE_UNDEPLOYING,
	STINGERSTATE_REMOVE
};
class CStinger {
public: // size 0x240
	bool bIsDeployed; // 0x0
	uint32 m_nTimeOfDeploy; // 0x4
	CVector m_vPos;  // 0x10
	float m_fMax_Z;  // 0x20, the angle; the names are those of Vice City
	float m_fMin_Z;  // 0x24
	CVector2D m_vPositions[NUM_STINGER_POSITIONS]; // 0x28
	CStingerSegment *pSpikes[NUM_STINGER_SEGMENTS]; // 0x208
	CPed *pOwner;  // 0x238
	uint8 m_nSpikeState; // 0x23C
	CStinger();
	~CStinger();
	void Init(CPed *pPed);
	void Remove();
	void Deploy(CPed *pPed);
	void CheckForBurstTyres();
	void Process();
};
