#include "tostring.h"
#include "weather.h"
#include "timer.h"
#include "clock.h"
#include "general.h"
#include "timecycle.h"
#include "camera.h"
#include "render.h"
#include "particle.h"
#include "ZoneCull.h"
#include "game.h"
#include "pad.h"
#include "dmaudio.h"
#include "world.h"

extern RslTexture *gpRainDropTex; // Particle.cpp

static bool startStreamAfterRain = false;
int32 CWeather::SoundHandle = -5;
int32 CWeather::StreamAfterRainTimer = 800;

int32 CWeather::WeatherTypeInList;
int16 CWeather::OldWeatherType;
int16 CWeather::NewWeatherType;
int16 CWeather::ForcedWeatherType;
bool CWeather::LightningFlash;
bool CWeather::LightningBurst;
uint32 CWeather::LightningStart;
uint32 CWeather::LightningFlashLastChange;
uint32 CWeather::WhenToPlayLightningSound;
uint32 CWeather::LightningDuration;
float CWeather::ExtraSunnyness;
float CWeather::Foggyness;
float CWeather::CloudCoverage;
float CWeather::Wind;
float CWeather::Rain;
float CWeather::Snow;
float CWeather::InterpolationValue;
float CWeather::WetRoads;
float CWeather::Rainbow;
float CWeather::SunGlare;
float CWeather::WindClipped;
float CWeather::TrafficLightsBrightness;
bool CWeather::bScriptsForceRain;
int16 CWeather::Stored_OldWeatherType;
int16 CWeather::Stored_NewWeatherType;
float CWeather::Stored_InterpolationValue;
float CWeather::Stored_Rain;
float CWeather::Stored_Snow;
bool CWeather::Stored_StateStored;

float Windyness[] = {
	0.25f, // WEATHER_SUNNY
	0.7f, // WEATHER_CLOUDY
	1.0f, // WEATHER_RAINY
	0.0f, // WEATHER_FOGGY
	0.0f, // WEATHER_EXTRA_SUNNY
	2.0f, // WEATHER_HURRICANE
	0.0f, // WEATHER_EXTRACOLOURS
	0.0f, // WEATHER_SNOW
};

int16 WeatherTypesList[64] = {
	0,
	4,
	0,
	1,
	1,
	0,
	0,
	0,
	4,
	4,
	0,
	2,
	0,
	0,
	1,
	1,
	3,
	1,
	0,
	0,
	0,
	1,
	2,
	3,
	1,
	1,
	0,
	4,
	0,
	0,
	1,
	3,
	2,
	3,
	1,
	0,
	0,
	1,
	5,
	1,
	0,
	4,
	4,
	0,
	0,
	0,
	0,
	4,
	0,
	0,
	1,
	3,
	1,
	0,
	1,
	1,
	0,
	4,
	1,
	5,
	1,
	0,
	0,
	4,
};

tRainStreak Streaks[NUM_RAIN_STREAKS];
//! GUESS: only an empty loop over 400 objects is left of it in the original; perhaps the snow flakes (Snow above)
CVector2D gUnkSnowFlakes[400];

void
CWeather::Init()
{
	NewWeatherType = WEATHER_EXTRA_SUNNY;
	InterpolationValue = 0.0f;
	OldWeatherType = WEATHER_EXTRA_SUNNY;
	WeatherTypeInList = 0;
	WhenToPlayLightningSound = 0;
	bScriptsForceRain = false;
	ForcedWeatherType = WEATHER_RANDOM;
	SoundHandle = DMAudio.CreateEntity(AUDIOTYPE_WEATHER, (void *)1);
	if (SoundHandle >= 0)
		DMAudio.SetEntityStatus(SoundHandle, 1);
	ExtraColourLightDir = CVector(0.7f, 0.7f, 1.0f);
	ExtraColourLightDir.Normalise();
}

