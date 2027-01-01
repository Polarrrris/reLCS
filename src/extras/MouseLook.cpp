#include "ped.h"
#include "vehicle.h"
#include "camera.h"
#include "timer.h"
#include "general.h"
#include "weapon.h"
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

void
MouseTurns(float fov, float *beta, float *alpha)
{
	float right, down;
	SkelInputMouse(&right, &down);
	const float scale = RADIANS * fov / NORMAL_FOV;
	*beta -= right * scale;
	*alpha -= down * scale;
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
}

bool
MouseMovesTarget(CPlayerPed *player, const CVector &from, float minAngle, float maxAngle)
{
	if (!IsMouseUsed() || !HasMouseMoved())
		return false;
	const CVector to = player->m_pFreeAimTarget->GetPosition() - from;
	if (to.Magnitude() < 0.01f)
		return false;
	float heading = Atan2(to.y, to.x), alpha = Atan2(to.z, to.Magnitude2D());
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
	return true;
}
