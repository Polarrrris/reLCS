// For tests: brings the game to a place or a situation at a given picture, the same way in pc and pc-ref.
// LCS_TEST=FILE, one command a line, pictures in rising order:
//   N place X Y Z     the player (with the car) to this point, on the ground below Z; Z = -100: the highest ground
//   N turn ANGLE      heading in degrees
//   N weather W       eWeather of weather.h, at once and for good; -1: let go
//   N clock H M
//   N area A          what the scripts call SET_AREA_VISIBLE (interiors)
//   N interior I      building swap of the I-th interior of this island (the list is printed)
//   N inside          the player into the sector that is loaded, between its instances
//   N mission M       loads and starts mission M as the scripts do (LOAD_AND_LAUNCH_MISSION_INTERNAL). One for each run
//   of the program: the opening mission is made to fail for it, a second time that is not reliable N start M the same,
//   but nothing if a mission runs already N fail            the running mission fails, if its script is at the first
//   level just then (FailCurrentMission) N blip K          the player to what the newest blip but K shows: a place, or
//   a ped; into the car if it is one N drive S W       from then on towards the newest blip of a ped with S metres a
//   second (straight on, in steps), that ped is killed, W pictures there, then the next; 0: ends N glide X Y SPEED over
//   the ground to X Y, metres a second N vehicle MODEL   the player into a new vehicle of this model N ram SPEED the
//   car of the player 12 metres before the nearest street light that still stands, towards it with SPEED metres a
//   second N garage I        the player before the door of garage I (-1: of the nearest one, -2: only a list) and
//   looking at it, the door opens; a second time it closes N kill            peds with a blip lose all their health N
//   explode T X Y   an explosion of type T, X to the right and Y ahead of the player N health H N wanted L N auto, god,
//   after: AutoPlay.cpp; walk, route, driveto .. with the pad only: Pilot.cpp N density P C     at most P peds and C
//   cars (PS2 30 30, PSP 25 16)
#include "skel.h"
#include "camera.h"
#include "carctrl.h"
#include "clock.h"
#include "cutscenemgr.h"
#include "explosion.h"
#include "game.h"
#include "garages.h"
#include "filemgr.h"
#include "modelinfo.h"
#include "ped.h"
#include "object.h"
#include "pools.h"
#include "population.h"
#include "radar.h"
#include "script.h"
#include "timer.h"
#include "streaming.h"
#include "vehicle.h"
#include "weather.h"
#include "world.h"
#include "worldstream.h"
typedef struct _IO_FILE FILE;
extern "C" {
FILE *fopen(const char *, const char *);
char *fgets(char *, int, FILE *);
int fclose(FILE *);
int sscanf(const char *, const char *, ...);
}

extern int32 gScriptsFile;

struct sTest {
	uint32 picture;
	char name[12];
	float a[3];
};
static sTest gTests[1024];
static int32 gNumTests, gNextTest;

void
TestScriptInit()
{
	const char *name = getenv("LCS_TEST");
	FILE *f = name ? fopen(name, "r") : nil;
	if (f == nil)
		return;
	char line[200];
	while (gNumTests < 1024 && fgets(line, sizeof(line), f)) {
		sTest &t = gTests[gNumTests];
		t.a[0] = t.a[1] = t.a[2] = 0.0f;
		if (sscanf(line, "%u %11s %f %f %f", &t.picture, t.name, &t.a[0], &t.a[1], &t.a[2]) >= 2)
			gNumTests++;
	}
	fclose(f);
}

static bool
Is(const sTest &t, const char *name)
{
	return strncmp(t.name, name, sizeof(t.name)) == 0;
}

