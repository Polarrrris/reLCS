// Boat.cpp: CBoat. Functions in address order (0x17CED0 ... 0x1837E0)
#include "illegalcopy.h"
#include "vehicle.h"
#include "handling.h"
#include "ped.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "pools.h"
#include "camera.h"
#include "weather.h"
#include "shadows.h"
#include "explosion.h"
#include "darkel.h"
#include "object.h"
#include "streaming.h"
#include "render.h"
#include "pad.h"
#include "modelindices.h"
#include "buoyancy.h"
#include "particle.h"
#include "particleobject.h"
#include "timecycle.h"
#include "waterlevel.h"
#include "carctrl.h"
#include "carai.h"
#include "visibility.h"
#include "game.h"

#define INVALID_ORIENTATION (-9999.99f)
extern RslPixelData *gpWaterPixelData;

float CBoat::MAX_WAKE_LENGTH = 50.0f;
float CBoat::MIN_WAKE_INTERVAL = 2.0f;
float CBoat::WAKE_LIFETIME = 150.0f;
//! GUESS: nobody reads it, only its value is certain
float gUnk3D972C = 1.2f / CBoat::WAKE_LIFETIME;

CBoat *CBoat::apNodeWakeGeneratingBoats[4];

static uint16 KeepWaterOutIndices[6];
static cVertex3D KeepWaterOutVertices[4];

static RslObject *
GetBoatElementObjectCB(RslObject *object, void *data)
{
	if (RslElementGetFlags((RslElement *)object) & 4)
		*(RslObject **)data = object;
	return object;
}

CBoat::CBoat(int32 id, uint8 CreatedBy) : CVehicle(CreatedBy)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(id);
	int32 handlingId = mi->m_handlingId;
	m_vehType = VEHICLE_TYPE_BOAT;
	m_fAccelerate = 0.0f;
	m_fBrake = 0.0f;
	m_fSteeringLeftRight = 0.0f;
	m_nPadID = 0;
	m_fMovingRotation = 0.0f;
	m_fMovingSpeed = 0.0f;
	m_skimmerThingTimer = 0.0f;
	m_nPoliceShoutTimer = CTimer::GetTimeInMilliseconds();
	SetModelIndex(id);

	pHandling = pmod_HandlingManager->GetHandlingData((uint8)handlingId);
	pFlyingHandling = pmod_HandlingManager->GetFlyingPointer(handlingId);
	pBoatHandling = pmod_HandlingManager->GetBoatPointer(handlingId);
	mi->ChooseVehicleColour(m_currentColour1, m_currentColour2);

	m_fMass = pHandling->GetMass();
	m_fTurnMass = pHandling->GetTurnMass() * 0.5f;
	m_vecCentreOfMass = pHandling->CentreOfMass;
	if (pHandling->fDragMult > 0.01f)
		m_fAirResistance = pHandling->fDragMult * 0.0005f;
	else
		m_fAirResistance = pHandling->fDragMult;
	m_fElasticity = 0.1f;
	m_fBuoyancy = pHandling->fBuoyancy;
	m_fSteerAngle = 0.0f;
	m_fGasPedal = 0.0f;
	m_fBrakePedal = 0.0f;

	m_boat_unused3 = 0;

	m_fVolumeUnderWater = 7.0f;
	m_fPrevVolumeUnderWater = 7.0f;
	m_vecBuoyancePoint.x = 0.0f;
	m_vecBuoyancePoint.y = 0.0f;
	m_vecBuoyancePoint.z = 0.0f;

	m_nDeltaVolumeUnderWater = 0;
	bBoatInWater = true;
	bPropellerInWater = true;

	bIsInWater = true;

	m_boat_unused2 = 0;
	m_bIsAnchored = true;
	m_fOrientation = INVALID_ORIENTATION;
	bTouchingWater = true;
	m_fDamage = 0.0f;
	m_pSetOnFireEntity = 0;
	m_nNumWakePoints = 0;

	for (uint16 i = 0; i < 32; i++)
		m_afWakePointLifeTime[i] = 0.0f;

	m_nAmmoInClip = 20;

	if (GetModelIndex() == MI_MARQUIS)
		m_boom.Init(-PI / 10.0f, PI / 10.0f, 0, 2);
	else
		m_boom.Init(-PI / 5.0f, PI / 5.0f, 0, 2);
}

void
CBoat::SetModelIndex(uint32 id)
{
	CVehicle::SetModelIndex(id);
	SetupModelNodes();
}

void
CBoat::SetupModelNodes()
{
	for (int32 i = 0; i < NUM_BOAT_NODES; i++)
		m_aBoatNodes[i] = 0;
	CElementGroupModelInfo::FillNodeArray((RslElementGroup *)m_rslObject, m_aBoatNodes);
}

void
CBoat::GetComponentWorldPosition(int32 component, CVector &pos)
{
	pos = CVector(RslNodeGetLTM(m_aBoatNodes[component])->pos);
}

bool
CBoat::IsComponentPresent(int32 component)
{
	return true;
}

