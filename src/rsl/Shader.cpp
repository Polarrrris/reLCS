// cShader: calls functions of the stages one after the other. Names ours, see stages.h
#include "vuprogram.h"

struct sShaderFunction {
	uint32 function;
	void *data;
};

cShader::cShader(cStageList *stages) { m_stages = stages; }

cShader::~cShader() {}

static sShaderFunction gShaderFunctions[8]; // 0x64A0A8, size not known
static uint32 gNumShaderFunctions;  // 0x3D9BA4

void
cShader::Begin()
{
	gNumShaderFunctions = 0;
}

void
cShader::AddStage(void *stage)
{
	void *data;
	uint32 function = m_stages->Find(stage, &data);
	if (function != 0xFFFFFFFF) {
		uint32 n = gNumShaderFunctions;
		gShaderFunctions[n].function = function;
		gShaderFunctions[n].data = data;
		gNumShaderFunctions = n + 1;
	}
}

// The functions are stored from the end
void
cShader::End()
{
	m_routine = VU_ADDRESS(gShaderRoutines[gNumShaderFunctions]);
	sShaderFunction *to = (sShaderFunction *)&m_functions[5];
	sShaderFunction *from = &gShaderFunctions[gNumShaderFunctions - 1];
	for (uint32 i = 0; i < gNumShaderFunctions; i++)
		*to-- = *from--;
	vif[1] = VIF_UNPACK(4, &vuDataShader);
	vif[0] = 0x01000101; // STCYCL
	tag = 0x60000004; // DMA: ret with 4 quadwords
}
