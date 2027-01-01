// Pad.cpp: cheats, CControllerState, CPad
#include "illegalcopy.h"
#include "tostring.h"
#include "pad.h"
#include "credits.h"
#include "devicemanager.h"
#include "text.h"
#include "hud.h"
#include "stats.h"
#include "streaming.h"
#include "modelinfo.h"
#include "modelindices.h"
#include "pools.h"
#include "ped.h"
#include "pedtype.h"
#include "vehicle.h"
#include "world.h"
#include "playerinfo.h"
#include "camera.h"
#include "game.h"
#include "frontend.h"
#include "general.h"
#include "timer.h"
#include "weather.h"
#include "population.h"
#include "carctrl.h"
#include "wanted.h"
#include "pathfind.h"
#include "effects.h"
#include "handling.h"
#include "damagemanager.h"
#include "cheatkeys.h"
#ifdef LCS_LIBRW
#include "../extras/mouselook.h"
#endif

#define CHEATED \
	CPad::bHasPlayerCheated = true; \
	CStats::CheatedCount += 1000

extern bool gMultiplayerCheat1, gMultiplayerCheat2, gMultiplayerCheat3, gMultiplayerCheat4; // 3d02dc..3d02e8
extern bool gGlassCarsCheat, gTopsyTurvyCheat;
extern bool gbFastTime, gbBlackCars, gbPinkCars;

CPad Pads[2];
bool gbSlowMode = false; // 0x3D08E4, name ours; never set
bool CPad::bMapPadOneToPadTwo = false;
bool CPad::bDebug = false;
bool CPad::bHasPlayerCheated = false;
bool CPad::bInvertLook4Pad = false;
bool CPad::m_bSwapNippleAndDPad = false;

// Abs of the mathematics header for int16: takes a reference, so the values lie in the stack frame
inline int16
Abs(const int16 &x)
{
	return x < 0 ? -x : x;
}
void
unk_16c7b0()
{
} // empty; called for a mode that a function does not know

