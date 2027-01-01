// Writing and reading of the saved game. Names from Vice City (save/GenericGameStorage.cpp) and from the tables
#include "illegalcopy.h"
#include "tostring.h"
#include "types.h"
#include "memorycard.h"
#include "genericgamestorage.h"
#include "text.h"
#include "timer.h"
#include "clock.h"
#include "weather.h"
#include "timecycle.h"
#include "camera.h"
#include "pad.h"
#include "radar.h"
#include "mblur.h"
#include "frontend.h"
#include "vehicle.h"
#include "game.h"
#include "stats.h"
#include "world.h"
#include "playerinfo.h"
#include "ped.h"
#include "object.h"
#include "projectileinfo.h"
#include "streaming.h"
#include "worldstream.h"
#include "heap.h"
#include "dmaudio.h"
#include "script.h"
#include "garages.h"
#include "timestep.h"
#ifdef LCS_LIBRW
#include "../extras/settings.h"
#include "../extras/missionretry.h"
#endif

extern "C" {
char *strncat(char *dst, const char *src, size_t n);
int strncmp(const char *, const char *, size_t);
char *strcat(char *, const char *);
}
uint32 EnsureSpaceForBigFile(uint32 size); // 331e10
void RsSetScreenOffset(int32 x, int32 y); // 100448, name ours
class CGameLogic {
public:
	static void PassTime(uint32 time);
};
#include "musicmanager.h"

#define SAVE_BUFFER_SIZE 0x19000 // size of the file

// names of these ours
uint8 *pDataBuffer = nil;
uint8 *pDataSave = nil;  // where the next block is written
uint8 *pDataLoad = nil;  // the block that is read next
uint32 nDataBufferSize = 0;

int32 TimeStartedCountingForFade = 0;
int32 TimeToStayFadedBeforeFadeOut = 1750;
int32 LevelToLoad = 0;
bool b_FoundRecentSavedGameWantToLoad = false;

uint32 CheckSum;
uint16 SlotSaveDate[MAX_SLOTS][SLOT_NAME_LENGTH];
char ValidSaveName[32];
char SaveFileNameJustSaved[32];
int32 Slots[MAX_SLOTS];
uint16 SlotFileName[MAX_SLOTS][SLOT_NAME_LENGTH];
char LoadFileName[LOAD_NAME_LENGTH];
char MostRecentFile[LOAD_NAME_LENGTH];
uint32 RadioStationPosition[10];

struct DataBlock {
	char tag[4];
	uint32 size;
	uint8 data[1];
};

void
GetBufferAddress(uint8 *buffer, uint32 size)
{
	nDataBufferSize = size;
	pDataBuffer = buffer;
	pDataSave = buffer;
	pDataLoad = buffer;
}

uint8 *
GetBuffer()
{
	return pDataBuffer;
}

void
writeDataBlock(const char *tag, const void *data, uint32 size)
{
	if (data == nil || size == 0)
		return;
	uint32 alignedSize = (size + 3) & ~3;
	*pDataSave = tag[0];
	*++pDataSave = tag[1];
	*++pDataSave = tag[2];
	*++pDataSave = tag[3];
	pDataSave++;
	*(uint32 *)pDataSave = size;
	pDataSave += 4;
	memset(pDataSave, 0, alignedSize);
	memcpy(pDataSave, data, size);
	pDataSave += alignedSize;
}

void
checkDataBlock(const char *tag)
{
	DebugPrintf("Checking data block '%s'\n", tag);
	if (strncmp((char *)pDataLoad, tag, 4) != 0)
		DebugPrintf(
			"Failed! Found block marker '%c%c%c%c' instead!\n", pDataLoad[0], pDataLoad[1], pDataLoad[2], pDataLoad[3]);
}

uint32
readDataBlockSize()
{
	return ((DataBlock *)pDataLoad)->size;
}

uint8 *
readDataBlockData()
{
	return ((DataBlock *)pDataLoad)->data;
}

bool
readDataBlock(void *data, uint32 size)
{
	DataBlock *block = (DataBlock *)pDataLoad;
	uint8 *src = block->data;
	if (size < block->size)
		return false;
	memcpy(data, src, block->size);
	pDataLoad += block->size + 8;
	return true;
}

void
skipDataBlock()
{
	pDataLoad += ((((DataBlock *)pDataLoad)->size + 3) & ~3) + 8;
}

