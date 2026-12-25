// CRoadBlocks (0x3506f0-0x352158)
#pragma once
#include "vehicle.h"
enum { NUMROADBLOCKS = 300, NUM_SCRIPT_ROADBLOCKS = 16 };
class CScriptRoadblock { public:	// size 0x30
	CVector m_vInf;
	CVector m_vSup;
	bool m_bInUse;		// 0x20
	CScriptRoadblock() {}
	CVector GetPosition() { return (m_vInf + m_vSup) * 0.5f; }
};
class CRoadBlocks { public:
	static int16 NumRoadBlocks;
	static int16 RoadBlockNodes[NUMROADBLOCKS];
	static uint8 InOrOut[NUMROADBLOCKS];	// bytes
	static CScriptRoadblock aScriptRoadBlocks[NUM_SCRIPT_ROADBLOCKS];
	static void Init();
	static void GenerateRoadBlocks();
	static bool GenerateRoadBlockCopsForCar(CVehicle *vehicle, int32 roadBlockType);	// always true
	static void CreateRoadBlockBetween2Points(CVector point1, CVector point2);
	static void ClearScriptRoadBlocks();
	static void RegisterScriptRoadBlock(CVector point1, CVector point2);
};
