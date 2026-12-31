// CMemoryCard and the variables of the saved games
#pragma once
#include "types.h"
#include "date.h"
#include "libmc.h"
enum { CARD_ONE = 0, CARD_TWO, MAX_CARDS };
enum { MAX_SLOTS = 8, SLOT_NAME_LENGTH = 30 };

class CMemoryCardInfo {
public: // 0x4C0
	int32 port; // 0x0
	int32 slot; // 0x4, name after Vice City; PopulateCardFlags only clears it
	int32 type, free, format; // 0x8
	char dir[40]; // 0x14
	sceMcTblGetDir table[15]; // 0x40
	CDate dates[MAX_SLOTS]; // 0x400, name ours, new in LCS: date in the SIMP block of each slot
	CMemoryCardInfo();
};

class CMemoryCard {
public: // 0xA40
	enum {
		ERR_NONE = 0,
		ERR_NOFORMAT = 1,
		ERR_CARDTYPE = 2, // new in LCS, name ours
		ERR_DIRNOENTRY,
		ERR_OPENNOENTRY,
		ERR_DELETENOENTRY,
		ERR_DELETEDENIED,
		ERR_DELETEFAILED,
		ERR_WRITEFULLDEVICE,
		ERR_WRITENOENTRY,
		ERR_WRITEDENIED,
		ERR_FLUSHNOENTRY,
		ERR_WRITEFAILED, // 3 to 12
		ERR_FORMATFAILED,
		ERR_FILETABLENOENTRY,
		ERR_DIRFULLDEVICE,
		ERR_DIRBADENTRY,
		ERR_FILEFULLDEVICE,
		ERR_FILENOPATHENTRY,
		ERR_FILEDENIED,
		ERR_FILEUPLIMIT,
		ERR_READNOENTRY,
		ERR_READDENIED, // 13 to 22
		ERR_LOADFAILED,
		ERR_SAVEFAILED,
		ERR_DATACORRUPTED,
		ERR_NOROOTDIR,
		NO_ERR_SUCCESS // 23 to 27
	};
	enum { RES_SUCCESS = 1, RES_FAILED = -1 };
	enum { MCSTATE_OK, MCSTATE_NEED_500KB, MCSTATE_NEED_200KB, MCSTATE_NOCARD };
	enum { SLOT_PRESENT, SLOT_NOTPRESENT, SLOT_CORRUPTED };
	int32 unk_0;
	uint8 unk_4[8];
	uint8 unk_C; // cleared by the constructor
	uint8 unk_D[0x1F];
	const char *pErrorMsg; // 0x2C, key of the message
	uint8 unk_30[0x24];
	int32 nError; // 0x54
	uint8 unk_58[0x3C];
	int32 CurrentCard; // 0x94
	CMemoryCardInfo Cards[MAX_CARDS]; // 0xC0

