// cAudioManager and the classes it is made of. Offsets in comments; proven by the constructor (0x237C28) and matching
// code
#pragma once
#include "audio_enums.h"
#include "audiosamples.h"
#include "audiocollision.h"
#include "polradio.h"
#include "vehicle.h"
class CPlane;
class CPed;
class cTransmission;

class tSound {
public: // size 0x60
	int32 m_nEntityIndex; // 0x00
	uint32 m_nCounter; // 0x04, above 255: reflection
	uint32 m_nSampleIndex; // 0x08
	uint8 m_nBankIndex; // 0x0C
	bool8 m_bIs2D;  // 0x0D
	uint32 m_nPriority; // 0x10
	uint32 m_nFrequency; // 0x14
	uint8 m_nVolume; // 0x18
	float m_fDistance; // 0x1C
	uint32 m_nLoopCount; // 0x20, 0 = loop
	float m_fSpeedMultiplier; // 0x24
	float m_MaxDistance; // 0x28
	bool8 m_bStatic; // 0x2C
	CVector m_vecPos; // 0x30
	uint8 m_nReflectionDelay; // 0x40
	bool8 m_bReflections; // 0x41
	uint8 m_nPan;  // 0x42
	uint8 m_nFrontRearPan; // 0x43
	uint32 m_nFramesToPlay; // 0x44
	bool8 m_bIsBeingPlayed; // 0x48
	bool8 m_bIsPlayingFinished; // 0x49
	uint32 m_nFinalPriority; // 0x4C
	int8 m_nVolumeChange; // 0x50
	uint8 unk_51;  // 0x51, the parameter of AddSampleToRequestedQueue, goes to cSampleManager::InitialiseChannel
};
class tAudioEntity {
public: // size 0x28
	eAudioType m_nType; // 0x00
	void *m_pEntity; // 0x04
	bool8 m_bIsUsed; // 0x08
	bool8 m_bStatus; // 0x09
	uint16 m_awAudioEvent[NUM_AUDIOENTITY_EVENTS]; // 0x0A
	float m_afVolume[NUM_AUDIOENTITY_EVENTS]; // 0x14
	uint8 m_AudioEvents; // 0x24
};
class tPedComment {
public: // size 0x30
	uint32 m_nSampleIndex; // 0x00
	int32 m_nEntityIndex; // 0x04
	CVector m_vecPos; // 0x10
	float m_fDistance; // 0x20
	uint8 m_nVolume; // 0x24
	int8 m_nLoadingTimeout; // 0x25
	uint8 unk_26;  // 0x26
};
class cPedComments {
public: // size 0x7B0
	tPedComment m_aPedCommentQueue[NUM_SOUND_QUEUES][NUM_PED_COMMENTS_SLOTS]; // 0x000
	uint8 m_aPedCommentOrderList[NUM_SOUND_QUEUES][NUM_PED_COMMENTS_SLOTS]; // 0x780
	uint8 m_nPedCommentCount[NUM_SOUND_QUEUES]; // 0x7A8
	uint8 m_nActiveQueue; // 0x7AA
	cPedComments()
	{
		for (int i = 0; i < NUM_PED_COMMENTS_SLOTS; i++) {
			m_aPedCommentQueue[0][i].m_nLoadingTimeout = -1;
			m_aPedCommentQueue[0][i].unk_26 = 0;
			m_aPedCommentQueue[1][i].m_nLoadingTimeout = -1;
			m_aPedCommentQueue[1][i].unk_26 = 0;
			m_aPedCommentOrderList[0][i] = NUM_PED_COMMENTS_SLOTS;
			m_aPedCommentOrderList[1][i] = NUM_PED_COMMENTS_SLOTS;
		}
		m_nPedCommentCount[0] = 0;
		m_nPedCommentCount[1] = 0;
		m_nActiveQueue = 0;
	}
	void Add(tPedComment *com);
	void Process();
};
class cAudioScriptObjectManager {
public: // size 0xA4, name made up
	int32 m_anScriptObjectEntityIndices[NUM_SCRIPT_MAX_ENTITIES]; // 0x00
	int32 m_nScriptObjectEntityTotal; // 0xA0
	cAudioScriptObjectManager() { m_nScriptObjectEntityTotal = 0; }
	~cAudioScriptObjectManager() { m_nScriptObjectEntityTotal = 0; }
};
class cPedParams {
public: // size 0xC
	bool8 m_bDistanceCalculated; // 0x0
	float m_fDistance; // 0x4
	CPed *m_pPed;  // 0x8
	cPedParams()
	{
		m_bDistanceCalculated = false;
		m_fDistance = 0.0f;
		m_pPed = nil;
	}
};
class cVehicleParams {
public: // size 0x20
	int32 m_VehicleType; // 0x00
	bool8 m_bDistanceCalculated; // 0x04
	float m_fDistance; // 0x08
	CVehicle *m_pVehicle; // 0x0C
	cTransmission *m_pTransmission; // 0x10
	uint32 m_nIndex; // 0x14
	float m_fVelocityChange; // 0x18
	float unk_1C;  // 0x1C, copy of CVehicle 0x264
	cVehicleParams()
	{
		m_VehicleType = -1;
		m_bDistanceCalculated = false;
		m_fDistance = 0.0f;
		m_pVehicle = nil;
		m_pTransmission = nil;
		m_nIndex = 0;
		m_fVelocityChange = 0.0f;
	}
};
enum { REFLECTION_TOP, REFLECTION_BOTTOM, REFLECTION_LEFT, REFLECTION_RIGHT, REFLECTION_UP };
enum { PLAY_STATUS_STOPPED, PLAY_STATUS_PLAYING, PLAY_STATUS_FINISHED };
enum { LOADING_STATUS_NOT_LOADED, LOADING_STATUS_LOADED, LOADING_STATUS_LOADING, LOADING_STATUS_FAILED };
enum { PED_COMMENT_VOLUME = 127, PED_COMMENT_VOLUME_BEHIND_WALL = 31, COLLISION_MAX_DIST = 60 };

