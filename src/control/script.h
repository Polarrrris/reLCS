// The mission scripts: CRunningScript, CTheScripts and the checks that belong to them. Offsets in comments; names as in
// Vice City where the code is the same
#pragma once
#include "scriptpath.h"
#include "slist.h"
#include "text.h"
#include "ped.h"
#include "vehicle.h"
#include "object.h"
#include "rgba.h"
#include "font.h"
#include "sprite2d.h"
class CPlayerInfo;
class CBuilding;
class CRunningScript;
extern int32 ScriptParams[32];
extern uint16 gClockEventWarning;
extern uint8 gClockWarningOn; // Hud.cpp
enum {
	SCRIPT_TEXT_MAX_LENGTH = 100,
	USED_OBJECT_NAME_LENGTH = 24,
	MAX_CLEANUP = 50,
	MAX_UPSIDEDOWN_CAR_CHECKS = 6,
	MAX_STUCK_CAR_CHECKS = 16
};
enum { CLEANUP_UNUSED, CLEANUP_CAR, CLEANUP_CHAR, CLEANUP_OBJECT };

struct intro_script_rectangle { // 0x18
	uint8 m_bIsUsed;
	uint8 m_bBeforeFade;
	int16 m_nTextureId;
	struct {
		float left, bottom, right, top; // no constructor of CRect runs here
	} m_sRect;
	CRGBA m_sColor; // 0x14
	intro_script_rectangle() {}
};
struct intro_text_line { // 0xF4
	float m_fScaleX;
	float m_fScaleY;
	CRGBA m_sColor;
	uint8 m_bJustify; // 0xC
	uint8 m_bCentered;
	uint8 m_bBackground;
	uint8 m_bBackgroundOnly;
	float m_fWrapX; // 0x10
	float m_fCenterSize; // 0x14
	CRGBA m_sBackgroundColor; // 0x18
	uint8 m_bTextProportional; // 0x1C
	uint8 m_bTextBeforeFade;
	uint8 m_bRightJustify; // 0x1E
	int32 m_nFont; // 0x20
	float m_fAtX; // 0x24
	float m_fAtY; // 0x28
	uint16 m_Text[SCRIPT_TEXT_MAX_LENGTH]; // 0x2C
	void Reset()
	{
		m_fScaleX = 0.48f;
		m_fScaleY = 1.12f;
		m_sColor = CRGBA(225, 225, 225, 255);
		m_bJustify = false;
		m_bRightJustify = false;
		m_bCentered = false;
		m_bBackground = false;
		m_bBackgroundOnly = false;
		m_fWrapX = 182.0f;
		m_fCenterSize = 640.0f;
		m_sBackgroundColor = CRGBA(128, 128, 128, 128);
		m_bTextProportional = true;
		m_bTextBeforeFade = false;
		m_nFont = FONT_STANDARD;
		m_fAtX = 0.0f;
		m_fAtY = 0.0f;
	}
};
struct script_sphere_struct { // 0x30
	uint8 m_bInUse;
	uint16 m_Index; // 0x2
	uint32 m_Id; // 0x4
	CVector m_vecCenter; // 0x10
	float m_fRadius; // 0x20
	script_sphere_struct() {}
};
struct cleanup_entity_struct {
	uint8 type;
	int32 id;
}; // 0x8
class CMissionCleanup {
public:
	cleanup_entity_struct m_sEntities[MAX_CLEANUP];
	uint8 m_nCount; // 0x190
	CMissionCleanup();
	void Init();
	cleanup_entity_struct *FindFree();
	void AddEntityToList(int32 id, uint8 type);
	void RemoveEntityFromList(int32 id, uint8 type);
	void Process();
	void CheckIfCollisionHasLoadedForMissionObjects();
};
struct upsidedown_car_data {
	int32 m_nVehicleIndex;
	uint32 m_nUpsideDownTimer;
};
class CUpsideDownCarCheck {
public:
	upsidedown_car_data m_sCars[MAX_UPSIDEDOWN_CAR_CHECKS];
	void Init();
	bool IsCarUpsideDown(int32 id);
	void UpdateTimers();
	void AddCarToCheck(int32 id);
	void RemoveCarFromCheck(int32 id);
	bool HasCarBeenUpsideDownForAWhile(int32 id);
};
struct stuck_car_data { // 0x30
	int32 m_nVehicleIndex;
	CVector m_vecPos; // 0x10
	int32 m_nLastCheck; // 0x20
	float m_fRadius;
	uint32 m_nStuckTime;
	uint8 m_bStuck; // 0x2C
	stuck_car_data() {}
	void Reset()
	{
		m_nVehicleIndex = -1;
		m_vecPos = CVector(-5000.0f, -5000.0f, -5000.0f);
		m_nLastCheck = -1;
		m_fRadius = 0.0f;
		m_nStuckTime = 0;
		m_bStuck = false;
	}
};
class CStuckCarCheck {
public:
	stuck_car_data m_sCars[MAX_STUCK_CAR_CHECKS];
	void Init();
	void Process();
	void AddCarToCheck(int32 id, float radius, uint32 time);
	void RemoveCarFromCheck(int32 id);
	bool HasCarBeenStuckForAWhile(int32 id);
};

