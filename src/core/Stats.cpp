#include "stats.h"
#include "text.h"
#include "statlines.h"

// Each line of the statistics page. When the requested line is reached it is built and the function returns 0
#define STAT_LINE(name, type, ctype, value, indent) \
	if (counter == line) { \
		ctype stat = value; \
		BuildStatLine(name, &stat, type, nil, 0, indent); \
		return 0; \
	} \
	counter++
#define STAT_LINE_OF(name, ctype, value, total) \
	if (counter == line) { \
		ctype stat = value; \
		ctype stat2 = total; \
		BuildStatLine(name, &stat, STAT_INT, &stat2, 0, 0); \
		return 0; \
	} \
	counter++
#define STAT_LINE_TIME(name, value, value2, indent) \
	if (counter == line) { \
		int32 stat = value; \
		int32 stat2 = value2; \
		BuildStatLine(name, &stat, STAT_INT, &stat2, 1, indent); \
		return 0; \
	} \
	counter++
#define STAT_LINE_TEXT(name, indent) \
	if (counter == line) { \
		BuildStatLine(name, nil, STAT_INT, nil, 0, indent); \
		return 0; \
	} \
	counter++
#define STAT_LINE_RIGHT(name) \
	if (counter == line) { \
		gUString[0] = 0; \
		UnicodeStrcpy(gUString2, TheText.Get(name)); \
		return 0; \
	} \
	counter++
#define METERS_TO_MILES 0.00059880241f
enum { LANGUAGE_AMERICAN, LANGUAGE_FRENCH, LANGUAGE_GERMAN, LANGUAGE_ITALIAN, LANGUAGE_SPANISH };

#define INT_MAX 0x7FFFFFFF
#define CopyToBuf(buf, data) (memcpy(buf, &data, sizeof(data)), buf += sizeof(data))
#define CopyFromBuf(buf, data) (memcpy(&data, buf, sizeof(data)), buf += sizeof(data))
#include "dmaudio.h"
#include "game.h"
#include "pad.h"
#include "world.h"

int32 CStats::PeopleKilledByOthers;
int32 CStats::PeopleKilledByPlayer;
int32 CStats::CarsExploded;
int32 CStats::BoatsExploded;
int32 CStats::RoundsFiredByPlayer;
int32 CStats::PedsKilledOfThisType[NUM_PEDTYPES];
int32 CStats::HelisDestroyed;
float CStats::ProgressMade;
int32 CStats::KgsOfExplosivesUsed;
int32 CStats::BulletsThatHit;
int32 CStats::TyresPopped;
int32 CStats::CarsCrushed;
int32 CStats::HeadsPopped;
int32 CStats::WantedStarsAttained;
int32 CStats::WantedStarsEvaded;
int32 CStats::TimesArrested;
int32 CStats::TimesDied;
int32 CStats::DaysPassed;
int32 CStats::SafeHouseVisits;
int32 CStats::Sprayings;
float CStats::MaximumJumpDistance;
float CStats::MaximumJumpHeight;
int32 CStats::MaximumJumpFlips;
int32 CStats::MaximumJumpSpins;
int32 CStats::BestStuntJump;
int32 CStats::NumberOfUniqueJumpsFound;
int32 CStats::TotalNumberOfUniqueJumps;
int32 CStats::MissionsGiven;
int32 CStats::MissionsPassed;
int32 CStats::PassengersDroppedOffWithTaxi;
int32 CStats::MoneyMadeWithTaxi;
float CStats::DistanceTravelledOnFoot;
float CStats::DistanceTravelledByCar;
float CStats::DistanceTravelledByBike;
float CStats::DistanceTravelledByBoat;
float CStats::DistanceTravelledByPlane;
int32 CStats::LivesSavedWithAmbulance;
int32 CStats::HighestLevelVigilanteMission;
int32 CStats::CriminalsCaught;
int32 CStats::HighestLevelAmbulanceMission;
int32 CStats::HighestLevelFireMission;
int32 CStats::FiresExtinguished;
int32 CStats::PhotosTaken;
int32 CStats::NumberKillFrenziesPassed;
int32 CStats::MaxSecondsOnCarnageLeft;
int32 CStats::MaxKillsOnRcTriad;
int32 CStats::TotalNumberKillFrenzies;
int32 CStats::TotalNumberMissions;
int32 CStats::TimesDrowned;
int32 CStats::SeagullsKilled;
float CStats::WeaponBudget;
float CStats::LoanSharks;
float CStats::MovieStunts;
float CStats::PizzasDelivered;
float CStats::NoodlesDelivered;
float CStats::MoneyMadeFromTourist;
float CStats::TouristsTakenToSpot;
float CStats::GarbagePickups;
float CStats::IceCreamSold;
float CStats::TopShootingRangeScore;
float CStats::ShootingRank;
float CStats::TopScrapyardScore;
float CStats::Top9mmScore;
float CStats::TopScooterScore;
float CStats::TopWichitaScore;
int32 CStats::LongestWheelie;
int32 CStats::LongestStoppie;
int32 CStats::Longest2Wheel;
float CStats::LongestWheelieDist;
float CStats::LongestStoppieDist;
float CStats::Longest2WheelDist;
float CStats::LongestFacePlantDist;
float CStats::AutoPaintingBudget;
int32 CStats::PropertyDestroyed;
float CStats::HighestChaseValue;
int32 CStats::CheatedCount;
int32 CStats::FastestTimes[TOTAL_FASTEST_TIMES];
int32 CStats::HighestScores[TOTAL_HIGHEST_SCORES];
int32 CStats::BestPositions[TOTAL_BEST_POSITIONS];
int32 CStats::BestBanditLapTimes[TOTAL_BANDIT_RACES];
int32 CStats::BestBanditPositions[TOTAL_BANDIT_RACES];
int32 CStats::BestStreetRacePositions[TOTAL_STREET_RACES];
int32 CStats::FastestStreetRaceLapTimes[TOTAL_STREET_RACES];
int32 CStats::FastestStreetRaceTimes[TOTAL_STREET_RACES];
int32 CStats::FastestDirtBikeLapTimes[TOTAL_DIRTBIKE_TRACKS];
int32 CStats::FastestDirtBikeTimes[TOTAL_DIRTBIKE_TRACKS];
int32 CStats::KillsSinceLastCheckpoint;
int32 CStats::TotalLegitimateKills;
char CStats::LastMissionPassedName[8];
int32 CStats::IndustrialPassed;
int32 CStats::CommercialPassed;
int32 CStats::SuburbanPassed;
int32 CStats::PamphletMissionPassed;
int32 CStats::NoMoreHurricanes;
int32 CStats::ShowChaseStatOnScreen;
int32 CStats::abSonyCDs[1];
float CStats::FavoriteRadioStationList[NUM_RADIOS];
int32 CStats::NumPropertyOwned;
uint8 CStats::PropertyOwned[TOTAL_PROPERTIES];
uint16 CStats::UnlockedCostumes;
int32 CStats::BloodRingKills;
int32 CStats::BestHeliRacePosition;
int32 CStats::BloodRingTime;
int32 CStats::CarsSold;
int32 CStats::MoneyMadeWithCarSales;
int32 CStats::BikesSold;
int32 CStats::MoneyMadeWithBikeSales;
int32 CStats::NumberOfExportedCars;
int32 CStats::TotalNumberOfCarsForExport;
int32 CStats::HighestLevelSlashTV;
int32 CStats::MoneyEarnedWithSlashTV;
int32 CStats::TotalKillsOnSlashTV;
int32 CStats::PackagesSmuggled;
int32 CStats::SmugglersWasted;
int32 CStats::FastestSmugglingTime;
int32 CStats::MoneyMadeInCoach;
int32 CStats::MoneyMadeWithTrash;
int32 CStats::HitmenKilled;
int32 CStats::HighestGaurdianAngelJusticeDished;
int32 CStats::GuardianAngelMissionsPassed;
int32 CStats::GuardianAngelHighestLevelInd;
int32 CStats::GuardianAngelHighestLevelCom;
int32 CStats::GuardianAngelHighestLevelSub;
int32 CStats::MostTimeLeftTrainRace;
int32 CStats::BestTimeGoGoFaggio;
int32 CStats::HighestTrainCashEarned;
int32 CStats::MostDirtBikeAir;
int32 CStats::FastestHeliRaceTime;
int32 CStats::OutfitChanges;
float CStats::TotalProgressInGame;

//! MAYBE: a helper of ours, whether the original had one is not known
inline CPlayerInfo *
FindPlayerInfo()
{
	return &CWorld::Players[CWorld::PlayerInFocus];
} // name ours