void
CWeather::Update()
{
	float newInterpolation = (CClock::GetMinutes() + CClock::GetSeconds() * (1.0f / 60.0f)) * (1.0f / 60.0f);
	if (newInterpolation < InterpolationValue) {
		// new hour
		OldWeatherType = NewWeatherType;
		if (ForcedWeatherType >= 0)
			NewWeatherType = ForcedWeatherType;
		else {
			WeatherTypeInList = (WeatherTypeInList + 1) % 64;
			NewWeatherType = WeatherTypesList[WeatherTypeInList];
		}
	}
	InterpolationValue = newInterpolation;

	if (CPad::GetPad(1)->GetLeftShockJustDown() && CPad::GetPad(1)->GetDPadRightJustDown()) {
		NewWeatherType = (NewWeatherType + 1) % 5;
		OldWeatherType = NewWeatherType;
	}

	// Lightning
	if (NewWeatherType == WEATHER_RAINY && OldWeatherType == WEATHER_RAINY && !CCullZones::CamNoRain() &&
		!CCullZones::PlayerNoRain() && pTimeCycle->m_ExtraColourInter <= 0.0f) {
		if (LightningBurst) {
			if ((CGeneral::GetRandomNumber() & 255) < 32) {
				LightningBurst = false;
				LightningDuration = Min(20u, CTimer::m_FrameCounter - LightningStart);
				LightningFlash = false;
				WhenToPlayLightningSound = CTimer::m_snTimeInMilliseconds + 150 * (20 - LightningDuration);
			} else if (CTimer::m_snTimeInMilliseconds - LightningFlashLastChange > 50) {
				bool oldLightningFlash = LightningFlash;
				LightningFlash = CGeneral::GetRandomTrueFalse();
				if (oldLightningFlash != LightningFlash)
					LightningFlashLastChange = CTimer::m_snTimeInMilliseconds;
			}
		} else {
			if (CGeneral::GetRandomNumber() < 200) {
				LightningBurst = true;
				LightningStart = CTimer::m_FrameCounter;
				LightningFlash = true;
				LightningFlashLastChange = CTimer::m_snTimeInMilliseconds;
			} else
				LightningFlash = false;
		}
	} else {
		LightningFlash = false;
		LightningBurst = false;
	}
	if (WhenToPlayLightningSound && CTimer::m_snTimeInMilliseconds > WhenToPlayLightningSound) {
		DMAudio.PlayOneShot(SoundHandle, SOUND_LIGHTNING, LightningDuration);
		CPad::GetPad(0)->StartShake(40 * LightningDuration + 100, 2 * LightningDuration + 80);
		WhenToPlayLightningSound = 0;
	}

	// Wet roads
	if (OldWeatherType == WEATHER_RAINY || OldWeatherType == WEATHER_HURRICANE || OldWeatherType == WEATHER_SNOW) {
		if (NewWeatherType == WEATHER_RAINY || NewWeatherType == WEATHER_HURRICANE || NewWeatherType == WEATHER_SNOW)
			WetRoads = 1.0f;
		else
			WetRoads = 1.0f - InterpolationValue;
	} else {
		if (NewWeatherType == WEATHER_RAINY || NewWeatherType == WEATHER_HURRICANE || NewWeatherType == WEATHER_SNOW)
			WetRoads = InterpolationValue;
		else
			WetRoads = 0.0f;
	}

	// Rain
	//! MAYBE: a variable up to the end of the calculation is needed for the match
	float newRain;
	if (NewWeatherType == WEATHER_RAINY || NewWeatherType == WEATHER_HURRICANE) {
		newRain = ((CTimer::m_snTimeInMilliseconds >> 14) & 1) * 0.33f;
		if (OldWeatherType != WEATHER_RAINY && OldWeatherType != WEATHER_HURRICANE) {
			if (InterpolationValue < 0.4f)
				newRain = 0.5f;
			else
				newRain = 0.25f + ((CTimer::m_snTimeInMilliseconds >> 14) & 1) * 0.25f;
		}
		if (newRain < 0.5f)
			newRain = 0.5f;
	} else
		newRain = 0.0f;
	Rain = newRain;

	// Snow: rises in the first quarter of the hour, falls again after the half hour
	float newSnow;
	if (NewWeatherType == WEATHER_SNOW) {
		newSnow = InterpolationValue * 4.0f;
		if (newSnow > 2.0f)
			newSnow -= (newSnow - 2.0f) * 2.0f;
		if (newSnow > 1.0f)
			newSnow = 1.0f;
	} else
		newSnow = 0.0f;
	Snow = newSnow;

	// Clouds
	if (OldWeatherType == WEATHER_SUNNY || OldWeatherType == WEATHER_EXTRA_SUNNY)
		CloudCoverage = 0.0f;
	else
		CloudCoverage = 1.0f - InterpolationValue;
	if (NewWeatherType != WEATHER_SUNNY && NewWeatherType != WEATHER_EXTRA_SUNNY)
		CloudCoverage += InterpolationValue;

	// Fog
	if (OldWeatherType != WEATHER_FOGGY && OldWeatherType != WEATHER_SNOW)
		Foggyness = 0.0f;
	else
		Foggyness = 1.0f - InterpolationValue;
	if (NewWeatherType == WEATHER_FOGGY || NewWeatherType == WEATHER_SNOW)
		Foggyness += InterpolationValue;

	// Extra sunnyness
	if (OldWeatherType != WEATHER_EXTRA_SUNNY)
		ExtraSunnyness = 0.0f;
	else
		ExtraSunnyness = 1.0f - InterpolationValue;
	if (NewWeatherType == WEATHER_EXTRA_SUNNY)
		ExtraSunnyness += InterpolationValue;

	// Rainbow
	if (OldWeatherType == WEATHER_CLOUDY &&
		(NewWeatherType == WEATHER_SUNNY || NewWeatherType == WEATHER_EXTRA_SUNNY) && InterpolationValue < 0.5f &&
		CClock::GetHours() > 6 && CClock::GetHours() < 21)
		Rainbow = 1.0f - 4.0f * Abs(InterpolationValue - 0.25f);
	else
		Rainbow = 0.0f;

	// Sun glare
	if (OldWeatherType != WEATHER_EXTRA_SUNNY)
		SunGlare = 0.0f;
	else
		SunGlare = 1.0f - InterpolationValue;
	if (NewWeatherType == WEATHER_EXTRA_SUNNY)
		SunGlare += InterpolationValue;
	if (SunGlare > 0.0f) {
		SunGlare = FMin(FMax(SunGlare * FMin(pTimeCycle->GetSunDirection().z * 7.0f, 1.0f), 0.0f), 1.0f);
		if (!CSpecialFX::bSnapShotActive)
			SunGlare *= 1.0f - (CGeneral::GetRandomNumber() & 0x1F) * 0.007f;
	}

	Wind = (1.0f - InterpolationValue) * Windyness[OldWeatherType] + InterpolationValue * Windyness[NewWeatherType];
	WindClipped = FMin(Wind, 1.0f);

	if (CClock::GetHours() > 20)
		TrafficLightsBrightness = 1.0f;
	else if (CClock::GetHours() > 19)
		TrafficLightsBrightness = CClock::GetMinutes() * (1.0f / 60.0f);
	else if (CClock::GetHours() > 6)
		TrafficLightsBrightness = 0.0f;
	else if (CClock::GetHours() > 5)
		TrafficLightsBrightness = 1.0f - CClock::GetMinutes() * (1.0f / 60.0f);
	else
		TrafficLightsBrightness = 1.0f;
	TrafficLightsBrightness = FMax(Snow, FMax(Rain, FMax(Foggyness, FMax(WetRoads, TrafficLightsBrightness))));

	AddRain();

	if ((NewWeatherType == WEATHER_SUNNY || NewWeatherType == WEATHER_EXTRA_SUNNY) && !CGame::currArea &&
		!CCutsceneMgr::ms_running && (CTimer::m_FrameCounter & 7) == 0) {
		if ((!FindPlayerPed()->CheckIfInTheAir() ||
				(FindPlayerPed()->CheckIfInTheAir() && FindPlayerPed()->GetPosition().z < 7.5f)) &&
			CClock::GetHours() > 6 && CClock::GetHours() < 18)
			AddHeatHaze();
	}

	if ((NewWeatherType == WEATHER_SUNNY || NewWeatherType == WEATHER_EXTRA_SUNNY) && !CGame::currArea &&
		!CCutsceneMgr::ms_running)
		AddBeastie();
}