void
CBoat::PreRender()
{
	CVehicle::PreRender();

	CMatrix matrix;
	CVector pos;
	RslElement *element = 0;
	RslElement **pElement = &element;

	if (GetModelIndex() == MI_SKIMMER) {
		m_fMovingRotation += m_fMovingSpeed * CTimer::GetTimeStep();
		m_fMovingRotation = fmodf(m_fMovingRotation, TWOPI);
		int32 alpha = (1.0f - MinF(2.0f * m_fMovingSpeed * 8.0f / PI, 1.0f)) * 255.0f;
		if (GetStatus() == STATUS_PLAYER || GetStatus() == STATUS_PLAYER_REMOTE) {
			if (m_aBoatNodes[BOAT_RUDDER]) {
				float roll = Sin(m_fSteerAngle) * DEGTORAD(22.0f);
				matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_RUDDER]), false);
				pos = matrix.GetPosition();
				matrix.SetRotate(0.0f, 0.0f, -m_fSteerAngle);
				matrix.Rotate(0.0f, roll, 0.0f);
				matrix.Translate(pos);
				matrix.UpdateRW();
			}
			if (m_aBoatNodes[BOAT_FLAP_LEFT]) {
				matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_FLAP_LEFT]), false);
				pos = matrix.GetPosition();
				matrix.SetRotateX(-m_fSteerAngle);
				matrix.Translate(pos);
				matrix.UpdateRW();
			}
			if (m_aBoatNodes[BOAT_FLAP_RIGHT]) {
				matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_FLAP_RIGHT]), false);
				pos = matrix.GetPosition();
				matrix.SetRotateX(m_fSteerAngle);
				matrix.Translate(pos);
				matrix.UpdateRW();
			}
			if (m_aBoatNodes[BOAT_REARFLAP_LEFT]) {
				matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_REARFLAP_LEFT]), false);
				pos = matrix.GetPosition();
				matrix.SetRotateX(-CPad::GetPad(0)->GetSteeringUpDown() / 128.0f);
				matrix.Translate(pos);
				matrix.UpdateRW();
			}
			if (m_aBoatNodes[BOAT_REARFLAP_RIGHT]) {
				matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_REARFLAP_RIGHT]), false);
				pos = matrix.GetPosition();
				matrix.SetRotateX(-CPad::GetPad(0)->GetSteeringUpDown() / 128.0f);
				matrix.Translate(pos);
				matrix.UpdateRW();
			}
		}
		if (m_aBoatNodes[BOAT_MOVING]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_MOVING]), false);
			pos = matrix.GetPosition();
			matrix.SetRotateY(m_fMovingRotation);
			matrix.Translate(pos);
			matrix.UpdateRW();

			element = 0;
			RslNodeForAllObjects(m_aBoatNodes[BOAT_MOVING], GetBoatElementObjectCB, pElement);
			if (element)
				SetComponentElementAlpha(element, alpha);
		}
		if (m_aBoatNodes[BOAT_WINDSCREEN]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_WINDSCREEN]), false);
			pos = matrix.GetPosition();
			matrix.SetRotateY(-m_fMovingRotation);
			matrix.Translate(pos);
			matrix.UpdateRW();

			element = 0;
			RslNodeForAllObjects(m_aBoatNodes[BOAT_WINDSCREEN], GetBoatElementObjectCB, pElement);
			if (element)
				SetComponentElementAlpha(element, MaxR(150 - alpha, 0));
		}
		CShadows::StoreShadowForVehicle(this, VEH_SHD_TYPE_SEAPLANE);
	} else if (GetModelIndex() == MI_DINGHY || GetModelIndex() == MI_COASTG || GetModelIndex() == MI_RIO ||
		GetModelIndex() == MI_SQUALO || GetModelIndex() == MI_MARQUIS) {
		if (m_aBoatNodes[BOAT_RUDDER]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_RUDDER]), false);
			pos = matrix.GetPosition();
			matrix.SetRotateZ(-m_fSteerAngle);
			matrix.Translate(pos);
			matrix.UpdateRW();
		}
		if (m_aBoatNodes[BOAT_REARFLAP_LEFT]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_REARFLAP_LEFT]), false);
			pos = matrix.GetPosition();
			matrix.SetRotateZ(-m_fSteerAngle);
			matrix.Translate(pos);
			matrix.UpdateRW();
		}
		if (m_aBoatNodes[BOAT_REARFLAP_RIGHT]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_REARFLAP_RIGHT]), false);
			pos = matrix.GetPosition();
			matrix.SetRotateZ(-m_fSteerAngle);
			matrix.Translate(pos);
			matrix.UpdateRW();
		}
	}

	if (GetModelIndex() == MI_RIO || GetModelIndex() == MI_MARQUIS) {
		if (m_aBoatNodes[BOAT_FLAP_LEFT]) {
			float axes[3] = { 0.0f, 0.0f, 0.0f };
			CDoor &boom = m_boom;
			boom.Process(this);
			axes[boom.GetAxis()] = boom.GetAngle();
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_FLAP_LEFT]), false);
			pos = matrix.GetPosition();
			matrix.SetRotate(axes[0], axes[1], axes[2]);
			matrix.Translate(pos);
			matrix.UpdateRW();
		}
	}

	if (GetModelIndex() == MI_RIO) {
		// that little wind propeller
		if (m_aBoatNodes[BOAT_FLAP_RIGHT]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_FLAP_RIGHT]), false);
			pos = matrix.GetPosition();

			float flapHeading = matrix.GetForward().Heading();
			float boatHeading = GetForward().Heading();
			float rot = -DEGTORAD(45.0f) - (flapHeading + boatHeading);
			CGeneral::LimitRadianAngle(rot);
			if (rot > HALFPI)
				rot = PI - rot;
			else if (rot < -HALFPI)
				rot = -PI - rot;
			if (rot > (0.35f * PI))
				rot = (0.35f * PI);
			else if (rot < -(0.35f * PI))
				rot = -(0.35f * PI);
			m_fMovingSpeed += rot * (0.008f * CWeather::Wind + 0.002f);
			m_fMovingSpeed *=
				Pow(0.9985f, CTimer::GetTimeStep()) * (1.0f / (500.0f * m_fMovingSpeed * m_fMovingSpeed + 1.0f));

			matrix.SetRotateZ(flapHeading + m_fMovingSpeed * CTimer::GetTimeStep());
			matrix.Translate(pos);
			matrix.UpdateRW();
		}
		if (m_aBoatNodes[BOAT_MOVING]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_MOVING]), false);
			pos = matrix.GetPosition();
			matrix.SetRotateY(m_fMovingRotation);
			matrix.Translate(pos);
			matrix.UpdateRW();

			CVector speed = m_vecMoveSpeed + (CWeather::Wind + 0.15f) * 0.4f * CVector(0.707f, 0.707f, 0.0f);
			m_fMovingRotation += speed.Magnitude() * CTimer::GetTimeStep();
		}
	} else if (GetModelIndex() == MI_PREDATOR || GetModelIndex() == MI_REEFER) {
		if (m_aBoatNodes[BOAT_MOVING]) {
			matrix.Attach(RslNodeGetMatrix(m_aBoatNodes[BOAT_MOVING]), false);
			pos = matrix.GetPosition();
			matrix.SetRotateZ(m_fMovingRotation);
			matrix.Translate(pos);
			matrix.UpdateRW();
			if (CVehicle::bWheelsOnlyCheat)
				RslElementRender((RslElement *)GetFirstObject(m_aBoatNodes[BOAT_MOVING]));
		}
		m_fMovingRotation += 0.02f * CTimer::GetTimeStep();
	}
}

void
CBoat::Render()
{
	((CVehicleModelInfo *)CModelInfo::GetModelInfo(GetModelIndex()))
		->SetVehicleColour(m_currentColour1, m_currentColour2);
	m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 3000;
	if (!CVehicle::bWheelsOnlyCheat)
		CEntity::Render();
}

