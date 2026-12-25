// CCredits
#pragma once
#include "types.h"
class CCredits { public:
	static bool bCreditsGoing;
	static uint32 CreditsStartTime;
	static float m_CreditPosition;	// 3d7cc0, name ours
	static int32 m_CurrentGroup;	// 3d7cc4
	static void Init();
	static void Start(int32 group);
	static void StartGroup();
	static void Stop();
	static bool AreCreditsDone();
	static void Render();
	static uint32 PrintCreditText(float scaleX, float scaleY, uint16 *text, uint32 &lineoffset, float scrolloffset);
};
