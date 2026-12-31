// CDraw: field of view and aspect ratio. The other small functions are inline in render.h
#include "render.h"
#include "frontend.h"

float CDraw::ms_fFOV = 45.0f;
float CDraw::ms_fAspectRatio = 0.0f;

void
CDraw::SetFOV(float fov)
{
	ms_fFOV = fov;
}

float
CDraw::CalculateAspectRatio()
{
	ms_fAspectRatio = 0.0f;
	if (CMenuManager::m_PrefsFogLightEffects)
		ms_fAspectRatio = 16.0f / 9.0f;
	else
		ms_fAspectRatio = 4.0f / 3.0f;
	REPLAY(if (CMenuManager::m_PrefsFogLightEffects) ms_fAspectRatio = PictureAspect();)
	return ms_fAspectRatio;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
uint8 CDraw::FadeRed = 0; // 0x3D5410
uint8 CDraw::FadeGreen = 0; // 0x3D5411
uint8 CDraw::FadeBlue = 0; // 0x3D5412
uint8 CDraw::FadeValue = 0; // 0x3D5413
float CDraw::ms_fLODDistance; // 0x3D9E1C
float CDraw::ms_fNearClipZ; // 0x3D9E20
float CDraw::ms_fFarClipZ; // 0x3D9E24
