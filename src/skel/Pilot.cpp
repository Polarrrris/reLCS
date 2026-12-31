// A driver for tests: gives the first pad stick and buttons so that the player walks, drives or fights towards an aim.
// It only presses the pad, it moves nothing in the game. Commands in the file of LCS_TEST, done one after the other
// from picture N on:
//   N walk X Y        straight on foot
//   N route X Y       on foot along the pavements
//   N driveto X Y       along the roads
//   N steer X Y       in a vehicle straight to a point (where there are no road nodes)
//   N walkgoal, routegoal, drivegoal    to the first target of the script on the radar
//   N car             to the nearest vehicle and into it
//   N cargoal         to the vehicle that is the target of the script, and into it
//   N leave           out of the vehicle
//   N attack S        hits the targets of the script or, without any, the nearest person for S pictures
//   N shoot S         the same, aims (R1) and fires; with bare hands he first takes the next weapon (R2)
//   N hunt S          like shoot, ends as soon as the script has no person as target any more
//   N wait S
#include "skel.h"
#include "camera.h"
#include "pathfind.h"
#include "ped.h"
#include "pools.h"
#include "radar.h"
#include "timer.h"
#include "vehicle.h"
#include "world.h"

bool BlipPosition(const sRadarTrace &b, CVector &pos); // AutoPlay.cpp
bool TestSkips();
enum { L1 = 4, R1 = 8, TRIANGLE = 0x10, CIRCLE = 0x20, CROSS = 0x40, SQUARE = 0x80 };
struct sTask {
	char name[12];
	float x, y;
};
static sTask gTasks[256];
static int32 gNumTasks, gTask;
static CVector2D gWay[600];
static int32 gNumWay, gWayPoint;
static bool gStarted;
static uint32 gBegin, gSince, gBackUntil, gHops;
static CVector gLast;
static CVector2D gTrack[10]; // the last places of the ride, 4 m apart
static int32 gMoves, gTarget; // a target that moves: its number on the radar + 1, its entity
static int32 gNumTrack, gNear; // gNear: before this point of the way he keeps close to the points
static CVector2D gGoal; // place of the script's target when a ..goal task began

void
PilotTask(const char *name, float x, float y)
{
	if (gNumTasks == ARRAY_SIZE(gTasks))
		return;
	sTask &t = gTasks[gNumTasks++];
	strncpy(t.name, name, sizeof(t.name));
	t.x = x;
	t.y = y;
}

static bool
Is(const sTask &t, const char *name)
{
	return strncmp(t.name, name, sizeof(t.name)) == 0;
}

static void
FindWay(uint8 type, const CVector &from, float x, float y)
{
	CPathNode *nodes[500];
	int16 num = 0;
	gNumWay = gWayPoint = 0;
	gpThePaths->DoPathSearch(type, from, -1, CVector(x, y, from.z), nodes, &num, 500, nil, nil, 999999.9f, -1);
	for (int32 i = 0; i < num; i++) {
		CVector p = nodes[i]->GetPosition();
		gWay[gNumWay++] = CVector2D(p.x, p.y);
	}
	if (type == PATH_CAR) { // the right side of the road
		static CVector2D shift[600];
		for (int32 i = 0; i < gNumWay; i++) {
			CVector2D d = gWay[Min(i + 1, gNumWay - 1)] - gWay[Max(i - 1, 0)];
			float n = d.Magnitude();
			if (n < 0.1f)
				n = 0.1f;
			float w = 2.8f + nodes[i]->GetDividerWidth();
			shift[i] = CVector2D(d.y / n * w, -d.x / n * w);
		}
		for (int32 i = 0; i < gNumWay; i++)
			gWay[i] = gWay[i] + shift[i];
	}
	gWay[gNumWay++] = CVector2D(x, y);
	if (gNumWay > 1 && (gWay[1] - CVector2D(from)).Magnitude() < (gWay[1] - gWay[0]).Magnitude())
		gWayPoint = 1;
	if (getenv("LCS_LOG_PILOT"))
		for (int32 i = 0; i < gNumWay; i++)
			printf("way %d %.1f %.1f\n", i, gWay[i].x, gWay[i].y);
	if (!gMoves || gNumPictures % 400 == 0)
		printf("pilot: picture %u way of %d points to %.1f %.1f\n", gNumPictures, gNumWay, x, y);
}

