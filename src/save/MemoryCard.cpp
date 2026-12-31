// CMemoryCard: memory card access and the slots of the saved games. Names from Vice City (save/MemoryCard.cpp, PS2
// branches)
#include "illegalcopy.h"
#include "tostring.h"
#include "types.h"
#include "memorycard.h"
#include "text.h"
#include "timer.h"
#include "streaming.h"
#include "filemgr.h"
#include "worldstream.h"

extern "C" {
char *strncat(char *dst, const char *src, size_t n);
bool LoadIOPModule(const char *name, int32 unk1, const char *arg, int32 unk2);
}

char icon_one[12] = "lcsIcon.ico";
char icon_two[12] = "lcsIcon.ico";
char icon_three[12] = "lcsIcon.ico";
char HostFileLocationOfIcons[64] = "icons\\";
char TheGameRootDirectory[64] = "/BASLUS-21423GTA30001";

CMemoryCardInfo::CMemoryCardInfo()
{
	type = 0;
	free = 0;
	format = 0;
	strncpy(dir, TheGameRootDirectory, sizeof(dir) - 1);
}

CMemoryCard::CMemoryCard()
{
	unk_0 = 0;
	Cards[CARD_TWO].port = 1;
	CurrentCard = CARD_ONE;
	Cards[CARD_ONE].port = 0;
	unk_C = 0;
	TimeToStayFadedBeforeFadeOut = 1750;
	TimeStartedCountingForFade = 0;
	b_FoundRecentSavedGameWantToLoad = false;
}

bool
CMemoryCard::FindFile(int32 cardID, const char *name)
{
	int32 i = 0;

	if (PopulateFileTable(cardID) == NO_ERR_SUCCESS) {
		for (; i < 15; i++) {
			if (strcmp(name, (char *)Cards[cardID].table[i].EntryName) == 0)
				return true;
		}
	}
	return false;
}

int32
CMemoryCard::CompareMemoryCardDates(const CDate &date1, const CDate &date2)
{
	if (date1 > date2)
		return 1;
	if (date1 < date2)
		return 2;
	return 0;
}

int32
CMemoryCard::CheckCardFormatted(int32 cardID)
{
	int cmd = sceMcFuncNoCardInfo;
	int type = sceMcTypeNoCard;
	int format = 0;
	int result;

	sceMcGetInfo(Cards[cardID].port, 0, &type, 0, &format);
	sceMcSync(0, &cmd, &result);
	if (type == sceMcTypePS2) {
		if (result == sceMcResChangedCard || result == sceMcResSucceed) {
			if (format == 0)
				nError = ERR_NOFORMAT;
			else
				nError = NO_ERR_SUCCESS;
			return nError;
		} else if (result == sceMcResNoFormat) {
			nError = ERR_NOFORMAT;
			return ERR_NOFORMAT;
		} else if (result == sceMcResDeniedPermit) {
			nError = ERR_CARDTYPE;
			return ERR_CARDTYPE;
		}
	}
	debug("Memory card %i not present\n", cardID);
	nError = ERR_NONE;
	return ERR_NONE;
}

int32
CMemoryCard::CheckCardInserted(int32 cardID)
{
	int cmd = sceMcFuncNoCardInfo;
	int type = sceMcTypeNoCard;
	int result;

	sceMcGetInfo(Cards[cardID].port, 0, &type, 0, 0);
	sceMcSync(0, &cmd, &result);
	if (type == sceMcTypePS2) {
		if (result == sceMcResChangedCard || result == sceMcResSucceed) {
			nError = NO_ERR_SUCCESS;
			return NO_ERR_SUCCESS;
		} else if (result == sceMcResNoFormat) {
			nError = ERR_NOFORMAT;
			return ERR_NOFORMAT;
		} else if (result == sceMcResDeniedPermit) {
			nError = ERR_CARDTYPE;
			return ERR_CARDTYPE;
		}
	}
	debug("Memory card %i not present\n", cardID);
	nError = ERR_NONE;
	return ERR_NONE;
}

int32
CMemoryCard::PopulateCardFlags(int32 cardID, bool bSlotFlag, bool bTypeFlag, bool bFreeFlag, bool bFormatFlag)
{
	int cmd = sceMcFuncNoCardInfo;
	int type = sceMcTypeNoCard;
	int free = 0;
	int format = 0;
	int result;

	Cards[cardID].type = 0;
	Cards[cardID].free = 0;
	Cards[cardID].format = 0;
	sceMcGetInfo(Cards[cardID].port, 0, &type, &free, &format);
	sceMcSync(0, &cmd, &result);
	if (type == sceMcTypePS2) {
		if (result == sceMcResChangedCard || result == sceMcResSucceed) {
			if (bSlotFlag)
				Cards[cardID].slot = 0;
			Cards[cardID].type = type;
			if (bFreeFlag)
				Cards[cardID].free = free;
			if (bFormatFlag)
				Cards[cardID].format = format;
			debug("Memory card %i present\n", cardID);
			nError = NO_ERR_SUCCESS;
			return NO_ERR_SUCCESS;
		} else if (result == sceMcResNoFormat) {
			nError = ERR_NOFORMAT;
			return ERR_NOFORMAT;
		}
	}
	debug("Memory card %i not present\n", cardID);
	nError = ERR_NONE;
	return ERR_NONE;
}

int32
CMemoryCard::FormatCard(int32 cardID)
{
	int cmd = sceMcFuncNoFormat;
	int result;

	int32 r = CheckCardInserted(cardID);
	if (r == NO_ERR_SUCCESS) {
		sceMcFormat(Cards[cardID].port, 0);
		sceMcSync(0, &cmd, &result);
		if (result < sceMcResSucceed) {
			debug("Memory card %i could not be formatted\n", cardID);
			nError = ERR_FORMATFAILED;
			return ERR_FORMATFAILED;
		}
		debug("Memory card %i present and formatted\n", cardID);
		nError = NO_ERR_SUCCESS;
		return NO_ERR_SUCCESS;
	}
	return r;
}

