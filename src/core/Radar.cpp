// Radar.cpp: CRadar
#include "illegalcopy.h"
#include "tostring.h"
#include "radar.h"
#include "sprite2d.h"
#include "render.h"
#include "camera.h"
#include "hud.h"
#include "font.h"
#include "text.h"
#include "timer.h"
#include "world.h"
#include "ped.h"
#include "vehicle.h"
#include "object.h"
#include "pools.h"
#include "modelinfo.h"
#include "playerinfo.h"
#include "script.h"
#include "streaming.h"
#include "texlist.h"
#include "frontend.h"
#include "general.h"
#include "3dmarkers.h"

#define NUMRADARBLIPS 75
#define NUM_MAP_LEGENDS 75
#define RADAR_NUM_TILES 8
#define RADAR_TILE_SIZE 500.0f
#define RADAR_MIN_SPEED 0.3f
#define RADAR_MAX_SPEED 0.9f

#include "display.h"
//! MAYBE: a helper of ours, whether the original had one is not known
inline TexListDef *
GetTexList(int32 slot)
{
	return CTexListStore::ms_pTexListPool->GetSlot(slot);
} // name ours
RslTexture *GetFirstTexture(RslTexList *texList); // 17c5c8
void AddTexListRefForFrame(int32 slot); // 31eb48, name ours: holds the list until the GS has drawn the frame

static const RslRGBA gCarBlipMarkerColour = { 255, 72, 77, 255 }; // names ours
static const RslRGBA gCarBlipMarkerColour2 = { 72, 77, 255, 255 };
static const RslRGBA gObjectBlipMarkerColour = { 128, 255, 128, 255 };

float CRadar::m_radarRange;
uint8 CRadar::m_FadeDownRadar;
int32 CRadar::unk_3d9c78;
sLegend CRadar::MapLegendList[NUM_MAP_LEGENDS];
sRadarTrace CRadar::ms_RadarTrace[NUMRADARBLIPS];
int32 gRadarTexListIds[64];
bool4 gRadarSectionNeeded[64]; // a reference is held
uint8 CRadar::m_RadarAlpha;
uint8 abLegendShown[4]; // 3d9c80, name ours: the lines without a sprite that the legend has already
uint16 CRadar::MapLegendCounter = 1;
float CRadar::cachedSin, CRadar::cachedCos, CRadar::cachedAngle;
CRGBA CRadar::ArrowBlipColour1, CRadar::ArrowBlipColour2;
CSprite2d CRadar::CentreSprite;
CSprite2d CRadar::MapHereSprite;
CSprite2d CRadar::NorthSprite;
CSprite2d CRadar::AverySprite;
CSprite2d CRadar::BikerSprite;
CSprite2d CRadar::CortezSprite;
CSprite2d CRadar::DiazSprite;
CSprite2d CRadar::KentSprite;
CSprite2d CRadar::LawyerSprite;
CSprite2d CRadar::PhilSprite;
CSprite2d CRadar::BikersSprite;
CSprite2d CRadar::BoatyardSprite;
CSprite2d CRadar::MalibuClubSprite;
CSprite2d CRadar::CubansSprite;
CSprite2d CRadar::FilmstudioSprite;
CSprite2d CRadar::GunSprite;
CSprite2d CRadar::HaitiansSprite;
CSprite2d CRadar::HardwareSprite;
CSprite2d CRadar::SaveSprite;
CSprite2d CRadar::StripSprite;
CSprite2d CRadar::IcecreamSprite;
CSprite2d CRadar::KcabsSprite;
CSprite2d CRadar::LovefistSprite;
CSprite2d CRadar::PrintworksSprite;
CSprite2d CRadar::PropertySprite;
CSprite2d CRadar::SunYardSprite;
CSprite2d CRadar::SpraySprite;
CSprite2d CRadar::TshirtSprite;
CSprite2d CRadar::TommySprite;
CSprite2d CRadar::PhoneSprite;
CSprite2d CRadar::EightBallSprite;
CSprite2d CRadar::BurnerSprite;
CSprite2d CRadar::CiprianiSprite;
CSprite2d CRadar::DonaldSprite;
CSprite2d CRadar::JosephSprite;
CSprite2d CRadar::LeoneSprite;
CSprite2d CRadar::MariaSprite;
CSprite2d CRadar::McRaySprite;
CSprite2d CRadar::ToshikoSprite;
CSprite2d CRadar::VincenzoSprite;
CSprite2d CRadar::BombSprite;
CSprite2d CRadar::CShopSprite;
CSprite2d CRadar::PropertyRSprite;
CSprite2d CRadar::FlagSprite;
CSprite2d CRadar::PowerupSprite;
CSprite2d CRadar::MpBaseSprite;
CSprite2d CRadar::MpCheckpointSprite;
CSprite2d CRadar::MpPlayerSprite;
CSprite2d CRadar::MpObjectiveSprite;
CSprite2d CRadar::MpCarSprite;
CSprite2d CRadar::MpTankSprite;
CSprite2d CRadar::MpCarlockupSprite;
CSprite2d CRadar::MpTargetplayerSprite;
CSprite2d CRadar::Arrow00Sprite;
CSprite2d CRadar::Arrow01Sprite;
CSprite2d CRadar::Arrow02Sprite;
CSprite2d CRadar::Arrow03Sprite;
CSprite2d CRadar::Arrow04Sprite;
CSprite2d CRadar::Arrow05Sprite;
CSprite2d CRadar::Arrow06Sprite;
CSprite2d CRadar::Arrow07Sprite;
CVector2D vec2DRadarOrigin;
CSprite2d *pRadarSprites[] = {
	nil,
	&CRadar::CentreSprite,
	&CRadar::MapHereSprite,
	&CRadar::NorthSprite,
	&CRadar::AverySprite,
	&CRadar::BikerSprite,
	&CRadar::CortezSprite,
	&CRadar::DiazSprite,
	&CRadar::KentSprite,
	&CRadar::LawyerSprite,
	&CRadar::PhilSprite,
	&CRadar::BikersSprite,
	&CRadar::BoatyardSprite,
	&CRadar::MalibuClubSprite,
	&CRadar::CubansSprite,
	&CRadar::FilmstudioSprite,
	&CRadar::GunSprite,
	&CRadar::HaitiansSprite,
	&CRadar::HardwareSprite,
	&CRadar::SaveSprite,
	&CRadar::StripSprite,
	&CRadar::IcecreamSprite,
	&CRadar::KcabsSprite,
	&CRadar::LovefistSprite,
	&CRadar::PrintworksSprite,
	&CRadar::PropertySprite,
	&CRadar::SunYardSprite,
	&CRadar::SpraySprite,
	&CRadar::TshirtSprite,
	&CRadar::TommySprite,
	&CRadar::PhoneSprite,
	&CRadar::EightBallSprite,
	&CRadar::BurnerSprite,
	&CRadar::CiprianiSprite,
	&CRadar::DonaldSprite,
	&CRadar::JosephSprite,
	&CRadar::LeoneSprite,
	&CRadar::MariaSprite,
	&CRadar::McRaySprite,
	&CRadar::ToshikoSprite,
	&CRadar::VincenzoSprite,
	&CRadar::BombSprite,
	&CRadar::CShopSprite,
	&CRadar::PropertyRSprite,
	&CRadar::FlagSprite,
	&CRadar::PowerupSprite,
	&CRadar::MpBaseSprite,
	&CRadar::MpCheckpointSprite,
	&CRadar::MpPlayerSprite,
	&CRadar::MpObjectiveSprite,
	&CRadar::MpCarSprite,
	&CRadar::MpTankSprite,
	&CRadar::MpCarlockupSprite,
	&CRadar::MpTargetplayerSprite,
	&CRadar::Arrow00Sprite,
	&CRadar::Arrow01Sprite,
	&CRadar::Arrow02Sprite,
	&CRadar::Arrow03Sprite,
	&CRadar::Arrow04Sprite,
	&CRadar::Arrow05Sprite,
	&CRadar::Arrow06Sprite,
	&CRadar::Arrow07Sprite,
};
const char *gRadarTexNames[] = { "radar00", "radar01", "radar02", "radar03", "radar04", "radar05", "radar06", "radar07",
	"radar08", "radar09", "radar10", "radar11", "radar12", "radar13", "radar14", "radar15", "radar16", "radar17",
	"radar18", "radar19", "radar20", "radar21", "radar22", "radar23", "radar24", "radar25", "radar26", "radar27",
	"radar28", "radar29", "radar30", "radar31", "radar32", "radar33", "radar34", "radar35", "radar36", "radar37",
	"radar38", "radar39", "radar40", "radar41", "radar42", "radar43", "radar44", "radar45", "radar46", "radar47",
	"radar48", "radar49", "radar50", "radar51", "radar52", "radar53", "radar54", "radar55", "radar56", "radar57",
	"radar58", "radar59", "radar60", "radar61", "radar62", "radar63" };

//! MAYBE: this helper and the next one are ours, whether the original had them is not known
inline CVector
GetPosByValue(CEntity *e)
{
	return e->GetPosition();
}
inline uint32
ColourToRGB(const CRGBA &c)
{
	return (c.r << 16) + (c.g << 8) + c.b;
} // name ours