// Types of the parameters in the script. Numbers above are variables: 10-11 the two timers, 12-107 local variables,
// 108-203 local arrays, 204-229 global variables, 230- global arrays
enum {
	ARGUMENT_END,
	ARGUMENT_INT_ZERO, // no data
	ARGUMENT_FLOAT_ZERO, // no data
	ARGUMENT_FLOAT_1BYTE, // the upper byte, the others are 0
	ARGUMENT_FLOAT_2BYTES, // the upper two bytes
	ARGUMENT_FLOAT_3BYTES, // the upper three bytes
	ARGUMENT_INT32,
	ARGUMENT_INT8,
	ARGUMENT_INT16,
	ARGUMENT_FLOAT,
	ARGUMENT_TIMER, // 10
	ARGUMENT_LOCAL = 12,
	ARGUMENT_LOCAL_ARRAY = 108,
	ARGUMENT_GLOBAL = 204,
	ARGUMENT_GLOBAL_ARRAY = 230
};
struct tCollectiveData {
	int32 colIndex;
	int32 pedIndex;
};
struct tUsedObject {
	char name[USED_OBJECT_NAME_LENGTH];
	int32 index;
};
struct tBuildingSwap {
	CBuilding *m_pBuilding;
	int32 m_nNewModel;
	int32 m_nOldModel;
};
enum { MAX_STACK_DEPTH = 16, NUM_LOCAL_VARS = 96, LOCAL_TIMERS_START = 104, NUM_TIMERS = 2 };
enum { VAR_LOCAL = 1, VAR_GLOBAL = 2 };
class CRunningScript {
public: // 0x21C
	enum { ANDOR_NONE, ANDS_1, ANDS_8 = 8, ORS_1 = 21, ORS_8 = 28 };
	CRunningScript *next, *prev;
	int32 m_nId; // 0x8
	int32 unk_C;
	char m_abScriptName[8]; // 0x10
	uint32 m_nIp; // 0x18
	uint32 m_anStack[MAX_STACK_DEPTH]; // 0x1C
	uint16 m_nStackPointer; // 0x5C
	int32 m_anLocalVariables[LOCAL_TIMERS_START + NUM_TIMERS]; // 0x60, the timers are the last two
	int32 m_nLocalsPointer; // 0x208, name ours: first local variable of the running function
	uint8 m_bIsActive; // 0x20C
	uint8 m_bCondResult;
	uint8 m_bIsMissionScript;
	uint8 m_bSkipWakeTime;
	uint32 m_nWakeTime; // 0x210
	uint16 m_nAndOrState; // 0x214
	uint8 m_bNotFlag; // 0x216
	uint8 m_bDeatharrestEnabled;
	uint8 m_bDeatharrestExecuted;
	uint8 m_bMissionFlag; // 0x219