void
ClearLoadBuffer()
{
	if (GetBuffer() != nil) {
		cSmallHeap::msInstance.Free(GetBuffer());
		pDataBuffer = nil;
		pDataSave = nil;
		pDataLoad = nil;
		nDataBufferSize = 0;
	}
}

void
SetSaveData(SaveDataType *data)
{
	data->m_nVersion = 3;
	data->m_nLevel = CGame::currLevel;
	data->m_nArea = CGame::currArea;
	data->m_nLanguage = CMenuManager::m_PrefsLanguage;
	data->m_nMillisecondsPerGameMinute = CClock::ms_nMillisecondsPerGameMinute;
	data->m_nLastClockTick = CClock::ms_nLastClockTick;
	data->m_nGameClockHours = CClock::ms_nGameClockHours;
	data->m_nGameClockMinutes = CClock::ms_nGameClockMinutes;
	data->m_nGameClockSeconds = CClock::ms_nGameClockSeconds;
	data->m_nTotalTimePlayed = CTimer::m_snTotalTimePlayedInMilliseconds + CTimer::m_snTimeInMilliseconds;
	data->m_fTimeScale = CTimer::ms_fTimeScale;
	data->m_fTimeStep = CTimer::ms_fTimeStep;
	data->m_fTimeStepNonClipped = CTimer::ms_fTimeStepNonClipped;
	data->m_fTimeStep2 = CTimeStep::ms_fTimeStep;
	data->m_nFrameCounter = CTimer::m_FrameCounter;
	data->m_nOldWeatherType = CWeather::OldWeatherType;
	data->m_nNewWeatherType = CWeather::NewWeatherType;
	data->m_nForcedWeatherType = CWeather::ForcedWeatherType;
	data->m_nWeatherTypeInList = CWeather::WeatherTypeInList;
	data->m_fWeatherInterpolation = CWeather::InterpolationValue;
	data->m_fCameraPosX = TheCamera.GetMatrix().px;
	data->m_fCameraPosY = TheCamera.GetMatrix().py;
	data->m_fCameraPosZ = TheCamera.GetMatrix().pz;
	data->m_fCarZoomIndicator = TheCamera.CarZoomIndicator;
	data->m_fPedZoomIndicator = TheCamera.PedZoomIndicator;
	data->m_nExtraColour = pTimeCycle->m_ExtraColour;
	data->m_bExtraColourOn = pTimeCycle->m_bExtraColourOn;
	data->m_fExtraColourInter = pTimeCycle->m_ExtraColourInter;
	data->m_nBrightness = CMenuManager::m_PrefsBrightness;
	data->m_bShowHud = CMenuManager::m_PrefsShowHud;
	data->m_bShowSubtitles = CMenuManager::m_PrefsShowSubtitles;
	data->m_nRadarMode = CMenuManager::m_PrefsRadarMode;
	data->m_nBlurOn = CMBlur::BlurOn;
	data->m_nScreenOffsetX = CMenuManager::m_PrefsScreenOffsetX;
	data->m_nScreenOffsetY = CMenuManager::m_PrefsScreenOffsetY;
	data->m_bWideScreen = CMenuManager::m_PrefsFogLightEffects != 0;
	data->m_nMusicVolume = CMenuManager::m_PrefsMusicVolume;
	data->m_nSfxVolume = CMenuManager::m_PrefsSfxVolume;
	data->m_nRadioStation = CMenuManager::m_PrefsRadioStation;
	data->unk_8D = CMenuManager::unk_3d8b81;
	data->m_nPadMode = CPad::GetPad(0)->Mode;
	data->m_bInvertLook = CPad::bInvertLook4Pad;
	data->m_bUseVibration = CMenuManager::m_PrefsUseVibration;
	data->m_bAllTaxisHaveNitro = CVehicle::bAllTaxisHaveNitro;
	data->m_bMapTargetSet = CMenuManager::m_bMapTargetSet;
	CVector2D target = CRadar::TargetMarkerPos;
	data->m_vecMapTarget = target;
	data->m_bUserTracks = cUserTracks::Instance()->IsActive();
	data->m_bHasPlayerCheated = CPad::bHasPlayerCheated;
	data->m_date.GetCurrentSystemTimeStamp();
}

