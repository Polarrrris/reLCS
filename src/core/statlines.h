// Statistics page of the menu. Parameter meaning proven by BuildStatLine
#pragma once
#include "text.h"
#include "frontend.h"
enum eStatType {
	STAT_INT,
	STAT_FLOAT,
	STAT_PERCENT,
	STAT_MONEY,
	STAT_DEGREES
}; // names ours; order = jump tables 3b9b70/3b9b90
extern char gStatString[256];  // 427890, name ours
extern uint16 gUString[256];  // 427990
extern uint16 gUString2[256];  // 427b90, name ours
void AsciiToUnicode(const char *src, uint16 *dst);
uint16 *UnicodeStrcat(uint16 *dst, const uint16 *src);
uint16 *UnicodeStrcpy(
	uint16 *dst, const uint16 *src); // both return something: proven by the register use of the callers
char *UnicodeToAscii(uint16 *src);
char *UnicodeToAnsi(uint16 *src);
