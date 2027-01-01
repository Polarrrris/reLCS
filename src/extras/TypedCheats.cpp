// The cheats as words that are typed, like those of the PC version of Vice City: the same word for the same effect.
// "IFIWEREARICHMAN" is that of GTA III; the last five are ours, no other game has these cheats. The codes of the
// controller stay as they are (Pad.cpp)
#include "types.h"
#include "credits.h"
#include "cutscenemgr.h"
#include "hud.h"
#include "text.h"
#include "world.h"
#include "typedcheats.h"
#include "../skel/sdlinput.h"

extern bool gTopsyTurvyCheat; // RslCamera.cpp
void WeaponCheat1(); // Pad.cpp, all of them
void WeaponCheat2();
void WeaponCheat3();
void MoneyCheat();
void ArmourCheat();
void HealthCheat(uint8 message);
void WantedLevelUpCheat();
void WantedLevelDownCheat();
void SunnyWeatherCheat();
void ExtraSunnyWeatherCheat();
void CloudyWeatherCheat();
void RainyWeatherCheat();
void FoggyWeatherCheat();
void RhinoCheat();
void TrashmasterCheat();
void ChangePlayerCheat();
void FastWeatherCheat();
void BlowUpCarsCheat();
void MayhemCheat();
void EverybodyAttacksPlayerCheat();
void WeaponsForAllCheat();
void FastTimeCheat();
void SlowTimeCheat();
void StrongGripCheat();
void SuicideCheat();
void TrafficLightsCheat();
void MadCarsCheat();
void PinkCarsCheat();
void BlackCarsCheat();
void BackToTheFuture();
void DoShowChaseStatCheat();
void BigHeadsCheat();
void BikeWheelsCheat();
void PickUpChicksCheat();
void FannyMagnetCheat();
void GlassCarsCheat();

static void
FullHealth()
{
	HealthCheat(true);
}

static void
UpsideDown()
{
	gTopsyTurvyCheat = !gTopsyTurvyCheat;
	CHud::SetHelpMessage(TheText.Get("CHEAT1"), true, false, true);
}

static void
ShowCredits()
{
	CCredits::Start(0);
}

static const struct {
	const char *word;
	void (*cheat)();
} gCheats[] = {
	{ "THUGSTOOLS", WeaponCheat1 },
	{ "PROFESSIONALTOOLS", WeaponCheat2 },
	{ "NUTTERTOOLS", WeaponCheat3 },
	{ "PRECIOUSPROTECTION", ArmourCheat },
	{ "ASPIRINE", FullHealth },
	{ "YOUWONTTAKEMEALIVE", WantedLevelUpCheat },
	{ "LEAVEMEALONE", WantedLevelDownCheat },
	{ "APLEASANTDAY", SunnyWeatherCheat },
	{ "ALOVELYDAY", ExtraSunnyWeatherCheat },
	{ "ABITDRIEG", CloudyWeatherCheat },
	{ "CATSANDDOGS", RainyWeatherCheat },
	{ "CANTSEEATHING", FoggyWeatherCheat },
	{ "PANZER", RhinoCheat },
	{ "RUBBISHCAR", TrashmasterCheat },
	{ "LIFEISPASSINGMEBY", FastWeatherCheat },
	{ "BIGBANG", BlowUpCarsCheat },
	{ "STILLLIKEDRESSINGUP", ChangePlayerCheat },
	{ "FIGHTFIGHTFIGHT", MayhemCheat },
	{ "NOBODYLIKESME", EverybodyAttacksPlayerCheat },
	{ "OURGODGIVENRIGHTTOBEARARMS", WeaponsForAllCheat },
	{ "ONSPEED", FastTimeCheat },
	{ "BOOOOOORING", SlowTimeCheat },
	{ "GRIPISEVERYTHING", StrongGripCheat },
	{ "ICANTTAKEITANYMORE", SuicideCheat },
	{ "GREENLIGHT", TrafficLightsCheat },
	{ "MIAMITRAFFIC", MadCarsCheat },
	{ "AHAIRDRESSERSCAR", PinkCarsCheat },
	{ "IWANTITPAINTEDBLACK", BlackCarsCheat },
	{ "SEAWAYS", BackToTheFuture },
	{ "CHASESTAT", DoShowChaseStatCheat },
	{ "HOPINGIRL", PickUpChicksCheat },
	{ "FANNYMAGNET", FannyMagnetCheat },
	{ "IFIWEREARICHMAN", MoneyCheat },
	{ "GLASSCARS", GlassCarsCheat },
	{ "UPSIDEDOWN", UpsideDown },
	{ "BIGHEADS", BigHeadsCheat },
	{ "BIKEWHEELS", BikeWheelsCheat },
	{ "SHOWCREDITS", ShowCredits },
};

void
ProcessTypedCheats()
{
	static char typed[32]; // the last letters
	char letters[16];
	const int32 num = SkelInputLetters(letters, sizeof(letters));
	if (CCutsceneMgr::ms_running || FindPlayerPed() == nil)
		return;
	for (int32 i = 0; i < num; i++) {
		memmove(typed, typed + 1, sizeof(typed) - 2);
		typed[sizeof(typed) - 2] = letters[i];
		for (const auto &c : gCheats)
			if (strcmp(typed + sizeof(typed) - 1 - strlen(c.word), c.word) == 0) {
				typed[sizeof(typed) - 2] = ' ';
				c.cheat();
				break;
			}
	}
}
