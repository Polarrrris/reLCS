// What the PC program lets the player choose about the picture. The PS2 has nothing like it: rows and texts of the
// pages "GRAPHICS" and "PS2 GRAPHICS" for both games
#include "graphicsrows.h"
#include "../fakersl/gameside.h"

void GetPictureSize(int32 scale, uint32 *width, uint32 *height); // PictureManager.cpp

const sGraphicsPage gGraphicsPages[NUM_GRAPHICS_PAGES] = {
	{ "OWN_TIG", "OWN_GFX",
		{
			{ OWN_SHAPE, "OWN_SHP", { "OWN_SCR", "OWN_43" }, NUM_SETTINGS, false },
			{ OWN_RESOLUTION, "OWN_RES", { "OWN_R0", "OWN_R1", "OWN_R2" }, SETTING_SCALE, false },
			{ OWN_FRAMERATE, "OWN_FPS", { "OWN_30", "OWN_40", "OWN_60", "OWN_90", "OWN_120", "OWN_SCR" }, NUM_SETTINGS,
				false },
			{ OWN_SCALING, "OWN_SCL", { "OWN_SMO", "OWN_SHA" }, SETTING_SHARPSCALING, false },
			{ OWN_SHADERS, "OWN_SHD", { "OWN_CPL", "OWN_SIM" }, SETTING_SIMPLE, false },
			{ OWN_WHOLECITY, "OWN_CTY", { "OWN_SIM", "OWN_CPL" }, SETTING_WHOLECITY, false },
			{ OWN_DRAWDISTANCE, "OWN_DST", { "OWN_P0", "OWN_P1", "OWN_P2", "OWN_P3" }, NUM_SETTINGS, false },
			{ OWN_PEDESTRIANS, "OWN_PED", { "OWN_P0", "OWN_P1", "OWN_P2", "OWN_P3" }, NUM_SETTINGS, false },
			{ OWN_TRAFFIC, "OWN_CAR", { "OWN_P0", "OWN_P1", "OWN_P2", "OWN_P3" }, NUM_SETTINGS, false },
		},
		9 },
	{ "OWN_TIT", "OWN_PS2",
		{
			{ OWN_PS2GRAPHICS, "OWN_PS2", { "FEM_OFF", "FEM_ON" }, SETTING_PS2GRAPHICS, false },
			{ OWN_PS2RESOLUTION, "OWN_PRS", { "FEM_OFF", "OWN_448" }, SETTING_PS2RESOLUTION, true },
			{ OWN_SOFTENING, "OWN_SFT", { "FEM_OFF", "FEM_ON" }, SETTING_TVSOFTENING, true },
			{ OWN_COLOURS16, "OWN_DTH", { "FEM_OFF", "FEM_ON" }, SETTING_COLOURS16BIT, true },
			{ OWN_GLOW, "OWN_GLW", { "FEM_OFF", "FEM_ON" }, SETTING_GLOW, true },
			{ OWN_FILTER, "OWN_FLT", { "FEM_OFF", "FEM_ON" }, SETTING_COLOURFILTER, true },
#ifdef HAS_TRAILS
			{ OWN_TRAILS, "OWN_TRL", { "FEM_OFF", "FEM_ON" }, NUM_SETTINGS, true },
			{ OWN_ORIGINAL, nil, { "OWN_ORG" }, NUM_SETTINGS, false },
		},
		8 },
#else
			{ OWN_ORIGINAL, nil, { "OWN_ORG" }, NUM_SETTINGS, false },
		},
		7 },
#endif
};

const sGraphicsRow *
FindGraphicsRow(int32 id)
{
	for (const sGraphicsPage &p : gGraphicsPages)
		for (int32 i = 0; i < p.num; i++)
			if (p.rows[i].option == id)
				return &p.rows[i];
	return nil;
}

bool
IsRowDark(const sGraphicsRow &row)
{
	return row.needsPs2 && !GetSetting(SETTING_PS2GRAPHICS) ||
		row.option == OWN_RESOLUTION && SettingPs2(SETTING_PS2RESOLUTION);
}

