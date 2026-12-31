// cUserTracks (0x183960-0x184188): the player's own music (new in LCS). The PS2 version never fills the list
#include "usertracks.h"
#include "musicmanager.h"
#include "text.h"
#include "statlines.h"

namespace base {
template<> cUserTracks *cSingleton<cUserTracks>::mspInstance = nil; // 3d0884
// 16af10: in the original at the end of MusicManager.cpp (made by the compiler from the template)
template<> void
cSingleton<cUserTracks>::CreateInstance()
{
	mspInstance = new cUserTracks;
	cResidentList::Instance()->Add(mspInstance);
}
}

uint16 gUserTrackName[64]; // 40a0f0, also used by MusicManager.cpp

cUserTracks::cUserTracks() : m_bActive(false), unk_14(0), unk_18(0), unk_54(0) { m_state = GetState(); }

void
cUserTracks::Clear()
{
	m_songs.erase_all();
	m_entries.erase_all();
	m_order.erase_all();
	m_current = 0;
	unk_54 = 0;
	unk_14 = 0;
	m_bActive = false;
}

int32
cUserTracks::GetState()
{
	return 0;
}

void
cUserTracks::SetActive(bool active)
{
	m_bActive = active;
}

bool
cUserTracks::IsActive()
{
	return m_bActive;
}

bool
cUserTracks::HasTracks()
{
	for (uint32 i = 0; i < m_order.size(); i++)
		if (m_songs[m_order[i]].skip == 0)
			return true;
	return false;
}

void
cUserTracks::Reset()
{
	bool active = IsActive();
	Clear();
	if (active)
		MusicManager.OnMemstickChange(true);
}

void
cUserTracks::NextTrack()
{
	for (uint32 i = 0; i < m_order.size(); i++) {
		m_current++;
		if (m_current >= m_order.size())
			m_current = 0;
		if (m_songs[m_order[m_current]].skip == 0) {
			DebugPrintf("SKIPPED TO: %s\n", GetSong().name.m_data);
			return;
		}
	}
	Reset();
}

void
cUserTracks::PreviousTrack()
{
	for (uint32 i = 0; i < m_order.size(); i++) {
		if (m_current <= 0)
			m_current = m_order.size();
		m_current--;
		if (m_songs[m_order[m_current]].skip == 0) {
			DebugPrintf("SKIPPED TO: %s\n", GetSong().name.m_data);
			return;
		}
	}
	Reset();
}

// The name of the file without the folder and without the extension; one more than that is subtracted
int32
cUserTracks::GetTrackNameLength()
{
	return strlen(strchr(GetSong().name.m_data + 17, '/') + 1) - 3;
}

cUserTracks::sSong &
cUserTracks::GetSong()
{
	return m_songs[m_order[m_current]];
}

int32
cUserTracks::GetCurrentTrack()
{
	return m_current;
}

uint16 *
cUserTracks::GetTrackName()
{
	const char *s = strchr(GetSong().name.m_data + 17, '/') + 1;
	int32 length = strlen(s) - 3;
	if (length > 64)
		length = 64;
	int32 n = 0;
	int32 i = 0;
	while (i++ < length - 1 && n < 63 && *s) {
		char c = *s++;
		if (c == '\\' || c == '/' || c == '~')
			c = '-';
		if (c >= ' ' && c <= 'z')
			gUserTrackName[n++] = c;
		if (c == ' ' && length < 3)
			gUserTrackName[n++] = c;
	}
	gUserTrackName[n] = 0;
	if (gUserTrackName[0] == 0)
		UnicodeStrcpy(gUserTrackName, TheText.Get("FEA_UT"));
	return gUserTrackName;
}

bool
cUserTracks::IsEmpty()
{
	if (m_order.empty())
		return true;
	return m_songs.empty();
}
