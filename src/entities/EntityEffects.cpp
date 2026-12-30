// CEntity functions that lived in ParticleObject.cpp, Coronas.cpp and Occlusion.cpp in the older games
#include "effects.h"

inline C2dEffect *Get2dEffect(CBaseModelInfo *mi, int n)
{
	return mi->m_2dEffectsID >= 0 ? &Get2dEffects()[mi->m_2dEffectsID + n] : nil;
}

void
CEntity::AddSteamsFromGround(CVector *unused)
{
	int i;
	CBaseModelInfo *mi = CModelInfo::GetModelInfo(GetModelIndex());
	for(i = 0; i < mi->m_num2dEffects; i++){
		C2dEffect *effect = Get2dEffect(mi, i);
		if(effect->type != EFFECT_PARTICLE)
			continue;
		CVector pos = *this * effect->pos;
		CVector dir(effect->particle.dir);
		switch(effect->particle.particleType){
		case 0:
			CParticleObject::AddObject(POBJECT_PAVEMENT_STEAM, pos, dir, effect->particle.scale, false);
			break;
		case 1:
			CParticleObject::AddObject(POBJECT_WALL_STEAM, pos, dir, effect->particle.scale, false);
			break;
		case 4:
			CParticleObject::AddObject(POBJECT_DARK_SMOKE, pos, dir, effect->particle.scale, false);
			break;
		case 2:
			CParticleObject::AddObject(POBJECT_DRY_ICE, pos, effect->particle.scale, false);
			break;
		case 3:
			CParticleObject::AddObject(POBJECT_SMALL_FIRE, pos, dir, effect->particle.scale, false);
			break;
		case 5:
			CParticleObject::AddObject(POBJECT_WATER_FOUNTAIN_VERT, pos, dir, effect->particle.scale, false);
			break;
		case 6:
			CParticleObject::AddObject(POBJECT_WATER_FOUNTAIN_HORIZ, pos, dir, effect->particle.scale, false);
			break;
		}
	}
}

bool
CEntity::IsEntityOccluded()
{
	CVector coors;
	float width, height;

	if(COcclusion::NumActiveOccluders == 0)
		return false;

	CVector centre;
	GetBoundCentre(centre);
	if(CalcScreenCoors(centre, &coors, &width, &height)){
		float area = Max(width, height) * GetBoundRadius() * 0.9f;

		for(int i = 0; i < COcclusion::NumActiveOccluders; i++){
			if(coors.z - GetBoundRadius() * 0.85f > COcclusion::aActiveOccluders[i].radius){
				if(COcclusion::aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, area))
					return true;
				if(COcclusion::aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f)){
					CVector min = *this * CModelInfo::GetColModel(m_modelIndex)->boundingBox.min;
					CVector max = *this * CModelInfo::GetColModel(m_modelIndex)->boundingBox.max;
					bool visible = false;
					// one corner outside the occluder is enough to see the entity
					if(CalcScreenCoors(min, &coors)){
						visible = false;
						if(!COcclusion::aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f))
							visible = true;
					}
					if(visible)
						continue;
					if(CalcScreenCoors(CVector(max.x, max.y, min.z), &coors)){
						visible = false;
						if(!COcclusion::aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f))
							visible = true;
					}
					if(visible)
						continue;
					if(CalcScreenCoors(CVector(max.x, min.y, max.z), &coors)){
						visible = false;
						if(!COcclusion::aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f))
							visible = true;
					}
					if(visible)
						continue;
					if(CalcScreenCoors(CVector(min.x, max.y, max.z), &coors)){
						visible = false;
						if(!COcclusion::aActiveOccluders[i].IsPointWithinOcclusionArea(coors.x, coors.y, 0.0f))
							visible = true;
					}
					if(visible)
						continue;
					return true;
				}
			}
		}
		return false;
	}
	return false;
}

// name ours: the time is a value and the seed a reference in the original, whatever the source looked like
inline uint32 FlickerValue(uint32 time, const uint16 &seed) { return time ^ seed; }

