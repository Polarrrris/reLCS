// WaterCannon.cpp: CWaterCannons, and CAutomobile::FireTruckControl, which stands here in the original.
// Functions in address order (0x2CD250 ... 0x2CECA4).
#include "vehicle.h"
#include "watercannon.h"
#include "ped.h"
#include "pad.h"
#include "camera.h"
#include "timer.h"
#include "general.h"
#include "fire.h"
#include "render.h"
#include "particle.h"
#include "pools.h"

#define WATERCANNONVERTS 4
#define WATERCANNONINDEXES 12
#define WATERCANNON_GRAVITY 0.009f
#define WATERCANNON_LIFETIME 150

extern RslRaster *gpFireHoseRaster;

cVertex3D WaterCannonVertices[WATERCANNONVERTS];
uint16 WaterCannonIndexList[WATERCANNONINDEXES];
CWaterCannon CWaterCannons::aCannons[NUM_WATERCANNONS];

float fFireTruckMaxUD = 0.3f; // names ours
float fFireTruckMinUD = -0.06f;
float fFireTruckCamOffsetUD = DEGTORAD(15.0f);
float fFireTruckSpeedLR = 0.05f;
float fFireTruckSpeedUD = 0.02f;

void
CWaterCannon::Init()
{
	m_nId = 0;
	m_nCur = 0;
	m_nTimeCreated = CTimer::GetTimeInMilliseconds();

	for (int32 i = 0; i < NUM_SEGMENTPOINTS; i++)
		m_abUsed[i] = false;

	WaterCannonIndexList[0] = 0;
	WaterCannonIndexList[1] = 1;
	WaterCannonIndexList[2] = 2;

	WaterCannonIndexList[3] = 1;
	WaterCannonIndexList[4] = 3;
	WaterCannonIndexList[5] = 2;

	WaterCannonIndexList[6] = 0;
	WaterCannonIndexList[7] = 2;
	WaterCannonIndexList[8] = 1;

	WaterCannonIndexList[9] = 1;
	WaterCannonIndexList[10] = 2;
	WaterCannonIndexList[11] = 3;

	WaterCannonVertices[0].SetUV(0.0f, 0.0f);
	WaterCannonVertices[1].SetUV(1.0f, 0.0f);
	WaterCannonVertices[2].SetUV(0.0f, 0.0f);
	WaterCannonVertices[3].SetUV(1.0f, 0.0f);
}

void
CWaterCannon::Update_OncePerFrame(int16 index)
{
	if (CTimer::GetTimeInMilliseconds() > m_nTimeCreated + WATERCANNON_LIFETIME) {
		m_nCur = (m_nCur + 1) % NUM_SEGMENTPOINTS;
		m_abUsed[m_nCur] = false;
	}

	for (int16 i = 0; i < NUM_SEGMENTPOINTS; i++)
		if (m_abUsed[i]) {
			m_avecVelocity[i].z -= WATERCANNON_GRAVITY * CTimer::GetTimeStep();
			m_avecPos[i] += m_avecVelocity[i] * CTimer::GetTimeStep();
		}

	for (int16 i = 0; i < NUM_SEGMENTPOINTS; i++)
		if (m_abUsed[i] && gFireManager.ExtinguishPointWithWater(m_avecPos[i], 4.0f))
			i = NUM_SEGMENTPOINTS;

	if (((CTimer::GetFrameCounter() + index) & 3) == 0)
		PushPeds();

	// free if unused
	for (int16 i = 0; i < NUM_SEGMENTPOINTS; i++)
		if (m_abUsed[i])
			return;
	m_nId = 0;
}

void
CWaterCannon::Update_NewInput(CVector *pos, CVector *dir)
{
	m_avecPos[m_nCur] = *pos;
	m_avecVelocity[m_nCur] = *dir;
	m_abUsed[m_nCur] = true;
}

