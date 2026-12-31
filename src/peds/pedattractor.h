// CPedAttractor, CPedAttractorManager. Offsets from the constructors
#pragma once
#include "ped.h"
#include "effect2d.h"
#include "stl.h"
class CPedAttractor;
#define NUM_ATTRACTORS_FOR_ICECREAM_VAN 4
class CVehicleToEffect {
public: // size 0x110 ok
	CVehicle *m_pVehicle; // 0x00
	C2dEffect m_effects[NUM_ATTRACTORS_FOR_ICECREAM_VAN]; // 0x10
	CVehicleToEffect(CVehicle *vehicle);
	CVehicleToEffect(const CVehicleToEffect &other); // 333c40
	~CVehicleToEffect(); // 333c98
	void From(const CVehicleToEffect &other);
	CVehicleToEffect &operator=(const CVehicleToEffect &other);
	const C2dEffect *ChooseEffect(const CVector &pos) const;
	const C2dEffect *GetEffect(int32 i) const { return &m_effects[i]; }
	CVehicle *GetVehicle() const { return m_pVehicle; }
	bool HasThisEffect(C2dEffect *effect) const
	{
		return &m_effects[0] == effect || &m_effects[1] == effect || &m_effects[2] == effect || &m_effects[3] == effect;
	}
};
namespace _STL { // these two are copied and destroyed one by one
template<> struct __type_traits<CVehicleToEffect> {
	typedef __false_type is_trivial;
};
template<> struct __type_traits<CVector> {
	typedef __false_type is_trivial;
};
}
class CPedAttractorManager {
public: // size 0x70 ok
	_STL::vector<CPedAttractor *> vSeatAttractors, vAtmAttractors, vStopAttractors, vPizzaAttractors,
		vShelterAttractors, vIceCreamAttractors; // 0x00 ... 0x50 ok
	_STL::vector<CVehicleToEffect> vVehicleToEffect; // 0x60 ok
	CPedAttractorManager() {}
	static float ms_fAttractorPopulation; // 0x3D8AE8
	CPedAttractor *RegisterPedWithAttractor(CPed *ped, C2dEffect *effect, const CMatrix &matrix);
	bool DeRegisterPed(CPed *ped, CPedAttractor *attractor);
	bool BroadcastArrival(CPed *ped, CPedAttractor *attractor);
	bool BroadcastDeparture(CPed *ped, CPedAttractor *attractor);
	bool IsAtHeadOfQueue(CPed *ped, CPedAttractor *attractor) const;
	bool IsInQueue(CPed *ped, CPedAttractor *attractor) const;
	bool IsPedRegisteredWithEffect(CPed *ped) const;
	bool HasEmptySlot(const C2dEffect *effect) const;
	const C2dEffect *GetEffectForIceCreamVan(CVehicle *vehicle, const CVector &pos);
	CVehicle *GetIceCreamVanForEffect(C2dEffect *effect);
	void RemoveIceCreamVanEffects(C2dEffect *effect);
	// static: the first argument register holds the first parameter
	static bool IsPedRegistered(CPed *ped, const _STL::vector<CPedAttractor *> &attractors);
	static CPedAttractor *RegisterPed(
		CPed *ped, C2dEffect *effect, const CMatrix &matrix, _STL::vector<CPedAttractor *> &attractors);
	static bool DeRegisterPed(CPed *ped, CPedAttractor *attractor, _STL::vector<CPedAttractor *> &attractors);
	static bool BroadcastArrival(CPed *ped, CPedAttractor *attractor, _STL::vector<CPedAttractor *> &attractors);
	static bool BroadcastDeparture(CPed *ped, CPedAttractor *attractor, _STL::vector<CPedAttractor *> &attractors);
	static bool IsAtHeadOfQueue(CPed *ped, CPedAttractor *attractor, const _STL::vector<CPedAttractor *> &attractors);
	static bool IsInQueue(CPed *ped, CPedAttractor *attractor, const _STL::vector<CPedAttractor *> &attractors);
	static const CPedAttractor *FindAssociatedAttractor(
		const C2dEffect *effect, const _STL::vector<CPedAttractor *> &attractors);
	static bool IsApproachable(C2dEffect *effect, const CMatrix &matrix, int32, CPed *ped);
	static void ComputeEffectPos(const C2dEffect *effect, const CMatrix &matrix, CVector &pos);
	static void ComputeEffectQueueDir(const C2dEffect *effect, const CMatrix &matrix, CVector &pos); // 3376f0
	static void ComputeEffectUseDir(const C2dEffect *effect, const CMatrix &matrix, CVector &pos); // 337680
};
CPedAttractorManager *GetPedAttractorManager();
// constants, names ours
extern int32 gnMaxAtmQueue;
extern float gfAtmQueueDist, gfAtmWaitTime, gfAtmApproachTime, gfAtmDistance, gfAtmHeading, gfAtmPosDisp, gfAtmHeadDisp;
extern int32 gnMaxSeatQueue;
extern float gfSeatQueueDist, gfSeatWaitTime, gfSeatApproachTime, gfSeatDistance, gfSeatHeading, gfSeatPosDisp,
	gfSeatHeadDisp;
