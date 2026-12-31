#include "garages.h"
#include "world.h"
#include "pools.h"
#include "timer.h"
#include "camera.h"
#include "streaming.h"
#include "hud.h"
#include "text.h"
#include "font.h"
#include "statlines.h"
#include "stats.h"
#include "messages.h"
#include "dmaudio.h"
#include "particle.h"
#include "general.h"
#include "modelinfo.h"
#include "modelindices.h"
#include "ped.h"
#include "vehicle.h"
#include "object.h"
#include "playerinfo.h"
#include "radar.h"
#include "game.h"
#include "entityext.h"
#include "script.h"
#include "debug.h"

#define ROTATED_DOOR_OPEN_SPEED 0.015f
#define ROTATED_DOOR_CLOSE_SPEED 0.02f
#define DEFAULT_DOOR_OPEN_SPEED 0.035f
#define DEFAULT_DOOR_CLOSE_SPEED 0.04f
#define CRUSHER_CRANE_SPEED 0.005f
#define HIDEOUT_DOOR_SPEED_COEFFICIENT 1.7f

#define DISTANCE_TO_CALL_OFF_CHASE 50.0f
#define DISTANCE_FOR_MRWHOOP_HACK 0.5f
#define DISTANCE_TO_ACTIVATE_GARAGE 8.0f
#define DISTANCE_TO_ACTIVATE_KEEPCAR_GARAGE 17.0f
#define DISTANCE_TO_CLOSE_MISSION_GARAGE 30.0f
#define DISTANCE_TO_CLOSE_COLLECTCARS_GARAGE 40.0f
#define DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_ON_FOOT 3.2f
#define DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_IN_CAR 15.0f
#define DISTANCE_TO_FORCE_CLOSE_HIDEOUT_GARAGE 70.0f
#define DISTANCE_TO_OPEN_HIDEOUT_GARAGE_ON_FOOT 2.8f
#define DISTANCE_TO_OPEN_HIDEOUT_GARAGE_IN_CAR 10.0f
#define DISTANCE_TO_SHOW_HIDEOUT_MESSAGE 5.0f

#define RESPRAY_PRICE 100
#define BOMB_PRICE 500
#define FREE_RESPRAY_HEALTH_THRESHOLD 970.0f
#define NUM_PARTICLES_IN_RESPRAY 200
#define RESPRAY_CENTERING_COEFFICIENT 0.4f
#define KGS_OF_EXPLOSIVES_IN_BOMB 10
#define ENGINE_STATUS_ON_FIRE 225
#define AEHANDLE_NONE_GARAGE (-5)
#define GARAGE_CENTER_X ((m_fInfX + m_fSupX) / 2)
#define GARAGE_CENTER_Y ((m_fInfY + m_fSupY) / 2)
#define SQR(x) ((x) * (x))

static int32 hGarages = AEHANDLE_NONE_GARAGE;
static uint32 GarageToBeTidied = 0;

int32 CGarages::CrushedCarId;
uint8 CGarages::CrushedCarReward;
uint32 CGarages::NumGarages;
uint32 CGarages::MessageEndTime;
uint32 CGarages::MessageStartTime;
bool CGarages::PlayerInGarage;
bool CGarages::BombsAreFree;
int32 CGarages::CarsCollected;
int32 CGarages::BankVansCollected;
int32 CGarages::PoliceCarsCollected;
uint32 CGarages::LastTimeHelpMessage;
bool CGarages::bCamShouldBeOutside;
bool CGarages::RespraysAreFree;
int32 CGarages::MessageNumberInString2;
char CGarages::MessageIDString[8];
int32 CGarages::MessageNumberInString;

extern const int32 gaCarsToCollectInCraigsGarages[TOTAL_COLLECTCARS_GARAGES][TOTAL_COLLECTCARS_CARS]; // 0x38E310

//! MAYBE: a helper of ours, whether the original had one is not known
inline bool
IsHideOutGarage(uint8 type)
{
	return type >= GARAGE_HIDEOUT_ONE && type <= GARAGE_HIDEOUT_THREE || type == GARAGE_HIDEOUT_FOUR ||
		type == GARAGE_HIDEOUT_FIVE || type == GARAGE_HIDEOUT_SIX || type == GARAGE_HIDEOUT_SEVEN ||
		type == GARAGE_HIDEOUT_EIGHT || type == GARAGE_HIDEOUT_NINE || type == GARAGE_HIDEOUT_TEN ||
		type == GARAGE_HIDEOUT_ELEVEN || type == GARAGE_HIDEOUT_TWELVE;
}

void
CGarages::Init()
{
	CrushedCarId = -1;
	CrushedCarReward = 1;
	NumGarages = 0;
	MessageEndTime = 0;
	MessageStartTime = 0;
	PlayerInGarage = false;
	BombsAreFree = false;
	CarsCollected = 0;
	BankVansCollected = 0;
	PoliceCarsCollected = 0;
	CarTypesCollected[0] = 0;
	CarTypesCollected[1] = 0;
	CarTypesCollected[2] = 0;
	CarTypesCollected[3] = 0;
	CrushedCarId = -1;
	LastTimeHelpMessage = 0;
	CrushedCarReward = 1;
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		for (int j = 0; j < TOTAL_HIDEOUT_GARAGES; j++)
			aCarsInSafeHouse[j][i].m_nModelIndex = 0;
	}
	hGarages = DMAudio.CreateEntity(AUDIOTYPE_GARAGE, (void *)1);
	if (hGarages >= 0)
		DMAudio.SetEntityStatus(hGarages, true);
}

void
CGarages::Shutdown()
{
	NumGarages = 0;
	if (hGarages < 0)
		return;
	DMAudio.DestroyEntity(hGarages);
	hGarages = AEHANDLE_NONE_GARAGE;
}

void
CGarages::Update()
{
	bCamShouldBeOutside = false;
	TheCamera.pToGarageWeAreIn = nil;
	TheCamera.pToGarageWeAreInForHackAvoidFirstPerson = nil;
	for (int i = 0; i < NUM_GARAGES; i++) {
		if (aGarages[i].m_eGarageType != GARAGE_NONE)
			aGarages[i].Update();
	}
	if ((CTimer::m_FrameCounter & 0xF) != 0xC)
		return;
	if (++GarageToBeTidied >= NUM_GARAGES)
		GarageToBeTidied = 0;
	CGarage *pGarage = &aGarages[GarageToBeTidied];
	if (pGarage->m_eGarageType == GARAGE_NONE)
		return;
	bool bFarAway = false;
	if (__builtin_fabsf(TheCamera.GetPosition().x - pGarage->m_fInfX) > 40.0f ||
		__builtin_fabsf(TheCamera.GetPosition().y - pGarage->m_fInfY) > 40.0f)
		bFarAway = true;
	if (bFarAway)
		aGarages[GarageToBeTidied].TidyUpGarage();
	else
		aGarages[GarageToBeTidied].TidyUpGarageClose();
}

int16
CGarages::AddOne(
	float X1, float Y1, float Z1, float X2, float Y2, float X3, float Y3, float Z2, uint8 type, uint32 targetId)
{
	CGarage *pGarage = &aGarages[NumGarages];
	pGarage->m_fInfX = MinOp(X2 + X3 - X1, MinA(MinOp(X2, X1), X3));
	pGarage->m_fSupX = MaxOp(X2 + X3 - X1, MaxOp(X3, MaxOp(X2, X1)));
	pGarage->m_fInfY = MinOp(Y2 + Y3 - Y1, MinOp(Y3, MinOp(Y2, Y1)));
	pGarage->m_fSupY = MaxOp(Y2 + Y3 - Y1, MaxOp(Y3, MaxOp(Y2, Y1)));
	pGarage->m_nMaxStoredCars = NUM_GARAGE_STORED_CARS;
	pGarage->m_vecCorner1.x = X1;
	pGarage->m_vecCorner1.y = Y1;
	pGarage->m_vecCorner1.z = Z1;
	pGarage->m_fSupZ = Z2;
	pGarage->m_vDir1.x = X2 - X1;
	pGarage->m_vDir1.y = Y2 - Y1;
	pGarage->m_vDir2.x = X3 - X1;
	pGarage->m_vDir2.y = Y3 - Y1;
	pGarage->m_fDir1Len = sqrtf(SQR(X2 - X1) + SQR(Y2 - Y1));
	pGarage->m_fDir2Len = sqrtf(SQR(X3 - X1) + SQR(Y3 - Y1));
	pGarage->m_vDir1.x /= pGarage->m_fDir1Len;
	pGarage->m_vDir1.y /= pGarage->m_fDir1Len;
	pGarage->m_vDir2.x /= pGarage->m_fDir2Len;
	pGarage->m_vDir2.y /= pGarage->m_fDir2Len;
	pGarage->m_pDoor1 = nil;
	pGarage->m_pDoor2 = nil;
	pGarage->m_fDoor1Z = Z1;
	pGarage->m_fDoor2Z = Z1;
	pGarage->m_eGarageType = type;
	pGarage->m_bRecreateDoorOnNextRefresh = false;
	pGarage->m_bRotatedDoor = false;
	pGarage->m_bCameraFollowsPlayer = false;
	pGarage->m_nTimeToStartAction = 0;
	pGarage->unk_4 = false;
	pGarage->m_nTargetModelIndex = targetId;
	pGarage->m_bCollectedCarsState = 0;
	pGarage->m_bDeactivated = false;
	pGarage->m_bResprayHappened = false;
	pGarage->unk_F0 = false;
	pGarage->unk_FC = false;
	pGarage->m_bDoorsInitialised = false;
	aGarages[NumGarages].m_bDoorsInitialised = InitDoorGubbins(NumGarages, type);
	return NumGarages++;
}

uint8
CGarages::InitDoorGubbins(uint32 garage, uint8 type)
{
	CGarage *pGarage = &aGarages[garage];
	pGarage->RefreshDoorPointers(true);
	if (pGarage->m_pDoor1) {
		pGarage->m_fDoor1Z = pGarage->m_pDoor1->GetPosition().z;
		pGarage->m_fDoor1X = pGarage->m_pDoor1->GetPosition().x;
		pGarage->m_fDoor1Y = pGarage->m_pDoor1->GetPosition().y;
	}
	if (pGarage->m_pDoor2) {
		pGarage->m_fDoor2Z = pGarage->m_pDoor2->GetPosition().z;
		pGarage->m_fDoor2X = pGarage->m_pDoor2->GetPosition().x;
		pGarage->m_fDoor2Y = pGarage->m_pDoor2->GetPosition().y;
	}
	if (pGarage->m_pDoor1)
		pGarage->m_fDoorHeight = FindDoorHeightForMI(pGarage->m_pDoor1->GetModelIndex());
	else
		pGarage->m_fDoorHeight = 4.0f;
	{
		CGarage *pThis = &aGarages[garage];
		pThis->m_fDoorPos = 0.0f;
		pThis->m_eGarageState = GS_FULLYCLOSED;
	}
	switch (type) {
	case GARAGE_MISSION:
	case GARAGE_COLLECTORSITEMS:
	case GARAGE_COLLECTSPECIFICCARS:
	case GARAGE_COLLECTCARS_1:
	case GARAGE_COLLECTCARS_2:
	case GARAGE_COLLECTCARS_3:
	case GARAGE_FORCARTOCOMEOUTOF:
	case GARAGE_MISSION_KEEPCAR:
	case GARAGE_FOR_SCRIPT_TO_OPEN:
	case GARAGE_HIDEOUT_ONE:
	case GARAGE_HIDEOUT_TWO:
	case GARAGE_HIDEOUT_THREE:
	case GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE:
	case GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR:
	case GARAGE_MISSION_KEEPCAR_REMAINCLOSED:
	case GARAGE_COLLECTCARS_4:
	case GARAGE_FOR_SCRIPT_TO_OPEN_FOR_CAR:
	case GARAGE_HIDEOUT_FOUR:
	case GARAGE_HIDEOUT_FIVE:
	case GARAGE_HIDEOUT_SIX:
	case GARAGE_HIDEOUT_SEVEN:
	case GARAGE_HIDEOUT_EIGHT:
	case GARAGE_HIDEOUT_NINE:
	case GARAGE_HIDEOUT_TEN:
	case GARAGE_HIDEOUT_ELEVEN:
	case GARAGE_HIDEOUT_TWELVE: {
		CGarage *pThis = &aGarages[garage];
		pThis->m_eGarageState = GS_FULLYCLOSED;
		pThis->m_fDoorPos = 0.0f;
		break;
	}
	case GARAGE_BOMBSHOP1:
	case GARAGE_BOMBSHOP2:
	case GARAGE_BOMBSHOP3:
	case GARAGE_RESPRAY:
	case GARAGE_60SECONDS: {
		CGarage *pThis = &aGarages[garage];
		pThis->m_eGarageState = GS_OPENED;
		pThis->m_fDoorPos = pThis->m_fDoorHeight;
		break;
	}
	case GARAGE_CRUSHER: {
		CGarage *pThis = &aGarages[garage];
		pThis->m_eGarageState = GS_OPENED;
		pThis->m_fDoorPos = HALFPI;
		break;
	}
	}
	if (type == GARAGE_CRUSHER)
		aGarages[garage].UpdateCrusherAngle();
	else
		aGarages[garage].UpdateDoorsHeight();
	CGarage *pThis = &aGarages[garage];
	return pThis->m_fDoorHeight > 0.0f;
}

void
CGarages::SetupAnyGaragesForThisIsland()
{
	for (uint32 i = 0; i < NumGarages; i++) {
		if (!aGarages[i].m_bDoorsInitialised)
			aGarages[i].m_bDoorsInitialised = InitDoorGubbins(i, aGarages[i].m_eGarageType);
	}
}

void
CGarages::ChangeGarageType(int16 garage, uint8 type, uint32 mi)
{
	CGarage *pGarage = &aGarages[garage];
	pGarage->m_eGarageType = type;
	pGarage->m_nTargetModelIndex = mi;
	pGarage->m_eGarageState = GS_FULLYCLOSED;
}

void
CGarages::LockGarage(int16 garage, bool bLock)
{
	CGarage *pGarage = &aGarages[garage];
	pGarage->m_bLocked = bLock;
	if (bLock) {
		pGarage->m_fDoorPos = 0.0f;
		pGarage->m_eGarageState = GS_FULLYCLOSED;
		pGarage->m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + 2000;
		pGarage->UpdateDoorsHeight();
	} else
		pGarage->m_eGarageState = GS_OPENING;
}

#ifdef LCS_PC
bool
CGarage::IsDoorThere(int32 n) const // the tests of RefreshDoorPointers, which runs only while the door moves
{
	CEntity *door = n == 1 ? m_pDoor1 : m_pDoor2;
	const uint8 id = n == 1 ? m_bDoor1PoolIndex : m_bDoor2PoolIndex;
	if (door == nil)
		return false;
	if (n == 1 ? m_bDoor1IsDummy : m_bDoor2IsDummy)
		return !CPools::GetDummyPool()->GetIsFree(CPools::GetDummyPool()->GetJustIndex_NoFreeAssert((CDummy *)door)) &&
			id == (CPools::GetDummyPool()->GetIndex((CDummy *)door) & 0x7F);
	return !CPools::GetObjectPool()->GetIsFree(CPools::GetObjectPool()->GetJustIndex_NoFreeAssert((CObject *)door)) &&
		id == (CPools::GetObjectPool()->GetIndex((CObject *)door) & 0x7F);
}
#endif

