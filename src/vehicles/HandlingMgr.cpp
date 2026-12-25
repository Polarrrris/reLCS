#include "handling.h"
#include "vehicle.h"

class CTempColModels { public: void Initialise(); };
CTempColModels *gpTempColModels = nil;

void cHandlingDataMgr::ConvertDataToWorldUnits(tHandlingData *handling)
{
	handling->Transmission.fEngineAcceleration *= 50.0f * 50.0f;
	handling->Transmission.fMaxVelocity /= 0.00555556f;
	handling->fBrakeDeceleration *= 50.0f * 50.0f;

	switch(handling->Transmission.nDriveType){
	case '4':
		handling->Transmission.fEngineAcceleration *= 4.0f;
		break;
	case 'F':
	case 'R':
	default:
		handling->Transmission.fEngineAcceleration *= 2.0f;
		break;
	}
	handling->fCollisionDamageMultiplier = handling->GetCollisionDamageMultiplier() * handling->GetMass() * (1.0f / 2000.0f);
}

void cHandlingDataMgr::ConvertDataToGameUnits(tHandlingData *handling)
{
	handling->Transmission.fEngineAcceleration *= 1.0f / (50.0f * 50.0f);
	handling->Transmission.fMaxVelocity *= 0.00555556f;
	handling->fBrakeDeceleration *= 1.0f / (50.0f * 50.0f);
	handling->fInvMass = 1.0f / handling->GetMass();
	handling->fBuoyancy = handling->GetMass() * 0.8f / handling->nPercentSubmerged;
	handling->fCollisionDamageMultiplier = handling->GetCollisionDamageMultiplier() * 2000.0f / handling->GetMass();

	float a = 0.0f;
	float b = 100.0f;
	float velocity = handling->Transmission.fMaxVelocity;
	while(a < b && velocity > 0.0f){
		velocity -= 0.01f;
		a = handling->Transmission.fEngineAcceleration * 0.16666669f;
		if(handling->fDragMult < 0.01f){
			float drag = handling->fDragMult * velocity * velocity;
			b = -velocity * (1.0f / (drag + 1.0f) - 1.0f);
		}else{
			float drag = velocity * velocity * 0.0005f;
			b = drag * handling->fDragMult;
		}
	}

	if(handling->nIdentifier == HANDLING_RCBANDIT){
		handling->Transmission.fMaxCruiseVelocity = handling->Transmission.fMaxVelocity;
		handling->Transmission.fMaxReverseVelocity = -handling->Transmission.fMaxVelocity;
	}else if(handling->nIdentifier >= HANDLING_BIKE && handling->nIdentifier <= HANDLING_LASTBIKE){
		handling->Transmission.fMaxCruiseVelocity = velocity;
		handling->Transmission.fMaxVelocity = velocity * 1.2f;
		handling->Transmission.fMaxReverseVelocity = -0.05f;
	}else{
		handling->Transmission.fMaxCruiseVelocity = velocity;
		handling->Transmission.fMaxVelocity = velocity * 1.2f;
		handling->Transmission.fMaxReverseVelocity = -0.2f;
	}

	switch(handling->Transmission.nDriveType){
	case '4':
		handling->Transmission.fEngineAcceleration /= 4.0f;
		break;
	case 'F':
	case 'R':
	default:
		handling->Transmission.fEngineAcceleration /= 2.0f;
		break;
	}
	handling->Transmission.InitGearRatios();
}

tFlyingHandlingData *cHandlingDataMgr::GetFlyingPointer(uint8 id)
{
	if(id >= HANDLING_FIRSTFLYING && id <= HANDLING_LASTFLYING)
		return &FlyingHandlingData[id - HANDLING_FIRSTFLYING];
	return &FlyingHandlingData[0];
}

tBoatHandlingData *cHandlingDataMgr::GetBoatPointer(uint8 id)
{
	if(id >= HANDLING_FIRSTBOAT && id <= HANDLING_LASTBOAT)
		return &BoatHandlingData[id - HANDLING_FIRSTBOAT];
	return &BoatHandlingData[0];
}

