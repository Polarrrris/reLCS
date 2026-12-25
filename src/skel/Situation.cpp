#include "camera.h"
#include "clock.h"
#include "cutscenemgr.h"
#include "frontend.h"
#include "pad.h"
#include "ped.h"
#include "vehicle.h"
#include "weather.h"
#include "situation.h"

enum { SITUATION_FOOT, SITUATION_FIRSTPERSON, SITUATION_CAR, SITUATION_SCENE, SITUATION_MENU };	// as in sdlinput.h

int
GameSituation()
{
	if(FrontEndMenuManager.m_bMenuActive)
		return SITUATION_MENU;
	CPlayerPed *player = FindPlayerPed();
	if(player == nil || CCutsceneMgr::ms_running)
		return SITUATION_SCENE;
	switch(TheCamera.Cams[TheCamera.ActiveCam].Mode){	// the modes in which the left stick or the mouse of CCam::Process_Sniper and the like turns the view
	case CCam::MODE_SNIPER:
	case CCam::MODE_ROCKETLAUNCHER:
	case CCam::MODE_M16_1STPERSON:
	case CCam::MODE_HELICANNON_1STPERSON:
	case CCam::MODE_CAMERA:
		return SITUATION_FIRSTPERSON;
	}
	if(FindPlayerVehicle())
		return SITUATION_CAR;
	return player->m_bFreeAim ? SITUATION_FIRSTPERSON : SITUATION_FOOT;
}

void
GamePlace(float *place, int *hour, int *weather)
{
	const CVector where = FindPlayerPed() ? FindPlayerCoors() : TheCamera.GetPosition();
	place[0] = where.x; place[1] = where.y; place[2] = where.z;
	*hour = CClock::GetHours();
	*weather = CWeather::NewWeatherType;
}

bool GameStickDownLooksUp() { return !CPad::bInvertLook4Pad; }
