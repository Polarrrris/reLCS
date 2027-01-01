// MenuKeys.cpp: the menu names the keys in the place of the buttons while keyboard and mouse are used
#pragma once
#include "types.h"
// one MENUHINT_ at the bottom of the menu, as CMenuManager::DrawHint. false: a controller is used or there is no key
// for it, nothing was drawn
bool DrawHintWithKey(int32 hint, float x, float y, int32 *width);
