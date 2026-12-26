// Shader.cpp : cShader and cStageList without programs of the vector unit (VertexProgram.cpp of the original).
// Game code names a stage by the address of a routine in the memory of the vector unit. Here these are only names: a list of stages remembers
// which object was attached with which name, a shader which stages it calls; src/rw makes one vertex shader for each combination.
#include "vumath.h"
#include "display.h"
#include "vertexlist.h"
#include "draw.h"

#define LABEL(name) extern uint8 name; uint8 name = 0
LABEL(StagePosition); LABEL(StageUV); LABEL(StageColour); LABEL(StageLights); LABEL(StageOneLight); LABEL(StageReflection); LABEL(StageEnd); LABEL(StageSkin);
LABEL(Stage3D); LABEL(Stage3DEnd); LABEL(StageLitPosition); LABEL(StageLit1); LABEL(StageLit2); LABEL(StageLit3); LABEL(StageLit4);
LABEL(vuColourCode); LABEL(vuColourCodeEnd); LABEL(vuColourData); LABEL(vuColourDataEnd);
LABEL(vuLightCode); LABEL(vuLightCodeEnd); LABEL(vuOneLightCode); LABEL(vuOneLightCodeEnd); LABEL(vuLightData); LABEL(vuLightDataEnd);
LABEL(vuSkinCode); LABEL(vuSkinCodeEnd); LABEL(vuSkinLoad2);
LABEL(vuReflectionCode); LABEL(vuReflectionCodeEnd); LABEL(vuReflectionCode2); LABEL(vuReflectionCode2End); LABEL(vuReflectionData); LABEL(vuReflectionDataEnd);
LABEL(vuFadeCode); LABEL(vuFadeCodeEnd); LABEL(vuFadeData); LABEL(vuFadeDataEnd);
LABEL(vuLightStart); LABEL(vuOneLightStart); LABEL(vuReflectionStart); LABEL(vuReflectionStart2);	// only their addresses are used
void *gColourFunctions[1], *gLightFunctions[1], *gOneLightFunctions[1], *gSkinFunctions[1], *gReflectionFunctions[1], *gReflectionFunctions2[1], *gFadeFunctions[1];

static const struct { uint8 *function, *code; uint32 bit; } gStageNames[] = {
	{ &StageColour, &vuColourCode, gfx::STAGE_COLOUR },
	{ &StageLights, &vuLightCode, gfx::STAGE_LIGHTS },
	{ &StageOneLight, &vuOneLightCode, gfx::STAGE_LIGHTS },
	{ &StageReflection, &vuReflectionCode, gfx::STAGE_REFLECTION },
	{ &StageSkin, &vuSkinCode, gfx::STAGE_SKIN },
	{ &StageLit1, &vuReflectionCode2, gfx::STAGE_REFLECTION },	// water
	{ &StageLit2, &vuFadeCode, gfx::STAGE_FADE },
};

cShader::cShader(cStageList *stages) { m_stages = stages; m_routine = 0; }
cShader::~cShader() {}
void cShader::Begin() { m_routine = 0; }	// number of stages here

void
cShader::AddStage(void *function)
{
	for(uint32 i = 0; i < ARRAY_SIZE(gStageNames); i++){
		if(gStageNames[i].function != function)
			continue;
		sStage::iterator end(m_stages->m_stages.end());
		for(sStage::iterator stage(m_stages->m_stages.begin()); !(stage == end); ++stage)
			if(stage->data == gStageNames[i].code){
				m_functions[m_routine].function = gStageNames[i].bit;
				m_functions[m_routine++].data = (void*)stage->functions.arg1;
				return;
			}
		DebugPrintf("cShader::AddStage: this stage is not in the list\n");
	}	// the others (position, texture coordinates) are always there
}

void cShader::End() {}

sShaderStages
GetShaderStages(const cShader *shader)
{
	sShaderStages s = { 0, nil, nil, nil, nil, nil };
	for(uint32 i = 0; i < shader->m_routine; i++){
		void *data = shader->m_functions[i].data;
		s.bits |= shader->m_functions[i].function;
		switch(shader->m_functions[i].function){
		case gfx::STAGE_COLOUR: s.material = (sMaterialState*)data; break;
		case gfx::STAGE_LIGHTS: s.lights = (cLightState*)data; break;
		case gfx::STAGE_REFLECTION: s.environment = (cLightingStage*)data; break;
		case gfx::STAGE_FADE: s.fade = (cFadeStage*)data; break;
		case gfx::STAGE_SKIN: s.skin = (sSkinState*)data; break;
		}
	}
	return s;
}

cStageList::cStageList() { m_pVertexProgram = nil; m_links = nil; m_codeAddress = m_base = m_offset = 0; }
cStageList::~cStageList() {}

void
cStageList::Add(void *code, void *codeEnd, void *data, void *dataEnd, void **functions, const sStageRoutines *routines, const sStageFunctions *callbacks)
{
	Add(code, codeEnd, 0u, functions, routines, callbacks);
}

void
cStageList::Add(void *code, void *codeEnd, uint32 dataSize, void **functions, const sStageRoutines *routines, const sStageFunctions *callbacks)
{
	sStage *stage = m_stages.Add();
	stage->key = nil;
	stage->data = code;
	if(callbacks)
		stage->functions = *callbacks;	// arg1: the object
}

void cStageList::SetLit(bool lit) {}
int32 cStageList::Find(void *function, void **data) { return -1; }

sDmaLink::sDmaLink() {}
void sDmaLink::SetPrev(sDmaLink *) {}
void sDmaLink::SetNext(sDmaLink *) {}
void sDmaLink::SetNoData() {}
void sDmaLink::SetReturn() {}
#ifndef GTA_VCS
void cVertexFormat::Create(void *program, int32 format, int32) {}
#else /* GTA_VCS */
uint32 cVertexFormat::Create(void *program, int32 format, int32) { return numVertices; }	// nobody uses the result
#endif /* GTA_VCS */
