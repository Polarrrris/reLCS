// PedChat.cpp. Follows Vice City, adapted to the LCS code
#include "ped.h"
#include "animation.h"
#include "modelinfo.h"
#include "world.h"
#include "vehicle.h"
#include "object.h"
#include "general.h"
#include "timer.h"
#include "pools.h"
#include "streaming.h"
#include "camera.h"
#include "dmaudio.h"
#include "surface.h"
#include "weather.h"
#include "stats.h"
#include "pad.h"
#include "pathfind.h"
#include "population.h"
#include "fire.h"
#include "pickups.h"
#include "phones.h"
#include "accident.h"
#include "explosion.h"
#include "particle.h"
#include "script.h"
#include "carctrl.h"
#include "radar.h"
#include "waterlevel.h"
#include "pointlights.h"
#include "shotinfo.h"
#include "bulletinfo.h"
#include "projectileinfo.h"
#include "darkel.h"
#include "pedplacement.h"
#include "particleobject.h"
#include "glass.h"
#include "carai.h"
#include "collision.h"
#include "coronas.h"
#include "shadows.h"
#include "timecycle.h"
#include "effect2d.h"
#include "pedattractor.h"
#include "pedmisc.h"
#include "render.h"
#include "trafficlights.h"
#include "clock.h"
#include "zones.h"
#include "garages.h"

bool
CPed::RunToReportCrime(eCrimeType crimeToReport)
{
	if (m_nPedState != PED_SEEK_POS) {
		CVector pos = GetPosition();
		int32 phoneId = gPhoneInfo.FindNearestFreePhone(&pos);
		if (phoneId != -1 && gPhoneInfo.m_aPhones[phoneId].m_nState == PHONE_STATE_FREE) {
			bRunningToPhone = true;
			SetMoveState(PEDMOVE_RUN);
			SetSeek(CVector(gPhoneInfo.m_aPhones[phoneId].m_vecPos), 0.3f);
			m_phoneId = phoneId;
			m_crimeToReportOnPhone = crimeToReport;
			return true;
		}
	}
	return false;
}

bool
CPed::ServiceTalkingWhenDead()
{
	return m_speech.m_queuedSound == SOUND_PED_DEATH;
}

void
CPed::StopNextCommentPhrase()
{
	m_speech.m_queuedSound = 209; // SOUND_NO_SOUND
}

void
CPed::ServiceTalking()
{
	if (bBodyPartJustCameOff && m_bodyPartBleeding == PED_HEAD)
		return;
	if (!CGame::germanGame && m_pFire)
		m_speech.m_queuedSound = SOUND_PED_BURNING;
	if (m_speech.m_queuedSound != SOUND_NO_SOUND) {
		uint32 time = CTimer::GetTimeInMilliseconds();
		if (m_speech.m_queuedSound == SOUND_PED_DEATH)
			m_speech.m_soundStart = time - 1;
		if (m_speech.m_soundStart < time) {
			uint32 index = m_speech.m_queuedSound - SOUND_PED_DEATH;
			if (index < ARRAY_SIZE(CommentWaitTime) &&
				CommentWaitTime[index].m_nNextTime < CTimer::GetTimeInMilliseconds()) {
				DMAudio.PlayOneShot(m_audioEntityId, m_speech.m_queuedSound, 1.0f);
				m_speech.m_lastSoundStart = time;
				m_speech.m_soundStart = time +
					CommentWaitTime[m_speech.m_queuedSound - SOUND_PED_DEATH].m_nFixedDelayTime +
					CGeneral::GetRandomNumberInRange(
						0, CommentWaitTime[m_speech.m_queuedSound - SOUND_PED_DEATH].m_nOverrideFixedDelayTime);
				if (m_speech.m_queuedSound == 128 && IsPlayer())
					m_speech.m_soundStart += 2000;
				//! MAYBE: two equal branches, needed for the match
				if (index < ARRAY_SIZE(CommentWaitTime))
					CommentWaitTime[m_speech.m_queuedSound - SOUND_PED_DEATH].m_nNextTime =
						CTimer::GetTimeInMilliseconds() +
						CommentWaitTime[m_speech.m_queuedSound - SOUND_PED_DEATH].m_nRepeatDelay;
				m_speech.m_lastQueuedSound = m_speech.m_queuedSound;
				m_speech.m_queuedSound = SOUND_NO_SOUND;
			} else {
				m_speech.m_queuedSound = SOUND_NO_SOUND;
			}
		}
	}
}