void
CRadar::Initialise()
{
	int32 i;
	for (i = 0; i < NUMRADARBLIPS; i++) {
		ms_RadarTrace[i].m_BlipIndex = 1;
		SetRadarMarkerState(i, false);
		ms_RadarTrace[i].m_bInUse = false;
		ms_RadarTrace[i].unk_42 = 0;
		ms_RadarTrace[i].m_bShortRange = false;
		ms_RadarTrace[i].m_eBlipType = BLIP_NONE;
		ms_RadarTrace[i].m_eBlipDisplay = BLIP_DISPLAY_NEITHER;
		ms_RadarTrace[i].m_eRadarSprite = 0;
		ms_RadarTrace[i].unk_35 = 255;
	}
	m_FadeDownRadar = true;
	m_radarRange = 280.0f;
	m_RadarAlpha = 0;
	unk_3d9c78 = 0;
	static bool bInitialised = false;
	for (i = 0; i < 64; i++) {
		gRadarTexListIds[i] = CTexListStore::FindTexListSlot(gRadarTexNames[i]);
		if (!bInitialised)
			gRadarSectionNeeded[i] = false;
	}
	bInitialised = true;
}

void
CRadar::LoadTextures()
{
	CTexListStore::PushCurrentTexList();
	CTexListStore::SetCurrentTexList(CTexListStore::FindTexListSlot("hud"));
	CentreSprite.SetTexture("radar_centre");
	MapHereSprite.SetTexture("arrow");
	NorthSprite.SetTexture("radar_north");
	AverySprite.SetTexture("radar_avery");
	BikerSprite.SetTexture("radar_biker");
	CortezSprite.SetTexture("radar_cortez");
	DiazSprite.SetTexture("radar_diaz");
	KentSprite.SetTexture("radar_kent");
	LawyerSprite.SetTexture("radar_lawyer");
	PhilSprite.SetTexture("radar_phil");
	BikersSprite.SetTexture("bikers");
	BoatyardSprite.SetTexture("boatyard");
	MalibuClubSprite.SetTexture("club");
	CubansSprite.SetTexture("cubans");
	FilmstudioSprite.SetTexture("filmstudio");
	GunSprite.SetTexture("gun");
	HaitiansSprite.SetTexture("haitians");
	HardwareSprite.SetTexture("hardware");
	SaveSprite.SetTexture("radar_save");
	StripSprite.SetTexture("radar_strip");
	IcecreamSprite.SetTexture("icecream");
	KcabsSprite.SetTexture("kcabs");
	LovefistSprite.SetTexture("lovefist");
	PrintworksSprite.SetTexture("printworks");
	PropertySprite.SetTexture("property");
	SunYardSprite.SetTexture("SunYard");
	SpraySprite.SetTexture("spray");
	TshirtSprite.SetTexture("tshirt");
	TommySprite.SetTexture("tommy");
	PhoneSprite.SetTexture("phone");
	EightBallSprite.SetTexture("radar_8Ball");
	BurnerSprite.SetTexture("radar_Burner");
	CiprianiSprite.SetTexture("radar_Cipriani");
	DonaldSprite.SetTexture("radar_Donald");
	JosephSprite.SetTexture("radar_Joseph");
	LeoneSprite.SetTexture("radar_Leone");
	MariaSprite.SetTexture("radar_Maria");
	McRaySprite.SetTexture("radar_McRay");
	ToshikoSprite.SetTexture("radar_Toshiko");
	VincenzoSprite.SetTexture("radar_Vincenzo");
	BombSprite.SetTexture("radar_Bomb");
	CShopSprite.SetTexture("radar_cShop");
	PropertyRSprite.SetTexture("radar_propertyR");
	FlagSprite.SetTexture("radar_flag");
	PowerupSprite.SetTexture("radar_powerup");
	MpBaseSprite.SetTexture("mp_base");
	MpCheckpointSprite.SetTexture("mp_checkpoint");
	MpPlayerSprite.SetTexture("mp_player");
	MpObjectiveSprite.SetTexture("mp_objective");
	MpCarSprite.SetTexture("mp_car");
	MpTankSprite.SetTexture("mp_tank");
	MpCarlockupSprite.SetTexture("mp_carlockup");
	MpTargetplayerSprite.SetTexture("mp_targetplayer");
	Arrow00Sprite.SetTexture("arrow_00");
	Arrow01Sprite.SetTexture("arrow_01");
	Arrow02Sprite.SetTexture("arrow_02");
	Arrow03Sprite.SetTexture("arrow_03");
	Arrow04Sprite.SetTexture("arrow_04");
	Arrow05Sprite.SetTexture("arrow_05");
	Arrow06Sprite.SetTexture("arrow_06");
	Arrow07Sprite.SetTexture("arrow_07");
	CTexListStore::PopCurrentTexList();
}
int32
CRadar::GetNewUniqueBlipIndex(int32 i)
{
	if (ms_RadarTrace[i].m_BlipIndex < 0xFFFF - 1)
		ms_RadarTrace[i].m_BlipIndex++;
	else
		ms_RadarTrace[i].m_BlipIndex = 1;
	return i | (ms_RadarTrace[i].m_BlipIndex << 16);
}
int32
CRadar::GetActualBlipArrayIndex(int32 i)
{
	uint32 index = (uint16)i;
	if (i == -1)
		return -1;
	if ((uint16)((uint32)i >> 16) != ms_RadarTrace[index].m_BlipIndex)
		return -1;
	return index;
}

void
CRadar::DrawMap()
{
	m_RadarAlpha = CHud::m_HudAlpha;
	if (TheCamera.m_WideScreenOn == true || !CHud::m_Wants_To_Draw_Hud)
		return;
	int32 minRange = 96;
	//! MAYBE: a variable of its own is needed for the match
	int32 maxRange = 280;
	CalculateCachedSinCos();
	if (FindPlayerVehicle()) {
		float speed = FindPlayerSpeed().Magnitude();
		if (speed < RADAR_MIN_SPEED)
			m_radarRange = minRange;
		else if (speed < RADAR_MAX_SPEED)
			m_radarRange =
				(speed - RADAR_MIN_SPEED) * (maxRange - minRange) / (RADAR_MAX_SPEED - RADAR_MIN_SPEED) + minRange;
		else
			m_radarRange = maxRange;
	} else
		m_radarRange = minRange;
	const CVector &centre = FindPlayerCentreOfWorld_NoSniperShift();
	vec2DRadarOrigin = CVector2D(centre.x, centre.y);
	if (FrontEndMenuManager.unk_3462c0() != true)
		DrawRadarMap();
}

void
CRadar::InitFrontEndMap()
{
	CalculateCachedSinCos();
	if (FrontEndMenuManager.m_bMenuMapActive)
		m_RadarAlpha = CHud::m_HudAlpha;
	m_radarRange = 1000.0f;
	vec2DRadarOrigin.x = 0.0f;
	vec2DRadarOrigin.y = 0.0f;
	for (uint16 i = 0; i < NUM_MAP_LEGENDS; i++) {
		MapLegendList[i].sprite = 0;
		MapLegendList[i].colour = CRGBA(0, 0, 0, m_RadarAlpha);
	}
	MapLegendCounter = 1;
	ArrowBlipColour1 = CRGBA(0, 0, 0, m_RadarAlpha);
	ArrowBlipColour2 = CRGBA(0, 0, 0, m_RadarAlpha);
}
void
CRadar::DrawCoordBlip(int32 blipId)
{
	CVector2D in, out;
	if (ms_RadarTrace[blipId].m_eBlipType == BLIP_CONTACT_POINT && CTheScripts::IsPlayerOnAMission())
		return;
	uint32 color = GetRadarTraceColour(ms_RadarTrace[blipId].m_nColor, ms_RadarTrace[blipId].m_bDim);
	if (ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BOTH ||
		ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
		if (CTheScripts::DbgFlag) {
			ShowRadarMarker(ms_RadarTrace[blipId].m_vecPos, color, ms_RadarTrace[blipId].m_Radius);
			ms_RadarTrace[blipId].m_Radius -= 0.1f;
			if (ms_RadarTrace[blipId].m_Radius < 1.0f)
				ms_RadarTrace[blipId].m_Radius = 5.0f;
		}
	}
	if (ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BLIP_ONLY ||
		ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BOTH) {
		TransformRealWorldPointToRadarSpace(in, ms_RadarTrace[blipId].m_vec2DPos);
		float dist = LimitRadarPoint(in);
		uint8 a = 0;
		if (FindPlayerPed()) {
			CVector pos;
			//! FAKE: the position is copied onto itself, as in the original
			pos = pos = FindPlayerPed()->GetPosition();
			float angle = CGeneral::GetAngleBetweenPoints(
				0.0f, 0.0f, ms_RadarTrace[blipId].m_vec2DPos.x - pos.x, ms_RadarTrace[blipId].m_vec2DPos.y - pos.y);
			if (angle < -170.0f || angle > 170.0f || ms_RadarTrace[blipId].m_eRadarSprite == 49)
				a = 255;
			else
				a = CalculateBlipAlpha(dist);
		} else
			a = CalculateBlipAlpha(dist);
		TransformRadarPointToScreenSpace(out, in, true);
		if (ms_RadarTrace[blipId].m_bShortRange && dist > 1.0f && !FrontEndMenuManager.m_bMenuMapActive)
			return;
		REPLAY(ReplayBlip(blipId, ms_RadarTrace[blipId].m_BlipIndex);)
		if (ms_RadarTrace[blipId].m_eRadarSprite == 0) {
			float blipz = ms_RadarTrace[blipId].m_vecZ;
			CVector centre = FindPlayerCentreOfWorld_NoSniperShift();
			uint8 mode;
			if (centre.z < blipz - 2.0f)
				mode = BLIP_MODE_TRIANGULAR_UP;
			else if (centre.z > blipz + 4.0f)
				mode = BLIP_MODE_TRIANGULAR_DOWN;
			else
				mode = BLIP_MODE_SQUARE;
			ShowRadarTraceWithHeight(out.x, out.y, ms_RadarTrace[blipId].m_wScale, (uint8)(color >> 24),
				(uint8)(color >> 16), (uint8)(color >> 8), m_RadarAlpha, mode);
			if (FrontEndMenuManager.m_bMenuMapActive) {
				bool found = false;
				for (uint16 i = 0; i < NUM_MAP_LEGENDS; i++) {
					if (MapLegendList[i].sprite == RADAR_SPRITE_COORD_BLIP &&
						(color >> 8) == ColourToRGB(MapLegendList[i].colour))
						found = true;
				}
				if (!found) {
					ArrowBlipColour1 = CRGBA(color >> 24, color >> 16, color >> 8, m_RadarAlpha);
					MapLegendList[MapLegendCounter].sprite = RADAR_SPRITE_COORD_BLIP;
					MapLegendList[MapLegendCounter].colour = ArrowBlipColour1;
					MapLegendCounter++;
				}
			}
		} else if (ms_RadarTrace[blipId].m_eRadarSprite == 49)
			DrawRadarSprite(ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, a, (uint8)(color >> 24),
				(uint8)(color >> 16), (uint8)(color >> 8));
		else
			DrawRadarSprite(ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, a, 255, 255, 255);
	}
}

