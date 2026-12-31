// CCarGenerator, CTheCarGenerators (0x31fba0-0x320780)
#pragma once
#include "vector.h"
enum { NUM_CARGENS = 195 };
class CCarGenerator {
	int32 m_nModelIndex;  // 0x0, < 0: chosen by the generator itself
	RslV3 m_vecPos;  // 0x4
	float m_fAngle;   // 0x10
	int16 m_nColor1;  // 0x14
	int16 m_nColor2;  // 0x16
	uint8 m_bForceSpawn;  // 0x18
	uint8 m_nAlarm;   // 0x19
	uint8 m_nDoorlock;  // 0x1A
	int16 m_nMinDelay;  // 0x1C
	int16 m_nMaxDelay;  // 0x1E
	uint32 m_nTimer;  // 0x20
	int32 m_nVehicleHandle;  // 0x24
	uint16 m_nUsesRemaining; // 0x28
	uint8 m_bIsBlocking;  // 0x2A
public:
	void SwitchOff();
	void SwitchOn();
	uint32 CalcNextGen();
	void DoInternalProcessing();
	void Process();
	void Setup(float x, float y, float z, float angle, int32 mi, int16 color1, int16 color2, uint8 force, uint8 alarm,
		uint8 lock, uint16 min_delay, uint16 max_delay);
	bool CheckForBlockage(int32 mi);
	bool CheckIfWithinRangeOfAnyPlayers();
	void SetUsesRemaining(uint16 uses) { m_nUsesRemaining = uses; }
}; // size 0x2C
class CTheCarGenerators {
public:
	static int32 NumOfCarGenerators;
	static int32 CurrentActiveCount;
	static uint8 ProcessCounter;
	static uint8 GenerateEvenIfPlayerIsCloseCounter;
	static CCarGenerator CarGeneratorArray[NUM_CARGENS];
	static void Process();
	static int32 CreateCarGenerator(float x, float y, float z, float angle, int32 mi, int16 color1, int16 color2,
		uint8 force, uint8 alarm, uint8 lock, uint16 min_delay, uint16 max_delay);
	static void Init();
};
