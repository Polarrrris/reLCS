// What the PC program lets the player choose about the picture, as in reVC. The PS2 has nothing like it: rows and texts of the page "PS2 GRAPHICS" for both games
#include "graphicsrows.h"
#include "../fakersl/gameside.h"

const sGraphicsRow gGraphicsRows[NUM_GRAPHICS_ROWS] = {
	{ OWN_PS2GRAPHICS, "OWN_PS2", { "FEM_OFF", "FEM_ON" }, SETTING_PS2GRAPHICS, false },
	{ OWN_FRAMERATE, "OWN_FPS", { "OWN_30", "OWN_40", "OWN_60", "OWN_90", "OWN_120", "OWN_SCR" }, NUM_SETTINGS, false },
	{ OWN_RESOLUTION, "OWN_RES", { "OWN_R0", "OWN_R1", "OWN_SCR" }, SETTING_RESOLUTION, false },
	{ OWN_SHAPE, "OWN_SHP", { "OWN_FUL", "OWN_43" }, NUM_SETTINGS, false },
	{ OWN_SCALING, "OWN_SCL", { "OWN_SMO", "OWN_SHA" }, SETTING_SHARPSCALING, false },
	{ OWN_SHADERS, "OWN_SHD", { "OWN_CPL", "OWN_SIM" }, SETTING_SIMPLE, false },
	{ OWN_SOFTENING, "OWN_SFT", { "FEM_OFF", "FEM_ON" }, SETTING_TVSOFTENING, true },
	{ OWN_COLOURS16, "OWN_DTH", { "FEM_OFF", "FEM_ON" }, SETTING_COLOURS16BIT, true },
	{ OWN_GLOW, "OWN_GLW", { "FEM_OFF", "FEM_ON" }, SETTING_GLOW, true },
	{ OWN_FILTER, "OWN_FLT", { "FEM_OFF", "FEM_ON" }, SETTING_COLOURFILTER, true },
	{ OWN_ORIGINAL, nil, { "OWN_ORG" }, NUM_SETTINGS, false },
};

int32
GetOwnPreference(int32 id)
{
	switch(id){
	case OWN_FRAMERATE: return FrameRateIndex();
	case OWN_SHAPE: return !IsWideWanted();
	}
	for(const sGraphicsRow &r : gGraphicsRows)
		if(r.option == id && r.setting != NUM_SETTINGS)
			return GetSetting(r.setting);
	return 0;
}

void
SetOwnPreference(int32 id, int32 value)
{
	switch(id){
	case OWN_FRAMERATE: SetFrameRateIndex(value); return;
	case OWN_SHAPE: SetWideWanted(!value); return;
	}
	for(const sGraphicsRow &r : gGraphicsRows)
		if(r.option == id && r.setting != NUM_SETTINGS)
			SetSetting(r.setting, value);
}

// The picture and the speed of the PS2. The short shaders stay: they only change at the next start, and a slow machine needs them
void
LikeTheOriginal()
{
	SetSetting(SETTING_PS2GRAPHICS, 1);
	SetSetting(SETTING_FRAMERATE, 30);
	SetSetting(SETTING_RESOLUTION, RESOLUTION_PS2);
	SetSetting(SETTING_SHARPSCALING, 0);
	SetSetting(SETTING_TVSOFTENING, 1);
	SetSetting(SETTING_COLOURS16BIT, 0);
	SetSetting(SETTING_GLOW, 1);
	SetSetting(SETTING_COLOURFILTER, 1);
	ResetGamePicture();
	SetWideWanted(false);
}

