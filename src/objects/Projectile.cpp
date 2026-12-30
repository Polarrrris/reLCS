// Projectile.cpp
#include "projectile.h"

CProjectile::CProjectile(int32 model, bool unk) : m_unk_1F0(unk)
{
	m_fMass = 1.0f;
	m_fTurnMass = 1.0f;
	m_fAirResistance = 0.99999f;
	m_fElasticity = 0.75f;
	m_fBuoyancy = GRAVITY * 0.1f;
	SetExplosionProof(true);
	SetModelIndex(model);
	ObjectCreatedBy = MISSION_OBJECT;
}

CProjectile::~CProjectile() {}
