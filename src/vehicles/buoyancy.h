// cBuoyancy (Buoyancy.cpp)
#pragma once
#include "physical.h"
class CVehicle;
enum tWaterLevel { FLOATER_ABOVE_WATER, FLOATER_IN_WATER, FLOATER_UNDER_WATER };
class cBuoyancy { public:	// names from Vice City; all offsets with a name ok
	CVector m_position;		// 0x00
	CMatrix m_matrix;		// 0x10
	uint32 unk_60[4];
	CVector m_positionZ;		// 0x70
	float m_waterlevel;		// 0x80
	float m_waterLevelInc;		// 0x84
	float m_buoyancy;		// 0x88
	CVector m_dimMax;		// 0x90
	CVector m_dimMin;		// 0xA0
	float m_numPartialVolumes;	// 0xB0
	uint32 unk_B4[7];
	bool m_haveVolume;		// 0xD0
	RslV3 m_step;			// 0xD4
	RslV3 m_stepRatio;		// 0xE0
	float m_numSteps;		// 0xEC
	bool m_flipAverage;		// 0xF0
	uint32 unk_F4;
	bool m_isBoat;			// 0xF8
	float m_volumeUnderWater;	// 0xFC
	CVector m_impulsePoint;		// 0x100

	cBuoyancy() {}
	bool ProcessBuoyancy(CPhysical *phys, float buoyancy, CVector *point, CVector *impulse);
	bool ProcessBuoyancyBoat(CVehicle *phys, float buoyancy, CVector *point, CVector *impulse, bool bNoTurnForce);
	void PreCalcSetup(CPhysical *phys, float buoyancy);
	void SimpleCalcBuoyancy();
	float SimpleSumBuoyancyData(CVector &waterLevel, tWaterLevel waterPosition);
	void FindWaterLevel(const CVector &zpos, CVector *waterLevel, tWaterLevel *waterPosition);
	void FindWaterLevelNorm(const CVector &zpos, CVector *waterLevel, tWaterLevel *waterPosition, CVector *normal);
	bool CalcBuoyancyForce(CPhysical *phys, CVector *point, CVector *impulse);
};
extern cBuoyancy mod_Buoyancy;