void
CWeather::ForceWeather(int16 weather)
{
	ForcedWeatherType = weather;
}

void
CWeather::ForceWeatherNow(int16 weather)
{
	ForcedWeatherType = weather;
	OldWeatherType = weather;
	NewWeatherType = weather;
}

void
CWeather::ReleaseWeather()
{
	ForcedWeatherType = WEATHER_RANDOM;
}

void
CWeather::AddStreamAfterRain()
{
	if (CClock::GetHours() > 6 && CClock::GetHours() < 18) {
		RslRGBA colour = { 255, 255, 255, 24 };
		CVector pos;
		if (TheCamera.pTargetEntity)
			pos = TheCamera.pTargetEntity->GetPosition();
		else
			pos = TheCamera.GetPosition();
		bool foundGround;
		float groundZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &foundGround) + 0.2f;
		if (!foundGround)
			groundZ = pos.z + 0.75f;
		float maxDist = 30.0f, minDist = -10.0f;
		for (int32 i = 0; i < 20; i++) {
			float dist = CGeneral::GetRandomNumberInRange(minDist, maxDist) +
				(CGeneral::GetRandomNumber() & 0xFF) * (1.0f / 255.0f);
			float angle;
			int16 rnd = CGeneral::GetRandomNumber();
			if (rnd & 1)
				angle = (CGeneral::GetRandomNumber() & 0xFF) * (6.28f / 256.0f);
			else
				angle = TheCamera.Orientation + ((uint8)rnd - 128) * (1.0f / 160.0f);
			pos.x = TheCamera.GetPosition().x + dist * sinf(angle);
			pos.y = TheCamera.GetPosition().y + dist * cosf(angle);
			pos.z = groundZ;
			CVector steamPos(pos.x, pos.y, pos.z); // not used
			CParticle::AddParticle(PARTICLE_GROUND_STEAM, pos, CVector(0.0f, 0.0f, 0.015f), 0, 0.0f, colour);
		}
	} else {
		startStreamAfterRain = false;
		StreamAfterRainTimer = 800;
	}
}