	void SetIP(uint32 ip) { m_nIp = ip; }
	CRunningScript *GetNext() const { return next; }
	void UpdateTimers(uint32 timeStep)
	{
		m_anLocalVariables[LOCAL_TIMERS_START] += timeStep;
		m_anLocalVariables[LOCAL_TIMERS_START + 1] += timeStep;
	}
	int32 CollectParameters(uint32 *pIp, int count, int32 *params = ScriptParams);
	int32 CollectNextParameterWithoutIncreasingPC(uint32 ip);
	void StoreParameters(uint32 *pIp, int16 number);
	int32 *GetPointerToScriptVariable(uint32 *pIp, uint8 type);
	void Init();
	void RemoveScriptFromList(CRunningScript **list);
	void AddScriptToList(CRunningScript **list);
	void Process();
	int8 ProcessOneCommand();
	void DoDeatharrestCheck();
	void ReturnFromGosubOrFunction();
	int16 GetPadState(uint16 pad, uint16 button);
	int8 ProcessCommands0To99(int32 command);
	int8 ProcessCommands100To199(int32 command);
	int8 ProcessCommands200To299(int32 command);
	int8 ProcessCommands300To399(int32 command);
	int8 ProcessCommands400To499(int32 command);
	int8 ProcessCommands500To599(int32 command);
	int8 ProcessCommands600To699(int32 command);
	int8 ProcessCommands700To799(int32 command);
	int8 ProcessCommands800To899(int32 command);
	int8 ProcessCommands900To999(int32 command);
	int8 ProcessCommands1000To1099(int32 command);
	int8 ProcessCommands1100To1199(int32 command);
	int8 ProcessCommands1200To1299(int32 command);
	int8 ProcessCommands1300To1399(int32 command);
	int8 ProcessCommands1400To1499(int32 command);
	int8 ProcessCommands1500To1599(int32 command);
	int8 ProcessCommands1600To1699(int32 command);
	uintptr CollectLocateParameters(uint32 *pIp, bool b3D);
	void LocatePlayerCommand(int32 command, uint32 *pIp);
	void LocatePlayerCharCommand(int32 command, uint32 *pIp);
	void LocatePlayerCarCommand(int32 command, uint32 *pIp);
	void LocateCharCommand(int32 command, uint32 *pIp);
	void LocateCharCharCommand(int32 command, uint32 *pIp);
	void LocateCharCarCommand(int32 command, uint32 *pIp);
	void LocateCharObjectCommand(int32 command, uint32 *pIp);
	void LocateCarCommand(int32 command, uint32 *pIp);
	void LocateObjectCommand(int32 command, uint32 *pIp);
	void PlayerInAreaCheckCommand(int32 command, uint32 *pIp);
	void PlayerInAngledAreaCheckCommand(int32 command, uint32 *pIp);
	void CharInAreaCheckCommand(int32 command, uint32 *pIp);
	void CarInAreaCheckCommand(int32 command, uint32 *pIp);
	void ObjectInAreaCheckCommand(int32 command, uint32 *pIp);
	void LocateCollectiveCommand(int32 command, uint32 *pIp);
	void LocateCollectiveCharCommand(int32 command, uint32 *pIp);
	void LocateCollectiveCarCommand(int32 command, uint32 *pIp);
	void LocateCollectivePlayerCommand(int32 command, uint32 *pIp);
	void CollectiveInAreaCheckCommand(int32 command, uint32 *pIp);
	bool ThisIsAValidRandomCop(uint32 mi, int cop, int swat, int fbi, int army, int miami);
	bool ThisIsAValidRandomPed(uint32 pedtype, int civ, int gang, int criminal);
	bool CheckDamagedWeaponType(int32 actual, int32 type);
	float LimitAngleOnCircle(float angle) { return angle < 0.0f ? angle + 360.0f : angle; }
	inline uint16 *GetTextByKeyFromScript();
	void SetCompareFlag(bool flag) // name ours
	{
		if (m_bNotFlag)
			flag = flag != true;
		else
			flag = flag != false;
		if (m_nAndOrState == ANDOR_NONE) {
			m_bCondResult = flag;
			return;
		}
		if (m_nAndOrState-- <= ANDS_8)
			m_bCondResult = (m_bCondResult != false) & flag;
		else {
			m_bCondResult = (m_bCondResult != false) | flag;
			if (m_nAndOrState < ORS_1)
				m_nAndOrState = ANDOR_NONE;
		}
	}
	void UpdateCompareFlag(bool value) { SetCompareFlag(value != false); }
};
enum { KEY_LENGTH_IN_SCRIPT = 8 };
enum {
	SAVE_HEADER_SIZE = 8,
	SCRIPT_DATA_SIZE = 1720,
	SCRIPT_SAVE_SIZE = 2000,
	MAX_COLLECTIVE_INDEX = 0x7FFFFFFE
}; // bytes of a saved game: the fixed fields, and the size that is reserved for them (more than used), names ours
   // except the first two
