// only what the script commands need
#pragma once
#include "types.h"
class CVehicle;
class CRemote {
public:
	static void TakeRemoteControlledCarFromPlayer(bool blowUp);
	static CVehicle *GivePlayerRemoteControlledCar(
		float, float, float, float, uint16); // returns the car: GIVE_REMOTE_CONTROLLED_CAR_TO_PLAYER stores its handle
};
