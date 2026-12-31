// For tests: plays the running mission without art, so that its script goes on to the end. Commands in the file of
// LCS_TEST (TestScript.cpp):
//   N auto S W        every S pictures one step towards the target on the radar: the player is placed there, enemies
//   are killed, vehicles entered; cutscenes are skipped. 0: off. W = 1: only from the first mission on N god 1 health
//   of the player and the vehicle full at every picture, the police leave him alone; 2: and all of the mission that
//   have no red marker; 3: as 1, but with the police; 0: off N after P         the program ends P pictures after the
//   end of the mission that was started by `mission`
// LCS_LOG_GAME=1: a line for each new message of the game and each new target on the radar.
// It shows that a mission starts, runs and does not crash, not that a person can play it. From the VCS project
// (TestScript.cpp, Program.cpp).
#include "skel.h"
#include "3dmarkers.h"
#include "camera.h"
#include "cutscenemgr.h"
#include "explosion.h"
#include "game.h"
#include "garages.h"
#include "hud.h"
#include "messages.h"
#include "object.h"
#include "pad.h"
#include "pathfind.h"
#include "ped.h"
#include "pickups.h"
#include "pools.h"
#include "radar.h"
#include "script.h"
#include "scriptcommands.h"
#include "vehicle.h"
#include "world.h"

void PilotTask(const char *name, float x, float y); // Pilot.cpp
void PilotPress(int32 button);
void Place(CPlayerPed *player, CVector pos); // TestScript.cpp
void MakeVehicle(CPlayerPed *player, int32 model, bool bike);

static bool gAutoWaits; // auto: until the first mission runs

static void
SitIn(CPlayerPed *player, CVehicle *v)
{
	if (player->m_attachedTo)
		return; // a gunner on a boat (mission 83): takes no other objective
	if (player->InVehicle() && player->m_pMyVehicle != v) {
		CVehicle *old = player->m_pMyVehicle;
		old->RemoveDriver();
		old->SetStatus(STATUS_ABANDONED);
	}
	player->SetObjective(OBJECTIVE_ENTER_CAR_AS_DRIVER, v); // as WARP_CHAR_INTO_CAR
	player->WarpPedIntoCar(v);
	player->RestorePreviousObjective();
	v->SetStatus(STATUS_PLAYER);
	v->m_nDoorLock = CARLOCK_UNLOCKED;
}

// New texts on the screen and new targets of the script on the radar (not the ones for short range), for LCS_LOG_GAME=1
bool
BlipPosition(const sRadarTrace &b, CVector &pos) // also for TestScript.cpp
{
	CEntity *e = nil;
	if (!b.m_bInUse || b.m_bShortRange)
		return false;
	if (b.m_eBlipType == BLIP_CAR)
		e = CPools::GetVehiclePool()->GetAt(b.m_nEntityHandle);
	else if (b.m_eBlipType == BLIP_CHAR)
		e = CPools::GetPedPool()->GetAt(b.m_nEntityHandle);
	else if (b.m_eBlipType == BLIP_OBJECT)
		e = CPools::GetObjectPool()->GetAt(b.m_nEntityHandle);
	else if (b.m_eBlipType == BLIP_COORD || b.m_eBlipType == BLIP_CONTACT_POINT) {
		pos = CVector(b.m_vec2DPos.x, b.m_vec2DPos.y, b.m_vecPos.z);
		return true;
	}
	if (e == nil)
		return false;
	pos = e->GetPosition();
	return true;
}

// Plays the running mission without art, so that its script goes on: every gAuto pictures one step towards the first
// target on the radar. Red persons and vehicles are killed or blown up, others visited, vehicles entered.
static int32 gGod;
static uint32 gAuto, gKillAt;
static int32 gKill;
static void
KillTarget(CPlayerPed *player)
{
	CPed *p = CPools::GetPedPool()->GetAt(gKill);
	gKillAt = 0;
	if (p && !p->DyingOrDead()) {
		p->m_fHealth = 1.0f;
		p->m_fArmour = 0.0f;
		p->InflictDamage(player, WEAPONTYPE_M4, 200.0f, PEDPIECE_TORSO, 0);
	}
}

bool
TestSkips()
{
	return gAuto && CCutsceneMgr::IsRunning();
} // Pilot.cpp presses the cross then
static bool
Friend(CEntity *e) // has a marker on the radar that is not red, or goes with the player
{
	if (e == nil || !e->IsPed())
		return false;
	CPed *p = (CPed *)e;
	if (p == FindPlayerPed() || p->m_leader == FindPlayerPed())
		return true;
	for (int32 i = 0; i < 75; i++) {
		const sRadarTrace &b = CRadar::ms_RadarTrace[i];
		if (b.m_bInUse && b.m_eBlipType == BLIP_CHAR && b.m_nColor != 0 &&
			CPools::GetPedPool()->GetAt(b.m_nEntityHandle) == p)
			return true;
	}
	return false;
}

