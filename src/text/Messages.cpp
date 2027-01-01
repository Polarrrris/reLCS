// CMessages: queues of subtitles and big messages, and the numbers, texts and button names put into them. Names after
// Vice City
#include "messages.h"
#include "timer.h"
#include "hud.h"
#include "text.h"
#include "font.h"
#include "pad.h"
#include "main.h"
#include "onscreentimer.h"
#ifdef LCS_LIBRW
#include "../extras/keyrows.h"
#endif

extern "C" int sprintf(char *str, const char *format, ...);
extern "C" size_t strlen(const char *str);
extern "C" void *memset(void *dst, int value, size_t size);
char *UnicodeToAscii(uint16 *str);

void
CMessages::Init()
{
	int16 i, j;
	for (i = 0; i < NUMBIGMESSAGES; i++) {
		for (j = 0; j < 4; j++) {
			BIGMessages[i].m_Stack[j].m_pText = nil;
			BIGMessages[i].m_Stack[j].m_pString = nil;
		}
	}
	for (i = 0; i < NUMBRIEFMESSAGES; i++) {
		BriefMessages[i].m_pText = nil;
		BriefMessages[i].m_pString = nil;
		BriefMessages[i].m_bAfterFade = false;
	}
	ClearPreviousBriefArray();
}

uint16
CMessages::GetWideStringLength(uint16 *src)
{
	uint16 length = 0;
	while (*src != '\0') {
		src++;
		length++;
	}
	return length;
}

void
CMessages::WideStringCopy(uint16 *dst, uint16 *src, uint16 size)
{
	uint16 i = 0;
	if (src == nil) {
		while (i < size - 1) {
			dst[i] = '\0';
			i++;
		}
	} else {
		while (i < size - 1 && src[i] != '\0') {
			dst[i] = src[i];
			i++;
		}
	}
	dst[i] = '\0';
}

bool
CMessages::WideStringCompare(uint16 *str1, uint16 *str2, uint16 size)
{
	uint16 i = 0;
	uint16 len1 = GetWideStringLength(str1);
	uint16 len2 = GetWideStringLength(str2);
	if (len1 != len2 && (len1 < size || len2 < size))
		return false;
	for (; str1[i] != '\0' && i < size; i++)
		if (str1[i] != str2[i])
			return false;
	return true;
}

