// The vertex programs of the game (0x20C598-0x20CA00). Names ours, see lights.h
#include "vumath.h"
#include "display.h"
#include "lights.h"

// Functions of the vector unit
extern uint8 StagePosition, StageColour, StageUV;  // 0x24BC70, 0x2074C0, 0x24CB50
extern uint8 StageLights, StageOneLight; // 0x272838, 0x272D28
extern uint8 StageReflection, StageEnd; // 0x2E2C38, 0x24CB30
extern uint8 StageSkin;    // 0x1532E8

sDisplayState::sDisplayState()
{
	material = new sMaterialState;
	stages = new cStageList;
	material->Attach(stages);
	stages->SetLit(true);
	shader = new cShader(stages);
	((cShader *)shader)->Begin();
	((cShader *)shader)->AddStage(&StagePosition);
	((cShader *)shader)->AddStage(&StageColour);
	((cShader *)shader)->AddStage(&StageUV);
	((cShader *)shader)->End();
	lights = new cLightState;
	environment = new cLightingStage(1);
	environment->SetType(4);
	litStages = new cStageList;
	lights->Attach(litStages, 0);
	environment->Attach(litStages, 0);
	litStages->SetLit(true);
	litShader = new cShader(litStages);
	((cShader *)litShader)->Begin();
	((cShader *)litShader)->AddStage(&StagePosition);
	((cShader *)litShader)->AddStage(&StageLights);
	((cShader *)litShader)->AddStage(&StageUV);
	((cShader *)litShader)->End();
	environmentShader = new cShader(litStages);
	((cShader *)environmentShader)->Begin();
	((cShader *)environmentShader)->AddStage(&StagePosition);
	((cShader *)environmentShader)->AddStage(&StageLights);
	((cShader *)environmentShader)->AddStage(&StageUV);
	((cShader *)environmentShader)->AddStage(&StageReflection);
	((cShader *)environmentShader)->AddStage(&StageEnd);
	((cShader *)environmentShader)->End();
	skin = new sSkinState(64);
	skinStages = new cStageList;
	lights->Attach(skinStages, 1);
	skin->Attach(skinStages);
	skinStages->SetLit(true);
	skinShader = new cShader(skinStages);
	((cShader *)skinShader)->Begin();
	((cShader *)skinShader)->AddStage(&StageSkin);
	((cShader *)skinShader)->AddStage(&StagePosition);
	((cShader *)skinShader)->AddStage(&StageOneLight);
	((cShader *)skinShader)->AddStage(&StageUV);
	((cShader *)skinShader)->End();
	DebugPrintf("VuMemLeft : Static %d, Vehicle %d, Peds %d\n", 0x400 - (uint32)stages->m_pVertexProgram,
		0x400 - (uint32)litStages->m_pVertexProgram, 0x400 - (uint32)skinStages->m_pVertexProgram);
}

sDisplayState::~sDisplayState() //! @bug environment and environmentShader are not released
{
	if (skinShader)
		delete (cShader *)skinShader;
	if (skinStages)
		delete skinStages;
	if (skin)
		delete skin;
	if (litShader)
		delete (cShader *)litShader;
	if (litStages)
		delete litStages;
	if (lights)
		delete lights;
	if (shader)
		delete (cShader *)shader;
	if (stages)
		delete stages;
	if (material)
		delete material;
}

sDisplayState *
GetDisplayState()
{
	static sDisplayState state; // 0x42B4D8
	return &state;
}

//! GUESS: a matrix of zeros and the unit matrix, their type is ours; nothing reads them, only the constructors are left
struct sUnkRow4 {
	float x, y, z, w;
	sUnkRow4(float a, float b, float c, float d)
	{
		x = a;
		y = b;
		z = c;
		w = d;
	}
};
struct sUnkMatrix4 {
	sUnkRow4 a, b, c, d;
	sUnkMatrix4(const sUnkRow4 &r0, const sUnkRow4 &r1, const sUnkRow4 &r2, const sUnkRow4 &r3)
		: a(r0), b(r1), c(r2), d(r3)
	{
	}
};
sUnkMatrix4 gUnk42B508(sUnkRow4(0.0f, 0.0f, 0.0f, 0.0f), sUnkRow4(0.0f, 0.0f, 0.0f, 0.0f),
	sUnkRow4(0.0f, 0.0f, 0.0f, 0.0f), sUnkRow4(0.0f, 0.0f, 0.0f, 0.0f));
sUnkMatrix4 gUnk42B548(sUnkRow4(1.0f, 0.0f, 0.0f, 0.0f), sUnkRow4(0.0f, 1.0f, 0.0f, 0.0f),
	sUnkRow4(0.0f, 0.0f, 1.0f, 0.0f), sUnkRow4(0.0f, 0.0f, 0.0f, 1.0f));
