// Rubbish.cpp: leaves and newspapers on the ground
#include "types.h"
#include "camera.h"
#include "general.h"
#include "main.h"
#include "modelinfo.h"
#include "render.h"
#include "stats.h"
#include "texlist.h"
#include "timecycle.h"
#include "timer.h"
#include "vehicle.h"
#include "weather.h"
#include "world.h"
#include "ZoneCull.h"
#include "rubbish.h"

#define RUBBISH_MAX_DIST (18.0f)
#define RUBBISH_FADE_DIST (16.5f)

RslTexture *gpRubbishTexture[4];
uint16 RubbishIndexList[6];
bool CRubbish::bRubbishInvisible;
int32 CRubbish::RubbishVisibility;
COneSheet CRubbish::aSheets[NUM_RUBBISH_SHEETS];
COneSheet CRubbish::StartEmptyList;
COneSheet CRubbish::EndEmptyList;
COneSheet CRubbish::StartStaticsList;
COneSheet CRubbish::EndStaticsList;
COneSheet CRubbish::StartMoversList;
COneSheet CRubbish::EndMoversList;

static struct {
	float xy[17], z[17];
} aAnimations[3] = {
	// factors for 16 steps
	{ { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f } },

	// normal movement
	{ { 0.0f, 0.05f, 0.12f, 0.25f, 0.42f, 0.57f, 0.68f, 0.8f, 0.86f, 0.9f, 0.93f, 0.95f, 0.96f, 0.97f, 0.98f, 0.99f,
		  1.0f },
		{ 0.15f, 0.35f, 0.6f, 0.9f, 1.2f, 1.25f, 1.3f, 1.2f, 1.1f, 0.95f, 0.8f, 0.6f, 0.45f, 0.3f, 0.2f, 0.1f, 0.0f } },

	// stirred up by a fast vehicle
	{ { 0.0f, 0.05f, 0.12f, 0.25f, 0.42f, 0.57f, 0.68f, 0.8f, 0.95f, 1.1f, 1.15f, 1.18f, 1.15f, 1.1f, 1.05f, 1.03f,
		  1.0f },
		{ 0.15f, 0.35f, 0.6f, 0.9f, 1.2f, 1.25f, 1.3f, 1.2f, 1.1f, 0.95f, 0.8f, 0.6f, 0.45f, 0.3f, 0.2f, 0.1f, 0.0f } },
};

void
CRubbish::Init()
{
	for (int16 i = 0; i < NUM_RUBBISH_SHEETS; i++) {
		aSheets[i].m_state = 0;
		if (i < NUM_RUBBISH_SHEETS - 1)
			aSheets[i].m_next = &aSheets[i + 1];
		else
			aSheets[i].m_next = &EndEmptyList;
		if (i > 0)
			aSheets[i].m_prev = &aSheets[i - 1];
		else
			aSheets[i].m_prev = &StartEmptyList;
	}

	StartEmptyList.m_next = &aSheets[0];
	StartEmptyList.m_prev = nil;
	EndEmptyList.m_next = nil;
	EndEmptyList.m_prev = &aSheets[NUM_RUBBISH_SHEETS - 1];

	StartStaticsList.m_next = &EndStaticsList;
	StartStaticsList.m_prev = nil;
	EndStaticsList.m_next = nil;
	EndStaticsList.m_prev = &StartStaticsList;

	StartMoversList.m_next = &EndMoversList;
	StartMoversList.m_prev = nil;
	EndMoversList.m_next = nil;
	EndMoversList.m_prev = &StartMoversList;

	RubbishIndexList[0] = 0;
	RubbishIndexList[1] = 1;
	RubbishIndexList[2] = 2;
	RubbishIndexList[3] = 1;
	RubbishIndexList[4] = 3;
	RubbishIndexList[5] = 2;

	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("particle"));
	gpRubbishTexture[0] = RslTextureRead("gameleaf01_64", nil);
	gpRubbishTexture[1] = RslTextureRead("gameleaf02_64", nil);
	gpRubbishTexture[2] = RslTextureRead("newspaper01_64", nil);
	gpRubbishTexture[3] = RslTextureRead("newspaper02_64", nil);
	CTexListStore::PopCurrentTexList();
	RubbishVisibility = 255;
	bRubbishInvisible = false;
}