void cHandlingDataMgr::ModifyHandlingValue(CVehicle *vehicle, const tVehicleType &handlingId, const tField &field, const bool &increase)
{
	int32 dir = -1;
	float sign = -1.0f;
	if(increase){
		dir = 1;
		sign = 1.0f;
	}
	ConvertDataToWorldUnits(GetHandlingData(handlingId));

	switch(m_currentField){
	case FIELD_HANDLING_ID:
		if(dir > 0){
			if(m_currentHandling == NUMHANDLINGS - 1)
				m_currentHandling = 0;
			else
				m_currentHandling++;
		}else{
			if(m_currentHandling == 0)
				m_currentHandling = NUMHANDLINGS - 1;
			else
				m_currentHandling--;
		}
		break;
	case FIELD_MASS:
		if(GetHandlingData(handlingId)->GetMass() > 50.0f)
			HandlingData[handlingId].SetMass(HandlingData[handlingId].GetMass() + sign * 50.0f);
		else if(GetHandlingData(handlingId)->GetMass() > 5.0f)
			HandlingData[handlingId].SetMass(HandlingData[handlingId].GetMass() + sign * 5.0f);
		break;
	case FIELD_COM_X:
		HandlingData[handlingId].CentreOfMass.x += sign * 0.05f;
		goto recalculate;
	case FIELD_COM_Y:
		HandlingData[handlingId].CentreOfMass.y += sign * 0.05f;
		goto recalculate;
	case FIELD_COM_Z:
		HandlingData[handlingId].CentreOfMass.z += sign * 0.05f;
		goto recalculate;
	case FIELD_PERCENT_SUBMERGED:
		HandlingData[handlingId].nPercentSubmerged += dir * 5;
		break;
	case FIELD_25:
		if(vehicle->m_vehType == VEHICLE_TYPE_CAR)
			((CAutomobile*)vehicle)->Damage.m_fWheelDamageEffect += sign * 0.05f;
		break;
	case FIELD_TRACTION_MULTIPLIER:
		HandlingData[handlingId].SetTractionMultiplier(HandlingData[handlingId].GetTractionMultiplier() + sign * 0.01f);
		break;
	case FIELD_DRIVE_TYPE: {
		tHandlingData *handling = GetHandlingData(handlingId);
		switch(handling->Transmission.nDriveType){
		case '4': handling->Transmission.nDriveType = 'F'; break;
		case 'F': handling->Transmission.nDriveType = 'R'; break;
		case 'R': handling->Transmission.nDriveType = '4'; break;
		}
		break;
	}
	case FIELD_ENGINE_TYPE: {
		tHandlingData *handling = GetHandlingData(handlingId);
		switch(handling->Transmission.nEngineType){
		case 'P': handling->Transmission.nEngineType = 'D'; break;
		case 'E': handling->Transmission.nEngineType = 'P'; break;
		case 'D': handling->Transmission.nEngineType = 'E'; break;
		}
		break;
	}
	case FIELD_GEARS:
		HandlingData[handlingId].Transmission.nNumberOfGears += dir;
		if(HandlingData[handlingId].Transmission.nNumberOfGears > 5)
			HandlingData[handlingId].Transmission.nNumberOfGears = 5;
		if(HandlingData[handlingId].Transmission.nNumberOfGears == 0)
			HandlingData[handlingId].Transmission.nNumberOfGears = 1;
		break;
	case FIELD_ENGINE_ACCELERATION:
		HandlingData[handlingId].Transmission.fEngineAcceleration += sign;
		break;
	case FIELD_MAX_VELOCITY:
		HandlingData[handlingId].Transmission.fMaxVelocity += sign * 5.0f;
		break;
	case FIELD_BRAKE_DECELERATION:
		HandlingData[handlingId].fBrakeDeceleration += sign * 0.1f;
		break;
	case FIELD_BRAKE_BIAS:
		HandlingData[handlingId].fBrakeBias += sign * 0.05f;
		break;
	case FIELD_ABS:
		if(!HandlingData[handlingId].bABS)
			HandlingData[handlingId].bABS = true;
		else
			HandlingData[handlingId].bABS = false;
		break;
	case FIELD_STEERING_LOCK:
		HandlingData[handlingId].fSteeringLock += sign;
		break;
	case FIELD_TRACTION_LOSS:
		HandlingData[handlingId].fTractionLoss += sign * 0.02f;
		break;
	case FIELD_TRACTION_BIAS:
		HandlingData[handlingId].fTractionBias += sign * 0.02f;
		break;
	case FIELD_SUSPENSION_FORCE:
		HandlingData[handlingId].fSuspensionForceLevel += sign * 0.05f;
		break;
	case FIELD_SUSPENSION_DAMPING:
		HandlingData[handlingId].fSuspensionDampingLevel += sign * 0.01f;
		break;
	case FIELD_SEAT_OFFSET:
		HandlingData[handlingId].fSeatOffsetDistance += sign * 0.02f;
		break;
	case FIELD_SUSPENSION_UPPER:
		HandlingData[handlingId].fSuspensionUpperLimit += sign * 0.02f;
		if(vehicle->m_vehType == VEHICLE_TYPE_CAR)
			((CAutomobile*)vehicle)->SetupSuspensionLines();
		else if(vehicle->m_vehType == VEHICLE_TYPE_BIKE)
			((CBike*)vehicle)->SetupSuspensionLines();
		gpTempColModels->Initialise();
		break;
	case FIELD_SUSPENSION_LOWER:
		HandlingData[handlingId].fSuspensionLowerLimit += sign * 0.02f;
		if(vehicle->m_vehType == VEHICLE_TYPE_CAR)
			((CAutomobile*)vehicle)->SetupSuspensionLines();
		else if(vehicle->m_vehType == VEHICLE_TYPE_BIKE)
			((CBike*)vehicle)->SetupSuspensionLines();
	recalculate:
		gpTempColModels->Initialise();
		break;
	case FIELD_SUSPENSION_BIAS:
		HandlingData[handlingId].fSuspensionBias += sign * 0.05f;
		break;
	case FIELD_COLLISION_DAMAGE:
		HandlingData[handlingId].SetCollisionDamageMultiplier(HandlingData[handlingId].GetCollisionDamageMultiplier() + sign * 0.05f);
		break;
	}
	ConvertDataToGameUnits(GetHandlingData(handlingId));
}

float tHandlingData::GetMass() const { return fMass; }
float tHandlingData::GetTractionMultiplier() const { return fTractionMultiplier; }
float tHandlingData::GetTurnMass() const { return fTurnMass; }
float tHandlingData::GetCollisionDamageMultiplier() const { return fCollisionDamageMultiplier; }

// Data that is declared elsewhere; values from the original executable (pc/data.py)
cHandlingDataMgr *pmod_HandlingManager;	// 0x3D0238