void
CEntity::ProcessLightsForEntity()
{
	int i;
	CBaseModelInfo *mi;
	CVector pos;
	bool lightOn, lightFlickering;

	if(bRenderDamaged == true || bIsVisible == false || uz < 0.96f)
		return;

	mi = CModelInfo::GetModelInfo(GetModelIndex());
	for(i = 0; i < mi->m_num2dEffects; i++){
		C2dEffect *effect = Get2dEffect(mi, i);

		switch(effect->type){
		case EFFECT_LIGHT:
			pos = *this * effect->pos;

			lightOn = false;
			lightFlickering = false;
			switch(effect->light.lightType){
			case LIGHT_ON:
				lightOn = true;
				break;
			case LIGHT_ON_NIGHT:
				if(CClock::GetHours() > 18 || CClock::GetHours() < 7)
					lightOn = true;
				break;
			case LIGHT_FLICKER:
				if(FlickerValue(CTimer::GetTimeInMilliseconds(), m_randomSeed) & 0x60)
					lightOn = true;
				else
					lightFlickering = true;
				if((CTimer::GetTimeInMilliseconds()>>11 ^ m_randomSeed) & 3)
					lightOn = true;
				break;
			case LIGHT_FLICKER_NIGHT:
				if(CClock::GetHours() > 18 || CClock::GetHours() < 7 || CWeather::WetRoads > 0.5f){
					if(FlickerValue(CTimer::GetTimeInMilliseconds(), m_randomSeed) & 0x60)
						lightOn = true;
					else
						lightFlickering = true;
					if((CTimer::GetTimeInMilliseconds()>>11 ^ m_randomSeed) & 3)
						lightOn = true;
				}
				break;
			case LIGHT_FLASH1:
				if((CTimer::GetTimeInMilliseconds() + i*0x80) & 0x200)
					lightOn = true;
				break;
			case LIGHT_FLASH1_NIGHT:
				if(CClock::GetHours() > 18 || CClock::GetHours() < 7)
					if((CTimer::GetTimeInMilliseconds() + i*0x80) & 0x200)
						lightOn = true;
				break;
			case LIGHT_FLASH2:
				if((CTimer::GetTimeInMilliseconds() + i*0x100) & 0x400)
					lightOn = true;
				break;
			case LIGHT_FLASH2_NIGHT:
				if(CClock::GetHours() > 18 || CClock::GetHours() < 7)
					if((CTimer::GetTimeInMilliseconds() + i*0x100) & 0x400)
						lightOn = true;
				break;
			case LIGHT_FLASH3:
				if((CTimer::GetTimeInMilliseconds() + i*0x200) & 0x800)
					lightOn = true;
				break;
			case LIGHT_FLASH3_NIGHT:
				if(CClock::GetHours() > 18 || CClock::GetHours() < 7)
					if((CTimer::GetTimeInMilliseconds() + i*0x200) & 0x800)
						lightOn = true;
				break;
			case LIGHT_RANDOM_FLICKER:
				if((uint8)m_randomSeed <= 16){
					if((CTimer::GetTimeInMilliseconds() ^ m_randomSeed*8) & 0x60)
						lightOn = true;
					else
						lightFlickering = true;
					if((CTimer::GetTimeInMilliseconds()>>11 ^ m_randomSeed) & 3)
						lightOn = true;
				}else
					lightOn = true;
				break;
			case LIGHT_RANDOM_FLICKER_NIGHT:
				if(CClock::GetHours() > 18 || CClock::GetHours() < 7){
					if((uint8)m_randomSeed <= 16){
						if((CTimer::GetTimeInMilliseconds() ^ m_randomSeed*8) & 0x60)
							lightOn = true;
						else
							lightFlickering = true;
						if((CTimer::GetTimeInMilliseconds()>>11 ^ m_randomSeed) & 3)
							lightOn = true;
					}else
						lightOn = true;
				}
				break;
			case LIGHT_BRIDGE_FLASH1:
				if(CBridge::ShouldLightsBeFlashing() && CTimer::GetTimeInMilliseconds() & 0x200)
					lightOn = true;
				break;
			case LIGHT_BRIDGE_FLASH2:
				if(CBridge::ShouldLightsBeFlashing() && (CTimer::GetTimeInMilliseconds() & 0x1FF) < 60)
					lightOn = true;
				break;
			}

			if(effect->light.flags & LIGHTFLAG_HIDE_OBJECT){
				if(lightOn)
					bDoNotRender = false;
				else
					bDoNotRender = true;
				return;
			}

			// Corona
			if(lightOn)
				CCoronas::RegisterCorona((uintptr)this + i,
					effect->col.r, effect->col.g, effect->col.b, 255,
					pos, effect->light.size, effect->light.dist,
					effect->light.corona, effect->light.flareType, effect->light.roadReflection,
					effect->light.flags & LIGHTFLAG_LOSCHECK, CCoronas::STREAK_OFF, 0.0f,
					!!(effect->light.flags & LIGHTFLAG_LONG_DIST));
			else if(lightFlickering)
				CCoronas::RegisterCorona((uintptr)this + i,
					0, 0, 0, 255,
					pos, effect->light.size, effect->light.dist,
					effect->light.corona, effect->light.flareType, effect->light.roadReflection,
					effect->light.flags & LIGHTFLAG_LOSCHECK, CCoronas::STREAK_OFF, 0.0f,
					!!(effect->light.flags & LIGHTFLAG_LONG_DIST));

			// Pointlight
			bool alreadyProcessedFog;
			alreadyProcessedFog = false;
			if(effect->light.range != 0.0f && lightOn){
				if(effect->col.r != 0 || effect->col.g != 0 || effect->col.b != 0){
					CPointLights::AddLight(CPointLights::LIGHT_POINT,
						pos, CVector(0.0f, 0.0f, 0.0f),
						effect->light.range,
						effect->col.r*pTimeCycle->GetSpriteBrightness()/256.0f,
						effect->col.g*pTimeCycle->GetSpriteBrightness()/256.0f,
						effect->col.b*pTimeCycle->GetSpriteBrightness()/256.0f,
						(effect->light.flags & LIGHTFLAG_FOG) >> 1,
						true);
					alreadyProcessedFog = true;
				}else
					CPointLights::AddLight(CPointLights::LIGHT_POINT,
						pos, CVector(0.0f, 0.0f, 0.0f),
						effect->light.range,
						0.0f, 0.0f, 0.0f,
						CPointLights::FOG_NONE, true);
			}

			if(!alreadyProcessedFog){
				if(effect->light.flags & LIGHTFLAG_FOG_ALWAYS){
					CPointLights::AddLight(CPointLights::LIGHT_FOGONLY_ALWAYS,
						pos, CVector(0.0f, 0.0f, 0.0f),
						0.0f,
						effect->col.r/256.0f, effect->col.g/256.0f, effect->col.b/256.0f,
						CPointLights::FOG_ALWAYS, true);
				}else if(effect->light.flags & LIGHTFLAG_FOG_NORMAL && lightOn && effect->light.range == 0.0f){
					CPointLights::AddLight(CPointLights::LIGHT_FOGONLY,
						pos, CVector(0.0f, 0.0f, 0.0f),
						0.0f,
						effect->col.r/256.0f, effect->col.g/256.0f, effect->col.b/256.0f,
						CPointLights::FOG_NORMAL, true);
				}
			}

			// Light shadow
			if(effect->light.shadowSize != 0.0f){
				if(lightOn){
					// the original limits a value to 1.0 here and does not use it; which one is not known any more
					float wetness = CWeather::WetRoads;
					if(wetness > 1.0f)
						wetness = 1.0f;
					CShadows::StoreStaticShadow((uintptr)this + i, CShadows::SHADOWTYPE_ADDITIVE,
						effect->light.shadow, &pos,
						effect->light.shadowSize, 0.0f,
						0.0f, -effect->light.shadowSize,
						128,
						effect->col.r, effect->col.g, effect->col.b,
						15.0f, 1.0f, 40.0f, false, 0.0f);
				}else if(lightFlickering){
					CShadows::StoreStaticShadow((uintptr)this + i, CShadows::SHADOWTYPE_ADDITIVE,
						effect->light.shadow, &pos,
						effect->light.shadowSize, 0.0f,
						0.0f, -effect->light.shadowSize,
						0, 0, 0, 0,
						15.0f, 1.0f, 40.0f, false, 0.0f);
				}
			}
			break;

		case EFFECT_SUNGLARE:
			if(CWeather::SunGlare >= 0.0f){
				pos = *this * effect->pos;
				CVector glareDir = pos - CVector(px, py, pz);
				glareDir.Normalise();
				CVector camDir = TheCamera.GetPosition() - pos;
				float dist = camDir.Magnitude();
				camDir *= 2.0f/dist;
				glareDir += camDir;
				glareDir.Normalise();
				float camAngle = -DotProduct(glareDir, pTimeCycle->m_VectorToSun[pTimeCycle->m_CurrentStoredValue]);
				if(camAngle > 0.0f){
					camAngle = sqrtf(camAngle) * CWeather::SunGlare;
					pos += camDir;
					CCoronas::RegisterCorona((uintptr)this + 33 + i,
						camAngle * (pTimeCycle->m_nCurrentSunCoreRed + 2*255)/3.0f,
						camAngle * (pTimeCycle->m_nCurrentSunCoreGreen + 2*255)/3.0f,
						camAngle * (pTimeCycle->m_nCurrentSunCoreBlue + 2*255)/3.0f,
						255,
						pos, 0.5f*CWeather::SunGlare*sqrtf(dist), 120.0f,
						CCoronas::TYPE_STAR, CCoronas::FLARE_NONE,
						CCoronas::REFLECTION_OFF, CCoronas::LOSCHECK_OFF,
						CCoronas::STREAK_OFF, 0.0f);
				}
			}
			break;
		}
	}
}

