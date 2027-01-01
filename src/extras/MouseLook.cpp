#include "ped.h"
#include "vehicle.h"
#include "camera.h"
#include "pad.h"
#include "timer.h"
#include "general.h"
#include "weapon.h"
#include "pedmisc.h"
#include "bones.h"
#include "animblend.h"
#include "settings.h"
#include "mouselook.h"

// SdlInput.cpp
bool SkelInputKeyboard();
void SkelInputMouse(float *right, float *down);

// for one point of the mouse at a sensitivity of 100: a turn takes 4200 points, 13 cm at 800 points per inch
static const float RADIANS = 0.0015f;
static const float NORMAL_FOV = 70.0f; // a telescope turns more slowly
static const float CAR_HOLD = 50.0f; // time steps, one second
static const float AIM_LIMIT = DEGTORAD(100.0f); // from the heading of the player; the arm does not go further

bool
IsMouseUsed()
{
	return SkelInputKeyboard();
}
bool
DoesMouseAim()
{
	return SkelInputKeyboard() && GetSetting(SETTING_MOUSEAIM) != 0;
}
bool
HasMouseMoved()
{
	float right, down;
	SkelInputMouse(&right, &down);
	return right != 0.0f || down != 0.0f;
}

static struct {
	uint32 tick;
	float angle;
} gTurn;

void
MouseTurns(float fov, float *beta, float *alpha)
{
	float right, down;
	SkelInputMouse(&right, &down);
	const float scale = RADIANS * fov / NORMAL_FOV;
	*beta -= right * scale;
	*alpha -= down * scale;
	gTurn.tick = CTimer::GetFrameCounter();
	gTurn.angle = CVector2D(right * scale, down * scale).Magnitude();
}

float
GetMouseTurn()
{
	return gTurn.tick == CTimer::GetFrameCounter() ? gTurn.angle : 0.0f;
}

bool
DoesMouseHoldCarCamera()
{
	static float left;
	if (!IsMouseUsed())
		left = 0.0f;
	else if (HasMouseMoved())
		left = CAR_HOLD;
	else if (left > 0.0f)
		left -= CTimer::GetTimeStep();
	return left > 0.0f;
}

static float gTurretHold;

void
MouseTurnsTurret(CVehicle *vehicle, float *angle, float most)
{
	if (!IsMouseUsed())
		gTurretHold = 0.0f;
	else if (HasMouseMoved())
		gTurretHold = CAR_HOLD;
	else if (gTurretHold > 0.0f)
		gTurretHold -= CTimer::GetTimeStep();
	if (gTurretHold <= 0.0f)
		return;
	const CVector dir = Multiply3x3(TheCamera.Cams[TheCamera.ActiveCam].Front, vehicle->GetMatrix());
	const float diff = CGeneral::LimitRadianAngle(Atan2(-dir.x, dir.y) - *angle);
	*angle += Clamp(diff, -most, most);
}

// ----- the view
static struct {
	int32 kind;
	uint32 tick;
	float heading, alpha;
} gView;

void
SeeMouseView(int32 kind, const CVector &front)
{
	gView.kind = kind;
	gView.tick = CTimer::GetFrameCounter();
	gView.heading = Atan2(front.y, front.x);
	gView.alpha = Atan2(front.z, front.Magnitude2D());
}

bool
TakeMouseView(int32 kinds, float *heading, float *alpha)
{
	if (!IsMouseUsed() || !(gView.kind & kinds) || CTimer::GetFrameCounter() - gView.tick > 2)
		return false;
	*heading = gView.heading;
	*alpha = gView.alpha;
	return true;
}

// ----- free aim
static const float TURN = 0.2f; // for a time step: he turns to where he aims as soon as he walks
static const float SIDEWAYS = DEGTORAD(50.0f), BACKWARDS = DEGTORAD(130.0f); // as in the PC version of Vice City

static struct {
	uint32 tick;
	float heading, alpha;
} gAim; // the direction, for as long as he aims on foot. From a target at the next wall it cannot be found again

static bool
IsAimKept()
{
	return gAim.tick != 0 && CTimer::GetFrameCounter() - gAim.tick <= 1;
}
static void
KeepAim(float heading, float alpha)
{
	gAim.tick = CTimer::GetFrameCounter();
	gAim.heading = heading;
	gAim.alpha = alpha;
}

bool
AimsOnFoot(CPlayerPed *player)
{
	return player->m_bFreeAim && !player->InVehicle() && !player->m_attachedTo;
}
bool
WalksWhileAiming(CPed *ped)
{
	return IsMouseUsed() && ped == FindPlayerPed() && AimsOnFoot((CPlayerPed *)ped);
}

void
StickMovesTarget(CPad *pad, float *leftRight, float *upDown)
{
	*leftRight = pad->LookAroundLeftRight();
	*upDown = pad->LookAroundUpDown();
	if (*leftRight != 0.0f || *upDown != 0.0f)
		gAim.tick = 0;
}