static void
Defend(CPlayerPed *player) // persons of the mission within 40 m that have the order to kill die too, two at each step
							// (they have no target on the radar: "protect ..")
{
	int32 n = 0;
	for (int32 i = CPools::GetPedPool()->GetSize() - 1; i >= 0 && n < 2; i--) {
		CPed *p = CPools::GetPedPool()->GetSlot(i);
		if (p == nil || p == player || p->CharCreatedBy != MISSION_CHAR || p->DyingOrDead() || p->m_leader == player)
			continue;
		if (p->m_objective != OBJECTIVE_KILL_CHAR_ON_FOOT && p->m_objective != OBJECTIVE_KILL_CHAR_ANY_MEANS)
			continue;
		if (Friend(p) || (p->m_pedInObjective != player && !Friend(p->m_pedInObjective)))
			continue; // Lance and Phil have the same order against their enemies
		if ((p->GetPosition() - player->GetPosition()).Magnitude() > 40.0f)
			continue;
		n++;
		printf("test: picture %u kills an attacker, model %d\n", gNumPictures, p->GetModelIndex());
		p->m_fHealth = 1.0f;
		p->m_fArmour = 0.0f;
		p->InflictDamage(player, WEAPONTYPE_M4, 200.0f, PEDPIECE_TORSO, 0);
	}
	for (int32 i = CPools::GetVehiclePool()->GetSize() - 1; i >= 0 && n < 2;
		i--) { // and vehicles of the mission that ram or block another one ("protect Phil"): the driver is shot
		CVehicle *v = CPools::GetVehiclePool()->GetSlot(i);
		if (v == nil || v->VehicleCreatedBy != MISSION_VEHICLE || v->pDriver == nil || v->pDriver == player ||
			v->pDriver->DyingOrDead())
			continue;
		int32 m = v->AutoPilot.m_nCarMission;
		if (Friend(v->pDriver))
			continue;
		if (m < MISSION_RAMCAR_FARAWAY || m > MISSION_BLOCKCAR_HANDBRAKESTOP)
			continue;
		if ((v->GetPosition() - player->GetPosition()).Magnitude() > 40.0f)
			continue;
		CPed *p = v->pDriver;
		n++;
		printf(
			"test: picture %u kills the driver of an attacking vehicle, model %d\n", gNumPictures, v->GetModelIndex());
		p->m_fHealth = 1.0f;
		p->m_fArmour = 0.0f;
		p->InflictDamage(player, WEAPONTYPE_M4, 200.0f, PEDPIECE_TORSO, 0);
	}
}

static bool
IntoGarage(CPlayerPed *player) // no target, a garage of the mission nearby that is open ("drive into the garage"): in,
							   // get out, go before the door
{
	static int32 step;
	for (int32 k = 0; k < NUM_GARAGES; k++) {
		CGarage &g = CGarages::aGarages[k];
		if (g.m_eGarageType != GARAGE_MISSION && g.m_eGarageType != GARAGE_MISSION_KEEPCAR &&
			g.m_eGarageType != GARAGE_MISSION_KEEPCAR_REMAINCLOSED)
			continue;
		CVector centre(g.GetGarageCenterX(), g.GetGarageCenterY(), g.m_vecCorner1.z + 1.0f);
		if ((centre - player->GetPosition()).Magnitude() > 30.0f || g.m_eGarageState == GS_FULLYCLOSED)
			continue;
		printf("test: picture %u mission garage %d type %d state %d, step %d\n", gNumPictures, k, g.m_eGarageType,
			g.m_eGarageState, step);
		if (player->InVehicle()) {
			if (++step % 3 == 1)
				Place(player, centre);
			else if (step % 3 == 0)
				PilotTask("leave", 0.0f, 0.0f);
		} else
			Place(player,
				CVector(g.m_fDoor1X + (g.m_fDoor1X - centre.x) * 1.5f, g.m_fDoor1Y + (g.m_fDoor1Y - centre.y) * 1.5f,
					centre.z));
		return true;
	}
	return false;
}

static bool
GoesAlong(CPed *p, CPlayerPed *player)
{
	if (p == nil || p == player || p->CharCreatedBy != MISSION_CHAR || p->DyingOrDead() ||
		(p->GetPosition() - player->GetPosition()).Magnitude() > 40.0f)
		return false;
	if (p->m_leader == player)
		return true;
	switch (p->m_objective) {
	case OBJECTIVE_GOTO_CHAR_ON_FOOT:
	case OBJECTIVE_GOTO_CHAR_ON_FOOT_WALKING:
	case OBJECTIVE_FOLLOW_CHAR_IN_FORMATION:
	case OBJECTIVE_SET_LEADER: return p->m_pedInObjective == player;
	default: return false;
	}
}

