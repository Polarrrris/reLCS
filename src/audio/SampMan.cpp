// cSampleManager: the PS2 side of the sound driver. Samples are played by the IOP: calls go through an RPC client, the
// state of all channels is sent once a frame
#include "tostring.h"
#include "sampman.h"
#include "camera.h"
#include "musicmanager.h"
#include "timer.h"

extern "C" { // Sony's SIF RPC library
void sceSifInitRpc(uint32 mode);
int32 sceSifBindRpc(void *client, uint32 number, uint32 mode);
int32 sceSifCallRpc(void *client, uint32 command, uint32 mode, void *send, int32 sendSize, void *receive,
	int32 receiveSize, void *endFunc, void *endParam);
}
struct sceSifClientData {
	uint8 unk_0[0x24];
	void *serve;
	uint8 unk_28[8];
}; // Sony's structure, only `serve` is used here
struct tRpcBuffer {
	int32 data[16];
} __attribute__((aligned(64)));

// Names of all globals of this file are ours, except gbNoPspAudio and g_ALChannels
// only the constructor is left, it does nothing
class cWaveLog {
public:
	cWaveLog(int32 size, int32 unk);
	uint32 unk_0;
};
cSampleManager SampleManager; // 0x3DF580
cWaveLog gWaveLog(16384, 32); // 0x3D9450
uint32 aLoopedSamples[67]; // 0x3EFEE8, only written
tChannelTable gChannels; // 0x3F0000
tRpcBuffer gStreamBuffer; // 0x3F0600
sceSifClientData gStreamClient; // 0x3F0640
struct {
	int32 data[4 * sizeof(tChannelTable)];
} gSampleBuffer __attribute__((aligned(64))); // 0x3F0680, 0x5A40 bytes: Service receives as much as it sends
sceSifClientData gSampleClient; // 0x3F60C0
int32 gbNoPspAudio = 0; // 0x3CF2B4
int32 gSampManCounter = 0; // 0x3CF2B8
int32 gMissionAudioDelay = 0; // 0x3CF2BC
float gSfxDuckedVolume = 0.2f; // 0x3CF2D4
float gSfxVolumeScale = 1.0f; // 0x3CF2D8
float gSfxDuckStep = (1.0f - gSfxDuckedVolume) / 3.0f; // 0x3D9454
float gSfxUnduckStep = (1.0f - gSfxDuckedVolume) / 12.0f; // 0x3D9458

int32 SampManRpcInit();
int32 StreamRpcInit();
int32 SampManCommand(uint32 command, int32 arg);
int32 StreamCommand(uint32 command, int32 arg);
cWaveLog::cWaveLog(int32 size, int32 unk) {}
void
LogPrintf(void *log, const char *format, ...)
{
}
int32
LoadComment(uint32 sample, uint32 slot)
{
	return SampManCommand(0xB0300, sample << 8 | slot);
}
int32 IsCommentLoaded(uint32 sample, uint32 slot);

int32
GetChannelBit(int32 channel, int32 *bit, int32 *word)
{
	if (channel < NUM_CHANNELS) {
		if (channel >= 24) {
			*bit = channel - 24;
			*word = 1;
		} else {
			*bit = channel;
			*word = 0;
		}
		return 1;
	}
	return 0;
}

cSampleManager::cSampleManager() : unk_0(0)
{
	for (uint32 i = 0; i < TOTAL_AUDIO_SAMPLES; i++) {
		m_aSamples[i].unk_0 = 0;
		m_aSamples[i].nLength = 0;
		m_aSamples[i].nFrequency = 22050;
	}
	m_nEffectsVolume = 100;
	m_nEffectsFadeVolume = 127;
	m_nMusicVolume = 100;
	m_nMusicFadeVolume = 127;
	unk_8 = 0;
}

int32
cSampleManager::UsesMusicVolume(uint32 nSfx)
{
	return nSfx >= 254 && nSfx <= 257;
}

