#include "statlines.h"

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

// Data that is declared elsewhere; values from the original executable (pc/data.py)
char gStatString[256]; // 0x427890