static void
GoTo(CPlayerPed *player, CVector pos) // with those who follow the player
{
	CPed *with[8];
	int32 n = 0;
	for (int32 i = CPools::GetPedPool()->GetSize() - 1; i >= 0 && n < 8; i--) {
		CPed *p = CPools::GetPedPool()->GetSlot(i);
		if (GoesAlong(p, player) && !p->InVehicle())
			with[n++] = p;
	}
	Place(player, pos);
	CVehicle *v = player->InVehicle() ? player->m_pMyVehicle : nil;
	for (int32 i = 0; i < n; i++) {
		if (v && v->m_nNumPassengers < v->m_nNumMaxPassengers) {
			with[i]->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, v);
			with[i]->WarpPedIntoCar(v);
		} else
			with[i]->Teleport(player->GetPosition() + CVector(i & 1 ? 1.5f : -1.5f, -1.5f * (i / 2 + 1), 0.0f));
		printf("test: picture %u model %d comes along\n", gNumPictures, with[i]->GetModelIndex());
	}
}

static void
Followers(CPlayerPed *player) // who goes with the player sits down in his car
{
	CVehicle *v = player->m_pMyVehicle;
	for (int32 i = 0; v && i < CPools::GetPedPool()->GetSize() && v->m_nNumPassengers < v->m_nNumMaxPassengers; i++) {
		CPed *p = CPools::GetPedPool()->GetSlot(i);
		if (!GoesAlong(p, player) || p->InVehicle())
			continue;
		p->SetObjective(OBJECTIVE_ENTER_CAR_AS_PASSENGER, v);
		p->WarpPedIntoCar(v);
		printf("test: picture %u model %d sits down in the car of the player\n", gNumPictures, p->GetModelIndex());
	}
}

enum { CAR = 152 }; // an ordinary car, as in the other tests
void
Wander(CPlayerPed *player, float far = 1.0f) // to another road near, one after the other in eight directions: taxi
											 // fares, criminals and members of a gang do not come to him
{
	static const float way[8][2] = { { 90, 0 }, { 60, 60 }, { 0, 90 }, { -60, 60 }, { -90, 0 }, { -60, -60 },
		{ 0, -90 }, { 60, -60 } };
	static uint32 k;
	const CVector at = player->GetPosition() + CVector(way[k & 7][0] * far, way[k & 7][1] * far, 0.0f);
	k++;
	const int32 node = gpThePaths->FindNodeClosestToCoors(at, PATH_CAR, 999999.9f);
	if (node >= 0)
		Place(player, gpThePaths->m_pathNodes[node].GetPosition() + CVector(0.0f, 0.0f, 1.0f));
}

static bool
Says(const char *words) // one of the last three texts of the mission has them
{
	const int32 n = strlen(words);
	for (int32 m = 0; m < 3; m++) {
		const uint16 *t = (const uint16 *)CMessages::BriefMessages[m].m_pText;
		for (int32 i = 0; t && i < 200 && t[i]; i++) {
			int32 k = 0;
			while (k < n && t[i + k] == (uint16)(uint8)words[k])
				k++;
			if (k == n)
				return true;
		}
	}
	return false;
}
static uint32 gHold;
static bool gFollow;
// The places at which the running mission asks for the player (LOCATE_PLAYER.., IS_PLAYER_IN_AREA..): where to go when
// no target on the radar helps
static struct {
	float x, y, z, dx, dy;
	int32 how;
	uint32 asked, visited;
} gAsks[64]; // how: 1 on foot, 2 in a vehicle
void
ScriptAsks(bool mission, int32 command, float x, float y, float z, float dx, float dy) // Script5.cpp
{
	if (!gAuto || !mission || dx > 20.0f || dy > 20.0f)
		return;
	int32 k, old = 0;
	for (k = 0; k < 64; k++) {
		if (gAsks[k].asked && Abs(gAsks[k].x - x) < 0.5f && Abs(gAsks[k].y - y) < 0.5f)
			break;
		if (gAsks[k].asked < gAsks[old].asked)
			old = k;
	}
	if (k == 64) {
		k = old;
		gAsks[k].visited = 0;
	}
	gAsks[k].x = x;
	gAsks[k].y = y;
	gAsks[k].z = z;
	gAsks[k].dx = dx;
	gAsks[k].dy = dy;
	gAsks[k].asked = gNumPictures + 1;
	gAsks[k].how = 0;
	switch (command) {
	case COMMAND_LOCATE_PLAYER_ON_FOOT_2D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_3D: gAsks[k].how = 1; break;
	case COMMAND_LOCATE_PLAYER_IN_CAR_2D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_3D:
	case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_3D: gAsks[k].how = 2; break;
	}
}
static bool
ToAsked(CPlayerPed *player)
{
	int32 best = -1;
	const CVector at = player->GetPosition();
	for (int32 k = 0; k < 64; k++) {
		if (gAsks[k].asked + 30 < gNumPictures || gAsks[k].asked == 0 ||
			(gAsks[k].visited && gNumPictures < gAsks[k].visited + 600))
			continue;
		if (Abs(at.x - gAsks[k].x) < gAsks[k].dx && Abs(at.y - gAsks[k].y) < gAsks[k].dy &&
			gAsks[k].how != (player->InVehicle() ? 1 : 2))
			continue; // he is there already
		if (best < 0 || gAsks[k].visited < gAsks[best].visited)
			best = k;
	}
	if (best < 0)
		return false;
	gAsks[best].visited = gNumPictures;
	CVector pos(gAsks[best].x, gAsks[best].y, gAsks[best].z);
	if (pos.z <= -100.0f)
		pos.z = CWorld::FindGroundZForCoord(pos.x, pos.y);
	printf("test: picture %u the script asks for him at %.1f %.1f %.1f, how %d\n", gNumPictures, pos.x, pos.y, pos.z,
		gAsks[best].how);
	if (gAsks[best].how == 2 && !player->InVehicle())
		MakeVehicle(player, CAR, false);
	GoTo(player, pos + CVector(0.0f, 0.0f, 1.0f));
	if (gAsks[best].how == 1 && player->InVehicle())
		PilotTask("leave", 0.0f, 0.0f);
	gHold = gNumPictures + 100;
	return true;
}

