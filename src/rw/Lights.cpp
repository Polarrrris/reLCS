// The lights of the scene (0x1841d8-0x185200) and what the display library keeps of them (0x355d58-0x356030).
// Names after Vice City; PSPLightsForElement and Apply... are new in LCS (names from the tables).
#include "lights.h"
#include "types.h"
#include "timecycle.h"
#include "coronas.h"
#include "weather.h"
#include "ZoneCull.h"
#include "frontend.h"
#include "mblur.h"
#include "animblend.h"

RslLight *pAmbient = nil; // 3d0b3c
RslLight *pDirect = nil; // 3d0b40
int32 NumExtraDirLightsInWorld = 0; // 3d0b44
float gAmbientScale = 1.0f; // 3d0b48, name ours; nothing changes it
RslLight *pExtraDirectionals[NUMEXTRADIRECTIONALS] = { nil }; // 38e1f0
RslRGBAReal FullLight = { 1.0f, 1.0f, 1.0f, 1.0f }; // 38e200

RslRGBAReal AmbientLightColourForFrame; // 40a170
RslRGBAReal AmbientLightColourForFrame_PedsCarsAndObjects; // 40a180
RslRGBAReal DirectionalLightColourForFrame; // 40a190
RslRGBAReal AmbientLightColour; // 40a1a0
RslRGBAReal DirectionalLightColour; // 40a1b0
int32 LightStrengths[NUMEXTRADIRECTIONALS]; // 40a1c0

extern uint32 gWorldDiffuse; // 3d9730

// The colour of the world (cWorldStream::Render)
void
UpdateAmbientColour(const RslRGBAReal &color)
{
	uint32 r = (uint32)(color.red * 255.0f * gAmbientScale);
	uint32 g = (uint32)(color.green * 255.0f * gAmbientScale);
	uint32 b = (uint32)(color.blue * 255.0f * gAmbientScale);
	gWorldDiffuse = (r << 16) + (g << 8) + b;
}

