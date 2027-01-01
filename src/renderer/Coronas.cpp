#include "coronas.h"
#include "timer.h"
#include "general.h"
#include "timecycle.h"
#include "camera.h"
#include "render.h"
#include "weather.h"
#include "game.h"
#include "world.h"
#include "texlist.h"
#include "effects.h"

RslTexture *gpCoronaTexture[CCoronas::NUM_TYPES] = { 0 };

static char aCoronaSpriteNames[][32] = { "coronastar", "corona", "coronamoon", "coronareflect", "coronaheadlightline",
	"coronahex", "coronacircle", "coronaringa", "streek" };

struct FlareDef {
	float position, size;
	int16 red, green, blue, alpha, texture;
}; // 0x14 bytes

FlareDef SunFlareDef[] = { { -0.5f, 15.0f, 50, 50, 0, 200, 2 }, { -1.0f, 10.0f, 50, 20, 0, 200, 2 },
	{ -1.5f, 15.0f, 50, 0, 0, 200, 3 }, { -2.5f, 25.0f, 50, 0, 0, 200, 2 }, { 0.5f, 12.5f, 40, 40, 25, 200, 2 },
	{ 0.05f, 20.0f, 30, 22, 9, 200, 2 }, { 1.3f, 7.5f, 50, 30, 9, 200, 3 }, { 0.0f, 0.0f, 255, 255, 255, 255, 0 } };

FlareDef HeadLightsFlareDef[] = { { -0.5f, 15.5f, 70, 70, 70, 200, 2 }, { -1.0f, 10.0f, 70, 70, 70, 200, 2 },
	{ -1.5f, 5.5f, 50, 50, 50, 200, 3 }, { 0.5f, 12.0f, 50, 50, 50, 200, 2 }, { 0.05f, 20.0f, 40, 40, 40, 200, 2 },
	{ 1.3f, 8.0f, 60, 60, 60, 200, 3 }, { -2.0f, 12.0f, 50, 50, 50, 200, 2 }, { -2.3f, 15.0f, 40, 40, 40, 200, 2 },
	{ -3.0f, 16.0f, 40, 40, 40, 200, 3 }, { 0.0f, 0.0f, 255, 255, 255, 255, 0 } };

float CCoronas::LightsMult = 1.0f;
float CCoronas::SunScreenX = 0.0f;
float CCoronas::SunScreenY = 0.0f;
bool CCoronas::SunBlockedByClouds = false;
int32 CCoronas::bChangeBrightnessImmediately = 0;
uint32 CCoronas::MoonSize = 3;

static int32 LastCamLook = 0;

CRegisteredCorona CCoronas::aCoronas[NUMCORONAS];
static cVertex2D vertexbufferX[2];

// the world is 4000 units wide
//! MAYBE: a helper of ours, whether the original had one is not known
static inline bool
IsInsideWorld(float x, float y)
{
	return x > -2000.0f && x < 2000.0f && y > -2000.0f && y < 2000.0f;
}

void
CRegisteredCorona::Update()
{
	if (!registeredThisFrame)
		alpha = 0;

	if (LOScheck &&
		(CCoronas::SunBlockedByClouds && id == CCoronas::SUN_CORONA ||
			!IsInsideWorld(TheCamera.GetPosition().x, TheCamera.GetPosition().y) || !IsInsideWorld(coors.x, coors.y) ||
			!CWorld::GetIsLineOfSightClear(coors, TheCamera.GetPosition(), true, false, false, false, false, false))) {
		// Corona is blocked, fade out
		const float step = 15.0f * CTimer::ms_fTimeStep;
		fadeAlpha = (int32)FMax(fadeAlpha - step, 0.0f);
	} else if (offScreen) {
		// Same when off screen
		const float step = 15.0f * CTimer::ms_fTimeStep;
		fadeAlpha = (int32)FMax(fadeAlpha - step, 0.0f);
	} else {
		// Visible
		if (alpha > fadeAlpha) {
			// fade in
			const float step = 15.0f * CTimer::ms_fTimeStep;
			fadeAlpha = (int32)FMin(fadeAlpha + step, alpha);
			if (CCoronas::bChangeBrightnessImmediately)
				fadeAlpha = alpha;
		} else if (alpha < fadeAlpha) {
			// too visible, decrease alpha but not below alpha
			const float step = 15.0f * CTimer::ms_fTimeStep;
			fadeAlpha = (int32)FMax(fadeAlpha - step, alpha);
		}

		// darken scene when the sun is visible
		if (id == CCoronas::SUN_CORONA)
			CCoronas::LightsMult = FMax(CCoronas::LightsMult - CTimer::ms_fTimeStep * 0.06f, 0.6f);
	}

	// remove if invisible
	if (fadeAlpha == 0 && !firstUpdate)
		id = 0;
	firstUpdate = false;
	registeredThisFrame = false;
}