void
LoadSaveData(const SaveDataType *data)
{
	CGame::currLevel = (eLevelName)data->m_nLevel;
	CGame::currArea = data->m_nArea;
	CTimer::m_snTotalTimePlayedInMilliseconds = data->m_nTotalTimePlayed;
	CTimer::ms_fTimeScale = data->m_fTimeScale;
	CTimer::ms_fTimeStep = data->m_fTimeStep;
	CTimer::ms_fTimeStepNonClipped = data->m_fTimeStepNonClipped;
	CTimeStep::ms_fTimeStep = data->m_fTimeStep2;
	CTimer::m_FrameCounter = data->m_nFrameCounter;
	CWeather::OldWeatherType = data->m_nOldWeatherType;
	CWeather::NewWeatherType = data->m_nNewWeatherType;
	CWeather::ForcedWeatherType = data->m_nForcedWeatherType;
	CWeather::WeatherTypeInList = data->m_nWeatherTypeInList;
	CWeather::InterpolationValue = data->m_fWeatherInterpolation;
	TheCamera.GetMatrix().px = data->m_fCameraPosX;
	TheCamera.GetMatrix().py = data->m_fCameraPosY;
	TheCamera.GetMatrix().pz = data->m_fCameraPosZ;
	TheCamera.CarZoomIndicator = data->m_fCarZoomIndicator;
	TheCamera.PedZoomIndicator = data->m_fPedZoomIndicator;
	pTimeCycle->m_ExtraColour = data->m_nExtraColour;
	pTimeCycle->m_bExtraColourOn = data->m_bExtraColourOn;
	pTimeCycle->m_ExtraColourInter = data->m_fExtraColourInter;
	CMenuManager::m_PrefsBrightness = data->m_nBrightness;
	CMenuManager::m_PrefsShowHud = data->m_bShowHud;
	CMenuManager::m_PrefsShowSubtitles = data->m_bShowSubtitles;
	CMenuManager::m_PrefsRadarMode = data->m_nRadarMode;
	CMBlur::BlurOn = data->m_nBlurOn;
	CMenuManager::m_PrefsScreenOffsetX = data->m_nScreenOffsetX;
	CMenuManager::m_PrefsScreenOffsetY = data->m_nScreenOffsetY;
	RsSetScreenOffset(CMenuManager::m_PrefsScreenOffsetX, CMenuManager::m_PrefsScreenOffsetY);
	CMenuManager::m_PrefsFogLightEffects = data->m_bWideScreen;
	REPLAY(if (SettingAdapt()) CMenuManager::m_PrefsFogLightEffects =
			   SettingWide();) // belongs to the machine, not to the game that was saved
	CMenuManager::m_PrefsMusicVolume = data->m_nMusicVolume;
	CMenuManager::m_PrefsSfxVolume = data->m_nSfxVolume;
	CMenuManager::m_PrefsRadioStation = data->m_nRadioStation;
	CMenuManager::unk_3d8b81 = data->unk_8D;
	CPad::GetPad(0)->Mode = data->m_nPadMode;
	CPad::bInvertLook4Pad = data->m_bInvertLook;
	CMenuManager::m_PrefsUseVibration = data->m_bUseVibration;
	CVehicle::bAllTaxisHaveNitro = data->m_bAllTaxisHaveNitro;
	CPad::bHasPlayerCheated = data->m_bHasPlayerCheated;
	if (data->m_bMapTargetSet) {
		CVector2D target = data->m_vecMapTarget;
		CRadar::TargetMarkerPos = target;
		int32 blip = CRadar::SetTargetBlip(CVector(data->m_vecMapTarget.x, data->m_vecMapTarget.y, 0.0f));
		CMenuManager::m_nMapTargetBlip = blip;
		if (blip != 0)
			CMenuManager::m_bMapTargetSet = true;
	} else
		CMenuManager::m_bMapTargetSet = false;
	if (data->m_bUserTracks && cUserTracks::Instance()->HasTracks())
		cUserTracks::Instance()->SetActive(true);
	else
		cUserTracks::Instance()->SetActive(false);
	CClock::Initialise(data->m_nMillisecondsPerGameMinute);
	CClock::SetGameClock(data->m_nGameClockHours, data->m_nGameClockMinutes);
}

