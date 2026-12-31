// cAudioManager: comments of the pedestrians, one function for each model. The numbers are samples: first one and count
#include "audiomanager.h"
#include "ped.h"
#include "modelinfo.h"
#include "timer.h"
#include "sampman.h"

uint32
cAudioManager::GetPlayerTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx, phrase, count;
	if (m_bIsPlayerShutUp)
		return NO_SAMPLE;
	switch (sound) {
	case SOUND_PED_DEATH:
	case SOUND_PED_PLAYER_AFTERSEX: return NO_SAMPLE;
	case SOUND_PED_DAMAGE:
	case SOUND_PED_BULLET_HIT: GetPhrase(sfx, ped->m_lastComment, 4797, 16); break;
	case SOUND_PED_HIT:
	case SOUND_PED_DEFEND: GetPhrase(sfx, ped->m_lastComment, 4813, 15); break;
	case SOUND_PED_LAND: GetPhrase(sfx, ped->m_lastComment, 4785, 12); break;
	case SOUND_PED_BURNING: GetPhrase(sfx, ped->m_lastComment, 4828, 7); break;
	case SOUND_PED_PLAYER_REACTTOCOP:
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4835;
			count = 12;
			break;
		case 2:
			phrase = 4229;
			count = 16;
			break;
		case 3:
			phrase = 4482;
			count = 25;
			break;
		case 0:
		default:
			phrase = 4482;
			count = 25;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	case SOUND_PED_PLAYER_FARFROMCOPS: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4847;
			count = 25;
			break;
		case 2:
			phrase = 4245;
			count = 25;
			break;
		case 3:
			phrase = 4506;
			count = 20;
			break;
		case 0:
		default:
			phrase = 4506;
			count = 20;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CRASH_CAR:
	case SOUND_PED_ANNOYED_DRIVER: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4872;
			count = 25;
			break;
		case 2:
			phrase = 4270;
			count = 29;
			break;
		case 3:
			phrase = 5009;
			count = 17;
			break;
		case 0:
		default:
			phrase = 4526;
			count = 31;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	case SOUND_PED_ATTACK: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4897;
			count = 18;
			break;
		case 2:
			phrase = 4299;
			count = 39;
			break;
		case 3:
			phrase = 5026;
			count = 20;
			break;
		case 0:
		default:
			phrase = 4557;
			count = 42;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	case SOUND_PED_CAR_JACKED: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4915;
			count = 11;
			break;
		case 2:
			phrase = 4338;
			count = 16;
			break;
		case 3:
			phrase = 5046;
			count = 17;
			break;
		case 0:
		default:
			phrase = 4599;
			count = 23;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	case SOUND_PED_CAR_JACKING: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4926;
			count = 25;
			break;
		case 2:
			phrase = 4354;
			count = 33;
			break;
		case 3:
			phrase = 5063;
			count = 12;
			break;
		case 0:
		default:
			phrase = 4622;
			count = 39;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	case SOUND_PED_MUGGING: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 8)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		return NO_SAMPLE;
	}
	case SOUND_PED_SOLICIT: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 4)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4399;
			count = 8;
			break;
		case 2:
			phrase = 4399;
			count = 8;
			break;
		case 3:
			phrase = 5090;
			count = 11;
			break;
		case 0:
		default:
			phrase = 4677;
			count = 18;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	case SOUND_PED_AIMING: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 8)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 1:
			phrase = 4960;
			count = 18;
			break;
		case 2:
			phrase = 4407;
			count = 29;
			break;
		case 3:
			phrase = 5101;
			count = 19;
			break;
		case 0:
		default:
			phrase = 4695;
			count = 35;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	case SOUND_PED_PLAYER_BEFORESEX:
		switch (m_nPlayerMood) {
		case 2:
			phrase = 4436;
			count = 10;
			break;
		case 0:
			phrase = 4730;
			count = 11;
			break;
		case 1:
			phrase = 4436;
			count = 10;
			break;
		case 3:
			phrase = 5120;
			count = 10;
			break;
		default:
			phrase = 4730;
			count = 10;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	case SOUND_PED_ON_FIRE: {
		static uint8 cooldown = 0;
		if (cooldown != 0) {
			if (++cooldown == 8)
				cooldown = 0;
			return NO_SAMPLE;
		}
		cooldown = 1;
		switch (m_nPlayerMood) {
		case 2:
			phrase = 4446;
			count = 36;
			break;
		case 0:
			phrase = 4741;
			count = 30;
			break;
		case 1:
			phrase = 4978;
			count = 31;
			break;
		case 3:
			phrase = 5130;
			count = 26;
			break;
		default:
			phrase = 4730;
			count = 30;
			break;
		}
		GetPhrase(sfx, ped->m_lastComment, phrase, count);
		break;
	}
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGenericMaleTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	m_bGenericSfx = 1;
	switch (sound) {
	case SOUND_PED_BULLET_HIT:
	case SOUND_PED_DEFEND: GetPhrase(sfx, ped->m_lastComment, 2615, 51); break;
	case SOUND_PED_DEATH: GetPhrase(sfx, ped->m_lastComment, 2587, 28); break;
	case SOUND_PED_BURNING: GetPhrase(sfx, ped->m_lastComment, 2666, 21); break;
	case SOUND_PED_FLEE_SPRINT: GetPhrase(sfx, ped->m_lastComment, 2687, 23); break;
	default: return NO_SAMPLE;
	}
	return sfx;
}