extern int32 gnMaxStopQueue;
extern float gfStopQueueDist, gfStopWaitTime, gfStopApproachTime, gfStopDistance, gfStopHeading, gfStopPosDisp,
	gfStopHeadDisp;
extern int32 gnMaxPizzaQueue;
extern float gfPizzaQueueDist, gfPizzaWaitTime, gfPizzaApproachTime, gfPizzaDistance, gfPizzaHeading, gfPizzaPosDisp,
	gfPizzaHeadDisp;
extern float gfPizzaHeadOfQueueTime;
extern int32 gnMaxShelterQueue;
extern float gfShelterQueueDist, gfShelterWaitTime, gfShelterApproachTime, gfShelterDistance, gfShelterHeading,
	gfShelterPosDisp, gfShelterHeadDisp;
extern int32 gnMaxIceCreamQueue;
extern float gfIceCreamQueueDist, gfIceCreamWaitTime, gfIceCreamApproachTime, gfIceCreamDistance, gfIceCreamHeading,
	gfIceCreamPosDisp, gfIceCreamHeadDisp;
extern float CPedAttractorManager_unused;
extern float gDistanceToSeekAttractors, gMaxDistanceToAttract;
extern float gfAttractorCone;
class CPedAttractor {
public: // size 0x90 ok, vtable at 0x80
	C2dEffect *m_pEffect; // 0x00 ok
	_STL::vector<CPed *> m_vecRegisteredPeds; // 0x04 ok, the approaching queue
	_STL::vector<CPed *> m_vecArrivedPeds; // 0x14 ok, the waiting queue
	int32 m_nMaxPedsInAttractor; // 0x24 ok
	float m_fQueueDistance; // 0x28 ok
	float m_fTimeInWaitingQueue; // 0x2C ok
	float m_fTimeInApproachingQueue; // 0x30 ok
	float m_fDistanceToUseAttractor; // 0x34
	float m_fAcceptableHeading; // 0x38 ok (SetObjective)
	float m_fMaxPositionDisplacement; // 0x3C ok
	float m_fMaxHeadingDisplacement; // 0x40 ok
	CVector m_vecEffectPos; // 0x50 ok
	CVector m_vecQueueDir; // 0x60 ok
	CVector m_vecUseDir; // 0x70 ok
	virtual float GetHeadOfQueueWaitTime() { return 0.0f; }
	virtual ~CPedAttractor() {}
	virtual ePedAttractorType GetType() const = 0;
	virtual void UpdatePedStateOnDeparture(CPed *ped) const = 0;
	virtual bool IsAtHeadOfQueue(CPed *ped) const;
	virtual void ComputeAttractPos(int32 id, CVector &pos) const;
	virtual void ComputeAttractHeading(int32 id, float &heading) const;
	virtual bool BroadcastDeparture(CPed *ped);
	CPedAttractor(
		C2dEffect *effect, const CMatrix &matrix, int32 maxPeds, float, float, float, float, float, float, float);
	float GetDistanceToCountSeekDone() const { return m_fDistanceToUseAttractor; }
	float GetAcceptableHeading() const { return m_fAcceptableHeading; }
	const CVector &GetEffectPos() const { return m_vecEffectPos; }
	const CVector &GetQueueDir() const { return m_vecQueueDir; }
	C2dEffect *GetEffect() const { return m_pEffect; }
	float ComputeDeltaHeading() const;
	float ComputeDeltaPos() const;
	void ComputeAttractTime(int32 id, bool approacher, float &time) const;
	bool IsRegisteredWithPed(CPed *ped) const;
	bool IsInQueue(CPed *ped) const;
	int32 GetNoOfRegisteredPeds() const;
	int32 ComputeFreeSlot() const;
	bool RegisterPed(CPed *ped);
	bool DeRegisterPed(CPed *ped);
	bool BroadcastArrival(CPed *ped);
};
#define ATTRACTOR_ARGS \
	C2dEffect *effect, const CMatrix &matrix, int32 maxPeds, float queueDist, float waitTime, float approachTime, \
		float distance, float heading, float posDisp, float headDisp