static void
Done(const char *text)
{
	CVector p = FindPlayerPed()->GetPosition();
	printf("pilot: picture %u %s %s at %.1f %.1f %.1f\n", gNumPictures, gTasks[gTask].name, text, p.x, p.y, p.z);
	gTask++;
	gStarted = false;
}

static void
StickTo(const CVector2D &d, sPadState *s) // on foot the stick counts from the camera
{
	CVector f = TheCamera.GetForward();
	float n = __builtin_sqrtf(f.x * f.x + f.y * f.y), m = d.Magnitude();
	if (n < 0.01f || m < 0.01f)
		return;
	float fx = f.x / n, fy = f.y / n;
	s->leftX = (uint8)(128.0f + 127.0f * (d.x * fy - d.y * fx) / m);
	s->leftY = (uint8)(128.0f - 127.0f * (d.x * fx + d.y * fy) / m);
}

static CPhysical *Nearest(bool vehicles, CPlayerPed *player);
static void
GetIn(CPlayerPed *player, uint32 time, sPadState *s, bool goal = false)
{
	int32 state = player->GetPedState();
	CPhysical *car = Nearest(true, player);
	if (goal) {
		const sRadarTrace *b = CRadar::ms_RadarTrace;
		for (int32 i = 0; i < 75; i++)
			if (b[i].m_bInUse && b[i].m_eBlipType == BLIP_CAR)
				car = CPools::GetVehiclePool()->GetAt(b[i].m_nEntityHandle);
	}
	if (car == nil || state == PED_ENTER_CAR || state == PED_CARJACK || state == PED_SEEK_CAR)
		return;
	CVector2D d(car->GetPosition() - player->GetPosition());
	if (d.Magnitude() > 4.0f) {
		StickTo(d, s);
		if (time % 100 == 99)
			s->buttons |= SQUARE;
	} else if (time % 40 < 5)
		s->buttons |= TRIANGLE;
}

static void
Drive(CVehicle *car, const CVector2D &d, float turnAhead, sPadState *s)
{
	CVector f = car->GetForward();
	float angle = Atan2(f.x * d.y - f.y * d.x, f.x * d.x + f.y * d.y); // left positive
	float speed = car->m_vecMoveSpeed.x * f.x + car->m_vecMoveSpeed.y * f.y; // metres in 1/50 s
	float wanted = 0.45f, a = Abs(angle), t = Abs(turnAhead);
	if (gMoves)
		wanted = a > 0.4f ? 0.25f : t > 0.5f && d.Magnitude() < 14.0f ? 0.32f : 0.65f;
	else if (a > 0.3f || (t > 0.5f && d.Magnitude() < 25.0f))
		wanted = 0.2f;
	if (a > 0.8f)
		wanted = 0.08f;
	if (gNumPictures < gBackUntil) { // free again: backwards, steering the other way
		s->buttons |= SQUARE;
		s->leftX = (angle > 0.0f) != (gHops % 4 >= 2) ? 255 : 0; // after two attempts the other way
		return;
	}
	if (getenv("LCS_LOG_PILOT") && gNumPictures % 10 == 0)
		printf("drive %u at %.1f %.1f point %d angle %.2f speed %.2f wanted %.2f\n", gNumPictures, car->GetPosition().x,
			car->GetPosition().y, gWayPoint, angle, speed, wanted);
	float steer = Clamp(-angle * 2.0f, -1.0f, 1.0f);
	s->leftX = (uint8)(128.0f + 127.0f * steer);
	if (speed < wanted)
		s->buttons |= CROSS;
	else if (speed > wanted + 0.12f)
		s->buttons |= SQUARE;
}