void
CWaterCannon::Render()
{
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpFireHoseRaster);

	// the texture runs along the jet
	static float uOffset = 0.0f; // name ours
	uOffset += CTimer::GetTimeStepInSeconds() * 6.0f;
	while (uOffset >= 1.0f)
		uOffset -= 1.0f;
	WaterCannonVertices[0].SetUV(-uOffset, 0.0f);
	WaterCannonVertices[1].SetUV(-uOffset, 1.0f);
	WaterCannonVertices[2].SetUV(1.0f - uOffset, 0.0f);
	WaterCannonVertices[3].SetUV(1.0f - uOffset, 1.0f);

	int16 pointA = m_nCur % NUM_SEGMENTPOINTS;
	int16 pointB = pointA - 1;
	int16 pointBefore = pointA;
	if (pointB < 0)
		pointB += NUM_SEGMENTPOINTS; // name ours
	bool bInit = false;
	CVector norm;

	for (int16 i = 0; i < NUM_SEGMENTPOINTS - 1;) {
		if (m_abUsed[pointA] && m_abUsed[pointB]) {
			// the jet fades in where it begins
			bool bStart = false;
			if (i == 0 || !m_abUsed[pointBefore])
				bStart = true;

			if (!bInit) {
				bInit = true;
				CVector dir;
				dir = m_avecPos[pointB] - m_avecPos[pointA];
				norm = CrossProduct(dir, TheCamera.GetForward());
				norm *= 0.05f / norm.Magnitude();
			}

			int16 r = 255, g = 255, b = 255;
			int16 alpha = (1.0f - (i * (1.0f / 256.0f)) * i) * 255.0f;
			float thickness = i + 1.0f;

			WaterCannonVertices[0].SetRGBA(GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), bStart ? 0 : GS_COLOUR(alpha));
			WaterCannonVertices[0].SetPos(m_avecPos[pointA].x - thickness * norm.x,
				m_avecPos[pointA].y - thickness * norm.y, m_avecPos[pointA].z - thickness * norm.z);

			WaterCannonVertices[1].SetRGBA(GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), bStart ? 0 : GS_COLOUR(alpha));
			WaterCannonVertices[1].SetPos(m_avecPos[pointA].x + thickness * norm.x,
				m_avecPos[pointA].y + thickness * norm.y, m_avecPos[pointA].z + thickness * norm.z);

			thickness = (i + 1) + 1.0f;

			WaterCannonVertices[2].SetRGBA(GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(alpha));
			WaterCannonVertices[2].SetPos(m_avecPos[pointB].x - thickness * norm.x,
				m_avecPos[pointB].y - thickness * norm.y, m_avecPos[pointB].z - thickness * norm.z);

			WaterCannonVertices[3].SetRGBA(GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(alpha));
			WaterCannonVertices[3].SetPos(m_avecPos[pointB].x + thickness * norm.x,
				m_avecPos[pointB].y + thickness * norm.y, m_avecPos[pointB].z + thickness * norm.z);

			if (Draw3DBegin(WaterCannonVertices, WATERCANNONVERTS, nil, 1)) {
				Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, WaterCannonIndexList, WATERCANNONINDEXES);
				Draw3DEnd();
			}
		}

		pointBefore = pointA;
		i++;
		pointA = pointB;
		pointB = pointA - 1;
		if (pointB < 0)
			pointB += NUM_SEGMENTPOINTS;
	}

	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)FALSE);
}

void
CWaterCannon::PushPeds()
{
	int32 i;
	float minx = 10000.0f;
	float maxx = -10000.0f;
	float miny = 10000.0f;
	float maxy = -10000.0f;
	float minz = 10000.0f;
	float maxz = -10000.0f;

	for (i = 0; i < NUM_SEGMENTPOINTS; i++)
		if (m_abUsed[i]) {
			minx = Min(minx, m_avecPos[i].x);
			maxx = Max(maxx, m_avecPos[i].x);
			miny = Min(miny, m_avecPos[i].y);
			maxy = Max(maxy, m_avecPos[i].y);
			minz = Min(minz, m_avecPos[i].z);
			maxz = Max(maxz, m_avecPos[i].z);
		}

	CPedPool *pool = CPools::GetPedPool();
	i = pool->GetSize();
	while (i--) {
		CPed *ped = pool->GetSlot(i);
		if (ped && ped->GetPosition().x > minx && ped->GetPosition().x < maxx && ped->GetPosition().y > miny &&
			ped->GetPosition().y < maxy && ped->GetPosition().z > minz && ped->GetPosition().z < maxz)
			for (int32 j = 0; j < NUM_SEGMENTPOINTS; j++)
				if (m_abUsed[j] &&
					SQR(m_avecPos[j].x - ped->GetPosition().x) + SQR(m_avecPos[j].y - ped->GetPosition().y) +
							SQR(m_avecPos[j].z - ped->GetPosition().z) <
						5.0f) {
					int32 localDir = ped->GetLocalDirection(CVector2D(1.0f, 0.0f));

					ped->bIsStanding = false;
					ped->ApplyMoveForce(CVector(0.0f, 0.0f, 2.0f * CTimer::GetTimeStep()));

					ped->m_vecMoveSpeed.x = (ped->m_vecMoveSpeed.x + 0.6f * m_avecVelocity[j].x) * 0.5f;
					ped->m_vecMoveSpeed.y = (ped->m_vecMoveSpeed.y + 0.6f * m_avecVelocity[j].y) * 0.5f;

					float pedSpeed2D = ped->m_vecMoveSpeed.Magnitude2D();
					if (pedSpeed2D > 0.2f) {
						ped->m_vecMoveSpeed.x *= 0.2f / pedSpeed2D;
						ped->m_vecMoveSpeed.y *= 0.2f / pedSpeed2D;
					}
					ped->SetFall(2000, (AnimationId)(localDir + ANIM_STD_HIGHIMPACT_FRONT), false);
					CParticle::AddParticle(
						PARTICLE_STEAM_NY_SLOWMOTION, ped->GetPosition(), ped->m_vecMoveSpeed * 0.3f, nil, 0.5f);
					CParticle::AddParticle(PARTICLE_CAR_SPLASH, ped->GetPosition(),
						ped->m_vecMoveSpeed * -0.3f + CVector(0.0f, 0.0f, 0.5f), nil, 0.5f,
						CGeneral::GetRandomNumberInRange(0.0f, 10.0f), CGeneral::GetRandomNumberInRange(0.0f, 90.0f),
						1);
					j = NUM_SEGMENTPOINTS;
				}
	}
}

