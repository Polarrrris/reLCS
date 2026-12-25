// CMBlur: an object in LCS, not only static members
#pragma once
#include "rsl.h"
#include "rgba.h"

#include "rsl.h"
struct RslPixelData;
struct RslRect { int32 x, y, w, h; };
struct cVertex2D;

enum FxType
{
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
enum
{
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

class CMBlur
{
public:
	int32 unk_0, unk_4, unk_8;	// 0x00 red, green, blue in place of the set below; -1: not used
	RslPixelData *pFrontBuffer;	// 0x0C
	float Drunkness;		// 0x10
	int32 ms_bJustInitialised;	// 0x14
	int32 pBufVertCount;		// 0x18
	int32 m_BlurRed, m_BlurGreen, m_BlurBlue, unk_28;	// 0x1C red -1: not used; unk_28 is the alpha
	int32 BlurType;			// 0x2C MOTION_BLUR_*

	static int32 BlurOn;

	CMBlur();
	void SetColour(int32 r, int32 g, int32 b) { m_BlurRed = 255 - r; m_BlurGreen = 255 - g; m_BlurBlue = 255 - b; }
	void ClearSniperBlur() { if(BlurType == MOTION_BLUR_SNIPER) BlurType = MOTION_BLUR_NONE; }	// inline in CCamera::ClearPlayerWeaponMode, name ours
	float GetDrunkness() { return Drunkness; }	// inline in CCamera::Process, the three names are ours
	void SetShakeBlur(int32 alpha) { if(alpha > 150) alpha = 150; BlurType = 11; unk_28 = alpha; }
	void ClearShakeBlur() { if(BlurType == 11){ BlurType = MOTION_BLUR_NONE; unk_28 = -1; } }
	void Reset();
	static void CreateImmediateModeData(RslCamera *cam, RslRect *rect);
	void CreateImmediateModeData(RslCamera *cam, RslRect *rect, cVertex2D *verts, RslRGBA color, float u1Off, float v1Off, float u2Off, float v2Off, float z, int32 fullTexture);	// empty on the PS2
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