static bool
Follow(CPlayerPed *player, bool drive, float close, sPadState *s) // true: there
{
	CPhysical *e = drive ? (CPhysical *)player->m_pMyVehicle : (CPhysical *)player;
	CVector2D pos(e->GetPosition());
	if (drive && (gNumTrack == 0 || (gTrack[gNumTrack - 1] - pos).Magnitude() > 4.0f)) {
		if (gNumTrack == 10) {
			for (int32 i = 0; i < 9; i++)
				gTrack[i] = gTrack[i + 1];
			gNumTrack = 9;
		}
		gTrack[gNumTrack++] = pos;
	}
	while (gWayPoint < gNumWay &&
		(gWay[gWayPoint] - pos).Magnitude() < (gWayPoint == gNumWay - 1 ? close
													  : drive           ? (gWayPoint < gNear ? 3.0f : 9.0f)
																		: 2.0f))
		gWayPoint++;
	if (gWayPoint >= gNumWay)
		return true;
	if (gNumPictures - gSince >= 60) { // stuck?
		if ((e->GetPosition() - gLast).Magnitude() < 1.0f && gNumPictures >= gBackUntil) {
			gBackUntil = gNumPictures + (gHops >= 4 && drive ? 240 : 45);
			gHops++; // wedged (mission 48, billboard): longer
			if (gHops % 4 == 0 && gWayPoint < gNumWay - 1)
				gWayPoint++;
		}
		gLast = e->GetPosition();
		gSince = gNumPictures;
	}
	CVector2D d = gWay[gWayPoint] - pos;
	if (drive) {
		float turn = 0.0f;
		if (gWayPoint < gNumWay - 1) {
			CVector2D n = gWay[gWayPoint + 1] - gWay[gWayPoint];
			turn = Atan2(d.x * n.y - d.y * n.x, d.x * n.x + d.y * n.y);
		} else if (d.Magnitude() < 15.0f)
			turn = 1.0f;
		Drive(player->m_pMyVehicle, d, gWayPoint < gNear ? 1.0f : turn, s);
	} else {
		if (gNumPictures < gBackUntil) { // sideways and jump
			d = gHops & 1 ? CVector2D(d.y, -d.x) : CVector2D(-d.y, d.x);
			if (gBackUntil - gNumPictures == 20)
				s->buttons |= SQUARE;
		}
		StickTo(d, s);
	}
	return false;
}

template<class P> static CPhysical *
NearestOf(P *pool, CPlayerPed *player, bool peds)
{
	CPhysical *best = nil;
	float dist = 60.0f;
	for (int32 i = pool->GetSize() - 1; i >= 0; i--) {
		CPhysical *e = pool->GetSlot(i);
		if (e == nil || e == player)
			continue;
		if (peds && (((CPed *)e)->DyingOrDead() || ((CPed *)e)->InVehicle()))
			continue;
		if (!peds && (((CVehicle *)e)->IsBoat() || ((CVehicle *)e)->GetStatus() == STATUS_WRECKED))
			continue;
		float d = (e->GetPosition() - player->GetPosition()).Magnitude();
		if (d < dist) {
			dist = d;
			best = e;
		}
	}
	return best;
}

static CPhysical *
Nearest(bool vehicles, CPlayerPed *player)
{
	if (!vehicles) {
		CPhysical *best = nil;
		float dist = 200.0f;
		const sRadarTrace *b = CRadar::ms_RadarTrace;
		for (int32 i = 0; i < 75; i++)
			if (b[i].m_bInUse && b[i].m_eBlipType == BLIP_CHAR)
				if (CPed *p = CPools::GetPedPool()->GetAt(b[i].m_nEntityHandle)) {
					float d = (p->GetPosition() - player->GetPosition()).Magnitude();
					if (!p->DyingOrDead() && d < dist) {
						dist = d;
						best = p;
					}
				}
		if (best)
			return best;
	}
	if (vehicles)
		return NearestOf(CPools::GetVehiclePool(), player, false);
	return NearestOf(CPools::GetPedPool(), player, true);
}

static uint32 gPressUntil;
static uint16 gPressed;
void
PilotPress(int32 button)
{
	gPressed = button;
	gPressUntil = gNumPictures + 6;
}