int32
CMemoryCard::PopulateFileTable(int32 cardID)
{
	int cmd = sceMcFuncNoGetDir;
	int result;

	ClearFileTableBuffer(cardID);
	sceMcGetDir(Cards[cardID].port, 0, "*", 0, 15, Cards[cardID].table);
	sceMcSync(0, &cmd, &result);
	if (result >= sceMcResSucceed) {
		debug("Memory card %i present PopulateFileTables function successfull \n", cardID);
		nError = NO_ERR_SUCCESS;
		return NO_ERR_SUCCESS;
	}
	if (result == sceMcResNoFormat) {
		debug("Memory card %i PopulateFileTables function successfull. MemoryCard not Formatted  \n", cardID);
		nError = ERR_NOFORMAT;
		return ERR_NOFORMAT;
	}
	if (result == sceMcResNoEntry) {
		debug("Memory card %i  PopulateFileTables function unsuccessfull. Path does not exist  \n", cardID);
		nError = ERR_FILETABLENOENTRY;
		return ERR_FILETABLENOENTRY;
	}
	debug("Memory card %i not Present\n", cardID);
	nError = ERR_NONE;
	return ERR_NONE;
}

int32
CMemoryCard::CreateRootDirectory(int32 cardID, const char *dir)
{
	int cmd = sceMcFuncNoMkdir;
	int result;

	sceMcMkdir(Cards[cardID].port, 0, dir);
	sceMcSync(0, &cmd, &result);
	if (result == sceMcResSucceed) {
		debug("Memory card %i present. Directory %s created\n", cardID, dir);
		nError = NO_ERR_SUCCESS;
		return NO_ERR_SUCCESS;
	}
	if (result == sceMcResNoFormat) {
		debug("Memory card %i. Directory %s not created card unformatted\n", cardID, dir);
		nError = ERR_NOFORMAT;
		return ERR_NOFORMAT;
	}
	if (result == sceMcResFullDevice) {
		debug("Memory card %i. Directory %s not created due to insufficient memory card capacity\n", cardID, dir);
		nError = ERR_DIRFULLDEVICE;
		return ERR_DIRFULLDEVICE;
	}
	if (result == sceMcResNoEntry) {
		debug("Memory card %i. Directory %s not created due to problem with pathname\n", cardID, dir);
		nError = ERR_DIRBADENTRY;
		return ERR_DIRBADENTRY;
	}
	debug("Memory card %i not present so directory %s not created \n", cardID, dir);
	nError = ERR_NONE;
	return ERR_NONE;
}

int32
CMemoryCard::ChangeDirectory(int32 cardID, const char *dir)
{
	int cmd = sceMcFuncNoChDir;
	int result;

	sceMcChdir(Cards[cardID].port, 0, dir, 0);
	sceMcSync(0, &cmd, &result);
	if (result == sceMcResSucceed) {
		debug("Memory Card %i. Changed to the directory %s \n", cardID, dir);
		nError = NO_ERR_SUCCESS;
		return NO_ERR_SUCCESS;
	}
	if (result == sceMcResNoFormat) {
		debug("Memory card %i. Couldn't change to the directory %s. MemoryCard not Formatted  \n", cardID, dir);
		nError = ERR_NOFORMAT;
		return ERR_NOFORMAT;
	}
	if (result == sceMcResNoEntry) {
		debug("Memory card %i  Couldn't change to the directory %s. Path does not exist  \n", cardID, dir);
		nError = ERR_DIRNOENTRY;
		return ERR_DIRNOENTRY;
	}
	debug("Memory card %i not Present. So could not change to directory %s.\n", cardID, dir);
	nError = ERR_NONE;
	return ERR_NONE;
}

static uint16 Ascii2Sjis(uint8 ascii_code);
static void AsciiToSjisString(const char *src, uint16 *dst);

// The game puts the colours and lights on the stack, only the ambient light is a static variable
static sceVu0FVECTOR ambient = { 0.5f, 0.5f, 0.5f, 0.0f };

int32
CMemoryCard::CreateIconFiles(int32 cardID, const char *icon_one, const char *icon_two, const char *icon_three)
{
	char head[] = "PS2D";
	char title[] = "GTA LCS";
	sceMcIconSys icon;
	sceVu0IVECTOR bgcolor[4] = {
		{ 0x80, 0, 0, 0 },
		{ 0, 0x80, 0, 0 },
		{ 0, 0, 0x80, 0 },
		{ 0x80, 0x80, 0x80, 0 },
	};
	sceVu0FVECTOR lightdir[3] = {
		{ 0.5f, 0.5f, 0.5f, 0.0f },
		{ 0.0f, -0.4f, -0.1f, 0.0f },
		{ -0.5f, -0.5f, 0.5f, 0.0f },
	};
	sceVu0FVECTOR lightcol[3] = {
		{ 0.48f, 0.48f, 0.03f, 0.0f },
		{ 0.5f, 0.33f, 0.2f, 0.0f },
		{ 0.14f, 0.14f, 0.38f, 0.0f },
	};

	memset(&icon, 0, sizeof(icon));
	memcpy(icon.BgColor, bgcolor, sizeof(bgcolor));
	memcpy(icon.LightColor, lightcol, sizeof(lightcol));
	memcpy(icon.LightDir, lightdir, sizeof(lightdir));
	memcpy(icon.Ambient, ambient, sizeof(ambient));
	icon.OffsLF = 24;
	icon.TransRate = 0x60;
	AsciiToSjisString(title, (uint16 *)icon.TitleName);
	strncpy(icon.FnameView, icon_one, sizeof(icon.FnameView) - 1);
	strncpy(icon.FnameCopy, icon_two, sizeof(icon.FnameCopy) - 1);
	strncpy(icon.FnameDel, icon_three, sizeof(icon.FnameDel) - 1);
	strncpy(icon.Head, head, sizeof(icon.Head));

	int32 iconFile = OpenMemCardFile(Cards[cardID].port, "icon.sys", SCE_CREAT | SCE_RDWR);
	if (nError != NO_ERR_SUCCESS)
		return 0;
	WritetoMemCard(iconFile, &icon, sizeof(icon));
	if (nError != NO_ERR_SUCCESS)
		return 0;
	CloseMemCardFile(iconFile);
	if (nError != NO_ERR_SUCCESS)
		return 0;
	if (LoadIconFiles(Cards[cardID].port, icon_one, icon_two, icon_three) == RES_SUCCESS) {
		debug("All Icon files Created and loaded. \n");
		return 1;
	}
	debug("Could not load all the icon files \n");
	return 0;
}

#define ICON_FILE_SIZE 0x8598