void
CCoronas::Update()
{
	LightsMult = FMin(LightsMult + CTimer::ms_fTimeStep * 0.03f, 1.0f);

	int32 CamLook = 0;
	if (TheCamera.Cams[TheCamera.ActiveCam].LookingLeft)
		CamLook |= 1;
	if (TheCamera.Cams[TheCamera.ActiveCam].LookingRight)
		CamLook |= 2;
	if (TheCamera.Cams[TheCamera.ActiveCam].LookingBehind)
		CamLook |= 4;
	if (TheCamera.GetLookDirection() == LOOKING_BEHIND)
		CamLook |= 8;

	if (CamLook != LastCamLook)
		bChangeBrightnessImmediately = 3;
	else
		bChangeBrightnessImmediately = Max(0, bChangeBrightnessImmediately - 1);
	LastCamLook = CamLook;

	for (int32 i = 0; i < NUMCORONAS; i++)
		if (aCoronas[i].id != 0)
			aCoronas[i].Update();
}

void
CCoronas::Render()
{
	int16 i;
	int32 screenw = 640, screenh = 448;
	int32 centrex = screenw / 2, centrey = screenh / 2;

	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);

	for (i = 0; i < NUMCORONAS; i++) {
		for (int16 j = 5; j > 0; j--) {
			aCoronas[i].prevX[j] = aCoronas[i].prevX[j - 1];
			aCoronas[i].prevY[j] = aCoronas[i].prevY[j - 1];
			aCoronas[i].prevRed[j] = aCoronas[i].prevRed[j - 1];
			aCoronas[i].prevGreen[j] = aCoronas[i].prevGreen[j - 1];
			aCoronas[i].prevBlue[j] = aCoronas[i].prevBlue[j - 1];
			aCoronas[i].hasValue[j] = aCoronas[i].hasValue[j - 1];
		}
		aCoronas[i].hasValue[0] = false;

		if (aCoronas[i].id == 0 || aCoronas[i].fadeAlpha == 0 && aCoronas[i].alpha == 0)
			continue;

		CVector spriteCoors;
		float spritew, spriteh;
		REPLAY(ReplayKey((uintptr)&aCoronas[i] ^ aCoronas[i].id << 8);)
		if (CSprite::CalcScreenCoors(aCoronas[i].coors, &spriteCoors, &spritew, &spriteh, true)) {
			aCoronas[i].offScreen = false;

			if (spriteCoors.x < 0.0f || spriteCoors.y < 0.0f || spriteCoors.x > screenw || spriteCoors.y > screenh) {
				aCoronas[i].offScreen = true;
				aCoronas[i].sightClear = false;
			} else {
				if (CTimer::m_snTimeInMilliseconds > aCoronas[i].lastLOScheck + 2000) {
					aCoronas[i].lastLOScheck = CTimer::m_snTimeInMilliseconds;
					// only the streaks need this
					if (aCoronas[i].drawStreak &&
						CWorld::GetIsLineOfSightClear(aCoronas[i].coors, TheCamera.Cams[TheCamera.ActiveCam].Source,
							true, true, false, false, false, true, false, false))
						aCoronas[i].sightClear = true;
					else
						aCoronas[i].sightClear = false;
				}

				// add new streak point
				if (aCoronas[i].sightClear) {
					aCoronas[i].prevX[0] = (int32)spriteCoors.x;
					aCoronas[i].prevY[0] = (int32)spriteCoors.y;
					aCoronas[i].prevRed[0] = aCoronas[i].red;
					aCoronas[i].prevGreen[0] = aCoronas[i].green;
					aCoronas[i].prevBlue[0] = aCoronas[i].blue;
					aCoronas[i].hasValue[0] = true;
				}

				// if distance too big, break streak
				if (aCoronas[i].hasValue[1]) {
					bool tooFar = Abs(aCoronas[i].prevX[0] - aCoronas[i].prevX[1]) > 50.0f ||
						Abs(aCoronas[i].prevY[0] - aCoronas[i].prevY[1]) > 50.0f;
					if (tooFar)
						aCoronas[i].hasValue[0] = false;
				}
			}

			if (aCoronas[i].fadeAlpha && spriteCoors.z < aCoronas[i].drawDist) {
				float recipz = 1.0f / spriteCoors.z;
				float fadeDistance = aCoronas[i].drawDist * 0.5f;
				float distanceFade;
				if (spriteCoors.z < fadeDistance)
					distanceFade = 1.0f;
				else
					distanceFade = 1.0f - (spriteCoors.z - fadeDistance) / fadeDistance;
				int16 totalFade = (int32)(aCoronas[i].fadeAlpha * distanceFade);

				switch (aCoronas[i].LOScheck) {
				case LOSCHECK_ON: RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)false); break;
				case LOSCHECK_OFF: RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true); break;
				}

				// render corona itself
				if (aCoronas[i].texture) {
					float fogscale = CWeather::Foggyness * FMin(40.0f, spriteCoors.z) * (1.0f / 40.0f) + 1.0f;
					if (aCoronas[i].id == SUN_CORE)
						spriteCoors.z = RslCameraGetFarClipPlane(Scene.camera) * 0.95f;
					RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(aCoronas[i].texture));
					spriteCoors.z -= aCoronas[i].nearDist;

					if (aCoronas[i].texture == gpCoronaTexture[TYPE_STREAK]) {
						// the headlights of trains: a flat, wide shape that depends on the angle
						float f = 1.0f - aCoronas[i].someAngle * (2.0f / PI);
						f *= f;
						f *= f;
						f *= f;
						f = 6.0f * f + 0.5f;
						float width = aCoronas[i].size * spritew * f;
						float hscale = FMax(0.35f - (f - 0.5f) * 0.06f, 0.15f);

						CSprite::RenderOneXLUSprite(spriteCoors.x, spriteCoors.y, spriteCoors.z, width,
							aCoronas[i].size * spriteh * fogscale * hscale, aCoronas[i].red / fogscale,
							aCoronas[i].green / fogscale, aCoronas[i].blue / fogscale, totalFade, recipz, 255);
					} else {
						CSprite::RenderOneXLUSprite_Rotate_Aspect(spriteCoors.x, spriteCoors.y, spriteCoors.z,
							aCoronas[i].size * spritew * fogscale, aCoronas[i].size * spriteh * fogscale,
							aCoronas[i].red / fogscale, aCoronas[i].green / fogscale, aCoronas[i].blue / fogscale,
							totalFade, recipz, recipz * 20.0f, 255);
					}
				}

				// render flares
				if (aCoronas[i].flareType != FLARE_NONE) {
					FlareDef *flare;

					switch (aCoronas[i].flareType) {
					case FLARE_NONE: break;
					case FLARE_SUN: flare = SunFlareDef; break;
					case FLARE_HEADLIGHTS: flare = HeadLightsFlareDef; break;
					}

					for (; flare->texture; flare++) {
						RslRenderStateSet(
							rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCoronaTexture[flare->texture + 4]));
						float flarew = spritew * 4.0f;
						REPLAY(ReplayFlare(flare->position);)
						CSprite::RenderOneXLUSprite(centrex + flare->position * (spriteCoors.x - centrex),
							centrey + flare->position * (spriteCoors.y - centrey), spriteCoors.z,
							flare->size * flarew / spriteh, flare->size * 4.0f, (aCoronas[i].red * flare->red) >> 8,
							(aCoronas[i].green * flare->green) >> 8, (aCoronas[i].blue * flare->blue) >> 8,
							(totalFade * flare->alpha) >> 8, recipz, 255);
					}
				}
			}
		} else {
			aCoronas[i].offScreen = true;
			aCoronas[i].sightClear = false;
		}
	}

	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, 0);

	REPLAY(ReplayKey(0);)
	// streaks
	for (i = 0; i < NUMCORONAS; i++) {
		if (aCoronas[i].id == 0 || aCoronas[i].drawStreak != 1)
			continue;

		for (int16 j = 0; j < 5; j++) {
			if (!aCoronas[i].hasValue[j] || !aCoronas[i].hasValue[j + 1])
				continue;

			int32 alpha1 = (int32)((float)(6 - j) * (128.0f / 6.0f));
			int32 alpha2 = (int32)((float)(6 - (j + 1)) * (128.0f / 6.0f));

			vertexbufferX[0].SetPos(aCoronas[i].prevX[j], aCoronas[i].prevY[j]);
			vertexbufferX[1].SetPos(aCoronas[i].prevX[j + 1], aCoronas[i].prevY[j + 1]);
			vertexbufferX[0].SetRGBA((alpha1 * aCoronas[i].prevRed[j]) >> 8, (alpha1 * aCoronas[i].prevGreen[j]) >> 8,
				(alpha1 * aCoronas[i].prevBlue[j]) >> 8, 255);
			vertexbufferX[1].SetRGBA((alpha2 * aCoronas[i].prevRed[j + 1]) >> 8,
				(alpha2 * aCoronas[i].prevGreen[j + 1]) >> 8, (alpha2 * aCoronas[i].prevBlue[j + 1]) >> 8, 255);
			REPLAY(ReplayKey(((uintptr)&aCoronas[i] ^ aCoronas[i].id << 8) + 2 + j);)
			Draw2DLine(vertexbufferX, 2, 0, 1);
			REPLAY(ReplayKey(0);)
		}
	}

	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
}

