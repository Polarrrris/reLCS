// CMessages. Layouts from CMessages::Init and AddMessage
#pragma once
#include "types.h"
struct tMessage { // 0x30
	uint16 *m_pText; // 0x0
	uint16 m_nFlag; // 0x4
	uint32 m_nTime; // 0x8
	uint32 m_nStartTime; // 0xC
	int32 m_nNumber[6]; // 0x10
	uint16 *m_pString; // 0x28
	uint8 m_bAfterFade; // 0x2C, name ours: shown by DisplayAfterFade
};
struct tBigMessage {
	tMessage m_Stack[4];
};
struct tPreviousBrief { // 0x20
	uint16 *m_pText;
	int32 m_nNumber[6]; // 0x4
	uint16 *m_pString; // 0x1C
};
enum { NUMBIGMESSAGES = 8, NUMBRIEFMESSAGES = 8, NUMPREVIOUSBRIEFS = 20 };
class CMessages {
public:
	static tBigMessage BIGMessages[NUMBIGMESSAGES]; // 65e858
	static tMessage BriefMessages[NUMBRIEFMESSAGES]; // 65ee58
	static tPreviousBrief PreviousBriefs[NUMPREVIOUSBRIEFS]; // 6707f8
	static void Init();
	static uint16 GetWideStringLength(uint16 *src);
	static void WideStringCopy(uint16 *dst, uint16 *src, uint16 size);
	static bool WideStringCompare(uint16 *str1, uint16 *str2, uint16 size);
	static void Process();
	static void Display();
	static void AddMessage(uint16 *msg, uint32 time, uint16 flag);
	static void AddMessageIfFree(uint16 *msg, uint32 time, uint16 flag);
	static void AddMessageJumpQ(uint16 *msg, uint32 time, uint16 flag, uint8 afterFade, uint8 addToBriefs);
	static void AddMessageSoon(uint16 *msg, uint32 time, uint16 flag);
	static void ClearMessages();
	static void ClearSmallMessagesOnly();
	static void ClearBigMessagesOnly();
	static void AddBigMessage(uint16 *msg, uint32 time, uint16 style);
	static void AddBigMessageQ(uint16 *msg, uint32 time, uint16 style);
	static void AddToPreviousBriefArray(
		uint16 *text, int32 n1, int32 n2, int32 n3, int32 n4, int32 n5, int32 n6, uint16 *string);
	static void ClearPreviousBriefArray();
	static void InsertNumberInString(
		uint16 *str, int32 n1, int32 n2, int32 n3, int32 n4, int32 n5, int32 n6, uint16 *outstr);
	static void InsertStringInString(uint16 *str1, uint16 *str2);
	static void HandleButtonIcons(const uint16 *str, uint16 *out);
	static int32 GetTokenPadKeyString(const uint16 *str, uint16 *out);
	static void InsertPlayerControlKeysInString(uint16 *str);
	static void AddMessageWithNumber(
		uint16 *key, uint32 time, uint16 flag, int32 n1, int32 n2, int32 n3, int32 n4, int32 n5, int32 n6);
	static void AddMessageJumpQWithNumber(uint16 *key, uint32 time, uint16 flag, int32 n1, int32 n2, int32 n3, int32 n4,
		int32 n5, int32 n6, uint8 addToBriefs);
	static void AddMessageSoonWithNumber(
		uint16 *key, uint32 time, uint16 flag, int32 n1, int32 n2, int32 n3, int32 n4, int32 n5, int32 n6);
	static void AddBigMessageWithNumber(
		uint16 *key, uint32 time, uint16 style, int32 n1, int32 n2, int32 n3, int32 n4, int32 n5, int32 n6);
	static void AddBigMessageWithNumberQ(
		uint16 *key, uint32 time, uint16 style, int32 n1, int32 n2, int32 n3, int32 n4, int32 n5, int32 n6);
	static void AddMessageJumpQWithString(uint16 *key, uint32 time, uint16 flag, uint16 *string);
	static void ClearThisPrint(uint16 *str);
	static void ClearThisBigPrint(uint16 *str);
	static void ClearThisBigPrintNow(uint32 id);
	static void ClearAllMessagesDisplayedByGame();
	static void DisplayAfterFade();
};