void
CMessages::Process()
{
	int16 i;
	for (uint16 style = 0; style < NUMBIGMESSAGES; style++) {
		if (BIGMessages[style].m_Stack[0].m_pText != nil &&
			CTimer::GetTimeInMilliseconds() >
				BIGMessages[style].m_Stack[0].m_nStartTime + BIGMessages[style].m_Stack[0].m_nTime) {
			i = 0;
			BIGMessages[style].m_Stack[0].m_pText = nil;
			while (i < 3 && BIGMessages[style].m_Stack[i + 1].m_pText != nil) {
				BIGMessages[style].m_Stack[i] = BIGMessages[style].m_Stack[i + 1];
				i++;
			}
			BIGMessages[style].m_Stack[i].m_pText = nil;
			BIGMessages[style].m_Stack[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
		}
	}
	if (BriefMessages[0].m_pText != nil &&
		CTimer::GetTimeInMilliseconds() > BriefMessages[0].m_nStartTime + BriefMessages[0].m_nTime) {
		i = 0;
		BriefMessages[0].m_pText = nil;
		while (i < NUMBRIEFMESSAGES - 1 && BriefMessages[i + 1].m_pText != nil) {
			BriefMessages[i] = BriefMessages[i + 1];
			i++;
		}
		BriefMessages[i].m_pText = nil;
		BriefMessages[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
		if (BriefMessages[0].m_pText != nil)
			AddToPreviousBriefArray(BriefMessages[0].m_pText, BriefMessages[0].m_nNumber[0],
				BriefMessages[0].m_nNumber[1], BriefMessages[0].m_nNumber[2], BriefMessages[0].m_nNumber[3],
				BriefMessages[0].m_nNumber[4], BriefMessages[0].m_nNumber[5], BriefMessages[0].m_pString);
	}
}

void
CMessages::Display()
{
	uint16 outstr[256];
	DefinedState();
	for (uint16 i = 0; i < NUMBIGMESSAGES; i++) {
		InsertNumberInString(BIGMessages[i].m_Stack[0].m_pText, BIGMessages[i].m_Stack[0].m_nNumber[0],
			BIGMessages[i].m_Stack[0].m_nNumber[1], BIGMessages[i].m_Stack[0].m_nNumber[2],
			BIGMessages[i].m_Stack[0].m_nNumber[3], BIGMessages[i].m_Stack[0].m_nNumber[4],
			BIGMessages[i].m_Stack[0].m_nNumber[5], outstr);
		InsertStringInString(outstr, BIGMessages[i].m_Stack[0].m_pString);
		InsertPlayerControlKeysInString(outstr);
		CHud::SetBigMessage(outstr, i);
	}
	InsertNumberInString(BriefMessages[0].m_pText, BriefMessages[0].m_nNumber[0], BriefMessages[0].m_nNumber[1],
		BriefMessages[0].m_nNumber[2], BriefMessages[0].m_nNumber[3], BriefMessages[0].m_nNumber[4],
		BriefMessages[0].m_nNumber[5], outstr);
	InsertStringInString(outstr, BriefMessages[0].m_pString);
	InsertPlayerControlKeysInString(outstr);
	CHud::SetMessage(outstr, BriefMessages[0].m_bAfterFade);
}

void
CMessages::AddMessage(uint16 *msg, uint32 time, uint16 flag)
{
	uint16 outstr[512];
	WideStringCopy(outstr, msg, 256);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);
	int16 i = 0;
	while (i < NUMBRIEFMESSAGES && BriefMessages[i].m_pText != nil)
		i++;
	if (i >= NUMBRIEFMESSAGES)
		return;
	BriefMessages[i].m_pText = msg;
	BriefMessages[i].m_nFlag = flag;
	BriefMessages[i].m_nTime = time;
	BriefMessages[i].m_nStartTime = CTimer::GetTimeInMilliseconds();
	BriefMessages[i].m_nNumber[0] = -1;
	BriefMessages[i].m_nNumber[1] = -1;
	BriefMessages[i].m_nNumber[2] = -1;
	BriefMessages[i].m_nNumber[3] = -1;
	BriefMessages[i].m_nNumber[4] = -1;
	BriefMessages[i].m_nNumber[5] = -1;
	BriefMessages[i].m_pString = nil;
	if (i == 0)
		AddToPreviousBriefArray(BriefMessages[0].m_pText, BriefMessages[0].m_nNumber[0], BriefMessages[0].m_nNumber[1],
			BriefMessages[0].m_nNumber[2], BriefMessages[0].m_nNumber[3], BriefMessages[0].m_nNumber[4],
			BriefMessages[0].m_nNumber[5], BriefMessages[0].m_pString);
}

void
CMessages::AddMessageIfFree(uint16 *msg, uint32 time, uint16 flag)
{
	if (BriefMessages[0].m_pText != nil)
		return;
	uint16 outstr[512];
	WideStringCopy(outstr, msg, 256);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);
	BriefMessages[0].m_pText = msg;
	BriefMessages[0].m_nFlag = flag;
	BriefMessages[0].m_nTime = time;
	BriefMessages[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
	BriefMessages[0].m_nNumber[0] = -1;
	BriefMessages[0].m_nNumber[1] = -1;
	BriefMessages[0].m_nNumber[2] = -1;
	BriefMessages[0].m_nNumber[3] = -1;
	BriefMessages[0].m_nNumber[4] = -1;
	BriefMessages[0].m_nNumber[5] = -1;
	BriefMessages[0].m_pString = nil;
	AddToPreviousBriefArray(msg, -1, -1, -1, -1, -1, -1, nil);
}

void
CMessages::AddMessageJumpQ(uint16 *msg, uint32 time, uint16 flag, uint8 afterFade, uint8 addToBriefs)
{
	uint16 outstr[512];
	WideStringCopy(outstr, msg, 256);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);
	BriefMessages[0].m_pText = msg;
	BriefMessages[0].m_nFlag = flag;
	BriefMessages[0].m_nTime = time;
	BriefMessages[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
	BriefMessages[0].m_nNumber[0] = -1;
	BriefMessages[0].m_nNumber[1] = -1;
	BriefMessages[0].m_nNumber[2] = -1;
	BriefMessages[0].m_nNumber[3] = -1;
	BriefMessages[0].m_nNumber[4] = -1;
	BriefMessages[0].m_nNumber[5] = -1;
	BriefMessages[0].m_pString = nil;
	BriefMessages[0].m_bAfterFade = afterFade;
	if (addToBriefs)
		AddToPreviousBriefArray(msg, -1, -1, -1, -1, -1, -1, nil);
}

void
CMessages::AddMessageSoon(uint16 *msg, uint32 time, uint16 flag)
{
	uint16 outstr[512];
	WideStringCopy(outstr, msg, 256);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);
	if (BriefMessages[0].m_pText != nil) {
		for (int16 i = NUMBRIEFMESSAGES - 1; i > 1; i--)
			BriefMessages[i] = BriefMessages[i - 1];
		BriefMessages[1].m_pText = msg;
		BriefMessages[1].m_nFlag = flag;
		BriefMessages[1].m_nTime = time;
		BriefMessages[1].m_nStartTime = CTimer::GetTimeInMilliseconds();
		BriefMessages[1].m_nNumber[0] = -1;
		BriefMessages[1].m_nNumber[1] = -1;
		BriefMessages[1].m_nNumber[2] = -1;
		BriefMessages[1].m_nNumber[3] = -1;
		BriefMessages[1].m_nNumber[4] = -1;
		BriefMessages[1].m_nNumber[5] = -1;
		BriefMessages[1].m_pString = nil;
	} else {
		BriefMessages[0].m_pText = msg;
		BriefMessages[0].m_nFlag = flag;
		BriefMessages[0].m_nTime = time;
		BriefMessages[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
		BriefMessages[0].m_nNumber[0] = -1;
		BriefMessages[0].m_nNumber[1] = -1;
		BriefMessages[0].m_nNumber[2] = -1;
		BriefMessages[0].m_nNumber[3] = -1;
		BriefMessages[0].m_nNumber[4] = -1;
		BriefMessages[0].m_nNumber[5] = -1;
		BriefMessages[0].m_pString = nil;
		AddToPreviousBriefArray(msg, -1, -1, -1, -1, -1, -1, nil);
	}
}

void
CMessages::ClearMessages()
{
	int16 i, j;
	for (i = 0; i < NUMBIGMESSAGES; i++) {
		for (j = 0; j < 4; j++) {
			BIGMessages[i].m_Stack[j].m_pText = nil;
			BIGMessages[i].m_Stack[j].m_pString = nil;
		}
	}
	for (i = 0; i < NUMBRIEFMESSAGES; i++) {
		BriefMessages[i].m_pText = nil;
		BriefMessages[i].m_pString = nil;
	}
}

void
CMessages::ClearSmallMessagesOnly()
{
	for (int16 i = 0; i < NUMBRIEFMESSAGES; i++) {
		BriefMessages[i].m_pText = nil;
		BriefMessages[i].m_pString = nil;
	}
}

void
CMessages::ClearBigMessagesOnly()
{
	for (int16 i = 0; i < NUMBIGMESSAGES; i++) {
		for (int16 j = 0; j < 4; j++) {
			BIGMessages[i].m_Stack[j].m_pText = nil;
			BIGMessages[i].m_Stack[j].m_pString = nil;
		}
	}
}

void
CMessages::AddBigMessage(uint16 *msg, uint32 time, uint16 style)
{
	uint16 outstr[512];
	WideStringCopy(outstr, msg, 256);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);
	BIGMessages[style].m_Stack[0].m_pText = msg;
	BIGMessages[style].m_Stack[0].m_nFlag = 0;
	BIGMessages[style].m_Stack[0].m_nTime = time;
	BIGMessages[style].m_Stack[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
	BIGMessages[style].m_Stack[0].m_nNumber[0] = -1;
	BIGMessages[style].m_Stack[0].m_nNumber[1] = -1;
	BIGMessages[style].m_Stack[0].m_nNumber[2] = -1;
	BIGMessages[style].m_Stack[0].m_nNumber[3] = -1;
	BIGMessages[style].m_Stack[0].m_nNumber[4] = -1;
	BIGMessages[style].m_Stack[0].m_nNumber[5] = -1;
	BIGMessages[style].m_Stack[0].m_pString = nil;
	if (style == 7)
		AddToPreviousBriefArray(msg, -1, -1, -1, -1, -1, -1, nil);
}

void
CMessages::AddBigMessageQ(uint16 *msg, uint32 time, uint16 style)
{
	uint16 outstr[512];
	WideStringCopy(outstr, msg, 256);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);
	int16 i = 0;
	while (i < 4 && BIGMessages[style].m_Stack[i].m_pText != nil)
		i++;
	if (i >= 4)
		return;
	BIGMessages[style].m_Stack[i].m_pText = msg;
	BIGMessages[style].m_Stack[i].m_nFlag = 0;
	BIGMessages[style].m_Stack[i].m_nTime = time;
	BIGMessages[style].m_Stack[i].m_nStartTime = CTimer::GetTimeInMilliseconds();
	BIGMessages[style].m_Stack[i].m_nNumber[0] = -1;
	BIGMessages[style].m_Stack[i].m_nNumber[1] = -1;
	BIGMessages[style].m_Stack[i].m_nNumber[2] = -1;
	BIGMessages[style].m_Stack[i].m_nNumber[3] = -1;
	BIGMessages[style].m_Stack[i].m_nNumber[4] = -1;
	BIGMessages[style].m_Stack[i].m_nNumber[5] = -1;
	BIGMessages[style].m_Stack[i].m_pString = nil;
	if (style == 7)
		AddToPreviousBriefArray(msg, -1, -1, -1, -1, -1, -1, nil);
}

