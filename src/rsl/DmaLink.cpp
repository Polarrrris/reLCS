// sDmaLink: a piece of a chain of the DMA controller. Names ours, see stages.h
#include "vuprogram.h"

sDmaLink::sDmaLink()
{
	m_data = 0;
	m_link = 1;
	SetNoData();
	SetEnd();
	m_tags[0].vif[0] = 0;
	m_tags[0].vif[1] = 0;
	m_tags[1].vif[0] = 0;
	m_tags[1].vif[1] = 0;
}

void
sDmaLink::Insert(sDmaLink *prev, sDmaLink *next)
{
	prev->SetNext(this);
	SetPrev(prev);
	SetNext(next);
	next->SetPrev(this);
}

sDmaLink *
sDmaLink::GetPrev()
{
	return m_prev;
}
void
sDmaLink::SetPrev(sDmaLink *prev)
{
	m_prev = prev;
}

void
sDmaLink::SetNext(sDmaLink *next)
{
	m_tags[m_link].Set(
		(uint64)(int32)next->m_tags << 32 | 0x20000000, m_tags[m_link].vif[0], m_tags[m_link].vif[1]); // next
	m_next = next;
}

void
sDmaLink::SetData(void *data, uint32 size, uint32 vif0, uint32 vif1)
{
	m_tags[m_data].Set((size | 0x30000000) | (uint64)(int32)data << 32, vif0, vif1); // ref
}

void
sDmaLink::SetNoData()
{
	m_tags[m_data].Set(0x30000000, 0, 0);
}

void
sDmaLink::SetCall(void *list)
{
	m_tags[m_data].Set((uint64)(int32)list << 32 | 0x50000000, 0, 0); // call
}

void
sDmaLink::SetReturn()
{
	m_tags[m_link].Set(0x60000000, 0, 0); // ret
}

void
sDmaLink::SetEnd()
{
	m_tags[m_link].Set(0x70000000, 0, 0); // end
}