bool
WalkWhileAiming(CPlayerPed *player, CPad *pad)
{
	if (!WalksWhileAiming(player) || RslAnimBlendElementGroupGetFirstAssociation(player->GetClump(), ASSOC_BLOCK))
		return false;
	const float leftRight = pad->GetPedWalkLeftRight(), upDown = pad->GetPedWalkUpDown();
	const float speed = CVector2D(leftRight, upDown).Magnitude() / PAD_MOVE_TO_GAME_WORLD_MOVE;
	if (speed > 0.0f) {
		const CVector to = player->m_pFreeAimTarget->GetPosition() - player->GetPosition();
		const float heading = (IsAimKept() ? gAim.heading : Atan2(to.y, to.x)) - HALFPI;
		const float turn = TURN * CTimer::GetTimeStep();
		const float diff = CGeneral::LimitRadianAngle(heading - player->m_fRotationCur);
		player->m_fRotationCur = CGeneral::LimitRadianAngle(player->m_fRotationCur + Clamp(diff, -turn, turn));
		player->m_fRotationDest = player->m_fRotationCur;
		player->m_fWalkAngle = Atan2(-leftRight, -upDown);
		player->m_fMoveSpeed = Min(player->m_fMoveSpeed + 0.07f * CTimer::GetTimeStep(), speed);
	} else
		player->m_fMoveSpeed = 0.0f;
	player->SetRealMoveAnim();
	return true;
}

// Aiming and firing with most weapons moves the whole body, he never walks at the same time in the original. Here the
// animation keeps the upper part, and hip and legs walk or stand
static bool
IsLowerBody(int32 bone)
{
	return bone <= BONE_spine || bone >= BONE_l_thigh; // the legs hang on the spine
}

static bool
IsAimAnim(CAnimBlendAssociation *a)
{
	const int32 weapon = FindPlayerPed()->GetWeapon()->m_eWeaponType;
	return a->groupId == CWeaponInfo::GetWeaponInfo((eWeaponType)weapon)->GetAnimToPlay() &&
		(a->animId == ANIM_WEAPON_FIRE || a->animId == ANIM_WEAPON_RELOAD);
}

static RslElementGroup *gSplit; // the player's, while it is so

static void
SplitAimAnims(CPlayerPed *player, bool split)
{
	if (!split && !gSplit)
		return;
	gSplit = split ? player->GetClump() : nil;
	const AssocGroupId group = CWeaponInfo::GetWeaponInfo(player->GetWeapon()->m_eWeaponType)->GetAnimToPlay();
	for (CAnimBlendAssociation *a = RslAnimBlendElementGroupGetFirstAssociation(player->GetClump(), ASSOC_PARTIAL); a;
		a = RslAnimBlendGetNextAssociation(a, ASSOC_PARTIAL)) {
		if (!IsAimAnim(a))
			continue;
		CAnimBlendAssociation *whole = CAnimManager::GetAnimAssociation(group, (AnimationId)a->animId);
		for (int32 i = 0; i < a->numNodes; i++) {
			CAnimBlendSequence *sequence = whole->GetNode(i)->sequence;
			if (sequence == nil || !IsLowerBody(sequence->boneTag) || (a->GetNode(i)->sequence == nil) == split)
				continue;
			a->GetNode(i)->sequence = split ? nil : sequence;
			if (!split)
				a->GetNode(i)->FindKeyFrame(a->currentTime);
		}
	}
}

static CQuaternion
Times(const CQuaternion &a, const CQuaternion &b)
{
	return CQuaternion(a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
		a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z);
}

// With a rifle the hip stands sideways and the back is turned to the target from there. The hip walks now: the back
// gets the difference
void
TurnUpperBody(void *clump)
{
	RslElementGroup *group = (RslElementGroup *)clump;
	if (group != gSplit || gSplit == nil || FindPlayerPed() == nil || FindPlayerPed()->GetClump() != group)
		return;
	static const int32 bones[] = { BONE_root, BONE_pelvis, BONE_spine };
	CAnimBlendElementGroupData *data = RslElementGroupGetAnimBlend(group);
	AnimBlendNodeData *upper = RslAnimBlendElementGroupFindBone(group, BONE_spine1);
	CQuaternion walking(0.0f, 0.0f, 0.0f, 1.0f), aiming = walking;
	if (upper == nil)
		return;
	for (int32 bone : bones) {
		AnimBlendNodeData *node = RslAnimBlendElementGroupFindBone(group, bone);
		if (node == nil)
			return;
		const RslQuat &q = node->hanimFrame->q;
		const CQuaternion now(q.imag.x, q.imag.y, q.imag.z, q.real);
		CQuaternion whole(0.0f, 0.0f, 0.0f, 0.0f);
		float rest = 1.0f;
		for (CAnimBlendAssociation *a = RslAnimBlendElementGroupGetFirstAssociation(group, ASSOC_PARTIAL); a;
			a = RslAnimBlendGetNextAssociation(a, ASSOC_PARTIAL)) {
			CAnimBlendNode n;
			n.Init();
			n.association = a;
			if (!IsAimAnim(a) || a->blendAmount <= 0.0f ||
				(n.sequence = CAnimManager::GetAnimAssociation((AssocGroupId)a->groupId, (AnimationId)a->animId)
						->GetNode(node - data->nodes)
						->sequence) == nil)
				continue;
			CVector place;
			CQuaternion turn;
			n.FindKeyFrame(Max(a->currentTime - (a->IsRunning() ? a->timeStep : 0.0f), 0.0f));
			n.Update(place, turn, 1.0f);
			if (DotProduct(now, turn) < 0.0f)
				turn.Scale(-1.0f);
			whole += turn;
			rest -= a->blendAmount;
		}
		CQuaternion part = now;
		part.Scale(Max(rest, 0.0f));
		whole += part;
		whole.Normalise();
		walking = Times(walking, now);
		aiming = Times(aiming, whole);
	}
	RslQuat &q = upper->hanimFrame->q;
	const CQuaternion now(q.imag.x, q.imag.y, q.imag.z, q.real);
	const CQuaternion back(-walking.x, -walking.y, -walking.z, walking.w);
	const CQuaternion turned = Times(back, Times(aiming, now));
	q.imag.x = turned.x;
	q.imag.y = turned.y;
	q.imag.z = turned.z;
	q.real = turned.w;
}

