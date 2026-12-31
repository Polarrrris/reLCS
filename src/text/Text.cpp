// Text.cpp: CText and its parts
#include "text.h"
#include "filemgr.h"
#include "frontend.h"
#include "messages.h"
#include "timer.h"
#ifdef LCS_LIBRW
#include "../extras/graphicsrows.h"
#endif

extern "C" int strncmp(const char *, const char *, size_t);
uint16 GameToAsciiCode(uint16 c, uint8 font);

uint16 WideErrorString[25];

// 0x331F30
void
CKeyArray::Load(uint32 length, uint32 file, uint32 *offset)
{
#ifdef LCS_64
	struct {
		uint32 value;
		char key[8];
	} entry; // in the file
	numEntries = length / sizeof(entry);
	entries = new CKeyEntry[numEntries];
	for (uint32 i = 0; i < numEntries; i++) {
		CFileMgr::Read(file, (char *)&entry, sizeof(entry));
		entries[i].value = (uint16 *)(uintptr)entry.value; // Update makes an address of it
		memcpy(entries[i].key, entry.key, sizeof(entry.key));
		*offset += sizeof(entry);
	}
	return;
#endif
	numEntries = length / sizeof(CKeyEntry);
	entries = new CKeyEntry[numEntries];
	for (uint32 i = 0; i < length; i++) {
		char c;
		CFileMgr::Read(file, &c, 1);
		((char *)entries)[i] = c;
		(*offset)++;
	}
}

// 0x331FE0
void
CKeyArray::Unload()
{
	if (entries) {
		delete[] entries;
		entries = nil;
	}
	numEntries = 0;
}

// 0x332020
void
CKeyArray::Update(uint16 *chars)
{
	CKeyEntry *entry = entries;
	for (uint32 i = 0; i < numEntries; i++) {
		entry->value = (uint16 *)((uint8 *)chars + (uintptr)entry->value);
		entry++;
	}
}

// 0x332058
uint16 *
CKeyArray::Search(const char *key, uint8 *result)
{
	char errstr[25];
	CKeyEntry *found = BinarySearch(key, entries, 0, numEntries - 1);

	if (found == nil) {
		*result = false;
		sprintf(errstr, "");
		for (uint16 i = 0; i < 25; i++)
			WideErrorString[i] = (int8)errstr[i];
		return WideErrorString;
	}
	*result = true;
	return found->value;
}

// 0x332100
CKeyEntry *
CKeyArray::BinarySearch(const char *key, CKeyEntry *entries, int16 low, int16 high)
{
	if (low > high)
		return nil;

	uint16 mid = (low + high) / 2;
	int32 diff = strcmp(key, entries[mid].key);
	if (diff == 0)
		return &entries[mid];
	if (diff < 0)
		return BinarySearch(key, entries, low, mid - 1);
	if (diff > 0)
		return BinarySearch(key, entries, mid + 1, high);
	return nil;
}

// 0x332200
void
CData::Load(uint32 length, size_t file, uint32 *offset)
{
	numChars = length / sizeof(uint16);
	chars = new uint16[numChars];
	for (uint32 i = 0; i < length; i++) {
		char c;
		CFileMgr::Read(file, &c, 1);
		((char *)chars)[i] = c;
		(*offset)++;
	}
}

// 0x3322A0
void
CData::Unload()
{
	if (chars) {
		delete[] chars;
		chars = nil;
	}
	numChars = 0;
}

// 0x3322E0. The last argument is the size of the buffer in Vice City, not used
void
CMissionTextOffsets::Load(uint32 table_size, size_t file, uint32 *bytes_read, int32)
{
	uint32 num = table_size / sizeof(Entry);
	uint16 i = 0;
	if (i < table_size / sizeof(Entry))
		do {
			char offset[4];
			for (uint16 j = 0; j < 8; j++) {
				char c;
				CFileMgr::Read(file, &c, 1);
				data[i].szMissionName[j] = c;
				(*bytes_read)++;
			}
			for (uint16 j = 0; j < 4; j++) {
				CFileMgr::Read(file, &offset[j], 1);
				(*bytes_read)++;
			}
			data[i].offset = *(uint32 *)offset;
		} while (++i < num);
	size = num;
}

