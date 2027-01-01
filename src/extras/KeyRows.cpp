#include "graphicsrows.h"
#include "keyrows.h"
#include "mouselook.h"
#include "../fakersl/gameside.h"
#include "../skel/keys.h"
#include "../skel/situation.h"

// as in sdlinput.h
enum {
	SITUATION_FOOT,
	SITUATION_FIRSTPERSON,
	SITUATION_CAR,
	SITUATION_FLY,
	SITUATION_SCENE,
	SITUATION_MENU,
	SITUATION_SCRIPT
};
enum {
	L2 = 1,
	R2 = 2,
	L1 = 4,
	R1 = 8,
	TRIANGLE = 0x10,
	CIRCLE = 0x20,
	CROSS = 0x40,
	SQUARE = 0x80,
	SELECT = 0x100,
	L3 = 0x200,
	R3 = 0x400,
	UP = 0x1000,
	DOWN = 0x4000,
	STICK = LS_LEFT | LS_RIGHT | LS_UP | LS_DOWN,
	MOUSE = 0x4000000 // the stick that looks
};

static const int32 gSensitivities[] = { 25, 50, 75, 100, 150, 200, 300 };
static const sGraphicsPage gMousePage = { "OWN_TIM", "OWN_KBM",
	{
		{ OWN_SENSITIVITY, "OWN_SEN", { "OWN_M0", "OWN_M1", "OWN_M2", "OWN_M3", "OWN_M4", "OWN_M5", "OWN_M6" },
			NUM_SETTINGS, false },
		{ OWN_INVERT, "OWN_INV", { "FEM_OFF", "FEM_ON" }, NUM_SETTINGS, false },
		{ OWN_MOUSEAIM, "OWN_AIM", { "OWN_AI0", "OWN_AI1" }, NUM_SETTINGS, false },
		{ OWN_LINK + PAGE_KEYS + KEYS_FOOT, nil, { "OWN_KP0" }, NUM_SETTINGS, false },
		{ OWN_LINK + PAGE_KEYS + KEYS_WEAPONS, nil, { "OWN_KP1" }, NUM_SETTINGS, false },
		{ OWN_LINK + PAGE_KEYS + KEYS_DRIVING, nil, { "OWN_KP2" }, NUM_SETTINGS, false },
		{ OWN_LINK + PAGE_KEYS + KEYS_VEHICLE, nil, { "OWN_KP3" }, NUM_SETTINGS, false },
		{ OWN_STANDARDKEYS, nil, { "OWN_STD" }, NUM_SETTINGS, false },
	},
	8 };

const sGraphicsPage &
GetKeyPage(int32 page)
{
	if (page == 0)
		return gMousePage;
	static sGraphicsPage pages[NUM_KEY_PAGES];
	static char labels[NUM_KEY_PAGES * MAX_GRAPHICS_ROWS][2][12];
	static const char *const titles[NUM_KEY_PAGES] = { "OWN_KT0", "OWN_KT1", "OWN_KT2", "OWN_KT3" };
	sGraphicsPage &p = pages[--page];
	if (p.num == 0) {
		p.title = titles[page];
		for (int32 i = 0; i < KeysNumActions() && p.num < MAX_GRAPHICS_ROWS; i++)
			if (KeysAction(i).page == page) {
				char (*label)[12] = labels[i];
				sprintf(label[0], "OWN_A%02d", i);
				sprintf(label[1], "OWN_K%02d", i);
				sGraphicsRow &r = p.rows[p.num++];
				r.option = OWN_KEY + i;
				r.label = label[0];
				r.choices[0] = label[1];
				r.setting = NUM_SETTINGS;
			}
	}
	return p;
}

bool
GetKeyPreference(int32 id, int32 *value)
{
	*value = 0;
	switch (id) {
	case OWN_SENSITIVITY:
		while (*value < (int32)ARRAY_SIZE(gSensitivities) - 1 &&
			gSensitivities[*value] < GetSetting(SETTING_MOUSESENSITIVITY))
			++*value;
		return true;
	case OWN_INVERT: *value = GetSetting(SETTING_MOUSEINVERT); return true;
	case OWN_MOUSEAIM: *value = GetSetting(SETTING_MOUSEAIM); return true;
	}
	return id >= OWN_STANDARDKEYS;
}

bool
SetKeyPreference(int32 id, int32 value)
{
	switch (id) {
	case OWN_SENSITIVITY: SetSetting(SETTING_MOUSESENSITIVITY, gSensitivities[value]); return true;
	case OWN_INVERT: SetSetting(SETTING_MOUSEINVERT, value); return true;
	case OWN_MOUSEAIM: SetSetting(SETTING_MOUSEAIM, value); return true;
	}
	return id >= OWN_STANDARDKEYS;
}