// The three icons are the same file, so it is read once and written three times
int32
CMemoryCard::LoadIconFiles(int32 cardID, const char *icon_one, const char *icon_two, const char *icon_three)
{
	char icon1_path[80];
	char icon2_path[80];
	char icon3_path[80];
	char icon1[32];
	char icon2[32];
	char icon3[32];
	char icon[32];
	int32 i = 1;
	uint8 *data = new uint8[ICON_FILE_SIZE];

	strncpy(icon1, icon_one, sizeof(icon1) - 1);
	strncpy(icon2, icon_two, sizeof(icon2) - 1);
	strncpy(icon3, icon_three, sizeof(icon3) - 1);
	int32 hostlen = strlen(HostFileLocationOfIcons);
	strncpy(icon1_path, HostFileLocationOfIcons, sizeof(icon1_path) - 1);
	strncpy(icon2_path, HostFileLocationOfIcons, sizeof(icon2_path) - 1);
	strncpy(icon3_path, HostFileLocationOfIcons, sizeof(icon3_path) - 1);
	strncpy(icon1_path + hostlen, icon_one, sizeof(icon1_path) - 1 - hostlen);
	strncpy(icon2_path + hostlen, icon_two, sizeof(icon2_path) - 1 - hostlen);
	strncpy(icon3_path + hostlen, icon_three, sizeof(icon3_path) - 1 - hostlen);

	intptr file = CFileMgr::OpenFile(icon1_path, "rb");
	CFileMgr::Read(file, (char *)data, ICON_FILE_SIZE);
	CFileMgr::CloseFile(file);

	do {
		switch (i) {
		case 1: strncpy(icon, icon1, sizeof(icon) - 1); break;
		case 2: strncpy(icon, icon2, sizeof(icon) - 1); break;
		case 3: strncpy(icon, icon3, sizeof(icon) - 1); break;
		}
		file = OpenMemCardFile(Cards[cardID].port, icon, SCE_CREAT | SCE_RDWR);
		if (nError != NO_ERR_SUCCESS) {
			delete[] data;
			return RES_FAILED;
		}
		WritetoMemCard(file, data, ICON_FILE_SIZE);
		if (nError != NO_ERR_SUCCESS) {
			delete[] data;
			return RES_FAILED;
		}
		CloseMemCardFile(file);
		if (nError != NO_ERR_SUCCESS) {
			delete[] data;
			return RES_FAILED;
		}
		i++;
	} while (i < 4);
	delete[] data;
	return RES_SUCCESS;
}

int32
CMemoryCard::CloseMemCardFile(int32 file)
{
	int cmd = sceMcFuncNoClose;
	int result;

	sceMcClose(file);
	sceMcSync(0, &cmd, &result);
	DebugPrintf("----Try to close file handle %d\n", file);
	if (result == sceMcResSucceed) {
		DebugPrintf("----SUCCESS Mem file closed - result %d: \n", result);
		debug("File %i closed\n", file);
		nError = NO_ERR_SUCCESS;
		return NO_ERR_SUCCESS;
	}
	if (result == sceMcResNoFormat) {
		debug("Memory Card is Unformatted");
		nError = ERR_NOFORMAT;
		return ERR_NOFORMAT;
	}
	if (result == sceMcResNoEntry) {
		debug("Memory Card File Handle %i has not been opened", file);
		nError = ERR_OPENNOENTRY;
		return ERR_OPENNOENTRY;
	}
	nError = ERR_NONE;
	return ERR_NONE;
}

int32
CMemoryCard::OpenMemCardFile(int32 cardID, const char *filename, int32 mode)
{
	int cmd = sceMcFuncNoOpen;
	int result;

	sceMcOpen(Cards[cardID].port, 0, filename, mode);
	sceMcSync(0, &cmd, &result);
	DebugPrintf("Try to open file handle %d\n", result);
	if (result >= sceMcResSucceed) {
		DebugPrintf("SUCCESS Trying to open file handle %d\n", result);
		debug("%s File Created for MemoryCard. Its File handle is %i. \n", filename, result);
		nError = NO_ERR_SUCCESS;
		return result;
	}
	if (result == sceMcResNoFormat) {
		nError = ERR_NOFORMAT;
		return ERR_NOFORMAT;
	}
	if (result == sceMcResFullDevice) {
		nError = ERR_FILEFULLDEVICE;
		return ERR_FILEFULLDEVICE;
	}
	if (result == sceMcResNoEntry) {
		nError = ERR_FILENOPATHENTRY;
		return ERR_FILENOPATHENTRY;
	}
	if (result == sceMcResDeniedPermit) {
		nError = ERR_FILEDENIED;
		return ERR_FILEDENIED;
	}
	if (result == sceMcResUpLimitHandle) {
		nError = ERR_FILEUPLIMIT;
		return ERR_FILEUPLIMIT;
	}
	debug("File %s not created on memory card.\n", filename);
	return ERR_NONE; // nError keeps its old value
}

int32
CMemoryCard::ReadFromMemCard(int32 file, void *buff, int32 size)
{
	int cmd = sceMcFuncNoRead;
	int result;

	sceMcRead(file, buff, size);
	sceMcSync(0, &cmd, &result);
	if (result >= sceMcResSucceed && size >= result) {
		debug("%i Bytes Read for Filehandle %i \n", result, file);
		nError = NO_ERR_SUCCESS;
		return result;
	}
	if (result == sceMcResNoFormat) {
		nError = ERR_NOFORMAT;
		return ERR_NOFORMAT;
	}
	if (result == sceMcResNoEntry) {
		nError = ERR_READNOENTRY;
		return ERR_READNOENTRY;
	}
	if (result == sceMcResDeniedPermit) {
		nError = ERR_READDENIED;
		return ERR_READDENIED;
	}
	debug("No Bytes Read for Filehandle %i \n", file);
	nError = ERR_NONE;
	return ERR_NONE;
}