uint16 UpperCaseTable[128] = {
	128,
	129,
	130,
	131,
	132,
	133,
	134,
	135,
	136,
	137,
	138,
	139,
	140,
	141,
	142,
	143,
	144,
	145,
	146,
	147,
	148,
	149,
	150,
	128,
	129,
	130,
	131,
	132,
	133,
	134,
	135,
	136,
	137,
	138,
	139,
	140,
	141,
	142,
	143,
	144,
	145,
	146,
	147,
	148,
	149,
	173,
	173,
	175,
	176,
	177,
	178,
	179,
	180,
	181,
	182,
	183,
	184,
	185,
	186,
	187,
	188,
	189,
	190,
	191,
	192,
	193,
	194,
	195,
	196,
	197,
	198,
	199,
	200,
	201,
	202,
	203,
	204,
	205,
	206,
	207,
	208,
	209,
	210,
	211,
	212,
	213,
	214,
	215,
	216,
	217,
	218,
	219,
	220,
	221,
	222,
	223,
	224,
	225,
	226,
	227,
	228,
	229,
	230,
	231,
	232,
	233,
	234,
	235,
	236,
	237,
	238,
	239,
	240,
	241,
	242,
	243,
	244,
	245,
	246,
	247,
	248,
	249,
	250,
	251,
	252,
	253,
	254,
	255,
};
uint16 FrenchUpperCaseTable[128] = {
	128,
	129,
	130,
	131,
	132,
	133,
	134,
	135,
	136,
	137,
	138,
	139,
	140,
	141,
	142,
	143,
	144,
	145,
	146,
	147,
	148,
	149,
	150,
	65,
	65,
	65,
	65,
	132,
	133,
	69,
	69,
	69,
	69,
	73,
	73,
	73,
	73,
	79,
	79,
	79,
	79,
	85,
	85,
	85,
	85,
	173,
	173,
	175,
	176,
	177,
	178,
	179,
	180,
	181,
	182,
	183,
	184,
	185,
	186,
	187,
	188,
	189,
	190,
	191,
	192,
	193,
	194,
	195,
	196,
	197,
	198,
	199,
	200,
	201,
	202,
	203,
	204,
	205,
	206,
	207,
	208,
	209,
	210,
	211,
	212,
	213,
	214,
	215,
	216,
	217,
	218,
	219,
	220,
	221,
	222,
	223,
	224,
	225,
	226,
	227,
	228,
	229,
	230,
	231,
	232,
	233,
	234,
	235,
	236,
	237,
	238,
	239,
	240,
	241,
	242,
	243,
	244,
	245,
	246,
	247,
	248,
	249,
	250,
	251,
	252,
	253,
	254,
	255,
};

// 0x332420
uint16
CText::GetUpperCase(uint16 c)
{
	switch (encoding) {
	case 'e':
		if (c >= 'a' && c <= 'z')
			return c - 32;
		break;
	case 'f':
		if (c >= 'a' && c <= 'z')
			return c - 32;
		if (c >= 128 && c <= 255)
			return FrenchUpperCaseTable[c - 128];
		break;
	case 'g':
	case 'i':
	case 's':
		if (c >= 'a' && c <= 'z')
			return c - 32;
		if (c >= 128 && c <= 255)
			return UpperCaseTable[c - 128];
		break;
	}
	return c;
}

// 0x3324E0
char *
UnicodeToAscii(uint16 *src)
{
	static char aStr[256];
	int32 len;
	for (len = 0; src != nil && len < 256 - 1 && *src != 0; src++, len++) {
		if (*src >= 128)
			aStr[len] = '#';
		else
			aStr[len] = *src;
	}
	aStr[len] = '\0';
	return aStr;
}

// 0x332550
char *
UnicodeToAnsi(uint16 *src)
{
	static char aStr[256];
	int32 len;
	for (len = 0; src != nil && len < 256 - 1 && *src != 0; src++, len++)
		aStr[len] = *src;
	aStr[len] = '\0';
	return aStr;
}

//! @bug 256 characters and the end are one byte more than the buffer holds (0x3325B0)
char *
UnicodeToAsciiForSaveLoad(uint16 *src)
{
	static char aStr[256];
	int32 len;
	for (len = 0; src != nil && len < 256 && *src != 0; src++, len++) {
		if (*src >= 256)
			aStr[len] = '#';
		else
			aStr[len] = *src;
	}
	aStr[len] = '\0';
	return aStr;
}

