// CPhoneInfo (0x271220-0x272060)
#include "types.h"
#include "phones.h"
#include "ped.h"
#include "animation.h"
#include "audioscriptobject.h"
#include "camera.h"
#include "general.h"
#include "messages.h"
#include "modelindices.h"
#include "object.h"
#include "pad.h"
#include "playerinfo.h"
#include "pools.h"
#include "timer.h"
#include "world.h"

enum { PLAYERCONTROL_PHONE = 0x40 };
#define HALFPI (PI / 2.0f)

void
PhonePickUpCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPhone *phone = (CPhone *)arg;
	uint16 messagesDisplayTime = 0;

	for (uint16 i = 0; i < 6; i++) {
		uint16 *msg = phone->m_apMessages[i];
		if (msg) {
			CMessages::AddMessage(msg, 3000, 0);
			messagesDisplayTime += 3000;
		}
	}

	CPhoneInfo::bDisplayingPhoneMessage = true;
	CPhoneInfo::pPhoneDisplayingMessages = phone;
	CPhoneInfo::PhoneEnableControlsTimer = CTimer::GetTimeInMilliseconds() + messagesDisplayTime;
	CPhoneInfo::bPickingUpPhone = false;

	if (phone->m_nState == PHONE_STATE_ONETIME_MESSAGE_SET) {
		phone->m_nState = PHONE_STATE_ONETIME_MESSAGE_STARTED;
	} else {
		phone->m_nState = PHONE_STATE_REPEATED_MESSAGE_STARTED;
		phone->m_repeatedMessagePickupStart = CTimer::GetTimeInMilliseconds();
	}

	CPhoneInfo::pCallBackPed->m_nMoveState = PEDMOVE_STILL;
	CAnimManager::BlendAnimation((RslElementGroup *)CPhoneInfo::pCallBackPed->m_rslObject,
		CPhoneInfo::pCallBackPed->m_animGroup, ANIM_STD_IDLE, 8.0f);
	if (assoc->blendAmount > 0.5f && CPhoneInfo::pCallBackPed)
		CAnimManager::BlendAnimation(
			(RslElementGroup *)CPhoneInfo::pCallBackPed->m_rslObject, ASSOCGRP_STD, ANIM_STD_PHONE_TALK, 8.0f);
	CPhoneInfo::pCallBackPed = nil;
}

void
PhonePutDownCB(CAnimBlendAssociation *assoc, void *arg)
{
	CPed *ped = (CPed *)arg;
	assoc->blendDelta = -1000.0f;
	assoc->flags |= ASSOC_DELETEFADEDOUT;
	CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_PHONE);
	if (assoc->blendAmount > 0.5f)
		ped->bUpdateAnimHeading = true;
	if (ped->m_nPedState == PED_MAKE_CALL)
		ped->m_nPedState = PED_IDLE;
}

CPhoneInfo::CPhoneInfo() {}

CPhone::CPhone() {}

CPhone::~CPhone() {}

void
CPhoneInfo::Initialise()
{
	CPool<CBuilding> *pool = CPools::GetBuildingPool();
	bDisplayingPhoneMessage = false;
	pPhoneDisplayingMessages = nil;
	bPickingUpPhone = false;
	pCallBackPed = nil;
	m_nMax = 0;
	m_nScriptPhonesMax = 0;
	int i = pool->GetSize();
	while (--i != -1) {
		CBuilding *building = pool->GetSlot(i);
		if (building) {
			if (building->GetModelIndex() == gpModelIndices->MI_PHONEBOOTH1) {
				m_aPhones[m_nMax].m_nState = PHONE_STATE_FREE;
				m_aPhones[m_nMax].m_vecPos = building->GetPosition();
				m_aPhones[m_nMax].m_pEntity = building;
				m_nMax++;
			}
		}
	}
}

// CPhoneInfo::Shutdown (m_nMax = 0) stands in the class: at 0x2715B0 only its store is left, without a return, and
// nothing calls it

int32
CPhoneInfo::FindNearestFreePhone(CVector *pos)
{
	int nearestPhoneId = -1;
	float nearestPhoneDist = 60.0f;

	CVector dist;
	for (int phoneId = 0; phoneId < m_nMax; phoneId++) {
		if (gPhoneInfo.m_aPhones[phoneId].m_nState == PHONE_STATE_FREE) {
			dist.x = m_aPhones[phoneId].m_vecPos.x - pos->x;
			dist.y = m_aPhones[phoneId].m_vecPos.y - pos->y;
			dist.z = 0.0f;
			float phoneDist = dist.Magnitude2D();
			if (phoneDist < nearestPhoneDist) {
				nearestPhoneDist = phoneDist;
				nearestPhoneId = phoneId;
			}
		}
	}
	return nearestPhoneId;
}

