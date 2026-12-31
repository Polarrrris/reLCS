// For tests: what is not a mission (commands in the file of LCS_TEST, TestScript.cpp), and which commands of the
// scripts have run.
//   N var V N         global variable V of the scripts (as in tests/tools/scm.py, G4: 4) becomes the whole number N
//   N goto V N M      the player to the place in the global variables V, V + N, V + 2 N (arrays of the scripts), M
//   metres above it N collect M S     to all pickups of model M (0: all; as aPickUps has it), one every S pictures:
//   packages, rampages, weapons in shops N frenzy S        while a rampage runs, every S pictures one target near the
//   player dies; 0: off N jump V N SPEED  the vehicle of the player at the place V, V + N, V + 2 N (metres a second
//   forward and up), for the unique jumps N weapon T A      weapon type T with A rounds and into the hand N shot A the
//   player's weapon is fired A times, the way he looks N intogarage I    the player with his vehicle into garage I,
//   which opens before N cheat I         cheat I of the list below N money M, N wasted, N busted
// LCS_COVERAGE=FILE: at the end the commands of MAIN.SCM that have run (offset in the file without the 8 bytes at its
// beginning), see tests/tools/coverage.py
#include "skel.h"
#include "darkel.h"
#include "garages.h"
#include "general.h"
#include "pathfind.h"
#include "ped.h"
#include "pickups.h"
#include "playerinfo.h"
#include "pools.h"
#include "script.h"
#include "streaming.h"
#include "vehicle.h"
#include "weapon.h"
#include "world.h"
#include "zones.h"
typedef struct _IO_FILE FILE;
extern "C" {
FILE *fopen(const char *, const char *);
int fclose(FILE *);
}
void Place(CPlayerPed *player, CVector pos); // TestScript.cpp

static int32 gMission = -1;
static uint32 gRan[1 << 21]; // the last picture, + 1
static bool gRecord;
void
ScriptLoaded(int32 mission)
{
	gMission = mission;
}
void
ScriptRuns(uint32 ip)
{
	if (ip >= CTheScripts::MainScriptSize) {
		if (gMission < 0)
			return;
		ip += CTheScripts::MultiScriptArray[gMission] - CTheScripts::MainScriptSize;
	}
	if (ip < 1 << 21)
		gRan[ip] = gNumPictures + 1;
}
void
CoverageExit()
{
	const char *name = getenv(GAME_ENV "COVERAGE");
	FILE *f = name ? fopen(name, "w") : nil;
	if (f == nil)
		return;
	for (uint32 i = 0; i < 1 << 21; i++)
		if (gRan[i])
			fprintf(f, "%u %u\n", i, gRan[i] - 1);
	fclose(f);
}

void WeaponCheat1();
void WeaponCheat2();
void WeaponCheat3();
void BikeWheelsCheat();
void GlassCarsCheat();
void RhinoCheat();
void TrashmasterCheat();
void BlowUpCarsCheat();
void ChangePlayerCheat();
void MayhemCheat();
void EverybodyAttacksPlayerCheat(); // Pad.cpp
void WeaponsForAllCheat();
void FastTimeCheat();
void SlowTimeCheat();
void MoneyCheat();
void ArmourCheat();
void WantedLevelUpCheat();
void WantedLevelDownCheat();
void SunnyWeatherCheat();
void ExtraSunnyWeatherCheat();
void CloudyWeatherCheat();
void RainyWeatherCheat();
void FoggyWeatherCheat();
void FastWeatherCheat();
void StrongGripCheat();
void BigHeadsCheat();
void DoShowChaseStatCheat();
void TrafficLightsCheat();
void MadCarsCheat();
void PinkCarsCheat();
void BlackCarsCheat();
void PickUpChicksCheat();
static void (*const gCheats[])() = { WeaponCheat1, WeaponCheat2, WeaponCheat3, BikeWheelsCheat, GlassCarsCheat,
	RhinoCheat, TrashmasterCheat, BlowUpCarsCheat, ChangePlayerCheat, MayhemCheat, EverybodyAttacksPlayerCheat,
	WeaponsForAllCheat, FastTimeCheat, SlowTimeCheat, MoneyCheat, ArmourCheat, WantedLevelUpCheat, WantedLevelDownCheat,
	SunnyWeatherCheat, ExtraSunnyWeatherCheat, CloudyWeatherCheat, RainyWeatherCheat, FoggyWeatherCheat,
	FastWeatherCheat, StrongGripCheat, BigHeadsCheat, DoShowChaseStatCheat, TrafficLightsCheat, MadCarsCheat,
	PinkCarsCheat, BlackCarsCheat, PickUpChicksCheat };

static CVector
ScriptPlace(float v, float n)
{
	const float *g = (const float *)CTheScripts::ScriptSpace;
	const int32 i = (int32)v, k = (int32)n;
	return CVector(g[i], g[i + k], g[i + 2 * k]);
}