void
CRubbish::Update()
{
	bool foundGround;
	int16 i;

	if (bRubbishInvisible)
		RubbishVisibility = Max(0, RubbishVisibility - 5);
	else
		RubbishVisibility = Min(255, RubbishVisibility + 5);

	if (RubbishVisibility == 0)
		return;

	// a new sheet
	COneSheet *sheet = StartEmptyList.m_next;
	if (sheet != &EndEmptyList) {
		float spawnDist;
		float spawnAngle;

		spawnDist = (CGeneral::GetRandomNumber() & 0xFF) / 255.0f + RUBBISH_MAX_DIST;
		i = CGeneral::GetRandomNumber();
		if (i & 1)
			spawnAngle = (CGeneral::GetRandomNumber() & 0xFF) / 256.0f * 6.28f;
		else
			spawnAngle = TheCamera.Orientation + ((i & 0xFF) - 128) / 160.0f;
		sheet->m_basePos.x = TheCamera.GetPosition().x + spawnDist * Sin(spawnAngle);
		sheet->m_basePos.y = TheCamera.GetPosition().y + spawnDist * Cos(spawnAngle);
		sheet->m_basePos.z = CWorld::FindGroundZFor3DCoord(
								 sheet->m_basePos.x, sheet->m_basePos.y, TheCamera.GetPosition().z, &foundGround) +
			0.1f;
		if (foundGround) {
			sheet->m_angle = (CGeneral::GetRandomNumber() & 0xFF) / 256.0f * 6.28f;
			sheet->m_state = 1;
			CVector coors = sheet->m_basePos;
			if (CCullZones::FindAttributesForCoors(coors, nil) & ATTRZONE_NORAIN)
				sheet->m_isVisible = false;
			else
				sheet->m_isVisible = true;
			sheet->RemoveFromList();
			sheet->AddToList(&StartStaticsList);
		}
	}

	// the sheets that move
	sheet = StartMoversList.m_next;
	while (sheet != &EndMoversList) {
		uint32 currentTime = CTimer::GetTimeInMilliseconds() - sheet->m_moveStart;
		if (currentTime >= sheet->m_moveDuration) {
			// back to the static ones
			sheet->m_basePos.x += sheet->m_xDist;
			sheet->m_basePos.y += sheet->m_yDist;
			sheet->m_basePos.z = sheet->m_targetZ;
			sheet->m_state = 1;
			sheet->m_isVisible = sheet->m_targetIsVisible;

			COneSheet *next = sheet->m_next;
			sheet->RemoveFromList();
			sheet->AddToList(&StartStaticsList);
			sheet = next;
		} else {
			int16 step = 16 * currentTime / sheet->m_moveDuration; // 16 steps
			uint32 stepTime = sheet->m_moveDuration / 16;
			float s = (float)(currentTime - step * stepTime) / (int32)stepTime; // position in the step
			float t = (float)currentTime / sheet->m_moveDuration; // position in the whole movement
			float fxy = aAnimations[sheet->m_animationType].xy[step] * (1.0f - s) +
				aAnimations[sheet->m_animationType].xy[step + 1] * s;
			sheet->m_animatedPos.x = sheet->m_basePos.x + sheet->m_xDist * fxy;
			sheet->m_animatedPos.y = sheet->m_basePos.y + sheet->m_yDist * fxy;
			sheet->m_animatedPos.z = (1.0f - t) * sheet->m_basePos.z + t * sheet->m_targetZ +
				(aAnimations[sheet->m_animationType].z[step] * (1.0f - s) +
					aAnimations[sheet->m_animationType].z[step + 1] * s) *
					sheet->m_animHeight;
			sheet->m_angle += CTimer::GetTimeStep() * 0.04f;
			if (sheet->m_angle > 6.28f)
				sheet->m_angle -= 6.28f;
			sheet = sheet->m_next;
		}
	}

	// the wind stirs one up
	int32 freq;
	if (CWeather::Wind < 0.1f)
		freq = 31;
	else if (CWeather::Wind < 0.4f)
		freq = 7;
	else if (CWeather::Wind < 0.7f)
		freq = 1;
	else
		freq = 0;
	if ((CTimer::m_FrameCounter & freq) == 0) {
		i = CGeneral::GetRandomNumber() % NUM_RUBBISH_SHEETS;
		if (aSheets[i].m_state == 1) {
			aSheets[i].m_moveStart = CTimer::GetTimeInMilliseconds();
			aSheets[i].m_moveDuration = CWeather::Wind * 1500.0f + 1000.0f;
			aSheets[i].m_animHeight = 0.2f;
			aSheets[i].m_xDist = 3.0f * CWeather::Wind;
			aSheets[i].m_yDist = 3.0f * CWeather::Wind;
			aSheets[i].m_targetZ =
				CWorld::FindGroundZFor3DCoord(aSheets[i].m_basePos.x + aSheets[i].m_xDist,
					aSheets[i].m_basePos.y + aSheets[i].m_yDist, aSheets[i].m_basePos.z + 3.0f, &foundGround) +
				0.1f;
			CVector coors(aSheets[i].m_basePos.x + aSheets[i].m_xDist, aSheets[i].m_basePos.y + aSheets[i].m_yDist,
				aSheets[i].m_targetZ);
			if (CCullZones::FindAttributesForCoors(coors, nil) & ATTRZONE_NORAIN)
				aSheets[i].m_targetIsVisible = false;
			else
				aSheets[i].m_targetIsVisible = true;
			if (foundGround) {
				aSheets[i].m_state = 2;
				aSheets[i].m_animationType = 1;
				aSheets[i].RemoveFromList();
				aSheets[i].AddToList(&StartMoversList);
			}
		}
	}

	// sheets that are too far away
	int16 part = CTimer::m_FrameCounter & (NUM_RUBBISH_SHEETS / 2 - 1);
	for (int16 i = part * 2; i < (part + 1) * 2; i++) {
		if (aSheets[i].m_state == 1 &&
			SQR(aSheets[i].m_basePos.x - TheCamera.GetPosition().x) +
					SQR(aSheets[i].m_basePos.y - TheCamera.GetPosition().y) >
				SQR(RUBBISH_MAX_DIST + 1.0f)) {
			aSheets[i].m_state = 0;
			aSheets[i].RemoveFromList();
			aSheets[i].AddToList(&StartEmptyList);
		}
	}
}