void
CEntity::PreRender()
{
	if(CModelInfo::GetModelInfo(GetModelIndex())->m_num2dEffects != 0)
		ProcessLightsForEntity();

	if(bHasPreRenderEffects == false)
		return;

	switch(m_type){
	case ENTITY_TYPE_BUILDING:
		if(bIsTreeModel == true){
			float dx = TheCamera.px - px;
			float dy = TheCamera.py - py;
			float dist = sqrtf(dx*dx + dy*dy);
			CObject::fDistToNearestTree = Min(CObject::fDistToNearestTree, dist);
			ModifyMatrixForTreeInWind();
		}
		break;
	case ENTITY_TYPE_OBJECT:
		if(GetModelIndex() == gpModelIndices->MI_COLLECTABLE1){
			CPickups::DoCollectableEffects(this);
			UpdateRW();
			UpdateRslNode();
		}else if(GetModelIndex() == gpModelIndices->MI_MONEY){
			CPickups::DoMoneyEffects(this);
			UpdateRW();
			UpdateRslNode();
		}else if(GetModelIndex() == gpModelIndices->MI_CARMINE ||
		         GetModelIndex() == gpModelIndices->MI_NAUTICALMINE ||
		         GetModelIndex() == gpModelIndices->MI_BRIEFCASE){
			if(((CObject*)this)->bIsPickup == true){
				CPickups::DoMineEffects(this);
				UpdateRW();
				UpdateRslNode();
			}
		}else if(GetModelIndex() == MI_MISSILE){
			CVector pos = GetPosition();
			float flicker = (base::Random() & 0xF)/(float)0x10;
			CShadows::StoreShadowToBeRendered(CShadows::SHADOWTYPE_ADDITIVE,
				gpShadowExplosionTex, &pos,
				8.0f, 0.0f, 0.0f, -8.0f,
				255, 200.0f*flicker, 160.0f*flicker, 120.0f*flicker,
				20.0f, false, 1.0f);
			CPointLights::AddLight(CPointLights::LIGHT_POINT,
				pos, CVector(0.0f, 0.0f, 0.0f),
				8.0f,
				1.0f*flicker,
				0.8f*flicker,
				0.6f*flicker,
				CPointLights::FOG_NONE, true);
			CCoronas::RegisterCorona((uintptr)this,
				255.0f*flicker, 220.0f*flicker, 190.0f*flicker, 255,
				pos, 6.0f*flicker, 80.0f, gpCoronaTexture[CCoronas::TYPE_STAR],
				CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
				CCoronas::LOSCHECK_OFF, CCoronas::STREAK_OFF, 0.0f);
		}else if(IsGlass(GetModelIndex())){
			PreRenderForGlassWindow();
		}else if(((CObject*)this)->bIsPickup == true){
			CPickups::DoPickUpEffects(this);
			UpdateRW();
			UpdateRslNode();
		}else if(GetModelIndex() == MI_GRENADE){
			CVector left, right;
			left = GetPosition() - 0.07f * TheCamera.GetRight();
			right = GetPosition() + 0.07f * TheCamera.GetRight();
			CMotionBlurStreaks::RegisterStreak((uintptr)this, 100, 100, 100, left, right);
		}else if(GetModelIndex() == MI_MOLOTOV){
			CVector left, right;
			left = GetPosition() - 0.07f * TheCamera.GetRight();
			right = GetPosition() + 0.07f * TheCamera.GetRight();
			CMotionBlurStreaks::RegisterStreak((uintptr)this, 0, 100, 0, left, right);
		}else if(GetModelIndex() == gpModelIndices->MI_BEACHBALL){
			if((TheCamera.GetPosition() - GetPosition()).Magnitude() < 50.0f){
				CVector pos = GetPosition();
				CShadows::StoreShadowToBeRendered(CShadows::SHADOWTYPE_DARK,
					gpShadowPedTex, &pos,
					0.4f, 0.0f, 0.0f, 0.4f,
					pTimeCycle->m_nCurrentShadowStrength,
					pTimeCycle->m_nCurrentShadowStrength,
					pTimeCycle->m_nCurrentShadowStrength,
					pTimeCycle->m_nCurrentShadowStrength,
					20.0f, false, 1.0f);
			}
		}
		// fall through
	case ENTITY_TYPE_DUMMY:
		if(GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS){
			CTrafficLights::DisplayActualLight(this);
			CShadows::StoreShadowForPole(this, 2.957f, 0.147f, 0.0f, 16.0f, 0.4f, 0);
		}else if(GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_VERTICAL){
			CTrafficLights::DisplayActualLight(this);
		}else if(GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_MIAMI){
			CTrafficLights::DisplayActualLight(this);
			CShadows::StoreShadowForPole(this, 4.819f, 1.315f, 0.0f, 16.0f, 0.4f, 0);
		}else if(GetModelIndex() == gpModelIndices->MI_TRAFFICLIGHTS_TWOVERTICAL){
			CTrafficLights::DisplayActualLight(this);
			CShadows::StoreShadowForPole(this, 7.503f, 0.0f, 0.0f, 16.0f, 0.4f, 0);
		}else if(GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS1)
			CShadows::StoreShadowForPole(this, 0.744f, 0.0f, 0.0f, 16.0f, 0.4f, 0);
		else if(GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS2)
			CShadows::StoreShadowForPole(this, 0.043f, 0.0f, 0.0f, 16.0f, 0.4f, 0);
		else if(GetModelIndex() == gpModelIndices->MI_SINGLESTREETLIGHTS3)
			CShadows::StoreShadowForPole(this, 1.143f, 0.145f, 0.0f, 16.0f, 0.4f, 0);
		else if(GetModelIndex() == gpModelIndices->MI_DOUBLESTREETLIGHTS)
			CShadows::StoreShadowForPole(this, 0.0f, -0.048f, 0.0f, 16.0f, 0.4f, 0);
		break;
	}
}
