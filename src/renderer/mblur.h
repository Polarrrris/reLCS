// CMBlur: an object in LCS, not only static members
#pragma once
#include "rsl.h"
#include "rgba.h"

#include "rsl.h"
struct RslPixelData;
struct RslRect {
	int32 x, y, w, h;
};
struct cVertex2D;

enum FxType {
	FXTYPE_WATER1,
	FXTYPE_WATER2,
	FXTYPE_BLOOD1,
	FXTYPE_BLOOD2,
	FXTYPE_HEATHAZE,
	FXTYPE_SPLASH1,
	FXTYPE_SPLASH2,
	FXTYPE_SPLASH3
};

// names from Vice City. The numbers are proven by GetFinalColour, except for those of the types without a colour
enum {
	MOTION_BLUR_NONE = 0,
	MOTION_BLUR_SNIPER,
	MOTION_BLUR_LIGHT_SCENE,
	MOTION_BLUR_SECURITY_CAM,
	MOTION_BLUR_CUT_SCENE,
	MOTION_BLUR_INTRO,
	MOTION_BLUR_INTRO2,
	MOTION_BLUR_SNIPER_ZOOM,
	MOTION_BLUR_INTRO3,
	MOTION_BLUR_INTRO4,
	unk_MOTION_BLUR_12 = 12
};

class CMBlur {
public:
	int32 m_DrunkBlurRed, m_DrunkBlurGreen,
		m_DrunkBlurBlue; // 0x00 red, green, blue in place of the set below; -1: not used
	RslPixelData *pFrontBuffer; // 0x0C
	float Drunkness;  // 0x10
	int32 ms_bJustInitialised; // 0x14
	int32 pBufVertCount;  // 0x18
	int32 m_BlurRed, m_BlurGreen, m_BlurBlue, m_BlurAlpha; // 0x1C red -1: not used
	int32 BlurType;   // 0x2C MOTION_BLUR_*

	void SetDrunkBlur(int32 red, int32 green, int32 blue, int32 alpha)
	{
		m_DrunkBlurRed = red;
		m_DrunkBlurBlue = blue;
		m_DrunkBlurGreen = green;
		m_BlurAlpha = alpha;
	} // name ours

	static int32 BlurOn;

	CMBlur();
	void SetColour(int32 r, int32 g, int32 b)
	{
		m_BlurRed = 255 - r;
		m_BlurGreen = 255 - g;
		m_BlurBlue = 255 - b;
	}
	void ClearSniperBlur()
	{
		if (BlurType == MOTION_BLUR_SNIPER)
			BlurType = MOTION_BLUR_NONE;
	} // inline in CCamera::ClearPlayerWeaponMode, name ours
	float GetDrunkness() { return Drunkness; } // inline in CCamera::Process, the three names are ours
	// The setters give the colour along with the rest, as in SetMotionBlur of Vice City; here it is the colour that is
	// set already. The compiler takes such stores out after it has given out the registers, so only the registers show
	// them. Names of the setters ours
	void SetBlurColour(int32 red, int32 green, int32 blue)
	{
		m_BlurRed = red;
		m_BlurBlue = blue;
		m_BlurGreen = green;
	}
	void SetMotionBlur(int32 red, int32 green, int32 blue, int32 alpha, int32 type)
	{
		SetBlurColour(red, green, blue);
		m_BlurAlpha = alpha;
		BlurType = type;
	}
	void SetShakeBlur(int32 alpha)
	{
		BlurType = 11;
		m_BlurAlpha = alpha;
		SetBlurColour(m_BlurRed, m_BlurGreen, m_BlurBlue);
	}
	void ClearShakeBlur()
	{
		if (BlurType == 11)
			SetMotionBlur(m_BlurRed, m_BlurGreen, m_BlurBlue, -1, MOTION_BLUR_NONE);
	}
	void Reset();
	static void CreateImmediateModeData(RslCamera *cam, RslRect *rect);
	void CreateImmediateModeData(RslCamera *cam, RslRect *rect, cVertex2D *verts, RslRGBA color, float u1Off,
		float v1Off, float u2Off, float v2Off, float z, int32 fullTexture); // empty on the PS2
	void OverlayRender(RslCamera *cam, RslPixelData *raster, RslRGBA color, int32 type, int32 bluralpha);
	void OverlayRenderFx(RslCamera *cam, RslPixelData *frontBuf);
	void MotionBlurRender(RslCamera *cam);
	bool PosInside(RslRect *rect, float x1, float y1, float x2, float y2);
	bool CheckWithinHudArea(RslRect *rect);
	bool AddRenderFx(RslCamera *cam, RslRect *rect, float z, FxType type);
	bool MotionBlurOpen(RslCamera *cam);
	void SetDrunkBlur(float drunkness);
	void ClearDrunkBlur();
	RslRGBA GetFinalColour();
};
