// CHeli, LCS (PS2)
#include "illegalcopy.h"
#include "vehicle.h"
#include "heli.h"
#include "handling.h"
#include "ped.h"
#include "playerinfo.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "camera.h"
#include "weather.h"
#include "timecycle.h"
#include "shadows.h"
#include "coronas.h"
#include "explosion.h"
#include "darkel.h"
#include "stats.h"
#include "particle.h"
#include "object.h"
#include "streaming.h"
#include "population.h"
#include "animation.h"
#include "dmaudio.h"
#include "tempcolmodels.h"
#include "modelindices.h"
#include "ZoneCull.h"
#include "game.h"
#include "render.h"

class CWindModifiers {
public:
	static void RegisterOne(CVector pos, int32 power);
	static int32 FindWindModifier(CVector pos, float *x, float *y);
};
class CRopes {
public:
	static bool FindCoorsAlongRope(uintptr id, float t, CVector *coors);
	static void SetSpeedOfTopNode(uintptr id, CVector speed);
	static bool RegisterRope(uintptr id, CVector pos, bool moveUp);
};
class CMenuManager {
public:
	static uint8 m_DisableGfxDetailOption;
}; // name from the table; a flag that stops the helis (model viewer in Vice City)
extern RslTexture *gpShadowExplosionTex;
static CHeli *GenerateHeli(bool catalina);

CHeli *CHeli::pHelis[NUM_HELIS];
int16 CHeli::NumRandomHelis;
bool CHeli::ScriptHeliOn;
bool CHeli::CatalinaHeliOn;
uint32 CHeli::TestForNewRandomHelisTimer;
bool CHeli::CatalinaHasBeenShotDown;
float fHeliSpinUp = 1.03f; // name ours, 0x3D67E4

CHeli::CHeli(int32 id, uint8 CreatedBy) : CVehicle(CreatedBy)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(id);
	m_vehType = VEHICLE_TYPE_HELI;
	pHandling = pmod_HandlingManager->GetHandlingData((tVehicleType)(uint8)mi->m_handlingId);
	SetModelIndex(id);
	m_heliStatus = HELI_STATUS_HOVER;
	m_pathState = 0;

	m_fMass = 100000000.0f;
	m_fTurnMass = 100000000.0f;
	m_fAirResistance = 0.9994f;
	m_fElasticity = 0.05f;

	m_nHeliId = 0;
	m_fRotorRotation = 0.0f;
	m_nBulletDamage = 0;
	m_fAngularSpeed = 0.0f;
	m_fRotation = 0.0f;

	m_numSwat = 4;

	m_nSearchLightTimer = CTimer::GetTimeInMilliseconds();
	for (int32 i = 0; i < 6; i++) {
		m_aSearchLightHistoryX[i] = 0.0f;
		m_aSearchLightHistoryY[i] = 0.0f;
	}

	for (int32 i = 0; i < 8; i++)
		m_fHeliDustZ[i] = -50.0f;

	m_nPoliceShoutTimer = CTimer::GetTimeInMilliseconds();
	SetStatus(STATUS_HELI);
	m_bTestRight = true;
	m_fTargetOffset = 0.0f;
	m_fSearchLightX = m_fSearchLightY = 0.0f;

	m_aSwatState[0] = m_aSwatState[1] = m_aSwatState[2] = m_aSwatState[3] = 0;
}

void
CHeli::SetModelIndex(uint32 id)
{
	int32 i;

	CEntity::SetModelIndex(id);
	for (i = 0; i < NUM_HELI_NODES; i++)
		m_aHeliNodes[i] = nil;
	CElementGroupModelInfo::FillNodeArray((RslElementGroup *)m_rslObject, m_aHeliNodes);
}

static float CatalinaTargetX[7] = { -478.0, -677.0, -907.0, -1095.0, -1152.0, -1161.0, -1161.0 };
static float CatalinaTargetY[7] = { 227.0, 206.0, 210.0, 242.0, 278.0, 341.0, 341.0 };
static float CatalinaTargetZ[7] = { 77.0, 66.0, 60.0, 53.0, 51.0, 46.0, 30.0 };
static float DamPathX[6] = { -1191.0, -1176.0, -1128.0, -1072.0, -1007.0, -971.0 };
static float DamPathY[6] = { 350.0, 388.0, 429.0, 447.0, 449.0, 416.0 };
static float DamPathZ[6] = { 42.0, 37.0, 28.0, 28.0, 31.0, 33.0 };
static float ShortPathX[4] = { -974.0, -1036.0, -1112.0, -1173.0 };
static float ShortPathY[4] = { 340.0, 312.0, 317.0, 294.0 };
static float ShortPathZ[4] = { 41.0, 38.0, 32.0, 39.0 };
static float LongPathX[7] = { -934.0, -905.0, -906.0, -1063.0, -1204.0, -1233.0, -1207.0 };
static float LongPathY[7] = { 371.0, 362.0, 488.0, 548.0, 451.0, 346.0, 308.0 };
static float LongPathZ[7] = { 57.0, 90.0, 105.0, 100.0, 81.0, 79.0, 70.0 };

static int32 PathPoint;

void
CHeli::PreRender()
{
	float radius = 10.0f;
	radius += (GetPosition().z - FindPlayerCoors().z - 1.0f - 10.0f) * 0.3f;
	HeliDustGenerate(this, radius, FindPlayerCoors().z, MaxF(16.0f - 4.0f * CTimer::GetTimeStep(), 2.0f));
	CShadows::StoreShadowForVehicle(this, VEH_SHD_TYPE_HELI);
}

