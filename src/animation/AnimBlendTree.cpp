// CAnimBlendTree (0x192BE0-0x192E80), the CAnimBlendHierarchy of Vice City
#include "animblend.h"

void
CAnimBlendTree::Shutdown()
{
	RemoveAnimSequences();
}

void
CAnimBlendTree::SetName(const char *name)
{
	strncpy(this->name, name, 24);
}

void
CAnimBlendTree::CalcTotalTime()
{
	int32 i, j;

	totalLength = 0.0f;
	for (i = 0; i < numSequences; i++) {
		CAnimBlendSequence *seq = &sequences[i];
		float seqTime = seq->GetKeyFrame(seq->numFrames - 1)->deltaTime;
		if (totalLength < seqTime)
			totalLength = seqTime;
		for (j = seq->numFrames - 1; j > 0; j--)
			seq->GetKeyFrame(j)->deltaTime = seq->GetKeyFrame(j)->deltaTime - seq->GetKeyFrame(j - 1)->deltaTime;
	}
}

void
CAnimBlendTree::RemoveQuaternionFlips()
{
	int32 i;
	for (i = 0; i < numSequences; i++)
		sequences[i].RemoveQuaternionFlips();
}

void
CAnimBlendTree::RemoveAnimSequences()
{
	delete[] sequences;
	sequences = nil;
	numSequences = 0;
	totalLength = 0.0f;
}
