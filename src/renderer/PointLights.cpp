// CPointLights
#include "pointlights.h"
#include "lights.h"
#include "render.h"
#include "camera.h"
#include "collision.h"
#include "game.h"
#include "timer.h"
#include "weather.h"
#include "world.h"

int32 CPointLights::NumLights;
CRegisteredPointLight CPointLights::aLights[NUMPOINTLIGHTS];
CVector CPointLights::aCachedMapReads[32];
float CPointLights::aCachedMapReadResults[32];
int32 CPointLights::NextCachedValue = 0;

extern RslRaster *gpPointlightPixelData;

void
CPointLights::Init()
{
	for (int32 i = 0; i < 32; i++) {
		aCachedMapReads[i] = CVector(0.0f, 0.0f, 0.0f);
		aCachedMapReadResults[i] = 0.0f;
		NextCachedValue = 0;
	}
}

#define MAX_DIST 22.0f

void
CPointLights::AddLight(uint8 type, CVector coors, CVector dir, float radius, float red, float green, float blue,
	uint8 fogType, bool castExtraShadows)
{
	float dx = coors.x - TheCamera.GetPosition().x;
	if (dx < MAX_DIST && dx > -MAX_DIST) {
		float dy = coors.y - TheCamera.GetPosition().y;
		if (dy < MAX_DIST && dy > -MAX_DIST) {
			if (NumLights < NUMPOINTLIGHTS) {
				float dz = coors.z - TheCamera.GetPosition().z;
				float distance = Sqrt(dx * dx + dy * dy + dz * dz);
				if (distance < MAX_DIST) {
					aLights[NumLights].type = type;
					aLights[NumLights].fogType = fogType;
					aLights[NumLights].coors = coors;
					aLights[NumLights].dir = dir;
					aLights[NumLights].radius = radius;
					aLights[NumLights].castExtraShadows = castExtraShadows;
					if (distance < MAX_DIST * 0.75f) {
						aLights[NumLights].red = red;
						aLights[NumLights].green = green;
						aLights[NumLights].blue = blue;
					} else {
						float fade = 1.0f - (distance / MAX_DIST - 0.75f) * 4.0f;
						aLights[NumLights].red = red * fade;
						aLights[NumLights].green = green * fade;
						aLights[NumLights].blue = blue * fade;
					}
					NumLights++;
				}
			}
		}
	}
}

float
CPointLights::GenerateLightsAffectingObject(CVector *objCoors)
{
	float ret = 1.0f;
	for (int16 i = 0; i < NumLights; i++) {
		if (aLights[i].type == LIGHT_FOGONLY || aLights[i].type == LIGHT_FOGONLY_ALWAYS)
			continue;
		CVector dist;
		dist.x = aLights[i].coors.x - objCoors->x;
		dist.y = aLights[i].coors.y - objCoors->y;
		dist.z = aLights[i].coors.z - objCoors->z;
		float radius = aLights[i].radius;
		float distance = dist.Magnitude();
		if (distance < radius) {
			if (aLights[i].type == LIGHT_DARKEN)
				ret *= distance / radius; // darken the object the closer it is
			else {
				float distNorm = distance / radius;
				float intensity;
				if (distNorm < 0.5f)
					intensity = 1.0f;
				else
					intensity = 1.0f - (distNorm - 0.5f) / (1.0f - 0.5f);
				if (distance != 0.0f) {
					dist *= 1.0f / distance;
					if (aLights[i].type == LIGHT_DIRECTIONAL) {
						float dot = -DotProduct(dist, aLights[i].dir);
						intensity *= MaxF((dot - 0.5f) * 2.0f, 0.0f);
					}
					if (intensity > 0.0f) {
						intensity *= 0.5f;
						AddAnExtraDirectionalLight(dist, aLights[i].red * intensity, aLights[i].green * intensity,
							aLights[i].blue * intensity);
					}
				}
			}
		}
	}
	return ret;
}

void
CPointLights::RemoveLightsAffectingObject()
{
	RemoveExtraDirectionalLights();
}

