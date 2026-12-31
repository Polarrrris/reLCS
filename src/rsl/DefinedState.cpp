// The state that every part of the drawing starts from (0x17C408)
#include "main.h"
#include "render.h"
#include "display.h"
#include "texturematrix.h"
#include "timecycle.h"

void
DefinedState()
{
	RslRenderStateSet(rslRENDERSTATETEXTUREADDRESS, (void *)0);
	RslRenderStateSet(rslRENDERSTATETEXTUREPERSPECTIVE, (void *)1);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)1);
	RslRenderStateSet(rslRENDERSTATESHADEMODE, (void *)2);
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)2);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)0);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATE_14, (void *)0);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)0);
	if (pTimeCycle)
		RslRenderStateSet(rslRENDERSTATEFOGCOLOR,
			(void *)(uintptr)MakeColour(pTimeCycle->m_nCurrentFogColourRed, pTimeCycle->m_nCurrentFogColourGreen,
				pTimeCycle->m_nCurrentFogColourBlue, 255));
	RslRenderStateSet(rslRENDERSTATEFOGTYPE, (void *)1);
	static cTextureMatrix matrix; // 0x40A030
	Draw3DSetTextureMatrix(&matrix);
	gGSDevice.Flush();
}