void
CPed::Say(uint16 audio)
{
	if ((uint16)(audio - SOUND_PED_DEATH) >= ARRAY_SIZE(CommentWaitTime)) {
		DebugPrintf("Phrase out of bounds\n");
		return;
	}
	if (3.0f + TheCamera.GetPosition().z < GetPosition().z)
		return;
	if (TheCamera.m_CameraAverageSpeed > 1.65f) {
		switch (audio) {
		case 104:
		case 105:
		case 106: break;
		default: return;
		}
	} else if (TheCamera.m_CameraAverageSpeed > 1.25f) {
		switch (audio) {
		case 103:
		case 104:
		case 105:
		case 106:
		case 137:
		case 142: break;
		default: return;
		}
	} else if (TheCamera.m_CameraAverageSpeed > 0.9f) {
		switch (audio) {
		case 103:
		case 104:
		case 105:
		case 106:
		case 108:
		case 120:
		case 137:
		case 142:
		case 144:
		case 145:
		case 146: break;
		default: return;
		}
	}
	if (audio < m_speech.m_queuedSound) {
		if (audio != m_speech.m_lastQueuedSound || audio == SOUND_PED_DEATH ||
			m_speech.m_lastSoundStart + CommentWaitTime[audio - SOUND_PED_DEATH].m_nOverrideMaxRandomDelayTime +
					(uint32)CGeneral::GetRandomNumberInRange(
						0, CommentWaitTime[audio - SOUND_PED_DEATH].m_nMaxRandomDelayTime) <=
				CTimer::GetTimeInMilliseconds()) {
			if ((uint16)(audio - SOUND_PED_DEATH) >= ARRAY_SIZE(CommentWaitTime))
				DebugPrintf("Phrase out of bounds (2)\n");
			else
				m_speech.m_queuedSound = audio;
		}
	}
}

// Data that is declared elsewhere; values from the original executable (pc/data.py)
PedAudioData CommentWaitTime[56] = { { 500, 800, 500, 2, 3000, 0 }, { 500, 800, 500, 2, 1000, 0 },
	{ 500, 800, 500, 2, 1000, 0 }, { 500, 800, 500, 2, 1000, 0 }, { 100, 2, 100, 2, 1000, 0 },
	{ 1500, 500, 1500, 1000, 3000, 0 }, { 2000, 50, 2050, 1000, 3000, 0 }, { 5000, 2000, 7000, 3000, 2500, 0 },
	{ 5000, 2000, 7000, 3000, 3300, 0 }, { 300, 200, 500, 200, 3600, 0 }, { 3000, 1000, 4000, 1000, 2600, 0 },
	{ 6000, 6000, 6000, 6000, 2800, 0 }, { 6000, 6000, 6000, 6000, 2800, 0 }, { 4000, 1000, 5000, 1000, 3200, 0 },
	{ 3000, 1000, 4000, 1000, 2000, 0 }, { 1000, 1000, 2000, 2000, 3400, 0 }, { 1000, 500, 2000, 1500, 3100, 0 },
	{ 1700, 1000, 3000, 1000, 3000, 0 }, { 800, 200, 1000, 500, 2000, 0 }, { 800, 200, 1000, 500, 2200, 0 },
	{ 800, 400, 2000, 1000, 2600, 0 }, { 800, 400, 2000, 1000, 3200, 0 }, { 2000, 2000, 4000, 4000, 3400, 0 },
	{ 2000, 2000, 4000, 1000, 3200, 0 }, { 4000, 1000, 5000, 1000, 2000, 0 }, { 800, 400, 1200, 500, 3000, 0 },
	{ 5000, 1000, 6000, 2000, 3500, 0 }, { 5000, 1000, 6000, 2000, 3300, 0 }, { 5000, 1000, 6000, 2000, 3100, 0 },
	{ 5000, 1000, 6000, 2000, 2900, 0 }, { 5000, 1000, 6000, 2000, 2700, 0 }, { 5000, 1000, 6000, 2000, 2500, 0 },
	{ 5000, 1000, 6000, 2000, 2300, 0 }, { 4000, 2000, 7000, 2000, 3500, 0 }, { 1000, 300, 2000, 1000, 3000, 0 },
	{ 1500, 1000, 2500, 1000, 3000, 0 }, { 200, 200, 200, 200, 1000, 0 }, { 2000, 1000, 4000, 1000, 3200, 0 },
	{ 2000, 1000, 4000, 1000, 4000, 0 }, { 1000, 500, 3000, 1000, 3000, 0 }, { 1000, 500, 1000, 1000, 3000, 0 },
	{ 3000, 2000, 5000, 1000, 3000, 0 }, { 3000, 2000, 5000, 1000, 2500, 0 }, { 3000, 2000, 3000, 2000, 3500, 0 },
	{ 2000, 1000, 3000, 1000, 3000, 0 }, { 2500, 1000, 5000, 5000, 3000, 0 }, { 2000, 1000, 3000, 2000, 3000, 0 },
	{ 4000, 1000, 5000, 1000, 3000, 0 }, { 1000, 500, 2000, 4000, 3000, 0 }, { 1000, 500, 2000, 5000, 3000, 0 },
	{ 2000, 500, 2500, 500, 2800, 0 }, { 1000, 500, 3000, 2000, 3200, 0 }, { 1600, 1000, 2000, 2000, 3000, 0 },
	{ 2000, 1000, 4000, 2000, 2500, 0 }, { 1500, 1000, 2500, 1000, 2500, 0 },
	{ 1000, 1000, 5000, 5000, 3000, 0 } }; // 0x393028