void
CCoronas::RenderReflections()
{
	int16 i;
	CVector spriteCoors;
	CColPoint point;
	CVector coors;
	CEntity *entity;
	float spritew, spriteh;

	if (CWeather::WetRoads <= 0.0f) {
		for (i = 0; i < NUMCORONAS; i++)
			aCoronas[i].renderReflection = false;
	} else {
		RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCoronaTexture[TYPE_REFLECT]));

		for (i = 0; i < NUMCORONAS; i++) {
			if (aCoronas[i].id == 0 || aCoronas[i].fadeAlpha == 0 && aCoronas[i].alpha == 0 ||
				aCoronas[i].reflection == 0)
				continue;

			const CVector &pos = aCoronas[i].coors;
			// check if we want a reflection on this corona
			if (aCoronas[i].renderReflection) {
				if (((CTimer::m_FrameCounter + i) & 0xF) == 0 &&
					CWorld::ProcessVerticalLine(
						pos, -1000.0f, point, entity, true, false, false, false, true, false, 0))
					aCoronas[i].heightAboveRoad = aCoronas[i].coors.z - point.GetPoint().z;
			} else {
				if (CWorld::ProcessVerticalLine(
						pos, -1000.0f, point, entity, true, false, false, false, true, false, 0)) {
					aCoronas[i].heightAboveRoad = aCoronas[i].coors.z - point.GetPoint().z;
					aCoronas[i].renderReflection = true;
				}
			}

			// Don't draw if reflection is too high
			float heightAboveRoad;
			if (aCoronas[i].renderReflection && (heightAboveRoad = aCoronas[i].heightAboveRoad) < 20.0f) {
				// don't draw if camera is below road
				if (aCoronas[i].coors.z - heightAboveRoad <= TheCamera.GetPosition().z) {
					coors = aCoronas[i].coors;
					coors.z -= 2.0f * heightAboveRoad;

					REPLAY(ReplayKey((uintptr)&aCoronas[i] ^ aCoronas[i].id << 8 ^ 1);)
					if (CSprite::CalcScreenCoors(coors, &spriteCoors, &spritew, &spriteh, true)) {
						float drawDist = FMin(aCoronas[i].drawDist * 0.75f, 55.0f);
						if (spriteCoors.z < drawDist) {
							float fadeDistance = drawDist * 0.5f;
							float distanceFade;
							if (spriteCoors.z < fadeDistance)
								distanceFade = 1.0f;
							else {
								distanceFade = 1.0f - (spriteCoors.z - fadeDistance) / fadeDistance;
								distanceFade = Min(1.0f, distanceFade);
								distanceFade = Max(0.0f, distanceFade);
							}
							distanceFade *= CWeather::WetRoads;
							float heightFade = (20.0f - heightAboveRoad) * 230.0f;
							float alpha = aCoronas[i].fadeAlpha * Quotient(1.0f / 20.0f, 255.0f);
							int16 intensity = distanceFade * heightFade * alpha;

							CSprite::RenderBufferedOneXLUSprite(spriteCoors.x, spriteCoors.y, GetNearScreenZ(),
								aCoronas[i].size * spritew * 0.75f, aCoronas[i].size * 2.0f * spriteh,
								(aCoronas[i].red * intensity) >> 8, (aCoronas[i].green * intensity) >> 8,
								(aCoronas[i].blue * intensity) >> 8, 255,
								1.0f / RslCameraGetNearClipPlane(Scene.camera), 255);
						}
					}
				}
			}
		}
		CSprite::FlushSpriteBuffer();
		REPLAY(ReplayKey(0);)

		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
	}
}

