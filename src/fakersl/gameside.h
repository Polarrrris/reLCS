// gameside.h : what the layer needs from the game and the two games call differently. GTA_VCS or GTA_LCS is defined for
// all files (CMakeLists.txt), GAME_ENV begins the names in the environment
#pragma once
#ifdef GTA_VCS
#include "preferences.h"
#define GAME_TITLE "GTA Vice City Stories"
inline bool
IsWideWanted()
{
	return cPreferences::Instance()->GetWidescreen();
}
inline void
FlushTexts()
{
} // this game draws them at once
inline void
SetWideWanted(bool on)
{
	cPreferences::Instance()->Set(PREF_WIDESCREEN, on);
}
#define HAS_TRAILS // the menu of the game can switch them off
inline bool
AreTrailsWanted()
{
	return cPreferences::Instance()->GetTrails();
}
inline void
SetTrailsWanted(bool on)
{
	cPreferences::Instance()->SetTrails(on);
}
enum {
	LANGUAGE_IS_FRENCH = cLanguage::FRENCH,
	LANGUAGE_IS_GERMAN = cLanguage::GERMAN,
	LANGUAGE_IS_ITALIAN = cLanguage::ITALIAN,
	LANGUAGE_IS_SPANISH = cLanguage::SPANISH
};
inline int32
GameLanguage()
{
	return cLanguage::Instance()->language;
}
inline uint16
GameLetter(uint8 c)
{
	return c;
} // from Latin-1 to the letters of the fonts
int32 AddInterruptHandler(int32 cause, int32 (*handler)(int32), int32 next, void *arg); // Timer.cpp
int32 RemoveInterruptHandler(int32 cause, int32 id);
void MainMemoryFree2(void *p);
inline void
FreeGameMemory(void *p)
{
	MainMemoryFree2(p);
}
extern int32 gbInitialisingLanguage;
#else
#include "frontend.h"
#include "font.h"
#define GAME_TITLE "GTA Liberty City Stories"
#include "../extras/settings.h"
inline bool
IsWideWanted()
{
	return CMenuManager::m_PrefsUseWideScreen;
}
inline void
FlushTexts()
{
	CFont::DrawFonts();
}
inline void
SetWideWanted(bool on)
{
	CMenuManager::m_PrefsUseWideScreen = on;
	SetSetting(SETTING_WIDE, on);
}
enum {
	LANGUAGE_IS_FRENCH = CMenuManager::LANGUAGE_FRENCH,
	LANGUAGE_IS_GERMAN = CMenuManager::LANGUAGE_GERMAN,
	LANGUAGE_IS_ITALIAN = CMenuManager::LANGUAGE_ITALIAN,
	LANGUAGE_IS_SPANISH = CMenuManager::LANGUAGE_SPANISH
};
inline int32
GameLanguage()
{
	return CMenuManager::m_PrefsLanguage;
}
inline uint16
GameLetter(uint8 c) // from Latin-1 to the letters of the fonts, the order of Vice City
{
	static const uint8 letters[] = { 0xC0, 0xC1, 0xC2, 0xC4, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB, 0xCC, 0xCD, 0xCE, 0xCF,
		0xD2, 0xD3, 0xD4, 0xD6, 0xD9, 0xDA, 0xDB, 0xDC, 0xDF, 0xE0, 0xE1, 0xE2, 0xE4, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA,
		0xEB, 0xEC, 0xED, 0xEE, 0xEF, 0xF2, 0xF3, 0xF4, 0xF6, 0xF9, 0xFA, 0xFB, 0xFC, 0xD1, 0xF1, 0xBF,
		0xA1 }; // from 128 on
	for (uint32 i = 0; i < sizeof(letters); i++)
		if (letters[i] == c)
			return 128 + i;
	return c;
}
extern "C" {
int32 AddIntcHandler(int32 cause, int32 (*handler)(int32), int32 next, void *arg);
int32 RemoveIntcHandler(int32 cause, int32 id);
}
inline int32
AddInterruptHandler(int32 cause, int32 (*handler)(int32), int32 next, void *arg)
{
	return AddIntcHandler(cause, handler, next, arg);
}
inline int32
RemoveInterruptHandler(int32 cause, int32 id)
{
	return RemoveIntcHandler(cause, id);
}
void MainMemoryFreeAligned(void *p);
inline void
FreeGameMemory(void *p)
{
	MainMemoryFreeAligned(p);
}
extern bool gbInitialisingLanguage;
#endif