uint8
cSampleManager::Initialise()
{
	if (gbNoPspAudio)
		return TRUE;
	LogPrintf(&gWaveLog, "Initialising libwave... ");
	LogPrintf(&gWaveLog, "Initialising SAS... ");
	m_nEffectsFadeVolume = 127;
	m_nMusicFadeVolume = 127;
	aLoopedSamples[0] = 0;
	aLoopedSamples[1] = 313;
	aLoopedSamples[2] = 314;
	aLoopedSamples[3] = 5515;
	aLoopedSamples[4] = 5523;
	aLoopedSamples[5] = 5526;
	aLoopedSamples[6] = 5529;
	aLoopedSamples[7] = 5532;
	aLoopedSamples[8] = 5535;
	aLoopedSamples[9] = 5538;
	aLoopedSamples[10] = 5541;
	aLoopedSamples[11] = 5544;
	aLoopedSamples[12] = 5547;
	aLoopedSamples[13] = 5550;
	aLoopedSamples[14] = 5553;
	aLoopedSamples[15] = 5556;
	aLoopedSamples[16] = 5559;
	aLoopedSamples[17] = 5562;
	aLoopedSamples[18] = 5565;
	aLoopedSamples[19] = 5567;
	aLoopedSamples[20] = 5568;
	aLoopedSamples[21] = 5572;
	aLoopedSamples[22] = 5576;
	aLoopedSamples[23] = 5580;
	aLoopedSamples[24] = 5584;
	aLoopedSamples[25] = 5585;
	aLoopedSamples[26] = 5586;
	aLoopedSamples[27] = 5587;
	aLoopedSamples[28] = 5588;
	aLoopedSamples[29] = 5589;
	aLoopedSamples[30] = 5590;
	aLoopedSamples[31] = 5594;
	aLoopedSamples[32] = 5595;
	aLoopedSamples[33] = 5596;
	aLoopedSamples[34] = 5597;
	aLoopedSamples[35] = 5598;
	aLoopedSamples[36] = 5603;
	aLoopedSamples[37] = 5604;
	aLoopedSamples[38] = 5605;
	aLoopedSamples[39] = 5606;
	aLoopedSamples[40] = 5607;
	aLoopedSamples[41] = 5608;
	aLoopedSamples[42] = 5609;
	aLoopedSamples[43] = 5610;
	aLoopedSamples[44] = 5611;
	aLoopedSamples[45] = 5612;
	aLoopedSamples[46] = 5613;
	aLoopedSamples[47] = 5614;
	aLoopedSamples[48] = 5615;
	aLoopedSamples[49] = 5616;
	aLoopedSamples[50] = 5617;
	aLoopedSamples[51] = 5618;
	aLoopedSamples[52] = 5619;
	aLoopedSamples[53] = 5620;
	aLoopedSamples[54] = 5621;
	aLoopedSamples[55] = 5624;
	aLoopedSamples[56] = 5625;
	aLoopedSamples[57] = 5629;
	aLoopedSamples[58] = 5630;
	aLoopedSamples[59] = 5631;
	aLoopedSamples[60] = 5632;
	aLoopedSamples[61] = 5633;
	aLoopedSamples[62] = 5638;
	aLoopedSamples[63] = 5643;
	aLoopedSamples[64] = 5648;
	aLoopedSamples[65] = 5653;
	aLoopedSamples[66] = 5657;
	for (int32 i = 0; i < 2; i++) {
		gChannels.m_anStart[i] = 0;
		gChannels.m_anStop[i] = 0;
	}
	for (int32 i = 0; i < NUM_CHANNELS; i++) {
		gChannels.m_anSample[i] = -1;
		gChannels.m_anLoop[i] = 0;
		gChannels.m_anBank[i] = -1;
		gChannels.m_anFrequency[i] = -1;
		gChannels.m_anPan[i] = -1;
		gChannels.m_anVolume[i] = -1;
	}
	gSampManCounter = 0;
	if (SampManRpcInit() < 0) {
		DebugPrintf("sampman_RPCinit failed\n");
		return FALSE;
	}
	if (SampManCommand(0xA0000, 0) <= 0) {
		DebugPrintf("SAMPMAN INIT failed (rpc)\n");
		return FALSE;
	}
	int32 i;
	gChannels.unk_8 = 0;
	for (i = 0; i < 2; i++) {
		gChannels.unk_0[i] = 0;
		gChannels.m_anStart[i] = 0;
		gChannels.m_anStop[i] = 0;
		gChannels.unk_1C[i] = 0;
	}
	for (i = 0; i < NUM_CHANNELS; i++) {
		gChannels.m_anSample[i] = -1;
		gChannels.m_anBank[i] = -1;
		gChannels.m_anFrequency[i] = -1;
		gChannels.m_anPan[i] = -1;
		gChannels.m_anVolume[i] = -1;
	}
	for (int32 i = 0; i < TOTAL_AUDIO_SAMPLES; i++) {
		m_aSamples[i].nLength = SampManCommand(0xA0B00, i);
		m_aSamples[i].nFrequency = SampManCommand(0xA0C00, i);
	}
	if (StreamRpcInit() < 0) {
		debug("music_RPCinit failed\n");
		return FALSE;
	}
	if (StreamCommand(0x80000, 0) <= 0) {
		debug("MUSIC INIT failed (rpc)\n");
		return FALSE;
	}
	return TRUE;
}

