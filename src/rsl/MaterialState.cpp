// The colours of a material for the vector unit (0x23E2E8-0x23E650). Names ours
#include "vumath.h"
#include "display.h"
#include "lights.h"

extern uint8 vuColourCode, vuColourCodeEnd;	// 0x2074C0, 0x207670
extern uint8 vuColourData, vuColourDataEnd;	// 0x3A0B90, 0x3A0BC0
extern void *gColourFunctions[];			// 0x3D6490

sMaterialState::sMaterialState()
{
	SetAmbient(255, 255, 255, 1, 0);
	SetDiffuse(0, 0, 0);
	SetAlpha(255);
	SetColour(255, 255, 255, 255);
}

sMaterialState::~sMaterialState() {}

void
sMaterialState::SetAmbient(uint8 r, uint8 g, uint8 b, int32 brighter, int32 unk)
{
	ambient[0] = r / 255.0f;
	ambient[1] = g / 255.0f;
	ambient[2] = b / 255.0f;
	if(brighter){
		ambient[0] *= 1.0282258f;	// 255/248
		ambient[1] *= 1.0282258f;
		ambient[2] *= 1.0282258f;
	}
	SetLightsDirty();
}

void
sMaterialState::SetDiffuse(uint8 r, uint8 g, uint8 b)
{
	diffuse[0] = r * 0.5f;
	diffuse[1] = g * 0.5f;
	diffuse[2] = b * 0.5f;
	diffuse[3] = 0.0f;
	SetLightsDirty();
}

void
sMaterialState::SetAlpha(uint8 a)
{
	alpha = a / 255.0f;
	SetLightsDirty();
}

void
sMaterialState::SetColour(uint8 r, uint8 g, uint8 b, uint8 a)
{
	colour[0] = g;	// as in the original: one place too far
	colour[1] = b;
	colour[2] = a;
	colour[3] = r;
	SetLightsDirty();
}

static int32 SendMaterial(uint32 data, sMaterialState *material);	// 0x23E5B8
static int32 SendChangedMaterial(uint32 data, sMaterialState *material);	// 0x23E630

void
sMaterialState::Attach(cStageList *stages)
{
	sStageFunctions functions(nil, (void*)SendMaterial, (void*)SendChangedMaterial, this, nil);
	stages->Add(&vuColourCode, &vuColourCodeEnd, &vuColourData, &vuColourDataEnd, gColourFunctions, nil, &functions);
}

static int32
SendMaterial(uint32 data, sMaterialState *material)
{
	gDisplayList.Add(0x10000003);
	gDisplayList.Add((uint64)(data | 0x6C030000) << 32 | 0x10000000);
	gDisplayList.Add(*(CVuVector*)material->ambient);
	gDisplayList.Add(*(CVuVector*)material->diffuse);
	gDisplayList.Add(*(CVuVector*)material->colour);
	return 3;
}

static int32
SendChangedMaterial(uint32 data, sMaterialState *material)
{
	return SendMaterial(data, material);
}
