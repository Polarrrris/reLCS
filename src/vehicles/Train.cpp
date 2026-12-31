// CTrain, LCS (PS2)
#include "illegalcopy.h"
#include "vehicle.h"
#include "train.h"
#include "handling.h"
#include "ped.h"
#include "playerinfo.h"
#include "world.h"
#include "timer.h"
#include "general.h"
#include "camera.h"
#include "coronas.h"
#include "streaming.h"
#include "dmaudio.h"
#include "modelindices.h"
#include "render.h"
#include "game.h"
#include "hud.h"
#include "text.h"
#include "font.h"
class CMenuManager {
public:
	static uint8 m_DisableGfxDetailOption;
	static int32 m_PrefsLanguage;
};
uint16 *UnicodeStrcat(uint16 *dst, const uint16 *src);
uint16 *UnicodeStrcpy(uint16 *dst, const uint16 *src);

static float StationDist[3] = { 873.0f, 1522.0f, 2481.0f };
static float StationDist_S[4] = { 57.0f, 1389.5f, 2333.5f, 3988.0f };

CTrainData *CTrain::mspInst = nil;

CTrain::CTrain(int32 id, uint8 CreatedBy) : CVehicle(CreatedBy)
{
	CVehicleModelInfo *mi = (CVehicleModelInfo *)CModelInfo::GetModelInfo(id);
	m_vehType = VEHICLE_TYPE_TRAIN;
	pHandling = pmod_HandlingManager->GetHandlingData((tVehicleType)(uint8)mi->m_handlingId);
	SetModelIndex(id);

	Doors[0].Init(0.8f, 0.0f, 1, 0);
	Doors[1].Init(-0.8f, 0.0f, 0, 0);

	m_fMass = 100000000.0f;
	m_fTurnMass = 100000000.0f;
	m_fAirResistance = 0.9994f;
	m_fElasticity = 0.05f;

	m_bProcessDoor = true;
	m_bTrainStopping = false;
	m_nTrackId = TRACK_ELTRAIN;
	m_nNumMaxPassengers = 5;
	m_nDoorTimer = CTimer::GetTimeInMilliseconds();
	m_nDoorState = TRAIN_DOOR_CLOSED;

	SetUsesCollision(true);
	SetStatus(STATUS_TRAIN_MOVING);
}

CTrain::~CTrain() {}

void
CTrain::SetModelIndex(uint32 id)
{
	CVehicle::SetModelIndex(id);
	for (int32 i = 0; i < NUM_TRAIN_NODES; i++)
		m_aTrainNodes[i] = nil;
	CElementGroupModelInfo::FillNodeArray((RslElementGroup *)m_rslObject, m_aTrainNodes);
}

