#include "frontend.h"
#include "pad.h"
#include "dmaudio.h"
#include "usertracks.h"
#include "radiostations.h"
#include "menupointer.h"
#include "menuentries.h"
#include "keyrows.h"
#include "../skel/sdlinput.h"
#include "../skel/keys.h"

void WindowToPicture(float *x, float *y); // PictureManager.cpp

enum { SCREEN_W = 480, SCREEN_H = 272, ROW_MIDDLE = 7, ROW_HALF = 9, BAR_TOP = 226 };
struct sPointer {
	float x, y; // as the rows of the menu have them
	bool moved, down, clicked;
};

static bool
GetPointer(sPointer *p)
{
	if (!SkelInputPointer(&p->x, &p->y, &p->moved, &p->down, &p->clicked))
		return false;
	WindowToPicture(&p->x, &p->y);
	p->x *= SCREEN_W;
	p->y *= SCREEN_H;
	return true;
}

// The button goes down in this tick. CPad::Update reads the pad again in the next one
static void
Press(int16 CControllerState::*button)
{
	CPad *pad = CPad::GetPad(0);
	pad->OldState.*button = 0;
	pad->NewState.*button = 255;
}

// ----- the bar at the bottom
enum { NUM_WORDS = 7 };
static CVector2D gWords[NUM_WORDS];

void
SeeBarWord(int32 id, float x, float y)
{
	gWords[id - 1] = CVector2D(x, y);
}

static int32
FindWordAt(const sPointer &p) // 1 to 7; 0: none
{
	enum { BEFORE = 6, LONGEST = 90 };
	int32 best = 0;
	for (int32 i = 0; i < NUM_WORDS; i++) {
		const CVector2D &w = gWords[i];
		if (Abs(p.y - (w.y + ROW_MIDDLE)) <= ROW_HALF && p.x >= w.x - BEFORE && p.x < w.x + LONGEST &&
			(best == 0 || w.x > gWords[best - 1].x))
			best = i + 1;
	}
	return best;
}

static void
ChooseWord(int32 id)
{
	static const int8 pages[2][NUM_WORDS] = { { MENUPAGE_MAP, MENUPAGE_BRIEFS, MENUPAGE_NEW_GAME, MENUPAGE_STATS,
												  MENUPAGE_CONTROLLER, MENUPAGE_SOUND, MENUPAGE_DISPLAY },
		{ MENUPAGE_MAP, MENUPAGE_BRIEFS, MENUPAGE_NEW_GAME, MENUPAGE_STATS, MENUPAGE_SOUND, MENUPAGE_DISPLAY,
			MENUPAGE_CONTROLLER } };
	CMenuManager &m = FrontEndMenuManager;
	if (m.m_nMenuBar == id)
		return;
	m.m_nMenuBar = id;
	m.m_nCurrScreen = pages[CMenuManager::m_PrefsLanguage == CMenuManager::LANGUAGE_SPANISH][id - 1];
	m.unk_5B0 = 0;
	m.ResetFades();
	DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
}

// ----- the rows
static bool
IsRow(int32 i)
{
	const CMenuManager &m = FrontEndMenuManager;
	const CMenuEntry &e = aScreens[m.m_nCurrScreen].m_aEntries[i];
	if (e.m_Action == MENUACTION_NOTHING || e.m_Action == MENUACTION_LABEL || e.m_EntryName[0] == '\0')
		return false;
	const bool slots = m.m_nCurrScreen == MENUPAGE_CHOOSE_LOAD_SLOT || m.m_nCurrScreen == MENUPAGE_CHOOSE_DELETE_SLOT;
	return !slots || m.m_nSlotAction != 0 || e.m_Action != MENUACTION_SLOT; // no card: only the way back
}

static int32
FindRowAt(const sPointer &p) // -1: none
{
	enum { LEFT = 40, RIGHT = 440, RIGHT_OF_CHOICES = SCREEN_W };
	const CMenuEntry *e = aScreens[FrontEndMenuManager.m_nCurrScreen].m_aEntries;
	int32 best = -1;
	float nearest = ROW_HALF;
	for (int32 i = 0; i < NUM_MENUROWS; i++) {
		if (!IsRow(i) || p.x < LEFT || p.x >= (e[i].m_Align == MENUALIGN_RIGHT ? RIGHT_OF_CHOICES : RIGHT))
			continue;
		const float distance = Abs(p.y - (e[i].m_Y + ROW_MIDDLE));
		if (distance < nearest) {
			nearest = distance;
			best = i;
		}
	}
	return best;
}