// draws nothing visible, but writes depth: no water inside the boat
void
CBoat::RenderWaterOutPolys()
{
	if (bRenderScorched || GetModelIndex() == MI_SKIMMER)
		return;
	KeepWaterOutIndices[0] = 0;
	KeepWaterOutIndices[1] = 2;
	KeepWaterOutIndices[2] = 1;
	KeepWaterOutIndices[3] = 1;
	KeepWaterOutIndices[4] = 2;
	KeepWaterOutIndices[5] = 3;
	KeepWaterOutVertices[0].SetRGBA(127, 127, 127, 0);
	KeepWaterOutVertices[1].SetRGBA(127, 127, 127, 0);
	KeepWaterOutVertices[2].SetRGBA(127, 127, 127, 0);
	KeepWaterOutVertices[3].SetRGBA(127, 127, 127, 0);
	switch (CEntity::GetModelIndex()) {
	case MI_SPEEDER:
		KeepWaterOutVertices[0].SetPos(-1.15f, -1.2900002f, 0.93f);
		KeepWaterOutVertices[1].SetPos(1.15f, -1.2900002f, 0.93f);
		KeepWaterOutVertices[2].SetPos(-1.01f, -4.39f, 0.93f);
		KeepWaterOutVertices[3].SetPos(1.01f, -4.39f, 0.93f);
		break;
	case MI_REEFER:
		KeepWaterOutVertices[2].SetPos(-1.9f, 2.83f, 1.0f);
		KeepWaterOutVertices[3].SetPos(1.9f, 2.83f, 1.0f);
		KeepWaterOutVertices[0].SetPos(-1.66f, -4.48f, 0.83f);
		KeepWaterOutVertices[1].SetPos(1.66f, -4.48f, 0.83f);
		break;
	case MI_PREDATOR:
		KeepWaterOutVertices[0].SetPos(-1.45f, 1.9f, 0.96f);
		KeepWaterOutVertices[1].SetPos(1.45f, 1.9f, 0.96f);
		KeepWaterOutVertices[2].SetPos(-1.45f, -3.75f, 0.96f);
		KeepWaterOutVertices[3].SetPos(1.45f, -3.75f, 0.96f);
		break;
	case MI_DINGHY:
		KeepWaterOutVertices[0].SetPos(-0.797f, 1.641f, 0.573f);
		KeepWaterOutVertices[1].SetPos(0.797f, 1.641f, 0.573f);
		KeepWaterOutVertices[2].SetPos(-0.865f, -1.444f, 0.509f);
		KeepWaterOutVertices[3].SetPos(0.865f, -1.444f, 0.509f);
		break;
	case MI_COASTG:
		KeepWaterOutVertices[0].SetPos(-0.663f, 3.565f, 0.382f);
		KeepWaterOutVertices[1].SetPos(0.663f, 3.565f, 0.382f);
		KeepWaterOutVertices[2].SetPos(-1.087f, 0.831f, 0.381f);
		KeepWaterOutVertices[3].SetPos(1.087f, 0.831f, 0.381f);
		break;
	case MI_RIO:
		KeepWaterOutVertices[0].SetPos(-1.3f, -1.016f, 0.51f);
		KeepWaterOutVertices[1].SetPos(1.3f, -1.016f, 0.51f);
		KeepWaterOutVertices[2].SetPos(-1.3f, -2.832f, 0.51f);
		KeepWaterOutVertices[3].SetPos(1.3f, -2.832f, 0.51f);
		break;
	case MI_SQUALO:
		KeepWaterOutVertices[0].SetPos(-1.222f, 2.004f, 1.409f);
		KeepWaterOutVertices[1].SetPos(1.222f, 2.004f, 1.409f);
		KeepWaterOutVertices[2].SetPos(-1.24f, -1.367f, 0.846f);
		KeepWaterOutVertices[3].SetPos(1.24f, -1.367f, 0.846f);
		break;
	case MI_MARQUIS:
		KeepWaterOutVertices[0].SetPos(-1.246f, -1.373f, 0.787f);
		KeepWaterOutVertices[1].SetPos(1.246f, -1.373f, 0.787f);
		KeepWaterOutVertices[2].SetPos(-1.023f, -5.322f, 0.787f);
		KeepWaterOutVertices[3].SetPos(1.023f, -5.322f, 0.787f);
		break;
	case MI_TROPIC:
		KeepWaterOutVertices[0].SetPos(-1.886f, -2.347f, 0.787f);
		KeepWaterOutVertices[1].SetPos(1.886f, -2.347f, 0.787f);
		KeepWaterOutVertices[2].SetPos(-1.886f, -4.67f, 0.842f);
		KeepWaterOutVertices[3].SetPos(1.886f, -4.67f, 0.842f);
		break;
	default: return;
	}
	KeepWaterOutVertices[0].SetUV(0.0f, 0.0f);
	KeepWaterOutVertices[1].SetUV(1.0f, 0.0f);
	KeepWaterOutVertices[2].SetUV(0.0f, 1.0f);
	KeepWaterOutVertices[3].SetUV(1.0f, 1.0f);
	RslRenderStateSet(rslRENDERSTATETEXTURERASTER, gpWaterPixelData);
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)FALSE);
	REPLAY(ReplayKey((uintptr)this + 1);)
	if (!CVehicle::bWheelsOnlyCheat && Draw3DBegin(KeepWaterOutVertices, 4, m_attachment, 1)) {
		Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, KeepWaterOutIndices, 6);
		Draw3DEnd();
	}
	bool drawAnotherRect = false;
	if (CEntity::GetModelIndex() == MI_COASTG) {
		drawAnotherRect = true;
		KeepWaterOutVertices[0].SetPos(-1.087f, 0.831f, 0.381f);
		KeepWaterOutVertices[1].SetPos(1.087f, 0.831f, 0.381f);
		KeepWaterOutVertices[2].SetPos(-1.097f, -2.977f, 0.381f);
		KeepWaterOutVertices[3].SetPos(1.097f, -2.977f, 0.381f);
	}
	if (drawAnotherRect) {
		KeepWaterOutVertices[0].SetUV(0.0f, 0.0f);
		KeepWaterOutVertices[1].SetUV(1.0f, 0.0f);
		KeepWaterOutVertices[2].SetUV(0.0f, 1.0f);
		KeepWaterOutVertices[3].SetUV(1.0f, 1.0f);
		if (!CVehicle::bWheelsOnlyCheat && Draw3DBegin(KeepWaterOutVertices, 4, m_attachment, 1)) {
			Draw3DIndexedPrimitive(rslPRIMTYPETRILIST, KeepWaterOutIndices, 6);
			Draw3DEnd();
		}
	}
	RslRenderStateSet(rslRENDERSTATEFOGENABLE, (void *)TRUE);
	REPLAY(ReplayKey(0);)
}

void
CBoat::ProcessControlInputs(uint8 pad)
{
	m_nPadID = pad;
	if (m_nPadID > 3)
		m_nPadID = 3;

	if (!CPad::GetPad(pad)->GetBrake() || !CPad::GetPad(pad)->GetAccelerate()) {
		m_fBrake += (CPad::GetPad(pad)->GetBrake() / 255.0f - m_fBrake) * 0.1f;
		m_fBrake = MinF(1.0f, MaxF(0.0f, m_fBrake));

		if (m_fBrake < 0.05f) {
			m_fBrake = 0.0f;
			m_fAccelerate = CPad::GetPad(pad)->GetAccelerate() / 255.0f;
		} else
			m_fAccelerate = -m_fBrake * 0.3f;
	} else {
		m_fAccelerate = 0.0f;
		m_fBrake = 0.0f;
	}

	m_fSteeringLeftRight += (-CPad::GetPad(pad)->GetSteeringLeftRight() / 128.0f - m_fSteeringLeftRight) * 0.2f;
	float steering = MinF(1.0f, MaxF(-1.0f, m_fSteeringLeftRight));
	m_fSteeringLeftRight = steering;
	float steeringSq = steering >= 0.0f ? steering * steering : -steering * steering;
	float angle = DEGTORAD(steeringSq);
	m_fSteerAngle = angle * pHandling->fSteeringLock;
	m_fGasPedal = m_fAccelerate;
}

// Only on this check, the original writes no function for it
static inline bool
IsNearCamera(const CVector &pos, float dist)
{
	return Abs(pos.x - TheCamera.GetPosition().x) < dist && Abs(pos.y - TheCamera.GetPosition().y) < dist;
}