void
CMessages::AddToPreviousBriefArray(
	uint16 *text, int32 n1, int32 n2, int32 n3, int32 n4, int32 n5, int32 n6, uint16 *string)
{
	uint16 i;
	//! @bug reads behind the array before it tests the index
	for (i = 0; PC_ONLY(i < NUMPREVIOUSBRIEFS &&) PreviousBriefs[i].m_pText != nil && i < NUMPREVIOUSBRIEFS; i++) {
		if (PreviousBriefs[i].m_pText == text && PreviousBriefs[i].m_pString == string) {
			if (i != 0) {
				for (uint32 j = i - 1; j < NUMPREVIOUSBRIEFS + 1 && PreviousBriefs[j].m_pText != nil; j--) {
					PreviousBriefs[j + 1].m_pText = PreviousBriefs[j].m_pText;
					PreviousBriefs[j + 1].m_nNumber[0] = PreviousBriefs[j].m_nNumber[0];
					PreviousBriefs[j + 1].m_nNumber[1] = PreviousBriefs[j].m_nNumber[1];
					PreviousBriefs[j + 1].m_nNumber[2] = PreviousBriefs[j].m_nNumber[2];
					PreviousBriefs[j + 1].m_nNumber[3] = PreviousBriefs[j].m_nNumber[3];
					PreviousBriefs[j + 1].m_nNumber[4] = PreviousBriefs[j].m_nNumber[4];
					PreviousBriefs[j + 1].m_nNumber[5] = PreviousBriefs[j].m_nNumber[5];
					PreviousBriefs[j + 1].m_pString = PreviousBriefs[j].m_pString;
				}
			}
			PreviousBriefs[0].m_pText = text;
			PreviousBriefs[0].m_nNumber[0] = n1;
			PreviousBriefs[0].m_nNumber[1] = n2;
			PreviousBriefs[0].m_nNumber[2] = n3;
			PreviousBriefs[0].m_nNumber[3] = n4;
			PreviousBriefs[0].m_nNumber[4] = n5;
			PreviousBriefs[0].m_nNumber[5] = n6;
			PreviousBriefs[0].m_pString = string;
			return;
		}
	}
	if (i != 0) {
		int16 j = i - 1;
		if (i == NUMPREVIOUSBRIEFS)
			j--;
		while (j >= 0) {
			PreviousBriefs[j + 1] = PreviousBriefs[j];
			j--;
		}
	}
	PreviousBriefs[0].m_pText = text;
	PreviousBriefs[0].m_nNumber[0] = n1;
	PreviousBriefs[0].m_nNumber[1] = n2;
	PreviousBriefs[0].m_nNumber[2] = n3;
	PreviousBriefs[0].m_nNumber[3] = n4;
	PreviousBriefs[0].m_nNumber[4] = n5;
	PreviousBriefs[0].m_nNumber[5] = n6;
	PreviousBriefs[0].m_pString = string;
}