// name ours
//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
SetTempBufferCounts(int32 vertices, int32 indices)
{
	TempBufferIndicesStored = indices;
	TempBufferVerticesStored = vertices;
}

void
CCoronas::RenderSunReflection()
{
	CVector sunDir;
	CVector unused; //! GUESS: unused, inferred from the size of the frame
	CVector sunPos;
	float sunZDir = pTimeCycle->GetSunDirection().z;
	if (sunZDir > -0.05f) {
		float intensity = (0.3f - Abs(sunZDir - 0.25f)) * 3.333f;
		intensity *= 1.0f - CWeather::CloudCoverage;
		intensity *= 1.0f - CWeather::Foggyness;
		intensity *= 1.0f - CWeather::Wind;
		if (intensity > 0.0f) {
			intensity *= 0.25f;
			uint8 r = (int32)((pTimeCycle->m_nCurrentSunCoronaRed + pTimeCycle->m_nCurrentSunCoreRed) * intensity);
			uint8 g = (int32)((pTimeCycle->m_nCurrentSunCoronaGreen + pTimeCycle->m_nCurrentSunCoreGreen) * intensity);
			uint8 b = (int32)((pTimeCycle->m_nCurrentSunCoronaBlue + pTimeCycle->m_nCurrentSunCoreBlue) * intensity);

			sunPos = pTimeCycle->GetSunDirection();
			sunPos *= 40.0f;
			sunPos += TheCamera.GetPosition();
			sunPos.z = 0.5f * CWeather::Wind + 0.1f;
			sunDir = pTimeCycle->m_VectorToSun[pTimeCycle->m_CurrentStoredValue];
			sunDir.z = 0.0f;
			sunDir.Normalise();

			TempBufferVerticesStored = 0;
			TempBufferRenderIndexList[0] = TempBufferVerticesStored + 2;
			TempBufferRenderIndexList[1] = TempBufferVerticesStored + 1;
			TempBufferRenderIndexList[2] = TempBufferVerticesStored + 0;
			TempBufferRenderIndexList[3] = TempBufferVerticesStored + 2;
			TempBufferRenderIndexList[4] = TempBufferVerticesStored + 3;
			TempBufferRenderIndexList[5] = TempBufferVerticesStored + 1;

			// 60 unit square in sun direction
			cVertex3D &v0 = TempVertexBuffer[0];
			cVertex3D &v1 = TempVertexBuffer[1];
			cVertex3D &v2 = TempVertexBuffer[2];
			cVertex3D &v3 = TempVertexBuffer[3];
			v0.SetRGBA(GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(255));
			v0.SetPos(sunPos.x + 30.0f * sunDir.y, sunPos.y - 30.0f * sunDir.x, sunPos.z);
			v1.SetRGBA(GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(255));
			v1.SetPos(sunPos.x - 30.0f * sunDir.y, sunPos.y + 30.0f * sunDir.x, sunPos.z);
			v2.SetRGBA(GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(255));
			v2.SetPos(sunPos.x + 60.0f * sunDir.x + 30.0f * sunDir.y, sunPos.y + 60.0f * sunDir.y - 30.0f * sunDir.x,
				sunPos.z);
			v3.SetRGBA(GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(255));
			v3.SetPos(sunPos.x + 60.0f * sunDir.x - 30.0f * sunDir.y, sunPos.y + 60.0f * sunDir.y + 30.0f * sunDir.x,
				sunPos.z);

			v0.u = 0.0f;
			v0.v = 1.0f;
			v1.u = 1.0f;
			v1.v = 1.0f;
			v2.u = 0.0f;
			v2.v = 0.5f;
			v3.u = 1.0f;
			v3.v = 0.5f;

			SetTempBufferCounts(4, 6);

			// the long part gets wider and moves
			for (int32 i = 0; i < 20; i++) {
				TempBufferRenderIndexList[TempBufferIndicesStored + 0] = TempBufferVerticesStored;
				TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored - 1;
				TempBufferRenderIndexList[TempBufferIndicesStored + 2] = TempBufferVerticesStored - 2;
				TempBufferRenderIndexList[TempBufferIndicesStored + 3] = TempBufferVerticesStored;
				TempBufferRenderIndexList[TempBufferIndicesStored + 4] = TempBufferVerticesStored + 1;
				TempBufferRenderIndexList[TempBufferIndicesStored + 5] = TempBufferVerticesStored - 1;

				float sideLen = i * 970 / 20 + 30;
				float fwdLen = i * 72 + 60;
				sideLen += 10.0f * sinf(((CTimer::m_snTimeInMilliseconds + i * 900) & 0x7FF) * (2.0f * PI / 2048.0f));

				TempVertexBuffer[TempBufferVerticesStored + 0].SetRGBA(
					GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(255));
				TempVertexBuffer[TempBufferVerticesStored + 0].SetPos(sunPos.x + fwdLen * sunDir.x + sideLen * sunDir.y,
					sunPos.y + fwdLen * sunDir.y - sideLen * sunDir.x, sunPos.z);
				TempVertexBuffer[TempBufferVerticesStored + 1].SetRGBA(
					GS_COLOUR(r), GS_COLOUR(g), GS_COLOUR(b), GS_COLOUR(255));
				TempVertexBuffer[TempBufferVerticesStored + 1].SetPos(sunPos.x + fwdLen * sunDir.x - sideLen * sunDir.y,
					sunPos.y + fwdLen * sunDir.y + sideLen * sunDir.x, sunPos.z);
				TempVertexBuffer[TempBufferVerticesStored + 0].SetUV(0.0f, 0.5f);
				TempVertexBuffer[TempBufferVerticesStored + 1].SetUV(1.0f, 0.5f);
				TempBufferIndicesStored += 6;
				TempBufferVerticesStored += 2;
			}

			RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
			RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
			RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
			RslRenderStateSet(rslRENDERSTATEFOGTYPE, (void *)1);
			RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
			RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
			RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCoronaTexture[TYPE_HEADLIGHT]));
			REPLAY(ReplayKey((uintptr)aCoronas + 1);) // moves with the camera
			if (Draw3DBegin(TempVertexBuffer, TempBufferVerticesStored, 0, 1)) {
				Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
				Draw3DEnd();
			}
			REPLAY(ReplayKey(0);)
			RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
			RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
			RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
			RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
			RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
			SetTempBufferCounts(0, 0);
		}
	}
}

