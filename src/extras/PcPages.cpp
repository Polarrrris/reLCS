// The pages of the menu in the PC style: the picture behind them without the black bar for the help, and the rows as in
// III and Vice City, their names on the left and the values on the right, a bar behind the chosen one.
// CMenuManager::Draw asks here for each row; where the PS2 has it stays in aScreens
#include "frontend.h"
#include "font.h"
#include "text.h"
#include "render.h"
#include "sprite2d.h"
#include "usertracks.h"
#include "radiostations.h"
#include "menuentries.h"
#include "keyrows.h"
#include "pcmenu.h"

// The same places as in reVCS. They stay as wide as on a 4:3 screen
enum { TOP = 52, BOTTOM = 244, SPACING = 15, BEYOND = 10 };
static const float LETTERS_X = 0.44f, LETTERS_Y = 0.95f; // as wide and as tall as those of Vice City's menu
static const CRGBA gBlue(118, 176, 220, 255), gWhite(255, 255, 255, 255);

extern int32 gHalfColours2D; // DrawImmediate.cpp
static void
DrawBright(const CRect &rect, const CRGBA &colour) // as bright as a text in this colour
{
	gHalfColours2D = 0;
	CSprite2d::DrawRect(rect, colour, true);
	gHalfColours2D = 1;
}

static bool
IsWide()
{
	return WIDE_LAYOUT(CMenuManager::m_PrefsUseWideScreen);
}

float
PcTextX(float x)
{
	return IsPcMenu() ? 240.0f + (x - 240.0f) * 0.8f : x;
}
float
PcTall()
{
	return IsPcMenu() ? 40.0f : 0.0f;
}
float
PcMapDown()
{
	return IsPcMenu() ? 24.0f : 0.0f;
}
int32
PcPadDown()
{
	return IsPcMenu() ? PC_PAD_DOWN : 0;
}

// ----- the letters. The bold ones have no "-" and no "%"
enum { DASH_BEFORE = 1, DASH = 4, DASH_AFTER = 2, DASH_WIDTH = DASH_BEFORE + DASH + DASH_AFTER };

static void
SetLetters(float wider, float scale)
{
	CFont::SetFontStyle(FONT_HEADING);
	CFont::SetScale(LETTERS_X * wider * scale * (IsWide() ? 0.9f : 1.0f), LETTERS_Y * scale);
}

static uint32
CopyPart(const uint16 *from, uint16 *to, uint32 size) // up to a dash; the number of letters
{
	uint32 n = 0;
	for (; from[n] && from[n] != '-' && n < size - 1; n++)
		to[n] = from[n];
	to[n] = 0;
	return n;
}

static float
WidthOf(const uint16 *text, float wider, float scale)
{
	uint16 part[128];
	float width = 0.0f;
	SetLetters(wider, scale);
	while (*text) {
		text += CopyPart(text, part, ARRAY_SIZE(part));
		if (part[0])
			width += CFont::GetStringWidth(part, true);
		if (*text == '-') {
			width += DASH_WIDTH * scale;
			text++;
		}
	}
	return width;
}

float
PcTextWidth(const uint16 *text)
{
	return WidthOf(text, 1.0f, 1.0f);
}

void
PrintPcText(const uint16 *string, float x, float y, float most, int32 align, float scale)
{
	uint16 text[128], part[128];
	uint32 n = 0;
	for (; string[n] && n < ARRAY_SIZE(text) - 1 && !(string[n] == ' ' && string[n + 1] == '%'); n++)
		text[n] = string[n];
	text[n] = 0;
	float wider = 1.0f, width = WidthOf(text, wider, scale);
	if (width > most) {
		wider = most / width;
		width = WidthOf(text, wider, scale);
	}
	if (align != PC_LEFT)
		x -= align == PC_MIDDLE ? width / 2 : width;
	CFont::SetCentreOff();
	CFont::SetRightJustifyOff();
	CFont::SetJustifyOff();
	CFont::SetWrapx(640.0f);
	CFont::SetDropShadowPosition(1);
	CFont::SetDropColor(CRGBA(0, 0, 0, 255));
	for (const uint16 *s = text; *s;) {
		s += CopyPart(s, part, ARRAY_SIZE(part));
		if (part[0]) {
			CFont::PrintString(x, y, part);
			x += CFont::GetStringWidth(part, true);
		}
		if (*s == '-') {
			const float top = y + 6.0f * scale, left = x + DASH_BEFORE * scale;
			const CRect dash(left, top, left + DASH * scale, top + 2.0f * scale);
			const CRect shadow(dash.left + 0.7f, dash.top + 0.7f, dash.right + 0.7f, dash.bottom + 0.7f);
			CSprite2d::DrawRect(shadow, CRGBA(0, 0, 0, 255), true);
			DrawBright(dash, CFont::Details.color);
			x += DASH_WIDTH * scale;
			s++;
		}
	}
}

