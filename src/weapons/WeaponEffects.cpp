// CWeaponEffects (0x2b6018-0x2b6850): the mark on the target
#include "types.h"
#include "weaponeffects.h"
#include "hsv.h"
#include "ped.h"
#include "render.h"
#include "sprite2d.h"
#include "texlist.h"
#include "timer.h"
#include "camera.h"
#include "frontend.h"
#include "math_vu.h"

int32 GetScreenWidth();  // 2d9ac0, names ours
int32 GetScreenHeight(); // 2d9ad0

static float gfRedScreen = -1.0f; // 3d72f8, name ours: a red screen that fades out. Nothing in the game ever starts it
RslTexture *gpCrossHairTex; // 3d99f4
RslTexture *gpCrossHairTexFirstPerson; // 3d99f8, name ours
CWeaponEffects gCrossHair;

CWeaponEffects::CWeaponEffects() {}

void
CWeaponEffects::Init()
{
	gfRedScreen = -1.0f;
	gCrossHair.m_bActive = false;
	gCrossHair.m_vecPos = CVector(0.0f, 0.0f, 0.0f);
	gCrossHair.m_fSize = 1.0f;
	gCrossHair.m_fRotation = 0.0f;
	gCrossHair.m_fRotationLimit = 0.0f;
	gCrossHair.m_fHealth = 0.0f;
	gCrossHair.m_colour.r = 255;
	gCrossHair.m_colour.g = 0;
	gCrossHair.m_colour.b = 0;
	gCrossHair.m_colour.a = 225;
	gCrossHair.m_pEntity = nil;

	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("particle"));
	gpCrossHairTex = RslTextureRead("triangle16", "triangle16m");
	CTexListStore::PopCurrentTexList();
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("hud"));
	gpCrossHairTexFirstPerson = RslTextureRead("siteM16", "siteM16");
	CTexListStore::PopCurrentTexList();
}

void
CWeaponEffects::MarkTarget(CVector pos, uint8 red, uint8 green, uint8 blue, uint8 alpha, float size, CEntity *entity)
{
	if (entity && entity != gCrossHair.m_pEntity) {
		gCrossHair.m_pEntity = entity;
		gCrossHair.m_bActive = true;
		gCrossHair.m_vecPos = pos;
		gCrossHair.m_colour.r = red;
		gCrossHair.m_colour.g = green;
		gCrossHair.m_colour.b = blue;
		gCrossHair.m_colour.a = alpha;
		gCrossHair.m_fSize = size;
		gCrossHair.m_fRotation = 0.0f;
		gCrossHair.m_fRotationLimit = 0.0f;
		gCrossHair.m_fHealth = 1.0f;
		float health = 1.0f;
		if (entity->IsPed()) {
			gCrossHair.m_colour.r = 0;
			gCrossHair.m_colour.g = 255;
			gCrossHair.m_colour.b = 0;
			gCrossHair.m_colour.a = 225;
			CPed *ped = (CPed *)entity;
			float maxHealth = ped->m_fMaxHealth;
			health = ped->m_fHealth / maxHealth;
		}
		gCrossHair.m_fHealth = FMax(health, 0.0f);
		cHSV hsv(gCrossHair.m_colour);
		hsv.v = gCrossHair.m_fHealth;
		gCrossHair.m_colour = hsv;
	}
}

void
CWeaponEffects::ClearCrossHair()
{
	gCrossHair.m_bActive = false;
	gCrossHair.m_pEntity = nil;
}