void
CPhoneInfo::Update()
{
	CPlayerPed *player = FindPlayerPed();
	CPlayerInfo *playerInfo = &CWorld::Players[CWorld::PlayerInFocus];
	if (bDisplayingPhoneMessage && CTimer::GetTimeInMilliseconds() > PhoneEnableControlsTimer) {
		playerInfo->MakePlayerSafe(false);
		TheCamera.SetWideScreenOff();
		bDisplayingPhoneMessage = false;
		pPhoneDisplayingMessages = nil;
		CAnimBlendAssociation *talkAssoc =
			RslAnimBlendElementGroupGetAssociation((RslElementGroup *)player->m_rslObject, ANIM_STD_PHONE_TALK);
		if (talkAssoc && talkAssoc->blendAmount > 0.5f) {
			talkAssoc = CAnimManager::BlendAnimation(
				(RslElementGroup *)player->m_rslObject, ASSOCGRP_STD, ANIM_STD_PHONE_OUT, 8.0f);
			talkAssoc->flags &= ~ASSOC_DELETEFADEDOUT;
			talkAssoc->SetFinishCallback(PhonePutDownCB, player);
		} else {
			CPad::GetPad(0)->SetEnablePlayerControls(PLAYERCONTROL_PHONE);
			if (player->m_nPedState == PED_MAKE_CALL)
				player->m_nPedState = PED_IDLE;
		}
	}
	bool notInCar;
	float playerX, playerY;
	if (FindPlayerVehicle()) {
		notInCar = false;
		playerX = FindPlayerVehicle()->GetPosition().x;
		playerY = FindPlayerVehicle()->GetPosition().y;
	} else {
		notInCar = true;
		playerX = player->GetPosition().x;
		playerY = player->GetPosition().y;
	}
	bool phoneRings;
	bool scratchTheCabinet;

	for (int phoneId = 0; phoneId < m_nScriptPhonesMax; phoneId++) {
		if (m_aPhones[phoneId].m_visibleToCam) {
			switch (m_aPhones[phoneId].m_nState) {
			case PHONE_STATE_ONETIME_MESSAGE_SET:
			case PHONE_STATE_REPEATED_MESSAGE_SET:
			case PHONE_STATE_REPEATED_MESSAGE_SHOWN_ONCE:
				if (!bPickingUpPhone) {
					scratchTheCabinet = (CTimer::GetTimeInMilliseconds() / 1880) % 2 == 1;
					phoneRings = (CTimer::m_snPreviousTimeInMilliseconds / 1880) % 2 == 1;
				} else {
					scratchTheCabinet = false;
					phoneRings = false;
				}
				if (scratchTheCabinet) {
					m_aPhones[phoneId].m_pEntity->uz = (CGeneral::GetRandomNumber() % 1024) / 16000.0f + 1.0f;
					if (!phoneRings)
						PlayOneShotScriptObject(
							SCRIPT_SOUND_PAYPHONE_RINGING, m_aPhones[phoneId].m_pEntity->GetPosition());
				} else {
					m_aPhones[phoneId].m_pEntity->uz = 1.0f;
				}
				m_aPhones[phoneId].m_pEntity->UpdateRW();
				m_aPhones[phoneId].m_pEntity->UpdateRslNode();

				if (notInCar && !bPickingUpPhone && player->IsPedInControl()) {
					bool isClose = Abs(playerX - m_aPhones[phoneId].m_vecPos.x) < 1.0f &&
						Abs(playerY - m_aPhones[phoneId].m_vecPos.y) < 1.0f;
					if (isClose) {
						CVector2D distToPhone(
							playerX - m_aPhones[phoneId].m_vecPos.x, playerY - m_aPhones[phoneId].m_vecPos.y);
						CEntity *entity = m_aPhones[phoneId].m_pEntity;
						if ((entity->GetForward().x * distToPhone.x + entity->GetForward().y * distToPhone.y) /
								distToPhone.Magnitude() <
							-0.85f) {
							float angleToFace = CGeneral::GetATanOfXY(playerX - entity->GetPosition().x,
													playerY - entity->GetPosition().y) +
								HALFPI;
							if (angleToFace > TWOPI)
								angleToFace = angleToFace - TWOPI;
							player->m_fRotationCur = angleToFace;
							player->m_fRotationDest = angleToFace;
							player->SetHeading(angleToFace);
							player->SetPedState(PED_MAKE_CALL);
							CPad::GetPad(0)->SetDisablePlayerControls(PLAYERCONTROL_PHONE);
							TheCamera.SetWideScreenOn();
							playerInfo->MakePlayerSafe(true);
							CAnimBlendAssociation *phonePickAssoc = CAnimManager::BlendAnimation(
								(RslElementGroup *)player->m_rslObject, ASSOCGRP_STD, ANIM_STD_PHONE_IN, 4.0f);
							phonePickAssoc->SetFinishCallback(PhonePickUpCB, &m_aPhones[phoneId]);
							bPickingUpPhone = true;
							pCallBackPed = player;
						}
					}
				}
				break;
			case PHONE_STATE_REPEATED_MESSAGE_STARTED:
				if (CTimer::GetTimeInMilliseconds() - m_aPhones[phoneId].m_repeatedMessagePickupStart > 60000)
					m_aPhones[phoneId].m_nState = PHONE_STATE_REPEATED_MESSAGE_SHOWN_ONCE;
				break;
			case PHONE_STATE_FREE:
			case PHONE_STATE_REPORTING_CRIME:
			case PHONE_STATE_2:
			case PHONE_STATE_MESSAGE_REMOVED:
			case PHONE_STATE_ONETIME_MESSAGE_STARTED: break;
			case PHONE_STATE_9:
				scratchTheCabinet = (CTimer::GetTimeInMilliseconds() / 1880) % 2 == 1;
				phoneRings = (CTimer::m_snPreviousTimeInMilliseconds / 1880) % 2 == 1;

				if (scratchTheCabinet) {
					m_aPhones[phoneId].m_pEntity->uz = (CGeneral::GetRandomNumber() % 1024) / 16000.0f + 1.0f;
					if (!phoneRings) {
						CVector playerPos = FindPlayerPed()->GetPosition();
						if (playerPos.z > -5.0f)
							PlayOneShotScriptObject(
								SCRIPT_SOUND_PAYPHONE_RINGING, m_aPhones[phoneId].m_pEntity->GetPosition());
					}
				} else {
					m_aPhones[phoneId].m_pEntity->uz = 1.0f;
				}
				m_aPhones[phoneId].m_pEntity->UpdateRW();
				m_aPhones[phoneId].m_pEntity->UpdateRslNode();
				break;
			default: break;
			}
			float dx = TheCamera.GetPosition().x - m_aPhones[phoneId].m_vecPos.x;
			float dy = TheCamera.GetPosition().y - m_aPhones[phoneId].m_vecPos.y;
			if (dx * dx + dy * dy > SQR(100.0f))
				m_aPhones[phoneId].m_visibleToCam = false;
		} else if (((CTimer::GetFrameCounter() + m_aPhones[phoneId].m_pEntity->m_randomSeed) & 0xF) == 0) {
			float dx = TheCamera.GetPosition().x - m_aPhones[phoneId].m_vecPos.x;
			float dy = TheCamera.GetPosition().y - m_aPhones[phoneId].m_vecPos.y;
			if (dx * dx + dy * dy < SQR(80.0f))
				m_aPhones[phoneId].m_visibleToCam = true;
		}
	}
}