// ----- where the rows are
static int32
NumRows(const CMenuScreen &screen)
{
	int32 num = 0;
	while (num < NUM_MENUROWS && screen.m_aEntries[num].m_Action != MENUACTION_NOTHING)
		num++;
	return num;
}

void
GetPcRow(int32 screen, int32 row, sPcRow *r)
{
	const CMenuScreen &page = aScreens[screen];
	const CMenuEntry &entry = page.m_aEntries[row];
	const int32 num = NumRows(page);
	const bool pad = screen == MENUPAGE_CONTROLLER, radio = screen == MENUPAGE_SOUND;
	const bool own = IsOwnPage(screen) && num > 2; // the others are questions
	r->left = IsWide() ? 70.0f : 56.0f;
	r->right = 480.0f - r->left;
	r->scale = 1.0f;
	r->half = SPACING / 2.0f;
	r->centred = false;
	if (pad || radio || own || screen == MENUPAGE_DISPLAY) {
		// "back" stands below the picture of the controller or the signs of the radio stations
		const bool keys = own && page.m_aEntries[0].m_Action >= OWN_KEY;
		const int32 bottom = keys ? 228 : pad ? 96 : radio ? 112 : BOTTOM, top = pad ? 46 : TOP;
		const int32 even = pad || radio ? num - 1 : num;
		const float spacing = Min((float)SPACING, (float)(bottom - top) / Max(even - 1, 1));
		r->y = row < even ? top + row * spacing : BOTTOM;
		r->scale = spacing / SPACING;
		r->half = spacing / 2;
	} else if (screen == MENUPAGE_CHOOSE_LOAD_SLOT || screen == MENUPAGE_CHOOSE_DELETE_SLOT ||
		screen == MENUPAGE_CHOOSE_SAVE_SLOT)
		r->y = 70 + SPACING * (row - (page.m_aEntries[0].m_Action == MENUACTION_LABEL));
	else {
		r->centred = true;
		r->y = screen == MENUPAGE_NEW_GAME ? 100 + row * SPACING : entry.m_Y;
	}
}

float
KeysLeft(const sPcRow &r)
{
	return r.left + (r.right - r.left) * 0.4f;
}

// ----- the drawing
// The lower part of the picture is the black bar for the help. What is above it fills the screen in the same
// proportions
void
DrawPcBackground()
{
	CMenuManager &m = FrontEndMenuManager;
	const float part = 0.82f, left = 0.0f, right = part;
	const uint8 wide = CMenuManager::m_PrefsUseWideScreen;
	CMenuManager::m_PrefsUseWideScreen = true;
	CSprite2d::SetScaleValues();
	m.m_aFrontEndSprites[MENUSPRITE_BACKGROUND].Draw(
		CRect(0.0f, 0.0f, 480.0f, 272.0f), gWhite, left, 0.0f, right, 0.0f, left, part, right, part);
	CMenuManager::m_PrefsUseWideScreen = wide;
	CSprite2d::SetScaleValues();
}

bool
DrawPcPage()
{
	CMenuManager &m = FrontEndMenuManager;
	if (!IsPcMenu() || !m.m_bTexturesLoaded)
		return false;
	m.m_nTextAlpha = m.m_nMenuFadeAlpha = 255; // the pages do not fade
	if (m.m_nCurrScreen == MENUPAGE_MAP)
		m.PrintMap();
	else
		DrawPcBackground();
	return true;
}

// Behind what is chosen
void
DrawPcBar(const sPcRow &r)
{
	const float middle = RowMiddle(r);
	CSprite2d::DrawRect(
		CRect(r.left - BEYOND, middle - r.half, r.right + BEYOND, middle + r.half), CRGBA(255, 255, 255, 80), true);
}

// One bar beside the other, from low to high
static void
DrawSlider(const sPcRow &r, float position, const CRGBA &on)
{
	enum { NUM = 8, STEP = PC_SLIDER_WIDTH / NUM, WIDTH = 5, LOWEST = 3, TALL = 10 };
	const CRGBA off(on.r / 4, on.g / 4, on.b / 4, 255);
	const float bottom = r.y + 12.5f, shadow = 1.0f;
	for (int32 i = 0; i < NUM; i++) {
		const float x = r.right - PC_SLIDER_WIDTH + i * STEP + STEP - WIDTH,
					tall = LOWEST + (float)(TALL - LOWEST) * i / (NUM - 1);
		CSprite2d::DrawRect(
			CRect(x + shadow, bottom - tall + shadow, x + WIDTH + shadow, bottom + shadow), CRGBA(0, 0, 0, 255), true);
		DrawBright(CRect(x, bottom - tall, x + WIDTH, bottom), (i + 0.5f) / NUM < position ? on : off);
	}
}