void
ActivatePedThreat()
{
	CPedPool *pool = CPools::GetPedPool();
	int i = pool->GetSize();
	while (--i != -1) {
		CPed *ped = pool->GetSlot(i);
		if (ped)
			ped->m_fearFlags = CPedType::GetThreats(ped->m_nPedType);
	}
}
void
WeaponCheat1()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT2"), true, false, true);
	CStreaming::RequestModel(MI_BRASS_KNUCKLES, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_KNIFE, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_MOLOTOV, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_COLT45, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_SHOTGUN, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_TEC9, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_RUGER, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_SNIPERRIFLE, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_FLAMETHROWER, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_BRASSKNUCKLE, 1, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_KNIFE, 1, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_MOLOTOV, 10, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_COLT45, 100, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_SHOTGUN, 50, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_TEC9, 150, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_RUGER, 120, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_SNIPERRIFLE, 25, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_FLAMETHROWER, 250, true);
	CStreaming::SetModelIsDeletable(MI_BRASS_KNUCKLES);
	CStreaming::SetModelIsDeletable(MI_COLT45);
	CStreaming::SetModelIsDeletable(MI_TEC9);
	CStreaming::SetModelIsDeletable(MI_KNIFE);
	CStreaming::SetModelIsDeletable(MI_MOLOTOV);
	CStreaming::SetModelIsDeletable(MI_SHOTGUN);
	CStreaming::SetModelIsDeletable(MI_RUGER);
	CStreaming::SetModelIsDeletable(MI_SNIPERRIFLE);
	CStreaming::SetModelIsDeletable(MI_FLAMETHROWER);
	CHEATED;
}
void
WeaponCheat2()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT2"), true, false, true);
	CStreaming::RequestModel(MI_KATANA, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_GRENADE, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_BOMB, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_PYTHON, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_STUBBY_SHOTGUN, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_SILENCEDINGRAM, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_M4, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_LASERSCOPE, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_ROCKETLAUNCHER, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_KATANA, 0, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_DETONATOR_GRENADE, 10, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_PYTHON, 40, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_STUBBY_SHOTGUN, 25, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_SILENCED_INGRAM, 100, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_M4, 150, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_LASERSCOPE, 21, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_ROCKETLAUNCHER, 5, true);
	CStreaming::SetModelIsDeletable(MI_KATANA);
	CStreaming::SetModelIsDeletable(MI_GRENADE);
	CStreaming::SetModelIsDeletable(MI_BOMB);
	CStreaming::SetModelIsDeletable(MI_PYTHON);
	CStreaming::SetModelIsDeletable(MI_STUBBY_SHOTGUN);
	CStreaming::SetModelIsDeletable(MI_SILENCEDINGRAM);
	CStreaming::SetModelIsDeletable(MI_M4);
	CStreaming::SetModelIsDeletable(MI_LASERSCOPE);
	CHEATED;
}
void
WeaponCheat3()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT2"), true, false, true);
	CStreaming::RequestModel(MI_CHAINSAW, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_GRENADE, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_PYTHON, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_SPAS12_SHOTGUN, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_MP5, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_M4, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_LASERSCOPE, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_MINIGUN, STREAMFLAGS_DONT_REMOVE);
	CStreaming::RequestModel(MI_MINIGUN2, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_CHAINSAW, 0, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_GRENADE, 10, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_PYTHON, 40, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_SPAS12_SHOTGUN, 30, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_MP5, 100, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_M4, 150, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_LASERSCOPE, 21, true);
	FindPlayerPed()->GiveWeapon(WEAPONTYPE_MINIGUN, 500, true);
	CStreaming::SetModelIsDeletable(MI_CHAINSAW);
	CStreaming::SetModelIsDeletable(MI_GRENADE);
	CStreaming::SetModelIsDeletable(MI_PYTHON);
	CStreaming::SetModelIsDeletable(MI_SPAS12_SHOTGUN);
	CStreaming::SetModelIsDeletable(MI_MP5);
	CStreaming::SetModelIsDeletable(MI_M4);
	CStreaming::SetModelIsDeletable(MI_LASERSCOPE);
	CStreaming::SetModelIsDeletable(MI_MINIGUN);
	CStreaming::SetModelIsDeletable(MI_MINIGUN2);
	CHEATED;
}
float gBikeWheelCheat = 1.0f;
void
BikeWheelsCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	float scale = 1.0f;
	if (gBikeWheelCheat == 1.0f)
		scale = 0.5f;
	else if (gBikeWheelCheat == 0.5f)
		scale = 2.0f;
	for (int32 i = 202; i < 211; i++) {
		CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(i);
		mi->SetWheel(mi->m_wheelId, mi->m_wheelScale * scale / gBikeWheelCheat);
	}
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int32 i = 0; i < pool->GetSize(); i++) {
		CVehicle *veh = pool->GetAt(i);
		if (veh && (uint32)veh->GetModelIndex() >= MI_ANGEL && (uint32)veh->GetModelIndex() <= MI_SANCHEZ)
			((CBike *)veh)->SetupSuspensionLines();
	}
	gBikeWheelCheat = scale;
	CHEATED;
}
int32 gGravityCheat = 0; // 0x3D0918
void
GlassCarsCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gGlassCarsCheat = !gGlassCarsCheat;
	CHEATED;
}
void
HealthCheat(uint8 message)
{
	if (message)
		CHud::SetHelpMessage(TheText.Get("CHEAT3"), true, false, true);
	FindPlayerPed()->m_fHealth = CWorld::Players[0].m_nMaxHealth;
	if (FindPlayerVehicle()) {
		FindPlayerVehicle()->m_fHealth = 1000.0f;
		if (FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_CAR) {
			((CAutomobile *)FindPlayerVehicle())->Damage.SetEngineStatus(0);
			((CAutomobile *)FindPlayerVehicle())->Damage.SetWheelStatus(0, WHEEL_STATUS_OK);
			((CAutomobile *)FindPlayerVehicle())->Damage.SetWheelStatus(1, WHEEL_STATUS_OK);
			((CAutomobile *)FindPlayerVehicle())->Damage.SetWheelStatus(2, WHEEL_STATUS_OK);
			((CAutomobile *)FindPlayerVehicle())->Damage.SetWheelStatus(3, WHEEL_STATUS_OK);
		}
	}
	CHEATED;
}
void
VehicleCheat(int model)
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	uint8 flags = CStreaming::mspInst->ms_aInfoForModel[model].m_flags;
	CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	if (CStreaming::HasModelLoaded(model)) {
		CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
		if (!(flags & STREAMFLAGS_DONT_REMOVE)) {
			CStreaming::SetModelIsDeletable(model);
			CStreaming::SetModelTexListIsDeletable(model);
		}
		int32 node =
			gpThePaths->FindNodeClosestToCoors(FindPlayerCoors(), PATH_CAR, 100.0f, false, false, false, false);
		if (node >= 0) {
			CAutomobile *vehicle = new CAutomobile(model, RANDOM_VEHICLE);
			if (vehicle) {
				CVector pos;
				gpThePaths->m_pathNodes[node].GetPosition(pos);
				vehicle->SetPosition(pos.x, pos.y, pos.z + 4.0f);
				vehicle->SetOrientation(0.0f, 0.0f, DEGTORAD(200.0f));
				vehicle->SetStatus(STATUS_ABANDONED);
				vehicle->m_nDoorLock = CARLOCK_UNLOCKED;
				CWorld::Add(vehicle);
			}
		}
	}
	CHEATED;
}
void
RhinoCheat()
{
	VehicleCheat(MI_RHINO);
} // 16d4e8, name ours
void
TrashmasterCheat()
{
	VehicleCheat(MI_TRASH);
}
void
BlowUpCarsCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CVehiclePool *pool = CPools::GetVehiclePool();
	int i = pool->GetSize();
	while (--i != -1) {
		CVehicle *veh = pool->GetSlot(i);
		if (veh)
			veh->BlowUpCar(nil);
	}
}
void
ChangePlayerCheat()
{
	int modelId, anotherModelId;
	if (CModelInfo::GetModelInfo("player", nil)) {
		CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
		CPlayerPed *ped = FindPlayerPed();
		AssocGroupId AnimGrp = ped->m_animGroup;
		do {
			do {
				modelId = CGeneral::GetRandomNumberInRange(1, 96);
				anotherModelId = modelId;
			} while (CModelInfo::GetModelInfo(modelId) == nil);
		} while ((modelId >= MI_SPECIAL01 && modelId <= MI_SPECIAL04) || modelId == MI_TAXI_D);
		uint8 flags = CStreaming::mspInst->ms_aInfoForModel[anotherModelId].m_flags;
		ped->DeleteRslObject();
		CStreaming::RequestModel(modelId, STREAMFLAGS_DEPENDENCY | STREAMFLAGS_DONT_REMOVE);
		CStreaming::LoadAllRequestedModels(false);
		ped->m_modelIndex = -1;
		ped->SetModelIndex(modelId);
		ped->m_animGroup = AnimGrp;
		if (modelId != 0 && !(flags & STREAMFLAGS_DONT_REMOVE))
			CStreaming::SetModelIsDeletable(modelId);
	}
}
void
MayhemCheat()
{
	static uint8 bMayhem = false;
	bMayhem ^= 1;
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	for (int32 i = PEDTYPE_CIVMALE; i < 21; i++) {
		if (bMayhem)
			CPedType::SetThreats(i, 0xFFFFF);
		else
			CPedType::SetThreats(i, 0);
	}
	ActivatePedThreat();
	CHEATED;
}
void
EverybodyAttacksPlayerCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	for (int32 i = PEDTYPE_CIVMALE; i < 21; i++)
		CPedType::AddThreat(i, PED_FLAG_PLAYER1);
	ActivatePedThreat();
	CHEATED;
}
void
WeaponsForAllCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CPopulation::ms_bGivePedsWeapons = !CPopulation::ms_bGivePedsWeapons;
	CHEATED;
}
void
FastTimeCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	if (CTimer::ms_fTimeScale < 4.0f)
		CTimer::ms_fTimeScale *= 2.0f;
	CHEATED;
}
void
SlowTimeCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	if (CTimer::ms_fTimeScale > 0.25f)
		CTimer::ms_fTimeScale *= 0.5f;
	CHEATED;
}
void
MoneyCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT6"), true, false, true);
	CHEATED;
	CWorld::Players[CWorld::PlayerInFocus].m_nMoney += 250000;
}
void
ArmourCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT4"), true, false, true);
	FindPlayerPed()->m_fArmour = CWorld::Players[0].m_nMaxArmour;
	CHEATED;
}
void
WantedLevelUpCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT5"), true, false, true);
	CPlayerPed *player = FindPlayerPed();
	int32 level = Min(FindPlayerPed()->m_Wanted.m_nWantedLevel + 2, 6);
	player->m_Wanted.CheatWantedLevel(level);
	CHEATED;
}
void
WantedLevelDownCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT5"), true, false, true);
	FindPlayerPed()->m_Wanted.CheatWantedLevel(0);
	CHEATED;
}
void
SunnyWeatherCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT7"), true, false, true);
	CWeather::ForceWeatherNow(0);
	CHEATED;
}
void
ExtraSunnyWeatherCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT7"), true, false, true);
	CWeather::ForceWeatherNow(4);
	CHEATED;
}
void
CloudyWeatherCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT7"), true, false, true);
	CWeather::ForceWeatherNow(1);
	CHEATED;
}
void
RainyWeatherCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT7"), true, false, true);
	CWeather::ForceWeatherNow(2);
	CHEATED;
}
void
FoggyWeatherCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT7"), true, false, true);
	CWeather::ForceWeatherNow(3);
	CHEATED;
}
void
FastWeatherCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gbFastTime = !gbFastTime;
	CHEATED;
}
void
StrongGripCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CVehicle::bCheat3 = !CVehicle::bCheat3;
	CHEATED;
}
void
BigHeadsCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CPed::bNastyLimbsCheat = !CPed::bNastyLimbsCheat;
	CHEATED;
}
void
MultiplayerUnlockCheat1()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gMultiplayerCheat1 = !gMultiplayerCheat1;
	CHEATED;
}
void
MultiplayerUnlockCheat2()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gMultiplayerCheat2 = !gMultiplayerCheat2;
	CHEATED;
}
void
MultiplayerUnlockCheat3()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gMultiplayerCheat3 = !gMultiplayerCheat3;
	CHEATED;
}
void
MultiplayerUnlockCheat4()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gMultiplayerCheat4 = !gMultiplayerCheat4;
	CHEATED;
}
void
DoShowChaseStatCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CStats::ShowChaseStatOnScreen = 1;
	CHEATED;
}
bool
SuicideCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	FindPlayerPed()->InflictDamage(nil, WEAPONTYPE_UNARMED, 1000.0f, PEDPIECE_TORSO, 0);
	CHEATED;
	return true;
}
void
TrafficLightsCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CTrafficLights::bGreenLightsCheat = true;
	CHEATED;
}
void
MadCarsCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CCarCtrl::bMadDriversCheat = true;
	CHEATED;
}
void
PinkCarsCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gbPinkCars = true;
	gbBlackCars = false;
	CHEATED;
}
void
BlackCarsCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	gbBlackCars = true;
	gbPinkCars = false;
	CHEATED;
}
void
BackToTheFuture()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CVehicle::bHoverCheat = !CVehicle::bHoverCheat;
	CHEATED;
}
void
PickUpChicksCheat()
{
	if (FindPlayerVehicle() && (FindPlayerVehicle()->IsCar() || FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BIKE)) {
		CVehicle *vehicle = FindPlayerVehicle();
		if (FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BIKE) {
			if (vehicle->pPassengers[0])
				vehicle->pPassengers[0]->SetObjective(OBJECTIVE_LEAVE_CAR, vehicle);
		}
		CPed *someoneElse = (CPed *)CWorld::TestSphereAgainstWorld(
			vehicle->GetPosition(), 6.0f, FindPlayerPed(), false, false, true, false, false, false, false, false);
		if (someoneElse && someoneElse->m_nPedState != PED_DRIVING) {
			CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
			someoneElse->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, vehicle);
			CHEATED;
		}
	}
}
void
FannyMagnetCheat()
{
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	CPed::bFannyMagnetCheat = true;
	CHEATED;
}

