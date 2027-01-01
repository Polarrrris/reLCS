#include "camera.h"
#include "clock.h"
#include "cutscenemgr.h"
#ifndef GTA_VCS
#include "frontend.h"
#else /* GTA_VCS */
#include "menu.h"
#endif /* GTA_VCS */
#include "pad.h"
#include "ped.h"
#include "vehicle.h"
#include "weather.h"
#include "situation.h"
#include "mouselook.h"
#include "pcmenu.h"

// as in sdlinput.h
enum {
	SITUATION_FOOT,
	SITUATION_FIRSTPERSON,
	SITUATION_CAR,
	SITUATION_FLY,
	SITUATION_SCENE,
	SITUATION_MENU,
	SITUATION_SCRIPT,
	SITUATION_AIM,
	SITUATION_PCMENU,
	SITUATION_PCMAP
};

int
GameSituation()
{
#ifndef GTA_VCS
	if (FrontEndMenuManager.m_bMenuActive && IsPcMenu())
		return IsPcMapOpen() ? SITUATION_PCMAP : SITUATION_PCMENU;
	if (FrontEndMenuManager.m_bMenuActive)
#else /* GTA_VCS */
	if (cMenu::Instance()->IsActive() && IsPcMenu())
		return IsPcMapOpen() ? SITUATION_PCMAP : SITUATION_PCMENU;
	if (cMenu::Instance()->IsActive())
#endif /* GTA_VCS */
		return SITUATION_MENU;
	CPlayerPed *player = FindPlayerPed();
#ifndef GTA_VCS
	if (player == nil || CCutsceneMgr::ms_running)
#else /* GTA_VCS */
	if (player == nil || CCutsceneMgr::GetRunning())
#endif /* GTA_VCS */
		return SITUATION_SCENE;
	switch (TheCamera.Cams[TheCamera.ActiveCam].Mode) { // the modes in which the left stick or the mouse of
														// CCam::Process_Sniper and the like turns the view
	case CCam::MODE_SNIPER:
	case CCam::MODE_ROCKETLAUNCHER:
	case CCam::MODE_M16_1STPERSON:
	case CCam::MODE_HELICANNON_1STPERSON:
	case CCam::MODE_CAMERA: return SITUATION_FIRSTPERSON;
	}
	if (CPad::GetPad(0)->ArePlayerControlsDisabled())
		return SITUATION_SCRIPT;
#ifndef GTA_VCS
	if (FindPlayerVehicle())
		return SITUATION_CAR;
	if (player->m_bFreeAim) // with L3 while aiming or with the mouse
		return AimsOnFoot(player) ? SITUATION_AIM : SITUATION_FIRSTPERSON;
	return SITUATION_FOOT;
#else /* GTA_VCS */
	// with L3 while aiming, or as a passenger with a small machine gun: the left stick moves the sight
	if (player->m_bFreeAim)
		return AimsOnFoot(player) ? SITUATION_AIM : SITUATION_FIRSTPERSON;
	CVehicle *vehicle = FindPlayerVehicle();
	if (vehicle == nil)
		return SITUATION_FOOT;
	switch (vehicle->GetVehicleAppearance()) {
	case VEHICLE_APPEARANCE_HELI:
	case VEHICLE_APPEARANCE_PLANE: return SITUATION_FLY;
	}
	return SITUATION_CAR;
#endif /* GTA_VCS */
}

void
GamePlace(float *place, int *hour, int *weather)
{
	const CVector where = FindPlayerPed() ? FindPlayerCoors() : TheCamera.GetPosition();
	place[0] = where.x;
	place[1] = where.y;
	place[2] = where.z;
	*hour = CClock::GetHours();
	*weather = CWeather::NewWeatherType;
}

bool
GameStickDownLooksUp()
{
	return !CPad::bInvertLook4Pad;
}
