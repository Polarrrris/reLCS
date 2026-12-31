// Film player: the decoded pictures on their way to the screen (0x22ece0-0x22eeb0). Names ours
#include "movie.h"

void
VoBufferCreate(sVoBuffer *f, sPicture *pictures, sPictureTags *tags, int32 num)
{
	f->m_num = num;
	f->m_pictures = pictures;
	f->m_tags = tags;
	f->m_count = 0;
	f->m_put = 0;
	for (int32 i = 0; i < num; i++)
		f->m_tags[i].m_status = PICTURE_EMPTY;
}

void
VoBufferDelete(sVoBuffer *f)
{
}

void
VoBufferReset(sVoBuffer *f)
{
	f->m_count = 0;
	f->m_put = 0;
}

bool
VoBufferIsFull(sVoBuffer *f)
{
	return f->m_count == f->m_num;
}

void
VoBufferIncCount(sVoBuffer *f)
{
	DIntr();
	f->m_tags[f->m_put].m_status = PICTURE_FULL;
	f->m_count++;
	f->m_put = (f->m_put + 1) % f->m_num;
	EIntr();
}

sPicture *
VoBufferGetPicture(sVoBuffer *f)
{
	return !VoBufferIsFull(f) ? &f->m_pictures[f->m_put] : nil;
}

bool
VoBufferIsEmpty(sVoBuffer *f)
{
	return f->m_count == 0;
}

sPictureTags *
VoBufferGetTags(sVoBuffer *f)
{
	if (VoBufferIsEmpty(f))
		return nil;
	return &f->m_tags[(f->m_put - f->m_count + f->m_num) % f->m_num];
}

void
VoBufferDecCount(sVoBuffer *f)
{
	if (f->m_count > 0)
		f->m_count--;
}