	CMemoryCard();
	bool FindFile(int32 cardID, const char *name); // name ours
	int32 CompareMemoryCardDates(const CDate &date1, const CDate &date2);
	int32 CheckCardFormatted(int32 cardID); // name ours
	int32 CheckCardInserted(int32 cardID);
	int32 PopulateCardFlags(int32 cardID, bool bSlotFlag, bool bTypeFlag, bool bFreeFlag, bool bFormatFlag);
	int32 FormatCard(int32 cardID);
	int32 PopulateFileTable(int32 cardID);
	int32 CreateRootDirectory(int32 cardID, const char *dir);
	int32 ChangeDirectory(int32 cardID, const char *dir);
	int32 CreateIconFiles(int32 cardID, const char *icon_one, const char *icon_two, const char *icon_three);
	int32 LoadIconFiles(int32 cardID, const char *icon_one, const char *icon_two, const char *icon_three);
	int32 CloseMemCardFile(int32 file);
	int32 OpenMemCardFile(int32 cardID, const char *filename, int32 mode);
	int32 ReadFromMemCard(int32 file, void *buff, int32 size);
	int32 DeleteMemoryCardFile(int32 cardID, const char *filename);
	void PopulateErrorMessage();
	int32 WritetoMemCard(int32 file, const void *buff, int32 size);
	bool IsEnoughSpaceToSave(int32 slotID); // name ours
	bool SaveGame(int32 slotID);
	bool DoHackRoundSTUPIDSonyDateTimeStuff(int32 port, const char *filename);
	int32 LookForRootDirectory(int32 cardID, const char *dir);
	bool FillFirstFileWithGuff(int32 cardID, const char *filename);
	bool FindMostRecentFileName(int32 cardID, char *filename);
	void ClearFileTableBuffer(int32 cardID);
	bool GetClusterAmountForFileCreation(int32 port, int32 *clusters);
	bool DeleteEverythingInGameRoot(int32 cardID);
	int32 GetLevelToLoad();
	bool CreateGameDirectoryFromScratch(int32 cardID);
	bool CheckGameDirectoryThere(int32 cardID);
	int32 PopulateSlotInfo(int32 cardID);
	int32 PopulateSlotDates(int32 cardID); // name ours
	int32 GetInfoOnSpecificSlot(int32 slotID);
	uint16 *GetDateAndTimeOfSavedGame(int32 slotID);
	int32 CheckCardStateAtGameStartUp(int32 cardID);
	void SaveSlot(int32 slotID);
	int32 DeleteSlot(int32 slotID);
	bool IsAnyOtherSlotUsed(uint8 cardID, uint8 slotID); // name ours
	void AsciiToUnicode(const uint8 *src, uint16 *dst);
	int32 Init();
};
extern CMemoryCard TheMemoryCard; // 60d780

// GenericGameStorage.cpp
extern uint16 SlotSaveDate[MAX_SLOTS][SLOT_NAME_LENGTH]; // 630410
extern char ValidSaveName[32];  // 6305f0
extern char SaveFileNameJustSaved[32]; // 630610
extern int32 Slots[MAX_SLOTS];  // 630630
extern uint16 SlotFileName[MAX_SLOTS][SLOT_NAME_LENGTH]; // 630650
// CheckDataNotCorrupt puts the folder in front of the name: 33 to 50 characters. In the original they run over into
// MostRecentFile and RadioStationPosition, which lie behind and are not needed then. On the PC the order in memory is
// another one and the name was destroyed: "Load failed!" at every start with a saved game
#ifdef LCS_PC
#define LOAD_NAME_LENGTH 100
#else
#define LOAD_NAME_LENGTH 32
#endif
extern char LoadFileName[LOAD_NAME_LENGTH];  // 630830
extern char MostRecentFile[LOAD_NAME_LENGTH];  // 630850
extern uint32 RadioStationPosition[10]; // 630870
extern bool b_FoundRecentSavedGameWantToLoad; // 3d82dc
extern int32 TimeToStayFadedBeforeFadeOut, TimeStartedCountingForFade; // 3d82d4, 3d82d0
extern int32 LevelToLoad; // 3d82d8
void MakeValidSaveName(int32 slotID); // 2f7168
uint16 *GetNameOfSavedGame(int32 slotID); // 2f72a8
int32 ReadSlotDate(int32 slotID); // 2f72c0, name ours
bool CheckDataNotCorrupt(int32 slotID, char *filename); // 2f75f0
bool GenericSave(int32 file);
bool GenericLoad();
void DoGameSpecificStuffBeforeSave();
bool ReadFromMemCard(int32 file, void *buff, int32 size); // 2f6fc0
bool CloseMemCardFile(int32 file); // 2f7008
bool CheckSlotDataValid(int32 slotID); // 2f7050
bool RestoreForStartLoad(); // 2f7840
int32 LookForRecentSave(); // 2f7958, name ours; always 0
void ClearLoadBuffer();
void InitRadioStationPositionList();
int32 Align4Bytes(int32 size); // 2f7940
