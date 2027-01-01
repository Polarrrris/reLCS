// What the PC program lets the player choose about the picture. The PS2 has nothing like it: rows and texts of the
// pages "GRAPHICS" and "PS2 GRAPHICS" for both games
#include "graphicsrows.h"
#include "keyrows.h"
#include "windowrows.h"
#include "pcmenu.h"
#include "../fakersl/gameside.h"

const sGraphicsPage gGraphicsPages[NUM_GRAPHICS_PAGES] = {
	{ "OWN_TIG", "OWN_GFX",
		{
			{ OWN_SCREENMODE, "OWN_SMD", { "OWN_WIN", "OWN_FUL" }, NUM_SETTINGS, false },
			{ OWN_SHAPE, "OWN_SHP", { "OWN_SCR", "OWN_43", "OWN_54", "OWN_160", "OWN_169", "OWN_219" }, NUM_SETTINGS,
				false },
			{ OWN_RESOLUTION, "OWN_RES",
				{ "OWN_R0", "OWN_R1", "OWN_R2", "OWN_R3", "OWN_R4", "OWN_R5", "OWN_R6", "OWN_R7", "OWN_R8", "OWN_R9",
					"OWN_R10", "OWN_R11", "OWN_R12", "OWN_R13" },
				NUM_SETTINGS, false },
			{ OWN_RENDERSCALE, "OWN_RSC", { "OWN_S0", "OWN_S1", "OWN_S2", "OWN_S3", "OWN_S4", "OWN_S5", "OWN_S6" },
				NUM_SETTINGS, false },
			{ OWN_SCALING, "OWN_SCL", { "OWN_SMO", "OWN_SHA" }, SETTING_SHARPSCALING, false },
			{ OWN_ANTIALIASING, "OWN_AAL", { "FEM_OFF", "OWN_4X", "OWN_8X", "OWN_AUT" }, SETTING_ANTIALIASING, false },
			{ OWN_FRAMERATE, "OWN_FPS",
				{ "OWN_30", "OWN_40", "OWN_50", "OWN_60", "OWN_75", "OWN_90", "OWN_100", "OWN_120", "OWN_144",
					"OWN_165", "OWN_240", "OWN_SCR", "OWN_UNL" },
				NUM_SETTINGS, false },
			{ OWN_VSYNC, "OWN_VSY", { "FEM_OFF", "FEM_ON" }, SETTING_VSYNC, false },
			{ OWN_WHOLECITY, "OWN_CTY", { "OWN_SIM", "OWN_CPL" }, SETTING_WHOLECITY, false },
			{ OWN_DRAWDISTANCE, "OWN_DST", { "OWN_P0", "OWN_P1", "OWN_P2", "OWN_P3" }, NUM_SETTINGS, false },
			{ OWN_PEDESTRIANS, "OWN_PED", { "OWN_P0", "OWN_P1", "OWN_P2", "OWN_P3" }, NUM_SETTINGS, false },
			{ OWN_TRAFFIC, "OWN_CAR", { "OWN_P0", "OWN_P1", "OWN_P2", "OWN_P3" }, NUM_SETTINGS, false },
		},
		12 },
	{ "OWN_TIT", "OWN_PS2",
		{
			{ OWN_PS2GRAPHICS, "OWN_PS2", { "FEM_OFF", "FEM_ON" }, SETTING_PS2GRAPHICS, false },
			{ OWN_PS2RESOLUTION, "OWN_PRS", { "FEM_OFF", "OWN_448" }, SETTING_PS2RESOLUTION, true },
			{ OWN_SOFTENING, "OWN_SFT", { "FEM_OFF", "OWN_PS", "OWN_TV" }, SETTING_TVSOFTENING, true },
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

const sGraphicsRow gMissionRetryRow = { OWN_MISSIONRETRY, "OWN_RTR", { "FEM_OFF", "FEM_ON" }, SETTING_MISSIONRETRY,
	false };
const sGraphicsRow gMenuStyleRow = { OWN_MENUSTYLE, "OWN_MST", { "OWN_PC", "OWN_PS" }, SETTING_MENUSTYLE, false };
static const sGraphicsPage gRetryPage = { "OWN_TFL", nil,
	{
		{ OWN_TRYAGAIN, nil, { "OWN_TRY" }, NUM_SETTINGS, false },
		{ OWN_GOON, nil, { "OWN_GOE" }, NUM_SETTINGS, false },
	},
	2 };

const sGraphicsPage &
GetOwnPage(int32 page)
{
	if (page == PAGE_RETRY)
		return gRetryPage;
	return page < NUM_GRAPHICS_PAGES ? gGraphicsPages[page] : GetKeyPage(page - PAGE_MOUSE);
}

const sGraphicsRow *
FindGraphicsRow(int32 id)
{
	for (const sGraphicsPage &p : gGraphicsPages)
		for (int32 i = 0; i < p.num; i++)
			if (p.rows[i].option == id)
				return &p.rows[i];
	return id == gMissionRetryRow.option ? &gMissionRetryRow : id == gMenuStyleRow.option ? &gMenuStyleRow : nil;
}

bool
IsRowDark(const sGraphicsRow &row)
{
	switch (row.option) {
	case OWN_SCREENMODE: return IsWindowFixed();
	case OWN_RESOLUTION: return IsFullScreen() && SettingPs2(SETTING_PS2RESOLUTION);
	case OWN_RENDERSCALE:
	case OWN_ANTIALIASING: return SettingPs2(SETTING_PS2RESOLUTION);
	case OWN_SCALING: return SettingPs2(SETTING_TVSOFTENING) == SOFTENING_TELEVISION;
	}
	return row.needsPs2 && !GetSetting(SETTING_PS2GRAPHICS);
}

int32
GetOwnPreference(int32 id)
{
	int32 value;
	if (GetKeyPreference(id, &value))
		return value;
	switch (id) {
	case OWN_FRAMERATE: return FrameRateIndex();
	case OWN_SCREENMODE: return IsFullScreen();
	case OWN_SHAPE: return IsWideWanted() ? GetSetting(SETTING_SHAPE) : SHAPE_4_3;
	case OWN_RESOLUTION: return ResolutionIndex();
	case OWN_RENDERSCALE: return ScaleIndex();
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
	if (SetKeyPreference(id, value))
		return;
	switch (id) {
	case OWN_FRAMERATE: SetFrameRateIndex(value); return;
	case OWN_SCREENMODE: SetFullScreen(value != 0); return;
	case OWN_SHAPE: SetShape(value); return;
	case OWN_RESOLUTION: SetResolutionIndex(value); return;
	case OWN_RENDERSCALE: SetSetting(SETTING_SCALE, ScalePercent(value)); return;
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
	if (id == OWN_MENUSTYLE)
		MenuStyleChanged();
}

// The picture of the PS2: all rows of its page. The other page stays as it is: how fast and in which shape the picture
// is shown has its own rows there
void
LikeTheOriginal()
{
	SetSetting(SETTING_PS2GRAPHICS, 1);
	SetSetting(SETTING_PS2RESOLUTION, 1);
	SetSetting(SETTING_TVSOFTENING, SOFTENING_PS2);
	SetSetting(SETTING_COLOURS16BIT, 0);
	SetSetting(SETTING_GLOW, 1);
	SetSetting(SETTING_COLOURFILTER, 1);
#ifdef HAS_TRAILS
	SetTrailsWanted(true);
#endif
}

// ----- the texts, which no GXT file has. Letters beyond ASCII as in Latin-1
static uint16 *
ToLetters(uint16 *text, uint32 size, const char *s, bool colon)
{
	uint32 i = 0;
	for (; s[i] && i < size - 2; i++)
		text[i] = GameLetter((uint8)s[i]);
	if (colon)
		text[i++] = ':';
	text[i] = 0;
	return text;
}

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
		{ "OWN_SHP", "ASPECT RATIO", "FORMAT D'IMAGE", "BILDFORMAT", "FORMATO SCHERMO", "FORMATO DE PANTALLA" },
		{ "OWN_SMD", "DISPLAY MODE", "MODE D'AFFICHAGE", "ANZEIGE", "VISUALIZZAZIONE", "MODO DE PANTALLA" },
		{ "OWN_WIN", "WINDOW", "FENETRE", "FENSTER", "FINESTRA", "VENTANA" },
		{ "OWN_FUL", "FULL SCREEN", "PLEIN ECRAN", "VOLLBILD", "SCHERMO INTERO", "PANTALLA COMPLETA" },
		{ "OWN_VSY", "VSYNC", "SYNCHRO VERTICALE" },
		{ "OWN_UNL", "UNLIMITED", "ILLIMITE", "UNBEGRENZT", "ILLIMITATA", "SIN L\315MITE" },
		{ "OWN_SCL", "SCALING FILTER", "FILTRE D'ECHELLE", "SKALIERUNGSFILTER", "FILTRO DI SCALA",
			"FILTRO DE ESCALADO" },
		{ "OWN_RSC", "RENDER SCALE", "ECHELLE DE RENDU", "RENDERSKALIERUNG", "SCALA DI RENDERING",
			"ESCALA DE RENDERIZADO" },
		{ "OWN_CPL", "FULL", "COMPLETS", "VOLL", "COMPLETI", "COMPLETOS" },
		{ "OWN_SIM", "SIMPLE", "SIMPLES", "EINFACH", "SEMPLICI", "SIMPLES" },
		{ "OWN_CTY", "DISTANT MODELS", "MODELES LOINTAINS", "ENTFERNTE MODELLE", "MODELLI LONTANI", "MODELOS LEJANOS" },
		{ "OWN_DST", "DRAW DISTANCE", "DISTANCE D'AFFICHAGE", "SICHTWEITE", "DISTANZA VISIVA", "DISTANCIA DE DIBUJO" },
		{ "OWN_PED", "PEDESTRIANS", "PIETONS", "FUSSG\304NGER", "PEDONI", "PEATONES" },
		{ "OWN_CAR", "TRAFFIC", "CIRCULATION", "VERKEHR", "TRAFFICO", "TR\301FICO" },
		{ "OWN_SFT", "TV SOFTENING", "ADOUCISSEMENT TV", "TV-WEICHZEICHNER", "SFOCATURA TV", "SUAVIZADO DE TV" },
		{ "OWN_PS", "PS2" },
		{ "OWN_TV", "TELEVISION", "TELEVISEUR", "FERNSEHER", "TELEVISORE", "TELEVISOR" },
		{ "OWN_DTH", "16 BIT COLOURS", "COULEURS 16 BITS", "16-BIT-FARBEN", "COLORI A 16 BIT", "COLORES DE 16 BITS" },
		{ "OWN_GLW", "GLOW", "HALO LUMINEUX", "LEUCHTEN", "BAGLIORE", "RESPLANDOR" },
		{ "OWN_FLT", "COLOUR FILTER", "FILTRE DE COULEUR", "FARBFILTER", "FILTRO COLORE", "FILTRO DE COLOR" },
		{ "OWN_SCR", "SAME AS SCREEN", "COMME L'ECRAN", "WIE BILDSCHIRM", "COME LO SCHERMO", "COMO LA PANTALLA" },
		{ "OWN_PRS", "ORIGINAL RESOLUTION", "RESOLUTION D'ORIGINE", "ORIGINALAUFL\326SUNG", "RISOLUZIONE ORIGINALE",
			"RESOLUCI\323N ORIGINAL" },
		{ "OWN_TRL", "TRAILS", "TRAINEES", "NACHZIEHEN", "SCIE", "ESTELAS" },
		{ "OWN_SMO", "SMOOTH", "LISSE", "WEICH", "MORBIDA", "SUAVE" },
		{ "OWN_SHA", "SHARP", "NETTE", "SCHARF", "NITIDA", "N\315TIDO" },
		{ "OWN_KBM", "KEYBOARD AND MOUSE", "CLAVIER ET SOURIS", "TASTATUR UND MAUS", "TASTIERA E MOUSE",
			"TECLADO Y RAT\323N" },
		{ "OWN_TIM", "Keyboard and Mouse", "Clavier et souris", "Tastatur und Maus", "Tastiera e mouse",
			"Teclado y rat\363n" },
		{ "OWN_SEN", "MOUSE SENSITIVITY", "SENSIBILITE SOURIS", "MAUSEMPFINDLICHKEIT", "SENSIBILIT\300 MOUSE",
			"SENSIBILIDAD DEL RAT\323N" },
		{ "OWN_INV", "INVERT MOUSE UP/DOWN", "INVERSER HAUT/BAS", "MAUS INVERTIEREN", "INVERTI SU/GI\331",
			"INVERTIR ARRIBA/ABAJO" },
		{ "OWN_AIM", "AIMING", "VISEE", "ZIELEN", "MIRA", "PUNTER\315A" },
		{ "OWN_AI0", "LOCK ON", "AUTOMATIQUE", "AUTOMATISCH", "AUTOMATICA", "AUTOM\301TICA" },
		{ "OWN_AI1", "FREE", "LIBRE", "FREI", "LIBERA", "LIBRE" },
		{ "OWN_KP0", "KEYS: ON FOOT", "TOUCHES : A PIED", "TASTEN: ZU FUSS", "TASTI: A PIEDI", "TECLAS: A PIE" },
		{ "OWN_KP1", "KEYS: WEAPONS", "TOUCHES : ARMES", "TASTEN: WAFFEN", "TASTI: ARMI", "TECLAS: ARMAS" },
		{ "OWN_KP2", "KEYS: DRIVING", "TOUCHES : CONDUITE", "TASTEN: FAHREN", "TASTI: GUIDA", "TECLAS: CONDUCIR" },
		{ "OWN_KP3", "KEYS: MORE FOR VEHICLES", "TOUCHES : AUTRES VEHICULES", "TASTEN: MEHR ZU FAHRZEUGEN",
			"TASTI: ALTRO PER VEICOLI", "TECLAS: M\301S DE VEH\315CULOS" },
		{ "OWN_KT0", "Keys: on Foot", "Touches : \340 pied", "Tasten: zu Fu\337", "Tasti: a piedi", "Teclas: a pie" },
		{ "OWN_KT1", "Keys: Weapons", "Touches : armes", "Tasten: Waffen", "Tasti: armi", "Teclas: armas" },
		{ "OWN_KT2", "Keys: Driving", "Touches : conduite", "Tasten: Fahren", "Tasti: guida", "Teclas: conducir" },
		{ "OWN_KT3", "Keys: Vehicles", "Touches : v\351hicules", "Tasten: Fahrzeuge", "Tasti: veicoli",
			"Teclas: veh\355culos" },
		{ "OWN_STD", "STANDARD KEYS", "TOUCHES D'ORIGINE", "STANDARDTASTEN", "TASTI STANDARD", "TECLAS EST\301NDAR" },
		{ "OWN_TST", "Reset all Keys", "Touches d'origine", "Standardtasten", "Tasti standard", "Teclas est\341ndar" },
		{ "OWN_ST0", "KEEP MY KEYS", "GARDER MES TOUCHES", "MEINE TASTEN BEHALTEN", "TIENI I MIEI TASTI",
			"CONSERVAR MIS TECLAS" },
		{ "OWN_ST1", "RESET ALL KEYS", "TOUT REINITIALISER", "ALLE ZUR\334CKSETZEN", "RIPRISTINA TUTTI",
			"RESTABLECER TODAS" },
		{ "OWN_M0", "25 %" },
		{ "OWN_M1", "50 %" },
		{ "OWN_M2", "75 %" },
		{ "OWN_M3", "100 %" },
		{ "OWN_M4", "150 %" },
		{ "OWN_M5", "200 %" },
		{ "OWN_M6", "300 %" },
		{ "OWN_AAL", "ANTI-ALIASING", "ANTICRENELAGE", "KANTENGL\304TTUNG", "ANTI-ALIASING", "SUAVIZADO DE BORDES" },
		{ "OWN_4X", "4X" },
		{ "OWN_8X", "8X" },
		{ "OWN_AUT", "AUTO" },
		{ "OWN_RTR", "MISSION RETRY", "REESSAYER MISSIONS", "MISSION WIEDERHOLEN", "RIPROVA MISSIONI",
			"REINTENTAR MISIONES" },
		{ "OWN_MST", "MENU STYLE", "STYLE DU MENU", "MEN\334STIL", "STILE MENU", "ESTILO DE MEN\332" },
		{ "OWN_PC", "PC" },
		{ "OWN_RSM", "Resume", "Reprendre", "Weiter", "Riprendi", "Reanudar" },
		{ "OWN_OPT", "Options", "Options", "Optionen", "Opzioni", "Opciones" },
		{ "OWN_QIT", "Quit game", "Quitter", "Beenden", "Esci", "Salir" },
		{ "OWN_QIQ", "Do you want to quit? Everything since the last save will be lost.",
			"Voulez-vous quitter ? Tout depuis la derni\350re sauvegarde sera perdu.",
			"Willst du beenden? Alles seit dem letzten Speichern geht verloren.",
			"Vuoi uscire? Tutto ci\362 che segue l'ultimo salvataggio andr\340 perso.",
			"\277Quieres salir? Se perder\341 todo desde la \372ltima partida guardada." },
		{ "OWN_TFL", "Mission failed", "Mission \351chou\351e", "Mission gescheitert", "Missione fallita",
			"Misi\363n fallida" },
		{ "OWN_TRY", "TRY AGAIN", "REESSAYER", "NOCH EINMAL", "RIPROVA", "REINTENTAR" },
		{ "OWN_GOE", "CONTINUE", "CONTINUER", "WEITERSPIELEN", "CONTINUA", "CONTINUAR" },
		{ "OWN_43", "4:3" },
		{ "OWN_54", "5:4" },
		{ "OWN_160", "16:10" },
		{ "OWN_169", "16:9" },
		{ "OWN_219", "21:9" },
		{ "OWN_448", "640 X 448" },
		{ "OWN_P0", "50 %" },
		{ "OWN_P1", "100 %" },
		{ "OWN_P2", "150 %" },
		{ "OWN_P3", "200 %" },
		{ "OWN_30", "30" },
		{ "OWN_40", "40" },
		{ "OWN_50", "50" },
		{ "OWN_60", "60" },
		{ "OWN_75", "75" },
		{ "OWN_90", "90" },
		{ "OWN_100", "100" },
		{ "OWN_120", "120" },
		{ "OWN_144", "144" },
		{ "OWN_165", "165" },
		{ "OWN_240", "240" },
	};
	enum { LONGEST = 80 };
	static uint16 text[ARRAY_SIZE(texts)][LONGEST]; // each has its place: a menu asks for several before it draws
	const bool colon = strncmp(key, "own_", 4) ==
		0; // the same with a colon behind it, as the menus have one after the name of each option
	if (!colon && strncmp(key, "OWN_", 4) != 0)
		return nil;
	if (const char *s = FindKeyRowText(key + 4, GameLanguage())) {
		static uint16 rows[MAX_GRAPHICS_ROWS + 1][64]; // the labels of one page
		static uint32 next;
		next = (next + 1) % ARRAY_SIZE(rows);
		return ToLetters(rows[next], ARRAY_SIZE(rows[0]), s, colon);
	}
	if (key[4] == 'S' && key[5] >= '0' && key[5] <= '9') {
		static uint16 percents[NUM_SCALES][16];
		const int32 i = atoi(key + 5) % NUM_SCALES;
		char percent[16];
		sprintf(percent, "%d %%", ScalePercent(i));
		return ToLetters(percents[i], ARRAY_SIZE(percents[0]), percent, colon);
	}
	// worked out for this screen and this shape: the resolutions
	if (key[4] == 'R' && key[5] >= '0' && key[5] <= '9') {
		static uint16 sizes[MAX_RESOLUTIONS][24];
		const int32 i = atoi(key + 5);
		uint32 width = 0, height = 0;
		char size[24];
		GetResolution(i, &width, &height);
		sprintf(size, "%u X %u", width, height);
		return ToLetters(sizes[i % MAX_RESOLUTIONS], ARRAY_SIZE(sizes[0]), size, colon);
	}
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
		return ToLetters(text[&t - texts], LONGEST, s, colon);
	}
	return nil;
}
