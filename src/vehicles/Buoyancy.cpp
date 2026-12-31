// cBuoyancy (0x2d53f0-0x2d6570)
#include "types.h"
#include "buoyancy.h"
#include "vehicle.h"
#include "collision.h"
#include "handling.h"
#include "modelinfo.h"
#include "timer.h"
#include "waterlevel.h"

cBuoyancy mod_Buoyancy;

static float fVolMultiplier = 1.0f;

// amount of volume in the 3x3 sectors of the bounding box, left to right, stern to bow
float fBoatVolumeDistribution[3][3] = { { 0.75f, 0.9f, 0.75f }, { 0.95f, 1.0f, 0.95f }, { 0.4f, 0.7f, 0.4f } };
float fBoatVolumeDistributionCat[3][3] = { { 0.9f, 0.3f, 0.9f }, { 1.0f, 0.5f, 1.0f }, { 0.95f, 0.4f, 0.95f } };
float fBoatVolumeDistributionSail[3][3] = { { 0.55f, 0.95f, 0.55f }, { 0.75f, 1.1f, 0.75f }, { 0.3f, 0.8f, 0.3f } };
float fBoatVolumeDistributionDinghy[3][3] = { { 0.65f, 0.85f, 0.65f }, { 0.85f, 1.1f, 0.85f },
	{ 0.65f, 0.95f, 0.65f } };
float fBoatVolumeDistributionSpeed[3][3] = { { 0.7f, 0.9f, 0.7f }, { 0.95f, 1.0f, 0.95f }, { 0.6f, 0.7f, 0.6f } };

bool
cBuoyancy::ProcessBuoyancy(CPhysical *phys, float buoyancy, CVector *point, CVector *impulse)
{
	m_numSteps = 2.0f;

	CVector pos = phys->GetPosition();
	if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &m_waterlevel, phys->bTouchingWater)) {
		m_matrix = phys->GetMatrix();
		PreCalcSetup(phys, buoyancy);
		SimpleCalcBuoyancy();
		float f = CalcBuoyancyForce(phys, point, impulse);
		if (m_isBoat)
			return true;
		return f != 0.0f;
	}
	return false;
}

void
cBuoyancy::PreCalcSetup(CPhysical *phys, float buoyancy)
{
	if (phys->IsVehicle() && ((CVehicle *)phys)->m_vehType == VEHICLE_TYPE_BOAT)
		m_isBoat = true;
	else
		m_isBoat = false;

	CColModel *colModel = phys->GetColModel();
	m_dimMin = colModel->boundingBox.min;
	m_dimMax = colModel->boundingBox.max;

	if (m_isBoat) {
		switch (phys->GetModelIndex()) {
		case MI_SPEEDER:
			m_dimMax.y *= 1.25f;
			m_dimMin.y *= 0.83f;
			break;
		case MI_SKIMMER:
			m_dimMin.y = -m_dimMax.y;
			m_dimMax.y *= 1.2f;
			break;
		case MI_RIO:
			m_dimMax.y *= 0.9f;
			m_dimMin.y *= 0.9f;
			m_dimMin.z -= 0.2f;
			m_dimMax.z += 0.25f;
			break;
		case MI_SQUALO:
			m_dimMax.y *= 0.9f;
			m_dimMin.y *= 0.9f;
			break;
		case MI_TROPIC:
			m_dimMax.y *= 1.3f;
			m_dimMin.y *= 0.82f;
			m_dimMin.z -= 0.2f;
			break;
		case MI_COASTG:
			m_dimMax.y *= 1.1f;
			m_dimMin.y *= 0.9f;
			m_dimMin.z -= 0.3f;
			break;
		case MI_DINGHY:
			m_dimMax.y *= 1.3f;
			m_dimMin.y *= 0.9f;
			m_dimMin.z -= 0.2f;
			break;
		case MI_MARQUIS:
			m_dimMax.y *= 1.1f;
			m_dimMin.y *= 0.9f;
			break;
		case MI_REEFER:
		case MI_JETMAX: m_dimMin.y *= 0.9f; break;
		case MI_PREDATOR:
		default:
			m_dimMax.y *= 1.05f;
			m_dimMin.y *= 0.9f;
			break;
		}
	}

	m_step.x = (m_dimMax.x - m_dimMin.x) / m_numSteps;
	m_step.y = (m_dimMax.y - m_dimMin.y) / m_numSteps;
	m_step.z = (m_dimMax.z - m_dimMin.z) / m_numSteps;

	if (m_step.z > m_step.x && m_step.z > m_step.y) {
		m_stepRatio.x = m_step.x / m_step.z;
		m_stepRatio.y = m_step.y / m_step.z;
		m_stepRatio.z = 1.0f;
	} else if (m_step.y > m_step.x && m_step.y > m_step.z) {
		m_stepRatio.x = m_step.x / m_step.y;
		m_stepRatio.y = 1.0f;
		m_stepRatio.z = m_step.z / m_step.y;
	} else {
		m_stepRatio.x = 1.0f;
		m_stepRatio.y = m_step.y / m_step.x;
		m_stepRatio.z = m_step.z / m_step.x;
	}

	m_haveVolume = false;
	m_numPartialVolumes = 1.0f;
	m_volumeUnderWater = 0.0f;
	m_impulsePoint = CVector(0.0f, 0.0f, 0.0f);
	m_position = phys->GetPosition();
	m_positionZ.x = 0.0f;
	m_positionZ.y = 0.0f;
	m_positionZ.z = m_position.z;
	m_buoyancy = buoyancy;
	m_waterlevel += m_waterLevelInc;
}