static bool
HasChoices(int32 action) // the cross does nothing there, left and right do
{
	switch (action) {
	case MENUACTION_VIBRATION:
	case MENUACTION_INVERTLOOK:
	case MENUACTION_CTRLCONFIG:
	case MENUACTION_CTRLDISPLAY:
	case MENUACTION_SUBTITLES:
	case MENUACTION_WIDESCREEN:
	case MENUACTION_OUTPUT:
	case MENUACTION_RADIO:
	case MENUACTION_LANGUAGE:
	case MENUACTION_RADARMODE:
	case MENUACTION_HUD:
	case MENUACTION_SWAPNIPPLE: return true;
	}
	return HasOwnChoices(action);
}

// Eight boxes, each an eighth. true: it was one of these rows
static bool
ClickSlider(int32 action, float x)
{
	enum { BOXES_LEFT = 252, BOX = 10, NUM_BOXES = 8 };
	if (action != MENUACTION_BRIGHTNESS && action != MENUACTION_MUSICVOLUME && action != MENUACTION_SFXVOLUME)
		return false;
	const float box = (x - BOXES_LEFT) / BOX;
	if (box <= -1.0f || box >= NUM_BOXES)
		return true;
	const int32 value = box < 0.0f ? 0 : (int32)box + 1;
	switch (action) {
	case MENUACTION_BRIGHTNESS:
		CMenuManager::m_PrefsBrightness = 128 + 32 * value;
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
		break;
	case MENUACTION_MUSICVOLUME:
		CMenuManager::m_PrefsMusicVolume = Min(16 * value, 127);
		DMAudio.SetMusicMasterVolume(CMenuManager::m_PrefsMusicVolume);
		break;
	case MENUACTION_SFXVOLUME:
		CMenuManager::m_PrefsSfxVolume = Min(16 * value, 127);
		DMAudio.SetEffectsMasterVolume(CMenuManager::m_PrefsSfxVolume);
		DMAudio.PlayFrontEndSound(SOUND_FRONTEND_AUDIO_TEST, 0);
		break;
	}
	return true;
}

// The pictures of the radio stations, as CMenuManager::Draw puts them
static bool
ClickStation(const sPointer &p)
{
	enum { LEFT = 120, TOP = 128, STEP_X = 48, STEP_Y = 44, SIZE = 44 };
	static const int8 stations[2][5] = { { RADIO_HEAD, RADIO_DOUBLE_CLEF, RADIO_KJAH, RADIO_RISE_FM, RADIO_LIPS_106 },
		{ RADIO_DEL_MUNDO, RADIO_MSX_98, RADIO_FLASHBACK_FM, RADIO_LIBERTY_JAM, RADIO_LCFR } };
	if (FrontEndMenuManager.m_nCurrScreen != MENUPAGE_SOUND)
		return false;
	for (int32 i = 0; i < 2; i++)
		for (int32 k = 0; k < 5; k++) {
			const float x = p.x - (LEFT + STEP_X * k), y = p.y - (TOP + STEP_Y * i);
			if (x < 0.0f || x >= SIZE || y < 0.0f || y >= SIZE)
				continue;
			cUserTracks::Instance()->SetActive(false);
			CMenuManager::m_PrefsRadioStation = stations[i][k];
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
			DMAudio.SetRadioInCar(stations[i][k]);
			DMAudio.PlayFrontEndTrack(stations[i][k], 1, 0);
			return true;
		}
	return false;
}

// Statistics and briefs run while up or down is held: so long for one step of the wheel
static void
RunTexts()
{
	enum { TICKS = 8 };
	static int32 left;
	const int32 steps = SkelInputWheel();
	if (steps != 0)
		left = steps * TICKS;
	if (left == 0)
		return;
	Press(left > 0 ? &CControllerState::DPadUp : &CControllerState::DPadDown);
	left += left > 0 ? -1 : 1;
}

