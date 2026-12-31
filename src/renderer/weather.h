// CWeather
#pragma once
#include "vector.h"
enum {
	WEATHER_RANDOM = -1,
	WEATHER_SUNNY = 0,
	WEATHER_CLOUDY,
	WEATHER_RAINY,
	WEATHER_FOGGY,
	WEATHER_EXTRA_SUNNY,
	WEATHER_HURRICANE,
	WEATHER_SNOW = 7
};
class CWeather {
public:
	static int32 SoundHandle, WeatherTypeInList;
	static int16 OldWeatherType, NewWeatherType, ForcedWeatherType;
	static bool LightningFlash, LightningBurst;
	static uint32 LightningStart, LightningFlashLastChange, WhenToPlayLightningSound, LightningDuration;
	static int32 StreamAfterRainTimer;
	static float ExtraSunnyness, Foggyness, CloudCoverage, Wind, Rain, Snow, InterpolationValue, WetRoads, Rainbow,
		SunGlare, WindClipped, TrafficLightsBrightness;
	static bool bScriptsForceRain;
	static CVector ExtraColourLightDir;
	static int16 Stored_OldWeatherType, Stored_NewWeatherType;
	static float Stored_InterpolationValue, Stored_Rain, Stored_Snow;
	static bool Stored_StateStored;
	static void Init();
	static void Update();
	static void ForceWeather(int16 weather);
	static void ForceWeatherNow(int16 weather);
	static void ReleaseWeather();
	static void AddStreamAfterRain();
	static void AddSplashesDuringHurricane();
	static void AddRain();
	static void RenderRainStreaks();
	static void StoreWeatherState();
	static void RestoreWeatherState();
	static void AddHeatHaze();
	static void AddBeastie();
};
struct tRainStreak {
	CUVector position, direction;
	uint32 timer;
}; // 0x1C bytes
enum { NUM_RAIN_STREAKS = 35 };
extern RslTexture *gpRainDropTex;