void ScriptLoaded(int32 mission); // TestActivity.cpp
static void
StartMission(int32 mission)
{
	if (CTheScripts::bAlreadyRunningAMissionScript || mission >= CTheScripts::NumberOfMissionScripts) {
		printf("test: picture %u mission %d not started, %s\n", gNumPictures, mission,
			CTheScripts::bAlreadyRunningAMissionScript ? "one is running" : "there are not so many");
		return;
	}
	ScriptLoaded(mission);
	CTimer::Suspend();
	int32 offset = CTheScripts::MultiScriptArray[mission], size = CTheScripts::MultiScriptArray[mission + 1] - offset;
	if (size <= 0)
		size = CTheScripts::LargestMissionScriptSize;
	CFileMgr::Seek(gScriptsFile, offset + 8, 0);
	CFileMgr::Read(gScriptsFile, (char *)&CTheScripts::ScriptSpace[CTheScripts::MainScriptSize], size);
	CRunningScript *script = CTheScripts::StartNewScript(CTheScripts::MainScriptSize);
	CTimer::Resume();
	script->m_bIsMissionScript = true;
	script->m_bMissionFlag = true;
	CTheScripts::bAlreadyRunningAMissionScript = true;
	memset(&CTheScripts::ScriptSpace[CTheScripts::FirstMissionVar * 4 + 8], 0, CTheScripts::NumMissionVars * 4);
	script->Process();
	printf("test: picture %u mission %d %.8s\n", gNumPictures, mission, script->m_abScriptName);
	fflush(stdout);
}

void Place(CPlayerPed *player, CVector pos); // also for AutoPlay.cpp

// `drive`: every 6 pictures a step towards the newest blip with a place, on a straight line, no traffic and no streets.
// There: that ped dies, nobody else, a wait, then the next blip
static float gDriveSpeed;
static uint32 gDriveWait;
static void
Drive(CPlayerPed *player)
{
	static uint32 stayUntil;
	if (gDriveSpeed <= 0.0f || gNumPictures % 6 != 0 || gNumPictures < stayUntil)
		return;
	for (int32 i = ARRAY_SIZE(CRadar::ms_RadarTrace) - 1; i >= 0; i--) {
		const sRadarTrace &b = CRadar::ms_RadarTrace[i];
		if (!b.m_bInUse || b.m_eBlipDisplay == BLIP_DISPLAY_NEITHER || b.m_bShortRange || b.m_eBlipType != BLIP_CHAR)
			continue;
		CPed *ped = CPools::GetPedPool()->GetAt(b.m_nEntityHandle);
		if (ped == nil)
			continue;
		CVector pos = player->GetPosition(), way = ped->GetPosition() - pos;
		way.z = 0.0f;
		float left = way.Magnitude(), step = gDriveSpeed * 6.0f / 30.0f; // 30 pictures a second
		if (gNumPictures % 60 == 0)
			printf(
				"test: picture %u drives to blip %d at %.0f %.0f, %.0f m, in car %d, health %.0f, mission %d, %d peds\n",
				gNumPictures, i, ped->GetPosition().x, ped->GetPosition().y, left, ped->bInVehicle, ped->m_fHealth,
				CTheScripts::bAlreadyRunningAMissionScript, CPools::GetPedPool()->GetNoOfUsedSpaces());
		if (left < 25.0f) { // the script takes the blip away soon after
			printf("test: picture %u at blip %d, mission %s, %d peds\n", gNumPictures, i,
				CTheScripts::bAlreadyRunningAMissionScript ? "runs" : "over",
				CPools::GetPedPool()->GetNoOfUsedSpaces());
			ped->InflictDamage(player, WEAPONTYPE_COLT45, 1000.0f, PEDPIECE_TORSO, 0);
			stayUntil = gNumPictures + gDriveWait;
		} else {
			pos += way * (step / left);
			pos.z = 100.0f;
			Place(player, pos);
		}
		return;
	}
}

