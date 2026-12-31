// Switches and factors for the developers, see IniFile.cpp
#pragma once
extern bool gbFastTime;
extern bool gbEmergencyVehiclesEnabled;
extern bool gDeveloperFlag;
extern int32 gModulesFromHost;
extern int32 gUnk3D9200, gUnk3D9204;
extern bool gMultiplayerSuperBrakeOnPause;
class CIniFile {
public:
	static float PedNumberMultiplier, CarNumberMultiplier;
}; // name as in Vice City