static void
DrawStations()
{
	enum { LEFT = 120, STEP_X = 48, STEP_Y = 44, SIZE = 44, TOP_OF_SIGNS = 128 + PC_RADIO_DOWN };
	static const struct {
		int8 station, sprite;
	} signs[] = { { RADIO_HEAD, MENUSPRITE_HEADRADIO }, { RADIO_DOUBLE_CLEF, MENUSPRITE_DOUBLECLEF },
		{ RADIO_KJAH, MENUSPRITE_KJAH }, { RADIO_RISE_FM, MENUSPRITE_RISE }, { RADIO_LIPS_106, MENUSPRITE_LIPS },
		{ RADIO_DEL_MUNDO, MENUSPRITE_RADIODELMUNDO }, { RADIO_MSX_98, MENUSPRITE_MSX },
		{ RADIO_FLASHBACK_FM, MENUSPRITE_FLASHBACK }, { RADIO_LIBERTY_JAM, MENUSPRITE_LIBERTYJAM },
		{ RADIO_LCFR, MENUSPRITE_LIBERTYFREE } };
	for (int32 i = 0; i < (int32)ARRAY_SIZE(signs); i++) {
		const bool chosen =
			CMenuManager::m_PrefsRadioStation == signs[i].station && !cUserTracks::Instance()->IsActive();
		FrontEndMenuManager.m_aFrontEndSprites[signs[i].sprite].Draw(
			LEFT + i % 5 * STEP_X, TOP_OF_SIGNS + i / 5 * STEP_Y, SIZE, SIZE, chosen ? gWhite : CRGBA(25, 32, 52, 255));
	}
}

bool
DrawPcRow(int32 row, uint16 *name, uint16 *value, int32 pass)
{
	const CMenuManager &m = FrontEndMenuManager;
	if (!IsPcMenu())
		return false;
	const CMenuEntry &entry = aScreens[m.m_nCurrScreen].m_aEntries[row];
	const bool slot = entry.m_SaveSlot >= 2 && entry.m_SaveSlot <= 9,
			   chosen = row == m.m_nCurrOption && m.m_bPageActive;
	const bool noCard = slot && m.m_nCardMessage != 0 &&
		(m.m_nCurrScreen == MENUPAGE_CHOOSE_LOAD_SLOT || m.m_nCurrScreen == MENUPAGE_CHOOSE_DELETE_SLOT);
	if (noCard || m.m_nCurrScreen == MENUPAGE_LOADING_IN_PROGRESS)
		return true;
	sPcRow r;
	GetPcRow(m.m_nCurrScreen, row, &r);
	uint16 text[128]; // without the colon that the names have
	uint32 n = 0;
	for (; name[n] && n < ARRAY_SIZE(text) - 1; n++)
		text[n] = name[n];
	while (!slot && n > 0 && (text[n - 1] == ':' || text[n - 1] == ' '))
		n--;
	text[n] = 0;
	const float middle = (r.left + r.right) / 2, width = r.right - r.left;
	if (pass == 0) {
		if (!chosen)
			return true;
		sPcRow bar = r;
		if (r.centred) {
			const float half = Min(PcTextWidth(text), width) / 2;
			bar.left = middle - half;
			bar.right = middle + half;
		}
		DrawPcBar(bar);
		return true;
	}
	CRGBA colour = chosen ? gWhite : gBlue;
	if (IsOwnEntryDark(entry.m_Action))
		colour = chosen ? CRGBA(128, 128, 128, 255) : CRGBA(39, 59, 73, 255);
	CFont::SetColor(colour);
	if (r.centred) {
		PrintPcText(text, middle, r.y, width, PC_MIDDLE, r.scale);
		return true;
	}
	const float valueWidth = value ? Min(WidthOf(value, 1.0f, r.scale), width / 2) : 0.0f;
	const bool keys = entry.m_Action >= OWN_KEY;
	PrintPcText(
		text, r.left, r.y, keys ? KeysLeft(r) - r.left - BEYOND : width - valueWidth - BEYOND, PC_LEFT, r.scale);
	if (value)
		PrintPcText(value, r.right, r.y, width / 2, PC_RIGHT, r.scale);
	if (keys)
		DrawOwnKeys(entry.m_Action, KeysLeft(r), r.y, chosen);
	switch (entry.m_Action) {
	case MENUACTION_BRIGHTNESS: DrawSlider(r, (CMenuManager::m_PrefsBrightness - 128.0f) / 256.0f, colour); break;
	case MENUACTION_MUSICVOLUME: DrawSlider(r, CMenuManager::m_PrefsMusicVolume / 128.0f, colour); break;
	case MENUACTION_SFXVOLUME: DrawSlider(r, CMenuManager::m_PrefsSfxVolume / 128.0f, colour); break;
	case MENUACTION_RADIO: DrawStations(); break;
	}
	return true;
}