void
CPad::Initialise()
{
	debug("Initialising CPad...\n");
	DeviceManager.Open();
	for (int i = 0; i < 2; i++) {
		Pads[i].Clear(true);
		Pads[i].Mode = 3;
		m_bSwapNippleAndDPad = false;
	}
	bObsoleteControllerMessage = false;
	bOldDisplayNoControllerMessage = false;
	bDisplayNoControllerMessage = false;
	bMapPadOneToPadTwo = false;
	bDebug = false;
	GetPad(0)->m_fRightStickMultiplier = 0.5f;
	GetPad(0)->m_fLeftStickMultiplier = 1.0f;
	debug("CPad ready\n");
}
void
CControllerState::Clear()
{
	LeftStickX = LeftStickY = RightStickX = RightStickY = 0;
	LeftShoulder1 = LeftShoulder2 = RightShoulder1 = RightShoulder2 = 0;
	DPadUp = DPadDown = DPadLeft = DPadRight = 0;
	Start = Select = 0;
	Square = Triangle = Cross = Circle = 0;
	LeftShock = RightShock = 0;
	LeftStickUp = LeftStickDown = LeftStickLeft = LeftStickRight = 0;
}
void
CPad::Clear(bool bResetPlayerControls)
{
	unk_00 = 0;
	NewState.Clear();
	OldState.Clear();
	Phase = 0;
	ShakeFreq = 0;
	ShakeDur = 0;
	for (int32 i = 0; i < 10; i++)
		SteeringLeftRightBuffer[i] = 0;
	DrunkDrivingBufferUsed = 0;
	if (bResetPlayerControls)
		DisablePlayerControls = 0;
	JustOutOfFrontend = 0;
	bApplyBrakes = 0;
	for (uint8 j = 0; j < 8; j++)
		bHornHistory[j] = 0;
	iCurrHornHistory = 0;
	for (int32 k = 0; k < 12; k++)
		CheatString[k] = ' ';
	LastTimeTouched = CTimer::GetTimeInMilliseconds();
	AverageWeapon = 0;
	AverageEntries = 0;
	NoShakeBeforeThis = -10000;
	unk_B0 = -10000;
}
uint32
CPad::InputHowLongAgo()
{
	return CTimer::GetTimeInMilliseconds() - LastTimeTouched;
}
void
CPad::SetDrunkInputDelay(int32 delay)
{
	DrunkDrivingBufferUsed = delay;
}
void
CPad::StartShake(int16 dur, uint8 freq)
{
	if (!CMenuManager::m_PrefsUseVibration)
		return;
	if (CCutsceneMgr::ms_running || CGame::playingIntro)
		return;
	if (freq == 0) {
		ShakeDur = 0;
		ShakeFreq = 0;
		return;
	}
	if (dur > ShakeDur) {
		ShakeDur = dur;
		ShakeFreq = freq;
	}
}
void
CPad::StartShake_Distance(int16 dur, uint8 freq, float x, float y, float z)
{
	if (!CMenuManager::m_PrefsUseVibration)
		return;
	if (CCutsceneMgr::ms_running || CGame::playingIntro)
		return;
	float dist = Sqrt(
		SQR(TheCamera.GetPosition().x - x) + SQR(TheCamera.GetPosition().y - y) + SQR(TheCamera.GetPosition().z - z));
	if (dist < 70.0f) {
		if (freq == 0) {
			ShakeDur = 0;
			ShakeFreq = 0;
			return;
		}
		if (dur > ShakeDur) {
			ShakeDur = dur;
			ShakeFreq = freq;
		}
	}
}
void
CPad::StartShake_Train(float x, float y)
{
	if (!CMenuManager::m_PrefsUseVibration)
		return;
	if (CCutsceneMgr::ms_running || CGame::playingIntro)
		return;
	if (FindPlayerVehicle() && FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_TRAIN)
		return;
	float dist = SQR(TheCamera.GetPosition().x - x) + SQR(TheCamera.GetPosition().y - y);
	if (dist < SQR(70.0f)) {
		dist = Sqrt(dist);
		uint8 freq = (int32)((70.0f - dist) + 30.0f);
		if (ShakeDur < 100) {
			ShakeDur = 100;
			ShakeFreq = freq;
		}
	}
}
int
Cheat_strncmp(char *sourceStr, char *origCheatStr)
{
#define ccmp(n) \
	if (sourceStr[i] != origCheatStr[i] - n) \
		return 1;
	int i = 0;
	for (;;) {
		if (origCheatStr[i] == 0)
			return 0;
		switch (i) {
		case 0: ccmp(2); break;
		case 1: ccmp(5); break;
		case 2: ccmp(10); break;
		case 3: ccmp(1); break;
		case 4: ccmp(7); break;
		case 5: ccmp(6); break;
		case 6: ccmp(10); break;
		case 7: ccmp(11); break;
		case 8: ccmp(7); break;
		case 9: ccmp(9); break;
		case 10: ccmp(3); break;
		case 11: ccmp(8); break;
		default: return 1;
		}
		i++;
	}
#undef ccmp
}

// not with the others in CheatKeys.cpp
char sCreditsCheatKeys[] = "46NV97<<";
char sGlassCarsCheatKeys[] = "V7<EK7<_";