bool
SetAimWalkGroup(CPlayerPed *player)
{
	SplitAimAnims(player, WalksWhileAiming(player));
	if (!WalksWhileAiming(player) || player->m_fMoveSpeed == 0.0f)
		return false;
	const float angle = Abs(player->m_fWalkAngle);
	if (angle < SIDEWAYS)
		return false;
	const int32 first =
		player->GetWeapon()->m_eWeaponType == WEAPONTYPE_ROCKETLAUNCHER ? ASSOCGRP_ROCKETBACK : ASSOCGRP_PLAYERBACK;
	const int32 group = first + (angle > BACKWARDS ? 0 : player->m_fWalkAngle > 0.0f ? 1 : 2);
	if (player->m_animGroup != group) {
		player->m_animGroup = (AssocGroupId)group;
		player->ReApplyMoveAnims();
	}
	return true;
}

// The original looks at the target: with the target at the next wall the view would swing with every step
void
LookAlongAim(CVector *toTarget)
{
	if (WalksWhileAiming(FindPlayerPed()) && IsAimKept())
		*toTarget = toTarget->Magnitude() *
			CVector(Cos(gAim.heading) * Cos(gAim.alpha), Sin(gAim.heading) * Cos(gAim.alpha), Sin(gAim.alpha));
}

static void
PlaceTarget(CPlayerPed *player, const CVector &from, float heading, float alpha)
{
	const float range = CWeaponInfo::GetWeaponInfo(player->GetWeapon()->m_eWeaponType)->m_fRange;
	const CVector dir(Cos(heading) * Cos(alpha), Sin(heading) * Cos(alpha), Sin(alpha));
	player->m_pFreeAimTarget->GetMatrix().SetTranslateOnly(from + range * dir);
}

void
MouseBeginsAiming(CPlayerPed *player)
{
	float heading, alpha;
	if (!DoesMouseAim() || player->m_attachedTo || !TakeMouseView(VIEW_WALKING | VIEW_AIMING, &heading, &alpha))
		return;
	player->m_fRotationCur = player->m_fRotationDest = CGeneral::LimitRadianAngle(heading - HALFPI);
	PlaceTarget(player, TheCamera.Cams[TheCamera.ActiveCam].GetFreeAimPositionAbovePlayer(player), heading, alpha);
	KeepAim(heading, alpha);
}

bool
MouseMovesTarget(CPlayerPed *player, const CVector &from, float minAngle, float maxAngle)
{
	const bool onFoot = WalksWhileAiming(player);
	if (!IsMouseUsed() || (!HasMouseMoved() && !onFoot))
		return false;
	const CVector to = player->m_pFreeAimTarget->GetPosition() - from;
	if (to.Magnitude() < 0.01f)
		return false;
	float heading = Atan2(to.y, to.x), alpha = Atan2(to.z, to.Magnitude2D());
	if (onFoot && IsAimKept()) {
		heading = gAim.heading;
		alpha = gAim.alpha;
	}
	if (!HasMouseMoved() && player->m_fMoveSpeed == 0.0f) {
		KeepAim(heading, alpha);
		return false;
	}
	MouseTurns(TheCamera.Cams[TheCamera.ActiveCam].FOV, &heading, &alpha);
	alpha = Clamp(alpha, DEGTORAD(90.0f - maxAngle), DEGTORAD(90.0f - minAngle));
	const float ahead = Atan2(player->GetForward().y, player->GetForward().x);
	const float diff = CGeneral::LimitRadianAngle(heading - ahead);
	if (Abs(diff) > AIM_LIMIT) {
		const float over = diff > 0.0f ? diff - AIM_LIMIT : diff + AIM_LIMIT;
		if (player->m_attachedTo)
			heading -= over;
		else { // he turns with it
			player->m_fRotationCur = CGeneral::LimitRadianAngle(player->m_fRotationCur + over);
			player->m_fRotationDest = player->m_fRotationCur;
		}
	}
	PlaceTarget(player, from, heading, alpha);
	if (onFoot)
		KeepAim(heading, alpha);
	return true;
}
