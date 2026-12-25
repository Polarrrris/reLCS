// Restart points after death and arrest
#pragma once
#include "vector.h"
enum { NUM_RESTART_POINTS = 8 };
class CRestart { public:
	static uint8 OverrideHospitalLevel;	// 0x3D9E04
	static uint8 OverridePoliceStationLevel;	// 0x3D9E05
	static uint8 bFadeInAfterNextDeath;	// 0x3D9E0D, read in the wasted state of CGameLogic::Update
	static uint8 bFadeInAfterNextArrest;	// 0x3D9E0E
	static uint8 bOverrideRestart;	// 0x3DA128
	static CVector OverridePosition;	// 0x60E680
	static float OverrideHeading;	// 0x3DA120
	static CVector HospitalRestartPoints[NUM_RESTART_POINTS];	// 0x60E580
	static float HospitalRestartHeadings[NUM_RESTART_POINTS];	// 0x6707B8
	static uint16 NumberOfHospitalRestarts;	// 0x3DA124
	static CVector PoliceRestartPoints[NUM_RESTART_POINTS];	// 0x60E600
	static float PoliceRestartHeadings[NUM_RESTART_POINTS];	// 0x6707D8
	static uint16 NumberOfPoliceRestarts;	// 0x3DA126

	static void Initialise();
	static void AddHospitalRestartPoint(const CVector &pos, float heading);
	static void AddPoliceRestartPoint(const CVector &pos, float heading);
	static void OverrideNextRestart(const CVector &pos, float heading);
	static void CancelOverrideRestart();
	static void FindClosestHospitalRestartPoint(const CVector &pos, CVector *outPos, float *outHeading);
	static void FindClosestPoliceRestartPoint(const CVector &pos, CVector *outPos, float *outHeading);
};