void
CWeather::AddSplashesDuringHurricane()
{
	RslRGBA colour = { 255, 255, 255, 32 };
	CVector pos;
	if (TheCamera.pTargetEntity)
		pos = TheCamera.pTargetEntity->GetPosition();
	else
		pos = TheCamera.GetPosition();
	bool foundGround;
	float groundZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z, &foundGround) + 0.1f;
	if (!foundGround)
		groundZ = pos.z + 0.5f;
	float maxDist = 30.0f, minDist = -10.0f;
	for (int32 i = 0; i < 20; i++) {
		float dist =
			CGeneral::GetRandomNumberInRange(minDist, maxDist) + (CGeneral::GetRandomNumber() & 0xFF) * (1.0f / 255.0f);
		float angle;
		int16 rnd = CGeneral::GetRandomNumber();
		if (rnd & 1)
			angle = (CGeneral::GetRandomNumber() & 0xFF) * (6.28f / 256.0f);
		else
			angle = TheCamera.Orientation + ((uint8)rnd - 128) * (1.0f / 160.0f);
		pos.x = TheCamera.GetPosition().x + dist * sinf(angle);
		pos.y = TheCamera.GetPosition().y + dist * cosf(angle);
		pos.z = groundZ;
		if (foundGround) {
			CVector steamPos(pos.x, pos.y, pos.z); // not used
			CParticle::AddParticle(PARTICLE_GROUND_STEAM, pos, CVector(-0.002f, -0.002f, 0.015f), 0, 0.0f, colour);
		}
	}
}