void
HandlePointer()
{
	static bool again; // the click that led into the page is also for what is there
	CMenuManager &m = FrontEndMenuManager;
	CPad *pad = CPad::GetPad(0);
	const bool first = again;
	again = false;
	if (KeysWaiting() >= 0) { // KeyRows.cpp: the next key is for that
		if (IsOwnPage(m.m_nCurrScreen))
			pad->NewState = pad->OldState;
		else
			KeysWait(-1);
		return;
	}
	const bool texts = m.m_nCurrScreen == MENUPAGE_STATS || m.m_nCurrScreen == MENUPAGE_BRIEFS;
	const bool map = m.m_nCurrScreen == MENUPAGE_MAP;
	SkelInputTakeWheel(m.m_bPageActive && (texts || map));
	sPointer p;
	if (m.m_bNoController || m.m_nTextAlpha != 255 || !GetPointer(&p))
		return;
	if (!m.m_bPageActive) {
		if (!p.clicked || m.m_bSaveMenu)
			return;
		if (const int32 word = FindWordAt(p))
			ChooseWord(word);
		else if (p.y < BAR_TOP) {
			Press(&CControllerState::Cross);
			again = true;
		}
		return;
	}
	if (map)
		return; // MovePointerOnMap
	if (texts) {
		RunTexts();
		return;
	}
	if (m.m_bAdjustingScreen) {
		if (p.clicked)
			Press(&CControllerState::Cross);
		return;
	}
	const bool clicked = p.clicked || first;
	if (clicked && ClickStation(p))
		return;
	const int32 row = p.moved || clicked ? FindRowAt(p) : -1;
	if (row < 0)
		return;
	if (row != m.m_nCurrOption) {
		m.m_nCurrOption = row;
		m.m_bOptionActive = false;
		m.ResetFrame();
		if (!clicked)
			DMAudio.PlayFrontEndSound(SOUND_FRONTEND_ENTER_OR_ADJUST, 0);
	}
	const CMenuEntry &entry = aScreens[m.m_nCurrScreen].m_aEntries[row];
	const int32 action = entry.m_Action;
	if (action >= OWN_KEY) {
		if (p.x >= entry.m_X)
			ChooseKey(Min((int32)((p.x - entry.m_X) / KEY_PLACE), MAX_KEYS - 1));
		if (clicked)
			Press(&CControllerState::Cross);
		return;
	}
	if (!clicked || ClickSlider(action, p.x))
		return;
	Press(HasChoices(action) ? &CControllerState::DPadRight : &CControllerState::Cross);
}

bool
MovePointerOnMap(bool free, CVector2D *place)
{
	enum { CLICK = 3, WHEEL = 30, VISIBLE = 130, LARGEST = 449, MIDDLE_X = 240, MIDDLE_Y = 114 };
	static bool pulling;
	static float last[2], way;
	CMenuManager &m = FrontEndMenuManager;
	sPointer p;
	bool click = false;
	if (!GetPointer(&p) || !free) {
		pulling = false;
		return false;
	}
	if (p.clicked && p.y < BAR_TOP) {
		pulling = true;
		way = 0.0f;
		last[0] = p.x;
		last[1] = p.y;
	}
	bool moved = false;
	if (pulling) {
		const float x = p.x - last[0], y = p.y - last[1];
		way += Abs(x) + Abs(y);
		if (way > CLICK) {
			m.m_fMapCenterX += x;
			m.m_fMapCenterY += y;
			moved = true;
		}
		last[0] = p.x;
		last[1] = p.y;
		if (!p.down) {
			pulling = false;
			click = way <= CLICK;
			*place = CVector2D(p.x, p.y);
		}
	}
	const float scaleY = m.GetMapScaleY();
	if (const int32 steps = SkelInputWheel()) { // what is under the pointer stays there
		const float size = Clamp(m.m_fMapSize + steps * WHEEL, (float)m.GetMinMapSize(), LARGEST / scaleY);
		const float larger = size / m.m_fMapSize;
		m.m_fMapCenterX = p.x + (m.m_fMapCenterX - p.x) * larger;
		m.m_fMapCenterY = p.y + (m.m_fMapCenterY - p.y) * larger;
		m.m_fMapSize = size;
		moved = true;
	}
	if (moved) {
		const float mostX = m.m_fMapSize - VISIBLE, mostY = m.m_fMapSize * scaleY - VISIBLE;
		m.m_fMapCenterX = Clamp(m.m_fMapCenterX, MIDDLE_X - mostX, MIDDLE_X + mostX);
		m.m_fMapCenterY = Clamp(m.m_fMapCenterY, MIDDLE_Y - mostY, MIDDLE_Y + mostY);
		m.m_fMapCursorX = m.m_fMapCursorY = 0.0f;
	}
	return click;
}