bool
cBuoyancy::CalcBuoyancyForce(CPhysical *phys, CVector *point, CVector *impulse)
{
	if (m_haveVolume) {
		*point = Multiply3x3(m_matrix, m_impulsePoint);
		impulse->x = 0.0f;
		impulse->y = 0.0f;
		impulse->z = m_volumeUnderWater * m_buoyancy * CTimer::GetTimeStep();
		return true;
	}
	return false;
}

void
cBuoyancy::FindWaterLevel(const CVector &zpos, CVector *waterLevel, tWaterLevel *waterPosition)
{
	*waterPosition = FLOATER_IN_WATER;
	// waterLevel is a local x,y point, m_position the global position of the floater, zpos its global z coordinate
	CVector xWaterLevel = Multiply3x3(m_matrix, *waterLevel);
	xWaterLevel.x += m_position.x;
	xWaterLevel.y += m_position.y;
	CWaterLevel::GetWaterLevel(xWaterLevel.x, xWaterLevel.y, m_position.z, &waterLevel->z, true);
	waterLevel->z -= xWaterLevel.z + zpos.z; // make local
	if (waterLevel->z > m_dimMax.z) {
		waterLevel->z = m_dimMax.z;
		*waterPosition = FLOATER_UNDER_WATER;
	} else if (waterLevel->z < m_dimMin.z) {
		waterLevel->z = m_dimMin.z;
		*waterPosition = FLOATER_ABOVE_WATER;
	}
}

void
cBuoyancy::FindWaterLevelNorm(const CVector &zpos, CVector *waterLevel, tWaterLevel *waterPosition, CVector *normal)
{
	*waterPosition = FLOATER_IN_WATER;
	// waterLevel is a local x,y point, m_position the global position of the floater, zpos its global z coordinate
	CVector xWaterLevel = Multiply3x3(m_matrix, *waterLevel);
	xWaterLevel.x += m_position.x;
	xWaterLevel.y += m_position.y;
	CWaterLevel::GetWaterLevel(xWaterLevel.x, xWaterLevel.y, m_position.z, &waterLevel->z, true);
	waterLevel->z -= xWaterLevel.z + zpos.z; // make local
	if (waterLevel->z >= m_dimMin.z)
		*normal = CWaterLevel::GetWaterNormal(xWaterLevel.x, xWaterLevel.y);
	if (waterLevel->z > m_dimMax.z) {
		waterLevel->z = m_dimMax.z;
		*waterPosition = FLOATER_UNDER_WATER;
	} else if (waterLevel->z < m_dimMin.z) {
		waterLevel->z = m_dimMin.z;
		*waterPosition = FLOATER_ABOVE_WATER;
	}
}

void
cBuoyancy::SimpleCalcBuoyancy()
{
	float x, y;
	tWaterLevel waterPosition;

	// the floater is divided into 3x3 parts; process and sum each of them
	for (x = m_dimMin.x; x <= m_dimMax.x; x += m_step.x) {
		for (y = m_dimMin.y; y <= m_dimMax.y; y += m_step.y) {
			CVector waterLevel(x, y, 0.0f);
			FindWaterLevel(m_positionZ, &waterLevel, &waterPosition);
			fVolMultiplier = 1.0f;
			if (waterPosition != FLOATER_ABOVE_WATER)
				SimpleSumBuoyancyData(waterLevel, waterPosition);
		}
	}
	m_volumeUnderWater /= SQR(m_numSteps + 1.0f) * (m_dimMax.z - m_dimMin.z);
}

