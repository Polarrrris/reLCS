// cAudioManager: sounds of the vehicles (part of AudioLogic.cpp in the original)
#include "audiomanager.h"
#include "audioscriptobject.h"
#include "modelindices.h"
#include "musicmanager.h"
#include "sampman.h"
#include "camera.h"
#include "pad.h"
#include "ped.h"
#include "playerinfo.h"
#include "surface.h"
#include "timer.h"
#include "vehicle.h"
#include "plane.h"
#include "train.h"
#include "weather.h"
#include "world.h"
#include "ZoneCull.h"
class CGame {
public:
	static int32 currArea;
}; // see MusicManager.cpp
extern "C" float sinf(float x);
#define Clamp2(v, center, radius) ((v) > (center) ? Min(v, (center) + (radius)) : Max(v, (center) - (radius)))
template<class T> static inline T
MaxV(T a, T b)
{
	return a > b ? a : b;
}
//! MAYBE: this helper and the next three are ours, whether the original had them is not known
static inline bool
DoorFree(const CDoor &door)
{
	return door.m_nDoorState == DOORST_OPEN || door.m_nDoorState == DOORST_CLOSED;
}
static inline float
DoorVel2(CAutomobile *car, uint8 i)
{
	return car->Doors[i].m_fAngVel;
}
static inline uint32
MinC(const uint32 limit, uint32 b)
{
	uint32 l = limit;
	return l < b ? l : b;
}
static inline float
UpTilt(const CVector &a, const CVector &b)
{
	float d = a.x * b.x + a.y * b.y;
	if (d < b.z)
		d = -d;
	return d;
}

static inline uint32
MODEL(CVehicle *veh)
{
	return veh->m_modelIndex;
} // CVehicle needs a GetModelIndex that returns uint32 (work/trees/vehicles has it)
class CFerry : public CVehicle {
public:
	CFerry(int32 id, uint8 CreatedBy);
	bool IsDocked();
};

struct tVehicleSampleData { // size 0x1C
	uint32 m_nAccelerationSampleIndex; // 0x00
	uint8 m_nBank;   // 0x04
	uint32 m_nHornSample;  // 0x08
	int32 m_nHornFrequency;  // 0x0C
	uint32 m_nSirenOrAlarmSample; // 0x10
	int32 m_nSirenOrAlarmFrequency; // 0x14
	uint8 m_bDoorType;  // 0x18
};
extern const tVehicleSampleData aVehicleSettings[87] = {
	// 0x3B2BE0, index is the model - 130
	{ 86, 5, 49, 11025, 47, 9890, 1 },
	{ 83, 13, 47, 26513, 47, 9935, 0 },
	{ 82, 14, 43, 11487, 47, 9900, 0 },
	{ 86, 5, 49, 11025, 47, 9890, 1 },
	{ 89, 8, 50, 29711, 47, 9960, 2 },
	{ 82, 14, 43, 12893, 47, 9500, 0 },
	{ 81, 7, 44, 10706, 47, 9600, 1 },
	{ 83, 13, 47, 26513, 47, 9800, 2 },
	{ 89, 8, 50, 29711, 251, 10588, 2 },
	{ 89, 8, 50, 31478, 47, 9800, 2 },
	{ 82, 14, 44, 9538, 47, 9900, 1 },
	{ 82, 14, 43, 10842, 47, 10000, 0 },
	{ 86, 5, 49, 11025, 47, 9800, 1 },
	{ 82, 14, 43, 11487, 47, 9800, 0 },
	{ 87, 6, 46, 18000, 47, 9700, 0 },
	{ 87, 6, 45, 18286, 47, 9600, 0 },
	{ 86, 5, 49, 11025, 47, 9500, 1 },
	{ 87, 6, 47, 22295, 5, 12688, 0 },
	{ 81, 7, 49, 9271, 251, 11471, 1 },
	{ 82, 14, 43, 12170, 47, 9400, 0 },
	{ 82, 14, 44, 11000, 47, 9300, 0 },
	{ 83, 13, 44, 10796, 47, 9200, 1 },
	{ 82, 14, 43, 11487, 47, 9800, 0 },
	{ 83, 13, 48, 10924, 47, 9000, 0 },
	{ 87, 6, 48, 11025, 203, 11025, 0 },
	{ 80, 9, 47, 26513, 47, 9100, 0 },
	{ 82, 14, 43, 11487, 47, 9800, 0 },
	{ 81, 7, 44, 10706, 251, 10511, 1 },
	{ 87, 6, 45, 17260, 251, 11029, 0 },
	{ 87, 6, 48, 8670, 47, 9300, 0 },
	{ 77, 10, 49, 10400, 47, 9400, 1 },
	{ 89, 8, 46, 11652, 47, 9500, 3 },
	{ 89, 8, 50, 29711, 47, 9600, 2 },
	{ 89, 8, 50, 28043, 47, 9700, 2 },
	{ 84, 0, 47, 21043, 47, 9400, 1 },
	{ 89, 8, 45, 16291, 47, 10100, 3 },
	{ 82, 14, 43, 10842, 47, 9900, 0 },
	{ 82, 14, 43, 10233, 47, 9800, 1 },
	{ 87, 6, 48, 8670, 47, 9700, 0 },
	{ 5563, 17, 48, 20000, 47, 9600, 1 },
	{ 89, 8, 50, 31478, 47, 9800, 2 },
	{ 89, 8, 50, 31478, 47, 9800, 2 },
	{ 84, 4, 44, 9003, 47, 9300, 1 },
	{ 77, 10, 47, 26513, 47, 9800, 0 },
	{ 86, 5, 49, 11025, 47, 9800, 0 },
	{ 80, 9, 43, 11487, 47, 9800, 0 },
	{ 83, 13, 48, 10924, 47, 9800, 0 },
	{ 87, 6, 48, 8670, 47, 9800, 0 },
	{ 87, 6, 48, 8670, 47, 9800, 0 },
	{ 89, 8, 50, 28043, 47, 9800, 0 },
	{ 87, 6, 45, 18286, 47, 9900, 0 },
	{ 84, 4, 43, 10842, 47, 9700, 0 },
	{ 87, 6, 45, 18286, 47, 9700, 0 },
	{ 87, 6, 48, 8670, 47, 9700, 0 },
	{ 87, 6, 46, 18000, 47, 9700, 0 },
	{ 77, 10, 49, 10400, 47, 9800, 0 },
	{ 77, 10, 49, 10400, 47, 9700, 1 },
	{ 86, 5, 49, 11025, 47, 9800, 1 },
	{ 89, 8, 50, 31478, 47, 9800, 2 },
	{ 80, 9, 47, 25400, 47, 9800, 0 },
	{ 77, 10, 49, 10400, 47, 9800, 0 },
	{ 77, 10, 49, 10400, 47, 9800, 0 },
	{ 84, 0, 47, 26513, 251, 11912, 1 },
	{ 84, 0, 47, 26513, 251, 11912, 1 },
	{ 84, 0, 47, 21043, 47, 9500, 1 },
	{ 84, 0, 47, 21043, 47, 9600, 1 },
	{ 84, 0, 47, 26513, 251, 11912, 1 },
	{ 84, 0, 47, 21043, 47, 9300, 1 },
	{ 84, 0, 47, 26513, 47, 9900, 1 },
	{ 84, 0, 47, 26513, 47, 9900, 1 },
	{ 84, 0, 47, 21043, 47, 9300, 1 },
	{ 84, 0, 47, 21043, 47, 9400, 1 },
	{ 94, 20, 47, 26313, 47, 10000, 1 },
	{ 224, 21, 47, 30000, 47, 9100, 1 },
	{ 224, 21, 47, 30000, 47, 9100, 1 },
	{ 88, 23, 47, 27000, 47, 9600, 1 },
	{ 224, 21, 47, 31000, 47, 9500, 1 },
	{ 94, 20, 48, 11000, 47, 9400, 1 },
	{ 94, 20, 47, 26313, 47, 10000, 1 },
	{ 79, 22, 47, 30000, 47, 9000, 1 },
	{ 79, 22, 47, 30000, 47, 9000, 1 },
	{ 5565, 18, 47, 26513, 47, 9600, 1 },
	{ 5565, 18, 47, 30000, 47, 15000, 1 },
	{ 5590, 30, 47, 26513, 47, 9200, 1 },
	{ 84, 0, 47, 26513, 47, 9100, 2 },
	{ 84, 0, 47, 26513, 47, 9800, 1 },
	{ 84, 0, 47, 26513, 47, 9000, 2 },

};
extern uint32 gBankStartSample[] PC_NAME("aLoopedSamples"); // 0x3EFEE8, first sample of each bank, name ours

static const struct {
	int32 m_nIdle, m_nRev;
} aEngineSamples[] = {
	// 0x3B3568, index is the sample bank - CAR_SFX_BANKS_OFFSET
	{ SFX_CAR_IDLE_PONTIAC, SFX_CAR_REV_PONTIAC },
	{ SFX_CAR_IDLE_PORSCHE, SFX_CAR_REV_PORSCHE },
	{ SFX_CAR_IDLE_SPIDER, SFX_CAR_REV_SPIDER },
	{ SFX_CAR_IDLE_MERC, SFX_CAR_REV_MERC },
	{ SFX_CAR_IDLE_TRUCK, SFX_CAR_REV_TRUCK },
	{ SFX_CAR_IDLE_HOTROD, SFX_CAR_REV_HOTROD },
	{ SFX_CAR_IDLE_COBRA, SFX_CAR_REV_COBRA },
	{ SFX_CAR_IDLE_PONTIAC_SLOW, SFX_CAR_REV_PONTIAC_SLOW },
	{ SFX_CAR_IDLE_CADILLAC, SFX_CAR_REV_CADILLAC },
	{ SFX_CAR_IDLE_PATHFINDER, SFX_CAR_REV_PATHFINDER },
	{ SFX_CAR_IDLE_PACARD, SFX_CAR_REV_PACARD },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_GOLF_CART, SFX_CAR_REV_GOLF_CART },
	{ SFX_CAR_IDLE_VTWIN, SFX_CAR_REV_VTWIN },
	{ SFX_MOPED_IDLE, SFX_MOPED_REV },
	{ SFX_CAR_IDLE_HONDA250, SFX_CAR_REV_HONDA250 },
	{ SFX_CAR_IDLE_SPORTS_BIKE, SFX_CAR_REV_SPORTS_BIKE },
	{ SFX_CAR_IDLE_UNUSED_1, SFX_CAR_REV_UNUSED_1 },
	{ SFX_CAR_IDLE_UNUSED_2, SFX_CAR_REV_UNUSED_2 },
	{ SFX_CAR_IDLE_UNUSED_3, SFX_CAR_REV_UNUSED_3 },
	{ SFX_CAR_IDLE_UNUSED_4, SFX_CAR_REV_UNUSED_4 },
};
extern const bool8 HornPattern[8][44] = {
	// 0x3B3628
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0,
		0, 0, 0, 0, 0, 0 },
	{ 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
		1, 1, 1, 1, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1,
		1, 1, 1, 1, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1, 1,
		1, 1, 1, 1, 0, 0 },
	{ 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		1, 1, 1, 1, 0, 0 },
};
static uint32 freqFrontPrev = 14287; // 3D48E8
static uint32 freqPropellerPrev = 7143;
static uint32 freqSkimmerPrev = 14287;
static uint32 prevFreqHeli = 22050; // 3D48F4
static bool8 bPlayerJustEnteredCar = FALSE; // 3D48F8
static int16 LastAccel = 0; // 3D48FA
static uint8 CurrentPretendGear = 1;
static bool8 bLostTractionLastFrame = FALSE;
static bool8 bHandbrakeOnLastFrame = FALSE;
static uint32 nCruising = 0; // 3D4900
static bool8 bAccelSampleStopped = TRUE;
static float fWheelSpinLimit = 1.0f; // 3D4908
static uint32 nWheelSpinFreq = 2500;
static uint32 nBikeLeanFreq = 5000; // 3D4910
static uint8 gJumboVolOffsetPercentage = 0; // 3D4925

void
cAudioManager::ProcessVehicle(CPhysical *phys)
{
	cVehicleParams params;
	CVehicle *veh = (CVehicle *)phys;
	if (FindVehicleOfPlayer() != veh) {
		switch (CGame::currArea) {
		case 0:
		case 4:
		case 13:
		case 14:
		case 15:
		case 16: break;
		default: return;
		}
	}
	m_sQueueSample.m_vecPos = veh->GetPosition();
	params.m_bDistanceCalculated = FALSE;
	params.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
	params.m_pVehicle = veh;
	if (veh->pHandling)
		params.m_pTransmission = &veh->pHandling->Transmission;
	else
		params.m_pTransmission = nil;
	params.m_nIndex = veh->m_modelIndex - 130;
	if (params.m_pVehicle->GetStatus() == STATUS_SIMPLE)
		params.m_fVelocityChange = params.m_pVehicle->AutoPilot.m_fMaxTrafficSpeed * 0.02f;
	else
		params.m_fVelocityChange = DotProduct(params.m_pVehicle->m_vecMoveSpeed, params.m_pVehicle->GetForward());
	params.m_VehicleType = params.m_pVehicle->m_vehType;
	params.unk_1C = params.m_pVehicle->m_fWheelspinShake;
	if (CGame::currArea == 4 && FindVehicleOfPlayer() != params.m_pVehicle) {
		ProcessVehicleOneShots(params);
		ProcessVehicleSirenOrAlarm(params);
		ProcessEngineDamage(params);
		return;
	}
	switch (params.m_VehicleType) {
	case VEHICLE_TYPE_FERRY:
		ProcessFerryNoise(params);
		ProcessVehicleOneShots(params);
		break;
	case VEHICLE_TYPE_HELI:
		ProcessCarHeli(params);
		ProcessVehicleOneShots(params);
		break;
	case VEHICLE_TYPE_TRAIN:
		ProcessTrainNoise(params);
		ProcessVehicleOneShots(params);
		break;
	case VEHICLE_TYPE_PLANE:
		ProcessPlane(params);
		ProcessVehicleOneShots(params);
		ProcessVehicleFlatTyre(params);
		break;
	case VEHICLE_TYPE_BOAT:
		if (MODEL(params.m_pVehicle) == MI_SKIMMER)
			ProcessCarHeli(params);
		else
			ProcessBoatEngine(params);
		ProcessBoatMovingOverWater(params);
		ProcessVehicleOneShots(params);
		break;
	case VEHICLE_TYPE_BIKE:
		UpdateGasPedalAudio(params.m_pVehicle, params.m_VehicleType);
		if (ProcessVehicleRoadNoise(params)) {
			if (CWeather::WetRoads > 0.0f)
				ProcessWetRoadNoise(params);
			if (params.m_pVehicle->GetStatus() != STATUS_ABANDONED)
				ProcessVehicleSkidding(params);
			ProcessVehicleHorn(params);
			ProcessVehicleSirenOrAlarm(params);
			ProcessCarBombTick(params);
			ProcessEngineDamage(params);
			ProcessVehicleEngine(params);
			ProcessVehicleFlatTyre(params);
		}
		ProcessVehicleOneShots(params);
		((CBike *)veh)->m_fVelocityChangeForAudio = params.m_fVelocityChange;
		break;
	case VEHICLE_TYPE_CAR:
		UpdateGasPedalAudio(params.m_pVehicle, params.m_VehicleType);
		switch (MODEL(veh)) {
		case MI_RCBANDIT:
		case MI_RCBARON:
			ProcessModelVehicle(params);
			ProcessEngineDamage(params);
			break;
		case MI_RCGOBLIN:
		case MI_RCRAIDER:
			ProcessModelHeliVehicle(params);
			ProcessEngineDamage(params);
			break;
		default:
			switch (params.m_pVehicle->GetVehicleAppearance()) {
			case VEHICLE_APPEARANCE_HELI:
				ProcessCarHeli(params);
				ProcessVehicleFlatTyre(params);
				ProcessEngineDamage(params);
				break;
			case VEHICLE_APPEARANCE_BOAT:
			case VEHICLE_APPEARANCE_PLANE: break;
			default:
				if (ProcessVehicleRoadNoise(params)) {
					ProcessReverseGear(params);
					if (CWeather::WetRoads > 0.0f)
						ProcessWetRoadNoise(params);
					ProcessVehicleSkidding(params);
					ProcessVehicleFlatTyre(params);
					ProcessVehicleHorn(params);
					ProcessVehicleSirenOrAlarm(params);
					if (UsesReverseWarning(params.m_nIndex))
						ProcessVehicleReverseWarning(params);
					if (HasAirBrakes(params.m_nIndex))
						ProcessAirBrakes(params);
					ProcessCarBombTick(params);
					ProcessVehicleEngine(params);
					ProcessEngineDamage(params);
					ProcessVehicleDoors(params);
				}
				break;
			}
			break;
		}
		ProcessVehicleOneShots(params);
		((CAutomobile *)veh)->m_fVelocityChangeForAudio = params.m_fVelocityChange;
		break;
	default: break;
	}
	ProcessRainOnVehicle(params);
}