void
unk_325C98()
{
	uint8 unused[0x20];
}

void
CWeather::AddRain()
{
	if (CCullZones::CamNoRain() || CCullZones::PlayerNoRain())
		return;
	if (pTimeCycle->m_ExtraColourInter > 0.0f)
		return;
	if (TheCamera.GetLookingLRBFirstPerson()) {
		CVehicle *vehicle = FindPlayerVehicle();
		if (vehicle && vehicle->CarHasRoof()) {
			CParticle::RemovePSystem(PARTICLE_RAINDROP_2D);
			return;
		}
	}

	if (Rain > 0.0f) {
		StreamAfterRainTimer = 800;
		startStreamAfterRain = true;
	} else if (startStreamAfterRain) {
		if (StreamAfterRainTimer > 0) {
			AddStreamAfterRain();
			StreamAfterRainTimer--;
		} else {
			startStreamAfterRain = false;
			StreamAfterRainTimer = 800;
		}
	}

	if (Wind > 1.1f)
		AddSplashesDuringHurricane();

	if (Rain > 0.1f) {
		int32 numDrops = 5.0f * Rain;
		CVector pos, dir, unused1, unused2, unused3, unused4,
			unused5; //! GUESS: unused1, unused2, unused3, unused4, unused5: inferred from the size of the frame
		RslRGBA colour = { 0, 0, 0, 0 };
		int32 frame;
		for (int32 i = 0; i < numDrops; i++) {
			pos.x = CGeneral::GetRandomNumberInRange(0, (int32)SCREEN_WIDTH);
			pos.y = CGeneral::GetRandomNumberInRange(0, (int32)SCREEN_HEIGHT / 5);
			pos.z = 0.0f;
			dir.x = 0.0f;
			dir.y = CGeneral::GetRandomNumberInRange(30.0f, 40.0f);
			dir.z = 0.0f;
			frame = (int32)Rain & 3;
			CParticle::AddParticle(PARTICLE_RAINDROP_2D, pos, dir, 0, CGeneral::GetRandomNumberInRange(0.1f, 0.75f),
				colour, 0, 0, frame, 0);

			pos.x = CGeneral::GetRandomNumberInRange(0, (int32)SCREEN_WIDTH);
			pos.y = CGeneral::GetRandomNumberInRange((int32)SCREEN_HEIGHT / 5, (int32)SCREEN_HEIGHT / 2);
			pos.z = 0.0f;
			dir.x = 0.0f;
			dir.y = CGeneral::GetRandomNumberInRange(30.0f, 40.0f);
			dir.z = 0.0f;
			frame = (int32)Rain & 3;
			CParticle::AddParticle(PARTICLE_RAINDROP_2D, pos, dir, 0, CGeneral::GetRandomNumberInRange(0.1f, 0.75f),
				colour, 0, 0, frame, 0);

			pos.x = CGeneral::GetRandomNumberInRange(0, (int32)SCREEN_WIDTH);
			pos.y = 0.0f;
			pos.z = 0.0f;
			dir.x = 0.0f;
			dir.y = CGeneral::GetRandomNumberInRange(30.0f, 40.0f);
			dir.z = 0.0f;
			frame = (int32)Rain & 3;
			CParticle::AddParticle(PARTICLE_RAINDROP_2D, pos, dir, 0, CGeneral::GetRandomNumberInRange(0.1f, 0.75f),
				colour, 0, 0, frame, 0);
		}
	}
}