CDate::CDate()
{
	m_nSecond = 0;
	m_nMinute = 0;
	m_nHour = 0;
	m_nDay = 0;
	m_nMonth = 0;
	m_nYear = 0;
}

void
CDate::Clear()
{
	m_nSecond = 0;
	m_nMinute = 0;
	m_nHour = 0;
	m_nDay = 0;
	m_nMonth = 0;
	m_nYear = 0;
}

bool
CDate::IsZero() const
{
	if (m_nSecond == 0 && m_nMinute == 0 && m_nHour == 0 && m_nDay == 0 && m_nMonth == 0 && m_nYear == 0)
		return true;
	return false;
}

bool
CDate::IsValid() const
{
	if (m_nSecond < 60 && m_nMinute < 60 && m_nHour < 24 && m_nDay != 0 && m_nDay < 32 && m_nMonth != 0 &&
		m_nMonth < 13)
		return true;
	return false;
}

#define ROUNDHACK(a) (((a) >> 4) * 10 + ((a) & 15))

bool
CDate::GetCurrentSystemTimeStamp()
{
	sceMcTblGetDir info;
	sceCdCLOCK rtc;

	if (!sceCdReadClock(&rtc))
		return false;
	sceScfGetLocalTimefromRTC(&rtc);
	info._Create.Sec = ROUNDHACK(rtc.second);
	info._Create.Min = ROUNDHACK(rtc.minute);
	info._Create.Hour = ROUNDHACK(rtc.hour);
	info._Create.Day = ROUNDHACK(rtc.day);
	info._Create.Month = ROUNDHACK(rtc.month);
	info._Create.Year = ROUNDHACK(rtc.year) + 2000;
	PopulateDateFields((int8 &)info._Create.Sec, (int8 &)info._Create.Min, (int8 &)info._Create.Hour,
		(int8 &)info._Create.Day, (int8 &)info._Create.Month, info._Create.Year);
	return true;
}

bool
CDate::operator>(const CDate &right) const
{
	if (m_nYear > right.m_nYear)
		return true;
	if (m_nYear == right.m_nYear) {
		if (m_nMonth > right.m_nMonth)
			return true;
		if (m_nMonth == right.m_nMonth) {
			if (m_nDay > right.m_nDay)
				return true;
			if (m_nDay == right.m_nDay) {
				if (m_nHour > right.m_nHour)
					return true;
				if (m_nHour == right.m_nHour) {
					if (m_nMinute > right.m_nMinute)
						return true;
					if (m_nMinute == right.m_nMinute) {
						if (m_nSecond > right.m_nSecond)
							return true;
					}
				}
			}
		}
	}
	return false;
}

bool
CDate::operator<(const CDate &right) const
{
	if (m_nYear < right.m_nYear)
		return true;
	if (m_nYear == right.m_nYear) {
		if (m_nMonth < right.m_nMonth)
			return true;
		if (m_nMonth == right.m_nMonth) {
			if (m_nDay < right.m_nDay)
				return true;
			if (m_nDay == right.m_nDay) {
				if (m_nHour < right.m_nHour)
					return true;
				if (m_nHour == right.m_nHour) {
					if (m_nMinute < right.m_nMinute)
						return true;
					if (m_nMinute == right.m_nMinute) {
						if (m_nSecond < right.m_nSecond)
							return true;
					}
				}
			}
		}
	}
	return false;
}

void
CDate::PopulateDateFields(int8 &second, int8 &minute, int8 &hour, int8 &day, int8 &month, int16 year)
{
	m_nSecond = second;
	m_nMinute = minute;
	m_nHour = hour;
	m_nDay = day;
	m_nMonth = month;
	m_nYear = year;
}

void
InitRadioStationPositionList()
{
	for (int32 i = 0; i < 10; i++)
		RadioStationPosition[i] = 0xFFFFFFFF;
}