enum {
	MAX_NUM_SCRIPTS = 128,
	MAX_NUM_COLLECTIVES = 32,
	MAX_NUM_INTRO_TEXT_LINES = 48,
	MAX_NUM_INTRO_RECTANGLES = 16,
	MAX_NUM_SCRIPT_SRPITES = 16,
	MAX_NUM_SCRIPT_SPHERES = 16,
	MAX_NUM_USED_OBJECTS = 305,
	MAX_NUM_MISSION_SCRIPTS = 150,
	MAX_NUM_BUILDING_SWAPS = 80,
	MAX_NUM_INVISIBILITY_SETTINGS = 52
};
// a corona that a script has switched on, name ours
struct tScriptCorona : public cSListNode<tScriptCorona> { // 0x28
	int32 id;
	float x, y, z;
	float size;
	uint8 r, g, b;
	int32 type, flare;
	static int32 NextId; // 0x3D9C50, name ours
	tScriptCorona(float fx, float fy, float fz)
	{
		id = NextId++;
		x = fx;
		y = fy;
		z = fz;
	}
	~tScriptCorona() {}
};
int32 *GetPointerToScriptVariable(CRunningScript *script, uint32 *pIp, uint8 vartype);
class CTheScripts {
public:
	static uint8 *ScriptSpace; // 0x3CF0F4
	static CRunningScript ScriptsArray[MAX_NUM_SCRIPTS];
	static intro_text_line IntroTextLines[MAX_NUM_INTRO_TEXT_LINES];
	static intro_script_rectangle IntroRectangles[MAX_NUM_INTRO_RECTANGLES];
	static CSprite2d ScriptSprites[MAX_NUM_SCRIPT_SRPITES];
	static script_sphere_struct ScriptSphereArray[MAX_NUM_SCRIPT_SPHERES];
	static tCollectiveData CollectiveArray[MAX_NUM_COLLECTIVES];
	static tUsedObject UsedObjectArray[MAX_NUM_USED_OBJECTS];
	static int32 MultiScriptArray[MAX_NUM_MISSION_SCRIPTS];
	static tBuildingSwap BuildingSwapArray[MAX_NUM_BUILDING_SWAPS];
	static CEntity *InvisibilitySettingArray[MAX_NUM_INVISIBILITY_SETTINGS];
	static CMissionCleanup MissionCleanUp;
	static CStuckCarCheck StuckCars;
	static CUpsideDownCarCheck UpsideDownCars;
	static CRunningScript *pIdleScripts, *pActiveScripts, *pCurrent;
	static int32 NextProcessId;
	static int32 StoreVehicleIndex; // 0x3D9BF8
	static uint8 StoreVehicleWasRandom, bPlayerHasMetDebbieHarry, RiotIntensity, bPlayerIsInTheStadium, DbgFlag;
	static uint16 *SavedVarIndices; // 0x3CF0F8, name ours
	static int32 NumSavedVars; // 0x3D9C08, name ours
	static uint32 FSDestroyedFlag, OnAMissionFlag, LastMissionPassedTime;
	static int32 LastRandomPedId, NextFreeCollectiveIndex;
	static uint16 NumberOfUsedObjects;
	static int16 FirstMissionVar,
		NumMissionVars; // 3d9c4c, 3d9c4e, names ours: the global variables that are cleared when a mission starts
	static uint32 MainScriptSize, LargestMissionScriptSize;
	static uint8 bUsingAMultiScriptFile, bAlreadyRunningAMissionScript, FailCurrentMission, UseTextCommands;
	static int16 NumberOfMissionScripts,
		NumberOfExclusiveMissionScripts; // signed: ReadMultiScriptFileOffsetsFromScript
	static uint16 NumberOfIntroTextLinesThisFrame, NumberOfIntroRectanglesThisFrame;
	static uint32 CountdownToMakePlayerUnsafe; // 0x3D9C38
	static cSList<tScriptCorona> mCoronas; // 0x3D9420 (the names tables say 0x3D9424, the first member that is used)

