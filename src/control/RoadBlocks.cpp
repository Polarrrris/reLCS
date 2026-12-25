// CRoadBlocks (0x3506f0-0x352158)
#include "types.h"
#include "roadblocks.h"
#include "ped.h"
#include "carctrl.h"
#include "general.h"
#include "modelindices.h"
#include "modelinfo.h"
#include "object.h"
#include "pathfind.h"
#include "pedplacement.h"
#include "playerinfo.h"
#include "streaming.h"
#include "timer.h"
#include "visibility.h"
#include "wanted.h"
#include "world.h"

#define HALFPI (PI / 2.0f)
#define ROADBLOCKDIST (90.0f)
#define ROADBLOCK_OBJECT_WIDTH (4.0f)

void CRoadBlocks::Init()
{
	NumRoadBlocks = 0;
	for(int i = 0; i < gpThePaths->m_numCarPathNodes; i++){
		if(gpThePaths->m_pathNodes[i].bUseInRoadBlock && gpThePaths->m_pathNodes[i].numLinks == 2){
			if(NumRoadBlocks < NUMROADBLOCKS){
				RoadBlockNodes[NumRoadBlocks] = i;
				InOrOut[NumRoadBlocks] = true;
				NumRoadBlocks++;
			}
		}
	}
	ClearScriptRoadBlocks();
}

void CRoadBlocks::GenerateRoadBlocks()
{
	CMatrix tmp1, tmp2;	// unused

	CVector forward, dir, pos;

	int32 frame = CTimer::GetFrameCounter() & 0xF;
	for(int32 nRoadblockNode = NUMROADBLOCKS * frame / 16; nRoadblockNode < Min((int32)NumRoadBlocks, NUMROADBLOCKS * (frame + 1) / 16); nRoadblockNode++){
		int32 node = RoadBlockNodes[nRoadblockNode];
		CPathNode *pNode = &gpThePaths->m_pathNodes[node];
		pos.x = pNode->GetX();
		pos.y = pNode->GetY();
		float dx = FindPlayerCoors().x - pos.x;
		if(dx > -ROADBLOCKDIST && dx < ROADBLOCKDIST){
			float dy = FindPlayerCoors().y - pos.y;
			if(dy > -ROADBLOCKDIST && dy < ROADBLOCKDIST && Sqrt(dx * dx + dy * dy) < ROADBLOCKDIST){
				if(!InOrOut[nRoadblockNode]){
					InOrOut[nRoadblockNode] = true;
					if(FindPlayerVehicle() && (CGeneral::GetRandomNumber() & 0x7F) < CWorld::Players[CWorld::PlayerInFocus].m_pPed->m_Wanted.m_RoadblockDensity){
						CCarPathLink *pLink1 = &gpThePaths->m_carPathLinks[gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[node].firstLink]];
						CCarPathLink *pLink2 = &gpThePaths->m_carPathLinks[gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[node].firstLink + 1]];
						dir.x = pLink2->GetX() - pLink1->GetX();
						float length = Max(pLink1->numLeftLanes + pLink1->numRightLanes, pLink2->numLeftLanes + pLink2->numRightLanes) * 5.0f + 5.0f;
						dir.y = gpThePaths->m_carPathLinks[gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[node].firstLink + 1]].GetY() -
							gpThePaths->m_carPathLinks[gpThePaths->m_carPathConnections[gpThePaths->m_pathNodes[node].firstLink]].GetY();
						forward.x = dir.y;
						forward.y = -dir.x;
						forward.z = 0.0f;
						forward.Normalise();
						if(gpThePaths->m_pathNodes[node].HasDivider()){
							float width = gpThePaths->m_pathNodes[node].GetDividerWidth();
							length = length * 0.5f + width;
							CreateRoadBlockBetween2Points(
								gpThePaths->m_pathNodes[node].GetPosition() + length * forward,
								gpThePaths->m_pathNodes[node].GetPosition() + width * forward);
							CreateRoadBlockBetween2Points(
								gpThePaths->m_pathNodes[node].GetPosition() - width * forward,
								gpThePaths->m_pathNodes[node].GetPosition() - length * forward);
						}else{
							length *= 0.5f;
							CreateRoadBlockBetween2Points(
								gpThePaths->m_pathNodes[node].GetPosition() + length * forward,
								gpThePaths->m_pathNodes[node].GetPosition() - length * forward);
						}
					}
				}
				continue;
			}
		}
		InOrOut[nRoadblockNode] = false;
	}

	int32 i = CTimer::GetFrameCounter() & 0xF;
	if(aScriptRoadBlocks[i].m_bInUse){
		if((aScriptRoadBlocks[i].GetPosition() - FindPlayerCoors()).Magnitude() < 100.0f){
			CreateRoadBlockBetween2Points(aScriptRoadBlocks[i].m_vInf, aScriptRoadBlocks[i].m_vSup);
			aScriptRoadBlocks[i].m_bInUse = false;
		}
	}
}