//! MAYBE: a helper of ours, whether the original had one is not known
static inline const RslRGBA &
GetVehicleColour(uint8 index)
{
	return CVehicleModelInfo::mspInfo->vehicleColourTable[index];
}

void
CGarage::Update()
{
	float distance;
	if (m_eGarageType != GARAGE_CRUSHER) {
		switch (m_eGarageState) {
		case GS_FULLYCLOSED:
		case GS_OPENED:
		case GS_CLOSING:
		case GS_OPENING:
		case GS_OPENEDCONTAINSCAR:
		case GS_CLOSEDCONTAINSCAR:
			if (FindPlayerPed() && !m_bCameraFollowsPlayer) {
				CVehicle *pVehicle = FindPlayerVehicle();
				if (IsEntityEntirelyInside3D(FindPlayerPed(), 0.25f) == true) {
					TheCamera.pToGarageWeAreIn = this;
					CGarages::bCamShouldBeOutside = true;
				}
				if (pVehicle) {
					if (!IsEntityEntirelyOutside(pVehicle, 0.0f))
						TheCamera.pToGarageWeAreInForHackAvoidFirstPerson = this;
					if (pVehicle->GetModelIndex() == MI_MRWHOOP) {
						CVector pos = pVehicle->GetPosition();
						bool bInside = false;
						if (pos.x > m_fInfX - DISTANCE_FOR_MRWHOOP_HACK &&
							pos.x < m_fSupX + DISTANCE_FOR_MRWHOOP_HACK &&
							pos.y > m_fInfY - DISTANCE_FOR_MRWHOOP_HACK && pos.y < m_fSupY + DISTANCE_FOR_MRWHOOP_HACK)
							bInside = true;
						if (bInside) {
							CGarages::bCamShouldBeOutside = true;
							TheCamera.pToGarageWeAreIn = this;
						}
					}
				}
			}
			break;
		default: break;
		}
	}
	if (m_bDeactivated && m_eGarageState == GS_FULLYCLOSED)
		return;
	if (m_bRotatedDoor) {
		if (m_eGarageState == GS_OPENING) {
			if (m_pDoor1 PC_ONLY(&&IsDoorThere(1))) {
				if (FindPlayerPed()->m_pCurrentPhysSurface == m_pDoor1)
					m_pDoor1->SetUsesCollision(false);
			}
			if (m_pDoor2 PC_ONLY(&&IsDoorThere(2))) {
				if (FindPlayerPed()->m_pCurrentPhysSurface == m_pDoor2)
					m_pDoor2->SetUsesCollision(false);
			}
		} else if (m_eGarageState == GS_OPENED) {
			if (m_pDoor1 PC_ONLY(&&IsDoorThere(1)))
				m_pDoor1->SetUsesCollision(true);
			if (m_pDoor2 PC_ONLY(&&IsDoorThere(2)))
				m_pDoor2->SetUsesCollision(true);
		}
	}
	switch (m_eGarageType) {
	case GARAGE_RESPRAY:
		switch (m_eGarageState) {
		case GS_OPENED:
			m_fDoorPos = m_fDoorHeight;
			if (IsStaticPlayerCarEntirelyInside()) {
				if (CGarages::IsCarSprayable((CAutomobile *)FindPlayerVehicle())) {
					if (CWorld::Players[CWorld::PlayerInFocus].m_nMoney >= RESPRAY_PRICE || CGarages::RespraysAreFree) {
						m_eGarageState = GS_CLOSING;
						CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
						FindPlayerPed()->m_Wanted.m_bIgnoredByCops = true;
					} else {
						CGarages::TriggerMessage("GA_3", -1, 4000, -1);
						m_eGarageState = GS_OPENEDCONTAINSCAR;
						DMAudio.PlayFrontEndSound(SOUND_GARAGE_NO_MONEY, 1);
					}
				} else {
					CGarages::TriggerMessage("GA_1", -1, 4000, -1);
					m_eGarageState = GS_OPENEDCONTAINSCAR;
					DMAudio.PlayFrontEndSound(SOUND_GARAGE_BAD_VEHICLE, 1);
				}
			}
			if (FindPlayerVehicle()) {
				if (CalcDistToGarageRectangleSquared(FindPlayerVehicle()->GetPosition().x,
						FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
					CWorld::CallOffChaseForArea(m_fInfX - DISTANCE_TO_CALL_OFF_CHASE,
						m_fInfY - DISTANCE_TO_CALL_OFF_CHASE, m_fSupX + DISTANCE_TO_CALL_OFF_CHASE,
						m_fSupY + DISTANCE_TO_CALL_OFF_CHASE);
			}
			break;
		case GS_CLOSING:
			if (FindPlayerVehicle())
				ThrowCarsNearDoorOutOfGarage(FindPlayerVehicle());
			m_fDoorPos = MaxF(m_fDoorPos -
					(m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
				0.0f);
			if (m_fDoorPos == 0.0f) {
				m_eGarageState = GS_FULLYCLOSED;
				m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + 2000;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
				CStats::CheckPointReachedSuccessfully();
			}
			UpdateDoorsHeight();
			if (FindPlayerVehicle()) {
				((CAutomobile *)FindPlayerVehicle())->m_fFireBlowUpTimer = 0.0f;
				FindPlayerVehicle()->m_bGarageTurnedLightsOff = true;
			}
			CWorld::CallOffChaseForArea(m_fInfX - DISTANCE_TO_CALL_OFF_CHASE, m_fInfY - DISTANCE_TO_CALL_OFF_CHASE,
				m_fSupX + DISTANCE_TO_CALL_OFF_CHASE, m_fSupY + DISTANCE_TO_CALL_OFF_CHASE);
			break;
		case GS_FULLYCLOSED:
			m_fDoorPos = 0.0f;
			if (CTimer::GetTimeInMilliseconds() > m_nTimeToStartAction) {
				bool bTakeMoney, bChangedColour;
				m_eGarageState = GS_OPENING;
				bTakeMoney = false;
				DMAudio.PlayFrontEndSound(SOUND_GARAGE_OPENING, 1);
				if (FindPlayerPed()->m_Wanted.m_nWantedLevel != 0) {
					bTakeMoney = true;
					CStats::WantedStarsEvaded += FindPlayerPed()->m_Wanted.m_nWantedLevel;
					FindPlayerPed()->m_Wanted.m_nMinChaos = FindPlayerPed()->m_Wanted.m_nChaos;
					FindPlayerPed()->m_Wanted.m_nMinWantedLevel = FindPlayerPed()->m_Wanted.m_nWantedLevel;
					FindPlayerPed()->m_Wanted.m_nMinLevelSetTime = CTimer::GetTimeInMilliseconds();
					FindPlayerPed()->m_Wanted.m_nChaos = 0;
					FindPlayerPed()->m_Wanted.m_nWantedLevel = 0;
					FindPlayerPed()->m_Wanted.ResetPolicePursuit();
				}
				CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
				FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
				if (FindPlayerVehicle() &&
					(FindPlayerVehicle()->IsCar() || FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BIKE)) {
					if (FindPlayerVehicle()->m_fHealth < FREE_RESPRAY_HEALTH_THRESHOLD)
						bTakeMoney = true;
					FindPlayerVehicle()->m_fHealth = 1000.0f;
					if (FindPlayerVehicle()->IsCar()) {
						((CAutomobile *)FindPlayerVehicle())->m_fFireBlowUpTimer = 0.0f;
						((CAutomobile *)FindPlayerVehicle())->Fix();
					} else {
						((CBike *)FindPlayerVehicle())->m_fFireBlowUpTimer = 0.0f;
						((CBike *)FindPlayerVehicle())->Fix();
					}
					FindPlayerVehicle()->m_nDoorLock = CARLOCK_UNLOCKED;
					++CStats::Sprayings;
					if (FindPlayerVehicle()->GetUp().z < 0.0f) {
						FindPlayerVehicle()->ux = -FindPlayerVehicle()->ux;
						FindPlayerVehicle()->uy = -FindPlayerVehicle()->uy;
						FindPlayerVehicle()->uz = -FindPlayerVehicle()->uz;
						FindPlayerVehicle()->rx = -FindPlayerVehicle()->rx;
						FindPlayerVehicle()->ry = -FindPlayerVehicle()->ry;
						FindPlayerVehicle()->rz = -FindPlayerVehicle()->rz;
					}
					bChangedColour = false;
					bool bCanChangeColour = true;
					if (FindPlayerVehicle()->IsCar()) {
						if (((CAutomobile *)FindPlayerVehicle())->bFixedColour)
							bCanChangeColour = false;
					}
					if (FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BIKE) {
						if (((CBike *)FindPlayerVehicle())->m_bike_flag01)
							bCanChangeColour = false;
					}
					if (bCanChangeColour) {
						uint8 colour1, colour2;
						uint16 attempt;
						((CVehicleModelInfo *)CModelInfo::GetModelInfo(FindPlayerVehicle()->GetModelIndex()))
							->ChooseVehicleColour(colour1, colour2);
						for (attempt = 0; attempt < 10; attempt++) {
							if (FindPlayerVehicle()->m_currentColour1 != colour1 ||
								FindPlayerVehicle()->m_currentColour2 != colour2)
								break;
							((CVehicleModelInfo *)CModelInfo::GetModelInfo(FindPlayerVehicle()->GetModelIndex()))
								->ChooseVehicleColour(colour1, colour2);
						}
						bChangedColour = attempt < 10;
						FindPlayerVehicle()->m_currentColour1 = colour1;
						FindPlayerVehicle()->m_currentColour2 = colour2;
						if (bChangedColour) {
							// the paint is sprayed from the middle of the side that is nearest to the camera
							CVector aCorners[4];
							aCorners[0] = CVector(m_fInfX, m_fInfY, 0.0f);
							aCorners[1] = CVector(m_fInfX, m_fSupY, 0.0f);
							aCorners[2] = CVector(m_fSupX, m_fInfY, 0.0f);
							aCorners[3] = CVector(m_fSupX, m_fSupY, 0.0f);
							CVector aSides[4];
							aSides[0] = aCorners[0] + CVector((m_fSupX - m_fInfX) * 0.5f, 0.0f, 0.0f);
							aSides[1] = aCorners[0] + CVector(0.0f, (m_fSupY - m_fInfY) * 0.5f, 0.0f);
							aSides[2] = aCorners[0] + CVector((m_fSupX - m_fInfX) * 0.5f, m_fSupY - m_fInfY, 0.0f);
							aSides[3] = aCorners[0] + CVector(m_fSupX - m_fInfX, (m_fSupY - m_fInfY) * 0.5f, 0.0f);
							CVector centre((m_fInfX + m_fSupX) * 0.5f, (m_fInfY + m_fSupY) * 0.5f, 0.0f);
							CVector camPos = TheCamera.GetPosition();
							int nearestCorner = 0;
							int nearestSide = 0;
							for (int i = 1; i < 4; i++) {
								if ((aCorners[nearestCorner] - camPos).MagnitudeSqr() >
									(aCorners[i] - camPos).MagnitudeSqr())
									nearestCorner = i;
								if ((aSides[nearestSide] - camPos).MagnitudeSqr() > (aSides[i] - camPos).MagnitudeSqr())
									nearestSide = i;
							}
							CVector dir = aSides[nearestSide] - centre;
							dir.Normalise();
							CVector start = aSides[nearestSide] - dir * 0.5f;
							RslRGBA colour;
							colour.b = GetVehicleColour(colour1).b;
							colour.r = GetVehicleColour(colour1).r;
							colour.g = GetVehicleColour(colour1).g;
							colour.a = 150;
							for (int16 i = 0; i < NUM_PARTICLES_IN_RESPRAY; i++) {
								CVector pos = start;
								pos += CrossProduct(dir, CVector(0.0f, 0.0f, 1.0f)) *
									CGeneral::GetRandomNumberInRange(
										-(aCorners[nearestCorner] - aSides[nearestSide]).Magnitude(),
										(aCorners[nearestCorner] - aSides[nearestSide]).Magnitude());
								pos += dir * CGeneral::GetRandomNumberInRange(0.4f, -6.0f);
								pos.z = m_vecCorner1.z + CGeneral::GetRandomNumberInRange(-0.4f, 0.0f);
								CParticle::AddParticle(
									PARTICLE_GARAGEPAINT_SPRAY, pos, dir * 0.04f, nil, 0.0f, colour, 0, 0, 0, 0);
							}
						}
					}
					CenterCarInGarage(FindPlayerVehicle());
				}
				if (bTakeMoney) {
					if (!CGarages::RespraysAreFree) {
						CWorld::Players[CWorld::PlayerInFocus].m_nMoney =
							Max(0, CWorld::Players[CWorld::PlayerInFocus].m_nMoney - RESPRAY_PRICE);
						CStats::AutoPaintingBudget += RESPRAY_PRICE;
						CGarages::TriggerMessage("GA_2", -1, 4000, -1);
					} else
						CGarages::TriggerMessage("GA_17", -1, 4000, -1);
				} else if (bChangedColour) {
					if (CGeneral::GetRandomNumber() & 1)
						CGarages::TriggerMessage("GA_15", -1, 4000, -1);
					else
						CGarages::TriggerMessage("GA_16", -1, 4000, -1);
				}
				m_bResprayHappened = true;
			}
			CWorld::CallOffChaseForArea(m_fInfX - DISTANCE_TO_CALL_OFF_CHASE, m_fInfY - DISTANCE_TO_CALL_OFF_CHASE,
				m_fSupX + DISTANCE_TO_CALL_OFF_CHASE, m_fSupY + DISTANCE_TO_CALL_OFF_CHASE);
			break;
		case GS_OPENING:
			m_fDoorPos = MinF(m_fDoorPos +
					(m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
				m_fDoorHeight);
			if (m_fDoorPos == m_fDoorHeight) {
				m_eGarageState = GS_OPENEDCONTAINSCAR;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			UpdateDoorsHeight();
			break;
		case GS_OPENEDCONTAINSCAR:
			if (FindPlayerVehicle())
				FindPlayerVehicle()->m_bGarageTurnedLightsOff = false;
			if (IsPlayerOutsideGarage())
				m_eGarageState = GS_OPENED;
			break;
		default: break;
		}
		break;
	case GARAGE_BOMBSHOP1:
	case GARAGE_BOMBSHOP2:
	case GARAGE_BOMBSHOP3:
		if (m_bLocked) {
			UpdateDoorsHeight();
			break;
		}
		switch (m_eGarageState) {
		case GS_OPENED:
			UpdateDoorsHeight();
			if (IsStaticPlayerCarEntirelyInside()) {
				CVehicle *pVehicle = FindPlayerVehicle();
				if (pVehicle->GetVehicleAppearance() == VEHICLE_APPEARANCE_BIKE) {
					CGarages::TriggerMessage("GA_22", -1, 4000, -1);
					m_eGarageState = GS_OPENEDCONTAINSCAR;
					DMAudio.PlayFrontEndSound(SOUND_GARAGE_BOMB_ALREADY_SET, 1);
				} else if (pVehicle && !((CAutomobile *)FindPlayerVehicle())->m_bombType) {
					if (CGarages::BombsAreFree || CWorld::Players[CWorld::PlayerInFocus].m_nMoney >= BOMB_PRICE) {
						m_eGarageState = GS_CLOSING;
						CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
						FindPlayerPed()->m_Wanted.m_bIgnoredByCops = true;
					} else {
						CGarages::TriggerMessage("GA_4", -1, 4000, -1);
						m_eGarageState = GS_OPENEDCONTAINSCAR;
						DMAudio.PlayFrontEndSound(SOUND_GARAGE_NO_MONEY, 1);
					}
				} else {
					CGarages::TriggerMessage("GA_5", -1, 4000, -1);
					m_eGarageState = GS_OPENEDCONTAINSCAR;
					DMAudio.PlayFrontEndSound(SOUND_GARAGE_BOMB_ALREADY_SET, 1);
				}
			}
			break;
		case GS_CLOSING:
			if (FindPlayerVehicle())
				ThrowCarsNearDoorOutOfGarage(FindPlayerVehicle());
			m_fDoorPos = MaxF(m_fDoorPos -
					(m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
				0.0f);
			if (m_fDoorPos == 0.0f) {
				m_eGarageState = GS_FULLYCLOSED;
				m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + 2000;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			}
			if (FindPlayerVehicle())
				FindPlayerVehicle()->m_bGarageTurnedLightsOff = true;
			UpdateDoorsHeight();
			if (m_eGarageType == GARAGE_BOMBSHOP3)
				CStreaming::RequestModel(MI_BOMB, STREAMFLAGS_DONT_REMOVE);
			break;
		case GS_FULLYCLOSED:
			if (CTimer::GetTimeInMilliseconds() > m_nTimeToStartAction) {
				if (m_eGarageType == GARAGE_BOMBSHOP3 && !CStreaming::HasModelLoaded(MI_BOMB)) {
					CStreaming::RequestModel(MI_BOMB, STREAMFLAGS_DONT_REMOVE);
					break;
				}
				switch (m_eGarageType) {
				case GARAGE_BOMBSHOP1: DMAudio.PlayFrontEndSound(SOUND_GARAGE_BOMB1_SET, 1); break;
				case GARAGE_BOMBSHOP2: DMAudio.PlayFrontEndSound(SOUND_GARAGE_BOMB2_SET, 1); break;
				case GARAGE_BOMBSHOP3: DMAudio.PlayFrontEndSound(SOUND_GARAGE_BOMB3_SET, 1); break;
				}
				m_eGarageState = GS_OPENING;
				if (!CGarages::BombsAreFree)
					CWorld::Players[CWorld::PlayerInFocus].m_nMoney =
						Max(0, CWorld::Players[CWorld::PlayerInFocus].m_nMoney - BOMB_PRICE);
				if (FindPlayerVehicle() &&
					(FindPlayerVehicle()->IsCar() || FindPlayerVehicle()->m_vehType == VEHICLE_TYPE_BIKE)) {
					((CAutomobile *)FindPlayerVehicle())->m_bombType = m_eGarageType - GARAGE_BOMBSHOP1 + 1;
					((CAutomobile *)FindPlayerVehicle())->m_pBombRigger = FindPlayerPed();
					// new in LCS: only one car has a bomb, the wrecks forget theirs
					CVehiclePool *pool = CPools::GetVehiclePool();
					int i = pool->GetSize();
					while (i--) {
						CVehicle *pVehicle = pool->GetSlot(i);
						if (pVehicle && pVehicle->IsCar() && pVehicle->GetStatus() == STATUS_WRECKED) {
							pVehicle->m_pBlowUpEntity = nil;
							((CAutomobile *)pVehicle)->m_pBombRigger = nil;
						}
					}
					if (m_eGarageType == GARAGE_BOMBSHOP3)
						CGarages::GivePlayerDetonator();
					CStats::KgsOfExplosivesUsed += KGS_OF_EXPLOSIVES_IN_BOMB;
				}
				switch (m_eGarageType) {
				case GARAGE_BOMBSHOP1:
					switch (CPad::GetPad(0)->Mode) {
					case 0:
					case 1: CHud::SetHelpMessage(TheText.Get("GA_6"), false, false, true); break;
					case 3:
					case 4: CHud::SetHelpMessage(TheText.Get("GA_6B"), false, false, true); break;
					}
					break;
				case GARAGE_BOMBSHOP2:
					switch (CPad::GetPad(0)->Mode) {
					case 0:
					case 1: CHud::SetHelpMessage(TheText.Get("GA_7"), false, false, true); break;
					case 3:
					case 4: CHud::SetHelpMessage(TheText.Get("GA_7B"), false, false, true); break;
					}
					break;
				case GARAGE_BOMBSHOP3: CHud::SetHelpMessage(TheText.Get("GA_8"), false, false, true); break;
				}
				if (!CGarages::BombsAreFree)
					CGarages::TriggerMessage("GA_23", -1, 4000, -1);
				else
					CGarages::TriggerMessage("GA_24", -1, 4000, -1);
				CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
				FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
			}
			break;
		case GS_OPENING:
			m_fDoorPos = MinF(m_fDoorPos +
					(m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
				m_fDoorHeight);
			if (m_fDoorPos == m_fDoorHeight) {
				m_eGarageState = GS_OPENEDCONTAINSCAR;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			UpdateDoorsHeight();
			break;
		case GS_OPENEDCONTAINSCAR:
			if (FindPlayerVehicle())
				FindPlayerVehicle()->m_bGarageTurnedLightsOff = false;
			if (IsPlayerOutsideGarage())
				m_eGarageState = GS_OPENED;
			break;
		default: break;
		}
		break;
	case GARAGE_MISSION:
		switch (m_eGarageState) {
		case GS_OPENED:
			if (SQR(FindPlayerCoors().x - GARAGE_CENTER_X) + SQR(FindPlayerCoors().y - GARAGE_CENTER_Y) >
				SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE)) {
				if ((CTimer::m_FrameCounter & 0x1F) == 0 && !IsAnyOtherCarTouchingGarage(nil)) {
					m_eGarageState = GS_CLOSING;
					m_bClosingWithoutTargetCar = true;
				}
			} else if (m_pTarget && IsEntityEntirelyInside3D(m_pTarget, 0.0f) &&
				IsEntityEntirelyOutside(FindPlayerPed(), 2.0f)) {
				CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
				FindPlayerPed()->m_Wanted.m_bIgnoredByCops = true;
				m_eGarageState = GS_CLOSING;
				m_bClosingWithoutTargetCar = false;
			}
			break;
		case GS_CLOSING:
			if (m_pTarget)
				ThrowCarsNearDoorOutOfGarage(m_pTarget);
			m_fDoorPos = MaxF(m_fDoorPos -
					(m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
				0.0f);
			if (!IsEntityEntirelyOutside(FindPlayerPed(), 1.0f)) {
				DebugPrintf("FIX FOR IE GARAGE TRAPPING PLAYER\n");
				m_eGarageState = GS_OPENING;
			} else if (m_fDoorPos == 0.0f) {
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
				if (!m_bClosingWithoutTargetCar) {
					if (m_pTarget) {
						m_eGarageState = GS_CLOSEDCONTAINSCAR;
						DestroyVehicleAndDriverAndPassengers(m_pTarget);
						m_pTarget = nil;
					} else
						m_eGarageState = GS_FULLYCLOSED;
					CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
					FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
				} else
					m_eGarageState = GS_FULLYCLOSED;
			}
			UpdateDoorsHeight();
			break;
		case GS_FULLYCLOSED:
			if (FindPlayerVehicle() == m_pTarget && m_pTarget) {
				if (CalcDistToGarageRectangleSquared(FindPlayerVehicle()->GetPosition().x,
						FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
					m_eGarageState = GS_OPENING;
			}
			break;
		case GS_OPENING:
			m_fDoorPos = MinF(m_fDoorPos +
					(m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
				m_fDoorHeight);
			if (m_fDoorPos == m_fDoorHeight) {
				m_eGarageState = GS_OPENED;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			UpdateDoorsHeight();
			break;
		default: break;
		}
		break;
	case GARAGE_COLLECTSPECIFICCARS:
	case GARAGE_COLLECTCARS_1:
	case GARAGE_COLLECTCARS_2:
	case GARAGE_COLLECTCARS_3:
	case GARAGE_COLLECTCARS_4:
		switch (m_eGarageState) {
		case GS_OPENED:
			if (FindPlayerVehicle() && HasCraigCollectedThisCar(FindPlayerVehicle()->GetModelIndex())) {
				m_pTarget = FindPlayerVehicle();
				m_pTarget->RegisterReference((CEntity **)&m_pTarget);
			}
			if (__builtin_fabsf(FindPlayerCoors().x - GARAGE_CENTER_X) > DISTANCE_TO_CLOSE_COLLECTCARS_GARAGE ||
				__builtin_fabsf(FindPlayerCoors().y - GARAGE_CENTER_Y) > DISTANCE_TO_CLOSE_COLLECTCARS_GARAGE ||
				FindPlayerCoors().z > m_fSupZ) {
				m_eGarageState = GS_CLOSING;
				m_pTarget = nil;
				break;
			}
			if (m_pTarget && !FindPlayerVehicle() && IsEntityEntirelyInside3D(m_pTarget, 0.0f) &&
				IsEntityEntirelyOutside(FindPlayerPed(), 2.0f)) {
				CVehicle *pVehicle = m_pTarget;
				bool bNotBurning = false;
				if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
					if (!((CBike *)pVehicle)->bIsOnFire && ((CBike *)pVehicle)->m_fFireBlowUpTimer == 0.0f)
						bNotBurning = true;
				} else if (pVehicle->IsCar()) {
					if (((CAutomobile *)pVehicle)->Damage.GetEngineStatus() <= ENGINE_STATUS_ON_FIRE &&
						((CAutomobile *)pVehicle)->m_fFireBlowUpTimer == 0.0f)
						bNotBurning = true;
				}
				if (bNotBurning && m_pTarget->GetStatus() != STATUS_WRECKED) {
					CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
					FindPlayerPed()->m_Wanted.m_bIgnoredByCops = true;
					m_eGarageState = GS_CLOSING;
					TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
				}
			}
			break;
		case GS_CLOSING:
			if (m_pTarget)
				ThrowCarsNearDoorOutOfGarage(m_pTarget);
			m_fDoorPos = MaxF(m_fDoorPos -
					(m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
				0.0f);
			if (m_fDoorPos == 0.0f) {
				m_eGarageState = GS_FULLYCLOSED;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
				if (m_pTarget) {
					MarkThisCarAsCollectedForCraig(m_pTarget->GetModelIndex());
					DestroyVehicleAndDriverAndPassengers(m_pTarget);
					m_pTarget = nil;
					CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
					FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
				}
			}
			UpdateDoorsHeight();
			break;
		case GS_FULLYCLOSED:
			if (!CTheScripts::IsPlayerOnAMission()) {
				if (!IsEntityEntirelyOutside(FindPlayerPed(), 0.0f)) {
					DebugPrintf("FIX FOR IE GARAGE TRAPPING PLAYER\n");
					m_eGarageState = GS_OPENING;
				}
				if (FindPlayerVehicle() &&
					CalcSmallestDistToGarageDoorSquared(FindPlayerVehicle()->GetPosition().x,
						FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE) &&
					FindPlayerVehicle()->GetPosition().z < m_fSupZ &&
					HasCraigCollectedThisCar(FindPlayerVehicle()->GetModelIndex()) &&
					FindPlayerVehicle()->VehicleCreatedBy != MISSION_VEHICLE)
					m_eGarageState = GS_OPENING;
			}
			m_pTarget = nil;
			break;
		case GS_OPENING:
			if (FindPlayerVehicle() && HasCraigCollectedThisCar(FindPlayerVehicle()->GetModelIndex())) {
				m_pTarget = FindPlayerVehicle();
				m_pTarget->RegisterReference((CEntity **)&m_pTarget);
			}
			m_fDoorPos = MinF(m_fDoorPos +
					(m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
				m_fDoorHeight);
			if (m_fDoorPos == m_fDoorHeight) {
				m_eGarageState = GS_OPENED;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			UpdateDoorsHeight();
			break;
		default: break;
		}
		break;
	case GARAGE_FORCARTOCOMEOUTOF:
		switch (m_eGarageState) {
		case GS_OPENED:
			if (IsGarageEmpty())
				m_eGarageState = GS_CLOSING;
			break;
		case GS_CLOSING:
			m_fDoorPos = MaxF(m_fDoorPos -
					(m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
				0.0f);
			if (m_fDoorPos == 0.0f) {
				m_eGarageState = GS_FULLYCLOSED;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			}
			UpdateDoorsHeight();
			if (!IsGarageEmpty())
				m_eGarageState = GS_OPENING;
			break;
		case GS_FULLYCLOSED: break;
		case GS_OPENING:
			m_fDoorPos = MinF(m_fDoorPos +
					(m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
				m_fDoorHeight);
			if (m_fDoorPos == m_fDoorHeight) {
				m_eGarageState = GS_OPENED;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			UpdateDoorsHeight();
			break;
		default: break;
		}
		break;
	case GARAGE_60SECONDS:
	case GARAGE_CRUSHER:
		switch (m_eGarageState) {
		case GS_OPENED: {
			CVehiclePool *pool = CPools::GetVehiclePool();
#ifdef LCS_LIBRW // the same share in the same frame as without the reserve (pools.h), which comes with the last one
			int32 i = pool->GetSizeWithoutReserve() * (int32)(CTimer::m_FrameCounter & 7) / 8;
			int32 end = (CTimer::m_FrameCounter & 7) == 7
				? pool->GetSize()
				: pool->GetSizeWithoutReserve() * (int32)((CTimer::m_FrameCounter & 7) + 1) / 8;
			for (; i < end; i++) {
#else
			int32 frame = CTimer::m_FrameCounter & 7;
			int32 size = pool->GetSize();
			for (int32 i = frame * size / 8; i < (frame + 1) * size / 8; i++) {
#endif
				CVehicle *pVehicle = pool->GetSlot(i);
				if (pVehicle && (pVehicle->IsCar() || pVehicle->m_vehType == VEHICLE_TYPE_BIKE)) {
					if (IsEntityEntirelyInside3D(pVehicle, 0.0f)) {
						m_nTimeCarEntered = CTimer::GetTimeInMilliseconds();
						m_eGarageState = GS_ABOUTTOCRUSH;
						m_pTarget = pVehicle;
						m_pTarget->RegisterReference((CEntity **)&m_pTarget);
					}
				}
			}
			break;
		}
		case GS_ABOUTTOCRUSH:
			if (m_pTarget == nil)
				m_eGarageState = GS_OPENING;
			else if (CTimer::GetTimeInMilliseconds() - m_nTimeCarEntered > 3000.0f)
				m_eGarageState = GS_CLOSING;
			break;
		case GS_CLOSING:
			if (m_pTarget) {
				m_fDoorPos = MaxF(m_fDoorPos - CTimer::GetTimeStep() * CRUSHER_CRANE_SPEED, 0.0f);
				if (m_fDoorPos < TWOPI / 5.0f) {
					m_pTarget->SetUsesCollision(false);
					m_pTarget->bAffectedByGravity = false;
					m_pTarget->SetMoveSpeed(0.0f, 0.0f, 0.0f);
				} else
					m_pTarget->m_vecMoveSpeed *= powf(0.8f, CTimer::GetTimeStep());
				if (m_fDoorPos == 0.0f) {
					CGarages::CrushedCarId = CPools::GetVehiclePool()->GetIndex(m_pTarget);
					int32 reward =
						(int32)MinF(
							m_pTarget->pHandling->nMonetaryValue * m_pTarget->m_fHealth * 0.000002f + 25.0f, 125.0f) *
						CGarages::CrushedCarReward;
					CWorld::Players[CWorld::PlayerInFocus].m_nMoney += reward;
					CMessages::AddMessageWithNumber(TheText.Get("CRUSHED"), 5000, 1, reward, -1, -1, -1, -1, -1);
					DestroyVehicleAndDriverAndPassengers(m_pTarget);
					++CStats::CarsCrushed;
					m_pTarget = nil;
					m_eGarageState = GS_AFTERDROPOFF;
					m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + 3000;
					DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
				}
			} else
				m_eGarageState = GS_OPENING;
			UpdateCrusherAngle();
			break;
		case GS_AFTERDROPOFF:
			if (CTimer::GetTimeInMilliseconds() > m_nTimeToStartAction) {
				UpdateCrusherShake(0.0f, 0.0f);
				m_eGarageState = GS_OPENING;
			} else
				UpdateCrusherShake(((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.0002f,
					((CGeneral::GetRandomNumber() & 0xFF) - 128) * 0.0002f);
			break;
		case GS_OPENING:
			m_fDoorPos = MinF(m_fDoorPos + CTimer::GetTimeStep() * CRUSHER_CRANE_SPEED, HALFPI);
			if (m_fDoorPos == HALFPI) {
				m_eGarageState = GS_OPENED;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			UpdateCrusherAngle();
			break;
		default: break;
		}
		if ((CTimer::m_FrameCounter & 0x1F) == 0x17) {
			if (FindPlayerCoors().x > m_fInfX && FindPlayerCoors().x < m_fSupX && FindPlayerCoors().y > m_fInfY &&
				FindPlayerCoors().y < m_fSupY && FindPlayerCoors().z > m_vecCorner1.z - 1.0f &&
				FindPlayerCoors().z < m_fSupZ)
				FindPlayerPed()->InflictDamage(nil, (eWeaponType)39, 300.0f, PEDPIECE_TORSO, 0);
		}
		break;
	case GARAGE_MISSION_KEEPCAR:
	case GARAGE_MISSION_KEEPCAR_REMAINCLOSED:
		switch (m_eGarageState) {
		case GS_OPENED: {
			UpdateDoorsHeight();
			distance = SQR(FindPlayerCoors().x - GARAGE_CENTER_X) + SQR(FindPlayerCoors().y - GARAGE_CENTER_Y);
			if (distance > SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE) || m_pTarget == nil) {
				if ((CTimer::m_FrameCounter & 0x1F) == 0 && !IsAnyOtherCarTouchingGarage(nil)) {
					m_eGarageState = GS_CLOSING;
					m_bClosingWithoutTargetCar = true;
				}
			} else if (m_pTarget == FindPlayerVehicle() && IsStaticPlayerCarEntirelyInside() &&
				!IsAnyCarBlockingDoor()) {
				CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
				FindPlayerPed()->m_Wanted.m_bIgnoredByCops = true;
				m_eGarageState = GS_CLOSING;
				m_bClosingWithoutTargetCar = false;
			}
			break;
		}
		case GS_CLOSING:
			if (m_pTarget)
				ThrowCarsNearDoorOutOfGarage(m_pTarget);
			m_fDoorPos = MaxF(m_fDoorPos -
					(m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
				0.0f);
			if (m_fDoorPos == 0.0f) {
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
				if (!m_bClosingWithoutTargetCar) {
					if (m_pTarget) {
						m_eGarageState = GS_CLOSEDCONTAINSCAR;
						m_nTimeToStartAction = CTimer::GetTimeInMilliseconds() + 2000;
						m_pTarget = nil;
					} else
						m_eGarageState = GS_FULLYCLOSED;
					CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
					FindPlayerPed()->m_Wanted.m_bIgnoredByCops = false;
				} else
					m_eGarageState = GS_FULLYCLOSED;
			}
			UpdateDoorsHeight();
			break;
		case GS_FULLYCLOSED:
			if (FindPlayerVehicle() == m_pTarget && m_pTarget) {
				if (CalcDistToGarageRectangleSquared(FindPlayerVehicle()->GetPosition().x,
						FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_KEEPCAR_GARAGE))
					m_eGarageState = GS_OPENING;
			}
			break;
		case GS_CLOSEDCONTAINSCAR:
			if (m_eGarageType == GARAGE_MISSION_KEEPCAR && CTimer::GetTimeInMilliseconds() > m_nTimeToStartAction)
				m_eGarageState = GS_OPENING;
			break;
		case GS_OPENING:
			m_fDoorPos = MinF(m_fDoorPos +
					(m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
				m_fDoorHeight);
			if (m_fDoorPos == m_fDoorHeight) {
				m_eGarageState = GS_OPENED;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			UpdateDoorsHeight();
			break;
		default: break;
		}
		break;
	case GARAGE_FOR_SCRIPT_TO_OPEN:
		switch (m_eGarageState) {
		case GS_FULLYCLOSED:
		case GS_OPENED:
		case GS_CLOSING: break;
		case GS_OPENING:
			m_fDoorPos = MinF(m_fDoorPos +
					(m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
				m_fDoorHeight);
			if (m_fDoorPos == m_fDoorHeight) {
				m_eGarageState = GS_OPENED;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			UpdateDoorsHeight();
			break;
		default: break;
		}
		break;
	case GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE:
		switch (m_eGarageState) {
		case GS_CLOSING:
			m_fDoorPos = MaxF(m_fDoorPos -
					(m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
				0.0f);
			if (m_fDoorPos == 0.0f) {
				m_eGarageState = GS_FULLYCLOSED;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
			}
			UpdateDoorsHeight();
			break;
		case GS_FULLYCLOSED:
		case GS_OPENED: break;
		case GS_OPENING:
			m_fDoorPos = MinF(m_fDoorPos +
					(m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
				m_fDoorHeight);
			if (m_fDoorPos == m_fDoorHeight) {
				m_eGarageState = GS_OPENED;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			UpdateDoorsHeight();
			break;
		default: break;
		}
		break;
	case GARAGE_HIDEOUT_ONE:
	case GARAGE_HIDEOUT_TWO:
	case GARAGE_HIDEOUT_THREE:
	case GARAGE_HIDEOUT_FOUR:
	case GARAGE_HIDEOUT_FIVE:
	case GARAGE_HIDEOUT_SIX:
	case GARAGE_HIDEOUT_SEVEN:
	case GARAGE_HIDEOUT_EIGHT:
	case GARAGE_HIDEOUT_NINE:
	case GARAGE_HIDEOUT_TEN:
	case GARAGE_HIDEOUT_ELEVEN:
	case GARAGE_HIDEOUT_TWELVE: {
		switch (m_eGarageState) {
		case GS_OPENED: {
			distance = CalcDistToGarageRectangleSquared(FindPlayerCoors().x, FindPlayerCoors().y);
			if ((distance > SQR(DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_IN_CAR) ||
					distance > SQR(DISTANCE_TO_CLOSE_HIDEOUT_GARAGE_ON_FOOT) && !FindPlayerVehicle()) &&
				!IsAnyCarBlockingDoor())
				m_eGarageState = GS_CLOSING;
			else if (FindPlayerVehicle() &&
				CountCarsWithCenterPointWithinGarage(FindPlayerVehicle()) >= FindMaxNumStoredCarsForGarage())
				m_eGarageState = GS_CLOSING;
			else if (distance > SQR(DISTANCE_TO_FORCE_CLOSE_HIDEOUT_GARAGE)) {
				m_eGarageState = GS_CLOSING;
				RemoveCarsBlockingDoorNotInside();
			}
			break;
		}
		case GS_CLOSING:
			m_fDoorPos = MaxF(m_fDoorPos -
					HIDEOUT_DOOR_SPEED_COEFFICIENT *
						(m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
				0.0f);
			if (!IsPlayerOutsideGarage())
				m_eGarageState = GS_OPENING;
			else if (m_fDoorPos == 0.0f) {
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
				m_eGarageState = GS_FULLYCLOSED;
				StoreAndRemoveCarsForThisHideOut(
					CGarages::aCarsInSafeHouse[CGarages::FindSafeHouseIndexForGarageType(m_eGarageType)],
					NUM_GARAGE_STORED_CARS);
			}
			UpdateDoorsHeight();
			break;
		case GS_FULLYCLOSED: {
			if (CWorld::Players[CWorld::PlayerInFocus].m_pPed)
				distance = CalcDistToGarageRectangleSquared(FindPlayerCoors().x, FindPlayerCoors().y);
			else
				distance = 3.40282347e+38f;
			if (distance < SQR(DISTANCE_TO_OPEN_HIDEOUT_GARAGE_ON_FOOT) ||
				distance < SQR(DISTANCE_TO_OPEN_HIDEOUT_GARAGE_IN_CAR) && FindPlayerVehicle()) {
				if (FindPlayerVehicle() &&
					CGarages::CountCarsInHideoutGarage(m_eGarageType) >= FindMaxNumStoredCarsForGarage()) {
					if (m_pDoor1) {
						float distX = m_pDoor1->GetPosition().x - FindPlayerVehicle()->GetPosition().x;
						float distY = m_pDoor1->GetPosition().y - FindPlayerVehicle()->GetPosition().y;
						if (m_pDoor1 && SQR(distX) + SQR(distY) < SQR(DISTANCE_TO_SHOW_HIDEOUT_MESSAGE) &&
							CTimer::GetTimeInMilliseconds() - CGarages::LastTimeHelpMessage > 18000) {
							CHud::SetHelpMessage(TheText.Get("GA_21"), false, false, true);
							CGarages::LastTimeHelpMessage = CTimer::GetTimeInMilliseconds();
						}
					}
				} else if (RestoreCarsForThisHideOut(
							   CGarages::aCarsInSafeHouse[CGarages::FindSafeHouseIndexForGarageType(m_eGarageType)]))
					m_eGarageState = GS_OPENING;
			}
			break;
		}
		case GS_OPENING:
			m_fDoorPos = MinF(m_fDoorPos +
					HIDEOUT_DOOR_SPEED_COEFFICIENT *
						(m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
				m_fDoorHeight);
			if (m_fDoorPos == m_fDoorHeight) {
				m_eGarageState = GS_OPENED;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			UpdateDoorsHeight();
			break;
		default: break;
		}
		break;
	}
	case GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR:
		switch (m_eGarageState) {
		case GS_OPENED:
			if (SQR(FindPlayerCoors().x - GARAGE_CENTER_X) + SQR(FindPlayerCoors().y - GARAGE_CENTER_Y) >
				SQR(DISTANCE_TO_CLOSE_MISSION_GARAGE)) {
				if (m_pTarget && IsEntityEntirelyOutside(m_pTarget, 0.0f)) {
					m_eGarageState = GS_CLOSING;
					m_bClosingWithoutTargetCar = true;
				}
			}
			break;
		case GS_CLOSING:
			if (m_pTarget)
				ThrowCarsNearDoorOutOfGarage(m_pTarget);
			m_fDoorPos = MaxF(m_fDoorPos -
					(m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
				0.0f);
			if (m_fDoorPos == 0.0f) {
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
				m_eGarageState = GS_FULLYCLOSED;
			}
			UpdateDoorsHeight();
			break;
		case GS_FULLYCLOSED:
			if (FindPlayerVehicle() == m_pTarget && m_pTarget) {
				if (CalcDistToGarageRectangleSquared(FindPlayerVehicle()->GetPosition().x,
						FindPlayerVehicle()->GetPosition().y) < SQR(DISTANCE_TO_ACTIVATE_GARAGE))
					m_eGarageState = GS_OPENING;
			}
			break;
		case GS_OPENING:
			m_fDoorPos = MinF(m_fDoorPos +
					(m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
				m_fDoorHeight);
			if (m_fDoorPos == m_fDoorHeight) {
				m_eGarageState = GS_OPENED;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			UpdateDoorsHeight();
			break;
		default: break;
		}
		break;
	case GARAGE_FOR_SCRIPT_TO_OPEN_FOR_CAR:
		switch (m_eGarageState) {
		case GS_OPENED:
			if (m_pTarget && IsEntityEntirelyInside3D(m_pTarget, 0.0f) && !IsAnyCarBlockingDoor() &&
				IsPlayerOutsideGarage()) {
				CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_GARAGE);
				m_eGarageState = GS_CLOSING;
				m_bClosingWithoutTargetCar = false;
			}
			break;
		case GS_CLOSING:
			m_fDoorPos = MaxF(m_fDoorPos -
					(m_bRotatedDoor ? ROTATED_DOOR_CLOSE_SPEED : DEFAULT_DOOR_CLOSE_SPEED) * CTimer::GetTimeStep(),
				0.0f);
			if (m_fDoorPos == 0.0f) {
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_CLOSED, 1.0f);
				m_eGarageState = GS_FULLYCLOSED;
				CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_GARAGE);
			}
			UpdateDoorsHeight();
			break;
		case GS_FULLYCLOSED: break;
		case GS_OPENING:
			m_fDoorPos = MinF(m_fDoorPos +
					(m_bRotatedDoor ? ROTATED_DOOR_OPEN_SPEED : DEFAULT_DOOR_OPEN_SPEED) * CTimer::GetTimeStep(),
				m_fDoorHeight);
			if (m_fDoorPos == m_fDoorHeight) {
				m_eGarageState = GS_OPENED;
				DMAudio.PlayOneShot(hGarages, SOUND_GARAGE_DOOR_OPENED, 1.0f);
			}
			UpdateDoorsHeight();
			break;
		default: break;
		}
		break;
	default: break;
	}
}

bool
CGarage::IsStaticPlayerCarEntirelyInside()
{
	if (!FindPlayerVehicle())
		return false;
	if (!FindPlayerVehicle()->IsCar() && FindPlayerVehicle()->m_vehType != VEHICLE_TYPE_BIKE)
		return false;
	if (FindPlayerPed()->m_nPedState != PED_DRIVING)
		return false;
	if (FindPlayerPed()->m_objective == OBJECTIVE_LEAVE_CAR)
		return false;
	CVehicle *pVehicle = FindPlayerVehicle();
	if (pVehicle->GetPosition().x < m_fInfX || pVehicle->GetPosition().x > m_fSupX ||
		pVehicle->GetPosition().y < m_fInfY || pVehicle->GetPosition().y > m_fSupY)
		return false;
	float speedX = Abs(pVehicle->GetMoveSpeed().x);
	if (speedX > 0.01f)
		return false;
	float speedY = Abs(pVehicle->m_vecMoveSpeed.y);
	if (speedY > 0.01f)
		return false;
	float speedZ = Abs(pVehicle->m_vecMoveSpeed.z);
	if (speedZ > 0.01f)
		return false;
	if (SQR(speedX) + SQR(speedY) + SQR(speedZ) > SQR(0.01f))
		return false;
	return IsEntityEntirelyInside3D(pVehicle, 0.0f);
}

bool
CGarage::IsEntityEntirelyInside3D(CEntity *pEntity, float fMargin)
{
	CColModel *pColModel = pEntity->GetColModel();
	if (pEntity->GetPosition().x < m_fInfX - fMargin || pEntity->GetPosition().x > m_fSupX + fMargin ||
		pEntity->GetPosition().y < m_fInfY - fMargin || pEntity->GetPosition().y > m_fSupY + fMargin ||
		pEntity->GetPosition().z < m_vecCorner1.z - fMargin)
		return false;
	if (pEntity->GetPosition().z > m_fSupZ + fMargin)
		return false;
	for (int16 i = 0; i < pColModel->numSpheres; i++) {
		CVector pos;
		pos = *pEntity * CVector(pColModel->GetSphere(i).center);
		if (m_eGarageType == GARAGE_60SECONDS) {
			if (pos.x + pColModel->GetSphere(i).radius < m_fInfX - fMargin ||
				pos.x - pColModel->GetSphere(i).radius > m_fSupX + fMargin ||
				pos.y + pColModel->GetSphere(i).radius < m_fInfY - fMargin ||
				pos.y - pColModel->GetSphere(i).radius > m_fSupY + fMargin)
				return false;
		} else if (!IsPointInsideGarage(pos, fMargin - pColModel->GetSphere(i).radius))
			return false;
	}
	return true;
}

bool
CGarage::IsEntityEntirelyOutside(CEntity *pEntity, float fMargin)
{
	if (pEntity->GetPosition().x > m_fInfX - fMargin && pEntity->GetPosition().x < m_fSupX + fMargin &&
		pEntity->GetPosition().y > m_fInfY - fMargin && pEntity->GetPosition().y < m_fSupY + fMargin)
		return false;
	CColModel *pColModel = pEntity->GetColModel();
	for (int16 i = 0; i < pColModel->numSpheres; i++) {
		CVector pos;
		pos = *pEntity * CVector(pColModel->GetSphere(i).center);
		if (m_eGarageType == GARAGE_60SECONDS) {
			if (pos.x + pColModel->GetSphere(i).radius > m_fInfX - fMargin &&
				pos.x - pColModel->GetSphere(i).radius < m_fSupX + fMargin &&
				pos.y + pColModel->GetSphere(i).radius > m_fInfY - fMargin &&
				pos.y - pColModel->GetSphere(i).radius < m_fSupY + fMargin)
				return false;
		} else if (IsPointInsideGarage(pos, fMargin + pColModel->GetSphere(i).radius))
			return false;
	}
	return true;
}

bool
CGarage::IsGarageEmpty()
{
	int16 num;
	CEntity *pEntities[16];
	CWorld::FindObjectsIntersectingCube(CVector(m_fInfX, m_fInfY, m_vecCorner1.z), CVector(m_fSupX, m_fSupY, m_fSupZ),
		&num, 16, pEntities, false, true, true, false, false);
	for (int16 i = 0; i < num; i++) {
		if (IsEntityTouching3D(pEntities[i]))
			return false;
	}
	return true;
}

bool
CGarage::IsPlayerOutsideGarage()
{
	return IsEntityEntirelyOutside(
		FindPlayerVehicle() ? (CEntity *)FindPlayerVehicle() : (CEntity *)FindPlayerPed(), 0.0f);
}

bool
CGarage::IsEntityTouching3D(CEntity *pEntity)
{
	CColModel *pColModel = pEntity->GetColModel();
	float radius = pColModel->boundingSphere.radius;
	if (m_fInfX - radius > pEntity->GetPosition().x || m_fSupX + radius < pEntity->GetPosition().x ||
		m_fInfY - radius > pEntity->GetPosition().y || m_fSupY + radius < pEntity->GetPosition().y ||
		m_vecCorner1.z - radius > pEntity->GetPosition().z || m_fSupZ + radius < pEntity->GetPosition().z)
		return false;
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos;
		pos = *pEntity * CVector(pColModel->GetSphere(i).center);
		if (IsPointInsideGarage(pos, pColModel->GetSphere(i).radius))
			return true;
	}
	return false;
}

bool
CGarage::EntityHasASphereWayOutsideGarage(CEntity *pEntity, float fMargin)
{
	CColModel *pColModel = pEntity->GetColModel();
	for (int i = 0; i < pColModel->numSpheres; i++) {
		CVector pos;
		pos = *pEntity * CVector(pColModel->GetSphere(i).center);
		if (!IsPointInsideGarage(pos, fMargin + pColModel->GetSphere(i).radius))
			return true;
	}
	return false;
}

bool
CGarage::IsAnyOtherCarTouchingGarage(CVehicle *pException)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (!pVehicle || pVehicle == pException)
			continue;
		if (pVehicle->GetStatus() == STATUS_WRECKED)
			continue;
		if (!IsEntityTouching3D(pVehicle))
			continue;
		CColModel *pColModel = pVehicle->GetColModel();
		for (int j = 0; j < pColModel->numSpheres; j++) {
			CVector pos;
			pos = *pVehicle * CVector(pColModel->GetSphere(j).center);
			if (IsPointInsideGarage(pos, pColModel->GetSphere(j).radius))
				return true;
		}
	}
	return false;
}

void
CGarage::ThrowCarsNearDoorOutOfGarage(CVehicle *pException)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (!pVehicle || pVehicle == pException)
			continue;
		if (!IsEntityTouching3D(pVehicle))
			continue;
		CColModel *pColModel = pVehicle->GetColModel();
		for (int j = 0; j < pColModel->numSpheres; j++) {
			CVector pos;
			pos = *pVehicle * CVector(pColModel->GetSphere(j).center);
			if (!IsPointInsideGarage(pos, 0.0f)) {
				CVector dir;
				dir.x = pVehicle->GetPosition().x - GARAGE_CENTER_X;
				dir.y = pVehicle->GetPosition().y - GARAGE_CENTER_Y;
				dir.z = 0.0f;
				dir.Normalise();
				pVehicle->SetMoveSpeed(pVehicle->m_vecMoveSpeed + CTimer::GetTimeStep() * (0.02f * dir));
				j = pColModel->numSpheres; // one push per car
			}
		}
	}
}

bool
CGarage::IsAnyOtherPedTouchingGarage(CPed *pException)
{
	CPedPool *pool = CPools::GetPedPool();
	int i = pool->GetSize();
	while (i--) {
		CPed *pPed = pool->GetSlot(i);
		if (!pPed || pPed == pException)
			continue;
		if (!IsEntityTouching3D(pPed))
			continue;
		CColModel *pColModel = pPed->GetColModel();
		for (int j = 0; j < pColModel->numSpheres; j++) {
			CVector pos;
			pos = *pPed * CVector(pColModel->GetSphere(j).center);
			if (IsPointInsideGarage(pos, pColModel->GetSphere(j).radius))
				return true;
		}
	}
	return false;
}

bool
CGarage::IsAnyCarBlockingDoor()
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (!pVehicle)
			continue;
		if (!IsEntityTouching3D(pVehicle))
			continue;
		CColModel *pColModel = pVehicle->GetColModel();
		for (int j = 0; j < pColModel->numSpheres; j++) {
			CVector pos;
			pos = *pVehicle * CVector(pColModel->GetSphere(j).center);
			if (!IsPointInsideGarage(pos, pColModel->GetSphere(j).radius))
				return true;
		}
	}
	return false;
}

int32
CGarage::CountCarsWithCenterPointWithinGarage(CEntity *pException)
{
	int32 total = 0;
	CVehiclePool *pool = CPools::GetVehiclePool();
	int i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (!pVehicle || pVehicle == pException)
			continue;
		if (IsPointInsideGarage(pVehicle->GetPosition()))
			total++;
	}
	return total;
}

void
CGarage::RemoveCarsBlockingDoorNotInside()
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	int i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (!pVehicle)
			continue;
		if (!IsEntityTouching3D(pVehicle))
			continue;
		if (!IsPointInsideGarage(pVehicle->GetPosition())) {
			if (!pVehicle->bIsLocked && pVehicle->CanBeDeleted()) {
				CWorld::Remove(pVehicle);
				delete pVehicle;
				return;
			}
		}
	}
}

void
CGarages::PrintMessages()
{
	if (CTimer::GetTimeInMilliseconds() > MessageStartTime && CTimer::GetTimeInMilliseconds() < MessageEndTime) {
		CRadar::unk_3d9c78 = true;
		CFont::DrawFonts();
		float scaleX = 0.3834f;
		if (WIDE_LAYOUT(CMenuManager::m_PrefsFogLightEffects))
			scaleX *= 0.9f;
		CFont::SetScale(scaleX, 0.71f);
		CFont::SetPropOn();
		CFont::SetJustifyOff();
		CFont::SetBackgroundOff();
		CFont::SetCentreOn();
		CFont::SetFontStyle(FONT_STANDARD);
		CFont::SetColor(CRGBA(27, 89, 130, 255));
		CFont::SetDropShadowPosition(0);
		CFont::SetDropColor(CRGBA(0, 0, 0, 255));
		CFont::SetCentreSize(454.0f);
		int32 x = 240;
		if (MessageNumberInString2 >= 0) {
			CMessages::InsertNumberInString(
				TheText.Get(MessageIDString), MessageNumberInString, MessageNumberInString2, -1, -1, -1, -1, gUString);
			CFont::PrintString(x, 140.0f, gUString);
		} else if (MessageNumberInString >= 0) {
			CMessages::InsertNumberInString(
				TheText.Get(MessageIDString), MessageNumberInString, -1, -1, -1, -1, -1, gUString);
			CFont::PrintString(x, 140.0f, gUString);
		} else
			CFont::PrintString(x, 170.0f, TheText.Get(MessageIDString));
	}
}

bool
CGarages::IsCarSprayable(CAutomobile *pVehicle)
{
	switch (pVehicle->GetModelIndex()) { // emergency vehicles, buses and the like
	case MI_FIRETRUCK:
	case MI_AMBULAN:
	case MI_FBICAR:
	case MI_POLICE:
	case MI_ENFORCER:
	case MI_BUS:
	case MI_RHINO:
	case MI_BARRACKS:
	case MI_DODO:
	case MI_COACH: return false;
	default: break;
	}
	return true;
}

void
CGarage::UpdateDoorsHeight()
{
	RefreshDoorPointers(false);
	if (m_pDoor1) {
		m_pDoor1->GetPosition().z = m_fDoorPos + m_fDoor1Z;
		if (m_bRotatedDoor) {
			m_pDoor1->GetPosition().x = m_pDoor1->GetForward().y * m_fDoorPos * (0.8333333f) + m_fDoor1X;
			m_pDoor1->GetPosition().y = -m_pDoor1->GetForward().x * m_fDoorPos * (0.8333333f) + m_fDoor1Y;
			BuildRotatedDoorMatrix(m_pDoor1, m_fDoorPos / m_fDoorHeight);
		}
		m_pDoor1->UpdateRW();
		m_pDoor1->UpdateRslNode();
	}
	if (m_pDoor2) {
		m_pDoor2->GetPosition().z = m_fDoorPos + m_fDoor2Z;
		if (m_bRotatedDoor) {
			m_pDoor2->GetPosition().x = m_pDoor2->GetForward().y * m_fDoorPos * (0.8333333f) + m_fDoor2X;
			m_pDoor2->GetPosition().y = -m_pDoor2->GetForward().x * m_fDoorPos * (0.8333333f) + m_fDoor2Y;
			BuildRotatedDoorMatrix(m_pDoor2, m_fDoorPos / m_fDoorHeight);
		}
		m_pDoor2->UpdateRW();
		m_pDoor2->UpdateRslNode();
	}
}

void
CGarage::BuildRotatedDoorMatrix(CEntity *pDoor, float fPosition)
{
	float fAngle = -fPosition * HALFPI;
	float fSin = sinf(fAngle);
	float fCos = cosf(fAngle);
	CVector up(-fSin * pDoor->GetForward().y, fSin * pDoor->GetForward().x, fCos);
	CVector right = CrossProduct(up, pDoor->GetForward());
	pDoor->rx = right.x;
	pDoor->ry = right.y;
	pDoor->rz = right.z;
	pDoor->ux = up.x;
	pDoor->uy = up.y;
	pDoor->uz = up.z;
}

void
CGarage::UpdateCrusherAngle()
{
	RefreshDoorPointers(false);
	m_pDoor2->SetRotateXOnly(TWOPI - m_fDoorPos);
	m_pDoor2->UpdateRW();
	m_pDoor2->UpdateRslNode();
}

void
CGarage::UpdateCrusherShake(float, float)
{
}

void
CGarage::RefreshDoorPointers(bool bCreate)
{
	bool bNeedToFindDoorEntities = bCreate || m_bRecreateDoorOnNextRefresh;
	m_bRecreateDoorOnNextRefresh = false;
	if (m_pDoor1) {
		if (m_bDoor1IsDummy) {
			int32 index = CPools::GetDummyPool()->GetJustIndex_NoFreeAssert((CDummy *)m_pDoor1);
			if (CPools::GetDummyPool()->GetIsFree(index))
				bNeedToFindDoorEntities = true;
			else {
				if (m_bDoor1PoolIndex != (CPools::GetDummyPool()->GetIndex((CDummy *)m_pDoor1) & 0x7F))
					bNeedToFindDoorEntities = true;
				if (!CGarages::IsModelIndexADoor(m_pDoor1->GetModelIndex()))
					bNeedToFindDoorEntities = true;
			}
		} else {
			int32 index = CPools::GetObjectPool()->GetJustIndex_NoFreeAssert((CObject *)m_pDoor1);
			if (CPools::GetObjectPool()->GetIsFree(index))
				bNeedToFindDoorEntities = true;
			else {
				if (m_bDoor1PoolIndex != (CPools::GetObjectPool()->GetIndex((CObject *)m_pDoor1) & 0x7F))
					bNeedToFindDoorEntities = true;
				if (!CGarages::IsModelIndexADoor(m_pDoor1->GetModelIndex()))
					bNeedToFindDoorEntities = true;
			}
		}
	}
	if (m_pDoor2) {
		if (m_bDoor2IsDummy) {
			int32 index = CPools::GetDummyPool()->GetJustIndex_NoFreeAssert((CDummy *)m_pDoor2);
			if (CPools::GetDummyPool()->GetIsFree(index))
				bNeedToFindDoorEntities = true;
			else {
				if (m_bDoor2PoolIndex != (CPools::GetDummyPool()->GetIndex((CDummy *)m_pDoor2) & 0x7F))
					bNeedToFindDoorEntities = true;
				if (!CGarages::IsModelIndexADoor(m_pDoor2->GetModelIndex()))
					bNeedToFindDoorEntities = true;
			}
		} else {
			int32 index = CPools::GetObjectPool()->GetJustIndex_NoFreeAssert((CObject *)m_pDoor2);
			if (CPools::GetObjectPool()->GetIsFree(index))
				bNeedToFindDoorEntities = true;
			else {
				if (m_bDoor2PoolIndex != (CPools::GetObjectPool()->GetIndex((CObject *)m_pDoor2) & 0x7F))
					bNeedToFindDoorEntities = true;
				if (!CGarages::IsModelIndexADoor(m_pDoor2->GetModelIndex()))
					bNeedToFindDoorEntities = true;
			}
		}
	}
	if (bNeedToFindDoorEntities)
		FindDoorsEntities();
}

void
CGarages::TriggerMessage(const char *text, int16 num1, uint16 time, int16 num2)
{
	uint32 startTime;
	if (strcmp(text, MessageIDString) != 0 || CTimer::GetTimeInMilliseconds() < MessageStartTime ||
		CTimer::GetTimeInMilliseconds() > MessageEndTime) {
		CMessages::AddToPreviousBriefArray(TheText.Get(text), -1, -1, -1, -1, -1, -1, nil);
		strcpy(MessageIDString, text);
		MessageStartTime = CTimer::GetTimeInMilliseconds();
		MessageEndTime = MessageStartTime + time;
		MessageNumberInString = num1;
		MessageNumberInString2 = num2;
	} else if (CTimer::GetTimeInMilliseconds() - MessageStartTime > 500) {
		MessageStartTime = CTimer::GetTimeInMilliseconds() - 500;
		MessageEndTime = MessageStartTime + time;
		MessageNumberInString = num1;
		MessageNumberInString2 = num2;
	}
}

void
CGarages::SetTargetCarForMissionGarage(int16 garage, CAutomobile *pVehicle)
{
	int32 i = garage;
	if (pVehicle == nil) {
		CGarage *pGarage = &aGarages[i];
		pGarage->m_pTarget = nil;
	} else {
		CGarage *pGarage = &aGarages[i];
		pGarage->m_pTarget = pVehicle;
		pVehicle->RegisterReference((CEntity **)&aGarages[i].m_pTarget);
		if (pGarage->m_eGarageState == GS_CLOSEDCONTAINSCAR)
			pGarage->m_eGarageState = GS_FULLYCLOSED;
	}
}

bool
CGarages::HasCarBeenDroppedOffYet(int16 garage)
{
	return aGarages[garage].m_eGarageState == GS_CLOSEDCONTAINSCAR;
}

bool
CGarages::HasImportExportGarageCollectedThisCar(int16 garage, int32 car)
{
	switch (aGarages[garage].m_eGarageType) {
	case GARAGE_COLLECTCARS_1:
		if ((uint32)CarTypesCollected[0] & (1 << car))
			return true;
		break;
	case GARAGE_COLLECTCARS_2:
		if ((uint32)CarTypesCollected[1] & (1 << car))
			return true;
		break;
	case GARAGE_COLLECTCARS_3:
		if ((uint32)CarTypesCollected[2] & (1 << car))
			return true;
		break;
	case GARAGE_COLLECTCARS_4:
		if ((uint32)CarTypesCollected[3] & (1 << car))
			return true;
		break;
	}
	return false;
}

bool
CGarages::IsGarageOpen(int16 garage)
{
	CGarage &g = aGarages[garage];
	if (g.m_eGarageState == GS_OPENED || g.m_eGarageState == GS_OPENEDCONTAINSCAR)
		return true;
	return false;
}

bool
CGarages::IsGarageClosed(int16 garage)
{
	return aGarages[garage].m_eGarageState == GS_FULLYCLOSED;
}

bool
CGarage::HasCraigCollectedThisCar(int32 mi)
{
	uint32 index, count;
	switch (m_eGarageType) {
	case GARAGE_COLLECTCARS_1:
		index = 0;
		count = 16;
		break;
	case GARAGE_COLLECTCARS_2:
		index = 1;
		count = 0;
		break;
	case GARAGE_COLLECTCARS_3:
		index = 2;
		count = 0;
		break;
	case GARAGE_COLLECTCARS_4:
		index = 3;
		count = 0;
		break;
	}
	for (uint32 i = 0; i < count; i++) {
		if (gaCarsToCollectInCraigsGarages[index][i] == mi) {
			int32 mask = 1 << i;
			if (CGarages::CarTypesCollected[index] & mask)
				return false;
			return true;
		}
	}
	return false;
}

bool
CGarage::MarkThisCarAsCollectedForCraig(int32 mi)
{
	uint32 index, count;
	switch (m_eGarageType) {
	case GARAGE_COLLECTCARS_1:
		index = 0;
		count = 16;
		break;
	case GARAGE_COLLECTCARS_2:
		index = 1;
		count = 0;
		break;
	case GARAGE_COLLECTCARS_3:
		index = 2;
		count = 0;
		break;
	case GARAGE_COLLECTCARS_4:
		index = 3;
		count = 0;
		break;
	}
	for (uint32 i = 0; i < count; i++) {
		if (gaCarsToCollectInCraigsGarages[index][i] == mi) {
			CGarages::CarTypesCollected[index] |= 1 << i;
			for (uint32 j = 0; j < count; j++) {
				int32 mask = 1 << j;
				if ((CGarages::CarTypesCollected[index] & mask) == 0)
					return false;
			}
			return true;
		}
	}
	return false;
}

void
CGarage::OpenThisGarage()
{
	if (m_eGarageState == GS_FULLYCLOSED || m_eGarageState == GS_CLOSING || m_eGarageState == GS_CLOSEDCONTAINSCAR)
		m_eGarageState = GS_OPENING;
}

void
CGarage::CloseThisGarage()
{
	if (m_eGarageState == GS_OPENED || m_eGarageState == GS_OPENING)
		m_eGarageState = GS_CLOSING;
}

float
CGarage::CalcDistToGarageRectangleSquared(float X, float Y)
{
	float distX, distY;
	if (X < m_fInfX)
		distX = X - m_fInfX;
	else if (X > m_fSupX)
		distX = X - m_fSupX;
	else
		distX = 0.0f;
	if (Y < m_fInfY)
		distY = Y - m_fInfY;
	else if (Y > m_fSupY)
		distY = Y - m_fSupY;
	else
		distY = 0.0f;
	return SQR(distX) + SQR(distY);
}

float
CGarage::CalcSmallestDistToGarageDoorSquared(float X, float Y)
{
	float dist1 = 10000000.0f;
	float dist2 = 10000000.0f;
	float dist3 = 10000000.0f;
	if (m_pDoor1)
		dist1 = SQR(m_fDoor1X - X) + SQR(m_fDoor1Y - Y);
	if (m_pDoor2)
		dist2 = SQR(m_fDoor2X - X) + SQR(m_fDoor2Y - Y);
	if (!m_pDoor1 && !m_pDoor2) { // new in LCS: without doors the middle of the garage counts
		CVector centre;
		centre = CVector(m_vecCorner1.x + m_vDir1.x * 0.5f + m_vDir2.x * 0.5f,
			m_vecCorner1.y + m_vDir1.y * 0.5f + m_vDir2.y * 0.5f, m_vecCorner1.z);
		dist3 = SQR(centre.x - X) + SQR(centre.y - Y);
		dist3 *= 0.5f;
	}
	return MinF(dist3, MinF(dist2, dist1));
}

void
CGarage::FindDoorsEntities()
{
	m_pDoor1 = nil;
	m_pDoor2 = nil;
	int xstart = Max(GetSectorIndexX(GARAGE_CENTER_X - 100.0f), 0);
	int ystart = Max(GetSectorIndexY(GARAGE_CENTER_Y - 100.0f), 0);
	int xend = Min(GetSectorIndexX(GARAGE_CENTER_X + 100.0f), NUMSECTORS_X - 1);
	int yend = Min(GetSectorIndexY(GARAGE_CENTER_Y + 100.0f), NUMSECTORS_Y - 1);

	CWorld::AdvanceCurrentScanCode();

	for (int y = ystart; y <= yend; y++) {
		for (int x = xstart; x <= xend; x++) {
			CSector *s = CWorld::GetSector(x, y);
			FindDoorsEntitiesSectorList(s->m_lists[ENTITYLIST_OBJECTS], false);
			FindDoorsEntitiesSectorList(s->m_lists[ENTITYLIST_OBJECTS_OVERLAP], false);
			FindDoorsEntitiesSectorList(s->m_lists[ENTITYLIST_DUMMIES], true);
			FindDoorsEntitiesSectorList(s->m_lists[ENTITYLIST_DUMMIES_OVERLAP], true);
		}
	}
	if (m_pDoor2 && m_pDoor1 && m_pDoor1->GetModelIndex() != gpModelIndices->MI_CRUSHERBODY &&
		m_pDoor1->GetModelIndex() != gpModelIndices->MI_CRUSHERLID) {
		float distX1 = m_pDoor1->GetPosition().x - GARAGE_CENTER_X;
		float distY1 = m_pDoor1->GetPosition().y - GARAGE_CENTER_Y;
		float distX2 = m_pDoor2->GetPosition().x - GARAGE_CENTER_X;
		float distY2 = m_pDoor2->GetPosition().y - GARAGE_CENTER_Y;
		if (distX1 * distX2 + distY1 * distY2 > 0.0f) {
			if (SQR(distX1) + SQR(distY1) < SQR(distX2) + SQR(distY2)) {
				m_pDoor2 = nil;
			} else {
				m_pDoor1 = m_pDoor2;
				m_bDoor1IsDummy = m_bDoor2IsDummy;
				m_pDoor2 = nil;
			}
			m_bDoor2IsDummy = false;
		}
	}
	if (m_pDoor1)
		m_pDoor1->SetUsesCollision(true);
	if (m_pDoor2)
		m_pDoor2->SetUsesCollision(true);
}

void
CGarage::FindDoorsEntitiesSectorList(CPtrList &list, bool dummy)
{
	CPtrNode *node = list.first;
	while (node) {
		CEntity *pEntity = (CEntity *)node->item;
		node = node->next;
		if (pEntity->m_scanCode == CWorld::GetCurrentScanCode())
			continue;
		pEntity->m_scanCode = CWorld::GetCurrentScanCode();
		if (!pEntity || !CGarages::IsModelIndexADoor(pEntity->GetModelIndex()))
			continue;
		bool bNear = false;
		if (__builtin_fabsf(pEntity->GetPosition().x - GARAGE_CENTER_X) < 20.0f &&
			__builtin_fabsf(pEntity->GetPosition().y - GARAGE_CENTER_Y) < 20.0f)
			bNear = true;
		if (!bNear)
			continue;
		if (pEntity->GetModelIndex() == gpModelIndices->MI_CRUSHERBODY) {
			m_pDoor1 = pEntity;
			m_bDoor1IsDummy = dummy;
			if (dummy)
				m_bDoor1PoolIndex = CPools::GetDummyPool()->GetIndex((CDummy *)pEntity) & 0x7F;
			else
				m_bDoor1PoolIndex = CPools::GetObjectPool()->GetIndex((CObject *)pEntity) & 0x7F;
		} else if (pEntity->GetModelIndex() == gpModelIndices->MI_CRUSHERLID) {
			m_pDoor2 = pEntity;
			m_bDoor2IsDummy = dummy;
			if (dummy)
				m_bDoor2PoolIndex = CPools::GetDummyPool()->GetIndex((CDummy *)pEntity) & 0x7F;
			else
				m_bDoor2PoolIndex = CPools::GetObjectPool()->GetIndex((CObject *)pEntity) & 0x7F;
		} else if (!m_pDoor1) {
			m_pDoor1 = pEntity;
			m_bDoor1IsDummy = dummy;
			if (dummy)
				m_bDoor1PoolIndex = CPools::GetDummyPool()->GetIndex((CDummy *)pEntity) & 0x7F;
			else
				m_bDoor1PoolIndex = CPools::GetObjectPool()->GetIndex((CObject *)pEntity) & 0x7F;
		} else {
			m_pDoor2 = pEntity;
			m_bDoor2IsDummy = dummy;
			if (dummy)
				m_bDoor2PoolIndex = CPools::GetDummyPool()->GetIndex((CDummy *)pEntity) & 0x7F;
			else
				m_bDoor2PoolIndex = CPools::GetObjectPool()->GetIndex((CObject *)pEntity) & 0x7F;
		}
	}
}

bool
CGarages::HasResprayHappened(int16 garage)
{
	CGarage *pGarage = &aGarages[garage];
	bool result = pGarage->m_bResprayHappened;
	pGarage->m_bResprayHappened = false;
	return result;
}

void
CGarages::SetGarageDoorToRotate(int16 garage)
{
	//! GUESS: a variable with the address of the array; without it the order of a few instructions differs
	CGarage *garages = aGarages;
	CGarage *pGarage = &garages[garage];
	if (!pGarage->m_bRotatedDoor) {
		pGarage->m_bRotatedDoor = true;
		pGarage->m_fDoorHeight /= 2.0f;
		pGarage->m_fDoorHeight -= 0.1f;
		pGarage->m_fDoorPos = Min(aGarages[garage].m_fDoorHeight, aGarages[garage].m_fDoorPos);
		pGarage->UpdateDoorsHeight();
	}
}

void
CGarages::SetLeaveCameraForThisGarage(int16 garage)
{
	(aGarages + garage)->m_bCameraFollowsPlayer = true;
}

bool
CGarages::IsThisCarWithinGarageArea(int16 garage, CEntity *pCar)
{
	return aGarages[garage].IsEntityEntirelyInside3D(pCar, 0.0f);
}

bool
CGarages::HasCarBeenCrushed(int32 handle)
{
	return CrushedCarId == handle;
}

void
CStoredCar::StoreCar(CVehicle *pVehicle)
{
	m_nModelIndex = pVehicle->GetModelIndex();
	m_vecPos.x = pVehicle->GetPosition().x;
	m_vecPos.y = pVehicle->GetPosition().y;
	m_vecPos.z = pVehicle->GetPosition().z;
	m_vecAngle.x = pVehicle->GetForward().x;
	m_vecAngle.y = pVehicle->GetForward().y;
	m_vecAngle.z = pVehicle->GetForward().z;
	m_nPrimaryColor = pVehicle->m_currentColour1;
	m_nSecondaryColor = pVehicle->m_currentColour2;
	m_nRadioStation = pVehicle->m_nRadioStation;
	m_nVariationA = pVehicle->m_aExtras[0];
	m_nVariationB = pVehicle->m_aExtras[1];
	m_fTraction = 1.0f;
	m_nFlags = 0;
	if (pVehicle->bIsReward)
		m_nFlags = FLAG_REWARD;
	if (pVehicle->bBulletProof == true)
		m_nFlags |= FLAG_BULLETPROOF;
	if (pVehicle->bFireProof == true)
		m_nFlags |= FLAG_FIREPROOF;
	if (pVehicle->bExplosionProof == true)
		m_nFlags |= FLAG_EXPLOSIONPROOF;
	if (pVehicle->bCollisionProof == true)
		m_nFlags |= FLAG_COLLISIONPROOF;
	if (pVehicle->bMeleeProof == true)
		m_nFlags |= FLAG_MELEEPROOF;
	if (pVehicle->bTyresDontBurst)
		m_nFlags |= FLAG_TYRESDONTBURST;
	if (pVehicle->bTakeLessDamage)
		m_nFlags |= FLAG_TAKELESSDAMAGE;
	if (pVehicle->bIsHeavy)
		m_nFlags |= FLAG_HEAVY;
	if (pVehicle->IsCar()) {
		if (((CAutomobile *)pVehicle)->bFixedColour)
			m_nFlags |= FLAG_FIXEDCOLOUR;
		if (((CAutomobile *)pVehicle)->m_bombType)
			m_nFlags |= FLAG_BOMB;
		if (((CAutomobile *)pVehicle)->bNotDamagedUpsideDown)
			m_nFlags |= FLAG_NOTDAMAGEDUPSIDEDOWN;
		m_fTraction = ((CAutomobile *)pVehicle)->m_fTraction;
	} else if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
		if (((CBike *)pVehicle)->m_bike_flag01)
			m_nFlags |= FLAG_FIXEDCOLOUR;
		m_fTraction = ((CBike *)pVehicle)->m_fTraction;
	}
}

CVehicle *
CStoredCar::RestoreCar()
{
	CStreaming::RequestModel(m_nModelIndex, STREAMFLAGS_DEPENDENCY);
	uint8 createdBy = RANDOM_VEHICLE;
	if (m_nFlags & FLAG_REWARD)
		createdBy = MISSION_VEHICLE;
	if (!CStreaming::HasModelLoaded(m_nModelIndex))
		return nil;
	CVehicleModelInfo::SetComponentsToUse(m_nVariationA, m_nVariationB);
	CVehicle *pVehicle;
	if (CModelInfo::IsBikeModel(m_nModelIndex)) {
		pVehicle = new CBike(m_nModelIndex, createdBy);
		((CBike *)pVehicle)->bIsStanding = true;
	} else if (CModelInfo::IsBoatModel(m_nModelIndex))
		pVehicle = new CBoat(m_nModelIndex, createdBy);
	else
		pVehicle = new CAutomobile(m_nModelIndex, createdBy);
	pVehicle->SetPosition(m_vecPos.x, m_vecPos.y, m_vecPos.z);
	pVehicle->SetStatus(STATUS_ABANDONED);
	pVehicle->fx = m_vecAngle.x;
	pVehicle->fy = m_vecAngle.y;
	pVehicle->fz = m_vecAngle.z;
	pVehicle->rx = m_vecAngle.y;
	pVehicle->ry = -m_vecAngle.x;
	pVehicle->rz = 0.0f;
	pVehicle->ux = 0.0f;
	pVehicle->uy = 0.0f;
	pVehicle->uz = 1.0f;
	pVehicle->pDriver = nil;
	pVehicle->m_currentColour1 = m_nPrimaryColor;
	pVehicle->m_currentColour2 = m_nSecondaryColor;
	pVehicle->m_nRadioStation = m_nRadioStation;
	pVehicle->bFreebies = false;
	pVehicle->bHasBeenOwnedByPlayer = true;
	pVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
	if (m_nFlags & FLAG_REWARD)
		pVehicle->bIsReward = true;
	if (m_nFlags & FLAG_BULLETPROOF)
		pVehicle->bBulletProof = true;
	if (m_nFlags & FLAG_FIREPROOF)
		pVehicle->bFireProof = true;
	if (m_nFlags & FLAG_EXPLOSIONPROOF)
		pVehicle->bExplosionProof = true;
	if (m_nFlags & FLAG_COLLISIONPROOF)
		pVehicle->bCollisionProof = true;
	if (m_nFlags & FLAG_MELEEPROOF)
		pVehicle->bMeleeProof = true;
	if (m_nFlags & FLAG_TYRESDONTBURST)
		pVehicle->bTyresDontBurst = true;
	if (m_nFlags & FLAG_TAKELESSDAMAGE)
		pVehicle->bTakeLessDamage = true;
	if (m_nFlags & FLAG_HEAVY) {
		pVehicle->bIsHeavy = true;
		pVehicle->m_fMass = pVehicle->pHandling->GetMass() * 3.0f;
		pVehicle->m_fTurnMass = pVehicle->pHandling->GetTurnMass() * 5.0f;
	} else {
		pVehicle->bIsHeavy = false;
		pVehicle->m_fMass = pVehicle->pHandling->GetMass();
		pVehicle->m_fTurnMass = pVehicle->pHandling->GetTurnMass();
	}
	if (pVehicle->IsCar()) {
		if (m_nFlags & FLAG_FIXEDCOLOUR)
			((CAutomobile *)pVehicle)->bFixedColour = true;
		if (m_nFlags & FLAG_BOMB)
			((CAutomobile *)pVehicle)->m_bombType = 1;
		if (m_nFlags & FLAG_NOTDAMAGEDUPSIDEDOWN)
			((CAutomobile *)pVehicle)->bNotDamagedUpsideDown = true;
		((CAutomobile *)pVehicle)->m_fTraction = m_fTraction;
	} else if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
		if (m_nFlags & FLAG_FIXEDCOLOUR)
			((CBike *)pVehicle)->m_bike_flag01 = true;
		((CBike *)pVehicle)->m_fTraction = m_fTraction;
	}
	return pVehicle;
}

void
CGarage::StoreAndRemoveCarsForThisHideOut(CStoredCar *aCars, int32 nMax)
{
	int index = NUM_GARAGE_STORED_CARS - 1;
	CStoredCar *car = &aCars[index];
	for (; index >= 0; index--, car--)
		car->Init();
	index = 0;
	CVehiclePool *pool = CPools::GetVehiclePool();
	int i = pool->GetSize();
	while (i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (pVehicle && IsPointInsideGarage(pVehicle->GetPosition())) {
			if (pVehicle->GetStatus() == STATUS_WRECKED) {
				CWorld::Players[CWorld::PlayerInFocus].CancelPlayerEnteringCars(pVehicle);
				CWorld::Remove(pVehicle);
				delete pVehicle;
				continue;
			}
			bool bHasBomb = false;
			if (pVehicle->IsCar()) {
				if (((CAutomobile *)pVehicle)->m_bombType)
					bHasBomb = true;
			} else if (pVehicle->m_vehType == VEHICLE_TYPE_BIKE) {
				if (((CBike *)pVehicle)->m_bombType)
					bHasBomb = true;
			}
			if (bHasBomb || pVehicle->VehicleCreatedBy == MISSION_VEHICLE) {
				if (!pVehicle->bIsReward)
					continue;
			}
			if (index < Min(nMax, (int32)NUM_GARAGE_STORED_CARS) && !EntityHasASphereWayOutsideGarage(pVehicle, 1.0f)) {
				aCars[index].StoreCar(pVehicle);
				index++;
			}
			CWorld::Players[CWorld::PlayerInFocus].CancelPlayerEnteringCars(pVehicle);
			CWorld::Remove(pVehicle);
			delete pVehicle;
		}
	}
	for (; index < NUM_GARAGE_STORED_CARS; index++)
		aCars[index].Init();
}

bool
CGarage::RestoreCarsForThisHideOut(CStoredCar *aCars)
{
	int i;
	for (i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		if (aCars[i].HasCar()) {
			CVehicle *pVehicle = aCars[i].RestoreCar();
			if (pVehicle) {
				CWorld::Add(pVehicle);
				aCars[i].Init();
			}
		}
	}
	for (i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		if (aCars[i].HasCar())
			return false;
	}
	return true;
}

bool
CGarages::IsPointInAGarageCameraZone(CVector point)
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		switch (aGarages[i].m_eGarageType) {
		case GARAGE_NONE: break;
		case GARAGE_COLLECTCARS_1:
		case GARAGE_COLLECTCARS_2:
		case GARAGE_COLLECTCARS_3:
		case GARAGE_COLLECTCARS_4:
			if (aGarages[i].IsPointInsideGarage(point, 0.5f))
				return true;
			break;
		default:
			if (aGarages[i].IsPointInsideGarage(point, 0.5f))
				return true;
			break;
		}
	}
	return false;
}

bool
CGarages::CameraShouldBeOutside()
{
	return bCamShouldBeOutside;
}

void
CGarages::GivePlayerDetonator()
{
	CPlayerPed *pPed = FindPlayerPed();
	int slot = CWeaponInfo::GetWeaponInfo(WEAPONTYPE_DETONATOR)->m_nWeaponSlot;
	pPed->GiveWeapon(WEAPONTYPE_DETONATOR, 1, true);
	pPed->m_weapons[slot].m_eWeaponState = WEAPONSTATE_READY;
	pPed->m_nSelectedWepSlot = slot;
	if (pPed->m_storedWeapon != WEAPONTYPE_UNIDENTIFIED)
		pPed->m_storedWeapon = WEAPONTYPE_DETONATOR;
}

float
CGarages::FindDoorHeightForMI(uint32 mi)
{
	return CModelInfo::GetColModel(mi)->boundingBox.max.z - CModelInfo::GetColModel(mi)->boundingBox.min.z - 0.1f;
}

void
CGarage::TidyUpGarage()
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i; i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (pVehicle && (pVehicle->IsCar() || pVehicle->m_vehType == VEHICLE_TYPE_BIKE)) {
			if (IsPointInsideGarage(pVehicle->GetPosition())) {
				if (pVehicle->GetStatus() == STATUS_WRECKED || pVehicle->GetUp().z < 0.5f) {
					CWorld::Remove(pVehicle);
					delete pVehicle;
				}
			}
		}
	}
}

void
CGarage::TidyUpGarageClose()
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i; i--) {
		CVehicle *pVehicle = pool->GetSlot(i);
		if (!pVehicle)
			continue;
		if (!pVehicle->IsCar() && pVehicle->m_vehType != VEHICLE_TYPE_BIKE)
			continue;
		if (pVehicle->GetStatus() != STATUS_WRECKED || !IsEntityTouching3D(pVehicle))
			continue;
		bool bRemove = false;
		if (m_eGarageState == GS_FULLYCLOSED)
			bRemove = true;
		else {
			CColModel *pColModel = pVehicle->GetColModel();
			for (int j = 0; j < pColModel->numSpheres; j++) {
				CVector pos;
				pos = *pVehicle * CVector(pColModel->GetSphere(j).center);
				if (!IsPointInsideGarage(pos, pColModel->GetSphere(j).radius))
					bRemove = true;
			}
		}
		if (bRemove) {
			CWorld::Remove(pVehicle);
			delete pVehicle;
		}
	}
}

void
CGarages::PlayerArrestedOrDied()
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		if (aGarages[i].m_eGarageType != GARAGE_NONE)
			aGarages[i].PlayerArrestedOrDied();
	}
	MessageEndTime = 0;
	MessageStartTime = 0;
}

void
CGarage::PlayerArrestedOrDied()
{
	switch (m_eGarageType) {
	case GARAGE_BOMBSHOP1:
	case GARAGE_BOMBSHOP2:
	case GARAGE_BOMBSHOP3:
	case GARAGE_RESPRAY:
	case GARAGE_CRUSHER:
		switch (m_eGarageState) {
		case GS_FULLYCLOSED:
		case GS_CLOSING:
		case GS_OPENING: m_eGarageState = GS_OPENING; break;
		case GS_OPENED: break;
		}
		break;
	case GARAGE_MISSION:
	case GARAGE_COLLECTORSITEMS:
	case GARAGE_COLLECTSPECIFICCARS:
	case GARAGE_COLLECTCARS_1:
	case GARAGE_COLLECTCARS_2:
	case GARAGE_COLLECTCARS_3:
	case GARAGE_FORCARTOCOMEOUTOF:
	case GARAGE_60SECONDS:
	case GARAGE_MISSION_KEEPCAR:
	case GARAGE_FOR_SCRIPT_TO_OPEN:
	case GARAGE_HIDEOUT_ONE:
	case GARAGE_HIDEOUT_TWO:
	case GARAGE_HIDEOUT_THREE:
	case GARAGE_FOR_SCRIPT_TO_OPEN_AND_CLOSE:
	case GARAGE_KEEPS_OPENING_FOR_SPECIFIC_CAR:
	case GARAGE_MISSION_KEEPCAR_REMAINCLOSED:
	case GARAGE_COLLECTCARS_4:
	case GARAGE_FOR_SCRIPT_TO_OPEN_FOR_CAR:
	case GARAGE_HIDEOUT_FOUR:
	case GARAGE_HIDEOUT_FIVE:
	case GARAGE_HIDEOUT_SIX:
	case GARAGE_HIDEOUT_SEVEN:
	case GARAGE_HIDEOUT_EIGHT:
	case GARAGE_HIDEOUT_NINE:
	case GARAGE_HIDEOUT_TEN:
	case GARAGE_HIDEOUT_ELEVEN:
	case GARAGE_HIDEOUT_TWELVE:
		switch (m_eGarageState) {
		case GS_FULLYCLOSED: break;
		case GS_OPENED:
		case GS_CLOSING:
		case GS_OPENING: m_eGarageState = GS_CLOSING; break;
		}
		break;
	}
}

void
CGarage::CenterCarInGarage(CVehicle *pVehicle)
{
	if (IsAnyOtherCarTouchingGarage(FindPlayerVehicle()))
		return;
	if (IsAnyOtherPedTouchingGarage(FindPlayerPed()))
		return;
	CVector centre, offset;
	CVector pos = pVehicle->GetPosition();
	centre = CVector(GARAGE_CENTER_X, GARAGE_CENTER_Y, pos.z);
	offset = centre - pos;
	float distance = offset.Magnitude();
	if (distance < RESPRAY_CENTERING_COEFFICIENT) {
		pVehicle->px = centre.x;
		pVehicle->py = centre.y;
	} else {
		pVehicle->px += offset.x * (RESPRAY_CENTERING_COEFFICIENT / distance);
		pVehicle->py += offset.y * (RESPRAY_CENTERING_COEFFICIENT / distance);
	}
	if (!IsEntityEntirelyInside3D(pVehicle, 0.3f))
		pVehicle->SetTranslateOnly(pos.x, pos.y, pos.z);
}

bool
CGarage::IsPointInsideGarage(CVector pos)
{
	if (pos.z < m_vecCorner1.z)
		return false;
	if (pos.z > m_fSupZ)
		return false;
	float x = pos.x - m_vecCorner1.x;
	float y = pos.y - m_vecCorner1.y;
	float dot = x * m_vDir1.x + y * m_vDir1.y;
	if (dot < 0.0f)
		return false;
	if (dot > m_fDir1Len)
		return false;
	dot = x * m_vDir2.x + y * m_vDir2.y;
	if (dot < 0.0f)
		return false;
	if (dot > m_fDir2Len)
		return false;
	return true;
}

bool
CGarage::IsPointInsideGarage(CVector pos, float fMargin)
{
	if (pos.z < m_vecCorner1.z - fMargin)
		return false;
	if (pos.z > m_fSupZ + fMargin)
		return false;
	float x = pos.x - m_vecCorner1.x;
	float y = pos.y - m_vecCorner1.y;
	float dot = x * m_vDir1.x + y * m_vDir1.y;
	if (dot < -fMargin)
		return false;
	if (dot > m_fDir1Len + fMargin)
		return false;
	dot = x * m_vDir2.x + y * m_vDir2.y;
	if (dot < -fMargin)
		return false;
	if (dot > m_fDir2Len + fMargin)
		return false;
	return true;
}

void
CGarages::CloseHideOutGaragesBeforeSave()
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		//! FAKE: the casts from the fourth comparison on; the original masks the byte again only there
		int32 type = aGarages[i].m_eGarageType;
		if (type == GARAGE_HIDEOUT_ONE || type == GARAGE_HIDEOUT_TWO || type == GARAGE_HIDEOUT_THREE ||
			(uint8)type == GARAGE_HIDEOUT_FOUR || (uint8)type == GARAGE_HIDEOUT_FIVE ||
			(uint8)type == GARAGE_HIDEOUT_SIX || (uint8)type == GARAGE_HIDEOUT_SEVEN ||
			(uint8)type == GARAGE_HIDEOUT_EIGHT || (uint8)type == GARAGE_HIDEOUT_NINE ||
			(uint8)type == GARAGE_HIDEOUT_TEN || (uint8)type == GARAGE_HIDEOUT_ELEVEN ||
			(uint8)type == GARAGE_HIDEOUT_TWELVE) {
			CGarage *pGarage = &aGarages[i];
			if (pGarage->m_eGarageState != GS_FULLYCLOSED) {
				pGarage->m_eGarageState = GS_FULLYCLOSED;
				pGarage->StoreAndRemoveCarsForThisHideOut(
					aCarsInSafeHouse[FindSafeHouseIndexForGarageType(pGarage->m_eGarageType)], NUM_GARAGE_STORED_CARS);
				pGarage->RemoveCarsBlockingDoorNotInside();
				pGarage->m_fDoorPos = 0.0f;
				pGarage->UpdateDoorsHeight();
			}
		}
	}
}

int32
CGarages::CountCarsInHideoutGarage(uint8 type)
{
	int32 total = 0;
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		if (aCarsInSafeHouse[FindSafeHouseIndexForGarageType(type)][i].HasCar())
			total++;
	}
	return total;
}

int32
CGarage::FindMaxNumStoredCarsForGarage()
{
	int32 num = m_nMaxStoredCars;
	if (num >= NUM_GARAGE_STORED_CARS)
		num = NUM_GARAGE_STORED_CARS;
	return num;
}

bool
CGarages::IsPointWithinHideOutGarage(CVector &point)
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		switch (aGarages[i].m_eGarageType) {
		case GARAGE_HIDEOUT_ONE:
		case GARAGE_HIDEOUT_TWO:
		case GARAGE_HIDEOUT_THREE:
		case GARAGE_HIDEOUT_FOUR:
		case GARAGE_HIDEOUT_FIVE:
		case GARAGE_HIDEOUT_SIX:
		case GARAGE_HIDEOUT_SEVEN:
		case GARAGE_HIDEOUT_EIGHT:
		case GARAGE_HIDEOUT_NINE:
		case GARAGE_HIDEOUT_TEN:
		case GARAGE_HIDEOUT_ELEVEN:
		case GARAGE_HIDEOUT_TWELVE:
			if (aGarages[i].IsPointInsideGarage(point))
				return true;
			break;
		}
	}
	return false;
}

bool
CGarages::IsPointWithinAnyGarage(CVector &point)
{
	for (int i = 0; i < NUM_GARAGES; i++) {
		switch (aGarages[i].m_eGarageType) {
		case GARAGE_NONE: break;
		default:
			if (aGarages[i].IsPointInsideGarage(point))
				return true;
			break;
		}
	}
	return false;
}

void
CGarages::SetAllDoorsBackToOriginalHeight()
{
	//! GUESS: the test as a break; as the condition of the loop the compiler counts down
	for (int i = 0;; i++) {
		if (i >= NUM_GARAGES)
			break;
		CGarage *pGarage = &aGarages[i];
		switch (pGarage->m_eGarageType) {
		case GARAGE_NONE: break;
		default:
			pGarage->RefreshDoorPointers(true);
			if (aGarages[i].m_pDoor1) {
				pGarage->m_pDoor1->GetPosition().x = pGarage->m_fDoor1X;
				pGarage->m_pDoor1->GetPosition().y = pGarage->m_fDoor1Y;
				pGarage->m_pDoor1->GetPosition().z = pGarage->m_fDoor1Z;
				if (pGarage->m_pDoor1->IsObject())
					((CObject *)pGarage->m_pDoor1)->m_objectMatrix.GetPosition().z = pGarage->m_fDoor1Z;
				if (pGarage->m_bRotatedDoor)
					pGarage->BuildRotatedDoorMatrix(pGarage->m_pDoor1, 0.0f);
				pGarage->m_pDoor1->UpdateRW();
				pGarage->m_pDoor1->UpdateRslNode();
			}
			if (pGarage->m_pDoor2) {
				pGarage->m_pDoor2->GetPosition().x = pGarage->m_fDoor2X;
				pGarage->m_pDoor2->GetPosition().y = pGarage->m_fDoor2Y;
				pGarage->m_pDoor2->GetPosition().z = pGarage->m_fDoor2Z;
				if (pGarage->m_pDoor2->IsObject())
					((CObject *)pGarage->m_pDoor2)->m_objectMatrix.GetPosition().z = pGarage->m_fDoor2Z;
				if (pGarage->m_bRotatedDoor)
					pGarage->BuildRotatedDoorMatrix(pGarage->m_pDoor2, 0.0f);
				pGarage->m_pDoor2->UpdateRW();
				pGarage->m_pDoor2->UpdateRslNode();
			}
			break;
		}
	}
}

int32
CGarages::FindSafeHouseIndexForGarageType(int32 type)
{
	switch (type) {
	case GARAGE_HIDEOUT_ONE: return 0;
	case GARAGE_HIDEOUT_TWO: return 1;
	case GARAGE_HIDEOUT_THREE: return 2;
	case GARAGE_HIDEOUT_FOUR: return 3;
	case GARAGE_HIDEOUT_FIVE: return 4;
	case GARAGE_HIDEOUT_SIX: return 5;
	case GARAGE_HIDEOUT_SEVEN: return 6;
	case GARAGE_HIDEOUT_EIGHT: return 7;
	case GARAGE_HIDEOUT_NINE: return 8;
	case GARAGE_HIDEOUT_TEN: return 9;
	case GARAGE_HIDEOUT_ELEVEN: return 10;
	case GARAGE_HIDEOUT_TWELVE: return 11;
	}
	return 0;
}

#define WRITE_GARAGE_DATA(value) (*(__typeof__(value) *)buf = value, buf += sizeof(value))

#ifdef LCS_64
// A garage in a saved game has the layout of the original: three pointers of 4 bytes, which loading sets to nil anyway
struct sSavedGarage { // 0x100
	uint8 start[0x18];
	uint32 doors[2]; // 0x18
	uint8 middle[0x9C]; // 0x20
	uint32 target;  // 0xBC
	uint8 end[0x40]; // 0xC0
};
typedef char check_saved_garage[(sizeof(sSavedGarage) == 0x100 && offsetof(CGarage, m_pDoor1) == 0x18 &&
									offsetof(CGarage, m_pTarget) - offsetof(CGarage, m_bDoor1PoolIndex) >= 0x9C &&
									sizeof(CGarage) - offsetof(CGarage, m_sStoredCar) == 0x40)
		? 1
		: -1] __attribute__((unused));

static void
SaveGarage(uint8 *buf, const CGarage &garage)
{
	sSavedGarage saved;
	const uint8 *from = (const uint8 *)&garage;
	memset(&saved, 0, sizeof(saved));
	memcpy(saved.start, from, sizeof(saved.start));
	memcpy(saved.middle, from + offsetof(CGarage, m_bDoor1PoolIndex), sizeof(saved.middle));
	memcpy(saved.end, from + offsetof(CGarage, m_sStoredCar), sizeof(saved.end));
	memcpy(buf, &saved, sizeof(saved));
}

static void
LoadGarage(CGarage &garage, const uint8 *buf)
{
	sSavedGarage saved;
	uint8 *to = (uint8 *)&garage;
	memcpy(&saved, buf, sizeof(saved));
	memcpy(to, saved.start, sizeof(saved.start));
	memcpy(to + offsetof(CGarage, m_bDoor1PoolIndex), saved.middle, sizeof(saved.middle));
	memcpy(to + offsetof(CGarage, m_sStoredCar), saved.end, sizeof(saved.end));
}
#endif

void
CGarages::Save(uint8 *buffer, uint32 *size)
{
	CloseHideOutGaragesBeforeSave();
	uint8 *buf = buffer;
	*size = 10692; // more than is written: 40 + sizeof(aCarsInSafeHouse) + sizeof(aGarages)
	WRITE_GARAGE_DATA(NumGarages);
	if (BombsAreFree)
		*(int32 *)buf = 1;
	else
		*(int32 *)buf = 0;
	buf += 4;
	if (RespraysAreFree)
		*(int32 *)buf = 1;
	else
		*(int32 *)buf = 0;
	buf += 4;
	WRITE_GARAGE_DATA(CarsCollected);
	WRITE_GARAGE_DATA(BankVansCollected);
	WRITE_GARAGE_DATA(PoliceCarsCollected);
	WRITE_GARAGE_DATA(CarTypesCollected[0]);
	WRITE_GARAGE_DATA(CarTypesCollected[1]);
	WRITE_GARAGE_DATA(CarTypesCollected[2]);
	WRITE_GARAGE_DATA(CarTypesCollected[3]);
	WRITE_GARAGE_DATA(LastTimeHelpMessage);
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		for (int j = 0; j < TOTAL_HIDEOUT_GARAGES; j++)
			WRITE_GARAGE_DATA(aCarsInSafeHouse[j][i]);
	}
	for (int i = 0; i < NUM_GARAGES; i++)
#ifdef LCS_64
		SaveGarage(buf, aGarages[i]), buf += sizeof(sSavedGarage);
#else
		WRITE_GARAGE_DATA(aGarages[i]);
#endif
}

void
CGarages::Load(uint8 *buf, uint32 size)
{
	CloseHideOutGaragesBeforeSave();
	NumGarages = *(uint32 *)buf;
	buf += sizeof(uint32);
	if (*(int32 *)buf)
		BombsAreFree = true;
	else
		BombsAreFree = false;
	buf += 4;
	if (*(int32 *)buf)
		RespraysAreFree = true;
	else
		RespraysAreFree = false;
	buf += 4;
	CarsCollected = *(int32 *)buf;
	buf += sizeof(int32);
	BankVansCollected = *(int32 *)buf;
	buf += sizeof(int32);
	PoliceCarsCollected = *(int32 *)buf;
	buf += sizeof(int32);
	CarTypesCollected[0] = *(int32 *)buf;
	buf += sizeof(int32);
	CarTypesCollected[1] = *(int32 *)buf;
	buf += sizeof(int32);
	CarTypesCollected[2] = *(int32 *)buf;
	buf += sizeof(int32);
	CarTypesCollected[3] = *(int32 *)buf;
	buf += sizeof(int32);
	LastTimeHelpMessage = *(uint32 *)buf;
	buf += sizeof(uint32);
	for (int i = 0; i < NUM_GARAGE_STORED_CARS; i++) {
		for (int j = 0; j < TOTAL_HIDEOUT_GARAGES; j++) {
			aCarsInSafeHouse[j][i] = *(CStoredCar *)buf;
			buf += sizeof(CStoredCar);
		}
	}
	for (int i = 0; i < NUM_GARAGES; i++) {
#ifdef LCS_64
		LoadGarage(aGarages[i], buf);
		buf += sizeof(sSavedGarage);
#else
		aGarages[i] = *(CGarage *)buf;
		buf += sizeof(CGarage);
#endif
		CGarage *pGarage = &aGarages[i];
		pGarage->m_pDoor1 = nil;
		pGarage->m_pDoor2 = nil;
		pGarage->m_pTarget = nil;
		pGarage->m_bRecreateDoorOnNextRefresh = true;
		pGarage->RefreshDoorPointers(true);
		if (pGarage->m_eGarageType == GARAGE_CRUSHER)
			pGarage->UpdateCrusherAngle();
		else
			pGarage->UpdateDoorsHeight();
	}
	MessageEndTime = 0;
	MessageStartTime = 0;
	bCamShouldBeOutside = false;
	if (hGarages == AEHANDLE_NONE_GARAGE) {
		hGarages = DMAudio.CreateEntity(AUDIOTYPE_GARAGE, (void *)1);
		if (hGarages >= 0)
			DMAudio.SetEntityStatus(hGarages, true);
	}
}

bool
CGarages::IsModelIndexADoor(uint32 id)
{
	if (id == gpModelIndices->MI_GARAGEDOOR[0])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[15])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[25])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[26])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[27])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[28])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[29])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[30])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[31])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[32])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[33])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[34])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[35])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[36])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[37])
		return true;
	if (id == gpModelIndices->MI_CRUSHERBODY)
		return true;
	if (id == gpModelIndices->MI_CRUSHERLID)
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[1])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[2])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[3])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[4])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[5])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[6])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[7])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[8])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[9])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[10])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[11])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[12])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[13])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[14])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[16])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[17])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[18])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[19])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[20])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[21])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[22])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[23])
		return true;
	if (id == gpModelIndices->MI_GARAGEDOOR[24])
		return true;
	return id == gpModelIndices->MI_GARAGEDOOR39;
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
extern const int32 gaCarsToCollectInCraigsGarages[4][16] = {
	{ 156, 206, 207, 130, 141, 185, 186, 187, 189, 205, 136, 142, 160, 137, 155, 131 },
	{ 156, 206, 207, 130, 141, 185, 186, 187, 189, 205, 136, 142, 160, 137, 155, 131 },
	{ 156, 206, 207, 130, 141, 185, 186, 187, 189, 205, 136, 142, 160, 137, 155, 131 },
	{ 156, 206, 207, 130, 141, 185, 186, 187, 189, 205, 136, 142, 160, 137, 155, 131 },
}; // 0x38E310
CGarage CGarages::aGarages[32]; // 0x40A870
int32 CGarages::CarTypesCollected[4]; // 0x661990
CStoredCar CGarages::aCarsInSafeHouse[12][4]; // 0x6619A0