bool
cAudioManager::ProcessCarHeli(cVehicleParams &params)
{
	int16 accelerateState, brakeState;
	uint32 freq;
	uint8 vol;
	CMatrix camMatrix;
	CVector backPropellerPos, vecPosOld;
	CBoat *plane = nil; // the Skimmer
	CAutomobile *automobile = nil;
	float propellerSpeed, tilt, cameraAngle, volumeModifier;
	bool hunter = false;
	if (params.m_fDistance < 250.0f * 250.0f) {
		if (FindPlayerVehicle() == params.m_pVehicle) {
			accelerateState = Pads[0].GetAccelerate();
			brakeState = Pads[0].GetBrake();
		} else {
			accelerateState = params.m_pVehicle->m_fGasPedal * 255.0f;
			brakeState = params.m_pVehicle->m_fBrakePedal * 255.0f;
		}
		camMatrix = TheCamera;
		float dot = DotProduct(params.m_pVehicle->GetForward(), camMatrix.GetForward());
		tilt = UpTilt(params.m_pVehicle->GetUp(), CVector(0.0f, 1.0f, 0.0f));
		cameraAngle = (dot + 1.0f) * 0.5f;
		if (MODEL(params.m_pVehicle) == MI_SKIMMER) {
			plane = (CBoat *)params.m_pVehicle;
			propellerSpeed = plane->m_fMovingSpeed * 50.0f / 11.0f;
		} else if (params.m_VehicleType == VEHICLE_TYPE_HELI)
			propellerSpeed = 1.0f;
		else {
			automobile = (CAutomobile *)params.m_pVehicle;
			propellerSpeed = automobile->m_aWheelSpeed[1] * 50.0f / 11.0f;
		}
		if (propellerSpeed == 0.0f)
			return true;
		if (propellerSpeed > 1.0f)
			propellerSpeed = 1.0f;
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		if (m_sQueueSample.m_fDistance < 40.0f) {
			if (m_sQueueSample.m_fDistance < 25.0f)
				vol = 0;
			else {
				float d = propellerSpeed * 75.0f / 15.0f;
				vol = (m_sQueueSample.m_fDistance - 25.0f) * d;
			}
		} else
			vol = propellerSpeed * 75.0f;
		if (vol > 0) {
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 250.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 88;
				if (plane) {
					m_sQueueSample.m_nSampleIndex = SFX_SEAPLANE_PRO1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_PLANE_SEAPLANE;
					if (accelerateState > 0 || brakeState > 0) {
						m_sQueueSample.m_nFrequency = 4600;
						float mult = Max(accelerateState, brakeState) / 255 * 563.0f;
						m_sQueueSample.m_nFrequency += MinV<uint32>(563, (uint32)(tilt * mult));
					} else {
						uint32 lim = 949;
						m_sQueueSample.m_nFrequency = 3651;
						m_sQueueSample.m_nFrequency += MinR<uint32>(949, (uint32)(tilt * 949.0f));
					}
				} else {
					m_sQueueSample.m_nSampleIndex = SFX_HELI_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_HELI_1);
				}
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 6.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				m_sQueueSample.m_MaxDistance = 250.0f;
				m_sQueueSample.m_nFramesToPlay = 5;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		if (automobile)
			automobile->GetComponentWorldPosition(18, backPropellerPos);
		else if (params.m_VehicleType == VEHICLE_TYPE_HELI)
			*params.m_pVehicle *CVector(0.0f, -10.0f, 0.0f);
		else
			backPropellerPos = m_sQueueSample.m_vecPos;
		if (params.m_fDistance < 140.0f * 140.0f) {
			if (propellerSpeed < 0.4f)
				volumeModifier = 0.0f;
			else
				volumeModifier = (propellerSpeed - 0.4f) / 0.6f;
			if (!plane) {
				freq = MinV<uint32>(1300, (uint32)(tilt * 7000.0f));
				if (FindPlayerVehicle() == params.m_pVehicle && (accelerateState > 0 || brakeState > 0) && freq < 1300)
					freq = 1300;
				if (MODEL(params.m_pVehicle) == MI_HUNTER) {
					hunter = true;
					if (SampleManager.IsSampleBankLoaded(SFX_BANK_HELI_APACHE) != true) {
						CPlayerPed *ped = FindPlayerPed();
						if (ped && ped->m_nPedState != PED_ENTER_CAR && ped->m_nPedState != PED_CARJACK &&
							!ped->bInVehicle)
							SampleManager.LoadSampleBank(SFX_BANK_HELI_APACHE);
						return true;
					}
				}
			}
			vol = (1.0f - cameraAngle) * volumeModifier * 127.0f;
			if (plane) {
				if (accelerateState > 0 || brakeState > 0) {
					m_sQueueSample.m_nFrequency = 18000;
					float mult = Max(accelerateState, brakeState) / 255 * 2204.0f;
					m_sQueueSample.m_nFrequency += MinC(2204, (uint32)(tilt * mult));
				} else {
					m_sQueueSample.m_nFrequency = 14287;
					uint32 lim = 3713;
					m_sQueueSample.m_nFrequency += MinV<uint32>(lim, (uint32)(tilt * 3713.0f));
				}
				if (propellerSpeed < 1.0f)
					m_sQueueSample.m_nFrequency = (uint32)((m_sQueueSample.m_nFrequency >> 1) +
						(m_sQueueSample.m_nFrequency >> 1) * propellerSpeed);
				if (m_sQueueSample.m_nFrequency >= freqFrontPrev)
					m_sQueueSample.m_nFrequency = Min(m_sQueueSample.m_nFrequency, freqFrontPrev + 197);
				else
					m_sQueueSample.m_nFrequency = Max(m_sQueueSample.m_nFrequency, freqFrontPrev - 197);
				freqFrontPrev = m_sQueueSample.m_nFrequency;
			}
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 140.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 3;
				if (hunter) {
					m_sQueueSample.m_nSampleIndex = SFX_HELI_APACHE_1;
					m_sQueueSample.m_nBankIndex = SFX_BANK_HELI_APACHE;
					{
						uint32 f = (uint32)(volumeModifier * 16000.0f);
						f += 16000;
						f += freq;
						m_sQueueSample.m_nFrequency = f;
					}
				} else if (plane) {
					m_sQueueSample.m_nSampleIndex = SFX_SEAPLANE_PRO2;
					m_sQueueSample.m_nBankIndex = SFX_BANK_PLANE_SEAPLANE;
				} else {
					m_sQueueSample.m_nSampleIndex = SFX_CAR_HELI_MAI;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					{
						uint32 f = (uint32)(volumeModifier * 16000.0f) + 16000;
						m_sQueueSample.m_nFrequency = f + freq;
					}
				}
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_fSpeedMultiplier = 6.0f;
				m_sQueueSample.m_MaxDistance = 140.0f;
				m_sQueueSample.m_nFramesToPlay = 5;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
			if (!plane && params.m_VehicleType != VEHICLE_TYPE_HELI && m_sQueueSample.m_fDistance < 30.0f &&
				automobile->bEngineOn && propellerSpeed < 1.0f) {
				vol = (1.0f - propellerSpeed * 0.5f) * 70.0f;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					if (hunter) {
						m_sQueueSample.m_nSampleIndex = SFX_HELI_APACHE_3;
						m_sQueueSample.m_nBankIndex = SFX_BANK_HELI_APACHE;
						m_sQueueSample.m_nFrequency = (uint32)(propellerSpeed * 3000.0f) + 30000;
					} else {
						m_sQueueSample.m_nSampleIndex = SFX_CAR_HELI_STA;
						m_sQueueSample.m_nBankIndex = SFX_BANK_0;
						m_sQueueSample.m_nFrequency = (uint32)(propellerSpeed * 3000.0f) + 6000;
					}
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_nCounter = 12;
					m_sQueueSample.m_nPriority = 1;
					m_sQueueSample.m_fSpeedMultiplier = 6.0f;
					m_sQueueSample.m_MaxDistance = 30.0f;
					m_sQueueSample.m_nFramesToPlay = 30;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
			vol = (cameraAngle * 0.5f + 0.5f) * volumeModifier * 127.0f;
			if (plane) {
				if (accelerateState > 0 || brakeState > 0) {
					m_sQueueSample.m_nFrequency = 9000;
					float mult = Max(accelerateState, brakeState) / 255 * 1102.0f;
					m_sQueueSample.m_nFrequency += MinV<uint32>(1102, (uint32)(tilt * mult));
				} else {
					m_sQueueSample.m_nFrequency = 7143;
					uint32 lim = 1857;
					m_sQueueSample.m_nFrequency += MinR<uint32>(1857, (uint32)(tilt * 1857.0f));
				}
				if (propellerSpeed < 1.0f)
					m_sQueueSample.m_nFrequency = (uint32)((m_sQueueSample.m_nFrequency >> 1) +
						(m_sQueueSample.m_nFrequency >> 1) * propellerSpeed);
				if (m_sQueueSample.m_nFrequency >= freqPropellerPrev)
					m_sQueueSample.m_nFrequency = Min(m_sQueueSample.m_nFrequency, freqPropellerPrev + 98);
				else
					m_sQueueSample.m_nFrequency = Max(m_sQueueSample.m_nFrequency, freqPropellerPrev - 98);
				freqPropellerPrev = m_sQueueSample.m_nFrequency;
			}
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 140.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 1;
				if (hunter) {
					m_sQueueSample.m_nSampleIndex = SFX_HELI_APACHE_2;
					m_sQueueSample.m_nBankIndex = SFX_BANK_HELI_APACHE;
					m_sQueueSample.m_nFrequency = (uint32)(volumeModifier * 16000.0f) + 16000;
					m_sQueueSample.m_nFrequency += freq;
				} else if (plane) {
					m_sQueueSample.m_nSampleIndex = SFX_SEAPLANE_PRO4;
					m_sQueueSample.m_nBankIndex = SFX_BANK_PLANE_SEAPLANE;
				} else {
					m_sQueueSample.m_nSampleIndex = SFX_CAR_HELI_MAI2;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					{
						uint32 f = (uint32)(volumeModifier * 16000.0f);
						f += 16000;
						f += freq;
						m_sQueueSample.m_nFrequency = f;
					}
				}
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 0;
				m_sQueueSample.m_fSpeedMultiplier = 6.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				m_sQueueSample.m_MaxDistance = 140.0f;
				m_sQueueSample.m_nFramesToPlay = 5;
				AudioManager.AddSampleToRequestedQueue();
			}
			if (plane) {
				if (TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_FIXED &&
					m_sQueueSample.m_fDistance < 20.0f && propellerSpeed > 0.0f) {
					vol = propellerSpeed * 100.0f;
					m_sQueueSample.m_nVolume = ComputeVolume(vol, 20.0f, m_sQueueSample.m_fDistance);
					if (accelerateState > 0 || brakeState > 0) {
						m_sQueueSample.m_nFrequency = 18000;
						float mult = Max(accelerateState, brakeState) / 255 * 2204.0f;
						m_sQueueSample.m_nFrequency += MinC(2204, (uint32)(tilt * mult));
					} else {
						uint32 lim = 3713;
						m_sQueueSample.m_nFrequency = 14287;
						m_sQueueSample.m_nFrequency += MinR<uint32>(3713, (uint32)(tilt * 3713.0f));
					}
					if (propellerSpeed < 1.0f)
						m_sQueueSample.m_nFrequency = (uint32)((m_sQueueSample.m_nFrequency >> 1) +
							(m_sQueueSample.m_nFrequency >> 1) * propellerSpeed);
					if (m_sQueueSample.m_nFrequency >= freqSkimmerPrev)
						m_sQueueSample.m_nFrequency = Min(m_sQueueSample.m_nFrequency, freqSkimmerPrev + 197);
					else
						m_sQueueSample.m_nFrequency = Max(m_sQueueSample.m_nFrequency, freqSkimmerPrev - 197);
					freqSkimmerPrev = m_sQueueSample.m_nFrequency;
					if (m_sQueueSample.m_nVolume > 0) {
						m_sQueueSample.m_nSampleIndex = SFX_SEAPLANE_PRO3;
						m_sQueueSample.m_nBankIndex = SFX_BANK_PLANE_SEAPLANE;
						m_sQueueSample.m_nCounter = 12;
						m_sQueueSample.m_bIs2D = FALSE;
						m_sQueueSample.m_nPriority = 3;
						m_sQueueSample.m_fSpeedMultiplier = 5.0f;
						m_sQueueSample.m_MaxDistance = 20.0f;
						m_sQueueSample.m_nLoopCount = 0;
						m_sQueueSample.m_bStatic = FALSE;
						m_sQueueSample.m_nFramesToPlay = 7;
						m_sQueueSample.m_bReflections = FALSE;
						AudioManager.AddSampleToRequestedQueue();
					}
				}
			} else {
				float distanceOld = params.m_fDistance;
				vecPosOld = m_sQueueSample.m_vecPos;
				bool8 distanceCalculatedOld = params.m_bDistanceCalculated;
				m_sQueueSample.m_vecPos = backPropellerPos;
				params.m_bDistanceCalculated = FALSE;
				params.m_fDistance = GetDistanceSquared(m_sQueueSample.m_vecPos);
				m_sQueueSample.m_vecPos = vecPosOld;
				params.m_bDistanceCalculated = distanceCalculatedOld;
				params.m_fDistance = distanceOld;
			}
		}
		return true;
	}
	return false;
}

