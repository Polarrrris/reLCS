// The events of the program (0x264898-0x264b50), as skeleton.cpp of Vice City; Rsl... for Rs... and Rw...
#include "types.h"
#include "rsl.h"
#include "render.h"
#include "skeleton.h"

RslGlobalType RslGlobal;
bool gbNoVms = true; // 3d68f4, name ours: false with the option "-vms"

RslCamera *RslCameraBeginUpdate(RslCamera *camera);
bool RslEngineInit(uint32 unk);
bool RslEngineOpen(bool offscreenTextures); // 0x1449E0, the table calls it CMenuManager::DeferredApplySettings
bool RslEngineStart();
int32 RslEngineStop(); // 0x144DA8, name after RwEngineStop, returns 0
int32 RslEngineClose(); // 0x144DB0
int32 RslEngineTerm(); // 0x144DB8
RslCamera *RslCameraShowPixelData(RslCamera *camera, void *window, uint32 flags);

void
RsCameraShowPixelData(RslCamera *camera)
{
	RslCameraShowPixelData(camera, nil, 0);
}

bool
RsCameraBeginUpdate(RslCamera *camera)
{
	return RslCameraBeginUpdate(camera) != nil;
}

bool
rsCommandLine(const char *s)
{
	RslEventHandler(rsFILELOAD, (void *)s);
	return true;
}

bool
rsPreInitCommandLine(const char *s)
{
	if (strcmp(s, "-vms") == 0) {
		gbNoVms = false;
		return true;
	}
	return false;
}

int32
RslEventHandler(int32 event, void *param)
{
	int32 es, result;

	es = AppEventHandler(event, param);

	if (event == rsQUITAPP)
		RslGlobal.quit = true;
	if (es != rsEVENTNOTPROCESSED)
		goto useAppStatus; //! FAKE: surely an else in the original

	switch (event) {
	case rsCOMMANDLINE: result = rsCommandLine((const char *)param) ? rsEVENTPROCESSED : rsEVENTERROR; break;
	case rsPREINITCOMMANDLINE:
		result = rsPreInitCommandLine((const char *)param) ? rsEVENTPROCESSED : rsEVENTERROR;
		break;
	case rsINITDEBUG: //! @bug no result is set: returns what the register holds
		PC_ONLY(result = rsEVENTPROCESSED;)
		break;
	case rsRSLTERMINATE:
		RslTerminate();
		// fall through
	case rsREGISTERIMAGELOADER:
	case rsSELECTDEVICE:
	case rsTERMINATE: result = rsEVENTPROCESSED; break;
	case rsRSLINITIALIZE: result = RslInitialize(param) ? rsEVENTPROCESSED : rsEVENTERROR; break;
	case rsINITIALIZE: result = RsInitialize() ? rsEVENTPROCESSED : rsEVENTERROR; break;
	default:
	useAppStatus:
		result = es;
		break;
	}
	return result;
}

void
RslTerminate()
{
	RslEngineStop();
	RslEngineClose();
	RslEngineTerm();
}

bool
RslInitialize(void *param)
{
	if (!RslEngineInit(0))
		return false;
	RslEventHandler(rsINITDEBUG, nil);
	if (RslEventHandler(rsPLUGINATTACH, nil) == rsEVENTERROR)
		return false;
	if (RslEventHandler(rsINPUTDEVICEATTACH, nil) == rsEVENTERROR)
		return false;
	if (RslEngineOpen(true)) {
		if (RslEventHandler(rsSELECTDEVICE, param) != rsEVENTERROR && RslEngineStart()) {
			RslEventHandler(rsREGISTERIMAGELOADER, nil);
			return true;
		}
		RslEngineClose();
	}
	RslEngineTerm();
	return false;
}

bool
RsInitialize()
{
	RslGlobal.appName = "GTA3";
	RslGlobal.width = 480;
	RslGlobal.height = 272;
	RslGlobal.maximumWidth = 480;
	RslGlobal.maximumHeight = 272;
	RslGlobal.maxFPS = 30;
	RslGlobal.quit = false;
	RslGlobal.keyboard.type = 0;
	RslGlobal.keyboard.inputEventHandler = nil;
	RslGlobal.keyboard.used = false;
	RslGlobal.mouse.type = 1;
	RslGlobal.mouse.inputEventHandler = nil;
	RslGlobal.mouse.used = false;
	return true;
}
