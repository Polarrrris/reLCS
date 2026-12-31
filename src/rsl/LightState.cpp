// cLightState (0x355D58-0x3561B8): the lights as the display library keeps them, and how they get to the vector unit
#include "vumath.h"
#include "display.h"
#include "lights.h"

static int32 SendLights(uint32 data, cLightState *lights);
static int32 SendChangedLights(uint32 data, cLightState *lights);
extern uint8 vuLightCode, vuLightCodeEnd;  // 0x272740, 0x272C30: four lights
extern uint8 vuOneLightCode,
	vuOneLightCodeEnd; // 0x272C30, 0x273080: names ours, the difference between the two programs is not clear
extern uint32 vuLightStart, vuOneLightStart; // first instruction of the programs; the original has two labels there
extern uint8 vuLightData, vuLightDataEnd; // 0x3A2900, 0x3A29C0
extern void *gLightFunctions[], *gOneLightFunctions[]; // 0x39A7A8, 0x39A7B8

cLightState::cLightState()
{
	m_changed = false;
	for (uint32 i = 0; i < 4; i++) {
		CVuVector dir(0.0f, 0.0f, 0.0f, 0.0f);
		SetDirection(i, *(tLightVector *)&dir); // not a number after the division by the length; all lights are black
		SetColour(i, 0, 0, 0);
	}
	SetAmbient(0, 0, 0);
}

cLightState::~cLightState() {}

void
cLightState::SetDirection(int32 i, const tLightVector &dir)
{
	float *x = (float *)&m_dirs[0], *y = (float *)&m_dirs[1], *z = (float *)&m_dirs[2];
	CVuVector v = (const CVuVector &)dir;
	Normalise3(v);
	x[i] = -v.x;
	y[i] = -v.y;
	z[i] = -v.z;
	SetLightsDirty();
	m_changed = true;
}

void
cLightState::SetColour(int32 i, uint8 r, uint8 g, uint8 b)
{
	m_colours[i].x = r;
	m_colours[i].y = g;
	m_colours[i].z = b;
	m_colours[i].w = 0.0f;
	SetLightsDirty();
	m_changed = true;
}

void
cLightState::SetAmbient(uint8 r, uint8 g, uint8 b)
{
	m_ambient.x = r;
	m_ambient.y = g;
	m_ambient.z = b;
	m_ambient.w = 0.0f;
	SetLightsDirty();
	m_changed = true;
}

void
cLightState::SetMaterial(uint8 r, uint8 g, uint8 b)
{
	m_material.x = r;
	m_material.y = g;
	m_material.z = b;
}

void
cLightState::Attach(cStageList *stages, int32 oneLight)
{
	sStageRoutines routines;
	sStageFunctions functions;
	functions.setConstants = (tStageFunction)SendLights;
	functions.setLights = (tStageFunction)SendChangedLights;
	functions.arg1 = (intptr)this;
	if (!oneLight) {
		routines.routine[0] = &vuLightStart;
		stages->Add(
			&vuLightCode, &vuLightCodeEnd, &vuLightData, &vuLightDataEnd, gLightFunctions, &routines, &functions);
	} else {
		routines.routine[0] = &vuOneLightStart;
		stages->Add(&vuOneLightCode, &vuOneLightCodeEnd, &vuLightData, &vuLightDataEnd, gOneLightFunctions, &routines,
			&functions);
	}
}

static int32
SendLights(uint32 data, cLightState *lights) // 0x356110
{
	gDisplayList.AddTag(0x10000009, (uint64)(data | 0x6C090000) << 32 | 0x10000000);
	struct sBlock {
		CVuVector v[9];
	};
	*(sBlock *)gDisplayList.Alloc(sizeof(sBlock)) = *(sBlock *)lights;
	lights->m_changed = false;
	return 9;
}

static int32
SendChangedLights(uint32 data, cLightState *lights) // 0x356190
{
	if (lights->m_changed)
		return SendLights(data, lights);
	return 0;
}