// 0x332628
void
CText::ReadChunkHeader(ChunkHeader *buf, uint32 file, uint32 *bytes_read)
{
	char *p = (char *)buf;
	for (uint16 i = 0; i < sizeof(ChunkHeader); i++) {
		char c;
		CFileMgr::Read(file, &c, 1);
		p[i] = c;
		(*bytes_read)++;
	}
}

// 0x3326A8
void
CText::Load()
{
	ChunkHeader header;
	char filename[32];
	bool tkey_loaded = false, tdat_loaded = false;

	bIsMissionTextLoaded = false;
	bHasMissionTextOffsets = false;
	Unload();

	CFileMgr::SetDir("TEXT");
	switch (CMenuManager::m_PrefsLanguage) {
	case CMenuManager::LANGUAGE_AMERICAN: sprintf(filename, "ENGLISH.GXT"); break;
	case CMenuManager::LANGUAGE_FRENCH: sprintf(filename, "FRENCH.GXT"); break;
	case CMenuManager::LANGUAGE_GERMAN: sprintf(filename, "GERMAN.GXT"); break;
	case CMenuManager::LANGUAGE_ITALIAN: sprintf(filename, "ITALIAN.GXT"); break;
	case CMenuManager::LANGUAGE_SPANISH: sprintf(filename, "SPANISH.GXT"); break;
	}

	uintptr file = CFileMgr::OpenFile(filename, "rb");
	uint32 offset = 0;
	while (!tkey_loaded || !tdat_loaded) {
		ReadChunkHeader(&header, file, &offset);
		if (header.size == 0)
			continue;
		if (strncmp(header.magic, "TABL", 4) == 0) {
			MissionTextOffsets.Load(header.size, file, &offset, 0x58000);
			bHasMissionTextOffsets = true;
		} else if (strncmp(header.magic, "TKEY", 4) == 0) {
			keyArray.Load(header.size, file, &offset);
			tkey_loaded = true;
		} else if (strncmp(header.magic, "TDAT", 4) == 0) {
			data.Load(header.size, file, &offset);
			tdat_loaded = true;
		} else {
			for (uint16 i = 0; i < header.size; i++) {
				char c;
				CFileMgr::Read(file, &c, 1);
				offset++;
			}
		}
	}

	keyArray.Update(data.chars);
	CFileMgr::CloseFile(file);
	CFileMgr::SetDir("");
	bIsLoaded = true;
}

// 0x332930
bool
CText::IsLoaded() const
{
	return bIsLoaded;
}

// 0x332940
void
CText::GetNameOfLoadedMissionText(char *outName)
{
	strcpy(outName, szMissionTableName);
}