void
CRadar::DrawEntityBlip(int32 blipId)
{
	CVector blipPos;
	CVector2D in, out;
	CEntity *e = nil;
	bool havePos = false;
	switch (ms_RadarTrace[blipId].m_eBlipType) {
	case BLIP_CAR: e = CPools::GetVehiclePool()->GetAt(ms_RadarTrace[blipId].m_nEntityHandle); break;
	case BLIP_CHAR:
		CPed *ped;
		ped = CPools::GetPedPool()->GetAt(ms_RadarTrace[blipId].m_nEntityHandle);
		if (ped) {
			if (ped->bInVehicle)
				e = ped->m_pMyVehicle;
			else
				e = ped;
		} else
			e = nil;
		break;
	case BLIP_OBJECT: e = CPools::GetObjectPool()->GetAt(ms_RadarTrace[blipId].m_nEntityHandle); break;
	default: break;
	}
	if (e) {
		blipPos = e->GetPosition();
		havePos = true;
	}
	if (!havePos)
		return;
	uint32 color = GetRadarTraceColour(ms_RadarTrace[blipId].m_nColor, ms_RadarTrace[blipId].m_bDim);
	if (ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BOTH ||
		ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
		if (CTheScripts::DbgFlag) {
			ShowRadarMarker(blipPos, color, ms_RadarTrace[blipId].m_Radius);
			ms_RadarTrace[blipId].m_Radius -= 0.1f;
			if (ms_RadarTrace[blipId].m_Radius < 1.0f)
				ms_RadarTrace[blipId].m_Radius = 5.0f;
		}
	}
	if (ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BLIP_ONLY ||
		ms_RadarTrace[blipId].m_eBlipDisplay == BLIP_DISPLAY_BOTH) {
		TransformRealWorldPointToRadarSpace(in, CVector2D(blipPos));
		float dist = LimitRadarPoint(in);
		uint8 a = CalculateBlipAlpha(dist);
		TransformRadarPointToScreenSpace(out, in, true);
		if (ms_RadarTrace[blipId].m_bShortRange && dist > 1.0f && !FrontEndMenuManager.m_bMenuMapActive)
			return;
		REPLAY(ReplayBlip(blipId, ms_RadarTrace[blipId].m_BlipIndex);)
		if (ms_RadarTrace[blipId].m_eRadarSprite == 0) {
			blipPos = blipPos; //! FAKE: the position is copied onto itself, as in DrawCoordBlip
			CVector pos = blipPos;
			float blipz = pos.z;
			CVector centre = FindPlayerCentreOfWorld_NoSniperShift();
			uint8 mode;
			if (centre.z < blipz - 2.0f)
				mode = BLIP_MODE_TRIANGULAR_UP;
			else if (centre.z > blipz + 4.0f)
				mode = BLIP_MODE_TRIANGULAR_DOWN;
			else
				mode = BLIP_MODE_SQUARE;
			ShowRadarTraceWithHeight(
				out.x, out.y, ms_RadarTrace[blipId].m_wScale, color >> 24, color >> 16, color >> 8, m_RadarAlpha, mode);
			if (FrontEndMenuManager.m_bMenuMapActive) {
				bool found = false;
				for (uint16 i = 0; i < NUM_MAP_LEGENDS; i++) {
					if (MapLegendList[i].sprite == RADAR_SPRITE_ENTITY_BLIP &&
						(color >> 8) == ColourToRGB(MapLegendList[i].colour))
						found = true;
				}
				if (!found) {
					ArrowBlipColour2 = CRGBA(color >> 24, color >> 16, color >> 8, m_RadarAlpha);
					MapLegendList[MapLegendCounter].sprite = RADAR_SPRITE_ENTITY_BLIP;
					MapLegendList[MapLegendCounter].colour = ArrowBlipColour2;
					MapLegendCounter++;
				}
			}
		} else
			DrawRadarSprite(ms_RadarTrace[blipId].m_eRadarSprite, out.x, out.y, a, 255, 255, 255);
	}
}

bool
CRadar::DrawLegend(int32 x, int32 y, sLegend legend)
{
	uint32 argb = 0;
	CRGBA color;
	if (legend.sprite >= 0) {
		if (legend.sprite == 49)
			color = CRGBA(255, 0, 0, m_RadarAlpha);
		else
			color = CRGBA(255, 255, 255, m_RadarAlpha);
		CSprite2d::mbAspectScalingEnabled = false;
		CSprite2d::SetScaleValues();
		pRadarSprites[legend.sprite]->Draw(CRect(x, y, x + AdjustForWideScreen(12.0f), y + 12), color);
		CSprite2d::mbAspectScalingEnabled = true;
		CSprite2d::SetScaleValues();
	} else {
		color = legend.colour;
		argb = ((color.r << 24) + (color.g << 16) + (color.b << 8) + color.a) | 0xFF;
		if (!((legend.sprite == RADAR_SPRITE_COORD_BLIP && abLegendShown[LEGEND_BLUE] &&
				  (argb == 0x484DFFFF || argb == 0x7FFF)) ||
				(legend.sprite == RADAR_SPRITE_ENTITY_BLIP &&
					((abLegendShown[LEGEND_RED] && (argb == 0xFF484DFF || argb == 0x7F0000FF)) ||
						abLegendShown[LEGEND_BLUE] ||
						(abLegendShown[LEGEND_GREEN] && (argb == 0x5FA06AFF || argb == 0x7F00FF)))))) {
			static uint32 lastChange = 0;
			static uint8 blipMode = 0;
			if (CTimer::m_snTimeInMillisecondsPauseMode - lastChange > 600) {
				lastChange = CTimer::m_snTimeInMillisecondsPauseMode;
				if (blipMode == 2)
					blipMode = 0;
				else
					blipMode++;
			}
			CSprite2d::mbAspectScalingEnabled = false;
			CSprite2d::SetScaleValues();
			color.a = 255;
			y--;
			switch (blipMode) {
			case BLIP_MODE_TRIANGULAR_UP:
				CSprite2d::Draw2DPolygon(x + AdjustForWideScreen(14.0f), y + 13, x + AdjustForWideScreen(2.0f), y + 13,
					x + AdjustForWideScreen(8.0f), y + 2, x + AdjustForWideScreen(8.0f), y + 2,
					CRGBA(0, 0, 0, m_RadarAlpha));
				CSprite2d::Draw2DPolygon(x + AdjustForWideScreen(12.0f), y + 12, x + AdjustForWideScreen(4.0f), y + 12,
					x + AdjustForWideScreen(8.0f), y + 4, x + AdjustForWideScreen(8.0f), y + 4, color);
				break;
			case BLIP_MODE_TRIANGULAR_DOWN:
				CSprite2d::Draw2DPolygon(x + AdjustForWideScreen(8.0f), y + 14, x + AdjustForWideScreen(8.0f), y + 14,
					x + AdjustForWideScreen(14.0f), y + 3, x + AdjustForWideScreen(2.0f), y + 3,
					CRGBA(0, 0, 0, m_RadarAlpha));
				CSprite2d::Draw2DPolygon(x + AdjustForWideScreen(8.0f), y + 12, x + AdjustForWideScreen(8.0f), y + 12,
					x + AdjustForWideScreen(12.0f), y + 4, x + AdjustForWideScreen(4.0f), y + 4, color);
				break;
			case BLIP_MODE_SQUARE:
				CSprite2d::DrawRect(
					CRect(x + AdjustForWideScreen(5.0f) - 1.0f, y + 4, x + AdjustForWideScreen(11.0f) + 1.0f, y + 12),
					CRGBA(0, 0, 0, m_RadarAlpha), true);
				CSprite2d::DrawRect(
					CRect(x + AdjustForWideScreen(5.0f), y + 5, x + AdjustForWideScreen(11.0f), y + 11), color, true);
				break;
			}
			y++;
			CSprite2d::mbAspectScalingEnabled = true;
			CSprite2d::SetScaleValues();
		} else
			return false;
	}
	uint16 *text = nil;
	switch (legend.sprite) {
	case 2: text = TheText.Get("LG_01"); break;
	case 54: text = TheText.Get("LG_01"); break;
	case 55: text = TheText.Get("LG_01"); break;
	case 56: text = TheText.Get("LG_01"); break;
	case 57: text = TheText.Get("LG_01"); break;
	case 58: text = TheText.Get("LG_01"); break;
	case 59: text = TheText.Get("LG_01"); break;
	case 60: text = TheText.Get("LG_01"); break;
	case 61: text = TheText.Get("LG_01"); break;
	case 4: text = TheText.Get("LG_02"); break;
	case 5: text = TheText.Get("LG_03"); break;
	case 11: text = TheText.Get("LG_03"); break;
	case 6: text = TheText.Get("LG_04"); break;
	case 7: text = TheText.Get("LG_05"); break;
	case 8: text = TheText.Get("LG_06"); break;
	case 9: text = TheText.Get("LG_07"); break;
	case 10: text = TheText.Get("LG_08"); break;
	case 12: text = TheText.Get("LG_09"); break;
	case 13: text = TheText.Get("LG_10"); break;
	case 14: text = TheText.Get("LG_11"); break;
	case 15: text = TheText.Get("LG_12"); break;
	case 16: text = TheText.Get("LG_13"); break;
	case 17: text = TheText.Get("LG_14"); break;
	case 18: text = TheText.Get("LG_15"); break;
	case 19: text = TheText.Get("LG_16"); break;
	case 21: text = TheText.Get("LG_17"); break;
	case 22: text = TheText.Get("LG_18"); break;
	case 23: text = TheText.Get("LG_19"); break;
	case 24: text = TheText.Get("LG_20"); break;
	case 25: text = TheText.Get("LG_21"); break;
	case 27: text = TheText.Get("LG_22"); break;
	case 28: text = TheText.Get("LG_23"); break;
	case 29: text = TheText.Get("LG_24"); break;
	case 30: text = TheText.Get("LG_25"); break;
	case RADAR_SPRITE_COORD_BLIP:
		text = TheText.Get("LG_35");
		if (argb == 0x484DFFFF || argb == 0x7FFF) {
			text = TheText.Get("LG_52");
			abLegendShown[LEGEND_BLUE] = true;
		}
		break;
	case RADAR_SPRITE_ENTITY_BLIP:
		text = TheText.Get("LG_52");
		abLegendShown[LEGEND_BLUE] = true;
		if (argb == 0xFF484DFF || argb == 0x7F0000FF) {
			text = TheText.Get("LG_51");
			abLegendShown[LEGEND_RED] = true;
		} else if (argb == 0x5FA06AFF || argb == 0x7F00FF) {
			text = TheText.Get("LG_53");
			abLegendShown[LEGEND_GREEN] = true;
		}
		break;
	case 26: text = TheText.Get("LG_36"); break;
	case 20: text = TheText.Get("LG_37"); break;
	case 31: text = TheText.Get("LG_38"); break;
	case 32: text = TheText.Get("LG_39"); break;
	case 33: text = TheText.Get("LG_40"); break;
	case 34: text = TheText.Get("LG_41"); break;
	case 35: text = TheText.Get("LG_42"); break;
	case 36: text = TheText.Get("LG_43"); break;
	case 37: text = TheText.Get("LG_44"); break;
	case 38: text = TheText.Get("LG_45"); break;
	case 39: text = TheText.Get("LG_46"); break;
	case 40: text = TheText.Get("LG_47"); break;
	case 41: text = TheText.Get("LG_48"); break;
	case 42: text = TheText.Get("LG_49"); break;
	case 43: text = TheText.Get("LG_50"); break;
	case 44: text = TheText.Get("LG_50"); break;
	case 49: text = TheText.Get("LG_54"); break;
	default: break;
	}
	if (text == nil)
		return true;
	CFont::PrintString(x + AdjustForWideScreen(15.0f), y, text);
	return true;
}

