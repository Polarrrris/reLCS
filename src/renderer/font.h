// CFont (static, state in CFont::Details)
#pragma once
#include "types.h"
#include "volatilestate.h"
#include "rgba.h"
#include "sprite2d.h"
enum { FONT_BANK = 0, FONT_STANDARD = 1, FONT_HEADING = 2 };	// numbers seen in the calls

// what the text that follows is to look like, 0x64
struct CFontDetails {
	CRGBA color;	// 0x0
	float scaleX;	// 0x4
	float scaleY;	// 0x8
	float slant;	// 0xC
	float slantRefX;	// 0x10
	float slantRefY;	// 0x14
	uint8 justify;	// 0x18
	uint8 centre;	// 0x19
	uint8 rightJustify;	// 0x1A
	uint8 background;	// 0x1B
	uint8 backgroundOnlyText;	// 0x1C
	uint8 proportional;	// 0x1D
	uint8 bIsShadow;	// 0x1E
	uint8 bFlash;	// 0x1F
	uint8 bBold;	// 0x20
	float alphaFade;	// 0x24
	CRGBA backgroundColor;	// 0x28
	float wrapX;	// 0x2C
	float centreSize;	// 0x30
	float rightJustifyWrap;	// 0x34
	int16 style;	// 0x38
	uint8 bFontHalfTexture;	// 0x3A
	int32 unk_3C;
	int16 dropShadowPosition;	// 0x40
	CRGBA dropColor;	// 0x44
	uint8 bFlashState;	// 0x48
	uint32 nFlashTimer;	// 0x4C
	uint8 bTokenColor;	// 0x50, a token of the text has changed the colour
	uint32 anonymous_25;	// 0x54, number of printed texts
	CRGBA outlineColor;	// 0x58
	int32 outlineOn;	// 0x5C
	int32 lineSpacing;	// 0x60
};

// head of each text in the buffer, 0x3C
struct CFontRenderState {
	int32 unk_0;
	float fTextPosX;	// 0x4
	float fTextPosY;	// 0x8
	float scaleX;	// 0xC
	float scaleY;	// 0x10
	CRGBA color;	// 0x14
	float fExtraSpace;	// 0x18
	float slant;	// 0x1C
	float slantRefX;	// 0x20
	float slantRefY;	// 0x24
	uint8 bIsShadow;	// 0x28
	uint8 bFontHalfTexture;	// 0x29
	uint8 proportional;	// 0x2A
	int16 style;	// 0x2C
	int32 outlineOn;	// 0x30
	int32 lineSpacing;	// 0x34
	uint8 rightJustify;	// 0x38
};

class CFont { public:
	static CFontDetails Details;	// 4083b0
	static CSprite2d Sprite[3];	// 408458
	static void *mspCompressedTexList;	// 3d0738
	static void Initialise();
	static void SuspendHandler(eVolatileCallbackState state);
	static void Shutdown();
	static void InitPerFrame();
	static void PrintChar(float x, float y, int16 c);
	static void RenderFontBuffer();
	static void PrintString(float x, float y, uint32 id, uint16 *start, uint16 *end, float spwidth);
	static int32 GetNumberLines(float x, float y, uint16 *str);
	static void GetTextRect(CRect *rect, float x, float y, uint16 *str);
	static bool IsNewLine(uint16 *str);	// 166630, name ours
	static uint16 *GetNextSpace(uint16 *str);	// 1666a0
	static uint16 *ParseToken(uint16 *str, CRGBA &color, bool &flash, bool &bold);
	static uint16 *ParseToken(uint16 *str);
	static void SetFlashOff();
	static void SetOutlineOn(int32 on);	// 166e30, name ours
	static void SetLineSpacing(int32 spacing);	// 166e40, name ours
	static int16 FindNewCharacter(int16 c);
	static float GetCharacterSize(uint16 c);
	static void SetScale(float x, float y);
	static void SetColor(CRGBA col);
	static void SetPropOn();
	static void SetPropOff();
	static void SetCentreOn();
	static void SetCentreSize(float size);	// 166bc8
	static void SetJustifyOn();
	static void SetJustifyOff();
	static void SetBackgroundOff();	// 166be8
	static void SetBackGroundOnlyTextOff();	// 166c40
	static void SetWrapx(float x);
	static void SetRightJustifyOn();
	static void SetRightJustifyOff();
	static void SetRightJustifyWrap(float wrap);
	static void SetDropColor(CRGBA col);	// 166d30
	static void SetDropShadowPosition(int16 pos);	// 166e50
	static void PrintStringFromBottom(float x, float y, uint16 *str);
	static void SetFontStyle(int16 style);
	static void PrintString(float x, float y, uint16 *str, int32 *unk = nil);
	static void SetSlantRefPoint(float x, float y);
	static void SetSlant(float slant);
	static void SetCentreOff();	// 166b78, name after Vice City as the following without an entry in the tables
	static void SetBackgroundOn();	// 166bd8
	static void SetBackgroundColor(CRGBA col);	// 166bf8
	static void SetBackGroundOnlyTextOn();	// 166c30
	static void SetAlphaFade(float fade);	// 166d20
	static void SetOutlineColor(CRGBA col);
	static void DrawFonts();
	static float GetStringWidth(uint16 *str, bool spaces = false);
};
void AsciiToUnicode(const char *src, uint16 *dst);
char *UnicodeToAnsi(uint16 *src);
uint16 *UnicodeStrcpy(uint16 *dst, const uint16 *src);
uint16 *UnicodeMakeUpperCase(uint16 *dst, const uint16 *src);
