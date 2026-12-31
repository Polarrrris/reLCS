// Events and global data of the program, as skeleton.h of Vice City
#pragma once
#include "types.h"
#include "rsl.h"
enum RslEvent { // as RsEvent in Vice City, but without some of the events of mouse and buttons. Those marked "ok" are
				// used by the code
	rsCAMERASIZE,  // 0 ok
	rsCOMMANDLINE,  // 1 ok
	rsFILELOAD,  // 2 ok
	rsINITDEBUG,  // 3 ok
	rsINPUTDEVICEATTACH, // 4 ok
	rsPLUGINATTACH = 7, // ok
	rsREGISTERIMAGELOADER, // 8 ok
	rsRSLINITIALIZE = 17, // ok
	rsRSLTERMINATE,  // 18 ok
	rsSELECTDEVICE,  // 19 ok
	rsINITIALIZE,  // 20 ok
	rsTERMINATE,  // 21
	rsQUITAPP = 26,  // ok
	rsPREINITCOMMANDLINE = 33 // ok
};
enum { rsEVENTERROR = 0, rsEVENTPROCESSED = 1, rsEVENTNOTPROCESSED = 2 };

struct RslGlobalType { // as RsGlobal in Vice City
	const char *appName;   // 0x00
	int32 width, height;   // 0x04
	int32 maximumWidth, maximumHeight; // 0x0C
	int32 maxFPS;    // 0x14
	bool quit;    // 0x18
	void *ps;    // 0x1C
	struct {
		int32 type;
		bool used;
		void *inputEventHandler;
	} keyboard, mouse; // 0x20; mouse at 0x2C
};
extern RslGlobalType RslGlobal; // 43aad0
int32 AppEventHandler(int32 event, void *param);
int32 RslEventHandler(int32 event, void *param);
bool RslInitialize(void *param);
void RslTerminate();
bool RsInitialize();
void RsCameraShowPixelData(RslCamera *camera);
bool RsCameraBeginUpdate(RslCamera *camera);