void
CWaterCannons::Init()
{
	for (int16 i = 0; i < NUM_WATERCANNONS; i++)
		aCannons[i].Init();
}

void
CWaterCannons::UpdateOne(uint32 id, CVector *pos, CVector *dir)
{
	// find the one by id
	int16 n = 0;
	while (n < NUM_WATERCANNONS && aCannons[n].m_nId != id)
		n++;
	if (n < NUM_WATERCANNONS) {
		aCannons[n].Update_NewInput(pos, dir);
		return;
	}

	// if no luck then find a free one
	n = 0;
	while (n < NUM_WATERCANNONS && aCannons[n].m_nId != 0)
		n++;
	if (n < NUM_WATERCANNONS) {
		aCannons[n].Init();
		aCannons[n].m_nId = id;
		aCannons[n].Update_NewInput(pos, dir);
	}
}

void
CWaterCannons::Update()
{
	for (int16 i = 0; i < NUM_WATERCANNONS; i++)
		if (aCannons[i].m_nId != 0)
			aCannons[i].Update_OncePerFrame(i);
}

void
CWaterCannons::Render()
{
	for (int16 i = 0; i < NUM_WATERCANNONS; i++)
		if (aCannons[i].m_nId != 0)
			aCannons[i].Render();
}

void
CAutomobile::FireTruckControl()
{
	if (this == FindPlayerVehicle()) {
		if (CPad::GetPad(0)->GetCarGunFired()) {
			if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_CAM_ON_A_STRING) {
				// aim where the camera looks
				CVector dir = TheCamera.Cams[TheCamera.ActiveCam].Front;
				dir = Multiply3x3(dir, GetMatrix());
				float targetLR = Atan2(-dir.x, dir.y);
				float targetUD = Atan2(dir.z, dir.Magnitude2D());
				targetUD += fFireTruckCamOffsetUD;
				if (targetLR > m_fCarGunLR + PI)
					targetLR -= TWOPI;
				else if (targetLR < m_fCarGunLR - PI)
					targetLR += TWOPI;

				{
					float diff = targetLR - m_fCarGunLR;
					if (diff > fFireTruckSpeedLR * CTimer::GetTimeStep())
						m_fCarGunLR += fFireTruckSpeedLR * CTimer::GetTimeStep();
					else if (diff < -fFireTruckSpeedLR * CTimer::GetTimeStep())
						m_fCarGunLR -= fFireTruckSpeedLR * CTimer::GetTimeStep();
					else
						m_fCarGunLR = targetLR;
					diff = targetUD - m_fCarGunUD;
					if (diff > fFireTruckSpeedUD * CTimer::GetTimeStep())
						m_fCarGunUD += fFireTruckSpeedUD * CTimer::GetTimeStep();
					else if (diff < -fFireTruckSpeedUD * CTimer::GetTimeStep())
						m_fCarGunUD -= fFireTruckSpeedUD * CTimer::GetTimeStep();
					else
						m_fCarGunUD = targetUD;
				}
			} else {
				m_fCarGunLR -=
					fFireTruckSpeedLR * CTimer::GetTimeStep() * CPad::GetPad(0)->GetCarGunLeftRight(false) / 128.0f;
				m_fCarGunUD += fFireTruckSpeedUD * CTimer::GetTimeStep() * CPad::GetPad(0)->GetCarGunUpDown() / 128.0f;
			}
			if (m_fCarGunLR < -PI)
				m_fCarGunLR += TWOPI;
			else if (m_fCarGunLR > PI)
				m_fCarGunLR -= TWOPI;
			float minUD = fFireTruckMinUD;
			float maxUD = fFireTruckMaxUD;
			if (m_fCarGunUD < minUD)
				m_fCarGunUD = minUD;
			else if (m_fCarGunUD > maxUD)
				m_fCarGunUD = maxUD;

			CVector cannonPos, worldPos, worldDir;
			cannonPos = CVector(0.0f, 1.05f, 2.02f);
			CVector barrel(0.0f, 0.75f, 0.0f);
			CMatrix mat;
			mat.SetUnity();
			mat.SetRotateZ(m_fCarGunLR);
			barrel = mat * barrel;
			cannonPos += barrel;
			worldPos = GetMatrix() * cannonPos;
			cannonPos =
				CVector(-Sin(m_fCarGunLR) * Cos(m_fCarGunUD), Cos(m_fCarGunLR) * Cos(m_fCarGunUD), Sin(m_fCarGunUD));
			worldDir = Multiply3x3(GetMatrix(), cannonPos); // now the direction
			worldDir.z += (CGeneral::GetRandomNumber() & 0xF) / 1000.0f;
			CWaterCannons::UpdateOne((uintptr)this, &worldPos, &worldDir);
		}
	} else if (GetStatus() == STATUS_PHYSICS) {
		CFire *fire = gFireManager.FindFurthestFire_NeverMindFireMen(GetPosition(), 10.0f, 35.0f);
		if (fire) {
			// Target cannon onto fire
			float targetAngle =
				CGeneral::GetATanOfXY(fire->m_vecPos.x - GetPosition().x, fire->m_vecPos.y - GetPosition().y);
			float fwdAngle = CGeneral::GetATanOfXY(GetForward().x, GetForward().y);
			float targetCannonAngle = fwdAngle - targetAngle;
			float cannonDelta = CGeneral::LimitRadianAngle(targetCannonAngle - m_fCarGunLR);
			float angleDelta = CTimer::GetTimeStep() * 0.01f;
			if (Abs(cannonDelta) < angleDelta)
				m_fCarGunLR = targetCannonAngle;
			else if (cannonDelta > 0.0f)
				m_fCarGunLR += angleDelta;
			else
				m_fCarGunLR -= angleDelta;

			// Go up and down a bit
			float upDown = Sin((float)(CTimer::GetTimeInMilliseconds() & 0xFFF) * (6.28f / 0x1000));
			m_fCarGunUD = 0.2f + 0.2f * upDown;

			// Spray water every once in a while
			if ((CTimer::GetTimeInMilliseconds() >> 10) & 3) {
				CVector cannonPos, worldPos, worldDir;
				cannonPos = CVector(0.0f, 1.05f, 2.02f);
				CVector barrel(0.0f, 0.75f, 0.0f);
				CMatrix mat;
				mat.SetUnity();
				mat.SetRotateZ(m_fCarGunLR);
				barrel = mat * barrel;
				cannonPos += barrel;
				worldPos = GetMatrix() * cannonPos;
				cannonPos = CVector(
					-Sin(m_fCarGunLR) * Cos(m_fCarGunUD), Cos(m_fCarGunLR) * Cos(m_fCarGunUD), Sin(m_fCarGunUD));
				worldDir = Multiply3x3(GetMatrix(), cannonPos); // now the direction
				worldDir.z += (CGeneral::GetRandomNumber() & 0xF) / 1000.0f;
				// the call of CWaterCannons::UpdateOne is missing here in the original
			}
		}
	}

	if (m_aCarNodes[CAR_BUMP_REAR]) {
		CMatrix mat;
		mat.Attach(RslNodeGetMatrix(m_aCarNodes[CAR_BUMP_REAR]), false);
		CVector pos = mat.GetPosition();
		mat.SetRotateZ(m_fCarGunLR);
		mat.Translate(pos);
		mat.UpdateRW();
	}
}
