// KeySigns.cpp: pictures of keys and of the mouse in the texts of the game, as the font has them for the buttons of the
// controller. Nothing comes from a file: they are drawn from simple shapes and the letters of the font
#pragma once
#include "types.h"

enum {
	FIRST_KEY_SIGN = 0xE000, // + a key of skel/keys.h: one character of a text
	SIGN_MOUSE = 0xE800, // the mouse moves
	SIGN_WHEEL
};
inline bool
IsKeySign(uint16 c)
{
	return c >= FIRST_KEY_SIGN;
}
uint16 *AddKeySign(uint16 *text, int32 key); // the character and the 0 after it; result: where the 0 is
// for Font.cpp: style, half: of the text. The place is that of a letter
float GetKeySignWidth(uint16 sign, int16 style, bool half, float scaleX, float scaleY);
void DrawKeySign(uint16 sign, float x, float y);
float LetterWidth(uint16 c, int16 style, bool half); // Font.cpp: of a proportional letter, before the scale
