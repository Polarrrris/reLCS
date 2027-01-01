// World.cpp : how far things are seen and how many people and cars are about, as the PC version of Vice City lets the
// player choose. The original has all of it as variables, which never change on the PS2
#include "graphicsrows.h"
#include "renderer.h"
#include "population.h"
#include "carctrl.h"
#include "inifile.h"

// The original reaches its numbers seldom: it tries only so often a tick to find a place for a person or a car. These
// many times more
int32 gMorePeople, gMoreCars;

void
ApplyWorldSettings()
{
	// as they were at the start of the program
	static const float farther = CRenderer::ms_lodDistScale, people = CIniFile::PedNumberMultiplier,
					   cars = CIniFile::CarNumberMultiplier;
	static const int32 maxPeople = CPopulation::MaxNumberOfPedsInUse,
					   maxInside = CPopulation::MaxNumberOfPedsInUseInterior, maxCars = CCarCtrl::MaxNumberOfCarsInUse;
	const int32 numPeople = GetSetting(SETTING_PEDESTRIANS), numCars = GetSetting(SETTING_TRAFFIC);
	// 100 % is exactly the original: the brackets are needed for that
	CRenderer::ms_lodDistScale = farther * (GetSetting(SETTING_DRAWDISTANCE) / 100.0f);
	CIniFile::PedNumberMultiplier = people * (numPeople / 100.0f);
	CIniFile::CarNumberMultiplier = cars * (numCars / 100.0f);
	gMorePeople = Max(numPeople - 100, 0) / 50;
	gMoreCars = Max(numCars - 100, 0) / 50;
	// the pools have room for 70 of both, and a mission wants to have some
	CPopulation::MaxNumberOfPedsInUse = maxPeople * numPeople / 100;
	CPopulation::MaxNumberOfPedsInUseInterior = Max(maxInside, Min(maxInside * numPeople / 100, 60));
	CCarCtrl::MaxNumberOfCarsInUse = Min(maxCars * numCars / 100, 55);
}