static eKeyLanguage
KeyLanguage(int32 language)
{
	switch (language) {
	case LANGUAGE_IS_FRENCH: return KEYNAMES_FRENCH;
	case LANGUAGE_IS_GERMAN: return KEYNAMES_GERMAN;
	case LANGUAGE_IS_ITALIAN: return KEYNAMES_ITALIAN;
	case LANGUAGE_IS_SPANISH: return KEYNAMES_SPANISH;
	}
	return KEYNAMES_ENGLISH;
}

static const char *
ActionText(int32 action, eKeyLanguage language)
{
	static const struct {
		const char *name; // of sKeyAction
		const char *texts[5];
	} texts[] = {
		{ "walk_forward", { "FORWARD", "AVANCER", "VORW\304RTS", "AVANTI", "ADELANTE" } },
		{ "walk_back", { "BACK", "RECULER", "R\334CKW\304RTS", "INDIETRO", "ATR\301S" } },
		{ "walk_left", { "LEFT", "GAUCHE", "LINKS", "SINISTRA", "IZQUIERDA" } },
		{ "walk_right", { "RIGHT", "DROITE", "RECHTS", "DESTRA", "DERECHA" } },
		{ "sprint", { "SPRINT", "SPRINTER", "SPRINTEN", "SCATTO", "CORRER" } },
		{ "jump", { "JUMP", "SAUTER", "SPRINGEN", "SALTO", "SALTAR" } },
		{ "enter_vehicle", { "ENTER VEHICLE", "MONTER", "EINSTEIGEN", "ENTRA NEL VEICOLO", "SUBIR AL VEH\315CULO" } },
		{ "action",
			{ "ACTION, PHONE", "ACTION, TELEPHONE", "AKTION, TELEFON", "AZIONE, TELEFONO", "ACCI\323N, TEL\311FONO" } },
		{ "look_behind",
			{ "LOOK BACK, SIDE JOBS", "ARRIERE, MISSIONS", "ZUR\334CKSEHEN, JOBS", "DIETRO, LAVORI",
				"ATR\301S, TRABAJOS" } },
		{ "camera", { "CAMERA", "CAMERA", "KAMERA", "TELECAMERA", "C\301MARA" } },
		{ "fire", { "FIRE, HIT", "TIRER, FRAPPER", "FEUERN, SCHLAGEN", "SPARA, COLPISCI", "DISPARAR, GOLPEAR" } },
		{ "aim", { "AIM", "VISER", "ZIELEN", "MIRA", "APUNTAR" } },
		{ "free_aim", { "FREE AIM (LOCKED ON)", "VISEE LIBRE", "FREI ZIELEN", "MIRA LIBERA", "PUNTER\315A LIBRE" } },
		{ "previous_weapon",
			{ "PREVIOUS WEAPON", "ARME PRECEDENTE", "VORIGE WAFFE", "ARMA PRECEDENTE", "ARMA ANTERIOR" } },
		{ "next_weapon", { "NEXT WEAPON", "ARME SUIVANTE", "N\304CHSTE WAFFE", "ARMA SUCCESSIVA", "ARMA SIGUIENTE" } },
		{ "zoom_in", { "ZOOM IN", "ZOOM AVANT", "HERANZOOMEN", "AUMENTA ZOOM", "ACERCAR ZOOM" } },
		{ "zoom_out", { "ZOOM OUT", "ZOOM ARRIERE", "HERAUSZOOMEN", "RIDUCI ZOOM", "ALEJAR ZOOM" } },
		{ "accelerate", { "ACCELERATE", "ACCELERER", "GAS", "ACCELERA", "ACELERAR" } },
		{ "brake",
			{ "BRAKE, REVERSE", "FREINER, RECULER", "BREMSE, R\334CKW\304RTS", "FRENO, RETRO",
				"FRENAR, MARCHA ATR\301S" } },
		{ "steer_left", { "STEER LEFT", "GAUCHE", "LINKS", "SINISTRA", "IZQUIERDA" } },
		{ "steer_right", { "STEER RIGHT", "DROITE", "RECHTS", "DESTRA", "DERECHA" } },
		{ "handbrake", { "HANDBRAKE", "FREIN A MAIN", "HANDBREMSE", "FRENO A MANO", "FRENO DE MANO" } },
		{ "horn", { "HORN, SIREN", "KLAXON, SIRENE", "HUPE, SIRENE", "CLACSON, SIRENA", "CLAXON, SIRENA" } },
		{ "leave_vehicle",
			{ "LEAVE VEHICLE", "DESCENDRE", "AUSSTEIGEN", "ESCI DAL VEICOLO", "BAJAR DEL VEH\315CULO" } },
		{ "vehicle_fire", { "FIRE", "TIRER", "FEUERN", "SPARA", "DISPARAR" } },
		{ "radio", { "RADIO", "RADIO", "RADIO", "RADIO", "RADIO" } },
		{ "vehicle_camera", { "CAMERA", "CAMERA", "KAMERA", "TELECAMERA", "C\301MARA" } },
		{ "look_left",
			{ "LOOK LEFT", "REGARDER A GAUCHE", "NACH LINKS SEHEN", "GUARDA A SINISTRA", "MIRAR A LA IZQUIERDA" } },
		{ "look_right",
			{ "LOOK RIGHT", "REGARDER A DROITE", "NACH RECHTS SEHEN", "GUARDA A DESTRA", "MIRAR A LA DERECHA" } },
		{ "look_back", { "LOOK BACK", "REGARDER DERRIERE", "ZUR\334CKSEHEN", "GUARDA INDIETRO", "MIRAR ATR\301S" } },
		{ "side_job", { "SIDE JOBS", "MISSIONS ANNEXES", "NEBENJOBS", "LAVORI SECONDARI", "TRABAJOS" } },
		{ "lean_forward",
			{ "LEAN FORWARD", "SE PENCHER EN AVANT", "NACH VORN LEHNEN", "PIEGATI AVANTI", "INCLINARSE ADELANTE" } },
		{ "lean_back",
			{ "LEAN BACK", "SE PENCHER EN ARRIERE", "NACH HINTEN LEHNEN", "PIEGATI INDIETRO", "INCLINARSE ATR\301S" } },
		{ "nose_down",
			{ "AIRCRAFT: NOSE DOWN", "AVION : DESCENDRE", "FLUGZEUG: NASE RUNTER", "AEREO: GI\331",
				"AVI\323N: BAJAR MORRO" } },
		{ "nose_up",
			{ "AIRCRAFT: NOSE UP", "AVION : MONTER", "FLUGZEUG: NASE HOCH", "AEREO: SU", "AVI\323N: SUBIR MORRO" } },
	};
	for (const auto &t : texts)
		if (strcmp(t.name, KeysAction(action).name) == 0)
			return t.texts[language];
	return KeysAction(action).name;
}

