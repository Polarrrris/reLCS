#include "handling.h"
#include "timer.h"

void
cTransmission::InitGearRatios()
{
	static cGear *pGearRatio1 = nil;
	static cGear *pGearRatio0 = nil;
	static float TRANSMISSION_REVERSE_MULT = 0.5f; // name ours

	memset(Gears, 0, sizeof(Gears));
	float step = 1.0f / nNumberOfGears;
	float base = TRANSMISSION_REVERSE_MULT * step * fMaxVelocity;
	float range = fMaxVelocity - base;
	for (uint8 i = 1; i <= nNumberOfGears; i++) {
		pGearRatio1 = &Gears[i];
		pGearRatio0 = &Gears[i - 1];
		pGearRatio1->fMaxVelocity = step * i * range + base;
		float velocityDiff = pGearRatio1->fMaxVelocity - pGearRatio0->fMaxVelocity;
		if (i < nNumberOfGears) {
			Gears[i + 1].fShiftDownVelocity = velocityDiff * 0.42f + pGearRatio0->fMaxVelocity;
			pGearRatio1->fShiftUpVelocity = velocityDiff * 0.6667f + pGearRatio0->fMaxVelocity;
		} else
			pGearRatio1->fShiftUpVelocity = fMaxVelocity;
	}

	Gears[0].fMaxVelocity = fMaxReverseVelocity;
	Gears[0].fShiftUpVelocity = -0.01f;
	Gears[0].fShiftDownVelocity = fMaxReverseVelocity;
	Gears[1].fShiftDownVelocity = -0.01f;
}

// names ours
float ENGINE_FREE_REV_RATE = 0.1f, ENGINE_FORCE_SMOOTHING = 0.85f;
float CHEAT1_SPEED_MULT = 1.2f, CHEAT2_ACCELERATION_MULT = 2.0f, CHEAT1_INERTIA_MULT = 0.75f,
	  CHEAT2_INERTIA_MULT = 0.5f;

float
cTransmission::CalculateDriveAcceleration(const float &gasPedal, uint8 &gear, float &gearChangeCount,
	const float &velocity, float *engineRev, float *engineForce, uint8 nDriveWheels, uint8 cheat)
{
	static float fAcceleration = 0.0f;
	static float fVelocity;
	static float fCheat;
	static float GEAR_SPEED_LIMIT_RANGE = 0.05f; // name ours

	fVelocity = velocity;
	if (fVelocity < fMaxReverseVelocity)
		return 0.0f;
	if (fVelocity > fMaxVelocity)
		return 0.0f;
	fCurVelocity = fVelocity;

	if (fVelocity > Gears[gear].fShiftUpVelocity) {
		if (gear != 0 || gasPedal > 0.0f) {
			gear++;
			return CalculateDriveAcceleration(gasPedal, gear, gearChangeCount, fVelocity, nil, nil, 0, 0);
		}
	} else if (fVelocity < Gears[gear].fShiftDownVelocity && gear != 0) {
		if (gear != 1 || gasPedal < 0.0f) {
			gear--;
			return CalculateDriveAcceleration(gasPedal, gear, gearChangeCount, fVelocity, nil, nil, 0, 0);
		}
	}

	float speedMul, accelMul;
	if (nNumberOfGears == 1) {
		speedMul = 1.0f;
		accelMul = 1.0f;
	} else if (gear == 0) {
		accelMul = 1.0f;
		speedMul = 4.5f;
	} else {
		float f = 1.0f - (gear - 1.0f) / (nNumberOfGears - 1.0f);
		if (Flags & TRANSMISSION_FLAG_1)
			speedMul = 5.0f * f * f + 1.0f;
		else if (Flags & TRANSMISSION_FLAG_2)
			speedMul = 4.0f * f * f + 1.0f;
		else
			speedMul = 3.0f * f * f + 1.0f;
		accelMul = 1.0f;
	}

	fCheat = 1.0f;
	if (cheat == 1)
		fCheat = CHEAT1_SPEED_MULT;
	else if (cheat == 2)
		accelMul *= CHEAT2_ACCELERATION_MULT;

	float acceleration = fEngineAcceleration * accelMul * speedMul * fCheat * 0.4f;
	fAcceleration = gasPedal * acceleration * CTimer::GetTimeStep();
	if (engineRev && engineForce) {
		if (nDriveWheels == 0) {
			*engineRev =
				MinF(*engineRev + ENGINE_FREE_REV_RATE * Abs(gasPedal) * CTimer::GetTimeStep() / fEngineInertia, 1.0f);
			*engineForce = 0.1f;
		} else {
			float f, rev;
			if (gear == 0) {
				f = fMaxVelocity / nNumberOfGears * 0.3333f;
				rev = (f - fVelocity) / (f - Gears[gear].fShiftDownVelocity);
			} else if (gear == 1) {
				f = fMaxVelocity / nNumberOfGears * 0.3333f;
				rev = (fVelocity + f) / (Gears[gear].fShiftUpVelocity + f);
			} else
				rev = (fVelocity - Gears[gear].fShiftDownVelocity) /
					(Gears[gear].fShiftUpVelocity - Gears[gear].fShiftDownVelocity);
			f = rev - *engineRev;
			if (cheat == 1)
				f *= CHEAT1_INERTIA_MULT;
			else if (cheat == 2)
				f *= CHEAT2_INERTIA_MULT;
			f = MaxF(MinF(1.0f - f * fEngineInertia, 1.0f), 0.1f);
			f = ENGINE_FORCE_SMOOTHING * *engineForce + (1.0f - ENGINE_FORCE_SMOOTHING) * f;
			fAcceleration *= f;
			*engineForce = f;
			*engineRev = rev;
		}
	}

	if (Gears[gear].fMaxVelocity < 0.0f && fVelocity < fCheat * Gears[gear].fMaxVelocity)
		fAcceleration *= 1.0f - Min(1.0f, (fCheat * Gears[gear].fMaxVelocity - fVelocity) / GEAR_SPEED_LIMIT_RANGE);
	else if (Gears[gear].fMaxVelocity > 0.0f && fVelocity > fCheat * Gears[gear].fMaxVelocity)
		fAcceleration *= 1.0f - Min(1.0f, (fVelocity - fCheat * Gears[gear].fMaxVelocity) / GEAR_SPEED_LIMIT_RANGE);
	return fAcceleration;
}

void
cTransmission::CalculateGearForSimpleCar(float speed, uint8 &gear)
{
	fCurVelocity = speed;
	int32 current = gear;
	if (speed > Gears[current].fShiftUpVelocity) {
		int32 n = nNumberOfGears, next = current + 1;
		gear = n < next ? n : next;
	} else if (speed < Gears[current].fShiftDownVelocity)
		gear = MaxR(current - 1, 0);
}
