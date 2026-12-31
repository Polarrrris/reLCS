// Switches and factors for the developers, all in one file of the original (0x3D91F0-0x3D9217); its functions are not
// in the game. Name of the file after CIniFile, whose two factors are the last ones
#include "types.h"
#include "inifile.h"

bool gbFastTime = false; // 0x3D91F0
bool gbEmergencyVehiclesEnabled = true; // 0x3D91F4
bool gDeveloperFlag = false; // 0x3D91F8
int32 gModulesFromHost = 0; // 0x3D91FC, name ours
int32 gUnk3D9200 = 0;
int32 gUnk3D9204 = 0;
int32 gUnk3D9208 = 0; // not used
bool gMultiplayerSuperBrakeOnPause = true; // 0x3D920C
float CIniFile::PedNumberMultiplier = 0.5f; // 0x3D9210
float CIniFile::CarNumberMultiplier = 0.8f; // 0x3D9214