bool CRoadBlocks::GenerateRoadBlockCopsForCar(CVehicle *pVehicle, int32 roadBlockType)
{
	CMatrix tmp;	// unused
	const CVector vecRoadBlockOffets[6] = { CVector(-1.5f, 1.8f, 0.0f), CVector(-1.5f, -1.8f, 0.0f), CVector(1.5f, 1.8f, 0.0f),
		CVector(1.5f, -1.8f, 0.0f), CVector(-1.5f, 0.0f, 0.0f), CVector(1.5f, 0.0f, 0.0f) };
	CEntity *pEntityToAttack = FindPlayerVehicle() ? (CEntity*)FindPlayerVehicle() : (CEntity*)CWorld::Players[CWorld::PlayerInFocus].m_pPed;
	float fRadius = pVehicle->GetBoundRadius() / CModelInfo::GetColModel(MI_POLICE)->boundingSphere.radius;
	for(int32 i = 0; i < 2; i++){
		CVector posForZ = *pVehicle * (fRadius * vecRoadBlockOffets[i + 2 * roadBlockType]);
		int32 modelInfoId = MI_COP;
		eCopType copType = COP_STREET;
		switch(pVehicle->GetModelIndex()){
		case MI_ENFORCER:
			copType = COP_SWAT;
			modelInfoId = MI_SWAT;
			break;
		case MI_FBICAR:
			copType = COP_FBI;
			modelInfoId = MI_FBI;
			break;
		case MI_BARRACKS:
			copType = COP_ARMY;
			modelInfoId = MI_ARMY;
			break;
		}
		CCopPed *pCopPed;
		if(CStreaming::HasModelLoaded(modelInfoId)){
			pCopPed = new CCopPed(copType);
			if(copType == COP_STREET)
				pCopPed->SetCurrentWeapon(WEAPONTYPE_COLT45);
		}else{
			pCopPed = new CCopPed(COP_STREET);
			pCopPed->SetCurrentWeapon(WEAPONTYPE_COLT45);
		}
		CPedPlacement::FindZCoorForPed(&posForZ, false);
		pCopPed->SetPosition(posForZ);
		pCopPed->SetOrientation(0.0f, 0.0f, -HALFPI);
		pCopPed->m_bIsDisabledCop = true;
		pCopPed->SetIdle();
		pCopPed->bKindaStayInSamePlace = true;
		pCopPed->bNotAllowedToDuck = false;
		pCopPed->m_nExtendedRangeTimer = CTimer::GetTimeInMilliseconds() + 10000;
		pCopPed->m_nRoadblockVeh = pVehicle;
		pVehicle->RegisterReference((CEntity**)&pCopPed->m_nRoadblockVeh);
		pCopPed->bCrouchWhenShooting = roadBlockType == 2 ? false : true;
		if(pEntityToAttack){
			pCopPed->SetWeaponLockOnTarget(pEntityToAttack);
			pCopPed->SetAttack(pEntityToAttack);
		}
		pCopPed->m_pMyVehicle = pVehicle;
		pVehicle->RegisterReference((CEntity**)&pCopPed->m_pMyVehicle);
		pCopPed->bCullExtraFarAway = true;
		CVisibilityComponents::SetElementGroupAlpha((RslElementGroup*)pCopPed->m_rslObject, 0);
		CWorld::Add(pCopPed);
	}
	return true;
}