void
CStats::Init()
{
	int i;

	PeopleKilledByOthers = 0;
	PeopleKilledByPlayer = 0;
	CarsExploded = 0;
	BoatsExploded = 0;
	RoundsFiredByPlayer = 0;
	for (i = 0; i < NUM_PEDTYPES; i++)
		PedsKilledOfThisType[i] = 0;
	HelisDestroyed = 0;
	ProgressMade = 0.0f;
	KgsOfExplosivesUsed = 0;
	BulletsThatHit = 0;
	TyresPopped = 0;
	CarsCrushed = 0;
	HeadsPopped = 0;
	WantedStarsAttained = 0;
	WantedStarsEvaded = 0;
	TimesArrested = 0;
	TimesDied = 0;
	DaysPassed = 0;
	SafeHouseVisits = 0;
	Sprayings = 0;
	MaximumJumpDistance = 0.0f;
	MaximumJumpHeight = 0.0f;
	MaximumJumpFlips = 0;
	MaximumJumpSpins = 0;
	BestStuntJump = 0;
	NumberOfUniqueJumpsFound = 0;
	TotalNumberOfUniqueJumps = 0;
	MissionsGiven = 0;
	MissionsPassed = 0;
	PassengersDroppedOffWithTaxi = 0;
	MoneyMadeWithTaxi = 0;
	DistanceTravelledOnFoot = 0.0f;
	DistanceTravelledByCar = 0.0f;
	DistanceTravelledByBike = 0.0f;
	DistanceTravelledByBoat = 0.0f;
	LivesSavedWithAmbulance = 0;
	HighestLevelVigilanteMission = 0;
	CriminalsCaught = 0;
	HighestLevelAmbulanceMission = 0;
	HighestLevelFireMission = 0;
	FiresExtinguished = 0;
	PhotosTaken = 0;
	NumberKillFrenziesPassed = 0;
	MaxSecondsOnCarnageLeft = 0;
	MaxKillsOnRcTriad = 0;
	TotalNumberKillFrenzies = 0;
	TotalNumberMissions = 0;
	TimesDrowned = 0;
	SeagullsKilled = 0;
	WeaponBudget = 0.0f;
	LoanSharks = 0.0f;
	MovieStunts = 0.0f;
	PizzasDelivered = 0.0f;
	NoodlesDelivered = 0.0f;
	MoneyMadeFromTourist = 0.0f;
	TouristsTakenToSpot = 0.0f;
	GarbagePickups = 0.0f;
	IceCreamSold = 0.0f;
	TopShootingRangeScore = 0.0f;
	ShootingRank = 0.0f;
	TopScrapyardScore = 0.0f;
	Top9mmScore = 0.0f;
	TopScooterScore = 0.0f;
	TopWichitaScore = 0.0f;
	LongestWheelie = 0;
	LongestStoppie = 0;
	Longest2Wheel = 0;
	LongestWheelieDist = 0.0f;
	LongestStoppieDist = 0.0f;
	Longest2WheelDist = 0.0f;
	LongestFacePlantDist = 0.0f;
	AutoPaintingBudget = 0.0f;
	PropertyDestroyed = 0;
	HighestChaseValue = 0.0f;
	CheatedCount = 0;
	for (i = 0; i < TOTAL_FASTEST_TIMES; i++)
		FastestTimes[i] = 0;
	for (i = 0; i < TOTAL_HIGHEST_SCORES; i++)
		HighestScores[i] = 0;
	for (i = 0; i < TOTAL_BEST_POSITIONS; i++)
		BestPositions[i] = INT_MAX;
	for (i = 0; i < TOTAL_BANDIT_RACES; i++)
		BestBanditLapTimes[i] = 0;
	for (i = 0; i < TOTAL_BANDIT_RACES; i++)
		BestBanditPositions[i] = INT_MAX;
	for (i = 0; i < TOTAL_STREET_RACES; i++)
		BestStreetRacePositions[i] = INT_MAX;
	for (i = 0; i < TOTAL_STREET_RACES; i++)
		FastestStreetRaceLapTimes[i] = 0;
	for (i = 0; i < TOTAL_STREET_RACES; i++)
		FastestStreetRaceTimes[i] = 0;
	for (i = 0; i < TOTAL_DIRTBIKE_TRACKS; i++)
		FastestDirtBikeLapTimes[i] = 0;
	for (i = 0; i < TOTAL_DIRTBIKE_TRACKS; i++)
		FastestDirtBikeTimes[i] = 0;
	KillsSinceLastCheckpoint = 0;
	TotalLegitimateKills = 0;
	for (i = 0; i < 8; i++)
		LastMissionPassedName[i] = 0;
	IndustrialPassed = 0;
	CommercialPassed = 0;
	SuburbanPassed = 0;
	PamphletMissionPassed = 0;
	NoMoreHurricanes = 0;
	ShowChaseStatOnScreen = 0;
	for (i = 0; i < 1; i++)
		abSonyCDs[i] = 0;
	PopulateFavoriteRadioStationList();
	NumPropertyOwned = 0;
	for (i = 0; i < TOTAL_PROPERTIES; i++)
		PropertyOwned[i] = false;
	UnlockedCostumes = 0;
	BloodRingKills = 0;
	BestHeliRacePosition = INT_MAX;
	BloodRingTime = 0;
	CarsSold = 0;
	MoneyMadeWithCarSales = 0;
	BikesSold = 0;
	MoneyMadeWithBikeSales = 0;
	NumberOfExportedCars = 0;
	TotalNumberOfCarsForExport = 0;
	HighestLevelSlashTV = 0;
	MoneyEarnedWithSlashTV = 0;
	TotalKillsOnSlashTV = 0;
	PackagesSmuggled = 0;
	SmugglersWasted = 0;
	FastestSmugglingTime = 0;
	MoneyMadeInCoach = 0;
	MoneyMadeWithTrash = 0;
	HitmenKilled = 0;
	HighestGaurdianAngelJusticeDished = 0;
	GuardianAngelMissionsPassed = 0;
	GuardianAngelHighestLevelInd = 0;
	GuardianAngelHighestLevelCom = 0;
	GuardianAngelHighestLevelSub = 0;
	MostTimeLeftTrainRace = 0;
	BestTimeGoGoFaggio = 0;
	HighestTrainCashEarned = 0;
	MostDirtBikeAir = 0;
	FastestHeliRaceTime = 0;
	OutfitChanges = 0;
}

void
CStats::RegisterFastestTime(int32 index, int32 time)
{
	if (FastestTimes[index] == 0)
		FastestTimes[index] = time;
	else
		FastestTimes[index] = Min(FastestTimes[index], time);
}

void
CStats::RegisterHighestScore(int32 index, int32 score)
{
	HighestScores[index] = Max(HighestScores[index], score);
}

void
CStats::RegisterBestPosition(int32 index, int32 position)
{
	BestPositions[index] = Min(BestPositions[index], position);
}

void
CStats::RegisterBestBanditLapTime(int32 index, int32 time)
{
	if (BestBanditLapTimes[index] == 0)
		BestBanditLapTimes[index] = time;
	else
		BestBanditLapTimes[index] = Min(BestBanditLapTimes[index], time);
}

void
CStats::RegisterBestBanditPosition(int32 index, int32 position)
{
	BestBanditPositions[index] = Min(BestBanditPositions[index], position);
}

void
CStats::RegisterStreetRaceBestPosition(int32 index, int32 position)
{
	BestStreetRacePositions[index] = Min(BestStreetRacePositions[index], position);
}

void
CStats::RegisterStreetRaceFastestLap(int32 index, int32 time)
{
	if (FastestStreetRaceLapTimes[index] == 0)
		FastestStreetRaceLapTimes[index] = time;
	else
		FastestStreetRaceLapTimes[index] = Min(FastestStreetRaceLapTimes[index], time);
}

void
CStats::RegisterStreetRaceFastestTime(int32 index, int32 time)
{
	if (FastestStreetRaceTimes[index] == 0)
		FastestStreetRaceTimes[index] = time;
	else
		FastestStreetRaceTimes[index] = Min(FastestStreetRaceTimes[index], time);
}

void
CStats::RegisterDirtBikeFastestLap(int32 index, int32 time)
{
	if (FastestDirtBikeLapTimes[index] == 0)
		FastestDirtBikeLapTimes[index] = time;
	else
		FastestDirtBikeLapTimes[index] = Min(FastestDirtBikeLapTimes[index], time);
}

void
CStats::RegisterDirtBikeFastestTime(int32 index, int32 time)
{
	if (FastestDirtBikeTimes[index] == 0)
		FastestDirtBikeTimes[index] = time;
	else
		FastestDirtBikeTimes[index] = Min(FastestDirtBikeTimes[index], time);
}

bool
CStats::PopulateFavoriteRadioStationList()
{
	bool silent = true;
	float *times = DMAudio.GetListenTimeArray();
	for (int i = 0; i < NUM_RADIOS; i++) {
		FavoriteRadioStationList[i] = times[i];
		if (FavoriteRadioStationList[i] != 0.0f)
			silent = false;
	}
	return silent;
}

float
CStats::GetFavoriteRadioStationList(int32 station)
{
	return FavoriteRadioStationList[station];
}

int32
CStats::FindMostFavoriteRadioStation()
{
	int32 best = 0;
	float time = FavoriteRadioStationList[0];
	for (int i = 1; i < NUM_RADIOS; i++)
		if (time < FavoriteRadioStationList[i]) {
			time = FavoriteRadioStationList[i];
			best = i;
		}
	return best;
}

int32
CStats::FindLeastFavoriteRadioStation()
{
	int32 worst = 0;
	float time = FavoriteRadioStationList[0];
	for (int i = 1; i < NUM_RADIOS; i++)
		if (time > FavoriteRadioStationList[i]) {
			time = FavoriteRadioStationList[i];
			worst = i;
		}
	return worst;
}

void
CStats::AnotherLifeSavedWithAmbulance()
{
	LivesSavedWithAmbulance++;
}
void
CStats::AnotherCriminalCaught()
{
	CriminalsCaught++;
}
void
CStats::AnotherFireExtinguished()
{
	FiresExtinguished++;
}
void
CStats::RegisterLevelVigilanteMission(int32 level)
{
	HighestLevelVigilanteMission = Max(HighestLevelVigilanteMission, level);
}
void
CStats::RegisterLevelAmbulanceMission(int32 level)
{
	HighestLevelAmbulanceMission = Max(HighestLevelAmbulanceMission, level);
}
void
CStats::RegisterLevelFireMission(int32 level)
{
	HighestLevelFireMission = Max(HighestLevelFireMission, level);
}