	static int32 GetSaveVarIndex(int32 var);
	static void Shutdown();
	static int32 Init(bool loading);
	static void Process();
	static CRunningScript *StartNewScript(int32 ip);
	static CRunningScript *StartTestScript();
	static bool IsPlayerOnAMission();
	static int32 GetNewUniqueScriptSphereIndex(int32 index);
	static int32 GetActualScriptSphereIndex(int32 index);
	static void DrawScriptSpheres();
	static int32 AddScriptSphere(uintptr id, CVector pos, float radius);
	static void RemoveScriptSphere(int32 index);
	static void SwapNearestBuildingModel(float x, float y, float z, float radius, int32 mi1, int32 mi2);
	static void AddToBuildingSwapArray(CBuilding *building, int32 old_model, int32 new_model);
	static void AddToInvisibilitySwapArray(CEntity *entity, bool remove);
	static void UndoBuildingSwaps();
	static void UndoEntityInvisibilitySettings();
	static void SaveAllScripts(uint8 *buf, uint32 *size);
	static bool LoadAllScripts(uint8 *buf, uint32 size);
	static void ClearSpaceForMissionEntity(const CVector &pos, CEntity *ent);
	static void HighlightImportantArea(uintptr id, float x1, float y1, float x2, float y2, float z);
	static void HighlightImportantAngledArea(
		uintptr id, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, float z);
	static int32 FindFreeSlotInCollectiveArray();
	static int32 AddPedsInAreaToCollective(float x1, float y1, float x2, float y2);
	static int32 AddPedsInVehicleToCollective(int32 id);
	static bool IsPedStopped(CPed *ped);
	static bool IsPlayerStopped(CPlayerInfo *player);
	static bool IsVehicleStopped(CVehicle *vehicle);
	static bool IsVehicleStopped_(CVehicle *vehicle)
	{
		if (vehicle->m_fDistanceTravelled <= CTimer::GetTimeStep() * 0.01f)
			return true;
		return false;
	} // name ours: the same test, written out inside the other two checks
	static void RemoveThisPed(CPed *ped);
	static void CleanUpThisPed(CPed *ped);
	static void CleanUpThisVehicle(CVehicle *vehicle);
	static void CleanUpThisObject(CObject *object);
	static void ReadObjectNamesFromScript();
	static void UpdateObjectIndices();
	static void ReadMultiScriptFileOffsetsFromScript();
	static void AdvanceCollectiveIndex()
	{
		if (NextFreeCollectiveIndex <= MAX_COLLECTIVE_INDEX)
			NextFreeCollectiveIndex++;
		else
			NextFreeCollectiveIndex = 0;
	}
	static bool IsDebugOn() { return DbgFlag; }
	static int32 Read4BytesFromScript(uint32 *pIp)
	{
		int32 v = ScriptSpace[*pIp] | ScriptSpace[*pIp + 1] << 8 | ScriptSpace[*pIp + 2] << 16 |
			(int8)ScriptSpace[*pIp + 3] << 24;
		*pIp += 4;
		return v;
	}
	static int32 GetSizeOfVariableSpace()
	{
		uint32 tmp = 3;
		return Read4BytesFromScript(&tmp);
	}
	static int32 Read2BytesFromScript(uint32 *pIp)
	{
		int32 v = ScriptSpace[*pIp] | (int8)ScriptSpace[*pIp + 1] << 8;
		*pIp += 2;
		return v;
	}
	static uint32 Read2UBytesFromScript(uint32 *pIp)
	{
		uint32 v = ScriptSpace[*pIp] | ScriptSpace[*pIp + 1] << 8;
		*pIp += 2;
		return v;
	} // name ours
	static int8 Read1ByteFromScript(uint32 *pIp)
	{
		int8 v = ScriptSpace[*pIp];
		*pIp += 1;
		return v;
	}
	static int32 Read1UByteFromScript(uint32 *pIp)
	{
		int32 v = ScriptSpace[*pIp];
		*pIp += 1;
		return v;
	} // name ours
	static float ReadFloatFromScript(uint32 *pIp) { return Read2BytesFromScript(pIp) / 16.0f; }
	static uint16 *GetTextByKeyFromScript(uint32 *pIp)
	{
		uint16 *text = TheText.Get((const char *)&ScriptSpace[*pIp]);
		*pIp += KEY_LENGTH_IN_SCRIPT;
		return text;
	}
	static void ReadTextLabelFromScript(uint32 *pIp, char *buf)
	{
		strncpy(buf, (const char *)&ScriptSpace[*pIp], KEY_LENGTH_IN_SCRIPT);
	}
	static void SetObjectiveForAllPedsInCollective(int32, eObjective);
	static void SetObjectiveForAllPedsInCollective(int32, eObjective, void *);
	static void SetObjectiveForAllPedsInCollective(int32, eObjective, CVector);
	static void SetObjectiveForAllPedsInCollective(int32, eObjective, CVector, float);
	static void SetObjectiveForAllPedsInCollective(int32, eObjective, int16, int16);
};

