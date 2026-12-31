// Statistics. Order of the declarations = order in CStats::Init. Every address is proven by Init, SaveStats or
// LoadStats. Names that are not in our symbol tables: Vice City names in the same order, or taken from the text key of
// the statistics page (CMenuManager::ConstructStatLine); unk_* have no known name
#pragma once
#include "types.h"
class CStats {
public:
	enum {
		TOTAL_FASTEST_TIMES = 23,
		TOTAL_HIGHEST_SCORES = 5,
		TOTAL_BEST_POSITIONS = 1,
		TOTAL_PROPERTIES = 15,
		NUM_RADIOS = 10,
		NUM_PEDTYPES = 23,
		TOTAL_BANDIT_RACES = 3,
		TOTAL_STREET_RACES = 6,
		TOTAL_DIRTBIKE_TRACKS = 10,
		NUM_COSTUMES = 16
	};
	static int32 PeopleKilledByOthers;
	static int32 PeopleKilledByPlayer;
	static int32 CarsExploded;
	static int32 BoatsExploded;
	static int32 RoundsFiredByPlayer;
	static int32 PedsKilledOfThisType[NUM_PEDTYPES];
	static int32 HelisDestroyed;
	static float ProgressMade;
	static int32 KgsOfExplosivesUsed;
	static int32 BulletsThatHit;
	static int32 TyresPopped;
	static int32 CarsCrushed;
	static int32 HeadsPopped;
	static int32 WantedStarsAttained;
	static int32 WantedStarsEvaded;
	static int32 TimesArrested;
	static int32 TimesDied;
	static int32 DaysPassed;
	static int32 SafeHouseVisits;
	static int32 Sprayings;
	static float MaximumJumpDistance;
	static float MaximumJumpHeight;
	static int32 MaximumJumpFlips;
	static int32 MaximumJumpSpins;
	static int32 BestStuntJump;
	static int32 NumberOfUniqueJumpsFound;
	static int32 TotalNumberOfUniqueJumps;
	static int32 MissionsGiven;
	static int32 MissionsPassed;
	static int32 PassengersDroppedOffWithTaxi;
	static int32 MoneyMadeWithTaxi;
	static float DistanceTravelledOnFoot;
	static float DistanceTravelledByCar;
	static float DistanceTravelledByBike;
	static float DistanceTravelledByBoat;
	static float DistanceTravelledByPlane;
	static int32 LivesSavedWithAmbulance;
	static int32 HighestLevelVigilanteMission;
	static int32 CriminalsCaught;
	static int32 HighestLevelAmbulanceMission;
	static int32 HighestLevelFireMission;
	static int32 FiresExtinguished;
	static int32 PhotosTaken;
	static int32 NumberKillFrenziesPassed;
	static int32 MaxSecondsOnCarnageLeft;
	static int32 MaxKillsOnRcTriad;
	static int32 TotalNumberKillFrenzies;
	static int32 TotalNumberMissions;
	static int32 TimesDrowned;
	static int32 SeagullsKilled;
	static float WeaponBudget;
	static float LoanSharks;
	static float MovieStunts;
	static float PizzasDelivered;
	static float NoodlesDelivered;
	static float MoneyMadeFromTourist;
	static float TouristsTakenToSpot;
	static float GarbagePickups;
	static float IceCreamSold;
	static float TopShootingRangeScore;
	static float ShootingRank;
	static float TopScrapyardScore;
	static float Top9mmScore;
	static float TopScooterScore;
	static float TopWichitaScore;
	static int32 LongestWheelie;
	static int32 LongestStoppie;
	static int32 Longest2Wheel;
	static float LongestWheelieDist;
	static float LongestStoppieDist;
	static float Longest2WheelDist;
	static float LongestFacePlantDist;
	static float AutoPaintingBudget;
	static int32 PropertyDestroyed;
	static float HighestChaseValue;
	static int32 CheatedCount;
	static int32 FastestTimes[TOTAL_FASTEST_TIMES];
	static int32 HighestScores[TOTAL_HIGHEST_SCORES];
	static int32 BestPositions[TOTAL_BEST_POSITIONS];
	static int32 BestBanditLapTimes[TOTAL_BANDIT_RACES];
	static int32 BestBanditPositions[TOTAL_BANDIT_RACES];
	static int32 BestStreetRacePositions[TOTAL_STREET_RACES];
	static int32 FastestStreetRaceLapTimes[TOTAL_STREET_RACES];
	static int32 FastestStreetRaceTimes[TOTAL_STREET_RACES];
	static int32 FastestDirtBikeLapTimes[TOTAL_DIRTBIKE_TRACKS];
	static int32 FastestDirtBikeTimes[TOTAL_DIRTBIKE_TRACKS];
	static int32 KillsSinceLastCheckpoint;
	static int32 TotalLegitimateKills;
	static char LastMissionPassedName[8];
	static int32 IndustrialPassed;
	static int32 CommercialPassed;
	static int32 SuburbanPassed;
	static int32 PamphletMissionPassed;
	static int32 NoMoreHurricanes;
	static int32 ShowChaseStatOnScreen;
	static int32 abSonyCDs[1];
	static float FavoriteRadioStationList[NUM_RADIOS];
	static int32 NumPropertyOwned;
	static uint8 PropertyOwned[TOTAL_PROPERTIES];
	static uint16 UnlockedCostumes;
	static int32 BloodRingKills;
	static int32 BestHeliRacePosition;
	static int32 BloodRingTime;
	static int32 CarsSold;
	static int32 MoneyMadeWithCarSales;
	static int32 BikesSold;
	static int32 MoneyMadeWithBikeSales;
	static int32 NumberOfExportedCars;
	static int32 TotalNumberOfCarsForExport;
	static int32 HighestLevelSlashTV;
	static int32 MoneyEarnedWithSlashTV;
	static int32 TotalKillsOnSlashTV;
	static int32 PackagesSmuggled; // only the script writes it; meaning from the Sanny Builder Library
	static int32 SmugglersWasted; // only the script writes it; meaning from the Sanny Builder Library
	static int32 FastestSmugglingTime;
	static int32 MoneyMadeInCoach; // only the script writes it; meaning from the Sanny Builder Library
	static int32 MoneyMadeWithTrash;
	static int32 HitmenKilled;
	static int32 HighestGaurdianAngelJusticeDished;
	static int32 GuardianAngelMissionsPassed;
	static int32 GuardianAngelHighestLevelInd;
	static int32 GuardianAngelHighestLevelCom;
	static int32 GuardianAngelHighestLevelSub;
	static int32 MostTimeLeftTrainRace;
	static int32 BestTimeGoGoFaggio;
	static int32 HighestTrainCashEarned;
	static int32 MostDirtBikeAir;
	static int32 FastestHeliRaceTime;
	static int32 OutfitChanges;
	static float TotalProgressInGame;