void
CBoat::ProcessControl()
{
	bool onLand = m_fDamageImpulse > 0.0f && m_vecDamageNormal.z > 0.1f;

	PruneWakeTrail();

	if (bRenderScorched)
		m_fBuoyancy *= 0.99f;

	if (FindPlayerPed()->m_Wanted.m_nWantedLevel > 0 && GetModelIndex() == MI_PREDATOR) {
		CVehicle *playerVeh = FindPlayerVehicle();
		if (playerVeh && playerVeh->GetVehicleAppearance() == VEHICLE_APPEARANCE_BOAT) {
			switch (AutoPilot.m_nCarMission) {
			case MISSION_RAMPLAYER_FARAWAY:
			case MISSION_RAMPLAYER_CLOSE:
			case MISSION_BLOCKPLAYER_FARAWAY:
			case MISSION_BLOCKPLAYER_CLOSE:
			case MISSION_ATTACKPLAYER:
				uint32 time = CTimer::GetTimeInMilliseconds();
				if (time > m_nPoliceShoutTimer) {
					DMAudio.PlayOneShot(m_audioEntityId, SOUND_PED_VCPA_PLAYER_FOUND, 0.0f);
					m_nPoliceShoutTimer = time + 4500 + (CGeneral::GetRandomNumber() & 0xFFF);
				}
				break;
			}
		}
	}

	float scale = 0.5f;
	float fRed = (pTimeCycle->m_fCurrentAmbientRed_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalRed) * 255.0f;
	float fGreen = (pTimeCycle->m_fCurrentAmbientGreen_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalGreen) * 255.0f;
	float fBlue = (pTimeCycle->m_fCurrentAmbientBlue_Obj + 0.5f * pTimeCycle->m_fCurrentDirectionalBlue) * 255.0f;
	int32 red = scale * fRed;
	int32 green = scale * fGreen;
	int32 blue = scale * fBlue;
	if (red < 0)
		red = 0;
	else if (red > 255)
		red = 255;
	if (green < 0)
		green = 0;
	else if (green > 255)
		green = 255;
	if (blue < 0)
		blue = 0;
	else if (blue > 255)
		blue = 255;
	int32 alpha = CGeneral::GetRandomNumberInRange(160, 196);
	const RslRGBA splashColor = { red, green, blue, alpha };
	scale = 0.9f;
	float fRed_2 = (pTimeCycle->m_fCurrentAmbientRed + 0.85f * pTimeCycle->m_fCurrentDirectionalRed) * 255.0f;
	float fGreen_2 = (pTimeCycle->m_fCurrentAmbientGreen + 0.85f * pTimeCycle->m_fCurrentDirectionalGreen) * 255.0f;
	float fBlue_2 = (pTimeCycle->m_fCurrentAmbientBlue + 0.85f * pTimeCycle->m_fCurrentDirectionalBlue) * 255.0f;
	red = scale * fRed_2;
	green = scale * fGreen_2;
	blue = scale * fBlue_2;
	if (red < 0)
		red = 0;
	else if (red > 255)
		red = 255;
	if (green < 0)
		green = 0;
	else if (green > 255)
		green = 255;
	if (blue < 0)
		blue = 0;
	else if (blue > 255)
		blue = 255;
	int32 alpha2 = CGeneral::GetRandomNumberInRange(196, 228);
	RslRGBA jetColor = { red, green, blue, alpha2 };
	{
		int32 red = (pTimeCycle->m_fCurrentAmbientRed + 0.5f * pTimeCycle->m_fCurrentDirectionalRed) * 153.0f;
		int32 green = (pTimeCycle->m_fCurrentAmbientGreen + 0.5f * pTimeCycle->m_fCurrentDirectionalGreen) * 153.0f;
		int32 blue = (pTimeCycle->m_fCurrentAmbientBlue + 0.5f * pTimeCycle->m_fCurrentDirectionalBlue) * 153.0f;
		if (red < 0)
			red = 0;
		else if (red > 255)
			red = 255;
		if (green < 0)
			green = 0;
		else if (green > 255)
			green = 255;
		if (blue < 0)
			blue = 0;
		else if (blue > 255)
			blue = 255;
		CGeneral::GetRandomNumberInRange(196, 228); // the colour is not used
	}

	UpdateElementGroupAlpha();
	ProcessCarAlarm();

	switch (GetStatus()) {
	case STATUS_PLAYER:
		m_bIsAnchored = false;
		m_fOrientation = INVALID_ORIENTATION;
		if (GetUp().z >= -0.6f) {
			ProcessControlInputs(0);
			if (GetModelIndex() == MI_PREDATOR)
				DoFixedMachineGuns();
			if (CRecordDataForChase::Status != RECORDSTATE_1)
				DoDriveByShootings();
		}
		break;
	case STATUS_SIMPLE:
		m_bIsAnchored = false;
		m_fOrientation = INVALID_ORIENTATION;
		CCarAI::UpdateCarAI(this);
		CPhysical::ProcessControl();
		bBoatInWater = true;
		bPropellerInWater = true;
		bIsInWater = true;
		return;
	case STATUS_PHYSICS:
		m_bIsAnchored = false;
		m_fOrientation = INVALID_ORIENTATION;
		CCarAI::UpdateCarAI(this);
		CCarCtrl::SteerAICarWithPhysics(this);
		break;
	case STATUS_ABANDONED:
	case STATUS_WRECKED:
		bBoatInWater = true;
		bPropellerInWater = true;
		bIsInWater = true;
		m_fSteerAngle = 0.0f;
		bIsHandbrakeOn = false;
		m_fBrakePedal = 0.9f;
		m_fGasPedal = 0.0f;
		if ((GetPosition() - FindPlayerCentreOfWorld_NoSniperShift()).Magnitude() > 150.0f) {
			m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
			m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
			return;
		}
		break;
	}

	float collisionDamage = m_fDamageImpulse;
	collisionDamage *= pHandling->GetCollisionDamageMultiplier();
	if (collisionDamage > 25.0f && GetStatus() != STATUS_WRECKED) {
		float prevHealth = m_fHealth;
		if (prevHealth >= 250.0f) {
			if (this == FindPlayerVehicle()) {
				if (!bTakeLessDamage)
					m_fHealth -= (collisionDamage - 25.0f) / 2.0f;
				else
					m_fHealth -= (collisionDamage - 25.0f) / 6.0f;
			} else {
				if (collisionDamage > 60.0f && pDriver)
					pDriver->Say(SOUND_PED_ANNOYED_DRIVER);
				if (!bTakeLessDamage)
					m_fHealth -= (collisionDamage - 25.0f) / 4.0f;
				else
					m_fHealth -= (collisionDamage - 25.0f) / 12.0f;
			}

			if (m_fHealth <= 0.0f && prevHealth > 0.0f) {
				m_fHealth = 1.0f;
				m_pSetOnFireEntity = m_pDamageEntity;
			}
		}
	}

	// Damage particles
	if (m_fHealth <= 460.0f && GetStatus() != STATUS_WRECKED && IsNearCamera(GetPosition(), 200.0f)) {
		float speedSq = m_vecMoveSpeed.MagnitudeSqr();
		CVector smokePos;
		CVector smokeDir = 0.8f * m_vecMoveSpeed;
		switch (CEntity::GetModelIndex()) {
		case MI_SPEEDER:
			smokePos = CVector(0.4f, -2.4f, 0.8f);
			smokeDir += 0.05f * GetRight();
			smokeDir.z += 0.2f * m_vecMoveSpeed.z;
			break;
		case MI_REEFER:
			smokePos = CVector(-2.1f, -2.0f, 0.6f);
			smokeDir -= 0.07f * GetRight();
			break;
		case MI_PREDATOR:
		default:
			smokePos = CVector(-1.5f, -0.5f, 1.2f);
			smokeDir -= 0.08f * GetRight();
			break;
		}

		smokePos = *this * smokePos;

		// On fire
		if (m_fHealth < 250.0f) {
			CVector flameDir;
			flameDir.x = 0.0f;
			flameDir.y = 0.0f;
			flameDir.z = CGeneral::GetRandomNumberInRange(2.25f * 0.005f, 2.25f * 0.04f);
			CParticle::AddParticle(PARTICLE_CARFLAME, smokePos, flameDir, nil, 0.9f);
			CVector smokePos2 = smokePos;
			smokePos2.x += CGeneral::GetRandomNumberInRange(-2.25f / 4.0f, 2.25f / 4.0f);
			smokePos2.y += CGeneral::GetRandomNumberInRange(-2.25f / 4.0f, 2.25f / 4.0f);
			smokePos2.z += CGeneral::GetRandomNumberInRange(2.25f / 4.0f, 2.25f);
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE2, smokePos2, CVector(0.0f, 0.0f, 0.0f));

			m_fDamage += CTimer::GetTimeStepInMilliseconds();
			if (m_fDamage > 5000.0f)
				BlowUpCar(m_pSetOnFireEntity);
		}

		if (speedSq < 0.25f && (CTimer::GetFrameCounter() + m_randomSeed) & 1)
			CParticle::AddParticle(PARTICLE_ENGINE_STEAM, smokePos, smokeDir);
		if (speedSq < 0.25f && m_fHealth <= 390.0f) {
			smokeDir *= 1.25f;
			CParticle::AddParticle(PARTICLE_ENGINE_SMOKE, smokePos, smokeDir);
		}
	}

	bool bSeparateTurnForce = bHasHitWall;
	CPhysical::ProcessControl();

	CVector buoyancePoint(0.0f, 0.0f, 0.0f);
	CVector buoyanceImpulse(0.0f, 0.0f, 0.0f);
	if (mod_Buoyancy.ProcessBuoyancyBoat(this, m_fBuoyancy, &buoyancePoint, &buoyanceImpulse, bSeparateTurnForce)) {
		// Process boat in water
		if (0.1f * m_fMass * GRAVITY * CTimer::GetTimeStep() < buoyanceImpulse.z) {
			bBoatInWater = true;
			bIsInWater = true;
			if (GetUp().z < -0.6f) {
				bIsDrowning = true;
				if (pDriver) {
					pDriver->bTouchingWater = true;
					pDriver->InflictDamage(nil, WEAPONTYPE_DROWNING, CTimer::GetTimeStep(), PEDPIECE_TORSO, 0);
				}
			} else
				bIsDrowning = false;
		} else {
			bBoatInWater = false;
			bIsInWater = false;
			bIsDrowning = false;
		}

		m_fVolumeUnderWater = mod_Buoyancy.m_volumeUnderWater;
		m_vecBuoyancePoint = buoyancePoint;
		if (GetModelIndex() == MI_SKIMMER && GetUp().z < -0.5f && Abs(m_vecMoveSpeed.x) < 0.2f &&
			Abs(m_vecMoveSpeed.y) < 0.2f)
			ApplyMoveForce(0.03f * buoyanceImpulse);
		else
			ApplyMoveForce(buoyanceImpulse);
		if (bSeparateTurnForce)
			ApplyTurnForce(0.4f * buoyanceImpulse, m_vecBuoyancePoint);

		// A plane that dives into the water with its nose
		if (GetModelIndex() == MI_SKIMMER)
			if (m_skimmerThingTimer != 0.0f ||
				GetForward().z < -0.5f && GetUp().z > -0.5f && m_vecMoveSpeed.z < -0.15f &&
					buoyanceImpulse.z > 0.01f * m_fMass * GRAVITY * CTimer::GetTimeStep() &&
					buoyanceImpulse.z < 0.4f * m_fMass * GRAVITY * CTimer::GetTimeStep()) {
				float turnImpulse =
					-0.00017f * GetForward().z * buoyanceImpulse.z * m_fTurnMass * CTimer::GetTimeStep();
				ApplyTurnForce(turnImpulse * GetForward(), GetUp());
				bBoatInWater = false;
				float moveImpulse = -0.5f * DotProduct(m_vecMoveSpeed, GetForward()) * m_fMass;
				ApplyMoveForce(moveImpulse * GetForward());
				if (m_skimmerThingTimer == 0.0f)
					m_skimmerThingTimer = CTimer::GetTimeInMilliseconds() + 300.0f;
				else if (m_skimmerThingTimer < CTimer::GetTimeInMilliseconds())
					m_skimmerThingTimer = 0.0f;
			}

		if (!onLand && bBoatInWater && uz > 0.0f) {
			float impulse = pBoatHandling->fAqPlaneForce * buoyanceImpulse.z * m_vecMoveSpeed.MagnitudeSqr() *
				CTimer::GetTimeStep() * 0.5f;
			if (CEntity::GetModelIndex() == MI_SKIMMER)
				impulse *= m_fGasPedal + 1.0f;
			else if (m_fGasPedal > 0.05f)
				impulse *= m_fGasPedal;
			else
				impulse = 0.0f;
			float limit = GRAVITY * pBoatHandling->fAqPlaneLimit * m_fMass * CTimer::GetTimeStep();
			if (impulse > limit)
				impulse = limit;
			CVector force = impulse * GetUp();
			ApplyMoveForce(force);
			ApplyTurnForce(force, buoyancePoint - pBoatHandling->fAqPlaneOffset * GetForward());
		}

		// Handle boat moving forward
		float fwdSpeed = 1.0f;
		if (!bIsDrowning && (Abs(m_fGasPedal) > 0.05f || (fwdSpeed = m_vecMoveSpeed.Magnitude2D()) > 0.01f)) {
			if (bBoatInWater && fwdSpeed > 0.05f)
				AddWakePoint(GetPosition());

			float steerFactor = 1.0f;
			if (GetStatus() == STATUS_PLAYER) {
				steerFactor = pHandling->fTractionBias * DotProduct(m_vecMoveSpeed, GetForward());
				if (CPad::GetPad(0)->GetHandBrake())
					steerFactor *= 0.5f;
				steerFactor = 1.0f - steerFactor;
				if (steerFactor < 0.0f)
					steerFactor = 0.0f;
				else if (steerFactor > 1.0f)
					steerFactor = 1.0f;
			}

			CVector propeller = GetColModel()->boundingBox.min;
			propeller.x = 0.0f;
			propeller.y *= pBoatHandling->fThrustY;
			propeller.z *= pBoatHandling->fThrustZ;
			propeller = Multiply3x3(*this, propeller);
			CVector propellerWorld = GetPosition() + propeller;

			float steerSin = Sin(-m_fSteerAngle * steerFactor);
			float steerCos = Cos(-m_fSteerAngle * steerFactor);
			float waterLevel;
			CWaterLevel::GetWaterLevel(propellerWorld.x, propellerWorld.y, propellerWorld.z, &waterLevel, true);
			if (propellerWorld.z - 0.5f < waterLevel) {
				// from here on the depth of the propeller
				waterLevel = waterLevel - propellerWorld.z + 0.5f;
				if (waterLevel > 1.0f)
					waterLevel = 1.0f;
				else
					waterLevel = SQR(waterLevel);
				bPropellerInWater = true;

				CVector force;
				bool bSlowAhead = false;
				if (Abs(m_fGasPedal) > 0.01f && GetModelIndex() != MI_SKIMMER) {
					if (Abs(m_fGasPedal) < 0.5f)
						bSlowAhead = true;

					force = waterLevel * Multiply3x3(*this, CVector(-steerSin, steerCos, -Abs(m_fSteerAngle))) *
						m_fGasPedal * 40.0f * pHandling->Transmission.fEngineAcceleration * m_fMass;
					if (force.z > 0.2f)
						force.z = SQR(1.2f - force.z) + 0.2f;
					if (!onLand) {
						ApplyMoveForce(force * CTimer::GetTimeStep());
						ApplyTurnForce(force * CTimer::GetTimeStep(), propeller - pBoatHandling->fThrustAppZ * GetUp());
						float rightForce = -(DotProduct(GetRight(), force) * pHandling->GetTractionMultiplier());
						ApplyTurnForce(rightForce * GetRight() * CTimer::GetTimeStep(), GetUp());
					} else {
						if (m_fGasPedal < 0.0f) {
							force.x *= 5.0f;
							force.y *= 5.0f;
						}
						if (force.z < 0.0f)
							force.z = 0.0f;
						ApplyMoveForce(force * CTimer::GetTimeStep());
					}

					// Spray some particles
					CVector jetDir = -0.04f * force;
					if (m_fGasPedal > 0.0f) {
						if (GetStatus() == STATUS_PLAYER) {
							bool cameraHack = TheCamera.Cams[TheCamera.ActiveCam].Mode == CCam::MODE_TOPDOWN ||
								TheCamera.WhoIsInControlOfTheCamera == CAMCONTROL_OBBE;
							CVector sternPos = GetColModel()->boundingBox.min;
							sternPos.x = 0.0f;
							sternPos.z = 0.0f;
							sternPos = Multiply3x3(*this, sternPos);

							CVector jetPos = GetPosition() + sternPos;
							if (cameraHack)
								jetPos.z = 1.0f;
							else
								jetPos.z = 0.0f;

							CVector wakePos = GetPosition();
							wakePos += sternPos;
							wakePos.z -= 0.65f;
							CVector wakeDir = jetDir;
							wakeDir *= 0.75f;
							// no particles for the player any more
						} else if (IsVisible() && ((CTimer::GetFrameCounter() + m_randomSeed) & 1) &&
							CVisibilityComponents::GetDistanceSquaredFromCamera((RslV3 *)&propellerWorld) <
								SQR(70.0f * TheCamera.GenerationDistMultiplier)) {
							jetDir.z = 0.015f;
							jetDir.x *= 3.5f;
							jetDir.y *= 3.5f;
							propellerWorld.z += 0.5f;

							CParticle::AddParticle(PARTICLE_BOAT_SPLASH, propellerWorld, jetDir, nil, 1.25f, jetColor,
								CGeneral::GetRandomNumberInRange(0.0f, 5.0f),
								CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1, 500);

							CParticle::AddParticle(PARTICLE_CAR_SPLASH, propellerWorld, 0.75f * jetDir, nil, 0.5f,
								splashColor, CGeneral::GetRandomNumberInRange(0.0f, 30.0f),
								CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 3, 500);
						}
					}
				} else
					bSlowAhead = true;

				if (!onLand && bSlowAhead) {
					float brake = pHandling->fTractionLoss * DotProduct(m_vecMoveSpeed, GetForward());
					float limit = 0.01f * m_fTurnMass;
					if (brake > limit)
						brake = limit;
					if (Abs(m_fGasPedal) > 0.01f) {
						if (GetStatus() == STATUS_PLAYER) {
							float mult = brake * 1.3f;
							brake = mult * (0.55f - Abs(m_fGasPedal));
						} else {
							float mult = brake * 2.5f;
							brake = mult * (0.55f - Abs(m_fGasPedal));
						}
					}
					if (m_fGasPedal < 0.0f && brake > 0.0f || m_fGasPedal > 0.0f && brake < 0.0f)
						brake = -brake;
					force = waterLevel * Multiply3x3(*this, brake * CVector(-steerSin, 0.0f, 0.0f));
					ApplyMoveForce(force * CTimer::GetTimeStep());
					ApplyTurnForce(force * CTimer::GetTimeStep(), propeller);
					waterLevel = -steerSin * brake * 0.75f / steerFactor * Max(0.5f, CTimer::GetTimeStep());
					ApplyTurnForce(waterLevel * GetRight(), GetUp());
				}
			} else
				bPropellerInWater = false;
		}

		if (pHandling->fSuspensionBias != 0.0f) {
			CVector right = CrossProduct(GetForward(), CVector(0.0f, 0.0f, 1.0f));
			float impulse = -(0.1f * pHandling->fSuspensionBias * m_fMass * m_fVolumeUnderWater *
				DotProduct(m_vecMoveSpeed, right) * CTimer::GetTimeStep());
			right += 0.3f * CVector(-right.y, right.x, 0.0f);
			ApplyMoveForce(impulse * right);
		}

		if (GetStatus() == STATUS_PLAYER && CPad::GetPad(0)->GetHandBrake()) {
			float fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward());
			if (fwdSpeed > 0.0f) {
				float impulse = 0.1f * (-pHandling->fSuspensionLowerLimit * fwdSpeed) * m_fMass * m_fVolumeUnderWater *
					CTimer::GetTimeStep();
				ApplyMoveForce(impulse * GetForward());
			}
		}

		// Slow down or push back boat as it approaches the world limits
		float distance;
		m_vecMoveSpeed.x = MinF(m_vecMoveSpeed.x, (1900.0f - GetPosition().x) * 0.01f);
		distance = -1900.0f - GetPosition().x;
		m_vecMoveSpeed.x = MaxF(m_vecMoveSpeed.x, distance * 0.01f);
		m_vecMoveSpeed.y = MinF(m_vecMoveSpeed.y, (1900.0f - GetPosition().y) * 0.01f);
		distance = -1900.0f - GetPosition().y;
		m_vecMoveSpeed.y = MaxF(m_vecMoveSpeed.y, distance * 0.01f);

		if (bBoatInWater && !onLand && !bSeparateTurnForce)
			ApplyWaterResistance();

		if ((GetModelIndex() != MI_SKIMMER || m_skimmerThingTimer == 0.0f) && !bSeparateTurnForce) {
			// drag around the axes of the boat
			CVector res(Pow(pBoatHandling->vecTurnRes.x, CTimer::GetTimeStep()),
				Pow(pBoatHandling->vecTurnRes.y, CTimer::GetTimeStep()),
				Pow(pBoatHandling->vecTurnRes.z, CTimer::GetTimeStep()));
			m_vecTurnSpeed = Multiply3x3(m_vecTurnSpeed, *this); // to local space
			float turnSpeed = m_vecTurnSpeed.x;
			res.x *= 1.0f / ((m_vecTurnSpeed.x * 1000.0f) * m_vecTurnSpeed.x + 1.0f);
			float forceUp = turnSpeed * res.x - turnSpeed;
			m_vecTurnSpeed.y *= res.y;
			m_vecTurnSpeed.z *= res.z;
			m_vecTurnSpeed = Multiply3x3(*this, m_vecTurnSpeed); // back to world
			forceUp *= m_fTurnMass;
			res = forceUp * GetUp();
			ApplyTurnForce(res, GetForward() + Multiply3x3(*this, m_vecCentreOfMass));
		}

		m_nDeltaVolumeUnderWater = (m_fVolumeUnderWater - m_fPrevVolumeUnderWater) * 10000.0f;

		// Falling into water
		if (!onLand && bBoatInWater && GetUp().z > 0.0f) {
			float splashVol = m_nDeltaVolumeUnderWater * pBoatHandling->fWaveAudioMult;
			if (splashVol > 200.0f)
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_CAR_SPLASH, splashVol);

			if (m_nDeltaVolumeUnderWater > 200) {
				CVector impulse(0.0f, 0.0f, 0.001f * m_nDeltaVolumeUnderWater * m_vecMoveSpeed.MagnitudeSqr());
				if (m_vecMoveSpeed.z + impulse.z > pHandling->fBrakeDeceleration)
					impulse.z = pHandling->fBrakeDeceleration - m_vecMoveSpeed.z;
				if (impulse.z < 0.0f)
					impulse.z = 0.0f;
				impulse += (-0.01f * m_nDeltaVolumeUnderWater * pHandling->fBrakeBias * GetForward()) *
					DotProduct(m_vecMoveSpeed, GetForward());
				impulse *= m_fMass;
				ApplyMoveForce(impulse);
				ApplyTurnForce(impulse, buoyancePoint);
			}
		}

		// Splashes
		float waterLevel;
		float speed = m_vecMoveSpeed.Magnitude();
		if (speed > 0.05f && GetUp().z > 0.0f && !TheCamera.GetLookingForwardFirstPerson() && IsVisible() &&
			(AutoPilot.m_nCarMission != MISSION_CRUISE || (CTimer::GetFrameCounter() & 2) == 0)) {
			CVector splashDir, splashPos;
			float splashSize, front;

			switch (GetModelIndex()) {
			case MI_DINGHY:
				splashSize = 0.25f * speed;
				front = 0.9f * GetColModel()->boundingBox.max.y;
				splashDir = 0.35f * m_vecMoveSpeed;
				splashDir.z += 0.25f * speed;
				splashDir += speed * (0.25f * GetRight());
				splashPos = GetPosition() + 0.6f * GetRight() + front * GetForward();
				splashPos.z += 0.5f;
				break;
			case MI_COASTG:
				splashSize = 0.25f * speed;
				front = 0.8f * GetColModel()->boundingBox.max.y;
				splashDir = 0.165f * m_vecMoveSpeed;
				splashDir.z += 0.25f * speed;
				splashDir += speed * (0.15f * GetRight());
				splashPos = GetPosition() + 0.65f * GetRight() + front * GetForward();
				splashPos.z += 0.5f;
				break;
			case MI_SQUALO:
				splashSize = speed;
				front = 0.75f * GetColModel()->boundingBox.max.y;
				splashDir = -0.125f * m_vecMoveSpeed;
				splashDir.z += 0.15f * speed;
				splashDir += speed * (0.25f * GetRight());
				splashPos = GetPosition() + m_vecBuoyancePoint + 0.5f * GetRight() + front * GetForward();
				splashPos.z += 0.5f;
				break;
			case MI_RIO:
				splashSize = speed;
				front = 0.9f * GetColModel()->boundingBox.max.y;
				splashDir = -0.5f * m_vecMoveSpeed;
				splashDir.z += 0.25f * speed;
				splashDir += speed * (0.35f * GetRight());
				splashPos = GetPosition() + 1.85f * GetRight() + front * GetForward();
				splashPos.z += 0.5f;
				break;
			case MI_REEFER:
				splashSize = speed;
				front = 0.75f * GetColModel()->boundingBox.max.y;
				splashDir = -0.5f * m_vecMoveSpeed;
				splashDir.z += 0.15f * speed;
				splashDir += speed * (0.5f * GetRight());
				splashPos = GetPosition() + m_vecBuoyancePoint + 1.3f * GetRight() + front * GetForward();
				break;
			default:
				splashSize = speed;
				front = 0.9f * GetColModel()->boundingBox.max.y;
				splashDir = -0.5f * m_vecMoveSpeed;
				splashDir.z += 0.25f * speed;
				splashDir += speed * (0.35f * GetRight());
				splashPos = GetPosition() + m_vecBuoyancePoint + 0.5f * GetRight() + front * GetForward();
				break;
			}
			if (splashSize > 0.75f)
				splashSize = 0.75f;
			if (AutoPilot.m_nCarMission == MISSION_CRUISE)
				splashDir *= 1.5f;
			static float lifeMult = 1000.0f;
			static float lifeBase = 300.0f;
			splashDir.z += 0.0003f * m_nDeltaVolumeUnderWater;
			CWaterLevel::GetWaterLevel(splashPos.x, splashPos.y, splashPos.z, &waterLevel, true);
			if (splashPos.z - waterLevel < 3.0f &&
				CVisibilityComponents::GetDistanceSquaredFromCamera((RslV3 *)&splashPos) <
					SQR(70.0f * TheCamera.GenerationDistMultiplier)) {
				splashPos.z = waterLevel + 0.1f;
				CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashPos, 0.75f * splashDir, nil, splashSize + 0.1f,
					splashColor, CGeneral::GetRandomNumberInRange(0.0f, 10.0f),
					CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1, lifeBase + lifeMult * splashDir.z);
				CParticle::AddParticle(PARTICLE_BOAT_SPLASH, splashPos, splashDir, nil, splashSize, jetColor,
					CGeneral::GetRandomNumberInRange(0.0f, 0.4f), CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 0,
					lifeBase + lifeMult * splashDir.z);
			}

			switch (GetModelIndex()) {
			case MI_DINGHY:
				splashDir = 0.35f * m_vecMoveSpeed;
				splashDir.z += 0.25f * speed;
				splashDir -= speed * (0.25f * GetRight());
				splashPos = GetPosition() - 0.6f * GetRight() + front * GetForward();
				splashPos.z += 0.5f;
				break;
			case MI_COASTG:
				splashDir = 0.165f * m_vecMoveSpeed;
				splashDir.z += 0.25f * speed;
				splashDir -= speed * (0.15f * GetRight());
				splashPos = GetPosition() - 0.65f * GetRight() + front * GetForward();
				splashPos.z += 0.5f;
				break;
			case MI_SQUALO:
				splashDir = -0.125f * m_vecMoveSpeed;
				splashDir.z += 0.15f * speed;
				splashDir -= speed * (0.25f * GetRight());
				splashPos = GetPosition() + m_vecBuoyancePoint - 0.5f * GetRight() + front * GetForward();
				splashPos.z += 0.5f;
				break;
			case MI_RIO:
				splashDir = -0.5f * m_vecMoveSpeed;
				splashDir.z += 0.25f * speed;
				splashDir -= speed * (0.35f * GetRight());
				splashPos = GetPosition() - 1.85f * GetRight() + front * GetForward();
				splashPos.z += 0.5f;
				break;
			case MI_REEFER:
				splashDir = -0.5f * m_vecMoveSpeed;
				splashDir.z += 0.15f * speed;
				splashDir -= speed * (0.5f * GetRight());
				splashPos = GetPosition() + m_vecBuoyancePoint - 1.3f * GetRight() + front * GetForward();
				break;
			default:
				splashDir = -0.5f * m_vecMoveSpeed;
				splashDir.z += 0.25f * speed;
				splashDir -= speed * (0.35f * GetRight());
				splashPos = GetPosition() + m_vecBuoyancePoint - 0.5f * GetRight() + front * GetForward();
				break;
			}
			if (AutoPilot.m_nCarMission == MISSION_CRUISE)
				splashDir *= 1.5f;
			splashDir.z += 0.0003f * m_nDeltaVolumeUnderWater;
			CWaterLevel::GetWaterLevel(splashPos.x, splashPos.y, splashPos.z, &waterLevel, true);
			if (splashPos.z - waterLevel < 3.0f &&
				CVisibilityComponents::GetDistanceSquaredFromCamera((RslV3 *)&splashPos) <
					SQR(70.0f * TheCamera.GenerationDistMultiplier)) {
				splashPos.z = waterLevel + 0.1f;
				CParticle::AddParticle(PARTICLE_CAR_SPLASH, splashPos, 0.75f * splashDir, nil, splashSize + 0.1f,
					splashColor, CGeneral::GetRandomNumberInRange(0.0f, 10.0f),
					CGeneral::GetRandomNumberInRange(0.0f, 90.0f), 1, lifeBase + lifeMult * splashDir.z);
				CParticle::AddParticle(PARTICLE_BOAT_SPLASH, splashPos, splashDir, nil, splashSize, jetColor,
					CGeneral::GetRandomNumberInRange(0.0f, 0.4f), CGeneral::GetRandomNumberInRange(0.0f, 45.0f), 0,
					lifeBase + lifeMult * splashDir.z);
			}
		}

		if (m_fPrevVolumeUnderWater == 0.0f && m_fVolumeUnderWater > 0.0f && GetModelIndex() != MI_SKIMMER) {
			CVector splashDir(0.0f, 0.0f, 0.25f * speed);
			CVector splashPos = GetPosition();
			CWaterLevel::GetWaterLevel(splashPos.x, splashPos.y, splashPos.z, &waterLevel, true);
			splashPos.z = waterLevel;
			CParticleObject::AddObject(POBJECT_CAR_WATER_SPLASH, splashPos, splashDir, 0.0f, 65, splashColor, true);
		}

		m_fPrevVolumeUnderWater = m_fVolumeUnderWater;
	} else {
		bBoatInWater = false;
		bIsInWater = false;
	}

	if (GetModelIndex() == MI_SKIMMER && CTimer::GetTimeStep() > 0.0f) {
		if (GetStatus() == STATUS_PLAYER) {
			if (m_fMovingSpeed < 0.22f)
				m_fMovingSpeed += 0.001f * CTimer::GetTimeStep();
			FlyingControl(FLIGHT_MODEL_SEAPLANE);
		} else {
			if (m_fMovingSpeed > 0.0005f * CTimer::GetTimeStep())
				m_fMovingSpeed -= 0.0005f * CTimer::GetTimeStep();
			else
				m_fMovingSpeed = 0.0f;
		}
	} else if (bCheat8)
		FlyingControl(FLIGHT_MODEL_PLANE);

	if (m_bIsAnchored) {
		m_vecMoveSpeed.x = 0.0f;
		m_vecMoveSpeed.y = 0.0f;

		if (m_fOrientation == INVALID_ORIENTATION) {
			m_fOrientation = GetForward().Heading();
		} else {
			float angle = GetForward().Heading();
			CVector pos = GetPosition();
			RotateZ(m_fOrientation - angle);
			px = pos.x;
			py = pos.y;
			pz = pos.z;
		}
	}

	ProcessDelayedExplosion();
}
float fSeaPlaneWaterResistance = 30.0f;

