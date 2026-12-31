// Script5.cpp of the original: the checks "is somebody near a point, near something, in an area", and the static
// helpers of CTheScripts (collectives, clean-up, tables at the start of the script). See Script.cpp
#include "script.h"
#include "scriptcommands.h"
#include "world.h"
#include "pools.h"
#include "timer.h"
#include "camera.h"
#include "carctrl.h"
#include "population.h"
#include "playerinfo.h"
#include "collision.h"
#include "modelinfo.h"
#include "shadows.h"
#include "messages.h"
#include "pad.h"
#include "general.h"
#include "debug.h"

// The place that a check marks on the ground. The number of the marker is the address of the first parameter: of the
// variable, or of the text of the command
uintptr
CRunningScript::CollectLocateParameters(uint32 *pIp, bool b3D)
{
	CollectParameters(pIp, 1);
	uint32 id;
	if (CTheScripts::ScriptSpace[*pIp] < ARGUMENT_LOCAL)
		id = (uintptr)this + *pIp;
	else {
		uint32 ip = *pIp;
		id = (uint32)GetPointerToScriptVariable(&ip, 0);
	}
	if (b3D)
		CollectParameters(pIp, 7, &ScriptParams[1]);
	else
		CollectParameters(pIp, 5, &ScriptParams[1]);
	return id;
}

PC_ONLY(void ScriptAsks(bool mission, int32 command, float x, float y, float z, float dx,
	float dy);) // AutoPlay.cpp: places at which a mission waits for the player
