// Pixel formats of the graphics synthesizer (GS User's Manual, register TEX0)
#pragma once

enum {
	PSM_CT32 = 0,
	PSM_CT24 = 1,
	PSM_CT16 = 2,
	PSM_CT16S = 10,
	PSM_T8 = 19,
	PSM_T4 = 20,
	PSM_T8H = 27,
	PSM_T4HL = 36,
	PSM_T4HH = 44
};