int32
CMemoryCard::DeleteMemoryCardFile(int32 cardID, const char *filename)
{
	int cmd = sceMcFuncNoDelete;
	int result;

	sceMcDelete(Cards[cardID].port, 0, filename);
	sceMcSync(0, &cmd, &result);
	if (result == sceMcResSucceed) {
		debug("Memory Card %i, %s NO_ERR_SUCCESSfully deleted", cardID, filename);
		nError = NO_ERR_SUCCESS;
		return NO_ERR_SUCCESS;
	}
	if (result == sceMcResNoFormat) {
		debug("Memory Card %i, %s not deleted as memory Card is unformatted", cardID, filename);
		nError = ERR_NOFORMAT;
		return ERR_NOFORMAT;
	}
	if (result == sceMcResNoEntry) {
		debug("Memory Card %i, %s attempt made to delete non existing file", cardID, filename);
		nError = ERR_DELETENOENTRY;
		return ERR_DELETENOENTRY;
	}
	if (result == sceMcResDeniedPermit) {
		debug("Memory Card %i, %s not deleted as file is in use or write protected", cardID, filename);
		nError = ERR_DELETEDENIED;
		return ERR_DELETEDENIED;
	}
	if (result == sceMcResNotEmpty) {
		debug("Memory Card %i, %s not deleted. Entries remain in subdirectory", cardID, filename);
		nError = ERR_DELETEFAILED;
		return ERR_DELETEFAILED;
	}
	nError = ERR_NONE;
	return ERR_NONE;
}

void
CMemoryCard::PopulateErrorMessage()
{
	switch (nError) {
	case ERR_SAVEFAILED: pErrorMsg = "SLNSP"; break;
	case ERR_FORMATFAILED: pErrorMsg = "SLONFM"; break;
	case ERR_WRITEFULLDEVICE:
	case ERR_DIRFULLDEVICE: pErrorMsg = "SLONDR"; break;
	default: pErrorMsg = nil; break;
	}
}

int32
CMemoryCard::WritetoMemCard(int32 file, const void *buff, int32 size)
{
	int cmd = sceMcFuncNoWrite;
	int result = sceMcResSucceed;
	int result1 = sceMcResSucceed;

	sceMcWrite(file, buff, size);
	sceMcSync(0, &cmd, &result);
	if (result == sceMcResNoFormat) {
		debug("No Bytes written for Filehandle %i. \n", file);
		nError = ERR_NOFORMAT;
		return ERR_NOFORMAT;
	}
	if (result == sceMcResFullDevice) {
		debug("No Bytes written for Filehandle %i. \n", file);
		nError = ERR_WRITEFULLDEVICE;
		return ERR_WRITEFULLDEVICE;
	}
	if (result == sceMcResNoEntry) {
		debug("No Bytes written for Filehandle %i. \n", file);
		nError = ERR_WRITENOENTRY;
		return ERR_WRITENOENTRY;
	}
	if (result == sceMcResDeniedPermit) {
		debug("No Bytes written for Filehandle %i. \n", file);
		nError = ERR_WRITEDENIED;
		return ERR_WRITEDENIED;
	}
	if (result == sceMcResFailReplace) {
		debug("No Bytes written for Filehandle %i. \n", file);
		nError = ERR_WRITEFAILED;
		return ERR_WRITEFAILED;
	}
	if (result <= -10) {
		debug("No Bytes written for Filehandle %i. \n", file);
		nError = ERR_NONE;
		return ERR_NONE;
	}
	cmd = sceMcFuncNoFlush;
	sceMcFlush(file);
	sceMcSync(0, &cmd, &result1);
	if (result1 == sceMcResNoFormat) {
		debug("No Bytes written for Filehandle %i. \n", file);
		nError = ERR_NOFORMAT;
		return ERR_NOFORMAT;
	}
	if (result1 == sceMcResNoEntry) {
		debug("No Bytes written for Filehandle %i. \n", file);
		nError = ERR_FLUSHNOENTRY;
		return ERR_FLUSHNOENTRY;
	}
	if (result1 <= -10) {
		debug("No Bytes written for Filehandle %i. \n", file);
		nError = ERR_NONE;
		return ERR_NONE;
	}
	if (result > 0 || result1 > 0)
		debug("%i Bytes written for Filehandle %i. \n", result, file);
	nError = NO_ERR_SUCCESS;
	return NO_ERR_SUCCESS;
}

// A slot that is in use needs 100 free clusters, a new one 330 as long as no other slot is in use
bool
CMemoryCard::IsEnoughSpaceToSave(int32 slotID)
{
	CurrentCard = CARD_ONE;
	PopulateCardFlags(CARD_ONE, false, false, true, false);
	if (nError != NO_ERR_SUCCESS)
		return true;
	int32 clusters = 0;
	GetClusterAmountForFileCreation(CurrentCard, &clusters);
	int32 needed = clusters < 1;
	if (GetInfoOnSpecificSlot(slotID) != SLOT_PRESENT) {
		bool found = false;
		if (Cards[CurrentCard].free < (uint32)(needed + 100))
			return false;
		for (int32 i = 0; i < MAX_SLOTS; i++) {
			if (GetInfoOnSpecificSlot(i) == SLOT_PRESENT) {
				found = true;
				break;
			}
		}
		if (!found) {
			if (Cards[CurrentCard].free < 330)
				return false;
		}
	}
	return true;
}

bool
CMemoryCard::SaveGame(int32 slotID)
{
	char root[] = "/"; // not used
	CurrentCard = CARD_ONE;
	PopulateCardFlags(CARD_ONE, false, false, true, false);
	if (nError != NO_ERR_SUCCESS)
		return false;
	int32 clusters = 0;
	GetClusterAmountForFileCreation(CurrentCard, &clusters);
	int32 needed = clusters < 1;
	if (GetInfoOnSpecificSlot(slotID) != SLOT_PRESENT) {
		if ((uint32)Cards[CurrentCard].free < needed + 100u || (uint32)Cards[CurrentCard].free < needed) {
			nError = ERR_SAVEFAILED;
			return false;
		}
	}
	if (GetInfoOnSpecificSlot(slotID) != SLOT_NOTPRESENT)
		DeleteSlot(slotID);
	DoGameSpecificStuffBeforeSave();
	int32 file = OpenMemCardFile(CurrentCard, ValidSaveName, SCE_CREAT | SCE_RDWR);
	if (nError != NO_ERR_SUCCESS) {
		strncpy(SaveFileNameJustSaved, ValidSaveName, 29);
		return false;
	}
	GenericSave(file);
	CloseMemCardFile(file);
	if (nError != NO_ERR_SUCCESS) {
		strncpy(SaveFileNameJustSaved, ValidSaveName, 29);
		DoHackRoundSTUPIDSonyDateTimeStuff(CARD_ONE, ValidSaveName);
		return false;
	}
	DoHackRoundSTUPIDSonyDateTimeStuff(CARD_ONE, ValidSaveName);
	strncpy(SaveFileNameJustSaved, ValidSaveName, 29);
	return true;
}