void
RenderOneRainStreak(CVector pos, CVector unused, int32 intensity, bool scale, float distance)
{
	static float RandomTex, RandomTexX, RandomTexY;

	int32 brightness = (int32)(intensity * 3.5f);
	if (brightness > 255)
		brightness = 255;
	// a quad that faces the camera and leans slightly towards it
	CVector right, up;
	CVector toCamera(pos.x - TheCamera.GetPosition().x, pos.y - TheCamera.GetPosition().y, 0.0f);
	toCamera.Normalise();
	right.x = -toCamera.y;
	right.y = toCamera.x;
	right.z = 0.0f;
	if (right.x == 0.0f && right.y == 0.0f)
		right.x = 1.0f;
	up = CVector(0.0f, 0.0f, 1.0f);
	up -= toCamera * 0.1f;
	up.Normalise();

	TempBufferRenderIndexList[TempBufferIndicesStored + 0] = TempBufferVerticesStored + 0;
	TempBufferRenderIndexList[TempBufferIndicesStored + 1] = TempBufferVerticesStored + 2;
	TempBufferRenderIndexList[TempBufferIndicesStored + 2] = TempBufferVerticesStored + 1;
	TempBufferRenderIndexList[TempBufferIndicesStored + 3] = TempBufferVerticesStored + 0;
	TempBufferRenderIndexList[TempBufferIndicesStored + 4] = TempBufferVerticesStored + 3;
	TempBufferRenderIndexList[TempBufferIndicesStored + 5] = TempBufferVerticesStored + 2;
	TempBufferRenderIndexList[TempBufferIndicesStored + 6] = TempBufferVerticesStored + 1;
	TempBufferRenderIndexList[TempBufferIndicesStored + 7] = TempBufferVerticesStored + 2;
	TempBufferRenderIndexList[TempBufferIndicesStored + 8] = TempBufferVerticesStored + 4;
	TempBufferRenderIndexList[TempBufferIndicesStored + 9] = TempBufferVerticesStored + 2;
	TempBufferRenderIndexList[TempBufferIndicesStored + 10] = TempBufferVerticesStored + 3;
	TempBufferRenderIndexList[TempBufferIndicesStored + 11] = TempBufferVerticesStored + 4;

	right *= 9.0f;
	up *= 11.0f;
	TempVertexBuffer[TempBufferVerticesStored + 0].SetRGBA(0, 0, 0, 0);
	TempVertexBuffer[TempBufferVerticesStored + 0].SetPos(pos.x + up.x, pos.y + up.y, pos.z + up.z);
	TempVertexBuffer[TempBufferVerticesStored + 1].SetRGBA(0, 0, 0, 0);
	TempVertexBuffer[TempBufferVerticesStored + 1].SetPos(pos.x - right.x, pos.y - right.y, pos.z - right.z);
	TempVertexBuffer[TempBufferVerticesStored + 2].SetRGBA(GS_COLOUR(170 * brightness / 256),
		GS_COLOUR(170 * brightness / 256), GS_COLOUR(256 * brightness / 256), GS_COLOUR(255));
	TempVertexBuffer[TempBufferVerticesStored + 2].SetPos(pos.x, pos.y, pos.z);
	TempVertexBuffer[TempBufferVerticesStored + 3].SetRGBA(0, 0, 0, 0);
	TempVertexBuffer[TempBufferVerticesStored + 3].SetPos(pos.x + right.x, pos.y + right.y, pos.z + right.z);
	TempVertexBuffer[TempBufferVerticesStored + 4].SetRGBA(0, 0, 0, 0);
	TempVertexBuffer[TempBufferVerticesStored + 4].SetPos(pos.x - up.x, pos.y - up.y, pos.z - up.z);

	float u = 10.0f;
	float v = 18.0f;
	if (scale) {
		u *= 1.23f;
		v *= 1.23f;
	}
	float distanceScale;
	if (distance < 8.0f)
		distanceScale = 1.0f;
	else if (distance > 16.0f)
		distanceScale = 0.5f;
	else
		distanceScale = 1.0f - (distance - 8.0f) * (0.5f / 8.0f);
	u *= distanceScale;
	v *= distanceScale;
	if (!CTimer::m_UserPause && !CTimer::m_CodePause) {
		RandomTex = 0.0f;
		RandomTexX = 0.0f;
		RandomTexY = 0.0f;
	}
	TempVertexBuffer[TempBufferVerticesStored + 0].SetU(0.5f * u - RandomTex + RandomTexX);
	TempVertexBuffer[TempBufferVerticesStored + 0].SetV(-v * 0.5f + RandomTexY);
	TempVertexBuffer[TempBufferVerticesStored + 1].SetU(RandomTexX);
	TempVertexBuffer[TempBufferVerticesStored + 1].SetV(RandomTexY);
	TempVertexBuffer[TempBufferVerticesStored + 2].SetU(0.5f * u + RandomTexX);
	TempVertexBuffer[TempBufferVerticesStored + 2].SetV(RandomTexY);
	TempVertexBuffer[TempBufferVerticesStored + 3].SetU(u + RandomTexX);
	TempVertexBuffer[TempBufferVerticesStored + 3].SetV(RandomTexY);
	TempVertexBuffer[TempBufferVerticesStored + 4].SetU(0.5f * u + RandomTex + RandomTexX);
	TempVertexBuffer[TempBufferVerticesStored + 4].SetV(0.5f * v + RandomTexY);
	TempBufferIndicesStored += 12;
	TempBufferVerticesStored += 5;
}