void
CBoat::Teleport(CVector pos)
{
	CWorld::Remove(this);
	SetPosition(pos);
	SetOrientation(0.0f, 0.0f, 0.0f);
	SetMoveSpeed(0.0f, 0.0f, 0.0f);
	SetTurnSpeed(0.0f, 0.0f, 0.0f);
	CWorld::Add(this);
}

void
CBoat::ApplyWaterResistance()
{
	float vol = m_fVolumeUnderWater * 0.001f;
	float resistance = pHandling->fSuspensionForceLevel * vol * m_fVolumeUnderWater * m_fMass;
	if (CEntity::GetModelIndex() == MI_SKIMMER)
		resistance *= fSeaPlaneWaterResistance;
	float fwdSpeed = DotProduct(m_vecMoveSpeed, GetForward());
	float magic = (SQR(fwdSpeed) + 0.05f) * resistance;
	magic = 1.0f / Abs(magic + 1.0f);
	CVector res;
	res.x = Pow(magic * pBoatHandling->vecMoveRes.x, 0.5f * CTimer::GetTimeStep());
	res.y = Pow(magic * pBoatHandling->vecMoveRes.y, 0.5f * CTimer::GetTimeStep());
	res.z = Pow(magic * pBoatHandling->vecMoveRes.z, 0.5f * CTimer::GetTimeStep());

	m_vecMoveSpeed = Multiply3x3(m_vecMoveSpeed, *this); // to local space
	m_vecMoveSpeed.x *= res.x;
	m_vecMoveSpeed.y *= res.y;
	m_vecMoveSpeed.z *= res.z;
	magic = m_vecMoveSpeed.y * (res.y - 1.0f);
	m_vecMoveSpeed = Multiply3x3(*this, m_vecMoveSpeed); // back to world

	ApplyTurnForce(m_fMass * magic * GetForward(), -GetUp());

	if (m_vecMoveSpeed.z > 0.0f)
		m_vecMoveSpeed.z = m_vecMoveSpeed.z * res.z;
	else
		m_vecMoveSpeed.z = m_vecMoveSpeed.z * (res.z + (1.0f - res.z) * 0.5f);
}

