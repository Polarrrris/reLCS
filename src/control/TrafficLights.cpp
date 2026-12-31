// CTrafficLights (0x23c0c8-0x23e2e8)
#include "types.h"
#include "ped.h"
#include "vehicle.h"
#include "trafficlights.h"
#include "camera.h"
#include "coronas.h"
#include "effect2d.h"
#include "general.h"
#include "modelindices.h"
#include "modelinfo.h"
#include "pathfind.h"
#include "pointlights.h"
#include "shadows.h"
#include "specialfx.h"
#include "timecycle.h"
#include "timer.h"
#include "weather.h"

bool CTrafficLights::bGreenLightsCheat = 0;

static inline C2dEffect *
Get2dEffect(CBaseModelInfo *mi, int32 n)
{
	return mi->m_2dEffectsID < 0 ? nil : &Get2dEffects()[mi->m_2dEffectsID + n];
}

bool
CTrafficLights::ShouldCarStopForLight(CVehicle *vehicle, bool alwaysStop)
{
	if (gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nNextPathNodeInfo].trafficLightType != 0) {
		if ((gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nNextPathNodeInfo].trafficLightDirection ||
				gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nNextPathNodeInfo].pathNodeIndex ==
					vehicle->AutoPilot.m_nNextRouteNode) &&
			(!gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nNextPathNodeInfo].trafficLightDirection ||
				gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nNextPathNodeInfo].pathNodeIndex !=
					vehicle->AutoPilot.m_nNextRouteNode))
			if (alwaysStop ||
				gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nNextPathNodeInfo].trafficLightType == 1 &&
					LightForCars1() != CAR_LIGHTS_GREEN ||
				gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nNextPathNodeInfo].trafficLightType == 2 &&
					LightForCars2() != CAR_LIGHTS_GREEN) {
				float dist = (vehicle->GetPosition().x -
								 gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nNextPathNodeInfo].GetX()) *
						(gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nNextPathNodeInfo].dirX / 100.0f) +
					(vehicle->GetPosition().y -
						gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nNextPathNodeInfo].GetY()) *
						(gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nNextPathNodeInfo].dirY / 100.0f);
				if (vehicle->AutoPilot.m_nNextDirection == -1) {
					if (dist > 0.0f && dist < 8.0f)
						return true;
				} else {
					if (dist < 0.0f && dist > -8.0f)
						return true;
				}
			}
	}
	if (gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nCurrentPathNodeInfo].trafficLightType != 0) {
		if ((gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nCurrentPathNodeInfo].trafficLightDirection ||
				gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nCurrentPathNodeInfo].pathNodeIndex ==
					vehicle->AutoPilot.m_nCurrentRouteNode) &&
			(!gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nCurrentPathNodeInfo].trafficLightDirection ||
				gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nCurrentPathNodeInfo].pathNodeIndex !=
					vehicle->AutoPilot.m_nCurrentRouteNode))
			if (alwaysStop ||
				gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nCurrentPathNodeInfo].trafficLightType == 1 &&
					LightForCars1() != CAR_LIGHTS_GREEN ||
				gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nCurrentPathNodeInfo].trafficLightType == 2 &&
					LightForCars2() != CAR_LIGHTS_GREEN) {
				float dist = (vehicle->GetPosition().x -
								 gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nCurrentPathNodeInfo].GetX()) *
						(gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nCurrentPathNodeInfo].dirX / 100.0f) +
					(vehicle->GetPosition().y -
						gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nCurrentPathNodeInfo].GetY()) *
						(gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nCurrentPathNodeInfo].dirY / 100.0f);
				if (vehicle->AutoPilot.m_nCurrentDirection == -1) {
					if (dist > 0.0f && dist < 8.0f)
						return true;
				} else {
					if (dist < 0.0f && dist > -8.0f)
						return true;
				}
			}
	}
	if (vehicle->GetStatus() == STATUS_PHYSICS) {
		if (gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nPreviousPathNodeInfo].trafficLightType != 0) {
			if ((gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nPreviousPathNodeInfo].trafficLightDirection ||
					gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nPreviousPathNodeInfo].pathNodeIndex ==
						vehicle->AutoPilot.m_nPrevRouteNode) &&
				(!gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nPreviousPathNodeInfo].trafficLightDirection ||
					gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nPreviousPathNodeInfo].pathNodeIndex !=
						vehicle->AutoPilot.m_nPrevRouteNode))
				if (alwaysStop ||
					gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nPreviousPathNodeInfo].trafficLightType == 1 &&
						LightForCars1() != CAR_LIGHTS_GREEN ||
					gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nPreviousPathNodeInfo].trafficLightType == 2 &&
						LightForCars2() != CAR_LIGHTS_GREEN) {
					float dist = (vehicle->GetPosition().x -
									 gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nPreviousPathNodeInfo].GetX()) *
							(gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nPreviousPathNodeInfo].dirX / 100.0f) +
						(vehicle->GetPosition().y -
							gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nPreviousPathNodeInfo].GetY()) *
							(gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nPreviousPathNodeInfo].dirY / 100.0f);
					if (vehicle->AutoPilot.m_nPreviousDirection == -1) {
						if (dist > 0.0f && dist < 6.0f)
							return true;
					} else {
						if (dist < 0.0f && dist > -6.0f)
							return true;
					}
				}
		}
	}
	return false;
}