void
CMessages::ClearPreviousBriefArray()
{
	for (int16 i = 0; i < NUMPREVIOUSBRIEFS; i++) {
		PreviousBriefs[i].m_pText = nil;
		PreviousBriefs[i].m_pString = nil;
	}
}

void
CMessages::InsertNumberInString(uint16 *str, int32 n1, int32 n2, int32 n3, int32 n4, int32 n5, int32 n6, uint16 *outstr)
{
	char numStr[10];
	uint16 wNumStr[10];
	if (str == nil) {
		*outstr = '\0';
		return;
	}
	sprintf(numStr, "%d", n1);
	uint32 outLen = strlen(numStr);
	AsciiToUnicode(numStr, wNumStr);
	uint8 i = 0;
	uint32 size = 0;
	for (uint16 *s = str; *s != '\0'; s++)
		size++;
	uint32 c = 0;
	uint32 out = 0;
	while (c < size) {
		if (str[c] == '~' && str[c + 1] == '1' && str[c + 2] == '~') {
			c += 3;
			for (uint32 j = 0; j < outLen; j++, out++)
				outstr[out] = wNumStr[j];
			i++;
			switch (i) {
			case 1: sprintf(numStr, "%d", n2); break;
			case 2: sprintf(numStr, "%d", n3); break;
			case 3: sprintf(numStr, "%d", n4); break;
			case 4: sprintf(numStr, "%d", n5); break;
			case 5: sprintf(numStr, "%d", n6); break;
			case 6: break;
			}
			outLen = strlen(numStr);
			AsciiToUnicode(numStr, wNumStr);
		} else {
			outstr[out++] = str[c++];
		}
	}
	outstr[out] = '\0';
}