void
CRunningScript::LocatePlayerCommand(int32 command, uint32 *pIp)
{
	bool b3D, result, decided = false;
	int32 debug;
	float dX, dY, dZ;
	CVector distance, point;
	switch (command) {
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_3D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_3D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	uintptr id = CollectLocateParameters(pIp, b3D);
	CPlayerInfo *pPlayerInfo = &CWorld::Players[ScriptParams[0]];
	switch (command) {
	case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_3D:
	case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_3D:
		if (!CTheScripts::IsPlayerStopped(pPlayerInfo)) {
			result = false;
			decided = true;
		}
		break;
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_2D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_2D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_2D:
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_3D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_3D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_3D:
	default: break;
	}
	point.x = GET_FLOAT_PARAM(1);
	point.y = GET_FLOAT_PARAM(2);
	if (b3D) {
		point.z = GET_FLOAT_PARAM(3);
		dX = GET_FLOAT_PARAM(4);
		dY = GET_FLOAT_PARAM(5);
		dZ = GET_FLOAT_PARAM(6);
		debug = ScriptParams[7];
	} else {
		point.z = MAP_Z_LOW_LIMIT;
		dX = GET_FLOAT_PARAM(3);
		dY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	PC_ONLY(ScriptAsks(m_bIsMissionScript, command, point.x, point.y, point.z, dX, dY);)
	distance = pPlayerInfo->GetPos() - point;
	if (!decided) {
		result = false;
		bool in_area = Abs(distance.x) < dX && Abs(distance.y) < dY && (!b3D || Abs(distance.z) < dZ);
		if (in_area) {
			switch (command) {
			case COMMAND_LOCATE_PLAYER_ANY_MEANS_2D:
			case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_2D:
			case COMMAND_LOCATE_PLAYER_ANY_MEANS_3D:
			case COMMAND_LOCATE_STOPPED_PLAYER_ANY_MEANS_3D: result = true; break;
			case COMMAND_LOCATE_PLAYER_ON_FOOT_2D:
			case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_2D:
			case COMMAND_LOCATE_PLAYER_ON_FOOT_3D:
			case COMMAND_LOCATE_STOPPED_PLAYER_ON_FOOT_3D: result = !pPlayerInfo->m_pPed->bInVehicle; break;
			case COMMAND_LOCATE_PLAYER_IN_CAR_2D:
			case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_2D:
			case COMMAND_LOCATE_PLAYER_IN_CAR_3D:
			case COMMAND_LOCATE_STOPPED_PLAYER_IN_CAR_3D: result = pPlayerInfo->m_pPed->bInVehicle; break;
			default: break;
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug && Abs(distance.x) < 80.0f && Abs(distance.y) < 80.0f) // not when the player is far away
		CTheScripts::HighlightImportantArea(id, point.x - dX, point.y - dY, point.x + dX, point.y + dY, point.z);
}

void
CRunningScript::LocatePlayerCharCommand(int32 command, uint32 *pIp)
{
	CVector pos, target;
	bool b3D, result;
	int32 debug;
	float dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_3D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_3D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	if (b3D)
		CollectParameters(pIp, 6);
	else
		CollectParameters(pIp, 5);
	CPlayerInfo *pPlayerInfo = &CWorld::Players[ScriptParams[0]];
	CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	if (pTarget == nil) {
		UpdateCompareFlag(false);
		return;
	}
	pos = pPlayerInfo->GetPos();
	if (pTarget->bInVehicle && pTarget->m_pMyVehicle)
		target = pTarget->m_pMyVehicle->GetPosition();
	else
		target = pTarget->GetPosition();
	dX = GET_FLOAT_PARAM(2);
	dY = GET_FLOAT_PARAM(3);
	if (b3D) {
		dZ = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	} else
		debug = ScriptParams[4];
	result = false;
	bool in_area;
	if (b3D)
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
			pos.y <= target.y + dY && target.z - dZ <= pos.z && pos.z <= target.z + dZ;
	else
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y && pos.y <= target.y + dY;
	if (in_area) {
		switch (command) {
		case COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_2D:
		case COMMAND_LOCATE_PLAYER_ANY_MEANS_CHAR_3D: result = true; break;
		case COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_2D:
		case COMMAND_LOCATE_PLAYER_ON_FOOT_CHAR_3D: result = !pPlayerInfo->m_pPed->bInVehicle; break;
		case COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_2D:
		case COMMAND_LOCATE_PLAYER_IN_CAR_CHAR_3D: result = pPlayerInfo->m_pPed->bInVehicle; break;
		default: break;
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea((uintptr)this + (uintptr)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, target.z);
		else
			CTheScripts::HighlightImportantArea((uintptr)this + (uintptr)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dX, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::LocatePlayerCarCommand(int32 command, uint32 *pIp)
{
	CVector pos, target;
	bool b3D, result;
	int32 debug;
	float dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_3D:
	case COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_3D:
	case COMMAND_LOCATE_PLAYER_IN_CAR_CAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	if (b3D)
		CollectParameters(pIp, 6);
	else
		CollectParameters(pIp, 5);
	CPlayerInfo *pPlayerInfo = &CWorld::Players[ScriptParams[0]];
	CVehicle *pTarget = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	pos = pPlayerInfo->GetPos();
	target = pTarget->GetPosition();
	dX = GET_FLOAT_PARAM(2);
	dY = GET_FLOAT_PARAM(3);
	if (b3D) {
		dZ = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	} else
		debug = ScriptParams[4];
	result = false;
	bool in_area;
	if (b3D)
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
			pos.y <= target.y + dY && target.z - dZ <= pos.z && pos.z <= target.z + dZ;
	else
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y && pos.y <= target.y + dY;
	if (in_area) {
		switch (command) {
		case COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_2D:
		case COMMAND_LOCATE_PLAYER_ANY_MEANS_CAR_3D: result = true; break;
		case COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_2D:
		case COMMAND_LOCATE_PLAYER_ON_FOOT_CAR_3D: result = !pPlayerInfo->m_pPed->bInVehicle; break;
		case COMMAND_LOCATE_PLAYER_IN_CAR_CAR_2D:
		case COMMAND_LOCATE_PLAYER_IN_CAR_CAR_3D: result = pPlayerInfo->m_pPed->bInVehicle; break;
		default: break;
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea((uintptr)this + (uintptr)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, target.z);
		else
			CTheScripts::HighlightImportantArea((uintptr)this + (uintptr)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::LocateCharCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result, decided = false;
	int32 debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	uintptr id = CollectLocateParameters(pIp, b3D);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed == nil)
		return;
	if (pPed->bInVehicle && pPed->m_pMyVehicle)
		pos = pPed->m_pMyVehicle->GetPosition();
	else
		pos = pPed->GetPosition();
	switch (command) {
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D:
		if (!CTheScripts::IsPedStopped(pPed)) {
			result = false;
			decided = true;
		}
		break;
	case COMMAND_LOCATE_CHAR_ANY_MEANS_2D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_2D:
	case COMMAND_LOCATE_CHAR_IN_CAR_2D:
	case COMMAND_LOCATE_CHAR_ANY_MEANS_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_3D:
	default: break;
	}
	X = GET_FLOAT_PARAM(1);
	Y = GET_FLOAT_PARAM(2);
	if (b3D) {
		Z = GET_FLOAT_PARAM(3);
		dX = GET_FLOAT_PARAM(4);
		dY = GET_FLOAT_PARAM(5);
		dZ = GET_FLOAT_PARAM(6);
		debug = ScriptParams[7];
	} else {
		dX = GET_FLOAT_PARAM(3);
		dY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	if (!decided) {
		result = false;
		bool in_area;
		if (b3D)
			in_area = X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY && Z - dZ <= pos.z &&
				pos.z <= Z + dZ;
		else
			in_area = X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY;
		if (in_area) {
			switch (command) {
			case COMMAND_LOCATE_CHAR_ANY_MEANS_2D:
			case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_2D:
			case COMMAND_LOCATE_CHAR_ANY_MEANS_3D:
			case COMMAND_LOCATE_STOPPED_CHAR_ANY_MEANS_3D: result = true; break;
			case COMMAND_LOCATE_CHAR_ON_FOOT_2D:
			case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_2D:
			case COMMAND_LOCATE_CHAR_ON_FOOT_3D:
			case COMMAND_LOCATE_STOPPED_CHAR_ON_FOOT_3D: result = !pPed->bInVehicle; break;
			case COMMAND_LOCATE_CHAR_IN_CAR_2D:
			case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_2D:
			case COMMAND_LOCATE_CHAR_IN_CAR_3D:
			case COMMAND_LOCATE_STOPPED_CHAR_IN_CAR_3D: result = pPed->bInVehicle; break;
			default: break;
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, Z);
		else
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::LocateCharCharCommand(int32 command, uint32 *pIp)
{
	CVector pos, target;
	bool b3D, result;
	int32 debug;
	float dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	if (b3D)
		CollectParameters(pIp, 6);
	else
		CollectParameters(pIp, 5);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	if (pPed->bInVehicle && pPed->m_pMyVehicle)
		pos = pPed->m_pMyVehicle->GetPosition();
	else
		pos = pPed->GetPosition();
	if (pTarget->bInVehicle && pTarget->m_pMyVehicle)
		target = pTarget->m_pMyVehicle->GetPosition();
	else
		target = pTarget->GetPosition();
	dX = GET_FLOAT_PARAM(2);
	dY = GET_FLOAT_PARAM(3);
	if (b3D) {
		dZ = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	} else
		debug = ScriptParams[4];
	result = false;
	bool in_area;
	if (b3D)
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
			pos.y <= target.y + dY && target.z - dZ <= pos.z && pos.z <= target.z + dZ;
	else
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y && pos.y <= target.y + dY;
	if (in_area) {
		switch (command) {
		case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_2D:
		case COMMAND_LOCATE_CHAR_ANY_MEANS_CHAR_3D: result = true; break;
		case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_2D:
		case COMMAND_LOCATE_CHAR_ON_FOOT_CHAR_3D: result = !pPed->bInVehicle; break;
		case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_2D:
		case COMMAND_LOCATE_CHAR_IN_CAR_CHAR_3D: result = pPed->bInVehicle; break;
		default: break;
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea((uintptr)this + (uintptr)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, target.z);
		else
			CTheScripts::HighlightImportantArea((uintptr)this + (uintptr)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::LocateCharCarCommand(int32 command, uint32 *pIp)
{
	CVector pos, target;
	bool b3D, result;
	int32 debug;
	float dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_CAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	if (b3D)
		CollectParameters(pIp, 6);
	else
		CollectParameters(pIp, 5);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CVehicle *pTarget = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	if (pPed->bInVehicle && pPed->m_pMyVehicle)
		pos = pPed->m_pMyVehicle->GetPosition();
	else
		pos = pPed->GetPosition();
	target = pTarget->GetPosition();
	dX = GET_FLOAT_PARAM(2);
	dY = GET_FLOAT_PARAM(3);
	if (b3D) {
		dZ = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	} else
		debug = ScriptParams[4];
	result = false;
	bool in_area;
	if (b3D)
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
			pos.y <= target.y + dY && target.z - dZ <= pos.z && pos.z <= target.z + dZ;
	else
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y && pos.y <= target.y + dY;
	if (in_area) {
		switch (command) {
		case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_2D:
		case COMMAND_LOCATE_CHAR_ANY_MEANS_CAR_3D: result = true; break;
		case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_2D:
		case COMMAND_LOCATE_CHAR_ON_FOOT_CAR_3D: result = !pPed->bInVehicle; break;
		case COMMAND_LOCATE_CHAR_IN_CAR_CAR_2D:
		case COMMAND_LOCATE_CHAR_IN_CAR_CAR_3D: result = pPed->bInVehicle; break;
		default: break;
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea((uintptr)this + (uintptr)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, target.z);
		else
			CTheScripts::HighlightImportantArea((uintptr)this + (uintptr)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::LocateCharObjectCommand(int32 command, uint32 *pIp)
{
	CVector pos, target;
	bool b3D, result;
	int32 debug;
	float dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_3D:
	case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_3D:
	case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_3D: b3D = true; break;
	default: b3D = false; break;
	}
	if (b3D)
		CollectParameters(pIp, 6);
	else
		CollectParameters(pIp, 5);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	CObject *pTarget = CPools::GetObjectPool()->GetAt(ScriptParams[1]);
	if (pPed->bInVehicle && pPed->m_pMyVehicle)
		pos = pPed->m_pMyVehicle->GetPosition();
	else
		pos = pPed->GetPosition();
	target = pTarget->GetPosition();
	dX = GET_FLOAT_PARAM(2);
	dY = GET_FLOAT_PARAM(3);
	if (b3D) {
		dZ = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	} else
		debug = ScriptParams[4];
	result = false;
	bool in_area;
	if (b3D)
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
			pos.y <= target.y + dY && target.z - dZ <= pos.z && pos.z <= target.z + dZ;
	else
		in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y && pos.y <= target.y + dY;
	if (in_area) {
		switch (command) {
		case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_2D:
		case COMMAND_LOCATE_CHAR_ANY_MEANS_OBJECT_3D: result = true; break;
		case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_2D:
		case COMMAND_LOCATE_CHAR_ON_FOOT_OBJECT_3D: result = !pPed->bInVehicle; break;
		case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_2D:
		case COMMAND_LOCATE_CHAR_IN_CAR_OBJECT_3D: result = pPed->bInVehicle; break;
		default: break;
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea((uintptr)this + (uintptr)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, target.z);
		else
			CTheScripts::HighlightImportantArea((uintptr)this + (uintptr)pTarget + m_nIp, target.x - dX, target.y - dY,
				target.x + dX, target.y + dY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::LocateCarCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result, decided = false;
	int32 debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_CAR_3D:
	case COMMAND_LOCATE_STOPPED_CAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	uintptr id = CollectLocateParameters(pIp, b3D);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	switch (command) {
	case COMMAND_LOCATE_STOPPED_CAR_2D:
	case COMMAND_LOCATE_STOPPED_CAR_3D:
		if (!CTheScripts::IsVehicleStopped(pVehicle)) {
			result = false;
			decided = true;
		}
		break;
	case COMMAND_LOCATE_CAR_2D:
	case COMMAND_LOCATE_CAR_3D:
	default: break;
	}
	X = GET_FLOAT_PARAM(1);
	Y = GET_FLOAT_PARAM(2);
	if (b3D) {
		Z = GET_FLOAT_PARAM(3);
		dX = GET_FLOAT_PARAM(4);
		dY = GET_FLOAT_PARAM(5);
		dZ = GET_FLOAT_PARAM(6);
		debug = ScriptParams[7];
	} else {
		dX = GET_FLOAT_PARAM(3);
		dY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	PC_ONLY(
		if (pVehicle == FindPlayerVehicle()) ScriptAsks(m_bIsMissionScript, command, X, Y, b3D ? Z : -100.0f, dX, dY);)
	if (!decided) {
		pos = pVehicle->GetPosition();
		result = false;
		if (b3D) {
			if (X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY && Z - dZ <= pos.z &&
				pos.z <= Z + dZ)
				result = true;
		} else {
			if (X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY)
				result = true;
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, Z);
		else
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::LocateObjectCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result;
	int32 debug;
	float X, Y, Z, dX, dY, dZ;
	b3D = command == COMMAND_LOCATE_OBJECT_3D;
	uintptr id = CollectLocateParameters(pIp, b3D);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	X = GET_FLOAT_PARAM(1);
	Y = GET_FLOAT_PARAM(2);
	if (b3D) {
		Z = GET_FLOAT_PARAM(3);
		dX = GET_FLOAT_PARAM(4);
		dY = GET_FLOAT_PARAM(5);
		dZ = GET_FLOAT_PARAM(6);
		debug = ScriptParams[7];
	} else {
		dX = GET_FLOAT_PARAM(3);
		dY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	pos = pObject->GetPosition();
	result = false;
	if (b3D) {
		if (X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY && Z - dZ <= pos.z &&
			pos.z <= Z + dZ)
			result = true;
	} else {
		if (X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY)
			result = true;
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, Z);
		else
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::PlayerInAreaCheckCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result, decided = false;
	int32 debug;
	float infX, infY, infZ, supX, supY, supZ;
	switch (command) {
	case COMMAND_IS_PLAYER_IN_AREA_3D:
	case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	uintptr id = CollectLocateParameters(pIp, b3D);
	CPlayerInfo *pPlayerInfo = &CWorld::Players[ScriptParams[0]];
	switch (command) {
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_3D:
		if (!CTheScripts::IsPlayerStopped(pPlayerInfo)) {
			result = false;
			decided = true;
		}
		break;
	case COMMAND_IS_PLAYER_IN_AREA_2D:
	case COMMAND_IS_PLAYER_IN_AREA_3D:
	case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_3D:
	default: break;
	}
	infX = GET_FLOAT_PARAM(1);
	infY = GET_FLOAT_PARAM(2);
	if (b3D) {
		infZ = GET_FLOAT_PARAM(3);
		supX = GET_FLOAT_PARAM(4);
		supY = GET_FLOAT_PARAM(5);
		supZ = GET_FLOAT_PARAM(6);
		if (infZ > supZ) {
			float tmp = infZ;
			infZ = supZ;
			supZ = tmp;
		}
		debug = ScriptParams[7];
	} else {
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	if (infX > supX) {
		float tmp = infX;
		infX = supX;
		supX = tmp;
	}
	if (infY > supY) {
		float tmp = infY;
		infY = supY;
		supY = tmp;
	}
	PC_ONLY(ScriptAsks(m_bIsMissionScript, command, (infX + supX) * 0.5f, (infY + supY) * 0.5f, b3D ? infZ : -100.0f,
		(supX - infX) * 0.5f, (supY - infY) * 0.5f);)
	if (!decided) {
		pos = pPlayerInfo->GetPos();
		result = false;
		bool in_area;
		if (b3D)
			in_area =
				infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY && infZ <= pos.z && pos.z <= supZ;
		else
			in_area = infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY;
		if (in_area) {
			switch (command) {
			case COMMAND_IS_PLAYER_IN_AREA_2D:
			case COMMAND_IS_PLAYER_IN_AREA_3D:
			case COMMAND_IS_PLAYER_STOPPED_IN_AREA_2D:
			case COMMAND_IS_PLAYER_STOPPED_IN_AREA_3D: result = true; break;
			case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_2D:
			case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_2D:
			case COMMAND_IS_PLAYER_IN_AREA_ON_FOOT_3D:
			case COMMAND_IS_PLAYER_STOPPED_IN_AREA_ON_FOOT_3D: result = !pPlayerInfo->m_pPed->bInVehicle; break;
			case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_2D:
			case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_2D:
			case COMMAND_IS_PLAYER_IN_AREA_IN_CAR_3D:
			case COMMAND_IS_PLAYER_STOPPED_IN_AREA_IN_CAR_3D: result = pPlayerInfo->m_pPed->bInVehicle; break;
			default: break;
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(id, infX, infY, supX, supY, (infZ + supZ) * 0.5f);
		else
			CTheScripts::HighlightImportantArea(id, infX, infY, supX, supY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::PlayerInAngledAreaCheckCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result, decided = false;
	int32 debug;
	float infX, infY, infZ, supX, supY, supZ, dSide;
	CVector2D side1, side2, diff;
	switch (command) {
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	if (b3D)
		CollectParameters(pIp, 9);
	else
		CollectParameters(pIp, 7);
	CPlayerInfo *pPlayerInfo = &CWorld::Players[ScriptParams[0]];
	switch (command) {
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_3D:
		if (!CTheScripts::IsPlayerStopped(pPlayerInfo)) {
			result = false;
			decided = true;
		}
		break;
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_2D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_2D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_2D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_3D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_3D:
	case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_3D:
	default: break;
	}
	infX = GET_FLOAT_PARAM(1);
	infY = GET_FLOAT_PARAM(2);
	if (b3D) {
		infZ = GET_FLOAT_PARAM(3);
		supX = GET_FLOAT_PARAM(4);
		supY = GET_FLOAT_PARAM(5);
		supZ = GET_FLOAT_PARAM(6);
		if (infZ > supZ) {
			float tmp = infZ;
			infZ = supZ;
			supZ = tmp;
		}
		dSide = GET_FLOAT_PARAM(7);
		debug = ScriptParams[8];
	} else {
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		dSide = GET_FLOAT_PARAM(5);
		debug = ScriptParams[6];
	}
	// the area: a line from inf to sup and the distance dSide to one side of it
	float angle = atan2f(supX - infX, infY - supY) + HALFPI;
	float rotatedSupX = dSide * sinf(angle) + supX;
	float rotatedSupY = dSide * -cosf(angle) + supY;
	float rotatedInfX = dSide * sinf(angle) + infX;
	float rotatedInfY = dSide * -cosf(angle) + infY;
	side1 = CVector2D(supX - infX, supY - infY);
	float side1Length = side1.Magnitude();
	side2 = CVector2D(rotatedInfX - infX, rotatedInfY - infY);
	float side2Length = side2.Magnitude();
	if (!decided) {
		pos = pPlayerInfo->GetPos();
		result = false;
		diff = CVector2D(pos.x - infX, pos.y - infY);
		side1.Normalise();
		float dot = DotProduct2D(diff, side1);
		bool in_area = false;
		if (dot >= 0.0f && dot <= side1Length) {
			side2.Normalise();
			dot = DotProduct2D(diff, side2);
			if (dot >= 0.0f && dot <= side2Length) {
				if (b3D) {
					if (infZ <= pos.z && pos.z <= supZ)
						in_area = true;
				} else
					in_area = true;
			}
		}
		if (in_area) {
			switch (command) {
			case COMMAND_IS_PLAYER_IN_ANGLED_AREA_2D:
			case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_2D:
			case COMMAND_IS_PLAYER_IN_ANGLED_AREA_3D:
			case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_3D: result = true; break;
			case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_2D:
			case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_2D:
			case COMMAND_IS_PLAYER_IN_ANGLED_AREA_ON_FOOT_3D:
			case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_ON_FOOT_3D: result = !pPlayerInfo->m_pPed->bInVehicle; break;
			case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_2D:
			case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_2D:
			case COMMAND_IS_PLAYER_IN_ANGLED_AREA_IN_CAR_3D:
			case COMMAND_IS_PLAYER_STOPPED_IN_ANGLED_AREA_IN_CAR_3D: result = pPlayerInfo->m_pPed->bInVehicle; break;
			default: break;
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantAngledArea((uintptr)this + m_nIp, infX, infY, supX, supY, rotatedSupX,
				rotatedSupY, rotatedInfX, rotatedInfY, (infZ + supZ) * 0.5f);
		else
			CTheScripts::HighlightImportantAngledArea((uintptr)this + m_nIp, infX, infY, supX, supY, rotatedSupX,
				rotatedSupY, rotatedInfX, rotatedInfY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::CharInAreaCheckCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result, decided = false;
	int32 debug;
	float infX, infY, infZ, supX, supY, supZ;
	switch (command) {
	case COMMAND_IS_CHAR_IN_AREA_3D:
	case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_IN_AREA_IN_CAR_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D: b3D = true; break;
	default: b3D = false; break;
	}
	uintptr id = CollectLocateParameters(pIp, b3D);
	CPed *pPed = CPools::GetPedPool()->GetAt(ScriptParams[0]);
	if (pPed->bInVehicle && pPed->m_pMyVehicle)
		pos = pPed->m_pMyVehicle->GetPosition();
	else
		pos = pPed->GetPosition();
	switch (command) {
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D:
		if (!CTheScripts::IsPedStopped(pPed)) {
			result = false;
			decided = true;
		}
		break;
	case COMMAND_IS_CHAR_IN_AREA_2D:
	case COMMAND_IS_CHAR_IN_AREA_3D:
	case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_CHAR_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_3D:
	case COMMAND_IS_CHAR_IN_AREA_IN_CAR_3D:
	default: break;
	}
	infX = GET_FLOAT_PARAM(1);
	infY = GET_FLOAT_PARAM(2);
	if (b3D) {
		infZ = GET_FLOAT_PARAM(3);
		supX = GET_FLOAT_PARAM(4);
		supY = GET_FLOAT_PARAM(5);
		supZ = GET_FLOAT_PARAM(6);
		if (infZ > supZ) {
			float tmp = infZ;
			infZ = supZ;
			supZ = tmp;
		}
		debug = ScriptParams[7];
	} else {
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	if (infX > supX) {
		float tmp = infX;
		infX = supX;
		supX = tmp;
	}
	if (infY > supY) {
		float tmp = infY;
		infY = supY;
		supY = tmp;
	}
	if (!decided) {
		result = false;
		bool in_area;
		if (b3D)
			in_area =
				infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY && infZ <= pos.z && pos.z <= supZ;
		else
			in_area = infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY;
		if (in_area) {
			switch (command) {
			case COMMAND_IS_CHAR_IN_AREA_2D:
			case COMMAND_IS_CHAR_IN_AREA_3D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_2D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_3D: result = true; break;
			case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_2D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_2D:
			case COMMAND_IS_CHAR_IN_AREA_ON_FOOT_3D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_ON_FOOT_3D: result = !pPed->bInVehicle; break;
			case COMMAND_IS_CHAR_IN_AREA_IN_CAR_2D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_2D:
			case COMMAND_IS_CHAR_IN_AREA_IN_CAR_3D:
			case COMMAND_IS_CHAR_STOPPED_IN_AREA_IN_CAR_3D: result = pPed->bInVehicle; break;
			default: break;
			}
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(id, infX, infY, supX, supY, (infZ + supZ) * 0.5f);
		else
			CTheScripts::HighlightImportantArea(id, infX, infY, supX, supY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::CarInAreaCheckCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result, decided = false;
	int32 debug;
	float infX, infY, infZ, supX, supY, supZ;
	switch (command) {
	case COMMAND_IS_CAR_IN_AREA_3D:
	case COMMAND_IS_CAR_STOPPED_IN_AREA_3D: b3D = true; break;
	default: b3D = false; break;
	}
	uintptr id = CollectLocateParameters(pIp, b3D);
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(ScriptParams[0]);
	switch (command) {
	case COMMAND_IS_CAR_STOPPED_IN_AREA_2D:
	case COMMAND_IS_CAR_STOPPED_IN_AREA_3D:
		if (!CTheScripts::IsVehicleStopped(pVehicle)) {
			result = false;
			decided = true;
		}
		break;
	case COMMAND_IS_CAR_IN_AREA_2D:
	case COMMAND_IS_CAR_IN_AREA_3D:
	default: break;
	}
	infX = GET_FLOAT_PARAM(1);
	infY = GET_FLOAT_PARAM(2);
	if (b3D) {
		infZ = GET_FLOAT_PARAM(3);
		supX = GET_FLOAT_PARAM(4);
		supY = GET_FLOAT_PARAM(5);
		supZ = GET_FLOAT_PARAM(6);
		if (infZ > supZ) {
			float tmp = infZ;
			infZ = supZ;
			supZ = tmp;
		}
		debug = ScriptParams[7];
	} else {
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	if (infX > supX) {
		float tmp = infX;
		infX = supX;
		supX = tmp;
	}
	if (infY > supY) {
		float tmp = infY;
		infY = supY;
		supY = tmp;
	}
	if (!decided) {
		pos = pVehicle->GetPosition();
		result = false;
		if (b3D) {
			if (infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY && infZ <= pos.z && pos.z <= supZ)
				result = true;
		} else {
			if (infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY)
				result = true;
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(id, infX, infY, supX, supY, (infZ + supZ) * 0.5f);
		else
			CTheScripts::HighlightImportantArea(id, infX, infY, supX, supY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::ObjectInAreaCheckCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result;
	int32 debug;
	float infX, infY, infZ, supX, supY, supZ;
	b3D = command == COMMAND_IS_OBJECT_IN_AREA_3D;
	uintptr id = CollectLocateParameters(pIp, b3D);
	CObject *pObject = CPools::GetObjectPool()->GetAt(ScriptParams[0]);
	infX = GET_FLOAT_PARAM(1);
	infY = GET_FLOAT_PARAM(2);
	if (b3D) {
		infZ = GET_FLOAT_PARAM(3);
		supX = GET_FLOAT_PARAM(4);
		supY = GET_FLOAT_PARAM(5);
		supZ = GET_FLOAT_PARAM(6);
		if (infZ > supZ) {
			float tmp = infZ;
			infZ = supZ;
			supZ = tmp;
		}
		debug = ScriptParams[7];
	} else {
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	if (infX > supX) {
		float tmp = infX;
		infX = supX;
		supX = tmp;
	}
	if (infY > supY) {
		float tmp = infY;
		infY = supY;
		supY = tmp;
	}
	pos = pObject->GetPosition();
	result = false;
	if (b3D) {
		if (infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY && infZ <= pos.z && pos.z <= supZ)
			result = true;
	} else {
		if (infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY)
			result = true;
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(id, infX, infY, supX, supY, (infZ + supZ) * 0.5f);
		else
			CTheScripts::HighlightImportantArea(id, infX, infY, supX, supY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::DoDeatharrestCheck()
{
	if (!m_bDeatharrestEnabled || CTheScripts::OnAMissionFlag == 0 ||
		*(int32 *)&CTheScripts::ScriptSpace[CTheScripts::OnAMissionFlag] != 1)
		return;
	if (!CWorld::Players[CWorld::PlayerInFocus].IsRestartingAfterDeath() &&
		!CWorld::Players[CWorld::PlayerInFocus].IsRestartingAfterArrest())
		return;
	while (m_nStackPointer > 1)
		--m_nStackPointer;
	ReturnFromGosubOrFunction();
	m_nLocalsPointer = 0;
	CMessages::ClearSmallMessagesOnly();
	*(int32 *)&CTheScripts::ScriptSpace[CTheScripts::OnAMissionFlag] = 0;
	m_bDeatharrestExecuted = true;
	m_nWakeTime = 0;
}

int16
CRunningScript::GetPadState(uint16 pad, uint16 button)
{
	CPad *pPad = CPad::GetPad(pad);
	switch (button) {
	case 0: return pPad->GetLeftStickX();
	case 1: return pPad->GetLeftStickY();
	case 2: return pPad->NewState.RightStickX;
	case 3: return pPad->NewState.RightStickY;
	case 4: return pPad->NewState.LeftShoulder1;
	case 5: return pPad->NewState.LeftShoulder2;
	case 6: return pPad->NewState.RightShoulder1;
	case 7: return pPad->NewState.RightShoulder2;
	case 8: return pPad->GetDPadUp();
	case 9: return pPad->GetDPadDown();
	case 10: return pPad->GetDPadLeft();
	case 11: return pPad->GetDPadRight();
	case 12: return pPad->NewState.Start;
	case 13: return pPad->NewState.Select;
	case 14: return pPad->NewState.Square;
	case 15: return pPad->NewState.Triangle;
	case 16: return pPad->NewState.Cross;
	case 17: return pPad->NewState.Circle;
	case 18: return pPad->NewState.LeftShock;
	case 19: return pPad->NewState.RightShock;
	default: break;
	}
	return 0;
}

bool
CRunningScript::CheckDamagedWeaponType(int32 actual, int32 type)
{
	if (actual == -1)
		return false;
	if (type == WEAPONTYPE_ANYMELEE) {
		if (actual >= WEAPONTYPE_UNARMED) {
			if (actual <= WEAPONTYPE_CHAINSAW)
				return true;
			if (actual < WEAPONTYPE_ANYMELEE)
				return false;
		}
	} else if (type == WEAPONTYPE_ANYWEAPON) {
		switch (actual) {
		case WEAPONTYPE_UNARMED:
		case WEAPONTYPE_BRASSKNUCKLE:
		case WEAPONTYPE_SCREWDRIVER:
		case WEAPONTYPE_GOLFCLUB:
		case WEAPONTYPE_NIGHTSTICK:
		case WEAPONTYPE_KNIFE:
		case WEAPONTYPE_BASEBALLBAT:
		case WEAPONTYPE_HAMMER:
		case WEAPONTYPE_CLEAVER:
		case WEAPONTYPE_MACHETE:
		case WEAPONTYPE_KATANA:
		case WEAPONTYPE_CHAINSAW:
		case WEAPONTYPE_GRENADE:
		case WEAPONTYPE_DETONATOR_GRENADE:
		case WEAPONTYPE_TEARGAS:
		case WEAPONTYPE_MOLOTOV:
		case WEAPONTYPE_ROCKET:
		case WEAPONTYPE_COLT45:
		case WEAPONTYPE_PYTHON:
		case WEAPONTYPE_SHOTGUN:
		case WEAPONTYPE_SPAS12_SHOTGUN:
		case WEAPONTYPE_STUBBY_SHOTGUN:
		case WEAPONTYPE_TEC9:
		case WEAPONTYPE_UZI:
		case WEAPONTYPE_SILENCED_INGRAM:
		case WEAPONTYPE_MP5:
		case WEAPONTYPE_M4:
		case WEAPONTYPE_RUGER:
		case WEAPONTYPE_SNIPERRIFLE:
		case WEAPONTYPE_LASERSCOPE:
		case WEAPONTYPE_ROCKETLAUNCHER:
		case WEAPONTYPE_FLAMETHROWER:
		case WEAPONTYPE_M60:
		case WEAPONTYPE_MINIGUN:
		case WEAPONTYPE_DETONATOR:
		case WEAPONTYPE_HELICANNON:
		case WEAPONTYPE_CAMERA:
		case WEAPONTYPE_EXPLOSION:
		case WEAPONTYPE_UZI_DRIVEBY: return true;
		case WEAPONTYPE_HEALTH:
		case WEAPONTYPE_ARMOUR:
		case WEAPONTYPE_RAMMEDBYCAR:
		case WEAPONTYPE_RUNOVERBYCAR:
		case WEAPONTYPE_DROWNING:
		case WEAPONTYPE_FALL:
		case WEAPONTYPE_UNIDENTIFIED: return false;
		}
	}
	return false;
}

void
CRunningScript::LocateCollectiveCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result, decided = false;
	int32 debug;
	float X, Y, Z, dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_COLL_ANY_MEANS_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_2D:
	case COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D:
	case COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D:
	case COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D: b3D = false; break;
	default: b3D = true; break;
	}
	uintptr id = CollectLocateParameters(pIp, b3D);
#ifndef LCS_PC
	X = *(float *)ScriptParams[1]; // the & is missing in the original
	Y = *(float *)ScriptParams[2];
#else
	X = GET_FLOAT_PARAM(1); //! @bug the & is missing: reads from address 0 and up, which only the PS2 has
	Y = GET_FLOAT_PARAM(2);
#endif
	if (b3D) {
		Z = GET_FLOAT_PARAM(3);
		dX = GET_FLOAT_PARAM(4);
		dY = GET_FLOAT_PARAM(5);
		dZ = GET_FLOAT_PARAM(6);
		debug = ScriptParams[7];
	} else {
		dX = GET_FLOAT_PARAM(3);
		dY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	result = true;
	for (uint16 i = 0; i < MAX_NUM_COLLECTIVES && result; i++) {
		if (CTheScripts::CollectiveArray[i].colIndex != ScriptParams[0])
			continue;
		CPed *pPed = CPools::GetPedPool()->GetAt(CTheScripts::CollectiveArray[i].pedIndex);
		if (pPed) {
			if (pPed->bInVehicle)
				pos = pPed->m_pMyVehicle->GetPosition();
			else
				pos = pPed->GetPosition();
			switch (command) {
			case COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D:
			case COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D:
			case COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D:
				if (!CTheScripts::IsPedStopped(pPed)) {
					result = false;
					decided = true;
				}
				break;
			case COMMAND_LOCATE_COLL_ANY_MEANS_2D:
			case COMMAND_LOCATE_COLL_ON_FOOT_2D:
			case COMMAND_LOCATE_COLL_IN_CAR_2D:
			default: break;
			}
			if (decided)
				continue;
			bool in_area;
			if (b3D)
				in_area = X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY && Z - dZ <= pos.z &&
					pos.z <= Z + dZ;
			else
				in_area = X - dX <= pos.x && pos.x <= X + dX && Y - dY <= pos.y && pos.y <= Y + dY;
			bool success = false;
			if (in_area) {
				switch (command) {
				case COMMAND_LOCATE_COLL_ANY_MEANS_2D:
				case COMMAND_LOCATE_STOPPED_COLL_ANY_MEANS_2D: success = true; break;
				case COMMAND_LOCATE_COLL_ON_FOOT_2D:
				case COMMAND_LOCATE_STOPPED_COLL_ON_FOOT_2D: success = !pPed->bInVehicle; break;
				case COMMAND_LOCATE_COLL_IN_CAR_2D:
				case COMMAND_LOCATE_STOPPED_COLL_IN_CAR_2D: success = pPed->bInVehicle; break;
				default: break;
				}
			}
			if (!success)
				result = false;
		} else {
			CTheScripts::CollectiveArray[i].colIndex = -1;
			CTheScripts::CollectiveArray[i].pedIndex = 0;
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, Z);
		else
			CTheScripts::HighlightImportantArea(id, X - dX, Y - dY, X + dX, Y + dY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::LocateCollectiveCharCommand(int32 command, uint32 *pIp)
{
	CVector pos, target;
	bool b3D, result;
	int32 debug;
	float dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_COLL_ANY_MEANS_CHAR_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_CHAR_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_CHAR_2D: b3D = false; break;
	default: b3D = true; break;
	}
	if (b3D)
		CollectParameters(pIp, 6);
	else
		CollectParameters(pIp, 5);
	CPed *pTarget = CPools::GetPedPool()->GetAt(ScriptParams[1]);
	if (pTarget->bInVehicle)
		target = pTarget->m_pMyVehicle->GetPosition();
	else
		target = pTarget->GetPosition();
	dX = GET_FLOAT_PARAM(2);
	dY = GET_FLOAT_PARAM(3);
	if (b3D) {
		dZ = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	} else
		debug = ScriptParams[4];
	result = true;
	for (uint16 i = 0; i < MAX_NUM_COLLECTIVES && result; i++) {
		if (CTheScripts::CollectiveArray[i].colIndex != ScriptParams[0])
			continue;
		CPed *pPed = CPools::GetPedPool()->GetAt(CTheScripts::CollectiveArray[i].pedIndex);
		if (pPed) {
			if (pPed->bInVehicle)
				pos = pPed->m_pMyVehicle->GetPosition();
			else
				pos = pPed->GetPosition();
			bool in_area;
			if (b3D)
				in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
					pos.y <= target.y + dY && target.z - dZ <= pos.z && pos.z <= target.z + dZ;
			else
				in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
					pos.y <= target.y + dY;
			bool success = false;
			if (in_area) {
				switch (command) {
				case COMMAND_LOCATE_COLL_ANY_MEANS_CHAR_2D: success = true; break;
				case COMMAND_LOCATE_COLL_ON_FOOT_CHAR_2D:
					if (!pPed->bInVehicle)
						success = true;
					break;
				case COMMAND_LOCATE_COLL_IN_CAR_CHAR_2D:
					if (pPed->bInVehicle)
						success = true;
					break;
				default: break;
				}
			}
			if (!success)
				result = false;
		} else {
			CTheScripts::CollectiveArray[i].colIndex = -1;
			CTheScripts::CollectiveArray[i].pedIndex = 0;
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(
				(uintptr)this + m_nIp, target.x - dX, target.y - dY, target.x + dX, target.y + dY, target.z);
		else
			CTheScripts::HighlightImportantArea(
				(uintptr)this + m_nIp, target.x - dX, target.y - dY, target.x + dX, target.y + dY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::LocateCollectiveCarCommand(int32 command, uint32 *pIp)
{
	CVector pos, target;
	bool b3D, result;
	int32 debug;
	float dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_COLL_ANY_MEANS_CAR_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_CAR_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_CAR_2D: b3D = false; break;
	default: b3D = true; break;
	}
	if (b3D)
		CollectParameters(pIp, 6);
	else
		CollectParameters(pIp, 5);
	CVehicle *pTarget = CPools::GetVehiclePool()->GetAt(ScriptParams[1]);
	target = pTarget->GetPosition();
	dX = GET_FLOAT_PARAM(2);
	dY = GET_FLOAT_PARAM(3);
	if (b3D) {
		dZ = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	} else
		debug = ScriptParams[4];
	result = true;
	for (uint16 i = 0; i < MAX_NUM_COLLECTIVES && result; i++) {
		if (CTheScripts::CollectiveArray[i].colIndex != ScriptParams[0])
			continue;
		CPed *pPed = CPools::GetPedPool()->GetAt(CTheScripts::CollectiveArray[i].pedIndex);
		if (pPed) {
			if (pPed->bInVehicle)
				pos = pPed->m_pMyVehicle->GetPosition();
			else
				pos = pPed->GetPosition();
			bool in_area;
			if (b3D)
				in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
					pos.y <= target.y + dY && target.z - dZ <= pos.z && pos.z <= target.z + dZ;
			else
				in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
					pos.y <= target.y + dY;
			bool success = false;
			if (in_area) {
				switch (command) {
				case COMMAND_LOCATE_COLL_ANY_MEANS_CAR_2D: success = true; break;
				case COMMAND_LOCATE_COLL_ON_FOOT_CAR_2D:
					if (!pPed->bInVehicle)
						success = true;
					break;
				case COMMAND_LOCATE_COLL_IN_CAR_CAR_2D:
					if (pPed->bInVehicle)
						success = true;
					break;
				default: break;
				}
			}
			if (!success)
				result = false;
		} else {
			CTheScripts::CollectiveArray[i].colIndex = -1;
			CTheScripts::CollectiveArray[i].pedIndex = 0;
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(
				(uintptr)this + m_nIp, target.x - dX, target.y - dY, target.x + dX, target.y + dY, target.z);
		else
			CTheScripts::HighlightImportantArea(
				(uintptr)this + m_nIp, target.x - dX, target.y - dY, target.x + dX, target.y + dY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::LocateCollectivePlayerCommand(int32 command, uint32 *pIp)
{
	CVector pos, target;
	bool b3D, result;
	int32 debug;
	float dX, dY, dZ;
	switch (command) {
	case COMMAND_LOCATE_COLL_ANY_MEANS_PLAYER_2D:
	case COMMAND_LOCATE_COLL_ON_FOOT_PLAYER_2D:
	case COMMAND_LOCATE_COLL_IN_CAR_PLAYER_2D: b3D = false; break;
	default: b3D = true; break;
	}
	if (b3D)
		CollectParameters(pIp, 6);
	else
		CollectParameters(pIp, 5);
	target = CWorld::Players[ScriptParams[1]].GetPos();
	dX = GET_FLOAT_PARAM(2);
	dY = GET_FLOAT_PARAM(3);
	if (b3D) {
		dZ = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	} else
		debug = ScriptParams[4];
	result = true;
	for (uint16 i = 0; i < MAX_NUM_COLLECTIVES && result; i++) {
		if (CTheScripts::CollectiveArray[i].colIndex != ScriptParams[0])
			continue;
		CPed *pPed = CPools::GetPedPool()->GetAt(CTheScripts::CollectiveArray[i].pedIndex);
		if (pPed) {
			if (pPed->bInVehicle)
				pos = pPed->m_pMyVehicle->GetPosition();
			else
				pos = pPed->GetPosition();
			bool in_area;
			if (b3D)
				in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
					pos.y <= target.y + dY && target.z - dZ <= pos.z && pos.z <= target.z + dZ;
			else
				in_area = target.x - dX <= pos.x && pos.x <= target.x + dX && target.y - dY <= pos.y &&
					pos.y <= target.y + dY;
			bool success = false;
			if (in_area) {
				switch (command) {
				case COMMAND_LOCATE_COLL_ANY_MEANS_PLAYER_2D: success = true; break;
				case COMMAND_LOCATE_COLL_ON_FOOT_PLAYER_2D:
					if (!pPed->bInVehicle)
						success = true;
					break;
				case COMMAND_LOCATE_COLL_IN_CAR_PLAYER_2D:
					if (pPed->bInVehicle)
						success = true;
					break;
				default: break;
				}
			}
			if (!success)
				result = false;
		} else {
			CTheScripts::CollectiveArray[i].colIndex = -1;
			CTheScripts::CollectiveArray[i].pedIndex = 0;
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea(
				(uintptr)this + m_nIp, target.x - dX, target.y - dY, target.x + dX, target.y + dY, target.z);
		else
			CTheScripts::HighlightImportantArea(
				(uintptr)this + m_nIp, target.x - dX, target.y - dY, target.x + dX, target.y + dY, MAP_Z_LOW_LIMIT);
	}
}

void
CRunningScript::CollectiveInAreaCheckCommand(int32 command, uint32 *pIp)
{
	CVector pos;
	bool b3D, result, decided = false;
	int32 debug;
	float infX, infY, infZ, supX, supY, supZ;
	switch (command) {
	case COMMAND_IS_COLL_IN_AREA_2D:
	case COMMAND_IS_COLL_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_COLL_IN_AREA_IN_CAR_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D:
	case COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D: b3D = false; break;
	default: b3D = true; break;
	}
	if (b3D)
		CollectParameters(pIp, 8);
	else
		CollectParameters(pIp, 6);
	infX = GET_FLOAT_PARAM(1);
	infY = GET_FLOAT_PARAM(2);
	if (b3D) {
		infZ = GET_FLOAT_PARAM(3);
		supX = GET_FLOAT_PARAM(4);
		supY = GET_FLOAT_PARAM(5);
		supZ = GET_FLOAT_PARAM(6);
		if (infZ > supZ) {
			float tmp = infZ;
			infZ = supZ;
			supZ = tmp;
		}
		debug = ScriptParams[7];
	} else {
		supX = GET_FLOAT_PARAM(3);
		supY = GET_FLOAT_PARAM(4);
		debug = ScriptParams[5];
	}
	if (infX > supX) {
		float tmp = infX;
		infX = supX;
		supX = tmp;
	}
	if (infY > supY) {
		float tmp = infY;
		infY = supY;
		supY = tmp;
	}
	result = true;
	for (uint16 i = 0; i < MAX_NUM_COLLECTIVES && result; i++) {
		if (CTheScripts::CollectiveArray[i].colIndex != ScriptParams[0])
			continue;
		CPed *pPed = CPools::GetPedPool()->GetAt(CTheScripts::CollectiveArray[i].pedIndex);
		if (pPed) {
			if (pPed->bInVehicle)
				pos = pPed->m_pMyVehicle->GetPosition();
			else
				pos = pPed->GetPosition();
			switch (command) {
			case COMMAND_IS_COLL_STOPPED_IN_AREA_2D:
			case COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D:
			case COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D:
				if (!CTheScripts::IsPedStopped(pPed)) {
					result = false;
					decided = true;
				}
				break;
			case COMMAND_IS_COLL_IN_AREA_2D:
			case COMMAND_IS_COLL_IN_AREA_ON_FOOT_2D:
			case COMMAND_IS_COLL_IN_AREA_IN_CAR_2D:
			default: break;
			}
			if (decided)
				continue;
			bool in_area;
			if (b3D)
				in_area =
					infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY && infZ <= pos.z && pos.z <= supZ;
			else
				in_area = infX <= pos.x && pos.x <= supX && infY <= pos.y && pos.y <= supY;
			bool success = false;
			if (in_area) {
				switch (command) {
				case COMMAND_IS_COLL_IN_AREA_2D:
				case COMMAND_IS_COLL_STOPPED_IN_AREA_2D: success = true; break;
				case COMMAND_IS_COLL_IN_AREA_ON_FOOT_2D:
				case COMMAND_IS_COLL_STOPPED_IN_AREA_ON_FOOT_2D: success = !pPed->bInVehicle; break;
				case COMMAND_IS_COLL_IN_AREA_IN_CAR_2D:
				case COMMAND_IS_COLL_STOPPED_IN_AREA_IN_CAR_2D: success = pPed->bInVehicle; break;
				default: break;
				}
			}
			if (!success)
				result = false;
		} else {
			CTheScripts::CollectiveArray[i].colIndex = -1;
			CTheScripts::CollectiveArray[i].pedIndex = 0;
		}
	}
	UpdateCompareFlag(result);
	if (debug) {
		if (b3D)
			CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, infX, infY, supX, supY, (infZ + supZ) * 0.5f);
		else
			CTheScripts::HighlightImportantArea((uintptr)this + m_nIp, infX, infY, supX, supY, MAP_Z_LOW_LIMIT);
	}
}

// Saved games: a block is written field by field, unaligned
template<class T> inline void
WriteSaveBuf(uint8 *&buf, T value)
{
	*(T *)buf = value;
	buf += sizeof(T);
}
inline void
WriteSaveHeader(uint8 *&buf, char a, char b, char c, char d, uint32 size)
{
	WriteSaveBuf(buf, a);
	WriteSaveBuf(buf, b);
	WriteSaveBuf(buf, c);
	WriteSaveBuf(buf, d);
	WriteSaveBuf(buf, size);
}
#ifdef LCS_64 // a script in a saved game has the size of the original, with two pointers of 4 bytes; loading leaves
				// them out
enum { SAVED_SCRIPT_SIZE = 0x21C };
typedef char
	check_saved_script[(sizeof(CRunningScript) - offsetof(CRunningScript, m_nId) >= SAVED_SCRIPT_SIZE - 8) ? 1 : -1]
	__attribute__((unused));
#else
#define SAVED_SCRIPT_SIZE sizeof(CRunningScript)
#endif
// the writers of the saved game as macros: buf is no reference
#define SAVE_BUF(buf, value) \
	{ \
		*(__typeof__(value) *)(buf) = (value); \
		(buf) += sizeof(value); \
	}
#define SAVE_HEADER(buf, a, b, c, d, size) \
	{ \
		SAVE_BUF(buf, (char)a); \
		SAVE_BUF(buf, (char)b); \
		SAVE_BUF(buf, (char)c); \
		SAVE_BUF(buf, (char)d); \
		SAVE_BUF(buf, size); \
	}

void
CTheScripts::SaveAllScripts(uint8 *data, uint32 *size)
{
	const uint8 *p = &ScriptSpace[3];
	uint32 varSpace = p[0];
	varSpace |= p[1] << 8;
	varSpace |= p[2] << 16;
	varSpace |= (int8)p[3] << 24;
	uint32 runningScripts = 0;
	uint32 i, type;
	CRunningScript *pScript;
	for (pScript = pActiveScripts; pScript; pScript = pScript->GetNext())
		runningScripts++;
	uint32 total = SAVED_SCRIPT_SIZE * runningScripts + varSpace;
	total += SCRIPT_SAVE_SIZE;
	*size = total;
	uint8 *buf = data;
	SAVE_HEADER(buf, 'S', 'C', 'R', '\0', total - SAVE_HEADER_SIZE);
	SAVE_BUF(buf, varSpace);
	for (i = 0; i < varSpace; i++)
		SAVE_BUF(buf, ScriptSpace[i]);
	SAVE_BUF(buf, (uint32)SCRIPT_DATA_SIZE);
	SAVE_BUF(buf, OnAMissionFlag);
	SAVE_BUF(buf, LastMissionPassedTime);
	for (i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		SAVE_BUF(buf, CollectiveArray[i].colIndex);
		SAVE_BUF(buf, CollectiveArray[i].pedIndex);
	}
	SAVE_BUF(buf, NextFreeCollectiveIndex);
	for (i = 0; i < MAX_NUM_BUILDING_SWAPS; i++) {
		CBuilding *pBuilding = BuildingSwapArray[i].m_pBuilding;
		uint32 handle;
		if (pBuilding) {
			if (pBuilding->GetIsATreadable()) {
				type = 1;
				handle = ((CPool<CTreadable> *)CPools::GetTreadablePool())
							 ->GetJustIndex_NoFreeAssert((CTreadable *)BuildingSwapArray[i].m_pBuilding) +
					1;
			} else {
				type = 2;
				handle = CPools::GetBuildingPool()->GetJustIndex_NoFreeAssert(BuildingSwapArray[i].m_pBuilding) + 1;
			}
		} else {
			type = 0;
			handle = 0;
		}
		SAVE_BUF(buf, type);
		SAVE_BUF(buf, handle);
		SAVE_BUF(buf, BuildingSwapArray[i].m_nNewModel);
		SAVE_BUF(buf, BuildingSwapArray[i].m_nOldModel);
	}
	for (i = 0; i < MAX_NUM_INVISIBILITY_SETTINGS; i++) {
		CEntity *pEntity = InvisibilitySettingArray[i];
		uint32 handle;
		if (pEntity) {
			if (pEntity->IsBuilding()) {
				if (((CBuilding *)pEntity)->GetIsATreadable()) {
					type = 1;
					handle = ((CPool<CTreadable> *)CPools::GetTreadablePool())
								 ->GetJustIndex_NoFreeAssert((CTreadable *)InvisibilitySettingArray[i]) +
						1;
				} else {
					type = 2;
					handle =
						CPools::GetBuildingPool()->GetJustIndex_NoFreeAssert((CBuilding *)InvisibilitySettingArray[i]) +
						1;
				}
			} else if (pEntity->IsObject()) {
				type = 3;
				handle = CPools::GetObjectPool()->GetJustIndex_NoFreeAssert((CObject *)pEntity) + 1;
			} else if (pEntity->IsDummy()) {
				type = 4;
				handle = CPools::GetDummyPool()->GetJustIndex_NoFreeAssert((CDummy *)pEntity) + 1;
			}
		} else {
			type = 0;
			handle = 0;
		}
		SAVE_BUF(buf, type);
		SAVE_BUF(buf, handle);
	}
	SAVE_BUF(buf, bUsingAMultiScriptFile);
	SAVE_BUF(buf, bPlayerHasMetDebbieHarry);
	SAVE_BUF(buf, (uint16)0);
	SAVE_BUF(buf, MainScriptSize);
	SAVE_BUF(buf, LargestMissionScriptSize);
	SAVE_BUF(buf, NumberOfMissionScripts);
	SAVE_BUF(buf, NumberOfExclusiveMissionScripts);
	SAVE_BUF(buf, runningScripts);
	for (pScript = pActiveScripts; pScript; pScript = pScript->GetNext()) {
#ifdef LCS_64
		SAVE_BUF(buf, (uint32)0);
		SAVE_BUF(buf, (uint32)0);
		for (uint32 j = 0; j < SAVED_SCRIPT_SIZE - 8; j++)
			SAVE_BUF(buf, ((uint8 *)&pScript->m_nId)[j]);
#else
		for (uint32 j = 0; j < sizeof(CRunningScript); j++)
			SAVE_BUF(buf, ((uint8 *)pScript)[j]);
#endif
	}
}

// Only the variables that the script lists as saved come back, the others become 0
bool
CTheScripts::LoadAllScripts(uint8 *buf, uint32 size)
{
	buf += SAVE_HEADER_SIZE;
	uint32 varSpace = *(uint32 *)buf;
	buf += sizeof(uint32);
	if (ScriptSpace[0] != buf[0] || ScriptSpace[4] != buf[4]) {
		DebugPrintf("\n===================================================\nSave Game Mismatch!!!\n");
		return false;
	}
	for (uint32 i = 0; i < varSpace; i += 4) {
		if (i < 8 || GetSaveVarIndex(i) != -1)
			memcpy(&ScriptSpace[i], buf, 4);
		else
			memset(&ScriptSpace[i], 0, 4);
		buf += 4;
	}
	return true;
}

void
CTheScripts::ClearSpaceForMissionEntity(const CVector &pos, CEntity *pEntity)
{
	static CColPoint aTempColPoints[32];
	CEntity *aEntities[16];
	CColPoint aLinePoints[4];
	float aLineDists[4];
	float radius = pEntity->GetBoundRadius();
	int16 entities = 0;
	CWorld::FindObjectsKindaColliding(pos, radius, false, &entities, 16, aEntities, false, true, true, false, false);
	if (entities <= 0)
		return;
	uint16 i;
	CEntity *pFound;
	for (i = 0; i < entities; i++) {
		pFound = aEntities[i];
		if (pFound != pEntity && pFound->GetType() == ENTITY_TYPE_PED && ((CPed *)pFound)->bInVehicle)
			aEntities[i] = nil;
	}
	for (i = 0; i < entities; i++) {
		pFound = aEntities[i];
		if (pFound == pEntity || pFound == nil)
			continue;
		int32 cols;
		if (CModelInfo::GetModelInfo(pEntity->GetModelIndex())->GetColModel()->numLines > 0) {
			for (uint16 j = 0; j < 4; j++)
				aLineDists[j] = 1.0f;
			cols = CCollision::ProcessColModels(*pEntity, *pEntity->GetColModel(), *pFound, *pFound->GetColModel(),
				aTempColPoints, aLinePoints, aLineDists);
		} else
			cols = CCollision::ProcessColModels(
				*pEntity, *pEntity->GetColModel(), *pFound, *pFound->GetColModel(), aTempColPoints, nil, nil);
		if (cols <= 0)
			continue;
		switch (pFound->GetType()) {
		case ENTITY_TYPE_VEHICLE: {
			debug("Will try to delete a vehicle where a mission entity should be\n");
			CVehicle *pVehicle = (CVehicle *)pFound;
			if (pVehicle->bIsLocked || !pVehicle->CanBeDeleted())
				break;
			if (pVehicle->pDriver) {
				CPopulation::RemovePed(pVehicle->pDriver);
				pVehicle->pDriver = nil;
			}
			for (int32 i = 0; i < pVehicle->m_nNumMaxPassengers; i++) {
				if (pVehicle->pPassengers[i]) {
					CPopulation::RemovePed(pVehicle->pPassengers[i]);
					pVehicle->pPassengers[i] = nil;
					pVehicle->m_nNumPassengers--;
				}
			}
			CCarCtrl::RemoveFromInterestingVehicleList(pVehicle);
			CWorld::Remove(pVehicle);
			delete pVehicle;
			break;
		}
		case ENTITY_TYPE_PED: {
			CPed *pPed = (CPed *)pFound;
			if (pPed->IsPlayer() || !pPed->CanBeDeleted())
				break;
			CPopulation::RemovePed(pPed);
			debug("Deleted a ped where a mission entity should be\n");
			break;
		}
		default: break;
		}
	}
}

void
CTheScripts::HighlightImportantArea(uintptr id, float x1, float y1, float x2, float y2, float z)
{
	float infX, infY, supX, supY;
	if (x1 > x2) {
		infX = x2;
		supX = x1;
	} else {
		infX = x1;
		supX = x2;
	}
	if (y1 > y2) {
		infY = y2;
		supY = y1;
	} else {
		infY = y1;
		supY = y2;
	}
	CVector center;
	center.x = (infX + supX) * 0.5f;
	center.y = (infY + supY) * 0.5f;
	if (z <= MAP_Z_LOW_LIMIT)
		center.z = CWorld::FindGroundZForCoord(center.x, center.y) + 2.0f;
	else
		center.z = z;
	CShadows::RenderIndicatorShadow(id, 2, nil, &center, supX - center.x, 0.0f, 0.0f, center.y - supY, 0);
}

void
CTheScripts::HighlightImportantAngledArea(
	uintptr id, float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4, float z)
{
	float infX, infY, supX, supY;
	float X = (x1 + x2) * 0.5f;
	float Y = (y1 + y2) * 0.5f;
	infX = supX = X;
	infY = supY = Y;
	float X2 = (x2 + x3) * 0.5f;
	float Y2 = (y2 + y3) * 0.5f;
	if (X2 < infX)
		infX = X2;
	else if (X2 > supX)
		supX = X2;
	if (Y2 < infY)
		infY = Y2;
	else if (Y2 > supY)
		supY = Y2;
	float X3 = (x3 + x4) * 0.5f;
	float Y3 = (y3 + y4) * 0.5f;
	if (X3 < infX)
		infX = X3;
	else if (X3 > supX)
		supX = X3;
	if (Y3 < infY)
		infY = Y3;
	else if (Y3 > supY)
		supY = Y3;
	float X4 = (x4 + x1) * 0.5f;
	float Y4 = (y4 + y1) * 0.5f;
	if (X4 < infX)
		infX = X4;
	else if (X4 > supX)
		supX = X4;
	if (Y4 < infY)
		infY = Y4;
	else if (Y4 > supY)
		supY = Y4;
	CVector center;
	center.x = (infX + supX) * 0.5f;
	center.y = (infY + supY) * 0.5f;
	if (z <= MAP_Z_LOW_LIMIT)
		center.z = CWorld::FindGroundZForCoord(center.x, center.y);
	else
		center.z = z;
	CShadows::RenderIndicatorShadow(id, 2, nil, &center, supX - center.x, 0.0f, 0.0f, center.y - supY, 0);
}

void
CTheScripts::SetObjectiveForAllPedsInCollective(int32 colIndex, eObjective objective)
{
	for (uint32 i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		if (CollectiveArray[i].colIndex == colIndex) {
			CPed *pPed = CPools::GetPedPool()->GetAt(CollectiveArray[i].pedIndex);
			if (pPed) {
				if (objective == OBJECTIVE_LEAVE_CAR) {
					pPed->bScriptObjectiveCompleted = false;
					pPed->SetObjective(objective, pPed->m_pMyVehicle);
				} else {
					pPed->bScriptObjectiveCompleted = false;
					pPed->SetObjective(objective);
				}
			} else {
				CollectiveArray[i].colIndex = -1;
				CollectiveArray[i].pedIndex = 0;
			}
		}
	}
}

void
CTheScripts::SetObjectiveForAllPedsInCollective(int32 colIndex, eObjective objective, void *p1)
{
	for (uint32 i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		if (CollectiveArray[i].colIndex == colIndex) {
			CPed *pPed = CPools::GetPedPool()->GetAt(CollectiveArray[i].pedIndex);
			if (pPed) {
				pPed->bScriptObjectiveCompleted = false;
				pPed->SetObjective(objective, p1);
			} else {
				CollectiveArray[i].colIndex = -1;
				CollectiveArray[i].pedIndex = 0;
			}
		}
	}
}

void
CTheScripts::SetObjectiveForAllPedsInCollective(int32 colIndex, eObjective objective, CVector p1)
{
	for (uint32 i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		if (CollectiveArray[i].colIndex == colIndex) {
			CPed *pPed = CPools::GetPedPool()->GetAt(CollectiveArray[i].pedIndex);
			if (pPed) {
				pPed->bScriptObjectiveCompleted = false;
				pPed->SetObjective(objective, p1);
			} else {
				CollectiveArray[i].colIndex = -1;
				CollectiveArray[i].pedIndex = 0;
			}
		}
	}
}

void
CTheScripts::SetObjectiveForAllPedsInCollective(int32 colIndex, eObjective objective, CVector p1, float p2)
{
	for (uint32 i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		if (CollectiveArray[i].colIndex == colIndex) {
			CPed *pPed = CPools::GetPedPool()->GetAt(CollectiveArray[i].pedIndex);
			if (pPed) {
				pPed->bScriptObjectiveCompleted = false;
				pPed->SetObjective(objective, p1, p2);
			} else {
				CollectiveArray[i].colIndex = -1;
				CollectiveArray[i].pedIndex = 0;
			}
		}
	}
}

void
CTheScripts::SetObjectiveForAllPedsInCollective(int32 colIndex, eObjective objective, int16 p1, int16 p2)
{
	for (uint32 i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		if (CollectiveArray[i].colIndex == colIndex) {
			CPed *pPed = CPools::GetPedPool()->GetAt(CollectiveArray[i].pedIndex);
			if (pPed) {
				pPed->bScriptObjectiveCompleted = false;
				pPed->SetObjective(objective, p1, p2);
			} else {
				CollectiveArray[i].colIndex = -1;
				CollectiveArray[i].pedIndex = 0;
			}
		}
	}
}

int32
CTheScripts::FindFreeSlotInCollectiveArray()
{
	for (int16 i = 0; i < MAX_NUM_COLLECTIVES; i++) {
		if (CollectiveArray[i].colIndex == -1)
			return i;
	}
	return -1;
}

// Only peds that no mission uses, no player and no police
//! MAYBE: a helper of ours, whether the original had one is not known
static inline void
AddPedToCollective_(int32 colIndex, CPed *pPed)
{
	if (!pPed->IsPlayer() && pPed->CharCreatedBy != MISSION_CHAR && pPed->m_nPedType != PEDTYPE_COP) {
		int32 index = CTheScripts::FindFreeSlotInCollectiveArray();
		if (index > -1) {
			CTheScripts::CollectiveArray[index].colIndex = colIndex;
			CTheScripts::CollectiveArray[index].pedIndex = CPools::GetPedPool()->GetIndex(pPed);
		}
	}
}
int32
CTheScripts::AddPedsInAreaToCollective(float x, float y, float z, float radius)
{
	int32 colIndex = NextFreeCollectiveIndex;
	AdvanceCollectiveIndex();
	int16 numFound;
	CEntity *pEntities[64];
	CWorld::FindObjectsInRange(
		CVector(x, y, z), radius, true, &numFound, 64, pEntities, false, true, true, false, false);
	CPed *pPed;
	for (uint32 i = 0; i < numFound; i++) {
		CEntity *pEntity = pEntities[i];
		switch (pEntity->GetType()) {
		case ENTITY_TYPE_VEHICLE: {
			CVehicle *pVehicle = (CVehicle *)pEntity;
			if (pVehicle->pDriver) {
				pPed = pVehicle->pDriver;
				AddPedToCollective_(colIndex, pPed);
			}
			for (uint32 j = 0; j < pVehicle->m_nNumMaxPassengers; j++) {
				if (pVehicle->pPassengers[j]) {
					pPed = pVehicle->pPassengers[j];
					AddPedToCollective_(colIndex, pPed);
				}
			}
			break;
		}
		case ENTITY_TYPE_PED:
			pPed = (CPed *)pEntity;
			AddPedToCollective_(colIndex, pPed);
			break;
		default: break;
		}
	}
	return colIndex;
}

int32
CTheScripts::AddPedsInVehicleToCollective(int32 id)
{
	int32 colIndex = NextFreeCollectiveIndex;
	AdvanceCollectiveIndex();
	CVehicle *pVehicle = CPools::GetVehiclePool()->GetAt(id);
	CPed *pPed;
	if (pVehicle->pDriver) {
		pPed = pVehicle->pDriver;
		AddPedToCollective_(colIndex, pPed);
	}
	for (uint32 i = 0; i < pVehicle->m_nNumMaxPassengers; i++) {
		if (pVehicle->pPassengers[i]) {
			pPed = pVehicle->pPassengers[i];
			AddPedToCollective_(colIndex, pPed);
		}
	}
	return colIndex;
}

bool
CTheScripts::IsPedStopped(CPed *pPed)
{
	if (pPed->bInVehicle && pPed->m_pMyVehicle) {
		if (pPed->m_pMyVehicle->m_fDistanceTravelled <= CTimer::GetTimeStep() * 0.01f)
			return true;
	} else if ((pPed->m_nMoveState == PEDMOVE_NONE || pPed->m_nMoveState == PEDMOVE_STILL) && !pPed->bIsInTheAir &&
		!pPed->bIsLanding && pPed->bIsStanding && pPed->m_vecAnimMoveDelta.x == 0.0f &&
		pPed->m_vecAnimMoveDelta.y == 0.0f)
		return true;
	return false;
}

bool
CTheScripts::IsPlayerStopped(CPlayerInfo *pPlayer)
{
	CPed *pPed = pPlayer->m_pPed;
	if (pPed->bInVehicle && pPed->m_pMyVehicle) {
		if (pPed->m_pMyVehicle->m_fDistanceTravelled <= CTimer::GetTimeStep() * 0.01f)
			return true;
	} else {
		if (RslAnimBlendElementGroupGetAssociation(pPlayer->m_pPed->GetClump(), ANIM_STD_RUNSTOP1) ||
			RslAnimBlendElementGroupGetAssociation(pPlayer->m_pPed->GetClump(), ANIM_STD_RUNSTOP2) ||
			RslAnimBlendElementGroupGetAssociation(pPlayer->m_pPed->GetClump(), ANIM_STD_JUMP_LAUNCH) ||
			RslAnimBlendElementGroupGetAssociation(pPlayer->m_pPed->GetClump(), ANIM_STD_JUMP_GLIDE))
			return false;
		CPed *pPlayerPed = pPlayer->m_pPed;
		if ((pPlayerPed->m_nMoveState == PEDMOVE_NONE || pPlayerPed->m_nMoveState == PEDMOVE_STILL) &&
			!pPlayerPed->bIsInTheAir && !pPlayerPed->bIsLanding && pPlayerPed->bIsStanding &&
			pPlayerPed->m_vecAnimMoveDelta.x == 0.0f && pPlayerPed->m_vecAnimMoveDelta.y == 0.0f)
			return true;
	}
	return false;
}

bool
CTheScripts::IsVehicleStopped(CVehicle *pVehicle)
{
	return pVehicle->m_fDistanceTravelled <= CTimer::GetTimeStep() * 0.01f;
}

void
CTheScripts::RemoveThisPed(CPed *pPed)
{
	if (pPed == nil)
		return;
	bool bWasMissionPed = pPed->CharCreatedBy == MISSION_CHAR;
	if (pPed->bInVehicle && pPed->m_pMyVehicle) {
		if (pPed->m_pMyVehicle->pDriver == pPed) {
			pPed->m_pMyVehicle->RemoveDriver();
			pPed->m_pMyVehicle->SetStatus(STATUS_ABANDONED);
			if (pPed->m_pMyVehicle->m_nDoorLock == CARLOCK_LOCKED_INITIALLY)
				pPed->m_pMyVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
			if (pPed->m_nPedType == PEDTYPE_COP && pPed->m_pMyVehicle->IsLawEnforcementVehicle())
				pPed->m_pMyVehicle->ChangeLawEnforcerState(false);
		} else
			pPed->m_pMyVehicle->RemovePassenger(pPed);
	}
	CWorld::RemoveReferencesToDeletedObject(pPed);
	delete pPed;
	if (bWasMissionPed)
		--CPopulation::ms_nTotalMissionPeds;
}

void
CTheScripts::CleanUpThisPed(CPed *pPed)
{
	if (pPed == nil)
		return;
	if (pPed->CharCreatedBy != MISSION_CHAR)
		return;
	pPed->CharCreatedBy = RANDOM_CHAR;
	if (pPed->m_nPedType == PEDTYPE_PROSTITUTE)
		pPed->m_objectiveTimer = CTimer::GetTimeInMilliseconds() + 30000;
	if (pPed->bInVehicle && pPed->m_pMyVehicle) {
		if (pPed == pPed->m_pMyVehicle->pDriver) {
			if (pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR) {
				CCarCtrl::JoinCarWithRoadSystem(pPed->m_pMyVehicle);
				pPed->m_pMyVehicle->AutoPilot.m_nCarMission = MISSION_CRUISE;
			}
		} else if (pPed->m_pMyVehicle->m_vehType == VEHICLE_TYPE_CAR) {
			if ((pPed->m_fHealth < 1.0f && !pPed->IsPedHeadAbovePos(-0.3f)) || pPed->bBodyPartJustCameOff) {
				pPed->SetObjective(OBJECTIVE_LEAVE_CAR_AND_DIE, pPed->m_pMyVehicle);
				pPed->bWanderPathAfterExitingCar = false;
			} else {
				pPed->SetObjective(OBJECTIVE_LEAVE_CAR, pPed->m_pMyVehicle);
				pPed->bWanderPathAfterExitingCar = true;
			}
		}
	}
	bool flees = false;
	PedState state;
	eMoveState ms;
	if (pPed->GetPedState() == PED_FLEE_POS || pPed->GetPedState() == PED_FLEE_ENTITY) {
		ms = pPed->m_nMoveState;
		state = pPed->m_nPedState;
		flees = true;
	}
	pPed->ClearObjective();
	pPed->SetWaitState(WAITSTATE_FALSE, nil, false);
	pPed->SetRespondsToThreats(true);
	pPed->bScriptObjectiveCompleted = false;
	pPed->bKindaStayInSamePlace = false;
	pPed->ClearLeader();
	if (pPed->IsPedInControl())
		pPed->SetWanderPath(CGeneral::GetRandomNumber() & 7);
	if (flees) {
		pPed->SetPedState(state);
		pPed->SetMoveState(ms);
	}
	--CPopulation::ms_nTotalMissionPeds;
}

void
CTheScripts::CleanUpThisVehicle(CVehicle *pVehicle)
{
	if (pVehicle == nil)
		return;
	if (pVehicle->VehicleCreatedBy != MISSION_VEHICLE)
		return;
	pVehicle->bIsLocked = false;
	CCarCtrl::RemoveFromInterestingVehicleList(pVehicle);
	pVehicle->VehicleCreatedBy = RANDOM_VEHICLE;
	++CCarCtrl::NumRandomCars;
	--CCarCtrl::NumMissionCars;
}

void
CTheScripts::CleanUpThisObject(CObject *pObject)
{
	if (pObject == nil)
		return;
	if (pObject->ObjectCreatedBy != MISSION_OBJECT)
		return;
	pObject->ObjectCreatedBy = TEMP_OBJECT;
	pObject->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 20000000;
	pObject->m_nRefModelIndex = -1;
	pObject->bUseVehicleColours = false;
	++CObject::nNoTempObjects;
}

void
CTheScripts::ReadObjectNamesFromScript()
{
	uint32 ip = GetSizeOfVariableSpace();
	ip += 8;
	NumSavedVars = Read4BytesFromScript(&ip);
	SavedVarIndices = (uint16 *)&ScriptSpace[ip];
	ip += NumSavedVars * sizeof(uint16);
	NumberOfUsedObjects = Read2BytesFromScript(&ip);
	ip += 2;
	for (uint16 i = 0; i < NumberOfUsedObjects; i++) {
		for (uint16 j = 0; j < USED_OBJECT_NAME_LENGTH; j++) {
			char c = Read1ByteFromScript(&ip);
			UsedObjectArray[i].name[j] = c;
		}
		UsedObjectArray[i].index = 0;
	}
}

void
CTheScripts::UpdateObjectIndices()
{
	char name[USED_OBJECT_NAME_LENGTH], error[112]; // not used any more
	for (uint16 i = 1; i < NumberOfUsedObjects; i++) {
		UsedObjectArray[i].index = -1;
		CModelInfo::GetModelInfo(UsedObjectArray[i].name, (int *)&UsedObjectArray[i].index);
	}
}

void
CTheScripts::ReadMultiScriptFileOffsetsFromScript()
{
	uint32 ip = GetSizeOfVariableSpace();
	ip += 3;
	ip = Read4BytesFromScript(&ip);
	ip += 8;
	FirstMissionVar = Read2BytesFromScript(&ip);
	NumMissionVars = Read2BytesFromScript(&ip);
	LargestMissionScriptSize = Read4BytesFromScript(&ip);
	NumberOfMissionScripts = Read2BytesFromScript(&ip);
	NumberOfExclusiveMissionScripts = Read2BytesFromScript(&ip);
	for (uint16 i = 0; i < NumberOfMissionScripts; i++)
		MultiScriptArray[i] = Read4BytesFromScript(&ip);
}