void
CPad::AddToCheatString(char c)
{
	for (int16 i = ARRAY_SIZE(CheatString) - 2; i >= 0; i--)
		CheatString[i + 1] = CheatString[i];
	CheatString[0] = c;
	if (CCutsceneMgr::ms_running)
		return;
#define _CHEATCMP(str) Cheat_strncmp(CheatString, str)
#define _CHEAT_DONE CheatString[0] = ' '
	if (!_CHEATCMP(sWeaponCheat1Keys)) {
		_CHEAT_DONE;
		WeaponCheat1();
	} else if (!_CHEATCMP(sWeaponCheat2Keys)) {
		_CHEAT_DONE;
		WeaponCheat2();
	} else if (!_CHEATCMP(sWeaponCheat3Keys)) {
		_CHEAT_DONE;
		WeaponCheat3();
	} else if (!_CHEATCMP(sMoneyCheatKeys)) {
		_CHEAT_DONE;
		MoneyCheat();
	} else if (!_CHEATCMP(sArmourCheatKeys)) {
		_CHEAT_DONE;
		ArmourCheat();
	} else if (!_CHEATCMP(sHealthCheatKeys)) {
		_CHEAT_DONE;
		HealthCheat(true);
	} else if (!_CHEATCMP(sWantedLevelUpCheatKeys)) {
		_CHEAT_DONE;
		WantedLevelUpCheat();
	} else if (!_CHEATCMP(sWantedLevelDownCheatKeys)) {
		_CHEAT_DONE;
		WantedLevelDownCheat();
	} else if (!_CHEATCMP(sSunnyWeatherCheatKeys)) {
		_CHEAT_DONE;
		SunnyWeatherCheat();
	} else if (!_CHEATCMP(sExtraSunnyWeatherCheatKeys)) {
		_CHEAT_DONE;
		ExtraSunnyWeatherCheat();
	} else if (!_CHEATCMP(sCloudyWeatherCheatKeys)) {
		_CHEAT_DONE;
		CloudyWeatherCheat();
	} else if (!_CHEATCMP(sRainyWeatherCheatKeys)) {
		_CHEAT_DONE;
		RainyWeatherCheat();
	} else if (!_CHEATCMP(sFoggyWeatherCheatKeys)) {
		_CHEAT_DONE;
		FoggyWeatherCheat();
	} else if (!_CHEATCMP(sRhinoCheatKeys)) {
		_CHEAT_DONE;
		RhinoCheat();
	} else if (!_CHEATCMP(sFastWeatherCheatKeys)) {
		_CHEAT_DONE;
		FastWeatherCheat();
	} else if (!_CHEATCMP(sBlowUpCarsCheatKeys)) {
		_CHEAT_DONE;
		BlowUpCarsCheat();
	} else if (!_CHEATCMP(sChangePlayerCheatKeys)) {
		_CHEAT_DONE;
		ChangePlayerCheat();
	} else if (!_CHEATCMP(sMayhemCheatKeys)) {
		_CHEAT_DONE;
		MayhemCheat();
	} else if (!_CHEATCMP(sEverybodyAttacksPlayerCheatKeys)) {
		_CHEAT_DONE;
		EverybodyAttacksPlayerCheat();
	} else if (!_CHEATCMP(sWeaponsForAllCheatKeys)) {
		_CHEAT_DONE;
		WeaponsForAllCheat();
	} else if (!_CHEATCMP(sFastTimeCheatKeys)) {
		_CHEAT_DONE;
		FastTimeCheat();
	} else if (!_CHEATCMP(sSlowTimeCheatKeys)) {
		_CHEAT_DONE;
		SlowTimeCheat();
	} else if (!_CHEATCMP(sUnusedCheat1Keys)) {
		_CHEAT_DONE;
	} else if (!_CHEATCMP(sStrongGripCheatKeys)) {
		_CHEAT_DONE;
		StrongGripCheat();
	} else if (!_CHEATCMP(sDoShowChaseStatCheatKeys)) {
		_CHEAT_DONE;
		DoShowChaseStatCheat();
	} else if (!_CHEATCMP(sUnusedCheat2Keys)) {
		_CHEAT_DONE;
	} else if (!_CHEATCMP(sSuicideCheatKeys)) {
		_CHEAT_DONE;
		SuicideCheat();
	} else if (!_CHEATCMP(sTrafficLightsCheatKeys)) {
		_CHEAT_DONE;
		TrafficLightsCheat();
	} else if (!_CHEATCMP(sMadCarsCheatKeys)) {
		_CHEAT_DONE;
		MadCarsCheat();
	} else if (!_CHEATCMP(sPinkCarsCheatKeys)) {
		_CHEAT_DONE;
		PinkCarsCheat();
	} else if (!_CHEATCMP(sBlackCarsCheatKeys)) {
		_CHEAT_DONE;
		BlackCarsCheat();
	} else if (!_CHEATCMP(sTrashmasterCheatKeys)) {
		_CHEAT_DONE;
		TrashmasterCheat();
	} else if (!_CHEATCMP(sUpsideDownCheatKeys1) || !_CHEATCMP(sUpsideDownCheatKeys2)) {
		_CHEAT_DONE;
		gTopsyTurvyCheat = !gTopsyTurvyCheat;
		CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
	} else if (!_CHEATCMP(sBackToTheFutureCheatKeys)) {
		_CHEAT_DONE;
		BackToTheFuture();
	} else if (!_CHEATCMP(sPickUpChicksCheatKeys)) {
		_CHEAT_DONE;
		PickUpChicksCheat();
	} else if (!_CHEATCMP(sUnusedCheat3Keys)) {
		_CHEAT_DONE;
	} else if (!_CHEATCMP(sFannyMagnetCheatKeys)) {
		_CHEAT_DONE;
		FannyMagnetCheat();
	} else if (!_CHEATCMP(sBigHeadsCheatKeys)) {
		_CHEAT_DONE;
		BigHeadsCheat();
	} else if (!_CHEATCMP(sMultiplayerUnlockCheat1Keys)) {
		_CHEAT_DONE;
		MultiplayerUnlockCheat1();
	} else if (!_CHEATCMP(sMultiplayerUnlockCheat2Keys)) {
		_CHEAT_DONE;
		MultiplayerUnlockCheat2();
	} else if (!_CHEATCMP(sMultiplayerUnlockCheat3Keys)) {
		_CHEAT_DONE;
		MultiplayerUnlockCheat3();
	} else if (!_CHEATCMP(sMultiplayerUnlockCheat4Keys)) {
		_CHEAT_DONE;
		MultiplayerUnlockCheat4();
	} else if (!_CHEATCMP(sBikeWheelsCheatKeys)) {
		_CHEAT_DONE;
		BikeWheelsCheat();
	} else if (!_CHEATCMP(sGlassCarsCheatKeys)) {
		_CHEAT_DONE;
		GlassCarsCheat();
	} else if (!_CHEATCMP(sCreditsCheatKeys)) {
		_CHEAT_DONE;
		CCredits::Start(0);
	}
}

float gStickExponent = 1.0f; // 3d0950, name ours
static unsigned char act_direct[6];
static unsigned char act_align[6];
// 16f7e8
void
unk_16f7e8(int16 *axis)
{
	int16 v = *axis - 128;
	if (v < 43 && v >= -42)
		*axis = 0;
	else
		*axis = v > 0 ? Max(0, v - 42) * 127 / 85 : Min(0, v + 42) * 127 / 85;
}

// 16f870, "OS_GamepadButton" in the table: pressure of a button, four times as sensitive
void
unk_16f870(int16 *button)
{
	*button = Min(255, *button * 4);
}

void
CPad::UpdatePads()
{
	GetPad(0)->Update(0);
	GetPad(1)->NewState.Clear();
	GetPad(1)->OldState.Clear();
}

#define BUTTON(b) (DeviceManager.m_controllers[pad]->Get_##b() ? 255 : 0)
#define ANY_BUTTON_PRESSED(s) \
	(s.RightStickX || s.RightStickY || s.LeftStickX || s.LeftStickY || s.DPadUp || s.DPadDown || s.DPadLeft || \
		s.DPadRight || s.Triangle || s.Cross || s.Circle || s.Square || s.Start || s.Select || s.LeftShoulder1 || \
		s.LeftShoulder2 || s.RightShoulder1 || s.RightShoulder2 || s.LeftShock || s.RightShock)