uint32
cAudioManager::GetGenericFemaleTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	m_bGenericSfx = 1;
	switch (sound) {
	case SOUND_PED_BULLET_HIT:
	case SOUND_PED_DEFEND: GetPhrase(sfx, ped->m_lastComment, 1480, 34); break;
	case SOUND_PED_DEATH: GetPhrase(sfx, ped->m_lastComment, 1464, 16); break;
	case SOUND_PED_BURNING: GetPhrase(sfx, ped->m_lastComment, 1514, 11); break;
	case SOUND_PED_FLEE_SPRINT: GetPhrase(sfx, ped->m_lastComment, 1525, 13); break;
	case SOUND_PED_PLAYER_BEFORESEX: GetPhrase(sfx, ped->m_lastComment, 1538, 11); break;
	default: return NO_SAMPLE;
	}
	return sfx;
}

uint32
cAudioManager::GetCopTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ARREST_COP: GetPhrase(sfx, ped->m_lastComment, 766, 2); break;
	case SOUND_PED_PED_COLLISION:
		if (FindPlayerPed()->m_Wanted.m_nWantedLevel <= 0)
			return NO_SAMPLE;
		GetPhrase(sfx, ped->m_lastComment, 768, 3);
		break;
	case SOUND_PED_COP_LITTLECOPSAROUND: {
		PedState state = FindPlayerPed()->m_nPedState;
		if (state == PED_ARRESTED || state == PED_DEAD || state == PED_DIE)
			return NO_SAMPLE;
		GetPhrase(sfx, ped->m_lastComment, 771, 6);
		break;
	}
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 777, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 779, 3); break;
	case SOUND_PED_COP_ASK_FOR_ID: {
		static uint8 cooldown = 0;
		if (cooldown == 0) {
			cooldown = 1;
			return NO_SAMPLE;
		}
		if (++cooldown == 4)
			cooldown = 0;
		return NO_SAMPLE;
	}
	case SOUND_PED_PULLOUTWEAPON:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_COP_MANYCOPSAROUND:
	case SOUND_PED_GUNAIMEDAT2:
	case SOUND_PED_COP_ALONE:
	case SOUND_PED_GUNAIMEDAT3: return NO_SAMPLE;
	case SOUND_PED_COP_TARGETING: GetPhrase(sfx, ped->m_lastComment, 782, 6); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	sfx += (m_sQueueSample.m_nEntityIndex % 6) * 22;
	return sfx;
}

uint32
cAudioManager::GetSwatTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_EVADE: return NO_SAMPLE;
	case SOUND_PED_COP_HELIPILOTPHRASE: GetPhrase(sfx, ped->m_lastComment, 4189, 2); break;
	case SOUND_PED_COP_TARGETING: GetPhrase(sfx, ped->m_lastComment, 4191, 5); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	int32 odd = m_sQueueSample.m_nEntityIndex % 2;
	sfx += odd * 7;
	return sfx;
}

uint32
cAudioManager::GetFBITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_COP_MANYCOPSAROUND:
	case SOUND_PED_GUNAIMEDAT2:
	case SOUND_PED_GUNAIMEDAT3:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CRASH_CAR: return NO_SAMPLE;
	case SOUND_PED_COP_TARGETING: GetPhrase(sfx, ped->m_lastComment, 1390, 5); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	int32 odd = m_sQueueSample.m_nEntityIndex % 2;
	sfx += odd * 5;
	return sfx;
}