void
CWeather::RenderRainStreaks()
{
	if (CCullZones::CamNoRain() || CCullZones::PlayerNoRain())
		return;
	if (pTimeCycle->m_ExtraColourInter > 0.0f)
		return;
	int32 baseIntensity = (int32)(Rain * 255.0f);
	if (CTimer::m_CodePause)
		return;
	float intensityScale = (float)baseIntensity * (1.0f / 64.0f);
	baseIntensity = (int32)(intensityScale * (64.0f - pTimeCycle->m_FogReduction));
	if (baseIntensity == 0)
		return;
	if (TheCamera.m_CameraAverageSpeed > 1.75f)
		return;
	TempBufferIndicesStored = 0;
	TempBufferVerticesStored = 0;
	for (int32 i = 0; i < NUM_RAIN_STREAKS; i++) {
		if (Streaks[i].timer) {
			float secondsElapsed = (CTimer::m_snTimeInMilliseconds - Streaks[i].timer) * (1.0f / 1024.0f);
			if (secondsElapsed > 4.0f)
				Streaks[i].timer = 0;
			else {
				int32 intensity;
				if (secondsElapsed < 0.3f) {
					intensity = baseIntensity * 0.25f * secondsElapsed / 0.3f;
				} else if (secondsElapsed > 4.0f - 0.3f) {
					intensity = baseIntensity * 0.25f * (4.0f - secondsElapsed) / 0.3f;
				} else
					intensity = (int32)(baseIntensity * 0.25f);
				CVector pos, dir;
				dir = CVector(Streaks[i].direction.x, Streaks[i].direction.y, Streaks[i].direction.z);
				dir.Normalise();
				pos.x = Streaks[i].position.x + Streaks[i].direction.x * secondsElapsed;
				pos.y = Streaks[i].position.y + Streaks[i].direction.y * secondsElapsed;
				pos.z = Streaks[i].position.z + Streaks[i].direction.z * secondsElapsed;
				float distSqr = SQR(pos.x - TheCamera.GetPosition().x) + SQR(pos.y - TheCamera.GetPosition().y) +
					SQR(pos.z - TheCamera.GetPosition().z);
				REPLAY(ReplayPart((uintptr)&Streaks[i] ^ (uintptr)Streaks[i].timer << 16, TempBufferIndicesStored);)
				RenderOneRainStreak(pos, dir, intensity, false, SqrtF(distSqr));
				if (secondsElapsed > 1.0f && secondsElapsed < 3.0f) {
					if (secondsElapsed < 1.5f)
						intensity *= (secondsElapsed - 1.0f) * 2.0f;
					else if (secondsElapsed > 2.5f)
						intensity *= (3.0f - secondsElapsed) * 2.0f;
					CVector splash = pos;
					splash.z += 5.0f;
					splash.x += (CGeneral::GetRandomNumber() & 0x1F) * 0.02f;
					splash.y += (CGeneral::GetRandomNumber() & 0x1F) * 0.02f;
				}
			}
		} else if ((CGeneral::GetRandomNumber() & 0xF00) == 0) {
			// 1/16 probability
			Streaks[i].direction.x = 0.0f;
			Streaks[i].direction.y = 0.0f;
			Streaks[i].direction.z = -12.0f;
			Streaks[i].position.x = TheCamera.GetPosition().x + 6.0f * TheCamera.GetForward().x;
			Streaks[i].position.y = TheCamera.GetPosition().y + 6.0f * TheCamera.GetForward().y;
			Streaks[i].position.z = TheCamera.GetPosition().z + 6.0f * TheCamera.GetForward().z + 8.0f;
			if (!CCutsceneMgr::ms_running) {
				Streaks[i].position.x += FindPlayerSpeed().x * 54.0f;
				Streaks[i].position.y += FindPlayerSpeed().y * 54.0f;
			} else {
				Streaks[i].position.x += (TheCamera.GetPosition().x - TheCamera.m_RealPreviousCameraPosition.x) * 20.0f;
				Streaks[i].position.y += (TheCamera.GetPosition().y - TheCamera.m_RealPreviousCameraPosition.y) * 20.0f;
				Streaks[i].position.z += (TheCamera.GetPosition().z - TheCamera.m_RealPreviousCameraPosition.z) * 20.0f;
			}
			Streaks[i].position.x += ((CGeneral::GetRandomNumber() & 255) - 128) * 0.04f;
			Streaks[i].position.y += ((CGeneral::GetRandomNumber() & 255) - 128) * 0.04f;
			Streaks[i].timer = CTimer::m_snTimeInMilliseconds;
		}
	}
	if (TempBufferIndicesStored) {
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEFOGTYPE, (void *)1);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDONE);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDONE);
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATETEXTURERASTER, RslTextureGetRaster(gpRainDropTex));
		if (Draw3DBegin(TempVertexBuffer, TempBufferVerticesStored, 0, 1)) {
			Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, TempBufferRenderIndexList, TempBufferIndicesStored);
			Draw3DEnd();
		}
		REPLAY(ReplayPart(0, 0);)
		RslRenderStateSet(rslRENDERSTATEZWRITEENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATEZTESTENABLE, (void *)true);
		RslRenderStateSet(rslRENDERSTATESRCBLEND, (void *)rslBLENDSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEDESTBLEND, (void *)rslBLENDINVSRCALPHA);
		RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)false);
		RslRenderStateSet(rslRENDERSTATEVERTEXALPHAENABLE, (void *)false);
	}
	TempBufferIndicesStored = 0;
	TempBufferVerticesStored = 0;
}