static void
GoToBlip(CPlayerPed *player, int32 skip)
{
	for (int32 i = ARRAY_SIZE(CRadar::ms_RadarTrace) - 1; i >= 0; i--) {
		const sRadarTrace &b = CRadar::ms_RadarTrace[i];
		if (!b.m_bInUse || b.m_eBlipDisplay == BLIP_DISPLAY_NEITHER || b.m_bShortRange || skip-- > 0)
			continue;
		CEntity *e = nil;
		if (b.m_eBlipType == BLIP_CAR)
			e = CPools::GetVehiclePool()->GetAt(b.m_nEntityHandle);
		else if (b.m_eBlipType == BLIP_CHAR)
			e = CPools::GetPedPool()->GetAt(b.m_nEntityHandle);
		else if (b.m_eBlipType == BLIP_OBJECT)
			e = CPools::GetObjectPool()->GetAt(b.m_nEntityHandle);
		printf("test: picture %u blip %d type %d\n", gNumPictures, i, b.m_eBlipType);
		if (b.m_eBlipType == BLIP_CAR && e && !player->bInVehicle && ((CVehicle *)e)->pDriver == nil) {
			player->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, e);
			player->WarpPedIntoCar((CVehicle *)e);
		} else if (e)
			Place(player, e->GetPosition() + CVector(2.5f, 0.0f, 0.0f));
		else if (b.m_eBlipType == BLIP_COORD || b.m_eBlipType == BLIP_CONTACT_POINT)
			Place(player, CVector(b.m_vec2DPos.x, b.m_vec2DPos.y, b.m_vecPos.z + 1.0f));
		return;
	}
	printf("test: picture %u no blip\n", gNumPictures);
}

void
Place(CPlayerPed *player, CVector pos)
{
	CPhysical *e = player->bInVehicle ? (CPhysical *)player->m_pMyVehicle : (CPhysical *)player;
	CStreaming::LoadSceneCollision(pos);
	bool found = true;
	float z = pos.z <= -100.0f ? CWorld::FindGroundZForCoord(pos.x, pos.y)
							   : CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &found);
	if (found)
		pos.z = z + 1.0f;
	printf("test: picture %u place %.1f %.1f %.1f%s\n", gNumPictures, pos.x, pos.y, pos.z, found ? "" : " (no ground)");
	e->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	e->Teleport(pos);
}

// `glide X Y SPEED`: in a straight line to X Y over the ground, metres a second, without the loading of a jump: new
// sectors come as they do in a car
static CVector gGlideTo(0.0f, 0.0f, 0.0f), gGlideAt(0.0f, 0.0f, 0.0f);
static float gGlideSpeed;
static void
Glide(CPlayerPed *player)
{
	if (gGlideSpeed <= 0.0f)
		return;
	CVector way = gGlideTo - gGlideAt;
	way.z = 0.0f;
	const float left = way.Magnitude(), step = gGlideSpeed * CTimer::GetTimeStep() / 50.0f;
	CPhysical *e = player->bInVehicle ? (CPhysical *)player->m_pMyVehicle : (CPhysical *)player;
	if (left <= step) {
		gGlideSpeed = 0.0f;
		e->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		return;
	}
	way *= 1.0f / left;
	gGlideAt += way * step;
	bool found = true;
	const float z = CWorld::FindGroundZFor3DCoord(gGlideAt.x, gGlideAt.y, gGlideAt.z + 3.0f, &found);
	if (found)
		gGlideAt.z = z + 1.0f;
	e->SetPosition(gGlideAt);
	e->SetMoveSpeed(way.x * gGlideSpeed / 50.0f, way.y * gGlideSpeed / 50.0f, 0.0f);
}

void
MakeVehicle(CPlayerPed *player, int32 model, bool bike)
{
	if (model < 130 || model > 216 || model >= 197 && model <= 201 || model == 192) {
		printf("test: model %d is no vehicle to drive\n", model);
		return;
	} // train, helicopters, planes, ferry
	if (player->DyingOrDead() || player->m_attachedTo)
		return;
	if (player->InVehicle()) {
		CVehicle *old = player->m_pMyVehicle;
		if (old->pDriver == player)
			old->RemoveDriver();
		else
			old->RemovePassenger(player);
		player->bInVehicle = false;
		player->m_pMyVehicle = nil;
		player->SetPedState(PED_IDLE);
	}
	CStreaming::RequestModel(model, STREAMFLAGS_DONT_REMOVE);
	CStreaming::LoadAllRequestedModels(false);
	if (!CStreaming::HasModelLoaded(model)) {
		printf("test: model %d not loaded\n", model);
		return;
	}
	CVector pos = player->GetPosition();
	bike = CModelInfo::IsBikeModel(model);
	const bool boat = CModelInfo::IsBoatModel(model);
	CVehicle *v = bike ? (CVehicle *)new CBike(model, RANDOM_VEHICLE)
		: boat         ? (CVehicle *)new CBoat(model, RANDOM_VEHICLE)
					   : (CVehicle *)new CAutomobile(model, RANDOM_VEHICLE);
	v->px = pos.x;
	v->py = pos.y;
	v->pz = pos.z + 0.5f;
	v->SetOrientation(0.0f, 0.0f, player->m_fRotationCur);
	v->SetStatus(STATUS_ABANDONED);
	CWorld::Add(v);
	player->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, v);
	player->WarpPedIntoCar(v);
	player->RestorePreviousObjective(); // else the next one is refused
}