uint32
cAudioManager::GetMedicTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_LEAVE_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 314, 4); break;
	case SOUND_PED_HEALING: GetPhrase(sfx, ped->m_lastComment, 318, 4); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	int32 odd = m_sQueueSample.m_nEntityIndex % 2;
	sfx += odd * 8;
	return sfx;
}

uint32
cAudioManager::GetMariaTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 2805, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2809, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2811, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2814, 2); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetDonaldLoveTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1060, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1063, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1065, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1068, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetJdOtooleTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 2278, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2281, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2284, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetleonMcaffreyTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 2290, 5); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2295, 4); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2299, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2302, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetSalvatoreTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 3749, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3753, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3756, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3758, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetToshikoTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5234, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 5238, 4); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 5242, 5); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 5247, 3); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetMickeyHamfistsTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2838, 4); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2842, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2846, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2850, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2852, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 2856, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 2858, 4); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 2844, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2848, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2854, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBiker1TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 392, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 395, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 401, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 405, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 408, 2); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 399, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 403, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 410, 3); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBiker2TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 434, 1); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 413, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 416, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 421, 3); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 426, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 429, 2); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 419, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 424, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 431, 3); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGrdAng1TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1986, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1989, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1994, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1998, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2001, 2); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1992, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1996, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2003, 3); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGrdAng2TalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2010, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2013, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2019, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2023, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2026, 2); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 2017, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2021, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2028, 3); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetDefaultTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2532, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2523, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2530, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2526, 4); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2534, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2537, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2539, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2541, 1); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_EVADE:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_FEMALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetArmyTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetFiremanTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFOSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3143, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3148, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3138, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3127, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3134, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3130, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3136, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3140, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3145, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ROBBED:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMYSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 905, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 909, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 911, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 916, 3); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 898, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 901, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 907, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 914, 2); break;
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 919, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMOSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 936, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 941, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 931, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 920, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 927, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 923, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 929, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 933, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 938, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_CHAT_SEXY_MALE: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFYRITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2555, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2545, 4); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2558, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2553, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2542, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2549, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2551, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2560, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2563, 1); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFORITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2578, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2569, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2576, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2566, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2572, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2574, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2581, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2583, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_FEMALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2586, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMYRITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1340, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1334, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1323, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1330, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1332, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1336, 4); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1342, 3); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ROBBED: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1345, 1); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMORITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1389, 1); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1381, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1379, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1368, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1375, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1371, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1377, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1384, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1386, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFYBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1415, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1417, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1420, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1404, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1411, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1407, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1413, 2); break;
	case SOUND_PED_CAR_JACKED:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1422, 1); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFOBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1436, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1434, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1426, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1431, 1); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1428, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1432, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1438, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1440, 3); break;
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1443, 1); break;
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMYBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1454, 1); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1444, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1449, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1447, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1452, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1455, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1458, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1460, 3); break;
	case SOUND_PED_INNOCENT:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1463, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFYBUTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1367, 1); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1349, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1357, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1346, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1353, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1355, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1359, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1362, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1364, 3); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFYMDTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3217, 1); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3213, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3207, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3203, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3199, 4); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3196, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3205, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3209, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3211, 2); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_SOLICIT: GetPhrase(sfx, ped->m_lastComment, 3193, 3); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFYCGTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3190, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3179, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3183, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3185, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3175, 4); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3172, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3181, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3188, 2); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_FLEE_RUN: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_SOLICIT: GetPhrase(sfx, ped->m_lastComment, 3193, 3); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFYPRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3237, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3235, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3226, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3230, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3220, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3223, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3228, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3232, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ROBBED:
	case SOUND_PED_PLAYER_BEFORESEX:
	case SOUND_PED_SOLICIT:
	case SOUND_PED_CHAT_SEXY_FEMALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHFOTRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3257, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3259, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3251, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3247, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3240, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3243, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3249, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3253, 4); break;
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3262, 1); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ROBBED:
	case SOUND_PED_TAXI_WAIT: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMOTRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3281, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3279, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3274, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3270, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3263, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3266, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3272, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3276, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3284, 1); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_SOLICIT: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMOCATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 953, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 944, 3); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 957, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 965, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 955, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 951, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 947, 4); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 960, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 962, 3); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMYCRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1012, 1); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1007, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 994, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1002, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 991, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 998, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1000, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1004, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1009, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_MUGGING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_INNOCENT:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFYSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1026, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1034, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1024, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1013, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1020, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1016, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1022, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1029, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1031, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFOSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2317, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2315, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2304, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2311, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2307, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2313, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2320, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2322, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMYSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2341, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2346, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2336, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2325, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2332, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2328, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2334, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2338, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2343, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_MUGGING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMOSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2366, 1); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2364, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2357, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2347, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2353, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2350, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2355, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2359, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2362, 2); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFYRITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2380, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2370, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2378, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2367, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2374, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2376, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2383, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2385, 3); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_FEMALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2388, 1); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFORITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1048, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1038, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1046, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1035, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1042, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1044, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1051, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1053, 3); break;
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1056, 1); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetCAMPMANTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 624, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 639, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 642, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 636, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 631, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 627, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 634, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 644, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 647, 1); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetCAMPWOMTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 648, 3); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 662, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 665, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 660, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 656, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 651, 5); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 658, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 667, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 670, 1); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFYBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3778, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3791, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3794, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3789, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3785, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3781, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3787, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3796, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3799, 1); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMYBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3823, 1); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3821, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3816, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3803, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3812, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3808, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3814, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3818, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3806, 2); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_WAIT_DOUBLEBACK: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFOBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 5478, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 5476, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 5465, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 5472, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 5468, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 5474, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 5481, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 5483, 3); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 5486, 1); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMOBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 5501, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 5490, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 5497, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 5493, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 5499, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 5503, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 5506, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 5508, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 5511, 1); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMYBUTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 444, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 451, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 441, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 447, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 449, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 453, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 456, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 458, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_INNOCENT:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 461, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFYPRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 480, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 469, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 473, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 478, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 462, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 465, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 471, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 475, 3); break;
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 483, 1); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ROBBED:
	case SOUND_PED_PLAYER_BEFORESEX:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_SOLICIT: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBFOTRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 504, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 492, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 496, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 484, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 487, 5); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 494, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 498, 4); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 502, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 507, 1); break;
	case SOUND_PED_MUGGING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_SOLICIT: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMOTRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 528, 1); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 525, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 523, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 520, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 514, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 518, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 508, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 511, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 516, 2); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_INNOCENT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_SOLICIT:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMYPITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 532, 4); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 546, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 551, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 541, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 529, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 536, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 538, 3); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 543, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 548, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMYBBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 567, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 562, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 552, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 558, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 560, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 555, 3); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 564, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 569, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 572, 1); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_MUGGING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_INNOCENT:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_JEER:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMYCRTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2914, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2907, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2899, 4); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2912, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2917, 1); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2896, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2903, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2905, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2909, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_MUGGING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFYSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2934, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2939, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2929, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2918, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2925, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2921, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2927, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2931, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2936, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_MUGGING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_WAIT_DOUBLEBACK: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFOSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 4160, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 4158, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 4148, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 4154, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 4151, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 4156, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 4162, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 4164, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMYSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 4180, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 4188, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 4178, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 4167, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 4174, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 4170, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 4176, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 4183, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 4185, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_MUGGING:
	case SOUND_PED_INNOCENT:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMOSTTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1278, 1); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1273, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1268, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1258, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1265, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1261, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1267, 1); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1270, 3); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1275, 3); break;
	case SOUND_PED_HANDS_UP:
	case SOUND_PED_ROBBED:
	case SOUND_PED_INNOCENT:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_JEER:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFYRITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1292, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1282, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1290, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1279, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1286, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1288, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1295, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1297, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_FEMALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1300, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFORITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1304, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1312, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1301, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 1308, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1310, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1314, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1317, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1319, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 1322, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMYRITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2070, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2061, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2068, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2058, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2064, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2066, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2073, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2075, 3); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_WAIT_DOUBLEBACK: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2078, 1); break;
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMORITalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 2091, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 2082, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 2089, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 2079, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 2085, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 2087, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 2094, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 2096, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 2099, 1); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFYBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 733, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 731, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 722, 2); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 727, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 724, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 729, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 736, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 738, 3); break;
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 741, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMYBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 758, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 756, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 745, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 752, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 748, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 754, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 761, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 763, 2); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_JEER:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 765, 1); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFOBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 4037, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 4035, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 4024, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 4031, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 4027, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 4033, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 4040, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 4042, 3); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 4045, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMOBETalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 4058, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 4056, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 4046, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 4052, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 4049, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 4054, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 4061, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 4063, 3); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_MUGGING:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_JEER:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 4066, 1); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMYCWTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 4087, 1); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 4077, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 4067, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 4073, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 4070, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 4075, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 4079, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 4082, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 4084, 3); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_JEER:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMYGOTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 4113, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 4115, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 4109, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 4105, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 4111, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 4118, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 4120, 3); break;
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 4123, 1); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE:
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFOGOTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 4138, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 4127, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 4134, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 4130, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 4136, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 4140, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 4142, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 4144, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1: sfx = NO_SAMPLE; break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 4147, 1); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWMOGOTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 682, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 671, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 678, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 674, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 680, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 684, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 687, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 689, 3); break;
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 692, 1); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetWFYLGTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 711, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 700, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 704, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 709, 2); break;
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 714, 1); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 693, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 696, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 702, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 706, 3); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT: sfx = NO_SAMPLE; break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetJFOTOTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	default: sfx = NO_SAMPLE; break;
	}
	return sfx;
}

