// Police radio: queue of samples and reported crimes, both parts of cAudioManager
#pragma once
#include "vector.h"
#include "audio_enums.h"
#include "crime.h"
struct cAMCrime { // size 0x30
	int32 type;  // 0x00
	CVector position; // 0x10
	uint16 timer;  // 0x20
	cAMCrime()
	{
		type = CRIME_NONE;
		position.x = 0.0f;
		position.y = 0.0f;
		position.z = 0.0f;
		timer = 0;
	}
};
enum { POLICE_RADIO_QUEUE_MAX_SAMPLES = 60 };
class cPoliceRadioQueue {
public: // size 0xF4
	uint32 m_aSamples[POLICE_RADIO_QUEUE_MAX_SAMPLES]; // 0x00
	uint8 m_nSamplesInQueue; // 0xF0
	uint8 m_nAddOffset; // 0xF1
	uint8 m_nRemoveOffset; // 0xF2
	cPoliceRadioQueue()
	{
		m_nAddOffset = 0;
		m_nRemoveOffset = 0;
		m_nSamplesInQueue = 0;
	}
	void Reset()
	{
		m_nSamplesInQueue = 0;
		m_nAddOffset = 0;
		m_nRemoveOffset = 0;
	}
	bool IsFull() { return m_nSamplesInQueue == POLICE_RADIO_QUEUE_MAX_SAMPLES; } // name ours
	uint8 GetFreeSpace() { return POLICE_RADIO_QUEUE_MAX_SAMPLES - m_nSamplesInQueue; } // name ours
	bool Add(uint32 sample)
	{
		if (!IsFull()) {
			m_aSamples[m_nAddOffset] = sample;
			m_nSamplesInQueue++;
			m_nAddOffset = (m_nAddOffset + 1) % POLICE_RADIO_QUEUE_MAX_SAMPLES;
			return true;
		}
		return false;
	}
	uint32 Remove()
	{
		if (m_nSamplesInQueue != 0) {
			uint32 sample = m_aSamples[m_nRemoveOffset];
			m_nSamplesInQueue--;
			m_nRemoveOffset = (m_nRemoveOffset + 1) % POLICE_RADIO_QUEUE_MAX_SAMPLES;
			return sample;
		}
		return NO_SAMPLE;
	}
};
