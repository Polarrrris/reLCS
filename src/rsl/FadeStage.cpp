// cFadeStage (0x2F5A50-0x2F5D80): colour of the water that gets weaker with the distance. Names ours
#include "vumath.h"
#include "display.h"

extern uint8 vuFadeCode, vuFadeCodeEnd; // 0x2D9BC0, 0x2D9CB0
extern uint8 vuFadeData, vuFadeDataEnd; // 0x3A3D40, 0x3A3D60
extern void *gFadeFunctions[];   // 0x3D82A8

cFadeStage::cFadeStage()
{
	m_changed = true;
	SetColour(127, 127, 127);
	SetRange(10.0f, 128.0f, 20.0f, 0.0f);
	SetTimes(0.0f, 128.0f);
}

void
cFadeStage::SetColour(int8 red, int8 green, int8 blue)
{
	if (r != red || g != green || b != blue) {
		r = red;
		m_changed = true;
		g = green;
		b = blue;
		a = 0;
		SetLightsDirty();
	}
}

void
cFadeStage::SetRange(float d1, float v1, float d2, float v2)
{
	if (distance1 != d1 || value1 != v1 || distance2 != d2 || value2 != v2) {
		m_changed = true;
		distance1 = d1;
		value1 = v1;
		distance2 = d2;
		value2 = v2;
		slope = (v2 - v1) / (d2 - d1);
		offset = (v1 * d2 - v2 * d1) / (d2 - d1);
		SetLightsDirty();
	}
}

void
cFadeStage::SetTimes(float x, float y)
{
	if (unk_18 != x || unk_1C != y) {
		unk_18 = x;
		unk_1C = y;
		m_changed = true;
		SetLightsDirty();
	}
}

static int32 SendFade(uint32 data, cFadeStage *stage); // 0x2F5CC8
static int32 SendChangedFade(uint32 data, cFadeStage *stage); // 0x2F5D58

void
cFadeStage::Attach(cStageList *stages)
{
	sStageFunctions functions(nil, (void *)SendFade, (void *)SendChangedFade, this, nil);
	stages->Add(&vuFadeCode, &vuFadeCodeEnd, &vuFadeData, &vuFadeDataEnd, gFadeFunctions, nil, &functions);
}

static int32
SendFade(uint32 data, cFadeStage *stage)
{
	gDisplayList.AddTag(0x10000002, (uint64)(data | 0x6C020000) << 32 | 0x10000000);
	struct sBlock {
		int32 v[8];
	};
	*(sBlock *)gDisplayList.Alloc(sizeof(sBlock)) = *(sBlock *)stage;
	stage->m_changed = false;
	return 2;
}

static int32
SendChangedFade(uint32 data, cFadeStage *stage)
{
	int32 result = stage->m_changed;
	if (result)
		result = SendFade(data, stage);
	return result;
}