// ----- the texts, which no GXT file has. Letters beyond ASCII as in Latin-1
uint16*
FindOwnText(const char *key)
{
	static const struct { const char *key, *english, *french, *german, *italian, *spanish; } texts[] = {	// nil: as in English
		{ "OWN_TIT", "PS2 Graphics" },
		{ "OWN_PS2", "PS2 GRAPHICS", "GRAPHISMES PS2", "PS2-GRAFIK", "GRAFICA PS2", "GR\301FICOS PS2" },
		{ "OWN_ORG", "LIKE THE ORIGINAL PS2", "COMME LA PS2 D'ORIGINE", "WIE DIE ORIGINALE PS2", "COME LA PS2 ORIGINALE", "COMO LA PS2 ORIGINAL" },
		{ "OWN_FPS", "FRAME RATE", "IMAGES PAR SECONDE", "BILDRATE", "IMMAGINI AL SECONDO", "IM\301GENES POR SEGUNDO" },
		{ "OWN_RES", "RESOLUTION", "RESOLUTION", "AUFL\326SUNG", "RISOLUZIONE", "RESOLUCI\323N" },
		{ "OWN_SHP", "SCREEN SHAPE", "FORMAT D'IMAGE", "BILDFORMAT", "FORMATO SCHERMO", "FORMATO DE PANTALLA" },
		{ "OWN_SCL", "SCALING", "MISE A L'ECHELLE", "SKALIERUNG", "SCALATURA", "ESCALADO" },
		{ "OWN_SHD", "SHADERS (NEXT START)", "SHADERS (AU REDEMARRAGE)", "SHADER (NACH NEUSTART)", "SHADER (AL RIAVVIO)", "SHADERS (AL REINICIAR)" },
		{ "OWN_CPL", "FULL", "COMPLETS", "VOLL", "COMPLETI", "COMPLETOS" },
		{ "OWN_SIM", "SIMPLE", "SIMPLES", "EINFACH", "SEMPLICI", "SIMPLES" },
		{ "OWN_SFT", "TV SOFTENING", "ADOUCISSEMENT TV", "TV-WEICHZEICHNER", "SFOCATURA TV", "SUAVIZADO DE TV" },
		{ "OWN_DTH", "16 BIT COLOURS", "COULEURS 16 BITS", "16-BIT-FARBEN", "COLORI A 16 BIT", "COLORES DE 16 BITS" },
		{ "OWN_GLW", "GLOW", "HALO LUMINEUX", "LEUCHTEN", "BAGLIORE", "RESPLANDOR" },
		{ "OWN_FLT", "COLOUR FILTER", "FILTRE DE COULEUR", "FARBFILTER", "FILTRO COLORE", "FILTRO DE COLOR" },
		{ "OWN_SCR", "SAME AS SCREEN", "COMME L'ECRAN", "WIE BILDSCHIRM", "COME LO SCHERMO", "COMO LA PANTALLA" },
		{ "OWN_FUL", "FULL SCREEN", "PLEIN ECRAN", "VOLLBILD", "SCHERMO INTERO", "PANTALLA COMPLETA" },
		{ "OWN_SMO", "SMOOTH", "LISSE", "WEICH", "MORBIDA", "SUAVE" },
		{ "OWN_SHA", "SHARP", "NETTE", "SCHARF", "NITIDA", "N\315TIDO" },
		{ "OWN_43", "4:3" }, { "OWN_R0", "640 X 448" }, { "OWN_R1", "1280 X 896" },
		{ "OWN_30", "30" }, { "OWN_40", "40" }, { "OWN_60", "60" }, { "OWN_90", "90" }, { "OWN_120", "120" },
	};
	enum { LONGEST = 32 };
	static uint16 text[ARRAY_SIZE(texts)][LONGEST];	// each has its place: a menu asks for several before it draws
	const bool colon = strncmp(key, "own_", 4) == 0;	// the same with a colon behind it: the menu of LCS has one after the name of each option
	if(!colon && strncmp(key, "OWN_", 4) != 0)
		return nil;
	for(const auto &t : texts){
		if(strcmp(key + 4, t.key + 4) != 0)
			continue;
		const char *s = nil;
		switch(GameLanguage()){
		case LANGUAGE_IS_FRENCH: s = t.french; break;
		case LANGUAGE_IS_GERMAN: s = t.german; break;
		case LANGUAGE_IS_ITALIAN: s = t.italian; break;
		case LANGUAGE_IS_SPANISH: s = t.spanish; break;
		default: break;
		}
		if(s == nil)
			s = t.english;
		uint16 *to = text[&t - texts];
		uint32 i = 0;
		for(; s[i] && i < LONGEST - 2; i++)
			to[i] = GameLetter((uint8)s[i]);
		if(colon)
			to[i++] = ':';
		to[i] = 0;
		return to;
	}
	return nil;
}
