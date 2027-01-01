// CFont: text output. Names after Vice City
#include "illegalcopy.h"
#include "font.h"
#include "texlist.h"
#include "timer.h"
#include "frontend.h"
#include "streaming.h"
#include "heap.h"
#include "worldstream.h"
#include "volatileram.h"
#ifdef LCS_LIBRW
#include "../extras/keysigns.h"
#endif

void Inflate(void *dst, void *src, uint32 size);
float floorf(float x);

// widths of the characters of one style
struct CFontWidths {
	int16 width[209];
	int16 extra[209]; // 0x1A2
	int16 fixed; // 0x344, used when the text is not proportional
};
extern int32 gFontSpacing[3]; // 38d138, name ours
extern CFontWidths gFontWidths[3]; // 38d148, name ours

union tFontRenderStatePointer {
	CFontRenderState *pRenderState;
	uint16 *pStr;
	uintptr address;
	void Align()
	{
		if (address & 3)
			pStr++;
	}
};
extern CFontRenderState RenderState; // 408418
extern uint32 FontRenderStateBuf[256]; // 408468
extern tFontRenderStatePointer FontRenderStatePointer; // 3d96e4
extern int16 NewLine; // 3d9ca8

void *gFontTexBuffer = nil; // 3d0728, name ours

uint16 *CheckControlCharacter(uint16 *str);
float GetJapaneseWidth(uint16 c, uint8 proportional);

inline bool
IsPunctuation(uint16 c)
{
	if (c == '!' || c == '?' || c == '.' || c == ',' || c == ':' || c == ';')
		return true;
	return false;
}

void
AsciiToUnicode(const char *src, uint16 *dst)
{
	while (*src != '\0') {
		*dst = (uint8)*src++;
		dst++;
	}
	*dst = '\0';
}

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
inline uint16 *
StrcpyInline(uint16 *dst, const uint16 *src)
{
	uint16 *p = dst;
	while (*src != '\0') {
		*p = *src;
		src++;
		p++;
	}
	*p = '\0';
	return dst;
}

inline void
AppendString(const uint16 *src, uint16 *p)
{
	while (*p != '\0')
		p++;
	while (*src != '\0') {
		*p = *src;
		src++;
		p++;
	}
	*p = '\0';
}

uint16 *
UnicodeStrcat(uint16 *dst, const uint16 *append)
{
	AppendString(append, dst);
	return dst;
}

uint16 *
UnicodeStrcpy(uint16 *dst, const uint16 *src)
{
	return StrcpyInline(dst, src);
}

uint16 *
UnicodeMakeUpperCase(uint16 *dst, const uint16 *src)
{
	uint16 *p = dst;
	while (*src != '\0') {
		if (*src >= 'a' && *src <= 'z')
			*p = *src++ + (uint16)('A' - 'a');
		else
			*p = *src++;
		p++;
	}
	*p = '\0';
	return dst;
}

void
CFont::Initialise()
{
	CTexListStore::FindTexListSlot("fonts");
	SetScale(1.0f, 1.0f);
	SetSlantRefPoint(640.0f, 0.0f);
	SetSlant(0.0f);
	SetColor(CRGBA(255, 255, 255, 0));
	SetJustifyOff();
	SetCentreOff();
	SetWrapx(640.0f);
	SetCentreSize(640.0f);
	SetBackgroundOff();
	SetBackgroundColor(CRGBA(128, 128, 128, 128));
	SetBackGroundOnlyTextOff();
	SetPropOn();
	SetFontStyle(FONT_BANK);
	SetRightJustifyWrap(0.0f);
	SetAlphaFade(255.0f);
	SetDropShadowPosition(0);
	SetOutlineColor(CRGBA(0, 0, 0, 0));
	SetOutlineOn(0);
	SetNewLineAdd(0);
	SetNewLineAdd(2);
	if (mspCompressedTexList) {
		cVolatileRam *volatileRam = &cVolatileRam::msInstance;
		volatileRam->AddCallback(MakeVolatileCallback(SuspendHandler));
	}
}

void *CFont::mspCompressedTexList = nil; // 3d0738
int32 gFontTexListSize = 0; // 3d073c, name ours

void
CFont::SuspendHandler(eVolatileCallbackState state)
{
	int32 slot = CTexListStore::FindTexListSlot("fonts");
	if (state == VOLATILE_UNK1 || state == VOLATILE_UNK2) {
		CTexListStore::LoadTexList(slot, nil, nil);
	} else {
		void *buf = cMainMemoryManager::Instance()->Allocate(gFontTexListSize);
		gFontTexBuffer = buf;
		Inflate(buf, mspCompressedTexList, 0x100000);
		CStreaming::ConvertTextureBufferChunk((uint8 *)buf, slot, false);
		CTexListStore::PushCurrentTexList();
		CTexListStore::SetCurrentTexList(slot);
		Sprite[0].SetTexture("font2", "font2m");
		Sprite[1].SetTexture("font1", "font1m");
		Sprite[2].SetTexture("font3", "font3m");
		CTexListStore::PopCurrentTexList();
	}
}

