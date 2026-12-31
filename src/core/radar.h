// CRadar: blips and the radar map. Offsets of sRadarTrace from CRadar::SetCoordBlip
#pragma once
#include "vector.h"
#include "rgba.h"
#include "sprite2d.h"
enum eBlipType {
	BLIP_NONE,
	BLIP_CAR,
	BLIP_CHAR,
	BLIP_OBJECT,
	BLIP_COORD,
	BLIP_CONTACT_POINT,
	BLIP_6 /* only in the switches of DrawBlips */
};
enum eBlipDisplay { BLIP_DISPLAY_NEITHER, BLIP_DISPLAY_MARKER_ONLY, BLIP_DISPLAY_BLIP_ONLY, BLIP_DISPLAY_BOTH };
enum { BLIP_MODE_TRIANGULAR_UP, BLIP_MODE_TRIANGULAR_DOWN, BLIP_MODE_SQUARE };
enum { LEGEND_RED, LEGEND_BLUE, LEGEND_GREEN }; // abLegendShown
enum { RADAR_SPRITE_ENTITY_BLIP = -2, RADAR_SPRITE_COORD_BLIP = -1 };
struct sRadarTrace { // 80 bytes
	uint32 m_nColor;
	int32 m_eBlipType;
	int32 m_nEntityHandle;
	CVector2D m_vec2DPos; // 0x0C
	float m_vecZ;  // 0x14, name ours
	CVector m_vecPos; // 0x20
	uint16 m_BlipIndex; // 0x30
	uint8 m_bDim;  // 0x32
	uint8 m_bInUse;
	uint8 m_bShortRange; // 0x34
	uint8 unk_35;  // 255 in Initialise
	float m_Radius;  // 0x38
	int16 m_wScale;  // 0x3C
	int16 m_eBlipDisplay; // 0x3E
	int16 m_eRadarSprite; // 0x40
	uint8 unk_42;  // not 0: not drawn
};
struct sLegend {
	int16 sprite;
	CRGBA colour;
}; // 8 bytes
class CRadar {
public:
	static sRadarTrace ms_RadarTrace[75];
	static sLegend MapLegendList[75];
	static uint16 MapLegendCounter;
	static float m_radarRange;
	static uint8 m_RadarAlpha;
	static uint8 m_FadeDownRadar;
	static int32 unk_3d9c78; // the table has the name m_FadeDownRadar at both addresses
	static float cachedSin, cachedCos, cachedAngle;
	static CRGBA ArrowBlipColour1, ArrowBlipColour2;
	static CSprite2d CentreSprite, MapHereSprite, NorthSprite, AverySprite, BikerSprite, CortezSprite, DiazSprite,
		KentSprite, LawyerSprite, PhilSprite, BikersSprite, BoatyardSprite, MalibuClubSprite, CubansSprite,
		FilmstudioSprite, GunSprite, HaitiansSprite, HardwareSprite, SaveSprite, StripSprite, IcecreamSprite,
		KcabsSprite, LovefistSprite, PrintworksSprite, PropertySprite, SunYardSprite, SpraySprite, TshirtSprite,
		TommySprite, PhoneSprite, EightBallSprite, BurnerSprite, CiprianiSprite, DonaldSprite, JosephSprite,
		LeoneSprite, MariaSprite, McRaySprite, ToshikoSprite, VincenzoSprite, BombSprite, CShopSprite, PropertyRSprite,
		FlagSprite, PowerupSprite, MpBaseSprite, MpCheckpointSprite, MpPlayerSprite, MpObjectiveSprite, MpCarSprite,
		MpTankSprite, MpCarlockupSprite, MpTargetplayerSprite, Arrow00Sprite, Arrow01Sprite, Arrow02Sprite,
		Arrow03Sprite, Arrow04Sprite, Arrow05Sprite, Arrow06Sprite, Arrow07Sprite;
	static void Initialise();
	static void LoadTextures();
	static int32 GetNewUniqueBlipIndex(int32 i);
	static int32 GetActualBlipArrayIndex(int32 i);
	static void DrawMap();
	static void InitFrontEndMap();
	static void DrawCoordBlip(int32 blipId);
	static void DrawEntityBlip(int32 blipId);
	static bool DrawLegend(int32 x, int32 y, sLegend legend);
	static void DrawBlips();
	static void Draw3dMarkers();
	static float LimitRadarPoint(CVector2D &point);
	static uint8 CalculateBlipAlpha(float dist);
	static void TransformRadarPointToScreenSpace(CVector2D &out, const CVector2D &in, bool scale);
	static void TransformScreenSpaceToRadarPoint(CVector2D &out, const CVector2D &in, bool scale);
	static void CalculateCachedSinCos();
	static void TransformRealWorldPointToRadarSpace(CVector2D &out, const CVector2D &in);
	static void TransformRadarPointToRealWorldSpace(CVector2D &out, const CVector2D &in);
	static void TransformRealWorldToTexCoordSpace(CVector2D &out, const CVector2D &in, int32 x, int32 y);
	static int32 SetCoordBlip(eBlipType type, CVector pos, uint32 color, eBlipDisplay display);
	static CVector2D TargetMarkerPos; // 3d9b38
	static int32 SetTargetBlip(CVector pos);
	static int32 SetShortRangeCoordBlip(eBlipType type, CVector pos, uint32 color, eBlipDisplay display);
	static int32 SetEntityBlip(eBlipType type, int32 handle, uint32 color, eBlipDisplay display);
	static void ClearBlipForEntity(eBlipType type, int32 id);
	static void ClearBlip(int32 i);
	static void ChangeBlipColour(int32 i, uint32 color);
	static void ChangeBlipBrightness(int32 i, int32 bright);
	static void ChangeBlipScale(int32 i, int32 scale);
	static void ChangeBlipDisplay(int32 i, eBlipDisplay display);
	static void SetBlipSprite(int32 i, int32 icon); // 1195b8
	static void ShowRadarTraceWithHeight(
		float x, float y, float size, uint8 red, uint8 green, uint8 blue, uint8 alpha, uint8 mode);
	static void ShowRadarMarker(CVector pos, uint32 color, float radius); // 1199d8
	static uint32 GetRadarTraceColour(uint32 color, uint8 bright); // 119aa0
	static void SetRadarMarkerState(int32 counter, uint8 flag);
	static void DrawRotatingRadarSprite(
		CSprite2d *sprite, float x, float y, float angle, uint8 alpha, uint8 red, uint8 green, uint8 blue);
	static void DrawRadarSprite(uint16 sprite, float x, float y, uint8 alpha, uint8 red, uint8 green, uint8 blue);
	static void DrawYouAreHereSprite(float x, float y, float angle);
	static void RemoveRadarSections();
	static void StreamRadarSections(int32 x, int32 y);
	static int32 ClipRadarPoly(CVector2D *poly, const CVector2D *rect);
	static void DrawRadarSection(int32 x, int32 y);
	static void DrawRadarMask();
	static void StreamRadarSections(const CVector &pos);
	static void DrawRadarMap();
	static float AdjustForWideScreen(float x);
};