#define ROUNDHACK(a) (((a) >> 4) * 10 + ((a) & 15))

bool
CMemoryCard::DoHackRoundSTUPIDSonyDateTimeStuff(int32 port, const char *filename)
{
	sceMcTblGetDir info;
	sceCdCLOCK rtc;
	int cmd = sceMcFuncNoFileInfo;
	int result = sceMcResSucceed;

	sceCdReadClock(&rtc);
	sceScfGetLocalTimefromRTC(&rtc);
	info._Create.Sec = ROUNDHACK(rtc.second);
	info._Create.Min = ROUNDHACK(rtc.minute);
	info._Create.Hour = ROUNDHACK(rtc.hour);
	info._Create.Day = ROUNDHACK(rtc.day);
	info._Create.Month = ROUNDHACK(rtc.month);
	info._Create.Year = ROUNDHACK(rtc.year) + 2000;
	sceMcSetFileInfo(port, 0, filename, (char *)&info, 1);
	sceMcSync(0, &cmd, &result);
	return result == sceMcResSucceed;
}

int32
CMemoryCard::LookForRootDirectory(int32 cardID, const char *dir)
{
	int cmd = sceMcFuncNoGetDir;
	int result;

	sceMcGetDir(Cards[cardID].port, 0, dir, 0, 15, Cards[cardID].table);
	sceMcSync(0, &cmd, &result);
	if (result == sceMcResSucceed) {
		nError = NO_ERR_SUCCESS;
		return ERR_NOROOTDIR;
	}
	if (result > sceMcResSucceed) {
		debug("Memory card %i present PopulateFileTables function NO_ERR_SUCCESSfull \n", cardID);
		nError = NO_ERR_SUCCESS;
		return NO_ERR_SUCCESS;
	}
	if (result == sceMcResNoFormat) {
		debug("Memory card %i PopulateFileTables function unNO_ERR_SUCCESSfull. MemoryCard not Formatted  \n", cardID);
		nError = ERR_NOFORMAT;
		return ERR_NOFORMAT;
	}
	if (result == sceMcResNoEntry) {
		debug("Memory card %i  PopulateFileTables function unNO_ERR_SUCCESSfull. Path does not exist  \n", cardID);
		nError = ERR_FILETABLENOENTRY;
		return ERR_FILETABLENOENTRY;
	}
	debug("Memory card %i not Present\n", cardID);
	nError = ERR_NONE;
	return ERR_NONE;
}

// Reserves the space of the save game: a file as large as three quarters of the free clusters that are asked for
bool
CMemoryCard::FillFirstFileWithGuff(int32 cardID, const char *filename)
{
	int32 file = OpenMemCardFile(Cards[cardID].port, filename, SCE_CREAT | SCE_RDWR);
	if (nError != NO_ERR_SUCCESS)
		return false;
	uint8 *buffer = gDisplayList.AllocFromEnd(0x10108);
	buffer[0x10107] = 5;
	WritetoMemCard(file, buffer, 0x10108);
	WritetoMemCard(file, buffer, 0xFC9E);
	WritetoMemCard(file, buffer, 0xFC9E);
	if (nError != NO_ERR_SUCCESS)
		return false;
	CloseMemCardFile(file);
	return nError == NO_ERR_SUCCESS;
}

bool
CMemoryCard::FindMostRecentFileName(int32 cardID, char *filename)
{
	CDate date;
	CDate mostRecent;
	bool found = false;

	if (PopulateSlotDates(cardID) != NO_ERR_SUCCESS)
		return false;
	for (int32 i = 0; i < MAX_SLOTS; i++) {
		date = Cards[cardID].dates[i];
		if (date.IsValid()) {
			found = true;
			if (CompareMemoryCardDates(date, mostRecent) == 1) {
				mostRecent = date;
				strncpy(filename, UnicodeToAsciiForSaveLoad(SlotFileName[i]), 28);
			} else if (CompareMemoryCardDates(date, mostRecent) == 0) {
				mostRecent = date;
				strncpy(filename, UnicodeToAsciiForSaveLoad(SlotFileName[i]), 28);
			}
		}
	}
	if (mostRecent.IsZero())
		return false;
	return found;
}

void
CMemoryCard::ClearFileTableBuffer(int32 cardID)
{
	for (int32 i = 0; i < 15; i++) {
		Cards[cardID].table[i].FileSizeByte = 0;
		Cards[cardID].table[i].AttrFile = 0;
		Cards[cardID].table[i]._Create.Sec = 0;
		Cards[cardID].table[i]._Create.Min = 0;
		Cards[cardID].table[i]._Create.Hour = 0;
		Cards[cardID].table[i]._Create.Day = 0;
		Cards[cardID].table[i]._Create.Month = 0;
		Cards[cardID].table[i]._Create.Year = 0;
		Cards[cardID].table[i]._Modify.Sec = 0;
		Cards[cardID].table[i]._Modify.Min = 0;
		Cards[cardID].table[i]._Modify.Hour = 0;
		Cards[cardID].table[i]._Modify.Day = 0;
		Cards[cardID].table[i]._Modify.Month = 0;
		Cards[cardID].table[i]._Modify.Year = 0;
		memset(Cards[cardID].table[i].EntryName, 0, sizeof(Cards[cardID].table[i].EntryName));
	}
}

bool
CMemoryCard::GetClusterAmountForFileCreation(int32 port, int32 *clusters)
{
	*clusters = 0;
	int cmd = sceMcFuncNoEntSpace;
	sceMcGetEntSpace(port, 0, TheGameRootDirectory);
	sceMcSync(0, &cmd, clusters);
	int32 result = *clusters;
	if (result >= sceMcResSucceed) {
		nError = NO_ERR_SUCCESS;
		return true;
	}
	if (result == sceMcResNoFormat) {
		nError = ERR_NOFORMAT;
		return false;
	}
	nError = ERR_NONE;
	return false;
}

