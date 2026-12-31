// Short functions of the peds that stand alone in the original (addresses at the functions)
#include "camera.h"
#include "ped.h"
#include "pools.h"
#include "pedmisc.h"
#include "vehicle.h"

void *
CPed::operator new(size_t size)
{
	return CPools::GetPedPool()->New();
} // 0x1D2DD0, the tables call it operator delete
void
CPed::operator delete(void *p)
{
	CPools::GetPedPool()->Delete((CPed *)p);
} // 0x1D2E00

int32
GetPedState(CPhysical *ped) // 0x1BA200
{
	if (ped->IsPed())
		return ((CPed *)ped)->m_nPedState;
	PC_ONLY(return 0;) //! @bug no value for others
}

CVector &
CPed::GetBonePosition(CVector &pos, uint32 node) // 0x1DC0F8
{
	TransformToNode(pos, node);
	return pos;
}

void
CPed::ClearFollowPath() // 0x1E8538
{
	for (int32 i = 0; i < 8; i++)
		m_pathNodesToGo[i] = nil;
	m_nNumPathNodes = 0;
	m_nCurPathNodeId = 0;
}

bool
CCivilianPed::IsOnStealWishList(int32 model) // 0x266198
{
	for (int32 i = 0; i < 16; i++)
		if ((uint32)model == m_nStealWishList[i])
			return true;
	return false;
}

bool
CVehicle::IsPassenger(int32 model) // 0x32A160
{
	for (int32 i = 0; i < 8; i++)
		if (pPassengers[i] && pPassengers[i]->GetModelIndex() == model)
			return true;
	return false;
}

void
CPed::Die()
{
}