void
cAudioManager::ProcessRainOnVehicle(cVehicleParams &params)
{
	if (params.m_fDistance < 22.0f * 22.0f && CWeather::Rain > 0.01f &&
		(!CCullZones::CamNoRain() || !CCullZones::PlayerNoRain())) {
		params.m_pVehicle->m_bRainAudioCounter++;
		if (params.m_pVehicle->m_bRainAudioCounter > 1) {
			params.m_pVehicle->m_bRainAudioCounter = 0;
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			uint8 vol = CWeather::Rain * 30.0f;
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 22.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = params.m_pVehicle->m_bRainSamplesCounter++;
				if (params.m_pVehicle->m_bRainSamplesCounter > 4)
					params.m_pVehicle->m_bRainSamplesCounter = 68;
				m_sQueueSample.m_nSampleIndex = (m_anRandomTable[1] & 3) + SFX_CAR_RAIN_1;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 9;
				m_sQueueSample.m_nFrequency = m_anRandomTable[1] % 4000 + 28000;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 22.0f;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
	}
}

bool
cAudioManager::ProcessReverseGear(cVehicleParams &params)
{
	float modificator;
	if (params.m_fDistance < 30.0f * 30.0f) {
		if (MODEL(params.m_pVehicle) == MI_CADDY)
			return true;
		if (params.m_pVehicle->bEngineOn &&
			(params.m_pVehicle->m_fGasPedal < 0.0f || params.m_pVehicle->m_nCurrentGear == 0)) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			CAutomobile *automobile = (CAutomobile *)params.m_pVehicle;
			if (automobile->m_nDriveWheelsOnGround > 0)
				modificator = params.m_fVelocityChange / params.m_pTransmission->fMaxReverseVelocity;
			else {
				if (automobile->m_nDriveWheelsOnGroundPrev > 0)
					automobile->m_fGasPedalAudio *= 0.4f;
				modificator = automobile->m_fGasPedalAudio;
			}
			if (modificator < 0.0f)
				modificator = -modificator;
			uint8 vol = modificator * 24.0f;
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (params.m_pVehicle->m_fGasPedal < 0.0f) {
					m_sQueueSample.m_nCounter = 61;
					m_sQueueSample.m_nSampleIndex = SFX_REVERSE_GEAR;
				} else {
					m_sQueueSample.m_nCounter = 62;
					m_sQueueSample.m_nSampleIndex = SFX_REVERSE_GEAR_2;
				}
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_nFrequency = (uint32)(modificator * 6000.0f) + 7000;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 3.0f;
				m_sQueueSample.m_MaxDistance = 30.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 5;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

void
cAudioManager::ProcessModelHeliVehicle(cVehicleParams &params)
{
	bool isPlayerVeh;
	uint16 accelerateState, brakeState;
	uint32 freq;
	if (params.m_fDistance < 35.0f * 35.0f) {
		if (SampleManager.IsSampleBankLoaded(SFX_BANK_RC_HELI) != LOADING_STATUS_LOADED)
			return;
		if (FindPlayerVehicle() == params.m_pVehicle)
			isPlayerVeh = true;
		else if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle != nil)
			isPlayerVeh = true;
		else
			isPlayerVeh = false;
		if (isPlayerVeh) {
			accelerateState = Pads[0].GetAccelerate();
			brakeState = Pads[0].GetBrake();
			int16 gunUpDown = Pads[0].GetCarGunUpDown();
			if (gunUpDown < 0)
				gunUpDown = -gunUpDown;
			accelerateState = MaxV<int32>(accelerateState, gunUpDown * 2);
		} else {
			accelerateState = params.m_pVehicle->m_fGasPedal * 255.0f;
			brakeState = params.m_pVehicle->m_fBrakePedal * 255.0f;
		}
		freq = 5 * Max(accelerateState, brakeState) + 22050;
		if (isPlayerVeh) {
			if (freq > prevFreqHeli)
				freq = Min(freq, prevFreqHeli + 30);
			else
				freq = Max(freq, prevFreqHeli - 30);
		}
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(70, 35.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 2;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_RC_HELI;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_nBankIndex = SFX_BANK_RC_HELI;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_nFrequency = freq;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 3.0f;
			m_sQueueSample.m_nFramesToPlay = 4;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		if (isPlayerVeh)
			prevFreqHeli = freq;
	}
}

void
cAudioManager::ProcessModelVehicle(cVehicleParams &params)
{
	//! GUESS: unused, inferred from the size of the frame
	CMatrix camMatrix;
	int16 accelerateState, brakeState;
	bool isPlayerVeh, vehSlowdown;
	int32 vol;
	uint32 freq;
	float speed;
	if (params.m_fDistance < 35.0f * 35.0f) {
		if (SampleManager.IsSampleBankLoaded(SFX_BANK_RC) != true)
			return;
		uint32 modelIndex = MODEL(params.m_pVehicle);
		if (FindPlayerVehicle() == params.m_pVehicle)
			isPlayerVeh = true;
		else if (CWorld::Players[CWorld::PlayerInFocus].m_pRemoteVehicle != nil)
			isPlayerVeh = true;
		else
			isPlayerVeh = false;
		if (modelIndex == MI_RCBANDIT) {
			if (((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGround != 0) {
				speed = Abs(params.m_fVelocityChange);
				uint8 v = speed * 381.0f;
				vol = MinV<int32>(127, v);
				freq = (uint32)(speed * 8000.0f) + 14000;
			} else {
				vol = 127;
				freq = 25000;
			}
			if (params.unk_1C > 0.3f && params.m_pVehicle->m_fBrakePedal == 1.0f &&
				params.m_pVehicle->m_fGasPedal == 1.0f) {
				uint8 v = ((CAutomobile *)params.m_pVehicle)->m_fGasPedalAudio * 381.0f;
				vol = MinV<int32>(127, v);
				freq = (uint32)(((CAutomobile *)params.m_pVehicle)->m_fGasPedalAudio * 8000.0f) + 14000;
			}
			if (isPlayerVeh) {
				if (vol > params.m_pVehicle->unk_2B4)
					vol = Min(vol, params.m_pVehicle->unk_2B4 + 7);
				else
					vol = Max(vol, params.m_pVehicle->unk_2B4 - 7);
				if (freq > (uint32)params.m_pVehicle->unk_2B0)
					freq = Min(freq, (uint32)params.m_pVehicle->unk_2B0 + 800);
				else
					freq = Max(freq, (uint32)params.m_pVehicle->unk_2B0 - 800);
			}
			if (vol > 0) {
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 35.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 2;
					m_sQueueSample.m_nSampleIndex = SFX_CAR_RC_REV;
					m_sQueueSample.m_nBankIndex = SFX_BANK_RC;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_nFrequency = freq;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 3.0f;
					m_sQueueSample.m_MaxDistance = 35.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 4;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
			if (isPlayerVeh) {
				params.m_pVehicle->unk_2B4 = vol;
				params.m_pVehicle->unk_2B0 = freq;
			}
		} else if (params.m_pVehicle) {
			if (isPlayerVeh) {
				accelerateState = Pads[0].GetAccelerate();
				brakeState = Pads[0].GetBrake();
			} else {
				accelerateState = params.m_pVehicle->m_fGasPedal * 255.0f;
				brakeState = params.m_pVehicle->m_fBrakePedal * 255.0f;
			}
			int32 state = Max(accelerateState, brakeState);
			speed = Abs(params.m_fVelocityChange);
			camMatrix = TheCamera;
			CVector up(0.0f, 1.0f, 0.0f);
			float tilt = params.m_pVehicle->GetUp().x * up.x + params.m_pVehicle->GetUp().y * up.y;
			if (tilt < up.z)
				tilt = -tilt;
			if (state > 0) {
				float mult = 127 * state / 255 * 3.0f;
				vol = MinV<int32>(127, (int32)(speed * mult));
				freq = 8000 * state / 255 + 14000;
				float mult2 = freq * 3.0f;
				freq = MinV<int32>(22000, (int32)(speed * mult2));
				vehSlowdown = false;
			} else {
				vol = 127;
				freq = 18000;
				vehSlowdown = true;
			}
			if (isPlayerVeh && !vehSlowdown) {
				if (vol > params.m_pVehicle->unk_2B4)
					vol = Min(vol, params.m_pVehicle->unk_2B4 + 7);
				else
					vol = Max(vol, params.m_pVehicle->unk_2B4 - 7);
				if (freq > (uint32)params.m_pVehicle->unk_2B0)
					freq = Min(freq, (uint32)params.m_pVehicle->unk_2B0 + 800);
				else
					freq = Max(freq, (uint32)params.m_pVehicle->unk_2B0 - 800);
			}
			if (!vehSlowdown)
				freq += (uint32)(tilt * 8000.0f);
			if (params.m_pVehicle->bIsDrowning)
				vol >>= 2;
			if (vol > 0) {
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 35.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					if (vehSlowdown) {
						m_sQueueSample.m_nCounter = 0;
						m_sQueueSample.m_nSampleIndex = SFX_CAR_RC_IDLE;
						m_sQueueSample.m_nFramesToPlay = 6;
					} else {
						m_sQueueSample.m_nCounter = 2;
						m_sQueueSample.m_nSampleIndex = SFX_CAR_RC_REV;
						m_sQueueSample.m_nFramesToPlay = 4;
					}
					m_sQueueSample.m_nBankIndex = SFX_BANK_RC;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_nFrequency = freq;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 3.0f;
					m_sQueueSample.m_MaxDistance = 35.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
			if (isPlayerVeh && vehSlowdown) {
				params.m_pVehicle->unk_2B4 = vol;
				params.m_pVehicle->unk_2B0 = freq;
			}
		}
	}
}

bool
cAudioManager::ProcessVehicleFlatTyre(cVehicleParams &params)
{
	uint8 i;
	bool wheelBurst = false;
	if (params.m_fDistance < 30.0f * 30.0f) {
		switch (params.m_VehicleType) {
		case VEHICLE_TYPE_CAR:
			for (i = 0; i < 4; i++) {
				if (((CAutomobile *)params.m_pVehicle)->Damage.GetWheelStatus(i) == WHEEL_STATUS_BURST &&
					((CAutomobile *)params.m_pVehicle)->m_aWheelTimer[i] > 0.0f) {
					wheelBurst = true;
					break;
				}
			}
			if (!wheelBurst)
				return true;
			break;
		case VEHICLE_TYPE_BIKE:
			for (i = 0; i < 2; i++) {
				if (((CBike *)params.m_pVehicle)->m_wheelStatus[i] == WHEEL_STATUS_BURST &&
					((CBike *)params.m_pVehicle)->m_aWheelTimer[i] > 0.0f) {
					wheelBurst = true;
					break;
				}
			}
			if (!wheelBurst)
				return true;
			break;
		default: return true;
		}
		float modifier = Min(1.0f, Abs(params.m_fVelocityChange) / (0.3f * params.m_pTransmission->fMaxVelocity));
		if (modifier > 0.01f) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			uint8 vol = modifier * 100.0f;
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nCounter = 95;
				m_sQueueSample.m_nPriority = 5;
				m_sQueueSample.m_nSampleIndex = SFX_TYRE_BURST_L;
				m_sQueueSample.m_nFrequency = (uint32)(modifier * 5500.0f) + 8000;
				m_sQueueSample.m_MaxDistance = 30.0f;
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_nFramesToPlay = 3;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessVehicleRoadNoise(cVehicleParams &params)
{
	return true;
}

bool
cAudioManager::ProcessWetRoadNoise(cVehicleParams &params)
{
	uint8 wheelsOnGround;
	if (params.m_fDistance < 25.0f * 25.0f) {
		switch (params.m_VehicleType) {
		case VEHICLE_TYPE_CAR: wheelsOnGround = ((CAutomobile *)params.m_pVehicle)->m_nWheelsOnGround; break;
		case VEHICLE_TYPE_BIKE: wheelsOnGround = ((CBike *)params.m_pVehicle)->m_nWheelsOnGround; break;
		default: wheelsOnGround = 4; break;
		}
		if (params.m_pTransmission != nil && wheelsOnGround > 0) {
			float velChange = Abs(params.m_fVelocityChange);
			if (velChange > 0.0f) {
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				float relativeVelocity = Min(1.0f, velChange / (params.m_pTransmission->fMaxVelocity * 0.5f));
				float wetness = CWeather::WetRoads * 50.0f;
				uint8 vol = relativeVelocity * wetness;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 25.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					float multiplier = m_sQueueSample.m_fDistance / 25.0f * 0.5f;
					m_sQueueSample.m_nCounter = 1;
					m_sQueueSample.m_nSampleIndex = SFX_ROAD_NOISE;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 3;
					uint32 freq = SampleManager.GetSampleBaseFrequency(SFX_ROAD_NOISE);
					m_sQueueSample.m_nFrequency = freq + (uint32)(multiplier * freq);
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 6.0f;
					m_sQueueSample.m_MaxDistance = 25.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 4;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessVehicleEngine(cVehicleParams &params)
{
	bool isMoped = false, isGolfCart = false;
	float modificator;
	uint32 freq;
	float traction = 0.0f;
	uint8 currentGear, vol, wheelsOnGround, wheelsOnGroundPrev;
	float *gasPedalAudioPtr;
	tWheelState *wheelState;
	if (params.m_fDistance < 37.0f * 37.0f || FindVehicleOfPlayer() == params.m_pVehicle) {
		if (FindPlayerVehicle() == params.m_pVehicle && params.m_pVehicle->GetStatus() == STATUS_WRECKED) {
			if (m_bIsSurround)
				SampleManager.StopChannel(21);
			else
				SampleManager.StopChannel(43);
			return true;
		}
		if (params.m_pVehicle->bEngineOn) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			if (FindPlayerVehicle() == params.m_pVehicle && MODEL(params.m_pVehicle) != MI_CADDY) {
				if (SampleManager.IsSampleBankLoaded(aVehicleSettings[params.m_nIndex].m_nBank) == true)
					ProcessPlayersVehicleEngine(params, params.m_pVehicle);
				return true;
			}
			if (params.m_pTransmission) {
				switch (MODEL(params.m_pVehicle)) {
				case 203:
				case 204:
				case 206:
					isMoped = true;
					currentGear = params.m_pTransmission->nNumberOfGears;
					break;
				case MI_CADDY:
					isGolfCart = true;
					currentGear = params.m_pTransmission->nNumberOfGears;
					break;
				default: currentGear = params.m_pVehicle->m_nCurrentGear; break;
				}
				switch (params.m_VehicleType) {
				case VEHICLE_TYPE_CAR:
					wheelsOnGround = ((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGround;
					gasPedalAudioPtr = &((CAutomobile *)params.m_pVehicle)->m_fGasPedalAudio;
					wheelsOnGroundPrev = ((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGroundPrev;
					wheelState = ((CAutomobile *)params.m_pVehicle)->m_aWheelState;
					break;
				case VEHICLE_TYPE_BIKE:
					wheelsOnGround = ((CBike *)params.m_pVehicle)->m_nDriveWheelsOnGround;
					gasPedalAudioPtr = &((CBike *)params.m_pVehicle)->m_fGasPedalAudio;
					wheelsOnGroundPrev = ((CBike *)params.m_pVehicle)->m_nDriveWheelsOnGroundPrev;
					wheelState = ((CBike *)params.m_pVehicle)->m_aWheelState;
					break;
				default:
					debug(" ** AUDIOLOG: Unrecognised vehicle type %d in ProcessVehicleEngine() * \n",
						params.m_VehicleType);
					return true;
				}
				if (wheelsOnGround > 0) {
					if (params.m_pVehicle->bIsHandbrakeOn && (!isMoped || !isGolfCart)) {
						if (params.m_fVelocityChange == 0.0f)
							traction = 0.9f;
					} else if (params.m_pVehicle->GetStatus() == STATUS_SIMPLE || isMoped || isGolfCart)
						traction = 0.0f;
					else {
						switch (params.m_pTransmission->nDriveType) {
						case 'R':
							if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
								if (wheelState[1] == WHEEL_STATE_SPINNING)
									traction += 0.2f;
							} else {
								if (wheelState[1] == WHEEL_STATE_SPINNING)
									traction += 0.1f;
								if (wheelState[3] == WHEEL_STATE_SPINNING)
									traction += 0.1f;
							}
							break;
						case 'F':
							if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
								if (wheelState[0] == WHEEL_STATE_SPINNING)
									traction += 0.2f;
							} else {
								if (wheelState[0] == WHEEL_STATE_SPINNING)
									traction += 0.1f;
								if (wheelState[2] == WHEEL_STATE_SPINNING)
									traction += 0.1f;
							}
							break;
						case '4':
							if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
								for (uint8 i = 0; i < 2; i++)
									if (wheelState[i] == WHEEL_STATE_SPINNING)
										traction += 0.1f;
							} else {
								for (uint8 i = 0; i < 4; i++)
									if (wheelState[i] == WHEEL_STATE_SPINNING)
										traction += 0.05f;
							}
							break;
						}
					}
					if (params.m_pTransmission->fMaxVelocity > 0.0f) {
						if (isMoped || isGolfCart)
							modificator =
								Min(1.0f, Abs(params.m_fVelocityChange / params.m_pTransmission->fMaxVelocity));
						else if (currentGear != 0) {
							float shift = params.m_pTransmission->Gears[currentGear].fShiftDownVelocity;
							modificator = MinF(
								(params.m_fVelocityChange - shift) / params.m_pTransmission->fMaxVelocity * 2.5f, 1.0f);
							if (traction == 0.0f && params.m_pVehicle->GetStatus() != STATUS_SIMPLE &&
								params.m_fVelocityChange < params.m_pTransmission->Gears[1].fShiftUpVelocity)
								traction = 0.7f;
							modificator = (1.0f - traction) * modificator + traction * *gasPedalAudioPtr * 0.95f;
						} else {
							float shift = params.m_pTransmission->Gears[0].fShiftDownVelocity;
							modificator = MinF(1.0f -
									Abs((params.m_fVelocityChange - shift) /
										params.m_pTransmission->fMaxReverseVelocity),
								1.0f);
						}
					} else
						modificator = 0.0f;
				} else {
					if (wheelsOnGroundPrev > 0)
						*gasPedalAudioPtr *= 0.4f;
					modificator = *gasPedalAudioPtr;
				}
				if (currentGear == 0 && wheelsOnGround > 0) {
					if (params.m_VehicleType == VEHICLE_TYPE_BIKE)
						freq = 22050;
					else
						freq = (uint32)(modificator * 13000.0f) + 14000;
				} else {
					freq = (uint32)(modificator * 18000.0f) + 14000;
					freq += currentGear * 1200;
				}
				if (modificator < 0.75f)
					vol = modificator * 20.0f + 90.0f;
				else
					vol = 105;
			} else {
				modificator = 0.0f;
				vol = 90;
			}
			if (params.m_pVehicle->bIsDrowning)
				vol >>= 2;
			if (isGolfCart) {
				vol = modificator * 100.0f;
				freq = (uint32)(modificator * 2130.0f) + 4270;
				m_sQueueSample.m_nCounter = 2;
			}
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 37.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (!isGolfCart) {
					uint32 bank = aVehicleSettings[params.m_nIndex].m_nBank - CAR_SFX_BANKS_OFFSET;
					if (params.m_pVehicle->GetStatus() == STATUS_SIMPLE) {
						if (modificator < 0.02f) {
							m_sQueueSample.m_nSampleIndex = aEngineSamples[bank].m_nIdle;
							freq = (uint32)(modificator * 10000.0f) + 22050;
							m_sQueueSample.m_nCounter = 52;
						} else {
							m_sQueueSample.m_nSampleIndex =
								aVehicleSettings[params.m_nIndex].m_nAccelerationSampleIndex;
							m_sQueueSample.m_nCounter = 2;
						}
					} else {
						if (params.m_pVehicle->m_fGasPedal < 0.02f) {
							m_sQueueSample.m_nSampleIndex = aEngineSamples[bank].m_nIdle;
							freq = (uint32)(modificator * 10000.0f) + 22050;
							m_sQueueSample.m_nCounter = 52;
						} else {
							m_sQueueSample.m_nSampleIndex =
								aVehicleSettings[params.m_nIndex].m_nAccelerationSampleIndex;
							m_sQueueSample.m_nCounter = 2;
						}
					}
				}
				if (isGolfCart) {
					if (FindVehicleOfPlayer() == params.m_pVehicle) {
						m_sQueueSample.m_nSampleIndex = SFX_CAR_AFTER_ACCEL_12;
						m_sQueueSample.m_nBankIndex = SFX_BANK_GOLF_CART;
					} else {
						m_sQueueSample.m_nBankIndex = SFX_BANK_0;
						m_sQueueSample.m_nSampleIndex = SFX_CAR_REV_GOLF_CART;
					}
					m_sQueueSample.m_nFrequency = freq + 20 * m_sQueueSample.m_nEntityIndex % 100;
				} else {
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nFrequency = freq + 100 * m_sQueueSample.m_nEntityIndex % 1000;
				}
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_bIs2D = FALSE;
				if (m_sQueueSample.m_nSampleIndex == SFX_CAR_IDLE_TRUCK ||
					m_sQueueSample.m_nSampleIndex == SFX_CAR_REV_TRUCK)
					m_sQueueSample.m_nFrequency >>= 1;
				m_sQueueSample.m_fSpeedMultiplier = 6.0f;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_MaxDistance = 37.0f;
				m_sQueueSample.m_nFramesToPlay = 8;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

void
cAudioManager::UpdateGasPedalAudio(CVehicle *veh, int32 vehType)
{
	float gasPedal = Abs(veh->m_fGasPedal);
	float *gasPedalAudioPtr;
	switch (vehType) {
	case VEHICLE_TYPE_CAR: gasPedalAudioPtr = &((CAutomobile *)veh)->m_fGasPedalAudio; break;
	case VEHICLE_TYPE_BIKE: gasPedalAudioPtr = &((CBike *)veh)->m_fGasPedalAudio; break;
	default: return;
	}
	if (*gasPedalAudioPtr < gasPedal)
		*gasPedalAudioPtr = Min(*gasPedalAudioPtr + 0.09f, gasPedal);
	else
		*gasPedalAudioPtr = Max(*gasPedalAudioPtr - 0.07f, gasPedal);
}

void
cAudioManager::PlayerJustGotInCar()
{
	if (m_bIsInitialised)
		bPlayerJustEnteredCar = TRUE;
}

void
cAudioManager::PlayerJustLeftCar()
{
}

void
cAudioManager::AddPlayerCarSample(
	uint8 emittingVolume, uint32 freq, uint32 sample, uint8 bank, uint8 counter, uint8 bLooping, cVehicleParams &params)
{
	m_sQueueSample.m_nVolume = ComputeVolume(emittingVolume, 37.0f, m_sQueueSample.m_fDistance);
	if (params.m_fDistance >= 37.0f * 37.0f)
		m_sQueueSample.m_nVolume = 0;
	m_sQueueSample.m_nCounter = counter;
	m_sQueueSample.m_nSampleIndex = sample;
	m_sQueueSample.m_nBankIndex = bank;
	m_sQueueSample.m_bIs2D = FALSE;
	m_sQueueSample.m_nPriority = 0;
	m_sQueueSample.m_nFrequency = freq;
	if (bLooping) {
		m_sQueueSample.m_nLoopCount = 0;
		m_sQueueSample.m_nFramesToPlay = 8;
	} else
		m_sQueueSample.m_nLoopCount = 1;
	m_sQueueSample.m_fSpeedMultiplier = 6.0f;
	m_sQueueSample.m_MaxDistance = 37.0f;
	m_sQueueSample.m_bStatic = FALSE;
	m_sQueueSample.m_bReflections = FALSE;
	AudioManager.AddSampleToRequestedQueue();
}

void
cAudioManager::ProcessCesna(cVehicleParams &params)
{
	if (params.m_fDistance < 200.0f * 200.0f) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume = ComputeVolume(80, 200.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_MaxDistance = 200.0f;
			m_sQueueSample.m_nCounter = 52;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_nSampleIndex = SFX_CESNA_IDLE;
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_nFrequency = 12500;
			m_sQueueSample.m_nFramesToPlay = 8;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_bReflections = FALSE;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			AudioManager.AddSampleToRequestedQueue();
		}
		if (params.m_fDistance < 90.0f * 90.0f) {
			m_sQueueSample.m_nVolume = ComputeVolume(80, 90.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 2;
				m_sQueueSample.m_nSampleIndex = SFX_CESNA_REV;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_nFrequency = 25000;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 4;
				m_sQueueSample.m_MaxDistance = 90.0f;
				m_sQueueSample.m_fSpeedMultiplier = 4.0f;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
	}
}

void
cAudioManager::ProcessPlayersVehicleEngine(cVehicleParams &params, CVehicle *veh)
{
	static const int32 GearFreqAdj[] = { 6000, 6000, 3400, 1200, 0, -1000 }; // 391E70
	int32 accelerateState;
	bool slowingDown;
	uint8 channelUsed;
	bool lostTraction;
	CVehicle *vehicle;
	float *gasPedalAudioPtr;
	int32 brakeState;
	uint32 freq;
	int32 frontRearPan;
	uint8 currentGear;
	uint32 baseSample;
	int32 freqModifier, wheelSpinFreq;
	bool processedAccelSampleStopped = false;
	CVector pos;
	uint32 wheelsOnGroundPrev;
	bool isMoped = false;
	int32 nChannel = 43;
	int32 bank;
	char buf[100];
	uint8 vol, wheelsOnGround, engineSoundType;
	if (m_bIsSurround)
		nChannel = 21;
	float velocityChangeForAudio, gasPedalAudio, time;
	if (bPlayerJustEnteredCar) {
		bPlayerJustEnteredCar = FALSE;
		LastAccel = 0;
		CurrentPretendGear = 1;
		bHandbrakeOnLastFrame = FALSE;
		bLostTractionLastFrame = FALSE;
		nCruising = 0;
		bAccelSampleStopped = TRUE;
	}
	if (MusicManager.PlayerInCar()) {
		accelerateState = Pads[0].GetAccelerate();
		brakeState = Pads[0].GetBrake();
	} else {
		accelerateState = 0;
		brakeState = 0;
	}
	slowingDown = false;
	if (params.m_fVelocityChange < -0.001f)
		slowingDown = true;
	channelUsed = SampleManager.GetChannelUsedFlag(nChannel);
	gasPedalAudio = MaxF(
		MinF((params.m_fVelocityChange + params.m_fVelocityChange) / params.m_pTransmission->fMaxVelocity, 1.0f), 0.0f);
	switch (MODEL(params.m_pVehicle)) {
	case 203:
	case 204:
	case 206:
		CurrentPretendGear = params.m_pTransmission->nNumberOfGears;
		currentGear = CurrentPretendGear;
		if (params.m_pVehicle->bIsHandbrakeOn) {
			nCruising = 0;
			LastAccel = 0;
			accelerateState = 0;
			brakeState = 0;
		} else
			nCruising = 1;
		isMoped = true;
		break;
	default: currentGear = params.m_pVehicle->m_nCurrentGear; break;
	}
	switch (params.m_VehicleType) {
	case VEHICLE_TYPE_CAR:
		wheelsOnGround = ((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGround;
		wheelsOnGroundPrev = ((CAutomobile *)params.m_pVehicle)->m_nDriveWheelsOnGroundPrev;
		gasPedalAudioPtr = &((CAutomobile *)params.m_pVehicle)->m_fGasPedalAudio;
		velocityChangeForAudio = ((CAutomobile *)params.m_pVehicle)->m_fVelocityChangeForAudio;
		vehicle = params.m_pVehicle;
		break;
	case VEHICLE_TYPE_BIKE:
		wheelsOnGround = ((CBike *)params.m_pVehicle)->m_nDriveWheelsOnGround;
		wheelsOnGroundPrev = ((CBike *)params.m_pVehicle)->m_nDriveWheelsOnGroundPrev;
		velocityChangeForAudio = ((CBike *)params.m_pVehicle)->m_fVelocityChangeForAudio;
		gasPedalAudioPtr = &((CBike *)params.m_pVehicle)->m_fGasPedalAudio;
		vehicle = params.m_pVehicle;
		break;
	default:
		debug(" ** AUDIOLOG: Unrecognised vehicle type %d in ProcessVehicleEngine() * \n", params.m_VehicleType);
		return;
	}
	if (params.m_fVelocityChange != 0.0f) {
		time = vehicle->m_vecMoveSpeed.z / params.m_fVelocityChange;
		if (time > 0.0f)
			freqModifier = -(int32)(uint32)(MinF(0.2f, time) * 15000.0f);
		else
			freqModifier = (uint32)(MaxF(-0.2f, time) * -15000.0f);
		if (slowingDown)
			freqModifier = -freqModifier;
	} else
		freqModifier = 0;
	lostTraction = false;
	if (params.unk_1C > fWheelSpinLimit)
		lostTraction = true;
	float spin = MinF(fWheelSpinLimit, params.unk_1C);
	wheelSpinFreq = (uint32)(nWheelSpinFreq * (spin / fWheelSpinLimit));
	lostTraction = false;
	if (params.unk_1C > fWheelSpinLimit)
		lostTraction = true;
	if (params.m_VehicleType == VEHICLE_TYPE_BIKE) {
		if (((CBike *)vehicle)->bExtraSpeed)
			freqModifier += 1400;
		freqModifier += (int32)(nBikeLeanFreq * Abs(Sin(((CBike *)vehicle)->m_fLeanLRAngle)));
	}
	engineSoundType = aVehicleSettings[params.m_nIndex].m_nBank;
	bank = engineSoundType - CAR_SFX_BANKS_OFFSET;
	sprintf(buf, "Vehicle Index = %i\n", params.m_nIndex);
	baseSample = gBankStartSample[engineSoundType] - gBankStartSample[CAR_SFX_BANKS_OFFSET];
	if (accelerateState > 0) {
		if (nCruising > 0) {
		PlayCruising:
			bAccelSampleStopped = TRUE;
			if (!isMoped &&
				(accelerateState < 150 || wheelsOnGround == 0 || brakeState > 0 || params.m_pVehicle->bIsHandbrakeOn ||
					lostTraction || currentGear < params.m_pTransmission->nNumberOfGears - 1))
				nCruising = 0;
			else {
				if (accelerateState < 220 || params.m_fVelocityChange + 0.001f < velocityChangeForAudio) {
					if (nCruising > 3)
						nCruising--;
				} else if (nCruising < 800)
					nCruising++;
				int32 baseFreq = wheelSpinFreq + 22050;
				freq = freqModifier + baseFreq;
				freq += nCruising * 27;
				uint32 cruiseFreq = freq;
				AddPlayerCarSample(127, engineSoundType == SFX_BANK_TRUCK ? cruiseFreq >> 1 : cruiseFreq,
					baseSample + SFX_CAR_AFTER_ACCEL_1, engineSoundType, 64, TRUE, params);
			}
		} else {
			//! MAYBE: how the tests for it are nested is chosen for the match
			bool stuckInSand;
			if (params.m_VehicleType == VEHICLE_TYPE_CAR) {
				if (((CAutomobile *)params.m_pVehicle)->bStuckInSand)
					stuckInSand = true;
				else
					stuckInSand = false;
			} else
				stuckInSand = false;
			if (accelerateState < 150 || wheelsOnGround == 0 || params.m_pVehicle->bIsHandbrakeOn || lostTraction ||
				(currentGear < 2 && params.m_fVelocityChange - velocityChangeForAudio < 0.01f) || brakeState > 0) {
				if (((wheelsOnGround == 0 || params.m_pVehicle->bIsHandbrakeOn || lostTraction) && !stuckInSand) ||
					brakeState > 0) {
					if ((wheelsOnGround == 0 && wheelsOnGroundPrev != 0) ||
						(((params.m_pVehicle->bIsHandbrakeOn && !bHandbrakeOnLastFrame) ||
							 (lostTraction && !bLostTractionLastFrame)) &&
							wheelsOnGround != 0))
						*gasPedalAudioPtr *= 0.6f;
					freqModifier = 0;
					wheelSpinFreq = 0;
					if (engineSoundType == 22 || engineSoundType == 23)
						freq = (uint32)(*gasPedalAudioPtr * 15000.0f) + 14000;
					else
						freq = (uint32)(*gasPedalAudioPtr * 25000.0f) + 14000;
					vol = (int32)(*gasPedalAudioPtr * 25.0f) + 80;
				} else {
					freq = (uint32)(gasPedalAudio * 8000.0f) + 16000;
					*gasPedalAudioPtr = gasPedalAudio;
					vol = (int32)(gasPedalAudio * 25.0f) + 80;
				}
				freq += freqModifier;
				unk_59F8 = unk_59F8 != 1;
				freq += wheelSpinFreq;
				if (engineSoundType == SFX_BANK_TRUCK)
					freq >>= 1;
				if (channelUsed && unk_59F8) {
					SampleManager.StopChannel(nChannel);
					bAccelSampleStopped = TRUE;
				}
				if (params.m_pVehicle->bIsDrowning) {
					uint8 v = vol >> 2;
					vol = v;
				}
				AddPlayerCarSample(vol, freq, aEngineSamples[bank].m_nRev, SFX_BANK_0, 2, TRUE, params);
			} else {
				TranslateEntity(&m_sQueueSample.m_vecPos, &pos);
				int32 pan = ComputePan(37.0f, &pos);
				if (m_bIsSurround)
					frontRearPan = ComputeFrontRearMix(37.0f, &pos);
				if (bAccelSampleStopped) {
					if (CurrentPretendGear != 1 || currentGear != 2)
						CurrentPretendGear = Max<int32>(1, currentGear - 1);
					processedAccelSampleStopped = true;
					bAccelSampleStopped = FALSE;
				}
				if (!channelUsed) {
					if (!processedAccelSampleStopped) {
						if (CurrentPretendGear < params.m_pTransmission->nNumberOfGears - 1)
							CurrentPretendGear++;
						else {
							nCruising = 1;
							params.m_pVehicle->bAudioChangingGear = TRUE;
							goto PlayCruising;
						}
					}
					params.m_pVehicle->bAudioChangingGear = TRUE;
					SampleManager.InitialiseChannel(nChannel, baseSample + SFX_CAR_ACCEL_1, engineSoundType, 0, 0);
				}
				vol = ComputeVolume(127, 37.0f, m_sQueueSample.m_fDistance);
				SampleManager.SetChannelVolume(nChannel, vol, false);
				SampleManager.SetChannelPan(nChannel, pan);
				if (m_bIsSurround)
					SampleManager.SetChannelFRMix(nChannel, frontRearPan);
				if (engineSoundType == SFX_BANK_TRUCK) {
					int32 baseFreq = wheelSpinFreq + 22050;
					freq = (freqModifier + baseFreq + GearFreqAdj[CurrentPretendGear]) >> 1;
				} else {
					int32 baseFreq = wheelSpinFreq + 22050;
					freq = freqModifier + baseFreq + GearFreqAdj[CurrentPretendGear];
				}
				SampleManager.SetChannelFrequency(nChannel, freq);
				if (!channelUsed)
					SampleManager.StartChannel(nChannel);
			}
		}
	} else {
		if (slowingDown) {
			if (channelUsed) {
				SampleManager.StopChannel(nChannel);
				bAccelSampleStopped = TRUE;
			}
			if (wheelsOnGround == 0 || params.m_pVehicle->bIsHandbrakeOn || lostTraction)
				gasPedalAudio = *gasPedalAudioPtr;
			else if (params.m_VehicleType == VEHICLE_TYPE_BIKE)
				gasPedalAudio = 0.0f;
			else
				gasPedalAudio = Min(1.0f, params.m_fVelocityChange / params.m_pTransmission->fMaxReverseVelocity);
			if (gasPedalAudio < 0.0f)
				gasPedalAudio = 0.0f;
			*gasPedalAudioPtr = gasPedalAudio;
		} else if (LastAccel > 0) {
			if (channelUsed) {
				SampleManager.StopChannel(nChannel);
				bAccelSampleStopped = TRUE;
			}
			nCruising = 0;
			if (wheelsOnGround == 0 || params.m_pVehicle->bIsHandbrakeOn || lostTraction ||
				(params.m_fVelocityChange < 0.01f && *gasPedalAudioPtr > 0.2f)) {
				if (MODEL(params.m_pVehicle) == MI_FAGGIO || MODEL(params.m_pVehicle) == MI_PIZZABOY ||
					MODEL(params.m_pVehicle) == MI_NOODLEBOY)
					gasPedalAudio = 0.0f;
				else {
					*gasPedalAudioPtr *= 0.6f;
					gasPedalAudio = *gasPedalAudioPtr;
				}
			}
			if (gasPedalAudio > 0.05f) {
				float relative = (gasPedalAudio - 0.05f) / 0.95f;
				freq = (uint32)(relative * 5000.0f) + 19000;
				vol = (int32)(relative * 25.0f) + 40;
				if (params.m_pVehicle->bIsDrowning)
					vol >>= 2;
				if (engineSoundType == SFX_BANK_TRUCK)
					freq >>= 1;
				AddPlayerCarSample(
					vol, freq, baseSample + SFX_CAR_FINGER_OFF_ACCEL_1, engineSoundType, 63, FALSE, params);
			}
		}
		freq = (uint32)(gasPedalAudio * 10000.0f) + 22050;
		if (engineSoundType == SFX_BANK_TRUCK)
			freq >>= 1;
		vol = 127 - (int32)(gasPedalAudio * 40.0f);
		if (params.m_pVehicle->bIsDrowning)
			vol >>= 2;
		AddPlayerCarSample(vol, freq, aEngineSamples[bank].m_nIdle, SFX_BANK_0, 52, TRUE, params);
		CurrentPretendGear = MaxRef<uint8>(currentGear, 1);
	}
	LastAccel = accelerateState;
	bHandbrakeOnLastFrame = params.m_pVehicle->bIsHandbrakeOn;
	bLostTractionLastFrame = lostTraction;
}

bool
cAudioManager::ProcessVehicleSkidding(cVehicleParams &params)
{
	uint8 numWheels, wheelsOnGround;
	float gasPedalAudio, newSkidVal = 0.0f, skidVal = 0.0f;
	tWheelState *wheelStateArr;
	if (params.m_fDistance < 40.0f * 40.0f) {
		switch (params.m_VehicleType) {
		case VEHICLE_TYPE_CAR: {
			CAutomobile *automobile = (CAutomobile *)params.m_pVehicle;
			numWheels = 4;
			wheelStateArr = automobile->m_aWheelState;
			wheelsOnGround = automobile->m_nWheelsOnGround;
			gasPedalAudio = automobile->m_fGasPedalAudio;
			break;
		}
		case VEHICLE_TYPE_BIKE: {
			CBike *bike = (CBike *)params.m_pVehicle;
			numWheels = 2;
			wheelStateArr = bike->m_aWheelState;
			wheelsOnGround = bike->m_nWheelsOnGround;
			gasPedalAudio = bike->m_fGasPedalAudio;
			break;
		}
		default:
			debug("\n * AUDIOLOG:  ProcessVehicleSkidding() Unsupported vehicle type %d * \n", params.m_VehicleType);
			return true;
		}
		if (wheelsOnGround > 0) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			for (uint8 i = 0; i < numWheels; i++) {
				if (wheelStateArr[i] == WHEEL_STATE_NORMAL)
					continue;
				cTransmission *transmission = params.m_pTransmission;
				switch (transmission->nDriveType) {
				case 'R':
					if (i == 1 || i == 3)
						newSkidVal = GetVehicleDriveWheelSkidValue(
							params.m_pVehicle, wheelStateArr[i], gasPedalAudio, transmission, params.m_fVelocityChange);
					else
						newSkidVal = GetVehicleNonDriveWheelSkidValue(
							params.m_pVehicle, wheelStateArr[i], transmission, params.m_fVelocityChange);
					break;
				case 'F':
					if (i == 0 || i == 2)
						newSkidVal = GetVehicleDriveWheelSkidValue(
							params.m_pVehicle, wheelStateArr[i], gasPedalAudio, transmission, params.m_fVelocityChange);
					else
						newSkidVal = GetVehicleNonDriveWheelSkidValue(
							params.m_pVehicle, wheelStateArr[i], transmission, params.m_fVelocityChange);
					break;
				case '4':
					newSkidVal = GetVehicleDriveWheelSkidValue(
						params.m_pVehicle, wheelStateArr[i], gasPedalAudio, transmission, params.m_fVelocityChange);
					break;
				default: break;
				}
				if (newSkidVal > skidVal)
					skidVal = newSkidVal;
			}
			if (skidVal > 0.0f) {
				uint8 vol = skidVal * 55.0f;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 40.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 3;
					switch (params.m_pVehicle->m_nSurfaceTouched) {
					case 2:
					case 25:
						m_sQueueSample.m_nSampleIndex = SFX_RAIN;
						m_sQueueSample.m_nFrequency = skidVal * 13000.0f + 35000.0f;
						m_sQueueSample.m_nVolume >>= 2;
						if (m_sQueueSample.m_nVolume == 0)
							return true;
						break;
					case 3:
					case 4:
					case 18:
					case SURFACE_WATER:
					case 33:
						m_sQueueSample.m_nSampleIndex = SFX_GRAVEL_SKID;
						m_sQueueSample.m_nFrequency = skidVal * 2000.0f + 4000.0f;
						break;
					default:
						m_sQueueSample.m_nSampleIndex = SFX_SKID;
						m_sQueueSample.m_nFrequency = skidVal * 5000.0f + 11000.0f;
						if (params.m_VehicleType == VEHICLE_TYPE_BIKE)
							m_sQueueSample.m_nFrequency += 2000;
						break;
					}
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 8;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 3.0f;
					m_sQueueSample.m_MaxDistance = 40.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 3;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

static inline CVector
GetTurnSpeed(CVehicle *veh)
{
	return veh->GetTurnSpeed();
}
float
cAudioManager::GetVehicleDriveWheelSkidValue(
	CVehicle *veh, tWheelState wheelState, float gasPedalAudio, cTransmission *transmission, float velocityChange)
{
	float relativeVelChange = 0.0f;
	switch (wheelState) {
	case WHEEL_STATE_SPINNING:
		if (gasPedalAudio > 0.4f) {
			relativeVelChange = (gasPedalAudio - 0.4f) * 1.6666666f;
			relativeVelChange *= 0.75f;
		}
		break;
	case WHEEL_STATE_FIXED: {
		if (gasPedalAudio > 0.4f)
			gasPedalAudio = (gasPedalAudio - 0.4f) * 1.6666666f;
		velocityChange = Abs(velocityChange);
		if (velocityChange > 0.04f)
			relativeVelChange = Min(1.0f, velocityChange / transmission->fMaxVelocity);
		if (gasPedalAudio > relativeVelChange)
			relativeVelChange = gasPedalAudio;
		break;
	}
	case WHEEL_STATE_SKIDDING: relativeVelChange = Min(1.0f, Abs(velocityChange) / transmission->fMaxVelocity); break;
	default: break;
	}
	return Max(relativeVelChange, Min(1.0f, Abs(GetTurnSpeed(veh).z) * 20.0f));
}

float
cAudioManager::GetVehicleNonDriveWheelSkidValue(
	CVehicle *veh, tWheelState wheelState, cTransmission *transmission, float velocityChange)
{
	float relativeVelChange = 0.0f;
	if (wheelState == WHEEL_STATE_SKIDDING)
		relativeVelChange = Min(1.0f, Abs(velocityChange) / transmission->fMaxVelocity);
	return Max(relativeVelChange, Min(1.0f, Abs(GetTurnSpeed(veh).z) * 20.0f));
}

bool
cAudioManager::ProcessVehicleHorn(cVehicleParams &params)
{
	if (params.m_fDistance < 40.0f * 40.0f) {
		if (params.m_pVehicle->m_bSirenOrAlarm && UsesSirenSwitching(params))
			return true;
		if (MODEL(params.m_pVehicle) == MI_MRWHOOP)
			return true;
		if (params.m_pVehicle->IsAlarmOn())
			return true;
		if (params.m_pVehicle->m_nCarHornTimer > 0) {
			if (params.m_pVehicle->GetStatus() != STATUS_PLAYER) {
				if (params.m_pVehicle->m_nCarHornTimer > 44)
					params.m_pVehicle->m_nCarHornTimer = 44;
				if (params.m_pVehicle->m_nCarHornTimer == 44)
					params.m_pVehicle->m_nCarHornPattern = (m_sQueueSample.m_nEntityIndex + m_FrameCounter) % 8;
				if (!HornPattern[params.m_pVehicle->m_nCarHornPattern][44 - params.m_pVehicle->m_nCarHornTimer])
					return true;
			}
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume =
				ComputeVolume(params.m_pVehicle->bIsDrowning ? 20 : 80, 40.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 4;
				m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nHornSample;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 2;
				m_sQueueSample.m_nFrequency = aVehicleSettings[params.m_nIndex].m_nHornFrequency;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 5.0f;
				m_sQueueSample.m_MaxDistance = 40.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 4;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::UsesSiren(const cVehicleParams &params)
{
	return params.m_pVehicle->UsesSiren() != false;
}

bool
cAudioManager::UsesSirenSwitching(const cVehicleParams &params)
{
	if (params.m_nIndex == MI_FIRETRUCK - 130 || params.m_nIndex == MI_MRWHOOP - 130)
		return false;
	return params.m_pVehicle->UsesSiren() != false;
}

bool
cAudioManager::ProcessVehicleSirenOrAlarm(cVehicleParams &params)
{
	if (CWorld::GetClosestSirenVehicle(0) != params.m_pVehicle && FindPlayerVehicle() != params.m_pVehicle)
		return false;
	if (params.m_fDistance < 110.0f * 110.0f) {
		if (!params.m_pVehicle->m_bSirenOrAlarm && !params.m_pVehicle->IsAlarmOn())
			return true;
		if (params.m_pVehicle->IsAlarmOn()) {
			uint32 time = CTimer::GetTimeInMilliseconds();
			if (time > params.m_pVehicle->m_nCarHornTimer)
				params.m_pVehicle->m_nCarHornTimer = time + 750;
			if (params.m_pVehicle->m_nCarHornTimer < time + 375)
				return true;
		}
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		m_sQueueSample.m_nVolume =
			ComputeVolume(params.m_pVehicle->bIsDrowning ? 20 : 80, 110.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 5;
			if (UsesSiren(params)) {
				if (params.m_pVehicle->GetStatus() == STATUS_ABANDONED)
					return true;
				if (params.m_pVehicle->m_nCarHornTimer > 0 && params.m_nIndex != MI_FIRETRUCK - 130 &&
					params.m_nIndex != MI_MRWHOOP - 130) {
					m_sQueueSample.m_nSampleIndex = SFX_SIREN_FAST;
					if (params.m_nIndex == MI_FBICAR - 130)
						m_sQueueSample.m_nFrequency = 12668;
					else
						m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SIREN_FAST);
					m_sQueueSample.m_nCounter = 60;
				} else {
					m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nSirenOrAlarmSample;
					m_sQueueSample.m_nFrequency = aVehicleSettings[params.m_nIndex].m_nSirenOrAlarmFrequency;
				}
			} else {
				m_sQueueSample.m_nSampleIndex = aVehicleSettings[params.m_nIndex].m_nHornSample;
				m_sQueueSample.m_nFrequency = aVehicleSettings[params.m_nIndex].m_nHornFrequency;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_MaxDistance = 110.0f;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::UsesReverseWarning(uint32 model)
{
	switch (model) {
	case MI_LINERUN - 130:
	case MI_FIRETRUCK - 130:
	case MI_TRASH - 130:
	case MI_BUS - 130:
	case MI_COACH - 130:
	case MI_FLATBED - 130: return true;
	default: return false;
	}
}

bool
cAudioManager::ProcessVehicleReverseWarning(cVehicleParams &params)
{
	if (params.m_fDistance < 50.0f * 50.0f) {
		if (params.m_pVehicle->bEngineOn && params.m_pVehicle->m_fGasPedal < 0.0f) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume =
				ComputeVolume(params.m_pVehicle->bIsDrowning ? 15 : 60, 50.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 12;
				m_sQueueSample.m_nSampleIndex = SFX_REVERSE_WARNING;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 2;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_REVERSE_WARNING) +
					(100 * m_sQueueSample.m_nEntityIndex & 1023);
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_fSpeedMultiplier = 3.0f;
				m_sQueueSample.m_MaxDistance = 50.0f;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nFramesToPlay = 3;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessVehicleDoors(cVehicleParams &params)
{
	if (params.m_fDistance < 40.0f * 40.0f) {
		CAutomobile *automobile = (CAutomobile *)params.m_pVehicle;
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		for (uint8 i = 0; i < 6; i++) {
			if ((uint8)automobile->Damage.GetDoorStatus(i) == DOOR_STATUS_SWINGING) {
				if (DoorFree(automobile->Doors[i])) {
					float velocity = Abs(automobile->Doors[i].m_fAngVel);
					if (velocity > 0.0035f) {
						if (velocity > 0.3f)
							velocity = 0.3f;
						uint8 vol = velocity * (100.0f / 0.3f);
						m_sQueueSample.m_nVolume = ComputeVolume(vol, 40.0f, m_sQueueSample.m_fDistance);
						if (m_sQueueSample.m_nVolume > 0) {
							m_sQueueSample.m_nCounter = i + 6;
							m_sQueueSample.m_nSampleIndex = m_anRandomTable[1] % 6 + SFX_COL_CAR_PANEL_1;
							m_sQueueSample.m_nFrequency =
								SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex) +
								RandomDisplacement(1000);
							m_sQueueSample.m_nBankIndex = SFX_BANK_0;
							m_sQueueSample.m_MaxDistance = 40.0f;
							m_sQueueSample.m_nPriority = 10;
							m_sQueueSample.m_bIs2D = FALSE;
							m_sQueueSample.m_fSpeedMultiplier = 1.0f;
							m_sQueueSample.m_nLoopCount = 1;
							m_sQueueSample.m_bStatic = TRUE;
							m_sQueueSample.m_bReflections = TRUE;
							AudioManager.AddSampleToRequestedQueue();
						}
					}
				}
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessAirBrakes(cVehicleParams &params)
{
	if (params.m_fDistance < 30.0f * 30.0f) {
		CAutomobile *automobile = (CAutomobile *)params.m_pVehicle;
		if (automobile->bEngineOn &&
			((automobile->m_fVelocityChangeForAudio >= 0.025f && params.m_fVelocityChange < 0.025f) ||
				(automobile->m_fVelocityChangeForAudio <= -0.025f && params.m_fVelocityChange > -0.025f))) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			uint8 rand = m_anRandomTable[0] % 10 + 70;
			m_sQueueSample.m_nVolume = ComputeVolume(rand, 30.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nCounter = 13;
				m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_AIR_BRAKES);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency / 16);
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nPriority = 10;
				m_sQueueSample.m_nLoopCount = 1;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_MaxDistance = 30.0f;
				m_sQueueSample.m_bStatic = TRUE;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::HasAirBrakes(uint32 model)
{
	switch (model) {
	case MI_LINERUN - 130:
	case MI_FIRETRUCK - 130:
	case MI_TRASH - 130:
	case MI_BUS - 130:
	case MI_BARRACKS - 130:
	case MI_COACH - 130:
	case MI_FLATBED - 130: return true;
	default: return false;
	}
}

bool
cAudioManager::ProcessEngineDamage(cVehicleParams &params)
{
	uint8 vol;
	if (params.m_fDistance < 30.0f * 30.0f) {
		if (MODEL(params.m_pVehicle) == MI_CADDY)
			return true;
		if (params.m_pVehicle->GetStatus() == STATUS_WRECKED)
			return true;
		float health = params.m_pVehicle->m_fHealth;
		if (health >= 390.0f)
			return true;
		if (health < 250.0f) {
			m_sQueueSample.m_nSampleIndex = SFX_CAR_ON_FIRE;
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_ON_FIRE);
			vol = 60;
		} else {
			vol = 30;
			m_sQueueSample.m_nSampleIndex = SFX_PALM_TREE_LO;
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_nFrequency = 27000;
		}
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		if (params.m_pVehicle->bIsDrowning)
			vol >>= 2;
		m_sQueueSample.m_nVolume = ComputeVolume(vol, 30.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 28;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessCarBombTick(cVehicleParams &params)
{
	uint32 bombType;
	if (params.m_fDistance < 40.0f * 40.0f) {
		if (params.m_pVehicle->bEngineOn) {
			switch (params.m_VehicleType) {
			case VEHICLE_TYPE_CAR: bombType = ((CAutomobile *)params.m_pVehicle)->m_bombType; break;
			case VEHICLE_TYPE_BIKE: bombType = ((CBike *)params.m_pVehicle)->m_bombType; break;
			default:
				debug("\n * AUDIOLOG:  ProcessCarBombTick()  Unsupported vehicle type %d * \n", params.m_VehicleType);
				return true;
			}
			if (bombType == CARBOMB_TIMEDACTIVE) {
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				m_sQueueSample.m_nVolume = ComputeVolume(60, 40.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 35;
					m_sQueueSample.m_nSampleIndex = SFX_COUNTDOWN;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 0;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_COUNTDOWN);
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_MaxDistance = 40.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 3;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

// The volume lives in memory in ProcessVehicleOneShots, so the original limits it through a reference
static inline float
LimitVolume(float limit, const uint8 &vol)
{
	float v = vol;
	return MinOp(limit, v);
} // min.s; with ?: the operands are swapped

#define EVENT m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_awAudioEvent[i]
#define EVENTVOL m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_afVolume[i]
void
cAudioManager::ProcessVehicleOneShots(cVehicleParams &params)
{
	cPedParams pedParams;
	static uint8 WaveIndex = 41; // 3D4914
	static uint8 GunIndex = 53;
	static uint32 WaterFallFrame = 0; // 3D4918
	static uint8 HeliIndex = 0; // 3D491C
	static uint8 JumpIndex = 82;
	static uint8 TyreIndex = 91;
	static uint8 SplatterIndex = 0;
	float maxDist, eventRelVol, eventVol;
	bool bLoop, stereo;
	uint8 vol;
	for (uint16 i = 0; i < m_asAudioEntities[m_sQueueSample.m_nEntityIndex].m_AudioEvents; i++) {
		stereo = false;
		m_sQueueSample.m_bReflections = FALSE;
		bLoop = false;
		switch (EVENT) {
		case SOUND_HELI_BLADE: {
			float bladeVol = ((CAutomobile *)params.m_pVehicle)->m_aWheelSpeed[1] * 50.0f / 11.0f;
			if (bladeVol < 0.2f || bladeVol == 1.0f)
				continue;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			maxDist = 35.0f * 35.0f;
			vol = (1.0f - bladeVol) * 70.0f;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_HELI_ROT;
			m_sQueueSample.m_nCounter = HeliIndex + 89;
			if (HeliIndex == 1)
				HeliIndex = 0;
			else
				HeliIndex++;
			m_sQueueSample.m_nFrequency = (uint32)(bladeVol * 8000.0f) + 16000;
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		}
		case SOUND_CAR_WINDSHIELD_CRACK:
			vol = m_anRandomTable[1] % 30 + 80;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_GLASS_CRACK;
			maxDist = 40.0f * 40.0f;
			m_sQueueSample.m_nCounter = 68;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_GLASS_CRACK);
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_MaxDistance = 40.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		case 203:
			vol = 120;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_HORN_TRUCK;
			maxDist = 120.0f * 120.0f;
			m_sQueueSample.m_nCounter = 72;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_nFrequency = 18000;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_MaxDistance = 120.0f;
			break;
		case SOUND_CAR_DOOR_OPEN_BONNET:
		case SOUND_CAR_DOOR_OPEN_BUMPER:
		case SOUND_CAR_DOOR_OPEN_FRONT_LEFT:
		case SOUND_CAR_DOOR_OPEN_FRONT_RIGHT:
		case SOUND_CAR_DOOR_OPEN_BACK_LEFT:
		case SOUND_CAR_DOOR_OPEN_BACK_RIGHT:
			vol = m_anRandomTable[1] % 10 + 117;
			maxDist = 50.0f * 50.0f;
			switch (aVehicleSettings[params.m_nIndex].m_bDoorType) {
			case 0: m_sQueueSample.m_nSampleIndex = SFX_OLD_CAR_DOOR_OPEN; break;
			case 2: m_sQueueSample.m_nSampleIndex = SFX_TRUCK_DOOR_OPEN; break;
			case 3: m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES; break;
			default: m_sQueueSample.m_nSampleIndex = SFX_NEW_CAR_DOOR_OPEN; break;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = EVENT + 10;
			if (params.m_pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI)
				m_sQueueSample.m_nFrequency = 23459;
			else
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_MaxDistance = 50.0f;
			m_sQueueSample.m_bReflections = TRUE;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		case SOUND_CAR_DOOR_CLOSE_BONNET:
		case SOUND_CAR_DOOR_CLOSE_BUMPER:
		case SOUND_CAR_DOOR_CLOSE_FRONT_LEFT:
		case SOUND_CAR_DOOR_CLOSE_FRONT_RIGHT:
		case SOUND_CAR_DOOR_CLOSE_BACK_LEFT:
		case SOUND_CAR_DOOR_CLOSE_BACK_RIGHT:
			vol = m_anRandomTable[2] % 5 + 122;
			maxDist = 50.0f * 50.0f;
			switch (aVehicleSettings[params.m_nIndex].m_bDoorType) {
			case 0: m_sQueueSample.m_nSampleIndex = SFX_OLD_CAR_DOOR_CLOSE; break;
			case 2: m_sQueueSample.m_nSampleIndex = SFX_TRUCK_DOOR_CLOSE; break;
			case 3: m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES; break;
			default: m_sQueueSample.m_nSampleIndex = SFX_NEW_CAR_DOOR_CLOSE; break;
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = EVENT + 22;
			if (params.m_pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_HELI)
				m_sQueueSample.m_nFrequency = 28062;
			else
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_MaxDistance = 50.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_CAR_ENGINE_START:
			if (params.m_pVehicle->GetVehicleAppearance() != VEHICLE_APPEARANCE_CAR)
				continue;
			if (MODEL(params.m_pVehicle) == MI_CADDY)
				continue;
			vol = 60;
			m_sQueueSample.m_nSampleIndex = SFX_CAR_STARTER;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 33;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_CAR_STARTER);
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			maxDist = 30.0f * 30.0f;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_MaxDistance = 30.0f;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_WEAPON_HIT_VEHICLE:
			m_sQueueSample.m_nSampleIndex =
				m_anRandomTable[m_sQueueSample.m_nEntityIndex % (int32)ARRAY_SIZE(m_anRandomTable)] % 6 +
				SFX_BULLET_CAR_1;
			m_sQueueSample.m_nCounter = 34;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(m_sQueueSample.m_nSampleIndex);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 5);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_nPriority = 7;
			m_sQueueSample.m_MaxDistance = 40.0f;
			maxDist = 40.0f * 40.0f;
			vol = m_anRandomTable[3] % 20 + 90;
			break;
		case SOUND_BOMB_TIMED_ACTIVATED:
		case SOUND_91:
		case SOUND_BOMB_ONIGNITION_ACTIVATED:
		case SOUND_BOMB_TICK:
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_ARM_BOMB;
			maxDist = 50.0f * 50.0f;
			m_sQueueSample.m_nCounter = 36;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_ARM_BOMB);
			m_sQueueSample.m_nPriority = 0;
			m_sQueueSample.m_MaxDistance = 50.0f;
			m_sQueueSample.m_bReflections = TRUE;
			vol = 50;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		case SOUND_CAR_LIGHT_BREAK:
			m_sQueueSample.m_nCounter = 37;
			m_sQueueSample.m_nSampleIndex = SFX_GLASS_SHARD_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = 9 * SampleManager.GetSampleBaseFrequency(SFX_GLASS_SHARD_1) / 10;
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 3);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_nPriority = 5;
			maxDist = 30.0f * 30.0f;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = m_anRandomTable[4] % 10 + 30;
			break;
		case SOUND_PLANE_ON_GROUND:
			maxDist = 180.0f * 180.0f;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_LAND_WHEELS;
			m_sQueueSample.m_nCounter = 81;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_JUMBO_LAND_WHEELS);
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 180.0f;
			vol = m_anRandomTable[4] % 25 + 75;
			break;
		case SOUND_CAR_JERK:
			m_sQueueSample.m_nSampleIndex = SFX_SHAG_SUSPENSION;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 87;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SHAG_SUSPENSION);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 3);
			maxDist = 35.0f * 35.0f;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_nPriority = 5;
			vol = m_anRandomTable[1] % 15 + 55;
			break;
		case SOUND_CAR_HYDRAULIC_1:
		case SOUND_CAR_HYDRAULIC_2:
			if (EVENT == SOUND_CAR_HYDRAULIC_1)
				m_sQueueSample.m_nFrequency = 15600;
			else
				m_sQueueSample.m_nFrequency = 13118;
			m_sQueueSample.m_nSampleIndex = SFX_SUSPENSION_FAST_MOVE;
			m_sQueueSample.m_nCounter = 51;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			maxDist = 35.0f * 35.0f;
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 3);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_nPriority = 5;
			vol = m_anRandomTable[0] % 15 + 55;
			break;
		case SOUND_CAR_HYDRAULIC_3:
			maxDist = 35.0f * 35.0f;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_SUSPENSION_SLOW_MOVE_LOOP;
			m_sQueueSample.m_nCounter = 86;
			bLoop = true;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_SUSPENSION_FAST_MOVE);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_MaxDistance = 35.0f;
			m_sQueueSample.m_nFramesToPlay = 7;
			vol = m_anRandomTable[0] % 15 + 55;
			break;
		case SOUND_WATER_FALL:
			if (m_FrameCounter <= WaterFallFrame)
				continue;
			maxDist = 40.0f * 40.0f;
			WaterFallFrame = m_FrameCounter + 6;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_SPLASH_1;
			m_sQueueSample.m_nCounter = 15;
			m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 16000;
			m_sQueueSample.m_MaxDistance = 40.0f;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			vol = m_anRandomTable[4] % 20 + 90;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_CAR_BOMB_TICK:
			m_sQueueSample.m_nSampleIndex = SFX_BOMB_BEEP;
			m_sQueueSample.m_nCounter = 80;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BOMB_BEEP);
			m_sQueueSample.m_nPriority = 3;
			m_sQueueSample.m_MaxDistance = 30.0f;
			vol = 60;
			m_sQueueSample.m_bReflections = TRUE;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			maxDist = 30.0f * 30.0f;
			break;
		case SOUND_CAR_SPLASH:
			if (EVENTVOL > 150.0f) {
			} else
				continue;
			if (EVENTVOL > 800.0f)
				EVENTVOL = 800.0f;
			eventRelVol = (EVENTVOL - 150.0f) / 650.0f;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = (m_anRandomTable[0] & 1) + SFX_BOAT_SPLASH_1;
			m_sQueueSample.m_nCounter = WaveIndex++;
			if (WaveIndex > 46)
				WaveIndex = 41;
			m_sQueueSample.m_nFrequency = (uint32)(eventRelVol * 7000.0f) + 6000;
			vol = eventRelVol * 35.0f;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 60.0f;
			maxDist = 60.0f * 60.0f;
			break;
		case SOUND_CAR_JUMP:
		case SOUND_CAR_JUMP_2: {
			maxDist = 25.0f * 25.0f;
			if (EVENT == SOUND_CAR_JUMP_2) {
				m_sQueueSample.m_nSampleIndex = SFX_TYRE_BURST_B;
				vol = (int32)(60.0f * EVENTVOL) * 2;
				vol = LimitVolume(50.0f, vol);
			} else {
				m_sQueueSample.m_nSampleIndex = SFX_TYRE_BUMP;
				vol = (int32)(100.0f * EVENTVOL) * 4;
				vol = LimitVolume(40.0f, vol);
			}
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = JumpIndex++;
			if (JumpIndex > 85)
				JumpIndex = 82;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TYRE_BUMP);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			if (params.m_VehicleType == VEHICLE_TYPE_BIKE)
				m_sQueueSample.m_nFrequency *= 2;
			m_sQueueSample.m_nPriority = 6;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			m_sQueueSample.m_MaxDistance = 25.0f;
			break;
		}
		case SOUND_CAR_TYRE_POP:
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nSampleIndex = SFX_TYRE_BURST;
			m_sQueueSample.m_nCounter = TyreIndex++;
			if (TyreIndex > 94)
				TyreIndex = 91;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TYRE_BURST);
			m_sQueueSample.m_nFrequency += RandomDisplacement(2000);
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			m_sQueueSample.m_MaxDistance = 45.0f;
			m_sQueueSample.m_nPriority = 2;
			maxDist = 45.0f * 45.0f;
			vol = m_anRandomTable[4] % 10 + 117;
			break;
		case SOUND_WEAPON_SHOT_FIRED:
			switch (MODEL(params.m_pVehicle)) {
			case MI_CHOPPER:
			case MI_HUNTER:
			case MI_MAVERICK:
			case MI_VCNMAV: {
				if (MODEL(params.m_pVehicle) != MI_HUNTER || CPad::GetPad(0)->GetHandBrake() ||
					FindVehicleOfPlayer() != params.m_pVehicle) {
					m_sQueueSample.m_nSampleIndex = SFX_M60_LEFT;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				} else {
					m_sQueueSample.m_nSampleIndex = SFX_ROCKET_LEFT;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				}
				vol = 127;
				maxDist = 120.0f * 120.0f;
				m_sQueueSample.m_nCounter = GunIndex++;
				if (GunIndex > 58)
					GunIndex = 53;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_M60_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
				m_sQueueSample.m_MaxDistance = 120.0f;
				m_sQueueSample.m_nPriority = 2;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				m_sQueueSample.m_bReflections = TRUE;
				stereo = true;
				break;
			}
			default:
				vol = m_anRandomTable[2] % 15 + 65;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nSampleIndex = SFX_UZI_LEFT;
				maxDist = 120.0f * 120.0f;
				m_sQueueSample.m_nCounter = GunIndex++;
				if (GunIndex > 58)
					GunIndex = 53;
				m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_UZI_LEFT);
				m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_MaxDistance = 120.0f;
				m_sQueueSample.m_bReflections = TRUE;
				m_sQueueSample.m_fSpeedMultiplier = 0.0f;
				break;
			}
			break;
		case SOUND_TRAIN_DOOR_CLOSE:
		case SOUND_TRAIN_DOOR_OPEN:
			m_sQueueSample.m_nCounter = 59;
			m_sQueueSample.m_nSampleIndex = SFX_AIR_BRAKES;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = RandomDisplacement(1000) + 11025;
			maxDist = 35.0f * 35.0f;
			m_sQueueSample.m_nPriority = 5;
			m_sQueueSample.m_fSpeedMultiplier = 5.0f;
			m_sQueueSample.m_MaxDistance = 35.0f;
			vol = m_anRandomTable[1] % 20 + 70;
			break;
		case SOUND_SPLATTER:
			m_sQueueSample.m_nSampleIndex = SplatterIndex + SFX_PED_CRUNCH_1;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nCounter = 48;
			m_sQueueSample.m_nFrequency = RandomDisplacement(6000) + 16000;
			maxDist = 40.0f * 40.0f;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_MaxDistance = 40.0f;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			vol = m_anRandomTable[4] % 20 + 55;
			SplatterIndex = (SplatterIndex + 1) & 1;
			m_sQueueSample.m_bReflections = TRUE;
			break;
		case SOUND_CAR_PED_COLLISION: {
			eventVol = Min(20.0f, EVENTVOL);
			eventVol /= 20.0f;
			uint8 v = eventVol * 127.0f;
			vol = Min(127, 3 * v >> 1);
			if (vol == 0)
				continue;
			m_sQueueSample.m_nCounter = 50;
			m_sQueueSample.m_nSampleIndex = SFX_FIGHT_1;
			maxDist = 40.0f * 40.0f;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_FIGHT_1);
			m_sQueueSample.m_nFrequency += RandomDisplacement(m_sQueueSample.m_nFrequency >> 4);
			m_sQueueSample.m_MaxDistance = 40.0f;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_fSpeedMultiplier = 0.0f;
			break;
		}
		case SOUND_PED_HELI_PLAYER_FOUND:
			pedParams.m_bDistanceCalculated = params.m_bDistanceCalculated;
			pedParams.m_fDistance = params.m_fDistance;
			SetupPedComments(pedParams, SOUND_PED_HELI_PLAYER_FOUND);
			continue;
		case SOUND_PED_VCPA_PLAYER_FOUND:
			pedParams.m_bDistanceCalculated = params.m_bDistanceCalculated;
			pedParams.m_fDistance = params.m_fDistance;
			SetupPedComments(pedParams, SOUND_PED_VCPA_PLAYER_FOUND);
			continue;
		case SOUND_CAR_TANK_TURRET_ROTATE: {
			float turretVol = EVENTVOL;
			if (turretVol > 0.0384f)
				turretVol = 0.0384f;
			m_sQueueSample.m_nSampleIndex = SFX_TANK_TURRET;
			m_sQueueSample.m_nCounter = 79;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			float relVol = turretVol * 26.041666f;
			m_sQueueSample.m_nFrequency = (uint32)(relVol * 3000.0f) + 9000;
			bLoop = true;
			m_sQueueSample.m_nPriority = 2;
			m_sQueueSample.m_fSpeedMultiplier = 2.0f;
			maxDist = 40.0f * 40.0f;
			vol = (int32)(relVol * 37.0f) + 90;
			m_sQueueSample.m_nFramesToPlay = 3;
			m_sQueueSample.m_MaxDistance = 40.0f;
			break;
		}
		default: continue;
		}
		if (params.m_fDistance < maxDist) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(vol, m_sQueueSample.m_MaxDistance, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				if (bLoop) {
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_bStatic = FALSE;
				} else {
					m_sQueueSample.m_nLoopCount = 1;
					m_sQueueSample.m_bStatic = TRUE;
				}
				if (stereo) {
					if (m_sQueueSample.m_fDistance < 0.2f * m_sQueueSample.m_MaxDistance) {
						m_sQueueSample.m_nPan = 0;
						m_sQueueSample.m_bIs2D = TRUE;
					} else {
						stereo = false;
						m_sQueueSample.m_bIs2D = FALSE;
					}
				} else
					m_sQueueSample.m_bIs2D = FALSE;
				AudioManager.AddSampleToRequestedQueue();
				if (stereo) {
					m_sQueueSample.m_nPan = 127;
					m_sQueueSample.m_nSampleIndex++;
					m_sQueueSample.m_nCounter = GunIndex++;
					if (GunIndex > 58)
						GunIndex = 53;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
	}
}

bool
cAudioManager::ProcessTrainNoise(cVehicleParams &params)
{
	if (params.m_fDistance < 140.0f * 140.0f) {
		if (params.m_fVelocityChange > 0.0f) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			CTrain *train = (CTrain *)params.m_pVehicle;
			float speedMultipler = Min(1.0f, train->m_fSpeed * 4.901961f);
			if (train->m_fWagonPosition == 0.0f) {
				uint8 vol = speedMultipler * 70.0f;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 140.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 32;
					m_sQueueSample.m_nSampleIndex = SFX_TRAIN_LOOP;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 2;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_TRAIN_LOOP);
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 3.0f;
					m_sQueueSample.m_MaxDistance = 140.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 3;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessFerryNoise(cVehicleParams &params)
{
	if (((CFerry *)params.m_pVehicle)->IsDocked())
		return false;
	if (params.m_fDistance < 70.0f * 70.0f) {
		if (params.m_fVelocityChange > 0.0f) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			if (params.m_fDistance < 70.0f * 70.0f) {
				float multiplier = (70.0f * 70.0f - params.m_fDistance) / (70.0f * 70.0f);
				m_sQueueSample.m_nVolume = multiplier * 30.0f;
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_WATER_LOOP;
					m_sQueueSample.m_nCounter = 33;
					m_sQueueSample.m_nPriority = 5;
					m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_BOAT_WATER_LOOP) +
						100 * m_sQueueSample.m_nEntityIndex % 987;
					m_sQueueSample.m_fSpeedMultiplier = 6.0f;
					m_sQueueSample.m_MaxDistance = 70.0f;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 3;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
					m_sQueueSample.m_nFrequency = 12000;
					m_sQueueSample.m_bReflections = FALSE;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_nCounter = 40;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_V12_LOOP;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_MaxDistance = 160.0f;
					m_sQueueSample.m_nFramesToPlay = 7;
					m_sQueueSample.m_nVolume = multiplier * 45.0f;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessBoatEngine(cVehicleParams &params)
{
	uint32 baseFreq;
	float padRelativeAccelerate, freqModificator, volModificator;
	uint8 baseVol;
	bool isV12 = false, isPlayerVeh;
	static uint32 LastFreq = 2000; // 3D4920
	static uint8 LastVol = 0; // 3D4924
	if (params.m_fDistance < 160.0f * 160.0f) {
		if (params.m_pVehicle->GetStatus() == STATUS_WRECKED)
			return true;
		uint32 modelIndex = params.m_pVehicle->GetModelIndex();
		switch (modelIndex) {
		case MI_TROPIC:
		case -990:
			freqModificator = 463.0f;
			baseFreq = 1782;
			volModificator = 27.0f;
			baseVol = 100;
			break;
		case -988:
			baseFreq = 1888;
			freqModificator = 490.0f;
			volModificator = 27.0f;
			baseVol = 100;
			break;
		case MI_REEFER:
			baseFreq = 3775;
			freqModificator = 715.0f;
			baseVol = 0;
			volModificator = 127.0f;
			break;
		case MI_SPEEDER:
		case MI_PREDATOR:
		case -991:
		case -989:
		case -987:
		case -974:
			baseFreq = 9000;
			freqModificator = 6000.0f;
			volModificator = 27.0f;
			isV12 = true;
			baseVol = 100;
			break;
		default: return true;
		}
		CBoat *boat = (CBoat *)params.m_pVehicle;
		if (FindPlayerVehicle() == params.m_pVehicle) {
			int32 accelerateState = Pads[0].GetAccelerate(), brakeState = Pads[0].GetBrake();
			padRelativeAccelerate =
				(int16)((int16)accelerateState > (int16)brakeState ? accelerateState : brakeState) / 255.0f;
			isPlayerVeh = true;
		} else {
			isPlayerVeh = false;
			padRelativeAccelerate = Max(Abs(boat->m_fGasPedal), Abs(boat->m_fBrakePedal));
		}
		uint32 freq = baseFreq + (uint32)(padRelativeAccelerate * freqModificator);
		int32 vol = baseVol + (uint8)(padRelativeAccelerate * volModificator);
		if (!boat->bPropellerInWater)
			freq = 9 * freq >> 3;
		if (isPlayerVeh) {
			if (freq > LastFreq) {
				if (isV12)
					freq = Min(freq, LastFreq + 100);
				else
					freq = Min(freq, LastFreq + 15);
			} else {
				if (isV12)
					freq = Max(freq, LastFreq - 100);
				else
					freq = Max(freq, LastFreq - 15);
			}
			if (vol > LastVol)
				vol = Min(vol, LastVol + 3);
			else
				vol = Max(vol, LastVol - 3);
		}
		if (vol > 0 &&
			(isPlayerVeh || boat->AreThereAnyPassengers() || (boat->pDriver && boat->pDriver->bIsVisible != false))) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(vol, 160.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0) {
				m_sQueueSample.m_nVolume += 50;
				if (m_sQueueSample.m_nVolume > MAX_VOLUME)
					m_sQueueSample.m_nVolume = MAX_VOLUME;
				m_sQueueSample.m_nFrequency = freq;
				m_sQueueSample.m_nCounter = 40;
				if (isV12)
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_V12_LOOP;
				else
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_CRUISER_LOOP;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_MaxDistance = 160.0f;
				m_sQueueSample.m_nFramesToPlay = 7;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		if (modelIndex == MI_REEFER) {
			CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
			m_sQueueSample.m_nVolume = ComputeVolume(80, 160.0f, m_sQueueSample.m_fDistance);
			if (m_sQueueSample.m_nVolume > 0 && (isPlayerVeh || boat->AreThereAnyPassengers() || boat->pDriver)) {
				m_sQueueSample.m_nFrequency = 6000;
				m_sQueueSample.m_nCounter = 39;
				m_sQueueSample.m_nSampleIndex = SFX_FISHING_BOAT_IDLE;
				m_sQueueSample.m_nFrequency += (m_sQueueSample.m_nEntityIndex * 65536) % 1000;
				m_sQueueSample.m_nBankIndex = SFX_BANK_0;
				m_sQueueSample.m_nPriority = 3;
				m_sQueueSample.m_bIs2D = FALSE;
				m_sQueueSample.m_fSpeedMultiplier = 2.0f;
				m_sQueueSample.m_MaxDistance = 160.0f;
				m_sQueueSample.m_nFramesToPlay = 7;
				m_sQueueSample.m_nLoopCount = 0;
				m_sQueueSample.m_bStatic = FALSE;
				m_sQueueSample.m_bReflections = FALSE;
				AudioManager.AddSampleToRequestedQueue();
			}
		}
		if (isPlayerVeh) {
			LastVol = vol;
			LastFreq = freq;
		}
		return true;
	}
	return false;
}

bool
cAudioManager::ProcessBoatMovingOverWater(cVehicleParams &params)
{
	if (params.m_fDistance < 50.0f * 50.0f) {
		CBoat *boat = (CBoat *)params.m_pVehicle;
		float velocityChange = Abs(params.m_fVelocityChange);
		if (velocityChange > 0.0005f && boat->bBoatInWater) {
			{
				float multiplier = (Min(0.75f, velocityChange) - 0.0005f) * 1.3342229f;
				CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
				uint8 vol = multiplier * 30.0f;
				m_sQueueSample.m_nVolume = ComputeVolume(vol, 50.0f, m_sQueueSample.m_fDistance);
				if (m_sQueueSample.m_nVolume > 0) {
					m_sQueueSample.m_nCounter = 38;
					m_sQueueSample.m_nSampleIndex = SFX_BOAT_WATER_LOOP;
					m_sQueueSample.m_nBankIndex = SFX_BANK_0;
					m_sQueueSample.m_bIs2D = FALSE;
					m_sQueueSample.m_nPriority = 3;
					m_sQueueSample.m_nFrequency = (uint32)(multiplier * 6050.0f) + 16000;
					m_sQueueSample.m_nLoopCount = 0;
					m_sQueueSample.m_fSpeedMultiplier = 2.0f;
					m_sQueueSample.m_MaxDistance = 50.0f;
					m_sQueueSample.m_bStatic = FALSE;
					m_sQueueSample.m_nFramesToPlay = 6;
					m_sQueueSample.m_bReflections = FALSE;
					AudioManager.AddSampleToRequestedQueue();
				}
			}
		}
		return true;
	}
	return false;
}

void
cAudioManager::ProcessPlane(cVehicleParams &params)
{
	switch (params.m_nIndex + 130) {
	case MI_AIRTRAIN: ProcessJumbo(params); break;
	case MI_DEADDODO: ProcessCesna(params); break;
	default: break;
	}
}

void
DoJumboVolOffset()
{
	if (!(AudioManager.m_FrameCounter % (AudioManager.m_anRandomTable[0] % 6 + 3)))
		gJumboVolOffsetPercentage = AudioManager.m_anRandomTable[1] % 60;
}

#define PLANE_POS(plane) (CPlane::mspInst->PlanePathPosition[(plane)->m_nPlaneId])
void
cAudioManager::ProcessJumbo(cVehicleParams &params)
{
	if (params.m_fDistance < 440.0f * 440.0f) {
		CalculateDistance(params.m_bDistanceCalculated, params.m_fDistance);
		CPlane *plane = (CPlane *)params.m_pVehicle;
		DoJumboVolOffset();
		float position = PLANE_POS(plane);
		if (position > CPlane::mspInst->TakeOffPoint) {
			if (position > CPlane::mspInst->TakeOffPoint + 300.0f) {
				if (position > CPlane::mspInst->LandingPoint - 350.0f) {
					if (position > CPlane::mspInst->LandingPoint) {
						if (plane->m_fSpeed > 0.103344f)
							ProcessJumboDecel(plane);
						else
							ProcessJumboTaxi();
					} else
						ProcessJumboLanding(plane);
				} else
					ProcessJumboFlying();
			} else
				ProcessJumboTakeOff(plane);
		} else if (plane->m_fSpeed > 0.103344f)
			ProcessJumboAccel(plane);
		else
			ProcessJumboTaxi();
	}
}

void
cAudioManager::ProcessJumboTaxi()
{
	if (SetupJumboFlySound(20))
		if (SetupJumboTaxiSound(75))
			SetupJumboWhineSound(18, 29500);
}

void
cAudioManager::ProcessJumboAccel(CPlane *plane)
{
	if (SetupJumboFlySound(20)) {
		float modificator = Min(1.0f, (plane->m_fSpeed - 0.103344f) * 1.6760077f);
		if (SetupJumboRumbleSound(127.0f * modificator) && SetupJumboTaxiSound((1.0f - modificator) * 75.0f)) {
			uint8 vol;
			uint32 engineFreq;
			if (modificator >= 0.2f) {
				vol = 127;
				modificator = 1.0f;
				engineFreq = 22050;
			} else {
				modificator *= 5.0f;
				vol = 127.0f * modificator;
				engineFreq = (uint32)(modificator * 6050.0f) + 16000;
			}
			SetupJumboEngineSound(vol, engineFreq);
			SetupJumboWhineSound(18, (uint32)(modificator * 14600.0f) + 29500);
		}
	}
}

void
cAudioManager::ProcessJumboTakeOff(CPlane *plane)
{
	float modificator = (PLANE_POS(plane) - CPlane::mspInst->TakeOffPoint) / 300.0f;
	float invModificator = 1.0f - modificator;
	if (SetupJumboFlySound((int32)(modificator * 107.0f) + 20))
		if (SetupJumboRumbleSound(invModificator * 127.0f))
			if (SetupJumboEngineSound(127, 22050))
				SetupJumboWhineSound(invModificator * 18.0f, 44100);
}

void
cAudioManager::ProcessJumboFlying()
{
	if (SetupJumboFlySound(127))
		SetupJumboEngineSound(63, 22050);
}

void
cAudioManager::ProcessJumboLanding(CPlane *plane)
{
	float modificator = (CPlane::mspInst->LandingPoint - PLANE_POS(plane)) / 350.0f;
	if (SetupJumboFlySound((int32)(modificator * 107.0f) + 20)) {
		if (SetupJumboTaxiSound((1.0f - modificator) * 75.0f)) {
			SetupJumboEngineSound(127, 22050);
			uint32 freq = (uint32)(modificator * 14600.0f) + 29500;
			SetupJumboWhineSound((1.0f - modificator) * 18.0f, freq);
		}
	}
}

void
cAudioManager::ProcessJumboDecel(CPlane *plane)
{
	if (SetupJumboFlySound(20) && SetupJumboTaxiSound(75)) {
		float modificator = Min(1.0f, (plane->m_fSpeed - 0.103344f) * 1.6760077f);
		SetupJumboEngineSound(127.0f * modificator, (uint32)(modificator * 6050.0f) + 16000);
		SetupJumboWhineSound(18, 29500);
	}
}

bool
cAudioManager::SetupJumboTaxiSound(uint8 vol)
{
	if (m_sQueueSample.m_fDistance < 180.0f) {
		float ratio = m_sQueueSample.m_fDistance / 180.0f;
		vol = (vol >> 1) + (int32)(ratio * (vol >> 1));
		if (ratio < 0.7f)
			vol -= vol * gJumboVolOffsetPercentage / 100;
		m_sQueueSample.m_nVolume = ComputeVolume(vol, 180.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 1;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_TAXI;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = GetJumboTaxiFreq();
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 180.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 4;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::SetupJumboWhineSound(uint8 emittingVol, uint32 freq)
{
	if (m_sQueueSample.m_fDistance < 170.0f) {
		m_sQueueSample.m_nVolume = ComputeVolume(emittingVol, 170.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 2;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_WHINE;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = freq;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 170.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 4;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::SetupJumboEngineSound(uint8 vol, uint32 freq)
{
	if (m_sQueueSample.m_fDistance < 180.0f) {
		uint8 emittingVol = vol - vol * gJumboVolOffsetPercentage / 100;
		m_sQueueSample.m_nVolume = ComputeVolume(emittingVol, 180.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 3;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_ENGINE;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = freq;
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 180.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 4;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::SetupJumboFlySound(uint8 emittingVol)
{
	if (m_sQueueSample.m_fDistance < 440.0f) {
		m_sQueueSample.m_nVolume = ComputeVolume(emittingVol, 440.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 0;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_DIST_FLY;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = FALSE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_JUMBO_DIST_FLY);
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 440.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 5;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

bool
cAudioManager::SetupJumboRumbleSound(uint8 emittingVol)
{
	if (m_sQueueSample.m_fDistance < 240.0f) {
		m_sQueueSample.m_nVolume = ComputeVolume(emittingVol, 240.0f, m_sQueueSample.m_fDistance);
		if (m_sQueueSample.m_nVolume > 0) {
			m_sQueueSample.m_nCounter = 5;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_RUMBLE;
			m_sQueueSample.m_nBankIndex = SFX_BANK_0;
			m_sQueueSample.m_bIs2D = TRUE;
			m_sQueueSample.m_nPriority = 1;
			m_sQueueSample.m_nFrequency = SampleManager.GetSampleBaseFrequency(SFX_JUMBO_RUMBLE);
			m_sQueueSample.m_nLoopCount = 0;
			m_sQueueSample.m_fSpeedMultiplier = 4.0f;
			m_sQueueSample.m_MaxDistance = 240.0f;
			m_sQueueSample.m_bStatic = FALSE;
			m_sQueueSample.m_nFramesToPlay = 12;
			m_sQueueSample.m_nPan = 0;
			m_sQueueSample.m_bReflections = FALSE;
			AudioManager.AddSampleToRequestedQueue();
			m_sQueueSample.m_nCounter = 6;
			m_sQueueSample.m_nSampleIndex = SFX_JUMBO_RUMBLE;
			m_sQueueSample.m_nFrequency += 200;
			m_sQueueSample.m_nPan = 127;
			AudioManager.AddSampleToRequestedQueue();
		}
		return true;
	}
	return false;
}

int32
cAudioManager::GetJumboTaxiFreq()
{
	float ratio = m_sQueueSample.m_fDistance / 180.0f;
	return (uint32)(ratio * 10950.0f) + 22050;
}