const char *
FindKeyRowText(const char *key, int32 language)
{
	const eKeyLanguage l = KeyLanguage(language);
	const bool label = key[0] == 'A';
	if ((!label && key[0] != 'K') || key[1] < '0' || key[1] > '9' || key[2] < '0' || key[2] > '9' || key[3])
		return nil;
	const int32 action = (key[1] - '0') * 10 + key[2] - '0';
	if (action >= KeysNumActions())
		return nil;
	if (label)
		return ActionText(action, l);
	if (KeysWaiting() == action) {
		static const char *const press[] = { "PRESS A KEY", "APPUYEZ SUR UNE TOUCHE", "TASTE DR\334CKEN",
			"PREMI UN TASTO", "PULSA UNA TECLA" };
		return press[l];
	}
	static char text[100];
	char *to = text;
	*to = 0;
	for (int32 i = 0; i < 2; i++) // there is no room for the third
		if (const int32 k = KeysOf(action, i)) {
			if (to != text)
				to += sprintf(to, ", ");
			KeyName(k, l, to, 30);
			to += strlen(to);
		}
	return text[0] ? text : "-";
}

// ----- "Press ~k~ ~PDFW~ to fire"
bool
GetTokenKeyString(const char *token, uint16 *out)
{
	enum { ANY = -1, VEHICLE = -2 }; // the situation of now; in a vehicle
	static const struct {
		const char *token;
		int32 situation;
		uint32 pads[4];
	} tokens[] = {
		{ "AMBUY", SITUATION_SCRIPT, { CROSS } },
		{ "AMEXI", SITUATION_SCRIPT, { TRIANGLE } },
		{ "AMLEF", SITUATION_SCRIPT, { LS_LEFT } },
		{ "AMRIG", SITUATION_SCRIPT, { LS_RIGHT } },
		{ "AMMOV", SITUATION_SCRIPT, { STICK } },
		{ "ANS", SITUATION_FOOT, { L1 } },
		{ "CVEIW", ANY, { SELECT } },
		{ "DOARM", ANY, { L2, R2 } },
		{ "DOSIN", ANY, { CROSS } },
		{ "DOSLR", ANY, { LS_LEFT, LS_RIGHT } },
		{ "DOSUD", ANY, { LS_UP, LS_DOWN } },
		{ "FIREH", ANY, { MOUSE } },
		{ "FLDN", ANY, { DOWN } },
		{ "FLUP", ANY, { UP } },
		{ "FREE1", SITUATION_FOOT, { L3 } },
		{ "FREE2", ANY, { MOUSE } },
		{ "GOLFU", ANY, { CROSS } },
		{ "HEPI", SITUATION_FLY, { LS_LEFT, LS_RIGHT } },
		{ "HERO", SITUATION_FLY, { L2, R2 } },
		{ "PED_FIREWEAPON", SITUATION_FOOT, { CIRCLE } },
		{ "PDBAK", SITUATION_FOOT, { R3 } },
		{ "PDCTL", SITUATION_FOOT, { L2, R2 } },
		{ "PDCWE", SITUATION_FOOT, { L2, R2 } },
		{ "PDFW", SITUATION_FOOT, { CIRCLE } },
		{ "PDLOO", ANY, { MOUSE } },
		{ "PDLO2", ANY, { MOUSE } },
		{ "PDLT", SITUATION_FOOT, { R1 } },
		{ "PDSPR", SITUATION_FOOT, { CROSS } },
		{ "PUBL", SITUATION_FOOT, { SQUARE } },
		{ "PUCF", SITUATION_FOOT, { L1 } },
		{ "PUGR", SITUATION_FOOT, { TRIANGLE } },
		{ "PUHA", SITUATION_FOOT, { CROSS } },
		{ "PUNA", SITUATION_FOOT, { CIRCLE } },
		{ "PUTE", SITUATION_FOOT, { R1 } },
		{ "SNSLO", SITUATION_FIRSTPERSON, { L1 } },
		{ "SNZI", SITUATION_FIRSTPERSON, { SQUARE } },
		{ "SNZO", SITUATION_FIRSTPERSON, { CROSS } },
		{ "SWIMD", SITUATION_FOOT, { LS_UP, LS_LEFT, LS_DOWN, LS_RIGHT } },
		{ "SWIMF", SITUATION_FOOT, { CROSS } },
		{ "SWIMO", SITUATION_FOOT, { SQUARE } },
		{ "TAXJU", VEHICLE, { L3 } },
		{ "TGSUB", ANY, { R3 } },
		{ "TRSK", ANY, { CROSS } },
		{ "VEACC", VEHICLE, { CROSS } },
		{ "VEBRK", VEHICLE, { SQUARE } },
		{ "VECRS", VEHICLE, { L1 } },
		{ "VEEE", VEHICLE, { TRIANGLE } },
		{ "VEHB", VEHICLE, { R1 } },
		{ "VEHN", VEHICLE, { L3 } },
		{ "VELB", VEHICLE, { L2 | R2 } },
		{ "VELL", VEHICLE, { L2 } },
		{ "VELR", VEHICLE, { R2 } },
		{ "VEMAG", VEHICLE, { CIRCLE } },
		{ "VESTR", VEHICLE, { LS_LEFT, LS_RIGHT } },
		{ "VETD", ANY, { MOUSE } },
		{ "VETU", ANY, { MOUSE } },
		{ "VEWE2", VEHICLE, { R1 } },
		{ "VEWEA", ANY, { MOUSE } },
		{ "VEWEI", SITUATION_CAR, { UP, DOWN } },
		{ "VEWEP", VEHICLE, { CIRCLE } },
	};
	if (!IsMouseUsed())
		return false;
	const eKeyLanguage language = KeyLanguage(GameLanguage());
	for (const auto &t : tokens) {
		if (strcmp(t.token, token) != 0)
			continue;
		int32 situation = t.situation;
		if (situation == ANY || situation == VEHICLE) {
			const int32 now = GameSituation();
			if (now == SITUATION_CAR || now == SITUATION_FLY)
				situation = now;
			else if (situation == VEHICLE)
				situation = SITUATION_CAR;
			else
				situation = now == SITUATION_FIRSTPERSON || now == SITUATION_SCRIPT ? now : SITUATION_FOOT;
		}
		char text[120];
		text[0] = 0;
		for (uint32 pad : t.pads) {
			static const char *const mouse[] = { "MOUSE", "SOURIS", "MAUS", "MOUSE", "RAT\323N" };
			static const char *const arrows[] = { "ARROW KEYS", "FLECHES", "PFEILTASTEN", "TASTI FRECCIA", "FLECHAS" };
			char name[30] = "";
			if (pad == 0)
				break;
			if (pad == MOUSE || pad == STICK)
				strcpy(name, (pad == MOUSE ? mouse : arrows)[language]);
			else if (const int32 key = KeysFind(situation, pad))
				KeyName(key, language, name, sizeof(name));
			if (name[0] == 0)
				return false; // the player has taken the key away: the button of the controller
			if (text[0])
				strcat(text, " / ");
			strcat(text, name);
		}
		for (const char *c = text; *c; c++)
			*out++ = GameLetter((uint8)*c);
		*out = 0;
		return true;
	}
	return false;
}
