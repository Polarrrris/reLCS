// Credits.cpp: the credits of LCS come from the texts CRxx_yy of the mission text tables CREDxx
#include "credits.h"
#include "game.h"
#include "camera.h"
#include "font.h"
#include "text.h"
#include "timer.h"
#include "frontend.h"
#include "main.h"

void DefinedState();

bool CCredits::bCreditsGoing;
uint32 CCredits::CreditsStartTime;
float CCredits::m_CreditPosition = 0.0f;
int32 CCredits::m_CurrentGroup = 0;
static uint32 gaTextHeights[1000]; // 0x62CD60, name ours: heights of the texts seen so far

// 0x2EB538
void
CCredits::Render()
{
	char str[16];
	uint32 lineoffset;

	if (!bCreditsGoing || FrontEndMenuManager.m_bMenuActive)
		return;

	int32 line = 0;
	CPad::UpdatePads();
	if (CPad::GetPad(0)->GetStartJustDown()) {
		Stop();
		return;
	}
	DefinedState();
	lineoffset = 0;
	if (!CPad::GetPad(0)->NewState.Cross)
		m_CreditPosition += 1.0f;
	else
		m_CreditPosition += 20.0f;

	CFont::SetJustifyOff();
	CFont::SetBackgroundOff();
	CFont::SetCentreSize(400.0f);
	CFont::SetCentreOn();
	CFont::SetPropOn();
	CFont::SetWrapx(400.0f);
	CFont::SetBackgroundOff();
	CFont::SetFontStyle(FONT_STANDARD);
	CFont::SetDropShadowPosition(0);
	CFont::SetDropColor(CRGBA(0, 0, 0, 255));

	m_CurrentGroup = 0;
	for (int32 i = 0; i < TheText.GetNumMissionTexts(); i++) {
		sprintf(str, "CR%02d_%02d", m_CurrentGroup + 1, line + 1);
		if (!TheText.Exists(str)) {
			m_CurrentGroup++;
			line = 0;
			sprintf(str, "CR%02d_%02d", m_CurrentGroup + 1, line + 1);
		}
		uint32 height = PrintCreditText(0.6f, 0.7f, TheText.Get(str), lineoffset, m_CreditPosition);
		if (height != 0)
			gaTextHeights[i] = height;
		else
			height = gaTextHeights[i];
		lineoffset += 14;
		lineoffset += height;
		line++;
	}

	CFont::DrawFonts();
	if (TheCamera.m_WideScreenOn)
		TheCamera.DrawBordersForWideScreen();
	if ((float)(lineoffset + 448) - m_CreditPosition < -10.0f)
		bCreditsGoing = false;
}

// 0x2EB870. Returns the height of the text, 0 while it is not on the screen
uint32
CCredits::PrintCreditText(float scaleX, float scaleY, uint16 *text, uint32 &lineoffset, float scrolloffset)
{
	int32 bottom = 0;
	float y = (float)lineoffset + 458.0f - scrolloffset;
	int32 top = y;

	if (y > -118.0f && y < 438.0f) {
		float alpha = 255.0f;
		if (y < -117.0f) {
			alpha = -117.0f - y;
			alpha = 1.0f - alpha;
			alpha *= 255.0f;
		} else if (y > 437.0f) {
			alpha = y - 437.0f;
			alpha = 1.0f - alpha;
			alpha *= 255.0f;
		}
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::SetScale(scaleX, scaleY);
		CFont::SetDropShadowPosition(0);
		uint8 a = alpha;
		CFont::SetDropColor(CRGBA(0, 0, 0, a));
		CFont::SetColor(CRGBA(220, 220, 220, a));
		CFont::PrintString(240.0f, y - 1.0f, text, &bottom);
		return bottom - top;
	}
	return 0;
}

// 0x2EBA48
void
CCredits::Start(int32 group)
{
	m_CurrentGroup = group;
	StartGroup();
}

// 0x2EBA68
void
CCredits::StartGroup()
{
	char str[16];

	DebugPrintf("Starting credits group %d\n", m_CurrentGroup + 1);
	sprintf(str, "CRED%02d", m_CurrentGroup + 1);
	TheText.LoadMissionText(str);
	bCreditsGoing = true;
	m_CreditPosition = 48.0f;
	CreditsStartTime = CTimer::GetTimeInMilliseconds();
	for (int32 i = 0; i < 1000; i++)
		gaTextHeights[i] = 0;
}

// 0x2EBB38
void
CCredits::Stop()
{
	DebugPrintf("STOPPING CREDITS\n");
	bCreditsGoing = false;
}

// 0x2EBB60
bool
CCredits::AreCreditsDone()
{
	return !bCreditsGoing;
}

// 0x2EBB70
void
CCredits::Init()
{
	Stop();
}