void CRoadBlocks::CreateRoadBlockBetween2Points(CVector point1, CVector point2)
{
	CVector forward = point2 - point1;
	CVector pos = (point1 + point2) * 0.5f;
	float distBetween = forward.Magnitude();
	CVector dir = forward;
	dir.Normalise();
	CVector right(dir.y, -dir.x, 0.0f);
	CMatrix tmp;
	right.Normalise();
	if(DotProduct(FindPlayerCoors() - pos, right) < 0.0f){
		right.x = -right.x;
		right.y = -right.y;
		right.z = -right.z;
	}

	int32 vehicleId;
	if(FindPlayerPed()->m_Wanted.AreArmyRequired())
		vehicleId = MI_BARRACKS;
	else if(FindPlayerPed()->m_Wanted.AreFbiRequired())
		vehicleId = MI_FBICAR;
	else
		vehicleId = FindPlayerPed()->m_Wanted.AreSwatRequired() ? MI_ENFORCER : MI_POLICE;
	if(!CStreaming::HasModelLoaded(vehicleId))
		vehicleId = MI_POLICE;

	float fModelRadius = 2.0f * CModelInfo::GetColModel(vehicleId)->boundingSphere.radius + 0.25f;
	int32 numRoadblockVehicles = Min((int32)(distBetween / fModelRadius), 6);
	for(int32 i = 0; i < numRoadblockVehicles; i++){
		float offset = (i - numRoadblockVehicles * 0.5f) * fModelRadius;
		tmp.SetTranslate(0.0f, 0.0f, 0.0f);
		tmp.rx = -dir.y;
		tmp.ry = dir.x;
		tmp.rz = 0.0f;
		tmp.fx = dir.x;
		tmp.fy = dir.y;
		tmp.fz = dir.z;
		tmp.ux = 0.0f;
		tmp.uy = 0.0f;
		tmp.uz = 1.0f;
		tmp.RotateZ(((CGeneral::GetRandomNumber() & 0xFF) - 128.0f) * 0.003f);
		if(CGeneral::GetRandomNumber() & 1)
			tmp.RotateZ(PI);
		tmp.GetPosition() = pos + offset * dir;
		tmp.pz += 0.6f;
		int16 colliding;
		CWorld::FindObjectsKindaColliding(CVector(tmp.GetPosition()), CModelInfo::GetColModel(vehicleId)->boundingSphere.radius - 0.25f, false, &colliding, 2, nil, false, true, true, false, false);
		if(colliding == 0){
			CAutomobile *pVehicle = new CAutomobile(vehicleId, RANDOM_VEHICLE);
			pVehicle->SetStatus(STATUS_ABANDONED);
			tmp.pz += pVehicle->GetHeightAboveRoad() - 0.6f;
			*(CMatrix*)pVehicle = tmp;
			pVehicle->PlaceOnRoadProperly();
			pVehicle->bIsStatic = false;
			pVehicle->UpdateRW();
			pVehicle->m_nDoorLock = CARLOCK_UNLOCKED;
			CCarCtrl::JoinCarWithRoadSystem(pVehicle);
			pVehicle->bIsLocked = false;
			pVehicle->AutoPilot.m_nCarMission = MISSION_NONE;
			pVehicle->AutoPilot.m_nTempAction = TEMPACT_NONE;
			pVehicle->AutoPilot.m_nCurrentLane = pVehicle->AutoPilot.m_nNextLane = 0;
			pVehicle->AutoPilot.m_fMaxTrafficSpeed = 0.0f;
			pVehicle->AutoPilot.m_nCruiseSpeed = 0;
			pVehicle->bExtendedRange = true;
			if(pVehicle->UsesSiren() && CGeneral::GetRandomNumber() & 1)
				pVehicle->m_bSirenOrAlarm = true;
			if(pVehicle->GetUp().z > 0.94f){
				CVisibilityComponents::SetElementGroupAlpha((RslElementGroup*)pVehicle->m_rslObject, 0);
				CWorld::Add(pVehicle);
				pVehicle->bCreateRoadBlockPeds = true;
				if(DotProduct(pVehicle->GetRight(), pVehicle->GetPosition() - FindPlayerCoors()) < 0.0f)
					pVehicle->m_nRoadblockType = 0;
				else
					pVehicle->m_nRoadblockType = 1;
				pVehicle->m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + 7000;
			}else
				delete pVehicle;
		}
	}

	int32 numBarriers = distBetween / ROADBLOCK_OBJECT_WIDTH;
	CStreaming::RequestModel(gpModelIndices->MI_ROADWORKBARRIER1, STREAMFLAGS_DONT_REMOVE);
	if(!CStreaming::HasModelLoaded(gpModelIndices->MI_ROADWORKBARRIER1))
		return;
	for(int32 i = 0; i < numBarriers; i++){
		float offset = (i - numBarriers * 0.5f) * ROADBLOCK_OBJECT_WIDTH;
		tmp.SetTranslate(0.0f, 0.0f, 0.0f);
		tmp.rx = -dir.y;
		tmp.ry = dir.x;
		tmp.rz = 0.0f;
		tmp.fx = dir.x;
		tmp.fy = dir.y;
		tmp.fz = dir.z;
		tmp.ux = 0.0f;
		tmp.uy = 0.0f;
		tmp.uz = 1.0f;
		tmp.RotateZ(((CGeneral::GetRandomNumber() & 0xFF) - 128.0f) * 0.003f);
		tmp.GetPosition() = pos + offset * dir + right * 5.0f;
		tmp.px += (CGeneral::GetRandomNumber() & 0xF) * 0.1f;
		tmp.py += (CGeneral::GetRandomNumber() & 0xF) * 0.1f;
		bool found;
		tmp.pz = CWorld::FindGroundZFor3DCoord(tmp.px, tmp.py, tmp.pz + 2.0f, &found);
		if(found){
			CColModel *colModel = CModelInfo::GetColModel(gpModelIndices->MI_ROADWORKBARRIER1);
			tmp.pz -= colModel->boundingBox.min.z;
			int16 colliding;
			CWorld::FindObjectsKindaColliding(CVector(tmp.GetPosition()), colModel->boundingSphere.radius, false, &colliding, 2, nil, false, true, true, false, false);
			if(colliding == 0){
				CObject *pObject = new CObject(gpModelIndices->MI_ROADWORKBARRIER1, true);
				*(CMatrix*)pObject = tmp;
				pObject->ObjectCreatedBy = TEMP_OBJECT;
				pObject->m_nEndOfLifeTime = CTimer::GetTimeInMilliseconds() + 600000;
				CWorld::Add(pObject);
			}
		}
	}
}

void CRoadBlocks::RegisterScriptRoadBlock(CVector point1, CVector point2)
{
	int32 i;
	for(i = 0; i < NUM_SCRIPT_ROADBLOCKS; i++){
		if(!aScriptRoadBlocks[i].m_bInUse)
			break;
	}
	if(i < NUM_SCRIPT_ROADBLOCKS){
		aScriptRoadBlocks[i].m_bInUse = true;
		aScriptRoadBlocks[i].m_vInf = point1;
		aScriptRoadBlocks[i].m_vSup = point2;
	}
}

void CRoadBlocks::ClearScriptRoadBlocks()
{
	for(int i = 0; i < NUM_SCRIPT_ROADBLOCKS; i++)
		aScriptRoadBlocks[i].m_bInUse = false;
}

CScriptRoadblock CRoadBlocks::aScriptRoadBlocks[NUM_SCRIPT_ROADBLOCKS];
int16 CRoadBlocks::NumRoadBlocks;
int16 CRoadBlocks::RoadBlockNodes[NUMROADBLOCKS];
uint8 CRoadBlocks::InOrOut[NUMROADBLOCKS];