static void
Auto(CPlayerPed *player)
{
	gFollow = false;
	static int32 times;
	static CVector last;
	static int32 next;
	static int32 held; // a shop or a menu of a script (guns, clothes) holds him: buys, then goes out
	if (CCutsceneMgr::IsRunning() || player->DyingOrDead())
		return;
	if (CPad::GetPad(0)->ArePlayerControlsDisabled()) {
		if (gAutoWaits)
			return;
		if (++held % 3 == 1)
			PilotPress(0x40);
		else if (held % 3 == 2)
			PilotPress(0x10);
		return;
	} // cross, triangle
	held = 0;
	if (gAutoWaits && !CTheScripts::bAlreadyRunningAMissionScript)
		return;
	gAutoWaits = false;
	if (gNumPictures < gHold)
		return;
	const sRadarTrace *b = CRadar::ms_RadarTrace;
	CVector pos;
	int32 i, n;
	Defend(player);
	for (n = 0; n < 75;
		n++) { // the first target; not 0 0 0 (a target without a place yet), not the own vehicle and who sits in it
		i = (next + n) % 75;
		if (!BlipPosition(b[i], pos) || pos.Magnitude() <= 1.0f || b[i].m_eBlipDisplay == 0)
			continue;
		if (b[i].m_eBlipType == BLIP_CONTACT_POINT && CTheScripts::bAlreadyRunningAMissionScript)
			continue; // where other missions begin	// 0: the script has switched it off (Lance is with him)
		if (player->InVehicle() && b[i].m_eBlipType == BLIP_CAR && b[i].m_nColor != 0 &&
			CPools::GetVehiclePool()->GetAt(b[i].m_nEntityHandle) == player->m_pMyVehicle)
			continue;
		if (b[i].m_eBlipType == BLIP_CHAR) {
			CPed *p = CPools::GetPedPool()->GetAt(b[i].m_nEntityHandle);
			if (p && p->DyingOrDead())
				continue;
		} // some scripts take the marker away only in a later part
		if (player->InVehicle() && b[i].m_eBlipType == BLIP_CHAR) {
			CPed *p = CPools::GetPedPool()->GetAt(b[i].m_nEntityHandle);
			if (p && p->InVehicle() && p->m_pMyVehicle == player->m_pMyVehicle)
				continue;
		}
		break;
	}
	{ // "you need a bike", "get a police car", "a four seater car": what the text asks for
		static const struct {
			const char *words;
			int32 model;
		} wants[] = { { "need a bike", 210 }, { "Get a bike", 210 }, { "police car", 157 }, { "cop car", 157 },
			{ "four seater", 152 }, { "Get a ride", 152 }, { "some transport", 152 } };
		static const uint16 *done;
		static char line[200];
		const uint16 *text = (const uint16 *)CMessages::BriefMessages[0].m_pText;
		int32 k = 0;
		if (text && text != done && CGame::currArea == 0 && CTheScripts::bAlreadyRunningAMissionScript) {
			for (; k < 199 && text[k]; k++)
				line[k] = (char)text[k];
			line[k] = 0;
			for (k = 0; k < 7; k++)
				if (strstr(line, wants[k].words)) {
					done = text;
					if (player->InVehicle() && (player->m_pMyVehicle->GetModelIndex() == wants[k].model || k >= 5))
						break;
					printf("test: picture %u the text asks for a vehicle, model %d\n", gNumPictures, wants[k].model);
					Wander(player);
					MakeVehicle(player, wants[k].model, false);
					Followers(player);
					return;
				}
		}
	}
	static int32 without; // no target: some missions wait until he has got himself a car
	if (n == 75) {
		const bool escape = Says("Escape") || Says("get out of");
		if (escape && without % 4 == 2 && CTheScripts::bAlreadyRunningAMissionScript && CGame::currArea == 0) {
			without++;
			Wander(player, 5.0f);
			return;
		} // "Escape from the docks"
		if (CGame::currArea == 0 && CTheScripts::bAlreadyRunningAMissionScript && IntoGarage(player))
			return;
		if (ToAsked(player))
			return;
		if (without % 4 == 3 && player->InVehicle() && CTheScripts::bAlreadyRunningAMissionScript &&
			CGame::currArea == 0) {
			without++;
			Wander(player);
			return;
		}
		if (without % 3 == 2) { // a marker of the script in the world without a target on the radar
			static int32 k;
			for (int32 n = 0; n < NUM3DMARKERS; n++) {
				k = (k + 1) % NUM3DMARKERS;
				C3dMarker &m = C3dMarkers::m_aMarkerArray[k];
				if (!m.m_bIsUsed || (m.m_Matrix.GetPosition() - player->GetPosition()).Magnitude() > 60.0f)
					continue;
				printf("test: picture %u no target, marker in the world %d type %d\n", gNumPictures, k, m.m_nType);
				without++;
				GoTo(player, m.m_Matrix.GetPosition() + CVector(0.0f, 0.0f, 1.0f));
				return;
			}
		}
		if (without % 3 == 1 && !player->InVehicle()) { // "walk into the clothes icon": the nearest thing to pick up
			CPickup *best = nil;
			float least = 40.0f;
			static uint32 visited[NUMPICKUPS];
			for (int32 i = 0; i < NUMPICKUPS; i++) {
				CPickup &p = CPickups::aPickUps[i];
				const float d = (p.m_vecPos - player->GetPosition()).Magnitude();
				if (p.m_eType != PICKUP_NONE && !p.m_bRemoved && !p.IsMine() &&
					(visited[i] == 0 || gNumPictures > visited[i] + 1500) && d < least) {
					least = d;
					best = &p;
				}
			}
			if (best) {
				visited[best - CPickups::aPickUps] = gNumPictures;
				printf("test: picture %u to the pickup of model %d type %d\n", gNumPictures, best->m_eModelIndex,
					best->m_eType);
				Place(player, best->m_vecPos);
				without++;
				return;
			}
		}
		if (++without == 5 && !player->InVehicle() && CGame::currArea == 0 &&
			CTheScripts::bAlreadyRunningAMissionScript)
			MakeVehicle(player, CAR, false);
		return;
	}
	without = 0;
	static int32 lastTarget;
	static uint8 lastType; // persons and vehicles move: the same target as long as its number is the same
	const bool moves = b[i].m_eBlipType == BLIP_CAR || b[i].m_eBlipType == BLIP_CHAR;
	if ((pos - last).Magnitude() < 1.0f ||
		(moves && lastTarget == b[i].m_nEntityHandle && lastType == b[i].m_eBlipType))
		times++;
	else
		times = 0;
	last = pos;
	lastTarget = b[i].m_nEntityHandle;
	lastType = b[i].m_eBlipType;
	if (times >= 6 && !(b[i].m_eBlipType == BLIP_CAR && b[i].m_nColor == 0)) {
		times = 0;
		next = i + 1;
	} // another target, if there is one
	bool red = b[i].m_nColor == 0;
	if (times == 3 && !red && ToAsked(player))
		return;
	if (times == 3 && !red)
		for (int32 k = 0; k < NUM3DMARKERS; k++) { // a cylinder in the world that is not the place of the target on the
												   // radar ("in front of King Knut's", mission 62)
			C3dMarker &m = C3dMarkers::m_aMarkerArray[k];
			if (!m.m_bIsUsed || m.m_nType < MARKERTYPE_4 || m.m_nType > MARKERTYPE_CYLINDER ||
				(m.m_Matrix.GetPosition() - pos).Magnitude() < 1.5f ||
				(m.m_Matrix.GetPosition() - player->GetPosition()).Magnitude() > 80.0f)
				continue;
			printf("test: picture %u marker in the world %d type %d\n", gNumPictures, k, m.m_nType);
			GoTo(player, m.m_Matrix.GetPosition() + CVector(0.0f, 0.0f, 1.0f));
			return;
		}
	CVehicle *mine = player->InVehicle() ? player->m_pMyVehicle : nil;
	printf("test: picture %u auto target %d type %d colour %u at %.1f %.1f %.1f, time %d\n", gNumPictures, i,
		b[i].m_eBlipType, b[i].m_nColor, pos.x, pos.y, pos.z, times);
	const uint16 *brief = (const uint16 *)CMessages::BriefMessages[0].m_pText;
	if (red && b[i].m_eBlipType == BLIP_CAR &&
		(Says("ollow the ~r~") || Says("ollow ~r~") ||
			Says("Tail ~r~"))) { // "Follow ~r~Gonzalez's goon": 35 m behind him, not seen and not lost
		if (!mine) {
			MakeVehicle(player, CAR, false);
			Followers(player);
			mine = player->InVehicle() ? player->m_pMyVehicle : nil;
			if (!mine)
				return;
		}
		CVehicle *v = CPools::GetVehiclePool()->GetAt(b[i].m_nEntityHandle);
		gFollow = true;
		times = 0;
		if ((mine->GetPosition() - pos).Magnitude() < 45.0f && (mine->GetPosition() - pos).Magnitude() > 20.0f)
			return;
		GoTo(player, pos - v->GetForward() * 35.0f);
		mine->SetHeading(atan2f(-v->GetForward().x, v->GetForward().y));
		mine->SetMoveSpeed(v->GetMoveSpeed());
		return;
	}
	if (b[i].m_eBlipType == BLIP_CAR) {
		CVehicle *v = CPools::GetVehiclePool()->GetAt(b[i].m_nEntityHandle);
		if (v == mine) {
			if (red && times >= 3)
				PilotTask("leave", 0.0f, 0.0f);
			return;
		} // "Destroy the gang car" (mission 53) while sitting in it
		if (red && !mine && times >= 4 && v->pDriver == nil && (player->GetPosition() - pos).Magnitude() < 8.0f) {
			GoTo(player, pos + CVector(18.0f, 0.0f, 1.0f));
			v->m_fHealth = 0.0f;
			v->BlowUpCar(player);
			return;
		}
		static int32 near;
		if (times == 0)
			near = 0;
		if (red)
			near++;
		if (red && near == 7 && v->m_fHealth > 400.0f) {
			v->m_fHealth = 400.0f;
			printf("test: picture %u damages model %d\n", gNumPictures, v->GetModelIndex());
		} // "stop Marty", "ram Forbes": as if rammed
		if (red && near == 11 && v->m_fHealth > 270.0f) {
			v->m_fHealth = 270.0f;
			printf("test: picture %u damages model %d more\n", gNumPictures, v->GetModelIndex());
		}
		if (red && near >= 16) {
			near = 12;
			GoTo(player, pos + CVector(18.0f, 0.0f, 1.0f));
			v->m_fHealth = 0.0f;
			v->BlowUpCar(player);
			return;
		} // before that only near it: some are to be stopped or taken, not destroyed
		if (gGod != 2 && !mine && !red && v->pDriver && times >= 2 && !v->pDriver->bBulletProof &&
			!Friend(v->pDriver)) {
			CPed *p = v->pDriver;
			p->m_fHealth = 1.0f;
			p->m_fArmour = 0.0f;
			p->InflictDamage(player, WEAPONTYPE_M4, 200.0f, PEDPIECE_TORSO, 0);
			printf("test: picture %u shoots the driver, model %d\n", gNumPictures, p->GetModelIndex());
			return;
		} // "recover the second car"
		if (!mine && v->pDriver == nil && times >= 1) {
			SitIn(player, v);
			return;
		}
	} else if (b[i].m_eBlipType == BLIP_CHAR) {
		CPed *p = CPools::GetPedPool()->GetAt(b[i].m_nEntityHandle);
		if (red && (Says("Don't kill any") || Says("Scare the") || Says("Beat up the"))) { // only hits him, or aims
			GoTo(player, pos + CVector(1.2f, 0.0f, 0.5f));
			if (p->m_fHealth > 30.0f && times < 4)
				p->InflictDamage(player, WEAPONTYPE_UNARMED, Min(20.0f, p->m_fHealth - 25.0f), PEDPIECE_TORSO, 0);
			PilotTask("attack", 0.0f, 0.0f);
			return;
		}
		if (red && (Says("ollow ") || Says("Tail "))) {
			gFollow = true;
			times = 0;
			GoTo(player, pos - p->GetForward() * 28.0f + CVector(0.0f, 0.0f, 1.0f));
			return;
		}
		if (red && !p->DyingOrDead()) {
			gKill = b[i].m_nEntityHandle;
			gKillAt = gNumPictures + 25;
			return;
		} // not at once: BEACHPL (254140) never ends its loop if a person that it has just made is dead already
	} else if (b[i].m_eBlipType == BLIP_OBJECT && times == 3 && !mine &&
		CPools::GetObjectPool()->GetAt(b[i].m_nEntityHandle)) {
		CPools::GetObjectPool()->GetAt(b[i].m_nEntityHandle)->ObjectDamage(2000.0f, nil);
		return;
	} else if (b[i].m_eBlipType == BLIP_OBJECT && times == 5 && !mine) {
		GoTo(player, pos + CVector(18.0f, 0.0f, 1.0f));
		CExplosion::AddExplosion(nil, player, EXPLOSION_GRENADE, pos, 0, 1, true, false);
		return;
	}
	if (mine && !moves)
		for (int32 k = 0; k < NUM_GARAGES; k++) { // the marker of a Pay 'n' Spray lies in the wall behind it (-876.2
												  // -105.5): into the middle of the garage
			CGarage &g = CGarages::aGarages[k];
			if (g.m_eGarageType == GARAGE_RESPRAY &&
				(CVector(g.GetGarageCenterX(), g.GetGarageCenterY(), pos.z) - pos).Magnitude() <
					15.0f) { // first before the door (a mission has its own marker there), then inside
				float x = g.GetGarageCenterX(), y = g.GetGarageCenterY();
				if (times % 2 == 0) {
					x = g.m_fDoor1X + (g.m_fDoor1X - x) * 0.4f;
					y = g.m_fDoor1Y + (g.m_fDoor1Y - y) * 0.4f;
				}
				GoTo(player, CVector(x, y, g.m_vecCorner1.z + 1.0f));
				return;
			}
		}
	if (mine &&
		(mine->IsHeli() ||
			mine->IsPlane())) { // in the air: over the target (rope and hook of the air ambulance), at every third time
								// on the ground; rings high above the ground at their own height
		GoTo(player, pos);
		CVector on = mine->GetPosition();
		if (pos.z > on.z + 4.0f)
			mine->Teleport(pos);
		else if (mine->IsHeli() && times % 3 != 2)
			mine->Teleport(on + CVector(0.0f, 0.0f, times % 3 == 0 ? 9.0f : 5.0f));
		if (mine->IsPlane())
			mine->SetMoveSpeed(mine->GetForward() * 0.6f);
		return;
	}
	if (mine && !red && b[i].m_eBlipType == BLIP_CAR &&
		CPools::GetVehiclePool()->GetAt(b[i].m_nEntityHandle)->GetMoveSpeed().Magnitude() >
			0.1f) { // "stay close to Phil": behind him, three times as often
		CVehicle *v = CPools::GetVehiclePool()->GetAt(b[i].m_nEntityHandle);
		gFollow = true;
		times = 0;
		GoTo(player, pos - v->GetForward() * 9.0f);
		mine->SetHeading(atan2f(-v->GetForward().x, v->GetForward().y));
		mine->SetMoveSpeed(v->GetMoveSpeed());
		return;
	}
	CVehicle *other = b[i].m_eBlipType == BLIP_CAR ? CPools::GetVehiclePool()->GetAt(b[i].m_nEntityHandle) : nil;
	if (moves && !red && mine && times == 5) { // "get away from Lance", "lose him": to a road 170 m away
		int32 node = gpThePaths->FindNodeClosestToCoors(pos + CVector(0.0f, -170.0f, 0.0f), 0, 999999.9f);
		if (node >= 0) {
			GoTo(player, gpThePaths->m_pathNodes[node].GetPosition() + CVector(0.0f, 0.0f, 1.0f));
			return;
		}
	}
	if (times % 3 == 2 && mine && !(red && moves) && !(other && other->pDriver)) {
		PilotTask("leave", 0.0f, 0.0f);
		return;
	}
	if (times == 4 && !mine && !moves && b[i].m_eBlipType != BLIP_OBJECT && CGame::currArea == 0) {
		MakeVehicle(player, CAR, false);
		Followers(player);
		GoTo(player, pos + CVector(0.0f, 0.0f, 1.0f));
		gHold = gNumPictures + 260;
		return;
	} // some want him to come by car, with those who are with him ("stakeout")
	if (times % 3 == 1 && !mine && b[i].m_eBlipType != BLIP_CAR) {
		PilotTask("walkgoal", 0.0f, 0.0f);
		return;
	}
	GoTo(player,
		pos +
			(b[i].m_eBlipType == BLIP_CAR || b[i].m_eBlipType == BLIP_CHAR ? CVector(2.5f, 0.0f, 1.0f)
																		   : CVector(0.0f, 0.0f, 1.0f)));
}