void
CFont::Shutdown()
{
	Sprite[0].Delete();
	Sprite[1].Delete();
	Sprite[2].Delete();
	CTexListStore::LoadTexList(CTexListStore::FindTexListSlot("fonts"), nil, nil);
	void *buf = gFontTexBuffer;
	if (buf) {
		cMainMemoryManager::Instance()->Free(buf);
		gFontTexBuffer = nil;
	}
}

void
CFont::InitPerFrame()
{
	Details.anonymous_25 = 0;
	SetDropShadowPosition(0);
	NewLine = false;
	RenderState.style = -1;
	FontRenderStatePointer.address = (uintptr)FontRenderStateBuf;
}

void
CFont::PrintChar(float x, float y, int16 ch)
{
	uint16 c = ch;
	REPLAY(if (IsKeySign(c + ' ')) {
		DrawKeySign(c + ' ', x, y);
		return;
	})
	if (c < 209) {
		int16 style = RenderState.style;
		if (x < 640.0f && x > 0.0f && y > -12.0f && y < 640.0f) {
			float w = GetJapaneseWidth(c, false) / 32.0f;
			bool bDontPrint = ch == '\0';
			if (!RenderState.proportional && RenderState.rightJustify)
				x += (GetJapaneseWidth(c, false) - GetJapaneseWidth(c, true)) * RenderState.scaleX;
			float du = 1.0f / 16.0f;
			float dv;
			float xoff = ch & 0xF;
			xoff *= du;
			float yoff = ch >> 4;
			if (style == FONT_BANK || style == FONT_STANDARD) {
				dv = 1.0f / 12.8f;
				yoff *= dv;
				w = 0.96f;
				if (!bDontPrint) {
					CFontRenderState &state = RenderState;
					if (state.slant == 0.0f && ch >= 192) {
						float scale = state.scaleY;
						float width =
							scale * (WIDE_LAYOUT(CMenuManager::m_PrefsFogLightEffects) ? 0.54f * 0.9f : 0.54f);
						float size = w * 32.0f;
						CSprite2d::AddToBuffer(
							CRect(x, y + scale * 4.0f, x + width * size, y + scale * 4.0f + scale * 16.0f),
							RenderState.color, xoff, yoff, xoff + 1.0f / 16.0f, yoff, xoff,
							yoff + 1.0f / 12.8f - 1.0f / 64.0f, xoff + 1.0f / 16.0f,
							yoff + 1.0f / 12.8f - 1.0f / 64.0f);
					} else {
						CSprite2d::AddToBuffer(CRect(x, y, x + state.scaleX * 30.72f, y + state.scaleY * 20.0f),
							state.color, xoff, yoff, xoff + du, yoff, xoff, yoff + dv, xoff + du, yoff + dv);
					}
				}
			} else {
				dv = 1.0f / 6.4f;
				yoff *= dv;
				if (!bDontPrint) {
					float width = w * 32.0f;
					CSprite2d::AddToBuffer(CRect(x, y, x + RenderState.scaleX * width, y + RenderState.scaleY * 16.0f),
						RenderState.color, xoff, yoff, xoff + w * du, yoff, xoff, yoff + dv, xoff + w * du, yoff + dv);
				}
			}
		}
	}
}

void
CFont::RenderFontBuffer()
{
	if (!cVolatileRam::msInstance.m_locked) {
		FontRenderStatePointer.pRenderState = (CFontRenderState *)FontRenderStateBuf;
		return;
	}
	tFontRenderStatePointer p;
	p.pRenderState = (CFontRenderState *)FontRenderStateBuf;
	bool bFlash = false;
	bool bBold = false;
	if (FontRenderStatePointer.pRenderState == p.pRenderState)
		return;
	Sprite[RenderState.style].SetRenderState();
	RenderState = *p.pRenderState;
	float textPosX = RenderState.fTextPosX;
	float textPosY = RenderState.fTextPosY;
	CRGBA color;
	color = RenderState.color;
	p.pRenderState++;
	for (; p.pStr < FontRenderStatePointer.pStr; p.pStr++) {
		if (*p.pStr == '\0') {
			p.pStr++;
			if (p.address & 3)
				p.pStr++;
			if (p.pStr >= FontRenderStatePointer.pStr)
				break;
			RenderState = *p.pRenderState;
			textPosX = RenderState.fTextPosX;
			textPosY = RenderState.fTextPosY;
			color = RenderState.color;
			p.pRenderState++;
		}
		if (*p.pStr == '~') {
			p.pStr = ParseToken(p.pStr, color, bFlash, bBold);
			if (bFlash) {
				if (CTimer::GetTimeInMilliseconds() - Details.nFlashTimer > 300) {
					Details.nFlashTimer = CTimer::GetTimeInMilliseconds();
					Details.bFlashState = !Details.bFlashState;
				}
				if (!Details.bFlashState)
					Details.color.a = 255;
				else
					Details.color.a = 0;
			}
			if (!RenderState.bIsShadow && !RenderState.outlineOn)
				RenderState.color = color;
		}
		uint16 c = *p.pStr - ' ';
		if (c == 200)
			c = 94;
		if (c == 201)
			c = 62;
		if (RenderState.bFontHalfTexture REPLAY(&&!IsKeySign(c + ' ')))
			c = FindNewCharacter(c);
		if (RenderState.slant != 0.0f)
			textPosY = RenderState.slant * (RenderState.slantRefX - textPosX) + RenderState.slantRefY;
		PrintChar(textPosX, textPosY, c);
		if (bBold) {
			PrintChar(textPosX + 1.0f, textPosY, c);
			PrintChar(textPosX + 2.0f, textPosY, c);
			textPosX += 2.0f;
		}
		float width = GetJapaneseWidth(c, false) * RenderState.scaleX;
		textPosX *= 4.0f / 3.0f;
		textPosX += floorf(width * (4.0f / 3.0f));
		textPosX *= 0.75f;
		if (c == '\0')
			textPosX += RenderState.fExtraSpace;
	}
	CSprite2d::RenderVertexBuffer();
	FontRenderStatePointer.pRenderState = (CFontRenderState *)FontRenderStateBuf;
}