void
CCoronas::Init()
{
	uint16 i;

	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("particle"));
	for (i = 0; i < NUM_TYPES; i++)
		if (gpCoronaTexture[i] == 0)
			gpCoronaTexture[i] = RslTextureRead(aCoronaSpriteNames[i], 0);
	CTexListStore::PopCurrentTexList();

	for (uint16 j = 0; j < NUMCORONAS; j++)
		aCoronas[j].id = 0;
}

void
CCoronas::RegisterCorona(uintptr id, uint8 red, uint8 green, uint8 blue, uint8 alpha, const CVector &coors, float size,
	float drawDist, uint8 type, uint8 flareType, uint8 reflection, uint8 LOScheck, uint8 drawStreak, float someAngle,
	bool useNearDist, float nearDist)
{
	RegisterCorona(id, red, green, blue, alpha, coors, size, drawDist, gpCoronaTexture[type], flareType, reflection,
		LOScheck, drawStreak, someAngle, useNearDist, nearDist);
}

void
CCoronas::RegisterCorona(uintptr id, uint8 red, uint8 green, uint8 blue, uint8 alpha, const CVector &coors, float size,
	float drawDist, RslTexture *texture, uint8 flareType, uint8 reflection, uint8 LOScheck, uint8 drawStreak,
	float someAngle, bool useNearDist, float nearDist)
{
	uint16 i;

	if (drawDist * drawDist < SQR(TheCamera.GetPosition().x - coors.x) + SQR(TheCamera.GetPosition().y - coors.y))
		return;

	if (useNearDist) {
		float dist = (TheCamera.GetPosition() - coors).Magnitude();
		if (dist < 35.0f)
			return;
		if (dist < 50.0f) {
			float fade = alpha * (1.0f / 15.0f);
			alpha = (int32)(fade * (dist - 35.0f));
		}
	}

	for (i = 0; i < NUMCORONAS; i++)
		if (aCoronas[i].id == id)
			break;

	if (i == NUMCORONAS) {
		if (alpha == 0)
			return;

		// add a new one in an empty slot
		for (i = 0; i < NUMCORONAS; i++)
			if (aCoronas[i].id == 0)
				break;
		if (i == NUMCORONAS)
			return;

		aCoronas[i].fadeAlpha = 0;
		aCoronas[i].offScreen = true;
		aCoronas[i].firstUpdate = true;
		aCoronas[i].renderReflection = false;
		aCoronas[i].lastLOScheck = 0;
		aCoronas[i].sightClear = false;
		for (int32 j = 5; j >= 0; j--)
			aCoronas[i].hasValue[j] = false;
	} else {
		// use existing one
		if (aCoronas[i].fadeAlpha == 0 && alpha == 0) {
			aCoronas[i].id = 0;
			return;
		}
	}

	aCoronas[i].id = id;
	aCoronas[i].red = red;
	aCoronas[i].green = green;
	aCoronas[i].blue = blue;
	aCoronas[i].alpha = alpha;
	aCoronas[i].coors = coors;
	if (size > 0.0f)
		aCoronas[i].size = size * pTimeCycle->m_fCurrentSpriteSize;
	else
		aCoronas[i].size = -size; // not scaled by the time of the day
	aCoronas[i].someAngle = someAngle;
	aCoronas[i].registeredThisFrame = true;
	aCoronas[i].drawDist = drawDist;
	aCoronas[i].texture = texture;
	aCoronas[i].flareType = flareType;
	aCoronas[i].reflection = reflection;
	aCoronas[i].LOScheck = LOScheck;
	aCoronas[i].drawStreak = drawStreak;
	aCoronas[i].useNearDist = useNearDist;
	aCoronas[i].nearDist = nearDist;
}