bool
CMemoryCard::DeleteEverythingInGameRoot(int32 cardID)
{
	int32 i = 14;

	ChangeDirectory(CurrentCard, Cards[CurrentCard].dir);
	if (nError != NO_ERR_SUCCESS)
		return false;
	PopulateFileTable(cardID);
	for (; i >= 2; i--) { // 0 and 1 are "." and ".."
		if (Cards[cardID].table[i].FileSizeByte != 0)
			DeleteMemoryCardFile(cardID, (char *)Cards[cardID].table[i].EntryName);
	}
	ChangeDirectory(CurrentCard, "/");
	DeleteMemoryCardFile(cardID, Cards[CurrentCard].dir);
	return nError == NO_ERR_SUCCESS;
}

int32
CMemoryCard::GetLevelToLoad()
{
	return LevelToLoad;
}

bool
CMemoryCard::CreateGameDirectoryFromScratch(int32 cardID)
{
	bool found = true;

	TheMemoryCard.PopulateCardFlags(cardID, false, false, true, true);
	if (nError != NO_ERR_SUCCESS)
		return false;
	if (Cards[CurrentCard].free < 330) {
		nError = ERR_DIRFULLDEVICE;
		return false;
	}
	char root[] = "/";
	TheMemoryCard.ChangeDirectory(CARD_ONE, root);
	if (nError != NO_ERR_SUCCESS)
		return false;
	int32 r = LookForRootDirectory(CARD_ONE, Cards[CARD_ONE].dir);
	if (nError != NO_ERR_SUCCESS)
		return false;
	if (r == ERR_NOROOTDIR) {
		if (CreateRootDirectory(CARD_ONE, Cards[CARD_ONE].dir) != NO_ERR_SUCCESS) {
			DeleteEverythingInGameRoot(CARD_ONE);
			return false;
		}
	}
	ChangeDirectory(CARD_ONE, Cards[CARD_ONE].dir);
	if (nError != NO_ERR_SUCCESS)
		return false;
	PopulateFileTable(CARD_ONE);
	if (nError != NO_ERR_SUCCESS)
		return false;
	if (!TheMemoryCard.FindFile(CARD_ONE, "icon.sys"))
		found = false;
	if (nError != NO_ERR_SUCCESS)
		return false;
	if (!TheMemoryCard.FindFile(CARD_ONE, icon_one))
		found = false;
	if (nError != NO_ERR_SUCCESS)
		return false;
	if (!TheMemoryCard.FindFile(CARD_ONE, icon_two))
		found = false;
	if (nError != NO_ERR_SUCCESS)
		return false;
	if (!TheMemoryCard.FindFile(CARD_ONE, icon_three))
		found = false;
	if (nError != NO_ERR_SUCCESS)
		return false;
	if (!found) {
		if (!CreateIconFiles(CARD_ONE, icon_one, icon_two, icon_three)) {
			DeleteEverythingInGameRoot(CARD_ONE);
			return false;
		}
	}
	if (FillFirstFileWithGuff(CARD_ONE, Cards[cardID].dir + 1)) {
		debug("Game Default directory present");
		return true;
	} else {
		DeleteEverythingInGameRoot(CARD_ONE);
		return false;
	}
}

bool
CMemoryCard::CheckGameDirectoryThere(int32 cardID)
{
	TheMemoryCard.PopulateCardFlags(cardID, false, false, true, true);
	if (TheMemoryCard.nError != NO_ERR_SUCCESS)
		return false;
	TheMemoryCard.ChangeDirectory(cardID, Cards[CARD_ONE].dir);
	if (TheMemoryCard.nError != NO_ERR_SUCCESS)
		return false;
	PopulateFileTable(cardID);
	if (TheMemoryCard.nError != NO_ERR_SUCCESS)
		return false;
	if (!TheMemoryCard.FindFile(cardID, "icon.sys"))
		return false;
	if (!TheMemoryCard.FindFile(cardID, icon_one))
		return false;
	if (!TheMemoryCard.FindFile(cardID, icon_two))
		return false;
	if (!TheMemoryCard.FindFile(cardID, icon_three))
		return false;
	if (!FindFile(cardID, Cards[cardID].dir + 1))
		return false;
	debug("Game directory present");
	return true;
}

#define SAVE_FILE_SIZE 0x19000

int32
CMemoryCard::PopulateSlotInfo(int32 cardID)
{
	char slotnum[30];
	int32 j = 0;
	int32 slot;
	int32 k = 0;

	for (slot = 0; slot < MAX_SLOTS; slot++) {
		Slots[slot] = SLOT_NOTPRESENT;
		SlotFileName[slot][k] = 0;
		SlotSaveDate[slot][j] = 0; //! @bug j is still the length of the text before; without effect
		uint16 *text = TheText.Get("DEFDT");
		j = 0;
		uint16 c;
		while ((c = *text) != 0) {
			SlotSaveDate[slot][j] = c;
			text++;
			j++;
		}
	}
	TheMemoryCard.PopulateCardFlags(cardID, false, false, true, true);
	if (nError != NO_ERR_SUCCESS)
		return nError;
	TheMemoryCard.ChangeDirectory(cardID, TheMemoryCard.Cards[CARD_ONE].dir);
	if (nError != NO_ERR_SUCCESS && nError != ERR_DIRNOENTRY)
		return nError;
	PopulateFileTable(cardID);
	if (nError != NO_ERR_SUCCESS && nError != ERR_FILETABLENOENTRY)
		return nError;

	CDate date;
	char slotdate[30];
	int32 entry;
	int32 i;
	bool bFound;
	for (slot = 0; slot < MAX_SLOTS; slot++) {
		for (entry = 5; entry < 15; entry++) {
			if (TheMemoryCard.Cards[CARD_ONE].table[entry].EntryName[0] == '\0')
				continue;
			if (TheMemoryCard.Cards[CARD_ONE].table[entry].AttrFile & sceMcFileAttrClosed &&
				TheMemoryCard.Cards[CARD_ONE].table[entry].FileSizeByte >= SAVE_FILE_SIZE) {
				bFound = false;
				for (i = 5; i < 15 && !bFound; i++) {
					sprintf(slotnum, "%d", slot + 1);
					if (slotnum[0] == Cards[cardID].table[entry].EntryName[0]) {
						Slots[slot] = SLOT_PRESENT;
						bFound = true;
						AsciiToUnicode(Cards[cardID].table[entry].EntryName, SlotFileName[slot]);
						int32 r = ReadSlotDate(slot);
						if (r != NO_ERR_SUCCESS)
							return r;
						date = TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dates[slot];
						SlotSaveDate[slot][j] = 0;
						slotdate[j] = '\0';
						char *monthstr;
						switch (date.m_nMonth) {
						case 1: monthstr = UnicodeToAsciiForSaveLoad(TheText.Get("JAN")); break;
						case 2: monthstr = UnicodeToAsciiForSaveLoad(TheText.Get("FEB")); break;
						case 3: monthstr = UnicodeToAsciiForSaveLoad(TheText.Get("MAR")); break;
						case 4: monthstr = UnicodeToAsciiForSaveLoad(TheText.Get("APR")); break;
						case 5: monthstr = UnicodeToAsciiForSaveLoad(TheText.Get("MAY")); break;
						case 6: monthstr = UnicodeToAsciiForSaveLoad(TheText.Get("JUN")); break;
						case 7: monthstr = UnicodeToAsciiForSaveLoad(TheText.Get("JUL")); break;
						case 8: monthstr = UnicodeToAsciiForSaveLoad(TheText.Get("AUG")); break;
						case 9: monthstr = UnicodeToAsciiForSaveLoad(TheText.Get("SEP")); break;
						case 10: monthstr = UnicodeToAsciiForSaveLoad(TheText.Get("OCT")); break;
						case 11: monthstr = UnicodeToAsciiForSaveLoad(TheText.Get("NOV")); break;
						case 12: monthstr = UnicodeToAsciiForSaveLoad(TheText.Get("DEC")); break;
						}
						sprintf(slotdate, "%02d %s %04d %02d:%02d:%02d", date.m_nDay, monthstr, date.m_nYear,
							date.m_nHour, date.m_nMinute, date.m_nSecond);
						AsciiToUnicode((uint8 *)slotdate, SlotSaveDate[slot]);
					}
				}
			} else {
				bFound = false;
				for (i = 5; i < 15 && !bFound; i++) {
					sprintf(slotnum, "%d", slot + 1);
					if (slotnum[0] == Cards[cardID].table[entry].EntryName[0]) {
						bFound = true;
						Slots[slot] = SLOT_CORRUPTED;
						AsciiToUnicode(Cards[cardID].table[entry].EntryName, SlotFileName[slot]);
					}
				}
			}
		}
	}
	return NO_ERR_SUCCESS;
}