// directional fog
#define FOG_AREA_LENGTH 12.0f
#define FOG_AREA_WIDTH 5.0f
// fog around a point light
#define FOG_AREA_RADIUS 9.0f

float FogSizes[8] = { 1.3f, 2.0f, 1.7f, 2.0f, 1.4f, 2.1f, 1.5f, 2.3f };

void
CPointLights::RenderFogEffect()
{
	CVector coors2;
	CVector spriteCoors;
	CColPoint point;
	CEntity *entity;
	float spritew, spriteh;
	float xmin, ymin, xmax, ymax;

	if (CCutsceneMgr::IsRunning())
		return;

	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpPointlightPixelData);

	for (int16 i = 0; i < NumLights; i++) {
		if (aLights[i].fogType == FOG_NORMAL || aLights[i].fogType == FOG_ALWAYS) {
			float fogginess = aLights[i].fogType == FOG_NORMAL ? CWeather::Foggyness : 1.0f;
			if (fogginess != 0.0f) {
				int16 xi, yi, r;
				float recipz;
				if (aLights[i].type == LIGHT_DIRECTIONAL) {
					coors2 = aLights[i].coors + FOG_AREA_LENGTH * aLights[i].dir;
					if (coors2.x < aLights[i].coors.x) {
						xmin = coors2.x;
						xmax = aLights[i].coors.x;
					} else {
						xmin = aLights[i].coors.x;
						xmax = coors2.x;
					}
					if (coors2.y < aLights[i].coors.y) {
						ymin = coors2.y;
						ymax = aLights[i].coors.y;
					} else {
						ymin = aLights[i].coors.y;
						ymax = coors2.y;
					}
					xmin -= FOG_AREA_WIDTH;
					xmax += FOG_AREA_WIDTH;
					ymin -= FOG_AREA_WIDTH;
					ymax += FOG_AREA_WIDTH;

					for (xi = (int16)xmin - (int16)xmin % 4; xi <= (int16)xmax + 4; xi += 4) {
						for (yi = (int16)ymin - (int16)ymin % 4; yi <= (int16)ymax + 4; yi += 4) {
							r = (yi ^ xi) >> 2 & 0xF;
							if ((r & 1) == 0)
								continue;
							r >>= 1; // index of the size

							// is it close enough to the line of the light in x and y
							float dx = xi - aLights[i].coors.x;
							float dy = yi - aLights[i].coors.y;
							float dot = dx * aLights[i].dir.x + dy * aLights[i].dir.y;
							if (dot > 0.0f && dot < FOG_AREA_LENGTH) {
								float distsq = SQR(dx) + SQR(dy);
								float linedistsq = distsq - SQR(dot);
								if (linedistsq < SQR(FOG_AREA_WIDTH)) {
									CVector fogcoors(xi, yi, aLights[i].coors.z + 10.0f);
									if (CWorld::ProcessVerticalLine(fogcoors, fogcoors.z - 20.0f, point, entity, true,
											false, false, false, true, false, nil)) {
										// the same again in three dimensions
										fogcoors.z = point.GetPoint().z + 1.3f;
										dx = xi - aLights[i].coors.x;
										dy = yi - aLights[i].coors.y;
										float dz = fogcoors.z - aLights[i].coors.z;
										dot = dx * aLights[i].dir.x + dy * aLights[i].dir.y + dz * aLights[i].dir.z;
										if (dot > 0.0f && dot < FOG_AREA_LENGTH) {
											distsq = SQR(dx) + SQR(dy) + SQR(dz);
											linedistsq = distsq - SQR(dot);
											if (linedistsq < SQR(FOG_AREA_WIDTH)) {
												float intensity = fogginess * 158.0f * dot / Sqrt(distsq);
												intensity *= 1.0f - SQR(dot / FOG_AREA_LENGTH);
												intensity *= 1.0f - SQR(Sqrt(linedistsq) / FOG_AREA_WIDTH);
												if (CSprite::CalcScreenCoors(CVector(xi, yi, fogcoors.z), &spriteCoors,
														&spritew, &spriteh, true)) {
													float size = FogSizes[r];
													recipz = 1.0f / spriteCoors.z;
													CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(spriteCoors.x,
														spriteCoors.y, spriteCoors.z, size * spritew, size * spriteh,
														intensity * aLights[i].red, intensity * aLights[i].green,
														intensity * aLights[i].blue, intensity, recipz,
														(CTimer::GetTimeInMilliseconds() & 0x1FFF) *
															(2 * 3.14f / 0x2000),
														255);
												}
											}
										}
									}
								}
							}
						}
					}
				} else if (aLights[i].type == LIGHT_POINT || aLights[i].type == LIGHT_FOGONLY ||
					aLights[i].type == LIGHT_FOGONLY_ALWAYS) {
					float groundZ;
					if (ProcessVerticalLineUsingCache(aLights[i].coors, &groundZ)) {
						xmin = aLights[i].coors.x - FOG_AREA_RADIUS;
						xmax = aLights[i].coors.x + FOG_AREA_RADIUS;
						ymin = aLights[i].coors.y - FOG_AREA_RADIUS;
						ymax = aLights[i].coors.y + FOG_AREA_RADIUS;

						for (xi = (int16)xmin - (int16)xmin % 2; xi <= (int16)xmax + 2; xi += 2) {
							for (yi = (int16)ymin - (int16)ymin % 2; yi <= (int16)ymax + 2; yi += 2) {
								r = (xi / 2 ^ yi / 2) & 0xF;
								if ((r & 1) == 0)
									continue;

								float dx = xi - aLights[i].coors.x;
								float dy = yi - aLights[i].coors.y;
								float lightdist = Sqrt(SQR(dx) + SQR(dy));
								r >>= 1;
								if (lightdist < FOG_AREA_RADIUS) {
									float cx = xi - TheCamera.GetPosition().x;
									float cy = yi - TheCamera.GetPosition().y;
									float camdist = Sqrt(SQR(cx) + SQR(cy));
									if (camdist < MAX_DIST) {
										float intensity;
										if (camdist < MAX_DIST / 2)
											intensity = 1.0f;
										else
											intensity = 1.0f - (camdist - MAX_DIST / 2) / (MAX_DIST / 2);
										intensity *= (fogginess * 132.0f) * (1.0f - SQR(lightdist / FOG_AREA_RADIUS));

										if (CSprite::CalcScreenCoors(CVector(xi, yi, groundZ + 1.6f), &spriteCoors,
												&spritew, &spriteh, true)) {
											float size = FogSizes[r];
											recipz = 1.0f / spriteCoors.z;
											CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(spriteCoors.x,
												spriteCoors.y, spriteCoors.z, size * spritew, size * spriteh,
												intensity * aLights[i].red, intensity * aLights[i].green,
												intensity * aLights[i].blue, intensity, recipz,
												(CTimer::GetTimeInMilliseconds() & 0x3FFF) * (2 * 3.14f / 0x4000), 255);
										}
									}
								}
							}
						}
					}
				}
			}
			CSprite::FlushSpriteBuffer();
		}
	}
}

//! MAYBE: a helper of ours, whether the original had one is not known
static inline bool
IsSamePoint(const CVector &a, const CVector &b)
{
	return a.x == b.x && a.y == b.y && a.z == b.z;
}

bool
CPointLights::ProcessVerticalLineUsingCache(CVector coors, float *groundZ)
{
	for (int32 i = 0; i < 32; i++)
		if (IsSamePoint(aCachedMapReads[i], coors)) {
			*groundZ = aCachedMapReadResults[i];
			return true;
		}

	CColPoint point;
	CEntity *entity;
	if (CWorld::ProcessVerticalLine(
			coors, coors.z - 20.0f, point, entity, true, false, false, false, true, false, nil)) {
		aCachedMapReads[NextCachedValue] = coors;
		aCachedMapReadResults[NextCachedValue] = point.GetPoint().z;
		NextCachedValue = (NextCachedValue + 1) % 32;
		*groundZ = point.GetPoint().z;
		return true;
	}
	return false;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