static bool
Red(CEntity *e) // has a red marker on the radar
{
	for (int32 i = 0; i < 75; i++) {
		const sRadarTrace &b = CRadar::ms_RadarTrace[i];
		if (!b.m_bInUse || b.m_nColor != 0)
			continue;
		if (b.m_eBlipType == BLIP_CHAR && (CEntity *)CPools::GetPedPool()->GetAt(b.m_nEntityHandle) == e)
			return true;
		if (b.m_eBlipType == BLIP_CAR && (CEntity *)CPools::GetVehiclePool()->GetAt(b.m_nEntityHandle) == e)
			return true;
	}
	return false;
}

static void
Protect()
{
	if (CPlayerPed *player = FindPlayerPed())
		if (player->InVehicle() && player->m_pMyVehicle) {
			CVehicle *v = player->m_pMyVehicle;
			v->bBulletProof = v->bFireProof = v->bExplosionProof = v->bCollisionProof = v->bMeleeProof = true;
		}
	if (CPlayerPed *player = FindPlayerPed())
		player->bBulletProof = player->bFireProof = player->bExplosionProof = player->bCollisionProof =
			player->bMeleeProof = true;
	for (int32 i = CPools::GetPedPool()->GetSize() - 1; i >= 0; i--) {
		CPed *p = CPools::GetPedPool()->GetSlot(i);
		if (p && p->CharCreatedBy == MISSION_CHAR && !p->DyingOrDead() && p->m_fHealth < 100.0f && !Red(p))
			p->m_fHealth = 100.0f;
	}
	for (int32 i = CPools::GetVehiclePool()->GetSize() - 1; i >= 0; i--) {
		CVehicle *v = CPools::GetVehiclePool()->GetSlot(i);
		if (v && v->VehicleCreatedBy == MISSION_VEHICLE && v->GetStatus() != STATUS_WRECKED && v->m_fHealth < 1000.0f &&
			!Red(v))
			v->m_fHealth = 1000.0f;
	}
}

