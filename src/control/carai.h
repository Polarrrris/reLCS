// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "ped.h"
class CVehicle; class CCopPed;
class CCarAI { public:
	static float FindSwitchDistanceClose(CVehicle *);
	static float FindSwitchDistanceFar(CVehicle *);
	static void BackToCruisingIfNoWantedLevel(CVehicle *);
	static void UpdateCarAI(CVehicle *);
	static void CarHasReasonToStop(CVehicle *);
	static float GetCarToGoToCoors(CVehicle *, CVector *);
	static float GetCarToParkAtCoors(CVehicle *, CVector *);
	static void AddPoliceCarOccupants(CVehicle *);
	static void AddAmbulanceOccupants(CVehicle *);
	static void AddFiretruckOccupants(CVehicle *);
	static void TellOccupantsToLeaveCar(CVehicle *);
	static void TellOccupantsToFleeCar(CVehicle *);
	static void TellCarToRamOtherCar(CVehicle *, CVehicle *);
	static uint8 FindPoliceCarMissionForWantedLevel();
	static uint8 FindPoliceBoatMissionForWantedLevel();
	static int32 FindPoliceCarSpeedForWantedLevel(CVehicle *);
	static void MellowOutChaseSpeed(CVehicle *);
	static void MellowOutChaseSpeedBoat(CVehicle *);
	static void MakeWayForCarWithSiren(CVehicle *);
};