float
cBuoyancy::SimpleSumBuoyancyData(CVector &waterLevel, tWaterLevel waterPosition)
{
	static float fThisVolume;
	static CVector AverageOfWaterLevel;
	static float fFraction;
	static float fRemainingSlice;

	float submerged = Abs(waterLevel.z - m_dimMin.z);
	// subtract the empty space from the submerged volume
	fThisVolume = submerged - (1.0f - fVolMultiplier);
	if (fThisVolume < 0.0f)
		return 0.0f;

	if (m_isBoat) {
		fThisVolume *= fVolMultiplier;
		fThisVolume = SQR(fThisVolume);
	}

	m_volumeUnderWater += fThisVolume;

	AverageOfWaterLevel.z = (waterLevel.z + m_dimMin.z) / 2.0f * m_stepRatio.z;
	AverageOfWaterLevel.x = waterLevel.x * m_stepRatio.x;
	AverageOfWaterLevel.y = waterLevel.y * m_stepRatio.y;
	if (m_flipAverage)
		AverageOfWaterLevel = -AverageOfWaterLevel;

	fFraction = 1.0f / m_numPartialVolumes;
	fRemainingSlice = 1.0f - fFraction;
	m_impulsePoint = m_impulsePoint * fRemainingSlice + AverageOfWaterLevel * fFraction * fThisVolume;
	m_haveVolume = true;
	m_numPartialVolumes += 1.0f;
	return fThisVolume;
}

bool
cBuoyancy::ProcessBuoyancyBoat(CVehicle *veh, float buoyancy, CVector *point, CVector *impulse, bool bNoTurnForce)
{
	m_numSteps = 2.0f;

	CVector pos = veh->GetPosition();
	if (CWaterLevel::GetWaterLevel(pos.x, pos.y, pos.z, &m_waterlevel, veh->bTouchingWater)) {
		m_matrix = veh->GetMatrix();
		PreCalcSetup(veh, buoyancy);

		tWaterLevel waterPosition;
		CVector waterLevel, waterNormal;

		// the floater is divided into 3x3 parts; process and sum each of them
		float volDiv = 1.0f / (SQR(m_numSteps + 1.0f) * (m_dimMax.z - m_dimMin.z));
		int16 ix = 0;
		for (float x = m_dimMin.x; x <= m_dimMax.x; x += m_step.x) {
			int16 iy = 0;
			for (float y = m_dimMin.y; y <= m_dimMax.y; y += m_step.y) {
				waterLevel.x = x;
				waterLevel.y = y;
				waterLevel.z = 0.0f;
				FindWaterLevelNorm(m_positionZ, &waterLevel, &waterPosition, &waterNormal);
				switch ((uint32)veh->GetModelIndex()) {
				case MI_RIO: fVolMultiplier = fBoatVolumeDistributionCat[iy][ix]; break;
				case MI_MARQUIS: fVolMultiplier = fBoatVolumeDistributionSail[iy][ix]; break;
				case MI_COASTG:
				case MI_DINGHY: fVolMultiplier = fBoatVolumeDistributionDinghy[iy][ix]; break;
				case MI_SQUALO:
				case MI_SPEEDER:
				case MI_JETMAX: fVolMultiplier = fBoatVolumeDistributionSpeed[iy][ix]; break;
				case MI_REEFER:
				case MI_PREDATOR:
				case MI_SKIMMER:
				default: fVolMultiplier = fBoatVolumeDistribution[iy][ix]; break;
				}
				if (waterPosition != FLOATER_ABOVE_WATER) {
					float upImpulse = volDiv * SimpleSumBuoyancyData(waterLevel, waterPosition);
					upImpulse = upImpulse * m_buoyancy * CTimer::GetTimeStep();
					CVector speed(x, y, 0.0f);
					speed = Multiply3x3(veh->GetMatrix(), speed);
					speed = veh->GetSpeed(speed);
					float damp = 1.0f - veh->pHandling->fSuspensionDampingLevel * DotProduct(speed, waterNormal);
					upImpulse *= Max(0.0f, damp);
					impulse->z += upImpulse;
					if (!bNoTurnForce)
						veh->ApplyTurnForce(upImpulse * waterNormal, Multiply3x3(m_matrix, waterLevel));
				}
				iy++;
			}
			ix++;
		}

		m_volumeUnderWater *= volDiv;
		*point = Multiply3x3(m_matrix, m_impulsePoint);
		if (m_isBoat)
			return true;
		return m_haveVolume;
	}
	return false;
}