void
CFont::PrintString(float x, float y, uint32 id, uint16 *start, uint16 *end, float spwidth)
{
	if (RenderState.style != Details.style) {
		RenderFontBuffer();
		RenderState.style = Details.style;
	}
	if (Details.outlineColor.a != 0) {
		CRGBA color = Details.color;
		Details.color = Details.outlineColor;
		Details.outlineOn = 1;
		Details.outlineColor.a = 0;
		Details.dropShadowPosition = 0;
		Details.bIsShadow = false;
		PrintString(x, y, Details.anonymous_25, start, end, spwidth);
		Details.outlineOn = 0;
		Details.color = color;
	} else {
		int16 pos = Details.dropShadowPosition;
		float dropShadowPosition = pos;
		if (dropShadowPosition != 0.0f) {
			CRGBA color = Details.color;
			Details.color = Details.dropColor;
			Details.dropShadowPosition = 0;
			Details.bIsShadow = true;
			if (Details.slant != 0.0f) {
				Details.slantRefX += dropShadowPosition;
				Details.slantRefY += dropShadowPosition;
				PrintString(x + dropShadowPosition * 0.75f, y + dropShadowPosition * (272.0f / 448.0f),
					Details.anonymous_25, start, end, spwidth);
				Details.slantRefX -= dropShadowPosition;
				Details.slantRefY -= dropShadowPosition;
			} else {
				PrintString(x + dropShadowPosition * 0.75f, y + dropShadowPosition * (272.0f / 448.0f),
					Details.anonymous_25, start, end, spwidth);
			}
			Details.color = color;
			Details.dropShadowPosition = pos;
			Details.bIsShadow = false;
		}
	}
	int32 length = end - start;
	uint16 *limit = (uint16 *)&FontRenderStateBuf[240];
	limit -= length;
	if (FontRenderStatePointer.pStr >= limit)
		RenderFontBuffer();
	CFontRenderState *state = FontRenderStatePointer.pRenderState;
	state->fTextPosX = x;
	state->fTextPosY = y;
	state->scaleX = Details.scaleX;
	state->scaleY = Details.scaleY;
	state->color = Details.color;
	state->fExtraSpace = spwidth;
	state->slant = Details.slant;
	state->slantRefX = Details.slantRefX;
	state->slantRefY = Details.slantRefY;
	state->bFontHalfTexture = Details.bFontHalfTexture;
	state->proportional = Details.proportional;
	state->style = Details.style;
	state->bIsShadow = Details.bIsShadow;
	state->outlineOn = Details.outlineOn;
	state->lineSpacing = Details.lineSpacing;
	state->rightJustify = Details.rightJustify;
	FontRenderStatePointer.pRenderState++;
	while (start < end) {
		if (*start == '~') {
			for (uint16 *t = ParseToken(start); start != t;)
				*(FontRenderStatePointer.pStr++) = *(start++);
			if (Details.bFlash) {
				if (CTimer::GetTimeInMilliseconds() - Details.nFlashTimer > 300) {
					Details.nFlashTimer = CTimer::GetTimeInMilliseconds();
					Details.bFlashState = !Details.bFlashState;
				}
				if (!Details.bFlashState)
					Details.color.a = 255;
				else
					Details.color.a = 0;
			}
		} else
			*(FontRenderStatePointer.pStr++) = *(start++);
	}
	*(FontRenderStatePointer.pStr++) = '\0';
	FontRenderStatePointer.Align();
}

void
CFont::PrintStringFromBottom(float x, float y, uint16 *str)
{
	y -= GetNumberLines(x, y, str) * (Details.scaleY * 16.0f + Details.lineSpacing * Details.scaleY);
	if (Details.slant != 0.0f)
		y -= Details.slant * (Details.slantRefX - x) + Details.slantRefY;
	PrintString(x, y, str);
}