void
CWeaponEffects::Render()
{
	if (TheCamera.m_WideScreenOn)
		return;
	if (gfRedScreen >= 0.0f) {
		CSprite2d sprite;
		CRGBA colour;
		colour.r = 255;
		colour.g = 0;
		colour.b = 0;
		colour.a = (int32)FMin(gfRedScreen * 2.4f, 160.0f);
		sprite.Draw(0.0f, 0.0f, 480.0f, 272.0f, colour);
		gfRedScreen -= 0.9f * CTimer::GetTimeStep();
	}
	if (gCrossHair.m_bActive) {
		FindPlayerPed();
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		CVector out;
		if (gCrossHair.m_pEntity) {
			CVector pos(0.0f, 0.0f, 0.0f);
			float health = 1.0f;
			gCrossHair.m_vecPos = gCrossHair.m_pEntity->GetPosition();
			if (FindPlayerPed()->m_bFreeAim)
				pos = gCrossHair.m_vecPos;
			else {
				CEntity *entity = gCrossHair.m_pEntity;
				if (entity->IsPed()) {
					((CPed *)entity)->GetPedBoneWorldPosition(pos, 2);
					float maxHealth = ((CPed *)entity)->m_fMaxHealth;
					health = FMax(((CPed *)entity)->m_fHealth / maxHealth, 0.0f);
				} else if (entity->IsObject()) {
					CRect rect = entity->GetBoundRect();
					pos = gCrossHair.m_vecPos;
					pos.z -= (rect.top - rect.bottom) *
						0.33f; // the extent in y, not the height; negative, so this moves the cross up
				}
			}
			gCrossHair.m_vecPos.z = pos.z - (pos.z - gCrossHair.m_vecPos.z) * 0.5f;
			if (health < gCrossHair.m_fHealth) {
				cHSV hsv(gCrossHair.m_colour);
				gCrossHair.m_fHealth = FMax(gCrossHair.m_fHealth - 0.1f, 0.0f);
				hsv.v = gCrossHair.m_fHealth;
				gCrossHair.m_colour = hsv;
			}
		}
		float w, h;
		REPLAY(ReplayKey((uintptr)&gCrossHair);)
		if (CSprite::CalcScreenCoors(gCrossHair.m_vecPos, &out, &w, &h, true)) {
			if (FindPlayerPed()->m_bFreeAim) {
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCrossHairTexFirstPerson));
				int32 width = GetScreenWidth();
				int32 height = GetScreenHeight();
				CSprite::RenderOneXLUSprite_Rotate_Aspect(width >> 1, height >> 1, out.z,
					WIDE_LAYOUT(CMenuManager::m_PrefsUseWideScreen) ? 10.5f : 14.0f, 14.0f, gCrossHair.m_colour.r,
					gCrossHair.m_colour.g, gCrossHair.m_colour.b, 255, 1.0f / out.z, 0.0f, 255);
			} else {
				RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpCrossHairTex));
				float height = 10.0f - FMax(80.0f - w, 0.0f) * 0.08f;
				float width = 10.0f - FMax(80.0f - h, 0.0f) * 0.08f;
				height *= 0.8f;
				REPLAY(ReplayFlare(1.0f);)
				CSprite::RenderOneXLUSprite_Rotate_Dimension(out.x - w * 0.4f, out.y - h * 0.2f, out.z, width, height,
					gCrossHair.m_colour.r, gCrossHair.m_colour.g, gCrossHair.m_colour.b, 158, 1.0f / out.z,
					gCrossHair.m_fRotation + -0.8f, gCrossHair.m_colour.a);
				REPLAY(ReplayFlare(1.0f);)
				CSprite::RenderOneXLUSprite_Rotate_Dimension(out.x + w * 0.4f, out.y - h * 0.2f, out.z, width, height,
					gCrossHair.m_colour.r, gCrossHair.m_colour.g, gCrossHair.m_colour.b, 158, 1.0f / out.z,
					gCrossHair.m_fRotation + 3.9415927f, gCrossHair.m_colour.a);
				REPLAY(ReplayFlare(1.0f);)
				CSprite::RenderOneXLUSprite_Rotate_Dimension(out.x, out.y + h * 0.5f, out.z, width, height,
					gCrossHair.m_colour.r, gCrossHair.m_colour.g, gCrossHair.m_colour.b, 158, 1.0f / out.z,
					gCrossHair.m_fRotation + 1.5707964f, gCrossHair.m_colour.a);
				if (gCrossHair.m_fRotation > gCrossHair.m_fRotationLimit)
					gCrossHair.m_fRotation -= gCrossHair.m_fRotationLimit;
				else if (gCrossHair.m_fRotation < gCrossHair.m_fRotationLimit)
					gCrossHair.m_fRotation = 0.0f;
			}
		}
		REPLAY(ReplayKey(0);)
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
	}
}