static int32 gCollect, gCollectEvery, gCollectNext, gFrenzy;
static void
Collect(CPlayerPed *player)
{
	for (; gCollectNext < NUMPICKUPS; gCollectNext++) {
		CPickup &p = CPickups::aPickUps[gCollectNext];
		if (p.m_eType == PICKUP_NONE || p.m_bRemoved || p.IsMine() || (gCollect && p.m_eModelIndex != gCollect))
			continue;
		printf("test: picture %u pickup %d model %d type %d\n", gNumPictures, gCollectNext, p.m_eModelIndex, p.m_eType);
		const CVector at = p.m_vecPos;
		gCollectNext++;
		CStreaming::LoadScene(at);
		CPhysical *e = player->InVehicle() ? (CPhysical *)player->m_pMyVehicle : (CPhysical *)player;
		Place(player, at);
		if ((e->GetPosition() - at).Magnitude() > 2.0f)
			e->Teleport(at + CVector(0.0f, 0.0f, 0.3f));
		return;
	}
	gCollectEvery = 0;
	printf("test: picture %u no more pickups\n", gNumPictures);
}

void Wander(CPlayerPed *player, float far = 1.0f); // AutoPlay.cpp
static bool
Wanted(int32 model)
{
	const int32 m[4] = { CDarkel::ModelToKill, CDarkel::ModelToKill2, CDarkel::ModelToKill3, CDarkel::ModelToKill4 };
	for (int32 i = 0; i < 4; i++)
		if (m[i] == model)
			return true;
	return m[0] < 0;
}
static void
Frenzy(CPlayerPed *player)
{
	static bool ran;
	const bool now = CDarkel::FrenzyOnGoing();
	if (now != ran)
		printf("test: picture %u rampage %s, weapon %d, model %d, kills needed %d, status %d\n", gNumPictures,
			now ? "begins" : "is over", CDarkel::WeaponType, CDarkel::ModelToKill, CDarkel::KillsNeeded,
			CDarkel::Status);
	ran = now;
	if (!now || gNumPictures % gFrenzy)
		return;
	static uint32 none;
	if (none > 40) {
		none = 0;
		Wander(player);
	}
	CPed *best = nil;
	float least = 80.0f;
	for (int32 i = CPools::GetPedPool()->GetSize() - 1; i >= 0; i--) {
		CPed *p = CPools::GetPedPool()->GetSlot(i);
		if (p == nil || p == player || p->DyingOrDead() || p->InVehicle() || !Wanted(p->GetModelIndex()))
			continue;
		const float d = (p->GetPosition() - player->GetPosition()).Magnitude();
		if (d < least) {
			least = d;
			best = p;
		}
	}
	if (best) {
		best->m_fHealth = 1.0f;
		best->m_fArmour = 0.0f;
		best->InflictDamage(player,
			CDarkel::WeaponType < 0 ? WEAPONTYPE_M4
				: CDarkel::WeaponType == WEAPONTYPE_ROCKETLAUNCHER || CDarkel::WeaponType == WEAPONTYPE_GRENADE
				? WEAPONTYPE_EXPLOSION
				: (eWeaponType)CDarkel::WeaponType,
			200.0f, CDarkel::bNeedHeadShot ? PEDPIECE_HEAD : PEDPIECE_TORSO, 0);
	} else
		none++;
	CVehicle *car = nil;
	least = 80.0f;
	for (int32 i = CPools::GetVehiclePool()->GetSize() - 1; i >= 0; i--) {
		CVehicle *v = CPools::GetVehiclePool()->GetSlot(i);
		if (v == nil || v == player->m_pMyVehicle || v->GetStatus() == STATUS_WRECKED ||
			v->VehicleCreatedBy == PERMANENT_VEHICLE || CDarkel::ModelToKill == -1)
			continue;
		const float d = (v->GetPosition() - player->GetPosition()).Magnitude();
		if (d > 12.0f && d < least) {
			least = d;
			car = v;
		}
	}
	if (car && best == nil) {
		car->m_fHealth = 0.0f;
		car->BlowUpCar(player);
	}
}

