// PedAttractor.cpp. Follows Vice City, adapted to the LCS code (loops over indices instead of iterators, attractor
// constants in variables)
#include "tostring.h"
#include "camera.h"
#include "vehicle.h"
#include "world.h"
#include "pedmisc.h"
#include "pedattractor.h"
#include "general.h"
#include "heap.h"
// variable names ours
static CPedAttractorManager *pedAttrMgr = 0; // 0x3D8A14
_STL::vector<CVector> CPedShelterAttractor::ms_displacements;
CVehicleToEffect::CVehicleToEffect(CVehicle *vehicle) : m_pVehicle(vehicle)
{
	{
		C2dEffect &e = m_effects[1];
		e.col.r = 0;
		e.col.g = 0;
		e.col.b = 0;
		e.col.a = 0;
		e.type = EFFECT_PED_ATTRACTOR;
		e.pos = CVector(2.0f, 1.0f, 0.0f);
		e.pedattr.useDir = CVector(-1.0f, 0.0f, 0.0f);
		e.pedattr.queueDir = CVector(-1.0f, 0.0f, 0.0f);
		e.pedattr.type = ATTRACTOR_ICECREAM;
	}
	{
		C2dEffect &e = m_effects[3];
		e.col.r = 0;
		e.col.g = 0;
		e.col.b = 0;
		e.col.a = 0;
		e.type = EFFECT_PED_ATTRACTOR;
		e.pos = CVector(2.0f, -0.5f, 0.0f);
		e.pedattr.useDir = CVector(-1.0f, 0.0f, 0.0f);
		e.pedattr.queueDir = CVector(-1.0f, 0.0f, 0.0f);
		e.pedattr.type = ATTRACTOR_ICECREAM;
	}
	{
		C2dEffect &e = m_effects[0];
		e.col.r = 0;
		e.col.g = 0;
		e.col.b = 0;
		e.col.a = 0;
		e.type = EFFECT_PED_ATTRACTOR;
		e.pos = CVector(-2.0f, 1.0f, 0.0f);
		e.pedattr.useDir = CVector(1.0f, 0.0f, 0.0f);
		e.pedattr.queueDir = CVector(1.0f, 0.0f, 0.0f);
		e.pedattr.type = ATTRACTOR_ICECREAM;
	}
	{
		C2dEffect &e = m_effects[2];
		e.col.r = 0;
		e.col.g = 0;
		e.col.b = 0;
		e.col.a = 0;
		e.type = EFFECT_PED_ATTRACTOR;
		e.pos = CVector(-2.0f, -0.5f, 0.0f);
		e.pedattr.useDir = CVector(1.0f, 0.0f, 0.0f);
		e.pedattr.queueDir = CVector(1.0f, 0.0f, 0.0f);
		e.pedattr.type = ATTRACTOR_ICECREAM;
	}
}
CVehicleToEffect::CVehicleToEffect(const CVehicleToEffect &other) { From(other); }
CVehicleToEffect::~CVehicleToEffect() { m_pVehicle = 0; }
CVehicleToEffect &
CVehicleToEffect::operator=(const CVehicleToEffect &other)
{
	From(other);
	return *this;
}
void
CVehicleToEffect::From(const CVehicleToEffect &other)
{
	m_pVehicle = other.m_pVehicle;
	for (int32 i = 0; i < NUM_ATTRACTORS_FOR_ICECREAM_VAN; i++) {
		m_effects[i].col = other.m_effects[i].col;
		m_effects[i].type = other.m_effects[i].type;
		m_effects[i].pos = other.m_effects[i].pos;
		m_effects[i].pedattr.useDir = other.m_effects[i].pedattr.useDir;
		m_effects[i].pedattr.queueDir = other.m_effects[i].pedattr.queueDir;
		m_effects[i].pedattr.type = other.m_effects[i].pedattr.type;
	}
}
const C2dEffect *
CVehicleToEffect::ChooseEffect(const CVector &pos) const
{
	if (m_pVehicle == 0)
		return 0;
	if (DotProduct(pos - m_pVehicle->GetPosition(), m_pVehicle->GetRight()) > 0.0f) {
		if (DotProduct(pos - m_pVehicle->GetPosition(), m_pVehicle->GetForward()) > 0.0f)
			return &m_effects[1];
		else
			return &m_effects[3];
	} else {
		if (DotProduct(pos - m_pVehicle->GetPosition(), m_pVehicle->GetForward()) > 0.0f)
			return &m_effects[0];
		else
			return &m_effects[2];
	}
}
const C2dEffect *
CPedAttractorManager::GetEffectForIceCreamVan(CVehicle *vehicle, const CVector &pos)
{
	int32 num = vVehicleToEffect.size();
	for (int32 i = 0; i < num; i++)
		if (vVehicleToEffect[i].m_pVehicle == vehicle)
			return vVehicleToEffect[i].ChooseEffect(pos);
	gMainHeap.PushMemId(19);
	CVehicleToEffect effect(vehicle);
	const C2dEffect *chosen = effect.ChooseEffect(pos);
	vVehicleToEffect.push_back(effect);
	gMainHeap.PopMemId();
	return chosen;
}
CVehicle *
CPedAttractorManager::GetIceCreamVanForEffect(C2dEffect *effect)
{
	int32 num = vVehicleToEffect.size();
	for (int32 i = 0; i < num; i++)
		if (&vVehicleToEffect[i].m_effects[0] == effect || &vVehicleToEffect[i].m_effects[1] == effect ||
			&vVehicleToEffect[i].m_effects[2] == effect || &vVehicleToEffect[i].m_effects[3] == effect)
			return vVehicleToEffect[i].m_pVehicle;
	return 0;
}
void
CPedAttractorManager::RemoveIceCreamVanEffects(C2dEffect *effect)
{
	CVehicle *vehicle = GetIceCreamVanForEffect(effect);
	if (vehicle == 0)
		return;
	for (_STL::vector<CVehicleToEffect>::iterator it = vVehicleToEffect.begin(); it != vVehicleToEffect.end();) {
		if (it->GetVehicle() == vehicle) {
			uint32 total = 0;
			if (FindAssociatedAttractor(it->GetEffect(0), vIceCreamAttractors))
				total++;
			if (FindAssociatedAttractor(it->GetEffect(1), vIceCreamAttractors))
				total++;
			if (FindAssociatedAttractor(it->GetEffect(2), vIceCreamAttractors))
				total++;
			if (FindAssociatedAttractor(it->GetEffect(3), vIceCreamAttractors))
				total++;
			if (total > 0)
				++it;
			else
				it = vVehicleToEffect.erase(it);
		} else
			++it;
	}
}
CPedIceCreamVanAttractor::~CPedIceCreamVanAttractor() { GetPedAttractorManager()->RemoveIceCreamVanEffects(m_pEffect); }
CPedAttractor::CPedAttractor(C2dEffect *effect, const CMatrix &matrix, int32 maxPeds, float queueDist, float waitTime,
	float approachTime, float distance, float heading, float posDisp, float headDisp)
	: m_pEffect(effect), m_nMaxPedsInAttractor(maxPeds), m_fQueueDistance(queueDist), m_fTimeInWaitingQueue(waitTime),
	  m_fTimeInApproachingQueue(approachTime), m_fDistanceToUseAttractor(distance), m_fAcceptableHeading(heading),
	  m_fMaxPositionDisplacement(posDisp), m_fMaxHeadingDisplacement(headDisp)
{
	CPedAttractorManager::ComputeEffectPos(effect, matrix, m_vecEffectPos);
	CPedAttractorManager::ComputeEffectQueueDir(effect, matrix, m_vecQueueDir);
	CPedAttractorManager::ComputeEffectUseDir(effect, matrix, m_vecUseDir);
}
bool
CPedAttractor::IsAtHeadOfQueue(CPed *ped) const
{
	return m_vecArrivedPeds[0] == ped;
}
bool
CPedAttractor::IsInQueue(CPed *ped) const
{
	int32 num = m_vecArrivedPeds.size();
	for (int32 i = 0; i < num; i++)
		if (m_vecArrivedPeds[i] == ped)
			return true;
	return false;
}
int32
CPedAttractor::GetNoOfRegisteredPeds() const
{
	return m_vecArrivedPeds.size() + m_vecRegisteredPeds.size();
}
int32
CPedAttractor::ComputeFreeSlot() const
{
	return m_vecArrivedPeds.size();
}
CPedAttractorManager *
GetPedAttractorManager()
{
	if (pedAttrMgr == 0) {
		gMainHeap.PushMemId(19);
		pedAttrMgr = new CPedAttractorManager;
		gMainHeap.PopMemId();
	}
	return pedAttrMgr;
}
void
CPedAttractor::ComputeAttractPos(int32 id, CVector &pos) const
{
	if (m_pEffect == 0)
		return;
	pos = GetEffectPos() - id * GetQueueDir() * m_fQueueDistance;
	if (id != 0) {
		pos.x += ComputeDeltaPos();
		pos.y += ComputeDeltaPos();
	}
}
void
CPedShelterAttractor::ComputeAttractPos(int32 id, CVector &pos) const
{
	if (m_pEffect == 0)
		return;
	pos = GetEffectPos() + GetDisplacement(id);
}
const CVector &
CPedShelterAttractor::GetDisplacement(int32 id)
{
	if (ms_displacements.size() == 0) {
		for (int32 i = 0; i < gnMaxShelterQueue; i++) {
			bool close;
			CVector disp;
			do {
				close = false;
				float angle = CGeneral::GetRandomNumberInRange(0.0f, TWOPI);
				float x = Cos(angle);
				float y = Sin(angle);
				float dist = CGeneral::GetRandomNumberInRange(0.0f, 2.0f);
				disp = CVector(dist * x, dist * y, 0.0f);
				int32 num = ms_displacements.size();
				for (int32 j = 0; j < num; j++) {
					if ((ms_displacements[j] - disp).MagnitudeSqr() < 1.0f) {
						close = true;
						j = num;
					}
				}
			} while (close);
			ms_displacements.push_back(disp);
		}
	}
	return ms_displacements[id];
}
void
CPedAttractor::ComputeAttractHeading(int32 id, float &heading) const
{
	if (m_pEffect == 0)
		return;
	CVector dir;
	if (id == 0)
		dir = m_vecUseDir;
	else
		dir = m_vecQueueDir;
	heading = atan2f(-dir.x, dir.y);
	if (id != 0)
		heading += ComputeDeltaHeading();
}
void
CPedShelterAttractor::ComputeAttractHeading(int32 id, float &heading) const
{
	heading = CGeneral::GetRandomNumberInRange(0.0f, TWOPI);
}
void
CPedAttractor::ComputeAttractTime(int32 id, bool approacher, float &time) const
{
	if (approacher)
		time = m_fTimeInApproachingQueue;
	else
		time = m_fTimeInWaitingQueue;
}
float
CPedAttractor::ComputeDeltaPos() const
{
	float disp = m_fMaxPositionDisplacement;
	return CGeneral::GetRandomNumberInRange(-disp, disp);
}
float
CPedAttractor::ComputeDeltaHeading() const
{
	float disp = m_fMaxHeadingDisplacement;
	return CGeneral::GetRandomNumberInRange(-disp, disp);
}
bool
CPedAttractor::RegisterPed(CPed *ped)
{
	for (_STL::vector<CPed *>::iterator it = m_vecRegisteredPeds.begin(); it != m_vecRegisteredPeds.end(); ++it) {
		if (*it == ped) {
			m_vecRegisteredPeds.erase(it);
			return false;
		}
	}
	if (GetNoOfRegisteredPeds() < m_nMaxPedsInAttractor) {
		m_vecRegisteredPeds.push_back(ped);
		CVector pos;
		float heading;
		float time;
		int32 slot = ComputeFreeSlot();
		ComputeAttractPos(slot, pos);
		ComputeAttractHeading(slot, heading);
		ComputeAttractTime(slot, false, time);
		ped->SetNewAttraction(this, pos, heading, time, slot);
		return true;
	}
	return false;
}
static inline bool
IsPedUsingAttractorOfThisType(uint8 type, CPed *ped)
{
	bool result = false;
	switch (type) {
	case ATTRACTOR_SEAT:
		if (ped->m_objective == OBJECTIVE_GOTO_SEAT_ON_FOOT)
			result = true;
		break;
	case ATTRACTOR_ATM:
		if (ped->m_objective == OBJECTIVE_GOTO_ATM_ON_FOOT)
			result = true;
		break;
	case ATTRACTOR_STOP:
		if (ped->m_objective == OBJECTIVE_GOTO_BUS_STOP_ON_FOOT ||
			ped->m_objective == OBJECTIVE_WAIT_ON_FOOT_AT_BUS_STOP || ped->m_objective == OBJECTIVE_WAIT_ON_FOOT)
			result = true;
		break;
	case ATTRACTOR_PIZZA:
		if (ped->m_objective == OBJECTIVE_GOTO_PIZZA_ON_FOOT || ped->m_objective == OBJECTIVE_WAIT_ON_FOOT)
			result = true;
		break;
	case ATTRACTOR_SHELTER:
		if (ped->m_objective == OBJECTIVE_GOTO_SHELTER_ON_FOOT || ped->m_objective == OBJECTIVE_WAIT_ON_FOOT_AT_SHELTER)
			result = true;
		break;
	case ATTRACTOR_ICECREAM:
		if (ped->m_objective == OBJECTIVE_GOTO_ICE_CREAM_VAN_ON_FOOT ||
			ped->m_objective == OBJECTIVE_WAIT_ON_FOOT_AT_ICE_CREAM_VAN)
			result = true;
		break;
	}
	return result;
}
bool
CPedAttractor::DeRegisterPed(CPed *ped)
{
	for (_STL::vector<CPed *>::iterator it = m_vecRegisteredPeds.begin(); it != m_vecRegisteredPeds.end(); ++it) {
		if (*it == ped) {
			ped->m_attractor = 0;
			ped->m_positionInQueue = -1;
			ped->bHasAlreadyUsedAttractor = true;
			if (IsPedUsingAttractorOfThisType(m_pEffect->pedattr.type, ped)) {
				ped->SetObjective(OBJECTIVE_NONE);
				ped->SetWanderPath(CGeneral::GetNodeHeadingFromVector(-m_vecQueueDir.x, -m_vecQueueDir.y));
			} else if (ped->GetPedState() == PED_IDLE || ped->GetPedState() == PED_NONE)
				ped->SetWanderPath(CGeneral::GetNodeHeadingFromVector(-m_vecQueueDir.x, -m_vecQueueDir.y));
			m_vecRegisteredPeds.erase(it);
			return true;
		}
	}
	return BroadcastDeparture(ped);
}
bool
CPedAttractor::BroadcastArrival(CPed *ped)
{
	_STL::vector<CPed *>::iterator it;
	for (it = m_vecArrivedPeds.begin(); it != m_vecArrivedPeds.end(); ++it)
		if (*it == ped)
			return false;
	m_vecArrivedPeds.push_back(ped);
	for (it = m_vecRegisteredPeds.begin(); it != m_vecRegisteredPeds.end(); ++it) {
		if (*it == ped) {
			m_vecRegisteredPeds.erase(it);
			break;
		}
	}
	for (it = m_vecRegisteredPeds.begin(); it != m_vecRegisteredPeds.end(); ++it) {
		CPed *p = *it;
		CVector pos;
		float heading;
		float time;
		int32 slot = ComputeFreeSlot();
		ComputeAttractPos(slot, pos);
		ComputeAttractHeading(slot, heading);
		ComputeAttractTime(slot, false, time);
		p->SetNewAttraction(this, pos, heading, time, slot);
	}
	return true;
}
bool
CPedAttractor::BroadcastDeparture(CPed *ped)
{
	int32 i;
	int32 id = -1;
	int32 num = m_vecArrivedPeds.size();
	for (i = 0; i < num; i++) {
		if (m_vecArrivedPeds[i] == ped) {
			id = i;
			break;
		}
	}
	if (id < 0)
		return false;
	for (i = id + 1; i < num; i++) {
		CPed *p = m_vecArrivedPeds[i];
		CVector pos;
		float heading;
		float time;
		ComputeAttractPos(i - 1, pos);
		ComputeAttractHeading(i - 1, heading);
		ComputeAttractTime(i - 1, true, time);
		p->SetNewAttraction(this, pos, heading, time, i - 1);
	}
	ped->m_attractor = 0;
	ped->m_positionInQueue = -1;
	ped->bHasAlreadyUsedAttractor = true;
	if (IsPedUsingAttractorOfThisType(m_pEffect->pedattr.type, ped)) {
		ped->SetObjective(OBJECTIVE_NONE);
		if (id == 0)
			ped->SetWanderPath(CGeneral::GetNodeHeadingFromVector(m_vecQueueDir.x, m_vecQueueDir.y));
		else if (num - 1 == id)
			ped->SetWanderPath(CGeneral::GetNodeHeadingFromVector(-m_vecQueueDir.x, -m_vecQueueDir.y));
		else
			ped->SetWanderPath(CGeneral::GetNodeHeadingFromVector(-m_vecQueueDir.y, -m_vecQueueDir.x));
		UpdatePedStateOnDeparture(ped);
	} else if (ped->GetPedState() == PED_IDLE || ped->GetPedState() == PED_NONE)
		ped->SetWanderPath(CGeneral::GetNodeHeadingFromVector(-m_vecQueueDir.x, -m_vecQueueDir.y));
	m_vecArrivedPeds.erase(m_vecArrivedPeds.begin() + id);
	int32 numReg = m_vecRegisteredPeds.size();
	for (i = 0; i < numReg; i++) {
		CPed *p = m_vecRegisteredPeds[i];
		CVector pos;
		float heading;
		float time;
		int32 slot = ComputeFreeSlot();
		ComputeAttractPos(slot, pos);
		ComputeAttractHeading(slot, heading);
		ComputeAttractTime(slot, false, time);
		p->SetNewAttraction(this, pos, heading, time, slot);
	}
	return true;
}
bool
CPedShelterAttractor::BroadcastDeparture(CPed *ped)
{
	int32 id = -1;
	int32 num = m_vecArrivedPeds.size();
	for (int32 i = 0; i < num; i++) {
		if (m_vecArrivedPeds[i] == ped) {
			id = i;
			break;
		}
	}
	if (id < 0)
		return false;
	ped->m_attractor = 0;
	ped->m_positionInQueue = -1;
	ped->bHasAlreadyUsedAttractor = true;
	if (IsPedUsingAttractorOfThisType(m_pEffect->pedattr.type, ped)) {
		ped->SetObjective(OBJECTIVE_NONE);
		if (id == 0)
			ped->SetWanderPath(CGeneral::GetNodeHeadingFromVector(m_vecQueueDir.x, m_vecQueueDir.y));
		else if (num - 1 == id)
			ped->SetWanderPath(CGeneral::GetNodeHeadingFromVector(-m_vecQueueDir.x, -m_vecQueueDir.y));
		else
			ped->SetWanderPath(CGeneral::GetNodeHeadingFromVector(-m_vecQueueDir.y, -m_vecQueueDir.x));
		UpdatePedStateOnDeparture(ped);
	} else if (ped->GetPedState() == PED_IDLE || ped->GetPedState() == PED_NONE)
		ped->SetWanderPath(CGeneral::GetNodeHeadingFromVector(-m_vecQueueDir.x, -m_vecQueueDir.y));
	m_vecArrivedPeds.erase(m_vecArrivedPeds.begin() + id);
	int32 numReg = m_vecRegisteredPeds.size();
	for (int32 i = 0; i < numReg; i++) {
		CPed *p = m_vecRegisteredPeds[i];
		CVector pos;
		float heading;
		float time;
		int32 slot = ComputeFreeSlot();
		ComputeAttractPos(slot, pos);
		ComputeAttractHeading(slot, heading);
		ComputeAttractTime(slot, false, time);
		p->SetNewAttraction(this, pos, heading, time, slot);
	}
	return true;
}
bool
CPedAttractor::IsRegisteredWithPed(CPed *ped) const
{
	int32 num = m_vecRegisteredPeds.size();
	for (int32 i = 0; i < num; i++)
		if (ped == m_vecRegisteredPeds[i])
			return true;
	int32 num2 = m_vecArrivedPeds.size();
	for (int32 j = 0; j < num2; j++)
		if (ped == m_vecArrivedPeds[j])
			return true;
	return false;
}
CPedAttractor *
CPedAttractorManager::RegisterPedWithAttractor(CPed *ped, C2dEffect *effect, const CMatrix &matrix)
{
	if (effect->type != EFFECT_PED_ATTRACTOR)
		return 0;
	if (IsPedRegisteredWithEffect(ped))
		return 0;
	switch (effect->pedattr.type) {
	case ATTRACTOR_SEAT: return RegisterPed(ped, effect, matrix, vSeatAttractors);
	case ATTRACTOR_ATM: return RegisterPed(ped, effect, matrix, vAtmAttractors);
	case ATTRACTOR_STOP: return RegisterPed(ped, effect, matrix, vStopAttractors);
	case ATTRACTOR_PIZZA: return RegisterPed(ped, effect, matrix, vPizzaAttractors);
	case ATTRACTOR_SHELTER: return RegisterPed(ped, effect, matrix, vShelterAttractors);
	case ATTRACTOR_ICECREAM: return RegisterPed(ped, effect, matrix, vIceCreamAttractors);
	}
	return 0;
}
bool
CPedAttractorManager::DeRegisterPed(CPed *ped, CPedAttractor *attractor)
{
	if (attractor == 0)
		return false;
	if (attractor->GetEffect()->type != EFFECT_PED_ATTRACTOR)
		return false;
	if (!IsPedRegisteredWithEffect(ped))
		return false;
	switch (attractor->GetEffect()->pedattr.type) {
	case ATTRACTOR_SEAT: return DeRegisterPed(ped, attractor, vSeatAttractors);
	case ATTRACTOR_ATM: return DeRegisterPed(ped, attractor, vAtmAttractors);
	case ATTRACTOR_STOP: return DeRegisterPed(ped, attractor, vStopAttractors);
	case ATTRACTOR_PIZZA: return DeRegisterPed(ped, attractor, vPizzaAttractors);
	case ATTRACTOR_SHELTER: return DeRegisterPed(ped, attractor, vShelterAttractors);
	case ATTRACTOR_ICECREAM: return DeRegisterPed(ped, attractor, vIceCreamAttractors);
	}
	return false;
}
bool
CPedAttractorManager::BroadcastArrival(CPed *ped, CPedAttractor *attractor)
{
	if (attractor == 0)
		return false;
	if (attractor->GetEffect()->type != EFFECT_PED_ATTRACTOR)
		return false;
	if (!IsPedRegisteredWithEffect(ped))
		return false;
	switch (attractor->GetEffect()->pedattr.type) {
	case ATTRACTOR_SEAT: return BroadcastArrival(ped, attractor, vSeatAttractors);
	case ATTRACTOR_ATM: return BroadcastArrival(ped, attractor, vAtmAttractors);
	case ATTRACTOR_STOP: return BroadcastArrival(ped, attractor, vStopAttractors);
	case ATTRACTOR_PIZZA: return BroadcastArrival(ped, attractor, vPizzaAttractors);
	case ATTRACTOR_SHELTER: return BroadcastArrival(ped, attractor, vShelterAttractors);
	case ATTRACTOR_ICECREAM: return BroadcastArrival(ped, attractor, vIceCreamAttractors);
	}
	return false;
}
bool
CPedAttractorManager::BroadcastDeparture(CPed *ped, CPedAttractor *attractor)
{
	if (attractor == 0)
		return false;
	if (attractor->GetEffect()->type != EFFECT_PED_ATTRACTOR)
		return false;
	if (!IsPedRegisteredWithEffect(ped))
		return false;
	switch (attractor->GetEffect()->pedattr.type) {
	case ATTRACTOR_SEAT: return BroadcastDeparture(ped, attractor, vSeatAttractors);
	case ATTRACTOR_ATM: return BroadcastDeparture(ped, attractor, vAtmAttractors);
	case ATTRACTOR_STOP: return BroadcastDeparture(ped, attractor, vStopAttractors);
	case ATTRACTOR_PIZZA: return BroadcastDeparture(ped, attractor, vPizzaAttractors);
	case ATTRACTOR_SHELTER: return BroadcastDeparture(ped, attractor, vShelterAttractors);
	case ATTRACTOR_ICECREAM: return BroadcastDeparture(ped, attractor, vIceCreamAttractors);
	}
	return false;
}
bool
CPedAttractorManager::IsAtHeadOfQueue(CPed *ped, CPedAttractor *attractor) const
{
	if (attractor == 0)
		return false;
	if (attractor->GetEffect()->type != EFFECT_PED_ATTRACTOR)
		return false;
	if (!IsPedRegisteredWithEffect(ped))
		return false;
	switch (attractor->GetEffect()->pedattr.type) {
	case ATTRACTOR_SEAT: return IsAtHeadOfQueue(ped, attractor, vSeatAttractors);
	case ATTRACTOR_ATM: return IsAtHeadOfQueue(ped, attractor, vAtmAttractors);
	case ATTRACTOR_STOP: return IsAtHeadOfQueue(ped, attractor, vStopAttractors);
	case ATTRACTOR_PIZZA: return IsAtHeadOfQueue(ped, attractor, vPizzaAttractors);
	case ATTRACTOR_SHELTER: return IsAtHeadOfQueue(ped, attractor, vShelterAttractors);
	case ATTRACTOR_ICECREAM: return IsAtHeadOfQueue(ped, attractor, vIceCreamAttractors);
	}
	return false;
}
bool
CPedAttractorManager::IsInQueue(CPed *ped, CPedAttractor *attractor) const
{
	if (attractor == 0)
		return false;
	if (attractor->GetEffect()->type != EFFECT_PED_ATTRACTOR)
		return false;
	if (!IsPedRegisteredWithEffect(ped))
		return false;
	switch (attractor->GetEffect()->pedattr.type) {
	case ATTRACTOR_SEAT: return IsInQueue(ped, attractor, vSeatAttractors);
	case ATTRACTOR_ATM: return IsInQueue(ped, attractor, vAtmAttractors);
	case ATTRACTOR_STOP: return IsInQueue(ped, attractor, vStopAttractors);
	case ATTRACTOR_PIZZA: return IsInQueue(ped, attractor, vPizzaAttractors);
	case ATTRACTOR_SHELTER: return IsInQueue(ped, attractor, vShelterAttractors);
	case ATTRACTOR_ICECREAM: return IsInQueue(ped, attractor, vIceCreamAttractors);
	}
	return false;
}
bool
CPedAttractorManager::IsPedRegisteredWithEffect(CPed *ped) const
{
	if (IsPedRegistered(ped, vSeatAttractors))
		return true;
	if (IsPedRegistered(ped, vAtmAttractors))
		return true;
	if (IsPedRegistered(ped, vStopAttractors))
		return true;
	if (IsPedRegistered(ped, vPizzaAttractors))
		return true;
	if (IsPedRegistered(ped, vShelterAttractors))
		return true;
	if (IsPedRegistered(ped, vIceCreamAttractors))
		return true;
	return false;
}
bool
CPedAttractorManager::IsPedRegistered(CPed *ped, const _STL::vector<CPedAttractor *> &attractors)
{
	int32 num = attractors.size();
	for (int32 i = 0; i < num; i++)
		if (attractors[i]->IsRegisteredWithPed(ped))
			return true;
	return false;
}
CPedAttractor *
CPedAttractorManager::RegisterPed(
	CPed *ped, C2dEffect *effect, const CMatrix &matrix, _STL::vector<CPedAttractor *> &attractors)
{
	CPedAttractor *registered = 0;
	int32 num = attractors.size();
	for (int32 i = 0; i < num; i++) {
		CPedAttractor *attractor = attractors[i];
		CVector pos;
		ComputeEffectPos(effect, matrix, pos);
		if (attractor->GetEffect() == effect && pos == attractor->m_vecEffectPos) {
			if (!IsApproachable(effect, matrix, attractor->ComputeFreeSlot(), ped))
				return 0;
			registered = attractor;
			break;
		}
	}
	if (registered == 0 && IsApproachable(effect, matrix, 0, ped)) {
		gMainHeap.PushMemId(19);
		switch (effect->pedattr.type) {
		case ATTRACTOR_ATM:
			registered = new CPedAtmAttractor(effect, matrix, gnMaxAtmQueue, gfAtmQueueDist, gfAtmWaitTime,
				gfAtmApproachTime, gfAtmDistance, gfAtmHeading, gfAtmPosDisp, gfAtmHeadDisp);
			attractors.push_back(registered);
			break;
		case ATTRACTOR_SEAT:
			registered = new CPedSeatAttractor(effect, matrix, gnMaxSeatQueue, gfSeatQueueDist, gfSeatWaitTime,
				gfSeatApproachTime, gfSeatDistance, gfSeatHeading, gfSeatPosDisp, gfSeatHeadDisp);
			attractors.push_back(registered);
			break;
		case ATTRACTOR_STOP:
			registered = new CPedStopAttractor(effect, matrix, gnMaxStopQueue, gfStopQueueDist, gfStopWaitTime,
				gfStopApproachTime, gfStopDistance, gfStopHeading, gfStopPosDisp, gfStopHeadDisp);
			attractors.push_back(registered);
			break;
		case ATTRACTOR_PIZZA:
			registered = new CPedPizzaAttractor(effect, matrix, gnMaxPizzaQueue, gfPizzaQueueDist, gfPizzaWaitTime,
				gfPizzaApproachTime, gfPizzaDistance, gfPizzaHeading, gfPizzaPosDisp, gfPizzaHeadDisp);
			attractors.push_back(registered);
			break;
		case ATTRACTOR_SHELTER:
			registered =
				new CPedShelterAttractor(effect, matrix, gnMaxShelterQueue, gfShelterQueueDist, gfShelterWaitTime,
					gfShelterApproachTime, gfShelterDistance, gfShelterHeading, gfShelterPosDisp, gfShelterHeadDisp);
			attractors.push_back(registered);
			break;
		case ATTRACTOR_ICECREAM:
			registered = new CPedIceCreamVanAttractor(effect, matrix, gnMaxIceCreamQueue, gfIceCreamQueueDist,
				gfIceCreamWaitTime, gfIceCreamApproachTime, gfIceCreamDistance, gfIceCreamHeading, gfIceCreamPosDisp,
				gfIceCreamHeadDisp);
			attractors.push_back(registered);
			break;
		}
		gMainHeap.PopMemId();
	}
	if (registered)
		registered->RegisterPed(ped);
	return registered;
}
bool
CPedAttractorManager::DeRegisterPed(CPed *ped, CPedAttractor *attractor, _STL::vector<CPedAttractor *> &attractors)
{
	if (attractor == 0)
		return false;
	CPedAttractor *found = 0;
	int32 num = attractors.size();
	for (int32 i = 0; i < num; i++) {
		CPedAttractor *a = attractors[i];
		if (a == attractor) {
			found = a;
			break;
		}
	}
	if (found == 0)
		return false;
	found->DeRegisterPed(ped);
	if (found->GetNoOfRegisteredPeds() != 0)
		return true;
	for (_STL::vector<CPedAttractor *>::iterator it = attractors.begin(); it != attractors.end(); ++it) {
		if (*it == found) {
			attractors.erase(it);
			break;
		}
	}
	delete found;
	return true;
}
bool
CPedAttractorManager::BroadcastArrival(CPed *ped, CPedAttractor *attractor, _STL::vector<CPedAttractor *> &attractors)
{
	if (attractor) {
		CPedAttractor *found = 0;
		int32 num = attractors.size();
		for (int32 i = 0; i < num; i++) {
			CPedAttractor *a = attractors[i];
			if (a == attractor) {
				found = a;
				break;
			}
		}
		if (found) {
			found->BroadcastArrival(ped);
			return true;
		}
	}
	return false;
}
bool
CPedAttractorManager::BroadcastDeparture(CPed *ped, CPedAttractor *attractor, _STL::vector<CPedAttractor *> &attractors)
{
	if (attractor == 0)
		return false;
	CPedAttractor *found = 0;
	int32 num = attractors.size();
	for (int32 i = 0; i < num; i++) {
		CPedAttractor *a = attractors[i];
		if (a == attractor) {
			found = a;
			break;
		}
	}
	if (found == 0)
		return false;
	found->BroadcastDeparture(ped);
	if (found->GetNoOfRegisteredPeds() != 0)
		return true;
	for (_STL::vector<CPedAttractor *>::iterator it = attractors.begin(); it != attractors.end(); ++it) {
		if (*it == found) {
			attractors.erase(it);
			break;
		}
	}
	delete found;
	return true;
}
bool
CPedAttractorManager::IsAtHeadOfQueue(
	CPed *ped, CPedAttractor *attractor, const _STL::vector<CPedAttractor *> &attractors)
{
	if (attractor) {
		CPedAttractor *found = 0;
		int32 num = attractors.size();
		for (int32 i = 0; i < num; i++) {
			CPedAttractor *a = attractors[i];
			if (a == attractor) {
				found = a;
				break;
			}
		}
		if (found)
			return found->IsAtHeadOfQueue(ped);
	}
	return false;
}
bool
CPedAttractorManager::IsInQueue(CPed *ped, CPedAttractor *attractor, const _STL::vector<CPedAttractor *> &attractors)
{
	if (attractor) {
		CPedAttractor *found = 0;
		int32 num = attractors.size();
		for (int32 i = 0; i < num; i++) {
			CPedAttractor *a = attractors[i];
			if (a == attractor) {
				found = a;
				break;
			}
		}
		if (found)
			return found->IsInQueue(ped);
	}
	return false;
}
bool
CPedAttractorManager::HasEmptySlot(const C2dEffect *effect) const
{
	if (effect == 0 || effect->type != EFFECT_PED_ATTRACTOR)
		return false;
	const CPedAttractor *attractor = 0;
	switch (effect->pedattr.type) {
	case ATTRACTOR_ATM: attractor = FindAssociatedAttractor(effect, vAtmAttractors); break;
	case ATTRACTOR_SEAT: attractor = FindAssociatedAttractor(effect, vSeatAttractors); break;
	case ATTRACTOR_STOP: attractor = FindAssociatedAttractor(effect, vStopAttractors); break;
	case ATTRACTOR_PIZZA: attractor = FindAssociatedAttractor(effect, vPizzaAttractors); break;
	case ATTRACTOR_SHELTER: attractor = FindAssociatedAttractor(effect, vShelterAttractors); break;
	case ATTRACTOR_ICECREAM: attractor = FindAssociatedAttractor(effect, vIceCreamAttractors); break;
	}
	if (attractor == 0)
		return true;
	return attractor->GetNoOfRegisteredPeds() < attractor->m_nMaxPedsInAttractor;
}
const CPedAttractor *
CPedAttractorManager::FindAssociatedAttractor(const C2dEffect *effect, const _STL::vector<CPedAttractor *> &attractors)
{
	int32 num = attractors.size();
	for (int32 i = 0; i < num; i++)
		if (attractors[i]->GetEffect() == effect)
			return attractors[i];
	return 0;
}
bool
CPedAttractorManager::IsApproachable(C2dEffect *effect, const CMatrix &matrix, int32, CPed *ped)
{
	if (effect->pedattr.type == ATTRACTOR_SHELTER) {
		CVector pos;
		ComputeEffectPos(effect, matrix, pos);
		return CWorld::GetIsLineOfSightClear(ped->GetPosition(), pos, true, false, false, false, false, false);
	}
	CVector useDir, effectPos;
	ComputeEffectUseDir(effect, matrix, useDir);
	ComputeEffectPos(effect, matrix, effectPos);
	float dp = -DotProduct(useDir, effectPos);
	if (effect->pedattr.type == ATTRACTOR_ATM || effect->pedattr.type == ATTRACTOR_PIZZA ||
		effect->pedattr.type == ATTRACTOR_ICECREAM) {
		useDir.Invert();
		dp = -dp;
	}
	const CVector &pedPos = ped->GetPosition();
	if (DotProduct(useDir, pedPos) + dp > 0.0f) {
		CVector dist = pedPos - effectPos;
		dist.Normalise();
		if (DotProduct(dist, useDir) > gfAttractorCone && CWorld::IsWanderPathClear(pedPos, effectPos, 2.0f, 0))
			return true;
	}
	return false;
}
void
CPedAttractorManager::ComputeEffectPos(const C2dEffect *effect, const CMatrix &matrix, CVector &pos)
{
	pos = Multiply3x3(matrix, effect->pos);
	pos += matrix.GetPosition();
}
void
CPedAttractorManager::ComputeEffectUseDir(const C2dEffect *effect, const CMatrix &matrix, CVector &pos)
{
	pos = Multiply3x3(matrix, effect->pedattr.useDir);
}
void
CPedAttractorManager::ComputeEffectQueueDir(const C2dEffect *effect, const CMatrix &matrix, CVector &pos)
{
	pos = Multiply3x3(matrix, effect->pedattr.queueDir);
}
void
CPedAtmAttractor::UpdatePedStateOnDeparture(CPed *ped) const
{
	ped->m_nPedMoney += 20 * CGeneral::GetRandomNumberInRange(1, 51);
}
void
CPedPizzaAttractor::UpdatePedStateOnDeparture(CPed *ped) const
{
	if (ped->m_nPedMoney > 10)
		ped->m_nPedMoney -= 10;
	else
		ped->m_nPedMoney = 0;
}
// defined at the end: the code above reads them with lui/lo, only the inline functions behind it through $gp
int32 gnMaxAtmQueue = 5;
float gfAtmQueueDist = 1.0f, gfAtmWaitTime = 30000.0f, gfAtmApproachTime = 3000.0f, gfAtmDistance = 0.2f,
	  gfAtmHeading = 0.15f, gfAtmPosDisp = 0.1f, gfAtmHeadDisp = 0.1f;
