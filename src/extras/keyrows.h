// KeyRows.cpp: the pages of the menu for keyboard and mouse, and the names of the keys in the texts of the game
#pragma once
#include "types.h"
#include "../skel/keys.h"
struct sGraphicsPage;
enum { OWN_SENSITIVITY = 200, OWN_INVERT, OWN_MOUSEAIM, OWN_STANDARDKEYS, OWN_LINK = 220, OWN_KEY = 300 };
const sGraphicsPage &GetKeyPage(int32 page); // 0: the mouse, then those of the keys, order of eKeyPage
bool GetKeyPreference(int32 id, int32 *value); // false: not one of these
bool SetKeyPreference(int32 id, int32 value);
eKeyLanguage KeyLanguage(int32 language); // of GameLanguage()
const char *FindKeyRowText(const char *key, int32 language); // without the first four letters; nil: not one of these
// the control TOKEN of the texts, as keyboard and mouse have it. false: a controller is in use, or not known
bool GetTokenKeyString(const char *token, uint16 *out);