int32
CTrafficLights::LightForCars1()
{
	if (CWeather::Wind > 1.1f || bGreenLightsCheat)
		return CAR_LIGHTS_GREEN;

	uint32 period = CTimer::GetTimeInMilliseconds() % 32768 / 2;
	if (period < 5000)
		return CAR_LIGHTS_GREEN;
	else if (period < 5000 + 1000)
		return CAR_LIGHTS_YELLOW;
	else
		return CAR_LIGHTS_RED;
}

int32
CTrafficLights::LightForCars2()
{
	if (CWeather::Wind > 1.1f || bGreenLightsCheat)
		return CAR_LIGHTS_GREEN;

	uint32 period = CTimer::GetTimeInMilliseconds() % 32768 / 2;
	if (period < 6000)
		return CAR_LIGHTS_RED;
	else if (period < 12000 - 1000)
		return CAR_LIGHTS_GREEN;
	else if (period < 12000)
		return CAR_LIGHTS_YELLOW;
	else
		return CAR_LIGHTS_RED;
}

int32
CTrafficLights::LightForCars1_Visual()
{
	if (CWeather::Wind > 1.1f) {
		if (CTimer::GetTimeInMilliseconds() & 0x400)
			return CAR_LIGHTS_NONE;
		return CAR_LIGHTS_YELLOW;
	}
	return LightForCars1();
}

int32
CTrafficLights::LightForCars2_Visual()
{
	if (CWeather::Wind > 1.1f) {
		if (CTimer::GetTimeInMilliseconds() & 0x400)
			return CAR_LIGHTS_NONE;
		return CAR_LIGHTS_YELLOW;
	}
	return LightForCars2();
}

int32
CTrafficLights::LightForPeds()
{
	uint32 period = CTimer::GetTimeInMilliseconds() % 32768 / 2;

	if (period < 12000)
		return PED_LIGHTS_DONT_WALK;
	else if (period < 16384 - 1000)
		return PED_LIGHTS_WALK;
	else
		return PED_LIGHTS_WALK_BLINK;
}