uint32
cAudioManager::GetJMOTOTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	default: sfx = NO_SAMPLE; break;
	}
	return sfx;
}

uint32
cAudioManager::GetGangLeoneATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1549, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1552, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1557, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1561, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1563, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1567, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1569, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1555, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1559, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1565, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangLeoneBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1574, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1577, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1581, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1585, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1587, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1591, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1593, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1579, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1583, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1589, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangTriadATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1598, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1601, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1608, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1612, 3); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1615, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1619, 4); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1605, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1610, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1617, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangTriadBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1623, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1626, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1630, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1634, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1636, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1640, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1642, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1628, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1632, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1638, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangDiabloATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1647, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1650, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1655, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1659, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1661, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1665, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1667, 4); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1653, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1657, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1663, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangDiabloBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1671, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1674, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1679, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1683, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1685, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1689, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1691, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1677, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1681, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1687, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangYakuzaATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1696, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1699, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1703, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1707, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1709, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1713, 1); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1714, 4); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1701, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1705, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1711, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangYakuzaBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1718, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1721, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1725, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1729, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1731, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1735, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1737, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1723, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1727, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1733, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangYardieATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1742, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1745, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1750, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1754, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1756, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1760, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1762, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1748, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1752, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1758, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangYardieBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1767, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1770, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1775, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1779, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1781, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1785, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1787, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1773, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1777, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1783, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangColumbianATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1792, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1795, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1799, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1803, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1805, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1809, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1811, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1797, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1801, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1807, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangColumbianBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1816, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1819, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1824, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1828, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1830, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1834, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1836, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1822, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1826, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1832, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangHoodATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1841, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1844, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1848, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1852, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1854, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1858, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1860, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1846, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1850, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1856, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangHoodBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1865, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1868, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1873, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1877, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1879, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1883, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1885, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1871, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1875, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1881, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangForelliATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1890, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1893, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1898, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1902, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1904, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1906, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1910, 4); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1896, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1900, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1908, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangForelliBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1914, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1917, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1921, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1925, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1927, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1931, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1933, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1919, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1923, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1929, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangSindaccosATalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1938, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1941, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1945, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1949, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1951, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1955, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1957, 5); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1943, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1947, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1953, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetGangSindaccosBTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 1962, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 1965, 3); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 1970, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 1974, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 1976, 2); break;
	case SOUND_PED_CAR_JACKING: GetPhrase(sfx, ped->m_lastComment, 1980, 2); break;
	case SOUND_PED_HANDS_UP: GetPhrase(sfx, ped->m_lastComment, 1982, 4); break;
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 1968, 2); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 1972, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 1978, 2); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetViceBlackTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_MIAMIVICE_EXITING_CAR: sfx = 4020; break;
	case SOUND_PED_ARREST_COP: GetPhrase(sfx, ped->m_lastComment, 4017, 3); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetBMODKTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 990, 1); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 982, 3); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 972, 4); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 980, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 969, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 976, 2); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 978, 2); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 985, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 987, 3); break;
	case SOUND_PED_ROBBED:
	case SOUND_PED_INNOCENT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_147: sfx = NO_SAMPLE; break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetHMYAPTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_CHAT_EVENT: GetPhrase(sfx, ped->m_lastComment, 3305, 1); break;
	case SOUND_PED_HANDS_COWER: GetPhrase(sfx, ped->m_lastComment, 3301, 2); break;
	case SOUND_PED_ATTACK: GetPhrase(sfx, ped->m_lastComment, 3298, 3); break;
	case SOUND_PED_ANNOYED_DRIVER: GetPhrase(sfx, ped->m_lastComment, 3296, 2); break;
	case SOUND_PED_PED_COLLISION: GetPhrase(sfx, ped->m_lastComment, 3285, 3); break;
	case SOUND_PED_CRASH_CAR: GetPhrase(sfx, ped->m_lastComment, 3292, 2); break;
	case SOUND_PED_CHAT: GetPhrase(sfx, ped->m_lastComment, 3288, 4); break;
	case SOUND_PED_EVADE: GetPhrase(sfx, ped->m_lastComment, 3294, 2); break;
	case SOUND_PED_CAR_JACKED: GetPhrase(sfx, ped->m_lastComment, 3303, 2); break;
	case SOUND_PED_CAR_JACKING:
	case SOUND_PED_ROBBED:
	case SOUND_PED_ACCIDENTREACTION1:
	case SOUND_PED_TAXI_WAIT:
	case SOUND_PED_FLEE_RUN:
	case SOUND_PED_CRASH_VEHICLE:
	case SOUND_PED_WAIT_DOUBLEBACK:
	case SOUND_PED_CHAT_SEXY_MALE: GetPhrase(sfx, ped->m_lastComment, 5662, 0); break;
	default: return GetGenericFemaleTalkSfx(ped, sound);
	}
	return sfx;
}