void
CMessages::InsertStringInString(uint16 *str1, uint16 *str2)
{
	uint16 tempstr[256];
	if (str1 == nil || str2 == nil)
		return;
	uint16 size1 = 0;
	uint16 size2 = 0;
	uint16 *s;
	for (s = str1; *s != '\0'; s++)
		size1++;
	for (s = str2; *s != '\0'; s++)
		size2++;
	uint16 c = 0;
	uint16 size = size1 + size2;
	uint16 i = 0;
	while (i < size) {
		if (str1[c] == '~' && str1[c + 1] == 'a' && str1[c + 2] == '~') {
			c += 3;
			{
				uint16 j = 0;
				while (j < size2)
					tempstr[i++] = str2[j++];
			}
		} else {
			tempstr[i++] = str1[c++];
		}
	}
	tempstr[i] = '\0';
	for (i = 0; i < size; i++)
		str1[i] = tempstr[i];
	while (i < 256) {
		str1[i] = '\0';
		i++;
	}
}

// replaces tokens such as ~X~ by the characters of the font that show the buttons
void
CMessages::HandleButtonIcons(const uint16 *str, uint16 *out)
{
	if (str == nil)
		return;
	while (*str != '\0') {
		while (*str != '~') {
			*out = *str;
			if (*str == '\0')
				return;
			str++;
			out++;
		}
		str++;
		switch (*str) {
		case 'N': *out++ = 79; break;
		case 'R': *out++ = 83; break;
		case 'L': *out++ = 77; break;
		case 'O': *out++ = 227; break;
		case 'S': *out++ = 225; break;
		case 'T': *out++ = 224; break;
		case 'X': *out++ = 226; break;
		}
		str += 2;
	}
}

// the text of a control for the present pad layout, key of the text: C, number of the layout, name of the control
int32
CMessages::GetTokenPadKeyString(const uint16 *str, uint16 *out)
{
	uint16 key[256];
	memset(key, 0, sizeof(key));
	key[0] = 'C';
	switch (CPad::GetPad(0)->Mode) {
	case 0: key[1] = '0'; break;
	case 1: key[1] = '1'; break;
	case 2: key[1] = '2'; break;
	case 3: key[1] = '3'; break;
	case 4: key[1] = '4'; break;
	case 5: key[1] = '5'; break;
	case 6: key[1] = '6'; break;
	case 7: key[1] = '7'; break;
	case 8: key[1] = '8'; break;
	case 9: key[1] = '9'; break;
	}
	int32 i = 2;
	while (*str != '~')
		str++;
	str++;
	int32 length = 1;
	while (*str != '~') {
		key[i++] = *str;
		str++;
		length++;
	}
	REPLAY(if (GetTokenKeyString(UnicodeToAscii(key) + 2, out)) return length;)
	const uint16 *text = TheText.Get(UnicodeToAscii(key));
	if (text) {
		while (*text != '\0') {
			while (*text != '~') {
				*out = *text;
				if (*text == '\0')
					return length;
				text++;
				out++;
			}
			text++;
			switch (*text) {
			case 'N': *out++ = 79; break;
			case 'R': *out++ = 83; break;
			case 'L': *out++ = 77; break;
			case 'O': *out++ = 227; break;
			case 'S': *out++ = 225; break;
			case 'T': *out++ = 224; break;
			case 'X': *out++ = 226; break;
			}
			text += 2;
		}
	}
	return length;
}

