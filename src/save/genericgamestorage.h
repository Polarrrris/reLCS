// The saved game (GenericGameStorage.cpp)
#pragma once
#include "types.h"
#include "date.h"
#include "vector.h"
#include "usertracks.h"
#include "volatilestate.h"
bool GenericLoad();

struct SaveDataType { // 0xF8: the block SIMP. Names after what is stored
	int32 unk_0;  // not written
	int32 m_nVersion; // 0x4, 3
	int32 m_nLevel, m_nArea; // 0x8
	int32 m_nLanguage; // 0x10
	uint32 m_nMillisecondsPerGameMinute, m_nLastClockTick; // 0x14
	uint8 m_nGameClockHours, m_nGameClockMinutes; // 0x1C
	uint16 m_nGameClockSeconds; // 0x1E
	uint32 m_nTotalTimePlayed; // 0x20
	float m_fTimeScale, m_fTimeStep, m_fTimeStepNonClipped; // 0x24
	float m_fTimeStep2; // 0x30, CTimeStep
	uint32 m_nFrameCounter; // 0x34
	int16 m_nOldWeatherType, m_nNewWeatherType, m_nForcedWeatherType; // 0x38
	int32 m_nWeatherTypeInList; // 0x40
	float m_fWeatherInterpolation; // 0x44
	float m_fCameraPosX, m_fCameraPosY, m_fCameraPosZ; // 0x48
	float m_fCarZoomIndicator, m_fPedZoomIndicator; // 0x54
	int32 m_nExtraColour, m_bExtraColourOn; // 0x5C
	float m_fExtraColourInter; // 0x64
	int32 m_nBrightness; // 0x68
	uint8 m_bShowHud, m_bShowSubtitles; // 0x6C
	int32 m_nRadarMode; // 0x70
	int32 m_nBlurOn; // 0x74
	int32 m_nScreenOffsetX, m_nScreenOffsetY; // 0x78
	bool4 m_bWideScreen; // 0x80, CMenuManager::m_PrefsFogLightEffects
	int32 m_nMusicVolume, m_nSfxVolume; // 0x84
	uint8 m_nRadioStation, unk_8D; // 0x8C
	bool4 m_bUserTracks; // 0x90
	int32 unk_94[10]; // not written; as large as RadioStationPosition
	uint16 m_nPadMode; // 0xBC
	bool4 m_bInvertLook; // 0xC0
	uint8 m_bUseVibration; // 0xC4
	bool4 m_bHasPlayerCheated; // 0xC8
	bool4 m_bAllTaxisHaveNitro; // 0xCC
	uint8 m_bMapTargetSet; // 0xD0
	CVector2D m_vecMapTarget; // 0xD4
	int32 unk_DC;  // not written
	CDate m_date;  // 0xE0
};

void GetBufferAddress(uint8 *buffer, uint32 size); // 2f5e50, name from the table; it sets the buffer
uint8 *GetBuffer(); // 2f5e68, name ours
void writeDataBlock(
	const char *tag, const void *data, uint32 size); // 2f5e70; the table calls it CPlayerInfo::SavePlayerInfo
void checkDataBlock(const char *tag); // 2f5f50, name ours
uint32 readDataBlockSize();
uint8 *readDataBlockData();
bool readDataBlock(void *data, uint32 size);
void skipDataBlock();
void SetSaveData(SaveDataType *data);
void LoadSaveData(const SaveDataType *data);
bool OpenSlotFileForLoad(int32 *file, int32 *size); // 2f6f38, name ours
