// The programs of vector unit 1 and their data; names ours
#pragma once
#include "vumath.h"
#include "stages.h"

extern uint8 vuProgram;  // 0x24B5A0: the program that is always there
extern uint8 vuProgramEnd;  // 0x24DCA0
extern uint8 vuTransform;  // 0x24BBE0
extern uint8 vuDefaultRoutine; // 0x24B770: does nothing (?)
extern uint8 vuStart;  // 0x24B6E8
extern uint8 vuPart1, vuPart2, vuPart3; // 0x24BD90, 24C1D8, 24C9E0: places of the three parts of cBatchProgram
extern uint8 vuData, vuDataEnd; // 0x3A1F40, 0x3A2900
extern uint8 vuDataStages, vuDataShader, vuDataVertexFormat; // 0x3A2160, 0x3A21A0, 0x3A2230
extern void *gBasicFunctions[];  // 0x398938
extern void *gShaderRoutines[];  // 0x388FA8: the programs that call 0, 1, 2 ... functions

#define VIF_UNPACK(num, label) (0x6C000000 | (num) << 16 | (uint32)((uint8 *)(label) - (uint8 *)&vuData) >> 4)
#define VU_ADDRESS(label) ((uint32)((uint8 *)(label) - (uint8 *)&vuProgram) >> 3)