int32
StreamRpcInit()
{
	sceSifInitRpc(0);
	do {
		if (sceSifBindRpc(&gStreamClient, 0x65686578, 0) < 0) {
			debug("error: sceSifBindRpc \n");
			return -1;
		}
	} while (gStreamClient.serve == nil);
	return 0;
}

int32
StreamCommand(uint32 command, int32 arg)
{
	if ((command & 0xFFF00) == 0x80200) { //! FAKE: both branches are the same
		gStreamBuffer.data[0] = arg;
		sceSifCallRpc(&gStreamClient, command, 0, &gStreamBuffer, 16, &gStreamBuffer, 64, nil, nil);
	} else {
		gStreamBuffer.data[0] = arg;
		sceSifCallRpc(&gStreamClient, command, 0, &gStreamBuffer, 16, &gStreamBuffer, 64, nil, nil);
	}
	return gStreamBuffer.data[0];
}

int32
cSampleManager::LoadSampleBank(uint8 nBank)
{
	if (CTimer::m_CodePause)
		return FALSE;
	if (MusicManager.m_bIsInitialised && MusicManager.m_nMusicMode == MUSICMODE_CUTSCENE && nBank >= 2)
		return FALSE;
	return (int8)SampManCommand(0xA0D00, nBank << 8 | 0xFF);
}
int32
cSampleManager::IsSampleBankLoaded(uint8 nBank)
{
	return (int8)SampManCommand(0xB0100, nBank << 8 | 0xFF);
}

int32
cSampleManager::LoadPedComment(uint32 nComment)
{
	if (CTimer::m_CodePause)
		return FALSE;
	if (MusicManager.m_bIsInitialised) {
		switch (MusicManager.m_nMusicMode) {
		case MUSICMODE_CUTSCENE: return FALSE;
		case MUSICMODE_FRONTEND:
			if (MusicManager.m_nPlayingTrack == STREAMED_SOUND_MISSION_COMPLETED)
				return FALSE;
			break;
		}
	}
	return (int8)SampManCommand(0xB0300, nComment << 8 | 0xFF);
}
int32
cSampleManager::IsPedCommentLoaded(uint32 nComment)
{
	return (int8)SampManCommand(0xB0200, nComment << 8 | 0xFF);
}
uint32
cSampleManager::GetSampleBaseFrequency(uint32 nSample)
{
	if (m_aSamples == nil)
		return 0;
	else
		return m_aSamples[nSample].nFrequency;
}
uint32
cSampleManager::GetSampleLength(uint32 nSample)
{
	if (m_aSamples == nil)
		return 0;
	else
		return m_aSamples[nSample].nLength;
}