void
CFont::PrintString(float xstart, float ystart, uint16 *s, int32 *yEnd)
{
	CRect rect;
	CRGBA outline = Details.outlineColor;
	SetFlashOff();
	Details.anonymous_25++;
	if (Details.style == FONT_BANK)
		s = CheckControlCharacter(s);
	if (Details.background == true) {
		RenderState.color.r = Details.color.r;
		RenderState.color.g = Details.color.g;
		RenderState.color.b = Details.color.b;
		GetNumberLines(xstart, ystart, s);
		GetTextRect(&rect, xstart, ystart, s);
		CSprite2d::mbAspectScalingEnabled = false;
		CSprite2d::SetScaleValues();
		if (Details.centre == true)
			CSprite2d::DrawRect(rect, Details.backgroundColor, true);
		else
			CSprite2d::DrawRect(rect, Details.backgroundColor, true);
		CSprite2d::mbAspectScalingEnabled = true;
		CSprite2d::SetScaleValues();
	}
	float lineLength = 0.0f;
	int16 numSpaces = 0;
	bool first = true;
	float x;
	uint16 *start = s;
	if (Details.centre == true || Details.rightJustify == true)
		x = 0.0f;
	else
		x = xstart;
	float y = ystart;
	if (yEnd)
		*yEnd = (int32)y;
	NewLine = false;
	while (*s != '\0') {
		float width = GetStringWidth(s);
		float xend;
		if (Details.centre == true)
			xend = Details.centreSize;
		else if (Details.rightJustify == true)
			xend = xstart - Details.rightJustifyWrap;
		else
			xend = Details.wrapX;
		if (x + width > xend && !first || NewLine) {
			NewLine = false;
			float spaceWidth;
			if (Details.justify == true && !Details.centre)
				spaceWidth = (Details.wrapX - lineLength) / numSpaces;
			else
				spaceWidth = 0.0f;
			float xleft;
			if (!Details.centre)
				xleft = Details.rightJustify ? xstart - x + GetCharacterSize(0) : xstart;
			else
				xleft = xstart - x * 0.5f;
			PrintString(xleft, y, Details.anonymous_25, start, s, spaceWidth);
			SetOutlineColor(outline);
			start = s;
			if (Details.centre == true || Details.rightJustify == true)
				x = 0.0f;
			else
				x = xstart;
			y += Details.scaleY * 16.0f + Details.scaleY * Details.lineSpacing;
			if (yEnd)
				*yEnd = (int32)y;
			numSpaces = 0;
			lineLength = 0.0f;
			first = true;
		} else {
			NewLine = CheckNewLine(s);
			uint16 *t = GetNextSpace(s);
			if (t[0] == '\0' || t[1] == '\0' && t[0] == ' ') {
				if (t[1] == '\0' && t[0] == ' ')
					t[0] = '\0';
				x += GetStringWidth(s);
				s = t;
				float xleft;
				if (!Details.centre)
					xleft = Details.rightJustify ? xstart - x : xstart;
				else
					xleft = xstart - x * 0.5f;
				PrintString(xleft, y, Details.anonymous_25, start, s, 0.0f);
				SetOutlineColor(outline);
			} else {
				if (!first)
					numSpaces++;
				x += GetStringWidth(s);
				first = false;
				s = t;
				NewLine = CheckNewLine(s);
				if (!NewLine)
					x += GetCharacterSize(*s - ' ');
				lineLength = x;
				s++;
			}
		}
	}
	SetOutlineColor(CRGBA(0, 0, 0, 0));
}

int32
CFont::GetNumberLines(float xstart, float ystart, uint16 *s)
{
	bool first = true;
	int16 n = 0;
	float x;
	if (Details.centre == true || Details.rightJustify == true)
		x = 0.0f;
	else
		x = xstart;
	while (*s != '\0') {
		if (CheckNewLine(s)) {
			n++;
			while (*s == ' ')
				s++;
			s += 3;
			if (Details.centre == true || Details.rightJustify == true)
				x = 0.0f;
			else
				x = xstart;
			first = true;
		}
		float width = GetStringWidth(s);
		float xend = !Details.centre ? Details.wrapX : Details.centreSize;
		if (x + width > xend) {
			const CFontDetails &details = Details;
			if (!first) {
				if (details.centre == true || details.rightJustify == true)
					x = 0.0f;
				else
					x = xstart;
				n++;
				first = true;
				continue;
			}
		}
		uint16 *t = GetNextSpace(s);
		if (*t == '\0') {
			x += GetStringWidth(s);
			s = t;
			do
				n++;
			while (0); //! GUESS: probably a macro, the original has the limits of a loop here
		} else {
			x += GetStringWidth(s);
			s = t;
			x += GetCharacterSize(*s - ' ');
			s++;
		}
		first = false;
	}
	return n;
}