static void
Ram(CPlayerPed *player, float speed)
{
	if (!player->bInVehicle || player->m_pMyVehicle == nil) {
		printf("test: ram without a car\n");
		return;
	}
	CVehicle *v = player->m_pMyVehicle;
	CObject *best = nil;
	float least = 1e9f;
	for (int32 i = 0; i < CPools::GetObjectPool()->GetSize(); i++) {
		CObject *o = CPools::GetObjectPool()->GetSlot(i);
		if (o == nil || !o->bIsStreetLight || !o->GetIsStatic() || o->GetUp().z < 0.9f)
			continue;
		const float d = (o->GetPosition() - v->GetPosition()).MagnitudeSqr();
		if (d < least) {
			least = d;
			best = o;
		}
	}
	if (best == nil) {
		printf("test: ram: no street light\n");
		return;
	}
	const CVector to = best->GetPosition();
	CVector way = to - v->GetPosition();
	way.z = 0.0f;
	const float length = way.Magnitude();
	way *= 1.0f / Max(length, 0.01f);
	CVector pos = to - way * 12.0f;
	bool found = true;
	const float z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, v->GetPosition().z + 3.0f, &found);
	pos.z = (found ? z : v->GetPosition().z) + 0.8f;
	printf("test: picture %u ram model %d at %.1f %.1f %.1f, %.1f away\n", gNumPictures, best->GetModelIndex(), to.x,
		to.y, to.z, length);
	v->SetOrientation(0.0f, 0.0f, atan2f(-way.x, way.y));
	v->SetPosition(pos);
	v->SetMoveSpeed(way.x * speed / 50.0f, way.y * speed / 50.0f, 0.0f);
}

static void
MoveGarageDoor(CPlayerPed *player, int32 number)
{
	float least = 1e9f;
	for (uint32 i = 0; number == -1 && i < CGarages::NumGarages; i++) {
		CGarage &g = CGarages::aGarages[i];
		const float d = (CVector(g.m_fDoor1X, g.m_fDoor1Y, g.m_fDoor1Z) - player->GetPosition()).MagnitudeSqr();
		if (g.m_eGarageType != GARAGE_NONE && g.m_pDoor1 && d < least) {
			least = d;
			number = i;
		}
	}
	if (number < -1) // list
		for (uint32 i = 0; i < CGarages::NumGarages; i++)
			printf("test: garage %u type %d state %d door %.1f %.1f %.1f%s\n", i, CGarages::aGarages[i].m_eGarageType,
				CGarages::aGarages[i].m_eGarageState, CGarages::aGarages[i].m_fDoor1X, CGarages::aGarages[i].m_fDoor1Y,
				CGarages::aGarages[i].m_fDoor1Z, CGarages::aGarages[i].m_pDoor1 ? "" : " (no door)");
	if (number < 0 || number >= (int32)CGarages::NumGarages) {
		printf("test: no garage\n");
		return;
	}
	CGarage &g = CGarages::aGarages[number];
	CVector way = CVector(g.m_fDoor1X, g.m_fDoor1Y, 0.0f) - CVector(g.GetGarageCenterX(), g.GetGarageCenterY(), 0.0f);
	way *= 1.0f / Max(way.Magnitude(), 0.01f);
	const bool open = g.m_eGarageState == GS_FULLYCLOSED || g.m_eGarageState == GS_CLOSING;
	printf("test: picture %u garage %d type %d state %d door %.1f %.1f %.1f\n", gNumPictures, number, g.m_eGarageType,
		g.m_eGarageState, g.m_fDoor1X, g.m_fDoor1Y, g.m_fDoor1Z);
	const CVector pos(g.m_fDoor1X + way.x * 7.0f, g.m_fDoor1Y + way.y * 7.0f, g.m_fDoor1Z + 4.0f);
	if ((pos - player->GetPosition()).MagnitudeSqr() > 100.0f)
		Place(player, pos);
	player->m_fRotationCur = player->m_fRotationDest = atan2f(way.x, -way.y);
	player->SetHeading(player->m_fRotationCur);
	TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
	g.m_eGarageState = open ? GS_OPENING : GS_CLOSING;
}