inline uint16 *
CRunningScript::GetTextByKeyFromScript()
{
	uint16 *text = TheText.Get((const char *)&CTheScripts::ScriptSpace[m_nIp]);
	m_nIp += KEY_LENGTH_IN_SCRIPT;
	return text;
}

inline int32
FloatAsInt(float value)
{
	union {
		float f;
		int32 i;
	} u;
	u.f = value;
	return u.i;
} // name ours
#define SET_FLOAT_PARAM(n, value) ScriptParams[n] = FloatAsInt(value)
#define GET_FLOAT_PARAM(i) (*(float *)&ScriptParams[i])
#define GET_VECTOR_PARAM(i) CVector(GET_FLOAT_PARAM(i), GET_FLOAT_PARAM((i) + 1), GET_FLOAT_PARAM((i) + 2))
#define SET_VECTOR_PARAM(i, v) \
	SET_FLOAT_PARAM(i, (v).x); \
	SET_FLOAT_PARAM((i) + 1, (v).y); \
	SET_FLOAT_PARAM((i) + 2, (v).z) // three statements: do{ }while(0) gives other code
#define READ_TEXT_LABEL(buf) \
	strncpy(buf, (const char *)&CTheScripts::ScriptSpace[m_nIp], \
		KEY_LENGTH_IN_SCRIPT) // a macro or the plain text in the original: an inline function gives other code
#define MAP_Z_LOW_LIMIT (-100.0f)
inline void
MakeLowerCase(char *str) // name ours; the loop stands in every command that reads a file name
{
	for (uint8 i = 0; i < KEY_LENGTH_IN_SCRIPT; i++) {
		if (str[i] >= 'A' && str[i] <= 'Z')
			str[i] += 'a' - 'A';
	}
}
extern int32 gScriptsFile; // 3cf0f0