uint32
cAudioManager::GetViceWhiteTalkSfx(CPed *ped, uint16 sound)
{
	uint32 sfx;
	switch (sound) {
	case SOUND_PED_MIAMIVICE_EXITING_CAR: sfx = 4000; break;
	case SOUND_PED_ARREST_COP: GetPhrase(sfx, ped->m_lastComment, 3997, 3); break;
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
	sfx += (m_sQueueSample.m_nEntityIndex % 5) * 4;
	return sfx;
}

uint32
cAudioManager::GetSpecialCharacterTalkSfx(CPed *ped, int32 model, uint16 sound)
{
	uint32 key = CModelInfo::GetModelInfo(model)->m_nameKey;
	if (CKeyGen::GetUppercaseKey("mar_01") == key)
		return GetMariaTalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("HOBO_01") == key || CKeyGen::GetUppercaseKey("LOVE_01") == key)
		return GetDonaldLoveTalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("JDMADE") == key || CKeyGen::GetUppercaseKey("TOOL_01") == key)
		return GetJdOtooleTalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("MCAFFRY") == key)
		return GetleonMcaffreyTalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("SAL_CON") == key || CKeyGen::GetUppercaseKey("SAL_01") == key)
		return GetSalvatoreTalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("WKAS_01") == key || CKeyGen::GetUppercaseKey("KAS_01") == key)
		return GetToshikoTalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("MICKEYH") == key)
		return GetMickeyHamfistsTalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("BIKER1") == key)
		return GetBiker1TalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("BIKER2") == key)
		return GetBiker2TalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("GRDANG1") == key)
		return GetGrdAng1TalkSfx(ped, sound);
	if (CKeyGen::GetUppercaseKey("GRDANG2") == key)
		return GetGrdAng2TalkSfx(ped, sound);
	return NO_SAMPLE;
}