void
CRadar::DrawBlips()
{
	if (TheCamera.m_WideScreenOn == true || !CHud::m_Wants_To_Draw_Hud)
		return;
	CVector2D pos, out, in;
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)FALSE);
	in.x = 0.0f;
	in.y = 0.0f;
	TransformRadarPointToScreenSpace(out, in, true);
	float angle = FindPlayerHeading();
	if (!FrontEndMenuManager.m_bMenuMapActive) {
		CRGBA col(255, 255, 255, m_RadarAlpha);
		REPLAY(ReplayBlip(NUMRADARBLIPS, 0);)
		if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN)
			DrawRotatingRadarSprite(&CentreSprite, out.x, out.y, angle + PI, m_RadarAlpha, col.r, col.g, col.b);
		else
			DrawRotatingRadarSprite(
				&CentreSprite, out.x, out.y, angle - (cachedAngle + PI), m_RadarAlpha, col.r, col.g, col.b);
		CVector2D vector(0.0f, m_radarRange * 1.4142135f);
		in.x = vec2DRadarOrigin.x + vector.x;
		in.y = vec2DRadarOrigin.y + vector.y;
		TransformRealWorldPointToRadarSpace(pos, in);
		LimitRadarPoint(pos);
		TransformRadarPointToScreenSpace(out, pos, true);
		REPLAY(ReplayBlip(NUMRADARBLIPS + 1, 0);)
		DrawRadarSprite(3, out.x, out.y, m_RadarAlpha, 255, 255, 255);
	}
	int32 blipId;
	for (blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
		if (!ms_RadarTrace[blipId].m_bInUse)
			continue;
		if (ms_RadarTrace[blipId].unk_42)
			continue;
		switch (ms_RadarTrace[blipId].m_eBlipType) {
		case BLIP_COORD:
		case BLIP_CONTACT_POINT:
			if (ms_RadarTrace[blipId].m_eRadarSprite == 30 &&
				(!CTheScripts::bPlayerIsInTheStadium || !FrontEndMenuManager.m_bMenuMapActive))
				DrawCoordBlip(blipId);
			break;
		case BLIP_CAR:
		case BLIP_CHAR:
		case BLIP_OBJECT:
		case BLIP_6:
			if (ms_RadarTrace[blipId].m_eRadarSprite == 25 &&
				(!CTheScripts::bPlayerIsInTheStadium || !FrontEndMenuManager.m_bMenuMapActive))
				DrawEntityBlip(blipId);
			break;
		}
	}
	for (blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
		if (!ms_RadarTrace[blipId].m_bInUse)
			continue;
		if (ms_RadarTrace[blipId].unk_42)
			continue;
		if (ms_RadarTrace[blipId].m_eRadarSprite != 18 && ms_RadarTrace[blipId].m_eRadarSprite != 19 &&
			ms_RadarTrace[blipId].m_eRadarSprite != 27 && ms_RadarTrace[blipId].m_eRadarSprite != 16)
			continue;
		switch (ms_RadarTrace[blipId].m_eBlipType) {
		case BLIP_COORD:
		case BLIP_CONTACT_POINT:
			if (!CTheScripts::bPlayerIsInTheStadium || !FrontEndMenuManager.m_bMenuMapActive)
				DrawCoordBlip(blipId);
			break;
		case BLIP_CAR:
		case BLIP_CHAR:
		case BLIP_OBJECT:
		case BLIP_6:
			if (!CTheScripts::bPlayerIsInTheStadium || !FrontEndMenuManager.m_bMenuMapActive)
				DrawEntityBlip(blipId);
			break;
		}
	}
	for (blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
		if (!ms_RadarTrace[blipId].m_bInUse)
			continue;
		if (ms_RadarTrace[blipId].unk_42)
			continue;
		switch (ms_RadarTrace[blipId].m_eBlipType) {
		case BLIP_COORD:
		case BLIP_CONTACT_POINT: {
			if (ms_RadarTrace[blipId].m_eRadarSprite != 18 && ms_RadarTrace[blipId].m_eRadarSprite != 19 &&
				ms_RadarTrace[blipId].m_eRadarSprite != 27 && ms_RadarTrace[blipId].m_eRadarSprite != 25 &&
				ms_RadarTrace[blipId].m_eRadarSprite != 30 && ms_RadarTrace[blipId].m_eRadarSprite != 16 &&
				(!CTheScripts::bPlayerIsInTheStadium || !FrontEndMenuManager.m_bMenuMapActive))
				DrawCoordBlip(blipId);
			break;
		}
		case BLIP_CAR:
		case BLIP_CHAR:
		case BLIP_OBJECT:
		case BLIP_6: break;
		}
	}
	for (blipId = 0; blipId < NUMRADARBLIPS; blipId++) {
		if (!ms_RadarTrace[blipId].m_bInUse)
			continue;
		if (ms_RadarTrace[blipId].unk_42)
			continue;
		switch (ms_RadarTrace[blipId].m_eBlipType) {
		case BLIP_COORD:
		case BLIP_CONTACT_POINT: break;
		case BLIP_CAR:
		case BLIP_CHAR:
		case BLIP_OBJECT:
		case BLIP_6: {
			if (ms_RadarTrace[blipId].m_eRadarSprite != 18 && ms_RadarTrace[blipId].m_eRadarSprite != 19 &&
				ms_RadarTrace[blipId].m_eRadarSprite != 27 && ms_RadarTrace[blipId].m_eRadarSprite != 25 &&
				ms_RadarTrace[blipId].m_eRadarSprite != 16 &&
				(!CTheScripts::bPlayerIsInTheStadium || !FrontEndMenuManager.m_bMenuMapActive))
				DrawEntityBlip(blipId);
			break;
		}
		}
	}
	REPLAY(ReplayKey(0);)
	CRect rect;
	rect.left = vec2DRadarOrigin.x - m_radarRange * 1.4142135f;
	rect.right = vec2DRadarOrigin.x + m_radarRange * 1.4142135f;
	rect.top = vec2DRadarOrigin.y - m_radarRange * 1.4142135f;
	rect.bottom = vec2DRadarOrigin.y + m_radarRange * 1.4142135f;
	if (FrontEndMenuManager.m_bMenuMapActive) {
		if (CTheScripts::bPlayerIsInTheStadium) {
			CVector2D where(-1302.53f, 1332.85f);
			TransformRealWorldPointToRadarSpace(pos, where);
		} else
			TransformRealWorldPointToRadarSpace(pos, CVector2D(FindPlayerCentreOfWorld_NoSniperShift()));
		LimitRadarPoint(pos);
		TransformRadarPointToScreenSpace(out, pos, true);
		REPLAY(ReplayKey(0x5D3);)
		if (FindPlayerPed() && m_FadeDownRadar) {
			if (FindPlayerVehicle() && CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle)
				DrawYouAreHereSprite(
					out.x, out.y, CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle->GetForward().Heading());
			else
				DrawYouAreHereSprite(out.x, out.y, FindPlayerPed()->GetForward().Heading());
		}
		REPLAY(ReplayKey(0);)
	}
}