void
CRubbish::Render()
{
	DefinedState();
	if (RubbishVisibility == 0)
		return;
	if (pTimeCycle->m_ExtraColourInter > 0.0f)
		return;

	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)true);

	for (int16 type = 0; type < 4; type++) {
		if (type < 3 || CStats::PamphletMissionPassed)
			RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpRubbishTexture[type]));

		TempBufferIndicesStored = 0;
		TempBufferVerticesStored = 0;

		for (int16 i = type * NUM_RUBBISH_SHEETS / 4; i < (type + 1) * NUM_RUBBISH_SHEETS / 4; i++) {
			COneSheet *sheet = &aSheets[i];
			if (sheet->m_state == 0)
				continue;

			uint32 alpha = 100;
			float posX, posY, posZ;
			if (sheet->m_state == 1) {
				posX = sheet->m_basePos.x;
				posY = sheet->m_basePos.y;
				posZ = sheet->m_basePos.z;
				if (!sheet->m_isVisible)
					alpha = 0;
			} else {
				posX = sheet->m_animatedPos.x;
				posY = sheet->m_animatedPos.y;
				posZ = sheet->m_animatedPos.z;
				if (!sheet->m_isVisible || !sheet->m_targetIsVisible) {
					float t = (float)(CTimer::GetTimeInMilliseconds() - sheet->m_moveStart) / sheet->m_moveDuration;
					float f = 0.0f;
					if (sheet->m_isVisible)
						f = 1.0f - t;
					if (sheet->m_targetIsVisible)
						f += t;
					alpha = alpha * f;
				}
			}

			float camDist = Sqrt(SQR(posX - TheCamera.GetPosition().x) + SQR(posY - TheCamera.GetPosition().y));
			if (camDist < RUBBISH_MAX_DIST) {
				if (camDist < RUBBISH_FADE_DIST)
					alpha = alpha;
				else
					alpha = alpha - alpha * (camDist - RUBBISH_FADE_DIST) / (RUBBISH_MAX_DIST - RUBBISH_FADE_DIST);
				alpha = alpha * RubbishVisibility / 256;

				float vx1, vy1, vx2, vy2;
				if (type == 0 || type == 1) { // both the same now
					vx1 = 0.2f * Sin(sheet->m_angle);
					vy1 = 0.2f * Cos(sheet->m_angle);
					vx2 = 0.2f * Cos(sheet->m_angle);
					vy2 = -0.2f * Sin(sheet->m_angle);
				} else {
					vx1 = 0.2f * Sin(sheet->m_angle);
					vy1 = 0.2f * Cos(sheet->m_angle);
					vx2 = 0.2f * Cos(sheet->m_angle);
					vy2 = -0.2f * Sin(sheet->m_angle);
				}

				TempVertexBuffer[TempBufferVerticesStored + 0].SetPos(posX + vx1 + vx2, posY + vy1 + vy2, posZ);
				TempVertexBuffer[TempBufferVerticesStored + 1].SetPos(posX + vx1 - vx2, posY + vy1 - vy2, posZ);
				TempVertexBuffer[TempBufferVerticesStored + 2].SetPos(posX - vx1 + vx2, posY - vy1 + vy2, posZ);
				TempVertexBuffer[TempBufferVerticesStored + 3].SetPos(posX - vx1 - vx2, posY - vy1 - vy2, posZ);
				TempVertexBuffer[TempBufferVerticesStored + 0].SetRGBA(
					GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(alpha));
				TempVertexBuffer[TempBufferVerticesStored + 1].SetRGBA(
					GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(alpha));
				TempVertexBuffer[TempBufferVerticesStored + 2].SetRGBA(
					GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(alpha));
				TempVertexBuffer[TempBufferVerticesStored + 3].SetRGBA(
					GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(255), GS_COLOUR(alpha));
				TempVertexBuffer[TempBufferVerticesStored + 0].SetU(0.0f);
				TempVertexBuffer[TempBufferVerticesStored + 0].SetV(0.0f);
				TempVertexBuffer[TempBufferVerticesStored + 1].SetU(1.0f);
				TempVertexBuffer[TempBufferVerticesStored + 1].SetV(0.0f);
				TempVertexBuffer[TempBufferVerticesStored + 2].SetU(0.0f);
				TempVertexBuffer[TempBufferVerticesStored + 2].SetV(1.0f);
				TempVertexBuffer[TempBufferVerticesStored + 3].SetU(1.0f);
				TempVertexBuffer[TempBufferVerticesStored + 3].SetV(1.0f);

				REPLAY(ReplayPart((uintptr)sheet, TempBufferIndicesStored);)
				for (int16 j = 0; j < 6; j++)
					TempBufferRenderIndexList[TempBufferIndicesStored + j] =
						RubbishIndexList[j] + TempBufferVerticesStored;
				TempBufferIndicesStored += 6;
				TempBufferVerticesStored += 4;
			}
		}

		if (TempBufferIndicesStored != 0) {
			if (Draw3DBegin(TempVertexBuffer, TempBufferVerticesStored, nil, 1)) {
				Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
				Draw3DEnd();
			}
		}
		REPLAY(ReplayPart(0, 0);)
	}

	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
}