void
CFont::GetTextRect(CRect *rect, float xstart, float ystart, uint16 *s)
{
	int16 numLines = 0;
	float maxlength = 0.0f;
	float x;
	if (Details.centre == true)
		x = 0.0f;
	else
		x = xstart;
	while (*s != '\0') {
		if (CheckNewLine(s)) {
			numLines++;
			while (*s == ' ')
				s++;
			s += 3;
			if (Details.centre == true || Details.rightJustify == true)
				x = 0.0f;
			else
				x = xstart;
			maxlength = 0.0f;
		}
		float width = GetStringWidth(s);
		float xend = !Details.centre ? Details.wrapX : Details.centreSize;
		if (x + width > xend) {
			const CFontDetails &details = Details;
			if (maxlength != 0.0f) {
				if (details.centre == true || details.rightJustify == true)
					x = 0.0f;
				else
					x = xstart;
				maxlength = 0.0f;
				numLines++;
				continue;
			}
		}
		uint16 *t = GetNextSpace(s);
		if (*t == '\0') {
			x += GetStringWidth(s);
			s = t;
			do
				numLines++;
			while (0); //! GUESS: as in GetNumberLines
		} else {
			x += GetStringWidth(s);
			s = t;
			x += GetCharacterSize(*s - ' ');
			s++;
			maxlength = x;
		}
	}
	if (Details.centre == true) {
		if (Details.backgroundOnlyText == true) {
			rect->left = xstart - 4.0f;
			rect->right = xstart + 4.0f;
			rect->bottom = ystart + numLines * (Details.scaleY * 16.0f + Details.scaleY * Details.lineSpacing) + 2.0f;
			rect->top = ystart - 2.0f;
		} else {
			rect->left = xstart - Details.centreSize * 0.5f - 4.0f;
			rect->right = xstart + Details.centreSize * 0.5f + 4.0f;
			rect->bottom = ystart + numLines * (Details.scaleY * 16.0f + Details.scaleY * Details.lineSpacing) + 2.0f;
			rect->top = ystart - 2.0f;
			if (numLines ==
				1) //! FAKE: no effect; a condition that the compiler removes surely stood here, but not this one
				x = 0.0f;
		}
	} else {
		rect->left = xstart - 4.0f;
		rect->right = Details.wrapX;
		rect->bottom = ystart - 4.0f + 4.0f;
		rect->top = ystart + 2.0f + numLines * (Details.scaleY * 16.0f + Details.scaleY * Details.lineSpacing) + 2.0f;
	}
}

#ifdef LCS_LIBRW
float
LetterWidth(uint16 c, int16 style, bool half)
{
	if (half)
		c = CFont::FindNewCharacter(c);
	return c < 209 ? (float)(gFontWidths[style].width[c] + gFontWidths[style].extra[c] + gFontSpacing[style]) : 0.0f;
}
static float
SizeOfSign(uint16 c)
{
	const CFontDetails &d = CFont::Details;
	return GetKeySignWidth(c + ' ', d.style, d.bFontHalfTexture != 0, d.scaleX, d.scaleY);
}
#endif

//! MAYBE: a helper of ours, whether the original had one is not known
inline float
CharacterSize(uint16 c)
{
	REPLAY(if (IsKeySign(c + ' ')) return SizeOfSign(c);)
	if (c >= 209)
		return 0.0f;
	if (CFont::Details.bFontHalfTexture)
		c = CFont::FindNewCharacter(c);
	float size;
	if (CFont::Details.proportional == true) {
		float extra = gFontWidths[CFont::Details.style].extra[c];
		float width = gFontWidths[CFont::Details.style].width[c];
		float w = width + extra + gFontSpacing[CFont::Details.style];
		float scale = CFont::Details.scaleX;
		if (c >= 192)
			size = (w + 4.0f) * scale;
		else
			size = w * scale;
	} else if (IsPunctuation(c + ' ')) {
		float scale = CFont::Details.scaleX * 0.625f;
		size = ((float)gFontWidths[CFont::Details.style].fixed + (float)gFontSpacing[CFont::Details.style]) * scale;
	} else {
		size = ((float)gFontWidths[CFont::Details.style].fixed + (float)gFontSpacing[CFont::Details.style]) *
			CFont::Details.scaleX;
	}
	return size;
}

float
CFont::GetStringWidth(uint16 *s, bool spaces)
{
	float w = 0.0f;
	for (; (*s != ' ' || IsPunctuation(s[1]) || spaces) && *s != '\0'; s++) {
		if (*s == '~') {
			s++;
			while (*s != '~')
				s++;
			s++;
			if (*s == ' ' && !IsPunctuation(s[1]) && !spaces)
				break;
		}
		w *= 4.0f / 3.0f;
		w += floorf(CharacterSize(*s - ' ') * (4.0f / 3.0f));
		w *= 0.75f;
	}
	return w;
}

bool
CFont::CheckNewLine(uint16 *s)
{
	while (*s == ' ')
		s++;
	if (*s == '~') {
		if (s[1] == 'N' || s[1] == 'n')
			return true;
		return false;
	}
	return false;
}

uint16 *
CFont::GetNextSpace(uint16 *s)
{
	for (; (*s != ' ' || IsPunctuation(s[1])) && *s != '\0'; s++) {
		if (*s == '~') {
			s++;
			while (*s != '~')
				s++;
			s++;
			if (*s == ' ' && !IsPunctuation(s[1]))
				break;
		}
	}
	return s;
}