void
CRadar::Draw3dMarkers()
{
	for (int32 i = 0; i < NUMRADARBLIPS; i++) {
		CEntity *entity;
		if (!ms_RadarTrace[i].m_bInUse)
			continue;
		if (ms_RadarTrace[i].unk_42)
			continue;
		switch (ms_RadarTrace[i].m_eBlipType) {
		case BLIP_CONTACT_POINT:
			if (!CTheScripts::IsPlayerOnAMission()) {
				if (ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_BOTH ||
					ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY)
					C3dMarkers::PlaceMarkerSet(i | (ms_RadarTrace[i].m_BlipIndex << 16), MARKERTYPE_CYLINDER,
						ms_RadarTrace[i].m_vecPos, 2.0f, SphereMarkerColour[0], SphereMarkerColour[1],
						SphereMarkerColour[2], SPHERE_MARKER_A, SPHERE_MARKER_PULSE_PERIOD, 0.2f, 0);
			}
			break;
		case BLIP_CAR: {
			CVehicle *vehicle = CPools::GetVehiclePool()->GetAt(ms_RadarTrace[i].m_nEntityHandle);
			if (vehicle == nil)
				break;
			entity = vehicle;
			if (ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_BOTH ||
				ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
				float height =
					1.2f * CModelInfo::ms_modelInfoPtrs[entity->GetModelIndex()]->GetColModel()->boundingBox.max.z +
					2.5f;
				CVector pos = entity->GetPosition();
				pos.z += height;
				RslRGBA col;
				if (ms_RadarTrace[i].m_nColor == 0)
					col = gCarBlipMarkerColour;
				else
					col = gCarBlipMarkerColour2;
				C3dMarkers::PlaceMarker(i | (ms_RadarTrace[i].m_BlipIndex << 16), MARKERTYPE_ARROW, pos, 2.5f, col.r,
					col.g, col.b, m_RadarAlpha, 1024, 0.2f, 5, nil, 0.0f, false, false);
			}
			break;
		}
		case BLIP_CHAR: {
			bool inCar = false;
			CPed *ped = CPools::GetPedPool()->GetAt(ms_RadarTrace[i].m_nEntityHandle);
			if (ped) {
				if (ped->bInVehicle) {
					CVehicle *vehicle = ped->m_pMyVehicle;
					if (vehicle) {
						entity = vehicle;
						inCar = true;
					} else
						entity = nil;
				} else
					entity = ped;
			} else
				entity = nil;
			if (ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_BOTH ||
				ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
				//! MAYBE: a variable of its own is needed for the match
				float size = 1.5f;
				CVector pos = entity->GetPosition();
				pos.z += 3.0f;
				RslRGBA col;
				if (ms_RadarTrace[i].m_nColor == 0)
					col = gCarBlipMarkerColour;
				else
					col = gCarBlipMarkerColour2;
				if (inCar)
					pos.z = entity->GetPosition().z +
						(1.2f *
								CModelInfo::ms_modelInfoPtrs[entity->GetModelIndex()]
									->GetColModel()
									->boundingBox.max.z +
							size);
				C3dMarkers::PlaceMarker(i | (ms_RadarTrace[i].m_BlipIndex << 16), MARKERTYPE_ARROW, pos, size, col.r,
					col.g, col.b, m_RadarAlpha, 1024, 0.2f, 5, nil, 0.0f, false, false);
			}
			break;
		}
		case BLIP_COORD: break;
		case BLIP_OBJECT: {
			CEntity *entity = CPools::GetObjectPool()->GetAt(ms_RadarTrace[i].m_nEntityHandle);
			if (ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_BOTH ||
				ms_RadarTrace[i].m_eBlipDisplay == BLIP_DISPLAY_MARKER_ONLY) {
				float height =
					CModelInfo::ms_modelInfoPtrs[entity->GetModelIndex()]->GetColModel()->boundingBox.max.z + 1.0f;
				height += 1.0f;
				CVector pos = entity->GetPosition();
				pos.z += height;
				RslRGBA col;
				if (ms_RadarTrace[i].m_nColor == 0)
					col = gCarBlipMarkerColour;
				else if (ms_RadarTrace[i].m_nColor == 2)
					col = gCarBlipMarkerColour2;
				else
					col = gObjectBlipMarkerColour;
				C3dMarkers::PlaceMarker(i | (ms_RadarTrace[i].m_BlipIndex << 16), MARKERTYPE_ARROW, pos, 1.0f, col.r,
					col.g, col.b, m_RadarAlpha, 1024, 0.2f, 5, nil, 0.0f, false, false);
			}
			break;
		}
		}
	}
}

float
CRadar::LimitRadarPoint(CVector2D &point)
{
	if (FrontEndMenuManager.m_bMenuMapActive)
		return point.Magnitude();
	float dist = point.Magnitude();
	if (dist > 1.0f)
		point *= 1.0f / dist;
	return dist;
}
uint8
CRadar::CalculateBlipAlpha(float dist)
{
	if (FrontEndMenuManager.m_bMenuMapActive)
		return 255;
	if (dist <= 1.0f)
		return 255;
	if (dist > 10.0f)
		return 128;
	{
		dist -= 1.0f;
		dist /= 9.0f;
		float scale = m_RadarAlpha / 255.0f;
		uint8 alpha = (int32)(dist * 128.0f) + (int32)((1.0f - dist) * 255.0f);
		return (int32)(alpha * scale);
	}
}

void
CRadar::TransformRadarPointToScreenSpace(CVector2D &out, const CVector2D &in, bool scale)
{
	float yScale = 0.6f;
	if (!WIDE_LAYOUT(CMenuManager::m_PrefsFogLightEffects) && scale)
		yScale = 0.45000002f;
	if (FrontEndMenuManager.m_bMenuMapActive ||
		(FrontEndMenuManager.m_nCurrScreen == 7 && FrontEndMenuManager.m_bPageActive &&
			FrontEndMenuManager.m_bMenuActive)) {
		float px = in.x - 0.039200004f;
		float cx = FrontEndMenuManager.m_fMapCenterX - 240.0f;
		px *= 0.6f;
		cx += 240.0f;
		out.x = cx + px * FrontEndMenuManager.m_fMapSize;
		out.y = (FrontEndMenuManager.m_fMapCenterY - 114.0f + 114.0f) -
			(in.y - -0.53172f) * (yScale * FrontEndMenuManager.m_fMapSize);
	} else {
		out.x = CHud::GetRadarPosX() + CHud::GetRadarSizeX() * 0.5f + in.x * CHud::GetRadarSizeX() * 0.5f;
		out.y = CHud::GetRadarPosY() + CHud::GetRadarSizeY() * 0.5f - in.y * CHud::GetRadarSizeY() * 0.5f;
	}
}