static void
LogText(const char *kind, const uint16 *text)
{
	printf("%s %u: ", kind, gNumPictures);
	for (int32 i = 0; i < 300 && text[i]; i++)
		printf("%c", text[i] < 128 ? text[i] : '?');
	printf("\n");
}

static void
LogGame()
{
	static uint16 *brief, *big;
	static uint16 help[40];
	static uint32 blips[75];
	static CVector last;
	if (CMessages::BriefMessages[0].m_pText != brief && (brief = CMessages::BriefMessages[0].m_pText))
		LogText("TEXT", brief);
	for (int32 i = 0; i < 2; i++)
		if (uint16 *t = CMessages::BIGMessages[i].m_Stack[0].m_pText)
			if (t != big)
				LogText("BIG", big = t);
	static uint16 *others[NUMBIGMESSAGES]; // the other styles: reason of a failure and so on
	for (int32 i = 2; i < NUMBIGMESSAGES; i++)
		if (uint16 *t = CMessages::BIGMessages[i].m_Stack[0].m_pText; t != others[i]) {
			others[i] = t;
			if (t) {
				printf("MSG style %d ", i);
				LogText("text", t);
			}
		}
	if (memcmp(help, CHud::m_HelpMessage, sizeof(help)) != 0) {
		memcpy(help, CHud::m_HelpMessage, sizeof(help));
		if (help[0])
			LogText("HELP", CHud::m_HelpMessage);
	}
	for (int32 i = 0; i < 75; i++) {
		const sRadarTrace &b = CRadar::ms_RadarTrace[i];
		uint32 now = b.m_bInUse && !b.m_bShortRange ? b.m_BlipIndex | b.m_eBlipType << 16 | 1 << 24 : 0;
		if (now == blips[i])
			continue;
		blips[i] = now;
		CVector pos;
		if (now && BlipPosition(b, pos)) {
			if ((pos - last).Magnitude() < 0.1f)
				continue;
			last = pos;
			printf("TARGET %u: %d type %d at %.1f %.1f %.1f\n", gNumPictures, i, b.m_eBlipType, pos.x, pos.y, pos.z);
		} else
			printf("TARGET %u: %d gone\n", gNumPictures, i);
	}
}