bool
GenericSave(int32 file)
{
	uint32 scriptSize = 0;
	uint32 garageSize = 0;
	uint32 playerSize = 0;
	uint32 statsSize = 0;
	uint32 sum = 0;

	uint8 *work_buff = (uint8 *)WorldStream.GrabFrontendMemory() + 0x80000;
	CStreaming::MakeSpaceFor(SAVE_BUFFER_SIZE);
	GetBufferAddress(
		(uint8 *)cSmallHeap::msInstance.Allocate(EnsureSpaceForBigFile(SAVE_BUFFER_SIZE)), SAVE_BUFFER_SIZE);
	SaveDataType saveData;
	SetSaveData(&saveData);
	writeDataBlock("SIMP", &saveData, sizeof(saveData));
	CTheScripts::SaveAllScripts(work_buff, &scriptSize);
	debug("ScriptSize== %i \n", scriptSize);
	writeDataBlock("SRPT", work_buff, scriptSize);
	CGarages::Save(work_buff, &garageSize);
	debug("GaragesSize== %i \n", garageSize);
	writeDataBlock("GRGE", work_buff, garageSize);
	CWorld::Players[CWorld::PlayerInFocus].SavePlayerInfo(work_buff, &playerSize);
	debug("PlayerInfoSize== %i \n", playerSize);
	writeDataBlock("PLYR", work_buff, playerSize);
	CStats::SaveStats(work_buff, &statsSize);
	debug("StatsSize== %i \n", statsSize);
	writeDataBlock("STAT", work_buff, statsSize);

	uint8 *buffer = GetBuffer();
	TheMemoryCard.WritetoMemCard(file, buffer, Align4Bytes(SAVE_BUFFER_SIZE - 4));
	if (TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS) {
		uint8 *p = GetBuffer();
		while (p - GetBuffer() < Align4Bytes(SAVE_BUFFER_SIZE - 4))
			sum += *p++;
		TheMemoryCard.WritetoMemCard(file, &sum, sizeof(sum));
		if (TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS) {
			CPad::FixPadsAfterSave();
			ClearLoadBuffer();
			return true;
		}
	}
	ClearLoadBuffer();
	return false;
}

bool
GenericLoad()
{
	int32 file;
	int32 size;

	CheckSum = 0;
	size = 0;
	file = 0;
	CPad::ResetCheats();
	if (!OpenSlotFileForLoad(&file, &size))
		return false;
	size = SAVE_BUFFER_SIZE;
	CStreaming::MakeSpaceFor(SAVE_BUFFER_SIZE);
	GetBufferAddress(
		(uint8 *)cSmallHeap::msInstance.Allocate(EnsureSpaceForBigFile(SAVE_BUFFER_SIZE)), SAVE_BUFFER_SIZE);
	TheMemoryCard.ReadFromMemCard(file, GetBuffer(), SAVE_BUFFER_SIZE);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS) {
		TheMemoryCard.CloseMemCardFile(file);
		ClearLoadBuffer();
		return false;
	}
	SaveDataType saveData;
	checkDataBlock("SIMP");
	if (!readDataBlock(&saveData, sizeof(saveData))) {
		debug("Game save is of the wrong size\n");
		return false;
	}
	checkDataBlock("SRPT");
	if (!CTheScripts::LoadAllScripts(readDataBlockData(), readDataBlockSize())) {
		debug("Game failed to load\n");
		return false;
	}
	skipDataBlock();
	LoadSaveData(&saveData);
	checkDataBlock("GRGE");
	CGarages::Load(readDataBlockData(), readDataBlockSize());
	skipDataBlock();
	CProjectileInfo::RemoveAllProjectiles();
	CObject::DeleteAllTempObjects();
	checkDataBlock("PLYR\0") /* the original has a second copy of this string and the next, so they were not written
								like the first ones */
		;
	CPlayerInfo *player = &CWorld::Players[CWorld::PlayerInFocus];
	player->LoadPlayerInfo(readDataBlockData(), readDataBlockSize());
	skipDataBlock();
	checkDataBlock("STAT\0");
	CStats::LoadStats(readDataBlockData(), readDataBlockSize());
	skipDataBlock();
	CStreaming::ReInit();
	DMAudio.SetMusicMasterVolume(CMenuManager::m_PrefsMusicVolume);
	DMAudio.SetEffectsMasterVolume(CMenuManager::m_PrefsSfxVolume);
	TheMemoryCard.CloseMemCardFile(file);
	ClearLoadBuffer();
	debug("Game sucessfully loaded \n");
	return true;
}

bool
OpenSlotFileForLoad(int32 *file, int32 *size)
{
	REPLAY(if (!IsRetryLoading())) // the directory is not there before the player has saved
	TheMemoryCard.ChangeDirectory(TheMemoryCard.CurrentCard, TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dir);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS)
		return false;
	*file = TheMemoryCard.OpenMemCardFile(TheMemoryCard.CurrentCard, LoadFileName, SCE_RDONLY);
	return TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS;
}