void
CRadar::TransformScreenSpaceToRadarPoint(CVector2D &out, const CVector2D &in, bool scale)
{
	float yScale = 0.6f;
	if (!WIDE_LAYOUT(CMenuManager::m_PrefsFogLightEffects) && scale)
		yScale = 0.45000002f;
	out.x = (in.x - (FrontEndMenuManager.m_fMapCenterX - 240.0f + 240.0f)) / (FrontEndMenuManager.m_fMapSize * 0.6f) +
		0.039200004f;
	out.y = ((FrontEndMenuManager.m_fMapCenterY - 114.0f + 114.0f) - in.y) / (yScale * FrontEndMenuManager.m_fMapSize) +
		-0.53172f;
}
void
CRadar::CalculateCachedSinCos()
{
	if (FrontEndMenuManager.m_bMenuMapActive) {
		cachedSin = 0.0f;
		cachedCos = 1.0f;
		return;
	}
	if (TheCamera.GetLookDirection() != LOOKING_FORWARD) {
		CVector cam;
		if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_1STPERSON) {
			cam = TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity->GetForward();
			cam.Normalise();
		} else
			cam = TheCamera.Cams[TheCamera.ActiveCam].CamTargetEntity->GetPosition() -
				TheCamera.Cams[TheCamera.ActiveCam].SourceBeforeLookBehind;
		cachedAngle = cam.Heading();
	} else {
		cachedAngle = TheCamera.GetForward().Heading();
	}
	cachedSin = Sin(cachedAngle);
	cachedCos = Cos(cachedAngle);
}
void
CRadar::TransformRealWorldPointToRadarSpace(CVector2D &out, const CVector2D &in)
{
	float s = cachedSin;
	float c = cachedCos;
	float scale = 1.0f / m_radarRange;
	CVector2D tmp((in.x - vec2DRadarOrigin.x) * scale, (in.y - vec2DRadarOrigin.y) * scale);
	out.x = c * tmp.x + s * tmp.y;
	out.y = -s * tmp.x + c * tmp.y;
}
void
CRadar::TransformRadarPointToRealWorldSpace(CVector2D &out, const CVector2D &in)
{
	float s = cachedSin;
	float c = cachedCos;
	out.x = c * in.x - s * in.y;
	out.y = s * in.x + c * in.y;
	out *= m_radarRange;
	out.x += vec2DRadarOrigin.x;
	out.y += vec2DRadarOrigin.y;
}
void
CRadar::TransformRealWorldToTexCoordSpace(CVector2D &out, const CVector2D &in, int32 x, int32 y)
{
	out.x = in.x - (x * RADAR_TILE_SIZE - 2000.0f);
	out.y = ((RADAR_NUM_TILES - y) * RADAR_TILE_SIZE - 2000.0f) - in.y;
	out.x /= RADAR_TILE_SIZE;
	out.y /= RADAR_TILE_SIZE;
}
int32
CRadar::SetCoordBlip(eBlipType type, CVector pos, uint32 color, eBlipDisplay display)
{
	uint32 nextBlip;
	for (nextBlip = 0; ms_RadarTrace[nextBlip].m_bInUse && nextBlip < NUMRADARBLIPS; nextBlip++)
		;
	int32 r;
	if (nextBlip >= NUMRADARBLIPS)
		r = -1;
	else {
		ms_RadarTrace[nextBlip].m_eBlipType = type;
		ms_RadarTrace[nextBlip].m_nColor = color;
		ms_RadarTrace[nextBlip].m_bDim = true;
		ms_RadarTrace[nextBlip].m_bInUse = true;
		ms_RadarTrace[nextBlip].unk_42 = 0;
		ms_RadarTrace[nextBlip].m_bShortRange = false;
		ms_RadarTrace[nextBlip].m_Radius = 1.0f;
		ms_RadarTrace[nextBlip].m_vec2DPos = CVector2D(pos);
		ms_RadarTrace[nextBlip].m_vecZ = pos.z;
		ms_RadarTrace[nextBlip].m_vecPos = pos;
		ms_RadarTrace[nextBlip].m_nEntityHandle = 0;
		ms_RadarTrace[nextBlip].m_wScale = 1;
		ms_RadarTrace[nextBlip].m_eBlipDisplay = display;
		ms_RadarTrace[nextBlip].m_eRadarSprite = 0;
		r = GetNewUniqueBlipIndex(nextBlip);
	}
	return r;
}
int32
CRadar::SetTargetBlip(CVector pos)
{
	uint32 nextBlip;
	for (nextBlip = 0; ms_RadarTrace[nextBlip].m_bInUse && nextBlip < NUMRADARBLIPS; nextBlip++)
		;
	int32 r;
	if (nextBlip >= NUMRADARBLIPS)
		r = -1;
	else {
		ms_RadarTrace[nextBlip].m_eBlipType = BLIP_COORD;
		ms_RadarTrace[nextBlip].m_nColor = 0;
		ms_RadarTrace[nextBlip].m_bDim = true;
		ms_RadarTrace[nextBlip].m_bInUse = true;
		ms_RadarTrace[nextBlip].unk_42 = 0;
		ms_RadarTrace[nextBlip].m_bShortRange = false;
		ms_RadarTrace[nextBlip].m_Radius = 1.0f;
		ms_RadarTrace[nextBlip].m_vec2DPos = CVector2D(pos);
		ms_RadarTrace[nextBlip].m_vecZ = pos.z;
		ms_RadarTrace[nextBlip].m_vecPos = pos;
		ms_RadarTrace[nextBlip].m_nEntityHandle = 0;
		ms_RadarTrace[nextBlip].m_wScale = 1;
		ms_RadarTrace[nextBlip].m_eBlipDisplay = BLIP_DISPLAY_BLIP_ONLY;
		ms_RadarTrace[nextBlip].m_eRadarSprite = 49;
		r = GetNewUniqueBlipIndex(nextBlip);
	}
	return r;
}
int32
CRadar::SetShortRangeCoordBlip(eBlipType type, CVector pos, uint32 color, eBlipDisplay display)
{
	int32 index = SetCoordBlip(type, pos, color, display);
	if (index == -1)
		return -1;
	ms_RadarTrace[GetActualBlipArrayIndex(index)].m_bShortRange = true;
	return index;
}
int32
CRadar::SetEntityBlip(eBlipType type, int32 handle, uint32 color, eBlipDisplay display)
{
	uint32 nextBlip;
	for (nextBlip = 0; ms_RadarTrace[nextBlip].m_bInUse && nextBlip < NUMRADARBLIPS; nextBlip++)
		;
	int32 r;
	if (nextBlip >= NUMRADARBLIPS)
		r = -1;
	else {
		ms_RadarTrace[nextBlip].m_eBlipType = type;
		ms_RadarTrace[nextBlip].m_nColor = color;
		ms_RadarTrace[nextBlip].m_bDim = true;
		ms_RadarTrace[nextBlip].m_bInUse = true;
		ms_RadarTrace[nextBlip].unk_42 = 0;
		ms_RadarTrace[nextBlip].m_bShortRange = false;
		ms_RadarTrace[nextBlip].m_Radius = 1.0f;
		ms_RadarTrace[nextBlip].m_nEntityHandle = handle;
		ms_RadarTrace[nextBlip].m_wScale = 1;
		ms_RadarTrace[nextBlip].m_eBlipDisplay = display;
		ms_RadarTrace[nextBlip].m_eRadarSprite = 0;
		r = GetNewUniqueBlipIndex(nextBlip);
	}
	return r;
}

