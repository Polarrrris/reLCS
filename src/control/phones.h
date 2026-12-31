// CPhone, CPhoneInfo (0x271220-0x272060)
#pragma once
#include "entity.h"
class CPed;
class CAnimBlendAssociation;
enum { NUMPHONES = 60 };
enum PhoneState {
	PHONE_STATE_FREE,
	PHONE_STATE_REPORTING_CRIME,
	PHONE_STATE_2,
	PHONE_STATE_MESSAGE_REMOVED,
	PHONE_STATE_ONETIME_MESSAGE_SET,
	PHONE_STATE_REPEATED_MESSAGE_SET,
	PHONE_STATE_REPEATED_MESSAGE_SHOWN_ONCE,
	PHONE_STATE_ONETIME_MESSAGE_STARTED,
	PHONE_STATE_REPEATED_MESSAGE_STARTED,
	PHONE_STATE_9 // just rings, the script does the rest
};
class CPhone {
public: // size 0x40
	CVector m_vecPos;  // 0x0
	uint16 *m_apMessages[6]; // 0x10
	uint32 m_repeatedMessagePickupStart; // 0x28
	CEntity *m_pEntity;  // 0x2C
	PhoneState m_nState;  // 0x30
	bool m_visibleToCam;  // 0x34
	CPhone();
	~CPhone();
};
class CPhoneInfo {
public:
	static uint32 PhoneEnableControlsTimer;
	static uint8 bDisplayingPhoneMessage; // byte
	static CPhone *pPhoneDisplayingMessages;
	static uint8 bPickingUpPhone;  // byte
	static CPed *pCallBackPed;

	int32 m_nMax;   // 0x0
	int32 m_nScriptPhonesMax; // 0x4
	CPhone m_aPhones[NUMPHONES]; // 0x10

	CPhoneInfo();
	int32 FindNearestFreePhone(CVector *pos);
	void SetPhoneMessage_JustOnce(
		int32 phoneId, uint16 *msg1, uint16 *msg2, uint16 *msg3, uint16 *msg4, uint16 *msg5, uint16 *msg6);
	int32 GrabPhone(float xPos, float yPos);
	void Initialise();
	void Shutdown() { m_nMax = 0; } // m_nScriptPhonesMax stays, as opposed to Vice City
	void Update();
};
extern CPhoneInfo gPhoneInfo;
void PhonePutDownCB(CAnimBlendAssociation *assoc, void *arg);
void PhonePickUpCB(CAnimBlendAssociation *assoc, void *arg);