int32
GetOwnPreference(int32 id)
{
	switch (id) {
	case OWN_FRAMERATE: return FrameRateIndex();
	case OWN_SHAPE: return !IsWideWanted();
	case OWN_DRAWDISTANCE: return PercentIndex(SETTING_DRAWDISTANCE);
	case OWN_PEDESTRIANS: return PercentIndex(SETTING_PEDESTRIANS);
	case OWN_TRAFFIC: return PercentIndex(SETTING_TRAFFIC);
#ifdef HAS_TRAILS
	case OWN_TRAILS: return AreTrailsWanted();
#endif
	}
	const sGraphicsRow *r = FindGraphicsRow(id);
	return r && r->setting != NUM_SETTINGS ? GetSetting(r->setting) : 0;
}

void
SetOwnPreference(int32 id, int32 value)
{
	switch (id) {
	case OWN_FRAMERATE: SetFrameRateIndex(value); return;
	case OWN_SHAPE: SetWideWanted(!value); return;
	case OWN_DRAWDISTANCE:
	case OWN_PEDESTRIANS:
	case OWN_TRAFFIC:
		SetPercentIndex((eSetting)(SETTING_DRAWDISTANCE + id - OWN_DRAWDISTANCE), value);
		ApplyWorldSettings();
		return;
#ifdef HAS_TRAILS
	case OWN_TRAILS: SetTrailsWanted(value != 0); return;
#endif
	}
	const sGraphicsRow *r = FindGraphicsRow(id);
	if (r && r->setting != NUM_SETTINGS)
		SetSetting(r->setting, value);
}

// The picture of the PS2: all rows of its page. The other page stays as it is: how fast and in which shape the picture
// is shown has its own rows there
void
LikeTheOriginal()
{
	SetSetting(SETTING_PS2GRAPHICS, 1);
	SetSetting(SETTING_PS2RESOLUTION, 1);
	SetSetting(SETTING_TVSOFTENING, 1);
	SetSetting(SETTING_COLOURS16BIT, 0);
	SetSetting(SETTING_GLOW, 1);
	SetSetting(SETTING_COLOURFILTER, 1);
#ifdef HAS_TRAILS
	SetTrailsWanted(true);
#endif
}