bool
ReadFromMemCard(int32 file, void *buff, int32 size)
{
	TheMemoryCard.ReadFromMemCard(file, buff, size);
	return TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS;
}

bool
CloseMemCardFile(int32 file)
{
	TheMemoryCard.CloseMemCardFile(file);
	return TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS;
}

bool
CheckSlotDataValid(int32 slotID)
{
	strcpy(LoadFileName, UnicodeToAsciiForSaveLoad(SlotFileName[slotID]));
	if (CheckDataNotCorrupt(slotID, LoadFileName)) {
		CStreaming::DeleteAllRslObjects();
		return true;
	}
	return false;
}

void
DoGameSpecificStuffBeforeSave()
{
	CGameLogic::PassTime(360);
	CPlayerPed *player = FindPlayerPed();
	player->m_fCurrentStamina = player->m_fMaxStamina;
	MusicManager.ResetMusicAfterReload();
}

void
RemoveInvalidCharacters(char *name)
{
	for (; *name != '\0' && *name != '\n'; name++) {
		if (*name == '?')
			*name = ' ';
	}
}

void
MakeValidSaveName(int32 slotID)
{
	char name[100];

	ValidSaveName[0] = '\0';
	sprintf(ValidSaveName, "%i: ", slotID + 1);
	if (CStats::LastMissionPassedName[0] != '\0') {
		strcpy(name, UnicodeToAsciiForSaveLoad(TheText.Get(CStats::LastMissionPassedName)));
		strncat(ValidSaveName + 1, name, 21);
		if (strlen(name) > 21)
			strncat(ValidSaveName + 1, "...", 3);
	} else {
		strcpy(name, UnicodeToAsciiForSaveLoad(TheText.Get("ITBEG")));
		strncat(ValidSaveName + 1, name, 21);
	}
	RemoveInvalidCharacters(ValidSaveName);
}

uint16 *
GetNameOfSavedGame(int32 slotID)
{
	return SlotFileName[slotID];
}

// Reads the date of a saved game from its block SIMP into CMemoryCardInfo::dates. A game without a valid date gets the
// first of January 2000
int32
ReadSlotDate(int32 slotID)
{
	char path[100];
	char filename[100];
	SaveDataType saveData;
	CDate noDate;
	int8 second = 0;
	int8 minute = 0;
	int8 hour = 0;
	int8 day = 1;
	int8 month = 1;

	noDate.PopulateDateFields(second, minute, hour, day, month, 2000);
	TheMemoryCard.PopulateCardFlags(TheMemoryCard.CurrentCard, false, false, true, true);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS)
		return TheMemoryCard.nError;
	ClearLoadBuffer();
	TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dates[slotID].Clear();
	strcpy(filename, UnicodeToAsciiForSaveLoad(SlotFileName[slotID]));
	strncpy(path, TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dir, sizeof(path) - 1);
	strncat(path, "/", sizeof(path) - 1);
	strcat(path, filename);
	int32 file = TheMemoryCard.OpenMemCardFile(TheMemoryCard.CurrentCard, path, SCE_RDONLY);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS) {
		TheMemoryCard.CloseMemCardFile(file);
		return TheMemoryCard.nError;
	}
	CStreaming::MakeSpaceFor(256);
	GetBufferAddress((uint8 *)cSmallHeap::msInstance.Allocate(EnsureSpaceForBigFile(256)), 256);
	TheMemoryCard.ReadFromMemCard(file, GetBuffer(), 256);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS) {
		TheMemoryCard.CloseMemCardFile(file);
		ClearLoadBuffer();
		return TheMemoryCard.nError;
	}
	checkDataBlock("SIMP");
	if (!readDataBlock(&saveData, sizeof(saveData))) {
		TheMemoryCard.CloseMemCardFile(file);
		ClearLoadBuffer();
		debug("Game save is of the wrong size\n");
		return TheMemoryCard.nError;
	}
	if (!saveData.m_date.IsZero() && saveData.m_date.IsValid())
		TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dates[slotID] = saveData.m_date;
	else
		TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dates[slotID] = noDate;
	ClearLoadBuffer();
	TheMemoryCard.CloseMemCardFile(file);
	return CMemoryCard::NO_ERR_SUCCESS;
}

