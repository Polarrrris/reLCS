// Member functions from the symbol table, return types as in Vice City (int32 where unknown)
#pragma once
#include "types.h"
struct CControllerState // 0x30, order from Clear (16eb50)
{
	int16 LeftStickX, LeftStickY, RightStickX, RightStickY; // 0x00
	int16 LeftShoulder1, LeftShoulder2, RightShoulder1, RightShoulder2; // 0x08
	int16 DPadUp, DPadDown, DPadLeft, DPadRight; // 0x10
	int16 LeftStickUp, LeftStickDown, LeftStickLeft,
		LeftStickRight; // 0x18 ok: 255 when the stick is nearly at its limit (CPad::Update), names ours
	int16 Start, Select; // 0x20
	int16 Square, Triangle, Cross, Circle; // 0x24
	int16 LeftShock, RightShock; // 0x2C
	void Clear();
};
class CPad {
public: // 0xBC
	int16 unk_00;
	CControllerState NewState; // 0x02 ok
	CControllerState OldState; // 0x32 ok
	int16 SteeringLeftRightBuffer[10]; // 0x62 ok
	int32 DrunkDrivingBufferUsed; // 0x78 ok
	uint16 Phase;   // 0x7C ok
	uint16 Mode;   // 0x7E ok
	int16 ShakeDur;   // 0x80
	uint16 DisablePlayerControls; // 0x82 ok
	uint8 unk_84;   // no leaving of vehicles while it is set
	uint8 ShakeFreq;  // 0x85 ok
	enum { HORNHISTORY_SIZE = 8 };
	uint8 bHornHistory[HORNHISTORY_SIZE];  // 0x86 ok
	uint8 iCurrHornHistory;  // 0x8E ok
	uint8 JustOutOfFrontend; // 0x8F ok
	uint8 bApplyBrakes;  // 0x90 ok (command 550)
	char CheatString[12];  // 0x91
	uint32 LastTimeTouched;  // 0xA0
	int32 AverageWeapon;  // 0xA4 ok
	int32 AverageEntries;  // 0xA8 ok
	int32 NoShakeBeforeThis; // 0xAC
	int32 unk_B0;
	float m_fLeftStickMultiplier, m_fRightStickMultiplier;  // 1.0 and 0.5 for pad 0 (Initialise); script command
																// SET_PAD_STICKS_MULTIPLIER, never read
	CPad() { Clear(true); }
	void StopShaking(int16 pad); // 0x170B90
	static bool bMapPadOneToPadTwo, bDebug; // 3d08e8, 3d08ec
	static bool bHasPlayerCheated, bDisplayNoControllerMessage, bObsoleteControllerMessage,
		bOldDisplayNoControllerMessage, bInvertLook4Pad;
	void SetDisablePlayerControls(uint8 who) { DisablePlayerControls |= who; }
	void SetEnablePlayerControls(uint8 who) { DisablePlayerControls &= ~who; }
	bool unk_172220(); // always false
	bool ForceCameraBehindPlayerJustDown(); // 172368, name ours
	bool ShiftTargetRightJustDown(); // 172338
	bool GetAnaloguePadUp();
	bool GetAnaloguePadDown();
	bool GetAnaloguePadLeft();
	bool GetAnaloguePadRight(); // 172910, 172960, 1729b8, 172a08
	bool GetStartJustDown() { return NewState.Start && !OldState.Start; } // CCredits::Render
	bool GetSelectJustDown() { return NewState.Select && !OldState.Select; } // ProcessSlowMode
	bool GetTriangleJustDown() { return NewState.Triangle && !OldState.Triangle; }
	bool GetCircleJustDown() { return NewState.Circle && !OldState.Circle; }
	bool GetCrossJustDown_() { return NewState.Cross && !OldState.Cross; }
	bool GetSquareJustDown() { return NewState.Square && !OldState.Square; }
	bool GetLeftShoulder1JustDown() { return NewState.LeftShoulder1 && !OldState.LeftShoulder1; }
	bool GetRightShoulder1JustDown() { return NewState.RightShoulder1 && !OldState.RightShoulder1; }
	bool GuiUp();  // 172650, name ours
	bool GetCross();
	bool GetTriangle();
	bool GetTriangleJustUp();
	bool GetCrossJustDown(); // 1726d0..172710, names ours
	bool DPadDownJustDown();
	bool DPadLeftJustDown();
	bool DPadLeftJustUp();
	bool DPadRightJustDown();
	bool DPadRightJustUp(); // 172b30..172c30
	bool CycleCameraModeJustDown(); // 171cd8, not in the tables
	bool GetLeftShockJustDown() { return NewState.RightShock && !OldState.RightShock; } // 0x30, so really the right one
	bool GetDPadRightJustDown() { return NewState.Cross && !OldState.Cross; } // 0x2A, so really the cross
	bool ArePlayerControlsDisabled() { return DisablePlayerControls != 0; }
	void StartShake(int16 dur, uint8 freq);
	void StartShake_Distance(int16 dur, uint8 freq, float x, float y, float z);
	static bool m_bSwapNippleAndDPad;
	static void Initialise();
	void Clear(bool);
	uint32 InputHowLongAgo();
	void SetDrunkInputDelay(int32);
	void AddToCheatString(char);
	static void UpdatePads();
	void Update(int16);
	static void FixPadsAfterSave();
	static void DoCheats();
	void DoCheats(int16);
	static void StopPadsShaking();
	void StartShake_Train(float x, float y); // 16ede0
	static CPad *GetPad(int32);
	int16 GetSteeringLeftRight();
	int16 GetSteeringUpDown();
	int16 GetCarGunUpDown();
	int16 GetCarGunLeftRight(bool);
	int16 GetPedWalkLeftRight();
	int16 GetAnalogueLeftRight();
	int16 GetPedWalkUpDown();
	int16 GetAnalogueUpDown();
	bool GetLookLeft();
	bool GetLookRight();
	bool GetLookBehindForCar();
	bool GetLookBehindForPed();
	bool GetHorn();
	bool HornJustDown();
	bool GetCarGunFired();
	bool CarGunJustDown();
	bool CarGunJustUp();
	int16 GetHandBrake();
	int16 GetBrake();
	bool GetLeftStickXJustDown()
	{
		bool down;
		if (!GetSwapNippleAndDPad())
			down = NewState.LeftStickX && !OldState.LeftStickX;
		else
			down = (NewState.DPadUp && !OldState.DPadUp) || (NewState.DPadDown && !OldState.DPadDown);
		return down;
	} // names not proven, inline in CPlayerPed::ProcessControl
	bool GetLeftStickYJustDown()
	{
		bool down;
		if (!GetSwapNippleAndDPad())
			down = NewState.LeftStickY && !OldState.LeftStickY;
		else
			down = (NewState.DPadLeft && !OldState.DPadLeft) || (NewState.DPadRight && !OldState.DPadRight);
		return down;
	}
	static bool GetSwapNippleAndDPad(); // 3300d0, name ours
	int16 GetAccelerate(); // 171b38, no name in the table
	int32 GetDPadUp();
	int32 GetDPadDown();
	int32 GetDPadLeft();
	int32 GetDPadRight(); // 172a70, 172a90, 172ab0, 172ad0; no names in the table
	bool JumpJustDown();
	bool GetExitVehicle();
	bool GetExitVehicleForScript();
	bool ExitVehicleJustDown();
	int32 GetWeapon();
	bool WeaponJustDown();
	bool CycleCameraModeUpJustDown();
	bool CycleCameraModeDownJustDown();
	bool ChangeStationUpJustDown();
	bool ChangeStationDownJustDown();
	bool CycleWeaponLeftJustDown();
	bool CycleWeaponRightJustDown();
	bool GetTarget();
	bool TargetJustDown();
	bool DuckJustDown();
	bool GetSprint();
	bool ForceCameraBehindPlayer();
	bool ShiftTargetLeftJustDown();
	int16 SniperModeLookLeftRight();
	int16 SniperModeLookUpDown();
	bool SniperZoomIn();
	bool SniperZoomOut();
	int16 LookAroundLeftRight(); // 172568, no name in the table
	int16 LookAroundUpDown();
	bool GuiSelect();
	bool GuiBack();
	bool GetSkipCutscene();
	bool GetOddJobTrigger();
	bool EnterFreeAim();
	void ResetAverageWeapon();
	int32 GetAverageWeapon();
	static void ResetCheats();
	bool DPadUpJustDown();
	int16 GetLeftStickX();
	int16 GetLeftStickY();
	static void PrintErrorMessage();
};
extern CPad Pads[2]; // 0x408C60, used directly in some places instead of CPad::GetPad
// libpad (names of the library functions by their arguments, see CPad::Update)
extern "C" {
int scePadRead(int port, int slot, unsigned char *rdata); // 360760
int scePadGetState(int port, int slot); // 3607d8
int scePadGetReqState(int port, int slot); // 360910
int scePadInfoAct(int port, int slot, int actno, int term); // 360970
int scePadInfoMode(int port, int slot, int term, int offs); // 360a90
int scePadSetMainMode(int port, int slot, int offs, int lock); // 360bc8
int scePadSetActDirect(int port, int slot, const unsigned char *data); // 360c80
int scePadSetActAlign(int port, int slot, const unsigned char *data); // 360d48
int scePadInfoPressMode(int port, int slot); // 360ed0
int scePadEnterPressMode(int port, int slot); // 360f50
}
