// CSetPiece, CSetPieces (SetPieces.cpp)
#pragma once
#include "types.h"
#include "vector.h"
class CVehicle;
class CCopPed;
enum { NUM_SETPIECES = 96 }; // ok: CSetPieces::AddOne
enum eSetPieceType {
	SETPIECE_NONE,
	SETPIECE_TWOCOPCARSINALLEY,
	SETPIECE_CARBLOCKINGPLAYERFROMSIDE,
	SETPIECE_CARRAMMINGPLAYERFROMSIDE,
	SETPIECE_CREATECOPPERONFOOT,
	SETPIECE_CREATETWOCOPPERSONFOOT,
	SETPIECE_TWOCARSBLOCKINGPLAYERFROMSIDE,
	SETPIECE_TWOCARSRAMMINGPLAYERFROMSIDE
};
class CSetPiece {
public: // size 0x38 ok
	uint8 m_nType;   // 0x00
	uint32 m_nLastTimeCreated; // 0x04
	CSetPiece() : m_nType(SETPIECE_NONE), m_nLastTimeCreated(0) {}
	RslV2 m_vTriggerInf, m_vTriggerSup; // 0x08
	CVector2D m_vSpawn1, m_vSpawn2; // 0x18
	CVector2D m_vTarget1, m_vTarget2; // 0x28
	CVehicle *TryToGenerateCopCar(CVector2D spawn, CVector2D target);
	CCopPed *TryToGenerateCopPed(CVector2D spawn);
	void Update();
};
class CSetPieces {
public:
	static int32 NumSetPieces;
	static bool bDebug;
	static CSetPiece aSetPieces[NUM_SETPIECES];
	static void Init();
	static void AddOne(uint8 type, CVector2D triggerInf, CVector2D triggerSup, CVector2D spawn1, CVector2D target1,
		CVector2D spawn2, CVector2D target2);
};