class cAudioManager {
public: // size 0x6C90
	bool8 m_bIsInitialised; // 0x0
	bool8 m_bIsSurround; // 0x1
	bool8 m_bReduceReleasingPriority; // 0x2
	uint8 m_nActiveSamples; // 0x3
	bool8 m_bDoubleVolume; // 0x4
	bool8 m_bDynamicAcousticModelingStatus; // 0x5
	uint8 m_nChannelOffset; // 0x6
	float m_fSpeedOfSound; // 0x8
	bool8 m_bTimerJustReset; // 0xC
	uint32 m_nTimer; // 0x10
	tSound m_sQueueSample; // 0x20
	uint8 m_nActiveQueue; // 0x80
	tSound m_aRequestedQueue[NUM_SOUND_QUEUES][NUM_CHANNELS_GENERIC]; // 0x90
	uint8 m_aRequestedOrderList[NUM_SOUND_QUEUES][NUM_CHANNELS_GENERIC]; // 0x1E90
	uint8 m_nRequestedCount[NUM_SOUND_QUEUES]; // 0x1EE0
	tSound m_asActiveSamples[NUM_CHANNELS_GENERIC]; // 0x1EF0
	tAudioEntity m_asAudioEntities[NUM_AUDIOENTITIES]; // 0x2DF0
	uint32 m_aAudioEntityOrderList[NUM_AUDIOENTITIES]; // 0x5500
	uint32 m_nAudioEntitiesCount; // 0x58E8
	CVector m_avecReflectionsPos[MAX_REFLECTIONS]; // 0x58F0
	float m_afReflectionsDistances[MAX_REFLECTIONS]; // 0x5940
	cAudioScriptObjectManager m_sAudioScriptObjectManager; // 0x5954
	int32 unk_59F8;
	bool8 m_bIsPlayerShutUp; // 0x59FC
	uint8 m_nPlayerMood; // 0x59FD
	uint32 m_nPlayerMoodTimer; // 0x5A00
	uint32 unk_5A04;
	bool8 m_bGenericSfx; // 0x5A08
	cPedComments m_sPedComments; // 0x5A10
	int32 m_nFireAudioEntity; // 0x61C0
	int32 m_nWaterCannonEntity; // 0x61C4
	int32 m_nPoliceChannelEntity; // 0x61C8
	cPoliceRadioQueue m_sPoliceRadioQueue; // 0x61CC
	cAMCrime m_aCrimes[10]; // 0x62C0
	int32 m_nFrontEndEntity; // 0x64A0
	int32 m_nCollisionEntity; // 0x64A4
	cAudioCollisionManager m_sCollisionManager; // 0x64B0
	int32 m_nProjectileEntity; // 0x6C00
	int32 m_nEscalatorEntity; // 0x6C04
	int32 m_nExtraSoundsEntity; // 0x6C08
	int32 m_nBridgeEntity; // 0x6C0C
	CVector m_vecMissionAudioPosition[MISSION_AUDIO_SLOTS]; // 0x6C10
	bool8 m_bIsMissionAudio2D[MISSION_AUDIO_SLOTS]; // 0x6C30
	uint32 m_nMissionAudioSampleIndex[MISSION_AUDIO_SLOTS]; // 0x6C34
	uint8 m_nMissionAudioLoadingStatus[MISSION_AUDIO_SLOTS]; // 0x6C3C
	uint8 m_nMissionAudioPlayStatus[MISSION_AUDIO_SLOTS]; // 0x6C3E
	uint32 unk_6C40[MISSION_AUDIO_SLOTS]; // 0x6C40, a sample
	int32 unk_6C48[MISSION_AUDIO_SLOTS]; // 0x6C48
	bool8 m_bIsMissionAudioPlaying[MISSION_AUDIO_SLOTS]; // 0x6C50
	uint32 m_nMissionAudioFramesToPlay[MISSION_AUDIO_SLOTS]; // 0x6C54
	bool8 m_bIsMissionAudioAllowedToPlay[MISSION_AUDIO_SLOTS]; // 0x6C5C
	bool8 m_bIsMissionAudioPhoneCall[MISSION_AUDIO_SLOTS]; // 0x6C5E
	uint8 m_nGlobalSfxVolumeMultiplier; // 0x6C60
	uint32 m_anRandomTable[5]; // 0x6C64
	uint32 GetRandomNumber(uint32 i) { return m_anRandomTable[i]; }
	uint8 m_nTimeSpent; // 0x6C78
	bool8 m_bIsPaused; // 0x6C79
	bool8 m_bWasPaused; // 0x6C7A
	uint32 m_FrameCounter; // 0x6C7C
	int32 unk_6C80;
	uint32 m_nPlayerFootstepBank; // 0x6C84, name ours: ProcessSpecial loads the bank for the surface under the player