int32 gnMaxSeatQueue = 1;
float gfSeatQueueDist = 1.0f, gfSeatWaitTime = 30000.0f, gfSeatApproachTime = 3000.0f, gfSeatDistance = 0.125f,
	  gfSeatHeading = 0.1f, gfSeatPosDisp = 0.1f, gfSeatHeadDisp = 0.1f;
int32 gnMaxStopQueue = 5;
float gfStopQueueDist = 1.0f, gfStopWaitTime = 30000.0f, gfStopApproachTime = 3000.0f, gfStopDistance = 0.2f,
	  gfStopHeading = 0.1f, gfStopPosDisp = 0.1f, gfStopHeadDisp = 0.1f;
int32 gnMaxPizzaQueue = 5;
float gfPizzaQueueDist = 1.0f, gfPizzaWaitTime = 30000.0f, gfPizzaApproachTime = 3000.0f, gfPizzaDistance = 0.2f,
	  gfPizzaHeading = 0.1f, gfPizzaPosDisp = 0.1f, gfPizzaHeadDisp = 0.1f;
float gfPizzaHeadOfQueueTime = 2000.0f;
int32 gnMaxShelterQueue = 5;
float gfShelterQueueDist = 1.0f, gfShelterWaitTime = 30000.0f, gfShelterApproachTime = 3000.0f,
	  gfShelterDistance = 0.5f, gfShelterHeading = 6.28f, gfShelterPosDisp = 0.1f, gfShelterHeadDisp = 0.1f;
int32 gnMaxIceCreamQueue = 1;
float gfIceCreamQueueDist = 1.0f, gfIceCreamWaitTime = 30000.0f, gfIceCreamApproachTime = 3000.0f,
	  gfIceCreamDistance = 0.2f, gfIceCreamHeading = 0.3f, gfIceCreamPosDisp = 0.1f, gfIceCreamHeadDisp = 0.1f;
float CPedAttractorManager_unused;
float gDistanceToSeekAttractors = 50.0f, gMaxDistanceToAttract = 10.0f; // 0x3D8ADC
float gfAttractorCone = 0.25f; // 0x3D8AE4
float CPedAttractorManager::ms_fAttractorPopulation = 1.25f; // 0x3D8AE8
int32 gFrequencyOfAttractorAttempt = 11; // 0x3D8AEC