bool TestActivity(const char *name,
	const float *a); // TestActivity.cpp: var, goto, collect, frenzy, jump, weapon, shot, money, wasted, busted
void TestActivityPicture(), ScriptLoaded(int32 mission);
void AutoPicture(), AutoStart(float, float), AutoGod(float), AutoEndAfter(float); // AutoPlay.cpp
void PilotTask(const char *name, float x, float y); // Pilot.cpp

static void
Run(const sTest &t)
{
	CPlayerPed *player = FindPlayerPed();
	if (Is(t, "weather")) {
		if (t.a[0] < 0.0f)
			CWeather::ReleaseWeather();
		else
			CWeather::ForceWeatherNow((int16)t.a[0]);
	} else if (Is(t, "clock"))
		CClock::SetGameClock((uint8)t.a[0], (uint8)t.a[1]);
	else if (Is(t, "area")) {
		CGame::currArea = (int32)t.a[0];
		CStreaming::RemoveBuildingsNotInArea(CGame::currArea);
	} else if (Is(t, "interior")) {
		sLevelData *l = WorldStream.m_level;
		for (int32 i = 0; l && i < l->numInteriors; i++) {
			printf("test: interior %d sector %d (%d %d) swap %d state %d%s\n", i, l->interiors[i].sector,
				l->interiors[i].x, l->interiors[i].y, l->interiors[i].swap, l->interiors[i].state,
				i == (int32)t.a[0] ? " <" : "");
			if (i == (int32)t.a[0])
				WorldStream.SwapBuilding(l->interiors[i].swap, l->interiors[i].state);
		}
	} else if (Is(t, "mission"))
		StartMission((int32)t.a[0]);
	else if (Is(t, "start")) {
		if (!CTheScripts::bAlreadyRunningAMissionScript)
			StartMission((int32)t.a[0]);
	} else if (Is(t, "fail"))
		CTheScripts::FailCurrentMission = 2; // counted down once before the scripts run
	else if (Is(t, "auto"))
		AutoStart(t.a[0], t.a[1]);
	else if (Is(t, "god"))
		AutoGod(t.a[0]);
	else if (Is(t, "after"))
		AutoEndAfter(t.a[0]);
	else if (Is(t, "walk") || Is(t, "route") || Is(t, "walkgoal") || Is(t, "routegoal") || Is(t, "drivegoal") ||
		Is(t, "driveto") || Is(t, "car") || Is(t, "cargoal") || Is(t, "steer") || Is(t, "leave") || Is(t, "attack") ||
		Is(t, "shoot") || Is(t, "hunt") || Is(t, "wait"))
		PilotTask(t.name, t.a[0], t.a[1]);
	else if (TestActivity(t.name, t.a))
		return;
	else if (player == nil)
		printf("test: no player for %s\n", t.name);
	else if (Is(t, "place"))
		Place(player, CVector(t.a[0], t.a[1], t.a[2]));
	else if (Is(t, "blip"))
		GoToBlip(player, (int32)t.a[0]);
	else if (Is(t, "drive")) {
		gDriveSpeed = t.a[0];
		gDriveWait = (uint32)t.a[1];
	} else if (Is(t, "glide")) {
		gGlideTo = CVector(t.a[0], t.a[1], 0.0f);
		gGlideAt = player->GetPosition();
		gGlideSpeed = t.a[2];
	} else if (Is(t, "vehicle"))
		MakeVehicle(player, (int32)t.a[0], t.a[1] != 0.0f);
	else if (Is(t, "ram"))
		Ram(player, t.a[0]);
	else if (Is(t, "garage"))
		MoveGarageDoor(player, (int32)t.a[0]);
	else if (Is(t, "kill")) {
		for (uint32 i = 0; i < ARRAY_SIZE(CRadar::ms_RadarTrace); i++)
			if (CRadar::ms_RadarTrace[i].m_bInUse && CRadar::ms_RadarTrace[i].m_eBlipType == BLIP_CHAR)
				if (CPed *ped = CPools::GetPedPool()->GetAt(CRadar::ms_RadarTrace[i].m_nEntityHandle))
					ped->InflictDamage(player, WEAPONTYPE_COLT45, 1000.0f, PEDPIECE_TORSO, 0);
	} else if (Is(t, "inside")) {
		if (WorldStream.m_currentSectors.empty())
			return;
		sSector *sector = WorldStream.m_currentSectors[0];
		int32 n = 0, y = WorldStream.m_currentY;
		CVector pos(0.0f, 0.0f,
			0.0f); // the matrices count from the middle of the sector, see GetSectorPosition in WorldStream.cpp
		for (sInstance *i = sector->passes[0]; i < sector->passes[WORLDSTREAM_NUM_PASSES]; i++, n++) {
			const RslV3 &p = (i->matrix ? i->matrix : (RslMatrix *)i->ownMatrix)->pos;
			pos += CVector(p.x, p.y, p.z);
		}
		if (n == 0)
			return;
		pos *= 1.0f / n;
		pos += CVector((WorldStream.m_currentX + 0.5f - (y & 1) * 0.5f) * (4000.0f / 40) - 2000.0f,
			(y + 0.5f) * 86.6f - 2000.0f, WorldStream.m_currentHeight);
		CStreaming::LoadSceneCollision(pos);
		bool found;
		float z = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 2.0f + t.a[0], &found);
		printf("test: picture %u, %d instances around %.1f %.1f %.1f, ground %.1f%s\n", gNumPictures, n, pos.x, pos.y,
			pos.z, z, found ? "" : " (none)");
		if (found)
			pos.z = z + 1.0f;
		player->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		player->Teleport(pos);
	} else if (Is(t, "turn")) {
		player->m_fRotationCur = player->m_fRotationDest = t.a[0] * 3.14159265f / 180.0f;
		player->SetHeading(player->m_fRotationCur);
	} else if (Is(t, "explode")) {
		CVector pos = player->GetPosition() + player->GetRight() * t.a[1] + player->GetForward() * t.a[2];
		CExplosion::AddExplosion(nil, nil, (eExplosionType)(int32)t.a[0], pos, 0, 1, true, false);
	} else if (Is(t, "health"))
		player->m_fHealth = t.a[0];
	else if (Is(t, "density")) {
		CPopulation::MaxNumberOfPedsInUse = (int32)t.a[0];
		CCarCtrl::MaxNumberOfCarsInUse = (int32)t.a[1];
	} else if (Is(t, "wanted"))
		player->SetWantedLevel((int32)t.a[0]);
	else
		printf("test: unknown command %s\n", t.name);
}

