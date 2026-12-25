// CDate: date and time of a saved game
#pragma once
#include "types.h"
class CDate { public:	// 0x18
	uint32 m_nSecond, m_nMinute, m_nHour;	// 0x0
	uint32 m_nDay, m_nMonth, m_nYear;	// 0xC
	CDate();
	void Clear();			// name ours
	bool IsClear() const;		// name ours
	bool IsValid() const;		// name ours
	bool SetToCurrentTime();	// name ours
	bool operator>(const CDate &right) const;
	bool operator<(const CDate &right) const;
	void PopulateDateFields(int8 &second, int8 &minute, int8 &hour, int8 &day, int8 &month, int16 year);
};
