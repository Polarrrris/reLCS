// The player's own music tracks (new in LCS, from the PSP version; the PS2 version has the code but no tracks). All
// names are ours
#pragma once
#include "singleton.h"
#include "basestring.h"
#include "stl.h"
class cUserTracks : public base::cSingleton<cUserTracks> {
public: // size 0x58
	struct sSong {
		base::cStringT<char> name;
		int32 skip;
	}; // size 0xC
	struct sEntry {
		int32 unk_0, unk_4;
		~sEntry() {}
	}; // 8 bytes, never filled
	bool m_bActive; // 0xC
	int32 m_state, unk_14, unk_18;
	_STL::vector<sSong> m_songs; // 0x1C
	_STL::vector<sEntry> m_entries; // 0x2C
	_STL::vector<int32> m_order; // 0x3C, indices of m_songs
	int32 m_current; // 0x4C, index of m_order
	int32 unk_50, unk_54;
	cUserTracks(); // 183960
	// the destructor 183FC0 is made by the compiler
	void Clear(); // 1839D0
	int32 GetState(); // 183AD0
	void SetActive(bool active); // 183AD8
	bool IsActive(); // 183AE0
	bool HasTracks(); // 183AF0; the table calls it SocialClubServices::getInstance
	void Reset(); // 183B50
	void NextTrack(); // 183BA0
	void PreviousTrack(); // 183C80
	int32 GetTrackNameLength(); // 183D60
	sSong &GetSong(); // 183D98
	int32 GetCurrentTrack(); // 183DC0
	uint16 *GetTrackName(); // 183DC8
	bool IsEmpty(); // 183F60
};
namespace _STL {
template<> struct __type_traits<cUserTracks::sSong> {
	typedef __false_type is_trivial;
};
template<> struct __type_traits<cUserTracks::sEntry> {
	typedef __false_type is_trivial;
};
}