void
TestScriptPicture()
{
	static uint32 waited = 0;
	static bool failed = false; // only once: a second time could cut off the subroutine that cleans up, and its return
								// would take one entry too many from the stack
	for (; gNextTest < gNumTests && gTests[gNextTest].picture <= gNumPictures; gNextTest++) {
		if (Is(gTests[gNextTest], "mission") && CTheScripts::bAlreadyRunningAMissionScript &&
			waited++ < 100) { // the opening mission
			// Not while a cutscene is loaded or shown: its music is preloaded, and the sound module waits for ever if
			// that is never started
			if (!failed && !CCutsceneMgr::IsCutsceneProcessing() && !CCutsceneMgr::IsRunning() &&
				!CCutsceneMgr::HasLoaded()) {
				failed = true;
				CTheScripts::FailCurrentMission = 2;
				for (CRunningScript *r = CTheScripts::pActiveScripts; r; r = r->GetNext())
					if (r->m_bMissionFlag &&
						r->m_nStackPointer >= 1) { // out of all inner subroutines, then the script itself cleans up
						r->m_nStackPointer = 1;
						r->m_nWakeTime = 0;
					}
			}
			return;
		}
		Run(gTests[gNextTest]);
	}
	if (CPlayerPed *player = FindPlayerPed()) {
		Glide(player);
		Drive(player);
	}
	AutoPicture();
	TestActivityPicture();
}