uint16 *
CStats::FindCriminalRatingString()
{
	int32 rating = FindCriminalRatingNumber();

	if (rating < 0) {
		if (rating > -500)
			return TheText.Get("RATNG53");
		if (rating > -2000)
			return TheText.Get("RATNG54");
		if (rating > -4000)
			return TheText.Get("RATNG55");
		if (rating > -6000)
			return TheText.Get("RATNG56");
		return TheText.Get("RATNG57");
	}
	if (rating < 20)
		return TheText.Get("RATNG1");
	if (rating < 50)
		return TheText.Get("RATNG2");
	if (rating < 75)
		return TheText.Get("RATNG3");
	if (rating < 100)
		return TheText.Get("RATNG4");
	if (rating < 120)
		return TheText.Get("RATNG5");
	if (rating < 150)
		return TheText.Get("RATNG6");
	if (rating < 200)
		return TheText.Get("RATNG7");
	if (rating < 240)
		return TheText.Get("RATNG8");
	if (rating < 270)
		return TheText.Get("RATNG9");
	if (rating < 300)
		return TheText.Get("RATNG10");
	if (rating < 335)
		return TheText.Get("RATNG11");
	if (rating < 370)
		return TheText.Get("RATNG12");
	if (rating < 400)
		return TheText.Get("RATNG13");
	if (rating < 450)
		return TheText.Get("RATNG14");
	if (rating < 500)
		return TheText.Get("RATNG15");
	if (rating < 550)
		return TheText.Get("RATNG16");
	if (rating < 600)
		return TheText.Get("RATNG17");
	if (rating < 610)
		return TheText.Get("RATNG18");
	if (rating < 650)
		return TheText.Get("RATNG19");
	if (rating < 700)
		return TheText.Get("RATNG20");
	if (rating < 850)
		return TheText.Get("RATNG21");
	if (rating < 1000)
		return TheText.Get("RATNG22");
	if (rating < 1005)
		return TheText.Get("RATNG23");
	if (rating < 1150)
		return TheText.Get("RATNG24");
	if (rating < 1300) {
		if (TimesArrested > 0)
			return TheText.Get("RATNG25");
		return TheText.Get("RATNG24");
	}
	if (rating < 1500)
		return TheText.Get("RATNG26");
	if (rating < 1700)
		return TheText.Get("RATNG27");
	if (rating < 2000)
		return TheText.Get("RATNG28");
	if (rating < 2100)
		return TheText.Get("RATNG29");
	if (rating < 2300)
		return TheText.Get("RATNG30");
	if (rating < 2500)
		return TheText.Get("RATNG31");
	if (rating < 2750)
		return TheText.Get("RATNG32");
	if (rating < 3000)
		return TheText.Get("RATNG33");
	if (rating < 3500)
		return TheText.Get("RATNG34");
	if (rating < 4000)
		return TheText.Get("RATNG35");
	if (rating < 5000)
		return TheText.Get("RATNG36");
	if (rating < 7500)
		return TheText.Get("RATNG37");
	if (rating < 10000)
		return TheText.Get("RATNG38");
	if (rating < 20000)
		return TheText.Get("RATNG39");
	if (rating < 30000)
		return TheText.Get("RATNG40");
	if (rating < 40000)
		return TheText.Get("RATNG41");
	if (rating < 50000)
		return TheText.Get("RATNG42");
	if (rating < 65000)
		return TheText.Get("RATNG43");
	if (rating < 80000)
		return TheText.Get("RATNG44");
	if (rating < 100000)
		return TheText.Get("RATNG45");
	if (rating < 150000)
		return TheText.Get("RATNG46");
	if (rating < 200000)
		return TheText.Get("RATNG47");
	if (rating < 300000)
		return TheText.Get("RATNG48");
	if (rating < 375000)
		return TheText.Get("RATNG49");
	if (rating < 500000)
		return TheText.Get("RATNG50");
	if (rating < 1000000)
		return TheText.Get("RATNG51");
	if (FindPlayerInfo()->m_nVisibleMoney > 10000000)
		return TheText.Get("RATNG52");
	return TheText.Get("RATNG51");
}

const char *
CStats::FindChaseString(float mediaLevel)
{
	if (mediaLevel < 20.0f)
		return "CHASE1";
	if (mediaLevel < 50.0f)
		return "CHASE2";
	if (mediaLevel < 75.0f)
		return "CHASE3";
	if (mediaLevel < 100.0f)
		return "CHASE4";
	if (mediaLevel < 150.0f)
		return "CHASE5";
	if (mediaLevel < 200.0f)
		return "CHASE6";
	if (mediaLevel < 250.0f)
		return "CHASE7";
	if (mediaLevel < 300.0f)
		return "CHASE8";
	if (mediaLevel < 350.0f)
		return "CHASE9";
	if (mediaLevel < 400.0f)
		return "CHASE10";
	if (mediaLevel < 500.0f)
		return "CHASE11";
	if (mediaLevel < 600.0f)
		return "CHASE12";
	if (mediaLevel < 700.0f)
		return "CHASE13";
	if (mediaLevel < 800.0f)
		return "CHASE14";
	if (mediaLevel < 900.0f)
		return "CHASE15";
	if (mediaLevel < 1000.0f)
		return "CHASE16";
	if (mediaLevel < 1200.0f)
		return "CHASE17";
	if (mediaLevel < 1400.0f)
		return "CHASE18";
	if (mediaLevel < 1600.0f)
		return "CHASE19";
	if (mediaLevel < 1800.0f)
		return "CHASE20";
	return "CHASE21";
}

void
CStats::AnotherKillFrenzyPassed()
{
	NumberKillFrenziesPassed++;
}
void
CStats::SetTotalNumberKillFrenzies(int32 total)
{
	TotalNumberKillFrenzies = total;
}
void
CStats::SetTotalNumberMissions(int32 total)
{
	TotalNumberMissions = total;
}
void
CStats::MoneySpentOnWeapons(int32 money)
{
	WeaponBudget += money;
}
void
CStats::NumOfPizzasDelivered(int32 num)
{
	PizzasDelivered += num;
}
void
CStats::NumOfIceCreamSold(int32 num)
{
	IceCreamSold += num;
}

void
CStats::AddPropertyAsOwned(int32 property)
{
	if (!PropertyOwned[property]) {
		PropertyOwned[property] = true;
		NumPropertyOwned++;
	}
}

void
CStats::AddUnlockedCostume(uint8 costume)
{
	if (costume < NUM_COSTUMES && !(UnlockedCostumes >> costume & 1))
		UnlockedCostumes |= 1 << costume;
}

void
CStats::AddNumBloodRingKills(int32 kills)
{
	BloodRingKills += kills;
}

void
CStats::LongestTimeInBloodRing(int32 time)
{
	if (time > BloodRingTime)
		BloodRingTime = time;
}

void
CStats::CheckPointReachedSuccessfully()
{
	TotalLegitimateKills += KillsSinceLastCheckpoint;
	KillsSinceLastCheckpoint = 0;
}

void
CStats::CheckPointReachedUnsuccessfully()
{
	KillsSinceLastCheckpoint = 0;
}

int32
CStats::FindCriminalRatingNumber()
{
	int32 rating;

	rating = TotalLegitimateKills - 3 * TimesArrested - 3 * TimesDied + 30 * HelisDestroyed + LivesSavedWithAmbulance +
		CriminalsCaught + 10 * HighestLevelAmbulanceMission + 10 * HighestLevelFireMission + FiresExtinguished +
		FindPlayerInfo()->m_nMoney / 5000;
	if (CPad::bHasPlayerCheated || CheatedCount > 0) {
		rating -= CheatedCount;
		if (rating <= -10000)
			rating = -10000;
	} else if (rating <= 0)
		rating = 0;

	if (RoundsFiredByPlayer > 100)
		rating += (float)BulletsThatHit / (float)RoundsFiredByPlayer * 500.0f;
	if (TotalProgressInGame)
		rating += ProgressMade / TotalProgressInGame * 1000.0f;
	return rating;
}

float
CStats::GetPercentageProgress()
{
	float percentage = TotalProgressInGame == 0.0f ? 0.0f : 100.0f * ProgressMade / TotalProgressInGame;
	percentage = Min(100.0f, percentage);
	return percentage;
}

void
CStats::RegisterFastestSmugglingTime(int32 time)
{
	if (FastestSmugglingTime == 0)
		FastestSmugglingTime = time;
	else
		FastestSmugglingTime = Min(FastestSmugglingTime, time);
}

void
CStats::RegisterHighestGaurdianAngelJusticeDished(int32 unused)
{
	HighestGaurdianAngelJusticeDished++;
}

void
CStats::RegisterMostTimeLeftTrainRace(int32 time)
{
	if (MostTimeLeftTrainRace == 0)
		MostTimeLeftTrainRace = time;
	else
		MostTimeLeftTrainRace = Max(MostTimeLeftTrainRace, time);
}

void
CStats::RegisterBestTimeGoGoFaggio(int32 time)
{
	if (BestTimeGoGoFaggio == 0)
		BestTimeGoGoFaggio = time;
	else
		BestTimeGoGoFaggio = Min(BestTimeGoGoFaggio, time);
}

void
CStats::RegisterHighestTrainCashEarned(int32 money)
{
	if (money > HighestTrainCashEarned)
		HighestTrainCashEarned = money;
}

void
CStats::RegisterFastestHeliRaceTime(int32 time)
{
	if (FastestHeliRaceTime == 0)
		FastestHeliRaceTime = time;
	else
		FastestHeliRaceTime = Min(FastestHeliRaceTime, time);
}