void
CRadar::ClearBlipForEntity(eBlipType type, int32 id)
{
	for (uint32 i = 0; i < NUMRADARBLIPS; i++) {
		if (ms_RadarTrace[i].m_eBlipType == type && ms_RadarTrace[i].m_nEntityHandle == id) {
			SetRadarMarkerState(i, false);
			ms_RadarTrace[i].m_bInUse = false;
			ms_RadarTrace[i].m_eBlipType = BLIP_NONE;
			ms_RadarTrace[i].m_eBlipDisplay = BLIP_DISPLAY_NEITHER;
			ms_RadarTrace[i].m_eRadarSprite = 0;
		}
	}
}
void
CRadar::ClearBlip(int32 i)
{
	int32 index = GetActualBlipArrayIndex(i);
	if (index != -1) {
		SetRadarMarkerState(index, false);
		ms_RadarTrace[index].m_bInUse = false;
		ms_RadarTrace[index].m_eBlipType = BLIP_NONE;
		ms_RadarTrace[index].m_eBlipDisplay = BLIP_DISPLAY_NEITHER;
		ms_RadarTrace[index].m_eRadarSprite = 0;
	}
}
void
CRadar::ChangeBlipColour(int32 i, uint32 color)
{
	int32 index = GetActualBlipArrayIndex(i);
	if (index != -1)
		ms_RadarTrace[index].m_nColor = color;
}
void
CRadar::ChangeBlipBrightness(int32 i, int32 bright)
{
	int32 index = GetActualBlipArrayIndex(i);
	if (index != -1) {
		if (bright == 1)
			ms_RadarTrace[index].m_bDim = false;
		else
			ms_RadarTrace[index].m_bDim = true;
	}
}
void
CRadar::ChangeBlipScale(int32 i, int32 scale)
{
	int32 index = GetActualBlipArrayIndex(i);
	if (FrontEndMenuManager.m_bMenuMapActive)
		scale = 1;
	if (index != -1)
		ms_RadarTrace[index].m_wScale = scale;
}
void
CRadar::ChangeBlipDisplay(int32 i, eBlipDisplay display)
{
	int32 index = GetActualBlipArrayIndex(i);
	if (index != -1)
		ms_RadarTrace[index].m_eBlipDisplay = display;
}
void
CRadar::SetBlipSprite(int32 i, int32 icon)
{
	int32 index = GetActualBlipArrayIndex(i);
	if (index != -1)
		ms_RadarTrace[index].m_eRadarSprite = icon;
}
void
CRadar::ShowRadarTraceWithHeight(
	float x, float y, float size, uint8 red, uint8 green, uint8 blue, uint8 alpha, uint8 mode)
{
	size = MaxF(2.0f, size * 0.85f);
	if (CHud::m_Wants_To_Draw_Hud == true && !TheCamera.m_WideScreenOn) {
		CSprite2d::mbAspectScalingEnabled = false;
		CSprite2d::SetScaleValues();
		switch (mode) {
		case BLIP_MODE_TRIANGULAR_UP:
			size += 1.0f;
			CSprite2d::Draw2DPolygon(x + AdjustForWideScreen(size + 3.0f), y + size + 2.0f,
				x - AdjustForWideScreen(size + 3.0f), y + size + 2.0f, x, y - size - 3.0f, x, y - size - 3.0f,
				CRGBA(0, 0, 0, 255));
			CSprite2d::Draw2DPolygon(x + AdjustForWideScreen(size + 1.0f), y + size + 1.0f,
				x - AdjustForWideScreen(size + 1.0f), y + size + 1.0f, x, y - size - 1.0f, x, y - size - 1.0f,
				CRGBA(red, green, blue, 255));
			break;
		case BLIP_MODE_TRIANGULAR_DOWN:
			size += 1.0f;
			CSprite2d::Draw2DPolygon(x, y + size + 3.0f, x, y + size + 3.0f, x + AdjustForWideScreen(size + 3.0f),
				y - size - 2.0f, x - AdjustForWideScreen(size + 3.0f), y - size - 2.0f, CRGBA(0, 0, 0, 255));
			CSprite2d::Draw2DPolygon(x, y + size + 1.0f, x, y + size + 1.0f, x + AdjustForWideScreen(size + 1.0f),
				y - size - 1.0f, x - AdjustForWideScreen(size + 1.0f), y - size - 1.0f, CRGBA(red, green, blue, 255));
			break;
		case BLIP_MODE_SQUARE:
			if (size < 1.0f)
				size = 1.0f;
			CSprite2d::DrawRect(CRect(x - AdjustForWideScreen(size) - 1.0f, y - size - 1.0f,
									x + AdjustForWideScreen(size) + 1.0f, y + size + 1.0f),
				CRGBA(0, 0, 0, 255), true);
			CSprite2d::DrawRect(CRect(x - AdjustForWideScreen(size), y - size, x + AdjustForWideScreen(size), y + size),
				CRGBA(red, green, blue, 255), true);
			break;
		}
		CSprite2d::mbAspectScalingEnabled = true;
		CSprite2d::SetScaleValues();
	}
}
void
CRadar::ShowRadarMarker(CVector pos, uint32 color, float radius)
{
	radius *= 0.85f;
	float f1 = radius * 1.4f;
	float f2 = radius * 0.5f;
	CVector p1, p2;
	p1 = pos - TheCamera.GetRight() * f1;
	p2 = pos - TheCamera.GetRight() * f2;
}
uint32
CRadar::GetRadarTraceColour(uint32 color, uint8 bright)
{
	switch (color) {
	case 0:
		if (bright)
			return 0xFF484DFF;
		else
			return 0x7F0000FF;
	case 1:
		if (bright)
			return 0x5FA06AFF;
		else
			return 0x007F00FF;
	case 2:
		if (bright)
			return 0x484DFFFF;
		else
			return 0x00007FFF;
	case 3:
		if (bright)
			return 0xE1E1E1FF;
		else
			return 0x7F7F7FFF;
	case 4:
		if (bright)
			return 0xFFFF00FF;
		else
			return 0x7F7F00FF;
	case 5:
		if (bright)
			return 0xFF00FFFF;
		else
			return 0x7F007FFF;
	case 6:
		if (bright)
			return 0x00FFFFFF;
		else
			return 0x007F7FFF;
	case 7: return 0x7F007FFF;
	}
	return color;
}
void
CRadar::SetRadarMarkerState(int32 counter, uint8 flag)
{
	CEntity *e = nil;
	switch (ms_RadarTrace[counter].m_eBlipType) {
	case BLIP_CAR: e = CPools::GetVehiclePool()->GetAt(ms_RadarTrace[counter].m_nEntityHandle); break;
	case BLIP_CHAR: e = CPools::GetPedPool()->GetAt(ms_RadarTrace[counter].m_nEntityHandle); break;
	case BLIP_OBJECT: e = CPools::GetObjectPool()->GetAt(ms_RadarTrace[counter].m_nEntityHandle); break;
	default: return;
	}
	if (e)
		e->bHasBlip = flag & 1;
}
void
CRadar::DrawRotatingRadarSprite(
	CSprite2d *sprite, float x, float y, float angle, uint8 alpha, uint8 red, uint8 green, uint8 blue)
{
	uint32 width = AdjustForWideScreen(6.8f);
	//! MAYBE: a variable of its own is needed for the match
	uint32 height = 6;
	CVector2D curPosn[4];
	CVector2D oldPosn(0.0f, 1.0f);
	angle -= DEGTORAD(45.0f);
	for (int32 i = 0; i < 4; i++) {
		curPosn[i].x = x + (Cos(angle + i * HALFPI) * oldPosn.x + Sin(angle + i * HALFPI) * oldPosn.y) * width;
		curPosn[i].y = y + (-Sin(angle + i * HALFPI) * oldPosn.x + Cos(angle + i * HALFPI) * oldPosn.y) * height;
	}
	CSprite2d::mbAspectScalingEnabled = false;
	CSprite2d::SetScaleValues();
	sprite->Draw(curPosn[3].x, curPosn[3].y, curPosn[2].x, curPosn[2].y, curPosn[0].x, curPosn[0].y, curPosn[1].x,
		curPosn[1].y, CRGBA(red, green, blue, alpha));
	CSprite2d::mbAspectScalingEnabled = true;
	CSprite2d::SetScaleValues();
}

void
CRadar::DrawRadarSprite(uint16 sprite, float x, float y, uint8 alpha, uint8 red, uint8 green, uint8 blue)
{
	uint32 width = AdjustForWideScreen(6.8f);
	//! MAYBE: a variable of its own is needed for the match
	uint32 height = 6;
	CSprite2d::mbAspectScalingEnabled = false;
	CSprite2d::SetScaleValues();
	pRadarSprites[sprite]->Draw(CRect(x - width, y - height, x + width, y + height), CRGBA(red, green, blue, alpha));
	CSprite2d::mbAspectScalingEnabled = true;
	CSprite2d::SetScaleValues();
	if (FrontEndMenuManager.m_bMenuMapActive) {
		bool found = false;
		for (uint16 i = 0; i < NUM_MAP_LEGENDS; i++) {
			if (sprite == MapLegendList[i].sprite)
				found = true;
		}
		if (!found) {
			MapLegendList[MapLegendCounter].sprite = sprite;
			MapLegendCounter++;
		}
	}
}

void
CRadar::DrawYouAreHereSprite(float x, float y, float angle)
{
	static uint32 lastChange = 0;
	static uint8 show = true;
	uint32 width = AdjustForWideScreen(16.0f);
	uint32 height = 16;
	if (show) {
		if (CTimer::m_snTimeInMillisecondsPauseMode - lastChange > 500) {
			lastChange = CTimer::m_snTimeInMillisecondsPauseMode;
			show = !show;
		}
	} else {
		if (CTimer::m_snTimeInMillisecondsPauseMode - lastChange > 200) {
			lastChange = CTimer::m_snTimeInMillisecondsPauseMode;
			show = !show;
		}
	}
	angle = CGeneral::LimitRadianAngle(angle - 1.1780972f);
	if (angle < 0.0f)
		angle += TWOPI;
	uint8 icon = (int32)(7.0f - angle * (4.0f / PI));
	if (show) {
		CSprite2d::mbAspectScalingEnabled = false;
		CSprite2d::SetScaleValues();
		pRadarSprites[icon + 54]->Draw(CRect(x - width + 1.0f, y - height + 1.0f, x + width + 1.0f, y + height + 1.0f),
			CRGBA(0, 0, 0, m_RadarAlpha));
		pRadarSprites[icon + 54]->Draw(
			CRect(x - width, y - height, x + width, y + height), CRGBA(255, 255, 255, m_RadarAlpha));
		CSprite2d::mbAspectScalingEnabled = true;
		CSprite2d::SetScaleValues();
	}
	MapLegendList[MapLegendCounter].sprite = icon + 54;
	MapLegendCounter++;
}
void
ClipRadarTileCoords(int32 &x, int32 &y)
{
	if (x < 0)
		x = 0;
	if (x > RADAR_NUM_TILES - 1)
		x = RADAR_NUM_TILES - 1;
	if (y < 0)
		y = 0;
	if (y > RADAR_NUM_TILES - 1)
		y = RADAR_NUM_TILES - 1;
}
void
RequestMapSection(int32 x, int32 y)
{
	ClipRadarTileCoords(x, y);
	int32 i = RADAR_NUM_TILES * y + x;
	if (!gRadarSectionNeeded[i]) {
		CTexListStore::AddRefEvenIfNotInMemory(gRadarTexListIds[i]);
		gRadarSectionNeeded[i] = true;
	}
}
void
RemoveMapSection(int32 x, int32 y)
{
	if ((x >= 0 && x <= RADAR_NUM_TILES - 1) && (y >= 0 && y <= RADAR_NUM_TILES - 1)) {
		int32 i = RADAR_NUM_TILES * y + x;
		if (gRadarSectionNeeded[i]) {
			gRadarSectionNeeded[i] = false;
			CTexListStore::RemoveRef(gRadarTexListIds[i]);
		}
		if (GetTexList(gRadarTexListIds[i])->texList && CTexListStore::GetNumRefs(gRadarTexListIds[i]) <= 0) {
			DebugPrintf("Tidying unreferenced radar %02i%02i\n", x, y);
			CTexListStore::RemoveTexList(gRadarTexListIds[i], false);
		}
	}
}
void
CRadar::RemoveRadarSections()
{
	for (int32 i = 0; i < RADAR_NUM_TILES; i++)
		for (int32 j = 0; j < RADAR_NUM_TILES; j++)
			RemoveMapSection(i, j);
}
void
CRadar::StreamRadarSections(int32 x, int32 y)
{
	for (int32 i = 0; i < RADAR_NUM_TILES; i++) {
		for (int32 j = 0; j < RADAR_NUM_TILES; j++) {
			if (i < x - 1 || i > x + 1 || j < y - 1 || j > y + 1)
				RemoveMapSection(i, j);
			else
				RequestMapSection(i, j);
		}
	}
}
bool
IsPointInsideRadar(const CVector2D &point)
{
	if (point.x < -1.0f || point.x > 1.0f)
		return false;
	if (point.y < -1.0f || point.y > 1.0f)
		return false;
	return true;
}
void
GetTextureCorners(int32 x, int32 y, CVector2D *out)
{
	y = 3 - y;
	out[0].x = 500 * (x - 4);
	out[0].y = 500 * y;
	out[1].x = 500 * (x - 3);
	out[1].y = 500 * y;
	out[2].x = 500 * (x - 3);
	out[2].y = 500 * (y + 1);
	out[3].x = 500 * (x - 4);
	out[3].y = 500 * (y + 1);
}
// Distance from the edge of the clipping square; name from the table
float
GetDistToPlane(const CVector2D &point, int32 plane)
{
	switch (plane) {
	case 0: return point.y + 0.99f;
	case 1: return 0.99f - point.y;
	case 2: return point.x + 0.99f;
	case 3: return 0.99f - point.x;
	}
	PC_ONLY(return 0.0f;)
}
//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
WrapRadarPoint(CVector2D *&point, CVector2D *first, CVector2D *end)
{
	if (point == end)
		point = first;
}