uint16 *
CFont::ParseToken(uint16 *str, CRGBA &color, bool &flash, bool &bold)
{
	uint16 *s = str;
	s++;
	Details.bTokenColor = false;
	if (Details.color.r || Details.color.g || Details.color.b) {
		switch (*s) {
		case 'r':
			color.r = 174;
			color.g = 0;
			color.b = 0;
			Details.bTokenColor = true;
			break;
		case 'g':
			color.r = 75;
			color.g = 151;
			color.b = 75;
			Details.bTokenColor = true;
			break;
		case 'b':
			color.r = 77;
			color.g = 155;
			color.b = 210;
			Details.bTokenColor = true;
			break;
		case 'w':
			color.r = 225;
			color.g = 225;
			color.b = 225;
			Details.bTokenColor = true;
			break;
		case 'h':
			color.r = 255;
			color.g = 255;
			color.b = 255;
			Details.bTokenColor = true;
			break;
		case 'y':
			color.r = 255;
			color.g = 255;
			color.b = 0;
			Details.bTokenColor = true;
			break;
		case 'Y':
			color.r = 255;
			color.g = 227;
			color.b = 79;
			Details.bTokenColor = true;
			break;
		case 'p':
			color.r = 151;
			color.g = 82;
			color.b = 197;
			Details.bTokenColor = true;
			break;
		case 'l':
			color.r = 0;
			color.g = 0;
			color.b = 0;
			Details.bTokenColor = true;
			break;
		case 'q':
			color.r = 199;
			color.g = 144;
			color.b = 203;
			Details.bTokenColor = true;
			break;
		case 't':
			color.r = 86;
			color.g = 212;
			color.b = 146;
			Details.bTokenColor = true;
			break;
		case 'o':
			color.r = 229;
			color.g = 125;
			color.b = 126;
			Details.bTokenColor = true;
			break;
		case 'x':
			color.r = 132;
			color.g = 146;
			color.b = 197;
			Details.bTokenColor = true;
			break;
		case 'f': flash = !flash; break;
		case 'B': bold = !bold; break;
		}
	}
	while (*s != '~')
		s++;
	if (*s == '\0')
		s++;
	return s + 1;
}

uint16 *
CFont::ParseToken(uint16 *str)
{
	CRGBA color = Details.color;
	bool flash = false;
	bool bold = false;
	uint16 *s = ParseToken(str, color, flash, bold);
	Details.bFlash = flash;
	Details.bBold = bold;
	if (Details.bTokenColor)
		Details.color = color;
	return s;
}

void
CFont::DrawFonts()
{
	RenderFontBuffer();
}
void
CFont::SetScale(float x, float y)
{
	Details.scaleX = x;
	Details.scaleY = y;
}
void
CFont::SetSlantRefPoint(float x, float y)
{
	Details.slantRefX = x;
	Details.slantRefY = y;
}
void
CFont::SetSlant(float slant)
{
	Details.slant = slant;
}

void
CFont::SetColor(CRGBA col)
{
	Details.color = col;
	if (Details.alphaFade < 255.0f)
		Details.color.a = Details.color.a * Details.alphaFade / 255.0f;
}

void
CFont::SetFlashOff()
{
	Details.bFlash = false;
}
void
CFont::SetJustifyOn()
{
	Details.justify = true;
	Details.centre = false;
	Details.rightJustify = false;
}
void
CFont::SetJustifyOff()
{
	Details.justify = false;
	Details.rightJustify = false;
}
void
CFont::SetCentreOn()
{
	Details.centre = true;
	Details.justify = false;
	Details.rightJustify = false;
}
void
CFont::SetCentreOff()
{
	Details.centre = false;
}

void
CFont::SetWrapx(float x)
{
	if (x < 0.0f)
		x = 0.0f;
	if (x > 480.0f)
		x = 480.0f;
	Details.wrapX = x;
}

void
CFont::SetCentreSize(float size)
{
	Details.centreSize = size;
}
void
CFont::SetBackgroundOn()
{
	Details.background = true;
}
void
CFont::SetBackgroundOff()
{
	Details.background = false;
}
void
CFont::SetBackgroundColor(CRGBA col)
{
	Details.backgroundColor = col;
}
void
CFont::SetBackGroundOnlyTextOn()
{
	Details.backgroundOnlyText = true;
}
void
CFont::SetBackGroundOnlyTextOff()
{
	Details.backgroundOnlyText = false;
}
void
CFont::SetRightJustifyOn()
{
	Details.rightJustify = true;
	Details.justify = false;
	Details.centre = false;
}
void
CFont::SetRightJustifyOff()
{
	Details.rightJustify = false;
	Details.justify = false;
	Details.centre = false;
}
void
CFont::SetPropOff()
{
	Details.proportional = false;
}
void
CFont::SetPropOn()
{
	Details.proportional = true;
}

void
CFont::SetFontStyle(int16 style)
{
	if (style == FONT_HEADING) {
		Details.style = style;
		Details.bFontHalfTexture = true;
	} else {
		Details.style = style;
		Details.bFontHalfTexture = false;
	}
}