#define ATTRACTOR_BASE \
	CPedAttractor(effect, matrix, maxPeds, queueDist, waitTime, approachTime, distance, heading, posDisp, headDisp)
class CPedAtmAttractor : public CPedAttractor {
public:
	virtual ePedAttractorType GetType() const { return ATTRACTOR_ATM; }
	virtual void UpdatePedStateOnDeparture(CPed *ped) const;
	CPedAtmAttractor(ATTRACTOR_ARGS) : ATTRACTOR_BASE {}
};
class CPedSeatAttractor : public CPedAttractor {
public:
	virtual ePedAttractorType GetType() const { return ATTRACTOR_SEAT; }
	virtual void UpdatePedStateOnDeparture(CPed *ped) const {}
	CPedSeatAttractor(ATTRACTOR_ARGS) : ATTRACTOR_BASE {}
};
class CPedStopAttractor : public CPedAttractor {
public:
	virtual ePedAttractorType GetType() const { return ATTRACTOR_SEAT; } // 337ba0: 1 like the seat, not ATTRACTOR_STOP
	virtual void UpdatePedStateOnDeparture(CPed *ped) const {}
	CPedStopAttractor(ATTRACTOR_ARGS) : ATTRACTOR_BASE {}
};
class CPedPizzaAttractor : public CPedAttractor {
public:
	virtual float GetHeadOfQueueWaitTime() { return gfPizzaHeadOfQueueTime; }
	virtual ePedAttractorType GetType() const { return ATTRACTOR_PIZZA; }
	virtual void UpdatePedStateOnDeparture(CPed *ped) const;
	CPedPizzaAttractor(ATTRACTOR_ARGS) : ATTRACTOR_BASE {}
};
class CPedShelterAttractor : public CPedAttractor {
public:
	static _STL::vector<CVector> ms_displacements; // 0x634600
	virtual ePedAttractorType GetType() const { return ATTRACTOR_SHELTER; }
	virtual void UpdatePedStateOnDeparture(CPed *ped) const {}
	virtual bool IsAtHeadOfQueue(CPed *ped) const { return true; }
	virtual void ComputeAttractPos(int32 id, CVector &pos) const;
	virtual void ComputeAttractHeading(int32 id, float &heading) const;
	virtual bool BroadcastDeparture(CPed *ped);
	static const CVector &GetDisplacement(int32 id);
	CPedShelterAttractor(ATTRACTOR_ARGS) : ATTRACTOR_BASE {}
};
class CPedIceCreamVanAttractor : public CPedAttractor {
public:
	virtual ~CPedIceCreamVanAttractor();
	virtual ePedAttractorType GetType() const { return ATTRACTOR_ICECREAM; }
	virtual void UpdatePedStateOnDeparture(CPed *ped) const {}
	CPedIceCreamVanAttractor(ATTRACTOR_ARGS) : ATTRACTOR_BASE {}
};
