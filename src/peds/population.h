// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "ped.h"
class CDummyObject;
class CObject;
struct PedGroup {
	int32 models[16];
	int32 GetModel(int32 i) { return *(models + i); }
}; // ok
class CPopulation {
public:
	static PedGroup *ms_pPedGroups; // part of the level resource
	static int32 GetModelOfPedGroup(int32 group, int32 i) { return *(i + ms_pPedGroups[group].models); } // name ours
	static void Initialise();
	static void Shutdown(); // removed by the linker, only its strings are left
	static void Update(bool);
	static void GeneratePedsAtStartOfGame();
	static void ManagePopulation();
	static void RemovePedsIfThePoolGetsFull();
	static void ConvertAllObjectsToDummyObjects();
	static void ConvertToRealObject(CDummyObject *);
	static void ConvertToDummyObject(CObject *);
	static bool TestRoomForDummyObject(CObject *);
	static bool TestSafeForRealObject(CDummyObject *);
	static bool AddToPopulation(float, float, float, float);
	static CPed *AddPed(ePedType, uint32, const CVector &, int32, bool);
	static CPed *AddDeadPedInFrontOfCar(const CVector &, CVehicle *);
	static void RemovePed(CPed *);
	static int32 ChoosePolicePedOccupation();
	static int32 ChooseCivilianOccupation(int32);
	static int32 ChooseNextCivilianOccupation(int32);
	static void ChooseCivilianCoupleOccupations(int32, int32 &, int32 &);
	static bool IsSkateable(const CVector &);
	static bool IsSkateable(uint8);
	static int32 ChooseGangOccupation(int32);
	static CPed *AddPedInCar(CVehicle *, bool);
	static void UpdatePedCount(ePedType, uint8);
	static void MoveCarsAndPedsOutOfAbandonedZones();
	static float PedCreationDistMultiplier();
	static bool IsSunbather(int32);
	static bool CanSolicitPlayerOnFoot(int32);
	static bool CanSolicitPlayerInCar(int32);
	static bool CanJeerAtStripper(int32);
	static void PlaceGangMembers(ePedType, int32, const CVector &);
	static void PlaceGangMembersInFormation(ePedType, int32, const CVector &);
	static void PlaceGangMembersInCircle(ePedType, int32, const CVector &);
	static void PlaceCouple(ePedType, int32, ePedType, int32, CVector);
	static int32 ms_nTotalCarPassengerPeds;
	static int32 NumMiamiViceCops;
	// Names of the counters as in Vice City (the tables have only two of them), order in memory ok
	static int32 ms_nNumCivMale, ms_nNumCivFemale, ms_nNumCop, ms_nNumEmergency; // 0x3DA144
	static int32 ms_nNumGang1, ms_nNumGang2, ms_nNumGang3, ms_nNumGang4, ms_nNumGang5, ms_nNumGang6, ms_nNumGang7,
		ms_nNumGang8, ms_nNumGang9; // 0x3DA154
	static int32 ms_nNumDummy, ms_nTotalCivPeds, ms_nTotalGangPeds, ms_nTotalPeds; // 0x3DA178
	static int32 ms_nTotalMissionPeds;
	static int32 MaxNumberOfPedsInUse, MaxNumberOfPedsInUseInterior; // 0x3D7CE8
	static uint8 m_CountDownToPedsAtStart;
	static float PedDensityMultiplier;
	static int32 m_AllRandomPedsThisType;
	static bool bZoneChangeHasHappened, ms_bGivePedsWeapons;
	static bool IsMale(int32); // not in the tables
	static bool IsFemale(int32);
	static bool IsSecurityGuard(ePedType);
	static int32 ComputeRandomisedGangSize();
	static bool unk_2EF9E8(); // returns true, name not known
};