void
CBoat::BlowUpCar(CEntity *culprit)
{
	RslElement *element;
	RslNode *node;
	RslMatrix *matrix;
	CObject *obj;

	if (!bCanBeDamaged || GetStatus() == STATUS_WRECKED)
		return;

	// explosion pushes vehicle up
	m_vecMoveSpeed.z += 0.13f;
	SetStatus(STATUS_WRECKED);
	bRenderScorched = true;

	m_fHealth = 0.0f;
	m_nBombTimer = 0;
	TheCamera.CamShake(0.7f, GetPosition().x, GetPosition().y, GetPosition().z);

	KillPedsInVehicle(culprit);

	m_fBuoyancy = pHandling->fBuoyancy / 3.0f;
	bEngineOn = false;
	bLightsOn = false;
	ChangeLawEnforcerState(false);

	CExplosion::AddExplosion(this, culprit, EXPLOSION_BOAT, GetPosition(), 0, true, true, false);
	CDarkel::RegisterCarBlownUpByPlayer(this);
	if (m_aBoatNodes[BOAT_MOVING] == 0)
		return;

	// the propeller flies off, see CAutomobile::SpawnFlyingComponent
	element = 0;
	RslElement **pElement = &element;
	RslNodeForAllObjects(m_aBoatNodes[BOAT_MOVING], GetBoatElementObjectCB, pElement);
	if (element == 0)
		return;

	obj = new CObject();
	if (obj == 0)
		return;

	obj->SetModelIndexNoCreate(MI_CAR_WHEEL);
	obj->RefModelInfo(CEntity::GetModelIndex());

	matrix = RslNodeGetLTM(m_aBoatNodes[BOAT_MOVING]);
	node = RslNodeCreate();
	element = RslElementDuplicate(element);
	*RslNodeGetMatrix(node) = *matrix;
	RslElementSetNode(element, node);
	CVisibilityComponents::SetElementRenderCallback(element, 0);
	CStreaming::RegisterInstance(element, 0);
	obj->AttachToRslObject((RslObject *)element);
	obj->bDontStream = true;

	obj->m_fMass = 10.0f;
	obj->m_fTurnMass = 25.0f;
	obj->m_fAirResistance = 0.99f;
	obj->m_fElasticity = 0.1f;
	obj->m_fBuoyancy = obj->m_fMass * GRAVITY / 0.75f;
	obj->ObjectCreatedBy = TEMP_OBJECT;
	obj->SetIsStatic(false);
	obj->bIsPickup = false;

	CObject::nNoTempObjects++;
	obj->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000;

	obj->m_vecMoveSpeed = m_vecMoveSpeed;
	if (uz > 0.0f)
		obj->m_vecMoveSpeed.z = 0.3f;
	else
		obj->m_vecMoveSpeed.z = 0.0f;

	obj->m_vecTurnSpeed = m_vecTurnSpeed * 2.0f;
	obj->m_vecTurnSpeed.x = 0.5f;

	// push component away from boat
	CVector dist = obj->GetPosition() - GetPosition();
	dist.Normalise();
	if (uz > 0.0f)
		dist += GetUp();
	obj->GetMatrix().Translate(dist);

	CWorld::Add(obj);

	element = 0;
	RslNodeForAllObjects(m_aBoatNodes[BOAT_MOVING], GetBoatElementObjectCB, pElement);
	if (element)
		RslElementSetFlags(element, 0);
}

