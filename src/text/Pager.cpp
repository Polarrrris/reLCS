// CPager: messages of the pager. Names after Vice City
#include "onscreentimer.h"
#include "messages.h"
#include "hud.h"
#include "timer.h"
#include "camera.h"

void
CPager::Init()
{
	for (int32 i = 0; i < NUMPAGERMESSAGES; i++)
		m_messages[i].m_pText = nil;
	m_nNumDisplayLetters = 8;
}

void
CPager::Process()
{
	if (m_messages[0].m_pText != nil && m_messages[0].m_nCurrentPosition >= (int32)m_messages[0].m_nStringLength) {
		m_messages[0].m_pText = nil;
		int16 i = 0;
		while (i < NUMPAGERMESSAGES - 1 && m_messages[i + 1].m_pText != nil) {
			m_messages[i] = m_messages[i + 1];
			i++;
		}
		m_messages[i].m_pText = nil;
		if (m_messages[0].m_pText != nil)
			CMessages::AddToPreviousBriefArray(m_messages[0].m_pText, m_messages[0].m_nNumber[0],
				m_messages[0].m_nNumber[1], m_messages[0].m_nNumber[2], m_messages[0].m_nNumber[3],
				m_messages[0].m_nNumber[4], m_messages[0].m_nNumber[5], nil);
	}
	Display();
	if (m_messages[0].m_pText != nil) {
		if (TheCamera.m_WideScreenOn == true || !CHud::m_Wants_To_Draw_Hud || CHud::m_BigMessage[0][0] ||
			CHud::m_BigMessage[2][0])
			RestartCurrentMessage();
		else if (CTimer::GetTimeInMilliseconds() > m_messages[0].m_nTimeToChangePosition) {
			m_messages[0].m_nTimeToChangePosition = CTimer::GetTimeInMilliseconds() + m_messages[0].m_nSpeedMs;
			m_messages[0].m_nCurrentPosition++;
		}
	}
}

void
CPager::Display()
{
	uint16 outstr1[256];
	uint16 outstr2[256];
	uint16 i = 0;
	if (m_messages[0].m_pText != nil) {
		CMessages::InsertNumberInString(m_messages[0].m_pText, m_messages[0].m_nNumber[0], m_messages[0].m_nNumber[1],
			m_messages[0].m_nNumber[2], m_messages[0].m_nNumber[3], m_messages[0].m_nNumber[4],
			m_messages[0].m_nNumber[5], outstr1);
		bool end = false;
		while (i < m_nNumDisplayLetters && !end) {
			int32 pos = m_messages[0].m_nCurrentPosition + i;
			if (pos < 0) {
				outstr2[i] = ' ';
				i++;
			} else if (outstr1[pos] != '\0') {
				outstr2[i] = outstr1[pos];
				i++;
			} else
				end = true;
		}
	}
	outstr2[i] = '\0';
	CHud::SetPagerMessage(outstr2);
}

void
CPager::ClearMessages()
{
	for (int32 i = 0; i < NUMPAGERMESSAGES; i++)
		m_messages[i].m_pText = nil;
}

void
CPager::RestartCurrentMessage()
{
	if (m_messages[0].m_pText != nil) {
		m_messages[0].m_nCurrentPosition = -(m_nNumDisplayLetters + 10);
		m_messages[0].m_nTimeToChangePosition = CTimer::GetTimeInMilliseconds() + m_messages[0].m_nSpeedMs;
	}
}