void
CTrafficLights::DisplayActualLight(CEntity *ent)
{
	CVector pos1, pos2, pos;
	int32 r, g, b;
	int32 id;
	int32 phase;

	if (ent->GetUp().z < 0.96f || ent->bRenderDamaged != 0)
		return;

	if (FindTrafficLightType(ent) == 1)
		phase = LightForCars1_Visual();
	else
		phase = LightForCars2_Visual();

	CBaseModelInfo *mi = CModelInfo::GetModelInfo(ent->GetModelIndex());

	if (ent->GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS) {
		float x = Get2dEffect(mi, 0)->pos.x;
		float yMin, yMax, zMin, zMax;
		yMin = yMax = Get2dEffect(mi, 0)->pos.y;
		zMin = zMax = Get2dEffect(mi, 0)->pos.z;
		for (int32 i = 1; i < 6; i++) {
			yMin = Min(yMin, Get2dEffect(mi, i)->pos.y);
			yMax = Max(yMax, Get2dEffect(mi, i)->pos.y);
			zMin = Min(zMin, Get2dEffect(mi, i)->pos.z);
			zMax = Max(zMax, Get2dEffect(mi, i)->pos.z);
		}

		switch (phase) {
		case CAR_LIGHTS_GREEN:
			r = 0;
			g = 255;
			b = 0;
			pos1 = *ent * CVector(x, yMax, zMin);
			pos2 = *ent * CVector(x, yMin, zMin);
			id = 0;
			break;
		case CAR_LIGHTS_YELLOW:
			r = 255;
			g = 128;
			b = 0;
			pos1 = *ent * CVector(x, yMax, (zMin + zMax) * 0.5f);
			pos2 = *ent * CVector(x, yMin, (zMin + zMax) * 0.5f);
			id = 1;
			break;
		case CAR_LIGHTS_RED:
			r = 255;
			g = 0;
			b = 0;
			pos1 = *ent * CVector(x, yMax, zMax);
			pos2 = *ent * CVector(x, yMin, zMax);
			id = 2;
			break;
		default:
			pos1 = *ent * CVector(x, yMax, (zMin + zMax) * 0.5f);
			pos2 = *ent * CVector(x, yMin, (zMin + zMax) * 0.5f);
			return;
		}

		float fRed = r, fGreen = g, fBlue = b;
		if (CWeather::TrafficLightsBrightness > 0.5f)
			CPointLights::AddLight(CPointLights::LIGHT_POINT, pos1, CVector(0.0f, 0.0f, 0.0f), 8.0f, fRed / 256.0f,
				fGreen / 256.0f, fBlue / 256.0f, CPointLights::FOG_NORMAL, true);

		if (CWeather::TrafficLightsBrightness > 0.05f)
			CShadows::StoreStaticShadow((uintptr)ent, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos1, 8.0f, 0.0f,
				0.0f, -8.0f, 128,
				fRed * CWeather::TrafficLightsBrightness * pTimeCycle->m_fCurrentLightsOnGroundBrightness / 8.0f,
				fGreen * CWeather::TrafficLightsBrightness * pTimeCycle->m_fCurrentLightsOnGroundBrightness / 8.0f,
				fBlue * CWeather::TrafficLightsBrightness * pTimeCycle->m_fCurrentLightsOnGroundBrightness / 8.0f,
				12.0f, 1.0f, 40.0f, false, 0.0f);

		if (DotProduct(TheCamera.GetForward(), ent->GetForward()) < 0.0f)
			CCoronas::RegisterCorona((uintptr)ent + id, fRed * (pTimeCycle->GetSpriteBrightness() * 0.7f),
				fGreen * (pTimeCycle->GetSpriteBrightness() * 0.7f), fBlue * (pTimeCycle->GetSpriteBrightness() * 0.7f),
				255, pos1, 1.75f, 50.0f, CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
		else
			CCoronas::RegisterCorona((uintptr)ent + id + 3, fRed * (pTimeCycle->GetSpriteBrightness() * 0.7f),
				fGreen * (pTimeCycle->GetSpriteBrightness() * 0.7f), fBlue * (pTimeCycle->GetSpriteBrightness() * 0.7f),
				255, pos2, 1.75f, 50.0f, CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);

		CBrightLights::RegisterOne(
			pos1, ent->GetUp(), ent->GetRight(), CVector(0.0f, 0.0f, 0.0f), id + BRIGHTLIGHT_TRAFFIC_GREEN, 0, 0, 0);
		CBrightLights::RegisterOne(
			pos2, ent->GetUp(), -ent->GetRight(), CVector(0.0f, 0.0f, 0.0f), id + BRIGHTLIGHT_TRAFFIC_GREEN, 0, 0, 0);

		phase = LightForPeds();
		if (phase == PED_LIGHTS_DONT_WALK) {
			CShinyTexts::RegisterOne(*ent * CVector(2.7f, 0.706f, -0.127f), *ent * CVector(2.7f, 1.256f, -0.127f),
				*ent * CVector(2.7f, 0.706f, -0.40166664f), *ent * CVector(2.7f, 1.256f, -0.40166664f), 1.0f, 0.0f,
				0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, SHINYTEXT_WALK, 255, 0, 0, 60.0f);
		} else if (phase == PED_LIGHTS_WALK || CTimer::GetTimeInMilliseconds() & 0x100) {
			CShinyTexts::RegisterOne(*ent * CVector(2.7f, 0.706f, -0.40166664f),
				*ent * CVector(2.7f, 1.256f, -0.40166664f), *ent * CVector(2.7f, 0.706f, -0.539f),
				*ent * CVector(2.7f, 1.256f, -0.539f), 1.0f, 0.5f, 0.0f, 0.5f, 1.0f, 1.0f, 0.0f, 1.0f, SHINYTEXT_WALK,
				255, 255, 255, 60.0f);
		}
	} else if (ent->GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_VERTICAL) {
		switch (phase) {
		case CAR_LIGHTS_GREEN:
			r = 0;
			g = 255;
			b = 0;
			id = 0;
			pos1 = *ent * Get2dEffect(mi, 2)->pos;
			break;
		case CAR_LIGHTS_YELLOW:
			r = 255;
			g = 128;
			b = 0;
			id = 1;
			pos1 = *ent * Get2dEffect(mi, 1)->pos;
			break;
		case CAR_LIGHTS_RED:
			r = 255;
			g = 0;
			b = 0;
			id = 2;
			pos1 = *ent * Get2dEffect(mi, 0)->pos;
			break;
		default: pos1 = *ent * Get2dEffect(mi, 1)->pos; return;
		}

		CBrightLights::RegisterOne(
			pos1, ent->GetUp(), ent->GetRight(), CVector(0.0f, 0.0f, 0.0f), id + BRIGHTLIGHT_TRAFFIC_GREEN, 0, 0, 0);

		if (CWeather::TrafficLightsBrightness > 0.5f)
			CPointLights::AddLight(CPointLights::LIGHT_POINT, pos1, CVector(0.0f, 0.0f, 0.0f), 8.0f, r / 256.0f,
				g / 256.0f, b / 256.0f, CPointLights::FOG_NORMAL, true);

		if (CWeather::TrafficLightsBrightness > 0.05f)
			CShadows::StoreStaticShadow((uintptr)ent, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos1, 8.0f, 0.0f,
				0.0f, -8.0f, 128,
				r * CWeather::TrafficLightsBrightness * pTimeCycle->m_fCurrentLightsOnGroundBrightness / 8.0f,
				g * CWeather::TrafficLightsBrightness * pTimeCycle->m_fCurrentLightsOnGroundBrightness / 8.0f,
				b * CWeather::TrafficLightsBrightness * pTimeCycle->m_fCurrentLightsOnGroundBrightness / 8.0f, 12.0f,
				1.0f, 40.0f, false, 0.0f);

		if (DotProduct(TheCamera.GetForward(), ent->GetForward()) < 0.0f)
			CCoronas::RegisterCorona((uintptr)ent + id, r * (pTimeCycle->GetSpriteBrightness() * 0.7f),
				g * (pTimeCycle->GetSpriteBrightness() * 0.7f), b * (pTimeCycle->GetSpriteBrightness() * 0.7f), 255,
				pos1, 1.75f, 50.0f, CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
	} else if (ent->GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI ||
		ent->GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_TWOVERTICAL) {
		if (ent->GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI) {
			switch (phase) {
			case CAR_LIGHTS_GREEN:
				r = 0;
				g = 255;
				b = 0;
				id = 0;
				pos1 = *ent * Get2dEffect(mi, 4)->pos;
				pos2 = *ent * Get2dEffect(mi, 5)->pos;
				break;
			case CAR_LIGHTS_YELLOW:
				r = 255;
				g = 128;
				b = 0;
				id = 1;
				pos1 = *ent * Get2dEffect(mi, 2)->pos;
				pos2 = *ent * Get2dEffect(mi, 3)->pos;
				break;
			case CAR_LIGHTS_RED:
				r = 255;
				g = 0;
				b = 0;
				id = 2;
				pos1 = *ent * Get2dEffect(mi, 0)->pos;
				pos2 = *ent * Get2dEffect(mi, 1)->pos;
				break;
			default:
				pos1 = *ent * Get2dEffect(mi, 2)->pos;
				pos2 = *ent * Get2dEffect(mi, 3)->pos;
				return;
			}
		} else {
			switch (phase) {
			case CAR_LIGHTS_GREEN:
				r = 0;
				g = 255;
				b = 0;
				id = 0;
				pos1 = *ent * Get2dEffect(mi, 2)->pos;
				pos2 = *ent * Get2dEffect(mi, 5)->pos;
				break;
			case CAR_LIGHTS_YELLOW:
				r = 255;
				g = 128;
				b = 0;
				id = 1;
				pos1 = *ent * Get2dEffect(mi, 1)->pos;
				pos2 = *ent * Get2dEffect(mi, 4)->pos;
				break;
			case CAR_LIGHTS_RED:
				r = 255;
				g = 0;
				b = 0;
				id = 2;
				pos1 = *ent * Get2dEffect(mi, 0)->pos;
				pos2 = *ent * Get2dEffect(mi, 3)->pos;
				break;
			default:
				pos1 = *ent * Get2dEffect(mi, 1)->pos;
				pos2 = *ent * Get2dEffect(mi, 4)->pos;
				return;
			}
		}
		pos = (pos1 + pos2) * 0.5f;

		if (id >= 0) {
			CBrightLights::RegisterOne(pos1, ent->GetUp(), ent->GetRight(), CVector(0.0f, 0.0f, 0.0f),
				id + BRIGHTLIGHT_TRAFFIC_GREEN, 0, 0, 0);
			CBrightLights::RegisterOne(pos2, ent->GetUp(), ent->GetRight(), CVector(0.0f, 0.0f, 0.0f),
				id + BRIGHTLIGHT_TRAFFIC_GREEN, 0, 0, 0);
		}

		if (CWeather::TrafficLightsBrightness > 0.5f)
			CPointLights::AddLight(CPointLights::LIGHT_POINT, pos, CVector(0.0f, 0.0f, 0.0f), 10.0f, r / 256.0f,
				g / 256.0f, b / 256.0f, CPointLights::FOG_NORMAL, true);

		if (CWeather::TrafficLightsBrightness > 0.05f)
			CShadows::StoreStaticShadow((uintptr)ent, SHADOWTYPE_ADDITIVE, gpShadowExplosionTex, &pos, 10.0f, 0.0f,
				0.0f, -10.0f, 128,
				r * CWeather::TrafficLightsBrightness * pTimeCycle->m_fCurrentLightsOnGroundBrightness / 8.0f,
				g * CWeather::TrafficLightsBrightness * pTimeCycle->m_fCurrentLightsOnGroundBrightness / 8.0f,
				b * CWeather::TrafficLightsBrightness * pTimeCycle->m_fCurrentLightsOnGroundBrightness / 8.0f, 12.0f,
				1.0f, 40.0f, false, 0.0f);

		if (id >= 0) {
			if (DotProduct(TheCamera.GetForward(), ent->GetForward()) > 0.0f)
				CCoronas::RegisterCorona((uintptr)ent + id, r * (pTimeCycle->GetSpriteBrightness() * 0.7f),
					g * (pTimeCycle->GetSpriteBrightness() * 0.7f), b * (pTimeCycle->GetSpriteBrightness() * 0.7f), 255,
					pos1, 1.75f, 50.0f, CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
			else
				CCoronas::RegisterCorona((uintptr)ent + id, r * (pTimeCycle->GetSpriteBrightness() * 0.7f),
					g * (pTimeCycle->GetSpriteBrightness() * 0.7f), b * (pTimeCycle->GetSpriteBrightness() * 0.7f), 255,
					pos2, 1.75f, 50.0f, CCoronas::TYPE_STAR, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
		}
	}
}

bool
CTrafficLights::ShouldCarStopForBridge(CVehicle *vehicle)
{
	if (gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nNextPathNodeInfo].bBridgeLights &&
		!gpThePaths->m_carPathLinks[vehicle->AutoPilot.m_nCurrentPathNodeInfo].bBridgeLights)
		return true;
	return false;
}

int32
CTrafficLights::FindTrafficLightType(CEntity *light)
{
	float orientation = CGeneral::GetATanOfXY(light->GetForward().x, light->GetForward().y) * (180.0f / PI);

	if ((orientation > 60.0f && orientation < 60.0f + 90.0f) || (orientation > 240.0f && orientation < 240.0f + 90.0f))
		return 1;
	return 2;
}
