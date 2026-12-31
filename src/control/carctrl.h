// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "vehicle.h"
class CZoneInfo;
class CPtrList;
class CCarCtrl {
public: // 0x3D56A0
	enum { NUM_CLASSES = 11, MAX_CAR_MODELS_IN_ARRAY = 25, MAX_CARS_TO_KEEP = 2, TOTAL_CUSTOM_CLASSES = NUM_CLASSES };
	static float CarDensityMultiplier; // 0x3D56A0 ok
	static int32 NumRandomCars, NumLawEnforcerCars, NumMissionCars, NumParkedCars, NumPermanentVehicles,
		NumAmbulancesOnDuty, NumFiretrucksOnDuty; // A4 ... BC
	static uint32 LastTimeAmbulanceCreated, LastTimeFireTruckCreated, LastTimeLawEnforcerCreated; // C0 ok, C4 ok, C8
	static uint8 CountDownToCarsAtStart; // CC
	static int32 *TotalNumOfCarsOfRating; // D8, allocated
	static bool bCarsGeneratedAroundCamera; // DC
	static int32 MaxNumberOfCarsInUse, MiamiViceCycle; // E0, E4 ok
	static uint32 LastTimeMiamiViceGenerated; // E8 ok
	static bool bMadDriversCheat; // EC
	static int32 (*CarArrays)[MAX_CAR_MODELS_IN_ARRAY]; // allocated
	static int32 NumRequestsOfCarRating[NUM_CLASSES], NumOfLoadedCarsOfRating[NUM_CLASSES]; // 0x661960, 0x667258 ok
	static int32 CarFreqArrays[NUM_CLASSES][MAX_CAR_MODELS_IN_ARRAY],
		LoadedCarsArray[NUM_CLASSES][MAX_CAR_MODELS_IN_ARRAY]; // 0x667288, 0x6676D8 ok
	static void GenerateRandomCars();
	static void GenerateOneRandomCar();
	static int32 ChooseCarRating(CZoneInfo *);
	static int32 ChooseBoatRating(CZoneInfo *);
	static int32 ChooseModel(CZoneInfo *, int32 *);
	static int32 ChooseCarModel(int32);
	static int32 ChooseCarModelToLoad(int32);
	static int32 ChooseBoatModel(int32);
	static int32 ChoosePoliceCarModel();
	static int32 ChooseGangCarModel(int32);
	static void AddToLoadedVehicleArray(int32, int32, int32);
	static void RemoveFromLoadedVehicleArray(int32, int32);
	static void RemoveDistantCars();
	static void RemoveCarsIfThePoolGetsFull();
	static void PossiblyRemoveVehicle(CVehicle *);
	static int32 CountCarsOfType(int32);
	static void UpdateCarOnRails(CVehicle *);
	static float FindMaximumSpeedForThisCarInTraffic(CVehicle *);
	static void ScanForPedDanger(CVehicle *);
	static void SlowCarOnRailsDownForTrafficAndLights(CVehicle *);
	static void SlowCarDownForPedsSectorList(CPtrList &, CVehicle *, float, float, float, float, float *, float);
	static void SlowCarDownForCarsSectorList(CPtrList &, CVehicle *, float, float, float, float, float *, float);
	static void SlowCarDownForOtherCar(CEntity *, CVehicle *, float *, float);
	static float TestCollisionBetween2MovingRects(CVehicle *, CVehicle *, float, float, CVector *, CVector *, uint8);
	static float FindAngleToWeaveThroughTraffic(CVehicle *, CPhysical *, float, float);
	static void WeaveThroughCarsSectorList(
		CPtrList &, CVehicle *, CPhysical *, float, float, float, float, float *, float *);
	static void WeaveThroughPedsSectorList(
		CPtrList &, CVehicle *, CPhysical *, float, float, float, float, float *, float *);
	static void WeaveThroughObjectsSectorList(CPtrList &, CVehicle *, float, float, float, float, float *, float *);
	static bool PickNextNodeAccordingStrategy(CVehicle *);
	static void PickNextNodeRandomly(CVehicle *);
	static uint8 FindPathDirection(int32, int32, int32);
	static void PickNextNodeToChaseCar(CVehicle *, float, float, CVehicle *);
	static bool PickNextNodeToFollowPath(CVehicle *);
	static void Init();
	static void ReInit();
	static void DragCarToPoint(CVehicle *, CVector *);
	static float FindSpeedMultiplier(float, float, float, float);
	static void SteerAICarWithPhysics(CVehicle *);
	static void SteerAICarWithPhysics_OnlyMission(CVehicle *, float *, float *, float *, bool *);
	static float FindMaxSteerAngle(CVehicle *);
	static void SteerAICarWithPhysicsFollowPath(CVehicle *, float *, float *, float *, bool *);
	static void SteerAICarWithPhysicsHeadingForTarget(
		CVehicle *, CPhysical *, float, float, float *, float *, float *, bool *);
	static void SteerAICarWithPhysicsTryingToBlockTarget(
		CVehicle *, float, float, float, float, float *, float *, float *, bool *);
	static void SteerAICarWithPhysicsTryingToBlockTarget_Stop(
		CVehicle *, float, float, float, float, float *, float *, float *, bool *);
	static void SteerAICarBlockingPlayerForwardAndBack(CVehicle *, float *, float *, float *, bool *);
	static void SteerAIBoatWithPhysicsHeadingForTarget(CVehicle *, float, float, float *, float *, float *);
	static void SteerAIBoatWithPhysicsAttackingPlayer(CVehicle *, float *, float *, float *, bool *);
	static void SteerAIHeliTowardsTargetCoors(CAutomobile *);
	static void SteerAIPlaneTowardsTargetCoors(CAutomobile *);
	static void RegisterVehicleOfInterest(CVehicle *);
	static bool IsThisVehicleInteresting(CVehicle *);
	static void RemoveFromInterestingVehicleList(CVehicle *);
	static void ClearInterestingVehicleList();
	static void SwitchVehicleToRealPhysics(CVehicle *);
	static void JoinCarWithRoadSystem(CVehicle *);
	static bool JoinCarWithRoadSystemGotoCoors(CVehicle *, CVector, bool);
	static void FindLinksToGoWithTheseNodes(CVehicle *);
	static void GenerateEmergencyServicesCar();
	static bool GenerateOneEmergencyServicesCar(uint32, CVector);
	static void UpdateCarCount(CVehicle *, uint8);
	static bool ThisRoadObjectCouldMove(uint32);
	static bool MapCouldMoveInThisArea(float, float);
	static bool BoatWithTallMast(uint32);
	static void WeaveForOtherCar(CEntity *, CVehicle *, float *, float *);
	static void WeaveForPed(CEntity *, CVehicle *, float *, float *);
	static void WeaveForObject(CEntity *, CVehicle *, float *, float *);
};