// 0x332968
void
CText::LoadMissionText(char *MissionTableName)
{
	ChunkHeader header;
	char str[100];
	char filename[32];
	char TableCheck[8];
	bool tkey_loaded = false, tdat_loaded = false;
	uint16 i;

	CMessages::ClearAllMessagesDisplayedByGame();
	mission_keyArray.Unload();
	mission_data.Unload();
	bIsMissionTextLoaded = false;
	for (i = 0; i < 8; i++)
		szMissionTableName[i] = '\0';

	bool found = false;
	for (i = 0; i < MissionTextOffsets.size && !found;) {
		if (strcmp(MissionTextOffsets.data[i].szMissionName, MissionTableName) == 0)
			found = true;
		else
			i++;
	}

	int16 table = i;
	sprintf(str, "CText::LoadMissionText - couldn't find %s", MissionTableName);
	if (!found)
		return;

	CFileMgr::SetDir("TEXT");
	switch (CMenuManager::m_PrefsLanguage) {
	case CMenuManager::LANGUAGE_AMERICAN: sprintf(filename, "ENGLISH.GXT"); break;
	case CMenuManager::LANGUAGE_FRENCH: sprintf(filename, "FRENCH.GXT"); break;
	case CMenuManager::LANGUAGE_GERMAN: sprintf(filename, "GERMAN.GXT"); break;
	case CMenuManager::LANGUAGE_ITALIAN: sprintf(filename, "ITALIAN.GXT"); break;
	case CMenuManager::LANGUAGE_SPANISH: sprintf(filename, "SPANISH.GXT"); break;
	}
	CTimer::Suspend();
	uint32 offset = MissionTextOffsets.data[table].offset;
	uintptr file = CFileMgr::OpenFile(filename, "rb");
	CFileMgr::Seek(file, offset, 0);

	uint32 bytes_read = 0;
	for (i = 0; i < 8; i++) {
		CFileMgr::Read(file, &TableCheck[i], 1);
		bytes_read++;
	}
	if (strncmp(TableCheck, MissionTableName, 8) != 0)
		sprintf(str, "CText::LoadMissionText - expected to find %s in the text file", MissionTableName);

	while (!tkey_loaded || !tdat_loaded) {
		ReadChunkHeader(&header, file, &bytes_read);
		if (header.size == 0)
			continue;
		if (strncmp(header.magic, "TKEY", 4) == 0) {
			mission_keyArray.Load(header.size, file, &bytes_read);
			tkey_loaded = true;
		} else if (strncmp(header.magic, "TDAT", 4) == 0) {
			mission_data.Load(header.size, file, &bytes_read);
			tdat_loaded = true;
		} else {
			for (uint16 i = 0; i < header.size; i++) {
				char c;
				CFileMgr::Read(file, &c, 1);
				bytes_read++;
			}
		}
	}

	mission_keyArray.Update(mission_data.chars);
	CFileMgr::CloseFile(file);
	CTimer::Resume();
	CFileMgr::SetDir("");
	strcpy(szMissionTableName, MissionTableName);
	bIsMissionTextLoaded = true;
}

// 0x332CE0
void
CText::Unload()
{
	bIsLoaded = false;
	CMessages::ClearAllMessagesDisplayedByGame();
	keyArray.Unload();
	data.Unload();
	mission_keyArray.Unload();
	mission_data.Unload();
	bIsMissionTextLoaded = false;
	for (uint16 i = 0; i < 8; i++)
		szMissionTableName[i] = '\0';
}

// 0x332D50
uint16 *
ConvertGameTextToUnicode(uint16 *dst, const uint16 *src, uint8)
{
	uint16 *out = dst;
	while (*src != 0) {
		*out = GameToAsciiCode(*src, 0);
		switch (*out) {
		case 0: *out = '?'; break;
		case 0x80: *out = 0x20AC; break; // Euro
		case 0x82: *out = 0x201A; break;
		case 0x84: *out = 0x201E; break;
		case 0x88: *out = 0x2C6; break;
		case 0x8B: *out = 0x2039; break;
		case 0x8C: *out = 0x152; break;
		case 0x91: *out = 0x2018; break;
		case 0x92: *out = 0x2019; break;
		case 0x93: *out = 0x201C; break;
		case 0x94: *out = 0x201D; break;
		case 0x98: *out = 0x2DC; break;
		case 0x99: *out = 0x2122; break;
		case 0x9B: *out = 0x203A; break;
		case 0x9C: *out = 0x153; break;
		case 0x9F: *out = 0x178; break;
		}
		src++;
		out++;
	}
	*out = 0;
	return dst;
}

// 0x332E68
uint16 *
CText::Get(const char *key)
{
	REPLAY(if (uint16 *own = FindOwnText(key)) return own;)
	uint8 result = false;
	uint16 *outstr = keyArray.Search(key, &result);
	if (!result && bHasMissionTextOffsets && bIsMissionTextLoaded)
		outstr = mission_keyArray.Search(key, &result);
	return outstr;
}

// 0x332ED8
uint8
CText::Exists(const char *key)
{
	uint8 result = false;
	keyArray.Search(key, &result);
	if (!result && bHasMissionTextOffsets && bIsMissionTextLoaded)
		mission_keyArray.Search(key, &result);
	return result;
}

// 0x332F50
CText::CText()
{
	encoding = 'e';
	bIsMissionTextLoaded = false;
	bHasMissionTextOffsets = false;
	bIsLoaded = false;
	for (uint16 i = 0; i < 8; i++)
		szMissionTableName[i] = '\0';
	for (uint16 i = 0; i < 25; i++)
		WideErrorString[i] = 0;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
CText *CText::msInstance; // 0x3D89B8