int32
CPhoneInfo::GrabPhone(float xPos, float yPos)
{
	// "Grab" means allocating a phone to the script, not picking it up
	int nearestPhoneId = -1;
	CVector2D dist;
	CPhone oldFirstPhone;
	float nearestPhoneDist = 100.0f;

	for (int phoneId = m_nScriptPhonesMax; phoneId < m_nMax; phoneId++) {
		dist.x = m_aPhones[phoneId].m_vecPos.x - xPos;
		dist.y = m_aPhones[phoneId].m_vecPos.y - yPos;
		float phoneDistance = dist.Magnitude();
		if (phoneDistance < nearestPhoneDist) {
			nearestPhoneDist = phoneDistance;
			nearestPhoneId = phoneId;
		}
	}
	//! @bug none left: goes on with place -1, that is what lies in front of the list (reVC too). It gives the script
	//! phone 0, so do we
	PC_ONLY(if (nearestPhoneId < 0) {
		DebugPrintf("no phone for the script at %.1f %.1f, %d of %d in use\n", xPos, yPos, m_nScriptPhonesMax, m_nMax);
		return 0;
	})
	m_aPhones[nearestPhoneId].m_nState = PHONE_STATE_MESSAGE_REMOVED;

	oldFirstPhone = m_aPhones[m_nScriptPhonesMax];
	m_aPhones[m_nScriptPhonesMax] = m_aPhones[nearestPhoneId];
	m_aPhones[nearestPhoneId] = oldFirstPhone;
	int32 phone = m_nScriptPhonesMax;
	m_nScriptPhonesMax = phone + 1;
	return phone;
}

void
CPhoneInfo::SetPhoneMessage_JustOnce(
	int32 phoneId, uint16 *msg1, uint16 *msg2, uint16 *msg3, uint16 *msg4, uint16 *msg5, uint16 *msg6)
{
	if (msg1) {
		m_aPhones[phoneId].m_apMessages[0] = msg1;
		m_aPhones[phoneId].m_apMessages[1] = msg2;
		m_aPhones[phoneId].m_apMessages[2] = msg3;
		m_aPhones[phoneId].m_apMessages[3] = msg4;
		m_aPhones[phoneId].m_apMessages[4] = msg5;
		m_aPhones[phoneId].m_apMessages[5] = msg6;
		m_aPhones[phoneId].m_nState = PHONE_STATE_ONETIME_MESSAGE_SET;
	} else {
		m_aPhones[phoneId].m_nState = PHONE_STATE_MESSAGE_REMOVED;
	}
}

CPhoneInfo gPhoneInfo;
uint32 CPhoneInfo::PhoneEnableControlsTimer;
uint8 CPhoneInfo::bDisplayingPhoneMessage;
CPhone *CPhoneInfo::pPhoneDisplayingMessages;
uint8 CPhoneInfo::bPickingUpPhone;
CPed *CPhoneInfo::pCallBackPed;