void
cSampleManager::SetChannelVolume(uint32 nChannel, uint32 nVolume, bool bMusic)
{
	uint32 masterVolume = m_nEffectsVolume;
	if (bMusic)
		masterVolume = m_nMusicVolume;
	if (nVolume > 127)
		nVolume = 127;
	if (nChannel == 41 || nChannel == 42) {
		if (TheCamera.m_bMusicFading) {
			gChannels.m_anVolume[nChannel] = nVolume * masterVolume * m_nEffectsFadeVolume / (127 * 168);
			gChannels.m_anPan[nChannel] = 64;
		} else
			gChannels.m_anVolume[nChannel] = nVolume * masterVolume / 127;
	} else if (gChannels.m_anBank[nChannel] == 3)
		gChannels.m_anVolume[nChannel] = nVolume * masterVolume / 168;
	else if (gChannels.m_anType[nChannel] == 0)
		gChannels.m_anVolume[nChannel] = nVolume * masterVolume * m_nEffectsFadeVolume * gSfxVolumeScale / (127 * 168);
	else
		gChannels.m_anVolume[nChannel] = nVolume * masterVolume * m_nEffectsFadeVolume / (127 * 168);
}
void
cSampleManager::SetChannelPan(uint32 nChannel, uint32 nPan)
{
	gChannels.m_anPan[nChannel] = Min<uint32>(nPan, 127);
}
void
cSampleManager::SetChannelFrequency(uint32 nChannel, uint32 nFreq)
{
	if (nFreq > 44000)
		nFreq = 44000;
	gChannels.m_anFrequency[nChannel] = nFreq;
}
uint8
cSampleManager::GetChannelUsedFlag(uint32 nChannel)
{
	return SampManCommand(nChannel | 0xA0A00, 0);
}

void
cSampleManager::StartChannel(uint32 nChannel)
{
	int32 bit, word = 0;
	if (GetChannelBit(nChannel, &bit, &word))
		gChannels.m_anStart[word] |= 1 << bit;
}
void
cSampleManager::StopChannel(uint32 nChannel)
{
	int32 bit, word = 0;
	if (GetChannelBit(nChannel, &bit, &word))
		gChannels.m_anStop[word] |= 1 << bit;
}

void
cSampleManager::SetEffectsMasterVolume(uint8 nVolume)
{
	m_nEffectsVolume = nVolume;
}
void
cSampleManager::SetMusicMasterVolume(uint8 nVolume)
{
	m_nMusicVolume = nVolume;
}
void
cSampleManager::SetEffectsFadeVolume(uint8 nVolume)
{
	m_nEffectsFadeVolume = nVolume;
}
void
cSampleManager::SetMusicFadeVolume(uint8 nVolume)
{
	m_nMusicFadeVolume = nVolume;
}
void
cSampleManager::InitialiseChannel(uint32 nChannel, uint32 nSfx, uint8 nBank, int32 nLoop, int32 nType)
{
	gChannels.m_anSample[nChannel] = nSfx;
	gChannels.m_anBank[nChannel] = nBank;
	gChannels.m_anType[nChannel] = nType;
	gChannels.m_anLoop[nChannel] = nLoop;
}

int32
cSampleManager::LoadMissionAudio(uint8 nSlot, uint32 nSample)
{
	if (nSlot < 5) {
		gMissionAudioDelay = 300;
		return (int8)LoadComment(nSample, nSlot);
	}
	return FALSE;
}
int32
cSampleManager::IsMissionAudioLoaded(uint8 nSlot, uint32 nSample)
{
	return nSlot < 5 ? IsCommentLoaded(nSample, nSlot) : FALSE;
}
void
cSampleManager::SetChannelFRMix(uint32 nChannel, uint32 nPan)
{
}
void
cSampleManager::Terminate()
{
	SampManCommand(0xA0200, 0);
}
void
cSampleManager::UnloadSampleBank(uint8 nBank)
{
}
int32
IsCommentLoaded(uint32 sample, uint32 slot)
{
	return (int8)SampManCommand(0xB0200, sample << 8 | slot);
}