void
CHeli::PreRenderAlways()
{
	CVector shadowPos;
	shadowPos.x = m_fSearchLightX;
	shadowPos.y = m_fSearchLightY;
	shadowPos.z = GetPosition().z;
	if (m_fSearchLightIntensity > 0.0f) {
		CShadows::StoreShadowToBeRendered(SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &shadowPos, 6.0f, 0.0f, 0.0f,
			-6.0f, 80 * m_fSearchLightIntensity, 80 * m_fSearchLightIntensity, 80 * m_fSearchLightIntensity,
			80 * m_fSearchLightIntensity, 50.0f, true, 1.0f, nil, false);

		CVector front, toPlayer;
		front = GetMatrix() * CVector(0.0f, 7.0f, 0.0f);
		toPlayer = FindPlayerCoors() - front;
		toPlayer.Normalise();
		float intensity =
			m_fSearchLightIntensity * pTimeCycle->GetSpriteBrightness() * pTimeCycle->GetSpriteBrightness();
		if (DotProduct(toPlayer, TheCamera.GetForward()) < -0.8f)
			CCoronas::RegisterCorona((uintptr)this, 255 * intensity, 255 * intensity, 255 * intensity, 255, front,
				10.0f, 60.0f, CCoronas::TYPE_STAR, CCoronas::FLARE_HEADLIGHTS, CCoronas::REFLECTION_OFF,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
		else
			CCoronas::RegisterCorona((uintptr)this, 200 * intensity, 200 * intensity, 200 * intensity, 255, front, 8.0f,
				60.0f, CCoronas::TYPE_STAR, CCoronas::FLARE_HEADLIGHTS, CCoronas::REFLECTION_OFF,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	}

	CVector back, unused; //! GUESS: unused: inferred from the size of the frame
	back = GetMatrix() * CVector(0.0f, -9.0f, 0.0f);
	if (CTimer::GetTimeInMilliseconds() & 0x100)
		CCoronas::RegisterCorona((uintptr)this + 2, 255, 0, 0, 255, back, 1.0f, 60.0f, CCoronas::TYPE_STAR,
			CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	else
		CCoronas::RegisterCorona((uintptr)this + 2, 0, 0, 0, 255, back, 1.0f, 60.0f, CCoronas::TYPE_STAR,
			CCoronas::FLARE_NONE, CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
}

void
CHeli::Render()
{
	CMatrix mat;
	CVector pos;

	mat.Attach(RslNodeGetMatrix(m_aHeliNodes[HELI_TOPROTOR]));
	pos = mat.GetPosition();
	mat.SetRotateZ(m_fRotorRotation);
	mat.Translate(pos);
	mat.UpdateRW();

	m_fRotorRotation += Quotient(3.14f, 6.5f);
	if (m_fRotorRotation > 6.28f)
		m_fRotorRotation -= 6.28f;

	mat.Attach(RslNodeGetMatrix(m_aHeliNodes[HELI_BACKROTOR]));
	pos = mat.GetPosition();
	mat.SetRotateX(m_fRotorRotation);
	mat.Translate(pos);
	mat.UpdateRW();

	CEntity::Render();
}

void
CHeli::ProcessControl()
{
	int shootTimeout;
	CVector right, up, fwd, target;

	if (CMenuManager::m_DisableGfxDetailOption)
		return;

	CWindModifiers::RegisterOne(GetPosition(), 1);

	// Find target
	float distX, distY;
	if (m_heliType != HELI_TYPE_CATALINA || m_heliStatus == HELI_STATUS_SHOT_DOWN) {
		distX = FindPlayerCoors().x - GetPosition().x;
		distY = FindPlayerCoors().y - GetPosition().y;
		// Heli flies away to (0, 0)
		if (m_heliStatus == HELI_STATUS_FLY_AWAY && GetPosition().z > 20.0f) {
			distX = -GetPosition().x;
			distY = -GetPosition().y;
		}

		m_fTargetZ = FindPlayerCoors().z;
		float groundZ;
		switch (m_heliStatus) {
		case HELI_STATUS_HOVER2:
			groundZ = CWorld::FindGroundZFor3DCoord(px, py, 1000.0f, nil);
			m_fTargetZ = MaxF(groundZ, m_fTargetZ) + 8.0f + m_fTargetOffset;
			break;
		case HELI_STATUS_HOVER:
			groundZ = CWorld::FindGroundZFor3DCoord(px, py, 1000.0f, nil);
			m_fTargetZ = MaxF(groundZ, m_fTargetZ) + 8.0f;
			break;
		case HELI_STATUS_SHOT_DOWN:
			groundZ = CWorld::FindGroundZFor3DCoord(px, py, 1000.0f, nil);
			m_fTargetZ = MaxF(groundZ, m_fTargetZ) + 8.0f + m_fTargetOffset;
			break;
		default:
			groundZ = CWorld::FindGroundZFor3DCoord(px, py, 1000.0f, nil);
			m_fTargetZ = MaxF(groundZ, m_fTargetZ) + 12.0f;
			break;
		}

		// Move up if too low
		if (GetPosition().z - 2.0f < groundZ && m_heliStatus != HELI_STATUS_SHOT_DOWN)
			m_vecMoveSpeed.z += CTimer::GetTimeStep() * 0.01f;
		m_vecMoveSpeed.z = MaxF(-0.3f, MinF(0.3f, m_vecMoveSpeed.z));
	} else {
		switch (m_pathState) {
		case 0:
		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
			target.x = CatalinaTargetX[m_pathState];
			target.y = CatalinaTargetY[m_pathState];
			target.z = CatalinaTargetZ[m_pathState];
			if ((target - GetPosition()).Magnitude() < 9.0f)
				m_pathState++;
			break;
		case 6:
			target.x = CatalinaTargetX[m_pathState];
			target.y = CatalinaTargetY[m_pathState];
			target.z = CatalinaTargetZ[m_pathState];
			if (GetPosition().z <= 31.55f) {
				m_pathState = 7;
				pz = 31.55f;
				SetMoveSpeed(0.0f, 0.0f, 0.0f);
			}
			break;
		case 7:
			target.x = GetPosition().x;
			target.y = GetPosition().y;
			pz = target.z = 31.55f;
			break;

		// Take off
		case 8:
			target.x = GetPosition().x;
			target.y = GetPosition().y;
			target.z = 74.0f;
			if (GetPosition().z >= 40.0f) {
				PathPoint = 2;
				m_pathState = 9;
			}
			break;
		// Circle around dam
		case 9:
			target.x = DamPathX[PathPoint];
			target.y = DamPathY[PathPoint];
			target.z = DamPathZ[PathPoint];
			if ((target - GetPosition()).Magnitude() < 9.0f) {
				PathPoint++;
				if (PathPoint >= 6) {
					m_pathState = 10;
					PathPoint = 0;
				}
			}
			break;
		case 10:
			target.x = ShortPathX[PathPoint];
			target.y = ShortPathY[PathPoint];
			target.z = ShortPathZ[PathPoint];
			if ((target - GetPosition()).Magnitude() < 9.0f) {
				PathPoint++;
				if (PathPoint >= 3) {
					m_pathState = 9;
					PathPoint = 1;
				}
			}
			break;
		// how do we get here?
		case 11:
			target.x = LongPathX[PathPoint];
			target.y = LongPathY[PathPoint];
			target.z = LongPathZ[PathPoint];
			if ((target - GetPosition()).Magnitude() < 9.0f) {
				PathPoint++;
				if (PathPoint >= 7) {
					m_pathState = 9;
					PathPoint = 0;
				}
			}
			break;

		// Fly away
		case 12:
			target.x = GetPosition().x;
			target.y = GetPosition().y;
			target.z = 200.0f;
			break;
		}

		distX = target.x - GetPosition().x;
		distY = target.y - GetPosition().y;
		m_fTargetZ = target.z;
		if (m_pathState == 6) {
			px = px * 0.99f + target.x * 0.01f;
			py = py * 0.99f + target.y * 0.01f;
		}
	}

	float fTargetDist = Sqrt(SQR(distX) + SQR(distY));

	switch (m_heliStatus) {
	case HELI_STATUS_HOVER:
	case HELI_STATUS_HOVER2: {
		float targetHeight;
		if (m_heliType == HELI_TYPE_CATALINA)
			targetHeight = 8.0f;
		else
			targetHeight = 40.0f - m_nHeliId * 10.0f;
		if (fTargetDist > targetHeight)
			m_heliStatus = HELI_STATUS_CHASE_PLAYER;
	}
		if (m_numSwat)
			SendDownSwat();
		break;
	case HELI_STATUS_CHASE_PLAYER: {
		float targetHeight;
		if (m_heliType == HELI_TYPE_CATALINA)
			targetHeight = 4.0f;
		else
			targetHeight = 30.0f - m_nHeliId * 7.5f;
		if (fTargetDist < 1.0f ||
			fTargetDist < targetHeight &&
				CWorld::GetIsLineOfSightClear(
					GetPosition(), FindPlayerCoors(), true, false, false, false, false, false))
			m_heliStatus = HELI_STATUS_HOVER;
	} break;
	case HELI_STATUS_FLY_AWAY:
	case HELI_STATUS_SHOT_DOWN: break;
	}

	// Find xy speed
	float speed;
	if (fTargetDist > 100.0f)
		speed = 1.0f;
	else if (fTargetDist > 75.0f)
		speed = 0.7f;
	else
		speed = 0.4f;
	if (m_heliStatus == HELI_STATUS_HOVER || m_heliStatus == HELI_STATUS_HOVER2 ||
		m_heliStatus == HELI_STATUS_SHOT_DOWN)
		speed = 0.0f;

	if (fTargetDist != 0.0f) {
		distX /= fTargetDist;
		distY /= fTargetDist;
	} else
		distX = 1.0f;
	float speedX = distX * speed;
	float speedY = distY * speed;

	if (m_heliStatus == HELI_STATUS_HOVER2 || m_heliStatus == HELI_STATUS_SHOT_DOWN) {
		bool force = (m_randomSeed + CTimer::GetFrameCounter()) & 8;
		if (m_bTestRight) {
			if (force ||
				CWorld::TestSphereAgainstWorld(
					GetPosition() + 4.0f * GetRight(), 2.0f, this, true, false, false, false, false, false) == nil) {
				if (m_heliStatus == HELI_STATUS_SHOT_DOWN) {
					m_fTargetOffset -= CTimer::GetTimeStep() * 0.05f;
					speedX -= -0.15f * distY;
					speedY -= distX * 0.15f;
				} else {
					speedX -= -0.05f * distY;
					speedY -= distX * 0.05f;
				}
			} else {
				m_bTestRight = false;
				if (m_heliStatus == HELI_STATUS_HOVER2)
					m_fTargetOffset += 5.0f;
				else
					m_fTargetOffset -= 5.0f;
			}
		} else {
			if (force ||
				CWorld::TestSphereAgainstWorld(
					GetPosition() - 4.0f * GetRight(), 2.0f, this, true, false, false, false, false, false) == nil) {
				if (m_heliStatus == HELI_STATUS_SHOT_DOWN) {
					m_fTargetOffset -= CTimer::GetTimeStep() * 0.05f;
					speedX += -0.15f * distY;
					speedY += distX * 0.15f;
				} else {
					speedX += -0.05f * distY;
					speedY += distX * 0.05f;
				}
			} else {
				m_bTestRight = true;
				if (m_heliStatus == HELI_STATUS_HOVER2)
					m_fTargetOffset += 5.0f;
				else
					m_fTargetOffset -= 5.0f;
			}
		}

		if (m_fTargetOffset > 30.0f)
			m_fTargetOffset = 30.0f;

		if (m_heliStatus == HELI_STATUS_SHOT_DOWN && force) {
			if (CWorld::TestSphereAgainstWorld(
					GetPosition() + 1.5f * GetForward(), 2.0f, this, true, false, false, false, false, false) ||
				CWorld::TestSphereAgainstWorld(
					GetPosition() - 1.5f * GetForward(), 2.0f, this, true, false, false, false, false, false))
				m_nExplosionTimer = CTimer::GetPreviousTimeInMilliseconds();
		}
	} else if (m_fTargetOffset >= 2.0f)
		m_fTargetOffset -= 2.0f;

	float speedDirX = speedX - m_vecMoveSpeed.x;
	float speedDirY = speedY - m_vecMoveSpeed.y;
	float speedDiff = Sqrt(SQR(speedDirX) + SQR(speedDirY));
	if (speedDiff == 0.0f)
		speedDirX = 1.0f;
	else {
		speedDirX /= speedDiff;
		speedDirY /= speedDiff;
	}
	float speedInc = CTimer::GetTimeStep() * 0.002f;
	if (speedDiff < speedInc) {
		m_vecMoveSpeed.x = speedX;
		m_vecMoveSpeed.y = speedY;
	} else {
		m_vecMoveSpeed.x += speedDirX * speedInc;
		m_vecMoveSpeed.y += speedDirY * speedInc;
	}
	px += m_vecMoveSpeed.x * CTimer::GetTimeStep();
	py += m_vecMoveSpeed.y * CTimer::GetTimeStep();

	// Find z target
	if (m_heliStatus == HELI_STATUS_FLY_AWAY)
		m_fTargetZ = 1000.0f;
	if ((CTimer::GetTimeInMilliseconds() + 800 * m_nHeliId) & 0x800)
		m_fTargetZ += 2.0f;
	m_fTargetZ += m_nHeliId * 5.0f;

	// Find z speed
	float targetSpeedZ = (m_fTargetZ - pz) * 0.01f;
	float speedDiffZ = targetSpeedZ - m_vecMoveSpeed.z;
	float speedIncZ = CTimer::GetTimeStep() * 0.001f;
	if (m_heliStatus == HELI_STATUS_FLY_AWAY)
		speedIncZ *= 1.5f;
	if (Abs(speedDiffZ) < speedIncZ)
		m_vecMoveSpeed.z = targetSpeedZ;
	else if (speedDiffZ < 0.0f)
		m_vecMoveSpeed.z -= speedIncZ;
	else
		m_vecMoveSpeed.z += speedIncZ * 1.5f;
	pz += m_vecMoveSpeed.z * CTimer::GetTimeStep();

	// Find angular speed
	float targetAngularSpeed;
	m_fAngularSpeed *= Pow(0.995f, CTimer::GetTimeStep());
	if (fTargetDist < 8.0f)
		targetAngularSpeed = 0.0f;
	else {
		float rotationDiff = CGeneral::GetATanOfXY(distX, distY) - m_fRotation;
		while (rotationDiff < -3.14f)
			rotationDiff += 6.28f;
		while (rotationDiff > 3.14f)
			rotationDiff -= 6.28f;
		if (AbsRef(rotationDiff) > 0.4f) {
			if (rotationDiff < 0.0f)
				targetAngularSpeed = -0.02f;
			else
				targetAngularSpeed = 0.02f;
		} else
			targetAngularSpeed = 0.0f;
	}
	float angularSpeedDiff = targetAngularSpeed - m_fAngularSpeed;
	float angularSpeedInc = CTimer::GetTimeStep() * 0.0001f;
	if (AbsRef(angularSpeedDiff) < angularSpeedInc)
		m_fAngularSpeed = targetAngularSpeed;
	else if (angularSpeedDiff < 0.0f)
		m_fAngularSpeed -= angularSpeedInc;
	else
		m_fAngularSpeed += angularSpeedInc;
	m_fRotation += CTimer::GetTimeStep() * m_fAngularSpeed;

	// Set matrix
	up.x = 3.0f * m_vecMoveSpeed.x;
	up.y = 3.0f * m_vecMoveSpeed.y;
	up.z = 1.0f;
	up.Normalise();
	fwd.x = -Cos(m_fRotation);
	fwd.y = -Sin(m_fRotation);
	fwd.z = 0.0f; // not really forward
	right = CrossProduct(up, fwd);
	fwd = CrossProduct(up, right);
	rx = right.x;
	ry = right.y;
	rz = right.z;
	fx = fwd.x;
	fy = fwd.y;
	fz = fwd.z;
	ux = up.x;
	uy = up.y;
	uz = up.z;

	// Search light and shooting
	if (m_heliStatus != HELI_STATUS_FLY_AWAY && m_heliType != HELI_TYPE_CATALINA && !CCullZones::PlayerNoRain()) {
		// Update search light history once every 1000ms
		int timeDiff = CTimer::GetTimeInMilliseconds() - m_nSearchLightTimer;
		while (timeDiff > 1000) {
			for (int32 i = 5; i > 0; i--) {
				m_aSearchLightHistoryX[i] = m_aSearchLightHistoryX[i - 1];
				m_aSearchLightHistoryY[i] = m_aSearchLightHistoryY[i - 1];
			}
			m_aSearchLightHistoryX[0] = FindPlayerCoors().x + FindPlayerSpeed().x * 50.0f * (m_nHeliId + 2);
			m_aSearchLightHistoryY[0] = FindPlayerCoors().y + FindPlayerSpeed().y * 50.0f * (m_nHeliId + 2);

			timeDiff -= 1000;
			m_nSearchLightTimer += 1000;
		}
		float f1 = timeDiff / 1000.0f;
		float f2 = 1.0f - f1;
		m_fSearchLightX = m_aSearchLightHistoryX[m_nHeliId + 1] * f1 + m_aSearchLightHistoryX[m_nHeliId + 2] * f2;
		m_fSearchLightY = m_aSearchLightHistoryY[m_nHeliId + 1] * f1 + m_aSearchLightHistoryY[m_nHeliId + 2] * f2;

		float searchLightDist = Sqrt(SQR(m_fSearchLightX - GetPosition().x) + SQR(m_fSearchLightY - GetPosition().y));
		if (searchLightDist > 60.0f)
			m_fSearchLightIntensity = 0.0f;
		else if (searchLightDist < 40.0f)
			m_fSearchLightIntensity = 1.0f;
		else
			m_fSearchLightIntensity = 1.0f - (searchLightDist - 40.0f) / (60.0f - 40.0f);

		float playerDistSq = SQR(FindPlayerCoors().x - m_fSearchLightX) +
			SQR(FindPlayerCoors().y - m_fSearchLightY); // four calls in the original
		if (m_fSearchLightIntensity < 0.9f || playerDistSq > sq(7.0f))
			m_nShootTimer = CTimer::GetTimeInMilliseconds();
		else {
			uint32 time = CTimer::GetTimeInMilliseconds();
			if (time > m_nPoliceShoutTimer) {
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_PED_HELI_PLAYER_FOUND, 0.0f);
				m_nPoliceShoutTimer = time + 4500 + (CGeneral::GetRandomNumber() & 0xFFF);
			}
		}
		{
			// Shoot
			if (m_heliType == HELI_TYPE_RANDOM) {
				switch (FindPlayerPed()->m_Wanted.m_nWantedLevel) {
				case 0:
				case 1:
				case 2: shootTimeout = 999999; break;
				case 3: shootTimeout = 10000; break;
				case 4: shootTimeout = 5000; break;
				case 5: shootTimeout = 3500; break;
				case 6: shootTimeout = 2000; break;
				}
				if (CCullZones::NoPolice())
					shootTimeout /= 2;
			} else
				shootTimeout = 1500;

			if (!CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_bIgnoredByCops &&
				!CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_bIgnoredByEveryone) {
				// Check if line of sight is clear
				if (CTimer::GetTimeInMilliseconds() > m_nShootTimer + shootTimeout &&
					CTimer::GetPreviousTimeInMilliseconds() <= m_nShootTimer + shootTimeout) {
					if (!CWorld::GetIsLineOfSightClear(
							GetPosition(), FindPlayerCoors(), true, false, false, false, false, false)) {
						m_nShootTimer = CTimer::GetTimeInMilliseconds();
						if (m_heliStatus == HELI_STATUS_HOVER)
							m_heliStatus = HELI_STATUS_HOVER2;
					} else if (m_heliStatus == HELI_STATUS_HOVER2)
						m_heliStatus = HELI_STATUS_HOVER;
				}

				// Shoot!
				if (CTimer::GetTimeInMilliseconds() > m_nShootTimer + shootTimeout &&
					CTimer::GetTimeInMilliseconds() > m_nLastShotTime + 200) {
					CVector shotTarget, direction, shotSource;
					shotTarget = FindPlayerCoors();
					// some inaccuracy
					shotTarget.x += ((CGeneral::GetRandomNumber() & 0xFF) - 128) / 50.0f;
					shotTarget.y += ((CGeneral::GetRandomNumber() & 0xFF) - 128) / 50.0f;
					direction = FindPlayerCoors() - GetPosition();
					direction.Normalise();
					shotTarget += 3.0f * direction;
					shotSource = GetPosition();
					shotSource += 3.0f * direction;
					FireOneInstantHitRound(&shotSource, &shotTarget, 20);
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_WEAPON_SHOT_FIRED, 0.0f);
					m_nLastShotTime = CTimer::GetTimeInMilliseconds();
				}
			} else
				m_nShootTimer = CTimer::GetTimeInMilliseconds();
		}
	} else
		m_fSearchLightIntensity = 0.0f;

	// Process ropes
	for (int32 i = 0; i < 4; i++) {
		if (m_aSwatState[i] == 0)
			continue;

		m_aSwatState[i]--;
		CRopes::RegisterRope((uintptr)this + i, GetMatrix() * FindSwatPositionRelativeToHeli(i), false);
		if (m_aSwatState[i] == 0) {
			CVector speed = Multiply3x3(GetMatrix(), FindSwatPositionRelativeToHeli(i) * 0.05f);
			speed.z = 0.0f;
			CRopes::SetSpeedOfTopNode((uintptr)this + i, speed);
		}
	}

	RemoveAndAdd();
	SetIsInSafePosition(true);
	GetMatrix().UpdateRW();
	UpdateRslNode();
}

void
CHeli::InitHelis()
{
	int32 i;

	NumRandomHelis = 0;
	for (i = 0; i < NUM_HELIS; i++)
		pHelis[i] = nil;
	ScriptHeliOn = false;
	CatalinaHeliOn = false;
	TestForNewRandomHelisTimer = 0;

	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(MI_CHOPPER);
	if (mi && mi->GetModelType() == MITYPE_VEHICLE && mi->m_vehicleType == VEHICLE_TYPE_HELI)
		mi->SetColModel(&gpTempColModels->ms_colModelPed1);
}

void
CHeli::UpdateHelis()
{
	// Spawn new police helis
	int16 numHelisRequired = FindPlayerPed()->m_Wanted.NumOfHelisRequired();
	if (CCullZones::PlayerNoRain() || CGame::currArea != 0)
		numHelisRequired = 0;
	if (CStreaming::HasModelLoaded(MI_CHOPPER) && CTimer::GetTimeInMilliseconds() > TestForNewRandomHelisTimer) {
		// Spawn a police heli
		TestForNewRandomHelisTimer = CTimer::GetTimeInMilliseconds() + 15000;
		if (NumRandomHelis < numHelisRequired) {
			NumRandomHelis++;
			CHeli *heli = GenerateHeli(false);
			heli->m_heliType = HELI_TYPE_RANDOM;
			if (pHelis[HELI_RANDOM0] == nil)
				pHelis[HELI_RANDOM0] = heli;
			else if (pHelis[HELI_RANDOM1] == nil)
				pHelis[HELI_RANDOM1] = heli;
		}
	}

	// Handle script heli
	if (ScriptHeliOn) {
		if (CStreaming::HasModelLoaded(MI_CHOPPER) && pHelis[HELI_SCRIPT] == nil) {
			pHelis[HELI_SCRIPT] = GenerateHeli(false);
			pHelis[HELI_SCRIPT]->m_heliType = HELI_TYPE_SCRIPT;
		} else
			CStreaming::RequestModel(MI_CHOPPER, 0);
	} else {
		if (pHelis[HELI_SCRIPT])
			pHelis[HELI_SCRIPT]->m_heliStatus = HELI_STATUS_FLY_AWAY;
	}

	// Delete helis that we no longer need
	for (int32 i = 0; i < NUM_HELIS; i++)
		if (pHelis[i] && pHelis[i]->m_heliStatus == HELI_STATUS_FLY_AWAY && pHelis[i]->GetPosition().z > 150.0f) {
			CWorld::Remove(pHelis[i]);
			delete pHelis[i];
			pHelis[i] = nil;
			if (i != HELI_SCRIPT && i != HELI_CATALINA)
				NumRandomHelis--;
		}

	// Handle explosions
	for (int32 i = 0; i < NUM_HELIS; i++) {
		if (pHelis[i] && pHelis[i]->m_heliStatus == HELI_STATUS_SHOT_DOWN &&
			CTimer::GetTimeInMilliseconds() > pHelis[i]->m_nExplosionTimer) {
			// Second part of explosion
			{
				static uint8 nFrameGen;

				TheCamera.CamShake(
					0.7f, pHelis[i]->GetPosition().x, pHelis[i]->GetPosition().y, pHelis[i]->GetPosition().z);

				CRGBAValue colors[8];
				colors[0] = CRGBA(0, 0, 0, 255);
				colors[1] = CRGBA(224, 224, 224, 255);
				colors[2] = CRGBA(0, 0, 0, 255);
				colors[3] = CRGBA(0, 0, 0, 255);
				colors[4] = CRGBA(45, 104, 62, 255);
				colors[5] = CRGBA(0, 0, 0, 255);
				colors[6] = CRGBA(0, 0, 0, 255);
				colors[7] = CRGBA(0, 0, 0, 255);

				CVector pos = pHelis[i]->GetPosition();
				CVector dir;
				for (int32 j = 0; j < 40; j++) {
					dir.x = CGeneral::GetRandomNumberInRange(-2.0f, 2.0f);
					dir.y = CGeneral::GetRandomNumberInRange(-2.0f, 2.0f);
					dir.z = CGeneral::GetRandomNumberInRange(0.0f, 2.0f);
					int rotSpeed = CGeneral::GetRandomNumberInRange(10, 30);
					if (CGeneral::GetRandomNumber() & 1)
						rotSpeed = -rotSpeed;
					int f = ++nFrameGen & 3;
					CParticle::AddParticle(PARTICLE_HELI_DEBRIS, pos, dir, nil,
						CGeneral::GetRandomNumberInRange(0.1f, 1.0f), colors[nFrameGen & 7].rgba, rotSpeed, 0, f, 0);
				}

				CExplosion::AddExplosion(nil, nil, EXPLOSION_HELI, pos, 0, true, true, false);

				pHelis[i]->SpawnFlyingComponent(HELI_SKID_LEFT);
				pHelis[i]->SpawnFlyingComponent(HELI_SKID_RIGHT);
				pHelis[i]->SpawnFlyingComponent(HELI_TOPROTOR);
			}

			CDarkel::RegisterCarBlownUpByPlayer(pHelis[i]);
			CWorld::Remove(pHelis[i]);
			delete pHelis[i];
			pHelis[i] = nil;
			if (i != HELI_SCRIPT && i != HELI_CATALINA)
				NumRandomHelis--;
			if (i == HELI_CATALINA)
				CatalinaHasBeenShotDown = true;

			CStats::PeopleKilledByPlayer += 2;
			CStats::PedsKilledOfThisType[PEDTYPE_COP] += 2;
			CWorld::Players[CWorld::PlayerInFocus].m_nMoney += 250;
			CVector pos = CWorld::Players[CWorld::PlayerInFocus].m_pPed->GetPosition();
			CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.RegisterCrime_Immediately(
				CRIME_SHOOT_HELI, pos, i + 19843, false);

			TestForNewRandomHelisTimer = CTimer::GetTimeInMilliseconds() + 50000;
		} else if (pHelis[i] && pHelis[i]->m_heliStatus == HELI_STATUS_SHOT_DOWN &&
			CTimer::GetTimeInMilliseconds() + 7000.0f > pHelis[i]->m_nExplosionTimer) {
			// First part of explosion
			if (CTimer::GetPreviousTimeInMilliseconds() + 7000.0f < pHelis[i]->m_nExplosionTimer) {
				pHelis[i]->SpawnFlyingComponent(HELI_BACKROTOR);
				pHelis[i]->SpawnFlyingComponent(HELI_TAIL);
				pHelis[i]->m_fAngularSpeed *= -2.5f;
				pHelis[i]->bRenderScorched = true;

				TheCamera.CamShake(
					0.4f, pHelis[i]->GetPosition().x, pHelis[i]->GetPosition().y, pHelis[i]->GetPosition().z);

				CVector pos = pHelis[i]->GetPosition() - 2.5f * pHelis[i]->GetForward();
				CExplosion::AddExplosion(nil, nil, EXPLOSION_HELI2, pos, 0, true, true, false);
			} else
				pHelis[i]->m_fAngularSpeed *= fHeliSpinUp;
		}
	}

	// Find police helis to remove
	int16 numHelis = numHelisRequired;
	for (int32 i = 0; i < 2; i++)
		if (pHelis[i] && pHelis[i]->m_heliStatus != HELI_STATUS_FLY_AWAY) {
			if (numHelis > 0)
				numHelis = (int16)(numHelis - 1);
			else
				pHelis[i]->m_heliStatus = HELI_STATUS_FLY_AWAY;
		}

	// Remove all helis if in a tunnel or under water
	if (FindPlayerCoors().z < -2.0f)
		for (int32 i = 0; i < NUM_HELIS; i++)
			if (pHelis[i] && pHelis[i]->m_heliStatus != HELI_STATUS_SHOT_DOWN)
				pHelis[i]->m_heliStatus = HELI_STATUS_FLY_AWAY;
}

CHeli *
GenerateHeli(bool catalina)
{
	CHeli *heli;
	CVector heliPos;
	int32 i;

	if (!catalina) {
		heli = new CHeli(MI_CHOPPER, PERMANENT_VEHICLE);
		heliPos = FindPlayerCoors();
		float angle = (float)(CGeneral::GetRandomNumber() & 0xFF) / 0x100 * 6.28f;
		heliPos.x += 250.0f * Sin(angle);
		heliPos.y += 250.0f * Cos(angle);
		if (heliPos.x < -2000.0f || heliPos.x > 2000.0f || heliPos.y < -2000.0f || heliPos.y > 2000.0f) {
			heliPos = FindPlayerCoors();
			heliPos.x -= 250.0f * Sin(angle);
			heliPos.y -= 250.0f * Cos(angle);
		}
		heliPos.z += 50.0f;
	} else
		heliPos = CVector(-224.0f, 201.0f, 83.0f);
	heli->GetMatrix().SetTranslate(heliPos.x, heliPos.y, heliPos.z);
	if (catalina)
		heli->GetMatrix().SetRotateZOnly(4.71f); // game actually uses 3.14 here

	heli->SetStatus(STATUS_ABANDONED);
	heli->bIsLocked = true;

	int8 id = -1;
	bool found = false;
	while (!found) {
		id++;
		found = true;
		for (int16 i = 0; i < NUM_HELIS; i++)
			if (CHeli::pHelis[i] && CHeli::pHelis[i]->m_nHeliId == id)
				found = false;
	}
	heli->m_nHeliId = id;

	CWorld::Add(heli);

	return heli;
}

bool
CHeli::TestRocketCollision(CVector *rocketPos)
{
	bool hit = false;

	for (int32 i = 0; i < NUM_HELIS; i++) {
		if (pHelis[i] && !pHelis[i]->GetExplosionProof()) {
			CVector dist;
			dist = *rocketPos - pHelis[i]->GetPosition();
			if (dist.MagnitudeSqr() < SQR(8.0f)) {
				bool left = CGeneral::GetRandomNumberInRange(0, 2) == 0;
				pHelis[i]->m_fAngularSpeed = -0.05f + left * 0.1f;
				pHelis[i]->m_heliStatus = HELI_STATUS_SHOT_DOWN;
				pHelis[i]->m_nExplosionTimer = CTimer::GetTimeInMilliseconds() + 10000;
				hit = true;
			}
		}
	}
	return hit;
}

bool
CHeli::TestBulletCollision(CVector *line0, CVector *line1, CVector *bulletPos, int32 damage, uint32 weapon)
{
	bool hit = false;

	for (int32 i = 0; i < NUM_HELIS; i++)
		if (pHelis[i] && !pHelis[i]->bBulletProof) {
			//! GUESS: unused, inferred from the size of the frame
			CVector dist;
			CVector heliPos = pHelis[i]->GetPosition();
			if (CCollision::DistToLine(line0, line1, &heliPos) < 5.0f) {
				// Find bullet position
				float distToHeli = (pHelis[i]->GetPosition() - *line0).Magnitude();
				float length = (*line1 - *line0).Magnitude();
				*bulletPos = *line0 + MaxR(distToHeli - 5.0f, 1.0f) / length * (*line1 - *line0);

				pHelis[i]->m_nBulletDamage += damage;
				debug("Heli Bullets Eaten = %d Number Needed = %d\n", pHelis[i]->m_nBulletDamage,
					pHelis[i]->m_heliType == HELI_TYPE_CATALINA ? 400 : 500);

				if (pHelis[i]->m_heliType == HELI_TYPE_CATALINA && pHelis[i]->m_nBulletDamage > 400 ||
					pHelis[i]->m_heliType != HELI_TYPE_CATALINA && pHelis[i]->m_nBulletDamage > 500) {
					bool left = CGeneral::GetRandomNumberInRange(0, 2) == 0;
					pHelis[i]->m_fAngularSpeed = -0.05f + left * 0.1f;
					pHelis[i]->m_heliStatus = HELI_STATUS_SHOT_DOWN;
					pHelis[i]->m_nExplosionTimer = CTimer::GetTimeInMilliseconds() + 10000;
				}

				hit = true;
			}
		}
	return hit;
}

bool
CHeli::TestSniperCollision(CVector *line0, CVector *line1)
{
	bool hit = false;

	float z, length;
	{
		CVector line = *line1 - *line0;
		z = line.z;
		length = line.Magnitude();
	}
	if (z < 0.5f * length) {
		for (int32 i = 0; i < NUM_HELIS; i++) {
			if (pHelis[i] && !pHelis[i]->bBulletProof) {
				CVector pilotPos = pHelis[i]->GetMatrix() * CVector(-0.43f, 1.49f, 1.5f);
				if (CCollision::DistToLine(line0, line1, &pilotPos) < 0.8f) {
					bool left = CGeneral::GetRandomOneInTwo();
					pHelis[i]->m_fAngularSpeed = -0.05f + left * 0.1f;
					pHelis[i]->m_heliStatus = HELI_STATUS_SHOT_DOWN;
					pHelis[i]->m_nExplosionTimer = CTimer::GetTimeInMilliseconds() + 9999999;
					pHelis[i]->m_numSwat = 0;

					hit = true;
				}
			}
		}
	}
	return hit;
}

void
CHeli::SpecialHeliPreRender()
{
	int32 i;
	for (i = 0; i < NUM_HELIS; i++)
		if (pHelis[i])
			pHelis[i]->PreRenderAlways();
}

RslObject *
GetHeliElementObjectCB(RslObject *object, void *data)
{
	RslElement *element = (RslElement *)object;
	if (RslElementGetFlags(element) & 4)
		*(RslElement **)data = element;
	return object;
}

CObject *
CHeli::SpawnFlyingComponent(int32 component)
{
	RslElement *element;
	RslNode *frame;
	RslMatrix *matrix;
	CObject *obj;

	if (m_aHeliNodes[component]) {
		element = nil;
		RslElement **pElement = &element;
		RslNodeForAllObjects(m_aHeliNodes[component], GetHeliElementObjectCB, pElement);
		if (element == nil)
			return nil;

		obj = new CObject;
		if (obj == nil)
			return nil;

		obj->SetModelIndexNoCreate(MI_CAR_WHEEL);
		// object needs base model
		obj->RefModelInfo(GetModelIndex());

		// create new atomic
		matrix = RslNodeGetLTM(m_aHeliNodes[component]);
		frame = RslNodeCreate();
		element = RslElementDuplicate(element);
		*RslNodeGetMatrix(frame) = *matrix;
		RslElementSetNode(element, frame);
		CVisibilityComponents::SetElementRenderCallback(element, nil);
		CStreaming::RegisterInstance(element, nil);
		obj->AttachToRslObject((RslObject *)element);
		obj->bDontStream = true;

		// init object
		obj->m_fMass = 10.0f;
		obj->m_fTurnMass = 25.0f;
		obj->m_fAirResistance = 0.99f;
		obj->m_fElasticity = 0.1f;
		obj->m_fBuoyancy = obj->m_fMass * GRAVITY / 0.75f;
		obj->ObjectCreatedBy = TEMP_OBJECT;
		obj->SetIsStatic(false);
		obj->bIsPickup = false;

		// life time
		CObject::nNoTempObjects++;
		if (component == HELI_TOPROTOR)
			obj->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 1000;
		else
			obj->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 3000;

		obj->m_vecMoveSpeed = m_vecMoveSpeed;
		if (GetUp().z > 0.0f)
			obj->m_vecMoveSpeed.z = 0.3f;
		else
			obj->m_vecMoveSpeed.z = 0.0f;

		obj->m_vecTurnSpeed = m_vecTurnSpeed * 2.0f;

		if (component == HELI_BACKROTOR)
			obj->m_vecTurnSpeed.x = 0.5f;
		else if (component == HELI_TOPKNOT || component == HELI_TOPROTOR)
			obj->m_vecTurnSpeed.z = 0.5f;
		else
			obj->m_vecTurnSpeed.y = 0.5f;

		obj->bRenderScorched = true;

		CWorld::Add(obj);

		element = nil;
		RslNodeForAllObjects(m_aHeliNodes[component], GetHeliElementObjectCB, pElement);
		if (element)
			RslElementSetFlags(element, 0);

		return obj;
	}
	return nil;
}

bool
CHeli::SendDownSwat()
{
	if (m_numSwat == 0)
		return false;
	if (!CStreaming::HasModelLoaded(MI_SWAT))
		return false;
	if (CGeneral::GetRandomNumber() & 0x7F)
		return false;
	if ((GetPosition() - FindPlayerCoors()).Magnitude() > 50.0f)
		return false;
	if (m_vecMoveSpeed.Magnitude() > 0.1f)
		return false;

	CVector pos;

	CMatrix mat(GetMatrix());
	pos = Multiply3x3(mat, FindSwatPositionRelativeToHeli(m_numSwat - 1));
	pos += GetPosition();

	float waterLevel;

	float groundZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, nil);
	if (Abs(FindPlayerCoors().z - groundZ) < 2.5f) {
		if (CRopes::RegisterRope((uintptr)this + m_numSwat - 1, pos, false)) {
			CCopPed *swat = (CCopPed *)CPopulation::AddPed(PEDTYPE_COP, 3, pos, 0, true);
			swat->SetUsesCollision(false);
			swat->SetUsesCollision(true);
			swat->m_pRopeEntity = this;
			RegisterReference(&swat->m_pRopeEntity);
			swat->m_nRopeID = (uintptr)this + m_numSwat - 1;
			m_numSwat--;
			m_aSwatState[m_numSwat] = 255;
			CAnimManager::BlendAnimation((RslElementGroup *)swat->m_rslObject, ASSOCGRP_STD, ANIM_STD_ABSEIL, 4.0f);
			return true;
		}
	}
	return false;
}

CVector
CHeli::FindSwatPositionRelativeToHeli(int32 n)
{
	switch (n) {
	case 3: return CVector(1.2f, 1.0f, -0.5f);
	case 2: return CVector(-1.2f, 1.0f, -0.5f);
	case 1: return CVector(1.2f, -1.0f, -0.5f);
	case 0: return CVector(-1.2f, -1.0f, -0.5f);
	default: return CVector(0.0f, 0.0f, 0.0f);
	}
}

void
CHeli::StartCatalinaFlyBy()
{
	CatalinaHeliOn = true;
	CatalinaHasBeenShotDown = false;
}

void
CHeli::RemoveCatalinaHeli()
{
	CatalinaHeliOn = false;
	if (pHelis[HELI_CATALINA]) {
		CWorld::Remove(pHelis[HELI_CATALINA]);
		delete pHelis[HELI_CATALINA];
		pHelis[HELI_CATALINA] = nil;
	}
}

CHeli *
CHeli::FindPointerToCatalinasHeli()
{
	return pHelis[HELI_CATALINA];
}
void
CHeli::CatalinaTakeOff()
{
	pHelis[HELI_CATALINA]->m_pathState = 8;
}
void
CHeli::MakeCatalinaHeliFlyAway()
{
	pHelis[HELI_CATALINA]->m_pathState = 12;
}
bool
CHeli::HasCatalinaBeenShotDown()
{
	return CatalinaHasBeenShotDown;
}

void
CHeli::ActivateHeli(bool activate)
{
	ScriptHeliOn = activate;
}