void
CFont::SetRightJustifyWrap(float wrap)
{
	if (wrap < 0.0f)
		wrap = 0.0f;
	if (wrap > 480.0f)
		wrap = 480.0f;
	Details.rightJustifyWrap = wrap;
}

void
CFont::SetAlphaFade(float fade)
{
	Details.alphaFade = fade;
}

void
CFont::SetDropColor(CRGBA col)
{
	Details.dropColor = col;
	if (Details.alphaFade < 255.0f)
		Details.dropColor.a = Details.color.a * Details.alphaFade / 255.0f;
}

void
CFont::SetOutlineColor(CRGBA col)
{
	Details.outlineColor = col;
	if (Details.alphaFade < 255.0f)
		Details.outlineColor.a = Details.outlineColor.a * Details.alphaFade / 255.0f;
}

void
CFont::SetOutlineOn(int32 on)
{
	Details.outlineOn = on;
}
void
CFont::SetNewLineAdd(int32 spacing)
{
	Details.lineSpacing = spacing;
}
void
CFont::SetDropShadowPosition(int16 pos)
{
	Details.dropShadowPosition = pos;
}

int16
CFont::FindNewCharacter(int16 c)
{
	if (c >= 33 && c <= 58)
		return c - 6;
	if (c >= 65 && c <= 90)
		return c - 38;
	if (c >= 96 && c <= 127)
		return c - 43;
	if (c >= 128 && c <= 159)
		return c - 75;
	if (c == 190)
		return 90;
	if (c == 175)
		return 87;
	if (c == 184)
		return 88;
	if (c == 187)
		return 89;
	if (c == 31)
		return 88;
	if (c == 87)
		return 87;
	if (c >= 27 && c <= 30)
		return 2;
	if (c >= 180 && c <= 255)
		c = 2;
	else
		return c;
	return c;
}

// puts a prefix before the text when it has character 159
uint16 *
CheckControlCharacter(uint16 *str)
{
	PC_ONLY(static)
	uint16 buf[2048]; // its address is returned: on the PS2 the stack still holds the text when CFont reads it
	uint16 prefix[4];
	int32 i = 0;
	uint16 *s = str;
	while (*s != '\0')
		s++;
	uint16 *result = str;
	for (s = result; *s != '\0'; s++, i++) {
		if (*s == 159) {
			result = buf;
			result[0] = '\0';
			AsciiToUnicode("S", prefix);
			UnicodeStrcpy(result, str);
			result[i] = '\0';
			UnicodeStrcat(result, prefix);
			UnicodeStrcat(result, prefix);
			UnicodeStrcat(result, s + 1);
			return result;
		}
	}
	return result;
}

float
GetJapaneseWidth(uint16 c, uint8 proportional)
{
	REPLAY(if (IsKeySign(c + ' ')) return GetKeySignWidth(
			   c + ' ', RenderState.style, RenderState.bFontHalfTexture != 0, RenderState.scaleX, RenderState.scaleY) /
			RenderState.scaleX;)
	if (c >= 209)
		return 0.0f;
	if (RenderState.proportional == true || proportional) {
		float extra = gFontWidths[RenderState.style].extra[c];
		float width = gFontWidths[RenderState.style].width[c];
		float w = width + extra + gFontSpacing[RenderState.style];
		if (c >= 192)
			w += 4.0f;
		return w;
	}
	if (IsPunctuation(c + ' '))
		return (float)gFontWidths[RenderState.style].fixed * 0.625f + (float)gFontSpacing[RenderState.style];
	return (float)gFontWidths[RenderState.style].fixed + (float)gFontSpacing[RenderState.style];
}

float
CFont::GetCharacterSize(uint16 c)
{
	REPLAY(if (IsKeySign(c + ' ')) return SizeOfSign(c);)
	if (c >= 209)
		return 0.0f;
	if (Details.bFontHalfTexture)
		c = CFont::FindNewCharacter(c);
	if (Details.proportional == true) {
		float extra = gFontWidths[Details.style].extra[c];
		float width = gFontWidths[Details.style].width[c];
		float w = width + extra + gFontSpacing[Details.style];
		float scale = Details.scaleX;
		if (c >= 192)
			return (w + 4.0f) * scale;
		return w * scale;
	}
	if (IsPunctuation(c + ' ')) {
		float scale = Details.scaleX * 0.625f;
		return ((float)gFontWidths[Details.style].fixed + (float)gFontSpacing[Details.style]) * scale;
	}
	return ((float)gFontWidths[Details.style].fixed + (float)gFontSpacing[Details.style]) * Details.scaleX;
}