void
CStats::RegisterBestHeliRacePosition(int32 position)
{
	BestHeliRacePosition = Min(BestHeliRacePosition, position);
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
char gStatString[256]; // 0x427890

static int32 gLastPoliceDay = -1; // 3d5e28, name ours
static int32 gPoliceSpending = 0; // 3d5e2c, name ours

// returns 0 when the line was built, otherwise the number of lines
int32
CMenuManager::ConstructStatLine(int32 line)
{
	char name[32];
	int32 counter = 0;
	int32 percentage, hours, minutes;
	int32 mostKilledGang, mostKilled;
	bool shown, dirtBikeShown;

	percentage = floorf((int32)CStats::GetPercentageProgress());
	STAT_LINE("PER_COM", STAT_PERCENT, int32, percentage, 0);
	STAT_LINE("NMISON", STAT_INT, int32, CStats::MissionsGiven, 0);

	minutes = CTimer::m_snTimeInMilliseconds / 60000;
	hours = minutes / 60;
	minutes = minutes % 60;
	STAT_LINE_TIME("ST_TIME", hours, minutes, 0);
	minutes = (CTimer::m_snTimeInMilliseconds + CTimer::m_snTotalTimePlayedInMilliseconds) / 60000;
	hours = minutes / 60;
	minutes = minutes % 60;
	STAT_LINE_TIME("ST_OVTI", hours, minutes, 0);

	STAT_LINE("DAYSPS", STAT_INT, int32, CStats::DaysPassed, 0);
	STAT_LINE("NUMSHV", STAT_INT, int32, CStats::SafeHouseVisits, 0);
	STAT_LINE_OF("FEST_RP", int32, CStats::NumberKillFrenziesPassed, CStats::TotalNumberKillFrenzies);
	STAT_LINE_OF("PERPIC", int32, FindPlayerInfo()->m_nPackages, 100);
	if (CGame::nastyGame) {
		STAT_LINE("PE_WAST", STAT_INT, int32, CStats::PeopleKilledByPlayer, 0);
		STAT_LINE("PE_WSOT", STAT_INT, int32, CStats::PeopleKilledByOthers, 0);
	}
	STAT_LINE("CAR_EXP", STAT_INT, int32, CStats::CarsExploded, 0);
	STAT_LINE("BOA_EXP", STAT_INT, int32, CStats::BoatsExploded, 0);
	STAT_LINE("HEL_DST", STAT_INT, int32, CStats::HelisDestroyed, 0);
	STAT_LINE("TYREPOP", STAT_INT, int32, CStats::TyresPopped, 0);
	STAT_LINE("ST_STAR", STAT_INT, int32, CStats::WantedStarsAttained, 0);
	STAT_LINE("ST_STGN", STAT_INT, int32, CStats::WantedStarsEvaded, 0);
	STAT_LINE("TM_BUST", STAT_INT, int32, CStats::TimesArrested, 0);
	STAT_LINE("TM_DED", STAT_INT, int32, CStats::TimesDied, 0);
	STAT_LINE("ST_HEAD", STAT_INT, int32, CStats::HeadsPopped, 0);

	// daily police spending: a new random value every day
	if (gLastPoliceDay != CStats::DaysPassed) {
		gLastPoliceDay = CStats::DaysPassed;
		gPoliceSpending = ((CTimer::m_snTimeInMilliseconds & 0xFF) + 80) * 255.44f;
	}
	STAT_LINE("DAYPLC", STAT_MONEY, float, gPoliceSpending, 0);

	mostKilledGang = 0;
	mostKilled = 0;
	for (int i = PEDTYPE_GANG1; i <= PEDTYPE_GANG9; i++)
		if (CStats::PedsKilledOfThisType[i] > mostKilled) {
			mostKilled = CStats::PedsKilledOfThisType[i];
			mostKilledGang = i;
		}
	if (mostKilledGang > 0) {
		if (counter == line) {
			switch (mostKilledGang) {
			case PEDTYPE_GANG1: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG1", 0); break;
			case PEDTYPE_GANG2: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG2", 0); break;
			case PEDTYPE_GANG3: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG3", 0); break;
			case PEDTYPE_GANG4: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG4", 0); break;
			case PEDTYPE_GANG5: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG5", 0); break;
			case PEDTYPE_GANG6: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG6", 0); break;
			case PEDTYPE_GANG7: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG7", 0); break;
			case PEDTYPE_GANG8: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG8", 0); break;
			case PEDTYPE_GANG9: BuildStatLineTextLeftRight("ST_GANG", "ST_GNG9", 0); break;
			}
			return 0;
		}
		counter++;
	}

	STAT_LINE("GNG_WST", STAT_INT, int32,
		CStats::PedsKilledOfThisType[PEDTYPE_GANG1] + CStats::PedsKilledOfThisType[PEDTYPE_GANG2] +
			CStats::PedsKilledOfThisType[PEDTYPE_GANG3] + CStats::PedsKilledOfThisType[PEDTYPE_GANG4] +
			CStats::PedsKilledOfThisType[PEDTYPE_GANG5] + CStats::PedsKilledOfThisType[PEDTYPE_GANG6] +
			CStats::PedsKilledOfThisType[PEDTYPE_GANG7] + CStats::PedsKilledOfThisType[PEDTYPE_GANG8] +
			CStats::PedsKilledOfThisType[PEDTYPE_GANG9],
		0);
	STAT_LINE("DED_CRI", STAT_INT, int32, CStats::PedsKilledOfThisType[PEDTYPE_CRIMINAL], 0);
	if (CStats::HitmenKilled > 0) {
		STAT_LINE("HTMKLD", STAT_INT, int32, CStats::HitmenKilled, 0);
	}
	STAT_LINE("KGS_EXP", STAT_INT, int32, CStats::KgsOfExplosivesUsed, 0);
	STAT_LINE("BUL_FIR", STAT_INT, int32, CStats::RoundsFiredByPlayer, 0);
	STAT_LINE("BUL_HIT", STAT_INT, int32, CStats::BulletsThatHit, 0);
	STAT_LINE("ACCURA", STAT_PERCENT, int32,
		CStats::RoundsFiredByPlayer == 0
			? 0
			: (int32)(CStats::BulletsThatHit * 100.0f / (float)CStats::RoundsFiredByPlayer),
		0);
	STAT_LINE("CAR_CRU", STAT_INT, int32, CStats::CarsCrushed, 0);

	switch (m_PrefsLanguage) {
	case LANGUAGE_AMERICAN:
		STAT_LINE("FEST_DF", STAT_FLOAT, float, CStats::DistanceTravelledOnFoot *METERS_TO_MILES, 0);
		STAT_LINE("FEST_DC", STAT_FLOAT, float, CStats::DistanceTravelledByCar *METERS_TO_MILES, 0);
		STAT_LINE("DISTBIK", STAT_FLOAT, float, CStats::DistanceTravelledByBike *METERS_TO_MILES, 0);
		STAT_LINE("DISTBOA", STAT_FLOAT, float, CStats::DistanceTravelledByBoat *METERS_TO_MILES, 0);
		STAT_LINE("TOT_DIS", STAT_FLOAT, float,
			(CStats::DistanceTravelledOnFoot + CStats::DistanceTravelledByCar + CStats::DistanceTravelledByBoat +
				CStats::DistanceTravelledByBike) *
				METERS_TO_MILES,
			0);
		break;
	case LANGUAGE_FRENCH:
	case LANGUAGE_GERMAN:
	case LANGUAGE_ITALIAN:
	case LANGUAGE_SPANISH:
		STAT_LINE("FESTDFM", STAT_FLOAT, float, (int32)CStats::DistanceTravelledOnFoot, 0);
		STAT_LINE("FESTDCM", STAT_FLOAT, float, (int32)CStats::DistanceTravelledByCar, 0);
		STAT_LINE("DISTBIM", STAT_FLOAT, float, (int32)CStats::DistanceTravelledByBike, 0);
		STAT_LINE("DISTBOM", STAT_FLOAT, float, (int32)CStats::DistanceTravelledByBoat, 0);
		STAT_LINE("TOTDISM", STAT_FLOAT, float,
			(int32)(CStats::DistanceTravelledOnFoot + CStats::DistanceTravelledByCar + CStats::DistanceTravelledByBoat +
				CStats::DistanceTravelledByBike),
			0);
		break;
	}

	STAT_LINE("MXCARDM", STAT_FLOAT, float, (int32)CStats::MaximumJumpDistance, 0);
	STAT_LINE("MXCARJM", STAT_FLOAT, float, (int32)CStats::MaximumJumpHeight, 0);
	STAT_LINE("MXFLIP", STAT_INT, int32, CStats::MaximumJumpFlips, 0);
	STAT_LINE("MXJUMP", STAT_DEGREES, int32, CStats::MaximumJumpSpins, 0);
	STAT_LINE_TEXT("BSTSTU", 0);
	switch (CStats::BestStuntJump) {
	case 1: STAT_LINE_RIGHT("INSTUN"); break;
	case 2: STAT_LINE_RIGHT("PRINST"); break;
	case 3: STAT_LINE_RIGHT("DBINST"); break;
	case 4: STAT_LINE_RIGHT("DBPINS"); break;
	case 5: STAT_LINE_RIGHT("TRINST"); break;
	case 6: STAT_LINE_RIGHT("PRTRST"); break;
	case 7: STAT_LINE_RIGHT("QUINST"); break;
	case 8: STAT_LINE_RIGHT("PQUINS"); break;
	default: STAT_LINE_RIGHT("NOSTUC"); break;
	}

	STAT_LINE_OF("NOUNIF", int32, CStats::NumberOfUniqueJumpsFound, CStats::TotalNumberOfUniqueJumps);
	STAT_LINE("ST_WHEE", STAT_INT, int32, CStats::LongestWheelie, 0);
	STAT_LINE("ST_WHED", STAT_FLOAT, float, CStats::LongestWheelieDist, 0);
	STAT_LINE("ST_STOP", STAT_INT, int32, CStats::LongestStoppie, 0);
	STAT_LINE("ST_STOD", STAT_FLOAT, float, CStats::LongestStoppieDist, 0);
	STAT_LINE("ST_FAPD", STAT_FLOAT, float, CStats::LongestFacePlantDist, 0);
	STAT_LINE("ST_2WHE", STAT_INT, int32, CStats::Longest2Wheel, 0);
	STAT_LINE("ST_2WHD", STAT_FLOAT, float, CStats::Longest2WheelDist, 0);
	if (CStats::LoanSharks > 0.0f) {
		STAT_LINE("ST_LOAN", STAT_INT, int32, (int32)CStats::LoanSharks, 0);
	}
	if (CStats::CriminalsCaught > 0) {
		STAT_LINE("FEST_CC", STAT_INT, int32, CStats::CriminalsCaught, 0);
	}
	if (CStats::HighestLevelVigilanteMission > 0) {
		STAT_LINE("FEST_HV", STAT_INT, int32, CStats::HighestLevelVigilanteMission, 0);
	}
	if (CStats::PassengersDroppedOffWithTaxi > 0) {
		STAT_LINE("PASDRO", STAT_INT, int32, CStats::PassengersDroppedOffWithTaxi, 0);
	}
	if (CStats::MoneyMadeWithTaxi > 0) {
		STAT_LINE("MONTAX", STAT_MONEY, float, CStats::MoneyMadeWithTaxi, 0);
	}
	if (CStats::LivesSavedWithAmbulance > 0) {
		STAT_LINE("FEST_LS", STAT_INT, int32, CStats::LivesSavedWithAmbulance, 0);
	}
	if (CStats::HighestLevelAmbulanceMission > 0) {
		STAT_LINE("FEST_HA", STAT_INT, int32, CStats::HighestLevelAmbulanceMission, 0);
	}
	if (CStats::FiresExtinguished > 0) {
		STAT_LINE("FEST_FE", STAT_INT, int32, CStats::FiresExtinguished, 0);
	}
	if (CStats::HighestLevelFireMission > 0) {
		STAT_LINE("FIRELVL", STAT_INT, int32, CStats::HighestLevelFireMission, 0);
	}
	if (CStats::CarsSold > 0) {
		STAT_LINE("CARSLD", STAT_INT, int32, CStats::CarsSold, 0);
	}
	if (CStats::MoneyMadeWithCarSales > 0) {
		STAT_LINE("MONCAR", STAT_MONEY, float, CStats::MoneyMadeWithCarSales, 0);
	}
	if (CStats::BikesSold > 0) {
		STAT_LINE("BIKESLD", STAT_INT, int32, CStats::BikesSold, 0);
	}
	if (CStats::MoneyMadeWithBikeSales > 0) {
		STAT_LINE("MONBIKE", STAT_MONEY, float, CStats::MoneyMadeWithBikeSales, 0);
	}
	if (CStats::NumberOfExportedCars > 0) {
		STAT_LINE_OF("CARSEXP", int32, CStats::NumberOfExportedCars, CStats::TotalNumberOfCarsForExport);
	}
	if (CStats::HighestLevelSlashTV > 0) {
		STAT_LINE("SLTVLVL", STAT_INT, int32, CStats::HighestLevelSlashTV, 0);
	}
	if (CStats::MoneyEarnedWithSlashTV > 0) {
		STAT_LINE("SLTVMON", STAT_MONEY, float, CStats::MoneyEarnedWithSlashTV, 0);
	}
	if (CStats::TotalKillsOnSlashTV > 0) {
		STAT_LINE("SLTVKIL", STAT_INT, int32, CStats::TotalKillsOnSlashTV, 0);
	}
	if (CStats::MoneyMadeWithTrash > 0) {
		STAT_LINE("MONTRS", STAT_MONEY, float, CStats::MoneyMadeWithTrash, 0);
	}
	if (CStats::GuardianAngelMissionsPassed > 0) {
		STAT_LINE("GDAMSP", STAT_INT, int32, CStats::GuardianAngelMissionsPassed, 0);
	}
	if (CStats::HighestGaurdianAngelJusticeDished > 0) {
		STAT_LINE("HGAJD", STAT_INT, int32, CStats::HighestGaurdianAngelJusticeDished, 0);
	}
	if (CStats::GuardianAngelHighestLevelInd > 0 || CStats::GuardianAngelHighestLevelCom > 0 ||
		CStats::GuardianAngelHighestLevelSub > 0) {
		STAT_LINE_TEXT("GDA_HL", 0);
	}
	if (CStats::GuardianAngelHighestLevelInd > 0) {
		STAT_LINE("IND_ZON", STAT_INT, int32, CStats::GuardianAngelHighestLevelInd, 4);
	}
	if (CStats::GuardianAngelHighestLevelCom > 0) {
		STAT_LINE("COM_ZON", STAT_INT, int32, CStats::GuardianAngelHighestLevelCom, 4);
	}
	if (CStats::GuardianAngelHighestLevelSub > 0) {
		STAT_LINE("SUB_ZON", STAT_INT, int32, CStats::GuardianAngelHighestLevelSub, 4);
	}
	if (CStats::MostTimeLeftTrainRace > 0) {
		STAT_LINE_TIME("FSTTRT", CStats::ConvertToMins(CStats::MostTimeLeftTrainRace),
			CStats::ConvertToSecs(CStats::MostTimeLeftTrainRace), 0);
	}
	if (CStats::BestHeliRacePosition != INT_MAX) {
		STAT_LINE("BHLPOS", STAT_INT, int32, CStats::BestHeliRacePosition, 0);
	}
	STAT_LINE("TMSOUT", STAT_INT, int32, CStats::OutfitChanges, 0);

	shown = false;
	for (int i = 0; i < CStats::TOTAL_BANDIT_RACES; i++) {
		if (CStats::BestBanditPositions[i] != INT_MAX) {
			if (!shown) {
				STAT_LINE_TEXT("BNDRACE", 0);
				shown = true;
			}
			sprintf(name, "BNDRAC%d", i);
			STAT_LINE_TEXT(name, 2);
			STAT_LINE("DBIKEBP", STAT_INT, int32, CStats::BestBanditPositions[i], 4);
			STAT_LINE_TIME("DBIKEFL", CStats::ConvertToMins(CStats::BestBanditLapTimes[i]),
				CStats::ConvertToSecs(CStats::BestBanditLapTimes[i]), 4);
		}
	}
	for (int i = 0; i < CStats::TOTAL_STREET_RACES; i++) {
		if (CStats::BestStreetRacePositions[i] != INT_MAX) {
			const char *raceName = "BSRPS_";
			memcpy(name, raceName, 7);
			name[5] = i + '0';
			STAT_LINE_TEXT(name, 0);
			STAT_LINE("DBIKEBP", STAT_INT, int32, CStats::BestStreetRacePositions[i], 2);
			STAT_LINE_TIME("DBIKEFL", CStats::ConvertToMins(CStats::FastestStreetRaceLapTimes[i]),
				CStats::ConvertToSecs(CStats::FastestStreetRaceLapTimes[i]), 2);
			STAT_LINE_TIME("DBIKEFT", CStats::ConvertToMins(CStats::FastestStreetRaceTimes[i]),
				CStats::ConvertToSecs(CStats::FastestStreetRaceTimes[i]), 2);
		}
	}
	shown = false;
	dirtBikeShown = false;
	for (int i = 0; i < CStats::TOTAL_DIRTBIKE_TRACKS; i++) {
		if (CStats::FastestDirtBikeLapTimes[i] != 0) {
			if (!shown) {
				STAT_LINE_TEXT("DBIKEHE", 0);
				shown = true;
				dirtBikeShown = true;
			}
			sprintf(name, "DBIKE%d", i);
			STAT_LINE_TEXT(name, 2);
			STAT_LINE_TIME("DBIKEFL", CStats::ConvertToMins(CStats::FastestDirtBikeLapTimes[i]),
				CStats::ConvertToSecs(CStats::FastestDirtBikeLapTimes[i]), 4);
			STAT_LINE_TIME("DBIKEFT", CStats::ConvertToMins(CStats::FastestDirtBikeTimes[i]),
				CStats::ConvertToSecs(CStats::FastestDirtBikeTimes[i]), 4);
		}
	}
	if (CStats::MostDirtBikeAir > 0 && dirtBikeShown) {
		STAT_LINE("DBIKEAI", STAT_INT, int32, CStats::MostDirtBikeAir, 2);
	}
	if (CStats::BestTimeGoGoFaggio > 0) {
		STAT_LINE_TIME("FEST_GO", CStats::ConvertToMins(CStats::BestTimeGoGoFaggio / 1000),
			CStats::ConvertToSecs(CStats::BestTimeGoGoFaggio / 1000), 0);
	}
	if (CStats::MovieStunts > 0.0f) {
		STAT_LINE_OF("ST_MOVI", int32, (int32)CStats::MovieStunts, 0);
	}
	if (CStats::PhotosTaken > 0) {
		STAT_LINE("ST_PHOT", STAT_INT, int32, CStats::PhotosTaken, 0);
	}
	if (CStats::PizzasDelivered > 0.0f) {
		STAT_LINE("ST_PIZZ", STAT_INT, int32, (int32)CStats::PizzasDelivered, 0);
	}
	if (CStats::NoodlesDelivered > 0.0f) {
		STAT_LINE("ST_NOOD", STAT_INT, int32, (int32)CStats::NoodlesDelivered, 0);
	}
	if (CStats::MoneyMadeFromTourist > 0.0f) {
		STAT_LINE("MO_TOUR", STAT_MONEY, float, CStats::MoneyMadeFromTourist, 0);
	}
	if (CStats::TouristsTakenToSpot > 0.0f) {
		STAT_LINE("TA_TOUR", STAT_INT, int32, (int32)CStats::TouristsTakenToSpot, 0);
	}
	if (CStats::GarbagePickups > 0.0f) {
		STAT_LINE("ST_GARB", STAT_INT, int32, (int32)CStats::GarbagePickups, 0);
	}
	if (CStats::IceCreamSold > 0.0f) {
		STAT_LINE("ST_ICEC", STAT_INT, int32, (int32)CStats::IceCreamSold, 0);
	}
	if (CStats::HighestScores[1] != 0) {
		STAT_LINE("STHC_02", STAT_INT, int32, CStats::HighestScores[1], 0);
	}
	if (CStats::FastestTimes[0] != 0) {
		STAT_LINE_TIME("STFT_01", CStats::ConvertToMins(CStats::FastestTimes[0]),
			CStats::ConvertToSecs(CStats::FastestTimes[0]), 0);
	}
	if (CStats::FastestTimes[1] != 0) {
		STAT_LINE_TIME("STFT_02", CStats::ConvertToMins(CStats::FastestTimes[1]),
			CStats::ConvertToSecs(CStats::FastestTimes[1]), 0);
	}
	if (CStats::FastestTimes[2] != 0) {
		STAT_LINE_TIME("STFT_03", CStats::ConvertToMins(CStats::FastestTimes[2]),
			CStats::ConvertToSecs(CStats::FastestTimes[2]), 0);
	}
	if (CStats::FastestTimes[3] != 0) {
		STAT_LINE_TIME("STFT_04", CStats::ConvertToMins(CStats::FastestTimes[3]),
			CStats::ConvertToSecs(CStats::FastestTimes[3]), 0);
	}
	if (CStats::FastestTimes[4] != 0) {
		STAT_LINE_TIME("STFT_05", CStats::ConvertToMins(CStats::FastestTimes[4]),
			CStats::ConvertToSecs(CStats::FastestTimes[4]), 0);
	}
	if (CStats::FastestTimes[5] != 0) {
		STAT_LINE_TIME("STFT_06", CStats::ConvertToMins(CStats::FastestTimes[5]),
			CStats::ConvertToSecs(CStats::FastestTimes[5]), 0);
	}
	if (CStats::FastestTimes[6] != 0) {
		STAT_LINE_TIME("STFT_07", CStats::ConvertToMins(CStats::FastestTimes[6]),
			CStats::ConvertToSecs(CStats::FastestTimes[6]), 0);
	}
	if (CStats::FastestTimes[7] != 0) {
		STAT_LINE_TIME("STFT_08", CStats::ConvertToMins(CStats::FastestTimes[7]),
			CStats::ConvertToSecs(CStats::FastestTimes[7]), 0);
	}
	if (CStats::FastestTimes[8] != 0) {
		STAT_LINE_TIME("STFT_09", CStats::ConvertToMins(CStats::FastestTimes[8]),
			CStats::ConvertToSecs(CStats::FastestTimes[8]), 0);
	}
	if (CStats::FastestTimes[9] != 0) {
		STAT_LINE_TIME("STFT_10", CStats::ConvertToMins(CStats::FastestTimes[9]),
			CStats::ConvertToSecs(CStats::FastestTimes[9]), 0);
	}
	if (CStats::FastestTimes[10] != 0) {
		STAT_LINE_TIME("STFT_11", CStats::ConvertToMins(CStats::FastestTimes[10]),
			CStats::ConvertToSecs(CStats::FastestTimes[10]), 0);
	}
	if (CStats::FastestTimes[11] != 0) {
		STAT_LINE_TIME("STFT_12", CStats::ConvertToMins(CStats::FastestTimes[11]),
			CStats::ConvertToSecs(CStats::FastestTimes[11]), 0);
	}
	if (CStats::FastestTimes[12] != 0) {
		STAT_LINE_TIME("STFT_13", CStats::ConvertToMins(CStats::FastestTimes[12]),
			CStats::ConvertToSecs(CStats::FastestTimes[12]), 0);
	}
	if (CStats::FastestTimes[13] != 0) {
		STAT_LINE_TIME("STFT_14", CStats::ConvertToMins(CStats::FastestTimes[13]),
			CStats::ConvertToSecs(CStats::FastestTimes[13]), 0);
	}
	if (CStats::FastestTimes[14] != 0) {
		STAT_LINE_TIME("STFT_15", CStats::ConvertToMins(CStats::FastestTimes[14]),
			CStats::ConvertToSecs(CStats::FastestTimes[14]), 0);
	}
	if (CStats::FastestTimes[15] != 0) {
		STAT_LINE_TIME("STFT_16", CStats::ConvertToMins(CStats::FastestTimes[15]),
			CStats::ConvertToSecs(CStats::FastestTimes[15]), 0);
	}
	if (CStats::FastestTimes[16] != 0) {
		STAT_LINE_TIME("STFT_17", CStats::ConvertToMins(CStats::FastestTimes[16]),
			CStats::ConvertToSecs(CStats::FastestTimes[16]), 0);
	}
	if (CStats::FastestTimes[17] != 0) {
		STAT_LINE_TIME("STFT_18", CStats::ConvertToMins(CStats::FastestTimes[17]),
			CStats::ConvertToSecs(CStats::FastestTimes[17]), 0);
	}
	if (CStats::FastestTimes[18] != 0) {
		STAT_LINE_TIME("STFT_19", CStats::ConvertToMins(CStats::FastestTimes[18]),
			CStats::ConvertToSecs(CStats::FastestTimes[18]), 0);
	}
	if (CStats::FastestTimes[19] != 0) {
		STAT_LINE_TIME("STFT_20", CStats::ConvertToMins(CStats::FastestTimes[19]),
			CStats::ConvertToSecs(CStats::FastestTimes[19]), 0);
	}
	if (CStats::FastestTimes[22] != 0) {
		STAT_LINE_TIME("STFT_23", CStats::ConvertToMins(CStats::FastestTimes[22]),
			CStats::ConvertToSecs(CStats::FastestTimes[22]), 0);
	}
	if (CStats::HighestScores[0] != 0) {
		STAT_LINE("STHC_01", STAT_INT, int32, CStats::HighestScores[0], 0);
	}
	if (CStats::HighestScores[3] != 0) {
		STAT_LINE("STHC_04", STAT_INT, int32, CStats::HighestScores[3], 0);
	}
	if (CStats::HighestScores[2] != 0) {
		STAT_LINE("STHC_03", STAT_INT, int32, CStats::HighestScores[2], 0);
	}
	if (CStats::BestPositions[0] != INT_MAX) {
		STAT_LINE("STHC_05", STAT_INT, int32, CStats::BestPositions[0], 0);
	}
	if (CStats::FastestTimes[20] != 0) {
		STAT_LINE_TIME("STFT_21", CStats::ConvertToMins(CStats::FastestTimes[20]),
			CStats::ConvertToSecs(CStats::FastestTimes[20]), 0);
	}
	if (CStats::FastestTimes[21] != 0) {
		STAT_LINE("STFT_22", STAT_FLOAT, float, CStats::FastestTimes[21] / 1000, 0);
	}
	if (CStats::TopShootingRangeScore > 0.0f) {
		STAT_LINE("TOP_SHO", STAT_INT, int32, (int32)CStats::TopShootingRangeScore, 0);
	}
	if (CStats::ShootingRank > 0.0f) {
		STAT_LINE("SHO_RAN", STAT_INT, int32, (int32)CStats::ShootingRank, 0);
	}
	if (CStats::TopScrapyardScore > 0.0f) {
		STAT_LINE("SC_SCRA", STAT_INT, int32, (int32)CStats::TopScrapyardScore, 0);
	}
	if (CStats::Top9mmScore > 0.0f) {
		STAT_LINE("SC_9MM", STAT_INT, int32, (int32)CStats::Top9mmScore, 0);
	}
	if (CStats::TopScooterScore > 0.0f) {
		STAT_LINE("SC_SCOO", STAT_INT, int32, (int32)CStats::TopScooterScore, 0);
	}
	if (CStats::TopWichitaScore > 0.0f) {
		STAT_LINE("SC_WICH", STAT_INT, int32, (int32)CStats::TopWichitaScore, 0);
	}
	if (CGame::nastyGame) {
		if (CStats::MaxSecondsOnCarnageLeft > 0) {
			STAT_LINE_TIME("FEST_CN", CStats::ConvertToMins(CStats::MaxSecondsOnCarnageLeft),
				CStats::ConvertToSecs(CStats::MaxSecondsOnCarnageLeft), 0);
		}
	}
	if (CGame::nastyGame) {
		if (CStats::MaxKillsOnRcTriad > 0) {
			STAT_LINE("FEST_TR", STAT_INT, int32, CStats::MaxKillsOnRcTriad, 0);
		}
	}
	if (CStats::BloodRingKills > 0) {
		STAT_LINE("ST_BRK", STAT_INT, int32, CStats::BloodRingKills, 0);
	}
	if (CStats::BloodRingTime > 0) {
		STAT_LINE("ST_LTBR", STAT_INT, int32, CStats::BloodRingTime, 0);
	}
	STAT_LINE("ST_DRWN", STAT_INT, int32, CStats::TimesDrowned, 0);
	if (CStats::SeagullsKilled > 0) {
		STAT_LINE("SEAGULL", STAT_INT, int32, CStats::SeagullsKilled, 0);
	}

	if (!CStats::PopulateFavoriteRadioStationList()) {
		if (counter == line) {
			switch (CStats::FindMostFavoriteRadioStation()) {
			case 0: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM0", 0); break;
			case 1: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM1", 0); break;
			case 2: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM2", 0); break;
			case 3: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM3", 0); break;
			case 4: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM4", 0); break;
			case 5: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM5", 0); break;
			case 6: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM6", 0); break;
			case 7: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM7", 0); break;
			case 8: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM8", 0); break;
			case 9:
			default: BuildStatLineTextLeftRight("FST_MFR", "FEA_FM9", 0); break;
			}
			return 0;
		}
		counter++;
		if (counter == line) {
			switch (CStats::FindLeastFavoriteRadioStation()) {
			case 0: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM0", 0); break;
			case 1: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM1", 0); break;
			case 2: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM2", 0); break;
			case 3: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM3", 0); break;
			case 4: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM4", 0); break;
			case 5: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM5", 0); break;
			case 6: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM6", 0); break;
			case 7: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM7", 0); break;
			case 8: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM8", 0); break;
			case 9:
			default: BuildStatLineTextLeftRight("FST_LFR", "FEA_FM9", 0); break;
			}
			return 0;
		}
		counter++;
	}

	STAT_LINE("SPRAYIN", STAT_INT, int32, CStats::Sprayings, 0);
	STAT_LINE("ST_WEAP", STAT_MONEY, float, CStats::WeaponBudget, 0);
	STAT_LINE("ST_AUTO", STAT_MONEY, float, CStats::AutoPaintingBudget, 0);
	STAT_LINE("ST_DAMA", STAT_MONEY, float, CStats::PropertyDestroyed, 0);
	if (CStats::NumPropertyOwned > 0) {
		STAT_LINE("PROPOWN", STAT_INT, int32, CStats::NumPropertyOwned, 0);
		if (CStats::PropertyOwned[0]) {
			STAT_LINE_RIGHT("STPR_1");
		}
		if (CStats::PropertyOwned[1]) {
			STAT_LINE_RIGHT("STPR_2");
		}
		if (CStats::PropertyOwned[2]) {
			STAT_LINE_RIGHT("STPR_3");
		}
		if (CStats::PropertyOwned[3]) {
			STAT_LINE_RIGHT("STPR_4");
		}
		if (CStats::PropertyOwned[4]) {
			STAT_LINE_RIGHT("STPR_5");
		}
		if (CStats::PropertyOwned[5]) {
			STAT_LINE_RIGHT("STPR_6");
		}
		if (CStats::PropertyOwned[6]) {
			STAT_LINE_RIGHT("STPR_7");
		}
		if (CStats::PropertyOwned[7]) {
			STAT_LINE_RIGHT("STPR_8");
		}
		if (CStats::PropertyOwned[8]) {
			STAT_LINE_RIGHT("STPR_9");
		}
		if (CStats::PropertyOwned[9]) {
			STAT_LINE_RIGHT("STPR_10");
		}
		if (CStats::PropertyOwned[10]) {
			STAT_LINE_RIGHT("STPR_11");
		}
		if (CStats::PropertyOwned[11]) {
			STAT_LINE_RIGHT("STPR_12");
		}
		if (CStats::PropertyOwned[12]) {
			STAT_LINE_RIGHT("STPR_13");
		}
		if (CStats::PropertyOwned[13]) {
			STAT_LINE_RIGHT("STPR_14");
		}
		if (CStats::PropertyOwned[14]) {
			STAT_LINE_RIGHT("STPR_15");
		}
	}
	if (counter == line) {
		BuildStatLineTextLeftRight("CHASE", CStats::FindChaseString(CStats::HighestChaseValue), 0);
		return 0;
	}
	counter++;

	shown = false;
	for (int i = 0; i < CStats::NUM_COSTUMES; i++) {
		if (CStats::UnlockedCostumes >> i & 1) {
			if (!shown) {
				STAT_LINE_TEXT("OUTFITS", 0);
				shown = true;
			}
			sprintf(name, "OUTF_%02i", i);
			STAT_LINE_TEXT(name, 4);
		}
	}
	return counter;
}

void
CMenuManager::BuildStatLine(const char *text, void *stat, int32 type, void *stat2, int32 isTime, int32 spaces)
{
	if (text == nil)
		return;

	gStatString[0] = '\0';
	if (isTime == 1) {
		int32 minutes = *(int32 *)stat;
		int32 seconds = *(int32 *)stat2;
		if (seconds < 10)
			sprintf(gStatString, " %d:0%d", minutes, seconds);
		else
			sprintf(gStatString, " %d:%d", minutes, seconds);
	} else if (stat2) {
		switch (type) {
		case STAT_INT: {
			int32 value = *(int32 *)stat;
			int32 value2 = *(int32 *)stat2;
			sprintf(gStatString, "  %d %s %d", value, UnicodeToAnsi(TheText.Get("FEST_OO")), value2);
			break;
		}
		case STAT_FLOAT: {
			float value = *(float *)stat;
			float value2 = *(float *)stat2;
			sprintf(gStatString, "  %.2f %s %.2f", value, UnicodeToAnsi(TheText.Get("FEST_OO")), value2);
			break;
		}
		case STAT_PERCENT: {
			int32 value = *(int32 *)stat;
			int32 value2 = *(int32 *)stat2;
			sprintf(gStatString, "  %d%% %s $d%%", value, UnicodeToAnsi(TheText.Get("FEST_OO")), value2);
			break;
		}
		case STAT_DEGREES: {
			int32 value = *(int32 *)stat;
			int32 value2 = *(int32 *)stat2;
			sprintf(gStatString, "  %d\xdb %s %d\xdb", value, UnicodeToAnsi(TheText.Get("FEST_OO")), value2);
			break;
		}
		case STAT_MONEY: {
			float value = *(float *)stat;
			float value2 = *(float *)stat2;
			sprintf(gStatString, "  $%.2f %s $%.2f", value, UnicodeToAscii(TheText.Get("FEST_OO")), value2);
			break;
		}
		}
	} else if (stat) {
		switch (type) {
		case STAT_INT: sprintf(gStatString, "%d", *(int32 *)stat); break;
		case STAT_FLOAT: sprintf(gStatString, "%.2f", *(float *)stat); break;
		case STAT_PERCENT: sprintf(gStatString, "%d%%", *(int32 *)stat); break;
		case STAT_DEGREES: sprintf(gStatString, "%d\xdb", *(int32 *)stat); break;
		case STAT_MONEY: sprintf(gStatString, "$%.2f", *(float *)stat); break;
		}
	}

	if (spaces > 0 && spaces < 256) {
		uint16 indent[256];
		uint16 space[2];
		indent[0] = 0;
		AsciiToUnicode(" ", space);
		for (int i = 1; i < spaces; i++)
			UnicodeStrcat(indent, space);
		UnicodeStrcpy(gUString, indent);
		UnicodeStrcat(gUString, TheText.Get(text));
		FrontEndMenuManager.FilterOutColorMarkersFromString(gUString);
		AsciiToUnicode(gStatString, gUString2);
	} else {
		UnicodeStrcpy(gUString, TheText.Get(text));
		FrontEndMenuManager.FilterOutColorMarkersFromString(gUString);
		AsciiToUnicode(gStatString, gUString2);
	}
}

void
CMenuManager::BuildStatLineTextLeftRight(const char *left, const char *right, int32 spaces)
{
	if (left == nil || right == nil)
		return;

	gUString2[0] = 0;
	UnicodeStrcpy(gUString2, TheText.Get(right));

	if (spaces > 0 && spaces < 256) {
		uint16 indent[256];
		uint16 space[2];
		indent[0] = 0;
		AsciiToUnicode(" ", space);
		for (int i = 1; i < spaces; i++)
			UnicodeStrcat(indent, space);
		UnicodeStrcpy(gUString, indent);
		UnicodeStrcat(gUString, TheText.Get(left));
		FrontEndMenuManager.FilterOutColorMarkersFromString(gUString);
	} else {
		UnicodeStrcpy(gUString, TheText.Get(left));
		FrontEndMenuManager.FilterOutColorMarkersFromString(gUString);
	}
}

void
CStats::SaveStats(uint8 *buffer, uint32 *size)
{
	uint8 *buf;
	CheckPointReachedSuccessfully();
	// The original has the final value (897) and two loops without effect: the sum of all entries, reduced by the
	// compiler
	uint32 total = 842;
	for (int i = 0; i < TOTAL_PROPERTIES; i++)
		total += sizeof(PropertyOwned[i]);
	for (int i = 0; i < NUM_RADIOS; i++)
		total += sizeof(FavoriteRadioStationList[i]);
	*size = total;
	buf = buffer;

	CopyToBuf(buf, PeopleKilledByPlayer);
	CopyToBuf(buf, PeopleKilledByOthers);
	CopyToBuf(buf, CarsExploded);
	CopyToBuf(buf, BoatsExploded);
	CopyToBuf(buf, TyresPopped);
	CopyToBuf(buf, RoundsFiredByPlayer);
	CopyToBuf(buf, PedsKilledOfThisType);
	CopyToBuf(buf, HelisDestroyed);
	CopyToBuf(buf, ProgressMade);
	CopyToBuf(buf, TotalProgressInGame);
	CopyToBuf(buf, KgsOfExplosivesUsed);
	CopyToBuf(buf, BulletsThatHit);
	CopyToBuf(buf, CarsCrushed);
	CopyToBuf(buf, HeadsPopped);
	CopyToBuf(buf, WantedStarsAttained);
	CopyToBuf(buf, WantedStarsEvaded);
	CopyToBuf(buf, TimesArrested);
	CopyToBuf(buf, TimesDied);
	CopyToBuf(buf, DaysPassed);
	CopyToBuf(buf, SafeHouseVisits);
	CopyToBuf(buf, Sprayings);
	CopyToBuf(buf, MaximumJumpDistance);
	CopyToBuf(buf, MaximumJumpHeight);
	CopyToBuf(buf, MaximumJumpFlips);
	CopyToBuf(buf, MaximumJumpSpins);
	CopyToBuf(buf, BestStuntJump);
	CopyToBuf(buf, NumberOfUniqueJumpsFound);
	CopyToBuf(buf, TotalNumberOfUniqueJumps);
	CopyToBuf(buf, MissionsGiven);
	CopyToBuf(buf, PassengersDroppedOffWithTaxi);
	CopyToBuf(buf, MoneyMadeWithTaxi);
	CopyToBuf(buf, IndustrialPassed);
	CopyToBuf(buf, CommercialPassed);
	CopyToBuf(buf, SuburbanPassed);
	CopyToBuf(buf, PamphletMissionPassed);
	CopyToBuf(buf, NoMoreHurricanes);
	CopyToBuf(buf, DistanceTravelledOnFoot);
	CopyToBuf(buf, DistanceTravelledByCar);
	CopyToBuf(buf, DistanceTravelledByBike);
	CopyToBuf(buf, DistanceTravelledByBoat);
	CopyToBuf(buf, DistanceTravelledByPlane);
	CopyToBuf(buf, LivesSavedWithAmbulance);
	CopyToBuf(buf, CriminalsCaught);
	CopyToBuf(buf, FiresExtinguished);
	CopyToBuf(buf, HighestLevelVigilanteMission);
	CopyToBuf(buf, HighestLevelAmbulanceMission);
	CopyToBuf(buf, HighestLevelFireMission);
	CopyToBuf(buf, PhotosTaken);
	CopyToBuf(buf, NumberKillFrenziesPassed);
	CopyToBuf(buf, MaxSecondsOnCarnageLeft);
	CopyToBuf(buf, MaxKillsOnRcTriad);
	CopyToBuf(buf, TotalNumberKillFrenzies);
	CopyToBuf(buf, TotalNumberMissions);
	CopyToBuf(buf, TimesDrowned);
	CopyToBuf(buf, SeagullsKilled);
	CopyToBuf(buf, WeaponBudget);
	CopyToBuf(buf, LoanSharks);
	CopyToBuf(buf, MovieStunts);
	CopyToBuf(buf, PizzasDelivered);
	CopyToBuf(buf, NoodlesDelivered);
	CopyToBuf(buf, MoneyMadeFromTourist);
	CopyToBuf(buf, TouristsTakenToSpot);
	CopyToBuf(buf, GarbagePickups);
	CopyToBuf(buf, IceCreamSold);
	CopyToBuf(buf, TopShootingRangeScore);
	CopyToBuf(buf, ShootingRank);
	CopyToBuf(buf, TopScrapyardScore);
	CopyToBuf(buf, Top9mmScore);
	CopyToBuf(buf, TopScooterScore);
	CopyToBuf(buf, TopWichitaScore);
	CopyToBuf(buf, LongestWheelie);
	CopyToBuf(buf, LongestStoppie);
	CopyToBuf(buf, Longest2Wheel);
	CopyToBuf(buf, LongestWheelieDist);
	CopyToBuf(buf, LongestStoppieDist);
	CopyToBuf(buf, Longest2WheelDist);
	CopyToBuf(buf, LongestFacePlantDist);
	CopyToBuf(buf, AutoPaintingBudget);
	CopyToBuf(buf, PropertyDestroyed);
	CopyToBuf(buf, NumPropertyOwned);
	CopyToBuf(buf, UnlockedCostumes);
	CopyToBuf(buf, BloodRingKills);
	CopyToBuf(buf, BloodRingTime);
	for (int i = 0; i < TOTAL_PROPERTIES; i++)
		CopyToBuf(buf, PropertyOwned[i]);
	CopyToBuf(buf, HighestChaseValue);
	CopyToBuf(buf, FastestTimes);
	CopyToBuf(buf, HighestScores);
	CopyToBuf(buf, BestPositions);
	CopyToBuf(buf, KillsSinceLastCheckpoint);
	CopyToBuf(buf, TotalLegitimateKills);
	CopyToBuf(buf, LastMissionPassedName);
	CopyToBuf(buf, CheatedCount);
	CopyToBuf(buf, CarsSold);
	CopyToBuf(buf, MoneyMadeWithCarSales);
	CopyToBuf(buf, BikesSold);
	CopyToBuf(buf, MoneyMadeWithBikeSales);
	CopyToBuf(buf, NumberOfExportedCars);
	CopyToBuf(buf, TotalNumberOfCarsForExport);
	CopyToBuf(buf, HighestLevelSlashTV);
	CopyToBuf(buf, MoneyEarnedWithSlashTV);
	CopyToBuf(buf, TotalKillsOnSlashTV);
	CopyToBuf(buf, PackagesSmuggled);
	CopyToBuf(buf, SmugglersWasted);
	CopyToBuf(buf, FastestSmugglingTime);
	CopyToBuf(buf, MoneyMadeInCoach);
	CopyToBuf(buf, MoneyMadeWithTrash);
	CopyToBuf(buf, HitmenKilled);
	CopyToBuf(buf, HighestGaurdianAngelJusticeDished);
	CopyToBuf(buf, GuardianAngelMissionsPassed);
	CopyToBuf(buf, GuardianAngelHighestLevelInd);
	CopyToBuf(buf, GuardianAngelHighestLevelCom);
	CopyToBuf(buf, GuardianAngelHighestLevelSub);
	CopyToBuf(buf, MostTimeLeftTrainRace);
	CopyToBuf(buf, BestTimeGoGoFaggio);
	CopyToBuf(buf, HighestTrainCashEarned);
	CopyToBuf(buf, MostDirtBikeAir);
	CopyToBuf(buf, FastestHeliRaceTime);
	CopyToBuf(buf, BestHeliRacePosition);
	CopyToBuf(buf, OutfitChanges);
	CopyToBuf(buf, BestBanditLapTimes);
	CopyToBuf(buf, BestBanditPositions);
	CopyToBuf(buf, BestStreetRacePositions);
	CopyToBuf(buf, FastestStreetRaceLapTimes);
	CopyToBuf(buf, FastestStreetRaceTimes);
	CopyToBuf(buf, FastestDirtBikeLapTimes);
	CopyToBuf(buf, FastestDirtBikeTimes);
	PopulateFavoriteRadioStationList();
	for (int i = 0; i < NUM_RADIOS; i++)
		CopyToBuf(buf, FavoriteRadioStationList[i]);
}

void
CStats::LoadStats(uint8 *buf, uint32 size)
{
	CopyFromBuf(buf, PeopleKilledByPlayer);
	CopyFromBuf(buf, PeopleKilledByOthers);
	CopyFromBuf(buf, CarsExploded);
	CopyFromBuf(buf, BoatsExploded);
	CopyFromBuf(buf, TyresPopped);
	CopyFromBuf(buf, RoundsFiredByPlayer);
	CopyFromBuf(buf, PedsKilledOfThisType);
	CopyFromBuf(buf, HelisDestroyed);
	CopyFromBuf(buf, ProgressMade);
	CopyFromBuf(buf, TotalProgressInGame);
	CopyFromBuf(buf, KgsOfExplosivesUsed);
	CopyFromBuf(buf, BulletsThatHit);
	CopyFromBuf(buf, CarsCrushed);
	CopyFromBuf(buf, HeadsPopped);
	CopyFromBuf(buf, WantedStarsAttained);
	CopyFromBuf(buf, WantedStarsEvaded);
	CopyFromBuf(buf, TimesArrested);
	CopyFromBuf(buf, TimesDied);
	CopyFromBuf(buf, DaysPassed);
	CopyFromBuf(buf, SafeHouseVisits);
	CopyFromBuf(buf, Sprayings);
	CopyFromBuf(buf, MaximumJumpDistance);
	CopyFromBuf(buf, MaximumJumpHeight);
	CopyFromBuf(buf, MaximumJumpFlips);
	CopyFromBuf(buf, MaximumJumpSpins);
	CopyFromBuf(buf, BestStuntJump);
	CopyFromBuf(buf, NumberOfUniqueJumpsFound);
	CopyFromBuf(buf, TotalNumberOfUniqueJumps);
	CopyFromBuf(buf, MissionsGiven);
	CopyFromBuf(buf, PassengersDroppedOffWithTaxi);
	CopyFromBuf(buf, MoneyMadeWithTaxi);
	CopyFromBuf(buf, IndustrialPassed);
	CopyFromBuf(buf, CommercialPassed);
	CopyFromBuf(buf, SuburbanPassed);
	CopyFromBuf(buf, PamphletMissionPassed);
	CopyFromBuf(buf, NoMoreHurricanes);
	CopyFromBuf(buf, DistanceTravelledOnFoot);
	CopyFromBuf(buf, DistanceTravelledByCar);
	CopyFromBuf(buf, DistanceTravelledByBike);
	CopyFromBuf(buf, DistanceTravelledByBoat);
	CopyFromBuf(buf, DistanceTravelledByPlane);
	CopyFromBuf(buf, LivesSavedWithAmbulance);
	CopyFromBuf(buf, CriminalsCaught);
	CopyFromBuf(buf, FiresExtinguished);
	CopyFromBuf(buf, HighestLevelVigilanteMission);
	CopyFromBuf(buf, HighestLevelAmbulanceMission);
	CopyFromBuf(buf, HighestLevelFireMission);
	CopyFromBuf(buf, PhotosTaken);
	CopyFromBuf(buf, NumberKillFrenziesPassed);
	CopyFromBuf(buf, MaxSecondsOnCarnageLeft);
	CopyFromBuf(buf, MaxKillsOnRcTriad);
	CopyFromBuf(buf, TotalNumberKillFrenzies);
	CopyFromBuf(buf, TotalNumberMissions);
	CopyFromBuf(buf, TimesDrowned);
	CopyFromBuf(buf, SeagullsKilled);
	CopyFromBuf(buf, WeaponBudget);
	CopyFromBuf(buf, LoanSharks);
	CopyFromBuf(buf, MovieStunts);
	CopyFromBuf(buf, PizzasDelivered);
	CopyFromBuf(buf, NoodlesDelivered);
	CopyFromBuf(buf, MoneyMadeFromTourist);
	CopyFromBuf(buf, TouristsTakenToSpot);
	CopyFromBuf(buf, GarbagePickups);
	CopyFromBuf(buf, IceCreamSold);
	CopyFromBuf(buf, TopShootingRangeScore);
	CopyFromBuf(buf, ShootingRank);
	CopyFromBuf(buf, TopScrapyardScore);
	CopyFromBuf(buf, Top9mmScore);
	CopyFromBuf(buf, TopScooterScore);
	CopyFromBuf(buf, TopWichitaScore);
	CopyFromBuf(buf, LongestWheelie);
	CopyFromBuf(buf, LongestStoppie);
	CopyFromBuf(buf, Longest2Wheel);
	CopyFromBuf(buf, LongestWheelieDist);
	CopyFromBuf(buf, LongestStoppieDist);
	CopyFromBuf(buf, Longest2WheelDist);
	CopyFromBuf(buf, LongestFacePlantDist);
	CopyFromBuf(buf, AutoPaintingBudget);
	CopyFromBuf(buf, PropertyDestroyed);
	CopyFromBuf(buf, NumPropertyOwned);
	CopyFromBuf(buf, UnlockedCostumes);
	CopyFromBuf(buf, BloodRingKills);
	CopyFromBuf(buf, BloodRingTime);
	for (int i = 0; i < TOTAL_PROPERTIES; i++)
		CopyFromBuf(buf, PropertyOwned[i]);
	CopyFromBuf(buf, HighestChaseValue);
	CopyFromBuf(buf, FastestTimes);
	CopyFromBuf(buf, HighestScores);
	CopyFromBuf(buf, BestPositions);
	CopyFromBuf(buf, KillsSinceLastCheckpoint);
	CopyFromBuf(buf, TotalLegitimateKills);
	CopyFromBuf(buf, LastMissionPassedName);
	CopyFromBuf(buf, CheatedCount);
	CopyFromBuf(buf, CarsSold);
	CopyFromBuf(buf, MoneyMadeWithCarSales);
	CopyFromBuf(buf, BikesSold);
	CopyFromBuf(buf, MoneyMadeWithBikeSales);
	CopyFromBuf(buf, NumberOfExportedCars);
	CopyFromBuf(buf, TotalNumberOfCarsForExport);
	CopyFromBuf(buf, HighestLevelSlashTV);
	CopyFromBuf(buf, MoneyEarnedWithSlashTV);
	CopyFromBuf(buf, TotalKillsOnSlashTV);
	CopyFromBuf(buf, PackagesSmuggled);
	CopyFromBuf(buf, SmugglersWasted);
	CopyFromBuf(buf, FastestSmugglingTime);
	CopyFromBuf(buf, MoneyMadeInCoach);
	CopyFromBuf(buf, MoneyMadeWithTrash);
	CopyFromBuf(buf, HitmenKilled);
	CopyFromBuf(buf, HighestGaurdianAngelJusticeDished);
	CopyFromBuf(buf, GuardianAngelMissionsPassed);
	CopyFromBuf(buf, GuardianAngelHighestLevelInd);
	CopyFromBuf(buf, GuardianAngelHighestLevelCom);
	CopyFromBuf(buf, GuardianAngelHighestLevelSub);
	CopyFromBuf(buf, MostTimeLeftTrainRace);
	CopyFromBuf(buf, BestTimeGoGoFaggio);
	CopyFromBuf(buf, MostDirtBikeAir);
	CopyFromBuf(buf, HighestTrainCashEarned);
	CopyFromBuf(buf, FastestHeliRaceTime);
	CopyFromBuf(buf, BestHeliRacePosition);
	CopyFromBuf(buf, OutfitChanges);
	CopyFromBuf(buf, BestBanditLapTimes);
	CopyFromBuf(buf, BestBanditPositions);
	CopyFromBuf(buf, BestStreetRacePositions);
	CopyFromBuf(buf, FastestStreetRaceLapTimes);
	CopyFromBuf(buf, FastestStreetRaceTimes);
	CopyFromBuf(buf, FastestDirtBikeLapTimes);
	CopyFromBuf(buf, FastestDirtBikeTimes);
	for (int i = 0; i < NUM_RADIOS; i++)
		CopyFromBuf(buf, FavoriteRadioStationList[i]);
}

int32
CStats::ConvertToMins(int32 seconds)
{
	int32 minutes = 0;
	while (seconds >= 60) {
		seconds -= 60;
		minutes++;
	}
	return minutes;
}

int32
CStats::ConvertToSecs(int32 seconds)
{
	while (seconds >= 60)
		seconds -= 60;
	return seconds > -1 ? seconds : -seconds; // Abs() gives other code
}