void
CPad::Update(int16 pad)
{
	OldState = NewState;
	if (pad != 0)
		return;
	bObsoleteControllerMessage = false;
	DeviceManager.Refresh();
	float x = DeviceManager.m_controllers[0]->GetLeftStick().x;
	float y = DeviceManager.m_controllers[0]->GetLeftStick().y;
	if (gTopsyTurvyCheat) {
		x = -x;
		y = -y;
	}
	if (x > 0.0f)
		x = powf(x, gStickExponent);
	else
		x = -powf(-x, gStickExponent);
	if (y > 0.0f)
		y = powf(y, gStickExponent);
	else
		y = -powf(-y, gStickExponent);
	NewState.LeftStickX = x * 128.0f;
	NewState.LeftStickY = y * 128.0f;
	NewState.RightStickX = DeviceManager.m_controllers[pad]->GetRightStick().x * 128.0f;
	NewState.RightStickY = DeviceManager.m_controllers[pad]->GetRightStick().y * 128.0f;
	NewState.LeftStickDown = NewState.LeftStickY > 99 ? 255 : 0;
	NewState.LeftStickUp = NewState.LeftStickY < -99 ? 255 : 0;
	NewState.LeftStickLeft = NewState.LeftStickX < -99 ? 255 : 0;
	NewState.LeftStickRight = NewState.LeftStickX > 99 ? 255 : 0;
	NewState.LeftShoulder1 = BUTTON(l);
	NewState.RightShoulder1 = BUTTON(r);
	NewState.LeftShoulder2 = 0;
	NewState.RightShoulder2 = 0;
	NewState.DPadUp = BUTTON(up);
	NewState.DPadDown = BUTTON(down);
	NewState.DPadLeft = BUTTON(left);
	NewState.DPadRight = BUTTON(right);
	NewState.Start = BUTTON(start);
	NewState.Select = BUTTON(select);
	NewState.Square = BUTTON(square);
	NewState.Triangle = BUTTON(triangle);
	NewState.Cross = BUTTON(cross);
	NewState.Circle = BUTTON(circle);
	if (gTopsyTurvyCheat) {
		int16 temp = NewState.Triangle;
		NewState.Triangle = NewState.Cross;
		NewState.Cross = temp;
		temp = NewState.DPadUp;
		NewState.DPadUp = NewState.DPadDown;
		NewState.DPadDown = temp;
	}
	NewState.LeftShock = 0;
	NewState.RightShock = 0;
	if (ANY_BUTTON_PRESSED(NewState))
		LastTimeTouched = CTimer::GetTimeInMilliseconds();

	int16 id;
	int16 ext_id;
	int16 state;
	unsigned short paddata;
	unsigned char rdata[32];
	state = scePadGetState(pad, 0);
	switch (Phase) {
	case 0:
		if (state != 6 && state != 2)
			break;
		id = scePadInfoMode(pad, 0, 1, 0);
		if (id == 0)
			break;
		ext_id = scePadInfoMode(pad, 0, 2, 0);
		if (ext_id > 0)
			id = ext_id;
		switch (id) {
		case 4: // Digital controller
			Phase = 40; // Try for analog(dualshock)
			break;
		case 7: // Dualshock2 controller
			Phase = 70;
			break;
		default: Phase = 99; break;
		}
		break;
		// Analog Controller (old dualshock)
	case 40: // Analog Contoller check valid (otherwise fail phase)
		if (scePadInfoMode(pad, 0, 4, -1) == 0) {
			Phase = 99;
			break;
		}
		Phase++;
	case 41: // Analog controller: Request Lock analog mode (asynchronous)
		if (scePadSetMainMode(pad, 0, 1, 3) == 1)
			Phase++;
		break;
	case 42: // Analog controller: Check state of previous request
		if (scePadGetReqState(pad, 0) == 1) {
			Phase--;
		}
		if (scePadGetReqState(pad, 0) == 0) {
			// Lock mode complete
			Phase = 0; // Accept normal dualshock
		}
		break;
		// DualShock 2 Controller
	case 50: // Analog Contoller check valid (otherwise fail phase)
		if (scePadInfoMode(pad, 0, 4, -1) == 0) {
			Phase = 99;
			break;
		}
		Phase++;
	case 51: // Analog controller: Request Lock analog mode (asynchronous)
		if (scePadSetMainMode(pad, 0, 1, 3) == 1)
			Phase++;
		break;
	case 52: // Analog controller: Check state of previous request
		if (scePadGetReqState(pad, 0) == 1) {
			Phase--;
		}
		if (scePadGetReqState(pad, 0) == 0) {
			// Lock mode complete
			Phase = 70;
		}
		break;
	case 70: // DualShock 2 check pressure sensitive possible
		if (scePadInfoPressMode(pad, 0) == 1) {
			Phase = 76;
			break;
		}
		Phase = 99;
		break;
	case 76: // DualShock2 enable pressure sensitive mode (asynchronous function)
		if (scePadEnterPressMode(pad, 0) == 1)
			Phase++;
		break;
	case 77: // Dualshock2 check status of request pressure sensitive mode
		if (scePadGetReqState(pad, 0) == 1)
			Phase--;
		if (scePadGetReqState(pad, 0) == 0) {
			Phase = 80;
		}
		break;
		// DualShock 2 Controller
	case 80: // Set motors
		if (scePadInfoAct(pad, 0, -1, 0) == 0) {
			Phase = 99;
		}
		act_align[0] = 0; // Offset 0 for motor0
		act_align[1] = 1; // Offset 1 for motor1
		for (uint16 i = 2; i < 6; i++)
			act_align[i] = 0xff;
		// Asynchronous function
		if (scePadSetActAlign(pad, 0, act_align) == 0)
			break;
		Phase++;
		break;
	case 81:
		if (scePadGetState(pad, 0) != 5) {
			Phase = 99;
		}
		break;
	default:
		if (state == 7)
			break;
		if (state == 6 || state == 2) {
			if (ShakeDur) {
				ShakeDur = Max(0, ShakeDur - (int32)CTimer::GetTimeStepInMilliseconds());
				if (ShakeDur == 0) {
					act_direct[0] = 0;
					act_direct[1] = 0;
					scePadSetActDirect(pad, 0, act_direct);
				} else {
					act_direct[0] = 0;
					act_direct[1] = (unsigned char)ShakeFreq;
					scePadSetActDirect(pad, 0, act_direct);
				}
			}
			if (scePadRead(pad, 0, rdata) == 0) {
				NewState.Clear();
				break;
			}
			if ((rdata[0] == 0)) {
				paddata = (unsigned short)(0xffff ^ ((rdata[2] << 8) | rdata[3]));
				if ((rdata[1] >> 4) != 7) {
					NewState.Clear();
					if (pad == 0)
						bObsoleteControllerMessage = true;
				} else {
					if (CRecordDataForGame::RecordingState != RECORDSTATE_2 &&
						!CRecordDataForChase::ShouldThisPadBeLeftAlone(pad)) {
						if ((rdata[1] & 0xF) != 9) {
							NewState.DPadUp = (paddata & 0x1000) ? 255 : 0;
							NewState.DPadDown = (paddata & 0x4000) ? 255 : 0;
							NewState.DPadLeft = (paddata & 0x8000) ? 255 : 0;
							NewState.DPadRight = (paddata & 0x2000) ? 255 : 0;
							NewState.Triangle = (paddata & 0x10) ? 255 : 0;
							NewState.Cross = (paddata & 0x40) ? 255 : 0;
							NewState.Square = (paddata & 0x80) ? 255 : 0;
							NewState.Circle = (paddata & 0x20) ? 255 : 0;
							NewState.Start = (paddata & 0x800) ? 255 : 0;
							NewState.Select = (paddata & 0x100) ? 255 : 0;
							NewState.LeftShoulder1 = (paddata & 4) ? 255 : 0;
							NewState.LeftShoulder2 = (paddata & 1) ? 255 : 0;
							NewState.RightShoulder1 = (paddata & 8) ? 255 : 0;
							NewState.RightShoulder2 = (paddata & 2) ? 255 : 0;
							NewState.LeftShock = (paddata & 0x200) ? 255 : 0;
							NewState.RightShock = (paddata & 0x400) ? 255 : 0;
							NewState.RightStickX = rdata[4];
							NewState.RightStickY = rdata[5];
							NewState.LeftStickX = rdata[6];
							NewState.LeftStickY = rdata[7];
							unk_16f7e8(&NewState.RightStickX);
							unk_16f7e8(&NewState.RightStickY);
							unk_16f7e8(&NewState.LeftStickX);
							unk_16f7e8(&NewState.LeftStickY);
						} else {
							NewState.DPadUp = rdata[10];
							unk_16f870(&NewState.DPadUp);
							NewState.DPadDown = rdata[11];
							unk_16f870(&NewState.DPadDown);
							NewState.DPadLeft = rdata[9];
							unk_16f870(&NewState.DPadLeft);
							NewState.DPadRight = rdata[8];
							unk_16f870(&NewState.DPadRight);
							NewState.Triangle = rdata[12];
							unk_16f870(&NewState.Triangle);
							NewState.Cross = rdata[14];
							unk_16f870(&NewState.Cross);
							NewState.Square = rdata[15];
							unk_16f870(&NewState.Square);
							NewState.Circle = rdata[13];
							unk_16f870(&NewState.Circle);
							NewState.Start = (paddata & 0x800) ? 255 : 0;
							NewState.Select = (paddata & 0x100) ? 255 : 0;
							NewState.LeftShoulder1 = rdata[16];
							NewState.LeftShoulder2 = rdata[18];
							NewState.RightShoulder1 = rdata[17];
							NewState.RightShoulder2 = rdata[19];
							NewState.LeftShock = (paddata & 0x200) ? 255 : 0;
							NewState.RightShock = (paddata & 0x400) ? 255 : 0;
							NewState.RightStickX = rdata[4];
							NewState.RightStickY = rdata[5];
							NewState.LeftStickX = rdata[6];
							NewState.LeftStickY = rdata[7];
							unk_16f7e8(&NewState.RightStickX);
							unk_16f7e8(&NewState.RightStickY);
							unk_16f7e8(&NewState.LeftStickX);
							unk_16f7e8(&NewState.LeftStickY);
						}
					}
				}
				if (ANY_BUTTON_PRESSED(NewState))
					LastTimeTouched = CTimer::GetTimeInMilliseconds();
				break;
			}
			if (++iCurrHornHistory >= 8)
				iCurrHornHistory = 0;
			bHornHistory[iCurrHornHistory] = GetHorn();
			NewState.Clear();
			return;
		}
		break;
	}
	if (pad == 0) {
		bOldDisplayNoControllerMessage = bDisplayNoControllerMessage;
		if (state == 0) {
			bDisplayNoControllerMessage = true;
			Phase = 0;
			if (!FrontEndMenuManager.m_bMenuActive && !CMenuManager::m_bPauseMenuDisabled)
				CMenuManager::unk_3d8bae = true;
		} else {
			if (!FrontEndMenuManager.m_bMenuActive)
				CMenuManager::unk_3d8bae = false;
			bDisplayNoControllerMessage = false;
		}
		if (bObsoleteControllerMessage && !FrontEndMenuManager.m_bMenuActive) {
			if (!CMenuManager::m_bPauseMenuDisabled)
				CMenuManager::unk_3d8bae = true;
		}
		if (CMenuManager::m_bPauseMenuDisabled)
			CMenuManager::unk_3d8bae = false;
	}
	if (++iCurrHornHistory >= 8)
		iCurrHornHistory = 0;
	bHornHistory[iCurrHornHistory] = GetHorn();
	for (int32 i = 8; i >= 0; i--)
		SteeringLeftRightBuffer[i + 1] = SteeringLeftRightBuffer[i];
	if (!bDisplayNoControllerMessage)
		CGame::bDemoMode = false;
	if (JustOutOfFrontend != 0)
		--JustOutOfFrontend;
}
void
CPad::FixPadsAfterSave()
{
	UpdatePads();
	if (bObsoleteControllerMessage) {
		GetPad(0)->Phase = 0;
		bObsoleteControllerMessage = false;
	}
}
void
CPad::DoCheats()
{
	GetPad(0)->DoCheats(0);
}
void
CPad::DoCheats(int16)
{
	if (GetTriangleJustDown())
		AddToCheatString('T');
	if (GetCircleJustDown())
		AddToCheatString('C');
	if (GetCrossJustDown_())
		AddToCheatString('X');
	if (GetSquareJustDown())
		AddToCheatString('S');
	if (DPadUpJustDown())
		AddToCheatString('U');
	if (DPadDownJustDown())
		AddToCheatString('D');
	if (DPadLeftJustDown())
		AddToCheatString('L');
	if (DPadRightJustDown())
		AddToCheatString('R');
	if (GetLeftShoulder1JustDown())
		AddToCheatString('1');
	if (GetRightShoulder1JustDown())
		AddToCheatString('2');
}
void
CPad::StopPadsShaking()
{
	GetPad(0)->StopShaking(0);
}
void
CPad::StopShaking(int16 pad)
{
	ShakeDur = 0;
	ShakeFreq = 0;
	if (Phase == 99) {
		act_direct[0] = 0;
		act_direct[1] = 0;
		scePadSetActDirect(pad, 0, act_direct);
	}
}
CPad *
CPad::GetPad(int32 pad)
{
	return &Pads[pad];
}
int16
CPad::GetSteeringLeftRight()
{
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 0:
	case 3: {
		int16 axis = GetLeftStickX();
		int16 dpad = (GetDPadRight() - GetDPadLeft()) / 2;
		int16 value;
		if (Abs(axis) > Abs(dpad))
			value = axis;
		else
			value = dpad;
		SteeringLeftRightBuffer[0] = value;
		return SteeringLeftRightBuffer[DrunkDrivingBufferUsed];
	}
	case 1:
	case 4: SteeringLeftRightBuffer[0] = GetLeftStickX(); return SteeringLeftRightBuffer[DrunkDrivingBufferUsed];
	}
	return 0;
}
int16
CPad::GetSteeringUpDown()
{
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 0:
	case 3: {
		int16 axis = GetLeftStickY();
		int16 dpad = (GetDPadDown() - GetDPadUp()) / 2;
		if (Abs(axis) > Abs(dpad))
			return axis;
		else
			return dpad;
	}
	case 1:
	case 4: return GetLeftStickY();
	}
	return 0;
}
int16
CPad::GetCarGunUpDown()
{
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 0:
	case 1:
	case 3: return NewState.RightStickY;
	case 4: return (GetDPadUp() - GetDPadDown()) / 2;
	}
	return 0;
}
int16
CPad::GetCarGunLeftRight(bool)
{
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 0:
	case 1:
	case 3: return NewState.RightStickX;
	case 4: return (GetDPadRight() - GetDPadLeft()) / 2;
	}
	return 0;
}
int16
CPad::GetPedWalkLeftRight()
{
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 0:
	case 3: {
		int16 axis = GetLeftStickX();
		int16 dpad = (GetDPadRight() - GetDPadLeft()) / 2;
		if (Abs(axis) > Abs(dpad))
			return axis;
		else
			return dpad;
	}
	case 1:
	case 4: return GetLeftStickX();
	}
	return 0;
}
int16
CPad::GetAnalogueLeftRight()
{
	switch (Mode) {
	case 0:
	case 3: {
		int16 axis = GetLeftStickX();
		int16 dpad = (GetDPadRight() - GetDPadLeft()) / 2;
		if (Abs(axis) > Abs(dpad))
			return axis;
		else
			return dpad;
	}
	case 1:
	case 4: return GetLeftStickX();
	}
	return 0;
}
int16
CPad::GetPedWalkUpDown()
{
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 0:
	case 3: {
		int16 axis = GetLeftStickY();
		int16 dpad = (GetDPadDown() - GetDPadUp()) / 2;
		if (Abs(axis) > Abs(dpad))
			return axis;
		else
			return dpad;
	}
	case 1:
	case 4: return GetLeftStickY();
	}
	return 0;
}
int16
CPad::GetAnalogueUpDown()
{
	switch (Mode) {
	case 0:
	case 3: {
		int16 axis = GetLeftStickY();
		int16 dpad = (GetDPadDown() - GetDPadUp()) / 2;
		if (Abs(axis) > Abs(dpad))
			return axis;
		else
			return dpad;
	}
	case 1:
	case 4: return GetLeftStickY();
	}
	return 0;
}
bool
CPad::GetLookLeft()
{
	if (ArePlayerControlsDisabled())
		return false;
	if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle &&
		TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON)
		return false;
	return NewState.LeftShoulder2 && !NewState.RightShoulder2;
}
bool
CPad::GetLookRight()
{
	if (ArePlayerControlsDisabled())
		return false;
	if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle &&
		TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON)
		return false;
	return NewState.RightShoulder2 && !NewState.LeftShoulder2;
}
bool
CPad::GetLookBehindForCar()
{
	if (ArePlayerControlsDisabled())
		return false;
	if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle &&
		TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON)
		return false;
	return NewState.RightShoulder2 && NewState.LeftShoulder2;
}
bool
CPad::GetLookBehindForPed()
{
	if (CGame::currArea != 0)
		return false;
	if (ArePlayerControlsDisabled())
		return false;
	return NewState.RightShock != 0;
}
bool
CPad::GetHorn()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0: return NewState.LeftShock != 0;
	case 1: return NewState.LeftShoulder1 != 0;
	case 3: return NewState.RightShoulder1 != 0;
	case 4: return NewState.LeftShock != 0;
	default: unk_16c7b0(); break;
	}
	return false;
}
bool
CPad::HornJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0: return NewState.LeftShock && !OldState.LeftShock;
	case 1: return NewState.LeftShoulder1 && !OldState.LeftShoulder1;
	case 3: return NewState.RightShoulder1 && !OldState.RightShoulder1;
	case 4: return NewState.LeftShock && !OldState.LeftShock;
	default: unk_16c7b0(); break;
	}
	return false;
}
bool
CPad::GetCarGunFired()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 3: return NewState.Circle != 0;
	case 4: return NewState.RightShoulder1 != 0;
	}
	PC_ONLY(return false;) // not for mode 2
}
bool
CPad::CarGunJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 3: return NewState.Circle && !OldState.Circle;
	case 4: return NewState.RightShoulder1 && !OldState.RightShoulder1;
	}
	PC_ONLY(return false;) // not for mode 2
}
bool
CPad::CarGunJustUp()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 3: return !NewState.Circle && OldState.Circle;
	case 4: return !NewState.RightShoulder1 && OldState.RightShoulder1;
	}
	PC_ONLY(return false;) // not for mode 2
}
int16
CPad::GetHandBrake()
{
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 0:
	case 1: return NewState.RightShoulder1;
	case 3: return NewState.Triangle;
	case 4: return NewState.LeftShoulder1;
	default: unk_16c7b0(); break;
	}
	return 0;
}
int16
CPad::GetBrake()
{
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 0: return NewState.Square;
	case 1:
	case 3: return NewState.Square;
	case 4: {
		int32 axis = 2 * NewState.RightStickY;
		return Max(0, axis);
	}
	default: unk_16c7b0(); break;
	}
	return 0;
}
bool
CPad::JumpJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 3:
	case 4: return NewState.Square && !OldState.Square;
	}
	return false;
}
bool
CPad::GetExitVehicle()
{
	if (ArePlayerControlsDisabled())
		return false;
	if (unk_84 != 0)
		return false;
	if (JustOutOfFrontend != 0)
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 4: return NewState.Triangle != 0;
	case 3: return NewState.LeftShoulder1 != 0;
	default: unk_16c7b0(); break;
	}
	return false;
}
bool
CPad::ExitVehicleJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	if (JustOutOfFrontend != 0)
		return false;
	if (unk_84 != 0)
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 4: return NewState.Triangle && !OldState.Triangle;
	case 3: return NewState.LeftShoulder1 && !OldState.LeftShoulder1;
	default: unk_16c7b0(); break;
	}
	return false;
}
int32
CPad::GetWeapon()
{
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 0:
	case 1: return NewState.Circle;
	case 3: return NewState.Cross;
	case 4: return NewState.RightShoulder1;
	}
	return 0;
}
bool
CPad::WeaponJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1: return NewState.Circle && !OldState.Circle;
	case 3: return NewState.Cross && !OldState.Cross;
	case 4: return NewState.RightShoulder1 && !OldState.RightShoulder1;
	}
	return false;
}
int16
CPad::GetAccelerate()
{
	if (ArePlayerControlsDisabled())
		return 0;
	switch (Mode) {
	case 0:
	case 1:
	case 3: {
		int16 accel = NewState.Cross;
		if (accel != 0 && accel < 150)
			accel = 150;
		return accel;
	}
	case 4: {
		int32 axis = 2 * -NewState.RightStickY;
		return Max(0, axis);
	}
	default: unk_16c7b0(); break;
	}
	return 0;
}
bool
CPad::CycleCameraModeUpJustDown()
{
	switch (Mode) {
	case 0:
	case 3:
	case 4: return NewState.Select && !OldState.Select;
	case 1: return DPadUpJustDown();
	default: unk_16c7b0(); break;
	}
	return false;
}
bool
CPad::CycleCameraModeDownJustDown()
{
	switch (Mode) {
	case 0:
	case 3:
	case 4: return false;
	case 1: return DPadDownJustDown();
	default: unk_16c7b0(); break;
	}
	return false;
}
bool
CPad::CycleCameraModeJustDown()
{
	return CycleCameraModeUpJustDown() || CycleCameraModeDownJustDown();
}
bool
CPad::ChangeStationUpJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0: return NewState.LeftShoulder1 && !OldState.LeftShoulder1;
	case 1: return NewState.Select && !OldState.Select;
	case 3: return NewState.LeftShock && !OldState.LeftShock;
	case 4: return NewState.Circle && !OldState.Circle;
	default: unk_16c7b0(); break;
	}
	return false;
}
bool
CPad::ChangeStationDownJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 3:
	case 4: return false;
	default: unk_16c7b0(); break;
	}
	return false;
}
bool
CPad::CycleWeaponLeftJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 3:
	case 4: return NewState.LeftShoulder2 && !OldState.LeftShoulder2;
	default: unk_16c7b0(); break;
	}
	return false;
}
bool
CPad::CycleWeaponRightJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 3:
	case 4: return NewState.RightShoulder2 && !OldState.RightShoulder2;
	default: unk_16c7b0(); break;
	}
	return false;
}
bool
CPad::GetTarget()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 3: return NewState.RightShoulder1 != 0;
	case 4: return NewState.LeftShoulder1 != 0;
	}
	return false;
}
bool
CPad::TargetJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 3: return NewState.RightShoulder1 && !OldState.RightShoulder1;
	case 4: return NewState.LeftShoulder1 && !OldState.LeftShoulder1;
	}
	return false;
}
bool
CPad::DuckJustDown()
{
	return false;
}
bool
CPad::GetSprint()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 4:
		if (NewState.Cross && Abs(GetPedWalkLeftRight()) + Abs(GetPedWalkUpDown()) > 64)
			return true;
		break;
	case 3:
		if (NewState.Circle && Abs(GetPedWalkLeftRight()) + Abs(GetPedWalkUpDown()) > 64)
			return true;
		break;
	}
	return false;
}
bool
CPad::ForceCameraBehindPlayer()
{
	if (ArePlayerControlsDisabled())
		return false;
	if (GetLookBehindForPed() &&
		(FindPlayerPed()->m_nPedState == PED_ATTACK || FindPlayerPed()->m_nPedState == PED_FIGHT))
		return false;
	switch (Mode) {
	case 0:
	case 1: return NewState.LeftShoulder1 != 0;
	case 3: return NewState.Triangle != 0;
	case 4: return NewState.Circle != 0;
	}
	return false;
}
bool
CPad::unk_172220()
{
	return false;
}
bool
CPad::SniperZoomIn()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 4: return NewState.Square != 0;
	case 3: return NewState.Triangle != 0;
	}
	return false;
}
bool
CPad::SniperZoomOut()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1:
	case 4: return NewState.Cross != 0;
	case 3: return NewState.Square != 0;
	}
	return false;
}
bool
CPad::ShiftTargetLeftJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	return NewState.LeftShoulder2 && !OldState.LeftShoulder2;
}
bool
CPad::ShiftTargetRightJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	return NewState.RightShoulder2 && !OldState.RightShoulder2;
}
bool
CPad::ForceCameraBehindPlayerJustDown()
{
	if (ArePlayerControlsDisabled())
		return false;
	switch (Mode) {
	case 0:
	case 1: return NewState.LeftShoulder1 && !OldState.LeftShoulder1;
	case 3: return NewState.Triangle && !OldState.Triangle;
	case 4: return NewState.Circle && !OldState.Circle;
	}
	PC_ONLY(return false;) // not for mode 2
}
int16
CPad::SniperModeLookLeftRight()
{
	int16 axis = GetLeftStickX();
	int16 dpad = (GetDPadRight() - GetDPadLeft()) / 2;
	if (Abs(axis) > Abs(dpad))
		return axis;
	else
		return dpad;
}
int16
CPad::SniperModeLookUpDown()
{
	int16 axis, dpad;
	if (bInvertLook4Pad) {
		axis = -GetLeftStickY();
		dpad = (GetDPadUp() - GetDPadDown()) / 2;
	} else {
		axis = GetLeftStickY();
		dpad = (GetDPadDown() - GetDPadUp()) / 2;
	}
	if (Abs(axis) > Abs(dpad))
		return axis;
	else
		return dpad;
}
int16
CPad::LookAroundLeftRight()
{
	return GetPad(0)->NewState.RightStickX;
}
int16
CPad::LookAroundUpDown()
{
	if (bInvertLook4Pad) {
		int16 y = GetPad(0)->NewState.RightStickY;
		return -y;
	}
	return GetPad(0)->NewState.RightStickY;
}
bool
CPad::GuiSelect()
{
	if (GetAnaloguePadLeft() || DPadLeftJustDown())
		return true;
	return false;
}
bool
CPad::GuiBack()
{
	if (GetAnaloguePadRight() || DPadRightJustDown())
		return true;
	return false;
}
bool
CPad::GuiUp()
{
	if (GetAnaloguePadUp() || DPadUpJustDown())
		return true;
	return false;
}
bool
CPad::GetSkipCutscene()
{
	if (GetAnaloguePadDown() || DPadDownJustDown())
		return true;
	return false;
}
bool
CPad::GetCross()
{
	return NewState.Cross != 0;
}
bool
CPad::GetTriangle()
{
	return NewState.Triangle != 0;
}
bool
CPad::GetTriangleJustUp()
{
	return !NewState.Triangle && OldState.Triangle;
}
bool
CPad::GetCrossJustDown()
{
	return NewState.Cross && !OldState.Cross;
}
bool
CPad::GetOddJobTrigger()
{
	switch (Mode) {
	case 0:
	case 1:
	case 3: return NewState.RightShock != 0;
	case 4: return NewState.Square != 0;
	default: unk_16c7b0(); break;
	}
	return false;
}
bool
CPad::EnterFreeAim()
{
	REPLAY(if (DoesMouseAim()) return true;)
	switch (Mode) {
	case 0:
	case 1:
	case 3:
	case 4: return NewState.LeftShock != 0;
	default: unk_16c7b0(); break;
	}
	return false;
}
void
CPad::ResetAverageWeapon()
{
	AverageWeapon = GetWeapon();
	AverageEntries = 1;
}
void
CPad::ResetCheats()
{
	CWeather::ReleaseWeather();
	gbFastTime = false;
	CTimer::ms_fTimeScale = 1.0f;
	CPopulation::ms_bGivePedsWeapons = false;
	CVehicle::bWheelsOnlyCheat = false;
	CVehicle::bAllDodosCheat = false;
	CVehicle::bCheat3 = false;
	CVehicle::bCheat4 = false;
	CVehicle::bCheat5 = false;
	CVehicle::bAllTaxisHaveNitro = false;
	CVehicle::bHoverCheat = false;
	CVehicle::bCheat8 = false;
	CVehicle::bCheat9 = false;
	CVehicle::bCheat10 = false;
	gbBlackCars = false;
	gbPinkCars = false;
	CCarCtrl::bMadDriversCheat = false;
	CTrafficLights::bGreenLightsCheat = false;
	CStats::ShowChaseStatOnScreen = 0;
	CPed::unk_3d4e84 = false;
	CPed::bNastyLimbsCheat = false;
	CPed::bFannyMagnetCheat = false;
	CPed::bPedCheat3 = false;
}
bool
CPad::GetAnaloguePadUp()
{
	static int16 oldfStickY = 0;
	int16 leftStickY = GetPad(0)->GetLeftStickY();
	if (leftStickY < -15 && oldfStickY >= -5) {
		oldfStickY = leftStickY;
		return true;
	} else {
		oldfStickY = leftStickY;
		return false;
	}
}
bool
CPad::GetAnaloguePadDown()
{
	static int16 oldfStickY = 0;
	int16 leftStickY = GetPad(0)->GetLeftStickY();
	if (leftStickY > 15 && oldfStickY <= 5) {
		oldfStickY = leftStickY;
		return true;
	} else {
		oldfStickY = leftStickY;
		return false;
	}
}
bool
CPad::GetAnaloguePadLeft()
{
	static int16 oldfStickX = 0;
	int16 leftStickX = GetPad(0)->GetLeftStickX();
	if (leftStickX < -15 && oldfStickX >= -5) {
		oldfStickX = leftStickX;
		return true;
	} else {
		oldfStickX = leftStickX;
		return false;
	}
}
bool
CPad::GetAnaloguePadRight()
{
	static int16 oldfStickX = 0;
	int16 leftStickX = GetPad(0)->GetLeftStickX();
	if (leftStickX > 25 && oldfStickX <= 20) {
		oldfStickX = leftStickX;
		return true;
	} else {
		oldfStickX = leftStickX;
		return false;
	}
}
int32
CPad::GetDPadUp()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickUp;
	return NewState.DPadUp;
}
int32
CPad::GetDPadDown()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickDown;
	return NewState.DPadDown;
}
int32
CPad::GetDPadLeft()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickLeft;
	return NewState.DPadLeft;
}
int32
CPad::GetDPadRight()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickRight;
	return NewState.DPadRight;
}
bool
CPad::DPadUpJustDown()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickUp && !OldState.LeftStickUp;
	return NewState.DPadUp && !OldState.DPadUp;
}
bool
CPad::DPadDownJustDown()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickDown && !OldState.LeftStickDown;
	return NewState.DPadDown && !OldState.DPadDown;
}
bool
CPad::DPadLeftJustDown()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickLeft && !OldState.LeftStickLeft;
	return NewState.DPadLeft && !OldState.DPadLeft;
}
bool
CPad::DPadLeftJustUp()
{
	if (m_bSwapNippleAndDPad)
		return !NewState.LeftStickLeft && OldState.LeftStickLeft;
	return !NewState.DPadLeft && OldState.DPadLeft;
}
bool
CPad::DPadRightJustDown()
{
	if (m_bSwapNippleAndDPad)
		return NewState.LeftStickRight && !OldState.LeftStickRight;
	return NewState.DPadRight && !OldState.DPadRight;
}
bool
CPad::DPadRightJustUp()
{
	if (m_bSwapNippleAndDPad)
		return !NewState.LeftStickRight && OldState.LeftStickRight;
	return !NewState.DPadRight && OldState.DPadRight;
}
int16
CPad::GetLeftStickX()
{
	if (m_bSwapNippleAndDPad)
		return (NewState.DPadRight - NewState.DPadLeft) / 2;
	return NewState.LeftStickX;
}
int16
CPad::GetLeftStickY()
{
	if (m_bSwapNippleAndDPad)
		return (NewState.DPadDown - NewState.DPadUp) / 2;
	return NewState.LeftStickY;
}

bool CPad::bOldDisplayNoControllerMessage;
bool CPad::bObsoleteControllerMessage; // 0x3D9CD4
bool CPad::bDisplayNoControllerMessage; // 0x3D9CDC