void
CMessages::InsertPlayerControlKeysInString(uint16 *str)
{
	uint16 unused[32]; //! GUESS: unused, inferred from the size of the frame
	uint16 outstr[256];
	uint16 keybuf[256];
	if (str == nil)
		return;
	uint16 size = GetWideStringLength(str);
	uint16 i;
	for (i = 0; i < 256; i++)
		keybuf[i] = '\0';
	uint16 out = 0;
	i = 0;
	while (i < size) {
		if (str[i] == '~' && str[i + 1] == 'k' && str[i + 2] == '~') {
			i += 4;
			memset(keybuf, 0, sizeof(keybuf));
			i = i + GetTokenPadKeyString(&str[i], keybuf) + 1;
			uint16 length = GetWideStringLength(keybuf);
			for (uint16 j = 0; j < length; j++) {
				outstr[out++] = keybuf[j];
				keybuf[j] = '\0';
			}
		} else {
			outstr[out++] = str[i++];
		}
	}
	outstr[out] = '\0';
	uint16 length = GetWideStringLength(outstr);
	for (out = 0; out < length; out++)
		str[out] = outstr[out];
	while (out < 256) {
		str[out] = '\0';
		out++;
	}
}

void
CMessages::AddMessageWithNumber(
	uint16 *key, uint32 time, uint16 flag, int32 n1, int32 n2, int32 n3, int32 n4, int32 n5, int32 n6)
{
	uint16 outstr[512];
	InsertNumberInString(key, n1, n2, n3, n4, n5, n6, outstr);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);
	int16 i = 0;
	while (i < NUMBRIEFMESSAGES && BriefMessages[i].m_pText != nil)
		i++;
	if (i >= NUMBRIEFMESSAGES)
		return;
	BriefMessages[i].m_pText = key;
	BriefMessages[i].m_nFlag = flag;
	BriefMessages[i].m_nTime = time;
	BriefMessages[i].m_nStartTime = CTimer::GetTimeInMilliseconds();
	BriefMessages[i].m_nNumber[0] = n1;
	BriefMessages[i].m_nNumber[1] = n2;
	BriefMessages[i].m_nNumber[2] = n3;
	BriefMessages[i].m_nNumber[3] = n4;
	BriefMessages[i].m_nNumber[4] = n5;
	BriefMessages[i].m_nNumber[5] = n6;
	BriefMessages[i].m_pString = nil;
	if (i == 0)
		AddToPreviousBriefArray(BriefMessages[0].m_pText, BriefMessages[0].m_nNumber[0], BriefMessages[0].m_nNumber[1],
			BriefMessages[0].m_nNumber[2], BriefMessages[0].m_nNumber[3], BriefMessages[0].m_nNumber[4],
			BriefMessages[0].m_nNumber[5], BriefMessages[0].m_pString);
}

void
CMessages::AddMessageJumpQWithNumber(uint16 *key, uint32 time, uint16 flag, int32 n1, int32 n2, int32 n3, int32 n4,
	int32 n5, int32 n6, uint8 addToBriefs)
{
	uint16 outstr[512];
	InsertNumberInString(key, n1, n2, n3, n4, n5, n6, outstr);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);
	BriefMessages[0].m_pText = key;
	BriefMessages[0].m_nFlag = flag;
	BriefMessages[0].m_nTime = time;
	BriefMessages[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
	BriefMessages[0].m_nNumber[0] = n1;
	BriefMessages[0].m_nNumber[1] = n2;
	BriefMessages[0].m_nNumber[2] = n3;
	BriefMessages[0].m_nNumber[3] = n4;
	BriefMessages[0].m_nNumber[4] = n5;
	BriefMessages[0].m_nNumber[5] = n6;
	BriefMessages[0].m_pString = nil;
	if (addToBriefs)
		AddToPreviousBriefArray(key, n1, n2, n3, n4, n5, n6, nil);
}

void
CMessages::AddMessageSoonWithNumber(
	uint16 *key, uint32 time, uint16 flag, int32 n1, int32 n2, int32 n3, int32 n4, int32 n5, int32 n6)
{
	uint16 outstr[512];
	InsertNumberInString(key, n1, n2, n3, n4, n5, n6, outstr);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);
	if (BriefMessages[0].m_pText != nil) {
		for (int16 i = NUMBRIEFMESSAGES - 1; i > 1; i--)
			BriefMessages[i] = BriefMessages[i - 1];
		BriefMessages[1].m_pText = key;
		BriefMessages[1].m_nFlag = flag;
		BriefMessages[1].m_nTime = time;
		BriefMessages[1].m_nStartTime = CTimer::GetTimeInMilliseconds();
		BriefMessages[1].m_nNumber[0] = n1;
		BriefMessages[1].m_nNumber[1] = n2;
		BriefMessages[1].m_nNumber[2] = n3;
		BriefMessages[1].m_nNumber[3] = n4;
		BriefMessages[1].m_nNumber[4] = n5;
		BriefMessages[1].m_nNumber[5] = n6;
		BriefMessages[1].m_pString = nil;
	} else {
		BriefMessages[0].m_pText = key;
		BriefMessages[0].m_nFlag = flag;
		BriefMessages[0].m_nTime = time;
		BriefMessages[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
		BriefMessages[0].m_nNumber[0] = n1;
		BriefMessages[0].m_nNumber[1] = n2;
		BriefMessages[0].m_nNumber[2] = n3;
		BriefMessages[0].m_nNumber[3] = n4;
		BriefMessages[0].m_nNumber[4] = n5;
		BriefMessages[0].m_nNumber[5] = n6;
		BriefMessages[0].m_pString = nil;
		AddToPreviousBriefArray(key, n1, n2, n3, n4, n5, n6, nil);
	}
}