void
SetLightsWithTimeOfDayColour()
{
	RslMatrix mat;
	CVector vec1, vec2;

	if (pAmbient) {
		if (CMBlur::BlurOn) {
			AmbientLightColourForFrame.red = pTimeCycle->m_fCurrentAmbientRed_Bl * CCoronas::LightsMult;
			AmbientLightColourForFrame.green = pTimeCycle->m_fCurrentAmbientGreen_Bl * CCoronas::LightsMult;
			AmbientLightColourForFrame.blue = pTimeCycle->m_fCurrentAmbientBlue_Bl * CCoronas::LightsMult;
		} else {
			AmbientLightColourForFrame.red = pTimeCycle->m_fCurrentAmbientRed * CCoronas::LightsMult;
			AmbientLightColourForFrame.green = pTimeCycle->m_fCurrentAmbientGreen * CCoronas::LightsMult;
			AmbientLightColourForFrame.blue = pTimeCycle->m_fCurrentAmbientBlue * CCoronas::LightsMult;
		}
		if (CMBlur::BlurOn) {
			AmbientLightColourForFrame_PedsCarsAndObjects.red =
				pTimeCycle->m_fCurrentAmbientRed_Obj_Bl * CCoronas::LightsMult;
			AmbientLightColourForFrame_PedsCarsAndObjects.green =
				pTimeCycle->m_fCurrentAmbientGreen_Obj_Bl * CCoronas::LightsMult;
			AmbientLightColourForFrame_PedsCarsAndObjects.blue =
				pTimeCycle->m_fCurrentAmbientBlue_Obj_Bl * CCoronas::LightsMult;
		} else {
			AmbientLightColourForFrame_PedsCarsAndObjects.red =
				pTimeCycle->m_fCurrentAmbientRed_Obj * CCoronas::LightsMult;
			AmbientLightColourForFrame_PedsCarsAndObjects.green =
				pTimeCycle->m_fCurrentAmbientGreen_Obj * CCoronas::LightsMult;
			AmbientLightColourForFrame_PedsCarsAndObjects.blue =
				pTimeCycle->m_fCurrentAmbientBlue_Obj * CCoronas::LightsMult;
		}
		if (CWeather::LightningFlash && !CCullZones::CamNoRain()) {
			AmbientLightColourForFrame.red = AmbientLightColourForFrame.green = AmbientLightColourForFrame.blue = 1.0f;
			AmbientLightColourForFrame_PedsCarsAndObjects.red = AmbientLightColourForFrame_PedsCarsAndObjects.green =
				AmbientLightColourForFrame_PedsCarsAndObjects.blue = 1.0f;
		}
		UpdateAmbientColour(AmbientLightColourForFrame);
		RslLightSetColour(pAmbient, &AmbientLightColourForFrame);
	}
	if (pDirect) {
		DirectionalLightColourForFrame.red = pTimeCycle->m_fCurrentDirectionalRed * CCoronas::LightsMult;
		DirectionalLightColourForFrame.green = pTimeCycle->m_fCurrentDirectionalGreen * CCoronas::LightsMult;
		DirectionalLightColourForFrame.blue = pTimeCycle->m_fCurrentDirectionalBlue * CCoronas::LightsMult;
		RslLightSetColour(pDirect, &DirectionalLightColourForFrame);

		vec1 = CVector(0.0f, 0.0f, 1.0f);
		vec2 = CrossProduct(vec1, pTimeCycle->GetSunDirection());
		vec2.Normalise();
		vec1 = CrossProduct(vec2, pTimeCycle->GetSunDirection());
		RslV3 *at = &mat.at, *right = &mat.right, *up = &mat.up;
		at->x = -pTimeCycle->GetSunDirection().x;
		at->y = -pTimeCycle->GetSunDirection().y;
		at->z = -pTimeCycle->GetSunDirection().z;
		right->x = vec1.x;
		right->y = vec1.y;
		right->z = vec1.z;
		up->x = vec2.x;
		up->y = vec2.y;
		up->z = vec2.z;
		RslNodeTransform(RslLightGetNode(pDirect), &mat, rslCOMBINEREPLACE);
	}

	if (CMenuManager::m_PrefsBrightness > 256) {
		float f1 = 2.0f * (CMenuManager::m_PrefsBrightness / 256.0f - 1.0f) * 0.6f + 1.0f;
		float f2 = 3.0f * (CMenuManager::m_PrefsBrightness / 256.0f - 1.0f) * 0.6f + 1.0f;

		AmbientLightColourForFrame.red = Min(1.0f, AmbientLightColourForFrame.red * f2);
		AmbientLightColourForFrame.green = Min(1.0f, AmbientLightColourForFrame.green * f2);
		AmbientLightColourForFrame.blue = Min(1.0f, AmbientLightColourForFrame.blue * f2);
		AmbientLightColourForFrame_PedsCarsAndObjects.red =
			Min(1.0f, AmbientLightColourForFrame_PedsCarsAndObjects.red * f1);
		AmbientLightColourForFrame_PedsCarsAndObjects.green =
			Min(1.0f, AmbientLightColourForFrame_PedsCarsAndObjects.green * f1);
		AmbientLightColourForFrame_PedsCarsAndObjects.blue =
			Min(1.0f, AmbientLightColourForFrame_PedsCarsAndObjects.blue * f1);
		//! @bug takes the ambient colour, as in Vice City
		DirectionalLightColourForFrame.red = Min(1.0f, AmbientLightColourForFrame.red * f1);
		DirectionalLightColourForFrame.green = Min(1.0f, AmbientLightColourForFrame.green * f1);
		DirectionalLightColourForFrame.blue = Min(1.0f, AmbientLightColourForFrame.blue * f1);
	}
}

void
LightsCreate()
{
	RslRGBAReal color;

	pAmbient = RslLightCreate(rslLIGHTAMBIENT);
	RslLightSetFlags(pAmbient, rslLIGHTLIGHTELEMENTS);
	color.red = 0.25f;
	color.green = 0.25f;
	color.blue = 0.2f;
	RslLightSetColour(pAmbient, &color);

	pDirect = RslLightCreate(rslLIGHTDIRECTIONAL);
	RslLightSetFlags(pDirect, rslLIGHTLIGHTELEMENTS);
	color.red = 1.0f;
	color.green = 0.85f;
	color.blue = 0.45f;
	RslLightSetColour(pDirect, &color);
	RslLightSetRadius(pDirect, 2.0f);
	RslNode *node = RslNodeCreate();
	RslLightSetNode(pDirect, node);
	RslV3 axis;
	axis.x = 1.0f;
	axis.y = 1.0f;
	axis.z = 0.0f;
	RslNodeRotate(node, &axis, 160.0f, rslCOMBINEPRECONCAT);

	for (int16 i = 0; i < NUMEXTRADIRECTIONALS; i++) {
		pExtraDirectionals[i] = RslLightCreate(rslLIGHTDIRECTIONAL);
		RslLightSetFlags(pExtraDirectionals[i], 0);
		color.red = 1.0f;
		color.green = 0.5f;
		color.blue = 0.0f;
		RslLightSetColour(pExtraDirectionals[i], &color);
		RslLightSetRadius(pExtraDirectionals[i], 2.0f);
		RslLightSetNode(pExtraDirectionals[i], RslNodeCreate());
	}
}