int32 gFontSpacing[3] = { 4, -2, 2 }; // 0x38D138
CFontWidths gFontWidths[3] = {
	{ { 15, 6, 8, 24, 22, 28, 28, 2, 8, 8, 12, 24, 8, 10, 8, 12, 24, 8, 22, 20, 24, 22, 22, 22, 24, 22, 8, 8, 22, 22,
		  24, 16, 28, 26, 20, 22, 22, 18, 18, 24, 22, 4, 16, 20, 18, 26, 20, 24, 20, 24, 22, 24, 20, 20, 26, 32, 26, 26,
		  20, 10, 12, 8, 22, 18, 6, 26, 20, 22, 22, 18, 18, 24, 22, 4, 16, 20, 18, 26, 20, 24, 20, 24, 22, 24, 20, 20,
		  26, 32, 26, 26, 20, 10, 12, 8, 22, 18, 26, 26, 26, 26, 26, 26, 26, 22, 18, 18, 18, 18, 8, 8, 10, 10, 26, 20,
		  24, 24, 24, 24, 24, 22, 24, 20, 20, 20, 20, 26, 22, 20, 26, 26, 26, 26, 26, 26, 26, 22, 18, 18, 18, 18, 8, 8,
		  10, 10, 26, 20, 24, 24, 24, 24, 24, 22, 24, 20, 20, 20, 20, 26, 22, 24, 24, 8, 16, 10, 8, 28, 8, 8, 18, 16,
		  10, 28, 8, 28, 24, 6, 16, 22, 18, 24, 4, 14, 10, 26, 14, 16, 26, 12, 2, 16, 16, 32, 19, 19, 19, 19, 19, 19,
		  19, 19, 24, 19, 19, 19, 19, 19, 19, 19, 19 },
		{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 2, 0, 0, 0, 0, 0, 0, -2, 0, -2, -2, 0, 0, 0, 0, -2, -2, -2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 2, 0, 0, 0, 0, 0, 0, -2, 0, -2, -2, 0, 0, 0, 0, -2, -2, -2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -2, 0, -2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -2,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
		28 },
	{ { 10, 12, 20, 24, 28, 30, 28, 12, 14, 14, 20, 24, 12, 16, 10, 28, 26, 20, 24, 24, 26, 24, 24, 24, 24, 24, 12, 12,
		  22, 22, 24, 24, 32, 28, 24, 26, 26, 24, 22, 28, 26, 10, 22, 26, 22, 30, 28, 28, 26, 30, 26, 26, 28, 26, 26,
		  32, 26, 26, 26, 14, 18, 14, 22, 22, 14, 22, 22, 23, 22, 22, 18, 22, 22, 10, 12, 20, 10, 28, 20, 22, 22, 22,
		  20, 22, 20, 20, 20, 30, 20, 22, 20, 16, 10, 16, 20, 0, 28, 28, 28, 28, 28, 28, 32, 26, 24, 24, 24, 24, 14, 14,
		  18, 16, 30, 28, 28, 28, 28, 28, 28, 20, 30, 26, 26, 26, 26, 28, 26, 22, 22, 22, 22, 22, 22, 22, 32, 22, 22,
		  22, 22, 22, 14, 14, 18, 16, 22, 20, 22, 22, 22, 22, 22, 22, 24, 20, 20, 20, 20, 22, 22, 22, 26, 12, 18, 18,
		  12, 32, 12, 12, 18, 18, 18, 32, 12, 32, 28, 10, 22, 28, 24, 28, 10, 26, 16, 30, 16, 20, 30, 18, 14, 18, 24,
		  32, 30, 30, 30, 30, 24, 28, 24, 20, 24, 20, 20, 22, 20, 20, 10, 10, 10 },
		{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -2, 0, 0,
			0, -2, -2, 0, 0, 2, 0, 0, 0, 0, -2, -2, 0, 0, 0, -2, -2, -2, 0, -2, 0, -2, 0, 0, 0, 0, 0, 0, 0, 0, -2, -2,
			0, 0, -2, 0, -2, 1, 0, -2, 0, 0, 0, 0, -2, 0, 0, 0, -2, 0, 0, -2, 0, -2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, -2, -2, -2, -2, 0, 0, -2, 0, 0, 0, 0, -2, -2, -2, -2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0 },
		28 },
	{ { 15, 8, 0, 0, 18, 0, 22, 8, 13, 13, 0, 0, 7, 0, 8, 22, 18, 17, 18, 18, 20, 18, 18, 18, 18, 18, 8, 18, 18, 18, 18,
		  18, 15, 18, 18, 8, 18, 18, 13, 28, 18, 18, 18, 18, 18, 18, 20, 18, 19, 30, 18, 18, 18, 18, 18, 18, 0, 18, 0,
		  28, 18, 18, 18, 18, 0, 8, 8, 8, 8, 0, 18, 18, 18, 18, 0, 18, 0, 0, 18, 18, 18, 18, 0, 0, 20, 30, 18, 8, 9, 9,
		  18, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		  0, 0, 0, 0, 0, 0, 0, 0, 0 },
		{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
		22 }
}; // 0x38D148
tFontRenderStatePointer FontRenderStatePointer; // 0x3D96E4
int16 NewLine; // 0x3D9CA8
CFontDetails CFont::Details; // 0x4083B0
CFontRenderState RenderState; // 0x408418
CSprite2d CFont::Sprite[3]; // 0x408458
uint32 FontRenderStateBuf[256]; // 0x408468