void
CBoat::PruneWakeTrail()
{
	for (uint16 i = 0; i < 32; i++) {
		if (m_afWakePointLifeTime[i] > 0.0f) {
			if (m_afWakePointLifeTime[i] > CTimer::GetTimeStep()) {
				m_afWakePointLifeTime[i] -= CTimer::GetTimeStep();
				continue;
			}
			m_afWakePointLifeTime[i] = 0.0f;
		}
		m_nNumWakePoints = i;
		return;
	}
}

void
CBoat::AddWakePoint(CVector point)
{
	if (m_afWakePointLifeTime[0] <= 0.0f) {
		m_avec2dWakePoints[0].x = point.x;
		m_avec2dWakePoints[0].y = point.y;
		m_afWakePointLifeTime[0] = WAKE_LIFETIME;
		m_nNumWakePoints = 1;
	} else if (SQR(GetPosition().x - m_avec2dWakePoints[0].x) + SQR(GetPosition().y - m_avec2dWakePoints[0].y) >
		SQR(MIN_WAKE_INTERVAL)) {
		uint16 i;
		if (GetStatus() == STATUS_PLAYER) {
			int32 n = m_nNumWakePoints, max = 31;
			i = n < max ? n : max;
		} else if (VehicleCreatedBy == MISSION_VEHICLE) {
			int32 n = m_nNumWakePoints, max = 20;
			i = n < max ? n : max;
		} else {
			int32 n = m_nNumWakePoints, max = 15;
			i = n < max ? n : max;
		}
		for (; i != 0; i--) {
			m_avec2dWakePoints[i] = m_avec2dWakePoints[i - 1];
			m_afWakePointLifeTime[i] = m_afWakePointLifeTime[i - 1];
		}
		m_avec2dWakePoints[0].x = point.x;
		m_avec2dWakePoints[0].y = point.y;
		m_afWakePointLifeTime[0] = WAKE_LIFETIME;
		if (m_nNumWakePoints < 32)
			m_nNumWakePoints++;
	}
}