// Adds up the bytes of the file and compares the sum with the word at its end. filename becomes the path with the
// folder
bool
CheckDataNotCorrupt(int32 slotID, char *filename)
{
	char path[100];
	uint8 unused[16]; //! GUESS: unused, inferred from the size of the frame
	int32 part = 0;
	uint32 bytes = 0;
	uint32 size = SAVE_BUFFER_SIZE;
	int32 level = 0; // of the saved game, only used in Vice City
	uint32 sum;

	CheckSum = 0;
	strncpy(path, TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dir, sizeof(path) - 1);
	strncat(path, "/", sizeof(path) - 1);
	strcat(path, filename);
	TheMemoryCard.ChangeDirectory(TheMemoryCard.CurrentCard, TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dir);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS)
		return false;
	int32 file = TheMemoryCard.OpenMemCardFile(TheMemoryCard.CurrentCard, path, SCE_RDONLY);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS)
		return false;
	strcpy(filename, path);
	do {
		CStreaming::MakeSpaceFor(SAVE_BUFFER_SIZE);
		uint8 *buffer = (uint8 *)cSmallHeap::msInstance.Allocate(EnsureSpaceForBigFile(SAVE_BUFFER_SIZE));
		if (!ReadFromMemCard(file, buffer, Align4Bytes(SAVE_BUFFER_SIZE - 4))) {
			cSmallHeap::msInstance.Free(buffer);
			CloseMemCardFile(file);
			return false;
		}
		uint8 *p = buffer;
		while (p - buffer < Align4Bytes(SAVE_BUFFER_SIZE - 4)) {
			CheckSum += *p++;
			bytes++;
		}
		if (part == 0)
			memcpy(&level, buffer + 0x34, sizeof(level));
		part++;
		cSmallHeap::msInstance.Free(buffer);
	} while (size - bytes > 4 && part < 8);
	if (!ReadFromMemCard(file, &sum, sizeof(sum))) {
		CloseMemCardFile(file);
		return false;
	}
	if (!CloseMemCardFile(file))
		return false;
	return CheckSum == sum;
}

// Takes the level and the position of the camera from the start of the file
bool
RestoreForStartLoad()
{
	uint8 buffer[999];

	int32 file = TheMemoryCard.OpenMemCardFile(TheMemoryCard.CurrentCard, LoadFileName, SCE_RDONLY);
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS)
		return false;
	TheMemoryCard.ReadFromMemCard(file, buffer, sizeof(buffer));
	if (TheMemoryCard.nError != CMemoryCard::NO_ERR_SUCCESS)
		return false;
	uint8 *buf =
		buffer + 0x38; //! @bug the place in the file of Vice City; here these are m_fTimeStep2 and what follows
	memcpy(&CGame::currLevel, buf, sizeof(CGame::currLevel));
	buf += 4;
	memcpy(&((CVector *)&TheCamera.px)->x, buf, sizeof(float));
	buf += 4;
	memcpy(&((CVector *)&TheCamera.px)->y, buf, sizeof(float));
	buf += 4;
	memcpy(&((CVector *)&TheCamera.px)->z, buf, sizeof(float));
	CStreaming::RemoveUnusedBigBuildings(CGame::currLevel);
	CStreaming::RemoveUnusedBuildings(CGame::currLevel);
	CloseMemCardFile(file);
	return TheMemoryCard.nError == CMemoryCard::NO_ERR_SUCCESS;
}

int32
Align4Bytes(int32 size)
{
	return (size + 3) & ~3;
}

int32
LookForRecentSave()
{
	if (TheMemoryCard.CheckCardFormatted(CARD_ONE) == CMemoryCard::NO_ERR_SUCCESS) {
		if (TheMemoryCard.ChangeDirectory(CARD_ONE, TheMemoryCard.Cards[CARD_ONE].dir)) {
			if (TheMemoryCard.FindMostRecentFileName(CARD_ONE, MostRecentFile) == true) {
				if (CheckDataNotCorrupt(0, MostRecentFile) == true) {
					b_FoundRecentSavedGameWantToLoad = true;
					strcpy(LoadFileName, MostRecentFile);
					CGame::currLevel = (eLevelName)TheMemoryCard.GetLevelToLoad();
				}
			}
		}
	}
	return 0;
}