void
CMessages::AddBigMessageWithNumber(
	uint16 *key, uint32 time, uint16 style, int32 n1, int32 n2, int32 n3, int32 n4, int32 n5, int32 n6)
{
	uint16 outstr[512];
	InsertNumberInString(key, n1, n2, n3, n4, n5, n6, outstr);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);
	BIGMessages[style].m_Stack[0].m_pText = key;
	BIGMessages[style].m_Stack[0].m_nFlag = 0;
	BIGMessages[style].m_Stack[0].m_nTime = time;
	BIGMessages[style].m_Stack[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
	BIGMessages[style].m_Stack[0].m_nNumber[0] = n1;
	BIGMessages[style].m_Stack[0].m_nNumber[1] = n2;
	BIGMessages[style].m_Stack[0].m_nNumber[2] = n3;
	BIGMessages[style].m_Stack[0].m_nNumber[3] = n4;
	BIGMessages[style].m_Stack[0].m_nNumber[4] = n5;
	BIGMessages[style].m_Stack[0].m_nNumber[5] = n6;
	BIGMessages[style].m_Stack[0].m_pString = nil;
}

void
CMessages::AddBigMessageWithNumberQ(
	uint16 *key, uint32 time, uint16 style, int32 n1, int32 n2, int32 n3, int32 n4, int32 n5, int32 n6)
{
	uint16 outstr[512];
	InsertNumberInString(key, n1, n2, n3, n4, n5, n6, outstr);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);
	int16 i = 0;
	while (i < 4 && BIGMessages[style].m_Stack[i].m_pText != nil)
		i++;
	if (i >= 4)
		return;
	BIGMessages[style].m_Stack[i].m_pText = key;
	BIGMessages[style].m_Stack[i].m_nFlag = 0;
	BIGMessages[style].m_Stack[i].m_nTime = time;
	BIGMessages[style].m_Stack[i].m_nStartTime = CTimer::GetTimeInMilliseconds();
	BIGMessages[style].m_Stack[i].m_nNumber[0] = n1;
	BIGMessages[style].m_Stack[i].m_nNumber[1] = n2;
	BIGMessages[style].m_Stack[i].m_nNumber[2] = n3;
	BIGMessages[style].m_Stack[i].m_nNumber[3] = n4;
	BIGMessages[style].m_Stack[i].m_nNumber[4] = n5;
	BIGMessages[style].m_Stack[i].m_nNumber[5] = n6;
	BIGMessages[style].m_Stack[i].m_pString = nil;
}