	cAudioManager(); // 237C28
	bool8 IsPhoneCallActive(); // inline, name ours
	~cAudioManager();
	void PostInitialiseGameSpecificSetup(); // 19E270
	void PreTerminateGameSpecificShutdown(); // 19E4B0
	void PostTerminateGameSpecificShutdown(); // 19E5D0
	void ResetAudioLogicTimers(uint32 timer); // 19E5D8
	float GetDistanceSquared(const CVector &v); // 19E6F0
	void CalculateDistance(uint8 &condition, float dist); // 19E770
	CVehicle *FindVehicleOfPlayer(); // 19E798
	void ProcessSpecial(); // 19E808
	void ProcessEntity(int32 sound); // 19EB48
	void ProcessPhysical(int32 id); // 19ED18
	void ProcessVehicle(CPhysical *vehicle); // 19ED80
	bool ProcessCarHeli(cVehicleParams &params); // 19F2A8
	void ProcessRainOnVehicle(cVehicleParams &params); // 1A0280
	bool ProcessReverseGear(cVehicleParams &params); // 1A0428
	void ProcessModelHeliVehicle(cVehicleParams &params); // 1A0628
	void ProcessModelVehicle(cVehicleParams &params); // 1A0860
	bool ProcessVehicleFlatTyre(cVehicleParams &params); // 1A0ED0
	bool ProcessVehicleRoadNoise(cVehicleParams &params); // 1A1160
	bool ProcessWetRoadNoise(cVehicleParams &params); // 1A1168
	bool ProcessVehicleEngine(cVehicleParams &params); // 1A1368
	void UpdateGasPedalAudio(CVehicle *veh, int32 vehType); // 1A1BB8
	void PlayerJustGotInCar(); // 1A1C30
	void PlayerJustLeftCar(); // 1A1C48
	void AddPlayerCarSample(uint8 emittingVolume, uint32 freq, uint32 sample, uint8 bank, uint8 counter,
		uint8 notLooping, cVehicleParams &params); // 1A1C50
	void ProcessCesna(cVehicleParams &params); // 1A1D58
	void ProcessPlayersVehicleEngine(cVehicleParams &params, CVehicle *veh); // 1A1ED8
	bool ProcessVehicleSkidding(cVehicleParams &params); // 1A2BD0
	float GetVehicleDriveWheelSkidValue(CVehicle *veh, tWheelState wheelState, float gasPedalAudio,
		cTransmission *transmission, float velocityChange); // 1A2F38
	float GetVehicleNonDriveWheelSkidValue(
		CVehicle *veh, tWheelState wheelState, cTransmission *transmission, float velocityChange); // 1A30A8
	bool ProcessVehicleHorn(cVehicleParams &params); // 1A3120
	bool UsesSiren(const cVehicleParams &params); // 1A3338
	bool UsesSirenSwitching(const cVehicleParams &params); // 1A3358
	bool ProcessVehicleSirenOrAlarm(cVehicleParams &params); // 1A3398
	bool ProcessVehicleReverseWarning(cVehicleParams &params); // 1A3678
	bool ProcessVehicleDoors(cVehicleParams &params); // 1A37D0
	bool ProcessAirBrakes(cVehicleParams &params); // 1A39D0
	bool ProcessEngineDamage(cVehicleParams &params); // 1A3BA0
	bool ProcessCarBombTick(cVehicleParams &params); // 1A3D40
	void ProcessVehicleOneShots(cVehicleParams &params); // 1A3EA0
	bool ProcessTrainNoise(cVehicleParams &params); // 1A50D0
	bool ProcessFerryNoise(cVehicleParams &params); // 1A5228
	bool ProcessBoatEngine(cVehicleParams &params); // 1A5418
	bool ProcessBoatMovingOverWater(cVehicleParams &params); // 1A5940
	void ProcessPlane(cVehicleParams &params); // 1A5AA8
	void ProcessJumbo(cVehicleParams &params); // 1A5B50
	void ProcessJumboTaxi(); // 1A5CD8
	void ProcessJumboAccel(CPlane *plane); // 1A5D28
	void ProcessJumboTakeOff(CPlane *plane); // 1A5E90
	void ProcessJumboFlying(); // 1A5F78
	void ProcessJumboLanding(CPlane *plane); // 1A5FB8
	void ProcessJumboDecel(CPlane *plane); // 1A60B8
	bool SetupJumboTaxiSound(uint8 vol); // 1A6180
	bool SetupJumboWhineSound(uint8 emittingVol, uint32 freq); // 1A62B0
	bool SetupJumboEngineSound(uint8 vol, uint32 freq); // 1A6378
	bool SetupJumboFlySound(uint8 emittingVol); // 1A6468
	bool SetupJumboRumbleSound(uint8 emittingVol); // 1A6530
	int32 GetJumboTaxiFreq(); // 1A6648
	void ProcessPed(CPhysical *ped); // 1A6688
	void ProcessPedOneShots(cPedParams &params); // 1A6708
	void SetPedTalkingStatus(CPed *ped, uint8 status); // 1A8508
	void SetPlayersMood(uint8 mood, uint32 time); // 1A8520
	void ProcessPlayerMood(); // 1A8558
	void SetupPedComments(cPedParams &params, uint16 sound); // 1A8618
	uint32 GetPedCommentSfx(CPed *ped, uint16 sound); // 1A88D8
	uint32 GetPlayerTalkSfx(CPed *ped, uint16 sound); // 1A9238
	uint32 GetMariaTalkSfx(CPed *a1, uint16 a2); // 1A9850
	uint32 GetDonaldLoveTalkSfx(CPed *a1, uint16 a2); // 1A9910
	uint32 GetJdOtooleTalkSfx(CPed *a1, uint16 a2); // 1A99C0
	uint32 GetleonMcaffreyTalkSfx(CPed *a1, uint16 a2); // 1A9A60
	uint32 GetSalvatoreTalkSfx(CPed *a1, uint16 a2); // 1A9B30
	uint32 GetToshikoTalkSfx(CPed *a1, uint16 a2); // 1A9BF0
	uint32 GetMickeyHamfistsTalkSfx(CPed *a1, uint16 a2); // 1A9CB0
	uint32 GetBiker1TalkSfx(CPed *a1, uint16 a2); // 1A9DE8
	uint32 GetBiker2TalkSfx(CPed *a1, uint16 a2); // 1A9F00
	uint32 GetGrdAng1TalkSfx(CPed *a1, uint16 a2); // 1AA030
	uint32 GetGrdAng2TalkSfx(CPed *a1, uint16 a2); // 1AA148
	uint32 GetGenericMaleTalkSfx(CPed *ped, uint16 sound); // 1AA260
	uint32 GetGenericFemaleTalkSfx(CPed *ped, uint16 sound); // 1AA330
	uint32 GetDefaultTalkSfx(CPed *ped, uint16 sound); // 1AA418
	uint32 GetCopTalkSfx(CPed *ped, uint16 sound); // 1AA560
	uint32 GetSwatTalkSfx(CPed *ped, uint16 sound); // 1AA700
	uint32 GetFBITalkSfx(CPed *ped, uint16 sound); // 1AA7D0
	uint32 GetMedicTalkSfx(CPed *ped, uint16 sound); // 1AA8A0
	uint32 GetHFOSTTalkSfx(CPed *ped, uint16 sound); // 1AA958
	uint32 GetHMYSTTalkSfx(CPed *ped, uint16 sound); // 1AAAB0
	uint32 GetHMOSTTalkSfx(CPed *ped, uint16 sound); // 1AAC18
	uint32 GetHFYRITalkSfx(CPed *ped, uint16 sound); // 1AAD78
	uint32 GetHFORITalkSfx(CPed *ped, uint16 sound); // 1AAEE0
	uint32 GetHMYRITalkSfx(CPed *ped, uint16 sound); // 1AB040
	uint32 GetHMORITalkSfx(CPed *ped, uint16 sound); // 1AB198
	uint32 GetHFYBETalkSfx(CPed *ped, uint16 sound); // 1AB2F0
	uint32 GetHFOBETalkSfx(CPed *ped, uint16 sound); // 1AB448
	uint32 GetHMYBETalkSfx(CPed *ped, uint16 sound); // 1AB5A8
	uint32 GetHFYBUTalkSfx(CPed *ped, uint16 sound); // 1AB708
	uint32 GetHFYMDTalkSfx(CPed *ped, uint16 sound); // 1AB870
	uint32 GetHFYCGTalkSfx(CPed *ped, uint16 sound); // 1AB9F0
	uint32 GetHFYPRTalkSfx(CPed *ped, uint16 sound); // 1ABB50
	uint32 GetHFOTRTalkSfx(CPed *ped, uint16 sound); // 1ABC90
	uint32 GetHMOTRTalkSfx(CPed *ped, uint16 sound); // 1ABDF8
	uint32 GetHMOCATalkSfx(CPed *ped, uint16 sound); // 1ABF60
	uint32 GetBMYCRTalkSfx(CPed *ped, uint16 sound); // 1AC0C8
	uint32 GetBFYSTTalkSfx(CPed *ped, uint16 sound); // 1AC220
	uint32 GetBFOSTTalkSfx(CPed *ped, uint16 sound); // 1AC388
	uint32 GetBMYSTTalkSfx(CPed *ped, uint16 sound); // 1AC4D0
	uint32 GetBMOSTTalkSfx(CPed *ped, uint16 sound); // 1AC638
	uint32 GetBFYRITalkSfx(CPed *ped, uint16 sound); // 1AC798
	uint32 GetBFORITalkSfx(CPed *ped, uint16 sound); // 1AC900
	uint32 GetCAMPMANTalkSfx(CPed *a1, uint16 a2); // 1ACA68
	uint32 GetCAMPWOMTalkSfx(CPed *a1, uint16 a2); // 1ACBA0
	uint32 GetBFYBETalkSfx(CPed *ped, uint16 sound); // 1ACCD8
	uint32 GetBMYBETalkSfx(CPed *ped, uint16 sound); // 1ACE30
	uint32 GetBFOBETalkSfx(CPed *ped, uint16 sound); // 1ACF98
	uint32 GetBMOBETalkSfx(CPed *ped, uint16 sound); // 1AD100
	uint32 GetBMYBUTalkSfx(CPed *ped, uint16 sound); // 1AD268
	uint32 GetBFYPRTalkSfx(CPed *ped, uint16 sound); // 1AD3C8
	uint32 GetBFOTRTalkSfx(CPed *ped, uint16 sound); // 1AD530
	uint32 GetBMOTRTalkSfx(CPed *ped, uint16 sound); // 1AD6A8
	uint32 GetBMYPITalkSfx(CPed *ped, uint16 sound); // 1AD808
	uint32 GetBMYBBTalkSfx(CPed *ped, uint16 sound); // 1AD970
	uint32 GetWMYCRTalkSfx(CPed *ped, uint16 sound); // 1ADAC0
	uint32 GetWFYSTTalkSfx(CPed *ped, uint16 sound); // 1ADC28
	uint32 GetWFOSTTalkSfx(CPed *ped, uint16 sound); // 1ADD90
	uint32 GetWMYSTTalkSfx(CPed *ped, uint16 sound); // 1ADED0
	uint32 GetWMOSTTalkSfx(CPed *ped, uint16 sound); // 1AE038
	uint32 GetWFYRITalkSfx(CPed *ped, uint16 sound); // 1AE1A0
	uint32 GetWFORITalkSfx(CPed *ped, uint16 sound); // 1AE308
	uint32 GetWMYRITalkSfx(CPed *ped, uint16 sound); // 1AE470
	uint32 GetWMORITalkSfx(CPed *ped, uint16 sound); // 1AE5D0
	uint32 GetWFYBETalkSfx(CPed *ped, uint16 sound); // 1AE720
	uint32 GetWMYBETalkSfx(CPed *ped, uint16 sound); // 1AE880
	uint32 GetWFOBETalkSfx(CPed *ped, uint16 sound); // 1AE9D8
	uint32 GetWMOBETalkSfx(CPed *ped, uint16 sound); // 1AEB30
	uint32 GetWMYCWTalkSfx(CPed *ped, uint16 sound); // 1AEC80
	uint32 GetWMYGOTalkSfx(CPed *ped, uint16 sound); // 1AEDE0
	uint32 GetWFOGOTalkSfx(CPed *ped, uint16 sound); // 1AEF38
	uint32 GetWMOGOTalkSfx(CPed *ped, uint16 sound); // 1AF0A0
	uint32 GetWFYLGTalkSfx(CPed *ped, uint16 sound); // 1AF208
	uint32 GetJFOTOTalkSfx(CPed *ped, uint16 sound); // 1AF370
	uint32 GetJMOTOTalkSfx(CPed *ped, uint16 sound); // 1AF378
	uint32 GetGangLeoneATalkSfx(CPed *a1, uint16 a2); // 1AF380
	uint32 GetGangLeoneBTalkSfx(CPed *a1, uint16 a2); // 1AF4C0
	uint32 GetGangTriadATalkSfx(CPed *a1, uint16 a2); // 1AF600
	uint32 GetGangTriadBTalkSfx(CPed *a1, uint16 a2); // 1AF730
	uint32 GetGangDiabloATalkSfx(CPed *a1, uint16 a2); // 1AF870
	uint32 GetGangDiabloBTalkSfx(CPed *a1, uint16 a2); // 1AF9B0
	uint32 GetGangYakuzaATalkSfx(CPed *a1, uint16 a2); // 1AFAF0
	uint32 GetGangYakuzaBTalkSfx(CPed *a1, uint16 a2); // 1AFC40
	uint32 GetGangYardieATalkSfx(CPed *a1, uint16 a2); // 1AFD80
	uint32 GetGangYardieBTalkSfx(CPed *a1, uint16 a2); // 1AFEC0
	uint32 GetGangColumbianATalkSfx(CPed *a1, uint16 a2); // 1B0000
	uint32 GetGangColumbianBTalkSfx(CPed *a1, uint16 a2); // 1B0140
	uint32 GetGangHoodATalkSfx(CPed *a1, uint16 a2); // 1B0280
	uint32 GetGangHoodBTalkSfx(CPed *a1, uint16 a2); // 1B03C0
	uint32 GetGangForelliATalkSfx(CPed *a1, uint16 a2); // 1B0500
	uint32 GetGangForelliBTalkSfx(CPed *a1, uint16 a2); // 1B0640
	uint32 GetGangSindaccosATalkSfx(CPed *a1, uint16 a2); // 1B0780
	uint32 GetGangSindaccosBTalkSfx(CPed *a1, uint16 a2); // 1B08C0
	uint32 GetViceWhiteTalkSfx(CPed *ped, uint16 sound); // 1B0A00
	uint32 GetViceBlackTalkSfx(CPed *ped, uint16 sound); // 1B0A98
	uint32 GetBMODKTalkSfx(CPed *ped, uint16 sound); // 1B0B00
	uint32 GetHMYAPTalkSfx(CPed *ped, uint16 sound); // 1B0C68
	uint32 GetSpecialCharacterTalkSfx(CPed *ped, int32 model, uint16 sound); // 1B0DC0
	void ProcessExplosions(int32 explosion); // 1B1630
	void ProcessFires(int32 entity); // 1B1898
	void ProcessWaterCannon(int32 id); // 1B1BF0
	void ProcessScriptObject(int32 id); // 1B1D68
	void ProcessOneShotScriptObject(uint8 sound); // 1B1DF0
	void ProcessLoopingScriptObject(uint8 sound); // 1B2A98
	void ProcessWeather(int32 id); // 1B2EC0
	void ProcessFrontEnd(); // 1B3300
	void ProcessProjectiles(); // 1B3868
	void ProcessEscalators(); // 1B3AD8
	void ProcessBridge(); // 1B3AE0
	void ProcessExtraSounds(); // 1B3CF8
	void ProcessGarages(); // 1B3D00
	void ProcessFireHydrant(); // 1B4170
	bool8 MissionScriptAudioUsesPoliceChannel(uint32 sfx); // 1B4390, always FALSE
	uint8 GetMissionScriptPoliceAudioPlayingStatus(); // 22CB70
	void PreloadMissionAudio(uint8 slot, char *name); // 1B4398
	uint8 GetMissionAudioLoadingStatus(uint8 slot); // 1B44B8
	void SetMissionAudioLocation(uint8 slot, float x, float y, float z); // 1B4510
	void PlayLoadedMissionAudio(uint8 slot); // 1B4548
	bool ShouldDuckMissionAudio(uint8 slot); // 1B45C0
	bool IsMissionAudioSampleFinished(uint8 slot); // 1B4610
	void ClearMissionAudio(uint8 slot); // 1B46C0
	void ProcessMissionAudio(); // 1B4768
	void ProcessMissionAudioSlot(uint8 slot); // 1B4800
	void GetPhrase(uint32 &phrase, uint32 &prevPhrase, uint32 sample, uint32 maxOffset); // 1B5098
	void InitialisePoliceRadioZones(); // 22C798
	void InitialisePoliceRadio(); // 22CA28
	void ResetPoliceRadio(); // 22CAA0
	void SetMissionScriptPoliceAudio(uint32 sfx); // 22CB48
	void DoPoliceRadioCrackle(); // 22CB78
	void ReportCrime(eCrimeType crime, const CVector &pos); // 22D220
	bool8 SetupCrimeReport(); // 22CC18, no caller
	void AgeCrimes(); // 22D830
	void PlaySuspectLastSeen(float x, float y, float z); // 22D378
	void Initialise(); // 237F38
	void Terminate(); // 237FD0
	void Service(); // 2380B0
	int32 CreateEntity(eAudioType type, void *entity); // 238160
	void DestroyEntity(int32 id); // 238238
	void SetEntityStatus(int32 id, uint8 status); // 238320
	void PlayOneShot(int32 index, uint16 sound, float vol); // 238358
	void SetEffectsMasterVolume(uint8 volume); // 238558
	void SetMusicMasterVolume(uint8 volume); // 238580
	void SetEffectsFadeVol(uint8 volume); // 2385A8
	void SetMusicFadeVol(uint8 volume); // 2385D0
	void SetOutputMode(uint8 surround); // 2385F8
	void ResetTimers(uint32 time); // 238600
	void DestroyAllGameCreatedEntities(); // 238720
	void ServiceSoundEffects(); // 2387D8
	uint8 ComputeVolume(uint8 emittingVolume, float maxDistance, float distance); // 238A10
	void TranslateEntity(CVector *v1, CVector *v2); // 238A98
	uint8 ComputeFrontRearMix(float dist, CVector *vec); // 238BE8
	uint8 ComputePan(float dist, CVector *vec); // 238C90
	uint32 ComputeDopplerEffectedFrequency(
		uint32 oldFreq, float position1, float position2, float speedMultiplier); // 238D30
	int32 RandomDisplacement(uint32 seed); // 238E80
	void InterrogateAudioEntities(); // 238EF0
	void AddSampleToRequestedQueue(uint8 unk = 0); // 238F70
	void AddDetailsToRequestedOrderList(uint8 sample); // 2391E0
	void AddReflectionsToRequestedQueue(); // 2392C8
	void UpdateReflections(); // 2395F8
	void AddReleasingSounds(); // 239B48
	void ProcessActiveQueues(); // 239DF0
	void ClearRequestedQueue(); // 23A788
	void ClearActiveSamples(); // 23A7E0
	void GenerateIntegerRandomNumberTable(); // 23A8A0
	void DirectlyEnqueueSample(uint32 sample, uint8 bank, uint32 counter, uint32 priority, uint32 freq, uint8 volume,
		uint8 framesToPlay, uint32 mono = 0); // 23A940
	void ReportCollision(CEntity *entity1, CEntity *entity2, uint8 surface1, uint8 surface2, float collisionPower,
		float intensity2); // 2B3740
	void ServiceCollisions(); // 2B3BF0
	void SetUpOneShotCollisionSound(const cAudioCollision &col); // 2B3EA8
	void SetUpLoopingCollisionSound(const cAudioCollision &col, uint8 counter); // 2B4348
	uint8 SetLoopingCollisionRequestedSfxFreqAndGetVol(const cAudioCollision &audioCollision); // 2B4458
	float GetCollisionOneShotRatio(uint32 a, float b); // 2B46D0
	void unk_2B4A30(uint32 sound); // empty, called with a number for each one shot sample
	float GetCollisionRatio(float a, float b, float c, float d); // 2B49F0
	uint32 GetArmyTalkSfx(CPed *ped, uint16 sound); // 1AA880
	uint32 GetFiremanTalkSfx(CPed *ped, uint16 sound); // 1AA938
	bool UsesReverseWarning(uint32 model); // 1A3640
	bool HasAirBrakes(uint32 model); // 1A3B68
	bool8 LoadBankIfNecessary(uint8 bank); // 23A8E8
	bool8 IsMissionAudioSamplePlaying(uint8 slot); // 1B4668
};
extern cAudioManager AudioManager;