void
CCoronas::UpdateCoronaCoors(uintptr id, const CVector &coors, float drawDist, float someAngle)
{
	uint16 i;

	if (drawDist * drawDist < SQR(TheCamera.GetPosition().x - coors.x) + SQR(TheCamera.GetPosition().y - coors.y))
		return;

	for (i = 0; i < NUMCORONAS; i++)
		if (aCoronas[i].id == id)
			break;

	if (i == NUMCORONAS)
		return;

	if (aCoronas[i].fadeAlpha == 0)
		aCoronas[i].id = 0; // faded out, remove
	else {
		aCoronas[i].coors = coors;
		aCoronas[i].someAngle = someAngle;
	}
}

void
CCoronas::DoSunAndMoon()
{
	float spritew, spriteh;
	CVector spriteCoors, sunCoors;

	sunCoors = pTimeCycle->m_VectorToSun[pTimeCycle->m_CurrentStoredValue];
	sunCoors *= 150.0f;
	sunCoors += TheCamera.GetPosition();

	// the moon is drawn by CClouds::Render
	if (pTimeCycle->GetSunDirection().z > -0.2f && pTimeCycle->m_ExtraColourInter == 0.0f) {
		RegisterCorona(SUN_CORE, pTimeCycle->m_nCurrentSunCoreRed, pTimeCycle->m_nCurrentSunCoreGreen,
			pTimeCycle->m_nCurrentSunCoreBlue, 255, sunCoors,
			((CGeneral::GetRandomNumber() & 0xFF) * 0.005f + 10.0f) * pTimeCycle->m_fCurrentSunSize, 999999.88f,
			TYPE_STAR, FLARE_NONE, REFLECTION_OFF, LOSCHECK_OFF, STREAK_OFF, 0.0f);

		if (pTimeCycle->GetSunDirection().z > 0.0f && CGame::currArea == 0)
			RegisterCorona(SUN_CORONA, pTimeCycle->m_nCurrentSunCoronaRed, pTimeCycle->m_nCurrentSunCoronaGreen,
				pTimeCycle->m_nCurrentSunCoronaBlue, 255, sunCoors, 25.0f * pTimeCycle->m_fCurrentSunSize, 999999.88f,
				TYPE_STAR, FLARE_SUN, REFLECTION_OFF, LOSCHECK_ON, STREAK_OFF, 0.0f);
	}

	if (CSprite::CalcScreenCoors(sunCoors, &spriteCoors, &spritew, &spriteh, true)) {
		SunScreenX = spriteCoors.x;
		SunScreenY = spriteCoors.y;
	} else {
		SunScreenX = SunScreenY = 1000000.0f;
	}
}