void
CMessages::AddMessageJumpQWithString(uint16 *key, uint32 time, uint16 flag, uint16 *string)
{
	uint16 outstr[512];
	WideStringCopy(outstr, key, 256);
	InsertStringInString(outstr, string);
	InsertPlayerControlKeysInString(outstr);
	GetWideStringLength(outstr);
	BriefMessages[0].m_pText = key;
	BriefMessages[0].m_nFlag = flag;
	BriefMessages[0].m_nTime = time;
	BriefMessages[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
	BriefMessages[0].m_nNumber[0] = -1;
	BriefMessages[0].m_nNumber[1] = -1;
	BriefMessages[0].m_nNumber[2] = -1;
	BriefMessages[0].m_nNumber[3] = -1;
	BriefMessages[0].m_nNumber[4] = -1;
	BriefMessages[0].m_nNumber[5] = -1;
	BriefMessages[0].m_pString = string;
	AddToPreviousBriefArray(key, -1, -1, -1, -1, -1, -1, string);
}

void
CMessages::ClearThisPrint(uint16 *str)
{
	bool equal;
	do {
		equal = false;
		bool found = false;
		int16 i = 0;
		while (i < NUMBRIEFMESSAGES && BriefMessages[i].m_pText != nil && !found) {
			uint16 *str1 = str;
			uint16 *str2 = BriefMessages[i].m_pText;
			while (*str2 == *str1 && !found) {
				str1++;
				str2++;
				if (*str1 == '\0' && *str2 == '\0') {
					found = true;
					equal = true;
				}
			}
			if (!found)
				i++;
		}
		if (found) {
			int16 j;
			if (i == 0) {
				j = 0;
				BriefMessages[0].m_pText = nil;
				while (j < NUMBRIEFMESSAGES - 1 && BriefMessages[j + 1].m_pText != nil) {
					BriefMessages[j] = BriefMessages[j + 1];
					j++;
				}
				BriefMessages[j].m_pText = nil;
				BriefMessages[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
				if (BriefMessages[0].m_pText != nil)
					AddToPreviousBriefArray(BriefMessages[0].m_pText, BriefMessages[0].m_nNumber[0],
						BriefMessages[0].m_nNumber[1], BriefMessages[0].m_nNumber[2], BriefMessages[0].m_nNumber[3],
						BriefMessages[0].m_nNumber[4], BriefMessages[0].m_nNumber[5], BriefMessages[0].m_pString);
			} else {
				BriefMessages[i].m_pText = nil;
				j = i;
				while (j < NUMBRIEFMESSAGES - 1 && BriefMessages[j + 1].m_pText != nil) {
					BriefMessages[j] = BriefMessages[j + 1];
					j++;
				}
				BriefMessages[j].m_pText = nil;
			}
		}
	} while (equal);
}

void
CMessages::ClearThisBigPrint(uint16 *str)
{
	bool equal;
	do {
		equal = false;
		bool found = false;
		int16 style = 0;
		int16 i = 0;
		while (style < NUMBIGMESSAGES && i < 4 && BIGMessages[style].m_Stack[i].m_pText != nil && !found) {
			uint16 *str1 = str;
			uint16 *str2 = BIGMessages[style].m_Stack[i].m_pText;
			while (*str2 == *str1 && !found) {
				str1++;
				str2++;
				if (*str1 == '\0' && *str2 == '\0') {
					found = true;
					equal = true;
				}
			}
			if (!found && ++i == 4) {
				i = 0;
				style++;
			}
		}
		if (found) {
			int16 j;
			if (i == 0) {
				j = 0;
				BIGMessages[style].m_Stack[0].m_pText = nil;
				while (j < 3 && BIGMessages[style].m_Stack[j + 1].m_pText != nil) {
					BIGMessages[style].m_Stack[j] = BIGMessages[style].m_Stack[j + 1];
					j++;
				}
				BIGMessages[style].m_Stack[j].m_pText = nil;
				BIGMessages[style].m_Stack[0].m_nStartTime = CTimer::GetTimeInMilliseconds();
			} else {
				BIGMessages[style].m_Stack[i].m_pText = nil;
				j = i;
				while (j < 3 && BIGMessages[style].m_Stack[j + 1].m_pText != nil) {
					BIGMessages[style].m_Stack[j] = BIGMessages[style].m_Stack[j + 1];
					j++;
				}
				BIGMessages[style].m_Stack[j].m_pText = nil;
			}
		}
	} while (equal);
}

void
CMessages::ClearThisBigPrintNow(uint32 id)
{
	if (BIGMessages[id].m_Stack[0].m_pText != nil)
		ClearThisBigPrint(BIGMessages[id].m_Stack[0].m_pText);
	CHud::m_BigMessage[id][0] = '\0';
	CHud::BigMessageInUse[id] = 0;
}

void
CMessages::ClearAllMessagesDisplayedByGame()
{
	ClearMessages();
	ClearPreviousBriefArray();
	CHud::GetRidOfAllHudMessages();
	CUserDisplay::Pager.ClearMessages();
}

void
CMessages::DisplayAfterFade()
{
	uint16 outstr[256];
	if (BriefMessages[0].m_bAfterFade) {
		DefinedState();
		InsertNumberInString(BriefMessages[0].m_pText, BriefMessages[0].m_nNumber[0], BriefMessages[0].m_nNumber[1],
			BriefMessages[0].m_nNumber[2], BriefMessages[0].m_nNumber[3], BriefMessages[0].m_nNumber[4],
			BriefMessages[0].m_nNumber[5], outstr);
		InsertStringInString(outstr, BriefMessages[0].m_pString);
		InsertPlayerControlKeysInString(outstr);
		CHud::SetMessage(outstr, BriefMessages[0].m_bAfterFade);
	}
}

tBigMessage CMessages::BIGMessages[8]; // 0x65E858
tMessage CMessages::BriefMessages[8]; // 0x65EE58
tPreviousBrief CMessages::PreviousBriefs[20]; // 0x6707F8