// PopulateSlotInfo without the texts
int32
CMemoryCard::PopulateSlotDates(int32 cardID)
{
	sceMcTblGetDir unused[7]; //! GUESS: 0x1C0 bytes that nothing uses; the type is a guess
	CDate date0;
	char slotnum[30];
	int32 j = 0;
	int32 slot;
	int32 k = 0;

	for (int32 n = 0; n < MAX_SLOTS; n++) {
		Slots[n] = SLOT_NOTPRESENT;
		SlotFileName[n][k] = 0;
		SlotSaveDate[n][j] = 0;
		TheMemoryCard.Cards[CARD_ONE].dates[n].Clear();
	}
	TheMemoryCard.PopulateCardFlags(cardID, false, false, true, true);
	if (nError != NO_ERR_SUCCESS)
		return nError;
	TheMemoryCard.ChangeDirectory(cardID, TheMemoryCard.Cards[CARD_ONE].dir);
	if (nError != NO_ERR_SUCCESS && nError != ERR_DIRNOENTRY)
		return nError;
	PopulateFileTable(cardID);
	if (nError != NO_ERR_SUCCESS && nError != ERR_FILETABLENOENTRY)
		return nError;

	CDate date;
	char slotdate[30];
	int32 entry = 0;
	int32 i;
	bool bFound;
	for (slot = 0; slot < MAX_SLOTS; slot++) {
		for (entry = 5; entry < 15; entry++) {
			if (TheMemoryCard.Cards[CARD_ONE].table[entry].EntryName[0] == '\0')
				continue;
			if (TheMemoryCard.Cards[CARD_ONE].table[entry].AttrFile & sceMcFileAttrClosed &&
				TheMemoryCard.Cards[CARD_ONE].table[entry].FileSizeByte >= SAVE_FILE_SIZE) {
				bFound = false;
				for (i = 5; i < 15 && !bFound; i++) {
					sprintf(slotnum, "%d", slot + 1);
					if (slotnum[0] == Cards[cardID].table[entry].EntryName[0]) {
						Slots[slot] = SLOT_PRESENT;
						bFound = true;
						AsciiToUnicode(Cards[cardID].table[entry].EntryName, SlotFileName[slot]);
						int32 r = ReadSlotDate(slot);
						if (r != NO_ERR_SUCCESS)
							return r;
						date = TheMemoryCard.Cards[TheMemoryCard.CurrentCard].dates[slot];
						SlotSaveDate[slot][j] = 0;
						slotdate[j] = '\0';
					}
				}
			}
		}
	}
	return NO_ERR_SUCCESS;
}

int32
CMemoryCard::GetInfoOnSpecificSlot(int32 slotID)
{
	return Slots[slotID];
}

uint16 *
CMemoryCard::GetDateAndTimeOfSavedGame(int32 slotID)
{
	return SlotSaveDate[slotID];
}

int32
CMemoryCard::CheckCardStateAtGameStartUp(int32 cardID)
{
	CheckCardFormatted(cardID);
	if (nError == ERR_NOFORMAT)
		return MCSTATE_OK;
	if (nError == ERR_NONE)
		return MCSTATE_NOCARD;
	if (!CheckGameDirectoryThere(cardID)) {
		if (nError == ERR_NONE)
			return MCSTATE_NOCARD;
		DeleteEverythingInGameRoot(cardID);
		if (nError == ERR_NONE)
			return MCSTATE_NOCARD;
		TheMemoryCard.PopulateCardFlags(cardID, false, false, true, true);
		if (nError == ERR_NONE)
			return MCSTATE_NOCARD;
		if (Cards[CurrentCard].free < 330)
			return MCSTATE_NEED_500KB;
	} else {
		int32 clusters = 0;
		GetClusterAmountForFileCreation(CurrentCard, &clusters);
		int32 needed = clusters < 1;
		if (TheMemoryCard.CheckCardFormatted(CARD_ONE) == NO_ERR_SUCCESS) {
			if (TheMemoryCard.ChangeDirectory(CARD_ONE, TheMemoryCard.Cards[CARD_ONE].dir)) {
				if (TheMemoryCard.FindMostRecentFileName(CARD_ONE, MostRecentFile) == true) {
					if (!CheckDataNotCorrupt(0, MostRecentFile)) {
						TheMemoryCard.PopulateCardFlags(cardID, false, false, true, true);
						if (TheMemoryCard.nError != ERR_NONE) {
							if (Cards[CurrentCard].free < needed + 100)
								return MCSTATE_NEED_200KB;
						}
					}
				} else {
					TheMemoryCard.PopulateCardFlags(cardID, false, false, true, true);
					if (Cards[CurrentCard].free < needed + 100)
						return MCSTATE_NEED_200KB;
				}
			}
		}
		if (TheMemoryCard.CheckCardFormatted(CARD_ONE) != NO_ERR_SUCCESS)
			return MCSTATE_NOCARD;
	}
	return MCSTATE_OK;
}