void
PilotPad(sPadState *s) // Input.cpp, once for each picture
{
	if (TestSkips() && gNumPictures % 60 < 5)
		s->buttons |= CROSS;
	if (gNumPictures < gPressUntil)
		s->buttons |= gPressed;
	static const char *end = getenv("LCS_PILOT_END"); // from this picture on only the pad file
	if (end && gNumPictures >= (uint32)atoi(end))
		return;
	CPlayerPed *player = gTask < gNumTasks ? FindPlayerPed() : nil;
	if (player == nil)
		return;
	const sTask &t = gTasks[gTask];
	bool in = player->InVehicle() && player->m_pMyVehicle, first = !gStarted;
	if (first) {
		gStarted = true;
		gBegin = gSince = gNumPictures;
		gBackUntil = 0;
		gHops = 0;
		gLast = player->GetPosition();
		float x = t.x, y = t.y;
		bool goal = Is(t, "walkgoal") || Is(t, "routegoal") || Is(t, "drivegoal");
		gNear = gMoves = 0;
		if (goal) {
			CVector p;
			bool found = false;
			for (int32 i = 0; i < 75 && !found; i++) {
				const sRadarTrace &b = CRadar::ms_RadarTrace[i];
				if (in && b.m_eBlipType == BLIP_CAR &&
					CPools::GetVehiclePool()->GetAt(b.m_nEntityHandle) == player->m_pMyVehicle)
					continue; // some keep the marker while he drives it
				found = BlipPosition(b, p);
				gMoves = b.m_eBlipType == BLIP_CAR || b.m_eBlipType == BLIP_CHAR ? i + 1 : 0;
				gTarget = b.m_nEntityHandle;
			}
			if (!found) {
				Done("no target");
				return;
			}
			x = p.x;
			y = p.y;
			gGoal = CVector2D(x, y);
		}
		if (Is(t, "walk") || Is(t, "walkgoal") || Is(t, "steer")) {
			gNumWay = 1;
			gWayPoint = 0;
			gWay[0] = CVector2D(x, y);
		} else if (Is(t, "route") || Is(t, "routegoal"))
			FindWay(PATH_PED, player->GetPosition(), x, y);
		else if (Is(t, "driveto") || Is(t, "drivegoal")) {
			FindWay(PATH_CAR, player->GetPosition(), x, y);
			if (gNumTrack == 10 && (gTrack[9] - CVector2D(player->GetPosition())).Magnitude() < 25.0f &&
				gNumWay < 590) { // out of a car park: first back on the way he came in
				for (int32 i = gNumWay - 1; i >= gWayPoint; i--)
					gWay[i + 8] = gWay[i];
				for (int32 i = 0; i < 8; i++)
					gWay[gWayPoint + i] = gTrack[7 - i];
				gNumWay += 8;
				gNear = gWayPoint + 8;
			}
			gNumTrack = 0;
		}
	}
	uint32 time = gNumPictures - gBegin;
	if ((Is(t, "walkgoal") || Is(t, "routegoal")) &&
		player->GetPedState() != PED_DEAD) { // the script took its target away: reached
		bool there = false;
		for (int32 i = 0; i < 75 && !there; i++) {
			CVector p;
			there = BlipPosition(CRadar::ms_RadarTrace[i], p) && (CVector2D(p.x, p.y) - gGoal).Magnitude() < 5.0f;
		}
		if (!there) {
			Done("target gone");
			return;
		}
	}
	if (Is(t, "wait")) {
		if (time >= t.x)
			Done("done");
		return;
	}
	if (player->DyingOrDead() || player->GetPedState() == PED_ARRESTED) {
		Done("ended: dead or arrested");
		return;
	}
	if (t.name[0] == 'd' || Is(t, "steer")) {
		static bool out;
		if (!in || player->GetPedState() != PED_DRIVING) { // fallen off or thrown out: in again, new way
			if (!out)
				printf("pilot: picture %u out of the vehicle\n", gNumPictures);
			out = true;
			GetIn(player, time, s);
			if (time > 12000)
				Done("given up");
			return;
		}
		if (out) {
			out = false;
			CVector2D aim = gWay[gNumWay - 1];
			if (t.name[0] == 'd')
				FindWay(PATH_CAR, player->GetPosition(), aim.x, aim.y);
			gSince = gNumPictures;
			gBackUntil = 0;
		}
		if (gMoves && gNumPictures % 40 == 0) { // a chase: new way every two seconds
			const sRadarTrace &b = CRadar::ms_RadarTrace[gMoves - 1];
			CVector p;
			if (!BlipPosition(b, p) || b.m_nEntityHandle != gTarget) {
				Done("target gone");
				return;
			}
			if ((p - player->GetPosition()).Magnitude() < 30.0f) {
				gNumWay = 1;
				gWayPoint = 0;
				gWay[0] = CVector2D(p.x, p.y);
			} else
				FindWay(PATH_CAR, player->GetPosition(), p.x, p.y);
		}
		if (Follow(player, true, t.name[0] == 'd' ? 5.0f : 7.0f, s)) {
			if (!gMoves)
				Done("arrived");
		} else if (time > 12000)
			Done("given up");
	} else if (Is(t, "car") || Is(t, "cargoal")) {
		if (in && player->GetPedState() == PED_DRIVING) {
			Done("in");
			return;
		}
		if (time > 1200) {
			Done("no vehicle");
			return;
		}
		GetIn(player, time, s, t.name[3] != 0);
	} else if (Is(t, "leave")) {
		if (!in) {
			Done("out");
			return;
		}
		if (time % 60 < 5)
			s->buttons |= TRIANGLE;
		else if (player->m_pMyVehicle->m_vecMoveSpeed.Magnitude() > 0.1f)
			s->buttons |= SQUARE;
		if (time % 60 == 59) {
			CVehicle *v = player->m_pMyVehicle;
			printf("pilot: picture %u still in %d, speed %.3f, driver %d, doors %d\n", gNumPictures, v->GetModelIndex(),
				v->m_vecMoveSpeed.Magnitude(), v->pDriver == player, v->m_nDoorLock);
		}
		if (time > 900)
			Done("given up");
	} else if (Is(t, "attack") || Is(t, "shoot") || Is(t, "hunt")) {
		if (time >= t.x) {
			Done("done");
			return;
		}
		if (Is(t, "hunt")) {
			bool any = false;
			for (int32 i = 0; i < 75; i++)
				if (CRadar::ms_RadarTrace[i].m_bInUse && CRadar::ms_RadarTrace[i].m_eBlipType == BLIP_CHAR)
					any = true;
			if (!any) {
				Done("no target left");
				return;
			}
		}
		CPhysical *ped = Nearest(false, player);
		if (ped == nil)
			return;
		CVector2D d(ped->GetPosition() - player->GetPosition());
		static CPhysical *last;
		if (ped != last) {
			last = ped;
			CVector q = ped->GetPosition();
			printf("pilot: picture %u %s person at %.1f %.1f distance %.1f health %.0f\n", gNumPictures, t.name, q.x,
				q.y, d.Magnitude(), ((CPed *)ped)->m_fHealth);
		}
		bool shoot = t.name[0] != 'a';
		if (shoot && player->GetWeapon()->m_eWeaponType == WEAPONTYPE_UNARMED) {
			if (time % 20 < 4)
				s->buttons |= 2; // R2
			if (time < 100)
				return;
			shoot = false; // has none
		}
		if (d.Magnitude() > (shoot ? 14.0f : 1.3f))
			StickTo(d, s);
		else if (shoot) {
			if (time % 60 < 3)
				StickTo(d, s);
			else
				s->buttons |= R1;
			if (time % 60 > 12 && time % 10 < 5)
				s->buttons |= CIRCLE;
		} else {
			if (d.Magnitude() > 0.9f)
				StickTo(d, s);
			if (time % 14 < 5)
				s->buttons |= CIRCLE;
		}
	} else {
		if (Follow(player, false, 1.0f, s))
			Done("arrived");
		else if (time > 6000)
			Done("given up");
	}
}