int32
CRadar::ClipRadarPoly(CVector2D *poly, const CVector2D *rect)
{
	CVector2D tmp[16];
	CVector2D *src = poly;
	int32 n = 4;
	bool outside = false;
	int32 i;
	for (i = 0; i != n; i++) {
		poly[i] = rect[i];
		if (!IsPointInsideRadar(poly[i]))
			outside = true;
	}
	if (!outside)
		return 4;
	CVector2D *dst = tmp;
	for (int32 plane = 0; plane != 4; plane++) {
		CVector2D *in = src;
		CVector2D *out = dst;
		dst = in;
		src = out;
		CVector2D *end = in + n;
		CVector2D *p = out;
		CVector2D *cur = in;
		while (cur != end) {
			CVector2D *next = cur + 1;
			WrapRadarPoint(next, in, end);
			float d1 = GetDistToPlane(*cur, plane);
			float d2 = GetDistToPlane(*next, plane);
			bool out1 = d1 < 0.0f;
			bool out2 = d2 < 0.0f;
			if (!out1 && out2) {
				*p++ = *cur;
				float t = d1 / (d1 - d2);
				p->x = cur->x + (next->x - cur->x) * t;
				p->y = cur->y + (next->y - cur->y) * t;
				p++;
			} else if (out1 && !out2) {
				float t = d1 / (d1 - d2);
				p->x = cur->x + (next->x - cur->x) * t;
				p->y = cur->y + (next->y - cur->y) * t;
				p++;
			} else if (!out1 && !out2)
				*p++ = *cur;
			cur++;
		}
		n = p - out;
		if (n < 3)
			return 0;
	}
	if (src != poly)
		memcpy(poly, src, n * sizeof(CVector2D));
	return n;
}

void
CRadar::DrawRadarSection(int32 x, int32 y)
{
	CVector2D worldPoly[8];
	CVector2D texCoords[8];
	CVector2D screenPoly[8];
	CVector2D radarPoly[16];
	CVector2D radarCorners[4];
	RslTexture *texture = nil;
	int32 i;
	GetTextureCorners(x, y, worldPoly);
	ClipRadarTileCoords(x, y);
	if (!CTheScripts::bPlayerIsInTheStadium) {
		int32 idx = RADAR_NUM_TILES * y + x;
		TexListDef *def = GetTexList(gRadarTexListIds[idx]);
		if (def->texList)
			texture = GetFirstTexture(def->texList);
		if (!texture)
			return;
		AddTexListRefForFrame(gRadarTexListIds[idx]);
	}
	for (i = 0; i < 4; i++)
		TransformRealWorldPointToRadarSpace(radarCorners[i], worldPoly[i]);
	int32 numVertices = ClipRadarPoly(radarPoly, radarCorners);
	if (numVertices < 3)
		return;
	float scaleX = 1.3333334f, scaleY = 1.6470588f;
	for (i = 0; i < numVertices; i++) {
		TransformRadarPointToRealWorldSpace(worldPoly[i], radarPoly[i]);
		TransformRealWorldToTexCoordSpace(texCoords[i], worldPoly[i], x, y);
		TransformRadarPointToScreenSpace(screenPoly[i], radarPoly[i], true);
		screenPoly[i].x *= scaleX;
		screenPoly[i].y *= scaleY;
	}
	if (CTheScripts::bPlayerIsInTheStadium) {
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
		CSprite2d::SetVertices(
			numVertices, (float *)screenPoly, (float *)texCoords, CRGBA(204, 204, 204, m_RadarAlpha));
	} else {
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(texture));
		CSprite2d::SetVertices(
			numVertices, (float *)screenPoly, (float *)texCoords, CRGBA(255, 255, 255, m_RadarAlpha));
	}
#ifdef LCS_LIBRW
	for (i = 0; i < 4; i++) {
		TransformRadarPointToRealWorldSpace(worldPoly[i], radarCorners[i]);
		TransformRealWorldToTexCoordSpace(texCoords[i], worldPoly[i], x, y);
	}
	ReplayRadarTile(&worldPoly[0].x, &texCoords[0].x);
#endif
	Draw2DPrimitive(rslPRIMTYPETRIFAN, CSprite2d::maVertices, numVertices);
}
void
CRadar::DrawRadarMask()
{
	//! FAKE: a guard that is never set; without it two stack slots are exchanged
	bool bUnused = false;
	CVector2D corners[4] = { CVector2D(1.0f, -1.0f), CVector2D(1.0f, 1.0f), CVector2D(-1.0f, 1.0f),
		CVector2D(-1.0f, -1.0f) };
	CVector2D out[8];
	CVector2D in;
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, nil);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDZERO);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
	RslRenderStateSet(rslRENDERSTATESHADEMODE, (void *)rslSHADEMODEFLAT);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
	for (int32 i = 0; i < 4; i++) {
		in = corners[i];
		TransformRadarPointToScreenSpace(out[0], in, true);
		if (bUnused)
			out[0].x *= 1.3333334f;
		out[0].x *= 1.3333334f;
		out[0].y *= 1.6470588f;
		for (int32 j = 0; j < 7; j++) {
			in.x = Cos(j * (HALFPI / 6.0f)) * corners[i].x;
			in.y = Sin(j * (HALFPI / 6.0f)) * corners[i].y;
			TransformRadarPointToScreenSpace(out[j + 1], in, true);
			out[j + 1].x *= 1.3333334f;
			out[j + 1].y *= 1.6470588f;
		}
		CSprite2d::SetMaskVertices(8, (float *)out);
		Draw2DPrimitive(rslPRIMTYPETRIFAN, CSprite2d::maVertices, 8);
	}
}
void
CRadar::StreamRadarSections(const CVector &pos)
{
	StreamRadarSections(
		(int32)floorf((pos.x + 2000.0f) / RADAR_TILE_SIZE), (int32)ceilf(7.0f - (pos.y + 2000.0f) / RADAR_TILE_SIZE));
}
void
CRadar::DrawRadarMap()
{
	gGSDevice.SetWrap(1, 1);
	CRect rect(CHud::GetRadarPosX(), CHud::GetRadarPosY(), CHud::GetRadarPosX() + CHud::GetRadarSizeX(),
		CHud::GetRadarPosY() + CHud::GetRadarSizeY());
	REPLAY(ReplayRadar(&vec2DRadarOrigin.x, cachedAngle, m_radarRange);)
	DrawRadarMask();
	CVector2D pos;
	pos.x = vec2DRadarOrigin.x + 2000.0f;
	pos.y = vec2DRadarOrigin.y + 2000.0f;
	int32 x = (int32)floorf(pos.x / RADAR_TILE_SIZE);
	int32 y = (int32)ceilf(7.0f - pos.y / RADAR_TILE_SIZE);
	StreamRadarSections(x, y);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
	RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
	RslRenderStateSet(rslRENDERSTATETEXTUREFILTER, (void *)rslFILTERLINEAR);
	RslRenderStateSet(rslRENDERSTATESHADEMODE, (void *)rslSHADEMODEFLAT);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)TRUE);
	RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
	RslRenderStateSet((RslRenderState)2, (void *)1);
	RslRenderStateSet((RslRenderState)3, (void *)0);
	DrawRadarSection(x - 1, y - 1);
	DrawRadarSection(x, y - 1);
	DrawRadarSection(x + 1, y - 1);
	DrawRadarSection(x - 1, y);
	DrawRadarSection(x, y);
	DrawRadarSection(x + 1, y);
	DrawRadarSection(x - 1, y + 1);
	DrawRadarSection(x, y + 1);
	DrawRadarSection(x + 1, y + 1);
	RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)FALSE);
	RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)FALSE);
	gGSDevice.SetWrap(0, 0);
}
float
CRadar::AdjustForWideScreen(float x)
{
	if (!WIDE_LAYOUT(CMenuManager::m_PrefsFogLightEffects))
		x *= 1.1111112f;
	return x;
}