void
WorldReplaceNormalLightsWithScorched(float l)
{
	RslRGBAReal color;
	color.red = l;
	color.green = l;
	color.blue = l;
	RslLightSetColour(pAmbient, &color);
	RslLightSetFlags(pDirect, 0);
}

void
AddAnExtraDirectionalLight(const CVector &dir, float red, float green, float blue)
{
	int32 strength = Max(Max(red, green), blue);
	int32 n = -1;
	if (NumExtraDirLightsInWorld < NUMEXTRADIRECTIONALS)
		n = NumExtraDirLightsInWorld;
	else {
		int32 weakest = strength;
		for (int32 i = 0; i < NUMEXTRADIRECTIONALS; i++)
			if (LightStrengths[i] < weakest) {
				weakest = LightStrengths[i];
				n = i;
			}
	}
	if (n < 0)
		return;

	RslRGBAReal color;
	color.red = red;
	color.green = green;
	color.blue = blue;
	RslLightSetColour(pExtraDirectionals[n], &color);
	RslV3 at;
	RslNode *node = RslLightGetNode(pExtraDirectionals[n]);
	at.x = -dir.x;
	at.y = -dir.y;
	at.z = -dir.z;
	RslNodeGetMatrix(node)->at = at;
	RslNodeUpdateObjects(node);
	RslLightSetFlags(pExtraDirectionals[n], rslLIGHTLIGHTELEMENTS);
	LightStrengths[n] = strength;
	NumExtraDirLightsInWorld = Min(NumExtraDirLightsInWorld + 1, (int32)NUMEXTRADIRECTIONALS);
}

void
RemoveExtraDirectionalLights()
{
	for (int32 i = 0; i < NumExtraDirLightsInWorld; i++)
		RslLightSetFlags(pExtraDirectionals[i], 0);
	NumExtraDirLightsInWorld = 0;
}

void
SetAmbientAndDirectionalColours(float f)
{
	AmbientLightColour.red = AmbientLightColourForFrame.red * f;
	AmbientLightColour.green = AmbientLightColourForFrame.green * f;
	AmbientLightColour.blue = AmbientLightColourForFrame.blue * f;
	DirectionalLightColour.red = DirectionalLightColourForFrame.red * f;
	DirectionalLightColour.green = DirectionalLightColourForFrame.green * f;
	DirectionalLightColour.blue = DirectionalLightColourForFrame.blue * f;
	RslLightSetColour(pAmbient, &AmbientLightColour);
	RslLightSetColour(pDirect, &DirectionalLightColour);
}

void
SetBrightMarkerColours(float f)
{
	AmbientLightColour.red = 0.6f;
	AmbientLightColour.green = 0.6f;
	AmbientLightColour.blue = 0.6f;
	DirectionalLightColour.red =
		DirectionalLightColourForFrame.red + (1.0f - DirectionalLightColourForFrame.red) * 0.4f;
	DirectionalLightColour.green =
		DirectionalLightColourForFrame.green + (1.0f - DirectionalLightColourForFrame.green) * 0.4f;
	DirectionalLightColour.blue =
		DirectionalLightColourForFrame.blue + (1.0f - DirectionalLightColourForFrame.blue) * 0.4f;
	RslLightSetColour(pAmbient, &AmbientLightColour);
	RslLightSetColour(pDirect, &DirectionalLightColour);
}

void
ReSetAmbientAndDirectionalColours()
{
	RslLightSetColour(pAmbient, &AmbientLightColourForFrame);
	UpdateAmbientColour(AmbientLightColourForFrame);
	RslLightSetColour(pDirect, &DirectionalLightColourForFrame);
}