void
COneSheet::AddToList(COneSheet *list)
{
	m_next = list->m_next;
	m_prev = list;
	list->m_next = this;
	m_next->m_prev = this;
}

void
COneSheet::RemoveFromList()
{
	m_next->m_prev = m_prev;
	m_prev->m_next = m_next;
}

void
CRubbish::StirUp(CVehicle *veh)
{
	if ((veh->m_randomSeed ^ CTimer::m_FrameCounter) & 3)
		return;

	bool isNear = Abs(veh->GetPosition().x - TheCamera.GetPosition().x) < 20.0f &&
		Abs(veh->GetPosition().y - TheCamera.GetPosition().y) < 20.0f;
	if (isNear)
		if (Abs(veh->GetMoveSpeed().x) > 0.05f || Abs(veh->m_vecMoveSpeed.y) > 0.05f) {
			float speed = veh->GetMoveSpeed().Magnitude2D();
			if (speed > 0.05f) {
				bool movingForward = false;
				if (veh->GetMoveSpeed().x * veh->GetForward().x + veh->GetMoveSpeed().y * veh->GetForward().y > 0.0f)
					movingForward = true;
				COneSheet *sheet = StartStaticsList.m_next;
				float sizeY = veh->GetColModel()->boundingBox.max.y;
				float sizeX = veh->GetColModel()->boundingBox.max.x;

				while (sheet != &EndStaticsList) {
					COneSheet *next = sheet->m_next;
					float dx = sheet->m_basePos.x - veh->GetPosition().x;
					float dy = sheet->m_basePos.y - veh->GetPosition().y;
					float distFwd = dx * veh->GetForward().x + dy * veh->GetForward().y;

					// the sheet has to be a bit behind the vehicle
					if (movingForward ? distFwd < -0.5f * sizeY && distFwd > -1.5f * sizeY
									  : distFwd > 0.5f * sizeY && distFwd < 1.5f * sizeY) {
						float distSide = Abs(dx * veh->GetRight().x + dy * veh->GetRight().y);
						if (distSide < 1.5f * sizeX) {
							float speedToCheck;
							if (distSide < sizeX)
								speedToCheck = speed;
							else
								speedToCheck = speed * 0.5f;
							if (speedToCheck > 0.05f) {
								sheet->m_state = 2;
								if (speedToCheck > 0.15f)
									sheet->m_animationType = 2;
								else
									sheet->m_animationType = 1;
								sheet->m_moveDuration = 2000;
								sheet->m_xDist = veh->GetMoveSpeed().x;
								sheet->m_yDist = veh->GetMoveSpeed().y;
								sheet->m_animHeight = 3.0f * speed;
								float dist = Sqrt(SQR(sheet->m_xDist) + SQR(sheet->m_yDist));
								float f = 25.0f * speed / dist;
								sheet->m_xDist *= f;
								sheet->m_yDist *= f;
								sheet->m_moveStart = CTimer::GetTimeInMilliseconds();
								sheet->m_targetZ =
									CWorld::FindGroundZFor3DCoord(sheet->m_basePos.x + sheet->m_xDist,
										sheet->m_basePos.y + sheet->m_yDist, sheet->m_basePos.z + 3.0f, nil) +
									0.1f;
								sheet->RemoveFromList();
								sheet->AddToList(&StartMoversList);
							}
						}
					}

					sheet = next;
				}
			}
		}
}

void
CRubbish::SetVisibility(bool visible)
{
	bRubbishInvisible = !visible;
}