static uint32 gEndAfter, gMissionOver;
void
AutoStart(float step, float wait)
{
	gKillAt = 0;
	gAuto = (uint32)step;
	gAutoWaits = wait != 0.0f;
}
void
AutoGod(float how)
{
	gGod = (int32)how;
}
void
AutoEndAfter(float pictures)
{
	gEndAfter = (uint32)pictures;
}

void
AutoPicture() // TestScript.cpp, when the game reads the pad
{
	static uint32 last;
	static bool runs;
	CPlayerPed *player = FindPlayerPed();
	const bool now = CTheScripts::bAlreadyRunningAMissionScript;
	if (now != runs && (gAuto || gEndAfter))
		printf("test: picture %u mission %s\n", gNumPictures, now ? "runs" : "is over");
	if (!now && runs && gMissionOver == 0)
		gMissionOver = gNumPictures;
	runs = now;
	if (gEndAfter && gMissionOver && gNumPictures == gMissionOver + gEndAfter) {
		printf("END after %u pictures, the mission is over\n", gNumPictures);
		PlatformExit(0);
	}
	if (player == nil)
		return;
	if (gAuto && gNumPictures >= last + (gFollow ? gAuto / 3 : gAuto)) {
		last = gNumPictures;
		Auto(player);
	}
	if (gKillAt && gNumPictures >= gKillAt)
		KillTarget(player);
	if (gGod == 2)
		Protect();
	if (gGod) {
		static bool dead;
		const bool died = player->DyingOrDead();
		CVehicle *v = player->m_pMyVehicle;
		if (died && !dead)
			printf("test: picture %u the player died, vehicle %d status %d health %.0f\n", gNumPictures,
				v ? v->GetModelIndex() : -1, v ? (int)v->GetStatus() : -1, v ? v->m_fHealth : 0.0f);
		dead = died;
		if (!died) {
			player->m_fHealth = 100.0f;
			player->m_Wanted.m_bIgnoredByCops = gGod != 3;
			if (player->InVehicle())
				player->m_pMyVehicle->m_fHealth = 1000.0f;
		}
	}
}
void
AutoLog()
{
	static const bool log = getenv(GAME_ENV "LOG_GAME") != nil;
	if (log && CPools::GetPedPool() && FindPlayerPed())
		LogGame();
}