// name ours: the time is a value and the seed a reference in the original, whatever the source looked like
inline uint32
FlickerValue(uint32 time, const uint16 &seed)
{
	return time ^ seed;
}

void
CEntity::ProcessLightsForEntity()
{
	int i;
	CBaseModelInfo *mi;
	CVector pos;
	bool lightOn, lightFlickering;

	if (bRenderDamaged == true || bIsVisible == false || uz < 0.96f)
		return;

	mi = CModelInfo::GetModelInfo(GetModelIndex());
	for (i = 0; i < mi->m_num2dEffects; i++) {
		C2dEffect *effect = mi->Get2dEffect(i);

		switch (effect->type) {
		case EFFECT_LIGHT:
			pos = *this * effect->pos;

			lightOn = false;
			lightFlickering = false;
			switch (effect->light.lightType) {
			case LIGHT_ON: lightOn = true; break;
			case LIGHT_ON_NIGHT:
				if (CClock::GetHours() > 18 || CClock::GetHours() < 7)
					lightOn = true;
				break;
			case LIGHT_FLICKER:
				if (FlickerValue(CTimer::GetTimeInMilliseconds(), m_randomSeed) & 0x60)
					lightOn = true;
				else
					lightFlickering = true;
				if ((CTimer::GetTimeInMilliseconds() >> 11 ^ m_randomSeed) & 3)
					lightOn = true;
				break;
			case LIGHT_FLICKER_NIGHT:
				if (CClock::GetHours() > 18 || CClock::GetHours() < 7 || CWeather::WetRoads > 0.5f) {
					if (FlickerValue(CTimer::GetTimeInMilliseconds(), m_randomSeed) & 0x60)
						lightOn = true;
					else
						lightFlickering = true;
					if ((CTimer::GetTimeInMilliseconds() >> 11 ^ m_randomSeed) & 3)
						lightOn = true;
				}
				break;
			case LIGHT_FLASH1:
				if ((CTimer::GetTimeInMilliseconds() + i * 0x80) & 0x200)
					lightOn = true;
				break;
			case LIGHT_FLASH1_NIGHT:
				if (CClock::GetHours() > 18 || CClock::GetHours() < 7)
					if ((CTimer::GetTimeInMilliseconds() + i * 0x80) & 0x200)
						lightOn = true;
				break;
			case LIGHT_FLASH2:
				if ((CTimer::GetTimeInMilliseconds() + i * 0x100) & 0x400)
					lightOn = true;
				break;
			case LIGHT_FLASH2_NIGHT:
				if (CClock::GetHours() > 18 || CClock::GetHours() < 7)
					if ((CTimer::GetTimeInMilliseconds() + i * 0x100) & 0x400)
						lightOn = true;
				break;
			case LIGHT_FLASH3:
				if ((CTimer::GetTimeInMilliseconds() + i * 0x200) & 0x800)
					lightOn = true;
				break;
			case LIGHT_FLASH3_NIGHT:
				if (CClock::GetHours() > 18 || CClock::GetHours() < 7)
					if ((CTimer::GetTimeInMilliseconds() + i * 0x200) & 0x800)
						lightOn = true;
				break;
			case LIGHT_RANDOM_FLICKER:
				if ((uint8)m_randomSeed <= 16) {
					if ((CTimer::GetTimeInMilliseconds() ^ m_randomSeed * 8) & 0x60)
						lightOn = true;
					else
						lightFlickering = true;
					if ((CTimer::GetTimeInMilliseconds() >> 11 ^ m_randomSeed) & 3)
						lightOn = true;
				} else
					lightOn = true;
				break;
			case LIGHT_RANDOM_FLICKER_NIGHT:
				if (CClock::GetHours() > 18 || CClock::GetHours() < 7) {
					if ((uint8)m_randomSeed <= 16) {
						if ((CTimer::GetTimeInMilliseconds() ^ m_randomSeed * 8) & 0x60)
							lightOn = true;
						else
							lightFlickering = true;
						if ((CTimer::GetTimeInMilliseconds() >> 11 ^ m_randomSeed) & 3)
							lightOn = true;
					} else
						lightOn = true;
				}
				break;
			case LIGHT_BRIDGE_FLASH1:
				if (CBridge::ShouldLightsBeFlashing() && CTimer::GetTimeInMilliseconds() & 0x200)
					lightOn = true;
				break;
			case LIGHT_BRIDGE_FLASH2:
				if (CBridge::ShouldLightsBeFlashing() && (CTimer::GetTimeInMilliseconds() & 0x1FF) < 60)
					lightOn = true;
				break;
			}

			if (effect->light.flags & LIGHTFLAG_HIDE_OBJECT) {
				if (lightOn)
					bDoNotRender = false;
				else
					bDoNotRender = true;
				return;
			}

			// Corona
			if (lightOn)
				CCoronas::RegisterCorona((uintptr)this + i, effect->col.r, effect->col.g, effect->col.b, 255, pos,
					effect->light.size, effect->light.dist, effect->light.corona, effect->light.flareType,
					effect->light.roadReflection, effect->light.flags & LIGHTFLAG_LOSCHECK, CCoronas::STREAK_OFF, 0.0f,
					!!(effect->light.flags & LIGHTFLAG_LONG_DIST));
			else if (lightFlickering)
				CCoronas::RegisterCorona((uintptr)this + i, 0, 0, 0, 255, pos, effect->light.size, effect->light.dist,
					effect->light.corona, effect->light.flareType, effect->light.roadReflection,
					effect->light.flags & LIGHTFLAG_LOSCHECK, CCoronas::STREAK_OFF, 0.0f,
					!!(effect->light.flags & LIGHTFLAG_LONG_DIST));

			// Pointlight
			bool alreadyProcessedFog;
			alreadyProcessedFog = false;
			if (effect->light.range != 0.0f && lightOn) {
				if (effect->col.r != 0 || effect->col.g != 0 || effect->col.b != 0) {
					CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f),
						effect->light.range, effect->col.r * pTimeCycle->GetSpriteBrightness() / 256.0f,
						effect->col.g * pTimeCycle->GetSpriteBrightness() / 256.0f,
						effect->col.b * pTimeCycle->GetSpriteBrightness() / 256.0f,
						(effect->light.flags & LIGHTFLAG_FOG) >> 1, true);
					alreadyProcessedFog = true;
				} else
					CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f),
						effect->light.range, 0.0f, 0.0f, 0.0f, CPointLights::FOG_NONE, true);
			}

			if (!alreadyProcessedFog) {
				if (effect->light.flags & LIGHTFLAG_FOG_ALWAYS) {
					CPointLights::AddLight(CPointLights::LIGHT_FOGONLY_ALWAYS, pos, CVector(0.0f, 0.0f, 0.0f), 0.0f,
						effect->col.r / 256.0f, effect->col.g / 256.0f, effect->col.b / 256.0f,
						CPointLights::FOG_ALWAYS, true);
				} else if (effect->light.flags & LIGHTFLAG_FOG_NORMAL && lightOn && effect->light.range == 0.0f) {
					CPointLights::AddLight(CPointLights::LIGHT_FOGONLY, pos, CVector(0.0f, 0.0f, 0.0f), 0.0f,
						effect->col.r / 256.0f, effect->col.g / 256.0f, effect->col.b / 256.0f,
						CPointLights::FOG_NORMAL, true);
				}
			}

			// Light shadow
			if (effect->light.shadowSize != 0.0f) {
				if (lightOn) {
					//! GUESS: a value is limited to 1.0 here and not used; which one is not known any more
					float wetness = CWeather::WetRoads;
					if (wetness > 1.0f)
						wetness = 1.0f;
					CShadows::StoreStaticShadow((uintptr)this + i, CShadows::SHADOWTYPE_ADDITIVE, effect->light.shadow,
						&pos, effect->light.shadowSize, 0.0f, 0.0f, -effect->light.shadowSize, 128, effect->col.r,
						effect->col.g, effect->col.b, 15.0f, 1.0f, 40.0f, false, 0.0f);
				} else if (lightFlickering) {
					CShadows::StoreStaticShadow((uintptr)this + i, CShadows::SHADOWTYPE_ADDITIVE, effect->light.shadow,
						&pos, effect->light.shadowSize, 0.0f, 0.0f, -effect->light.shadowSize, 0, 0, 0, 0, 15.0f, 1.0f,
						40.0f, false, 0.0f);
				}
			}
			break;

		case EFFECT_SUNGLARE:
			if (CWeather::SunGlare >= 0.0f) {
				pos = *this * effect->pos;
				CVector glareDir = pos - CVector(px, py, pz);
				glareDir.Normalise();
				CVector camDir = TheCamera.GetPosition() - pos;
				float dist = camDir.Magnitude();
				camDir *= 2.0f / dist;
				glareDir += camDir;
				glareDir.Normalise();
				float camAngle = -DotProduct(glareDir, pTimeCycle->m_VectorToSun[pTimeCycle->m_CurrentStoredValue]);
				if (camAngle > 0.0f) {
					camAngle = sqrtf(camAngle) * CWeather::SunGlare;
					pos += camDir;
					CCoronas::RegisterCorona((uintptr)this + 33 + i,
						camAngle * (pTimeCycle->m_nCurrentSunCoreRed + 2 * 255) / 3.0f,
						camAngle * (pTimeCycle->m_nCurrentSunCoreGreen + 2 * 255) / 3.0f,
						camAngle * (pTimeCycle->m_nCurrentSunCoreBlue + 2 * 255) / 3.0f, 255, pos,
						0.5f * CWeather::SunGlare * sqrtf(dist), 120.0f, CCoronas::TYPE_STAR, CCoronas::FLARE_NONE,
						CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
				}
			}
			break;
		}
	}
}