void
CMemoryCard::SaveSlot(int32 slotID)
{
	bool ok = true;

	MakeValidSaveName(slotID);
	if (!CheckGameDirectoryThere(CARD_ONE)) {
		DeleteEverythingInGameRoot(CARD_ONE);
		ok = CreateGameDirectoryFromScratch(CARD_ONE);
	}
	if (ok)
		SaveGame(slotID);
	CTimer::Stop();
	CStreaming::FlushRequestList();
	CStreaming::RemoveUnusedModelsInLoadedList();
	CTimer::Update();
}

int32
CMemoryCard::DeleteSlot(int32 slotID)
{
	TheMemoryCard.ChangeDirectory(CARD_ONE, Cards[CurrentCard].dir);
	if (nError != NO_ERR_SUCCESS)
		return NO_ERR_SUCCESS;
	return TheMemoryCard.DeleteMemoryCardFile(CARD_ONE, UnicodeToAsciiForSaveLoad(SlotFileName[slotID]));
}

bool
CMemoryCard::IsAnyOtherSlotUsed(uint8 cardID, uint8 slotID)
{
	if (!PopulateSlotInfo(cardID))
		return false;
	bool used = false;
	for (uint8 i = 0; i < MAX_SLOTS; i++) {
		if (slotID != i) {
			if (GetInfoOnSpecificSlot(i) != SLOT_NOTPRESENT)
				used = true;
		}
	}
	return used;
}

void
CMemoryCard::AsciiToUnicode(const uint8 *src, uint16 *dst)
{
	if (src == nil)
		return;
	while (*src != '\0')
		*dst++ = *src++;
	*dst = 0;
}

uint16 ascii_special[33][2] = {
	{ 0x8140, 0x20 }, // " "
	{ 0x8149, 0x21 }, // "!"
	{ 0x8168, 0x22 }, // """
	{ 0x8194, 0x23 }, // "#"
	{ 0x8190, 0x24 }, // "$"
	{ 0x8193, 0x25 }, // "%"
	{ 0x8195, 0x26 }, // "&"
	{ 0x8166, 0x27 }, // "'"
	{ 0x8169, 0x28 }, // "("
	{ 0x816A, 0x29 }, // ")"
	{ 0x8196, 0x2A }, // "*"
	{ 0x817B, 0x2B }, // "+"
	{ 0x8143, 0x2C }, // ","
	{ 0x817C, 0x2D }, // "-"
	{ 0x8144, 0x2E }, // "."
	{ 0x815E, 0x2F }, // "/"
	{ 0x8146, 0x3A }, // ":"
	{ 0x8147, 0x3B }, // ";"
	{ 0x8171, 0x3C }, // "<"
	{ 0x8181, 0x3D }, // "="
	{ 0x8172, 0x3E }, // ">"
	{ 0x8148, 0x3F }, // "?"
	{ 0x8197, 0x40 }, // "@"
	{ 0x816D, 0x5B }, // "["
	{ 0x818F, 0x5C }, // "\"
	{ 0x816E, 0x5D }, // "]"
	{ 0x814F, 0x5E }, // "^"
	{ 0x8151, 0x5F }, // "_"
	{ 0x8165, 0x60 }, // "`"
	{ 0x816F, 0x7B }, // "{"
	{ 0x8162, 0x7C }, // "|"
	{ 0x8170, 0x7D }, // "}"
	{ 0x8150, 0x7E }, // "~"
};

uint16 ascii_table[3][2] = {
	{ 0x824F, 0x30 }, // 0-9
	{ 0x8260, 0x41 }, // A-Z
	{ 0x8281, 0x61 }, // a-z
};

static uint16
Ascii2Sjis(uint8 ascii_code)
{
	uint16 sjis_code = 0;
	uint8 stmp;
	uint8 stmp2 = 0;

	if (ascii_code >= 0x20 && ascii_code <= 0x2F)
		stmp2 = 1;
	else if (ascii_code >= 0x30 && ascii_code <= 0x39)
		stmp = 0;
	else if (ascii_code >= 0x3A && ascii_code <= 0x40)
		stmp2 = 11;
	else if (ascii_code >= 0x41 && ascii_code <= 0x5A)
		stmp = 1;
	else if (ascii_code >= 0x5B && ascii_code <= 0x60)
		stmp2 = 37;
	else if (ascii_code >= 0x61 && ascii_code <= 0x7A)
		stmp = 2;
	else if (ascii_code >= 0x7B && ascii_code <= 0x7E)
		stmp2 = 63;
	else {
		debug("bad ASCII code 0x%x\n", ascii_code);
		return 0;
	}
	if (stmp2)
		sjis_code = ascii_special[ascii_code - 0x20 - (stmp2 - 1)][0];
	else
		sjis_code = ascii_table[stmp][0] + ascii_code - ascii_table[stmp][1];
	return sjis_code;
}

static void
AsciiToSjisString(const char *src, uint16 *dst)
{
	int32 len = strlen(src);
	int32 i;
	for (i = 0; i < len; i++) {
		uint16 sjis = Ascii2Sjis(src[i]);
		dst[i] = (sjis & 0xFF) << 8 | (uint8)(sjis >> 8);
	}
	dst[i] = 0;
}

int32
CMemoryCard::Init()
{
	LoadIOPModule("sio2man", 0, "", 0);
	LoadIOPModule("mcman", 0, "", 0);
	LoadIOPModule("mcserv", 0, "", 0);
	while (sceMcInit() != 0) {
		debug("Memory Card not being initialised\n");
		return -1;
	}
	debug("Memory card initialsed\n");
	return 1;
}

CMemoryCard TheMemoryCard;