void
CTrain::PreRender(void)
{
	CVehicle::PreRender();
	CVector lightPos, lightL, lightR;

	if (m_bIsFirstWagon) {
		CVector lookVector;
		lookVector = GetPosition() - TheCamera.GetPosition();
		float camDist = lookVector.Magnitude();
		if (camDist != 0.0f)
			lookVector *= 1.0f / camDist;
		else
			lookVector = CVector(1.0f, 0.0f, 0.0f);
		float behindness = DotProduct(lookVector, GetForward());

		if (behindness < 0.0f) {
			// In front of train
			lightPos = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex()))
						   ->m_positions[TRAIN_POS_LIGHT_FRONT];
			lightR = GetMatrix() * lightPos;
			lightL = lightR;
			lightL -= GetRight() * (2.0f * lightPos.x);

			float frontness = -behindness;
			float intensity = frontness * 0.4f + 0.2f;
			float size = frontness + 1.0f;

			if (behindness < -0.9f && camDist < 35.0f) {
				// directly in front
				CCoronas::RegisterCorona((uintptr)this + 10, 255 * intensity, 255 * intensity, 255 * intensity, 255,
					lightL, size, 80.0f, CCoronas::TYPE_NORMAL, CCoronas::FLARE_HEADLIGHTS, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
				CCoronas::RegisterCorona((uintptr)this + 11, 255 * intensity, 255 * intensity, 255 * intensity, 255,
					lightR, size, 80.0f, CCoronas::TYPE_NORMAL, CCoronas::FLARE_HEADLIGHTS, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
			} else {
				CCoronas::RegisterCorona((uintptr)this + 10, 255 * intensity, 255 * intensity, 255 * intensity, 255,
					lightL, size, 80.0f, CCoronas::TYPE_NORMAL, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
				CCoronas::RegisterCorona((uintptr)this + 11, 255 * intensity, 255 * intensity, 255 * intensity, 255,
					lightR, size, 80.0f, CCoronas::TYPE_NORMAL, CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON,
					CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
			}
		}
	}

	if (m_bIsLastWagon) {
		lightPos = ((CVehicleModelInfo *)CModelInfo::GetModelInfo(CEntity::GetModelIndex()))
					   ->m_positions[TRAIN_POS_LIGHT_REAR];
		lightR = GetMatrix() * lightPos;
		lightL = lightR;
		lightL -= GetRight() * (2.0f * lightPos.x);

		CCoronas::RegisterCorona((uintptr)this + 12, 255, 0, 0, 255, lightL, 1.0f, 80.0f, CCoronas::TYPE_NORMAL,
			CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
		CCoronas::RegisterCorona((uintptr)this + 13, 255, 0, 0, 255, lightR, 1.0f, 80.0f, CCoronas::TYPE_NORMAL,
			CCoronas::FLARE_NONE, CCoronas::REFLECTION_ON, CCoronas::LOSCHECK_OFF, CCoronas::STREAK_ON, 0.0f);
	}
}

void
CTrain::Render(void)
{
	CEntity::Render();
}

void
CTrain::Init(CTrainData *data)
{
	mspInst = data;
}

void
CTrain::InitTrains()
{
	int32 i;
	CTrain *train;

	if (mspInst == nil)
		Init(nil);

	// El-Train wagons
	float wagonPositions[] = { 0.0f, 20.0f, 0.0f, 20.0f };
	int16 wagonGroup[] = { 0, 0, 1, 1 };
	bool firstWagon[] = { true, false, true, false };
	bool lastWagon[] = { false, true, false, true };

	int trainId;
	CStreaming::LoadAllRequestedModels(false);
	if (CModelInfo::GetModelInfo("train", &trainId))
		CStreaming::RequestModel(trainId, 0);
	CStreaming::LoadAllRequestedModels(false);

	for (i = 0; i < 4; i++) {
		train = new CTrain(MI_TRAIN, PERMANENT_VEHICLE);
		train->GetMatrix().SetTranslate(0.0f, 0.0f, 0.0f);
		train->SetStatus(STATUS_ABANDONED);
		train->bIsLocked = true;
		train->m_fWagonPosition = wagonPositions[i];
		train->m_bIsFirstWagon = firstWagon[i];
		train->m_bIsLastWagon = lastWagon[i];
		train->m_nWagonId = i;
		train->m_nWagonGroup = wagonGroup[i];
		train->m_nCurTrackNode = 0;
#ifdef LCS_PC
		//! @bug no value in the original: the first two vehicles of the pool lie on old data of the heap, 0xB4 and 3,
		//! the others on 0
		train->m_isFarAway = i < 2;
#endif
		CWorld::Add(train);
	}

	// Subway wagons
	float wagonPositions_S[] = { 0.0f, 20.0f, 0.0f, 20.0f, 0.0f, 20.0f, 0.0f, 20.0f };
	int16 wagonGroup_S[] = { 0, 0, 1, 1, 2, 2, 3, 3 };
	bool firstWagon_S[] = { true, false, true, false, true, false, true, false };
	bool lastWagon_S[] = { false, true, false, true, false, true, false, true };
	for (i = 0; i < 8; i++) {
		train = new CTrain(MI_TRAIN, PERMANENT_VEHICLE);
		train->GetMatrix().SetTranslate(0.0f, 0.0f, 0.0f);
		train->SetStatus(STATUS_ABANDONED);
		train->bIsLocked = true;
		train->m_fWagonPosition = wagonPositions_S[i];
		train->m_bIsFirstWagon = firstWagon_S[i];
		train->m_bIsLastWagon = lastWagon_S[i];
		train->m_nWagonId = i;
		train->m_nWagonGroup = wagonGroup_S[i];
		train->m_nCurTrackNode = 0;
		train->m_nTrackId = TRACK_SUBWAY;
		CWorld::Add(train);
	}

	{
		int32 i, j;
		for (i = 0; i < 3; i++) {
			j = 0;
			while (mspInst->pTracks[TRACK_ELTRAIN]->pTrackNodes[j].t < StationDist[i])
				j++;
			mspInst->aStationCoors[i] = CVector(mspInst->pTracks[TRACK_ELTRAIN]->pTrackNodes[j].x,
				mspInst->pTracks[TRACK_ELTRAIN]->pTrackNodes[j].y, mspInst->pTracks[TRACK_ELTRAIN]->pTrackNodes[j].z);
		}
		for (i = 0; i < 4; i++) {
			j = 0;
			while (mspInst->pTracks[TRACK_SUBWAY]->pTrackNodes[j].t < StationDist_S[i])
				j++;
			mspInst->aStationCoors_S[i] = CVector(mspInst->pTracks[TRACK_SUBWAY]->pTrackNodes[j].x,
				mspInst->pTracks[TRACK_SUBWAY]->pTrackNodes[j].y, mspInst->pTracks[TRACK_SUBWAY]->pTrackNodes[j].z);
		}
	}
}

void ProcessTrainAnnouncements();

void
CTrain::UpdateTrains()
{
	int16 i, j;
	float t;

	if (TheCamera.GetPosition().x > 200.0f && TheCamera.GetPosition().x < 1600.0f &&
		TheCamera.GetPosition().y > -1000.0f && TheCamera.GetPosition().y < 500.0f) {
		// Update El-Train
		for (i = 0; i < 2; i++) {
			float time = (float)((CTimer::GetTimeInMilliseconds() + i * 0x10000) & (0x20000 - 1)) / 0x20000;
			t = time * mspInst->pTracks[TRACK_ELTRAIN]->totalDuration;
			// find current frame
			CTrainInterpolationLine *lines = mspInst->pTracks[TRACK_ELTRAIN]->aLineBits;
			for (j = 0; t > lines[j + 1].time; j++)
				;

			switch (mspInst->pTracks[TRACK_ELTRAIN]->aLineBits[j].type) {
			case 0: // standing still
				mspInst->EngineTrackPosition[i] = mspInst->pTracks[TRACK_ELTRAIN]->aLineBits[j].position;
				mspInst->EngineTrackSpeed[i] = 0.0f;
				break;
			case 1: // moving with constant speed
				t -= mspInst->pTracks[TRACK_ELTRAIN]->aLineBits[j].time;
				mspInst->EngineTrackPosition[i] = mspInst->pTracks[TRACK_ELTRAIN]->aLineBits[j].position +
					mspInst->pTracks[TRACK_ELTRAIN]->aLineBits[j].speed * t;
				mspInst->EngineTrackSpeed[i] = mspInst->pTracks[TRACK_ELTRAIN]->aLineBits[j].speed *
					(mspInst->pTracks[TRACK_ELTRAIN]->totalDuration * (1000.0f / 0x20000));
				break;
			case 2: // accelerating/braking
				t -= mspInst->pTracks[TRACK_ELTRAIN]->aLineBits[j].time;
				mspInst->EngineTrackPosition[i] = mspInst->pTracks[TRACK_ELTRAIN]->aLineBits[j].position +
					mspInst->pTracks[TRACK_ELTRAIN]->aLineBits[j].speed * t +
					mspInst->pTracks[TRACK_ELTRAIN]->aLineBits[j].acceleration * t * t;
				mspInst->EngineTrackSpeed[i] =
					(mspInst->pTracks[TRACK_ELTRAIN]->aLineBits[j].speed +
						2.0f * mspInst->pTracks[TRACK_ELTRAIN]->aLineBits[j].acceleration * t) *
					(mspInst->pTracks[TRACK_ELTRAIN]->totalDuration * (1000.0f / 0x20000));
				break;
			}
		}

		ProcessTrainAnnouncements();
	}

	// Update Subway
	for (i = 0; i < 4; i++) {
		float time = (float)((CTimer::GetTimeInMilliseconds() + i * 0x10000) & (0x40000 - 1)) / 0x40000;
		t = time * mspInst->pTracks[TRACK_SUBWAY]->totalDuration;
		// find current frame
		CTrainInterpolationLine *lines = mspInst->pTracks[TRACK_SUBWAY]->aLineBits;
		for (j = 0; t > lines[j + 1].time; j++)
			;

		switch (mspInst->pTracks[TRACK_SUBWAY]->aLineBits[j].type) {
		case 0: // standing still
			mspInst->EngineTrackPosition_S[i] = mspInst->pTracks[TRACK_SUBWAY]->aLineBits[j].position;
			mspInst->EngineTrackSpeed_S[i] = 0.0f;
			break;
		case 1: // moving with constant speed
			t -= mspInst->pTracks[TRACK_SUBWAY]->aLineBits[j].time;
			mspInst->EngineTrackPosition_S[i] = mspInst->pTracks[TRACK_SUBWAY]->aLineBits[j].position +
				mspInst->pTracks[TRACK_SUBWAY]->aLineBits[j].speed * t;
			mspInst->EngineTrackSpeed_S[i] = mspInst->pTracks[TRACK_SUBWAY]->aLineBits[j].speed *
				(mspInst->pTracks[TRACK_SUBWAY]->totalDuration * (1000.0f / 0x40000));
			break;
		case 2: // accelerating/braking
			t -= mspInst->pTracks[TRACK_SUBWAY]->aLineBits[j].time;
			mspInst->EngineTrackPosition_S[i] = mspInst->pTracks[TRACK_SUBWAY]->aLineBits[j].position +
				mspInst->pTracks[TRACK_SUBWAY]->aLineBits[j].speed * t +
				mspInst->pTracks[TRACK_SUBWAY]->aLineBits[j].acceleration * t * t;
			mspInst->EngineTrackSpeed_S[i] = (mspInst->pTracks[TRACK_SUBWAY]->aLineBits[j].speed +
												 2.0f * mspInst->pTracks[TRACK_SUBWAY]->aLineBits[j].acceleration * t) *
				(mspInst->pTracks[TRACK_SUBWAY]->totalDuration * (1000.0f / 0x40000));
			break;
		}
	}
}

void
ProcessTrainAnnouncements() // 0x323258, empty; name from Vice City
{
}

void
CTrain::ProcessControl(void)
{
	if (CMenuManager::m_DisableGfxDetailOption || m_isFarAway && (m_nWagonId + CTimer::GetFrameCounter()) & 0xF)
		return;

	CVector up, fwd, right;
	int16 numTrackNodes;
	float totalLengthOfTrack;
	CTrainNode *trackNodes;
	float *engineTrackPosition;
	float *engineTrackSpeed;

	if (m_nTrackId == TRACK_ELTRAIN) {
		totalLengthOfTrack = mspInst->pTracks[TRACK_ELTRAIN]->totalLength;
		trackNodes = mspInst->pTracks[TRACK_ELTRAIN]->pTrackNodes;
		numTrackNodes = mspInst->pTracks[TRACK_ELTRAIN]->numTrackNodes;
		engineTrackPosition = mspInst->EngineTrackPosition;
		engineTrackSpeed = mspInst->EngineTrackSpeed;
	} else {
		totalLengthOfTrack = mspInst->pTracks[TRACK_SUBWAY]->totalLength;
		trackNodes = mspInst->pTracks[TRACK_SUBWAY]->pTrackNodes;
		numTrackNodes = mspInst->pTracks[TRACK_SUBWAY]->numTrackNodes;
		engineTrackPosition = mspInst->EngineTrackPosition_S;
		engineTrackSpeed = mspInst->EngineTrackSpeed_S;
	}

	float trackPosition = engineTrackPosition[m_nWagonGroup] - m_fWagonPosition;
	if (trackPosition < 0.0f)
		trackPosition += totalLengthOfTrack;

	// Advance current node to appropriate position
	float pos1, pos2;
	pos1 = trackNodes[m_nCurTrackNode].t;
	int16 nextTrackNode = m_nCurTrackNode + 1;
	if (nextTrackNode >= numTrackNodes) {
		nextTrackNode = 0;
		pos2 = totalLengthOfTrack;
	} else
		pos2 = trackNodes[nextTrackNode].t;
	while (trackPosition < pos1 || trackPosition > pos2) {
		m_nCurTrackNode = (m_nCurTrackNode + 1) % numTrackNodes;
		pos1 = trackNodes[m_nCurTrackNode].t;
		nextTrackNode = m_nCurTrackNode + 1;
		if (nextTrackNode >= numTrackNodes) {
			nextTrackNode = 0;
			pos2 = totalLengthOfTrack;
		} else
			pos2 = trackNodes[nextTrackNode].t;
	}
	float dist = trackNodes[nextTrackNode].t - trackNodes[m_nCurTrackNode].t;
	if (dist < 0.0f)
		dist += totalLengthOfTrack;
	float f = (trackPosition - trackNodes[m_nCurTrackNode].t) / dist;
	float posRearX = trackNodes[nextTrackNode].x * f + trackNodes[m_nCurTrackNode].x * (1.0f - f);
	float posRearY = trackNodes[nextTrackNode].y * f + trackNodes[m_nCurTrackNode].y * (1.0f - f);
	float posRearZ = trackNodes[nextTrackNode].z * f + trackNodes[m_nCurTrackNode].z * (1.0f - f);

	if (this == FindPlayerTrain() && CHud::m_ZoneState == 0) {
		int32 i;
		int8 station = -1;
		int32 state = -1;
		float minDist = 99999.9f;
		float nextStationPos;
		if (m_nTrackId != TRACK_ELTRAIN) {
			nextStationPos = 0.0f;
			for (i = 0; i < 4; i++) {
				float stationPos = StationDist_S[i] + 15.0f;
				if (i == 0 && pos1 > StationDist_S[0])
					stationPos =
						trackNodes[mspInst->pTracks[TRACK_SUBWAY]->numTrackNodes - 1].t + StationDist_S[0] + 1.0f;
				float stationDist = stationPos - pos1;
				if (stationDist > 0.0f && stationDist < minDist) {
					minDist = stationDist;
					station = i;
					nextStationPos = stationPos;
				}
			}
			if (trackPosition + 15.0f >
					nextStationPos - (nextStationPos - StationDist_S[station == 0 ? 3 : station - 1]) * 0.5f - 300.0f &&
				trackPosition + 15.0f <
					nextStationPos - (nextStationPos - StationDist_S[station == 0 ? 3 : station - 1]) * 0.5f)
				state = 0;
			else if (trackPosition + 15.0f > nextStationPos - 30.0f && trackPosition + 15.0f < nextStationPos)
				state = 1;
		} else {
			nextStationPos = 0.0f;
			for (i = 0; i < 3; i++) {
				float stationPos = StationDist[i] + 15.0f;
				if (i == 0 && pos1 > StationDist[0])
					stationPos =
						trackNodes[mspInst->pTracks[TRACK_ELTRAIN]->numTrackNodes - 1].t + StationDist[0] + 1.0f;
				float stationDist = stationPos - pos1;
				if (stationDist > 0.0f && stationDist < minDist) {
					minDist = stationDist;
					station = i;
					nextStationPos = stationPos;
				}
			}
			if (trackPosition + 15.0f >
					nextStationPos - (nextStationPos - StationDist[station == 0 ? 2 : station - 1]) * 0.5f - 300.0f &&
				trackPosition + 15.0f <
					nextStationPos - (nextStationPos - StationDist[station == 0 ? 2 : station - 1]) * 0.5f)
				state = 0;
			else if (trackPosition + 15.0f > nextStationPos - 30.0f && trackPosition + 15.0f < nextStationPos)
				state = 1;
		}
		if (station != -1 && state != -1) {
			uint16 string[80];
			uint16 space[8];
			if (state != 0)
				UnicodeStrcpy(string, TheText.Get("TRA_CUR"));
			else
				UnicodeStrcpy(string, TheText.Get("TRA_NEX"));
			AsciiToUnicode(" ", space);
			UnicodeStrcat(string, space);
			if (m_nTrackId != TRACK_ELTRAIN)
				switch (station) {
				case 0: UnicodeStrcat(string, TheText.Get("SUBWAY4")); break;
				case 1: UnicodeStrcat(string, TheText.Get("SUBWAY2")); break;
				case 2: UnicodeStrcat(string, TheText.Get("SUBWAY1")); break;
				case 3: UnicodeStrcat(string, TheText.Get("SUBWAY3")); break;
				}
			else
				switch (station) {
				case 0: UnicodeStrcat(string, TheText.Get("TRAIN_3")); break;
				case 1: UnicodeStrcat(string, TheText.Get("TRAIN_2")); break;
				case 2: UnicodeStrcat(string, TheText.Get("TRAIN_1")); break;
				}
			CFont::SetJustifyOff();
			CFont::SetPropOn();
			CFont::SetBackgroundOff();
			if (CMenuManager::m_PrefsLanguage == 4)
				CFont::SetScale(0.35999998f, 0.73919994f);
			else
				CFont::SetScale(0.45f, 0.73919994f);
			CFont::SetWrapx(480.0f);
			CFont::SetRightJustifyOn();
			CFont::SetRightJustifyWrap(0.0f);
			CFont::SetBackGroundOnlyTextOff();
			CFont::SetDropShadowPosition(2);
			CFont::SetDropColor(CRGBA(0, 0, 0, 255));
			CFont::SetFontStyle(0);
			CFont::SetColor(CRGBA(255, 255, 255, 255));
			CFont::PrintStringFromBottom(470.0f, 268.0f, string);
		}
	}

	// Now same again for the front
	trackPosition += 20.0f;
	if (trackPosition > totalLengthOfTrack)
		trackPosition -= totalLengthOfTrack;
	int16 curTrackNodeFront = m_nCurTrackNode;
	int16 nextTrackNodeFront = curTrackNodeFront + 1;
	pos1 = trackNodes[curTrackNodeFront].t;
	if (nextTrackNodeFront >= numTrackNodes) {
		nextTrackNodeFront = 0;
		pos2 = totalLengthOfTrack;
	} else
		pos2 = trackNodes[nextTrackNodeFront].t;
	while (trackPosition < pos1 || trackPosition > pos2) {
		curTrackNodeFront = (curTrackNodeFront + 1) % numTrackNodes;
		nextTrackNodeFront = curTrackNodeFront + 1;
		pos1 = trackNodes[curTrackNodeFront].t;
		if (nextTrackNodeFront >= numTrackNodes) {
			nextTrackNodeFront = 0;
			pos2 = totalLengthOfTrack;
		} else
			pos2 = trackNodes[nextTrackNodeFront].t;
	}
	dist = trackNodes[nextTrackNodeFront].t - trackNodes[curTrackNodeFront].t;
	if (dist < 0.0f)
		dist += totalLengthOfTrack;
	f = (trackPosition - trackNodes[curTrackNodeFront].t) / dist;
	float posFrontX = trackNodes[nextTrackNodeFront].x * f + trackNodes[curTrackNodeFront].x * (1.0f - f);
	float posFrontY = trackNodes[nextTrackNodeFront].y * f + trackNodes[curTrackNodeFront].y * (1.0f - f);
	float posFrontZ = trackNodes[nextTrackNodeFront].z * f + trackNodes[curTrackNodeFront].z * (1.0f - f);

	// Now set matrix
	px = (posRearX + posFrontX) * 0.5f;
	py = (posRearY + posFrontY) * 0.5f;
	pz = (posRearZ + posFrontZ) * 0.5f;
	fwd = CVector(posFrontX - posRearX, posFrontY - posRearY, posFrontZ - posRearZ);
	fwd.Normalise();
	up = CVector(0.0f, 0.0f, 1.0f);
	right = CrossProduct(fwd, up);
	right.Normalise();
	up = CrossProduct(right, fwd);
	rx = right.x;
	ry = right.y;
	rz = right.z;
	ux = up.x;
	uy = up.y;
	uz = up.z;
	fx = fwd.x;
	fy = fwd.y;
	fz = fwd.z;

	// Set speed
	m_vecMoveSpeed = CVector(fwd.x * engineTrackSpeed[m_nWagonGroup] / 60.0f,
		fwd.y * engineTrackSpeed[m_nWagonGroup] / 60.0f, fwd.z * engineTrackSpeed[m_nWagonGroup] / 60.0f);
	m_fSpeed = engineTrackSpeed[m_nWagonGroup] / 60.0f;
	m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);

	if (engineTrackSpeed[m_nWagonGroup] > 0.001f) {
		SetStatus(STATUS_TRAIN_MOVING);
		m_bTrainStopping = false;
		m_bProcessDoor = true;
	} else {
		SetStatus(STATUS_TRAIN_NOT_MOVING);
		m_bTrainStopping = true;
	}

	if (SQR(posFrontX - TheCamera.GetPosition().x) + SQR(posFrontY - TheCamera.GetPosition().y) < SQR(250.0f))
		m_isFarAway = false;
	else
		m_isFarAway = true;

	if (m_fWagonPosition == 20.0f && m_fSpeed > 0.0001f)
		if (Abs(TheCamera.GetPosition().z - pz) < 15.0f)
			CPad::GetPad(0)->StartShake_Train(px, py);

	uint32 time = CTimer::GetTimeInMilliseconds();
	float timeLeft;
	if (m_bProcessDoor)
		switch (m_nDoorState) {
		case TRAIN_DOOR_CLOSED:
			if (m_bTrainStopping) {
				m_nDoorTimer = time + 1000;
				m_nDoorState = TRAIN_DOOR_OPENING;
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_TRAIN_DOOR_CLOSE, 0.0f);
			}
			break;

		case TRAIN_DOOR_OPENING:
			if (time < m_nDoorTimer) {
				timeLeft = (m_nDoorTimer - time);
				OpenTrainDoor(1.0f - timeLeft / 1000.0f);
			} else {
				OpenTrainDoor(1.0f);
				m_nDoorState = TRAIN_DOOR_OPEN;
			}
			break;

		case TRAIN_DOOR_OPEN:
			if (!m_bTrainStopping) {
				m_nDoorTimer = time + 1000;
				m_nDoorState = TRAIN_DOOR_CLOSING;
				DMAudio.PlayOneShot(m_audioEntityId, SOUND_TRAIN_DOOR_OPEN, 0.0f);
			}
			break;

		case TRAIN_DOOR_CLOSING:
			if (time < m_nDoorTimer) {
				timeLeft = (m_nDoorTimer - time);
				OpenTrainDoor(timeLeft / 1000.0f);
			} else {
				OpenTrainDoor(0.0f);
				m_nDoorState = TRAIN_DOOR_CLOSED;
				m_bProcessDoor = false;
			}
			break;
		}

	GetMatrix().UpdateRW();
	UpdateRslNode();
	RemoveAndAdd();

	bIsStuck = false;
	SetIsInSafePosition(true);
	bWasPostponed = false;

	// request/remove model
	if (!m_isFarAway) {
		if (CStreaming::HasModelLoaded(MI_TRAIN)) {
			if (m_rslObject == nil) {
				m_modelIndex = -1;
				SetModelIndex(MI_TRAIN);
			}
		} else {
			if (FindPlayerCoors().z * GetPosition().z >= 0.0f)
				CStreaming::RequestModel(MI_TRAIN, STREAMFLAGS_DEPENDENCY);
		}
	} else {
		if (m_rslObject)
			DeleteRslObject();
	}

	// Hit stuff
	if (m_bIsFirstWagon && GetStatus() == STATUS_TRAIN_MOVING) {
		CVector front = GetPosition() +
			GetForward() * CModelInfo::GetModelInfo(CEntity::GetModelIndex())->GetColModel()->boundingBox.max.y;
		front += m_vecMoveSpeed * CTimer::GetTimeStep();

		int x, xmin, xmax;
		int y, ymin, ymax;

		xmin = Max(GetSectorIndexX(front.x - 3.0f), 0);
		ymin = Max(GetSectorIndexY(front.y - 3.0f), 0);
		xmax = Min(GetSectorIndexX(front.x + 3.0f), NUMSECTORS_X - 1);
		ymax = Min(GetSectorIndexY(front.y + 3.0f), NUMSECTORS_Y - 1);

		CWorld::AdvanceCurrentScanCode();

		for (y = ymin; y <= ymax; y++)
			for (x = xmin; x <= xmax; x++) {
				CSector *s = CWorld::GetSector(x, y);
				TrainHitStuff(s->m_lists[ENTITYLIST_VEHICLES]);
				TrainHitStuff(s->m_lists[ENTITYLIST_VEHICLES_OVERLAP]);
				TrainHitStuff(s->m_lists[ENTITYLIST_PEDS]);
				TrainHitStuff(s->m_lists[ENTITYLIST_PEDS_OVERLAP]);
			}
	}
}

void
CTrain::TrainHitStuff(CPtrList &list)
{
	CPtrNode *node = list.first;
	while (node) {
		CPhysical *phys = (CPhysical *)node->item;
		node = node->next;
		if (phys != this && Abs(GetPosition().z - phys->GetPosition().z) < 1.5f) {
			phys->bHitByTrain = true;
			phys->m_nStaticFrames = 0;
			phys->SetUseCollisionRecords(true);
		}
	}
}

void
CTrain::OpenTrainDoor(float ratio)
{
	if (m_rslObject == nil)
		return;

	CMatrix doorL(RslNodeGetMatrix(m_aTrainNodes[TRAIN_DOOR_LHS]));
	CMatrix doorR(RslNodeGetMatrix(m_aTrainNodes[TRAIN_DOOR_RHS]));
	CVector posL = doorL.GetPosition();
	CVector posR = doorR.GetPosition();

	bool isClosed = false;
	if (Doors[0].IsClosed())
		isClosed = true;
	Doors[0].Open(ratio);
	Doors[1].Open(ratio);

	//! GUESS: only the tests are left in the machine code; Vice City plays the sounds of the door here
	if (isClosed && Doors[0].GetPosn() != Doors[0].RetTranslationWhenClosed()) {}
	if (!isClosed && ratio == 0.0f) {}

	posL.y = Doors[0].GetPosn();
	posR.y = Doors[1].GetPosn();

	doorL.SetTranslate(posL);
	doorR.SetTranslate(posR);

	doorL.UpdateRW();
	doorR.UpdateRW();
}

void
CTrain::AddPassenger(CPed *ped)
{
	if ((ped->m_vehDoor == TRAIN_POS_LEFT_ENTRY || ped->m_vehDoor == TRAIN_POS_MID_ENTRY ||
			ped->m_vehDoor == TRAIN_POS_RIGHT_ENTRY) &&
		pPassengers[ped->m_vehDoor] == nil) {
		pPassengers[ped->m_vehDoor] = ped;
		m_nNumPassengers++;
	} else {
		for (int32 i = 0; i < 5; i++) {
			if (pPassengers[i] == nil) {
				pPassengers[i] = ped;
				m_nNumPassengers++;
				break;
			}
		}
	}
}

CTrainNode *
CTrain::GetNearestTrainNode(CVector pos)
{
	CVector best(9999.0f, 9999.0f, 9999.0f);
	int32 node = -1;
	int32 track = -1;
	int32 i;

	if (mspInst->pTracks[TRACK_ELTRAIN])
		for (i = 0; i < mspInst->pTracks[TRACK_ELTRAIN]->numTrackNodes; i++) {
			CVector nodePos(mspInst->pTracks[TRACK_ELTRAIN]->pTrackNodes[i].x,
				mspInst->pTracks[TRACK_ELTRAIN]->pTrackNodes[i].y, mspInst->pTracks[TRACK_ELTRAIN]->pTrackNodes[i].z);
			CVector dist = nodePos - pos;
			bool closer = dist.MagnitudeSqr() < best.MagnitudeSqr();
			if (closer) {
				best = nodePos - pos;
				node = i;
				track = TRACK_ELTRAIN;
			}
		}
	if (mspInst->pTracks[TRACK_SUBWAY])
		for (i = 0; i < mspInst->pTracks[TRACK_SUBWAY]->numTrackNodes; i++) {
			CVector nodePos(mspInst->pTracks[TRACK_SUBWAY]->pTrackNodes[i].x,
				mspInst->pTracks[TRACK_SUBWAY]->pTrackNodes[i].y, mspInst->pTracks[TRACK_SUBWAY]->pTrackNodes[i].z);
			CVector dist = nodePos - pos;
			bool closer = dist.MagnitudeSqr() < best.MagnitudeSqr();
			if (closer) {
				best = nodePos - pos;
				node = i;
				track = TRACK_SUBWAY;
			}
		}

	if (node != -1 && track != -1)
		return &mspInst->pTracks[track]->pTrackNodes[node];
	return nil;
}