void
CWeather::StoreWeatherState()
{
	Stored_OldWeatherType = OldWeatherType;
	Stored_NewWeatherType = NewWeatherType;
	Stored_InterpolationValue = InterpolationValue;
	Stored_Rain = Rain;
	Stored_Snow = Snow;
	Stored_StateStored = true;
}

void
CWeather::RestoreWeatherState()
{
	OldWeatherType = Stored_OldWeatherType;
	NewWeatherType = Stored_NewWeatherType;
	InterpolationValue = Stored_InterpolationValue;
	Rain = Stored_Rain;
	Snow = Stored_Snow;
}

void
CWeather::AddHeatHaze()
{
}

void
CWeather::AddBeastie()
{
	if (FindPlayerVehicle() || CTimer::m_FrameCounter % 10 || (CGeneral::GetRandomNumber() & 5) == 0)
		return;
	CVector pos = TheCamera.GetPosition();
	float dist = CGeneral::GetRandomNumberInRange(90.0f, 150.0f);
	int32 angle = CGeneral::GetRandomNumber() % 1024;
	float c = CParticle::m_CosTable[angle];
	float s = CParticle::m_SinTable[angle];
	pos.x += dist * (c - s);
	pos.y += dist * (s + c);
	pos.z += CGeneral::GetRandomNumberInRange(7.5f, 30.0f);
	CParticle::AddParticle(PARTICLE_BEASTIE, pos, CVector(0.0f, 0.0f, 0.0f));
}

CVector CWeather::ExtraColourLightDir; // 0x633CC0