void
CBoat::FillBoatList()
{
	int16 frameId;
	for (frameId = 0; frameId < 4; frameId++)
		apNodeWakeGeneratingBoats[frameId] = 0;
	frameId = 0;
	float camPosX = TheCamera.GetPosition().x;
	float camPosY = TheCamera.GetPosition().y;
	float camFwdX = TheCamera.GetForward().x;
	float camFwdY = TheCamera.GetForward().y;
	float camDist = Sqrt(SQR(camFwdX) + SQR(camFwdY));
	if (camDist > 0.0f) {
		camFwdX /= camDist;
		camFwdY /= camDist;
	}
	CVehiclePool *pool = CPools::GetVehiclePool();
	int32 i = pool->GetSize();
	while (i--) {
		CBoat *boat = (CBoat *)pool->GetSlot(i);
		if (boat && boat->m_vehType == VEHICLE_TYPE_BOAT && boat->m_nNumWakePoints != 0) {
			float dx = boat->GetPosition().x - camPosX;
			float dy = boat->GetPosition().y - camPosY;
			float distToCam = camFwdX * dx + camFwdY * dy;
			if (distToCam > 100.0f || distToCam < -15.0f)
				continue;
			float distSq = SQR(dx) + SQR(dy);
			if (distSq > SQR(70.0f))
				continue;
			if (frameId < 4) {
				apNodeWakeGeneratingBoats[frameId] = boat;
				frameId++;
			} else {
				float nearest = 999999.9f;
				int16 frameId2 = -1;
				for (int16 j = 0; j < 4; j++) {
					float ddx = apNodeWakeGeneratingBoats[j]->GetPosition().x - camPosX;
					float ddy = apNodeWakeGeneratingBoats[j]->GetPosition().y - camPosY;
					float tmpDistSq = SQR(ddx) + SQR(ddy);
					if (tmpDistSq < nearest) {
						nearest = tmpDistSq;
						frameId2 = j;
					}
				}
				if (frameId2 != -1 && (distSq < nearest || boat->GetStatus() == STATUS_PLAYER))
					apNodeWakeGeneratingBoats[frameId2] = boat;
			}
		}
	}
}