void
cSampleManager::Service()
{
	int32 i;
	if (gbNoPspAudio)
		return;
	sceSifCallRpc(
		&gSampleClient, 0xB0000, 0, &gChannels, sizeof(tChannelTable), &gSampleBuffer, sizeof(tChannelTable), nil, nil);
	gChannels.unk_8 = 0;
	for (i = 0; i < 2; i++) {
		gChannels.m_anStart[i] = 0;
		gChannels.m_anStop[i] = 0;
	}
	for (i = 0; i < NUM_CHANNELS; i++) {
		gChannels.m_anSample[i] = -1;
		gChannels.m_anBank[i] = -1;
		gChannels.m_anFrequency[i] = -1;
		gChannels.m_anPan[i] = -1;
		gChannels.m_anVolume[i] = -1;
	}
}

void
cSampleManager::PreloadStreamedFile(uint8 nFile)
{
	StreamCommand(nFile | 0x90200, 0);
}
void
cSampleManager::StartPreloadedStreamedFile()
{
	StreamCommand(0x90300, 0);
}
void
cSampleManager::SetStreamedFileLoopFlag(uint8 bLoop)
{
	if (bLoop)
		StreamCommand(0x90500, 1);
	else
		StreamCommand(0x90500, 0);
}
int32
cSampleManager::StartStreamedFile(uint8 nFile, uint32 nPos)
{
	return StreamCommand(nFile | 0x80200, nPos) == 1;
}
void
cSampleManager::StopStreamedFile()
{
	if (StreamCommand(0x80E00, 0))
		StreamCommand(0x80700, 0);
}
uint32
cSampleManager::GetStreamedFilePosition()
{
	return StreamCommand(0x90100, 0);
}

void
cSampleManager::SetStreamedVolumeAndPan(uint8 nVolume, uint8 nPan, uint8 unk, uint8 bEffect)
{
	uint32 right, left; // left: upper half, voice 46 of the sound chip; pan 0 is left
	if (nPan < 64) {
		left = nVolume;
		right = (int32)((nPan << 1) * left) / 127;
	} else {
		left = ((127 - nPan) * nVolume) >> 6;
		right = nVolume;
	}
	if (bEffect) {
		left = left * m_nEffectsVolume * m_nEffectsFadeVolume / (127 * 127);
		right = right * m_nEffectsVolume * m_nEffectsFadeVolume / (127 * 127);
	} else {
		left = left * m_nMusicVolume * m_nMusicFadeVolume / (127 * 127);
		right = right * m_nMusicVolume * m_nMusicFadeVolume / (127 * 127);
	}
	right <<= 8;
	left <<= 8;
	if (right > 0x3FFF)
		right = 0x3FFF;
	if (left > 0x3FFF)
		left = 0x3FFF;
	StreamCommand(0xB00, left << 16 | right);
}

uint32
cSampleManager::GetStreamedFileLength(uint32 nFile)
{
	int32 length = StreamCommand(0x90000, (uint8)nFile);
	return length == -1 ? 0 : length;
}
uint8
cSampleManager::IsStreamPlaying()
{
	return StreamCommand(0x80E00, 0) != 0;
}

int32
SampManRpcInit()
{
	sceSifInitRpc(0);
	do {
		if (sceSifBindRpc(&gSampleClient, 0x65686579, 0) < 0) {
			DebugPrintf("error: sceSifBindRpc Sampman\n");
			return -1;
		}
	} while (gSampleClient.serve == nil);
	return 0;
}

int32
SampManCommand(uint32 command, int32 arg)
{
	gSampleBuffer.data[0] = arg;
	sceSifCallRpc(&gSampleClient, command, 0, &gSampleBuffer, 16, &gSampleBuffer, 64, nil, nil);
	return gSampleBuffer.data[0];
}
