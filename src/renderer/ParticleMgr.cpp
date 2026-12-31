// cParticleSystemMgr (0x2FABF0 to 0x2FAC4F), a file of its own as in Vice City
#include "types.h"
#include "particle.h"

cParticleSystemMgr::cParticleSystemMgr() {}

void
cParticleSystemMgr::Initialise()
{
	for (int32 i = 0; i < MAX_PARTICLES; i++)
		m_aParticles[i].m_pParticles = nil;
}

cParticleSystemMgr mod_ParticleSystemManager; // 0x3D9AF8