uint32
cAudioManager::GetPedCommentSfx(CPed *ped, uint16 sound)
{
	if (ped->m_nPedState == PED_FALL) {
		switch (sound) {
		case SOUND_PED_DAMAGE:
		case SOUND_PED_HIT:
		case SOUND_PED_LAND: break;
		default: return NO_SAMPLE;
		}
	}
	if (ped->m_getUpTimer == 0xFFFFFFFF || CTimer::m_snTimeInMilliseconds < ped->m_getUpTimer) {
		switch (sound) {
		case SOUND_PED_DAMAGE:
		case SOUND_PED_HIT:
		case SOUND_PED_LAND: break;
		default: return NO_SAMPLE;
		}
	}
	if (ped->IsPlayer())
		return GetPlayerTalkSfx(ped, sound);
	int32 model = ped->m_modelIndex;
	switch ((uint32)model) {
	case 0: return GetPlayerTalkSfx(ped, sound);
	case MI_COP: return GetCopTalkSfx(ped, sound);
	case MI_SWAT: return GetSwatTalkSfx(ped, sound);
	case MI_FBI: return GetFBITalkSfx(ped, sound);
	case MI_ARMY: return GetArmyTalkSfx(ped, sound);
	case MI_MEDIC: return GetMedicTalkSfx(ped, sound);
	case MI_FIREMAN: return GetFiremanTalkSfx(ped, sound);
	case MI_MALE01: return GetDefaultTalkSfx(ped, sound);
	case MI_TAXI_D: return GetHFORITalkSfx(ped, sound);
	case MI_PIMP: return GetHFOSTTalkSfx(ped, sound);
	case MI_CRIMINAL01: return GetHMYSTTalkSfx(ped, sound);
	case MI_CRIMINAL02: return GetHMOSTTalkSfx(ped, sound);
	case MI_MALE02: return GetHFYRITalkSfx(ped, sound);
	case MI_MALE03: return GetHFORITalkSfx(ped, sound);
	case MI_FATMALE01: return GetHMORITalkSfx(ped, sound);
	case MI_FATMALE02: return GetHMORITalkSfx(ped, sound);
	case MI_FEMALE01: return GetHFYBETalkSfx(ped, sound);
	case MI_FEMALE02: return GetHFOBETalkSfx(ped, sound);
	case MI_FEMALE03: return GetHMYBETalkSfx(ped, sound);
	case MI_FATFEMALE01: return GetHMYRITalkSfx(ped, sound);
	case MI_FATFEMALE02: return GetHFYBUTalkSfx(ped, sound);
	case MI_PROSTITUTE: return GetHFYMDTalkSfx(ped, sound);
	case MI_PROSTITUTE2: return GetHFYCGTalkSfx(ped, sound);
	case MI_P_MAN1: return GetHFYPRTalkSfx(ped, sound);
	case MI_P_MAN2: return GetHFOTRTalkSfx(ped, sound);
	case MI_P_WOM1: return GetHMOTRTalkSfx(ped, sound);
	case MI_P_WOM2: return GetHMYAPTalkSfx(ped, sound);
	case MI_CT_MAN1: return GetHMOCATalkSfx(ped, sound);
	case MI_CT_MAN2: return GetBMODKTalkSfx(ped, sound);
	case MI_CT_WOM1: return GetBMYCRTalkSfx(ped, sound);
	case MI_CT_WOM2: return GetBFYSTTalkSfx(ped, sound);
	case MI_LI_MAN1: return GetBFOSTTalkSfx(ped, sound);
	case MI_LI_MAN2: return GetBMYSTTalkSfx(ped, sound);
	case MI_LI_WOM1: return GetBMOSTTalkSfx(ped, sound);
	case MI_LI_WOM2: return GetBFYRITalkSfx(ped, sound);
	case MI_DOCKER1: return GetBFORITalkSfx(ped, sound);
	case MI_DOCKER2: return GetBFORITalkSfx(ped, sound);
	case MI_SCUM_MAN: return GetBFYBETalkSfx(ped, sound);
	case MI_SCUM_WOM: return GetBMYBETalkSfx(ped, sound);
	case MI_WORKER1: return GetBFOBETalkSfx(ped, sound);
	case MI_WORKER2: return GetBMOBETalkSfx(ped, sound);
	case MI_B_MAN1: return GetBMYBUTalkSfx(ped, sound);
	case MI_B_MAN2: return GetBFYPRTalkSfx(ped, sound);
	case MI_B_MAN3: return GetBFOTRTalkSfx(ped, sound);
	case MI_B_WOM1: return GetBMOTRTalkSfx(ped, sound);
	case MI_B_WOM2: return GetBMYPITalkSfx(ped, sound);
	case MI_B_WOM3: return GetBMYBBTalkSfx(ped, sound);
	case MI_MOD_MAN: return GetWMYCRTalkSfx(ped, sound);
	case MI_MOD_WOM: return GetWFYSTTalkSfx(ped, sound);
	case MI_ST_MAN: return GetWFOSTTalkSfx(ped, sound);
	case MI_ST_WOM: return GetWMYSTTalkSfx(ped, sound);
	case MI_FAN_MAN1: return GetWMOSTTalkSfx(ped, sound);
	case MI_FAN_MAN2: return GetWFYRITalkSfx(ped, sound);
	case MI_FAN_WOM: return GetWFORITalkSfx(ped, sound);
	case MI_HOS_MAN: return GetWMYRITalkSfx(ped, sound);
	case MI_HOS_WOM: return GetWMORITalkSfx(ped, sound);
	case MI_CONST1: return GetWFYBETalkSfx(ped, sound);
	case MI_CONST2: return GetWMYBETalkSfx(ped, sound);
	case MI_SHOPPER1: return GetWFOBETalkSfx(ped, sound);
	case MI_SHOPPER2: return GetWMOBETalkSfx(ped, sound);
	case MI_SHOPPER3: return GetWMYCWTalkSfx(ped, sound);
	case MI_STUD_MAN: return GetWMYGOTalkSfx(ped, sound);
	case MI_STUD_WOM: return GetWFOGOTalkSfx(ped, sound);
	case MI_CAS_MAN: return GetWMOGOTalkSfx(ped, sound);
	case MI_CAS_WOM: return GetWFYLGTalkSfx(ped, sound);
	case MI_CAMP_MAN: return GetCAMPMANTalkSfx(ped, sound);
	case MI_CAMP_WOM: return GetCAMPWOMTalkSfx(ped, sound);
	case 77: return GetJFOTOTalkSfx(ped, sound);
	case 78: return GetJMOTOTalkSfx(ped, sound);
	case MI_GANG01: return GetGangLeoneATalkSfx(ped, sound);
	case MI_GANG02: return GetGangLeoneBTalkSfx(ped, sound);
	case MI_GANG03: return GetGangTriadATalkSfx(ped, sound);
	case MI_GANG04: return GetGangTriadBTalkSfx(ped, sound);
	case MI_GANG05: return GetGangDiabloATalkSfx(ped, sound);
	case MI_GANG06: return GetGangDiabloBTalkSfx(ped, sound);
	case MI_GANG07: return GetGangYakuzaATalkSfx(ped, sound);
	case MI_GANG08: return GetGangYakuzaBTalkSfx(ped, sound);
	case MI_GANG09: return GetGangYardieATalkSfx(ped, sound);
	case MI_GANG10: return GetGangYardieBTalkSfx(ped, sound);
	case MI_GANG11: return GetGangColumbianATalkSfx(ped, sound);
	case MI_GANG12: return GetGangColumbianBTalkSfx(ped, sound);
	case MI_PGA: return GetGangHoodATalkSfx(ped, sound);
	case MI_PGB: return GetGangHoodBTalkSfx(ped, sound);
	case MI_GANG15: return GetGangForelliATalkSfx(ped, sound);
	case MI_GANG16: return GetGangForelliBTalkSfx(ped, sound);
	case MI_GANG17: return GetGangSindaccosATalkSfx(ped, sound);
	case MI_GANG18: return GetGangSindaccosBTalkSfx(ped, sound);
	case MI_VICE1:
	case MI_VICE2:
	case MI_VICE3:
	case MI_VICE4:
	case MI_VICE5:
	case MI_VICE7:
	case MI_VICE8: return GetViceWhiteTalkSfx(ped, sound);
	case MI_VICE6: return GetViceBlackTalkSfx(ped, sound);
	case MI_SPECIAL01:
	case MI_SPECIAL02:
	case MI_SPECIAL03:
	case MI_SPECIAL04:
	case MI_SPECIAL05:
	case MI_SPECIAL06:
	case MI_SPECIAL07:
	case MI_SPECIAL08:
	case MI_SPECIAL09:
	case MI_SPECIAL10:
	case MI_SPECIAL11:
	case MI_CUTOBJ01:
	case MI_CUTOBJ02:
	case MI_CUTOBJ03:
	case MI_CUTOBJ04:
	case MI_CUTOBJ05:
	case MI_CUTOBJ06:
	case MI_CUTOBJ07:
	case MI_CUTOBJ08:
	case MI_CUTOBJ09:
	case MI_CUTOBJ10: return GetSpecialCharacterTalkSfx(ped, model, sound);
	default: return GetGenericMaleTalkSfx(ped, sound);
	}
}

void
cAudioManager::GetPhrase(uint32 &phrase, uint32 &prevPhrase, uint32 sample, uint32 maxOffset)
{
	if (maxOffset == 0)
		phrase = NO_SAMPLE;
	else {
		phrase = sample + m_anRandomTable[m_sQueueSample.m_nEntityIndex & 3] % maxOffset;
		if (phrase == prevPhrase && ++phrase >= sample + maxOffset)
			phrase = sample;
	}
	prevPhrase = phrase;
}

//! MAYBE: name ours, nothing reads them
CVector gUnk40D500[2] = { CVector(-1042.546f, 88.794f, 11.324f), CVector(-1004.476f, 181.697f, 11.324f) };