// ----- the texts, which no GXT file has. Letters beyond ASCII as in Latin-1
uint16 *
FindOwnText(const char *key)
{
	static const struct {
		const char *key, *english, *french, *german, *italian, *spanish;
	} texts[] = {
		// nil: as in English
		{ "OWN_TIG", "Graphics", "Graphismes", "Grafik", "Grafica", "Imagen" },
		{ "OWN_TIT", "PS2 Graphics" },
		{ "OWN_GFX", "GRAPHICS", "GRAPHISMES", "GRAFIK", "GRAFICA", "GR\301FICOS" },
		{ "OWN_PS2", "PS2 GRAPHICS", "GRAPHISMES PS2", "PS2-GRAFIK", "GRAFICA PS2", "GR\301FICOS PS2" },
		{ "OWN_ORG", "LIKE THE ORIGINAL PS2", "COMME LA PS2 D'ORIGINE", "WIE DIE ORIGINALE PS2",
			"COME LA PS2 ORIGINALE", "COMO LA PS2 ORIGINAL" },
		{ "OWN_FPS", "FRAME RATE", "IMAGES PAR SECONDE", "BILDRATE", "IMMAGINI AL SECONDO", "IM\301GENES POR SEGUNDO" },
		{ "OWN_RES", "RESOLUTION", "RESOLUTION", "AUFL\326SUNG", "RISOLUZIONE", "RESOLUCI\323N" },
		{ "OWN_SHP", "SCREEN SHAPE", "FORMAT D'IMAGE", "BILDFORMAT", "FORMATO SCHERMO", "FORMATO DE PANTALLA" },
		{ "OWN_SCL", "SCALING", "MISE A L'ECHELLE", "SKALIERUNG", "SCALATURA", "ESCALADO" },
		{ "OWN_SHD", "SHADERS (NEXT START)", "SHADERS (AU REDEMARRAGE)", "SHADER (NACH NEUSTART)",
			"SHADER (AL RIAVVIO)", "SHADERS (AL REINICIAR)" },
		{ "OWN_CPL", "FULL", "COMPLETS", "VOLL", "COMPLETI", "COMPLETOS" },
		{ "OWN_SIM", "SIMPLE", "SIMPLES", "EINFACH", "SEMPLICI", "SIMPLES" },
		{ "OWN_CTY", "DISTANT MODELS", "MODELES LOINTAINS", "ENTFERNTE MODELLE", "MODELLI LONTANI", "MODELOS LEJANOS" },
		{ "OWN_DST", "DRAW DISTANCE", "DISTANCE D'AFFICHAGE", "SICHTWEITE", "DISTANZA VISIVA", "DISTANCIA DE DIBUJO" },
		{ "OWN_PED", "PEDESTRIANS", "PIETONS", "FUSSG\304NGER", "PEDONI", "PEATONES" },
		{ "OWN_CAR", "TRAFFIC", "CIRCULATION", "VERKEHR", "TRAFFICO", "TR\301FICO" },
		{ "OWN_SFT", "TV SOFTENING", "ADOUCISSEMENT TV", "TV-WEICHZEICHNER", "SFOCATURA TV", "SUAVIZADO DE TV" },
		{ "OWN_DTH", "16 BIT COLOURS", "COULEURS 16 BITS", "16-BIT-FARBEN", "COLORI A 16 BIT", "COLORES DE 16 BITS" },
		{ "OWN_GLW", "GLOW", "HALO LUMINEUX", "LEUCHTEN", "BAGLIORE", "RESPLANDOR" },
		{ "OWN_FLT", "COLOUR FILTER", "FILTRE DE COULEUR", "FARBFILTER", "FILTRO COLORE", "FILTRO DE COLOR" },
		{ "OWN_SCR", "SAME AS SCREEN", "COMME L'ECRAN", "WIE BILDSCHIRM", "COME LO SCHERMO", "COMO LA PANTALLA" },
		{ "OWN_PRS", "ORIGINAL RESOLUTION", "RESOLUTION D'ORIGINE", "ORIGINALAUFL\326SUNG", "RISOLUZIONE ORIGINALE",
			"RESOLUCI\323N ORIGINAL" },
		{ "OWN_TRL", "TRAILS", "TRAINEES", "NACHZIEHEN", "SCIE", "ESTELAS" },
		{ "OWN_SMO", "SMOOTH", "LISSE", "WEICH", "MORBIDA", "SUAVE" },
		{ "OWN_SHA", "SHARP", "NETTE", "SCHARF", "NITIDA", "N\315TIDO" },
		{ "OWN_43", "4:3" },
		{ "OWN_448", "640 X 448" },
		{ "OWN_R0", "" },
		{ "OWN_R1", "" },
		{ "OWN_R2", "" }, // R0 to R2: worked out for this window
		{ "OWN_P0", "50 %" },
		{ "OWN_P1", "100 %" },
		{ "OWN_P2", "150 %" },
		{ "OWN_P3", "200 %" },
		{ "OWN_30", "30" },
		{ "OWN_40", "40" },
		{ "OWN_60", "60" },
		{ "OWN_90", "90" },
		{ "OWN_120", "120" },
	};
	enum { LONGEST = 32 };
	static uint16 text[ARRAY_SIZE(texts)][LONGEST]; // each has its place: a menu asks for several before it draws
	const bool colon = strncmp(key, "own_", 4) ==
		0; // the same with a colon behind it, as the menus have one after the name of each option
	if (!colon && strncmp(key, "OWN_", 4) != 0)
		return nil;
	for (const auto &t : texts) {
		if (strcmp(key + 4, t.key + 4) != 0)
			continue;
		const char *s = nil;
		switch (GameLanguage()) {
		case LANGUAGE_IS_FRENCH: s = t.french; break;
		case LANGUAGE_IS_GERMAN: s = t.german; break;
		case LANGUAGE_IS_ITALIAN: s = t.italian; break;
		case LANGUAGE_IS_SPANISH: s = t.spanish; break;
		default: break;
		}
		if (s == nil)
			s = t.english;
		char size[LONGEST];
		if (strncmp(t.key, "OWN_R", 5) == 0 && t.key[5] >= '0' && t.key[5] < '0' + NUM_SCALES) {
			uint32 width, height;
			GetPictureSize(t.key[5] - '0', &width, &height);
			sprintf(size, "%u X %u", width, height);
			s = size;
		}
		uint16 *to = text[&t - texts];
		uint32 i = 0;
		for (; s[i] && i < LONGEST - 2; i++)
			to[i] = GameLetter((uint8)s[i]);
		if (colon)
			to[i++] = ':';
		to[i] = 0;
		return to;
	}
	return nil;
}