bool
TestActivity(const char *name, const float *a) // true: the command is one of these
{
	CPlayerPed *player = FindPlayerPed();
#define IS(text) (strcmp(name, text) == 0)
	if (IS("mycar")) { // the player's vehicle in a variable, as the scripts that offer races do before they start the
						// mission
		CVehicle *v = FindPlayerVehicle();
		if (v)
			*(int32 *)&CTheScripts::ScriptSpace[(int32)a[0] * 4] = CPools::GetVehiclePool()->GetIndex(v);
		return true;
	}
	if (IS("script")) {
		CTheScripts::StartNewScript((int32)a[0]);
		printf("test: picture %u script at %d\n", gNumPictures, (int32)a[0]);
		return true;
	} // place in the file, as in the lists of tests/tools
	if (IS("ip")) { // the running mission goes on at another place of its script
		CRunningScript *p = CTheScripts::pActiveScripts;
		while (p && !p->m_bIsMissionScript)
			p = p->GetNext();
		printf("test: picture %u the mission goes on at %d%s\n", gNumPictures, (int32)a[0],
			p && gMission >= 0 ? "" : ", but there is none");
		fflush(stdout);
		if (p && gMission >= 0) {
			p->SetIP((int32)a[0] - CTheScripts::MultiScriptArray[gMission] + CTheScripts::MainScriptSize);
			p->m_nWakeTime = 0;
		}
		return true;
	}
	if (IS("do")) { // one command of the script, in the running mission or (place in main) in a script of its own
		const int32 at = (int32)a[0];
		const bool main = at < (int32)CTheScripts::MainScriptSize;
		CRunningScript *p = CTheScripts::pActiveScripts;
		if (main)
			p = CTheScripts::StartNewScript(at);
		else
			while (p && !p->m_bIsMissionScript)
				p = p->GetNext();
		printf("test: picture %u command at %d%s\n", gNumPictures, at,
			p && (main || gMission >= 0) ? "" : ", but no mission runs");
		fflush(stdout);
		if (p == nil || (!main && gMission < 0))
			return true;
		const uint32 ip = p->m_nIp, wake = p->m_nWakeTime;
		const uint16 andOr = p->m_nAndOrState;
		CRunningScript *before = CTheScripts::pCurrent;
		CTheScripts::pCurrent = p;
		const int32 locals = p->m_nLocalsPointer;
		p->m_nLocalsPointer = 0; // (it may wait in a function with variables of its own)
		p->m_nAndOrState = 0;
		if (!main)
			p->SetIP(at - CTheScripts::MultiScriptArray[gMission] + CTheScripts::MainScriptSize);
		p->ProcessOneCommand();
		CTheScripts::pCurrent = before;
		p->m_nLocalsPointer = locals;
		printf("test: picture %u done, result %d, parameters %d %d %d\n", gNumPictures, p->m_bCondResult,
			ScriptParams[0], ScriptParams[1], ScriptParams[2]);
		fflush(stdout);
		if (main) {
			p->RemoveScriptFromList(&CTheScripts::pActiveScripts);
			p->AddScriptToList(&CTheScripts::pIdleScripts);
			p->m_bIsActive = false;
		} else {
			p->SetIP(ip);
			p->m_nWakeTime = wake;
			p->m_nAndOrState = andOr;
		}
		return true;
	}
	if (IS("zones")) { // the areas of the map with their level, 4: tunnels
		for (int32 i = 0; i < gpTheZones->TotalNumberOfMapZones; i++) {
			const CZone *z = gpTheZones->GetMapZone(i);
			printf("test: zone %d level %d: %.0f %.0f %.0f to %.0f %.0f %.0f\n", i, z->level, z->minx, z->miny, z->minz,
				z->maxx, z->maxy, z->maxz);
		}
		for (int32 i = 0; i < gpThePaths->m_numCarPathNodes; i++) {
			const CVector p = gpThePaths->FindNodeCoorsForScript(i);
			const eLevelName level = p.z < 0.0f ? gpTheZones->GetLevelFromPosition(&p) : LEVEL_GENERIC;
			if (p.z < -3.0f)
				printf("test: road %d level %d at %.0f %.0f %.0f\n", i, level, p.x, p.y, p.z);
		}
		return true;
	}
	if (IS("hand")) { // hand KIND N: a person (1), vehicle (2) or object (3) near the player into the local variable N
					  // of the mission, N < 0: into the global variable -N
		int32 h = -1;
		float least = 1e9f;
		const CVector at = FindPlayerCoors();
#define NEAREST(pool, own) \
	for (int32 i = pool->GetSize() - 1; i >= 0; i--) { \
		CPhysical *e = pool->GetSlot(i); \
		if (e == nil || e == (CPhysical *)(own)) \
			continue; \
		const float d = (e->GetPosition() - at).Magnitude(); \
		if (d < least) { \
			least = d; \
			h = pool->GetIndex(pool->GetSlot(i)); \
		} \
	}
		if (a[0] == 1.0f) {
			NEAREST(CPools::GetPedPool(), FindPlayerPed())
		} else if (a[0] == 2.0f) {
			NEAREST(CPools::GetVehiclePool(), nil)
		} else {
			NEAREST(CPools::GetObjectPool(), nil)
		}
		CRunningScript *p = CTheScripts::pActiveScripts;
		while (p && !p->m_bIsMissionScript)
			p = p->GetNext();
		const int32 n = (int32)a[1];
		printf("test: picture %u hands out %d, %.0f m away\n", gNumPictures, h, least);
		if (n < 0)
			*(int32 *)&CTheScripts::ScriptSpace[-n * 4] = h;
		else if (p)
			p->m_anLocalVariables[n] = h;
		return true;
	}
	if (IS("var")) {
		*(int32 *)&CTheScripts::ScriptSpace[(int32)a[0] * 4] = (int32)a[1];
		return true;
	}
	if (player == nil)
		return false;
	if (IS("cheat")) {
		const uint32 i = (uint32)a[0];
		if (i < ARRAY_SIZE(gCheats)) {
			printf("test: picture %u cheat %u\n", gNumPictures, i);
			fflush(stdout);
			gCheats[i]();
		}
		return true;
	}
	if (IS("goto")) {
		CVector p = ScriptPlace(a[0], a[1]);
		p.z += a[2];
		CStreaming::LoadScene(p);
		Place(player, p);
	} else if (IS("intogarage")) {
		const int32 i = (int32)a[0];
		if (i >= (int32)CGarages::NumGarages)
			return true;
		CGarage &g = CGarages::aGarages[i];
		const CVector p(g.GetGarageCenterX(), g.GetGarageCenterY(), g.m_vecCorner1.z + 1.0f);
		CStreaming::LoadScene(p);
		if (g.m_eGarageState == GS_FULLYCLOSED)
			g.m_eGarageState = GS_OPENING;
		printf(
			"test: picture %u into garage %d type %d state %d\n", gNumPictures, i, g.m_eGarageType, g.m_eGarageState);
		Place(player, p);
	} else if (IS("road")) { // the nearest road, also in a tunnel
		const int32 node = gpThePaths->FindNodeClosestToCoors(
			CVector(a[0], a[1], a[2]), PATH_CAR, 999999.9f, false, false, false, false);
		CVector p = gpThePaths->FindNodeCoorsForScript(node);
		p.z += 1.0f;
		printf("test: picture %u road %d at %.1f %.1f %.1f\n", gNumPictures, node, p.x, p.y, p.z);
		CStreaming::LoadScene(p);
		Place(player, p);
	} else if (IS("collect")) {
		gCollect = (int32)a[0];
		gCollectEvery = (int32)a[1];
		gCollectNext = 0;
	} else if (IS("frenzy"))
		gFrenzy = (int32)a[0];
	else if (IS("jump")) {
		CVehicle *v = player->InVehicle() ? player->m_pMyVehicle : nil;
		const CVector p = ScriptPlace(a[0], a[1]);
		if (v == nil) {
			printf("test: jump without a vehicle\n");
			return true;
		}
		CStreaming::LoadScene(p);
		v->Teleport(p + CVector(0.0f, 0.0f, 0.5f));
		const CVector f = v->GetForward();
		v->SetMoveSpeed(f.x * a[2] / 50.0f, f.y * a[2] / 50.0f, a[2] / 120.0f);
		printf("test: picture %u jump at %.1f %.1f %.1f\n", gNumPictures, p.x, p.y, p.z);
	} else if (IS("weapon")) { // as CPickups and the cheats: the model, and with it the animations, first
		const CWeaponInfo *info = CWeaponInfo::GetWeaponInfo((eWeaponType)(int32)a[0]);
		if (info->m_nModelId > 0)
			CStreaming::RequestModel(info->m_nModelId, STREAMFLAGS_DONT_REMOVE);
		if (info->m_nModel2Id > 0)
			CStreaming::RequestModel(info->m_nModel2Id, STREAMFLAGS_DONT_REMOVE);
		CStreaming::LoadAllRequestedModels(false);
		player->GiveWeapon((eWeaponType)(int32)a[0], (uint32)a[1], true);
		player->SetCurrentWeapon(player->GetWeaponSlot((eWeaponType)(int32)a[0]));
	} else if (IS("shot")) {
		CVector from = player->GetPosition() + player->GetForward() + CVector(0.0f, 0.0f, 0.6f);
		for (int32 i = 0; i < (int32)a[0]; i++)
			player->GetWeapon()->Fire(player, &from);
	} else if (IS("money"))
		CWorld::Players[CWorld::PlayerInFocus].m_nMoney = (int32)a[0];
	else if (IS("wasted"))
		CWorld::Players[CWorld::PlayerInFocus].KillPlayer();
	else if (IS("busted"))
		CWorld::Players[CWorld::PlayerInFocus].ArrestPlayer();
	else
		return false;
	return true;
}

void
TestActivityPicture()
{
	CPlayerPed *player = FindPlayerPed();
	if (player == nil)
		return;
	if (gCollectEvery && gNumPictures % gCollectEvery == 0 && !(gFrenzy && CDarkel::FrenzyOnGoing()))
		Collect(player);
	if (gFrenzy)
		Frenzy(player);
}