	static void Init();
	static void RegisterFastestTime(int32 index, int32 time);
	static void RegisterHighestScore(int32 index, int32 score);
	static void RegisterBestPosition(int32 index, int32 position);
	static void RegisterBestBanditLapTime(int32 index, int32 time);
	static void RegisterBestBanditPosition(int32 index, int32 position);
	static void RegisterStreetRaceBestPosition(int32 index, int32 position);
	static void RegisterStreetRaceFastestLap(int32 index, int32 time);
	static void RegisterStreetRaceFastestTime(int32 index, int32 time);
	static void RegisterDirtBikeFastestLap(int32 index, int32 time);
	static void RegisterDirtBikeFastestTime(int32 index, int32 time);
	static bool PopulateFavoriteRadioStationList();
	static float GetFavoriteRadioStationList(int32 station);
	static int32 FindMostFavoriteRadioStation();
	static int32 FindLeastFavoriteRadioStation();
	static void AnotherLifeSavedWithAmbulance();
	static void AnotherCriminalCaught();
	static void AnotherFireExtinguished();
	static void RegisterLevelVigilanteMission(int32 level);
	static void RegisterLevelAmbulanceMission(int32 level);
	static void RegisterLevelFireMission(int32 level);
	static uint16 *FindCriminalRatingString();
	static const char *FindChaseString(float mediaLevel);
	static void AnotherKillFrenzyPassed();
	static void SetTotalNumberKillFrenzies(int32 total);
	static void SetTotalNumberMissions(int32 total);
	static void MoneySpentOnWeapons(int32 money);
	static void NumOfPizzasDelivered(int32 num);
	static void NumOfIceCreamSold(int32 num);
	static void AddPropertyAsOwned(int32 property);
	static void AddUnlockedCostume(uint8 costume);
	static void AddNumBloodRingKills(int32 kills);
	static void LongestTimeInBloodRing(int32 time);
	static void CheckPointReachedSuccessfully();
	static void CheckPointReachedUnsuccessfully();
	static int32 FindCriminalRatingNumber();
	static float GetPercentageProgress();
	static void RegisterFastestSmugglingTime(int32 time);
	static void RegisterHighestGaurdianAngelJusticeDished(int32 unused);
	static void RegisterMostTimeLeftTrainRace(int32 time);
	static void RegisterBestTimeGoGoFaggio(int32 time);
	static void RegisterHighestTrainCashEarned(int32 money);
	static void RegisterFastestHeliRaceTime(int32 time);
	static void RegisterBestHeliRacePosition(int32 position);
	static void SaveStats(uint8 *buf, uint32 *size);
	static void LoadStats(uint8 *buf, uint32 size);
	static int32 ConvertToMins(int32 seconds);
	static int32 ConvertToSecs(int32 seconds);
};
