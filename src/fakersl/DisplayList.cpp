// DisplayList.cpp : a frame. The two buffers are only memory that lives as long as a frame (AllocFromEnd, Alloc);
// nobody reads the list. The waiting is that of the original, because the time of the game depends on it: 30 pictures a
// second at most
#include "draw.h"
#include "replay.h"

void WaitForVBlank();
void AddVBlankCallback(int32 (*function)(void *), void *data);

sDisplayList gDisplayList;

sDisplayList::sDisplayList()
{
	memset((void *)this, 0, sizeof(sDisplayList));
	m_ready = m_building = m_drawing = -1;
}

static int32
VBlankCallback(void *)
{
	gDisplayList.VBlank();
	return 0;
}

void
sDisplayList::Open()
{
	m_inFrame = 0;
	AddVBlankCallback(VBlankCallback, nil);
}

void
sDisplayList::SendBuffer()
{
}
void
sDisplayList::VBlank()
{
	m_vblanks++;
}
void
sDisplayList::WaitForDrawing()
{
}
bool
sDisplayList::IsInUse(int32 buffer)
{
	return buffer == m_building;
} // everything else is drawn already

void
sDisplayList::BeginFrame()
{
	m_inFrame = 1;
	if (m_building == -1)
		m_frame++;
}

void
sDisplayList::SelectBuffer()
{
	m_inFrame = 1;
	if (m_building == -1) {
		m_building = m_frame & 1;
		m_current = m_buffers[m_building];
		m_end = m_buffers[m_building] + BUFFERSIZE;
	}
}

void
sDisplayList::EndFrame()
{
	FlushState();
	const bool shown = ReplayTick(); // that takes its time itself
	if (!shown)
		do
			WaitForVBlank();
		while ((uint32)m_vblanks < 2);
	m_vblanks = 0;
	m_ready = m_building;
	if (!shown) {
		ReplayOnce();
		ShowPicture();
	}
	NextPicture();
	m_building = -1;
	m_current = nil;
	m_inFrame = 0;
}

uint32
sDisplayList::GetUsed()
{
	uint8 *buffer = m_buffers[m_building];
	return m_current - buffer + 16 + (buffer + BUFFERSIZE - m_end);
}
