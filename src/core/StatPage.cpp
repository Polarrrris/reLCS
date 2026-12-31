#include "stats.h"
#include "statlines.h"
#define INT_MAX 0x7FFFFFFF
#include "timer.h"
#include "game.h"
#include "world.h"
//! MAYBE: a helper of ours, whether the original had one is not known
inline CPlayerInfo *
FindPlayerInfo()
{
	return &CWorld::Players[CWorld::PlayerInFocus];
} // name ours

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