void
DeActivateDirectional()
{
	RslLightSetFlags(pDirect, 0);
}

void
ActivateDirectional()
{
	RslLightSetFlags(pDirect, rslLIGHTLIGHTELEMENTS);
}

void
SetFullAmbient()
{
	RslLightSetColour(pAmbient, &FullLight);
}

void
SetAmbientColours()
{
	RslLightSetColour(pAmbient, &AmbientLightColourForFrame);
	UpdateAmbientColour(AmbientLightColourForFrame);
}

void
SetAmbientColoursForPedsCarsAndObjects()
{
	RslLightSetColour(pAmbient, &AmbientLightColourForFrame_PedsCarsAndObjects);
}

void
AndysTurnOffTheLights()
{
	cLightState *lights = GetDisplayState()->lights;
	lights->SetAmbient(0, 0, 0);
	for (int32 i = 0; i != 4; i++)
		lights->SetColour(i, 0, 0, 0);
}

void
ApplyAmbientLight(const RslLight *light, bool)
{
	if (light == nil)
		return;
	const RslRGBAReal *color = RslLightGetColour(light);
	uint32 b = (uint32)(color->blue * 255.0f);
	uint32 g = (uint32)(color->green * 255.0f);
	uint32 r = (uint32)(color->red * 255.0f);
	cLightState *lights = GetDisplayState()->lights;
	r *= 2;
	g *= 2;
	b *= 2;
	uint8 b8 = b < 256 ? b : 255, g8 = g < 256 ? g : 255, r8 = r < 256 ? r : 255;
	lights->SetAmbient(r8, g8, b8);
	lights->SetMaterial(255, 255, 255);
}

//! MAYBE: a helper of ours, whether the original had one is not known
inline void
ColourToBytes(const RslRGBAReal *color, uint32 &r, uint32 &g, uint32 &b)
{
	b = (uint32)(color->blue * 255.0f);
	g = (uint32)(color->green * 255.0f);
	r = (uint32)(color->red * 255.0f);
	b = b < 256 ? b : 255;
	g = g < 256 ? g : 255;
	r = r < 256 ? r : 255;
}

void
ApplyDirectionalLight(const RslLight *light, uint8 index, bool)
{
	RslMatrix *ltm = RslNodeGetLTM(RslLightGetNode(light));
	const RslRGBAReal *color = RslLightGetColour(light);
	RslV3 *ltmAt = &ltm->at;
	uint32 r, g, b;
	ColourToBytes(color, r, g, b);
	RslV3 dir; // bug: not used
	if (pTimeCycle->m_ExtraColourInter > 0.0f) {
		dir.x = -CWeather::ExtraColourLightDir.x;
		dir.y = -CWeather::ExtraColourLightDir.y;
		dir.z = -CWeather::ExtraColourLightDir.z;
	} else {
		dir.x = ltmAt->x;
		dir.y = ltmAt->y;
		dir.z = ltmAt->z;
	}
	cLightState *lights = GetDisplayState()->lights;
	tLightVector at;
	at.x = ltmAt->x;
	at.y = ltmAt->y;
	at.z = ltmAt->z;
	at.w = 1.0f;
	lights->SetDirection(index, at);
	lights->SetColour(index, r, g, b);
}

void
PSPLightsForElement(RslElement *element, bool unk)
{
	uint32 flags = RslGeometryGetLightFlags(RslElementGetGeometry(element));
	if (flags & 2) {
		if (RslLightGetFlags(pDirect) & rslLIGHTLIGHTELEMENTS) {
			ApplyAmbientLight(pAmbient, unk);
			ApplyDirectionalLight(pDirect, 0, unk);
			for (int32 i = 0; i < NumExtraDirLightsInWorld; i++)
				ApplyDirectionalLight(pExtraDirectionals[i], i + 1, unk);
		} else
			ApplyAmbientLight(pAmbient, unk);
	} else if (flags & 8) {
		RslRGBAReal white = { 1.0f, 1.0f, 1.0f, 1.0f };
		RslLightSetColour(pAmbient, &white);
		ApplyAmbientLight(pAmbient, unk);
	} else
		AndysTurnOffTheLights();
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
uint32 gWorldDiffuse; // 0x3D9730
